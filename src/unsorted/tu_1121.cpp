// TU 1121, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a06cb0 sym=_ZL11sub_0a06cb0PcmPKcz


// @func 0x00a06d70 sym=_ZL11sub_0a06d70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a06cb0, sub_0a06d70)
#include <string.h>
#include "unk/anim-layer.h"
#include "unk/script.h"
#include "unk/startup.h"

// File-local overlays for the resolver's opaque queue storage and script fields.
struct Unk_SearchNode {
    const Unk_DcAnimState* state;
    Unk_SearchNode* parent;
    int32_t depth;
    Unk_SearchNode* next;
};
struct Unk_SearchStorage {
    Unk_SearchNode nodes[256];
    Unk_SearchNode *free,*open,*closed;
    const char* sourceName;
    uint32_t target;
};
static_assert(sizeof(Unk_SearchStorage)==0x2028,"resolver storage");
static inline Unk_SearchStorage& search(Unk_AnimStateResolver* p)
{
    return *(Unk_SearchStorage*)p->pad_08;
}

// @func 0x00a06e90 sym=_ZN21Unk_AnimStateResolverC2Ev
Unk_AnimStateResolver::Unk_AnimStateResolver()
{
    auto& q=search(this);
    q.free=q.open=q.closed=nullptr;
    for (auto& n:q.nodes) {
        n.next=q.free;
        q.free=&n;
    }
}

// @func 0x00a07480
bool Unk_AnimStateResolver::vf_08(const Unk_DcAnimTransition*) {return true;}

// @func 0x00a071c0
void sub_0a071c0(Unk_AnimStateResolver* p,Unk_SearchNode* node)
{
    auto& q=search(p);
    node->next=q.closed;
    q.closed=node;
}

// @func 0x00a072c0
bool sub_0a072c0(Unk_AnimStateResolver* p,const Unk_DcAnimState* state)
{
    for (auto* it=search(p).closed;it;it=it->next)
        if (it->state==state) return true;
    return false;
}

// @func 0x00a071e0
void sub_0a071e0(Unk_AnimStateResolver* p,const Unk_DcAnimState* state,Unk_SearchNode* parent)
{
    auto& q=search(p);
    Unk_SearchNode** tail=&q.open;
    while (*tail) {
        auto* n=*tail;
        if (n->state==state) {
            if (parent && parent->depth+1<n->depth) {
                n->depth=parent->depth+1;
                n->parent=parent;
            }
            return;
        }
        tail=&n->next;
    }
    auto* n=q.free;
    if (!n) {
        sub_0c84610(6);
        sub_0c84a70("ran out of free nodes in searches, please talk to a programmer (From: %s To: %s)",q.sourceName,"");
        return;
    }
    q.free=n->next;
    n->state=state;
    n->depth=0; // original always sets zero, even when parent is present
    n->parent=parent;
    n->next=nullptr;
    *tail=n;
}

// @func 0x00a070d0
void sub_0a070d0(Unk_AnimStateResolver*,const Unk_DcAnimState* state,void* arg)
{
    auto* s=const_cast<Unk_DcAnimState*>(state);
    s->m_pTransitions=nullptr;
    auto* lambda=*(const Unk_ScriptLambda* const*)((const uint8_t*)s+0x28);
    if (!lambda) return;
    uint8_t copy[0x30];
    memcpy(copy,arg,sizeof(copy));
    Unk_ScriptValue argv[2];
    argv[0].m_ptr=s;
    argv[1].m_ptr=copy;
    uint32_t key=Unk_ScriptEvalChecked(lambda,0x1c4c042,2,argv).m_u32;
    auto* owner=*(const uint8_t* const*)((const uint8_t*)s+0x10);
    auto* map=*(const Unk_DcMap* const*)(owner+0xa0);
    if (auto result=sub_0bc4820(map,key))
        s->m_pTransitions=(const Unk_DcAnimTransitionGroup*)result;
}
void sub_0a072f0(Unk_AnimStateResolver*,const Unk_DcAnimTransition*,Unk_SearchNode*);

// @func 0x00a07090
void sub_0a07090(Unk_AnimStateResolver* p,const Unk_DcAnimTransitionGroup* group,Unk_SearchNode* parent)
{
    auto* transition=group->m_pTransitions;
    for (uint32_t count=group->m_count;count;--count,++transition) sub_0a072f0(p,transition,parent);
}

// @func 0x00a072f0
void sub_0a072f0(Unk_AnimStateResolver* p,const Unk_DcAnimTransition* t,Unk_SearchNode* parent)
{
    if (sub_0a072c0(p,t->m_pTarget) || sub_09f53b0(t,search(p).target) || !p->vf_08(t)) return;
    if (t->m_flags&0x40) sub_0a07090(p,t->m_pSubGroup,parent);
    else sub_0a071e0(p,t->m_pTarget,parent);
}

// @func 0x00a06ef0
const Unk_DcAnimState* Unk_AnimStateResolver::Resolve(const Unk_DcAnimState* state,uint32_t id,void* arg)
{
    auto& q=search(this);
    q.sourceName=*(const char* const*)state->pad_00;
    q.target=id;
    if (state->m_pTransitions) sub_0a07090(this,state->m_pTransitions,nullptr);
    if (state->m_pDefaultTransitions) sub_0a07090(this,state->m_pDefaultTransitions,nullptr);
    while (auto* n=q.open) {
        q.open=n->next;
        if (n->state->m_id==id) {
            while (n->parent) n=n->parent;
            return n->state;
        }
        sub_0a070d0(this,n->state,arg);
        if (n->state->m_pTransitions) sub_0a07090(this,n->state->m_pTransitions,n);
        sub_0a07090(this,n->state->m_pDefaultTransitions,n);
        sub_0a071c0(this,n);
    }
    return nullptr;
}
