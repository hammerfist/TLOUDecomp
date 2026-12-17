// t1ps4/src/game/player/player-targeting.cpp (TU 483, 0x4b3b10..0x4b95fa, 60 functions).
// Reconstruction by play-9.  Path from the assert __FILE__ string in Init, SetupRay,
// GetOnScreenTargetPoints and GetAllTargets.
//
// The player's target manager (Unk_TargetManager, unk/game-player.h; placeholder name: the message
// in 0x4b5b70 calls it "User target manager") and the choice of the aiming profile.  There is one
// manager per screen (g_15e1f70[2]).  Each frame it
//   0x4b58f0  adds records for game objects with a targetable (0x4b50e0), casts one ray per valid
//             spot of the records whose turn it is, from the camera to the spot
//   0x4b44b0  reads the results: state of the record, its visible spots, its last position
//   0x4b8170  looks at the target under the reticle and sets the flags the HUD and the fire
//             controller read
// 0x4b5ee0 searches the best target for a melee / lock-on action [I].
//
// Vtable 0x14ba2d8 (3 slots): record filter, see the class.
//
// Names with evidence: Init, SetupRay, GetOnScreenTargetPoints, GetAllTargets (assert function
// names); m_inited, m_numRayTargets, kMaxRays, m_spots, numResults, maxResults, pTarget, pCurrent
// (assert texts).  Everything else is a placeholder; roles are [I].
#include <stddef.h>
#include <stdint.h>
#include <float.h>
#include <math.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/assert.h"
#include "unk/process.h"            // Process, Clock, events, Unk_TypeRecordIsA
#include "unk/game-object.h"        // Character, Unk_Targetable, g_1645f10, cast job
#include "unk/bound-frame.h"        // BoundFrame, Locator
#include "unk/simd-vec.h"
#include "unk/mat33.h"              // Unk_Vec3
#include "unk/feature.h"            // Unk_FeatureSeg, sub_08dc430
#include "unk/camera.h"             // sub_028c7d0, sub_074a020, sub_0748160, sub_028cd40
#include "unk/script.h"             // LookupPointer, sub_0bc4d50
#include "unk/msg.h"                // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/render.h"             // render cameras, listen mode, HUD, MsgSetThreadChannel
#include "unk/ndlib-util.h"         // sub_0bed100
#include "unk/ndlib-io.h"           // g_179f820
#include "unk/ndphys.h"             // ray-cast job
#include "unk/joint-modifiers.h"    // sub_0a74fc0
#include "unk/state-script.h"       // g_1642b90, sub_0776d40
#include "unk/startup.h"            // PushAllocator, g_156a480, g_1524a70
#include "unk/game-ai.h"            // GetPlayer, type records
#include "unk/game-interactable.h"  // g_15198f8
#include "unk/game-net.h"           // sub_03f4800, g_15ff120, g_15c2aa0
#include "unk/game-weapon.h"        // ProcessWeaponBase
#include "unk/gamelib-tasks.h"      // g_164a9c8
#include "unk/gamelib-player.h"     // Unk_NdPlayerCollision
#include "unk/game-player.h"

#define PLAYER_TARGETING_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-targeting.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

enum
{
    kMaxTargets = 0x80,    // INFERRED name, value [V 0x4b5180]
    kMaxRays    = 0x800,   // [N] value [V 0x4b5886]
    kMaxPoints  = 0x200    // INFERRED name, value [V 0x4b544e]
};

// Aiming profile: an entry of the script list 0xfb83c5df, copied as a whole.
struct Unk_AimProfile   // 0x168 bytes [V]
{
    U64             m_00;      // +0x00 [V]
    StringId32      m_id;      // +0x08 [V]
    U32             m_0c;      // +0x0c [V]
    Unk_AimProfile* m_pNext;   // +0x10 [V]
    U8              pad_18[0x154 - 0x18];
    float           m_154;     // +0x154 [V] vertical angle for sub_04ba5c0
    float           m_158;     // +0x158 [V] second vertical angle
    U8              pad_15c[0xc];
};
static_assert(sizeof(Unk_AimProfile) == 0x168, "layout");

// A 32-bit value cleared by the static initialiser and not used by any function of this TU.
static U32            g_15e1c50 = 0;                                  // 0x15e1c50
static Unk_AimProfile g_15e1c60[2];                                   // 0x15e1c60
Unk_AimProfile*       g_1520240[2] = { &g_15e1c60[0], &g_15e1c60[1] };   // .data
bool                  g_1520250 = true;                               // .data
static Unk_Vec4       g_15e1f60 = Unk_Vec4(_mm_setzero_ps());         // 0x15e1f60 last camera position

// Inlined in the static initialiser 0x4b9420.
inline Unk_TargetManager::Unk_TargetManager()
{
    m_18.m_pRec = NULL;
    m_18.m_id = 0;
    m_28 = 0;
    m_30.m_pRec = NULL;
    m_30.m_id = 0;
    sub_0935bc0((Unk_CastJob*)m_job);
    m_inited = false;
    for (U32 i = 0; i < kMaxPoints; ++i) {
        m_pointTarget[i].m_pRec = NULL;
        m_pointTarget[i].m_id = 0;
    }
    m_434c = 0;
    m_4360.m_pRec = NULL;
    m_4360.m_id = 0;
    m_4370 = false;
    m_4371 = false;
    m_4378.m_pRec = NULL;
    m_4378.m_id = 0;
    m_4388 = 0;
    m_438c = 0;
    m_4394 = 0;
    m_4398 = 0;
}

inline Unk_TargetManager::~Unk_TargetManager()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x004b9420 sym=_GLOBAL__sub_I_player_targeting.cpp
// Static initialiser: the zero stores above and the two managers.
// @func 0x004b4080 sym=__cxx_global_array_dtor
// Array destructor of the two managers (registered with __cxa_atexit).
Unk_TargetManager g_15e1f70[2];   // 0x15e1f70

// Record filter (placeholder, named after its vtable).  Two static objects, one per player.
class Unk_14ba2d8
{
public:
    virtual ~Unk_14ba2d8();                                  // +0x00 0x4b4000, +0x08 0x4b9400
    virtual bool vf_10(const Unk_TargetRecord* pRecord);     // +0x10 0x4b9410
};

// --- INFERRED inline helpers -----------------------------------------------------------------

// Field of the aiming settings of a player (0x50 bytes each, in-game-player-aim-settings.cpp).
#define AIM_SETTING(T, player, off) (*(T*)(g_15ea780 + (I64)(player) * 0x50 + (off)))

static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}

static inline float Dist(__m128 a, __m128 b)
{
    const __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

static inline float Dot3f(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(a, b))); }

static inline const Unk_Vec4& CameraPos(const void* pCam) { return UNK_AT(const Unk_Vec4, pCam, 0x230); }

static inline bool HasHeadAndBody(const Unk_Targetable* pTarget)   // spots 1 and 2 valid
{
    return (pTarget->m_validMask & 6) == 6;
}

// Segment between two screen positions.
static inline Unk_FeatureSeg ScreenSeg(float x0, float y0, float x1, float y1)
{
    Unk_FeatureSeg seg;
    seg.m_p0.x = x0;
    seg.m_p0.y = y0;
    seg.m_p0.z = 0.0f;
    seg.m_p1.x = x1;
    seg.m_p1.y = y1;
    seg.m_p1.z = 0.0f;
    return seg;
}

static inline float Lane0(const Unk_Vec4& v) { return _mm_cvtss_f32(v.m); }
static inline float Lane1(const Unk_Vec4& v) { return _mm_cvtss_f32(_mm_movehdup_ps(v.m)); }

