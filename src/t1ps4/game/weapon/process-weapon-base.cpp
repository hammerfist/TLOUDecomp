// process-weapon-base.cpp
//
// TU 684 (0x6be870..0x6c7bce, 191 functions).  Reconstruction by play-1.
// Original path (assert file string, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-weapon-base.cpp
//
// ProcessWeaponBase: NdAttachableObject subclass (vtable 0x14d45e8, 237 slots, sizeof 0x760), the base
// of the firearms, melee weapons, bombs and mines.  It owns
//  - the weapon id (+0x6e4), the upgrade levels (+0x700) and the lookups by id: the definition table
//    (g_1610348), the gameplay maps (g_1610360 single player, g_1610378 / g_1610390 network) and the
//    upgrade table (DC 0x1ff2f208, network 0xdd82985a); most functions of the TU are one lookup with an
//    upgrade override and a default;
//  - a joint-modifier set (+0x728) holding the weapon modifier (type 5);
//  - one continuous particle effect (+0x718) attached to a joint of the definition;
//  - the interact control (+0x750, class Unk_14d4db0): pick-up in single player and over the network;
//  - the states "Active", "Dropped", "NetDropped" and "BrokenBase" (all [N], static initialiser).
// The weapon name printed by the messages is always "" (stripped in this build).
//
// Layout, data records and prototypes: unk/game-weapon.h (section play-1).  Names with image evidence:
// ProcessWeaponBase and its states; ComputeAccuracy, GetWeaponHolsterOffset, GetWeapon2ndHolsterOffset,
// PostAnimUpdate_Async, DetermineAvailability, GetHudAmmoCount, RequestInteract, OnInteract,
// RequestNetInteract, OnNetInteract (assert function names).  Everything else is a placeholder; roles [I].
#include <stddef.h>
#include <stdint.h>

#include "compat/math.h"            // _FSin
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"            // g_1524a70, g_156a480, sub_0c84610, sub_0c84a70
#include "unk/level.h"              // sub_079f700
#include "unk/memory.h"             // sub_0c6f700
#include "unk/msg.h"                // sub_0c84ff0
#include "unk/simd-vec.h"           // UnkV_*
#include "unk/ndlib-util.h"         // BoxedValue helpers, sub_0bedd70, sub_0c810b0
#include "unk/corelib-memory.h"     // sub_0c81190
#include "unk/bound-frame.h"        // Locator, BoundFrame, UnkQ_*
#include "unk/script.h"             // LookupPointer, Unk_DcMap, sub_0bc4820, sub_0bbdbf0, sub_0be8610
#include "unk/state-script.h"       // Unk_ScriptPointer, Unk_SsAnimateParams, sub_0776d40
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/particle-ngen.h"      // sub_08ce360
#include "unk/ndphys.h"             // rigid bodies, cast job
#include "unk/anim-layer.h"         // simple layer instances, attach points
#include "unk/joint-modifiers.h"
#include "unk/gamelib-script.h"     // sub_07dea90, sub_07e00e0, sub_0a053b0
#include "unk/ndlib-fx.h"           // sub_09c78a0
#include "unk/sfx-process.h"        // Unk_SfxSpawnInfo, sub_0702e10
#include "unk/camera.h"
#include "unk/ai-controller.h"      // sub_006dc00
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/game-interactable.h"  // g_15198f8
#include "unk/game-weapon.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define WEAPON_BASE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-weapon-base.cpp"

// Field at a raw offset of an object whose class is not declared (or does not name the field).
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))
// Virtual call through a raw slot.
#define UNK_VCALL(R, obj, off, ...) ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

static_assert(offsetof(Unk_WeaponDefinition, m_effectOffset) == 0x60, "weapon definition +0x60");
static_assert(offsetof(Unk_WeaponDefinition, m_p78) == 0x78, "weapon definition +0x78");
static_assert(offsetof(Unk_WeaponDefinition, m_pAnimInfo) == 0xa0, "weapon definition +0xa0");
static_assert(offsetof(Unk_WeaponDefinition, m_c8) == 0xc8, "weapon definition +0xc8");
static_assert(offsetof(Unk_WeaponAnimInfo, m_88) == 0x88, "weapon anim record +0x88");
static_assert(offsetof(Unk_WeaponDef78, m_f4) == 0xf4, "weapon record 78 +0xf4");
static_assert(offsetof(Unk_WeaponFirearmInfo, m_ammoId) == 0x70, "firearm record +0x70");
static_assert(offsetof(Unk_WeaponFirearmInfo, m_120) == 0x120, "firearm record +0x120");
static_assert(offsetof(Unk_WeaponFirearmInfo, m_1b8) == 0x1b8, "firearm record +0x1b8");
static_assert(offsetof(Unk_WeaponGameplayDef, m_pBreak) == 0x30, "gameplay record +0x30");
static_assert(sizeof(Unk_WeaponUpgradeLevel) == 0x20, "upgrade level size");
static_assert(sizeof(Unk_WeaponUpgrades) == 0x10, "upgrades size");
static_assert(sizeof(Unk_WeaponItemInfo) == 0x28, "item info size");
static_assert(sizeof(Unk_14d4db0) == 0x68, "interact control size");
static_assert(sizeof(ProcessWeaponBase::Active) == 0x18, "Active size");
static_assert(sizeof(ProcessWeaponBase::Dropped) == 0x20, "Dropped size");
static_assert(sizeof(ProcessWeaponBase::NetDropped) == 0x20, "NetDropped size");
static_assert(sizeof(ProcessWeaponBase::BrokenBase) == 0x18, "BrokenBase size");

// Initialised by the static initialiser below (the constructors are inlined there).
// Weapon definitions and the gameplay maps.  Internal linkage: only this TU refers to them, and it
// addresses them directly [V 0x6be9d6].
static U32               g_1610340;   // [V] 0; not referenced otherwise
static Unk_ScriptPointer g_1610348;   // DC hash table 0x61d589d9
static Unk_ScriptPointer g_1610360;   // DC map 0xb4ca46a6 (single player)
static Unk_ScriptPointer g_1610378;   // DC map 0x50cf921f (network games)
static Unk_ScriptPointer g_1610390;   // DC map 0x8921b9b7 (network games with sub_03eb200)
U8                g_16103a8;   // UNRESOLVED: only read here (0x6c2bd8); writer not found in this TU
Unk_TypeRecord    g_16103b0;
Unk_StateRecord   g_1610440;
Unk_StateRecord   g_1610460;
Unk_StateRecord   g_1610480;
Unk_StateRecord   g_16104a0;

// ---------------------------------------------------------------------------------------------------
// Inlined helpers (INFERRED; identical code at every use).
// ---------------------------------------------------------------------------------------------------
enum UnkWeaponUpgradeType   // names: table 0x14d4ff0
{
    kUpgradeReloadSpeed = 0, kUpgradeFireRate = 1, kUpgradeClipCapacity = 2, kUpgradeRecoil = 3,
    kUpgradeSpread = 4, kUpgradeScope = 5, kUpgradeArmorPiercing = 6, kUpgradeRange = 7,
    kUpgradePower = 8, kUpgradeDrawSpeed = 9, kUpgrade10 = 10
};

// Table 0x14d4ff0 [N].
// The switch is lowered to a relro name table (cmp 9; ja; movsxd).
static inline const char* UpgradeName(I32 type)
{
    switch (type) {
    case 0: return "relod-speed";
    case 1: return "fire-rate";
    case 2: return "clip-capacity";
    case 3: return "recoil";
    case 4: return "spread-mult";
    case 5: return "scope";
    case 6: return "armor-piercing";
    case 7: return "range";
    case 8: return "power-mult";
    case 9: return "draw-speed-mult";
    default: return "<unknown>";
    }
}

static inline bool IsNetGame() { return g_15dee08[0x32] != 0; }
static inline bool UseAltAnimInfo() { return g_15f5110[0x2fc] != 0; }   // role UNRESOLVED [V 0x6bf1d6]

static inline const Unk_WeaponDefinition* GetDefinition(U32 id)
{
    const Unk_DcHashTable* pTable = (const Unk_DcHashTable*)Unk_ScriptPointerGet(&g_1610348);
    return pTable ? (const Unk_WeaponDefinition*)sub_0bbdbf0(pTable, id) : NULL;
}

static inline const Unk_WeaponAnimInfo* SelectAnimInfo(const Unk_WeaponDefinition* pDef)
{
    if (UseAltAnimInfo() && pDef->m_pAnimInfoAlt)
        return pDef->m_pAnimInfoAlt;
    if (IsNetGame() && pDef->m_pAnimInfoNet)
        return pDef->m_pAnimInfoNet;
    return pDef->m_pAnimInfo;
}
static inline const Unk_WeaponAnimInfo* GetAnimInfo(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    return pDef ? SelectAnimInfo(pDef) : NULL;
}
static inline const Unk_WeaponDef78* GetDef78(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    return pDef ? pDef->m_p78 : NULL;
}
static inline bool HasDef78(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    return pDef && pDef->m_p78 != NULL;
}

static inline const Unk_WeaponGameplayDef* GetGameplay(U32 id)
{
    const Unk_DcMap* pMap = sub_06bee50();
    return pMap ? (const Unk_WeaponGameplayDef*)sub_0bc4820(pMap, id) : NULL;
}
static inline const Unk_WeaponFirearmInfo* GetFirearm(U32 id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef ? pDef->m_pFirearm : NULL;
}

static inline const Unk_WeaponUpgradeData* GetUpgradeData(U32 id)
{
    // Q14: one lookup per branch; the original loads each id in its own block (je/jmp), which the
    // single call with a conditional id does not give.
    const Unk_DcHashTable* pTable;
    if (IsNetGame())
        pTable = (const Unk_DcHashTable*)LookupPointer(0xdd82985a);
    else
        pTable = (const Unk_DcHashTable*)LookupPointer(0x1ff2f208);
    return pTable ? (const Unk_WeaponUpgradeData*)sub_0bbdbf0(pTable, id) : NULL;
}
// Level limited to the number of levels the list defines (low byte of the count).
static inline signed char ClampLevel(const Unk_WeaponUpgradeData* pData, signed char level, I32 type)
{
    const Unk_WeaponUpgradeList* pList = &pData->m_types[type];
    if (level > pList->m_count) {
        sub_0776d40(&g_1642b90, "The upgrade %s level %i for weapon %s is higher than the actual number of defined upgrade levels!\n",
                    UpgradeName(type), level, "");
        level = pList->m_count;
    }
    return level;
}
// The level's record, or NULL when the weapon is not upgraded (the level entry is read in place).
static inline const void* FindUpgradeRecord(U32 id, I32 type, signed char level)
{
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, type);
        if (level > 0)
            return pData->m_types[type].m_pLevels[level - 1].m_pData;
    }
    return NULL;
}
static inline float FindUpgradeValue(U32 id, I32 type, signed char level)
{
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, type);
        if (level > 0)
            return pData->m_types[type].m_pLevels[level - 1].m_08;
    }
    return 0.0f;
}
static inline float PositiveOrOne(float f) { return 0.0f < f ? f : 1.0f; }

static inline Process* HolderOf(const ProcessWeaponBase* p)
{
    return Unk_ProcessFromHandle(p->field_3e0, p->field_3e8);
}
// The holder when it is a player (type record g_15e19e0).
static inline Process* PlayerHolderOf(const ProcessWeaponBase* p)
{
    Process* pHolder = HolderOf(p);
    return pHolder && Unk_TypeRecordIsA(pHolder->field_38, g_15e19e0) ? pHolder : NULL;
}
static inline Unk_ProcessHandle HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

static inline __m128 ToParentSpace(const Locator* pSpace, __m128 posWs)
{
    return UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(posWs, pSpace->m_pos.m));
}
static inline __m128 Normalize(__m128 v, __m128 fallback)
{
    // Q14: Dot3P reproduces the original's add operand order.
    return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), fallback);
}

// Sends `msg` with one pointer parameter of the given type and returns at once; the response is dropped.
static inline void SendPointerEvent(const Unk_ProcessHandle& sender, StringId32 msg, const Process* pTarget,
                                    U32 type, void* pParam)
{
    Unk_BoxedValue ret, p0, p1, p2, p3;
    p0.m_type = type;
    sub_0becb40((void**)&p0.m_value, pParam);
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    sub_0a71ca0(&ret, sender.m_pRec, sender.m_id, msg, pTarget->m_pHandle, pTarget->field_8c, &p0, &p1, &p2, &p3);
}

// Event::GetParam / Event::PushParam (ndlib/process/event.h).
static inline const Unk_BoxedValue* EventParam(const Unk_Event* pEvent, I32 index)
{
    return pEvent->m_numParams > index ? &pEvent->m_params[index] : &g_17697c0;
}
static inline void PushParam(Unk_Event* pEvent, const Unk_BoxedValue& v)
{
    if (pEvent->m_numParams >= 0x40)
        RECON_ASSERT_FAIL("m_numParams < kMaxFixedParams", "../../shared/src\\ndlib/process/event.h",
                          "PushParam", "", 0xb8);
    pEvent->m_params[pEvent->m_numParams] = v;
    pEvent->m_numParams++;
}
static inline Unk_BoxedValue BoxBool(bool b)
{
    Unk_BoxedValue v;
    *(bool*)&v.m_value = b;   // the other bytes stay uninitialised, as in the original [V 0x6c7203]
    v.m_type = 1;
    return v;
}
static inline Unk_BoxedValue BoxPointer(void* p, U32 type)
{
    Unk_BoxedValue v;
    v.m_type = type;
    sub_0becb40((void**)&v.m_value, p);
    return v;
}

