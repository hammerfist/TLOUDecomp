// shared/src/ndlib/anim/anim-state.cpp (TU 1112, 0x9f51d0..0x9f62f1, 22 functions).
// Reconstruction by o55-ndanim-2.  Path from the assert strings.
//
// Lookups in the transition lists of DC anim states (unk/anim-layer.h): a state has its
// own transition group (+0x30) and a fallback group (+0x38); a group entry is either a
// transition or (flag 0x40) a nested group searched recursively.  Several functions exist
// twice with identical bodies (0x9f6000/0x9f6060, 0x9f60c0/0x9f6120, 0x9f6180/0x9f61e0).
//
// Reconstructed by pending5: 0x9f5460 (vector blend with acosf / sin) and
// AnimTransitionActive 0x9f5a80 (condition jump table and inlined script evaluation).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/anim-layer.h"

static_assert(sizeof(Unk_DcAnimTransition) == 0x50, "size");
static_assert(offsetof(Unk_DcAnimState, m_pTransitions) == 0x30, "layout");

// @func 0x009f51d0 sym=_ZL11sub_09f51d0PcmPKcz
// @func 0x009f5290 sym=_ZL11sub_09f5290PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f51d0, sub_09f5290)

// @func 0x009f53b0
// The transition may be taken towards a state with this id.
bool sub_09f53b0(const Unk_DcAnimTransition* pTransition, uint32_t id)
{
    if (pTransition->m_flags & 0x80)
        return false;
    if ((pTransition->m_flags & 0x10000) && pTransition->m_pTarget->m_id != id)
        return false;
    return true;
}

// a + (b - a) * t.
// Q14: the end point is the first parameter: the original loads b before a.
static inline __m128 Lerp1112(__m128 b, __m128 a, __m128 t)
{
    return _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), t));
}

// @func 0x009f53d0
void sub_09f53d0(Unk_AnimXform* pOut, const Unk_AnimXform* pA, const Unk_AnimXform* pB, float t)
{
    Unk_Vec4 tv(_mm_set1_ps(t));
    pOut->m_10 = sub_0cd19b0(pA->m_10, pB->m_10, tv);
    pOut->m_20.m = Lerp1112(pB->m_20.m, pA->m_20.m, tv.m);
    pOut->m_00.m = Lerp1112(pB->m_00.m, pA->m_00.m, tv.m);
}

// @func 0x009f5800
void sub_09f5800(const Unk_DcTypedObject* p, Unk_DcTypeVisitor* pVisitor)
{
    switch (p->m_typeId) {
    case 0xef949d7d: pVisitor->vf_00(p); break;
    case 0xb249ac72: pVisitor->vf_08(p); break;
    case 0x1c3f471c: pVisitor->vf_10(p); break;
    }
}

// @func 0x009f5840
// A transition with this name exists (recursively); with flag 0x200 the target's anim
// (remapped through the overlay when there is one) must also be in the anim table.
bool sub_09f5840(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name, const Unk_AnimTable* pTable,
                 Unk_AnimOverlay* pOverlay)
{
    if (!pGroup)
        return false;
    uint32_t count = pGroup->m_count;
    if (!count || !pGroup->m_pTransitions)
        return false;
    const Unk_DcAnimTransition* pTransition = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < count; i++, pTransition++) {
        if (pTransition->m_flags & 0x40) {
            if (sub_09f5840(pTransition->m_pSubGroup, name, pTable, pOverlay))
                return true;
        } else if (pTransition->m_name == name) {
            if (!(pTransition->m_flags & 0x200))
                return true;
            uint32_t animName = pTransition->m_pTarget->m_animName;
            if (pOverlay)
                animName = sub_09eee70(pOverlay, animName);
            if (sub_09d8120(pTable, animName))
                return true;
        }
    }
    return false;
}

// @func 0x009f5970
const Unk_DcAnimTransition* sub_09f5970(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name)
{
    const Unk_DcAnimTransition* pTransition = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < pGroup->m_count; i++, pTransition++) {
        if (pTransition->m_flags & 0x40) {
            if (const Unk_DcAnimTransition* pFound = sub_09f5970(pTransition->m_pSubGroup, name))
                return pFound;
        } else if (pTransition->m_name == name) {
            return pTransition;
        }
    }
    return NULL;
}

