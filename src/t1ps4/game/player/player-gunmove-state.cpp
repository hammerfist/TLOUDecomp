// t1ps4/src/game/player/player-gunmove-state.cpp (TU 474, 0x4866e0..0x489f85, 68 functions).
// Path from the assert at 0x488040. State names from the registration calls at 0x489e90.
// Class layouts and virtual slot names inferred from the four factory vtables.
#include "unk/player-gunmove-state.h"
#include "unk/assert.h"

namespace {
template<class T> T& at(void* p, size_t offset) { return *(T*)((U8*)p + offset); }
template<class R, class... A> R slot(void* p, size_t offset, A... args)
{
    return at<R(*)(void*, A...)>(at<void*>(p, 0), offset)(p, args...);
}
Unk_PlayerMoveMode* moveMode(void* p) { return (Unk_PlayerMoveMode*)((U8*)p + 0x2528); }
bool input(Character* p, U32 id) { return sub_07be4e0((Unk_PlayerJoypad*)((U8*)p + 0x1cb0), id, false); }
}
U64 g_15e17b8;
Unk_StateRecord g_15e17c0, g_15e17e0, g_15e1800, g_15e1820;

// @func 0x00486c20
Unk_ProcessStateObj* Unk_GunMove::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_GunMove;
    state->m_pRecord = record;
    return state;
}

// @func 0x00486c80
bool sub_0486c80(Process* p) { return sub_0a802a0(p, &g_15e17c0); }

// @func 0x00486e10 sym=_ZN11Unk_GunMoveD1Ev
// @func 0x00486e40 sym=_ZN11Unk_GunMoveD0Ev
Unk_GunMove::~Unk_GunMove() { arc.sub_050d630(); }

// @func 0x00486c90
Unk_ProcessStateObj* Unk_GunMoveCarry::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_GunMoveCarry;
    state->m_pRecord = record;
    return state;
}

// @func 0x00486d00
bool sub_0486d00(Process* p) { return sub_0a802a0(p, &g_15e17e0); }

// @func 0x00488d30 sym=_ZN16Unk_GunMoveCarryD1Ev
// @func 0x00488d60 sym=_ZN16Unk_GunMoveCarryD0Ev
Unk_GunMoveCarry::~Unk_GunMoveCarry() {}

// @func 0x00486d10
Unk_ProcessStateObj* Unk_GunMoveGrappleNpc::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_GunMoveGrappleNpc;
    state->m_pRecord = record;
    return state;
}

// @func 0x00486d80
bool sub_0486d80(Process* p) { return sub_0a802a0(p, &g_15e1800); }

// @func 0x004891a0 sym=_ZN21Unk_GunMoveGrappleNpcD1Ev
// @func 0x004891d0 sym=_ZN21Unk_GunMoveGrappleNpcD0Ev
Unk_GunMoveGrappleNpc::~Unk_GunMoveGrappleNpc() {}

// @func 0x00486d90
Unk_ProcessStateObj* Unk_BowMove::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_BowMove;
    state->m_pRecord = record;
    return state;
}

// @func 0x00486e00
bool sub_0486e00(Process* p) { return sub_0a802a0(p, &g_15e1820); }

// @func 0x00489600 sym=_ZN11Unk_BowMoveD1Ev
// @func 0x00489630 sym=_ZN11Unk_BowMoveD0Ev
Unk_BowMove::~Unk_BowMove() {}

// @func 0x00489e90
void sub_0489e90()
{
    g_15e17b8 = 0x4000000;
    sub_001b9a0(&g_15e17c0, "Player", "GunMove", Unk_GunMove::StateFactory,
                 StringToStringId("GunMove", true), 6);
    sub_001b9a0(&g_15e17e0, "Player", "GunMoveCarry", Unk_GunMoveCarry::StateFactory,
                 StringToStringId("GunMoveCarry", true), 6);
    sub_001b9a0(&g_15e1800, "Player", "GunMoveGrappleNpc", Unk_GunMoveGrappleNpc::StateFactory,
                 StringToStringId("GunMoveGrappleNpc", true), 6);
    sub_001b9a0(&g_15e1820, "Player", "BowMove", Unk_BowMove::StateFactory,
                 StringToStringId("BowMove", true), 6);
}
static struct Registration474 { Registration474() { sub_0489e90(); } } registration474;

// @func 0x004883a0
bool Unk_GunMove::vf_90() { return true; }

// @func 0x00488830
bool Unk_GunMove::vf_b0() { return true; }

// @func 0x00488940
bool Unk_GunMove::vf_d0() { return true; }

// @func 0x004889d0
bool Unk_GunMove::vf_e8() { return true; }

// @func 0x004889e0
bool Unk_GunMove::vf_f0() { return true; }

// @func 0x004889f0
bool Unk_GunMove::vf_f8() { return true; }

// @func 0x00489170
bool Unk_GunMoveCarry::vf_b0() { return false; }

// @func 0x00489180
bool Unk_GunMoveCarry::vf_e8() { return true; }

// @func 0x00489190
bool Unk_GunMoveCarry::vf_f0() { return false; }

// @func 0x004895a0
bool Unk_GunMoveGrappleNpc::vf_d0() { return false; }

