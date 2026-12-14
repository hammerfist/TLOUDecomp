// TU 389, 0x370df0..0x373ebd, 33 functions. No source path string.
// INFERRED: multiplayer menu preview from tracker selection and menu host input.
// Reconstructed by menu10. Offsets below follow the accesses on g_15965c0.

#include "unk/game-menu.h"
#include "unk/game-net.h"
#include "unk/menu-host.h"
#include "unk/startup.h"
#include "unk/camera.h"
#include "unk/ndlib-io.h"
#include "unk/memory.h"
#include <stdlib.h>
#include "unk/game-player.h"
#include "unk/game-weapon.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"
#include "unk/ndphys.h"
#include "unk/level.h"
#include <math.h>
#include "unk/state-script.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"

Locator sub_0371820(void*);
void sub_0372650(void*);
void sub_0372e20(void*);

namespace {
template<class T> T& field(void* p, ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}

Unk_ProcessHandle& handle(void* p, int offset)
{
    return field<Unk_ProcessHandle>(p, offset);
}

Process* resolve(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

bool valid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess &&
           h.m_pRec->m_pProcess->field_8c == h.m_id;
}

void killHandle(const Unk_ProcessHandle& h)
{
    sub_0a7f5c0(h.m_pRec, h.m_id);
}

void invoke(void* p, int offset)
{
    Unk_NetVSlot<void (*)(void*)>(p, offset)(p);
}

void customRecord(void* dst)
{
    U8 record[40];
    U32 index = sub_03e9f30(g_15d38c0);
    sub_03e8200(record, g_15d38c0, index, field<U32>(g_15d38c0, 0x2304));
    __builtin_memcpy(dst, record, 40);
}

struct Quad { float x, y, z, w; };

void clearSlots(void* p)
{
    for (int i = 0; i < 3; ++i) {
        killHandle(handle(p, 0x1588 + i*16));
        field<U8>(p, 0x1580 + i) = 0;
    }
}

void updateAxes(void* p)
{
    float dt = field<float>(g_156a480, 0x138);
    I32 port = field<I32>(g_158d680, 0x2890);
    auto& pad = field<Unk_Joypad>(g_156a480, 0x830 + ptrdiff_t(port)*0x310);
    Unk_JoypadVec2 v;
    sub_0a457c0(&pad, &v, 1, 0.5f, 1.f);
    if (__builtin_fabsf(v.x) > 0.7 && __builtin_fabsf(v.y) < 0.4)
        v.y = 0;
    if (__builtin_fabsf(v.x) < 0.4 && __builtin_fabsf(v.y) > 0.7)
        v.x = 0;
    field<float>(p, 0x15e8) += dt*v.x*1.5f;
    field<float>(p, 0x15ec) += dt*v.y*1.5f;
}

__m128 cycle(__m128 v) { return _mm_permute_ps(v, 9); }

__m128 rotate(__m128 q, __m128 v)
{
    __m128 d = q*cycle(v) - cycle(q)*v;
    __m128 a = UnkV_Splat3(q)*cycle(d) + cycle(q*cycle(cycle(d)) - cycle(q*d));
    return (a+a) + v;
}

__m128 compose(__m128 q, __m128 r)
{
    __m128 neg = _mm_setzero_ps() - q;
    __m128 x = _mm_shuffle_ps(q, neg, 0x1b);
    __m128 y = _mm_permute_ps(_mm_blend_ps(neg, q, 9), 0x4e);
    __m128 z = _mm_permute_ps(_mm_blend_ps(neg, q, 10), 0xb1);
    __m128 base = UnkV_Splat3(r)*q + _mm_setzero_ps();
    return UnkV_Splat2(r)*z + (UnkV_Splat1(r)*y + (base + UnkV_Splat0(r)*x));
}

__m128 forwardOffset(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 d = _mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y, _mm_setzero_ps()-(x*x+y*y)), y*z-w*x);
    return (d+d) + _mm_setr_ps(0,0,1,0);
}

void storeHandle(Unk_ProcessHandle& dst, Unk_ProcessHandle src)
{
    dst.m_pRec = src.m_pRec;
    dst.m_id = src.m_id;
}

