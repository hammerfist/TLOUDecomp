// nd-simple-object.cpp
//
// TU 795, 36 functions, 0x007b9330 .. 0x007bb035.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-simple-object.cpp
//
// What it is: NdSimpleObject (an NdDrawableObject with simple physics / collision hooks)
// and NdSimpleObjectLarge (same class with a bigger process heap, 0x30000, and an extra
// spawn value read in its Init).  NdSimpleObject embeds a rigid-body listener object at
// +0x3e0 (vtable 0x14dd790) whose callbacks find their owner through the body's owner
// handle (+0x88 record, +0x90 id).
//
// Names with image evidence: NdSimpleObject, NdSimpleObjectLarge, NdSimpleObject::Active
// (registrations in the static initialiser 0x7baf20).  Everything else is sub_/INFERRED.
// Class declarations: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/process.h"

#include "unk/ndlib-util.h"
#include "unk/state-script.h"   // Unk_SsAnimateSimple
#include "unk/game-object.h"
#include "unk/anim-layer.h"     // Unk_AttachSystem, Unk_AttachPointSpec (attach-system.cpp)

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED from the call sites) ----
// TU 818 nd-game-object.cpp (recon-obj-a):
void* sub_07dcc00(NdGameObject* p);                  // anim control (field_150)
void* sub_07dcab0(NdGameObject* p);                  // field_158
bool  sub_07e64f0(NdGameObject* p);
void  sub_07e65a0(NdGameObject* p, I32 index, I32 a3);
void* sub_07e05f0(NdGameObject* p);
// sub_07e49a0 (RigidBody* result unused here): unk/game-object.h (TU 818 prototype)
// Animation system (TUs 1080-1110):
I32   sub_09c78a0(void* pSkel, StringId32 id);       // index of a named entry, -1 when missing (returns I16)
void  sub_09c7860(U64 a1, I32 a2, I32 a3);
void  sub_09c7870(U64 a1, I32 a2, I32 a3);
I32   sub_09d7600(U32 a);
void  sub_09f8a20(U64 a1, StringId32 layer, I32 a3, I32 a4, I32 a5);
void* GetArtItemSkel(void* pAnimControl);            // 0x9f8990 [DB name]
void  sub_09f8d00(U64 a1);
void* sub_09f9c90(U64 a1, StringId32 layer);
U32   sub_09fb8b0(void* pAnimControl);
void* sub_09faa30(void* pAnimControl, U32 index);
void* sub_09e1350(void* pLayer, I32 index);
void* sub_09e1360(void* pLayer, I32 index);
U32   sub_09e01d0(void* p);
bool  sub_09e03a0(void* p);
float sub_09e0140(void* p);
float sub_09c6e50(void* p);
void  sub_09e1050(void* pLayer, StringId32 anim, const void* pParams);
void  sub_0772d50(Unk_SsAnimateSimple* p);
// Physics (TUs 1150-1200):
void* sub_0904fa0(void* p);
void* sub_08da690(void* p);
U32   sub_0907c70(void* pBody);
void  sub_0909670(void* pBody, I32 a2);
U32   sub_091e1a0(void* pComposite, void* pBody);
void  sub_08f9c30(void* pEntry, void* pBody);
void  sub_08e3df0();
void  sub_08e40f0();
void  sub_0a71ca0(void* pOut, I32 a2, I32 a3, StringId32 msg, Unk_ProcessHandleRec* rec, U32 pid,
                  const Unk_BoxedValue* p0, const Unk_BoxedValue* p1, const Unk_BoxedValue* p2,
                  const Unk_BoxedValue* p3);   // send an event (TU 1205 area)
// Other gameplay TUs:
bool  sub_07bee70(void* pCharacter);                 // character.cpp (TU 801)
void* sub_07c6560(void* p);                          // spline-tracker.cpp (TU 806)
extern Unk_TypeRecord g_1645530;                     // type record "Character" (TU 801)
extern void* g_1644c70;                              // polymorphic registry, slot +0x38 (TU 789/790 area)
extern U8 g_16cdb20[];                               // table base pointer (physics)

