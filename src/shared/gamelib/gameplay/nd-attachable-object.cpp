// nd-attachable-object.cpp
//
// TU 813, 60 functions, 0x007d38a0 .. 0x007d8736.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-attachable-object.cpp
//
// What it is: NdAttachableObject, a drawable that can be held by (attached to) another
// game object (parent handle +0x3e0/+0x3e8, joint/hand slot +0x544) and dropped (states
// "Dropped" / "NetDropped").
//
// Reconstructed here: construction/destruction, the state factories and small states,
// accessors and short helpers, the static initialiser.  The large functions (Init
// 0x7d3e80, 0x7d47f0, 0x7d4d20, 0x7d5010, 0x7d5350, 0x7d5d20, 0x7d5e60, vf_78 0x7d5fd0,
// vf_350 0x7d6260, 0x7d6dc0, 0x7d6f40, the Active/Dropped state bodies, vf_680 0x7d7610,
// 0x7d80f0, vf_428 0x7d8300, vf_500 0x7d84b0, the factory 0x7d38a0 and the spawn helpers
// 0x7d3b10 / 0x7d3b70) stay at status named.
//
// Names with image evidence: NdAttachableObject and its states Active / Dropped /
// NetDropped (registrations in 0x7d8620).  Class declaration: src/include/unk/game-object.h.
#include "unk/physics-calls.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"         // g_1524a70
#include "unk/gamelib-script.h" // sub_0bebb00, sub_0a053b0
#include "unk/anim-layer.h"      // GetPointSpec, GetLocator (attach-system.cpp)

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED) ----
void  sub_07e3e80(NdGameObject* pParent, U8 slot, U32 value); // TU 818: set the slot's spec m_28 (sub_0a05dc0)
void* sub_07e05f0(NdGameObject* p);                         // TU 818
void* sub_07dea90(Process* pObj);                           // TU 818: anim data
void  sub_09f75e0(void* p, const Locator* pLoc);
void* sub_07e0050(NdGameObject* p);
void  sub_0acf840(void* p, I32 i);
void  sub_0acfc90(void* p, I32 i);
bool  sub_0c04ba0(void* p, BoundFrame* pOut);
const U8* sub_0a74fc0();                                    // clock; +0x10 frame counter
float GetProcessDeltaTime();                                // 0xa74fe0 [DB name]
void  sub_07ddf80(NdGameObject* p, float f);                // TU 818 (shimmer, field_324)

Unk_TypeRecord  g_1645f30;
Unk_StateRecord g_1645fc0;
Unk_StateRecord g_1645fe0;
Unk_StateRecord g_1646000;

// More callees (recon-obj-h).
Process* sub_0a80bb0(Unk_ProcessSpawnInfo* pInfo, void* pMem);   // SpawnProcess (new-process.cpp)
void*    sub_07e3df0(NdGameObject* pObj);                      // TU 818: attach system (+0x168)

// Listener at NdGameObject +0x2e0 (interaction listener per TU 818); only slot +0x38 is used here.
struct Unk_AttachListener813
{
    virtual void v_00(); virtual void v_08(); virtual void v_10(); virtual void v_18();
    virtual void v_20(); virtual void v_28(); virtual void v_30();
    virtual U64  vf_38(NdGameObject* pObj, Process* pHolder);
};

bool  sub_0a7f180(Process* p, StringId32 stateId);           // process.cpp: in state [I]
void  sub_01316e0(char* buf, const char* fmt, ...);            // TU ~20: format a message into buf [I]
void  sub_07eb2a0(NdGameObject* pObj, bool hide);              // TU 818: hide flag 0x1000000 + draw control
void  sub_07deaa0(NdGameObject* pObj, const Unk_Vec4* pValue); // TU 818: vector +0x380 to every mesh
void  sub_0ad0930(void* pDrawControl, U32 flags);              // draw-control.cpp set flags [I]
void  sub_0ad09c0(void* pDrawControl, U32 flags);              // draw-control.cpp clear flags [I]
void* sub_07dcc00(NdGameObject* pObj);                         // TU 818: anim control (+0x150)
void  sub_09e1050(void* pLayer, StringId32 anim, const void* pParams);
void  sub_0c04b80(void* p, const BoundFrame* pFrame, U32 a, float time);   // TU 1406: forwards to (+0x30)->slot 0
void  sub_07e9990(Unk_ProcessStateObj* pState);                // TU 818: empty Enter of NdGameObject's Active

