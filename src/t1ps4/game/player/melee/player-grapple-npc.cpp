// t1ps4/src/game/player/melee/player-grapple-npc.cpp, TU 580 (118 functions).
// Reconstruction by player9. State names from the registration at 0x5c1bd0.
// The other callbacks use the vtable addresses as evidence of their receiver.
// [I] Their unused arguments are unresolved. Keep separate thunks for each slot.
#include "unk/player-grapple-npc.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static U32 g_15f7d40;

namespace {
using player_carry::field;
using player_carry::slot;
using player_carry::resolve;

constexpr I32 noTime = -0x40000000;

bool live(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

void relocate(void*& ptr, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    const auto address = reinterpret_cast<uintptr_t>(ptr);
    if (address < hi && address >= lo && address)
        ptr = reinterpret_cast<void*>(address + delta);
}
} // namespace

namespace {
Unk_BoxedValue query(Process* target, U32 event)
{
    Unk_BoxedValue result, params[4]{};
    sub_0a71ca0(&result, nullptr, 0, event, target->m_pHandle, target->field_8c,
                params, params + 1, params + 2, params + 3);
    return result;
}

void updateMotion(void* action, Process* player, size_t offset)
{
    const auto speed = query(player, 0x3c043f90);
    const auto direction = query(player, 0x410150c0);
    if (speed.m_type && direction.m_type) {
        const auto v = Unk_AsBoxed(&direction)->GetAsVector();
        field<Unk_Vec4>(action, offset).m = _mm_loadu_ps(v.v);
        field<float>(action, offset + 0x10) = sub_0bed080(Unk_AsBoxed(&speed), 0.0f);
    }
}

I32 ticks(float seconds)
{
    return _mm_cvttss_si32(_mm_set_ss(seconds * 300.0f));
}

I32 elapsed(I32 now, I32 stamp)
{
    return I32(U32(now) - U32(stamp));
}

void* controller(Unk_ProcessStateObj* state)
{
    return field<void*>(state->m_pOwner, 0x1178);
}
} // namespace

namespace {
// [V] Inline construction before the two action vtables are installed.
void initAction(void* action, void* move)
{
    field<I32>(action, 0x18) = 0;
    field<I32>(action, 0x1c) = -1;
    field<I32>(action, 0x20) = 0;
    field<void*>(action, 0x28) = nullptr;
    field<void*>(action, 8) = action;
    field<void*>(action, 0x10) = action;
    field<void**>(action, 0) = vt_014b9260 + 2;
    field<void*>(action, 0x30) = move;
    field<void*>(action, 0x38) = field<void*>(action, 0x40) = nullptr;
    sub_049a280_validate(action);
}

void initStick(Unk_ProcessStateObj* state, Character* player, size_t offset, float scale)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    const float strength = sub_07be490(pad, 0);
    const auto direction = sub_07be3d0(pad, 0);
    sub_0537430(&field<U8>(state, offset), player, direction, strength);
    field<float>(state, offset + 0x94) = scale;
}
} // namespace

// @func 0x005bc1f0
void sub_05bc1f0(Character* player)
{
    field<float>(player, 0x22a4) = 0.3f;
}

// @func 0x005bc200
void sub_05bc200(Character* player)
{
    field<float>(player, 0x22a4) = 0.0f;
}

// @func 0x005bc210
Unk_14c4d70* sub_05bc210()
{
    auto* self = new Unk_14c4d70;
    field<void**>(self, 0) = vt_014c4d60 + 2;
    self->process.m_pRec = nullptr;
    self->process.m_id = 0;
    self->velocity = 0.0f;
    self->start = noTime;
    self->stamp = noTime;
    self->blocked = false;
    self->first.table = vt_014c4e78 + 2;
    self->first.value = 0.0f;
    self->second = vt_014c4f38 + 2;
    self->timeA = 0;
    self->timeB = 0;
    return self;
}

// @func 0x005bc2c0
Unk_ProcessStateObj* sub_05bc2c0(const Unk_StateRecord* record, void*)
{
    auto* self = new (::operator new(0x340)) Unk_ProcessStateObj;
    field<void**>(self, 0) = vt_014c5030 + 2;
    field<U32>(self, 0x18) = 0;
    sub_05355a0(&field<U8>(self, 0x20));
    self->m_pRecord = record;
    return self;
}

// @func 0x005bc310
bool sub_05bc310(Process* player)
{
    return sub_0a802a0(player, &g_15f7d48);
}

// @func 0x005bc460
Unk_ProcessStateObj* sub_05bc460(const Unk_StateRecord* record, void*)
{
    auto* self = new (::operator new(0x360)) Unk_ProcessStateObj;
    field<void**>(self, 0) = vt_014c50d8 + 2;
    field<U32>(self, 0x18) = 0;
    sub_05355a0(&field<U8>(self, 0x30));
    field<U32>(self, 0x340) = 0;
    field<U32>(self, 0x344) = 0;
    self->m_pRecord = record;
    return self;
}

// @func 0x005bc4c0
bool sub_05bc4c0(Process* player)
{
    return sub_0a802a0(player, &g_15f7d70);
}

// @func 0x005bc4d0
Unk_ScriptValue sub_05bc4d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    const U8 on = 1;
    const I32 duration = 0;
    sub_0bca420(0x8e937b02, &g_15f7d68, &on, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// @func 0x005bc540
void sub_05bc540(Unk_14c4d70* self)
{
    self->MoveActionController::~MoveActionController();
}

// @func 0x005bc560
void sub_05bc560(Unk_14c4d70* self)
{
    self->MoveActionController::~MoveActionController();
    ::operator delete(self);
}

// @func 0x005bc590
void sub_05bc590(Unk_14c4d70* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(self->mode, delta, lo, hi);
    self->MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x005bc5c0
void sub_05bc5c0(Unk_14c4d70* self, Process* target)
{
    self->hasDelta = false;
    self->field_17c = 0;
    self->mode = &self->second;
    sub_05bf650(self, target);
}

// @func 0x005bc5f0
void sub_05bc5f0(Unk_14c4d70* self, Process* target, float amount)
{
    self->hasDelta = false;
    self->first.value = amount;
    self->mode = &self->first;
    sub_05bf650(self, target);
}

// @func 0x005bc620
bool sub_05bc620(Unk_14c4d70* self, const I32* time)
{
    sub_05bf8e0(self->m_pOwner);
    const I32 duration = *time;
    float target = float(duration) / 300.0f > 0.0f ? 0.2f : 0.0f;
    auto* limits = static_cast<const float*>(LookupPointer(0x9531da7c));
    const I32 now = sub_0a74fc0()->m_frame;
    const bool expired = self->stamp != noTime && elapsed(now, self->stamp) >= ticks(limits[0]);
    if (!expired) {
        if (elapsed(now, self->start) >= ticks(limits[2]) || self->blocked || duration > ticks(limits[1])) {
            target = 1.0f;
            if (self->stamp == noTime)
                self->stamp = now;
        } else {
            self->stamp = noTime;
        }
    }
    const float dt = GetProcessDeltaTime();
    const float x = dt * 10.0f;
    const float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float offset = self->amount - target;
    const float step = dt * (self->velocity + offset * 10.0f);
    self->velocity = decay * (self->velocity - step * 10.0f);
    self->amount = target + decay * (offset + step);
    sub_05bf9d0(self->m_pOwner, self->amount);
    return expired && slot<bool>(self, 0x88);
}

// @func 0x005bc7e0
void sub_05bc7e0(Unk_14c4d70* self)
{
    auto* player = self->m_pOwner;
    auto* layer = sub_09f9d20(sub_07dcc00(player), 0x7668dbb7);
    if (layer)
        sub_09c6e90(layer, 0.2f, 1);
    Unk_ProcessFrames fade;
    fade.m_value = 30;
    sub_074fa70(field<I32>(player, 0x27d4), 0xc6535f81, fade);
}

// @func 0x005bc840
StringId32 sub_05bc840(void*)
{
    return 0x72dca3ac;
}

// @func 0x005bc850
bool sub_05bc850(Unk_14c4d70* self)
{
    return slot<Process*>(self, 0x78) != nullptr;
}

// @func 0x005bc870
bool sub_05bc870(Unk_14c4d70* self)
{
    const bool active = slot<bool>(self, 0x58);
    auto* player = self->m_pOwner;
    const I32 now = player->field_b0->m_frame;
    if (!active && now > I32(U32(self->timeB) + 600))
        return true;
    const I32 stamp = field<I32>(player, 0x2520);
    if (now > I32(U32(stamp) + 300) && stamp > self->timeA)   // Q14: branch form gives the original's mov al,1 / jg
        return true;
    return false;
}

// @func 0x005bc8d0
void sub_05bc8d0(Unk_14c4d70* self)
{
    ++self->count;
}

// @func 0x005bc8e0
void sub_05bc8e0(Unk_14c4d70* self)
{
    if (live(self->process))
        sub_0a7f5c0(self->process.m_pRec, self->process.m_id);
    slot<void>(self, 0x48);
    sub_04f6120(g_0015eed78, 0x96d58a58);
}

// @func 0x005bc940
Process* sub_05bc940(Unk_14c4d70* self)
{
    if (!resolve(self->process))
        return nullptr;
    return resolve(field<Unk_ProcessHandle>(resolve(self->process), 0x3f8));
}

// @func 0x005bccf0
bool sub_05bccf0(Unk_14c4d70* self)
{
    // The slot pointer is loaded before the up vector is built (call through a register).
    const auto request = reinterpret_cast<bool (*)(void*, U32, Unk_Vec4*)>((*(void***)self)[0x80 / 8]);
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    return request(self, 0xdd6f36feu, &up);
}

// @func 0x005bcf90
bool sub_05bcf90(Unk_14c4d70* self)
{
    auto* target = slot<Process*>(self, 0x78);
    if (!target)
        return false;
    auto* npc = sub_0095ba0(target);
    auto* simple = sub_00ed3e0(target);
    if (npc ? !slot<bool>(npc, 0x6c0) : (!simple || field<I16>(simple, 0x3b8) >= 0))
        return false;
    const auto q = self->m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m;
    const auto x = UnkV_Splat0(q);
    const auto y = UnkV_Splat1(q);
    const auto z = UnkV_Splat2(q);
    const auto w = UnkV_Splat3(q);
    const auto square = _mm_mul_ps(q, q);
    const auto xxYY = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat1(square));
    const auto xzWY = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const auto yzWX = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const auto half = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWY, _mm_sub_ps(_mm_setzero_ps(), xxYY)), yzWX);
    const Unk_Vec4 forward(_mm_add_ps(_mm_add_ps(half, half), _mm_setr_ps(0, 0, 1, 0)));
    if (!slot<bool>(self, 0x80, 0x3be26a3, &forward))
        return false;
    slot<void>(self->m_pOwner, 0xa90);
    return true;
}

