#include "base.pb.h"
#include "user.pb.h"
#include "message.pb.h"
#include "etcd.hpp"
#include "channel.hpp"
#include "utils.hpp"
#include <boost/date_time/posix_time/conversion.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/date_time/posix_time/ptime.hpp>
#include <gflags/gflags.h>
#include <gtest/gtest.h>
#include <iostream>
#include <thread>

DEFINE_bool(run_mode, false, "程序的运行模式, false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

DEFINE_string(etcd_host, "http://127.0.0.1:2379", "服务注册中心地址");
DEFINE_string(base_service, "/service", "服务监控根目录");
DEFINE_string(message_service, "/service/message_service", "服务监控根目录");

lotso_im::ServiceManager::ptr sm;

// 获取对应时间内的消息
void range_test(const std::string &ssid, const boost::posix_time::ptime &stime, const boost::posix_time::ptime &etime)
{
    auto channel = sm->choose(FLAGS_message_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgStorageService_Stub stub(channel.get());
    lotso_im::GetHistoryMsgReq req;
    lotso_im::GetHistoryMsgRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_chat_session_id(ssid);
    req.set_start_time(boost::posix_time::to_time_t(stime));
    req.set_over_time(boost::posix_time::to_time_t(etime));
    brpc::Controller cntl ;
    stub.GetHistoryMsg(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.msg_list_size(); i++)
    {
        std::cout << "---------------------------------------------------" << std::endl;
        auto msg = rsp.msg_list(i);
        std::cout << msg.message_id() << std::endl;
        std::cout << msg.chat_session_id() << std::endl;
        std::cout << msg.timestamp() << std::endl;
        std::cout << msg.sender().user_id() << std::endl;
        std::cout << msg.sender().nickname() << std::endl;
        std::cout << msg.sender().avatar() << std::endl;
        auto message_type = msg.message().message_type();
        if(message_type == lotso_im::MessageType::STRING) {
            std::cout << "文本消息: " << msg.message().string_message().content() << std::endl;
        } else if(message_type == lotso_im::MessageType::IMAGE) {
            std::cout << "图片消息: " << msg.message().image_message().image_content() << std::endl;
        } else if(message_type == lotso_im::MessageType::FILE) {
            std::cout << "文本名称: " << msg.message().file_message().file_name() << std::endl;
            std::cout << "文件消息: " <<msg.message().file_message().file_contents() << std::endl;
        } else if(message_type == lotso_im::MessageType::SPEECH) {
            std::cout << "语音消息: " << msg.message().speech_message().file_contents() << std::endl;
        } else {
            std::cout << "消息类型不存在" << std::endl;
        }
    }
}

// 获取最近N条消息
void recent_test(const std::string &ssid, int count)
{
    auto channel = sm->choose(FLAGS_message_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgStorageService_Stub stub(channel.get());
    lotso_im::GetRecentMsgReq req;
    lotso_im::GetRecentMsgRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_chat_session_id(ssid);
    req.set_msg_count(count);
    brpc::Controller cntl ;
    stub.GetRecentMsg(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.msg_list_size(); i++)
    {
        std::cout << "---------------------------------------------------" << std::endl;
        auto msg = rsp.msg_list(i);
        std::cout << msg.message_id() << std::endl;
        std::cout << msg.chat_session_id() << std::endl;
        std::cout << msg.timestamp() << std::endl;
        std::cout << msg.sender().user_id() << std::endl;
        std::cout << msg.sender().nickname() << std::endl;
        std::cout << msg.sender().avatar() << std::endl;
        auto message_type = msg.message().message_type();
        if(message_type == lotso_im::MessageType::STRING) {
            std::cout << "文本消息: " << msg.message().string_message().content() << std::endl;
        } else if(message_type == lotso_im::MessageType::IMAGE) {
            std::cout << "图片消息: " << msg.message().image_message().image_content() << std::endl;
        } else if(message_type == lotso_im::MessageType::FILE) {
            std::cout << "文本名称: " << msg.message().file_message().file_name() << std::endl;
            std::cout << "文件消息: " <<msg.message().file_message().file_contents() << std::endl;
        } else if(message_type == lotso_im::MessageType::SPEECH) {
            std::cout << "语音消息: " << msg.message().speech_message().file_contents() << std::endl;
        } else {
            std::cout << "消息类型不存在" << std::endl;
        }
    }
}

// 消息搜索
void search_test(const std::string &ssid, const std::string &key)
{
    auto channel = sm->choose(FLAGS_message_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::MsgStorageService_Stub stub(channel.get());
    lotso_im::MsgSearchReq req;
    lotso_im::MsgSearchRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_chat_session_id(ssid);
    req.set_search_key(key);
    brpc::Controller cntl ;
    stub.MsgSearch(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.msg_list_size(); i++)
    {
        std::cout << "---------------------------------------------------" << std::endl;
        auto msg = rsp.msg_list(i);
        std::cout << msg.message_id() << std::endl;
        std::cout << msg.chat_session_id() << std::endl;
        std::cout << msg.timestamp() << std::endl;
        std::cout << msg.sender().user_id() << std::endl;
        std::cout << msg.sender().nickname() << std::endl;
        std::cout << msg.sender().avatar() << std::endl;
        auto message_type = msg.message().message_type();
        if(message_type == lotso_im::MessageType::STRING) {
            std::cout << "文本消息: " << msg.message().string_message().content() << std::endl;
        } else if(message_type == lotso_im::MessageType::IMAGE) {
            std::cout << "图片消息: " << msg.message().image_message().image_content() << std::endl;
        } else if(message_type == lotso_im::MessageType::FILE) {
            std::cout << "文本名称: " << msg.message().file_message().file_name() << std::endl;
            std::cout << "文件消息: " <<msg.message().file_message().file_contents() << std::endl;
        } else if(message_type == lotso_im::MessageType::SPEECH) {
            std::cout << "语音消息: " << msg.message().speech_message().file_contents() << std::endl;
        } else {
            std::cout << "消息类型不存在" << std::endl;
        }
    }
}

int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    lotso_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    
    sm = std::make_shared<lotso_im::ServiceManager>();
    sm->declared(FLAGS_message_service);
    auto put_cb = std::bind(&lotso_im::ServiceManager::onServiceOnline, sm.get(), std::placeholders::_1, std::placeholders::_2);
    auto del_cb = std::bind(&lotso_im::ServiceManager::onServiceOffline, sm.get(), std::placeholders::_1, std::placeholders::_2);

    lotso_im::Discovery::ptr dclient = std::make_shared<lotso_im::Discovery>(FLAGS_etcd_host, FLAGS_base_service, put_cb, del_cb);

    boost::posix_time::ptime stime(boost::posix_time::time_from_string("2026-11-30 04:03:51"));
    boost::posix_time::ptime etime(boost::posix_time::time_from_string("2026-12-04 04:03:51"));
    range_test("会话1", stime, etime);
    recent_test("会话1", 2);
    search_test("会话1", "盖浇");
    return 0;
}