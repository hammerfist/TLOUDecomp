// shared/src/gamelib/gameplay/nav/traversal-action-pack.cpp (TU 891, 0x88fd50..0x894aed, 63 functions).
// Reconstruction by o55-nav-7.  Path from the assert strings.
//
// TraversalActionPack (unk/nav.h; vtable vt_14e5e70, base Unk_ActionPack): an action pack that
// joins the poly it is registered on (base +0x90) to a destination poly (+0x188), found from
// a destination point (m_destOffset in m_destFrame space).  UpdateNavDest looks the
// destination up, adds two path nodes (AddPathNodes) linked both ways between the two polys,
// and rebinds m_destFrame to the destination platform when the meshes belong to different
// spawners.  Reservation goes through the base handle (+0x80), an optional action-pack mutex
// (+0xc0) and a usage timer (+0xb8 seconds after the last use tick +0x1b0).  The path-node
// cost (half float at node +0x10) follows the pack's state (0x893c70).
//
// Names with image evidence: TraversalActionPack ('~TraversalActionPack', messages
// 'TraversalActionPack::UpdateNavDest: ...'), RemovePathNodes, AddPathNodes, GetEdgeVerts,
// UpdateNavDest (0x892aa0, kept as sub_0892aa0: callers in other TUs use that symbol),
// GetNode / kMaxNodeCount (nav-path-node-mgr.h asserts), the status strings.  Everything
// else is a placeholder.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/feature.h"         // Unk_FeatureEdgeRef, Unk_FeatureEdge
#include "unk/game-object.h"     // NdGameObject, g_1645f10
#include "unk/gamelib-script.h"  // sub_0898540
#include "unk/level.h"           // EntitySpawner, Level, sub_07a0730, sub_0796840, sub_0795d20, sub_0796fb0
#include "unk/nav.h"
#include "unk/ndphys.h"          // sub_08eb3d0
#include "unk/process.h"         // Process, Unk_ProcessFromHandle
#include "unk/simd-vec.h"
#include "unk/startup.h"         // g_1524a70, sub_0c84610, sub_0c84a70

#define TAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/traversal-action-pack.cpp"
#define NAV_PATH_NODE_MGR_H ".\\gamelib/gameplay/nav/nav-path-node-mgr.h"

static const uint16_t kInvalidNodeId = 0xffff;   // NavPathNodeMgr::kInvalidNodeId [N]

// ---------------------------------------------------------------------------
// Inlined helpers
// ---------------------------------------------------------------------------

// Frame tick (same read as fact-manager.cpp / smoke-bomb-list.cpp).
static inline int32_t FrameTick()
{
    return *(const int32_t*)((const uint8_t*)g_1524a70.field_18 + 0x58);
}

// nav-path-node-mgr.h: node i of the path-node manager.
static inline Unk_NavPathNode* GetNode(uint32_t i)
{
    RECON_ASSERT(i < 0x2000, "i < kMaxNodeCount", NAV_PATH_NODE_MGR_H, "GetNode", 0xaa);
    return &g_NavPathNodeMgr.m_pNodes[i];
}

// Float to half (same sequence as nav-path-node-mgr.cpp).
static inline uint16_t FloatToHalf(float f)
{
    const uint32_t bits = (uint32_t)_mm_cvtsi128_si32(_mm_castps_si128(_mm_set_ss(f)));
    const uint32_t exp = (bits >> 23) & 0xff;
    const uint32_t shifted = bits << 3;
    uint32_t half = ((shifted & 0xfc000000) + (shifted & 0x03ff0000) + 0x40000000) >> 16;
    half = exp > 0x70 ? half : 0;
    half = exp > 0x8e ? 0x7c00 : half;
    return (uint16_t)(half | ((bits >> 16) & 0x8000));
}

// (bits & 0x12) == 2: bit 1 set and bit 4 clear (as action-pack.cpp).
static inline bool IsPlayerBlocked(const Unk_ActionPack* pAp)
{
    return pAp->field_b4_1 && !pAp->field_b4_4;
}

// Null mesh handle through the handle constructor 0x8990b0.
static inline Unk_NavMeshHandle MakeMeshHandle(const Unk_NavMesh* pMesh)
{
    Unk_NavMeshHandle h;
    sub_08990b0(&h, pMesh);
    return h;
}

// Mesh of a poly (mesh id of the poly through the handle lookup).
static inline Unk_NavMesh* PolyMesh(const Unk_NavPoly* pPoly)
{
    Unk_NavMeshHandle h;
    h.m_id = pPoly->m_meshId;
    return sub_08990d0(&h);
}

// Exclusive lock on the nav-mesh manager's reader/writer word (+0x20), as action-pack-mgr.cpp.
static inline volatile int64_t* NavMeshMgrRwWord()
{
    return (volatile int64_t*)((uint8_t*)g_1520860 + 0x20);
}

static inline void WriteLock(volatile int64_t* p)
{
    while (!__sync_bool_compare_and_swap(p, (int64_t)0, (int64_t)0x8000000000000000ull)) {
    }
    __builtin_ia32_lfence();
}

static inline void WriteUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(p, (int64_t)0);
}

// Registered pack i of a mutex (NULL past the count).  INFERRED helper (inlined).
static inline TraversalActionPack* RegisteredAp(Unk_ActionPackMutex* pMutex, uint64_t i)
{
    if ((uint32_t)pMutex->m_numRegistered <= i)
        return NULL;
    return (TraversalActionPack*)sub_0898540(&pMutex->m_hRegistered[i]);
}

