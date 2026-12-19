// t1ps4/src/game/player/jumps/player-ladder-jumps-new.cpp
// TU 571, 0x5963e0..0x59bb15, 148 functions. Reconstruction by player2.
// Path from DoJumpAction and CanJump assert strings [V 0x596fed, 0x59b632].
// The first six factories produce 0x220-byte objects. Each has a primary
// dismount interface, a jump interface at +8 and a probe interface at +0x28.
// When a secondary entry is a this-adjusting thunk it is written out here
// to keep the separate address and the adjustment visible. The final two
// factories place the jump interface at the start of their objects.
#include "unk/player-ladder-jumps.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-script.h"
#include "unk/ndphys.h"
#include "unk/startup.h"

#define LADDER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-ladder-jumps-new.cpp"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

Unk_14c21e0 *g_15f78b8, *g_15f78c0, *g_15f78c8, *g_15f78d0, *g_15f78d8, *g_15f78e0;
Unk_PlayerJump *g_15f78e8, *g_15f78f0;

template<class T> static inline T& at(void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}

template<class T> static inline T slot(void* p, int offset)
{
    return (T)(*(const uintptr_t**)p)[offset / 8];
}

static inline Unk_14c21e0* fromJump(void* jump)
{
    return (Unk_14c21e0*)((uint8_t*)jump - 8);
}

static inline Unk_14c21e0* fromProbe(void* probe)
{
    return (Unk_14c21e0*)((uint8_t*)probe - 0x28);
}

static inline void setTables(Unk_14c21e0* self, const uintptr_t* vt, bool lateral)
{
    self->m_vt = vt + 2;
    self->m_jump = vt + (lateral ? 0x110 : 0xf8) / 8;
    self->m_iface = vt + (lateral ? 0x278 : 0x260) / 8;
}

static inline int32_t initJob(uint8_t* job)
{
    sub_0936f00((Unk_CastJob*)job);
    return 0;
}

inline Unk_14c21e0::Unk_14c21e0(const char* label, int32_t tag)
    : Unk_14c21e0Base(vt_14c21e0, 3, tag, label), m_probes{}, m_110(initJob(m_job))
{
    m_process.m_pRec = NULL;
    m_process.m_id = 0;
    m_210 = false;
}

static inline void releaseJob(Unk_14c21e0* self)
{
    setTables(self, vt_14c21e0, false);
    sub_0927c10((Unk_CastJob*)self->m_job);
}

// [I] AutoMountLadderAndClimbDown and AutoDismountLadderBottom layouts.
struct Unk_14c3250Base
{
    const uintptr_t* m_vt;
    int32_t m_kind, m_0c;
    const char* m_name;
    bool m_18;

    // The label and flag are stored before the kind and the table [V 0x59a475..0x59a493].
    Unk_14c3250Base(const uintptr_t* table, int32_t kind, int32_t mode, const char* label)
    {
        m_name = label;
        m_18 = true;
        m_kind = kind;
        m_0c = mode;
        m_vt = table + 2;
    }
};
struct Unk_14c3250 : Unk_14c3250Base
{
    Unk_FeatureEdgeRef m_edge;
    uint8_t pad_38[0x18];
    BoundFrame m_frame;
    BoundFrame m_target;
    uint32_t m_pack;
    bool m_114;

    Unk_14c3250() : Unk_14c3250Base(vt_14c3250, 0x17, 3, "AutoMountLadderAndClimbDown"), m_pack(-1)
    {
        struct { uint32_t m_value; } handle;   // Q14: one-member object, it sits in an 8-aligned slot
        sub_0898520(&handle, NULL);
        m_pack = handle.m_value;
        m_114 = false;
    }
};

struct Unk_14c33b8
{
    const uintptr_t* m_vt;
    int32_t m_kind, m_0c;
    const char* m_name;
    bool m_18;
    uint8_t pad_19[7];
    Locator m_hand;
    BoundFrame m_frame;

    Unk_14c33b8() : m_vt(vt_14c33b8 + 2), m_kind(0x17), m_0c(8),
        m_name("AutoDismountLadderBottom"), m_18(true) {}
};
static_assert(sizeof(Unk_14c3250) == 0x120, "auto mount");
static_assert(sizeof(Unk_14c33b8) == 0xa0, "auto dismount");

static inline Unk_AnimOverlays* overlays(NdGameObject* player)
{
    return at<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
}

// Owner flags word at +0x1400: bits 5 and 6 are the two jump requests cleared here.  Bitfield
// stores, so the owner pointer is read again for the second one, as in the original [V 0x59658f].
struct Unk_JumpOwnerFlags1400
{
    uint16_t m_bits0 : 5;
    uint16_t m_jump5 : 1;
    uint16_t m_jump6 : 1;
    uint16_t m_bits7 : 9;
};

static inline void clearJump(Unk_JumpController* ctrl)
{
    at<Unk_JumpOwnerFlags1400>(ctrl->m_pOwner, 0x1400).m_jump5 = 0;
    at<Unk_JumpOwnerFlags1400>(ctrl->m_pOwner, 0x1400).m_jump6 = 0;
}

static inline void prepareProbes(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos,
                                 void** ppEdges)
{
    self->m_pos = pos;
    self->m_rot = ctrl->m_pOwner->m_boundFrame.GetLocatorWs().m_rot;
    Process* p = sub_04af070(ctrl->m_pOwner);
    self->m_process.m_pRec = p ? p->m_pHandle : NULL;
    self->m_process.m_id = p ? p->field_8c : 0;
    uint32_t count = *(uint32_t*)*ppEdges;
    sub_058aa30(self->m_probes, &self->m_iface, count < 32 ? count : 32);
}

static inline void beginAction(Unk_14c21e0* self, Unk_JumpController* ctrl)
{
    typedef uint32_t (*GetId)(Unk_14c21e0*);
    bool alt = sub_049e590(ctrl->m_pOwner) && self->m_210;
    uint32_t id = slot<GetId>(self, alt ? 0xb0 : 0xa8)(self);
    void* action = at<void*>(ctrl->m_pOwner, 0x1190);
    if (slot<bool (*)(void*)>(action, 0xc8)(action))
        id = slot<GetId>(self, alt ? 0xb0 : 0xa0)(self);
    at<uint16_t>(ctrl->m_pOwner, 0x1400) |= 0x40;
    typedef void (*Begin)(Unk_14c21e0*, Unk_JumpController*, uint32_t);
    slot<Begin>(self, 0x88)(self, ctrl, id);
}

static inline bool testProbes(Unk_14c21e0* self, Unk_CastJob* job, int index)
{
    if (sub_0937810(job, index, 0))
        return false;
    bool flag = false;
    if (!sub_0561960(job, index + 1, &flag))
        return false;
    self->m_210 = flag;
    return true;
}

static inline void updatePhase(Unk_JumpController* ctrl, uint32_t id, float threshold)
{
    Unk_AnimStateLayer* layer = sub_09fad80(sub_07dcc00((NdGameObject*)ctrl->m_pOwner));
    if (sub_09cd890(layer) == id && sub_09fbd50(layer)->sub_09e2e50() >= threshold)
        slot<void (*)(Unk_JumpController*, int)>(ctrl, 0xb0)(ctrl, 1);
}

#include "unk/nav.h"
#include <float.h>
#include <math.h>

// [I] Candidate array passed to the edge filters. [V] stride 0x30.
struct LadderEdge
{
    Unk_FeatureEdgeRef edge;
    Unk_Vec4 point;
    LadderEdge() : edge(NULL, NULL) {}
};
static_assert(sizeof(LadderEdge) == 0x30, "edge stride");
struct LadderEdges
{
    int count;
    LadderEdge* entries;
};

