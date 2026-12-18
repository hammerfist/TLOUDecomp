// tu_0623.cpp
//
// TU 623 (0x63d250..0x646f45, 45 functions).  Reconstruction by render-51 (module game/render).
// No source-path string: the only path in the TU is the inlined
// "../../shared/src\ndlib/render/gui/hud-draw-queue.h" (PushItem asserts), so the file stays in
// src/unsorted.  It sits right after hud-misc.cpp (TU 622, render-46) and holds the hud element
// stored at Unk_GameHud +0x580 (hud.cpp, TU 606): constructor 0x63d250 (vtable 0x14c8490, class
// Unk_14c8490 in unk/render.h; field view Unk_HudElem580) and the setters hud.cpp forwards to.
//
// Reconstructed here (27): the constructor 0x63d250, vf_10 0x63d650, the vtable stubs 0x646f30 /
// 0x646f40 / 0x63db00 / 0x644170, vf_38 0x63d490, the hud.cpp setters 0x63d620, 0x644bf0, 0x646b70,
// 0x646c70, 0x646db0, 0x646e90, the draw helpers 0x63db10 (timer / counter caption), 0x644a10
// (rotating quad), 0x644c70 (message text fade callback), and the small helpers 0x63d580,
// 0x63d610, 0x63d630, 0x63f510, 0x644180, 0x6441d0, 0x6449b0, 0x644bc0, 0x644c50, 0x645a20, 0x646920.
// Added by render-68 (12): 0x63d830 (slot +0x10 tail: best weapon record / booster -> hud
// message sub_0612a30), the Draw slot 0x63f580, 0x63f9e0 (message block text; its body is
// inlined in Draw), 0x63fb30 (stamp block; the cos() results are discarded in the image),
// 0x643d00 (message +0xff0 with background and icon; the text is passed as the format string),
// 0x6438c0 (team card with emblem), 0x644210 (builds the Tu623_Marker record, inverse
// quaternion rotation), 0x644460 / 0x6448d0 (icon quad along the marker direction, team
// colours through GetTeamInfo; the tracker is read before its NULL test), 0x646930 (countdown
// tick sound), 0x646a10 (two-layer fill sprite).  Overlays Tu623_Marker / Tu623_IconRec are
// file-local (INFERRED beyond the touched offsets).
// Not reconstructed (released by render-68): 0x63de70 (5791 bytes; rdi, esi, xmm0 -> bool),
// 0x63fc70 (1439), 0x640210 (2814), 0x640d10 (11178; draws the +0xbb0 entries, calls 0x644460),
// 0x644e10 (1735, "%02i:%02i"), 0x6454e0 (1342; tiered fill sprites over the thresholds of the
// sub_03fed30 record, jump table on sub_03ff0e0), 0x645a70 (3750, "%02i", ten stack
// arguments).  Those called from reconstructed code are forward-declared below with the
// argument registers abi reports.
// Added by render-78 (2): 0x63de70 (two-team score panel: caption, per-team bars and pips, side
// bars and frames; returns whether both team totals are set; the third argument is a vec2
// offset, so 0x63fb30's call now passes (0, 0)) and 0x640d10 (map / compass markers of the
// local player, enemy players, NPCs, team mates, their recent records and the +0xbb0 entries;
// written with calls to the in-TU 0x644210 / 0x6448d0, which the image inlines).
// Added by render-77 (5): 0x63fc70 (mode-3 team card captions and two quads, then clears
// +0xfcc / +0xfc4 / +0xfc8), 0x640210 (markers over the processes held by team mates' tracker
// entries +0x6e0, a slot +0x298 tint, and the marker over the local player when another team
// targets it), 0x644e10 (round clock "%02i:%02i" and the two team panels; written with calls
// to the in-TU 0x645a20, inlined in the image), 0x6454e0 (tiered fill sprite; written with
// calls to the in-TU 0x646a10, inlined in the image), 0x645a70 (team panel: count, player
// slots with a pop-in overlay, respawn pips; file-local function static Tu623_TeamStamps).
// Overlays Tu623_TexSrc / Tu623_TeamPanel are in unk/menu-score.h (INFERRED beyond the touched offsets).
#include <stddef.h>
#include <stdint.h>
#include <string.h>            // strncpy
#include <stdio.h>             // sprintf (render-77)
#include <math.h>              // sinf / cosf (_FSin)

#include "unk/process.h"       // U32, Process, sub_0a7f180
#include "unk/render.h"        // Unk_14c8490, Unk_HudElem580, sub_0af54e0, Unk_HudTexRef
#include "unk/script.h"        // LookupPointer
#include "unk/startup.h"       // g_156a480
#include "unk/game-ai.h"       // GetPlayer
#include "unk/sfx-process.h"   // sub_07033f0
#include "unk/text.h"          // sub_0be50f0, g_1a89460
#include "unk/movie.h"         // sub_0bac160, Unk_NdTextRun
#include "unk/corelib-math.h"  // sub_0c6ee60
#include "unk/game-net.h"      // g_15d5d40, g_15c3b60, GetMeNetPlayerTracker, sub_0384e30, ...
#include "unk/menu-score.h"
#include "unk/game-hud.h"      // HudMsg32, sub_0612a30 (render-68)
#include "unk/bound-frame.h"   // Locator, UnkQ_InvRotate (render-68)
#include "unk/ndlib-gui.h"     // Unk_HudTextParams, sub_0bae030 (render-68)
#include "unk/ndlib-io.h"      // g_179f820 (render-68)
#include "unk/assert.h"        // RECON_ASSERTF (render-68)
#include "unk/game-faction.h"  // sub_0062b00 (render-77)
#include "unk/gamelib-script.h" // sub_0bebb00 (render-77)
#include "unk/game-player.h"   // sub_046ef40, sub_04695b0 (render-78)
#include "unk/camera.h"        // sub_074a020 (render-78)
#include "unk/game-object.h"   // g_1645f10, sub_07be6b0 (render-78)

// 0x63d830 (this TU, not reconstructed): reads no argument register [abi]; slot +0x10 tail-calls it
// with rdi clobbered.
void sub_063d830();

// File-local overlays and in-TU forward declarations added by render-68.
//
// Tu623_Marker: the record 0x644210 returns through sret and 0x644460 / 0x6448d0 read (rdi):
// screen position, unit direction, two tracker values, a word, a colour override flag and colour,
// a byte [V 0x6443e7..0x644446, 0x6444c0..0x644741].  INFERRED beyond the touched offsets.
struct Tu623_Marker
{
    Unk_HudVec2 m_pos;      // +0x00 quad centre
    Unk_HudVec2 m_dir;      // +0x08 unit direction (rotates the quad when the icon's m_34 is set)
    float       m_10;       // +0x10 alpha factor (sub_0381bf0, 1.0 without a tracker)
    float       m_14;       // +0x14 blend (sub_0382020, 0 without a tracker); 0x6448d0 tests 0 < m_14 < 1
    int32_t     m_18;       // +0x18 copied from the r8 object +0x1c by 0x644210
    uint8_t     m_1c;       // +0x1c non-zero: use m_20 instead of the icon colour
    uint8_t     pad_1d[3];
    Unk_Vec4f   m_20;       // +0x20 colour override
    uint8_t     m_30;       // +0x30 sub_0388a00
    uint8_t     pad_31[3];
};

// Tu623_IconRec: the 0x38-byte record 0x644460 / 0x6448d0 take by value (copied as two ymm
// halves [V 0x644906..0x644955]).  +0x00 is handed to sub_0af9d10 (texture resolved through
// sub_0af6800).  INFERRED beyond the touched offsets.
struct Tu623_IconRec
{
    uint8_t   m_00[0x10];   // +0x00 texture source for sub_0af9d10
    Unk_Vec4f m_10;         // +0x10 colour
    float     m_20;         // +0x20 width
    float     m_24;         // +0x24 height
    uint8_t   pad_28[8];
    float     m_30;         // +0x30 scale used by 0x6448d0's blended pass
    uint8_t   m_34;         // +0x34 rotate along the marker direction
    uint8_t   m_35;         // +0x35 colour from the other team (GetTeamInfo)
    uint8_t   m_36;         // +0x36 colour from the own team
    uint8_t   m_37;         // +0x37 non-zero: skip the plain pass in 0x6448d0
};

struct Tu623_TextRun;
float sub_0644c50(void* ctx, const Tu623_TextRun* pRun);
void  sub_0644e10(void* p, bool b);               // 0x644e10 (not reconstructed) [V abi: rdi not read, esi]
void  sub_06454e0(uint8_t* p);                    // 0x6454e0 (not reconstructed) [V abi: rdi]
void  sub_0644460(const Tu623_Marker* pM, float scale, float alpha, Tu623_IconRec rec);
void  sub_063f9e0(uint8_t* pMsg);
void  sub_063fb30(uint8_t* p);
void  sub_063fc70(Unk_14c8490* pElem, void* pWin);   // 0x63fc70 (not reconstructed) [V abi: rdi, rsi]
void  sub_0640210(void* p, void* pWin);              // 0x640210 (not reconstructed) [V abi: rdi not read, rsi]
void  sub_0640d10(uint8_t* p);                       // 0x640d10 (render-78) [V abi: rdi = element +0xbb0]
void  sub_06438c0(void* p, void* pWin);              // 0x6438c0 (not reconstructed) [V abi: rdi not read, rsi]
void  sub_0643d00(Unk_14c8490* pElem);               // 0x643d00 (not reconstructed) [V abi: rdi]
bool  sub_063f510(int32_t index);
void  sub_063db10(Unk_14c8490* pElem, Unk_WindowContext* pWin);

// @func 0x0063d250
// Called by ReadConfigFile (hud.cpp 0x611f10).  Writes the base words (m_08 = -1, m_0c = 1,
// m_10 = m_14 = 0 from rodata 0x10fdea0; m_08 is overwritten with 0x8000 at the end), the colour
// +0x30 = (1, 1, 1, 1), constructs +0x40 (0x61e010), eight 0x50-byte records at +0x7f0 (zero,
// (1, 0, 0, 0), 1.0), clears +0xa64 .. +0xae3, gives the five icon references at +0xaf4 their
// empty value {0, 0, -1}, clears +0xb30 / +0xb70 (0x20 bytes each) and the words the message and
// entry setters use.
Unk_14c8490::Unk_14c8490()
{
    uint8_t* p = (uint8_t*)this;
    m_08 = 0xffffffff;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    *(int32_t*)(p + 0x1c) = 0;
    const Unk_Vec4f one = {{1.0f, 1.0f, 1.0f, 1.0f}};
    *(Unk_Vec4f*)(p + 0x30) = one;
    sub_061e010(p + 0x40);
    for (int k = 0; k < 8; ++k) {   // INFERRED loop: eight unrolled copies (stride 0x50)
        uint8_t* r = p + 0x7f0 + k * 0x50;
        const Unk_Vec4f zero = {{0.0f, 0.0f, 0.0f, 0.0f}};
        const Unk_Vec4f x1 = {{1.0f, 0.0f, 0.0f, 0.0f}};
        *(Unk_Vec4f*)(r + 0x00) = zero;
        *(Unk_Vec4f*)(r + 0x10) = x1;
        *(float*)(r + 0x20) = 1.0f;
    }
    *(int32_t*)(p + 0xa50) = 0;
    memset(p + 0xa64, 0, 0x80);
    *(int32_t*)(p + 0xae4) = 0;
    for (int k = 0; k < 5; ++k) {   // the five Unk_HudTexRef at +0xaf4
        Unk_HudTexRef* r = (Unk_HudTexRef*)(p + 0xaf4 + k * 0xc);
        r->m_words[0] = 0;
        r->m_words[1] = 0;
        r->m_index = 0xffffffff;
    }
    memset(p + 0xb30, 0, 0x20);
    memset(p + 0xb70, 0, 0x20);
    *(int32_t*)(p + 0xfb4) = 0;
    *(int32_t*)(p + 0xfc0) = 0;
    *(int32_t*)(p + 0xfe0) = 0;
    *(int32_t*)(p + 0xfe4) = 0;
    *(int32_t*)(p + 0xfe8) = -1;
    *(int32_t*)(p + 0x10f0) = 0;
    p[0x10f8] = 0;
    m_08 = 0x8000;
    *(float*)(p + 0xa60) = 0.0f;
    *(int32_t*)(p + 0xfcc) = 0;
    p[0xfc4] = 0;
    *(int32_t*)(p + 0xfc8) = 0;
}

// The five icon references and the 0x80 cleared bytes at +0xaf4 of the element (also written out
// of line by 0x63d580).  INFERRED helper: the image inlines the same sequence in 0x63d490.
static inline void Tu623_ResetIcons(uint8_t* p)
{
    *(Unk_HudTexRef*)(p + 0x00) = sub_0af54e0(0x90030811, 0);
    *(Unk_HudTexRef*)(p + 0x0c) = sub_0af54e0(0xa8fe5dab, 0);
    *(Unk_HudTexRef*)(p + 0x18) = sub_0af54e0(0x799cf8d0, 0);
    *(Unk_HudTexRef*)(p + 0x24) = sub_0af54e0(0x8cd27702, 0);
    *(Unk_HudTexRef*)(p + 0x30) = sub_0af54e0(0x0c1c72e0, 0);
    memset(p + 0x3c, 0, 0x80);
}

// @func 0x0063d490
// Slot +0x38: resets the icons at +0xaf4 (see Tu623_ResetIcons) and the words +0xfb4, +0xfcc,
// +0xfc8, +0xfb0 and the bytes +0xfc4, +0x10f8.
void Unk_14c8490::vf_38()
{
    uint8_t* p = (uint8_t*)this;
    Tu623_ResetIcons(p + 0xaf4);
    *(int32_t*)(p + 0xfb4) = 0;
    *(int32_t*)(p + 0xfcc) = 0;
    p[0xfc4] = 0;
    *(int32_t*)(p + 0xfc8) = 0;
    p[0x10f8] = 0;
    *(int32_t*)(p + 0xfb0) = 0;
}

// @func 0x0063d580
// Out-of-line copy of the icon reset (no callers in the database).
void sub_063d580(void* p)
{
    Tu623_ResetIcons((uint8_t*)p);
}

// @func 0x0063d610
// Clears the qword at +0x400 (no callers in the database; object type unknown).
void sub_063d610(void* p)
{
    *(uint64_t*)((uint8_t*)p + 0x400) = 0;
}

// @func 0x0063d620
// Element +0x580: clears the entry count +0xfb0 of the 0x20-byte entries filled by 0x646db0
// (tail-called by hud.cpp 0x6102f0 / 0x6105d0).
void sub_063d620(Unk_HudElem580* p)
{
    *(int32_t*)((uint8_t*)p + 0xfb0) = 0;
}

// @func 0x0063d630
// LookupPointer(0x9353ed16) +0x78 (called by 0x61e200).
void* sub_063d630()
{
    return *(void* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
}

// File-local overlay: the three 0x10-byte records at player object +0x25b4 that slot +0x10
// shifts down (fields copied one by one in the image [V 0x63d765..0x63d7fd]); roles UNRESOLVED.
struct Tu623_QueueRec
{
    uint32_t m_00;
    uint16_t m_04;
    uint16_t pad_06;
    int32_t  m_08;      // non-zero: record in use
    uint8_t  m_0c;
    uint8_t  pad_0d[3];
};

// @func 0x0063d650
// Slot +0x10.  Only in network games (g_15dee08 +0x32): sub_03ee260 on the net manager,
// sub_061e200 on +0x40, ORs 0xe0000 (when g_15d5d40 +0x57a8 is set) and m_08 into the current
// hud's m_08, moves the fade +0xa60 by (sub_0612930 ? -8 : 2) * g_156a480 +0x138 within 0..1, and
// pops the first of the three records at player +0x25b4 once its time (stamp +0x26c0, 1/300 s)
// passes (LookupPointer(0x9353ed16) +0x78) +0x10c, stamping the next one; then 0x63d830.
void Unk_14c8490::vf_10()
{
    uint8_t* p = (uint8_t*)this;
    if (g_15dee08[0x32] == 0)
        return;
    sub_03ee260(g_15d5d40);
    sub_061e200(p + 0x40);
    Unk_GameHud* pHud = g_15ffd00;
    uint32_t mask = pHud->m_08;
    if (*(const int32_t*)(g_15d5d40 + 0x57a8) != 0) {
        mask |= 0xe0000;
        pHud->m_08 = mask;
    }
    pHud->m_08 = mask | m_08;
    const float fade = *(const float*)(p + 0xa60);
    const float rate = sub_0612930(pHud) ? -8.0f : 2.0f;   // rodata 0x10fe2a4 / 0x10fe2a8
    float v = rate * *(const float*)((const uint8_t*)g_156a480 + 0x138) + fade;
    v = v > 0.0f ? v : 0.0f;
    v = v < 1.0f ? v : 1.0f;
    *(float*)(p + 0xa60) = v;

    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    uint8_t* pObj = *(uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    Tu623_QueueRec* q = (Tu623_QueueRec*)(pObj + 0x25b4);
    int32_t* pStamp = (int32_t*)(pObj + 0x26c0);
    if (q[0].m_08 != 0) {
        const int32_t t = *pStamp;
        if (t == 0) {
            *pStamp = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
        } else {
            const float age = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) - t) / 300.0f;
            if (age > *(const float*)(*(const uint8_t* const*)(pG + 0x78) + 0x10c)) {
                for (int i = 0; i < 2; ++i) {
                    q[i].m_04 = q[i + 1].m_04;
                    q[i].m_00 = q[i + 1].m_00;
                    q[i].m_08 = q[i + 1].m_08;
                    q[i].m_0c = q[i + 1].m_0c;
                }
                q[2].m_08 = 0;
                *pStamp = 0;
                if (q[0].m_08 != 0)
                    *pStamp = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
            }
        }
    }
    sub_063d830();
}

