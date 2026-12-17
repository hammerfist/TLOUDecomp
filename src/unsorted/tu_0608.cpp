// tu_0608.cpp
//
// TU 608 (0x614850..0x615d31, 11 functions; all reconstructed here).  Reconstruction by render-50;
// the update slot 0x614b40 by render-74 (DC fields +0x5c..+0x6c added to Unk_Tu608Def); the draw
// slot 0x614f30 by render-82 (DC fields +0x1c, +0x38..+0x58, +0x70..+0xd8, +0xe0..+0x138).
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (directly after hud.cpp, TU 606, and TU 607).
//
// One HUD element, Unk_Hud14c7ac8 (unk/game-hud.h), driven by a DC record looked up by the script
// symbol passed to its constructor; and the four empty base slots of Unk_NdHudElement
// (+0x20..+0x38), which nd-hud.cpp's vtable vt_14f0778 points to here.  Names are placeholders;
// roles INFERRED.
//
// The update treats element +0x68 as the frame index and +0x6c / +0x74 / +0x78 / +0x7c as floats
// (the class keeps them as raw bytes / uint64_t in unk/game-hud.h); the draw 0x614f30 (render-82)
// uses +0x20 / +0x28 and +0x90 / +0x98 as two-float vectors (position, size, tracked position and
// its velocity).  The draw's material caches in the DC record (+0x74, +0xe0) are written through
// sub_0af6800 (the DC data is resolved in place).
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"       // Unk_Hud14c7ac8, Unk_HudFrameTex
#include "unk/render.h"         // Unk_NdHudElement, sub_0af54e0
#include "unk/state-script.h"   // Unk_ScriptPointer, Unk_ScriptPointerGet, sub_002e8f0
#include "unk/ndlib-io.h"       // sub_00fad40
#include "unk/joint-modifiers.h"   // sub_0a74fc0
#include "unk/process.h"        // Clock, sub_0a80bb0
#include "unk/sfx-process.h"    // sub_07033f0
#include "unk/startup.h"        // g_1524a70
#include <math.h>               // sinf, fmodf
#include "unk/bound-frame.h"    // BoundFrame, Locator, UnkQ_Rotate
#include "unk/ndlib-gui.h"      // Unk_HudTextParams, sub_0bae030
#include "unk/text.h"           // sub_0be50f0, g_1a89460

