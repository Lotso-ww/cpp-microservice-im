#pragma once
#include "relation.hxx"
#include "relation-odb.hxx"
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
#include <string>
#include <vector>


namespace lotso_im {
class RelationTable {
public: 
    using ptr = std::shared_ptr<RelationTable>;
    RelationTable(const std::shared_ptr<odb::core::database> &db): _db(db) {}
    ~RelationTable() {}
    // 新增好友关系
    bool insert(const std::string &uid, const std::string &pid)
    {
        try {
            Relation r1(uid, pid);
            Relation r2(pid, uid);
            odb::transaction trans(_db->begin());
            _db->persist(r1);
            _db->persist(r2);
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("新增好友关系失败: {}-{}:{}! ", uid, pid, e.what());
            return false;
        }
        return true;
    }
    // 移除好友关系
    bool remove(const std::string &uid, const std::string &pid)
    {
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<Relation> query;
            typedef odb::result<Relation> result;
            _db->erase_query<Relation>(query::user_id == uid && query::peer_id == pid);
            _db->erase_query<Relation>(query::user_id == pid && query::peer_id == uid);
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("删除好友关系失败: {}-{}:{}! ", uid, pid, e.what());
            return false;
        }
        return true;
    }
    // 判断关系是否存在
    bool exists(const std::string &uid, const std::string &pid)
    {
        typedef odb::query<Relation> query;
        typedef odb::result<Relation> result;
        result r;
        bool flag = false;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<Relation> query;
            typedef odb::result<Relation> result;
            r = _db->query<Relation>(query::user_id == uid && query::peer_id == pid);
            flag = !r.empty();
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取用户好友关系失败: {}-{}:{}! ", uid, pid, e.what());
        }
        return flag;
    }
    // 获取指定用户的好友ID列表
    std::vector<std::string> friends(const std::string &uid)
    {
        std::vector<std::string> res;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<Relation> query;
            typedef odb::result<Relation> result;
            result r(_db->query<Relation>(query::user_id == uid));
            for(result::iterator i(r.begin()); i != r.end(); i++)
            {
                res.push_back(i->peer_id());
            }
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取用户-{} 好友ID列表失败:{}! ", uid, e.what());
        }
        return res;
    }
private:
    std::shared_ptr<odb::core::database> _db;
};
}