// Y axis of a rotation quaternion: (2(xy - wz), 1 - 2(x^2 + z^2), 2(yz + wx)).
static inline __m128 QuatAxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// Feature-edge vertex as (x, y, z, y) (as feature-db-ref.cpp).
static inline __m128 LoadFloat3(const Unk_FeatureFloat3& v)
{
    const __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

// Destination cleared: path nodes removed, null mesh and poly handles (the body of 0x893550,
// inlined in several functions).
static inline void ClearDest(TraversalActionPack* self)
{
    self->RemovePathNodes();
    self->m_hDestMesh = MakeMeshHandle(NULL);
    self->m_hDestPoly = NavPolyHandle(NULL);
}

// The pack's own disable switch, then the destination rebuilt or dropped (inlined in vf_c8).
static inline void ApplyEnable(TraversalActionPack* pTap, bool enable)
{
    pTap->Unk_ActionPack::vf_c8(enable);
    ClearDest(pTap);
    if (enable)
        sub_0892aa0(pTap);
}

// NavCharacter byte +0x5f1 (bit 0x10 tested with traversal bit 16).  INFERRED view: the
// NavCharacter layout is not declared.
static inline uint8_t NavCharByte5f1(const NdGameObject* pChar)
{
    return *((const uint8_t*)pChar + 0x5f1);
}

// ---------------------------------------------------------------------------
// Spawn info
// ---------------------------------------------------------------------------

// @func 0x0088fd50
Unk_TapSpawnInfo::Unk_TapSpawnInfo()
    : m_loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), m_offset(_mm_setzero_ps()),
      field_30(_mm_setzero_ps()), field_40(_mm_setzero_ps()), field_50(0), m_mutexNameId(0), m_spawnerId(0),
      field_5c(0), field_60(0), field_64(0), field_65(0), field_68(0.0f), field_6c(0.0f), field_70(0.0f),
      m_usageTime(0.0f), m_flag0(0), m_flag1(0), m_flag2(0), m_flag3(0), m_flag4(0), m_flag5(0), m_flag6(0),
      m_flag7(0), m_flag8(0), m_flag9(0), m_flag10(0), m_flag11(0), m_flag12(0), m_flag13(0)
{
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

// @func 0x0088fd90 sym=_ZN19TraversalActionPackC2Ev
TraversalActionPack::TraversalActionPack()
    : Unk_ActionPack(kTraversalActionPack), m_usageTime(0.0f), m_mutexNameId(0), m_pMutex(NULL), m_destFrame(),
      m_locSpawnerLs(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), m_destOffset(_mm_setzero_ps()),
      field_160(_mm_setzero_ps()), m_cost(0.0f), m_extraCost(0.0f), field_178(0.0f), m_hDestPoly(NULL),
      field_190(0), field_194(0), field_198(0), field_19c(0), field_1a0(0), field_1a1(0), m_bit0(0), m_bit1(0),
      m_bit2(0), m_bit3(0), m_bit4(0), m_bit5(0), m_bit6(0), m_bit7(0), m_bit8(0), m_bit9(0), m_bit10(0),
      m_bit11(0), m_briefReserved(0), m_bit13(0), m_bit14(0), m_bit15(0), m_bit16(0), m_bit17(0), m_height(0.0f),
      m_lastUseTick(0), field_1b8(NULL), field_1d0(Unk_Vec4(_mm_setzero_ps()), Unk_Binding()),
      field_230(_mm_setzero_ps()), m_edge(NULL, NULL)
{
    // UNRESOLVED order: the image builds the mesh handle (0x8990b0 on +0x180) between +0x150
    // and the poly handle, and clears m_hUser (+0x1c0 with +0x1b8, then +0x1c8) before
    // field_1d0; the edge reference's body handle (+0x248, +0x250) is zeroed before 0x6eba20 is
    // called on it, as an inline default constructor would (feature.h declares 0x6eba20 as
    // the constructor).  m_pathNodeIds and field_258 are not initialised by this constructor.
    sub_08990b0(&m_hDestMesh, NULL);
    m_hUser.m_pRec = NULL;
    m_hUser.m_id = 0;
}

// @func 0x0088fee0 sym=_ZN19TraversalActionPackC2ERK10BoundFrameP5LevelRK16Unk_TapSpawnInfo
TraversalActionPack::TraversalActionPack(const BoundFrame& frame, Level* pLevel, const Unk_TapSpawnInfo& info)
    : Unk_ActionPack(kTraversalActionPack, info.m_offset, frame, pLevel, info.m_spawnerId),
      m_usageTime(info.m_usageTime), m_mutexNameId(info.m_mutexNameId), m_pMutex(NULL), m_destFrame(frame),
      m_locSpawnerLs(info.m_loc), m_destOffset(info.field_30), field_160(info.field_40), m_cost(info.field_6c),
      m_extraCost(info.field_70), field_178(info.field_68), m_hDestPoly(NULL), field_190(info.field_50),
      field_198(info.field_5c), field_19c(info.field_60), field_1a0(info.field_64), field_1a1(info.field_65),
      m_bit0(info.m_flag0), m_bit1(1), m_bit2(info.m_flag1), m_bit3(info.m_flag2), m_bit4(info.m_flag3),
      m_bit5(info.m_flag4), m_bit6(info.m_flag5), m_bit7(info.m_flag6), m_bit8(info.m_flag7),
      m_bit9(info.m_flag8), m_bit10(info.m_flag9), m_bit11(info.m_flag10), m_briefReserved(0),
      m_bit13(info.m_flag11), m_bit14(info.m_flag12), m_bit15(0), m_bit16(0), m_bit17(info.m_flag13),
      m_height(0.0f), m_lastUseTick(0), field_1b8(NULL), field_1d0(), m_edge(NULL, NULL)
{
    // UNRESOLVED order: as in the default constructor (mesh handle, m_hUser, edge handle).
    sub_08990b0(&m_hDestMesh, NULL);
    m_hUser.m_pRec = NULL;
    m_hUser.m_id = 0;

    m_pathNodeIds[1] = kInvalidNodeId;
    m_pathNodeIds[0] = kInvalidNodeId;
    m_lastUseTick = FrameTick();
    field_1d0 = m_frame;
    field_230 = m_destOffset;

    EntitySpawner* pSpawner = sub_08789d0(this);
    if (pSpawner) {
        field_194 = Unk_GetPropStringId(pSpawner->m_pProps, 0xc66656d8);

        StringId32 def = 0;
        const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0xcb7c8b47);
        if (v) {
            const StringId32 id = sub_079eba0(v, &def);
            if (id) {
                const int32_t index = sub_08eb3d0(id);
                if (m_bit7 || m_bit6)
                    field_258 = (uint32_t)index;   // zero-extended (mov eax, eax) [V 0x89034b]
            }
        }

        bool defBool = false;
        const Unk_EntityDbValue* vb = sub_079ea80(pSpawner->m_pProps, 0x78ad909e);
        m_bit16 = vb ? sub_079eb50(vb, &defBool) : false;
    } else {
        field_194 = 0;
    }
}

