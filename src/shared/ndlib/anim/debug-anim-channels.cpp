// shared/src/ndlib/anim/debug-anim-channels.cpp (TU 1077, 0x9c58a0..0x9c6b74, 17 functions).
// Reconstruction by o55-ndanim-12.  Path: the TU's unique .cpp path string, passed by the asserts
// of Init, AddChannel, Build and BuildFrame.
//
// Debug anim channels: a singleton (s_pDebugAnimChannels [N assert 'Init'], bss 0x17163e8, 0x60
// bytes) holding a hash table from {anim, channel id} to a sampled channel (one frame per anim
// frame: rotation, translation, scale).  The singleton is an anim-table listener
// (Unk_AnimTableListener, unk/anim-layer.h): when an art group logs out it drops the channels of
// every anim of the group.  Channels are built frame by frame through a builder object with one
// virtual, BuildFrame [N assert function name]: one builder samples a joint, the other the
// centre of mass of the skeleton.  Build re-samples every frame through sub_09f27d0 and asserts
// that the stored frame reproduces it.
//
// Role names of the methods without an assert are INFERRED and kept as placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/hash.h"             // sub_0c685e0 (FNV-1a)
#include "unk/hashtable.h"        // Unk_HashTable
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, sub_0c81070
#include "unk/startup.h"          // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"            // sub_0c81270
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"       // Unk_AnimTableListener, Unk_9f99e0_Entry, sub_09d13b0, ...
#include "unk/feature.h"          // Unk_FeatureList (corelib ListArray)
#include "unk/game-object.h"      // sub_095d3d0

#define DEBUG_ANIM_CHANNELS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/debug-anim-channels.cpp"

// @func 0x009c58a0 sym=_ZL11sub_09c58a0PcmPKcz
// @func 0x009c5960 sym=_ZL11sub_09c5960PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c58a0, sub_09c5960)

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// One sampled frame, 0x28 bytes (array stride 0x28 [V 0x9c61d1, 0x9c6573]).  Rotation quaternion,
// translation xyz, scale xyz [I from the Build asserts 'quatDot', 'transError', 'scaleError'].
struct Unk_DebugAnimChannelFrame
{
    float m_quat[4];    // +0x00 [V 0x9c63ba]
    float m_trans[3];   // +0x10 [V 0x9c62b4]
    float m_scale[3];   // +0x1c [V 0x9c6340]
};

// A channel (0x10 bytes, operator new [V 0x9c61c4]).
struct Unk_DebugAnimChannel
{
    uint16_t                   m_numFrames;   // +0x00 [V 0x9c61dd] anim frame count
    uint16_t                   m_02;          // +0x02 [V 0x9c61e6] 0x100; meaning UNRESOLVED
    uint32_t                   pad_04;
    Unk_DebugAnimChannelFrame* m_pFrames;     // +0x08 [V 0x9c61f6]
};

// Channel builder: one virtual (vt_14eaaf0 / vt_14eab08 have a single slot each).
class Unk_DebugAnimChannelBuilder
{
public:
    virtual void BuildFrame(const Unk_9f99e0_Entry* pAnim, float phase,
                            Unk_DebugAnimChannelFrame* pOut) = 0;
};

// Joint builder, vt_14eaaf0 (0x10 bytes [I]).
class Unk_DebugJointChannelBuilder : public Unk_DebugAnimChannelBuilder
{
public:
    Unk_DebugJointChannelBuilder(int32_t jointIndex);
    virtual void BuildFrame(const Unk_9f99e0_Entry* pAnim, float phase,
                            Unk_DebugAnimChannelFrame* pOut);

    int32_t m_jointIndex;   // +0x08 [V 0x9c65be, 0x9c66d7]
};