static inline void copyEdge(Unk_FeatureEdgeRef* out, const Unk_FeatureEdgeRef& src)
{
    out->sub_06eba20(src.m_handle.ToBody(), src.m_pSrcEdge);
}

// Quaternion axes, including the fourth lanes retained by the unpack operations.
static inline __m128 axisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_setzero_ps() - (y*y + z*z);
    __m128 b = x*y + w*z;
    __m128 c = x*z - w*y;
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return (v + v) + _mm_set_ss(1.0f);
}

static inline __m128 axisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = x*y - w*z;
    __m128 b = _mm_setzero_ps() - (x*x + z*z);
    __m128 c = y*z + w*x;
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return (v + v) + _mm_setr_ps(0, 1, 0, 0);
}

static inline __m128 axisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = x*z + w*y;
    __m128 b = y*z - w*x;
    __m128 c = _mm_setzero_ps() - (x*x + y*y);
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return (v + v) + _mm_setr_ps(0, 0, 1, 0);
}

static inline void addProbe(Unk_CastJob* job, int* index, const Unk_Vec4& start,
                            const Unk_Vec4& end, float radius)
{
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x1000da;
    sub_0937240(job, *index, &start, &end);
    sub_09375a0(job, *index, &filter);
    sub_09372b0(job, *index, radius);
    ++*index;
}

static inline void addSideProbe(Unk_14c21e0* self, const Unk_Vec4& pos,
                                Unk_CastJob* job, int* index, float scale)
{
    __m128 side = axisX(self->m_rot.m);
    float sign = slot<float (*)(Unk_14c21e0*)>(self, 0xe8)(self);
    side = _mm_set1_ps(sign) * side;
    __m128 forward = axisZ(self->m_rot.m);
    __m128 center = _mm_blend_ps(self->m_pos.m, pos.m, 2) + _mm_setr_ps(0, 0.5f, 0, 0.5f);
    __m128 start = side * _mm_set1_ps(0.5f) + (center - forward * _mm_set1_ps(0.5f));
    addProbe(job, index, start, forward + start, scale * 0.1f);
}

static inline uint32_t queryPacks(const Unk_Vec4& pos, float radius, bool first,
                                  Unk_ActionPack** out)
{
    Unk_FindNavMeshParams probe;
    probe.m_pos = pos;
    probe.m_radius = 0.5f;
    probe.m_yThreshold = 1.0f;
    probe.m_bindSpawnerId = 0;
    probe.field_1c = 1;
    probe.m_pPoly = NULL;
    probe.m_pMesh = NULL;
    sub_089a6e0(g_1520860, &probe);
    if (!probe.m_pMesh || !probe.m_pPoly)
        return 0;
    Unk_ApSearchParams params;
    sub_08990b0(&params.m_hMesh, probe.m_pMesh);
    params.m_pos = pos;
    params.m_radius = radius;
    params.m_yThreshold = 2.0f;
    params.field_18 = 1000.0f;
    params.field_30 = params.field_34 = 0;
    params.field_38 = 0xffffffff;
    params.field_3c = 1;
    params.field_44 = 0xffbbbbbb;
    params.m_typeMask = 2;
    params.m_offsetY = 0;
    // [V 0x59afa6] only the low three bits are cleared in the second search.
    if (!first)
        params.field_40 &= 0xf8;
    params.field_28 = NavPolyHandle(probe.m_pPoly).m_id;
    if (first)
        params.field_40 = 1;
    return sub_0885ef0(out, 32, &params);
}

static inline Unk_Vec4 packPos(Unk_ActionPack* pack)
{
    return sub_0899d50((const Unk_0899d50_Rec*)pack);
}

static inline float dot(__m128 a, __m128 b)
{
    return _mm_cvtss_f32(UnkV_HSum3(a * b));
}

bool sub_0597950(Unk_14c21e0*, Unk_JumpController*, const Unk_Vec4&, Unk_Vec4*, void**, float);
bool sub_0597c40(Unk_14c21e0*, float);
TraversalActionPack* sub_0598240(Unk_14c21e0*, const Locator&, Unk_Vec4*, float, float);
bool sub_0598a70(Unk_14c21e0*, const Locator&, void*, LadderEdge*);

static inline bool canDismountSide(Unk_14c21e0* self, Unk_JumpController* ctrl,
                                    const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 position = pos, direction = *dir;
    if (!sub_0597950(self, ctrl, position, &direction, edges, stick))
        return false;
    LadderEdge edge;
    return sub_0598a70(self, self->m_frame.GetLocatorWs(), *edges, &edge);
}


#include "unk/msg.h"
#include "unk/gamelib-anim.h"
void* operator new[](size_t);

bool sub_0597d70(Unk_14c21e0*, LadderEdges*, Character*, const Unk_Vec4&, LadderEdge*, float);
void sub_0598550(void*, NdGameObject*);
bool sub_059a8e0(Unk_14c3250*, Unk_JumpController*, Unk_Vec4, Unk_Vec4, void**, float);
TraversalActionPack* sub_059ae80(const Unk_Vec4&, const Unk_Vec4&, bool, bool, float);

static inline bool searchEdges(Unk_14c21e0* self, Character* player, void* anim, uint32_t id,
                               const Locator& reference, const Unk_Vec4* direction,
                               Locator* target, LadderEdge* edge)
{
    Locator sampled;
    Locator loc = self->m_frame.GetLocatorWs();
    if (!sub_09dcbd0(anim, id, &loc, &sampled, false, 0.0f))
        return false;
    Unk_FeatureSphere sphere;
    sphere.field_10 = _mm_setzero_ps();
    sphere.m_sphere = _mm_blend_ps(sampled.m_pos.m, _mm_set1_ps(1.905255913734436f), 8);
    ScopedTempAllocator temp("", 0, "");
    struct {
        uint32_t count;
        uint32_t capacity;
        LadderEdge* entries;
    } candidates = { 0, 64, (LadderEdge*)operator new[](64 * sizeof(LadderEdge)) };
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    Unk_Vec4 limit(_mm_set1_ps(0.707f));
    sub_06e4890(&sphere, &candidates.count, at<void*>(player, 0x1e08), &up, &limit, 1.0f);
    bool found = direction
        ? sub_0597d70(self, (LadderEdges*)&candidates, player, *direction, edge, 0.5f)
        : sub_0598a70(self, reference, &candidates, edge);
    if (!found)
        return false;
    target->m_pos = edge->point;
    target->m_rot = reference.m_rot;
    return true;
}

static inline void* makeUpdate(uint32_t state, uint32_t second, const Locator& loc,
                                const BoundFrame& frame, float fade, float secondFade, float phase)
{
    auto* update = (uint8_t*)operator new(0x140);
    at<const uintptr_t*>(update, 0) = vt_14b5b38 + 2;
    sub_06fa7e0(update + 0x10, state, second, loc, frame, fade, fade, secondFade, 0, phase, 2, 1);
    return update;
}

static inline void startCommon(void* action, void* update, uint32_t state, float phase, bool finish)
{
    auto* move = (uint8_t*)operator new(0x10);
    at<const uintptr_t*>(move, 0) = vt_14b9008 + 2;
    move[8] = 0;
    void* condition = NULL;
    if (finish) {
        condition = operator new(0x20);
        sub_0497ae0(condition, state, phase);
    }
    at<uint32_t>(action, 0x18) = 0;
    at<int32_t>(action, 0x1c) = -1;
    at<uint32_t>(action, 0x20) = 0;
    at<void*>(action, 0x28) = NULL;
    at<void*>(action, 8) = action;
    at<void*>(action, 0x10) = action;
    at<const uintptr_t*>(action, 0) = vt_14b9260 + 2;
    at<void*>(action, 0x30) = move;
    at<void*>(action, 0x38) = condition;
    at<void*>(action, 0x40) = update;
    sub_049a280(action);
}

