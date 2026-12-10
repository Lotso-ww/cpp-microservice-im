#include "base.pb.h"
#include "etcd.hpp"
#include "channel.hpp"
#include "utils.hpp"
#include <gflags/gflags.h>
#include <gtest/gtest.h>
#include <thread>
#include "transmite.pb.h"

DEFINE_bool(run_mode, false, "程序的运行模式, false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

DEFINE_string(etcd_host, "http://127.0.0.1:2379", "服务注册中心地址");
DEFINE_string(base_service, "/service", "服务监控根目录");
DEFINE_string(transmite_service, "/service/transmite_service", "服务监控根目录");

lotso_im::ServiceManager::ptr sm;

void string_message(const std::string &uid, const std::string &sid, const std::string &msg)
{
    auto channel = sm->choose(FLAGS_transmite_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgTransmitService_Stub stub(channel.get());
    lotso_im::NewMessageReq req;
    lotso_im::GetTransmitTargetRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_id(sid);
    req.mutable_message()->set_message_type(lotso_im::STRING);
    req.mutable_message()->mutable_string_message()->set_content(msg);

    brpc::Controller cntl ;
    stub.GetTransmitTarget(&cntl, &req, &rsp, nullptr); 
    if(cntl.Failed() == true)
    {
        std::cout << "Rpc 调用失败: " << cntl.ErrorText() << std::endl;
        return;
    }
    if(rsp.success() == false)
    {
        std::cout << rsp.errmsg() << std::endl;
        return;
    }
    std::cout << "msg_id: " << rsp.message().message_id() << std::endl;
    std::cout << "chat_session_id: " << rsp.message().chat_session_id() << std::endl;
    std::cout << "timestamp: " << rsp.message().timestamp() << std::endl;
    std::cout << "sender: " << rsp.message().sender().nickname() << std::endl;
    std::cout << "message: " << rsp.message().message().string_message().content() << std::endl;
    for(int i = 0; i < rsp.target_id_list_size(); i++) {
        std::cout << "target: " << rsp.target_id_list(i) << std::endl;
    }
}

void image_message(const std::string &uid, const std::string &sid, const std::string &msg)
{
    auto channel = sm->choose(FLAGS_transmite_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgTransmitService_Stub stub(channel.get());
    lotso_im::NewMessageReq req;
    lotso_im::GetTransmitTargetRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_id(sid);
    req.mutable_message()->set_message_type(lotso_im::IMAGE);
    req.mutable_message()->mutable_image_message()->set_image_content(msg);

    brpc::Controller cntl ;
    stub.GetTransmitTarget(&cntl, &req, &rsp, nullptr); 
    if(cntl.Failed() == true)
    {
        std::cout << "Rpc 调用失败: " << cntl.ErrorText() << std::endl;
        return;
    }
    if(rsp.success() == false)
    {
        std::cout << rsp.errmsg() << std::endl;
        return;
    }
    std::cout << "msg_id: " << rsp.message().message_id() << std::endl;
    std::cout << "chat_session_id: " << rsp.message().chat_session_id() << std::endl;
    std::cout << "timestamp: " << rsp.message().timestamp() << std::endl;
    std::cout << "sender: " << rsp.message().sender().nickname() << std::endl;
    std::cout << "message: " << rsp.message().message().image_message().image_content() << std::endl;
    for(int i = 0; i < rsp.target_id_list_size(); i++) {
        std::cout << "target: " << rsp.target_id_list(i) << std::endl;
    }
}

void speech_message(const std::string &uid, const std::string &sid, const std::string &msg)
{
    auto channel = sm->choose(FLAGS_transmite_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgTransmitService_Stub stub(channel.get());
    lotso_im::NewMessageReq req;
    lotso_im::GetTransmitTargetRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_id(sid);
    req.mutable_message()->set_message_type(lotso_im::SPEECH);
    req.mutable_message()->mutable_speech_message()->set_file_contents(msg);

    brpc::Controller cntl ;
    stub.GetTransmitTarget(&cntl, &req, &rsp, nullptr); 
    if(cntl.Failed() == true)
    {
        std::cout << "Rpc 调用失败: " << cntl.ErrorText() << std::endl;
        return;
    }
    if(rsp.success() == false)
    {
        std::cout << rsp.errmsg() << std::endl;
        return;
    }
    std::cout << "msg_id: " << rsp.message().message_id() << std::endl;
    std::cout << "chat_session_id: " << rsp.message().chat_session_id() << std::endl;
    std::cout << "timestamp: " << rsp.message().timestamp() << std::endl;
    std::cout << "sender: " << rsp.message().sender().nickname() << std::endl;
    std::cout << "message: " << rsp.message().message().speech_message().file_contents() << std::endl;
    for(int i = 0; i < rsp.target_id_list_size(); i++) {
        std::cout << "target: " << rsp.target_id_list(i) << std::endl;
    }
}

void file_message(const std::string &uid, const std::string &sid, const std::string &file_name, const std::string &content)
{
    auto channel = sm->choose(FLAGS_transmite_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgTransmitService_Stub stub(channel.get());
    lotso_im::NewMessageReq req;
    lotso_im::GetTransmitTargetRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_id(sid);
    req.mutable_message()->set_message_type(lotso_im::FILE);
    req.mutable_message()->mutable_file_message()->set_file_size(content.size());
    req.mutable_message()->mutable_file_message()->set_file_name(file_name);
    req.mutable_message()->mutable_file_message()->set_file_contents(content);

    brpc::Controller cntl ;
    stub.GetTransmitTarget(&cntl, &req, &rsp, nullptr); 
    if(cntl.Failed() == true)
    {
        std::cout << "Rpc 调用失败: " << cntl.ErrorText() << std::endl;
        return;
    }
    if(rsp.success() == false)
    {
        std::cout << rsp.errmsg() << std::endl;
        return;
    }
    std::cout << "msg_id: " << rsp.message().message_id() << std::endl;
    std::cout << "chat_session_id: " << rsp.message().chat_session_id() << std::endl;
    std::cout << "timestamp: " << rsp.message().timestamp() << std::endl;
    std::cout << "sender: " << rsp.message().sender().nickname() << std::endl;
    std::cout << "file_name: " << rsp.message().message().file_message().file_name() << std::endl;
    std::cout << "file_size: " << rsp.message().message().file_message().file_size() << std::endl;
    std::cout << "message: " << rsp.message().message().file_message().file_contents() << std::endl;
    for(int i = 0; i < rsp.target_id_list_size(); i++) {
        std::cout << "target: " << rsp.target_id_list(i) << std::endl;
    }
}

int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    lotso_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    
    sm = std::make_shared<lotso_im::ServiceManager>();
    sm->declared(FLAGS_transmite_service);
    auto put_cb = std::bind(&lotso_im::ServiceManager::onServiceOnline, sm.get(), std::placeholders::_1, std::placeholders::_2);
    auto del_cb = std::bind(&lotso_im::ServiceManager::onServiceOffline, sm.get(), std::placeholders::_1, std::placeholders::_2);

    // 构造服务发现对象
    lotso_im::Discovery::ptr dclient = std::make_shared<lotso_im::Discovery>(FLAGS_etcd_host, FLAGS_base_service, put_cb, del_cb);

    // string_message("cdf3-5fb374c3-0000", "会话1", "吃饭了吗？");
    // string_message("0d34-1355e6bc-0000", "会话1", "吃的盖浇饭！！");
    // image_message("cdf3-5fb374c3-0000", "会话1", "可爱表情图片数据");
    // speech_message("cdf3-5fb374c3-0000", "会话1", "动听猪叫声数据");
    // file_message("cdf3-5fb374c3-0000", "会话1", "猪爸爸的文件名称", "猪爸爸的文件数据");
    file_message("cdf3-5fb374c3-0000", "aff0-5b2b4d3e-0000", "猪爸爸的文件名称", "猪爸爸的文件数据");
    return 0;
}