// Centre-of-mass builder, vt_14eab08 (8 bytes [I]).
class Unk_DebugComChannelBuilder : public Unk_DebugAnimChannelBuilder
{
public:
    Unk_DebugComChannelBuilder();
    virtual void BuildFrame(const Unk_9f99e0_Entry* pAnim, float phase,
                            Unk_DebugAnimChannelFrame* pOut);
};

// Hash key: the anim and a channel id.  Hashed as FNV-1a of the pointer (8 bytes) xor FNV-1a of
// the id (4 bytes).  [V 0x9c5c4b..0x9c5c76]
struct Unk_DebugAnimChannelKey
{
    const Unk_9f99e0_Entry* m_pAnim;       // +0x00
    uint32_t                m_channelId;   // +0x08
};

static inline bool operator==(const Unk_DebugAnimChannelKey& a, const Unk_DebugAnimChannelKey& b)
{
    return a.m_pAnim == b.m_pAnim && a.m_channelId == b.m_channelId;
}

typedef Unk_HashTable<Unk_DebugAnimChannelKey, Unk_DebugAnimChannel*> Unk_DebugAnimChannelTable;

template <>
inline uint32_t Unk_DebugAnimChannelTable::Hash(Unk_DebugAnimChannelKey key) const
{
    uint32_t h = sub_0c685e0(&key.m_pAnim, 8, 0x811c9dc5u);
    return sub_0c685e0(&key.m_channelId, 4, 0x811c9dc5u) ^ h;
}

// Corelib ListArray of channel ids (m_size, m_allocSize, data).  [V 0x9c5f98, 0x9c604f]
typedef Unk_FeatureList<uint32_t> Unk_DebugChannelIdList;

// The singleton, 0x60 bytes (operator new(0x60) [V 0x9c5ae7]), vt_14eab20 (7 slots; only slot 3
// is defined in this TU, the others are empty inline virtuals emitted elsewhere).
class Unk_DebugAnimChannels : public Unk_AnimTableListener
{
public:
    Unk_DebugAnimChannels()
    {
        m_pNext = NULL;
        m_pPrev = NULL;
        m_table.m_buckets = NULL;
        m_table.m_pDeadList = NULL;
        m_table.m_numBuckets = 0;
        m_table.m_initialized = false;
    }

    static void Init();
    Unk_DebugAnimChannel* sub_09c5c30(const Unk_9f99e0_Entry* pAnim, uint32_t channelId);
    void AddChannel(const Unk_9f99e0_Entry* pAnim, uint32_t channelId, Unk_DebugAnimChannel* pChannel);
    void sub_09c5e10(const Unk_9f99e0_Entry* pAnim);
    void sub_09c5f80(const Unk_9f99e0_Entry* pAnim, Unk_DebugChannelIdList* pOut);
    virtual void vf_18(Unk_AnimArtGroup* pGroup);
    Unk_DebugAnimChannel* Build(const Unk_9f99e0_Entry* pAnim, Unk_DebugAnimChannelBuilder* pBuilder);

    Unk_DebugAnimChannelTable m_table;   // +0x18 [V 0x9c5b28..0x9c5bff]
};

// Parameter block of the BuildChannelFrame job (0x20 bytes, sub_0c81270 context 0xb [V 0x9c6220]).
struct Unk_BuildChannelFrameParams
{
    Unk_DebugAnimChannelBuilder* m_pBuilder;   // +0x00
    const Unk_9f99e0_Entry*      m_pAnim;      // +0x08
    float                        m_phase;      // +0x10
    uint32_t                     pad_14;
    Unk_DebugAnimChannelFrame*   m_pOut;       // +0x18
};

// Skeleton hierarchy header (Unk_AnimSkelInfo::m_28); file-local overlay, only the joint count
// is read here.  [V 0x9c6621]
struct Unk_DebugSkelHierarchy
{
    uint8_t  pad_00[0xc];
    uint16_t m_numJoints;   // +0x0c [I]
};

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------