// @func 0x0063d830
// Tail of slot +0x10.  Only in game mode 3 (g_15d5d40 +0x57a8) once sub_03edb40 reports at
// least 3000, for a tracker (menu host +0x2890) that fails sub_0389020: picks the best value
// among (1) the game-state records at +0x24fc (0x24 bytes, count +0x258c) whose id is listed
// under layout +0x28 +0xa8 (linked through +0xd0), whose weapon (sub_06bf260) has an entry in the
// layout +0x58 +0x168 list (linked through +0xf0), and whose value +0x10 is at most game state
// +0x24f8; (2) the boosters of the hud's screen (sub_0404040 levels, same bound).  The best one
// starts a hud message (sub_0612a30).  The message's first 16 bytes stay unset when only a
// booster was found (original behaviour).  Roles of the records UNRESOLVED.
void sub_063d830()
{
    if (*(const int32_t*)(g_15d5d40 + 0x57a8) != 3)
        return;
    int32_t t;
    sub_03edb40(&t, g_15d5d40);
    if (t < 3000)
        return;
    Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, *(const U32*)(g_158d680 + 0x2890));
    if (pTracker == NULL)
        return;
    if (sub_0389020(pTracker))
        return;
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    int32_t best = 0;
    int32_t id = 0;
    uint64_t icon = 0;
    HudMsg32 msg;
    const uint8_t* pGs = (const uint8_t*)g_15ffd00->m_gameState;
    if (*(const uint32_t*)(pGs + 0x258c) != 0) {
        const uint8_t* pL28 = *(const uint8_t* const*)(pLayout + 0x28);
        for (uint32_t i = 0; i < *(const uint32_t*)(pGs + 0x258c); ++i) {
            const uint8_t* r = pGs + 0x24fc + (uint64_t)i * 0x24;
            if (*(const int32_t*)(r + 0x08) > 0)
                continue;
            const uint8_t* e = *(const uint8_t* const*)(pL28 + 0xa8);
            const uint32_t rid = *(const uint32_t*)r;
            while (e != NULL && *(const uint32_t*)(e + 8) != rid)
                e = *(const uint8_t* const*)(e + 0xd0);
            if (e == NULL)
                continue;
            if (*(const int32_t*)(r + 0x0c) == 0)
                continue;
            const uint8_t* w = (const uint8_t*)sub_06bf260(rid);
            if (w == NULL)
                continue;
            const uint8_t* l = *(const uint8_t* const*)(*(const uint8_t* const*)(pLayout + 0x58) + 0x168);
            while (l != NULL && *(const uint32_t*)l != *(const uint32_t*)(w + 0x70))
                l = *(const uint8_t* const*)(l + 0xf0);
            if (l == NULL)
                continue;
            const int32_t val = *(const int32_t*)(r + 0x10);
            if (*(const int32_t*)(pGs + 0x24f8) < val)
                continue;
            if (best >= val)
                continue;
            msg = *(const HudMsg32*)(l + 0x1c);
            icon = *(const uint32_t*)(l + 0x0c);
            best = val;
            id = *(const int32_t*)(e + 8);
        }
    }
    const U32 screen = g_15ffd00->m_508;
    for (U32 j = 0; j < sub_0404e50(g_15dd368, screen); ++j) {
        if (!sub_0403e50(g_15dd368, screen, j))
            continue;
        void* pBooster = sub_0403a80(g_15dd368, screen, j, -1);
        if (pBooster == NULL)
            continue;
        const int32_t lvl = sub_0404040(g_15dd368, screen, j);
        if (lvl <= best || lvl <= 0 || *(const int32_t*)(pGs + 0x24f8) < lvl)
            continue;
        const I32 sale = GetInGameStoreBoosterLevelForSale(g_15dd368, screen, j, -1);
        icon = (uint64_t)sub_0403820(g_15dd368, pBooster, (U32)sale).m_pIcon;
        best = lvl;
        id = *(const int32_t*)((const uint8_t*)pBooster + 4);
        float* pHi = (float*)&msg.m[2];   // rodata 0x10fded0 {0, 0, 1, 1}
        pHi[0] = 0.0f;
        pHi[1] = 0.0f;
        pHi[2] = 1.0f;
        pHi[3] = 1.0f;
    }
    // INFERRED: the low 32 bits of the icon value are passed and tested (ecx) [V 0x63dac5].
    if ((int32_t)icon != 0)
        sub_0612a30(g_15ffd00, (uint16_t)best, id, (int32_t)icon, &msg);
}

// @func 0x0063db00
// Slot +0x20: empty.
void Unk_14c8490::vf_20(void* p)
{
    (void)p;
}

// @func 0x0063db10
// Called by slot +0x18 with the window context: sets the hud's display window (SetDisplayWindowAspect
// (pWin, true, 1, 0, 400)) and draws the caption +0xfd0 in text box C +0x28 (C = LookupPointer(
// 0x9353ed16) +0x78): with count +0xfd4 >= 0 as "%s\n%d/%d" (+0xfd8 >= 0) or "%s\n%d"; else, with
// a time +0xfdc >= 0, the sprite C +0x20 and "%s\n%i:%02i" (minutes mod 60, seconds mod 60) tinted
// from white towards (1, 0, 0) over the last 0.3 of each second, with sound 0x66c2e047 spawned when
// the fraction plus g_156a480 +0x60 passes 1 (both only while the seconds are at most C +0x88);
// else "%s" when +0xfd0 is set.  Then resets +0xfd0 = 0, +0xfdc = -1, +0xfd4 = -1.
void sub_063db10(Unk_14c8490* pElem, Unk_WindowContext* pWin)
{
    uint8_t* p = (uint8_t*)pElem;
    g_15ffd00->SetDisplayWindowAspect(pWin, true, 1, 0, 400.0f);
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (*(const int32_t*)(p + 0xfd4) >= 0) {
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        const uint32_t id = *(const uint32_t*)(p + 0xfd0);
        if (*(const int32_t*)(p + 0xfd8) >= 0) {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, id);
            sub_0af5c70(pBox, &zero, 1.0f, "%s\n%d/%d", s, *(const int32_t*)(p + 0xfd4), *(const int32_t*)(p + 0xfd8));
        } else {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, id);
            sub_0af5c70(pBox, &zero, 1.0f, "%s\n%d", s, *(const int32_t*)(p + 0xfd4));
        }
    } else if (*(const float*)(p + 0xfdc) >= 0.0f) {
        Unk_HudVec2 zero = {0.0f, 0.0f};
        sub_0af69d0(NULL, *(Unk_NdHudSprite* const*)(pC + 0x20), &zero, 1.0f);
        const float f = *(const float*)(p + 0xfdc);
        const int32_t secs = (int32_t)f;
        const float frac = f - floorf(f);
        if ((uint32_t)secs <= *(const uint32_t*)(pC + 0x88) &&
            frac + *(const float*)((const uint8_t*)g_156a480 + 0x60) > 1.0f) {
            alignas(16) uint8_t info[0x220];
            sub_07033f0(info, 0x66c2e047, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
        float t = 0.0f;
        if ((uint32_t)secs <= *(const uint32_t*)(pC + 0x88)) {
            t = (frac + -0.7f) / 0.3f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            t = t + (1.0f - t) * 0.0f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
        }
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        const Unk_Vec4f tint = {{t * 0.0f + 1.0f, 1.0f - t, 1.0f - t, t * 0.0f + 1.0f}};
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        Unk_HudVec2 zero2 = {0.0f, 0.0f};
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(p + 0xfd0));
        const int32_t mins = secs / 60;
        sub_0af6470(pBox, &zero2, &tint, 1.0f, "%s\n%i:%02i", s, mins % 60, secs % 60);
    } else if (*(const uint32_t*)(p + 0xfd0) != 0) {
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        Unk_HudVec2 zero = {0.0f, 0.0f};
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(p + 0xfd0));
        sub_0af5c70(pBox, &zero, 1.0f, "%s", s);
    }
    *(uint32_t*)(p + 0xfd0) = 0;
    *(float*)(p + 0xfdc) = -1.0f;
    *(int32_t*)(p + 0xfd4) = -1;
}

// Helpers for 0x63de70 (render-78): the image repeats these sequences inline.
// Packed colour word to (r, g, b) / 255 (rodata 0x10fe2c8) with an explicit alpha; the bytes are
// converted as signed ints (vcvtsi2ss of bextr) [V 0x63e05d..0x63e0a1].
static inline Unk_Vec4f Tu623_PackedRgb(uint32_t w, float a)
{
    const float k = 0.0039215689f;
    const Unk_Vec4f c = {{(float)(int32_t)(w & 0xff) * k, (float)(int32_t)((w >> 8) & 0xff) * k,
                          (float)(int32_t)((w >> 16) & 0xff) * k, a}};
    return c;
}

// One-colour quad from p0 to p1 (texcoords (0, 0)..(1, 1), colour1 white from rodata 0x10fdee0)
// drawn with sub_0af9970(.., 1.0) [V 0x63e129..0x63e188].
static inline void Tu623_DrawBar(Unk_HudQuadState* pState, const Unk_HudVec2& p0, const Unk_HudVec2& p1,
                                 const Unk_Vec4f& color)
{
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}

// Rectangle quad (sub_0af8210) at offset `off` in one colour, drawn with sub_0af9970(.., 1.0)
// [V 0x63f238..0x63f2bd].
static inline void Tu623_DrawRect(Unk_HudQuadState* pState, const uint8_t* pRect, const Unk_HudVec2* off,
                                  const Unk_Vec4f& color)
{
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fdee0
    Unk_HudQuad quad;
    sub_0af8210(&quad, (const Unk_HudRect*)pRect, off, &color, &uv0, &uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}

// @func 0x0063de70
// Two-team score panel (called by 0x63fb30 with (NULL, true, (0, 0)) and by sub_0344380 with
// a batch, a flag and a constant offset).  Layout L = LookupPointer(0xde5371c6) (false when
// missing).  Own team = net player tracker 0 +0x214 (0 without a tracker), other = (own + 1) % 2;
// per team g_15ff120 +0x5e4 [team] is a total, +0x5d4 [team] a count and +0x5dc [team] a float
// fraction (roles INFERRED).  Returns whether both totals are non-zero; with `draw` false
// nothing is drawn.  Otherwise: the caption string L +0 in text style L +4 at off + L +0x94
// (the string is passed as the format, original behaviour); then, each drawn only while
// sub_0af9d10 accepts the icon L +0x34 (re-tested before every block and every pip):
//  * per team (own: position L +0x9c, size L +0xa4; other: L +0xac, L +0xb4) a background bar
//    in the team colour m_08[1] at 0.2 alpha and a fill of count / total in colour m_08[0];
//  * one pip per unit of total, x step size.x / total: units below the count as a filled block
//    (own colour m_08[2], other m_08[1]), units above the count as a 2-pixel tick (m_08[1]),
//    nothing at the count itself;
//  * per team, right of the bar (+ size.x + 8): a grey 1-pixel separator, a bar of size L +0xbc
//    at 0.4 alpha and its fill scaled by the fraction of the OTHER team index (own block) and
//    of the own index (other block) in the team colour (original behaviour);
//  * with icon L +0x64 accepted, a red rectangle L +0x74 (own) / L +0x84 (other) when the total
//    equals the count; with icon L +0x54 accepted, a grey one when the total exceeds the count.
// Alpha is g_1526220 throughout.
bool sub_063de70(void* pBatch, bool draw, Unk_HudVec2 off)
{
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const uint8_t* pL = (const uint8_t*)LookupPointer(0xde5371c6);
    if (pL == NULL)
        return false;
    int32_t own = 0;
    Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (pT != NULL)
        own = *(const int32_t*)((const uint8_t*)pT + 0x214);
    const int32_t other = (own + 1) % 2;
    const int32_t ownTotal = *(const int32_t*)(g_15ff120 + 0x5e4 + (int64_t)own * 4);
    const int32_t otherTotal = *(const int32_t*)(g_15ff120 + 0x5e4 + (int64_t)other * 4);
    const bool result = ownTotal != 0 && otherTotal != 0;
    if (ownTotal == 0 || otherTotal == 0)
        return result;
    if (!draw)
        return result;

    const Unk_HudVec2 L94 = *(const Unk_HudVec2*)(pL + 0x94);
    const Unk_HudVec2 tpos = {L94.x + off.x, L94.y + off.y};
    const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)pL);
    sub_0af48c0(pBatch == NULL, (const Unk_HudTextStyle*)(pL + 4), &tpos, s, 1.0f);

    const int32_t ownCount = *(const int32_t*)(g_15ff120 + 0x5d4 + (int64_t)own * 4);
    const int32_t otherCount = *(const int32_t*)(g_15ff120 + 0x5d4 + (int64_t)other * 4);
    const Unk_NetTeamInfo ownInfo = GetTeamInfo(g_15d5d40, own, own, true);
    const Unk_NetTeamInfo otherInfo = GetTeamInfo(g_15d5d40, other, own, true);
    void* const pIcon = (void*)(pL + 0x34);

    // Own team bar.
    if (sub_0af9d10(&state, pIcon, NULL)) {
        const Unk_HudVec2 pos = *(const Unk_HudVec2*)(pL + 0x9c);
        const Unk_HudVec2 size = *(const Unk_HudVec2*)(pL + 0xa4);
        const Unk_HudVec2 base = {pos.x + off.x, pos.y + off.y};
        const Unk_Vec4f dim = Tu623_PackedRgb(ownInfo.m_08[1], g_1526220 * 0.2f);
        const Unk_Vec4f full = Tu623_PackedRgb(ownInfo.m_08[0], g_1526220);
        const Unk_HudVec2 end = {base.x + size.x, base.y + size.y};
        Tu623_DrawBar(&state, base, end, dim);
        const Unk_HudVec2 fill = {base.x + (float)ownCount * *(const float*)(pL + 0xa4) / (float)ownTotal,
                                  base.y + *(const float*)(pL + 0xa8)};
        Tu623_DrawBar(&state, base, fill, full);
        sub_0af9ab0(&state, false);
    }
    bool ok = sub_0af9d10(&state, pIcon, NULL);
    const float ownTotalF = (float)ownTotal;
    for (int32_t i = 0; i < ownTotal; ++i) {
        if (ok) {
            const Unk_HudVec2 lp = *(const Unk_HudVec2*)(pL + 0x9c);
            const Unk_HudVec2 step = {(float)i * *(const float*)(pL + 0xa4) / ownTotalF + 1.0f, 1.0f};
            const Unk_HudVec2 pos = {(off.x + lp.x) + step.x, (off.y + lp.y) + step.y};
            if (i < ownCount) {
                const Unk_Vec4f c = Tu623_PackedRgb(ownInfo.m_08[2], g_1526220);
                const Unk_HudVec2 end = {pos.x + (*(const float*)(pL + 0xa4) / ownTotalF + -3.0f),
                                         (-3.0f + *(const float*)(pL + 0xa8)) + pos.y};
                Tu623_DrawBar(&state, pos, end, c);
            } else if (i > ownCount) {
                const Unk_Vec4f c = Tu623_PackedRgb(ownInfo.m_08[1], g_1526220);
                const Unk_HudVec2 p0 = {pos.x + 0.0f, pos.y + -2.0f};   // rodata 0x10fdef0
                const Unk_HudVec2 p1 = {2.0f + pos.x, (-2.0f + *(const float*)(pL + 0xa8)) + pos.y};
                Tu623_DrawBar(&state, p0, p1, c);
            }
            sub_0af9ab0(&state, false);
        }
        ok = sub_0af9d10(&state, pIcon, NULL);
    }

    // Other team bar.
    if (ok) {
        const Unk_HudVec2 pos = *(const Unk_HudVec2*)(pL + 0xac);
        const Unk_HudVec2 size = *(const Unk_HudVec2*)(pL + 0xb4);
        const Unk_HudVec2 base = {off.x + pos.x, off.y + pos.y};
        const Unk_Vec4f dim = Tu623_PackedRgb(otherInfo.m_08[1], g_1526220 * 0.2f);
        const Unk_Vec4f full = Tu623_PackedRgb(otherInfo.m_08[0], g_1526220);
        const Unk_HudVec2 end = {base.x + size.x, base.y + size.y};
        Tu623_DrawBar(&state, base, end, dim);
        const Unk_HudVec2 fill = {base.x + (float)otherCount * *(const float*)(pL + 0xb4) / (float)otherTotal,
                                  base.y + *(const float*)(pL + 0xb8)};
        Tu623_DrawBar(&state, base, fill, full);
        sub_0af9ab0(&state, false);
    }
    ok = sub_0af9d10(&state, pIcon, NULL);
    const float otherTotalF = (float)otherTotal;
    for (int32_t i = 0; i < otherTotal; ++i) {
        if (ok) {
            const Unk_HudVec2 lp = *(const Unk_HudVec2*)(pL + 0xac);
            const Unk_HudVec2 step = {(float)i * *(const float*)(pL + 0xb4) / otherTotalF + 1.0f, 1.0f};
            const Unk_HudVec2 pos = {(off.x + lp.x) + step.x, (off.y + lp.y) + step.y};
            if (i < otherCount) {
                const Unk_Vec4f c = Tu623_PackedRgb(otherInfo.m_08[1], g_1526220);
                const Unk_HudVec2 end = {pos.x + (*(const float*)(pL + 0xb4) / otherTotalF + -3.0f),
                                         (-3.0f + *(const float*)(pL + 0xb8)) + pos.y};
                Tu623_DrawBar(&state, pos, end, c);
            } else if (i > otherCount) {
                const Unk_Vec4f c = Tu623_PackedRgb(otherInfo.m_08[1], g_1526220);
                const Unk_HudVec2 p0 = {pos.x + 0.0f, pos.y + -2.0f};
                const Unk_HudVec2 p1 = {2.0f + pos.x, (-2.0f + *(const float*)(pL + 0xb8)) + pos.y};
                Tu623_DrawBar(&state, p0, p1, c);
            }
            sub_0af9ab0(&state, false);
        }
        ok = sub_0af9d10(&state, pIcon, NULL);
    }

    // Own team side bar (the team colour's alpha byte is converted and then replaced by
    // g_1526220 [V 0x63ebf1..0x63ec13]).
    if (ok) {
        const Unk_HudVec2 pos = *(const Unk_HudVec2*)(pL + 0x9c);
        const Unk_HudVec2 shift = {8.0f + *(const float*)(pL + 0xa4), 0.0f};
        const Unk_HudVec2 base = {(off.x + pos.x) + shift.x, (off.y + pos.y) + shift.y};
        const Unk_Vec4f shade = {{0.25f, 0.25f, 0.25f, g_1526220 * 0.4f}};   // rodata 0x10fdf10 / 0x10fdf00
        const Unk_Vec4f team = Tu623_PackedRgb(ownInfo.m_08[1], g_1526220);
        const Unk_Vec4f grey = {{0.25f, 0.25f, 0.25f, g_1526220}};
        const Unk_HudVec2 sep = {1.0f + base.x, *(const float*)(pL + 0xa8) + base.y};
        Tu623_DrawBar(&state, base, sep, grey);
        const Unk_HudVec2 eight = {8.0f, 0.0f};
        const Unk_HudVec2 p0 = {base.x + eight.x, base.y + eight.y};
        const Unk_HudVec2 sz = *(const Unk_HudVec2*)(pL + 0xbc);
        const Unk_HudVec2 p1 = {p0.x + sz.x, p0.y + sz.y};
        Tu623_DrawBar(&state, p0, p1, shade);
        const Unk_HudVec2 q0 = {base.x + eight.x, base.y + eight.y};
        const Unk_HudVec2 q1 = {q0.x + *(const float*)(pL + 0xbc) * *(const float*)(g_15ff120 + 0x5dc + (int64_t)other * 4),
                                q0.y + *(const float*)(pL + 0xc0)};
        Tu623_DrawBar(&state, q0, q1, team);
        sub_0af9ab0(&state, false);
    }

    // Other team side bar.
    if (sub_0af9d10(&state, pIcon, NULL)) {
        const Unk_HudVec2 pos = *(const Unk_HudVec2*)(pL + 0xac);
        const Unk_HudVec2 shift = {8.0f + *(const float*)(pL + 0xb4), 0.0f};
        const Unk_HudVec2 base = {(off.x + pos.x) + shift.x, (off.y + pos.y) + shift.y};
        const Unk_Vec4f shade = {{0.25f, 0.25f, 0.25f, g_1526220 * 0.4f}};
        const Unk_Vec4f team = Tu623_PackedRgb(otherInfo.m_08[1], g_1526220);
        const Unk_Vec4f grey = {{0.25f, 0.25f, 0.25f, g_1526220}};
        const Unk_HudVec2 sep = {1.0f + base.x, *(const float*)(pL + 0xb8) + base.y};
        Tu623_DrawBar(&state, base, sep, grey);
        const Unk_HudVec2 eight = {8.0f, 0.0f};
        const Unk_HudVec2 p0 = {base.x + eight.x, base.y + eight.y};
        const Unk_HudVec2 sz = *(const Unk_HudVec2*)(pL + 0xbc);
        const Unk_HudVec2 p1 = {p0.x + sz.x, p0.y + sz.y};
        Tu623_DrawBar(&state, p0, p1, shade);
        const Unk_HudVec2 q0 = {base.x + eight.x, base.y + eight.y};
        const Unk_HudVec2 q1 = {q0.x + *(const float*)(pL + 0xbc) * *(const float*)(g_15ff120 + 0x5dc + (int64_t)own * 4),
                                q0.y + *(const float*)(pL + 0xc0)};
        Tu623_DrawBar(&state, q0, q1, team);
        sub_0af9ab0(&state, false);
    }

    // Red frames for a team whose total equals its count.
    if (sub_0af9d10(&state, (void*)(pL + 0x64), NULL)) {
        const Unk_Vec4f red = {{1.0f, 0.0f, 0.0f, g_1526220}};
        if (ownTotal == ownCount)
            Tu623_DrawRect(&state, pL + 0x74, &off, red);
        if (otherTotal == otherCount)
            Tu623_DrawRect(&state, pL + 0x84, &off, red);
        sub_0af9ab0(&state, false);
    }
    // Grey frames for a team whose total exceeds its count.
    if (sub_0af9d10(&state, (void*)(pL + 0x54), NULL)) {
        const Unk_Vec4f grey = {{0.25f, 0.25f, 0.25f, g_1526220}};   // rodata 0x10fe2e4
        if (ownTotal > ownCount)
            Tu623_DrawRect(&state, pL + 0x74, &off, grey);
        if (otherTotal > otherCount)
            Tu623_DrawRect(&state, pL + 0x84, &off, grey);
        sub_0af9ab0(&state, false);
    }
    return true;
}

