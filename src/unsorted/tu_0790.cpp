// tu_0790.cpp
//
// TU 790 (no source path in the image), 57 functions, 0x007b2170 .. 0x007b301a.
//
// What it is: a hit-point controller.  Unk_HealthIface (header unk/game-object.h, vtable
// vt_14dc680: destructor + 51 pure virtual slots) and its one implementation
// Unk_HealthCtrl (vtable vt_14dc838, 0xb0 bytes), created by sub_07b21b0 for Character
// (Character +0x3e8) and by 0x467a80.  Health is split into "lives" (+0x08 spare lives
// of +0x3c points each), regenerates after a delay, and has a mode with the names
// "invalid", "mortal", "cannot-die", "invincible" (string table 0x14dc9f0, [V]).
// All type and member names are placeholders; roles [I].
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/startup.h"
#include "unk/game-object.h"

void* operator new(size_t size);
Clock* sub_0a74fc0();                          // clock.cpp: clock of the context process
void   sub_0a75080(I32* pOut, float seconds);  // clock.cpp: stamp = now + seconds
bool   sub_0a750e0(const I32* pStamp);         // clock.cpp: stamp reached

// Current time in 1/300 s ticks: the game clock while the frame-timing switch at
// g_1524a70+0x10 (+0x32) is set, else the context process's clock.  Inlined everywhere
// in the original [V].
static inline I32 Unk_Now()
{
    const U8* p10 = *(U8* const*)((const U8*)&g_1524a70 + 0x10);
    // The switch is a bool: its load is reused across the int/float stores between
    // two inlined copies (a U8 read would be reloaded). [V 0x7b2344]
    const Clock* c = *(const bool*)(p10 + 0x32) ? &g_1524a70.field_18->field_240 : sub_0a74fc0();
    return c->m_frame;
}

// Health threshold and the value it clamps to: copied as one 8-byte unit by vf_10
// [V 0x7b23a8].  INFERRED grouping (file-local).
struct Unk_HealthThreshold
{
    I32 m_threshold;   // +0x00 health threshold (vf_18)
    I32 m_clamp;       // +0x04 health the threshold clamps to
};

// Init parameters (offsets [V] from vf_10; size >= 0x50).
struct Unk_HealthParams
{
    bool  m_b00;      // +0x00 selects the multipliers of +0x1c / +0x20
    U8    pad_01[3];
    I32   field_04;   // +0x04 -> +0x48
    I32   field_08;   // +0x08 lives -> +0x40, +0x08 = n - 1
    I32   field_0c;   // +0x0c initial health -> +0x30
    I32   field_10;   // +0x10 -> +0x38
    I32   field_14;   // +0x14 health per life -> +0x3c
    I32   field_18;   // +0x18 -> +0x44
    float field_1c;   // +0x1c regen rate
    float field_20;   // +0x20 regen delay
    float field_24;   // +0x24 -> +0x68
    float field_28;   // +0x28 -> +0x60
    float field_2c;   // +0x2c -> +0x6c
    float field_30;   // +0x30 -> +0x78 / +0x7c
    float field_34;   // +0x34 -> +0x80
    float field_38;   // +0x38 -> +0x84
    Unk_HealthThreshold field_3c;   // +0x3c -> +0xa0 (one qword copy)
    I32   field_44;   // +0x44 -> +0x88 / +0x8c
    float field_48;   // +0x48 -> +0x98
    float field_4c;   // +0x4c -> +0x90
};

// @func 0x007b2170 sym=_ZN15Unk_HealthIfaceD2Ev
// @func 0x007b2180 sym=_ZN15Unk_HealthIfaceD0Ev
Unk_HealthIface::~Unk_HealthIface()
{
}