Locator clothLocator(void* p, float y)
{
    auto r = sub_0cd1360(0, y, 0, 0);
    auto& base = field<Locator>(p, 0x14e0);
    auto q = base.m_rot.m;
    return Locator(rotate(q, _mm_setr_ps(-0.7f,0,-2,0)) + base.m_pos.m, compose(q, r.m));
}
}

// @func 0x00370eb0
void sub_0370eb0(void* p)
{
    U8* flags = &field<U8>(p, 0x1580);
    U8* records = &field<U8>(p, 0x1508);
    if (g_151f734[0xcc]) {
        for (int i = 0; i < 3; ++i) {
            flags[i] = 1;
            customRecord(records + 40*i);
        }
        return;
    }
    if (!GetMeNetPlayerTracker(g_15d5d40, 0))
        return;
    flags[0] = flags[1] = flags[2] = 0;
    if (!sub_03ee2b0(g_15d5d40))
        return;
    U32 team = field<U32>(GetMeNetPlayerTracker(g_15d5d40, 0), 0x214);
    int seed = rand();
    int start = seed % I32(sub_03ee2b0(g_15d5d40));
    int n = 0;
    for (int i = start; i < start + 4 && n < 3; ++i) {
        auto* t = sub_03ec900(g_15d5d40, i > 3 ? i - 4 : i);
        if (Unk_NetVSlot<bool (*)(void*, int)>(t, 0x20)(t, 0) &&
            field<U32>(t, 0x214) == team && t != GetMeNetPlayerTracker(g_15d5d40, 0)) {
            flags[n] = 1;
            __builtin_memcpy(records + 40*n, sub_0383e90(t), 40);
            ++n;
        }
    }
}

// @func 0x00371250
Unk_ProcessHandle sub_0371250(void* owner, const void* src, U32 a, U32 b, U32 c)
{
    Unk_SpawnInfo_14ed1f0 info(0xf2c86c22, g_1769bb0.field_c8);
    info.field_20 = owner;
    info.field_60 = 0x6328516f;
    info.field_58 = nullptr;
    info.field_70 = 0;
    alignas(32) U8 data[60] = {};
    __builtin_memcpy(data, src, 40);
    field<U32>(data, 40) = a;
    field<U32>(data, 44) = b;
    data[48] = 3;
    field<U32>(data, 52) = c;
    info.field_28 = data;
    if (Process* obj = sub_0a80bb0(&info, nullptr))
        return {obj->m_pHandle, obj->field_8c, 0};
    return {};
}

// @func 0x00371370
void sub_0371370() {} // Single ret, UNRESOLVED: signature.

// @func 0x00371420
void sub_0371420(void* p)
{
    field<U32>(p, 0x15e4) = 0;
}

// @func 0x00371430
void sub_0371430(void* p)
{
    U8 saved = field<U8>(p, 0x15f4);
    sub_0371600(p);
    field<U8>(p, 0x15f4) = saved;
    if (valid(handle(p, 0x14d0)) || !field<U32>(p, 0x15e4))
        return;
    auto* def = sub_06be9d0(field<U32>(p, 0x15e4));
    auto* mgr = g_1524a70.field_48;
    const char* name = *reinterpret_cast<const char* const*>((const U8*)def + 0x20);
    if (!sub_07a0260(mgr, StringToStringId(name, true)))
        return;
    field<float>(p, 0x15e8) = 1.57079637f;
    field<float>(p, 0x15ec) = 0;
    Unk_WeaponSpawnData data;
    data.m_00 = data.m_20 = data.m_90 = {};
    data.m_10 = data.m_30 = {0,0,0,1};
    data.m_40 = data.m_48 = data.m_50 = data.m_58 = 0;
    data.m_5c = 0x19d64d2a;
    data.m_60 = data.m_64 = 0;
    data.m_65 = g_115ae20;
    data.m_68 = data.m_70 = data.m_74 = 0;
    data.m_78 = field<U32>(p, 0x15e4);
    data.m_7c = -1;
    data.m_80 = data.m_88 = data.m_8c = data.m_a0 = 0;
    data.m_a2 = 0xff;
    data.m_a4[0] = data.m_a4[1] = ~0u;
    data.m_a4[2] = data.m_a4[3] = data.m_b4 = 0;
    auto loc = sub_0371820(p);
    __builtin_memcpy(&data, &loc, 32);
    Process* model = sub_06be8f0(&data);
    storeHandle(handle(p, 0x14d0), {model ? model->m_pHandle : nullptr, model ? model->field_8c : 0, 0});
}

