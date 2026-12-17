// unk/game-hud.h: shared declarations of the game HUD (t1ps4/src/game/render/gui/).  Owner: render-50.
// The hud class itself (Unk_GameHud) and the element views are in unk/render.h (render-50 section);
// this header adds the HUD game state, which needs unk/game-net.h (Unk_HudInteractRecord, BoundFrame).
#ifndef UNK_GAME_HUD_H
#define UNK_GAME_HUD_H

#include <stddef.h>
#include <stdint.h>

#include "unk/game-net.h"   // Unk_HudInteractRecord, BoundFrame
#include "unk/render.h"     // Unk_Vec4f, Unk_GameHud
#include "unk/state-script.h"   // Unk_ScriptPointer

// ---------------------------------------------------------------------------
// HudGameState [N] (hud.cpp; read by the HUD element TUs, e.g. TU 612; hud-misc.cpp and
// hud-inventory.cpp still read it through byte offsets).  Layout [V] from the constructor 0x612f50
// and the accessors in hud.cpp.
// ---------------------------------------------------------------------------
struct HudEventRec                 // five at +0x1074 (0x34 bytes) [V 0x612f50]
{
    int32_t  m_00;                 // +0x00 [V 0x611e1c] fields +0x00..+0x30 written by sub_0611be0
    int32_t  m_04;
    int32_t  m_08;
    int32_t  m_0c;
    int32_t  m_10;                 // +0x10 frame when raised (Clock::m_frame); cleared by the constructor
    int32_t  m_14;                 // +0x14 frame when it ends (raise + duration * 300)
    int32_t  m_18;                 // +0x18 frame
    uint32_t m_1c;                 // +0x1c item word +0 (0 without item)
    uint16_t m_20;                 // +0x20 item half-word +4; cleared by the constructor
    uint8_t  pad_22[2];
    int32_t  m_24;                 // +0x24 [V 0x611bd5] (5 when there is no event)
    int32_t  m_28;                 // +0x28
    uint8_t  m_2c;                 // +0x2c [V 0x611ba6]
    uint8_t  m_2d;                 // +0x2d [V 0x611b9b]
    uint8_t  pad_2e[2];
    int32_t  m_30;                 // +0x30 [V 0x611b72] type

    HudEventRec() : m_10(0), m_14(0), m_18(0), m_1c(0), m_20(0) {}   // inlined in 0x612f50 [V 0x6131d2]
};

struct HudRec1758                  // six at +0x1758 (8 bytes) [V 0x6132e2]
{
    uint8_t pad_00[4];
    int32_t m_04;

    HudRec1758() : m_04(0) {}
};

struct HudRec25b4                  // four at +0x25b4 (0x10 bytes) [V 0x6129a0]
{
    uint16_t m_00;
    uint16_t m_02;
    uint16_t m_04;
    uint8_t  pad_06[2];
    int32_t  m_08;                 // 0 = free
    uint8_t  m_0c;
    uint8_t  pad_0d[3];
};

// INFERRED: 32-byte value copied whole by sub_0612a30 (one ymm load / store).  4-byte aligned:
// it sits at HudGameState +0x25fc [V 0x612aa3] and is read from layout records at +0x1c.
struct HudMsg32
{
    uint32_t m[8];   // 4-byte aligned: HudGameState keeps one at +0x25fc [V 0x612f50 BoundFrame at +0x2650]
};

struct HudGameState
{
    static const uint32_t kMaxListenModeAllies = 8;   // [N] assert text; value [V 0x612b80]

