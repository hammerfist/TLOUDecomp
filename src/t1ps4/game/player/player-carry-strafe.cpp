// t1ps4/src/game/player/player-carry-strafe.cpp (TU 458, 0x43d980..0x444e03, 141 functions).
// Path from the PickupObject and GetMoveModeId assertions. Reconstruction by player4.
// [I] Carry controller fields and state roles. Virtual call arguments that are
// not read by their callees remain unresolved.
#include "unk/static-init.h"
#include "unk/player-carry-strafe.h"
#include "unk/state-script.h"
#include "unk/script.h"
#include <string.h>

#define CARRY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-carry-strafe.cpp"

using namespace player_carry;
using Carry = Unk_CarryController;
using Vec = Unk_Vec4;

static Unk_StaticWord g_15df328(0);
static Unk_StaticWord64 g_15df330(0x4000000);
Unk_StateRecord g_15df338, g_15df358;

// @func 0x0043d980
Carry* sub_043d980()
{
    auto* c = new Carry;
    *(void***)c = vt_014b4b68 + 2;
    save(c->primary, NULL);
    save(c->alternate, NULL);
    new (c->motion) Unk_476f30;
    save(c->other, NULL);
    c->m_290 = 0;
    new (c->frame) BoundFrame;
    sub_0563520(c->probe);
    BoundFrame* frame = new (c->frame_bc0) BoundFrame;
    c->m_c48 = 0;
    c->m_271 = false;
    c->m_314 = false;
    c->lean = false;
    c->m_28c = false;
    c->m_bb0 = false;
    BoundFrame tmp;
    *frame = tmp;
    c->m_c20 = false;
    c->m_315 = false;
    memset(&c->direction, 0, 0x1c);
    return c;
}

// [V] both state factories temporarily install the intermediate state table.
// Unk_0445c50 at +0x24 is also used by player-heal.cpp.
static inline Unk_ProcessStateObj* makeCarryState(size_t size, void** table)
{
    auto* p = (Unk_ProcessStateObj*)operator new(size);
    *(void***)p = vt_014bc010 + 2;
    field<uint32_t>(p, 0x20) = 0;
    sub_0445c50((uint8_t*)p + 0x24);
    *(void***)p = table + 2;
    return p;
}

// @func 0x0043dab0
Unk_ProcessStateObj* sub_043dab0(const Unk_StateRecord* record, void*)
{
    auto* p = makeCarryState(0x2a0, vt_014b50f0);
    new ((uint8_t*)p + 0x30) Unk_ThrowArc;
    p->m_pRecord = record;
    return p;
}

// @func 0x0043db10
bool sub_043db10(Process* p) { return sub_0a802a0(p, &g_15df338); }

// @func 0x0043db20
Unk_ProcessStateObj* sub_043db20(const Unk_StateRecord* record, void*)
{
    auto* p = makeCarryState(0x28, vt_014b5220);
    p->m_pRecord = record;
    return p;
}

// @func 0x0043db70
bool sub_043db70(Process* p) { return sub_0a802a0(p, &g_15df358); }

// @func 0x0043db80
void sub_043db80(Carry* c)
{
    *(void***)c = vt_014b4b68 + 2;
    // Q14: the seven cast jobs (0xf0 apart, last first) are written out; a loop hoists the base
    sub_0927c10(&field<Unk_CastJob>(c, 0xad0));
    sub_0927c10(&field<Unk_CastJob>(c, 0x9e0));
    sub_0927c10(&field<Unk_CastJob>(c, 0x8f0));
    sub_0927c10(&field<Unk_CastJob>(c, 0x800));
    sub_0927c10(&field<Unk_CastJob>(c, 0x710));
    sub_0927c10(&field<Unk_CastJob>(c, 0x620));
    sub_0927c10(&field<Unk_CastJob>(c, 0x530));
    c->MoveActionController::~MoveActionController();
}

// @func 0x0043dc10
void sub_043dc10(Carry* c)
{
    sub_043db80(c);
    sub_0c81050(c);
}

// @func 0x0043dca0
void sub_043dca0(Carry* c, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    c->MoveActionController::vf_18(delta, lo, hi);
}

static inline bool canLean(Process* p)
{
    return slot<bool>(p, 0x3e0) || slot<bool>(p, 0x3e8);
}

// @func 0x0043e0a0
void PickupObject(Carry* c, Process* p, bool lean)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    c->primary = h;
    c->lean = lean;
    RECON_ASSERT(!lean || canLean(p), "pObject->CanBeLeaned()", CARRY_FILE, "PickupObject", 0x210);
}

// @func 0x0043e130
Process* sub_043e130(Carry* c)
{
    Process* p = Unk_ProcessFromHandle(c->alternate);
    return p ? p : Unk_ProcessFromHandle(c->primary);
}

// @func 0x0043e230
Process* sub_043e230(Carry* c) { return Unk_ProcessFromHandle(c->other); }

// @func 0x0043e470
void sub_043e470(Carry* c) { save(c->alternate, NULL); }

// @func 0x0043e690
bool sub_043e690(Carry* c)
{
    auto* a = c->sub_07f4f20(0, false);
    return a && (a->m_state | 1) != 3;
}

// @func 0x0043f390
bool sub_043f390(Carry* c)
{
    return slot<bool>(c, 0x68) && (c->sub_07f4f20(0, false)->m_id == 5 ||
                                   c->sub_07f4f20(0, false)->m_id == 6);
}

// @func 0x0043f3e0
void sub_043f3e0(Carry* c, bool b) { c->m_271 = b; }
// @func 0x0043f3f0
bool sub_043f3f0(Carry* c) { return c->m_271; }

// @func 0x0043f5d0
bool sub_043f5d0(Carry* c)
{
    return slot<bool>(c, 0x68) && (c->sub_07f4f20(0, false)->m_id == 7 ||
                                   c->sub_07f4f20(0, false)->m_id == 8);
}

// @func 0x0043f620
bool sub_043f620(Carry* c)
{
    return c->sub_07f4f20(0, false) && c->sub_07f4f20(0, false)->m_id == 8;
}

// @func 0x0043fb80
bool sub_043fb80(Carry* c)
{
    return slot<bool>(c, 0x68) && c->sub_07f4f20(0, false)->m_id == 9;
}

// @func 0x0043ff70
bool sub_043ff70(Carry* c)
{
    Process* p = object(c);
    return p && !sub_02c9f90(p);
}

// @func 0x0043ff90
uint32_t sub_043ff90(Carry* c) { return slot<bool>(c, 0xe0) ? 0xa22e1d76 : 0xd3b671c0; }

// @func 0x004400f0
bool sub_04400f0(Carry* c)
{
    auto* a = c->sub_07f4f20(0, false);
    return a && a->m_id == 0 && (a->m_state | 1) != 3;
}

// @func 0x00440480
bool sub_0440480(Carry* c)
{
    auto* a = c->sub_07f4f20(0, false);
    if (a && a->m_id == 3)
        return (a->m_state | 1) != 3;
    return c->sub_07f4d20(0, 3, false) != NULL;
}

// @func 0x004404d0
void sub_04404d0(Carry* c, Process* p, Process* other)
{
    sub_041f870(c->m_pOwner, p, other);
    sub_041da90(c->m_pOwner, other->field_a8, -1.0f);
    sub_0a7f5b0(p);
    save(c->alternate, NULL);
}

// @func 0x004430b0
uint32_t GetMoveModeId(Carry* c, void* mode, uint32_t base)
{
    Process* p = object(c);
    if (!p)
        return 0xd0d993d2;
    int type = sub_02c9510(p);
    const char* style = type == 0 ? "-carry-onehand" : type == 1 ? "-carry-twohand" : NULL;
    RECON_ASSERT(style, "style", CARRY_FILE, "GetMoveModeId", 0x65e);
    bool sprint = sub_0474040(mode) && !(field<uint8_t>(p, 0x519) & 4);
    bool crouch = sub_0473060(mode);
    auto flags = field<uint32_t>(p, 0x518);
    crouch = crouch && !(flags & 0x200);
    const char* suffix = sprint ? (crouch ? "-crouch-sprint" : "-sprint") : (crouch ? "-crouch" : NULL);
    uint32_t id = sub_0be8610((flags & 0x80) ? base : 0x25a767cf, style, true);
    return suffix ? sub_0be8610(id, suffix, true) : id;
}

// @func 0x00440540
uint32_t sub_0440540(Carry* c, void* mode) { return GetMoveModeId(c, mode, 0x25a767cf); }
// @func 0x00440550
uint32_t sub_0440550(Carry* c, void* mode) { return GetMoveModeId(c, mode, 0xb5ed2dac); }

// @func 0x00440560
uint32_t sub_0440560(Carry* c)
{
    Process* p = object(c);
    return p ? sub_04b0070("carry-move", sub_02c9f30(p)) : 0;
}

// @func 0x00440590
float sub_0440590(Carry* c)
{
    Process* p = object(c);
    if (p && canLean(p))
        return 0.75f;
    return field<Unk_14b8110>(c->m_pOwner, 0x1e30).Unk_14b8110::vf_78(0);
}

// @func 0x004405f0
void SetDesiredCollisionRadius(Carry* c, float radius)
{
    RECON_ASSERT(radius > 0, "newCollisionRadius > 0.f", CARRY_FILE, "SetDesiredCollisionRadius", 0x69f);
    c->desiredRadius = radius;
}

// @func 0x00440920
void sub_0440920(Carry* c)
{
    c->radius = slot<float>(c, 0x130);
    c->m_c48 = 0;
    slot<void>(c, 0x1d8);
    slot<void>(c, 0xa0, c->frame, c->data_300);
}