// Z axis of a rotation quaternion (x, y, z, w), as inlined (same sequence as player-flame.cpp).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Record of a targetable; stops at the first invalid record.  Inlined in 0x4b40b0, 0x4b5e10 and
// 0x4b5ee0; the search of 0x4b4140 with its flag false.
static inline const Unk_TargetRecord* FindValidRecord(const Unk_TargetManager* pMgr, const Unk_Targetable* pTarget)
{
    for (I32 i = 0; i < pMgr->m_count; ++i) {
        const Unk_TargetRecord* pRecord = &pMgr->m_pRecords[i];
        if (!(pRecord->m_flags & 2))
            return NULL;
        if (sub_07b0890(&pRecord->m_hTarget) == pTarget)
            return pRecord;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------

// @func 0x004b3b10
// Entry `id` of the aiming profile list of the difficulty; in network games of the network list.
const Unk_AimProfile* sub_04b3b10(StringId32 id)
{
    StringId32 listId = 0xea55f1f2;
    StringId32 netListId = 0x8f6439c2;
    switch (g_15198f8.sub_00727f0()) {
    case 0:
        listId = 0xe0006bbc;
        netListId = 0xc19505ab;
        break;
    case 1:
        listId = UNK_AT(const I32, g_156a488, 0x2eb8) != 0 ? 0x75ec9082 : 0x0a3230ca;
        netListId = 0xee37e473;
        break;
    case 2:
        break;
    case 3:
        listId = 0x4c49bab7;
        netListId = 0xa84c6e0e;
        break;
    case 4:
        listId = 0xa67be1c1;
        netListId = 0x87ee8fd6;
        break;
    case 5:
        listId = 0xffea153b;
        netListId = 0x9adbdd0b;
        break;
    }

    const Unk_AimProfile* pProfile = NULL;
    if (g_15dee08[0x32]) {
        pProfile = (const Unk_AimProfile*)sub_0bc4d50(netListId, 0xfb83c5df, NULL);
        if (!pProfile)
            sub_0776d40(&g_1642b90, "ERROR: aiming profile list '%s' not found!  Attempting to load non net version...\n", "");
    }
    if (!pProfile) {
        pProfile = (const Unk_AimProfile*)sub_0bc4d50(listId, 0xfb83c5df, NULL);
        if (!pProfile) {
            sub_0776d40(&g_1642b90, "ERROR: aiming profile list '%s' not found!  Attempting to load default list...\n", "");
            pProfile = (const Unk_AimProfile*)LookupPointerInModule(0xea55f1f2, 0xfb83c5df);
        }
    }
    while (pProfile && pProfile->m_id != id)
        pProfile = pProfile->m_pNext;
    return pProfile;
}

// @func 0x004b3c40
bool sub_04b3c40(int32_t screen)
{
    const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158a9b0;
    CameraControl* pCamera = sub_028c7d0(screen, &pConfig);
    return pCamera ? UNK_VCALL(bool, pCamera, 0x1f0)(pCamera) : false;
}

// @func 0x004b3c80
// Choose the aiming profile of a player: the weapon's (+0x188, or +0x18c while 0x4b3c40 holds),
// unless the player answers event 0xf8a92fa7 with another one.
void sub_04b3c80(uint32_t player)
{
    Character* pPlayer = GetPlayer(player);
    StringId32 id = 0xf19e22dc;
    if (pPlayer) {
        const void* pGun = sub_04a1310(pPlayer);
        if (pGun) {
            id = UNK_AT(const StringId32, pGun, 0x188);
            if (UNK_AT(const StringId32, pGun, 0x18c) != 0 && sub_04b3c40(player))
                id = UNK_AT(const StringId32, pGun, 0x18c);
        }
    }

    const Unk_ProcessHandle hPlayer = HandleOf(pPlayer);
    Unk_BoxedValue v0 = {}, v1 = {}, v2 = {}, v3 = {};
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, NULL, 0, 0xf8a92fa7, hPlayer.m_pRec, hPlayer.m_id, &v0, &v1, &v2, &v3);
    if (ret.m_type != 0)
        id = sub_0bed100(Unk_AsBoxed(&ret), 0);

    const Unk_AimProfile* pProfile = sub_04b3b10(id);
    if (!pProfile) {
        sub_0776d40(&g_1642b90, "ERROR: aiming profile '%s' not found!  Attempting to load default or net...\n", "");
        pProfile = sub_04b3b10(0xf19e22dc);   // not tested for NULL [V 0x4b3dd0]
    }
    g_15e1c60[player] = *pProfile;

    if (pPlayer) {
        float scale = 1.0f;
        if (sub_0a7f180(pPlayer, 0x06074763) || sub_0a7f180(pPlayer, 0xc071784c)) {
            void* p1160 = UNK_AT(void*, pPlayer, 0x1160);
            scale = UNK_VCALL(float, p1160, 0x48)(p1160);
        }
        g_1520240[player] = &g_15e1c60[player];
        Unk_AimSettings* pSettings = (Unk_AimSettings*)(g_15ea780 + (U64)player * 0x50);
        UpdateAiming4Settings(pPlayer, &g_15e1c60[player], UNK_AT(float, pSettings, 0x20), scale);
        const Unk_AimProfile* pCurrent = g_1520240[player];
        sub_04ba5c0(pSettings, pCurrent->m_154, pCurrent->m_158);
    }
}

// @func 0x004b3ec0
void sub_04b3ec0(uint32_t player)
{
    sub_04b3c80(player);
}

// @func 0x004b3ed0
int32_t sub_04b3ed0(NdGameObject** ppOut, int32_t max)
{
    NdGameObject* objects[0x400];
    const I32 numObjects = sub_07d8740(objects, 0x400);
    I32 count = 0;
    for (I32 i = 0; i < numObjects; ++i) {
        NdGameObject* pObject = objects[i];
        void* pTarget = sub_07e27b0(pObject);
        if (count < max && pTarget)
            ppOut[count++] = pObject;
    }
    return count;
}

// @func 0x004b3f60
// Inlined in 0x4b4350.
void Unk_TargetManager::sub_04b3f60()
{
    // @func 0x004b3ff0 sym=__cxx_global_array_dtor.5
    // Array destructor of the two filters (nothing to do).
    static Unk_14ba2d8 s_filters[2];   // 0x15e1f30, guard 0x15e1f40
    m_pFilter = &s_filters[m_player];
}

// @func 0x004b4000 sym=_ZN11Unk_14ba2d8D1Ev
// @func 0x004b9400 sym=_ZN11Unk_14ba2d8D0Ev
Unk_14ba2d8::~Unk_14ba2d8() {}

// @func 0x004b4010
void Unk_TargetRecord::sub_04b4010(Unk_Targetable* pTarget)
{
    const Unk_ProcessHandle h = HandleOf(pTarget ? pTarget->sub_07b0b00() : NULL);
    m_hTarget.m_pRec = h.m_pRec;
    m_hTarget.m_id = h.m_id;
    m_numSpots = 0;
    m_rayIndex = 0;
    m_20 = 0;
    m_state = 0;
    m_flags = (m_flags & 0xf0) | 2;
}

// @func 0x004b40b0
int32_t Unk_TargetManager::sub_04b40b0(const Unk_Targetable* pTarget) const
{
    if (!pTarget)
        return 0;
    const Unk_TargetRecord* pRecord = FindValidRecord(this, pTarget);
    return pRecord ? pRecord->m_state : 0;
}

// @func 0x004b4140 sym=_Z11sub_04b4140PhPvb
// Record of a targetable or NULL.  With `all` false the search stops at the first invalid record.
// unk/game-player.h declares it twice (U8* and const U8*); the one used by the callers is defined.
const U8* sub_04b4140(U8* pTable, void* pTargetable, bool all)
{
    const Unk_TargetManager* pMgr = (const Unk_TargetManager*)pTable;
    for (I32 i = 0; i < pMgr->m_count; ++i) {
        const Unk_TargetRecord* pRecord = &pMgr->m_pRecords[i];
        if (!all && !(pRecord->m_flags & 2))
            return NULL;
        if (sub_07b0890(&pRecord->m_hTarget) == pTargetable)
            return (const U8*)&pMgr->m_pRecords[i];
    }
    return NULL;
}

// @func 0x004b4210
void Unk_TargetManager::Init(int32_t player)
{
    RECON_ASSERT(!m_inited, "!m_inited", PLAYER_TARGETING_FILE, "Init", 0x123);

    Unk_AllocContext ctx;
    ctx.field_00 = 0x3d;
    PushAllocator(&ctx, "", 0, "");
    m_player = player;
    Unk_TargetRecord* pRecords = (Unk_TargetRecord*)operator new[](kMaxTargets * sizeof(Unk_TargetRecord));
    for (U32 i = 0; i < kMaxTargets; ++i)
        pRecords[i].sub_04b4010(NULL);
    m_pRecords = pRecords;
    m_pWait = (int32_t*)operator new[](kMaxTargets * sizeof(int32_t));
    m_pRayTargets = (Unk_Vec4*)operator new[](kMaxRays * sizeof(Unk_Vec4));
    m_4378.m_pRec = NULL;
    m_4378.m_id = 0;
    m_4392 = false;
    m_4390 = false;
    m_4391 = false;
    m_4388 = 0;
    m_438c = 0;
    m_inited = true;
    PopAllocator();
}

// @func 0x004b4350
void Unk_TargetManager::sub_04b4350()
{
    const U32 flags = AIM_SETTING(const U8, m_player, 0x2c) ? 8 : 0;
    m_4354 = flags;
    m_4350 = flags;
    m_count = 0;
    m_28 = 0;
    m_30.m_pRec = NULL;
    m_30.m_id = 0;
    m_4360.m_pRec = NULL;
    m_4360.m_id = 0;
    m_4348 = 0.0f;
    m_4392 = false;
    m_4390 = false;
    m_4391 = false;
    m_4388 = 0;
    m_438c = 0;
    m_4394 = (int32_t)0xc0000000;
    m_4398 = (int32_t)0xc0000000;
    sub_04b3c80(m_player);
    sub_04b3f60();
}

// @func 0x004b4470
void Unk_TargetManager::sub_04b4470()
{
    if (!m_inited)
        return;
    sub_04b3c80(m_player);
    if (m_numRayTargets != 0)
        sub_04b44b0();
    m_128 = m_129;
}

// @func 0x004b44b0
// Read the results of the rays.  In listen mode spots within its radius count as visible.
void Unk_TargetManager::sub_04b44b0()
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    sub_0927f80(pJob);
    if (!sub_0935fa0(pJob))
        return;

    const Unk_ListenMode* pListen = (const Unk_ListenMode*)g_178c858;
    __m128 listenSq = _mm_setzero_ps();
    if (pListen->sub_0a9d5e0(m_player)) {
        const __m128 radius = _mm_set1_ps(pListen->m_settings[(U32)m_player].m_00);
        listenSq = _mm_mul_ps(radius, radius);
    }
    const void* pCam = sub_0aa82a0(m_player);

    for (I32 i = 0; i < m_count; ++i) {
        Unk_TargetRecord* pRecord = &m_pRecords[i];
        int32_t* pWait = m_pWait;
        Unk_Targetable* pTarget = sub_07b0890(&pRecord->m_hTarget);
        if (!pTarget)
            continue;
        if (pWait[i] > 0 && g_1520250)
            continue;
        pWait[i] = 5;

        pRecord->m_state = 0;
        __m128 pos = _mm_setzero_ps();
        bool rayReached = false;
        bool rayBlocked = false;
        for (U32 s = 0; s < Unk_Targetable::kNumSpots; ++s) {
            if (!((pTarget->m_validMask >> s) & 1))
                continue;
            if (sub_04b4dd0(pRecord->m_spotRay[s], pTarget)) {
                rayReached = true;
                pRecord->m_state = 1;
                pos = pTarget->m_spots[s].m_pos.m;
            } else {
                rayBlocked = true;
                const __m128 d = _mm_sub_ps(pTarget->m_spots[s].m_pos.m, CameraPos(pCam).m);
                if (_mm_movemask_ps(_mm_sub_ps(listenSq, UnkV_Dot3(d, d))) == 0) {
                    pos = pTarget->m_spots[s].m_pos.m;
                    pRecord->m_state = 1;
                }
            }
        }

        U8 flags = pRecord->m_flags;
        const bool hadPos = (flags & 4) != 0;
        flags = (flags & 0xef) | (!rayReached && rayBlocked ? 0x10 : 0);
        pRecord->m_flags = flags;
        // Still near its last position: state 2.
        if (hadPos && pRecord->m_state == 0 && 3.0f > Dist(pos, pRecord->m_lastPos.m))
            pRecord->m_state = 2;
        if (pRecord->m_state != 0) {
            flags |= 4;
            pRecord->m_lastPos.m = pos;
        } else {
            flags &= 0xfb;
        }
        pRecord->m_flags = flags;

        const Unk_Vec4 posWs(pos);
        const bool onScreen = sub_0748160(m_player, &posWs, 0.0f);
        const bool onlyBlocked = (pRecord->m_flags & 0x10) != 0;
        pRecord->m_flags = (pRecord->m_flags & 0xfe) | (onScreen ? 1 : 0);
        if (!onlyBlocked && onScreen && pRecord->m_state == 1
            && Unk_TypeRecordIsA(sub_07b0890(&pRecord->m_hTarget)->sub_07b0b00()->field_38, g_156feb0)) {
            // Tell an enemy NPC that the player sees it: frame per player at +0x4288.
            Process* pNpc = sub_07b0890(&pRecord->m_hTarget)->sub_07b0b00();
            Character* pPlayer = GetPlayer(m_player);
            if (pPlayer && sub_04b4ef0(pNpc)) {
                I32 index = m_player;
                I32 frame;
                if (g_15dee08[0x32]) {
                    frame = UNK_AT(const I32, g_15c2aa0, 0x10);
                    Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, pPlayer);
                    if (pTracker)
                        index = sub_03f4080(g_15d5d40, UNK_VCALL(U32, pTracker, 0x00)(pTracker));
                } else {
                    frame = pPlayer->field_b0->m_frame;
                }
                UNK_AT(I32, pNpc, 0x4288 + (I64)index * 4) = frame;
                UNK_AT(U8, pPlayer, 0x1e1c) = 1;

                const Unk_ProcessHandle hNpc = HandleOf(pNpc);
                const Unk_ProcessHandle hTo = HandleOf(Unk_ProcessFromHandle(g_164a9c8.m_pRec, g_164a9c8.m_id));
                Unk_BoxedValue v0 = {}, v1 = {}, v2 = {}, v3 = {};
                Unk_BoxedValue ret;
                sub_0a71ca0(&ret, hNpc.m_pRec, hNpc.m_id, 0x6de35548, hTo.m_pRec, hTo.m_id, &v0, &v1, &v2, &v3);
            }
        }

        pRecord->m_numSpots = 0;
        __m128 longest = _mm_setzero_ps();
        I32 longestRay = 0;
        for (U32 s = 0; s < Unk_Targetable::kNumSpots; ++s) {
            if (!((pTarget->m_validMask >> s) & 1))
                continue;
            bool visible = sub_04b4dd0(pRecord->m_spotRay[s], pTarget);
            if (!visible) {
                const __m128 d = _mm_sub_ps(pTarget->m_spots[s].m_pos.m, CameraPos(pCam).m);
                visible = _mm_movemask_ps(_mm_sub_ps(listenSq, UnkV_Dot3(d, d))) == 0;
            }
            if (visible) {
                pRecord->m_spots[pRecord->m_numSpots] = (U8)s;
                ++pRecord->m_numSpots;
            } else {
                const __m128 dist = sub_09368b0(pJob, pRecord->m_spotRay[s], 0).m;
                if (UnkV_AllTrue(_mm_cmplt_ps(longest, dist))) {
                    longest = dist;
                    longestRay = pRecord->m_spotRay[s];
                }
            }
        }
        if (pRecord->m_numSpots != 0) {
            pRecord->m_flags &= 0xf7;
        } else {
            // How far the best ray ended before its target.
            pRecord->m_flags |= 8;
            const Unk_Vec4 start = sub_09366b0(pJob, longestRay);
            const Unk_Vec4 end = sub_09366d0(pJob, longestRay);
            const __m128 d = _mm_sub_ps(end.m, start.m);
            pRecord->m_10.m = _mm_sub_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), longest);
        }
        if (pRecord->m_state == 1)
            pRecord->m_20 = g_156a480->field_a0;
        pRecord->m_rayIndex = -1;
    }
    sub_04b4f40();
    sub_0935fc0(pJob);
}

