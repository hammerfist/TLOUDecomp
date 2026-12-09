// tu_0805.cpp
//
// TU 805, 13 functions, 0x007c4510 .. 0x007c4a5f.  No source path in the image.
//
// What it is: NdRigidBodyObject, an NdDrawableObject that owns one rigid body (+0x3e0)
// and optionally a floating controller (+0x500).  Also registered under the alias
// "ProcessRigidBody".
//
// Names with image evidence: NdRigidBodyObject, NdRigidBodyObject::Active, the alias
// "ProcessRigidBody" (static initialiser 0x7c4970).  Everything else is sub_/INFERRED.
// Class declarations: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"         // sub_0bc4d50
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED) ----
I32   sub_07e4760(NdGameObject* p, void* pBody);         // TU 818: set up the object's rigid body from spawn data
void  sub_0904440(void* pBody);                          // gamephys.cpp: release the body
void  sub_0907570(void* pBody, I64 delta, uintptr_t lo, uintptr_t hi);   // gamephys.cpp: relocate
void  sub_0909670(void* pBody, I32 motionType);          // gamephys.cpp: set motion type
void  sub_0908d70(void* pBody, I32 a2);                  // gamephys.cpp
// sub_08f3b40: Unk_FloatCtrl constructor (unk/game-object.h)
void  sub_08f3be0(void* pCtrl, void* pPhysBody, const void* pSettings, float a, float b);
void  sub_08f4010(void* pCtrl);                          // controller per-frame update
void  sub_0bebcd0(Unk_TypeAlias* a, uint32_t id, uint32_t field14, uint64_t field18);   // type-factory.cpp alias
void  sub_0bebdf0(Unk_TypeAlias* a);                     // type-factory.cpp alias destructor
extern float g_1520a00;                                  // 6.0 (data) [V]

// Typed calls of spawn-info getters +0x08 (bool) and +0x18 (float), declared without
// parameters in unk/process.h.
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline float Unk_InfoGetFloat(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}

Unk_TypeRecord  g_1645a38;
U8              g_1645ac8[0x20];
Unk_StateRecord g_1645ae8;

// @func 0x007c4510 sym=_ZL25NdRigidBodyObject_FactoryPvS_
// Name: DB 'NdRigidBodyObject::$TypeFactory' [string-evidence: type record].
static void* NdRigidBodyObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdRigidBodyObject));
    return new (b) NdRigidBodyObject();
}

// @func 0x007c4560
Unk_ProcessStateObj* NdRigidBodyObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007c4590
void NdRigidBodyObject::vf_58()
{
    sub_0a802a0(this, &g_1645ae8);
}

// @func 0x007c45a0
// Init: drawable init, rigid body setup, optional floating controller (spawn bool
// 0x5cedb47b; float 0x6fefb470 default 6.0; float 0x5fdb81e6 default -1, negative -> 0.9),
// motion type 11 or 4 (bool 0xc6cc3582), then flags from bools 0x18a23429 / 0x7af6cf05.
I32 NdRigidBodyObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = NdDrawableObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    rc = sub_07e4760(this, m_body);
    if (rc > 0)
        return rc;
    field_500 = NULL;
    field_508 = 0.0f;
    field_50c = 0;
    bool def = false;
    if (Unk_InfoGetBool(pInfo, 0x5cedb47b, &def)) {
        field_500 = new Unk_FloatCtrl;
        float defScale = 6.0f;
        field_508 = Unk_InfoGetFloat(pInfo, 0x6fefb470, &defScale);
        float defF = -1.0f;
        float f = Unk_InfoGetFloat(pInfo, 0x5fdb81e6, &defF);
        if (f < 0.0f)
            f = 0.9f;
        const void* settings = sub_0bc4d50(0xd72163bc, 0x713ad6ae, NULL);
        sub_08f3be0(field_500, *(void**)(m_body + 0x40), settings, 1.0f, field_508);
        *(float*)((U8*)field_500 + 0x178) = f;
        field_50c = 1;
    }
    bool def2 = false;
    sub_0909670(m_body, Unk_InfoGetBool(pInfo, 0xc6cc3582, &def2) ? 0xb : 4);
    bool def3 = false;
    if (Unk_InfoGetBool(pInfo, 0x18a23429, &def3)) {
        U8* pb = *(U8**)(m_body + 0x40);
        pb[0x15d] = 0xff;
        *(U16*)(pb + 0x15e) = 0;
        *(U16*)(pb + 0x160) = 0;
        pb[0x21c] = 1;
    } else {
        bool def4 = false;
        if (!Unk_InfoGetBool(pInfo, 0x7af6cf05, &def4) && field_500 == NULL)
            return rc;
    }
    m_body[0xad] |= 0x10;
    sub_0908d70(m_body, 3);
    return rc;
}

// @func 0x007c47b0
void NdRigidBodyObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_0907570(m_body, delta, lo, hi);
    if ((uintptr_t)field_500 < hi && (uintptr_t)field_500 >= lo && field_500)
        field_500 = (U8*)field_500 + delta;
    NdDrawableObject::vf_10(delta, lo, hi);
}

// @func 0x007c4810
void NdRigidBodyObject::Active::Update()
{
    NdDrawableObject::Active::Update();
    NdRigidBodyObject* o = (NdRigidBodyObject*)m_pOwner;
    if (o->field_500 && o->field_50c)
        sub_08f4010(o->field_500);
}

// @func 0x007c4850
// UNRESOLVED: declared U64; the original returns nothing meaningful (void).
void NdRigidBodyObject::vf_340()
{
    NdDrawableObject::vf_340();
    if (field_500)
        *(float*)((U8*)field_500 + 0x174) = g_1520a00 * field_508;
}

// @func 0x007c4890
// OnKillProcess: vf_390(0), release the body, then NdGameObject's.
void NdRigidBodyObject::vf_158()
{
    vf_390(0);
    sub_0904440(m_body);
    NdGameObject::vf_158();
}

// @func 0x007c48c0
// @func 0x007c4900 sym=_ZN17NdRigidBodyObjectD0Ev
NdRigidBodyObject::~NdRigidBodyObject()
{
    sub_0904430(m_body);
}

// @func 0x007c4940
// @func 0x007c4950 sym=_ZN17NdRigidBodyObject6ActiveD0Ev
NdRigidBodyObject::Active::~Active()
{
}

// @func 0x007c4970 sym=_GLOBAL__sub_I_tu_0805.cpp
// Static initialiser: type "NdRigidBodyObject" (parent NdDrawableObject, 0x10000), alias
// "ProcessRigidBody", state "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "NdRigidBodyObject";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645a38, (void*)kName, id, NdRigidBodyObject_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645a38, g_1520448);
    id = StringToStringId("ProcessRigidBody", true);
    sub_0bebcd0((Unk_TypeAlias*)g_1645ac8, id, StringToStringId(kName, true), 0);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, g_1645ac8, g_1520448);
    sub_001b9a0(&g_1645ae8, kName, "Active", NdRigidBodyObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init805 { Unk_Init805() { RegisterTypes(); } } s_init805;