void* sub_09f88d0(void* pAnimControl);                      // anim control -> joints [I]
const Locator* sub_09f6a80(void* pJoints, I32 index) __asm__("_Z11sub_09f6a80PK17Unk_AnimDataSub28j");         // joint locator

void  sub_0ad0350(void* pDrawControl, I32 index);             // draw-control: per-mesh flag, -1 = all [I]
void  sub_0ad0450(void* pDrawControl, I32 index);
I32   sub_0909540(void* pBody);                                // gamephys: motion type [I]
void  sub_08e41b0();                                           // havok-base [I]
void  sub_07a7e30(Unk_ProcessStateObj* pState);                // NdDrawableObject::Active::Update

static const char s_file813[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-attachable-object.cpp";

// IsFinite(Locator): no lane of the position (x, y, z) or rotation is Inf/NaN [V].
static inline bool Unk_IsFiniteLocator(const Locator& l)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 p = _mm_permute_ps(l.m_pos.m, 0xa4);
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(p, inf), inf)))
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(l.m_rot.m, inf), inf)) == 0;
}

RigidBody* sub_07e49a0(NdGameObject* pObj);                  // TU 818: platform body of the binding chain

// Animation start parameters (0x90 bytes), as in NdBgAnimObject::vf_68; meanings UNRESOLVED.
struct Unk_AnimPlayParams813 {
    U8 mode; U8 pad1[3]; float f4[4]; U32 f14; U16 f18; U8 f1a; U8 pad1b[5];
    BoundFrame frame; U32 f80; float fade; U16 f88;
};

// Virtual slots whose frozen declarations return U32/void although the callers test al [V].
#define RECON_VCALL_BOOL(obj, off) ((*(bool (**)(void*))(*(char**)(obj) + (off)))(obj))

// Kill listener at NdGameObject +0x2d8; only slot +0x40 is used here [V].
struct Unk_AttachKillListener813
{
    virtual void v_00(); virtual void v_08(); virtual void v_10(); virtual void v_18();
    virtual void v_20(); virtual void v_28(); virtual void v_30(); virtual void v_38();
    virtual void vf_40(NdGameObject* pObj, const void* pHandleRec, U32 a3);
};

// @func 0x007d38a0 sym=_ZL26NdAttachableObject_FactoryPvS_
// Name: DB 'NdAttachableObject::$TypeFactory' [string-evidence: type record].  The
// constructor 0x7d3bd0 is inlined [V].
static void* NdAttachableObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdAttachableObject));
    return new (b) NdAttachableObject();
}

// @func 0x007d3b10
// INFERRED: spawn a process of the given type with a28 in spawn-info +0x28 (callers
// $script::create-belt-attachment, 0x88530, 0x7a92c0).
Process* sub_07d3b10(void* a28, StringId32 type)
{
    Unk_SpawnInfo_14ed1f0 info(type);
    info.field_28 = a28;
    return sub_0a80bb0(&info, NULL);
}

// @func 0x007d3b70
// INFERRED: as sub_07d3b10 with the fixed type 0x5969341b (callers $script::spawn-attachable,
// CreateItem, $cmd::attachProp, ...).
Process* sub_07d3b70(void* a28)
{
    Unk_SpawnInfo_14ed1f0 info(0x5969341b);
    info.field_28 = a28;
    return sub_0a80bb0(&info, NULL);
}

// @func 0x007d39c0
Unk_ProcessStateObj* NdAttachableObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007d39f0
void NdAttachableObject::vf_58()
{
    sub_0a802a0(this, &g_1645fc0);
}

// @func 0x007d3a00
Unk_ProcessStateObj* NdAttachableObject::Dropped::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Dropped* s = new Dropped;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007d3a30
// INFERRED: go to state "Dropped".
void NdAttachableObject::vf_670()
{
    sub_0a802a0(this, &g_1645fe0);
}

// @func 0x007d3a40
Unk_ProcessStateObj* NdAttachableObject::NetDropped::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    NetDropped* s = new NetDropped;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007d3a80
// INFERRED: go to state "NetDropped".
void NdAttachableObject::vf_678()
{
    sub_0a802a0(this, &g_1646000);
}

// @func 0x007d3a90
NdAttachableObject* sub_07d3a90(Process* p)
{
    NdAttachableObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1645f30))
        r = (NdAttachableObject*)p;
    return r;
}

