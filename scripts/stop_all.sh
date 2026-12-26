#!/usr/bin/env bash
# 一键停止 lotso-im 开发环境
#
# 用法:
#   ./scripts/stop_all.sh          # 默认 light: 停自研服务 + Elasticsearch + Kibana（约省 2G）
#   ./scripts/stop_all.sh light    # 显式指定 light，效果同上
#   ./scripts/stop_all.sh all      # 全停: 额外再停 RabbitMQ + Redis + MySQL + etcd
#
# 为什么推荐 light:
#   MySQL/Redis/etcd/RabbitMQ 合计占用不到 100MB，停掉省不出内存，重新启动还要等；
#   真正吃内存的是 Elasticsearch(约 1.8G) 和 Kibana(约 245MB)，停这两个就能把整机救回来。
#
# 数据风险（脚本会提前提示，不会静默执行）:
#   - Redis: 会话信息/登录态/验证码都存在内存里，停止后测试需要重新登录、重新获取验证码。
#   - RabbitMQ: 非持久化队列中的消息会丢失。
#   - etcd: 服务注册键带租约，长时间停机会在重启后过期清理（服务重新启动会自动再注册）。

set -uo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RUNTIME_DIR="$ROOT_DIR/.runtime"
PID_DIR="$RUNTIME_DIR/pids"
MODE="${1:-light}"   # 默认 light: 只停吃内存的大件, 保留轻量中间件

green=$'\033[32m'; cyan=$'\033[36m'; yellow=$'\033[33m'; red=$'\033[31m'; reset=$'\033[0m'
info() { printf '  %s[stop ]%s %s\n' "$green" "$reset" "$*"; }
skip() { printf '  %s[skip ]%s %s\n' "$cyan" "$reset" "$*"; }
warn() { printf '  %s[warn ]%s %s\n' "$yellow" "$reset" "$*"; }
err()  { printf '  %s[error]%s %s\n' "$red" "$reset" "$*" >&2; }

if [ "$(id -u)" -eq 0 ]; then
    SUDO=()
elif command -v sudo >/dev/null 2>&1; then
    SUDO=(sudo)
else
    err "停止系统服务需要 root 身份或 sudo 命令"
    exit 1
fi

port_open() {
    local host="$1" port="$2"
    timeout 1 bash -c "exec 3<>/dev/tcp/${host}/${port}" 2>/dev/null
}

# 停止本脚本启动的自研服务；非本脚本启动的同名进程不处理，避免误杀
stop_app() {
    local name="$1" port="$2"
    # 注意: 不能用 local pidfile="$PID_DIR/$name.pid" 与上面的 name 写在同一行,
    # 同一行 local 的所有赋值会先展开再赋值, 此时 $name 还是未定义
    local pidfile="$PID_DIR/$name.pid"
    local pid="" comm="" cmd="" i=0
    if [ ! -f "$pidfile" ]; then
        if port_open 127.0.0.1 "$port"; then
            warn "$name 占用了端口 $port，但不是本脚本启动的，未处理（确认后手动: pgrep -af $name）"
        else
            skip "$name 未运行"
        fi
        return 0
    fi
    pid="$(cat "$pidfile" 2>/dev/null)"
    if [ -z "$pid" ] || ! kill -0 "$pid" 2>/dev/null; then
        skip "$name 未运行（清理残留 pid 文件）"
        rm -f "$pidfile"
        return 0
    fi
    # /proc/<pid>/comm 最长只有 15 字节, transmite_server 会被内核截断成 transmite_serve,
    # 因此再取一次完整命令行(第一个参数的文件名)做校验, 两者任一匹配即可
    comm="$(ps -p "$pid" -o comm= 2>/dev/null)"
    cmd="$(tr '\0' '\n' <"/proc/$pid/cmdline" 2>/dev/null | head -n 1)"
    cmd="${cmd##*/}"
    if [ "$comm" != "$name" ] && [ "$comm" != "${name:0:15}" ] && [ "$cmd" != "$name" ]; then
        warn "pid $pid 对应的进程是 '$cmd'，不是 $name，拒绝终止（保留 pid 文件以便人工核对）"
        return 0
    fi
    info "停止 $name (pid $pid)"
    kill -TERM "$pid" 2>/dev/null
    while [ "$i" -lt 10 ] && kill -0 "$pid" 2>/dev/null; do
        sleep 1
        i=$((i + 1))
    done
    if kill -0 "$pid" 2>/dev/null; then
        warn "$name 未在 10s 内退出，强制终止"
        kill -KILL "$pid" 2>/dev/null
    fi
    rm -f "$pidfile"
    return 0
}

