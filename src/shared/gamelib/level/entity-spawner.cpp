// entity-spawner.cpp
//
// TU 772, 32 functions, 0x795680 .. 0x79778e.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/entity-spawner.cpp
//
// EntitySpawner [N: messages 'EntitySpawner::Spawn: ...', '\nEntitySpawner "%s":\n']
// is a placed entity of a level: a local locator, a name, a process type, flags, the
// owning level, an optional parent spawner (whose process it attaches to), the schema
// property table (TU 774 accessors) and an optional task-graph node that gates it.
// Spawn creates the process through the process spawn info (process-spawn-info.cpp,
// new-process.cpp).  A block of six hooks (g_16442c0) lets the game refine the birth
// checks and observe init / kill.
//
// Property keys used here (string ids; texts UNRESOLVED): 0x7248708a level id that
// must be loaded ('EXCLA'), 0x990eb6f7 attach point on the parent's object,
// 0xe1a8c886 / 0x27d44dac task node, 0xbe92d858 (value 0xb0c2d1bf: birth depends on
// game interface slot +0x38), 0xe5d5e502 flag 0x10000, 0x351ff562 flag 0x80.
#include "unk/level.h"
#include "unk/msg.h"

// ---- globals (bss) ----
U8 g_16442bd;                          // 0x16442bd [V] cleared by entity-spawner-group.cpp
U8 g_16442be;                          // 0x16442be [V]
Unk_SpawnerHooks g_16442c0;            // 0x16442c0 hook block (external: addressed through lea)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/entity-spawner.cpp";

static const float kIdentityRot[4] = { 0.0f, 0.0f, 0.0f, 1.0f };   // 0x111a120 / 0x111a130