// @func 0x008903d0 sym=_ZN19TraversalActionPackD2Ev
// @func 0x00890630 sym=_ZN19TraversalActionPackD0Ev
TraversalActionPack::~TraversalActionPack()
{
    if (m_pMutex) {
        if (sub_0877980(this))
            sub_0895710(m_pMutex, this);
        m_pMutex = NULL;
    }
    RemovePathNodes();
    RECON_ASSERT(m_pathNodeIds[0] == kInvalidNodeId, "m_pathNodeIds[0] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "~TraversalActionPack", 0xca);
    RECON_ASSERT(m_pathNodeIds[1] == kInvalidNodeId, "m_pathNodeIds[1] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "~TraversalActionPack", 0xcb);
}

// @func 0x008904c0
// RemovePathNodes (assert function name): unlink and free both path nodes.
void TraversalActionPack::RemovePathNodes()
{
    Unk_NavPoly* pSrcPoly = sub_08991d0(&m_hRegisteredPoly);
    Unk_NavPoly* pDestPoly = sub_08991d0(&m_hDestPoly);
    if (pSrcPoly && m_pathNodeIds[0] != kInvalidNodeId)
        g_NavPathNodeMgr.sub_08aae50(pSrcPoly->m_iPathNode, m_pathNodeIds[0]);
    if (pDestPoly && m_pathNodeIds[1] != kInvalidNodeId)
        g_NavPathNodeMgr.sub_08aae50(pDestPoly->m_iPathNode, m_pathNodeIds[1]);
    if (m_pathNodeIds[0] != kInvalidNodeId) {
        g_NavPathNodeMgr.sub_08aabb0(m_pathNodeIds[0]);
        m_pathNodeIds[0] = kInvalidNodeId;
    }
    if (m_pathNodeIds[1] != kInvalidNodeId) {
        g_NavPathNodeMgr.sub_08aabb0(m_pathNodeIds[1]);
        m_pathNodeIds[1] = kInvalidNodeId;
    }
    RECON_ASSERT(m_pathNodeIds[0] == kInvalidNodeId, "m_pathNodeIds[0] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "RemovePathNodes", 0x630);
    RECON_ASSERT(m_pathNodeIds[1] == kInvalidNodeId, "m_pathNodeIds[1] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "RemovePathNodes", 0x631);
    sub_08aa9e0();   // the original passes &g_1693eb0 (path-node manager); the callee is empty
}

// @func 0x00890650
// INFERRED: the pack frame and the destination frame have the same binding.
bool TraversalActionPack::sub_0890650() const
{
    const BoundFrame a(m_frame);
    const BoundFrame b(m_destFrame);
    return a == b;
}

// @func 0x00891040
// INFERRED: destination point in world space, raised by m_height along the parent's up axis.
Unk_Vec4 TraversalActionPack::sub_0891040()
{
    return sub_0891b00(&m_destFrame, m_destOffset, m_height);
}

// @func 0x00891390
// INFERRED: m_destFrame moved to (m_destOffset - field_160) in its own space.
BoundFrame TraversalActionPack::sub_0891390()
{
    const Locator loc = m_destFrame.GetLocatorWs();
    const Unk_Vec4 posWs =
        _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, _mm_sub_ps(m_destOffset.m, field_160.m)), loc.m_pos.m);
    BoundFrame frame(m_destFrame);
    frame.sub_0a7c000(posWs);
    return frame;
}

// @func 0x008918a0
// INFERRED: both frames moved to locWs (bindings kept), the spawner-relative locator
// recomputed, and the y of the destination offset taken from p.
void TraversalActionPack::sub_08918a0(const Locator& locWs, const Unk_Vec4& p)
{
    m_frame = BoundFrame(locWs, m_frame);
    m_destFrame = BoundFrame(locWs, m_destFrame);
    if (EntitySpawner* pSpawner = sub_08789d0(this)) {
        const Locator spawnerLoc = sub_0795d20(pSpawner);
        const Locator loc = m_frame.GetLocatorWs();
        const __m128 rot = spawnerLoc.m_rot.m;
        m_locSpawnerLs.m_pos = UnkQ_InvRotate(rot, _mm_sub_ps(loc.m_pos.m, spawnerLoc.m_pos.m));
        m_locSpawnerLs.m_rot = UnkQ_Mul(UnkQ_Conj(rot), loc.m_rot.m);
    }
    m_destOffset = _mm_blend_ps(m_destOffset.m, p.m, 2);
}

// @func 0x00891a60
// INFERRED: traversal surface name from spawner property 0x1c0746f3.
const char* TraversalActionPack::sub_0891a60() const
{
    // The default (0x5dd59832) and the result share one stack slot [V 0x891a68, 0x891aa8].
    // Q14: Align the local to match its stack slot.
    alignas(8) StringId32 id = 0x5dd59832;
    if (EntitySpawner* pSpawner = sub_08789d0(this)) {
        const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x1c0746f3);
        id = v ? sub_079eba0(v, &id) : 0x5dd59832;
    }
    if (id == 0x895e1cea)
        return "window";
    return id == 0x507e8aef ? "fence" : "floor";
}

// @func 0x00891ae0
Unk_NavPoly* TraversalActionPack::sub_0891ae0() const
{
    return sub_08991d0(&m_hDestPoly);
}

// @func 0x00891af0
Unk_NavMesh* sub_0891af0(const Unk_ActionPack* pAp)
{
    return sub_08990d0(&static_cast<const TraversalActionPack*>(pAp)->m_hDestMesh);
}

// @func 0x00891b00
// INFERRED: p through the frame's world locator, raised by height along the parent's up axis.
Unk_Vec4 sub_0891b00(BoundFrame* pFrame, const Unk_Vec4& p, float height)
{
    const Locator* pParent = pFrame->GetParentSpace();
    const Locator loc = pFrame->GetLocatorWs();
    const __m128 posWs = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p.m), loc.m_pos.m);
    return _mm_add_ps(_mm_mul_ps(_mm_set1_ps(height), QuatAxisY(pParent->m_rot.m)), posWs);
}

// @func 0x00891c20
// INFERRED: field_230 through field_1d0's world locator bound like m_destFrame, raised by m_height.
Unk_Vec4 TraversalActionPack::sub_0891c20()
{
    const Locator locWs = field_1d0.GetLocatorWs();
    BoundFrame frame(locWs, m_destFrame);
    const Locator* pParent = frame.GetParentSpace();
    const Locator loc = frame.GetLocatorWs();
    const __m128 posWs = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, field_230.m), loc.m_pos.m);
    return _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m_height), QuatAxisY(pParent->m_rot.m)), posWs);
}

// @func 0x00891d80
// String id of the traversal kind (the hashed names are UNRESOLVED).
uint32_t TraversalActionPack::vf_28() const
{
    if (m_bit3 || m_bit4 || m_bit5)
        return m_bit13 ? 0xb5c7da42 : 0xa4260b0d;
    if (m_bit7 || m_bit6)
        return 0xb7f4729d;
    if (m_bit8)
        return 0x809a1f20;
    if (m_bit9)
        return 0x022cc2c8;
    return m_bit10 ? 0x247836dc : 0xe017caf7;
}

// @func 0x00891df0
// UNRESOLVED: looks the spawner up and returns false (the lookup's result is unused).
bool TraversalActionPack::sub_0891df0() const
{
    sub_08789d0(this);
    return false;
}

// @func 0x00891e00
// INFERRED: the spawner's process is of type 0x06f2726d.
bool TraversalActionPack::sub_0891e00() const
{
    EntitySpawner* pSpawner = sub_08789d0(this);
    if (!pSpawner)
        return false;
    Process* pProcess = pSpawner->GetProcess();
    return pProcess && pProcess->field_30 == 0x06f2726d;
}

// @func 0x008922d0
// Status text.
const char* TraversalActionPack::vf_38() const
{
    TraversalActionPack* self = const_cast<TraversalActionPack*>(this);
    if (m_disabled)
        return "disabled";
    if (IsPlayerBlocked(this))
        return "player-blocked";
    if (sub_0892400())
        return "occupancy-limit";
    if (self->vf_a8())
        return m_briefReserved ? "brief-reserved" : "reserved";
    if (!sub_0892470())
        return "usage-timer";
    return self->vf_98(true) ? "free" : "used";
}

// @func 0x00892400
// INFERRED: the destination mesh (another mesh than the pack's) is at its occupancy limit.
bool TraversalActionPack::sub_0892400() const
{
    Unk_NavMesh* pDestMesh = sub_08990d0(&m_hDestMesh);
    if (!pDestMesh)
        return false;
    // The registered poly is not checked for NULL [V 0x892431].
    if (pDestMesh == PolyMesh(sub_08991d0(&m_hRegisteredPoly)))
        return false;
    return pDestMesh->field_10c >= pDestMesh->field_10e;
}

// @func 0x00892470
// INFERRED: the usage timer has run out (m_usageTime seconds of 300 ticks since the last use).
bool TraversalActionPack::sub_0892470() const
{
    const int32_t now = FrameTick();
    int32_t last = m_lastUseTick;
    if (now <= last)
        last = now;
    return now - last >= (int32_t)(m_usageTime * 300.0f);
}

// @func 0x00892680
// INFERRED: both path nodes exist.
bool TraversalActionPack::sub_0892680() const
{
    // Q14: Compare each path node ID separately before combining the validity flags.
    const bool secondMissing = m_pathNodeIds[1] == kInvalidNodeId;
    const bool firstMissing = m_pathNodeIds[0] == kInvalidNodeId;
    return !(firstMissing || secondMissing);
}

// @func 0x008926b0
void TraversalActionPack::vf_20()
{
}