// @func 0x004895d0
bool Unk_GunMoveGrappleNpc::vf_e8() { return true; }

// @func 0x004895e0
bool Unk_GunMoveGrappleNpc::vf_f0() { return false; }

// @func 0x004895f0
bool Unk_GunMoveGrappleNpc::vf_f8() { return false; }

// @func 0x00489e80
bool Unk_BowMove::vf_f8() { return false; }

// @func 0x004894a0 sym=_ZN21Unk_GunMoveGrappleNpc5vf_80Ev
bool sub_04894a0(Unk_GunMoveGrappleNpc*) { return false; }


// @func 0x00486e80
void Unk_GunMove::OnEvent(Unk_Event* ev)
{
    if (ev->m_message != 0xb5e780aa) return Unk_PlayerStateBase::OnEvent(ev);
    __builtin_memcpy(&ev->m_response.m_value, &field_2c, 4);
    ev->m_response.m_type = 6;
}

// @func 0x00488800
void Unk_GunMove::vf_a8()
{
    auto* p = player();
    slot<void>(at<void*>(p, 0x10a8), 0x38);
    sub_04b1590(p);
}

static float moveSpeed(Unk_GunMove* state)
{
    auto* mode = sub_0472b10(moveMode(state->player()));
    float scale = *(const float*)(mode + 0x58);
    return scale * slot<float>(state->player(), 0x1a0);
}

// @func 0x00488840
float Unk_GunMove::vf_b8() { return moveSpeed(this); }

// @func 0x00488880
Unk_Vec4 Unk_GunMove::vf_c0()
{
    auto q = sub_074a020(at<I32>(player(), 0x27d4)).m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
    return axis + axis + _mm_setr_ps(0,0,1,0);
}

// @func 0x00488920
float Unk_GunMove::vf_c8() { return Unk_NetIsNetGame() ? .5f : .3f; }

// @func 0x00488950
Unk_Vec4 Unk_GunMove::vf_d8(const Unk_Vec4& v) { return v; }

// @func 0x00488960
bool Unk_GunMove::vf_e0()
{
    auto* p = player();
    auto* mode = moveMode(p);
    sub_0473060(mode);
    sub_0473160(mode, sub_04b14c0(p), false);
    sub_04740f0(mode, false);
    auto previous = sub_0472b50(mode);
    bool changed = previous != sub_0472860(mode);
    sub_04724c0(mode, sub_0472860(mode));
    return changed;
}

// @func 0x00488a00
void* Unk_GunMove::vf_100()
{
    auto* config = (const Unk_CameraConfig*)g_158a9b0;
    auto* cam = sub_028c7d0(0, &config);
    return cam ? slot<void*>(cam, 0x2a8) : nullptr;
}

// @func 0x00488a40
void sub_0488a40(Unk_GunMove*, Character* p, U32 request)
{
    FactEntry entries[16];
    FactDictionary dict;
    dict.m_entries = entries;
    dict.m_capacity = 16;
    dict.m_count = 0;
    void* item = slot<void*>(p, 0x718);
    U32 id = item ? sub_06c0f30(item) : 0xf114b39d;
    Unk_BoxedValue actor = {p->field_a8,0,3}, object = {id,0,3};
    FactEntry a(0xb01c028e, actor);
    sub_0007480(&dict, &a);
    FactEntry b(0x4a47df3c, object);
    sub_0007480(&dict, &b);
    sub_0016fc0(g_1565d90, request, &dict, &g_16207d0, nullptr);
}

static inline bool weaponIsLong(Character* p)
{
    auto* item = slot<ProcessWeaponBase*>(p, 0x720);
    return item && item->sub_06c14d0();
}
// @func 0x00488c70
void sub_0488c70(Unk_GunMove* state)
{
    auto* p = state->player();
    U32 id = sub_04b0050("crouch-under-none");
    if (sub_0473060(moveMode(p))) {
        if (at<float>(p, 0x28b4) < 1.35f || (at<bool>(p, 0x1850) && weaponIsLong(p)))
            id = sub_04b0050("crouch-under-on");
    }
    auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
    if (!overlays->IsOverlaySet(id)) {
        state->field_28 = 1;
        overlays->sub_09ee180(id, false);
    }
}

// @func 0x00488da0
void Unk_GunMoveCarry::OnEvent(Unk_Event* ev)
{
    if (ev->m_message != 0x235f69ac) return Unk_PlayerStateBase::OnEvent(ev);
    ev->m_response.m_value = slot<bool>(at<void*>(player(), 0x11a0), 0x68);
    ev->m_response.m_type = 1;
}

// @func 0x00488e00
void Unk_GunMoveCarry::Enter()
{
    auto* p = player();
    auto& ctrl = at<void*>(p, 0x1088);
    if (slot<bool>(ctrl, 0xb8)) slot<void>(ctrl, 0xd8, 1);
    else slot<void>(ctrl, 0x68, -1, 1);
    auto* layer = sub_09f9d20(sub_07dcc00(p), 0xdb7487b4);
    if (!layer) layer = (Unk_AnimSimpleLayer*)sub_09f9460(sub_07dcc00(p), 0xdb7487b4, 1, 200);
    if (layer) {
        sub_09c6ed0(layer);
        Unk_AnimSimplePlayParams params;
        params.m_00 = 4;
        params.m_08 = .2f;
        sub_09f5120(layer, 1, .2f, 4);
        sub_09e1050(layer, 0x746c9515, &params);
    }
    Unk_GunMove::Enter();
}

