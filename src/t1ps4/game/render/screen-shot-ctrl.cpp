// screen-shot-ctrl.cpp
//
// TU 605 (0x60e180..0x60f5de, 10 functions; all reconstructed here).  Reconstruction by render-44.
// Original path (assert file string, Start):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/screen-shot-ctrl.cpp
//
// The game-side screen-shot controller (one instance, g_15fa270, 0xc0 bytes; RenderFrameJob
// calls 0x60f5b0 on it every frame, which tail-calls the update 0x60ef30).  When one of the
// requests in the render debug options g_181a770 is set, Start builds a list of stage numbers
// (m_28, at most kNumSlotForScreenShotStages); the update then runs one stage per frame.  The
// stages drive ScreenShotAct g_1a7b960 (screen-shot.cpp): hi-res tiles, stereo eyes, cube-map
// faces, cube-map probes, video frames and texture shots, with "loop" stages 17 / 18 / 21 that
// jump back to an earlier slot.  Start saves some render settings (m_a8) and the finish step
// (0x60ec70) restores them.
//
// Names with image evidence: Start (assert function string), m_numStages and
// kNumSlotForScreenShotStages (assert text).  Everything else is a placeholder; the meaning of
// the option bytes is INFERRED from the ScreenShotAct member each one leads to.
//
// 0x60e180 (clears +0x00, +0x0c..+0x1b, +0x20, +0x24) has no caller or reference in the image;
// it is written as a member, not as the constructor (role INFERRED).  0x60e1a0 (save of m_a8)
// and 0x60ed90 (stage 5) are also inlined into Start and the update.  The class stays file-local:
// the only other TU that touches the instance (RenderFrameJob, 0xe94c) only passes its address.
//
// Types: unk/render.h (ScreenShotAct, Unk_CubemapSet, render-44 section), unk/camera.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/camera.h"        // CameraControl, g_181a770, unk/startup.h (g_1524a70, g_1568970, TSC)
#include "unk/ndlib-io.h"      // sub_0bca4f0, sub_0bca690 (timed settings)
#include "unk/render.h"        // ScreenShotAct g_1a7b960, Unk_RenderOptions, render-44 section

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/screen-shot-ctrl.cpp";

// Render debug options (g_181a770, TU 1279).  Byte / int32 / float fields by offset.
static inline U8&      Ssc_B(uint32_t off)   { return g_181a770[off]; }
static inline int32_t& Ssc_I32(uint32_t off) { return *(int32_t*)(g_181a770 + off); }
static inline float    Ssc_F32(uint32_t off) { return *(const float*)(g_181a770 + off); }
static inline const Unk_RenderOptions* Ssc_Options() { return (const Unk_RenderOptions*)g_181a770; }
// Game interface object (g_1524a70.field_00); bytes +0x2e7d..+0x2e9f.
static inline U8*      Ssc_Game()            { return (U8*)g_1524a70.field_00; }

// Seconds since g_1b76778 (TSC at start-up); same code as icon-manager.cpp's helper [V 0x60f253].
static inline float Ssc_SecondsSinceStart()
{
    uint64_t start = g_1b76778;
    uint64_t ticks = __builtin_ia32_rdtsc() - start;
    uint64_t freq = g_153d958;
    uint64_t secs = ticks / freq;
    return (float)secs + (float)(ticks - secs * freq) / (float)freq;
}

// Render settings saved by Start (0x60e1a0, inlined) and restored by the finish step.  0x18 bytes.
struct Unk_ScreenShotSaved
{
    U8      m_00;        // +0x00 neither saved nor restored
    U8      m_01;        // +0x01 game interface +0x2e85
    U8      m_02;        // +0x02 game interface +0x2e89
    U8      m_03;        // +0x03 game interface +0x2e87
    U8      m_04;        // +0x04 options +0x3ed
    U8      pad_05[3];
    int32_t m_08;        // +0x08 g_1526120 +0x54 (debug render mode, as in ScreenShotAct::sub_0ba41c0)
    float   m_0c;        // +0x0c g_1a85e50 +0x108c
    float   m_10;        // +0x10 g_1a85e50 +0x1090
    float   m_14;        // +0x14 g_1a85e50 +0x1094

    void sub_060e1a0();
    void sub_060e210() const;
};

class Unk_ScreenShotCtrl
{
public:
    enum { kNumSlotForScreenShotStages = 32 };   // [N assert text]; value [V cmp 0x21 at 0x60e894]

    void sub_060e180();
    void sub_060e330(bool loop);
    void Start();
    void sub_060ec70();
    void sub_060ed90();
    void sub_060ee20();
    void sub_060ef30();
    void sub_060f5b0();