// Typed call of spawn-info getter slot +0x10 / +0x20 (declared without parameters in unk/process.h).
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline StringId32 Unk_InfoGetId(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef StringId32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// Process behind a rigid body's owner handle (+0x88 record, +0x90 id), with the usual
// access hooks.  INFERRED helper (inlined in the original).
static inline Process* Unk_BodyOwner(const void* pBody)
{
    return Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)((const U8*)pBody + 0x88),
                                 *(const U32*)((const U8*)pBody + 0x90));
}

U16             g_1645260;   // zeroed by the static initialiser; low byte disables vf_350's checks [I]
Unk_TypeRecord  g_1645268;   // "NdSimpleObjectLarge"
Unk_TypeRecord  g_16452f8;   // "NdSimpleObject"
Unk_StateRecord g_1645388;   // NdSimpleObject "Active", priority 6

// @func 0x007b9330
// INFERRED: constructor of a 2-byte value (no references).
void sub_07b9330(U16* p)
{
    *p = 0;
}

// @func 0x007b9340 sym=_ZL27NdSimpleObjectLarge_FactoryPvS_
// Name: DB 'NdSimpleObjectLarge::$TypeFactory' [string-evidence: type record].
static void* NdSimpleObjectLarge_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        // operator new(0x420) at 0x7b934e: the process is larger than sizeof(NdSimpleObjectLarge) as declared.
        b = operator new(0x420);
    return new (b) NdSimpleObjectLarge();
}

// @func 0x007b93b0
// INFERRED: checked downcast to NdSimpleObjectLarge.
NdSimpleObjectLarge* sub_07b93b0(Process* p)
{
    NdSimpleObjectLarge* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1645268))
        r = (NdSimpleObjectLarge*)p;
    return r;
}

// @func 0x007b93f0
// INFERRED: const overload of sub_07b93b0.
const NdSimpleObjectLarge* sub_07b93f0(const Process* p)
{
    const NdSimpleObjectLarge* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1645268))
        r = (const NdSimpleObjectLarge*)p;
    return r;
}

// @func 0x007b9430
// Init: spawn key 0x78c6bbdb (>= 0) into field_40c, then NdSimpleObject's Init.
I32 NdSimpleObjectLarge::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 def = 0;
    const I32 v = Unk_InfoGetI32(pInfo, 0x78c6bbdb, &def);
    field_40c = v < 0 ? 0 : v;
    return NdSimpleObject::vf_60(pInfo);
}



// @func 0x007ba080
// INFERRED: value of field_40c, 42 when unset.
U32 NdSimpleObjectLarge::vf_280()
{
    return field_40c ? field_40c : 0x2a;
}

// @func 0x007ba0a0 sym=_ZL22NdSimpleObject_FactoryPvS_
// Name: DB 'NdSimpleObject::$TypeFactory' [string-evidence: type record].
static void* NdSimpleObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        // operator new(0x420) at 0x7ba0ae: the process is larger than sizeof(NdSimpleObject) as declared.
        b = operator new(0x420);
    return new (b) NdSimpleObject();
}

// @func 0x007ba100
// INFERRED: checked downcast to NdSimpleObject (3 callers).
NdSimpleObject* sub_07ba100(Process* p)
{
    NdSimpleObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_16452f8))
        r = (NdSimpleObject*)p;
    return r;
}

// @func 0x007ba140
// INFERRED: const overload of sub_07ba100.
const NdSimpleObject* sub_07ba140(const Process* p)
{
    const NdSimpleObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_16452f8))
        r = (const NdSimpleObject*)p;
    return r;
}

// @func 0x007ba180
// INFERRED: pick an entry (spawn key 0x188f087a, looked up in the anim control's skeleton
// table) and pass it to sub_07e65a0; -1 without a key.
void NdSimpleObject::vf_658(U64 a1)
{
    Unk_ProcessSpawnInfo* pInfo = (Unk_ProcessSpawnInfo*)a1;
    if (!sub_07e64f0(this))
        return;
    struct { I32 m_value; } def = {0};   // 8-aligned slot: a one-member object
    const StringId32 id = Unk_InfoGetId(pInfo, 0x188f087a, &def.m_value);
    I32 index = -1;
    if (id)
        index = (I16)sub_09c78a0(*(void**)((U8*)sub_07dcc00(this) + 0x18), id);
    sub_07e65a0(this, index, 0);
}

