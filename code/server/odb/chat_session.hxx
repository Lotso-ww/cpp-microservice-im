#pragma once
#include <odb/forward.hxx>
#include <string>
#include <odb/nullable.hxx>
#include <odb/core.hxx>

namespace  lotso_im
{
#pragma db object table("chat_session")
class ChatSession {
public:
    ChatSession(const std::string &ssid, const std::string &ssname, const unsigned int &sstype)
        : _chat_session_id(ssid)
        , _chat_session_name(ssname)
        , _chat_session_type(sstype)
    {}

    std::string chat_session_id() const { return _chat_session_id; }
    void chat_session_id(const std::string &ssid) { _chat_session_id = ssid; }

    std::string chat_session_name() const { return _chat_session_name; }
    void chat_session_name(const std::string &ssname) { _chat_session_name = ssname; }

    unsigned char chat_session_type() const { return _chat_session_type; }
    void chat_session_type(unsigned char sstype) { _chat_session_type = sstype; }
private:
    friend class odb::access;
    #pragma db id auto
    unsigned long _id;
    #pragma db type("varchar(64)") index unique
    std::string _chat_session_id;
    #pragma db type("varchar(64)")
    std::string _chat_session_name;
    unsigned char _chat_session_type; // 1-单聊 2-群聊
};
}