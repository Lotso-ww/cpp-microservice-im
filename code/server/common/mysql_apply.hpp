#pragma once
#include "friend_apply.hxx"
#include "friend_apply-odb.hxx"
#include "logger.hpp"
#include <boost/date_time/posix_time/ptime.hpp>
#include <boost/date_time/posix_time/time_formatters.hpp>
#include <exception>
#include <memory>
#include <odb/database.hxx>
#include <odb/forward.hxx>
#include <odb/query.hxx>
#include <odb/result.hxx>
#include <odb/transaction.hxx>
#include <sstream>

namespace lotso_im {
class FriendApplyTable {
public: 
    using ptr = std::shared_ptr<FriendApplyTable>;
    FriendApplyTable(const std::shared_ptr<odb::core::database> &db): _db(db) {}
    ~FriendApplyTable() {}
    // 新增好友申请事件
    bool insert(FriendApply &ev)
    {
        try {
            odb::transaction trans(_db->begin());
            _db->persist(ev);
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("新增好友申请事件失败: {}-{}:{}! ", ev.user_id(), ev.peer_id(), e.what());
            return false;
        }
        return true;
    }
    // bool remove(const std::string &eid) -- 废弃
    // 删除好友申请事件
    bool remove(const std::string &uid, const std::string &pid)
    {
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<FriendApply> query;
            typedef odb::result<FriendApply> result;
            _db->erase_query<FriendApply>(query::user_id == uid && query::peer_id == pid);
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("删除好友申请事件失败: {}-{}:{}! ", uid, pid, e.what());
            return false;
        }
        return true;
    }
    // 判断关系是否已经申请过
    bool exists(const std::string &uid, const std::string &pid)
    {
        typedef odb::query<FriendApply> query;
        typedef odb::result<FriendApply> result;
        result r;
        bool flag = false;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<FriendApply> query;
            typedef odb::result<FriendApply> result;
            r = _db->query<FriendApply>(query::user_id == uid && query::peer_id == pid);
            flag = !r.empty();
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取申请事件失败: {}-{}:{}! ", uid, pid, e.what());
        }
        return flag;
    }
    // 获取当前指定用户的好友申请ID列表
    std::vector<std::string> apply_users(const std::string &uid)
    {
        std::vector<std::string> res;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<FriendApply> query;
            typedef odb::result<FriendApply> result;
            // 因为是在获取谁申请我为好友, 所以查询条件就是 query::peer_id == uid
            result r(_db->query<FriendApply>(query::peer_id == uid));
            for(result::iterator i(r.begin()); i != r.end(); i++)
            {
                res.push_back(i->user_id());
            }
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取用户{}的好友申请ID列表失败:{}! ", uid, e.what());
        }
        return res;
    }
private:
    std::shared_ptr<odb::core::database> _db;
};
}