// @func 0x004b4dd0
bool Unk_TargetManager::sub_04b4dd0(int32_t ray, Unk_Targetable* pTarget)
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    if (!sub_0936800(pJob, ray, 0))
        return true;
    const Unk_ProbeHitObject hit = sub_0936bc0(pJob, ray, 0);
    Unk_ProcessHandleRec* pRec = (Unk_ProcessHandleRec*)hit.m_rec;
    if (!pRec || hit.m_pid == 0 || !pRec->m_pProcess || pRec->m_pProcess->field_8c != hit.m_pid)
        return false;
    const Process* pOwner = pTarget->sub_07b0b00();
    return Unk_ProcessFromHandle(pRec, hit.m_pid) == pOwner;
}

// @func 0x004b4ef0
bool Unk_TargetManager::sub_04b4ef0(const Process* p) const
{
    if (!GetPlayer(m_player))
        return false;
    const U8 faction = UNK_AT(const U8, p, 0x178);
    return g_1645f10.sub_07ce550(faction, GetPlayer(m_player)->field_178);
}

// @func 0x004b4f40
// Let a fifth of the records (those with the shortest wait first) cast their rays next.
void Unk_TargetManager::sub_04b4f40()
{
    I32 numNext = 0;
    for (I32 wait = 1; wait <= 5; ++wait) {   // five loops in the original [V]
        for (I32 i = 0; i < m_count; ++i) {
            if (numNext < m_count / 5 && m_pWait[i] == wait) {
                m_pWait[i] = 1;
                ++numNext;
            }
        }
    }
}

// @func 0x004b50e0
void Unk_TargetManager::sub_04b50e0(Character* pPlayer)
{
    const Unk_Targetable* pPlayerTarget = (const Unk_Targetable*)sub_07e27b0(pPlayer);
    NdGameObject* objects[0x100];
    const I32 numObjects = sub_04b3ed0(objects, 0x100);
    for (I32 k = 0; k < numObjects; ++k) {
        if (m_count >= kMaxTargets)
            break;
        Unk_Targetable* pTarget = (Unk_Targetable*)sub_07e27b0(objects[k]);
        const Unk_TargetRecord* pFound = NULL;
        for (I32 i = 0; i < m_count; ++i) {
            if (sub_07b0890(&m_pRecords[i].m_hTarget) == pTarget) {
                pFound = &m_pRecords[i];
                break;
            }
        }
        if (pTarget == pPlayerTarget || pFound)
            continue;
        if (!pTarget->sub_07b0b00())
            continue;
        const I32 age = sub_0a74fc0()->m_frame - (I32)pTarget->field_314;
        Process* pOwner = pTarget->sub_07b0b00();
        if (!pOwner)
            continue;
        void* pCharacter = sub_07be670(pOwner);
        if (pCharacter) {
            // A dead character [I] is added again only within a second of the last time.
            const float seconds = (float)age / 300.0f;
            const bool dead = UNK_VCALL(bool, pCharacter, 0x6c0)(pCharacter);
            if (!(1.0f > seconds) && dead)
                continue;
        }
        if (m_count > kMaxTargets - 1)
            continue;
        pTarget->field_314 = sub_0a74fc0()->m_frame;
        m_pRecords[m_count].sub_04b4010(pTarget);
        m_pWait[m_count] = 5;
        ++m_count;
    }

    I32 i = 0;
    while (i < m_count) {
        Unk_Targetable* pTarget = sub_07b0890(&m_pRecords[i].m_hTarget);
        bool remove = true;
        if (pTarget) {
            void* pCharacter = sub_07be670(pTarget->sub_07b0b00());
            remove = pCharacter && UNK_VCALL(bool, pCharacter, 0x6c0)(pCharacter);
        }
        if (remove) {
            m_pRecords[i] = m_pRecords[m_count - 1];
            m_pWait[i] = m_pWait[m_count - 1];
            --m_count;
        } else {
            ++i;
        }
    }
    m_numPoints = GetOnScreenTargetPoints(m_points, m_pointTarget, kMaxPoints, m_pointSpot);
}

