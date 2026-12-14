#include "data_redis.hpp"      // redis数据管理客户端封装
#include "etcd.hpp"     // 服务注册模块封装
#include "logger.hpp"   // 日志模块封装
#include "channel.hpp"  // 信道管理模块封装
#include "connection.hpp" // 长连接管理模块封装

#include "user.pb.h"  // protobuf框架代码
#include "base.pb.h"  // protobuf框架代码
#include "file.pb.h"  // protobuf框架代码
#include "friend.pb.h"  // protobuf框架代码
#include "gateway.pb.h"  // protobuf框架代码
#include "message.pb.h"  // protobuf框架代码
#include "speech.pb.h"  // protobuf框架代码
#include "transmite.pb.h"  // protobuf框架代码
#include "notify.pb.h"

#include "httplib.h"
#include <thread>
#include <websocketpp/close.hpp>

namespace lotso_im {
    // ======================== 正文类型 ================================//
    #define CONTENT_TYPE_PROTOBUF  "application/x-protobuf"
    // ======================== 接口路径 ================================//
    #define GET_PHONE_VERIFY_CODE   "/service/user/get_phone_verify_code"
    #define USERNAME_REGISTER       "/service/user/username_register"
    #define USERNAME_LOGIN          "/service/user/username_login"
    #define PHONE_REGISTER          "/service/user/phone_register"
    #define PHONE_LOGIN             "/service/user/phone_login"
    #define GET_USERINFO            "/service/user/get_user_info"
    #define SET_USER_AVATAR         "/service/user/set_avatar"
    #define SET_USER_NICKNAME       "/service/user/set_nickname"
    #define SET_USER_DESC           "/service/user/set_description"
    #define SET_USER_PHONE          "/service/user/set_phone"
    #define FRIEND_GET_LIST         "/service/friend/get_friend_list"
    #define FRIEND_APPLY            "/service/friend/add_friend_apply"
    #define FRIEND_APPLY_PROCESS    "/service/friend/add_friend_process"
    #define FRIEND_REMOVE           "/service/friend/remove_friend"
    #define FRIEND_SEARCH           "/service/friend/search_friend"
    #define FRIEND_GET_PENDING_EV   "/service/friend/get_pending_friend_events"
    #define CSS_GET_LIST            "/service/friend/get_chat_session_list"
    #define CSS_CREATE              "/service/friend/create_chat_session"
    #define CSS_GET_MEMBER          "/service/friend/get_chat_session_member"
    #define MSG_GET_RANGE           "/service/message_storage/get_history"
    #define MSG_GET_RECENT          "/service/message_storage/get_recent"
    #define MSG_KEY_SEARCH          "/service/message_storage/search_history"
    #define NEW_MESSAGE             "/service/message_transmit/new_message"
    #define FILE_GET_SINGLE         "/service/file/get_single_file"
    #define FILE_GET_MULTI          "/service/file/get_multi_file"
    #define FILE_PUT_SINGLE         "/service/file/put_single_file"
    #define FILE_PUT_MULTI          "/service/file/put_multi_file"
    #define SPEECH_RECOGNITION      "/service/speech/recognition"
    class GatewayServer{
    public:
        using ptr = std::shared_ptr<GatewayServer>;
        GatewayServer(int websocket_port, int http_port, const std::shared_ptr<sw::redis::Redis> &redis_client,
        const ServiceManager::ptr &channels, const Discovery::ptr &service_discoverer, const std::string user_service_name,
        const std::string file_service_name, const std::string speech_service_name, const std::string message_service_name,
        const std::string transmite_service_name, const std::string friend_service_name)
            : _redis_session(std::make_shared<Session>(redis_client)), _redis_status(std::make_shared<Status>(redis_client))
            , _mm_channels(channels)
            , _service_discoverer(service_discoverer)
            , _user_service_name(user_service_name)
            , _file_service_name(file_service_name)
            , _speech_service_name(speech_service_name)
            , _message_service_name(message_service_name)
            , _transmite_service_name(transmite_service_name)
            , _friend_service_name(friend_service_name)
            , _connections(std::make_shared<Connection>()) 
        {
            _ws_server.set_access_channels(websocketpp::log::alevel::none);
            _ws_server.init_asio();
            _ws_server.set_open_handler(std::bind(&GatewayServer::onOpen, this, std::placeholders::_1));
            _ws_server.set_close_handler(std::bind(&GatewayServer::onClose, this, std::placeholders::_1));
            auto wscb = std::bind(&GatewayServer::onMessage, this, std::placeholders::_1, std::placeholders::_2);
            _ws_server.set_message_handler(wscb);
            _ws_server.set_reuse_addr(true);
            _ws_server.listen(9090);
            _ws_server.start_accept();
            _http_server.Post(GET_PHONE_VERIFY_CODE  , (httplib::Server::Handler)std::bind(&GatewayServer::GetPhoneVerifyCode         , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(USERNAME_REGISTER      , (httplib::Server::Handler)std::bind(&GatewayServer::UserRegister               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(USERNAME_LOGIN         , (httplib::Server::Handler)std::bind(&GatewayServer::UserLogin                  , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(PHONE_REGISTER         , (httplib::Server::Handler)std::bind(&GatewayServer::PhoneRegister              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(PHONE_LOGIN            , (httplib::Server::Handler)std::bind(&GatewayServer::PhoneLogin                 , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(GET_USERINFO           , (httplib::Server::Handler)std::bind(&GatewayServer::GetUserInfo                , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(SET_USER_AVATAR        , (httplib::Server::Handler)std::bind(&GatewayServer::SetUserAvatar              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(SET_USER_NICKNAME      , (httplib::Server::Handler)std::bind(&GatewayServer::SetUserNickname            , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(SET_USER_DESC          , (httplib::Server::Handler)std::bind(&GatewayServer::SetUserDescription         , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(SET_USER_PHONE         , (httplib::Server::Handler)std::bind(&GatewayServer::SetUserPhoneNumber         , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_GET_LIST        , (httplib::Server::Handler)std::bind(&GatewayServer::GetFriendList              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_APPLY           , (httplib::Server::Handler)std::bind(&GatewayServer::FriendAdd                  , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_APPLY_PROCESS   , (httplib::Server::Handler)std::bind(&GatewayServer::FriendAddProcess           , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_REMOVE          , (httplib::Server::Handler)std::bind(&GatewayServer::FriendRemove               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_SEARCH          , (httplib::Server::Handler)std::bind(&GatewayServer::FriendSearch               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FRIEND_GET_PENDING_EV  , (httplib::Server::Handler)std::bind(&GatewayServer::GetPendingFriendEventList  , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(CSS_GET_LIST           , (httplib::Server::Handler)std::bind(&GatewayServer::GetChatSessionList         , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(CSS_CREATE             , (httplib::Server::Handler)std::bind(&GatewayServer::ChatSessionCreate          , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(CSS_GET_MEMBER         , (httplib::Server::Handler)std::bind(&GatewayServer::GetChatSessionMember       , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(MSG_GET_RANGE          , (httplib::Server::Handler)std::bind(&GatewayServer::GetHistoryMsg              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(MSG_GET_RECENT         , (httplib::Server::Handler)std::bind(&GatewayServer::GetRecentMsg               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(MSG_KEY_SEARCH         , (httplib::Server::Handler)std::bind(&GatewayServer::MsgSearch                  , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(NEW_MESSAGE            , (httplib::Server::Handler)std::bind(&GatewayServer::NewMessage                 , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FILE_GET_SINGLE        , (httplib::Server::Handler)std::bind(&GatewayServer::GetSingleFile              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FILE_GET_MULTI         , (httplib::Server::Handler)std::bind(&GatewayServer::GetMultiFile               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FILE_PUT_SINGLE        , (httplib::Server::Handler)std::bind(&GatewayServer::PutSingleFile              , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(FILE_PUT_MULTI         , (httplib::Server::Handler)std::bind(&GatewayServer::PutMultiFile               , this, std::placeholders::_1, std::placeholders::_2));
            _http_server.Post(SPEECH_RECOGNITION     , (httplib::Server::Handler)std::bind(&GatewayServer::SpeechRecognition          , this, std::placeholders::_1, std::placeholders::_2));
            _http_thread = std::thread([this, http_port](){
                _http_server.listen("0.0.0.0", http_port);
            });
            _http_thread.detach();
        }
        void start() {
            _ws_server.run();
        }
    private:
        void onOpen(websocketpp::connection_hdl hdl)
        {
            std::cout << "websocket长连接建立成功!" << std::endl;
        }
        void onClose(websocketpp::connection_hdl hdl)
        {
            // 长连接断开时做的清理工作
            // 1. 通过连接对象，获取对应的用户ID与登录会话ID
            auto conn = _ws_server.get_con_from_hdl(hdl);
            std::string uid, ssid;
            bool ret = _connections->client(conn, uid, ssid);
            if(ret == false) {
                LOG_WARN("长连接断开, 未找到长连接对应的客户端信息! ");
                return;
            }
            // 2. 移除登录会话信息
            _redis_session->remove(ssid);
            // 3. 移除登录状态信息
            _redis_status->remove(uid);
            // 4. 移除长连接管理数据
            _connections->remove(conn);
            LOG_DEBUG("{}-{}-{} 长连接断开, 清理缓存数据! ", ssid, uid, static_cast<void *>(conn.get()));
        }
        void onMessage(websocketpp::connection_hdl hdl, server_t::message_ptr msg)
        {
            // 收到第一条消息后，根据消息中的会话ID进行身份识别，将客户端长连接添加管理
            // 1. 取出长连接对应的连接对象
            auto conn = _ws_server.get_con_from_hdl(hdl);
            // 2. 针对消息内容进行反序列化 -- ClientAuthenticationReq -- 提取登录会话ID
            ClientAuthenticationReq request;
            bool ret = request.ParseFromString(msg->get_payload());
            if(ret == false) {
                LOG_ERROR("长连接身份识别失败: 正文反序列化失败! ");
                _ws_server.close(hdl, websocketpp::close::status::unsupported_data, "正文反序列化失败! ");
                return;
            }
            // 3. 在会话信息缓存中，查找会话信息
            std::string ssid = request.session_id();
            auto uid = _redis_session->uid(ssid);
            // 4. 会话信息不存在则关闭连接
            if(!uid) {
                LOG_ERROR("长连接身份识别失败: 未找到会话信息 {}! ", ssid);
                _ws_server.close(hdl, websocketpp::close::status::unsupported_data, "未找到会话信息! ");
                return;
            }
            // 5. 会话信息存在，则添加长连接管理
            _connections->insert(conn, *uid, ssid);
            LOG_DEBUG("新增长连接管理: {}-{}-{}", ssid, *uid, static_cast<void *>(conn.get()));
        }
        // ==================== 用户相关接口 ====================
        void GetPhoneVerifyCode(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            PhoneVerifyCodeReq req;
            PhoneVerifyCodeRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("获取短信验证码请求正文反序列化失败! ");
                return err_response("获取短信验证码请求正文反序列化失败! ");
            }
            // 2. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.GetPhoneVerifyCode(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 3. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void UserRegister(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            UserRegisterReq req;
            UserRegisterRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("用户名注册请求正文反序列化失败! ");
                return err_response("用户名注册请求正文反序列化失败! ");
            }
            // 2. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.UserRegister(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 3. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void UserLogin(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            UserLoginReq req;
            UserLoginRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("用户登录请求正文反序列化失败! ");
                return err_response("用户登录请求正文反序列化失败! ");
            }
            // 2. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.UserLogin(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 3. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void PhoneRegister(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            PhoneRegisterReq req;
            PhoneRegisterRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("手机号注册请求正文反序列化失败! ");
                return err_response("手机号注册请求正文反序列化失败! ");
            }
            // 2. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.PhoneRegister(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 3. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void PhoneLogin(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            PhoneLoginReq req;
            PhoneLoginRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("手机号登录请求正文反序列化失败! ");
                return err_response("手机号登录请求正文反序列化失败! ");
            }
            // 2. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.PhoneLogin(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 3. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void GetUserInfo(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            GetUserInfoReq req;
            GetUserInfoRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("获取用户信息请求正文反序列化失败! ");
                return err_response("获取用户信息请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.GetUserInfo(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 4. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void SetUserAvatar(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            SetUserAvatarReq req;
            SetUserAvatarRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("设置用户头像请求正文反序列化失败! ");
                return err_response("设置用户头像请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.SetUserAvatar(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 4. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void SetUserNickname(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            SetUserNicknameReq req;
            SetUserNicknameRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("设置用户昵称请求正文反序列化失败! ");
                return err_response("设置用户昵称请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.SetUserNickname(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 4. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void SetUserDescription(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            SetUserDescriptionReq req;
            SetUserDescriptionRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("设置用户签名请求正文反序列化失败! ");
                return err_response("设置用户签名请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.SetUserDescription(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 4. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void SetUserPhoneNumber(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            SetUserPhoneNumberReq req;
            SetUserPhoneNumberRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("设置用户手机号请求正文反序列化失败! ");
                return err_response("设置用户手机号请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给用户子服务进行业务处理
            auto channel = _mm_channels->choose(_user_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的用户子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的用户子服务节点! ");
            }
            lotso_im::UserService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.SetUserPhoneNumber(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 用户子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("用户子服务调用失败！");
            }
            // 4. 得到用户子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        // ==================== 好友相关接口 ====================
        void GetFriendList(const httplib::Request &request, httplib::Response &response) {
            // 0. 前置准备工作, 定义rpc请求和响应并且设置错误处理函数
            GetFriendListReq req;
            GetFriendListRsp rsp;
            auto err_response = [&req, &rsp, &response](const std::string &errmsg){
                rsp.set_request_id(req.request_id());
                rsp.set_success(false);
                rsp.set_errmsg(errmsg);
                response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
            };
            // 1. 取出 HTTP 请求正文，将正文反序列化
            bool ret = req.ParseFromString(request.body);
            if(ret == false) {
                LOG_ERROR("获取好友列表请求正文反序列化失败! ");
                return err_response("获取好友列表请求正文反序列化失败! ");
            }
            // 2. 客户端身份识别与鉴权
            std::string ssid = req.session_id();
            auto uid = _redis_session->uid(ssid);
            if(!uid) {
                LOG_ERROR("{} 获取登录会话关联用户信息失败! ", ssid);
                return err_response("获取登录会话关联用户信息失败! ");
            }
            req.set_user_id(*uid);
            // 3. 将请求转发给好友子服务进行业务处理
            auto channel = _mm_channels->choose(_friend_service_name);
            if(!channel) {
                LOG_ERROR("{} 未找到可提供业务处理的好友子服务节点! ", req.request_id());
                return err_response("未找到可提供业务处理的好友子服务节点! ");
            }
            lotso_im::FriendService_Stub stub(channel.get());
            brpc::Controller cntl;
            stub.GetFriendList(&cntl, &req, &rsp, nullptr);
            if(cntl.Failed()) {
                LOG_ERROR("{} 好友子服务调用失败: {}", req.request_id(), cntl.ErrorText());
                return err_response("好友子服务调用失败! ");
            }
            // 4. 得到好友子服务的响应后，将响应内容进行序列化作为 HTTP 响应的正文
            response.set_content(rsp.SerializeAsString(), CONTENT_TYPE_PROTOBUF);
        }
        void FriendAdd(const httplib::Request &request, httplib::Response &response) {}
        void FriendAddProcess(const httplib::Request &request, httplib::Response &response) {}
        void FriendRemove(const httplib::Request &request, httplib::Response &response) {}
        void FriendSearch(const httplib::Request &request, httplib::Response &response) {}
        void GetPendingFriendEventList(const httplib::Request &request, httplib::Response &response) {}
        // ==================== 会话相关接口 ====================
        void GetChatSessionList(const httplib::Request &request, httplib::Response &response) {}
        void ChatSessionCreate(const httplib::Request &request, httplib::Response &response) {}
        void GetChatSessionMember(const httplib::Request &request, httplib::Response &response) {}
        // ==================== 消息相关接口 ====================
        void GetHistoryMsg(const httplib::Request &request, httplib::Response &response) {}
        void GetRecentMsg(const httplib::Request &request, httplib::Response &response) {}
        void MsgSearch(const httplib::Request &request, httplib::Response &response) {}
        void NewMessage(const httplib::Request &request, httplib::Response &response) {}
        // ==================== 文件相关接口 ====================
        void GetSingleFile(const httplib::Request &request, httplib::Response &response) {}
        void GetMultiFile(const httplib::Request &request, httplib::Response &response) {}
        void PutSingleFile(const httplib::Request &request, httplib::Response &response) {}
        void PutMultiFile(const httplib::Request &request, httplib::Response &response) {}
        // ==================== 语音相关接口 ====================
        void SpeechRecognition(const httplib::Request &request, httplib::Response &response) {}
    private:
        Session::ptr _redis_session;
        Status::ptr _redis_status;

        std::string _user_service_name;
        std::string _file_service_name;
        std::string _speech_service_name;
        std::string _message_service_name;
        std::string _transmite_service_name;
        std::string _friend_service_name;
        ServiceManager::ptr _mm_channels;
        Discovery::ptr _service_discoverer;

        Connection::ptr _connections;

        server_t _ws_server; 
        httplib::Server _http_server;
        std::thread _http_thread;
    };
    class GatewayServerBuilder{
        public: 
            // 构成redis管理对象
            void make_redis_object(const std::string &host, int port, int db, int conn_pool_count)
            {
                _redis_client = RedisClientFactory::create(host, port, db, conn_pool_count);
            }
            // 构造服务发现客户端对象
            void make_discovery_object(const std::string &reg_host, const std::string &base_service_name, const std::string &file_service_name,
                                       const std::string &speech_service_name, const std::string &message_service_name, const std::string &friend_service_name,
                                       const std::string &user_service_name, const std::string &transmite_service_name)
            {
                _file_service_name      = file_service_name;
                _speech_service_name    = speech_service_name;
                _message_service_name   = message_service_name;
                _friend_service_name    = friend_service_name;
                _user_service_name      = user_service_name;
                _transmite_service_name = transmite_service_name;
                _mm_channels = std::make_shared<ServiceManager>();
                _mm_channels = std::make_shared<ServiceManager>();
                _mm_channels->declared(file_service_name);
                _mm_channels->declared(speech_service_name);
                _mm_channels->declared(message_service_name);
                _mm_channels->declared(friend_service_name);
                _mm_channels->declared(user_service_name);
                _mm_channels->declared(transmite_service_name);
                auto put_cb = std::bind(&ServiceManager::onServiceOnline, _mm_channels.get(), std::placeholders::_1, std::placeholders::_2);
                auto del_cb = std::bind(&ServiceManager::onServiceOffline, _mm_channels.get(), std::placeholders::_1, std::placeholders::_2);
                _service_discover = std::make_shared<Discovery>(reg_host, base_service_name, put_cb, del_cb);
            }
            void make_server_object(int websocket_port, int http_port) {
                _websocket_port = websocket_port;
                _http_port = http_port;
            }
            GatewayServer::ptr build()
            {
                if (!_redis_client) {
                    LOG_ERROR("还未初始化Redis客户端模块！");
                    abort();
                }
                if (!_service_discover) {
                    LOG_ERROR("还未初始化服务发现模块！");
                    abort();
                }
                if (!_mm_channels) {
                    LOG_ERROR("还未初始化信道管理模块！");
                    abort();
                }
                GatewayServer::ptr server = std::make_shared<GatewayServer>(
                    _websocket_port, _http_port, _redis_client, _mm_channels, 
                    _service_discover, _user_service_name, _file_service_name,
                    _speech_service_name, _message_service_name, 
                    _transmite_service_name, _friend_service_name);
                return server;
            }
        private:
            int _websocket_port;
            int _http_port;
            std::shared_ptr<sw::redis::Redis> _redis_client;
            ServiceManager::ptr _mm_channels;
            Discovery::ptr _service_discover;

            std::string _file_service_name;
            std::string _speech_service_name;
            std::string _message_service_name;
            std::string _friend_service_name;
            std::string _user_service_name;
            std::string _transmite_service_name;
    };
}