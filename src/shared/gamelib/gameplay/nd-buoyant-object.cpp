// nd-buoyant-object.cpp
//
// TU 822, 18 functions, 0x007eddd0 .. 0x007ee586.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-buoyant-object.cpp
//
// What it is: NdBuoyantObject, an NdSimpleObject whose composite body gets one floating
// controller (Unk_FloatCtrl) per rigid body.  Event "set-body-buoyancy" (message
// 0x7c8fdbfd, text from its own warning) changes the buoyancy of one or all bodies.
//
// Names with image evidence: NdBuoyantObject, NdBuoyantObject::Active (static
// initialiser 0x7ee4e0), Init (assert function name in 0x7edfe0).  Everything else is
// sub_/INFERRED.  Class declarations: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/physics-calls.h"
#include "unk/ndphys.h"         // Unk_CompositeBodyData
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"         // sub_0bc4d50
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED) ----
void  sub_0bedd70(const char* fmt, ...);                 // debug print
extern float g_1520a00;                                  // 6.0 (data) [V]

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-buoyant-object.cpp";

static inline float Unk_InfoGetFloat(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}
static inline StringId32 Unk_InfoGetId(Unk_ProcessSpawnInfo* p, StringId32 key, const StringId32* pDef)
{
    typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const StringId32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// Composite body (gamephys.cpp): +0x10 body count, +0x14 capacity, +0x48 bodies
// (0x120 bytes each; +0x40 physics body, +0xad flags) [V].
static inline U8* Unk_CompositeBody(void* pComposite, U32 i)
{
    return *(U8**)((U8*)pComposite + 0x48) + (U64)i * 0x120;
}

Unk_TypeRecord  g_1647238;
Unk_StateRecord g_16472c8;

// @func 0x007eddd0 sym=_ZL23NdBuoyantObject_FactoryPvS_
// Name: DB 'NdBuoyantObject::$TypeFactory' [string-evidence: type record].
static void* NdBuoyantObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdBuoyantObject));
    return new (b) NdBuoyantObject;   // default-initialised: the original does not clear the object
}

// @func 0x007ede40
// INFERRED: checked downcast to NdBuoyantObject.
NdBuoyantObject* sub_07ede40(Process* p)
{
    NdBuoyantObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1647238))
        r = (NdBuoyantObject*)p;
    return r;
}

// @func 0x007ede80
const NdBuoyantObject* sub_07ede80(const Process* p)
{
    const NdBuoyantObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1647238))
        r = (const NdBuoyantObject*)p;
    return r;
}

// @func 0x007edec0
// INFERRED: bodies [first, first + count - 1) were added: give them controllers set up
// like body `srcIndex`.
void Unk_BuoyancyListener::vf_38(NdBuoyantObject* o, U32 srcIndex, U32 first, U32 count)
{
    const U32 end = first + count - 1;
    if (end <= first)
        return;
    const Unk_FloatCtrl& src = o->field_418[srcIndex];
    const float buoyancy = *(const float*)&src.field_150;
    const float scale = src.field_174;
    for (U32 i = first; i != end; i++)
        sub_08f3be0(&o->field_418[i], *(Unk_HkRigidBody**)(Unk_CompositeBody(o->field_210, i) + 0x40),
                    (const Unk_BuoyancyDef*)o->field_428, buoyancy, scale);
}

// @func 0x007edfe0
// Init [N: assert function name].
I32 NdBuoyantObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_418 = NULL;
    field_428 = NULL;
    const I32 rc = NdSimpleObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    *(U8*)&field_400 = 0;
    void* comp = field_210;
    if (!comp)
        return rc;
    sub_091dc00((Unk_CompositeBodyData*)comp, &m_bodyListener);
    const U32 n = *(U32*)((U8*)comp + 0x14);
    if (!n)
        return rc;
    field_418 = new Unk_FloatCtrl[n];
    float defScale = 6.0f;
    field_420 = Unk_InfoGetFloat(pInfo, 0x6fefb470, &defScale);
    float defF = -1.0f;
    const float f = Unk_InfoGetFloat(pInfo, 0x5fdb81e6, &defF);
    StringId32 defId = 0xe0d040fe;
    field_428 = sub_0bc4d50(Unk_InfoGetId(pInfo, 0x79b8583c, &defId), 0x713ad6ae, NULL);
    if (!*(U32*)((U8*)comp + 0x10))
        return rc;
    const float f178 = f < 0.0f ? 0.9f : f;
    const float s4 = *(const float*)((const U8*)field_428 + 4);
    for (U32 i = 0; i < *(U32*)((U8*)comp + 0x10); i++) {
        U8* body = Unk_CompositeBody(comp, i);
        void* pHavokBody = *(void**)(body + 0x40);
        if (!pHavokBody)
            RECON_ASSERT_FAIL("pHavokBody", kFile, "Init", "", 0x4f);
        sub_08f3be0(&field_418[i], (Unk_HkRigidBody*)pHavokBody, (const Unk_BuoyancyDef*)field_428, s4, field_420);
        field_418[i].field_178 = f178;
        body[0xad] |= 0x10;
        sub_0908d70((RigidBody*)body, 3);
    }
    return rc;
}

