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
// render-66 added 0x637a90 (Unk_14c80a8 +0x18: four-slot wheel (role INFERRED) with frame quarters, slot counts and
// fitted icons, a scrolling carousel on the selected slot, side lists A / B and their markers) with
// the inlined helpers Hinv_FindEntry / Hinv_FindRec / Hinv_ListHasRec / Hinv_SlotOffset /
// Hinv_DrawFitIcon (one switch serves both the selected slot and slots 0..3: jump tables 0x10fd948
// and 0x10fd958).  Its list B loop is bounded by list A's count, as in the image.
// render-66 also added 0x62c2d0 (page 0xeab3b071): it draws from a 0xa48-byte stack copy of
// LookupPointerInModule(0x9353ed16, 0x863652c5) +0x5e8 -> +0xe90 (memcpy), with the helpers
// Hinv_Mul4 / Hinv_DrawRect / Hinv_DrawColorRect.  Callees sub_06c2540 / sub_045b4a0 are declared
// in unk/game-net.h (render-66 section).  Kept as in the image: sub_06c2540 is called only when
// the selected record's index (not a pointer) is non-zero, and the selected inventory record
// (pSelRec) is read without a NULL test.
// render-66 also added 0x62eb40 (page 0xae4531e0: record columns, booster columns and the rows of
// the current record), with Hinv_DrawUvRect / Hinv_Fade / Hinv_DrawCursorLayer; Hinv_FindEntry
// moved up to its helpers.  Booster-manager callees sub_0403a70 / sub_04052b0 are declared in
// unk/game-net.h (render-66 section).  Kept as in the image: the row bar of the current record is
// drawn from an unwritten local when its +0x10 is not positive (UNRESOLVED in the body).
// render-76 added 0x6298f0 (page 0x730d98ff: frame and panel of layout P, the selected entry's
// rects and two fill bars split at two x thresholds (a solid part, a four-vertex gradient, the rest),
// nine-slice cells of layout Q, the entry icons of sheet 0xc24a083e with counts and texts, level
// pips of sheet 0x68cd459 drawn twice (sub_0626e30 quarters, then sub_06274b0 cells, inlined), row
// bars and labels), with the helpers Hinv_Prod4 / Hinv_SetVertex / Hinv_DrawFillBar /
// Hinv_DrawLerpRect / Hinv_LevelColor.  Callees sub_0459fc0 / sub_0459fe0 are declared in
// unk/game-net.h (render-76 section).  Kept as in the image: an unused second quad state, an unused
// sinf, and the base position computed twice.
// render-80 added 0x6327d0 (closed-inventory page: lerped frames, the count dial with shader
// params, record slots through 0x635a70, network count / stat / "+%d" lines, and the two animated
// pickup panels of L +0x5c8 / +0x5d0 with sounds), with the helpers Hinv_LerpClamp / Hinv_Rec2c /
// Hinv_ScaleBox / Hinv_IconTex.  Net callees are declared in unk/game-net.h (render-80 section).
// The two network flash quads and the two icon rect passes are written as loops (two copies in
// the image).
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
#include <stdio.h>              // sprintf (0x6327d0, render-80)
#include "unk/game-interactable.h"   // g_15198f8 (0x6327d0, render-80)
#include "unk/sfx-process.h"     // sub_07033f0 (0x6327d0, render-80)
#include <string.h>             // memcpy (0x62c2d0)
#include "unk/sce-net.h"        // g_16e6300 icon manager (0x62c2d0)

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
void sub_0635a70(void* pBatch, const void* pItemV, const Unk_HudVec2* pOffset, const Unk_Vec4f* pTint,
                 float s);   // defined below; called by 0x6327d0 (render-80)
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

/// ---- render-76: helpers of 0x6298f0 ----
// Component-wise product of two colours (vmulps).
static inline Unk_Vec4f Hinv_Prod4(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    Unk_Vec4f r;
    for (int i = 0; i < 4; ++i)
        r.m[i] = a.m[i] * b.m[i];
    return r;
}
// Fills a HUD vertex of the gradient quad of Hinv_DrawFillBar (+0x14 is written as 0 here).
static inline void Hinv_SetVertex(Unk_HudVertex* pV, float x, float y, float u, float v, const Unk_Vec4f& c0,
                                  const Unk_Vec4f& c1)
{
    pV->m_pos[0] = x;
    pV->m_pos[1] = y;
    pV->m_pos[2] = 0.0f;
    pV->m_uv.x = u;
    pV->m_uv.y = v;
    pV->m_14[0] = 0.0f;
    pV->m_14[1] = 0.0f;
    pV->m_color0 = Unk_Vec4(_mm_loadu_ps(c0.m));
    pV->m_color1 = Unk_Vec4(_mm_loadu_ps(c1.m));
}
// One fill bar of 0x6298f0, inlined twice (sprite P +0x98 with rects +0xa8 / +0xc8, and sprite
// P +0xe8 with rects +0xf8 / +0x118) [V 0x629e98..0x62a3b2, 0x62a3c1..0x62a8d7].  The rect is lerped
// by t; with obj +0x24c8 > 0 it is drawn in three parts split at x2 and x1 (a solid part up to x2,
// a gradient quad from there to x1 with grey / black second colours, and the rest), otherwise whole
// with colF as the second colour.
static inline void Hinv_DrawFillBar(Unk_HudQuadState* pState, const uint8_t* pP, uint32_t off, const uint8_t* pObj,
                                    float t, const Unk_HudVec2& pos, const Unk_Vec4f& col, float x1, float x2,
                                    const Unk_Vec4f& colF)
{
    if (!sub_0af9d10(pState, (void*)(pP + off), NULL))
        return;
    const Unk_NdHudLerp20 r = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + off + 0x10),
                                          (const Unk_NdHudLerp20*)(pP + off + 0x30), t);
    const Unk_Vec4f c = Hinv_Prod4(col, r.m_color);
    Unk_HudVec2 a;
    Unk_HudQuad quad;
    if (*(const float*)(pObj + 0x24c8) > 0.0f) {
        a.x = pos.x + r.m_pairs[1].x;
        a.y = pos.y + r.m_pairs[1].y;
        const float rw = r.m_pairs[0].x;
        const float rh = r.m_pairs[0].y;
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const float w = Hinv_Min(Hinv_Max(x2 - a.x, 0.0f), rw);
        Unk_HudVec2 uv1;
        uv1.x = w / rw + 0.0f;
        uv1.y = 1.0f;
        Unk_HudVec2 p1;
        p1.x = w + a.x;
        p1.y = rh + a.y;
        const Unk_Vec4f grey = {{0.5f, 0.5f, 0.5f, 1.0f}};    // rodata 0x10fd6c0
        sub_0af8000(&quad, &a, &p1, &c, &c, &uv0, &uv1, &grey);
        sub_0af9970(pState, &quad, 1.0f);

        const float xL = w + a.x;
        const float u2 = uv1.x + (x1 - xL) / rw;
        const float yB = a.y + rh;
        const Unk_Vec4f black = {{0.0f, 0.0f, 0.0f, 1.0f}};   // rodata 0x10fd6d0
        Unk_HudVertex v[4];
        Hinv_SetVertex(&v[0], xL, a.y, uv1.x, uv0.y, c, grey);
        Hinv_SetVertex(&v[1], x1, a.y, u2, uv0.y, c, black);
        Hinv_SetVertex(&v[2], x1, yB, u2, 1.0f, c, black);
        Hinv_SetVertex(&v[3], xL, yB, uv1.x, 1.0f, c, grey);
        sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
        sub_0af9970(pState, &quad, 1.0f);

        const Unk_HudVec2 q0 = {x1, a.y};
        const Unk_HudVec2 uv2 = {u2, uv0.y};
        const Unk_HudVec2 uv3 = {1.0f, 1.0f};
        Unk_HudVec2 q1;
        q1.x = (pos.x + r.m_pairs[1].x + rw - x1) + x1;   // the right edge recomputed from pos [V 0x62a29d..0x62a2b1]
        q1.y = yB;
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd6a0
        sub_0af8000(&quad, &q0, &q1, &c, &c, &uv2, &uv3, &white);
    } else {
        a.x = pos.x + r.m_pairs[1].x;
        a.y = pos.y + r.m_pairs[1].y;
        Unk_HudVec2 p1;
        p1.x = r.m_pairs[0].x + a.x;
        p1.y = r.m_pairs[0].y + a.y;
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        sub_0af8000(&quad, &a, &p1, &c, &c, &uv0, &uv1, &colF);
    }
    sub_0af9970(pState, &quad, 1.0f);
    sub_0af9ab0(pState, false);
}
// Rect P + off (0x20 bytes) lerped to Q, drawn at pos + its offset with UVs (0, 0) .. (1, 1).
static inline void Hinv_DrawLerpRect(Unk_HudQuadState* pState, const uint8_t* pA, const uint8_t* pB, float t,
                                     const Unk_HudVec2& pos, const Unk_Vec4f& col, const Unk_Vec4f& col1)
{
    const Unk_NdHudLerp20 r = sub_0af7cb0((const Unk_NdHudLerp20*)pA, (const Unk_NdHudLerp20*)pB, t);
    const Unk_Vec4f c = Hinv_Prod4(col, r.m_color);
    Unk_HudVec2 a;
    a.x = pos.x + r.m_pairs[1].x;
    a.y = pos.y + r.m_pairs[1].y;
    Unk_HudVec2 p1;
    p1.x = r.m_pairs[0].x + a.x;
    p1.y = r.m_pairs[0].y + a.y;
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &a, &p1, &c, &c, &uv0, &uv1, &col1);
    sub_0af9970(pState, &quad, 1.0f);
}
// Level colour of 0x6298f0's level rows: Q +0x230 + t (Q +0x220 - Q +0x230), alpha times `alpha`.
static inline Unk_Vec4f Hinv_LevelColor(const uint8_t* pQ, float t, float alpha)
{
    const Unk_Vec4f* pHi = (const Unk_Vec4f*)(pQ + 0x220);
    const Unk_Vec4f* pLo = (const Unk_Vec4f*)(pQ + 0x230);
    Unk_Vec4f c;
    for (int i = 0; i < 4; ++i)
        c.m[i] = pLo->m[i] + (pHi->m[i] - pLo->m[i]) * t;
    c.m[3] = c.m[3] * alpha;
    return c;
}