// @func 0x007ba1f0
U32 NdSimpleObject::vf_5c8(U64 a1)
{
    I32 rc = (I32)NdGameObject::vf_5c8(a1);
    if (rc > 0)
        return rc;
    if (field_3fd) {
        sub_09c7860(a1, 0, 1);
        sub_09c7860(a1, 1, 0);
        sub_09c7870(a1, 0, 4);
        sub_09c7870(a1, 1, 0);
    }
    return 0;
}

// @func 0x007ba270
// INFERRED: animation layer setup: the base layer 0x7339d08c, a pair of layers
// "partial-slerp-%d" / "partial-add-%d" per layer pair, then a fade on the base layer.
U32 NdSimpleObject::vf_5d8(U64 a1)
{
    void* pAnimControl = sub_07dcc00(this);
    const void* skel = *(void**)(*(U8**)((U8*)pAnimControl + 0x18) + 0x18);
    const I32 k = sub_09d7600(*(const U32*)((const U8*)skel + 0x50));
    U32 instances = (k > 1) + 1;
    if (instances < field_3fc)
        instances = field_3fc;
    sub_09f8a20(a1, 0x7339d08c, 1, 0, instances);
    for (U32 i = 0; i < (U32)m_numLayerPairs; i++) {
        char name[32];
        sprintf(name, "partial-slerp-%d", i);
        sub_09f8a20(a1, StringToStringId(name, true), 1, 2, 1);
        sprintf(name, "partial-add-%d", i);
        sub_09f8a20(a1, StringToStringId(name, true), 2, 2, 1);
    }
    if (*(void**)((U8*)GetArtItemSkel(pAnimControl) + 0x48))
        sub_09f8d00(a1);
    sub_09f5120((AnimLayer*)(sub_09f9c90(a1, 0x7339d08c)), 1.0f, 0.0f, 1);
    return 0;
}

// @func 0x007ba3c0
// Listener slot +0x18: contact between the owner's body and another body; sends message
// 0xd08447c4 to the owner with (body id, other process user id, other type id, other
// process vf_260) when the owner's field_3e8 is set.
void Unk_SimpleObjectListener::vf_18(void* pBody, U64 a2, void* pOther)
{
    (void)a2;
    Process* owner = Unk_BodyOwner(pBody);
    if (!owner || !((NdSimpleObject*)owner)->field_3e8)
        return;
    Process* other = NULL;
    if (void* p = sub_0904fa0(pOther))
        other = Unk_BodyOwner(p);
    else if (void* q = sub_08da690(pOther))
        other = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)((U8*)q + 0x30), *(U32*)((U8*)q + 0x38));
    Unk_ProcessHandleRec* rec = owner->m_pHandle;
    const U32 pid = owner->field_8c;
    Unk_BoxedValue v0, v1, v2, v3;
    v0.m_value = sub_0907c70(pBody);
    v0.m_type = 3;
    if (other) {
        v1.m_value = other->field_a8;
        v1.m_type = 3;
        v2.m_value = other->field_30;
        v2.m_type = 3;
        v3.m_value = ((NdGameObject*)other)->vf_260();
    } else {
        v1.m_type = 3;
        v2.m_type = 3;
        v1.m_value = 0;
        v2.m_value = 0;
        v3.m_value = 0;
    }
    v3.m_type = 3;
    U8 result[0x10];
    sub_0a71ca0(result, 0, 0, 0xd08447c4, rec, pid, &v0, &v1, &v2, &v3);
}

// @func 0x007ba5f0
// Listener slot +0x30: slot +0x18, then "may collide" unless the other body belongs to a
// Character for which sub_07bee70 holds.
bool Unk_SimpleObjectListener::vf_30(void* pBody, U64 a2, void* pOther)
{
    vf_18(pBody, a2, pOther);
    void* p = sub_0904fa0(pOther);
    if (!p)
        return true;
    Process* other = (*(Unk_ProcessHandleRec**)((U8*)p + 0x88))->m_pProcess;
    if (g_177157c | g_177157b)
        CheckProcessAccessConflict(other);
    if (g_177157d)
        RecordProcessAccess(other, "", 0, "");
    __builtin_ia32_lfence();
    other->field_46 = 1;
    __builtin_ia32_sfence();
    if (Unk_TypeRecordIsA(other->field_38, &g_1645530))
        return !sub_07bee70(other);
    return true;
}