static inline Unk_CompositeBodyBodies* BodiesOf(const NdGameObject* p)
{
    return (Unk_CompositeBodyBodies*)p->field_210;
}

static inline void SetInteractEnabled(ProcessWeaponBase* p, bool enable)
{
    p->m_pInteractCtrl->sub_07af250(enable, false);
}

// Checked downcast to ProcessWeaponBase.
static inline ProcessWeaponBase* AsWeapon(const void* p)
{
    return p && Unk_TypeRecordIsA(((const Process*)p)->field_38, &g_16103b0) ? (ProcessWeaponBase*)p : NULL;
}

// ---------------------------------------------------------------------------------------------------
// Casts, spawning, lookups by id
// ---------------------------------------------------------------------------------------------------

// @func 0x006be870
ProcessWeaponBase* sub_06be870(Process* p)
{
    ProcessWeaponBase* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_16103b0))
        pResult = (ProcessWeaponBase*)p;
    return pResult;
}

// @func 0x006be8b0
const ProcessWeaponBase* sub_06be8b0(const Process* p)
{
    const ProcessWeaponBase* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, &g_16103b0))
        pResult = (const ProcessWeaponBase*)p;
    return pResult;
}

// @func 0x006be8f0
// Spawns the weapon process of the definition (default type 0x9df97f47) under the attach tree.
Process* sub_06be8f0(Unk_WeaponSpawnData* pSpawn)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(pSpawn->m_78);
    Unk_SpawnInfo_14ed1f0 info(pDef ? pDef->m_processType : 0x9df97f47, g_1769bb0.field_f8);
    info.field_28 = pSpawn;
    info.field_60 = *(const U32*)&pSpawn->m_50;
    return sub_0a80bb0(&info, NULL);
}

// @func 0x006be9d0
const Unk_NetWeaponDef* sub_06be9d0(U32 id)
{
    return (const Unk_NetWeaponDef*)GetDefinition(id);
}

// @func 0x006bea30
// `dir` turned around its up and right axes by two independent random angles in [-perturb, perturb]
// degrees.
Unk_Vec4 ComputeAccuracy(const Unk_Vec4& dir, float perturb)
{
    if (perturb > 0.0f) {
        const float range = perturb + perturb;
        const __m128 d = dir.m;
        const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        const __m128 xyzMask = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0));

        float angle = sub_0c6f700() * range - perturb;
        // right = normalize(up x dir), up2 = normalize(dir x right)
        __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(d, 9), up), _mm_mul_ps(d, _mm_permute_ps(up, 9)));
        __m128 right = _mm_permute_ps(t, 9);
        right = _mm_mul_ps(right, UnkV_RsqrtNR(UnkV_Dot3(right, right)));
        t = _mm_sub_ps(_mm_mul_ps(d, _mm_permute_ps(right, 9)), _mm_mul_ps(_mm_permute_ps(d, 9), right));
        __m128 up2 = _mm_permute_ps(t, 9);
        up2 = _mm_mul_ps(up2, UnkV_RsqrtNR(UnkV_Dot3(up2, up2)));

        float half = angle * 0.0174532924f * 0.5f;
        __m128 s = _mm_mul_ps(_mm_set1_ps(_FSin(half, 0)), _mm_and_ps(up2, xyzMask));
        __m128 q0 = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), s, 7);
        q0 = _mm_mul_ps(q0, UnkV_RsqrtNR(UnkV_Dot4(q0, q0)));

        angle = sub_0c6f700() * range - perturb;
        half = angle * 0.0174532924f * 0.5f;
        s = _mm_mul_ps(_mm_set1_ps(_FSin(half, 0)), _mm_and_ps(right, xyzMask));
        __m128 q1 = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), s, 7);
        q1 = _mm_mul_ps(q1, UnkV_RsqrtNR(UnkV_Dot4(q1, q1)));

        Unk_Vec4 r;
        r.m = UnkQ_Rotate(UnkQ_Mul(q0, q1), dir.m);
        return r;
    }
    RECON_ASSERT(perturb == 0.0f, "perturb == 0.0f", WEAPON_BASE_FILE, "ComputeAccuracy", 0x52);
    return dir;
}

// @func 0x006bedd0
const void* sub_06bedd0(U32 id)
{
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(0x524a3ca6);
    return pMap ? (const void*)sub_0bc4820(pMap, id) : NULL;
}

// @func 0x006bee00
const Unk_DcHashTable* sub_06bee00()
{
    return (const Unk_DcHashTable*)Unk_ScriptPointerGet(&g_1610348);
}

// @func 0x006bee50
const Unk_DcMap* sub_06bee50()
{
    if (IsNetGame())
        return sub_06bef70();
    return (const Unk_DcMap*)Unk_ScriptPointerGet(&g_1610360);
}

// @func 0x006bef70
const Unk_DcMap* sub_06bef70()
{
    Unk_ScriptPointer* pMap = sub_03eb200(g_15d5d40) ? &g_1610390 : &g_1610378;
    return (const Unk_DcMap*)Unk_ScriptPointerGet(pMap);
}

// @func 0x006bf030
// Calls fn(id, record, pData) for every weapon of the gameplay map until it returns false.
void sub_06bf030(Unk_WeaponDefVisitFn fn, void* pData)
{
    const Unk_DcMap* pMap = sub_06bee50();
    if (pMap == NULL)
        return;
    for (I64 i = 0; i < pMap->m_count; i++) {
        const U32 id = pMap->m_keys[i];
        if (id == 0)
            continue;
        void* pRecord = (void*)pMap->m_values[i];
        if (pRecord != NULL && !fn(id, pRecord, pData))
            return;
    }
}

// @func 0x006bf0a0
void* sub_06bf0a0(uint32_t id)
{
    return (void*)GetDef78(id);
}

// @func 0x006bf110
const void* sub_06bf110(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    return pDef ? pDef->m_p88 : NULL;
}

// @func 0x006bf180
const Unk_WeaponAnimInfo* sub_06bf180(U32 id)
{
    return GetAnimInfo(id);
}

// @func 0x006bf230
const Unk_NetWeaponInfo* sub_06bf230(StringId32 id)
{
    return (const Unk_NetWeaponInfo*)GetGameplay(id);
}

// @func 0x006bf260
void* sub_06bf260(U32 id)
{
    return (void*)GetFirearm(id);
}

// @func 0x006bf2a0
void* sub_06bf2a0(uint32_t id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef ? pDef->m_08 : NULL;
}

// @func 0x006bf2e0
void* sub_06bf2e0(U32 id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef ? pDef->m_10 : NULL;
}

// @func 0x006bf320
const I32* sub_06bf320(StringId32 id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef ? pDef->m_18 : NULL;
}

// @func 0x006bf360
const Unk_WeaponBreakInfo* sub_06bf360(U32 id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef ? pDef->m_pBreak : NULL;
}

// @func 0x006bf3a0
I32 sub_06bf3a0(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    return pDef ? pDef->m_0c : 0;
}

// @func 0x006bf410
bool sub_06bf410(U32 id)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(id);
    return pDef && pDef->m_10 != NULL;
}

// ---------------------------------------------------------------------------------------------------
// ProcessWeaponBase
// ---------------------------------------------------------------------------------------------------

// @func 0x006bf450 sym=_ZN17ProcessWeaponBaseD1Ev
// @func 0x006bf4b0 sym=_ZN17ProcessWeaponBaseD0Ev
ProcessWeaponBase::~ProcessWeaponBase()
{
    if (m_pJointModifiers) {
        sub_0a0d040(m_pJointModifiers);
        delete m_pJointModifiers;
        m_pJointModifiers = NULL;
    }
}

// @func 0x006bf510
// Init.  With spawn data (a weapon given to a character) the fields come from it; a weapon placed by a
// level spawner gets its own spawn data, the weapon id from the spawner (key 0xd862a057), its type id or
// the DC map 0x4077a4a4.
I32 ProcessWeaponBase::vf_60(Unk_ProcessSpawnInfo* pInfoBase)
{
    Unk_SpawnInfo_14ed1f0* pInfo = (Unk_SpawnInfo_14ed1f0*)pInfoBase;

    field_3d0 = 0;
    m_weaponId = 0;
    field_712 = 0xff;
    m_748 &= 0xfc44;
    field_54c |= 0x10;
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
    m_pJointModifiers = NULL;
    field_734 = 0;
    m_breakDir.m = _mm_setzero_ps();
    m_breakSpeed = 0.0f;

    Unk_WeaponSpawnData* pSpawn = (Unk_WeaponSpawnData*)pInfo->field_28;
    bool placed = false;
    if (pSpawn == NULL) {
        if (pInfo->field_58 == NULL)
            return 0xcf10002;
        Unk_AllocContext context;
        context.field_00 = 0xb;
        pSpawn = new (sub_0c81190(0xc0, &context)) Unk_WeaponSpawnData;

        const I32 defCount = -1;
        pSpawn->m_7c = UNK_VCALL(I32, pInfo, 0x10, StringId32, const I32*)(pInfo, 0x28d45312, &defCount);
        *(U32*)&pSpawn->m_50 = pInfo->field_60;

        const Unk_DcHashTable* pTable = (const Unk_DcHashTable*)Unk_ScriptPointerGet(&g_1610348);
        const U32 defId = 0;
        pSpawn->m_78 = UNK_VCALL(U32, pInfo, 0x20, StringId32, const U32*)(pInfo, 0xd862a057, &defId);
        if (pSpawn->m_78 == 0) {
            const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(0x4077a4a4);
            if (sub_0bbdbf0(pTable, pInfo->m_type)) {
                pSpawn->m_78 = pInfo->m_type;
            } else {
                const U32* pId = (const U32*)sub_0bc4820(pMap, pInfo->sub_0a6ecf0());
                if (pId)
                    pSpawn->m_78 = *pId;
            }
        }
        placed = true;
        pSpawn->m_40 = 0;
        pSpawn->m_48 = 0;
        pSpawn->m_5c = 0x19d64d2a;
        pSpawn->m_58 = 0x61a48e01;
        UNK_AT(U8, pSpawn, 0x60) = 0;
        UNK_AT(U8, pSpawn, 0x8a) = 0;
        pInfo->field_28 = pSpawn;
    }

    if (UNK_AT(bool, pSpawn, 0x89)) {
        m_748 |= 1;
        m_flags |= 0x40000;
    }
    m_748 = (m_748 & ~4) | (UNK_AT(U8, pSpawn, 0x8b) << 2);
    m_weaponId = pSpawn->m_78;
    {
        Unk_ScriptPointer script;
        script.m_ptr = NULL;
        script.m_loadCount = -1;
        script.m_id = m_weaponId;
        script.m_pInfo = NULL;
        sub_002e8f0(&script);
        m_script.m_ptr = script.m_ptr;
        m_script.m_id = script.m_id;
        m_script.m_pInfo = script.m_pInfo;
        m_script.m_loadCount = script.m_loadCount;
    }
    field_712 = pSpawn->m_a2;

    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (pDef == NULL) {
        char text[0x100];
        sub_006dc00(text, "ProcessWeaponBase::Init: weapon def lookup failed for '%s'\n", "");
        sub_0c84610(6);
        sub_0c84a70(text);            // the text is passed as the format string
        sub_0a7f2f0(this, text);
        return 0xcf10002;
    }

    U32 artId = StringToStringId(pDef->m_pArtName, true);
    *(U32*)&pSpawn->m_50 = artId;
    field_3d0 = artId;
    if (IsNetGame() && pDef->m_28 != 0) {
        artId = pDef->m_28;
        *(U32*)&pSpawn->m_50 = artId;
        field_3d0 = artId;
    }
    sub_0a7f3f0(this, sub_079f700(g_1524a70.field_48, artId));
    const I32 result = NdAttachableObject::vf_60(pInfo);
    if (result > 0)
        return result;

    m_effectJoint = -1;
    if (pDef->m_effectJoint != 0) {
        const I16 joint = sub_09c78a0(sub_07dea90(this), pDef->m_effectJoint);
        m_effectJoint = joint;
        if (joint < 0)
            sub_0bedd70("Invalid continuous particle joint %s for weapon %s\n", "", "");
    }
    vf_730(pSpawn->m_a0, pSpawn->m_a4[2]);
    m_upgrades = *(const Unk_WeaponUpgrades*)&pSpawn->m_90;
    sub_06bfc60();

    m_pInteractCtrl = vf_760();
    m_pInteractCtrl->vf_b0(this, pInfo, 0x8ab68ecb, false, false);
    m_pInteractCtrl->sub_07af250(placed, false);
    if (placed && vf_658() != 0)
        sub_0909670((RigidBody*)vf_658(), 12);

    Unk_JointModifiers* pModifiers = (Unk_JointModifiers*)operator new(0xd8);
    sub_0a0cec0(pModifiers);
    m_pJointModifiers = pModifiers;
    Unk_JointModifiers* pTarget = (Unk_JointModifiers*)vf_308();
    void* pAnimData = sub_07dea90(this);
    U8* pRecord = (U8*)sub_0c810b0(0x30, 4);
    UNK_AT(U8*, pAnimData, 0x148) = pRecord;
    _mm_storeu_ps((float*)pRecord, _mm_setzero_ps());
    UNK_AT(U64, pRecord, 0x10) = 0;
    sub_0a0d150(pTarget, 5, sub_0206c40(this, UNK_AT(Unk_JointModRecord*, pAnimData, 0x148)));
    UNK_AT(U32, UNK_AT(U8*, pAnimData, 0x148), 0x18) = 0;
    sub_0a0cf20(m_pJointModifiers, this);

    if (g_15198f8.sub_00727f0() <= 3) {
        U32 shimmerId = 0x623fda49;
        const Unk_WeaponDefinition* pShimmerDef = GetDefinition(m_weaponId);
        if (pShimmerDef)
            shimmerId = pShimmerDef->m_shimmerId;
        shimmerId = UNK_VCALL(U32, pInfo, 0x20, StringId32, const U32*)(pInfo, 0xbe2ac4b1, &shimmerId);
        sub_07dde20(this, shimmerId, true);
        sub_07ddf80(this, 0.0f);
    }
    m_animId = sub_06bfcd0();
    return 0;
}

