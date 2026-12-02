#pragma once
#include <odb/forward.hxx>
#include <string>
#include <odb/nullable.hxx>
#include <odb/core.hxx>

namespace  lotso_im
{
#pragma db object table("friend_apply")
class FriendApply {
public:
    FriendApply() {} 
    FriendApply(const std::string &eid, const std::string &uid, const std::string &pid)
        : _event_id(eid)
        , _user_id(uid)
        , _peer_id(pid)
    {}

    std::string event_id() const { return _event_id; }
    void event_id(const std::string &eid) { _event_id = eid; }

    std::string user_id() const { return _user_id; }
    void user_id(const std::string &uid) { _user_id = uid; }

    std::string peer_id() const { return _peer_id; }
    void peer_id(const std::string &pid) { _peer_id = pid; }
private:
    friend class odb::access;
    #pragma db id auto
    unsigned long _id;
    #pragma db type("varchar(64)") index unique
    std::string _event_id;
    #pragma db type("varchar(64)") index unique
    std::string _user_id; // 我的id
    #pragma db type("varchar(64)") index unique
    std::string _peer_id; // 好友id
};
}