// @func 0x00488f50
void Unk_GunMoveCarry::Exit()
{
    auto* p = player();
    if (!sub_0a7f1e0(p, 0xd5e3b1db)) slot<void>(at<void*>(p, 0x11a0), 0x50);
    slot<void>(at<void*>(p, 0x1098), 0x70);
    if (auto* layer = sub_09f9d20(sub_07dcc00(p), 0xdb7487b4)) sub_09c6e90(layer, .2f, 4);
    Unk_GunMove::Exit();
}

// @func 0x00488fd0
void Unk_GunMoveCarry::Update()
{
    auto* p = player();
    bool cancel = input(p, 0x42f684d3);
    if (!cancel) {
        auto* item = slot<void*>(p, 0x718);
        cancel = (item && sub_06c1510(item)) || !slot<void*>(at<void*>(p, 0x11a0), 0x40);
    }
    if (cancel) sub_04b1590(p);
    else if (!sub_04b0540(p, 1)) return Unk_GunMove::Update();
    sub_054ca70(this);
}

// @func 0x00489060
void Unk_GunMoveCarry::vf_48()
{
    auto* p = player();
    auto& carry = at<void*>(p, 0x11a0);
    if (input(p, 0x187bb094) && slot<bool>(carry, 0x80, 0)) {
        slot<void>(carry, 0x90, 1);
        slot<void>(p, 0xad8);
    }
    if (input(p, 0x34c6c9de)) {
        slot<void>(carry, 0x50);
        slot<void>(p, 0xad8);
    }
}

static void resetTarget474(Character* p)
{
    at<U64>(p, 0x1268) = 0;
    at<U32>(p, 0x1270) = 0;
    at<U8>(p, 0x1278) = g_115ae20.m_value;
    at<I32>(p, 0x127c) = -1;
    at<U8>(p, 0x1260) = 0;
    _mm_storeu_ps((float*)((U8*)p + 0x1288), _mm_setzero_ps());
    slot<void>((U8*)p + 0x1240, 8, p);
}

// @func 0x00489100
void Unk_GunMoveCarry::vf_98() { resetTarget474(player()); }

// @func 0x00489160
void Unk_GunMoveCarry::vf_a8() { slot<void>(player(), 0xad8); }

// @func 0x00489210
void Unk_GunMoveGrappleNpc::OnEvent(Unk_Event* ev)
{
    if (ev->m_message == 0xcf850945) return;
    // The event is not passed on: the slot load is folded into the tail jump, which clang 3.8 does
    // only when the tail call forwards no argument besides the object.
    if (ev->m_message == 0x53ab0a47) return slot<void>(at<void*>(player(), 0x1178), 0xa8);
    Unk_GunMove::OnEvent(ev);
}

// @func 0x00489250
void Unk_GunMoveGrappleNpc::Enter()
{
    // Q14: address taken from the typed pointer, not through moveMode (one add, as compiled).
    Character* p = player();
    auto* mode = (Unk_PlayerMoveMode*)((U8*)p + 0x2528);
    Unk_GunMove::Enter();
    sub_04724c0(mode, 0x015c3e27);
}

// @func 0x00489280
void Unk_GunMoveGrappleNpc::Exit()
{
    auto* p = player();
    if (!sub_0a7f1e0(p, 0xc6766de4)) {
        slot<void>(at<void*>(p, 0x1178), 0xd8);
        slot<void>(at<void*>(p, 0x1178), 0x70);
    }
    Unk_GunMove::Exit();
    at<U32>(p, 0x22a8) = at<U32>(p, 0x22bc);
    at<U32>(p, 0x22a0) = 0;
}

// @func 0x004894b0
void Unk_GunMoveGrappleNpc::vf_a0()
{
    auto* p = player();
    alignas(16) U8 info[0x70];
    sub_02a5cb0(info, 12, &p->m_boundFrame, slot<void*>(p, 0x718));
    // Q14: Read the camera index before setting up the config and blend outputs.
    const U32 cameraIndex = at<U32>(p, 0x27d4);
    void* config = g_158a9b0;
    U64 blend = 0;
    sub_028c780(cameraIndex, &config, 0, &blend, info);
}

// @func 0x00489540
void Unk_GunMoveGrappleNpc::vf_a8() { slot<void>(player(), 0xa98); }

// @func 0x00489550
float Unk_GunMoveGrappleNpc::vf_b8() { return moveSpeed(this); }

// @func 0x00489590
float Unk_GunMoveGrappleNpc::vf_c8() { return 100.f; }

// @func 0x004895b0
bool Unk_GunMoveGrappleNpc::vf_e0()
{
    sub_04724c0(moveMode(player()), 0x015c3e27);
    return false;
}

// @func 0x00489670
void Unk_BowMove::Enter()
{
    auto* p = player();
    Unk_GunMove::Enter();
    sub_051c960(slot<void*>(at<void*>(player(), 0x10a8), 0xb8), p);
}