// @func 0x00371600
void sub_0371600(void* p)
{
    if (!field<U8>(p, 0x15f4))
        sub_0bc78a0(1.f, 1.f);
    field<U8>(p, 0x15f4) = 1;
    if (Process* obj = resolve(handle(p, 0x14a0)))
        invoke(field<void*>(obj, 0x1188), 0x40);
    for (int i = 0; i < 3; ++i)
        if (Process* obj = resolve(handle(p, 0x1588 + i*16)))
            sub_03adcd0(obj);
}

// @func 0x00371820
Locator sub_0371820(void* p)
{
    __m128 pivot = _mm_setzero_ps();
    if (Process* obj = resolve(handle(p, 0x14d0))) {
        float* bounds = field<float*>(sub_07dea90(obj), 0xf0);
        pivot -= (_mm_loadu_ps(bounds) + _mm_loadu_ps(bounds+4))*_mm_set1_ps(0.5f);
    }
    auto r = sub_0cd1360(0, field<float>(p, 0x15e8), field<float>(p, 0x15ec), 5);
    auto& base = field<Locator>(p, 0x14e0);
    __m128 q = base.m_rot.m;
    __m128 pos = rotate(q, _mm_setr_ps(0.3f,1.35f,0.8f,1.35f)) + base.m_pos.m;
    __m128 rot = compose(q, r.m);
    pos += rotate(rot, pivot);
    if (field<U8>(p, 0x1580))
        pos += forwardOffset(q);
    return Locator(pos, rot);
}

// @func 0x00371ac0
void sub_0371ac0(void* p)
{
    resolve(handle(p, 0x14a0)); // Access hooks execute even though the result is discarded.
    for (int i = 0; i < 3; ++i)
        if (Process* obj = resolve(handle(p, 0x1588 + i*16)))
            sub_03addf0(obj, (sub_0c6f700() + 2.f) * (i + 1));
    killHandle(handle(p, 0x14d0));
}

// @func 0x00371cf0
void sub_0371cf0(void* p)
{
    if (!Unk_NetIsNetGame() || field<U32>(g_15d5d40, 0x57a8) == 3 || !sub_0314600(g_158d680))
        return;
    auto& base = field<Locator>(p, 0x14e0);
    base = Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    auto* mgr = g_1524a70.field_48;
    U32 id = StringToStringId((const char*)g_15d5d40 + 0x6640, true); // GOT 0x1512d90
    if (Level* level = sub_079f680(mgr, id))
        if (sub_079bb70(level))
            if (auto* spawner = sub_079d520(level, 0xfbef8374))
                base = sub_0795d20(spawner);
    field<float>(p, 0x1500) = 0;
    auto current = field<Quad>(p, 0x1488);
    float s = sinf(0), c = cosf(0);
    Unk_Vec4 dir(_mm_setr_ps(s, 0, -c, 0));
    auto* manager = GetPtr(0);
    if (!manager)
        return;
    float t = current.y > 0 ? current.y : 0;
    t = t < 1 ? t : 1;
    float x = ((1-t)*-0.2f + t*-1.6f)*current.x + 0.f;
    float y = float(double(current.z) + 0.9);
    float z = 8*t + (1-t);
    auto r = sub_0c6e0b0(dir);
    auto q = base.m_rot.m;
    Locator cam(rotate(q, _mm_setr_ps(x,y,z,y)) + base.m_pos.m, compose(q, r.m));
    if (field<U8>(p, 0x1580))
        cam.m_pos.m += forwardOffset(q);
    if (auto* ctrl = sub_074dd20(manager, &g_162d1a0)) {
        static_cast<CameraControlFixed*>(ctrl)->sub_073c860(cam, 65, 1, -1);
    } else {
        Unk_CameraStartInfo start;
        start.m_loc = cam;
        start.field_50 = true;
        start.m_kind = 0x50000000;
        start.m_fov = 65;
        start.field_10 = 1;
        Unk_CameraBlend blend;
        blend.m_curve = 2;
        sub_074e7d0(sub_0748060(0), &g_162d1a0, 0x41d1d900, &blend, &start);
        void* config = &g_162d1a0;
        U64 params = 0;
        sub_028c780(0, &config, 0, &params, nullptr);
    }
    if (Process* obj = resolve(handle(p, 0x14a0))) {
        float a = field<float>(p, 0x1494)*0.017453292f*0.5f;
        s = sinf(a);
        c = cosf(a);
        q = base.m_rot.m;
        Locator loc(rotate(q, _mm_setr_ps(0,0,-0.f,0)) + base.m_pos.m, compose(q, _mm_setr_ps(0,s,0,c)));
        if (field<U8>(p, 0x1580))
            loc.m_pos.m += forwardOffset(q);
        BoundFrame frame(loc, Unk_Binding());
        sub_09ce410(sub_09fad80(sub_07dcc00(obj)), frame, nullptr);
    }
    if (!valid(handle(p, 0x14c0)) && sub_07a0260(g_1524a70.field_48, 0x363ee0df) &&
        !sub_08e4250() && field<U32>(p, 0) == 2) {
        sub_0372650(p);
    } else if (Process* cloth = resolve(handle(p, 0x14c0))) {
        static_cast<NdGameObject*>(cloth)->sub_07cdd90(clothLocator(p, -0.f));
    }
    if (Process* model = resolve(handle(p, 0x14d0)))
        static_cast<NdGameObject*>(model)->sub_07cdd90(sub_0371820(p));
}