// @func 0x006bfbf0
const Unk_WeaponDef* sub_06bfbf0(void* pWeapon)
{
    return (const Unk_WeaponDef*)GetDefinition(((ProcessWeaponBase*)pWeapon)->m_weaponId);
}

// @func 0x006bfc60
// The definition is dereferenced without a test.
void ProcessWeaponBase::sub_06bfc60()
{
    if (GetDefinition(m_weaponId)->m_70 && sub_06c49d0(m_weaponId, &m_upgrades))
        sub_06c0730();
}

// @func 0x006bfcd0
U32 ProcessWeaponBase::sub_06bfcd0()
{
    Unk_ScopedProcessWriteLock lock("", 0, "");
    // The handle is resolved twice for each test.
    const bool heldByNpc = HolderOf(this) && Unk_TypeRecordIsA(HolderOf(this)->field_38, g_156feb0);
    const bool heldBy15c2338 = HolderOf(this) && Unk_TypeRecordIsA(HolderOf(this)->field_38, g_15c2338);
    const Unk_WeaponDef78* p78 = GetDef78(m_weaponId);
    if (heldByNpc)
        return p78 ? p78->m_04 : 0x41c84248;
    if (!heldBy15c2338) {
        const I32 ammo = vf_6b8();
        if (p78 && ammo == 0 && p78->m_10 != 0)
            return p78->m_10;
    }
    return sub_06c6420();
}

static inline void RelocatePointer(void** pp, I64 delta, uintptr_t lo, uintptr_t hi)
{
    const uintptr_t p = (uintptr_t)*pp;
    if (p < hi && p >= lo && p != 0)
        *pp = (void*)(p + delta);
}

// @func 0x006bffc0
void ProcessWeaponBase::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pInteractCtrl) {
        m_pInteractCtrl->vf_18(delta, lo, hi);
        RelocatePointer((void**)&m_pInteractCtrl, delta, lo, hi);
    }
    NdAttachableObject::vf_10(delta, lo, hi);
    if (m_pJointModifiers)
        sub_0a0d200(m_pJointModifiers, delta, lo, hi);
    RelocatePointer((void**)&m_pJointModifiers, delta, lo, hi);
}

// @func 0x006c0070
void ProcessWeaponBase::vf_78(Unk_Event* pEvent)
{
    // The result is not used.
    sub_049c950(sub_07dbfd0(Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid)));

    switch (pEvent->m_message) {
    case 0x2408dcdc:
    case 0x3c757360:
        *(U32*)&pEvent->m_response.m_value = m_weaponId;
        pEvent->m_response.m_type = 3;
        return;
    case 0x271af020:
        if (m_748 & 0x80)
            return;
        if (GetDefinition(m_weaponId)->m_70)
            sub_06c0730();
        break;
    case 0x2860fe03:
        sub_06c0730();
        return;
    case 0xf749ecc6:
        m_748 &= ~2;
        field_54c = (field_54c & 0xfffc) | 1;
        vf_58();
        return;
    case 0x09a3f435:
        m_animId = 0;
        break;
    case 0x18d489fd:
        m_748 |= 2;
        return;
    case 0x3e1b51c0:
        m_744 = field_b0->m_frame;
        m_animId = sub_06bfcd0();
        return;
    case 0x75457f95: {
        // Restart the current animation when its loop flag no longer fits the holder.
        const U32 animId = m_animId;
        Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
        if (pLayer && sub_09b5ef0(pLayer)) {
            const bool loops = sub_09e03b0(sub_09b5ef0(pLayer));
            if (sub_06c0650() != loops) {
                Unk_SsAnimateParams params;
                params.m_fadeIn = 0.2f;
                params.m_animId = sub_09b5ef0(pLayer)->m_name;
                params.m_flags = (params.m_flags & ~1) | sub_06c0650();
                params.m_startPhase = sub_09e0140(sub_09b5ef0(pLayer));
                SendPointerEvent(HandleOf(GetContextProcess()), 0x9a3f435, this, 0xf, &params);
            }
        }
        m_animId = animId;
        return;
    }
    case 0xb101e4f1: {
        const Unk_WeaponAnimInfo* pAnim = GetAnimInfo(m_weaponId);
        if (pAnim == NULL)
            return;
        U32 animId;
        if (pEvent->m_numParams > 0 &&
            (sub_0becf70(Unk_AsBoxed(&pEvent->m_params[0]), 0) == 1 ||
             sub_0becf70(Unk_AsBoxed(EventParam(pEvent, 0)), 0) == 3))
            animId = pAnim->m_60;
        else
            animId = pAnim->m_30;
        if (m_animId != animId) {
            m_animId = animId;
            m_744 = field_b0->m_frame;
        }
        return;
    }
    case 0xf57ba7ff:
        sub_08ce0a0(g_16970f0, &m_particle, false);
        break;
    default:
        break;
    }
    NdAttachableObject::vf_78(pEvent);
}

// @func 0x006c05a0
const Unk_WeaponAnimInfo* ProcessWeaponBase::sub_06c05a0()
{
    return GetAnimInfo(m_weaponId);
}

// @func 0x006c0650
bool ProcessWeaponBase::sub_06c0650()
{
    Process* pPlayer = PlayerHolderOf(this);
    if (pPlayer == NULL)
        return false;
    void* pInventory = UNK_AT(void*, pPlayer, 0x1088);
    return UNK_VCALL(I32, pInventory, 0x2a8)(pInventory) == 0;
}

// Particle reference still alive: the first dword of the instance is its generation [V 0x6c0736].
static inline bool ParticleAlive(const Unk_ParticleRef& ref)
{
    if (ref.m_p == NULL || ref.m_gen == 0)
        return false;
    const U32* pInstance = *(const U32* const*)ref.m_p;
    return pInstance != NULL && *pInstance == ref.m_gen;
}

// @func 0x006c0730
void ProcessWeaponBase::sub_06c0730()
{
    if (ParticleAlive(m_particle) || m_effectJoint < 0)
        return;
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (pDef == NULL || pDef->m_effectJoint == 0 || pDef->m_effectId == 0)
        return;
    if (!pDef->m_71 && (m_748 & 1))
        return;
    if (pDef->m_70 && !(m_748 & 0x200) && !sub_06c49d0(m_weaponId, &m_upgrades))
        return;

    const Locator* pJoint = sub_09f6a80((void*)((U8*)sub_07dea90(this) + 0x28), m_effectJoint);
    BoundFrame frame(*pJoint, Unk_Binding());
    // The offset is added without the joint's rotation (sub_06c0ca0 applies it each frame).
    frame.m_loc.m_pos.m = _mm_add_ps(frame.m_loc.m_pos.m, pDef->m_effectOffset.m);
    m_particle = sub_08cffe0(g_16970f0, &frame, pDef->m_effectId, NULL, 0, WEAPON_BASE_FILE, 0x26a);
    if (m_particle.m_p == NULL || m_particle.m_gen == 0)
        return;
    Unk_PartEffectParam param;
    param.m_type = 2;
    param.m_id = 0x9c24e4aa;
    param.m_value = IsNetGame() ? 1.0f : 0.0f;
    sub_08ce360(g_16970f0, &m_particle, &param, 1);
    if (pDef->m_74 >= 1.0f)
        sub_08ce1a0(g_16970f0, &m_particle, 0x67379a61, 1.0f);
}

// @func 0x006c0960
void ProcessWeaponBase::sub_06c0960()
{
    sub_08ce0a0(g_16970f0, &m_particle, false);
}

// @func 0x006c0980
// Limits *pPos to what the holder reaches when moving there from the last good position (or from
// where the body was one frame ago).  The height (y, holder's space) is kept.
void ProcessWeaponBase::sub_06c0980(Unk_Vec4* pPos)
{
    Process* pHolder = sub_0866f30(HolderOf(this));
    if (pHolder == NULL)
        return;
    const float dt = UNK_AT(float, g_156a480, 0x60);
    const Locator* pSpace = ((NdGameObject*)pHolder)->m_boundFrame.GetParentSpace();

    Unk_Vec4 to;
    to.m = ToParentSpace(pSpace, pPos->m);
    __m128 last;
    if (m_748 & 8) {
        last = m_6a0.m;
    } else {
        const __m128 posWs = pPos->m;
        const Unk_Vec4 velocity = sub_0909b20((const RigidBody*)vf_658());
        last = _mm_sub_ps(posWs, _mm_mul_ps(_mm_set1_ps(dt), velocity.m));
    }
    Unk_Vec4 from;
    from.m = ToParentSpace(pSpace, last);
    Unk_Vec4 reached;
    if (sub_0871150(pHolder, &reached, &from, &to, true)) {
        const __m128 p = _mm_blend_ps(reached.m, to.m, 2);
        pPos->m = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, p), pSpace->m_pos.m);
    }
}

// @func 0x006c0c00
bool ProcessWeaponBase::sub_06c0c00()
{
    return (m_748 & 0x200) || sub_06c49d0(m_weaponId, &m_upgrades);
}

// @func 0x006c0c30
bool ProcessWeaponBase::sub_06c0c30()
{
    return sub_06c49d0(m_weaponId, &m_upgrades);
}

// @func 0x006c0c50
void ProcessWeaponBase::sub_06c0c50(bool on)
{
    m_748 = (m_748 & ~0x200) | (on << 9);
    if (on)
        sub_06c0730();
    else
        sub_08ce0a0(g_16970f0, &m_particle, false);
}

// @func 0x006c0ca0
// Moves the effect with its joint.  With +0x74 below 1 the effect parameter 0x67379a61 fades with the
// angle between the joint's -z axis and the view direction g_172db10 +0x260 [I].
void ProcessWeaponBase::sub_06c0ca0()
{
    if (!ParticleAlive(m_particle))
        return;
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);   // dereferenced without a test
    const Locator* pJoint = sub_09f6a80((void*)((U8*)sub_07dea90(this) + 0x28), m_effectJoint);
    Locator loc;
    loc.m_rot = pJoint->m_rot;
    loc.m_pos.m = _mm_add_ps(pJoint->m_pos.m, UnkQ_Rotate(pJoint->m_rot.m, pDef->m_effectOffset.m));
    BoundFrame frame(loc, Unk_Binding());
    sub_08cf1b0(g_16970f0, &m_particle, &frame);

    const float range = pDef->m_74;
    if (1.0f > range) {
        const __m128 zero = _mm_setzero_ps();
        const __m128 axis = _mm_sub_ps(zero, UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
        __m128 d = UnkV_Dot3(axis, UNK_AT(Unk_Vec4, g_172db10, 0x260).m);
        d = _mm_max_ps(_mm_min_ps(d, _mm_set1_ps(1.0f)), zero);
        const float f = (_mm_cvtss_f32(d) - (1.0f - range)) / range;
        sub_08ce1a0(g_16970f0, &m_particle, 0x67379a61, f > 0.0f ? f : 0.0f);
    }
}

// @func 0x006c0f00
void ProcessWeaponBase::vf_158()
{
    NdAttachableObject::vf_158();
    sub_08ce0a0(g_16970f0, &m_particle, false);
}

// @func 0x006c0f30
U32 sub_06c0f30(const void* pWeapon)
{
    return ((const ProcessWeaponBase*)pWeapon)->m_weaponId;
}

// @func 0x006c0f40
void* sub_06c0f40(void* pWeapon)
{
    return (void*)GetDef78(((ProcessWeaponBase*)pWeapon)->m_weaponId);
}

// @func 0x006c0fc0
const void* ProcessWeaponBase::sub_06c0fc0()
{
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    return pDef ? pDef->m_p88 : NULL;
}

// @func 0x006c1040
const Unk_WeaponGameplayDef* ProcessWeaponBase::sub_06c1040()
{
    return GetGameplay(m_weaponId);
}

// @func 0x006c1070
void* sub_06c1070(void* pWeapon)
{
    return (void*)GetFirearm(((ProcessWeaponBase*)pWeapon)->m_weaponId);
}

// @func 0x006c10b0
void* ProcessWeaponBase::sub_06c10b0()
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(m_weaponId);
    return pDef ? pDef->m_08 : NULL;
}

// @func 0x006c10f0
const uint8_t* sub_06c10f0(void* pWeapon)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return pDef ? (const uint8_t*)pDef->m_10 : NULL;
}

// @func 0x006c1130
const I32* ProcessWeaponBase::sub_06c1130()
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(m_weaponId);
    return pDef ? pDef->m_18 : NULL;
}

// @func 0x006c1170
const Unk_WeaponBreakInfo* ProcessWeaponBase::sub_06c1170()
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(m_weaponId);
    return pDef ? pDef->m_pBreak : NULL;
}

// @func 0x006c11b0
U32 sub_06c11b0(void* pWeapon)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return pDef ? pDef->m_0c : 0;
}

