// Original path absent. game/anim from neighbour-interpolation+call-graph
// TU 325, 0x027fb30..0x0280117, 13 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-pair.h"

struct Gesture325 {
    void** vt;
    Process* owner;
    Unk_SsAction action;
    Unk_GestureAnimTrack current;
    Unk_SsAnimateSimple* controller(U32 type) {
        auto npc=sub_0095ba0(owner);
        if (!npc) return nullptr;
        auto controls=at<void*>(npc,0x610);
        return controls?simple325(controls,type):nullptr;
    }
};
static_assert(sizeof(Gesture325)==0x60,"gesture controller size");
struct Wait325 { Unk_SsGroupInstance* group; U32 arg; };
static bool hasGesture325(void* p,U32 type) {
    auto def=sub_027ec80(vf<U32>(p,0x60));
    return def && at<U32>((void*)def,0x80)==type;
}

// @func 0x0027fb30
bool sub_027fb30(void* p) { return hasGesture325(p,0xe83a8507); }

// @func 0x0027fb60
bool sub_027fb60(void* p) { return hasGesture325(p,0xa399fa92); }

// @func 0x0027fb90
Gesture325* sub_027fb90() {
    auto p=(Gesture325*)operator new(0x60);
    p->vt=vt_149b6f8+2;
    sub_076e9c0(&p->action);
    new(&p->current) Unk_GestureAnimTrack;
    return p;
}

// @func 0x0027fbf0
void sub_027fbf0(Gesture325*) {}

// @func 0x0027fc00
void sub_027fc00(Gesture325* p) {operator delete(p);}

// @func 0x0027fc10
void sub_027fc10(Gesture325* p,I64 delta,U64 low,U64 high) {
    U64 addr=(U64)p->owner;
    if (addr && addr>=low && addr<high) p->owner=(Process*)(addr+delta);
}

// @func 0x0027fc50
U32 sub_027fc50(Gesture325* p) {return p->current.m_20;}
static bool active325(void* p) {return at<U8>(p,0x34)&2;}

// @func 0x0027fc60
float sub_027fc60(Gesture325* p,void* control) {
    if (!vf<U32>(p,0x60)) return -1;
    auto a=p->controller(25);
    auto b=p->controller(26);
    if (!a || !b) return -1;
    auto selected=active325(a)?a:active325(b)?b:nullptr;
    if (!selected) return -1;
    // The existing TU 763 returns raw phase bits as U32. The original tail call uses xmm0.
    U32 bits=selected->sub_0772d10(control);
    float phase;
    memcpy(&phase,&bits,4);
    return phase;
}

// @func 0x0027fd10
void sub_027fd10(Gesture325* p) {
    auto a=p->controller(25);
    auto b=p->controller(26);
    if (!a || !b || active325(a) || active325(b)) return;
    p->current=Unk_GestureAnimTrack();
    if (active325(p)) sub_076ec60(&p->action);
}

// @func 0x0027fe10
void sub_027fe10(Gesture325* p,Process* obj) {p->owner=obj;}

// @func 0x0027fe20
bool sub_027fe20(Gesture325* p,U32 id,Wait325* wait) {
    Unk_GestureAnimTrack track;
    track.m_track.Set(id);
    track=sub_027ecc0(track.m_track,sub_07dcc00((NdGameObject*)p->owner));
    auto def=sub_027ec80(track.m_20);
    if (!def || (def->m_kind!=3 && def->m_kind!=5 && def->m_kind!=9)) return false;
    auto& center=def->m_entries[def->m_kind/2];
    auto a=p->controller(25);
    auto b=p->controller(26);
    if (!a || !b || a->sub_0772d60(p->owner) || b->sub_0772d60(p->owner)) return false;
    Unk_SsAnimateParams first,second;
    first.m_animId=center.m_animA;
    second.m_animId=center.m_animB;
    first.m_fadeIn=second.m_fadeIn=at<float>((void*)def,0x88);
    first.m_fadeOut=second.m_fadeOut=at<float>((void*)def,0x8c);
    auto setup=[](Unk_SsAnimateParams& arg) {
        at<void*>(&arg,0xe0)=g_1512c00;
        at<void*>(&arg,0xe8)=g_1512c10;
        at<U32>(&arg,0x70)|=0x800004;
    };
    setup(first);
    setup(second);
    if (center.m_animA) a->sub_0770af0(p->owner,&first);
    if (center.m_animB) b->sub_0770af0(p->owner,&second);
    if (active325(p)) sub_076ec60(&p->action);
    if (wait && wait->group) {
        auto handle=sub_07747a0(wait->group);
        sub_076ea40(&p->action,handle.m_pRec,handle.m_id,wait->arg);
    }
    p->current=track;
    return true;
}

// @func 0x0027fc30
bool sub_027fc30(Gesture325* p,U32 id,void*,void*,Wait325* wait) {return sub_027fe20(p,id,wait);}

// @func 0x0027fc40
bool sub_027fc40(Gesture325* p,U32 id,void*,void*,Wait325* wait) {return sub_027fe20(p,id,wait);}