// @func 0x004b5480
uint32_t Unk_TargetManager::GetOnScreenTargetPoints(Unk_Vec4* pPoints, Unk_ProcessHandle* pTargets,
                                                    uint32_t maxPoints, uint8_t* pSpotKinds) const
{
    U32 numPoints = 0;
    U32 numKinds = 0;
    for (I32 i = 0; i < m_count; ++i) {
        const Unk_TargetRecord* pCurrent = &m_pRecords[i];
        Unk_Targetable* pTarget = sub_07b0890(&pCurrent->m_hTarget);
        if (!pTarget)
            continue;
        RECON_ASSERT(pTarget->sub_07b0b00(), "pTarget->GetProcess()", PLAYER_TARGETING_FILE,
                     "GetOnScreenTargetPoints", 0x32e);
        for (I64 k = 0; numPoints < maxPoints && k < pCurrent->m_numSpots; ++k) {
            RECON_ASSERT(pCurrent->m_spots[k] < sizeof(pCurrent->m_spots) / sizeof(pCurrent->m_spots[0]),
                         "pCurrent->m_spots[ k ] < sizeof( pCurrent->m_spots ) / sizeof( pCurrent->m_spots[0] )",
                         PLAYER_TARGETING_FILE, "GetOnScreenTargetPoints", 0x331);
            const Unk_TargetSpot& spot = pTarget->m_spots[pCurrent->m_spots[k]];
            const Unk_Vec4 pos = spot.m_pos;
            float x, y;
            const bool inFront = sub_0aad640(sub_0aa82a0(m_player), &x, &y, &pos);
            if (0.0f > x || !inFront || x >= (float)g_179f820.field_08 || 0.0f > y || y >= (float)g_179f820.field_0c)
                continue;
            pPoints[numPoints] = pos;
            const Unk_ProcessHandle h = HandleOf(pTarget->sub_07b0b00());
            pTargets[numPoints].m_pRec = h.m_pRec;
            pTargets[numPoints].m_id = h.m_id;
            ++numPoints;
            if (pSpotKinds)
                pSpotKinds[numKinds++] = spot.field_20;
        }
    }
    return numPoints;
}

// @func 0x004b5870
void Unk_TargetManager::SetupRay(const Unk_Vec4& target, int32_t* pIndex)
{
    RECON_ASSERT(m_numRayTargets < kMaxRays, "m_numRayTargets < kMaxRays", PLAYER_TARGETING_FILE, "SetupRay", 0x27e);
    m_pRayTargets[m_numRayTargets] = target;
    *pIndex = m_numRayTargets;
    ++m_numRayTargets;
}

// @func 0x004b58f0
void Unk_TargetManager::sub_04b58f0()
{
    Character* pPlayer = GetPlayer(m_player);
    if (pPlayer)
        sub_04b50e0(pPlayer);
    m_numRayTargets = 0;

    // While +0x60 of the frame timing block is 0 the last camera position is kept.
    Unk_Vec4 from;
    if (UNK_AT(const float, g_1524a70.field_18, 0x60) == 0.0f) {
        from = g_15e1f60;
    } else {
        from = sub_074a020(m_player).m_pos;
        g_15e1f60 = from;
    }

    for (I32 i = 0; i < m_count; ++i) {
        Unk_TargetRecord* pRecord = &m_pRecords[i];
        Unk_Targetable* pTarget = sub_07b0890(&pRecord->m_hTarget);
        int32_t* pWait = m_pWait;
        --pWait[i];
        if (!pTarget || !pTarget->sub_07b0b00())
            continue;
        if (g_1520250 && pWait[i] > 0)
            continue;
        Process* pOwner = pTarget->sub_07b0b00();
        SetupRay(UNK_VCALL(Locator, pOwner, 0x258, U32)(pOwner, 0x3664cf97).m_pos, &pRecord->m_rayIndex);
        for (U32 s = 0; s < Unk_Targetable::kNumSpots; ++s) {
            if ((pTarget->m_validMask >> s) & 1)
                SetupRay(pTarget->m_spots[s].m_pos, &pRecord->m_spotRay[s]);
        }
    }
    sub_04b5b70(from);
}

// @func 0x004b5b70
void Unk_TargetManager::sub_04b5b70(const Unk_Vec4& from)
{
    if (m_numRayTargets == 0)
        return;
    if (AIM_SETTING(const U8, m_player, 0x30)) {
        MsgSetThreadChannel(2);
        sub_0c84640("User target manager firing %d rays\n", m_numRayTargets);
    }
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    sub_0935c70(pJob, m_numRayTargets, 1, 0, 9, 0, 0);
    if (!sub_0935fa0(pJob))
        return;
    sub_04b5c50(from);
    Unk_ProcessHandle hIgnore;
    hIgnore.m_pRec = NULL;
    hIgnore.m_id = 0;
    sub_0936160(pJob, 0x1040de, 0x200, &hIgnore);
    sub_0935e50(pJob, "", 0, "", m_numRayTargets);
}

// @func 0x004b5c50
// Each ray starts on the near plane (+0x248 [I]) in the direction of its target.
void Unk_TargetManager::sub_04b5c50(const Unk_Vec4& from)
{
    const void* pCam = sub_0aa82a0(m_player);
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    for (U32 i = 0; i < m_numRayTargets; ++i) {
        const Unk_Vec4* pTarget = &m_pRayTargets[i];
        const __m128 d = _mm_sub_ps(pTarget->m, from.m);
        const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
        float c = Dot3f(dir, UNK_AT(const Unk_Vec4, pCam, 0x220).m);
        c = 1.0f < c ? 1.0f : c;
        c = 0.5f > c ? 0.5f : c;
        const Unk_Vec4 start(_mm_add_ps(from.m, _mm_mul_ps(dir, _mm_set1_ps(UNK_AT(const float, pCam, 0x248) / c))));
        sub_0935fd0(pJob, i, &start, pTarget);
    }
    if (AIM_SETTING(const U8, m_player, 0x31)) {
        // Results unused (debug draw removed [I]).
        for (U32 i = 0; i < m_numRayTargets; ++i) {
            sub_09366b0(pJob, i);
            sub_09366f0(pJob, i);
            sub_09366d0(pJob, i);
        }
    }
}

// @func 0x004b5e10
bool Unk_TargetManager::sub_04b5e10(const Unk_Targetable* pTarget) const
{
    const Unk_TargetRecord* pRecord = FindValidRecord(this, pTarget);
    return pRecord ? (pRecord->m_flags & 1) != 0 : false;
}

// @func 0x004b5e90
void Unk_TargetManager::sub_04b5e90(Unk_Targetable* pTarget)
{
    const Unk_ProcessHandle h = HandleOf(pTarget ? pTarget->sub_07b0b00() : NULL);
    m_18.m_pRec = h.m_pRec;
    m_18.m_id = h.m_id;
}

