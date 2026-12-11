// t1ps4/src/game/ai/controller/pick-up-controller.cpp (TU 188, 0x16c0e0..0x16f44d, 28 functions;
// 20 reconstructed here).  Reconstruction by o55-gctl-1.  Path from the assert strings of
// UpdateStatus (0x16c330).
//
// The NPC pick-up controller (class Unk_PickUpController in unk/ai-controller.h, name INFERRED
// from the file name; vtable vt_1492bd8, 0x230 bytes).  m_state (+0x220): 1 reaching for the
// item, 2 picked up, 3 pick-up anim, 4 / 5 finishing [I roles]; UpdateStatus [string-evidence]
// steps it.  Process handles at +0xc0 / +0xd0 / +0xe0 / +0xf0 are resolved with the inlined
// access hooks (Unk_ProcessFromHandle).
//
// Not reconstructed (claims released, see the report): slots +0x98 (0x16c7e0,
// HandTransitionSection), +0xb8 (0x16cce0, 3233 bytes), +0xc8 (0x16da10), +0xe0 (0x16dbb0) and
// 0x16df70, 0x16e910, 0x16ef90, 0x16f1f0.
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // Unk_AnimOverlays
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // g_156feb0, PickupItemImmediate, sub_0105710, sub_0869210
#include "unk/game-object.h"
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/process.h"
#include "unk/script.h"           // LookupPointerOrDefault, LookupPointer, sub_0bc4820, sub_0be8610

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new>)

#define PICK_UP_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/pick-up-controller.cpp"

static inline Process* Unk_HandleProcess(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline void Unk_SetHandle(Unk_ProcessHandle& h, Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// Anim control +0x48: the overlay set. [V 0x16f0a7]
static inline Unk_AnimOverlays* Unk_AnimControlOverlays(void* pAnimControl)
{
    return *(Unk_AnimOverlays**)((U8*)pAnimControl + 0x48);
}

// @func 0x0016c0e0
// The DC record named by entry `key` of the DC map `mapId`, or NULL.  `this` (rdi) is not read:
// the arguments arrive in esi / edx [V 0x16c0e7].
const void* Unk_PickUpController::sub_016c0e0(U32 key, U32 mapId) const
{
    const void* pResult = NULL;
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(mapId, NULL)) {
        const U32* pEntry = (const U32*)sub_0bc4820(pMap, key);
        if (pEntry && *pEntry)
            pResult = LookupPointer(*pEntry);
    }
    return pResult;
}

// @func 0x0016c130
// Entry (p +0x18) of the DC map 0xa24498ec, or NULL (prototype of unk/game-ai.h: a float
// threshold).  UNRESOLVED: the type of p (callers 0x10b670, 0x230d70).
const float* sub_016c130(const void* p)
{
    const float* pResult = NULL;
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0xa24498ec, NULL))
        pResult = (const float*)sub_0bc4820(pMap, *(const U32*)((const U8*)p + 0x18));
    return pResult;
}

// @func 0x0016c170
Unk_PickUpParams::Unk_PickUpParams()
{
    field_00 = 0;
    sub_0a7b8e0((BoundFrame*)m_frame10);   // UNRESOLVED: the image passes a second (zero) argument
    new (m_frame70) BoundFrame();
    field_d0 = 1.0f;
}

inline Unk_PickUpController::Unk_PickUpController()
{
    m_hC0.m_pRec = NULL;
    m_hC0.m_id = 0;
    m_hD0.m_pRec = NULL;
    m_hD0.m_id = 0;
    m_hE0.m_pRec = NULL;
    m_hE0.m_id = 0;
    m_hF0.m_pRec = NULL;
    m_hF0.m_id = 0;
    field_100 = _mm_setzero_ps();
    field_110 = 0;
    field_114 = 0;
    m_hAp = 0xffffffff;
    field_11c = 0;
    field_126 = 0;
    field_124 = 0;
    field_125 = 0;
    field_120 = 0;
    m_state = 0;
}

