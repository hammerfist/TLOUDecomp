// hud-inventory.cpp
//
// TU 620 (0x626d10..0x639ab1, 28 functions).  Reconstruction by render-47.
// Original path (TU source path, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-inventory.cpp
//
// Inventory HUD: two HUD element classes (Unk_14c8050 and Unk_14c80a8, unk/render.h render-47
// section; names are placeholders by vtable address), a sprite-sheet cell drawer shared with other HUD
// TUs (sub_06274b0), a test on g_15f5110 +0x2fc used by many game TUs (sub_0626d10) and the slot
// drawing helpers around 0x635650.
//
// Reconstructed here (21): the six vtable stubs 0x639a60..0x639ab0, 0x626d10, 0x626d30, 0x626de0,
// 0x6274b0, 0x6355d0, 0x636790, 0x637930 (batch 4); 0x6275b0 (Unk_14c8050 +0x30), 0x62e860
// DrawBuffs, 0x635650, 0x626e30, 0x6282e0 (Unk_14c8050 +0x18) (batch 5); 0x635a70 (batch 6);
// 0x627730, 0x628a40 (batch 7).  render-51 added 0x6367c0 (draws DrawBuffs' Hinv_BuffInfo) and
// 0x631170 (page 0xf5c07c3a), with the helpers Hinv_Word / Hinv_SlotN; both compile, neither
// byte-matches with stock clang 3.8.1 (same call sequence, different block layout and frame).
// Not reconstructed (left open, not claimed):
//   Over about 8 KB (skipped by the assignment): 0x637a90 (8140, Unk_14c80a8 +0x18), 0x62c2d0
//   (9610), 0x62eb40 (9774), 0x6298f0 (10712), 0x6327d0 (11768).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // StringId32, U32, U8 (needed by game-player.h and render.h)
#include "unk/render.h"        // Unk_14c8050 / Unk_14c80a8, HUD quads, g_15ffd00, sub_0b3fa80
#include "unk/script.h"        // LookupPointer
#include "unk/game-player.h"   // g_15f5110
#include "unk/ndlib-gui.h"     // Unk_HudDrawQueue g_181db90, Unk_HudDrawItem
#include "unk/ndlib-util.h"    // sub_0be8750
#include "unk/game-net.h"       // GetMeNetPlayerTracker, g_15d5d40, sub_0384e30, g_158d680
#include "unk/text.h"           // sub_0be50f0, g_1a89460
#include "unk/startup.h"        // g_156a480
#include <math.h>               // sinf (_FSin)

#define HINV_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-inventory.cpp"

// 0x635650 (defined below): draws one 0x2c-byte slot record.
void sub_0635650(void* a0, void* a1, const void* pLayout, const void* pRec, uint32_t flag, float x, float a,
                 float b, float w);
// Later functions of this TU used before their definitions (declared above the markers).  The
// first argument of the drawers is not read [abi]; vf_18 passes `this`.
void sub_0627730(float alpha);
void sub_0628a40(void* a0, void* pBatch, const void* p, float alpha);
void sub_06298f0(void* a0, void* pBatch, float alpha);
void sub_062c2d0(void* a0, void* pBatch, float alpha);
void DrawBuffs(void* a0, void* pBatch, float alpha);
void sub_062eb40(void* a0, void* pBatch, float alpha);
void sub_0631170(void* a0, void* pBatch, float alpha);
void sub_06327d0(void* pElem, void* pBatch, float alpha);   // rdi is read [abi]
// hud-quad.cpp defines 0xaf9ce0 as void; the image tests al after the call [V 0x6286b5], which is
// sub_0af9830's result left in rax (see sub_0af9d10 in unk/render.h).
bool sub_0af9ce0(Unk_HudQuadState* pState, void* tex0, void* tex1, const Unk_Vec4f* pColor);

// Inline PushItem of hud-draw-queue.h for a 0x18-byte item (inlined in 0x6275b0 and 0x6282e0).
static inline void Hinv_PushItem(uint32_t type)
{
    Unk_HudDrawQueue* pQueue = &g_181db90;
    void* itemPlace = pQueue->m_arena.Allocate(0x18, 0x10, "", 0, "");
    RECON_ASSERTF(itemPlace, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h", "PushItem",
                  0xcc, "HudDrawQueue is out of space");
    Unk_HudDrawItem* pItem = (Unk_HudDrawItem*)itemPlace;
    Unk_HudListNode zero = { NULL, NULL };
    *(Unk_HudListNode*)pItem = zero;
    pItem->m_type = type;
    Unk_HudListNode* pLast = pQueue->m_list.m_prev;
    pItem->m_next = pLast->m_next;
    pItem->m_prev = pLast;
    pLast->m_next->m_prev = pItem;
    pItem->m_prev->m_next = pItem;
}
void sub_06367c0(void* a0, void* pBatch, const struct Hinv_BuffInfo* pInfo, float alpha);

// 0x635650 and its helpers: SSE maxss / minss operand order (the second operand wins when unordered).
static inline float Hinv_Max(float a, float b) { return a > b ? a : b; }
static inline float Hinv_Min(float a, float b) { return a < b ? a : b; }

// DrawBuffs (0x62e860) fills this 0xe0-byte block on the stack (zeroed first) and passes it to
// 0x6367c0.  Field roles are not known; offsets [V 0x62e885..0x62eb06].
struct Hinv_BuffEntry                 // 0x14 bytes, one per buff slot (8 at most)
{
    uint32_t m_00;                    // buff record +0x0c
    uint32_t m_04;                    // player object +0x17f4 + 4 i
    uint32_t m_08;                    // level table entry +4 (0 past the end)
    uint32_t m_0c;                    // buff record +0x04
    uint8_t  m_10;                    // buff record +0x10 (level count, low byte)
    uint8_t  m_11;                    // player object +0x17ec + i, plus 1
    uint8_t  m_12;
    uint8_t  m_13;                    // bit i of player object +0x24e4
};
struct Hinv_BuffInfo
{
    Hinv_BuffEntry m_entries[8];      // +0x00
    uint64_t m_a0;                    // +0xa0
    uint32_t m_a8;                    // +0xa8
    uint32_t m_ac;                    // +0xac 0xad58adeb
    uint32_t m_b0;
    uint32_t m_b4;                    // +0xb4 0xde0772bb when the selected slot's bit is set
    uint32_t m_b8;                    // +0xb8 sub_0be8750 result
    uint32_t m_bc;                    // +0xbc 0x07604596
    uint32_t m_c0;                    // +0xc0 player object +0x24cc
    uint32_t m_c4;                    // +0xc4 player object +0x24c8
    uint32_t m_c8;                    // +0xc8 player object +0x24e4
    uint32_t m_cc;                    // +0xcc LookupPointer(0xc24a083e) +0x10
    uint32_t m_d0;                    // +0xd0 LookupPointer(0xc24a083e) +0x14
    uint32_t m_d4;                    // +0xd4 player object +0x24dc
    uint8_t  m_d8;                    // +0xd8 slot count (at most 8)
    uint8_t  m_d9;                    // +0xd9 player object +0x1184
    uint8_t  m_da;                    // +0xda
    uint8_t  m_db;                    // +0xdb selected slot, player object +0x1768
    uint32_t m_dc;                    // +0xdc 0x75c4218c
};

// Word of the player's slot record at offset offB (+0xa8c0 in the alternate copy, chosen by the same
// test as sub_0626d10, inlined) [V 0x6277cd..0x627810, 0x627d19..0x627d6d].
static inline const uint32_t* Hinv_Slot(const uint8_t* pObj, uint32_t offB)
{
    const uint8_t* pBase = g_156abe0 + (int64_t)*(const int32_t*)(pObj + 0x1744) * 0x21c0 +
                           (int64_t)*(const int32_t*)(pObj + 0x1748) * 0x48;
    const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
    const bool alt = (uint8_t)v != 0 && v < 0x100;
    return (const uint32_t*)(pBase + offB + (alt ? 0xa8c0 : 0));
}

// sub_0626e30's quarter quads (four unrolled copies in the image [V 0x6270c8..0x627477]).
static inline const Unk_Vec4f* Hinv_PickColor(uint8_t mask1, uint8_t mask2, uint8_t bit, const Unk_Vec4f* pA,
                                              const Unk_Vec4f* pB, const Unk_Vec4f* pMix)
{
    if (mask1 & bit)
        return pB;
    return (mask2 & bit) ? pMix : pA;
}
static inline void Hinv_DrawQuarter(Unk_HudQuadState* pState, const Unk_HudVec2* p0, const Unk_HudVec2* half,
                                    const Unk_HudVec2* uv0, const Unk_HudVec2* uv1, const Unk_Vec4f* pSel)
{
    Unk_HudVec2 q1;
    q1.x = half->x + p0->x;
    q1.y = half->y + p0->y;
    const Unk_Vec4f color = *pSel;
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd5e0
    Unk_HudQuad quad;
    sub_0af8000(&quad, p0, &q1, &color, &color, uv0, uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}

// @func 0x00626d10
// The low byte of g_15f5110 +0x2fc is set and the high byte is clear (16-bit value < 0x100).
bool sub_0626d10()
{
    const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
    return (v < 0x100) & ((uint8_t)v != 0);
}

// @func 0x00626d30
// Aspect (height / width) of the texture of sub_0409f40(p), or -1 when p, the object or the
// width is 0.  The texture is the object's +0 when set, else +8; it is looked up three times.
float sub_0626d30(void* p)
{
    if (p == NULL)
        return -1.0f;
    uint8_t* pObj = (uint8_t*)sub_0409f40(p);
    if (pObj == NULL)
        return -1.0f;
    void* const* ppTex = *(void**)pObj != NULL ? (void* const*)pObj : (void* const*)(pObj + 8);
    if (sub_0b3fa80(ppTex)->m_width == 0)
        return -1.0f;
    ppTex = *(void**)pObj != NULL ? (void* const*)pObj : (void* const*)(pObj + 8);
    const float h = (float)sub_0b3fa80(ppTex)->m_height;
    ppTex = *(void**)pObj != NULL ? (void* const*)pObj : (void* const*)(pObj + 8);
    return h / (float)sub_0b3fa80(ppTex)->m_width;
}

// @func 0x00626de0
// The base members are written here (Unk_NdHudElement declares no constructor): m_08 = 0x40,
// m_0c = 1, m_10 = m_14 = 0 (rodata 0x10fd5c0); m_18 is not written.
Unk_14c8050::Unk_14c8050(const void* pHud)
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x40;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_40 = 1.0f;
    Field20() = **(void* const* const*)((const uint8_t*)pHud + 0x28);
}

