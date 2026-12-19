// t1ps4/src/game/simple-explosive.cpp (TU 56, 0x4bf50..0x4cc3f, 11 functions).
// Reconstruction by o55-gmisc-2.  Path from the assert file string of the event handler
// (0x4ca65).
//
// SimpleExplosive: an NdSimpleObject (type record "SimpleExplosive", parent "NdSimpleObject",
// vtable 0x1479720, 0x420 bytes, process heap 0x10000) that explodes once: when hit (event
// 0x539335e with an attack that does damage) or on the events 0xd44c5d73 / 0x313722e2 (the
// latter only in network games).  Exploding broadcasts 0x355d9d5b with its user id to the state
// scripts, spawns an explosion (process-explosion.cpp) at a slightly randomised position, sends
// 0x68a37889 to the explosion process and then either pushes its first rigid body and changes
// the composite body's motion (9), or kills itself when it has no bodies.  It also owns a nav
// blocker (vf_658) sized from the draw control's bounding sphere.
//
// Names with image evidence: SimpleExplosive, NdSimpleObject (type record strings), EventHandler
// (assert function name of vf_78), g_netInfo.IsNetActive() (assert text; g_15dee08 +0x32),
// SetNavBlocker, NavBlockerMgr::Allocate (DB names).  Everything else is a placeholder.
//
// The explosion helper 0x4c260 takes a third argument in rdx that it never reads (abi): the
// event payload Unk_SimpleExplosiveInfo, built and filled by the 0xd44c5d73 case although
// nothing uses it.  It is written here as an unread parameter.  UNRESOLVED: the image's call
// sites never set rdx (an undefined value is passed), while flag stays in ecx; a file-static
// function would lose the parameter altogether (clang moves flag to edx), so the function is
// kept external here and the call sites pass the payload they have.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_BoxedValue, Unk_ProcessFromHandle, g_1512a38
#include "unk/ndlib-util.h"       // Unk_TypeRecord, sub_0beb8e0, BoxedValue::GetPointer
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-object.h"      // NdSimpleObject, sub_07e0050, sub_0acf4e0, sub_091dd60, SetNavBlocker
#include "unk/state-script.h"     // g_1642b90, sub_0777390
#include "unk/game-net.h"         // g_15dee08, Unk_NetAttack, sub_003dd90, sub_04315b0
#include "unk/game-player.h"      // g_0015eed78, sub_04f4bd0
#include "unk/game-ai.h"          // sub_0104b10 (random float)
#include "unk/ndphys.h"           // Unk_CompositeBodyData, sub_0947cb0
#include "unk/nav.h"              // g_1520860, g_1133080, g_167b450, sub_089a690, sub_08990b0
#include "unk/game-explosion.h"   // Unk_ExplosionParams, sub_00508d0, Unk_SimpleExplosiveInfo

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define SIMPLE_EXPLOSIVE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/simple-explosive.cpp"

// File-local: no other TU names the class.
class SimpleExplosive : public NdSimpleObject
{
public:
    SimpleExplosive() {}
    virtual ~SimpleExplosive();                                  // +0x000 D1 0x4cb80, +0x008 D0 0x4cb90
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x4bfb0 Init
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x4c7a0 EventHandler [N]
    virtual void vf_658(U64 a1);                                 // +0x658 0x4c080 (a1 not read)
    // --- slot introduced by SimpleExplosive ---
    virtual U32  vf_680();                                       // +0x680 0x4cbb0 returns field_418

    void sub_004c760(Process* pSrc, const Unk_SimpleExplosiveInfo* pInfo);

    // field_40c (NdSimpleObject): spawner +0x28 [V 0x4c01e]
    bool field_410;   // +0x410 [V] true after Init; cleared once exploded; event 0x539335e needs it
    U8   pad_411[3];
    U32  field_414;   // +0x414 [V] spawn key 0x620fff49 (0x1324bf40)
    U32  field_418;   // +0x418 [V] spawn key 0x476803d5 (0x63fe3e1d); explosion params field_00
    U32  pad_41c;     // size 0x420 [V factory]
};