// @func 0x004896b0
void Unk_BowMove::Exit()
{
    auto* p = player();
    sub_051cb30(slot<void*>(at<void*>(p, 0x10a8), 0xb8), p);
    Unk_GunMove::Exit();
}

// @func 0x004883b0
void Unk_GunMove::vf_98()
{
    Character* p = player();
    bool active = sub_04a4f90(p);
    bool cancel = !active && input(p, 0xe83a8507) && slot<bool>(at<void*>(p, 0x1088), 0x2b8);
    if (g_15f5110[2] || cancel) {
        if (field_3c) {
            slot<void>(at<void*>(p, 0x1090), 0x70);
            field_2c = 0;
            field_30 = at<U32>(sub_0a74fc0(), 16);
        }
        g_15f5110[0x137] = 0;
        field_2c = I32(at<U32>(sub_0a74fc0(), 16) - field_30) / 300.f;
        field_3c = false;
    } else if (!field_3c && active) {
        slot<void>(at<void*>(p, 0x1090), 0x78);
        field_2c = 0;
        field_3c = true;
    }
    if (!field_3c) resetTarget474(p);
}

// @func 0x004892e0
void Unk_GunMoveGrappleNpc::Update()
{
    Character* p = player();
    sub_05bc320(p);
    if (!slot<bool>(at<void*>(p, 0x1178), 0x98)) {
        auto* ctrl = at<void*>(p, 0x1178);
        auto frames = p->vf_b0();
        if (!slot<bool>(ctrl, 0x40, &frames)) {
            auto v = sub_07be3d0((Unk_PlayerJoypad*)((U8*)p + 0x1cb0), 0).m;
            auto q = p->m_boundFrame.GetLocatorWs().m_rot.m;
            float x = q[0], y = q[1], z = q[2], w = q[3];
            __m128 axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
            Unk_Vec4 dir = UnkV_NormalizeOr(v, UnkV_Dot3(v,v), axis + axis + _mm_setr_ps(0,0,1,0));
            if (!slot<bool>(at<void*>(p, 0x1178), 0xa0, &dir)) {
                sub_04a5c90(p, false);
                return Unk_GunMove::Update();
            }
        }
        slot<void>(p, 0xa90);
    }
    sub_054ca70(this);
}

static void transitionSound474(Character* p, bool entering)
{
    if (auto* object = slot<Process*>(at<void*>(p, 0x1088), 0x110)) {
        auto* def = (void*)sub_06bfbf0(object);
        auto* primary = at<void*>(def, 0x78);
        auto* alt = primary ? nullptr : at<void*>(def, 0x80);
        U32 sound = primary ? at<U32>(primary, entering ? 0x50 : 0x54) : alt ? at<U32>(alt, entering ? 0 : 4) : 0;
        if (sound) {
            Unk_ProcessHandle h;
            h.m_pRec = object->m_pHandle;
            h.m_id = object->field_8c;
            alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
            sub_0702e10((Unk_SfxSpawnInfo*)info, sound, h, 0x20, 0, 1);
            Process* sfx = sub_0a80bb0((Unk_SfxSpawnInfo*)info, nullptr);
            at<Unk_ProcessHandleRec*>(p, entering ? 0x1980 : 0x1990) = sfx ? sfx->m_pHandle : nullptr;
            at<U32>(p, entering ? 0x1988 : 0x1998) = sfx ? sfx->field_8c : 0;
        }
    }
}

// @func 0x00487190
void Unk_GunMove::Exit()
{
    Character* p = player();
    slot<void>(at<void*>(p, 0x1098), 0x100);
    sub_0a7f5c0(at<Unk_ProcessHandleRec*>(p, 0x1980), at<U32>(p, 0x1988));
    const Unk_CameraConfig* config = &g_158a780;
    auto* camera = sub_028c7d0(at<I32>(p, 0x27d4), &config);
    if (camera && at<U32>(camera, 0x30) == 0x32b86952) at<float>(camera, 0x208) = 10000.f;
    transitionSound474(p, false);
    slot<void>(at<void*>(p, 0x1090), 0x78);
    resetTarget474(p);
    slot<void>(at<void*>(p, 0x1098), 0x78);
    slot<void>(at<void*>(p, 0x1098), 0xe0);
    g_15f5110[0x6b] = 0;
    slot<void>(at<void*>(p, 0x11b0), 0x98);
    if (sub_0a7f2c0(p) != 0xb34095b0) slot<void>(at<void*>(p, 0x11e0), 0x38);
}