    float                 m_00;            // +0x0000 [V 0x6106d7]
    int32_t               m_04;            // +0x0004 [V 0x610e27]
    float                 m_08;            // +0x0008
    float                 m_0c;            // +0x000c
    float                 m_10;            // +0x0010
    float                 m_14;            // +0x0014 [V] 960 by default
    float                 m_18;            // +0x0018 [V] 540 by default
    uint8_t               m_1c;            // +0x001c
    uint8_t               pad_1d[0x5c1 - 0x1d];
    uint8_t               m_5c1;           // +0x05c1 [V 0x6107b7]
    uint8_t               pad_5c2[2];
    int32_t               m_5c4;           // +0x05c4 [V 0x6107cd]
    int32_t               m_5c8;           // +0x05c8
    float                 m_5cc;           // +0x05cc
    float                 m_5d0;           // +0x05d0 0..1 [V 0x610e6b]
    uint8_t               pad_5d4[4];
    int32_t               m_5d8;           // +0x05d8
    int32_t               m_5dc;           // +0x05dc
    uint8_t               pad_5e0[0x10];
    Unk_HudInteractRecord m_records[14];   // +0x05f0 interaction icons; 6..13 are one group of 8 [V]
    int32_t               m_1070;          // +0x1070
    HudEventRec           m_events[5];     // +0x1074 pickup events [I]
    int32_t               m_numEvents;     // +0x1178 [V 0x611b69]
    uint8_t               m_117c;          // +0x117c
    uint8_t               m_117d;          // +0x117d
    uint8_t               pad_117e[2];
    float                 m_1180;          // +0x1180 float [V 0x6266d9, 0x60fe1c]
    uint8_t               pad_1184[4];
    int32_t               m_1188;          // +0x1188
    int32_t               m_118c;          // +0x118c [V 0x6107f7]
    int32_t               m_1190;          // +0x1190
    int32_t               m_1194;          // +0x1194 (100 by default)
    int32_t               m_1198;          // +0x1198
    float                 m_119c;          // +0x119c
    int32_t               m_11a0;          // +0x11a0
    int32_t               m_11a4;          // +0x11a4
    float                 m_11a8;          // +0x11a8 [V 0x610847]
    float                 m_11ac;          // +0x11ac
    float                 m_11b0;          // +0x11b0
    int32_t               m_11b4;          // +0x11b4 [V 0x610857]
    int32_t               m_11b8;          // +0x11b8
    int32_t               m_11bc;          // +0x11bc
    int32_t               m_11c0;          // +0x11c0
    uint8_t               m_11c4;          // +0x11c4 [V 0x610877]
    uint8_t               pad_11c5[0xf];
    float                 m_11d4;          // +0x11d4 [V 0x612997]
    int32_t               m_11d8;          // +0x11d8 count of m_11e0 / m_1220 [V 0x612c30]
    uint8_t               pad_11dc[4];
    Unk_Vec4f             m_11e0[4];       // +0x11e0
    float                 m_1220[4];       // +0x1220
    int32_t               m_numListenModeAllies;   // +0x1230 [N] (signed compare [V 0x612bc5])
    uint8_t               pad_1234[0xc];
    Unk_Vec4f             m_listenModeAllies[kMaxListenModeAllies];   // +0x1240 [V 0x612b80]
    uint8_t               pad_12c0[0x1358 - 0x12c0];
    int32_t               m_buttonIds[10];        // +0x1358 (kMaxHudButtons [N] = 10 [V])
    BoundFrame            m_buttonFrames[10];     // +0x1380
    uint8_t               pad_1740[8];
    int32_t               m_1748;          // +0x1748 [V] -1
    uint8_t               pad_174c[8];
    uint8_t               m_1754;          // +0x1754 [V] 0
    uint8_t               pad_1755[3];
    HudRec1758            m_1758[6];       // +0x1758
    uint8_t               pad_1788[0x25b4 - 0x1788];
    HudRec25b4            m_25b4[4];       // +0x25b4
    uint16_t              m_25f4;          // +0x25f4 [V 0x612aab]
    uint8_t               pad_25f6[2];
    int32_t               m_25f8;          // +0x25f8 0 = no message shown [I]
    HudMsg32              m_25fc;          // +0x25fc
    float                 m_261c;          // +0x261c time (seconds) of the last message [I]
    int32_t               m_2620;          // +0x2620
    uint8_t               m_2624;          // +0x2624
    uint8_t               pad_2625[3];
    uint16_t              m_2628;          // +0x2628 [V 0x612b25]
    uint16_t              m_262a;          // +0x262a
    uint16_t              m_262c;          // +0x262c
    uint8_t               pad_262e[2];
    float                 m_2630;          // +0x2630 time (seconds)
    int32_t               m_2634;          // +0x2634
    int32_t               m_2638;          // +0x2638
    int32_t               m_263c;          // +0x263c
    uint8_t               m_2640;          // +0x2640
    uint8_t               pad_2641[0x2650 - 0x2641];
    BoundFrame            m_2650;          // +0x2650
    uint8_t               pad_26b0[0x10];
    int32_t               m_26c0;          // +0x26c0
    int32_t               m_tutorial;      // +0x26c4 index of the last unlocked tutorial message [V 0x610b02]
    uint8_t               pad_26c8[8];