// @func 0x00372650
void sub_0372650(void* p)
{
    if (g_151f734[0xc8] || g_17152a8)
        return;
    Locator loc = clothLocator(p, 0);
    Unk_SpawnInfo_14ed1f0 info(0xb95beddb, g_1769bb0.field_c8);
    info.field_60 = 0x363ee0df;
    info.field_20 = &loc;
    info.field_30 = const_cast<char*>("loading-cloth");
    auto* created = sub_0a80bb0(&info, nullptr);
    auto& h = handle(p, 0x14c0);
    storeHandle(h, {created ? created->m_pHandle : nullptr, created ? created->field_8c : 0, 0});
    Process* obj = resolve(h);
    Unk_SsAnimateParams params;
    params.m_animId = 0x73fd4b71;
    params.m_speed = 1;
    // Original passes the resolved pointer to the accessor even if spawn failed.
    if (auto* entry = sub_09f99e0(sub_07dcc00(obj), params.m_animId))
        params.m_startPhase = sub_09d88f0(entry, params.m_animId, 0);
    auto* rec = obj ? obj->m_pHandle : nullptr;
    U32 id = obj ? obj->field_8c : 0;
    Unk_BoxedValue out, args[4];
    args[0].m_type = 15;
    sub_0becb40(reinterpret_cast<void**>(&args[0].m_value), &params);
    for (int i = 1; i < 4; ++i) {
        args[i].m_type = 0;
        args[i].m_value = 0;
    }
    sub_0a71ca0(&out, rec, id, 0x09a3f435, rec, id, args, args+1, args+2, args+3);
}

// @func 0x003729b0
void sub_03729b0(void* p)
{
    field<U32>(p, 0) = field<U32>(p, 4) = 0;
    field<float>(p, 0x1470) = 1.f;
    field<Quad>(p, 0x10) = {1, 0, 0, 0};
    field<Quad>(p, 0x20) = {0, 1, 0, 0};
    field<Quad>(p, 0x30) = {0, 0, 1, 0};
    field<Quad>(p, 0x40) = {0, 0, 0, 1};
    field<float>(p, 0x1500) = 1.f;
    field<Quad>(p, 0x1478) = {0.5f, 0, 0.1f, 0};
    field<Quad>(p, 0x1488) = {0.5f, 0, 0.1f, 0};
    __builtin_memset(&field<U8>(p, 0x1580), 0, 3);
    field<U32>(p, 0x15e4) = 0;
    field<float>(p, 0x15e8) = 1.57079637f;
    field<float>(p, 0x15ec) = field<float>(p, 0x15f0) = 0;
}