class Unk_HealthCtrl : public Unk_HealthIface
{
public:
    Unk_HealthCtrl()
    {
        m_lives = 0;
        m_regenRate = 0.0f;
        m_health = 0;
        m_lastHealth = 0;
        m_vec = Unk_Vec4(_mm_setzero_ps());
        m_damageTime = 0;
        m_healTime = 0;
        field_38 = 140;
        m_maxPerLife = 100;
        m_maxLives = 1;
        m_maxBonus = 0;
        field_48 = -1;
        field_4c = 0.0f;
        field_50 = 0.0f;
        m_mode = 0;
        field_58 = true;
        field_5c = 0;
        field_64 = 0.0f;
        field_68 = 0.0f;
        field_6c = 0.0f;
        m_damageScale = 1.0f;
        field_74 = 0;
        field_88 = 0;
        field_8c = 0;
        field_94 = 0;
        field_9c = 0;
        field_a0.m_threshold = 0;
        field_a0.m_clamp = 0;
    }
    virtual ~Unk_HealthCtrl();
    virtual void  vf_10(const Unk_HealthParams* p);
    virtual void  vf_18(U32 damage, bool a2, bool a3);
    virtual bool  vf_20(I32 amount);
    virtual bool  vf_28();
    virtual void  vf_30();
    virtual bool  vf_38();
    virtual void  vf_40(float f);
    virtual float vf_48();
    virtual void  vf_50(I32 health);
    virtual void  vf_58(I32 max);
    virtual void  vf_60(I32 bonus);
    virtual void  vf_68(float rate);
    virtual void  vf_70(float delay);
    virtual void  vf_78(I32 health, const I32* pTime);
    virtual Unk_ProcessFrames vf_80() const;
    virtual Unk_ProcessFrames vf_88() const;
    virtual Unk_ProcessFrames vf_90() const;
    virtual Unk_ProcessFrames vf_98() const;
    virtual I32   vf_a0();
    virtual float vf_a8();
    virtual I32   vf_b0();
    virtual I32   vf_b8();
    virtual I32   vf_c0();
    virtual float vf_c8();
    virtual bool  vf_d0();
    virtual I32   vf_d8();
    virtual I32   vf_e0();
    virtual float vf_e8();
    virtual void  vf_f0();
    virtual void  vf_f8(I32 v);
    virtual I32   vf_100();
    virtual float vf_108();
    virtual float vf_110();
    virtual void  vf_118(const Unk_Vec4* pVec, float f);
    virtual bool  vf_120(Unk_Vec4* pOut);
    virtual I32   vf_128(bool a1);
    virtual void  vf_130(I32 mode, bool a2);
    virtual bool  vf_138();
    virtual void  vf_140(float f);
    virtual float vf_148();
    virtual float vf_150();
    virtual void  vf_158(float f);
    virtual void  vf_160(float f);
    virtual void  vf_168(const I32* pTicks);
    virtual void  vf_170(float scale);
    virtual float vf_178();
    virtual float vf_180();
    virtual void  vf_188(float f);
    virtual float vf_190();
    virtual void  vf_198();
    virtual void  vf_1a0();

