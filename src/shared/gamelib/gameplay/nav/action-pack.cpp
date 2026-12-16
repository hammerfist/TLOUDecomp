// shared/src/gamelib/gameplay/nav/action-pack.cpp (TU 882, 0x877690..0x878ad9, 39 functions).
// Reconstruction by o55-nav-6.  Path from the assert strings.
//
// The action-pack base class (Unk_ActionPack, unk/nav.h; vtable vt_14e5548, 31 slots): two
// constructors, the destructor (logout from the manager g_167b580, unregister from the poly,
// return a level-pool cover pack), the registration on a nav poly (lookup through the level,
// then three clearance moves on the mesh), the reserving-process handle at +0x80, the status
// bits at +0xb4, and the world / parent-space positions of the pack.  AdjustGameTime
// (0x878aa0) is an inline virtual of action-pack.h emitted here.
//
// Names with image evidence (assert function names): RegisterSelfToNavPoly, RegisterSelf,
// CanRegisterSelf, TryRegisterSelf, FindActionPackNavMesh (inlined), AdjustGameTime; the
// type names kCoverActionPack.. from the type-name switch.  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/game-object.h"   // sub_07dc010, NdGameObject, g_1645f10
#include "unk/level.h"         // Level, EntitySpawner, sub_0799390, sub_0799b60, sub_079d520, sub_0796fb0
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/nav.h"
#include "unk/process.h"       // Process, Unk_ProcessFromHandle
#include "unk/simd-vec.h"

#define ACTION_PACK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/action-pack.cpp"
#define ACTION_PACK_H    ".\\gamelib/gameplay/nav/action-pack.h"

// Lock of RegisterSelfToNavPoly: a function-local static (guard 0x167b250, object 0x167b230)
// whose constructor releases the word and clears +0x10, like the heap locks of unk/memory.h.
struct Unk_ApRegisterLock
{
    Unk_SpinLock m_lock;
    Unk_ApRegisterLock()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }
};

// Type-name buffer of vf_30 (bss 0x167b130; the lock follows at 0x167b230).  INFERRED size.
static char g_167b130[0x100];

// 'm_hRegisteredNavPoly.IsNull()': the whole 8-byte id is compared with 0.  INFERRED helper.
static inline bool IsNullHandle(const NavPolyHandle& h)
{
    uint64_t v;
    __builtin_memcpy(&v, &h, sizeof(v));
    return v == 0;
}

// (bits & 0x12) == 2: bit 1 set and bit 4 clear.  INFERRED helper.
static inline bool IsPlayerBlocked(const Unk_ActionPack* pAp)
{
    return pAp->field_b4_1 && !pAp->field_b4_4;
}

// @func 0x00877690
Unk_ApRegisterParams::Unk_ApRegisterParams()
    : pLevel(NULL), m_bindSpawnerId(0), field_0c(0), field_0d(0), m_radius(0.25f), m_yThreshold(1.5f),
      m_offset(_mm_setzero_ps()), field_30(_mm_setzero_ps())
{
}

// @func 0x008776c0 sym=_ZN14Unk_ActionPackC2Ej
Unk_ActionPack::Unk_ActionPack(uint32_t type)
    : m_type(type), m_mgrId(0xffffffff), m_offset(_mm_setzero_ps()), m_frame(), m_hRegisteredPoly(NULL)
{
    // UNRESOLVED: the image stores the reserver handle (+0x80) before constructing the poly
    // handle, and clears +0x98..+0xb3 as one block (two overlapping 16-byte stores, as for a
    // value-initialised member group); written here as body statements.
    m_hReserver.m_pRec = NULL;
    m_hReserver.m_id = 0;
    __builtin_memset(&m_pNextRegistered, 0, offsetof(Unk_ActionPack, field_b0) + 4 - offsetof(Unk_ActionPack, m_pNextRegistered));
    m_disabled = 0;
    field_b4_1 = 0;
    field_b4_2 = 0;
    field_b4_3 = 0;
    field_b4_4 = 0;
}

// @func 0x00877740 sym=_ZN14Unk_ActionPackC2EjRK8Unk_Vec4RK10BoundFrameP5Levelj
Unk_ActionPack::Unk_ActionPack(uint32_t type, const Unk_Vec4& offset, const BoundFrame& frame, Level* pLevel,
                               uint32_t spawnerId)
    : m_type(type), m_mgrId(0xffffffff), m_offset(offset), m_frame(frame), m_hRegisteredPoly(NULL)
{
    m_hReserver.m_pRec = NULL;   // UNRESOLVED order, as in the first constructor
    m_hReserver.m_id = 0;
    __builtin_memset(&m_pNextRegistered, 0, offsetof(Unk_ActionPack, field_b0) + 4 - offsetof(Unk_ActionPack, m_pNextRegistered));
    m_pLevel = pLevel;
    field_b0 = spawnerId;
    m_disabled = 0;
    field_b4_1 = 0;
    field_b4_2 = 0;
    field_b4_3 = 0;
    field_b4_4 = 0;
    LoginActionPack(&g_167b580, this);
}

