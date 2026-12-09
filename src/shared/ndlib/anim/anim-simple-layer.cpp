// shared/src/ndlib/anim/anim-simple-layer.cpp (TU 1098, 0x9e0aa0..0x9e2415, 24 functions).
// Reconstruction by o55-ndanim-4.  Path from the assert strings ('IsFinite(posDelta)' at
// 0x9e1fd4 passes this file name with function name 'GetAnimAlignDelta').
//
// The simple animation layer (type 1, vt_14eb0a0): a small set of instances
// (Unk_AnimSimpleInstance, 0xa0 bytes, TUs 1086/1096) allocated at construction, of which up
// to six are active, newest first (+0x48).  Playing an anim takes a free instance (or steals
// the oldest active one), starts it and pushes it to the front; command generation walks the
// active list oldest first and blends each instance into the previous one.  Declarations in
// unk/anim-layer.h.  0x9e0aa0 / 0x9e0b60 are the TU's copies of the static helpers.
//
// Names with image evidence: GetAnimAlignDelta (__FUNCTION__ of its asserts).  Everything else
// is a placeholder.  The vtable's slot 4 (0x9b5ec0) lives in TU 1068.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/ndlib-util.h"   // sub_0c810b0
#include <stdio.h>

#define ANIM_SIMPLE_LAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-simple-layer.cpp"

// @func 0x009e0aa0 sym=_ZL11sub_09e0aa0PcmPKcz
// @func 0x009e0b60 sym=_ZL11sub_09e0b60PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e0aa0, sub_09e0b60)

// File-local: array allocation through sub_0c810b0(size, align) as a new-expression (the
// constructor loop in 0x9e0c80 follows the call).  Only this TU uses it.
struct Unk_AlignedArrayTag { uint32_t m_align; };
inline void* operator new[](size_t size, Unk_AlignedArrayTag tag) { return sub_0c810b0(size, tag.m_align); }

// x clamped to [0, 1]; a NaN gives 1 (vcmpless / vcmpnless selects, 0x9e11a1).
static inline float Unk_Clamp01(float x)
{
    return x <= 1.0f ? (0.0f <= x ? x : 0.0f) : 1.0f;
}

static inline uint32_t Unk_MaxU32(uint32_t a, uint32_t b)
{
    return a > b ? a : b;
}

// Command 0xd (2 words): bind pose into instance `idx`.  [I role]
static inline void Unk_CmdBindPose(Unk_AnimCmdList* pList, uint32_t idx)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0xd, 2);
    w[n + 1] = idx;
    pList->m_numWords = n + 2;
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, idx);
}

// Command 0xa (2 words) on instance `idx`.  Role UNRESOLVED.
static inline void Unk_CmdA(Unk_AnimCmdList* pList, uint32_t idx)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0xa, 2);
    w[n + 1] = idx;
    pList->m_numWords = n + 2;
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, idx);
}

// Command 8 (5 words): evaluate anim `pAnim` at `frame` into instance `idx`.  [I role]
static inline void Unk_CmdAnim(Unk_AnimCmdList* pList, const Unk_9f99e0_Entry* pAnim, uint32_t idx, float frame)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 8, 5);
    *(const Unk_9f99e0_Entry**)&w[n + 1] = pAnim;
    w[n + 3] = idx;
    *(float*)&w[n + 4] = frame;
    pList->m_numWords = n + 5;
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, idx);
}

// Command 9 (6 words): blend instances a and b into dst.  The largest instance is updated with
// each operand in turn (0x9e178c).
static inline void Unk_CmdBlend(Unk_AnimCmdList* pList, uint32_t a, uint32_t b, uint32_t dst, uint32_t mode,
                                float f)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 9, 6);
    w[n + 1] = a;
    w[n + 2] = b;
    w[n + 3] = dst;
    w[n + 4] = mode;
    *(float*)&w[n + 5] = f;
    pList->m_numWords = n + 6;
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, a);
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, b);
    pList->m_maxInstance = Unk_MaxU32(pList->m_maxInstance, dst);
}

// Request for channel 0x76655cc5 (the align channel [I]) of the instance's anim at `phase`.
static inline void Unk_AlignRequest(Unk_AnimChannelRequest* pReq, Unk_9f99e0_Entry* pAnim, float phase)
{
    pReq->m_pAnim = pAnim;
    pReq->m_channel = 0x76655cc5;
    pReq->m_phase = phase;
    pReq->field_18 = 0;
    pReq->field_20 = 0;
    pReq->field_21 = 0;
}