    I32      m_lives;        // +0x08 spare lives
    U32      pad_0c;
    Unk_Vec4 m_vec;          // +0x10 (vf_118 / vf_120)
    I32      m_damageTime;   // +0x20 clock stamp of the last damage
    I32      m_healTime;     // +0x24 clock stamp of the last heal
    float    m_regenDelay;   // +0x28 seconds before regeneration starts
    float    m_regenRate;    // +0x2c points per second
    I32      m_health;       // +0x30
    I32      m_lastHealth;   // +0x34 vf_b0 at the last update / set
    I32      field_38;       // +0x38 140 after construction
    I32      m_maxPerLife;   // +0x3c 100 after construction
    I32      m_maxLives;     // +0x40 1 after construction
    I32      m_maxBonus;     // +0x44 added to m_maxPerLife by vf_b8
    I32      field_48;       // +0x48 -1 after construction
    float    field_4c;       // +0x4c
    float    field_50;       // +0x50
    I32      m_mode;         // +0x54 0 mortal, 1 cannot-die, 2 invincible (names: sub_07b2190)
    bool     field_58;       // +0x58 true after construction
    U8       pad_59[3];
    I32      field_5c;       // +0x5c clock stamp (vf_140)
    float    field_60;       // +0x60 seconds before +0x64 decays
    float    field_64;       // +0x64
    float    field_68;       // +0x68 maximum of +0x64
    float    field_6c;       // +0x6c decay per second of +0x64
    float    m_damageScale;  // +0x70 1.0 after construction; multiplies vf_18's damage
    I32      field_74;       // +0x74 clock stamp (vf_188 / vf_198)
    float    field_78;       // +0x78
    float    field_7c;       // +0x7c maximum of +0x78
    float    field_80;       // +0x80 growth per second of +0x78
    float    field_84;       // +0x84 seconds before +0x78 grows
    I32      field_88;       // +0x88 counter decremented when hit at zero health
    I32      field_8c;       // +0x8c reset value of +0x88
    float    field_90;       // +0x90 seconds armed into +0x94
    I32      field_94;       // +0x94 clock stamp; vf_18 does nothing until it is reached
    float    field_98;       // +0x98 seconds armed into +0x9c
    I32      field_9c;       // +0x9c clock stamp
    Unk_HealthThreshold field_a0;   // +0xa0 threshold (vf_18), +0xa4 health it clamps to
    U8       pad_a8[8];
};

// @func 0x007b2190
// Mode name: -1 "invalid", 0 "mortal", 1 "cannot-die", 2 "invincible", else "???" [V strings].
const char* sub_07b2190(I32 mode)
{
    static const char* const kNames[] = { "invalid", "mortal", "cannot-die", "invincible" };
    const I32 index = mode + 1;
    if ((U32)index <= 3)
        return kNames[index];
    return "???";
}

// @func 0x007b21b0
Unk_HealthIface* sub_07b21b0()
{
    return new Unk_HealthCtrl;
}

// @func 0x007b2290 sym=_ZN14Unk_HealthCtrlD2Ev
// @func 0x007b22a0 sym=_ZN14Unk_HealthCtrlD0Ev
Unk_HealthCtrl::~Unk_HealthCtrl()
{
}

// @func 0x007b22b0
void Unk_HealthCtrl::vf_10(const Unk_HealthParams* p)
{
    m_health = p->field_0c;
    m_maxPerLife = p->field_14;
    m_maxBonus = p->field_18;
    field_48 = p->field_04;
    m_regenRate = p->field_1c * (p->m_b00 ? 2.0f : 1.0f);
    m_regenDelay = p->field_20 * (p->m_b00 ? 0.5f : 1.0f);
    field_64 = 0.0f;
    field_5c = Unk_Now();
    field_60 = p->field_28;
    field_68 = p->field_24;
    field_6c = p->field_2c;
    m_damageScale = 1.0f;
    field_4c = 0.0f;
    field_74 = Unk_Now();
    field_78 = p->field_30;
    field_7c = p->field_30;
    field_80 = p->field_34;
    field_84 = p->field_38;
    field_a0 = p->field_3c;
    field_38 = p->field_10;
    m_maxLives = p->field_08;
    m_lives = p->field_08 - 1;
    field_88 = field_8c = p->field_44;
    field_98 = p->field_48;
    field_90 = p->field_4c;
}