// @func 0x0063f510
// True when player `index` exists and sub_0a7f180(player, 0x3494d726) holds, or when its net
// player tracker exists, passes sub_0384e30 and g_1598b28 [index] is set.  Roles UNRESOLVED.
bool sub_063f510(int32_t index)
{
    Character* pPlayer = GetPlayer(index);
    if (pPlayer != NULL && sub_0a7f180((const Process*)pPlayer, 0x3494d726))
        return true;
    Unk_NetPlayerTracker* t = GetMeNetPlayerTracker(g_15d5d40, index);
    if (t != NULL && sub_0384e30(t) && g_1598b28[(int64_t)index] != 0)
        return true;
    return false;
}

// @func 0x0063f580
// Slot +0x18 (pBatch is the window context, forwarded to the draw helpers).  Only in network
// games, with a net player tracker for the hud's screen and sub_03ee260 set: the caption
// (0x63db10); the +0x40 entries and the +0x7d0 element unless the hud flag 0x20000 is clear or
// the player is down (0x63f510); the message block +0xa64 (the image inlines 0x63f9e0); with
// flag 0x40000 the stamp block +0xaf4 (0x63fb30); 0x63fc70; with flag 0x80000 0x640210 and
// 0x640d10 on +0xbb0; 0x6438c0 when sub_0384e30 holds; 0x643d00; while g_15dee08 +0x4d0 is set a
// pulsing sprite 0x5997ea30 at the screen centre (half size 32 (1 + 0.2 sin(frame / 300)));
// finally a 0x3045 marker item on the hud draw queue (inlined PushItem).  The LookupPointer
// result and the sub_03888d0 record are unused (original behaviour).
void Unk_14c8490::Draw(void* pBatch)
{
    uint8_t* p = (uint8_t*)this;
    if (g_15dee08[0x32] == 0)
        return;
    const uint32_t flags = g_15ffd00->m_08;
    LookupPointer(0x9353ed16);
    const U32 screen = g_15ffd00->m_508;
    Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, screen);
    if (pTracker == NULL)
        return;
    const bool down = sub_063f510((int32_t)screen);   // inlined in the image [V 0x63f5eb..0x63f63d]
    sub_03888d0(pTracker, *(const I32*)((const uint8_t*)pTracker + 0x214), 0);
    if (sub_03ee260(g_15d5d40) == NULL)
        return;
    sub_063db10(this, (Unk_WindowContext*)pBatch);
    if (!((flags & 0x20000) == 0 || down)) {
        sub_061fc20(p + 0x40, pBatch);
        sub_061c240(p + 0x7d0);
    }
    sub_063f9e0(p + 0xa64);   // inlined in the image [V 0x63f6a6..0x63f7e7]
    if (flags & 0x40000)
        sub_063fb30(p + 0xaf4);
    sub_063fc70(this, pBatch);
    if (flags & 0x80000) {
        sub_0640210(NULL, pBatch);   // rdi is not set for this call [V 0x63f817]
        sub_0640d10(p + 0xbb0);
    }
    if (sub_0384e30(pTracker))
        sub_06438c0(NULL, pBatch);   // rdi is not set for this call [V 0x63f838]
    sub_0643d00(this);
    if (g_15dee08[0x4d0] != 0) {
        const Unk_HudTexRef ref = sub_0af54e0(0x5997ea30, 1);
        const float s = sinf((float)*(const int32_t*)(g_15c2aa0 + 0x10) / 300.0f);
        const float k = (s * 0.2f + 1.0f) * 32.0f;
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fdf80
        const Unk_HudVec2 pos = {640.0f - k, 360.0f - k};       // rodata 0x10fdf70
        const Unk_HudVec2 size = {k + k, k + k};
        const Unk_HudVec2 dir = {0.0f, 1.0f};                   // rodata 0x10fdf90
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};                   // rodata 0x10fdfa0
        sub_0af6c00(NULL, ref, &white, false, true, pos, size, dir, uv0, uv1);
    }
    // Inlined HudDrawQueue::PushItem (hud-draw-queue.h) of a marker item, type 0x3045.
    Unk_HudListNode zero = {NULL, NULL};
    Unk_HudDrawItem* pItem = (Unk_HudDrawItem*)g_181db90.m_arena.Allocate(0x18, 0x10);
    RECON_ASSERTF(pItem, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h", "PushItem", 0xcc,
                  "HudDrawQueue is out of space");
    *(Unk_HudListNode*)pItem = zero;
    pItem->m_type = 0x3045;
    Unk_HudListNode* pLast = g_181db90.m_list.m_prev;
    pItem->m_next = pLast->m_next;
    pItem->m_prev = pLast;
    pLast->m_next->m_prev = pItem;
    pItem->m_prev->m_next = pItem;
}

// @func 0x0063f9e0
// Draws the message block at element +0xa64 (filled by 0x644bf0) when its text is set: text
// parameters at ((width - 800) / 2, height * 0.4) (g_179f820 +0x08 / +0x0c), scale 1.2, colour
// = block +0x84 byte-swapped, box 800 x 20, user pointer the block and the per-run callback
// 0x644c50 at +0xa0; clears the block's run counter +0x88 first.  No callers in the database.
void sub_063f9e0(uint8_t* pMsg)
{
    if (pMsg[0] == 0)
        return;
    Unk_HudTextParams params;
    params.m_00[0] = ((float)(uint64_t)g_179f820.field_08 + -800.0f) * 0.5f;
    params.m_00[1] = (float)(uint64_t)g_179f820.field_0c * 0.4f;
    params.m_20[0] = 1.2f;
    params.m_20[1] = 1.2f;
    params.m_28 = __builtin_bswap32(*(const uint32_t*)(pMsg + 0x84));
    params.m_30 = 1;
    params.m_34 = 1;
    params.m_38 = (uint64_t)pMsg;
    params.m_94[0] = 800.0f;
    params.m_94[1] = 20.0f;
    // INFERRED: +0xa0 holds the draw callback (qword store over m_94[3] / m_a4) [V 0x63fb02].
    *(float (**)(void*, const Tu623_TextRun*))((uint8_t*)&params + 0xa0) = sub_0644c50;
    *(int32_t*)(pMsg + 0x88) = 0;
    sub_0bae030(&params, (const char*)pMsg);
}

// @func 0x0063fb30
// Called by slot +0x18 with the block at element +0xaf4 (stamps of 0x646b70 / 0x646c70): outside
// mode g_15d5d40 +0x57ac and with layout +0x78 set, calls sub_03fed30 / sub_03feeb0 (results
// unused), computes cos(2 pi age) for each of the eight stamps +0x3c and +0x7c younger than
// two seconds (age = frames / 300) and discards it (original behaviour), then draws through
// 0x63de70 (NULL, 1, 0), 0x644e10 (its negated result) and 0x6454e0.
void sub_063fb30(uint8_t* p)
{
    if (*(const int32_t*)(g_15d5d40 + 0x57ac) != 0)
        return;
    if (*(void* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78) == NULL)
        return;
    I32 tmp = 0;
    sub_03fed30(g_15d5d40, &tmp);
    sub_03feeb0(g_15d5d40);
    const int32_t* pStamps = (const int32_t*)p;
    for (int64_t i = 15; i < 23; ++i) {
        int32_t now = g_156a480->field_250;
        if (pStamps[i] != 0) {
            const float age = (float)(now - pStamps[i]) / 300.0f;
            if (2.0f > age) {
                const float x = age * 3.1415927f;
                cosf(x + x);   // UNRESOLVED: the image also clears esi before _FSin [V 0x63fbdc]
                now = g_156a480->field_250;
            }
        }
        if (pStamps[i + 16] != 0) {
            const float age = (float)(now - pStamps[i + 16]) / 300.0f;
            if (2.0f > age) {
                const float x = age * 3.1415927f;
                cosf(x + x);
            }
        }
    }
    const Unk_HudVec2 zero = {0.0f, 0.0f};   // xmm0 cleared [V 0x63fc40]
    const bool r = sub_063de70(NULL, true, zero);
    sub_0644e10(NULL, !r);   // rdi is not set for this call [V 0x63fc53]
    sub_06454e0(p);
}