// @func 0x008926c0
// INFERRED: users of the mutex when this pack owns it, else 0.
int32_t TraversalActionPack::sub_08926c0() const
{
    int32_t n = 0;
    if (m_pMutex && sub_0898540(&m_pMutex->m_hOwner) == this)
        n = m_pMutex->m_numUsers;
    return n;
}

// @func 0x00892700
void TraversalActionPack::sub_0892700(Process* pProcess)
{
    if (m_pMutex)
        sub_08957c0(m_pMutex, pProcess);
}

// @func 0x00892720
void TraversalActionPack::sub_0892720(Process* pProcess)
{
    if (m_pMutex)
        sub_08958a0(m_pMutex, pProcess);
}

// @func 0x00892740
// INFERRED: pos lies within 1.1 (squared 1.21) of the segment from the pack to its destination.
bool sub_0892740(const Unk_ActionPack* pAp, Unk_Vec4 pos)
{
    static const Unk_Vec4 s_maxDistSqrEnds(_mm_set1_ps(1.21f));      // 0x167b4e0
    static const Unk_Vec4 s_maxDistSqrSegment(_mm_set1_ps(1.21f));   // 0x167b500
    TraversalActionPack* self = const_cast<TraversalActionPack*>(static_cast<const TraversalActionPack*>(pAp));

    const Unk_Vec4 start = sub_0899d50(self);
    const Unk_Vec4 end = self->sub_0891040();
    const __m128 seg = _mm_sub_ps(end.m, start.m);
    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(seg, seg));
    const __m128 dir = _mm_mul_ps(seg, UnkV_RecipNR(UnkV_Splat0(len)));
    const float t = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(pos.m, start.m), dir)));
    if (t < 0.0f || t > _mm_cvtss_f32(len)) {
        const __m128 dEnd = UnkV_Dot3(_mm_sub_ps(end.m, pos.m), _mm_sub_ps(end.m, pos.m));
        const __m128 dStart = UnkV_Dot3(_mm_sub_ps(start.m, pos.m), _mm_sub_ps(start.m, pos.m));
        return UnkV_AllTrue(_mm_cmple_ps(_mm_min_ps(dEnd, dStart), s_maxDistSqrEnds.m));
    }
    const __m128 d = _mm_sub_ps(pos.m, _mm_add_ps(start.m, _mm_mul_ps(dir, _mm_set1_ps(t))));
    return UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), s_maxDistSqrSegment.m));
}

// @func 0x00892a30
// INFERRED: the destination mesh belongs to another spawner than the pack's mesh.
bool TraversalActionPack::sub_0892a30() const
{
    Unk_NavMesh* pDestMesh = sub_08990d0(&m_hDestMesh);
    Unk_NavPoly* pPoly = sub_08991d0(&m_hRegisteredPoly);
    if (!pDestMesh || !pPoly)
        return false;
    Unk_NavMesh* pMesh = PolyMesh(pPoly);
    if (!pMesh)
        return false;
    return pMesh->m_bindSpawnerId != pDestMesh->m_bindSpawnerId;
}

// @func 0x00892aa0
// UpdateNavDest ('TraversalActionPack::UpdateNavDest: ...' messages): finds the destination
// poly, adds the path nodes, rebinds m_destFrame to the destination's platform.
void sub_0892aa0(Unk_ActionPack* pAp)
{
    TraversalActionPack* self = static_cast<TraversalActionPack*>(pAp);
    if (sub_08991d0(&self->m_hDestPoly))
        return;

    Unk_NavPoly* pSrcPoly = sub_08991d0(&self->m_hRegisteredPoly);
    const Locator locWs = self->m_frame.GetLocatorWs();
    const Unk_Vec4 destWs = _mm_add_ps(UnkQ_Rotate(locWs.m_rot.m, self->m_destOffset.m), locWs.m_pos.m);

    Unk_FindNavMeshParams src;
    src.m_pos = _mm_setzero_ps();
    src.m_radius = 0.5f;
    src.m_yThreshold = 2.0f;
    src.m_bindSpawnerId = 0;
    src.field_1c = 0;
    src.m_pPoly = NULL;
    src.m_pMesh = NULL;
    Unk_FindNavMeshParams dest;
    dest.m_pos = _mm_setzero_ps();
    dest.m_radius = 0.5f;
    dest.m_yThreshold = 2.0f;
    dest.m_bindSpawnerId = 0;
    dest.field_1c = 0;
    dest.m_pPoly = NULL;
    dest.m_pMesh = NULL;

    src.m_pos = sub_0899d50(self);
    src.m_pPoly = pSrcPoly;
    src.m_pMesh = pSrcPoly ? PolyMesh(pSrcPoly) : NULL;

    BoundFrame frame(locWs, Unk_Binding());
    sub_0893040(&frame, self->m_destOffset, &dest);

    if (!src.m_pMesh || !dest.m_pMesh) {
        ClearDest(self);
        return;
    }

    self->m_hDestMesh = MakeMeshHandle(dest.m_pMesh);
    self->m_hDestPoly = NavPolyHandle(dest.m_pPoly);
    const Unk_Vec4 srcLs =
        UnkQ_InvRotate(src.m_pMesh->m_locator.m_rot.m, _mm_sub_ps(src.m_pos.m, src.m_pMesh->m_locator.m_pos.m));
    const Unk_Vec4 destLs =
        UnkQ_InvRotate(dest.m_pMesh->m_locator.m_rot.m, _mm_sub_ps(dest.m_pos.m, dest.m_pMesh->m_locator.m_pos.m));
    self->AddPathNodes(srcLs, destLs);

    const uint32_t destSpawnerId = dest.m_pMesh->m_bindSpawnerId;
    if (destSpawnerId == src.m_pMesh->m_bindSpawnerId) {
        self->m_destFrame = self->m_frame;
    } else if (destSpawnerId) {
        EntitySpawner* pSpawner = sub_07a0730(Unk_GetLevelMgr(), destSpawnerId);
        if (!pSpawner) {
            sub_0c84610(6);
            // The spawner name argument is the empty string in the image [V 0x892f45].
            sub_0c84a70("TraversalActionPack::UpdateNavDest: dest platform spawner %s not found\n", "");
            ClearDest(self);
        } else if (Process* pProcess = sub_0796840(pSpawner)) {
            Unk_PlatformControl* pControl = (Unk_PlatformControl*)static_cast<NdGameObject*>(pProcess)->field_278;
            if (!pControl) {
                sub_0c84610(6);
                sub_0c84a70("TraversalActionPack::UpdateNavDest: dest platform process %s has no platform control\n",
                            "");
                ClearDest(self);
            } else {
                self->m_destFrame.sub_0a7c150(Unk_Binding(pControl->m_hBody.ToBody()));
                self->m_destFrame.SetLocatorWs(self->m_frame.GetLocatorWs());
            }
        } else {
            ClearDest(self);
        }
    } else {
        self->m_destFrame.sub_0a7c150(Unk_Binding());
        self->m_destFrame.SetLocatorWs(self->m_frame.GetLocatorWs());
    }

    if (self->m_bit0)
        self->m_height = (_mm_cvtss_f32(UnkV_Splat1(dest.m_nearestPos.m)) + -0.1f) -
                         _mm_cvtss_f32(UnkV_Splat1(destWs.m));
}

