// t1ps4/src/game/interactable/conversation-piece.cpp (TU 364, 0x2e03d0..0x2e1211, 32 functions).
// Reconstruction by o55-gint-1.  Path from the assert strings ('pSelf' in Update and
// RequestInteract).
//
// ConversationPiece (type record g_158bba0, alias "ConversationPieceLarge" g_158bc30, vtable
// 0x14a3380, 0x420 bytes, parent NdSimpleObject; declarations in unk/game-interactable.h): an
// object the player can start a conversation with.  Its interact control (vtable 0x14a3268) is
// available until the conversation finished (event 0x7c3f0d67, flag 0x2); requesting it sends
// event 0x4825a9f1 {locator} from the object to the player (network games: a net request) and
// sets flags 0x1 | 0x2.  The flags are kept per spawner in serial-save-data.cpp.  Each frame the
// control tests both screens' players against the interaction sphere (sub_02e03d0) and enters
// or leaves the focus.
//
// Names with image evidence: ConversationPiece, ConversationPieceLarge, ConversationPiece::Active
// (type / alias / state records), Update and RequestInteract (assert function names).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"         // sub_0becb40, sub_0becfa0, alias records
#include "unk/startup.h"            // g_1524a70
#include "unk/level.h"              // Unk_GameIface
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // ConversationPiece
#include "unk/game-ai.h"            // GetPlayer, g_15dee08
#include "unk/game-net.h"           // sub_041d1a0
#include "unk/save.h"               // g_16107e8, sub_06d0ec0, sub_06d1020

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define CONVERSATION_PIECE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/conversation-piece.cpp"

Unk_TypeRecord  g_158bba0;   // type record "ConversationPiece"
Unk_TypeAlias   g_158bc30;   // alias "ConversationPieceLarge" -> ConversationPiece
Unk_StateRecord g_158bc50;   // ConversationPiece "Active", priority 6

// Handle -> process without the access hooks (as compiled here; INFERRED helper).
static inline Process* Unk_HandleProcess(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (!pRec || !id)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (!p || p->field_8c != id)
        return NULL;
    return p;
}

// Game-object snapshot of a process (Process +0x80) when valid and of the NdGameObjectSnapshot
// type, else NULL (+0x80 is read again after sub_0a73a90, as compiled).  INFERRED helper.
static inline NdLocatableSnapshot* Unk_GoSnapshot(Process* p)
{
    if (p->field_80 && sub_0a73a90((const ProcessSnapshot*)p->field_80)) {
        const void* pRecord = sub_07dc960();
        ProcessSnapshot* s = (ProcessSnapshot*)p->field_80;
        if (Unk_TypeRecordIsA(s->m_pTypeRecord, pRecord))
            return (NdLocatableSnapshot*)s;
    }
    return NULL;
}

static inline bool Unk_IsConversationPiece(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_158bba0);
}

// @func 0x002e03d0
// INFERRED: interaction sphere (centre xyz, radius w) of pObj for the player {pRec, id}: the
// definition's region offset rotated by the object's rotation, around the object's position or
// the control's interaction position (vf_78), at the player's height when the definition says so.
// The caller passes the destination in rdi. The callee writes through it without returning it.
void sub_02e03d0(Unk_Vec4* out, ConversationPiece* pObj, Unk_ProcessHandleRec* pRec, U32 id)
{
    NdInteractControl* pCtrl = (NdInteractControl*)pObj->vf_1e8();
    const Unk_InteractDef* pDef = pCtrl->sub_07ac430();
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    if (!pDef->field_38) {
        const Unk_Vec4 pos = pCtrl->vf_78(pObj, pRec, id, 0);
        Process* pWho = Unk_HandleProcess(pRec, id);
        NdLocatableSnapshot* pSnap = pWho ? Unk_GoSnapshot(pWho) : NULL;
        if (pDef->field_14) {
            const Locator whoLoc = pSnap->m_boundFrame.GetLocatorWs();
            loc.m_pos.m = _mm_blend_ps(pos.m, whoLoc.m_pos.m, 2);
        } else {
            loc.m_pos.m = _mm_blend_ps(pos.m, loc.m_pos.m, 2);
        }
    }
    const __m128 offset = _mm_setr_ps(pDef->field_2c, pDef->field_30, pDef->field_34, pDef->field_30);
    const __m128 centre = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, offset));
    out->m = _mm_blend_ps(centre, _mm_set1_ps(pDef->field_20), 8);
}