// @func 0x0063fc70
// Called by slot +0x18 with the window context as the quad batch.  With block B = (LookupPointer(
// 0x9353ed16) +0x78) +0x10, a tracker for the hud's screen, the object g_15c2aa0 set, sub_0385fc0
// holding and LookupPointer(0x9353ed16) +0x5e8 set: sets the display window (aspect 400); then,
// when sub_0384e30 holds and the game type (sub_03ed940) is non-zero, and only in game mode 3
// (g_15d5d40 +0x57a8), draws with the screen's alpha (g_1526220 [screen]) at offset B: caption
// 0xda8de2bb in text box B +0x38; for the tracker's sub_0388fc0 partner its text +0xe0 in text box
// B +0x68, tinted with GetTeamInfo's m_08[0] colour (the text is passed as the format string,
// original behaviour); captions 0x66ecf79f / 0xc78d4035 in B +0xc8 / +0xf8; when sub_03fc910
// holds for the tracker's team, the string +0xfc8 (or 0xa761c32d when only +0xfc4 is set) in
// B +0x188; with +0xfcc > 0 the string 0xa251dfd5 formatted with it (sub_0be5380) in B +0x1b8;
// captions 0xbb271ea0 / 0x412dbc7e in B +0x128 / +0x158; and two coloured quads (textures B +0x08
// / B +0x98, rectangles B +0x18 / B +0xa8, colours B +0x28.. / B +0xb8.. with that alpha).  In
// every mode past the sub_03ed940 test it clears +0xfcc, +0xfc4 and +0xfc8.  Roles UNRESOLVED.
void sub_063fc70(Unk_14c8490* pElem, void* pWin)
{
    uint8_t* p = (uint8_t*)pElem;
    Unk_HudQuadState state;
    state.m_batch = pWin;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (pC == NULL)
        return;
    uint8_t* pB = *(uint8_t* const*)(pC + 0x10);
    if (pB == NULL)
        return;
    Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, g_15ffd00->m_508);
    if (pT == NULL)
        return;
    if (g_15c2aa0 == NULL)
        return;
    if (!sub_0385fc0(pT))
        return;
    const uint8_t* pL = (const uint8_t*)LookupPointer(0x9353ed16);
    if (pL == NULL)
        return;
    if (*(void* const*)(pL + 0x5e8) == NULL)
        return;
    g_15ffd00->SetDisplayWindowAspect((Unk_WindowContext*)pWin, true, 1, 0, 400.0f);   // rodata 0x10fe320
    if (!sub_0384e30(pT))
        return;
    if (sub_03ed940(g_15d5d40) == 0)
        return;
    if (*(const int32_t*)(g_15d5d40 + 0x57a8) == 3) {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)pB;
        // g_1526220 is the first of per-screen alpha floats here [V 0x63fdaf].
        const float alpha = (&g_1526220)[g_15ffd00->m_508];
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x38), pOff, alpha, sub_0be50f0(&g_1a89460, 0xda8de2bb));
        Unk_NetPlayerTracker* pOther = sub_0388fc0(pT);
        if (pOther != NULL) {
            const Unk_NetTeamInfo info = GetTeamInfo(g_15d5d40, pT->field_214, pOther->field_214, true);
            const uint32_t w = info.m_08[0];
            const float k = 0.0039215689f;   // rodata 0x10fe324
            const Unk_Vec4f tint = {{(float)(int32_t)(w & 0xff) * k, (float)(int32_t)((w >> 8) & 0xff) * k,
                                     (float)(int32_t)((w >> 16) & 0xff) * k, alpha}};
            sub_0af6470((const Unk_NdHudTextBox*)(pB + 0x68), pOff, &tint, 1.0f,
                        (const char*)((const uint8_t*)pOther + 0xe0));
        }
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0xc8), pOff, alpha, sub_0be50f0(&g_1a89460, 0x66ecf79f));
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0xf8), pOff, alpha, sub_0be50f0(&g_1a89460, 0xc78d4035));
        if (sub_03fc910(g_15d5d40, pT->field_214)) {
            const uint32_t id = *(const uint32_t*)(p + 0xfc8);
            if (id != 0)
                sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x188), pOff, alpha, sub_0be50f0(&g_1a89460, id));
            else if (p[0xfc4] != 0)
                sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x188), pOff, alpha, sub_0be50f0(&g_1a89460, 0xa761c32d));
        }
        const int32_t num = *(const int32_t*)(p + 0xfcc);
        if (num > 0) {
            char buf[0x80];
            sub_0be5380(&g_1a89460, buf, 0x80, 0xa251dfd5, num, 0);
            sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x1b8), pOff, alpha, buf);
        }
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x128), pOff, alpha, sub_0be50f0(&g_1a89460, 0xbb271ea0));
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x158), pOff, alpha, sub_0be50f0(&g_1a89460, 0x412dbc7e));
        if (sub_0af9d10(&state, pB + 0x08, NULL)) {
            const Unk_Vec4f color = {{*(const float*)(pB + 0x28), *(const float*)(pB + 0x2c), *(const float*)(pB + 0x30), alpha}};
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fdff0
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)(pB + 0x18), pOff, &color, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
        if (sub_0af9d10(&state, pB + 0x98, NULL)) {
            const Unk_Vec4f color = {{*(const float*)(pB + 0xb8), *(const float*)(pB + 0xbc), *(const float*)(pB + 0xc0), alpha}};
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)(pB + 0xa8), pOff, &color, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
    *(int32_t*)(p + 0xfcc) = 0;
    p[0xfc4] = 0;
    *(int32_t*)(p + 0xfc8) = 0;
}

// Fade of a timed entry: 1 - clamp((now - start) / (end - start), 0, 1), written as the image
// computes it (clamp, t * 0 + (1 - t), clamp).  INFERRED helper (inlined in 0x640210).
static inline float Tu623_FadeOut(float now, float start, float end)
{
    float f = (now - start) / (end - start);
    f = f > 0.0f ? f : 0.0f;
    f = f < 1.0f ? f : 1.0f;
    f = f * 0.0f + (1.0f - f);
    f = f > 0.0f ? f : 0.0f;
    return f < 1.0f ? f : 1.0f;
}

// @func 0x00640210
// Called by slot +0x18 when the hud flag 0x80000 is set, with the window context as the quad
// batch (rdi is not read).  With g_15c2aa0 set, the tracker of the hud's screen and layout L =
// LookupPointerInModule(0x9353ed16, 0x863652c5) +0x78 (not NULL-tested), now = g_15c2aa0 +0x10 /
// 300.  Every tracker of the same team (sub_03ec900, slot +0x20 (false)) holds eight 0x18-byte
// entries at +0x6e0: process handle {rec, id} and a start stamp +0x10 (1/300 s), live for L +0x1dc
// seconds.  (1) Texture L +0x1f0: per live entry whose process resolves and whose character
// (sub_07be6b0) fails its slot +0x6c0, a marker of size L +0x200 * the screen-marker scale at the
// process position + L +0x1e0 (sub_0af7260, margins 150 / 90), coloured by the own team's
// GetTeamInfo m_08[0] with alpha fade * g_1526220 [screen]; when the character's faction (+0x178)
// is an enemy of the team faction (sub_0062b00), the colour takes the other team's m_08[0], and
// with buff 0x840a302c on the entry's tracker the character's slot +0x298 (colour, 2) is called.
// (2) Texture L +0x208: for live entries whose process type (+0x38) is 0xc7730e56, slot +0x298
// (L +0x218, 1).  (3) When the player of tracker +0x1e4 exists, the tracker fails sub_0384e30 and
// has buff 0x8b1f1cb0: the first live entry of another team's tracker that targets that player
// draws texture L +0x248 (size L +0x258 * scale, white, faded) at the player's slot +0x7f0 point +
// (0, 0.5, 0, 0.5).  Roles INFERRED.
void sub_0640210(void* p, void* pWin)
{
    (void)p;
    Unk_HudQuadState state;
    state.m_batch = pWin;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (g_15c2aa0 == NULL)
        return;
    const U32 screen = g_15ffd00->m_508;
    Unk_NetPlayerTracker* pMe = GetMeNetPlayerTracker(g_15d5d40, screen);
    if (pMe == NULL)
        return;
    const int64_t iScreen = (int32_t)screen;
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5) + 0x78);
    const float now = (float)*(const int32_t*)(g_15c2aa0 + 0x10) / 300.0f;   // rodata 0x10fe32c
    const float k255 = 0.0039215689f;                                         // rodata 0x10fe334
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe010
    if (sub_0af9d10(&state, (void*)(pL + 0x1f0), NULL)) {
        for (U32 i = 0; i != 8; ++i) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (t == NULL || !t->vf_20(false) || pMe->field_214 != t->field_214)
                continue;
            for (int64_t off = 0x6f0; off != 0x7b0; off += 0x18) {
                const uint8_t* e = (const uint8_t*)t + off - 0x10;
                const float start = (float)*(const int32_t*)(e + 0x10) / 300.0f;
                const float end = start + *(const float*)(pL + 0x1dc);
                if (!(end > now))
                    continue;
                const float fade = Tu623_FadeOut(now, start, end);
                const float alpha = (&g_1526220)[iScreen];
                const Unk_NetTeamInfo info = GetTeamInfo(g_15d5d40, pMe->field_214, pMe->field_214, true);
                const uint32_t w = info.m_08[0];
                Unk_Vec4f col = {{k255 * (float)(int32_t)(w & 0xff), k255 * (float)(int32_t)((w >> 8) & 0xff),
                                  k255 * (float)(int32_t)((w >> 16) & 0xff), fade * alpha}};
                Process* pProc = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)e, *(const U32*)(e + 8));
                if (pProc == NULL)
                    continue;
                const Locator loc = ((BoundFrame*)((uint8_t*)pProc + 0xd0))->GetLocatorWs();
                const Process* pChar = sub_07be6b0(pProc);
                if (pChar == NULL)
                    continue;
                if (Unk_NetVSlot<bool (*)(const Process*)>(pChar, 0x6c0)(pChar))
                    continue;
                const float* lp = (const float*)&loc.m_pos;
                const float* add = (const float*)(pL + 0x1e0);
                const Unk_Vec4f pos = {{lp[0] + add[0], lp[1] + add[1], lp[2] + add[2], lp[3] + add[3]}};
                const uint8_t fac = *((const uint8_t*)pChar + 0x178);
                if (g_1645f10.sub_07ce550(fac, sub_0062b00((uint32_t)pMe->field_214))) {
                    const Unk_NetTeamInfo other = GetTeamInfo(g_15d5d40, pMe->field_214 == 0, pMe->field_214, true);
                    const uint32_t w2 = other.m_08[0];
                    col.m[0] = (float)(int32_t)(w2 & 0xff) * k255;
                    col.m[1] = (float)(int32_t)((w2 >> 8) & 0xff) * k255;
                    col.m[2] = (float)(int32_t)((w2 >> 16) & 0xff) * k255;
                    if (sub_0381fb0(t, 0x840a302c, NULL))
                        Unk_NetVSlot<void (*)(const Process*, const Unk_Vec4f*, int32_t)>(pChar, 0x298)(pChar, &col, 2);
                }
                Unk_NdHudScreenMarker mk;
                sub_0af7260(&mk, g_15ffd00->m_508, &pos, true, 150.0f, 90.0f);   // rodata 0x10fe338 / 0x10fe33c
                const Unk_HudVec2 sz = {*(const float*)(pL + 0x200) * mk.m_38, *(const float*)(pL + 0x204) * mk.m_38};
                const Unk_HudVec2 p0 = {mk.m_00.m[0] - sz.x * 0.5f, mk.m_00.m[1] - sz.y * 0.5f};   // rodata 0x10fe000
                const Unk_HudVec2 p1 = {sz.x + p0.x, sz.y + p0.y};
                const Unk_Vec4f c = col;
                Unk_HudQuad quad;
                sub_0af8000(&quad, &p0, &p1, &c, &c, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
        }
        sub_0af9ab0(&state, false);
    }
    if (sub_0af9d10(&state, (void*)(pL + 0x208), NULL)) {
        for (U32 i = 0; i != 8; ++i) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (t == NULL || !t->vf_20(false) || pMe->field_214 != t->field_214)
                continue;
            for (int64_t k = 0; k != 0xc0; k += 0x18) {
                const uint8_t* e = (const uint8_t*)t + 0x6e0 + k;
                const float end = (float)*(const int32_t*)(e + 0x10) / 300.0f + *(const float*)(pL + 0x1dc);
                if (!(end > now))
                    continue;
                Process* pProc = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)e, *(const U32*)(e + 8));
                if (pProc == NULL)
                    continue;
                if (!sub_0bebb00(*(const void* const*)((const uint8_t*)pProc + 0x38), 0xc7730e56))
                    continue;
                const Unk_Vec4f c = *(const Unk_Vec4f*)(pL + 0x218);
                Unk_NetVSlot<void (*)(Process*, const Unk_Vec4f*, int32_t)>(pProc, 0x298)(pProc, &c, 1);
            }
        }
        sub_0af9ab0(&state, false);
    }
    Character* pPlayer = GetPlayer(*(const I32*)((const uint8_t*)pMe + 0x1e4));
    if (pPlayer == NULL)
        return;
    if (sub_0384e30(pMe))
        return;
    if (!sub_0381fb0(pMe, 0x8b1f1cb0, NULL))
        return;
    bool found = false;
    float start = 0.0f;
    float end = 0.0f;
    for (int32_t i = 0; i < 8 && !found; ++i) {
        Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, (U32)i);
        if (t == NULL || !t->vf_20(false) || pMe->field_214 == t->field_214)
            continue;
        for (uint64_t k = 0; k < 8; ++k) {
            const uint8_t* e = (const uint8_t*)t + 0x6e0 + k * 0x18;
            Process* pProc = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)e, *(const U32*)(e + 8));
            if ((const void*)pProc != (const void*)pPlayer)
                continue;
            start = (float)*(const int32_t*)(e + 0x10) / 300.0f;
            end = start + *(const float*)(pL + 0x1dc);
            if (end > now) {
                found = true;   // the image jumps straight to the draw [V 0x640ab8]
                break;
            }
        }
    }
    if (!found)
        return;
    const float alpha = (&g_1526220)[iScreen];
    if (!sub_0af9d10(&state, (void*)(pL + 0x248), NULL))
        return;
    const float a = Tu623_FadeOut(now, start, end) * alpha;
    Unk_Vec4f v;
    Unk_NetVSlot<void (*)(Unk_Vec4f*, Character*)>(pPlayer, 0x7f0)(&v, pPlayer);   // sret [V 0x640b4e]
    const Unk_Vec4f pos = {{v.m[0] + 0.0f, v.m[1] + 0.5f, v.m[2] + 0.0f, v.m[3] + 0.5f}};   // rodata 0x10fe020
    Unk_NdHudScreenMarker mk;
    sub_0af7260(&mk, g_15ffd00->m_508, &pos, true, 150.0f, 90.0f);
    const Unk_HudVec2 sz = {*(const float*)(pL + 0x258) * mk.m_38, *(const float*)(pL + 0x25c) * mk.m_38};
    const Unk_HudVec2 p0 = {mk.m_00.m[0] - sz.x * 0.5f, mk.m_00.m[1] - sz.y * 0.5f};
    const Unk_HudVec2 p1 = {sz.x + p0.x, sz.y + p0.y};
    const Unk_Vec4f col = {{1.0f, 1.0f, 1.0f, a}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, &col, &col, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// In-TU functions 0x640d10 uses (defined further down; the image inlines both) (render-78).
Tu623_Marker sub_0644210(const Locator* pLoc, const Unk_Vec4f* pPoint, const Unk_Vec4f* pDir, const uint8_t* pObj,
                         Unk_NetPlayerTracker* pTracker, float a, float b, Unk_HudVec2 c, void* pArg);
void sub_06448d0(const Tu623_Marker* pM, float scale, Tu623_IconRec rec);

// Local z axis of a quaternion as the image computes it: (2 (xz + wy), 2 (yz - wx),
// 1 - 2 (x^2 + y^2)); lane 3 carries 2 (yz - wx) (not used by the callers)
// [V 0x640f57..0x640faf].
static inline Unk_Vec4f Tu623_QuatZAxis(__m128 q)
{
    const __m128 x = _mm_permute_ps(q, 0x00);
    const __m128 y = _mm_permute_ps(q, 0x55);
    const __m128 z = _mm_permute_ps(q, 0xaa);
    const __m128 w = _mm_permute_ps(q, 0xff);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_permute_ps(qq, 0x00), _mm_permute_ps(qq, 0x55)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), b);
    Unk_Vec4f r;
    _mm_storeu_ps(r.m, _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));   // rodata 0x10fe030
    return r;
}

static inline Unk_Vec4f Tu623_ToVec4f(const Unk_Vec4& v)
{
    Unk_Vec4f r;
    _mm_storeu_ps(r.m, v.m);
    return r;
}

// Object vtable slots +0x6c0 / +0x6c8 / +0x950 used as bool (al tested) [V 0x6418f2, 0x641be3,
// 0x6432d8]; unk/game-object.h declares Character::vf_6c0 void, so they are called through the
// vtable (same approach as unk/joint-modifiers.h).
static inline bool Tu623_ObjSlot(const void* pObj, size_t offset)
{
    return Unk_NetVSlot<bool (*)(const void*)>(pObj, offset)(pObj);
}

