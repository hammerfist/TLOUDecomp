// screen-shot-ctrl.cpp
//
// TU 605 (0x60e180..0x60f5de, 10 functions; 8 reconstructed here).  Reconstruction by
// o55-ghud-1.  Original path (assert file string in Start, 0x60e8aa):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/screen-shot-ctrl.cpp
//
// Game-side driver of the engine's screen-shot controller (ScreenShotAct g_1a7b960,
// shared/src/ndlib/render/util/screen-shot.cpp).  Start builds a small program of stage codes
// in m_stages (at most kNumSlotForScreenShotStages = 32 [N assert text]); the per-frame update
// (0x60ef30, called from RenderFrameJob through 0x60f5b0) executes one stage per frame.  Stage
// codes seen in the code: 6 set tile matrix, 11 hi-res tile, 12 take the shot, 15 stitch,
// 17 loop (operands: target index, count), 19 finish, 9 / 10 (g_181a770 +0x157); roles INFERRED.
// The render settings that a capture changes are saved before and restored after it
// (Unk_ScreenShotSaved).  Class and member names are placeholders except Start [N].
//
// Not reconstructed (claims released):
//   * 0x60e3f0 Start [N assert function name]: it stores the return value of sub_0ba4490 (and
//     so of sub_0749c20) as the camera, but both are declared and reconstructed as void
//     (screen-shot.cpp, camera.h).  Needs those declarations fixed first.
//   * 0x60ef30 per-frame update (22-way stage switch, jump table 0x10fbc80): calls Start, and
//     the listener g_173f590 through vtable slot +0x40 (declared only ad hoc, with one slot,
//     in common-drawscript-init.cpp).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // g_1524a70, g_1568970, sub_0b3a610
#include "unk/ndlib-io.h"    // sub_0bca4f0, sub_0bca690
#include "unk/level.h"       // g_181a770
#include "unk/camera.h"      // CameraControl
#include "unk/dmenu.h"       // g_156abf0
#include "unk/render.h"      // ScreenShotAct g_1a7b960, g_1526120, g_1a85e50, g_178c78c, g_17aaa28

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Bytes of the render settings block g_181a770 (offsets [V] at the uses).
static inline U8& Setting(U32 off) { return g_181a770[off]; }
static inline bool Flag(U32 off) { return UNK_AT(bool, g_181a770, off); }

// Bytes of the game interface object (g_1524a70.field_00) [V 0x60e1aa..0x60e1bc].
static inline U8& GameIfaceByte(U32 off) { return UNK_AT(U8, g_1524a70.field_00, off); }

// Settings saved around a capture, 0x18 bytes at +0xa8 of the controller [V 0x60e1a0].
struct Unk_ScreenShotSaved
{
    U8    pad_00;
    U8    m_01;   // +0x01 [V] game iface +0x2e85
    U8    m_02;   // +0x02 [V] game iface +0x2e89
    U8    m_03;   // +0x03 [V] game iface +0x2e87
    U8    m_04;   // +0x04 [V] g_181a770 +0x3ed
    U8    pad_05[3];
    I32   m_08;   // +0x08 [V] g_1526120 +0x54
    float m_0c;   // +0x0c [V] g_1a85e50 +0x108c
    float m_10;   // +0x10 [V] g_1a85e50 +0x1090
    float m_14;   // +0x14 [V] g_1a85e50 +0x1094

    void Save();      // 0x60e1a0
    void Restore();   // 0x60e210
};

enum { kNumSlotForScreenShotStages = 32 };   // [N assert text] value from 'cmp eax, 0x21' (0x60e894)

// The controller (file-local overlay: other TUs only pass its address; RenderFrameJob calls
// 0x60f5b0 with it).
class Unk_ScreenShotCtrl
{
public:
    Unk_ScreenShotCtrl();
    void sub_060e330(bool withTiles);
    void Start();            // 0x60e3f0, not reconstructed
    void sub_060ec70();
    void sub_060ed90();
    void sub_060ee20();
    void sub_060ef30();      // not reconstructed
    void sub_060f5b0();