// @func 0x005bd1d0
void sub_05bd1d0(Unk_14c4d70* self)
{
    self->blocked = true;
}

// @func 0x005bd1e0
void sub_05bd1e0(Unk_14c4d70* self)
{
    slot<void>(self, 0x70);
    self->sub_07f4e80(0, true);
}

// @func 0x005bd210
void sub_05bd210(Unk_14c4d70* self, const I32* time)
{
    self->flag = 0;
    self->timeA = *time;
    self->timeB = noTime;
}

// @func 0x005bd230
void sub_05bd230(Unk_14c4d70* self, const I32* time)
{
    self->timeB = *time;
    self->timeA = noTime;
    self->flag = 0;
}

// @func 0x005bd250
bool sub_05bd250(Unk_14c4d70* self)
{
    return *(const bool*)&self->flag;
}

// @func 0x005bd260
void sub_05bd260(Unk_14c4d70* self, U8 flag)
{
    self->flag = flag;
}

// @func 0x005bd270
void sub_05bd270(Unk_14c4d70* self)
{
    if (live(self->process)) {
        const auto request = reinterpret_cast<bool (*)(void*, U32, Unk_Vec4*)>((*(void***)self)[0x80 / 8]);
        Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
        request(self, 0x8091cfa4u, &up);
    }
}

// @func 0x005bd2d0
void sub_05bd2d0(Unk_14c4d70* self, const Unk_Vec4* value)
{
    if (self->sub_07f4f50(0, false) != 0)
        return;
    self->sub_07f4e80(0, true);
    self->CreateAction(3);
    Character* const owner = self->m_pOwner;
    const Unk_Vec4 copy = *value;
    self->sub_07f4cd0(0, sub_0534ef0(owner, &copy));
    self->CreateAction(0);
    self->sub_07f4cd0(0, slot<Unk_MoveAction*>(self->mode, 0x38, self->m_pOwner, true));
}

// @func 0x005bd370
void sub_05bd370(Unk_14c4d70* self, const Unk_Vec4* delta)
{
    const auto d = delta->m;
    self->delta.m = self->hasDelta ? _mm_add_ps(d, self->delta.m) : d;
    self->hasDelta = true;
}

// @func 0x005bd3a0
Unk_Vec4 sub_05bd3a0(Unk_14c4d70* self)
{
    return self->delta;
}

// @func 0x005bd3b0
bool sub_05bd3b0(Unk_14c4d70* self)
{
    const bool changed = self->hasDelta;
    self->hasDelta = false;
    return changed;
}

// File-local view of the two flag bytes +0x54 and +0x55 of g_15f5110.
struct DebugFlagView { U64 field_00; U8 pad[0x4c]; U8 field_54, field_55; };

// @func 0x005bd3c0
bool sub_05bd3c0(void*, const I32* time)
{
    auto* flags = (const DebugFlagView*)&g_15f5110;
    // Q14: no short circuit, as in the original.
    return ((*time > 900) & !flags->field_54) | (flags->field_55 != 0);
}

// @func 0x005bd3f0
void sub_05bd3f0(void*, Character* player)
{
    field<U32>(sub_09f9630(sub_07dcc00(player)), 0xdc) = 0;
}

// @func 0x005bd410
bool sub_05bd410(void*)
{
    return false;
}

// @func 0x005bd420
bool sub_05bd420(void*)
{
    return false;
}

// @func 0x005bd430
StringId32 sub_05bd430(void*)
{
    return 0x32e3f2e5;
}

// @func 0x005bd440
float sub_05bd440(void*, Character* player)
{
    return *reinterpret_cast<const float*>(sub_0472b10(&field<U8>(player, 0x2528)) + 0xd8);
}

// @func 0x005bd460
bool sub_05bd460(void*)
{
    return true;
}

// @func 0x005bd470
float sub_05bd470(void* self)
{
    return field<float>(self, 8);
}

// @func 0x005bd480
Unk_MoveAction* sub_05bd480(void* mode, Character*, bool)
{
    auto* action = static_cast<Unk_MoveAction*>(::operator new(0x80));
    auto* move = static_cast<void***>(::operator new(8));
    *move = vt_014b92d0 + 2;
    initAction(action, move);
    field<void**>(action, 0) = vt_014c4ec8 + 2;
    field<void*>(action, 0x58) = mode;
    field<bool>(action, 0x54) = true;
    field<U32>(action, 0x48) = 0;
    field<U32>(action, 0x50) = 0;
    field<U32>(action, 0x4c) = 0;
    field<Unk_Vec4>(action, 0x60).m = _mm_setr_ps(0, 0, 1, 0);
    field<float>(action, 0x70) = 0.0f;
    return action;
}

// @func 0x005bd540
void sub_05bd540(void*)
{
    // Empty destructor slot, paired with the following deleting destructor.
}

// @func 0x005bd550
void sub_05bd550(void* self)
{
    ::operator delete(self);
}

// @func 0x005be240
void sub_05be240(void* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(field<void*>(self, 0x58), delta, lo, hi);
    sub_049a530_base(self, delta, lo, hi);
}

// @func 0x005be260
void sub_05be260(void* self, Process* player)
{
    updateMotion(self, player, 0x60);
}

// @func 0x005be3e0
void sub_05be3e0(void*)
{
    // Empty mode callback at +0x00, 0x14c4f48.
}

// @func 0x005be3f0
bool sub_05be3f0(void*)
{
    return true;
}

// @func 0x005be400
bool sub_05be400(void*)
{
    return true;
}

// @func 0x005be410
StringId32 sub_05be410(void*)
{
    return 0xb358f34f;
}

// @func 0x005be420
float sub_05be420(void*)
{
    return 1.25f;
}