// @func 0x002e0590
// INFERRED: the player {pRec, id} (its game-object snapshot position) is inside the sphere.
bool sub_02e0590(const Unk_Vec4* pSphere, Unk_ProcessHandleRec* pRec, U32 id)
{
    Process* pWho = Unk_HandleProcess(pRec, id);
    if (!pWho)
        return false;
    NdLocatableSnapshot* pSnap = Unk_GoSnapshot(pWho);
    const Locator loc = pSnap->m_boundFrame.GetLocatorWs();
    const __m128 d = _mm_sub_ps(loc.m_pos.m, pSphere->m);
    const __m128 radiusSq = UnkV_Splat3(_mm_mul_ps(pSphere->m, pSphere->m));
    return _mm_movemask_ps(_mm_cmplt_ps(UnkV_Dot3(d, d), radiusSq)) == 0xf;
}

// @func 0x002e0680
// UNRESOLVED: empty function with no callers or table references.
void sub_02e0680()
{
}

// @func 0x002e0690 sym=_ZL25ConversationPiece_FactoryPvS_
// Name: DB 'ConversationPiece::$TypeFactory' [string-evidence: type record].
static void* ConversationPiece_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ConversationPiece));
    return new (b) ConversationPiece;
}

// @func 0x002e06f0
ConversationPiece* sub_02e06f0(Process* p)
{
    if (p && Unk_IsConversationPiece(p))
        return (ConversationPiece*)p;
    return NULL;
}

// @func 0x002e0730
const ConversationPiece* sub_02e0730(const Process* p)
{
    if (p && Unk_IsConversationPiece(p))
        return (const ConversationPiece*)p;
    return NULL;
}

// @func 0x002e0770
// INFERRED: Init.
I32 ConversationPiece::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_418 = 0;
    m_flags |= 0x2000000;
    I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;
    m_pInteractCtrl = vf_680();
    m_pInteractCtrl->vf_b0(this, pInfo, 0, false, false);
    if (!m_pInteractCtrl->sub_07ac430())
        return 0xcf10002;
    if (vf_260() == 0xb049fcfc)
        sub_07e0100(this, false);
    return 0;
}

// @func 0x002e0810
void ConversationPiece::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pInteractCtrl) {
        m_pInteractCtrl->vf_18(delta, lo, hi);
        char* q = (char*)m_pInteractCtrl;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_pInteractCtrl = (Unk_ConversationInteractControl*)(q + delta);
    }
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002e0880
// INFERRED: focus update for the players of both screens.
void ConversationPiece::sub_02e0880()
{
    if (!m_pInteractCtrl->sub_07ac430())
        return;
    for (I32 screen = 0; screen != 2; screen++) {
        const Unk_ProcessHandle h = g_1524a70.field_00->vf_68(screen);
        if (Unk_HandleProcess(h.m_pRec, h.m_id)) {
            Unk_Vec4 sphere;
            sub_02e03d0(&sphere, this, h.m_pRec, h.m_id);
            if (sub_02e0590(&sphere, h.m_pRec, h.m_id)) {
                sub_07ace70(this, screen);
                m_pInteractCtrl->vf_100(this, h.m_pRec, h.m_id);
                continue;
            }
        }
        sub_07ad060(this, screen);
    }
}