// @func 0x006c1220
I32 sub_06c1220(const void* pWeapon)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(((const ProcessWeaponBase*)pWeapon)->m_weaponId);
    return pDef ? pDef->m_08 : -1;
}

// @func 0x006c12a0
// Fills the members up to +0x1c only.
void ProcessWeaponBase::vf_6a0(Unk_WeaponItemInfo* pOut)
{
    pOut->m_weaponId = m_weaponId;
    pOut->m_ammo = vf_6b8();
    __builtin_memcpy(pOut->m_levels, &m_upgrades, sizeof(pOut->m_levels));
    pOut->m_14 = field_710;
    pOut->m_18 = vf_740();
    pOut->m_1c = vf_748();
}

// @func 0x006c1310
bool sub_06c1310(void* pWeapon)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return pDef && pDef->m_0c == 3;
}

// @func 0x006c1390
bool ProcessWeaponBase::sub_06c1390()
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(m_weaponId);
    if (pDef && pDef->m_08 != NULL && pDef->m_pFirearm == NULL)
        return true;
    return false;
}

// @func 0x006c13d0
bool sub_06c13d0(void* pWeapon)
{
    return HasDef78(((ProcessWeaponBase*)pWeapon)->m_weaponId);
}

// @func 0x006c1450
bool sub_06c1450(U32 id)
{
    return HasDef78(id);
}

// @func 0x006c14d0
bool ProcessWeaponBase::sub_06c14d0(bool /*unused*/)
{
    const Unk_WeaponGameplayDef* pDef = GetGameplay(m_weaponId);
    return pDef && pDef->m_10 != NULL;
}

// @func 0x006c1510
// Slot kind 1 or 2.
bool sub_06c1510(void* pWeapon)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    if (pDef && (pDef->m_08 == 1 || pDef->m_08 == 2))
        return true;
    return false;
}

// @func 0x006c1590
bool sub_06c1590(U32 id)
{
    return HasDef78(id) || sub_06bf410(id);
}

// @func 0x006c1630
bool ProcessWeaponBase::sub_06c1630()
{
    return HasDef78(m_weaponId) || sub_06c14d0();
}

// @func 0x006c16e0
bool ProcessWeaponBase::sub_06c16e0()
{
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(m_weaponId);
    return pFirearm && pFirearm->m_94 != 0;
}

// @func 0x006c1730
bool sub_06c1730(void* pWeapon)
{
    const Unk_WeaponDef78* p78 = GetDef78(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return p78 && p78->m_00 > 0;
}

// @func 0x006c17c0
bool sub_06c17c0(void* pWeapon)
{
    const Unk_WeaponDef78* p78 = GetDef78(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return p78 && p78->m_00 == 2;
}

// @func 0x006c1850
bool sub_06c1850(void* pWeapon)
{
    if (!sub_06c1730(pWeapon))
        return false;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(((ProcessWeaponBase*)pWeapon)->m_weaponId);
    return pFirearm && pFirearm->m_0c > 0;
}

// @func 0x006c1920
float ProcessWeaponBase::vf_720()
{
    return sub_06c1940(m_weaponId, &m_upgrades);
}

// @func 0x006c1940
float sub_06c1940(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponFireRateUpgrade* pUpgrade = (const Unk_WeaponFireRateUpgrade*)
        FindUpgradeRecord(id, kUpgradeFireRate, pUp->m_levels[kUpgradeFireRate]);
    if (pUpgrade)
        return pUpgrade->m_00;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_00 : 0.2f;
}

// @func 0x006c1a20
// Held by a player whose camera uses the configuration g_1512d48, while that camera's slot +0x1f0 or
// the scope flag m_01 is set.
bool ProcessWeaponBase::sub_06c1a20()
{
    Process* pPlayer = PlayerHolderOf(this);
    if (pPlayer == NULL)
        return false;
    CameraControl* pCamera = (CameraControl*)sub_028c6b0(UNK_AT(U32, pPlayer, 0x27d4));
    if (pCamera == NULL || pCamera->field_118 != g_1512d48)
        return false;
    return pCamera->vf_1f0() || sub_06c4ab0(m_weaponId, &m_upgrades);
}

// @func 0x006c1b40
bool ProcessWeaponBase::sub_06c1b40()
{
    return sub_06c4ab0(m_weaponId, &m_upgrades);
}

// @func 0x006c1b60
// Aiming locator: from the camera g_158a9b0 and the scope offset while aiming through it, else the
// attach point 0x38bcbb1f (or the object itself without that point).
Locator ProcessWeaponBase::vf_728()
{
    if (sub_06c1a20()) {
        NdGameObject* pPlayer = (NdGameObject*)HolderOf(this);   // not NULL: tested by sub_06c1a20
        const Unk_CameraConfig* pConfig = (const Unk_CameraConfig*)g_158a9b0;
        CameraControl* pCamera = sub_028c7d0(UNK_AT(I32, pPlayer, 0x27d4), &pConfig);
        if (HasDef78(m_weaponId)) {
            // pCamera is not tested.
            Locator loc = UNK_VCALL(Locator, pCamera, 0x2d8, const Locator&)(pCamera, pPlayer->m_boundFrame.GetLocatorWs());
            const __m128 pos = loc.m_pos.m;
            const Unk_Vec4 offset = sub_06c58e0(m_weaponId, &m_upgrades);
            loc.m_pos.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, offset.m), pos);
            return loc;
        }
    }
    U8 point = 0xff;
    sub_0a053b0(sub_07e3df0(this), &point, 0x38bcbb1f);
    if (point == g_115ae20.m_value)
        return m_boundFrame.GetLocatorWs();
    return GetLocator(sub_07e3df0(this), Unk_AttachIndex(point));
}

// @func 0x006c1d90
Unk_Vec4 ProcessWeaponBase::sub_06c1d90()
{
    return sub_06c58e0(m_weaponId, &m_upgrades);
}

// IsFinite(Locator): no component of xyz / xyzw has all exponent bits set.
static inline bool IsFinite(const Locator& loc)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 pos = _mm_and_ps(_mm_permute_ps(loc.m_pos.m, 0xa4), inf);
    if (_mm_movemask_ps(_mm_cmpeq_ps(pos, inf)) != 0)
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(loc.m_rot.m, inf), inf)) == 0;
}

// @func 0x006c1dc0
// The animation record is dereferenced without a test.
Locator ProcessWeaponBase::GetWeaponHolsterOffset()
{
    const Unk_WeaponAnimInfo* pAnim = GetAnimInfo(m_weaponId);
    Locator loc;
    loc.m_pos.m = _mm_blend_ps(_mm_setzero_ps(), pAnim->m_holster.m_pos.m, 7);
    loc.m_rot = pAnim->m_holster.m_rot;
    RECON_ASSERT(IsFinite(loc), "IsFinite(loc)", WEAPON_BASE_FILE, "GetWeaponHolsterOffset", 0x385);
    return loc;
}

// @func 0x006c1f00
Locator ProcessWeaponBase::GetWeapon2ndHolsterOffset()
{
    const Unk_WeaponAnimInfo* pAnim = GetAnimInfo(m_weaponId);
    Locator loc;
    loc.m_pos.m = _mm_blend_ps(_mm_setzero_ps(), pAnim->m_holster2.m_pos.m, 7);
    loc.m_rot = pAnim->m_holster2.m_rot;
    RECON_ASSERT(IsFinite(loc), "IsFinite(loc)", WEAPON_BASE_FILE, "GetWeapon2ndHolsterOffset", 0x38d);
    return loc;
}

// @func 0x006c2040
U32 ProcessWeaponBase::sub_06c2040()
{
    const Unk_WeaponAnimInfo* pAnim = GetAnimInfo(m_weaponId);
    return pAnim ? pAnim->m_04 : 0x555efb8d;
}

// @func 0x006c2100
U32 ProcessWeaponBase::sub_06c2100()
{
    const Unk_WeaponAnimInfo* pAnim = GetAnimInfo(m_weaponId);
    return pAnim ? pAnim->m_3c : 0x555efb8d;
}

// z axis of a rotation quaternion.
static inline __m128 QuatZAxis(__m128 q)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 ax = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 ay = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 az = _mm_sub_ps(zero, _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(ax, az), ay);   // (ax, ay, az, ay)
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x006c21c0
bool ProcessWeaponBase::sub_06c21c0(const Unk_Vec4* pTarget, float minCos)
{
    const Locator loc = vf_728();
    const __m128 axis = QuatZAxis(loc.m_rot.m);
    const __m128 dir = Normalize(_mm_sub_ps(pTarget->m, loc.m_pos.m), _mm_setzero_ps());
    // Q14: HSum3P reproduces the original's add operand order.
    return _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(dir, axis))) >= minCos;
}

// @func 0x006c22e0
bool ProcessWeaponBase::vf_660()
{
    return vf_6b8() > 0 && !(m_748 & 0x10);
}

// @func 0x006c2310
void sub_06c2310(Process* pWeapon, U8 group)
{
    if (group != 0xff)
        ((ProcessWeaponBase*)pWeapon)->field_712 = group;
}

// @func 0x006c2320
Unk_BoxedValue* sub_06c2320(Unk_BoxedValue* ret, const Unk_BoxedValue* pIn, const Unk_WeaponValueMod* pMod, U32 id)
{
    if (pMod->m_id == id) {
        if (pIn->m_type != 0) {
            if (pMod->m_kind == 2) {
                const I32 v = pMod->m_add + *(const I32*)&pIn->m_value;
                ret->m_type = 2;
                *(I32*)&ret->m_value = v;
                return ret;
            }
            if (pMod->m_kind == 1) {
                const float v = *(const float*)&pIn->m_value * pMod->m_mul;
                ret->m_type = 6;
                *(float*)&ret->m_value = v;
                return ret;
            }
        } else {   // no input value: the modifier's own value
            if (pMod->m_kind == 2) {
                ret->m_type = 2;
                *(I32*)&ret->m_value = pMod->m_add;
                return ret;
            }
            if (pMod->m_kind == 1) {
                ret->m_type = 6;
                *(float*)&ret->m_value = pMod->m_mul;
                return ret;
            }
        }
    }
    sub_0becd80(Unk_AsBoxed(ret), Unk_AsBoxed(pIn));
    return ret;
}

// @func 0x006c23a0
// Not the weapon the player already has in his inventory, and neither of the flags 1 and 2 of +0x54c.
bool ProcessWeaponBase::sub_06c23a0(I32 playerIndex)
{
    Character* pPlayer = GetPlayer(playerIndex);
    if (pPlayer) {
        void* pInventory = UNK_AT(void*, pPlayer, 0x1088);
        if (UNK_VCALL(ProcessWeaponBase*, pInventory, 0x118, U32)(pInventory, m_weaponId) == this)
            return false;
    }
    return (field_54c & 3) == 0;
}

// @func 0x006c23f0
void ProcessWeaponBase::sub_06c23f0(I32 type, signed char level, I32 extraClip)
{
    m_upgrades.m_levels[type] = level;
    m_upgrades.m_extraClip = extraClip;
    if (type == kUpgradeReloadSpeed || type == kUpgradeFireRate) {
        Process* pPlayer = PlayerHolderOf(this);
        if (pPlayer)
            WeaponSetWeaponOverlayBase((Character*)pPlayer, this);
    }
    sub_06bfc60();
}

// @func 0x006c2540
const Unk_WeaponUpgradeData* sub_06c2540(U32 id)
{
    return GetUpgradeData(id);
}

// @func 0x006c2590
// Table 0x14d4d60; the index is not checked.
const char* sub_06c2590(I32 type)
{
    static const char* const s_names[10] = {
        "Reload speed", "Fire rate", "Clip capacity", "Recoil", "Spread",
        "Scope", "Armor piercing", "Range", "Power", "Draw speed"
    };
    return s_names[type];
}

// ---------------------------------------------------------------------------------------------------
// States
// ---------------------------------------------------------------------------------------------------

// @func 0x006c25a0
void ProcessWeaponBase::Active::Update()
{
    sub_07d7030(this);

    ProcessWeaponBase* pSelf = (ProcessWeaponBase*)m_pOwner;
    if (pSelf->m_animId != 0 && pSelf->m_744 < pSelf->field_b0->m_frame) {
        Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(pSelf), 0x7339d08c);
        if (pLayer && sub_09b5ef0(pLayer)) {
            const U32 current = sub_09b5ef0(pLayer)->m_name;
            if (current == pSelf->sub_06c2960() && 0.99f > sub_09e0140(sub_09b5ef0(pLayer)))
                return;   // also skips the interact control and the draw flags below
            if (sub_09b5ef0(pLayer)->m_name == pSelf->m_animId && sub_09e03a0(sub_09b5ef0(pLayer))) {
                pSelf->m_animId = 0;
                return;
            }
        }
        if (pSelf->field_734) {
            pSelf->field_734 = 0;
        } else {
            Unk_SsAnimateParams params;
            params.m_fadeIn = 0.3f;
            params.m_animId = pSelf->m_animId;
            params.m_flags = (params.m_flags & ~1) | pSelf->sub_06c0650();
            SendPointerEvent(HandleOf(GetContextProcess()), 0x9a3f435, pSelf, 0xf, &params);
            pSelf->m_animId = 0;
        }
    }

    pSelf->m_pInteractCtrl->vf_20(pSelf);
    void* pDraw = sub_07e0050(pSelf);
    if (pDraw) {
        if (pSelf->m_748 & 1)
            sub_0ad0930(pDraw, 0x820);
        else
            sub_0ad09c0(pDraw, 0x820);
    }

    Process* pHolder = sub_0866f30(HolderOf(pSelf));
    if (pHolder) {
        const Locator* pSpace = ((NdGameObject*)pHolder)->m_boundFrame.GetParentSpace();
        const __m128 posWs = pSelf->m_boundFrame.GetLocatorWs().m_pos.m;
        Unk_Vec4 pos;
        pos.m = ToParentSpace(pSpace, posWs);
        if (sub_08711f0(pHolder, &pos, true)) {
            pSelf->m_6a0.m = posWs;
            pSelf->m_748 |= 8;
        }
    }
}