// @func 0x005be430
bool sub_05be430(void*)
{
    return false;
}

// @func 0x005be440
float sub_05be440(void*)
{
    return 0.2f;
}

// @func 0x005be450
Unk_MoveAction* sub_05be450(void* mode, Character*, bool enabled)
{
    auto* action = static_cast<Unk_MoveAction*>(::operator new(0x90));
    void* move = ::operator new(0x10);
    sub_0499d60_init(move, 0.6f);
    initAction(action, move);
    field<void**>(action, 0) = vt_014c4f88 + 2;
    field<void*>(action, 0x60) = mode;
    field<bool>(action, 0x58) = enabled;
    __builtin_memset(&field<U8>(action, 0x48), 0, 0x10);
    field<Unk_Vec4>(action, 0x70).m = _mm_setr_ps(0, 0, 1, 0);
    field<float>(action, 0x80) = 0.0f;
    return action;
}

// @func 0x005be520
void sub_05be520(void*)
{
    // Empty destructor slot, paired with the following deleting destructor.
}

// @func 0x005be530
void sub_05be530(void* self)
{
    ::operator delete(self);
}

// @func 0x005be730
void sub_05be730(void* self, Character* player)
{
    field<float>(player, 0x22a4) = 0.0f;
    sub_049a390(self, player);
}

// @func 0x005bf4b0
void sub_05bf4b0(void* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(field<void*>(self, 0x60), delta, lo, hi);
    sub_049a530_base(self, delta, lo, hi);
}

// @func 0x005bf4d0
void sub_05bf4d0(void* self, Process* player)
{
    updateMotion(self, player, 0x70);
}

// @func 0x005bf650
void sub_05bf650(Unk_14c4d70* self, Process* target)
{
    self->count = 0;
    sub_0473160(&field<U8>(self->m_pOwner, 0x2528), false, false);
    void* mode = &field<U8>(self->m_pOwner, 0x2528);
    sub_04724c0(mode, sub_0472ec0(mode));
    sub_049fbe0(self->m_pOwner);
    if (slot<Process*>(self, 0x78) == target) {
        sub_05bf7e0(self);
        return;
    }
    if (live(self->process))
        sub_0a7f5c0(self->process.m_pRec, self->process.m_id);
    struct SpawnArgs {
        Process* target;
        Character* player;
        I32 field_10;
    } params{target, self->m_pOwner, 0};
    Unk_SpawnInfo_14ed1f0 info(0x9786d86c);
    info.field_28 = &params;
    info.field_10 = target;
    player_carry::save(self->process, sub_0a80bb0(&info, nullptr));
    sub_05bf7e0(self);
    self->amount = 0.2f;
    self->velocity = 0.0f;
    self->start = sub_0a74fc0()->m_frame;
    self->stamp = noTime;
    self->blocked = false;
}

// @func 0x005bf7e0
void sub_05bf7e0(Unk_14c4d70* self)
{
    self->sub_07f4e80(0, true);
    self->CreateAction(0);
    auto* limits = static_cast<const float*>(LookupPointer(0x9531da7c));
    const I32 now = sub_0a74fc0()->m_frame;
    bool enabled = false;
    if (self->stamp == noTime || elapsed(now, self->stamp) < ticks(limits[0])) {
        if (elapsed(now, self->start) < ticks(limits[2]) && !self->blocked && ticks(limits[1]) >= 0) {
            enabled = true;
            self->stamp = noTime;
        } else if (self->stamp == noTime) {
            self->stamp = now;
        }
    }
    self->sub_07f4cd0(0, slot<Unk_MoveAction*>(self->mode, 0x38, self->m_pOwner, enabled));
}

// @func 0x005bf8e0
void sub_05bf8e0(Character* player)
{
    auto* layer = sub_09f9d20(sub_07dcc00(player), 0x7668dbb7);
    if (!layer) {
        void* control = sub_07dcc00(player);
        sub_07dcc00(player);
        layer = static_cast<Unk_AnimSimpleLayer*>(sub_09f9460(control, 0x7668dbb7, 2, 15));
        Unk_AnimSimplePlayParams params;
        sub_09e1050(layer, 0x36f5ef1e, &params);
    }
    sub_09f5120(layer, 1.0f, 0.2f, 1);
}

// @func 0x005bf9d0
void sub_05bf9d0(Character* player, float amount)
{
    sub_0c84610(2);
    sub_0c84640("Struggle blend: %f\n", amount);
    void* control = sub_07dcc00(player);
    auto* layer = sub_09f9d20(control, 0x7668dbb7);
    if (layer) {
        Unk_ProcessFrames fade, hold;
        fade.m_value = 60;
        hold.m_value = 150;
        const float target = double(amount) > 0.9 ? 1.0f : 0.001f;
        sub_074f8c0(field<I32>(player, 0x27d4), 0xc6535f81, 0xc6535f81, 0xfb71595,
                    fade, hold, target, 0.0f, 1.0f, false, true, false);
        sub_09f5120(layer, amount > 0.001f ? amount : 0.001f, 0.2f, 1);
        field<float>(sub_09f9630(control), 0xd8) = amount;
    }
}

// @func 0x005c02d0
void sub_05c02d0(void*)
{
    // Empty destructor slot, paired with the following deleting destructor.
}

// @func 0x005c02e0
void sub_05c02e0(void* self)
{
    ::operator delete(self);
}

// @func 0x005c02f0
Unk_05c02f0* sub_05c02f0(Unk_05c02f0* out)
{
    out->locator = Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    out->valid = true;
    return out;
}

// @func 0x005c0310
bool sub_05c0310(void* self, Unk_AnimStateInstance* state, Unk_05c02f0* out)
{
    Unk_AnimEvalResult result;
    bool valid = false;
    if (state->sub_09b6a50(&field<U32>(self, 0xc), 1, &result, false, nullptr, false) != 0) {
        __builtin_memcpy(&out->locator.m_pos, result.m_bytes + 0x20, 16);
        __builtin_memcpy(&out->locator.m_rot, result.m_bytes + 0x10, 16);
        valid = true;
        field<bool>(self, 8) = true;
    }
    out->valid = valid;
    return true;
}

// @func 0x005c0380
Unk_05c02f0* sub_05c0380(Unk_05c02f0* out, void*, const Unk_05c02f0* a, const Unk_05c02f0* b, float, float weight)
{
    if (a->valid && b->valid) {
        const auto from = a->locator.m_pos.m;
        const auto diff = _mm_sub_ps(b->locator.m_pos.m, from);
        const Unk_Vec4 t(_mm_set1_ps(weight));
        const auto p = _mm_add_ps(from, _mm_mul_ps(t.m, diff));
        const Unk_Vec4 q1 = a->locator.m_rot;
        const Unk_Vec4 q2 = b->locator.m_rot;
        const auto q = sub_0cd19b0(q1, q2, t);
        out->locator = Locator(p, q.m);
        out->valid = true;
    } else {
        out->valid = false;
    }
    return out;
}

// @func 0x005c0410
void sub_05c0410(Unk_ProcessStateObj* self)
{
    field<void**>(self, 0) = vt_014c5030 + 2;
    sub_0535670(&field<U8>(self, 0x20));
    self->Unk_ProcessStateObj::~Unk_ProcessStateObj();
}

// @func 0x005c0440
void sub_05c0440(Unk_ProcessStateObj* self)
{
    sub_05c0410(self);
    ::operator delete(self);
}

// @func 0x005c0480
void sub_05c0480(Unk_ProcessStateObj* self, Unk_Event* event)
{
    switch (event->m_message) {
    case 0x53ab0a47:
        slot<void>(controller(self), 0xa8);
        break;
    case 0x410150c0: {
        auto& value = field<Unk_Vec4>(self, 0x330);
        value = field<Unk_Vec4>(self, 0x90);
        Unk_BoxedValue response;
        response.m_type = 11;
        sub_0becb40(reinterpret_cast<void**>(&response.m_value), &value);
        event->m_response = response;
        break;
    }
    case 0x3c043f90:
        __builtin_memcpy(&event->m_response.m_value, &field<float>(self, 0xa0), 4);
        event->m_response.m_type = 6;
        break;
    default:
        sub_054e610(self, event);
        break;
    }
}