// @func 0x00440980
void sub_0440980(Carry* c, bool b) { c->m_314 = b; }
// @func 0x00440990
bool sub_0440990(Carry* c) { return c->m_314; }
// @func 0x004409a0
bool sub_04409a0(Carry* c) { return c->m_315; }

// @func 0x00440a90
bool sub_0440a90(Carry* c)
{
    return sub_0a7f180(c->m_pOwner, 0xd5e3b1db) && (*slot<uint8_t*>(c, 0x1c0) & 1);
}

// @func 0x00440b70
void sub_0440b70(Carry* c, bool b, const Vec& dir)
{
    // Q14: swapped-pair add order
    if (b != c->m_c20 || _mm_cvtss_f32(UnkV_Dot3P(c->direction.m, dir.m)) < 0.9f) {
        c->m_c20 = b;
        c->direction = dir;
    }
}

// @func 0x00440bd0
bool sub_0440bd0(Carry* c) { return c->m_bb0; }
// @func 0x00440be0
BoundFrame sub_0440be0(Carry* c) { return *(BoundFrame*)c->frame_bc0; }
// @func 0x00440c00
bool sub_0440c00(Carry* c) { return c->m_c20; }
// @func 0x00440c10
Vec sub_0440c10(Carry* c) { return c->direction; }
// @func 0x00441270
void* sub_0441270(Carry* c) { return c->probe; }
// @func 0x00441280
const void* sub_0441280(const Carry* c) { return c->probe; }

// @func 0x0043ffb0
bool sub_043ffb0(Carry* c)
{
    auto* a = c->sub_07f4f20(0, false);
    if (a && a->m_id == 1)
        return true;
    switch (sub_09cd890(sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c))) {
        case 0x587f1c28: case 0x58d0ef08: case 0x7d44c7fe: case 0x8874e4f0:
        case 0x8c572ad5: case 0x0af63349: case 0x2267329d: case 0xb6e1e2ce:
        case 0xd36a6780: case 0x46c21b77: case 0x4f074593: case 0x8e190545:
        case 0x9a694962: case 0x43452766: case 0x45352e75: case 0xd6045ed7:
        case 0xec44b564: return true;
        default: return false;
    }
}

// @func 0x00440ad0
void sub_0440ad0(Carry* c, bool b, BoundFrame& frame)
{
    if (b == c->m_bb0) {
        // Both locator reads share one slot: they go through this small helper.
        auto posWs = [](BoundFrame& f) { return f.GetLocatorWs().m_pos; };
        Vec old = posWs(*(BoundFrame*)c->frame_bc0);
        __m128 d = _mm_sub_ps(posWs(frame).m, old.m);
        if (!(_mm_cvtss_f32(UnkV_Dot3P(d, d)) > 0.001f))   // Q14: swapped-pair add order
            return;
    }
    c->m_bb0 = b;
    *(BoundFrame*)c->frame_bc0 = frame;
}

// @func 0x004413c0
void sub_04413c0(Carry* c)
{
    slot<void*>(c, 0x1c8);
    c->m_28c = false;
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(c->m_pOwner), 0x48);
    if (overlays) {
        overlays->sub_09ee180(sub_04b0050("carry-move-tells-default"), false);
        slot<void>(field<void*>(c->m_pOwner, 0x1190), 0xa0);
    }
}

// These action and scripted-move vtables have distinct empty complete
// destructors and deleting entries that call operator delete directly.
// @func 0x00441430
void sub_0441430(void*) {}
// @func 0x00441440
void sub_0441440(void* p) { sub_0c81050(p); }

// @func 0x004420b0
void sub_04420b0(void*) {}
// @func 0x004420c0
void sub_04420c0(void* p) { sub_0c81050(p); }

// @func 0x00442680
void sub_0442680(void*) {}
// @func 0x00442690
void sub_0442690(void* p) { sub_0c81050(p); }

// @func 0x004426c0
void sub_04426c0(void*) {}
// @func 0x004426d0
void sub_04426d0(void* p) { sub_0c81050(p); }

// @func 0x00442a80
void sub_0442a80(void*) {}
// @func 0x00442a90
void sub_0442a90(void* p) { sub_0c81050(p); }

// @func 0x00442aa0
void sub_0442aa0(void*) {}
// @func 0x00442ab0
void sub_0442ab0(void* p) { sub_0c81050(p); }

// @func 0x00442d20
void sub_0442d20(void*) {}
// @func 0x00442d30
void sub_0442d30(void* p) { sub_0c81050(p); }

// @func 0x00442f50
void sub_0442f50(void*) {}
// @func 0x00442f60
void sub_0442f60(void* p) { sub_0c81050(p); }

static inline bool reachedXZ(void* move, Character* player, float limit)
{
    // Both locator reads share one slot: they go through this small helper.
    auto posWs = [player]() { return player->m_boundFrame.GetLocatorWs().m_pos.m; };
    Vec pos = field<Vec>(move, 0x10);
    __m128 delta = _mm_sub_ps(pos.m, posWs());
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
    posWs(); // second cache refresh survives in both bodies
    // Q14: swapped-pair add order
    return _mm_movemask_ps(_mm_cmple_ps(UnkV_SafeSqrt(UnkV_Dot3P(delta, delta)), _mm_set1_ps(limit))) == 15;
}

// m_extra is left unset in every boxed value [V 0x4415a4-0x4415d8].
static inline void notify(uint32_t message)
{
    Unk_BoxedValue a, b, c, d;
    a.m_type = 0; b.m_type = 0; c.m_type = 0; d.m_type = 0;
    a.m_value = 0; b.m_value = 0; c.m_value = 0; d.m_value = 0;
    sub_0777390(&g_1642b90, message, &a, &b, &c, &d);
}
static inline void notify(uint32_t message, uint32_t value, uint32_t type)
{
    Unk_BoxedValue a, b, c, d;
    a.m_type = type;
    b.m_type = 0; c.m_type = 0; d.m_type = 0;
    b.m_value = 0; c.m_value = 0; d.m_value = 0;
    field<uint32_t>(&a, 0) = value;   // Only the low word is written [V 0x442794].
    sub_0777390(&g_1642b90, message, &a, &b, &c, &d);
}

// @func 0x00441450
void sub_0441450(void*, intptr_t, uintptr_t, uintptr_t) {}
// @func 0x00441460
Locator sub_0441460(void* move) { return field<Locator>(move, 0x10); }
// @func 0x00441480
bool sub_0441480(void* move, Character* player) { return reachedXZ(move, player, 0.2f); }
// @func 0x00441550
bool Unk_ScriptedMoveBase::vf_28() { return false; }
// @func 0x00441560
float sub_0441560(void* move) { return field<float>(move, 0x64); }
// @func 0x00441570
bool sub_0441570(void*) { return false; }
// @func 0x00441580
void sub_0441580(void*, Character*) { notify(0x8f7d32c9); }

// @func 0x004415f0
void sub_04415f0(void* move, Character* player)
{
    notify(0x403b554d);
    if (field<bool>(move, 0x31))
        sub_04b1590(player);
    else
        slot<void>(player, 0xad8);
}

// @func 0x00441690
bool Unk_ScriptedMoveBase::vf_50(Character*) { return false; }
// @func 0x004416a0
float Unk_ScriptedMoveBase::vf_30() { return 3.0f; }
// @func 0x004416b0 sym=_ZN20Unk_ScriptedMoveBase5vf_38Ev
bool sub_04416b0(void*) { return true; }

// @func 0x00442d40
void sub_0442d40(void*, intptr_t, uintptr_t, uintptr_t) {}
// @func 0x00442d50
Locator sub_0442d50(void* move) { return field<Locator>(move, 0x10); }
// @func 0x00442d70
bool sub_0442d70(void* move, Character* player) { return reachedXZ(move, player, 0.02f); }
// @func 0x00442e40
void sub_0442e40(void*, Character*) {}

// @func 0x00442e50
void sub_0442e50(void* move, Character* player)
{
    slot<void>(player, 0xae0);
    auto* c = field<Carry*>(player, 0x11a0);
    auto fn = (void (*)(Carry*, BoundFrame*, void*))(*(void***)c)[0x140 / 8];
    BoundFrame copy(field<BoundFrame>(move, 0x30));
    fn(c, &copy, (uint8_t*)move + 0xb0);
    notify(0x66fe61d3);
}

// @func 0x00442f40
bool sub_0442f40(void*, Character*) { return true; }

static inline Carry* controller(Character* p) { return field<Carry*>(p, 0x11a0); }
static inline void beginAction(void* action, Character* p, bool flag)
{
    sub_049a220(action, p);
    Process* obj = object(controller(p));
    if (obj)
        sub_041fff0(p, obj, flag, field<float>(field<void*>(action, 0x38), 0x10));
}

// @func 0x004420d0
void sub_04420d0(void* action, Character* p) { beginAction(action, p, true); }
// @func 0x00442120
void sub_0442120(void* action, Character* p)
{
    sub_049a390(action, p);
    Process* obj = object(controller(p));
    if (obj)
        sub_0420240(p, obj);
}

// @func 0x00442160
void Unk_MoveAction::vf_20() {}
// @func 0x00442340
const char* Unk_MoveAction::vf_48() { return NULL; }
// @func 0x00442350
void Unk_14baed8::vf_58() {}

// @func 0x00442360
void sub_0442360(void* timer)
{
    field<uint32_t>(timer, 0xc) = field<uint32_t>(sub_0a74fc0(), 0x10);
}

// @func 0x00442380
void sub_0442380(void* timer)
{
    if (!field<int>(timer, 8)) {
        uint32_t elapsed = field<uint32_t>(sub_0a74fc0(), 0x10) - field<uint32_t>(timer, 0xc);
        if ((int32_t)elapsed >= _mm_cvttss_si32(_mm_set_ss(field<float>(timer, 0x10) * 300.0f)))
            field<int>(timer, 8) = 1;
    }
}