// s_pDebugAnimChannels [N assert 'Init'].  Accessed with lea + load, hence extern.
extern Unk_DebugAnimChannels* g_17163e8;
Unk_DebugAnimChannels* g_17163e8;

// Lock of Build (bss 0x1716410), constructed by the static initialiser.
struct Unk_DebugAnimChannelsLock : Unk_SpinLock
{
    Unk_DebugAnimChannelsLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};

static void BuildChannelFrame(uint64_t arg);

// @func 0x009c6b40 sym=_GLOBAL__sub_I_debug_anim_channels.cpp
// Static initialiser: registers the BuildChannelFrame job name (record g_17163f0), then constructs
// the lock s_lock (declaration order = initialisation order).
static Unk_JobNameRecord g_17163f0;   // bss 0x17163f0
struct Unk_BuildChannelFrameRegistrar   // INFERRED: registration object of the job-name macro
{
    Unk_BuildChannelFrameRegistrar() { sub_0002570(&g_17163f0, "BuildChannelFrame", BuildChannelFrame); }
};
static Unk_BuildChannelFrameRegistrar s_buildChannelFrameRegistrar;
static Unk_DebugAnimChannelsLock s_lock;   // bss 0x1716410

// ---------------------------------------------------------------------------
// Vector helpers (file-local)
// ---------------------------------------------------------------------------

// Three floats as a vector; the w lane is a don't-care that the image fills with y.  [V 0x9c62ca]
static inline __m128 LoadXyz(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

static inline void StoreXyz(float* p, __m128 v)
{
    p[0] = v[0];
    p[1] = v[1];
    p[2] = v[2];
}

static inline bool IsFiniteXyz(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(v, 0xa4), inf), inf)) == 0;
}

// Position (row 3) and rotation quaternion of a joint matrix: the matrix is rebuilt with w = 0 in
// rows 0..2 and w = 1 in row 3, then converted by sub_0cd1060.  INFERRED: an inlined helper (its
// locals sit above the caller's in the frame [V 0x9c66cf..0x9c6724]); its name is UNRESOLVED.
static inline void MatrixToPosRot(const Unk_Mat44& jm, Unk_Vec4* pPos, Unk_Vec4* pRot)
{
    const __m128i zero = _mm_setzero_si128();
    Unk_Mat44 m;
    m.row[0] = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(jm.row[0].m), 0x3f));
    m.row[1] = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(jm.row[1].m), 0x3f));
    m.row[2] = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(jm.row[2].m), 0x3f));
    m.row[3] = _mm_blend_ps(jm.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_Vec4 q;
    sub_0cd1060(&q, m);
    *pRot = q;
    *pPos = m.row[3];
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x009c5a80
void Unk_DebugAnimChannels::Init()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    RECON_ASSERT(g_17163e8 == NULL, "s_pDebugAnimChannels == NULL", DEBUG_ANIM_CHANNELS_FILE, "Init",
                 0x20);
    Unk_DebugAnimChannels* p = new Unk_DebugAnimChannels;
    g_17163e8 = p;
    p->m_table.Init(0x80, "", 0, "");
    PopAllocator();
}

// Returns the singleton.
// @func 0x009c5c20
Unk_DebugAnimChannels* sub_09c5c20()
{
    return g_17163e8;
}

// Channel of {pAnim, channelId}, or NULL.
// @func 0x009c5c30
Unk_DebugAnimChannel* Unk_DebugAnimChannels::sub_09c5c30(const Unk_9f99e0_Entry* pAnim,
                                                         uint32_t channelId)
{
    Unk_DebugAnimChannelKey key = { pAnim, channelId };
    Unk_DebugAnimChannelTable::Iter it = m_table.Find(key);
    if (it.node == m_table.EndNode())
        return NULL;
    return it.node->value;
}