// IsFinite of x, y, z (z repeated in lane 3) / of all four lanes: no lane with an all-ones
// exponent (mask 0x7f800000, 0x1158700).
static inline bool Unk_IsFinite3(__m128 v)
{
    const __m128 kExp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), kExp);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, kExp)) == 0;
}
static inline bool Unk_IsFinite4(__m128 v)
{
    const __m128 kExp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(v, kExp);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, kExp)) == 0;
}

bool sub_09e10a0(Unk_AnimSimpleLayer* self, Unk_9f99e0_Entry* pAnim, const Unk_AnimSimplePlayParams* pParams);
bool sub_09e0ee0(const Unk_AnimSimpleLayer* self, BoundFrame* pOut);
bool GetAnimAlignDelta(const Unk_AnimSimpleLayer* self, const Unk_AnimSimpleInstance* pInst, const Locator* pRef,
                       Locator* pOut);
bool sub_09e2210(const Unk_AnimSimpleLayer* self, const Unk_AnimSimpleInstance* pInst, Locator* pOut,
                 float phaseA, float phaseB);

// @func 0x009e0c80
// Constructor (layer type 1): allocates the instances (callers 0x9f8a20, 0x9f8ad0).
Unk_AnimSimpleLayer::Unk_AnimSimpleLayer(void* a, void* b, uint32_t numInstances)
    : AnimLayer(1, a, b), m_used(), m_b0(0.3f), m_b4(2), m_b5(0)
{
    Unk_AlignedArrayTag tag = { 0x80 };
    m_pInstances = new (tag) Unk_AnimSimpleInstance[numInstances];
    m_numInstances = numInstances;
    Reset();
}

// @func 0x009e0da0
// Full fade in, nothing playing.  (Inlined into the constructor.)
void Unk_AnimSimpleLayer::Reset()
{
    sub_09f5120(this, 1, 1.0f, 0.0f);
    m_fade = 1.0f;
    m_2c = 1.0f;
    m_used[0] = 0;
    m_numActive = 0;
    m_counter = 0;
    m_pPreHook = NULL;
    m_pPostHook = NULL;
    m_a8 = 0;
}

// @func 0x009e0e00
// Slot 0: the instances, the instance array, the active pointers, then the base.
void Unk_AnimSimpleLayer::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (uint32_t i = 0; i < m_numInstances; i++)
        sub_09d0720(&m_pInstances[i], delta, lo, hi);

    char* q = (char*)m_pInstances;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pInstances = (Unk_AnimSimpleInstance*)(q + delta);

    for (uint32_t i = 0; i < m_numActive; i++) {
        char* p = (char*)m_active[i];
        if (p < (char*)hi && p >= (char*)lo && p)
            m_active[i] = (Unk_AnimSimpleInstance*)(p + delta);
    }
    AnimLayer::Relocate(delta, lo, hi);
}

// @func 0x009e0ed0
// Slot 3: index of the oldest active instance (0 when none).  See the class comment.
uint32_t Unk_AnimSimpleLayer::sub_09e0ed0() const
{
    return m_numActive ? m_numActive - 1 : 0;
}

// @func 0x009e0ee0
// The newest instance's frame; without one the second BoundFrame constructor's frame
// (sub_0a7b8e0) and false.  Caller 0x7e21c0.
bool sub_09e0ee0(const Unk_AnimSimpleLayer* self, BoundFrame* pOut)
{
    bool ok;
    if (self->m_numActive) {
        *pOut = sub_09d07a0(self->m_active[0]);
        ok = true;
    } else {
        // UNRESOLVED: the image passes a second, zero argument to sub_0a7b8e0 (declared with one).
        alignas(16) uint8_t buf[sizeof(BoundFrame)];
        BoundFrame* pTmp = (BoundFrame*)buf;
        sub_0a7b8e0(pTmp);
        *pOut = *pTmp;
        ok = false;
    }
    return ok;
}

// @func 0x009e0f40
// World locator of the newest instance's frame (0x9e0ee0 inlined).
bool sub_09e0f40(const Unk_AnimSimpleLayer* self, Locator* pOut)
{
    BoundFrame frame;
    bool ok = sub_09e0ee0(self, &frame);
    *pOut = frame.GetLocatorWs();
    return ok;
}

// @func 0x009e0ff0 sym=_ZN19Unk_AnimSimpleLayer5SetupEjj
// Slot 5: base setup, then full fade in and every instance free.
void Unk_AnimSimpleLayer::Setup(uint32_t a, uint32_t b)
{
    AnimLayer::Setup(a, b);
    sub_09f5120(this, 1, 1.0f, 0.0f);
    m_fade = 1.0f;
    m_2c = 1.0f;
    m_used[0] = 0;
}