// FILE-LOCAL INFERRED view: only this TU reads the DC record (fields seen in 0x614850 / 0x614a50 /
// 0x614b40 / 0x614f30).
struct Unk_Tu608Frame                   // 0x10 bytes
{
    uint32_t m_a;                       // +0x00 material id (0 = none)
    uint32_t m_b;                       // +0x04 material id (0 = none)
    uint64_t m_08;                      // +0x08
};
struct Unk_Tu608Def
{
    void*                 m_00;         // +0x00 position (copied to element +0x20; read as two floats by the draw)
    void*                 m_08;         // +0x08 size (copied to element +0x28)
    uint8_t               pad_10[4];
    float                 m_14;         // +0x14 period (m_70 = 1 / m_14)
    int32_t               m_count;      // +0x18 frames (at least one is allocated)
    bool                  m_1c;         // +0x1c flip u [V 0x615208]
    uint8_t               pad_1d[3];
    const Unk_Tu608Frame* m_frames;     // +0x20
    uint8_t               pad_28[0x10];
    uint32_t              m_38;         // +0x38 text id (0 = no text) [V 0x615578]
    uint8_t               pad_3c[4];
    float                 m_40;         // +0x40 text offset x (plus -500) [V 0x61569c]
    float                 m_44;         // +0x44 text offset y [V 0x6156c1]
    float                 m_48[4];      // +0x48 text colour r, g, b, a [V 0x6156ef..0x61572f]
    float                 m_58;         // +0x58 text scale [V 0x61566a]
    uint32_t              m_5c;         // +0x5c sound id spawned when shown (0 = none) [V 0x614d3d]
    bool                  m_60;         // +0x60 pulse enable [V 0x614d9e]
    uint8_t               pad_61[3];
    float                 m_64;         // +0x64 pulse period [V 0x614e00]
    float                 m_68;         // +0x68 pulse amplitude [V 0x614dc7]
    float                 m_6c;         // +0x6c fade time [V 0x614b98]
    float                 m_70;         // +0x70 alpha of material m_a [V 0x6154f9]
    Unk_NdHudMatCache     m_74;         // +0x74 glow material [V 0x615c90]
    float                 m_84[6];      // +0x84 glow tint start r, end r, start g, end g, start b, end b [V 0x615ba7..0x615c63]
    Unk_Vec4f             m_9c;         // +0x9c glow colour at phase 0 [V 0x615a8c]
    Unk_Vec4f             m_ac;         // +0xac glow colour at phase 1 [V 0x615aa4]
    float                 m_bc;         // +0xbc glow period (none when not above 0) [V 0x6159ca]
    Unk_HudVec2           m_c0;         // +0xc0 glow size [V 0x615a08]
    Unk_HudVec2           m_c8;         // +0xc8 glow size when tracking a hud button [V 0x6159f2]
    float                 m_d0;         // +0xd0 scale pulse amplitude [V 0x61525a]
    float                 m_d4;         // +0xd4 scale pulse duration [V 0x615285]
    float                 m_d8;         // +0xd8 scale pulse phase [V 0x6152a6]
    bool                  m_dc;         // +0xdc false: the element bit is set to 1
    uint8_t               pad_dd[3];
    Unk_NdHudMatCache     m_e0;         // +0xe0 spinner material (m_00 0 = none) [V 0x6158a1]
    Unk_HudRect           m_f0;         // +0xf0 spinner rectangle [V 0x6158f0]
    float                 m_110;        // +0x110 spinner speed, degrees per second [V 0x61596e]
    uint8_t               pad_114[5];
    bool                  m_119;        // +0x119 follow the hud button frame [V 0x614fc0]
    bool                  m_11a;        // +0x11a false: text flag word 1 [V 0x61563d]
    uint8_t               pad_11b[5];
    Unk_Vec4f             m_120;        // +0x120 offset from the button frame (16-byte aligned) [V 0x614fea]
    Unk_HudVec2           m_130;        // +0x130 screen offset of the tracked position [V 0x615097]
    Unk_HudVec2           m_138;        // +0x138 size while tracking (copied to element +0x28) [V 0x6151e5]
};
static_assert(offsetof(Unk_Tu608Def, m_5c) == 0x5c, "Unk_Tu608Def +0x5c");
static_assert(offsetof(Unk_Tu608Def, m_dc) == 0xdc, "Unk_Tu608Def +0xdc");
static_assert(offsetof(Unk_Tu608Def, m_119) == 0x119, "Unk_Tu608Def +0x119");
static_assert(offsetof(Unk_Tu608Def, m_138) == 0x138, "Unk_Tu608Def +0x138");

// @func 0x00614850
// The script pointer is set up in a temporary and copied; the record lookup after it is the inlined
// accessor, the later ones are calls of 0xfad40.  Note m_0c = 0 here (other elements write 1).  [V]
Unk_Hud14c7ac8::Unk_Hud14c7ac8(uint32_t symbolId)
{
    m_08 = 0xffffffffu;
    m_10 = 0;
    m_14 = 0;
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_40 = symbolId;
    m_48.m_ptr = NULL;
    m_48.m_loadCount = -1;
    m_48.m_id = 0;
    m_48.m_pInfo = NULL;
    *(uint64_t*)&m_68[0] = 0;
    m_70 = 0.0f;
    *(uint32_t*)pad_74 = 0;
    m_78 = 0;
    m_80 = 1.0f;
    m_84 = 1.0f;
    m_88 = 0.0f;
    m_8c = 1.0f;
    m_0c = 0;
    for (int i = 0; i < 0x10; ++i)
        m_90[i] = 0;

    Unk_ScriptPointer ptr;
    ptr.m_ptr = NULL;
    ptr.m_loadCount = -1;
    ptr.m_id = symbolId;
    ptr.m_pInfo = NULL;
    sub_002e8f0(&ptr);
    m_48 = ptr;

    if (Unk_ScriptPointerGet(&m_48) != NULL)
    {
        Field20() = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_00;
        Field28() = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_08;
        float rate = 0.0f;
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_14 > 0.001f)
            rate = 1.0f / ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_14;
        m_70 = rate;
        const int32_t count = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_count;
        m_60 = new Unk_HudFrameTex[count > 0 ? count : 1];
        vf_48();
    }
    if (!((Unk_Tu608Def*)sub_00fad40(&m_48))->m_dc)
        m_08 = 1;
}