    CameraControl*      m_camera;                               // +0x00 [V] from sub_0ba4490 in Start
    bool                m_08;                                   // +0x08 [V] written by 0x60ef30
    U8                  pad_09[3];
    I32                 m_0c;                                   // +0x0c [V] hi-res passes (1, 16, 64, 256)
    I32                 m_10;                                   // +0x10 [V]
    I32                 m_14;                                   // +0x14 [V] tile / loop counter
    I32                 m_18;                                   // +0x18 [V] index passed to g_1a7b960
    I32                 m_1c;                                   // +0x1c [V] cubemap number (1-based)
    U32                 m_numStages;                            // +0x20 [N assert text]
    U32                 m_curStage;                             // +0x24 [V]
    U32                 m_stages[kNumSlotForScreenShotStages];  // +0x28 [V]
    Unk_ScreenShotSaved m_saved;                                // +0xa8 [V]
};

// @func 0x0060e180 sym=_ZN18Unk_ScreenShotCtrlC2Ev
// No callers (the instance's constructor is inlined elsewhere).  m_08 is not set.
Unk_ScreenShotCtrl::Unk_ScreenShotCtrl()
{
    m_numStages = 0;
    m_curStage = 0;
    m_camera = NULL;
    m_0c = 0;
    m_10 = 0;
    m_14 = 0;
    m_18 = 0;
}

// @func 0x0060e1a0 sym=_ZN19Unk_ScreenShotSaved4SaveEv
void Unk_ScreenShotSaved::Save()
{
    m_01 = GameIfaceByte(0x2e85);
    m_02 = GameIfaceByte(0x2e89);
    m_03 = GameIfaceByte(0x2e87);
    m_04 = Setting(0x3ed);
    m_08 = UNK_AT(I32, g_1526120, 0x54);
    m_0c = UNK_AT(float, g_1a85e50, 0x108c);
    m_10 = UNK_AT(float, g_1a85e50, 0x1090);
    m_14 = UNK_AT(float, g_1a85e50, 0x1094);
}

// @func 0x0060e210 sym=_ZN19Unk_ScreenShotSaved7RestoreEv
// The render-setting values go back through timed settings (priority 1000, blend 1.0) only
// when g_181a770 +0x20b is set.
void Unk_ScreenShotSaved::Restore()
{
    U8* pIface = (U8*)g_1524a70.field_00;   // loaded once [V 0x60e228]
    pIface[0x2e85] = m_01;
    pIface[0x2e89] = m_02;
    pIface[0x2e87] = m_03;
    Setting(0x3ed) = m_04;
    if (Setting(0x20b)) {
        const I32 duration0 = 0;
        sub_0bca4f0(0x23199838, (I32*)(g_1526120 + 0x54), &m_08, 1000, &duration0, 1.0f);
        const I32 duration1 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x108c), &m_0c, 1000, &duration1, 1.0f);
        const I32 duration2 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1090), &m_10, 1000, &duration2, 1.0f);
        const I32 duration3 = 0;
        sub_0bca690(0x23199838, (float*)(g_1a85e50 + 0x1094), &m_14, 1000, &duration3, 1.0f);
    }
}

// @func 0x0060e330 sym=_ZN18Unk_ScreenShotCtrl11sub_060e330Eb
// Appends the capture stages: with tiles, a loop over m_0c tiles (6 [9 10] 11 17 <start>
// <count> 15); otherwise ([9 10] 12).  Out-of-line copy (no callers); Start inlines it.
void Unk_ScreenShotCtrl::sub_060e330(bool withTiles)
{
    if (withTiles) {
        U32 loopStart = m_numStages;
        m_stages[m_numStages++] = 6;
        if (Setting(0x157)) {
            m_stages[m_numStages++] = 9;
            m_stages[m_numStages++] = 10;
        }
        m_stages[m_numStages++] = 11;
        m_stages[m_numStages++] = 17;
        m_stages[m_numStages++] = loopStart;
        m_stages[m_numStages++] = m_0c;
        m_stages[m_numStages++] = 15;
    } else {
        if (Setting(0x157)) {
            m_stages[m_numStages++] = 9;
            m_stages[m_numStages++] = 10;
        }
        m_stages[m_numStages++] = 12;
    }
}

