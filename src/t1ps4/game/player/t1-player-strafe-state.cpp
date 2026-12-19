// t1ps4/src/game/player/t1-player-strafe-state.cpp (TU 520, 0x4fcef0..0x50d554, 185 functions in image).
// Unique .cpp path string. Reconstruction by player7. State names and priorities
// come from the TU initializer. [I] Callback prototypes and flag interpretations.
// UNRESOLVED: unused virtual parameters and result types of indirect tail jumps.
// Empty callbacks are single-return functions in the image.
#include "unk/player-strafe-state.h"
#include "unk/script.h"

using player_carry::field;
using player_carry::slot;
using Vec = Unk_Vec4;
static inline uint8_t* at(void* p, size_t offset) { return (uint8_t*)p + offset; }

uint32_t g_15f3c68;
Unk_StateRecord g_15f3c70, g_15f3d00;
Unk_FsmStateDesc g_15f3c98, g_15f3cb0, g_15f3cc8, g_15f3ce0;
bool sub_04fdd60(Unk_AnimStateInstance*, Unk_AnimStateLayer*, void*);
static inline void relocate(char*& ptr, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = ptr;
    if (q < (char*)hi && q >= (char*)lo && q)
        ptr = q + delta;
}

// @func 0x004fcef0
void sub_04fcef0(void* self)
{
    *(void***)self = vt_014bbfb8 + 2;
    sub_05355a0(at(self, 0x10));
    field<void**>(self, 0x10) = vt_014bc0d0 + 2;
    new (at(self, 0x330)) BoundFrame;
    field<uint32_t>(self, 0x394) = 0;
    field<bool>(self, 0x3a0) = false;
    const Vec forward(_mm_setr_ps(0, 0, 1, 0));
    field<Vec>(self, 0x3b0) = forward;
    field<bool>(self, 0x3c0) = false;
    field<Vec>(self, 0x3d0) = forward;
    field<Vec>(self, 0x320) = forward;
    field<uint32_t>(self, 0x398) = 0;
}

// @func 0x004fcf80
void sub_04fcf80(void* self, Character* player, const Vec* dir, float speed)
{
    field<bool>(self, 0x399) = false;
    field<uint32_t>(self, 0x394) = 0;
    field<bool>(self, 0x398) = false;
    Vec initial = *dir;
    sub_0537430(at(self, 0x10), player, initial, speed);
    // The slot is loaded before the vector argument is copied (call through a register).
    const auto apply = reinterpret_cast<void (*)(void*, Character*, Vec*, float)>(
        (*static_cast<void***>(self))[0x40 / 8]);
    const float weight = field<float>(self, 0x90);
    Vec result = field<Vec>(self, 0x80);
    apply(self, player, &result, weight);
    field<bool>(self, 0x390) = true;
    field<BoundFrame>(self, 0x330) = field<BoundFrame>(player, 0xd0);
}

// [V] Forward basis used by the directional stick and camera paths. Both
// the duplicate Y lane and the horizontal mask are visible at 0x4fd66d.
static inline __m128 strafeForward(__m128 q)
{
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 xzWY = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yzWX = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 xxYY = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat1(square));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWY, _mm_sub_ps(_mm_setzero_ps(), xxYY)), yzWX);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
}

static inline __m128 horizontal(__m128 v, __m128 fallback)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), fallback);
}

static inline Vec worldPosition(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

static inline Vec cameraRotation(Character* player)
{
    return sub_074a020(field<I32>(player, 0x27d4)).m_rot;
}

// @func 0x004fd010
void sub_04fd010(void* self, Character* player, Unk_PlayerJoypad* pad)
{
    if (sub_07be490(pad, 0) > 0 || sub_07be4e0(pad, 0x5faa21a0, false)
        || sub_07be4e0(pad, 0x90e7b79c, false))
        field<bool>(self, 0x39a) = true;
    if (sub_07be490(pad, 1) > 0)
        field<bool>(self, 0x39b) = true;
    float amount = sub_07be490(pad, 0);
    Vec stick = sub_07be3d0(pad, 0);
    void* current = field<void*>(player, 0x2640);
    if (amount != 0 && current && slot<bool>(current, 0x40, field<void*>(player, 0x2530)))
        amount = 1.0f;
    current = field<void*>(player, 0x2640);
    if (current && slot<int>(current, 0x18) == 18)
        amount = 1.0f;
    auto* mode = (Unk_PlayerMoveMode*)at(player, 0x2528);
    Vec input = stick;
    sub_0537550(at(self, 0x10), player, &input, amount);
    auto* ownPad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    field<bool>(self, 0x399) = sub_07be4e0(ownPad, 0xf65ce355, false);
    sub_04fd590(self, player);
    sub_0473160(mode, sub_04b14c0(player), false);

    auto hasBuff = [&]() {
        Unk_ProcessHandle handle;
        player_carry::save(handle, player);
        return g_151dbf8.sub_038d380(0xeeaccdbb, handle, NULL);
    };
    auto value = [&]() { return slot<float>(field<void*>(player, 0x3e8), 0x178); };
    if ((field<bool>(g_156a488, 0x3529) || sub_064c2b0())
        && sub_07be4e0(ownPad, 0x30765b5b, false) && field<float>(self, 0x90) > 0 && !hasBuff()) {
        if (!field<bool>(self, 0x398)) {
            sub_04740f0(mode, true);
            field<bool>(self, 0x398) = true;
            if (value() == 0)
                sub_04f4bd0(g_0015eed78, 1, 0x310229e1, 0);
        }
    } else {
        field<bool>(self, 0x398) = false;
        sub_04740f0(mode, false);
    }
    if (value() == 0)
        sub_04740f0(mode, false);
    Vec result = field<Vec>(self, 0x80);
    slot<void>(self, 0x40, player, &result, field<float>(self, 0x90));
    sub_0472bc0(mode, true);
    if (field<bool>(self, 0x390)) {
        Vec position = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
        Vec origin = field<BoundFrame>(self, 0x330).GetLocatorWs().m_pos;
        __m128 d = position.m - origin.m;
        if (d[0] * d[0] + d[2] * d[2] > 1)
            field<bool>(self, 0x390) = false;
    }
}

// @func 0x004fd590
void sub_04fd590(void* self, Character* player)
{
    field<bool>(self, 0x3c0) = field<bool>(self, 0x3a0);
    field<Vec>(self, 0x3d0) = field<Vec>(self, 0x3b0);
    field<bool>(self, 0x3a0) = false;
    field<Vec>(self, 0x3b0) = _mm_setr_ps(0, 0, 1, 0);
    if (sub_04fda40(player, &field<Vec>(self, 0x3b0))) {
        field<bool>(self, 0x3a0) = true;
        field<bool>(self, 0x3a0) = sub_051ed50(player) == 1.0f;
    } else {
        field<bool>(self, 0x3a0) = false;
    }
}

// @func 0x004fd7f0
U32 sub_04fd7f0(void* self, Character* player)
{
    auto* instance = sub_09fbd50(sub_09fad80(sub_07dcc00(player)));
    auto* mode = (Unk_PlayerMoveMode*)at(player, 0x2528);
    float& amount = field<float>(self, 0x90);
    U32& stamp = field<U32>(self, 0x394);
    auto now = []() { return field<U32>(sub_0a74fc0(), 0x10); };
    if (amount == 0) {
        stamp = now();
        auto id = [&]() { return field<U32>(sub_09e2cf0(instance), 0x24); };
        if (id() != 0x505945f9 && id() != 0x25a767cf && id() != 0x3bbe1bea)
            return sub_0472860(mode);
        bool enabled = sub_0472b10(mode)[0x88] != 0;
        if (sub_04b14c0(player) != enabled)
            return sub_0472860(mode);
        uint8_t previous = sub_0472b10(mode)[0x88];
        if (previous != sub_0472b10(mode)[0x89])
            return sub_0472860(mode);
        if (amount == 0)
            return sub_0472b50(mode);
    }
    if (amount < 0.99f && sub_0472f10(mode) && !stamp)
        stamp = now();
    if (!sub_0472f10(mode))
        stamp = 0;
    if (amount < 0.99f) {
        float x = field<float>(player, 0x1df0);
        float y = field<float>(player, 0x1df4);
        if (_mm_sqrt_ss(_mm_set_ss(x * x + y * y))[0] < 15 || int32_t(now() - stamp) >= 91)
            return sub_0472ec0(mode);
        return sub_0472b50(mode);
    }
    return sub_0472860(mode);
}

// @func 0x004fd9f0
Vec sub_04fd9f0(void* self)
{
    if (field<bool>(self, 0x399))
        return _mm_setzero_ps();
    return _mm_mul_ps(_mm_set1_ps(field<float>(self, 0x90)), field<Vec>(self, 0x80).m);
}

// @func 0x004fda20
Vec sub_04fda20(void* self) { return field<Vec>(self, 0x320); }

// @func 0x004fda30
bool sub_04fda30(void* self) { return field<bool>(self, 0x3c0); }

// @func 0x004fda40
bool sub_04fda40(Character* player, Vec* out)
{
    if (!out || !sub_04fdc60(&field<Unk_PlayerJoypad>(player, 0x1cb0)) || field<bool>(player, 0x1850))
        return false;
    __m128 forward = horizontal(strafeForward(cameraRotation(player).m), _mm_setr_ps(0, 0, 1, 0));
    __m128 direction = _mm_sub_ps(_mm_setzero_ps(), forward);
    U32 id = field<U32>(player, 0x11e8);
    if (id) {
        if (auto* spawner = sub_07a0730(g_1524a70.field_48, id)) {
            Vec pos = worldPosition(field<BoundFrame>(player, 0xd0));
            const Vec target = sub_0795d20(spawner).m_pos;
            direction = horizontal(target.m - pos.m, direction);
        }
    }
    out->m = direction;
    return true;
}

// @func 0x004fdc50
Vec sub_04fdc50(void* self) { return field<Vec>(self, 0x3d0); }

// @func 0x004fdc60
bool sub_04fdc60(Unk_PlayerJoypad* pad)
{
    float y = sub_07be450(pad, 0).y;
    float amount = sub_07be490(pad, 0);
    if (g_15f5110[0x18d]) {
        Unk_JoypadVec2 stick;
        size_t index = field<uint32_t>(pad, 0x10);
        auto* raw = (Unk_Joypad*)((U8*)g_1524a70.field_18 + index * 0x310 + 0x830);
        sub_0a457c0(raw, &stick, 0, field<float>(pad, 0x60), field<float>(pad, 0x64));
        amount = stick.y * stick.y + stick.x * stick.x;
        y = stick.y;
    }
    return amount > 0.9f && y > 0.7f && sub_07be4e0(pad, 0x101cfcef, field<bool>(g_15f5110, 0x18d));
}

// @func 0x004fdd20
bool sub_04fdd20(NdGameObject* player)
{
    bool found = false;
    sub_09fe5b0(sub_09fad80(sub_07dcc00(player)), sub_04fdd60, &found);
    return found;
}

// @func 0x004fdd60
bool sub_04fdd60(Unk_AnimStateInstance* inst, Unk_AnimStateLayer*, void* context)
{
    bool& found = *(bool*)context;
    found |= sub_0492bb0(field<uint32_t>(inst, 0x98));
    return !found;
}

// @func 0x004fdd90
void sub_04fdd90(void* self, Character* player, float amount)
{
    uint8_t answer = 0;
    auto* target = slot<Process*>(field<void*>(player, 0x1088), 0x108, 7);
    if (target) {
        Unk_BoxedValue result, args[4];
        for (auto& arg : args) {
            arg.m_value = 0;
            arg.m_type = 0;
        }
        sub_0a71ca0(&result, NULL, 0, 0xb1e5fa22, target->m_pHandle, target->field_8c,
                    &args[0], &args[1], &args[2], &args[3]);
        if (result.m_type)
            answer = (uint8_t)result.m_value;
    }
    bool useEvent = (g_15f5110[0x2f1] ^ 1) & answer;
    __m128 facing = strafeForward(field<BoundFrame>(player, 0xd0).GetLocatorWs().m_rot.m);
    __m128 direction = facing;
    const Unk_CameraConfig* config = &g_158a270;
    if (amount > 0 || useEvent || sub_028c7d0(field<I32>(player, 0x27d4), &config)) {
        Locator camera = sub_074a020(field<I32>(player, 0x27d4));
        direction = horizontal(strafeForward(camera.m_rot.m), _mm_setr_ps(0, 0, 1, 0));
    }
    if (amount == 0 && useEvent) {
        U32 state = sub_09cd890(sub_09fad80(sub_07dcc00(player)));
        if ((state != 0x182fe300 && state != 0x68b0987a && UnkV_Dot3(direction, facing)[0] > 0.9848f)
            || sub_04fdd20(player))
            direction = facing;
    }
    field<Vec>(self, 0x320) = direction;
}

// @func 0x004fe100
Unk_ProcessStateObj* sub_04fe100(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x28);
    *(void***)p = vt_014bc010 + 2;
    field<uint32_t>(p, 0x20) = 0;
    sub_0445c50(at(p, 0x24));
    p->m_pRecord = record;
    return p;
}

// @func 0x004fe150
void sub_04fe150(Process* player)
{
    if (slot<bool>(player, 0x6c0) && !sub_0a7f1e0(player, 0x4f875693)
        && !sub_0a7f1e0(player, 0x6bbf0e20)) {
        slot<void>(field<void*>(player, 0x10e8), 0x80, true, 0.0f);
        slot<void>(player, 0x9f0);
        return;
    }
    if (slot<bool>(player, 0x6c8) && !sub_0a7f1e0(player, 0x8934fe7e)
        && !sub_0a7f1e0(player, 0x9aa003f4)) {
        if (slot<bool>(field<void*>(player, 0x1148), 0x30)) {
            slot<void>(player, 0xa08);
            return;
        }
        slot<void>(field<void*>(player, 0x1148), 0x90);
        slot<void>(player, 0xa00);
        return;
    }
    sub_0a802a0(player, &g_15f3c70);
}

// @func 0x004fe240
void sub_04fe240(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    float amount = sub_07be490(pad, 0);
    Vec stick = sub_07be3d0(pad, 0);
    // The slot is loaded before the vector argument is copied (call through a register).
    const auto update = reinterpret_cast<void (*)(void*, Character*, Vec*, float)>(
        (*reinterpret_cast<void***>(self))[0xa8 / 8]);
    Vec direction = stick;
    update(self, player, &direction, amount);
    slot<void>(field<void*>(player, 0x1190), 0xd8);
    slot<void>(field<void*>(player, 0x10c0), 0x30, 1.0f, 0.2f);
    field<uint32_t>(self, 0x20) = 0xc0000000;
    if (!g_15f5110[0x2ee]) {
        uint32_t index = field<uint32_t>(player, 0x27d4);
        slot<void>(field<void*>(player, 0x1088), 0x290, g_158a9a4[index] == 0);
    }
    if (sub_0a7f280(player) != 0x02dda514)
        slot<void>(field<void*>(player, 0x11b0), 0x90);
}

// @func 0x004fe340
void sub_04fe340(Unk_PlayerStateBase* self, Character* player, const Vec* dir, float speed)
{
    void* action = operator new(0x3e0);
    sub_04fcef0(action);
    field<void*>(self, 0x18) = action;
    sub_04fcf80(action, player, dir, speed);
}

// @func 0x004fe470
void sub_04fe470(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    sub_0445c60(at(self, 0x24), player);
    slot<void>(field<void*>(player, 0x1190), 0xe0);
    player_carry::save(field<Unk_ProcessHandle>(player, 0x1268), NULL);
    field<uint8_t>(player, 0x1278) = g_115ae20.m_value;
    field<int32_t>(player, 0x127c) = -1;
    field<bool>(player, 0x1260) = false;
    _mm_storeu_ps((float*)at(player, 0x1288), _mm_setzero_ps());
    slot<void>(at(player, 0x1240), 8, player);
    slot<void>(field<void*>(player, 0x10c0), 0x38, 0.2f);
    if (!sub_0a7f1e0(player, 0x5ec9a3e7))
        field<bool>(player, 0x1e18) = false;
    if (void* action = field<void*>(self, 0x18)) {
        slot<void>(action, 0x38);
        field<void*>(self, 0x18) = NULL;
    }
    slot<void>(field<void*>(player, 0x10d8), 0x80, 0.2f);
    if (!g_15f5110[0x2ee]) {
        switch (sub_0a7f2c0(player)) {
        case 0xa4e760f7:
        case 0xb67442a2:
        case 0xf34dd4be:
        case 0x12d842c0:
            return;
        default:
            g_158a9a4[field<uint32_t>(player, 0x27d4)] = 0;
        }
    }
}

// @func 0x004fe5b0
void sub_04fe5b0(void* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(field<char*>(self, 0x18), delta, lo, hi);
    ((Unk_ProcessStateObj*)self)->Unk_ProcessStateObj::Relocate(delta, lo, hi);
}

// @func 0x004fe5d0
void sub_04fe5d0(void* self)
{
    void* move = field<void*>(field<void*>(self, 8), 0x10b0);
    if (g_15f5110[0x2f4])
        slot<void>(move, 0x58, 0.2f);
    else
        slot<void>(move, 0x98, 0.2f);
}

// @func 0x004fe610
void sub_04fe610(void*) {  }

// @func 0x004fe620
void sub_04fe620(void*) {  }

// @func 0x004fe630
void sub_04fe630(void* self)
{
    slot<void>(field<void*>(field<void*>(self, 8), 0x1190), 0xe8);
}

// @func 0x004fe650
void sub_04fe650(void* self)
{
    slot<void>(field<void*>(field<void*>(self, 8), 0x1190), 0xf0);
}

// @func 0x004fe670
void sub_04fe670(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    auto* mode = (Unk_PlayerMoveMode*)at(player, 0x2528);
    void* target = field<void*>(player, 0x10c0);
    auto set = (void (*)(void*, float))(*(void***)target)[4];
    set(target, sub_0472b10(mode)[0x88] ? 0.75f : 1.4f);
    slot<void>(self, 0xa0);
    g_15f5110[0x137] = 0;
    if (sub_07f9950((Unk_NdPlayerCollision*)at(player, 0x1e30)))
        field<float>(player, 0x1070) = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos.m[1];
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    sub_04fd010(field<void*>(self, 0x18), player, pad);
    if (!sub_04a5c90_result(player, !sub_0473030(mode))) {
        slot<void>(field<void*>(player, 0x1088), 0x260, true);
        slot<void>(field<void*>(player, 0x1088), 0x268);
    }
    reinterpret_cast<Unk_0445c50*>(at(self, 0x24))->sub_0445c80(player);
    if (sub_04feab0(self)) {
        sub_054ca70(self);
        return;
    }
    float amount = sub_07be490(pad, 0);
    Vec input = sub_07be3d0(pad, 0);
    if (amount > 0) {
        float t = amount < 1 ? amount : 1;
        float length = (t + t) + (1.0f - t) * 0.5f;
        __m128 axis = UnkV_NormalizeOr(input.m, UnkV_Dot3(input.m, input.m), _mm_setzero_ps());
        Vec delta = _mm_set1_ps(length) * axis;
        Locator loc = field<BoundFrame>(player, 0xd0).GetLocatorWs();
        Vec start = loc.m_pos.m + _mm_setr_ps(0, 0.6f, 0, 0.6f);
        float radius[4] = {0.33f, 0.33f, 0.33f, 0.33f};
        sub_04aea40(player, &start, &delta, radius);
    }
    slot<void>(self, 0x98);
    slot<void>(field<void*>(player, 0x1190), 0xf8, field<void*>(self, 0x18));
    if (sub_0a7f180(player, 0xf60bc7de) && slot<bool>(field<void*>(player, 0x11a0), 0xe0))
        slot<void>(player, 0xad8);

    __m128 v = field<Vec>(player, 0x1e90).m;
    float speed2 = UnkV_Dot3(v, v)[0];
    bool alternate = sub_0472b10(mode)[0x88] != 0;
    void* current = field<void*>(player, 0x2640);
    bool active = current && slot<bool>(current, 0x40, field<void*>(player, 0x2530));
    U32 stat;
    if (active)
        stat = alternate ? 0x192e8f1c : 0xd1ee184f;
    else if (speed2 >= 0.01f)
        stat = alternate ? 0x33f9c8f1 : 0x5017ad41;
    else
        stat = alternate ? 0xca6bf2fc : 0x197e2110;
    sub_04a6750(player, stat);

    if (!(field<U8>(player, 0x578) & 1)) {
        if (!slot<bool>(field<void*>(player, 0x1088), 0x2f8)) {
            auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
            if (!overlays->IsOverlaySet(sub_04b0050("weapon-tweaks-aim")))
                slot<void>(field<void*>(player, 0x1088), 0x290, true);
        }
    } else {
        U32 index = field<U32>(sub_04a0d90(player), 0x20);
        auto* layer = sub_09fad80(sub_07dcc00(player));
        U32 state = sub_09cd890(layer);
        if ((state == 0x750cb54a || state == 0x8dc0cd23) && sub_09fbd30(layer)->sub_09e2e50() < 0.3f)
            index = state == 0x750cb54a ? 2 : 1;
        // The three words at 0x10e7190 are 1, 1, 0. Larger indices select 1.
        slot<void>(field<void*>(player, 0x1088), 0x298, index != 2);
    }
    sub_054ca70(self);
}

