// Reconstruction of TU 255 (0x228300..0x229306, 40 functions): the AI stimuli.
// Reconstruction by o55-gai-8.
//
// No source-path string: the TU has no assert and no __FILE__ reference.  It sits between
// ai/knowledge/search-path-planner.cpp (TU 254) and ai/knowledge/search-knowledge.cpp (TU 256)
// and its objects are consumed by knowledge.cpp (TU 252), entity.cpp (TU 248) and
// influence.cpp (TU 253), so it is an ai/knowledge TU of unknown name.
//
// Contents: three stimulus kinds sharing one base (vtable 0x14963a0, constructor 0x228300):
//   vision   (type 0xdf63802c, vtable 0x14963f8, Unk_AiVisionStimulus),
//   inferred (type 0xba58764,  vtable 0x1496450, Unk_AiInferredStimulus),
//   noise    (type 0x438e9ef3, vtable 0x14964a8, Unk_AiNoiseEvent).
// For each: the type-id slot, two identical downcasts (one per constness [I]), the constructor
// and the virtual slots; then the base-class defaults and the per-kind accessors the compiler
// emitted last.  The header (unk/game-ai.h) views the stimuli as plain structs with the vtable
// pointer as a member (influence.cpp copies them field by field), so the virtual slots are
// written as free functions taking the stimulus first and the constructors store the vtable
// address themselves.  Slot roles are [I] from what each one reads.
//
// Header views that disagree with this TU (not changed here, influence.cpp copies those fields):
//   * Unk_AiVisionStimulus field_40 and field_48 are floats [V 0x2285ea, 0x22858e];
//   * Unk_AiVisionStimulus pad_4f is a flag read by 0x228610;
//   * Unk_AiInferredStimulus field_80 holds bytes: +0x80 and +0x82 are returned by slots +0x28
//     and +0x30 (0x229160, 0x229170).
//
// UNRESOLVED: the meaning of the tension values (sub_0649970) tested by the two entity
// matches; the region tag 0x7a45a4a1 looked up by 0x2292c0; what g_151a1c4 is.
#include <stddef.h>
#include <stdint.h>
#include <float.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator
#include "unk/process.h"         // Process, Unk_ProcessFromHandle, Unk_TypeRecordIsA, GetContextProcess
#include "unk/game-object.h"     // NdGameObject, Character, sub_07e29c0
#include "unk/region.h"          // sub_0808250, sub_07fef30, Unk_RegionVisitFn
#include "unk/ai-coordinator.h"  // Unk_ProcessFromHandleNoCheck
#include "unk/game-ai.h"         // stimuli, Unk_AiEntity, sub_020cc60, sub_0649970, g_15790d0

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Serial counter of the stimuli (read and written with rip-relative mov only). [V]
static U32 g_1586aa0;

static inline U32 Unk_NextStimulusSerial()
{
    if (++g_1586aa0 == 0)
        ++g_1586aa0;
    return g_1586aa0;
}

// Base-constructor body (0x228300), inlined into every derived constructor.
static inline void Unk_StimulusBaseInit(Unk_AiStimulusHead* p)
{
    p->m_vtbl = &vt_014963a0[2];
    p->field_0c = 0;
    p->field_0c = GetContextProcess()->field_b0->m_frame;
}

// Liveness of a handle's process without the access hooks (inlined).
static inline bool Unk_HandleAlive(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL)
        return false;
    return p->field_8c == h.m_id;
}

