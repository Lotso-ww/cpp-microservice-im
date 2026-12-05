#pragma once
#include <odb/forward.hxx>
#include <string>
#include <odb/nullable.hxx>
#include <odb/core.hxx>
#include "chat_session_member.hxx"

namespace  lotso_im
{
enum class ChatSessionType {
    SINGLE = 1,
    GROUP = 2
};

#pragma db object table("chat_session")
class ChatSession {
public:
    ChatSession() {}
    ChatSession(const std::string &ssid, const std::string &ssname, const ChatSessionType &sstype)
        : _chat_session_id(ssid)
        , _chat_session_name(ssname)
        , _chat_session_type(sstype)
    {}

    std::string chat_session_id() const { return _chat_session_id; }
    void chat_session_id(const std::string &ssid) { _chat_session_id = ssid; }

    std::string chat_session_name() const { return _chat_session_name; }
    void chat_session_name(const std::string &ssname) { _chat_session_name = ssname; }

    ChatSessionType chat_session_type() const { return _chat_session_type; }
    void chat_session_type(ChatSessionType sstype) { _chat_session_type = sstype; }
private:
    friend class odb::access;
    #pragma db id auto
    unsigned long _id;
    #pragma db type("varchar(64)") index unique
    std::string _chat_session_id;
    #pragma db type("varchar(64)")
    std::string _chat_session_name;
    #pragma db type("tinyint")
    ChatSessionType _chat_session_type; // 1-单聊 2-群聊
};

// 运行时条件由调用方传入，例如:
//   css::chat_session_type == 1 && csm1::user_id == <我的uid> && csm1::user_id != csm2::user_id
#pragma db view object(ChatSession = css)\
                object(ChatSessionMember = csm1: csm1::_session_id == css::_chat_session_id)\
                object(ChatSessionMember = csm2: csm2::_session_id == css::_chat_session_id)\
                query((?))
struct SingleChatSession{
    #pragma db column(css::_chat_session_id)
    std::string chat_session_id;
    #pragma db column(csm2::_user_id)
    std::string friend_id;
};

// 运行时条件由调用方传入，例如: css::chat_session_type == 2
#pragma db view object(ChatSession = css)\
                object(ChatSessionMember = csm: csm::_session_id == css::_chat_session_id)\
                query((?))
struct GroupChatSession{
    #pragma db column(css::_chat_session_id)
    std::string chat_session_id;
    #pragma db column(css::_chat_session_name)
    std::string chat_session_name;
};

// css::chat_session_type == 1 && csm1::user_id == <我的uid> && csm2::user_id == <我的pid>
#pragma db view object(ChatSession = css)\
                object(ChatSessionMember = csm1: csm1::_session_id == css::_chat_session_id)\
                object(ChatSessionMember = csm2: csm2::_session_id == css::_chat_session_id)\
                query((?))
struct SingleChatSessionID{
    #pragma db column(css::_chat_session_id)
    std::string chat_session_id;
};
}