Unk_TypeRecord g_156a020;   // type record "SimpleExplosive" [N]
// UNRESOLVED: a dword just before the type record, zeroed by the static initialiser (0x4cbd6);
// no reader found in this TU.
struct Unk_156a018 { U32 m_value; Unk_156a018(U32 value) : m_value(value) {} };
static Unk_156a018 g_156a018(0);

// Typed calls of spawn-info getter slots +0x08 / +0x20 (as particle-spawner-water.cpp) [V].
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// float -> IEEE half as inlined three times in 0x4c0d0 (exponents <= 0x70 flush to signed
// zero, above 0x8e become infinity, mantissa truncated; same form as bitstream.cpp 0xbff290).
static inline U16 Unk_FloatToHalf(float f)
{
    union { float f; U32 u; } bits;
    bits.f = f;
    const U32 x = bits.u;
    const U32 e = (x >> 23) & 0xff;
    const U32 sign = (x >> 16) & 0x8000;
    const U32 h = (((x << 3) & 0xfc000000u) + 0x40000000u + ((x << 3) & 0x3ff0000u)) >> 16;
    U32 r = (e > 0x70) ? h : 0;
    r = (e > 0x8e) ? 0x7c00 : r;
    return (U16)(r | sign);
}

// The random offset vector: three calls of sub_0104b10, each (r - 0.5) * scale; the image
// builds (x, y, z, y) [V vinsertps 0x4c3c3..0x4c3cf].
static inline __m128 Unk_RandomOffset(float scale)
{
    const float x = (sub_0104b10() + -0.5f) * scale;
    const float y = (sub_0104b10() + -0.5f) * scale;
    const float z = (sub_0104b10() + -0.5f) * scale;
    return _mm_setr_ps(x, y, z, y);
}

// @func 0x0004bf50 sym=_ZL23SimpleExplosive_FactoryPvS_
// Name: DB 'SimpleExplosive::$TypeFactory' [string-evidence: type record].
__attribute__((used)) static void* SimpleExplosive_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(SimpleExplosive));
    return new (b) SimpleExplosive();
}

// @func 0x0004bfb0
// Init: the NdSimpleObject Init, then the composite body's motion (0xb when spawn key
// 0xc6cc3582 is set, else 4), the spawner's +0x28 and two spawn values.
I32 SimpleExplosive::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 result = NdSimpleObject::vf_60(pInfo);
    if (result != 0)
        return result;
    if (field_210) {
        const bool def = false;
        const bool b = Unk_InfoGetBool(pInfo, 0xc6cc3582, &def);
        if (b)
            sub_091dd60(field_210, 0xb);
        else
            sub_091dd60(field_210, 4);
    }
    const U8* pSpawner = *(const U8* const*)((const U8*)pInfo + 0x58);   // Unk_SpawnInfo_14ed1f0 spawner [V]
    field_40c = pSpawner ? *(const U32*)(pSpawner + 0x28) : 0;
    field_410 = true;
    const U32 def418 = 0x63fe3e1d;
    field_418 = Unk_InfoGetU32(pInfo, 0x476803d5, &def418);
    // UNRESOLVED: the type of the second word; this default sits in an 8-byte slot [V 0x4c050].
    struct { U32 value; U32 unk; } def414;
    def414.value = 0x1324bf40;
    field_414 = Unk_InfoGetU32(pInfo, 0x620fff49, &def414.value);
    return 0;
}

void sub_004c0d0(SimpleExplosive* pObj);

// @func 0x0004c080
// INFERRED: create the nav blocker (kind 2) unless the spawner says otherwise, place it and set
// its +0x28 to 0.5.
void SimpleExplosive::vf_658(U64 a1)
{
    (void)a1;
    if (sub_07e64f0(this)) {
        SetNavBlocker(this, sub_08879e0(&g_167b450, this, 2, 0));
        sub_004c0d0(this);
        *(float*)((U8*)field_260 + 0x28) = 0.5f;
    }
}