// @func 0x004880b0
void Unk_GunMove::vf_40()
{
    auto* p = player();
    auto* ctrl = at<void*>(p, 0x1088);
    slot<void>(ctrl, 0x108, slot<U32>(ctrl, 0x90));
    auto q = sub_074a020(at<I32>(p, 0x27d4)).m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 axis = _mm_setr_ps(-(y*y+z*z), x*y+w*z, x*z-w*y, x*y+w*z);
    axis = axis + axis + _mm_setr_ps(1,0,0,0);
    const auto* config = (const Unk_CameraConfig*)g_158a9b0;
    auto* cam = sub_028c7d0(at<I32>(p, 0x27d4), &config);
    auto* pad = (Unk_PlayerJoypad*)((U8*)p + 0x1cb0);
    float target = 0;
    if (cam && sub_07be490(pad, 0) > 0) {
        auto v = sub_07be3d0(pad, 0).m;
        I32 side = g_158a9a4[at<U32>(p, 0x27d4)];
        float dot = UnkV_Dot3(axis, v)[0];
        if (side == 1 && dot > 0) target = float(slot<float>(cam, 0x2a0) * -0.15);
        if (side == 0 && dot < 0) target = float(slot<float>(cam, 0x2a0) * 0.15);
    }
    target = target > -.15f ? target : -.15f;
    if (target > .15f) target = .15f;
    float dt = GetProcessDeltaTime(), t = dt * 10.f;
    float decay = 1.f / (1.f + t + t*(t*.48f) + t*(t*(t*.235f)));
    float delta = field_34 - target;
    float step = dt * (field_38 + 10.f * delta);
    field_38 = decay * (field_38 - 10.f * step);
    field_34 = target + decay * (delta + step);
    Unk_Vec4 offset = axis * _mm_set1_ps(field_34);
    sub_09f7830(&at<Unk_AnimDataSub28>(sub_07dea90(p), 0x28), 0, &offset);
    auto* joints = &at<Unk_AnimDataSub28>(sub_07dea90(p), 0x28);
    auto loc = p->m_boundFrame.GetLocatorWs();
    sub_09f7310(joints, &loc, 0);
}

// @func 0x00488520
void Unk_GunMove::vf_a0()
{
    auto* p = player();
    U32 old = slot<U32>(at<void*>(p, 0x1088), 0x2a8);
    bool side = g_158a9a4[at<U32>(p, 0x27d4)] != 1;
    auto* item = slot<void*>(at<void*>(player(), 0x1088), 0x110);
    if (item && sub_06c11b0(item) == 5)
        slot<void>(at<void*>(p, 0x1088), 0x290, side);
    else if (!field_3e || I32(at<U32>(sub_0a74fc0(), 16) - field_30) / 300.f > .3f)
        slot<void>(at<void*>(p, 0x1088), 0x298, side);
    slot<void>(at<void*>(p, 0x10a8), 0x40, g_158a9a4[at<U32>(p, 0x27d4)] == 1);
    if (old != slot<U32>(at<void*>(p, 0x1088), 0x2a8)) {
        Unk_ProcessHandle h;
        h.m_pRec = player()->m_pHandle;
        h.m_id = player()->field_8c;
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_0702e10((Unk_SfxSpawnInfo*)info, 0x7fbd2001, h, 0, 0x4f62cd9d, 2);
        sub_0a80bb0((Unk_SfxSpawnInfo*)info, nullptr);
    }
    void* config = g_158ad80;
    if (sub_04a56a0(p) && slot<bool>(at<void*>(p, 0x1088), 0x2c0))
        config = (void*)g_1512d48;
    if (field_3c) config = &g_158a270;
    U32 mode = 0;
    if (sub_0473060(moveMode(player()))) {
        auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(player()), 0x48);
        mode = 23 + overlays->IsOverlaySet(sub_04b0050("crouch-under-on"));
    }
    alignas(16) U8 info[0x70];
    sub_02a5cb0(info, mode, &player()->m_boundFrame, slot<void*>(player(), 0x718));
    U32 id = sub_09cd890(sub_09fad80(sub_07dcc00(player())));
    bool blend = id == 0xd24e0572 || id == 0xe4ed7cd5;
    if (blend || id == 0x5c0ed202 || id == 0xa6415b44 || id == 0xd09ce775) {
        uint64_t params = blend ? (uint64_t(2)<<32) | 900 : 0;
        sub_028c780(at<U32>(player(), 0x27d4), &config, 0, &params, info);
    }
    auto* ctx = (const Unk_CameraConfig*)g_158a9b0;
    if (auto* cam = sub_028c7d0(at<I32>(p, 0x27d4), &ctx))
        slot<void>(cam, 0x320, slot<bool>(at<void*>(p, 0x10a8), 0xc0));
}

