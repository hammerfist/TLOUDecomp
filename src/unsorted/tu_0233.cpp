// TU 233, game/ai, 0x1d4c00..0x1d4e90, 7 functions. pending4.

#include "unk/process.h"

// Smoothed level driven from a timestamp and the owner's clock.
struct Unk_AiLevel233 {
    Unk_ProcessHandle owner;
    float velocity,level;
    I32 lastSignal,lastRise,lastFall;
    Clock* clock() const {
        auto p=Unk_ProcessFromHandleNoMark(owner.m_pRec,owner.m_id);
        return p?p->field_b0:nullptr;
    }
};
static_assert(offsetof(Unk_AiLevel233,lastFall)==0x20,"lastFall");

// @func 0x001d4c00
void sub_01d4c00(Unk_AiLevel233* s)
{
    s->owner.m_pRec=nullptr;
    s->owner.m_id=0;
    s->level=s->velocity=0;
    s->lastSignal=s->lastRise=s->lastFall=0;
}

// @func 0x001d4c20
void sub_01d4c20(Unk_AiLevel233* s,Process* p)
{
    // Q14: Select the handle before the ID to match the load order.
    auto* record = p ? p->m_pHandle : nullptr;
    U32 id = p ? p->field_8c : 0;
    s->owner.m_pRec = record;
    s->owner.m_id = id;
    s->level = s->velocity = 0;
    s->lastSignal = s->lastRise = s->lastFall = 0;
}

// @func 0x001d4c50
void sub_01d4c50(Unk_AiLevel233* s)
{
    Clock* clock=s->clock();
    if (!clock) return;
    float dt=clock->m_deltaTime;
    float next;
    if (clock->m_frame-s->lastSignal>29) {
        float x=dt*1.5f;
        float decay=1.f/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
        float step=dt*(s->velocity+s->level*1.5f);
        s->velocity=decay*(s->velocity-step*1.5f);
        next=decay*(s->level+step);
        s->lastFall=clock->m_frame;
    } else {
        next=s->level+dt*2.5f;
        s->velocity=0;
        s->lastRise=clock->m_frame;
    }
    s->level=next<=1?(next>=0?next:0):1;
}
// Single ret in the image.

// @func 0x001d4de0
void sub_01d4de0(Unk_AiLevel233*) {}

// @func 0x001d4df0
void sub_01d4df0(Unk_AiLevel233* s)
{
    if (auto c=s->clock()) s->lastSignal=c->m_frame;
}

// @func 0x001d4e70
bool sub_01d4e70(const Unk_AiLevel233* s) {return s->level>.9f;}

// @func 0x001d4e90
Unk_ProcessFrames sub_01d4e90(const Unk_AiLevel233* s)
{
    auto c=s->clock();
    Unk_ProcessFrames result;
    result.m_value=c && s->lastFall<=s->lastRise?c->m_frame-s->lastFall:0;
    return result;
}
