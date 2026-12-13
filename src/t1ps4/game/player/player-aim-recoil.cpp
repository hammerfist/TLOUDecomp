// t1ps4/src/game/player/player-aim-recoil.cpp (TU 535, 0x521c00..0x522eb1, 24 functions).
// Reconstruction by o55-gply-6.  Path from the assert __FILE__ string in 0x522620.
//
// The player's aim recoil: three classes on the 7-slot interface Unk_AimRecoilBase
// (unk/game-player.h).
//   Unk_14bd680 (0x50 bytes, vtable 0x14bd680): a recoil model whose update (0x521c40) samples
//               curves of the current weapon's recoil data (+0x48); out-of-line constructor
//               0x521c10.
//   Unk_14bd710 (0x38 bytes, vtable 0x14bd710): a kickback recoil model whose update
//               (0x522620) prints 'm_curKickback', 'm_totalKickback', ... debug lines.
//   Unk_14bd6c8 (0x90 bytes, vtable 0x14bd6c8, factory 0x522450): holds one of each (+0x08 the
//               kickback model, +0x40 the other), updates both, and answers the queries from the
//               kickback model when g_15f5480 is set, else from the other one.
// Class and member names are placeholders; roles [I].
//
// 0x521c00 (a lone `ret` with no
// caller or table reference) is written as an empty function; its role is UNRESOLVED.
#include <math.h>
#include "unk/player-aim-recoil-update.h"
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // U8, U32
#include "unk/game-player.h"   // Unk_AimRecoilBase, g_15f5480, sub_0522450

void* operator new(size_t size);

class Unk_14bd680 : public Unk_535Recoil
{
public:
    Unk_14bd680();
    virtual void  Update(Character* pPlayer, Unk_Vec2f input);   // 0x521c40
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    float m_08;    // +0x08 [V] Reset: m_10 (+ 0)
    float m_0c;
    float m_10;    // +0x10 [V]
    float m_14;    // +0x14 [V] slot +0x10
    float m_18;    // +0x18 [V] Reset: m_20 (+ 0)
    float m_1c;
    float m_20;    // +0x20 [V]
    float m_24;    // +0x24 [V] slot +0x18
    U32   m_28;    // +0x28 [V] 0x521edd stores a frame counter here
    float m_2c;    // +0x2c [V] Reset: 0
    float m_30;    // +0x30 [V] Reset: 0
    float m_34;    // +0x34 [V]
    float m_38;    // +0x38 [V]
    float m_3c;    // +0x3c [V]
    float m_40;    // +0x40 [V]
    U32   pad_44;
    void* m_48;    // +0x48 [V] recoil data of the current weapon (0x6c4670), set by Update
};                 // sizeof 0x50 [V 0x522450]

class Unk_14bd710 : public Unk_535Recoil
{
public:
    // +0x08..+0x33 cleared as one block (two overlapping 32-byte stores [V 0x522495]).  INFERRED
    // source shape.
    Unk_14bd710() { __builtin_memset(&m_08, 0, 0x2c); }
    virtual void  Update(Character* pPlayer, Unk_Vec2f input);   // 0x522620
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    float m_08;    // +0x08 [V] zeroed by the constructor
    float m_0c;
    float m_10;    // +0x10 [V] slot +0x20
    float m_14;    // +0x14 [V] slot +0x10
    float m_18;
    float m_1c;
    float m_20;    // +0x20 [V] slot +0x28
    float m_24;    // +0x24 [V] slot +0x18
    float m_28;
    float m_2c;
    U32   m_30;
    U32   pad_34;
};                 // sizeof 0x38 [V 0x522450: the other model follows at +0x40]

class Unk_14bd6c8 : public Unk_535Recoil
{
public:
    virtual void  Update(Character* pPlayer, Unk_Vec2f input);
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    // The model that answers the queries.
    Unk_535Recoil* Active() { return g_15f5480 ? (Unk_535Recoil*)&m_kick : &m_curve; }

    Unk_14bd710 m_kick;    // +0x08 [V]
    Unk_14bd680 m_curve;   // +0x40 [V]
};                         // sizeof 0x90 [V 0x522454]