// @func 0x00372a70
void sub_0372a70() {} // Single ret, UNRESOLVED: signature.

// @func 0x00372a80
void sub_0372a80(void* p)
{
    if (g_17152a8 || sub_08e4250())
        return;
    if (valid(handle(p, 0x14a0)))
        sub_0372e20(p);
    auto& base = field<Locator>(p, 0x14e0);
    if (sub_07a0730(g_1524a70.field_48, 0xfbef8374))
        base = sub_0795d20(sub_07a0730(g_1524a70.field_48, 0xfbef8374));
    else
        base = Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    U8 record[40];
    customRecord(record);
    if (!sub_03e8d90(g_15d38c0, record))
        return;
    float halfAngle = field<float>(p, 0x1494)*0.017453292f*0.5f;
    float s = sinf(halfAngle), c = cosf(halfAngle);
    __m128 q = base.m_rot.m;
    __m128 pos = rotate(q, _mm_setr_ps(0,0,-0.f,0)) + base.m_pos.m;
    Locator loc(pos, compose(q, _mm_setr_ps(0,s,0,c)));
    if (field<U8>(p, 0x1580))
        loc.m_pos.m += forwardOffset(q);
    U32 id = sub_0c6f800() ? 0x38e16284 : 0x1e95ce4f;
    auto h = sub_04abe20(&loc, record, id, 0xaa1ea4f0, 0);
    storeHandle(handle(p, 0x14a0), h);
    sub_03e9e90(g_15d38c0, resolve(h));
    sub_0a750c0(&field<I32>(p, 0x15e0), sub_0c6f700()+2);
    if (field<U8>(p, 0x15f4))
        sub_0371600(p);
    else
        sub_0bc78a0(field<float>(p, 0x15f0), 1);
}

// @func 0x00372e20
void sub_0372e20(void* p)
{
    for (int i = 0; i < 3; ++i)
        killHandle(handle(p, 0x1588 + i*16));
    auto h = handle(p, 0x14a0);
    if (valid(h)) {
        killHandle(h);
        if (!sub_0314600(g_158d680))
            sub_074ec90(sub_0748060(0), {});
        field<float>(p, 0x1500) = 1.f;
    }
    killHandle(handle(p, 0x14d0));
}

// @func 0x00372ee0
void sub_0372ee0(void* p)
{
    auto h = handle(p, 0x14c0);
    if (valid(h)) {
        killHandle(h);
        sub_074ec90(sub_0748060(0), {});
    }
}

// @func 0x00372f40
void sub_0372f40(void* p, U32 value)
{
    auto h = handle(p, 0x14a0);
    Unk_BoxedValue out, args[4];
    args[0].m_type = 3;
    __builtin_memcpy(&args[0].m_value, &value, 4);
    for (int i = 1; i < 4; ++i) {
        args[i].m_type = 0;
        args[i].m_value = 0;
    }
    sub_0a71ca0(&out, nullptr, 0, 0xeadb6903, h.m_pRec, h.m_id,
                args, args+1, args+2, args+3);
}

// @func 0x00372fd0
void sub_0372fd0(void* p)
{
    field<U32>(p, 0) = 2;
    sub_03e9550(g_15d38c0);
}

// @func 0x00372ff0
void sub_0372ff0(void* p, U32 a)
{
    Unk_CameraBlend blend;
    blend.m_curve = 2;
    sub_074ec40(sub_0748060(0), 0x41d1d900, blend);
    clearSlots(p);
    field<U32>(p, 0) = 4;
    if (U8(a))
        sub_0372e20(p);
}

// @func 0x00373090
void sub_0373090(void* p)
{
    clearSlots(p);
}

// @func 0x003730f0
void sub_03730f0(void* p, float value)
{
    if (field<float>(p, 0x15f0) != value) {
        field<float>(p, 0x15f0) = value;
        if (!field<U8>(p, 0x15f4))
            sub_0bc78a0(value, 0.2f);
    }
}