// @func 0x007d3ad0
const NdAttachableObject* sub_07d3ad0(const Process* p)
{
    const NdAttachableObject* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1645f30))
        r = (const NdAttachableObject*)p;
    return r;
}

// @func 0x007d3bd0
// The scalar members are initialised in member order, between the constructions of the
// member objects (BoundFrame +0x430, hook +0x550, +0x5c0) [V].  field_54c is cleared
// in place (its own value read).
NdAttachableObject::NdAttachableObject()
    : field_3e0(NULL),
      field_3e8(0),
      field_4d4(0),
      field_4d8(NULL),
      field_4e0(0),
      field_4e8(0),
      field_4f0(-1),
      field_4f4(0),
      field_4f8(0),
      field_510(NULL),
      field_518(NULL),
      field_520(0),
      field_534(0),
      field_538(0),
      field_540(0),
      field_544(0xff),
      field_54c(field_54c & 0xfebf)
{
    field_690 = 0;
}

// @func 0x007d3cd0 sym=_ZN18NdAttachableObjectD2Ev
// @func 0x007d3e60 sym=_ZN18NdAttachableObjectD0Ev
NdAttachableObject::~NdAttachableObject()
{
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        if (field_544 != g_115ae20.m_value)
            sub_07e3e80((NdGameObject*)parent, field_544, 0);
    }
}

// @func 0x007d3da0
void NdAttachableObject::sub_07d3da0()
{
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        if (field_544 != g_115ae20.m_value)
            sub_07e3e80((NdGameObject*)parent, field_544, 0);
    }
}

// @func 0x007d3e50 sym=_ZN14Unk_AttachHookD2Ev
// @func 0x007d8610 sym=_ZN14Unk_AttachHookD0Ev
Unk_AttachHook::~Unk_AttachHook()
{
}

// @func 0x007d4ae0
U8 NdAttachableObject::sub_07d4ae0(U32 id)
{
    Unk_AttachIndex result = g_115ae20;
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        if (void* p = sub_07e05f0((NdGameObject*)parent))
            sub_0a053b0(p, &result, id);
    }
    return result.m_value;
}

// @func 0x007d4b90
// INFERRED: byte +0x74 of the object at a1 +0x28.
bool NdAttachableObject::vf_688(U64 a1)
{
    return *(bool*)(*(U8**)((U8*)a1 + 0x28) + 0x74);
}

// @func 0x007d4ba0
void NdAttachableObject::sub_07d4ba0(I32 a, I32 b, float f0, float f1)
{
    field_540 = 1;
    field_534 = *(const U32*)(sub_0a74fc0() + 0x10);
    field_538 = *(const U32*)(sub_0a74fc0() + 0x10);
    field_53c = 1.0f;
    field_524 = f0;
    field_528 = f1;
    field_52c = a;
    field_530 = b;
}

// @func 0x007d4c20
void NdAttachableObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdDrawableObject::vf_10(delta, lo, hi);
    char* q = (char*)field_510;   // pointer compares keep the null test last [V]
    if (q < (char*)hi && q >= (char*)lo && q)
        field_510 = q + delta;
}

// @func 0x007d4c70
void NdAttachableObject::sub_07d4c70()
{
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        if (field_544 != g_115ae20.m_value)
            sub_07e3e80((NdGameObject*)parent, field_544, field_a8);
    }
}

// @func 0x007d52a0
// INFERRED: while held, the parent answers.
U64 NdAttachableObject::vf_438()
{
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8))
        return ((NdGameObject*)parent)->vf_438();
    return NdGameObject::vf_438();
}

// Mirror the sign bit (+0x24) of attach point `idx` into flag 0x100 and the draw control [V].
static inline void Unk_ApplyPointSide813(NdAttachableObject* o, void* attach, U8 idx)
{
    const I32 v = GetPointSpec((const Unk_AttachSystem*)attach, idx)->m_jointIndex;
    if ((U32)v >> 31 != ((o->field_54c >> 8) & 1)) {
        if (void* dc = sub_07e0050(o)) {
            if (v < 0)
                sub_0ad0350(dc, -1);
            else
                sub_0ad0450(dc, -1);
        }
        o->field_54c = (o->field_54c & 0xfeff) | (((U32)v >> 23) & 0x100);
    }
}