// @func 0x004423c0
void sub_04423c0(void*) {}
// @func 0x004426a0
void sub_04426a0(void* a, void* p) { sub_049a220(a, p); }
// @func 0x004426b0
void sub_04426b0(void* a, void* p) { sub_049a390(a, p); }

// @func 0x004426e0
void sub_04426e0(void* action, Character* p)
{
    sub_049a220(action, p);
    if (field<bool>(action, 0x4c))
        sub_084b110(field<int>(p, 0x27d4), 0x292a4efb, false, 1.0f, -1.0f);
}

// @func 0x00442730
void sub_0442730(void* action, Character* p)
{
    sub_049a390(action, p);
    notify(0xc5ecce60, field<uint32_t>(action, 0x48), 3);
}

// @func 0x00442f70
void sub_0442f70(void* action, Character* p) { beginAction(action, p, false); }

// @func 0x00442fc0
void sub_0442fc0(void* action, Character* p)
{
    sub_0442120(action, p);
    Process* other = slot<Process*>(controller(p), 0x48);
    if (other)
        sub_041d5e0(p, other->field_a8);
}

// @func 0x00443020
void sub_0443020(Unk_MoveAction* action, Character* p)
{
    int old = action->m_state | 1;
    sub_049a3e0(action, p);
    if (old != 3 && (action->m_state | 1) == 3) {
        Process* obj = object(controller(p));
        Process* other = slot<Process*>(controller(p), 0x48);
        if (obj && other)
            slot<void>(controller(p), 0x110, obj, other);
    }
}

// @func 0x00443410
void sub_0443410(Unk_PlayerStateBase* state)
{
    *(void***)state = vt_014b50f0 + 2;
    field<Unk_ThrowArc>(state, 0x30).sub_050d630();
    sub_0a7d4a0(state);
}

// @func 0x00443440
void sub_0443440(Unk_PlayerStateBase* state)
{
    sub_0443410(state);
    sub_0c81050(state);
}

// @func 0x00444480
void sub_0444480(Unk_PlayerStateBase*) {}
// @func 0x00444490
void sub_0444490(Unk_PlayerStateBase* state) { slot<void>(state->m_pOwner, 0x950); }
// @func 0x00444a50
bool sub_0444a50(void* p) { return field<bool>(p, 0x390); }

// @func 0x00444a60
void sub_0444a60(void* p)
{
    *(void***)p = vt_014bbfb8 + 2;
    sub_0535670((uint8_t*)p + 0x10);
}

// @func 0x00444a80
void sub_0444a80(void* p)
{
    sub_0444a60(p);
    sub_0c81050(p);
}

// @func 0x00444bb0
void sub_0444bb0(Unk_PlayerStateBase* state) { sub_0a7d4a0(state); }
// @func 0x00444bc0
void sub_0444bc0(Unk_PlayerStateBase* state)
{
    sub_0a7d4a0(state);
    sub_0c81050(state);
}

static inline Character* enterState(Unk_PlayerStateBase* state)
{
    sub_04fe240(state);
    auto* p = (Character*)state->m_pOwner;
    slot<void>(field<void*>(p, 0x10c0), 0x38, 0.2f);
    slot<void>(controller(p), 0x150, false);
    slot<void>(field<void*>(p, 0x10b0), 0x98, 0.2f);
    void* mode = (uint8_t*)p + 0x2528;
    sub_04724c0(mode, slot<uint32_t>(controller(p), 0x118, mode));
    return p;
}

// @func 0x00443830
void sub_0443830(Unk_PlayerStateBase* state)
{
    Character* p = enterState(state);
    slot<void>(controller(p), 0x60);
    field<bool>(state, 0x25) = slot<bool>(controller(p), 0x98);
    slot<void>(controller(p), 0x90, false);
    field<uint16_t>(state, 0x26) = 0;
    Process* obj = object(controller(p));
    auto* probe = slot<uint8_t*>(controller(p), 0x1c8);
    sub_0563830(probe);
    sub_0a75080((int32_t*)(probe + 0x1f0), 3.0f);
    if (obj) {
        if (field<uint8_t>(obj, 0x519) & 1)
            slot<void>(field<void*>(p, 0x1088), 0xd8, 1);
        else if (!canLean(obj))
            slot<void>(field<void*>(p, 0x1088), 0x68, -1, 1);
    }
    auto* c = controller(p);
    auto fn = (void (*)(Carry*, float))(*(void***)c)[0x138 / 8];
    fn(c, slot<float>(c, 0x130));
    field<Unk_ThrowArc>(state, 0x30).sub_050d6f0();
}

// @func 0x00444be0
void sub_0444be0(Unk_PlayerStateBase* state)
{
    Character* p = enterState(state);
    slot<void>(controller(p), 0x148);
}

// @func 0x00444c70
void sub_0444c70(Unk_PlayerStateBase* state)
{
    auto* p = (Character*)state->m_pOwner;
    void* probe = slot<void*>(controller(p), 0x1c8);
    slot<void>(controller(p), 0x50);
    field<uint32_t>(p, 0x22a8) = field<uint32_t>(p, 0x22bc);
    sub_0563920(probe);
    sub_04fe470(state);
}

// @func 0x00444cd0
void sub_0444cd0(Unk_PlayerStateBase* state)
{
    auto* p = (Character*)state->m_pOwner;
    slot<void>(controller(p), 0x70);
    Process* obj = object(controller(p));
    bool placing = slot<bool>(controller(p), 0xa8);
    bool active = slot<bool>(controller(p), 0xd0);
    if (!placing && !active && !slot<bool>(controller(p), 0x68)) {
        if (obj)
            return;
        sub_04b1590(p);
    }
    sub_054ca70(state);
}

// @func 0x00444d70 sym=_GLOBAL__sub_I_player_carry_strafe.cpp
static struct Init458
{
    Init458()
    {
        sub_001b9a0(&g_15df338, "Player", "CarryStrafe", sub_043dab0,
                    StringToStringId("CarryStrafe", true), 6);
        sub_001b9a0(&g_15df358, "Player", "PlaceObject", sub_043db20,
                    StringToStringId("PlaceObject", true), 6);
    }
} s_init458;


// Q14: the message is a template argument so that each caller gets its own copy of the body,
// as the originals do (0x43e2c0, 0x43f660 and 0x43f810 each hold the full body).
template<uint32_t message>
static inline void clearAlternate(Carry* c)
{
    Unk_ProcessHandle owner, target;
    save(owner, c->m_pOwner);
    save(target, resolve(c->alternate));
    Unk_BoxedValue ret, a = {}, b = {}, d = {}, e = {};
    sub_0a71ca0(&ret, owner.m_pRec, owner.m_id, message, target.m_pRec, target.m_id, &a, &b, &d, &e);
    save(c->alternate, NULL);
    alignas(16) uint8_t frame[sizeof(BoundFrame)];
    auto fn = (void (*)(Carry*, Process*, BoundFrame*))(*(void***)c)[0x178 / 8];
    sub_0a7b8e0((BoundFrame*)frame);
    fn(c, NULL, (BoundFrame*)frame);
}

// @func 0x0043e2c0
void sub_043e2c0(Carry* c)
{
    c->m_315 = false;
    slot<void>(c, 0x1d8);
    clearAlternate<0x28dcc05a>(c);
}

// @func 0x0043f660
void sub_043f660(Carry* c) { clearAlternate<0x5b61a893>(c); }

// @func 0x0043f810
void sub_043f810(Carry* c) { clearAlternate<0x8d35b4a5>(c); }

// @func 0x0043e490
void sub_043e490(Carry* c)
{
    Process* p = resolve(c->primary);
    if (!p)
        return;
    slot<void>(c, 0x50);
    save(c->primary, NULL);
    Unk_ProcessHandle handle = {p->m_pHandle, p->field_8c};   // both words read before either store
    c->alternate = handle;
    c->m_289 = c->m_28a = 0;
    slot<void>(field<void*>(c->m_pOwner, 0x1088), 0x298, true);
    c->radius = slot<float>(c, 0x130);
    c->m_c48 = 0;
    if (canLean(p))
        c->m_315 = true;
    else if (field<int32_t>(p, 0x634) >= 0)
        sub_04416c0(c, p, Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, 0x640)));
    else
        StartPickup(c, p);
}

static inline void notifyCarry(Carry* c, Process* p, uint32_t message, uint32_t id, uint32_t event)
{
    Unk_BoxedValue a = {id, 0, 3}, b = {sub_02c3f20(p), 0, 3};
    Unk_BoxedValue d = {field<uint32_t>(c->m_pOwner, 0x27d4), 0, 3}, e = {};
    sub_0777390(&g_1642b90, message, &a, &b, &d, &e);
    sub_04423d0(c, message, p, c->m_pOwner, event);
}

static inline void appendMove(Carry* c, void* storage, void* move, void* finish, void* update)
{
    auto* a = new (storage) Unk_14b9260(move);
    a->m_pFinishCondition = finish;
    a->m_pUpdate = update;
    a->ValidatePointers();
    c->sub_07f4cd0(0, a);
}

// @func 0x0043eb60
void sub_043eb60(Carry* c)
{
    c->sub_07f4e80(0, true);
    c->CreateAction(10);
    void* action = operator new(0x48);
    void* update = operator new(0x80);
    sub_04984d0(update, 0x139e3f66, NULL);
    void* move = operator new(8);
    *(void***)move = vt_014b92d0 + 2;
    appendMove(c, action, move, NULL, update);
    if (Process* p = object(c))
        notifyCarry(c, p, 0x90f6b6a2, slot<uint32_t>(p, 0xd0), 0);
}