// @func 0x006298f0
// Page 0x730d98ff (called by vf_18 after the frame drawer; a0 is not read).  L =
// LookupPointer(0x9353ed16) +0x5e8; P = L +0x10 and Q = L +0x18 are two layout blocks, origin =
// (L +0x20)->+8.  idx = obj +0x1740 is the selected entry; bit idx of obj +0x24d0 marks entries that
// are available (INFERRED from the 0.7 dimming and the per-entry tests).
//  * Frame P +0x3a0 (rect P +0x3b0), panel P +8 (P +0x20 .. +0x18, UVs P +0x28 / +0x30).
//  * The selected entry's rects, lerped by t = obj +0x17f4[idx]: P +0x48, two fill bars split at
//    x1 = pos.x + P +0x120 + P +0x118 (obj +0x24c8 * 38 + 13) / 64 and x2 = x1 - P +0x2f8, and P +0x138
//    when the entry's bit is set.
//  * Q: nine-slice cells for each record of LookupPointer(0x8bd8c48) (one cell for id 0xad62aa44,
//    else three), lerped by obj +0x2188[j] between two pairs chosen by obj +0x17b4[j] >= 4.
//  * The entries of sub_0459fe0's list (0x30-byte records): icon cells of the sheet
//    LookupPointer(0xc24a083e) (cell +0x18, or 7 / 8 / 0xa / 0xb / 0xe by obj +0x24c4 for type 2),
//    the obj +0x178c count as "%d", and for the selected entry a marker and texts +0x10 / +0x14 (and
//    P +0x2f4 when obj +0x17a4[idx] is set).  The two sinf phases pulse the rect P +0x208 / +0x228
//    and the obj +0x1184 entry's colour.
//  * Per entry with obj +0x17a4[i] > 0, the rect P +0x330 / +0x350.
//  * For obj +0x24d2 rows: level pips (sheet LookupPointer(0x68cd459): four quarters per pip via
//    sub_0626e30, then the same cells as plain sheet cells with the cell of sub_0459fc0's 0x58-byte
//    record obj +0x17ac[j]), an extra pip when obj +0x24f6 is set, row bars Q +0x280 and the row
//    labels (text +4 of LookupPointer(0x8bd8c48)'s records).
//  * Finally the colour rect P +0x380 under sprite P +0x370.
void sub_06298f0(void* a0, void* pBatch, float alpha)
{
    (void)a0;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    // UNRESOLVED: a second quad state is built here and never used [V 0x629933..0x62994f].
    Unk_HudQuadState state2;
    state2.m_batch = NULL;
    *(uint64_t*)state2.pad_08 = 0;
    sub_0af8800(&state2.m_textures, NULL, NULL, NULL, NULL);

    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x5e8);
    const uint8_t* pL20 = *(const uint8_t* const*)(pL + 0x20);
    // UNRESOLVED: this phase's sine is computed and not used [V 0x6299a5].
    sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.2831855f /
         *(const float*)(pL + 0x70));
    const Unk_HudVec2 origin = *(const Unk_HudVec2*)(pL20 + 8);
    const uint32_t* pTabs = (const uint32_t*)LookupPointer(0x8bd8c48);
    const uint8_t* pListA = (const uint8_t*)sub_0459fc0();
    const int32_t* pListB = (const int32_t*)sub_0459fe0();
    const uint8_t* pP = *(const uint8_t* const*)(pL + 0x10);
    const uint8_t* pQ = *(const uint8_t* const*)(pL + 0x18);
    const int32_t idx = *(const int32_t*)(pObj + 0x1740);
    const int32_t bit = 1 << idx;
    const Unk_HudVec2* pStepP = (const Unk_HudVec2*)(pP + 0x24c);
    Unk_HudVec2 pos;
    pos.x = (((const Unk_HudVec2*)pP)->x + origin.x) + (float)idx * pStepP->x;
    pos.y = (((const Unk_HudVec2*)pP)->y + origin.y) + (float)idx * pStepP->y;
    float x1 = pos.x + *(const float*)(pP + 0x120);
    float k = *(const float*)(pObj + 0x24c8) * 38.0f + 13.0f;
    const float pP118 = *(const float*)(pP + 0x118);
    const float pP2f8 = *(const float*)(pP + 0x2f8);
    const float c = Hinv_Min(Hinv_Max(*(const float*)(pObj + 0x24cc), 0.0f), 1.0f);
    float ang = c * 1.5707964f + (1.0f - c) * -0.5235988f;
    ang = Hinv_Min(Hinv_Max(ang, -0.5235988f), 1.5707964f);
    const float s = sinf(ang);

    const Unk_Vec4f colBase = {{1.0f, 1.0f, 1.0f, alpha}};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd6a0
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_Vec4f col = colBase;
    Unk_HudQuad quad;
    if (sub_0af9d10(&state, (void*)(pP + 0x3a0), NULL)) {
        sub_0af8210(&quad, (const Unk_HudRect*)(pP + 0x3b0), &origin, &col, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    k = pP118 * k;
    if (sub_0af9d10(&state, (void*)(pP + 8), NULL)) {
        const Unk_Vec4f c2 = Hinv_Prod4(col, *(const Unk_Vec4f*)(pP + 0x38));
        const Unk_HudVec2* p0 = (const Unk_HudVec2*)(pP + 0x20);
        Unk_HudVec2 p1;
        p1.x = p0->x + ((const Unk_HudVec2*)(pP + 0x18))->x;
        p1.y = p0->y + ((const Unk_HudVec2*)(pP + 0x18))->y;
        sub_0af8000(&quad, p0, &p1, &c2, &c2, (const Unk_HudVec2*)(pP + 0x28), (const Unk_HudVec2*)(pP + 0x30),
                    &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    const float kx = k * 0.015625f;
    if (((int32_t)*(const int8_t*)(pObj + 0x24d0) & bit) == 0) {
        const Unk_Vec4f dim = {{0.7f, 0.7f, 0.7f, 0.7f}};   // rodata 0x10fd6b0
        col = Hinv_Prod4(col, dim);
    }
    x1 = kx + x1;

    const float* pT = (const float*)(pObj + 0x17f4 + (int64_t)idx * 4);
    if (sub_0af9d10(&state, (void*)(pP + 0x48), NULL)) {
        Hinv_DrawLerpRect(&state, pP + 0x58, pP + 0x78, *pT, pos, col, white);
        sub_0af9ab0(&state, false);
    }
    const float x2 = x1 - pP2f8;
    const float f = 0.5f * *pT + 0.5f;
    const Unk_Vec4f colF = {{f, f, f, 1.0f}};
    Hinv_DrawFillBar(&state, pP, 0x98, pObj, *pT, pos, col, x1, x2, colF);
    Hinv_DrawFillBar(&state, pP, 0xe8, pObj, *pT, pos, col, x1, x2, colF);
    if (((int32_t)*(const int8_t*)(pObj + 0x24d0) & bit) != 0 && sub_0af9d10(&state, (void*)(pP + 0x138), NULL)) {
        Hinv_DrawLerpRect(&state, pP + 0x148, pP + 0x168, *pT, pos, col, colF);
        sub_0af9ab0(&state, false);
    }
    col = colBase;

    // The byte obj +0x17a4[idx] when idx is below the entry count P +0x2fc.
    bool sel = false;
    for (uint32_t i = 0; i < *(const uint32_t*)(pP + 0x2fc); ++i) {
        if (i == (uint32_t)idx)
            sel = *(pObj + 0x17a4 + (uint32_t)idx) != 0;
    }

    // Nine-slice cells of Q, one row per record of LookupPointer(0x8bd8c48).
    if (sub_0af9d10(&state, (void*)pQ, NULL)) {
        for (uint32_t j = 0; j < *pTabs; ++j) {
            const uint32_t id = *(const uint32_t*)(*(const uint8_t* const*)(pTabs + 2) + (uint64_t)j * 8);
            const uint32_t n = id == 0xad62aa44 ? 1 : 3;
            const uint32_t first = 3 - n;   // n ^ 3 in the image
            const float fj = (float)j;
            for (uint32_t i = 0; i < n; ++i) {
                Unk_NdHudLerp40 cell;
                if (i == 0) {
                    const float t = *(const float*)(pObj + 0x2188 + (uint64_t)j * 4);
                    if (*(const int8_t*)(pObj + 0x17b4 + j) >= 4)
                        cell = sub_0af7bd0((const Unk_NdHudLerp40*)(pQ + 0x10), (const Unk_NdHudLerp40*)(pQ + 0x90), t);
                    else
                        cell = sub_0af7bd0((const Unk_NdHudLerp40*)(pQ + 0x50), (const Unk_NdHudLerp40*)(pQ + 0xd0), t);
                } else {
                    cell = *(const Unk_NdHudLerp40*)(pQ + 0x10);
                }
                const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pQ + 0x248);
                const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pQ + 0x240);
                Unk_HudVec2 p;
                p.x = (pBase->x + origin.x) + (float)(first + i) * pStep->x;
                p.y = (pBase->y + origin.y) + fj * pStep->y;
                const Unk_Vec4f cc = colBase;
                sub_0afa380(&state, (const Unk_HudSliceRect*)&cell, &p, &cc);
            }
        }
        sub_0af9ab0(&state, false);
    }

    // Recomputed twice in the image [V 0x62aca1..0x62acca].
    pos.x = ((const Unk_HudVec2*)pP)->x + origin.x;
    pos.y = ((const Unk_HudVec2*)pP)->y + origin.y;
    pos.x = ((const Unk_HudVec2*)pP)->x + origin.x;
    pos.y = ((const Unk_HudVec2*)pP)->y + origin.y;
    const Unk_6274b0Sheet* pSheetA = (const Unk_6274b0Sheet*)LookupPointer(0xc24a083e);
    if (sub_0af9d10(&state, (void*)pSheetA, NULL)) {
        const uint32_t rows = pSheetA->m_rows;
        const uint32_t cols = pSheetA->m_cols;
        const float ph = sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.2831855f *
                              *(const float*)(pP + 0x248));
        const Unk_NdHudLerp20 pulse = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x208),
                                                  (const Unk_NdHudLerp20*)(pP + 0x228), ph * 0.5f + 0.5f);
        if (*pListB > 0) {
            const float g = s * -0.57735026f + 1.0f;
            const Unk_Vec4f colG = {{g, g, g, 1.0f}};
            const float invW = 1.0f / (float)(uint64_t)cols;
            const float invH = 1.0f / (float)(uint64_t)rows;
            for (int64_t i = 0; i < *pListB; ++i) {
                if ((((int32_t)*(const int8_t*)(pObj + 0x24d0) >> (int32_t)i) & 1) != 0) {
                    const uint8_t* pEnt = *(const uint8_t* const*)(pListB + 2);
                    uint32_t cell = *(const uint32_t*)(pEnt + i * 0x30 + 0x18);
                    if (*(const int32_t*)(pEnt + i * 0x30 + 0x20) == 2) {
                        switch (*(const int32_t*)(pObj + 0x24c4)) {
                        case 0x226d348e: cell = 7; break;
                        case 0x37ed08bb: cell = 0xb; break;
                        case 0x4419ee1d: cell = 0xe; break;
                        case (int32_t)0x8cf13d78: cell = 8; break;
                        case (int32_t)0xed1ca185: cell = 0xa; break;
                        default: break;
                        }
                    }
                    Unk_HudVec2 cuv0;
                    cuv0.x = invW * (float)(int32_t)(cell % pSheetA->m_cols);
                    cuv0.y = invH * (float)(int32_t)(cell / pSheetA->m_cols);
                    Unk_HudVec2 cuv1;
                    cuv1.x = invW + cuv0.x;
                    cuv1.y = invH + cuv0.y;
                    const Unk_NdHudLerp20 r = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x1e8), &pulse,
                                                          *(const float*)(pObj + 0x17f4 + i * 4));
                    const Unk_Vec4f c0 = colBase;
                    const Unk_Vec4f c1 = colBase;
                    Unk_Vec4f c2;
                    if ((uint64_t)i == *(const uint32_t*)(pObj + 0x1184))
                        c2 = colG;
                    else if ((uint64_t)(uint32_t)idx == (uint64_t)i)
                        c2 = colF;
                    else
                        c2 = white;
                    sub_0af8320(&quad, (const Unk_HudColorRect*)&r, &pos, &c1, &cuv0, &cuv1, &c2);
                    sub_0af9970(&state, &quad, 1.0f);
                    const Unk_NdHudTextBox box = sub_0af7a70((const Unk_NdHudTextBox*)(pP + 0x188),
                                                             (const Unk_NdHudTextBox*)(pP + 0x1b8),
                                                             *(const float*)(pObj + 0x17f4 + i * 4));
                    if (*(const int8_t*)(pObj + 0x178c + i) >= 0)
                        sub_0af5c70(&box, &pos, alpha, "%d", (int32_t)*(const int8_t*)(pObj + 0x178c + i));
                    if ((uint64_t)(uint32_t)idx == (uint64_t)i) {
                        Unk_HudVec2 p0;
                        p0.x = origin.x + ((const Unk_HudVec2*)(pP + 0x2ec))->x;
                        p0.y = origin.y + ((const Unk_HudVec2*)(pP + 0x2ec))->y;
                        Unk_HudVec2 p1;
                        p1.x = p0.x + ((const Unk_HudVec2*)(pP + 0x2e4))->x;
                        p1.y = p0.y + ((const Unk_HudVec2*)(pP + 0x2e4))->y;
                        sub_0af8000(&quad, &p0, &p1, &c0, &c0, &cuv0, &cuv1, &white);
                        sub_0af9970(&state, &quad, 1.0f);
                        const uint8_t* pSel = pEnt + (uint64_t)(uint32_t)idx * 0x30;
                        const char* s1 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pSel + 0x10));
                        sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x254), &origin, alpha, s1, s1);
                        const char* s2 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pSel + 0x14));
                        sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x284), &origin, alpha, s2, s2);
                        if (sel) {
                            const char* s3 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pP + 0x2f4));
                            sub_0af5c70((const Unk_NdHudTextBox*)(pP + 0x2b4), &origin, alpha, s3, s3);
                        }
                    }
                }
                pos.x = pStepP->x + pos.x;
                pos.y = pStepP->y + pos.y;
            }
        }
        sub_0af9ab0(&state, false);
    }

    pos.x = ((const Unk_HudVec2*)pP)->x + origin.x;
    pos.y = ((const Unk_HudVec2*)pP)->y + origin.y;
    if (sub_0af9d10(&state, (void*)(pP + 0x320), NULL)) {
        for (uint32_t i = 0; i < *(const uint32_t*)(pP + 0x2fc); ++i) {
            if (*(const int8_t*)(pObj + 0x17a4 + i) > 0)
                Hinv_DrawLerpRect(&state, pP + 0x330, pP + 0x350, *(const float*)(pObj + 0x17f4 + (uint64_t)i * 4),
                                  pos, colBase, white);
            pos.x = pStepP->x + pos.x;
            pos.y = pStepP->y + pos.y;
        }
        sub_0af9ab0(&state, false);
    }

    // Level rows.  Each pip has four quarters: obj +0x17b4[j] / 4 full pips, then a partial one
    // (quarter masks 1 / 3 / 7 for a remainder of 1 / 2 / 3).
    const Unk_HudVec2* pBaseQ = (const Unk_HudVec2*)(pQ + 0x248);
    const Unk_HudVec2* pStepQ = (const Unk_HudVec2*)(pQ + 0x240);
    pos.x = pBaseQ->x + origin.x;
    pos.y = pBaseQ->y + origin.y;
    const Unk_6274b0Sheet* pSheetB = (const Unk_6274b0Sheet*)LookupPointer(0x68cd459);
    uint32_t j = 0;
    if (sub_0af9d10(&state, (void*)((const uint8_t*)pSheetB + 0x1c), NULL)) {
        Unk_HudVec2 base;
        base.x = origin.x + pBaseQ->x;
        base.y = origin.y + pBaseQ->y;
        for (j = 0; j < (uint32_t)(int32_t)*(const int8_t*)(pObj + 0x24d2); ++j) {
            const int32_t lvl = *(const int8_t*)(pObj + 0x17b4 + j);
            const float fj = (float)j;
            const int32_t full = lvl / 4;
            bool hasPart = true;
            uint8_t part = 0;
            switch (lvl % 4) {
            case 1: part = 1; break;
            case 2: part = 3; break;
            case 3: part = 7; break;
            default: hasPart = false; break;
            }
            for (uint32_t i = 0; i < 3; ++i) {
                const float t = *(const float*)(pObj + 0x2188 + (uint64_t)j * 4);
                const Unk_NdHudRect4 rr = sub_0af7b00((const Unk_NdHudRect4*)(pQ + 0x210),
                                                      (const Unk_NdHudRect4*)(pQ + (i == 0 ? 0x1f0 : 0x200)), t);
                const Unk_Vec4f lc = Hinv_LevelColor(pQ, *(const float*)(pObj + 0x2188 + (uint64_t)j * 4), alpha);
                Unk_HudVec2 p;   // rr is (size, offset)
                p.x = ((float)i * pStepQ->x + base.x) + rr.m_w;
                p.y = (fj * pStepQ->y + base.y) + rr.m_h;
                uint8_t mask;
                if (i < (uint32_t)full)
                    mask = 0xf;
                else if (hasPart && (uint32_t)full == i)
                    mask = part;
                else
                    continue;
                sub_0626e30(&state, pSheetB, mask, 0, (const Unk_HudVec2*)&rr, &p, &lc, 0.0f);
            }
        }
        if (*(pObj + 0x24f6) != 0) {
            const float t = *(const float*)(pObj + 0x2188 + (uint64_t)j * 4);
            const Unk_NdHudRect4 rr = sub_0af7b00((const Unk_NdHudRect4*)(pQ + 0x210),
                                                  (const Unk_NdHudRect4*)(pQ + 0x1f0), t);
            const Unk_Vec4f lc = Hinv_LevelColor(pQ, *(const float*)(pObj + 0x2188 + (uint64_t)j * 4), alpha);
            Unk_HudVec2 p;
            p.x = (2.0f * pStepQ->x + base.x) + rr.m_w;
            p.y = ((float)j * pStepQ->y + base.y) + rr.m_h;
            sub_0626e30(&state, pSheetB, 0xf, 0, (const Unk_HudVec2*)&rr, &p, &lc, 0.0f);
        }
        sub_0af9ab0(&state, false);
    }

    // The same pips as single cells of the sheet: the cell is +0x18 of sub_0459fc0's 0x58-byte record
    // obj +0x17ac[j] (6 for the extra pip).  sub_06274b0 is inlined here.
    // UNRESOLVED: its a3 / a4 / f arguments are not read, so the inlined code does not show them.
    j = 0;
    if (sub_0af9d10(&state, (void*)pSheetB, NULL)) {
        Unk_HudVec2 base;
        base.x = origin.x + pBaseQ->x;
        base.y = origin.y + pBaseQ->y;
        for (j = 0; j < (uint32_t)(int32_t)*(const int8_t*)(pObj + 0x24d2); ++j) {
            const uint8_t* pRec = *(const uint8_t* const*)(pListA + 8) +
                                  (int64_t)*(const int8_t*)(pObj + 0x17ac + j) * 0x58;
            const int32_t lvl = *(const int8_t*)(pObj + 0x17b4 + j);
            const float fj = (float)j;
            const int32_t full = lvl / 4;
            const int32_t rem = lvl % 4;
            for (uint32_t i = 0; i < 3; ++i) {
                const float t = *(const float*)(pObj + 0x2188 + (uint64_t)j * 4);
                const Unk_NdHudRect4 rr = sub_0af7b00((const Unk_NdHudRect4*)(pQ + 0x210),
                                                      (const Unk_NdHudRect4*)(pQ + (i == 0 ? 0x1f0 : 0x200)), t);
                Unk_HudVec2 p;
                p.x = rr.m_w + ((float)i * pStepQ->x + base.x);
                p.y = rr.m_h + (fj * pStepQ->y + base.y);
                if (i < (uint32_t)full || ((uint32_t)(rem - 1) < 3 && (uint32_t)full == i)) {
                    const Unk_Vec4f lc = Hinv_LevelColor(pQ, *(const float*)(pObj + 0x2188 + (uint64_t)j * 4), alpha);
                    sub_06274b0(&state, pSheetB, *(const uint32_t*)(pRec + 0x18), false, false,
                                (const Unk_HudVec2*)&rr, &p, &lc, 0.0f);
                }
            }
        }
        if (*(pObj + 0x24f6) != 0) {
            const float t = *(const float*)(pObj + 0x2188 + (uint64_t)j * 4);
            const Unk_NdHudRect4 rr = sub_0af7b00((const Unk_NdHudRect4*)(pQ + 0x210),
                                                  (const Unk_NdHudRect4*)(pQ + 0x1f0), t);
            const Unk_Vec4f lc = Hinv_LevelColor(pQ, *(const float*)(pObj + 0x2188 + (uint64_t)j * 4), alpha);
            Unk_HudVec2 p;
            p.x = rr.m_w + (2.0f * pStepQ->x + base.x);
            p.y = rr.m_h + ((float)j * pStepQ->y + base.y);
            sub_06274b0(&state, pSheetB, 6, false, false, (const Unk_HudVec2*)&rr, &p, &lc, 0.0f);
        }
        sub_0af9ab0(&state, false);
    }

    // Row bars: rect Q +0x280 per row, tinted Q +0x2a0 (level > 3) or Q +0x2b0, alpha * obj +0x2188[j].
    if (sub_0af9d10(&state, (void*)(pQ + 0x270), NULL)) {
        const Unk_HudRect* pR = (const Unk_HudRect*)(pQ + 0x280);
        const float h = pR->m_h;
        const Unk_HudVec2 ruv0 = pR->m_uv0;
        const Unk_HudVec2 ruv1 = pR->m_uv1;
        if (*(pObj + 0x24d2) != 0) {
            const float yb = pR->m_y + origin.y + pBaseQ->y;
            const float x0 = ((pR->m_x + origin.x) + pBaseQ->x) + 0.0f;
            const float xe = pR->m_w + x0;
            for (uint32_t r = 0; r < (uint32_t)(int32_t)*(const int8_t*)(pObj + 0x24d2); ++r) {
                const float y0 = (float)r * pStepQ->y + yb;
                const Unk_HudVec2 p0 = {x0, y0};
                Unk_Vec4f cr = {{1.0f, 1.0f, 1.0f, alpha * *(const float*)(pObj + 0x2188 + (uint64_t)r * 4)}};
                const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pQ + (*(const int8_t*)(pObj + 0x17b4 + r) > 3 ? 0x2a0 : 0x2b0));
                cr = Hinv_Prod4(cr, *pTint);
                const Unk_HudVec2 p1 = {xe, y0 + h};
                sub_0af8000(&quad, &p0, &p1, &cr, &cr, &ruv0, &ruv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
        }
        sub_0af9ab0(&state, false);
    }

    // Row labels: text +4 of each LookupPointer(0x8bd8c48) record, box lerped like the cells; the
    // last label's box is widened by twice Q +0x240.
    for (uint32_t i = 0; i < *pTabs; ++i) {
        const float t = *(const float*)(pObj + 0x2188 + (uint64_t)i * 4);
        Unk_NdHudTextBox box;
        if (*(const int8_t*)(pObj + 0x17b4 + i) >= 4)
            box = sub_0af7a70((const Unk_NdHudTextBox*)(pQ + 0x130), (const Unk_NdHudTextBox*)(pQ + 0x160), t);
        else
            box = sub_0af7a70((const Unk_NdHudTextBox*)(pQ + 0x190), (const Unk_NdHudTextBox*)(pQ + 0x1c0), t);
        if (i == *pTabs - 1)
            box.m_w = (pStepQ->x + pStepQ->x) + box.m_w;
        const uint32_t id = *(const uint32_t*)(*(const uint8_t* const*)(pTabs + 2) + (uint64_t)i * 8 + 4);
        const char* sl = sub_0be50f0(&g_1a89460, id);
        sub_0af5c70(&box, &pos, alpha, sl, sl);
        pos.x = 0.0f + pos.x;
        pos.y = pStepQ->y + pos.y;
    }

    if (sub_0af9d10(&state, (void*)(pP + 0x370), NULL)) {
        pos.x = ((const Unk_HudVec2*)pP)->x + origin.x;
        pos.y = ((const Unk_HudVec2*)pP)->y + origin.y;
        const Unk_HudColorRect* pR = (const Unk_HudColorRect*)(pP + 0x380);
        Unk_HudVec2 p0;
        p0.x = pos.x + pR->m_x;
        p0.y = pos.y + pR->m_y;
        Unk_HudVec2 p1;
        p1.x = pR->m_w + p0.x;
        p1.y = pR->m_h + p0.y;
        const Unk_Vec4f cr = {{pR->m_color.m[0], pR->m_color.m[1], pR->m_color.m[2], pR->m_color.m[3] * alpha}};
        sub_0af8000(&quad, &p0, &p1, &cr, &cr, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
}

// ---- render-66: helpers of 0x62c2d0 ----
// Component-wise product (vmulps).
static inline void Hinv_Mul4(Unk_Vec4f* pOut, const Unk_Vec4f* pA, const Unk_Vec4f* pB)
{
    for (int i = 0; i < 4; ++i)
        pOut->m[i] = pA->m[i] * pB->m[i];
}
// Vector views of the stack copy of 0x62c2d0's layout block.
#define HINV_V2(p, off) ((const Unk_HudVec2*)((p) + (off)))
#define HINV_V4(p, off) ((const Unk_Vec4f*)((p) + (off)))
#define HINV_BOX(p, off) ((const Unk_NdHudTextBox*)((p) + (off)))
#define HINV_L20(p, off) ((const Unk_NdHudLerp20*)((p) + (off)))
// Colour-rect quad with UVs (0, 0) .. (1, 1) and a white second colour, pushed with weight 1.
static inline void Hinv_DrawColorRect(Unk_HudQuadState* pState, const void* pRect, const Unk_HudVec2* pOff,
                                      const Unk_Vec4f* pCol)
{
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd6e0
    Unk_HudQuad quad;
    sub_0af8320(&quad, (const Unk_HudColorRect*)pRect, pOff, pCol, &uv0, &uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}
static inline void Hinv_DrawRect(Unk_HudQuadState* pState, const void* pRect, const Unk_HudVec2* pOff,
                                 const Unk_Vec4f* pCol)
{
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd6e0
    Unk_HudQuad quad;
    sub_0af8100(&quad, (const Unk_HudRect*)pRect, pOff, pCol, &white);
    sub_0af9970(pState, &quad, 1.0f);
}

// @func 0x0062c2d0
// Page 0xeab3b071 (called by vf_18 instead of the frame drawer; a0 is not read).  B is a 0xa48-byte
// stack copy of LookupPointerInModule(0x9353ed16, 0x863652c5) +0x5e8 -> +0xe90; offsets below are
// into B.  colA = (1, 1, 1, alpha * HUD alpha table entry); texts use the raw alpha.  o1 / o2 / o3 =
// B +0 plus B +0x110 / +0x280 / +0x864.
//  * Frame (B +8, rect B +0x18, colour B +0x38) and five panels (B +0xdc); title B +0x78, the
//    0x975fecf string with obj +0x24d3, "%d|PARTS|" with obj +0x24d8 and caption 0x79d5a272.
//  * A row of the B +0x158 records (0x40 bytes at B +0x160) centred by half their widths (+0x3c).
//    A record whose id is in obj +0x21a8 / +0x2328 (0x30-byte records) is lit (sel = the
//    obj +0x1758-th such, counted from 1, its inventory record pSelRec); lit icons are scaled by
//    lerp(B +0x1a0..+0x1a8) and rotated by +0x38 degrees, the others drawn as B +0x260.
//  * Selected record: name, the nine-slice B +0x780 at slot obj +0x1760, and its 11 categories
//    (sub_06c2540; without it the two counts obj +0x24f1 / +0x24f0): a cursor (B +0x810) and pips.
//  * Categories / recipe rows (LookupPointer(0x770c7ede) names): "%s - %d/%d", tools and parts
//    requirements against obj +0x24d3 / +0x24d8; without sub_06c2540 the two sub_045b4a0 recipes
//    0x6d3f69a5 / 0x656d9371.
//  * Item picture: LookupPointer(0xc72f0b69) map entry of the selected id, a g_16e6300 texture.
// "%s - %d/%d" passes have + 1 and the count; the row-name call passes the name as the format.
void sub_062c2d0(void* a0, void* pBatch, float alpha)
{
    (void)a0;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    uint8_t B[0xa48];
    memcpy(B, *(const uint8_t* const*)((const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5) + 0x5e8) + 0xe90,
           0xa48);
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const Unk_Vec4f colA = {{1.0f, 1.0f, 1.0f,
                             alpha * (&g_1526220)[*(const uint32_t*)((const uint8_t*)g_15ffd00 + 0x508)]}};
    const Unk_HudVec2* pB0 = HINV_V2(B, 0);
    Unk_HudVec2 o1, o2, o3;
    o1.x = pB0->x + HINV_V2(B, 0x110)->x;
    o1.y = pB0->y + HINV_V2(B, 0x110)->y;
    o2.x = pB0->x + HINV_V2(B, 0x280)->x;
    o2.y = pB0->y + HINV_V2(B, 0x280)->y;
    o3.x = pB0->x + HINV_V2(B, 0x864)->x;
    o3.y = pB0->y + HINV_V2(B, 0x864)->y;

    if (sub_0af9d10(&state, B + 8, NULL)) {
        Unk_Vec4f col;
        Hinv_Mul4(&col, &colA, HINV_V4(B, 0x38));
        Hinv_DrawRect(&state, B + 0x18, pB0, &col);
        sub_0af9ab0(&state, false);
    }
    if (sub_0af9d10(&state, B + 0xdc, NULL)) {
        Hinv_DrawRect(&state, B + 0xec, pB0, &colA);
        Hinv_DrawRect(&state, B + 0x138, &o1, &colA);
        Hinv_DrawRect(&state, B + 0x118, &o1, &colA);
        Hinv_DrawRect(&state, B + 0x2b8, &o2, &colA);
        Hinv_DrawRect(&state, B + 0x89c, &o3, &colA);
        sub_0af9ab0(&state, false);
    }
    {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(B + 0x78));
        sub_0af5c70(HINV_BOX(B, 0x48), pB0, alpha, s, s);
        char buf[0x100];
        sub_0be5380(&g_1a89460, buf, 0x100, 0x975fecf, *(const int8_t*)(pObj + 0x24d3), 5);
        sub_0af5c70(HINV_BOX(B, 0x7c), pB0, alpha, buf);
        sub_0af5c70(HINV_BOX(B, 0xac), pB0, alpha, "%d|PARTS|", *(const int32_t*)(pObj + 0x24d8));
        Unk_HudVec2 pos;
        pos.x = pB0->x + 0.0f;    // rodata 0x10fd6f0 (0, 30)
        pos.y = pB0->y + 30.0f;
        const char* s2 = sub_0be50f0(&g_1a89460, 0x79d5a272);
        sub_0af5c70(HINV_BOX(B, 0xa14), &pos, alpha, s2, s2);
    }

    // The record row: lit mask, selection and total width.
    const uint32_t n = *(const uint32_t*)(B + 0x158);
    const uint8_t* pRecs = *(const uint8_t* const*)(B + 0x160);
    uint32_t mask = 1;
    int32_t sel = 0;
    const uint8_t* pSelRec = NULL;
    float width = 0.0f;
    {
        const uint32_t countA = *(const uint32_t*)(pObj + 0x24a8);
        const uint32_t countB = *(const uint32_t*)(pObj + 0x24ac);
        uint32_t c = 1;
        for (uint64_t i = 0; i < n; ++i) {
            width = width + *(const float*)(pRecs + i * 0x40 + 0x3c);
            const uint32_t id = *(const uint32_t*)(pRecs + i * 0x40);
            for (uint32_t j = 0; j < countA; ++j) {
                const uint8_t* pInv = pObj + 0x21a8 + (uint64_t)j * 0x30;
                if (*(const uint32_t*)pInv == id) {
                    if (c == *(const uint32_t*)(pObj + 0x1758)) {
                        sel = (int32_t)i;
                        pSelRec = pInv;
                    }
                    mask |= 1u << (i & 31);
                    ++c;
                    break;
                }
            }
            for (uint32_t j = 0; j < countB; ++j) {
                const uint8_t* pInv = pObj + 0x2328 + (uint64_t)j * 0x30;
                if (*(const uint32_t*)pInv == id) {
                    if (c == *(const uint32_t*)(pObj + 0x1758)) {
                        sel = (int32_t)i;
                        pSelRec = pInv;
                    }
                    mask |= 1u << (i & 31);
                    ++c;
                    break;
                }
            }
        }
    }
    Unk_HudVec2 rowPos;
    rowPos.x = (width * -0.5f + o1.x) + *(const float*)(B + 0x168);
    rowPos.y = o1.y + *(const float*)(B + 0x16c);
    const int32_t timer = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
    float t1 = (float)(timer - *(const int32_t*)(pObj + 0x1764)) / 300.0f / *(const float*)(B + 0x860);
    t1 = Hinv_Min(Hinv_Max(t1, 0.0f), 1.0f);
    t1 = t1 + (1.0f - t1) * 0.0f;
    t1 = Hinv_Max(t1, 0.0f);
    if (n != 0) {
        float t2 = (float)(timer - *(const int32_t*)(pObj + 0x175c)) / 300.0f / *(const float*)(B + 0x24c);
        t2 = Hinv_Min(Hinv_Max(t2, 0.0f), 1.0f);
        t2 = t2 + (1.0f - t2) * 0.0f;
        t2 = Hinv_Min(Hinv_Max(t2, 0.0f), 1.0f);
        uint32_t i = 0;
        do {
            const uint8_t* pRec = *(const uint8_t* const*)(B + 0x160) + (uint64_t)i * 0x40;
            Unk_Vec4f colR = colA;
            float sc;
            if ((uint32_t)sel == i) {
                if (sub_0af9d10(&state, B + 0x1ac, NULL)) {
                    const Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(B, 0x1bc), HINV_L20(B, 0x1dc), t2);
                    Unk_HudVec2 p;
                    p.x = rowPos.x + 0.5f * *(const float*)(pRec + 0x18);
                    p.y = rowPos.y + 0.0f;
                    Hinv_DrawColorRect(&state, &r, &p, &colA);
                    sub_0af9ab0(&state, false);
                }
                if (sub_0af9d10(&state, B + 0x1fc, NULL)) {
                    const Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(B, 0x20c), HINV_L20(B, 0x22c), t2);
                    Unk_HudVec2 p;
                    p.x = rowPos.x + 0.5f * *(const float*)(pRec + 0x18);
                    p.y = rowPos.y + 0.0f;
                    Hinv_DrawColorRect(&state, &r, &p, &colA);
                    sub_0af9ab0(&state, false);
                }
                const Unk_Vec4f* pC0 = HINV_V4(B, 0x180);
                const Unk_Vec4f* pC1 = HINV_V4(B, 0x190);
                for (int c = 0; c < 4; ++c)
                    colR.m[c] = (pC0->m[c] + (pC1->m[c] - pC0->m[c]) * t2) * colR.m[c];
                sc = (1.0f - t2) * *(const float*)(B + 0x1a4) + t2 * *(const float*)(B + 0x1a8);
            } else {
                Hinv_Mul4(&colR, &colR, HINV_V4(B, 0x170));
                sc = *(const float*)(B + 0x1a0);
            }
            if ((mask >> (i & 31)) & 1) {
                if (sub_0af9d10(&state, (void*)(pRec + 8), NULL)) {
                    // Icon scaled by sc about its centre, rotated by +0x38 degrees.
                    Unk_HudRect rect = *(const Unk_HudRect*)(pRec + 0x18);
                    const float k = (1.0f - sc) * 0.5f;
                    rect.m_x = k * rect.m_w + rect.m_x;
                    rect.m_y = k * rect.m_h + rect.m_y;
                    rect.m_w = sc * rect.m_w;
                    rect.m_h = sc * rect.m_h;
                    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
                    Unk_HudQuad quad;
                    sub_0af8100(&quad, &rect, &rowPos, &colR, &white);
                    Unk_HudVec2 centre;
                    centre.x = (0.5f * rect.m_w + rect.m_x) + rowPos.x;
                    centre.y = (0.5f * rect.m_h + rect.m_y) + rowPos.y;
                    sub_0af8420(&quad, &centre, 6.2831855f * *(const float*)(pRec + 0x38) / 360.0f);
                    sub_0af9970(&state, &quad, 1.0f);
                    sub_0af9ab0(&state, false);
                }
            } else if (sub_0af9d10(&state, B + 0x250, NULL)) {
                // Placeholder B +0x260 centred on the record's rect, scaled by sc.
                Unk_HudColorRect cr = *(const Unk_HudColorRect*)(B + 0x260);
                const Unk_HudRect* pR = (const Unk_HudRect*)(pRec + 0x18);
                const float k = (1.0f - sc) * 0.5f;
                const float bx = sc * pR->m_w * 0.5f + (k * pR->m_w + pR->m_x);
                const float by = sc * pR->m_h * 0.5f + (k * pR->m_h + pR->m_y);
                cr.m_w = sc * cr.m_w;
                cr.m_h = sc * cr.m_h;
                cr.m_x = bx - cr.m_w * 0.5f;
                cr.m_y = by - cr.m_h * 0.5f;
                Hinv_DrawColorRect(&state, &cr, &rowPos, &colR);
                sub_0af9ab0(&state, false);
            }
            rowPos.x = rowPos.x + *(const float*)(pRec + 0x3c);
            rowPos.y = 0.0f + rowPos.y;
            ++i;
        } while (i < *(const uint32_t*)(B + 0x158));
    }

    // Selected record.
    const float tA = Hinv_Min(t1, 1.0f);
    const uint8_t* pSel = pRecs + (int64_t)sel * 0x40;
    {
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pSel + 4));
        sub_0af5c70(HINV_BOX(B, 0x288), &o2, alpha, s, s);
    }
    Unk_HudVec2 base;
    base.x = o2.x + HINV_V2(B, 0x2f8)->x;
    base.y = o2.y + HINV_V2(B, 0x2f8)->y;
    const Unk_HudVec2* pStep = HINV_V2(B, 0x300);
    const Unk_HudVec2* pPip = HINV_V2(B, 0x328);
    if (sub_0af9d10(&state, B + 0x780, NULL)) {
        const Unk_NdHudLerp40 r = sub_0af7bd0((const Unk_NdHudLerp40*)(B + 0x790), (const Unk_NdHudLerp40*)(B + 0x7d0), tA);
        const float f = (float)*(const int32_t*)(pObj + 0x1760);
        Unk_HudVec2 off;
        off.x = pStep->x * f + base.x;
        off.y = pStep->y * f + base.y;
        sub_0afa380(&state, (const Unk_HudSliceRect*)&r, &off, &colA);
        sub_0af9ab0(&state, false);
    }
    const uint8_t* pInfo = NULL;
    if (sel != 0)   // the index, not a pointer, is tested [V 0x62d0d7]
        pInfo = (const uint8_t*)sub_06c2540(*(const uint32_t*)pSel);

    // Cursor on the current category.
    if (*(const float*)(pObj + 0x24c8) > 0.0f && sub_0af9d10(&state, B + 0x810, NULL)) {
        const Unk_HudRect rr = sub_0af7b40((const Unk_HudRect*)(B + 0x820), (const Unk_HudRect*)(B + 0x840),
                                           *(const float*)(pObj + 0x24c8));
        int32_t idx = *(const int32_t*)(pObj + 0x1760);
        int8_t have = 0;
        if (pInfo == NULL) {
            have = *(const int8_t*)(pObj + (idx == 0 ? 0x24f1 : 0x24f0));
        } else {
            int32_t pos = 0;
            for (int k = 0; k < 11; ++k) {
                if (*(const int32_t*)(pInfo + k * 0x10) <= 0)
                    continue;
                if (pos == idx) {
                    // pSelRec is not tested for NULL here (as in the image).
                    have = *(const int8_t*)(pSelRec + 8 + k);
                    break;
                }
                ++pos;
            }
        }
        const float f = (float)idx;
        const float h = (float)have;
        Unk_HudVec2 off;
        off.x = (base.x + f * pStep->x) + h * pPip->x;
        off.y = (base.y + f * pStep->y) + h * pPip->y;
        Hinv_DrawRect(&state, &rr, &off, &colA);
        sub_0af9ab0(&state, false);
    }

    // Pips of the categories.
    if (sub_0af9d10(&state, B + 0x308, NULL)) {
        Unk_NdHudLerp20 rr;
        if (pInfo != NULL) {
            uint32_t pos = 0;
            for (int k = 0; k < 11; ++k) {
                if (*(const int32_t*)(pInfo + k * 0x10) <= 0)
                    continue;
                if (pos == *(const uint32_t*)(pObj + 0x1760))
                    rr = sub_0af7cb0(HINV_L20(B, 0x4d0), HINV_L20(B, 0x640), tA);
                else
                    rr = *HINV_L20(B, 0x360);
                const int32_t nb = *(const int8_t*)(pSelRec + 8 + k);
                if (nb != 0) {
                    Unk_HudVec2 b3;
                    b3.x = (float)pos * pStep->x + base.x;
                    b3.y = (float)pos * pStep->y + base.y;
                    for (uint32_t m = 0; m < (uint32_t)nb; ++m) {
                        Unk_HudVec2 off;
                        off.x = (float)m * pPip->x + b3.x;
                        off.y = (float)m * pPip->y + b3.y;
                        Hinv_DrawColorRect(&state, &rr, &off, &colA);
                    }
                }
                ++pos;
            }
        } else {
            if (*(const int32_t*)(pObj + 0x1760) != 0)
                rr = *HINV_L20(B, 0x360);
            else
                rr = sub_0af7cb0(HINV_L20(B, 0x4d0), HINV_L20(B, 0x640), tA);
            const uint32_t n1 = *(pObj + 0x24f1);
            if (n1 != 0) {
                Unk_HudVec2 b3;
                b3.x = pStep->x * 0.0f + base.x;
                b3.y = pStep->y * 0.0f + base.y;
                for (uint32_t m = 0; m != n1; ++m) {
                    Unk_HudVec2 off;
                    off.x = (float)m * pPip->x + b3.x;
                    off.y = (float)m * pPip->y + b3.y;
                    Hinv_DrawColorRect(&state, &rr, &off, &colA);
                }
            }
            if (*(const int32_t*)(pObj + 0x1760) == 1)
                rr = sub_0af7cb0(HINV_L20(B, 0x4d0), HINV_L20(B, 0x640), tA);
            else
                rr = *HINV_L20(B, 0x360);
            const uint32_t n0 = *(pObj + 0x24f0);
            if (n0 != 0) {
                Unk_HudVec2 b3;
                b3.x = pStep->x + base.x;
                b3.y = pStep->y + base.y;
                for (uint32_t m = 0; m != n0; ++m) {
                    Unk_HudVec2 off;
                    off.x = (float)m * pPip->x + b3.x;
                    off.y = (float)m * pPip->y + b3.y;
                    Hinv_DrawColorRect(&state, &rr, &off, &colA);
                }
            }
        }
        sub_0af9ab0(&state, false);
    }

    // Category rows.
    const uint8_t* pNames = (const uint8_t*)LookupPointer(0x770c7ede);
    if (pNames == NULL)
        return;
    if (sub_0af9d10(&state, B + 0x318, NULL)) {
        const int32_t partsHave = *(const int32_t*)(pObj + 0x24d8);
        const int32_t toolsHave = *(const int8_t*)(pObj + 0x24d3);
        if (pInfo != NULL) {
            uint32_t row = 0;
            for (uint64_t k = 0; k < 11; ++k) {
                const uint8_t* pEntry = pInfo + k * 0x10;
                const int32_t cnt = *(const int32_t*)pEntry;
                if (cnt <= 0)
                    continue;
                const int32_t have = *(const int8_t*)(pSelRec + 8 + k);
                const uint8_t* pSub = NULL;
                bool okParts = false;
                bool okTools = false;
                bool valid = false;
                if (have < cnt) {
                    pSub = *(const uint8_t* const*)(pEntry + 8) + (int64_t)have * 0x20;
                    if (pSub != NULL) {
                        okParts = *(const int32_t*)(pObj + 0x24d8) >= *(const int32_t*)pSub;
                        okTools = *(const int8_t*)(pObj + 0x24d3) >= *(const int32_t*)(pSub + 0x1c);
                        valid = true;
                    }
                }
                const char* name = sub_0be50f0(&g_1a89460, *(const uint32_t*)(*(const uint8_t* const*)(pNames + 8) + k * 8));
                Unk_NdHudLerp20 bgCur, bg;
                Unk_NdHudTextBox nameBox, toolsBox, partsBox;
                bool cur = false;
                bool drawCounts;
                if (row == *(const uint32_t*)(pObj + 0x1760)) {
                    const bool both = okParts & okTools;
                    bgCur = both ? sub_0af7cb0(HINV_L20(B, 0x510), HINV_L20(B, 0x680), tA)
                                 : sub_0af7cb0(HINV_L20(B, 0x4f0), HINV_L20(B, 0x660), tA);
                    bg = sub_0af7cb0(HINV_L20(B, 0x530), HINV_L20(B, 0x6a0), tA);
                    nameBox = sub_0af7a70(HINV_BOX(B, 0x4a0), HINV_BOX(B, 0x610), tA);
                    toolsBox = okTools ? sub_0af7a70(HINV_BOX(B, 0x550), HINV_BOX(B, 0x6c0), tA)
                                       : sub_0af7a70(HINV_BOX(B, 0x580), HINV_BOX(B, 0x6f0), tA);
                    partsBox = okParts ? sub_0af7a70(HINV_BOX(B, 0x5b0), HINV_BOX(B, 0x720), tA)
                                       : sub_0af7a70(HINV_BOX(B, 0x5e0), HINV_BOX(B, 0x750), tA);
                    cur = have < cnt;
                    drawCounts = valid;
                    if (valid) {
                        sub_0af5c70(HINV_BOX(B, 0x86c), &o3, alpha, "%s - %d/%d", name, have + 1, cnt);
                        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pSub + 0x18));
                        sub_0af5c70(HINV_BOX(B, 0x8bc), &o3, alpha, s, s);
                        s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(B + 0x91c));
                        sub_0af5c70(HINV_BOX(B, 0x8ec), &o3, alpha, s, s);
                        sub_0af5c70(HINV_BOX(B, okTools ? 0x920 : 0x950), &o3, alpha, "%d|TOOLS|",
                                    *(const int32_t*)(pSub + 0x1c));
                        s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(B + 0x980));
                        sub_0af5c70(HINV_BOX(B, 0x984), &o3, alpha, s, s);
                        sub_0af5c70(HINV_BOX(B, okParts ? 0x9b4 : 0x9e4), &o3, alpha, "%d|PARTS|",
                                    *(const int32_t*)pSub);
                        if (both) {
                            s = sub_0be50f0(&g_1a89460, 0xde0772bb);
                            sub_0af5c70(HINV_BOX(B, 0xa14), pB0, alpha, s, s);
                        }
                    }
                } else {
                    bg = *HINV_L20(B, 0x3c0);
                    nameBox = *HINV_BOX(B, 0x330);
                    toolsBox = *HINV_BOX(B, okTools ? 0x3e0 : 0x410);
                    partsBox = *HINV_BOX(B, okParts ? 0x440 : 0x470);
                    drawCounts = valid;
                }
                Unk_HudVec2 pos;
                pos.x = (float)row * pStep->x + base.x;
                pos.y = (float)row * pStep->y + base.y;
                sub_0af5c70(&nameBox, &pos, alpha, name);
                if (drawCounts) {
                    sub_0af5c70(&toolsBox, &pos, alpha, "%d|TOOLS|", *(const int32_t*)(pSub + 0x1c));
                    sub_0af5c70(&partsBox, &pos, alpha, "%d|PARTS|", *(const int32_t*)pSub);
                }
                // Remaining pips of the category, the first one in bgCur on the current row.
                bool first = cur;
                for (uint32_t m = (uint32_t)have; m < *(const uint32_t*)pEntry; ++m) {
                    Unk_HudVec2 off;
                    off.x = (float)m * pPip->x + pos.x;
                    off.y = (float)m * pPip->y + pos.y;
                    Hinv_DrawColorRect(&state, first ? (const void*)&bgCur : (const void*)&bg, &off, &colA);
                    first = false;
                }
                ++row;
            }
        } else {
            uint32_t row = 0;
            for (int j = 0; j < 2; ++j) {
                uint32_t index;
                const uint8_t* pR = (const uint8_t*)sub_045b4a0(j == 0 ? 0x6d3f69a5 : 0x656d9371, &index);
                if (pR == NULL)
                    continue;
                const uint8_t done = *(pObj + (j == 0 ? 0x24f1 : 0x24f0));
                const char* name = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pR + 4));
                int32_t partsNeed = 0;
                int32_t toolsNeed = 0;
                if (done == 0) {
                    const uint8_t* pReq = *(const uint8_t* const*)(pR + 0x18);
                    partsNeed = *(const int32_t*)(pReq + 4);
                    toolsNeed = *(const int32_t*)(pReq + 8);
                }
                Unk_NdHudLerp20 bgCur, bg;
                Unk_NdHudTextBox nameBox, toolsBox, partsBox;
                bool useCur;
                if (row == *(const uint32_t*)(pObj + 0x1760)) {
                    const bool both = (toolsHave >= toolsNeed) & (partsHave >= partsNeed);
                    bgCur = both ? sub_0af7cb0(HINV_L20(B, 0x510), HINV_L20(B, 0x680), tA)
                                 : sub_0af7cb0(HINV_L20(B, 0x4f0), HINV_L20(B, 0x660), tA);
                    bg = sub_0af7cb0(HINV_L20(B, 0x530), HINV_L20(B, 0x6a0), tA);
                    nameBox = sub_0af7a70(HINV_BOX(B, 0x4a0), HINV_BOX(B, 0x610), tA);
                    toolsBox = toolsHave >= toolsNeed ? sub_0af7a70(HINV_BOX(B, 0x550), HINV_BOX(B, 0x6c0), tA)
                                                      : sub_0af7a70(HINV_BOX(B, 0x580), HINV_BOX(B, 0x6f0), tA);
                    partsBox = partsHave >= partsNeed ? sub_0af7a70(HINV_BOX(B, 0x5b0), HINV_BOX(B, 0x720), tA)
                                                      : sub_0af7a70(HINV_BOX(B, 0x5e0), HINV_BOX(B, 0x750), tA);
                    useCur = done == 0;
                    sub_0af5c70(HINV_BOX(B, 0x86c), &o3, alpha, name);
                    const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pR + 8));
                    sub_0af5c70(HINV_BOX(B, 0x8bc), &o3, alpha, s, s);
                    if (partsNeed > 0) {
                        s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(B + 0x91c));
                        sub_0af5c70(HINV_BOX(B, 0x8ec), &o3, alpha, s, s);
                        sub_0af5c70(HINV_BOX(B, toolsHave >= toolsNeed ? 0x920 : 0x950), &o3, alpha, "%d|TOOLS|",
                                    *(const int32_t*)(*(const uint8_t* const*)(pR + 0x18) + 8));
                        s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(B + 0x980));
                        sub_0af5c70(HINV_BOX(B, 0x984), &o3, alpha, s, s);
                        sub_0af5c70(HINV_BOX(B, partsHave >= partsNeed ? 0x9b4 : 0x9e4), &o3, alpha, "%d|PARTS|",
                                    *(const int32_t*)(*(const uint8_t* const*)(pR + 0x18) + 4));
                        if (both) {
                            s = sub_0be50f0(&g_1a89460, 0xedb2600e);
                            sub_0af5c70(HINV_BOX(B, 0xa14), pB0, alpha, s, s);
                        }
                    }
                } else {
                    bg = *HINV_L20(B, 0x3c0);
                    nameBox = *HINV_BOX(B, 0x330);
                    toolsBox = *HINV_BOX(B, toolsHave >= toolsNeed ? 0x3e0 : 0x410);
                    partsBox = *HINV_BOX(B, partsHave >= partsNeed ? 0x440 : 0x470);
                    useCur = false;
                }
                Unk_HudVec2 pos;
                pos.x = (float)row * pStep->x + base.x;
                pos.y = (float)row * pStep->y + base.y;
                sub_0af5c70(&nameBox, &pos, alpha, name);
                if (partsNeed > 0) {
                    sub_0af5c70(&partsBox, &pos, alpha, "%d|PARTS|", partsNeed);
                    sub_0af5c70(&toolsBox, &pos, alpha, "%d|TOOLS|", toolsNeed);
                }
                if (done == 0) {
                    Unk_HudVec2 off;
                    off.x = pPip->x * 0.0f + pos.x;
                    off.y = pPip->y * 0.0f + pos.y;
                    Hinv_DrawColorRect(&state, useCur ? (const void*)&bgCur : (const void*)&bg, &off, &colA);
                }
                ++row;
            }
        }
        sub_0af9ab0(&state, false);
    }

    // Picture of the selected record.
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(0xc72f0b69);
    if (pMap == NULL)
        return;
    const uint64_t v = sub_0bc4820(pMap, *(const uint32_t*)pSel);
    if (v == 0)
        return;
    Unk_TextureMap* pTex = g_16e6300.sub_0994640(*(const char* const*)v);
    if (pTex == NULL)
        return;
    void* pMat = sub_0af6920(sub_0af6800(B + 0x2d8));
    if (!sub_0af9ce0(&state, pMat, pTex, NULL))
        return;
    {
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8210(&quad, (const Unk_HudRect*)(B + 0x2e8), &o2, &colA, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
}
#undef HINV_V2
#undef HINV_V4
#undef HINV_BOX
#undef HINV_L20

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

// ---- render-66: helpers of 0x62eb40 ----
// Entry of the layout's list (+0xa8, next +0xd0) whose +8 is id, or NULL
// [V 0x638851..0x638874, 0x62fa60..0x62faa0]..
static inline const uint8_t* Hinv_FindEntry(const uint8_t* pLayout, uint32_t id)
{
    const uint8_t* pEntry = *(const uint8_t* const*)(pLayout + 0xa8);
    while (pEntry != NULL && *(const uint32_t*)(pEntry + 8) != id)
        pEntry = *(const uint8_t* const*)(pEntry + 0xd0);
    return pEntry;
}
#define HINV_V2(p, off) ((const Unk_HudVec2*)((p) + (off)))
#define HINV_V4(p, off) ((const Unk_Vec4f*)((p) + (off)))
#define HINV_BOX(p, off) ((const Unk_NdHudTextBox*)((p) + (off)))
#define HINV_L20(p, off) ((const Unk_NdHudLerp20*)((p) + (off)))
// Textured rect quad (sub_0af8210) with UVs (0, 0) .. (1, 1) and a white second colour, pushed with
// weight 1.
static inline void Hinv_DrawUvRect(Unk_HudQuadState* pState, const void* pRect, const Unk_HudVec2* pOff,
                                   const Unk_Vec4f* pCol)
{
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd750
    Unk_HudQuad quad;
    sub_0af8210(&quad, (const Unk_HudRect*)pRect, pOff, pCol, &uv0, &uv1, &white);
    sub_0af9970(pState, &quad, 1.0f);
}
// Timer fraction of 0x62eb40: (timer - start) / 300 / duration, clamped to 0..1 (the image keeps the
// lerp of t to t with weight 0 and the second clamp) [V 0x62ef93..0x62efe5].
static inline float Hinv_Fade(int32_t start, float duration)
{
    float t = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) - start) / 300.0f / duration;
    t = Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
    t = t + (1.0f - t) * 0.0f;
    return Hinv_Min(Hinv_Max(t, 0.0f), 1.0f);
}