// @func 0x005c0520
void sub_05c0520(Unk_ProcessStateObj* self)
{
    auto* player = static_cast<Character*>(self->m_pOwner);
    if (sub_0a7f280(player) == 0xbc9990a7) {
        auto* target = slot<const U8*>(field<void*>(player, 0x1178), 0x78);
        sub_0017270(g_1565d90, 0x9214160d, target, nullptr, &g_16207d0, nullptr);
        const I32 time = player->field_b0->m_frame;
        slot<void>(field<void*>(player, 0x1178), 0xb8, &time);
    } else {
        auto* layer = sub_09f9d20(sub_07dcc00(player), 0x7668dbb7);
        if (layer && slot<float>(layer, 8) > 0.5f)
            sub_0017270(g_1565d90, 0x9f82bde3, reinterpret_cast<const U8*>(player), nullptr, &g_16207d0, nullptr);
    }
    slot<void>(field<void*>(player, 0x10b0), 0x98, 0.2f);
    field<I32>(self, 0x18) = player->field_b0->m_frame;
    if (slot<Process*>(field<void*>(player, 0x1178), 0x78)) {
        auto* ctrl = field<void*>(player, 0x1178);
        slot<void>(ctrl, 0x30, slot<Process*>(ctrl, 0x78));
    }
    initStick(self, player, 0x20, 0.75f);
}

// @func 0x005c06a0
void sub_05c06a0(Unk_ProcessStateObj* self)
{
    auto* player = self->m_pOwner;
    if (sub_0a7f2c0(player) == 0x6954787b)
        return;
    slot<void>(field<void*>(player, 0x1178), 0xd8);
    slot<void>(field<void*>(player, 0x1178), 0x70);
    auto* facts = GetDictionary(g_1643645, 0x80d1477e);
    RECON_ASSERT(facts, "pFacts", "src/t1ps4/game/player/melee/player-grapple-npc.cpp", "Exit", 1636);
    Unk_BoxedValue value;
    value.m_type = 1;
    *reinterpret_cast<U8*>(&value.m_value) = 0;
    const FactEntry entry(0xfb7ca062, value);
    sub_0007480(facts, &entry);
}

// @func 0x005c0bc0
bool sub_05c0bc0(Unk_ProcessStateObj* self)
{
    return slot<bool>(controller(self), 0x90);
}

// @func 0x005c0be0
bool sub_05c0be0(void*)
{
    return false;
}

// @func 0x005c0bf0
bool sub_05c0bf0(void*)
{
    return true;
}

// @func 0x005c0c00
void sub_05c0c00(Unk_ProcessStateObj* self)
{
    field<void**>(self, 0) = vt_014c50d8 + 2;
    sub_0535670(&field<U8>(self, 0x30));
    self->Unk_ProcessStateObj::~Unk_ProcessStateObj();
}

// @func 0x005c0c30
void sub_05c0c30(Unk_ProcessStateObj* self)
{
    sub_05c0c00(self);
    ::operator delete(self);
}

// @func 0x005c0c70
void sub_05c0c70(Unk_ProcessStateObj* self, Unk_Event* event)
{
    switch (event->m_message) {
    case 0x410150c0: {
        auto& value = field<Unk_Vec4>(self, 0x350);
        value = field<Unk_Vec4>(self, 0xa0);
        Unk_BoxedValue response;
        response.m_type = 11;
        sub_0becb40(reinterpret_cast<void**>(&response.m_value), &value);
        event->m_response = response;
        return;
    }
    case 0x3c043f90:
        __builtin_memcpy(&event->m_response.m_value, &field<float>(self, 0xb0), 4);
        event->m_response.m_type = 6;
        return;
    case 0x4dca7d1c: {
        auto* player = static_cast<Character*>(self->m_pOwner);
        StringId32 id = 0x6e766ecc;
        if (event->m_numParams > 0) {
            const auto point = Unk_AsBoxed(event->m_params)->GetAsPoint();
            const auto q = player->m_boundFrame.GetLocatorWs().m_rot.m;
            const auto pos = player->m_boundFrame.GetLocatorWs().m_pos.m;
            const auto local = UnkQ_InvRotate(q, _mm_sub_ps(pos, _mm_loadu_ps(point.v)));
            const bool right = _mm_cvtss_f32(local) > 0.0f;
            const bool forward = _mm_cvtss_f32(UnkV_Splat2(local)) > 0.0f;
            if (forward)
                id = right ? 0x6e766ecc : 0x5b87e02b;
            else
                id = right ? 0xab37e18d : 0x9ec66f6a;
        }
        auto* layer = sub_09fad80(sub_07dcc00(player));
        Unk_AnimFadeParams params;
        params.m_a0 = 0.0f;
        params.m_a4 = params.m_a8 = 0.2f;
        params.m_c8 = 1;
        params.m_mode = 2;
        params.m_hasApRef = 0;
        params.m_c9_9 = 0;
        sub_09cd0d0(layer, id, &params);
        break;
    }
    }
    sub_054e610(self, event);
}

// @func 0x005c0ed0
void sub_05c0ed0(Unk_ProcessStateObj* self)
{
    const U8 off = 0;
    sub_0bcb980(&g_15f7d68, &off);
    auto*& moves = field<void*>(self, 0x20);
    moves = nullptr;
    auto* player = static_cast<Character*>(self->m_pOwner);
    slot<void>(field<void*>(player, 0x10b0), 0x98, 0.2f);
    field<I32>(self, 0x18) = player->field_b0->m_frame;
    field<I32>(self, 0x340) = noTime;
    field<bool>(self, 0x348) = false;
    auto* target = slot<Character*>(field<void*>(player, 0x1178), 0x78);
    const bool sarah = !target || slot<U32>(slot<void*>(target, 0x370), 0x50) == 0xd0a978be;
    moves = ::operator new(8);
    field<void**>(moves, 0) = (sarah ? vt_014c51d0 : vt_014c5180) + 2;
    if (target) {
        auto* npc = sub_0095ba0(target);
        auto* simple = sub_00ed3e0(target);
        const char* type = npc ? slot<const char*>(npc, 0xa80) : (simple ? sub_00eeb90(simple) : nullptr);
        const U32 set = sub_0108c90(type, "carry", slot<const char*>(moves, 8));
        field<Unk_AnimOverlays*>(sub_07dcc00(target), 0x48)->sub_09ee180(set, false);
        auto* layer = sub_09fa100(sub_07dcc00(target), 0xcf305d88);
        if (layer)
            field<Unk_Vec4>(layer, 0x520).m = _mm_setzero_ps();
        sub_05c1990(self, target);
        RECON_ASSERT(moves, "m_pCarryMovSet != NULL", "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/player-grapple-npc.cpp", "Enter", 1875);
    }
    sub_04724c0(&field<U8>(player, 0x2528), slot<U32>(moves, 0x20));
    initStick(self, player, 0x30, 0.5f);
}

// @func 0x005c1110
void sub_05c1110(Unk_ProcessStateObj* self)
{
    auto* player = self->m_pOwner;
    if (sub_0a7f2c0(player) == 0x6954787b)
        return;
    slot<void>(field<void*>(player, 0x1178), 0x70);
    auto* facts = GetDictionary(g_1643645, 0x80d1477e);
    RECON_ASSERT(facts, "pFacts", "src/t1ps4/game/player/melee/player-grapple-npc.cpp", "Exit", 2072);
    Unk_BoxedValue value;
    value.m_type = 1;
    *reinterpret_cast<U8*>(&value.m_value) = 0;
    const FactEntry entry(0xfb7ca062, value);
    sub_0007480(facts, &entry);
}

// @func 0x005c1940
void sub_05c1940(Unk_ProcessStateObj* self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(field<void*>(self, 0x20), delta, lo, hi);
    self->Unk_ProcessStateObj::Relocate(delta, lo, hi);
}

// @func 0x005c1960
bool sub_05c1960(Unk_ProcessStateObj* self)
{
    return slot<bool>(controller(self), 0x90);
}

// @func 0x005c1980
bool sub_05c1980(void*)
{
    return false;
}

