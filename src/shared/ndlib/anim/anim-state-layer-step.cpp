// shared/src/ndlib/anim/anim-state-layer-step.cpp (TU 1115, 0x9fba90..0x9fe694, 39 functions;
// 39 here).  Reconstruction by o55-ndanim-7.  Path from the assert strings
// ('index < m_changeRequestsPending' in RemoveChangeRequestByIndex passes this file name).
//
// The per-frame side of the state layer (Unk_AnimStateLayer, unk/anim-layer.h): queries over
// its instance tracks (m_ppTracks / m_numTracks; entry 0 holds the current instance), release
// of tracks and instances back to the layer's pools (track pool +0x4a0 with used bits +0x4a8,
// instance pool +0x4c8 with used bits +0x4d0), instance allocation, and walks of every instance
// with a visitor.  The track members called here live in TU 1070 (not reconstructed).
//
// 0x9fcb10 (tail jump to 0x9fd450) and the track allocation 0x9fdab0 added by o55-ndanim-23.
//
// Transition handling reconstructed by pending5.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/anim-layer.h"

// @func 0x009fba90 sym=_ZL11sub_09fba90PcmPKcz
// @func 0x009fbb50 sym=_ZL11sub_09fbb50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09fba90, sub_09fbb50)

// Current instance: the head of track 0.
static inline const Unk_AnimStateInstance* StateLayer_CurrentInstance(const Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks == 0)
        return NULL;
    return pLayer->m_ppTracks[0]->sub_09b7370();
}

static inline Unk_AnimStateInstance* StateLayer_CurrentInstance(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks == 0)
        return NULL;
    return pLayer->m_ppTracks[0]->sub_09b7390();
}

// Instance with this id, searching the newest track first.
static inline Unk_AnimStateInstance* StateLayer_FindInstance(const Unk_AnimStateLayer* pLayer, uint32_t id)
{
    // Q14: Keep the track table stable while rechecking the live count on each lookup.
    auto* tracks = pLayer->m_ppTracks;
    for (uint32_t i = 0; i < pLayer->m_numTracks; ++i) {
        Unk_AnimStateInstance* pInst = tracks[pLayer->m_numTracks - i - 1]->sub_09b7430(id);
        if (pInst)
            return pInst;
    }
    return NULL;
}

// Returns an instance to the pool: index by address (the pool size when not found), the
// instance's own release, then its used bit is cleared.
static inline void StateLayer_ReleaseInstance(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst)
{
    uint64_t index = 0;
    for (; (uint32_t)index < pLayer->m_numInstances; index++) {
        if (&pLayer->m_pInstances[(uint32_t)index] == pInst)
            break;
    }
    pInst->sub_09e2d70();
    pLayer->m_used[index >> 6] &= ~(1ull << (index & 63));
}

// @func 0x009fbc70
uint32_t sub_09fbc70(const Unk_AnimStateLayer* pLayer)
{
    uint32_t i = 0; // Q14: declared before total, matching the zeroing order
    uint32_t total = 0;
    for (; pLayer->m_numTracks > i; i++)
        total += pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->m_numInstances;
    return total;
}

// @func 0x009fbcb0
Unk_AnimStateInstance* sub_09fbcb0(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    return StateLayer_FindInstance(pLayer, id);
}

// @func 0x009fbd30
const Unk_AnimStateInstance* sub_09fbd30(const Unk_AnimStateLayer* pLayer)
{
    return StateLayer_CurrentInstance(pLayer);
}

// @func 0x009fbd50
Unk_AnimStateInstance* sub_09fbd50(Unk_AnimStateLayer* pLayer)
{
    return StateLayer_CurrentInstance(pLayer);
}

