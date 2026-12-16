
#include <iostream>
#include <functional>
#include "logger.hpp"
#include <memory>
#include <mutex>
#include <unordered_map>
#include <websocketpp/common/connection_hdl.hpp>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/connection.hpp>
#include <websocketpp/frame.hpp>
#include <websocketpp/logger/levels.hpp>
#include <websocketpp/server.hpp>

namespace lotso_im {
// 定义 server 类型 -- 长连接的类型 server_t::connection_ptr
typedef websocketpp::server<websocketpp::config::asio> server_t;
class Connection {
public:
    struct Client {
        Client(const std::string &u, const std::string &s) : uid(u), ssid(s) {}
        std::string uid;
        std::string ssid;
    };
    using ptr = std::shared_ptr<Connection>;
    Connection() {}
    ~Connection() {}
    void insert(const server_t::connection_ptr &conn, const std::string &uid, const std::string &ssid)
    {
        std::unique_lock<std::mutex> lock(_mutex);
        _uid_connections.insert({uid, conn});
        _conn_clients.insert({conn, Client(uid, ssid)});
        LOG_DEBUG("新增长连接用户信息: {}-{}-{}", static_cast<void *>(conn.get()), uid, ssid);
    }
    server_t::connection_ptr connection(const std::string &uid)
    {
        std::unique_lock<std::mutex> lock(_mutex);
        auto it = _uid_connections.find(uid);
        if(it == _uid_connections.end()) {
            LOG_ERROR("获取--未找到 {} 客户端的长连接", uid);
            return server_t::connection_ptr();
        }
        LOG_ERROR("获取--找到 {} 客户端的长连接", uid);
        return it->second;
    }
    bool client(const server_t::connection_ptr &conn, std::string &uid, std::string &ssid)
    {
        std::unique_lock<std::mutex> lock(_mutex);
        auto it = _conn_clients.find(conn);
        if(it == _conn_clients.end()) {
            LOG_ERROR("获取--未找到长连接 {} 对应的客户端信息", static_cast<void *>(conn.get()));
            return false;
        }
        uid = it->second.uid;
        ssid = it->second.ssid;
        LOG_ERROR("获取--找到长连接 {} 对应的客户端信息", static_cast<void *>(conn.get()));
        return true;
    }
    void remove(const server_t::connection_ptr &conn)
    {
        std::unique_lock<std::mutex> lock(_mutex);
        auto it = _conn_clients.find(conn);
        if(it == _conn_clients.end()) {
            LOG_ERROR("删除--未找到长连接 {} 对应的客户端信息", static_cast<void *>(conn.get()));
            return;
        }
        _uid_connections.erase(it->second.uid);
        _conn_clients.erase(it);
        LOG_DEBUG("删除长连接信息完毕");
    }
private:
    std::mutex _mutex;
    std::unordered_map<std::string, server_t::connection_ptr> _uid_connections;
    std::unordered_map<server_t::connection_ptr, Client> _conn_clients;
};
}