// @func 0x007d47f0
// INFERRED: release the old slot, take pParent as holder (handle + platform body hook),
// then select `slot` and reserve it.
void NdAttachableObject::sub_07d47f0(NdGameObject* pParent, U8 slot)
{
    sub_07d3da0();
    if (pParent) {
        field_3e0 = pParent->m_pHandle;
        field_3e8 = pParent->field_8c;
        sub_0938340(&field_550, sub_07e49a0(pParent));
    } else {
        field_3e0 = NULL;
        field_3e8 = 0;
    }
    vf_430();
    if (field_544 != slot) {
        if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
            if (void* attach = sub_07e3df0((NdGameObject*)parent)) {
                if (slot != g_115ae20.m_value)
                    Unk_ApplyPointSide813(this, attach, slot);
            }
        }
        field_544 = slot;
    }
    sub_07d4c70();
}

// @func 0x007d4d20
// INFERRED: as sub_07d47f0 but the slot is looked up by attach-point id; false when the
// holder has no such point.
bool NdAttachableObject::sub_07d4d20(NdGameObject* pParent, U32 attachId)
{
    sub_07d3da0();
    if (pParent) {
        field_3e0 = pParent->m_pHandle;
        field_3e8 = pParent->field_8c;
        sub_0938340(&field_550, sub_07e49a0(pParent));
    } else {
        field_3e0 = NULL;
        field_3e8 = 0;
    }
    vf_430();
    if (!field_3e0)
        return false;
    bool ok = false;
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        void* attach = sub_07e3df0((NdGameObject*)parent);
        U8 idx = 0xff;
        if (sub_0a053b0(attach, &idx, attachId)) {
            Unk_ApplyPointSide813(this, attach, idx);
            field_544 = idx;
            ok = true;
        }
    }
    sub_07d4c70();
    return ok;
}

// @func 0x007d5010
// INFERRED: release the current slot, find attach point attachId on the holder, mirror the
// point's sign bit (+0x24) into flag 0x100 and the draw control, then reserve the slot.
bool NdAttachableObject::sub_07d5010(U32 attachId)
{
    sub_07d3da0();
    if (!field_3e0)
        return false;
    bool ok = false;
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        void* attach = sub_07e3df0((NdGameObject*)parent);
        U8 idx = 0xff;
        if (sub_0a053b0(attach, &idx, attachId)) {
            Unk_ApplyPointSide813(this, attach, idx);
            field_544 = idx;
            ok = true;
        }
    }
    sub_07d4c70();
    return ok;
}

// @func 0x007d5330
// Linear velocity of the rigid body.
Unk_Vec4 NdAttachableObject::sub_07d5330() const
{
    return sub_0909b20((const RigidBody*)field_510);
}

// @func 0x007d5d20
// INFERRED: while attached (flags 0x3), follow the parent's joint / hand slot.  The two
// GetLocatorWs results that are never used are kept [V].
void NdAttachableObject::vf_668()
{
    Locator unused0 = m_boundFrame.GetLocatorWs();
    (void)unused0;
    if (field_54c & 3) {
        if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
            if (void* attach = sub_07e3df0((NdGameObject*)parent)) {
                Locator loc;
                if (field_544 == g_115ae20.m_value)
                    loc = ((NdGameObject*)parent)->m_boundFrame.GetLocatorWs();
                else
                    loc = GetLocator(attach, field_544);
                Locator target = sub_07d5350(loc);
                sub_07cdd90(target);
            }
        }
    }
    Locator unused1 = m_boundFrame.GetLocatorWs();
    (void)unused1;
}

// @func 0x007d5e60
// INFERRED: id of the parent's attach point this object hangs from (0 when not held).
StringId32 NdAttachableObject::sub_07d5e60()
{
    StringId32 id = 0;
    if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
        if (void* attach = sub_07e3df0((NdGameObject*)parent)) {
            if (field_544 != g_115ae20.m_value)
                id = GetPointSpec((const Unk_AttachSystem*)attach, field_544)->m_id;
        }
    }
    return id;
}

// @func 0x007d5f30
StringId32 NdAttachableObject::sub_07d5f30()
{
    const StringId32 id = sub_07d5e60();
    const StringId32 other = id == 0xe446a2ce ? 0x61a48e01 : 0;
    return id == 0x61a48e01 ? 0xe446a2ce : other;
}

// @func 0x007d5f60
void NdAttachableObject::sub_07d5f60()
{
    if (!field_510 || !(field_54c & 8))
        return;
    field_508 -= GetProcessDeltaTime();
    if (field_508 <= 0.0f) {   // vucomiss 0, t; jae: a NaN timer never fires
        if (field_518)
            field_518(this);
        field_54c &= ~8;
        vf_670();
    }
}

