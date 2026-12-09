// nd-drawable-object.cpp
//
// TU 783, 28 functions, 0x007a7160 .. 0x007a8096.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-drawable-object.cpp
//
// What it is: NdDrawableObject (NdGameObject + script-animatable layers + an optional prop
// control).  It owns an array of 2n+1 simple animate controllers (layer "base", then pairs
// of layers per extra index), answers the gesture / animate events and forwards events to
// props.  A small helper object (vtable 0x14dc120) exposes the controllers through the
// Unk_SsAnimateController interface (unk/state-script.h) to TryHandleEvent.
//
// Names with image evidence: NdDrawableObject, NdDrawableObject::Active (registrations in
// the static initialiser), GetAnimateCtrl and GetSimpleController (assert function names),
// m_pSsAnimateCtrl / m_pObject / GetNumAnimateLayers (assert expression text).
// Class declaration: src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/level.h"          // g_1524a70 game interface
#include "unk/ndlib-util.h"     // Unk_TypeRecord, BoxedValue
#include "unk/state-script.h"   // Unk_SsAnimateController, Unk_SsAnimateSimple, Unk_SsAnimateParams
#include "unk/game-object.h"

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-drawable-object.cpp";

// Callees outside this TU (declarations as in their own sources).
void sub_0bedd70(const char* fmt, ...);                                       // error print
bool TryHandleEvent(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);      // ss-animate-simple.cpp
void HandleEventAnimate(Unk_Event* pEvent, Unk_SsAnimateController* pCtrl);  // ss-animate.cpp 0x760820
void sub_0becb40(void** p, void* v);                                         // boxedvalue.cpp: store pointer
StringId32 sub_0be8750(StringId32 base, I32 index, bool flag);   // INFERRED: id of "<base><index>" (ndlib util)
StringId32 sub_0be8610(StringId32 base, const char* suffix, bool flag);   // INFERRED: id of "<base><suffix>"
// TU 818 (nd-game-object.cpp, recon-obj-a):
void* sub_07dcc00(NdGameObject* p);           // anim control (field_150) [I]
void  sub_07e99a0(Unk_ProcessStateObj* s);    // NdGameObject::Active Update body (state slot +0x28) [I]
void  sub_07e8f60(NdGameObject* p);           // called after the Active update [I]
void  sub_07b8050(void* p);                   // TU 794 nd-effect-control.cpp: 0x1b0-byte local [I]
// Animation tables (TU 1095 area): find an animation by id in an anim control [I].
void* sub_09f99e0(void* pAnimControl, StringId32 id);
// TU 784 nd-prop-control.cpp (prop control at NdDrawableObject::field_3d8):
void  sub_07a8100(void* pPropCtrl, U64 a2);
void  sub_07a8120(void* pPropCtrl, NdDrawableObject* pOwner, Unk_ProcessSpawnInfo* pInfo, U32 a4);
void  sub_07a8670(void* pPropCtrl, I64 delta, uintptr_t lo, uintptr_t hi);
void  sub_07a8840(void* pPropCtrl);
void  sub_07a8c90(void* pPropCtrl);
Process* sub_07a9990(void* pPropCtrl, I32 index);
// TU 819 process-char-cloth.cpp:
bool  sub_07ecf10(const Unk_Event* pEvent);
// TU 1213 area (spawn-info helpers, unk/process.h prototypes):
// Unk_SpawnInfo_14ed1f0::sub_0a6ecc0

// Typed calls of spawn-info getter slots declared without parameters in unk/process.h.
// UNRESOLVED: real names; slot +0x10 reads an I32 with a default, +0x28 a string.
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline const char* Unk_InfoGetString(Unk_ProcessSpawnInfo* p, StringId32 key, const char* const* pDef)
{
    typedef const char* (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const char* const*);
    return ((Fn)(*(void***)p)[5])(p, key, pDef);
}

Unk_TypeRecord  g_16443d0;   // "NdDrawableObject"
Unk_StateRecord g_1644460;   // NdDrawableObject "Active", priority 6

