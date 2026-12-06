#include "../../../common/mysql_factory.hpp"
#include "../../../common/mysql_chat_session.hpp"
#include "../../../odb/chat_session.hxx"
#include "../../../common/mysql_apply.hpp"
#include "../../../odb/friend_apply.hxx"
#include "../../../common/mysql_relation.hpp"
#include "../../../odb/relation.hxx"
#include <memory>
#include <iostream>
#include <gflags/gflags.h>
#include <vector>

DEFINE_bool(run_mode, false, "程序的运行模式, false-调试； true-发布；");
DEFINE_string(log_file, "", "发布模式下，用于指定日志的输出文件");
DEFINE_int32(log_level, 0, "发布模式下，用于指定日志输出等级");

// 关系表操作的测试
void r_insert_test(lotso_im::RelationTable &tb)
{
    tb.insert("用户ID1", "用户ID2");
    tb.insert("用户ID1", "用户ID3");
}
void r_select_test(lotso_im::RelationTable &tb)
{
    auto ret = tb.friends("用户ID1");
    for(auto &uid : ret)
    {
        std::cout << uid << std::endl;
    }
}
void r_remove_test(lotso_im::RelationTable &tb)
{
    tb.remove("用户ID1", "用户ID2");
}
void r_exists_test(lotso_im::RelationTable &tb)
{
    std::cout << tb.exists("用户ID2", "用户ID1") << std::endl;
    std::cout << tb.exists("用户ID3", "用户ID1") << std::endl;
}
// 好友申请表
void a_insert_test(lotso_im::FriendApplyTable &tb)
{
    lotso_im::FriendApply fa1("uuid1", "用户ID1", "用户ID2");
    tb.insert(fa1);

    lotso_im::FriendApply fa2("uuid2", "用户ID1", "用户ID3");
    tb.insert(fa2);

    lotso_im::FriendApply fa3("uuid3", "用户ID2", "用户ID3");
    tb.insert(fa3);
}
void a_select_test(lotso_im::FriendApplyTable &tb)
{
    auto ret = tb.apply_users("用户ID3");
    for(auto &uid : ret)
    {
        std::cout << uid << std::endl;
    }
}
void a_remove_test(lotso_im::FriendApplyTable &tb)
{
    tb.remove("用户ID1", "用户ID3");
}
void a_exist_test(lotso_im::FriendApplyTable &tb) 
{
    // 预期结果 1 0 1 0
    std::cout << tb.exists("用户ID2", "用户ID3") << std::endl;
    std::cout << tb.exists("用户ID1", "用户ID3") << std::endl;
    std::cout << tb.exists("用户ID1", "用户ID2") << std::endl;
    std::cout << tb.exists("用户ID2", "用户ID1") << std::endl;
}
// 会话信息表
void c_insert_test(lotso_im::ChatSessionTable &tb)
{
    lotso_im::ChatSession cs1("会话1", "会话名称1", lotso_im::ChatSessionType::SINGLE);
    tb.insert(cs1);
    lotso_im::ChatSession cs2("会话2", "会话名称2", lotso_im::ChatSessionType::GROUP);
    tb.insert(cs2);
}
void c_select_test(lotso_im::ChatSessionTable &tb)
{
    auto info = tb.select("会话2");
    if(info != nullptr)
    {
        std::cout << info->chat_session_id() << std::endl;
        std::cout << info->chat_session_name() << std::endl;
        std::cout << (int)info->chat_session_type() << std::endl;
    }
}
void c_single_test(lotso_im::ChatSessionTable &tb)
{
    auto ret = tb.singleChatSession("cdf3-5fb374c3-0000");
    for(auto &it : ret)
    {
        std::cout << it.chat_session_id << std::endl;
        std::cout << it.friend_id << std::endl;
    }
}
void c_group_test(lotso_im::ChatSessionTable &tb)
{
    auto ret = tb.groupChatSession("用户ID1");
    for(auto &it : ret)
    {
        std::cout << it.chat_session_id << std::endl;
        std::cout << it.chat_session_name << std::endl;
    }
}
void c_remove_test(lotso_im::ChatSessionTable &tb)
{
    tb.remove("会话3");
    tb.remove("会话4");
}
void c_remove_test2(lotso_im::ChatSessionTable &tb)
{
    tb.remove("cdf3-5fb374c3-0000", "0d34-1355e6bc-0000");
}
int main(int argc, char *argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    lotso_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    auto db = lotso_im::ODBFactory::create("imuser", "imuser_666", "127.0.0.1", "my_im", "utf8", 0, 1);
    lotso_im::ChatSessionTable cst(db);
    lotso_im::FriendApplyTable fat(db);
    lotso_im::RelationTable rt(db);
    // r_insert_test(rt);
    // r_select_test(rt);
    // r_remove_test(rt);
    // r_exists_test(rt);
    // a_insert_test(fat);
    // a_select_test(fat);
    // a_remove_test(fat);
    // a_exist_test(fat);
    // c_insert_test(cst);
    // c_select_test(cst);
    // c_single_test(cst);
    // std::cout << "--------------------------" << std::endl;
    // c_group_test(cst);
    // c_remove_test(cst);
    c_remove_test2(cst);
    return 0;
}