// @func 0x007ba6b0
// Listener slot +0x10: body event `kind`; on kind 3 (INFERRED: body activated) optionally
// changes the body's motion type (field_3fe) and notifies the per-body entry in field_3f0.
bool Unk_SimpleObjectListener::vf_10(void* pBody, I32 kind)
{
    Process* owner = Unk_BodyOwner(pBody);
    if (kind == 3 && owner) {
        NdSimpleObject* o = (NdSimpleObject*)owner;
        if (o->field_3fe && (*(U32*)((U8*)pBody + 0xac) & 0xe000) != 0x6000 &&
            *(U16*)((U8*)pBody + 0xf0) != 0xd)
            sub_0909670(pBody, 9);
        if (o->field_3f0) {
            const U32 i = sub_091e1a0(o->field_210, pBody);
            sub_08f9c30((U8*)o->field_3f0 + (U64)i * 0x30, pBody);
        }
    }
    return true;
}

// @func 0x007ba7c0
// Second init step: stop the animate layers, start the base animation (spawn key
// 0x833007e9, default 0x41c84248) on the base layer, then NdGameObject's step.
I32 NdSimpleObject::vf_68(Unk_ProcessSpawnInfo* pInfo)
{
    I32 def = 0;
    StringId32 anim = Unk_InfoGetId(pInfo, 0x833007e9, &def);
    if (!anim)
        anim = 0x41c84248;
    if (m_pSsAnimateCtrl) {
        for (I64 i = 0; i < sub_07a7530(); i++)
            sub_0772d50(m_pSsAnimateCtrl[i]);
    }
    if (void* ac = sub_07dcc00(this)) {
        if (void* layer = sub_09f9d20(ac, 0x7339d08c)) {
            // Start parameters (0x90 bytes); member meanings UNRESOLVED, offsets [V].
            struct {
                U8 mode; U8 pad1[3]; float f4[4]; U32 f14; U16 f18; U8 f1a; U8 pad1b[5];
                BoundFrame frame; U32 f80; float fade; U16 f88;
            } params;
            params.mode = 2;
            params.f4[0] = 0.0f;
            params.f4[1] = 0.0f;
            params.f4[2] = 1.0f;
            params.f4[3] = 1.0f;
            params.f1a = 0;
            params.f18 = 0;
            params.f14 = 0;
            params.f80 = 0;
            params.fade = 0.3f;
            params.f88 = 2;
            sub_09e1050(layer, anim, &params);
        }
    }
    return NdGameObject::vf_68(pInfo);
}

// @func 0x007ba8f0
// INFERRED: spawn key 0xe9af7b4d names a skeleton entry; when valid, apply it through
// the object at sub_07e05f0.
void NdSimpleObject::vf_378(U64 a1)
{
    void* ac = sub_07dcc00(this);
    struct { I32 m_value; } def = {0};   // 8-aligned slot: a one-member object
    const StringId32 id = Unk_InfoGetId((Unk_ProcessSpawnInfo*)a1, 0xe9af7b4d, &def.m_value);
    if (!ac || !id)
        return;
    const U32 n = sub_09fb8b0(ac);
    if (!n)
        return;
    const I32 index = (I16)sub_09c78a0(*(void**)((U8*)ac + 0x18), id);
    if ((U32)index >= n)
        return;
    void* p = sub_07e05f0(this);
    sub_0a04e30((Unk_AttachSystem*)p, 1);
    Unk_AttachPointSpec tmp(id, index);
    sub_0a05200((Unk_AttachSystem*)p, &tmp);
}

// @func 0x007ba9a0
// INFERRED: is any animation layer still playing something that matters (layer type 1
// with an active, non-trivial instance)?
bool NdSimpleObject::sub_07ba9a0()
{
    void* ac = sub_07dcc00(this);
    if (!ac || !*(U32*)((U8*)ac + 0x20))
        return false;
    for (U32 i = 0; i < *(U32*)((U8*)ac + 0x20); i++) {
        void* layer = sub_09faa30(ac, i);
        if (!layer)
            continue;
        const I32 type = *(I32*)((U8*)layer + 0x84);
        if (type > 1)
            return true;
        if (type != 1)
            continue;
        void* inst = sub_09e1350(layer, 0);
        if (!inst || sub_09e01d0(inst) < 2)
            continue;
        if (*(void**)((U8*)inst + 0x60) == NULL && *(U32*)((U8*)inst + 0x68) != 0)
            continue;
        if (*(float*)((U8*)inst + 0x88) == 0.0f)
            continue;
        if (sub_09e03a0(inst))
            return true;
        if (sub_09e0140(inst) < 1.0f)
            return true;
    }
    return false;
}