static inline void setFade(Unk_AnimStateLayer* layer, uint32_t id, const BoundFrame& frame,
                           float phase, float duration)
{
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = duration;
    params.m_c8 = 1;
    params.m_apRef = frame;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, id, &params);
}

static inline float yLane(__m128 v)
{
    return _mm_cvtss_f32(UnkV_Splat1(v));
}

static inline bool finitePosition(__m128 pos)
{
    __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 xyz = _mm_permute_ps(pos, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, mask), mask)) == 0;
}

static inline bool packBusy(TraversalActionPack* p)
{
    return p->vf_a8() || (p->m_pMutex && p->sub_08926c0() > 0);
}


// @func 0x005963e0
Unk_14c21e0* sub_05963e0()
{
    return g_15f78b8;
}

// @func 0x005963f0
Unk_14c21e0* sub_05963f0()
{
    return g_15f78c0;
}

// @func 0x00596400
Unk_14c21e0* sub_0596400()
{
    return g_15f78c8;
}

// @func 0x00596410
Unk_14c21e0* sub_0596410()
{
    return g_15f78d0;
}

// @func 0x00596420
Unk_14c21e0* sub_0596420()
{
    return g_15f78d8;
}

// @func 0x00596430
Unk_14c21e0* sub_0596430()
{
    return g_15f78e0;
}

// @func 0x00596440
Unk_PlayerJump* sub_0596440()
{
    auto* self = new Unk_14c21e0("T1LadderDismount35", 1);
    setTables(self, vt_14c1f50, false);
    g_15f78b8 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x00596570
void* sub_0596570(Unk_14c21e0* self)
{
    return self->m_probes;
}

// @func 0x00596580
void sub_0596580(Unk_14c21e0* self, Unk_JumpController* ctrl)
{
    clearJump(ctrl);
}

// @func 0x005965a0
bool sub_05965a0(void* self)
{
    return true;
}

// @func 0x005965b0
bool sub_05965b0(void* self)
{
    return false;
}

// @func 0x005965c0
float sub_05965c0(void* self)
{
    return 0.0f;
}

// @func 0x005965d0
float sub_05965d0(void* self)
{
    return 1.0f;
}

// @func 0x005965e0
float sub_05965e0(void* self)
{
    return 0.2f;
}

// @func 0x005965f0
void sub_05965f0(Unk_14c21e0* self, const LadderEdge* edge, const Unk_Vec4& pos,
                 Unk_CastJob* job, int* index, float scale)
{
    Unk_Vec4 start = _mm_setr_ps(0, scale * 0.75f, 0, scale * 0.75f) + self->m_pos.m;
    __m128 up = axisY(self->m_rot.m);
    __m128 factor = _mm_set1_ps(scale);
    __m128 p = edge->point.m - factor * (axisZ(self->m_rot.m) * _mm_set1_ps(0.4f));
    p = factor * (up * _mm_set1_ps(-0.1f)) + p;
    float height = slot<float (*)(Unk_14c21e0*)>(self, 0x20)(self);
    Unk_Vec4 end = (_mm_set1_ps(height) * up) * factor + p;
    addProbe(job, index, start, end, scale * 0.1f);

    Process* ignore = Unk_ProcessFromHandle(self->m_process.m_pRec, self->m_process.m_id);
    if (ignore && ignore->field_30 != 0x310f465e)
        ignore = NULL;
    Unk_Vec4 point = pos;
    Unk_Vec4 normal = edge->edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
    sub_05614f0(job, index, &point, &normal, ignore, scale * 0.5f, 0.6f, 1.2f);
}

// @func 0x005968f0
int sub_05968f0(void* self)
{
    return 4;
}

// @func 0x00596900
bool sub_0596900(Unk_14c21e0* self, Unk_CastJob* job, int index)
{
    return testProbes(self, job, index);
}

// @func 0x00596970
bool sub_0596970(void* self)
{
    return false;
}

// @func 0x00596980
void sub_0596980(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4*, void** ppEdges, float)
{
    prepareProbes(self, ctrl, pos, ppEdges);
}

// @func 0x00596a20
void sub_0596a20(Unk_14c21e0* self, float angle)
{
    sub_058aaf0(self->m_probes, &self->m_iface, angle);
}

// @func 0x00596a30
void sub_0596a30(Unk_14c21e0* self, Unk_JumpController* ctrl)
{
    at<uint16_t>(ctrl->m_pOwner, 0x1400) &= ~0x40;
}

// @func 0x00596a40
void sub_0596a40(Unk_14c21e0* self, Unk_JumpController* ctrl)
{
    beginAction(self, ctrl);
}

// @func 0x00596b00
void* sub_0596b00(Unk_14c21e0* self, Character* player, const void* pack)
{
    if (sub_049e590(player) && self->m_210)
        return sub_04b1890(0x8b999d62, false, true);
    return sub_04b17a0(pack, false, true);
}

// @func 0x00596b50
bool sub_0596b50(Unk_14c21e0* self, Character* player, uint32_t key, const Locator& reference,
                 Unk_Vec4* direction, Locator* target, LadderEdge* edge)
{
    void* anim = sub_07dcc00((NdGameObject*)player);
    auto* source = (const Unk_AnimTreeKeySource*)sub_09fa7c0(anim);
    auto* record = sub_09b4c20(source, key);
    if (!record || at<void*>((void*)record, 0x60))
        return false;
    uint32_t id = at<uint32_t>((void*)record, 0x20);
    return id && searchEdges(self, player, anim, id, reference, direction, target, edge);
}

// @func 0x00596d40
void DoJumpAction(Unk_14c21e0* self, Unk_JumpController* ctrl, uint32_t state)
{
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(0);
    auto* joypad = &at<Unk_PlayerJoypad>(ctrl->m_pOwner, 0x1cb0);
    Unk_Vec4 dir = sub_07be3d0(joypad, 0);
    dir.m = UnkV_NormalizeOr(dir.m, UnkV_Dot3(dir.m, dir.m), _mm_setr_ps(0, 0, 1, 0));
    Character* player = ctrl->m_pOwner;
    Locator target(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    LadderEdge edge;
    typedef bool (*Find)(Unk_14c21e0*, Character*, uint32_t, const Locator&, Unk_Vec4*, Locator*, LadderEdge*);
    auto find = slot<Find>(self, 0x80);
    bool found = find(self, player, state, self->m_frame.GetLocatorWs(), &dir, &target, &edge);
    if (found) {
        copyEdge(&self->m_1d0, edge.edge);
        self->m_1f0 = edge.point;
    }
    Locator loc = self->m_frame.GetLocatorWs();
    typedef float (*Limit)(Unk_14c21e0*);
    float radius = slot<Limit>(self, 0x28)(self);
    float height = slot<Limit>(self, 0x30)(self);
    auto* pack = sub_0598240(self, loc, &dir, radius, height);
    typedef void* (*Lookup)(Unk_14c21e0*, Character*, const void*);
    void* info = slot<Lookup>(self, 0x78)(self, player, pack);
    float fadeTime = 0.2f;
    float doubleFadeTime = 0.2f;
    float secondStartPhase = 0.24f;
    if (info) {
        fadeTime = at<float>(info, 8);
        doubleFadeTime = at<float>(info, 0xc);
        secondStartPhase = at<float>(info, 0x10);
        overlays(player)->sub_09ee180(at<uint32_t>(info, 0x14), false);
        sub_09f9960(sub_07dcc00((NdGameObject*)player), 0xa6009018);
        sub_09f9960(sub_07dcc00((NdGameObject*)player), 0x77acd6);
        RECON_ASSERT(fadeTime >= 0.0f, "fadeTime >= 0.f", LADDER_FILE, "DoJumpAction", 0x1ee);
        RECON_ASSERT(doubleFadeTime >= 0.0f, "doubleFadeTime >= 0.f", LADDER_FILE, "DoJumpAction", 0x1ef);
        RECON_ASSERT(secondStartPhase >= 0.0f, "secondStartPhase >= 0.f", LADDER_FILE, "DoJumpAction", 0x1f0);
    }
    uint32_t second = found ? slot<uint32_t (*)(Unk_14c21e0*)>(self, 0x98)(self) : 0;
    auto* action = (uint8_t*)operator new(0xd0);
    void* update = found ? makeUpdate(state, second, target, self->m_frame,
                                      fadeTime, doubleFadeTime, secondStartPhase) : NULL;
    startCommon(action, update, state, found ? 0.95f : 0.5f, true);
    at<const uintptr_t*>(action, 0) = vt_14c2470 + 2;
    at<uint32_t>(action, 0x48) = state;
    new (action + 0x50) BoundFrame(self->m_frame);
    sub_04f9e10((Unk_PlayerAnimRequest*)(action + 0xb0));
    at<uint32_t>(action, 0xc0) = second;
    action[0xc4] = found;
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);

    self->m_frame.sub_0a7c0a0(self->m_edge.sub_06ec2c0());
    ctrl->CreateAction(0);
    auto* next = (uint8_t*)operator new(0xc0);
    startCommon(next, NULL, 0, 0.0f, false);
    at<const uintptr_t*>(next, 0) = vt_14c24e0 + 2;
    new (next + 0x50) BoundFrame(self->m_frame);
    sub_04f9e10((Unk_PlayerAnimRequest*)(next + 0xb0));
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)next);
}