// @func 0x006c2960
U32 ProcessWeaponBase::sub_06c2960()
{
    I32 npcIndex;
    {
        Unk_NpcManagerAccess2 access;
        U32 holderId = 0;
        // The handle test here has none of the access hooks.
        if (field_3e0 && field_3e8 && field_3e0->m_pProcess && field_3e0->m_pProcess->field_8c == field_3e8)
            holderId = field_3e8;
        npcIndex = sub_00d3680(access.m_pMgr, holderId);
    }
    if (npcIndex != -1 && HasDef78(m_weaponId))
        return GetDef78(m_weaponId)->m_0c;
    return sub_06c5b00();
}

// @func 0x006c2ac0
void ProcessWeaponBase::Active::Exit()
{
    void* pDraw = sub_07e0050(m_pOwner);
    if (pDraw)
        sub_0ad09c0(pDraw, 0x820);
    m_pOwner->m_flags &= ~0x40000;
}

// @func 0x006c2b00
void ProcessWeaponBase::Dropped::Enter()
{
    NdAttachableObject::Dropped::Enter();
    ProcessWeaponBase* pSelf = (ProcessWeaponBase*)m_pOwner;
    m_height = _mm_cvtss_f32(UnkV_Splat1(pSelf->m_boundFrame.GetLocatorWs().m_pos.m));
    pSelf->m_flags &= ~0x40000;
    if (!IsNetGame() || sub_0418770(g_15dee08))
        g_160e7d0.AddWeapon(HandleOf(pSelf));
    pSelf->m_pInteractCtrl->sub_07af250((pSelf->m_748 & 0x110) == 0, false);
    pSelf->field_54c |= 0x20;
}

// @func 0x006c2bb0
void ProcessWeaponBase::Dropped::Update()
{
    NdAttachableObject::Dropped::Update();
    ProcessWeaponBase* pSelf = (ProcessWeaponBase*)m_pOwner;
    if (pSelf->vf_658() != 0 && g_16103a8) {
        // Debug drawing removed from this build; the locators are still computed.  The last two
        // were temporaries used in place (each in its own stack slot) [V frame 0x6c2c0d/0x6c2c19].
        pSelf->field_430.GetLocatorWs();
        pSelf->field_430.GetLocatorWs();
        (void)pSelf->m_boundFrame.GetLocatorWs().m_pos;
        (void)pSelf->m_boundFrame.GetLocatorWs().m_pos;
    }
    pSelf->m_pInteractCtrl->vf_20(pSelf);

    // Collision layer 12 once the body rests and 600 frames have passed.
    const bool b = sub_090b2e0((const RigidBody*)pSelf->vf_658());
    if ((I32)(sub_0a74fc0()->m_frame - pSelf->field_4d4) >= 600 && b)
        sub_0909670((RigidBody*)pSelf->vf_658(), 12);

    const Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    const float y = _mm_cvtss_f32(UnkV_Splat1(loc.m_pos.m));
    if (m_height - y > 10.0f)
        m_height = -3.40282347e+38f;
}

// @func 0x006c2cc0
void ProcessWeaponBase::Dropped::OnEvent(Unk_Event* pEvent)
{
    NdAttachableObject::Dropped::OnEvent(pEvent);
}

// Removes the weapon from the list of dropped weapons (single player, or the network host [I]) and
// disables its interact control.
static inline void LeaveDroppedList(const Unk_ProcessStateObj* pState)
{
    if (!IsNetGame() || sub_0418770(g_15dee08)) {
        Unk_ProcessHandle h;
        h.m_pRec = pState->m_pOwner->m_pHandle;
        h.m_id = pState->m_pOwner->field_8c;
        g_160e7d0.sub_0687f80(h);
    }
    SetInteractEnabled((ProcessWeaponBase*)pState->m_pOwner, false);
}

// @func 0x006c2cd0
void ProcessWeaponBase::Dropped::Exit()
{
    NdAttachableObject::Dropped::Exit();
    LeaveDroppedList(this);
}

// @func 0x006c2d40
void ProcessWeaponBase::NetDropped::Enter()
{
    NdAttachableObject::NetDropped::Enter();
    SetInteractEnabled((ProcessWeaponBase*)m_pOwner, true);
}

// @func 0x006c2d70
void ProcessWeaponBase::NetDropped::Update()
{
    NdAttachableObject::NetDropped::Update();
    ((ProcessWeaponBase*)m_pOwner)->m_pInteractCtrl->vf_20(m_pOwner);
}

// @func 0x006c2da0
void ProcessWeaponBase::NetDropped::Exit()
{
    NdAttachableObject::NetDropped::Exit();
    LeaveDroppedList(this);
}

static inline void ApplyImpulse(RigidBody* pBody, __m128 inverseMass, __m128 dir, float speed)
{
    Unk_Vec4 impulse, point;
    point.m = _mm_setzero_ps();
    impulse.m = _mm_mul_ps(UnkV_Splat0(inverseMass), _mm_mul_ps(dir, _mm_set1_ps(speed)));
    sub_090bda0(pBody, impulse, point);
}

// @func 0x006c2e10
// Breaks the weapon: an explosion-like push along m_breakDir, then every body gets at least the
// horizontal and vertical speed and the dampings of the break record.
void ProcessWeaponBase::BrokenBase::Enter()
{
    ProcessWeaponBase* pSelf = (ProcessWeaponBase*)m_pOwner;
    SetInteractEnabled(pSelf, false);
    Unk_CompositeBodyBodies* pBodies = BodiesOf(pSelf);
    if (pBodies == NULL || pBodies->m_numBodies == 0)
        return;

    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 dir;
    dir.m = UnkQ_Rotate(pSelf->m_breakLoc.m_rot.m, Normalize(pSelf->m_breakDir.m, zero));

    // Original bug kept: the loop adds the value of the first body every time.
    float total = 0.0f;
    U32 i = 0;
    do {
        total += sub_0a6ca20((RigidBody*)pBodies->m_pBodies);
    } while (++i < pBodies->m_numBodies);
    const float speed = pSelf->m_breakSpeed;
    const float push = 0.0f < total * speed ? speed : 10.0f;
    if (UNK_AT(U8, &g_1644ad0, 0x10))
        pSelf->m_boundFrame.GetLocatorWs();   // debug drawing removed
    if (!(pSelf->m_748 & 0x20)) {
        sub_07e0260(pSelf, push, &dir, 10001.0f, false, false);
    } else {
        Unk_Vec4 center = *(const Unk_Vec4*)pBodies->m_pBodies;
        sub_07e0300(pSelf, push, &center);
    }

    const Unk_WeaponBreakInfo* pInfo = sub_06bf360(pSelf->m_weaponId);
    for (U64 n = 0; n < pBodies->m_numBodies; n++) {
        U8* const pBodyData = pBodies->m_pBodies + n * 0x120;
        RigidBody* pBody = (RigidBody*)pBodyData;
        sub_090b000(pBody);   // the locator is not used
        const Unk_Vec4 velocity = sub_0909b20(pBody);
        if (pInfo) {
            const __m128 sq = _mm_mul_ps(velocity.m, velocity.m);
            const __m128 horizontal = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
            const float vertical = _mm_cvtss_f32(UnkV_Abs(_mm_movehdup_ps(velocity.m)));
            const __m128 mass = _mm_set_ss(sub_0a6ca20(pBody));
            if (_mm_cvtss_f32(horizontal) > pInfo->m_00)
                ApplyImpulse(pBody, mass, Normalize(_mm_blend_ps(zero, velocity.m, 0xd), zero),
                             pInfo->m_00 - _mm_cvtss_f32(horizontal));
            if (vertical > pInfo->m_04)
                ApplyImpulse(pBody, mass, Normalize(_mm_blend_ps(zero, velocity.m, 0xa), zero),
                             pInfo->m_04 - vertical);
            if (pInfo->m_08 > 0.0f || pInfo->m_0c > 0.0f) {
                // Body +0xa4 / +0xa8: the current values [I].
                const float a = pInfo->m_08 > 0.0f ? pInfo->m_08 : UNK_AT(float, pBodyData, 0xa4);
                const float b = pInfo->m_0c > 0.0f ? pInfo->m_0c : UNK_AT(float, pBodyData, 0xa8);
                sub_0909570(pBody, a, b);
            }
        }
        if (UNK_AT(U8, &g_1644ad0, 0x10))
            sub_0909b20(pBody);   // debug output removed
    }
}

// @func 0x006c3330
// As in BrokenBase::Enter, the first body is read every time.
float ProcessWeaponBase::sub_06c3330()
{
    Unk_CompositeBodyBodies* pBodies = BodiesOf(this);
    if (pBodies == NULL)
        return 1.0f;
    float total = 0.0f;
    for (U32 i = 0; i < pBodies->m_numBodies; i++)
        total += sub_0a6ca20((RigidBody*)pBodies->m_pBodies);
    return total;
}

static inline __m128 DistanceSq(BoundFrame& a, BoundFrame& b)
{
    const __m128 pos = a.GetLocatorWs().m_pos.m;
    const __m128 d = _mm_sub_ps(pos, b.GetLocatorWs().m_pos.m);
    return UnkV_Dot3(d, d);
}

// @func 0x006c33a0
// Ends the process 60 s after the break, or earlier when no player is within 200 m.
void ProcessWeaponBase::BrokenBase::Update()
{
    ProcessWeaponBase* pSelf = (ProcessWeaponBase*)m_pOwner;
    pSelf->m_pInteractCtrl->vf_20(pSelf);
    pSelf->sub_07d5f60();
    const I32 frames = pSelf->vf_b0().m_value;

    __m128 nearest = _mm_set1_ps(999999.875f);
    bool found = false;
    if (Character* pPlayer = GetPlayer(0)) {
        nearest = _mm_min_ps(nearest, DistanceSq(pPlayer->m_boundFrame, pSelf->m_boundFrame));
        found = true;
    }
    if (Character* pPlayer = GetPlayer(1)) {
        nearest = _mm_min_ps(nearest, DistanceSq(pPlayer->m_boundFrame, pSelf->m_boundFrame));
        found = true;
    }
    if ((float)frames / 300.0f > 60.0f || (found && _mm_cvtss_f32(nearest) > 40000.0f))
        sub_0a7f5a0(pSelf);
}

// @func 0x006c3530
void ProcessWeaponBase::BrokenBase::Exit()
{
    LeaveDroppedList(this);
}

// @func 0x006c35a0
const char* sub_06c35a0()
{
    return "";
}

// @func 0x006c35b0 sym=_ZL25ProcessWeaponBase_FactoryPvS_
// Name: DB 'ProcessWeaponBase::$TypeFactory' [string-evidence: type record].
static void* ProcessWeaponBase_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessWeaponBase));
    return new (b) ProcessWeaponBase();
}

// @func 0x006c3640
// Name: DB 'ProcessWeaponBase::Active::$StateFactory' [string-evidence: state record], like the three below.
Unk_ProcessStateObj* ProcessWeaponBase::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* p = new (operator new(sizeof(Active))) Active;
    p->m_pRecord = (Unk_StateRecord*)pRecord;
    return p;
}

// @func 0x006c3670
void ProcessWeaponBase::vf_58()
{
    sub_0a802a0(this, &g_1610440);
}

// @func 0x006c3680
Unk_ProcessStateObj* ProcessWeaponBase::Dropped::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Dropped* p = new (operator new(sizeof(Dropped))) Dropped;
    p->m_pRecord = (Unk_StateRecord*)pRecord;
    return p;
}

// @func 0x006c36b0
void ProcessWeaponBase::vf_670()
{
    sub_0a802a0(this, &g_1610460);
}

// @func 0x006c36c0
Unk_ProcessStateObj* ProcessWeaponBase::NetDropped::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NetDropped* p = new (operator new(sizeof(NetDropped))) NetDropped;
    p->m_pRecord = (Unk_StateRecord*)pRecord;
    return p;
}

// @func 0x006c3700
void ProcessWeaponBase::vf_678()
{
    sub_0a802a0(this, &g_1610480);
}

// @func 0x006c3710
Unk_ProcessStateObj* ProcessWeaponBase::BrokenBase::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    BrokenBase* p = new (operator new(sizeof(BrokenBase))) BrokenBase;
    p->m_pRecord = (Unk_StateRecord*)pRecord;
    return p;
}

// @func 0x006c3740
void ProcessWeaponBase::vf_698()
{
    sub_0a802a0(this, &g_16104a0);
}

// @func 0x006c3750
float ProcessWeaponBase::vf_738()
{
    return 10.0f;
}

// ---------------------------------------------------------------------------------------------------
// Surface below the weapon, sounds
// ---------------------------------------------------------------------------------------------------