// @func 0x0004c0d0
// INFERRED: update the nav blocker (field_260) from the object: nav mesh at the world position
// (+0x10), the parent-space position as three halves (+0x00), and the radius (w) of the draw
// control's bounding sphere (+0x28) when there is a draw control.  The same code is in
// carry-object.cpp (0x2c5a90).
void sub_004c0d0(SimpleExplosive* pObj)
{
    U8* pBlocker = (U8*)pObj->field_260;
    if (!pBlocker)
        return;
    Unk_NavMeshMgr* pMgr = g_1520860;
    const Unk_Vec4 pos = pObj->m_boundFrame.GetLocatorWs().m_pos;
    Unk_NavMeshHandle hMesh;
    sub_08990b0(&hMesh, sub_089a690(pMgr, pos, g_1133080));
    *(Unk_NavMeshHandle*)(pBlocker + 0x10) = hMesh;

    const __m128 local = pObj->m_boundFrame.m_loc.m_pos.m;
    U16* pHalf = (U16*)pBlocker;
    pHalf[0] = Unk_FloatToHalf(_mm_cvtss_f32(local));
    pHalf[1] = Unk_FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(local, 0x55)));
    pHalf[2] = Unk_FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(local, 0xaa)));

    if (void* pDrawControl = sub_07e0050(pObj))
        *(float*)(pBlocker + 0x28) = ((const float*)sub_0acf4e0(pDrawControl))[3];
}

// @func 0x0004c260
// Explode: broadcast 0x355d9d5b (user id) to the state scripts; a player stat when the source
// process's +0x30 is 0xa5a63e9b; spawn the explosion at the position plus a random offset of
// +-0.05; send 0x68a37889 to it; then push the first rigid body (point offset +-0.25, vector
// 50) and set the composite body's motion to 9 (field_410 cleared), or kill the object when it
// has no bodies.  pInfo is not read (see the file header).
void sub_004c260(SimpleExplosive* self, Process* pSrc, const Unk_SimpleExplosiveInfo* pInfo, bool flag)
{
    (void)pInfo;
    Unk_BoxedValue v0, v1, v2, v3;
    *(U32*)&v0.m_value = self->field_a8;   // only the low dword is written [V]
    v0.m_type = 3;
    v1.m_value = 0; v1.m_type = 0;
    v2.m_value = 0; v2.m_type = 0;
    v3.m_value = 0; v3.m_type = 0;
    sub_0777390(&g_1642b90, 0x355d9d5b, &v0, &v1, &v2, &v3);
    if (pSrc && pSrc->field_30 == 0xa5a63e9b)
        sub_04f4bd0(g_0015eed78, 1, 0x355d9d5b, 0);

    const U32 kind = self->vf_680();
    BoundFrame frame(self->m_boundFrame);
    const __m128 offset = Unk_RandomOffset(0.1f);
    const Locator loc = frame.GetLocatorWs();
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(offset, loc.m_pos.m)));

    Unk_ExplosionParams params;
    params.field_00 = kind;
    params.field_04 = 0x8be7587;
    params.field_10 = frame;
    params.field_e0 = 2;
    params.field_e8.m_pRec = self->m_pHandle;
    params.field_e8.m_id = self->field_8c;
    params.field_f8.m_pRec = self->m_pHandle;
    params.field_f8.m_id = self->field_8c;
    params.field_108.m_pRec = pSrc ? pSrc->m_pHandle : NULL;
    params.field_108.m_id = pSrc ? pSrc->field_8c : 0;
    params.field_128_3 = 0;
    if (Process* pExplosion = sub_00508d0(&params, &frame, !flag)) {
        Unk_BoxedValue r, a0, a1, a2, a3;
        a0.m_value = 0; a0.m_type = 0;
        a1.m_value = 0; a1.m_type = 0;
        a2.m_value = 0; a2.m_type = 0;
        a3.m_value = 0; a3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x68a37889, pExplosion->m_pHandle, pExplosion->field_8c, &a0, &a1, &a2, &a3);
    }

    if (self->field_210 && ((Unk_CompositeBodyData*)self->field_210)->m_numBodies != 0) {
        const __m128 push = Unk_RandomOffset(0.5f);
        Unk_RigidBodyData* pBody = ((Unk_CompositeBodyData*)self->field_210)->m_pBodies;
        const Locator locObj = self->m_boundFrame.GetLocatorWs();
        const Unk_Vec4 v(_mm_set1_ps(50.0f));
        const Unk_Vec4 point(_mm_add_ps(push, locObj.m_pos.m));
        sub_0947cb0(pBody, &point, &v);
        sub_091dd60(self->field_210, 9);
        self->field_410 = false;
    } else {
        sub_0a7f5b0(self);
    }
}