// State "Active": class in unk/game-object.h (section TU 783).

// Controller view of the animate layers (vtable 0x14dc120).  Name UNRESOLVED.
class Unk_DrawableAnimCtrl : public Unk_SsAnimateController
{
public:
    virtual void      vf_00();
    virtual void      vf_08();
    virtual Process*  GetOwner();
    virtual void      GetIndices(Unk_SsAnimateIndices* pOut);
    virtual SsAnimate* GetAnimate(I32 index);
    virtual Unk_SsAnimateSimple* GetSimple(I32 index);

    NdDrawableObject* m_pObject;   // +0x08 [N 'm_pObject']
};

// @func 0x007a7160 sym=_ZL24NdDrawableObject_FactoryPvS_
// Name: DB 'NdDrawableObject::$TypeFactory' [string-evidence: type record].
static void* NdDrawableObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdDrawableObject));
    return new (b) NdDrawableObject();
}

// @func 0x007a71d0
Unk_ProcessStateObj* NdDrawableObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007a7200
// Go to state Active.
void NdDrawableObject::vf_58()
{
    sub_0a802a0(this, &g_1644460);
}

// @func 0x007a7210
NdDrawableObject::NdDrawableObject()
{
    m_pSsAnimateCtrl = NULL;
    m_numLayerPairs = 0;
    field_3d0 = 0;
    m_pPropCtrl = NULL;
}

// @func 0x007a7260
// Init: layer count (spawn key 0x560619f3, clamped to 0..255), id field_3d0 (process name,
// spawner, key 0x38aff77d), NdGameObject Init, then the animate controllers and the prop
// control.
I32 NdDrawableObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_3d4 = 0;
    m_pPropCtrl = NULL;
    if (field_3d0 == 0)
        field_3d0 = StringToStringId(field_28, true);
    field_3d0 = ((Unk_SpawnInfo_14ed1f0*)pInfo)->sub_0a6ecc0(field_3d0);
    if (Unk_GetGameIface()->vf_38()) {
        const char* def = NULL;
        StringId32 id = StringToStringId(Unk_InfoGetString(pInfo, 0x38aff77d, &def), true);
        field_3d0 = id ? id : field_3d0;
    }
    I32 defLayers = 0;
    I32 n = Unk_InfoGetI32(pInfo, 0x560619f3, &defLayers);
    if (n < 0)
        n = 0;
    m_numLayerPairs = n < 0x100 ? n : 0xff;
    if ((U32)vf_648() > field_13c)
        field_13c = vf_648();

    I32 rc = NdGameObject::vf_60(pInfo);
    if (rc > 0)
        return rc;

    // UNRESOLVED: vf_2c0 is declared void(U64) in game-object.h; here it returns an int
    // and writes an error code through its argument.
    I32 err;
    typedef I32 (*Fn2c0)(NdDrawableObject*, I32*);
    if (((Fn2c0)(*(void***)this)[0x2c0 / 8])(this, &err) == 0)
        return err;

    field_3c8 = 1;
    if (sub_07dcc00(this)) {
        const I32 count = 2 * m_numLayerPairs + 1;
        m_pSsAnimateCtrl = new Unk_SsAnimateSimple*[count];
        for (I64 i = 0; i < 2 * m_numLayerPairs + 1; i++) {
            m_pSsAnimateCtrl[i] = new Unk_SsAnimateSimple();
            StringId32 layer;
            bool additive;
            if (i > 0) {
                const I32 k = (I32)i;
                layer = sub_0be8750((k & 1) ? 0xbd8a63b3 : 0x7cb2124e, (k - 1) / 2, true);
                additive = !(k & 1);
            } else {
                layer = 0x7339d08c;
                additive = false;
            }
            m_pSsAnimateCtrl[i]->sub_0770a60(this, layer, additive);
            I32 def = 0;
            m_pSsAnimateCtrl[i]->sub_07725a0(Unk_InfoGetI32(pInfo, 0x78812e7e, &def) == 0);
        }
    }
    if (m_pPropCtrl) {
        sub_07a8120(m_pPropCtrl, this, pInfo, field_3d4);
        sub_07a8840(m_pPropCtrl);
    }
    return 0;
}