// @func 0x00626e30
// Two-layer sheet icon (see unk/render.h).  The quads are centred in *pPos .. *pPos + *pSize: the
// first two at size m_2c, the rest at size m_30.  uv0 / uv1 are reused between the quads and the
// quarter UVs are built from uv0 as read after the second quad (0, 0).  All quads use alpha 1.
void sub_0626e30(Unk_HudQuadState* pState, const Unk_6274b0Sheet* pSheet, uint8_t mask1, uint8_t mask2,
                 const Unk_HudVec2* pSize, const Unk_HudVec2* pPos, const Unk_Vec4f* pColor, float t)
{
    Unk_HudVec2 size = *pSize;
    Unk_HudVec2 inner;
    inner.x = pSheet->m_2c * size.x;
    inner.y = pSheet->m_2c * size.y;
    Unk_HudVec2 corner;
    corner.x = pPos->x + (size.x - inner.x) * 0.5f;
    corner.y = pPos->y + (size.y - inner.y) * 0.5f;
    Unk_HudVec2 p1;
    p1.x = inner.x + corner.x;
    p1.y = inner.y + corner.y;
    Unk_HudVec2 uv0 = {0.5f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    {
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd5e0
        Unk_HudQuad quad;
        sub_0af8000(&quad, &corner, &p1, pColor, pColor, &uv0, &uv1, &white);
        sub_0af9970(pState, &quad, 1.0f);
    }

    uv0.x = 0.0f;
    uv0.y = 0.0f;
    uv1.x = 0.5f;
    uv1.y = 1.0f;
    Unk_Vec4f color;
    for (int i = 0; i < 4; ++i)
        color.m[i] = pColor->m[i] * pSheet->m_34.m[i];
    {
        Unk_HudVec2 q1;
        q1.x = corner.x + inner.x;
        q1.y = corner.y + inner.y;
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &corner, &q1, &color, &color, &uv0, &uv1, &white);
        sub_0af9970(pState, &quad, 1.0f);
    }

    size = *pSize;
    inner.x = pSheet->m_30 * size.x;
    inner.y = pSheet->m_30 * size.y;
    corner.x = pPos->x + (size.x - inner.x) * 0.5f;
    corner.y = pPos->y + (size.y - inner.y) * 0.5f;
    if ((uint8_t)(mask2 | mask1) == 0) {
        Unk_HudVec2 q1;
        q1.x = inner.x + corner.x;
        q1.y = inner.y + corner.y;
        for (int i = 0; i < 4; ++i)
            color.m[i] = pColor->m[i] * pSheet->m_54.m[i];
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &corner, &q1, &color, &color, &uv0, &uv1, &white);
        sub_0af9970(pState, &quad, 1.0f);
        return;
    }

    Unk_Vec4f colA, colB, colMix;
    for (int i = 0; i < 4; ++i) {
        colA.m[i] = pColor->m[i] * pSheet->m_54.m[i];
        colB.m[i] = pColor->m[i] * pSheet->m_44.m[i];
        colMix.m[i] = pColor->m[i] * (pSheet->m_44.m[i] + t * (pSheet->m_54.m[i] - pSheet->m_44.m[i]));
    }
    Unk_HudVec2 half;
    half.x = inner.x * 0.5f;
    half.y = inner.y * 0.5f;
    const float u = uv0.x;
    const float v = uv0.y;
    Unk_HudVec2 p0;
    // Quarter 1 (bit 1): top left.
    p0 = corner;
    uv1.x = u + 0.25f;
    uv1.y = v + 0.5f;
    Hinv_DrawQuarter(pState, &p0, &half, &uv0, &uv1, Hinv_PickColor(mask1, mask2, 1, &colA, &colB, &colMix));
    // Quarter 2 (bit 2): bottom left.
    p0.x = corner.x + 0.0f;
    p0.y = corner.y + half.y;
    uv0.x = 0.0f + u;
    uv0.y = v + 0.5f;
    uv1.x = u + 0.25f;
    uv1.y = 1.0f + v;
    Hinv_DrawQuarter(pState, &p0, &half, &uv0, &uv1, Hinv_PickColor(mask1, mask2, 2, &colA, &colB, &colMix));
    // Quarter 3 (bit 4): bottom right.
    p0.x = corner.x + half.x;
    p0.y = corner.y + half.y;
    uv0.x = u + 0.25f;
    uv0.y = v + 0.5f;
    uv1.x = u + 0.5f;
    uv1.y = 1.0f + v;
    Hinv_DrawQuarter(pState, &p0, &half, &uv0, &uv1, Hinv_PickColor(mask1, mask2, 4, &colA, &colB, &colMix));
    // Quarter 4 (bit 8): top right.
    p0.x = corner.x + half.x;
    p0.y = corner.y + 0.0f;
    uv0.x = u + 0.25f;
    uv0.y = 0.0f + v;
    uv1.x = u + 0.5f;
    uv1.y = v + 0.5f;
    Hinv_DrawQuarter(pState, &p0, &half, &uv0, &uv1, Hinv_PickColor(mask1, mask2, 8, &colA, &colB, &colMix));
}

// @func 0x006274b0
// Draws cell `index` of a sprite sheet: u0 = (index % cols) / cols, v0 = (index / cols) / rows,
// one cell wide and high; from *pPos to *pPos + *pSize, colour *pColor * sheet +0x34 for both
// corners and white as the second colour, alpha 1.  a3, a4 and f are not read.
void sub_06274b0(Unk_HudQuadState* pState, const Unk_6274b0Sheet* pSheet, uint32_t index, bool a3, bool a4,
                 const Unk_HudVec2* pSize, const Unk_HudVec2* pPos, const Unk_Vec4f* pColor, float f)
{
    (void)a3;
    (void)a4;
    (void)f;
    const float cellU = 1.0f / (float)(uint64_t)pSheet->m_cols;
    const float cellV = 1.0f / (float)(uint64_t)pSheet->m_rows;
    Unk_Vec4f color;
    for (int i = 0; i < 4; ++i)
        color.m[i] = pColor->m[i] * pSheet->m_34.m[i];
    const uint32_t col = index % pSheet->m_cols;
    const uint32_t row = index / pSheet->m_cols;
    Unk_HudVec2 uv0;
    uv0.x = cellU * (float)(int32_t)col;
    uv0.y = cellV * (float)(int32_t)row;
    Unk_HudVec2 uv1;
    uv1.x = cellU + uv0.x;
    uv1.y = cellV + uv0.y;
    Unk_HudVec2 p1;
    p1.x = pPos->x + pSize->x;
    p1.y = pPos->y + pSize->y;
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd5f0
    Unk_HudQuad quad;
    sub_0af8000(&quad, pPos, &p1, &color, &color, &uv0, &uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}

// @func 0x006275b0
// Unk_14c8050 +0x30.  Pushes a 0x18-byte item of type 0x3040 onto the HUD draw queue (the inline
// PushItem of hud-draw-queue.h, asserting at its line 0xcc), then computes the alpha
// clamp01((obj +0x1180 - L +0x74) / (L +0x78 - L +0x74)) (re-clamped after adding (1 - t) * 0)
// times the HUD alpha table entry for g_15ffd00 +0x508, with obj = g_15ffd00 +0x568 and
// L = LookupPointer(0x9353ed16) +0x5e8.  If the alpha is positive and the word of obj +0x24b0
// indexed by the signed byte obj +0x1780 is 0xf5c07c3a, tail-calls 0x627730 with it.  p is not read.
void Unk_14c8050::vf_30(void* p)
{
    (void)p;
    Hinv_PushItem(0x3040);

    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x5e8);
    const float lo = *(const float*)(pL + 0x74);
    const float hi = *(const float*)(pL + 0x78);
    const uint32_t alphaIdx = *(const uint32_t*)((const uint8_t*)g_15ffd00 + 0x508);
    float t = (*(const float*)(pObj + 0x1180) - lo) / (hi - lo);
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    t = t + (1.0f - t) * 0.0f;
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    // g_1526220 is declared as one float; the image indexes a float table there.
    const float alpha = t * (&g_1526220)[alphaIdx];
    if (alpha > 0.0f &&
        *(const uint32_t*)(pObj + 0x24b0 + (int64_t)*(const int8_t*)(pObj + 0x1780) * 4) == 0xf5c07c3a)
        sub_0627730(alpha);
}

// @func 0x00627730
// Text of the page 0xf5c07c3a (tail-called by vf_30 with its alpha).  T is the first pointer of
// LookupPointer(0x9353ed16) +0x5e8 (a block of text boxes, each followed by offsets and text ids);
// the strings come from the "common" text db g_1a89460, and the words of the player's slot record
// through Hinv_Slot.  k = 1 - sub_031c040(mh) and m = sub_031c050(mh) when k is exactly 1, else 0,
// with mh the menu host g_158d680 +0x10.  Roles of the menu-host tests are unknown.
//  * When obj +0x174d is set: with sub_031bf80 and slot word +0x12c8 non-zero (else sub_031bfa0 and
//    word +0x12cc non-zero), the word's string goes through sub_0af5d60 then sub_0af4df0 in box
//    T +0x3cc / offset T +0x3fc (sub_031bf20) or T +0x404 / T +0x434 (sub_031bef0); if that returns
//    true, text T +0x184 is drawn in T +0x140 at T +0x170 (alpha k (1 - m)) or T +0x178 (k m).
//  * When obj +0x174c's low byte is set, the remaining labels follow (see the code).
void sub_0627730(float alpha)
{
    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pL = *(const uint8_t* const*)(pG + 0x5e8);
    const uint8_t* pT = *(const uint8_t* const*)pL;
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    void* pMh = g_158d680 + 0x10;
    const float k = 1.0f - sub_031c040(pMh);
    float m = 0.0f;
    if (k == 1.0f)
        m = sub_031c050(pMh);

    if (*(pObj + 0x174d) != 0) {
        uint32_t off;   // slot word offset in the non-alternate record
        bool ok;
        if (sub_031bf80(pMh) && *Hinv_Slot(pObj, 0x12c8) != 0) {
            off = 0x12c8;
            ok = true;
        } else {
            off = 0x12cc;
            ok = sub_031bfa0(pMh) && *Hinv_Slot(pObj, 0x12cc) != 0;
        }
        if (ok) {
            const Unk_NdHudTextBox* pBox = NULL;
            const Unk_HudVec2* pOff = NULL;
            bool second = false;
            if (sub_031bf20(pMh)) {
                pBox = (const Unk_NdHudTextBox*)(pT + 0x3cc);
                pOff = (const Unk_HudVec2*)(pT + 0x3fc);
            } else if (sub_031bef0(pMh)) {
                pBox = (const Unk_NdHudTextBox*)(pT + 0x404);
                pOff = (const Unk_HudVec2*)(pT + 0x434);
                second = true;
            }
            if (pBox != NULL) {
                const char* s1 = sub_0be50f0(&g_1a89460, *Hinv_Slot(pObj, off));
                sub_0af5d60(pBox, pOff, alpha, s1, s1);
                const char* s2 = sub_0be50f0(&g_1a89460, *Hinv_Slot(pObj, off));
                if (sub_0af4df0(pBox, pOff, s2, s2)) {
                    const float a = second ? k * alpha * m : k * alpha * (1.0f - m);
                    const Unk_HudVec2* pOff2 = (const Unk_HudVec2*)(pT + (second ? 0x178 : 0x170));
                    const char* s3 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x184));
                    sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x140), pOff2, a, s3, s3);
                }
            }
        }
    }

    if (*(pObj + 0x174c) == 0)
        return;
    if (*(const uint8_t*)Hinv_Slot(pObj, 0x12f8) != 0 && *(pObj + 0x174d) == 0) {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x180));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x140), (const Unk_HudVec2*)(pT + 0x178), k * alpha * m, s, s);
    }
    if (*(pObj + 0x174e) == 0) {
        Unk_HudVec2 zero = {0.0f, 0.0f};
        const float a = (1.0f - k) * alpha;
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0xf8));
        // The box is at the LookupPointer +0x5e8 pointer itself (+0x238), not in T [V 0x627dfa].
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x238), &zero, a, s, s);
    }
    const float ka = k * alpha;
    const float km = ka * (1.0f - m);
    {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0xf4));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0xb4), (const Unk_HudVec2*)(pT + 0xe4), km, s, s);
    }
    const float kmm = ka * m;
    {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0xf4));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0xb4), (const Unk_HudVec2*)(pT + 0xec), kmm, s, s);
    }
    if (sub_031bf20(pMh)) {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x7c));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x84), (const Unk_HudVec2*)(pT + 0xe4), ka, s, s);
    } else if (sub_031bef0(pMh)) {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x80));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x84), (const Unk_HudVec2*)(pT + 0xe4), ka, s, s);
    }
    if (!sub_031bed0(pMh) && !sub_031bf60(pMh) && !sub_031bf40(pMh)) {
        if ((sub_031bf80(pMh) && *Hinv_Slot(pObj, 0x12c8) != 0) ||
            (sub_031bfa0(pMh) && *Hinv_Slot(pObj, 0x12cc) != 0)) {
            const uint32_t id = *(const uint32_t*)(pT + (*(pObj + 0x174d) != 0 ? 0x1c4 : 0x1c0));
            const char* s = sub_0be50f0(&g_1a89460, id);
            sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x188), (const Unk_HudVec2*)(pT + 0x1b8), ka, s, s);
        }
    }
    if (*(pObj + 0x1755) == 0 && *(pObj + 0x174f) == 0) {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x13c));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0xfc), (const Unk_HudVec2*)(pT + 0x12c), km, s, s);
        const char* s2 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0x13c));
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0xfc), (const Unk_HudVec2*)(pT + 0x134), kmm, s2, s2);
    }
    Unk_HudVec2 off8 = *(const Unk_HudVec2*)(pT + 0x1f8);
    if ((sub_031bf80(pMh) && *Hinv_Slot(pObj, 0x12c8) == 0) ||
        (sub_031bfa0(pMh) && *Hinv_Slot(pObj, 0x12cc) == 0))
        off8 = *(const Unk_HudVec2*)(pT + 0x1b8);
    const uint32_t state = *Hinv_Slot(pObj, 0x12f4);
    uint32_t id;
    if (state == 2) {
        if (sub_0068dd0(g_156abe0))
            return;
        id = *(const uint32_t*)(pT + 0x204);
    } else if (state == 1) {
        if (sub_031bf60(pMh))
            return;
        id = *(const uint32_t*)(pT + 0x200);
    } else {
        return;
    }
    const char* s = sub_0be50f0(&g_1a89460, id);
    sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x1c8), &off8, ka, s, s);
}