// @func 0x005c1990
void sub_05c1990(void*, Process* actor)
{
    auto* npc = sub_0095ba0(actor);
    auto* props = npc ? field<void*>(npc, 0xf28) : nullptr;
    if (props) {
        const U32 count = field<U32>(props, 0x38);
        for (U32 i = 0; i < count; ++i) {
            const auto* def = sub_07a9a80_prop(props, i);
            auto* child = sub_07a9990_prop(props, i);
            if (def && child)
                sub_0ad0930(sub_07e0050(child), 0x820);
        }
    }
    sub_0ad0930(sub_07e0050(actor), 0x820);
}

// @func 0x005c1a30
const char* sub_05c1a30(void*)
{
    return "carried-walk-ellie";
}

// @func 0x005c1a40
const char* sub_05c1a40(void*)
{
    return "carried-run-ellie";
}

// @func 0x005c1a50
const char* sub_05c1a50(void*)
{
    return "carried-sprint-ellie";
}

// @func 0x005c1a60
StringId32 sub_05c1a60(void*)
{
    return 0x65659c05;
}

// @func 0x005c1a70
StringId32 sub_05c1a70(void*)
{
    return 0xa62b7ed6;
}

// @func 0x005c1a80
StringId32 sub_05c1a80(void*)
{
    return 0x89754a47;
}

// @func 0x005c1a90
bool sub_05c1a90(void*, Character* player)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    // Q14: no short circuit, as in the original.
    return sub_07be4e0(pad, 0x30765b5b, false) & !g_15f5110[0x332];
}

// @func 0x005c1ac0
bool sub_05c1ac0(void*, Character* player)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    // Q14: no short circuit, as in the original.
    return (sub_07be490(pad, 0) <= 0.8f) | (g_15f5110[0x332] != 0);
}

// @func 0x005c1b00
const char* sub_05c1b00(void*)
{
    return nullptr;
}

// @func 0x005c1b10
const char* sub_05c1b10(void*)
{
    return "carried-run-sarah";
}

// @func 0x005c1b20
const char* sub_05c1b20(void*)
{
    return g_15f7d68 ? "carried-run-fast-sarah" : "carried-sprint-sarah";
}

// @func 0x005c1b40
StringId32 sub_05c1b40(void*)
{
    return 0;
}

// @func 0x005c1b50
StringId32 sub_05c1b50(void*)
{
    return 0x627cf020;
}

// @func 0x005c1b60
StringId32 sub_05c1b60(void*)
{
    return !g_15f7d68 ? 0x4d22c4b1 : 0xf9532f93;
}

// @func 0x005c1b80
bool sub_05c1b80(void*, Character* player)
{
    auto* pad = &field<Unk_PlayerJoypad>(player, 0x1cb0);
    // Q14: no short circuit, as in the original.
    return (sub_07be490(pad, 0) > 0.8f) & !g_15f5110[0x332];
}

// @func 0x005c1bc0
bool sub_05c1bc0(void*)
{
    return false;
}

// @func 0x005c1bd0
void sub_05c1bd0()
{
    g_15f7d40 = 0;
    sub_001b9a0(&g_15f7d48, "Player", "GrappleNpc", sub_05bc2c0, StringToStringId("GrappleNpc", true), 4);
    sub_001b9a0(&g_15f7d70, "Player", "CarrySarah", sub_05bc460, StringToStringId("CarrySarah", true), 3);
    RECON_REGISTER_NATIVE(g_15f7d90, "set-player-carry-sarah-fast-mode", sub_05bc4d0);
}

// TU 580 additions
#include "unk/player-melee-action.h"
#include "unk/startup.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include <math.h>


I16 sub_09c78a0(void*, StringId32);
void sub_09f8120(Unk_AnimDataSub28*, const Unk_Vec4*, const Locator*);
void sub_09f81d0(Unk_AnimDataSub28*, const Unk_Vec4*, const Locator*);
void group580(void*, U32) __asm__("_ZN14Unk_IdGroupRefC2Ej");
bool valid580(const void*) __asm__("_ZNK14Unk_IdGroupRef7IsValidEv");
U32 count580(void*) __asm__("_ZN14Unk_IdGroupRef5CountEv");
extern void* vt_014c4ff8[];
struct Unk_ClimbAnimLocator {
    Locator loc;
    bool valid;
};
Unk_ClimbAnimLocator* sub_058b0e0(Unk_ClimbAnimLocator*, void*, Unk_AnimStateLayer*, const Unk_ClimbAnimLocator*);

namespace {
void* anim580(void* p) { return sub_07dcc00((NdGameObject*)p); }
__m128 inverse580(__m128 q) { return _mm_xor_ps(q, _mm_setr_ps(-0.f,-0.f,-0.f,0)); }
__m128 cross580(__m128 a, __m128 b)
{
    return _mm_permute_ps(a * _mm_permute_ps(b, 9) - b * _mm_permute_ps(a, 9), 9);
}
__m128 rotate580(__m128 q, __m128 p)
{
    auto t = cross580(q, p);
    auto v = t * _mm_set1_ps(q[3]) + cross580(q, t);
    return p + v + v;
}
__m128 product580(__m128 q, __m128 r)
{
    auto xyz = cross580(q, r) + _mm_set1_ps(q[3]) * r + _mm_set1_ps(r[3]) * q;
    return _mm_blend_ps(xyz, _mm_set1_ps(q[3] * r[3]) - UnkV_Dot3(q,r), 8);
}
}

// @func 0x005bc320
void sub_05bc320(Character* player)
{
    if (!slot<bool>(g_156a488, 0x128)) return;
    alignas(16) U8 group[0x30];
    group580(group, 0x931371e5);
    int level = sub_0649970();
    if (!valid580(group) || count580(group) < 2 || (level != 4 && level != 2)) return;
    U32 marker = slot<I32>(field<void*>(player, 0x11c0), 0xa8, 0x2ce414c0) > 0 ? 0x9a2486c0 : 0xf8821dcd;
    slot<void>(g_15ff120 + field<U32>(player, 0x27d4)*0x5f0, 0x38, marker, 1.f);
    BoundFrame ref = field<BoundFrame>(player, 0xd0);
    if (auto target = slot<Process*>(field<void*>(player, 0x1178), 0x78))
        ref = field<BoundFrame>(target, 0xd0);
    slot<void>(g_15ff120, 0x48, marker, &ref);
}

// @func 0x005bcac0
bool sub_05bcac0(Unk_14c4d70* self, U32 id, const Unk_Vec4& dir)
{
    auto target = (Process*)sub_07be670(slot<Process*>(self, 0x78));
    Unk_Request598 request;
    request.player = self->m_pOwner;
    request.target = target;
    request.useOther = true;
    request.probe = slot<Unk_MeleeProbeResult>(field<void*>(self->m_pOwner, 0x1170), 0x190, target);
    request.dir = dir;
    request.flag = false;
    Unk_Action598 action;
    sub_05e98b0(&action, &request, sub_05ec450(id, nullptr, nullptr));
    if (!action.record) return false;
    slot<void>(self, 0x70);
    if (action.record && field<void*>(action.record, 0x20)) {
        self->sub_07f4e80(0, true);
        sub_09ce110(sub_09fad80(anim580(self->m_pOwner)), 255);
        slot<void>(self, 0x48);
    }
    sub_05dfc70(&action);
    return true;
}

// @func 0x005bd0c0
bool sub_05bd0c0(Unk_14c4d70* self, const Unk_Vec4& dir)
{
    struct Pair { U32 condition, move; };
    static const Pair choices[] = {
        {0x5d9093b4, 0x15658d6e}, {0x187bb094, 0x5428ad97}, {0xfda33c8a, 0x4e763e12}
    };
    alignas(16) U32 test[20] = {};
    for (auto choice : choices) {
        test[0] = choice.condition;
        if (slot<bool>(field<void*>(self->m_pOwner, 0x1170), 0x150, test) &&
            slot<bool>(self, 0x80, choice.move, &dir)) return true;
    }
    return false;
}