// @func 0x00893040
// INFERRED: nav-mesh search parameters for offset through the frame (radius 0.15, y 2, any
// bind spawner), searched in the manager.
void sub_0893040(BoundFrame* pFrame, const Unk_Vec4& offset, Unk_FindNavMeshParams* pParams)
{
    const Locator loc = pFrame->GetLocatorWs();
    pParams->m_pos = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, offset.m), loc.m_pos.m);
    pParams->m_radius = 0.15f;
    pParams->m_yThreshold = 2.0f;
    pParams->m_bindSpawnerId = g_1133080;
    sub_089a6e0(g_1520860, pParams);
}

// @func 0x00893100
// AddPathNodes (assert function name): two path nodes at p0 (pack mesh) and p1 (destination
// mesh), linked pack poly -> node 0 -> node 1 -> dest poly and back.
void TraversalActionPack::AddPathNodes(const Unk_Vec4& p0, const Unk_Vec4& p1)
{
    RECON_ASSERT(m_pathNodeIds[0] == kInvalidNodeId, "m_pathNodeIds[0] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "AddPathNodes", 0x5e4);
    RECON_ASSERT(m_pathNodeIds[1] == kInvalidNodeId, "m_pathNodeIds[1] == NavPathNodeMgr::kInvalidNodeId", TAP_FILE,
                 "AddPathNodes", 0x5e5);
    Unk_NavPoly* pSrcPoly = sub_08991d0(&m_hRegisteredPoly);
    Unk_NavPoly* pDestPoly = sub_08991d0(&m_hDestPoly);
    if (pSrcPoly && pDestPoly) {
        const Unk_Vec4 pos0 = p0;
        const Unk_Vec4 pos1 = p1;
        Unk_NavMesh* pSrcMesh = PolyMesh(pSrcPoly);
        Unk_NavMesh* pDestMesh = PolyMesh(pDestPoly);
        if (m_pathNodeIds[0] == kInvalidNodeId)
            m_pathNodeIds[0] = g_NavPathNodeMgr.sub_08aaa10();
        if (m_pathNodeIds[0] != kInvalidNodeId) {
            Unk_NavPathNode* pNode = GetNode(m_pathNodeIds[0]);
            pNode->sub_08aa720(this, pos0, pSrcMesh, field_1a0, field_1a1, m_cost, field_198);
            pNode->m_flags = (pNode->m_flags & ~1) | m_disabled;
        }
        if (m_pathNodeIds[1] == kInvalidNodeId)
            m_pathNodeIds[1] = g_NavPathNodeMgr.sub_08aaa10();
        if (m_pathNodeIds[1] != kInvalidNodeId) {
            Unk_NavPathNode* pNode = GetNode(m_pathNodeIds[1]);
            pNode->sub_08aa720(this, pos1, pDestMesh, field_1a0, field_1a1, m_cost, field_198);
            pNode->m_flags = (pNode->m_flags & ~1) | m_disabled;
        }
        g_NavPathNodeMgr.sub_08aadf0(pSrcPoly->m_iPathNode, m_pathNodeIds[0], 0, 1);
        g_NavPathNodeMgr.sub_08aadf0(m_pathNodeIds[0], m_pathNodeIds[1], 0, 1);
        g_NavPathNodeMgr.sub_08aadf0(m_pathNodeIds[1], pDestPoly->m_iPathNode, 0, 1);
        g_NavPathNodeMgr.sub_08aadf0(pDestPoly->m_iPathNode, m_pathNodeIds[1], 0, 2);
        g_NavPathNodeMgr.sub_08aadf0(m_pathNodeIds[1], m_pathNodeIds[0], 0, 2);
        g_NavPathNodeMgr.sub_08aadf0(m_pathNodeIds[0], pSrcPoly->m_iPathNode, 0, 2);
        sub_08aa9e0();   // the original passes &g_1693eb0 (path-node manager); the callee is empty
    } else {
        RECON_ASSERT(m_pathNodeIds[0] == kInvalidNodeId, "m_pathNodeIds[0] == NavPathNodeMgr::kInvalidNodeId",
                     TAP_FILE, "AddPathNodes", 0x611);
        RECON_ASSERT(m_pathNodeIds[1] == kInvalidNodeId, "m_pathNodeIds[1] == NavPathNodeMgr::kInvalidNodeId",
                     TAP_FILE, "AddPathNodes", 0x612);
    }
}

// @func 0x00893550
void sub_0893550(Unk_ActionPack* pAp)
{
    ClearDest(static_cast<TraversalActionPack*>(pAp));
}

// @func 0x008935a0
// INFERRED: CanRegisterSelf, and when params.field_0d is set also a nav mesh under the frame
// point params.field_30.
bool sub_08935a0(const Unk_ApRegisterParams& params, BoundFrame* pFrame, Unk_NavPoly** ppPoly)
{
    if (!CanRegisterSelf(params, pFrame, ppPoly))
        return false;
    if (!params.field_0d)
        return true;
    Unk_FindNavMeshParams find;
    find.field_1c = 0;
    find.m_pPoly = NULL;
    find.m_pMesh = NULL;
    sub_0893040(pFrame, params.field_30, &find);
    return find.m_pPoly != NULL && find.m_pMesh != NULL;
}

// @func 0x008936a0
// RegisterSelfToNavPoly override: under the nav-mesh lock, the destination is rebuilt after
// the base registration and the mutex membership refreshed; true when a destination poly exists.
bool TraversalActionPack::RegisterSelfToNavPoly(Unk_NavPoly* pPoly)
{
    volatile int64_t* pRw = NavMeshMgrRwWord();
    WriteLock(pRw);
    ClearDest(this);
    Unk_ActionPack::RegisterSelfToNavPoly(pPoly);
    if (m_pMutex) {
        sub_0895540(m_pMutex, this);
        sub_0895480(m_pMutex, this);
    }
    sub_0892aa0(this);
    const bool registered = sub_08991d0(&m_hDestPoly) != NULL;
    WriteUnlock(pRw);
    return registered;
}

// @func 0x00893770
// TryRegisterSelf override: looks the mutex up first and forgets it when registration fails.
bool TraversalActionPack::TryRegisterSelf(const Unk_ApRegisterParams& params)
{
    if (m_mutexNameId)
        m_pMutex = sub_0896290(&g_167b580, m_mutexNameId);
    const bool ok = Unk_ActionPack::TryRegisterSelf(params);
    if (!ok && m_pMutex)
        m_pMutex = NULL;
    return ok;
}

// @func 0x008937d0
// Unregister (under the nav-mesh lock): destination cleared, mutex left, then the base.
void TraversalActionPack::vf_50()
{
    volatile int64_t* pRw = NavMeshMgrRwWord();
    WriteLock(pRw);
    ClearDest(this);
    if (m_pMutex) {
        sub_0895710(m_pMutex, this);
        m_pMutex = NULL;
    }
    Unk_ActionPack::vf_50();
    WriteUnlock(pRw);
}

// @func 0x00893880
// GetEdgeVerts (assert function name): the traversal edge's vertices pulled in by offset
// (by less when the edge is short), in world space (pEdge0/1) and shifted back by the
// rotated (m_destOffset - field_160) (pOut0/1).  False without an upward-facing edge.
bool TraversalActionPack::GetEdgeVerts(Unk_Vec4* pOut0, Unk_Vec4* pOut1, Unk_Vec4* pEdge0, Unk_Vec4* pEdge1,
                                       float offset)
{
    const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    const Unk_Vec4 minDot(_mm_set1_ps(0.707f));
    if (!m_edge.sub_06ecd90(up, minDot))
        return false;
    const Unk_FeatureEdge* pEdge = m_edge.m_pSrcEdge;
    if (!pEdge)
        return false;
    // UNRESOLVED: results unused (calls kept as in the image).
    sub_0899d50(this);
    m_destFrame.GetParentSpace();
    m_destFrame.GetLocatorWs();

    const __m128 v0 = LoadFloat3(pEdge->m_vert0);
    const __m128 v1 = LoadFloat3(pEdge->m_vert1);
    const __m128 d = _mm_sub_ps(v1, v0);
    const __m128 lenSqr = UnkV_Dot3(d, d);
    const float len = _mm_cvtss_f32(UnkV_SafeSqrt(lenSqr));
    float o = offset;
    if (!(len > offset + offset)) {
        const float adjustedOffset = len * 0.5f + -0.05f;
        RECON_ASSERT(adjustedOffset > 0.f, "adjustedOffset > 0.f", TAP_FILE, "GetEdgeVerts", 0x46f);
        o = adjustedOffset;
    }
    const __m128 n = _mm_mul_ps(_mm_set1_ps(o), UnkV_NormalizeOr(d, lenSqr, _mm_setzero_ps()));
    *pEdge0 = _mm_add_ps(v0, n);
    *pEdge1 = _mm_sub_ps(v1, n);

    const __m128 rel = _mm_sub_ps(m_destOffset.m, field_160.m);
    const Locator loc = m_frame.GetLocatorWs();
    const __m128 shift = UnkQ_Rotate(loc.m_rot.m, rel);
    *pOut0 = _mm_sub_ps(pEdge0->m, shift);
    *pOut1 = _mm_sub_ps(pEdge1->m, shift);
    return true;
}

// @func 0x00893bf0
// INFERRED: copies the blocked flag into path node 0.
void TraversalActionPack::sub_0893bf0(bool blocked)
{
    if (m_pathNodeIds[0] == kInvalidNodeId)
        return;
    Unk_NavPathNode* pNode = GetNode(m_pathNodeIds[0]);
    pNode->m_flags = (pNode->m_flags & ~1) | blocked;
}

// @func 0x00893c70
// INFERRED: path node 0 cost: m_cost, + m_extraCost (0x891e90), + 10 when player-blocked,
// + the debug penalty g_15207a0 +0x90 when reserved; stored as a half float.
void TraversalActionPack::sub_0893c70()
{
    if (m_pathNodeIds[0] == kInvalidNodeId)
        return;
    float cost = m_cost;
    if (sub_0891e90())
        cost += m_extraCost;
    if (IsPlayerBlocked(this))
        cost += 10.0f;
    if (vf_a8())
        cost += *(const float*)(g_15207a0 + 0x90);
    GetNode(m_pathNodeIds[0])->m_halfSize = FloatToHalf(cost);
}

// @func 0x00893dc0
// Enable / disable (under the nav-mesh lock), for every registered pack of the mutex that is
// on a poly, else for this pack.
void TraversalActionPack::vf_c8(bool enable)
{
    volatile int64_t* pRw = NavMeshMgrRwWord();
    WriteLock(pRw);
    if (m_pMutex) {
        for (int64_t i = 0; i < m_pMutex->m_numRegistered; i++) {
            TraversalActionPack* pTap = RegisteredAp(m_pMutex, i);
            if (pTap && sub_08991d0(&pTap->m_hRegisteredPoly))
                ApplyEnable(pTap, enable);
        }
    } else {
        ApplyEnable(this, enable);
    }
    WriteUnlock(pRw);
}

// @func 0x00893fe0
// INFERRED: sets the path-node cost of every registered pack of the mutex, else of this pack.
void TraversalActionPack::sub_0893fe0(float cost)
{
    if (m_pMutex) {
        for (int64_t i = 0; i < m_pMutex->m_numRegistered; i++) {
            TraversalActionPack* pTap = RegisteredAp(m_pMutex, i);
            if (pTap) {
                pTap->m_cost = cost;
                pTap->sub_0893c70();
            }
        }
        return;
    }
    m_cost = cost;
    sub_0893c70();
}

// @func 0x00894080
void TraversalActionPack::vf_d0()
{
    Unk_ActionPack::vf_d0();
    sub_0893c70();
}

// @func 0x008940a0
void TraversalActionPack::vf_d8()
{
    Unk_ActionPack::vf_d8();
    sub_0893c70();
}

// @func 0x008940c0
// AdjustGameTime override.
void TraversalActionPack::vf_e0(const uint32_t* p)
{
    m_lastUseTick += *p;
}

// @func 0x008940d0
// INFERRED: re-register at a spawner: the spawn hook refills the description, the frame is
// rebuilt from the spawner, and the pack re-registers in the spawner's level.
void TraversalActionPack::vf_e8(EntitySpawner* pSpawner)
{
    Unk_TapSpawnInfo info;
    if (!g_167b4c8)
        return;
    if (!g_167b4c8(&info, pSpawner, m_bit17 ? m_mutexNameId : 0, field_19c))
        return;

    m_locSpawnerLs = info.m_loc;
    m_destOffset = info.field_30;
    field_160 = info.field_40;
    field_190 = info.field_50;
    m_mutexNameId = info.m_mutexNameId;
    field_198 = info.field_5c;
    field_19c = info.field_60;
    field_1a0 = info.field_64;
    field_1a1 = info.field_65;
    field_178 = info.field_68;
    m_cost = info.field_6c;
    m_extraCost = info.field_70;
    m_usageTime = info.m_usageTime;
    m_bit0 = info.m_flag0;
    m_bit2 = info.m_flag1;
    m_bit3 = info.m_flag2;
    m_bit4 = info.m_flag3;
    m_bit5 = info.m_flag4;
    m_bit6 = info.m_flag5;
    m_bit7 = info.m_flag6;
    m_bit8 = info.m_flag7;
    m_bit9 = info.m_flag8;
    m_bit10 = info.m_flag9;
    m_bit11 = info.m_flag10;
    m_bit13 = info.m_flag11;
    m_bit14 = info.m_flag12;
    m_bit17 = info.m_flag13;

    const Locator spawnerLoc = sub_0795d20(pSpawner);
    const Locator locWs(_mm_add_ps(UnkQ_Rotate(spawnerLoc.m_rot.m, m_locSpawnerLs.m_pos.m), spawnerLoc.m_pos.m),
                        UnkQ_Mul(spawnerLoc.m_rot.m, m_locSpawnerLs.m_rot.m));
    BoundFrame frame = sub_0796fb0(pSpawner);
    frame.SetLocatorWs(locWs);
    m_frame = frame;
    if (sub_0877980(this))
        vf_50();
    RegisterSelf(this, pSpawner->m_pLevel, 0);
}

// @func 0x008944a0
// INFERRED: available: usage timer run out, base availability, destination mesh below its
// occupancy limit, no live user while the mutex is owned and used, and the mutex agrees.
bool TraversalActionPack::vf_98(bool checkBlocked)
{
    if (!sub_0892470())
        return false;
    if (!Unk_ActionPack::vf_98(checkBlocked))
        return false;
    if (sub_0892400())
        return false;
    if (Unk_ProcessFromHandle(m_hUser.m_pRec, m_hUser.m_id) && sub_08926c0() > 0)
        return false;
    if (!m_pMutex)
        return true;
    return sub_0895990(m_pMutex, this);
}

// @func 0x00894610
// INFERRED: the process may use the pack: not a nav character, or one that is not an enemy of
// faction 0xcde4b742 (and, with bit 16, has byte +0x5f1 bit 0x10 clear).
bool TraversalActionPack::sub_0894610(Process* pProcess) const
{
    NdGameObject* pChar = sub_0866f70(pProcess);
    bool ok = true;
    if (pChar) {
        const uint8_t faction = pChar->field_178;
        const bool enemy = g_1645f10.sub_07ce550(faction, g_1645f10.sub_07ce710(0xcde4b742));
        if (m_bit16)
            ok = (NavCharByte5f1(pChar) & 0x10) == 0;
        if (enemy)
            ok = false;
    }
    return ok;
}

// @func 0x008946a0
// INFERRED: available to the process: when it already holds the reservation, free unless
// (allowed and) player-blocked, at the occupancy limit or disabled; otherwise vf_98.
bool TraversalActionPack::vf_a0(Process* pProcess)
{
    const bool allowed = sub_0894610(pProcess);
    if (!vf_b0(pProcess))
        return vf_98(allowed);
    const bool blocked = allowed && IsPlayerBlocked(this);
    if (sub_0892400())
        return false;
    if (m_disabled)
        return false;
    return !blocked;
}

// @func 0x008947d0
// INFERRED: reserve for the process when available, the mutex is taken and the base reserves;
// then the node cost is refreshed.
bool TraversalActionPack::sub_08947d0(Process* pProcess)
{
    const bool allowed = sub_0894610(pProcess);
    if (!vf_98(allowed))
        return false;
    if (m_pMutex && !sub_08959f0(m_pMutex, this))
        return false;
    if (!Unk_ActionPack::vf_b8(pProcess))
        return false;
    sub_0893c70();
    return true;
}

// @func 0x008948b0
// Reserve: a full reservation clears the brief bit and blocks path node 0.
bool TraversalActionPack::vf_b8(Process* pProcess)
{
    const bool reserved = sub_08947d0(pProcess);
    if (reserved) {
        m_briefReserved = 0;
        if (m_pathNodeIds[0] != kInvalidNodeId)
            GetNode(m_pathNodeIds[0])->m_flags |= 1;
    }
    return reserved;
}

// @func 0x00894940
// INFERRED: no live process in m_hUser.
bool TraversalActionPack::sub_0894940() const
{
    return Unk_ProcessFromHandle(m_hUser.m_pRec, m_hUser.m_id) == NULL;
}

// @func 0x008949c0
// INFERRED: brief reservation.
void TraversalActionPack::sub_08949c0(Process* pProcess)
{
    if (sub_08947d0(pProcess))
        m_briefReserved = 1;
}

// @func 0x008949e0
// INFERRED: briefly reserved.
bool TraversalActionPack::sub_08949e0()
{
    if (!m_briefReserved)
        return false;
    return vf_a8();
}

// @func 0x00894a00
// Release: unblock path node 0, then the base.
void TraversalActionPack::vf_c0(Process* pProcess)
{
    if (m_pathNodeIds[0] != kInvalidNodeId)
        GetNode(m_pathNodeIds[0])->m_flags &= ~1;
    Unk_ActionPack::vf_c0(pProcess);
}

// @func 0x00894a90
// INFERRED: marks the pack used now (starts the usage timer).
void TraversalActionPack::sub_0894a90()
{
    m_lastUseTick = FrameTick();
}

// @func 0x00894ab0
void* TraversalActionPack::vf_40() const
{
    return field_1b8;
}

// @func 0x00894ac0
void TraversalActionPack::vf_48(void* p)
{
    field_1b8 = p;
}

// @func 0x00894ad0
Locator TraversalActionPack::vf_68()
{
    return m_locSpawnerLs;
}

// Reconstruction by player8.
#include "unk/player-tu0891-extra.h"

#include "unk/ai-controller.h"
#include "unk/msg.h"

bool sub_08aa700(int32_t index, uint32_t mask);
Process* sub_0a759e0(StringIdSelection*);

namespace {
__m128 TapVertex(const Unk_FeatureFloat3& p)
{
    auto f = reinterpret_cast<const float*>(&p);
    return _mm_setr_ps(f[0],f[1],f[2],f[1]);
}

__m128 TapNearest(const Unk_FeatureEdge& edge, __m128 p, float epsilon)
{
    __m128 a = TapVertex(edge.m_vert0);
    __m128 line = _mm_sub_ps(TapVertex(edge.m_vert1),a);
    float n = UnkV_Dot3(line,line)[0];
    if (n < epsilon) return a;
    float t = UnkV_Dot3(_mm_sub_ps(p,a),line)[0]/n;
    return _mm_add_ps(a,_mm_mul_ps(line,_mm_set1_ps(t < 0 ? 0 : t > 1 ? 1 : t)));
}

__m128 TapDest(TraversalActionPack* pack)
{
    __m128 up = UnkQ_Rotate(pack->m_destFrame.GetParentSpace()->m_rot.m,_mm_setr_ps(0,1,0,0));
    Locator loc = pack->m_destFrame.GetLocatorWs();
    return _mm_add_ps(_mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,pack->m_destOffset.m)),
                      _mm_mul_ps(up,_mm_set1_ps(pack->m_height)));
}