// @func 0x009f59d0
// Transition towards pTarget that may be taken for id.
const Unk_DcAnimTransition* sub_09f59d0(const Unk_DcAnimTransitionGroup* pGroup, const Unk_DcAnimState* pTarget,
                                        uint32_t id)
{
    const Unk_DcAnimTransition* pTransitions = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < pGroup->m_count; i++) {
        const Unk_DcAnimTransition* pTransition = &pTransitions[i];
        if (pTransition->m_flags & 0x40) {
            if (const Unk_DcAnimTransition* pFound = sub_09f59d0(pTransition->m_pSubGroup, pTarget, id))
                return pFound;
        } else if (pTransition->m_pTarget == pTarget && sub_09f53b0(pTransition, id)) {
            return pTransition;
        }
    }
    return NULL;
}

// @func 0x009f5d60
// Active transition with this name; NULL as soon as a matching one has no target.
const Unk_DcAnimTransition* sub_09f5d60(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name,
                                        const Unk_AnimTransitionContext* pCtx)
{
    if (!pGroup)
        return NULL;
    uint32_t count = pGroup->m_count;
    const Unk_DcAnimTransition* pTransition = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < count; i++, pTransition++) {
        if (pTransition->m_flags & 0x40) {
            if (const Unk_DcAnimTransition* pFound = sub_09f5d60(pTransition->m_pSubGroup, name, pCtx))
                return pFound;
        } else if (pTransition->m_name == name) {
            if (!pTransition->m_pTarget)
                return NULL;
            if (AnimTransitionActive(pTransition, pCtx))
                return pTransition;
        }
    }
    return NULL;
}

// @func 0x009f5e00
// Active transition towards a state with this id.
const Unk_DcAnimTransition* sub_09f5e00(const Unk_DcAnimTransitionGroup* pGroup, uint32_t id,
                                        const Unk_AnimTransitionContext* pCtx)
{
    uint32_t count = pGroup->m_count;
    const Unk_DcAnimTransition* pTransition = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < count; i++, pTransition++) {
        if (pTransition->m_flags & 0x40) {
            if (const Unk_DcAnimTransition* pFound = sub_09f5e00(pTransition->m_pSubGroup, id, pCtx))
                return pFound;
        } else if (pTransition->m_pTarget && pTransition->m_pTarget->m_id == id &&
                   AnimTransitionActive(pTransition, pCtx)) {
            return pTransition;
        }
    }
    return NULL;
}

// @func 0x009f5ea0
// Resolves the target with a temporary resolver (allocated under a scoped temp
// allocator, never deleted), then finds the transition to it.
const Unk_DcAnimTransition* sub_09f5ea0(const Unk_DcAnimState* pState, uint32_t id, void* pArg)
{
    const Unk_DcAnimState* pTarget;
    {
        ScopedTempAllocator alloc("", 0, "");
        Unk_AnimStateResolver* pResolver = new Unk_AnimStateResolver;
        pTarget = pResolver->Resolve(pState, id, pArg);
    }
    const Unk_DcAnimTransition* pTransition;
    if (pState->m_pTransitions && (pTransition = sub_09f59d0(pState->m_pTransitions, pTarget, id)))
        return pTransition;
    return sub_09f59d0(pState->m_pDefaultTransitions, pTarget, id);
}

// @func 0x009f5f40
// As 0x9f5ea0 with an optional caller-supplied resolver.
const Unk_DcAnimTransition* sub_09f5f40(const Unk_DcAnimState* pState, uint32_t id, void* pArg,
                                        Unk_AnimStateResolver* pResolver)
{
    const Unk_DcAnimState* pTarget;
    if (pResolver) {
        pTarget = pResolver->Resolve(pState, id, pArg);
    } else {
        ScopedTempAllocator alloc("", 0, "");
        Unk_AnimStateResolver* pTemp = new Unk_AnimStateResolver;
        pTarget = pTemp->Resolve(pState, id, pArg);
    }
    const Unk_DcAnimTransition* pTransition;
    if (pState->m_pTransitions && (pTransition = sub_09f59d0(pState->m_pTransitions, pTarget, id)))
        return pTransition;
    return sub_09f59d0(pState->m_pDefaultTransitions, pTarget, id);
}