// @func 0x007d5fd0
// Events: 0x37605a79 drop (when it has a body); 0x75a9eee5 ignored; 0x62a2de03 teleport to
// the locator in param 0 (param 1 kept at +0x504); 0xb0a3d176 look up the hold point (the
// two locators computed are unused [V]); everything else goes to NdDrawableObject.
void NdAttachableObject::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x37605a79:
        if (field_510)
            vf_670();
        return;
    case 0x75a9eee5:
        return;
    case 0x62a2de03: {
        field_500 = 1.0f;
        const Unk_BoxedValue* v1 = pEvent->m_numParams > 1 ? &pEvent->m_params[1] : &g_17697c0;
        const Unk_BoxedValue* v0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        field_504 = *(const U32*)v1;
        field_410 = *(const Locator*)Unk_AsBoxed(v0)->GetPointer();
        sub_07cdd90(field_410);
        return;
    }
    case 0xb0a3d176:
        if (field_54c & 1) {
            if (Process* parent = Unk_ProcessFromHandle(field_3e0, field_3e8)) {
                if (void* attach = sub_07e3df0((NdGameObject*)parent)) {
                    const Unk_BoxedValue* v0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
                    Locator unused = GetLocator(attach, sub_07d4ae0(*(const U32*)v0));
                    (void)unused;
                    sub_09f6a80(sub_09f88d0(sub_07dcc00(this)), field_548);
                }
            }
        }
        return;
    default:
        NdDrawableObject::vf_78(pEvent);
        return;
    }
}

// @func 0x007d61c0
// UNRESOLVED: declared U64; returns nothing meaningful.
void NdAttachableObject::vf_340()
{
    NdDrawableObject::vf_340();
    if (!field_210)
        NdGameObject::vf_348();
}

// @func 0x007d61f0
void NdAttachableObject::vf_348()
{
    vf_668();
    if (field_210) {
        if (*(U32*)((U8*)field_210 + 0x44)) {
            U8* animAt28 = (U8*)sub_07dea90(this) + 0x28;   // offset taken before the locator [V]
            Locator l = m_boundFrame.GetLocatorWs();
            sub_09f75e0(animAt28, &l);
        }
        NdGameObject::vf_348();
    }
}

// @func 0x007d6f40
// Unk_AttachHook slot +0x18: base behaviour, then remember the body of pCollidable (when
// its type bits +0x18 & 3 are 1) in the owner's hook (+0x5b0 / +0x5b8).  The owner comes
// from the handle at pRec +0x88 / +0x90 [V].
void Unk_AttachHook::vf_18(void* pRec, void* a2, void* pCollidable, const Unk_ContactCallbackInfo& info)
{
    Unk_AttachHookBase::vf_18(pRec, a2, pCollidable, info);
    U8* rec = (U8*)pRec;
    Process* owner = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(rec + 0x88), *(U32*)(rec + 0x90));
    if (pCollidable && owner && (*(U64*)((U8*)pCollidable + 0x18) & 3) == 1) {
        if (RigidBody* body = sub_0904fa0((Unk_HkRigidBody*)pCollidable)) {
            RigidBodyHandle h;
            sub_0a6dec0(&h, body);
            NdAttachableObject* o = (NdAttachableObject*)owner;
            o->field_550.field_68 = h.m_id;
            o->field_550.field_60 = (U64)h.m_pBody;
        }
    }
}

// @func 0x007d6dc0
// INFERRED: detach / drop.  Refused while in a state other than 0xc82fa912.  Stores the
// countdown and the two vectors; with a body and `immediate`, applies them at once
// (vf_680) and runs the countdown; without a body reports an error and kills the object.
void NdAttachableObject::sub_07d6dc0(const Unk_Vec4* pA, const Unk_Vec4* pB, bool flag, bool immediate, float time)
{
    if (sub_0a7f240(this) != 0 && !sub_0a7f180(this, 0xc82fa912))
        return;
    field_54c |= 8;
    field_508 = time;
    field_4b0 = *pA;
    field_4c0 = *pB;
    field_4d0 = flag;
    if (field_510) {
        if (immediate) {
            field_508 = 0.0f;
            vf_680((U64)&field_4b0, (U64)&field_4c0);
            field_4d0 = 1;
            sub_07d5f60();
            field_54c |= 0x20;
        }
    } else {
        char msg[0x80];
        sub_01316e0(msg, "Object \"%s\" can't detach because it has no collision", "");
        Locator unused = m_boundFrame.GetLocatorWs();
        (void)unused;
        sub_0a7f5b0(this);
    }
    vf_430();
}