// @func 0x006282e0
// Unk_14c8050 +0x18: the inventory HUD's draw.  Pushes a type-0x3040 queue item, then computes the
// alpha as in vf_30 (t times the HUD alpha table entry for g_15ffd00 +0x508).  If it is positive,
// the page word (obj +0x24b0 indexed by obj +0x1780) picks the drawer: 0xeab3b071 -> 0x62c2d0;
// otherwise 0x628a40 (with L +0x90) and then by page 0xdcfb0bb2 DrawBuffs, 0xae4531e0 0x62eb40,
// 0xf5c07c3a 0x631170, 0x730d98ff 0x6298f0.  If not, the alpha table entry times max(obj +0x11a8, t)
// is used; when positive, 0x6327d0 draws unless the net player tracker (GetMeNetPlayerTracker on
// g_15d5d40) says otherwise: sub_0385fc0 true, or sub_0384e30 true with m_40 <= 0 and obj +0x118c
// <= 0, or the tracker's process handle stale, or that process's +0x6c0 virtual true.  Then, if
// g_15ffd00 +0x514 is set and sub_0af9ce0 accepts the "" texture, four black bars (alpha 1) are
// drawn over a 1280 x 720 screen and sub_0af9ab0 flushes.  Finally obj +0x5c1 is cleared.  The quad
// state's batch is left NULL; pBatch is only passed on.
void Unk_14c8050::Draw(void* pBatch)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    Hinv_PushItem(0x3040);

    uint8_t* pObj = *(uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x5e8);
    const float lo = *(const float*)(pL + 0x74);
    const float hi = *(const float*)(pL + 0x78);
    const uint32_t hudIdx = *(const uint32_t*)((const uint8_t*)g_15ffd00 + 0x508);
    float t = (*(const float*)(pObj + 0x1180) - lo) / (hi - lo);
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    t = t + (1.0f - t) * 0.0f;
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    const float scale = (&g_1526220)[hudIdx];   // float table (g_1526220 is declared as one float)
    const float alpha = scale * t;
    if (alpha > 0.0f) {
        const uint32_t page = *(const uint32_t*)(pObj + 0x24b0 + (int64_t)*(const int8_t*)(pObj + 0x1780) * 4);
        if (page == 0xeab3b071) {
            sub_062c2d0(this, pBatch, alpha);
        } else {
            sub_0628a40(this, pBatch, pL + 0x90, alpha);
            switch (page) {
            case 0xdcfb0bb2: DrawBuffs(this, pBatch, alpha); break;
            case 0xae4531e0: sub_062eb40(this, pBatch, alpha); break;
            case 0xf5c07c3a: sub_0631170(this, pBatch, alpha); break;
            case 0x730d98ff: sub_06298f0(this, pBatch, alpha); break;
            default: break;
            }
        }
    } else {
        const float alpha2 = scale * Hinv_Max(*(const float*)(pObj + 0x11a8), t);
        if (alpha2 > 0.0f) {
            bool draw = true;
            // The index register still holds g_15ffd00 +0x508 at the call [V 0x62840d, 0x6284ac].
            Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, hudIdx);
            if (pTracker) {
                draw = false;
                if (!sub_0385fc0(pTracker) &&
                    !(sub_0384e30(pTracker) && !(0.0f < m_40) && *(const int32_t*)(pObj + 0x118c) <= 0)) {
                    if (Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10) != NULL) {
                        Process* p = pTracker->field_08->m_pProcess;
                        if (g_177157b | g_177157c)
                            CheckProcessAccessConflict(p);
                        if (g_177157d)
                            RecordProcessAccess(p, "", 0, "");
                        __builtin_ia32_lfence();
                        p->field_46 = 1;
                        __builtin_ia32_sfence();
                        typedef bool (*VFn)(Process*);
                        draw = !(*(VFn*)(*(uint8_t* const*)p + 0x6c0))(p);
                    }
                }
            }
            if (draw)
                sub_06327d0(this, pBatch, alpha2);
        }
    }

    if (*((const uint8_t*)g_15ffd00 + 0x514) != 0) {
        void* pTex = sub_0af6920(sub_0af6720("", 0));
        if (sub_0af9ce0(&state, pTex, NULL, NULL)) {
            // Corners and black colour: rodata 0x10fd600 (0, 0, 0, 1), white 0x10fd610.
            const Unk_HudVec2 p0[4] = {{0.0f, 0.0f}, {0.0f, 666.0f}, {0.0f, 0.0f}, {1184.0f, 0.0f}};
            const Unk_HudVec2 p1[4] = {{1280.0f, 54.000003814697265625f}, {1280.0f, 720.0f}, {96.0f, 720.0f},
                                       {1280.0f, 720.0f}};
            for (int i = 0; i < 4; ++i) {   // INFERRED loop: four unrolled copies in the image
                const Unk_Vec4f black = {{0.0f, 0.0f, 0.0f, 1.0f}};
                const Unk_Vec4f black2 = {{0.0f, 0.0f, 0.0f, 1.0f}};
                const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
                Unk_HudVec2 a = p0[i];
                Unk_HudVec2 b = p1[i];
                Unk_HudVec2 uv0 = {0.0f, 0.0f};
                Unk_HudVec2 uv1 = {1.0f, 1.0f};
                Unk_HudQuad quad;
                sub_0af8000(&quad, &a, &b, &black, &black2, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
            sub_0af9ab0(&state, false);
        }
    }
    pObj[0x5c1] = 0;
}

// @func 0x00628a40
// Inventory frame and page tabs (called by vf_18 for every page but 0xeab3b071, with L =
// LookupPointer(0x9353ed16) +0x5e8 +0x90).  On page 0xf5c07c3a, k = 1 - sub_031c040(mh) and, when
// obj +0x174c is set and k is exactly 1, m = sub_031c050(mh); flag = obj +0x174e on that page, else
// 0.  Draws the frame sprite (L +8 at L) and badge (L +0x188 over rect L +0x198) with alpha
// (1 - m) alpha; unless flag, three rects L +0x118..+0x138 tinted L +0x148 at alpha (1 - k) alpha
// (k is 0 off that page); then, if LookupPointer(0xbe4b425e) exists, t = clamp01(timer / 300 /
// L +0x1d8) with timer = g_156a480 +0xa0 - obj +0x1784, the two arrows L +0x68 / L +0xb8 (lerped by
// t on the side given by the sign of obj +0x1788) when there are at least two pages, the four
// panels L +0x1dc..+0x2cc at the selected tab, and for each page i (obj +0x24c0 pages) the tab icons
// of the 0x28-byte records of that page's id: the selected tab lerped L +0x31c / +0x33c with the
// 0x79d5a272 caption, the others L +0x35c, pulsing between L +0x37c / +0x39c by sin(timer / 300 *
// L +0x3bc * 2 pi) when the page has news (0x730d98ff: obj +0x24f2; 0xdcfb0bb2: obj +0x24e4).
// The first argument is not read [abi].
void sub_0628a40(void* a0, void* pBatch, const void* pLayoutV, float alpha)
{
    (void)a0;
    const uint8_t* pL = (const uint8_t*)pLayoutV;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    void* pMh = g_158d680 + 0x10;
    uint8_t flag;
    float k;
    float m = 0.0f;
    if (*(const uint32_t*)(pObj + 0x24b0 + (int64_t)*(const int8_t*)(pObj + 0x1780) * 4) == 0xf5c07c3a) {
        flag = *(pObj + 0x174e);
        k = 1.0f - sub_031c040(pMh);
        if (*(pObj + 0x174c) != 0 && k == 1.0f) {
            m = sub_031c050(pMh);
            k = 1.0f;
        }
    } else {
        k = 1.0f - sub_031c040(pMh);
        flag = 0;
    }
    const float am = (1.0f - m) * alpha;
    sub_0af69d0(pBatch, (Unk_NdHudSprite*)(pL + 8), (const Unk_HudVec2*)pL, am);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd630
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_HudQuad quad;
    if (sub_0af9d10(&state, (void*)(pL + 0x188), NULL)) {
        const Unk_Vec4f col = {{1.0f, 1.0f, 1.0f, am}};
        sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x198), (const Unk_HudVec2*)pL, &col, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    const bool hasRects = sub_0af9d10(&state, (void*)(pL + 0x108), NULL);
    if (flag == 0 && hasRects) {
        const Unk_Vec4f base = {{1.0f, 1.0f, 1.0f, (1.0f - k) * alpha}};
        Unk_Vec4f col;
        for (int i = 0; i < 4; ++i)
            col.m[i] = base.m[i] * ((const Unk_Vec4f*)(pL + 0x148))->m[i];
        for (int r = 0; r < 3; ++r) {   // INFERRED loop: three unrolled copies (rects +0x118, +0x128, +0x138)
            sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x118 + r * 0x10), (const Unk_HudVec2*)pL, &col, &uv0,
                        &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        sub_0af9ab0(&state, false);
    }

    const uint32_t* pTabs = (const uint32_t*)LookupPointer(0xbe4b425e);
    if (pTabs == NULL)
        return;
    const float a1 = (1.0f - k) * alpha;
    const Unk_Vec4f colA = {{1.0f, 1.0f, 1.0f, a1}};
    const int32_t timer = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
    float t = (float)(timer - *(const int32_t*)(pObj + 0x1784)) / 300.0f / *(const float*)(pL + 0x1d8);
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    t = t + (1.0f - t) * 0.0f;
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    Unk_NdHudLerp20 rect;
    if (flag == 0 && *(const int32_t*)(pObj + 0x24c0) >= 2) {
        if (sub_0af9d10(&state, (void*)(pL + 0x68), NULL)) {
            if (*(const int8_t*)(pObj + 0x1788) < 0)
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0x78), (const Unk_NdHudLerp20*)(pL + 0x98), t);
            else
                rect = *(const Unk_NdHudLerp20*)(pL + 0x98);
            sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, (const Unk_HudVec2*)pL, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
        if (sub_0af9d10(&state, (void*)(pL + 0xb8), NULL)) {
            if (*(const int8_t*)(pObj + 0x1788) > 0)
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0xc8), (const Unk_NdHudLerp20*)(pL + 0xe8), t);
            else
                rect = *(const Unk_NdHudLerp20*)(pL + 0xe8);
            sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, (const Unk_HudVec2*)pL, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pL + 0x3c0);
    const float half = (float)(*(const int32_t*)(pObj + 0x24c0) - 1) * 0.5f;
    Unk_HudVec2 base;
    base.x = ((const Unk_HudVec2*)pL)->x - pStep->x * half;
    base.y = ((const Unk_HudVec2*)pL)->y - pStep->y * half;
    const float sel = (float)(int32_t)*(const int8_t*)(pObj + 0x1780);
    Unk_HudVec2 selPos;
    selPos.x = base.x + pStep->x * sel;
    selPos.y = base.y + pStep->y * sel;
    if (flag == 0) {
        for (int p = 0; p < 4; ++p) {   // INFERRED loop: four unrolled copies (stride 0x50)
            const uint8_t* pP = pL + 0x1dc + p * 0x50;
            if (sub_0af9d10(&state, (void*)pP, NULL)) {
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x10), (const Unk_NdHudLerp20*)(pP + 0x30), t);
                sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, &selPos, &colA, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
        }
    }

    if (*(const int32_t*)(pObj + 0x24c0) == 0)
        return;
    for (uint32_t i = 0; i < *(const uint32_t*)(pObj + 0x24c0); ++i) {
        if (*pTabs == 0)
            continue;
        const float fi = (float)i;
        const uint32_t page = *(const uint32_t*)(pObj + 0x24b0 + (uint64_t)i * 4);
        for (uint32_t j = 0; j < *pTabs; ++j) {
            const uint8_t* pRec = *(const uint8_t* const*)(pTabs + 2) + (uint64_t)j * 0x28;
            if (*(const uint32_t*)pRec != page)
                continue;
            if (!sub_0af9d10(&state, (void*)(pRec + 8), NULL))
                continue;
            Unk_Vec4f colB = colA;
            if ((int32_t)i == (int32_t)*(const int8_t*)(pObj + 0x1780)) {
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0x31c), (const Unk_NdHudLerp20*)(pL + 0x33c), t);
                if (page != 0xf5c07c3a) {
                    Unk_HudVec2 zero = {0.0f, 0.0f};
                    const char* s = sub_0be50f0(&g_1a89460, 0x79d5a272);
                    sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x1a8), &zero, colA.m[3], s, s);
                    bool news = false;
                    if (page == 0x730d98ff)
                        news = *(pObj + 0x24f2) != 0;
                    else if (page == 0xdcfb0bb2)
                        news = *(const int32_t*)(pObj + 0x24e4) != 0;
                    if (news) {
                        const Unk_Vec4f tint = {{0.988f, 0.886f, 0.482f, 1.0f}};   // rodata 0x10fd670
                        for (int c = 0; c < 4; ++c)
                            colB.m[c] = tint.m[c] * colB.m[c];
                    }
                }
                if (flag != 0) {
                    sub_0af9ab0(&state, false);
                    continue;
                }
                const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pRec + 4));
                sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x158), (const Unk_HudVec2*)pL, a1, s, s);
            } else {
                bool news = false;
                if (page == 0x730d98ff)
                    news = *(pObj + 0x24f2) != 0;
                else if (page == 0xdcfb0bb2)
                    news = *(const int32_t*)(pObj + 0x24e4) != 0;
                if (news) {
                    const float ph = (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f *
                                     *(const float*)(pL + 0x3bc) * 6.2831855f;
                    rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0x37c), (const Unk_NdHudLerp20*)(pL + 0x39c),
                                       sinf(ph) * 0.5f + 0.5f);
                } else {
                    rect = *(const Unk_NdHudLerp20*)(pL + 0x35c);
                }
                if (flag != 0) {
                    sub_0af9ab0(&state, false);
                    continue;
                }
            }
            Unk_HudVec2 pos;
            pos.x = pStep->x * fi + base.x;
            pos.y = pStep->y * fi + base.y;
            sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, &pos, &colB, (const Unk_HudVec2*)(pRec + 0x18),
                        (const Unk_HudVec2*)(pRec + 0x20), &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
}

