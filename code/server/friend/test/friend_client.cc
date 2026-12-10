#include "base.pb.h"    // protobuf 框架代码
#include "user.pb.h"    // protobuf 框架代码
#include "message.pb.h"    // protobuf 框架代码
#include "friend.pb.h"
#include "etcd.hpp"
#include "channel.hpp"
#include "utils.hpp"
#include <gflags/gflags.h>
#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

DEFINE_bool(run_mode, false, "程序的运行模式, false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

DEFINE_string(etcd_host, "http://127.0.0.1:2379", "服务注册中心地址");
DEFINE_string(base_service, "/service", "服务监控根目录");
DEFINE_string(friend_service, "/service/friend_service", "服务监控根目录");

lotso_im::ServiceManager::ptr sm;
void apply_test(const std::string &uid1, const std::string &uid2)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::FriendAddReq req;
    lotso_im::FriendAddRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid1);
    req.set_respondent_id(uid2);
    brpc::Controller cntl ;
    stub.FriendAdd(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
}
void get_apply_list(const std::string &uid1)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::GetPendingFriendEventListReq req;
    lotso_im::GetPendingFriendEventListRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid1);
    brpc::Controller cntl ;
    stub.GetPendingFriendEventList(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.event_size(); i++) {
        std::cout << "--------------------" << std::endl;
        std::cout << rsp.event(i).sender().user_id() << std::endl;
        std::cout << rsp.event(i).sender().nickname() << std::endl;
        std::cout << rsp.event(i).sender().avatar() << std::endl;
    }
}
void proces_apply_test(const std::string &uid, const std::string &aid, bool agree)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::FriendAddProcessReq req;
    lotso_im::FriendAddProcessRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_apply_user_id(aid);
    req.set_agree(agree);
    brpc::Controller cntl ;
    stub.FriendAddProcess(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    if(agree) {
        std::cout << rsp.new_session_id() << std::endl;
    }
}
void search_test(const std::string &uid, const std::string &skey)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::FriendSearchReq req;
    lotso_im::FriendSearchRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_search_key(skey);
    brpc::Controller cntl ;
    stub.FriendSearch(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.user_info_size(); i++) {
        std::cout << "--------------------------------" << std::endl;
        std::cout << rsp.user_info(i).user_id() << std::endl;
        std::cout << rsp.user_info(i).nickname() << std::endl;
        std::cout << rsp.user_info(i).avatar() << std::endl;
    }
}
void friend_list_test(const std::string &uid)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::GetFriendListReq req;
    lotso_im::GetFriendListRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    brpc::Controller cntl ;
    stub.GetFriendList(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.friend_list_size(); i++) {
        std::cout << "--------------------------------" << std::endl;
        std::cout << rsp.friend_list(i).user_id() << std::endl;
        std::cout << rsp.friend_list(i).nickname() << std::endl;
        std::cout << rsp.friend_list(i).avatar() << std::endl;
    }
}
void remove_test(const std::string &uid, const std::string &pid)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::FriendRemoveReq req;
    lotso_im::FriendRemoveRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_peer_id(pid);
    brpc::Controller cntl ;
    stub.FriendRemove(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
}
void create_session_test(const std::string &uid, const std::vector<std::string> &uidlist)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::ChatSessionCreateReq req;
    lotso_im::ChatSessionCreateRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_name("快乐一家人");
    for(auto &id : uidlist) {
        req.add_member_id_list(id);
    }
    brpc::Controller cntl ;
    stub.ChatSessionCreate(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
}
void cssmember_test(const std::string &uid, const std::string &cssid)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::GetChatSessionMemberReq req;
    lotso_im::GetChatSessionMemberRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    req.set_chat_session_id(cssid);
    brpc::Controller cntl ;
    stub.GetChatSessionMember(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.member_info_list_size(); i++) {
        std::cout << "--------------------------------" << std::endl;
        std::cout << rsp.member_info_list(i).user_id() << std::endl;
        std::cout << rsp.member_info_list(i).nickname() << std::endl;
        std::cout << rsp.member_info_list(i).avatar() << std::endl;
    }
}
void csslist_test(const std::string &uid)
{
    auto channel = sm->choose(FLAGS_friend_service);
    if(!channel)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return ;
    }
    lotso_im::FriendService_Stub stub(channel.get());
    lotso_im::GetChatSessionListReq req;
    lotso_im::GetChatSessionListRsp rsp;
    req.set_request_id(lotso_im::uuid());
    req.set_user_id(uid);
    brpc::Controller cntl ;
    stub.GetChatSessionList(&cntl, &req, &rsp, nullptr); 
    ASSERT_FALSE(cntl.Failed());
    ASSERT_TRUE(rsp.success());
    for(int i = 0; i < rsp.chat_session_info_list_size(); i++) {
        std::cout << "--------------------------------" << std::endl;
        std::cout << "-----会话信息-----" << std::endl;
        std::cout << rsp.chat_session_info_list(i).single_chat_friend_id() << std::endl;
        std::cout << rsp.chat_session_info_list(i).chat_session_id()<< std::endl;
        std::cout << rsp.chat_session_info_list(i).chat_session_name() << std::endl;
        std::cout << rsp.chat_session_info_list(i).avatar() << std::endl;
        std::cout << "-----消息内容-----" << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().message_id() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().chat_session_id() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().timestamp() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().sender().user_id() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().sender().nickname() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().sender().avatar() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().message().file_message().file_name() << std::endl;
        std::cout << rsp.chat_session_info_list(i).prev_message().message().file_message().file_contents() << std::endl;
    }
}
int main(int argc, char* argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    lotso_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    
    sm = std::make_shared<lotso_im::ServiceManager>();
    sm->declared(FLAGS_friend_service);
    auto put_cb = std::bind(&lotso_im::ServiceManager::onServiceOnline, sm.get(), std::placeholders::_1, std::placeholders::_2);
    auto del_cb = std::bind(&lotso_im::ServiceManager::onServiceOffline, sm.get(), std::placeholders::_1, std::placeholders::_2);

    lotso_im::Discovery::ptr dclient = std::make_shared<lotso_im::Discovery>(FLAGS_etcd_host, FLAGS_base_service, put_cb, del_cb);

    // 猪爸爸: "cdf3-5fb374c3-0000" 小猪佩奇: "7249-8d8737b0-0000" 小猪乔治: "dac2-837d691c-0001" 亲爱的猪妈妈: "0d34-1355e6bc-0000"
    // apply_test("cdf3-5fb374c3-0000", "0d34-1355e6bc-0000");
    // apply_test("7249-8d8737b0-0000", "0d34-1355e6bc-0000");
    // apply_test("dac2-837d691c-0001", "0d34-1355e6bc-0000");
    // get_apply_list("0d34-1355e6bc-0000");
    // proces_apply_test("0d34-1355e6bc-0000", "cdf3-5fb374c3-0000", true);
    // proces_apply_test("0d34-1355e6bc-0000", "7249-8d8737b0-0000", false);
    // proces_apply_test("0d34-1355e6bc-0000", "dac2-837d691c-0001", true);
    // search_test("0d34-1355e6bc-0000", "猪"); // 结果: 小猪佩奇
    // search_test("cdf3-5fb374c3-0000", "猪"); // 结果: 小猪佩奇, 小猪乔治
    // search_test("dac2-837d691c-0001", "猪"); // 结果:  小猪佩奇, 猪爸爸
    // search_test("7249-8d8737b0-0000", "乔治"); // 结果: 小猪乔治
    // search_test("7249-8d8737b0-0000", "猪"); // 结果: 小猪乔治, 猪爸爸, 亲爱的猪妈妈
    // std::cout << "*********************************" << std::endl;
    // friend_list_test("0d34-1355e6bc-0000");
    // std::cout << "+++++++++++++++++++++++++++++++++" << std::endl;
    // friend_list_test("cdf3-5fb374c3-0000" );
    // remove_test("0d34-1355e6bc-0000", "dac2-837d691c-0001");
    // std::vector<std::string> uidlist = {
    //     "cdf3-5fb374c3-0000",
    //     "7249-8d8737b0-0000",
    //     "dac2-837d691c-0001",
    //     "0d34-1355e6bc-0000"
    // };
    // create_session_test("cdf3-5fb374c3-0000", uidlist);
    // cssmember_test("cdf3-5fb374c3-0000", "a14b-ecafa6f4-0000");
    // std::cout << "+++++++++++++++++++++++++++++++++" << std::endl;
    // cssmember_test("0d34-1355e6bc-0000", "a14b-ecafa6f4-0000");
    csslist_test("0d34-1355e6bc-0000");
    return 0;
}