// @func 0x008777e0 sym=_ZN14Unk_ActionPackD2Ev
// @func 0x00877870 sym=_ZN14Unk_ActionPackD0Ev
// The body is vf_10, inlined.
Unk_ActionPack::~Unk_ActionPack()
{
    Unk_ActionPack::vf_10();
}

// @func 0x00877900
// INFERRED: logout: unregister when the manager still maps the id to this pack, log out of
// the manager, and give a level-pool cover pack back to the level.
void Unk_ActionPack::vf_10()
{
    if (sub_0877980(this))
        vf_50();
    if (m_mgrId != 0xffffffff)
        sub_0895ff0(&g_167b580, this);
    if (field_b4_2 && m_pLevel && m_type == kCoverActionPack) {
        Level* pLevel = m_pLevel;
        m_pLevel = NULL;
        sub_0799b60(pLevel, (I32)(intptr_t)this);   // the pointer is passed as a 32-bit value (callee signature)
    }
}

// @func 0x00877980
// INFERRED: the manager maps m_mgrId back to this pack.
bool sub_0877980(const Unk_ActionPack* pAp)
{
    return sub_0896250(&g_167b580, pAp->m_mgrId) == pAp;
}

// @func 0x008779b0
// String id of the type (a switch compiled to a table; the hashed names are UNRESOLVED).
uint32_t Unk_ActionPack::vf_28() const
{
    switch (m_type) {
    case kCoverActionPack:       return 0x4ba31477;
    case kTraversalActionPack:   return 0x049e4d1d;
    case kCinematicActionPack:   return 0x1c1fc2f8;
    case kTurretActionPack:      return 0xab3bafeb;
    case kPerchActionPack:       return 0xd7b90223;
    case kInvestigateActionPack: return 0x4f7a55f7;
    case kExitActionPack:        return 0x0f17aea1;
    default:                     return 0xfa6c3b52;
    }
}

// @func 0x008779d0
// "<type name without its first character>@0x<this>" in a static buffer.
const char* Unk_ActionPack::vf_30() const
{
    const char* pName;
    switch (m_type) {
    case kCoverActionPack:       pName = "kCoverActionPack"; break;
    case kTraversalActionPack:   pName = "kTraversalActionPack"; break;
    case kCinematicActionPack:   pName = "kCinematicActionPack"; break;
    case kTurretActionPack:      pName = "kTurretActionPack"; break;
    case kPerchActionPack:       pName = "kPerchActionPack"; break;
    case kInvestigateActionPack: pName = "kInvestigateActionPack"; break;
    case kExitActionPack:        pName = "kExitActionPack"; break;
    default:                     pName = "???"; break;
    }
    if (*pName)
        pName++;
    strncpy(g_167b130, pName, 0xf6);
    char buf[16];   // INFERRED size (0x18-byte frame slot)
    sprintf(buf, "@0x%08x", this);
    strcat(g_167b130, buf);
    return g_167b130;
}

// @func 0x00877a60
const char* Unk_ActionPack::vf_38() const
{
    if (m_disabled)
        return "disabled";
    if (IsPlayerBlocked(this))
        return "player-blocked";
    Unk_ActionPack* self = const_cast<Unk_ActionPack*>(this);
    if (self->vf_a8())
        return "reserved";
    return self->vf_98(true) ? "free" : "used";
}

// @func 0x00877ae0
// INFERRED: reset: enable, clear bit 4, and clear bit 1 through vf_d8 when set.
void Unk_ActionPack::vf_18()
{
    vf_c8(true);
    field_b4_4 = 0;
    if (field_b4_1)
        vf_d8();
}

// @func 0x00877b30
// Unregister: manager logout callback, unlink from the registered poly, null handle.
void Unk_ActionPack::vf_50()
{
    sub_0896190(&g_167b580, this);
    if (Unk_NavPoly* pPoly = sub_08991d0(&m_hRegisteredPoly))
        sub_0883fe0(pPoly, this);
    __builtin_memset(&m_hRegisteredPoly, 0, sizeof(m_hRegisteredPoly));
}