// @func 0x0004c760
// INFERRED: explode with the source process; in network games 0x4315b0 is told first.
void SimpleExplosive::sub_004c760(Process* pSrc, const Unk_SimpleExplosiveInfo* pInfo)
{
    if (g_15dee08[0x32])
        sub_04315b0(this, pSrc);
    sub_004c260(this, pSrc, pInfo, true);
}

// @func 0x0004c7a0
// EventHandler [N: assert function name].
//   0x539335e   attack: explode (source = attacker) when armed and the attack does damage;
//               not armed: the parent handler.
//   0xd44c5d73  explode; param 0 the source handle, param 1 a payload that is copied (unused).
//   0x313722e2  network only (asserted): move to param 0's position, explode without the
//               network step; param 1 the source handle, param 2 the payload.
// Other messages go to the parent handler.
void SimpleExplosive::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0xd44c5d73: {
        Unk_SimpleExplosiveInfo info;
        Process* pSrc = NULL;
        if (pEvent->m_numParams > 0) {
            pSrc = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)pEvent->m_params[0].m_value,
                                         pEvent->m_params[0].m_extra);
            if (pEvent->m_numParams >= 2) {
                const Unk_SimpleExplosiveInfo* p =
                    (const Unk_SimpleExplosiveInfo*)Unk_AsBoxed(&pEvent->m_params[1])->GetPointer();
                info.Assign(*p);
            }
        }
        sub_004c760(pSrc, &info);
        return;
    }
    case 0x313722e2: {
        RECON_ASSERT(g_15dee08[0x32] && pEvent->m_numParams >= 2,
                     "g_netInfo.IsNetActive() && event.GetNumParams() >= 2",
                     SIMPLE_EXPLOSIVE_FILE, "EventHandler", 0xdd);
        const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        sub_07cde20(*(const Unk_Vec4*)p0->m_value);
        const Unk_BoxedValue* p1 = pEvent->m_numParams > 1 ? &pEvent->m_params[1] : &g_17697c0;
        Process* pSrc = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)p1->m_value, p1->m_extra);
        const Unk_BoxedValue* p2 = pEvent->m_numParams > 2 ? &pEvent->m_params[2] : g_1512a38;
        sub_004c260(this, pSrc, (const Unk_SimpleExplosiveInfo*)Unk_AsBoxed(p2)->GetPointer(), false);
        return;
    }
    case 0x539335e:
        if (field_410) {
            const Unk_NetAttack* pAttack = sub_003dd90(pEvent);
            if (pAttack && pAttack->m_damage != 0) {
                Process* pSrc = Unk_ProcessFromHandle(pAttack->m_attackerRec, pAttack->m_attackerId);
                // INFERRED: no payload (the unread third argument is not set at 0x4c895).
                sub_004c760(pSrc, NULL);
            }
            return;
        }
        break;
    }
    NdSimpleObject::vf_78(pEvent);
}

// @func 0x0004cb80 sym=_ZN15SimpleExplosiveD1Ev
// @func 0x0004cb90 sym=_ZN15SimpleExplosiveD0Ev
SimpleExplosive::~SimpleExplosive()
{
}

// @func 0x0004cbb0
U32 SimpleExplosive::vf_680()
{
    return field_418;
}

// @func 0x0004cbc0 sym=_GLOBAL__sub_I_simple_explosive.cpp
// Static initialiser: g_156a018 = 0, type "SimpleExplosive" (parent NdSimpleObject, 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "SimpleExplosive";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_156a020, (void*)kName, id, SimpleExplosive_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_156a020, g_1520448);
}
static struct Unk_Init56 { Unk_Init56() { RegisterTypes(); } } s_init56;