// @func 0x004feab0
bool sub_04feab0(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    if (slot<bool>(player, 0x6c0) && !sub_0a7f1e0(player, 0x4f875693)
        && !sub_0a7f1e0(player, 0x6bbf0e20)) {
        slot<void>(field<void*>(player, 0x10e8), 0x80, true, 0.0f);
        slot<void>(player, 0x9f0);
        return true;
    }
    if (slot<bool>(player, 0x6c8) && !sub_0a7f1e0(player, 0x8934fe7e)
        && !sub_0a7f1e0(player, 0x9aa003f4)) {
        if (slot<bool>(field<void*>(player, 0x1148), 0x30))
            slot<void>(player, 0xa08);
        else {
            slot<void>(field<void*>(player, 0x1148), 0x90);
            slot<void>(player, 0xa00);
        }
        return true;
    }
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    bool enabled = !slot<bool>(field<void*>(player, 0x1138), 0xf0)
                && slot<bool>(field<void*>(player, 0x1138), 0xc8, __FLT_MAX__);
    Vec stick = sub_07be3d0(pad, 0);
    float amount = sub_07be490(pad, 0);
    void* action = field<void*>(self, 0x18);
    Vec raw = ((Vec (*)(void*))(*(void***)action)[1])(action);
    auto& frame = field<BoundFrame>(player, 0xd0);
    __m128 forward = strafeForward(frame.GetLocatorWs().m_rot.m);
    Vec direction = UnkV_NormalizeOr(raw.m, UnkV_Dot3(raw.m, raw.m), forward);
    float blend = sub_051ed50(player);
    sub_07f9950((Unk_NdPlayerCollision*)at(player, 0x1e30));
    if (!field<bool>(g_156a488, 0x3529) && !sub_064c2b0()) {
        void* control = field<void*>(player, 0x1190);
        void* clock = field<void*>(player, 0xb0);
        U32 stamp;
        ((U32* (*)(U32*, void*))(*(void***)control)[0x50 / 8])(&stamp, control);
        if (int32_t(field<U32>(clock, 0x10) - stamp) >= 150
            && slot<float>(field<void*>(player, 0x3e8), 0x178) > 0
            && sub_07be4e0(pad, 0x30765b5b, false) && sub_07be490(pad, 0) > 0) {
            slot<void>(player, 0xac8);
            return true;
        }
    }
    bool first = sub_051ed10(player);
    bool second = sub_051ed30(player);
    if ((blend > 0.6f || first) && !second && sub_04b0ab0(player))
        return true;
    if (sub_04b0b10(player, enabled, amount))
        return true;
    if ((!sub_04a5810(player) && sub_04453f0(player)) || sub_04458c0(player))
        return true;
    enabled = enabled && g_15f5110[0x6c];
    if (!enabled && blend == 1 && sub_04b0bf0(player))
        return true;
    if (sub_04b0a50(player, stick, amount))
        return true;
    if (blend == 1) {
        if (sub_04b0d60(player, amount))
            return true;
        if (!slot<bool>(field<void*>(self, 0x18), 0x18) && sub_04b0dc0(player, stick, amount))
            return true;
        void* controller = field<void*>(player, 0x1158);
        if ((controller && slot<bool>(controller, 0x58)) || sub_04b0eb0(player) || sub_0459bc0(player, 0))
            return true;
    }

    if (!sub_0445f50(at(self, 0x24), player)) {
        U32 index = field<U32>(player, 0x27d4);
        Locator loc = frame.GetLocatorWs();
        Unk_NearbySearchRequest request = {};
        request.m_00 = index;
        request.m_08 = &loc;
        request.m_28 = 1.0f;
        request.m_10 = sub_07be4e0(pad, 0x42f684d3, false);
        request.m_12 = sub_07be4e0(pad, 0xcace5954, false);
        request.m_11 = sub_07be4e0(pad, 0xf942d520, false);
        request.m_13 = sub_07be4e0(pad, 0x4c92a407, false);
        request.m_14 = true;
        sub_04e8b80(&request);
        if (sub_0a7de90(player))
            return true;
    }
    float scale = g_151dbf8.sub_038d6a0(0xddf99e90, 0, 0.0f, NULL);
    if (scale > 0) {
        U32 index = field<U32>(player, 0x27d4);
        Locator loc = frame.GetLocatorWs();
        Unk_NearbySearchRequest request = {};
        request.m_00 = index;
        request.m_08 = &loc;
        request.m_10 = true;
        request.m_2c = 0x010101;
        request.m_28 = scale / g_152026c;
        sub_04e8b80(&request);
        if (sub_0a7de90(player))
            return true;
    }
    if (blend == 1 && slot<bool>(field<void*>(player, 0x1140), 0x58)) {
        if (slot<bool>(field<void*>(player, 0x11b0), 0x40))
            return true;
    } else {
        slot<void>(field<void*>(player, 0x11b0), 0x90);
    }
    if (enabled || !sub_0539720(player))
        return false;
    if (slot<bool>(player, 0x950))
        amount = UnkV_SafeSqrt(UnkV_Dot3(raw.m, raw.m))[0];
    return sub_04b0e60(player, direction, amount);
}

// @func 0x004ff280
bool sub_04ff280(void* self)
{
    Process* player = field<Process*>(self, 8);
    if (sub_0a7f280(player) != 0xbc9990a7 || field<bool>(field<void*>(self, 0x18), 0x39a))
        return false;
    struct { int32_t value; uint32_t unk; } elapsed;   // 8-byte slot; second word never read
    auto read = (int32_t* (*)(int32_t*, Process*))(*(void***)player)[0xb0 / 8];
    read(&elapsed.value, player);
    return elapsed.value <= 1499 && !sub_0472b10(at(player, 0x2528))[0xce];
}

// @func 0x004ff300
bool sub_04ff300(void* self)
{
    bool fast = field<bool>(field<void*>(self, 0x18), 0x39a);
    if (sub_0a7f280(field<Process*>(self, 8)) != 0xbc9990a7)
        return false;
    const uint32_t window = fast ? 60 : 1500;
    uint32_t now = field<uint32_t>(sub_0a74fc0(), 0x10);
    return int32_t(now - window) < field<int32_t>(self, 0x20);
}

// @func 0x004ff360
void sub_04ff360(void* self)
{
    Character* player = field<Character*>(self, 8);
    const Unk_CameraConfig* config = &g_1588b80;
    CameraControl* camera = sub_028c7d0(field<I32>(player, 0x27d4), &config);
    __m128 q = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_rot.m;
    float xy = q[0] * q[1] - q[3] * q[2];
    float yz = q[1] * q[2] + q[3] * q[0];
    float yy = 0.0f - (q[0] * q[0] + q[2] * q[2]);
    __m128 v = _mm_setr_ps(xy, yy, yz, yy);
    __m128 vertical = _mm_setr_ps(0, 1, 0, 0);
    __m128 up = _mm_add_ps(_mm_add_ps(v, v), vertical);
    if (!(UnkV_Dot3(up, vertical)[0] < 0.95f) && sub_0a7f280(player) == 0xbc9990a7
        && !field<uint16_t>(field<void*>(self, 0x18), 0x39a)
        && (!camera || !slot<bool>(camera, 0x258)))
        return;
    if (field<uint32_t>(self, 0x20) == 0xc0000000)
        field<uint32_t>(self, 0x20) = field<uint32_t>(sub_0a74fc0(), 0x10);
    if (sub_02f0ba0((const void*)g_158bf10) && g_158bf10[0xd8])
        return;
    uint64_t setting = slot<uint64_t>(field<void*>(player, 0x10c8), 0xb8);
    void* selected = &g_158a780;
    uint64_t params = 0;
    if (setting & 0xff00000000ULL) {
        Unk_CameraStartInfo info;
        field<bool>(&info, 0x58) = false;
        info.field_18 = true;
        field<uint32_t>(&info, 0x54) = (uint32_t)setting;
        sub_028c780(field<U32>(player, 0x27d4), &selected, 0, &params, &info);
        slot<void>(field<void*>(player, 0x10c8), 0xc0, 0);
    } else {
        sub_028c780(field<U32>(player, 0x27d4), &selected, 0, &params, NULL);
    }
}

// @func 0x004ff5c0
uint32_t sub_04ff5c0(uint32_t a, uint32_t b)
{
    // [V] Table uses 12-byte rows, first matching pair wins.
    struct Row { uint32_t a, b, result; };
    struct Table { uint32_t count; const Row* rows; };
    auto* table = (const Table*)LookupPointer(0x1be9209c);
    for (uint32_t i = 0; i < table->count; ++i) {
        const auto& row = table->rows[i];
        if (row.a == a && row.b == b)
            return row.result;
    }
    return 0;
}

// @func 0x004ff620
U32 sub_04ff620(Character* player, Process* other, const Locator* loc)
{
    U32 a = slot<U32>(player, 0x270);
    U32 b = slot<U32>(other, 0x270);
    U32 set = sub_04ff5c0(a, b);
    if (!set)
        return 0;
    __m128 q = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_rot.m;
    float xz = q[0] * q[2] + q[3] * q[1];
    float yz = q[1] * q[2] - q[3] * q[0];
    float zz = 0.0f - (q[0] * q[0] + q[1] * q[1]);
    __m128 v = _mm_setr_ps(xz, yz, zz, yz);
    __m128 forward = v + v + _mm_setr_ps(0, 0, 1, 0);
    q = loc->m_rot.m;
    auto permute = [](__m128 x) { return _mm_permute_ps(x, 9); };
    __m128 cross = permute(q) * forward - q * permute(forward);
    __m128 first = _mm_permute_ps(q, 0xff) * permute(cross);
    __m128 second = permute(permute(q * cross) - q * permute(permute(cross)));
    __m128 turn = first + second;
    U32 id = (forward + (turn + turn))[0] > 0.0f ? 0xeea25db3 : 0xb795442f;
    void* anim = sub_07dcc00(player);
    auto* overlays = field<Unk_AnimOverlays*>(anim, 0x48);
    U32 old = overlays->sub_09ee550(0x50354075);
    overlays->sub_09ee180(set, false);
    U32 result = sub_09f9960(anim, id).m_animId;
    overlays->sub_09ee180(old, false);
    return result;
}

// @func 0x004ff800
void sub_04ff800(void* self, Unk_Event* event)
{
    Character* player = field<Character*>(self, 8);
    sub_0445f60(at(self, 0x24), player, event);
    auto sender = [&]() { return Unk_ProcessFromHandle(event->m_senderRec, event->m_senderPid); };
    switch (event->m_message) {
    case 0x1614c3fb:
        player_down::reply(event, true);
        return;
    case 0xf781b021:
        player_down::reply(event, sub_04ff280(self));
        return;
    case 0xf314f9b9:
        player_down::reply(event, sub_04ff300(self));
        return;
    case 0x9810ab7a: {
        auto* other = (NdGameObject*)sender();
        void* arg = event->m_numParams > 0 ? ((BoxedValue*)event->m_params)->GetPointer() : NULL;
        Unk_ProcessHandle handle;
        player_carry::save(handle, field<Process*>(self, 8));
        player_down::reply(event, sub_06078f0(handle, other, arg));
        return;
    }
    case 0xa289dc1c: {
        if (sub_0649970() == 3)
            return;
        alignas(16) uint8_t data[0x40];
        field<uint64_t>(data, 0) = 0;
        field<uint16_t>(data, 0x1c) = 0;
        field<Vec>(data, 0x20) = _mm_setr_ps(-1, 0, -1, -1);
        field<float>(data, 0x30) = -1;
        field<uint64_t>(data, 0x38) = 0;
        field<uint32_t>(data, 0x18) = 10;
        field<uint32_t>(data, 0xc) = 0x58b2d6fd;
        field<Character*>(data, 0x10) = player;
        if (sub_07dbfd0(sender())) {
            void* p = slot<void*>(field<void*>(self, 8), 0x2d0);
            Vec zero(_mm_setzero_ps());
            slot<void>(p, 0x38, 0xa78a155au, &zero, data);
        }
        return;
    }
    case 0x137a122f: {
        Process* other = sender();
        auto* box = event->m_numParams > 0 ? event->m_params : &g_17697c0;
        void* ptr = ((BoxedValue*)box)->GetPointer();
        if (other && ptr) {
            Character* owner = field<Character*>(self, 8);
            Locator loc = field<BoundFrame>(ptr, 0x20).GetLocatorWs();
            field<U32>(event, 0x18) = sub_04ff620(owner, other, &loc);
            field<U32>(event, 0x24) = 3;
        }
        return;
    }
    case 0xd5c96953:
        return;
    default:
        sub_054e610(self, event);
    }
}

// @func 0x004ffcb0
void sub_04ffcb0(void* self)
{
    Character* player = field<Character*>(self, 8);
    int mode;
    if (field<uint8_t>(player, 0x578) & 1)
        mode = 1;
    else if (slot<bool>(player, 0x950))
        mode = 16;
    else {
        __m128 v = field<Vec>(player, 0x230).m;
        mode = UnkV_SafeSqrt(UnkV_Dot3(v, v))[0] < 0.01f ? 7 : 5;
    }
    sub_07bec40(player, mode);
    field<uint16_t>(player, 0x1018) = (mode == 1 || mode == 7) ? 1 : 2;
    uint64_t overrideMode = sub_0446050(at(self, 0x24), player);
    if (overrideMode & 0xff00000000ULL)
        sub_07bec40(player, (int)overrideMode);
}

// @func 0x004ffdc0
bool sub_04ffdc0(void* self) { return sub_0539720(field<Character*>(self, 8)); }

// @func 0x004ffdd0
float sub_04ffdd0(Character* player, void* data)
{
    float scale = field<bool>(data, 0x88) || field<bool>(data, 0xb9) ? 0.9f : 1.6f;
    return sub_04a4c20(player) * scale;
}

// @func 0x004ffe20
Unk_BehaviorFsmState* sub_04ffe20(const Unk_FsmStateDesc* desc, void*)
{
    auto* p = (Unk_BehaviorFsmState*)operator new(0x20);
    field<uint32_t>(p, 0x18) = 0;   // Q14: stored before the vptr, as in the original
    *(void***)p = vt_014bc100 + 2;
    field<const Unk_FsmStateDesc*>(p, 0x10) = desc;
    return p;
}

// @func 0x004ffe60
bool sub_04ffe60(void* self)
{
    return field<Unk_Fsm_14f2948>(self, 0x170).SetupNextState(&g_15f3c98, NULL, 0);
}

// @func 0x004ffe80
Unk_BehaviorFsmState* sub_04ffe80(const Unk_FsmStateDesc* desc, void*)
{
    auto* p = (Unk_BehaviorFsmState*)operator new(0x20);
    field<uint32_t>(p, 0x18) = 0;   // Q14: stored before the vptr, as in the original
    *(void***)p = vt_014bc180 + 2;
    field<const Unk_FsmStateDesc*>(p, 0x10) = desc;
    return p;
}

// @func 0x004ffec0
bool sub_04ffec0(void* self)
{
    return field<Unk_Fsm_14f2948>(self, 0x170).SetupNextState(&g_15f3cb0, NULL, 0);
}

// @func 0x004ffee0
Unk_BehaviorFsmState* sub_04ffee0(const Unk_FsmStateDesc* desc, void*)
{
    auto* p = (Unk_BehaviorFsmState*)operator new(0x20);
    field<uint32_t>(p, 0x18) = 0;   // Q14: stored before the vptr, as in the original
    *(void***)p = vt_014bc200 + 2;
    field<const Unk_FsmStateDesc*>(p, 0x10) = desc;
    return p;
}

// @func 0x004fff20
bool sub_04fff20(void* self)
{
    return field<Unk_Fsm_14f2948>(self, 0x170).SetupNextState(&g_15f3cc8, NULL, 0);
}

// @func 0x004fff40
Unk_BehaviorFsmState* sub_04fff40(const Unk_FsmStateDesc* desc, void*)
{
    auto* p = (Unk_BehaviorFsmState*)operator new(0x20);
    field<uint32_t>(p, 0x18) = 0;   // Q14: stored before the vptr, as in the original
    *(void***)p = vt_014bc280 + 2;
    field<const Unk_FsmStateDesc*>(p, 0x10) = desc;
    return p;
}

// @func 0x004fff80
bool sub_04fff80(void* self)
{
    return field<Unk_Fsm_14f2948>(self, 0x170).SetupNextState(&g_15f3ce0, NULL, 0);
}

// [V] Four 32-bit values returned in RAX and RDX. [I] 0x50cc30 selects
// between the first two state ids according to the +0x20 setting.
struct Unk_04fffa0 { U32 first, alternate, field_08, field_0c; };

// @func 0x004fffa0
Unk_04fffa0 sub_04fffa0(Character* player)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    if (!sub_07be4e0(pad, 0xf65ce355, false))
        return {};
    bool mode = sub_0473060(at(player, 0x2528));
    if (!(sub_07be490(pad, 0) > 0.2f))
        return {};
    float y = -sub_07be450(pad, 0).y;
    float angle = atan2f(y, sub_07be450(pad, 0).x) * 57.29578f;
    if (angle > 45 && angle < 135) {
        if (!mode)
            return {};
        U32 setting = field<U32>(sub_04a0d90(player), 0x20);
        return {0x8ef7926e, setting == 4 || setting == 1 ? 0x9805d7ebu : 0xf5c850c9u, 0xb1726ca7, 1};
    }
    if (angle >= 135 || angle < -135)
        return {0x1c5f5ed6, 0x8dda0128, mode ? 0x1ab911d2u : 0xd9564368u, 3};
    if (__builtin_fabsf(angle) <= 45)
        return {0x6cc025ac, 0xb82b8fcf, mode ? 0xcf063abau : 0x709d36fau, 4};
    return {0x03ee0c37, 0x052d9eb9, 0xf8e344ad, 2};
}

// @func 0x00500180
void* sub_0500180()
{
    auto* p = new (operator new(0x1630)) MoveActionController;
    field<void**>(p, 0) = vt_014bc300 + 2;
    field<U32>(p, 0x128) = 0;
    field<U32>(p, 0x12c) = 0;
    field<bool>(p, 0x130) = false;
    sub_0573e80(at(p, 0x140));
    field<void*>(p, 0x1f0) = NULL;
    field<U32>(p, 0x1f8) = 0;
    field<bool>(p, 0x200) = false;
    field<U32>(p, 0x210) = 0;
    new (at(p, 0x220)) Unk_CoverApTracker;
    sub_0936f00((void*)at(p, 0xb60));
    sub_0936f00((void*)at(p, 0xc30));

    auto* refs = at(p, 0xd00);
    for (int i = 0; i < 16; ++i) {
        auto* ref = refs + i * 0x90;
        new (ref + 0x58) RigidBodyHandle;
        field<void*>(ref, 0x68) = NULL;
        field<U32>(ref, 0x70) = 0;
        field<I32>(ref, 0x78) = 2;  // kUninitialized
    }
    field<U64>(p, 0x1600) = 0;
    field<U32>(p, 0x1604) = 16;
    field<void*>(p, 0x1608) = refs;
    field<U32>(p, 0x1610) = 0;
    field<bool>(p, 0x1624) = false;
    field<U64>(p, 0x1618) = 0;
    field<float>(p, 0x1620) = -2.0f;
    return p;
}

// @func 0x005005b0
void sub_05005b0(const void* data, Character* player, bool enabled)
{
    auto* manager = sub_0748060(field<int32_t>(player, 0x27d4));
    void* head = field<void*>(manager, 0xc8);
    for (void* node = field<void*>(head, 0); node != head; node = field<void*>(node, 0)) {
        // [V] Unlike Unk_ProcessFromHandle, this list assumes a live process.
        Process* p = field<Process*>(field<void*>(node, 0x10), 8);
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(p);
        if (g_177157d)
            RecordProcessAccess(p, "", 0, "");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        if (Unk_TypeRecordIsA(field<void*>(p, 0x38), &g_158a688))
            sub_02982a0(p, data, enabled, 5.0f);
    }
}

// @func 0x005006a0
Unk_ProcessStateObj* sub_05006a0(const Unk_StateRecord* record, void*)
{
    auto* p = (Unk_ProcessStateObj*)operator new(0x40);
    *(void***)p = vt_014bc5b8 + 2;
    field<void**>(p, 0x20) = vt_014bc660 + 2;
    p->m_pRecord = record;
    return p;
}

// @func 0x005006e0
bool sub_05006e0(Process* player) { return sub_0a802a0(player, &g_15f3d00); }

// @func 0x005006f0
void sub_05006f0(void* self)
{
    *(void***)self = vt_014bbfb8 + 2;
    sub_0535670(at(self, 0x10));
}

// @func 0x00500710
void sub_0500710(void* self)
{
    sub_05006f0(self);
    operator delete(self);
}

// @func 0x00500740
void sub_0500740(void* self) { sub_0a7d4a0(self); }

// @func 0x00500750
void sub_0500750(void* self)
{
    sub_0a7d4a0(self);
    operator delete(self);
}