static inline bool layerHasState(Carry* c, uint32_t id)
{
    return sub_09cd010(sub_09fad80(sub_07dcc00(c->m_pOwner)), id);
}

// @func 0x0043f400
bool sub_043f400(Carry* c, const BoundFrame* frame, void* info)
{
    bool active = layerHasState(c, field<uint32_t>(info, 4));
    Process* p = object(c);
    c->sub_07f4e80(0, true);
    if (!p || !(active | (sub_0534fe0(c->m_pOwner) == 1.0f)))
        return false;
    c->CreateAction(7);
    auto* first = (Unk_MoveAction*)operator new(0x58);
    sub_0565d80(first, field<uint32_t>(info, 4), frame, p, field<uint32_t>(info, 0), field<float>(info, 0x10));
    c->sub_07f4cd0(0, first);
    c->CreateAction(8);
    auto* second = (Unk_MoveAction*)operator new(0x60);
    sub_0565f50(second, field<uint32_t>(info, 0xc), p, field<uint32_t>(info, 0));
    c->sub_07f4cd0(0, second);
    static const uint32_t messages[] = {0xd6b6503b, 0xcb4965cb, 0xcb4965cb, 0x28dcc05a, 0x04b8c9ac};
    uint32_t index = field<uint32_t>(info, 0) - 1;
    notifyCarry(c, p, 0xdf41d1f7, field<uint32_t>(p, 0xa8), index < 5 ? messages[index] : 0xf19e22dc);
    return true;
}

// @func 0x0043f9c0
bool sub_043f9c0(Carry* c, const BoundFrame* frame)
{
    static uint32_t id = 0x3d07bc5d;
    bool active = layerHasState(c, id);
    if (!object(c) || !(active | (sub_0534fe0(c->m_pOwner) == 1.0f)))
        return false;
    c->CreateAction(9);
    void* move = operator new(0x10);
    *(void***)move = vt_014b9048 + 2;
    field<bool>(move, 8) = field<bool>(move, 9) = true;
    void* action = operator new(0x48);
    auto* update = new Unk_14b8d98(id, frame, 0.4f, 0.4f, 0, false, false);
    appendMove(c, action, move, new Unk_14b8cd8(id), update);
    return true;
}

// @func 0x004439d0
void sub_04439d0(Unk_PlayerStateBase* state)
{
    auto* p = (Character*)state->m_pOwner;
    void* probe = slot<void*>(controller(p), 0x1c8);
    field<Unk_ThrowArc>(state, 0x30).sub_050d6f0();
    Process* obj = object(controller(p));
    bool a = sub_0a7f1e0(p, 0xbc9990a7) && obj && (field<uint8_t>(obj, 0x51a) & 1);
    bool b = sub_0a7f1e0(p, 0xa4e760f7);
    bool d = sub_0a7f1e0(p, 0x5ec9a3e7) && obj && (field<uint8_t>(obj, 0x519) & 0x10);
    bool e = sub_0a7f1e0(p, 0x6a3a8c4c) && obj && (field<uint8_t>(obj, 0x519) & 0x10);
    bool active = slot<bool>(controller(p), 0x158);
    if (!a && !b && !d && !e && !active)
        slot<void>(controller(p), 0x50);
    field<uint32_t>(p, 0x22a8) = field<uint32_t>(p, 0x22bc);
    sub_0563920(probe);
    sub_04fe470(state);
}



// @func 0x004444a0
void sub_04444a0(Unk_PlayerStateBase* state, Character* player, const Vec* v, float dt)
{
    void* action = operator new(0x400);
    sub_04fcef0(action);
    *(void***)action = vt_014b51c8 + 2;
    memset((uint8_t*)action + 0x3e0, 0, 25);
    field<void*>(state, 0x18) = action;
    Vec value = *v;
    sub_04fcf80(action, player, &value, dt);
}

// @func 0x00444530
void sub_0444530(Unk_PlayerStateBase* state)
{
    auto* player = (Character*)state->m_pOwner;
    Process* p = object(controller(player));
    uint32_t type[6];
    if (!p || !canLean(p) || !slot<bool>(controller(player), 0x1a8, type))
        return;
    if (type[0] - 1 >= 3 && type[0] != 5)
        return;
    uint32_t screen = field<uint32_t>(player, 0x27d4);
    Unk_HudInteractRecord r;
    r.m_icon = type[0] == 5 ? 0x74db82ed : 0x96c93cd7;
    r.field_18 = field<int32_t>(g_156a480, 0xa0);
    r.m_avail = 1;
    r.field_20 = r.field_24 = r.field_28 = r.field_2c = r.field_2d = 0;
    memset(&r.field_90, 0, 0x24);
    sub_0611210(g_15ff120 + screen * 0x5f0, &r);
}

// [I] Ring of downward casts to constrain movement at a placement point.
// @func 0x004446c0
void sub_04446c0(void* probe, const Vec* origin)
{
    auto* job = &field<Unk_CastJob>(probe, 0x10);
    auto& count = field<uint32_t>(probe, 0xe0);
    if (sub_0935fa0(job))
        sub_0935fc0(job);
    sub_0935c70(job, count, 1, 3, 7, NULL, 0);
    float h = field<float>(probe, 0xe4);
    for (uint32_t i = 0; i < count; ++i) {
        float angle = (6.28318530718f / (int)count) * (int)i;
        float x = cosf(angle), z = sinf(angle);
        __m128 d = _mm_add_ps(_mm_setr_ps(x, 0, z, 0), _mm_setr_ps(0, h, 0, h));
        Vec from(_mm_add_ps(origin->m, _mm_mul_ps(d, _mm_set1_ps(field<float>(probe, 0xe8)))));
        Vec to(_mm_add_ps(from.m, _mm_setr_ps(0, -1, 0, 0)));
        sub_0935fd0(job, i, &from, &to);
    }
    Unk_ProcessHandle ignore = {};
    sub_0936160(job, 0x10001a, 0, &ignore);
    sub_0935e50(job, "", 0, "", 0);
}

// @func 0x00444840
void sub_0444840(void* probe, uint32_t* blocked)
{
    auto* job = &field<Unk_CastJob>(probe, 0x10);
    auto& count = field<uint32_t>(probe, 0xe0);
    if (!sub_0935fa0(job))
        return;
    sub_0927f80(job);
    for (uint32_t i = 0; i < count; ++i) {
        bool hit = sub_0936800(job, i, 0) && !(sub_0936970(job, i, 0) & 0x400000);
        sub_04b28e0(i, count);
        blocked[i] = !hit;
    }
    sub_0935fc0(job);
}

// @func 0x00444920
Vec sub_0444920(void* action)
{
    Vec motion = sub_04fd9f0(action);
    __m128 n = UnkV_Dot3P(motion.m, motion.m);   // Q14: swapped-pair add order
    if (_mm_cvtss_f32(n) > 0.01f) {
        Vec dir(UnkV_NormalizeOr(motion.m, n, _mm_setzero_ps()));
        if (field<bool>(action, 0x3e0))
            return Vec(_mm_setzero_ps());
        float angle = GetAngleRadFromVec(dir);
        _FSin(angle, 1);
        _FSin(angle, 0);
        for (unsigned i = 0; i < 24; ++i)
            if (field<bool>(action, 0x3e1 + i) && fabsf(sub_04b28e0(i, 24) - angle) < 0.7853981634f)
                return Vec(_mm_setzero_ps());
    }
    return motion;
}

// @func 0x00444ab0
void sub_0444ab0(void* action, Character* player)
{
    Locator camera = sub_074a020(field<int32_t>(player, 0x27d4));
    const auto& q = camera.m_rot;
    const float* v = (const float*)&q;
    float xz = v[0] * v[2] + v[3] * v[1];
    float xy = v[0] * v[0] + v[1] * v[1];
    __m128 forward = _mm_setr_ps(xz + xz, 0, 1.0f - (xy + xy), 0);
    field<Vec>(action, 0x320).m = UnkV_NormalizeOr(forward, UnkV_Dot3(forward, forward), _mm_setr_ps(0, 0, 1, 0));
}



static inline void* makeMove()
{
    void* move = operator new(0x10);
    *(void***)move = vt_014b9048 + 2;
    field<bool>(move, 8) = field<bool>(move, 9) = true;
    return move;
}

static inline Unk_14b9260* customMove(void* mem, void* move, void* finish, void* update, void** table)
{
    auto* a = new (mem) Unk_14b9260(move);
    a->m_pFinishCondition = finish;
    a->m_pUpdate = update;
    a->ValidatePointers();
    *(void***)a = table + 2;
    return a;
}

static inline RigidBody* pickupBinding(Character* owner, Process* p)
{
    auto* body = owner->sub_07cdf20();
    auto* candidate = slot<RigidBody*>(p, 0x388);
    return candidate && body == candidate ? ((NdLocatableObject*)p)->sub_07cdf20() : body;
}