// @func 0x00877b80
// Name: RegisterSelfToNavPoly [string-evidence: assert function name].  Always true.
bool Unk_ActionPack::RegisterSelfToNavPoly(Unk_NavPoly* pPoly)
{
    static Unk_ApRegisterLock s_lock;
    Unk_SpinLockAcquire(&s_lock.m_lock.m_word);
    RECON_ASSERT(IsNullHandle(m_hRegisteredPoly), "m_hRegisteredNavPoly.IsNull()", ACTION_PACK_FILE,
                 "RegisterSelfToNavPoly", 0xb8);
    RECON_ASSERT(pPoly, "pPoly", ACTION_PACK_FILE, "RegisterSelfToNavPoly", 0xb9);
    ValidateRegisteredActionPacks(pPoly);
    RegisterActionPack(pPoly, this);
    m_hRegisteredPoly = NavPolyHandle(pPoly);
    sub_08960d0(&g_167b580, this);
    ValidateRegisteredActionPacks(pPoly);
    Unk_SpinLockRelease(&s_lock.m_lock.m_word);
    return true;
}

// Name: FindActionPackNavMesh [string-evidence: assert function name, inlined into 0x877cf0
// and 0x877de0].  INFERRED parameter list.
static inline void FindActionPackNavMesh(Level* pLevel, Unk_FindNavMeshParams* pParams)
{
    RECON_ASSERT(pLevel, "pLevel", ACTION_PACK_FILE, "FindActionPackNavMesh", 0xcc);
    sub_0799390(pLevel, pParams);
}

// @func 0x00877cf0
// Name: RegisterSelf [string-evidence: assert function name].  Registers on the poly found
// under the pack's world position (1.5 vertical tolerance).
bool RegisterSelf(Unk_ActionPack* pAp, Level* pLevel, uint32_t bindSpawnerId)
{
    RECON_ASSERT(pLevel, "pLevel", ACTION_PACK_FILE, "RegisterSelf", 0xdf);
    Unk_FindNavMeshParams params;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
    params.m_pos = sub_0899d50(pAp);
    params.m_radius = 0.0f;
    params.m_yThreshold = 1.5f;
    params.m_bindSpawnerId = bindSpawnerId;
    FindActionPackNavMesh(pLevel, &params);
    if (!params.m_pPoly)
        return false;
    pAp->RegisterSelfToNavPoly(params.m_pPoly);
    return true;
}

// @func 0x00877de0
// Name: CanRegisterSelf [string-evidence: assert function name].  Finds the poly under the
// frame point params.m_offset; then the mesh must leave params.m_radius of room to both sides
// and behind (XZ forward of the frame relative to the mesh).  *ppPoly is the poly on success.
bool CanRegisterSelf(const Unk_ApRegisterParams& params, BoundFrame* pFrame, Unk_NavPoly** ppPoly)
{
    RECON_ASSERT(params.pLevel, "params.pLevel", ACTION_PACK_FILE, "CanRegisterSelf", 0xfa);
    *ppPoly = NULL;
    const Locator loc = pFrame->GetLocatorWs();

    Unk_FindNavMeshParams find;
    find.field_1c = 0;
    find.m_pPoly = NULL;
    find.m_pMesh = NULL;
    find.m_pos = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, params.m_offset.m), loc.m_pos.m);
    find.m_radius = 0.0f;
    find.m_yThreshold = params.m_yThreshold;
    find.m_bindSpawnerId = params.m_bindSpawnerId;
    FindActionPackNavMesh(params.pLevel, &find);
    if (!find.m_pPoly)
        return false;

    const __m128 radius = _mm_set1_ps(params.m_radius);
    const Unk_NavMesh* pMesh = find.m_pMesh;
    const __m128 zero = _mm_setzero_ps();

    Unk_NavMeshMove move;
    move.m_start = zero;
    move.m_move = zero;
    move.m_pStartPoly = NULL;
    const __m128 meshRot = pMesh->m_locator.m_rot.m;
    move.m_start = UnkQ_InvRotate(meshRot, _mm_sub_ps(find.m_nearestPos.m, pMesh->m_locator.m_pos.m));

    // Forward (z) axis of the frame rotation relative to the mesh, flattened to XZ, normalised.
    const __m128 q = UnkQ_Mul(UnkQ_Conj(meshRot), loc.m_rot.m);
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(zero, _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    fwd = _mm_blend_ps(fwd, zero, 0xa);
    fwd = _mm_mul_ps(fwd, UnkV_RsqrtNR(UnkV_Dot3(fwd, fwd)));
    const __m128 f0011 = _mm_permute_ps(fwd, 0x54);

    // (f.z, 0, -f.x, 0) * radius
    move.m_move = _mm_mul_ps(radius,
                             _mm_unpackhi_ps(_mm_blend_ps(fwd, _mm_sub_ps(zero, UnkV_Splat0(fwd)), 8), f0011));
    move.m_pStartPoly = find.m_pPoly;
    sub_089d550(pMesh, &move);
    if (move.m_hit)
        return false;

    // (-f.z, 0, f.x, 0) * radius
    __m128 t = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(_mm_sub_ps(zero, UnkV_Splat2(fwd))), _mm_castps_pd(fwd), 1));
    move.m_move = _mm_mul_ps(_mm_unpackhi_ps(_mm_permute_ps(t, 0x34), f0011), radius);
    sub_089d550(pMesh, &move);
    if (move.m_hit)
        return false;

    // -f * radius
    move.m_move = _mm_mul_ps(_mm_sub_ps(zero, radius), fwd);
    sub_089d550(pMesh, &move);
    if (move.m_hit)
        return false;

    *ppPoly = find.m_pPoly;
    return true;
}