// @func 0x00500770
void sub_0500770(void*) {  }

// @func 0x00500780
void sub_0500780(void* self) { operator delete(self); }

// @func 0x00500790
void sub_0500790(void* self)
{
    void* action = field<void*>(self, 8);
    field<bool>(action, 0x158) = false;
    field<bool>(action, 0x159) = false;
    field<uint16_t>(action, 0x160) = 0;
    if (void* controller = field<void*>(action, 0x28)) {
        void* player = field<void*>(controller, 0x118);
        slot<void>(field<void*>(player, 0x10c0), 0x30, 1.0f, 0.2f);
    }
    field<uint8_t>(action, 0x168) &= 0xf7;
}

// @func 0x005007f0
void sub_05007f0(void* self)
{
    const char* file = "../../shared/src\\ndlib/util/finite-state-machine.h";
    RECON_ASSERT(field<void*>(self, 8), "pSelf", file, "LatchStartTime", 97);
    Clock* clock = sub_0a74fc0();
    RECON_ASSERT(clock, "pClock", file, "LatchStartTime", 99);
    field<uint32_t>(self, 0x18) = field<uint32_t>(clock, 0x10);
}

// @func 0x00500880
float sub_0500880(void*) { return 0.6f; }

// @func 0x00500890
bool sub_0500890(void*) { return false; }

// @func 0x005008a0
bool sub_05008a0(void*) { return true; }

// @func 0x005008b0
bool sub_05008b0(void*) { return false; }

// @func 0x005008c0
uint32_t sub_05008c0(void* self, const BoundFrame* frame, Unk_AnimStateLayer* layer,
                       void* data, Unk_AnimOverlays* overlays, bool low)
{
    void* action = field<void*>(self, 8);
    if (__builtin_fabsf(field<float>(data, 0x98)) < 30.0f)
        field<uint32_t>(data, 0x78) = 0;
    overlays->sub_09ee180(sub_04b0050(low ? "cover-type-low" : "cover-type-high"), false);
    field<uint32_t>(action, 0x48) = 0;
    return sub_09cd8e0(layer, 0x4ba31477, frame, -1.0f);
}

// [V] At 0x500960 and 0x5010a0 both projections start from the original
// point. If both ends clip it, the image halves the second displacement.
static inline bool withinCoverEnds(__m128 position, void* edge, bool first, bool second)
{
    __m128 corrected = position;
    bool clipped = false;
    auto project = [&](size_t offset, bool reverse) {
        __m128 n = field<Vec>(edge, 0x30).m;
        __m128 side = _mm_setr_ps(n[2], n[1], 0.0f - n[0], n[1]);
        if (reverse)
            side = _mm_sub_ps(_mm_setzero_ps(), side);
        __m128 end = side * _mm_set1_ps(0.45f) + field<Vec>(edge, offset).m;
        __m128 distance = UnkV_Dot3(side, position - end);
        if (!(distance[0] >= 0)) {
            corrected = position - side * distance;
            if (clipped)
                corrected = position + (corrected - position) * _mm_set1_ps(0.5f);
            clipped = true;
        }
    };
    if (first)
        project(0, false);
    if (second)
        project(0x10, true);
    __m128 d = corrected - position;
    return !(UnkV_SafeSqrt(UnkV_Dot3(d, d))[0] > 0.02f);
}

// @func 0x00500950
void sub_0500950(void*) {  }

// @func 0x00500960
bool sub_0500960(void* self, void* data, void* edge, const bool* flags)
{
    void* action = field<void*>(self, 8);
    auto* controller = field<MoveActionController*>(action, 0x28);
    auto* mode = sub_0472b10(at(controller->m_pOwner, 0x2528));
    float angle = __builtin_fabsf(field<float>(data, 0x94));
    float limit = *(const float*)(mode + 0xbc);
    if (angle > limit)
        return false;
    bool both = withinCoverEnds(field<Vec>(action, 0xc0).m, edge, true, true);
    if (angle > limit)
        return false;
    bool selected = withinCoverEnds(field<Vec>(action, 0xc0).m, edge, flags[2], flags[1]);
    return both && selected;
}

// @func 0x00500ca0
bool sub_0500ca0(void*) { return false; }

// @func 0x00500cb0
void sub_0500cb0(void*) {  }

// @func 0x00500cc0
void sub_0500cc0(void* self) { operator delete(self); }

// @func 0x00500cd0
float sub_0500cd0(void*) { return 3.0f; }

// @func 0x00500ce0
bool sub_0500ce0(void*) { return true; }

// @func 0x00500cf0
bool sub_0500cf0(void*) { return false; }

// @func 0x00500d00
bool sub_0500d00(void*) { return true; }

// @func 0x00500d10
void sub_0500d10(void*) {  }

// @func 0x00500d20
void sub_0500d20(void*) {  }

// @func 0x00500d30
bool sub_0500d30(void* self)
{
    void* action = field<void*>(self, 8);
    void* controller = field<void*>(action, 0x28);
    sub_0472b10(at(field<void*>(controller, 0x118), 0x2528));
    return true;
}

// @func 0x00500d60
bool sub_0500d60(void* self, Vec* out)
{
    void* data = field<void*>(self, 8);
    out->m = _mm_sub_ps(_mm_setzero_ps(), field<Vec>(data, 0x90).m);
    return field<bool>(data, 0xb0);
}

// @func 0x00500d80
void sub_0500d80(void*) {  }

// @func 0x00500d90
void sub_0500d90(void* self) { operator delete(self); }

// @func 0x00500da0
float sub_0500da0(void*) { return 0.6f; }

// @func 0x00500db0
bool sub_0500db0(void*) { return true; }

// @func 0x00500dc0
bool sub_0500dc0(void*) { return false; }

// @func 0x00500dd0
bool sub_0500dd0(void*) { return true; }

// @func 0x00500de0
void sub_0500de0(void* self, const BoundFrame* src, Unk_AnimStateLayer* layer,
                  void*, void*, void*, const Vec* axis)
{
    void* action = field<void*>(self, 8);
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    BoundFrame ref(*src);
    if (sub_09ce590(layer, &loc)) {
        auto wrap = [](float angle) {
            float degrees = fmodf(angle * 57.29578f, 360.0f);
            if (degrees < -180)
                degrees += 360;
            else if (degrees > 180)
                degrees -= 360;
            return degrees * 0.017453292f;
        };
        __m128 away = _mm_sub_ps(_mm_setzero_ps(), axis->m);
        float to = wrap(atan2f(away[0], away[2]));
        __m128 forward = strafeForward(loc.m_rot.m);
        float from = wrap(atan2f(forward[0], forward[2]));
        float angle = sub_0bf7940(&field<float>(action, 0x48), from, to, GetProcessDeltaTime(), 15.0f);
        float half = wrap(angle) * 0.5f;
        float sine = sinf(half);
        ref.sub_0a7c0a0(Vec(_mm_setr_ps(0, sine, 0, cosf(half))));
    } else {
        field<float>(action, 0x48) = 0;
    }
    SetApRefOnCurrentState(layer, ref);
}

// @func 0x00501050
uint32_t sub_0501050(void*, const BoundFrame* src, void* data, Unk_AnimStateLayer* layer)
{
    BoundFrame frame(*src);
    if (!field<bool>(data, 0x50))
        sub_09ce530(layer, &frame);
    return sub_09cd8e0(layer, 0xa2c04740, &frame, -1.0f);
}

// @func 0x005010a0
bool sub_05010a0(void* self, void* data, void* edge, const bool* flags)
{
    void* action = field<void*>(self, 8);
    auto* controller = field<MoveActionController*>(action, 0x28);
    auto* mode = sub_0472b10(at(controller->m_pOwner, 0x2528));
    if (__builtin_fabsf(field<float>(data, 0x94)) > *(const float*)(mode + 0xc0))
        return false;
    return withinCoverEnds(field<Vec>(action, 0xc0).m, edge, flags[2], flags[1]);
}

// @func 0x00501280
bool sub_0501280(void* self, Vec* out)
{
    void* data = field<void*>(self, 8);
    data = field<void*>(data, 0x50);
    out->m = _mm_sub_ps(_mm_setzero_ps(), field<Vec>(data, 0x30).m);
    return field<bool>(data, 0x50);
}

// @func 0x005012a0
void sub_05012a0(void*) {  }

// @func 0x005012b0
void sub_05012b0(void* self) { operator delete(self); }

// @func 0x005012c0
float sub_05012c0(void*) { return 0.6f; }

// @func 0x005012d0
bool sub_05012d0(void*) { return true; }

// @func 0x005012e0
bool sub_05012e0(void*) { return false; }

// @func 0x005012f0
bool sub_05012f0(void*) { return true; }

// @func 0x00501300
void sub_0501300(void*) {  }

// @func 0x00501310
uint32_t sub_0501310(void*, const BoundFrame* src, void* data, Unk_AnimStateLayer* layer,
                       Unk_AnimOverlays* overlays)
{
    overlays->sub_09ee180(sub_04b0050("cover-type-none"), false);
    BoundFrame frame(*src);
    if (!field<bool>(data, 0x50))
        sub_09ce530(layer, &frame);
    return sub_09cd8e0(layer, 0xa2c04740, &frame, -1.0f);
}

// @func 0x00501390
bool sub_0501390(void*, void*, void* data)
{
    return player_carry::resolve(field<Unk_ProcessHandle>(data, 0x40)) != NULL;
}

// @func 0x00501420
bool sub_0501420(void* self, Vec* out)
{
    void* data = field<void*>(self, 8);
    data = field<void*>(data, 0x50);
    out->m = _mm_sub_ps(_mm_setzero_ps(), field<Vec>(data, 0x30).m);
    return field<bool>(data, 0x50);
}

// @func 0x00501440
void sub_0501440(void* self)
{
    *(void***)self = vt_014bc300 + 2;
    field<uint32_t>(self, 0x1600) = 0;
    field<ICollCastJob>(self, 0xc30).ICollCastJob::~ICollCastJob();
    field<ICollCastJob>(self, 0xb60).ICollCastJob::~ICollCastJob();
    field<uint32_t>(self, 0xb40) = 0;
    field<uint32_t>(self, 0xb30) = 0;
    field<uint32_t>(self, 0xb20) = 0;
    field<ICollCastJob>(self, 0x220).ICollCastJob::~ICollCastJob();
    field<Unk_LookAimMode>(self, 0x170).Unk_LookAimMode::~Unk_LookAimMode();
    *(void***)self = vt_014e3a80 + 2;
    sub_0c7ea10((Unk_Allocator*)at(self, 0x10));
}

// @func 0x005014d0
void sub_05014d0(void* self)
{
    sub_0501440(self);
    operator delete(self);
}

// @func 0x00501570
void sub_0501570(MoveActionController* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    field<Unk_CoverApTracker>(self, 0x220).sub_043bf80(delta, lo, hi);
    relocate(field<char*>(self, 0x1608), delta, lo, hi);
    self->MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x005015d0
bool sub_05015d0(void* self)
{
    void* owner = field<void*>(self, 0x118);
    void* target = field<void*>(owner, 0x2640);
    using Query = bool (*)(void*, void*);
    return target && (*static_cast<Query**>(target))[0x40 / 8](target, field<void*>(owner, 0x2530));
}

// @func 0x00501600
void sub_0501600(void* self) { slot<void>(self, 0x30); }

// @func 0x00501610
void sub_0501610(void*) {  }

// @func 0x00501620
void sub_0501620(void* self)
{
    slot<void>(field<void*>(field<void*>(self, 0x118), 0x3e8), 0x198);
}

// @func 0x00501640
uint32_t* sub_0501640(uint32_t* out, void* self)
{
    *out = field<uint32_t>(self, 0x12c);
    return out;
}

// @func 0x00501650
uint32_t* sub_0501650(uint32_t* out, void* self)
{
    *out = field<uint32_t>(self, 0x12c) - field<uint32_t>(self, 0x128);
    return out;
}

// @func 0x00501670
float sub_0501670(void*) { return 0.0f; }

// @func 0x00501680
void sub_0501680(void*) {  }

// @func 0x00501690
void* sub_0501690(void* out)
{
    field<Vec>(out, 0) = _mm_setzero_ps();
    field<Vec>(out, 0x10) = _mm_setr_ps(0, 0, 1, 0);
    field<float>(out, 0x20) = 10.0f;
    field<bool>(out, 0x24) = false;
    return out;
}

// @func 0x005016c0
bool sub_05016c0(MoveActionController* self, void* data)
{
    if (self->sub_07f4f50(0, false) != 1)
        return false;
    auto* action = self->sub_07f4f20(0, false);
    return action && slot<bool>(field<void*>(action, 0x180), 0x68, data);
}

// @func 0x00501720
bool sub_0501720(void* self, Vec* a, Vec* b)
{
    if (field<U8>(self, 0x200)) {
        *a = field<Vec>(self, 0x1b0);
        *b = field<Vec>(self, 0x1c0);
        return true;
    }
    *b = _mm_setzero_ps();
    *a = _mm_setzero_ps();
    return false;
}

// @func 0x00501760
void* sub_0501760(void* self)
{ return field<bool>(self, 0x200) ? at(self, 0x1b0) : NULL; }

// @func 0x00501780
float sub_0501780(void* self) { return field<float>(self, 0x1610); }

// @func 0x00501790
void sub_0501790(void* self, float value) { field<float>(self, 0x1610) = value; }

// @func 0x005017a0
void sub_05017a0(void* self) { field<bool>(self, 0x1625) = true; }

// @func 0x005017b0
U32 sub_05017b0(MoveActionController* self)
{
    if (self->sub_07f4f50(0, false) == 3)
        return sub_04fffa0(self->m_pOwner).field_08;
    U32 id = sub_028c6d0(field<U32>(self->m_pOwner, 0x27d4));
    if (id)
        return id;
    auto query = [](Process* target, U32 msg) {
        Unk_BoxedValue answer, args[4];
        for (auto& arg : args) {
            arg.m_value = 0;
            arg.m_type = 0;
        }
        sub_0a71ca0(&answer, NULL, 0, msg, target ? target->m_pHandle : NULL, target ? target->field_8c : 0,
                    &args[0], &args[1], &args[2], &args[3]);
        return sub_0becf20((const BoxedValue*)&answer, false);
    };
    auto* mode = sub_0472b10(at(self->m_pOwner, 0x2528));
    id = *(const U32*)(mode + 0x74);
    Process* target = slot<Process*>(field<void*>(self->m_pOwner, 0x1088), 0x108, 7);
    if (target && query(target, 0xb1e5fa22) && *(const U32*)(mode + 0x78))
        id = *(const U32*)(mode + 0x78);
    if (id)
        return id;
    return query(self->m_pOwner, 0xf314f9b9) ? 0xfbca4cf0 : 0;
}

// @func 0x005019c0
const void* sub_05019c0(void* self)
{
    bool alternate = sub_03eb190();
    uint32_t id = alternate ? 0xd5d1080a : 0x17a16258;
    if (void* p = field<void*>(field<void*>(self, 0x118), 0x2640))
        if (slot<int>(p, 0x18) == 10)
            id = alternate ? 0x0df9178b : 0xde80fe2e;
    const uint8_t* mode = sub_0472b10(at(field<void*>(self, 0x118), 0x2528));
    uint32_t overrideId = *(const uint32_t*)(mode + 0xc8);
    return LookupPointer(overrideId ? overrideId : id);
}

// @func 0x00501a50
bool sub_0501a50(void*) { return false; }

// @func 0x00501a60
void sub_0501a60(void*) {  }

// @func 0x00501a70
bool sub_0501a70(void* self)
{
    if (sub_0472b10(at(field<void*>(self, 0x118), 0x2528))[0x9d])
        return false;
    auto layer = [self]() { return sub_09fad80(sub_07dcc00(field<Character*>(self, 0x118))); };
    if (sub_09cd890(layer()) == 0x41c84248)
        return false;
    return field<uint32_t>(sub_09fbdb0(layer()), 0x24) != 0x3bbe1bea;
}

// @func 0x00501af0
bool sub_0501af0(void* self)
{
    auto pad = [self]() { return &field<Unk_PlayerJoypad>(field<void*>(self, 0x118), 0x1cb0); };
    float amount = sub_07be490(pad(), 0);
    if (sub_07be4e0(pad(), 0x30765b5b, false))
        amount = 1.0f;
    return amount != 0.0f;
}

// @func 0x00501b60
void sub_0501b60(MoveActionController* self) { sub_05034b0(self); }

// @func 0x00501b70
void sub_0501b70(void* self)
{
    uint32_t id = sub_04b0050("melee-tell-inactive");
    auto* anim = sub_07dcc00(field<Character*>(self, 0x118));
    auto* overlays = field<Unk_AnimOverlays*>(anim, 0x48);
    if (!overlays->IsOverlaySet(id)) {
        overlays->sub_09ee180(id, false);
        slot<void>(self, 0xa0);
    }
    field<bool>(self, 0x130) = false;
    Character* player = field<Character*>(self, 0x118);
    if (!(field<uint8_t>(player, 0x40) & 4)) {
        // Q14: Promote the byte to the destination width before fetching the control.
        uint32_t value = sub_0472b10(at(player, 0x2528))[0x9b];
        void* control = sub_07dcc00(field<Character*>(self, 0x118));
        field<uint32_t>(sub_09fa7a0(control), 0x18) = value;
    }
}

// @func 0x00501c10
void sub_0501c10(void* self) { field<uint64_t>(self, 0x1618) = 0; }

// @func 0x00501c20
void sub_0501c20(void*) {  }

// @func 0x00501c30 sym=_Z11sub_0501c30P20MoveActionControllerPv
void sub_0501c30(MoveActionController* self, void* source)
{
    sub_050c730(self);
    U32 mode = slot<U32>(source, 0, self->m_pOwner);
    Vec motion = slot<Vec>(source, 8);
    Vec facing = slot<Vec>(source, 0x10);
    auto* action = self->sub_07f4f50(0, false) == 1 ? self->sub_07f4f20(0, false) : nullptr;
    if (action) {
        auto moveMode = [&]() { return (Unk_PlayerMoveMode*)at(self->m_pOwner, 0x2528); };
        auto* settings = sub_0472b10(moveMode());
        Vec selected = motion;
        auto zero = _mm_setzero_ps();
        auto dot = [](__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); };
        auto normalize = [zero](__m128 v) { return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), zero); };
        if (sub_0473030(moveMode())) {
            auto* movement = moveMode();
            Vec pos = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos;
            float a = sinf(*(const float*)(settings + 0x30) * 0.017453292f);
            float b = sinf(*(const float*)(settings + 0x34) * 0.017453292f);
            bool moving = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(motion.m, motion.m))) > 0;
            U32 out = 0;
            bool flag = false;
            selected = sub_0473370(movement, &pos, &motion, &out, moving, &flag, a, b);
            if (sub_0c6fcd0(selected))
                facing.m = dot(selected.m, facing.m) < 0 ? _mm_sub_ps(zero, selected.m) : selected.m;
        } else if (field<U32>(g_15f5110, 0x2e4) && g_15f5110[0x2ec]) {
            auto* path = sub_07824a0(&g_1643670, field<U32>(g_15f5110, 0x2e4), 0);
            if (path && sub_0785870(path) == 2) {
                // A two-point path constrains outward motion, fading near its endpoints.
                __m128 radius = _mm_set1_ps(field<float>(g_15f5110, 0x2e8));
                __m128 p = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos.m;
                __m128 a = _mm_blend_ps(p, sub_07855e0(path, 0).m, 0xd);
                __m128 b = _mm_blend_ps(p, sub_07855e0(path, 1).m, 0xd);
                __m128 axis = normalize(_mm_sub_ps(b, a));
                __m128 offset = _mm_sub_ps(p, a);
                __m128 along = UnkV_Dot3(offset, axis);
                __m128 away = _mm_sub_ps(offset, _mm_mul_ps(axis, along));
                __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(away, away));
                __m128 excess = _mm_max_ps(_mm_sub_ps(dist, radius), zero);
                if (_mm_cvtss_f32(excess) > 0) {
                    __m128 other = _mm_sub_ps(zero, UnkV_Dot3(axis, _mm_sub_ps(p, b)));
                    __m128 margin = _mm_min_ps(_mm_max_ps(along, zero), _mm_max_ps(other, zero));
                    __m128 weight = _mm_mul_ps(margin, UnkV_RecipNR(_mm_mul_ps(radius, _mm_set1_ps(4))));
                    weight = _mm_min_ps(_mm_max_ps(weight, zero), _mm_set1_ps(1));
                    __m128 normal = normalize(away);
                    auto restrict = [&](__m128 v) {
                        __m128 outward = _mm_max_ps(UnkV_Dot3(v, normal), zero);
                        return _mm_sub_ps(v, _mm_mul_ps(normal, _mm_mul_ps(outward, weight)));
                    };
                    motion.m = restrict(motion.m);
                    facing.m = normalize(restrict(facing.m));
                    auto* player = self->m_pOwner;
                    __m128 current = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos.m;
                    Vec corrected(_mm_sub_ps(current, _mm_mul_ps(_mm_mul_ps(weight, excess), normal)));
                    ((NdLocatableObject*)player)->sub_07cde20(corrected);
                }
            }
        }

        auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(self->m_pOwner), 0x48);
        U32 slope = sub_04b0050("slope-none");
        bool reset = false;
        if (sub_0472b10(moveMode())[0x99]) {
            Vec floor = sub_07f9960(at(self->m_pOwner, 0x1e30));
            float limit = slot<bool>(g_156a488, 0x50) ? 1.0f : 0.95f;
            if (slot<bool>(self->m_pOwner, 0x880) && floor.m[1] < limit) {
                __m128 downhill = horizontal(floor.m, facing.m);
                float forward = dot(facing.m, downhill);
                if (fabsf(forward) > 0.5f) {
                    slope = sub_04b0050(forward > 0 ? "slope-stair-down" : "slope-stair-up");
                    __m128 direction = horizontal(motion.m, facing.m);
                    float alignment = dot(downhill, direction);
                    auto sign = [](float x) { return x < 0 ? -1.0f : x >= 0 ? 1.0f : 0.0f; };
                    __m128 axis = _mm_mul_ps(downhill, _mm_set1_ps(sign(alignment)));
                    float turn = direction[0] * axis[2] - direction[2] * axis[0];
                    float cosine = fabsf(alignment);
                    float angle = acosf(cosine <= 1.0f ? cosine : 1.0f);
                    float half = (angle < 0.52359879f ? angle : 0.52359879f) * 0.5f;
                    float sine = sinf(half);
                    __m128 q = _mm_setr_ps(0, sign(turn) * sine, 0, cosf(half));
                    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
                    __m128 adjusted = UnkQ_Rotate(q, axis);
                    float side = sign(dot(facing.m, horizontal(adjusted, facing.m)));
                    facing.m = _mm_mul_ps(_mm_set1_ps(side), adjusted);
                    if (cosine < 0.707f) {
                        slope = sub_04b0050("slope-none");
                        reset = true;
                    }
                }
            }
        }
        if (!overlays->IsOverlaySet(slope) && sub_050c890(self, 0)) {
            overlays->sub_09ee180(slope, false);
            field<bool>(self, 0x1625) = true;
            if (!reset)
                field<U32>(self, 0x1620) = field<U32>(field<void*>(self->m_pOwner, 0xb0), 0x10);
        }

        __m128 velocity = _mm_mul_ps(normalize(selected.m), UnkV_SafeSqrt(UnkV_Dot3(motion.m, motion.m)));
        field<Vec>(action, 0x140).m = velocity;
        field<Vec>(action, 0xe0) = facing;
        field<Vec>(action, 0xd0).m = velocity;
        bool suppress = slot<bool>(source, 0x28);
        auto& flags = field<uint8_t>(action, 0x168);
        flags = (flags & ~0x10) | (suppress ? 0 : 0x10);
    }

    bool allowed = true;
    if (auto* item = slot<void*>(field<void*>(self->m_pOwner, 0x1088), 0x110)) {
        U32 index = sub_06c11b0(item) - 2;
        if (index <= 11)
            allowed = (0x5ec >> index) & 1;
    }
    bool active = slot<bool>(field<void*>(self->m_pOwner, 0x1170), 0x280);
    U32 tell = sub_04b0050(allowed && active ? "melee-tell-active" : "melee-tell-inactive");
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(self->m_pOwner), 0x48);
    if (!overlays->IsOverlaySet(tell)) {
        overlays->sub_09ee180(tell, false);
        slot<void>(self, 0xa0);
    }
    sub_050ca70(self, mode);

    auto enqueueStrafe = [&]() {
        self->CreateAction(1);
        auto* move = (Unk_MoveAction*)operator new(0x1d0);
        sub_0503570(move, self->m_pOwner, at(self, 0x1b0));
        self->sub_07f4cd0(0, move);
    };
    if (slot<bool>(source, 0x18) && !sub_04a5810(self->m_pOwner)) {
        if (self->sub_07f4f50(0, false) == 1) {
            self->sub_07f4e80(0, true);
            self->CreateAction(2);
            Character* player = self->m_pOwner;
            Vec dir = slot<Vec>(source, 0x20);
            self->sub_07f4cd0(0, sub_0534ec0(player, &dir));
            enqueueStrafe();
            sub_0017270(g_1565d90, 0x946afdb5, self->m_pOwner, NULL, &g_16207d0, NULL);
        }
    } else if (!slot<bool>(field<void*>(self->m_pOwner, 0x11a0), 0x108)) {
        if (sub_04fffa0(self->m_pOwner).field_0c && !sub_04a5810(self->m_pOwner)) {
            if (self->sub_07f4f50(0, false) != 3) {
                self->sub_07f4e80(0, true);
                self->CreateAction(3);
                void* storage = operator new(0x50);
                *(void***)storage = vt_014bc520 + 2;
                auto* align = (Unk_14bdb10*)operator new(0x10);
                *(void***)align = vt_014bc590 + 2;
                field<void*>(align, 8) = storage;
                auto* move = new (storage) Unk_14b9260(sub_0539660(align, NULL));
                move->ValidatePointers();
                *(void***)storage = vt_014bc520 + 2;
                field<bool>(storage, 0x48) = false;
                self->sub_07f4cd0(0, move);
            }
        } else if (self->sub_07f4f50(0, false) != 2 && self->sub_07f4f50(0, false) != 1) {
            self->sub_07f4e80(0, true);
            enqueueStrafe();
        }
    }

    bool enabled = field<U32>(sub_04a0d90(self->m_pOwner), 0x20) && field<bool>(self, 0x210);
    sub_0573fd0(at(self, 0x140), self->m_pOwner, enabled,
                enabled && field<bool>(self, 0x212), enabled && field<bool>(self, 0x211));
}