// @func 0x009c5ce0
void Unk_DebugAnimChannels::AddChannel(const Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                                       Unk_DebugAnimChannel* pChannel)
{
    Unk_DebugAnimChannelKey key = { pAnim, channelId };
    Unk_DebugAnimChannelTable::Iter it = m_table.Find(key);
    if (it.node != m_table.EndNode()) {
        RECON_ASSERTF(false, "false", DEBUG_ANIM_CHANNELS_FILE, "AddChannel", 0x43,
                      "Attempting to add a channel that already exists");
    } else {
        m_table.Insert(key, pChannel, 1);
    }
}

// Frees and removes every channel of pAnim.  The frame array is freed and the node's value
// cleared before the channel object itself is deleted, so the second delete always sees NULL
// and the 0x10-byte channel object leaks (original bug, kept).  [V 0x9c5eed..0x9c5f18]
// @func 0x009c5e10
void Unk_DebugAnimChannels::sub_09c5e10(const Unk_9f99e0_Entry* pAnim)
{
    Unk_DebugAnimChannelTable::Iter it = m_table.Begin();
    while (it.node != m_table.EndNode()) {
        Unk_DebugAnimChannelTable::Node* node = it.node;
        if (node->key.m_pAnim != pAnim) {
            Unk_DebugAnimChannelTable::Advance(it);
            continue;
        }

        Unk_DebugAnimChannelFrame* pFrames = node->value->m_pFrames;
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctxFrames;
        ctxFrames.field_00 = 8;
        sub_0c7e290(&ctxFrames);
        if (pFrames)
            sub_0c81070(pFrames);
        node->value = NULL;
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctxChannel;
        ctxChannel.field_00 = 8;
        sub_0c7e290(&ctxChannel);
        if (node->value)
            sub_0c81050(node->value);
        node->value = NULL;

        // Inlined erase: compute the next iterator, unlink, push the node on the dead list.
        Unk_DebugAnimChannelTable::Iter next = it;
        Unk_DebugAnimChannelTable::Advance(next);
        Unk_DebugAnimChannelTable::Node* prev = node->prev;
        if (prev)
            prev->next = node->next;
        Unk_DebugAnimChannelTable::Node* nx = node->next;
        if (nx)
            nx->prev = prev;
        if (*it.bucket == node)
            *it.bucket = nx;
        node->next = m_table.m_pDeadList;
        m_table.m_pDeadList = node;
        it = next;
    }
}

// Collects the channel ids of pAnim into *pOut (cleared first).
// @func 0x009c5f80
void Unk_DebugAnimChannels::sub_09c5f80(const Unk_9f99e0_Entry* pAnim, Unk_DebugChannelIdList* pOut)
{
    pOut->m_size = 0;
    for (Unk_DebugAnimChannelTable::Iter it = m_table.Begin(); it.node != m_table.EndNode();
         Unk_DebugAnimChannelTable::Advance(it)) {
        if (it.node->key.m_pAnim == pAnim)
            pOut->PushBack(it.node->key.m_channelId);
    }
}

// Listener slot 3 (art group logout begins): drop the channels of every anim of the group.
// @func 0x009c60a0
void Unk_DebugAnimChannels::vf_18(Unk_AnimArtGroup* pGroup)
{
    int64_t numEntries = pGroup->m_numEntries;
    Unk_AnimArtGroupEntry* pEntries = pGroup->m_pEntries;
    // Q14: Walk the art group up to its one-past-the-end entry.
    const auto* end = pEntries + numEntries;
    for (auto* entry = pEntries; entry != end; ++entry) {
        Unk_9f99e0_Entry** ppItem = entry->m_ppItem;
        if (!ppItem)
            continue;
        Unk_9f99e0_Entry* pItem = *ppItem;
        if (pItem->m_pHeader[0] == 0x4d494e41)   // 'ANIM'
            sub_09c5e10(pItem);
    }
}

// Job entry registered as "BuildChannelFrame" (record g_17163f0).
// @func 0x009c6110
void BuildChannelFrame(uint64_t arg)
{
    Unk_BuildChannelFrameParams* pParams = (Unk_BuildChannelFrameParams*)arg;
    pParams->m_pBuilder->BuildFrame(pParams->m_pAnim, pParams->m_phase, pParams->m_pOut);
}

