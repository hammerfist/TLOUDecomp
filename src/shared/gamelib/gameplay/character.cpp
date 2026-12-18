class AnimLayer;
// shared/src/gamelib/gameplay/character.cpp (TU 801, 0x7be660..0x7c29a3, 85 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// Character: the abstract base of every animated, ragdoll-capable actor (type record
// 0x1645530 "Character", parent "NdGameObject", factory returns NULL).  Subclasses:
// NdProcessRagdoll (TU 793), ProcessRagdoll, NpcStandIn, PlayerBase and others outside
// this batch.  The TU also registers the states "Active" / "Dead" (priority 6) and the
// snapshot type "CharacterSnapshot" (parent "NdGameObjectSnapshot", 0x160 bytes).
//
// What the code does (roles [I]):
//   * vf_60 Init: defaults, the NdGameObject init, a controller from sub_07b21b0, a
//     0x290-byte helper object, the handle list at +0x488;
//   * ragdoll control on two paths: the composite body of NdGameObject (+0x210) or, when
//     g_1525c90[1] is set, a second composite body at +0x498 created on demand;
//   * up to six attached processes spawned from a spawn-record array (sub_07bef60);
//   * a nearby-character list cached per frame (sub_07c1f30, through the character
//     manager g_1645d10, TU 807).
//
// Names with image evidence: FadeOutRagdollPower (__FUNCTION__ string, DB),
// IsRagdollPhysicalized (assert expression 'IsRagdollPhysicalized()' in
// FadeOutRagdollPower whose inlined test is this function's body), Character /
// CharacterSnapshot / the states (registration strings).  Everything else is sub_ / vf_.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/startup.h"      // g_1524a70, sub_0c84610, sub_0c84a70

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define CHARACTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/character.cpp"

// Raw member access for classes whose layout is owned elsewhere or unknown. [I]
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))
// Virtual call through a slot whose header signature is frozen with a different type
// (see the proposals in docs/subsystems/gamelib-gameplay.md). [I]
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites here; roles [I]).
// ---------------------------------------------------------------------------
void*  sub_07dea90(Process* pObj);                           // anim/skeleton data
void*  sub_07e0050(Process* pObj);
void   sub_07de110(Process* pObj, Unk_ProcessSpawnInfo* pInfo);
void   sub_07e0830(Process* pObj, U32 a);
// sub_07b21b0 (TU 790, creates the Unk_HealthCtrl controller for vf_60): unk/game-object.h
void   sub_0ad0930(void* p, U32 flags);
void   sub_095e9a0(void* p);                                 // 0x290-byte object constructor
void   sub_095eaf0(void* p, Process* pOwner);
I16    sub_09c78a0(void* pSkel, StringId32 jointId);         // joint index, < 0 when absent
const Locator* sub_09f6a80(void* pJoints, I32 index) __asm__("_Z11sub_09f6a80PK17Unk_AnimDataSub28j");        // joint locator
void   sub_0935bc0(void* p);                                 // +0x4a0 constructor
void   sub_0927c10(void* p);                                 // +0x4a0 destructor
void   sub_0a360b0(void* pTable, I32 id);
extern U8 g_172e520[];
void   sub_0a7f5c0(Unk_ProcessHandleRec* pRec, U32 id);      // kill the process of a handle (process.cpp)
bool   sub_08e4250();                                        // physics ragdolls enabled [I]
extern U8 g_1525c90[];                                       // [1]: alternative ragdoll path
extern U8 g_16455c0;
extern U8 g_16455c1;
extern U8 g_16455c3;
extern U8 g_16bc968;
extern U8 g_1647380;
extern U8 g_15206a8;
extern U8 g_15206d4[];
extern U8 g_172ad80[];
// character-manager.cpp (TU 807): Unk_CharacterManager, g_1645d10 (game-object.h)
// physics (TUs 9xx)
void   sub_091a260(void* p);                                 // composite body constructor
I32    sub_091b1d0(void* pBody, void* pDesc);                // create; > 0 = error
void   DestroyAllRigidBodies(void* pBody);                   // 0x91c920 [DB name]
void   DestroyCompositeBody(void* pBody);                    // 0x91c7d0 [DB name]
void   SetAnimBlend(float blend, void* pBody, I32 a);        // 0x922ab0 [DB name]
void   sub_0922a80(float t, void* pBody, I32 a);
void   sub_0922c20(float t, void* pBody, I32 a);
void   sub_091c500(void* pBody, U32 mode);
void   sub_091dd60(void* pBody, U32 a);
void   sub_091ce70(void* pBody, U32 a);
void   sub_0921890(float f, void* pBody);
void   sub_09218e0(void* pBody);
bool   sub_0921ae0(void* pBody);
void*  sub_0921b30(void* pBody);
bool   sub_0920e40(void* pBody);
void   sub_0920fd0(void* pBody);
void   sub_0920a90(void* pBody);
void   sub_0920aa0(void* pBody, I64 delta, uintptr_t lo, uintptr_t hi);
void   sub_091e840(void* pBody);
void   sub_08fac40(float t, void* p, U32 a);
void   sub_08fd430(void* p, U32 a);
void   sub_08fce70(float t, void* p);
void   sub_08fab90(void* p);
void   sub_0940f60(void* pRagdoll, U32 a);
void   sub_0940210(void* pRagdoll, const StringId32* pIds, U32 n);
void   sub_0940460(void* pRagdoll, const StringId32* pIds, U32 n);
void   sub_09428c0(void* pRagdoll, U32 a);
void   sub_09429d0(float t, void* pRagdoll, U32 a);
void   sub_0942a60(float t, void* pRagdoll);
bool   sub_0942b00(void* pRagdoll);
void   sub_0943db0(void* pRagdoll, U32 a);
void   sub_0945580(void* pRagdoll);
bool   sub_0945860(void* pRagdoll);
bool   sub_08d5aa0(void* pRagdoll);
U32    sub_08d2850(void* pRagdoll);
void*  sub_08d4bb0(void* pRagdoll, I32 i);
void   sub_0f692f0(void* p);
void   sub_090b000(Locator* pOut, void* pBody);
void   sub_090b570(void* pBody, const Locator* pLoc);
StringId32 sub_0907650(void* p);
// animation (TUs 9xx)
void*  sub_09fa9e0(void* pAnimControl, StringId32 layer);
void*  sub_09fa440(void* pAnimControl, StringId32 layer);
void*  sub_09fa4a0(void* pAnimControl, StringId32 layer, U32 a, U32 b, void* p);
void*  sub_09fa230(void* pAnimControl, StringId32 layer);
void*  sub_09fa290(void* pAnimControl, StringId32 layer, U32 a, U32 b, void* p);
void*  sub_09fa100(void* pAnimControl, StringId32 layer);
I32    sub_09fbc70(void* pLayer);
void*  sub_09fbd30(void* pLayer);
float  sub_09e2e50(void* pInst) __asm__("_ZNK21Unk_AnimStateInstance11sub_09e2e50Ev");
void   sub_09c6e90(AnimLayer* pLayer, U8 a, float t);
void   sub_0933eb0(StringId32 id);
float  GetProcessDeltaTime();

// ---------------------------------------------------------------------------
// Local types.
// ---------------------------------------------------------------------------
// Handle list at Character+0x488 (vf_60, sub_07c1f30). [V]
struct Unk_HandleList
{
    Unk_ProcessHandle* m_data;    // +0x00
    U32                m_count;   // +0x08
    U32                m_frame;   // +0x0c frame the list was refreshed (g_1524a70.field_18->+0x38)
};