// @func 0x004b5ee0
// Best enemy target of the player within the limits (pLimits, or from the weapon: set `b`, set `a`
// with fallback, or the default set).  pCurrent is kept while it is within the limits.  With
// `facing` a close enemy in front of the player is preferred and the screen angles are tested.
Unk_Targetable* Unk_TargetManager::sub_04b5ee0(bool a, bool b, bool facing, Unk_Targetable* pCurrent,
                                               const Unk_TargetSearchLimits* pLimits, bool allowBlocked,
                                               bool (*pAccept)(NdGameObject*)) const
{
    if (!sub_04ab0c0(m_player))
        return NULL;
    if (g_15f5110[0x16d])
        return NULL;

    Unk_TargetSearchLimits weaponLimits;
    weaponLimits.m_04 = 180.0f;
    Character* pWeaponOwner = GetPlayer(m_player);
    const void* pGun = pWeaponOwner ? sub_04a1310(pWeaponOwner) : NULL;
    if (!pGun) {
        weaponLimits.m_00 = 0.0f;
        weaponLimits.m_08 = 0.0f;
        weaponLimits.m_0c = 0.0f;
        weaponLimits.m_10 = 0.0f;
    } else if (b) {
        weaponLimits.m_00 = UNK_AT(const float, pGun, 0xc8);
        weaponLimits.m_08 = UNK_AT(const float, pGun, 0xcc);
        weaponLimits.m_10 = UNK_AT(const float, pGun, 0xd0);
        weaponLimits.m_0c = UNK_AT(const float, pGun, 0xd4);
    } else if (a) {
        weaponLimits.m_00 = UNK_AT(const float, pGun, 0xd8) > 0.0f ? UNK_AT(const float, pGun, 0xd8) : UNK_AT(const float, pGun, 0xb4);
        weaponLimits.m_08 = UNK_AT(const float, pGun, 0xdc) > 0.0f ? UNK_AT(const float, pGun, 0xdc) : UNK_AT(const float, pGun, 0xb8);
        weaponLimits.m_10 = UNK_AT(const float, pGun, 0xe0) > 0.0f ? UNK_AT(const float, pGun, 0xe0) : UNK_AT(const float, pGun, 0xbc);
        weaponLimits.m_0c = UNK_AT(const float, pGun, 0xe4) > 0.0f ? UNK_AT(const float, pGun, 0xe4) : UNK_AT(const float, pGun, 0xc0);
    } else {
        weaponLimits.m_00 = UNK_AT(const float, pGun, 0xb4);
        weaponLimits.m_08 = UNK_AT(const float, pGun, 0xb8);
        weaponLimits.m_10 = UNK_AT(const float, pGun, 0xbc);
        weaponLimits.m_0c = UNK_AT(const float, pGun, 0xc0);
    }
    if (!pLimits)
        pLimits = &weaponLimits;

    const void* pCam = sub_0aa82a0(m_player);
    const __m128 camX = UNK_AT(const Unk_Vec4, pCam, 0x200).m;
    const __m128 camY = UNK_AT(const Unk_Vec4, pCam, 0x210).m;
    const __m128 camZ = UNK_AT(const Unk_Vec4, pCam, 0x220).m;
    sub_074a020(m_player);   // result unused [V 0x4b610a]
    BoundFrame* pPlayerFrame = &GetPlayer(m_player)->m_boundFrame;
    const __m128 playerPos = pPlayerFrame->GetLocatorWs().m_pos.m;
    const __m128 playerRot = pPlayerFrame->GetLocatorWs().m_rot.m;
    const bool netGame = g_15dee08[0x32] != 0;
    const __m128 unitX = _mm_set_ss(1.0f);

    NdGameObject* objects[0x100];
    const I32 numObjects = sub_04b3ed0(objects, 0x100);
    const __m128 playerZ = QuatAxisZ(playerRot);

    const Unk_TargetRecord* records[0x40];
    float angleX[0x40];
    float angleY[0x40];
    float dists[0x40];
    float angleFacing[0x40];
    U8    onScreen[0x40];
    U32   num = 0;

    for (I32 k = 0; k < numObjects; ++k) {
        NdGameObject* pObject = objects[k];
        if (!sub_04b4ef0(pObject))
            continue;
        if (sub_04b6d70(pObject))
            continue;
        if (netGame && Unk_TypeRecordIsA(pObject->field_38, g_15dfea8))
            continue;
        if (pAccept && !pAccept(pObject))
            continue;
        if (Unk_TypeRecordIsA(pObject->field_38, &g_1645530)) {
            void* p3e8 = UNK_AT(void*, pObject, 0x3e8);
            if (UNK_VCALL(I32, p3e8, 0x128, I32)(p3e8, 0) == 2)
                continue;
        }
        const Locator playerLoc = UNK_AT(const Unk_NdPlayerCollision, GetPlayer(m_player), 0x1e30).sub_07fb320(false);
        Character* pPlayer = GetPlayer(m_player);
        if (UNK_VCALL(void*, pPlayer, 0x438)(pPlayer) == pObject)
            continue;
        const Unk_TargetRecord* pRecord = FindValidRecord(this, (const Unk_Targetable*)sub_07e27b0(pObject));
        if (!pRecord)
            continue;

        Process* pOwner = sub_07b0890(&pRecord->m_hTarget)->sub_07b0b00();
        const Locator targetLoc = UNK_VCALL(Locator, pOwner, 0x258, U32)(pOwner, 0x3664cf97);
        // UNRESOLVED: adds the result of 0x7fb320, not the player's position [V 0x4b64d6].
        const __m128 pos = _mm_add_ps(targetLoc.m_pos.m, playerLoc.m_pos.m);
        const Locator camLoc = sub_074a020(m_player);
        const __m128 fromCam = _mm_sub_ps(pos, camLoc.m_pos.m);
        const __m128 dir = UnkV_NormalizeOr(fromCam, UnkV_Dot3(fromCam, fromCam), unitX);
        const __m128 fromPlayer = _mm_sub_ps(pos, playerPos);
        const float dx = Dot3f(dir, camX);
        const float dy = Dot3f(dir, camY);
        const float dz = Dot3f(dir, camZ);
        const float ax = atan2f(dx, dz);
        const float ay = atan2f(dy, dz);
        const __m128 flat = _mm_blend_ps(_mm_setzero_ps(), fromPlayer, 0xd);
        float c = Dot3f(UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), unitX), playerZ);
        c = c > -1.0f ? c : -1.0f;
        c = c < 1.0f ? c : 1.0f;
        const float af = acosf(c);

        if ((pRecord->m_state | 2) == 2)
            continue;
        if (num > 0x3f)
            continue;
        if (!allowBlocked && (pRecord->m_flags & 0x10))
            continue;
        records[num] = pRecord;
        onScreen[num] = pRecord->m_flags & 1;
        dists[num] = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(fromPlayer, fromPlayer)));
        angleX[num] = __builtin_fabsf(ax * 57.2957802f);
        angleY[num] = __builtin_fabsf(ay * 57.2957802f);
        angleFacing[num] = __builtin_fabsf(af * 57.2957802f);
        ++num;
    }
    if (num == 0)
        return NULL;

    I32 numOnScreen = 0;
    bool anyClose = false;
    for (U32 i = 0; i < num; ++i) {
        sub_07b0890(&records[i]->m_hTarget);   // result unused [V 0x4b6887]
        if (pLimits->m_08 >= dists[i])
            numOnScreen += onScreen[i];
        if (pLimits->m_0c >= dists[i] && pLimits->m_10 > angleFacing[i])
            anyClose = true;
    }

    for (U32 i = 0; i < num; ++i) {
        if (sub_07b0890(&records[i]->m_hTarget) != pCurrent)
            continue;
        if (!anyClose) {
            if (pLimits->m_08 >= dists[i] && pLimits->m_00 > angleX[i])
                return pCurrent;
        } else {
            if (pLimits->m_0c >= dists[i] && pLimits->m_10 > angleFacing[i])
                return pCurrent;
        }
        break;
    }

    if (anyClose && facing) {
        Unk_Targetable* pBest = NULL;
        float bestDist = FLT_MAX;
        for (U32 i = 0; i < num; ++i) {
            Unk_Targetable* pTarget = sub_07b0890(&records[i]->m_hTarget);
            if (pLimits->m_0c >= dists[i] && pLimits->m_10 > angleFacing[i] && bestDist > dists[i]) {
                bestDist = dists[i];
                pBest = pTarget;
            }
        }
        if (pBest)
            return pBest;
    }

    const bool onlyOnScreen = numOnScreen != 0 || !facing;
    Unk_Targetable* pBest = NULL;
    float bestDist = FLT_MAX;
    for (U32 i = 0; i < num; ++i) {   // two loops in the original, one per value of `facing` [V]
        Unk_Targetable* pTarget = sub_07b0890(&records[i]->m_hTarget);
        if (facing && !(pLimits->m_08 >= dists[i] && pLimits->m_00 > angleX[i] && pLimits->m_04 > angleY[i]))
            continue;
        if (onlyOnScreen && !onScreen[i])
            continue;
        const float dist = Dist(GetPlayer(m_player)->m_boundFrame.GetLocatorWs().m_pos.m, pTarget->m_spots[0].m_pos.m);
        if (bestDist > dist)
            pBest = pTarget;
        bestDist = dist < bestDist ? dist : bestDist;
    }
    return pBest;
}

// @func 0x004b6d70
// A Character whose slot 0x6c0 is true, or a SimpleNpc with bit 15 of +0x3b8 set.
bool sub_04b6d70(const Process* p)
{
    if (Unk_TypeRecordIsA(p->field_38, &g_1645530) && UNK_VCALL(bool, p, 0x6c0)((void*)p))
        return true;
    if (Unk_TypeRecordIsA(p->field_38, g_1575760))
        return (UNK_AT(const U16, p, 0x3b8) >> 15) != 0;
    return false;
}

// @func 0x004b6df0
// Spot 1 or spot 2 of the target is on the screen or within 200 pixels of it.
bool Unk_TargetManager::sub_04b6df0(const void* pCam, const Unk_Targetable* pTarget) const
{
    const float width = (float)g_179f820.field_08;
    const float height = (float)g_179f820.field_0c;
    if (!HasHeadAndBody(pTarget))
        return false;
    const Unk_Vec4 pos2 = pTarget->m_spots[2].m_pos;
    const Unk_Vec4 pos1 = pTarget->m_spots[1].m_pos;
    float x2, y2, x1, y1;
    sub_0aad640(pCam, &x2, &y2, &pos2);   // result unused [V 0x4b6e45]
    if (!sub_0aad640(pCam, &x1, &y1, &pos1))
        return false;
    const float right = width + 200.0f;
    const float bottom = height + 200.0f;
    const bool in1 = x1 > -200.0f && right > x1 && y1 > -200.0f && bottom > y1;
    const bool in2 = x2 > -200.0f && right > x2 && y2 > -200.0f && bottom > y2;
    return in1 | in2;
}

// @func 0x004b6f10
// There are living enemies within 20 m but none of them is near the screen and more than 5 m away.
bool Unk_TargetManager::sub_04b6f10(const void* pCam) const
{
    U32 numNear = 0;
    U32 numGood = 0;
    for (I32 i = 0; i < m_count; ++i) {
        Unk_Targetable* pTarget = sub_07b0890(&m_pRecords[i].m_hTarget);
        if (!pTarget)
            continue;
        const Process* pOwner = pTarget->sub_07b0b00();
        if (!pOwner || !sub_04b4ef0(pOwner) || sub_04b6d70(pOwner))
            continue;
        const bool nearScreen = sub_04b6df0(pCam, pTarget);
        if (!HasHeadAndBody(pTarget))
            continue;
        const __m128 d = _mm_sub_ps(CameraPos(pCam).m, pTarget->m_spots[1].m_pos.m);
        const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, _mm_set1_ps(20.0f)))) {
            ++numNear;
            if (nearScreen)
                numGood += UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(5.0f), dist)) ? 1 : 0;
        }
    }
    // Original bug: 32-bit counts for %lld [V 0x4b71cb].
    const bool debug = AIM_SETTING(const U8, m_player, 0x3f) != 0;
    if (numNear != 0 && numGood == 0) {
        if (debug) {
            MsgSetThreadChannel(2);
            sub_0c84640("enemyInGoodPosition count %lld / %lld  [quickturn on]\n", numGood, numNear);
        }
        return true;
    }
    if (debug) {
        MsgSetThreadChannel(2);
        sub_0c84640("enemyInGoodPosition count %lld / %lld\n", numGood, numNear);
    }
    return false;
}