// @func 0x007b2400
// Apply damage [I]: scaled by m_damageScale; raised to field_a0.m_clamp (a2) when health
// starts at or above field_a0.m_threshold and ends below m_clamp [V 0x7b24cf..0x7b24e1];
// lives consumed at zero, cannot-die keeps 1 point, re-arms the two timers at zero.
void Unk_HealthCtrl::vf_18(U32 damage, bool a2, bool a3)
{
    if (m_mode == 2 && (field_58 || !a3))
        return;
    if (!sub_0a750e0(&field_94))
        return;
    if (sub_0a750e0(&field_9c) && (float)field_9c / 300.0f > 0.0f) {
        field_88 = field_8c;
        field_9c = 0;
        m_health = m_health > 0 ? m_health : 1;
    }
    const I32 cur = vf_b0();
    m_lastHealth = cur;
    I32 h = cur - (I32)((float)damage * m_damageScale);
    if (cur >= field_a0.m_threshold && h < field_a0.m_clamp)
        h = a2 ? field_a0.m_clamp : h;
    h = h > 0 ? h : 0;   // Q14: select spelled 'h > 0 ? h : 0' (cmovns into a new register)
    m_health = h;
    if (h == 0 && m_lives > 0) {
        h = m_maxPerLife;
        m_health = h;
        m_lives--;
    }
    if (m_mode == 1 && (field_58 || !a3)) {
        h = h <= 0 ? 1 : h;
        m_health = h;
    }
    if (cur == 0 && field_88 > 0)
        field_88--;
    if (h == 0) {
        sub_0a75080(&field_9c, field_98);
        sub_0a75080(&field_94, field_90);
    }
    if (damage != 0)
        m_damageTime = Unk_Now();
}

// @func 0x007b25a0
bool Unk_HealthCtrl::vf_20(I32 amount)
{
    if (m_mode != 0)
        return false;
    const float dmg = (float)amount * m_damageScale;
    if (!(dmg >= (float)vf_b0()))
        return false;
    if (m_lives != 0)
        return false;
    return field_88 == 0;
}

// @func 0x007b2600
bool Unk_HealthCtrl::vf_28()
{
    if (vf_b0() > 0)
        return false;
    if (m_lives != 0)
        return false;
    return field_88 == 0;
}

// @func 0x007b2640
void Unk_HealthCtrl::vf_30()
{
    m_lives = 0;
    field_88 = 0;
    vf_50(0);
}

// @func 0x007b2660
bool Unk_HealthCtrl::vf_38()
{
    const float limit = vf_108();
    return field_4c > limit;
}

// @func 0x007b2690
void Unk_HealthCtrl::vf_40(float f)
{
    field_4c = f;
}

// @func 0x007b26a0
float Unk_HealthCtrl::vf_48()
{
    return field_4c;
}

// @func 0x007b26b0
// Set health: stamps the damage time when it drops, the heal time when it rises.
void Unk_HealthCtrl::vf_50(I32 health)
{
    const I32 cur = vf_b0();
    m_lastHealth = cur;
    if (cur > health)
        m_damageTime = Unk_Now();
    else if (cur < health)
        m_healTime = Unk_Now();
    m_health = health;
}

// @func 0x007b2730
void Unk_HealthCtrl::vf_58(I32 max)
{
    m_maxPerLife = max;
}

// @func 0x007b2740
void Unk_HealthCtrl::vf_60(I32 bonus)
{
    const I32 diff = bonus - m_maxBonus;
    m_maxBonus = bonus;
    if (diff > 0)
        vf_50(vf_b0() + diff);
}

// @func 0x007b2790
void Unk_HealthCtrl::vf_68(float rate)
{
    m_regenRate = rate;
}

// @func 0x007b27a0
void Unk_HealthCtrl::vf_70(float delay)
{
    m_regenDelay = delay;
}

// @func 0x007b27b0
void Unk_HealthCtrl::vf_78(I32 health, const I32* pTime)
{
    m_health = health;
    m_damageTime = *pTime;
}

// @func 0x007b27c0
Unk_ProcessFrames Unk_HealthCtrl::vf_80() const
{
    Unk_ProcessFrames r;
    r.m_value = m_damageTime;
    return r;
}

// @func 0x007b27d0
Unk_ProcessFrames Unk_HealthCtrl::vf_88() const
{
    Unk_ProcessFrames r;
    r.m_value = Unk_Now() - m_damageTime;
    return r;
}