// @func 0x00502ca0
void sub_0502ca0(void* self, Process* player, float seconds)
{
    Unk_ProcessHandle h;
    h.m_pRec = player ? player->m_pHandle : NULL;
    h.m_id = player ? player->field_8c : 0;
    field<Unk_ProcessHandle>(self, 0x158) = h;
    sub_0a75080(&field<int32_t>(self, 0x168), seconds);
}

// @func 0x00502cd0
void sub_0502cd0(MoveActionController* self, U32 exitMode, uint8_t flag, float fade)
{
    bool low = (exitMode | 1) == 0x13;
    sub_0473160(at(self->m_pOwner, 0x2528), low, false);
    sub_0472bc0((Unk_PlayerMoveMode*)at(self->m_pOwner, 0x2528), true);
    auto* mode = at(self->m_pOwner, 0x2528);
    sub_04724c0(mode, sub_0472860(mode));

    U32 animId = 0x0fbf2ed2;
    bool mirror = false;
    switch (exitMode) {
    case 0x12:
    case 0x14:
        break;
    case 0x13:
    case 0x15:
        animId = 0x3a4ea035;
        mirror = true;
        break;
    default:
        sub_0776d40(&g_1642b90, "(animate-exit cover) not supported use exitmode cover-[high/low]-[left/right] instead.\n");
    }
    field<U32>(self, 0x210) = 1;
    auto& high = field<bool>(self, 0x213);
    high = !low;
    auto* settings = sub_0472b10(at(self->m_pOwner, 0x2528));
    if (settings[0xb9])
        high = false;
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(self->m_pOwner), 0x48);
    overlays->sub_09ee180(sub_04b0050(high ? "cover-type-high" : "cover-type-low"), false);
    field<bool>(self, 0x200) = true;

    auto track = sub_0588dc0(self->m_pOwner, animId, NULL, NULL);
    Locator loc;
    loc.m_pos.m = _mm_setzero_ps();
    loc.m_rot.m = _mm_setr_ps(0, 0, 0, 1);
    if (track.m_10) {
        U32 skel = slot<U32>(self->m_pOwner, 0x2c0, 0);
        auto* clip = (const Unk_9f99e0_Entry*)track.m_10;
        Locator from = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs();
        if (sub_09dce40(skel, clip, &from, &loc, mirror, 0.0f)) {
            float base = (settings[0x88] || settings[0xb9]) ? 0.9f : 1.6f;
            float height = sub_04a4c20(self->m_pOwner) * base;
            auto edge = [&](float offset) {
                __m128 p = _mm_setr_ps(offset, height, 0, height);
                return Vec(_mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, p)));
            };
            Vec a = edge(-0.5f), b = edge(0.5f);
            Vec normal(_mm_sub_ps(_mm_setzero_ps(), strafeForward(loc.m_rot.m)));
            Vec pos = field<BoundFrame>(self->m_pOwner, 0xd0).GetLocatorWs().m_pos;
            field<Unk_CoverApRef>(self, 0x1b0) = Unk_CoverApRef(a, b, normal, pos, NULL);
        }
    }

    BoundFrame ref(loc, field<BoundFrame>(self->m_pOwner, 0xd0));
    auto* layer = sub_09fad80(sub_07dcc00(self->m_pOwner));
    sub_09ce110(layer, 2);
    Unk_AnimFadeParams params;
    params.m_a0 = 0;
    params.m_a4 = params.m_a8 = fade;
    params.m_c8 = flag;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, animId, &params);
    field<bool>(self, 0x1624) = true;
}

// @func 0x00503270
void sub_0503270(void* self, uint32_t mode)
{
    const bool low = (mode & ~1u) == 18;
    const __m128 height = _mm_set1_ps(sub_04a4c20(field<Character*>(self, 0x118)) * (low ? 0.9f : 1.4f));
    const __m128 pos = field<BoundFrame>(field<void*>(self, 0x118), 0xd0).GetLocatorWs().m_pos.m;
    const __m128 top = _mm_blend_ps(pos, _mm_add_ps(UnkV_Splat1(pos), height), 2);
    auto* tracker = slot<Unk_CoverApTracker*>(self, 0x120);
    Locator anchor;
    anchor.m_pos = top;
    anchor.m_rot = _mm_setr_ps(0, 0, 0, 1);
    tracker->sub_043a5f0(&anchor, 6.2831855f);
}

// @func 0x00503330
Locator* sub_0503330(Locator* out, void* self)
{
    field<bool>(out, 0x20) = false;
    Character* player = field<Character*>(self, 0x118);
    if (field<uint8_t>(player, 0x578) & 1) {
        auto* layer = sub_09fad80(sub_07dcc00(player));
        field<bool>(out, 0x20) = sub_09ce590(layer, out);
        Vec pos = out->m_pos;
        auto& frame = field<BoundFrame>(field<void*>(self, 0x118), 0xd0);
        Locator loc = frame.GetLocatorWs();
        const __m128 y = UnkV_Splat1(loc.m_pos.m);
        out->m_pos = _mm_unpackhi_ps(_mm_unpackhi_ps(UnkV_Splat0(pos.m), UnkV_Splat2(out->m_pos.m)), y);
    }
    return out;
}

// @func 0x005033c0
void* sub_05033c0(void* self) { return at(self, 0x220); }

// @func 0x005033d0
bool sub_05033d0(void* self)
{
    return field<uint64_t>(g_1524a70.field_18, 0x28) == field<uint64_t>(self, 0x1618);
}

// @func 0x005033f0
void sub_05033f0(void* self)
{
    Vec pos = worldPosition(field<BoundFrame>(field<void*>(self, 0x118), 0xd0));
    Unk_FeatureSphere sphere = {_mm_blend_ps(pos.m, _mm_set1_ps(2.5f), 8), _mm_setzero_ps()};
    void* data = field<void*>(field<void*>(self, 0x118), 0x1e08);
    auto& count = field<uint32_t>(self, 0x1600);
    count = 0;
    ScopedTempAllocator temp("", 0, "");
    sub_06e6740(&sphere, &pos, &count, data);
}

// @func 0x005034a0
uint32_t* sub_05034a0(uint32_t* out, void* self)
{
    *out = field<uint32_t>(self, 0x1620);
    return out;
}

// @func 0x005034b0
void sub_05034b0(MoveActionController* self)
{
    if (!field<bool>(self, 0x1624)) {
        player_carry::save(field<Unk_ProcessHandle>(self, 0x1f0), NULL);
        field<bool>(self, 0x200) = false;
        field<uint32_t>(self, 0x210) = 0;
        sub_0936f40(at(self, 0xb60));
        sub_0936f40(at(self, 0xc30));
        field<uint32_t>(self, 0x1600) = 0;
    }
    field<bool>(self, 0x1624) = false;
    self->sub_07f4e80(0, true);
    self->CreateAction(1);
    auto* action = (Unk_MoveAction*)operator new(0x1d0);
    sub_0503570(action, self->m_pOwner, at(self, 0x1b0));
    self->sub_07f4cd0(0, action);
}

// @func 0x00503570
void sub_0503570(void* self, Character* player, void* data)
{
    *(void***)self = vt_014bc450 + 2;
    auto* align = (Unk_14bdb10*)operator new(0x10);
    *(void***)align = vt_014bc4d0 + 2;
    field<void*>(align, 8) = self;
    auto* move = sub_0539660(align, NULL);
    auto* action = new (self) Unk_14b9260(move);
    action->ValidatePointers();
    *(void***)self = vt_014bc450 + 2;
    field<uint32_t>(self, 0x48) = 0;
    player_carry::save(field<Unk_ProcessHandle>(self, 0xa0), NULL);
    field<bool>(self, 0xb0) = false;
    sub_0501690(at(self, 0xd0));
    sub_0501690(at(self, 0x100));
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0x70000000;
    field<uint16_t>(self, 0x158) = 0;
    field<uint32_t>(self, 0x15c) = 0x70000000;
    field<uint16_t>(self, 0x160) = 0;
    field<uint32_t>(self, 0x164) = 0;
    auto* machine = new (at(self, 0x170)) Unk_Fsm_14f2948;
    *(void***)machine = vt_014bc4f8 + 2;
    field<void*>(self, 0x50) = data;

    auto& frame = field<BoundFrame>(player, 0xd0);
    field<Vec>(self, 0xe0) = strafeForward(frame.GetLocatorWs().m_rot.m);
    field<Vec>(self, 0xd0) = _mm_setzero_ps();
    field<Vec>(self, 0x130) = _mm_setzero_ps();
    field<Vec>(self, 0x140) = _mm_setzero_ps();
    field<uint32_t>(self, 0x48) = 0;
    field<uint16_t>(self, 0x158) = 0;
    field<uint16_t>(self, 0x160) = 0;
    field<uint8_t>(self, 0x168) &= 0xf8;
    field<Vec>(self, 0xc0) = frame.GetLocatorWs().m_pos;
    field<uint32_t>(self, 0x150) = 0xc0000000;
    uint32_t size = slot<uint32_t>(self, 0x68);
    machine->InitRaw(self, size < 32 ? 32 : size, 0);
    slot<void>(self, 0x60);
    machine->sub_0c02960();
    field<Vec>(self, 0x100) = field<Vec>(self, 0xd0);
    field<Vec>(self, 0x110) = field<Vec>(self, 0xe0);
    field<bool>(self, 0x124) = field<bool>(self, 0xf4);
    field<uint32_t>(self, 0x120) = field<uint32_t>(self, 0xf0);
    field<bool>(self, 0x124) = true;
    field<uint8_t>(self, 0x168) &= 0xe7;
    field<uint32_t>(self, 0x164) = field<uint32_t>(field<void*>(player, 0xb0), 0x10);
}

// @func 0x00503880
void sub_0503880(void* self)
{
    *(void***)self = vt_014bc450 + 2;
    field<Unk_Fsm_14f2948>(self, 0x170).Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
}

// @func 0x005038a0
void sub_05038a0(void* self)
{
    sub_0503880(self);
    operator delete(self);
}

// @func 0x005038e0
void sub_05038e0(void* self, Character* player)
{
    sub_049a390(self, player);
    field<uint64_t>(sub_09f9630(sub_07dcc00(player)), 0x78) = 0;
}