// @func 0x008781f0
// Name: TryRegisterSelf [string-evidence: assert function name].  Also true when the
// registration fails and params.field_0d is clear.
bool Unk_ActionPack::TryRegisterSelf(const Unk_ApRegisterParams& params)
{
    RECON_ASSERT(params.pLevel, "params.pLevel", ACTION_PACK_FILE, "TryRegisterSelf", 0x14a);
    Unk_NavPoly* pPoly = NULL;
    if (!CanRegisterSelf(params, &m_frame, &pPoly))
        return false;
    return RegisterSelfToNavPoly(pPoly) || !params.field_0d;
}

// @func 0x00878280
void Unk_ActionPack::vf_d0()
{
    field_b4_1 = 1;
}

// @func 0x00878290
void Unk_ActionPack::vf_d8()
{
    field_b4_1 = 0;
}

// @func 0x008782a0
// The reserver handle still resolves (no access hooks).
bool Unk_ActionPack::vf_a8()
{
    if (!m_hReserver.m_pRec)
        return false;
    if (!m_hReserver.m_id)
        return false;
    const Process* p = m_hReserver.m_pRec->m_pProcess;
    if (!p)
        return false;
    return p->field_8c == m_hReserver.m_id;
}

// @func 0x008782e0
// The pack is reserved by pProcess (NULL: false).
bool Unk_ActionPack::vf_b0(const void* pProcess)
{
    if (!pProcess)
        return false;
    return Unk_ProcessFromHandle(m_hReserver.m_pRec, m_hReserver.m_id) == pProcess;
}

// @func 0x00878380
Process* sub_0878380(const Unk_ActionPack* pAp)
{
    return Unk_ProcessFromHandle(pAp->m_hReserver.m_pRec, pAp->m_hReserver.m_id);
}

// @func 0x00878410
// INFERRED: free for use: not reserved, not disabled, and (when checkBlocked) not player-blocked.
bool Unk_ActionPack::vf_98(bool checkBlocked)
{
    bool ok = true;
    if (checkBlocked)
        ok = !IsPlayerBlocked(this);
    if (vf_a8())
        return false;
    return !m_disabled && ok;
}

// @func 0x00878460
// INFERRED: usable by pProcess.  The player-blocked state matters unless the process is a
// game object whose faction is an enemy of faction 0xcde4b742 (sub_07ce550).
bool Unk_ActionPack::vf_a0(Process* pProcess)
{
    bool checkBlocked = true;
    if (const NdGameObject* pObj = sub_07dc010(pProcess)) {
        const U8 faction = pObj->field_178;   // faction index
        checkBlocked = !g_1645f10.sub_07ce550(faction, g_1645f10.sub_07ce710(0xcde4b742));
    }
    if (vf_b0(pProcess))
        return (!checkBlocked || !IsPlayerBlocked(this)) && !m_disabled;
    return vf_98(checkBlocked);
}

// @func 0x00878500
// INFERRED: reserve for pProcess when vf_a0 allows it.
bool Unk_ActionPack::vf_b8(Process* pProcess)
{
    if (!vf_a0(pProcess))
        return false;
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (pProcess) {
        pRec = pProcess->m_pHandle;
        id = pProcess->field_8c;
    }
    m_hReserver.m_pRec = pRec;
    m_hReserver.m_id = id;
    return true;
}

// @func 0x00878550
void Unk_ActionPack::vf_c0(Process*)
{
    m_hReserver.m_pRec = NULL;
    m_hReserver.m_id = 0;
}

// @func 0x00878570
void Unk_ActionPack::vf_c8(bool enable)
{
    m_disabled = !enable;
}