// @func 0x009e1040
// Empty (caller 0x9faf50).  UNRESOLVED: parameters.
void sub_09e1040()
{
}

// @func 0x009e1050
// Play anim `name` (remapped through the overlay when there is one) from the layer's table.
// 48 callers.
bool sub_09e1050(Unk_AnimSimpleLayer* pLayer, uint32_t name, const Unk_AnimSimplePlayParams* pParams)
{
    if (pLayer->m_18)
        name = sub_09eee70(pLayer->m_18, name);
    if (!pLayer->m_10)
        return false;
    Unk_9f99e0_Entry* pAnim = (Unk_9f99e0_Entry*)sub_09d8120(pLayer->m_10, name);
    if (!pAnim)
        return false;
    return sub_09e10a0(pLayer, pAnim, pParams);
}

// @func 0x009e10a0
// Play `pAnim`: take a free instance (or the oldest active one), start it at the phase the
// params ask for (their own, the current instance's, or its complement) and push it to the
// front of the active list.
bool sub_09e10a0(Unk_AnimSimpleLayer* self, Unk_9f99e0_Entry* pAnim, const Unk_AnimSimplePlayParams* pParams)
{
    if (!pAnim)
        return false;

    float curPhase = 0.0f;
    if (Unk_AnimSimpleInstance* pCur = sub_09b5ef0(self))
        curPhase = sub_09e0140(pCur);

    // First clear bit of the used mask, -1 when all are set.
    uint64_t bits = self->m_used[0];
    uint64_t idx = (~bits & (bits + 1)) ? 63 - _lzcnt_u64(~bits & (bits + 1)) : (uint64_t)-1;

    Unk_AnimSimpleInstance* pInst;
    if (idx < self->m_numInstances) {
        pInst = &self->m_pInstances[idx];
        self->m_used[idx >> 6] |= 1ull << (idx & 63);
    } else {
        pInst = self->m_active[--self->m_numActive];
    }

    float phase;
    switch (pParams->m_80) {
    case 2:
        phase = 1.0f - curPhase;
        break;
    case 1:
        phase = curPhase;
        break;
    default:
        phase = pParams->m_04;
        break;
    }

    uint32_t key = ++self->m_counter;
    sub_09d0380(pInst, key, sub_09c6e30(self), pAnim, pParams->m_00, Unk_Clamp01(phase), pParams->m_0c,
                pParams->m_08);

    if (self->m_20 == 0x7339d08c)
        pInst->m_f7 = 1;
    if (pParams->m_14)
        sub_09e0380(pInst, true);
    if (pParams->m_1a)
        pInst->m_f5 = 1;
    if (pParams->m_16)
        pInst->m_f2 = 1;
    pInst->m_f4 = pParams->m_19;

    for (uint32_t i = self->m_numActive; i != 0; i--)
        self->m_active[i] = self->m_active[i - 1];
    self->m_active[0] = pInst;
    self->m_numActive++;
    if (self->m_numActive > 1)
        self->m_active[1]->m_f2 = pParams->m_15;

    if (pParams->m_18) {
        sub_09d0790(pInst, pParams->m_apRef);
        sub_09d0760(pInst, true);
    } else {
        sub_09d0760(pInst, false);
    }
    sub_09e03c0(pInst, pParams->m_17);

    self->m_b4 = pParams->m_88;
    self->m_b5 = pParams->m_89;
    self->m_b0 = pParams->m_84;
    pInst->m_f8 = 0;
    sub_09f5120(self, pParams->m_00, pParams->m_10, pParams->m_08);
    return true;
}

// @func 0x009e1330
// Slot 6: step (sub_09b6050, TU 1068).
void Unk_AnimSimpleLayer::vf_30(void* pArg, float f)
{
    sub_09b6050(this, pArg, f);
}

// @func 0x009e1340
// Slot 7: nothing.
void Unk_AnimSimpleLayer::vf_38()
{
}

// @func 0x009e1350
// Active instance `i` (no range check).  11 callers.
Unk_AnimSimpleInstance* sub_09e1350(Unk_AnimSimpleLayer* self, uint32_t i)
{
    return self->m_active[i];
}

// @func 0x009e1360
// Const variant of 0x9e1350.
const Unk_AnimSimpleInstance* sub_09e1360(const Unk_AnimSimpleLayer* self, uint32_t i)
{
    return self->m_active[i];
}