    void AddStage(int32_t s) { m_28[m_numStages++] = s; }

    CameraControl*      m_00;          // +0x00 screen-shot camera of a video shot (sub_0ba4490)
    bool                m_08;          // +0x08 toggle request: option +0x472 went from 0 to 1
    U8                  pad_09[3];
    int32_t             m_0c;          // +0x0c samples: 16 / 64 / 256 for options +0x39c 1 / 2 / 3, else 1
    int32_t             m_10;          // +0x10 cleared only
    int32_t             m_14;          // +0x14 tile index (stage 17 loop counter)
    int32_t             m_18;          // +0x18 face / frame / mode index (stage 18 loop counter)
    int32_t             m_1c;          // +0x1c cube-map probes left (stage 21), 1-based entry index
    uint32_t            m_numStages;   // +0x20 [N]
    uint32_t            m_24;          // +0x24 current slot of m_28
    int32_t             m_28[kNumSlotForScreenShotStages];   // +0x28 stage numbers and loop operands
    Unk_ScreenShotSaved m_a8;          // +0xa8
};
static_assert(offsetof(Unk_ScreenShotCtrl, m_numStages) == 0x20, "m_numStages");
static_assert(offsetof(Unk_ScreenShotCtrl, m_a8) == 0xa8, "m_a8");
static_assert(sizeof(Unk_ScreenShotCtrl) == 0xc0, "size");

// @func 0x0060e180
void Unk_ScreenShotCtrl::sub_060e180()
{
    m_numStages = 0;
    m_24 = 0;
    m_00 = NULL;
    m_0c = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
}

// @func 0x0060e1a0
// Saves what sub_060e210 restores.  m_00 is not written.
void Unk_ScreenShotSaved::sub_060e1a0()
{
    U8* const pGame = Ssc_Game();
    m_01 = pGame[0x2e85];
    m_02 = pGame[0x2e89];
    m_03 = pGame[0x2e87];
    m_04 = Ssc_B(0x3ed);
    m_08 = *(const int32_t*)(g_1526120 + 0x54);
    m_0c = *(const float*)(g_1a85e50 + 0x108c);
    m_10 = *(const float*)(g_1a85e50 + 0x1090);
    m_14 = *(const float*)(g_1a85e50 + 0x1094);
}

// @func 0x0060e210
// Restores what Start saved.  The four debug render settings are restored only for a texture
// shot (options +0x20b), the only request that changes them (ScreenShotAct::sub_0ba41c0).
void Unk_ScreenShotSaved::sub_060e210() const
{
    U8* const pGame = Ssc_Game();
    pGame[0x2e85] = m_01;
    pGame[0x2e89] = m_02;
    pGame[0x2e87] = m_03;
    Ssc_B(0x3ed) = m_04;
    if (Ssc_B(0x20b))
    {
        const int32_t duration0 = 0;
        sub_0bca4f0(0x23199838, (int32_t*)(g_1526120 + 0x54), &m_08, 1000, &duration0, 1.0f);
        const int32_t duration1 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x108c), &m_0c, 1000, &duration1, 1.0f);
        const int32_t duration2 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1090), &m_10, 1000, &duration2, 1.0f);
        const int32_t duration3 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1094), &m_14, 1000, &duration3, 1.0f);
    }
}

// @func 0x0060e330
// Appends the tile stages.  With loop set: 6 (tile matrix), [9, 10], 11 (hi-res tile), then
// "17, <slot of the 6>, m_0c" (repeat for m_0c tiles), 15 (stitch).  Without: [9, 10], 12
// (single capture).  9 and 10 are added when options +0x157 is set.
void Unk_ScreenShotCtrl::sub_060e330(bool loop)
{
    if (loop)
    {
        const uint32_t first = m_numStages;
        AddStage(6);
        if (Ssc_B(0x157))
        {
            AddStage(9);
            AddStage(10);
        }
        AddStage(11);
        AddStage(17);
        AddStage(first);
        AddStage(m_0c);
        AddStage(15);
    }
    else
    {
        if (Ssc_B(0x157))
        {
            AddStage(9);
            AddStage(10);
        }
        AddStage(12);
    }
}