// @func 0x007baa90
// INFERRED: may the object go to sleep (all partial layers idle and the base layer
// finished)?
bool NdSimpleObject::vf_338()
{
    void* g = sub_07dcab0(this);
    if (!g)
        return false;
    void* d = *(void**)((U8*)g + 0x20);
    if (!d || *(U16*)((U8*)d + 0xc) > 0xe1)
        return false;
    void* ac = sub_07dcc00(this);
    if (!ac)
        return true;
    void* base = sub_09f9d20(ac, 0x7339d08c);
    for (I32 i = 1; i < sub_07a7530(); i++) {
        void* layer = sub_09faa30(ac, i);
        if (!layer)
            continue;
        if (sub_09c6e50(layer) != 0.0f)
            return false;
        typedef float (*Fn)(void*);
        if (((Fn)(*(void***)layer)[1])(layer) != 0.0f)
            return false;
    }
    if (!base || *(I32*)((U8*)base + 0x84) == 0)
        return true;
    typedef float (*Fn)(void*);
    if (((Fn)(*(void***)base)[1])(base) == 0.0f && sub_09c6e50(base) == 0.0f)
        return true;
    if (*(I32*)((U8*)base + 0x84) != 1)
        return false;
    void* inst = sub_09e1360(base, 0);
    if (!inst)
        return false;
    return sub_09e01d0(inst) < 2;
}

// @func 0x007bac00
// INFERRED: post-update: unless disabled (g_1645260) or something still moves, go to sleep
// (vf_240 when field_400's low byte is set, vf_230 when its high byte is); objects with user
// id 0xac8694cb copy their composite body's entries into the table g_16cdb20.
void NdSimpleObject::vf_350()
{
    NdGameObject::vf_350();
    if (!(U8)g_1645260 && !sub_07ba9a0()) {
        typedef void* (*Fn440)(NdSimpleObject*);
        if (!(((Fn440)(*(void***)this)[0x440 / 8])(this) &&
              sub_07c6560(((Fn440)(*(void***)this)[0x440 / 8])(this))) &&
            !(field_144b[1] & 0x10)) {
            void* p2e0 = *(void**)((U8*)this + 0x2e0);
            if ((!p2e0 || (!*(void**)((U8*)p2e0 + 0x30) && !*(void**)((U8*)p2e0 + 0x40))) &&
                !*(void**)((U8*)this + 0x360)) {
                if ((U8)field_400)
                    vf_240();
                else if (field_400 >= 0x100)
                    vf_230();
            }
        }
    }
    if (field_a8 == 0xac8694cb && field_210) {
        sub_08e3df0();
        U8* comp = (U8*)field_210;
        for (U32 i = 0; i < *(U32*)(comp + 0x10); i++) {
            U8* e = *(U8**)(comp + 0x48) + (U64)i * 0x120;
            const U16 slot = *(U16*)(e + 0x54);
            if (slot) {
                U8* dst = *(U8**)g_16cdb20 + (U64)slot * 0x60;
                __builtin_memcpy(dst, e, 0x40);
            }
            comp = (U8*)field_210;
        }
        sub_08e40f0();
    }
}

// File-local: the id that vf_260 passes to the registry by address sits in an 8-byte stack
// slot (rbp-0x10, not rbp-0xc), so it is an 8-byte object; only its first dword is used.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct NdSimpleObject_IdSlot
{
    U32 m_id;
    U32 m_unk04;
};

// @func 0x007bad50
// INFERRED: id from NdDrawableObject, optionally remapped by the registry g_1644c70.
U32 NdSimpleObject::vf_260()
{
    NdSimpleObject_IdSlot id;
    id.m_id = NdDrawableObject::vf_260();
    if (void* reg = g_1644c70) {
        typedef void (*Fn)(void*, U32*, NdSimpleObject*);
        ((Fn)(*(void***)reg)[7])(reg, &id.m_id, this);
    }
    return id.m_id;
}