// @func 0x007a7530
// INFERRED: non-virtual GetNumAnimateLayers (2n+1).
I32 NdDrawableObject::sub_07a7530() const
{
    return 2 * m_numLayerPairs + 1;
}

// @func 0x007a7540
// INFERRED: create the prop control when the spawn data (a2 + 0x630) asks for props; the
// game interface (slot +0xb8) builds it.  UNRESOLVED: the frozen declaration returns U32,
// the code returns a pointer (see the report).
U32 NdDrawableObject::vf_650(U64 a1, U64 a2)
{
    (void)a1;
    if (*(const U32*)(a2 + 0x630) == 0)
        return 0;
    typedef U32 (*Fn)(Unk_GameIface*);
    Unk_GameIface* g = Unk_GetGameIface();
    return ((Fn)(*(void***)g)[0xb8 / 8])(g);
}

// @func 0x007a7560
U32 NdDrawableObject::vf_5e0(U64 a1, U64 a2)
{
    m_pPropCtrl = (void*)(U64)vf_650(a1, a2);
    if (m_pPropCtrl)
        sub_07a8100(m_pPropCtrl, a2);
    return NdGameObject::vf_5e0(a1, a2);
}

// @func 0x007a75b0
// @func 0x007a75f0 sym=_ZN16NdDrawableObjectD0Ev
NdDrawableObject::~NdDrawableObject()
{
    if (m_pPropCtrl)
        sub_07a8c90(m_pPropCtrl);
}

// @func 0x007a7630
// Relocation: the prop control, then every animate controller and the array itself.
void NdDrawableObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pPropCtrl)
        sub_07a8670(m_pPropCtrl, delta, lo, hi);
    if ((uintptr_t)m_pPropCtrl < hi && (uintptr_t)m_pPropCtrl >= lo && m_pPropCtrl)
        m_pPropCtrl = (U8*)m_pPropCtrl + delta;
    if (m_pSsAnimateCtrl) {
        for (I64 i = 0; i < 2 * m_numLayerPairs + 1; i++) {
            if (m_pSsAnimateCtrl[i])
                m_pSsAnimateCtrl[i]->sub_0770ae0();
            Unk_SsAnimateSimple* p = m_pSsAnimateCtrl[i];
            if ((uintptr_t)p < hi && (uintptr_t)p >= lo && p)
                m_pSsAnimateCtrl[i] = (Unk_SsAnimateSimple*)((U8*)p + delta);
        }
        if ((uintptr_t)m_pSsAnimateCtrl < hi && (uintptr_t)m_pSsAnimateCtrl >= lo && m_pSsAnimateCtrl)
            m_pSsAnimateCtrl = (Unk_SsAnimateSimple**)((U8*)m_pSsAnimateCtrl + delta);
    }
    NdGameObject::vf_10(delta, lo, hi);
}

// @func 0x007a7750
// INFERRED: per-frame update of the animate controllers after NdGameObject's (0x7e2ac0).
// The two GetLocatorWs results are unused (left from inlined debug code).
void NdDrawableObject::vf_340()
{
    NdGameObject::vf_340();
    Locator before = m_boundFrame.GetLocatorWs();
    (void)before;
    if (m_pSsAnimateCtrl && sub_07dcc00(this)) {
        for (I64 i = 0; i < 2 * m_numLayerPairs + 1; i++)
            m_pSsAnimateCtrl[i]->sub_0772640(this);
    }
    Locator after = m_boundFrame.GetLocatorWs();
    (void)after;
    return;   // UNRESOLVED: frozen signature returns U64; the code leaves rax unset
}

// @func 0x007a77e0
void NdDrawableObject::vf_128()
{
}

// @func 0x007a77f0
U32 NdDrawableObject::vf_260()
{
    return field_3d0;
}