// @func 0x006c3760
I32 sub_06c3760(Unk_CastJob* pJob)
{
    if (!sub_0936800(pJob, 0, 0))
        return -1;
    const U32 surface = (U8)sub_0936970(pJob, 0, 0);
    const U32 id = StringToStringId(surface <= 0x48 ? g_1519620[surface] : "invalid-data", true);
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0xcfea95b3, NULL);
    const I32* pValue = pMap ? (const I32*)sub_0bc4820(pMap, id) : NULL;
    return pValue ? *pValue : -1;
}

// Cast job storage; constructor 0x935bc0, destructor 0x927c10.
struct Unk_WeaponCastJob
{
    alignas(16) U8 m_data[0xd0];
    Unk_WeaponCastJob() { sub_0935bc0(Get()); }
    ~Unk_WeaponCastJob() { sub_0927c10(Get()); }
    Unk_CastJob* Get() { return (Unk_CastJob*)m_data; }
};

// @func 0x006c37e0
I32 sub_06c37e0(NdGameObject* p)
{
    Unk_WeaponCastJob job;
    sub_0935c70(job.Get(), 1, 1, 2, 7, 0, 0);
    Unk_Vec4 from, dir;
    from.m = _mm_add_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 0.1f, 0.0f, 0.0f));
    dir.m = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
    sub_0936090(job.Get(), 0, &from, &dir, 0.5f);
    Unk_ProcessHandle ignore;
    ignore.m_pRec = p->m_pHandle;
    ignore.m_id = p->field_8c;
    sub_0936160(job.Get(), 0x10001a, 0, &ignore);
    sub_0935e50(job.Get(), "", 0, "", 1);
    sub_0927f80(job.Get());
    I32 result = -1;
    if (sub_0935fa0(job.Get())) {
        result = sub_06c3760(job.Get());
        sub_0935fc0(job.Get());
    }
    return result;
}

static inline void SpawnSound(U32 sound, const Unk_ProcessHandle& parent)
{
    alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
    sub_0702e10((Unk_SfxSpawnInfo*)info, sound, parent, 0, 0x658ac43c, 3);
    sub_0a80bb0((Unk_SfxSpawnInfo*)info, NULL);
}

// @func 0x006c3980
// Plays soundA (surface value 0) or soundB for the ground below p, or soundDef when that one is 0.
void sub_06c3980(NdGameObject* p, Process* pParent, U32 soundDef, U32 soundA, U32 soundB)
{
    if (pParent == NULL || (soundDef == 0 && (soundB == 0 || soundA == 0)))
        return;
    U32 sound = 0;
    if (soundA != 0 || soundB != 0)
        sound = sub_06c37e0(p) == 0 ? soundA : soundB;
    SpawnSound(sound != 0 ? sound : soundDef, HandleOf(pParent));
}

// @func 0x006c3a20
// Same function as sub_06c3980 apart from the order of two tests.
void sub_06c3a20(NdGameObject* p, Process* pParent, U32 soundDef, U32 soundA, U32 soundB)
{
    if (pParent == NULL || (soundDef == 0 && (soundA == 0 || soundB == 0)))
        return;
    U32 sound = 0;
    if (soundA != 0 || soundB != 0)
        sound = sub_06c37e0(p) == 0 ? soundA : soundB;
    SpawnSound(sound != 0 ? sound : soundDef, HandleOf(pParent));
}

// @func 0x006c3ac0
void sub_06c3ac0(Process* pParent, U32 sound)
{
    SpawnSound(sound, HandleOf(pParent));
}

// ---------------------------------------------------------------------------------------------------
// Breaking, animation update
// ---------------------------------------------------------------------------------------------------

// @func 0x006c3b20
void ProcessWeaponBase::vf_350()
{
    NdAttachableObject::vf_350();
    sub_0a0d350(m_pJointModifiers);
    sub_0a0d3e0(m_pJointModifiers);
    sub_06c0ca0();
}

// @func 0x006c3b60
bool ProcessWeaponBase::sub_06c3b60()
{
    Unk_CompositeBodyBodies* pBodies = BodiesOf(this);
    if (pBodies) {
        for (U64 i = 0; i < pBodies->m_numBodies; i++) {
            U8* pBody = pBodies->m_pBodies + i * 0x120;
            if (sub_0947730((const Unk_RigidBodyData*)pBody))
                return true;
            if ((UNK_AT(U32, pBody, 0xac) & 0xe000) == 0x6000 && UNK_AT(void*, pBody, 0xf8) == NULL)
                return true;
        }
    }
    return false;
}

// @func 0x006c3bf0
void ProcessWeaponBase::sub_06c3bf0()
{
    if (m_748 & 0x10)
        return;
    m_748 |= 0x10;
    // Replace the main body by the last one of motion kind 2 (body +0xac bits 16-17) [I].
    if (field_510 && (UNK_AT(U32, field_510, 0xac) & 0x30000) != 0x20000) {
        Unk_CompositeBodyBodies* pBodies = BodiesOf(this);   // not tested
        U8* pBody = pBodies->m_pBodies;
        for (U32 i = 0; i < pBodies->m_numBodies; i++, pBody += 0x120) {
            if ((UNK_AT(U32, pBody, 0xac) & 0x30000) == 0x20000)
                field_510 = pBody;
        }
    }
    Process* pPlayer = PlayerHolderOf(this);
    if (pPlayer) {
        WeaponSetWeaponOverlayBase((Character*)pPlayer, this);
        void* p10d0 = UNK_AT(void*, pPlayer, 0x10d0);
        UNK_VCALL(void, p10d0, 0xb8, U32)(p10d0, 1);
    }
}

// @func 0x006c3d50
// Breaks the weapon.  loc, dir, speed and b are used by BrokenBase::Enter.
void ProcessWeaponBase::sub_06c3d50(const Locator& loc, bool b, const Unk_Vec4& dir, float speed)
{
    // The results of this block are not used.
    const Locator locWs = m_boundFrame.GetLocatorWs();
    (void)locWs;
    Unk_Vec4 zero;
    zero.m = _mm_setzero_ps();
    Unk_Vec4 velocity = field_510 ? sub_07d5330() : zero;
    Unk_CompositeBodyBodies* pBodies = BodiesOf(this);
    if (pBodies && pBodies->m_numBodies != 0) {
        RigidBody* pBody = (RigidBody*)pBodies->m_pBodies;
        velocity = sub_0909b20(pBody);
        sub_0a6ca20(pBody);
    }

    sub_06c3bf0();
    m_748 = (m_748 & ~0x20) | (b << 5);
    m_breakLoc = loc;
    m_breakSpeed = speed;
    m_breakDir = dir;
    vf_698();
}

// @func 0x006c3e50
// Name PostAnimUpdate_Async [N assert function name].
void ProcessWeaponBase::vf_340()
{
    NdAttachableObject::vf_340();
    field_144 &= ~0x800000;

    U8* pData = UNK_AT(U8*, vf_308(), 0x40);   // joint-modifier owner data; hidden joints at +0x2a0
    if (pData) {
        enum { kMaxHiddenJoints = 0x1f };
        U32 joints[0x20];
        const I32 numHiddenJoints = vf_758(joints, kMaxHiddenJoints);
        RECON_ASSERTF(numHiddenJoints <= kMaxHiddenJoints,
                      "numHiddenJoints <= JointModifierData::HideJointData::kMaxHiddenJoints", WEAPON_BASE_FILE,
                      "PostAnimUpdate_Async", 0x6aa,
                      "Trying to hide too many joints (%i) on weapon %s. Max is %i", numHiddenJoints, "",
                      kMaxHiddenJoints);
        pData[0x2bf] = 0;
        for (I32 i = 0; i < numHiddenJoints; i++) {
            const I32 joint = sub_07e00e0(this, joints[i]);
            if (joint != -1) {
                field_144 |= 0x800000;
                const U8 n = pData[0x2bf];
                pData[0x2bf] = n + 1;
                (pData + 0x2a0)[n] = (U8)joint;
            }
        }
    }

    const U32 flags = field_144;
    Unk_JointModifierBase* pModifier =
        (Unk_JointModifierBase*)((const Unk_JointModifiers*)vf_308())->GetModifier(5);
    if (flags & 0x800000)
        pModifier->vf_40();
    else
        pModifier->vf_48();
    sub_0a0d2c0(m_pJointModifiers);
}

// ---------------------------------------------------------------------------------------------------
// Upgrades
// ---------------------------------------------------------------------------------------------------

// @func 0x006c3fc0
U32 sub_06c3fc0(U32 id)
{
    const Unk_WeaponDefinition* pDef = GetDefinition(id);
    if (pDef && pDef->m_08 == 3)
        return id;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_ammoId : 0;
}

// @func 0x006c4060
U32 sub_06c4060(U32 ammoId)
{
    const Unk_DcMap* pMap = sub_06bee50();
    if (pMap) {
        const I64 count = pMap->m_count;
        for (I64 i = 0; i < count; i++) {
            const U32 id = pMap->m_keys[i];
            if (id == 0)
                continue;
            const Unk_WeaponGameplayDef* pDef = (const Unk_WeaponGameplayDef*)pMap->m_values[i];
            if (pDef && pDef->m_pFirearm && pDef->m_pFirearm->m_ammoId == ammoId)
                return id;
        }
    }
    return 0;
}

// @func 0x006c40d0
const char* sub_06c40d0(U32 type)
{
    return UpgradeName(type);
}

// @func 0x006c40f0
signed char sub_06c40f0(const Unk_WeaponUpgradeData* pData, signed char level, U32 id, I32 type)
{
    (void)id;
    return ClampLevel(pData, level, type);
}

// @func 0x006c4160
U32 sub_06c4160(U32 id, I32 type, signed char level)
{
    U32 result = 0;
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, type);
        if (level > 0)
            result = pData->m_types[type].m_pLevels[level - 1].m_00;
    }
    return result;
}

// @func 0x006c4230
const void* sub_06c4230(U32 id, const Unk_WeaponUpgrades* pUp, I32 type)
{
    return FindUpgradeRecord(id, type, pUp->m_levels[type]);
}

// @func 0x006c4310
float sub_06c4310(U32 id, const Unk_WeaponUpgrades* pUp, I32 type, float def)
{
    float result = def;
    signed char level = pUp->m_levels[type];
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, type);
        if (level > 0)
            result = pData->m_types[type].m_pLevels[level - 1].m_08;
    }
    return result;
}

// @func 0x006c43f0
I32 sub_06c43f0(U32 id, const Unk_WeaponUpgrades* pUp, I32 type, I32 def)
{
    I32 result = def;
    signed char level = pUp->m_levels[type];
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, type);
        if (level > 0)
            result = pData->m_types[type].m_pLevels[level - 1].m_04;
    }
    return result;
}

// @func 0x006c44d0
float sub_06c44d0(void* pWeapon)
{
    ProcessWeaponBase* p = (ProcessWeaponBase*)pWeapon;
    return sub_06c1940(p->m_weaponId, &p->m_upgrades);
}

// @func 0x006c44f0
const void* sub_06c44f0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const void* pRecoil = FindUpgradeRecord(id, kUpgradeRecoil, pUp->m_levels[kUpgradeRecoil]);
    if (pRecoil)
        return pRecoil;
    const Unk_WeaponFireRateUpgrade* pRate = (const Unk_WeaponFireRateUpgrade*)
        FindUpgradeRecord(id, kUpgradeFireRate, pUp->m_levels[kUpgradeFireRate]);
    if (pRate && pRate->m_08)
        return pRate->m_08;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_120 : NULL;
}

// @func 0x006c4670
const void* ProcessWeaponBase::sub_06c4670()
{
    return sub_06c44f0(m_weaponId, &m_upgrades);
}

// @func 0x006c4690
float sub_06c4690(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponReloadUpgrade* pUpgrade = (const Unk_WeaponReloadUpgrade*)
        FindUpgradeRecord(id, kUpgradeReloadSpeed, pUp->m_levels[kUpgradeReloadSpeed]);
    if (pUpgrade)
        return pUpgrade->m_00;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_08 : 1.0f;
}

// @func 0x006c4780
float ProcessWeaponBase::sub_06c4780()
{
    return sub_06c4690(m_weaponId, &m_upgrades);
}

// @func 0x006c47a0
I32 sub_06c47a0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    signed char level = pUp->m_levels[kUpgradeClipCapacity];
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, kUpgradeClipCapacity);
        if (level > 0) {
            I32 clip = pData->m_types[kUpgradeClipCapacity].m_pLevels[level - 1].m_04;
            if (clip != -1)
                return clip + pUp->m_extraClip;
        }
    }
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    if (pFirearm)
        return pFirearm->m_clipSize + pUp->m_extraClip;
    return pUp->m_extraClip + 1;
}

// @func 0x006c4880
I32 ProcessWeaponBase::sub_06c4880()
{
    return sub_06c47a0(m_weaponId, &m_upgrades);
}

static inline const Unk_WeaponScopeUpgrade* FindScope(U32 id, const Unk_WeaponUpgrades* pUp)
{
    return (const Unk_WeaponScopeUpgrade*)FindUpgradeRecord(id, kUpgradeScope, pUp->m_levels[kUpgradeScope]);
}

// @func 0x006c48a0
U32 sub_06c48a0(U32 id, const Unk_WeaponUpgrades* pUp, bool b)
{
    U32 item = 0;
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope) {
        item = b ? pScope->m_08 : pScope->m_04;
    } else {
        const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
        if (pFirearm)
            item = b ? pFirearm->m_1a4 : pFirearm->m_1a0;
    }
    return item != 0 ? item : id;
}

