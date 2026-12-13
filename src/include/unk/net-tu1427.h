#pragma once
#include "unk/sce-net.h"
#include <string.h>

inline void* operator new(size_t,void* p) noexcept { return p; }

namespace Unk_LanHost {
using Host=Unk_0c1bc50;
struct Member {
    Unk_NpId id;
    uint32_t number,kind;
    uint8_t pad2c[8];
    uint32_t size;
    uint8_t data[64];
    uint8_t active,joined,flag;
    uint8_t pad7b[5];
    Unk_9a7fb0 socket;
    int32_t bytes;
    uint8_t buffer[0x800];
    uint8_t pad8cc[4];
};
struct State {
    uint32_t next;
    uint16_t field04;
    uint8_t pad06[10];
    uint64_t session;
    Unk_9a7fb0 listener;
    int32_t mode;
    int32_t addresses[16];
    Member members[16];
};
static_assert(sizeof(Member)==0x8d0 && sizeof(State)==sizeof(Host),"session layout");
struct Record {
    Unk_NpId id;
    Unk_NetAddress address;
    uint16_t number;
    uint8_t kind,size,self,flag;
    uint8_t data[64];
};
struct Header {
    uint32_t type;
    uint16_t number;
    uint64_t session;
};
struct Roster {
    Header header;
    uint16_t field10,count;
    // The wire message holds ten records. Allow storage for all sixteen slots
    // visited by the encoder, keeping the transmitted size at 0x518.
    Record entries[16];
};
struct Joined { Header header; Record record; };
struct Left { Header header; Unk_NpId id; };
struct Update { Header header; uint32_t size; uint8_t data[64]; };
static_assert(sizeof(Record)==128 && __builtin_offsetof(Roster,entries)==24,"roster");
static_assert(sizeof(Joined)==0x90 && sizeof(Left)==0x38 && sizeof(Update)==0x58,"messages");

inline bool ready(const Member& m) { return m.active && m.joined; }
inline void encode(Record& r,const Member& m,bool self)
{
    r.id=m.id;
    r.address.ip=m.socket.m_addr.ip;
    r.address.port=m.socket.m_addr.port;
    r.number=m.number;
    r.kind=m.kind;
    r.size=m.size;
    memcpy(r.data,m.data,64);
    r.self=self;
    r.flag=m.flag;
}
inline uint32_t word(const uint8_t* src)
{
    uint32_t value;
    memcpy(&value,src,sizeof value);
    return value;
}
}
int sub_0c1ce90(Unk_LanHost::Host*,const Unk_NetAddress*);