bool TapTest(Character* who, const Unk_Vec4& point)
{
    // At 0x892199 and 0x8922b0 RSI points to the sample, missing from the base prototype.
    typedef bool (*Test)(Character*,const Unk_Vec4&);
    return (*(Test**)who)[0x870/8](who,point);
}
}

// @func 0x0008906a0
void sub_08906a0(TraversalActionPack* pack)
{
    // FixToCollision. Work from the lower endpoint, then adjust the two
    // directed traversal packs together so their heights remain opposites.
    if (!(pack->m_bit3 || pack->m_bit4 || pack->m_bit5)) {
        pack->m_bit15 = 1;
        return;
    }
    auto pair = static_cast<TraversalActionPack*>(pack->field_1b8);
    bool ascending = sub_0899d50(pack).m[1] < TapDest(pack)[1];
    auto up = ascending ? pack : pair;
    auto down = ascending ? pair : pack;
    const Unk_FeatureEdge* edge = nullptr;
    Unk_Vec4 top, bottom;
    if (up) {
        bool valid = sub_0891170(up);
        top = up->sub_0891390().GetLocatorWs().m_pos;
        bottom = sub_0899d50(up);
        if (!valid) return;
        if (up->m_edge.sub_06ecd90(_mm_setr_ps(0,1,0,0),_mm_set1_ps(0.707f)))
            edge = up->m_edge.m_pSrcEdge;
    } else {
        RECON_ASSERT(down,"pDownTap",TAP_FILE,"FixToCollision",0xfa);
        top = down->m_frame.GetLocatorWs().m_pos;
        bottom = TapDest(down);
        __m128 forward = UnkQ_Rotate(down->m_frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
        auto ref = sub_0891450(top,forward);
        if (!ref.sub_06ecd90(_mm_setr_ps(0,1,0,0),_mm_set1_ps(0.707f))) return;
        edge = ref.m_pSrcEdge;
        down->m_edge = Unk_FeatureEdgeRef(ref.m_handle.ToBody(),edge);
    }
    RECON_ASSERT(edge,"pTopEdge",TAP_FILE,"FixToCollision",0x10b);
    if (!edge) return;
    alignas(16) uint8_t storage[0xd0];
    auto job = reinterpret_cast<Unk_CastJob*>(storage);
    sub_0935bc0(job);
    Unk_ProbeFilter28 filter = {0x10001a};
    __m128 half = _mm_setr_ps(0,0.5f,0,0);
    Unk_Vec4 from = _mm_add_ps(bottom.m,half), to = _mm_sub_ps(bottom.m,half);
    sub_0936c50(job,&from,&to,&filter,0);
    Unk_Vec4 ledge = TapNearest(*edge,top.m,__FLT_MIN__);
    if (sub_0936e10(job).m[0] < 0.f) {
        sub_0935fc0(job);
    } else {
        Unk_Vec4 hit = sub_0936a50(job,0,0);
        float height = ledge.m[1] - hit.m[1];
        sub_0935fc0(job);
        if (height < 0.25f) {
            pack->m_bit15 = 1;
        } else {
            if (up) {
                BoundFrame frame(up->m_frame);
                Unk_Vec4 pos = frame.GetLocatorWs().m_pos;
                pos.m[1] = hit.m[1];
                frame.sub_0a7c000(pos);
                up->m_frame = frame;
                up->m_destFrame = frame;
                up->m_destOffset.m[1] = height;
                up->m_bit15 = 1;
            }
            if (down) {
                BoundFrame frame(down->m_frame);
                frame.sub_0a7c000(ledge);
                down->m_frame = frame;
                down->m_destFrame = frame;
                down->m_destOffset.m[1] = -height;
                down->m_bit15 = 1;
            }
        }
    }
    sub_0927c10(job);
}

// @func 0x000891170
bool sub_0891170(TraversalActionPack* pack)
{
    auto spawner = sub_08789d0(pack);
    Locator loc = spawner && pack->m_locSpawnerLs.m_pos.m[1] < -0.1f
        ? sub_0796fb0(spawner).GetLocatorWs() : pack->sub_0891390().GetLocatorWs();
    __m128 forward = UnkQ_Rotate(pack->m_frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto edge = sub_0891450(loc.m_pos,forward);
    pack->m_edge = Unk_FeatureEdgeRef(edge.m_handle.ToBody(),edge.m_pSrcEdge);
    return pack->m_edge.sub_06ecd90(_mm_setr_ps(0,1,0,0),_mm_set1_ps(0.707f));
}

// @func 0x000891450
Unk_FeatureEdgeRef sub_0891450(const Unk_Vec4& point, const Unk_Vec4& forward)
{
    ScopedTempAllocator tmp("",0,"");
    struct Hit { Unk_FeatureEdgeRef edge; uint8_t rest[24]; };
    struct Results { uint32_t count, capacity; Hit* hits; };
    Results list = {0,512,static_cast<Hit*>(::operator new(512*sizeof(Hit)))};
    Unk_Vec4 up = _mm_setr_ps(0,1,0,0);
    int count = sub_0924dc0(&point,&list.count,nullptr,&up,1.2f,0.5f);
    float best = __FLT_MAX__;
    int found = -1;
    for (int i=0; i<count; ++i) {
        auto& ref = list.hits[i].edge;
        auto edge = ref.m_pSrcEdge;
        if (!edge) continue;
        __m128 line = _mm_sub_ps(TapVertex(edge->m_vert1),TapVertex(edge->m_vert0));
        ref.sub_06eb560();
        __m128 delta = _mm_sub_ps(point.m,TapNearest(*ref.m_pSrcEdge,point.m,__FLT_EPSILON__));
        float distance = UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
        if (distance > 0.5f) continue;
        __m128 n = UnkV_Dot3(line,line);
        __m128 dir = n[0] > 1e-30f ? _mm_mul_ps(line,UnkV_RsqrtNR(n)) : _mm_setzero_ps();
        if (__builtin_fabsf(UnkV_Dot3(dir,forward.m)[0]) > 0.25f) continue;
        if (distance < best) {
            found = i;
            best = distance;
        }
    }
    return found >= 0 ? list.hits[found].edge : Unk_FeatureEdgeRef(nullptr,nullptr);
}

// @func 0x000891e90
bool TraversalActionPack::sub_0891e90()
{
    auto who = static_cast<Character*>(sub_07be670(g_1524a70.field_00->vf_60(0)));
    if (!who) return false;
    __m128 half = _mm_set1_ps(0.5f);
    if (!(m_bit3 || m_bit4 || m_bit5 || m_bit6 || m_bit7 || m_bit8 || m_bit9 || m_bit10 || m_bit11))
        return TapTest(who,sub_0878740(this,half));
    __m128 start = m_frame.m_loc.m_pos.m;
    __m128 end = sub_0891390().m_loc.m_pos.m;
    if (!(m_bit9 || m_bit10 || m_bit11))
        return TapTest(who,_mm_mul_ps(_mm_add_ps(start,end),half));
    __m128 rot = m_frame.m_loc.m_rot.m;
    __m128 forward = UnkQ_Rotate(rot,_mm_setr_ps(0,0,1,0));
    __m128 up = UnkQ_Rotate(rot,_mm_setr_ps(0,1,0,0));
    __m128 span = _mm_mul_ps(forward,UnkV_Dot3(_mm_sub_ps(end,start),forward));
    __m128 a = _mm_add_ps(m_bit9 ? _mm_sub_ps(end,span) : start,_mm_mul_ps(up,_mm_set1_ps(field_178)));
    __m128 b = _mm_add_ps(a,span);
    __m128 dir = _mm_blend_ps(_mm_sub_ps(a,b),_mm_setzero_ps(),10);
    __m128 margin = _mm_mul_ps(_mm_mul_ps(dir,UnkV_RsqrtNR(UnkV_Dot3(dir,dir))),_mm_set1_ps(0.25f));
    return TapTest(who,_mm_add_ps(_mm_mul_ps(_mm_add_ps(start,a),half),margin)) ||
           TapTest(who,_mm_sub_ps(_mm_mul_ps(_mm_add_ps(end,b),half),margin));
}

// @func 0x0008924b0
Unk_Vec4 sub_08924b0(TraversalActionPack* pack)
{
    bool invalid = !sub_08991d0(&pack->m_hDestPoly) ||
        sub_08991d0(&pack->m_hDestPoly) == sub_08991d0(&pack->m_hRegisteredPoly) ||
        pack->m_pathNodeIds[0] == kInvalidNodeId || pack->m_pathNodeIds[1] == kInvalidNodeId;
    bool enabled = true, allowed = true;
    if (auto character = sub_0866f70(sub_0a759e0(sub_0a73e90()))) {
        if (auto ctrl = sub_08693c0(reinterpret_cast<Unk_NavCharacter*>(character))) {
            enabled = ctrl->field_2c & (1u << (pack->field_1a0 & 31));
            allowed = sub_08aa700(ctrl->field_30,pack->field_1a1);
        }
    }
    if (invalid) return _mm_setr_ps(1,0,0,1);
    if (!enabled) return _mm_setr_ps(0,0,0,1);
    if (pack->m_disabled) return _mm_setr_ps(.5f,.5f,.5f,1);
    if (IsPlayerBlocked(pack)) return _mm_setr_ps(1,1,0,1);
    if (pack->vf_a8()) return _mm_setr_ps(1,0,1,1);
    if (!pack->vf_98(true)) return _mm_setr_ps(1,.5f,0,1);
    return allowed ? _mm_setr_ps(0,1,0,1) : _mm_setr_ps(0,0,1,1);
}