// @func 0x0060ec70 sym=_ZN18Unk_ScreenShotCtrl11sub_060ec70Ev
// Stage 19: end of the capture.  Releases the camera, finishes a cubemap set, clears the
// request flags and restores the saved settings.
void Unk_ScreenShotCtrl::sub_060ec70()
{
    m_numStages = 0;
    if (m_camera) {
        Unk_ProcessFrames time;
        time.m_value = 0;
        m_camera->vf_1c8(time, 2);
        m_camera->vf_1c0();
    }
    m_camera = NULL;
    if (Setting(0x208)) {
        Unk_CubemapSet* pSet = g_17aaa28;
        if (pSet)
            sub_0ac6fc0(pSet, sub_0b3a610());
    }
    Setting(0x6e9) = 1;
    Setting(0xdd) = 0;
    Setting(0x1fc) = 0;
    Setting(0x208) = 0;
    Setting(0xeb) = 0;
    Setting(0xec) = 0;
    g_1a7b960.m_0c = 0;
    UNK_AT(U8, g_156abf0, 0xa9) = 1;
    UNK_AT(U8, &g_1568970, 0xa) = 1;
    g_178c78c[0] = 0;
    UNK_AT(I32, g_178c78c, 4) = 0;
    UNK_AT(I32, &g_17aa770, 0) = -1;
    m_saved.Restore();
    Setting(0x148) = 0;
    Setting(0x20b) = 0;
}

// @func 0x0060ed90 sym=_ZN18Unk_ScreenShotCtrl11sub_060ed90Ev
// Per-shot setup by capture kind (cubemap, video / texture (+0xeb / +0xec), +0x20b); clears
// m_14.  The update inlines the same code for stage 5.
void Unk_ScreenShotCtrl::sub_060ed90()
{
    if (Setting(0x1fc)) {
        // UNRESOLVED: the image passes (&g_1a7b960, m_18); sub_0ba3ce0 reads neither and is
        // declared (screen-shot.cpp) without parameters.
        sub_0ba3ce0();
        UNK_AT(I32, &g_17aa770, 0) = (U32)m_18 < 6 ? m_18 : -1;
    } else if (Flag(0xec) || Flag(0xeb)) {
        g_1a7b960.sub_0ba3e20(m_18);
    } else if (Setting(0x20b)) {
        g_1a7b960.sub_0ba41c0(m_18);
    }
    m_14 = 0;
}

// @func 0x0060ee20 sym=_ZN18Unk_ScreenShotCtrl11sub_060ee20Ev
// Stage 12: take the shot of the current kind.
void Unk_ScreenShotCtrl::sub_060ee20()
{
    UNK_AT(U8, &g_1568970, 0xa) = 0;
    if (Setting(0x1fc)) {
        // UNRESOLVED: the image also passes a third argument: NULL, or (when g_181a770 +0x208
        // and g_17aaa28->m_numCubemaps != 0) &g_17aaa28->m_entries[m_1c - 1].  sub_0ba3d00
        // does not read it [V abi] and is declared (screen-shot.cpp) with one parameter.
        g_1a7b960.sub_0ba3d00(m_18);
        return;
    }
    if (Flag(0xec) || Flag(0xeb)) {
        g_1a7b960.sub_0ba3e50(m_18, Setting(0xec) == 0);
        return;
    }
    if (sub_0aebc70((const Unk_RenderOptions*)g_181a770)) {
        g_1a7b960.sub_0ba4160(UNK_AT(I32, g_181a770, 0x6a8) == 0);
        return;
    }
    if (Setting(0x20b)) {
        g_1a7b960.sub_0ba4310(m_18, true);
        return;
    }
    g_1a7b960.TakeAScreenShot(UNK_AT(bool, g_1524a70.field_00, 0x2e9f));
}

// @func 0x0060f5b0 sym=_ZN18Unk_ScreenShotCtrl11sub_060f5b0Ev
// Called by RenderFrameJob (0xe5d0).
void Unk_ScreenShotCtrl::sub_060f5b0()
{
    if (Setting(0x140))
        sub_0aa82a0(0);
    sub_060ef30();
}