// CharacterSnapshot (type record g_1645630, 0x160 bytes): only the members written here. [V]
struct Unk_CharacterSnapshot
{
    U8      pad_00[8];
    void*   m_pTypeRecord;   // +0x08
    U8      pad_10[0x119];
    // +0x129: one byte of bitfields (each write reloads the byte: bitfield accesses alias).
    U8      m_bit0 : 1;      // vf_668
    U8      m_bit1 : 1;      // vf_6c0
    U8      m_bit2 : 1;      // vf_6c8
    U8      m_bit3 : 1;      // field_578 bit 0
    U8      m_bit4 : 1;      // field_494 bit 1
    U8      m_bit5 : 1;      // IsRagdollPhysicalized
    U8      m_bits6 : 2;     // UNRESOLVED: not written here
    U8      pad_12a[2];
    I32     field_12c;       // +0x12c field_5b0
    Locator field_130;       // +0x130 vf_7f0
    float   field_150;       // +0x150 field_3e8->vf_108() or 1
    I32     field_154;       // +0x154 field_5b8
};

// Unk_CompositeBodyDesc (description passed to sub_091b1d0): unk/game-object.h.

extern Unk_StateRecord g_16455f0;    // Character "Active"
extern Unk_StateRecord g_1645610;    // Character "Dead"
extern U8 g_1520448[];

static inline bool Unk_IsA(const void* pRecord, const Unk_TypeRecord* pClass)
{
    // Same test as Unk_TypeRecordIsA, written with the byte offset the image computes
    // ((index >> 3) & ~7). [V]
    U64 index = *(const U32*)((const U8*)pClass + 0x14);
    U64 word = *(const U64*)((const U8*)pRecord + 0x20 + ((index >> 3) & 0x1ffffff8));
    return (word >> (index & 63)) & 1;
}

// Composite ragdoll of a game object (inlined everywhere): composite body +0x210, its
// ragdoll list +0x78 (non-empty when +0x2c != 0), first entry's slot +0x28. [I]
static inline void* Unk_GetRagdoll(Character* c)
{
    if (!sub_08e4250())
        return NULL;
    U8* body = (U8*)c->field_210;
    if (body == NULL)
        return NULL;
    void** list = UNK_AT(void**, body, 0x78);
    if (list == NULL || UNK_AT(U32, body, 0x2c) == 0)
        return NULL;
    void* r = list[0];
    if (r == NULL)
        return NULL;
    return UNK_VCALL(void*, r, 0x28)(r);
}

// The state classes (records g_16455f0 / g_1645610, vtables 0x14df508 / 0x14df550).
class Character::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};
class Character::Dead : public Unk_ProcessStateObj
{
public:
    virtual ~Dead();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

void sub_07bf110(Character* self);

// ===========================================================================

// @func 0x007be660 sym=_ZL21Character_TypeFactoryPvS_
// Name: DB 'Character::$TypeFactory' [string-evidence].  Abstract: returns NULL.
__attribute__((used)) static void* Character_TypeFactory(void* a, void* b)
{
    (void)a;
    (void)b;
    return NULL;
}

// @func 0x007be670
// INFERRED: checked cast to Character (type record g_1645530).
void* sub_07be670(Process* p)
{
    void* r = NULL;
    if (p && Unk_IsA(p->field_38, &g_1645530))
        r = p;
    return r;
}

// @func 0x007be6b0
// INFERRED: const twin of sub_07be670.
const Process* sub_07be6b0(const Process* p)
{
    const Process* r = NULL;
    if (p && Unk_IsA(p->field_38, &g_1645530))
        r = p;
    return r;
}

// @func 0x007be6f0
Character::Character()
{
    static const float kLimits[8] = { -15.0f, 45.0f, 45.0f, -15.0f, -45.0f, 20.0f, 85.0f, 45.0f };
    memcpy(field_3bc, kLimits, sizeof(kLimits));   // +0x3bc..+0x3db (one 32-byte copy)
    field_3dc = -15.0f;
    field_3e0 = -1;
    field_400[0].m_pRec = NULL;
    field_3e8 = NULL;
    field_3f0.m_pRec = NULL;
    field_3f0.m_id = 0;
    field_400[0].m_id = 0;
    for (int i = 1; i < 6; i++) {
        field_400[i].m_pRec = NULL;
        field_400[i].m_id = 0;
    }
    field_460 = 0;
    field_464 = 0;
    field_470 = NULL;
    field_488 = NULL;
    field_490 = 0;
    field_494 = (field_494 & 0xc0) | 0x20;
    field_498 = NULL;
    sub_0935bc0(field_4a0);
    field_574 = -1;
    field_5a0 = 7;
    field_5a4 = (I32)0xc0000000;
    field_5a8 = 0;
    field_5ac = 0;
    field_5b0 = 0;
    field_5b4 = 0;
    field_5b8 = 0;
    field_5e0 = (I32)0xc0000000;
    field_480 = 0;
    // NdGameObject members set by this constructor (one qword store of 0xc00000020). [V]
    field_13c = 0x20;
    field_140 = 0xc;
}

// @func 0x007be880 sym=_ZN9CharacterD2Ev
Character::~Character()
{
    for (int i = 0; i < 6; i++) {
        Unk_ProcessHandleRec* rec = field_400[i].m_pRec;
        U32 id = field_400[i].m_id;
        if (rec && id && rec->m_pProcess && rec->m_pProcess->field_8c == id)
            sub_0a7f5c0(rec, id);
    }
    if (field_574 != -1) {
        sub_0a360b0(g_172e520, field_574);
        field_574 = -1;
    }
    sub_0927c10(field_4a0);
}
// @func 0x007be9e0 sym=_ZN9CharacterD0Ev
// (deleting destructor: operator delete)

// @func 0x007bea00
// Init: defaults, NdGameObject::vf_60, then the controller / helper objects.  Returns 0
// or an error code (0xcf10004: no controller).
I32 Character::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    static const I32 kStamps[4] = { 0, (I32)0xc0000000, (I32)0xc0000000, (I32)0xc0000000 };
    field_478 = 0.2f;
    field_47c = -1.0f;
    field_464 = 0;
    field_468 = 0;
    memcpy(&field_5ac, kStamps, sizeof(kStamps));
    field_3e8 = NULL;
    field_144b[0] |= 0x80;
    I32 rc = NdGameObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    if (void* p = sub_07e0050(this))
        sub_0ad0930(p, 0x8200);
    UNK_VCALL(void, this, 0x650, Unk_ProcessSpawnInfo*)(this, pInfo);
    field_578 &= 0xfe;
    field_57c = 0.0f;
    field_580 = 0.0f;
    field_590 = Unk_Vec4(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    field_2f1 &= 0xfe;
    field_460 = (I32)0xc0000000;
    if (field_5a0 != 7) {
        field_5a0 = 7;
        field_5a4 = UNK_AT(I32, field_b0, 0x10);
    }
    field_3e8 = (void*)sub_07b21b0();
    if (field_3e8 == NULL)
        return 0xcf10004;
    void* helper = operator new(0x290);
    sub_095e9a0(helper);
    field_470 = helper;
    if (U8* anim = (U8*)sub_07dea90(this)) {
        I16 a = sub_09c78a0(anim, 0xa7479ec2);
        I16 b = sub_09c78a0(anim, 0x05fc3888);
        UNK_AT(I16, anim, 0x140) = a;
        UNK_AT(I16, anim, 0x142) = b;
    }
    if (UNK_VCALL(bool, this, 0x918)(this)) {
        UNK_VCALL(void, this, 0x288)(this);
        sub_07de110(this, pInfo);
    }
    field_488 = NULL;
    U32 n = field_490;
    if (n) {
        Unk_HandleList* list = (Unk_HandleList*)operator new(sizeof(Unk_HandleList));
        field_488 = list;
        Unk_ProcessHandle* data = (Unk_ProcessHandle*)operator new[]((U64)n * sizeof(Unk_ProcessHandle));
        for (U32 i = 0; i < n; i++) {
            data[i].m_pRec = NULL;
            data[i].m_id = 0;
        }
        list->m_data = data;
        UNK_AT(U64, list, 8) = 0;
    }
    return rc;
}

// @func 0x007bec40
// INFERRED: set the mode (+0x5a0) and stamp the frame; entering mode 2 or 0xc from
// another mode also stamps +0x5a8.
void sub_07bec40(Character* self, I32 mode)
{
    I32 cur = self->field_5a0;
    if ((mode == 2 && cur != 2) || (mode == 0xc && cur != 0xc))
        self->field_5a8 = UNK_AT(I32, self->field_b0, 0x10);
    if (cur != mode) {
        self->field_5a0 = mode;
        self->field_5a4 = UNK_AT(I32, self->field_b0, 0x10);
    }
}

// @func 0x007bec90
void Character::RefreshSnapshot(ProcessSnapshot* pSnapshot)
{
    NdGameObject::RefreshSnapshot(pSnapshot);
    if (pSnapshot == NULL || !Unk_IsA(pSnapshot->m_pTypeRecord, &g_1645630))
        return;
    Unk_CharacterSnapshot* s = (Unk_CharacterSnapshot*)pSnapshot;
    s->m_bit0 = UNK_VCALL(bool, this, 0x668)(this);
    s->m_bit1 = UNK_VCALL(bool, this, 0x6c0)(this);
    s->m_bit2 = UNK_VCALL(bool, this, 0x6c8)(this);
    s->m_bit3 = field_578;
    s->m_bit4 = field_494 >> 1;
    bool phys;
    if (g_1525c90[1]) {
        phys = field_498 && UNK_AT(I32, field_498, 0x50) == 3;
    } else if (sub_08e4250()) {
        phys = field_210 && UNK_AT(I32, field_210, 0x50) == 3;
    } else {
        phys = false;
    }
    s->m_bit5 = phys;
    s->field_12c = field_5b0;
    s->field_130 = UNK_VCALL(Locator, this, 0x7f0)(this);
    s->field_154 = field_5b8;
    if (field_3e8)
        s->field_150 = UNK_VCALL(float, field_3e8, 0x108)(field_3e8);
    else
        s->field_150 = 1.0f;
}

// @func 0x007bee30
// INFERRED: checked cast of a snapshot to CharacterSnapshot (type record +0x08).
ProcessSnapshot* sub_07bee30(ProcessSnapshot* p)
{
    ProcessSnapshot* r = NULL;
    if (p && Unk_IsA(p->m_pTypeRecord, &g_1645630))
        r = p;
    return r;
}

// @func 0x007bee70
// Name: 'IsRagdollPhysicalized' [string-evidence: assert expression in FadeOutRagdollPower,
// whose inlined test is exactly this body].  Composite body state 3 = physicalised [I].
bool IsRagdollPhysicalized(Character* self)
{
    void* body;
    if (g_1525c90[1]) {
        body = self->field_498;
        if (body == NULL)
            return false;
    } else {
        if (!sub_08e4250())
            return false;
        body = self->field_210;
        if (body == NULL)
            return false;
    }
    return UNK_AT(I32, body, 0x50) == 3;
}

// @func 0x007beed0
// vf_300: the process behind the handle returned by vf_830, with the access hooks.
U64 Character::vf_300()
{
    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, this, 0x830)(this);
    return (U64)Unk_ProcessFromHandle(h);
}