// Cursor layer of 0x62eb40 with one quad per row (layers L +0xe30 / +0xe40): sprite, the column
// quad lerp(colLerp, +0x20, tA) and, while the current column is a record column, for each row k
// the quad lerp(rowLerp, +0x20, tB) on the current row, else rowLerp +0x40 [V 0x62f2b0..0x62f539,
// 0x62f53c..0x62f7a9, inlined twice].
static inline void Hinv_DrawCursorLayer(Unk_HudQuadState* pState, const uint8_t* pL, const uint8_t* pObj,
                                        uint32_t sprite, uint32_t colLerp, uint32_t rowLerp, uint32_t rows,
                                        float tA, float tB, const Unk_HudVec2* pColPos, const Unk_Vec4f* pColA)
{
    if (!sub_0af9d10(pState, (void*)(pL + sprite), NULL))
        return;
    Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(pL, colLerp), HINV_L20(pL, colLerp + 0x20), tA);
    Hinv_DrawColorRect(pState, &r, pColPos, pColA);
    if (*(const int32_t*)(pObj + 0x1770) < *(const int32_t*)(pObj + 0x258c)) {
        const Unk_HudVec2* pRow0 = HINV_V2(pL, 0x778);
        const Unk_HudVec2* pRowStep = HINV_V2(pL, 0x8c0);
        const Unk_HudVec2* pRowBase = HINV_V2(pL, 0x8c8);
        for (uint32_t k = 0; k < rows; ++k) {
            if (k == *(const uint32_t*)(pObj + 0x1778))
                r = sub_0af7cb0(HINV_L20(pL, rowLerp), HINV_L20(pL, rowLerp + 0x20), tB);
            else
                r = *HINV_L20(pL, rowLerp + 0x40);
            Unk_HudVec2 pos = *pRow0;
            if (k != 0) {
                const float f = (float)k;
                pos.x = (f * pRowStep->x + pRowBase->x) + pos.x;
                pos.y = (f * pRowStep->y + pRowBase->y) + pos.y;
            }
            Hinv_DrawColorRect(pState, &r, &pos, pColA);
        }
    }
    sub_0af9ab0(pState, false);
}

