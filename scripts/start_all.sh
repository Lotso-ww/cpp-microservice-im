#!/usr/bin/env bash
# 一键启动 lotso-im 开发环境
#   基础设施: etcd / MySQL / Redis / RabbitMQ / Elasticsearch
#   自研服务: file_server(10002) -> speech_server(10001) -> user_server(10003)
#             -> transmite_server(10004) -> message_server(10005) -> friend_server(10006)
#             -> gateway_server(HTTP 9000 / WebSocket 9001)
#   可执行文件统一取自 code/server/build/bin (手动 make install 的产物),
#   配置文件统一取自 code/server/conf/<服务名>.conf, 通过 --flagfile 传入;
#   注意: 修改代码后必须先 make install 再运行本脚本, 否则旧二进制可能不认识新配置项
#   业务日志由 conf 中的 run_mode=true 写入 /im/logs/<服务名>.log,
#   本脚本的 nohup 只收集 stdout(brpc/glog 输出) 到 .runtime/logs/, 两者不冲突
#
# 用法:
#   ./scripts/start_all.sh          # 全部启动
#   ./scripts/start_all.sh infra    # 只启动基础设施
#   ./scripts/start_all.sh app      # 只启动自研微服务
#
# 说明:
#   1. 基础设施用 systemd 管理，需要 root 或 sudo。
#   2. 自研服务用 nohup 后台运行，PID 写在 .runtime/pids/，日志写在 .runtime/logs/。
#   3. 已经在监听端口的服务会被跳过，可重复执行。

set -uo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RUNTIME_DIR="$ROOT_DIR/.runtime"
LOG_DIR="$RUNTIME_DIR/logs"
PID_DIR="$RUNTIME_DIR/pids"
APP_BIN_DIR="$ROOT_DIR/code/server/build/bin"
CONF_DIR="$ROOT_DIR/code/server/conf"
SCOPE="${1:-all}"

mkdir -p "$LOG_DIR" "$PID_DIR"

green=$'\033[32m'; cyan=$'\033[36m'; yellow=$'\033[33m'; red=$'\033[31m'; reset=$'\033[0m'
info() { printf '  %s[start]%s %s\n' "$green" "$reset" "$*"; }
skip() { printf '  %s[skip ]%s %s\n' "$cyan" "$reset" "$*"; }
warn() { printf '  %s[warn ]%s %s\n' "$yellow" "$reset" "$*"; }
err()  { printf '  %s[error]%s %s\n' "$red" "$reset" "$*" >&2; }