// @func 0x007bad90
void NdSimpleObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (field_3f0 && (uintptr_t)field_3f0 < hi && (uintptr_t)field_3f0 >= lo)
        field_3f0 = (U8*)field_3f0 + delta;
    NdDrawableObject::vf_10(delta, lo, hi);
}

// @func 0x007badc0
void NdSimpleObject::vf_660()
{
    sub_07e49a0(this);
}

// @func 0x007badd0
// INFERRED: state helper (no references in the image): stop the owner's animate layers.
void sub_07badd0(Unk_ProcessStateObj* s)
{
    NdSimpleObject* o = (NdSimpleObject*)s->m_pOwner;
    if (o->m_pSsAnimateCtrl) {
        for (I64 i = 0; i < o->sub_07a7530(); i++)
            sub_0772d50(o->m_pSsAnimateCtrl[i]);
    }
}

// @func 0x007bae30
Unk_ProcessStateObj* NdSimpleObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007bae60
void NdSimpleObject::vf_58()
{
    sub_0a802a0(this, &g_1645388);
}

// @func 0x007bae70 sym=_ZN24Unk_SimpleObjectListenerD1Ev
// @func 0x007bae80 sym=_ZN24Unk_SimpleObjectListenerD0Ev
// Unk_SimpleObjectListener::~Unk_SimpleObjectListener is inline in unk/game-object.h (empty);
// emitted here with the vtable.

// @func 0x007bae90 sym=_ZN14NdSimpleObjectD1Ev
// @func 0x007baea0 sym=_ZN14NdSimpleObjectD0Ev
// NdSimpleObject::~NdSimpleObject is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x007baec0 sym=_ZN19NdSimpleObjectLargeD1Ev
// @func 0x007baed0 sym=_ZN19NdSimpleObjectLargeD0Ev
NdSimpleObjectLarge::~NdSimpleObjectLarge()
{
}