// @func 0x002e0a30
I32 Unk_ConversationInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    if (Unk_HandleProcess(pRec, id) && sub_07ae640())
        return 1;
    return -1;
}

// @func 0x002e0a70
// Name: Update [string-evidence: assert function name].
void Unk_ConversationInteractControl::vf_20(Process* pObj)
{
    ConversationPiece* pSelf = sub_02e06f0(pObj);
    RECON_ASSERT(pSelf, "pSelf", CONVERSATION_PIECE_FILE, "Update", 0xc1);
    vf_00(pObj);
    sub_07e8f60(pSelf);
    pSelf->sub_02e0880();
}

// @func 0x002e0b10
// UNRESOLVED: empty function with no callers or table references.
void sub_02e0b10()
{
}

// @func 0x002e0b20
__m128 Unk_ConversationInteractControl::vf_58(const void* a, const void* b)
{
    return vf_c8(a, b, 1);
}

// @func 0x002e0b40
Unk_Vec4 Unk_ConversationInteractControl::vf_80(const void* a, const Unk_Vec4* p)
{
    return vf_78((Process*)a, NULL, 0, 0);
}

// @func 0x002e0b70
void Unk_ConversationInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    const Process* pWho = (const Process*)b;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pWho) {
        pRec = pWho->m_pHandle;
        id = pWho->field_8c;
    }
    vf_b8(a, b, d, vf_08(a, pRec, id), false);
}

// @func 0x002e0be0
// Name: RequestInteract [string-evidence: assert function name].
void Unk_ConversationInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    ConversationPiece* pSelf = sub_02e06f0(pObj);
    RECON_ASSERT(pSelf, "pSelf", CONVERSATION_PIECE_FILE, "RequestInteract", 0xde);
    if (g_15dee08[0x32]) {
        if (((NdInteractControl*)pSelf->vf_1e8())->m_defId == 0xeeeae44f && !b)
            return;
        sub_041d1a0(pWho, pSelf->field_a8);
    } else {
        Locator loc = pSelf->m_boundFrame.GetLocatorWs();
        Unk_ProcessHandleRec* pSelfRec = NULL;
        U32 selfId = 0;
        if (pSelf) {
            pSelfRec = pSelf->m_pHandle;
            selfId = pSelf->field_8c;
        }
        Unk_ProcessHandleRec* pWhoRec = NULL;
        U64 whoId = 0;
        if (pWho) {
            pWhoRec = pWho->m_pHandle;
            whoId = pWho->field_8c;
        }
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 0xc;   // locator [I]
        sub_0becb40((void**)&p0.m_value, &loc);
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        Unk_BoxedValue ret;
        sub_0a71ca0(&ret, pSelfRec, selfId, 0x4825a9f1, pWhoRec, (U32)whoId, &p0, &p1, &p2, &p3);
    }
    const U8 flags = pSelf->field_418;
    if (!(flags & 1)) {
        pSelf->field_418 = flags | 3;
        pSelf->vf_200();
    }
}

// @func 0x002e0db0
void Unk_ConversationInteractControl::vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs* pArgs)
{
    if (m_flags & 0x40)
        sub_07af250(false, true);
}

// @func 0x002e0dd0
// INFERRED: or the flags saved for the spawner into field_418.
void ConversationPiece::vf_1f8()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    uint32_t size = 0;
    const uint8_t* pData = sub_06d0ec0(&g_16107e8, pSpawner, &size);
    if (pData && size == 1)
        field_418 |= *pData;
}

// @func 0x002e0e20
// INFERRED: save field_418 for the spawner.
void ConversationPiece::vf_200()
{
    if (!field_418)
        return;
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return;
    sub_06d1020(&g_16107e8, pSpawner, &field_418, 1);
}

// @func 0x002e0e70
void ConversationPiece::Active::Update()
{
    NdDrawableObject::Active::Update();
    ConversationPiece* pSelf = (ConversationPiece*)m_pOwner;
    ((NdInteractControl*)pSelf->vf_1e8())->vf_20(m_pOwner);
}