// @func 0x004b71f0
// Intersection of two lines in the XY plane: parameters on both (not limited to the segments).
// Parallel lines only when an end point of one lies on the other.
bool sub_04b71f0(const Unk_FeatureSeg* pA, const Unk_FeatureSeg* pB, float* pS, float* pT)
{
    const float ax = pA->m_p1.x - pA->m_p0.x;
    const float ay = pA->m_p1.y - pA->m_p0.y;
    const float bx = pB->m_p1.x - pB->m_p0.x;
    const float by = pB->m_p1.y - pB->m_p0.y;
    const float det = ax * by - ay * bx;
    if (FLT_EPSILON > __builtin_fabsf(det)) {
        if (FLT_EPSILON > sub_04b7320(pA, pB->m_p0, pS)) {
            *pT = 0.0f;
            return true;
        }
        if (FLT_EPSILON > sub_04b7320(pB, pA->m_p0, pT)) {
            *pS = 0.0f;
            return true;
        }
        return false;
    }
    const float dy = pA->m_p0.y - pB->m_p0.y;
    const float dx = pA->m_p0.x - pB->m_p0.x;
    const float inv = 1.0f / det;
    const float s = (bx * dy - dx * by) * inv;
    const float t = (ax * dy - ay * dx) * inv;
    *pS = s;
    *pT = t;
    return true;
}

// @func 0x004b7320
// Distance of a point from a segment; *pT = parameter of the nearest point.
float sub_04b7320(const Unk_FeatureSeg* pSeg, Unk_Vec3 p, float* pT)
{
    const float dx = pSeg->m_p1.x - pSeg->m_p0.x;
    const float dy = pSeg->m_p1.y - pSeg->m_p0.y;
    const float dz = pSeg->m_p1.z - pSeg->m_p0.z;
    const float lenSq = dx * dx + dy * dy + dz * dz;
    float ex, ey, ez;
    if (FLT_EPSILON > lenSq) {
        *pT = 0.0f;
        ex = pSeg->m_p0.x - p.x;
        ey = pSeg->m_p0.y - p.y;
        ez = pSeg->m_p0.z - p.z;
    } else {
        // Original bug: the dot product leaves out z [V 0x4b73a6..0x4b73c2].
        float t = ((p.x - pSeg->m_p0.x) * dx + (p.y - pSeg->m_p0.y) * dy) * (1.0f / lenSq);
        t = 0.0f > t ? 0.0f : t;
        t = 1.0f < t ? 1.0f : t;
        *pT = t;
        ex = dx * t + pSeg->m_p0.x - p.x;
        ey = dy * t + pSeg->m_p0.y - p.y;
        ez = dz * t + pSeg->m_p0.z - p.z;
    }
    return __builtin_sqrtf(ex * ex + ey * ey + ez * ez);
}

// @func 0x004b7420
// Target whose spot 2 - spot 1 segment the reticle crossed when it moved from `from` to `to`
// (screen positions): the side of the segment the reticle is on is kept in Unk_Targetable +0x310.
Unk_TargetCrossing Unk_TargetManager::sub_04b7420(const void* pCam, const Unk_Vec4& from, const Unk_Vec4& to)
{
    Unk_TargetCrossing result;
    const float fromX = Lane0(from), fromY = Lane1(from);
    const Unk_FeatureSeg move = ScreenSeg(fromX, fromY, Lane0(to), Lane1(to));
    const float moveX = move.m_p1.x - fromX;
    const float moveY = move.m_p1.y - fromY;
    float bestDist = FLT_MAX;
    for (I32 i = 0; i < m_count; ++i) {
        Unk_Targetable* pTarget = sub_07b0890(&m_pRecords[i].m_hTarget);
        if (!pTarget || !HasHeadAndBody(pTarget))
            continue;
        const Unk_Vec4 pos2 = pTarget->m_spots[2].m_pos;
        const Unk_Vec4 pos1 = pTarget->m_spots[1].m_pos;
        const Unk_Vec4 prev2 = pTarget->m_spots[2].m_prevPos;
        const Unk_Vec4 prev1 = pTarget->m_spots[1].m_prevPos;
        float x2, y2, x1, y1, px, py;
        // Only the last result is tested; the previous positions are otherwise unused [V].
        sub_0aad640(pCam, &x2, &y2, &pos2);
        sub_0aad640(pCam, &x1, &y1, &pos1);
        sub_0aad640(pCam, &px, &py, &prev2);
        if (!sub_0aad640(pCam, &px, &py, &prev1))
            continue;

        const float dx = x1 - x2;
        const float dy = y1 - y2;
        const float cross = dx * (Lane1(to) - y2) - dy * (Lane0(to) - x2);
        I32 side = 1;
        if (0.0f > cross)
            side = -1;
        if (FLT_EPSILON > __builtin_fabsf(cross))
            side = 0;
        if (side == (I32)pTarget->field_310)
            continue;

        const Unk_FeatureSeg seg = ScreenSeg(x2, y2, x1, y1);
        float s, t;
        if (sub_04b71f0(&move, &seg, &s, &t) && t >= 0.0f && 1.0f >= t && s >= -1.0f && 1.0f >= s) {
            Unk_Vec3 p;
            p.x = s * moveX + fromX;
            p.y = s * moveY + fromY;
            p.z = s * 0.0f + 0.0f;
            const float dist = sub_04b7320(&seg, p, &t);
            if (bestDist > dist) {
                bestDist = dist;
                result.m_00 = true;
                result.m_04 = dist;
                result.m_pTarget = pTarget;
                result.m_10 = s;
                result.m_14 = t;
            }
        }
        pTarget->field_310 = side;
    }
    return result;
}

// @func 0x004b78c0
uint32_t Unk_TargetManager::GetAllTargets(Unk_Targetable** ppTargets, uint32_t maxResults, bool offScreen) const
{
    U32 numResults = 0;
    for (I32 i = 0; i < m_count; ++i) {
        const Unk_TargetRecord* pRecord = &m_pRecords[i];
        if (offScreen ? !(pRecord->m_flags & 2) : (pRecord->m_flags & 3) != 3)
            continue;
        Unk_Targetable* pTarget = sub_07b0890(&pRecord->m_hTarget);
        if (!pTarget)
            continue;
        Process* pOwner = pTarget->sub_07b0b00();
        UNK_VCALL(Locator, pOwner, 0x258, U32)(pOwner, 0x3664cf97);   // result unused [V 0x4b7937]
        if (numResults < maxResults)
            ppTargets[numResults++] = pTarget;
        else
            RECON_ASSERT(numResults < maxResults, "numResults < maxResults", PLAYER_TARGETING_FILE,
                         "GetAllTargets", 0x621);
    }
    return numResults;
}

// @func 0x004b7a70
// As GetAllTargets, for records in state 1 (visible); skipBlocked leaves out those with flag 4.
uint32_t Unk_TargetManager::sub_04b7a70(Unk_Targetable** ppTargets, uint32_t maxResults, bool offScreen,
                                        bool skipBlocked) const
{
    U32 numResults = 0;
    for (I32 i = 0; i < m_count; ++i) {
        const Unk_TargetRecord* pRecord = &m_pRecords[i];
        if ((pRecord->m_state | 2) == 2)
            continue;
        if (offScreen ? !(pRecord->m_flags & 2) : (pRecord->m_flags & 3) != 3)
            continue;
        if (skipBlocked && (pRecord->m_flags & 0x10))
            continue;
        Unk_Targetable* pTarget = sub_07b0890(&pRecord->m_hTarget);
        if (!pTarget)
            continue;
        Process* pOwner = pTarget->sub_07b0b00();
        UNK_VCALL(Locator, pOwner, 0x258, U32)(pOwner, 0x3664cf97);   // result unused
        if (numResults < maxResults)
            ppTargets[numResults++] = pTarget;
    }
    return numResults;
}