// @func 0x0060e3f0
// Builds the stage list for the pending request.  Requests, in order of precedence (option
// bytes; roles INFERRED): +0xdd screen shot (stereo pair first when render mode 6 and game
// +0x2e7d), +0x1fc cube map (six faces), +0x208 cube-map probes (every entry of g_17aaa28),
// +0xec / +0xeb video (+0x134 * +0x13c frames), the toggle m_08, +0x20b texture shot (8 modes).
void Unk_ScreenShotCtrl::Start()
{
    const int32_t samples = Ssc_I32(0x39c);
    g_178c78c[0] = (samples != 0);
    g_1a7b960.m_14 = Ssc_I32(0x100);
    int32_t count;
    if (samples == 1)
        count = 0x10;
    else if (samples == 2)
        count = 0x40;
    else if (samples == 3)
        count = 0x100;
    else
        count = 1;
    m_0c = count;
    m_numStages = 0;
    Ssc_I32(0x108) = 0;

    if (Ssc_B(0xdd))
    {
        if (sub_0aebc90(Ssc_Options()) && Ssc_Game()[0x2e7d])
        {
            // INFERRED: left eye (3), right eye (1, 1, 1, 1, 4), then the stereo stitch (16).
            AddStage(3);
            AddStage(2);
            const bool extra = Ssc_B(0x168);
            if (extra)
            {
                AddStage(7);
                AddStage(8);
            }
            sub_060e330(samples != 0);
            AddStage(1);
            AddStage(1);
            AddStage(1);
            AddStage(1);
            AddStage(4);
            AddStage(2);
            if (extra)
            {
                AddStage(7);
                AddStage(8);
            }
            sub_060e330(samples != 0);
            if (sub_0aebc70(Ssc_Options()))
                AddStage(16);
        }
        else
        {
            AddStage(2);
            if (Ssc_B(0x168))
            {
                AddStage(7);
                AddStage(8);
            }
            sub_060e330(samples != 0);
        }
        AddStage(19);
    }
    else if (Ssc_B(0x1fc))
    {
        g_1a7b960.m_14 = 6;   // cube-map raw output
        AddStage(2);
        AddStage(5);
        sub_060e330(false);
        AddStage(18);
        AddStage(1);          // back to the 5 ...
        AddStage(6);          // ... until m_18 == 6 (faces)
        AddStage(15);
        AddStage(19);
    }
    else if (Ssc_B(0x208))
    {
        g_1a7b960.m_14 = 6;
        AddStage(20);
        AddStage(2);
        AddStage(5);
        AddStage(12);         // no 9 / 10 here, unlike sub_060e330(false)
        AddStage(18);
        AddStage(2);
        AddStage(6);
        AddStage(15);
        AddStage(21);
        AddStage(1);          // back to the 2 while probes are left
        AddStage(19);
    }
    else if (Ssc_B(0xec) || Ssc_B(0xeb))
    {
        m_00 = sub_0ba4490();
        const int32_t frames = Ssc_I32(0x13c) * Ssc_I32(0x134);
        AddStage(2);
        const uint32_t loop = m_numStages;
        AddStage(5);
        if (Ssc_B(0x168))
        {
            AddStage(7);
            AddStage(8);
        }
        sub_060e330(samples != 0 && !Ssc_B(0xec));
        AddStage(18);
        AddStage(loop);
        AddStage(frames);
        AddStage(19);
    }
    else if (m_08)
    {
        AddStage(9);
        AddStage(10);
        AddStage(19);
    }
    else if (Ssc_B(0x20b))
    {
        AddStage(2);
        AddStage(5);
        AddStage(1);
        AddStage(1);
        sub_060e330(samples != 0);
        AddStage(18);
        AddStage(1);
        AddStage(8);          // the eight modes of ScreenShotAct::sub_0ba41c0
        AddStage(19);
    }
    RECON_ASSERT(m_numStages <= kNumSlotForScreenShotStages,
                 "m_numStages <= kNumSlotForScreenShotStages", s_file, "Start", 0x114);

    m_24 = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
    g_1a7b960.m_0c = 0;

    m_a8.sub_060e1a0();   // inlined [V 0x60e8f8..0x60e960]

    if (!m_08)
    {
        U8* const pGame = Ssc_Game();
        if (!Ssc_B(0xe8))
            Ssc_B(0x3ed) = 1;
        if (!Ssc_B(0xe5))
        {
            pGame[0x2e85] = 1;
            pGame[0x2e89] = 1;
            pGame[0x2e87] = 1;
        }
        if (!(Ssc_B(0xe1) || Ssc_B(0xe6)))
            ((U8*)g_156abf0)[0xa9] = 0;
    }
    Ssc_B(0x148) = 1;
}