// @func 0x007bef60
// INFERRED: spawn up to six attached processes from an array of spawn records (stride
// 0x190; record +0x08 non-zero = used, +0x68 joint id), each placed at the joint (or at
// the object), parented under g_1769bb0.field_f8; handles stored at +0x400.
void sub_07bef60(Character* self, U8* pRecords, U32 count)
{
    sub_07bf110(self);
    U32 n = count > 6 ? 6 : count;
    for (U64 i = 0; i < n; i++, pRecords += 0x190) {
        if (UNK_AT(U32, pRecords, 8) == 0)
            continue;
        Locator loc = self->m_boundFrame.GetLocatorWs();
        U8* anim = (U8*)sub_07dcc00(self);
        U8* skel = UNK_AT(U8*, anim, 0x18);
        U16 numJoints = UNK_AT(U16, UNK_AT(U8*, skel, 0x28), 0xc);
        I16 j = sub_09c78a0(skel, UNK_AT(StringId32, pRecords, 0x68));
        if (j >= 0 && j < (I32)numJoints)
            loc = *sub_09f6a80(skel + 0x28, j);
        Unk_SpawnInfo_14ed1f0 info(UNK_AT(StringId32, g_1524a70.field_00, 0x2fa0));
        info.field_20 = &loc;
        info.field_28 = pRecords;
        info.field_10 = UNK_AT(Process*, &g_1769bb0, 0xf8);
        Process* p = sub_0a80bb0(&info, NULL);
        self->field_400[i].m_pRec = p ? p->m_pHandle : NULL;
        self->field_400[i].m_id = p ? p->field_8c : 0;
    }
}

// @func 0x007bf110
// INFERRED: kill the attached processes of +0x400.
void sub_07bf110(Character* self)
{
    for (int i = 0; i < 6; i++) {
        Unk_ProcessHandleRec* rec = self->field_400[i].m_pRec;
        U32 id = self->field_400[i].m_id;
        if (rec && id && rec->m_pProcess && rec->m_pProcess->field_8c == id)
            sub_0a7f5c0(rec, id);
    }
}

// @func 0x007bf230
// Second init step: NdGameObject::vf_68, register with the character manager, vf_8c0.
I32 Character::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = NdGameObject::vf_68(pInfo);
    ((Unk_CharacterManager*)g_1645d10)->Register(this);
    UNK_VCALL(void, this, 0x8c0)(this);
    return rc;
}

// @func 0x007bf270
void Character::vf_128()
{
}

// @func 0x007bf280
// vf_3a8: NdGameObject's value, or the default for id 0x0278ef99.  The header declares
// the slot void(); the original returns a pointer (proposal), so this is a free function.
void* sub_07bf280(Character* self)
{
    if (void* p = UNK_VCALL(void*, self, 0x3a8)(self))   // INFERRED: NdGameObject::vf_3a8 (0x7e51c0), non-virtual call
        return p;
    sub_0933eb0(0x0278ef99);
    return NULL;   // UNRESOLVED: the original tail-calls sub_0933eb0 and returns its rax
}

// @func 0x007bf2a0
void Character::vf_198(float f1)
{
    UNK_AT(float, sub_07dea90(this), 0x60) = f1;
}

// @func 0x007bf2d0
float Character::vf_1a0()
{
    return UNK_AT(float, sub_07dcab0(this), 0x60);
}

// @func 0x007bf2e0
void Character::vf_650()
{
}

// @func 0x007bf2f0
void sub_07bf2f0(Character* self, bool b)
{
    self->field_494 = ((U8)b << 2) | (self->field_494 & 0xfb);
}

// @func 0x007bf310
void sub_07bf310(Character* self, bool b)
{
    self->field_494 = ((U8)b << 3) | (self->field_494 & 0xf7);
}

// @func 0x007bf330
void sub_07bf330(Character* self, bool b)
{
    self->field_494 = ((U8)b << 4) | (self->field_494 & 0xef);
}