// @func 0x00878590
// INFERRED: take the spawner's frame, unregister when registered, register again in the
// spawner's level.
void Unk_ActionPack::vf_e8(EntitySpawner* pSpawner)
{
    BoundFrame frame = sub_0796fb0(pSpawner);
    m_frame = frame;
    if (sub_0877980(this))
        vf_50();
    RegisterSelf(this, pSpawner->m_pLevel, 0);
}

// @func 0x00878600
void Unk_ActionPack::vf_20()
{
}

// Frame-space point of the pack: m_offset, pushed along its own direction by `offset` and
// moved by vf_f0, except for traversal packs.  INFERRED helper (inlined twice).
static inline __m128 FramePoint(const Unk_ActionPack* pAp, const Unk_Vec4& offset)
{
    __m128 p = pAp->m_offset.m;
    if (pAp->m_type != Unk_ActionPack::kTraversalActionPack) {
        const __m128 dir = UnkV_NormalizeOr(p, UnkV_Dot3(p, p), _mm_setzero_ps());
        p = _mm_add_ps(p, _mm_mul_ps(dir, offset.m));
        p = _mm_add_ps(p, pAp->vf_f0().m);
    }
    return p;
}

// @func 0x00878610
// INFERRED: world position of the pack (FramePoint through the frame's world locator).
Unk_Vec4 sub_0878610(const Unk_ActionPack* pAp, const Unk_Vec4& offset)
{
    const Locator loc = const_cast<BoundFrame&>(pAp->m_frame).GetLocatorWs();
    const __m128 p = FramePoint(pAp, offset);
    return _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p), loc.m_pos.m);
}

// @func 0x00878740
Unk_Vec4 sub_0878740(const Unk_ActionPack* pAp, const Unk_Vec4& offset)
{
    const Unk_Vec4 extra = pAp->vf_f0();
    return sub_0899de0(pAp, offset, extra);
}

// @func 0x00878790
// INFERRED: a copy of m_frame moved to the FramePoint in world space.
BoundFrame sub_0878790(const Unk_ActionPack* pAp, const Unk_Vec4& offset)
{
    BoundFrame frame(pAp->m_frame);
    const __m128 p = FramePoint(pAp, offset);
    const __m128 v = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, p);
    const Unk_Vec4 posWs = _mm_add_ps(v, frame.GetLocatorWs().m_pos.m);
    frame.sub_0a7c000(posWs);
    return frame;
}

// @func 0x00878900
// INFERRED: m_offset + (0, 0.5, -0.25) through the frame's parent-space locator.
Unk_Vec4 Unk_ActionPack::vf_88() const
{
    const __m128 p = _mm_add_ps(m_offset.m, _mm_setr_ps(0.0f, 0.5f, -0.25f, 0.5f));
    return _mm_add_ps(UnkQ_Rotate(m_frame.m_loc.m_rot.m, p), m_frame.m_loc.m_pos.m);
}

// @func 0x00878980
Unk_Vec4 Unk_ActionPack::vf_70() const
{
    return m_frame.m_loc.m_pos;
}

// @func 0x00878990
Unk_Vec4 Unk_ActionPack::vf_78() const
{
    return m_frame.m_loc.m_pos;
}

// @func 0x008789a0
Unk_Vec4 Unk_ActionPack::vf_80() const
{
    return m_frame.m_loc.m_pos;
}

// @func 0x008789b0
// IsCorrupted ('!pAp->IsCorrupted()', nav-mesh.cpp): the magic of m_type is wrong.
bool sub_08789b0(const Unk_ActionPack* pAp)
{
    return (pAp->m_type & 0xffffff00) != (uint32_t)Unk_ActionPack::kCoverActionPack;
}

// @func 0x008789d0
// Spawner field_b0 of m_pLevel (NULL without level).
EntitySpawner* sub_08789d0(const Unk_ActionPack* pAp)
{
    if (!pAp->m_pLevel)
        return NULL;
    return sub_079d520(pAp->m_pLevel, pAp->field_b0);
}

// @func 0x008789f0
// INFERRED: process of the pack's spawner.
Process* sub_08789f0(const Unk_ActionPack* pAp)
{
    const EntitySpawner* pSpawner = sub_08789d0(pAp);
    if (!pSpawner)
        return NULL;
    return pSpawner->GetProcess();
}

// @func 0x00878aa0
// AdjustGameTime [string-evidence: assert function name, action-pack.h]: not supported.
void Unk_ActionPack::vf_e0(const uint32_t* p)
{
    (void)p;
    RECON_ASSERT_FAIL("false", ACTION_PACK_H, "AdjustGameTime", "", 0xb8);
}