static inline Process* Unk_HandleProcess(const Unk_ProcessHandle& h)
{
    // Q14: the record test is repeated before the shared helper (it folds away); it gives
    // the separate NULL returns of the image (an extra 'xor eax,eax' per test, 0x229014).
    if (h.m_pRec == NULL)
        return NULL;
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

// Distance between two positions (w ignored).
static inline float Unk_Dist(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// Q14: the same distance with the swapped-pair sum (vaddps operand order) [V 0x228672].
static inline float Unk_DistP(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
}

// Tension values 0, 1, 2 and 4 (not 3, nothing above 4). [V 0x2286de, 0x228e7e]  Meaning UNRESOLVED.
static inline bool Unk_TensionNot3(I32 t)
{
    return (U32)t <= 4 && t != 3;
}

static bool sub_02292c0(Unk_Region* pRegion, Unk_07fde00* p, void* pUser);

// @func 0x00228300
Unk_AiStimulusHead::Unk_AiStimulusHead()
{
    Unk_StimulusBaseInit(this);
}

// @func 0x00228340
// Base slot +0x40 (shared by all four vtables): the frame the stimulus was created in.
Unk_AiFrame sub_0228340(const Unk_AiStimulusHead* p)
{
    Unk_AiFrame f;
    f.m_value = p->field_0c;
    return f;
}

// ---------------------------------------------------------------------------
// Vision
// ---------------------------------------------------------------------------

// @func 0x00228350
// Slot +0x00: type id.
StringId32 sub_0228350(const Unk_AiVisionStimulus* p)
{
    return 0xdf63802c;
}

// @func 0x00228360
Unk_AiVisionStimulus* sub_0228360(Unk_AiStimulus* p)
{
    Unk_AiVisionStimulus* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)(p) == 0xdf63802c)
        r = (Unk_AiVisionStimulus*)p;
    else
        r = NULL;
    return r;
}

// @func 0x00228390
Unk_AiVisionStimulus* sub_0228390(const Unk_AiStimulus* p)
{
    Unk_AiVisionStimulus* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)((void*)p) == 0xdf63802c)
        r = (Unk_AiVisionStimulus*)p;
    else
        r = NULL;
    return r;
}

// @func 0x002283c0
Unk_AiVisionStimulus::Unk_AiVisionStimulus()
{
    Unk_StimulusBaseInit((Unk_AiStimulusHead*)this);
    m_vtbl = &vt_014963f8[2];
    field_30.m_pRec = NULL;
    field_30.m_id = 0;
    field_40 = 0;
    field_4e = 0;
    field_4c = 0;
    field_4d = 0;
    field_48 = 0;
    field_50 = -FLT_MAX;
    field_54 = -1;
    field_58 = (U32)-1;
    field_08 = Unk_NextStimulusSerial();
}

// @func 0x00228460
// Factor stored at +0x50 by 0x2284c0 (inlined there): 0.2 when +0x4d is set, else 1; 0.05 when
// slot +0x60 of the object returned by slot +0x60 of the NPC's +0x610 is true; 0 when +0x4e is set.
float sub_0228460(const Unk_AiVisionStimulus* p, Character* pNpc)
{
    float f = p->field_4d ? 0.2f : 1.0f;
    void* pCtrl = *(void**)((U8*)pNpc + 0x610);
    void* pObj = UNK_VCALL(void*, pCtrl, 0x60)(pCtrl);
    if (UNK_VCALL(bool, pObj, 0x60)(pObj))
        f = 0.05f;
    if (p->field_4e)
        f = 0.0f;
    return f;
}

// @func 0x002284c0
// Set-up when the knowledge receives the stimulus: +0x48 from the regions of the seen object
// (tag 0x7a45a4a1, 0x2292c0), +0x50 from 0x228460, +0x54 = +0x58 = 2 when +0x40 >= g_151a1c4.
void sub_02284c0(Unk_AiVisionStimulus* pStim, Character* pNpc)
{
    bool tagged;
    Process* pSrc = Unk_HandleProcess(pStim->field_30);
    tagged = false;
    if (pSrc) {
        void* pRegions = sub_07e29c0(static_cast<NdGameObject*>(pSrc));
        if (pRegions)
            sub_07fef30((Unk_07fde00*)pRegions, sub_02292c0, &tagged);
    }
    // field_48 and field_40 are floats (see the file header).
    *(float*)&pStim->field_48 = tagged ? g_151a1c4 * 0.99f : 1.0f;
    pStim->field_50 = sub_0228460(pStim, pNpc);
    I32 state = *(const float*)&pStim->field_40 >= g_151a1c4 ? 2 : 0;
    pStim->field_54 = state;
    pStim->field_58 = state;
}