// Builds the channel of pAnim with pBuilder: one frame per anim frame, then checks each frame
// against a re-sample through sub_09f27d0.  The job parameter blocks are allocated (context 0xb)
// and the job body runs inline; the blocks are never freed here.  `this` is not used.
// @func 0x009c6130
Unk_DebugAnimChannel* Unk_DebugAnimChannels::Build(const Unk_9f99e0_Entry* pAnim,
                                                   Unk_DebugAnimChannelBuilder* pBuilder)
{
    Unk_SpinLockAcquire(&s_lock.m_word);

    uint16_t numFrames = pAnim->field_28->field_22;
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    Unk_DebugAnimChannel* pChannel = new Unk_DebugAnimChannel;
    pChannel->m_numFrames = numFrames;
    pChannel->m_02 = 0x100;
    Unk_DebugAnimChannelFrame* pFrames = new Unk_DebugAnimChannelFrame[numFrames];
    pChannel->m_pFrames = pFrames;
    PopAllocator();

    for (uint32_t i = 0; i != numFrames; i++) {
        Unk_AllocContext jobCtx;
        jobCtx.field_00 = 0xb;
        Unk_BuildChannelFrameParams* pParams =
            (Unk_BuildChannelFrameParams*)sub_0c81270(0x20, &jobCtx, 0x10);
        pParams->m_pBuilder = pBuilder;
        pParams->m_pAnim = pAnim;
        pParams->m_phase = (float)(int32_t)i;
        pParams->m_pOut = &pFrames[i];
        BuildChannelFrame((uint64_t)pParams);
    }

    for (uint32_t i = 0; i != numFrames; i++) {
        Unk_AnimJointXform testParams;
        sub_09f27d0(pChannel, (uint16_t)i, &testParams);
        const Unk_DebugAnimChannelFrame& frame = pFrames[i];

        __m128 dt = _mm_sub_ps(LoadXyz(frame.m_trans), testParams.m_trans.m);
        float transError = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(dt, dt) /* Q14: swapped-pair add order */));
        __m128 ds = _mm_sub_ps(LoadXyz(frame.m_scale), testParams.m_scale.m);
        float scaleError = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(ds, ds) /* Q14: swapped-pair add order */));
        float quatDot = _mm_cvtss_f32(UnkV_Dot4(testParams.m_rot.m, _mm_loadu_ps(frame.m_quat)));

        RECON_ASSERT(transError < 0.001f, "transError < 0.001f", DEBUG_ANIM_CHANNELS_FILE, "Build", 0xe6);
        RECON_ASSERT(scaleError < 0.001f, "scaleError < 0.001f", DEBUG_ANIM_CHANNELS_FILE, "Build", 0xe7);
        RECON_ASSERT(quatDot >= 0.999f, "quatDot >= 0.999f", DEBUG_ANIM_CHANNELS_FILE, "Build", 0xe8);
        RECON_ASSERT(sub_0c6e5d0(testParams.m_rot), "IsNormal(testParams.m_quat)",
                     DEBUG_ANIM_CHANNELS_FILE, "Build", 0xe9);
        RECON_ASSERT(IsFiniteXyz(testParams.m_scale.m), "IsFinite(testParams.m_scale)",
                     DEBUG_ANIM_CHANNELS_FILE, "Build", 0xea);
        RECON_ASSERT(IsFiniteXyz(testParams.m_trans.m), "IsFinite(testParams.m_trans)",
                     DEBUG_ANIM_CHANNELS_FILE, "Build", 0xeb);
    }

    Unk_SpinLockRelease(&s_lock.m_word);
    return pChannel;
}