// @func 0x0062e860
// DrawBuffs.  Fills a Hinv_BuffInfo from the player object (g_15ffd00 +0x568) and the buff array
// LookupPointer(0x1d2671be) (asserted, line 0x9c1): for each of the first min(obj +0x24d6, 8) slots,
// the record pBuffArray +8 [obj +0x17d4 + i] (0x28 bytes) and the slot's level obj +0x17ec + i.
// The selected slot (obj +0x1768) gets sub_0be8750(record +8, min(level + 1, count), 1).  Then
// 0x6367c0 draws it.  a0 is not read [abi].
void DrawBuffs(void* a0, void* pBatch, float alpha)
{
    Hinv_BuffInfo info = {};
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    LookupPointer(0x9353ed16);   // result unused
    const uint32_t mask = *(const uint32_t*)(pObj + 0x24e4);
    const int8_t sel = *(const int8_t*)(pObj + 0x1768);
    int32_t count = *(const int8_t*)(pObj + 0x24d6);
    info.m_bc = 0x7604596;
    info.m_ac = 0xad58adeb;
    info.m_c8 = mask;
    const uint32_t mode = *(const uint32_t*)(pObj + 0x1184);
    info.m_d9 = (uint8_t)mode;
    uint8_t da = 0xff;
    if (mode <= 7)
        da = (uint8_t)(*(const uint8_t*)(pObj + mode + 0x178c) - 1);
    info.m_da = da;
    info.m_db = (uint8_t)sel;
    info.m_c4 = *(const uint32_t*)(pObj + 0x24c8);
    info.m_c0 = *(const uint32_t*)(pObj + 0x24cc);
    info.m_d4 = *(const uint32_t*)(pObj + 0x24dc);
    info.m_dc = 0x75c4218c;
    const uint8_t* pExtra = (const uint8_t*)LookupPointer(0xc24a083e);
    if (pExtra) {
        info.m_a0 = 0;
        info.m_a8 = 0xffffffff;
        info.m_cc = *(const uint32_t*)(pExtra + 0x10);
        info.m_d0 = *(const uint32_t*)(pExtra + 0x14);
    }
    const uint8_t* pBuffArray = (const uint8_t*)LookupPointer(0x1d2671be);
    RECON_ASSERT(pBuffArray, "pBuffArray", HINV_FILE, "DrawBuffs", 0x9c1);
    const int32_t n = count < 9 ? count : 8;
    info.m_d8 = (uint8_t)(count >= 8 ? 8 : count);
    for (int64_t i = 0; i < n; ++i) {
        Hinv_BuffEntry* pE = &info.m_entries[i];
        pE->m_04 = *(const uint32_t*)(pObj + i * 4 + 0x17f4);
        const uint8_t* pArr = *(const uint8_t* const*)(pBuffArray + 8);
        const uint8_t* pRec = pArr + (int64_t)*(const int8_t*)(pObj + i + 0x17d4) * 0x28;
        if (pRec == NULL)
            continue;
        pE->m_00 = *(const uint32_t*)(pRec + 0xc);
        const int32_t levels = *(const int32_t*)(pRec + 0x10);
        pE->m_10 = (uint8_t)levels;
        pE->m_11 = (uint8_t)(*(const uint8_t*)(pObj + i + 0x17ec) + 1);
        pE->m_0c = *(const uint32_t*)(pRec + 4);
        const int64_t next = (int64_t)*(const int8_t*)(pObj + i + 0x17ec) + 1;
        uint32_t v = 0;
        if ((int32_t)next < levels)
            v = *(const uint32_t*)(*(const uint8_t* const*)(pRec + 0x18) + next * 12 + 4);
        pE->m_08 = v;
        pE->m_13 = (mask >> (i & 31)) & 1;
    }
    const uint8_t* pArr = *(const uint8_t* const*)(pBuffArray + 8);
    const uint32_t base = *(const uint32_t*)(pArr + (int64_t)*(const int8_t*)(pObj + sel + 0x17d4) * 0x28 + 8);
    int8_t level = (int8_t)(info.m_entries[sel].m_11 + 1);
    if ((int32_t)level > (int32_t)(int8_t)info.m_entries[sel].m_10)
        level = (int8_t)info.m_entries[sel].m_10;
    info.m_b8 = sub_0be8750(base, level, true);
    if ((mask >> ((int32_t)sel & 31)) & 1)
        info.m_b4 = 0xde0772bb;
    sub_06367c0(a0, pBatch, &info, alpha);
}

// Word at offset off (alt: altOff) of the g_156abe0 block, indexed by obj +0x1744 (stride 4) when
// indexed, chosen by the sub_0626d10 test inlined [V 0x631369..0x6313a8, 0x631438..0x631464].
static inline const uint32_t* Hinv_Word(const uint8_t* pObj, uint32_t off, uint32_t altOff, bool indexed)
{
    const uint8_t* pBase = g_156abe0 + (indexed ? (int64_t)*(const int32_t*)(pObj + 0x1744) * 4 : 0);
    const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
    const bool alt = (uint8_t)v != 0 && v < 0x100;
    return (const uint32_t*)(pBase + (alt ? altOff : off));
}
// Hinv_Slot with record n instead of obj +0x1748 [V 0x6319a4..0x6319fa].
static inline const uint32_t* Hinv_SlotN(const uint8_t* pObj, int32_t n, uint32_t offB)
{
    const uint8_t* pBase = g_156abe0 + (int64_t)*(const int32_t*)(pObj + 0x1744) * 0x21c0 + (int64_t)n * 0x48;
    const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
    const bool alt = (uint8_t)v != 0 && v < 0x100;
    return (const uint32_t*)(pBase + offB + (alt ? 0xa8c0 : 0));
}
// Rows of the four tab icons in the sheet LookupPointer(0x396c0c01) [V rodata 0x10fda80].
static const int32_t kHinvTabCell[4][2] = {{0, 0}, {0, 2}, {1, 0}, {0, 1}};   // {v cell, u cell}
// File-local overlay: the parameter block 0x631170 passes to sub_031cd10 [V 0x6324fb..0x632553].
struct Hinv_031cd10Params
{
    uint32_t m_00;      // 0x14
    uint32_t pad_04;    // not written
    uint32_t m_08[4];   // 0
    uint32_t m_18;      // 0
    int32_t  m_1c;      // -1
    uint32_t m_20;      // 0
    uint32_t m_24;      // 0xffffffff
    float    m_28;      // 1.0
};