// @func 0x007d6db0
U32 NdAttachableObject::vf_80()
{
    return 0x20;
}

// @func 0x007d7f00
void NdAttachableObject::Dropped::Exit()
{
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    sub_0935fc0((Unk_CastJob*)&o->field_5c0);
    sub_07ddf80(o, 0.0f);
}

// @func 0x007d73e0
// Active: 0xdd6fcd47 = detach (time, vector, -, vector) without applying at once (the body
// of sub_07d6dc0 inlined); 0xa9635231 = attach flags from param 0; 0xf713c7dc = reply
// "countdown running"; 0x37605a79 = drop when it has a body.
void NdAttachableObject::Active::OnEvent(Unk_Event* pEvent)
{
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    switch (pEvent->m_message) {
    case 0xdd6fcd47: {
        const I32 n = pEvent->m_numParams;
        const Unk_BoxedValue* v0 = n > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const float t = *(const float*)v0;
        Unk_Vec4 a(_mm_setzero_ps());
        Unk_Vec4 b(_mm_setzero_ps());
        if (n >= 2) {
            a = *(const Unk_Vec4*)Unk_AsBoxed(&pEvent->m_params[1])->GetPointer();
            if (pEvent->m_numParams >= 4)
                b = *(const Unk_Vec4*)Unk_AsBoxed(&pEvent->m_params[3])->GetPointer();
        }
        o->sub_07d6dc0(&a, &b, false, false, t);
        return;
    }
    case 0xa9635231: {
        const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        o->field_54c = (o->field_54c & 0xfffc) | *(const U8*)v;
        return;
    }
    case 0xf713c7dc: {
        // Only the low byte and the type are meaningful; bytes 1..11 are copied from an
        // uninitialised temporary in the original [V].
        *(U8*)&pEvent->m_response.m_value = o->field_508 > 0.0f;
        pEvent->m_response.m_type = 1;
        return;
    }
    case 0x37605a79:
        if (o->field_510)
            o->vf_670();
        return;
    default:
        Unk_ProcessStateObj::OnEvent(pEvent);
        return;
    }
}

// @func 0x007d7f30
// Dropped: 0xa9635231 = set the attach flags (low two bits) from param 0, wake the body and
// go Active when bit 0 is set; 0xcd28173 = put the body to sleep (mode 3) unless attached;
// 0x539335e = tell the kill listener about a holder of type 0xa5a63e9b.
void NdAttachableObject::Dropped::OnEvent(Unk_Event* pEvent)
{
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    const StringId32 msg = pEvent->m_message;
    if (msg == 0xa9635231) {
        const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        o->field_54c = (o->field_54c & 0xfffc) | *(const U8*)v;
        if (o->field_510)
            sub_0908d70((RigidBody*)o->field_510, 2);
        if (o->field_54c & 1)
            o->vf_58();
    } else if (msg == 0xcd28173) {
        if (!(o->field_54c & 3))
            sub_0908d70((RigidBody*)o->field_510, 3);
    } else if (msg == 0x539335e) {
        const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const U8* h = (const U8*)Unk_AsBoxed(v)->GetPointer();
        if (!h)
            return;
        Process* p = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)(h + 8), *(const U32*)(h + 0x10));
        if (p && sub_0bebb00(p->field_38, 0xa5a63e9b)) {
            if (Unk_AttachKillListener813* l = (Unk_AttachKillListener813*)o->field_2d8)
                l->vf_40(o, h, 0);
        }
    } else {
        Unk_ProcessStateObj::OnEvent(pEvent);
    }
}