# 停止一个 systemd 服务并等待其真正退出
stop_unit() {
    local unit="$1" desc="$2" wait_s="${3:-30}" i=0
    if ! "${SUDO[@]}" systemctl cat "$unit" >/dev/null 2>&1; then
        warn "$desc 未安装 ($unit)，跳过"
        return 0
    fi
    if ! systemctl is-active --quiet "$unit" 2>/dev/null; then
        skip "$desc 未运行"
        return 0
    fi
    info "停止 $desc ($unit)"
    if ! "${SUDO[@]}" systemctl stop "$unit"; then
        err "$desc 停止失败，排查: ${SUDO[*]} systemctl status $unit"
        return 1
    fi
    while [ "$i" -lt "$wait_s" ] && systemctl is-active --quiet "$unit" 2>/dev/null; do
        sleep 1
        i=$((i + 1))
    done
    if systemctl is-active --quiet "$unit" 2>/dev/null; then
        warn "$desc 仍在停止中，可稍后用 systemctl status $unit 确认"
    fi
    return 0
}

case "$MODE" in
    all | light) ;;
    -h | --help)
        sed -n '2,16p' "${BASH_SOURCE[0]}"
        exit 0
        ;;
    *)
        err "未知参数: $MODE (可选: all | light)"
        exit 1
        ;;
esac

printf '\n=== 停止自研微服务 ===\n'
# 与启动顺序相反，先停依赖方
# gateway 是客户端入口，持有大量长连接，必须先停，避免下游先停导致 gateway 内部 RPC 反复报错
stop_app gateway_server 9000
stop_app friend_server 10006
stop_app message_server 10005
stop_app transmite_server 10004
stop_app user_server 10003
stop_app speech_server 10001
stop_app file_server 10002

printf '\n=== 停止高内存服务 ===\n'
stop_unit elasticsearch.service "Elasticsearch" 30
# Kibana 本项目的代码里没有任何地方使用，只是白占 245MB
stop_unit kibana.service "Kibana(项目未使用)" 30

if [ "$MODE" = "all" ]; then
    printf '\n=== 停止其余基础设施（light 模式会跳过这一段）===\n'
    warn "Redis 停止后会话/登录态/验证码数据将丢失，测试前需重新登录"
    warn "RabbitMQ 中未持久化的排队消息会丢失"
    printf '  2 秒后继续，按 Ctrl+C 可取消...\n'
    sleep 2
    stop_unit rabbitmq-server.service "RabbitMQ" 30
    stop_unit redis-server.service "Redis" 10
    stop_unit mysql.service "MySQL" 30
    stop_unit etcd.service "etcd 注册中心" 20
else
    printf '\n=== light 模式：保留 MySQL / Redis / etcd / RabbitMQ ===\n'
fi

printf '\n=== 端口状态 ===\n'
for entry in "etcd:2379" "MySQL:3306" "Redis:6379" "RabbitMQ:5672" "Elasticsearch:9200" \
    "speech_server:10001" "file_server:10002" "user_server:10003" "transmite_server:10004" \
    "message_server:10005" "friend_server:10006" \
    "gateway_http:9000" "gateway_ws:9001"; do
    name="${entry%%:*}"
    port="${entry##*:}"
    if port_open 127.0.0.1 "$port"; then
        printf '  %-18s %-6s %sUP%s\n' "$name" "$port" "$yellow" "$reset"
    else
        printf '  %-18s %-6s %sDOWN%s\n' "$name" "$port" "$green" "$reset"
    fi
done
printf '\n=== 当前内存 ===\n'
free -h
printf '\n'