// @func 0x004416c0
void sub_04416c0(Carry* c, Process* p, Process* target)
{
    c->m_290 = field<uint32_t>(field<void*>(c->m_pOwner, 0xb0), 0x10);
    auto* body = pickupBinding(c->m_pOwner, target);
    BoundFrame frame(c->m_pOwner->m_boundFrame);
    Locator loc = ((NdLocatableObject*)target)->m_boundFrame.GetLocatorWs();
    __m128 d = _mm_sub_ps(loc.m_pos.m, c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m);
    Vec dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps()));
    frame.sub_0a7c0a0(sub_0c6e230(dir, Vec(_mm_setr_ps(0, 1, 0, 0)), true));
    frame.sub_0a7c150(Unk_Binding(body));
    c->sub_07f4e80(0, true);
    c->CreateAction(0);
    void* action = operator new(0x48);
    uint32_t id = field<uint32_t>(p, 0x650);
    auto* update = new Unk_14b8d98(0x747b95c7, &frame, 0.2f, 0.2f, 0, false, false);
    void* move = makeMove();
    void* finish = operator new(0x18);
    *(void***)finish = vt_014b4e30 + 2;
    field<uint32_t>(finish, 8) = field<uint32_t>(finish, 12) = 0;
    field<uint32_t>(finish, 16) = id;
    c->sub_07f4cd0(0, customMove(action, move, finish, update, vt_014b4dc0));
    c->CreateAction(0);
    action = operator new(0x48);
    void* second = operator new(0x80);
    sub_04984d0(second, 0x0af8f8a2, &frame);
    appendMove(c, action, makeMove(), NULL, second);
}

// @func 0x00441a20
void StartPickup(Carry* c, Process* p)
{
    BoundFrame frame;
    uint32_t type = 0, pickupSid, pickupEndSid;
    if (canLean(p)) {
        uint32_t a = 0, b = 0, d = 0, e = 0, f = 0;
        Locator first(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1)), second = first;
        slot<void>(c, 0x1b8, p, c->m_pOwner, 0, &a, &type, &b, &d, &e, &f, &first, &second);
        pickupSid = b;
        pickupEndSid = d;
        frame.SetLocatorWs(first);
        field<uint32_t>(p, 0xd38) = f;
        field<uint32_t>(p, 0xd48) = type;
    } else {
        Locator loc = c->m_pOwner->m_boundFrame.GetLocatorWs();
        frame = sub_02c3620(p, &loc);
        Locator pickup = frame.GetLocatorWs();
        float y = field<float>(&pickup, 4);
        Locator player = c->m_pOwner->m_boundFrame.GetLocatorWs();
        pickupSid = y - field<float>(&player, 4) > 0.4f ? 0x8874e4f0 : 0xb6e1e2ce;
        pickupEndSid = 0x9a694962;
    }
    c->sub_07f4e80(0, true);
    uint32_t state = sub_09cd890(sub_09fad80(sub_07dcc00(c->m_pOwner)));
    if (state == 0xbdc82519 || state == 0x54ebec0d || state == 0x791174b5)
        return;
    sub_04a0d50(c->m_pOwner, false);
    frame.sub_0a7c150(Unk_Binding(pickupBinding(c->m_pOwner, p)));
    c->CreateAction(1);
    RECON_ASSERT(pickupSid, "pickupSid != INVALID_STRING_ID", CARRY_FILE, "StartPickup", 0x3fb);
    void* mem = operator new(0x48);
    auto* update = new Unk_14b8d98(pickupSid, &frame, 0.7f, 0.7f, 0, false, false);
    void* move = makeMove();
    c->sub_07f4cd0(0, customMove(mem, move, new Unk_14b8cd8(pickupSid), update, vt_014b4e58));
    RECON_ASSERT(pickupEndSid, "pickupEndSid != INVALID_STRING_ID", CARRY_FILE, "StartPickup", 0x3ff);
    c->CreateAction(2);
    mem = operator new(0x50);
    uint32_t id = field<uint32_t>(p, 0xa8);
    bool lean = canLean(p);
    move = new Unk_14b93d0;
    void* finish = operator new(0x20);
    sub_0497ae0(finish, pickupEndSid, 0.6f);
    auto* action = customMove(mem, move, finish, NULL, vt_014b4ec8);
    field<uint32_t>(action, 0x48) = id;
    field<bool>(action, 0x4c) = lean;
    c->sub_07f4cd0(0, action);
    auto* interact = slot<NdInteractControl*>(p, 0x1e8);
    RECON_ASSERT(interact, "pInteractCtrl", CARRY_FILE, "StartPickup", 0x407);
    sub_07ad600(interact, p, c->m_pOwner, false);
    static const uint32_t events[] = {0xabaa7da9, 0x58c60cb2, 0xd43eba3f, 0xd43eba3f, 0xd43eba3f, 0xd43eba3f, 0x9d99a207};
    uint32_t event = type - 1 < 7 ? events[type - 1] : 0xf19e22dc;
    notifyCarry(c, p, 0xbe62ad4c, slot<uint32_t>(p, 0xd0), event);
}



static inline void messagePickup(const Unk_ProcessHandle& sender, Process* p)
{
    Unk_ProcessHandle target;
    save(target, p);
    Unk_BoxedValue ret, a = {}, b = {}, d = {}, e = {};
    sub_0a71ca0(&ret, sender.m_pRec, sender.m_id, 0x60389c5e, target.m_pRec, target.m_id, &a, &b, &d, &e);
}

// @func 0x00442170
void UpdatePreAnim(void* action, Character* player)
{
    bool wasDone = (field<uint32_t>(action, 0x18) | 1) == 3;
    sub_049a3e0(action, player);
    if (wasDone || (field<uint32_t>(action, 0x18) | 1) != 3)
        return;
    Process* p = object(controller(player));
    auto* interact = slot<NdInteractControl*>(p, 0x1e8);
    RECON_ASSERT(interact, "pInteractCtrl", CARRY_FILE, "UpdatePreAnim", 0x107);
    sub_07ad600(interact, p, player, false);
    Unk_ProcessHandle sender;
    save(sender, player);
    messagePickup(sender, p);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    sub_07be5c0(pad, 0xcace5954);
    sub_07be5c0(pad, 0x73409198);
    Process* target = field<Unk_ProcessHandle>(p, 0x640).m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(target);
    if (g_177157d)
        RecordProcessAccess(target, "", 0, "");
    __builtin_ia32_lfence();
    target->field_46 = 1;
    __builtin_ia32_sfence();
    sub_041df00(player, field<uint32_t>(target, 0xa8), -1);
}

static inline void addFact(FactDictionary& facts, uint32_t key, uint32_t id)
{
    FactEntry entry(key, Unk_BoxedValue{id, 0, 3});
    sub_0007480(&facts, &entry);
}

// @func 0x004423d0
void sub_04423d0(Carry*, uint32_t message, Process* p, Character* player, uint32_t event)
{
    FactEntry entries[16];
    FactDictionary facts = {entries, 16, 0};
    addFact(facts, 0x1d50437f, sub_02c3f20(p));
    addFact(facts, 0xb1df4a73, field<uint32_t>(p, 0xa8));
    addFact(facts, 0xade6e1f5, event ? event : 0xf19e22dc);
    addFact(facts, 0xb01c028e, player ? field<uint32_t>(player, 0xa8) : 0);
    sub_0016fc0(g_1565d90, message, &facts, &g_16207d0, NULL);
}

// @func 0x004427b0
void StartForceCarryLadderPlank(Carry* c, Process* p)
{
    // The last four outputs sit in 8-byte slots with only their low word cleared.
    struct OutWord { uint32_t value; uint32_t unk; };   // UNRESOLVED: the high word is never written here
    uint32_t a = 0, type = 0;
    OutWord b, d, e, f;
    b.value = 0;
    d.value = 0;
    e.value = 0;
    f.value = 0;
    Locator first(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1)), second = first;
    slot<void>(c, 0x1b8, p, c->m_pOwner, 0, &a, &type, &b, &d, &e, &f, &first, &second);
    field<uint32_t>(p, 0xd38) = f.value;
    field<uint32_t>(p, 0xd48) = type;
    auto* interact = slot<NdInteractControl*>(p, 0x1e8);
    RECON_ASSERT(interact, "pInteractCtrl", CARRY_FILE, "StartForceCarryLadderPlank", 0x445);
    sub_07ad600(interact, p, c->m_pOwner, false);
    Unk_ProcessHandle sender;
    save(sender, c->m_pOwner);
    messagePickup(sender, object(c));
    c->m_28a = true;
    notifyCarry(c, p, 0xbe62ad4c, slot<uint32_t>(p, 0xd0), 0);
}



// @func 0x0043dcb0
void sub_043dcb0(Carry* c, Process* p)
{
    Character* player = c->m_pOwner;
    if (field<int16_t>(p, 0x520) >= 0)
        slot<void>(c, 0x38, p, false);
    auto& moves = field<Unk_ScriptedMoveSlot>(player, 0x28d0);
    moves.sub_0520330();
    BoundFrame frame;
    if (canLean(p)) {
        frame = slot<BoundFrame>(c, 0x1b0, p);
        slot<void>(field<void*>(player, 0x1088), 0x68, -1, true);
        slot<void>(field<void*>(player, 0x1100), 0x58, 0.2f);
    } else {
        frame = ((NdLocatableObject*)p)->m_boundFrame;
        Locator loc = frame.GetLocatorWs();
        __m128 d = _mm_sub_ps(loc.m_pos.m, player->m_boundFrame.GetLocatorWs().m_pos.m);
        d = _mm_blend_ps(d, _mm_setzero_ps(), 10);
        Vec dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps()));
        frame.sub_0a7c0a0(sub_0c6e230(dir, Vec(_mm_setr_ps(0, 1, 0, 0)), true));
    }
    bool special = field<int16_t>(p, 0x520) < 0;
    if (field<uint8_t>(p, 0x522) & 1) {
        Locator loc = field<Locator>(p, 0xdc0);
        frame.SetLocatorWs(loc);
    }
    bool skip = false;
    if (field<uint8_t>(p, 0x51a) & 2) {
        Vec pos = player->m_boundFrame.GetLocatorWs().m_pos, target;
        if (sub_02c2610(p, &target, &pos)) {
            Vec now = player->m_boundFrame.GetLocatorWs().m_pos, copy = target;
            sub_02c8300(p, &now, &copy, &skip);
        }
    }
    auto* move = (Unk_ScriptedMoveBase*)operator new(0x70);
    auto* ownerFrame = &c->m_pOwner->m_boundFrame;
    Locator goal = frame.GetLocatorWs();
    *(void***)move = vt_014b4d58 + 2;
    field<uint32_t>(move, 0x60) = 0;
    field<Process*>(move, 8) = p;
    field<Locator>(move, 0x10) = goal;
    field<bool>(move, 0x30) = false;
    field<Locator>(move, 0x40) = ownerFrame->GetLocatorWs();
    field<uint32_t>(move, 0x60) = field<uint32_t>(field<void*>(GetContextProcess(), 0xb0), 0x10);
    field<bool>(move, 0x31) = special;
    field<float>(move, 0x64) = 1.5f;
    moves.sub_05203c0();
    if (!sub_0441480(move, player) && !skip) {
        moves.SetMove(move);
        slot<void>(player, 0x9e8);
    } else {
        slot<void>(move, 0x48, player);
        moves.sub_0520390();
    }
}