// @func 0x00631170
// Page 0xf5c07c3a (called by vf_18).  T = first pointer of L = LookupPointer(0x9353ed16) +0x5e8,
// names = LookupPointer(0x23badcb1) +8 (one text id per row), k = 1 - sub_031c040(mh) (mh = the
// menu host g_158d680 +0x10), A = (1 - k) alpha; colour C0 = T +0x480 with w * alpha (1 - k).
// sel = obj +0x1748 (-1: none), row r = obj +0x1744, h(i) = (1 - x) * 0 + x * T +0x24c with x the
// row's slide obj +0x1814 [i] when sel is -1.  In the alternate mode (sub_0626d10, inlined) row 2
// is skipped and later rows move up.  Passes (all but the last two only while obj +0x174e is 0):
//  * T +0x4e4: backdrop T +0x4fc .. +T +0x4f4.
//  * g_156abe0 +0x16448 [r] (alt +0x1645c) non-zero: caption T +0x74 (T +0x78 when sel is -1).
//  * T +0x20c: the rows (3, 4 when g_156abe0 +0x16454 / +0x16468 is set, 1 when g_156a488 slot
//    0x50 is true) other than r, with their names; then min(that word, T +0x520) entries of the
//    slot list from obj +0x1754: the sel entry only as text (box T +0x39c), the others with a
//    quad and text (T +0x36c).
//  * T +0x21c: row r highlighted (pulsing alpha sin(timer / 300 * 6) / 4 + 3/4 when sel is -1),
//    its name in T +0x284 and, with a selection, the pulsing slot quad.
//  * T +0x460: a gradient quad (sub_0af7f30).  * Sheet 0x396c0c01: one tab icon per row.
//  * obj +0x174c: a 0x3045 draw-queue item, then (k == 0) sub_031cd10 over T +0x22c, and a
//    quad T +0x4c8 with alpha T +0x4dc m / (1 - T +0x4dc + T +0x4dc m), m = sub_031c050 when k == 1.
//    Otherwise (and obj +0x174e clear) caption T +0xf8 or 0x79d5a272 in box L +0x238.
//  * Outside the alternate mode: string 0x4c1e51fa with obj +0x24d8 in box T +0x554.
// a0 is not read [abi].
void sub_0631170(void* a0, void* pBatch, float alpha)
{
    (void)a0;
    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pT = **(const uint8_t* const* const*)(pG + 0x5e8);
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pNames = (const uint8_t*)LookupPointer(0x23badcb1);
    void* pMh = g_158d680 + 0x10;
    const float k = 1.0f - sub_031c040(pMh);
    const float km = 1.0f - k;
    const float rowStep = *(const float*)(pT + 0x240) + *(const float*)(pT + 0x250);
    Unk_Vec4f col0 = *(const Unk_Vec4f*)(pT + 0x480);
    col0.m[3] = km * (alpha * col0.m[3]);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd7a0
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_HudVec2* pT23c = (const Unk_HudVec2*)(pT + 0x23c);
    const float* pT244 = (const float*)(pT + 0x244);
    const int32_t* pSel = (const int32_t*)(pObj + 0x1748);

    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    // Backdrop.
    if (sub_0af9d10(&state, (void*)(pT + 0x4e4), NULL) && *(pObj + 0x174e) == 0) {
        const Unk_HudVec2* p0 = (const Unk_HudVec2*)(pT + 0x4fc);
        Unk_HudVec2 p1;
        p1.x = p0->x + ((const Unk_HudVec2*)(pT + 0x4f4))->x;
        p1.y = p0->y + ((const Unk_HudVec2*)(pT + 0x4f4))->y;
        Unk_HudQuad quad;
        sub_0af8000(&quad, p0, &p1, &col0, &col0, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Caption.
    if (*Hinv_Word(pObj, 0x16448, 0x1645c, true) != 0 && *(pObj + 0x174e) == 0) {
        const float a = km * alpha;
        const uint32_t id = *(const uint32_t*)(pT + (*pSel != -1 ? 0x74 : 0x78));
        const char* s = sub_0be50f0(&g_1a89460, id);
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x3c), (const Unk_HudVec2*)(pT + 0x6c), a, s, s);
    }

    uint32_t rows = 3;
    if (*Hinv_Word(pObj, 0x16454, 0x16468, false) != 0)
        rows = 4;
    const uint32_t count = Unk_NetVSlot<bool (*)(void*)>(g_156a488, 0x50)(g_156a488) ? 1 : rows;

    // Rows and the slot list.
    if (sub_0af9d10(&state, (void*)(pT + 0x20c), NULL) && *(pObj + 0x174e) == 0) {
        Unk_Vec4f colB = col0;
        colB.m[3] = *(const float*)(pT + 0x208);
        const float a = km * alpha;
        for (int i = 0; i < (int)count; ++i) {
            int row = i;
            const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
            if (v <= 0xff && (uint8_t)v != 0) {
                if (i == 2)
                    continue;
                row = i + (i > 2 ? -1 : 0);
            }
            const float x = *pSel == -1 ? *(const float*)(pObj + 0x1814 + i * 4) : 0.0f;
            const float h = (1.0f - x) * 0.0f + x * *(const float*)(pT + 0x24c);
            Unk_HudVec2 pos;
            pos.x = pT244[0] + h;
            pos.y = pT244[1] + (float)row * rowStep;
            if (i == *(const int32_t*)(pObj + 0x1744))
                continue;
            Unk_HudVec2 p1;
            p1.x = pos.x + pT23c->x;
            p1.y = pos.y + pT23c->y;
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &p1, &colB, &colB, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            const float m = *pSel != -1 ? *(const float*)(pT + 0x584) : 1.0f;
            const char* s = sub_0be50f0(&g_1a89460, (*(const uint32_t* const*)(pNames + 8))[i]);
            sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x254), &pos, m * a, s, s);
        }

        const float listStep = *(const float*)(pT + 0x35c) + *(const float*)(pT + 0x368);
        for (uint32_t j = 0;; ++j) {
            uint32_t lim = *Hinv_Word(pObj, 0x16448, 0x1645c, true);
            const uint32_t cap = *(pT + 0x520);
            if (cap < lim)
                lim = cap;
            if (j >= lim)
                break;
            Unk_HudVec2 pos;
            pos.x = (pT244[0] + pT23c->x) + *(const float*)(pT + 0x360);
            pos.y = (pT244[1] + *(const float*)(pT + 0x364)) + (float)(int32_t)j * listStep;
            const int32_t e = (int32_t)(*(pObj + 0x1754) + j);
            if (e == *pSel) {
                const float m = *pSel == -1 ? *(const float*)(pT + 0x584) : 1.0f;
                const char* s = sub_0be50f0(&g_1a89460, *Hinv_Slot(pObj, 0x12c4));
                sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x39c), &pos, m * a, s, s);
            } else {
                Unk_HudVec2 p1;
                p1.x = pos.x + ((const Unk_HudVec2*)(pT + 0x358))->x;
                p1.y = pos.y + ((const Unk_HudVec2*)(pT + 0x358))->y;
                Unk_HudQuad quad;
                sub_0af8000(&quad, &pos, &p1, &colB, &colB, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                const float m = *pSel == -1 ? *(const float*)(pT + 0x584) : 1.0f;
                const char* s = sub_0be50f0(&g_1a89460, *Hinv_SlotN(pObj, e, 0x12c4));
                sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x36c), &pos, m * a, s, s);
            }
        }
        sub_0af9ab0(&state, false);
    }

    // Current row.
    if (sub_0af9d10(&state, (void*)(pT + 0x21c), NULL) && *(pObj + 0x174e) == 0) {
        Unk_Vec4f colC = col0;
        colC.m[3] = sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.0f) * 0.25f + 0.75f;
        Unk_Vec4f colD = col0;
        colD.m[3] = col0.m[3] * *(const float*)(pT + 0x584);
        const int32_t r = *(const int32_t*)(pObj + 0x1744);
        const float x = *pSel == -1 ? *(const float*)(pObj + 0x1814 + (int64_t)r * 4) : 1.0f;
        const float h = (1.0f - x) * 0.0f + x * *(const float*)(pT + 0x24c);
        const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
        int32_t d = r > 2 ? -1 : 0;
        if ((uint8_t)v == 0 || v >= 0x100)
            d = 0;
        Unk_HudVec2 pos;
        pos.x = pT244[0] + h;
        pos.y = pT244[1] + (float)(d + r) * rowStep;
        Unk_HudVec2 p1;
        p1.x = pos.x + pT23c->x;
        p1.y = pos.y + pT23c->y;
        const Unk_Vec4f* pCol = *pSel != -1 ? &colD : &colC;
        {
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &p1, pCol, pCol, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        const float m = *pSel != -1 ? *(const float*)(pT + 0x584) : 1.0f;
        const char* s = sub_0be50f0(&g_1a89460, (*(const uint32_t* const*)(pNames + 8))[r]);
        sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x284), &pos, km * alpha * m, s, s);
        if (*pSel != -1) {
            const float listStep = *(const float*)(pT + 0x35c) + *(const float*)(pT + 0x368);
            Unk_Vec4f colE = col0;
            colE.m[3] = (sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.0f) * 0.25f +
                         0.75f) * km;
            pos.x = (pT244[0] + pT23c->x) + *(const float*)(pT + 0x360);
            pos.y = (pT244[1] + *(const float*)(pT + 0x364)) +
                    (float)(*pSel - (int32_t)*(pObj + 0x1754)) * listStep;
            p1.x = pos.x + ((const Unk_HudVec2*)(pT + 0x358))->x;
            p1.y = pos.y + ((const Unk_HudVec2*)(pT + 0x358))->y;
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &p1, &colE, &colE, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        sub_0af9ab0(&state, false);
    }

    // Gradient quad from four vertices (m_color1 and +0x14 are not written).
    if (sub_0af9d10(&state, (void*)(pT + 0x460), NULL) && *(pObj + 0x174e) == 0) {
        Unk_Vec4f colF = *(const Unk_Vec4f*)(pT + 0x470);
        colF.m[3] = (colF.m[3] * alpha) * km;
        const float x0 = (pT244[0] + pT23c->x) + *(const float*)(pT + 0x444);
        const float y0 = *(const float*)(pT + 0x70) + *(const float*)(pT + 0x448);
        const float y1 = y0 + *(const float*)(pT + 0x440);
        const float x1 = x0 + *(const float*)(pT + 0x43c);
        const __m128 c = _mm_loadu_ps(colF.m);
        Unk_HudVertex v[4];
        v[0].m_pos[0] = x0; v[0].m_pos[1] = y0; v[0].m_pos[2] = 0.0f;
        v[0].m_uv.x = 0.0f; v[0].m_uv.y = 1.0f; v[0].m_color0 = Unk_Vec4(c);
        v[1].m_pos[0] = x1; v[1].m_pos[1] = y0; v[1].m_pos[2] = 0.0f;
        v[1].m_uv.x = 0.0f; v[1].m_uv.y = 0.0f; v[1].m_color0 = Unk_Vec4(c);
        v[2].m_pos[0] = x1; v[2].m_pos[1] = y1; v[2].m_pos[2] = 0.0f;
        v[2].m_uv.x = 1.0f; v[2].m_uv.y = 0.0f; v[2].m_color0 = Unk_Vec4(c);
        v[3].m_pos[0] = x0; v[3].m_pos[1] = y1; v[3].m_pos[2] = 0.0f;
        v[3].m_uv.x = 1.0f; v[3].m_uv.y = 1.0f; v[3].m_color0 = Unk_Vec4(c);
        Unk_HudQuad quad;
        sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Tab icons (cells of the sheet 0x396c0c01, kHinvTabCell).
    const Unk_6274b0Sheet* pSheet = (const Unk_6274b0Sheet*)LookupPointer(0x396c0c01);
    if (pSheet != NULL && *(pObj + 0x174e) == 0 && sub_0af9d10(&state, (void*)pSheet, NULL)) {
        const float m = *pSel != -1 ? *(const float*)(pT + 0x584) : 1.0f;
        const Unk_Vec4f colG = {{1.0f, 1.0f, 1.0f, km * alpha * m}};
        for (int i = 0; i < (int)count; ++i) {
            int row = i;
            const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
            if (v <= 0xff && (uint8_t)v != 0) {
                if (i == 2)
                    continue;
                row = i + (i > 2 ? -1 : 0);
            }
            float x;
            if (*pSel == -1)
                x = *(const float*)(pObj + 0x1814 + i * 4);
            else
                x = i == *(const int32_t*)(pObj + 0x1744) ? 1.0f : 0.0f;
            const float h = (1.0f - x) * 0.0f + x * *(const float*)(pT + 0x24c);
            Unk_HudVec2 pos;
            pos.x = (0.0f + (pT244[0] + *(const float*)(pT + 0x2bc))) + h;
            pos.y = ((float)row * rowStep + (pT244[1] + *(const float*)(pT + 0x2c0))) + 0.0f;
            Unk_HudVec2 cuv0;
            cuv0.x = (float)kHinvTabCell[i][1] * (1.0f / (float)pSheet->m_cols);
            cuv0.y = (float)kHinvTabCell[i][0] * (1.0f / (float)pSheet->m_rows);
            Unk_HudVec2 p1;
            p1.x = pos.x + ((const Unk_HudVec2*)(pT + 0x2b4))->x;
            p1.y = pos.y + ((const Unk_HudVec2*)(pT + 0x2b4))->y;
            Unk_HudVec2 cuv1;
            cuv1.x = cuv0.x + 1.0f / (float)pSheet->m_cols;
            cuv1.y = cuv0.y + 1.0f / (float)pSheet->m_rows;
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &p1, &colG, &colG, &cuv0, &cuv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        sub_0af9ab0(&state, false);
    }

    if (*(pObj + 0x174c) != 0) {
        Hinv_PushItem(0x3045);
        float m = 0.0f;
        if (k == 1.0f)
            m = sub_031c050(pMh);
        if (k == 0.0f && *(pObj + 0x174e) == 0) {
            uint32_t rect[4];
            rect[0] = *(const uint32_t*)(pT + 0x234);
            rect[1] = *(const uint32_t*)(pT + 0x238);
            rect[2] = *(const uint32_t*)(pT + 0x22c);
            rect[3] = *(const uint32_t*)(pT + 0x230);
            uint8_t style[0x28];
            sub_031a9b0(style);
            Hinv_031cd10Params params;
            params.m_00 = 0x14;
            for (int n = 0; n < 4; ++n)
                params.m_08[n] = 0;
            params.m_18 = 0;
            params.m_1c = -1;
            params.m_20 = 0;
            params.m_24 = 0xffffffff;
            params.m_28 = 1.0f;
            sub_031cd10(pMh, pBatch, style, &params, rect, 1, 1);
        }
        if (sub_0af9ce0(&state, NULL, NULL, NULL)) {
            const float f = *(const float*)(pT + 0x4dc);
            const float fm = f * m;
            const Unk_Vec4f colH = {{*(const float*)(pT + 0x4d0), *(const float*)(pT + 0x4d4),
                                     *(const float*)(pT + 0x4d8), fm / ((1.0f - f) + fm)}};
            const Unk_HudVec2* p0 = (const Unk_HudVec2*)(pT + 0x4c8);
            Unk_HudVec2 p1;
            p1.x = p0->x + ((const Unk_HudVec2*)(pT + 0x4c0))->x;
            p1.y = p0->y + ((const Unk_HudVec2*)(pT + 0x4c0))->y;
            Unk_HudQuad quad;
            sub_0af8000(&quad, p0, &p1, &colH, &colH, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    } else if (*(pObj + 0x174e) == 0) {
        const Unk_NdHudTextBox* pBox = (const Unk_NdHudTextBox*)(*(const uint8_t* const*)(pG + 0x5e8) + 0x238);
        if (*pSel != -1) {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pT + 0xf8));
            sub_0af5c70(pBox, &zero, km * alpha, s, s);
        } else {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, 0x79d5a272);
            sub_0af5c70(pBox, &zero, alpha, s, s);
        }
    }

    if (*(pObj + 0x174e) == 0) {
        const uint16_t v = *(const uint16_t*)(g_15f5110 + 0x2fc);
        if (v > 0xff || (uint8_t)v == 0) {
            char buf[0x100];
            sub_0be5380(&g_1a89460, buf, 0x100, 0x4c1e51fa, *(const int32_t*)(pObj + 0x24d8), 0);
            Unk_HudVec2 zero = {0.0f, 0.0f};
            sub_0af5c70((const Unk_NdHudTextBox*)(pT + 0x554), &zero, km * alpha, buf);
        }
    }
}