// @func 0x007bf350
// vf_340: NdGameObject's, then frame stamps when vf_800's handle resolves / vf_838 is
// true, then an entry {handle} in the pool g_172ad80 (spin lock +0x2a30, count +0x2a10,
// 0x50-byte entries from +0x2028) when the composite body is active.
void Character::vf_340()
{
    NdGameObject::vf_340();
    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, this, 0x800)(this);
    if (h.m_pRec != NULL && h.m_id != 0) {
        Process* p = h.m_pRec->m_pProcess;
        if (p != NULL && p->field_8c == h.m_id)
            field_5b4 = UNK_AT(I32, field_b0, 0x10);
    }
    if (0)
        field_5b4 = UNK_AT(I32, field_b0, 0x10);
    if (UNK_VCALL(bool, this, 0x838)(this))
        field_5b8 = UNK_AT(I32, field_b0, 0x10);
    if (field_210 && sub_0920e40(field_210)) {
        volatile U64* lock = (volatile U64*)(g_172ad80 + 0x2a30);
        for (U64 spins = 1;; spins++) {
            if (*lock == 0 && __sync_bool_compare_and_swap(lock, 0, (U64)-1))
                break;
            if (spins >= 0x2711) {
                extern void sub_0c823f0(U32 ms);   // Thread::SleepMs 0xc823f0
                sub_0c823f0(1);
            }
            __builtin_ia32_pause();
        }
        __builtin_ia32_lfence();
        U32 idx = UNK_AT(U32, g_172ad80, 0x2a10);
        UNK_AT(U32, g_172ad80, 0x2a10) = idx + 1;
        U8* e = g_172ad80 + 0x2028 + (U64)idx * 0x50;
        UNK_AT(Unk_ProcessHandleRec*, e, 0) = m_pHandle;
        UNK_AT(U32, e, 8) = field_8c;
        __builtin_ia32_sfence();
        __sync_lock_test_and_set(lock, 0);
    }
    return;   // UNRESOLVED: the original leaves rax unset (slot probably void)
}

// @func 0x007bf480
void Character::vf_348()
{
    NdGameObject::vf_348();
    if (field_498)
        sub_091e840(field_498);
}

// @func 0x007bf4b0
// vf_a8 (Process declares it void()): the original reads two arguments (bucket, kind);
// in the given bucket with kind 2, the composite body's late update runs.  Free function
// because the Process signature is frozen (proposal).
void sub_07bf4b0(Character* self, U32 bucket, U32 kind)
{
    if (kind != 2)
        return;
    if (sub_0a7a0e0(&g_1769bb0, self) != bucket)
        return;
    void* body = self->field_210;
    if (body && sub_0920e40(body))
        sub_0920fd0(body);
}

// @func 0x007bf500
void Character::vf_350()
{
    NdGameObject::vf_350();
    if (field_498)
        sub_0920a90(field_498);
    sub_095eaf0(field_470, this);   // tail call in the original
}

// @func 0x007bf540
// Event handler: 0xc6144e96 stamps +0x5e0; 0x689fa3a5 answers vf_6c0 as a bool;
// 0xb3c29ce1 (arg 0 or 2) sets field_2f1 bit 0 unless vf_3d0; then NdGameObject's.
void Character::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xc6144e96:
        field_5e0 = UNK_AT(I32, g_1524a70.field_18, 0x58);
        break;
    case 0x689fa3a5: {
        Unk_BoxedValue r;
        *(bool*)&r.m_value = UNK_VCALL(bool, this, 0x6c0)(this);
        r.m_type = 1;
        pEvent->m_response = r;
        break;
    }
    case 0xb3c29ce1: {
        const Unk_BoxedValue* a = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        if (((U32)a->m_value | 2) == 2 && !UNK_VCALL(bool, this, 0x3d0)(this))
            field_2f1 |= 1;
        break;
    }
    }
    NdGameObject::vf_78(pEvent);
}

// @func 0x007bf600
void Character::vf_150()
{
    ((Unk_CharacterManager*)g_1645d10)->UnRegister(this);
    Process::vf_150();
}

// @func 0x007bf630
// OnKillProcess: unregister, destroy the alternative composite body, NdGameObject's.
void Character::vf_158()
{
    ((Unk_CharacterManager*)g_1645d10)->UnRegister(this);
    if (field_498)
        DestroyCompositeBody(field_498);
    NdGameObject::vf_158();
}

// @func 0x007bf670
// vf_408: NdGameObject's, then move every rigid body of the composite body (0x120-byte
// entries at +0x48, count +0x10) by the locator *a1 (position + rotation).
void Character::vf_408(U64 a1)
{
    const Locator* pDelta = (const Locator*)a1;
    NdGameObject::vf_408(a1);
    U8* body = (U8*)field_210;
    if (body == NULL)
        return;
    U32 n = UNK_AT(U32, body, 0x10);
    for (U64 off = 0; n; n--, off += 0x120) {
        U8* rb = UNK_AT(U8*, field_210, 0x48) + off;
        Locator cur;
        sub_090b000(&cur, rb);
        Locator out;
        out.m_pos = Unk_Vec4(_mm_add_ps(UnkQ_Rotate(pDelta->m_rot.m, cur.m_pos.m), pDelta->m_pos.m));
        out.m_rot = Unk_Vec4(UnkQ_Mul(pDelta->m_rot.m, cur.m_rot.m));
        sub_090b570(rb, &out);
    }
}

struct Unk_CharTuning
{
    float f[6];
    Unk_CharTuning() {}
    Unk_CharTuning(float a, float b, float c, float d, float e, float g)
    {
        f[0] = a; f[1] = b; f[2] = c; f[3] = d; f[4] = e; f[5] = g;
    }
};

// @func 0x007bf7d0
// vf_690: tuning record (24 bytes): the override at g_15206d4 when g_1647380 is set,
// else a function-static default {0.3, 0.05, 0.3, 0.05, 0.3, 1.0}.
Unk_CharTuning* sub_07bf7d0(Unk_CharTuning* pOut)
{
    static Unk_CharTuning s_default(0.3f, 0.05f, 0.3f, 0.05f, 0.3f, 1.0f);   // guarded run-time init [V 0x7bf7ea]
    if (g_1647380)
        *pOut = *(const Unk_CharTuning*)g_15206d4;
    else
        *pOut = s_default;
    return pOut;
}

// @func 0x007bf870
U32 Character::vf_6a0()
{
    return 0;
}

// @func 0x007bf880
void Character::vf_6b8()
{
    if (field_3e8)
        UNK_VCALL(void, field_3e8, 0x50, U32)(field_3e8, 0);
}

// @func 0x007bf8a0
U64 Character::vf_470(U64 a1)
{
    void* p = (void*)field_2d8;
    return UNK_VCALL(U64, p, 0x30, Character*, U64)(p, this, a1);
}

// @func 0x007bf8c0
void Character::vf_710(U64 a1)
{
    Process* p = (Process*)a1;
    // Q14: handle fields chosen into locals and stored once, as the original does.
    Unk_ProcessHandleRec* rec = NULL;
    U32 id = 0;
    if (p) {
        rec = p->m_pHandle;
        id = p->field_8c;
    }
    field_3f0.m_pRec = rec;
    field_3f0.m_id = id;
}

// @func 0x007bf8f0
// INFERRED: process of the handle at +0x3f0.
Process* sub_07bf8f0(Character* self)
{
    return Unk_ProcessFromHandle(self->field_3f0);
}

// @func 0x007bf980
// INFERRED: walk up the bound-body owners (sub_07cdfc0) to the first one whose type
// SID (+0x30) is 0xdc984a89.
Process* sub_07bf980(NdLocatableObject* self)
{
    Process* p = self->sub_07cdfc0();
    while (p) {
        if (p->field_30 == 0xdc984a89)
            return p;
        p = ((NdLocatableObject*)p)->sub_07cdfc0();
    }
    return NULL;
}