// Q14: `offset` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x5bd560 and 0x5be540 each hold the full body).
template<U32 offset>
static void begin580(void* action, Character* player)
{
    sub_049a220(action, player);
    auto data = sub_09f9630(anim580(player));
    auto item = slot<void*>(player, 0x720);
    field<float>(data, 0xdc) = !item || sub_06c11b0(item) == 8 ? 1.f : 0.f;
    auto mode = field<void*>(action, offset);
    slot<void>(mode, 0, player);
    auto layer = sub_09fad80(anim580(player));
    auto simple = sub_09f9d20(anim580(player), 0x7668dbb7);
    float weight = simple ? slot<float>(simple, 8) : -1;
    if (field<U8>(action, offset == 0x60 ? 0x58 : 0x54) &&
        sub_09ccfd0(layer, 0xee6a5631) && weight > .5f) {
        sub_09cd8e0(layer, 0xee6a5631, nullptr, -1);
        return;
    }
    float blend = slot<float>(mode, 0x30);
    sub_09ce110(layer, 255);
    auto id = slot<U32>(mode, 0x18);
    Unk_AnimFadeParams params;
    params.m_a0 = 0;
    params.m_a4 = params.m_a8 = blend;
    params.m_c8 = 2;
    field<U16>(&params, 0xc9) = 2;
    sub_09cd0d0(layer, id, &params);
}

// @func 0x005bd560
void sub_05bd560(void* action, Character* player)
{
    begin580<0x58>(action, player);
}

// @func 0x005be540
void sub_05be540(void* action, Character* player)
{
    field<float>(player, 0x22a4) = .3f;
    begin580<0x60>(action, player);
}

// @func 0x005bd740
void sub_05bd740(void* action, Process* player)
{
    sub_05be260(action, player);
    sub_049a3e0(action, player);
    auto dir = field<Unk_Vec4>(action, 0x60).m;
    auto layer = sub_09fad80(anim580(player));
    sub_09cd890(sub_09fad80(anim580(player)));
    auto mode = field<void*>(action, 0x58);
    slot<U32>(mode, 0x18);
    auto data = sub_09f9630(anim580(player));
    auto ctrl = sub_09fa7a0(anim580(player));
    sub_09fa7b0(anim580(player));
    field<U32>(data, 0x84) = 1;
    bool moving = field<float>(action, 0x70) > 0;
    auto state = moving ? 0x86364ee3u : 0x104d181au;
    if (sub_09cd010(layer, state)) sub_09cd8e0(layer, state, nullptr, -1);
    auto& frame = field<BoundFrame>(player, 0xd0);
    if (!moving) dir = rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(0,0,1,0));
    field<float>(data, 0xc8) = field<float>(data, 0x78) = moving ? 1 : 0;
    field<float>(ctrl, 0x90) = slot<float>(mode, 0x20, player);
    auto local = rotate580(inverse580(frame.GetLocatorWs().m_rot.m), dir);
    float angle = atan2f(local[0], local[2]);
    auto& smooth = field<float>(action, 0x50);
    smooth = sub_0bf7940(&field<float>(action, 0x4c), smooth, angle, GetProcessDeltaTime(), 8);
    float z = cosf(smooth), x = sinf(smooth);
    field<float>(data, 0xb8) = z > 0 ? 1 : 0;
    field<float>(data, 0xbc) = z < 0 ? 1 : 0;
    field<float>(data, 0xc0) = __builtin_fmaxf(0,x);
    field<float>(data, 0xc4) = __builtin_fmaxf(0,-x);
    field<float>(data, 0xcc) = angle * 57.29578f;
    sub_0566470(&field<U8>(player, 0x1e20), (Character*)player, 0, angle, 8, 36000);
}

// @func 0x005bfe00
Unk_05c02f0 sub_05bfe00(Unk_14c4d70*, Process* target)
{
    auto anim = anim580(target);
    auto sample = [](Unk_AnimStateLayer* layer, Locator& loc) {
        struct Visitor { void** table; bool valid; U32 joint; };
        Visitor base{vt_014c4ff8 + 2, false, 0x74256539};
        Visitor end{vt_014c4ff8 + 2, false, 0x187c224b};
        Unk_ClimbAnimLocator initial{Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1)), true}, a, b;
        sub_058b0e0(&a, &base, layer, &initial);
        if (!a.valid) return false;
        sub_058b0e0(&b, &end, layer, &initial);
        if (!b.valid || !base.valid || !end.valid) return false;
        auto inverse = inverse580(a.loc.m_rot.m);
        loc.m_pos.m = rotate580(inverse, b.loc.m_pos.m - a.loc.m_pos.m);
        loc.m_rot.m = product580(inverse, b.loc.m_rot.m);
        return true;
    };
    Unk_05c02f0 out;
    out.valid = sample((Unk_AnimStateLayer*)sub_09fade0(anim), out.locator);
    if (!out.valid) {
        field<BoundFrame>(target, 0xd0).GetLocatorWs();
        return out;
    }
    auto layer = (Unk_AnimStateLayer*)sub_09fabc0(anim, 0xcf305d88);
    Locator overlay;
    if (layer && sample(layer, overlay)) {
        Unk_Vec4 weight(_mm_set1_ps(slot<float>(layer, 8)));
        auto& pos = out.locator.m_pos.m;
        pos += weight.m * (overlay.m_pos.m - pos);
        out.locator.m_rot = sub_0cd19b0(out.locator.m_rot, overlay.m_rot, weight);
    }
    return out;
}

// @func 0x005bfaf0
void sub_05bfaf0(Unk_14c4d70* self)
{
    auto target = slot<Process*>(self, 0x78);
    if (!target || !self->m_pOwner) return;
    if (field<U32>(target, 0x30) == 0x14b9c02) target = (Process*)self->m_pOwner;
    auto sample = sub_05bfe00(self, target);
    if (!sample.valid) return;
    auto& q = sample.locator.m_rot;
    if (!sub_0c6e5d0(q)) q.m *= UnkV_RsqrtNR(UnkV_Dot4(q.m,q.m));
    auto index = sub_07e00e0((Process*)self->m_pOwner, 0xb5afab6e);
    auto joint = sub_09f6a80(sub_09f88d0(anim580(self->m_pOwner)), index);
    auto pos = joint->m_pos.m + rotate580(joint->m_rot.m, sample.locator.m_pos.m);
    auto rot = product580(joint->m_rot.m, q.m);
    auto cache = sub_09f88d0(anim580(target));
    auto root = *sub_09f6a80(cache, 0);
    Unk_Vec4 delta(pos - root.m_pos.m);
    auto& frame = field<BoundFrame>(target, 0xd0);
    auto base = frame.GetLocatorWs();
    sub_09f8120((Unk_AnimDataSub28*)cache, &delta, &base);
    Unk_Vec4 change(product580(rot, inverse580(root.m_rot.m)));
    base = frame.GetLocatorWs();
    sub_09f81d0((Unk_AnimDataSub28*)cache, &change, &base);
}

// @func 0x005bb7c0
bool sub_05bb7c0(void* owner, void* target, Unk_ArmIkChain* chain, const U32* ids, bool requireReach, float weight)
{
    if (!weight) return false;
    float blend = 3 * weight * weight - 2 * weight * weight * weight;
    if (blend <= 0) return false;
    auto sample = [](void* data, U32 id) {
        return *sub_09f6a80((U8*)data + 0x28, I32(sub_09c78a0(data, id)));
    };
    auto hand = sample(owner, ids[0]);
    auto base = sample(owner, ids[1]);
    auto dest = sample(target, ids[2]);
    auto local = rotate580(inverse580(base.m_rot.m), hand.m_pos.m - base.m_pos.m);
    Unk_ArmIkRequest ik;
    ik.m_pChain = chain;
    ik.m_target.m = dest.m_pos.m + rotate580(dest.m_rot.m, local);
    ik.m_blend = blend;
    ik.m_34 = false;
    bool ok = SolveArmIk(&ik);
    if (ok || !requireReach) {
        auto relative = product580(inverse580(base.m_rot.m), hand.m_rot.m);
        auto goal = product580(dest.m_rot.m, relative);
        auto index = field<int8_t>(chain, 0x40);
        auto current = sub_0a17480(chain, index)[1].m;
        auto delta = product580(inverse580(current), goal);
        Unk_Vec4 rotation(delta * UnkV_RsqrtNR(UnkV_Dot4(delta,delta)));
        auto result = sub_0cd19b0(Unk_Vec4(_mm_setr_ps(0,0,0,1)), rotation, Unk_Vec4(_mm_set1_ps(blend)));
        sub_0a18c10(chain, index, result, true);
    }
    return ok;
}

