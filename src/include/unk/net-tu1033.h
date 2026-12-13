#pragma once
#include "unk/sce-net.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include <string.h>

extern uint8_t g_16f12d0;
void sub_09a2760(uint64_t*);
void sub_099dc00(uint8_t*);
void sub_099dcc0(uint8_t*);

namespace Unk_SessionUpdate {
template<class T> inline T& at(uint8_t* p,int offset) {
    return *reinterpret_cast<T*>(p+offset);
}
inline float seconds() {
    uint64_t ticks=__builtin_ia32_rdtsc()-g_1b76778;
    uint64_t frequency=g_153d958;
    return float(ticks/frequency)+float(ticks%frequency)/float(frequency);
}
inline void pulse() {
    sub_0c84ff0(22,1);
    sub_0c84ff0(22,0);
}
inline void addMember(Unk_NetSession* room,uint8_t* data,uint64_t stamp,bool local,bool host) {
    Unk_NetSessionBlob blob;
    blob.field_10=data+40;
    blob.field_18=data[39];
    Unk_NetSessionMemberDesc desc={};
    desc.field_08=stamp;
    memcpy(&desc.field_10,data,36);
    desc.field_38=at<uint16_t>(data,36);
    desc.field_3b=data[38];
    desc.field_48=&blob;
    desc.field_50=1;
    sub_09a04b0(room,&desc,local,host);
}
inline void joined(uint8_t* msg,uint64_t stamp) {
    auto* room=GetSessionForSessionId(at<int32_t>(msg,8));
    pulse();
    room->vf_30();
    room->field_18=at<uint64_t>(msg,0x10);
    room->field_208=at<uint16_t>(msg,0x18);
    for (int i=0;i<at<uint16_t>(msg,0x1a);++i) {
        uint8_t* member=msg+0xa0+0x68*i;
        uint16_t id=at<uint16_t>(member,36);
        addMember(room,member,stamp,id==at<uint16_t>(msg,14),id==at<uint16_t>(msg,12));
    }
    if (!room->field_b8) {
        if (room->field_18) {
            room->field_c0=1;
            room->field_bc=0;
            room->vf_38();
        } else {
            pulse();
            room->field_bc=-1;
            room->field_c0=0;
        }
        room->field_b8=true;
    }
    if (!room->field_a1) {
        room->vf_28();
        room->field_a1=true;
    }
}
inline void searchResult(uint8_t* msg) {
    auto* room=GetSessionForSessionId(at<int32_t>(msg,8));
    room->field_b4=0;
    room->field_b0=true;
    for (uint32_t i=0;i<at<uint32_t>(msg,12);++i) {
        auto* src=msg+16+i*56;
        auto* dst=room->pad_214+4+i*56;
        at<uint64_t>(dst,0)=at<uint64_t>(src,0);
        memcpy(dst+8,src+20,36);
        at<uint32_t>(dst,44)=at<uint16_t>(src,12);
        at<uint32_t>(dst,52)=at<uint16_t>(src,16);
        ++room->field_210;
    }
}
}