// @func 0x007bf9d0
// INFERRED: create the alternative composite body (+0x498) from an optional description;
// returns 0 or an error code (0xcf60005 when ragdolls are disabled).
I32 sub_07bf9d0(Character* self, const Unk_CompositeBodyDesc* pDesc)
{
    if (!g_1525c90[1])
        return 0;
    if (!sub_08e4250())
        return 0xcf60005;
    if (self->field_498)
        return 0;
    void* body = operator new(0x138);
    sub_091a260(body);
    self->field_498 = body;
    Unk_CompositeBodyDesc d;
    memset(&d, 0, 0x3c);
    memset(&d.m_pSrcA, 0, 0x10);
    d.field_50 = 1.0f;
    d.field_54 = -1.0f;
    d.field_58 = 0;
    d.field_59 = 1;
    d.field_5a = 0;
    d.field_5b = 1;
    d.field_5c = 0;
    memset(&d.field_60, 0, sizeof(d.field_60));
    d.field_70 = 1;
    d.field_74 = 0;
    d.field_78 = 0;
    if (pDesc) {
        d = *pDesc;
        d.field_10 = 0;
        d.field_58 = 1;
        d.field_5b = 1;
        d.m_count = 0;
        memset(&d.m_pSrcA, 0, 0x10);
        if (d.m_pOwner == NULL)
            d.m_pOwner = self;
    } else {
        d.field_10 = 0;
        d.field_58 = 1;
        d.field_5b = 1;
        d.m_count = 0;
        memset(&d.m_pSrcA, 0, 0x10);
        d.m_pOwner = self;
    }
    if (d.m_pPhysFxSet == NULL) {
        d.m_pPhysFxSet = UNK_VCALL(void*, self, 0x3a8)(self);
        body = self->field_498;
    }
    I32 rc = sub_091b1d0(body, &d);
    if (rc > 0) {
        DestroyAllRigidBodies(self->field_498);
        self->field_498 = NULL;
        return rc;
    }
    *(U8*)self->field_498 |= 2;
    SetAnimBlend(1.0f, self->field_498, -1);
    return 0;
}

// @func 0x007bfbd0
// INFERRED: empty member (no callers in the image; kept for its marker).
void sub_07bfbd0(Character* self)
{
    (void)self;
}

// @func 0x007bfbe0
// INFERRED: go ragdoll: blend time t (+0x478), b = keep animation driving, a2 passed on.
void sub_07bfbe0(float t, Character* self, bool b, U32 a2)
{
    if (!sub_08e4250() || g_16455c0)
        return;
    self->field_47c = -1.0f;
    self->field_478 = t;
    void* body;
    if (g_1525c90[1]) {
        if (self->field_498 == NULL)
            return;
        sub_07e0830(self, 3);
        sub_0922c20(t, self->field_498, -1);
        void* ctl = UNK_AT(void*, self->field_498, 0x108);
        sub_08fac40(t, ctl, a2);
        sub_08fd430(ctl, b);
        sub_091c500(self->field_498, 3);
        sub_0921890(b ? 1.0f : 0.0f, self->field_498);
        if (b) {
            U8* p = (U8*)self->field_498;
            p[2] |= 8;
            sub_091ce70(self->field_498, 1);
        }
        body = self->field_210;
        if (body == NULL || (U8)(UNK_VCALL(bool, self, 0x6c0)(self) | b) != 1 || g_16455c1)
            goto done;
        DestroyAllRigidBodies(body);
        goto done;
    }
    body = self->field_210;
    if (body == NULL)
        return;
    {
        void** list = UNK_AT(void**, body, 0x78);
        void* r0;
        if (list == NULL || UNK_AT(U32, body, 0x2c) == 0 || (r0 = list[0]) == NULL) {
            sub_0c84610(6);
            sub_0c84a70("Character '%s' (0x%X) tried to ragdoll but artgroup does not have a ragdoll!\n",
                        self->vf_30(), self->field_a8);
        } else {
            U8* r = (U8*)UNK_VCALL(void*, r0, 0x28)(r0);
            if (UNK_AT(I32, r0, 0x7c) != 3) {
                sub_0940f60(r, g_16455c3);
                sub_091c500(body, 3);
                sub_09218e0(body);
                sub_091dd60(body, 9);
                static const StringId32 kIds4[4] = { 0xf273a70c, 0xc00a46f7, 0x57f325c7, 0x658ac43c };
                StringId32 ids4[4];
                memcpy(ids4, kIds4, sizeof(ids4));
                sub_0940210(r, ids4, 4);
                static const StringId32 kIds6[6] = { 0x3f57f022, 0x3cbd26ae, 0x1190ddfa, 0x3ce8ca72,
                                                     0x27c0c70a, 0x6618e562 };
                StringId32 ids6[6];
                memcpy(ids6, kIds6, sizeof(ids6));
                sub_0940460(r, ids6, 6);
                if (sub_0921ae0(body)) {
                    void* ac = sub_07dcc00(self);
                    if (sub_09fa440(ac, 0xdd631c58) == NULL)
                        sub_09fa4a0(ac, 0xdd631c58, 1, 0x1f4, sub_0921b30(body));
                    r[0x26c] = 1;
                }
            }
            sub_09428c0(r, b);
            sub_09429d0(t, r, a2);
            r[0xb4] = b;
        }
    }
    if (UNK_VCALL(bool, self, 0x6c0)(self) && !g_16455c1)
        DestroyAllRigidBodies(body);
done:
    self->field_570 = 0;
}

// @func 0x007bff10
// INFERRED: leave ragdoll: back to keyframed / animated, fade the ragdoll layers out.
void sub_07bff10(Character* self)
{
    if (g_1525c90[1]) {
        void* body = self->field_498;
        if (body == NULL)
            return;
        sub_091c500(body, 0);
        SetAnimBlend(1.0f, self->field_498, -1);
        U8* p = (U8*)self->field_498;
        p[2] |= 8;
        sub_091ce70(self->field_498, 1);
        return;
    }
    if (sub_08e4250()) {
        void* body = self->field_210;
        sub_091dd60(body, UNK_VCALL(U32, self, 0x790)(self));
        sub_091c500(body, 2);
    }
    void* ac = sub_07dcc00(self);
    if (ac == NULL)
        return;
    if (void* l = sub_09fa9e0(ac, 0x4f0cff90))
        sub_09c6e90((AnimLayer*)l, 1, 0.0f);
    if (void* l = sub_09fa440(ac, 0xdd631c58))
        sub_09c6e90((AnimLayer*)l, 1, 0.0f);
}

// @func 0x007c0020
// INFERRED: fade the ragdoll power over t (stored at +0x47c).
void sub_07c0020(float t, Character* self)
{
    if (g_1525c90[1]) {
        if (self->field_498)
            sub_0922a80(t, self->field_498, -1);
        self->field_47c = t;
        return;
    }
    void* ac = sub_07dcc00(self);
    if (ac == NULL)
        return;
    void* l = sub_09fa9e0(ac, 0x4f0cff90);
    if (l == NULL)
        return;
    self->field_47c = t;
    sub_09f5120((AnimLayer*)l, 0.0f, t, 1);
}

// @func 0x007c00b0
// Name: DB 'FadeOutRagdollPower' [string-evidence: __FUNCTION__ string].
void FadeOutRagdollPower(float t, Character* self)
{
    if (g_1525c90[1]) {
        void* body = self->field_498;
        if (body && UNK_AT(I32, body, 0x50) == 3) {
            sub_08fce70(t, UNK_AT(void*, body, 0x108));
            self->field_47c = -1.0f;
        }
        return;
    }
    U8* r = (U8*)Unk_GetRagdoll(self);
    if (r == NULL)
        return;
    RECON_ASSERT(IsRagdollPhysicalized(self), "IsRagdollPhysicalized()", CHARACTER_FILE,
                 "FadeOutRagdollPower", 0x36a);
    self->field_47c = -1.0f;
    if (r[0x268])
        sub_0940f60(r, 0);
    sub_0943db0(r, 0);
    sub_0942a60(t, r);
}

// @func 0x007c01e0
// INFERRED: the composite ragdoll (NULL on the alternative path).
void* sub_07c01e0(Character* self)
{
    if (g_1525c90[1])
        return NULL;
    return Unk_GetRagdoll(self);
}

