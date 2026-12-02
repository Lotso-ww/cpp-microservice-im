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
    a_insert_test(fat);
    return 0;
}