// @func 0x007b2810
Unk_ProcessFrames Unk_HealthCtrl::vf_90() const
{
    Unk_ProcessFrames r;
    r.m_value = m_healTime;
    return r;
}

// @func 0x007b2820
Unk_ProcessFrames Unk_HealthCtrl::vf_98() const
{
    Unk_ProcessFrames r;
    r.m_value = Unk_Now() - m_healTime;
    return r;
}

// @func 0x007b2860
I32 Unk_HealthCtrl::vf_a0()
{
    return m_lastHealth;
}

// @func 0x007b2870
float Unk_HealthCtrl::vf_a8()
{
    const float h = (float)m_lastHealth;
    return h / (float)vf_b8();
}

// @func 0x007b28b0
// Current health: m_health plus regeneration (m_regenRate per second after m_regenDelay
// seconds since the last damage), capped at the maximum.
I32 Unk_HealthCtrl::vf_b0()
{
    I32 h = m_health;
    I32 max = vf_b8();
    if (h < max && (h > 0 || field_88 > 0) && m_regenRate > 0.0f) {
        const float t = (float)(Unk_Now() - m_damageTime) / 300.0f - m_regenDelay;
        if (t > 0.0f)
            h += (I32)(t * m_regenRate);
    }
    return h <= max ? h : max;
}

// @func 0x007b2960
I32 Unk_HealthCtrl::vf_b8()
{
    return m_maxPerLife + m_maxBonus;
}

// @func 0x007b2970
I32 Unk_HealthCtrl::vf_c0()
{
    return field_38;
}

// @func 0x007b2980
float Unk_HealthCtrl::vf_c8()
{
    return m_regenRate;
}

// @func 0x007b2990
bool Unk_HealthCtrl::vf_d0()
{
    const Clock* c;
    const U8* p10 = *(U8* const*)((const U8*)&g_1524a70 + 0x10);
    c = p10[0x32] ? &g_1524a70.field_18->field_240 : sub_0a74fc0();
    if (vf_b0() >= vf_b8())
        return false;
    return (float)(c->m_frame - m_damageTime) / 300.0f - m_regenDelay > 0.0f;
}

// @func 0x007b2a20
I32 Unk_HealthCtrl::vf_d8()
{
    return m_lives + 1;
}

// @func 0x007b2a30
I32 Unk_HealthCtrl::vf_e0()
{
    return m_maxLives;
}

// @func 0x007b2a40
float Unk_HealthCtrl::vf_e8()
{
    if (vf_b8() <= 0)
        return 0.0f;
    float h = (float)vf_b0();
    h = h > 0.0f ? h : 0.0f;
    return h / (float)vf_b8();
}

// @func 0x007b2aa0
void Unk_HealthCtrl::vf_f0()
{
    if (m_lives < m_maxLives)
        m_lives++;
}

// @func 0x007b2ab0
void Unk_HealthCtrl::vf_f8(I32 v)
{
    field_48 = v;
}

// @func 0x007b2ac0
I32 Unk_HealthCtrl::vf_100()
{
    if (field_48 >= 0)
        return field_48;
    return vf_b8();
}

// @func 0x007b2ae0
float Unk_HealthCtrl::vf_108()
{
    if (vf_b8() <= 0)
        return 0.0f;
    const I32 lives = m_lives;
    const I32 spare = vf_b8() * lives;
    float h = (float)(vf_b0() + spare);
    h = h > 0.0f ? h : 0.0f;
    const I32 maxLives = m_maxLives;
    return h / (float)(vf_b8() * maxLives);
}

// @func 0x007b2b70
float Unk_HealthCtrl::vf_110()
{
    if (m_lives > 0)
        return 1.0f;
    const I32 h = m_health;
    float cur = (float)h;
    const float max = (float)vf_b8();
    if (max > cur && (h > 0 || field_88 > 0) && m_regenRate > 0.0f) {
        const float t = (float)(Unk_Now() - m_damageTime) / 300.0f - m_regenDelay;
        if (t > 0.0f) {
            const float v = cur + t * m_regenRate;
            cur = v < max ? v : max;
        }
    }
    return cur / max;
}