// @func 0x00486ea0
void Unk_GunMove::Enter()
{
    arc.sub_050d6f0();
    auto* p = player();
    slot<void>(at<void*>(p, 0x1170), 0x270, 0);
    auto* task = sub_0832af0(sub_0834f10(&g_164a780_obj), 0x4b0857f8);
    if (sub_0837ad0(task) || (sub_0837a60(task) &&
            I32(at<U32>(g_1524a70.field_18, 0x58) - at<U32>(task, 0x6c))/300.f > 45.f))
        sub_0841560((Unk_NdMessageManager*)g_15ffd10, 0x85d883);
    sub_04866e0(p);
    alignas(16) U8 out[16];
    field_3e = slot<bool>(at<void*>(p, 0x1190), 0x78, out);
    if (!field_3e)
        slot<void>(at<void*>(p, 0x1088), 0x298, g_158a9a4[at<U32>(p, 0x27d4)] != 1);
    slot<void>(at<void*>(p, 0x10a8), 0x40, g_158a9a4[at<U32>(p, 0x27d4)] == 1);
    slot<void>(at<void*>(p, 0x10a8), 0x30);
    slot<void>(at<void*>(p, 0x10b0), 0x98, .2f);
    slot<void>(at<void*>(p, 0x1100), 0x58, .2f);
    if (!sub_04a4f90(p) && slot<void*>(p, 0x718)) {
        g_15f5110[0x6b] = 0;
        field_3c = false;
        slot<void>(at<void*>(p, 0x1090), 0x70);
        field_30 = at<U32>(sub_0a74fc0(), 16);
    } else {
        g_15f5110[0x6b] = 1;
        field_3c = true;
    }
    field_3d = false;
    field_28 = 1;
    field_2c = 0;
    sub_0a7f5c0(at<Unk_ProcessHandleRec*>(p, 0x1990), at<U32>(p, 0x1998));
    transitionSound474(p, true);
    field_34 = field_38 = 0;
    sub_04724c0(moveMode(p), sub_0472ec0(moveMode(p)));
    slot<void>(at<void*>(p, 0x1088), 0x60, 1);
    sub_0488a40(this, p, 0x8da8ef98);
    slot<void>(at<void*>(p, 0x11b0), 0x98);
    slot<void>(at<void*>(p, 0x1098), 0xe0);
}

// @func 0x004866e0
void sub_04866e0(Character* p)
{
    if (g_15f5110[0x253]) return;
    alignas(32) U8 storage[0xd0];
    auto* job = (Unk_CastJob*)storage;
    sub_0936f00(job);
    auto q = sub_074a020(at<I32>(p, 0x27d4)).m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
    auto forward = axis + axis + _mm_setr_ps(0,0,1,0);
    q = sub_074a020(at<I32>(p, 0x27d4)).m_rot.m;
    x = q[0]; y = q[1]; z = q[2]; w = q[3];
    axis = _mm_setr_ps(-(y*y+z*z), x*y+w*z, x*z-w*y, x*y+w*z);
    auto left = _mm_setzero_ps() - (axis + axis + _mm_setr_ps(1,0,0,0));
    auto center = p->m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,1.4f,0,1.4f);
    Unk_CastProbe90 probes[4] = {}, hits[4] = {};
    for (int i = 0; i < 4; ++i) {
        probes[i].field_30 = hits[i].field_30 = -1.f;
        probes[i].m_radius = .1f;
    }
    for (int i = 0; i < 4; i += 2) {
        auto offset = left * _mm_set1_ps(i == 0 ? .5f : -.5f);
        probes[i].m_start.m = center;
        probes[i].m_dir.m = offset;
        auto origin = center + offset;
        probes[i+1].m_start.m = origin;
        probes[i+1].m_dir.m = (forward + forward + origin) - origin;
    }
    sub_0929d40("", 0, "");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x1000da;
    sub_092a4f0(job, probes, 4, &filter, 0, 1);
    sub_092a5c0(job, hits, 4);
    auto clearance = [](float t) { return t >= 0 ? .5f * t : .5f; };
    auto& side = g_158a9a4[at<U32>(p, 0x27d4)];
    side = clearance(hits[2].field_30) > clearance(hits[0].field_30) ||
           clearance(hits[3].field_30) > clearance(hits[1].field_30);
    if (!g_15f5110[0x252]) side = 0;
    sub_0927c10(job);
}

static __m128 actorForward474(Character* p)
{
    auto q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
    return axis + axis + _mm_setr_ps(0,0,1,0);
}

static void probe474(Character* p, Unk_PlayerJoypad* pad)
{
    if (sub_07be490(pad, 0) > 0) {
        Unk_Vec4 origin = p->m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,1,0,1);
        auto forward = actorForward474(p);
        Unk_Vec4 delta = forward + forward;
        alignas(16) float radius[4] = {.25f,.25f,.25f,.25f};
        sub_04aea40(p, &origin, &delta, radius);
    }
    sub_04ae100(p);
}

static void height474(Unk_GunMove* state, Character* p)
{
    auto* collision = (Unk_NdPlayerCollision*)((U8*)p + 0x1e30);
    if (sub_07f9950(collision))
        at<float>(p, 0x1070) = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    float base = at<float>(p, 0x1070);
    float y = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    if (!sub_07f9950(collision) && base - y > state->vf_c8()) sub_04a9c70(p);
}

static float motion474(Unk_GunMove* state, Character* p, Unk_PlayerJoypad* pad, bool bow)
{
    float magnitude = sub_07be490(pad, 0);
    auto stick = sub_07be3d0(pad, 0).m;
    auto scaled = _mm_set1_ps(magnitude) * stick;
    if (!bow) {
        sub_07bec40(p, 6);
        at<U16>(p, 0x1018) = 0x100;
        slot<void>(at<void*>(p, 0x10a8), 0x78);
    }
    scaled = scaled * _mm_set1_ps(state->vf_b8());
    float damping = slot<float>(at<void*>(p, 0x3e8), 0x148);
    Unk_Vec4 motion = stick * UnkV_Dot3(stick, scaled - scaled * _mm_set1_ps(damping));
    auto flat = _mm_blend_ps(_mm_setzero_ps(), state->vf_c0().m, 13);
    Unk_Vec4 facing = UnkV_NormalizeOr(flat, UnkV_Dot3(flat,flat), _mm_setr_ps(0,0,1,0));
    if (bow) slot<void>(at<void*>(p, 0x10a8), 0x78);
    slot<void>(at<void*>(p, 0x10a8), 0x58, &facing);
    slot<void>(at<void*>(p, 0x10a8), 0x50, &motion);
    return magnitude;
}