// @func 0x0043e6c0
void sub_043e6c0(Carry* c)
{
    float dt = GetProcessDeltaTime(), x = dt * 4.0f;
    float decay = 1.0f / (1.0f + x + x * (0.48f * x) + x * (x * (0.235f * x)));
    float& velocity = field<float>(c, 0xc48);
    float delta = c->radius - c->desiredRadius;
    float t = dt * (velocity + delta * 4.0f);
    velocity = decay * (velocity - t * 4.0f);
    c->radius = c->desiredRadius + decay * (delta + t);
    field<float>(c->m_pOwner, 0x22a8) = c->radius;
    auto* action = c->sub_07f4f20(0, false);
    Process* p = resolve(c->alternate);
    uint32_t state = sub_09cd890(sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c));
    if (!c->m_28a) {
        switch (state) {
        case 0x587f1c28: case 0x7d44c7fe: case 0x58d0ef08:
        case 0x8874e4f0: case 0x8e190545: case 0x0af63349:
        case 0x46c21b77: case 0x9a694962: case 0xd36a6780:
            Unk_ProcessHandle owner;
            save(owner, c->m_pOwner);
            messagePickup(owner, object(c));
            c->m_28a = true;
            break;
        }
    }
    if (action && p && (action->m_id == 6 || (action->m_id == 5 && (action->m_state | 1) == 3))) {
        auto* motion = (Unk_476f30*)c->motion;
        Vec value = sub_04772f0(motion);
        Unk_ProcessHandle target;
        save(target, p);
        Unk_BoxedValue ret, a = {1, 0, 1}, b = {0, 0, 13}, d = {0, 0, 11}, e = {};
        motion->sub_0477110();
        sub_0becb40((void**)&b.m_value, motion);
        sub_0becb40((void**)&d.m_value, &value);
        sub_0a71ca0(&ret, NULL, 0, 0x150dcb2e, target.m_pRec, target.m_id, &a, &b, &d, &e);
        save(c->alternate, NULL);
    } else if (c->m_315) {
        void* ctrl = field<void*>(c->m_pOwner, 0x1088);
        if (!ctrl || slot<int>(ctrl, 0x90) != -1)
            return;
        if (Process* pending = resolve(c->alternate)) {
            if (c->lean)
                StartForceCarryLadderPlank(c, pending);
            else
                StartPickup(c, pending);
            c->m_315 = false;
        }
    }
}



// @func 0x00440650
void sub_0440650(Carry* c, const BoundFrame* frame, const Unk_PlacementInfo* info)
{
    notify(0xa98ccb9b);
    switch (info->type) {
    case 1: notify(0xefc6c08c); break;
    case 2: case 3: notify(0x90dcbae4); break;
    case 4: notify(0xb9b26b52); break;
    case 5: notify(0x16804f1a); break;
    }
    *(BoundFrame*)c->frame = *frame;
    *(Unk_PlacementInfo*)c->data_300 = *info;
}

static inline bool awayFromOrigin(const Locator& loc)
{
    __m128 d = _mm_sub_ps(_mm_setzero_ps(), loc.m_pos.m);
    return _mm_cvtss_f32(UnkV_Dot3(d, d)) > 0.01f;
}

// @func 0x00442ac0
void MoveToWallPlacement(Unk_ScriptedMoveBase* move, Character* player, BoundFrame frame, const Unk_PlacementInfo* info)
{
    *(void***)move = vt_014b5018 + 2;
    auto* bound = new ((uint8_t*)move + 0x30) BoundFrame(frame);
    field<Unk_PlacementInfo>(move, 0xb0) = *info;
    RECON_ASSERT(info->type, "m_info.m_type != DC::kLadderPlankPlacementTypeInvalid", CARRY_FILE, "MoveToWallPlacement", 0x7e);
    Locator ref = frame.GetLocatorWs();
    sub_04f3f70(player, &ref, info->animId, &field<Locator>(move, 0x10));
    auto& anim = field<Locator>(move, 0x90);
    anim = bound->GetLocatorWs();
    RECON_ASSERT(awayFromOrigin(frame.GetLocatorWs()), "DistSqr(placeAp.GetTranslation(), kOrigin) > 0.01f", CARRY_FILE, "MoveToWallPlacement", 0x84);
    RECON_ASSERT(awayFromOrigin(anim), "DistSqr(m_animLoc.GetTranslation(), kOrigin) > 0.01f", CARRY_FILE, "MoveToWallPlacement", 0x85);
    Unk_BoxedValue a = {0, 0, 13}, b = {}, d = {}, e = {};
    sub_0becb40((void**)&a.m_value, bound);
    sub_0777390(&g_1642b90, 0x019f1cc6, &a, &b, &d, &e);
}

// @func 0x004409b0
void sub_04409b0(Carry* c, const BoundFrame* frame, uint32_t type)
{
    Character* player = c->m_pOwner;
    const auto* info = (const Unk_PlacementInfo*)sub_04b19f0(type);
    auto& moves = field<Unk_ScriptedMoveSlot>(player, 0x28d0);
    moves.sub_0520330();
    auto* move = (Unk_ScriptedMoveBase*)operator new(0xd0);
    MoveToWallPlacement(move, player, *frame, info);
    moves.sub_05203c0();
    slot<void>(c, 0x150, true);
    if (slot<bool>(move, 0x20, player)) {
        slot<void>(move, 0x48, player);
        moves.sub_0520390();
    } else {
        moves.SetMove(move);
        slot<void>(player, 0x9e8);
    }
}

static inline __m128 forwardAxis(const Vec& q)
{
    const float* v = (const float*)&q;
    float xz = v[0] * v[2] + v[3] * v[1];
    float yz = v[1] * v[2] - v[3] * v[0];
    float xy = v[0] * v[0] + v[1] * v[1];
    return _mm_setr_ps(xz + xz, yz + yz, 1.0f - (xy + xy), yz + yz);
}

// @func 0x00440c20
bool sub_0440c20(Carry* c, uint32_t* type)
{
    if (!object(c))
        return false;
    auto* probe = slot<uint16_t*>(c, 0x1c0);
    if (!(*probe & 0x80))
        return false;
    Vec up = sub_07f9960((uint8_t*)c->m_pOwner + 0x1e30);
    if (!g_15f5110[0x2ce] || !(_mm_cvtss_f32(UnkV_Splat1(up.m)) > 0.95f))
        return false;
    bool limited = g_15f5110[0x2cc] && !g_15f5110[0x2cd];
    if ((!(*probe & 1) || limited) && !(*probe & 12)) {
        if ((*probe & 0x1d) != 0x10 || !g_15f5110[0x2cf] || limited)
            return false;
    }
    if (slot<bool>(c, 0x198)) {
        Vec dir = slot<Vec>(c, 0x1a0);
        BoundFrame frame = sub_0565ba0(probe);
        __m128 axis = forwardAxis(frame.GetLocatorWs().m_rot);
        if (fabsf(_mm_cvtss_f32(UnkV_Dot3(axis, dir.m))) < 0.85f)
            return false;
    }
    bool ok = sub_0565bf0(probe, type);
    sub_0565b60(probe);
    return ok && *type != 0;
}

// @func 0x00440e30
BoundFrame sub_0440e30(Carry* c, Process* p)
{
    // The last four outputs sit in 8-byte slots with only their low word cleared.
    struct OutWord { uint32_t value; uint32_t unk; };   // UNRESOLVED: the high word is never written here
    uint32_t a = 0, type = 0;
    OutWord b, d, e, f;
    b.value = 0;
    d.value = 0;
    e.value = 0;
    f.value = 0;
    Locator first(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1)), second = first;
    slot<void>(c, 0x1b8, p, c->m_pOwner, 0, &a, &type, &b, &d, &e, &f, &first, &second);
    BoundFrame frame(second, Unk_Binding());
    if (g_15f5110[0x280]) {
        char buf[128];
        sub_01316e0(buf, "MoveTo");
    }
    return frame;
}



// @func 0x00441290
void sub_0441290(Carry* c)
{
    auto* player = c->m_pOwner;
    if (!sub_0a750e0(&field<int32_t>(slot<void*>(c, 0x1c0), 0x1f0)))
        return;
    uint32_t type[6];
    bool available = slot<bool>(c, 0x1a8, type);
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
    const char* name = "carry-move-tells-default";
    if (available) {
        if (type[0] == 2 || type[0] == 3 || type[0] == 5)
            name = "carry-move-tells-gap";
        else if (type[0] == 1)
            name = "carry-move-tells-wall";
        else
            return;
    }
    overlays->sub_09ee180(sub_04b0050(name), false);
    if (c->m_28c != available) {
        c->m_28c = available;
        slot<void>(field<void*>(player, 0x1190), 0xa0);
        slot<void>(c, 0x138, available ? 0.75f : slot<float>(c, 0x130));
    }
}