// @func 0x005bcd20
void sub_05bcd20(Unk_14c4d70* self)
{
    if (slot<bool>(self->mode, 0x28)) sub_05bfaf0(self);
    if (!slot<bool>(self->mode, 0x10)) return;
    const float v = GetProcessDeltaTime() * 2.5f;
    float step = v > 0 ? v : 0;   // Q14: compare-selects (maxss/minss) rather than fmaxf/fminf, as the original
    const float cur = self->field_17c;
    float diff = 1 - cur;
    self->field_17c = cur + (diff < 0 ? (diff > -step ? diff : -step) : (diff < step ? diff : step));
    auto target = slot<Process*>(self, 0x78);
    auto player = self->m_pOwner;
    if (!player || !target) return;
    auto solve = [&](int arm, U32 joint, U32 base) {
        ScopedTempAllocator allocator("", 0, "");
        Unk_ArmIkChain chain;
        chain.Init((Process*)player, arm, false, false);
        sub_0a17d80(&chain);
        U32 ids[] = {joint, base, 0xb5afab6e};
        sub_05bb7c0(field<void*>(anim580(player), 0x18), field<void*>(anim580(target), 0x18),
                    &chain, ids, false, self->field_17c);
        sub_0a180d0(&chain, true);
    };
    solve(0, 0x57f325c7, 0xa7479ec2);
    sub_09f9630(anim580(player));
    if (slot<I32>(field<void*>(player, 0x1088), 0x88) == -1)
        solve(1, 0x658ac43c, 0x05fc3888);
}

void common580(void*, Character*) __asm__("_ZN16Unk_CommonAction5vf_38EPv");

static float damp580(float value, float target, float& velocity, float speed)
{
    float dt = GetProcessDeltaTime();
    float x = dt * speed;
    float scale = 1 / (1 + x + .48f*x*x + .235f*x*x*x);
    auto step = dt * ((value - target)*speed + velocity);
    velocity = (velocity - speed*step) * scale;
    return target + (value - target + step) * scale;
}

// Q14: `mode` and `strength` are template arguments so that each caller gets its own copy of the
// body, as the originals do (0x5bdb50 and 0x5bedb0 each hold the full body).
template<U32 mode, U32 strength>
static void turn580(void* action, Character* player)
{
    common580(action, player);
    auto camera = sub_074a020(field<I32>(player, 0x27d4));
    auto& frame = field<BoundFrame>(player, 0xd0);
    auto forward = [&] { return rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(0,0,1,0)); };
    auto look = rotate580(camera.m_rot.m, _mm_setr_ps(0,0,1,0));
    look = _mm_blend_ps(look, _mm_setzero_ps(), 10);
    auto desired = UnkV_NormalizeOr(look, UnkV_Dot3(look, look), forward());
    float dot = UnkV_Dot3(desired, forward())[0];
    float angle = acosf(__builtin_fminf(1, __builtin_fmaxf(-1, dot)));
    if (!slot<bool>(field<void*>(action, mode), 8) && !field<float>(action, strength)) angle = 0;
    float rest = damp580(angle, 0, field<float>(action, 0x48), 8);
    float turn = angle - __builtin_fmaxf(rest, angle - GetProcessDeltaTime()*12.5663706f);
    auto side = rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(-1,0,0,0));
    float half = turn * (UnkV_Dot3(side,desired)[0] < 0 ? .5f : -.5f);
    auto yaw = _mm_setr_ps(0, sinf(half), 0, cosf(half));
    Unk_Vec4 dir(rotate580(yaw, forward()));
    auto layer = sub_09fad80(anim580(player));
    ((NdGameObject*)player)->sub_07cded0(sub_0c6e0b0(dir));
    U32 key = 0xeb87513f;
    Unk_AnimEvalResult result;
    if (sub_09fbd50(layer)->sub_09b6a50(&key, 1, &result, false, nullptr, false)) {
        BoundFrame temp = frame;
        auto base = frame.GetLocatorWs();
        auto pos = _mm_loadu_ps((float*)(result.m_bytes+0x20));
        auto rot = _mm_loadu_ps((float*)(result.m_bytes+0x10));
        temp.SetLocatorWs(Locator(base.m_pos.m + rotate580(base.m_rot.m,pos), product580(base.m_rot.m,rot)));
    }
}

// @func 0x005bdb50
void sub_05bdb50(void* action, Character* player)
{
    turn580<0x58, 0x70>(action, player);
}

// @func 0x005bedb0
void sub_05bedb0(void* action, Character* player)
{
    turn580<0x60, 0x80>(action, player);
}

// @func 0x005be740
void sub_05be740(void* action, Process* player)
{
    sub_05bf4d0(action, player);
    sub_049a3e0(action, player);
    auto ch = (Character*)player;
    auto& blend = field<float>(sub_09f9630(anim580(player)), 0xdc);
    float target = slot<I32>(field<void*>(player, 0x1088), 0x88) == -1 ? 1 : 0;
    blend = damp580(blend, target, field<float>(action, 0x50), 10);
    auto dir = field<Unk_Vec4>(action, 0x70).m;
    sub_09fad80(anim580(player));
    sub_09cd890(sub_09fad80(anim580(player)));
    auto mode = field<void*>(action, 0x60);
    slot<U32>(mode, 0x18);
    auto data = sub_09f9630(anim580(player));
    auto ctrl = sub_09fa7a0(anim580(player));
    auto anim = sub_09fa7b0(anim580(player));
    field<U32>(data, 0x84) = 1;
    auto npc = slot<Process*>(field<void*>(player, 0x1178), 0x78);
    auto layer = npc ? sub_09fad80(anim580(npc)) : nullptr;
    auto turn = &field<U8>(player, 0x1e20);
    auto& desired = field<float>(data, 0xcc);
    if (npc && field<U32>(layer, 0x4d8) - sub_09fbc70(layer) < 2)
        desired = field<float>(data, 0x90) = field<float>(anim, 4);
    else {
        bool moving = field<float>(action, 0x80) > 0;
        auto& frame = field<BoundFrame>(player, 0xd0);
        if (!moving) dir = rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(0,0,1,0));
        field<float>(data, 0xc8) = field<float>(data, 0x78) = moving ? 1 : 0;
        field<float>(ctrl, 0x90) = slot<float>(mode, 0x20, player);
        auto local = rotate580(inverse580(frame.GetLocatorWs().m_rot.m), dir);
        float angle = atan2f(local[0], local[2]);
        auto& smooth = field<float>(action, 0x54);
        smooth = sub_0bf7940(&field<float>(action, 0x4c), smooth, angle, GetProcessDeltaTime(), 8);
        float z = cosf(smooth), x = sinf(smooth);
        field<float>(data, 0xb8) = z > 0 ? 1 : 0;
        field<float>(data, 0xbc) = z < 0 ? 1 : 0;
        field<float>(data, 0xc0) = __builtin_fmaxf(0,x);
        field<float>(data, 0xc4) = __builtin_fmaxf(0,-x);
        desired = angle * 57.29578f;
        sub_0566470(turn, ch, 0, angle, 8, 36000);
    }
    auto wrap = [](float angle) {
        float a = fmodf(angle, 360);
        return a < -180 ? a + 360 : a > 180 ? a - 360 : a;
    };
    sub_0c84610(2);
    sub_0c84640("MoveAngle: %f\n", field<float>(anim, 4));
    sub_0c84610(2);
    sub_0c84640("DesiredMoveAngle: %f\n", desired);
    sub_0c84610(2);
    sub_0c84640("Current move angle end: %f\n", sub_0566450(turn, ch));
    sub_0c84610(2);
    sub_0c84640("Desired to current diff: %f\n", wrap(wrap(desired)-wrap(sub_0566450(turn,ch))));
}

#include "unk/common-audio.h"
extern U8 g_15eed78[];

static void camera580(Character* p)
{
    void* ptr = g_158ad80;
    U64 blend = 0;
    sub_028c780(field<U32>(p, 0x27d4), &ptr, 0, &blend, nullptr);
}

static Unk_PlayerJoypad* stick580(Character* p, void* state, int offset)
{
    auto pad = &field<Unk_PlayerJoypad>(p, 0x1cb0);
    float amount = sub_07be490(pad, 0);
    auto dir = sub_07be3d0(pad, 0);
    sub_0537550(&field<U8>(state, offset), p, &dir, amount);
    return pad;
}