bool g_15f5480;

// @func 0x00521c00
// A lone `ret` at the start of the TU with no caller or table reference.  UNRESOLVED role.
void sub_0521c00()
{
}

// @func 0x00521c10
// +0x08..+0x43 cleared as one block (two overlapping 32-byte stores [V 0x521c2a]), +0x48 NULL.
// INFERRED source shape.
Unk_14bd680::Unk_14bd680() : m_48(NULL)
{
    __builtin_memset(&m_08, 0, 0x3c);
}

// @func 0x00522400
void Unk_14bd680::Reset()
{
    m_2c = 0.0f;
    m_18 = 0.0f + m_20;
    m_30 = 0.0f;
    m_08 = 0.0f + m_10;
}

// @func 0x00522430
float Unk_14bd680::vf_20()
{
    return m_10 + m_30;
}

// @func 0x00522440
float Unk_14bd680::vf_28()
{
    return m_20 + m_2c;
}

// @func 0x00522450
Unk_AimRecoilBase* sub_0522450()
{
    return reinterpret_cast<Unk_AimRecoilBase*>(new Unk_14bd6c8);
}

// @func 0x005224c0
float Unk_14bd680::vf_10()
{
    return m_14;
}

// @func 0x005224d0
float Unk_14bd680::vf_18()
{
    return m_24;
}

// @func 0x005224e0
void Unk_14bd680::vf_30()
{
}

// @func 0x005224f0
// Updates both models; the active one first.
void Unk_14bd6c8::Update(Character* pPlayer, Unk_Vec2f input)
{
    if (g_15f5480) {
        m_kick.Update(pPlayer, input);
        m_curve.Update(pPlayer, input);
    } else {
        m_curve.Update(pPlayer, input);
        m_kick.Update(pPlayer, input);
    }
}

// @func 0x00522560
void Unk_14bd6c8::Reset()
{
    m_kick.Reset();
    m_curve.Reset();
}

// @func 0x00522590
float Unk_14bd6c8::vf_10()
{
    return Active()->vf_10();
}

// @func 0x005225b0
float Unk_14bd6c8::vf_18()
{
    return Active()->vf_18();
}

// @func 0x005225d0
float Unk_14bd6c8::vf_20()
{
    return Active()->vf_20();
}

// @func 0x005225f0
float Unk_14bd6c8::vf_28()
{
    return Active()->vf_28();
}

// @func 0x00522610
void Unk_14bd6c8::vf_30()
{
}

// @func 0x00522e60
void Unk_14bd710::Reset()
{
}

// @func 0x00522e70
float Unk_14bd710::vf_10()
{
    return m_14;
}

// @func 0x00522e80
float Unk_14bd710::vf_18()
{
    return m_24;
}

// @func 0x00522e90
float Unk_14bd710::vf_20()
{
    return m_10;
}

// @func 0x00522ea0
float Unk_14bd710::vf_28()
{
    return m_20;
}

// @func 0x00522eb0
void Unk_14bd710::vf_30()
{
}

namespace {
template<class T> inline T& field(void* ptr, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(ptr) + offset);
}
template<class R> inline R query(void* ptr, size_t index)
{
    auto* fn = field<R (*)(void*)>(field<void*>(ptr, 0), index);
    return fn(ptr);
}
inline float unit(float x)
{
    return x > 0 ? (x < 1 ? x : 1) : 0;
}
inline float sample(void* data, size_t offset)
{
    float lo = field<float>(data, offset);
    float hi = field<float>(data, offset + 4);
    float t = unit(sub_0c6f700());
    return t * hi + (1 - t) * lo;
}
inline int sign(float x) { return x < 0 ? -1 : (x == 0 ? 0 : 1); }
}