// @func 0x0060ec70
// Finish (stage 19): release the camera, clear every request and restore the saved settings.
void Unk_ScreenShotCtrl::sub_060ec70()
{
    m_numStages = 0;
    if (m_00)
    {
        Unk_ProcessFrames time;
        time.m_value = 0;
        m_00->vf_1c8(time, 2);
        m_00->vf_1c0();
    }
    m_00 = NULL;
    if (Ssc_B(0x208))
    {
        Unk_CubemapSet* const pSet = g_17aaa28;
        if (pSet)
            sub_0ac6fc0(pSet, (Unk_GfxDevice*)sub_0b3a610());
    }
    Ssc_B(0x6e9) = 1;
    Ssc_B(0xdd) = 0;
    Ssc_B(0x1fc) = 0;
    Ssc_B(0x208) = 0;
    Ssc_B(0xeb) = 0;
    Ssc_B(0xec) = 0;
    g_1a7b960.m_0c = 0;
    ((U8*)g_156abf0)[0xa9] = 1;
    ((U8*)&g_1568970)[0xa] = 1;
    g_178c78c[0] = 0;
    *(int32_t*)(g_178c78c + 4) = 0;
    g_17aa770.m_face = -1;
    m_a8.sub_060e210();
    Ssc_B(0x148) = 0;
    Ssc_B(0x20b) = 0;
}

// @func 0x0060ed90
// Stage 5 (also inlined into the update): select the face / frame / mode m_18 and restart the
// tile counter.  sub_0ba3ce0 gets rdi = &g_1a7b960, esi = m_18, which it does not read [V 0x60eda9].
void Unk_ScreenShotCtrl::sub_060ed90()
{
    if (Ssc_B(0x1fc))
    {
        sub_0ba3ce0();
        g_17aa770.m_face = ((uint32_t)m_18 < 6) ? m_18 : -1;
    }
    else if (Ssc_B(0xec) || Ssc_B(0xeb))
        g_1a7b960.sub_0ba3e20(m_18);
    else if (Ssc_B(0x20b))
        g_1a7b960.sub_0ba41c0(m_18);
    m_14 = 0;
}

// @func 0x0060ee20
// Stage 12: one capture of the current request.
void Unk_ScreenShotCtrl::sub_060ee20()
{
    ((U8*)&g_1568970)[0xa] = 0;
    if (Ssc_B(0x1fc))
    {
        const Unk_CubemapEntry* pEntry = NULL;
        if (Ssc_B(0x208) && g_17aaa28->m_numCubemaps != 0)
            pEntry = &g_17aaa28->m_entries[m_1c - 1];
        // UNRESOLVED: pEntry is passed in rdx [V 0x60ee6d], but ScreenShotAct::sub_0ba3d00 as
        // reconstructed (screen-shot.cpp) takes the face only and never reads rdx [V abi].
        (void)pEntry;
        g_1a7b960.sub_0ba3d00(m_18);
        return;
    }
    if (Ssc_B(0xec) || Ssc_B(0xeb))
    {
        g_1a7b960.sub_0ba3e50(m_18, !Ssc_B(0xec));
        return;
    }
    if (sub_0aebc70(Ssc_Options()))
    {
        g_1a7b960.sub_0ba4160(Ssc_I32(0x6a8) == 0);
        return;
    }
    if (Ssc_B(0x20b))
    {
        g_1a7b960.sub_0ba4310(m_18, true);
        return;
    }
    g_1a7b960.TakeAScreenShot(Ssc_Game()[0x2e9f] != 0);
}

