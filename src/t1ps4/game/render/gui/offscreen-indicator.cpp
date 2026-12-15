// offscreen-indicator.cpp
//
// TU 621 (0x639ac0..0x639f4f, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/offscreen-indicator.cpp
//
// Up to 8 screen-space indicator particle effects, keyed by an id.  Showing one spawns the
// effect if needed and sets its parameters (position, scale, angle in degrees); the update
// fades each over 150 frames and removes it (swap with the last) once it is gone or older
// than that.  m_effectCount [N]; other names are placeholders.  Two instances.
#include <math.h>
#include <stdint.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/bound-frame.h"   // BoundFrame, sub_0a7b8e0
#include "unk/game-object.h"   // Unk_ParticleRef, g_16970f0, sub_08cffe0 / 08ce0a0 / 08ce1a0
#include "unk/startup.h"       // g_1524a70

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/offscreen-indicator.cpp";

bool sub_08cdff0(void* pMgr, const Unk_ParticleRef* pRef);   // [I] true when the effect is gone

class Unk_OffscreenIndicator
{
public:
    enum { kMaxEffects = 8 };

    Unk_OffscreenIndicator()
    {
        m_effectCount = 0;
        for (int i = 0; i < kMaxEffects; i++)
            m_startFrame[i] = 0;
    }
    void Show(U32 id, float x, float y, float scale);
    void PostProcessUpdate();

    U32             m_effectCount;               // +0x00 [V][N]
    I32             m_startFrame[kMaxEffects];   // +0x04 [V]
    U32             m_ids[kMaxEffects];          // +0x24 [V]
    StringId32      m_effect;                    // +0x44 [V] particle effect to spawn
    Unk_ParticleRef m_refs[kMaxEffects];         // +0x48 [V]
    float           m_scale[kMaxEffects];        // +0xc8 [V]
};

static inline I32 Unk_FrameNumber()
{
    return UNK_AT(I32, g_1524a70.field_18, 0xa0);
}

// @func 0x00639ac0
// INFERRED: show the indicator `id` at screen offset (x, y).
void Unk_OffscreenIndicator::Show(U32 id, float x, float y, float scale)
{
    U32 i;
    for (i = 0; i < m_effectCount; i++) {
        if (m_ids[i] == id)
            break;
    }
    if (i == m_effectCount) {
        if (m_effectCount >= kMaxEffects)
            return;
        m_effectCount++;
    }
    Unk_ParticleRef* pRef = &m_refs[(I32)i];
    if (sub_08cdff0(g_16970f0, pRef)) {
        BoundFrame frame;
        sub_0a7b8e0(&frame);   // UNRESOLVED: the image passes a second (zero) argument
        *pRef = sub_08cffe0(g_16970f0, &frame, m_effect, NULL, 0, s_file, 0x27);
    }
    m_scale[(I32)i] = scale;
    m_ids[(I32)i] = id;
    m_startFrame[(I32)i] = Unk_FrameNumber();
    sub_08ce1a0(g_16970f0, pRef, 0x4ffd077f, x);
    sub_08ce1a0(g_16970f0, pRef, 0x4b3c1ac8, y);
    sub_08ce1a0(g_16970f0, pRef, 0x67379a61, scale);
    sub_08ce1a0(g_16970f0, pRef, 0x6a9750ad, scale);
    sub_08ce1a0(g_16970f0, pRef, 0x13812cd6, atan2f(x, y) * 57.29578f);
}

// @func 0x00639c60
// PostProcessUpdate [N assert func; m_effectCount > 0, line 0x40].
void Unk_OffscreenIndicator::PostProcessUpdate()
{
    for (I32 i = (I32)m_effectCount - 1; i >= 0; i--) {
        const I32 age = Unk_FrameNumber() - m_startFrame[i];
        Unk_ParticleRef* pRef = &m_refs[i];
        float t;
        if (!sub_08cdff0(g_16970f0, pRef) && !((t = (float)age / 300.0f) > 0.5f)) {
            // Fade 1 -> 0 over 150 frames (t reaches 0.5).
            float a = t + t;
            a = a > 0.0f ? a : 0.0f;
            a = a < 1.0f ? a : 1.0f;
            const float v = (1.0f - a) + a * 0.0f;
            sub_08ce1a0(g_16970f0, pRef, 0x67379a61, v * m_scale[i]);
            sub_08ce1a0(g_16970f0, pRef, 0x6a9750ad, v * m_scale[i]);
        } else {
            sub_08ce0a0(g_16970f0, pRef, false);
            RECON_ASSERT(m_effectCount > 0, "m_effectCount > 0", s_file, "PostProcessUpdate", 0x40);
            m_effectCount--;
            *pRef = m_refs[m_effectCount];
            m_ids[i] = m_ids[m_effectCount];
            m_startFrame[i] = m_startFrame[m_effectCount];
            m_scale[i] = m_scale[m_effectCount];
        }
    }
}

// @func 0x00639e00 sym=_GLOBAL__sub_I_offscreen_indicator.cpp
// Static initialiser: the two indicator sets.
Unk_OffscreenIndicator g_1600280;
Unk_OffscreenIndicator g_1600368;

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Init639e00
{
    Unk_Init639e00() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;