// @func 0x00521c40
void Unk_14bd680::Update(Character* pPlayer, Unk_Vec2f)
{
    if (!pPlayer)
        return;
    auto* item = query<ProcessWeaponBase*>(pPlayer, 0x718);
    if (!item)
        return;
    m_48 = const_cast<void*>(item->sub_06c4670());
    if (!m_48)
        return;
    float previousY = vf_28();
    float previousX = vf_20();
    auto& control = field<void*>(pPlayer, 0x1098);
    if (query<U32>(control, 0x98)) {
        query<U32>(control, 0x98);
        float x = 0, y = 0;
        for (U32 i = 0; i < query<U32>(control, 0x98); ++i) {
            auto* data = m_48;
            float dx = 0, dy = 0;
            for (I32 attempt = 0; attempt < 100; ++attempt) {
                dy = sample(data, 4);
                dx = sample(data, 12);
                if (!(dy >= field<float>(data, 0x14) && dy <= field<float>(data, 0x18) &&
                      dx >= field<float>(data, 0x1c) && dx <= field<float>(data, 0x20)))
                    break;
            }
            x += dx;
            y += dy;
        }
        float scale = sub_04b1c80(pPlayer);
        m_34 = scale * y;
        m_38 = scale * x;
        m_20 = m_10 = 0;
        m_28 = field<U32>(sub_0a74fc0(), 0x10);
        m_2c = m_18;
        m_30 = m_08;
        m_3c = m_40 = 0;
    }
    float k = field<float>(m_48, 0x28);
    float oldY = m_34, oldX = m_38;
    float dt = GetProcessDeltaTime();
    m_20 = sub_0bf8320(&m_34, m_20, 0, dt, k, 1 / field<float>(m_48, 0x2c));
    dt = GetProcessDeltaTime();
    m_10 = sub_0bf8320(&m_38, m_10, 0, dt, k, 1 / field<float>(m_48, 0x2c));
    query<void>(control, 0xa0);
    query<void>(control, 0xb8);
    m_18 = m_20 + m_2c;
    m_08 = m_10 + m_30;
    m_24 = m_18 - previousY;
    m_14 = m_08 - previousX;
    if (!field<U8>(m_48, 0) && sign(oldY) != sign(m_34))
        m_18 = m_20 = m_34 = 0;
    if (!field<U8>(m_48, 1) && sign(oldX) != sign(m_38))
        m_08 = m_10 = m_38 = 0;
    if (!g_15f5481 || !m_48)
        return;

    // Debug projection of 100 samples of the camera curve.
    float speed = field<float>(m_48, 8);
    void* camera = sub_0aa82a0(0);
    auto* config = reinterpret_cast<const Unk_CameraConfig*>(g_158a9b0);
    auto* view = sub_028c7d0(0, &config);
    if (!view)
        return;
    float angle = 0;
    for (I32 i = 0; i < 100; ++i) {
        float halfAngle = (angle - m_20) * 0.017453292f * 0.5f;
        __m128 axis = _mm_blend_ps(field<Unk_Vec4>(camera, 0x200).m, _mm_setzero_ps(), 8);
        __m128 q = _mm_blend_ps(_mm_mul_ps(axis, _mm_set1_ps(sinf(halfAngle))),
                                _mm_set1_ps(cosf(halfAngle)), 8);
        q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
        Unk_Vec4 dir = UnkQ_Rotate(q, field<Unk_Vec4>(camera, 0x220).m);
        using Position = Unk_Vec4 (*)(CameraControl*, U32, Unk_Vec4*);
        Unk_Vec4 origin = field<Position>(field<void*>(view, 0), 0x300)(view, 0, &dir);
        Unk_Vec4 pos = _mm_add_ps(origin.m, _mm_mul_ps(dir.m, _mm_set1_ps(20)));
        float x, y;
        sub_0aad640(camera, &x, &y, &pos);
        angle = sub_0bf8320(&speed, angle, 0, 1.0f / 30.0f, field<float>(m_48, 0x28),
                            1 / field<float>(m_48, 0x2c));
    }
}