// @func 0x0060ef30
// Per-frame update: start on a new request, else run the current stage.
void Unk_ScreenShotCtrl::sub_060ef30()
{
    static bool s_prevToggle = Ssc_B(0x472);
    m_08 = Ssc_B(0x472) ? !s_prevToggle : false;

    const bool shot     = Ssc_B(0xdd);
    const bool cubeMap  = Ssc_B(0x1fc);
    const bool probes   = Ssc_B(0x208);
    const bool texShot  = Ssc_B(0x20b);
    const bool video    = Ssc_B(0xeb);
    const bool videoInt = Ssc_B(0xec);   // video with an interval (options +0x144 seconds) [I]
    const bool request  = m_08 || shot || cubeMap || probes || texShot || video || videoInt;

    if (m_numStages == 0)
    {
        if (request)
            Start();
    }
    else
    {
        switch (m_28[m_24])
        {
        case 0:
            if (request)
                Start();
            break;
        case 1:
        case 7:
        case 8:
        case 10:
            m_24++;
            break;
        case 2:
        {
            m_24++;
            m_10 = 0;
            Unk_Vec4f pos;
            if (m_1c != 0)
                pos = *g_17aaa28->m_entries[m_1c - 1].m_pos;
            else
                pos = *(const Unk_Vec4f*)((const U8*)sub_0aa82a0(0) + 0x230);
            g_17aa770.m_pos = pos;
            break;
        }
        case 3:
            Ssc_I32(0x6a8) = 0;
            g_1a7b960.sub_0ba2c40(true);
            m_24++;
            break;
        case 4:
            Ssc_I32(0x6a8) = 1;
            g_1a7b960.sub_0ba2c40(false);
            m_24++;
            break;
        case 5:
            sub_060ed90();   // inlined [V 0x60f08c..0x60f0c2]
            m_24++;
            break;
        case 6:
            ((Unk_173f590Ssc*)g_173f590)->vf_40(false);
            g_1a7b960.sub_0ba3fb0(m_0c, m_14);
            m_24++;
            break;
        case 9:
            // Waits: nothing in the image advances past this stage [V: m_24 is written only
            // by this TU].
            break;
        case 11:
        {
            g_1a7b960.sub_0ba40c0(m_14);
            const int32_t passes = Ssc_I32(0x3a0);
            if (passes != 0 && m_14 == passes - 1)
            {
                ((U8*)g_156abf0)[0xa9] = 1;
                ((U8*)&g_1568970)[0xa] = 1;
            }
            else
                m_24++;
            break;
        }
        case 12:
            sub_060ee20();
            if (Ssc_B(0xe1))
                Ssc_I32(0x108)++;
            else
                m_24++;
            break;
        case 13:
            g_1a7b960.sub_0ba40c0(m_14);
            m_14++;
            m_24++;
            break;
        case 14:
            if (cubeMap)
                g_1a7b960.sub_0ba3d00(m_18);   // UNRESOLVED: rdx = 0 is passed as well [V 0x60f1a0]
            else if (video || videoInt)
                g_1a7b960.sub_0ba3e50(m_18, !videoInt);
            m_18++;
            m_24++;
            break;
        case 15:
            if (cubeMap)
                sub_0bab820(&g_1a7b960, &g_17aaa28->m_entries[m_1c - 1]);
            else
            {
                if (video)
                {
                    g_1a7b960.sub_0ba3e50(m_18, false);
                    g_1a7b960.sub_0ba3bd0(m_0c, true);
                }
                else if (texShot)
                {
                    g_1a7b960.sub_0ba4310(m_18, false);
                    g_1a7b960.sub_0ba3bd0(m_0c, true);
                }
                else
                    g_1a7b960.sub_0ba3bd0(m_0c, false);
            }
            ((Unk_173f590Ssc*)g_173f590)->vf_40(true);
            m_14 = 0;
            m_18 = 0;
            m_24++;
            break;
        case 16:
            g_1a7b960.sub_0ba3be0(false);
            m_24++;
            break;
        case 17:
            // Loop: m_28[m_24 + 1] slot to go back to, m_28[m_24 + 2] count of m_14.
            m_14++;
            if (m_14 == m_28[m_24 + 2])
                m_24 += 3;
            else
                m_24 = m_28[m_24 + 1];
            break;
        case 18:
            // Loop on m_18; with videoInt one step per options +0x144 seconds.
            if (videoInt)
            {
                static float s_lastTime = Ssc_SecondsSinceStart();
                const float now = Ssc_SecondsSinceStart();
                if (now - s_lastTime >= Ssc_F32(0x144))
                {
                    m_18++;
                    s_lastTime = now;
                }
            }
            else
                m_18++;
            if (m_18 == m_28[m_24 + 2])
                m_24 += 3;
            else
                m_24 = m_28[m_24 + 1];
            break;
        case 19:
            sub_060ec70();
            break;
        case 20:
            m_1c = g_17aaa28->m_numCubemaps;
            Ssc_B(0x1fc) = 1;
            m_24++;
            break;
        case 21:
            // Next probe: back to m_28[m_24 + 1] while probes are left.
            if (--m_1c == 0)
                m_24 += 2;
            else
            {
                Ssc_B(0x1fc) = 1;
                m_24 = m_28[m_24 + 1];
            }
            break;
        default:
            break;
        }
    }
    s_prevToggle = Ssc_B(0x472);
}

// @func 0x0060f5b0
// Per-frame entry, called by RenderFrameJob on g_15fa270 [V 0xe957].  The caller also passes
// rsi = &g_177f750 +0x18, which is never read [V abi].
// UNRESOLVED: the result of sub_0aa82a0(0) (render camera 0) is discarded; the reason for the
// call when options +0x140 is set is not visible in the code.
void Unk_ScreenShotCtrl::sub_060f5b0()
{
    if (Ssc_B(0x140))
        sub_0aa82a0(0);
    sub_060ef30();
}