    HudGameState();                        // 0x612f50
};
static_assert(sizeof(HudGameState) == 0x26d0, "HudGameState size");   // two in a static array [V 0x60f630]


// ---------------------------------------------------------------------------
// TU 608 (src/unsorted/tu_0608.cpp): HUD element of vtable 0x14c7ac8 driven by a DC record (the
// script symbol given to the constructor).  Slots: D2 0x615ce0, D0 0x615cf0, +0x10 0x614b40,
// +0x18 0x614f30, the base's empties +0x20..+0x38, +0x40 0x614f10, +0x48 0x614a50 (extra).
// Roles INFERRED.
// ---------------------------------------------------------------------------
struct Unk_HudFrameTex                  // 0x20 bytes, one per DC frame [V 0x6149dd, 0x614abc]
{
    Unk_HudTexRef m_a;                  // +0x00 {0, 0, -1} by default
    Unk_HudTexRef m_b;                  // +0x0c {0, 0, -1} by default
    uint64_t      m_18;                 // +0x18 not initialised; copied from the DC entry +0x08

    Unk_HudFrameTex()
    {
        m_a.m_words[0] = 0;
        m_a.m_words[1] = 0;
        m_a.m_index = 0xffffffffu;
        m_b.m_words[0] = 0;
        m_b.m_words[1] = 0;
        m_b.m_index = 0xffffffffu;
    }
};
static_assert(sizeof(Unk_HudFrameTex) == 0x20, "HUD frame texture stride");
class Unk_Hud14c7ac8 : public Unk_NdHudElement
{
public:
    explicit Unk_Hud14c7ac8(uint32_t symbolId);   // 0x614850
    virtual ~Unk_Hud14c7ac8();          // 0x615ce0 (empty); D0 0x615cf0
    virtual void vf_10();               // +0x10 0x614b40 (not reconstructed)
    virtual void Draw(void* pBatch);   // +0x18 0x614f30 (not reconstructed)
    virtual bool vf_40();         // +0x40 0x614f10 active while m_88 > 0
    virtual void vf_48();               // +0x48 0x614a50 resolves the frame materials

    // +0x20 / +0x28 DC record +0x00 / +0x08 [V], in the base's +0x20 padding (merge: accessors keep offsets).
    void*& Field20() { return *(void**)&pad_20[0]; }
    void*& Field28() { return *(void**)&pad_20[8]; }
    uint32_t          m_40;             // +0x40 [V] the symbol id
    uint8_t           pad_44[4];
    Unk_ScriptPointer m_48;             // +0x48 the DC record
    Unk_HudFrameTex*  m_60;             // +0x60 one per DC frame (max(count, 1))
    uint8_t           m_68[8];          // +0x68 [V] 0
    float             m_70;             // +0x70 [V] 1 / DC +0x14 (0 when that is not above 0.001)
    uint8_t           pad_74[4];
    uint64_t          m_78;             // +0x78 [V] 0
    float             m_80;             // +0x80 [V] 1
    float             m_84;             // +0x84 [V] 1
    float             m_88;             // +0x88 [V] 0
    float             m_8c;             // +0x8c [V] 1
    uint8_t           m_90[0x10];       // +0x90 [V] 0
};