// @func 0x00640d10
// Called by the Draw slot (flag 0x80000) with p = element +0xbb0: the map / compass markers of
// the layout L = LookupPointer(0xaaf85af), all drawn with the Tu623_IconRec records of L
// (sub_06448d0 / sub_0644460, inlined) on markers built by sub_0644210 (inlined) relative to
// the view locator (the local player's position, rotation sub_0c6e0b0 of the z axis of the
// screen camera sub_074a020) with a = L +0, b = L +4, c = L +0x20 + L +0x48 / 2.
// Network games only (g_15c2aa0 set, sub_03ed940 != 0), with a tracker and a player character
// for the hud's screen that lacks buff 0xa0562c0.  In order:
//  * the own marker at c (direction (0, 1)) with rec L +0x28;
//  * in game type 2 without a respawn pool, or type 3 with sub_03ee150 == 1: a fade = 1 - clamp(
//    t / L +0x23c) of the time t (frames / 300) since p +0x404 (restarted when t passes
//    L +0x238); while it is positive, the enemy players (vf_20, other team, not sub_0384e30)
//    with rec L +0x240, m_10 = fade, m_14 = 1.1 - fade;
//  * the NPCs (NPC manager access): rec L +0xa8 (not friendly to the player, faction table
//    g_1645f10), L +0x118 (friendly), L +0x188 (friendly and slot +0x6c8) plus, with the
//    sub_03f5870 record of the NPC's +0xa8 id, an angle gauge (+0x8c * 2 pi - pi with icon
//    L +0x218 when +0x8c > 0, else pi - 2 pi * +0x88 with icon L +0x208) in rect L +0x228 at
//    the marker position, alpha g_1526220 [screen];
//  * buff 0x6347be22 is queried on the player and the result discarded (original behaviour);
//  * the other net players (with tracker queries): enemies rec L +0xe0 / L +0xa8 (m_30 set /
//    clear); team mates L +0x150 / L +0x118, or with sub_0388d70 rec L +0x188 and the same
//    gauge from tracker +0x4c4 / +0x4c0;
//  * for the team mates' eight 0x18-byte records at tracker +0x6e0 (handle, frame +0x10)
//    younger than LookupPointerInModule(0x9353ed16, 0x863652c5) +0x78 +0x1dc seconds: the
//    record's character with rec L +0xa8, m_10 fading out over that time;
//  * the own marker again with rec L +0x60: m_14 = clamp(age of player +0x5f4 / L +0x14), and
//    when it is 1 and slot +0x950 holds, the phase fmod(age of +0x600, L +0x18) / L +0x18 while
//    the age of +0x5fc is below L +0x18; colour override L +0x98 when sub_04695b0 < 1;
//  * the p +0x400 entries of p (0x20 bytes: position, packed colour (0 = rec colour), scale)
//    with rec {L +0x1d0, colour or L +0x1e0, L +0x1f0..+0x207} along the player's z axis.
void sub_0640d10(uint8_t* p)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (g_15c2aa0 == NULL)
        return;
    if (sub_03ed940(g_15d5d40) == 0)
        return;
    const U32 screen = g_15ffd00->m_508;
    Unk_NetPlayerTracker* pMe = GetMeNetPlayerTracker(g_15d5d40, screen);
    if (pMe == NULL)
        return;
    Character* pPlayer = sub_046ef40(Unk_ProcessFromHandle(pMe->field_08, pMe->field_10));
    if (pPlayer == NULL)
        return;
    uint8_t* const pP = (uint8_t*)pPlayer;
    BoundFrame* const pPlayerFrame = (BoundFrame*)(pP + 0xd0);
    const Locator playerLoc = pPlayerFrame->GetLocatorWs();
    if (g_151dbf8.sub_038d380(0xa0562c0, Unk_NetHandleOf((const Process*)pPlayer), NULL))
        return;
    const uint8_t* pL = (const uint8_t*)LookupPointer(0xaaf85af);
    if (pL == NULL)
        return;
    Locator view = pPlayerFrame->GetLocatorWs();
    const Locator cam = sub_074a020((I32)screen);
    const Unk_Vec4 camZ(_mm_loadu_ps(Tu623_QuatZAxis(cam.m_rot.m).m));
    view.m_rot = sub_0c6e0b0(camZ);

    const float a = *(const float*)pL;
    const float b = *(const float*)(pL + 4);
    const Unk_HudVec2 rpos = *(const Unk_HudVec2*)(pL + 0x20);
    const Unk_HudVec2 rsize = *(const Unk_HudVec2*)(pL + 0x48);
    const Unk_HudVec2 c = {rpos.x + rsize.x * 0.5f, rpos.y + rsize.y * 0.5f};   // rodata 0x10fe040

    Tu623_Marker m;
    m.m_pos = c;
    m.m_dir.x = 0.0f;
    m.m_dir.y = 1.0f;
    m.m_10 = 1.0f;
    m.m_14 = 0.0f;
    m.m_1c = 0;
    sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x28));

    const Unk_Vec4f playerZ = Tu623_QuatZAxis(playerLoc.m_rot.m);
    const float frame = (float)*(const int32_t*)(g_15c2aa0 + 0x10);

    // Enemy players while the respawn fade runs.
    const U32 mode = sub_03ed940(g_15d5d40);
    bool fadeOn = false;
    if (mode == 2)
        fadeOn = GetRespawnPool(g_15d5d40, (U32)pMe->field_214) == 0;
    else if (mode == 3)
        fadeOn = sub_03ee150(g_15d5d40, pMe->field_214) == 1;
    if (fadeOn) {
        const int32_t now = *(const int32_t*)(g_15c2aa0 + 0x10);
        float t = (float)(now - *(const int32_t*)(p + 0x404)) / 300.0f;
        if (t > *(const float*)(pL + 0x238)) {
            t = 0.0f;
            *(int32_t*)(p + 0x404) = now;
        }
        float k = t / *(const float*)(pL + 0x23c);
        k = k > 0.0f ? k : 0.0f;
        k = k < 1.0f ? k : 1.0f;
        const float fade = k * 0.0f + (1.0f - k);
        if (fade > 0.0f) {
            const float blend = 1.1f - fade;
            for (U32 i = 0; i < 8; ++i) {
                Unk_NetPlayerTracker* t2 = sub_03ec900(g_15d5d40, i);   // not NULL-tested [V 0x641300]
                if (!t2->vf_20(false))
                    continue;
                if (t2->field_214 == pMe->field_214)
                    continue;
                if (sub_0384e30(t2))
                    continue;
                Process* pProc = Unk_ProcessFromHandle(t2->field_08, t2->field_10);
                if (pProc == NULL)
                    continue;
                BoundFrame* pFrame = (BoundFrame*)((uint8_t*)pProc + 0xd0);
                const Unk_Vec4f pos = Tu623_ToVec4f(pFrame->GetLocatorWs().m_pos);
                const Unk_Vec4f dir = Tu623_QuatZAxis(pFrame->GetLocatorWs().m_rot.m);
                m = sub_0644210(&view, &pos, &dir, NULL, NULL, a, b, c, NULL);
                m.m_10 = fade;
                m.m_14 = blend;
                sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x240));
            }
        }
    }

    // NPCs.
    {
        Unk_NpcManagerAccess access;
        const U32 count = access.m_pMgr->m_numNpc;
        for (U32 i = 0; i < count; ++i) {
            Process* pNpc = sub_00c9250(access.m_pMgr, i);
            if (pNpc == NULL || Tu623_ObjSlot(pNpc, 0x6c0))
                continue;
            BoundFrame* pFrame = (BoundFrame*)((uint8_t*)pNpc + 0xd0);
            const Unk_Vec4f pos = Tu623_ToVec4f(pFrame->GetLocatorWs().m_pos);
            const Unk_Vec4f dir = Tu623_QuatZAxis(pFrame->GetLocatorWs().m_rot.m);
            m = sub_0644210(&view, &pos, &dir, NULL, NULL, a, b, c, NULL);
            if (!g_1645f10.sub_07ce520(*((const uint8_t*)pNpc + 0x178), pP[0x178])) {
                sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0xa8));
                continue;
            }
            if (!Tu623_ObjSlot(pNpc, 0x6c8)) {
                sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x118));
                continue;
            }
            sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x188));
            // UNRESOLVED: unk/game-net.h declares sub_03f5870 as returning a handle; the record
            // read here has floats at +0x88 / +0x8c.
            const uint8_t* pRec = (const uint8_t*)sub_03f5870(g_15d5d40, *(const U32*)((const uint8_t*)pNpc + 0xa8));
            if (pRec == NULL)
                continue;
            const float v = *(const float*)(pRec + 0x8c);
            if (v > 0.0f) {
                const Unk_Vec4f params = {{v * 6.2831855f + -3.1415927f, 0.0f, 0.0f, 0.0f}};
                if (!sub_0af9d10(&state, (void*)(pL + 0x218), &params))
                    continue;
            } else {
                const Unk_Vec4f params = {{-6.2831855f * *(const float*)(pRec + 0x88) + 3.1415927f, 0.0f, 0.0f, 0.0f}};
                if (!sub_0af9d10(&state, (void*)(pL + 0x208), &params))
                    continue;
            }
            const Unk_Vec4f col = {{1.0f, 1.0f, 1.0f, (&g_1526220)[(int32_t)screen]}};
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe0a0
            Unk_HudQuad quad;
            sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x228), &m.m_pos, &col, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    const float nowSec = frame / 300.0f;
    g_151dbf8.sub_038d490(0x6347be22, Unk_NetHandleOf((const Process*)pPlayer), 0.0f, NULL);   // result unused [V 0x64216e]

    // Other net players.
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* t2 = sub_03ec900(g_15d5d40, i);
        if (t2 == NULL || t2 == pMe || !t2->vf_20(false))
            continue;
        Character* pCh = sub_046ef40(Unk_ProcessFromHandle(t2->field_08, t2->field_10));
        if (pCh == NULL || Tu623_ObjSlot(pCh, 0x6c0))
            continue;
        BoundFrame* pFrame = (BoundFrame*)((uint8_t*)pCh + 0xd0);
        const Unk_Vec4f pos = Tu623_ToVec4f(pFrame->GetLocatorWs().m_pos);
        const Unk_Vec4f dir = Tu623_QuatZAxis(pFrame->GetLocatorWs().m_rot.m);
        m = sub_0644210(&view, &pos, &dir, pL, t2, a, b, c, pMe);
        if (pMe->field_214 != t2->field_214) {
            sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + (m.m_30 ? 0xe0 : 0xa8)));
            continue;
        }
        if (!sub_0388d70(t2)) {
            sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + (m.m_30 ? 0x150 : 0x118)));
            continue;
        }
        sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x188));
        const float v = *(const float*)((const uint8_t*)t2 + 0x4c4);
        if (v > 0.0f) {
            const Unk_Vec4f params = {{v * 6.2831855f + -3.1415927f, 0.0f, 0.0f, 0.0f}};
            if (!sub_0af9d10(&state, (void*)(pL + 0x218), &params))
                continue;
        } else {
            const Unk_Vec4f params = {{-6.2831855f * *(const float*)((const uint8_t*)t2 + 0x4c0) + 3.1415927f,
                                       0.0f, 0.0f, 0.0f}};
            if (!sub_0af9d10(&state, (void*)(pL + 0x208), &params))
                continue;
        }
        const Unk_Vec4f col = {{1.0f, 1.0f, 1.0f, (&g_1526220)[(int32_t)screen]}};
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe0a0
        Unk_HudQuad quad;
        sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x228), &m.m_pos, &col, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Recent records of the team mates.
    const uint8_t* pC = (const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* t2 = sub_03ec900(g_15d5d40, i);
        if (t2 == NULL || !t2->vf_20(false))
            continue;
        if (pMe->field_214 != t2->field_214)
            continue;
        for (U32 k = 0; k < 8; ++k) {
            const uint8_t* e = (const uint8_t*)t2 + 0x6e0 + k * 0x18;
            const float when = (float)*(const int32_t*)(e + 0x10) / 300.0f;
            if (!(when + *(const float*)(*(const uint8_t* const*)(pC + 0x78) + 0x1dc) > nowSec))
                continue;
            Process* pProc = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)e, *(const U32*)(e + 8));
            if (pProc == NULL || pProc == (Process*)pPlayer)
                continue;
            const Process* pObj = sub_07be6b0(pProc);
            if (pObj == NULL || Tu623_ObjSlot(pObj, 0x6c0))
                continue;
            BoundFrame* pFrame = (BoundFrame*)((uint8_t*)pProc + 0xd0);
            const Unk_Vec4f pos = Tu623_ToVec4f(pFrame->GetLocatorWs().m_pos);
            const Unk_Vec4f dir = Tu623_QuatZAxis(pFrame->GetLocatorWs().m_rot.m);
            Unk_NetPlayerTracker* t3 = sub_03f4800(g_15d5d40, (Process*)pObj);
            m = sub_0644210(&view, &pos, &dir, pL, t3, a, b, c, pMe);
            const float span = *(const float*)(*(const uint8_t* const*)(pC + 0x78) + 0x1dc);
            float x = (nowSec - when) / ((when + span) - when);
            x = x > 0.0f ? x : 0.0f;
            x = x < 1.0f ? x : 1.0f;
            x = x * 0.0f + (1.0f - x);
            x = x > 0.0f ? x : 0.0f;
            x = x < 1.0f ? x : 1.0f;
            m.m_10 = x;
            sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0xa8));
        }
    }

    // The own marker again (m_1c keeps its previous value unless set below; m_18 / m_30 are
    // not written).
    m.m_pos = c;
    m.m_dir.x = 0.0f;
    m.m_dir.y = 1.0f;
    m.m_10 = 1.0f;
    float k = (float)(g_156a480->field_250 - *(const int32_t*)(pP + 0x5f4)) / 300.0f / *(const float*)(pL + 0x14);
    k = k > 0.0f ? k : 0.0f;
    k = k < 1.0f ? k : 1.0f;
    k = k + (1.0f - k) * 0.0f;
    m.m_14 = k;
    if (k == 1.0f && Tu623_ObjSlot(pPlayer, 0x950)) {
        const float age = (float)(*(const int32_t*)(*(const uint8_t* const*)((const uint8_t*)GetContextProcess() + 0xb0) + 0x10) -
                                  *(const int32_t*)(pP + 0x5fc)) / 300.0f;
        const uint8_t* pCtx = (const uint8_t*)GetContextProcess();
        const float period = *(const float*)(pL + 0x18);
        if (period > age) {
            float ph = fmodf((float)(*(const int32_t*)(*(const uint8_t* const*)(pCtx + 0xb0) + 0x10) -
                                     *(const int32_t*)(pP + 0x600)) / 300.0f, period) / period;
            ph = ph > 0.0f ? ph : 0.0f;
            ph = ph < 1.0f ? ph : 1.0f;
            ph = ph + (1.0f - ph) * 0.0f;
            m.m_14 = ph;
        }
    }
    if (1.0f > sub_04695b0(pPlayer, pMe)) {
        m.m_1c = 1;
        m.m_20 = *(const Unk_Vec4f*)(pL + 0x98);
    }
    sub_06448d0(&m, 1.0f, *(const Tu623_IconRec*)(pL + 0x60));

    // Entries of p.
    const U32 n = *(const U32*)(p + 0x400);
    for (U32 j = 0; j < n; ++j) {
        const uint8_t* e = p + j * 0x20;
        m = sub_0644210(&view, (const Unk_Vec4f*)e, &playerZ, NULL, NULL, a, b, c, NULL);
        Tu623_IconRec rec;
        memcpy(rec.m_00, pL + 0x1d0, sizeof(rec.m_00));
        rec.m_10 = *(const Unk_Vec4f*)(pL + 0x1e0);
        const uint32_t w = *(const uint32_t*)(e + 0x10);
        if (w != 0) {
            const float s = 0.0039215689f;   // rodata 0x10fe0e0; unsigned conversion [V 0x6437c6]
            const Unk_Vec4f col = {{(float)(w & 0xff) * s, (float)((w >> 8) & 0xff) * s,
                                    (float)((w >> 16) & 0xff) * s, (float)(w >> 24) * s}};
            rec.m_10 = col;
        }
        memcpy((uint8_t*)&rec + 0x20, pL + 0x1f0, 0x18);
        sub_06448d0(&m, *(const float*)(e + 0x14), rec);
    }
}

// @func 0x006438c0
// Called by slot +0x18 (when sub_0384e30 holds) with the window context as the quad batch; rdi
// is not read.  In game mode 3, with layout +0x78 +0x08 (block B) and a tracker for the hud's
// screen that fails sub_0385fc0 and has a record (sub_0388f40): the background B +0x08 in the
// rectangle B +0x18 at offset B (colour B +0x28.. with the screen's alpha g_1526220 [screen]),
// the caption 0xfabf214c / 0xbc571c66 (g_15df2f8) in text box B +0x38, the record's text +0xe0
// in text box B +0x68, then the emblem of id sub_0388f80 (0xdf95da88 when 0) from the layout
// +0x28 +0xa8 list: fitted (scale min(w / ew, h / eh) in 0..1) into the box B +0x98 (size) /
// B +0xa0 (offset), coloured B +0xa8.., rotated by entry +0x94 degrees about its centre.
void sub_06438c0(void* p, void* pWin)
{
    (void)p;
    Unk_HudQuadState state;
    state.m_batch = pWin;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (*(const int32_t*)(g_15d5d40 + 0x57a8) != 3)
        return;
    const uint8_t* pL = (const uint8_t*)LookupPointer(0x9353ed16);
    if (pL == NULL)
        return;
    const uint8_t* pC = *(const uint8_t* const*)(pL + 0x78);
    if (pC == NULL)
        return;
    uint8_t* pB = *(uint8_t* const*)(pC + 8);
    if (pB == NULL)
        return;
    Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, g_15ffd00->m_508);
    if (pT == NULL)
        return;
    if (sub_0385fc0(pT))
        return;
    const uint8_t* pRec = (const uint8_t*)sub_0388f40(pT);
    if (pRec == NULL)
        return;
    // g_1526220 is the first of per-screen alpha floats here [V 0x64399e].
    const float alpha = (&g_1526220)[g_15ffd00->m_508];
    if (sub_0af9d10(&state, pB + 8, NULL)) {
        const Unk_Vec4f color = {{*(const float*)(pB + 0x28), *(const float*)(pB + 0x2c), *(const float*)(pB + 0x30), alpha}};
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe100
        Unk_HudQuad quad;
        sub_0af8320(&quad, (const Unk_HudColorRect*)(pB + 0x18), (const Unk_HudVec2*)pB, &color, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    const char* s = sub_0be50f0(&g_1a89460, g_15df2f8 != 0 ? 0xfabf214c : 0xbc571c66);
    sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x38), (const Unk_HudVec2*)pB, alpha, s);
    sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x68), (const Unk_HudVec2*)pB, alpha, (const char*)(pRec + 0xe0));
    U32 id = sub_0388f80(pT);
    if (id == 0)
        id = 0xdf95da88;
    const uint8_t* e = *(const uint8_t* const*)(*(const uint8_t* const*)(pL + 0x28) + 0xa8);
    while (e != NULL && *(const uint32_t*)(e + 8) != id)
        e = *(const uint8_t* const*)(e + 0xd0);
    if (e == NULL)
        return;
    const Unk_HudTexRef ref = sub_0af6720(*(const char* const*)(e + 0x30), *(const uint32_t*)(e + 0x40) == 0x4240ef2e);
    if (!sub_0af9ce0(&state, sub_0af6920(ref), NULL, NULL))
        return;
    const Unk_HudVec2 size = *(const Unk_HudVec2*)(pB + 0x98);
    const Unk_HudVec2 ext = *(const Unk_HudVec2*)(e + 0x44);
    const Unk_HudVec2 off = *(const Unk_HudVec2*)(pB + 0xa0);
    const float sx = size.x / ext.x;
    const float sy = size.y / ext.y;
    float k = sx < sy ? sx : sy;
    k = k < 1.0f ? k : 1.0f;
    k = k > 0.0f ? k : 0.0f;
    const float cx = size.x * 0.5f + off.x;
    const float cy = size.y * 0.5f + off.y;
    const float hx = ext.x * k * 0.5f;
    const float hy = ext.y * k * 0.5f;
    const Unk_HudVec2 base = *(const Unk_HudVec2*)pB;
    const Unk_HudVec2 p0 = {base.x + (cx - hx), base.y + (cy - hy)};
    const Unk_HudVec2 p1 = {(cx + hx) + base.x, (cy + hy) + base.y};
    const Unk_Vec4f col = {{*(const float*)(pB + 0xa8), *(const float*)(pB + 0xac), *(const float*)(pB + 0xb0), alpha}};
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, &col, &col, &uv0, &uv1, &white);
    const Unk_HudVec2 centre = {base.x + cx, base.y + cy};
    sub_0af8420(&quad, &centre, *(const float*)(e + 0x94) * 6.2831855f / 360.0f);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x00643d00
