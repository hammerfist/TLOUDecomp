// TU 860, 0x84ade0 to 0x84b973, 21 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-860.h"
#include "unk/simd-vec.h"

// [V 0x84b1bc] reached through its GOT slot 0x1512c38 (add rdi, [slot]): external linkage.
Bank g_1677da0[2];
static Observer g_16786a0;

// @func 0x0084ade0
void sub_084ade0(Channel* c, const Wave* wave)
{
    c->wave = wave;
    c->active = wave != nullptr;
    c->time = 0.f;
}

// @func 0x0084ae00
void sub_084ae00(Slot* slot, const Settings* s)
{
    if (s) {
        const Wave* first = s->first;   // [V 0x84ae2d] loaded once, reused for channel 1
        sub_084ade0(&slot->channel[0], first);
        if (s->separate)
            sub_084ade0(&slot->channel[1], s->second);
        else
            sub_084ade0(&slot->channel[1], first);
        slot->settings = s;
        slot->active = true;
    }
}

// @func 0x0084ae50
void sub_084ae50(I32 pad, U32 fallback, U32 key)
{
    if (!g_1520750)
        return;
    Bank* bank = &g_1677da0[pad];
    for (Slot& slot : bank->slots)
        if (slot.active && slot.key)
            slot.active = false;
    auto* map = (const Unk_DcMap*)LookupPointer(0xdb0aa27b);
    I32 index = sub_0bc48a0(map, key);
    if (index == -1)
        index = sub_0bc48a0(map, fallback);
    if (index != -1) {
        auto entries = *(const Settings* const* const*)((const U8*)map + 0x10);
        sub_084b1d0(bank, entries[index], false, fallback, 1.f, -1.f);
    }
}

// @func 0x0084af20
void sub_084af20(I32 pad, float delta)
{
    Motors value;
    sub_084aff0(&g_1677da0[pad], &value, delta);
    if (GetProcessDeltaTime() <= 0.f)
        value = {};
    else if (g_1524a70[0][0x31b9])
        value = *(Motors*)(g_1524a70[0] + 0x31bc);
    sub_0a4d110(pad, value.left, value.right);
}

// @func 0x0084afb0
void sub_084afb0(I32 pad, void* input, Motors* out, float delta)
{
    if (input == g_1524a70[3] + 0x830 + (I64)pad*0x310)
        sub_084aff0(&g_1677da0[pad], out, delta);
}

// @func 0x0084aff0
void sub_084aff0(Bank* bank, Motors* out, float delta)
{
    *out = {};
    for (Slot& slot : bank->slots) {
        if (!slot.active)
            continue;
        float step = delta / slot.scale;
        slot.elapsed += step;
        if (slot.elapsed > slot.delay) {
            slot.value.left = sub_084b610(&slot.channel[0], step) * slot.scale;
            slot.value.right = sub_084b610(&slot.channel[1], step) * slot.scale;
        } else {
            slot.value = {};
        }
        slot.active = slot.channel[0].active || slot.channel[1].active;
        if (slot.duration > 0.f && slot.elapsed > slot.duration)
            slot.active = false;
        // [V 0x84b0d7] unconditional stores of the maximum (vmaxss)
        out->left = slot.value.left > out->left ? slot.value.left : out->left;
        out->right = slot.value.right > out->right ? slot.value.right : out->right;
    }
}

// @func 0x0084b110
void sub_084b110(I32 pad, U32 id, bool flag, float scale, float delay)
{
    if (!g_1520750)
        return;
    auto* s = (Settings*)LookupPointerOrDefault(id, nullptr);
    if (s)
        sub_084b1d0(&g_1677da0[pad], s, flag, 0, scale, delay);
    else
        sub_0bedd70("Unknown rumble settings: %s\n", "");
}

// @func 0x0084b1a0
void sub_084b1a0(I32 pad, const void* s, int flag, float scale, float delay)
{
    if (g_1520750)
        sub_084b1d0(&g_1677da0[pad], (const Settings*)s, U8(flag), 0, scale, delay);
}