// TU 617 (src/unsorted/tu_0617.cpp): event element of vtable 0x14c7dd8 (element bit 0x400).  Its
// draw dispatches HudGameState::m_events[0] by type to slots +0x48..+0x78.  Roles INFERRED.
class Unk_Hud14c7dd8 : public Unk_NdHudElement
{
public:
    Unk_Hud14c7dd8();                   // 0x621f40
    virtual ~Unk_Hud14c7dd8();          // 0x625910 (empty); D0 0x625920
    virtual void vf_10();               // +0x10 0x621f80
    virtual void Draw(void* pWin);     // +0x18 0x622330
    virtual void vf_30(void* pWin);     // +0x30 0x6222a0
    virtual void vf_38();               // +0x38 0x621f70 empty
    virtual void vf_48(HudEventRec* pEv);              // +0x48 0x623820 type 5
    virtual void vf_50(HudEventRec* pEv);              // +0x50 0x624340 type 4
    virtual void vf_58(HudEventRec* pEv);              // +0x58 0x6240c0 type 6
    virtual void vf_60(HudEventRec* pEv);              // +0x60 0x623d60 type 6, slot +0x30
    virtual void vf_68(void* pWin, HudEventRec* pEv);  // +0x68 0x622790 type 1 (not reconstructed)
    virtual void vf_70(HudEventRec* pEv);              // +0x70 0x622420 type 3
    virtual void vf_78(HudEventRec* pEv);              // +0x78 0x623670 type 2

};

// ---------------------------------------------------------------------------
// render-44: the element classes of hud-misc.cpp (TU 622, render-46), moved here unchanged so that
// hud.cpp's ReadConfigFile (0x611f10) can construct them (only the first comment of
// Unk_HudMiscElement was reworded: it is no longer file-local).  Functions, vtables and per-class
// notes stay in hud-misc.cpp.
// ---------------------------------------------------------------------------
// Overlay.  INFERRED: every constructor here stores the same values at +0x08..+0x14,
// +0x1c and +0x30 (and then overrides +0x08 / +0x0c), so these fields and this constructor
// probably belong to Unk_NdHudElement itself, whose declaration (render.h) ends at +0x1c.
// render-44: 16-byte aligned so that sizeof matches the operator new sizes in ReadConfigFile
// (0x1e0 HudT1DamageSprites, 0x50 Unk_Hud14c81a0 / 14c83d0 / 14c8428, 0x60 Unk_Hud14c81f8 / 14c8258 /
// 14c82b8) [V 0x612220, 0x61229c, 0x6124ee, 0x61250a, 0x6122c8].  INFERRED: the original m_30 is an
// aligned vector.  Offsets are unchanged.
class __attribute__((aligned(16))) Unk_HudMiscElement : public Unk_NdHudElement
{
public:
    Unk_HudMiscElement()
    {
        m_08 = 0xffffffffu;
        m_0c = 1;
        m_10 = 0;
        m_14 = 0;
        m_1c = 0;
        m_30.m[0] = 1.0f;
        m_30.m[1] = 1.0f;
        m_30.m[2] = 1.0f;
        m_30.m[3] = 1.0f;
    }

};
static_assert(sizeof(Unk_HudMiscElement) == 0x40, "Unk_HudMiscElement size");

struct Unk_HudDamageEntry
{
    Unk_HudDamageEntry();
    int32_t m_start;   // +0x00 frame stamp; 0xc0000000 = never
    int32_t m_hold;    // +0x04 frames at full alpha
    int32_t m_fade;    // +0x08 frames of fade-out
};