// @func 0x009fbd70
const Unk_AnimStateSnapshot* sub_09fbd70(const Unk_AnimStateLayer* pLayer)
{
    const Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    return pInst ? (const Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbdb0
Unk_AnimStateSnapshot* sub_09fbdb0(Unk_AnimStateLayer* pLayer)
{
    Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    return pInst ? (Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbdf0
const Unk_AnimStateSnapshot* sub_09fbdf0(const Unk_AnimStateLayer* pLayer, uint32_t id)
{
    const Unk_AnimStateInstance* pInst = StateLayer_FindInstance(pLayer, id);
    return pInst ? (const Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// @func 0x009fbe80
Unk_AnimStateSnapshot* sub_09fbe80(Unk_AnimStateLayer* pLayer, uint32_t id)
{
    Unk_AnimStateInstance* pInst = StateLayer_FindInstance(pLayer, id);
    return pInst ? (Unk_AnimStateSnapshot*)pInst->m_snapshot : NULL;
}

// Releases every track after the first non-empty one whose sub_09b7760() is 1.0, and every
// empty track.  The track list pointer and count are read once.
static inline void StateLayer_PruneTracks(Unk_AnimStateLayer* pLayer)
{
    uint32_t n = pLayer->m_numTracks;
    Unk_AnimStateInstanceTrack** ppTracks = pLayer->m_ppTracks;
    bool found = false;
    for (; n != 0; n--, ppTracks++) {
        Unk_AnimStateInstanceTrack* pTrack = *ppTracks;
        const uint16_t numInstances = pTrack->m_numInstances;
        if (!found && numInstances) {
            if (pTrack->sub_09b7760() == 1.0f)
                found = true;
        } else {
            sub_09fc040(pLayer, pTrack);
        }
    }
}

// @func 0x009fbf10
void sub_09fbf10(Unk_AnimStateLayer* pLayer)
{
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        pLayer->m_ppTracks[i]->sub_09b74c0(pLayer);
    StateLayer_PruneTracks(pLayer);
}

// @func 0x009fbfc0
void sub_09fbfc0(Unk_AnimStateLayer* pLayer)
{
    StateLayer_PruneTracks(pLayer);
}

// @func 0x009fc040
// Releases a track of the pool: its instances, the track itself, and its used bit.  A track
// not in the pool is ignored.
void sub_09fc040(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstanceTrack* pTrack)
{
    uint64_t index = 0;
    for (; (uint32_t)index < pLayer->m_numTrackPool; index++) {
        if (&pLayer->m_pTrackPool[(uint32_t)index] == pTrack)
            break;
    }
    if ((uint32_t)index >= pLayer->m_numTrackPool)
        return;

    uint32_t numInstances = pTrack->m_numInstances;
    for (uint32_t i = 0; i < numInstances; i++)
        StateLayer_ReleaseInstance(pLayer, pTrack->sub_09b73a0(i));
    pTrack->sub_09b72d0();
    pLayer->m_numTracks--;
    pLayer->m_trackUsed[index >> 6] &= ~(1ull << (index & 63));
}

// @func 0x009fc150
void sub_09fc150(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst)
{
    // StateLayer_ReleaseInstance with the instance subscripted by the 64-bit index: the original
    // walks (pInst - m_pInstances) down by 0x190 [V 0x9fc167-0x9fc18e], while the copy inlined in
    // sub_09fdab0 keeps the 32-bit subscript.
    // Q14: written out here instead of calling the shared helper.
    uint64_t index = 0;
    for (; (uint32_t)index < pLayer->m_numInstances; index++) {
        if (&pLayer->m_pInstances[index] == pInst)
            break;
    }
    pInst->sub_09e2d70();
    pLayer->m_used[index >> 6] &= ~(1ull << (index & 63));
}

// @func 0x009fc1c0
void sub_09fc1c0(Unk_AnimStateLayer* pLayer)
{
    uint32_t n = pLayer->m_numTracks;
    Unk_AnimStateInstanceTrack** ppTracks = pLayer->m_ppTracks;
    for (; n != 0; n--, ppTracks++)
        (*ppTracks)->sub_09b75f0();
}

// @func 0x009fc200
// Byte +0x174 bit 5 of the current instance (inside the m_174_1 bit-field of the header).
void sub_09fc200(Unk_AnimStateLayer* pLayer)
{
    Unk_AnimStateInstance* pInst = StateLayer_CurrentInstance(pLayer);
    if (pInst && (((const uint8_t*)pInst)[0x174] & 0x20))
        pInst->sub_09e2e90(*(void**)((char*)pLayer->m_4f0 + 0x10));
}

// @func 0x009fc250
void sub_09fc250(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks != 0 && pLayer->m_ppTracks[0])
        pLayer->m_ppTracks[0]->sub_09b72b0(pLayer->m_18);
}

// @func 0x009fc280
void sub_09fc280(Unk_AnimStateLayer* pLayer)
{
    if (pLayer->m_numTracks != 0 && pLayer->m_ppTracks[0]) {
        auto* pOverlay = pLayer->m_ppTracks[0]->m_pOverlay;
        pLayer->m_18->sub_09eee10(pOverlay);
    }
}

// @func 0x009fc5b0
void sub_09fc5b0(Unk_AnimStateLayer* pLayer, int32_t index)
{
    RemoveChangeRequestByIndex(pLayer, index, 4, NULL);
}

// File-local views of the two records read by sub_09fd3d0 (no other TU known).  [V 0x9fd3d0]
struct Unk_9fd3d0_A
{
    uint8_t  pad_00[8];
    uint32_t m_08;          // +0x08 compared with the instance's snapshot m_08
    uint8_t  pad_0c[0x5c];
    uint8_t  m_68;          // +0x68 bit 2
};
struct Unk_9fd3d0_B
{
    uint8_t  pad_00[0xa4];
    float    m_a4;          // +0xa4
    float    m_a8;          // +0xa8
    uint8_t  pad_ac[0x1d];
    uint8_t  m_c9;          // +0xc9 bit 5
};

// @func 0x009fcb10
// Starts the state record pRec on the layer: a tail jump to sub_09fd450 with the same three
// arguments (o55-ndanim-23).  UNRESOLVED: whether the pointer sub_09fd450 returns is passed on
// (the jump leaves it in rax; the callers in anim-control.cpp ignore it).
void sub_09fcb10(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeyRecord* pRec, const Unk_AnimFadeParams* pParams)
{
    sub_09fd450(pLayer, pRec, pParams);
}

// @func 0x009fd3d0
// No callers found; the first argument is not read.  Types of pA / pB UNRESOLVED.
bool sub_09fd3d0(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst, const Unk_9fd3d0_A* pA,
                 const Unk_9fd3d0_B* pB)
{
    if (!pInst)
        return false;
    if (!(pB->m_c9 & 0x20))
        return false;
    if (pA->m_08 != pInst->GetSnapshot()->m_08)
        return false;
    if (pA->m_68 & 4)
        return false;
    if (pInst->sub_09e2e50() != 1.0f)
        return false;
    bool result = false;
    if (pB->m_a4 == 0.0f && pB->m_a8 == 0.0f)
        result = true;
    return result;
}

// @func 0x009fda20
// Takes the lowest free instance of the pool; when the pool is full, pops one from the newest
// non-empty track.
Unk_AnimStateInstance* sub_09fda20(Unk_AnimStateLayer* pLayer)
{
    uint64_t bits = pLayer->m_used[0];
    uint64_t lowestClear = ~bits & (bits + 1);
    uint64_t index = lowestClear ? 63 - __builtin_clzll(lowestClear) : ~0ull;
    if (index < pLayer->m_numInstances) {
        pLayer->m_used[index >> 6] |= 1ull << (index & 63);
        return &pLayer->m_pInstances[index];
    }
    for (int i = pLayer->m_numTracks - 1; i >= 0; i--) {
        if (pLayer->m_ppTracks[i]->m_numInstances != 0)
            return pLayer->m_ppTracks[i]->sub_09b73f0();
    }
    return NULL;
}

// @func 0x009fdab0
// A track for a new state (o55-ndanim-23): the lowest free pool track (its used bit is set), or
// else the oldest active one, m_ppTracks[pool size - 1], whose instances go back to the pool;
// the active count then becomes pool size - 1.
Unk_AnimStateInstanceTrack* sub_09fdab0(Unk_AnimStateLayer* pLayer)
{
    uint64_t w = pLayer->m_trackUsed[0];
    uint64_t freeBit = ~w & (w + 1);
    uint64_t top = 63 - _lzcnt_u64(freeBit);   // lzcnt of 0 is 64: computed before the test [V 0x9fdad6]
    uint64_t index = freeBit ? top : ~(uint64_t)0;
    if (index < pLayer->m_numTrackPool) {
        Unk_AnimStateInstanceTrack* pFree = &pLayer->m_pTrackPool[index];
        pLayer->m_trackUsed[index >> 6] |= 1ull << (index & 63);
        return pFree;
    }

    Unk_AnimStateInstanceTrack* pTrack = *(pLayer->m_ppTracks + (pLayer->m_numTrackPool - 1));   // Q14: pointer-add form for the original base/index registers
    uint32_t numInstances = pTrack->m_numInstances;
    for (uint32_t i = 0; i < numInstances; i++)
        StateLayer_ReleaseInstance(pLayer, pTrack->sub_09b73a0(i));
    pLayer->m_numTracks = pLayer->m_numTrackPool - 1;
    return pTrack;
}

// @func 0x009fdbf0
Unk_AnimStateInstanceTrack* sub_09fdbf0(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst)
{
    // Q14: Keep the track array across calls while rereading the active count.
    auto* tracks = pLayer->m_ppTracks;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        Unk_AnimStateInstanceTrack* pTrack = tracks[i];
        if (pTrack->sub_09b79f0(pInst))
            return pTrack;
    }
    return NULL;
}

// @func 0x009fdc60
bool sub_09fdc60(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst)
{
    if (!pInst)
        return false;
    // Q14: Keep the track array across calls while rereading the active count.
    auto* tracks = pLayer->m_ppTracks;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        if (tracks[i]->sub_09b7380(0) == pInst)
            return true;
    }
    return false;
}

// @func 0x009fe3e0
void sub_09fe3e0(Unk_AnimStateLayer* pLayer, float f)
{
    uint8_t r = 0;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++)
        r = pLayer->m_ppTracks[i]->sub_09b7660(r != 0, f);
}

// @func 0x009fe440
void sub_09fe440(Unk_AnimStateLayer* pLayer, void* p, float f)
{
    bool first = true;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        pLayer->m_ppTracks[i]->sub_09b76c0(first, p, f);
        first = false;
    }
}

// @func 0x009fe4c0
void sub_09fe4c0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        // Q14: pointer-plus-index form keeps the original's base/index registers.
        if (!(*(pLayer->m_ppTracks + i))->sub_09b7910(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe530
void sub_09fe530(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; pLayer->m_numTracks > i; i++) {
        if (!pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->sub_09b77f0(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe5b0
void sub_09fe5b0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; pLayer->m_numTracks > i; i++) {
        if (!pLayer->m_ppTracks[pLayer->m_numTracks - 1 - i]->sub_09b7880(pFn, pLayer, pCtx))
            return;
    }
}

// @func 0x009fe630
void sub_09fe630(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx)
{
    if (!pFn)
        return;
    for (uint32_t i = 0; i < pLayer->m_numTracks; i++) {
        // Q14: pointer-plus-index form keeps the original's base/index registers.
        if (!(*(pLayer->m_ppTracks + i))->sub_09b7980(pFn, pLayer, pCtx))
            return;
    }
}
#include <string.h>
using Layer=Unk_AnimStateLayer;
using Request=Unk_AnimStateRequest;
using Track=Unk_AnimStateInstanceTrack;
using Instance=Unk_AnimStateInstance;
using Fade=Unk_AnimFadeParams;
using Rec=Unk_AnimTreeKeyRecord;
using Desc=Unk_AnimStateDesc;
using Transition=Unk_DcAnimTransition;
void sub_09e2600(Instance*,const Rec*,const Desc*,Unk_AnimOverlay*,const BoundFrame*);
void sub_09e3900(Instance*,const Desc*,bool,const BoundFrame*);
#define STEP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state-layer-step.cpp"

static uint32_t RequestTarget(const Request& r) { return *(const uint32_t*)(r.pad_df+1); }


// @func 0x009fc2b0
void RemoveChangeRequestByIndex(Layer* p,uint32_t index,uint32_t status,void* arg)
{
    RECON_ASSERT(index<p->m_numRequests,"index < m_changeRequestsPending",STEP_FILE,
                 "RemoveChangeRequestByIndex",0x12b);
    if(index<p->m_numRequests) {
        auto& r=p->m_requests[index];
        if(uint8_t(status)!=0x20) {
            auto& d=p->m_done[p->m_498];
            d.m_id=r.m_id;
            d.m_key=-1;
            d.m_08=r.m_d8;
            auto* words=(uint32_t*)d.pad_0c;
            words[2]=r.pad_d4;
            words[0]=0;
            if(auto inst=(Instance*)arg) {
                words[0]=inst->sub_09e2b40();
                d.m_key=inst->m_164;
            }
            words[1]=RequestTarget(r);
            d.m_status=status;
            d.pad_19[0]=r.m_dc;
            p->m_498=(p->m_498+1)&3;
        }
        for(unsigned i=index;i+1<p->m_numRequests;++i) {
            RECON_ASSERT(i+1<4,"i+1 < kMaxRequestsInFlight",STEP_FILE,"RemoveChangeRequestByIndex",0x160);
            auto& dst=p->m_requests[i];
            auto& src=p->m_requests[i+1];
            dst.m_params.m_apRef=src.m_params.m_apRef;
            memcpy((char*)&dst+0x60,(char*)&src+0x60,0x6b);
            memcpy(&dst.m_id,&src.m_id,15);
            memcpy(dst.pad_df+1,src.pad_df+1,4);
        }
    }
    --p->m_numRequests;
}

static void OverrideFade(Layer* p,unsigned from,unsigned to,float& a,float& b,float& start)
{
    struct Rule { unsigned from,to;float fadeA,fadeB,start; char pad[12]; };
    struct Overrides { uint64_t pad;Rule* rules;unsigned count; };
    auto table=*(Overrides**)(p->pad_4f8+8);
    if(!table)return;
    for(unsigned i=0;i<table->count;++i) {
        auto& r=table->rules[i];
        if(r.from!=from||r.to!=to)continue;
        if(r.fadeA>=0)a=r.fadeA;
        if(r.fadeB>=0)b=r.fadeB;
        if(r.start>=0)start=r.start;
        break;
    }
}

static bool CanRestart(Instance* prev,const Rec* key,const Fade& f)
{
    return prev && (f.m_c9_4&2) && key->m_key==prev->GetSnapshot()->m_08 &&
           !(((const uint8_t*)key)[0x68]&4) && prev->sub_09e2e50()==1 &&
           f.m_a4==0 && f.m_a8==0;
}


// @func 0x009fd450
void* sub_09fd450(Layer* p,const Rec* key,const Fade* f)
{
    auto prev=(Instance*)f->m_b0[0];
    auto desc=f->m_c0?(Desc*)f->m_c0:(Desc*)p->m_4f0;
    if(CanRestart(prev,key,*f)) {
        sub_09e3900(prev,desc,sub_09fdc60(p,prev),&f->m_apRef);
        return prev;
    }
    auto inst=sub_09fda20(p);
    unsigned mode=f->m_mode?f->m_mode:((uint8_t*)p)[0x548];
    Track* track;
    if(mode!=1 && p->m_numTracks) {
        track=f->m_b0[1]?(Track*)f->m_b0[1]:p->m_ppTracks[0];
        if(!track->sub_09b7300())StateLayer_ReleaseInstance(p,track->sub_09b73f0());
    } else {
        track=sub_09fdab0(p);
        track->sub_09b72d0();
        track->sub_09b7290(p->m_18);
        for(unsigned i=p->m_numTracks;i>0;--i)p->m_ppTracks[i]=p->m_ppTracks[i-1];
        p->m_ppTracks[0]=track;
        ++p->m_numTracks;
    }
    Fade copy=*f;
    if(prev&&f->m_c9_8) {
        float remaining=1-prev->sub_09e2e50();
        float duration=prev->sub_09b6c90()*(remaining>1?1:remaining<0?0:remaining);
        if(copy.m_a4>duration)copy.m_a4=duration;
        if(copy.m_a8>duration)copy.m_a8=duration;
    }
    if(track==p->m_ppTracks[0])track->sub_09b72b0(p->m_18);
    auto overlay=track!=p->m_ppTracks[0]&&track->m_pOverlay?track->m_pOverlay:p->m_18;
    if(prev)copy.m_60=prev->GetSnapshot()->sub_09d00e0();
    sub_09e2600(inst,key,desc,overlay,&copy.m_apRef);
    track->sub_09b7310(inst);
    if(prev)for(unsigned i=0;i<inst->m_88;i++) {
        inst->m_70[i]=prev->m_70[i];
        inst->m_78[i]=prev->m_78[i];
        inst->m_80[i]=prev->m_80[i];
    }
    return inst;
}


// @func 0x009fcb20
Instance* sub_09fcb20(Layer* p,Track* track,Instance* prev,const Transition* t,
                            const BoundFrame* frame,bool direct,bool ignore,bool primary,
                            bool head,void* info,float phase)
{
    auto flags=t->m_flags;
    auto v=(const float*)t->pad_30;
    auto curve=t->pad_30[12];
    if(flags&16) {
        sub_09f5120(p, 0, v[0], curve);
        p->m_4e8=0;
        return nullptr;
    }
    if(flags&1)return nullptr;
    float start=(flags&2?prev->sub_09e2e50():0)+(phase>=0&&phase<=1?phase:v[2]);
    if(start>=1)start-=1;
    auto source=sub_09e2cf0(prev);
    auto key=(const Rec*)t->m_pTarget;
    bool inherit=ignore&&(((const uint8_t*)key)[0x68]&0x28);
    Fade f;
    f.m_apRef=inherit?prev->sub_09e2d40():*frame;
    float fa=v[0],fb=v[1];
    OverrideFade(p,source->m_08,key->m_key,fa,fb,start);
    f.m_a0=start;
    f.m_a4=fa;
    f.m_a8=fb<0?fa:fb;
    f.m_ac=inherit?prev->m_180:0;
    f.m_c8=curve;
    int mode=flags&0x400?1:flags&0x800?2:0;
    *(uint16_t*)((char*)&f+0xc9)=0x20|(flags&12)|((flags>>7)&0x100)|mode;
    f.m_b0[0]=(uintptr_t)prev;
    f.m_b0[1]=(uintptr_t)track;
    f.m_c0=(uintptr_t)info;
    if((mode!=1||primary)&&head) {
        auto result=(Instance*)sub_09fd450(p,key,&f);
        ++p->pad_4e4;
        if(v[0]<=0&&direct) {
            ++p->m_4e0;
            result->m_164=p->pad_4e4;
            ++p->m_4dc;
        }
        return result;
    }
    if(CanRestart(prev,key,f)) {
        sub_09e3900(prev,prev->sub_09e2ce0(),head,&f.m_apRef);
        return prev;
    }
    return nullptr;
}

#define PENDING_VALID "m_changeRequestsPendingList[0].m_type == StateChangeRequest::kTypeFlagDirectFade || m_changeRequestsPendingList[0].m_type == StateChangeRequest::kTypeFlagTransition"
static bool PendingValid(Layer* p) { return p->m_requests[0].m_dc==2 || p->m_requests[0].m_dc==4; }


// @func 0x009fc5c0
bool TakeTransitions(Layer*p,Instance** out)
{
    RECON_ASSERT(!p->m_numRequests||PendingValid(p),"m_changeRequestsPending == 0 || " PENDING_VALID,
                 STEP_FILE,"TakeTransitions",0x175);
    if(!p->m_numRequests)return false;
    auto track=p->m_ppTracks[0];
    bool changed=false;
    while(p->m_numRequests) {
        auto prev=StateLayer_CurrentInstance(p);
        auto& r=p->m_requests[0];
        auto& f=r.m_params;
        auto target=RequestTarget(r);
        if(r.m_dc==4) {
            r.m_d8=prev?prev->sub_09e2b40():0;
            auto key=sub_09b4c20(p->m_40,target);
            if(!key) {
                RemoveChangeRequestByIndex(p,0,1,nullptr);
                ++p->m_4dc;
                continue;
            }
            if((r.m_de&1)&&(((const uint8_t*)key)[0x68]&0x28)) {
                f.m_apRef=prev->sub_09e2d40();
                f.m_ac=prev->m_180;
            }
            OverrideFade(p,r.m_d8,target,f.m_a4,f.m_a8,f.m_a0);
            if(f.m_a8<0)f.m_a8=f.m_a4;
            RECON_ASSERT(r.m_dc==4,"m_changeRequestsPendingList[0].m_type == StateChangeRequest::kTypeFlagDirectFade",
                         STEP_FILE,"TakeTransitions",0x1bb);
            f.m_b0[0]=(uintptr_t)prev;
            auto cur=(Instance*)sub_09fd450(p,key,&f);
            RECON_ASSERTF(cur,"pNewInst",STEP_FILE,"TakeTransitions",0x1c2,
                          "Failed to transition to state '%s' -> '%s'","",*(const char*const*)key);
            ++p->m_4e0;
            cur->m_164=++p->pad_4e4;
            if(out)*out=cur;
            RECON_ASSERT(r.m_dc==4,"m_changeRequestsPendingList[0].m_type == StateChangeRequest::kTypeFlagDirectFade",
                         STEP_FILE,"TakeTransitions",0x1ce);
            RemoveChangeRequestByIndex(p,0,16,cur);
            ++p->m_4dc;
            changed=true;
        } else if(r.m_dc==2&&prev) {
            r.m_d8=prev->sub_09e2b40();
            if(!p->m_4e8)continue;
            if(sub_09f61e0((const Unk_DcAnimState*)prev->m_snapshot,target,p->m_10,p->m_18)) {
                auto t=(const Transition*)sub_09e39c0(prev,target,p->m_4f0);
                if(!t)return changed;
                auto cur=sub_09fcb20(p,track,prev,t,&f.m_apRef,true,r.m_de&1,true,true,p->m_4f0,f.m_a0);
                if(out)*out=cur;
                RemoveChangeRequestByIndex(p,0,16,cur);
                ++p->m_4dc;
                changed=cur!=nullptr;
            } else RemoveChangeRequestByIndex(p,0,1,nullptr);
        } else {
            if(r.m_dc!=2) {
                RECON_ASSERTF(false,"false",STEP_FILE,"TakeTransitions",0x222,
                              "Unknown pending change request type '%d' (0x%.8x)\n",r.m_dc,r.m_dc);
            }
            RemoveChangeRequestByIndex(p,0,1,nullptr);
        }
    }
    return changed;
}


// @func 0x009fd210
bool sub_09fd210(Layer*p,Track*track,Instance*inst,bool primary,bool head,void*info,Instance** out)
{
    if(!inst)return false;
    auto overlay=track==p->m_ppTracks[0]?p->m_18:track->m_pOverlay;
    if(!sub_09f61e0((const Unk_DcAnimState*)sub_09e2cf0(inst),0x11e3b022,p->m_10,overlay))return false;
    auto t=(const Transition*)sub_09e39c0(inst,0x11e3b022,primary&&head?p->m_4f0:inst->sub_09e2ce0());
    if(!t)return false;
    if((t->m_flags&0x1000)&&sub_09fbc70(p)>1)return false;
    BoundFrame ref(inst->sub_09e2d40());
    auto cur=sub_09fcb20(p,track,inst,t,&ref,false,true,primary,head,info,-1);
    if(out)*out=cur;
    return cur!=nullptr;
}


// @func 0x009fd040
bool sub_09fd040(Layer*p,bool skip,Instance**out)
{
    bool changed=false;
    for(unsigned i=0;i<p->m_numTracks;i++) {
        auto track=p->m_ppTracks[i];
        auto desc=track->sub_09b73a0(0)->sub_09e2ce0();
        auto info=i?desc:p->m_4f0;
        unsigned count=track->m_numInstances;
        for(unsigned j=0;j<count;++j) {
            auto inst=track->sub_09b73a0(j);
            if(skip&&!i&&!j)continue;
            changed|=sub_09fd210(p,track,inst,!i,!j,info,out);
        }
    }
    return changed;
}

static void SyncOwner(Layer*p)
{
    auto current=StateLayer_CurrentInstance(p);
    if(current&&(current->m_174&32))current->sub_09e2e90(*(void**)((char*)p->m_4f0+16));
}


// @func 0x009fdcd0
bool sub_09fdcd0(Instance* inst,Layer*p,void* ctx)
{
    if(inst->sub_09e2e50()<1)return false;
    auto current=StateLayer_CurrentInstance(p);
    auto track=sub_09fdbf0(p,inst);
    bool primary=track==sub_09fdbf0(p,current),head=inst==current;
    if(head)++p->m_4e0;
    if(!p->m_4e8)return false;
    float dt=inst->m_160;
    Instance* next=nullptr;
    if(!(head&&TakeTransitions(p,&next))&&
       !sub_09fd210(p,track,inst,primary,head,primary?p->m_4f0:inst->sub_09e2ce0(),&next))
        return false;
    if(head)SyncOwner(p);
    next->sub_09e30a0(head,(Unk_AnimStateUpdateArg*)ctx,dt);
    return true;
}


// @func 0x009fdf30
void BeginStep(AnimLayer* base, void* control,float dt)
{
    auto p=(Layer*)base;
    auto heaps=(Unk_SnapshotNodeHeap**)p->pad_48;
    auto heap=heaps[1]?heaps[1]:heaps[0];
    if(heap)heap->Update();
    RECON_ASSERT(!p->m_numRequests||PendingValid(p),PENDING_VALID,STEP_FILE,"BeginStep",0x460);
    p->m_4dc=0;
    sub_09fbf10(p);
    RECON_ASSERT(!p->m_numRequests||PendingValid(p),PENDING_VALID,STEP_FILE,"BeginStep",0x46d);
    for(unsigned i=0;i<p->m_numTracks;i++)p->m_ppTracks[i]->sub_09b75f0();
    RECON_ASSERT(!p->m_numRequests||PendingValid(p),PENDING_VALID,STEP_FILE,"BeginStep",0x474);
    if(p->m_4e8) {
        Instance* out;
        bool skip=TakeTransitions(p,&out);
        sub_09fd040(p,skip,&out);
    }
    SyncOwner(p);
    bool flag=false;
    for(unsigned i=0;i<p->m_numTracks;i++)flag=p->m_ppTracks[i]->sub_09b7660(flag,dt)!=0;
    for(unsigned i=0;i<p->m_numTracks;i++)p->m_ppTracks[i]->sub_09b76c0(!i,control,dt);
    for(unsigned i=0;i<p->m_numTracks;i++)if(!p->m_ppTracks[i]->sub_09b7910(sub_09fdcd0,p,control))break;
    sub_09fbf10(p);
    if(p->m_numTracks&&p->m_ppTracks[0])p->m_ppTracks[0]->sub_09b72b0(p->m_18);
    if(p->m_numTracks&&p->m_ppTracks[0])p->m_18->sub_09eee10(p->m_ppTracks[0]->m_pOverlay);
    p->AnimLayer::vf_30(control,dt);
    if(!p->m_fade&&!p->m_2c) {
        p->vf_40();
        p->m_used[0]=p->m_trackUsed[0]=p->m_numTracks=0;
    }
}