// @func 0x006355d0
// Draws the player's current slot record with sub_0635650 (x 0, w 1, flag 0), using the layout at
// LookupPointer(0x9353ed16) +0x28.  The player object is g_15ffd00 +0x568: slot index +0x2e4
// selects a record at +0x20 (stride 0x2c), and index 5 the record at +0x2f0 indexed by +0x5b4.
// The first two arguments of sub_0635650 are not read; the image passes leftover registers.
void sub_06355d0(float a, float b)
{
    const void* pLayout = *(void* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x28);
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const int64_t slot = *(const int32_t*)(pObj + 0x2e4);
    const uint8_t* pRec;
    if (slot == 5)
        pRec = pObj + (int64_t)*(const int32_t*)(pObj + 0x5b4) * 0x2c + 0x2f0;
    else
        pRec = pObj + slot * 0x2c + 0x20;
    sub_0635650(NULL, NULL, pLayout, pRec, 0, 0.0f, a, b, 1.0f);
}

// @func 0x00635650
// Draws one slot record pRec (0x2c bytes: id +0, +8, +0xc, flag byte +0x14) of the layout pLayout.
// The layout's entry list (+0xa8, next +0xd0) is searched for the entry whose +8 matches the record's
// id; without one nothing is drawn.  The offset is x * layout +0x60 (flag set, x <= 1), layout +0x60
// + (x - 1) * lerp(layout +0x68, layout +0x60, b) (flag set, x > 1) or x * layout +0x70 (flag
// clear); the corner is that plus g_15ffd00 +0x5c8, layout +0 / +4, layout +0x3c / +0x10 and the
// entry's +0x54 / +0x58.  a fades the ends: (x + 0.5) * 2 below 0, (w - (x + 0.5)) * 2 past w - 1.
// The quad (entry +0x44 / +0x48 scaled by v, centred) uses texture sub_0af6720(entry +0x30) with the
// colour layout +0x7c whitened by u (times layout +0x8c when pRec +8 is 0 and pRec +0xc is positive);
// if pRec +0x14 is set a white quad with texture sub_0af54e0(*(layout +0xa0)) follows.  The quad
// state's batch is left NULL.  a0 / a1 are not read [abi].
void sub_0635650(void* a0, void* a1, const void* pLayoutV, const void* pRecV, uint32_t flag, float x, float a,
                 float b, float w)
{
    (void)a0;
    (void)a1;
    const uint8_t* pLayout = (const uint8_t*)pLayoutV;
    const uint8_t* pRec = (const uint8_t*)pRecV;
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    const uint8_t* pEntry = *(const uint8_t* const*)(pLayout + 0xa8);
    for (;;) {
        if (pEntry == NULL)
            return;
        if (*(const uint32_t*)(pEntry + 8) == *(const uint32_t*)pRec)
            break;
        pEntry = *(const uint8_t* const*)(pEntry + 0xd0);
    }

    const Unk_HudVec2* p60 = (const Unk_HudVec2*)(pLayout + 0x60);
    Unk_HudVec2 off;
    if ((uint8_t)flag != 0) {
        if (1.0f >= x) {
            off.x = x * p60->x;
            off.y = x * p60->y;
        } else {
            const Unk_HudVec2* p68 = (const Unk_HudVec2*)(pLayout + 0x68);
            const float s = x + -1.0f;
            off.x = p60->x + s * (b * p60->x + (1.0f - b) * p68->x);
            off.y = p60->y + s * (b * p60->y + (1.0f - b) * p68->y);
        }
    } else {
        const Unk_HudVec2* p70 = (const Unk_HudVec2*)(pLayout + 0x70);
        off.x = x * p70->x;
        off.y = x * p70->y;
    }
    const uint8_t* pG = (const uint8_t*)g_15ffd00;
    float px = off.x + *(const float*)(pG + 0x5c8);
    float py = off.y + *(const float*)(pG + 0x5cc);
    px = px + *(const float*)(pLayout + 0x00);
    py = py + *(const float*)(pLayout + 0x04);
    px = px + *(const float*)(pLayout + 0x3c);
    py = py + *(const float*)(pLayout + 0x10);
    px = px + *(const float*)(pEntry + 0x54);
    py = py + *(const float*)(pEntry + 0x58);
    Unk_HudVec2 p0;
    p0.x = px;
    p0.y = py;

    if (0.0f > x)
        a = ((x + 0.5f) + (x + 0.5f)) * a;
    else if (x > w + -1.0f)
        a = ((w - (x + 0.5f)) + (w - (x + 0.5f))) * a;

    const float ax = x < 0.0f ? -x : x;   // andps with 0x7fffffff
    float d = Hinv_Min(Hinv_Max(ax + ax, 0.0f), 1.0f);
    float t1 = Hinv_Max(d * 0.0f + (1.0f - d), 0.0f);
    const float bb = Hinv_Min(Hinv_Max(b, 0.0f), 1.0f);
    t1 = Hinv_Min(t1, 1.0f);
    const float s = bb + (1.0f - bb) * t1;
    const float u = Hinv_Min(Hinv_Max(s, t1), Hinv_Max(t1, 1.0f));
    const float v = u + (1.0f - u) * *(const float*)(pLayout + 0x78);
    const Unk_Vec4f* pC = (const Unk_Vec4f*)(pLayout + 0x7c);
    Unk_Vec4f color;
    for (int i = 0; i < 4; ++i)
        color.m[i] = pC->m[i] + (1.0f - pC->m[i]) * u;
    const float h = (1.0f - v) * 0.5f;
    p0.x = px + h * *(const float*)(pEntry + 0x44);
    p0.y = py + h * *(const float*)(pEntry + 0x48);
    Unk_HudVec2 p1;
    p1.x = p0.x + v * *(const float*)(pEntry + 0x44);
    p1.y = p0.y + v * *(const float*)(pEntry + 0x48);
    if (*(const int32_t*)(pRec + 8) == 0 && *(const int32_t*)(pRec + 0xc) > 0) {
        const Unk_Vec4f* pM = (const Unk_Vec4f*)(pLayout + 0x8c);
        for (int i = 0; i < 4; ++i)
            color.m[i] = color.m[i] * pM->m[i];
    }
    color.m[3] = a * color.m[3];

    const Unk_HudTexRef ref = sub_0af6720(*(const char* const*)(pEntry + 0x30), 0);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd890
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
    sub_0af9630(&state, ref, &quad);
    if (*(const uint8_t*)(pRec + 0x14) != 0) {
        const Unk_HudTexRef ref2 = sub_0af54e0(**(const uint32_t* const*)(pLayout + 0xa0), 0);
        const Unk_Vec4f top = {{1.0f, 1.0f, 1.0f, 1.0f}};
        const Unk_Vec4f bottom = {{1.0f, 1.0f, 1.0f, 1.0f}};
        const Unk_Vec4f white2 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudVec2 uv0b = {0.0f, 0.0f};
        Unk_HudVec2 uv1b = {1.0f, 1.0f};
        Unk_HudQuad quad2;
        sub_0af8000(&quad2, &p0, &p1, &top, &bottom, &uv0b, &uv1b, &white2);
        sub_0af9630(&state, ref2, &quad2);
    }
}