// @func 0x007d80f0
// NetDropped Enter: remember the frame (clock +0x250), start the network follow at the
// current frame, play animation 0x41c84248 on the base layer, wake the body, set draw flags
// and the shimmer from vf_660.
void NdAttachableObject::NetDropped::Enter()
{
    sub_07e9990();
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    field_1c = 1;
    const I32 frame = g_1524a70.field_18->field_240.m_frame;
    field_18 = frame;
    sub_0c04b80(*(void**)((U8*)o + 0x2e0), &o->m_boundFrame, 0, (float)frame / 300.0f);
    if (void* ac = sub_07dcc00(o)) {
        void* layer = sub_09f9d20(ac, 0x7339d08c);
        Unk_AnimPlayParams813 params;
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
        sub_09e1050(layer, 0x41c84248, &params);
    }
    if (o->field_510) {
        sub_091dd60(o->field_210, 8);
        sub_0908d70((RigidBody*)o->field_510, 2);
    }
    if (void* dc = sub_07e0050(o)) {
        sub_0ad09c0(dc, 0x200);
        sub_0ad0930(dc, 0x48000);
    }
    sub_07ddf80(o, RECON_VCALL_BOOL(o, 0x660) ? 1.0f : 0.0f);
}

// @func 0x007d7990
// Dropped Enter: remember when and from whom it was dropped, re-attach to the owner of the
// holder's platform body (keeping the slot), rebase the spawn frame on that body, play
// animation 0x41c84248 when present, and set up draw flags and the shimmer.
void NdAttachableObject::Dropped::Enter()
{
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    if (!(o->field_54c & 0x20))
        o->vf_668();
    const U32 frame = *(const U32*)(sub_0a74fc0() + 0x10);
    o->field_54c &= 0xfffc;
    o->field_4d4 = frame;
    o->field_4e0 = o->field_3e8;
    o->field_4d8 = o->field_3e0;
    RigidBody* body = NULL;
    if (Process* parent = Unk_ProcessFromHandle(o->field_3e0, o->field_3e8)) {
        body = sub_07e49a0((NdGameObject*)parent);
        const U8 slot = o->field_544;
        o->sub_07d47f0(body ? (NdGameObject*)sub_0a6c2d0(body) : NULL, slot);
    }
    {
        Locator l = o->m_boundFrame.GetLocatorWs();
        o->field_430 = BoundFrame(l, Unk_Binding(body));
    }
    o->field_534 = frame;
    o->field_538 = frame;
    if (void* ac = sub_07dcc00(o)) {
        if (sub_09f99e0(ac, 0x41c84248)) {
            void* layer = sub_09f9d20(ac, 0x7339d08c);
            Unk_AnimPlayParams813 params;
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
            sub_09e1050(layer, 0x41c84248, &params);
        }
    }
    RECON_ASSERT(o->field_510, "pp.m_pRigidBody", s_file813, "Enter", 0x528);
    if (o->field_510)
        o->field_54c |= 0x20;
    if ((*(U8**)((U8*)&g_1524a70 + 0x10))[0x32])
        o->field_690 = g_1524a70.field_18->field_240.m_frame + 30;
    if (void* dc = sub_07e0050(o)) {
        sub_0ad09c0(dc, 0x200);
        sub_0ad0930(dc, 0x48000);
    }
    sub_07ddf80(o, RECON_VCALL_BOOL(o, 0x660) ? 1.0f : 0.0f);
    sub_07e9990();
}

// @func 0x007d7cb0
// Dropped Update: follow / count down, refresh the body reference while it sleeps (motion
// type 3), assert a finite locator, die when more than 5000 units from the spawn frame
// (+0x430), and every 30 frames notify the interaction listener (slot +0x28).
void NdAttachableObject::Dropped::Update()
{
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    o->vf_668();
    o->sub_07d5f60();
    sub_07a7e30(this);
    if (sub_0909540(o->field_510) == 3) {
        Unk_Vec4 r = sub_0909b20((RigidBody*)o->field_510);
        memcpy(o->field_4a0, &r, 0x10);
        sub_08e41b0();
    }
    {
        Locator l = o->m_boundFrame.GetLocatorWs();
        RECON_ASSERT(Unk_IsFiniteLocator(l), "IsFinite(pp.GetLocator())", s_file813, "Update", 0x559);
    }
    const __m128 a = o->field_430.GetLocatorWs().m_pos.m;
    const __m128 d = _mm_sub_ps(a, o->m_boundFrame.GetLocatorWs().m_pos.m);
    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3P(d, d)); // Q14: swapped-pair add order
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(5000.0f), len)))
        o->vf_50();
    if (!(o->field_54c & 0x201) && (*(U8**)((U8*)&g_1524a70 + 0x10))[0x32] && !sub_090b2e0((RigidBody*)o->field_510)) {
        const I32 frame = g_1524a70.field_18->field_240.m_frame;
        if (frame >= (I32)o->field_690) {
            void* l = *(void**)((U8*)o + 0x2e0);
            (*(void (**)(void*, NdAttachableObject*))(*(char**)l + 0x28))(l, o);
            o->field_690 = frame + 30;
        }
    }
}