// @func 0x007c0240
// INFERRED: ragdoll is still powered.
bool sub_07c0240(Character* self)
{
    if (g_1525c90[1]) {
        U8* body = (U8*)self->field_498;
        if (body == NULL || UNK_AT(I32, body, 0x50) != 3)
            return false;
        U8* ctl = UNK_AT(U8*, body, 0x108);
        if (ctl[0x59] == 0)
            return true;
        return UNK_AT(float, ctl, 0x5c) > 0.0f;
    }
    if (!sub_08e4250())
        return false;
    U8* body = (U8*)self->field_210;
    if (body == NULL)
        return false;
    void** list = UNK_AT(void**, body, 0x78);
    if (list == NULL || UNK_AT(U32, body, 0x2c) == 0 || list[0] == NULL)
        return false;
    U8* r = (U8*)UNK_VCALL(void*, list[0], 0x30)(list[0]);
    if (r == NULL || UNK_AT(I32, body, 0x50) != 3)
        return false;
    U64 w = UNK_AT(U64, r, 0x268);
    if ((U8)w)
        return false;
    if (r[0x274])
        return false;
    if ((w >> 56) == 0)
        return true;
    return sub_0942b00(r);
}

// @func 0x007c0330
// INFERRED: ragdoll is unpowered (limp).
bool sub_07c0330(Character* self)
{
    if (g_1525c90[1]) {
        U8* body = (U8*)self->field_498;
        if (body == NULL || UNK_AT(I32, body, 0x50) != 3)
            return false;
        return UNK_AT(U8*, body, 0x108)[0x59] == 0;
    }
    if (!sub_08e4250())
        return false;
    U8* body = (U8*)self->field_210;
    if (body == NULL)
        return false;
    void** list = UNK_AT(void**, body, 0x78);
    if (list == NULL || UNK_AT(U32, body, 0x2c) == 0 || list[0] == NULL)
        return false;
    U8* r = (U8*)UNK_VCALL(void*, list[0], 0x30)(list[0]);
    if (r == NULL || UNK_AT(I32, body, 0x50) != 3)
        return false;
    U64 w = UNK_AT(U64, r, 0x268);
    if ((U8)w)
        return false;
    return (w >> 56) == 0;
}

// @func 0x007c03f0
// vf_7a0: per-frame ragdoll maintenance: end the power fade, fade the ragdoll layers,
// and re-key the ragdoll from the base layer when the base animation is far enough.
void Character::vf_7a0()
{
    if (g_1525c90[1]) {
        U8* body = (U8*)field_498;
        if (body == NULL || UNK_AT(I32, body, 0x50) != 3)
            return;
        if (field_47c >= 0.0f) {
            if (UNK_AT(U16, body, 0) & 0x1000)
                sub_07bff10(this);
            return;
        }
        void* ac = sub_07dcc00(this);
        U8* ctl = UNK_AT(U8*, field_498, 0x108);
        if (!UNK_VCALL(bool, this, 0x6c0)(this) || ctl[0x59] == 0)
            return;
        void* base = sub_09fa100(ac, 0x7339d08c);
        if (base == NULL || sub_09fbc70(base) != 1)
            return;
        void* inst = sub_09fbd30(base);
        if (inst == NULL || sub_09e2e50(inst) < 1.0f)
            return;
        sub_08fce70(0.0f, ctl);
        return;
    }
    void* ac = sub_07dcc00(this);
    U8* body = (U8*)field_210;
    if (body && sub_0920e40(body)) {
        float t = field_47c;
        void* l = sub_09fa230(ac, 0x4f0cff90);
        if (t >= 0.0f) {
            if (l == NULL || UNK_VCALL(float, l, 0x08)(l) < 0.001f)
                sub_07bff10(this);
            field_47c = -1.0f;
        } else if (l == NULL) {
            void* nl = sub_09fa290(ac, 0x4f0cff90, 1, 0x1f6, body + 0x98);
            sub_09f5120((AnimLayer*)nl, 1.0f, field_478, 1);
        }
    } else if (void* l = sub_09fa230(ac, 0x4f0cff90)) {
        sub_09c6e90((AnimLayer*)l, 1, 0.0f);
    }
    if (!UNK_VCALL(bool, this, 0x6c0)(this) || g_1525c90[1] || !sub_08e4250())
        return;
    body = (U8*)field_210;
    if (body == NULL)
        return;
    void** list = UNK_AT(void**, body, 0x78);
    if (list == NULL || UNK_AT(U32, body, 0x2c) == 0 || list[0] == NULL)
        return;
    U8* r = (U8*)UNK_VCALL(void*, list[0], 0x28)(list[0]);
    if (r == NULL || UNK_AT(I32, r, 0x7c) != 3 || r[0x26f] == 0)
        return;
    void* base = sub_09fa100(ac, 0x7339d08c);
    if (base == NULL || sub_09fbc70(base) != 1)
        return;
    void* inst = sub_09fbd30(base);
    if (inst == NULL || sub_09e2e50(inst) < 1.0f)
        return;
    if (r[0x268]) {
        if (g_16bc968)
            sub_09f6a80((U8*)sub_07dea90(this) + 0x28, 0);
        sub_0940f60(r, 0);
    }
    sub_0945580(r);
    sub_0943db0(r, 0);
}

// @func 0x007c0720
// vf_798: has a ragdoll.
bool Character::vf_798()
{
    if (g_1525c90[1])
        return field_498 != NULL;
    return Unk_GetRagdoll(this) != NULL;
}

// @func 0x007c07a0
// INFERRED: ragdoll query sub_0945860 (false on the alternative path).
bool sub_07c07a0(Character* self)
{
    if (g_1525c90[1])
        return false;
    void* r = Unk_GetRagdoll(self);
    return r ? sub_0945860(r) : false;
}

// @func 0x007c0820
// INFERRED: ragdoll query (alternative path: body byte +2 bit 0; true without a body).
bool sub_07c0820(Character* self)
{
    if (g_1525c90[1]) {
        U8* body = (U8*)self->field_498;
        return body ? (body[2] & 1) : true;
    }
    void* r = Unk_GetRagdoll(self);
    return r ? sub_08d5aa0(r) : false;
}

// @func 0x007c08b0
// INFERRED: reset every part of the ragdoll.
void sub_07c08b0(Character* self)
{
    if (g_1525c90[1]) {
        if (self->field_498)
            sub_08fab90(UNK_AT(void*, self->field_498, 0x108));
        return;
    }
    void* r = Unk_GetRagdoll(self);
    if (r == NULL)
        return;
    for (U32 i = 0; i < sub_08d2850(r); i++) {
        if (void* p = sub_08d4bb0(r, i))
            sub_0f692f0(p);
    }
}

#include "unk/character-ground-probes.h"