// @func 0x00373120
void sub_0373120(void* p)
{
    if (Process* obj = resolve(handle(p, 0x14a0))) {
        invoke(field<void*>(obj, 0x1188), 0x38);
        if (field<U8>(p, 0x15f4))
            sub_0bc78a0(field<float>(p, 0x15f0), 1.f);
    }
    if (field<U8>(p, 0x15f4))
        field<U8>(p, 0x15f4) = 0;
}

// @func 0x003731f0
void sub_03731f0(void* p)
{
    if (!field<U8>(p, 0x15f4))
        sub_0371600(p);
}

// @func 0x00373200
bool sub_0373200(void* p)
{
    return field<bool>(p, 0x15f4);
}

// @func 0x00373210
void sub_0373210(void* p)
{
    if (!Unk_NetIsNetGame())
        return;
    sub_0371cf0(p);
    Process* obj = resolve(handle(p, 0x14a0));
    if (obj) {
        auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(obj), 0x48);
        overlays->sub_09ee180(sub_04b0050("move-menu"), false);
        g_15f5110[0x179] = g_15f5110[0x17a] = 0;
    }
    float dt = field<float>(g_156a480, 0x138);
    if (Process* cloth = resolve(handle(p, 0x14c0))) {
        if (auto* entry = sub_09f99e0(sub_07dcc00(cloth), 0x73fd4b71)) {
            float phase = sub_09d88f0(entry, 0x73fd4b71, 0);
            auto* layer = sub_09f9d20(sub_07dcc00(cloth), 0x7339d08c);
            sub_09e01f0(sub_09b5ef0(layer), phase, false);
        }
    }
    if (g_151f734[0xcc]) {
        if (field<U64>(g_156a480, 0x910) & 0x8000) {
            sub_0372ff0(p, 1);
            sub_0370eb0(p);
        }
        if (field<U64>(g_156a480, 0x910) & 0x4000) {
            sub_0372ff0(p, 1);
            __builtin_memset(&field<U8>(p, 0x1580), 0, 3);
        }
    }
    auto& request = field<U32>(p, 0);
    auto& state = field<U32>(p, 4);
    if (g_1520720->vtbl->slot_38(g_1520720) && state - 1 <= 1)
        state = 3;
    switch (state) {
    case 0:
        if (request == 4)
            state = 4;
        else if (request == 2)
            state = 1;
        break;
    case 1:
        if (sub_03e8f30(g_15d38c0)) {
            if (request != 2) {
                state = 0;
                break;
            }
            sub_0372a80(p);
            state = 2;
            float c = cosf(3.14159274f);
            float s = sinf(3.14159274f);
            field<Quad>(p, 0x10) = {c, 0, -s, 0};
            field<Quad>(p, 0x20) = {0, 1, 0, 0};
            field<Quad>(p, 0x30) = {s, 0, c, 0};
            field<Quad>(p, 0x40) = {0, 0, 0, 1};
            field<U64>(p, 0x50) = 0;
            field<float>(p, 0x1470) = 1;
            field<U32>(p, 0x1474) = field<U32>(g_156a480, 0x130);
            Unk_SpawnInfo_14d83b8 info(0xecccd00c, 0);
            sub_0a80bb0(&info, nullptr);
        }
        break;
    case 2: {
        if (!obj && request == 2)
            sub_0372a80(p);
        float fade = dt*-2 + field<float>(p, 0x1470);
        field<float>(p, 0x1470) = fade < 0 ? 0 : fade;
        if (request == 4) {
            state = 3;
            if (obj)
                invoke(field<void*>(obj, 0x1188), 0x40);
        }
        break;
    }
    case 3: {
        void* control = obj ? field<void*>(obj, 0x1188) : nullptr;
        if (!obj || !Unk_NetVSlot<bool (*)(void*)>(control, 0x68)(control))
            state = 4;
        break;
    }
    case 4:
        sub_0372e20(p);
        request = 0;
        break;
    }

    if (field<float>(p, 0x148c) > 10)
        field<Quad>(p, 0x1488) = field<Quad>(p, 0x1478);
    for (int i = 0; i < 3; ++i) {
        float& cur = field<float>(p, 0x1488 + 4*i);
        float delta = field<float>(p, 0x1478 + 4*i) - cur;
        float step = GetProcessDeltaTime()*10;
        cur += step*delta;
    }
    float& yaw = field<float>(p, 0x1494);
    float target = field<float>(p, 0x1484);
    float diff = target - yaw;
    float adjusted;
    if (diff >= 180)
        adjusted = target + (360 - diff);
    else
        adjusted = target - (diff <= -180 ? diff + 360 : diff);
    float delta = target - adjusted;
    float step = GetProcessDeltaTime()*10;
    yaw += step*delta;
    float angle = fmodf(yaw, 360);
    if (angle < -180)
        angle += 360;
    else if (angle > 180)
        angle -= 360;
    yaw = angle;
}