// The image holds this body three times, here and at 0x599140 and 0x5994e0 [V].
// @func 0x00597420
bool sub_0597420(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 position = pos, direction = *dir;
    if (!sub_0597950(self, ctrl, position, &direction, edges, stick))
        return false;
    LadderEdge edge;
    if (!sub_049e590(ctrl->m_pOwner) && sub_0598a70(self, self->m_frame.GetLocatorWs(), *edges, &edge))
        return false;
    Locator loc = self->m_frame.GetLocatorWs();
    typedef float (*Limit)(Unk_14c21e0*);
    float radius = slot<Limit>(self, 0x28)(self);
    float height = slot<Limit>(self, 0x30)(self);
    auto* pack = sub_0598240(self, loc, dir, radius, height);
    if (pack) {
        void* info = sub_04b17a0(pack, false, true);
        if (info)
            return at<uint8_t>(info, 6) == 0;
    }
    return true;
}

// @func 0x00597550
uint32_t sub_0597550(void* self)
{
    return 0x233d40b6;
}

// @func 0x00597560
uint32_t sub_0597560(void* self)
{
    return 0xb1fc2522;
}

// @func 0x00597570
uint32_t sub_0597570(void* self)
{
    return 0xb1fc2522;
}

// @func 0x00597580
uint32_t sub_0597580(void* self)
{
    return 0xe67841bb;
}

// @func 0x00597590
float sub_0597590(void* self)
{
    return 0.0f;
}

// @func 0x005975a0
float sub_05975a0(void* self)
{
    return 0.25f;
}

