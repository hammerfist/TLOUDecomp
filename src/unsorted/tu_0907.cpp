// TU 907. Module gamelib/gameplay/nav inferred from adjacent TUs and call targets.
// INFERRED: virtual signatures and private field views. See player-nav-packs.h.
#include "unk/player-nav-packs.h"

using namespace NavPackDetail;

// @func 0x0008a8e60
void sub_08a8e60(void* self)
{
    auto* q = static_cast<RequestQueues*>(self);
    __atomic_exchange_n(&q->lock,0,__ATOMIC_SEQ_CST);
    q->state = 0;
    // Q14: Reset both request lists and the selection counter.
    memset(q->normal, 0, sizeof(q->normal));
    memset(q->urgent, 0, sizeof(q->urgent));
    q->tick = 0;
}

// @func 0x0008a8e90
void sub_08a8e90(void* self)
{
    // Empty in the ELF.
}

// @func 0x0008a8ea0
void sub_08a8ea0(void* self)
{
    if (at<float>(g_1524a70.field_18,0xa8) == 0) return;
    QueueGuard guard(self);
    auto* q = guard.q;
    Request* next = q->selected();
    if (next->valid()) sub_08a9060(self,next);
    if (!q->urgent->valid() && !q->normal->valid()) sub_08a90d0(self);
    ++q->tick;
}

// @func 0x0008a9060
void sub_08a9060(void* self, NavPackDetail::Request* list)
{
    memmove(list,list+1,15*sizeof(Request));
    memset(list+15,0,sizeof(Request));
}

// @func 0x0008a90a0
bool sub_08a90a0(void* self, const NavPackDetail::Request* list)
{
    return !list->valid();
}

// @func 0x0008a90d0
void sub_08a90d0(void* self)
{
    auto* q = static_cast<RequestQueues*>(self);
    auto* mgr = static_cast<Unk_CharacterManager*>(g_1645d10);
    U32 count = at<U32>(mgr,0xc);
    int normal = 0, urgent = 0;
    for (U32 i=0; i<count; ++i) {
        Process* p = mgr->GetCharacter(i);
        if (!p) continue;
        U32 bit = at<U32>(g_167af58,0x14);
        if (!(at<U64>(at<void*>(p,0x38),0x20+8*(bit/64)) & (1ull<<(bit%64)))) continue;
        void* nav = at<void*>(p,0x600);
        bool fast = (at<int>(nav,0x208)==2 && at<int>(nav,0x120)!=1) || at<U32>(nav,0x80)>1;
        float score = sub_08aa350(self,reinterpret_cast<Character*>(p));
        Request& req = fast ? q->urgent[urgent++] : q->normal[normal++];
        req.assign(p,score);
    }
    // Both sort calls use the second queue's count in the ELF.
    if (urgent >= 2) {
        rankRequests(q->urgent,urgent);
        rankRequests(q->normal,urgent);
    }
}

// @func 0x0008a9e40
void sub_08a9e40(void* self, Character* character)
{
    QueueGuard guard(self);
    auto* q = guard.q;
    sub_08aa210(self,q->normal,character);
    auto* p = reinterpret_cast<Process*>(character);
    for (auto& req : q->urgent) {
        Process* current = Unk_ProcessFromHandle(req.rec,req.id);
        if (!current || current == p) {
            req.assign(p,sub_08aa350(self,character));
            break;
        }
    }
}

// These queue lookups record access without marking the process at +0x46.
static Process* requestProcess(const Request& req)
{
    if (!req.valid()) return nullptr;
    Process* p = req.rec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// @func 0x0008aa210
void sub_08aa210(void* self, NavPackDetail::Request* list, Character* character)
{
    // The source of the shift is relative to the owning queue.
    auto* q = static_cast<RequestQueues*>(self);
    for (int i=15; i>=0; --i) {
        if (requestProcess(list[i]) != reinterpret_cast<Process*>(character))
            continue;
        if (i<15) memmove(list+i,q->normal+i+1,(15-i)*sizeof(Request));
        memset(list+15,0,sizeof(Request));
    }
}

// @func 0x0008aa350
float sub_08aa350(void* self, Character* character)
{
    auto* mgr = static_cast<Unk_CharacterManager*>(g_1645d10);
    U32 count = at<U32>(mgr,0xc);
    float closest = FLT_MAX;
    for (U32 i=0; i<count; ++i) {
        Process* p = mgr->GetCharacter(i);
        if (!p || !sub_0bebb00(at<void*>(p,0x38),0xf7eda26f)) continue;
        auto other = at<BoundFrame>(p,0xd0).GetLocatorWs();
        auto here = at<BoundFrame>(character,0xd0).GetLocatorWs();
        float dist = length(_mm_sub_ps(here.m_pos.m,other.m_pos.m));
        closest = closest < dist ? closest : dist;
    }
    return closest >= FLT_MAX ? 1.f : 1.f/(closest > .1f ? closest : .1f);
}

// @func 0x0008aa4d0
bool sub_08aa4d0(void* self, Character* character)
{
    QueueGuard guard(self);
    auto* next = guard.q->selected();
    auto* p = reinterpret_cast<Process*>(character);
    return next->rec == (p ? p->m_pHandle : nullptr) && next->id == (p ? p->field_8c : 0);
}

// @func 0x0008aa5d0
void sub_08aa5d0(void* self)
{
    // Empty in the ELF.
}

// @func 0x0008aa5e0
bool sub_08aa5e0(void* self, NavPackDetail::Request* list, Character* character)
{
    if (requestProcess(*list) != reinterpret_cast<Process*>(character)) return false;
    sub_08a9060(self,list);
    return true;
}

// @func 0x0008aa6a0
int sub_08aa6a0(const NavPackDetail::Request* a, const NavPackDetail::Request* b)
{
    return a->priority > b->priority ? -1 : b->priority > a->priority;
}

// @func 0x0008aa6d0
void sub_08aa6d0()
{
    sub_08a8e60(g_1693b80);
}
