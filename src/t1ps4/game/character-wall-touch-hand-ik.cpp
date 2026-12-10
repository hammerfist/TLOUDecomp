// t1ps4/src/game/character-wall-touch-hand-ik.cpp (TU 65, 0x5e810..0x61c44, 17 functions; 12
// reconstructed).  Reconstruction by o55-gply-5.  Path from the TU's path string in the image
// (unique-cpp-path-string in the database; the string sits next to the empty string passed to
// ScopedTempAllocator and to the 'Couldn't find wall anim %s' message).
//
// Unk_147b138 (named after its vtable; class name UNRESOLVED): a character's wall-touch hand IK,
// 0x390 bytes, allocated by the factory 0x5e810 (caller 0x49d6b0 in player.cpp).  The same
// leading layout as the hand IK of character-hand-ik.cpp (owner +0x08, two arm IK chains
// +0x10 / +0x60, ray-cast job +0xb0; blend moving towards a target at a rate per second), plus
// four bound frames, per-hand weights and two anim tracks (+0x350 / +0x370) that play the wall
// anims on four simple layers.  Layout file-local (no other TU touches its members).
//
// Vtable 0x147b138 (11 slots): D1 0x5e8d0, D0 0x5e910, Init 0x5e960, Update 0x5ea40, 0x5ebf0,
// IsActive 0x5ec00, FadeIn 0x5ec20, FadeOut 0x5eca0, Relocate 0x5ece0, PlayWallAnims 0x5ed50,
// StopWallAnims 0x5f0f0 (slot names [I]).
//
// Not reconstructed (claims released): 0x5f1c0 (3087 bytes), 0x5fdd0 (1243), 0x602b0 (1452),
// 0x60860 (3305): the four update steps called by Update (ray results and kicks, per-hand IK
// targets and solves); 0x61550 (1780).  They are declared below.
//
// Names with evidence: none.
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/simd-vec.h"
#include "unk/process.h"         // Process, GetProcessDeltaTime
#include "unk/bound-frame.h"     // BoundFrame
#include "unk/game-object.h"     // Unk_CastJob, sub_0935bc0, sub_0927c10
#include "unk/gamelib-script.h"  // sub_07dcc00
#include "unk/anim-layer.h"      // Unk_ArmIkChain, Unk_AnimTrack, simple layers, sub_0a17d80, sub_0a180d0
#include "unk/state-script.h"    // g_1642b90, sub_0776d40
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/game-player.h"     // g_15f5110

void* operator new(size_t size);

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

class Unk_147b138
{
public:
    Unk_147b138()
        : m_264(0.0f), m_268(0.0f), m_33c(0), m_340(0), m_344(0), m_348(0), m_34c(0)
    {
        sub_0935bc0((Unk_CastJob*)m_job);
    }
    virtual ~Unk_147b138();                                         // +0x00 / +0x08
    virtual bool Init(Process* pOwner);                             // +0x10
    virtual void Update(float f, bool b);                           // +0x18
    virtual void vf_20(float f);                                    // +0x20 sets +0x260
    virtual bool IsActive();                                        // +0x28 target > 0
    virtual void FadeIn(float a, float time);                       // +0x30
    virtual void FadeOut(float time);                               // +0x38
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x40
    virtual void PlayWallAnims(StringId32 animA, StringId32 animB); // +0x48
    virtual void StopWallAnims();                                   // +0x50

    Process*       m_pOwner;       // +0x08 [V]
    Unk_ArmIkChain m_chain[2];     // +0x10, +0x60 [V] left, right (arm index 0 / 1)
    U8             m_job[0xd0];    // +0xb0 [V] ray-cast job (ctor sub_0935bc0, dtor sub_0927c10)
    BoundFrame     m_180;          // +0x180 [V] default-constructed
    BoundFrame     m_1e0;          // +0x1e0 [V]
    float          m_240;          // +0x240 [V] 1.0 (Init)
    float          m_244;          // +0x244 [V] 1.0 (Init)
    float          m_blend;        // +0x248 [V]
    float          m_24c;          // +0x24c [V] FadeIn argument
    float          m_target;       // +0x250 [V] blend target
    float          m_rate;         // +0x254 [V] blend rate (1 / time)
    float          m_258;          // +0x258 [V] per-hand weight [I] (left)
    float          m_25c;          // +0x25c [V] per-hand weight [I] (right)
    float          m_260;          // +0x260 [V] 1.4 (Init), set by slot 0x20
    float          m_264;          // +0x264 [V]
    float          m_268;          // +0x268 [V]
    U32            pad_26c;
    BoundFrame     m_270;          // +0x270 [V]
    BoundFrame     m_2d0;          // +0x2d0 [V]
    U8             m_330;          // +0x330 [V]
    U8             m_331;          // +0x331 [V]
    U16            pad_332;
    float          m_334;          // +0x334 [V] -1.0 (Init)
    float          m_338;          // +0x338 [V] -1.0 (Init)
    U32            m_33c;          // +0x33c [V] 0 (16-byte clear with +0x340..+0x348)
    U32            m_340;
    U32            m_344;
    U32            m_348;
    U32            m_34c;          // +0x34c [V] 0
    Unk_AnimTrack  m_trackB;       // +0x350 [V] anim of the second argument of PlayWallAnims
    Unk_AnimTrack  m_trackA;       // +0x370 [V] anim of the first argument
};