// @func 0x0084b1d0
void sub_084b1d0(Bank* bank, const Settings* s, U8 flag, U32 key, float scale, float delay)
{
    for (Slot& slot : bank->slots) {
        if (slot.active)
            continue;
        sub_084ae00(&slot, s);
        slot.scale = scale;
        slot.elapsed = 0.f;
        slot.delay = delay;
        slot.duration = -1.f;
        slot.flag = flag;
        slot.key = key;
        return;
    }
}

static inline void stopSettings(I32 pad, const void* s)
{
    if (s)
        for (Slot& slot : g_1677da0[pad].slots)
            if (slot.active && slot.settings == s)
                slot.active = false;
}

// @func 0x0084b350
void sub_084b350(I32 pad, U32 id)
{
    if (LookupPointerOrDefault(id, nullptr))
        stopSettings(pad, LookupPointer(id));
}

// @func 0x0084b3c0
void sub_084b3c0(I32 pad, const void* s)
{
    stopSettings(pad, s);
}

// @func 0x0084b400
void sub_084b400()
{
    for (Bank& bank : g_1677da0)
        for (Slot& slot : bank.slots)
            if (slot.active && slot.flag)
                slot.active = false;
}

// @func 0x0084b460
void sub_084b460()
{
    for (Bank& bank : g_1677da0)
        for (Slot& slot : bank.slots)
            if (slot.active && slot.key)
                slot.active = false;
}

// @func 0x0084b4c0
void sub_084b4c0()
{
    for (Bank& bank : g_1677da0)
        sub_084b4f0(&bank);
}

// @func 0x0084b4f0
void sub_084b4f0(Bank* bank)
{
    for (Slot& slot : bank->slots)
        if (slot.active)
            slot.active = false;
}
// Observer non-deleting destructor is just ret.

// @func 0x0084b5f0
void sub_084b5f0(void*) {}

// @func 0x0084b600
void sub_084b600()
{
    sub_0bba720((Unk_ScriptObserver*)&g_16786a0);
}

static float clamp(float x) { return x > 0.f ? (x < 1.f ? x : 1.f) : 0.f; }

// @func 0x0084b610
float sub_084b610(Channel* c, float delta)
{
    if (!c->active || !c->wave)
        return 0.f;
    const Wave* w = c->wave;
    float phase = c->time / w->period;
    auto v = _mm_set_ss(phase);
    phase -= _mm_cvtss_f32(_mm_round_ss(v, v, 9));
    float sample;
    switch (w->shape) {
    case 1: sample = phase < w->peak ? 1.f : 0.f; break;
    case 2: sample = sub_0c6f700(); break;
    case 3: sample = sub_1085fb0(phase * 3.14159265f, 0, 0); break;
    default:
        sample = phase < w->peak ? phase / w->peak : 1.f - clamp((phase - w->peak) / (1.f - w->peak));
        break;
    }
    w = c->wave;
    float value = clamp(sample) * w->gain;
    c->time += delta;
    if (w->duration < 0.f)
        c->active = true;
    else if (c->time > w->duration)
        c->active = false;
    return value;
}

// @func 0x0084b720
void sub_084b720(void* p) { ::operator delete(p); }

template<class T> static void relocate(const T*& p, I64 offset, U64 lo, U64 hi)
{
    if (p && U64(p) >= lo && U64(p) < hi)
        p = (const T*)(U64(p) + offset);
}

// @func 0x0084b730
void sub_084b730(void*, void*, void*, I64 offset, U64 lo, U64 hi)
{
    for (Bank& bank : g_1677da0)
        for (Slot& slot : bank.slots)
            if (slot.active) {
                relocate(slot.settings, offset, lo, hi);
                for (Channel& c : slot.channel)
                    relocate(c.wave, offset, lo, hi);
            }
}

// @func 0x0084b830
void sub_084b830()
{
    for (Bank& bank : g_1677da0)
        for (Slot& slot : bank.slots) {
            for (Channel& c : slot.channel)
                sub_084ade0(&c, nullptr);
            slot.scale = 1.f;
            slot.active = false;
            slot.flag = 0;
            slot.key = 0;
            slot.duration = slot.delay = -1.f;
        }
    g_16786a0.vptr = g_14e44c0 + 16;
    __builtin_memset(g_16786a0.links, 0, 20);
    g_16786a0.name = "";
    g_16786a0.flags = 0;
}
