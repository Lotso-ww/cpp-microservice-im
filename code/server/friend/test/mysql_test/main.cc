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

int main(int argc, char *argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    lotso_im::init_logger(FLAGS_run_mode, FLAGS_log_file, FLAGS_log_level);
    auto db = lotso_im::ODBFactory::create("imuser", "imuser_666", "127.0.0.1", "my_im", "utf8", 0, 1);
    lotso_im::ChatSessionTable cst(db);
    lotso_im::FriendApplyTable fat(db);
    lotso_im::RelationTable rt(db);
    return 0;
}