// TU 9, 0x0013dc0..0x0014705, 18 functions.
// Original path unknown: no source-path string; the `common` module label is
// low-confidence neighbour interpolation. Reconstructed by codex-third.

#include <stdint.h>

struct Unk_0013dc0 {
    uint8_t m_00[0x50];
    uint32_t m_50;
    float m_54;
    float m_58;
};

static int32_t &entry_int(Unk_0013dc0 *self, uint32_t index, uint32_t offset) {
    uint64_t *slot = reinterpret_cast<uint64_t *>(self) + uint64_t(index) * 5;
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(slot) + offset);
}

static float &entry_float(Unk_0013dc0 *self, uint32_t index, uint32_t offset) {
    uint64_t *slot = reinterpret_cast<uint64_t *>(self) + uint64_t(index) * 5;
    return *reinterpret_cast<float *>(reinterpret_cast<uint8_t *>(slot) + offset);
}

// @func 0x00014610
int32_t sub_0014610(Unk_0013dc0 *self) {
    return entry_int(self, self->m_50, 0x10);
}

// @func 0x00014620
int32_t sub_0014620(Unk_0013dc0 *self) {
    return entry_int(self, 1u - self->m_50, 0x10);
}

// @func 0x00014680
void sub_0014680(Unk_0013dc0 *self, float value) {
    entry_float(self, self->m_50, 0x1c) = value;
}

// @func 0x00014690
float sub_0014690(Unk_0013dc0 *self) {
    return entry_float(self, self->m_50, 0x1c);
}

// @func 0x000146a0
void sub_00146a0(Unk_0013dc0 *self, float value) {
    entry_float(self, self->m_50, 0x20) = value;
}

// @func 0x000146b0
float sub_00146b0(Unk_0013dc0 *self) {
    return entry_float(self, self->m_50, 0x20);
}

// @func 0x000146c0
void sub_00146c0(Unk_0013dc0 *self, float value) {
    self->m_54 = value;
}

// @func 0x000146d0
float sub_00146d0(Unk_0013dc0 *self) {
    return self->m_54;
}

// @func 0x000146e0
void sub_00146e0(Unk_0013dc0 *self, float value) {
    self->m_58 = value;
}

// @func 0x000146f0
float sub_00146f0(Unk_0013dc0 *self) {
    return self->m_58;
}

#include "unk/sfx-process.h"
#include "unk/startup.h"
#include <float.h>
#include <math.h>
#include <string.h>
// Two sound processes crossfade on the game clock. The per-slot controls at
// +0x1c and +0x20 feed separate messages (multiplicative and additive).
struct Fade9 {
    Unk_ProcessHandleRec* rec;
    U32 id,pad,sound;
    float start,duration,gain,offset;
};
static_assert(sizeof(Fade9)==40,"slot");
static Fade9& slot9(Unk_0013dc0* p,U32 i) { return ((Fade9*)p->m_00)[i]; }
static float now9() { return *(I32*)((U8*)g_156a480+0xa0)/300.f; }
static Process* sound9(Fade9& s) { return Unk_ProcessFromHandle(s.rec,s.id); }
static void message9(Process* p,U32 msg,const float* value=nullptr) {
    Unk_BoxedValue result,params[4]={};
    if(value) {memcpy(&params[0].m_value,value,4);params[0].m_type=6;}
    sub_0a71ca0(&result,nullptr,0,msg,p->m_pHandle,p->field_8c,params,params+1,params+2,params+3);
}

// @func 0x00013e70
void sub_0013e70(Unk_0013dc0* p,U32 i) {
    auto& s=slot9(p,i);
    if(auto proc=sound9(s)) message9(proc,0xc3564d6e);
    s.rec=nullptr;
    s.id=s.sound=0;
    s.start=FLT_MAX;
    s.duration=s.gain=s.offset=0;
}

// @func 0x00013e10
void sub_0013e10(Unk_0013dc0* p) { sub_0013e70(p,0);sub_0013e70(p,1); }

// @func 0x00013e40
void sub_0013e40(Unk_0013dc0* p) { sub_0013e70(p,0);sub_0013e70(p,1); }

// @func 0x00013dc0
void sub_0013dc0(Unk_0013dc0* p) {
    for(int i=0;i<2;++i) {slot9(p,i).rec=nullptr;slot9(p,i).id=0;}
    p->m_50=0;
    p->m_54=1;
    p->m_58=0;
    sub_0013e10(p);
}

// @func 0x00014150
void sub_0014150(Unk_0013dc0* p) {
    auto& current=slot9(p,p->m_50);
    auto& old=slot9(p,1-p->m_50);
    Process* a=sound9(current);
    Process* b=sound9(old);
    float t=1;
    if(current.duration!=0) {
        t=(now9()-current.start)/current.duration;
        if(t>=1) {
            current.duration=0;
            sub_0013e70(p,1-p->m_50);
            b=nullptr;
            t=1;
        }
    }
    auto send=[&](Process* proc,Fade9& s,float factor) {
        float gain=factor*s.gain*p->m_54, offset=s.offset+p->m_58;
        message9(proc,0x019fe6d8,&gain);
        message9(proc,0x98d1427e,&offset);
    };
    float angle=t*1.57079637f;
    if(a) send(a,current,sinf(angle));
    if(b) send(b,old,cosf(angle));
}

// @func 0x00013fd0
void sub_0013fd0(Unk_0013dc0* p,U32 id,float duration,U32 flags,Process* parent,U32 key) {
    if(slot9(p,p->m_50).sound==id) return;
    U32 next=1-p->m_50;
    sub_0013e70(p,next);
    auto& s=slot9(p,next);
    s.sound=id;
    s.start=now9();
    s.duration=duration;
    s.gain=1;
    s.offset=0;
    if(id) {
        Unk_ProcessHandle h={};
        if(parent) {h.m_pRec=parent->m_pHandle;h.m_id=parent->field_8c;}
        alignas(16) U8 info[0x220];
        sub_0702e10((Unk_SfxSpawnInfo*)info,id,h,(U8)flags,key?key:0x19d64d2a,3);
        auto proc=sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        s.rec=proc?proc->m_pHandle:nullptr;
        s.id=proc?proc->field_8c:0;
    }
    if(duration<=1.f/30) {
        sub_0013e70(p,p->m_50);
        s.duration=0;
    }
    p->m_50=next;
    sub_0014150(p);
}

// @func 0x00014640
float sub_0014640(Unk_0013dc0* p) {
    auto& s=slot9(p,p->m_50);
    return s.sound?now9()-s.start:0;
}

// @func 0x00014700
void sub_0014700(Unk_0013dc0* p) {sub_0014150(p);}