class HudT1DamageSprites : public Unk_HudMiscElement
{
public:
    explicit HudT1DamageSprites(const uint8_t* pLayout);
    virtual ~HudT1DamageSprites();
    virtual void vf_10();
    virtual void Draw(void* p);
    void sub_063a3a0(const int32_t* pHold, const int32_t* pFade);

    // Bit i lives in word 1 - i / 64 [V 0x63a27d].
    bool TestBit(uint32_t i) const { return ((m_bits[1 - (i >> 6)] >> (i & 63)) & 1) != 0; }

    uint64_t           m_bits[2];      // +0x40
    Unk_HudDamageEntry m_entries[32];  // +0x50
    int32_t            m_cursor;       // +0x1d0 last written entry; NOT initialised by the constructor
    int32_t            m_count;        // +0x1d4 sprites in the layout list
};
static_assert(sizeof(HudT1DamageSprites) == 0x1e0, "HudT1DamageSprites size");   // was 0x1d8 (render-44)

class Unk_Hud14c8148 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c8148();
    virtual ~Unk_Hud14c8148();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63a470, not reconstructed
};

class Unk_Hud14c81a0 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c81a0();
    virtual ~Unk_Hud14c81a0();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63adb0

    uint32_t m_40;   // +0x40 [V] 0x12345678
};

class Unk_Hud14c81f8 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c81f8();
    virtual ~Unk_Hud14c81f8();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63b3e0, not reconstructed
    virtual void vf_38();
    virtual void vf_48(uint32_t id);

    uint32_t m_40;      // +0x40 [V] layout entry id
    uint8_t  m_44;      // +0x44 [V] clocks paused
    uint8_t  m_45;      // +0x45 [V] start without pausing
    uint8_t  m_46;      // +0x46 [V]
    uint8_t  pad_47;
    int32_t  m_48;      // +0x48 [V] start frame of clock m_54; 0xc0000000 initially
    float    m_4c;      // +0x4c [V] alpha, fades in (render-44: was int32_t; vmovss / vaddss at 0x63b4bd)
    float    m_50;      // +0x50 [V] alpha of the last text (render-44: was int32_t; 0x63bcbb)
    uint32_t m_54;      // +0x54 [V] clock index (3, or 0 when m_45 was set)
};

class Unk_Hud14c8258 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c8258();
    virtual ~Unk_Hud14c8258();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63c0d0, not reconstructed
    virtual void vf_38();
    virtual void vf_48(uint32_t a, uint32_t b, bool alt);
    void sub_063bef0();
    void sub_063bfd0();

    uint32_t m_40;   // +0x40 [V] table index
    uint32_t m_44;   // +0x44 [V] entry index
    uint8_t  m_48;   // +0x48 [V] shown
    uint8_t  m_49;   // +0x49 [V] clocks paused
    uint8_t  m_4a;   // +0x4a [V] alt table (0x3c59783c) in use
    uint8_t  pad_4b;
    int32_t  m_4c;   // +0x4c [V] start frame (clock 3); 0x70000000 = none
    uint32_t m_50;   // +0x50 [V]
    uint32_t m_54;   // +0x54 [V]
};

class Unk_Hud14c82b8 : public Unk_HudMiscElement
{
public:
    explicit Unk_Hud14c82b8(const uint8_t* pLayout);
    virtual ~Unk_Hud14c82b8();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63c8a0
    virtual void vf_48(bool b);
    virtual void vf_50();

    Unk_HudTexRef m_40;   // +0x40 [V] from sub_0af6800
    int32_t       m_4c;   // +0x4c [V] state: 0 running, 1 done, 2 hide when done
    float         m_50;   // +0x50 [V] seconds
    uint8_t       m_54;   // +0x54 [V]
};

class Unk_Hud14c8320 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c8320();
    virtual ~Unk_Hud14c8320();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63ca90

    uint8_t m_job[0xd0];   // +0x40 [V] cast job (ctor sub_0935bc0, dtor sub_0927c10); size from game-object.h
};