// @func 0x0062eb40
// Page 0xae4531e0 (called by Unk_14c8050::Draw; a0 is not read).  Drawn only when sub_0403a70 on
// the booster manager g_15dd368 is true and GetMeNetPlayerTracker(g_15d5d40, g_15ffd00 +0x508) is
// not NULL.  G = LookupPointer(0x9353ed16), entry layout G +0x28, L = G +0x5e8, obj = g_15ffd00
// +0x568, colA = (1, 1, 1, alpha).  tA / tB are fades over obj +0x1774 / +0x177c (duration
// L +0x5a0; 1 when the start is not positive).  Column c of the list is at c * L +0x5a4 + L +0x458;
// the current column is obj +0x1770, the current row obj +0x1778 (row r at L +0x778, offset by
// r * L +0x8c0 + L +0x8c8 when r is not 0).  Records are obj +0x24fc + c * 0x24 (id +0, counts
// +8, +0xc, +0x10, +0x14, +0x18, +0x1c, text base +0x20).
//  * Frame L +0x460 / +0x470, the column strip L +0x198 / +0x218 (L +0x5ec, +0x654, +0x664, +0x644).
//  * Four cursor layers L +0xe20 .. +0xe50 at the current column (lerps by tA) and, while the
//    current column is a record column, at the current row (lerps by tB; layers 2 and 3 for each
//    of the 1 or 2 rows, 2 when the record's +0x18 is positive).
//  * Each record column: the layout entry of its id (Hinv_FindEntry), its icon fitted into lerp
//    L +0x5ac / +0x5cc and its count +8 as "%d"; for the current column, a large icon in L +0x674,
//    its name (G +0x58 -> +0x168 list), captions and the count +0xc.
//  * Booster columns (obj +0x25b0 ids at obj +0x2590, after the record columns): the booster's icon
//    for its for-sale level, height scaled by the texture aspect, dimmed by 0.5 unless
//    sub_0403e50; for the current one, name, description (sub_04052b0) and the count sub_0404040
//    (colour L +0xe60 when it is at most obj +0x24f8, else L +0xe70).
//  * For the current record column, its row bar(s), pips (+0x14 / +0x18) and the level text
//    (sub_0be8750(+0x20, min(+0x14, +0x18 - 1), 1)); last, "0x401bebca" with obj +0x24f8.
void sub_062eb40(void* a0, void* pBatch, float alpha)
{
    (void)a0;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (!sub_0403a70(g_15dd368))
        return;
    const uint32_t player = *(const uint32_t*)((const uint8_t*)g_15ffd00 + 0x508);
    if (GetMeNetPlayerTracker(g_15d5d40, player) == NULL)
        return;
    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pLayout = *(const uint8_t* const*)(pG + 0x28);
    const uint8_t* pL = *(const uint8_t* const*)(pG + 0x5e8);
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const Unk_Vec4f colA = {{1.0f, 1.0f, 1.0f, alpha}};
    const Unk_HudVec2* pOff63c = (const Unk_HudVec2*)(pL + 0x63c);
    const Unk_HudVec2* pRow0 = (const Unk_HudVec2*)(pL + 0x778);
    const Unk_HudVec2* pRowStep = (const Unk_HudVec2*)(pL + 0x8c0);
    const Unk_HudVec2* pRowBase = (const Unk_HudVec2*)(pL + 0x8c8);
    const Unk_HudVec2* pColStep = (const Unk_HudVec2*)(pL + 0x5a4);
    const Unk_HudVec2* pColBase = (const Unk_HudVec2*)(pL + 0x458);

    if (sub_0af9d10(&state, (void*)(pL + 0x460), NULL)) {
        const Unk_HudVec2 zero = {0.0f, 0.0f};
        Hinv_DrawRect(&state, pL + 0x470, &zero, &colA);
        sub_0af9ab0(&state, false);
    }
    if (sub_0af9d10(&state, (void*)(pL + 0x198), NULL)) {
        const float f = (float)*(const int32_t*)(pObj + 0x258c);
        Unk_HudVec2 pos;
        pos.x = pColStep->x * f + pColBase->x;
        pos.y = pColStep->y * f + pColBase->y;
        Hinv_DrawColorRect(&state, pL + 0x5ec, &pos, &colA);
        Hinv_DrawUvRect(&state, pL + 0x654, pOff63c, &colA);
        Hinv_DrawUvRect(&state, pL + 0x664, pOff63c, &colA);
        sub_0af9ab0(&state, false);
    }
    if (sub_0af9d10(&state, (void*)(pL + 0x218), NULL)) {
        Hinv_DrawUvRect(&state, pL + 0x644, pOff63c, &colA);
        sub_0af9ab0(&state, false);
    }

    float tA = 1.0f;
    if (*(const int32_t*)(pObj + 0x1774) > 0)
        tA = Hinv_Fade(*(const int32_t*)(pObj + 0x1774), *(const float*)(pL + 0x5a0));
    float tB = 1.0f;
    if (*(const int32_t*)(pObj + 0x177c) > 0)
        tB = Hinv_Fade(*(const int32_t*)(pObj + 0x177c), *(const float*)(pL + 0x5a0));
    const int32_t curCol = *(const int32_t*)(pObj + 0x1770);
    Unk_HudVec2 colPos;
    colPos.x = pColStep->x * (float)curCol + pColBase->x;
    colPos.y = pColStep->y * (float)curCol + pColBase->y;
    Unk_HudVec2 rowPos = *pRow0;
    if (*(const int32_t*)(pObj + 0x1778) > 0) {
        const float f = (float)*(const int32_t*)(pObj + 0x1778);
        rowPos.x = (f * pRowStep->x + pRowBase->x) + rowPos.x;
        rowPos.y = (f * pRowStep->y + pRowBase->y) + rowPos.y;
    }

    // Cursor layers.
    if (sub_0af9d10(&state, (void*)(pL + 0xe20), NULL)) {
        Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(pL, 0x4a0), HINV_L20(pL, 0x4c0), tA);
        Hinv_DrawColorRect(&state, &r, &colPos, &colA);
        if (*(const int32_t*)(pObj + 0x1770) < *(const int32_t*)(pObj + 0x258c)) {
            r = sub_0af7cb0(HINV_L20(pL, 0x780), HINV_L20(pL, 0x7a0), tB);
            Hinv_DrawColorRect(&state, &r, &rowPos, &colA);
        }
        sub_0af9ab0(&state, false);
    }
    const uint32_t rows = *(const int32_t*)(pObj + (int64_t)*(const int32_t*)(pObj + 0x1770) * 0x24 + 0x2514) > 0 ? 2 : 1;
    Hinv_DrawCursorLayer(&state, pL, pObj, 0xe30, 0x4e0, 0x7c0, rows, tA, tB, &colPos, &colA);
    Hinv_DrawCursorLayer(&state, pL, pObj, 0xe40, 0x520, 0x820, rows, tA, tB, &colPos, &colA);
    if (sub_0af9d10(&state, (void*)(pL + 0xe50), NULL)) {
        Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(pL, 0x560), HINV_L20(pL, 0x580), tA);
        Hinv_DrawColorRect(&state, &r, &colPos, &colA);
        if (*(const int32_t*)(pObj + 0x1770) < *(const int32_t*)(pObj + 0x258c)) {
            r = sub_0af7cb0(HINV_L20(pL, 0x880), HINV_L20(pL, 0x8a0), tB);
            Hinv_DrawColorRect(&state, &r, &rowPos, &colA);
        }
        sub_0af9ab0(&state, false);
    }

    // Record columns.
    const uint8_t* pSelRec = NULL;
    const uint8_t* pSelEntry = NULL;
    for (uint32_t i = 0; i < *(const uint32_t*)(pObj + 0x258c); ++i) {
        const uint8_t* pRec = pObj + 0x24fc + (uint64_t)i * 0x24;
        const uint8_t* pEntry = Hinv_FindEntry(pLayout, *(const uint32_t*)pRec);
        if (pEntry == NULL)
            continue;
        void* pTex = sub_0af6920(sub_0af6720(*(const char* const*)(pEntry + 0x30), 0));
        if (!sub_0af9ce0(&state, pTex, NULL, NULL))
            continue;
        const Unk_HudVec2 size = *(const Unk_HudVec2*)(pEntry + 0x44);
        const uint32_t sel = *(const uint32_t*)(pObj + 0x1770);
        if (sel == i) {
            const Unk_HudVec2* pBox = (const Unk_HudVec2*)(pL + 0x674);
            const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x67c);
            const float s = Hinv_Min(pBox->x / size.x, pBox->y / size.y);
            Unk_HudVec2 fit;
            fit.x = size.x * s;
            fit.y = size.y * s;
            Unk_HudVec2 p0, p1;
            p0.x = (pOff->x + pOff63c->x) + (pBox->x - fit.x) * 0.5f;
            p0.y = (pOff->y + pOff63c->y) + (pBox->y - fit.y) * 0.5f;
            p1.x = fit.x + p0.x;
            p1.y = fit.y + p0.y;
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &p0, &p1, &colA, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            for (const uint8_t* pName = *(const uint8_t* const*)(*(const uint8_t* const*)(pG + 0x58) + 0x168);
                 pName != NULL; pName = *(const uint8_t* const*)(pName + 0xf0)) {
                if (*(const uint32_t*)pName == *(const uint32_t*)pRec) {
                    const char* s0 = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pName + 0x94));
                    sub_0af5c70(HINV_BOX(pL, 0x684), pOff63c, alpha, s0, s0);
                    break;
                }
            }
            pSelRec = pRec;
            const char* s1 = sub_0be50f0(&g_1a89460, *(const int32_t*)(pRec + 0x18) != 0 ? 0x2839380c : 0xcbd570b9);
            sub_0af5c70(HINV_BOX(pL, 0x6b4), pOff63c, alpha, s1, s1);
            const char* s2 = sub_0be50f0(&g_1a89460, 0xe0f5a92d);
            sub_0af5c70(HINV_BOX(pL, 0x6e4), pOff63c, alpha, s2, s2);
            sub_0af5c70(HINV_BOX(pL, 0xa50), pRow0, alpha, "%d", *(const int32_t*)(pRec + 0xc));
            const Unk_NdHudTextBox* pBox3 =
                *(const int32_t*)(pObj + 0x1778) != 0 ? HINV_BOX(pL, 0x990) : HINV_BOX(pL, 0x9c0);
            const char* s3 = sub_0be50f0(&g_1a89460, 0x1d3f7369);
            sub_0af5c70(pBox3, pRow0, alpha, s3, s3);
            if (*(const int32_t*)(pRec + 0x18) > 0) {
                const Unk_NdHudTextBox* pBox4 =
                    *(const int32_t*)(pObj + 0x1778) > 0 ? HINV_BOX(pL, 0xa20) : HINV_BOX(pL, 0x9f0);
                const char* s4 = sub_0be50f0(&g_1a89460, 0xb1502465);
                sub_0af5c70(pBox4, pRow0, alpha, s4, s4);
            }
            pSelEntry = pEntry;
        }
        const Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(pL, 0x5ac), HINV_L20(pL, 0x5cc), sel == i ? tA : 1.0f);
        const float s = Hinv_Min(r.m_pairs[0].x / size.x, r.m_pairs[0].y / size.y);
        Unk_HudVec2 fit;
        fit.x = size.x * s;
        fit.y = size.y * s;
        const float fi = (float)i;
        Unk_HudVec2 p0, p1;
        p0.x = ((fi * pColStep->x + pColBase->x) + r.m_pairs[1].x) + (r.m_pairs[0].x - fit.x) * 0.5f;
        p0.y = ((fi * pColStep->y + pColBase->y) + r.m_pairs[1].y) + (r.m_pairs[0].y - fit.y) * 0.5f;
        p1.x = fit.x + p0.x;
        p1.y = fit.y + p0.y;
        {
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &p0, &p1, &colA, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        Unk_HudVec2 pos;
        pos.x = pColStep->x * fi + pColBase->x;
        pos.y = pColStep->y * fi + pColBase->y;
        sub_0af5c70(HINV_BOX(pL, 0x60c), &pos, alpha, "%d", *(const int32_t*)(pRec + 8));
        sub_0af9ab0(&state, false);
    }

    Unk_Vec4f colLow, colHigh, colNone;
    Hinv_Mul4(&colLow, &colA, HINV_V4(pL, 0xe60));
    Hinv_Mul4(&colHigh, &colA, HINV_V4(pL, 0xe70));
    Hinv_Mul4(&colNone, &colA, HINV_V4(pL, 0xe80));

    // Booster columns.
    for (uint32_t j = 0; j < *(const uint32_t*)(pObj + 0x25b0); ++j) {
        const uint32_t id = *(const uint32_t*)(pObj + 0x2590 + (uint64_t)j * 4);
        void* pBooster = sub_0403a80(g_15dd368, player, id, -1);
        if (pBooster == NULL)
            continue;
        const int32_t level = GetInGameStoreBoosterLevelForSale(g_15dd368, player, id, -1);
        const int32_t col = (int32_t)(*(const uint32_t*)(pObj + 0x258c) + j);
        const int32_t sel = *(const int32_t*)(pObj + 0x1770);
        const Unk_NetBoosterIcon icon = sub_0403820(g_15dd368, pBooster, (U32)level);
        Unk_HudTexRef ref;
        ref.m_table = (uint64_t)icon.m_pIcon;
        ref.m_index = (uint32_t)icon.m_index;
        void* pTex = sub_0af6920(ref);
        if (!sub_0af9ce0(&state, pTex, NULL, NULL))
            continue;
        // Texture aspect height / width, -1 without a texture or a width.
        float aspect = -1.0f;
        if (pTex != NULL) {
            void** pView = (void**)sub_0409f40(pTex);
            if (pView != NULL) {
                void* const* pSlot = *pView != NULL ? pView : pView + 1;
                if (sub_0b3fa80(pSlot)->m_width != 0)
                    aspect = (float)sub_0b3fa80(pSlot)->m_height / (float)sub_0b3fa80(pSlot)->m_width;
            }
        }
        if (col == sel) {
            const bool owned = sub_0403e50(g_15dd368, player, id);
            const char* pName = sub_0be50f0(&g_1a89460, *(const uint32_t*)((const uint8_t*)pBooster + 4));
            const char* pHave = sub_0be50f0(&g_1a89460, 0xc8c8c07b);
            // Only the first 16 bytes are set; sub_0af8210 takes the UVs as arguments.
            Unk_HudRect rc;
            memcpy(&rc, pL + 0x674, 0x10);
            if (aspect > 0.0f) {
                const float h = aspect * rc.m_w;
                rc.m_y = 0.5f * rc.m_h - h * 0.5f + rc.m_y;
                rc.m_h = h;
            }
            Hinv_DrawUvRect(&state, &rc, pOff63c, &colA);
            sub_0af5c70(HINV_BOX(pL, 0x684), pOff63c, alpha, pName, pName);
            const char* pDesc = sub_04052b0(g_15dd368, pBooster, (U32)level);
            sub_0af5c70(HINV_BOX(pL, 0xd30), HINV_V2(pL, 0xce8), alpha, pDesc, pDesc);
            const int32_t n = sub_0404040(g_15dd368, player, id);
            if (n > 0) {
                const bool low = n <= *(const int32_t*)(pObj + 0x24f8);
                const Unk_Vec4f* pCol = low ? &colLow : &colHigh;
                char buf[0x40];
                sub_0be5380(&g_1a89460, buf, 0x40, 0xa7c9d53, n, 0);
                sub_0af6470(HINV_BOX(pL, 0x714), pOff63c, pCol, 1.0f, buf);
                sub_0af6470(HINV_BOX(pL, 0xd90), HINV_V2(pL, 0xce8), pCol, 1.0f, buf);
                if (owned && low) {
                    sub_0af5c70(HINV_BOX(pL, 0xdc0), HINV_V2(pL, 0xce8), alpha, pHave, pHave);
                    sub_0af5c70(HINV_BOX(pL, 0x6e4), pOff63c, alpha, pHave, pHave);
                }
            }
        }
        Unk_NdHudLerp20 r = sub_0af7cb0(HINV_L20(pL, 0x5ac), HINV_L20(pL, 0x5cc), col == sel ? tA : 1.0f);
        if (aspect > 0.0f) {
            const float h = aspect * r.m_pairs[0].x;
            r.m_pairs[1].y = 0.5f * r.m_pairs[0].y - h * 0.5f + r.m_pairs[1].y;
            r.m_pairs[0].y = h;
        }
        if (!sub_0403e50(g_15dd368, player, id)) {
            r.m_color.m[0] = 0.5f * r.m_color.m[0];
            r.m_color.m[1] = 0.5f * r.m_color.m[1];
            r.m_color.m[2] = 0.5f * r.m_color.m[2];
        }
        Unk_HudVec2 pos;
        pos.x = (float)col * pColStep->x + pColBase->x;
        pos.y = (float)col * pColStep->y + pColBase->y;
        Hinv_DrawColorRect(&state, &r, &pos, &colA);
        sub_0af9ab0(&state, false);
    }

    // The current record column's rows.
    if (pSelRec != NULL && pSelEntry != NULL) {
        const void* pBarTex =
            (const void*)sub_0bc4820((const Unk_DcMap*)(pL + 0xb30), *(const uint32_t*)(pSelEntry + 8));
        if (pBarTex != NULL && sub_0af9d10(&state, (void*)pBarTex, NULL)) {
            // UNRESOLVED: when +0x10 is not positive, bar is not written before it is drawn (the
            // image reads a stale stack slot).
            Unk_NdHudLerp20 bar;
            if (*(const int32_t*)(pSelRec + 0x10) > 0) {
                const int32_t row = *(const int32_t*)(pObj + 0x1778);
                char buf[0x40];
                sub_0be5380(&g_1a89460, buf, 0x40, 0xa7c9d53, *(const int32_t*)(pSelRec + 0x10), 0);
                const int32_t n = *(const int32_t*)(pSelRec + 0x10);
                bool have = false;
                if (!(n > *(const int32_t*)(pObj + 0x24f8)))
                    have = *(const int32_t*)(pSelRec + 0xc) > 0;
                Unk_Vec4f col = have ? colLow : colHigh;
                if (n > 0 && *(const int32_t*)(pSelRec + 0xc) == 0)
                    col = colNone;
                if (row != 0) {
                    bar = *HINV_L20(pL, 0x910);
                    sub_0af6470(HINV_BOX(pL, 0xa80), pRow0, &col, 1.0f, buf);
                } else {
                    bar = sub_0af7cb0(HINV_L20(pL, 0x8d0), HINV_L20(pL, 0x8f0), tB);
                    sub_0af6470(HINV_BOX(pL, 0xab0), pRow0, &col, 1.0f, buf);
                    if (have) {
                        const char* s = sub_0be50f0(&g_1a89460, 0xc8c8c07b);
                        sub_0af5c70(HINV_BOX(pL, 0xae0), pRow0, alpha, s, s);
                    }
                }
            }
            Hinv_DrawColorRect(&state, &bar, pRow0, &colA);
            sub_0af9ab0(&state, false);
        }
        const Unk_HudVec2* pB48 = HINV_V2(pL, 0xb48);
        for (uint32_t k = 1; k != rows; ++k) {
            Unk_HudVec2 pos;
            pos.x = (pRow0->x + pRowBase->x) + (float)k * pRowStep->x;
            pos.y = (pRow0->y + pRowBase->y) + (float)k * pRowStep->y;
            const uint32_t row = *(const uint32_t*)(pObj + 0x1778);
            if (*(const int32_t*)(pSelRec + 0x1c) > 0) {
                char buf[0x40];
                sub_0be5380(&g_1a89460, buf, 0x40, 0xa7c9d53, *(const int32_t*)(pSelRec + 0x1c), 0);
                const int32_t limit = *(const int32_t*)(pObj + 0x24f8);
                const int32_t n = *(const int32_t*)(pSelRec + 0x1c);
                const Unk_Vec4f col = n <= limit ? colLow : colHigh;
                if (k == row) {
                    sub_0af6470(HINV_BOX(pL, 0xab0), &pos, &col, 1.0f, buf);
                    sub_0af6470(HINV_BOX(pL, 0xc00), pB48, &col, 1.0f, buf);
                    if (n <= limit) {
                        const char* s = sub_0be50f0(&g_1a89460, 0xc8c8c07b);
                        sub_0af5c70(HINV_BOX(pL, 0xc30), pB48, alpha, s, s);
                        const char* s2 = sub_0be50f0(&g_1a89460, 0xc8c8c07b);
                        sub_0af5c70(HINV_BOX(pL, 0xae0), &pos, alpha, s2, s2);
                    }
                } else {
                    sub_0af6470(HINV_BOX(pL, 0xa80), &pos, &col, 1.0f, buf);
                }
            }
            Unk_NdHudLerp20 bar;
            if (k == row) {
                int32_t level = *(const int32_t*)(pSelRec + 0x18) - 1;
                if (*(const int32_t*)(pSelRec + 0x14) <= level)
                    level = *(const int32_t*)(pSelRec + 0x14);
                bar = sub_0af7cb0(HINV_L20(pL, 0x930), HINV_L20(pL, 0x950), tB);
                char buf[0x80];
                sub_0be5380(&g_1a89460, buf, 0x80, *(const uint32_t*)(pSelRec + 0x20), level + 1, 0);
                sub_0af5c70(HINV_BOX(pL, 0xba0), pB48, alpha, buf);
                const char* s = sub_0be50f0(&g_1a89460, sub_0be8750(*(const uint32_t*)(pSelRec + 0x20), level, true));
                sub_0af5c70(HINV_BOX(pL, 0xbd0), pB48, alpha, s, s);
            } else {
                bar = *HINV_L20(pL, 0x970);
            }
            if (sub_0af9d10(&state, (void*)(pL + (*(const uint32_t*)(pSelRec + 0x14) != 0 ? 0xb20 : 0xb10)), NULL)) {
                Hinv_DrawColorRect(&state, &bar, &pos, &colA);
                sub_0af9ab0(&state, false);
            }
        }
        if (*(const int32_t*)(pObj + 0x1778) > 0) {
            if (sub_0af9d10(&state, (void*)(pL + 0xb50), NULL)) {
                sub_0afa380(&state, (const Unk_HudSliceRect*)(pL + 0xb60), pB48, &colA);
                sub_0af9ab0(&state, false);
            }
            const Unk_HudVec2* pPip = HINV_V2(pL, 0xce0);
            if (sub_0af9d10(&state, (void*)(pL + 0xc60), NULL)) {
                for (uint32_t b = 0; b < *(const uint32_t*)(pSelRec + 0x14); ++b) {
                    Unk_HudVec2 pos;
                    pos.x = (float)b * pPip->x + pB48->x;
                    pos.y = (float)b * pPip->y + pB48->y;
                    Hinv_DrawColorRect(&state, pL + 0xc80, &pos, &colA);
                }
                sub_0af9ab0(&state, false);
            }
            if (sub_0af9d10(&state, (void*)(pL + 0xc70), NULL)) {
                for (uint32_t b = *(const uint32_t*)(pSelRec + 0x14); b < *(const uint32_t*)(pSelRec + 0x18); ++b) {
                    Unk_HudVec2 pos;
                    pos.x = (float)b * pPip->x + pB48->x;
                    pos.y = (float)b * pPip->y + pB48->y;
                    Hinv_DrawColorRect(&state, pL + (b == *(const uint32_t*)(pSelRec + 0x14) ? 0xca0 : 0xcc0),
                                       &pos, &colA);
                }
                sub_0af9ab0(&state, false);
            }
        }
    }
    char buf[0x40];
    sub_0be5380(&g_1a89460, buf, 0x40, 0x401bebca, *(const int32_t*)(pObj + 0x24f8), 0);
    sub_0af5c70(HINV_BOX(pL, 0x744), pOff63c, alpha, buf);
}
#undef HINV_V2
#undef HINV_V4
#undef HINV_BOX
#undef HINV_L20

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