# 若该目录曾被 sudo 运行过, 目录虽可写但残留的日志/pid 文件属于 root, 追加日志会失败
# 这里提前拦截并给出修复命令
bad_file=""
for f in "$LOG_DIR"/*.log "$PID_DIR"/*.pid; do
    [ -e "$f" ] || continue
    if [ ! -w "$f" ]; then
        bad_file="$f"
        break
    fi
done
if ! touch "$PID_DIR/.write_test" 2>/dev/null; then
    bad_file="$PID_DIR"
fi
rm -f "$PID_DIR/.write_test"
if [ -n "$bad_file" ]; then
    err "不可写: $bad_file （该目录曾被 sudo 运行过）"
    err "修复: sudo chown -R $(id -un):$(id -gn) $RUNTIME_DIR"
    exit 1
fi

if [ "$(id -u)" -eq 0 ]; then
    err "请勿使用 sudo 运行本脚本"
    err "原因: sudo 会清空环境变量, 导致 user_server 读不到 ALIBABA_CLOUD_ACCESS_KEY_ID/SECRET 而启动即崩溃;"
    err "      同时自研服务会以 root 身份运行, 日志和 pid 文件都归 root, 后续普通用户无法管理。"
    err "正确用法: ./scripts/start_all.sh   (脚本内部会自行 sudo 启动系统服务)"
    exit 1
fi

if command -v sudo >/dev/null 2>&1; then
    SUDO=(sudo)
else
    err "启动系统服务需要 sudo 命令"
    exit 1
fi

port_open() {
    local host="$1" port="$2"
    timeout 1 bash -c "exec 3<>/dev/tcp/${host}/${port}" 2>/dev/null
}

wait_port() {
    local host="$1" port="$2" seconds="${3:-60}" i=0
    while [ "$i" -lt "$seconds" ]; do
        port_open "$host" "$port" && return 0
        sleep 1
        i=$((i + 1))
    done
    return 1
}

avail_mb() {
    free -m | awk '/^Mem:/{print $7}'
}

# 启动一个 systemd 服务，并按端口等待就绪
# $1=unit $2=port $3=描述 $4=最长等待秒数
start_unit() {
    local unit="$1" port="$2" desc="$3" wait_s="${4:-60}"
    if port_open 127.0.0.1 "$port"; then
        skip "$desc 已在运行 (端口 $port)"
        return 0
    fi
    if ! "${SUDO[@]}" systemctl cat "$unit" >/dev/null 2>&1; then
        warn "$desc 未安装 ($unit)，跳过"
        return 0
    fi
    info "启动 $desc ($unit)"
    if ! "${SUDO[@]}" systemctl start "$unit"; then
        err "$desc 启动失败，排查: ${SUDO[*]} systemctl status $unit"
        return 1
    fi
    if wait_port 127.0.0.1 "$port" "$wait_s"; then
        info "$desc 就绪 (端口 $port)"
    else
        warn "$desc 已提交启动，但 ${wait_s}s 内端口 $port 仍不可用"
    fi
    return 0
}

# Elasticsearch 是本机内存大户，启动后检查堆配置是否仍然过大
check_es_heap() {
    local pid args xmx heap_mb=0
    pid="$(pgrep -f 'org.elasticsearch.bootstrap.Elasticsearch' | head -n 1)" || true
    [ -z "$pid" ] && return 0
    args="$(ps -p "$pid" -o args= 2>/dev/null)" || return 0
    xmx="$(printf '%s\n' "$args" | tr ' ' '\n' | sed -n 's/^-Xmx//p' | tail -n 1)"
    case "$xmx" in
        *g | *G) heap_mb=$(( ${xmx%[gG]} * 1024 )) ;;
        *m | *M) heap_mb="${xmx%[mM]}" ;;
        *) return 0 ;;
    esac
    if [ "$heap_mb" -gt 1024 ]; then
        warn "ES 堆为 ${heap_mb}m，超过本机可用内存的一半，容易出现整机换页卡死"
        warn "修复: 在 /etc/elasticsearch/jvm.options.d/heap.options 写入 -Xms512m / -Xmx512m，再重启 elasticsearch"
    else
        info "ES 堆为 ${heap_mb}m，配置正常"
    fi
}

# 启动一个自研微服务（可执行文件 + 工作目录）
# $1=名称 $2=端口 $3=可执行文件 $4=工作目录 $5=等待秒数
start_app() {
    local name="$1" port="$2" bin="$3" workdir="$4" wait_s="${5:-20}"
    if port_open 127.0.0.1 "$port"; then
        skip "$name 已在运行 (端口 $port)"
        return 0
    fi
    if [ ! -x "$bin" ]; then
        warn "$name 未编译或可执行文件不存在: $bin (跳过，先 cmake --build 后 cmake --install)"
        return 0
    fi
    if [ ! -d "$workdir" ]; then
        warn "$name 的工作目录不存在: $workdir (跳过)"
        return 0
    fi
    if [ ! -f "$CONF_DIR/$name.conf" ]; then
        warn "$name 缺少配置文件: $CONF_DIR/$name.conf (跳过)"
        return 0
    fi
    info "启动 $name (端口 $port, 配置 conf/$name.conf, stdout 日志 .runtime/logs/$name.log)"
    (
        cd "$workdir" || exit 1
        nohup "$bin" --flagfile="$CONF_DIR/$name.conf" >>"$LOG_DIR/$name.log" 2>&1 &
        echo $! >"$PID_DIR/$name.pid"
    )
    if wait_port 127.0.0.1 "$port" "$wait_s"; then
        info "$name 就绪 (端口 $port)"
    else
        warn "$name 启动后 ${wait_s}s 内端口 $port 未监听，查看日志: tail -50 $LOG_DIR/$name.log"
    fi
    return 0
}

case "$SCOPE" in
    all | infra | app) ;;
    -h | --help)
        sed -n '2,13p' "${BASH_SOURCE[0]}"
        exit 0
        ;;
    *)
        err "未知参数: $SCOPE (可选: all | infra | app)"
        exit 1
        ;;
esac

printf '\n=== 启动前环境检查 ===\n'
printf '  可用内存: %s MB\n' "$(avail_mb)"
printf '  swappiness: %s\n' "$(cat /proc/sys/vm/swappiness 2>/dev/null || echo unknown)"
if [ "$(avail_mb)" -lt 900 ]; then
    warn "可用内存不足 900MB，启动 ES 后很可能再次换页抖动（SSH 卡死的主因）"
fi

if [ "$SCOPE" = "all" ] || [ "$SCOPE" = "infra" ]; then
    printf '\n=== 基础设施 ===\n'
    # 启动顺序按依赖：注册中心 -> 存储 -> 消息队列 -> 搜索引擎
    start_unit etcd.service 2379 "etcd 注册中心" 30
    start_unit mysql.service 3306 "MySQL" 40
    start_unit redis-server.service 6379 "Redis" 10
    start_unit rabbitmq-server.service 5672 "RabbitMQ" 40
    # ES 启动慢，给足 120s
    start_unit elasticsearch.service 9200 "Elasticsearch" 120
    check_es_heap
fi

if [ "$SCOPE" = "all" ] || [ "$SCOPE" = "app" ]; then
    printf '\n=== 自研微服务 ===\n'
    # 自研服务启动时会连接 etcd/MySQL/Redis/ES，缺任何一个都会在日志里反复报错
    for entry in "etcd:2379" "MySQL:3306" "Redis:6379" "Elasticsearch:9200"; do
        name="${entry%%:*}"
        port="${entry##*:}"
        port_open 127.0.0.1 "$port" || warn "$name ($port) 未运行，自研服务可能启动后即报错"
    done
    # user_server 依赖 file_service 的服务发现，先起 file
    # file_server 的存储目录由 conf 的 storage_path=/im/data/ 决定(绝对路径), 与工作目录无关
    start_app file_server 10002 "$APP_BIN_DIR/file_server" \
        "$APP_BIN_DIR" 20
    start_app speech_server 10001 "$APP_BIN_DIR/speech_server" \
        "$ROOT_DIR/code/server/speech/build" 20
    # user_server 启动时会构造 DMSClient，缺少阿里云短信 AK/SK 会直接抛异常退出
    if [ -z "${ALIBABA_CLOUD_ACCESS_KEY_ID:-}" ] || [ -z "${ALIBABA_CLOUD_ACCESS_KEY_SECRET:-}" ]; then
        warn "未检测到 ALIBABA_CLOUD_ACCESS_KEY_ID / ALIBABA_CLOUD_ACCESS_KEY_SECRET"
        warn "user_server 启动后会立即崩溃，请先执行: source ~/.bashrc"
    fi
    start_app user_server 10003 "$APP_BIN_DIR/user_server" \
        "$ROOT_DIR/code/server/user/build" 20
    # transmite 依赖 user_service 的服务发现
    start_app transmite_server 10004 "$APP_BIN_DIR/transmite_server" \
        "$ROOT_DIR/code/server/transmite/build" 20
    # message 依赖 Elasticsearch 与 RabbitMQ，并发现 file_service
    start_app message_server 10005 "$APP_BIN_DIR/message_server" \
        "$ROOT_DIR/code/server/message/build" 20
    # friend 依赖 user_service 与 message_service 的服务发现，放在最后启动
    start_app friend_server 10006 "$APP_BIN_DIR/friend_server" \
        "$ROOT_DIR/code/server/friend/build" 20
    # gateway 是客户端入口，通过服务发现依赖全部下游服务，必须最后启动
    # 同时监听 HTTP 9000 与 WebSocket 9001，这里以 HTTP 9000 作为就绪判据
    # start_app 只看一个端口: 若 9001 被别的进程占着而 9000 空闲，进程会起得来但
    # websocketpp 绑定失败，表现为 HTTP 可用而 WS 全部连不上，故先单独拦截
    if port_open 127.0.0.1 9001 && ! port_open 127.0.0.1 9000; then
        warn "端口 9001 已被其他进程占用而 9000 空闲，gateway 的 WebSocket 将绑定失败，跳过启动"
        warn "排查占用: ss -lntp | grep 9001"
    else
        start_app gateway_server 9000 "$APP_BIN_DIR/gateway_server" \
            "$ROOT_DIR/code/server/gateway/build" 20
    fi
fi

printf '\n=== 端口状态 ===\n'
for entry in "etcd:2379" "MySQL:3306" "Redis:6379" "RabbitMQ:5672" "Elasticsearch:9200" \
    "speech_server:10001" "file_server:10002" "user_server:10003" "transmite_server:10004" \
    "message_server:10005" "friend_server:10006" \
    "gateway_http:9000" "gateway_ws:9001"; do
    name="${entry%%:*}"
    port="${entry##*:}"
    if port_open 127.0.0.1 "$port"; then
        printf '  %-18s %-6s %sOK%s\n' "$name" "$port" "$green" "$reset"
    else
        printf '  %-18s %-6s %sDOWN%s\n' "$name" "$port" "$yellow" "$reset"
    fi
done
printf '\n'