// Called by slot +0x18: the message set by 0x646e90 (+0x10f8 shown, ended once g_156a480 +0x58
// reaches +0x10f0, still drawn on that frame).  Measures the text +0xff0 with a copy of the
// layout's text box C +0x274 and draws, centred on x = 640 (320 when the player is down,
// 0x63f510 inlined) and at least x = 96, the background sprite C +0x264 sized to the text, then
// (when the 12-byte reference at +0xfe0 resolves to a texture) the icon of height C +0x260 scaled
// by the texture's height / width, and finally the text itself, passed as the format string
// (original behaviour), 10 pixels in from the left.
void sub_0643d00(Unk_14c8490* pElem)
{
    uint8_t* p = (uint8_t*)pElem;
    if (p[0x10f8] == 0)
        return;
    if (g_156a480->field_58 >= *(const int32_t*)(p + 0x10f0))
        p[0x10f8] = 0;
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    const U32 screen = g_15ffd00->m_508;
    if (GetMeNetPlayerTracker(g_15d5d40, screen) == NULL)
        return;
    const Unk_HudTexRef bg = sub_0af6800((void*)(pC + 0x264));
    Unk_NdHudTextBox box = *(const Unk_NdHudTextBox*)(pC + 0x274);
    const char* text = (const char*)(p + 0xff0);
    const Unk_HudVec2 sz = sub_0af5a10(&box, text, 1.0f);
    const float cx = sub_063f510((int32_t)screen) ? 320.0f : 640.0f;   // inlined [V 0x643dc5..0x643e33]
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe120
    const Unk_HudVec2 dir = {0.0f, 1.0f};                 // rodata 0x10fe130
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};                 // rodata 0x10fe140
    Unk_HudTexRef icon;
    icon.m_table = *(const uint64_t*)(p + 0xfe0);
    icon.m_index = *(const uint32_t*)(p + 0xfe8);
    void* pTex = NULL;
    void** ppTex = NULL;
    if (icon.m_words[0] != 0 && (pTex = sub_0af6920(icon)) != NULL &&
        GetNumTexturesByIndex((const Unk_TextureCollectionSet*)pTex, 0) != 0 &&
        (ppTex = (void**)GetTextureByIndex((const Unk_TextureCollectionSet*)pTex, 0, 0)) != NULL) {
        float aspect = 0.0f;
        if (sub_0b3fa80(*ppTex != NULL ? ppTex : ppTex + 1)->m_width != 0) {
            const float h = (float)sub_0b3fa80(*ppTex != NULL ? ppTex : ppTex + 1)->m_height;
            aspect = h / (float)sub_0b3fa80(*ppTex != NULL ? ppTex : ppTex + 1)->m_width;
        }
        const float ih = *(const float*)(pC + 0x260);
        const float iw = aspect * ih;
        const float w = sz.x + ih;
        float x = cx - w * 0.5f;
        x = 96.0f > x ? 96.0f : x;
        const Unk_HudVec2 pos = {x, box.m_y};
        const Unk_HudVec2 size = {w, sz.y};
        sub_0af6c00(NULL, bg, &white, false, true, pos, size, dir, uv0, uv1);
        const Unk_HudVec2 ipos = {x, 0.5f * sz.y + box.m_y - iw * 0.5f};
        const Unk_HudVec2 isize = {ih, iw};
        sub_0af6c00(NULL, icon, &white, false, true, ipos, isize, dir, uv0, uv1);
        box.m_x = x + ih + -10.0f;
        box.m_w = sz.x + 10.0f;
        const Unk_HudVec2 zero = {0.0f, 0.0f};
        sub_0af5c70(&box, &zero, 1.0f, text);
        return;
    }
    float x = sz.x * -0.5f + cx;
    x = 96.0f > x ? 96.0f : x;
    const Unk_HudVec2 pos = {x, box.m_y};
    sub_0af6c00(NULL, bg, &white, false, true, pos, sz, dir, uv0, uv1);
    box.m_x = x + -10.0f;
    box.m_w = sz.x + 10.0f;
    const Unk_HudVec2 zero = {0.0f, 0.0f};
    sub_0af5c70(&box, &zero, 1.0f, text);
}

// @func 0x00644170
// Slot +0x28: empty.
void Unk_14c8490::vf_28(void* p)
{
    (void)p;
}

// @func 0x00644180
// cos(x) * cos(3.5 x) (rodata 0x10fe390).  No callers in the database.
float sub_0644180(float x)
{
    const float c = cosf(x * 3.5f);
    return cosf(x) * c;
}

// @func 0x006441d0
// sin(x) * cos(3.5 x) (rodata 0x10fe394).  No callers in the database.
float sub_06441d0(float x)
{
    const float c = cosf(x * 3.5f);
    return sinf(x) * c;
}

// @func 0x00644210
// Builds a Tu623_Marker (sret): the offset of *pPoint from the locator, taken into the
// locator's space (inverse rotation) with y cleared, gives a unit direction n (1, 0, 0 for a
// near-zero offset) and a length d; v = clamp(t b - (1 - t) b, -|b|, |b|) with
// t = clamp((d + a) / 2a, 0, 1); position = c - (n.x, n.z) v.  The direction is *pDir (y
// cleared) in locator space, (x, z) normalised (1, 0 below 1.08e-19).  With a tracker, m_10 /
// m_14 / m_30 come from its queries and m_18 from pObj +0x1c when sub_0388ac0 holds; without,
// m_10 = 1, m_14 = 0.  No callers in the database; argument roles INFERRED.
Tu623_Marker sub_0644210(const Locator* pLoc, const Unk_Vec4f* pPoint, const Unk_Vec4f* pDir, const uint8_t* pObj,
                         Unk_NetPlayerTracker* pTracker, float a, float b, Unk_HudVec2 c, void* pArg)
{
    Tu623_Marker m;
    const __m128 q = _mm_loadu_ps((const float*)&pLoc->m_rot);
    __m128 local = UnkQ_InvRotate(q, _mm_sub_ps(_mm_loadu_ps(pPoint->m), _mm_loadu_ps((const float*)&pLoc->m_pos)));
    local = _mm_blend_ps(local, _mm_setzero_ps(), 2);
    const __m128 n2 = UnkV_Dot3(local, local);
    const __m128 n = UnkV_NormalizeOr(local, n2, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    const float d = _mm_cvtss_f32(UnkV_SafeSqrt(n2));
    float t = (d + a) / (a + a);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    float v = t * b - (1.0f - t) * b;
    const float nb = -b;
    const float lo = nb < b ? nb : b;
    const float hi = nb > b ? nb : b;
    v = v > lo ? v : lo;
    v = v < hi ? v : hi;
    const __m128 off = _mm_mul_ps(n, _mm_set1_ps(v));
    m.m_pos.x = c.x - _mm_cvtss_f32(off);
    m.m_pos.y = c.y - _mm_cvtss_f32(_mm_permute_ps(off, 0xaa));

    const __m128 dir = UnkQ_InvRotate(q, _mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps(pDir->m), 0xd));
    const float dx = _mm_cvtss_f32(dir);
    const float dz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(dir), 1)));
    const float len = sqrtf(dx * dx + dz * dz);
    Unk_HudVec2 u = {1.0f, 0.0f};
    if (len > 1.0842022e-19f) {   // rodata 0x10fe39c
        const float k = 1.0f / len;
        u.x = k * dx;
        u.y = k * dz;
    }
    m.m_dir = u;
    m.m_1c = 0;
    m.m_30 = 0;
    if (pTracker != NULL) {
        m.m_10 = sub_0381bf0(pTracker, pArg, 0);
        m.m_14 = sub_0382020(pTracker, pArg, 0);
        m.m_30 = sub_0388a00(pTracker);
        if (pObj != NULL && sub_0388ac0(pTracker))
            m.m_18 = *(const int32_t*)(pObj + 0x1c);
    } else {
        m.m_10 = 1.0f;
        m.m_14 = 0.0f;
    }
    return m;
}

// Packed colour word (r | g << 8 | b << 16 | a << 24) to floats times 1/255 (rodata 0x10fe3a0).
static inline Unk_Vec4f Tu623_UnpackColor(uint32_t w)
{
    const float k = 0.0039215689f;
    const Unk_Vec4f c = {{(float)(int32_t)(w & 0xff) * k, (float)(int32_t)((w >> 8) & 0xff) * k,
                          (float)(int32_t)((w >> 16) & 0xff) * k, (float)(int32_t)(w >> 24) * k}};
    return c;
}

// @func 0x00644460
// Draws the icon rec as a quad of rec size * scale centred on the marker (called by 0x640d10
// and 0x6448d0): colour = marker m_20 when m_1c is set, else rec m_10; when rec m_35 / m_36 is
// set, the colour of the other / own team (GetTeamInfo m_08[1], team = tracker 0 +0x214; the
// tracker is dereferenced before its NULL test, original behaviour); alpha *= marker m_10 *
// alpha * g_1526220.  The quad is rotated along the marker direction when rec m_34 is set
// (else direction (0, 1)).  Vertex +0x14 and m_color1 are not written.
void sub_0644460(const Tu623_Marker* pM, float scale, float alpha, Tu623_IconRec rec)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (!sub_0af9d10(&state, rec.m_00, NULL))
        return;
    const float dx = pM->m_dir.x;
    const float dy = pM->m_dir.y;
    const float w = scale * rec.m_20;
    const float h = scale * rec.m_24;
    Unk_Vec4f color = pM->m_1c ? pM->m_20 : rec.m_10;
    if (rec.m_35 != 0 || rec.m_36 != 0) {
        Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, 0);
        const int32_t team = *(const int32_t*)((const uint8_t*)pT + 0x214);
        if (pT != NULL) {
            if (rec.m_35 != 0) {
                const Unk_NetTeamInfo info = GetTeamInfo(g_15d5d40, (team + 1) % 2, team, true);
                color = Tu623_UnpackColor(info.m_08[1]);
            } else if (rec.m_36 != 0) {
                const Unk_NetTeamInfo info = GetTeamInfo(g_15d5d40, team, team, true);
                color = Tu623_UnpackColor(info.m_08[1]);
            }
        }
    }
    color.m[3] = g_1526220 * (alpha * (color.m[3] * pM->m_10));
    const float sx = rec.m_34 ? dx : 0.0f;
    const float sy = rec.m_34 ? dy : 1.0f;
    const float A = sx * w * 0.5f;
    const float B = sy * w * 0.5f;
    const float C = sy * h * 0.5f;
    const float D = sx * h * -0.5f;
    const float x0 = pM->m_pos.x;
    const float y0 = pM->m_pos.y;
    const __m128 c4 = _mm_loadu_ps(color.m);
    Unk_HudVertex v[4];
    v[0].m_pos[0] = (x0 - A) - C;  v[0].m_pos[1] = (y0 - B) - D;  v[0].m_pos[2] = 0.0f;
    v[0].m_uv.x = 0.0f;            v[0].m_uv.y = 0.0f;
    v[1].m_pos[0] = C + (x0 - A);  v[1].m_pos[1] = D + (y0 - B);  v[1].m_pos[2] = 0.0f;
    v[1].m_uv.x = 1.0f;            v[1].m_uv.y = 0.0f;
    v[2].m_pos[0] = C + (A + x0);  v[2].m_pos[1] = D + (B + y0);  v[2].m_pos[2] = 0.0f;
    v[2].m_uv.x = 1.0f;            v[2].m_uv.y = 1.0f;
    v[3].m_pos[0] = (A + x0) - C;  v[3].m_pos[1] = (B + y0) - D;  v[3].m_pos[2] = 0.0f;
    v[3].m_uv.x = 0.0f;            v[3].m_uv.y = 1.0f;
    v[0].m_color0 = Unk_Vec4(c4);
    v[1].m_color0 = Unk_Vec4(c4);
    v[2].m_color0 = Unk_Vec4(c4);
    v[3].m_color0 = Unk_Vec4(c4);
    Unk_HudQuad quad;
    sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x006448d0
// Draws the icon twice: blended by the marker's m_14 when 0 < m_14 < 1 (scale lerped towards
// scale * rec m_30, alpha 1 - m_14), then plainly unless rec m_37 is set.  No callers.
void sub_06448d0(const Tu623_Marker* pM, float scale, Tu623_IconRec rec)
{
    const float k = pM->m_14;
    if (k > 0.0f && 1.0f > k)
        sub_0644460(pM, scale * rec.m_30 * k + (1.0f - k) * scale, k * 0.0f + (1.0f - k), rec);
    if (rec.m_37 == 0)
        sub_0644460(pM, scale, 1.0f, rec);
}

// @func 0x006449b0
// Word +0 of entry n of the list at (LookupPointer(0x9353ed16) +0x58) +0x168, linked through
// +0xf0 (entry 1 is the head; n - 1 steps when n >= 2); 0 past the end.  No callers.
uint32_t sub_06449b0(int32_t n)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x58);
    const uint8_t* pE = *(const uint8_t* const*)(pL + 0x168);
    for (int32_t i = n; i >= 2; --i) {
        if (pE == NULL)
            break;
        pE = *(const uint8_t* const*)(pE + 0xf0);
    }
    return pE != NULL ? *(const uint32_t*)pE : 0;
}

// File-local overlay: a 0x84-byte block cleared as a whole by 0x644bc0 (four 32-byte stores and
// one word [V]); its type is UNRESOLVED.
struct Tu623_Block84
{
    uint32_t m_words[0x21];
};