// @func 0x00503910 sym=_Z11sub_0503910PvP9Character
void sub_0503910(void* self, Character* player)
{
    auto tracker = [self]() -> Unk_CoverApTracker& {
        return field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70);
    };
    bool valid = sub_0935fa0((Unk_CastJob*)&tracker());
    auto& frame = field<BoundFrame>(player, 0xd0);
    auto& rays = tracker();
    Vec pos = frame.GetLocatorWs().m_pos;
    rays.sub_043a7e0(&pos, 0.6f);
    Unk_ProcessHandle owner;
    player_carry::save(owner, player);
    tracker().sub_043af70(owner, true);

    auto hasSlot = [player](size_t offset) {
        auto* l = sub_09fad80(sub_07dcc00(player));
        uint64_t mask = field<uint64_t>(l, offset);
        uint64_t bit = ~mask & (mask + 1);
        return bit && U32(63 - __builtin_clzll(bit)) < field<U32>(l, offset + 8);
    };
    auto copyMotion = [self](size_t to, size_t from) {
        field<Vec>(self, to) = field<Vec>(self, from);
        field<Vec>(self, to + 0x10) = field<Vec>(self, from + 0x10);
        field<bool>(self, to + 0x24) = field<bool>(self, from + 0x24);
        field<U32>(self, to + 0x20) = field<U32>(self, from + 0x20);
    };
    if (!hasSlot(0x4d0) || !hasSlot(0x4a8)) {
        copyMotion(0xd0, 0x100);
        sub_09f9630(sub_07dcc00(player));
        return;
    }

    void* control = sub_07dcc00(player);
    auto* layer = sub_09fad80(control);
    sub_09ce110(layer, 2);
    sub_0505880(self, player, layer);
    auto* mode = at(player, 0x2528);
    auto* settings = sub_0472b10(mode);
    auto* info = sub_09f9630(control);
    auto* overlays = field<Unk_AnimOverlays*>(control, 0x48);
    field<U32>(info, 0x80) = overlays->IsOverlaySet(sub_04b0050("slope-none")) ? (settings ? settings[4] : 1) : 0;
    field<U32>(info, 0x84) = 1;
    auto& flags = field<uint8_t>(self, 0x168);
    if (flags & 1) {
        sub_051edd0(player);
        if (slot<bool>(field<void*>(self, 0x180), 0x40) && !slot<bool>(player, 0x6c8))
            sub_0505ac0(player);
        copyMotion(0xd0, 0x100);
        flags &= ~1;
        return;
    }

    auto overlayActive = [&](const char* name) {
        auto* sets = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
        return sets->IsOverlaySet(sub_04b0050(name));
    };
    bool low = sub_0472b10(mode)[0xb9] && overlayActive("cover-type-low");
    auto* limits = (const float*)LookupPointer(low ? 0x9b044854 : 0x0c1e3b92);
    sub_0505ca0(self, player, limits);
    sub_049a3e0(self, player);
    auto& input = field<Vec>(self, 0x140);
    auto& desired = field<Vec>(self, 0x130).m;
    __m128 raw = input.m;
    desired = sub_051f0b0(player, &input).m;

    auto canUseCover = [&]() {
        if (slot<bool>(field<void*>(player, 0x1088), 0x2f8))
            return false;
        auto* current = sub_0472b10(mode);
        if (!current[0x9a])
            return false;
        if (current[0xb9])
            return true;
        if (sub_0a7f180(player, 0x8772b249) || slot<bool>(field<void*>(player, 0x1198), 0x58))
            return false;
        return (current[0x9a] && !sub_064c2b0()) || current[0xb9];
    };
    if (canUseCover()) {
        if (CheckForCoverShareMove(self, player) || sub_0506810(self, player) ||
            CheckForCoverShareEntrance(self, player))
            return;
        if (sub_0507c40(self, player, settings)) {
            auto& machine = field<Unk_Fsm_14f2948>(self, 0x170);
            machine.SetupNextState(&g_15f3cb0, NULL, 0);
            machine.sub_0c02960();
            return;
        }
        sub_0508e50(self, player);
    }

    auto length = [](__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); };
    auto planarLength = [&](__m128 v) { return length(_mm_blend_ps(v, _mm_setzero_ps(), 0xa)); };
    auto wrap = [](float angle) {
        float r = fmodf(angle, 360.0f);
        return r < -180.0f ? r + 360.0f : r > 180.0f ? r - 360.0f : r;
    };
    auto heading = [&](__m128 v) { return wrap(atan2f(v[0], v[2]) * 57.29578f); };
    auto inAction = [self](U32 id) {
        auto* state = field<void*>(self, 0x180);
        return state && field<U32>(field<void*>(state, 0x10), 0x10) == id;
    };
    float speed = length(raw);
    if (sub_0508f50(self, player, &input, limits, speed)) {
        desired = input.m = _mm_setzero_ps();
        speed = 0;
    }
    float horizontalSpeed = planarLength(desired);
    if (inAction(0xbd95d56b) && horizontalSpeed > 0) {
        U32 tick = field<U32>(field<void*>(player, 0xb0), 0x10);
        if (I32(tick - field<U32>(self, 0x164)) / 300.0f > 0.5f && !field<bool>(player, 0x1e18)) {
            field<float>(player, 0x1e14) = heading(desired);
            field<bool>(player, 0x1e18) = true;
        }
    }

    float animSpeed = horizontalSpeed;
    if (inAction(0x3b2e5d43)) {
        if (horizontalSpeed < __FLT_MIN__)
            animSpeed = 1.0f;
        else if (!settings[0x88])
            animSpeed = horizontalSpeed < 2.0f ? horizontalSpeed : 2.0f;
    }
    sub_051ed80(player, animSpeed);
    field<float>(info, 0x78) = horizontalSpeed;
    auto* turn = at(player, 0x1e20);
    __m128 original = desired;
    if (!sub_0566740(turn, player)) {
        __m128 from = field<Vec>(player, 0x1e90).m;
        if (sub_09cd8b0(layer) == 0x505945f9)
            from = field<Vec>(self, 0x100).m;
        __m128 to = desired;
        __m128 zero = _mm_setzero_ps();
        if (from[1] > 0) {
            // Remove motion along the slope normal while preserving the requested speed.
            __m128 up = _mm_setr_ps(0, 1, 0, 0);
            __m128 side = _mm_sub_ps(_mm_mul_ps(from, _mm_set_ss(1)),
                                     _mm_mul_ps(_mm_permute_ps(from, 9), up));
            __m128 cross = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(from, side), 9),
                                     _mm_mul_ps(from, _mm_permute_ps(side, 0x52)));
            __m128 plane = _mm_permute_ps(cross, 9);
            __m128 normal = UnkV_NormalizeOr(plane, UnkV_Dot3(plane, plane), up);
            __m128 projected = _mm_sub_ps(to, _mm_mul_ps(normal, UnkV_Dot3(to, normal)));
            to = _mm_mul_ps(UnkV_NormalizeOr(projected, UnkV_Dot3(projected, projected), zero),
                            UnkV_SafeSqrt(UnkV_Dot3(to, to)));
        } else {
            from = _mm_blend_ps(from, zero, 0xa);
        }
        __m128 delta = _mm_sub_ps(to, from);
        float rate = *(const float*)(settings + 0xb0);
        __m128 unit = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), zero);
        float dist = length(delta);
        float step = GetProcessDeltaTime() * rate;
        desired = _mm_add_ps(from, _mm_mul_ps(_mm_set1_ps(dist < step ? dist : step), unit));
    }
    field<Vec>(self, 0xd0).m = desired;
    field<bool>(self, 0xf4) = horizontalSpeed == 0;
    field<U32>(self, 0xf0) = *(const U32*)(settings + 0xa8);
    if (sub_04ad6a0(player))
        field<U32>(self, 0xf0) = *(const U32*)(settings + 0xac);

    float facing = heading(strafeForward(frame.GetLocatorWs().m_rot.m));
    auto relative = [&](__m128 v) {
        if (planarLength(v) > 0.01f)
            return wrap(heading(v) - facing);
        return wrap(field<float>(sub_04a0d90(player), 0x1c));
    };
    float angle = relative(desired);
    float requested = relative(original);
    if (sub_0566910(turn, player))
        sub_0566470(turn, player, 0, angle, g_10efbb8, *(const float*)(settings + 0xb4));
    field<float>(info, 0x90) = requested;
    field<float>(info, 0x7c) = wrap(facing - heading(field<Vec>(self, 0xe0).m));
    if (valid)
        sub_0509600(self, player, layer, info, overlays, limits, settings, speed);

    Clock* clock = sub_0a74fc0();
    if (overlayActive("slope-none") && settings[0x98]) {
        auto* data = sub_09fa7b0(control);
        float change = wrap(wrap(requested) - wrap(field<float>(data, 4)));
        auto reversed = [&](size_t offset) {
            auto stick = sub_07be450((Unk_PlayerJoypad*)at(player, 0x1cb0), 0);
            auto mag = [](Unk_JoypadVec2 v) { return sqrtf(v.x * v.x + v.y * v.y); };
            float a = mag(stick);
            if (a < 0.8f)
                return false;
            auto prev = field<Unk_JoypadVec2>(player, offset);
            float b = mag(prev);
            if (b < 0.8f)
                return false;
            float u = a > 1.0842022e-19f ? 1.0f / a : 1.0f;
            float v = b > 1.0842022e-19f ? 1.0f / b : 1.0f;
            return (stick.x * u) * (prev.x * v) + (stick.y * u) * (prev.y * v) < 0;
        };
        if ((fabsf(change) > *(const float*)(settings + 0xd4) && horizontalSpeed > 0) ||
            reversed(0x1dd0) || reversed(0x1dd8) || reversed(0x1de0)) {
            U32 id = fabsf(requested) <= 90 ? 0xf492d1e7 : 0xb1b6f04e;
            if (sub_09cd010(layer, id)) {
                sub_09cd8e0(layer, id, NULL, -1.0f);
                sub_05667c0(turn, player, requested);
                field<U32>(self, 0x150) = field<U32>(clock, 0x10);
            }
        }
    }
    if (!sub_04a0890(player)->pad_30) {
        U32 id = 0x41c84248;
        if (horizontalSpeed > 0)
            id = fabsf(angle) > 90 ? 0x18b42c6c : 0x9c07ca40;
        if (overlays->IsOverlaySet(sub_04b0050("cover-dir-into-right")))
            id = 0x3a4ea035;
        else if (overlays->IsOverlaySet(sub_04b0050("cover-dir-into-left")))
            id = 0x0fbf2ed2;
        BoundFrame ref;
        sub_09ce530(layer, &ref);
        RequestTransitionByFinalState(layer, id, &ref, NULL);
    }
    field<U32>(info, 0xa0) = field<U32>(player, 0x2af0);
    sub_050a910(self, player);
    copyMotion(0x100, 0xd0);
}

// @func 0x00504d80
void sub_0504d80(void* self, Character* player)
{
    Process* target = slot<Process*>(field<void*>(player, 0x11d0), 0x60);
    auto& saved = field<Unk_ProcessHandle>(player, 0x1f70);
    if (target)
        player_carry::save(saved, target);
    auto& frame = field<BoundFrame>(player, 0xd0);
    __m128 before = frame.GetLocatorWs().m_pos.m;
    sub_049a4b0(self, player);
    __m128 after = frame.GetLocatorWs().m_pos.m;
    if (target)
        player_carry::save(saved, NULL);

    auto* mode = at(player, 0x2528);
    U32 id = 0x0c1e3b92;
    if (sub_0472b10(mode)[0xb9]) {
        auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
        if (overlays->IsOverlaySet(sub_04b0050("cover-type-low")))
            id = 0x9b044854;
    }
    auto* config = (const float*)LookupPointer(id);
    auto* cover = field<Unk_CoverApRef*>(self, 0x50);
    auto active = [&](size_t offset) {
        if (config[3] >= 0.0f && field<bool>(self, offset + 5)) {
            U32 now = field<U32>(sub_0a74fc0(), 0x10);
            if (I32(now - field<U32>(self, offset)) >= I32(config[3] * 300.0f))
                return false;
        }
        return field<bool>(self, offset + 4);
    };
    bool left = active(0x154);
    bool right = active(0x15c);

    // Check both end planes against the uncorrected position.
    __m128 corrected = after;
    auto constrain = [&](bool first) {
        __m128 n = cover->field_30.m;
        __m128 tangent = _mm_setr_ps(n[2], n[1], -n[0], n[1]);
        if (!first)
            tangent = _mm_sub_ps(_mm_setzero_ps(), tangent);
        __m128 endpoint = first ? cover->field_00.m : cover->field_10.m;
        __m128 limit = _mm_add_ps(_mm_mul_ps(tangent, _mm_set1_ps(0.45f)), endpoint);
        __m128 dist = UnkV_Dot3(tangent, _mm_sub_ps(after, limit));
        if (_mm_cvtss_f32(dist) >= 0.0f)
            return false;
        corrected = _mm_sub_ps(after, _mm_mul_ps(tangent, dist));
        return true;
    };
    left = left && constrain(true);
    right = right && constrain(false);
    if (left && right)
        corrected = _mm_add_ps(after, _mm_mul_ps(_mm_sub_ps(corrected, after), _mm_set1_ps(0.5f)));

    auto& flags = field<uint8_t>(self, 0x168);
    flags = (flags & ~6) | (left ? 2 : 0) | (right ? 4 : 0);
    auto start = [&](size_t offset) {
        if (!field<bool>(self, offset + 5))
            field<U32>(self, offset) = field<U32>(sub_0a74fc0(), 0x10);
        field<bool>(self, offset + 5) = true;
    };
    if (left)
        start(0x154);
    if (flags & 4)
        start(0x15c);

    auto inAction = [self](U32 id) {
        auto* action = field<void*>(self, 0x180);
        return action && field<U32>(field<void*>(action, 0x10), 0x10) == id;
    };
    Vec pos(after);
    if (!inAction(0x3b2e5d43)) {
        pos.m = _mm_add_ps(after, _mm_mul_ps(_mm_sub_ps(corrected, after), _mm_set1_ps(0.9f)));
        float dt = GetProcessDeltaTime();
        if (dt > 0.0f && !inAction(0x04ceb1c5)) {
            __m128 inv = UnkV_RecipNR(_mm_set1_ps(dt));
            auto speed = [inv](__m128 delta) {
                return _mm_cvtss_f32(_mm_mul_ps(inv, UnkV_SafeSqrt(UnkV_Dot3(delta, delta))));
            };
            if (speed(_mm_sub_ps(pos.m, before)) > speed(_mm_sub_ps(before, after)) + 0.005f)
                pos.m = after;
        }
    }

    auto* settings = sub_0472b10(mode);
    float base = (settings[0x88] || settings[0xb9]) ? 0.9f : 1.6f;
    Locator probe;
    probe.m_pos.m = corrected;
    probe.m_pos.m[1] += sub_04a4c20(player) * base;
    probe.m_rot.m = _mm_setr_ps(0, 0, 0, 1);
    field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70).sub_043a5f0(&probe, 6.2831855f);
    field<Vec>(self, 0xc0).m = corrected;
    ((NdLocatableObject*)player)->sub_07cde20(pos);
}

// @func 0x00505330
void sub_0505330(void* self, Character* player)
{
    sub_049a500(self, player);
    auto* turn = at(player, 0x1e20);
    if (!sub_0566910(turn, player)) {
        auto hasSlot = [player](size_t offset) {
            auto* layer = sub_09fad80(sub_07dcc00(player));
            uint64_t mask = field<uint64_t>(layer, offset);
            uint64_t bit = ~mask & (mask + 1);
            return bit && U32(63 - __builtin_clzll(bit)) < field<U32>(layer, offset + 8);
        };
        if (!hasSlot(0x4d0) || !hasSlot(0x4a8))
            return;

        auto* mode = at(player, 0x2528);
        __m128 source = sub_0472b10(mode)[0x9b] ? field<Vec>(self, 0xd0).m : field<Vec>(player, 0x1e90).m;
        __m128 planar = _mm_blend_ps(source, _mm_setzero_ps(), 0xa);
        auto& frame = field<BoundFrame>(player, 0xd0);
        auto wrap = [](float angle) {
            float r = fmodf(angle, 360.0f);
            return r < -180.0f ? r + 360.0f : r > 180.0f ? r - 360.0f : r;
        };
        __m128 dir = horizontal(planar, strafeForward(frame.GetLocatorWs().m_rot.m));
        float target = wrap(atan2f(dir[0], dir[2]) * 57.29578f);
        __m128 forward = strafeForward(frame.GetLocatorWs().m_rot.m);
        float current = wrap(atan2f(forward[0], forward[2]) * 57.29578f);
        float change = wrap(target - current);
        __m128 length = UnkV_SafeSqrt(UnkV_Dot3(planar, planar));
        if (_mm_cvtss_f32(length) > 0.1f) {
            float speed = g_10efbb8;  // 20.0 in the image
            float limit = *(const float*)(sub_0472b10(mode) + 0xb4);
            sub_0566470(turn, player, 0, change, speed, limit);
        } else if (sub_04a0890(player)->pad_30) {
            return;
        }
    }
    field<U32>(self, 0x164) = field<U32>(field<void*>(player, 0xb0), 0x10);
}

// @func 0x00505730
void sub_0505730(void* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(field<char*>(self, 0x50), delta, lo, hi);
    slot<void>(at(self, 0x170), 0x10, delta, lo, hi);
    sub_049a530(self, delta, lo, hi);
}

// @func 0x005057a0
bool sub_05057a0(void* self)
{
    return field<Unk_Fsm_14f2948>(self, 0x170).SetupNextState(&g_15f3c98, NULL, 0);
}

// @func 0x005057c0
uint32_t sub_05057c0(void*) { return 0x20; }

// @func 0x005057d0
void* sub_05057d0(void* out, void* self)
{
    void* data = field<void*>(self, 8);
    field<Vec>(out, 0) = field<Vec>(data, 0xd0);
    field<Vec>(out, 0x10) = field<Vec>(data, 0xe0);
    field<bool>(out, 0x24) = field<bool>(data, 0xf4);
    field<uint32_t>(out, 0x20) = field<uint32_t>(data, 0xf0);
    return out;
}

// @func 0x00505810
void* sub_0505810(void* out, void*, void*, void*, void* src)
{
    field<Vec>(out, 0) = field<Vec>(src, 0);
    field<Vec>(out, 0x10) = field<Vec>(src, 0x10);
    return out;
}

// @func 0x00505830
void sub_0505830(void* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{ relocate(field<char*>(self, 8), delta, lo, hi); }

// @func 0x00505850
void sub_0505850(void* self)
{
    ((Unk_Fsm_14f2948*)self)->Unk_Fsm_14f2948::~Unk_Fsm_14f2948();
}

// @func 0x00505860
void sub_0505860(void* self)
{
    sub_0505850(self);
    operator delete(self);
}

// @func 0x00505880
void sub_0505880(void* self, Character* player, Unk_AnimStateLayer* layer)
{
    auto* snapshot = sub_09fbdb0(layer);
    void* info = snapshot ? field<void*>(snapshot, 0x58) : NULL;
    bool active = sub_09f62b0((const Unk_DcAnimState*)snapshot, 0xa2c04740);
    bool shared = active && info && field<U32>(info, 0x38);
    auto canUseCover = [&]() {
        if (slot<bool>(field<void*>(player, 0x1088), 0x2f8))
            return false;
        auto* mode = sub_0472b10(at(player, 0x2528));
        if (!mode[0x9a])
            return false;
        if (mode[0xb9])
            return true;
        if (sub_0a7f180(player, 0x8772b249) || slot<bool>(field<void*>(player, 0x1198), 0x58))
            return false;
        return (mode[0x9a] && !sub_064c2b0()) || mode[0xb9];
    };
    auto& machine = field<Unk_Fsm_14f2948>(self, 0x170);
    auto change = [&](U32 id, const Unk_FsmStateDesc* desc) {
        void* current = field<void*>(self, 0x180);
        if (!current || field<U32>(field<void*>(current, 0x10), 0x10) != id)
            machine.SetupNextState(desc, NULL, 0);
    };
    if (!canUseCover()) {
        if (active) {
            BoundFrame frame;
            sub_09ce530(layer, &frame);
            sub_09cd8e0(layer, 0xa2c04740, &frame, -1.0f);
        }
        change(0xbd95d56b, &g_15f3c98);
    } else if (shared) {
        change(0x3b2e5d43, &g_15f3ce0);
    } else if (active) {
        change(0x53f9fb97, &g_15f3cc8);
    } else {
        U32 state = sub_09cd890(layer);
        if (state == 0x74663a74 || state == 0x04f9410e)
            change(0x04ceb1c5, &g_15f3cb0);
        else
            change(0xbd95d56b, &g_15f3c98);
    }
    machine.sub_0c02960();
}

// @func 0x00505ac0
void sub_0505ac0(Character* player)
{
    if (!g_152027c || slot<bool>(field<void*>(player, 0x1140), 0x38)
        || slot<bool>(field<void*>(player, 0x1140), 0x40))
        return;
    void* anim = sub_07dcc00(player);
    auto* overlays = field<Unk_AnimOverlays*>(anim, 0x48);
    if (overlays->IsOverlaySet(sub_04b0050("crouch-change-none")))
        return;
    auto* layer = sub_09fa100(anim, 0x16aeb5);
    if (!layer || sub_09c6e60(layer)) {
        auto* created = sub_09f9fe0(anim, 0x16aeb5, 0x64815209, 2, 15);
        if (!(field<U8>(anim, 0x288) & 1)) {
            field<void*>(created, 0x520) = g_1512c00;
            field<void*>(created, 0x528) = g_1512c10;
        }
        sub_09f5120(created, 1.0f, 0.2f, 1);
        return;
    }
    field<bool>(layer, 0x4e8) = true;
    sub_09c6ed0(layer);
    Unk_AnimFadeParams params(0, 0.2f, 0.2f, 1);
    sub_09cd0d0(layer, 0x64815209, &params);
    sub_09f5120(layer, 1.0f, 0.2f, 1);
}

// @func 0x00505ca0
void sub_0505ca0(void* self, Character* player, const float* settings)
{
    if (!field<bool>(field<void*>(self, 0x50), 0x50) ||
        !slot<bool>(field<void*>(self, 0x180), 0x38))
        return;

    auto& motion = field<Vec>(self, 0x140).m;
    __m128 length = UnkV_SafeSqrt(UnkV_Dot3P(motion, motion));
    if (!(_mm_cvtss_f32(length) > 0.0f))
        return;

    if (g_15f3cf8)
        field<BoundFrame>(player, 0xd0).GetLocatorWs();
    __m128 dir = _mm_mul_ps(motion, UnkV_RsqrtNR(UnkV_Dot3P(motion, motion)));
    __m128 normal = field<Vec>(field<void*>(self, 0x50), 0x30).m;
    float dot = _mm_cvtss_f32(UnkV_Dot3P(normal, dir));
    if (g_15f3cf8) {
        sub_0c84610(2);
        sub_0c84640("Angle: %f\n", 90.0f - acosf(fabsf(dot)) * 57.29578f);
    }

    // Shallow approach: slide along the plane without losing speed.
    const float slope = fabsf(dot);
    if (dot > 0.0f && cosf((90.0f - settings[2]) * 0.017453292f) > slope) {
        __m128 tangent = _mm_sub_ps(motion, _mm_mul_ps(normal, UnkV_Dot3P(normal, motion)));
        motion = _mm_mul_ps(length, _mm_mul_ps(tangent, UnkV_RsqrtNR(UnkV_Dot3P(tangent, tangent))));
    }
    if (g_15f3cf8)
        field<BoundFrame>(player, 0xd0).GetLocatorWs();
}

// @func 0x00505f50 sym=_Z22CheckForCoverShareMovePvP9Character
bool CheckForCoverShareMove(void* self, Character* player)
{
    auto* layer = sub_09fad80(sub_07dcc00(player));
    auto& motion = field<Vec>(self, 0xd0).m;
    float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(motion, motion)));
    if (speed <= __FLT_MIN__)
        return false;

    BoundFrame ref;
    auto* mode = at(player, 0x2528);
    uint8_t stance = sub_0472b10(mode)[0x88];
    auto* cover = field<Unk_CoverApSearchResult*>(self, 0x50);
    Vec normal = cover->m_cover.field_30;
    auto* direction = cover->m_found ? &normal : nullptr;
    auto& frame = field<BoundFrame>(player, 0xd0);
    Vec pos = frame.GetLocatorWs().m_pos;
    auto& tracker = field<Unk_CoverApTracker>(cover, 0x70);
    auto result = tracker.sub_043b980(player, &pos, &ref, (const void*)(uintptr_t)stance, direction, 3.0f);
    if (result.m_found && field<bool>(self, 0xb0)) {
        Vec current = frame.GetLocatorWs().m_pos;
        result.m_cover = sub_043d560(&result.m_cover, &field<Unk_CoverApRef>(self, 0x60),
                                     &current, false, 0.996f, -1.0f);
    }
    auto* other = Unk_ProcessFromHandle(result.m_cover.field_40, result.m_cover.field_48);
    if (!other || !result.m_found)
        return false;

    auto change = [&](Unk_FsmStateDesc* desc) {
        auto& machine = field<Unk_Fsm_14f2948>(self, 0x170);
        machine.SetupNextState(desc, NULL, 0);
        machine.sub_0c02960();
        return true;
    };
    Locator anchor = ref.GetLocatorWs();
    __m128 local = UnkQ_InvRotate(anchor.m_rot.m, motion);
    bool positive = local[0] > 0;
    auto* action = field<void*>(self, 0x180);
    if (action && field<U32>(field<void*>(action, 0x10), 0x10) == 0x3b2e5d43) {
        if (local[2] < -0.9f && fabsf(local[0]) < fabsf(local[2])) {
            sub_09cd8e0(layer, 0xa2c04740, NULL, -1.0f);
            return change(&g_15f3c98);
        }
    } else {
        if (fabsf(local[0]) < __FLT_MIN__)
            return false;
        Locator origin = ref.GetLocatorWs();
        __m128 offset = _mm_sub_ps(frame.GetLocatorWs().m_pos.m, origin.m_pos.m);
        if (positive == (UnkQ_InvRotate(origin.m_rot.m, offset)[0] > 0.0f))
            return false;
    }

    auto overlays = [player]() { return field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48); };
    U32 move = positive ? 0x1cb7d4cb : 0x165624dc;
    U32 previous = overlays()->sub_09ee550(0x50354075);
    U32 a = slot<U32>(player, 0x270);
    U32 b = slot<U32>(other, 0x270);
    U32 set = sub_04ff5c0(a, b);
    RECON_ASSERT(set, "coverShareoverlayMode",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/t1-player-strafe-state.cpp",
        "CheckForCoverShareMove", 0x7ff);
    overlays()->sub_09ee180(set, false);
    auto restore = [&]() {
        overlays()->sub_09ee180(previous, false);
        return false;
    };
    if (!sub_09ccfd0(layer, move))
        return restore();
    auto* inst = sub_09fbd50(layer);
    auto* entry = (void*)sub_09e39c0(inst, move, (void*)sub_09fa790(sub_07dcc00(player)));
    if (!entry || !field<void*>(entry, 0x20))
        return restore();
    auto* state = field<void*>(entry, 0x20);
    auto* anim = sub_09f99e0(sub_07dcc00(player), field<U32>(state, 0x20));
    if (!anim) {
        sub_0c84610(2);
        auto* name = slot<const char*>(other, 0x30);
        auto* clip = sub_09f9990(sub_07dcc00(player), field<U32>(state, 0x20));
        sub_0c84640("%s cover share anim %s is missing! (untranslated name = %s)\n", name, clip, "");
        return restore();
    }

    Vec error(_mm_set1_ps(__FLT_MAX__));
    U32 skel = slot<U32>(player, 0x2c0, 0);
    Vec point = frame.GetLocatorWs().m_pos;
    float phase = sub_050aca0(self, skel, anim, &point, &anchor, &error);
    if (!(phase > 0.0f))
        return restore();

    U32 id = field<U32>(state, 8);
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = 0.4f;
    params.m_a8 = 0.3f;
    params.m_c8 = 1;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, id, &params);
    sub_04740f0(mode, false);
    motion = _mm_setzero_ps();
    *field<Unk_CoverApSearchResult*>(self, 0x50) = result;
    sub_051ed80(player, speed);
    return change(&g_15f3ce0);
}