// render-80 helpers of 0x6327d0.  Hinv_LerpClamp: r clamped to 0..1, lerp a -> b, then clamped
// between min(a, b) and max(a, b) (the image keeps each operand order; constants fold).
static inline float Hinv_LerpClamp(float a, float b, float r)
{
    r = Hinv_Min(Hinv_Max(r, 0.0f), 1.0f);
    const float v = r * b + (1.0f - r) * a;
    return Hinv_Min(Hinv_Max(v, Hinv_Min(a, b)), Hinv_Max(a, b));
}
// The 0x2c-byte records of the player object (+0x20 [i], +0x2f0 [i]) copied whole to the stack and
// handed to sub_0635a70 [V 0x6328b2..0x632913].  Only the touched fields are named.
struct Hinv_Rec2c
{
    uint32_t m_00;          // id; 0x2ce414c0 is searched for
    uint32_t m_04;
    int32_t  m_08;          // drawn only when > 0 (second list)
    uint8_t  pad_0c[0x20];
};
// A text box scaled by s about the point c: position c + s (p - c), size and +0x14 times s
// [V 0x634274..0x634335].
static inline void Hinv_ScaleBox(Unk_NdHudTextBox* pBox, const uint8_t* pSrc, float cx, float cy, float s)
{
    *pBox = *(const Unk_NdHudTextBox*)pSrc;
    pBox->m_x = cx + s * (pBox->m_x - cx);
    pBox->m_y = cy + s * (pBox->m_y - cy);
    pBox->m_w = s * pBox->m_w;
    pBox->m_h = s * pBox->m_h;
    pBox->m_scale = s * pBox->m_scale;
}
// Texture of an icon id: kind 0, else kind 1 [V 0x634587..0x6345b4].
static inline void* Hinv_IconTex(uint32_t id)
{
    void* pTex = sub_0af6920(sub_0af54e0(id, 0));
    if (pTex == NULL)
        pTex = sub_0af6920(sub_0af54e0(id, 1));
    return pTex;
}