// @func 0x007a7800
// Name: GetAnimateCtrl [string-evidence: own assert function name].
Unk_SsAnimateSimple* NdDrawableObject::GetAnimateCtrl(I32 index)
{
    if (index < 0 || !m_pSsAnimateCtrl || !(2 * m_numLayerPairs + 1 > index))
        RECON_ASSERT_FAIL("m_pSsAnimateCtrl && index >= 0 && index < GetNumAnimateLayers() && \"If you are "
                          "trying to animate a pickup, add the tag allow-animation = 1\"",
                          s_file, "GetAnimateCtrl", "", 0x114);
    return m_pSsAnimateCtrl[index];
}

// @func 0x007a7880
// INFERRED: GetNumAnimateLayers (the assert text above names it; 2n+1).
U32 NdDrawableObject::vf_648()
{
    return 2 * m_numLayerPairs + 1;
}

// @func 0x007a7890
// INFERRED: field_160 (a polymorphic object of NdGameObject) slot +0x38 with a 0x1b0-byte
// local built by sub_07b8050 (TU 794 nd-effect-control.cpp), then slot +0x40.
void NdDrawableObject::vf_2f8(U64 a1)
{
    U8 local[0x1b0];
    sub_07b8050(local);
    void* obj = field_160;
    typedef void (*Fn38)(void*, void*, U64, NdDrawableObject*, U64*, U64*, U64*, U64, U32, U32, U32, U32);
    typedef void (*Fn40)(void*, void*);
    ((Fn38)(*(void***)obj)[7])(obj, local, a1, this, &field_3c8, &field_3c8, &field_3c8, 0, 0, 0, 1, 0);
    ((Fn40)(*(void***)obj)[8])(obj, local);
}

// @func 0x007a7930
// Event handler: script animate events through TryHandleEvent, events forwarded to the
// prop processes of class 0xe5a1dfe0, message 0xcf882b69 (query field_3c8),
// 0xa2b128a4 (set field_3c8), 0xc1f3f991 (gesture: animate "<id>--part" and
// "<id>--add" on layers through an 'animate' event 0x9a3f435).
void NdDrawableObject::vf_78(Unk_Event* pEvent)
{
    Unk_DrawableAnimCtrl ctrl;
    ctrl.m_pObject = this;
    if (TryHandleEvent(pEvent, &ctrl))
        return;

    if (m_pPropCtrl && sub_07ecf10(pEvent)) {
        const I32 n = *(const I32*)((const U8*)m_pPropCtrl + 0x38);
        for (I32 i = 0; i < n; i++) {
            Process* p = sub_07a9990(m_pPropCtrl, i);
            if (p && *(const U32*)((const U8*)p + 0x30) == 0xe5a1dfe0)
                p->vf_c0(pEvent, false);
        }
    }

    switch (pEvent->m_message) {
    case 0xcf882b69: {
        *(U32*)&pEvent->m_response.m_value = (U8)field_3c8;   // response: U32 (type 3)
        pEvent->m_response.m_type = 3;
        return;
    }
    case 0xa2b128a4: {
        const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        field_3c8 = *(const U32*)((const BoxedValue*)v)->GetPointer();
        return;
    }
    case 0xc1f3f991: {
        Unk_SsAnimateParams params;
        params.m_layer = 1;
        params.m_fadeIn = 0.2f;
        params.m_fadeOut = 0.2f;
        const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const StringId32 gesture = *(const StringId32*)v;
        const StringId32 partId = sub_0be8610(gesture, "--part", true);
        const StringId32 addId = sub_0be8610(gesture, "--add", true);
        void* part = sub_09f99e0(sub_07dcc00(this), partId);
        void* add = sub_09f99e0(sub_07dcc00(this), addId);
        const StringId32 ids[2] = {partId, addId};
        void* found[2] = {part, add};
        for (int k = 0; k < 2; k++) {
            if (!found[k])
                continue;
            params.m_animId = ids[k];
            Unk_ProcessHandleRec* rec = NULL;
            U32 pid = 0;
            if (Process* s = Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid)) {
                rec = s->m_pHandle;
                pid = s->field_8c;
            }
            Unk_Event ev;
            sub_00134e0(&ev, 0x9a3f435, rec, pid);
            Unk_BoxedValue param;
            sub_0becb40((void**)&param.m_value, &params);
            param.m_type = 0xf;
            if (ev.m_numParams >= 0x40)
                RECON_ASSERT_FAIL("m_numParams < kMaxFixedParams", ".\\ndlib/process/event.h", "PushParam", "",
                                  0xb8);
            ev.m_params[ev.m_numParams] = param;
            ev.m_numParams++;
            HandleEventAnimate(&ev, &ctrl);
            if (!*(const U8*)&pEvent->m_response)
                TryHandleEvent(&ev, &ctrl);
            sub_0a72680(&ev);
        }
        if (!part && !add)
            sub_0bedd70("Gesture '%s' not found for '%s'\n", "", vf_30());   // original passes "" as the gesture name
        return;
    }
    default:
        NdGameObject::vf_78(pEvent);
        return;
    }
}