// @func 0x006c49b0
uint32_t sub_06c49b0(void* pWeapon, bool b)
{
    ProcessWeaponBase* p = (ProcessWeaponBase*)pWeapon;
    return sub_06c48a0(p->m_weaponId, &p->m_upgrades, b);
}

// @func 0x006c49d0
bool sub_06c49d0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    bool result;
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope) {
        result = pScope->m_00;
    } else {
        const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
        result = pFirearm && pFirearm->m_1b0 != 0;
    }
    return result;
}

// @func 0x006c4ab0
bool sub_06c4ab0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    bool result;
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope) {
        result = pScope->m_01;
    } else {
        const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
        result = pFirearm && pFirearm->m_1b1 != 0;
    }
    return result;
}

// @func 0x006c4b90
float sub_06c4b90(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_0c;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_98 : 0.0f;
}

// @func 0x006c4c70
float ProcessWeaponBase::sub_06c4c70()
{
    return sub_06c4b90(m_weaponId, &m_upgrades);
}

// @func 0x006c4c90
float sub_06c4c90(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_10;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_9c : 0.0f;
}

// @func 0x006c4d70
float ProcessWeaponBase::sub_06c4d70()
{
    return sub_06c4c90(m_weaponId, &m_upgrades);
}

// @func 0x006c4d90
float sub_06c4d90(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_14;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_a0 : 0.0f;
}

// @func 0x006c4e70
float ProcessWeaponBase::sub_06c4e70()
{
    return sub_06c4d90(m_weaponId, &m_upgrades);
}

// @func 0x006c4e90
float sub_06c4e90(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_18;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_a4 : 0.0f;
}

// @func 0x006c4f70
float ProcessWeaponBase::sub_06c4f70()
{
    return sub_06c4e90(m_weaponId, &m_upgrades);
}

// @func 0x006c4f90
float sub_06c4f90(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_1c;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_1b4 : 0.0f;
}

// @func 0x006c5070
float sub_06c5070(void* pWeapon)
{
    ProcessWeaponBase* p = (ProcessWeaponBase*)pWeapon;
    return sub_06c4f90(p->m_weaponId, &p->m_upgrades);
}

// @func 0x006c5090
float sub_06c5090(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp);
    if (pScope)
        return pScope->m_20;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_1b8 : 0.0f;
}

// @func 0x006c5170
float sub_06c5170(void* pWeapon)
{
    ProcessWeaponBase* p = (ProcessWeaponBase*)pWeapon;
    return sub_06c5090(p->m_weaponId, &p->m_upgrades);
}

// @func 0x006c5190
float sub_06c5190(U32 id, const Unk_WeaponUpgrades* pUp)
{
    signed char level = pUp->m_levels[kUpgradeRange];
    const Unk_WeaponUpgradeData* pData = GetUpgradeData(id);
    if (level > 0 && pData != NULL) {
        level = ClampLevel(pData, level, kUpgradeRange);
        if (level > 0) {
            float range = pData->m_types[kUpgradeRange].m_pLevels[level - 1].m_08;
            if (range > 0.0f)
                return range;
        }
    }
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_60 : 1.0f;
}

// @func 0x006c5280
float ProcessWeaponBase::sub_06c5280()
{
    return sub_06c5190(m_weaponId, &m_upgrades);
}

// @func 0x006c52a0
float sub_06c52a0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    return PositiveOrOne(FindUpgradeValue(id, kUpgradeSpread, pUp->m_levels[kUpgradeSpread]));
}

// @func 0x006c5370
float ProcessWeaponBase::sub_06c5370()
{
    return PositiveOrOne(FindUpgradeValue(m_weaponId, kUpgradeSpread, m_upgrades.m_levels[kUpgradeSpread]));
}

// @func 0x006c5440
float sub_06c5440(U32 id, const Unk_WeaponUpgrades* pUp)
{
    return PositiveOrOne(FindUpgradeValue(id, kUpgradePower, pUp->m_levels[kUpgradePower]));
}

// @func 0x006c5510
float ProcessWeaponBase::sub_06c5510()
{
    return PositiveOrOne(FindUpgradeValue(m_weaponId, kUpgradePower, m_upgrades.m_levels[kUpgradePower]));
}

// @func 0x006c55f0
float sub_06c55f0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    return PositiveOrOne(FindUpgradeValue(id, kUpgradeDrawSpeed, pUp->m_levels[kUpgradeDrawSpeed]));
}

// @func 0x006c56c0
float ProcessWeaponBase::sub_06c56c0()
{
    return sub_06c56e0(m_weaponId, &m_upgrades);
}

// @func 0x006c56e0
float sub_06c56e0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponUnnamedUpgrade* pUpgrade =
        (const Unk_WeaponUnnamedUpgrade*)FindUpgradeRecord(id, kUpgrade10, pUp->m_levels[kUpgrade10]);
    if (pUpgrade)
        return pUpgrade->m_00;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_28 : 0.0f;
}

// @func 0x006c57d0
float ProcessWeaponBase::sub_06c57d0()
{
    return sub_06c57f0(m_weaponId, &m_upgrades);
}

// @func 0x006c57f0
float sub_06c57f0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    const Unk_WeaponUnnamedUpgrade* pUpgrade =
        (const Unk_WeaponUnnamedUpgrade*)FindUpgradeRecord(id, kUpgrade10, pUp->m_levels[kUpgrade10]);
    if (pUpgrade)
        return pUpgrade->m_04;
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(id);
    return pFirearm ? pFirearm->m_158 : 0.0f;
}

// @func 0x006c58e0
// Offset of the aiming point: (0, a, b) from the scope upgrade or the definition's +0x78 record.
Unk_Vec4 sub_06c58e0(U32 id, const Unk_WeaponUpgrades* pUp)
{
    // w = y: left over from the original's shuffle [V 0x6c59e5].
    Unk_Vec4 r;
    if (const Unk_WeaponScopeUpgrade* pScope = FindScope(id, pUp))
        r.m = _mm_setr_ps(0.0f, pScope->m_24, pScope->m_28, pScope->m_24);
    else if (const Unk_WeaponDef78* p78 = GetDef78(id))
        r.m = _mm_setr_ps(0.0f, p78->m_f4, p78->m_f8, p78->m_f4);
    else
        r.m = _mm_setzero_ps();
    return r;
}

// @func 0x006c5a20
float sub_06c5a20(void* pWeapon)
{
    ProcessWeaponBase* p = (ProcessWeaponBase*)pWeapon;
    return PositiveOrOne(FindUpgradeValue(p->m_weaponId, kUpgradeDrawSpeed, p->m_upgrades.m_levels[kUpgradeDrawSpeed]));
}

// ---------------------------------------------------------------------------------------------------
// Animation ids.  In all of them the definition is dereferenced without a test.
// ---------------------------------------------------------------------------------------------------

static inline const Unk_WeaponFireRateUpgrade* FireRateRecord(const ProcessWeaponBase* p)
{
    return (const Unk_WeaponFireRateUpgrade*)
        FindUpgradeRecord(p->m_weaponId, kUpgradeFireRate, p->m_upgrades.m_levels[kUpgradeFireRate]);
}
static inline const Unk_WeaponReloadUpgrade* ReloadRecord(const ProcessWeaponBase* p)
{
    return (const Unk_WeaponReloadUpgrade*)
        FindUpgradeRecord(p->m_weaponId, kUpgradeReloadSpeed, p->m_upgrades.m_levels[kUpgradeReloadSpeed]);
}

// @func 0x006c5b00
U32 ProcessWeaponBase::sub_06c5b00()
{
    const Unk_WeaponFireRateUpgrade* pUpgrade = FireRateRecord(this);
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (UseAltAnimInfo()) {
        if (pUpgrade && pUpgrade->m_14 != 0)
            return pUpgrade->m_14;
        if (pDef->m_pAnimInfoAlt)
            return pDef->m_pAnimInfoAlt->m_6c;
    }
    if (pUpgrade && pUpgrade->m_10 != 0)
        return pUpgrade->m_10;
    if (IsNetGame() && pDef->m_pAnimInfoNet && pDef->m_pAnimInfoNet->m_6c != 0)
        return pDef->m_pAnimInfoNet->m_6c;
    if (pDef->m_pAnimInfo && pDef->m_pAnimInfo->m_6c != 0)
        return pDef->m_pAnimInfo->m_6c;
    return pDef->m_p78 ? pDef->m_p78->m_0c : 0;
}

// @func 0x006c5c90
U32 ProcessWeaponBase::sub_06c5c90(bool b)
{
    const Unk_WeaponReloadUpgrade* pUpgrade = ReloadRecord(this);
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    const Unk_WeaponAnimInfo* pAnim = NULL;
    if (UseAltAnimInfo()) {
        if (pUpgrade && pUpgrade->m_14 != 0)
            return b && pUpgrade->m_20 != 0 ? pUpgrade->m_20 : pUpgrade->m_14;
        pAnim = pDef->m_pAnimInfoAlt;
    }
    if (pAnim == NULL) {
        if (pUpgrade && pUpgrade->m_04 != 0)
            return b && pUpgrade->m_10 != 0 ? pUpgrade->m_10 : pUpgrade->m_04;
        if (IsNetGame())
            pAnim = pDef->m_pAnimInfoNet;
        if (pAnim == NULL)
            pAnim = pDef->m_pAnimInfo;
        if (pAnim == NULL)
            return 0;
    }
    return b && pAnim->m_7c != 0 ? pAnim->m_7c : pAnim->m_70;
}

// @func 0x006c5e40
U32 ProcessWeaponBase::sub_06c5e40()
{
    const Unk_WeaponReloadUpgrade* pUpgrade = ReloadRecord(this);
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (UseAltAnimInfo()) {
        if (pUpgrade && pUpgrade->m_18 != 0)
            return pUpgrade->m_18;
        if (pDef->m_pAnimInfoAlt)
            return pDef->m_pAnimInfoAlt->m_74;
    }
    if (pUpgrade && pUpgrade->m_08 != 0)
        return pUpgrade->m_08;
    if (IsNetGame() && pDef->m_pAnimInfoNet)
        return pDef->m_pAnimInfoNet->m_74;
    return pDef->m_pAnimInfo ? pDef->m_pAnimInfo->m_74 : 0;
}

// @func 0x006c5fc0
U32 ProcessWeaponBase::sub_06c5fc0()
{
    const Unk_WeaponReloadUpgrade* pUpgrade = ReloadRecord(this);
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (UseAltAnimInfo()) {
        if (pUpgrade && pUpgrade->m_1c != 0)
            return pUpgrade->m_1c;
        if (pDef->m_pAnimInfoAlt)
            return pDef->m_pAnimInfoAlt->m_78;
    }
    if (pUpgrade && pUpgrade->m_0c != 0)
        return pUpgrade->m_0c;
    if (IsNetGame() && pDef->m_pAnimInfoNet)
        return pDef->m_pAnimInfoNet->m_78;
    return pDef->m_pAnimInfo ? pDef->m_pAnimInfo->m_78 : 0;
}

// @func 0x006c6140
float ProcessWeaponBase::sub_06c6140()
{
    const Unk_WeaponFireRateUpgrade* pUpgrade = FireRateRecord(this);
    GetDefinition(m_weaponId);   // looked up, not used
    if (UseAltAnimInfo())
        return pUpgrade ? pUpgrade->m_24 : 1.0f;
    return pUpgrade ? pUpgrade->m_1c : 1.0f;
}

// @func 0x006c6280
U32 ProcessWeaponBase::sub_06c6280()
{
    const Unk_WeaponFireRateUpgrade* pUpgrade = FireRateRecord(this);
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (UseAltAnimInfo()) {
        if (pUpgrade && pUpgrade->m_20 != 0)
            return pUpgrade->m_20;
        if (pDef->m_pAnimInfoAlt && pDef->m_pAnimInfoAlt->m_84 != 0)
            return pDef->m_pAnimInfoAlt->m_84;
    }
    if (pUpgrade && pUpgrade->m_18 != 0)
        return pUpgrade->m_18;
    if (IsNetGame() && pDef->m_pAnimInfoNet && pDef->m_pAnimInfoNet->m_84 != 0)
        return pDef->m_pAnimInfoNet->m_84;
    if (pDef->m_pAnimInfo && pDef->m_pAnimInfo->m_84 != 0)
        return pDef->m_pAnimInfo->m_84;
    return 0x06c47866;
}

// @func 0x006c6420
// The network record is used here without testing for a network game.
U32 ProcessWeaponBase::sub_06c6420()
{
    const Unk_WeaponDefinition* pDef = GetDefinition(m_weaponId);
    if (UseAltAnimInfo() && pDef->m_pAnimInfoAlt && pDef->m_pAnimInfoAlt->m_88 != 0)
        return pDef->m_pAnimInfoAlt->m_88;
    if (pDef->m_pAnimInfoNet && pDef->m_pAnimInfoNet->m_88 != 0)
        return pDef->m_pAnimInfoNet->m_88;
    if (pDef->m_pAnimInfo && pDef->m_pAnimInfo->m_88 != 0)
        return pDef->m_pAnimInfo->m_88;
    if (HasDef78(m_weaponId))
        return GetDef78(m_weaponId)->m_04;
    return 0x41c84248;
}

// @func 0x006c65a0
bool ProcessWeaponBase::sub_06c65a0()
{
    const Unk_WeaponFirearmInfo* pFirearm = GetFirearm(m_weaponId);
    return pFirearm && pFirearm->m_1b2 != 0;
}