// The four update steps (UNRESOLVED: not reconstructed).
void sub_005f1c0(Unk_147b138* pIk, bool b, float f);   // 0x5f1c0 (esi, xmm0 [V 0x5eb50])
void sub_005fdd0(Unk_147b138* pIk);                     // 0x5fdd0
void sub_00602b0(Unk_147b138* pIk);                     // 0x602b0
void sub_0060860(Unk_147b138* pIk);                     // 0x60860

// @func 0x0005e810
Unk_147b138* sub_005e810()
{
    return new Unk_147b138;
}

// @func 0x0005e8d0 sym=_ZN11Unk_147b138D2Ev
// @func 0x0005e910 sym=_ZN11Unk_147b138D0Ev
Unk_147b138::~Unk_147b138()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x0005e960
bool Unk_147b138::Init(Process* pOwner)
{
    m_pOwner = pOwner;
    m_blend = 0.0f;
    m_target = 0.0f;
    m_rate = 1.0f;
    m_330 = 0;
    m_331 = 0;
    m_268 = 0.0f;
    m_264 = 0.0f;
    m_258 = 0.0f;
    m_25c = 0.0f;
    m_33c = 0;
    m_340 = 0;
    m_344 = 0;
    m_348 = 0;
    m_34c = 0;
    m_334 = -1.0f;
    m_338 = -1.0f;
    m_240 = 1.0f;
    m_244 = 1.0f;
    m_260 = 1.4f;
    m_chain[0].Init(pOwner, 0, false, false);
    return m_chain[1].Init(pOwner, 1, false, false);
}

// @func 0x0005ea40
// Moves the blend towards its target and fades out when the owner's flag +0x578 bit 0 is set;
// with f >= 0, the global switch g_15f5110 +0x52 and an active blend, plays the wall anims and
// runs the four steps, then finishes the chains (reset both when both hand weights are below
// 0.01); otherwise stops the anims.
void Unk_147b138::Update(float f, bool b)
{
    const float target = m_target;
    const float rate = m_rate;
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    const float diff = target - m_blend;
    float d;
    if (0.0f > diff) {
        const float lo = -step;
        d = diff > lo ? diff : lo;
    } else {
        d = diff < step ? diff : step;
    }
    m_blend = m_blend + d;
    if (UNK_AT(U8, m_pOwner, 0x578) & 1)
        FadeOut(0.0f);
    if (f >= 0.0f && g_15f5110[0x52] && IsActive()) {
        ScopedTempAllocator alloc("", 0, "");
        sub_0a17d80(&m_chain[0]);
        sub_0a17d80(&m_chain[1]);
        PlayWallAnims(0x381e5567, 0x9d1e1fa1);
        sub_005f1c0(this, b, f);
        sub_005fdd0(this);
        sub_00602b0(this);
        sub_0060860(this);
        if (0.01f > m_258 && 0.01f > m_25c) {
            Unk_JointChainBase* pChain0 = &m_chain[0];
            pChain0->vf_28();
            Unk_JointChainBase* pChain1 = &m_chain[1];
            pChain1->vf_28();
        } else {
            sub_0a180d0(&m_chain[0], true);
            sub_0a180d0(&m_chain[1], true);
        }
    } else {
        StopWallAnims();
        m_330 = 0;
        m_331 = 0;
    }
}

// @func 0x0005ebf0
void Unk_147b138::vf_20(float f)
{
    m_260 = f;
}