// @func 0x00644a10
// Called by 0x61c240: draws a 100 x 100 quad scaled by `size` and centred on *pPos (rect
// size * (100, 100) at size * (-50, -50)) with texture sub_0af6920(ref) and colour *pColor, after
// setting the textures with the parameter vector (angle01 * 2 pi - pi, timer / 300, 0, 0) through
// sub_0af9830 on a quad state with a NULL batch.  The rect's texcoord corners are not written.
// The only caller also loads xmm2..xmm4 (0x61c240: 30, 50, marker +0x34); they are never read here.
void sub_0644a10(const Unk_HudVec2* pPos, Unk_HudTexRef ref, const Unk_Vec4f* pColor, float size, float angle01,
                 float /*c*/, float /*d*/, float /*e*/)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const Unk_Vec4f params = {{angle01 * 6.2831855f + -3.1415927f,
                               (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f, 0.0f, 0.0f}};
    Unk_HudTextures tex;
    sub_0af8800(&tex, sub_0af6920(ref), NULL, NULL, NULL);
    if (!sub_0af9830(&state, &tex, &params))
        return;
    Unk_HudRect rect;
    rect.m_x = size * -50.0f;
    rect.m_y = size * -50.0f;
    rect.m_w = size * 100.0f;
    rect.m_h = size * 100.0f;
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe1a0
    Unk_HudQuad quad;
    sub_0af8210(&quad, &rect, pPos, pColor, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x00644bc0
// Clears 0x84 bytes.  No callers in the database.
void sub_0644bc0(void* p)
{
    Tu623_Block84 zero = {};
    *(Tu623_Block84*)p = zero;
}

// @func 0x00644bf0
// Element +0x580 +0xa64 (hud.cpp 0x612780): copies the string a (0x80 bytes, terminated at +0x7f),
// stores b at +0x84, the clock word g_156a480 +0x130 at +0x80 and clears +0x88 / +0x8c.  The
// shared declaration says a is not read; it is strncpy's source [V 0x644c02].
void sub_0644bf0(void* p, void* a, uint32_t b)
{
    uint8_t* q = (uint8_t*)p;
    strncpy((char*)q, (const char*)a, 0x80);
    q[0x7f] = 0;
    *(uint32_t*)(q + 0x84) = b;
    *(uint32_t*)(q + 0x80) = g_156a480->field_130;
    *(uint32_t*)(q + 0x88) = 0;
    *(uint32_t*)(q + 0x8c) = 0;
}

// File-local overlay of the text run handed to sub_0bac160 (Unk_NdTextRun, opaque in unk/movie.h).
// The copy in 0x644c70 takes +0x00..+0x43, the four 16-byte rows at +0x50 and +0x90..+0x95, so the
// rows are a non-trivial vector type as in Unk_HudTextParams (unk/ndlib-gui.h), whose first
// fields this resembles [V 0x644d70..0x644dcc].  INFERRED beyond the touched offsets.
struct Tu623_TextRun
{
    uint8_t  pad_00[0x28];
    uint32_t m_28;          // packed colour; 0x644c70 replaces its low byte
    uint8_t  pad_2c[8];
    uint8_t  m_34;          // bit 2: drawn unchanged by 0x644c70
    uint8_t  pad_35[3];
    void*    m_38;          // user pointer read by the callback 0x644c50
    uint32_t m_40;
    Unk_Vec4 m_rows[4];     // +0x50
    uint32_t m_90;
    uint16_t m_94;
};

float sub_0644c70(uint8_t* pMsg, void* ctx, const Tu623_TextRun* pRun);

// @func 0x00644c50
// Callback stored by 0x63f580 / 0x63f9e0: forwards to 0x644c70(run +0x38, ctx, run) (tail call;
// the result is sub_0bac160's float).
float sub_0644c50(void* ctx, const Tu623_TextRun* pRun)
{
    return sub_0644c70((uint8_t*)pRun->m_38, ctx, pRun);
}

// @func 0x00644c70
// Draws a text run of the message block at element +0xa64 (filled by 0x644bf0): unless run +0x34
// bit 2 is set, t = (g_156a480 +0x130 - block +0x80) / 300 * 4 + block +0x88 * -0.1, the run's
// colour low byte becomes (ramp(t, 0, 1) - ramp(t, 9, 10)) * 255 (sub_0c6ee60), +0x8c keeps the
// largest +0x88 seen, +0x88 counts the calls, and byte +0 is cleared once t passes 10 on the
// call whose count equals that maximum.
float sub_0644c70(uint8_t* pMsg, void* ctx, const Tu623_TextRun* pRun)
{
    if (pRun->m_34 & 4)
        return sub_0bac160(ctx, (const Unk_NdTextRun*)pRun);
    const float t = (float)(int32_t)(g_156a480->field_130 - *(const uint32_t*)(pMsg + 0x80)) / 300.0f * 4.0f +
                    (float)*(const int32_t*)(pMsg + 0x88) * -0.1f;
    const float in = sub_0c6ee60(t, 0.0f, 1.0f);
    const float out = sub_0c6ee60(t, 9.0f, 10.0f);
    const float a = in - out;
    const int32_t n = *(const int32_t*)(pMsg + 0x88);
    int32_t m = *(const int32_t*)(pMsg + 0x8c);
    if (m < n)
        m = n;
    *(int32_t*)(pMsg + 0x8c) = m;
    if (m != 0 && t > 10.0f && n == m)
        pMsg[0] = 0;
    *(int32_t*)(pMsg + 0x88) = n + 1;
    Tu623_TextRun run = *pRun;
    run.m_28 = (run.m_28 & 0xffffff00) | (uint32_t)(int32_t)(a * 255.0f);
    return sub_0bac160(ctx, (const Unk_NdTextRun*)&run);
}

void sub_0646a10(const uint8_t* pRefs, int32_t a, int32_t b, const Unk_HudVec2* pPos, const Unk_HudVec2* pSize,
                 int32_t c, int32_t d, int32_t e);

// @func 0x00644e10
// Called by 0x63fb30 (rdi is not read).  With block B = (LookupPointer(0x9353ed16) +0x78) +0x18
// and the object LookupPointer(0x0aaf85af) (offset at +0x20): draws the round clock in text box B,
// as "%02i:%02i" of clamp(n - time / 300, 0, n) seconds (n = sub_03eddd0, time from sub_03edb40)
// or "--:--" when n <= 0 (the text is passed as the format string); when sub_03f05a0 holds and the
// options byte g_151f734 +0x58 is clear it is tinted towards (1, 0, 0) over the last 0.3 of each
// second and sound 0x66c2e047 plays as in 0x646930.  With b set, draws the two team panels through
// 0x645a70: tracker 0's team and the other ((team + 1) % 2; tracker 0 is not NULL-tested, original
// behaviour), each with its respawn pool (0x645a20, inlined in the image), the scale B +0xc0 for
// the team with the larger pool (1.0 otherwise), the alpha g_1526220, GetTeamInfo, the text boxes
// B +0x30 / B +0x90 and the panels B +0xc4 / B +0x1a4; between them ":" in text box B +0x60 when
// the game type (sub_03ed940) is 2.
void sub_0644e10(void* p, bool b)
{
    (void)p;
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (pC == NULL)
        return;
    uint8_t* pB = *(uint8_t* const*)(pC + 0x18);
    if (pB == NULL)
        return;
    const uint8_t* pL = (const uint8_t*)LookupPointer(0x0aaf85af);
    if (pL == NULL)
        return;
    const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x20);
    const Unk_NdHudTextBox* pBox = (const Unk_NdHudTextBox*)pB;
    char buf[0x10];   // INFERRED size: the slot is shared with the first GetTeamInfo result [V rbp-0x50]
    const I32 n = sub_03eddd0(g_15d5d40);
    if (n > 0) {
        I32 t;
        sub_03edb40(&t, g_15d5d40);
        float v = (float)(n - (int32_t)((float)t / 300.0f));   // rodata 0x10fe3ec
        const float fn = (float)n;
        v = v < fn ? v : fn;      // vminps
        v = v > 0.0f ? v : 0.0f;  // vmaxps
        const int32_t secs = (int32_t)v;
        sprintf(buf, "%02i:%02i", secs / 60 % 60, secs % 60);
        if (sub_03f05a0(g_15d5d40) && g_151f734[0x58] == 0) {
            const float fn2 = (float)n;
            I32 t2;
            sub_03edb40(&t2, g_15d5d40);
            const float x = (float)t2 / -300.0f + fn2;   // rodata 0x10fe3f0
            const float frac = x - floorf(x);
            float k = (frac + -0.7f) / 0.3f;              // rodata 0x10fe3f4 / 0x10fe3f8
            k = k > 0.0f ? k : 0.0f;
            k = k < 1.0f ? k : 1.0f;
            k = k + (1.0f - k) * 0.0f;
            k = k > 0.0f ? k : 0.0f;
            k = k < 1.0f ? k : 1.0f;
            k = k > 0.0f ? k : 0.0f;
            k = k < 1.0f ? k : 1.0f;
            const Unk_Vec4f tint = {{k * 0.0f + 1.0f, 1.0f - k, 1.0f - k, k * 0.0f + 1.0f}};
            sub_0af6470(pBox, pOff, &tint, 1.0f, buf);
            if (frac + *(const float*)((const uint8_t*)g_156a480 + 0x60) > 1.0f) {
                alignas(16) uint8_t info[0x220];
                sub_07033f0(info, 0x66c2e047, 0);
                sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
            }
        } else {
            sub_0af5c70(pBox, pOff, 1.0f, buf);
        }
    } else {
        strcpy(buf, "--:--");   // two immediate stores in the image [V 0x645053]
        sub_0af5c70(pBox, pOff, 1.0f, buf);
    }
    if (!b)
        return;
    Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, 0);
    const I32 team = pT->field_214;
    const I32 other = (team + 1) % 2;
    const int32_t ownPool = (int32_t)sub_0645a20((U32)team);     // inlined in the image [V 0x6450b9..0x6450e2]
    const int32_t otherPool = (int32_t)sub_0645a20((U32)other);  // inlined in the image [V 0x6450f9..0x64512e]
    const Unk_NetTeamInfo ownInfo = GetTeamInfo(g_15d5d40, team, team, true);
    const Unk_NetTeamInfo otherInfo = GetTeamInfo(g_15d5d40, other, team, true);
    sub_0645a70(NULL, 0, team, ownPool, ownPool > otherPool ? *(const float*)(pB + 0xc0) : 1.0f, *pOff, g_1526220,
                ownInfo, *(const Unk_NdHudTextBox*)(pB + 0x30), *(const Tu623_TeamPanel*)(pB + 0xc4));
    if (sub_03ed940(g_15d5d40) == 2)
        sub_0af5c70((const Unk_NdHudTextBox*)(pB + 0x60), pOff, 1.0f, ":");
    sub_0645a70(NULL, 1, other, otherPool, otherPool > ownPool ? *(const float*)(pB + 0xc0) : 1.0f, *pOff, g_1526220,
                otherInfo, *(const Unk_NdHudTextBox*)(pB + 0x90), *(const Tu623_TeamPanel*)(pB + 0x1a4));
}

// @func 0x006454e0
// Called by 0x63fb30 with the five 12-byte icon references at element +0xaf4.  With block B =
// *(LookupPointer(0x9353ed16) +0x78) and a tracker for the hud's screen: the value e = word +0x14
// of the tracker's net-stats record (sub_03d05d0 on g_15c3b60 + 0x68 with tracker +0x1e4) is
// placed among the five ascending thresholds +0x0c..+0x1c of the sub_03fed30 record.  At or above
// the threshold that sub_03ff0e0 selects (1..4 -> +0x0c..+0x18, else +0x1c) one white sprite of
// icon (sub_03ff0e0 - 1) is drawn (that index is not range-checked, original behaviour); otherwise
// the two-layer fill sprite 0x646a10 (inlined in the image) of the band e falls in (below +0x0c:
// icon 0 grey and filling over 0..+0x0c).  Position = hud +0x5c8 + B +0x40, size = hud +0x5c8 +
// B +0x38 (both offset by the hud vector [V 0x64561e, 0x645618]).  The results of sub_0af54e0(
// 0x56494a9d, 0) and GetTeamInfo are unused (original behaviour).
void sub_06454e0(uint8_t* p)
{
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (pC == NULL)
        return;
    const uint8_t* pB = *(const uint8_t* const*)pC;
    if (pB == NULL)
        return;
    Unk_NetPlayerTracker* pT = GetMeNetPlayerTracker(g_15d5d40, g_15ffd00->m_508);
    if (pT == NULL)
        return;
    sub_0af54e0(0x56494a9d, 0);
    GetTeamInfo(g_15d5d40, pT->field_214, pT->field_214, true);
    const uint8_t* pStat = (const uint8_t*)sub_03d05d0(g_15c3b60 + 0x68, *(const U32*)((const uint8_t*)pT + 0x1e4));
    const int32_t e = *(const int32_t*)(pStat + 0x14);
    const Unk_HudVec2 base = {g_15ffd00->m_5c8, g_15ffd00->m_5cc};
    I32 tmp = -1;
    const uint8_t* pRec = (const uint8_t*)sub_03fed30(g_15d5d40, &tmp);
    if (pRec == NULL)
        return;
    const int32_t mode = sub_03ff0e0(g_15d5d40);
    const int32_t* pMax;
    switch (mode) {   // jump table 0x10fe480
    case 1:  pMax = (const int32_t*)(pRec + 0x0c); break;
    case 2:  pMax = (const int32_t*)(pRec + 0x10); break;
    case 3:  pMax = (const int32_t*)(pRec + 0x14); break;
    case 4:  pMax = (const int32_t*)(pRec + 0x18); break;
    default: pMax = (const int32_t*)(pRec + 0x1c); break;
    }
    const Unk_HudVec2 pos = {base.x + *(const float*)(pB + 0x40), base.y + *(const float*)(pB + 0x44)};
    const Unk_HudVec2 size = {base.x + *(const float*)(pB + 0x38), base.y + *(const float*)(pB + 0x3c)};
    const int32_t* th = (const int32_t*)(pRec + 0x0c);
    if (e >= *pMax) {
        Unk_HudTexRef ref;
        ref.m_table = *(const uint64_t*)(p + (int64_t)(mode - 1) * 12);
        ref.m_index = *(const uint32_t*)(p + (int64_t)(mode - 1) * 12 + 8);
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe1b0
        const Unk_HudVec2 dir = {0.0f, 1.0f};                 // rodata 0x10fe1c0
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};                 // rodata 0x10fe1d0
        sub_0af6c00(NULL, ref, &white, false, true, pos, size, dir, uv0, uv1);
        return;
    }
    if (e >= th[3])
        sub_0646a10(p, 3, 4, &pos, &size, th[3], th[4], e);
    else if (e >= th[2])
        sub_0646a10(p, 2, 3, &pos, &size, th[2], th[3], e);
    else if (e >= th[1])
        sub_0646a10(p, 1, 2, &pos, &size, th[1], th[2], e);
    else if (e >= th[0])
        sub_0646a10(p, 0, 1, &pos, &size, th[0], th[1], e);
    else
        sub_0646a10(p, 0, 0, &pos, &size, 0, th[0], e);
}

// @func 0x00645a20
// Respawn pool of player `index`: GetRespawnPool when the game type (sub_03ed940) is 2, else the
// word +0x2404 of the 0x24c-byte record `index` of g_15c3b60 (called by 0x344380).
U32 sub_0645a20(U32 index)
{
    if (sub_03ed940(g_15d5d40) == 2)
        return GetRespawnPool(g_15d5d40, index);
    return *(const U32*)(g_15c3b60 + (uint64_t)index * 0x24c + 0x2404);
}

// File-local static of 0x645a70: per team, the four g_15c2aa0 +0x10 stamps (tracker +0x270) of
// its listed players.  The image guards a zero store of 0x20 bytes (guard 0x1600470, data
// 0x1600450), so the row type has a constructor [V 0x645d58..0x645d85].  INFERRED layout.
struct Tu623_TeamStamps
{
    int32_t m[4];
    Tu623_TeamStamps() { m[0] = 0; m[1] = 0; m[2] = 0; m[3] = 0; }
};