// @func 0x00614a50
// Slot +0x48: resolves both materials of every frame and copies the frame's +0x08.  [V]
void Unk_Hud14c7ac8::vf_48()
{
    const int32_t count = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_count;
    const int64_t n = count > 0 ? count : 1;
    for (int64_t i = 0; i < n; ++i)
    {
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_a != 0)
            m_60[i].m_a = sub_0af54e0(((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_a, 0);
        if (((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_b != 0)
            m_60[i].m_b = sub_0af54e0(((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_b, 0);
        // The frame slot is addressed before the definition is fetched [V 0x614afd].
        auto& frame = m_60[i];
        frame.m_18 = ((Unk_Tu608Def*)sub_00fad40(&m_48))->m_frames[i].m_08;
    }
}

// Fields of this element that the class declaration in unk/game-hud.h keeps as raw bytes; offsets
// [V 0x614b40].  INFERRED accessors.
static inline int32_t& Tu608_Frame(Unk_Hud14c7ac8* p) { return *(int32_t*)((uint8_t*)p + 0x68); }
static inline float& Tu608_F(Unk_Hud14c7ac8* p, uint32_t off) { return *(float*)((uint8_t*)p + off); }
static inline const Unk_Tu608Def* Tu608_Def(Unk_Hud14c7ac8* p) { return (const Unk_Tu608Def*)sub_00fad40(&p->m_48); }

// @func 0x00614b40 sym=_ZN14Unk_Hud14c7ac85vf_10Ev
// Slot +0x10.  m_88 fades towards 1 while the element is shown (m_0c) and towards 0 otherwise, at
// 1 / DC +0x6c per second (a jump when that is 0).  While m_88 > 0: +0x74 pulses (0.5 + 0.5 sin 4t),
// the frame index +0x68 advances every m_70 seconds (wrapping at DC +0x18), and on the first frame
// shown (m_10 == 0) the frame stamp m_18 and the start time +0x7c are taken and the DC +0x5c sound
// is spawned (at most every 5 s, time +0x78).  With DC +0x60 the blend m_80 (towards DC +0x68),
// +0x74 and m_84 follow DC +0x64; else m_84 = 1.  Hidden: m_80 = 1, frame 0, +0x7c = 0, +0x6c = t.
// Finally m_10 = m_0c.  t is the clock in seconds (ticks / 300).  Roles INFERRED.  [V]
void Unk_Hud14c7ac8::vf_10()
{
    float t = (float)sub_0a74fc0()->m_frame;
    const int32_t shown = m_0c;
    const float dur = Tu608_Def(this)->m_6c;
    t = t / 300.0f;
    bool active;
    if (shown != 0)
    {
        if (dur == 0.0f)
        {
            m_88 = 1.0f;
            active = true;
        }
        else
        {
            const float dt = sub_0a74fc0()->m_deltaTime;
            m_88 = dt / Tu608_Def(this)->m_6c + m_88;
            if (m_88 > 1.0f)
            {
                m_88 = 1.0f;
                active = true;
            }
            else
                active = m_88 > 0.0f;
        }
    }
    else if (dur == 0.0f)
    {
        m_88 = 0.0f;
        active = false;
    }
    else
    {
        const float dt = sub_0a74fc0()->m_deltaTime;
        m_88 = m_88 - dt / Tu608_Def(this)->m_6c;
        if (0.0f > m_88)
        {
            m_88 = 0.0f;
            active = false;
        }
        else
            active = m_88 > 0.0f;
    }
    if (!active)
    {
        m_80 = 1.0f;
        Tu608_Frame(this) = 0;
        Tu608_F(this, 0x7c) = 0.0f;
        Tu608_F(this, 0x6c) = t;
        m_10 = m_0c;
        return;
    }
    const float elapsed = t - Tu608_F(this, 0x6c);
    Tu608_F(this, 0x74) = (float)((double)sinf(t * 4.0f) * 0.5 + 0.5);
    if (!(elapsed < m_70))
    {
        Tu608_F(this, 0x6c) = t;
        const int32_t frame = ++Tu608_Frame(this);
        if (frame >= Tu608_Def(this)->m_count)
            Tu608_Frame(this) = 0;
    }
    if (m_10 == 0)
    {
        m_18 = *(const int32_t*)((const uint8_t*)g_1524a70.field_18 + 0xa0);
        Tu608_F(this, 0x7c) = t;
        if (Tu608_Def(this)->m_5c != 0 && t - Tu608_F(this, 0x78) > 5.0f)
        {
            Tu608_F(this, 0x78) = t;
            alignas(16) uint8_t info[0x220];   // sound-process spawn info (sfx-process.cpp)
            sub_07033f0(info, Tu608_Def(this)->m_5c, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
    }
    if (Tu608_Def(this)->m_60)
    {
        const float since = t - Tu608_F(this, 0x7c);
        const float amp = Tu608_Def(this)->m_68;
        const float x = since * 3.1415927f;
        float w = (sinf(x / Tu608_Def(this)->m_64) + 1.0f) * 0.5f;
        w = w > 0.0f ? w : 0.0f;
        w = w < 1.0f ? w : 1.0f;
        m_80 = w * amp + (1.0f - w);
        Tu608_F(this, 0x74) = (float)((double)sinf(x / Tu608_Def(this)->m_64) * 0.5 + 0.5);
        const float r = since / Tu608_Def(this)->m_64;
        m_84 = 1.0f < r ? 1.0f : r;
    }
    else
    {
        m_84 = 1.0f;
    }
    m_10 = m_0c;
}

// @func 0x00614f10
bool Unk_Hud14c7ac8::vf_40()
{
    return m_88 > 0.0f;
}

// Element +0x20 / +0x28 (position / size) and +0x90 / +0x98 (tracked position / its velocity) as
// two-float vectors [V 0x6151d6, 0x61530b, 0x6150b4].  INFERRED accessor.
static inline Unk_HudVec2& Tu608_V(Unk_Hud14c7ac8* p, uint32_t off) { return *(Unk_HudVec2*)((uint8_t*)p + off); }

// @func 0x00614f30 sym=_ZN14Unk_Hud14c7ac84DrawEPv
// Slot +0x18.  With a hud button frame for the symbol (sub_0612d80) and DC +0x119, the position is
// the frame's world point (frame locator applied to DC +0x120) projected by sub_0af7260 (margins
// 32) plus DC +0x130, followed by a critically damped spring (omega 20, the 1 / (1 + x + 0.48x^2 +
// 0.235x^3) decay) unless the frame stamp is the element's m_18 (then it snaps); the size is DC
// +0x138 and the projection scale applies.  Otherwise DC +0x00 / +0x08 are used.  The window
// aspect is centred on the current frame's offset.  The sprite is scaled by (1 + DC +0xd0
// sin(clamp(pi (t / DC +0xd4 + DC +0xd8), 0, pi))) m_80, t = time since m_18 in seconds, and both
// frame materials are drawn (m_b with the +0x74 pulse in the alpha, m_a with DC +0x70; either one
// resolved first through slot +0x48 when its index is -1).  Then the DC +0x38 text (measured
// with flag 4 and pushed right so that its left edge stays at x >= 97), the DC +0xe0 spinner
// (rotating at DC +0x110 degrees per second) and the DC +0x74 glow (colour cycling over DC
// +0xbc).  Roles INFERRED.  [V]
void Unk_Hud14c7ac8::Draw(void* pBatch)
{
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const int32_t start = m_18;
    const int32_t now = *(const int32_t*)((const uint8_t*)g_1524a70.field_18 + 0xa0);
    const int32_t elapsed = now - start;
    BoundFrame* pFrame = sub_0612d80(g_15ffd00, (int32_t)m_40);
    const bool track = Tu608_Def(this)->m_119;
    float markerScale;
    if (pFrame != NULL && track)
    {
        Locator loc = pFrame->GetLocatorWs();
        const __m128 ofs = _mm_add_ps(_mm_setzero_ps(), UnkR_Load(Tu608_Def(this)->m_120));
        Unk_Vec4f point;
        _mm_storeu_ps(point.m, _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, ofs), loc.m_pos.m));
        Unk_NdHudScreenMarker marker;
        sub_0af7260(&marker, 0, &point, true, 32.0f, 32.0f);
        const Unk_Vec4f screen = marker.m_00;
        const Unk_HudVec2 shift = Tu608_Def(this)->m_130;
        Unk_HudVec2 target;
        target.x = shift.x + screen.m[0];
        target.y = shift.y + screen.m[1];
        markerScale = marker.m_38;
        if (now == start)
        {
            Tu608_V(this, 0x90) = target;
            *(uint64_t*)&Tu608_V(this, 0x98) = 0;
        }
        else
        {
            const float dt = *(const float*)((const uint8_t*)g_1524a70.field_18 + 0xa8);
            const float x = dt * 20.0f;
            const float decay = 1.0f / ((x + 1.0f) + x * (x * 0.48f) + x * (x * (x * 0.235f)));
            const Unk_HudVec2 vel = Tu608_V(this, 0x98);
            const Unk_HudVec2 pos = Tu608_V(this, 0x90);
            const Unk_HudVec2 d = {pos.x - target.x, pos.y - target.y};
            const Unk_HudVec2 tmp = {dt * (d.x * 20.0f + vel.x), dt * (d.y * 20.0f + vel.y)};
            target.x = target.x + decay * (d.x + tmp.x);
            target.y = target.y + decay * (d.y + tmp.y);
            Unk_HudVec2& v = Tu608_V(this, 0x98);
            v.x = decay * (vel.x - tmp.x * 20.0f);
            v.y = decay * (vel.y - tmp.y * 20.0f);
            Tu608_V(this, 0x90) = target;
        }
        Tu608_V(this, 0x20) = target;
        Tu608_V(this, 0x28) = Tu608_Def(this)->m_138;
    }
    else
    {
        Field20() = Tu608_Def(this)->m_00;
        Field28() = Tu608_Def(this)->m_08;
        markerScale = 1.0f;
    }
    const Unk_HudVec2 uv0 = {(float)Tu608_Def(this)->m_1c, 0.0f};
    const Unk_HudVec2 uv1 = {(float)!Tu608_Def(this)->m_1c, 1.0f};
    const float amp = Tu608_Def(this)->m_d0;
    float a = (float)elapsed / 300.0f / Tu608_Def(this)->m_d4;
    a = (a + Tu608_Def(this)->m_d8) * 3.1415927f;
    // Clamped as a vector (minps with pi, maxps with 0) in the image [V 0x6152bc].
    a = a < 3.1415927f ? a : 3.1415927f;
    a = a > 0.0f ? a : 0.0f;
    const float pulse = sinf(a) * amp;

    const Unk_HudVec2 frameOfs = *(const Unk_HudVec2*)&m_60[Tu608_Frame(this)].m_18;
    const Unk_HudVec2 size = Tu608_V(this, 0x28);
    Unk_HudVec2 center;
    center.x = Tu608_V(this, 0x20).x + frameOfs.x + size.x * 0.5f;
    center.y = Tu608_V(this, 0x20).y + frameOfs.y + size.y * 0.5f;
    (*(Unk_GameHud**)((uint8_t*)&g_1524a70 + 0x70))
        ->SetDisplayWindowAspect((Unk_WindowContext*)pBatch, _mm_setr_ps(center.x, center.y, 0.0f, 0.0f));
    const float s = (1.0f + pulse) * m_80 * markerScale;
    const Unk_HudVec2 scaled = {s * size.x, s * size.y};
    const Unk_HudVec2 half = {scaled.x * 0.5f, scaled.y * 0.5f};
    const Unk_HudVec2 topLeft = {center.x - half.x, center.y - half.y};
    const Unk_HudVec2 dir = {0.0f, 1.0f};
    if (m_60[Tu608_Frame(this)].m_b.m_words[0] != 0)
    {
        if ((int32_t)m_60[Tu608_Frame(this)].m_b.m_index == -1)
            vf_48();
        Unk_Vec4f color = m_30;
        color.m[3] = m_88 * (m_8c * (m_84 * (m_30.m[3] * Tu608_F(this, 0x74))));
        sub_0af6c00(pBatch, m_60[Tu608_Frame(this)].m_b, &color, false, true, topLeft, scaled, dir, uv0, uv1);
    }
    if (m_60[Tu608_Frame(this)].m_a.m_words[0] != 0)
    {
        if ((int32_t)m_60[Tu608_Frame(this)].m_a.m_index == -1)
            vf_48();
        const Unk_Vec4f base = m_30;
        const float alpha = m_8c * (m_88 * (base.m[3] * m_84));
        Unk_Vec4f color = base;
        color.m[3] = Tu608_Def(this)->m_70 * alpha;
        sub_0af6c00(pBatch, m_60[Tu608_Frame(this)].m_a, &color, false, true, topLeft, scaled, dir, uv0, uv1);
    }

    if (Tu608_Def(this)->m_38 != 0)
    {
        const float topY = topLeft.y;
        Unk_HudTextParams params;
        if (!Tu608_Def(this)->m_11a)
            params.m_34 = 1;
        params.m_30 = 1;
        const float textScale = Tu608_Def(this)->m_58;
        params.m_20[1] = textScale;
        params.m_20[0] = textScale;
        const float cx = topLeft.x + half.x;
        params.m_00[0] = cx + Tu608_Def(this)->m_40 + -500.0f;
        params.m_00[1] = topY + Tu608_Def(this)->m_44;
        params.m_94[0] = 1000.0f;
        params.m_94[1] = 999.0f;
        const int32_t r = (int32_t)(255.0f * Tu608_Def(this)->m_48[0]);
        const int32_t g = (int32_t)(255.0f * Tu608_Def(this)->m_48[1]);
        const int32_t b = (int32_t)(255.0f * Tu608_Def(this)->m_48[2]);
        const int32_t al = (int32_t)(Tu608_Def(this)->m_48[3] * m_88 * m_8c * g_1526220 * 255.0f);
        params.m_28 = (uint32_t)(uint8_t)al | ((uint32_t)(uint8_t)b << 8 | ((uint32_t)(uint8_t)g << 16 | (uint32_t)r << 24));
        const char* text = sub_0be50f0(&g_1a89460, Tu608_Def(this)->m_38);
        Unk_HudTextParams measure = params;
        measure.m_34 |= 4;
        sub_0bae030(&measure, text);
        // measure.m_94[2] is the drawn width [I].
        const float left = params.m_00[0] + 0.5f * params.m_94[0] - 0.5f * measure.m_94[2];
        if (97.0f > left)
            params.m_00[0] = params.m_00[0] + (97.0f - left);
        sub_0baeca0(&params, text);
    }

    if (Tu608_Def(this)->m_e0.m_00 != 0 && sub_0af9d10(&state, (void*)&Tu608_Def(this)->m_e0, NULL))
    {
        Unk_HudVec2 c;
        c.x = topLeft.x + half.x;
        c.y = topLeft.y + half.y;
        Unk_HudRect rect = Tu608_Def(this)->m_f0;
        rect.m_w = m_80 * rect.m_w;
        rect.m_h = m_80 * rect.m_h;
        rect.m_x = m_80 * rect.m_x;
        rect.m_y = m_80 * rect.m_y;
        const Unk_Vec4f color0 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        const Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8100(&quad, &rect, &c, &color0, &color1);
        const float speed = Tu608_Def(this)->m_110 * 0.017453292f;
        sub_0af8420(&quad, &c, speed * ((float)*(const int32_t*)((const uint8_t*)g_1524a70.field_18 + 0xa0) / 300.0f));
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    if (Tu608_Def(this)->m_bc > 0.0f)
    {
        const Unk_Tu608Def* pDef = Tu608_Def(this);
        Unk_HudVec2 glowSize;
        if (pFrame != NULL)
        {
            glowSize.x = markerScale * pDef->m_c8.x;
            glowSize.y = markerScale * pDef->m_c8.y;
        }
        else
            glowSize = pDef->m_c0;
        float phase = (float)*(const int32_t*)((const uint8_t*)g_1524a70.field_18 + 0x130) / 300.0f;
        phase = fmodf(phase, Tu608_Def(this)->m_bc);
        phase = phase / Tu608_Def(this)->m_bc;
        const Unk_Vec4f c0 = Tu608_Def(this)->m_9c;
        const Unk_Vec4f c1 = Tu608_Def(this)->m_ac;
        Unk_Vec4f color;
        for (int i = 0; i < 4; ++i)
            color.m[i] = c0.m[i] + phase * (c1.m[i] - c0.m[i]);
        const Unk_HudVec2 c = {topLeft.x + half.x, topLeft.y + half.y};
        const Unk_HudVec2 h = {glowSize.x * 0.5f, glowSize.y * 0.5f};
        const Unk_HudVec2 p0 = {c.x - h.x, c.y - h.y};
        const Unk_HudVec2 p1 = {c.x + h.x, c.y + h.y};
        const Unk_HudVec2 gu0 = {-1.0f, 0.0f};
        const Unk_HudVec2 gu1 = {1.0f, 2.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &color, &color, &gu0, &gu1, &white);
        const float u = 1.0f - phase;
        const float tr = phase * Tu608_Def(this)->m_84[1] + u * Tu608_Def(this)->m_84[0];
        const float tg = phase * Tu608_Def(this)->m_84[3] + u * Tu608_Def(this)->m_84[2];
        const float tb = phase * Tu608_Def(this)->m_84[5] + u * Tu608_Def(this)->m_84[4];
        const Unk_Vec4f tint = {{tr, tg, tb, 0.0f}};
        if (sub_0af9d10(&state, (void*)&Tu608_Def(this)->m_74, &tint))
        {
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
}

// @func 0x00615cf0 sym=_ZN14Unk_Hud14c7ac8D0Ev
// @func 0x00615ce0 sym=_ZN14Unk_Hud14c7ac8D2Ev
// m_60 is not freed: the destructor is empty [V].
Unk_Hud14c7ac8::~Unk_Hud14c7ac8()
{
}

// @func 0x00615d00
void Unk_NdHudElement::vf_20(void* p)
{
}

// @func 0x00615d10
void Unk_NdHudElement::vf_28(void* p)
{
}

// @func 0x00615d20
void Unk_NdHudElement::vf_30(void* p)
{
}

// @func 0x00615d30
void Unk_NdHudElement::vf_38()
{
}