// @func 0x005975b0
void sub_05975b0(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x005975f0
void sub_05975f0(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00597640
void sub_0597640(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x00597680
void sub_0597680(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x005976d0
void sub_05976d0(void* jump, Unk_JumpController* ctrl)
{
    at<uint16_t>(ctrl->m_pOwner, 0x1400) &= ~0x40;
}

// @func 0x005976e0
void sub_05976e0(void* jump, Unk_JumpController* ctrl)
{
    clearJump(ctrl);
}

// @func 0x00597700
bool sub_0597700(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_0597420(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x00597710
void sub_0597710(void* jump, Unk_JumpController* ctrl)
{
    beginAction(fromJump(jump), ctrl);
}

// @func 0x005977d0
bool sub_05977d0(void* self)
{
    return true;
}

// @func 0x005977e0
bool sub_05977e0(void* self)
{
    return false;
}

// @func 0x005977f0
bool sub_05977f0(void* self)
{
    return false;
}

// @func 0x00597800
float sub_0597800(void* self)
{
    return 0.25f;
}

// @func 0x00597810
void sub_0597810(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4*, void** ppEdges, float)
{
    prepareProbes(fromJump(jump), ctrl, pos, ppEdges);
}

// @func 0x005978b0
void sub_05978b0(void* jump, float angle)
{
    auto* self = fromJump(jump);
    sub_058aaf0(self->m_probes, &self->m_iface, angle);
}

// @func 0x005978c0
void sub_05978c0(void* iface, const LadderEdge* edge, const Unk_Vec4& pos, Unk_CastJob* job,
                 int* index, float scale)
{
    sub_05965f0(fromProbe(iface), edge, pos, job, index, scale);
}

// @func 0x005978d0
bool sub_05978d0(void* probe, Unk_CastJob* job, int index)
{
    return testProbes(fromProbe(probe), job, index);
}

// @func 0x00597940
int sub_0597940(void* self)
{
    return 4;
}

// @func 0x00597950
bool sub_0597950(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos,
                 Unk_Vec4* dir, void**, float stick)
{
    if (stick == 0.0f)
        return false;
    ctrl->m_pOwner->vf_1a0();
    self->m_pos = pos;
    // INFERRED: a rotation helper; its inlined locator has a frame slot the later locals reuse.
    auto rotationWs = [](BoundFrame& bf) { return bf.GetLocatorWs().m_rot; };
    self->m_rot = rotationWs(ctrl->m_pOwner->m_boundFrame);
    if (!sub_0597c40(self, ctrl->m_pOwner->vf_1a0()))
        return false;

    // Q14: swapped-pair add order of the dot product.
    if (_mm_cvtss_f32(UnkV_HSum3P(axisY(self->m_edge.sub_06ec2c0().m) * dir->m)) < 0.0f)
        return false;
    if (!at<uint8_t>(g_156a488, 0x352d) && !(self->m_edge.GetFlags() & 2))
        return false;
    if (g_15f5110[0x1e0]) {
        // Three locators whose uses are not in this build.  The first two are temporaries with
        // their own frame slots (read through a member); the third is a discarded result and
        // reuses the slot of the rotation helper's locator [V 0x597994, 0x597ac1..0x597adc].
        // INFERRED: which member the first two were read through.
        (void)self->m_frame.GetLocatorWs().m_pos;
        (void)self->m_frame.GetLocatorWs().m_pos;
        self->m_frame.GetLocatorWs();
    }
    return true;
}

// @func 0x00597b00
uint32_t sub_0597b00(void* self)
{
    return 0x233d40b6;
}

// @func 0x00597b10
void sub_0597b10(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x00597b50
void sub_0597b50(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00597ba0
void sub_0597ba0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x00597be0
void sub_0597be0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00597c30
bool sub_0597c30(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_0597950(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x00597c40
bool sub_0597c40(Unk_14c21e0* self, float angle)
{
    Unk_JumpProbeEntry best;
    if (!sub_058b910(self->m_probes, &self->m_iface, &best, NULL, NULL, angle))
        return false;
    copyEdge(&self->m_edge, best.m_edge);
    self->m_1c0 = best.m_20;
    self->m_frame.sub_0a7c000(self->m_1c0);
    self->m_frame.sub_0a7c0a0(best.m_edge.sub_06ec2c0());
    self->m_frame.SetLocatorWs(sub_0495670(self->m_frame.GetLocatorWs(), &self->m_edge));
    return true;
}

// @func 0x00597d70
bool sub_0597d70(Unk_14c21e0*, LadderEdges* edges, Character* player, const Unk_Vec4& dir,
                 LadderEdge* out, float best)
{
    Unk_AttachIndex a(0xff);
    sub_0a053b0(sub_07e3df0(player), &a, 0xa5c6681c);
    float first = yLane(GetLocator(sub_07e3df0(player), a).m_pos.m);
    Unk_AttachIndex b(0xff);
    sub_0a053b0(sub_07e3df0(player), &b, 0xd5132d8f);
    float second = yLane(GetLocator(sub_07e3df0(player), b).m_pos.m);
    float y = second < first ? first : second;
    __m128 pos = player->m_boundFrame.GetLocatorWs().m_pos.m;
    pos = _mm_blend_ps(pos, _mm_setr_ps(0, y, 0, 0), 0xa);
    void* state = at<void*>(player, 0x1138);
    bool swimming = slot<bool (*)(void*)>(state, 0x128)(state);
    Unk_Vec4 water(_mm_setzero_ps());
    if (swimming) {
        state = at<void*>(player, 0x1138);
        water = slot<Unk_Vec4 (*)(void*)>(state, 0x138)(state);
    }
    if (!(dot(pos, pos) > 0.001f))
        return false;
    int count = edges->count;
    int found = -1;
    for (int i = 0; i < count; ++i) {
        auto* edge = &edges->entries[i].edge;
        if (!sub_044c7a0(edge))
            continue;
        __m128 wall = edge->GetWallNormal(_mm_setr_ps(0, 1, 0, 0)).m;
        if (dot(_mm_setzero_ps() - dir.m, wall) < 0.707f)
            continue;
        __m128 point = edge->sub_06eb560().m;
        if (yLane(point) < y - 0.05f)
            continue;
        if (swimming) {
            float dy = yLane(point) - yLane(water.m);
            if (dy < 0.0f && dy > -1.5f)
                continue;
        }
        __m128 delta = point - pos;
        float d = dot(delta, delta);
        if (d < best) {
            found = i;
            best = d;
        }
    }
    if (found < 0 || found >= count)
        return false;
    auto& edge = edges->entries[found];
    copyEdge(&out->edge, edge.edge);
    out->point = edge.point;
    return true;
}

// @func 0x00598240
TraversalActionPack* sub_0598240(Unk_14c21e0*, const Locator& loc, Unk_Vec4*, float radius, float height)
{
    Unk_Vec4 pos = loc.m_pos;
    Unk_ActionPack* packs[32];
    uint32_t count = queryPacks(pos, 1.0f, true, packs);
    float best = FLT_MAX;
    TraversalActionPack* result = NULL;
    for (uint32_t i = 0; i < count; ++i) {
        auto* p = (TraversalActionPack*)packs[i];
        if (!p || p->m_type != 0xac710201 || !p->m_bit7)
            continue;
        __m128 point = packPos(p).m;
        __m128 delta = point - pos.m;
        if (_mm_cvtss_f32(UnkV_Abs(UnkV_Splat1(delta))) > height)
            continue;
        __m128 sq = delta * delta;
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq) + UnkV_Splat2(sq))) > radius)
            continue;
        __m128 diff = pos.m - point;
        float d = dot(diff, diff);
        if (d < best) {
            best = d;
            result = p;
        }
    }
    return result;
}

// @func 0x005984d0
void sub_05984d0(void* self)
{
    // Empty non-deleting destructor.
}

// @func 0x005984e0
void sub_05984e0(void* self)
{
    sub_0c81050(self);
}

// @func 0x005984f0
void sub_05984f0(void* action, NdGameObject* player)
{
    sub_0598550(action, player);
    sub_049a220(action, player);
}

// @func 0x00598520
void sub_0598520(void* action, NdGameObject* player)
{
    sub_049a3e0(action, player);
    sub_04f9f10(&at<Unk_PlayerAnimRequest>(action, 0xb0), player, NULL);
}

// @func 0x00598550
void sub_0598550(void* action, NdGameObject* player)
{
    if (!at<bool>(action, 0xc4)) {
        auto& frame = at<BoundFrame>(action, 0x50);
        __m128 side = axisX(frame.GetLocatorWs().m_rot.m);
        __m128 playerPos = player->m_boundFrame.GetLocatorWs().m_pos.m;
        __m128 delta = playerPos - frame.GetLocatorWs().m_pos.m;
        __m128 offset = UnkV_Dot3(delta, side);
        BoundFrame target(frame);
        target.sub_0a7c000(offset * side + frame.GetLocatorWs().m_pos.m);
        auto* layer = sub_09fad80(sub_07dcc00(player));
        setFade(layer, at<uint32_t>(action, 0x48), target, 0.0f, 0.2f);
    }
    sub_04f9e90(&at<Unk_PlayerAnimRequest>(action, 0xb0), player, NULL);
}

// @func 0x005987d0
void sub_05987d0(void* self)
{
    // Empty non-deleting destructor.
}

// @func 0x005987e0
void sub_05987e0(void* self)
{
    sub_0c81050(self);
}

// @func 0x005987f0
void sub_05987f0(void* action, NdGameObject* player)
{
    sub_049a220(action, player);
    auto* layer = sub_09fad80(sub_07dcc00(player));
    uint32_t id = at<uint32_t>(sub_09fbd50(layer), 0x108);
    auto* entry = sub_09f99e0(sub_07dcc00(player), id);
    float duration = sub_09dc500(entry);
    duration /= at<float>(sub_09fa7a0(sub_07dcc00(player)), 0x84);
    float remain = (1.0f - sub_09fbd50(layer)->sub_09e2e50()) * duration;
    float fade = _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(remain), _mm_setzero_ps()), _mm_set_ss(1.0f)));
    BoundFrame target(at<BoundFrame>(action, 0x50));
    __m128 phase = _mm_set1_ps(sub_09fbd50(layer)->sub_09e2e50());
    phase = _mm_max_ps(_mm_min_ps(phase, _mm_set1_ps(0.95f)), _mm_setzero_ps());
    setFade(layer, sub_09cd890(layer), target, _mm_cvtss_f32(phase), fade);
    sub_04f9e90(&at<Unk_PlayerAnimRequest>(action, 0xb0), player, NULL);
}

// @func 0x00598a00
void sub_0598a00(void* action, NdGameObject* player)
{
    sub_049a390(action, player);
    auto* target = overlays(player);
    target->sub_09ee180(sub_04b0050("ladder-entry-exit-default"), false);
}

// @func 0x00598a40
void sub_0598a40(void* action, NdGameObject* player)
{
    sub_049a3e0(action, player);
    sub_04f9f10(&at<Unk_PlayerAnimRequest>(action, 0xb0), player, NULL);
}

// @func 0x00598a70
bool sub_0598a70(Unk_14c21e0*, const Locator& loc, void* src, LadderEdge* out)
{
    auto* edges = (LadderEdges*)src;
    int count = edges->count;
    if (count <= 0)
        return false;
    __m128 forward = axisZ(loc.m_rot.m);
    // The height stays a splatted vector across the loop [V 0x598b14: 16-byte spill].
    __m128 y = UnkV_Splat1(loc.m_pos.m);
    float high = -1000000.0f;
    int found = -1;
    for (int i = 0; i < count; ++i) {
        const auto* edge = &edges->entries[i].edge;
        if (!sub_044c7a0(edge))
            continue;
        Unk_Vec4 wall = edge->GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
        // Q14: swapped-pair add order of the dot product.
        if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3P(forward, wall.m), _mm_set1_ps(0.707f))))
            continue;
        float h = _mm_cvtss_f32(UnkV_Splat1(edge->sub_06eb560().m));
        if (_mm_cvtss_f32(y) > h)
            continue;
        if (h > high) {
            found = i;
            high = h;
        }
    }
    if (found < 0)
        return false;
    const auto& edge = edges->entries[(uint32_t)found];   // zero-extended index [V 0x598bfa]
    copyEdge(&out->edge, edge.edge);
    out->point = edge.point;
    // Q14: both compares are evaluated (no branch) [V 0x598c52..0x598c5c].
    return (high > _mm_cvtss_f32(y) + 0.25f) & (_mm_cvtss_f32(y) + 1.5f > high);
}