// @func 0x00635a70
// Draws one inventory item tile (called by 0x6327d0).  pItem: id +0, value +4, count +8, max +0xc,
// alternative value / max +0x18 / +0x1c (used when +0x1c is non-zero), second-row count +0x24 (also
// "-upgraded" id suffix when set) and its limit +0x20, badge mode +0x28.  G is
// LookupPointer(0x9353ed16); its layout G +0x28 lists the entries (+0xa8, next +0xd0) searched by id.
//  * The icon quad: entry +0x30 texture at G +0x98 + entry +0x5c + *pOffset, size s * entry +0x4c,
//    colour *pTint * G +0x380 (G +0x370 when value and count are both 0), rotated by entry +0x94
//    degrees about its centre.
//  * Text (entry +0x91): the text box G +0x340 moved by entry +0x28 and scaled about the corner,
//    "%.0f%%" of value / max * 100 for bar entries (entry +0xc8), otherwise "%d" of the count.
//  * Badge (mode 1: G +0x390, else G +0x3a0) over the rectangle entry +0xa0.
//  * Bar entries (entry +0xc8 = B): background (B +0), fill (B +4, colour B +0x14 above B +0x34 else
//    B +0x24) of width value / max, and a marker (B +8) at the fill's left edge, into a second quad
//    state with a NULL batch that is never flushed.
//  * Pip entries (entry +0x90 low byte; hidden when the max is at most 1 and byte 2 is set):
//    max / entry +0x9c pips of entry +0x10, the current one scaled by (value % per) * 0.5 / per + 0.5
//    and later ones halved, then a second row of pItem +0x24 pips, those from pItem +0x20 on halved.
// The first quad state's batch is pBatch.
void sub_0635a70(void* pBatch, const void* pItemV, const Unk_HudVec2* pOffset, const Unk_Vec4f* pTint, float s)
{
    const uint8_t* pItem = (const uint8_t*)pItemV;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    Unk_HudQuadState stateB;
    stateB.m_batch = NULL;
    *(uint64_t*)stateB.pad_08 = 0;
    sub_0af8800(&stateB.m_textures, NULL, NULL, NULL, NULL);

    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    uint32_t id = *(const uint32_t*)pItem;
    const uint8_t* pLayout = *(const uint8_t* const*)(pG + 0x28);
    if (*(const int32_t*)(pItem + 0x24) != 0)
        id = sub_0be8610(id, "-upgraded", true);
    const uint8_t* pEntry = *(const uint8_t* const*)(pLayout + 0xa8);
    for (;;) {
        if (pEntry == NULL)
            return;
        if (*(const uint32_t*)(pEntry + 8) == id)
            break;
        pEntry = *(const uint8_t* const*)(pEntry + 0xd0);
    }

    const Unk_HudVec2* pG98 = (const Unk_HudVec2*)(pG + 0x98);
    uint32_t maxV = *(const uint32_t*)(pItem + 0x1c);
    const uint32_t* pValue = (const uint32_t*)(pItem + 0x18);
    if (maxV == 0) {
        pValue = (const uint32_t*)(pItem + 4);
        maxV = *(const uint32_t*)(pItem + 0xc);
    }
    const uint32_t value = *pValue;
    Unk_HudVec2 p0;
    p0.x = (pG98->x + *(const float*)(pEntry + 0x5c)) + pOffset->x;
    p0.y = (pG98->y + *(const float*)(pEntry + 0x60)) + pOffset->y;
    Unk_HudVec2 p1;
    p1.x = s * *(const float*)(pEntry + 0x4c) + p0.x;
    p1.y = s * *(const float*)(pEntry + 0x50) + p0.y;
    const Unk_Vec4f* pIconCol = (const Unk_Vec4f*)(pG + 0x380);
    if (value == 0 && *(const int32_t*)(pItem + 8) == 0)
        pIconCol = (const Unk_Vec4f*)(pG + 0x370);
    Unk_Vec4f colour;
    for (int i = 0; i < 4; ++i)
        colour.m[i] = pTint->m[i] * pIconCol->m[i];
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd8a0
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    {
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &colour, &colour, &uv0, &uv1, &white);
        Unk_HudVec2 centre;
        centre.x = (p0.x + p1.x) * 0.5f;
        centre.y = (p0.y + p1.y) * 0.5f;
        sub_0af8420(&quad, &centre, *(const float*)(pEntry + 0x94) * 6.2831855f / 360.0f);
        sub_0af9630(&state, sub_0af6720(*(const char* const*)(pEntry + 0x30), 0), &quad);
    }
    const float frac = (float)*(const int32_t*)(pItem + 4) / (float)*(const int32_t*)(pItem + 0xc);

    const uint8_t* pBar = *(const uint8_t* const*)(pEntry + 0xc8);
    if (*(const uint8_t*)(pEntry + 0x91) != 0) {
        Unk_NdHudTextBox box = *(const Unk_NdHudTextBox*)(pG + 0x340);
        box.m_x = p0.x + (((box.m_x + *(const float*)(pEntry + 0x28)) + (pG98->x + pOffset->x)) - p0.x) * s;
        box.m_y = p0.y + (((box.m_y + *(const float*)(pEntry + 0x2c)) + (pG98->y + pOffset->y)) - p0.y) * s;
        for (int i = 0; i < 4; ++i)
            box.m_color[i] = pTint->m[i] * box.m_color[i];
        if (*(const uint8_t* const*)(pEntry + 0xc8) != NULL) {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            sub_0af5c70(&box, &zero, 1.0f, "%.0f%%", (double)(frac * 100.0f));
        } else {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            sub_0af5c70(&box, &zero, 1.0f, "%d", *(const int32_t*)(pItem + 8));
        }
    }

    const int32_t mode = *(const int32_t*)(pItem + 0x28);
    if (mode != 0) {
        void* pBadge = (void*)(pG + (mode == 1 ? 0x390 : 0x3a0));
        if (sub_0af9d10(&state, pBadge, NULL)) {
            const Unk_Vec4f white2 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 buv0 = {0.0f, 0.0f};
            Unk_HudVec2 buv1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8210(&quad, (const Unk_HudRect*)(pEntry + 0xa0), &p0, &colour, &buv0, &buv1, &white2);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    pBar = *(const uint8_t* const*)(pEntry + 0xc8);
    if (pBar != NULL) {
        const uint32_t per = *(const uint32_t*)(pEntry + 0x9c);
        const float n = (float)(int64_t)(uint32_t)(maxV / per - 1);
        Unk_HudVec2 pos;
        pos.x = p0.x + ((*(const float*)(pEntry + 0x70) + ((pG98->x + pOffset->x) - n * *(const float*)(pEntry + 0x6c))) - p0.x) * s;
        pos.y = p0.y + ((*(const float*)(pEntry + 0x74) + (pG98->y + pOffset->y)) - p0.y) * s;
        Unk_HudVec2 size;
        size.x = s * *(const float*)(pEntry + 0x64);
        size.y = s * *(const float*)(pEntry + 0x68);
        Unk_Vec4f col2;
        for (int i = 0; i < 4; ++i)
            col2.m[i] = pTint->m[i] * ((const Unk_Vec4f*)(pEntry + 0x10))->m[i];
        {
            const Unk_HudTexRef ref = sub_0af54e0(*(const uint32_t*)pBar, 0);
            Unk_HudVec2 q1;
            q1.x = pos.x + size.x;
            q1.y = pos.y + size.y;
            const Unk_Vec4f w = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 a0 = {0.0f, 0.0f};
            Unk_HudVec2 a1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &q1, &col2, &col2, &a0, &a1, &w);
            sub_0af9630(&stateB, ref, &quad);
        }
        const float fw = frac * size.x;
        Unk_HudVec2 pA;
        pA.x = (size.x - fw) + pos.x;
        pA.y = pos.y;
        pBar = *(const uint8_t* const*)(pEntry + 0xc8);
        const Unk_Vec4f* pFill = (frac > *(const float*)(pBar + 0x34)) ? (const Unk_Vec4f*)(pBar + 0x14)
                                                                      : (const Unk_Vec4f*)(pBar + 0x24);
        Unk_Vec4f col3;
        for (int i = 0; i < 4; ++i)
            col3.m[i] = pTint->m[i] * pFill->m[i];
        {
            const Unk_HudTexRef ref = sub_0af54e0(*(const uint32_t*)(pBar + 4), 0);
            Unk_HudVec2 q1;
            q1.x = pA.x + fw;
            q1.y = size.y + pos.y;
            const Unk_Vec4f w = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 a0 = {0.0f, 0.0f};
            Unk_HudVec2 a1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pA, &q1, &col3, &col3, &a0, &a1, &w);
            sub_0af9630(&stateB, ref, &quad);
        }
        pBar = *(const uint8_t* const*)(pEntry + 0xc8);
        Unk_HudVec2 msz;
        msz.x = *(const float*)(pBar + 0xc) * s;
        msz.y = *(const float*)(pBar + 0x10) * s;
        Unk_HudVec2 mp = pA;
        const float x1 = pA.x - msz.x * 0.5f;
        mp.x = (frac == 0.0f) ? x1 - msz.x * 0.5f : x1;
        pBar = *(const uint8_t* const*)(pEntry + 0xc8);
        {
            const Unk_HudTexRef ref = sub_0af54e0(*(const uint32_t*)(pBar + 8), 0);
            Unk_HudVec2 q1;
            q1.x = mp.x + msz.x;
            q1.y = pA.y + msz.y;
            const Unk_Vec4f w = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 a0 = {0.0f, 0.0f};
            Unk_HudVec2 a1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &mp, &q1, &col2, &col2, &a0, &a1, &w);
            sub_0af9630(&stateB, ref, &quad);
        }
        return;
    }

    const uint32_t flags = *(const uint32_t*)(pEntry + 0x90);
    if ((uint8_t)flags == 0)
        return;
    if (maxV <= 1 && (flags & 0xff0000) != 0)
        return;
    const uint32_t per = *(const uint32_t*)(pEntry + 0x9c);
    const uint32_t full = maxV / per;
    const uint32_t cur = value / per;
    const uint32_t rem = value % per;
    void* pTex = sub_0af6920(sub_0af6720(*(const char* const*)(pEntry + 0x38), 0));
    if (!sub_0af9ce0(&state, pTex, NULL, NULL))
        return;
    const float n = (float)(int64_t)(uint32_t)(full - 1);
    Unk_HudVec2 pos;
    pos.x = p0.x + ((*(const float*)(pEntry + 0x70) + ((pG98->x + pOffset->x) - n * *(const float*)(pEntry + 0x6c))) - p0.x) * s;
    pos.y = p0.y + ((*(const float*)(pEntry + 0x74) + (pG98->y + pOffset->y)) - p0.y) * s;
    if (full != 0) {
        const float pip = ((float)(int64_t)rem * 0.5f) / (float)(int32_t)per + 0.5f;
        Unk_HudVec2 size;
        size.x = *(const float*)(pEntry + 0x64) * s;
        size.y = *(const float*)(pEntry + 0x68) * s;
        const float step = s * *(const float*)(pEntry + 0x6c);
        const Unk_Vec4f* pC = (const Unk_Vec4f*)(pEntry + 0x10);
        for (uint32_t i = 0; i < full; ++i) {
            Unk_Vec4f c;
            if (i == cur) {
                for (int k = 0; k < 4; ++k)
                    c.m[k] = pip * pC->m[k];
            } else {
                c = *pC;
                if (i > cur)
                    for (int k = 0; k < 4; ++k)
                        c.m[k] = c.m[k] * 0.5f;   // rodata 0x10fd8c0
            }
            for (int k = 0; k < 4; ++k)
                c.m[k] = c.m[k] * pTint->m[k];
            Unk_HudVec2 q1;
            q1.x = pos.x + size.x;
            q1.y = pos.y + size.y;
            const Unk_Vec4f w = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 a0 = {0.0f, 0.0f};
            Unk_HudVec2 a1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &q1, &c, &c, &a0, &a1, &w);
            sub_0af9970(&state, &quad, 1.0f);
            pos.x = step + pos.x;
        }
    }
    const uint32_t cnt2 = *(const uint32_t*)(pItem + 0x24);
    if (cnt2 != 0) {
        const uint32_t lim = *(const uint32_t*)(pItem + 0x20);
        pos.x = p0.x + ((*(const float*)(pEntry + 0xb0) +
                         ((pG98->x + pOffset->x) - (float)(int64_t)cnt2 * 0.5f * *(const float*)(pEntry + 0xc0))) - p0.x) * s;
        pos.y = p0.y + ((*(const float*)(pEntry + 0xb4) + (pG98->y + pOffset->y)) - p0.y) * s;
        Unk_HudVec2 size;
        size.x = s * *(const float*)(pEntry + 0xb8);
        size.y = s * *(const float*)(pEntry + 0xbc);
        const float step = s * *(const float*)(pEntry + 0xc0);
        for (uint32_t i = 0;; ++i) {
            const float k = (i < lim) ? 1.0f : 0.5f;
            Unk_Vec4f c;
            for (int j = 0; j < 4; ++j)
                c.m[j] = k * ((const Unk_Vec4f*)(pEntry + 0x10))->m[j] * pTint->m[j];
            Unk_HudVec2 q1;
            q1.x = pos.x + size.x;
            q1.y = pos.y + size.y;
            const Unk_Vec4f w = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudVec2 a0 = {0.0f, 0.0f};
            Unk_HudVec2 a1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &pos, &q1, &c, &c, &a0, &a1, &w);
            sub_0af9970(&state, &quad, 1.0f);
            pos.x = step + pos.x;
            if (cnt2 - 1 == i)
                break;
        }
    }
    sub_0af9ab0(&state, false);
}