static void finishMotion474(Unk_GunMove* state, Character* p, float magnitude)
{
    slot<void>(at<void*>(p, 0x10a8), 0x70, state->field_28);
    slot<void>(at<void*>(p, 0x10a8), 0x68);
    slot<void>(at<void*>(p, 0x1190), 0x40, magnitude > 0);
}

static bool fall474(Character* p, Unk_PlayerJoypad* pad)
{
    auto direction = sub_07be3d0(pad, 0);
    if (!sub_04b0e60(p, direction, sub_07be490(pad, 0))) return false;
    RECON_ASSERT_FAIL("false", "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-gunmove-state.cpp",
                          "CheckForFallToDeath", "", 940);
    return true;
}

// @func 0x004896f0
void Unk_BowMove::Update()
{
    auto* p = player();
    auto* pad = (Unk_PlayerJoypad*)((U8*)p + 0x1cb0);
    if (sub_0a7de90(p)) return sub_054ca70(this);
    probe474(p, pad);
    if (sub_04a5c90_result(p, true)) {
        vf_a8();
    } else if (sub_04ad700(p)) {
        slot<void>(p, 0xa90);
    } else {
        height474(this, p);
        if (!sub_04a56a0(p) && !sub_04a5690(p)) {
            vf_a8();
            return sub_054ca70(this);
        }
        auto* item = slot<void*>(p, 0x718);
        if (item && sub_06c11b0(item) != 13) {
            slot<void>(p, 0xa18);
            return sub_054ca70(this);
        }
        if ((slot<bool>(at<void*>(p, 0x1138), 0xc8, 3.402823466e38f) || g_15f5110[0xd0]) && !g_15f5110[2]) {
            sub_04b0b80(p);
            return sub_054ca70(this);
        }
        auto* data = vf_100();
        float a = data ? at<float>(data, 0x58) : 0;
        float b = data ? at<float>(data, 0x5c) : 0;
        uint64_t out = 0;
        // The original also passes the transformed vector and out in RDX/RCX.
        // TU 527's implementation consumes only the controller and player.
        vf_d8(sub_0510ec0(at<void*>(p, 0x1090), &out));
        if (!sub_051cdf0(slot<void*>(at<void*>(player(), 0x10a8), 0xb8), p)) {
            vf_a8();
            return sub_054ca70(this);
        }
        if (!sub_04a56a0(p) && sub_04a5690(p) && slot<void*>(p, 0x718)) {
            U32 screen = at<U32>(p, 0x27d4);
            auto* def = sub_06c1070(slot<void*>(p, 0x718));
            sub_029c350(screen, def, true, false, 1.f, 1.f, slot<float>(at<void*>(p, 0x1098), 0xd8));
        }
        auto pos = slot<Unk_PlayerAimResult>(at<void*>(p, 0x1090), 0xb8, 0u).point;
        auto* ctrl = at<void*>(p, 0x1090);
        Unk_Vec4 forward = actorForward474(p);
        slot<void>(ctrl, 0x60, &pos, &forward, 1, 0, a, b, 60.f, 60.f);
        field_28 = vf_e0();
        finishMotion474(this, p, motion474(this, p, pad, true));
        sub_07bec40(p, 6);
        at<U16>(p, 0x1018) = 0x100;
        sub_0488c70(this);
        vf_a0();
        field_28 = 0;
        fall474(p, pad);
    }
    sub_054ca70(this);
}

static void target474(Unk_GunMove* state, Character* p, ProcessWeaponBase* item, bool special)
{
    uint64_t out = 0;
    auto target = state->vf_d8(sub_0510ec0(at<void*>(p, 0x1090), &out));
    auto* data = state->vf_100();
    float a = data ? at<float>(data, 0x58) : 0;
    float b = data ? at<float>(data, 0x5c) : 0;
    auto* ctrl = at<void*>(p, 0x1090);
    auto point = state->vf_d8(sub_0510f10(ctrl));
    if (state->field_3c) {
        at<U64>(p, 0x1268) = 0;
        at<U32>(p, 0x1270) = 0;
        at<U8>(p, 0x1278) = g_115ae20.m_value;
        at<I32>(p, 0x127c) = -1;
        _mm_storeu_ps((float*)((U8*)p + 0x1288), _mm_setzero_ps());
        _mm_storeu_ps((float*)((U8*)p + 0x1250), point.m);
        at<U8>(p, 0x1260) = 0;
        slot<void>((U8*)p + 0x1240, 0, p, &point);
        ctrl = at<void*>(p, 0x1090);
        Unk_Vec4 axis = actorForward474(p);
        slot<void>(ctrl, 0x68, &axis, 1, state->field_3c, 0.f, 0.f, 60.f, 60.f);
    } else {
        Unk_Vec4 axis = actorForward474(p);
        slot<void>(ctrl, 0x60, &point, &axis, 1, state->field_3c, a, b, 60.f, 60.f);
    }
    if (special || state->field_3c) return;
    if (!slot<bool>(at<void*>(p, 0x1098), 0x110) && !slot<bool>(at<void*>(p, 0x1098), 0x60)) return;
    ctrl = at<void*>(p, 0x1090);
    Unk_Vec4 axis = actorForward474(p);
    slot<void>(ctrl, 0x68, &axis, 1, false, a, b, 60.f, 60.f);
    slot<void>(at<void*>(p, 0x1098), 0x50, &target, out, 0, 1.f);
    slot<void>(at<void*>(p, 0x1098), 0x70);
    slot<void>(at<void*>(p, 0x1178), 0x68);
    if (item && sub_06c0f30(item) == 0x2be27d25) sub_04f6120(g_0015eed78, 0x640cffa5);
}