// @func 0x00228610
// Slot +0x20: the stimulus is about the entity.
bool sub_0228610(const Unk_AiVisionStimulus* p, const Unk_AiEntity* pEntity)
{
    I32 kind = pEntity->field_48;
    if (kind == 5 || kind == 2)
        return false;
    if (kind == 1) {
        Unk_Vec4 pos = sub_020cc60(pEntity);
        if (Unk_DistP(p->field_10.m, pos.m) > 5.0f && p->field_4e)
            return false;
        kind = pEntity->field_48;
    }
    if (kind == 3 && Unk_TensionNot3(sub_0649970()) && !p->pad_4f)
        return false;
    Process* pMine = Unk_HandleProcess(p->field_30);
    Process* pTheirs = Unk_HandleProcess(pEntity->field_38);
    return pMine && pTheirs && pTheirs == pMine;
}

// @func 0x00228800
void sub_0228800(Unk_AiVisionStimulus* p)
{
}

// @func 0x00228810
// Slot +0x38.
void sub_0228810(const Unk_AiVisionStimulus* p, Unk_AiEntity* pEntity)
{
    ApplyStimulus(pEntity, p);
}

// ---------------------------------------------------------------------------
// Inferred
// ---------------------------------------------------------------------------

// @func 0x00228820
StringId32 sub_0228820(const Unk_AiInferredStimulus* p)
{
    return 0xba58764;
}

// @func 0x00228830
Unk_AiInferredStimulus* sub_0228830(Unk_AiStimulus* p)
{
    Unk_AiInferredStimulus* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)(p) == 0xba58764)
        r = (Unk_AiInferredStimulus*)p;
    else
        r = NULL;
    return r;
}

// @func 0x00228860
Unk_AiInferredStimulus* sub_0228860(const Unk_AiStimulus* p)
{
    Unk_AiInferredStimulus* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)((void*)p) == 0xba58764)
        r = (Unk_AiInferredStimulus*)p;
    else
        r = NULL;
    return r;
}

// @func 0x00228890
// 0xc0000000 is the "never" frame value seen elsewhere for frames [I].
Unk_AiInferredStimulus::Unk_AiInferredStimulus()
{
    Unk_StimulusBaseInit((Unk_AiStimulusHead*)this);
    m_vtbl = &vt_01496450[2];
    field_70.m_pRec = NULL;
    field_70.m_id = 0;
    field_10.m_id = 0;
    field_10.m_pRec = NULL;
    field_20 = 0;
    field_24 = 0;
    field_28 = 0;
    field_2c = 0;
    field_50 = 0;
    field_54 = 0;
    field_58 = 0;
    field_5c = 0;
    field_60 = 0;
    field_80 = 0;
    field_2c = 0xc0000000;
    field_58 = 0xc0000000;
    field_30.m = _mm_setzero_ps();
    field_50 = 0xc0000000;
    field_40.m = _mm_setzero_ps();
    field_54 = 0xc0000000;
    *(U8*)&field_60 = 0;   // byte store after the word store [V 0x228931]
    field_08 = Unk_NextStimulusSerial();
}

// @func 0x00228960
void sub_0228960(Unk_AiInferredStimulus* pStim, Character* pNpc)
{
}

