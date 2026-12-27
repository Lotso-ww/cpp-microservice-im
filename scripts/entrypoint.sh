#!/bin/bash

# 容器启动入口: 先等待依赖端口就绪, 再执行服务的启动命令
# 用法:
#   ./entrypoint.sh -h 10.0.0.2 -p 2379,3306 -c '/im/bin/user_server -flagfile=/im/conf/user_server.conf'
#   -h  依赖服务的 IP
#   -p  需要等待的端口, 逗号分隔(如 2379,3306,9200)
#   -c  端口全部就绪后要执行的启动命令

# 1. 端口探测: 端口连接不上则循环等待
# wait_for 127.0.0.1 3306
wait_for() {
    while ! nc -z $1 $2
    do
        echo "$2 端口连接失败, 休眠等待! "
        sleep 1
    done
    echo "$1:$2 检测成功! "
}

# 2. 对脚本运行参数进行解析，获取到ip，port，command
#    注意: getopts 中带参数的选项后面必须跟冒号, 写成 h:p:c 时 -c 的值取不到
declare ip
declare ports
declare command
while getopts "h:p:c:" arg
do
    case $arg in
        h)
            ip=$OPTARG;;
        p)
            ports=$OPTARG;;
        c)
            command=$OPTARG;;
    esac
done

# 3. 通过执行脚本进行端口检测
# ${ports//,/ } 针对port中的内容，以空格替换字符串中的,  shell中数组--一种以空格间隔的字符串
for port in ${ports//,/ }
do
    wait_for $ip $port
done

# 4. 执行command
#  eval 对一个字符串进行二次解析, 将其当作命令执行
eval $command