// @func 0x007a7e20
void Unk_DrawableAnimCtrl::vf_00()
{
}

// @func 0x007a7e30
// Active::Update: NdGameObject::Active's update, then sub_07e8f60 on the owner.
void NdDrawableObject::Active::Update()
{
    Process* owner = m_pOwner;
    sub_07e99a0(this);
    sub_07e8f60((NdGameObject*)owner);
}

// @func 0x007a7e50
// @func 0x007a7e60 sym=_ZN16NdDrawableObject6ActiveD0Ev
NdDrawableObject::Active::~Active()
{
}

// @func 0x007a7e80
// INFERRED: deleting form of the empty destructor slot.
void Unk_DrawableAnimCtrl::vf_08()
{
    operator delete(this);
}

// @func 0x007a7e90
Process* Unk_DrawableAnimCtrl::GetOwner()
{
    return m_pObject;
}

// @func 0x007a7ea0
// Layer index ranges: base layer 0, both other layers 0 .. 2n+1.
void Unk_DrawableAnimCtrl::GetIndices(Unk_SsAnimateIndices* pOut)
{
    pOut->m_fullBody = 0;
    pOut->m_layer1First = 1;
    const I32 n = 2 * m_pObject->m_numLayerPairs + 1;
    pOut->m_layer1Last = n;
    pOut->m_layer2First = 0;
    pOut->m_layer2Last = n;
}

// @func 0x007a7ed0
SsAnimate* Unk_DrawableAnimCtrl::GetAnimate(I32 index)
{
    (void)index;
    return NULL;
}

// @func 0x007a7ee0
// Name: GetSimpleController [string-evidence: own assert function name]; the virtual slot
// is declared as GetSimple by unk/state-script.h.
Unk_SsAnimateSimple* Unk_DrawableAnimCtrl::GetSimple(I32 i)
{
    if (!m_pObject)
        RECON_ASSERT_FAIL("m_pObject", s_file, "GetSimpleController", "", 0x44);
    if (i < 0 || !(2 * m_pObject->m_numLayerPairs + 1 > i))
        RECON_ASSERT_FAIL("i >= 0 && i < m_pObject->GetNumAnimateLayers()", s_file, "GetSimpleController", "",
                          0x45);
    return m_pObject->GetAnimateCtrl(i);
}

// @func 0x007a7ff0 sym=_GLOBAL__sub_I_nd_drawable_object.cpp
// Static initialiser: type "NdDrawableObject" (parent "NdGameObject", 0x10000) and state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "NdDrawableObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16443d0, (void*)kName, id, NdDrawableObject_Factory, 0x10000,
                StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16443d0, g_1520448);
    sub_001b9a0(&g_1644460, kName, "Active", NdDrawableObject::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init783 { Unk_Init783() { RegisterTypes(); } } s_init783;
