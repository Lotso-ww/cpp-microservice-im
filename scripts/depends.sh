#!/bin/bash

# 收集子服务二进制的运行时依赖库, 供 dockerfile 中的 COPY ./depends 使用
# 用法(必须在 code/server 目录下执行, 脚本内全是相对路径):
#   cd code/server && bash ../../scripts/depends.sh
#
# get_depends 的两个参数:
#   1. 可执行程序的路径
#   2. 依赖库的输出目录

declare depends

get_depends() {
    # ldd 第三列是依赖库的真实路径; 只保留含 "/" 的项,
    # 用来过滤掉 linux-vdso.so.1 这类没有实体文件的记录
    depends=$(ldd "$1" | awk '{if (match($3,"/")){print $3}}')
    # -p 允许脚本重复执行(目录已存在时不再报错);
    # 注意这里不会清理旧文件, 换过依赖后建议先手动 rm -rf 对应 depends 目录再执行
    mkdir -p "$2"
    # -L 解开符号链接, 拷贝实体文件(容器内不存在宿主机那套 .so -> .so.x.y 的链接关系)
    cp -Lr $depends "$2"
}

get_depends ./gateway/build/gateway_server ./gateway/depends
get_depends ./file/build/file_server ./file/depends
get_depends ./friend/build/friend_server ./friend/depends
get_depends ./message/build/message_server ./message/depends
get_depends ./speech/build/speech_server ./speech/depends
get_depends ./transmite/build/transmite_server ./transmite/depends
get_depends ./user/build/user_server ./user/depends

# entrypoint.sh 用 nc -z 探测端口, 而 ubuntu 基础镜像不含 nc,
# 所以要把宿主机的 nc 及其依赖一并放进各服务的构建上下文
cp /bin/nc ./gateway/
cp /bin/nc ./file/
cp /bin/nc ./friend/
cp /bin/nc ./message/
cp /bin/nc ./speech/
cp /bin/nc ./transmite/
cp /bin/nc ./user/

get_depends /bin/nc ./gateway/depends
get_depends /bin/nc ./file/depends
get_depends /bin/nc ./friend/depends
get_depends /bin/nc ./message/depends
get_depends /bin/nc ./speech/depends
get_depends /bin/nc ./transmite/depends
get_depends /bin/nc ./user/depends