// @func 0x007ee250
void NdBuoyantObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_418;   // pointer compares keep the null test last [V]
    if (q < (char*)hi && q >= (char*)lo && q)
        field_418 = (Unk_FloatCtrl*)(q + delta);
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x007ee280
// Event "set-body-buoyancy" (0x7c8fdbfd): param 0 buoyancy, optional param 1 joint name
// (one body), otherwise all bodies.  Other events go to NdDrawableObject.
void NdBuoyantObject::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message != 0x7c8fdbfd) {
        NdDrawableObject::vf_78(pEvent);
        return;
    }
    const I32 n = pEvent->m_numParams;
    const Unk_BoxedValue* v = n > 0 ? &pEvent->m_params[0] : &g_17697c0;   // relro slot 0x1512a38 holds &g_17697c0
    const U32 buoyancy = *(const U32*)&v->m_value;
    const StringId32 joint = (StringId32)pEvent->m_params[1].m_value;
    if (n >= 2 && joint) {
        const I32 i = (I32)sub_091e340((const Unk_CompositeBodyData*)field_210, joint);
        if (i == -1) {
            sub_0bedd70("set-body-buoyancy: No collision for actor %s at joint %s\n", vf_30(), "");
            return;
        }
        field_418[(U32)i].field_150 = buoyancy;
        return;
    }
    for (U64 i = 0; i < ((const Unk_CompositeBodyData*)field_210)->m_numBodies; i++)
        field_418[i].field_150 = buoyancy;
}

// @func 0x007ee350
// UNRESOLVED: declared U64; the original returns nothing meaningful (void).
void NdBuoyantObject::vf_340()
{
    NdDrawableObject::vf_340();
    if (field_418) {
        const Unk_CompositeBodyData* pBody = (const Unk_CompositeBodyData*)field_210;
        for (U64 i = 0; i < pBody->m_numBodies; i++)
            field_418[i].field_174 = field_420 * g_1520a00;
    }
}

// @func 0x007ee3b0
void NdBuoyantObject::Active::Update()
{
    NdDrawableObject::Active::Update();
    // The owner is re-read from m_pOwner for the count on every iteration [V 0x7ee401].
    Unk_FloatCtrl* ctrl = ((NdBuoyantObject*)m_pOwner)->field_418;
    if (!ctrl)
        return;
    for (U32 i = 0; i < *(U32*)((U8*)((NdBuoyantObject*)m_pOwner)->field_210 + 0x10); i++)
        sub_08f4010(&ctrl[i]);
}

// @func 0x007ee420
Unk_ProcessStateObj* NdBuoyantObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007ee450
void NdBuoyantObject::vf_58()
{
    sub_0a802a0(this, &g_16472c8);
}

// @func 0x007ee460
// @func 0x007ee470 sym=_ZN20Unk_BuoyancyListenerD0Ev
Unk_BuoyancyListener::~Unk_BuoyancyListener()
{
}

// @func 0x007ee480
// @func 0x007ee490 sym=_ZN15NdBuoyantObjectD0Ev
NdBuoyantObject::~NdBuoyantObject()
{
}

// @func 0x007ee4b0
// @func 0x007ee4c0 sym=_ZN15NdBuoyantObject6ActiveD0Ev
NdBuoyantObject::Active::~Active()
{
}

// @func 0x007ee4e0 sym=_GLOBAL__sub_I_nd_buoyant_object.cpp
// Static initialiser: type "NdBuoyantObject" (parent NdSimpleObject, 0x10000), state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "NdBuoyantObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1647238, (void*)kName, id, NdBuoyantObject_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1647238, g_1520448);
    sub_001b9a0(&g_16472c8, kName, "Active", NdBuoyantObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init822 { Unk_Init822() { RegisterTypes(); } } s_init822;