// @func 0x009f6000
const Unk_DcAnimTransition* sub_09f6000(const Unk_DcAnimState* pState, uint32_t name,
                                        const Unk_AnimTransitionContext* pCtx)
{
    if (!pState)
        return NULL;
    const Unk_DcAnimTransitionGroup* pOwn = pState->m_pTransitions;
    if (pOwn && sub_09f5840(pOwn, name, pCtx->m_pTable, pCtx->m_pOverlay))
        return sub_09f5d60(pOwn, name, pCtx);
    return sub_09f5d60(pState->m_pDefaultTransitions, name, pCtx);
}

// @func 0x009f6060
// Same body as 0x9f6000.
const Unk_DcAnimTransition* sub_09f6060(const Unk_DcAnimState* pState, uint32_t name,
                                        const Unk_AnimTransitionContext* pCtx)
{
    if (!pState)
        return NULL;
    const Unk_DcAnimTransitionGroup* pOwn = pState->m_pTransitions;
    if (pOwn && sub_09f5840(pOwn, name, pCtx->m_pTable, pCtx->m_pOverlay))
        return sub_09f5d60(pOwn, name, pCtx);
    return sub_09f5d60(pState->m_pDefaultTransitions, name, pCtx);
}

// @func 0x009f60c0
const Unk_DcAnimTransition* sub_09f60c0(const Unk_DcAnimState* pState, uint32_t id,
                                        const Unk_AnimTransitionContext* pCtx)
{
    if (!pState)
        return NULL;
    const Unk_DcAnimTransition* pTransition;
    if (pState->m_pTransitions && (pTransition = sub_09f5e00(pState->m_pTransitions, id, pCtx)))
        return pTransition;
    return sub_09f5e00(pState->m_pDefaultTransitions, id, pCtx);
}

// @func 0x009f6120
// Same body as 0x9f60c0.
const Unk_DcAnimTransition* sub_09f6120(const Unk_DcAnimState* pState, uint32_t id,
                                        const Unk_AnimTransitionContext* pCtx)
{
    if (!pState)
        return NULL;
    const Unk_DcAnimTransition* pTransition;
    if (pState->m_pTransitions && (pTransition = sub_09f5e00(pState->m_pTransitions, id, pCtx)))
        return pTransition;
    return sub_09f5e00(pState->m_pDefaultTransitions, id, pCtx);
}

// @func 0x009f6180
bool sub_09f6180(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTable* pTable,
                 Unk_AnimOverlay* pOverlay)
{
    if (!pState)
        return false;
    bool found = pState->m_pTransitions && sub_09f5840(pState->m_pTransitions, name, pTable, pOverlay);
    if (!found)
        found = sub_09f5840(pState->m_pDefaultTransitions, name, pTable, pOverlay);
    return found;
}

// @func 0x009f61e0
// Same body as 0x9f6180.
bool sub_09f61e0(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTable* pTable,
                 Unk_AnimOverlay* pOverlay)
{
    if (!pState)
        return false;
    bool found = pState->m_pTransitions && sub_09f5840(pState->m_pTransitions, name, pTable, pOverlay);
    if (!found)
        found = sub_09f5840(pState->m_pDefaultTransitions, name, pTable, pOverlay);
    return found;
}

// @func 0x009f6240
bool sub_09f6240(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name)
{
    if (!pGroup || !pGroup->m_count || !pGroup->m_pTransitions)
        return false;
    const Unk_DcAnimTransition* pTransition = pGroup->m_pTransitions;
    for (uint64_t i = 0; i < pGroup->m_count; i++, pTransition++) {
        if (pTransition->m_flags & 0x40) {
            if (sub_09f6240(pTransition->m_pSubGroup, name))
                return true;
        } else if (pTransition->m_name == name) {
            return true;
        }
    }
    return false;
}

// @func 0x009f62b0
bool sub_09f62b0(const Unk_DcAnimState* pState, uint32_t name)
{
    if (!pState)
        return false;
    bool found = pState->m_pTransitions && sub_09f6240(pState->m_pTransitions, name);
    if (!found)
        found = sub_09f6240(pState->m_pDefaultTransitions, name);
    return found;
}
#include <math.h>
#include "unk/script.h"

float sub_1085fb0(float,int,int);