// @func 0x002e0eb0
// Events: 0x64aa90ea -> response bool "not finished"; 0xeabada7 [screen index] -> control vf_100
// for that screen's player; 0x7c3f0d67 -> finished (flag 0x2, saved).
void ConversationPiece::Active::OnEvent(Unk_Event* pEvent)
{
    ConversationPiece* pSelf = (ConversationPiece*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x64aa90ea: {
        Unk_BoxedValue v;
        *(bool*)&v.m_value = !((pSelf->field_418 >> 1) & 1);
        v.m_type = 1;   // bool [I]
        pEvent->m_response = v;
        return;
    }
    case 0xeabada7: {
        U32 screen = 0;
        if (pEvent->m_numParams > 0)
            screen = sub_0becfa0(Unk_AsBoxed(&pEvent->m_params[0]), 0);
        Unk_ConversationInteractControl* pCtrl = pSelf->m_pInteractCtrl;
        Character* pPlayer = GetPlayer(screen);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (pPlayer) {
            pRec = pPlayer->m_pHandle;
            id = pPlayer->field_8c;
        }
        pCtrl->vf_100(pSelf, pRec, id);
        return;
    }
    case 0x7c3f0d67: {
        const U8 flags = pSelf->field_418;
        if (!(flags & 2)) {
            pSelf->field_418 = flags | 2;
            pSelf->vf_200();
        }
        return;
    }
    default:
        NdSimpleObject::Active::OnEvent(pEvent);
        return;
    }
}

// @func 0x002e0fd0
Unk_ProcessStateObj* ConversationPiece::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002e1000
void ConversationPiece::vf_58()
{
    sub_0a802a0(this, &g_158bc50);
}

// @func 0x002e1020 sym=_ZN31Unk_ConversationInteractControlD0Ev

// @func 0x002e1010 sym=_ZN31Unk_ConversationInteractControlD1Ev
Unk_ConversationInteractControl::~Unk_ConversationInteractControl()
{
}

// @func 0x002e1060 sym=_ZN17ConversationPieceD0Ev

// @func 0x002e1040 sym=_ZN17ConversationPieceD1Ev
ConversationPiece::~ConversationPiece()
{
}

// @func 0x002e1090
U64 ConversationPiece::vf_1e8()
{
    return (U64)m_pInteractCtrl;
}

// @func 0x002e10a0
Unk_ConversationInteractControl* ConversationPiece::vf_680()
{
    return new Unk_ConversationInteractControl;
}

// @func 0x002e10f0 sym=_ZN17ConversationPiece6ActiveD0Ev

// @func 0x002e10e0 sym=_ZN17ConversationPiece6ActiveD1Ev
ConversationPiece::Active::~Active()
{
}

// @func 0x002e1110 sym=_GLOBAL__sub_I_conversation_piece.cpp
// Static initialiser: type "ConversationPiece" (parent NdSimpleObject, 0x10000), alias
// "ConversationPieceLarge" (0x30000), state "Active" (6).
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_158bb98 { U32 m_value; Unk_158bb98() : m_value(0) {} } s_158bb98;   // UNRESOLVED
}  // namespace
static void RegisterTypes()
{
    static const char kName[] = "ConversationPiece";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158bba0, (void*)kName, id, ConversationPiece_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158bba0, g_1520448);
    const StringId32 alias = StringToStringId("ConversationPieceLarge", true);
    sub_0bebcd0(&g_158bc30, alias, StringToStringId(kName, true), 0x30000);
    __cxa_atexit((void (*)(void*))sub_0bebdf0, &g_158bc30, g_1520448);
    sub_001b9a0(&g_158bc50, kName, "Active", ConversationPiece::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init364 { Unk_Init364() { RegisterTypes(); } } s_init364;
}  // namespace