// @func 0x00645a70
// One team panel (called by 0x644e10 for both teams and by 0x344380).  side 0 lays the panel out
// leftwards, side 1 rightwards; count is printed "%02i".  The text box (a copy) gets its scale
// multiplied by scale, its y moved by (scale - 1) * -20 and the colour of info m_08[1]; when the
// game type (sub_03ed940) is 2 the count is drawn there (sub_0af48c0, the text as format) and,
// for scale > 1, the quad panel +0xc0 at pos + panel +0xd8 of size panel +0xd0.  Then up to 8
// trackers (sub_03ec900) whose slot +0x20 (false) holds and whose team (+0x214) matches are
// listed: sub_0384e30 per player in a four-entry local and tracker +0x270 in the static row of the
// team (neither is bounded at four, original behaviour).  Per listed player i a frame (panel
// +0xa0) and the slot texture (panel +0x20 / +0x60 [min(i, 3)]) at pos + panel +0x00 + i (side 1)
// or 3 - i (side 0) steps of panel +0x18, shifted by (scale - 1) * panel +0x10, size panel +0x08,
// colour info m_08[1] (alpha halved for a flagged player) times alpha; for a flagged player the
// overlay panel +0xb0, white, as a square of half size panel +0x08 .x * k / 2 around the slot
// centre, k popping in over the first half second since its stamp (and wobbling by
// 0.2 sin(2 pi (age - 0.25)) after a quarter).  Finally, with sub_03ee1f0 > 1 and block
// B = *(LookupPointer(0x9353ed16) +0x78), ceil(n / 2) pips (texture id word +0 of B +0x30 record
// R, size R +0x14, step R +0x1c, y R +0x20, colour R +0x30..+0x38 with alpha 1.0 for the pips
// within the team's respawn pool g_15c3b60 [team] +0x2404 (counted from the left for side 1, from
// the right for side 0), 0.35 otherwise).  Roles INFERRED.
void sub_0645a70(void* pBatch, int32_t side, int32_t team, int32_t count, float scale, Unk_HudVec2 pos, float alpha,
                 Unk_NetTeamInfo info, Unk_NdHudTextBox box, Tu623_TeamPanel panel)
{
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    char buf[0x20];   // INFERRED size [V rbp-0x80 .. rbp-0x60]
    sprintf(buf, "%02i", count);
    const float k255 = 0.0039215689f;   // rodata 0x10fe408
    const uint32_t w = info.m_08[1];
    const float ca = (float)(int32_t)(w >> 24) * k255;
    const float cb = (float)(int32_t)((w >> 16) & 0xff) * k255;
    const float cg = (float)(int32_t)((w >> 8) & 0xff) * k255;
    const float cr = (float)(int32_t)(w & 0xff) * k255;
    box.m_scale = scale * box.m_scale;
    const float s1 = scale + -1.0f;   // rodata 0x10fe400
    box.m_y = s1 * -20.0f + box.m_y;  // rodata 0x10fe404
    box.m_color[0] = cr;
    box.m_color[1] = cg;
    box.m_color[2] = cb;
    box.m_color[3] = ca;
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe200
    if (sub_03ed940(g_15d5d40) == 2) {
        sub_0af48c0(pBatch == NULL, &box, &pos, alpha, buf);
        if (scale > 1.0f && sub_0af9d10(&state, panel.m_c0.m, NULL)) {
            const Unk_HudVec2 p0 = {pos.x + panel.m_d8.x, pos.y + panel.m_d8.y};
            const Unk_HudVec2 p1 = {panel.m_d0.x + p0.x, panel.m_d0.y + p0.y};
            const Unk_Vec4f col = {{cr, cg, cb, alpha * ca}};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &p0, &p1, &col, &col, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
    static Tu623_TeamStamps s_stamps[2];
    int32_t flagged[4];
    int32_t n = 0;
    Tu623_TeamStamps* pStamps = &s_stamps[(int64_t)team];
    for (U32 i = 0; i != 8; ++i) {
        Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
        if (t == NULL || !t->vf_20(false) || t->field_214 != team)
            continue;
        flagged[n] = sub_0384e30(t);
        pStamps->m[n] = t->field_270;
        ++n;
    }
    if (n > 0) {
        // The colour is decoded from info m_08[1] again here [V 0x645e46].
        const Unk_Vec4f c = {{cr, cg, cb, ca}};
        const Unk_Vec4f cHalf = {{cr, cg, cb, ca * 0.5f}};   // rodata 0x10fe210
        for (int64_t i = 0; (int32_t)i != n; ++i) {
            Unk_Vec4f col = c;
            Tu623_TexSrc tex;
            if (team != 0) {
                switch ((uint32_t)i) {   // jump table 0x10fe498
                case 0:  tex = panel.m_60[0]; break;
                case 1:  tex = panel.m_60[1]; break;
                case 2:  tex = panel.m_60[2]; break;
                default: tex = panel.m_60[3]; break;
                }
            } else {
                switch ((uint32_t)i) {   // jump table 0x10fe4a8
                case 0:  tex = panel.m_20[0]; break;
                case 1:  tex = panel.m_20[1]; break;
                case 2:  tex = panel.m_20[2]; break;
                default: tex = panel.m_20[3]; break;
                }
            }
            const int32_t isFlagged = flagged[i];
            if (isFlagged != 0)
                col = cHalf;
            const Unk_HudVec2 base = {pos.x + panel.m_00.x, pos.y + panel.m_00.y};
            const float fi = (float)(int32_t)i;
            Unk_HudVec2 pp;
            if (side != 0) {
                pp.x = s1 * panel.m_10.x + (base.x + fi * panel.m_18.x);
                pp.y = s1 * panel.m_10.y + (base.y + fi * panel.m_18.y);
            } else {
                const float fj = (float)(3 - (int32_t)i);
                pp.x = (base.x + fj * panel.m_18.x) - s1 * panel.m_10.x;
                pp.y = (base.y + fj * panel.m_18.y) - s1 * panel.m_10.y;
            }
            col.m[3] = col.m[3] * alpha;
            const Unk_HudVec2 size = panel.m_08;
            if (sub_0af9d10(&state, panel.m_a0.m, NULL)) {
                const Unk_HudVec2 p1 = {size.x + pp.x, size.y + pp.y};
                Unk_HudQuad quad;
                sub_0af8000(&quad, &pp, &p1, &col, &col, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
            if (sub_0af9d10(&state, tex.m, NULL)) {
                const Unk_HudVec2 p1 = {size.x + pp.x, size.y + pp.y};
                Unk_HudQuad quad;
                sub_0af8000(&quad, &pp, &p1, &col, &col, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
            if (isFlagged == 0)
                continue;
            tex = panel.m_b0;
            col = white;
            const float age = (float)(*(const int32_t*)(g_15c2aa0 + 0x10) - pStamps->m[i]) / 300.0f;   // rodata 0x10fe410
            float k = 1.0f;
            if (0.5f > age) {
                float u = age * 4.0f;
                u = u > 0.0f ? u : 0.0f;
                u = u < 1.0f ? u : 1.0f;
                u = u + (1.0f - u) * 2.2f;   // rodata 0x10fe41c
                k = u * (u * u);
                if (age > 0.25f) {
                    const float a2 = age + -0.25f;
                    const float x = a2 * 3.1415927f;
                    const float sn = sinf(x + x) * 0.2f;   // rodata 0x10fe42c
                    float v = 4.0f * a2;
                    v = v > 0.0f ? v : 0.0f;
                    v = v < 1.0f ? v : 1.0f;
                    k = k - (v * 0.0f + (1.0f - v) * sn);
                }
            }
            if (!sub_0af9d10(&state, tex.m, NULL))
                continue;
            Unk_HudVec2 c0 = {pos.x + panel.m_00.x, pos.y + panel.m_00.y};
            if (side != 0) {
                c0.x = c0.x + panel.m_18.x * fi;
                c0.y = c0.y + panel.m_18.y * fi;
                c0.x = c0.x + panel.m_10.x * s1;
                c0.y = c0.y + panel.m_10.y * s1;
            } else {
                const float fj = (float)(3 - (int32_t)i);
                c0.x = c0.x + fj * panel.m_18.x;
                c0.y = c0.y + fj * panel.m_18.y;
                c0.x = c0.x - panel.m_10.x * s1;
                c0.y = c0.y - panel.m_10.y * s1;
            }
            const Unk_HudVec2 sz = panel.m_08;
            const float h = sz.x * k * 0.5f;
            c0.x = c0.x + sz.x * 0.5f;   // rodata 0x10fe220
            c0.y = c0.y + sz.y * 0.5f;
            col.m[3] = col.m[3] * alpha;
            const Unk_HudVec2 p0 = {c0.x - h, c0.y - h};
            const Unk_HudVec2 p1 = {c0.x + h, c0.y + h};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &p0, &p1, &col, &col, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
    const I32 players = sub_03ee1f0(g_15d5d40);
    if (players <= 1)
        return;
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (pC == NULL)
        return;
    const uint8_t* pB = *(const uint8_t* const*)pC;
    if (pB == NULL)
        return;
    const int32_t m = (int32_t)__builtin_ceilf((float)players * 0.5f);   // vroundss 0xa
    if (m <= 0)
        return;
    const uint8_t* R = *(const uint8_t* const*)(pB + 0x30);
    const int32_t pool = *(const int32_t*)(g_15c3b60 + (uint64_t)(uint32_t)team * 0x24c + 0x2404);
    const float pr = *(const float*)(R + 0x30);
    const float pg = *(const float*)(R + 0x34);
    const float pb = *(const float*)(R + 0x38);
    const Unk_HudVec2 dir = {0.0f, 1.0f};   // rodata 0x10fe230
    if (side != 0) {
        for (int32_t j = 0; j != m; ++j) {
            R = *(const uint8_t* const*)(pB + 0x30);
            const float step = *(const float*)(R + 0x1c);
            const bool lit = j < pool;
            const Unk_HudVec2 off = {20.0f + (step + ((float)j + -1.0f) * step), *(const float*)(R + 0x20) + 0.0f};   // rodata 0x10fe430
            const Unk_HudTexRef ref = sub_0af54e0(*(const uint32_t*)R, 1);
            const Unk_HudVec2 pp = {pos.x + panel.m_00.x + off.x, pos.y + panel.m_00.y + off.y};
            const Unk_HudVec2 size = *(const Unk_HudVec2*)(*(const uint8_t* const*)(pB + 0x30) + 0x14);
            const Unk_Vec4f col = {{pr, pg, pb, lit ? 1.0f : 0.35f}};   // rodata 0x10fe490
            sub_0af6c00(pBatch, ref, &col, false, true, pp, size, dir, uv0, uv1);
        }
    } else {
        const int32_t first = m - pool;
        for (int32_t j = 0; j != m; ++j) {
            R = *(const uint8_t* const*)(pB + 0x30);
            const float step = *(const float*)(R + 0x1c);
            const bool lit = j >= first;
            const Unk_HudVec2 off = {step + ((float)j + -1.0f) * step, *(const float*)(R + 0x20) + 0.0f};
            const Unk_HudTexRef ref = sub_0af54e0(*(const uint32_t*)R, 1);
            const Unk_HudVec2 pp = {pos.x + panel.m_00.x + off.x, pos.y + panel.m_00.y + off.y};
            const Unk_HudVec2 size = *(const Unk_HudVec2*)(*(const uint8_t* const*)(pB + 0x30) + 0x14);
            const Unk_Vec4f col = {{pr, pg, pb, lit ? 1.0f : 0.35f}};
            sub_0af6c00(pBatch, ref, &col, false, true, pp, size, dir, uv0, uv1);
        }
    }
}

// @func 0x00646920
// Empty; no callers and no table references (arguments UNRESOLVED).
void sub_0646920()
{
}

// @func 0x00646930
// Tail-called by hud.cpp 0x60fd30: when sub_03eddd0 is positive, sub_03f05a0 holds and the
// options byte g_151f734 +0x58 is clear, plays sound 0x66c2e047 each time the fractional part
// of n - time / 300 (time from sub_03edb40) plus g_156a480 +0x60 passes 1.  The first
// sub_03edb40 result is unused (original behaviour).
void sub_0646930()
{
    const I32 n = sub_03eddd0(g_15d5d40);
    if (n <= 0)
        return;
    I32 t0;
    sub_03edb40(&t0, g_15d5d40);
    if (!sub_03f05a0(g_15d5d40))
        return;
    if (g_151f734[0x58] != 0)
        return;
    const float fn = (float)n;
    I32 t;
    sub_03edb40(&t, g_15d5d40);
    const float x = (float)t / -300.0f + fn;
    if (x - floorf(x) + *(const float*)((const uint8_t*)g_156a480 + 0x60) > 1.0f) {
        alignas(16) uint8_t info[0x220];
        sub_07033f0(info, 0x66c2e047, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
    }
}

// @func 0x00646a10
// Two sprites at *pPos of size *pSize: texture a of the 12-byte references at pRefs (grey
// (0.2, 0.2, 0.2, 0.75) when a == b, else white), then texture b filled from the bottom by
// clamp((e - c) / (d - c), 0, 1) (uv0 (0, 1 - t)).  No callers in the database.
void sub_0646a10(const uint8_t* pRefs, int32_t a, int32_t b, const Unk_HudVec2* pPos, const Unk_HudVec2* pSize,
                 int32_t c, int32_t d, int32_t e)
{
    Unk_HudTexRef ref;
    ref.m_table = *(const uint64_t*)(pRefs + (int64_t)a * 12);
    ref.m_index = *(const uint32_t*)(pRefs + (int64_t)a * 12 + 8);
    const Unk_HudVec2 dir = {0.0f, 1.0f};   // rodata 0x10fe270
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};   // rodata 0x10fe280
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    if (a == b) {
        const Unk_Vec4f grey = {{0.2f, 0.2f, 0.2f, 0.75f}};   // rodata 0x10fe290
        sub_0af6c00(NULL, ref, &grey, false, true, *pPos, *pSize, dir, uv0, uv1);
    } else {
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe260
        sub_0af6c00(NULL, ref, &white, false, true, *pPos, *pSize, dir, uv0, uv1);
    }
    float t = (float)(e - c) / (float)(d - c);
    t = t < 1.0f ? t : 1.0f;   // vminps / vmaxps
    t = t > 0.0f ? t : 0.0f;
    const float r = 1.0f - t;
    Unk_HudTexRef ref2;
    ref2.m_table = *(const uint64_t*)(pRefs + (int64_t)b * 12);
    ref2.m_index = *(const uint32_t*)(pRefs + (int64_t)b * 12 + 8);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    const Unk_HudVec2 pos = {pPos->x + 0.0f, pPos->y + r * pSize->y};
    const Unk_HudVec2 size = {pSize->x, t * pSize->y};
    const Unk_HudVec2 uvf = {0.0f, r};
    sub_0af6c00(NULL, ref2, &white, false, true, pos, size, dir, uvf, uv1);
}

// @func 0x00646b70
// Element +0x580 +0xaf4 (hud.cpp 0x612c60): finds id a among the eight words +0x5c, or stores it
// in the first zero word, and stamps that slot's word +0x3c [i] with g_156a480 +0x250; nothing
// when all eight are taken by other ids.
void sub_0646b70(void* p, int32_t a)
{
    int32_t* pIds = (int32_t*)((uint8_t*)p + 0x5c);
    // Q14: Share the store for a vacant ID across the eight slots.
    int32_t* slot = pIds;
    int i;
    for (i = 0; i < 8; ++i, ++slot) {
        if (*slot == a)
            goto found;
        if (*slot == 0)
            break;
    }
    if (i == 8)
        return;
    *slot = a;
found:
    ((int32_t*)((uint8_t*)p + 0x3c))[i] = g_156a480->field_250;
}

// @func 0x00646c70
// As 0x646b70 with the ids at +0x9c and the stamps at +0x7c (hud.cpp 0x612c80).
void sub_0646c70(void* p, int32_t a)
{
    int32_t* pIds = (int32_t*)((uint8_t*)p + 0x9c);
    // Q14: Share the store for a vacant ID across the eight slots.
    int32_t* slot = pIds;
    int i;
    for (i = 0; i < 8; ++i, ++slot) {
        if (*slot == a)
            goto found;
        if (*slot == 0)
            break;
    }
    if (i == 8)
        return;
    *slot = a;
found:
    ((int32_t*)((uint8_t*)p + 0x7c))[i] = g_156a480->field_250;
}

static inline float Tu623_Clamp01(float x)
{
    x = x > 0.0f ? x : 0.0f;   // maxss
    return x < 1.0f ? x : 1.0f;   // minss
}

// @func 0x00646db0
// Element +0x580 (hud.cpp 0x6127e0): appends a 0x20-byte entry at +0xbb0 (at most 32, count
// +0xfb0): the 16 bytes at a, the colour b packed as bytes r | g << 8 | b << 16 | a << 24 (each
// clamped to 0..1 and times 255; 0 when b is NULL) and f.
void sub_0646db0(Unk_HudElem580* p, void* a, void* b, float f)
{
    uint8_t* q = (uint8_t*)p;
    const int64_t n = *(const int32_t*)(q + 0xfb0);
    if (n > 0x1f)
        return;
    *(Unk_Vec4f*)(q + 0xbb0 + n * 0x20) = *(const Unk_Vec4f*)a;
    uint32_t packed = 0;
    const float* c = (const float*)b;
    if (c != NULL) {
        const int32_t ia = (int32_t)(Tu623_Clamp01(c[3]) * 255.0f);
        const int32_t ir = (int32_t)(Tu623_Clamp01(c[0]) * 255.0f);
        const int32_t ig = (int32_t)(Tu623_Clamp01(c[1]) * 255.0f);
        const int32_t ib = (int32_t)(Tu623_Clamp01(c[2]) * 255.0f);
        packed = (uint32_t)(uint8_t)ir | ((uint32_t)ia << 24) | ((uint32_t)(uint8_t)ig << 8) |
                 ((uint32_t)(uint8_t)ib << 16);
    }
    const int64_t m = *(const int32_t*)(q + 0xfb0);
    *(uint32_t*)(q + 0xbc0 + m * 0x20) = packed;
    *(float*)(q + 0xbc4 + m * 0x20) = f;
    *(int32_t*)(q + 0xfb0) = (int32_t)m + 1;
}

// @func 0x00646e90
// Element +0x580 (hud.cpp 0x612d50): unless a message is up (+0x10f8) with a higher priority
// (+0x10f4 < a), takes the message: priority a, text b (0x100 bytes at +0xff0, terminated at
// +0x10ef), d at +0xfec, the 12 bytes at c at +0xfe0, and end time *e + g_156a480 +0x58 at +0x10f0.
bool sub_0646e90(Unk_HudElem580* p, int32_t a, void* b, void* c, int32_t d, const int32_t* e)
{
    uint8_t* q = (uint8_t*)p;
    if (q[0x10f8] != 0 && *(const int32_t*)(q + 0x10f4) < a)
        return false;
    q[0x10f8] = 1;
    *(int32_t*)(q + 0x10f4) = a;
    strncpy((char*)(q + 0xff0), (const char*)b, 0x100);
    q[0x10ef] = 0;
    *(int32_t*)(q + 0xfec) = d;
    *(uint32_t*)(q + 0xfe8) = *(const uint32_t*)((const uint8_t*)c + 8);
    *(uint64_t*)(q + 0xfe0) = *(const uint64_t*)c;
    *(int32_t*)(q + 0x10f0) = *e + g_156a480->field_58;
    return true;
}

// @func 0x00646f30
// Destructor: empty (the base destructor is declared out of line, see hud-inventory.cpp).
Unk_14c8490::~Unk_14c8490()
{
}
// @func 0x00646f40 sym=_ZN11Unk_14c8490D0Ev
// (D0: operator delete only in the image.)