// @func 0x009f5460
void sub_09f5460(Unk_AnimXform* out,const Unk_AnimXform* a,const Unk_AnimXform* b,float t)
{
    Unk_Vec4 weight(_mm_set1_ps(t));
    out->m_10 = sub_0cd19b0(a->m_10,b->m_10,weight);
    auto normalize = [](__m128 v,__m128 fallback) {
        auto sq=UnkV_Dot3(v,v);
        return sq[0]>1.e-30f ? v*UnkV_RsqrtNR(sq) : fallback;
    };
    auto x=a->m_20.m, y=b->m_20.m;
    auto u=normalize(x,x), v=normalize(y,y);
    auto dot=_mm_min_ps(_mm_max_ps(UnkV_Dot3(u,v),_mm_set1_ps(-1)),_mm_set1_ps(1));
    float angle=acosf(dot[0]), s=sub_1085fb0(angle,0,0);
    __m128 blend;
    if (s<__FLT_MIN__) blend=normalize(u*_mm_set1_ps(1-t)+v*weight.m,v);
    else {
        float first=sub_1085fb0((1-t)*angle,0,0), last=sub_1085fb0(t*angle,0,0);
        blend=(u*_mm_set1_ps(first)+v*_mm_set1_ps(last))*UnkV_RecipNR(_mm_set1_ps(s));
    }
    auto direction=normalize(blend,_mm_setr_ps(0,0,1,0));
    auto lenA=UnkV_SafeSqrt(UnkV_Dot3(x,x)), lenB=UnkV_SafeSqrt(UnkV_Dot3(y,y));
    out->m_20=direction*(lenA+weight.m*(lenB-lenA));
    out->m_00=a->m_00.m+weight.m*(b->m_00.m-a->m_00.m);
}

namespace {
struct Rule {
    uint32_t bounds;
    float minimum,maximum;
    uint16_t source,flags;
    const Unk_ScriptLambda* predicate;
};
struct TransitionArgs {
    Unk_AnimTransitionContext ctx;
    float phase,value,step,extra;
    uint32_t id;
    uint8_t flag,enabledA,enabledB;
};
}

// @func 0x009f5a80
bool AnimTransitionActive(const Unk_DcAnimTransition* t,const Unk_AnimTransitionContext* ctx)
{
    auto args=(const TransitionArgs*)ctx;
    if ((t->m_flags&0x2000) && !args->enabledA) return false;
    if ((t->m_flags&0x4000) && !args->enabledB) return false;
    if (t->m_numConditions) {
        auto info=*(const Unk_AnimCtrlInfo*)ctx->m_00;
        auto actor=(const float*)info.m_p00;
        auto movement=(const float*)info.m_p10;
        for (unsigned i=0; i<t->m_numConditions; ++i) {
            auto rule=(const Rule*)t->m_ppConditions[i];
            float value=0;
            switch (rule->source) {
            case 0:
                value=args->phase;
                if (t->m_flags&0x20) {
                    value+=*(const float*)(t->pad_30)*args->step;
                    value=!(value<=1) ? 1 : value>=0 ? value : 0;
                }
                break;
            case 1: value=args->value; break;
            case 2: value=movement[1]; break;
            case 3: value=movement[2]; break;
            case 4: value=movement[12]; break;
            case 5: value=actor[2]; break;
            case 6: value=actor[3]; break;
            case 7: value=args->extra; break;
            default:
                RECON_ASSERT(false,"false","c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state.cpp",
                             "AnimTransitionActive",0x137);
            }
            if ((rule->bounds&1) && !(value<=rule->maximum)) return false;
            if ((rule->bounds&2) && !(value>=rule->minimum)) return false;
            if (rule->flags&1) {
                Unk_ScriptValue argv[4]={};
                argv[0].m_ptr=&info;
                argv[1].m_float=args->value;
                argv[2].m_u32=args->id;
                argv[3].m_u32=args->flag;
                if (!Unk_ScriptEvalChecked(rule->predicate,0x07963c48,4,argv).m_u32) return false;
            }
        }
    }
    if (t->m_pTarget && (t->m_flags&0x200)) {
        auto name=t->m_pTarget->m_animName;
        if (ctx->m_pOverlay) name=sub_09eee70(ctx->m_pOverlay,name);
        if (!sub_09d8120(ctx->m_pTable,name)) return false;
    }
    return true;
}