// @func 0x009e1370
// Active instance whose key (low byte of the play counter) is `key`, or NULL.
Unk_AnimSimpleInstance* sub_09e1370(Unk_AnimSimpleLayer* self, uint8_t key)
{
    for (uint32_t i = 0; i < self->m_numActive; i++) {
        if (self->m_active[i]->m_key == key)
            return self->m_active[i];
    }
    return NULL;
}

// @func 0x009e13b0
// Command generation (caller 0x9fb140): oldest instance first, each evaluated into instance
// `idx` (bind pose when its anim is missing) and blended into the previous one; with
// `instance` set, every step is also blended into instance 0 with the layer fade, and the
// hooks run around a final full blend of instance 1 into 0.
void sub_09e13b0(Unk_AnimSimpleLayer* self, Unk_AnimCmdList* pList, uint32_t unused, bool instance,
                 const Unk_AnimCmdGenInfo* pInfo)
{
    (void)unused;
    self->m_a8 = 0;
    int32_t blendMode = sub_09c6e20(self);

    uint32_t idx = instance;
    uint32_t count = 0;
    for (int32_t i = (int32_t)self->m_numActive - 1; i >= 0; i--) {
        count++;
        Unk_AnimSimpleInstance* pInst = self->m_active[i];
        Unk_9f99e0_Entry* pAnim = pInst->m_pAnim;
        if (!pAnim) {
            Unk_CmdBindPose(pList, idx);
        } else {
            float frame = pInst->m_frame;
            Unk_9f99e0_Entry* pUse = pAnim;
            if (pAnim->field_24 & 4) {
                float phase = sub_09e0140(pInst);
                sub_09b9cc0(pAnim, pAnim->field_18, phase);
                float chunkPhase = sub_09ba330(pAnim, pAnim->field_18, phase);
                pUse = sub_09ba000(pAnim, pAnim->field_18, chunkPhase);
                if (pUse)
                    frame = ((float)pUse->field_28->field_22 + -1.0f) * chunkPhase;
            }
            if (pInst->m_f6)
                sub_09dc490(pInst->m_84);
            if (pUse) {
                Unk_CmdAnim(pList, pUse, idx, frame);
            } else {
                Unk_CmdBindPose(pList, idx);
                sprintf(g_17255d0, "Anim %s not found! All previous layers overwritten with bindpose", pAnim->field_00);
            }
        }

        bool b = sub_09e03b0(pInst);
        if (b) {
            if (blendMode == 2) {
                if (instance)
                    Unk_CmdA(pList, 0);
            } else {
                Unk_CmdA(pList, idx);
            }
        }
        if (instance) {
            // UNRESOLVED: the layer fade is fetched twice; the first result is unused [V 0x9e168a].
            (void)self->GetCurrentFade();
            float fade = self->GetCurrentFade();
            Unk_CmdBlend(pList, 0, idx, idx, blendMode, fade);
            if (blendMode == 2 && b)
                Unk_CmdA(pList, idx);
        }

        if (count >= 2) {
            // UNRESOLVED: the blend is fetched twice; the first result is unused [V 0x9e173b].
            (void)sub_09e0370(pInst);
            float blend = sub_09e0370(pInst);
            Unk_CmdBlend(pList, idx - 1, idx, idx - 1, 1, blend);
        } else {
            idx++;
        }
    }

    if (instance) {
        if (self->m_pPreHook)
            self->m_pPreHook(pList, pInfo->m_50, 0, 1, 0, 1);
        Unk_CmdBlend(pList, 0, 1, 0, 1, 1.0f);
        if (self->m_pPostHook)
            self->m_pPostHook(pList, pInfo->m_50, 0, 1, 0, 1);
    }
}

// @func 0x009e18b0
// Empty, no callers.  UNRESOLVED: parameters.
void sub_09e18b0()
{
}