// @func 0x0005ec00
// Tests the target, not the current blend [V 0x5ec00].
bool Unk_147b138::IsActive()
{
    return m_target > 0.0f;
}

// @func 0x0005ec20
// While the process of the handle at g_15f5110 +0x18 exists, fades out over 0.2 s instead.
void Unk_147b138::FadeIn(float a, float time)
{
    // Handle check without the process access hooks (as compiled [V 0x5ec20..0x5ec46]).
    Unk_ProcessHandleRec* pRec = UNK_AT(Unk_ProcessHandleRec*, g_15f5110, 0x18);
    U32 id = UNK_AT(U32, g_15f5110, 0x20);
    if (pRec && id && pRec->m_pProcess && pRec->m_pProcess->field_8c == id) {
        FadeOut(0.2f);
        return;
    }
    m_target = 1.0f;
    m_24c = a;
    if (time == 0.0f)
        m_blend = 1.0f;
    else
        m_rate = 1.0f / time;
}

// @func 0x0005eca0
void Unk_147b138::FadeOut(float time)
{
    m_target = 0.0f;
    if (time == 0.0f)
        m_blend = 0.0f;
    else
        m_rate = 1.0f / time;
}

// @func 0x0005ece0
void Unk_147b138::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
    Unk_JointChainBase* pChain0 = &m_chain[0];
    pChain0->vf_18(delta, lo, hi);
    Unk_JointChainBase* pChain1 = &m_chain[1];
    pChain1->vf_18(delta, lo, hi);
}

// Plays the track's anim on a simple layer (created with the given kind and priority 0xf when
// missing) and fades the layer in fully at once.
static inline void PlayWallAnim(void* pAc, Unk_AnimSimpleLayer* pLayer, StringId32 layerId, uint32_t kind,
                                const Unk_AnimTrack& track, const Unk_AnimSimplePlayParams& params)
{
    if (!pLayer)
        pLayer = (Unk_AnimSimpleLayer*)sub_09f9460(pAc, layerId, kind, 0xf);
    if (!sub_09e10a0(pLayer, (Unk_9f99e0_Entry*)track.m_10, &params))
        sub_0776d40(&g_1642b90, "Couldn't find wall anim %s\n", "");
    sub_09f5120(pLayer, 1, 0.01f, 0.0f);
}

// @func 0x0005ed50
// Refreshes both anim tracks, then plays anim A on layers 0xd8376565 / 0xf4a46d3 and anim B
// on layers 0xcc6cf18 / 0xa4c69580 (the second pair with params m_17 cleared).
void Unk_147b138::PlayWallAnims(StringId32 animA, StringId32 animB)
{
    void* pAc = sub_07dcc00(m_pOwner);
    m_trackB.Set(animB);
    m_trackA.Set(animA);
    m_trackA = sub_09f9790(pAc, m_trackA);
    m_trackB = sub_09f9790(pAc, m_trackB);

    Unk_AnimSimpleLayer* pLayer0 = sub_09f9d20(pAc, 0xd8376565);
    Unk_AnimSimpleLayer* pLayer1 = sub_09f9d20(pAc, 0xcc6cf18);
    Unk_AnimSimplePlayParams params;
    params.m_17 = 1;
    PlayWallAnim(pAc, pLayer0, 0xd8376565, 1, m_trackA, params);
    PlayWallAnim(pAc, pLayer1, 0xcc6cf18, 2, m_trackB, params);

    Unk_AnimSimpleLayer* pLayer2 = sub_09f9d20(pAc, 0xf4a46d3);
    Unk_AnimSimpleLayer* pLayer3 = sub_09f9d20(pAc, 0xa4c69580);
    params.m_17 = 0;
    PlayWallAnim(pAc, pLayer2, 0xf4a46d3, 1, m_trackA, params);
    PlayWallAnim(pAc, pLayer3, 0xa4c69580, 2, m_trackB, params);
}

// @func 0x0005f0f0
// Fades the four wall-anim layers out over 0.2 s and clears the hand weights.
void Unk_147b138::StopWallAnims()
{
    sub_09fb640(sub_07dcc00(m_pOwner), 0xd8376565, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xcc6cf18, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xf4a46d3, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xa4c69580, 1, 0.2f);
    m_25c = 0.0f;
    m_268 = 0.0f;
    m_258 = 0.0f;
    m_264 = 0.0f;
}
