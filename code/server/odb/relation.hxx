#pragma once
#include <odb/forward.hxx>
#include <string>
#include <odb/nullable.hxx>
#include <odb/core.hxx>

namespace  lotso_im
{
#pragma db object table("relation")
class Relation {
public:
    Relation() {}
    Relation(const std::string &uid, const std::string &pid)
        : _user_id(uid)
        , _peer_id(pid)
    {}

    std::string user_id() const { return _user_id; }
    void user_id(const std::string &uid) { _user_id = uid; }

    std::string peer_id() const { return _peer_id; }
    void peer_id(const std::string &pid) { _peer_id = pid; }
private:
    friend class odb::access;
    #pragma db id auto
    unsigned long _id;
    #pragma db type("varchar(64)") index unique
    std::string _user_id; // 我的id
    #pragma db type("varchar(64)")
    std::string _peer_id; // 好友id
};
}