// @func 0x007c0960
void sub_07c0960(Character* self, Unk_Vec4* pos, Unk_Vec4* normal, U64* surface, float* speed)
{
    auto* job = reinterpret_cast<Unk_CastJob*>(self->field_4a0);
    *surface = 0;
    if (sub_0935fa0(job)) {
        sub_0927f80(job);
        Unk_Vec4 lowest = _mm_setr_ps(0.f, 3.4028235e38f, 0.f, 3.4028235e38f);
        Unk_Vec4 axis = _mm_setzero_ps();
        bool missed = false;
        for (U32 i = 0; i < job->m_numProbes; ++i) {
            if (!sub_0936800(job, i, 0)) {
                missed = true;
                continue;
            }
            auto point = sub_0936a50(job, i, 0);
            if (point.m[1] < lowest.m[1]) {
                lowest = point;
                axis = sub_0936ab0(job, i, 0);
                *surface = sub_0936970(job, i, 0);
            }
        }
        if (g_16455c2) {
            Unk_Vec4 red = _mm_setr_ps(1, 0, 0, 0.33f);
            Unk_Vec4 gray = _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.33f);
            sub_0936ed0(job, 1, -1, 0x7fffffff, &red, &gray);
        }
        auto parent = *self->m_boundFrame.GetParentSpace();
        if (!missed) {
            if (!*surface)
                *surface = 0x100;
            self->field_570 = 0;
            pos->m = UnkQ_InvRotate(parent.m_rot.m, lowest.m - parent.m_pos.m);
            normal->m = UnkQ_InvRotate(parent.m_rot.m, axis.m);
        } else {
            if (++self->field_570 && !sub_07c0240(self) && !sub_07c0330(self))
                FadeOutRagdollPower(0.f, self);
            auto end = sub_09366d0(job, 0);
            pos->m = UnkQ_InvRotate(parent.m_rot.m, end.m - parent.m_pos.m);
            normal->m = _mm_setr_ps(0, 1, 0, 0);
        }
        sub_0935fc0(job);
    }

    // Sample the same six joints on either physics representation while the world is locked.
    auto origin = self->m_boundFrame.GetLocatorWs().m_pos;
    const StringId32 joints[] = {0x5c11c590, 0xf273a70c, 0xc00a46f7, 0xb5afab6e, 0x57f325c7, 0x658ac43c};
    I32 index[6] = {-1, -1, -1, -1, -1, -1};
    Unk_Vec4 point[6];
    bool alternate = g_1525c90[1];
    void* rag = alternate ? nullptr : Unk_GetRagdoll(self);
    sub_08e4320();
    auto* body = static_cast<Unk_CompositeBodyData*>(self->field_498);
    auto part = [&](U32 i) -> void* {
        return alternate ? (void*)body->m_pBodies[i].m_pHkBody : sub_08d4bb0(rag, i);
    };
    for (U32 i = 0; i < (alternate ? body->m_numBodies : sub_08d2850(rag)); ++i) {
        auto joint = alternate ? sub_0907c70(reinterpret_cast<RigidBody*>(&body->m_pBodies[i]))
                               : sub_08d5b20(rag, i);
        for (U32 j = 0; j < 6; ++j) {
            if (joint == joints[j]) {
                index[j] = i;
                point[j].m = _mm_loadu_ps((const float*)((U8*)part(i) + 0x1a0));
                break;
            }
        }
    }
    float down = -UNK_AT(float, part(0), 0x234);
    *speed = down > 0.f ? down : 0.f;
    *speed += GetProcessDeltaTime() * 10.f;
    sub_08e43c0();

    void* control = alternate ? UNK_AT(void*, self->field_498, 0x108) : rag;
    float length = self->vf_920() + 0.5f;
    sub_0935c70(job, 5, 1, 0, 0, nullptr, 0);
    int count = 0;
    auto cast = [&](Unk_Vec4 from, float distance) {
        Unk_Vec4 start = from.m + _mm_setr_ps(0, 0.5f, 0, 0.5f);
        Unk_Vec4 dir = _mm_setr_ps(0, -1, 0, -1);
        sub_0936090(job, count++, &start, &dir, distance);
    };
    cast(origin, length);
    auto probe = [&](int slot, float limit) {
        auto d = origin.m - point[slot].m;
        float distance = UnkV_SafeSqrt(UnkV_Dot3(d, d))[0];
        float rise = point[slot].m[1] - origin.m[1];
        if (distance > g_15206b4 && rise < limit) {
            cast(point[slot], length + rise);
            return true;
        }
        return false;
    };
    // Each group probes the central joint if possible, otherwise its two secondary joints.
    for (int group = 0; group < 6; group += 3) {
        if (index[group] < 0 || probe(group, g_15206ac))
            continue;
        for (int j = group + 1; j <= group + 2; ++j) {
            if (index[j] < 0)
                continue;
            bool skip = alternate ? sub_08fd800(control, index[j])
                                  : sub_09401e0(static_cast<Unk_14e87b8*>(control), index[j]);
            if (!skip)
                probe(j, g_15206b0);
        }
    }
    Unk_ProcessHandle ignore = {};
    sub_0936160(job, 0x10001a, 0, &ignore);
    sub_0935e50(job, "", 0, "", count);
}


// @func 0x007c1e30
void Character::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
#define RELOC(p)                                                          \
    do {                                                                  \
        uintptr_t v_ = (uintptr_t)(p);                                    \
        if (v_ < hi && v_ >= lo && v_)                                    \
            *(uintptr_t*)&(p) = v_ + delta;                               \
    } while (0)
    RELOC(field_3e8);
    RELOC(field_470);
    if (Unk_HandleList* l = field_488) {
        // Q14: stored through a pointer reference (not the uintptr_t RELOC), so the store may
        // alias field_488 and the original reloads it afterwards.
        Unk_ProcessHandle*& data = l->m_data;
        uintptr_t v = (uintptr_t)data;
        if (v < hi && v >= lo && v)
            data = (Unk_ProcessHandle*)(v + delta);
    }
    RELOC(field_488);
    if (field_498) {
        sub_0920aa0(field_498, delta, lo, hi);
        RELOC(field_498);
    }
#undef RELOC
    NdGameObject::vf_10(delta, lo, hi);
}

// @func 0x007c1f20
void sub_07c1f20(Character* self, I32 v)
{
    self->field_3e0 = v;
}

// @func 0x007c1f30
// INFERRED: the characters near this one, cached once per frame in the handle list
// (+0x488): copies at most `max` processes to pOut and returns the count.
U32 sub_07c1f30(Character* self, U32 max, Process** pOut)
{
    Unk_HandleList* list = self->field_488;
    if (list == NULL)
        return 0;
    U32 frame = UNK_AT(U32, g_1524a70.field_18, 0x38);
    if (frame == list->m_frame) {
        U32 n = list->m_count < max ? list->m_count : max;
        if (n == 0)
            return 0;
        for (U64 i = 0; i < n; i++)
            pOut[i] = Unk_ProcessFromHandle(self->field_488->m_data[i]);
        return n;
    }
    list->m_frame = frame;
    ScopedTempAllocator alloc("", 0, "");
    U32 cap = self->field_490;
    Process** tmp = (Process**)operator new[]((U64)cap * sizeof(Process*));
    I32 n = sub_07c9cb0(g_1645d10, self->field_178, tmp, cap);
    // Remove this character from the list (swap with the last entry).
    for (I32 i = n; i > 0;) {
        i--;
        if (tmp[i] == self) {
            n--;
            tmp[i] = tmp[n];
            i = n;
        }
    }
    U32 count = (U32)n;
    if (count) {
        Locator loc = self->m_boundFrame.GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        sub_07c9b70(g_1645d10, &pos, tmp, count);
        Unk_HandleList* l = self->field_488;
        l->m_count = count;
        for (U32 i = 0; i < count; i++) {
            Process* p = tmp[i];
            l->m_data[i].m_pRec = p ? p->m_pHandle : NULL;
            l->m_data[i].m_id = p ? p->field_8c : 0;
            l = self->field_488;
        }
        count = l->m_count;
    } else {
        self->field_488->m_count = 0;
        count = 0;
    }
    memcpy(pOut, tmp, (U64)(count > max ? max : count) * sizeof(Process*));
    return count > max ? max : count;
}

// @func 0x007c21e0
// Name: DB 'Character::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Character::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007c2210
void Character::vf_58()
{
    sub_0a802a0(this, &g_16455f0);
}

// @func 0x007c2220
// Name: DB 'Character::Dead::$StateFactory' [string-evidence].
Unk_ProcessStateObj* Character::Dead::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Dead* s = new Dead;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007c2250
// vf_648: go to the "Dead" state.
void Character::vf_648()
{
    sub_0a802a0(this, &g_1645610);
}

// @func 0x007c2260
void Character::vf_770(U64 a1)
{
    memcpy(field_3bc, (const void*)a1, 16);
}

// @func 0x007c2270
void Character::vf_778(U64 a1)
{
    const float* p = (const float*)a1;
    field_3dc = p[4];
    memcpy(field_3cc, p, 16);
}