// @func 0x00506810 sym=_Z11sub_0506810PvP9Character
bool sub_0506810(void* self, Character* player)
{
    auto* layer = sub_09fad80(sub_07dcc00(player));
    auto* action = field<void*>(self, 0x180);
    if (!action || field<U32>(field<void*>(action, 0x10), 0x10) != 0x3b2e5d43 ||
        sub_09cd8b0(layer) != 0x25a767cf)
        return false;

    BoundFrame ref;
    auto* mode = at(player, 0x2528);
    uint8_t stance = sub_0472b10(mode)[0x88];
    auto& frame = field<BoundFrame>(player, 0xd0);
    auto search = [&](BoundFrame& out, uint8_t kind) {
        auto& tracker = field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70);
        Vec pos = frame.GetLocatorWs().m_pos;
        return tracker.sub_043b980(player, &pos, &out, (const void*)(uintptr_t)kind, NULL, 3.0f);
    };
    auto result = search(ref, stance);
    auto* other = Unk_ProcessFromHandle(result.m_cover.field_40, result.m_cover.field_48);
    if (!other || !result.m_found)
        return false;

    auto change = [&](Unk_FsmStateDesc* desc) {
        auto& machine = field<Unk_Fsm_14f2948>(self, 0x170);
        machine.SetupNextState(desc, NULL, 0);
        machine.sub_0c02960();
        return true;
    };
    auto leave = [&]() {
        sub_09cd8e0(layer, 0xa2c04740, NULL, -1.0f);
        return change(&g_15f3c98);
    };
    Locator anchor = ref.GetLocatorWs();
    __m128 pos = frame.GetLocatorWs().m_pos.m;
    __m128 otherPos = field<BoundFrame>(other, 0xd0).GetLocatorWs().m_pos.m;
    __m128 input = field<Vec>(self, 0xd0).m;
    __m128 local = UnkQ_InvRotate(anchor.m_rot.m, input);
    if (local[2] < -0.1f && fabsf(local[0]) < fabsf(local[2]))
        return leave();

    // Compare the displacement of the current clip with the requested motion.
    Vec displacement(_mm_setzero_ps());
    if (auto* inst = sub_09fbd50(layer)) {
        if (auto* clip = (Unk_9f99e0_Entry*)sub_09b6a30(inst)) {
            Locator basis = const_cast<BoundFrame&>(inst->sub_09e2d40()).GetLocatorWs();
            Locator from, to;
            from.m_pos.m = to.m_pos.m = _mm_setzero_ps();
            from.m_rot.m = to.m_rot.m = _mm_setr_ps(0, 0, 0, 1);
            auto sample = [&](Locator& out, float phase) {
                U32 skel = slot<U32>(player, 0x2c0, 0);
                return sub_09dc800(skel, clip, &basis, 0xeb87513f, &out, false, phase);
            };
            if (sample(from, 0.0f) && sample(to, 1.0f))
                displacement.m = _mm_sub_ps(to.m_pos.m, from.m_pos.m);
        }
    }
    if (_mm_cvtss_f32(UnkV_Dot3(displacement.m, input)) > __FLT_MIN__)
        return false;

    __m128 offset = UnkQ_InvRotate(anchor.m_rot.m, _mm_sub_ps(otherPos, pos));
    BoundFrame nearby;
    auto found = search(nearby, stance != 0);
    if (fabsf(offset[0]) > 0.6f) {
        if (!found.m_found)
            return leave();
        sub_09cd8e0(layer, 0x866200cd, &nearby, -1.0f);
        *field<Unk_CoverApSearchResult*>(self, 0x50) = found;
        return change(&g_15f3cc8);
    }

    Vec normal(_mm_sub_ps(_mm_setzero_ps(), strafeForward(anchor.m_rot.m)));
    Vec radius(_mm_set1_ps(0.25f));
    U32 move = 0;
    bool directional = false, unavailable = false;
    U32 set = sub_050b180(self, player, &anchor, &displacement, &normal, &radius, other,
                          false, &move, &directional, &unavailable, NULL, false);
    if (set) {
        field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48)->sub_09ee180(set, false);
        Unk_AnimFadeParams params;
        params.m_a0 = 0.0f;
        params.m_a4 = directional ? 0.4f : 0.8f;
        params.m_a8 = directional ? 0.6f : 0.2f;
        params.m_c8 = 4;
        params.m_c9_2 = 1;
        params.m_apRef = ref;
        params.m_hasApRef = 1;
        params.m_c9_9 = 0;
        sub_09cd0d0(layer, move, &params);
        sub_04740f0(mode, false);
        field<Vec>(self, 0xd0).m = _mm_setzero_ps();
        *field<Unk_CoverApSearchResult*>(self, 0x50) = result;
        return true;
    }
    if (!unavailable)
        return false;
    if (found.m_found) {
        __m128 current = frame.GetLocatorWs().m_pos.m;
        __m128 n = found.m_cover.field_30.m;
        __m128 t = _mm_setr_ps(n[2], n[1], -n[0], n[1]);
        auto inside = [&](__m128 dir, __m128 endpoint) {
            __m128 limit = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(0.45f)), endpoint);
            return _mm_cvtss_f32(UnkV_Dot3(dir, _mm_sub_ps(current, limit))) >= 0;
        };
        if (inside(t, found.m_cover.field_00.m) &&
            inside(_mm_sub_ps(_mm_setzero_ps(), t), found.m_cover.field_10.m))
            return false;
    }
    return leave();
}

// @func 0x00507290
bool CheckForCoverShareEntrance(void* self, Character* player)
{
    auto* layer = sub_09fad80(sub_07dcc00(player));
    auto* action = field<void*>(self, 0x180);
    if (action && field<U32>(field<void*>(action, 0x10), 0x10) == 0x3b2e5d43)
        return false;

    BoundFrame ref;
    auto* mode = at(player, 0x2528);
    uint8_t stance = sub_0472b10(mode)[0x88];
    auto tracker = [self]() -> Unk_CoverApTracker& {
        return field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70);
    };
    auto& frame = field<BoundFrame>(player, 0xd0);
    auto& sharedTracker = tracker();
    Vec pos = frame.GetLocatorWs().m_pos;
    auto result = sharedTracker.sub_043b980(player, &pos, &ref, (const void*)(uintptr_t)stance, NULL, 3.0f);
    auto* other = Unk_ProcessFromHandle(result.m_cover.field_40, result.m_cover.field_48);
    if (!other || !result.m_found)
        return false;

    BoundFrame nearby;
    auto& localTracker = tracker();
    pos = frame.GetLocatorWs().m_pos;
    auto local = localTracker.sub_043b3c0(player, &pos, &nearby, (const void*)(uintptr_t)!!stance, NULL, 3.0f);
    if (local.m_found && field<bool>(self, 0xb0)) {
        Vec current = frame.GetLocatorWs().m_pos;
        local.m_cover = sub_043d560(&local.m_cover, &field<Unk_CoverApRef>(self, 0x60),
                                    &current, false, 0.996f, -1.0f);
    }
    if (local.m_found) {
        if (_mm_cvtss_f32(UnkV_Dot3(local.m_cover.field_30.m, result.m_cover.field_30.m)) < 0.5f)
            return false;
        __m128 d = _mm_sub_ps(local.m_cover.field_20.m, result.m_cover.field_20.m);
        if (d[0] * d[0] + d[2] * d[2] > 0.8f * 0.8f)
            return false;
    }

    __m128 target = ref.GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(target, frame.GetLocatorWs().m_pos.m);
    float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
    if (distance > 1.0f)
        return false;
    Vec motion = field<Vec>(self, 0x130);
    __m128 planar = _mm_blend_ps(motion.m, _mm_setzero_ps(), 0xa);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(planar, planar))) < __FLT_MIN__)
        motion.m = _mm_blend_ps(field<Vec>(player, 0x1e90).m, _mm_setzero_ps(), 0xa);
    float towards = _mm_cvtss_f32(UnkV_Dot3(delta, motion.m));
    if (distance >= 1.0f ? towards <= 0 : towards < 0)
        return false;

    auto overlays = [player]() { return field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48); };
    U32 previous = overlays()->sub_09ee550(0x50354075);
    U32 a = slot<U32>(player, 0x270);
    U32 b = slot<U32>(other, 0x270);
    U32 set = sub_04ff5c0(a, b);
    const char* file = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/t1-player-strafe-state.cpp";
    RECON_ASSERT(set, "coverShareoverlayMode", file, "CheckForCoverShareEntrance", 0x904);
    overlays()->sub_09ee180(set, false);

    bool special = false;
    if (Unk_TypeRecordIsA(field<void*>(other, 0x38), g_167af58)) {
        auto otherLayer = [&]() { return sub_09fad80(sub_07dcc00((NdGameObject*)other)); };
        if (sub_09cd890(otherLayer()) == 0x40684e6f) {
            auto* inst = sub_09fbd50(otherLayer());
            if (!inst)
                return false;
            auto* clip = (Unk_9f99e0_Entry*)sub_09b6a30(inst);
            if (!clip)
                return false;
            inst->sub_09e2e50();
            sub_09dc500(clip);
            special = true;
        } else if (!slot<bool>(other, 0x868)) {
            return false;
        }
    }

    Locator anchor = ref.GetLocatorWs();
    Vec normal(_mm_sub_ps(_mm_setzero_ps(), strafeForward(anchor.m_rot.m)));
    Vec radius(_mm_set1_ps(0.4f));
    U32 move = 0;
    bool flagA = false, flagB = false;
    Unk_9f99e0_Entry* dest = NULL;
    U32 chosen = sub_050b180(self, player, &anchor, &motion, &normal, &radius, other,
                             special, &move, &flagA, &flagB, &dest, false);
    if (!chosen) {
        overlays()->sub_09ee180(previous, false);
        return false;
    }
    RECON_ASSERT(dest, "pDestAnim", file, "CheckForCoverShareEntrance", 0x935);
    overlays()->sub_09ee180(chosen, false);
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = params.m_a8 = 0.6f;
    params.m_c8 = 4;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, move, &params);
    auto& machine = field<Unk_Fsm_14f2948>(self, 0x170);
    machine.SetupNextState(&g_15f3ce0, NULL, 0);
    machine.sub_0c02960();
    sub_04740f0(mode, false);
    field<Vec>(self, 0xd0).m = _mm_setzero_ps();
    *field<Unk_CoverApSearchResult*>(self, 0x50) = result;
    return true;
}

// @func 0x00507c40 sym=_Z11sub_0507c40PvP9CharacterPKh
bool sub_0507c40(void* self, Character* player, const uint8_t* settings)
{
    if (g_15f5110[0x120] || !settings[0xcf] ||
        !sub_09ccfd0(sub_09fad80(sub_07dcc00(player)), 0x4ba31477))
        return false;

    BoundFrame ref;
    auto* mode = at(player, 0x2528);
    bool crouch = sub_0472b10(mode)[0x88] != 0;
    auto& tracker = field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70);
    auto& frame = field<BoundFrame>(player, 0xd0);
    Vec pos = frame.GetLocatorWs().m_pos;
    auto result = tracker.sub_043b3c0(player, &pos, &ref, (const void*)(uintptr_t)(crouch || settings[0xb9]), NULL, 3.0f);
    auto& cover = result.m_cover;
    if (result.m_found && field<bool>(self, 0xb0)) {
        Vec current = frame.GetLocatorWs().m_pos;
        cover = sub_043d560(&cover, &field<Unk_CoverApRef>(self, 0x60), &current, false, 0.996f, -1.0f);
    }
    if (Unk_ProcessFromHandle(cover.field_40, cover.field_48))
        return false;
    field<Unk_CoverApSearchResult>(self, 0x60) = result;
    if (!result.m_found)
        return false;
    auto length = [](__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); };
    auto planarLength = [&](const __m128 v) { return length(_mm_blend_ps(v, _mm_setzero_ps(), 0xa)); };
    if (length(_mm_sub_ps(cover.field_10.m, cover.field_00.m)) < 0.9f)
        return false;

    pos = frame.GetLocatorWs().m_pos;
    ref.GetLocatorWs();
    __m128 facing = strafeForward(ref.GetLocatorWs().m_rot.m);
    __m128 velocity = field<Vec>(player, 0x1e90).m;
    Locator camera = sub_074a020(field<I32>(player, 0x27d4));
    if (slot<bool>(player, 0x950))
        return false;
    __m128 zero = _mm_setzero_ps();
    __m128 direction = horizontal(velocity, zero);
    __m128 view = horizontal(strafeForward(camera.m_rot.m), _mm_setr_ps(0, 0, 1, 0));
    __m128 current = field<Vec>(player, 0x1e90).m;
    auto* config = (const float*)LookupPointer(crouch ? 0xed124b3a : 0x00133a95);
    auto* spawner = sub_07a0730(g_1524a70.field_48, field<U32>(g_15f5110, 0x2dc));
    __m128 projected = zero;
    if (spawner) {
        __m128 point = sub_0796fb0(spawner).GetLocatorWs().m_pos.m;
        __m128 segment = _mm_sub_ps(cover.field_00.m, cover.field_10.m);
        __m128 sq = UnkV_Dot3(segment, segment);
        float t = -1.0f;
        if (!(_mm_cvtss_f32(sq) < __FLT_EPSILON__)) {
            __m128 offset = _mm_sub_ps(point, cover.field_10.m);
            __m128 factor = _mm_mul_ps(UnkV_Dot3(offset, segment), UnkV_RecipNR(sq));
            t = _mm_cvtss_f32(factor);
            projected = _mm_sub_ps(point, _mm_sub_ps(offset, _mm_mul_ps(segment, factor)));
        }
        if (planarLength(_mm_sub_ps(projected, point)) > 1 || t < 0 || t > 1)
            spawner = NULL;
    }

    float toward = _mm_cvtss_f32(UnkV_Dot3(direction, facing));
    float cameraDot = _mm_cvtss_f32(UnkV_Dot3(direction, view));
    if (!(spawner && toward > 0 && cameraDot > 0) &&
        !(_mm_cvtss_f32(UnkV_Dot3(current, facing)) >= config[2] && toward > 0.866f && cameraDot > 0.7f))
        return false;

    ref.GetLocatorWs();
    void* control = sub_07dcc00(player);
    auto* overlays = field<Unk_AnimOverlays*>(control, 0x48);
    auto job = [&]() { return (Unk_CastJob*)at(field<void*>(self, 0x50), 0xa80); };
    auto flags = sub_043c5e0(job());
    overlays->sub_09ee180(sub_04b0050(!crouch && flags.m_b3 ? "cover-type-high" : "cover-type-low"), false);
    uint8_t sides[4] = {};
    float angle = GetCoverAngle(self, player, &ref, (const uint8_t*)&result, sides, false);
    U32 move = angle > 0 ? 0x04f9410e : 0x74663a74;
    auto* anim = sub_09f99e0(control, sub_0471a10(player, move));
    U32 skel = slot<U32>(player, 0x2c0, 0);
    Locator start = frame.GetLocatorWs(), end;
    float reach = 0.0f;
    if (sub_09dce40(skel, anim, &start, &end, false, 0.0f))
        reach = planarLength(_mm_sub_ps(end.m_pos.m, frame.GetLocatorWs().m_pos.m));

    // Intersect the input plane with a segment offset half a unit from the wall.
    __m128 half = _mm_set1_ps(0.5f);
    __m128 offset = _mm_mul_ps(_mm_sub_ps(zero, facing), half);
    Vec plane(_mm_setr_ps(-direction[2], 0, direction[0], direction[0]));
    Vec a(_mm_add_ps(offset, cover.field_00.m)), b(_mm_add_ps(offset, cover.field_10.m)), hit;
    sub_0924c90(pos, plane, a, b, &hit, NULL);
    __m128 delta = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(direction, half), hit.m), pos.m);
    if (planarLength(delta) > (reach > 0.6f ? reach : 0.6f))
        return false;
    if (!spawner && _mm_cvtss_f32(UnkV_Dot3(direction, horizontal(delta, zero))) < 0.99619f)
        return false;

    Vec location(spawner ? projected : _mm_sub_ps(hit.m, offset));
    location.m[1] = frame.GetLocatorWs().m_pos.m[1];
    ref.sub_0a7c000(location);
    auto* probe = job();
    Locator adjusted = ref.GetLocatorWs();
    bool low = crouch || settings[0xb9];
    sub_043bff0(probe, &adjusted, low, 0.3f, sub_04a4c20(player));
    if (!flags.m_b0)
        return false;
    if (flags.m_b1 != flags.m_b2)
        move = flags.m_b2 ? 0x04f9410e : 0x74663a74;

    __m128 base = ref.GetLocatorWs().m_pos.m;
    __m128 corrected = base;
    auto constrain = [&](bool first) {
        __m128 n = cover.field_30.m;
        __m128 t = _mm_setr_ps(n[2], n[1], -n[0], n[1]);
        if (!first)
            t = _mm_sub_ps(zero, t);
        __m128 endpoint = first ? cover.field_00.m : cover.field_10.m;
        __m128 limit = _mm_add_ps(_mm_mul_ps(t, _mm_set1_ps(0.45f)), endpoint);
        __m128 dist = UnkV_Dot3(t, _mm_sub_ps(base, limit));
        if (_mm_cvtss_f32(dist) >= 0)
            return false;
        corrected = _mm_sub_ps(base, _mm_mul_ps(t, dist));
        return true;
    };
    bool left = flags.m_b2 && constrain(true);
    if (flags.m_b1 && constrain(false) && left)
        corrected = _mm_add_ps(base, _mm_mul_ps(_mm_sub_ps(corrected, base), half));
    ref.sub_0a7c000(Vec(corrected));

    skel = slot<U32>(player, 0x2c0, 0);
    auto* data = field<void*>(anim, 0x28);
    float speed = 0.0f;
    Locator sample;
    if (sub_09dc5f0(skel, anim, 0x76655cc5, &sample, false, false, 0, field<float>(data, 0x24)))
        speed = planarLength(_mm_sub_ps(zero, sample.m_pos.m)) / field<float>(field<void*>(anim, 0x28), 0x2c);
    void* info = sub_09fa7a0(control);
    float scale = 1.0f;
    if (((const uint8_t*)config)[0xc]) {
        float ratio = planarLength(velocity) / speed;
        scale = ratio < 1.0f ? ratio : 1.0f;
        field<float>(info, 0x88) = scale;
        field<float>(info, 0x8c) = config[4];
    } else {
        field<float>(info, 0x88) = 1.0f;
        field<float>(info, 0x8c) = 0;
    }

    alignas(16) uint8_t blend[0x130];
    sub_06fa6c0(blend, move, 1, ref, config[0] / scale, config[0] / scale, config[1] / scale, 0.0f, 2, 1);
    sub_06fa920((Unk_DoubleApBlend*)blend, player);
    sub_04740f0(mode, false);
    *field<Unk_CoverApSearchResult*>(self, 0x50) = result;
    field<Unk_CoverApSphereFlags>(field<void*>(self, 0x50), 0x60) = flags;
    if (spawner) {
        Unk_BoxedValue args[4];
        for (auto& arg : args) {
            arg.m_value = 0;
            arg.m_type = 0;
        }
        sub_0777390(&g_1642b90, 0x3704bea8, args, args + 1, args + 2, args + 3);
    }
    return true;
}