class Unk_Hud14c8378 : public Unk_HudMiscElement
{
public:
    Unk_Hud14c8378();
    virtual ~Unk_Hud14c8378();
    virtual void vf_10();
    virtual void Draw(void* p);   // 0x63ce40
    virtual bool vf_40();
};

class Unk_Hud14c83d0 : public Unk_HudMiscElement
{
public:
    virtual ~Unk_Hud14c83d0();
    virtual void vf_10();
    virtual void Draw(void* p);

    int32_t m_40;   // +0x40 [V] time in 1/300 s ticks
};

class Unk_Hud14c8428 : public Unk_HudMiscElement
{
public:
    virtual ~Unk_Hud14c8428();
    virtual void vf_10();
    virtual void Draw(void* p);

    uint32_t m_40;   // +0x40 [V] string id in the common text db
    int32_t  m_44;   // +0x44 [V] number printed with %i
};
// hud-quad.cpp (TU 1290) functions called by the hud-misc.cpp draws.  Not declared in render.h:
// hud-quad.cpp defines sub_0af9ce0 as void, but the callers test al (sub_0af9830's result left in
// rax) [V 0x63a616]; hud-inventory.cpp declares it the same way locally.
struct Unk_HudQuad;
struct Unk_HudQuadState;
void sub_0af9680(Unk_HudQuadState* pState, void* tex0, const Unk_HudQuad* pQuad, void* tex1);   // 0xaf9680
bool sub_0af9ce0(Unk_HudQuadState* pState, void* tex0, void* tex1, const Unk_Vec4f* pColor);    // 0xaf9ce0
// ---- end render-44 (hud-misc.cpp classes) ----

// ---- render-68 (TU 623 callees in hud.cpp) ----
class Unk_GameHud;
void sub_0612a30(Unk_GameHud* pHud, uint16_t a, int32_t b, int32_t c, const HudMsg32* pMsg);   // hud.cpp 0x612a30
// ---- end render-68 ----

// ---- render-74 ----
// TU 623 (src/unsorted/tu_0623.cpp) 0x646930, same prototype as the definition; hud.cpp 0x60fd30
// tail-calls it.
void sub_0646930();
// ---- end render-74 ----
// ---- render-82 (tu_0608.cpp / tu_0615.cpp draws) ----
// hud.cpp 0x612d80: frame of the hud button with this id, or NULL (defined in hud.cpp) [V].
BoundFrame* sub_0612d80(Unk_GameHud* pHud, int32_t id);
// TU 623 0x63f510 (tu_0623.cpp, which also declares it locally): player `index` down [V].
bool sub_063f510(int32_t index);
// ---- end render-82 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
// hud.cpp (TU 606): marker at a world position on the HUD of a screen (g_15ff120 + screen * 0x5f0).
struct Unk_Vec4;
void sub_06127b0(void* pHud, uint32_t objUserId, uint32_t icon, const Unk_Vec4* pPos, int32_t a4, int32_t a5, float t);   // 0x6127b0
// ---- end play-5 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// .data.rel.ro pointer to g_15ff120, the HUDs of the players (stride 0x5f0, player +0x27d4) [V].
extern uint8_t* const g_1512a10;
// hud.cpp (TU 606), prototypes as defined there.
bool UnlockTutorialMessage(Unk_GameHud* pHud, uint32_t id);                          // 0x6109e0 [N]
bool ShowTutorialMessage(Unk_GameHud* pHud, uint32_t id, bool force, uint8_t b);     // 0x610b20 [N]
void sub_0611be0(Unk_GameHud* pHud, int32_t a, int32_t b, int32_t c, int32_t d, int32_t type, const void* pItem,
                 int32_t e, int32_t f, bool g);                                      // 0x611be0 pickup message [I]
// ---- end play-8 ----



bool sub_0610d70(Unk_GameHud*);
bool sub_06473d0(); // [V] 0x3121c7
#endif // UNK_GAME_HUD_H