// @func 0x00228970
// Slot +0x20: kind 7 entities match kind 7 stimuli; otherwise the seen object is the entity's.
bool sub_0228970(const Unk_AiInferredStimulus* p, const Unk_AiEntity* pEntity)
{
    I32 kind = pEntity->field_48;
    if (kind == 2 || kind == 5)
        return false;
    if (kind == 7 && p->field_20 == 7)
        return true;
    Process* pMine = Unk_HandleProcess(p->field_10);
    Process* pTheirs = Unk_HandleProcess(pEntity->field_38);
    return pMine && pTheirs && pTheirs == pMine;
}

// @func 0x00228ab0
void sub_0228ab0(const Unk_AiInferredStimulus* p, Unk_AiEntity* pEntity)
{
    sub_0210450(pEntity, p);
}

// ---------------------------------------------------------------------------
// Noise
// ---------------------------------------------------------------------------

// @func 0x00228ac0
StringId32 sub_0228ac0(const Unk_AiNoiseEvent* p)
{
    return 0x438e9ef3;
}

// @func 0x00228ad0
Unk_AiNoiseEvent* sub_0228ad0(Unk_AiStimulus* p)
{
    Unk_AiNoiseEvent* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)(p) == 0x438e9ef3)
        r = (Unk_AiNoiseEvent*)p;
    else
        r = NULL;
    return r;
}

// @func 0x00228b00
Unk_AiNoiseEvent* sub_0228b00(const Unk_AiStimulus* p)
{
    Unk_AiNoiseEvent* r;
    if (p == NULL)
        r = NULL;
    else if (UNK_VCALL(StringId32, p, 0x00)((void*)p) == 0x438e9ef3)
        r = (Unk_AiNoiseEvent*)p;
    else
        r = NULL;
    return r;
}

// @func 0x00228b30
// +0x64 (field_5c[2]) is not written. [V]
Unk_AiNoiseEvent::Unk_AiNoiseEvent()
{
    Unk_StimulusBaseInit((Unk_AiStimulusHead*)this);
    m_vtbl = &vt_014964a8[2];
    field_40.m_pRec = NULL;
    field_40.m_id = 0;
    field_10.m = _mm_setzero_ps();
    field_20.m = _mm_setzero_ps();
    field_30.m_pRec = NULL;
    field_30.m_id = 0;
    field_50 = 1.0f;
    field_54 = 1.0f;
    field_58 = 0;
    field_5c[0] = (U32)-1;
    field_5c[1] = 0;
    field_5c[3] = 0;
    field_6c = 0;
    field_6d = 0;
    field_08 = Unk_NextStimulusSerial();
}

// @func 0x00228be0
void sub_0228be0(Unk_AiNoiseEvent* pStim)
{
    pStim->field_6d = Unk_HandleAlive(pStim->field_30);
}

// @func 0x00228c20
// Slot +0x20.  Settings kind 9 (+0x5c) and entity kind 5 only match each other; kind 1 settings
// and kind 2 entities never match; noise 0xc6fe7863 never matches a kind 3 entity.  For kind 3
// settings, a far (> 5) entity whose process is not of type g_15790d0 does not match in tension
// states 0, 1, 2 and 4.  Otherwise the sources must be the same process.
bool sub_0228c20(const Unk_AiNoiseEvent* p, const Unk_AiEntity* pEntity)
{
    I32 settings = (I32)p->field_5c[0];
    I32 kind = pEntity->field_48;
    if (settings == 9 || kind == 5)
        return (settings == 9) == (kind == 5);
    if (settings == 1)
        return false;
    if (kind == 2)
        return false;
    if (kind == 3 && p->field_58 == 0xc6fe7863)
        return false;
    if (settings == 3 && Unk_HandleProcess(pEntity->field_10)) {
        Process* pProc = Unk_ProcessFromHandleNoCheck(pEntity->field_10.m_pRec);
        if (pEntity->field_48 != 1 && !Unk_TypeRecordIsA(pProc->field_38, &g_15790d0)) {
            NdGameObject* pObj = static_cast<NdGameObject*>(Unk_HandleProcess(pEntity->field_10));
            Locator loc = pObj->m_boundFrame.GetLocatorWs();
            if (Unk_Dist(loc.m_pos.m, p->field_10.m) > 5.0f && Unk_TensionNot3(sub_0649970()))
                return false;
        }
    }
    Process* pMine = Unk_HandleProcess(p->field_30);
    Process* pTheirs = Unk_HandleProcess(pEntity->field_38);
    return pMine && pTheirs && pTheirs == pMine;
}