// @func 0x004431e0
uint32_t sub_04431e0(Carry*, Process* p, const Locator* player, uint32_t kind, uint32_t joint)
{
    if (kind == 3)
        return 1;
    if (kind == 2)
        return 2;
    if (!joint)
        return 6;
    float height = _mm_cvtss_f32(UnkV_Splat1(player->m_pos.m));
    float length = sub_02ce080(p);
    Locator loc = sub_02c23a0(p, joint);
    const float* q = (const float*)&loc.m_rot;
    __m128 axis = _mm_setr_ps(2 * (q[0]*q[1] - q[3]*q[2]), 1 - 2 * (q[0]*q[0] + q[2]*q[2]),
                              2 * (q[1]*q[2] + q[3]*q[0]), 0);
    float d = _mm_cvtss_f32(UnkV_Dot3(_mm_sub_ps(loc.m_pos.m, player->m_pos.m), axis));
    uint32_t type = d > 0 ? 3 : d > length / -3.0f ? 4 : d < length * -2.0f / 3.0f ? 5 : 6;
    BoundFrame ref = sub_02ce440(p, player, kind, joint);
    if (_mm_cvtss_f32(UnkV_Splat1(ref.GetLocatorWs().m_pos.m)) - height > 0.4f) {
        Locator a(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1)), b = a;
        bool first = sub_02ce850(p, &a);
        bool second = sub_02ce8a0(p, &b);
        if (first && second && fabsf(field<float>(&a, 4) - field<float>(&b, 4)) < 0.2f)
            type = 7;
    }
    return type;
}

// @func 0x00440f40
bool sub_0440f40(Carry* c, Process* p, Character* player, bool checkType,
                 uint32_t* outKind, uint32_t* outType, uint32_t* pickup, uint32_t* end,
                 uint32_t* anim, uint32_t* outJoint, Locator* outRef, Locator* outMove)
{
    Locator loc = player->m_boundFrame.GetLocatorWs();
    uint32_t kind = 0, joint = 0, extra = 0;
    if (!sub_02cd8a0(p, &loc, &kind, &joint, &extra))
        return false;
    uint32_t type = sub_04431e0(c, p, &loc, kind, joint);
    if (g_15f5110[0x2d0] && checkType && (type | 2) != 6)
        return false;
    const auto* info = (const uint32_t*)sub_04b19a0(type);
    uint32_t a = info[1], b = info[2], id = info[3];
    BoundFrame frame = sub_02ce440(p, &loc, kind, joint);
    Locator ref = frame.GetLocatorWs();
    Locator move(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    if (field<uint8_t>(p, 0x522) & 1) {
        move = field<Locator>(p, 0xdc0);
    } else {
        Character* owner = c->m_pOwner;
        Locator current = owner->m_boundFrame.GetLocatorWs();
        if (!sub_09dcbd0(sub_07dcc00(owner), id, &ref, &move, false, 0))
            return false;
        __m128 delta = _mm_blend_ps(_mm_sub_ps(move.m_pos.m, current.m_pos.m), _mm_setzero_ps(), 10);
        Vec dir(UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), forwardAxis(current.m_rot)));
        move.m_rot = sub_0c6e0b0(dir);
    }
    *outKind = kind;
    *outType = type;
    *pickup = a;
    *end = b;
    *anim = id;
    *outJoint = joint;
    *outRef = ref;
    *outMove = move;
    return true;
}



// @func 0x0043ecd0
bool ThrowObject(Carry* c, bool flag)
{
    bool active = layerHasState(c, 0xeb7a491a);
    Process* p = object(c);
    if (!p || !(active | (sub_0534fe0(c->m_pOwner) == 1.0f)))
        return false;
    RECON_ASSERT(!canLean(p), "!pCarriedObject->CanBeLeaned() && \"You are not supposed to throw a ladder or plank!\"",
                 CARRY_FILE, "ThrowObject", 0x46c);
    float threshold = ((const float*)LookupPointer(0x9f863ed1))[1];
    Vec target = sub_0510f10(field<void*>(c->m_pOwner, 0x1090));
    Locator loc(target.m, _mm_setr_ps(0, 0, 0, 1));
    BoundFrame ref(loc, c->m_pOwner->sub_07cdf80());
    __m128 d = _mm_sub_ps(c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m, target.m);
    float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    alignas(16) uint8_t tmp[0x120];
    sub_0476f90(tmp, &ref, distance > threshold);
    auto* motion = (Unk_476f30*)c->motion;
    field<BoundFrame>(motion, 0) = field<BoundFrame>(tmp, 0);
    field<BoundFrame>(motion, 0x60) = field<BoundFrame>(tmp, 0x60);
    memcpy(c->motion + 0xc0, tmp + 0xc0, 0x32);
    c->motion[0x110] = tmp[0x110];
    memcpy(c->motion + 0x100, tmp + 0x100, 0x10);
    field<uint32_t>(motion, 0x114) = field<uint32_t>(tmp, 0x114);
    c->m_270 = flag;
    motion->sub_0477110();

    Locator dest = field<BoundFrame>(motion, 0).GetLocatorWs();
    d = _mm_sub_ps(dest.m_pos.m, c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m);
    d = _mm_blend_ps(d, _mm_setzero_ps(), 10);
    Vec dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), forwardAxis(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot)));
    c->CreateAction(5);
    BoundFrame frame(c->m_pOwner->m_boundFrame);
    frame.sub_0a7c0a0(sub_0c6e0b0(dir));
    void* action = operator new(0x48);
    auto* update = new Unk_14b8d98(0xeb7a491a, &frame, 0.2f, 0.2f, 0, false, false);
    *(void***)update = vt_014b9218 + 2;
    void* move = operator new(0x18);
    sub_0499d40(move);
    *(void***)move = vt_014bd8a0 + 2;
    field<Unk_476f30*>(move, 0x10) = motion;
    c->sub_07f4cd0(0, customMove(action, move, new Unk_14b8cd8(0xeb7a491a), update, vt_014b4f38));
    c->CreateAction(6);
    action = operator new(0x48);
    move = operator new(0x10);
    sub_0499d40(move);
    void* finish = operator new(0x20);
    sub_0497ae0(finish, 0x6a08d7f8, 0.6f);
    c->sub_07f4cd0(0, customMove(action, move, finish, NULL, vt_014b4fa8));
    notifyCarry(c, p, 0x92f8fdb7, field<uint32_t>(p, 0xa8), 0);
    return true;
}



static inline void placeMove(Carry* c, Character* player, BoundFrame& frame, const Unk_PlacementInfo* info, bool immediate)
{
    auto& moves = field<Unk_ScriptedMoveSlot>(player, 0x28d0);
    moves.sub_0520330();
    auto* move = (Unk_ScriptedMoveBase*)operator new(0xd0);
    MoveToWallPlacement(move, player, frame, info);
    moves.sub_05203c0();
    slot<void>(c, 0x150, true);
    if (immediate || slot<bool>(move, 0x20, player)) {
        slot<void>(move, 0x48, player);
        moves.sub_0520390();
    } else {
        moves.SetMove(move);
        slot<void>(player, 0x9e8);
    }
}

// @func 0x0043fbc0
bool sub_043fbc0(Carry* c)
{
    Character* player = c->m_pOwner;
    Process* p = object(c);
    void* probe = slot<void*>(c, 0x1c0);
    Unk_PlacementInfo info;
    if (slot<bool>(c, 0x1a8, &info) && info.type) {
        BoundFrame frame = sub_0565ba0(probe);
        if (slot<bool>(c, 0x188)) {
            frame = slot<BoundFrame>(c, 0x190);
            alignas(16) uint8_t tmp[sizeof(BoundFrame)];
            auto fn = (void (*)(Carry*, Process*, BoundFrame*))(*(void***)c)[0x178 / 8];
            sub_0a7b8e0((BoundFrame*)tmp);
            fn(c, NULL, (BoundFrame*)tmp);
        }
        placeMove(c, player, frame, &info, false);
        return true;
    }
    if (!p || !canLean(p)) {
        slot<void>(c, 0x1d8);
        slot<void>(c, 0x78);
        return false;
    }
    if (slot<bool>(p, 0x3e0))
        sub_04f5690(g_0015eed78, 0x071adab0, player, field<uint32_t>(p, 0xa8), 0, 0);
    else if (slot<bool>(p, 0x3e8))
        sub_04f5690(g_0015eed78, 0xa17fba5b, player, field<uint32_t>(p, 0xa8), 0, 0);
    Vec up = sub_07f9960((uint8_t*)c->m_pOwner + 0x1e30);
    if (g_15f5110[0x2ce] && _mm_cvtss_f32(UnkV_Splat1(up.m)) > 0.95f &&
        (field<uint16_t>(probe, 0) & 0x120) == 0x20) {
        const auto* forced = (const Unk_PlacementInfo*)sub_04b19f0(4);
        slot<void>(c, 0x1d8);
        BoundFrame frame(field<BoundFrame>(probe, 0xd0));
        placeMove(c, player, frame, forced, true);
    } else {
        Locator loc = player->m_boundFrame.GetLocatorWs();
        BoundFrame frame(loc, Unk_Binding());
        slot<void>(c, 0xc8, &frame);
    }
    return true;
}