// @func 0x006367c0
// Draws the Hinv_BuffInfo filled by DrawBuffs.  P is LookupPointer(0x9353ed16) +0x5e8 -> +8 (the
// buff layout); the pen starts at P +0 plus the vector at (L +0x20) +8 (L = the +0x5e8 block) and
// moves by P +0x10 per slot; t = clamp01((timer - obj +0x176c) / 300 / P +0x5e0) lerps the selected
// slot (DrawBuffs' m_db, re-read here from obj +0x1768) between its two layouts.  Colour
// (1, 1, 1, alpha) throughout.  Passes, each only when sub_0af9d10 accepts its texture:
//  * P +0x18: per slot a nine-slice frame (P +0x1b0, selected P +0x370 / +0x530), the name m_0c in a
//    box chosen by bit i of m_c8 (P +0x50 / +0x80, selected +0x210/+0x3d0 or +0x240/+0x400) and,
//    when m_12 is clear and m_08 positive, the string m_bc formatted with m_08 (P +0x150 / +0x180,
//    selected +0x310/+0x4d0 or +0x340/+0x500).
//  * P +0x28: m_11 pips (rect P +0xb0, selected +0x270/+0x430), step P +0x48.
//  * P +0x590 when obj +0x24c8 is positive: one bar at the selected slot's next pip, rect lerped
//    P +0x5a0 / +0x5c0 by that value.
//  * P +0x38: pips m_11 .. m_10 - 1; bit i set pulses by sin(timer / 300 * 2 pi * P +0x5e4) between
//    two rects, the first pip uses the pulsing or plain rect (P +0xd0 / lerp P +0x290 / +0x450),
//    the rest P +0x130 (selected P +0x2f0 / +0x4b0).
//  * Sheet LookupPointerOrDefault(m_dc): cell m_00 of each slot (cols / rows at +0x10 / +0x14) in
//    rect P +0x1f0 (selected P +0x3b0 / +0x570).
// Then the strings m_b8 (box P +0x5e8) and m_b4 (P +0x618) at the pen, and m_bc formatted with m_d4
// (box P +0x648 at offset P +0).  The first two _FSin calls (sin of timer / 300 * 2 pi / L +0x70,
// and cos of lerp(-pi/6, pi/2, clamp01(m_c0))) have their results discarded in the image; they are
// kept.  m_c0 is read as a float here.  a0 is not read [abi].
void sub_06367c0(void* a0, void* pBatch, const Hinv_BuffInfo* pInfo, float alpha)
{
    (void)a0;
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x5e8);
    const uint8_t* pP = *(const uint8_t* const*)(pL + 8);
    // UNRESOLVED: both results are unused in the image [V 0x63685b, 0x6368c8].
    sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.2831855f /
         *(const float*)(pL + 0x70));
    float c0 = *(const float*)&pInfo->m_c0;
    c0 = Hinv_Min(Hinv_Max(c0, 0.0f), 1.0f);
    float ang = c0 * 1.5707964f + (1.0f - c0) * -0.5235988f;
    ang = Hinv_Min(Hinv_Max(ang, -0.5235988f), 1.5707964f);
    cosf(ang);

    const Unk_Vec4f colour = {{1.0f, 1.0f, 1.0f, alpha}};
    const Unk_HudVec2 off = *(const Unk_HudVec2*)(*(const uint8_t* const*)(pL + 0x20) + 8);
    const Unk_HudVec2* pP0 = (const Unk_HudVec2*)pP;
    const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pP + 0x10);
    const Unk_HudVec2* pPip = (const Unk_HudVec2*)(pP + 0x48);
    Unk_HudVec2 pos;
    pos.x = off.x + pP0->x;
    pos.y = off.y + pP0->y;
    float t = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) - *(const int32_t*)(pObj + 0x176c)) /
              300.0f / *(const float*)(pP + 0x5e0);
    const int32_t sel = *(const int8_t*)(pObj + 0x1768);
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    t = t + (1.0f - t) * 0.0f;
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);

    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    // Frames and names.
    if (sub_0af9d10(&state, (void*)(pP + 0x18), NULL)) {
        for (int i = 0; i < (int8_t)pInfo->m_d8; ++i) {
            const Hinv_BuffEntry* pE = &pInfo->m_entries[i];
            const uint32_t bit = (1u << i) & pInfo->m_c8;
            Unk_NdHudLerp40 frame;
            if (i == sel)
                frame = sub_0af7bd0((const Unk_NdHudLerp40*)(pP + 0x370), (const Unk_NdHudLerp40*)(pP + 0x530), t);
            else
                frame = *(const Unk_NdHudLerp40*)(pP + 0x1b0);
            sub_0afa380(&state, (const Unk_HudSliceRect*)&frame, &pos, &colour);
            Unk_NdHudTextBox box;
            if (bit != 0) {
                if (i == sel)
                    box = sub_0af7a70((const Unk_NdHudTextBox*)(pP + 0x210), (const Unk_NdHudTextBox*)(pP + 0x3d0), t);
                else
                    box = *(const Unk_NdHudTextBox*)(pP + 0x50);
            } else {
                if (i == sel)
                    box = sub_0af7a70((const Unk_NdHudTextBox*)(pP + 0x240), (const Unk_NdHudTextBox*)(pP + 0x400), t);
                else
                    box = *(const Unk_NdHudTextBox*)(pP + 0x80);
            }
            const char* s = sub_0be50f0(&g_1a89460, pE->m_0c);
            sub_0af5c70(&box, &pos, alpha, s, s);
            if (pE->m_12 == 0 && (int32_t)pE->m_08 > 0) {
                char buf[0x40] = {};
                if (pInfo->m_bc != 0)
                    sub_0be5380(&g_1a89460, buf, 0x40, pInfo->m_bc, (int32_t)pE->m_08, 0);
                Unk_NdHudTextBox box2;
                if (bit != 0) {
                    if (i == sel)
                        box2 = sub_0af7a70((const Unk_NdHudTextBox*)(pP + 0x310), (const Unk_NdHudTextBox*)(pP + 0x4d0), t);
                    else
                        box2 = *(const Unk_NdHudTextBox*)(pP + 0x150);
                } else {
                    if (i == sel)
                        box2 = sub_0af7a70((const Unk_NdHudTextBox*)(pP + 0x340), (const Unk_NdHudTextBox*)(pP + 0x500), t);
                    else
                        box2 = *(const Unk_NdHudTextBox*)(pP + 0x180);
                }
                sub_0af5c70(&box2, &pos, alpha, buf);
            }
            pos.x = pStep->x + pos.x;
            pos.y = pStep->y + pos.y;
        }
        sub_0af9ab0(&state, false);
    }

    // Level pips (m_11 per slot).
    pos.x = pP0->x + off.x;
    pos.y = pP0->y + off.y;
    if (sub_0af9d10(&state, (void*)(pP + 0x28), NULL)) {
        for (int i = 0; i < (int8_t)pInfo->m_d8; ++i) {
            Unk_NdHudLerp20 rect;
            if (i == sel)
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x270), (const Unk_NdHudLerp20*)(pP + 0x430), t);
            else
                rect = *(const Unk_NdHudLerp20*)(pP + 0xb0);
            for (int j = 0; j < (int8_t)pInfo->m_entries[i].m_11; ++j) {
                const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd8d0
                const Unk_HudVec2 uv0 = {0.0f, 0.0f};
                const Unk_HudVec2 uv1 = {1.0f, 1.0f};
                Unk_HudVec2 p;
                p.x = (float)j * pPip->x + pos.x;
                p.y = (float)j * pPip->y + pos.y;
                Unk_HudQuad quad;
                sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, &p, &colour, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
            pos.x = pStep->x + pos.x;
            pos.y = pStep->y + pos.y;
        }
        sub_0af9ab0(&state, false);
    }

    // Progress bar at the selected slot's next pip.
    pos.x = pP0->x + off.x;
    pos.y = pP0->y + off.y;
    if (*(const float*)(pObj + 0x24c8) > 0.0f && sub_0af9d10(&state, (void*)(pP + 0x590), NULL)) {
        const Unk_HudRect rect =
            sub_0af7b40((const Unk_HudRect*)(pP + 0x5a0), (const Unk_HudRect*)(pP + 0x5c0), *(const float*)(pObj + 0x24c8));
        const float fs = (float)sel;
        const float fl = (float)(int8_t)pInfo->m_entries[sel].m_11;
        Unk_HudVec2 p;
        p.x = fs * pStep->x + pos.x + pPip->x * fl;
        p.y = fs * pStep->y + pos.y + pPip->y * fl;
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8100(&quad, &rect, &p, &colour, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Remaining levels (m_11 .. m_10 - 1); the first one pulses when bit i of m_c8 is set.
    if (sub_0af9d10(&state, (void*)(pP + 0x38), NULL)) {
        const float pulse =
            sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.2831855f *
                 *(const float*)(pP + 0x5e4)) * 0.5f + 0.5f;
        for (int i = 0; i < (int8_t)pInfo->m_d8; ++i) {
            const Hinv_BuffEntry* pE = &pInfo->m_entries[i];
            Unk_NdHudLerp20 first;
            if ((pInfo->m_c8 >> (i & 31)) & 1) {
                Unk_NdHudLerp20 a, b;
                if (i == sel) {
                    a = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x2b0), (const Unk_NdHudLerp20*)(pP + 0x470), t);
                    b = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x2d0), (const Unk_NdHudLerp20*)(pP + 0x490), t);
                } else {
                    a = *(const Unk_NdHudLerp20*)(pP + 0xf0);
                    b = *(const Unk_NdHudLerp20*)(pP + 0x110);
                }
                first = sub_0af7cb0(&a, &b, pulse);
            } else {
                if (i == sel)
                    first = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x290), (const Unk_NdHudLerp20*)(pP + 0x450), t);
                else
                    first = *(const Unk_NdHudLerp20*)(pP + 0xd0);
            }
            Unk_NdHudLerp20 rest;
            if (i == sel)
                rest = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x2f0), (const Unk_NdHudLerp20*)(pP + 0x4b0), t);
            else
                rest = *(const Unk_NdHudLerp20*)(pP + 0x130);
            for (int j = (int8_t)pE->m_11; j < (int8_t)pE->m_10; ++j) {
                const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
                const Unk_HudVec2 uv0 = {0.0f, 0.0f};
                const Unk_HudVec2 uv1 = {1.0f, 1.0f};
                Unk_HudVec2 p;
                p.x = (float)j * pPip->x + pos.x;
                p.y = (float)j * pPip->y + pos.y;
                const Unk_NdHudLerp20* pRect = j == (int8_t)pE->m_11 ? &first : &rest;
                Unk_HudQuad quad;
                sub_0af8320(&quad, (const Unk_HudColorRect*)pRect, &p, &colour, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
            pos.x = pStep->x + pos.x;
            pos.y = pStep->y + pos.y;
        }
        sub_0af9ab0(&state, false);
    }

    // Buff icons: cell m_00 of the sheet m_dc.
    const Unk_6274b0Sheet* pSheet = (const Unk_6274b0Sheet*)LookupPointerOrDefault(pInfo->m_dc, NULL);
    if (pSheet != NULL && sub_0af9d10(&state, (void*)pSheet, NULL)) {
        pos.x = pP0->x + off.x;
        pos.y = pP0->y + off.y;
        const float cellU = 1.0f / (float)pSheet->m_cols;
        const float cellV = 1.0f / (float)pSheet->m_rows;
        for (int i = 0; i < (int8_t)pInfo->m_d8; ++i) {
            const uint32_t id = pInfo->m_entries[i].m_00;
            Unk_HudVec2 uv0;
            uv0.x = cellU * (float)(int32_t)(id % pSheet->m_cols);
            uv0.y = cellV * (float)(int32_t)(id / pSheet->m_cols);
            Unk_HudVec2 uv1;
            uv1.x = cellU + uv0.x;
            uv1.y = cellV + uv0.y;
            Unk_NdHudLerp20 rect;
            if (i == sel)
                rect = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x3b0), (const Unk_NdHudLerp20*)(pP + 0x570), t);
            else
                rect = *(const Unk_NdHudLerp20*)(pP + 0x1f0);
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)&rect, &pos, &colour, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            pos.x = pStep->x + pos.x;
            pos.y = pStep->y + pos.y;
        }
        sub_0af9ab0(&state, false);
    }

    // Captions at the pen (left wherever the last pass moved it).
    if (pInfo->m_b8 != 0) {
        const char* s = sub_0be50f0(&g_1a89460, pInfo->m_b8);
        sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x5e8), &pos, alpha, s, s);
    }
    if (pInfo->m_b4 != 0) {
        const char* s = sub_0be50f0(&g_1a89460, pInfo->m_b4);
        sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x618), &pos, alpha, s, s);
    }
    if (pInfo->m_bc != 0) {
        char buf[0x40];   // not cleared [V 0x6378e0]
        sub_0be5380(&g_1a89460, buf, 0x40, pInfo->m_bc, (int32_t)pInfo->m_d4, 0);
        sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x648), pP0, alpha, buf);
    }
}

// @func 0x00636790
// Interpolation: the first pair is b + t (a - b), the second pair a[2..3] scaled by t (no b term).
// No callers in the database.
Unk_Vec4f sub_0636790(const Unk_Vec4f* pA, const Unk_Vec4f* pB, float t)
{
    Unk_Vec4f r;
    r.m[0] = pB->m[0] + t * (pA->m[0] - pB->m[0]);
    r.m[1] = pB->m[1] + t * (pA->m[1] - pB->m[1]);
    r.m[2] = t * pA->m[2];
    r.m[3] = t * pA->m[3];
    return r;
}

// @func 0x00637930
// Draws the ring of slot records of pObj (0x2c bytes each, count +0x2c0, rotation +0x2c4) starting
// at start = (rotation + delta + count) % count (signed): records start + first .. count - 1, then
// records 0 .. start - 1, each with x = i + x0 (i counts the calls) and w = count + x0, the count
// being re-read after every call.  a0 / a1 are only forwarded (sub_0635650 does not read them).
void sub_0637930(void* a0, void* a1, const void* pLayout, const uint8_t* pObj, bool flag, uint8_t first,
                 int32_t delta, float x0, float a, float b)
{
    int32_t count = *(const int32_t*)(pObj + 0x2c0);
    const int32_t start = (*(const int32_t*)(pObj + 0x2c4) + delta + count) % count;
    uint32_t i = 0;
    if ((int32_t)first + start < count) {
        const int64_t k0 = (int32_t)first + start;
        const uint8_t* pRec = pObj + k0 * 0x2c;
        do {
            sub_0635650(a0, a1, pLayout, pRec, flag, (float)(int64_t)i + x0, a, b, (float)count + x0);
            pRec += 0x2c;
            count = *(const int32_t*)(pObj + 0x2c0);
            ++i;
        } while (k0 + (int64_t)i < (int64_t)count);
    }
    if (start > 0) {
        const uint8_t* pRec = pObj;
        int32_t n = start - 1;
        sub_0635650(a0, a1, pLayout, pRec, flag, (float)(int64_t)i + x0, a, b, (float)count + x0);
        while (n != 0) {
            count = *(const int32_t*)(pObj + 0x2c0);
            ++i;
            pRec += 0x2c;
            --n;
            sub_0635650(a0, a1, pLayout, pRec, flag, (float)(int64_t)i + x0, a, b, (float)count + x0);
        }
    }
}

// @func 0x00639a60
// Unk_14c80a8 destructor: empty.  The original base destructor was inline; render.h declares it
// out of line, so this compiles to a call of 0xaf7d20 (itself empty).
Unk_14c80a8::~Unk_14c80a8()
{
}
// @func 0x00639a70 sym=_ZN11Unk_14c80a8D0Ev
// (D0: operator delete only in the image.)

// @func 0x00639a80
// Unk_14c80a8 slot +0x10: empty.
void Unk_14c80a8::vf_10()
{
}

// @func 0x00639a90
// Unk_14c8050 destructor: empty (see Unk_14c80a8's).
Unk_14c8050::~Unk_14c8050()
{
}
// @func 0x00639aa0 sym=_ZN11Unk_14c8050D0Ev
// (D0: operator delete only in the image.)

// @func 0x00639ab0
// Unk_14c8050 slot +0x10: empty.
void Unk_14c8050::vf_10()
{
}