// @func 0x0016c1b0
// Factory: a new controller (0x230 bytes).
Unk_PickUpController* sub_016c1b0()
{
    return new Unk_PickUpController;
}

// @func 0x0016c2d0 sym=_ZN20Unk_PickUpControllerD0Ev
// @func 0x0016c2c0 sym=_ZN20Unk_PickUpControllerD2Ev
// Destructor: nothing of its own (D0 0x16c2d0 frees the object).
Unk_PickUpController::~Unk_PickUpController()
{
}

// @func 0x0016c2e0
// Slot +0x38: with a character, a process from slot +0xe8 and sub_0869260, run slot +0x98.
void Unk_PickUpController::CtrlVf38()
{
    Unk_NavCharacter* pChar = GetCharacter();
    Process* p = vf_e8();
    if (pChar && p && sub_0869260(pChar))
        vf_98();
}

// @func 0x0016c330
// Name: UpdateStatus [string-evidence: assert function name].  Update the action, then step
// m_state (see the file header).
void Unk_PickUpController::UpdateStatus()
{
    Unk_NavCharacter* pChar = GetCharacter();
    RECON_ASSERT(pChar, "pCharacter", PICK_UP_CONTROLLER_FILE, "UpdateStatus", 0x19f);
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    RECON_ASSERT(pAc, "pAnimControl", PICK_UP_CONTROLLER_FILE, "UpdateStatus", 0x1a1);
    m_action20.Update(pAc);

    if (m_state == 1) {
        if (m_action20.m_1c == 1 && !field_125)
            return;
        sub_016de80();
    }
    if (m_state == 2) {
        if (m_action20.m_1c == 1)
            return;
        if (Unk_NavCharacter* pChar2 = GetCharacter()) {
            sub_016ef90();
            sub_0869210((Character*)(void*)pChar2, "", 0, "");
        }
        m_state = 0;
    }
    if (m_state == 0) {
        if (field_126) {
            field_126 = 0;
            if (Unk_HandleProcess(m_hC0))
                m_action20.Reset();
        } else if (Unk_HandleProcess(m_hE0) && Unk_HandleProcess(m_hC0)) {
            sub_016df70();
        } else {
            field_124 = 0;
            field_125 = 0;
        }
    }
    if (m_state == 5) {
        if (m_action20.m_1c != 1 || m_action20.GetAnimPhase(pAc) > 0.5f) {
            GetCharacter();   // result unused [V 0x16c62b]
            if (Process* p = Unk_HandleProcess(m_hC0)) {
                sub_0a7f5b0(p);
                m_hC0.m_pRec = NULL;
                m_hC0.m_id = 0;
            }
            m_state = 0;
        }
    }
    if (m_state == 3) {
        if (m_action20.m_1c != 1 || field_124 ||
            (m_params.field_00 && m_action20.GetAnimPhase(pAc) > m_params.field_d0))
            sub_016e910();
    }
    if (m_state == 4 && m_action20.m_1c != 1) {
        if (Unk_NavCharacter* pChar2 = GetCharacter()) {
            sub_016ef90();
            sub_0869210((Character*)(void*)pChar2, "", 0, "");
        }
        m_state = 0;
    }
}

// @func 0x0016c770
// Slot +0x60: busy (m_state != 0).
bool Unk_PickUpController::CtrlVf60() const
{
    return m_state != 0;
}

// @func 0x0016c780
// Slot +0x90: when not busy, run slot +0x98, keep the item's handle (+0xd0) and start
// (sub_016f1f0).
void Unk_PickUpController::vf_90(Process* pItem)
{
    const bool busy = CtrlVf60();
    if (pItem && !busy) {
        vf_98();
        m_hD0.m_pRec = pItem->m_pHandle;
        m_hD0.m_id = pItem->field_8c;
        sub_016f1f0();
    }
}

