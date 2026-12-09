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
    proces_apply_test("0d34-1355e6bc-0000", "cdf3-5fb374c3-0000", true);
    proces_apply_test("0d34-1355e6bc-0000", "7249-8d8737b0-0000", false);
    proces_apply_test("0d34-1355e6bc-0000", "dac2-837d691c-0001", true);
    return 0;
}