// @func 0x00228fb0
void sub_0228fb0(const Unk_AiNoiseEvent* p, Unk_AiEntity* pEntity)
{
    sub_0210e30(pEntity, p);
}

// ---------------------------------------------------------------------------
// Base-class defaults and per-kind accessors (emitted last)
// ---------------------------------------------------------------------------

// @func 0x00228fc0
// Base slot +0x08: no source.
Process* sub_0228fc0(const Unk_AiStimulusHead* p)
{
    return NULL;
}

// @func 0x00228fd0
// Base slot +0x10: slot +0x08.
Process* sub_0228fd0(const Unk_AiStimulusHead* p)
{
    return UNK_VCALL(Process*, p, 0x08)((void*)p);
}

// @func 0x00228fe0
// Base slot +0x28.
bool sub_0228fe0(const Unk_AiStimulusHead* p)
{
    return true;
}

// @func 0x00228ff0
// Base slot +0x30.
bool sub_0228ff0(const Unk_AiStimulusHead* p)
{
    return false;
}

// @func 0x00229000
// Vision slot +0x08: the seen object.
Process* sub_0229000(const Unk_AiVisionStimulus* p)
{
    return Unk_HandleProcess(p->field_30);
}

// @func 0x00229080
// Vision slot +0x18: the seen object is gone.
bool sub_0229080(const Unk_AiVisionStimulus* p)
{
    return !Unk_HandleAlive(p->field_30);
}

// @func 0x002290b0
Process* sub_02290b0(const Unk_AiInferredStimulus* p)
{
    return Unk_HandleProcess(p->field_10);
}

// @func 0x00229130
bool sub_0229130(const Unk_AiInferredStimulus* p)
{
    if (Unk_HandleAlive(p->field_10))
        return false;
    return p->field_20 != 7;
}

// @func 0x00229160
bool sub_0229160(const Unk_AiInferredStimulus* p)
{
    return ((const bool*)&p->field_80)[0];
}

// @func 0x00229170
bool sub_0229170(const Unk_AiInferredStimulus* p)
{
    return ((const bool*)&p->field_80)[2];
}

// @func 0x00229180
Process* sub_0229180(const Unk_AiNoiseEvent* p)
{
    return Unk_HandleProcess(p->field_30);
}

// @func 0x00229200
// Noise slot +0x10: no source for settings kind 9.
Process* sub_0229200(const Unk_AiNoiseEvent* p)
{
    if (p->field_5c[0] == 9)
        return NULL;
    return UNK_VCALL(Process*, p, 0x08)((void*)p);
}

// @func 0x00229210
bool sub_0229210(const Unk_AiNoiseEvent* p)
{
    if (!p->field_6d)
        return false;
    return !Unk_HandleAlive(p->field_30);
}

// @func 0x00229240
// Noise slot +0x48 (the tenth slot): same body as slot +0x08.
Process* sub_0229240(const Unk_AiNoiseEvent* p)
{
    return Unk_HandleProcess(p->field_30);
}

// @func 0x002292c0
// Region visitor of 0x2284c0: stops at the first region whose int tag 0x7a45a4a1 is non-zero
// and sets *pUser.
static bool sub_02292c0(Unk_Region* pRegion, Unk_07fde00* p, void* pUser)
{
    bool cont = true;
    I32 value = 0;
    if (pRegion && sub_0808250(pRegion, 0x7a45a4a1, &value) && value != 0) {
        cont = false;
        *(bool*)pUser = true;
    }
    return cont;
}