// @func 0x0016caf0
// Slot +0xa0: set flag +0x126.
void Unk_PickUpController::vf_a0()
{
    field_126 = 1;
}

// @func 0x0016cb00
// Slot +0xa8: reset the request; while an item (+0xd0) or +0xc0 is live, keep pItem's handle
// (+0xe0) and the two arguments.
void Unk_PickUpController::vf_a8(Process* pItem, U32 a2, Unk_PickUpArg a3)
{
    m_params = Unk_PickUpParams();
    if (Unk_HandleProcess(m_hD0) || Unk_HandleProcess(m_hC0)) {
        Unk_SetHandle(m_hE0, pItem);
        field_110 = a2;
        field_114 = a3.m_value;
    }
}

// @func 0x0016cc90
// Slot +0xb0: slot +0xa8, then keep pos (+0x100) and set flag +0x11c.
void Unk_PickUpController::vf_b0(Process* pItem, Unk_Vec4 pos, U32 a2, Unk_PickUpArg a3)
{
    vf_a8(pItem, a2, a3);
    field_100 = pos;
    field_11c = 1;
}

// @func 0x0016d990
// Slot +0xc0: slot +0xa8, then copy the request.
void Unk_PickUpController::vf_c0(const Unk_PickUpParams* pParams, Process* pItem, U32 a2, Unk_PickUpArg a3)
{
    vf_a8(pItem, a2, a3);
    m_params = *pParams;
}

// @func 0x0016db90
// Slot +0xd0: set flag +0x124.
void Unk_PickUpController::vf_d0()
{
    field_124 = 1;
}

// @func 0x0016dba0
// Slot +0xd8: set flag +0x125.
void Unk_PickUpController::vf_d8()
{
    field_125 = 1;
}

// @func 0x0016dd60
// Slot +0xe8: the live process of handle +0xc0, or NULL.
Process* Unk_PickUpController::vf_e8() const
{
    return Unk_HandleProcess(m_hC0);
}

// @func 0x0016ddf0
// Slot +0xf0: the live process of handle +0xd0, or NULL.
Process* Unk_PickUpController::vf_f0() const
{
    return Unk_HandleProcess(m_hD0);
}

// @func 0x0016de80
// State 1 done: when the item (+0xd0) is live and the character is an NPC (type g_156feb0),
// PickupItemImmediate; forget the item; m_state = 2.
void Unk_PickUpController::sub_016de80()
{
    field_125 = 0;
    if (Process* pItem = Unk_HandleProcess(m_hD0)) {
        Process* pChar = Unk_NavCharProcess(GetCharacter());
        if (Unk_TypeRecordIsA(pChar->field_38, g_156feb0))
            PickupItemImmediate((Character*)(void*)pChar, pItem);
    }
    m_hD0.m_pRec = NULL;
    m_hD0.m_id = 0;
    m_state = 2;
}

// @func 0x0016f070
// Hand overlay: on anim-overlay layer 0x8f0728e2, set the overlay of the held item's key
// (sub_0105710) in the DC map named '<base 0x90ef76eb>-<name>-hands-high', or clear the layer.
void Unk_PickUpController::sub_016f070()
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return;
    Unk_AnimOverlays* pOverlays = Unk_AnimControlOverlays(pAc);
    if (!pOverlays || pOverlays->GetLayerIndex(0x8f0728e2) < 0)
        return;
    const U32 key = sub_0105710(Unk_HandleProcess(m_hC0));
    char name[0x100];
    sub_006dc00(name, "-%s-hands-high", Unk_NavCharVfA80(pChar));
    const U32 mapId = sub_0be8610(0x90ef76eb, name, true);
    const void* pSet = NULL;
    if (key)
        pSet = sub_016c0e0(key, mapId);
    if (pSet)
        pOverlays->SetOverlaySet((const Unk_DcAnimOverlaySet*)pSet, false);
    else
        pOverlays->ClearLayer(0x8f0728e2);
}