// @func 0x009c65b0
Unk_DebugJointChannelBuilder::Unk_DebugJointChannelBuilder(int32_t jointIndex)
    : m_jointIndex(jointIndex)
{
}

// Frame of joint m_jointIndex: rotation and translation from its joint matrix, scale from its
// joint record.
// @func 0x009c65d0
void Unk_DebugJointChannelBuilder::BuildFrame(const Unk_9f99e0_Entry* pAnim, float phase,
                                              Unk_DebugAnimChannelFrame* pOut)
{
    ScopedTempAllocator alloc("", 0, "");
    const Unk_AnimSkelInfo* pSkel = sub_09d13b0(pAnim->m_skelId);
    Unk_Mat44* pMats = new Unk_Mat44[((Unk_DebugSkelHierarchy*)pSkel->m_28)->m_numJoints];
    Unk_AnimJointXform* pXforms =
        new Unk_AnimJointXform[((Unk_DebugSkelHierarchy*)pSkel->m_28)->m_numJoints];

    Unk_Mat44 xform;
    xform.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    xform.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    xform.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    xform.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    bool valid = sub_09dd7e0(&xform, pSkel, pAnim, pMats, pXforms, NULL, NULL, false, phase);
    if (valid) {
        Unk_Vec4 pos;
        Unk_Vec4 rot;
        MatrixToPosRot(pMats[m_jointIndex], &pos, &rot);
        StoreXyz(pOut->m_trans, pos.m);
        _mm_storeu_ps(pOut->m_quat, rot.m);
        StoreXyz(pOut->m_scale, pXforms[m_jointIndex].m_scale.m);
    } else {
        RECON_ASSERT_FAIL("valid", DEBUG_ANIM_CHANNELS_FILE, "BuildFrame", "", 0x108);
    }
}

// @func 0x009c67d0
Unk_DebugComChannelBuilder::Unk_DebugComChannelBuilder()
{
}

// Frame of the skeleton's centre of mass: translation only, identity rotation, unit scale.
// @func 0x009c67e0
void Unk_DebugComChannelBuilder::BuildFrame(const Unk_9f99e0_Entry* pAnim, float phase,
                                            Unk_DebugAnimChannelFrame* pOut)
{
    ScopedTempAllocator alloc("", 0, "");
    const Unk_AnimSkelInfo* pSkel = sub_09d13b0(pAnim->m_skelId);
    Unk_Mat44* pMats = new Unk_Mat44[((Unk_DebugSkelHierarchy*)pSkel->m_28)->m_numJoints];
    Unk_AnimJointXform* pXforms =
        new Unk_AnimJointXform[((Unk_DebugSkelHierarchy*)pSkel->m_28)->m_numJoints];

    Unk_Mat44 xform;
    xform.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    xform.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    xform.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    xform.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    bool valid = sub_09dd7e0(&xform, pSkel, pAnim, pMats, pXforms, NULL, NULL, false, phase);
    if (valid) {
        Unk_Vec4 com = sub_095d3d0(pAnim->m_skelId, pMats, NULL);
        StoreXyz(pOut->m_trans, com.m);
        _mm_storeu_ps(pOut->m_quat, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        pOut->m_scale[0] = 1.0f;
        pOut->m_scale[1] = 1.0f;
        pOut->m_scale[2] = 1.0f;
    } else {
        RECON_ASSERT_FAIL("valid", DEBUG_ANIM_CHANNELS_FILE, "BuildFrame", "", 0x12b);
    }
}

// Out-of-line Insert of the channel table (corelib hashtable.h template, unk/hashtable.h).
// @func 0x009c6960 sym=_ZN13Unk_HashTableI23Unk_DebugAnimChannelKeyP20Unk_DebugAnimChannelE6InsertES0_RKS2_i
template Unk_DebugAnimChannelTable::Iter
Unk_DebugAnimChannelTable::Insert(Unk_DebugAnimChannelKey key, Unk_DebugAnimChannel* const& value,
                                  int mode);