// @func 0x00508e50
void sub_0508e50(void* self, Character* player)
{
    void* state = field<void*>(self, 0x180);
    if (!state || field<uint32_t>(field<void*>(state, 0x10), 0x10) != 0x53f9fb97)
        return;
    auto* layer = sub_09fad80(sub_07dcc00(player));
    RECON_ASSERT(layer, "pBaseLayer",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/t1-player-strafe-state.cpp",
                 "UpdateCoverShareInside", 2406);
    if (sub_09ccfd0(layer, 0x8d1e4bd0)) {
        BoundFrame frame(Vec(_mm_setzero_ps()), Unk_Binding{});
        if (sub_09ce530(layer, &frame))
            sub_09cd8e0(layer, 0x8d1e4bd0, &frame, -1.0f);
    }
}

// @func 0x00508f50
bool sub_0508f50(void* self, Character*, const Vec* stick, const float* settings, float speed)
{
    auto& flags = field<uint8_t>(self, 0x168);
    if (g_15f3cf8) {
        sub_0c84610(2);
        sub_0c84640("stickSpeed: %f\n", speed);
        sub_0c84610(2);
        sub_0c84640("hitleft: %s\nhitRight: %s\n", (flags & 2) ? "true" : "false",
                    (flags & 4) ? "true" : "false");
    }
    auto clear = [&]() {
        flags &= ~6;
        return false;
    };
    auto active = [&](size_t offset) {
        if (settings[3] >= 0.0f && field<bool>(self, offset + 5)) {
            U32 now = field<U32>(sub_0a74fc0(), 0x10);
            if (I32(now - field<U32>(self, offset)) >= I32(settings[3] * 300.0f))
                return false;
        }
        return field<bool>(self, offset + 4);
    };
    if (!active(0x154) && !active(0x15c))
        return clear();

    auto* cover = field<Unk_CoverApRef*>(self, 0x50);
    bool left = active(0x154), right = active(0x15c);
    __m128 pos = field<Vec>(self, 0xc0).m;
    auto tangent = [](__m128 n) { return _mm_setr_ps(n[2], n[1], -n[0], n[1]); };
    auto project = [&](bool first, __m128& out) {
        __m128 axis = tangent(cover->field_30.m);
        if (!first)
            axis = _mm_sub_ps(_mm_setzero_ps(), axis);
        __m128 endpoint = first ? cover->field_00.m : cover->field_10.m;
        __m128 limit = _mm_add_ps(_mm_mul_ps(axis, _mm_set1_ps(0.45f)), endpoint);
        __m128 distance = UnkV_Dot3(axis, _mm_sub_ps(pos, limit));
        out = _mm_sub_ps(pos, _mm_mul_ps(axis, distance));
        return !(_mm_cvtss_f32(distance) >= 0.0f);
    };
    __m128 a = _mm_setzero_ps(), b = _mm_setzero_ps();
    left = left && project(true, a);
    right = right && project(false, b);
    if (left && right)
        a = b = pos;

    auto nearEnd = [&](__m128 point) {
        __m128 d = _mm_sub_ps(pos, point);
        return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) < 0.02f;
    };
    left = (flags & 2) || left;
    if (!left) {
        bool enabled = active(0x154);
        pos = field<Vec>(self, 0xc0).m;
        left = enabled && nearEnd(a);
    }
    if (!(settings[0] > speed))
        return clear();
    right = nearEnd(b) || (flags & 4) || right;
    if (!left && !right)
        return clear();
    if (!(speed > 0.0f))
        return true;

    __m128 v = stick->m;
    __m128 n = field<Unk_CoverApRef*>(self, 0x50)->field_30.m;
    v = _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
    float along = _mm_cvtss_f32(UnkV_Dot3(tangent(n), v));
    float outward = _mm_cvtss_f32(UnkV_Dot3(n, v));
    if (g_15f3cf8) {
        float angle = atan2f(outward, along);
        sub_0c84610(2);
        sub_0c84640("Stick angle: %f\n", acosf(fabsf(along)) * 57.29578f);
        sub_0c84610(2);
        sub_0c84640("Stick angle2: %f\n", angle * 57.29578f);
        sub_0c84610(2);
        sub_0c84640("Dot wall norm: %f\n", outward);
    }
    float threshold = cosf(settings[1] * 0.017453292f);
    if ((outward < 0.0f || fabsf(along) > threshold) &&
        ((left && along < 0.0f) || (right && along > 0.0f)))
        return true;
    return clear();
}

// @func 0x00509600
void sub_0509600(void* self, Character* player, Unk_AnimStateLayer* layer, void* info, void* context, const float* limits, const uint8_t* settings, float speed)
{
    BoundFrame ref;
    auto* mode = at(player, 0x2528);
    uint8_t crouch = sub_0472b10(mode)[0x88];
    bool disabled = sub_0472b10(mode)[0x89] != 0;
    bool useCover = false;
    if (!slot<bool>(field<void*>(player, 0x1088), 0x2f8)) {
        auto* current = sub_0472b10(mode);
        if (current[0x9a]) {
            if (current[0xb9])
                useCover = true;
            else if (!sub_0a7f180(player, 0x8772b249) &&
                     !slot<bool>(field<void*>(player, 0x1198), 0x58))
                useCover = (current[0x9a] && !sub_064c2b0()) || current[0xb9];
        }
    }

    auto coverData = [self]() { return field<Unk_CoverApSearchResult*>(self, 0x50); };
    auto action = [self]() { return field<void*>(self, 0x180); };
    auto inAction = [&](U32 id) {
        auto* state = action();
        return state && field<U32>(field<void*>(state, 0x10), 0x10) == id;
    };
    auto* old = coverData();
    Vec direction = old->m_cover.field_30;
    auto& tracker = field<Unk_CoverApTracker>(old, 0x70);
    Vec normal(_mm_setr_ps(1, 0, 0, 0));
    auto& pos = field<Vec>(self, 0xc0);
    Unk_CoverApSearchResult result;
    auto& cover = result.m_cover;
    if (inAction(0x3b2e5d43) && old->m_found) {
        result = tracker.sub_043b980(player, &pos, &ref, (const void*)(uintptr_t)crouch, NULL, 3.0f);
        *coverData() = result;
    } else {
        const Vec* preferred = old->m_found ? &direction : nullptr;
        float range = slot<float>(action(), 0x30);
        result = tracker.sub_043b3c0(player, &pos, &ref, (const void*)(uintptr_t)crouch, preferred, range);
        normal = direction;
        if (result.m_found) {
            auto nearby = tracker.sub_043ba60(&cover);
            normal = nearby.m_found ? nearby.m_cover.field_30 : cover.field_30;
            if (coverData()->m_found)
                cover = sub_043d560(&cover, &coverData()->m_cover, &pos, false, 0.996f, -1.0f);
        }
        if (field<bool>(old, 0x9a0))
            *coverData() = result;
        else
            result = *coverData();
    }
    if (result.m_found)
        ref.sub_0a7c000(cover.field_20);

    Unk_CoverApSphereFlags flags = {};
    auto resolve = [&]() { return Unk_ProcessFromHandle(cover.field_40, cover.field_48); };
    bool condition = sub_09cd010(layer, 0x4ba31477);
    bool eligible = false;
    auto& frame = field<BoundFrame>(player, 0xd0);
    if (result.m_found && !disabled && useCover) {
        auto job = [&]() { return (Unk_CastJob*)at(coverData(), 0x9b0); };
        if (sub_0937210(job())) {
            flags = sub_043c5e0(job());
            field<Unk_CoverApSphereFlags>(coverData(), 0x60) = flags;
        } else {
            flags = field<Unk_CoverApSphereFlags>(coverData(), 0x60);
        }
        eligible = flags.m_b0 || resolve();
        if (!resolve() && eligible && flags.m_b3)
            eligible = sub_050c350(at(coverData(), 0xb50), (const Vec*)&result);
        Locator probe;
        probe.m_pos = ref.GetLocatorWs().m_pos;
        probe.m_pos.m[1] = frame.GetLocatorWs().m_pos.m[1];
        auto* next = job();
        probe.m_rot = ref.GetLocatorWs().m_rot;
        bool low = crouch || settings[0xb9];
        sub_043bff0(next, &probe, low, 0.3f, sub_04a4c20(player));
    }

    U32 id = field<U32>(sub_09fbdb0(layer), 0x24);
    bool snap = !(condition || id == 0x25a767cf || id == 0x505945f9);
    field<float>(info, 0x94) = GetCoverAngle(self, player, &ref, (const uint8_t*)&result,
                                            (const uint8_t*)&flags, snap);
    auto length = [](__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); };
    bool active = eligible && !g_15f5110[0x120] && slot<bool>(action(), 0x60, info, &result, &flags);
    active = active && !(settings[0xb9] && flags.m_b3);
    if (active) {
        Locator origin = ref.GetLocatorWs();
        __m128 input = field<Vec>(self, 0xd0).m;
        __m128 local = UnkQ_InvRotate(origin.m_rot.m, input);
        float angle = atan2f(local[0], local[2]) * 57.29578f;
        if (fabsf(angle) >= 120.0f && length(input) > 0.1f)
            active = false;
        else
            field<float>(info, 0x98) = angle;
    }

    bool left = false, right = false;
    if (active) {
        // Notify characters using a matching cover overlay. Restore the original set afterwards.
        Unk_ProcessHandle candidates[2] = {};
        U32 count = tracker.sub_043b280(candidates, 2);
        void* control = sub_07dcc00(player);
        auto* overlays = field<Unk_AnimOverlays*>(control, 0x48);
        Vec center = sub_07dcbe0(player);
        U32 previous = overlays->sub_09ee550(0x50354075);
        auto* partner = resolve();
        for (U32 i = 0; i < count; ++i) {
            auto* p = player_carry::resolve(candidates[i]);
            if (!p || !Unk_TypeRecordIsA(field<void*>(p, 0x38), g_167af58))
                continue;
            Vec sphere = sub_07dcbe0((NdGameObject*)p);
            if (length(_mm_sub_ps(sphere.m, center.m)) > (partner == p ? 5.0f : 0.6f))
                continue;
            auto* listener = field<void*>(field<void*>(field<void*>(p, 0x610), 8), 8);
            auto* snapshot = sub_09fbdb0(layer);
            auto* instance = sub_09fbd50(layer);
            if (!snapshot || !listener || !instance || !field<void*>(snapshot, 0x58))
                continue;
            U32 anim = field<U32>(field<void*>(snapshot, 0x58), 0x38);
            if (!anim)
                continue;
            U32 a = slot<U32>(player, 0x270);
            U32 b = slot<U32>(p, 0x270);
            if (!overlays->sub_09ee180(sub_04ff5c0(a, b), false))
                continue;

            __m128 forward = strafeForward(frame.GetLocatorWs().m_rot.m);
            float side = UnkQ_InvRotate(ref.GetLocatorWs().m_rot.m, forward)[0];
            U32 first = sub_09f9960(control, side > 0 ? 0x4b0c2d76 : 0xf11eea62).m_animId;
            U32 second = sub_09f9960(control, anim).m_animId;
            U32 third = sub_09f9960(control, 0x74bf2580).m_animId;
            float phase = sub_09cd8b0(layer) == 0x41c84248 ? instance->sub_09e2e50() : -1.0f;
            sub_0198a80(listener, player, first, second, third, phase);
        }
        overlays->sub_09ee180(previous, false);
        slot<void>(action(), 0x50, &ref, layer, info, context, bool(crouch || !flags.m_b3), &normal);

        if ((*limits > speed || inAction(0x04ceb1c5)) && (flags.m_b2 || flags.m_b1)) {
            auto& current = coverData()->m_cover;
            __m128 base = pos.m;
            __m128 corrected = base;
            auto outside = [&](bool first) {
                __m128 n = current.field_30.m;
                __m128 t = _mm_setr_ps(n[2], n[1], -n[0], n[1]);
                if (!first)
                    t = _mm_sub_ps(_mm_setzero_ps(), t);
                __m128 endpoint = first ? current.field_00.m : current.field_10.m;
                __m128 limit = _mm_add_ps(_mm_mul_ps(t, _mm_set1_ps(0.45f)), endpoint);
                __m128 dist = UnkV_Dot3(t, _mm_sub_ps(base, limit));
                if (_mm_cvtss_f32(dist) >= 0)
                    return false;
                corrected = _mm_sub_ps(base, _mm_mul_ps(t, dist));
                return true;
            };
            bool exceededLeft = flags.m_b2 && outside(true);
            bool exceededRight = flags.m_b1 && outside(false);
            if (exceededLeft && exceededRight)
                corrected = _mm_add_ps(base, _mm_mul_ps(_mm_sub_ps(corrected, base), _mm_set1_ps(0.5f)));
            bool close = !(length(_mm_sub_ps(corrected, base)) > 0.01f);
            left = flags.m_b2 && (close || !exceededLeft);
            right = flags.m_b1 && (close || !exceededRight);
        }
    } else {
        slot<void>(action(), 0x58, &ref, &result, layer, context);
    }

    auto update = [self](size_t offset, bool enabled) {
        if (!enabled) {
            field<uint16_t>(self, offset + 4) = 0;
        } else if (!field<bool>(self, offset + 4)) {
            field<bool>(self, offset + 4) = true;
            field<U32>(self, offset) = field<U32>(sub_0a74fc0(), 0x10);
        }
    };
    update(0x154, left);
    update(0x15c, right);
    if (!g_15f5110[0x2ee] && (field<uint8_t>(self, 0x168) & 0x10)) {
        if (!active || !flags.m_b3)
            g_158a9a4[field<U32>(player, 0x27d4)] = 0;
        else if ((left || right) && flags.m_b2 != flags.m_b1)
            g_158a9a4[field<U32>(player, 0x27d4)] = flags.m_b2;
    }
}

// @func 0x0050a910
void sub_050a910(void* self, Character* player)
{
    void* action = field<void*>(self, 0x180);
    if (!action || field<U32>(field<void*>(action, 0x10), 0x10) != 0xbd95d56b ||
        slot<bool>(field<void*>(player, 0x2788), 0x60, 1))
        return;

    alignas(8) uint8_t access[0x28];
    sub_00d5a50(access);
    Unk_ProcessHandle owner;
    player_carry::save(owner, player);
    auto h = sub_00d3210(field<Unk_NpcManager*>(access, 0x20), owner, 2.0f);
    auto* lock = field<Unk_NpcMgrLock*>(access, 0);
    __builtin_ia32_sfence();
    if (lock->m_owner == Unk_NpcMgrLockOwnerId() && --lock->m_count == 0)
        __sync_lock_test_and_set(&lock->m_owner, (I64)0);

    if (!h.m_pRec || !h.m_id)
        return;
    auto* proc = h.m_pRec->m_pProcess;
    if (!proc || proc->field_8c != h.m_id)
        return;
    sub_0a73a90((ProcessSnapshot*)proc->field_80);
    void* type = sub_07dc960();
    void* npc = proc->field_80;
    // The image assumes the process has a character snapshot after the type test.
    if (!Unk_TypeRecordIsA(field<void*>(npc, 8), type))
        npc = NULL;

    __m128 own = field<Vec>(player, 0x230).m;
    __m128 other = field<Vec>(npc, 0xf0).m;
    if (!(_mm_cvtss_f32(UnkV_Dot3(own, other)) <= 0.0f))
        return;
    __m128 relative = _mm_sub_ps(other, own);
    auto& target = field<BoundFrame>(npc, 0x60);
    auto& frame = field<BoundFrame>(player, 0xd0);
    __m128 pos = target.GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(pos, frame.GetLocatorWs().m_pos.m);
    __m128 dir = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setr_ps(1, 0, 0, 0));
    if (!(-_mm_cvtss_f32(UnkV_Dot3(dir, relative)) > 0.5f))
        return;
    __m128 local = UnkQ_InvRotate(frame.GetLocatorWs().m_rot.m, relative);
    if (!(fabsf(local[0]) < fabsf(local[2]) && fabsf(local[1]) < fabsf(local[2])))
        return;

    U32 id = sub_09cd8b0(sub_09fad80(sub_07dcc00(player)));
    if (id == 0x505945f9 || id == 0x25a767cf) {
        void* listener = field<void*>(player, 0x2788);
        auto notify = (void (*)(void*, U32, Vec*, void*))(*(void***)listener)[7];
        Vec point = target.GetLocatorWs().m_pos;
        notify(listener, 0xa7e0ed54, &point, NULL);
    }
}

// @func 0x0050aca0
float sub_050aca0(void*, U32 skel, const Unk_9f99e0_Entry* anim, const Vec* point, const Locator* ref, Vec* error)
{
    auto sample = [&](Locator& out, float phase) {
        return sub_09dc5f0(skel, anim, 0x76655cc5, &out, false, false, 0, phase);
    };
    Locator start, end, basis;
    if (!sample(start, 0.0f) || !sample(end, 1.0f) ||
        !sub_09dc800(skel, anim, ref, 0xeb87513f, &basis, false, 0.0f)) {
        error->m = _mm_set1_ps(__FLT_MAX__);
        return 0.0f;
    }

    __m128 local = UnkQ_InvRotate(basis.m_rot.m, _mm_sub_ps(point->m, basis.m_pos.m));
    __m128 loPos = start.m_pos.m, hiPos = end.m_pos.m;
    __m128 target = _mm_add_ps(loPos, UnkQ_Rotate(start.m_rot.m, local));
    float lo = 0.0f, hi = 1.0f;
    bool useLo = true;

    // Project on the chord and resample, keeping the side containing the target.
    for (int i = 0; i < 4; ++i) {
        __m128 segment = _mm_sub_ps(hiPos, loPos);
        __m128 lengthSq = UnkV_Dot3(segment, segment);
        float fraction = 0.0f;
        if (_mm_cvtss_f32(lengthSq) > __FLT_MIN__) {
            __m128 along = UnkV_Dot3(segment, _mm_sub_ps(target, loPos));
            fraction = _mm_cvtss_f32(_mm_mul_ps(along, UnkV_RecipNR(lengthSq)));
        }
        float t = !(fraction <= 1.0f) ? 1.0f : fraction >= 0.0f ? fraction : 0.0f;
        if (t > fraction) {
            hi = lo;
            hiPos = loPos;
            break;
        }
        if (fraction > t) {
            lo = hi;
            loPos = hiPos;
            break;
        }

        float phase = hi * t + lo * (1.0f - t);
        Locator mid;
        if (!sample(mid, phase))
            break;
        useLo = _mm_cvtss_f32(UnkV_Dot3(_mm_sub_ps(mid.m_pos.m, target), segment)) < 0.0f;
        if (useLo) {
            lo = phase;
            loPos = mid.m_pos.m;
        } else {
            hi = phase;
            hiPos = mid.m_pos.m;
        }
    }

    __m128 delta = _mm_sub_ps(target, useLo ? loPos : hiPos);
    error->m = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
    return useLo ? lo : hi;
}