// @func 0x00440130
void sub_0440130(Carry* c, Process* p, NdLocatableObject* target)
{
    save(c->other, target);
    BoundFrame frame;
    frame = target->m_boundFrame;
    Locator loc = target->m_boundFrame.GetLocatorWs();
    __m128 d = _mm_sub_ps(loc.m_pos.m, c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m);
    Vec dir(UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps()));
    frame.sub_0a7c0a0(sub_0c6e230(dir, Vec(_mm_setr_ps(0, 1, 0, 0)), true));
    frame.sub_0a7c000(Vec(_mm_add_ps(frame.GetLocatorWs().m_pos.m, _mm_setr_ps(0, 0.5f, 0, 0.5f))));
    c->sub_07f4e80(0, true);
    c->CreateAction(3);
    void* action = operator new(0x48);
    uint32_t id = field<uint32_t>(p, 0x654);
    auto* update = new Unk_14b8d98(0x03704ed0, &frame, 0.2f, 0.2f, 0, false, false);
    void* move = makeMove();
    void* finish = operator new(0x18);
    *(void***)finish = vt_014b4e30 + 2;
    field<uint32_t>(finish, 8) = field<uint32_t>(finish, 12) = 0;
    field<uint32_t>(finish, 16) = id;
    c->sub_07f4cd0(0, customMove(action, move, finish, update, vt_014b5080));
    c->CreateAction(3);
    action = operator new(0x48);
    void* second = operator new(0x80);
    sub_04984d0(second, 0x0af8f8a2, &frame);
    appendMove(c, action, makeMove(), NULL, second);
}



// @func 0x00443480
void sub_0443480(Unk_PlayerStateBase* state, Unk_Event* event)
{
    auto* player = (Character*)state->m_pOwner;
    switch (event->m_message) {
    case 0xc292ed41:
        field<bool>(state, 0x27) = true;
        break;
    case 0xf10e517b: {
        if (slot<bool>(controller(player), 0xa8) || slot<bool>(controller(player), 0xd0))
            return;
        Process* sender = Unk_ProcessFromHandle(event->m_senderRec, event->m_senderPid);
        if (!sender)
            return;
        if (Process* current = object(controller(player)))
            slot<void>(controller(player), 0x100, current, sender);
        else if (g_15dee08[0x32])
            sub_041d5e0(player, field<uint32_t>(sender, 0xa8));
        break;
    }
    case 0x858ce930:
    case 0xd3bad2a4: {
        auto& value = event->m_numParams > 0 ? event->m_params[0] : g_17697c0;
        Locator loc = *(Locator*)value.m_value;
        BoundFrame frame(loc, Unk_Binding());
        slot<void>(controller(player), 0x168, &frame, event->m_message == 0x858ce930 ? 2 : 1);
        break;
    }
    case 0xb7e56b68:
    case 0x686c98b7: {
        auto& arg = event->m_numParams > 0 ? event->m_params[0] : g_17697c0;
        auto& value = event->m_numParams > 1 ? event->m_params[1] : g_17697c0;
        uint8_t flag = (uint8_t)arg.m_value;
        auto* loc = (Locator*)value.m_value;
        if (event->m_message == 0xb7e56b68) {
            Vec dir(forwardAxis(loc->m_rot));
            slot<void>(controller(player), 0x180, flag, &dir);
        } else {
            Locator copy = *loc;
            BoundFrame frame(copy, Unk_Binding());
            slot<void>(controller(player), 0x178, flag, &frame);
        }
        break;
    }
    default:
        state->Unk_PlayerStateBase::OnEvent(event);
    }
}

static inline void updatePlacementMotion(void* action, Character* player)
{
    Vec motion = sub_04fd9f0(action);
    Vec pos = player->m_boundFrame.GetLocatorWs().m_pos;
    Unk_CatmullRom* splines[32];
    uint32_t count = sub_07827b0(&g_1643670, pos, splines, 32, 0x1eee8a7f, 0, 1.0f);
    bool approaching = false;
    for (uint32_t i = 0; i < count; ++i) {
        auto* spline = splines[i];
        float splineParam=sub_0787b80(spline, &pos, -1, NULL);
        auto param = sub_0786e20(spline,splineParam);
        Vec nearest = sub_0786340(spline, param.m_segment, param.m_t);
        __m128 d = _mm_sub_ps(nearest.m, pos.m);
        __m128 delta = _mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), motion.m);
        __m128 next = _mm_add_ps(pos.m, _mm_mul_ps(delta, _mm_set1_ps(0.5f)));
        __m128 future = _mm_sub_ps(nearest.m, next);
        if (_mm_cvtss_f32(UnkV_Dot3(d, d)) > _mm_cvtss_f32(UnkV_Dot3(future, future))) {
            approaching = true;
            break;
        }
    }
    field<bool>(action, 0x3e0) = approaching;
    memset((uint8_t*)action + 0x3e1, 0, 24);
    __m128 offset = _mm_blend_ps(field<Vec>(player, 0x1ea0).m, _mm_set1_ps(1), 8);
    Vec origin(_mm_add_ps(offset, player->m_boundFrame.GetLocatorWs().m_pos.m));
    if (slot<bool>(player, 0x880) || slot<bool>(player, 0x888))
        return;
    alignas(32) uint8_t probe[0xf0];
    field<void**>(probe, 0) = vt_014b51b0 + 2;
    auto* job = &field<Unk_CastJob>(probe, 0x10);
    sub_0935bc0(job);
    field<uint32_t>(probe, 0xe0) = 24;
    field<float>(probe, 0xe4) = 0.5f;
    field<float>(probe, 0xe8) = 0.8f;
    sub_04446c0(probe, &origin);
    uint32_t blocked[24] = {};
    sub_0444840(probe, blocked);
    for (int i = 0; i < 24; ++i)
        if (blocked[i])
            field<bool>(action, 0x3e1 + i) = true;
    field<void**>(probe, 0) = vt_014b51b0 + 2;
    sub_0927c10(job);
}

// @func 0x00443b00
void sub_0443b00(Unk_PlayerStateBase* state)
{
    auto* player = (Character*)state->m_pOwner;
    Process* p = object(controller(player));
    field<bool>(&g_160f960, 0x80) = false;
    slot<void>(controller(player), 0x70);
    void* probe = slot<void*>(controller(player), 0x1c8);
    sub_04a62c0(player);
    bool busy = slot<bool>(controller(player), 0xf0);
    bool first = slot<bool>(controller(player), 0xf8);
    bool second = slot<bool>(controller(player), 0x108);
    bool active = slot<bool>(controller(player), 0x88);
    bool locked = field<bool>(player, 0x106c);
    slot<bool>(controller(player), 0xa8);
    bool pending = slot<bool>(controller(player), 0xd0);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    auto& retry = field<bool>(state, 0x25);
    auto& ready = field<bool>(state, 0x26);
    auto& requested = field<bool>(state, 0x27);
    if (!busy && !pending) {
        sub_0565ad0(probe, player, p);
        slot<void>(controller(player), 0x1d0, p);
        if ((!active && !retry && ready && !locked && !first && !second &&
             sub_07be4e0(pad, 0x10eae94d, false)) || requested) {
            auto* owner = (Character*)state->m_pOwner;
            field<uint32_t>(owner, 0x102c) = field<uint32_t>(field<void*>(owner, 0xb0), 0x10);
            if (!slot<bool>(controller(owner), 0xd8))
                sub_04b1590(owner);
            sub_054ca70(state);
            requested = false;
        } else {
            sub_0444530(state);
            if (p && canLean(p))
                updatePlacementMotion(field<void*>(state, 0x18), player);
        }
    }
    if (slot<bool>(controller(player), 0x68) || slot<bool>(controller(player), 0x160))
        return sub_054ca70(state);
    if (!p) {
        sub_04b1590(player);
        return sub_054ca70(state);
    }
    auto& flags = field<uint16_t>(p, 0x518);
    auto& arc = field<Unk_ThrowArc>(state, 0x30);
    if ((flags & 0x800) && !active) {
        if (!(flags & 0x8000) && sub_07be4e0(pad, 0x187bb094, false)) {
            void* ctrl = field<void*>(player, 0x1170);
            auto fn = (bool (*)(void*, Vec*, uint32_t, bool, float))(*(void***)ctrl)[6];
            Vec dir(forwardAxis(player->m_boundFrame.GetLocatorWs().m_rot));
            if (fn(ctrl, &dir, slot<uint32_t>(controller(player), 0xe8), true, 1.0f)) {
                slot<void>(player, 0xa90);
                return sub_054ca70(state);
            }
        }
        if (flags & 0x100) {
            if (((flags & 0x8000) && sub_07be4e0(pad, 0x187bb094, false)) || retry) {
                if (slot<bool>(controller(player), 0x80, false)) {
                    retry = false;
                    return sub_054ca70(state);
                }
                retry = true;
                arc.sub_050d6f0();
            }
        } else if (sub_07be4e0(pad, 0xd11e5c06, false)) {
            if (slot<bool>(controller(player), 0x80, field<bool>(&g_160f960, 0x80))) {
                retry = false;
                return sub_054ca70(state);
            }
        } else if (sub_07be4e0(pad, 0xe83a8507, false)) {
            BoundFrame frame;
            void* settings = Unk_ScriptPointerGet(&field<Unk_ScriptPointer>(p, 0x680));
            arc.sub_050dac0(player, true, 0xf1e93ec7, field<const Unk_ThrowArcFx*>(settings, 0x80), true, &frame);
        } else {
            arc.sub_050d6f0();
        }
    }
    if (!active && (flags & 0x100) && sub_07be4e0(pad, 0xe83a8507, false) &&
        slot<bool>(field<void*>(player, 0x1088), 0xb8)) {
        slot<void>(field<void*>(player, 0x1088), 0x298, true);
        slot<void>(player, 0xa20);
        return sub_054ca70(state);
    }
    if (!ready)
        ready = !sub_07be4e0(pad, 0xcace5954, false);
    sub_04fe670(state);
    sub_0a7de90(player);
}