// @func 0x004b7c90
// Target with the rigid body whose bounds' centre is nearest, on the screen, to the segment a - b.
// *pScreen and *pWorld receive that centre.
Unk_Targetable* Unk_TargetManager::sub_04b7c90(const void* pCam, const Unk_Vec4& a, const Unk_Vec4& b,
                                               Unk_Vec4* pScreen, Unk_Vec4* pWorld, float maxDist) const
{
    Unk_Targetable* pBest = NULL;
    __m128 bestDist = _mm_set1_ps(FLT_MAX);
    __m128 bestScreen = _mm_setzero_ps();
    __m128 bestWorld = _mm_setzero_ps();

    const __m128 start = _mm_blend_ps(_mm_setzero_ps(), a.m, 0xb);
    const __m128 dir = _mm_sub_ps(_mm_blend_ps(_mm_setzero_ps(), b.m, 0xb), start);
    const __m128 invLenSq = UnkV_RecipNR(UnkV_Dot3(dir, dir));
    for (I32 i = 0; i < m_count; ++i) {
        Unk_Targetable* pTarget = sub_07b0890(&m_pRecords[i].m_hTarget);
        if (!pTarget)
            continue;
        NdGameObject* pOwner = (NdGameObject*)pTarget->sub_07b0b00();
        if (!pOwner)
            continue;
        const Unk_CompositeBodyBodies* pBodies = (const Unk_CompositeBodyBodies*)pOwner->field_210;
        if (!pBodies)
            continue;
        const U32 numBodies = pBodies->m_numBodies;
        for (U32 j = 0; j < numBodies; ++j) {
            U8* pBody = pBodies->m_pBodies + (U64)j * 0x120;
            if (!pBody)
                continue;
            Unk_BodyBounds bounds;
            bounds.m_min.m = _mm_set1_ps(FLT_MAX);
            bounds.m_max.m = _mm_set1_ps(-FLT_MAX);
            sub_0907aa0(pBody, &bounds);
            const Unk_Vec4 centre(_mm_mul_ps(_mm_add_ps(bounds.m_min.m, bounds.m_max.m), _mm_set1_ps(0.5f)));
            float x, y;
            if (!sub_0aad640(pCam, &x, &y, &centre))
                continue;
            const __m128 p = _mm_setr_ps(x, y, 0.0f, y);
            __m128 t = _mm_mul_ps(UnkV_Dot3(dir, _mm_sub_ps(p, start)), invLenSq);
            t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1.0f));
            const __m128 d = _mm_sub_ps(p, _mm_add_ps(start, _mm_mul_ps(dir, t)));
            const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
            if (UnkV_AllTrue(_mm_cmplt_ps(dist, bestDist))) {
                bestDist = dist;
                pBest = pTarget;
                bestScreen = p;
                bestWorld = centre.m;
            }
        }
    }

    // Original bug: a static, so the first call's maxDist is used for ever [V 0x4b7fcd..0x4b8008].
    static float s_maxDist = maxDist;   // 0x15e1f48, guard 0x15e1f50
    if (s_maxDist > _mm_cvtss_f32(bestDist)) {
        pScreen->m = bestScreen;
        pWorld->m = bestWorld;
        return pBest;
    }
    return NULL;
}

// @func 0x004b8070
// Screen position relative to sub_028cd40 (screen centre / reticle [I]); unchanged when it is
// behind the camera.
void Unk_TargetManager::sub_04b8070(const Unk_Vec4* pPos, float* pX, float* pY) const
{
    float x, y;
    if (sub_0aad640(sub_0aa82a0(m_player), &x, &y, pPos)) {
        const Unk_Vec2f centre = sub_028cd40(m_player);
        *pX = x - centre.x;
        *pY = y - centre.y;
    }
}

// @func 0x004b80f0
void Unk_TargetManager::sub_04b80f0(const void* pCam) const
{
    for (U32 i = 0; i < m_numPoints; ++i) {
        const Unk_Vec4 pos = m_points[i];
        float x, y;
        sub_0aad640(pCam, &x, &y, &pos);   // results unused [V]
    }
}

// @func 0x004b8170
void Unk_TargetManager::sub_04b8170()
{
    const __m128 camPos = sub_074a020(m_player).m_pos.m;
    m_4371 = false;
    const bool onTarget = sub_0aaef10(g_179f5d0, NULL) != 0;
    Character* pPlayer = GetPlayer(m_player);
    if (onTarget) {
        if (!m_4370)
            m_4394 = g_156a480->field_58;
        m_4370 = true;
        m_4398 = g_156a480->field_58;
    } else {
        m_4370 = false;
    }
    if (g_15f5110[0x22d]) {
        const I32 now = g_156a480->field_58;
        MsgSetThreadChannel(2);
        sub_0c84640("reticle on target start time = %.2f s (%.2f s ago)\n"
                    "reticle on target end time   = %.2f s (%.2f s ago)\n",
                    (double)((float)m_4394 / 300.0f), (double)((float)(now - m_4394) / 300.0f),
                    (double)((float)m_4398 / 300.0f), (double)((float)(now - m_4398) / 300.0f));
    }
    if (!pPlayer) {
        m_129 = false;
        return;
    }

    const void* pGun = sub_04a1310(pPlayer);
    Unk_Vec4 hitPos;
    Process* pTarget = sub_0510f50(UNK_AT(void*, pPlayer, 0x1090), &hitPos, false);
    if (!pTarget) {
        if (pGun && m_4370 && UNK_AT(const U8, pGun, 0x24))
            m_4350 |= 8;
        m_129 = false;
        return;
    }

    Unk_BoxedValue v0 = {}, v1 = {}, v2 = {}, v3 = {};
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pPlayer->m_pHandle, pPlayer->field_8c, 0xbf0420a2, pTarget->m_pHandle, pTarget->field_8c,
                &v0, &v1, &v2, &v3);
    m_4360.m_pRec = pTarget->m_pHandle;
    m_4360.m_id = pTarget->field_8c;
    const float dist = Dist(camPos, hitPos.m);
    m_4374 = dist;
    const float assistDist = pGun ? UNK_AT(const float, pGun, 0x160) * UNK_AT(const float, pGun, 0x60) : 0.0f;
    // One metre of hysteresis on last frame's value.
    bool inRange;
    if (assistDist + 1.0f >= dist && m_128)
        inRange = true;
    else
        inRange = !m_128 && assistDist >= dist;
    m_129 = inRange;
    const float zeroLen = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_setzero_ps()));   // length of a zero vector [V 0x4b8431]

    const Unk_ProcessHandle hWeaponOwner = HandleOf(sub_04ab0c0(m_player));
    Unk_BoxedValue w0 = {}, w1 = {}, w2 = {}, w3 = {};
    sub_0a71ca0(&ret, NULL, 0, 0xe6900951, hWeaponOwner.m_pRec, hWeaponOwner.m_id, &w0, &w1, &w2, &w3);
    const float weaponRange = ret.m_type != 0 ? UNK_AT(const float, &ret, 0) : 0.0f;

    const float limit = pGun ? (float)UNK_AT(const U32, pGun, 0x15c) : 0.0f;
    bool active = inRange && limit >= zeroLen;
    if (!active && !(weaponRange < dist))
        active = AIM_SETTING(const bool, m_player, 0x29);
    m_4358 = active;
    if (!active || !(UNK_AT(const U8, pTarget, 0x144) & 0x20)) {
        m_4360.m_pRec = NULL;
        m_4360.m_id = 0;
        m_4350 = 0;
    } else if (weaponRange >= dist) {
        m_4371 = true;
    } else if (pGun && UNK_AT(const U8, pGun, 0x24)) {
        m_4350 |= 8;
    }
    if (AIM_SETTING(const U8, m_player, 0x28)) {
        MsgSetThreadChannel(2);
        sub_0c84640("Distances: enemy %.2f m  assist %.2f m  weapon range: %.2f m\n", (double)dist, (double)assistDist,
                    (double)weaponRange);
    }
}

// @func 0x004b86f0
float Unk_TargetManager::sub_04b86f0() const
{
    return m_4348;
}

// @func 0x004b8700
// m_4348 follows the largest weight of the living enemies: up at once, down with m_20 per second.
void Unk_TargetManager::sub_04b8700(const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                                    const Unk_Vec4& b)
{
    const float old = m_4348;
    float best = 0.0f;
    for (I32 i = 0; i < m_count; ++i) {
        const Unk_TargetRecord* pRecord = &m_pRecords[i];
        Unk_Targetable* pTarget = sub_07b0890(&pRecord->m_hTarget);
        if (!pTarget)
            continue;
        const Process* pOwner = pTarget->sub_07b0b00();
        if (!pOwner || !sub_04b4ef0(pOwner) || sub_04b6d70(pOwner))
            continue;
        sub_0aaef10(g_179f5d0, NULL);   // result unused [V 0x4b8852]
        const float weight = sub_04b8930(pRecord, pTarget, pSettings, pCam, a, b);
        if (weight > 0.0f)
            best = best > weight ? best : weight;
    }
    const float delta = best - old;
    const float down = -(GetProcessDeltaTime() * pSettings->m_20);
    m_4348 = (delta > down ? delta : down) + m_4348;
    if (m_4348 > 1.0f)
        m_4348 = 1.0f;
    else if (0.0f > m_4348)
        m_4348 = 0.0f;
}

// @func 0x004b8930
// Weight of a target: falls with the screen distance of its spot 2 - spot 1 segment from a - b and
// with the time since it was visible; blends m_18 to m_1c over the distance from the camera.
float Unk_TargetManager::sub_04b8930(const Unk_TargetRecord* pRecord, const Unk_Targetable* pTarget,
                                     const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                                     const Unk_Vec4& b) const
{
    const Unk_FeatureSeg line = ScreenSeg(Lane0(a), Lane1(a), Lane0(b), Lane1(b));
    if (!HasHeadAndBody(pTarget))
        return 0.0f;
    const Unk_Vec4 pos2 = pTarget->m_spots[2].m_pos;
    const Unk_Vec4 pos1 = pTarget->m_spots[1].m_pos;
    float x2, y2, x1, y1;
    sub_0aad640(pCam, &x2, &y2, &pos2);
    sub_0aad640(pCam, &x1, &y1, &pos1);
    const Unk_FeatureSeg seg = ScreenSeg(x2, y2, x1, y1);
    Unk_SegSegResult nearest;
    sub_08dc430(&nearest, &line, &seg);

    const float lo = pSettings->m_00, hi = pSettings->m_04;
    float d = nearest.m_dist > lo ? nearest.m_dist : lo;
    d = d < hi ? d : hi;
    const float screenWeight = 1.0f - (d - lo) / (hi - lo);

    const I32 age = g_156a480->field_a0 - pRecord->m_20;
    const float camLo = pSettings->m_10, camHi = pSettings->m_14;
    float c = Dist(pos1.m, CameraPos(pCam).m);
    c = c > camLo ? c : camLo;
    c = c < camHi ? c : camHi;
    const float blend = (c - camLo) / (camHi - camLo);
    const float distWeight = blend * pSettings->m_1c + (1.0f - blend) * pSettings->m_18;

    const float maxTime = pSettings->m_24;
    float time = (float)age / 300.0f;
    time = time < maxTime ? time : maxTime;
    return (1.0f - time / maxTime) * (screenWeight * distWeight);
}