// @func 0x006c65f0
Process* ProcessWeaponBase::sub_06c65f0()
{
    const NdAttachableObject* pObject = this;
    for (;;) {
        Process* pHolder = Unk_ProcessFromHandle(pObject->field_3e0, pObject->field_3e8);
        if (pHolder == NULL)
            return NULL;
        if (Unk_TypeRecordIsA(pHolder->field_38, &g_1645530))   // "Character"
            return pHolder;
        if (!Unk_TypeRecordIsA(pHolder->field_38, &g_1645f30))   // "NdAttachableObject"
            return NULL;
        pObject = (const NdAttachableObject*)pHolder;
    }
}

// @func 0x006c6700
const Unk_WeaponUpgradeDef* sub_06c6700(U32 id)
{
    struct List { U32 m_count; U32 pad_04; const Unk_WeaponUpgradeDef* m_pEntries; };
    const List* pList = (const List*)LookupPointerOrDefault(0x90b47563, NULL);
    if (pList) {
        const Unk_WeaponUpgradeDef* pEntry = pList->m_pEntries;
        for (U32 i = 0; i < pList->m_count; i++, pEntry++) {
            if (pEntry->m_00 == id)
                return pEntry;
        }
    }
    return NULL;
}

// @func 0x006c6760
// Position of joint 0xb5afab6e of the process that held the weapon when it was dropped.
void ProcessWeaponBase::vf_690(U64 pOk, U64 pOut)
{
    *(bool*)pOk = false;
    Process* pHolder = Unk_ProcessFromHandle(field_4d8, field_4e0);
    if (pHolder == NULL)
        return;
    const I32 joint = sub_07e00e0(pHolder, 0xb5afab6e);
    if (joint < 0)
        return;
    *(Unk_Vec4*)pOut = sub_09f6a80((void*)((U8*)sub_07dea90(pHolder) + 0x28), joint)->m_pos;
    *(bool*)pOk = true;
}

// ---------------------------------------------------------------------------------------------------
// Interact control (vtable 0x14d4db0).  The original casts the interactable to ProcessWeaponBase and
// asserts 'pSelf'; after a failed assert it goes on with a NULL pointer.
// ---------------------------------------------------------------------------------------------------

// @func 0x006c6830
I32 Unk_14d4db0::vf_08(const void* pObj, Unk_ProcessHandleRec* pRec, U32 id)
{
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "DetermineAvailability", 0xa12);
    Character* pPlayer = (Character*)sub_049c950(Unk_ProcessFromHandle(pRec, id));
    if (pPlayer == NULL || !pSelf->m_pInteractCtrl->sub_07ae640())
        return -1;
    const I32 playerIndex = UNK_AT(I32, pPlayer, 0x27d4);
    const Unk_WeaponDefinition* pDef = GetDefinition(pSelf->m_weaponId);
    if (pDef == NULL)
        return -1;
    if ((pSelf->m_748 & 1) && (I32)(sub_0a74fc0()->m_frame - pSelf->field_4d4) < 0xc4)
        return -1;
    if (!pSelf->sub_06c23a0(playerIndex))
        return -1;

    const I32 kind = pDef->m_0c;
    const bool b = sub_04a1330(pPlayer, pSelf->m_weaponId, pSelf->field_710);
    if (kind == 5)
        return b ? sub_04a1360(pPlayer, pSelf->m_weaponId) : 1;
    if (b)
        return sub_04a1360(pPlayer, pSelf->m_weaponId);
    return sub_04a1410(pPlayer, pDef, pSelf->m_weaponId) ? 1 : -1;
}

// @func 0x006c6a90
__m128 Unk_14d4db0::vf_58(const void* a, const void* b)
{
    return vf_c8(a, b, true);
}

// @func 0x006c6ab0
U32 Unk_14d4db0::vf_a8(const void* pObj)
{
    // After a failed assert the original ends in an undefined instruction (the NULL call was removed).
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "GetHudAmmoCount", 0xa5d);
    return pSelf->vf_6b8();
}

// @func 0x006c6b20
// Id of the prompt icon or text [I].  There is no 'pSelf' assert here; NULL is dereferenced.
U32 Unk_14d4db0::vf_98(const void* pObj, Process* pWho)
{
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    Character* pPlayer = (Character*)sub_049c950(pWho);
    if (pPlayer == NULL)
        return 0;
    const Unk_WeaponDefinition* pDef = GetDefinition(pSelf->m_weaponId);
    if (pDef == NULL)
        return 0;
    const I32 kind = pDef->m_0c;
    const bool b = sub_04a1330(pPlayer, pSelf->m_weaponId, pSelf->field_710);
    if (kind == 5) {
        if (b && !sub_04a1360(pPlayer, pSelf->m_weaponId))
            return 0x9bdcabe0;
    } else if (b) {
        void* pAmmo = sub_045a0d0(pSelf->vf_6b0());
        if (pAmmo)
            return sub_008aa00(pAmmo, 0x6e9ab5e1);
    } else {
        if (!sub_04a1410(pPlayer, pDef, pSelf->m_weaponId))
            return 0;
        GetGameplay(pSelf->m_weaponId);   // looked up, not used
    }
    const U32 id = pSelf->m_weaponId;
    if (pSelf->field_710 == 0)
        return id;
    return sub_0be8610(id, "-upgraded", true);
}

// @func 0x006c6ce0
void Unk_14d4db0::vf_60(const void* a, const void* b, bool c, bool d)
{
    const Process* pWho = (const Process*)b;
    vf_b8(a, b, d, GetAvailability(a, pWho ? pWho->m_pHandle : NULL, pWho ? pWho->field_8c : 0), c);
}

// @func 0x006c6d60
void Unk_14d4db0::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    (void)b;
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "RequestInteract", 0xaaa);
    Character* pPlayer = (Character*)sub_049c950(pWho);
    if (pPlayer && sub_04a1330(pPlayer, pSelf->m_weaponId, pSelf->field_710) &&
        !sub_04a1360(pPlayer, pSelf->m_weaponId))
        return;
    pSelf->m_748 = (pSelf->m_748 & ~0x40) | (a << 6);
    Locator loc = pSelf->m_boundFrame.GetLocatorWs();

    const Unk_ProcessHandle sender = HandleOf(pObj);
    const Unk_ProcessHandle target = HandleOf(pWho);
    Unk_BoxedValue ret, p1, p2, p3;
    const Unk_BoxedValue p0 = BoxPointer(&loc, 0xc);
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    sub_0a71ca0(&ret, sender.m_pRec, sender.m_id, 0x4825a9f1, target.m_pRec, target.m_id, &p0, &p1, &p2, &p3);
}

// @func 0x006c6f40
void Unk_14d4db0::vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs)
{
    (void)pArgs;
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "OnInteract", 0xac5);
    if (IsNetGame()) {
        sub_041da90(pWho, pSelf->field_a8, -1.0f);
        g_15deb40.RemoveNetInteractable(pSelf->field_a8, true);
    }

    if (sub_049c950(pWho)) {
        Unk_WeaponItemInfo item;   // m_20 is set below
        item.m_ammo = -1;
        item.m_levels[0] = 0;
        item.m_levels[1] = 0;
        item.m_levels[2] = 0;
        item.m_14 = 0;
        item.m_18 = -1;
        item.m_1c = -1;
        item.m_24 = 0;
        // Not slot +0x6a0: the upgrade levels stay 0.
        item.m_weaponId = pSelf->m_weaponId;
        item.m_ammo = pSelf->vf_6b8();
        item.m_14 = pSelf->field_710;
        item.m_18 = pSelf->vf_740();
        item.m_1c = pSelf->vf_748();
        item.m_20 = pSelf->vf_750();
        Locator loc = pSelf->m_boundFrame.GetLocatorWs();

        Unk_Event event;
        sub_00134e0(&event, 0xfb1091a3, NULL, 0);
        PushParam(&event, BoxPointer(&item, 9));
        {
            Unk_BoxedValue v;
            *(I32*)&v.m_value = 0;
            v.m_type = 2;
            PushParam(&event, v);
        }
        PushParam(&event, BoxBool(false));
        PushParam(&event, BoxPointer(&loc, 0xc));
        PushParam(&event, BoxBool((pSelf->m_748 & 0x40) != 0));
        PushParam(&event, BoxBool(true));
        sub_0a72050(&event, pWho, false);

        if (!vf_e8()) {
            const Unk_WeaponDefinition* pDef = GetDefinition(pSelf->m_weaponId);
            if (pDef) {
                if (Process* pPlayer = sub_049c950(pWho))
                    sub_06c3a20(pSelf, pPlayer, pDef->m_c8, pDef->m_cc, pDef->m_d0);
            }
        }
        sub_0a7f5b0(pSelf);
        sub_0a72680(&event);
    } else if (Character* pNpc = sub_0095ba0(pWho)) {
        bool b = false;
        const U32 id = pSelf->m_weaponId;
        if (GiveWeapon(pNpc, id, pSelf->vf_6b8(), &b) != NULL || b)
            sub_0a7f5b0(pSelf);
    }
}

// @func 0x006c75c0
void Unk_14d4db0::vf_30(Process* pObj, Process* pWho, U32 c)
{
    (void)c;
    if (pWho == NULL)
        return;
    Process* pPlayer = sub_049c950(pWho);
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "RequestNetInteract", 0xafe);
    const Unk_WeaponDefinition* pDef = GetDefinition(pSelf->m_weaponId);
    if (pDef == NULL)
        return;
    if (pPlayer && !sub_04a1410(pPlayer, pDef, pSelf->m_weaponId)) {
        sub_041d5e0(pPlayer, pSelf->field_a8);
        return;
    }
    Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    SendPointerEvent(HandleOf(pObj), 0x4825a9f1, pWho, 0xc, &loc);
}

// @func 0x006c77d0
void Unk_14d4db0::vf_38(Process* pObj, U32 a, float b)
{
    (void)a;
    (void)b;
    ProcessWeaponBase* pSelf = AsWeapon(pObj);
    RECON_ASSERT(pSelf, "pSelf", WEAPON_BASE_FILE, "OnNetInteract", 0xb13);
    sub_0c84ff0(0x16, 1);   // stripped message [I]
    sub_0c84ff0(0x16, 0);
    g_15deb40.RemoveNetInteractable(pSelf->field_a8, true);
    if (sub_0418770(g_15dee08))
        g_160e7d0.sub_0687f80(HandleOf(pSelf));
}

// ---------------------------------------------------------------------------------------------------
// Destructors without members of their own, static initialiser
// ---------------------------------------------------------------------------------------------------

// @func 0x006c78b0 sym=_ZN11Unk_14d4db0D1Ev
// @func 0x006c78c0 sym=_ZN11Unk_14d4db0D0Ev
// Unk_14d4db0::~Unk_14d4db0 is inline in unk/game-weapon.h (empty; the original's derived
// destructors call the base destructor directly); emitted here with the vtable.

// The empty state destructors are inline in the headers, as in the original, where they call the
// destructor of Unk_ProcessStateObj (0xa7d4a0) directly.
// @func 0x006c78e0 sym=_ZN17ProcessWeaponBase6ActiveD1Ev
// @func 0x006c78f0 sym=_ZN17ProcessWeaponBase6ActiveD0Ev
// ProcessWeaponBase::Active::~Active is inline in unk/game-weapon.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.
// @func 0x006c7910 sym=_ZN17ProcessWeaponBase7DroppedD1Ev
// @func 0x006c7920 sym=_ZN17ProcessWeaponBase7DroppedD0Ev
// ProcessWeaponBase::Dropped::~Dropped is inline in unk/game-weapon.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.
// @func 0x006c7940 sym=_ZN17ProcessWeaponBase10NetDroppedD1Ev
// @func 0x006c7950 sym=_ZN17ProcessWeaponBase10NetDroppedD0Ev
// @func 0x006c7970 sym=_ZN17ProcessWeaponBase10BrokenBaseD1Ev
// @func 0x006c7980 sym=_ZN17ProcessWeaponBase10BrokenBaseD0Ev
ProcessWeaponBase::BrokenBase::~BrokenBase() {}

static inline void InitScriptPointer(Unk_ScriptPointer* p, U32 id)
{
    p->m_ptr = NULL;
    p->m_loadCount = -1;
    p->m_id = id;
    p->m_pInfo = NULL;
    sub_002e8f0(p);
}

// @func 0x006c79a0 sym=_GLOBAL__sub_I_process_weapon_base.cpp
static void RegisterTypes()
{
    g_1610340 = 0;
    InitScriptPointer(&g_1610348, 0x61d589d9);
    InitScriptPointer(&g_1610360, 0xb4ca46a6);
    InitScriptPointer(&g_1610378, 0x50cf921f);
    InitScriptPointer(&g_1610390, 0x8921b9b7);
    static const char kName[] = "ProcessWeaponBase";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16103b0, (void*)kName, id, ProcessWeaponBase_Factory, 0x10000,
                StringToStringId("NdAttachableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16103b0, g_1520448);
    sub_001b9a0(&g_1610440, kName, "Active", ProcessWeaponBase::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_1610460, kName, "Dropped", ProcessWeaponBase::Dropped::StateFactory,
                StringToStringId("Dropped", true), 5);
    sub_001b9a0(&g_1610480, kName, "NetDropped", ProcessWeaponBase::NetDropped::StateFactory,
                StringToStringId("NetDropped", true), 5);
    sub_001b9a0(&g_16104a0, kName, "BrokenBase", ProcessWeaponBase::BrokenBase::StateFactory,
                StringToStringId("BrokenBase", true), 5);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init684 { Unk_Init684() { RegisterTypes(); } } s_init684;
}  // namespace