// @func 0x00598c80
Unk_PlayerJump* sub_0598c80()
{
    auto* self = new Unk_14c21e0("T1LadderDismount35FromSwim", 10);
    setTables(self, vt_14c2550, false);
    g_15f78c0 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x00598db0
bool sub_0598db0(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos,
                 Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 position = pos, direction = *dir;
    if (!sub_0597950(self, ctrl, position, &direction, edges, stick))
        return false;
    Character* player = ctrl->m_pOwner;
    void* state = at<void*>(player, 0x1138);
    if (!slot<bool (*)(void*)>(state, 0x128)(state))
        return false;
    uint32_t id = slot<uint32_t (*)(Unk_14c21e0*)>(self, 0xa8)(self);
    Locator target(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    LadderEdge edge;
    typedef bool (*Find)(Unk_14c21e0*, Character*, uint32_t, const Locator&, Unk_Vec4*, Locator*, LadderEdge*);
    auto find = slot<Find>(self, 0x80);
    return find(self, player, id, self->m_frame.GetLocatorWs(), dir, &target, &edge);
}

// @func 0x00598ed0
uint32_t sub_0598ed0(void* self)
{
    return 0x233d40b6;
}

// @func 0x00598ee0
void sub_0598ee0(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x00598f20
void sub_0598f20(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00598f70
void sub_0598f70(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x00598fb0
void sub_0598fb0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00599000
bool sub_0599000(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_0598db0(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x00599010
Unk_PlayerJump* sub_0599010()
{
    auto* self = new Unk_14c21e0("T1LadderDismountFromFirstEdge", 1);
    setTables(self, vt_14c27e0, false);
    g_15f78c8 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x00599140
bool sub_0599140(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 position = pos, direction = *dir;
    if (!sub_0597950(self, ctrl, position, &direction, edges, stick))
        return false;
    LadderEdge edge;
    if (!sub_049e590(ctrl->m_pOwner) && sub_0598a70(self, self->m_frame.GetLocatorWs(), *edges, &edge))
        return false;
    Locator loc = self->m_frame.GetLocatorWs();
    typedef float (*Limit)(Unk_14c21e0*);
    float radius = slot<Limit>(self, 0x28)(self);
    float height = slot<Limit>(self, 0x30)(self);
    auto* pack = sub_0598240(self, loc, dir, radius, height);
    if (pack) {
        void* info = sub_04b17a0(pack, false, true);
        if (info)
            return at<uint8_t>(info, 6) == 0;
    }
    return true;
}

// @func 0x00599270
uint32_t sub_0599270(void* self)
{
    return 0x2df644b3;
}

// @func 0x00599280
void sub_0599280(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x005992c0
void sub_05992c0(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00599310
void sub_0599310(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x00599350
void sub_0599350(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x005993a0
bool sub_05993a0(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_0599140(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x005993b0
Unk_PlayerJump* sub_05993b0()
{
    auto* self = new Unk_14c21e0("T1LadderDismountFromSecondEdge", 1);
    setTables(self, vt_14c2a70, false);
    g_15f78d0 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x005994e0
bool sub_05994e0(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 position = pos, direction = *dir;
    if (!sub_0597950(self, ctrl, position, &direction, edges, stick))
        return false;
    LadderEdge edge;
    if (!sub_049e590(ctrl->m_pOwner) && sub_0598a70(self, self->m_frame.GetLocatorWs(), *edges, &edge))
        return false;
    Locator loc = self->m_frame.GetLocatorWs();
    typedef float (*Limit)(Unk_14c21e0*);
    float radius = slot<Limit>(self, 0x28)(self);
    float height = slot<Limit>(self, 0x30)(self);
    auto* pack = sub_0598240(self, loc, dir, radius, height);
    if (pack) {
        void* info = sub_04b17a0(pack, false, true);
        if (info)
            return at<uint8_t>(info, 6) == 0;
    }
    return true;
}

// @func 0x00599610
uint32_t sub_0599610(void* self)
{
    return 0x2df644b3;
}

// @func 0x00599620
void sub_0599620(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x00599660
void sub_0599660(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x005996b0
void sub_05996b0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x005996f0
void sub_05996f0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00599740
bool sub_0599740(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_05994e0(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x00599750
Unk_PlayerJump* sub_0599750()
{
    auto* self = new Unk_14c21e0("T1LadderDismountToLeft", 1);
    setTables(self, vt_14c2d00, true);
    g_15f78d8 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x00599880
void sub_0599880(Unk_14c21e0* self, const LadderEdge* edge, const Unk_Vec4& pos, Unk_CastJob* job,
                 int* index, float scale)
{
    addSideProbe(self, pos, job, index, scale);
    sub_05965f0(self, edge, pos, job, index, scale);
}

// @func 0x00599a70
int sub_0599a70(void* self)
{
    return 5;
}

// @func 0x00599a80
bool sub_0599a80(Unk_14c21e0* self, Unk_CastJob* job, int index)
{
    if (sub_0937810(job, index, 0)) {
        if (g_15f5110[0x1e0]) {
            sub_0937710(job, index);
            // Both results are kept in locals and never read (their slots stay distinct).
            const Unk_ProbeHitObject hit = sub_0937b40(job, index, 0);
            const Unk_Vec4 point = sub_0937a60(job, index, 0);
            (void)hit;
            (void)point;
        }
        return false;
    }
    return testProbes(self, job, index + 1);
}

// @func 0x00599b40
void* sub_0599b40(Unk_14c21e0* self, Character*, const void*)
{
    return sub_04b1890(slot<uint32_t (*)(Unk_14c21e0*)>(self, 0xd8)(self), false, true);
}

// @func 0x00599b60
bool sub_0599b60(Unk_14c21e0* self, Character* player, uint32_t, const Locator& reference,
                 Unk_Vec4*, Locator* target, LadderEdge* edge)
{
    void* anim = sub_07dcc00((NdGameObject*)player);
    uint32_t id = slot<uint32_t (*)(Unk_14c21e0*)>(self, 0xe0)(self);
    return id && searchEdges(self, player, anim, id, reference, NULL, target, edge);
}

// @func 0x00599d20
bool sub_0599d20(Unk_14c21e0* self, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return canDismountSide(self, ctrl, pos, dir, edges, stick);
}

// @func 0x00599db0
uint32_t sub_0599db0(void* self)
{
    return 0x233d40b6;
}

// @func 0x00599dc0
void sub_0599dc0(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x00599e00
void sub_0599e00(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00599e50
uint32_t sub_0599e50(void* self)
{
    return 0xb3e2fdb4;
}

// @func 0x00599e60
uint32_t sub_0599e60(void* self)
{
    return 0x95cd415e;
}

// @func 0x00599e70
float sub_0599e70(void* self)
{
    return 1.0f;
}

// @func 0x00599e80
void sub_0599e80(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x00599ec0
void sub_0599ec0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x00599f10
bool sub_0599f10(void* jump, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return canDismountSide(fromJump(jump), ctrl, pos, dir, edges, stick);
}

// @func 0x00599fb0
void sub_0599fb0(void* iface, const LadderEdge* edge, const Unk_Vec4& pos, Unk_CastJob* job,
                 int* index, float scale)
{
    sub_0599880(fromProbe(iface), edge, pos, job, index, scale);
}

// @func 0x0059a1b0
bool sub_059a1b0(void* iface, Unk_CastJob* job, int index)
{
    return sub_0599a80(fromProbe(iface), job, index);
}

// @func 0x0059a1c0
int sub_059a1c0(void* self)
{
    return 5;
}

// @func 0x0059a1d0
Unk_PlayerJump* sub_059a1d0()
{
    auto* self = new Unk_14c21e0("T1LadderDismountToRight", 1);
    setTables(self, vt_14c2fa8, true);
    g_15f78e0 = self;
    return (Unk_PlayerJump*)&self->m_jump;
}

// @func 0x0059a300
void sub_059a300(Unk_14c21e0* self)
{
    releaseJob(self);
}

// @func 0x0059a340
void sub_059a340(Unk_14c21e0* self)
{
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x0059a390
uint32_t sub_059a390(void* self)
{
    return 0x8a1fb06f;
}

// @func 0x0059a3a0
uint32_t sub_059a3a0(void* self)
{
    return 0x4f09eac1;
}

// @func 0x0059a3b0
float sub_059a3b0(void* self)
{
    return -1.0f;
}

// @func 0x0059a3c0
void sub_059a3c0(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
}

// @func 0x0059a400
void sub_059a400(void* jump)
{
    auto* self = fromJump(jump);
    releaseJob(self);
    sub_0c81050(self);
}

// @func 0x0059a450
Unk_PlayerJump* sub_059a450()
{
    g_15f78e8 = (Unk_PlayerJump*)new Unk_14c3250;
    return g_15f78e8;
}

// @func 0x0059a500
void sub_059a500(void* self)
{
    // Empty non-deleting destructor.
}

// @func 0x0059a510
void sub_059a510(void* self)
{
    sub_0c81050(self);
}

// @func 0x0059a520
void sub_059a520(void* jump, Unk_JumpController* ctrl)
{
    updatePhase(ctrl, 0xe4268fbc, 0.3f);
}

// @func 0x0059a590
void sub_059a590(void* jump, Unk_JumpController* ctrl)
{
    at<uint16_t>(ctrl->m_pOwner, 0x1400) &= ~0x20;
}

// @func 0x0059a5a0
bool sub_059a5a0(Unk_14c3250* self, Unk_JumpController* ctrl, const Unk_Vec4&, Unk_Vec4*, void**, float)
{
    return sub_0a7f180(ctrl->m_pOwner, 0xf60bc7de) && self->m_114;
}

// @func 0x0059a5e0
void sub_059a5e0(Unk_14c3250* self, Unk_JumpController* ctrl)
{
    auto* player = ctrl->m_pOwner;
    auto* target = overlays(player);
    target->sub_09ee180(sub_04b0050("ledge-ladder"), false);
    at<uint8_t>(player, 0x1400) |= 0x20;
    void* pack = sub_0898540(&self->m_pack);
    if (pack) {
        void* info = sub_04b17a0(pack, true, false);
        if (info)
            overlays(player)->sub_09ee180(at<uint32_t>(info, 0x14), false);
    }
    ctrl->CreateAction(0);
    void* action = operator new(0x48);
    void* update = operator new(0xa0);
    sub_0497bf0(update, 0xe4268fbc, &self->m_target, 0.6f, 0.6f, 0.0f, false, false);
    startCommon(action, update, 0, 0.0f, false);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
    void* p = at<void*>(ctrl->m_pOwner, 0x1088);
    slot<void (*)(void*, int, bool)>(p, 0x68)(p, -1, true);
}

// @func 0x0059a760
int sub_059a760(void* self)
{
    return 3;
}

// @func 0x0059a770
void sub_059a770(Unk_14c3250* self, Unk_FeatureEdgeRef& edge, Locator& edgeLocator)
{
    copyEdge(&edge, self->m_edge);
    edgeLocator = self->m_frame.GetLocatorWs();
    Locator adjusted = sub_0495670(edgeLocator, &edge);
    __m128 d = edgeLocator.m_pos.m - adjusted.m_pos.m;
    // Q14: swapped-pair add order of the dot product.
    RECON_ASSERT(UnkV_AllTrue(_mm_cmplt_ps(UnkV_SafeSqrt(UnkV_Dot3P(d, d)), _mm_set1_ps(0.01f))),
                 "Dist(adjustedLoc.GetTranslation(), edgeLocator.GetTranslation()) < Scalar(0.01f)",
                 LADDER_FILE, "GetEdgeData", 0x578);
}

// @func 0x0059a8a0
void sub_059a8a0(Unk_14c3250* self, Unk_JumpController* ctrl, const Unk_Vec4& pos,
                 Unk_Vec4* dir, void** edges, float stick)
{
    self->m_114 = sub_059a8e0(self, ctrl, pos, *dir, edges, stick);
}

// @func 0x0059a8e0
bool sub_059a8e0(Unk_14c3250* self, Unk_JumpController*, Unk_Vec4 pos,
                 Unk_Vec4 dir, void** ppEdges, float stick)
{
    if (g_1524a70.field_10[0x32] || stick <= 0.0f || dot(dir.m, dir.m) < 0.01f)
        return false;
    auto* edges = (LadderEdges*)*ppEdges;
    uint32_t i = 0;
    for (; i < (uint32_t)edges->count; ++i)
        if (sub_044c7a0(&edges->entries[i].edge))
            break;
    if (i == (uint32_t)edges->count)
        return false;

    __m128 unit = UnkV_NormalizeOr(dir.m, UnkV_Dot3(dir.m, dir.m), _mm_setzero_ps());
    auto* pack = sub_059ae80(pos, unit, false, true, at<float>(g_15f5110, 0x2a4));
    if (!pack || packBusy(pack))
        return false;
    if (pack->field_190 == 0x5338a43c) {
        __m128 delta = pack->m_destOffset.m - pack->field_160.m;
        __m128 rotated = UnkQ_Rotate(pack->m_frame.GetLocatorWs().m_rot.m, delta);
        if (fabsf(yLane(rotated)) < 3.0f)
            return false;
    }
    Unk_Vec4 center = packPos(pack);
    __m128 forward = axisZ(pack->m_frame.GetLocatorWs().m_rot.m);
    if (dot(unit, forward) < 0.2f)
        return false;
    __m128 diff = center.m - pos.m;
    __m128 toCenter = UnkV_NormalizeOr(diff, UnkV_Dot3(diff, diff), _mm_setzero_ps());
    if (dot(unit, toCenter) < 0.2f)
        return false;
    auto* other = sub_059ae80(pack->sub_0891040(), _mm_setzero_ps() - forward, true, false, 0.5f);
    if (other && packBusy(other))
        return false;
    Unk_Vec4 rot = sub_0c6e230(_mm_setzero_ps() - toCenter, _mm_setr_ps(0, 1, 0, 0), true);
    Locator loc(center.m, rot.m);
    if (!sub_0496b10(*ppEdges, loc, &self->m_frame, &self->m_edge, 2.0f, 75.0f))
        return false;
    self->m_target.sub_0a7c000(self->m_edge.sub_06eb560());
    __m128 q = pack->m_frame.GetLocatorWs().m_rot.m;
    self->m_target.sub_0a7c0a0(UnkQ_Mul(q, _mm_setr_ps(0, 1, 0, 0)));
    uint32_t handle;
    sub_0898520(&handle, pack);
    self->m_pack = handle;
    return true;
}

// @func 0x0059ae80
TraversalActionPack* sub_059ae80(const Unk_Vec4& pos, const Unk_Vec4& dir,
                                 bool needBit6, bool needBit7, float radius)
{
    if (dot(dir.m, dir.m) < 0.01f)
        return NULL;
    Unk_ActionPack* packs[32];
    uint32_t count = queryPacks(pos, radius, false, packs);
    TraversalActionPack* result = NULL;
    float best = FLT_MAX;
    for (uint32_t i = 0; i < count; ++i) {
        auto* pack = (TraversalActionPack*)packs[i];
        if (!pack || pack->m_type != 0xac710201)
            continue;
        Process* p = sub_08789f0(pack);
        if (p && p->field_30 == 0x310f465e) {
            auto* carry = sub_02c1ad0(p);
            typedef bool (*Query)(CarryObject*);
            if (slot<Query>(carry, 0x3e0)(carry) || slot<Query>(carry, 0x3e8)(carry))
                continue;
        }
        if ((needBit6 && !pack->m_bit6) || (needBit7 && !pack->m_bit7))
            continue;
        if (dot(axisZ(pack->m_frame.GetLocatorWs().m_rot.m), dir.m) < 0.2f)
            continue;
        __m128 diff = pos.m - packPos(pack).m;
        float distSq = dot(diff, diff);
        if (distSq < best) {
            best = distSq;
            result = pack;
        }
    }
    return (radius + radius) * (radius + radius) > best ? result : NULL;
}

// @func 0x0059b440
Unk_PlayerJump* sub_059b440()
{
    g_15f78f0 = (Unk_PlayerJump*)new Unk_14c33b8;
    return g_15f78f0;
}

// @func 0x0059b4a0
void sub_059b4a0(void* self)
{
    // Empty non-deleting destructor.
}

// @func 0x0059b4b0
void sub_059b4b0(void* self)
{
    sub_0c81050(self);
}

// @func 0x0059b4c0
void sub_059b4c0(void* jump, Unk_JumpController* ctrl)
{
    updatePhase(ctrl, 0xd9d52d0b, 0.5f);
}

// @func 0x0059b530
void sub_059b530(void* jump, Unk_JumpController* ctrl)
{
    at<uint16_t>(ctrl->m_pOwner, 0x1400) &= ~0x40;
}

// @func 0x0059b540
void sub_059b540(void* jump, Unk_JumpController* ctrl)
{
    clearJump(ctrl);
}

// @func 0x0059b560
bool CanJump(Unk_14c33b8* self, Unk_JumpController* ctrl, const Unk_Vec4&,
             Unk_Vec4*, void**, float)
{
    // [V] Both virtuals return through hidden buffers. The first is a
    // feature edge reference, the second contributes only its y lane.
    void* src = at<void*>(ctrl->m_pOwner, 0x10c8);
    auto edge = slot<Unk_FeatureEdgeRef (*)(void*)>(src, 0x1b8)(src);
    src = at<void*>(ctrl->m_pOwner, 0x10c8);
    Unk_Vec4 ground = slot<Unk_Vec4 (*)(void*)>(src, 0x1c0)(src);
    self->m_hand.m_pos = edge.sub_06eb560();
    self->m_hand.m_rot = edge.sub_06ec2c0();
    RECON_ASSERT(finitePosition(self->m_hand.m_pos.m), "IsFinite(m_handLocator.GetTranslation())",
                 LADDER_FILE, "CanJump", 0x59a);
    RECON_ASSERT(sub_0c6e5d0(Unk_Vec4(self->m_hand.m_rot)), "IsNormal(m_handLocator.GetRotation())",
                 LADDER_FILE, "CanJump", 0x59b);

    Unk_Vec4 pos = edge.sub_06eb560();
    pos.m = _mm_blend_ps(pos.m, ground.m, 2);
    self->m_frame.sub_0a7c000(pos);
    self->m_frame.sub_0a7c0a0(edge.sub_06ec2c0());
    RECON_ASSERT(finitePosition(self->m_frame.GetLocatorWs().m_pos.m), "IsFinite(m_groundLocator.GetTranslation())",
                 LADDER_FILE, "CanJump", 0x5a2);
    RECON_ASSERT(sub_0c6e5d0(Unk_Vec4(self->m_frame.GetLocatorWs().m_rot)), "IsNormal(m_groundLocator.GetRotation())",
                 LADDER_FILE, "CanJump", 0x5a3);
    if (g_15f5110[0x1e0]) {
        self->m_frame.GetLocatorWs();
        self->m_frame.GetLocatorWs();
        self->m_frame.GetLocatorWs();
    }
    return true;
}

// @func 0x0059b7f0
void sub_059b7f0(Unk_14c33b8* self, Unk_JumpController* ctrl)
{
    Character* player = ctrl->m_pOwner;
    auto* target = overlays(player);
    target->sub_09ee180(sub_04b0050("ledge-ladder"), false);
    at<uint8_t>(player, 0x1400) |= 0x40;
    uint32_t second = slot<uint32_t (*)(Unk_14c33b8*)>(self, 0x158)(self);
    ctrl->CreateAction(0);
    auto* action = (uint8_t*)operator new(0xf0);
    void* update = makeUpdate(0xd9d52d0b, second, self->m_hand, self->m_frame, 0.2f, 0.2f, 0.17f);
    startCommon(action, update, 0xd9d52d0b, 0.95f, true);
    at<const uintptr_t*>(action, 0) = vt_14c3528 + 2;
    sub_04f9e10((Unk_PlayerAnimRequest*)(action + 0x48));
    at<uint32_t>(action, 0x58) = 0xd9d52d0b;
    new (action + 0x60) Locator(self->m_hand);
    new (action + 0x80) BoundFrame(self->m_frame);
    at<uint32_t>(action, 0xe0) = second;
    action[0xe4] = 1;
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
}

// @func 0x0059b9e0
uint32_t sub_059b9e0(void* self)
{
    return 0x233d40b6;
}

// @func 0x0059b9f0
void sub_059b9f0(void* self)
{
    // Empty non-deleting destructor.
}

// @func 0x0059ba00
void sub_059ba00(void* self)
{
    sub_0c81050(self);
}

// @func 0x0059ba10
void sub_059ba10(void* action, NdGameObject* player)
{
    sub_049a220(action, player);
    sub_04f9e90(&at<Unk_PlayerAnimRequest>(action, 0x48), player, NULL);
}

// @func 0x0059ba40
void sub_059ba40(void* action, NdGameObject* player)
{
    sub_049a390(action, player);
    auto* target = overlays(player);
    target->sub_09ee180(sub_04b0050("ladder-entry-exit-default"), false);
}

// @func 0x0059ba80
void sub_059ba80(void* action, NdGameObject* player)
{
    sub_049a3e0(action, player);
    sub_04f9f10(&at<Unk_PlayerAnimRequest>(action, 0x48), player, NULL);
}

// @func 0x0059bab0 sym=_Z11sub_059bab0v
__attribute__((constructor)) void sub_059bab0()
{
    sub_059cde0(sub_0596440);
    sub_059cde0(sub_0598c80);
    sub_059cde0(sub_0599010);
    sub_059cde0(sub_05993b0);
    sub_059cde0(sub_0599750);
    sub_059cde0(sub_059a1d0);
    sub_059cde0(sub_059a450);
    sub_059cde0(sub_059b440);
}