// @func 0x007baef0 sym=_ZN14NdSimpleObject6ActiveD1Ev
// @func 0x007baf00 sym=_ZN14NdSimpleObject6ActiveD0Ev
// NdSimpleObject::Active::~Active is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x007baf20 sym=_GLOBAL__sub_I_nd_simple_object.cpp
// Static initialiser: g_1645260 = 0, types "NdSimpleObjectLarge" (parent NdSimpleObject,
// 0x30000) and "NdSimpleObject" (parent NdDrawableObject, 0x10000), state "Active" (6).
static void RegisterTypes()
{
    g_1645260 = 0;
    static const char kLarge[] = "NdSimpleObjectLarge";
    static const char kName[] = "NdSimpleObject";
    StringId32 id = StringToStringId(kLarge, true);
    sub_0beb8e0(&g_1645268, (void*)kLarge, id, NdSimpleObjectLarge_Factory, 0x30000,
                StringToStringId(kName, true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645268, g_1520448);
    id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16452f8, (void*)kName, id, NdSimpleObject_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16452f8, g_1520448);
    sub_001b9a0(&g_1645388, kName, "Active", NdSimpleObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init795 { Unk_Init795() { RegisterTypes(); } } s_init795;
}  // namespace

#include "unk/nd-simple-init.h"

namespace {
template<class T> T& SimpleField(void* p, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}

// [V] Rigid bodies store the Havok body pointer at +0x40. Jointed bodies use a separate table.
inline void SetSimpleBodyFlags(void* body)
{
    SimpleField<U8>(body, 0x15d) = 0xff;
    SimpleField<U16>(body, 0x15e) = 0;
    SimpleField<U16>(body, 0x160) = 0;
    SimpleField<U8>(body, 0x21c) = 1;
}
}

// @func 0x007b9480
I32 NdSimpleObject::vf_60(Unk_ProcessSpawnInfo* info)
{
    using LookupInt = I32 (*)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    using LookupId = U32 (*)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    auto integer = [&](StringId32 key) {
        I32 zero = 0;
        return reinterpret_cast<LookupInt>((*reinterpret_cast<void***>(info))[2])(info, key, &zero);
    };
    auto id = [&](StringId32 key, U32 def) {
        return reinterpret_cast<LookupId>((*reinterpret_cast<void***>(info))[4])(info, key, &def);
    };
    auto flag = [&](StringId32 key, bool init) { return info->vf_08(key, &init); };

    I32 count = integer(0x65c281d4);
    field_3fc = count < 0 ? 0 : count > 5 ? 5 : count;
    field_3fd = integer(0x3f4a0877) != 0;
    field_3fe = flag(0x0fe1822e, 0);
    pad_3ff = flag(0xb2e9a7cc, 1);
    field_3e8 = flag(0x534f7d3a, 0);
    field_400 = flag(0xbd89836b, 1);
    field_400 |= U16(flag(0x3307a6a2, 0)) << 8;
    SimpleField<U32>(this, 0x404) = 0;
    SimpleField<I32>(this, 0x408) = -1;
    field_3f0 = nullptr;
    I32 rc = NdDrawableObject::vf_60(info);
    if (rc > 0)
        return rc;

    switch (id(0xe07cb817, 0x9d67a0bf)) {
    case 0x98e8e7e7: ChangeParentProcess(g_1769bb0.field_b0); break;
    case 0xdc46ba2a: ChangeParentProcess(g_1769bb0.field_108); break;
    case 0xe14112af: ChangeParentProcess(g_1769bb0.field_c0); break;
    case 0xf19ce9f0: ChangeParentProcess(g_1769bb0.field_b8); break;
    case 0x087a1587: ChangeParentProcess(g_1769bb0.field_f8); break;
    case 0x32f2d823: ChangeParentProcess(g_1769bb0.field_c8); break;
    }
    sub_0bee180(reinterpret_cast<Unk_NdGameObject*>(this));
    if (!flag(0x5a35f930, 0)) {
        Unk_CompositeBodyDesc desc = {};
        desc.field_50 = 1.f;
        desc.field_54 = -1.f;
        desc.field_59 = desc.field_5b = desc.field_70 = 1;
        desc.field_60 = _mm_setzero_ps();
        desc.field_10 = field_3f8;
        if (flag(0x5e61ec3a, 0))
            desc.field_10 = 0;
        if (flag(0x3a878a4b, 0))
            desc.field_10 = 1;
        if (flag(0xdbd3f292, 0))
            desc.field_10 = 2;
        else if (flag(0xaa3c24e3, 0))
            desc.field_10 = 3;
        vf_380(reinterpret_cast<U64>(&desc));
        auto* body = static_cast<Unk_CompositeBodyData*>(field_210);
        if (body) {
            vf_658(reinterpret_cast<U64>(info));
            if (!flag(0xa8754e16, 0))
                sub_07e7520(this);
            sub_09133b0(body);
            bool a = flag(0xa35aa4e4, 0);
            bool b = flag(0xc6cc3582, 0);
            if (a || b) {
                sub_091deb0(body, a ? (b ? 11 : 4) : 9);
                if (a)
                sub_07e27c0(this, true);
            }
            if (flag(0x1c83d97d, 0)) {
                for (U32 i = 0; i < body->m_numBodies; ++i)
                    SimpleField<U16>(&body->m_pBodies[i], 0x104) |= 0x100;
            }
            if (!flag(0x0b7ac754, 1))
                sub_0921780(body, false);
            if (flag(0x8d3f49ef, 0) || flag(0xdde5eca6, 0)) {
                sub_0921890(body, 0.f);
            } else if (auto* spawner = static_cast<EntitySpawner*>(static_cast<Unk_SpawnInfo_14ed1f0*>(info)->field_58)) {
                if (auto* prop = sub_079ea80(spawner->m_pProps, 0xd5287e92)) {
                    float one = 1.f;
                    float scale = sub_079ebe0(prop, &one);
                    sub_0921840(body, true);
                    sub_0921890(body, scale < 1e-6f ? 1e6f : 1.f / scale);
                }
            }

            auto& jointedCount = SimpleField<U32>(body, 0x2c);
            auto& jointed = SimpleField<void**>(body, 0x78);
            bool all = flag(0x18a23429, 0);
            if (all) {
                for (U32 i = 0; i < body->m_numBodies; ++i)
                    SetSimpleBodyFlags(body->m_pBodies[i].m_pHkBody);
                for (U32 i = 0; i < jointedCount; ++i) {
                    void* entry = jointed ? jointed[i] : nullptr;
                    for (U32 j = 0; j < sub_08d2850(entry); ++j)
                        SetSimpleBodyFlags(sub_08d4bb0(entry, j));
                }
            }
            if (all || flag(0x7af6cf05, 0)) {
                for (U32 i = 0; i < body->m_numBodies; ++i) {
                    auto* part = &body->m_pBodies[i];
                    if (sub_0909540(part) == 3 || sub_0909540(part) == 7)
                        SimpleField<U8>(part, 0xad) |= 0x10;
                }
                for (U32 i = 0; i < jointedCount; ++i)
                    SimpleField<U8>(jointed[i], 0xb6) = 1;
            }
            if (flag(0x8ba298d3, 0))
                for (U32 i = 0; i < body->m_numBodies; ++i)
                    sub_0904800(reinterpret_cast<RigidBody*>(&body->m_pBodies[i]), false);
            if (flag(0xd3a1882c, 0))
                SimpleField<U16>(jointed && jointedCount ? jointed[0] : nullptr, 0xb4) = 0;

            if (flag(0xc6cabb1b, 0)) {
                U32 capacity = SimpleField<U32>(body, 0x14);
                auto* buffer = static_cast<U8*>(::operator new[](16 + sizeof(Unk_14e7bd0) * capacity));
                SimpleField<U64>(buffer, 8) = capacity;
                auto* entries = reinterpret_cast<Unk_14e7bd0*>(buffer + 16);
                for (U32 i = 0; i < capacity; ++i)
                    sub_08f9b70(&entries[i]);
                field_3f0 = entries;
                for (U32 i = 0; i < body->m_numBodies; ++i) {
                    auto* part = &body->m_pBodies[i];
                    if ((SimpleField<U32>(part, 0xac) & 0x30000) == 0x30000)
                        sub_08f9c30(&entries[i], part);
                }
            }
            if (flag(0x7e10bdfc, 0)) {
                RECON_ASSERT(body->m_numBodies == 1, "pCompositeBody->GetNumBodies() == 1",
                             "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-simple-object.cpp", "Init", 0x114);
                sub_08e1c00(reinterpret_cast<RigidBody*>(body->m_pBodies));
                sub_0a6cc00(reinterpret_cast<RigidBody*>(body->m_pBodies), 1);
            }
            if (flag(0xb0960708, 0))
                sub_0922520(body, false, -1);
            if (flag(0x8a30bca8, 0) || flag(0xee44109c, 0))
                sub_0922620(body, false, -1);
            if (flag(0x7e30d5c2, 0))
                for (U32 i = 0; i < body->m_numBodies; ++i)
                    sub_0909880(reinterpret_cast<RigidBody*>(&body->m_pBodies[i]));
            if (SimpleField<U8>(&g_1524a70, 0xd8) && sub_08a0420(reinterpret_cast<const EntitySpawner*>(vf_138()))) {
                bool platform = flag(0xf8256afd, 0) || U8(vf_548());
                InitPlatformControl(this, false, platform, 0);
                field_144 |= 0x2000;
            }
            if (field_3f0 || field_3e8 || field_3fe)
                sub_091dc00(body, &m_listener);
            if (field_a8 == 0xac8694cb) {
                auto* current = static_cast<Unk_CompositeBodyData*>(field_210);
                for (U32 i = 0; i < current->m_numBodies; ++i)
                    SimpleField<U16>(&current->m_pBodies[i], 0x104) |= 8;
            }
        }
    }

    U8 faction = g_1645f10.sub_07ce710(id(0x38b89420, 0));
    if (faction != 0xff)
        vf_3b8(faction);
    if (field_260)
        SimpleField<U8>(field_260, 0x20) = field_178;
    if (flag(0x4ba55bc3, 0))
        ChangeParentProcess(g_1769bb0.field_c0);
    if (static_cast<Unk_TypeRecord*>(field_38)->id == g_16452f8.id && !field_2e0 && !(field_144 & 0x1000))
        m_flags |= 0x02000000;
    return rc;
}