static I32 now580(Character* p)
{
    return field<I32>(field<void*>(p, 0xb0), 0x10);
}

// @func 0x005c0760
void sub_05c0760(Unk_ProcessStateObj* self)
{
    auto p = (Character*)self->m_pOwner;
    auto pad = stick580(p, self, 0x20);
    camera580(p);
    sub_05bc320(p);
    sub_09fad80(anim580(p));
    auto input = sub_07be3d0(pad, 0).m;
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto axis = rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(0,0,1,0));
    Unk_Vec4 dir(UnkV_NormalizeOr(input, UnkV_Dot3(input,input), axis));
    auto stamp = [&] {
        auto time = now580(p);
        slot<void>(controller(self), 0xc0, &time);
    };
    auto update = [&] {
        I32 zero = 0;
        if (slot<bool>(controller(self), 0x40, &zero)) {
            stamp();
            return slot<void>(p, 0xa90);
        }
        auto controls = field<void*>(p, 0x1098);
        if (slot<bool>(controls, 0x110)) {
            if (auto item = slot<void*>(p, 0x720)) {
                if (slot<I32>(item, 0x6b8) > 0) {
                    if (slot<bool>(controller(self), 0x80, 0xdbc19f08, &dir)) {
                        NpcAndNearestAlly selector(0, nullptr, false, 0, 0);
                        sub_00173a0(g_1565d90, 0x8b4495ea, &selector, nullptr, nullptr);
                        stamp();
                        sub_04f4bd0(g_15eed78, 1, 0xfd3bdfef, 0);
                        return slot<void>(p, 0xa90);
                    }
                } else {
                    slot<void>(controller(self), 0x68);
                    slot<void>(controls, 0x90);
                }
            }
        }
        sub_04a5c90(p, false);
        if (slot<bool>(controller(self), 0xa0, &dir)) {
            stamp();
            return slot<void>(p, 0xa90);
        }
        if (slot<bool>(controller(self), 0x98)) return;
        if (sub_07be490(pad, 0) > 0) {
            frame.GetLocatorWs();
            frame.GetLocatorWs();
        }
        if (slot<bool>(field<void*>(p, 0x1170), 0xf0)) return;
        auto inventory = field<void*>(p, 0x1088);
        if (!slot<bool>(inventory, 0xe8)) {
            if (sub_07be4e0(pad, 0xe83a8507, false)) slot<void>(inventory, 0xd8, 0);
            return;
        }
        bool active = sub_04a56a0(p);
        if (sub_0a7f280((Process*)p) == 0x6954787b) {
            struct Time { I32 ticks; Time(const Time& t) : ticks(t.ticks) {} };
            if (slot<Time>(p, 0xb0).ticks / 300.f < .5f) return;
        }
        if (active) slot<void>(p, 0xaa0);
    };
    update();
    sub_054ca70((Unk_PlayerStateBase*)self);
}

static void register580(Process* p)
{
    volatile U64& lock = field<U64>(g_172ad80, 0x2a30);
    for (U64 tries = 1; lock || !__sync_bool_compare_and_swap(&lock, 0, ~U64(0)); ++tries) {
        if (tries >= 10001) sub_0c823f0(1);
        _mm_pause();
    }
    _mm_lfence();
    auto entry = g_172ad80 + 0x2038 + 0x50 * field<U32>(g_172ad80, 0x2a14)++;
    field<Unk_ProcessHandleRec*>(entry, 0) = p ? p->m_pHandle : nullptr;
    field<U32>(entry, 8) = p ? p->field_8c : 0;
    _mm_sfence();
    __sync_lock_test_and_set(&lock, 0);
}

static void motion580(Unk_ProcessStateObj* self, Character* player)
{
    auto delta = slot<Unk_Vec4>(controller(self), 0xf0).m;
    bool valid = slot<bool>(controller(self), 0xf8);
    auto& active = field<bool>(self, 0x348);
    auto dt = elapsed(now580(player), field<I32>(self, 0x340));
    auto& frame = field<BoundFrame>(player, 0xd0);
    if (active) {
        if (dt > field<I32>(self, 0x344)) active = false;
        else frame.GetLocatorWs();
        return;
    }
    if (!valid) return;
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
    auto square = UnkV_Dot3(delta, delta);
    if (!(UnkV_SafeSqrt(square)[0] > 0)) return;
    if (auto dict = slot<FactDictionary*>(self->m_pOwner, 0x208)) {
        auto entry = sub_077c4c0(g_1643645, 0xd44346b4, dict);
        if (entry && entry->m_type && sub_0becf20(Unk_AsBoxed(entry), false)) return;
    }
    if (dt < 601) return;
    auto dir = UnkV_NormalizeOr(delta, square, _mm_setzero_ps());
    alignas(16) U8 params[0x40] = {};
    field<U32>(params, 0x18) = 12;
    field<Unk_Vec4>(params, 0x20).m = _mm_setr_ps(1.6333333f, 0, .3f, .5f);
    field<float>(params, 0x30) = -1;
    Unk_Vec4 point(frame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,1,1,1));
    frame.GetLocatorWs();
    auto right = rotate580(frame.GetLocatorWs().m_rot.m, _mm_setr_ps(1,0,0,0));
    bool left = UnkV_Dot3(right, dir)[0] < 0;
    auto play = [&](Character* ch, U32 id) {
        return slot<bool>(slot<void*>(ch, 0x2d0), 0x38, id, &point, params);
    };
    if (!play(player, left ? 0xe81e6640 : 0x5b98b892)) return;
    field<I32>(self, 0x340) = now580(player);
    field<I32>(self, 0x344) = 490;
    active = true;
    if (auto other = slot<Process*>(controller(self), 0x78))
        play(sub_00ed3e0(other), left ? 0x931619f4 : 0x2090c726);
}

// @func 0x005c11c0
void sub_05c11c0(Unk_ProcessStateObj* self)
{
    auto player = (Character*)self->m_pOwner;
    auto pad = stick580(player, self, 0x30);
    register580(self->m_pOwner);
    sub_04a62c0(player);
    camera580(player);
    motion580(self, player);
    auto layer = sub_09fad80(anim580(player));
    auto mode = field<void*>(self, 0x20);
    U32 id = slot<U32>(mode, 0x20);
    auto suffix = slot<const char*>(mode, 8);
    if (slot<bool>(mode, 0x30, player)) {
        id = slot<U32>(mode, 0x28);
        suffix = slot<const char*>(mode, 0x10);
    } else if (slot<bool>(mode, 0x38, player)) {
        id = slot<U32>(mode, 0x18);
        suffix = slot<const char*>(mode, 0);
    }
    RECON_ASSERT(id, "desiredMoveMode != INVALID_STRING_ID",
                 "src/t1ps4/game/player/melee/player-grapple-npc.cpp", "Update", 2015);
    auto move = &field<Unk_PlayerMoveMode>(player, 0x2528);
    if (sub_0472b50(move) != id) {
        sub_04724c0(move, id);
        if (auto target = slot<Process*>(controller(self), 0x78)) {
            auto npc = sub_0095ba0(target);
            auto ch = sub_00ed3e0(target);
            auto name = npc ? slot<const char*>(npc, 0xa80) : ch ? sub_00eeb90(ch) : nullptr;
            auto set = sub_0108c90(name, "carry", suffix);
            field<Unk_AnimOverlays*>(anim580(target), 0x48)->sub_09ee180(set, false);
        }
        sub_09cd8e0(layer, 0x41e9b999, nullptr, -1);
    }
    Unk_Vec4 dir;
    if (sub_04fda40(player, &dir)) slot<void>(controller(self), 0xe0, &dir);
    auto locator = field<BoundFrame>(player, 0xd0).GetLocatorWs();
    Unk_NearbySearchRequest request = {};
    request.m_00 = field<U32>(player, 0x27d4);
    request.m_08 = &locator;
    request.m_28 = 1;
    request.m_10 = sub_07be4e0(pad, 0x42f684d3, false);
    request.m_12 = sub_07be4e0(pad, 0xcace5954, false);
    request.m_11 = sub_07be4e0(pad, 0xf942d520, false);
    request.m_13 = sub_07be4e0(pad, 0x4c92a407, false);
    request.m_14 = true;
    sub_04e8b80(&request);
    sub_054ca70((Unk_PlayerStateBase*)self);
}