// @func 0x007c2290
// vf_7d0: is the point *a1 inside the view cone (+0x57c horizontal / +0x580 vertical
// half angles, degrees) around the facing (+0x590, or the target's direction when
// vf_7b8 / the vf_2e0+vf_2f0 frame provides one).
U32 Character::vf_7d0(U64 a1)
{
    const Unk_Vec4* pPoint = (const Unk_Vec4*)a1;
    const float kDegToRad = 0.017453292f;
    float yawLimit = kDegToRad * field_57c;
    float pitchLimit = kDegToRad * field_580;
    Locator me = m_boundFrame.GetLocatorWs();
    __m128 origin = me.m_pos.m;
    __m128 dir = field_590.m;
    if (UNK_VCALL(bool, this, 0x7b8)(this)) {
        NdLocatableObject* t = UNK_VCALL(NdLocatableObject*, this, 0x7a8)(this);
        Locator tl = t->m_boundFrame.GetLocatorWs();
        origin = _mm_permute_ps(_mm_blend_ps(origin, tl.m_pos.m, 2), 0x64);
        Locator ml = m_boundFrame.GetLocatorWs();
        __m128 q = ml.m_rot.m;
        // forward (z axis) of the rotation: 2*(xz+wy, yz-wx, -(x^2+y^2)) + (0,0,1,0)
        __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
        __m128 sq = _mm_mul_ps(q, q);
        __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
        __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
        __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
        __m128 f = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
        dir = _mm_add_ps(_mm_add_ps(f, f), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    } else {
        BoundFrame bf;
        if (UNK_VCALL(bool, this, 0x2e0)(this) && UNK_VCALL(bool, this, 0x2f0, BoundFrame*)(this, &bf)) {
            Locator l = bf.GetLocatorWs();
            float k = (field_57c + -45.0f) / 45.0f;
            k = k > 0.0f ? k : 0.0f;
            k = k < 1.0f ? k : 1.0f;
            __m128 m = _mm_add_ps(origin, _mm_mul_ps(_mm_sub_ps(l.m_pos.m, origin), _mm_set1_ps(k)));
            origin = _mm_blend_ps(m, origin, 2);
        }
    }
    __m128 d = _mm_blend_ps(_mm_sub_ps(pPoint->m, origin), _mm_setzero_ps(), 0xa);
    __m128 n = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
    __m128 dot = _mm_mul_ps(dir, n);
    float cosA = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(dot), UnkV_Splat2(dot)));
    cosA = cosA > 1.0f ? 1.0f : (cosA < -1.0f ? -1.0f : cosA);
    if (acosf(cosA) > yawLimit)
        return 0;
    float s = _mm_cvtss_f32(UnkV_Splat1(n));
    s = s > 1.0f ? 1.0f : (s < -1.0f ? -1.0f : s);
    return asinf(s) <= pitchLimit;
}

// @func 0x007c2580
void sub_07c2580(float yaw, float pitch, Character* self)
{
    self->field_57c = yaw;
    self->field_580 = pitch;
}

// @func 0x007c25a0
// INFERRED: set the facing direction (+0x590) to the normalised XZ part of *pDir.
void sub_07c25a0(Character* self, const Unk_Vec4* pDir)
{
    __m128 v = _mm_blend_ps(_mm_setzero_ps(), pDir->m, 0xd);
    __m128 len2 = UnkV_Dot3P(v, v); // Q14: swapped-pair add order
    self->field_590 = Unk_Vec4(_mm_mul_ps(v, UnkV_RsqrtNR(len2)));
}

// @func 0x007c2600
// INFERRED: frames since the last mode change (sret U32).
U32* sub_07c2600(U32* pOut, const Character* self)
{
    *pOut = UNK_AT(I32, self->field_b0, 0x10) - self->field_5a4;
    return pOut;
}

// @func 0x007c2620
// INFERRED: frames since +0x5a8 (sret U32).
U32* sub_07c2620(U32* pOut, const Character* self)
{
    *pOut = UNK_AT(I32, self->field_b0, 0x10) - self->field_5a8;
    return pOut;
}

// @func 0x007c2640
U32 Character::vf_708()
{
    return 0x80e056d1;
}

// @func 0x007c2650
// INFERRED: GetProcessDeltaTime when g_15206a8 is set (otherwise xmm0 is passed through).
float sub_07c2650(float def)
{
    if (g_15206a8)
        return GetProcessDeltaTime();
    return def;
}

// @func 0x007c2670
U32 Character::vf_850()
{
    return 0;
}

// @func 0x007c2680
U32 Character::vf_860()
{
    return 0;
}

// @func 0x007c2690
U32 Character::vf_858(U64 a1)
{
    (void)a1;
    return 0;
}

// @func 0x007c26a0
U32 Character::vf_868()
{
    return 0;
}

// @func 0x007c26b0
// vf_7f0: the locator of joint 0x12249e7c, else the object's world locator.  Returned by
// value: GetLocatorWs writes straight into the sret slot [V 0x7c2709].
Locator sub_07c26b0(Character* self)
{
    U8* skel = (U8*)sub_07dcab0(self);
    I16 j = sub_09c78a0(skel, 0x12249e7c);
    if (j >= 0)
        return *sub_09f6a80(skel + 0x28, j);
    return self->m_boundFrame.GetLocatorWs();
}

// @func 0x007c2730
float Character::vf_6d8()
{
    return 1.0f;
}

// @func 0x007c2740
float Character::vf_6e0()
{
    return 1.0f;
}

// @func 0x007c2750
bool Character::vf_898(U64 a1)
{
    if (a1 == 0)
        return 0;
    return sub_0907650((void*)a1) == 0x9c4fb3b0;
}

// @func 0x007c2770
// INFERRED: vf_758(a) when vf_750 allows it.
U64 sub_07c2770(Character* self, U64 a)
{
    if (!UNK_VCALL(bool, self, 0x750)(self))
        return 0;
    return UNK_VCALL(U64, self, 0x758, U64)(self, a);
}

// @func 0x007c27b0
// INFERRED: type record of CharacterSnapshot.
Unk_TypeRecord* sub_07c27b0()
{
    return &g_1645630;
}

// @func 0x007c27c0
// INFERRED: checked cast to CharacterSnapshot (duplicate of sub_07bee30).
ProcessSnapshot* sub_07c27c0(ProcessSnapshot* p)
{
    ProcessSnapshot* r = NULL;
    if (p && Unk_IsA(p->m_pTypeRecord, &g_1645630))
        r = p;
    return r;
}

// @func 0x007c2800 sym=_ZN9Character6ActiveD2Ev
Character::Active::~Active()
{
}
// @func 0x007c2810 sym=_ZN9Character6ActiveD0Ev
// (deleting destructor: operator delete)

// @func 0x007c2830 sym=_ZN9Character4DeadD2Ev
Character::Dead::~Dead()
{
}
// @func 0x007c2840 sym=_ZN9Character4DeadD0Ev
// (deleting destructor: operator delete)

// @func 0x007c2860 sym=_GLOBAL__sub_I_character.cpp
// Static initialiser: type "Character" (parent "NdGameObject", 0x10000), the states
// "Active" / "Dead" (priority 6) and the type "CharacterSnapshot" (parent
// "NdGameObjectSnapshot", no factory, 0x160).
static void RegisterTypes()
{
    static const char kName[] = "Character";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645530, (void*)kName, id, Character_TypeFactory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645530, g_1520448);
    sub_001b9a0(&g_16455f0, kName, "Active", Character::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_1645610, kName, "Dead", Character::Dead::StateFactory,
                StringToStringId("Dead", true), 6);
    static const char kSnap[] = "CharacterSnapshot";
    id = StringToStringId(kSnap, true);
    sub_0beb8e0(&g_1645630, (void*)kSnap, id, NULL, 0x160, StringToStringId("NdGameObjectSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645630, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init801 { Unk_Init801() { RegisterTypes(); } } s_init801;
}  // namespace