// @func 0x009e18c0
// Align delta of the whole layer: the instances' deltas (GetAnimAlignDelta), oldest first,
// each mixed in by its blend (lerp of the translation, sub_0cd19b0 of the rotation); the
// rotation is normalised at the end.  False when any instance's delta failed.  Caller 0x86da10.
bool sub_09e18c0(const Unk_AnimSimpleLayer* self, const Locator* pRef, Locator* pOut)
{
    bool ok = true;
    __m128 pos = _mm_setzero_ps();
    __m128 rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    for (int32_t i = (int32_t)self->m_numActive - 1; i >= 0; i--) {
        const Unk_AnimSimpleInstance* pInst = self->m_active[i];
        if (!pInst)
            continue;
        Locator delta(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        ok &= GetAnimAlignDelta(self, pInst, pRef, &delta);
        __m128 t = _mm_set1_ps(sub_09e0370(pInst));
        pos = _mm_add_ps(pos, _mm_mul_ps(t, _mm_sub_ps(delta.m_pos.m, pos)));
        rot = sub_0cd19b0(Unk_Vec4(rot), Unk_Vec4(delta.m_rot.m), Unk_Vec4(t)).m;
    }
    pOut->m_pos = pos;
    pOut->m_rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    return ok;
}

// @func 0x009e1a70
// Motion of the align channel over the instance's last step, in the space of the start: from
// the apReference when the instance has one (sub_09e6a60), else from the anim between the
// previous and current phase, across the end of the anim when the phase wrapped.
// Name: 'GetAnimAlignDelta' [string-evidence: __FUNCTION__ of the asserts, lines 0x218/0x219].
bool GetAnimAlignDelta(const Unk_AnimSimpleLayer* self, const Unk_AnimSimpleInstance* pInst, const Locator* pRef,
                       Locator* pOut)
{
    float prevPhase = sub_09e0150(pInst);
    float phase = sub_09e0140(pInst);
    if (sub_09d0780(pInst)) {
        Locator loc = *pRef;
        sub_09e6a60(pInst, pRef, &loc);
        pOut->m_pos = UnkQ_InvRotate(pRef->m_rot.m, _mm_sub_ps(loc.m_pos.m, pRef->m_pos.m));
        pOut->m_rot = UnkQ_Mul(UnkQ_Conj(pRef->m_rot.m), loc.m_rot.m);
        return true;
    }
    if (phase >= prevPhase)
        return sub_09e2210(self, pInst, pOut, prevPhase, phase);

    Locator toEnd;
    Locator fromStart;
    bool okA = sub_09e2210(self, pInst, &toEnd, prevPhase, 1.0f);
    bool okB = sub_09e2210(self, pInst, &fromStart, 0.0f, phase);
    __m128 posDelta = _mm_add_ps(fromStart.m_pos.m, toEnd.m_pos.m);
    __m128 rotDelta = UnkQ_Mul(toEnd.m_rot.m, fromStart.m_rot.m);
    RECON_ASSERT(Unk_IsFinite3(posDelta), "IsFinite(posDelta)", ANIM_SIMPLE_LAYER_FILE, "GetAnimAlignDelta", 0x218);
    RECON_ASSERT(Unk_IsFinite4(rotDelta), "IsFinite(rotDelta)", ANIM_SIMPLE_LAYER_FILE, "GetAnimAlignDelta", 0x219);
    pOut->m_rot = rotDelta;
    pOut->m_pos = posDelta;
    return okA & okB;
}

// @func 0x009e2210
// Motion of the align channel (0x76655cc5) between phaseA and phaseB, in the space of the
// locator at phaseA; identity when either evaluation fails.  No callers (inlined three times
// into GetAnimAlignDelta).
bool sub_09e2210(const Unk_AnimSimpleLayer* self, const Unk_AnimSimpleInstance* pInst, Locator* pOut,
                 float phaseA, float phaseB)
{
    Unk_AnimChannelRequest reqA;
    Unk_AnimChannelRequest reqB;
    Unk_AlignRequest(&reqA, pInst->m_pAnim, phaseA);
    Unk_AlignRequest(&reqB, pInst->m_pAnim, phaseB);
    Unk_AnimJointSqt a;
    Unk_AnimJointSqt b;
    bool okA = sub_09f3640(Unk_AnimTableSkelId(sub_09c6e30(self)), &reqA, &a);
    bool okB = sub_09f3640(Unk_AnimTableSkelId(sub_09c6e30(self)), &reqB, &b);
    bool ok = okA & okB;
    if (ok) {
        pOut->m_pos = UnkQ_InvRotate(a.m_rot.m, _mm_sub_ps(b.m_trans.m, a.m_trans.m));
        pOut->m_rot = UnkQ_Mul(UnkQ_Conj(a.m_rot.m), b.m_rot.m);
    } else {
        pOut->m_pos = _mm_setzero_ps();
        pOut->m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    }
    return ok;
}

// @func 0x009e23d0
// Look every active instance's anim up again (sub_09d0740).  Caller 0x9fb6a0.
void sub_09e23d0(Unk_AnimSimpleLayer* self)
{
    for (uint32_t i = 0; i < self->m_numActive; i++)
        sub_09d0740(self->m_active[i]);
}

// @func 0x009e2410
// Set the overlay (+0x18).  Caller 0x9fb830.
void sub_09e2410(Unk_AnimSimpleLayer* self, Unk_AnimOverlay* pOverlay)
{
    self->m_18 = pOverlay;
}