// @func 0x00522620
void Unk_14bd710::Update(Character* pPlayer, Unk_Vec2f input)
{
    RECON_ASSERT(pPlayer, "pPlayer",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-aim-recoil.cpp",
                 "Update", 0x129);
    if (!field<U8>(pPlayer, 0x245c)) {
        m_24 = m_14 = 0;
        return;
    }
    auto* item = query<void*>(pPlayer, 0x718);
    if (!item || !sub_06c1070(item))
        return;
    void* data = field<void*>(sub_06c1070(item), 0x128);
    if (!data)
        return;
    auto value = [data](size_t offset) { return field<float>(data, offset); };
    float previousX = m_08, previousY = m_18;
    auto& control = field<void*>(pPlayer, 0x1098);
    float elapsed = field<void*>(pPlayer, 0x1088) ? query<float>(control, 0xc0) : 0;
    float ramp = 0;
    if (!(elapsed < value(0x34)))
        ramp = value(0x38) == 0 ? 1 : unit((elapsed - value(0x34)) / value(0x38));
    if (!g_15198f8.sub_00727f0())
        ramp *= 0.5f;
    float horizontal = unit(__builtin_fabsf(input.x) / 0.8f);
    float scale = 1 - horizontal + horizontal * value(0x3c);
    bool added = false;
    for (U32 i = 0; i < query<U32>(control, 0x98); ++i) {
        m_0c += sample(data, 0x18) * ramp;
        m_1c += sample(data, 0x10) * ramp * scale;
        m_2c = 10;
        added = true;
    }
    query<void>(control, 0xa0);
    query<void>(control, 0xb8);
    float duration = value(0x50);
    auto* clock = sub_0a74fc0();
    float rate = value(0x28);
    auto resetAngles = [&]() {
        m_20 = m_10 = m_18 = m_08 = previousX = previousY = 0;
    };
    bool follow = elapsed != 0;
    float targetX = m_0c;
    if (field<U8>(data, 0x4c)) {
        if (!elapsed) {
            m_1c = targetX = m_0c = 0;
            m_2c = value(0x2c);
        }
        if (!added) {
            m_2c += rate * GetProcessDeltaTime();
            float step = m_2c * GetProcessDeltaTime();
            if (m_1c > 0.01) {
                float remaining = m_1c - step;
                m_1c *= (remaining > 0 ? remaining : 0) / m_1c;
            } else {
                m_1c = 0;
                m_2c = value(0x2c);
            }
        }
        if (m_20 > value(0x48)) {
            m_1c = targetX = 0;
            resetAngles();
            m_2c = value(0x2c);
        }
        follow = true;
    } else if (elapsed != 0) {
        if (m_20 != 0 && input.y * m_20 > 0) {
            m_1c = 0;
            resetAngles();
        }
        m_30 = field<U32>(sub_0a74fc0(), 0x10);
    } else if (rate > 0 && field<U8>(data, 0x44)) {
        I32 frames = I32(field<U32>(clock, 0x10) - m_30);
        m_1c = m_0c = 0;
        if ((input.y * m_20 > 0 && m_20 != 0) || m_20 > value(0x48)) {
            resetAngles();
        } else {
            float step = rate * unit((frames / 300.0f) / duration) * GetProcessDeltaTime();
            if (m_20 > 0)
                m_20 = m_20 - step > 0 ? m_20 - step : 0;
            else
                m_20 = m_20 + step < 0 ? m_20 + step : 0;
        }
    }
    if (follow) {
        float weight = unit(value(0x24));
        m_20 += (m_1c - m_20) * weight;
        m_10 += (targetX - m_10) * weight;
    }
    m_18 = m_20;
    m_08 = m_10;
    m_24 = m_18 - previousY;
    m_14 = m_08 - previousX;
    if (field<U8>(pPlayer, 0x245d)) {
        auto print = [](const char* format, float x) {
            sub_0c84610(2);
            sub_0c84640(format, double(x));
        };
        print("elapsed %f\n", elapsed);
        print("rampFactor %f\n", ramp);
        print("m_curKickback %f\n", m_20);
        print("m_totalKickback %f\n", m_1c);
        print("m_kickBackAngle %f\n", m_18);
        print("m_kickBackDelta %f\n", m_24);
        print("m_curHorizKickback %f\n", m_10);
        print("m_totalHorizKickback %f\n", m_0c);
        print("m_horizKickBackAngle %f\n", m_08);
        print("m_horizKickbackDelta %f\n", m_14);
    }
}