// @func 0x004b8b20
// Computes the same distances and returns a zero vector.
Unk_Vec4 Unk_TargetManager::sub_04b8b20(const Unk_TargetRecord* pRecord, const Unk_Targetable* pTarget,
                                        const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                                        const Unk_Vec4& b) const
{
    const Unk_FeatureSeg line = ScreenSeg(Lane0(a), Lane1(a), Lane0(b), Lane1(b));
    if (HasHeadAndBody(pTarget)) {
        const Unk_Vec4 pos2 = pTarget->m_spots[2].m_pos;
        const Unk_Vec4 pos1 = pTarget->m_spots[1].m_pos;
        GetProcessDeltaTime();
        GetProcessDeltaTime();
        float x2, y2, x1, y1;
        sub_0aad640(pCam, &x2, &y2, &pos2);
        sub_0aad640(pCam, &x1, &y1, &pos1);
        const Unk_FeatureSeg seg = ScreenSeg(x2, y2, x1, y1);
        Unk_SegSegResult nearest;
        sub_08dc430(&nearest, &line, &seg);
        float s = 0.0f, t = 0.0f;
        sub_04b71f0(&line, &seg, &s, &t);
    }
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x004b8ca0
void Unk_TargetManager::sub_04b8ca0()
{
    m_4358 = false;
    m_4350 = m_4354;
    m_4344 = 1.0f;
}

// @func 0x004b8cc0
void Unk_TargetManager::sub_04b8cc0(bool on)
{
    m_4350 = !on ? m_4350 & ~8u : m_4350 | 8;
}

// @func 0x004b8ce0
void Unk_TargetManager::sub_04b8ce0(bool on)
{
    m_4350 = !on ? m_4350 & ~0x10u : m_4350 | 0x10;
}

// @func 0x004b8d00
void Unk_TargetManager::sub_04b8d00(bool on)
{
    m_4350 = !on ? m_4350 & ~0x20u : m_4350 | 0x20;
}

// @func 0x004b8d20
// Reticle: hit marker flags, then the values for the HUD, or event 0xd8a6f55a (scope view [I]).
void Unk_TargetManager::sub_04b8d20(int32_t screen, float a, float b, float c)
{
    Character* pPlayer = GetPlayer(m_player);
    ProcessWeaponBase* pWeapon = pPlayer ? (ProcessWeaponBase*)UNK_VCALL(void*, pPlayer, 0x718)(pPlayer) : NULL;
    if (sub_04b9020())
        m_4350 |= 4;
    else if (sub_04b90f0())
        m_4350 |= 2;
    else if (sub_04b91c0())
        m_4350 |= 1;

    bool scoped = false;
    if (pPlayer) {
        void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
        const bool blocked = UNK_VCALL(bool, p1088, 0x2f8)(p1088);
        if (pWeapon && !blocked)
            scoped = pWeapon->sub_06c1b40() | (g_15f5110[3] != 0);
    }
    const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158a9b0;
    CameraControl* pCamera = sub_028c7d0(screen, &pConfig);

    if (pWeapon && pWeapon->sub_06c0c30()
        && (pCamera ? (bool)(UNK_VCALL(bool, pCamera, 0x1f0)(pCamera) | scoped) : scoped)) {
        if (pPlayer && !UNK_AT(const U8, pPlayer, 0x1371))
            a = 1.0f;
        else if (!(a > 0.0f))
            return;
        const Unk_ProcessHandle h = HandleOf(sub_04ab0c0(m_player));
        Unk_BoxedValue v0 = {}, v1 = {}, v2 = {}, v3 = {};
        sub_0a72150(NULL, 0, &g_176fe00, 0xd8a6f55a, h.m_pRec, h.m_id, &v0, &v1, &v2, &v3);
        if (!pPlayer || UNK_AT(const I32, pPlayer, 0x1374) == 0)
            return;
        sub_0af4740(g_15ff120 + (U64)UNK_AT(const U32, pPlayer, 0x27d4) * 0x5f0, 0x20);
        sub_0610e20((Unk_GameHud*)(g_15ff120 + (U64)UNK_AT(const U32, pPlayer, 0x27d4) * 0x5f0), m_4350, a, b, c);
    } else {
        if (!pPlayer)
            return;
        sub_0af4740(g_15ff120 + (U64)UNK_AT(const U32, pPlayer, 0x27d4) * 0x5f0, 8);
        const void* pCam = sub_0aa82a0(UNK_AT(const U32, pPlayer, 0x27d4));
        const float focal = UNK_AT(const float, pCam, 0x244) * 1280.0f * 0.5f;
        void* p1098 = UNK_AT(void*, pPlayer, 0x1098);
        const float spread = tanf(UNK_VCALL(float, p1098, 0xd0)(p1098) * 0.0174532924f) * focal;
        sub_0610e20((Unk_GameHud*)(g_15ff120 + (U64)UNK_AT(const U32, pPlayer, 0x27d4) * 0x5f0), m_4350, a, spread, c);
    }
}

// @func 0x004b9020
bool Unk_TargetManager::sub_04b9020() const
{
    const float* pTimes = (const float*)LookupPointer(0xe550ae4b);
    Unk_ProcessFromHandle(m_4378.m_pRec, m_4378.m_id);   // result unused [V 0x4b903a..0x4b90a6]
    if (!m_4392 || !m_4390)
        return false;
    return pTimes[1] > (float)(sub_0a74fc0()->m_frame - m_4388) / 300.0f;
}

// @func 0x004b90f0
bool Unk_TargetManager::sub_04b90f0() const
{
    const float* pTimes = (const float*)LookupPointer(0xe550ae4b);
    Unk_ProcessFromHandle(m_4378.m_pRec, m_4378.m_id);   // result unused
    if (!m_4391 || !m_4390)
        return false;
    return pTimes[1] > (float)(sub_0a74fc0()->m_frame - m_4388) / 300.0f;
}

// @func 0x004b91c0
bool Unk_TargetManager::sub_04b91c0() const
{
    const float* pTimes = (const float*)LookupPointer(0xe550ae4b);
    Unk_ProcessFromHandle(m_4378.m_pRec, m_4378.m_id);   // result unused
    if (!m_4390)
        return false;
    return pTimes[0] > (float)(sub_0a74fc0()->m_frame - m_4388) / 300.0f;
}

// @func 0x004b9290
Unk_ProcessFrames sub_04b9290(const void* pRec)
{
    Unk_ProcessFrames frames;
    frames.m_value = g_156a480->field_58 - ((const Unk_TargetManager*)pRec)->m_4398;
    return frames;
}

// @func 0x004b92b0
Unk_ProcessFrames sub_04b92b0(const void* pRec)
{
    const Unk_TargetManager* pMgr = (const Unk_TargetManager*)pRec;
    Unk_ProcessFrames frames;
    // Original bug [I]: end minus start, limited to at most 0 [V 0x4b92b8].
    frames.m_value = pMgr->m_4398 > pMgr->m_4394 ? 0 : pMgr->m_4398 - pMgr->m_4394;
    return frames;
}

// @func 0x004b92d0
// The player hit pTarget.
void sub_04b92d0(void* pEntry, NetCharacter* pTarget, bool a, bool b)
{
    Unk_TargetManager* pMgr = (Unk_TargetManager*)pEntry;
    const Unk_ProcessHandle h = HandleOf(pTarget);
    pMgr->m_4378.m_pRec = h.m_pRec;
    pMgr->m_4378.m_id = h.m_id;
    const I32 now = sub_0a74fc0()->m_frame;
    pMgr->m_4388 = now;
    if (pTarget && Unk_TypeRecordIsA(pTarget->field_38, g_156feb0))
        pMgr->m_438c = now;
    pMgr->m_4391 = a;
    pMgr->m_4392 = b;
    pMgr->m_4390 = (UNK_AT(const U8, pTarget, 0x144) >> 5) & 1;   // original bug: no NULL test [V 0x4b9358]
}

// @func 0x004b9380
bool Unk_TargetManager::sub_04b9380(const Unk_ProcessFrames& time) const
{
    const Clock* clock = sub_0a74fc0();
    const I32 frames = time.m_value;
    const I32 now = clock->m_frame;
    if (now < frames)
        return false;
    return now - m_438c < frames;
}

// @func 0x004b93b0
bool sub_04b93b0(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_1645530) || Unk_TypeRecordIsA(p->field_38, g_1575760);
}

// @func 0x004b9410
bool Unk_14ba2d8::vf_10(const Unk_TargetRecord* pRecord)
{
    return !pRecord || pRecord->m_state == 0;
}