// @func 0x007b2c50
void Unk_HealthCtrl::vf_118(const Unk_Vec4* pVec, float f)
{
    field_50 = f;
    _mm_storeu_ps((float*)&m_vec, _mm_loadu_ps((const float*)pVec));   // unaligned moves [V]
}

// @func 0x007b2c60
bool Unk_HealthCtrl::vf_120(Unk_Vec4* pOut)
{
    _mm_storeu_ps((float*)pOut, _mm_loadu_ps((const float*)&m_vec));   // unaligned moves [V]
    return field_50 > 0.0f;
}

// @func 0x007b2c80
I32 Unk_HealthCtrl::vf_128(bool a1)
{
    if (a1 && !field_58)
        return 0;
    return m_mode;
}

// @func 0x007b2ca0
void Unk_HealthCtrl::vf_130(I32 mode, bool a2)
{
    m_mode = mode;
    field_58 = a2;
    if (mode == 2 && a2)
        vf_f8(0);
    else
        vf_f8(-1);
}

// @func 0x007b2cd0
bool Unk_HealthCtrl::vf_138()
{
    return field_58;
}

// @func 0x007b2ce0
void Unk_HealthCtrl::vf_140(float f)
{
    const float v = vf_148() + f;
    field_64 = v < field_68 ? v : field_68;
    field_5c = Unk_Now();
}

// @func 0x007b2d40
float Unk_HealthCtrl::vf_148()
{
    float v = field_64;
    if (v > 0.0f && field_6c > 0.0f) {
        const float t = (float)(Unk_Now() - field_5c) / 300.0f - field_60;
        if (t > 0.0f) {
            const float d = v - t * field_6c;
            v = d < 0.0f ? 0.0f : d;
        }
    }
    return v;
}

// @func 0x007b2dd0
float Unk_HealthCtrl::vf_150()
{
    return field_68;
}

// @func 0x007b2de0
void Unk_HealthCtrl::vf_158(float f)
{
    field_68 = f;
}

// @func 0x007b2df0
void Unk_HealthCtrl::vf_160(float f)
{
    field_6c = f;
}

// @func 0x007b2e00
void Unk_HealthCtrl::vf_168(const I32* pTicks)
{
    field_60 = (float)*pTicks / 300.0f;
}

// @func 0x007b2e20
void Unk_HealthCtrl::vf_170(float scale)
{
    m_damageScale = scale;
}

// @func 0x007b2e30
float Unk_HealthCtrl::vf_178()
{
    float v = field_78;
    if (field_7c > v && field_80 > 0.0f) {
        const float t = (float)(Unk_Now() - field_74) / 300.0f - field_84;
        if (t > 0.0f)
            v = v + t * field_80;
    }
    return v < field_7c ? v : field_7c;
}

// @func 0x007b2ed0
float Unk_HealthCtrl::vf_180()
{
    return field_7c;
}

// @func 0x007b2ee0
void Unk_HealthCtrl::vf_188(float f)
{
    const float v = vf_178() - f;
    field_78 = v < 0.0f ? 0.0f : v;
    field_74 = Unk_Now();
}

// @func 0x007b2f40
float Unk_HealthCtrl::vf_190()
{
    if (!(field_7c > 0.0f))
        return 0.0f;
    float v = vf_178();
    v = v > 0.0f ? v : 0.0f;
    return v / field_7c;
}

// @func 0x007b2f80
void Unk_HealthCtrl::vf_198()
{
    field_78 = vf_180();
    field_74 = Unk_Now();
}

// @func 0x007b2fd0
void Unk_HealthCtrl::vf_1a0()
{
    vf_50(vf_b0());
    m_damageTime = Unk_Now();
}