// @func 0x006327d0
// Page drawn by vf_18 (0x6282e0) when the inventory is closed (pElem = this; pBatch the window).
// Nothing at difficulty 5 (g_15198f8.sub_00727f0) or, outside network games, when g_156a488
// +0x3510 is 0.  L = LookupPointer(0x9353ed16), obj = hud +0x568, C = (1, 1, 1, alpha).  Record
// R = obj +0x20 [obj +0x2e4], or for index 5 obj +0x2f0 [obj +0x5b4] (flag A: its id is not
// 0x2ce414c0; flag B: the index is not 4).  Passes:
//  * L +0xa0: two pulsing lerped frames (sub_0af7cb0 of L +0xd4 / +0xf4 by sin(2 pi obj +0x119c
//    L +0x1b4), and of L +0x1dc / +0x1fc by sin(pi frac), frac = fmod(obj +0x119c, L +0x1b4) /
//    L +0x1b4; each then lerped towards L +0xb4 / +0x1bc by h = obj +0x118c / L +0x1b8), stored
//    into g_1600278 as sin(pi frac) (1 - h); the rects L +0x21c / +0x24c for flags A / B.
//  * The dial L +0x134 (shader params from pElem +0x40 eased towards obj +0x118c at L +0x27c per
//    second, obj +0x11b0 / +0x1194 / +0x11ac), rotated by L +0xb0 degrees about L +0x98.
//  * Below 1.0 of obj +0x11d0 (or in network games) a second dial (L +0x194 net, L +0x174 with a
//    pulse below 0.4).  * g_15f5110 +0x33c selects one of three quads (L +0x530.. / +0x560..).
//  * sub_0635a70 for R (L +0x3b0), record 4 (flag B, L +0x3f0) and the first +0x2f0 record with
//    id 0x2ce414c0 (flag A, L +0x3e8, when its +0x08 > 0).  * obj +0x24f2: quad L +0x4cc.
//  * Network games: two flashing quads (obj +0x11a0 / +0x11a4), the count text 0x401bebca of
//    obj +0x24f8 minus up to four +0x25b8 words, the stat text 0x49ecea06 when sub_03f0420, and the
//    sliding "+%d" lines of obj +0x25b4 / +0x25b6 / +0x25b8 (a sound the first time).
//  * obj +0x25f8: the animated pickup panel of L +0x5c8 (slide in, fade, pop with a sound,
//    slide out; texts 0x0a7c9d53 / 0x1c36164c and the icon of obj +0x25f8 fitted to its texture's
//    aspect).  * obj +0x2634: the mirrored panel of L +0x5d0 ("%s %s" or "%d/%d %s" and the icon
//    of obj +0x263c), restarted while obj +0x25f8 is set.
// Phase layouts (P = L +0x5c8 or L +0x5d0) are read by offset; roles INFERRED.  [V]
void sub_06327d0(void* pElem, void* pBatch, float alpha)
{
    Unk_14c8050* pThis = (Unk_14c8050*)pElem;
    if (g_15198f8.sub_00727f0() == 5)
        return;
    if (*(const int32_t*)((const uint8_t*)g_156a488 + 0x3510) == 0 && g_15dee08[0x32] == 0)
        return;
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const uint8_t* pL = (const uint8_t*)LookupPointer(0x9353ed16);
    const Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, alpha}};
    uint8_t* pObj = *(uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const Unk_HudVec2* pOrigin = (const Unk_HudVec2*)(pL + 0x98);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd7f0
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};

    Hinv_Rec2c rec;
    bool flagA, flagB;
    const int64_t idx = *(const int32_t*)(pObj + 0x2e4);
    if (idx == 5)
    {
        flagB = true;
        rec = ((const Hinv_Rec2c*)(pObj + 0x2f0))[*(const int32_t*)(pObj + 0x5b4)];
        flagA = rec.m_00 != 0x2ce414c0;
    }
    else
    {
        flagA = true;
        flagB = idx != 4;
        rec = ((const Hinv_Rec2c*)(pObj + 0x20))[idx];
    }

    // Frames.
    if (sub_0af9d10(&state, (void*)(pL + 0xa0), NULL))
    {
        const float t = sinf(*(const float*)(pObj + 0x119c) * 6.2831855f * *(const float*)(pL + 0x1b4)) * 0.5f + 0.5f;
        const Unk_NdHudLerp20 a = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0xd4), (const Unk_NdHudLerp20*)(pL + 0xf4), t);
        const float period = *(const float*)(pL + 0x1b4);
        const float frac = fmodf(*(const float*)(pObj + 0x119c), period) / period;
        const float s = sinf(frac * 3.1415927f);
        const Unk_NdHudLerp20 b = sub_0af7cb0((const Unk_NdHudLerp20*)(pL + 0x1dc), (const Unk_NdHudLerp20*)(pL + 0x1fc), s);
        g_1600278 = s;
        const float h = Hinv_LerpClamp(0.0f, 1.0f, (float)*(const int32_t*)(pObj + 0x118c) / *(const float*)(pL + 0x1b8));
        const Unk_NdHudLerp20 c = sub_0af7cb0(&a, (const Unk_NdHudLerp20*)(pL + 0xb4), h);
        const Unk_NdHudLerp20 d = sub_0af7cb0(&b, (const Unk_NdHudLerp20*)(pL + 0x1bc), h);
        {
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)&c, pOrigin, &color, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        g_1600278 = (1.0f - h) * g_1600278;
        if (!(0.5f < frac))
        {
            const float cnt = (float)*(const int32_t*)(pObj + 0x118c);
            const float period2 = *(const float*)(pL + 0x1b4);
            const float time = *(const float*)(pObj + 0x119c);
            if (*(const float*)(pL + 0x1b8) > cnt || period2 > time)
            {
                Unk_HudQuad quad;
                sub_0af8320(&quad, (const Unk_HudColorRect*)(period2 > time ? &b : &d), pOrigin, &color, &uv0, &uv1,
                            &white);
                sub_0af9970(&state, &quad, 1.0f);
            }
        }
        if (flagA)
        {
            const Unk_HudVec2 off = {((const Unk_HudVec2*)(pL + 0x3e8))->x + pOrigin->x,
                                     ((const Unk_HudVec2*)(pL + 0x3e8))->y + pOrigin->y};
            const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x23c);
            const Unk_Vec4f c2 = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                                   color.m[3] * pTint->m[3]}};
            Unk_HudQuad quad;
            sub_0af8100(&quad, (const Unk_HudRect*)(pL + 0x21c), &off, &c2, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        if (flagB)
        {
            const Unk_HudVec2 off = {((const Unk_HudVec2*)(pL + 0x3f0))->x + pOrigin->x,
                                     ((const Unk_HudVec2*)(pL + 0x3f0))->y + pOrigin->y};
            const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x26c);
            const Unk_Vec4f c2 = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                                   color.m[3] * pTint->m[3]}};
            Unk_HudQuad quad;
            sub_0af8100(&quad, (const Unk_HudRect*)(pL + 0x24c), &off, &c2, &white);
            sub_0af9970(&state, &quad, 1.0f);
        }
        sub_0af9ab0(&state, false);
    }

    // Dial: pElem +0x40 eases towards the count.
    const float add = *(const float*)(pObj + 0x11b0);
    const float cnt = (float)*(const int32_t*)(pObj + 0x118c);
    if (*(pObj + 0x11c4) != 0)
    {
        pThis->m_40 = cnt;
        sub_0610870(g_15ffd00, false);
    }
    else if (alpha > 0.5f)
    {
        const float rate = *(const float*)(pL + 0x27c);
        const float d = Hinv_Max(GetProcessDeltaTime() * rate, 0.0f);
        const float cur = pThis->m_40;
        const float diff = cnt - cur;
        const float step = 0.0f > diff ? Hinv_Max(diff, -d) : Hinv_Min(diff, d);
        pThis->m_40 = cur + step;
    }
    const int32_t maxCount = *(const int32_t*)(pObj + 0x1194);
    const float target = *(const int32_t*)(pObj + 0x118c) >= 0 ? Hinv_Min(add + cnt, (float)maxCount) : cnt;
    const float k = *(const float*)(pObj + 0x11ac);
    const float cur = pThis->m_40;
    const bool on = !(k <= 0.0f);
    const float y = on ? cur + (target - cur) * k : -1.0f;
    const float z = on ? target : -1.0f;
    Unk_Vec4f params = {{cur * 0.031415928f + -3.1415927f, y * 0.031415928f + -3.1415927f,
                         z * 0.031415928f + -3.1415927f, (float)maxCount * 0.031415928f + -3.1415927f}};
    if (sub_0af9d10(&state, (void*)(pL + 0x134), &params))
    {
        Unk_HudQuad quad;
        sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x144), pOrigin, &color, &uv0, &uv1, &white);
        sub_0af8420(&quad, pOrigin, *(const float*)(pL + 0xb0) * 6.2831855f / 360.0f);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Second dial.
    {
        const float v = *(const float*)(pObj + 0x11d0);
        const bool net = g_15dee08[0x32] != 0;
        if (1.0f > v || net)
        {
            params.m[0] = -1.0f * 3.1415927f;
            params.m[1] = (v + -1.0f) * 3.1415927f;
            params.m[2] = -1.0f * 3.1415927f;
            params.m[3] = 0.0f * 3.1415927f;
            Unk_Vec4f c;
            const void* pRect;
            bool draw = false;
            if (net)
            {
                const float r = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) -
                                        *(const int32_t*)(pObj + 0x11c0)) / 300.0f * 4.0f;
                const float u = Hinv_LerpClamp(0.0f, 1.0f, r);
                c.m[0] = (u * 0.0f + 1.0f) * color.m[0];
                c.m[1] = (u * 1.0f + 0.0f) * color.m[1];
                c.m[2] = (u * 1.0f + 0.0f) * color.m[2];
                c.m[3] = (u * 0.0f + 1.0f) * color.m[3];
                if (sub_0af9d10(&state, (void*)(pL + 0x194), &params))
                {
                    pRect = pL + 0x1a4;
                    draw = true;
                }
            }
            else if (sub_0af9d10(&state, (void*)(pL + 0x174), &params))
            {
                c = color;
                if (0.4 > (double)*(const float*)(pObj + 0x11d0))
                {
                    const float s = sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f *
                                         6.2831855f) * 0.5f + 0.5f;
                    c.m[0] = (s * 0.0f + 1.0f) * c.m[0];
                    c.m[1] = (s * -1.0f + 1.0f) * c.m[1];
                    c.m[2] = (s * -1.0f + 1.0f) * c.m[2];
                    c.m[3] = (s * 0.0f + 1.0f) * c.m[3];
                }
                pRect = pL + 0x184;
                draw = true;
            }
            if (draw)
            {
                Unk_HudQuad quad;
                sub_0af8210(&quad, (const Unk_HudRect*)pRect, pOrigin, &c, &uv0, &uv1, &white);
                sub_0af8420(&quad, pOrigin, *(const float*)(pL + 0xb0) * 6.2831855f / 360.0f);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
        }
    }

    // Mode quad (g_15f5110 +0x33c).
    const uint32_t mode = *(const uint32_t*)(g_15f5110 + 0x33c);
    if (mode != 0)
    {
        const uint8_t* pTex = mode == 0x95578cb4 ? pL + 0x550 : (mode == 0x6d8ed234 ? pL + 0x540 : pL + 0x530);
        if (sub_0af9d10(&state, (void*)pTex, NULL))
        {
            const uint8_t* pRect = mode == 0x95578cb4 ? pL + 0x5a0 : (mode == 0x6d8ed234 ? pL + 0x580 : pL + 0x560);
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)pRect, pOrigin, &color, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    // Records.
    sub_0635a70(pBatch, &rec, (const Unk_HudVec2*)(pL + 0x3b0), &color, 1.0f);
    if (flagB)
    {
        rec = ((const Hinv_Rec2c*)(pObj + 0x20))[4];   // obj +0xd0
        const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x3cc);
        const Unk_Vec4f c = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                              color.m[3] * pTint->m[3]}};
        sub_0635a70(pBatch, &rec, (const Unk_HudVec2*)(pL + 0x3f0), &c, *(const float*)(pL + 0x3dc));
    }
    if (flagA)
    {
        const uint32_t n = *(const uint32_t*)(pObj + 0x5b0);
        if (n != 0)
        {
            uint32_t i;
            for (i = 0; i < n; ++i)
            {
                rec = ((const Hinv_Rec2c*)(pObj + 0x2f0))[i];
                if (rec.m_00 == 0x2ce414c0)
                    break;
            }
            if (i < n && rec.m_08 > 0)
            {
                const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x3b8);
                const Unk_Vec4f c = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1],
                                      color.m[2] * pTint->m[2], color.m[3] * pTint->m[3]}};
                sub_0635a70(pBatch, &rec, (const Unk_HudVec2*)(pL + 0x3e8), &c, *(const float*)(pL + 0x3c8));
            }
        }
    }

    if (*(pObj + 0x24f2) != 0 && sub_0af9d10(&state, (void*)(pL + 0x4cc), NULL))
    {
        Unk_HudQuad quad;
        sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x4dc), pOrigin, &color, &uv0, &uv1, &white);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x4dc);
        const Unk_HudVec2 center = {pSize->x * 0.5f + (pSize->x + pOrigin->x), pSize->y * 0.5f + (pSize->y + pOrigin->y)};
        sub_0af8420(&quad, &center, *(const float*)(pL + 0x4ec) * 6.2831855f / 360.0f);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Network games.
    if (g_15dee08[0x32] != 0)
    {
        for (int pass = 0; pass < 2; ++pass)   // INFERRED loop: two copies in the image
        {
            const uint32_t texOff = pass == 0 ? 0x4f0 : 0x510;
            if (!sub_0af9d10(&state, (void*)(pL + texOff), NULL))
                continue;
            const float dt = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) -
                                     *(const int32_t*)(pObj + (pass == 0 ? 0x11a0 : 0x11a4))) / 300.0f;
            float a = *(const float*)(pObj + (pass == 0 ? 0x11c8 : 0x11cc)) > 0.0f ? 1.0f : 0.0f;
            const float dur = *(const float*)(pL + 0x5c0);
            if (dur > dt)
                a = cosf(dt * 12.566371f / dur) * 0.5f + 0.5f;
            const Unk_Vec4f c = {{1.0f * color.m[0], 1.0f * color.m[1], 1.0f * color.m[2], a * color.m[3]}};
            Unk_HudQuad quad;
            sub_0af8210(&quad, (const Unk_HudRect*)(pL + (pass == 0 ? 0x500 : 0x520)), pOrigin, &c, &uv0, &uv1,
                        &white);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }

        int32_t n = *(const int32_t*)(pObj + 0x24f8);
        for (int i = 0; i < 4; ++i)
        {
            if (*(const int32_t*)(pObj + 0x25bc + i * 0x10) == 0)
                break;
            n -= *(const int16_t*)(pObj + 0x25b8 + i * 0x10);
        }
        char buf[0x40];
        sub_0be5380(&g_1a89460, buf, 0x40, 0x401bebca, n, 0);
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x3f8), pOrigin, alpha, buf);

        if (sub_03f0420(g_15d5d40))
        {
            void* pStats = g_15c3b60 + 0x68;
            int32_t v = GetDcNetStat(pStats, 0xb4c27ec3);
            const uint8_t* pDef = (const uint8_t*)sub_0bc4d50(0xd87d886b, 0x4240ef2e, NULL);
            if (pDef != NULL)
            {
                const float f = *(const float*)(pDef + 0x20);
                v += (int32_t)((float)*(const int32_t*)((const uint8_t*)sub_03d05d0(pStats, 0) + 4) * f);
            }
            const int32_t a = sub_03956d0(g_159b218);
            const int32_t b = a - sub_0395830(g_159b218);
            sub_0be5380(&g_1a89460, buf, 0x40, 0x49ecea06, v, b);
            sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x428), pOrigin, alpha, buf);
        }

        if (*(const int32_t*)(pObj + 0x25bc) != 0)
        {
            Unk_HudVec2 pos = *pOrigin;
            const float dt = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) -
                                     *(const int32_t*)(pObj + 0x26c0)) / 300.0f;
            float a;
            if (*(const float*)(pL + 0x4bc) > dt)
                a = Hinv_LerpClamp(0.0f, 1.0f, dt / *(const float*)(pL + 0x4bc)) * alpha;
            else
            {
                a = alpha;
                const float end = *(const float*)(*(const uint8_t* const*)(pL + 0x78) + 0x10c);
                if (dt > end - *(const float*)(pL + 0x4c0))
                {
                    if (*(pObj + 0x25c0) == 0)
                    {
                        alignas(16) uint8_t info[0x220];
                        sub_07033f0(info, 0x120fcc0f, 0);
                        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
                        *(pObj + 0x25c0) = 1;
                    }
                    const float q = *(const float*)(*(const uint8_t* const*)(pL + 0x78) + 0x10c);
                    const float start = q - *(const float*)(pL + 0x4c0);
                    const float r = (dt - start) / (q - start);
                    const float rise = *(const float*)(pL + 0x458);
                    const float rr = Hinv_Min(Hinv_Max(r, 0.0f), 1.0f);
                    const float fade = Hinv_Min(Hinv_Max(rr * 0.0f + (1.0f - rr), 0.0f), 1.0f);
                    const float lift = Hinv_Min(Hinv_Max(rise * rr + (1.0f - rr) * 0.0f, Hinv_Min(0.0f, rise)),
                                                Hinv_Max(0.0f, rise));
                    a = fade * alpha;
                    pos.y = pos.y + lift;
                }
            }
            const int32_t n0 = *(const int16_t*)(pObj + 0x25b4);
            sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x45c), &pos, a, "+%d", n0 < 0 ? -n0 : n0);
            const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pObj + 0x25bc));
            sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x48c), &pos, a, s, s);
            pos.x = *(const float*)(pL + 0x4c4) + pos.x;
            pos.y = *(const float*)(pL + 0x4c8) + pos.y;
            const int32_t n1 = *(const int16_t*)(pObj + 0x25b6);
            if (n1 > 0)
            {
                sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x45c), &pos, a, "+%d", n1);
                const char* s1 = sub_0be50f0(&g_1a89460, 0x2b49262e);
                sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x48c), &pos, a, s1, s1);
                pos.x = *(const float*)(pL + 0x4c4) + pos.x;
                pos.y = *(const float*)(pL + 0x4c8) + pos.y;
            }
            if (*(const uint16_t*)(pObj + 0x25b8) != *(const uint16_t*)(pObj + 0x25b4))
            {
                const int32_t d = *(const int16_t*)(pObj + 0x25b8) - *(const int16_t*)(pObj + 0x25b4);
                sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x45c), &pos, a, "+%d", d < 0 ? -d : d);
                const char* s2 = sub_0be50f0(&g_1a89460, 0x024bb4d0);
                sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x48c), &pos, a, s2, s2);
            }
        }
    }

    // Pickup panel P = L +0x5c8.
    if (*(const uint32_t*)(pObj + 0x25f8) != 0)
    {
        const uint8_t* pP = *(const uint8_t* const*)(pL + 0x5c8);
        if (sub_0af9d10(&state, (void*)(pP + 0x10), NULL))
        {
            Unk_HudVec2 pos = *(const Unk_HudVec2*)(pP + 8);
            const float t = (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f -
                            *(const float*)(pObj + 0x261c);
            const float tIn = *(const float*)(pP + 0x30);
            float dx, s, m, e, g;
            if (tIn > t)
            {
                dx = Hinv_LerpClamp(0.0f, 256.0f, t / tIn);
                s = 1.0f; m = 0.0f; e = 1.0f; g = 0.0f;
            }
            else if (tIn + *(const float*)(pP + 0x34) > t)
            {
                const float u = t - tIn;
                const float tFade = *(const float*)(pP + 0x3c);
                if (tFade > u)
                {
                    m = Hinv_LerpClamp(0.0f, 1.0f, u / tFade);
                    dx = 256.0f; s = 1.0f; e = 1.0f; g = 0.0f;
                }
                else
                {
                    const float big = *(const float*)(pP + 0x40);
                    if (*(pObj + 0x2624) == 0)
                    {
                        *(pObj + 0x2624) = 1;
                        alignas(16) uint8_t info[0x220];
                        sub_07033f0(info, *(const uint32_t*)(pP + 4), 0);
                        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
                    }
                    const float v = u - *(const float*)(pP + 0x3c);
                    const float tUp = *(const float*)(pP + 0x44);
                    if (tUp > v)
                        s = Hinv_LerpClamp(1.0f, big, v / tUp);
                    else
                        s = Hinv_LerpClamp(big, 1.0f, (v - tUp) / ((tUp + *(const float*)(pP + 0x48)) - tUp));
                    g = Hinv_LerpClamp(1.0f, 0.0f, v / *(const float*)(pP + 0x4c));
                    e = Hinv_LerpClamp(big, *(const float*)(pP + 0x50), -(g + -1.0f));
                    dx = 256.0f; m = 1.0f;
                }
            }
            else if (*(const float*)(pP + 0x38) + (tIn + *(const float*)(pP + 0x34)) > t)
            {
                dx = Hinv_LerpClamp(256.0f, 0.0f, (t - (tIn + *(const float*)(pP + 0x34))) / *(const float*)(pP + 0x38));
                s = 1.0f; m = 1.0f; e = 1.0f; g = 0.0f;
            }
            else
            {
                *(uint32_t*)(pObj + 0x25f8) = 0;
                dx = 0.0f; s = 1.0f; m = 1.0f; e = 1.0f; g = 0.0f;
            }

            Unk_Vec4f c = color;
            pos.x = dx + pos.x;
            {
                const Unk_HudVec2 p0 = {pos.x + *(const float*)(pP + 0x28), pos.y + *(const float*)(pP + 0x2c)};
                const Unk_HudVec2 p1 = {*(const float*)(pP + 0x20) + p0.x, *(const float*)(pP + 0x24) + p0.y};
                Unk_HudQuad quad;
                sub_0af8000(&quad, &p0, &p1, &c, &c, &uv0, &uv1, &white);
                sub_0af9970(&state, &quad, 1.0f);
                sub_0af9ab0(&state, false);
            }
            char buf[0x40];
            sub_0be5380(&g_1a89460, buf, 0x40, 0x0a7c9d53, *(const int16_t*)(pObj + 0x25f4), 0);
            const char* pName = sub_0be50f0(&g_1a89460, 0x1c36164c);
            const float cx = *(const float*)(pP + 0x94);
            const float cy = *(const float*)(pP + 0x98);
            Unk_NdHudTextBox box;
            const float am = alpha * m;
            Hinv_ScaleBox(&box, pP + 0x64, cx, cy, s);
            sub_0af5c70(&box, &pos, am, buf);
            Hinv_ScaleBox(&box, pP + 0x94, cx, cy, s);
            sub_0af5c70(&box, &pos, am, pName);
            if (g != 0.0f)
            {
                const float ag = g * alpha;
                Hinv_ScaleBox(&box, pP + 0x64, cx, cy, e);
                sub_0af5c70(&box, &pos, ag, buf);
                Hinv_ScaleBox(&box, pP + 0x94, cx, cy, e);
                sub_0af5c70(&box, &pos, ag, pName);
            }

            const uint32_t icon = *(const uint32_t*)(pObj + 0x25f8);
            if (icon != 0)
            {
                // Aspect (height / width) of the icon's texture, -1 without one [V 0x6345c5..0x63464a].
                void* pTex = Hinv_IconTex(icon);
                float aspect = -1.0f;
                if (pTex != NULL)
                {
                    void** pH = (void**)sub_0409f40(pTex);
                    if (pH != NULL)
                    {
                        void* const* ppTex = pH[0] != NULL ? pH : pH + 1;
                        if (sub_0b3fa80(ppTex)->m_width != 0)
                            aspect = (float)sub_0b3fa80(pH[0] != NULL ? pH : pH + 1)->m_height /
                                     (float)sub_0b3fa80(pH[0] != NULL ? pH : pH + 1)->m_width;
                    }
                }
                for (int pass = 0; pass < 2; ++pass)   // INFERRED loop: two copies in the image
                {
                    const float sc = pass == 0 ? s : e;
                    const Unk_HudRect* pSrc = (const Unk_HudRect*)(pP + 0x54);
                    float w = pSrc->m_w, hh = pSrc->m_h, x = pSrc->m_x, yy = pSrc->m_y;
                    if (aspect > 0.0f)
                    {
                        hh = aspect * pSrc->m_w;
                        yy = (pSrc->m_w * 0.5f + *(const float*)(pP + 0x60)) - hh * 0.5f;
                    }
                    // The image copies +0x54..+0x5f first and then overwrites all four words; the
                    // texcoord corners of the rect are not written [V 0x6346ec..0x63474a].
                    Unk_HudRect rect;
                    rect.m_x = cx + sc * (x - cx);
                    rect.m_y = cy + sc * (yy - cy);
                    rect.m_w = sc * w;
                    rect.m_h = sc * hh;
                    if (!sub_0af9ce0(&state, pTex, NULL, NULL))
                    {
                        if (pass == 1)
                            break;
                        continue;
                    }
                    const float a = pass == 0 ? m : g * alpha;
                    const Unk_Vec4f c2 = {{1.0f * c.m[0], 1.0f * c.m[1], 1.0f * c.m[2], a * c.m[3]}};
                    Unk_HudQuad quad;
                    sub_0af8210(&quad, &rect, &pos, &c2, (const Unk_HudVec2*)(pObj + 0x260c),
                                (const Unk_HudVec2*)(pObj + 0x2614), &white);
                    sub_0af9970(&state, &quad, 1.0f);
                    sub_0af9ab0(&state, false);
                }
            }
        }
    }

    // Second panel P = L +0x5d0.
    if (*(const uint32_t*)(pObj + 0x2634) == 0)
        return;
    if (*(const uint32_t*)(pObj + 0x25f8) != 0)
    {
        *(float*)(pObj + 0x2630) = (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f;
        return;
    }
    const uint8_t* pP = *(const uint8_t* const*)(pL + 0x5d0);
    Unk_HudVec2 pos = *(const Unk_HudVec2*)(pP + 4);
    float s, e, m, g;
    if (sub_0af9d10(&state, (void*)(pP + 0xc), NULL))
    {
        const float t = (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f -
                        *(const float*)(pObj + 0x2630);
        const float out = -*(const float*)(pP + 0x1c);
        float dx;
        const float tIn = *(const float*)(pP + 0x2c) + 1.5f;
        if (1.5f > t)
        {
            g = 0.0f; e = 1.0f; s = 1.0f; m = 0.0f; dx = 0.0f;
        }
        else if (tIn > t)
        {
            e = 1.0f; s = 1.0f;
            dx = Hinv_LerpClamp(0.0f, out, (t + -1.5f) / *(const float*)(pP + 0x2c));
            g = 0.0f; m = 0.0f;
        }
        else if (tIn + *(const float*)(pP + 0x30) > t)
        {
            const float u = t - tIn;
            dx = out;
            if (*(const float*)(pP + 0x38) > u)
            {
                e = 1.0f; s = 1.0f;
                m = Hinv_LerpClamp(0.0f, 1.0f, u / *(const float*)(pP + 0x38));
                g = 0.0f;
            }
            else
            {
                const float big = *(const float*)(pP + 0x3c);
                if (*(pObj + 0x2640) == 0)
                {
                    *(pObj + 0x2640) = 1;
                    alignas(16) uint8_t info[0x220];
                    sub_07033f0(info, *(const uint32_t*)pP, 0);
                    sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
                }
                const float v = u - *(const float*)(pP + 0x38);
                const float tUp = *(const float*)(pP + 0x40);
                if (tUp > v)
                    s = Hinv_LerpClamp(1.0f, big, v / tUp);
                else
                    s = Hinv_LerpClamp(big, 1.0f, (v - tUp) / ((tUp + *(const float*)(pP + 0x44)) - tUp));
                m = 1.0f;
                g = Hinv_LerpClamp(1.0f, 0.0f, v / *(const float*)(pP + 0x48));
                e = Hinv_LerpClamp(big, *(const float*)(pP + 0x4c), -(g + -1.0f));
            }
        }
        else if (*(const float*)(pP + 0x34) + (tIn + *(const float*)(pP + 0x30)) > t)
        {
            dx = Hinv_LerpClamp(out, 0.0f, (t - (tIn + *(const float*)(pP + 0x30))) / *(const float*)(pP + 0x34));
            e = 1.0f; s = 1.0f; m = 1.0f; g = 0.0f;
        }
        else
        {
            *(uint32_t*)(pObj + 0x2634) = 0;
            g = 0.0f; e = 1.0f; s = 1.0f; dx = 0.0f; m = 1.0f;
        }
        Unk_Vec4f c = color;
        pos.x = dx + pos.x;
        const Unk_HudVec2 p0 = {pos.x + *(const float*)(pP + 0x24), pos.y + *(const float*)(pP + 0x28)};
        const Unk_HudVec2 p1 = {*(const float*)(pP + 0x1c) + p0.x, *(const float*)(pP + 0x20) + p0.y};
        const Unk_HudVec2 mirror0 = {1.0f, 0.0f};   // u mirrored [V 0x634e81..0x634e9f]
        const Unk_HudVec2 mirror1 = {0.0f, 1.0f};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &c, &c, &mirror0, &mirror1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    else
    {
        g = 0.0f; e = 1.0f; s = 1.0f; m = 1.0f;
    }

    char out[0x40];   // INFERRED size: the frame slot is shared with other locals
    const int32_t num = *(const int16_t*)(pObj + 0x262c);
    {
        char buf[0x40];
        if (num > 0)
        {
            sub_0be5380(&g_1a89460, buf, 0x40, 0x805bb31f, num, 0);
            sprintf(out, "%s %s", buf, sub_0be50f0(&g_1a89460, 0xb7b80f7e));
        }
        else
        {
            const int32_t have = *(const int16_t*)(pObj + 0x2628);
            const int32_t total = *(const int16_t*)(pObj + 0x262a);
            sprintf(out, "%d/%d %s", have, total, sub_0be50f0(&g_1a89460, *(const uint32_t*)(pObj + 0x2638)));
        }
    }
    const char* pName = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pObj + 0x2634));
    const float cx = *(const float*)(pP + 0x90);
    const float cy = *(const float*)(pP + 0x94);
    Unk_NdHudTextBox box;
    Hinv_ScaleBox(&box, pP + 0x60, cx, cy, s);
    sub_0af5c70(&box, &pos, alpha, pName);
    Hinv_ScaleBox(&box, pP + 0x90, cx, cy, s);
    sub_0af5c70(&box, &pos, alpha * m, out);
    if (g != 0.0f)
    {
        const float ag = g * alpha;
        Hinv_ScaleBox(&box, pP + 0x60, cx, cy, e);
        sub_0af5c70(&box, &pos, ag, pName);
        Hinv_ScaleBox(&box, pP + 0x90, cx, cy, e);
        sub_0af5c70(&box, &pos, ag, out);
    }

    const uint32_t icon = *(const uint32_t*)(pObj + 0x263c);
    if (icon == 0)
        return;
    const Unk_HudRect* pSrc = (const Unk_HudRect*)(pP + 0x50);
    Unk_HudRect rect;
    rect.m_x = cx + s * (pSrc->m_x - cx);
    rect.m_y = cy + s * (pSrc->m_y - cy);
    rect.m_w = s * pSrc->m_w;
    rect.m_h = s * pSrc->m_h;
    void* pTex = Hinv_IconTex(icon);
    if (sub_0af9ce0(&state, pTex, NULL, NULL))
    {
        const Unk_Vec4f c2 = {{1.0f * color.m[0], 1.0f * color.m[1], 1.0f * color.m[2], m * color.m[3]}};
        Unk_HudQuad quad;
        sub_0af8210(&quad, &rect, &pos, &c2, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    rect.m_x = cx + e * (pSrc->m_x - cx);
    rect.m_y = cy + e * (pSrc->m_y - cy);
    rect.m_w = e * pSrc->m_w;
    rect.m_h = e * pSrc->m_h;
    if (!sub_0af9ce0(&state, pTex, NULL, NULL))
        return;
    const Unk_Vec4f c3 = {{1.0f * color.m[0], 1.0f * color.m[1], 1.0f * color.m[2], (g * alpha) * color.m[3]}};
    Unk_HudQuad quad;
    sub_0af8210(&quad, &rect, &pos, &c3, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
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
    r.m[0] = t * (pA->m[0] - pB->m[0]) + pB->m[0]; // Q14: Keep the product on the left in both lanes.
    r.m[1] = t * (pA->m[1] - pB->m[1]) + pB->m[1];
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

// ---- render-66: helpers of 0x637a90 (inlined in the image) ----
// Hinv_FindEntry: defined with the helpers of 0x62eb40.
// Record of the player object for an id: 0x7cc60e5d is the record at obj +0x128, any other id is
// searched among the obj +0x5b0 records (0x2c bytes) at obj +0x2f0 [V 0x638e60..0x638eae].
static inline const uint8_t* Hinv_FindRec(const uint8_t* pObj, uint32_t id)
{
    if (id == 0x7cc60e5d)
        return pObj + 0x128;
    const uint8_t* pRec = pObj + 0x2f0;
    for (uint32_t j = 0; j < *(const uint32_t*)(pObj + 0x5b0); ++j, pRec += 0x2c)
        if (*(const uint32_t*)pRec == id)
            return pRec;
    return NULL;
}
// True when one id of the list (count +0, u32 ids at *(+8)) is 0x7cc60e5d or matches a record at
// obj +0x2f0 [V 0x637b74..0x637bd3, 0x637bd6..0x637c49].
static inline bool Hinv_ListHasRec(const uint32_t* pList, const uint8_t* pObj)
{
    for (uint64_t i = 0; i < *pList; ++i) {
        const uint32_t id = (*(const uint32_t* const*)(pList + 2))[i];
        if (id == 0x7cc60e5d)
            return true;
        const uint8_t* pRec = pObj + 0x2f0;
        for (uint32_t j = 0; j < *(const uint32_t*)(pObj + 0x5b0); ++j, pRec += 0x2c)
            if (*(const uint32_t*)pRec == id)
                return true;
    }
    return false;
}
// Offset of slot `slot` of the layout L (0..3 fixed offsets; otherwise by the signed index sub,
// stepping L +0x260 from L +0x280 (sub > 0) or L +0x278 (sub < 0)); false for sub 0
// [V jump tables 0x10fd948 / 0x10fd958, 0x637e9c..0x637ed3, 0x639802, 0x639a32].
static inline bool Hinv_SlotOffset(const uint8_t* pL, uint32_t slot, int32_t sub, Unk_HudVec2* pOut)
{
    const Unk_HudVec2* p258 = (const Unk_HudVec2*)(pL + 0x258);
    const Unk_HudVec2* p260 = (const Unk_HudVec2*)(pL + 0x260);
    const Unk_HudVec2* p268 = (const Unk_HudVec2*)(pL + 0x268);
    const Unk_HudVec2* p270 = (const Unk_HudVec2*)(pL + 0x270);
    switch (slot) {
    case 0:
        *pOut = *p268;
        return true;
    case 1:
        pOut->x = p268->x + p258->x;
        pOut->y = p268->y + p258->y;
        return true;
    case 2:
        *pOut = *p270;
        return true;
    case 3:
        pOut->x = p270->x - p258->x;
        pOut->y = p270->y - p258->y;
        return true;
    default:
        if (sub > 0) {
            const float f = (float)(sub - 1);
            pOut->x = f * p260->x + ((const Unk_HudVec2*)(pL + 0x280))->x;
            pOut->y = f * p260->y + ((const Unk_HudVec2*)(pL + 0x280))->y;
            return true;
        }
        if (sub < 0) {
            const float f = (float)(sub + 1);
            pOut->x = f * p260->x + ((const Unk_HudVec2*)(pL + 0x278))->x;
            pOut->y = f * p260->y + ((const Unk_HudVec2*)(pL + 0x278))->y;
            return true;
        }
        pOut->x = 0.0f;
        pOut->y = 0.0f;
        return false;
    }
}
// Icon of a layout entry fitted into *pBox (uniform scale min(w / entry +0x44, h / entry +0x48)),
// centred on *pPos (which is moved to the quad's corner), rotated by entry +0x98 degrees about its
// centre, texture entry +0x30 [V 0x6388db..0x638a15; three more copies].
static inline void Hinv_DrawFitIcon(Unk_HudQuadState* pState, const uint8_t* pEntry, Unk_HudVec2* pPos,
                                    const Unk_HudVec2* pBox, const Unk_Vec4f* pCol)
{
    const Unk_HudVec2 size = *(const Unk_HudVec2*)(pEntry + 0x44);
    const float s = Hinv_Min(pBox->x / size.x, pBox->y / size.y);
    Unk_HudVec2 sz;
    sz.x = size.x * s;
    sz.y = size.y * s;
    pPos->x = pPos->x - sz.x * 0.5f;
    pPos->y = pPos->y - sz.y * 0.5f;
    Unk_HudVec2 p1;
    p1.x = sz.x + pPos->x;
    p1.y = sz.y + pPos->y;
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd8e0
    Unk_HudQuad quad;
    sub_0af8000(&quad, pPos, &p1, pCol, pCol, &uv0, &uv1, &white);
    Unk_HudVec2 centre;
    centre.x = (pPos->x + p1.x) * 0.5f;
    centre.y = (pPos->y + p1.y) * 0.5f;
    sub_0af8420(&quad, &centre, 6.2831855f * *(const float*)(pEntry + 0x98) / 360.0f);
    sub_0af9630(pState, sub_0af6720(*(const char* const*)(pEntry + 0x30), 0), &quad);
}

// @func 0x00637a90
// Unk_14c80a8 +0x18 (this is not read).  G = LookupPointer(0x9353ed16), entry layout G +0x28,
// L = G +0x50, obj = g_15ffd00 +0x568; alpha = obj +0x5d0 times the HUD alpha table entry, colA =
// (1, 1, 1, alpha).  Lists A / B are LookupPointer(0xa5534057 / 0x8152fdd8) in network games
// (g_15dee08 +0x32), else (0x2dc22ab2 / 0x41c3490e).
//  * Frame (L +8): four quarters of rect L +0x18 about L, rotated by 0, pi/2, pi, 3 pi/2, each in
//    colour colA * L +0x38 when lit (list A has a record and obj +0x5d4 < 0; obj +0x20; list B
//    likewise; obj +0x78) or colA * L +0x48.
//  * Selected slot obj +0x12d0 (sub-index obj +0x12d4, see Hinv_SlotOffset): four highlight quads
//    L +0x58 .. +0x148 lerped by obj +0x5cc, second colour (v, v, v, 1) with v = obj +0x5cc.
//  * Slots 0..3: the slot record obj + i * 0x2c (id +0x20, count +0x28) as a "%d" count and a fitted
//    icon; on the selected slot while obj +0x5d4 >= 0, a scrolling carousel of the records of
//    obj +0x21a8 (count +0x24a8; slots 2, 3: +0x2328 / +0x24ac), 0x30 bytes each, whose +0x2c is
//    negative or the slot.  Slots whose bit is set in g_15f5110 +0x324 are dimmed by 0.4.
//  * While obj +0x5d4 < 0: the records of lists A and B (A to the left from L +0x278, B to the right
//    from L +0x280), then for the 3 first of each a marker L +0x298 when the record's +0x14 is set,
//    with caption 0x1dc8558d on the current one unless stat 0x5245fa93 of g_15eed78 is at least 3.
void Unk_14c80a8::Draw(void* pBatch)
{
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pLayout = *(const uint8_t* const*)(pG + 0x28);
    const uint8_t* pL = *(const uint8_t* const*)(pG + 0x50);
    const uint8_t* pObj = *(const uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    // g_1526220 is declared as one float; the image indexes a float table there.
    const float alpha = *(const float*)(pObj + 0x5d0) *
                        (&g_1526220)[*(const uint32_t*)((const uint8_t*)g_15ffd00 + 0x508)];
    const Unk_Vec4f colA = {{1.0f, 1.0f, 1.0f, alpha}};
    const uint32_t* pListA = (const uint32_t*)LookupPointer(g_15dee08[0x32] != 0 ? 0xa5534057 : 0x2dc22ab2);
    const uint32_t* pListB = (const uint32_t*)LookupPointer(g_15dee08[0x32] != 0 ? 0x8152fdd8 : 0x41c3490e);
    const bool hasA = Hinv_ListHasRec(pListA, pObj);
    const bool hasB = Hinv_ListHasRec(pListB, pObj);
    const Unk_HudVec2* pL0 = (const Unk_HudVec2*)pL;
    const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pL + 0x260);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fd8e0

    // Frame quarters.
    const uint32_t lit1 = *(const uint32_t*)(pObj + 0x20);
    const uint32_t lit3 = *(const uint32_t*)(pObj + 0x78);
    const int32_t cur = *(const int32_t*)(pObj + 0x5d4);
    if (sub_0af9d10(&state, (void*)(pL + 8), NULL)) {
        Unk_Vec4f on, off;
        Hinv_Mul4(&on, &colA, (const Unk_Vec4f*)(pL + 0x38));
        Hinv_Mul4(&off, &colA, (const Unk_Vec4f*)(pL + 0x48));
        const Unk_HudRect* pRect = (const Unk_HudRect*)(pL + 0x18);
        Unk_HudQuad quad;
        sub_0af8100(&quad, pRect, pL0, hasA && cur < 0 ? &on : &off, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af8100(&quad, pRect, pL0, lit1 != 0 ? &on : &off, &white);
        sub_0af8420(&quad, pL0, 1.5707964f);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af8100(&quad, pRect, pL0, hasB && cur < 0 ? &on : &off, &white);
        sub_0af8420(&quad, pL0, 3.1415927f);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af8100(&quad, pRect, pL0, lit3 != 0 ? &on : &off, &white);
        sub_0af8420(&quad, pL0, 4.712389f);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Highlight of the selected slot.
    const uint32_t sel = *(const uint32_t*)(pObj + 0x12d0);
    Unk_HudVec2 selOff;
    const bool hasSel = Hinv_SlotOffset(pL, sel, *(const int32_t*)(pObj + 0x12d4), &selOff);
    const float v = *(const float*)(pObj + 0x5cc);
    const Unk_Vec4f colV = {{v, v, v, 1.0f}};
    if (hasSel) {
        Unk_HudVec2 pos;
        pos.x = selOff.x + pL0->x;
        pos.y = selOff.y + pL0->y;
        for (int n = 0; n < 4; ++n) {   // INFERRED loop: four unrolled copies (stride 0x50)
            const uint8_t* pP = pL + 0x58 + n * 0x50;
            if (!sub_0af9d10(&state, (void*)pP, NULL))
                continue;
            const Unk_NdHudLerp20 r = sub_0af7cb0((const Unk_NdHudLerp20*)(pP + 0x10),
                                                  (const Unk_NdHudLerp20*)(pP + 0x30), *(const float*)(pObj + 0x5cc));
            Unk_Vec4f col;
            Hinv_Mul4(&col, &colA, &r.m_color);
            Unk_HudVec2 p0;
            p0.x = r.m_pairs[1].x + pos.x;
            p0.y = r.m_pairs[1].y + pos.y;
            Unk_HudVec2 p1;
            p1.x = r.m_pairs[0].x + p0.x;
            p1.y = r.m_pairs[0].y + p0.y;
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            Unk_HudQuad quad;
            sub_0af8000(&quad, &p0, &p1, &col, &col, &uv0, &uv1, &colV);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    // Slots 0..3.
    const uint32_t* pCount = (const uint32_t*)(pObj + ((int32_t)sel < 2 ? 0x24a8 : 0x24ac));
    const uint8_t* pArr = pObj + ((int32_t)sel < 2 ? 0x21a8 : 0x2328);
    const uint32_t selMask = 1u << (sel & 31);
    const Unk_Vec4f* pColFull = (const Unk_Vec4f*)(pL + 0x1e8);
    const Unk_Vec4f* pColEmpty = (const Unk_Vec4f*)(pL + 0x1d8);
    const Unk_NdHudTextBox* pBoxFull = (const Unk_NdHudTextBox*)(pL + 0x1f8);
    const Unk_NdHudTextBox* pBoxEmpty = (const Unk_NdHudTextBox*)(pL + 0x228);
    const Unk_NdHudLerp20* pFitA = (const Unk_NdHudLerp20*)(pL + 0x198);
    const Unk_NdHudLerp20* pFitB = (const Unk_NdHudLerp20*)(pL + 0x1b8);
    const Unk_NdHudTextBox* pNoteBox = (const Unk_NdHudTextBox*)(pL + (sel < 2 ? 0x2e8 : 0x2b8));
    const Unk_Vec4f dim = {{0.4f, 0.4f, 0.4f, 0.4f}};   // rodata 0x10fd8f0
    for (uint64_t i = 0; i < 4; ++i) {
        Unk_HudVec2 off;
        Hinv_SlotOffset(pL, (uint32_t)i, 0, &off);
        if (i == sel && *(const int32_t*)(pObj + 0x5d4) >= 0) {
            // Carousel of the records that fit this slot; curPos is the list position of record
            // obj +0x5d4 (0 when it does not fit).
            const int64_t curRec = *(const int32_t*)(pObj + 0x5d4);
            const uint8_t* list[8];   // INFERRED: 8 entries (the stack slot ends at the next local)
            int32_t n = 0;
            int32_t curPos = 0;
            const uint8_t* pE = pArr;
            for (uint32_t k = 0; k < *pCount; ++k, pE += 0x30) {
                const int32_t s = *(const int32_t*)(pE + 0x2c);
                if (s < 0 || s == (int32_t)sel) {
                    if ((int64_t)k == curRec)
                        curPos = n;
                    list[n++] = pE;
                }
            }
            const int32_t half = n / 2;
            int32_t first = -half;
            int32_t last = n - half - 1;
            const int32_t timer = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
            float u = (float)(timer - *(const int32_t*)(pObj + 0x5d8)) / 300.0f / *(const float*)(pL + 0x358);
            u = Hinv_Min(Hinv_Max(u, 0.0f), 1.0f);
            u = u * 0.0f + (1.0f - u);
            u = Hinv_Min(Hinv_Max(u, 0.0f), 1.0f);
            const int32_t dir = *(const int32_t*)(pObj + 0x5e0);
            if (u > 0.0f) {
                if (dir > 0)
                    first -= 1;
                else
                    last += 1;
            }
            if (first <= last) {
                const float sh = (float)dir * u;
                Unk_HudVec2 shift;
                shift.x = pStep->x * sh;
                shift.y = pStep->y * sh;
                float f = (float)(timer - *(const int32_t*)(pObj + 0x5dc)) / 300.0f * 4.0f;
                f = Hinv_Min(Hinv_Max(f, 0.0f), 1.0f);
                f = f + (1.0f - f) * 0.0f;
                f = Hinv_Min(Hinv_Max(f, 0.0f), 1.0f);
                const Unk_Vec4f fade = {{1.0f, 1.0f, 1.0f, f}};
                Unk_Vec4f cA;
                Hinv_Mul4(&cA, &fade, (const Unk_Vec4f*)(pL + 0x348));
                for (int32_t j = first; j <= last; ++j) {
                    const uint8_t* pRec = list[(curPos + n + j) % n];
                    const uint32_t id = *(const uint32_t*)pRec;
                    const int32_t cnt = *(const int32_t*)(pRec + 4);
                    Unk_Vec4f col;
                    Hinv_Mul4(&col, &colA, cnt > 0 ? pColFull : pColEmpty);
                    float w = 1.0f - u;
                    if (j != 0)
                        w = dir + j == 0 ? u : 0.0f;
                    for (int c = 0; c < 4; ++c)
                        col.m[c] = col.m[c] * (cA.m[c] + (1.0f - cA.m[c]) * w);
                    if (u > 0.0f) {
                        if (dir > 0) {
                            if (j == first)
                                col.m[3] = col.m[3] * u;
                            else if (j == last)
                                col.m[3] = col.m[3] * (1.0f - u);
                        } else {
                            if (j == first)
                                col.m[3] = col.m[3] * (1.0f - u);
                            else if (j == last)
                                col.m[3] = col.m[3] * u;
                        }
                    }
                    if (*(const uint32_t*)(g_15f5110 + 0x324) & selMask)
                        Hinv_Mul4(&col, &col, &dim);
                    Unk_HudVec2 pos;
                    pos.x = ((shift.x + off.x) + (float)j * pStep->x) + pL0->x;
                    pos.y = ((shift.y + off.y) + (float)j * pStep->y) + pL0->y;
                    const uint8_t* pEntry = Hinv_FindEntry(pLayout, id);
                    if (pEntry == NULL)
                        continue;
                    sub_0af5c70(cnt > 0 ? pBoxFull : pBoxEmpty, &pos, col.m[3], "%d", cnt);
                    const Unk_NdHudLerp20 r = sub_0af7cb0(pFitA, pFitB, j != 0 ? 1.0f : u);
                    Hinv_DrawFitIcon(&state, pEntry, &pos, &r.m_pairs[0], &col);
                }
            }
            g_181e640 = false;
        } else {
            const uint8_t* pRec = pObj + i * 0x2c;
            const int32_t cnt = *(const int32_t*)(pRec + 0x28);
            const uint32_t id = *(const uint32_t*)(pRec + 0x20);
            Unk_Vec4f col;
            Hinv_Mul4(&col, &colA, cnt > 0 ? pColFull : pColEmpty);
            if ((*(const uint32_t*)(g_15f5110 + 0x324) >> i) & 1)
                Hinv_Mul4(&col, &col, &dim);
            Unk_HudVec2 pos;
            pos.x = off.x + pL0->x;
            pos.y = off.y + pL0->y;
            if (i == sel && *pCount != 0) {
                // Note when one of the slot's records has a negative +0x2c.
                bool neg = false;
                const uint32_t total = *pCount;
                for (uint64_t k = 0; k < total; ++k) {
                    if (*(const int32_t*)(pArr + k * 0x30 + 0x2c) < 0) {
                        neg = true;
                        break;
                    }
                }
                if (neg) {
                    const char* s = sub_0be50f0(&g_1a89460, 0x9b1e05bb);
                    sub_0af5c70(pNoteBox, &pos, alpha, s, s);
                }
            }
            const uint8_t* pEntry = Hinv_FindEntry(pLayout, id);
            if (pEntry != NULL) {
                sub_0af5c70(cnt > 0 ? pBoxFull : pBoxEmpty, &pos, alpha, "%d", cnt);
                const float t = *(const uint32_t*)(pObj + 0x12d0) == i ? *(const float*)(pObj + 0x5cc) : 1.0f;
                const Unk_NdHudLerp20 r = sub_0af7cb0(pFitA, pFitB, t);
                Hinv_DrawFitIcon(&state, pEntry, &pos, &r.m_pairs[0], &col);
            }
        }
    }

    if (*(const int32_t*)(pObj + 0x5d4) >= 0)
        return;

    // Records of lists A and B.  Both are indexed by k up to list A's count (as in the image).
    uint8_t maskA = 0;
    uint8_t maskB = 0;
    for (uint32_t k = 0; k < *pListA; ++k) {
        const uint8_t* pRec;
        const uint8_t* pEntry;
        uint32_t id = (*(const uint32_t* const*)(pListA + 2))[k];
        pRec = Hinv_FindRec(pObj, id);
        if (pRec != NULL) {
            id = *(const uint32_t*)pRec;
            if (*(pRec + 0x14) != 0)
                maskA = (uint8_t)(maskA | (1u << (k & 31)));
            pEntry = Hinv_FindEntry(pLayout, id);
            if (pEntry != NULL) {
                const Unk_HudVec2* p278 = (const Unk_HudVec2*)(pL + 0x278);
                Unk_HudVec2 pos;
                pos.x = (p278->x - (float)k * pStep->x) + pL0->x;
                pos.y = (p278->y - (float)k * pStep->y) + pL0->y;
                const int32_t cnt = *(const int32_t*)(pRec + 8);
                Unk_Vec4f col;
                Hinv_Mul4(&col, &colA, cnt > 0 ? pColFull : pColEmpty);
                for (uint64_t s = 0; s < *(const uint32_t*)(g_15f5110 + 0x320); ++s) {
                    if (*(const uint32_t*)(g_15f5110 + 0x300 + s * 4) == id) {
                        Hinv_Mul4(&col, &col, &dim);
                        break;
                    }
                }
                sub_0af5c70(cnt > 0 ? pBoxFull : pBoxEmpty, &pos, alpha, "%d", cnt);
                const float t = *(const int32_t*)(pObj + 0x12d4) == (int32_t)~k ? *(const float*)(pObj + 0x5cc) : 1.0f;
                const Unk_NdHudLerp20 r = sub_0af7cb0(pFitA, pFitB, t);
                Hinv_DrawFitIcon(&state, pEntry, &pos, &r.m_pairs[0], &col);
            }
        }
        id = (*(const uint32_t* const*)(pListB + 2))[k];
        pRec = Hinv_FindRec(pObj, id);
        if (pRec == NULL)
            continue;
        id = *(const uint32_t*)pRec;
        if (*(pRec + 0x14) != 0)
            maskB = (uint8_t)(maskB | (1u << (k & 31)));
        pEntry = Hinv_FindEntry(pLayout, id);
        if (pEntry == NULL)
            continue;
        const Unk_HudVec2* p280 = (const Unk_HudVec2*)(pL + 0x280);
        Unk_HudVec2 pos;
        pos.x = ((float)k * pStep->x + p280->x) + pL0->x;
        pos.y = ((float)k * pStep->y + p280->y) + pL0->y;
        const int32_t cnt = *(const int32_t*)(pRec + 8);
        Unk_Vec4f col;
        Hinv_Mul4(&col, &colA, cnt > 0 ? pColFull : pColEmpty);
        for (uint64_t s = 0; s < *(const uint32_t*)(g_15f5110 + 0x320); ++s) {
            if (*(const uint32_t*)(g_15f5110 + 0x300 + s * 4) == id) {
                Hinv_Mul4(&col, &col, &dim);
                break;
            }
        }
        sub_0af5c70(cnt > 0 ? pBoxFull : pBoxEmpty, &pos, alpha, "%d", cnt);
        const float t = *(const int32_t*)(pObj + 0x12d4) == (int32_t)(k + 1) ? *(const float*)(pObj + 0x5cc) : 1.0f;
        const Unk_NdHudLerp20 r = sub_0af7cb0(pFitA, pFitB, t);
        Hinv_DrawFitIcon(&state, pEntry, &pos, &r.m_pairs[0], &col);
    }

    // Markers of the first three records of each list whose +0x14 is set.
    if ((uint8_t)(maskA | maskB) == 0)
        return;
    if (!sub_0af9d10(&state, (void*)(pL + 0x288), NULL))
        return;
    int32_t stat = 0;
    sub_04f4990(g_15eed78, &stat, 0x5245fa93);
    const Unk_HudColorRect* pMark = (const Unk_HudColorRect*)(pL + 0x298);
    const Unk_NdHudTextBox* pMarkBox = (const Unk_NdHudTextBox*)(pL + 0x318);
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    for (uint32_t i = 0; i < 3; ++i) {   // the image has one copy of the loop per value of stat < 3
        if ((maskA >> i) & 1) {
            const float f = (float)(i + 1);
            Unk_HudVec2 off;
            off.x = pL0->x - f * pStep->x;
            off.y = pL0->y - f * pStep->y;
            Unk_HudQuad quad;
            sub_0af8320(&quad, pMark, &off, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            if (stat < 3 && *(const int32_t*)(pObj + 0x12d4) == (int32_t)~i) {
                const char* s = sub_0be50f0(&g_1a89460, 0x1dc8558d);
                sub_0af5c70(pMarkBox, &off, alpha, s, s);
            }
        }
        if (maskB & (1u << i)) {
            const float f = (float)(i + 1);
            Unk_HudVec2 off;
            off.x = f * pStep->x + pL0->x;
            off.y = f * pStep->y + pL0->y;
            Unk_HudQuad quad;
            sub_0af8320(&quad, pMark, &off, &colA, &uv0, &uv1, &white);
            sub_0af9970(&state, &quad, 1.0f);
            if (stat < 3 && *(const int32_t*)(pObj + 0x12d4) == (int32_t)(i + 1)) {
                const char* s = sub_0be50f0(&g_1a89460, 0x1dc8558d);
                sub_0af5c70(pMarkBox, &off, alpha, s, s);
            }
        }
    }
    sub_0af9ab0(&state, false);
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