// @func 0x007d80e0
void NdAttachableObject::NetDropped::OnEvent(Unk_Event* pEvent)
{
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x007d8250
// INFERRED: follow the network-provided frame (sub_0c04ba0) and toggle the physics
// channels 0/1 depending on whether a frame arrived.
void NdAttachableObject::NetDropped::Update()
{
    NdDrawableObject::Active::Update();
    NdAttachableObject* o = (NdAttachableObject*)m_pOwner;
    BoundFrame frame;
    if (sub_0c04ba0(*(void**)((U8*)o + 0x2e0), &frame)) {
        field_1c = 0;
        o->sub_07cddc0(frame);
    }
    if (void* p = sub_07e0050(o)) {
        if (field_1c) {
            sub_0acf840(p, 0);
            sub_0acf840(p, 1);
        } else {
            sub_0acfc90(p, 0);
            sub_0acfc90(p, 1);
        }
    }
}

// @func 0x007d82f0
void NdAttachableObject::NetDropped::Exit()
{
    sub_07ddf80((NdGameObject*)m_pOwner, 0.0f);
}

// @func 0x007d84b0
// INFERRED: notify the interaction listener (NdGameObject +0x2e0, slot +0x38) with the
// holder process (as NdGameObject::vf_500 does with NULL).
U64 NdAttachableObject::vf_500()
{
    Unk_AttachListener813* l = (Unk_AttachListener813*)field_2e0;
    if (!l)
        return 0;
    return l->vf_38(this, Unk_ProcessFromHandle(field_3e0, field_3e8));
}

// @func 0x007d8300
// INFERRED: hidden while some holder up the attach chain is of type 0xa5a63e9b and says so
// (slot +0x420); then the +0x380 vector is cleared.  Otherwise shown.
void NdAttachableObject::vf_428()
{
    Process* p = Unk_ProcessFromHandle(field_3e0, field_3e8);
    while (p) {
        if (p->field_30 == 0xa5a63e9b) {
            if (RECON_VCALL_BOOL(p, 0x420)) {
                sub_07eb2a0(this, true);
                Unk_Vec4 zero(_mm_setzero_ps());
                sub_07deaa0(this, &zero);
            }
            return;
        }
        if (!Unk_TypeRecordIsA(p->field_38, &g_1645f30))
            break;
        NdAttachableObject* a = (NdAttachableObject*)p;
        p = Unk_ProcessFromHandle(a->field_3e0, a->field_3e8);
    }
    sub_07eb2a0(this, false);
}

// @func 0x007d8580 sym=_ZN18NdAttachableObject6ActiveD1Ev
// @func 0x007d8590 sym=_ZN18NdAttachableObject6ActiveD0Ev
// NdAttachableObject::Active::~Active is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x007d85b0 sym=_ZN18NdAttachableObject7DroppedD1Ev
// @func 0x007d85c0 sym=_ZN18NdAttachableObject7DroppedD0Ev
// NdAttachableObject::Dropped::~Dropped is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.

// @func 0x007d85e0 sym=_ZN18NdAttachableObject10NetDroppedD1Ev
// @func 0x007d85f0 sym=_ZN18NdAttachableObject10NetDroppedD0Ev
// NdAttachableObject::NetDropped::~NetDropped is inline in unk/game-object.h (empty; the original's derived destructors call the base
// destructor directly); emitted here with the vtable.


// @func 0x007d8620 sym=_GLOBAL__sub_I_nd_attachable_object.cpp
// Static initialiser: type "NdAttachableObject" (parent NdDrawableObject, 0x10000),
// states Active (6), Dropped (5), NetDropped (5).
static void RegisterTypes()
{
    static const char kName[] = "NdAttachableObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1645f30, (void*)kName, id, NdAttachableObject_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1645f30, g_1520448);
    sub_001b9a0(&g_1645fc0, kName, "Active", NdAttachableObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_1645fe0, kName, "Dropped", NdAttachableObject::Dropped::StateFactory,
                StringToStringId("Dropped", true), 5);
    sub_001b9a0(&g_1646000, kName, "NetDropped", NdAttachableObject::NetDropped::StateFactory,
                StringToStringId("NetDropped", true), 5);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init813 { Unk_Init813() { RegisterTypes(); } } s_init813;
}  // namespace