// @func 0x00373940
bool sub_0373940(void* p)
{
    return field<U32>(p, 4) != 0;
}

// @func 0x00373950
bool sub_0373950(void* p)
{
    return field<U32>(p, 4) == 1;
}

// @func 0x00373960
void sub_0373960(void* p)
{
    if (g_1520720->vtbl->slot_38(g_1520720) && field<U32>(p, 4) - 1 <= 1)
        field<U32>(p, 4) = 3;
}

// @func 0x003739a0
void sub_03739a0(void* p, U32 mode)
{
    field<U32>(p, 0x1498) = mode;
    auto& target = field<Quad>(p, 0x1478);
    target.w = -10;
    target.x = 0.8f;
    switch (I32(mode)) {
    case -4: case -2:
        target.y = mode == U32(-4) ? 0.1f : 0.15f;
        target.z = mode == U32(-4) ? 0.37f : 0.3f;
        updateAxes(p);
        sub_0371430(p);
        return;
    case -6: case 2: case 3: case 4:
        target.y = mode == U32(-6) ? 0.2f : 0.075f;
        target.z = mode == U32(-6) ? 0.4f : 0.65f;
        sub_0371ac0(p);
        sub_0373120(p);
        return;
    case -3:
        target.y = 0.1f;
        target.z = 0.6f;
        break;
    case -8: case -7: case -5: case -1: case 0: case 1:
        target.y = 0.2f;
        target.z = 0.4f;
        break;
    }
    sub_0371ac0(p);
    if (!field<U8>(p, 0x15f4))
        sub_0371600(p);
}

// @func 0x00373b90
void sub_0373b90(void* p)
{
    updateAxes(p);
}

// @func 0x00373cb0
Process* sub_0373cb0(void* p)
{
    return resolve(handle(p, 0x14a0));
}

// @func 0x00373d40
void sub_0373d40()
{
    g_15965b8 = 0;
    U8* p = g_15965c0;
    sub_0a607a0(p + 0x138);
    for (int off = 0x11a0; off <= 0x1430; off += 0x290) {
        field<U32>(p, off) = 0x7f7fffff;
        field<U32>(p, off + 4) = 0;
        p[off + 32] = p[off + 33] = p[off + 35] = p[off + 36] = p[off + 38] = 0;
        p[off + 37] = 1;
        field<Quad>(p, off + 40) = {-1, -1, 1, 1};
        field<Quad>(p, off + 16) = {1, 1, 0, 0};
    }
    field<U32>(p, 0x1474) = 0;
    for (int i = 0; i < 7; ++i) {
        auto& h = handle(p, i < 4 ? 0x14a0 + i*16 : 0x1588 + (i-4)*16);
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    field<U32>(p, 0x15e0) = 0;
}

// Original path absent. game/menu from string-content
// TU 389, 0x0370df0..0x0373ebd, 2 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.


// @func 0x00370df0
void sub_0370df0(void* preview) {
    if (auto character=resolve(handle(preview,0x14a0))) {
        void* component=field<void*>(character,0x1088);
        auto apply=Unk_NetVSlot<void (*)(void*,Process*,const void*)>(component,0x38);
        apply(component,character,sub_06bedd0(0xa8870a8b));
    }
}

// @func 0x00371380
void sub_0371380(void* preview,void*,bool enabled) {
    if (auto object=resolve(handle(preview,0x14d0))) {
        sub_06c2310(object,enabled);
        sub_067d220(object);
    }
}
