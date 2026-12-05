#pragma once
#include "chat_session.hxx"
#include "chat_session-odb.hxx"
#include "chat_session_member.hxx"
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
#include <string>
#include <vector>


namespace lotso_im {
class ChatSessionTable {
public: 
    using ptr = std::shared_ptr<ChatSessionTable>;
    ChatSessionTable(const std::shared_ptr<odb::core::database> &db): _db(db) {}
    ~ChatSessionTable() {}
    // 新增会话
    bool insert(ChatSession &cs)
    {
        try {
            odb::transaction trans(_db->begin());
            _db->persist(cs);
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("新增会话失败: {}:{}! ", cs.chat_session_name(), e.what());
            return false;
        }
        return true;
    }
    // 删除会话
    bool remove(const std::string &ssid)
    {
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<ChatSession> query;
            typedef odb::result<ChatSession> result;
            _db->erase_query<ChatSession>(query::chat_session_id == ssid);
            typedef odb::query<ChatSessionMember> mquery;
            _db->erase_query<ChatSessionMember>(mquery::session_id == ssid); // 我们这里需要把对应的会话成员表中的信息也删除掉才是合理的
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("删除会话失败: {}:{}! ", ssid, e.what());
            return false;
        }
        return true;
    }
        bool remove(const std::string &uid, const std::string &pid)
    {
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<SingleChatSession> ID_query;
            typedef odb::result<SingleChatSession> ID_result;
            auto ret = _db->query_one<SingleChatSession>(ID_query::css::chat_session_type == ChatSessionType::SINGLE && 
                ID_query::csm1::user_id == uid && ID_query::csm2::user_id == pid);
            if (!ret) {
                LOG_WARN("会话不存在: {} - {}", uid, pid);
                return false;   // 或视为幂等成功 return true
            }
            std::string cssid = ret->chat_session_id;
            typedef odb::query<ChatSession> query;
            typedef odb::result<ChatSession> result;
            _db->erase_query<ChatSession>(query::chat_session_id == cssid);
            typedef odb::query<ChatSessionMember> mquery;
            _db->erase_query<ChatSessionMember>(mquery::session_id == cssid); // 我们这里需要把对应的会话成员表中的信息也删除掉才是合理的
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("删除会话失败: {}-{}:{}! ", uid, pid, e.what());
            return false;
        }
        return true;
    }
    // 选择会话
    std::shared_ptr<ChatSession> select(const std::string &ssid)
    {
        std::shared_ptr<ChatSession> res;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<ChatSession> query;
            typedef odb::result<ChatSession> result;
            res = std::shared_ptr<ChatSession>(_db->query_one<ChatSession>(query::chat_session_id == ssid));
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("根据会话ID查询会话信息失败: {}:{}! ", ssid, e.what());
        }
        return res;
    }
    // 获取用户的单聊会话
    std::vector<SingleChatSession> singleChatSession(const std::string &uid)
    {
        std::vector<SingleChatSession> res;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<SingleChatSession> query;
            typedef odb::result<SingleChatSession> result;
            result r(_db->query<SingleChatSession>(query::css::chat_session_type == ChatSessionType::SINGLE &&
                query::csm1::user_id == uid && query::csm1::user_id != query::csm2::user_id
            ));
            for(result::iterator i(r.begin()); i != r.end(); i++)
            {
                res.push_back(*i);
            }
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取用户 {} 的单聊会话失败: {}! ", uid, e.what());
        }
        return res;
    }
    // 获取用户的群聊会话
    std::vector<GroupChatSession> groupChatSession(const std::string &uid)
    {
        std::vector<GroupChatSession> res;
        try {
            odb::transaction trans(_db->begin());
            typedef odb::query<GroupChatSession> query;
            typedef odb::result<GroupChatSession> result;
            result r(_db->query<GroupChatSession>(query::css::chat_session_type == ChatSessionType::GROUP &&
                query::csm::user_id == uid
            ));
            for(result::iterator i(r.begin()); i != r.end(); i++)
            {
                res.push_back(*i);
            }
            trans.commit();
        } catch (const std::exception &e) {
            LOG_ERROR("获取用户 {} 的群聊会话失败: {}! ", uid, e.what());
        }
        return res;
    }
private:
    std::shared_ptr<odb::core::database> _db;
};
}