// Parent space of a spawner without a parent spawner: the level's moving frame when it
// has one (+0x90, or +0xb0 when the job query succeeds with a negative +0x38 byte),
// else the level origin with no rotation.  Inlined at three sites.  [I helper]
static inline Locator LevelSpace(const Level* pLevel)
{
    Locator l;
    const Unk_LevelFrame* f = pLevel->field_1b0;
    if (f == NULL) {
        l.m_pos = pLevel->m_origin;
        l.m_rot = Unk_Vec4(_mm_loadu_ps(kIdentityRot));
    } else {
        Unk_c6acc0_out info;
        bool ok = sub_0c6acc0(&info);
        l = (ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90;
    }
    return l;
}

// parent * local (position rotated by the parent rotation, rotations multiplied).
static inline Locator Compose(const Locator& parent, const Locator& local)
{
    return Locator(_mm_add_ps(parent.m_pos.m, UnkQ_Rotate(parent.m_rot.m, local.m_pos.m)),
                   UnkQ_Mul(parent.m_rot.m, local.m_rot.m));
}


// The spawner's process without the access hooks (pid comparison only).  [I helper]
static inline bool HasLiveProcess(const EntitySpawner* p)
{
    return p->m_hProcess != NULL && p->m_processId != 0 && p->m_hProcess->m_pProcess != NULL &&
           p->m_hProcess->m_pProcess->field_8c == p->m_processId;
}

// @func 0x00795680
// Clears a hook block.
void sub_0795680(Unk_SpawnerHooks* pHooks)
{
    memset(pHooks, 0, sizeof(*pHooks));
}

// @func 0x00795690
// Installs a hook block.
void sub_0795690(const Unk_SpawnerHooks* pHooks)
{
    g_16442c0 = *pHooks;
}

// @func 0x007956b0
Unk_SpawnerHooks* sub_07956b0()
{
    return &g_16442c0;
}

// @func 0x007956c0
// AddLoginChunk [N]: pushes a node onto the spawner's login-chunk list.
void AddLoginChunk(EntitySpawner* p, Unk_LoginChunk* pNode)
{
    RECON_ASSERT(pNode->m_pNext == NULL, "pNode->m_pNext == NULL", s_file, "AddLoginChunk", 0x40);
    pNode->m_pNext = p->m_pLoginChunks;
    p->m_pLoginChunks = pNode;
}

// @func 0x00795720
// Default state of a spawner (identity locator, everything else cleared).  The members
// +0x60, +0x70..+0x80 are not written.  INFERRED: constructor body.
void sub_0795720(EntitySpawner* p)
{
    p->m_loc.m_pos = Unk_Vec4(_mm_setzero_ps());
    p->m_loc.m_rot = Unk_Vec4(_mm_loadu_ps(kIdentityRot));
    p->m_name = NULL;
    p->m_nameId = 0;
    p->m_hProcess = NULL;
    p->m_processId = 0;
    p->m_processType = 0;
    p->m_artGroup = NULL;
    p->m_pLevel = NULL;
    p->m_pProps = NULL;
    p->m_flags = 0;
}

// @func 0x00795780
// May the spawner birth now?  The reason codes of the inlined check are the debug
// texts NOPRC (no process type), TASK (task node inactive or task error 0x200), AUTOB
// (noAutoBirth), PARNT (parent cannot birth and has no live process), EXCLA (required
// level 0x7248708a not loaded, flag 0x10000), PVALD (parent object refuses,
// 0x795990); else the hook's reason.  True when there is no reason.
bool sub_0795780(const EntitySpawner* p)
{
    StringId32 levelId = 0;
    if ((p->m_flags & 0x10000) && p->m_pProps != NULL)
        levelId = Unk_GetPropStringId(p->m_pProps, 0x7248708a);

    const char* reason;
    if (p->m_processType == 0) {
        reason = "NOPRC";
    } else if (p->m_pTaskNode != NULL && !sub_0837a60(p->m_pTaskNode)) {
        reason = "TASK";
    } else if (p->m_flags & 0x200) {
        reason = "TASK";
    } else if (p->m_flags & 0x2) {
        reason = "AUTOB";
    } else {
        if (p->m_pParent != NULL && !sub_0795780(p->m_pParent)) {
            if (p->m_pParent->GetProcess() == NULL)
                return false;   // "PARNT"
        }
        if (levelId != 0 && (p->m_flags & 0x10000) && !sub_07a0370(Unk_GetLevelMgr(), levelId))
            reason = "EXCLA";
        else if (!sub_0795990(p, 0))
            reason = "PVALD";
        else
            reason = g_16442c0.m_pBirthBlockReason ? g_16442c0.m_pBirthBlockReason(p) : NULL;
    }
    return reason == NULL;
}

// @func 0x00795950
// Required level id (property 0x7248708a), 0 without properties.
StringId32 sub_0795950(const EntitySpawner* p)
{
    StringId32 levelId = 0;
    if (p->m_pProps != NULL)
        levelId = Unk_GetPropStringId(p->m_pProps, 0x7248708a);
    return levelId;
}

// @func 0x00795990
// Asks the parent's object (TU 818) whether this spawner may birth: true without a
// parent, false when the parent has no live process.  The spawn info passed is built
// from the spawner (type 0) or from the given type.
bool sub_0795990(const EntitySpawner* p, StringId32 type)
{
    if (p->m_pParent == NULL)
        return true;
    Process* pParentProc = p->m_pParent->GetProcess();
    if (pParentProc == NULL)
        return false;
    Unk_AttachObj* pObj = sub_07dbfd0(pParentProc);
    if (type == 0) {
        Unk_SpawnInfo_14ed1f0 info((void*)p);
        return pObj ? sub_07e1300(pObj, &info) : true;
    }
    Unk_SpawnInfo_14ed1f0 info(type);
    return pObj ? sub_07e1300(pObj, &info) : true;
}

// @func 0x00795ac0
// Nothing (more) to do for this spawner: no task node and one of no process type,
// noAutoBirth, the g_181a770 checks for 0x20000 / 0x40000, flags 0x228, or a live
// process without flag 0x1000.
bool sub_0795ac0(const EntitySpawner* p)
{
    if (p->m_pTaskNode != NULL)
        return false;
    if (p->m_processType == 0)
        return true;
    if (p->m_flags24 & 2)
        return true;
    if ((p->m_flags24 & 0x20000) && sub_0aebba0(g_181a770))
        return true;
    if ((p->m_flags24 & 0x40000) && sub_0aebb90(g_181a770))
        return true;
    if (p->m_flags24 & 0x228)
        return true;
    if (HasLiveProcess(p) && (p->m_flags24 & 0x1000) == 0)
        return true;
    return false;
}

// @func 0x00795b80
// May the spawner spawn its process now?  (Birth checks plus: no live or dying
// process, and not killed unless 0x1000.)  When only the parent object refuses and
// g_16442be is set, the world locator is computed and discarded.  The hook decides
// last (true without a hook).
bool sub_0795b80(const EntitySpawner* p)
{
    if (p->m_pTaskNode != NULL && !sub_0837a60(p->m_pTaskNode))
        return false;
    if (p->m_processType == 0)
        return false;
    if (p->m_hProcess != NULL) {
        if (HasLiveProcess(p))
            return false;
        Process* pOld = p->m_hProcess->m_pProcess;
        if (pOld != NULL && (pOld->m_flags & 4))
            return false;
    }
    U32 f = p->m_flags;
    if ((f & 2) || (f & 0x1004) == 4)
        return false;
    if ((f & 0x20000) && sub_0aebba0(g_181a770))
        return false;
    if ((f & 0x40000) && sub_0aebb90(g_181a770))
        return false;
    if (f & 0x228)
        return false;
    if (!sub_0795990(p, 0)) {
        if (g_16442be)
            (void)sub_0795d20(p);
        return false;
    }
    if ((p->m_flags & 0x10000) && p->m_pProps != NULL) {
        StringId32 levelId = Unk_GetPropStringId(p->m_pProps, 0x7248708a);
        if (levelId != 0 && !sub_07a0370(Unk_GetLevelMgr(), levelId))
            return false;
    }
    return g_16442c0.m_pCanSpawn ? g_16442c0.m_pCanSpawn(p) : true;
}

// @func 0x00795d20
// World locator: the local locator in the parent space.  The parent space is the
// attach point (property 0x990eb6f7) of the parent's object when the parent has a live
// process with an object, else the parent spawner's world locator (recursion), else
// the level space.
Locator sub_0795d20(const EntitySpawner* p)
{
    const EntitySpawner* pParent = p->m_pParent;
    if (pParent == NULL)
        return Compose(LevelSpace(p->m_pLevel), p->m_loc);

    Locator parentLoc;
    Process* pProc = pParent->GetProcess();
    Unk_AttachObj* pObj = pProc ? sub_07dbfd0(pProc) : NULL;
    if (pObj != NULL) {
        StringId32 attach = Unk_GetPropStringId(pParent->m_pProps, 0x990eb6f7);
        parentLoc = sub_07e5850(pObj, attach);
    } else {
        parentLoc = sub_0795d20(pParent);
    }
    return Compose(parentLoc, p->m_loc);
}

// @func 0x00796030
// True when there is no parent or the parent's process is alive.
bool sub_0796030(const EntitySpawner* p)
{
    if (p->m_pParent == NULL)
        return true;
    return p->m_pParent->GetProcess() != NULL;
}

// @func 0x007960d0
// Process of the parent spawner (NULL without one).
Process* sub_07960d0(const EntitySpawner* p)
{
    if (p->m_pParent == NULL)
        return NULL;
    return p->m_pParent->GetProcess();
}

// @func 0x00796160
// Process of the parent spawner when it is of the kind g_164628c.
NdGameObject* sub_0796160(const EntitySpawner* p)
{
    if (p->m_pParent == NULL)
        return NULL;
    Process* pProc = p->m_pParent->GetProcess();
    if (pProc == NULL)
        return NULL;
    return sub_07dbfd0(pProc);
}

// String id property of a spawner, `def` without it.
static inline StringId32 Unk_GetSpawnerPropId(const EntitySpawner* p, StringId32 key, StringId32 def)
{
    // Q14: the default lives in an 8-byte slot, set before the table is read [V 0x796291].
    union { StringId32 m_id; U64 m_raw; } d;
    d.m_id = def;
    const Unk_EntityDbValue* v = sub_079ea80(p->m_pProps, key);
    return v ? sub_079eba0(v, &d.m_id) : def;
}

// @func 0x007961f0
// Asks the parent's object (virtual slot +0x418) about this spawner's attach point.
U64 sub_07961f0(const EntitySpawner* p)
{
    Unk_AttachObj* pObj = NULL;
    if (p->m_pParent != NULL) {
        Process* pProc = p->m_pParent->GetProcess();
        if (pProc != NULL)
            pObj = sub_07dbfd0(pProc);
    }
    StringId32 attach = Unk_GetSpawnerPropId(p, 0x990eb6f7, 0);
    if (pObj == NULL)
        return 0;
    typedef U64 (*Fn418)(Unk_AttachObj*, StringId32);
    return ((Fn418)(*(void***)pObj)[0x418 / 8])(pObj, attach);
}

// @func 0x007962e0
// Binding to the parent's object at the attach point; identity binding without one.
Unk_Binding sub_07962e0(const EntitySpawner* p)
{
    Unk_AttachObj* pObj = NULL;
    if (p->m_pParent != NULL) {
        Process* pProc = p->m_pParent->GetProcess();
        if (pProc != NULL)
            pObj = sub_07dbfd0(pProc);
    }
    StringId32 attach = Unk_GetSpawnerPropId(p, 0x990eb6f7, 0);
    if (pObj == NULL)
        return Unk_Binding();
    return sub_07e5540(pObj, attach);
}

// @func 0x007963e0
// Must the spawner's process be killed because its task node became inactive?  Only
// with a task node and neither flag 0x80 nor 0x8000.
bool sub_07963e0(const EntitySpawner* p)
{
    if (p->m_pTaskNode == NULL)
        return false;
    const U32 f = p->m_flags24;
    if ((f & 0x80) || (f & 0x8000))
        return false;
    return !sub_0837a60(p->m_pTaskNode);
}

// @func 0x00796410
// Kills the spawner's process: the kill hook runs first; a process that accepts
// (slot +0xd8) gets the reason passed to its state-script instance and its tree
// killed.  Flags: clear 0x1, 0x4, 0x8, 0x10, 0x20 [V mask 0xffffc2] and, with 0x4000,
// also clear 0x4000 and 0x40 and set noAutoBirth.
void sub_0796410(EntitySpawner* p, const char* reason)
{
    Process* pProc = p->GetProcess();
    if (g_16442c0.m_pOnKill != NULL)
        g_16442c0.m_pOnKill(p);
    if (pProc != NULL && pProc->vf_d8()) {
        SsInstance* pInst = sub_0764c10(pProc);
        if (pInst != NULL)
            sub_07643b0(pInst, reason);
        sub_0a7f5b0(pProc);
    }
    const U32 f = p->m_flags24;
    p->m_flags24 = !(f & 0x4000) ? (f & 0xffffc2) : ((f & 0xffbfc0) | 2);
}

// @func 0x00796520
void sub_0796520(EntitySpawner* p)
{
    sub_0796410(p, "unknown");
}

// @func 0x00796530
// EntitySpawner::Spawn [N: message prefix].  Builds the spawn info (type +0x40, parent
// process "DefaultTree", locator = pLoc or the world locator, pArg), lets the game
// interface (slot +0x90) substitute it, checks that the type is registered, then
// spawns.  attachLevel == 0 attaches the new process to the required level (property
// 0x7248708a) or the spawner's level and records it as the spawner's process.
Process* sub_0796530(EntitySpawner* p, void* pArg, const Locator* pLoc, I16 spawnArg, U32 arg64,
                     U32 arg68)
{
    Locator loc = pLoc ? *pLoc : sub_0795d20(p);

    Unk_SpawnInfo_14ed1f0 info(p->m_processType, g_1769bb0.field_c0, &loc, pArg);
    info.field_58 = p;
    U8 scratch[0x100];
    struct { void* a; void* b; Unk_ProcessSpawnInfo* c; } ctx = { scratch, scratch, &info };
    Unk_ProcessSpawnInfo* pInfo =
        Unk_GetGameIface()->vf_90(p, &loc, pArg, &ctx, &info);
    if (pInfo == NULL)
        pInfo = &info;

    if (!sub_0bec120(&g_1a89ce8, pInfo->m_type)) {
        sub_0c84610(6);
        sub_0c84a70("EntitySpawner::Spawn: '%s' could not find type '%s'. Please verify that the schema's "
                    "SpawnClass is correct and that this class has been registered.\n",
                    p->m_name, "");
        p->m_flags |= 8;
        return NULL;
    }
    Unk_SpawnInfo_14ed1f0* pFull = (Unk_SpawnInfo_14ed1f0*)pInfo;
    if (pFull->field_70 == 0)
        pFull->field_70 = (U64)p->m_pParent;
    pFull->field_64 = arg64;
    pFull->field_68 = (I32)arg68;

    p->m_flags = (p->m_flags & 0xff000000) | (((p->m_flags & 0xfff7fb) | ((U32)(U8)spawnArg << 11)) & 0xffffff);
    I32 err;
    Process* pProc = sub_0a80bb0(pInfo, &err);
    p->m_flags &= ~0x80000u;
    U32 f;
    if (pProc == NULL) {
        sub_0c84610(6);
        if (err == 0xcf10004) {
            sub_0c84a70("EntitySpawner::Spawn: unable to spawn process for entity %s - OUT OF MEMORY\n",
                        p->m_name);
            p->m_flags |= 0x10;
        } else {
            sub_0c84a70("EntitySpawner::Spawn: unable to spawn process for entity %s\n", p->m_name);
        }
        f = p->m_flags | 8;
        p->m_flags = (p->m_flags & 0xff000000) | (f & 0xffffff);
        return NULL;
    }
    if ((U8)spawnArg == 0) {
        if (pProc->vf_d8()) {
            Level* pLevel = NULL;
            if (p->m_pProps != NULL) {
                StringId32 levelId = Unk_GetPropStringId(p->m_pProps, 0x7248708a);
                if (levelId != 0)
                    pLevel = sub_079f680(Unk_GetLevelMgr(), levelId);
            }
            if (pLevel == NULL)
                pLevel = p->m_pLevel;
            sub_0a7f3f0(pProc, pLevel);
        }
        p->m_hProcess = pProc->m_pHandle;
        p->m_processId = pProc->field_8c;
    }
    f = p->m_flags;
    if (f & 0x4000)
        f = (f & 0xffffbfe4) | 3;
    else
        f = (f & 0xffffffe6) | 1;
    p->m_flags = (p->m_flags & 0xff000000) | (f & 0xffffff);
    return pProc;
}

// @func 0x00796840
// The spawner's process when it is of the kind g_164628c.
NdGameObject* sub_0796840(const EntitySpawner* p)
{
    Process* pProc = p->GetProcess();
    if (pProc == NULL)
        return NULL;
    return sub_07dbfd0(pProc);
}

// @func 0x007968d0
// Locator relative to the level: the level origin added to the local position at the
// root (no rotation), composed through the parent spawners.
Locator sub_07968d0(const EntitySpawner* p)
{
    if (p->m_pParent == NULL) {
        Locator l;
        l.m_rot = p->m_loc.m_rot;
        l.m_pos = Unk_Vec4(_mm_add_ps(p->m_loc.m_pos.m, p->m_pLevel->m_origin.m));
        return l;
    }
    return Compose(sub_07968d0(p->m_pParent), p->m_loc);
}

// @func 0x00796a00
// Root locator in level space only when flag 0x100000 is set (identity otherwise),
// composed through the parent spawners.
Locator sub_0796a00(const EntitySpawner* p)
{
    if (p->m_pParent != NULL)
        return Compose(sub_0796a00(p->m_pParent), p->m_loc);
    if ((p->m_flags & 0x100000) == 0)
        return Locator(_mm_setzero_ps(), _mm_loadu_ps(kIdentityRot));
    return Compose(LevelSpace(p->m_pLevel), p->m_loc);
}

// @func 0x00796c40
// Sets the local locator from a world-space bound frame: local = inverse(parent) *
// world, with the parent space as in 0x795d20.
void sub_0796c40(EntitySpawner* p, BoundFrame* pFrame)
{
    Locator parentLoc;
    const EntitySpawner* pParent = p->m_pParent;
    if (pParent == NULL) {
        parentLoc = LevelSpace(p->m_pLevel);
    } else {
        Process* pProc = pParent->GetProcess();
        Unk_AttachObj* pObj = pProc ? sub_07dbfd0(pProc) : NULL;
        if (pObj != NULL)
            parentLoc = sub_07e5850(pObj, Unk_GetPropStringId(pParent->m_pProps, 0x990eb6f7));
        else
            parentLoc = sub_0795d20(pParent);
    }
    Locator world = pFrame->GetLocatorWs();
    __m128 invRot = UnkQ_Conj(parentLoc.m_rot.m);
    p->m_loc.m_pos = Unk_Vec4(UnkQ_InvRotate(parentLoc.m_rot.m,
                                                 _mm_sub_ps(world.m_pos.m, parentLoc.m_pos.m)));
    p->m_loc.m_rot = Unk_Vec4(UnkQ_Mul(invRot, world.m_rot.m));
}

// @func 0x00796fb0
// Bound frame of the spawner: world locator bound to the parent's attach point.
BoundFrame sub_0796fb0(const EntitySpawner* p)
{
    Locator loc = sub_0795d20(p);
    Unk_Binding binding = sub_07962e0(p);
    return BoundFrame(loc, binding);
}

// @func 0x00797000
// Resolves the task node from properties 0xe1a8c886 / 0x27d44dac; an unknown node
// sets the task-error flag 0x200.
void sub_0797000(EntitySpawner* p)
{
    const Unk_EntityDbTable* pProps = p->m_pProps;
    // Q14: each default sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { StringId32 m_value; } def1 = {0};
    const Unk_EntityDbValue* v = sub_079ea80(pProps, 0xe1a8c886);
    StringId32 a = v ? sub_079eba0(v, &def1.m_value) : 0;
    struct { StringId32 m_value; } def2 = {0};
    v = sub_079ea80(pProps, 0x27d44dac);
    if (v == NULL)
        return;
    StringId32 b = sub_079eba0(v, &def2.m_value);
    if (a == 0 || b == 0)
        return;
    p->m_pTaskNode = sub_0834db0(g_164a780, a, b);
    if (p->m_pTaskNode == NULL) {
        sub_0c84610(6);
        sub_0c84a70("EntitySpawner '%s' references unknown task subnode '%s %s'!!!\n", p->m_name, "", "");
        p->m_flags |= 0x200;
    }
}

// Byte-wise bit reversal: each byte is reversed with the multiply/mask idiom
// ((b * 0x0802 & 0x22110) | (b * 0x8020 & 0x88440)) * 0x10101 >> 16 and the byte order
// is swapped [V 0x7970ee..: imul 0x802 / 0x8020, and 0x22110 / 0x88440, imul 0x10101].
// INFERRED: written as an inline helper in the original (no builtin is used).
static inline uint32_t ReverseBits8(uint32_t b)
{
    return ((((b * 0x0802u) & 0x22110u) | ((b * 0x8020u) & 0x88440u)) * 0x10101u >> 16) & 0xffu;
}

static inline uint32_t ReverseBits32(uint32_t v)
{
    return (ReverseBits8(v & 0xff) << 24) | (ReverseBits8((v >> 8) & 0xff) << 16) |
           (ReverseBits8((v >> 16) & 0xff) << 8) | ReverseBits8(v >> 24);
}

// @func 0x007970c0
// Post-load initialisation: the flag word is stored bit-reversed in the data and is
// reversed in place; +0x58 holds a pointer to the level pointer until here.  Then
// the task node, birth control (0xbe92d858), the init hook, flags 0x10000 / 0x80
// from properties, and flag 0x100000 is set.
void sub_07970c0(EntitySpawner* p)
{
    p->m_flags = ReverseBits32(p->m_flags);
    p->m_pLevel = *(Level**)p->m_pLevel;
    sub_0797000(p);
    const Unk_EntityDbTable* pProps = p->m_pProps;
    StringId32 def = 0;
    const Unk_EntityDbValue* v = sub_079ea80(pProps, 0xbe92d858);
    if (v != NULL && sub_079eba0(v, &def) == 0xb0c2d1bf) {
        bool b = Unk_GetGameIface()->vf_38();
        p->m_flags = (p->m_flags & ~2u) | (b ? 0 : 2);
    }
    if (g_16442c0.m_pOnInit != NULL)
        g_16442c0.m_pOnInit(p);
    bool def10000 = false;
    v = sub_079ea80(pProps, 0xe5d5e502);
    bool b10000 = v ? sub_079eb50(v, &def10000) : false;
    p->m_flags = (p->m_flags & ~0x10000u) | ((U32)b10000 << 16);
    bool def80 = false;
    v = sub_079ea80(pProps, 0x351ff562);
    U32 b80 = v ? (U32)sub_079eb50(v, &def80) << 7 : 0;
    U32 f = (p->m_flags & 0xefff7f) | b80;
    p->m_flags = (p->m_flags & 0xff000000) | ((f + 0x100000) & 0xffffff);
}

// @func 0x007972d0
// Debug dump of a spawner (name, type, art group, level, parent, local and world
// locators, flags, schema properties by type, login data, process state).
void sub_07972d0(const EntitySpawner* p, Unk_DebugPrinter* pOut)
{
    pOut->Printf("\nEntitySpawner \"%s\":\n", p->m_name);
    pOut->Printf("  Process Type: '%s\n", "");
    pOut->Printf("  Art Group: \"%s\"\n", p->m_artGroup);
    pOut->Printf("  Level: \"%s\"\n", p->m_pLevel->m_name);
    pOut->Printf("  Parent Spawner: \"%s\"\n", p->m_pParent ? p->m_pParent->m_name : "(none)");
    float lp[4], lr[4];
    _mm_storeu_ps(lp, p->m_loc.m_pos.m);
    _mm_storeu_ps(lr, p->m_loc.m_rot.m);
    pOut->Printf("  Local Pos/Quat: (%4.2f, %4.2f, %4.2f) / (%4.2f, %4.2f, %4.2f, %4.2f)\n",
                 (double)lp[0], (double)lp[1], (double)lp[2], (double)lr[0], (double)lr[1], (double)lr[2],
                 (double)lr[3]);
    Locator w = sub_0795d20(p);
    float wp[4], wr[4];
    _mm_storeu_ps(wp, w.m_pos.m);
    _mm_storeu_ps(wr, w.m_rot.m);
    pOut->Printf("  World Pos/Quat: (%4.2f, %4.2f, %4.2f) / (%4.2f, %4.2f, %4.2f, %4.2f)\n",
                 (double)wp[0], (double)wp[1], (double)wp[2], (double)wr[0], (double)wr[1], (double)wr[2],
                 (double)wr[3]);
    pOut->Printf("  Flags: ");
    pOut->Printf((p->m_flags & 2) ? "noAutoBirth " : "");
    pOut->Printf((p->m_flags & 4) ? "killed " : "");
    pOut->Printf((p->m_flags & 8) ? "birthError " : "");
    pOut->Printf((p->m_flags & 0x20) ? "dataError " : "");
    pOut->Printf("\n");   // 0x111a4d7 [I: newline]
    pOut->Printf("  Schema Properties:\n");
    const Unk_EntityDbTable* pProps = p->m_pProps;
    if (pProps != NULL && pProps->m_count != 0) {
        for (const Unk_EntityDbRecord* r = pProps->m_pRecords; r != pProps->m_pRecords + pProps->m_count; ++r) {
            const Unk_EntityDbValue* v = r->m_pValue;
            pOut->Printf("    '%s: ", "");
            switch (v->m_type) {
            case 1: {
                I32 def = 0;
                pOut->Printf("%d\n", sub_079eb40(v, &def));
                break;
            }
            case 4: {
                float def = 0.0f;
                pOut->Printf("%f\n", (double)sub_079ebe0(v, &def));
                break;
            }
            case 5: {
                const char* def = NULL;
                pOut->Printf("\"%s\"\n", sub_079ebd0(v, &def));
                break;
            }
            case 7:
            case 8:
            case 9: {
                Unk_Vec4 def(_mm_setzero_ps());
                float f[4];
                _mm_storeu_ps(f, sub_079ec10(v, &def).m);
                pOut->Printf("(%4.2f, %4.2f, %4.2f)\n", (double)f[0], (double)f[1], (double)f[2]);
                break;
            }
            case 0xd: {
                StringId32 def = 0;
                sub_079eba0(v, &def);
                pOut->Printf("%s\n", "");
                break;
            }
            default:
                pOut->Printf("unsupported print type\n");
                break;
            }
        }
    }
    if (p->m_pLoginData != NULL)
        pOut->Printf("  Has login data\n");
    pOut->Printf("  Process: %s\n", HasLiveProcess(p) ? "active" : "inactive");
}

// @func 0x00797720
// Clears noAutoBirth and sets 0x4000 (cleared again by the next kill or spawn).
void sub_0797720(EntitySpawner* p)
{
    // Q14: Update just the three flag bytes to leave the adjacent byte untouched.
    U32 f = 0;
    __builtin_memcpy(&f, &p->m_flags, 3);
    f = (f & 0xffbffd) + 0x4000;
    __builtin_memcpy(&p->m_flags, &f, 3);
}

// @func 0x00797750
// Calls hook +0x28 when set (arguments forwarded).
void sub_0797750(EntitySpawner* p)
{
    if (g_16442c0.m_pHook28 != NULL)
        g_16442c0.m_pHook28(p);
}

// @func 0x00797770
// Writes the flag word to a bit stream.
void sub_0797770(const EntitySpawner* p, Unk_BitStream* pStream)
{
    pStream->sub_0bfeb40(p->m_flags);
}

// @func 0x00797780
// Reads the flag word from a bit stream.
void sub_0797780(EntitySpawner* p, Unk_BitStream* pStream)
{
    pStream->sub_0bff9c0(&p->m_flags);
}