// @func 0x0050b180
U32 sub_050b180(void* self, Character* player, const Locator* anchor, const Vec* motion, const Vec* normal, const Vec* radius, Process* other, bool special, U32* move, bool* directional, bool* unavailable, Unk_9f99e0_Entry** dest, bool debug)
{
    *move = 0;
    *directional = false;
    *unavailable = true;
    if (dest)
        *dest = NULL;
    U32 sets[] = {sub_04b0050("cover-share-idle-idle-4"), sub_04b0050("cover-share-idle-idle-6"),
                  sub_04b0050("cover-share-idle-idle-8")};
    auto& frame = field<BoundFrame>(player, 0xd0);
    __m128 forward = strafeForward(frame.GetLocatorWs().m_rot.m);
    bool positive = UnkQ_InvRotate(anchor->m_rot.m, forward)[0] > 0;
    auto overlays = [player]() { return field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48); };
    U32 previous = overlays()->sub_09ee550(0xc2621091);
    auto lookup = [player](U32 id) { return sub_09f99e0(sub_07dcc00(player), id); };
    if (special) {
        __m128 otherPos = field<BoundFrame>(other, 0xd0).GetLocatorWs().m_pos.m;
        __m128 rot = anchor->m_rot.m;
        __m128 delta = _mm_sub_ps(otherPos, frame.GetLocatorWs().m_pos.m);
        U32 set = UnkQ_InvRotate(rot, delta)[0] > 0 ? sets[0] : sets[2];
        U32 id = positive ? 0x6072ac50 : 0x422e302b;
        overlays()->sub_09ee180(set, false);
        auto* anim = lookup(id);
        overlays()->sub_09ee180(previous, false);
        if (anim) {
            *move = id;
            *directional = true;
            *unavailable = false;
            if (dest)
                *dest = anim;
            return set;
        }
    }

    __m128 q = anchor->m_rot.m;
    __m128 input = motion->m;
    float x = UnkQ_InvRotate(q, input)[0];
    __m128 n = normal->m;
    __m128 origin = frame.GetLocatorWs().m_pos.m;
    BoundFrame ref;
    uint8_t stance = sub_0472b10(at(player, 0x2528))[0x88];
    auto& tracker = field<Unk_CoverApTracker>(field<void*>(self, 0x50), 0x70);
    Vec pos = frame.GetLocatorWs().m_pos;
    auto nearby = tracker.sub_043b3c0(player, &pos, &ref, (const void*)(uintptr_t)stance, NULL, 3.0f);

    __m128 tangent = _mm_sub_ps(input, _mm_mul_ps(n, UnkV_Dot3(input, n)));
    __m128 side = UnkQ_Rotate(q, _mm_setr_ps(1, 0, 0, 0));
    __m128 axis = UnkV_NormalizeOr(tangent, UnkV_Dot3(tangent, tangent), side);
    __m128 best = radius->m;
    U32 base = positive ? 0x901a97a2 : 0xc0f5f5e6;
    auto sample = [&](Unk_9f99e0_Entry* clip, Locator& out) {
        U32 skel = slot<U32>(player, 0x2c0, 0);
        return sub_09dc800(skel, clip, anchor, 0xeb87513f, &out, false, 0.0f);
    };
    auto label = [](Unk_9f99e0_Entry* clip, __m128 p, U32 color) {
        alignas(16) uint8_t text[0x130];
        Vec above(_mm_add_ps(p, _mm_setr_ps(0, 2, 0, 0)));
        sub_02323a0(text, &above, &color, 1.0f, "%s", field<const char*>(clip, 0));
    };
    int chosen = -1;
    U32 chosenMove = 0;
    bool useDirection = false;
    Unk_9f99e0_Entry* chosenClip = NULL;
    for (int i = 0; i < 3; ++i) {
        overlays()->sub_09ee180(sets[i], false);
        auto* fallback = lookup(base);
        if (!fallback) {
            sub_0c84610(2);
            const char* name = sub_09f9990(sub_07dcc00(player), base);
            sub_0c84640("cover share anim %s is missing! (untranslated name = %s)\n", name, "");
            continue;
        }
        Locator start;
        if (!sample(fallback, start))
            continue;
        __m128 fromPlayer = _mm_sub_ps(start.m_pos.m, origin);
        if (x != 0 && _mm_cvtss_f32(UnkV_Dot3(fromPlayer, axis)) < 0)
            continue;
        *unavailable = false;
        if (nearby.m_found && debug) {
            __m128 wall = nearby.m_cover.field_30.m;
            __m128 t = _mm_setr_ps(wall[2], wall[1], -wall[0], wall[1]);
            auto inside = [&](__m128 dir, __m128 endpoint) {
                __m128 limit = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(0.45f)), endpoint);
                return _mm_cvtss_f32(UnkV_Dot3(dir, _mm_sub_ps(start.m_pos.m, limit))) >= 0;
            };
            if (!inside(t, nearby.m_cover.field_00.m) ||
                !inside(_mm_sub_ps(_mm_setzero_ps(), t), nearby.m_cover.field_10.m))
                label(fallback, start.m_pos.m, 0xff007fff);
        }

        // Try each applicable direction once, then the base clip if neither resolved.
        U32 ids[] = {positive ? 0xd7272c24u : 0xbf0a099du, positive ? 0xeebb91d7u : 0x8696b46eu, base};
        Unk_9f99e0_Entry* clips[3] = {};
        if (x >= 0)
            clips[0] = lookup(ids[0]);
        if (x <= 0) {
            clips[1] = lookup(ids[1]);
            if (clips[1] == clips[0])
                clips[1] = NULL;
        }
        if (!clips[0] && !clips[1])
            clips[2] = fallback;
        for (int j = 0; j < 3; ++j) {
            Locator loc;
            if (!clips[j] || !sample(clips[j], loc))
                continue;
            if (debug)
                label(clips[j], loc.m_pos.m, 0xff00ff00);
            __m128 diff = _mm_sub_ps(loc.m_pos.m, origin);
            __m128 distance = _mm_andnot_ps(_mm_set1_ps(-0.0f), UnkV_Dot3(diff, axis));
            if (_mm_movemask_ps(_mm_cmplt_ps(distance, best)) == 15) {
                best = distance;
                chosen = i;
                chosenMove = ids[j];
                chosenClip = clips[j];
                useDirection = j != 2;
            }
        }
    }
    overlays()->sub_09ee180(previous, false);
    *move = chosenMove;
    *directional = useDirection;
    if (dest)
        *dest = chosenClip;
    return chosen == -1 ? 0 : sets[chosen];
}

// @func 0x0050bfe0
float GetCoverAngle(void* self, Character* player, BoundFrame* frame, const uint8_t* settings, const uint8_t* sides, bool snap)
{
    if (!settings[0x50])
        return 0.0f;
    if (g_15f5110[0x2ee])
        return g_158a9a4[field<U32>(player, 0x27d4)] ? 45.0f : -45.0f;
    if (snap) {
        switch (field<U32>(g_15f5110, 0x2d8)) {
        case 0:
        case 3: break;
        case 1: return 45.0f;
        case 2: return -45.0f;
        default:
            RECON_ASSERT_FAIL("false",
                "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/t1-player-strafe-state.cpp",
                "GetCoverAngle", "", 0xa63);
        }
    }

    Locator loc = frame->GetLocatorWs();
    bool both = field<U32>(g_15f5110, 0x2d8) == 3;
    bool positive = sides[2] || both;
    bool negative = sides[1] || both;
    Locator camera = sub_074a020(field<I32>(player, 0x27d4));
    __m128 v = horizontal(strafeForward(camera.m_rot.m), _mm_setr_ps(0, 0, 1, 0));
    // Rotate the horizontal camera direction into cover-local coordinates.
    __m128 local = UnkQ_InvRotate(loc.m_rot.m, v);
    float angle = atan2f(local[0], local[2]) * 57.29578f;
    bool low = false;
    if (sub_0472b10(at(player, 0x2528))[0xb9]) {
        auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
        low = overlays->IsOverlaySet(sub_04b0050("cover-type-low"));
    }

    auto& flags = field<uint8_t>(self, 0x168);
    bool centered = fabsf(angle) < ((snap && (flags & 8)) ? 35.0f : 20.0f);
    flags = (flags & ~8) | (centered ? 8 : 0);
    if (!low && (negative || (snap && centered)) && positive)
        return 45.0f;
    if (!low && snap && centered && negative)
        return -45.0f;
    return angle;
}

// @func 0x0050c350
bool sub_050c350(void* self, const Vec* plane)
{
    for (size_t i = 0; i < field<U32>(self, 0x900); ++i) {
        auto* ref = (Unk_FeatureDbRef*)at(self, 0x90 * i);
        auto world = [ref](size_t index, const char* name, int line) {
            RECON_ASSERT(ref->m_source != 2, "m_source != kUninitialized",
                         "../../shared/src\\gamelib/feature/feature-db-ref.h", name, line);
            if (ref->m_source)
                return field<Vec>(ref, index * 16).m;
            Locator loc = sub_06e2ec0(ref->m_handle.ToBody());
            auto p = field<const Unk_FeatureFloat3*>(ref, 0x80)[index];
            __m128 v = UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(p.x, p.y, p.z, p.y));
            return index ? v : _mm_add_ps(v, loc.m_pos.m);
        };
        auto aligned = [&](const char* name, int line, size_t index) {
            __m128 normal = world(index, name, line);
            return _mm_cvtss_f32(UnkV_Dot3(normal, plane[3].m));
        };
        if (aligned("GetWallNormal", 0xfb, 2) > 0.85f ||
            fabsf(aligned("GetOtherNormal", 0xfc, 3)) > 0.85f) {
            __m128 point = world(0, "GetBottom", 0xf9);
            __m128 dist = UnkV_Dot3(plane[3].m, _mm_sub_ps(point, plane[0].m));
            __m128 projected = _mm_sub_ps(point, _mm_mul_ps(plane[3].m, dist));
            __m128 delta = _mm_sub_ps(point, projected);
            if (_mm_cvtss_f32(UnkV_Dot3(delta, delta)) < 0.25f)
                return true;
        }
    }
    return false;
}

static inline bool isRateScaledState(U32 id)
{
    return id == 0x505945f9 || id == 0x25a767cf;
}

// @func 0x0050c730
void sub_050c730(MoveActionController* self)
{
    auto* player = self->m_pOwner;
    void* gate = field<void*>(player, 0x2640);
    if (!(gate && slot<bool>(gate, 0x40, field<void*>(player, 0x2530))) &&
        !sub_0472b10(at(self->m_pOwner, 0x2528))[0xc5]) {
        field<bool>(self, 0x130) = false;
        return;
    }

    U32 id = sub_09cd8b0(sub_09fad80(sub_07dcc00(self->m_pOwner)));
    if (isRateScaledState(id)) {
        float base = *slot<float*>(self, 0xb0);
        Unk_ProcessHandle handle;
        player_carry::save(handle, self->m_pOwner);
        float scale = g_151dbf8.sub_038d490(0xe4a438aa, handle, 1.0f, NULL);
        const float speed = scale * base;
        float rate = slot<float>(field<void*>(self->m_pOwner, 0x3e8), 0x180) / speed;
        float amount = GetProcessDeltaTime() * rate;
        slot<void>(field<void*>(self->m_pOwner, 0x3e8), 0x188, amount);
    }
    if (!field<bool>(self, 0x130)) {
        field<U32>(self, 0x128) = field<U32>(sub_0a74fc0(), 0x10);
        field<bool>(self, 0x130) = true;
    }
    field<U32>(self, 0x12c) = field<U32>(sub_0a74fc0(), 0x10);
}

// @func 0x0050c890
bool sub_050c890(MoveActionController* self, U32 mode)
{
    if ((self->sub_07f4f50(0, false) | 2) != 3)
        return false;
    Character* player = self->m_pOwner;
    auto hasSlot = [player](size_t offset) {
        auto* layer = sub_09fad80(sub_07dcc00(player));
        uint64_t mask = field<uint64_t>(layer, offset);
        uint64_t bit = ~mask & (mask + 1);
        return bit && U32(63 - __builtin_clzll(bit)) < field<U32>(layer, offset + 8);
    };
    if (!hasSlot(0x4d0) || !hasSlot(0x4a8))
        return false;

    void* anim = sub_07dcc00(self->m_pOwner);
    auto* layer = sub_09fad80(anim);
    if (!mode)
        return sub_09cd010(layer, 0x41e9b999);
    if ((sub_09cd890(layer) == 0xa7e8fc69 || sub_09cd890(layer) == 0xa7e8fc69) &&
        !sub_0472930(at(self->m_pOwner, 0x2528), mode)[0x98])
        return false;

    // Temporarily supply the proposed setting to the animation condition.
    bool saved = field<U32>(sub_09f9630(anim), 0x88) != 0;
    auto* current = sub_0472b10(at(self->m_pOwner, 0x2528));
    auto* next = sub_0472930(at(self->m_pOwner, 0x2528), mode);
    field<U32>(sub_09f9630(anim), 0x88) = current[0x88] != next[0x88];
    bool result = sub_09cd010(layer, 0x41e9b999);
    field<U32>(sub_09f9630(anim), 0x88) = saved;
    return result;
}

// @func 0x0050ca70
void sub_050ca70(MoveActionController* self, U32 mode)
{
    auto& force = field<uint8_t>(self, 0x1625);
    if ((sub_0472b50((Unk_PlayerMoveMode*)at(self->m_pOwner, 0x2528)) != mode || force) &&
        (sub_050c890(self, mode) || force)) {
        sub_04724c0(at(self->m_pOwner, 0x2528), mode);
        auto* first = self->sub_07f4f50(0, false) == 1 ? self->sub_07f4f20(0, false) : nullptr;
        if (first)
            field<uint8_t>(first, 0x168) |= 1;
        else if (self->sub_07f4f50(0, false) == 3)
            if (auto* action = self->sub_07f4f20(0, false))
                field<bool>(action, 0x48) = true;
        force = false;
        field<uint64_t>(self, 0x1618) = field<uint64_t>(g_1524a70.field_18, 0x28);
    }
    auto* settings = sub_0472b10(at(self->m_pOwner, 0x2528));
    uint64_t out[2];
    uint8_t enabled = slot<uint8_t>(self, 0x78, out);
    auto* player = self->m_pOwner;
    if (sub_0472b10(at(player, 0x2528))[0xb9]) {
        auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
        if (overlays->IsOverlaySet(sub_04b0050("cover-type-low")))
            enabled = false;
    }
    U32 value = settings[0x9b] ? 1 : (enabled ? settings[0x9c] : 0);
    field<U32>(sub_09fa7a0(sub_07dcc00(self->m_pOwner)), 0x18) = value;
}

// @func 0x0050cc10
void sub_050cc10(void*) {  }

// @func 0x0050cc20
void sub_050cc20(void* self) { operator delete(self); }

// @func 0x0050cc30
void sub_050cc30(void* self, Character* player)
{
    auto* layer = sub_09fad80(sub_07dcc00(player));
    sub_09ce110(layer, 2);
    if (field<bool>(self, 0x48)) {
        sub_051edd0(player);
        field<bool>(self, 0x48) = false;
    }
    field<U32>(sub_09f9630(sub_07dcc00(player)), 0x84) = 0;
    auto choices = sub_04fffa0(player);
    U32 id = field<U32>(sub_04a0d90(player), 0x20) ? choices.alternate : choices.first;
    sub_0c84610(2);
    sub_0c84640("Peek state: %s\n", "");
    if (id) {
        BoundFrame frame;
        sub_09ce530(layer, &frame);
        RequestTransitionByFinalState(layer, id, &frame, NULL);
    }
}

// @func 0x0050cd10
void* sub_050cd10(void* out, void*, Character* player)
{
    field<Vec>(out, 0) = _mm_setzero_ps();
    field<float>(out, 0x20) = 10.0f;
    field<bool>(out, 0x24) = false;
    Locator loc = field<BoundFrame>(player, 0xd0).GetLocatorWs();
    field<Vec>(out, 0x10) = strafeForward(loc.m_rot.m);
    return out;
}

// @func 0x0050cdc0
void sub_050cdc0(void* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{ relocate(field<char*>(self, 8), delta, lo, hi); }

// @func 0x0050cde0
void sub_050cde0(void* self) { sub_0a7d4a0(self); }

// @func 0x0050cdf0
void sub_050cdf0(void* self)
{
    sub_0a7d4a0(self);
    operator delete(self);
}

// [V 0x50ce18] The whole 16-byte response is assigned, including its unset bytes.
namespace {
struct BoolReply {
    bool m_value;
    U8   m_unset[11];
    U32  m_type;   // 1 = bool
    explicit BoolReply(bool value) : m_value(value), m_type(1) {}
};
}

// @func 0x0050ce10
void sub_050ce10(void* self, void* event)
{
    if (field<uint32_t>(event, 0) == 0x1614c3fb)
        field<BoolReply>(event, 0x18) = BoolReply(true);
    else
        sub_054e610(self, event);
}

// @func 0x0050ce50
void sub_050ce50(void* self)
{
    Character* player = field<Character*>(self, 8);
    sub_04740f0(at(player, 0x2528), true);
    field<Vec>(self, 0x30) = sub_07be3d0(&field<Unk_PlayerJoypad>(player, 0x1cb0), 0);
    slot<void>(field<void*>(player, 0x1190), 0xd8);
    if (sub_0a7f280(player) != 0xf60bc7de)
        slot<void>(field<void*>(player, 0x11b0), 0x90);
}

// @func 0x0050ced0
void sub_050ced0(void* self) { sub_04740f0(at(field<void*>(self, 8), 0x2528), false); }

// @func 0x0050cef0
void sub_050cef0(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    int32_t elapsed;
    auto read = (int32_t* (*)(int32_t*, Character*))(*(void***)player)[0xb0 / 8];
    read(&elapsed, player);
    if (elapsed > 150) {
        float x = sub_07be450(&field<Unk_PlayerJoypad>(player, 0x1cb0), 0).x;
        float angle = fmodf(x * -60.0f * field<float>(field<void*>(player, 0xb0), 0x18), 360.0f);
        if (angle < -180)
            angle += 360;
        else if (angle > 180)
            angle -= 360;
        float half = angle * 0.017453292f * 0.5f;
        float s = sinf(half);
        float c = cosf(half);
        __m128 q = _mm_setr_ps(0, s, 0, c);
        auto permute = [](__m128 x) { return _mm_permute_ps(x, 9); };
        Vec& dir = field<Vec>(self, 0x30);
        __m128 cross = permute(dir.m) * q - dir.m * permute(q);
        __m128 term = _mm_set1_ps(c) * permute(cross)
                    + permute(q * permute(permute(cross)) - permute(q * cross));
        dir.m = dir.m + (term + term);
        sub_0473160(at(player, 0x2528), sub_04b14c0(player), false);
    }
    void* camera = g_158ad80;
    uint64_t params = 0;
    sub_028c780(field<U32>(player, 0x27d4), &camera, 0, &params, NULL);
    slot<void>(field<void*>(player, 0x1190), 0xf8, at(self, 0x20));
    Vec dir = field<Vec>(self, 0x30);
    sub_05005b0(&dir, player, false);
    sub_050d120(self);
    sub_054ca70(self);
}

// @func 0x0050d0c0
uint32_t sub_050d0c0(void*, Character* player) { return sub_0472860(at(player, 0x2528)); }

// @func 0x0050d0d0
Vec sub_050d0d0(void* self) { return field<Vec>(self, 0x10); }

// @func 0x0050d0e0
Vec sub_050d0e0(void* self) { return field<Vec>(self, 0x10); }

// @func 0x0050d0f0
bool sub_050d0f0(void*) { return false; }

// @func 0x0050d100
Vec sub_050d100(void*) { return _mm_setzero_ps(); }

// @func 0x0050d110
bool sub_050d110(void*) { return false; }

// @func 0x0050d120
bool sub_050d120(Unk_PlayerStateBase* self)
{
    Character* player = field<Character*>(self, 8);
    if (slot<bool>(player, 0x6c0) && !sub_0a7f1e0(player, 0x4f875693)
        && !sub_0a7f1e0(player, 0x6bbf0e20)) {
        slot<void>(field<void*>(player, 0x10e8), 0x80, true, 0.0f);
        slot<void>(player, 0x9f0);
        return true;
    }
    if (slot<bool>(player, 0x6c8) && !sub_0a7f1e0(player, 0x8934fe7e)
        && !sub_0a7f1e0(player, 0x9aa003f4)) {
        if (slot<bool>(field<void*>(player, 0x1148), 0x30))
            slot<void>(player, 0xa08);
        else {
            slot<void>(field<void*>(player, 0x1148), 0x90);
            slot<void>(player, 0xa00);
        }
        return true;
    }
    int32_t elapsed;
    auto read = (int32_t* (*)(int32_t*, Character*))(*(void***)player)[0xb0 / 8];
    read(&elapsed, player);
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    bool stop = elapsed / 300.0f > 0 && !slot<bool>(field<void*>(player, 0x1190), 0x30);
    if (!sub_07be4e0(pad, 0x30765b5b, false) || stop) {
        slot<void>(player, 0xac0);
        return true;
    }
    bool enabled = !slot<bool>(field<void*>(player, 0x1138), 0xf0)
                && slot<bool>(field<void*>(player, 0x1138), 0xc8, __FLT_MAX__);
    Vec stick = sub_07be3d0(pad, 0);
    float amount = sub_07be490(pad, 0);
    Vec direction = field<Vec>(self, 0x30);
    float blend = sub_051ed50(player);
    if ((blend > 0.6f || sub_051ed10(player)) && sub_04b0ab0(player))
        return true;
    if (sub_04b0b10(player, enabled, amount))
        return true;
    enabled = enabled && g_15f5110[0x6c];
    if (blend > 0 && !enabled && sub_04b0bf0(player))
        return true;
    if (sub_04b0dc0(player, stick, amount) || sub_04453f0(player))
        return true;
    void* controller = field<void*>(player, 0x1158);
    if ((controller && slot<bool>(controller, 0x58)) || sub_04b0eb0(player)
        || slot<bool>(field<void*>(player, 0x11b0), 0x40))
        return true;
    return blend == 1.0f && !enabled
        && sub_04b0e60(player, direction, slot<bool>(player, 0x950) ? 1.0f : amount);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0050d450 sym=_GLOBAL__sub_I_t1_player_strafe_state.cpp
struct Init520 {
    Init520()
    {
        g_15f3c68 = 0;
        sub_001b9a0(&g_15f3c70, "Player", "T1Strafe", sub_04fe100, StringToStringId("T1Strafe", true), 6);
        sub_00e9700(&g_15f3c98, sub_04ffe20, "NoCoverState", 3);
        sub_00e9700(&g_15f3cb0, sub_04ffe80, "EnteringCoverState", 3);
        sub_00e9700(&g_15f3cc8, sub_04ffee0, "InCoverState", 3);
        sub_00e9700(&g_15f3ce0, sub_04fff40, "ShareCoverState", 3);
        sub_001b9a0(&g_15f3d00, "Player", "Sprint", sub_05006a0, StringToStringId("Sprint", true), 6);
    }
} init520;
}  // namespace