// @func 0x00487360
void Unk_GunMove::Update()
{
    auto* p = player();
    if (sub_0a7de90(p)) return sub_054ca70(this);
    auto* pad = (Unk_PlayerJoypad*)((U8*)p + 0x1cb0);
    probe474(p, pad);
    sub_09fa7a0(sub_07dcc00(p));
    field_28 = vf_e0();
    auto* collision = (Unk_NdPlayerCollision*)((U8*)p + 0x1e30);
    if (sub_07f9950(collision))
        at<float>(p, 0x1070) = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    if (sub_07be490(pad, 0) > 0) {
        auto* ctrl = at<void*>(p, 0x1150);
        auto v = sub_07be3d0(pad, 0);
        if (slot<bool>(ctrl, 0x30, &v)) {
            slot<void>(p, 0xa80);
            return sub_054ca70(this);
        }
    }
    bool camera = !sub_04a56a0(p) && sub_04a5690(p);
    if (!camera) camera = sub_04a56a0(p) && !slot<bool>(at<void*>(p, 0x1088), 0x2c0);
    if (camera && slot<void*>(p, 0x718)) {
        U32 screen = at<U32>(p, 0x27d4);
        auto* def = sub_06c1070(slot<void*>(p, 0x718));
        sub_029c350(screen, def, true, false, 1.f, 1.f, slot<float>(at<void*>(p, 0x1098), 0xd8));
    }
    bool previous = field_3c;
    vf_98();
    field_28 |= previous != field_3c;
    g_15f5110[0x6b] = field_3c;
    if (field_3c && (sub_04a12f0(p) == 1 || sub_04a12f0(p) == 4)) sub_04df440(p, 0.f);
    sub_0488c70(this);
    vf_a0();
    if (vf_d0() && (sub_04a5c90_result(p, true) ||
                    (vf_b0() && slot<bool>(at<void*>(p, 0x1088), 0x260, true)))) {
        U32 id = sub_09cd890(sub_09fa100(sub_07dcc00(p), 0x7339d08c));
        auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
        Unk_AnimFadeParams fade;
        fade.m_a0 = 0;
        fade.m_a4 = fade.m_a8 = .3f;
        fade.m_c8 = 1;
        fade.m_hasApRef = fade.m_c9_9 = 0;
        sub_09cd0d0(layer, id, &fade);
    }
    g_15f5110[0x137] = 0;
    if (vf_e8()) {
        if (sub_04b0540(p, 0)) return sub_054ca70(this);
        if (sub_04ad700(p)) {
            slot<void>(p, 0xa90);
            return sub_054ca70(this);
        }
    }
    float magnitude = motion474(this, p, pad, false);
    p->m_boundFrame.GetLocatorWs();
    if (!sub_07f9950(collision)) sub_04a9c70(p);
    bool active = sub_04a56a0(p) || sub_04a5690(p);
    auto* item = slot<ProcessWeaponBase*>(p, 0x718);
    if (item && sub_06c11b0(item) == 13) {
        slot<void>(p, 0xa28);
        return sub_054ca70(this);
    }
    bool special = item && item->sub_06c14d0();
    if (!special) slot<void>(at<void*>(p, 0x11b0), 0x98);
    else if (!slot<bool>(at<void*>(p, 0x1088), 0x318) && slot<bool>(at<void*>(p, 0x11b0), 0x48))
        return sub_054ca70(this);
    target474(this, p, item, special);
    if (sub_0439a60(p)) return;
    if (!active) {
        vf_a8();
        return sub_054ca70(this);
    }
    if (vf_f0() && input(p, 0x187bb094)) slot<void>(at<void*>(p, 0x10a8), 0x90);
    if ((slot<bool>(at<void*>(p, 0x1138), 0xc8, 3.402823466e38f) || g_15f5110[0xd0]) && !g_15f5110[2]) {
        sub_04b0b80(p);
        return sub_054ca70(this);
    }
    finishMotion474(this, p, magnitude);
    auto* config = (const Unk_CameraConfig*)g_158a9b0;
    auto* cam = sub_028c7d0(at<I32>(p, 0x27d4), &config);
    if (cam && slot<float>(cam, 0x1f8) == 1.f && !field_3d) {
        field_3d = true;
        sub_0488a40(this, p, 0xb927872e);
    }
    bool fall = fall474(p, pad);
    sub_054ca70(this);
    if (!fall) field_28 = 0;
}
