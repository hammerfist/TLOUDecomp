// tu_0610.cpp
//
// TU 610 (0x616da0..0x6189f5, 13 functions, all reconstructed here).  Reconstruction by render-50;
// the draw slot 0x6172a0 by render-81.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 608 and TU 611, HUD element TUs used by hud.cpp, TU 606).
//
// One HUD element, Unk_Hud14c7b80 (unk/render.h), and helpers without callers in the image
// (out-of-line copies of inline helpers): horizontal scaling of HUD quads and rectangles, a
// per-language offset lookup, and a substring swap used by the draw.  Names are placeholders;
// roles INFERRED.
//
// The draw slot 0x6172a0 (render-81) is the photo-mode overlay: it reads the photo-mode manager
// g_158bf10 (photo-mode-manager.cpp, TU 370) and the layout record LookupPointer(0x9353ed16) at byte
// offsets +0x978..+0xf98 (the language offsets of sub_0617020 belong to the sub-record at +0x978).
// It inlines sub_0617020, sub_0616ed0, sub_0616f50 and sub_0616fe0, which the source calls here.
// UNRESOLVED: the roles of the manager fields and of the photo-mode modes 0..8; the size of the
// number buffer (num).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <stdio.h>

#include "unk/game-hud.h"   // sub_0af9ce0
#include "unk/render.h"     // Unk_Hud14c7b80, Unk_HudQuad, Unk_HudColorRect, sub_0af8210, sub_0af8320,
                            // g_158bf10, sub_02f0b00 / sub_02f0b90 / sub_02f44b0 (render-81)
#include "unk/script.h"     // LookupPointer
#include "unk/startup.h"    // g_1524a70
#include "unk/text.h"       // g_1a89630, g_1a89460, sub_0be50f0, sub_0be51e0, sub_0bea700

// FILE-LOCAL INFERRED views (only this TU touches them).
// 0x30-byte rectangle passed and returned by value; +0x00 and +0x08 are scaled [V 0x616fe0].
struct Unk_Tu610Rect30
{
    float   m_w;                        // +0x00
    float   m_h;
    float   m_x;                        // +0x08
    float   m_y;
    uint8_t m_10[0x20];
};
// Object holding one offset per language at +0x580 [V 0x617020]; its type is UNRESOLVED.
struct Unk_Tu610LangOffsets
{
    uint8_t     pad_00[0x580];
    Unk_HudVec2 m_offsets[21];          // +0x580 indexed by Unk_LanguageInfo::m_id
};

// @func 0x00616da0
void Unk_Hud14c7b80::vf_10()
{
}

// @func 0x00616db0
void sub_0616db0(float* p, float s)
{
    *p *= s;
}

// @func 0x00616dc0
// The quad is a non-trivial by-value argument (passed by address); the x of each corner is scaled
// and the quad returned.  [V]
Unk_HudQuad sub_0616dc0(Unk_HudQuad quad, float s)
{
    quad.m_verts[0].m_pos[0] *= s;
    quad.m_verts[1].m_pos[0] *= s;
    quad.m_verts[2].m_pos[0] *= s;
    quad.m_verts[3].m_pos[0] *= s;
    return quad;
}

// Size and position of a HUD rectangle, the first 16 bytes of Unk_HudRect.
struct Unk_HudSizePos
{
    float m_w, m_h;     // +0x00
    float m_x, m_y;     // +0x08
};

// @func 0x00616ed0
// Builds a quad from a colour rectangle with its width and x scaled by s; texcoords (0,0)-(1,1),
// second colour white.  The order of the pointer/vector/float arguments is INFERRED (the registers
// do not fix it).
Unk_HudQuad sub_0616ed0(const Unk_Vec4f* pColor, Unk_HudVec2 offset, float s, Unk_HudColorRect rect)
{
    rect.m_x = s * rect.m_x;
    rect.m_w = s * rect.m_w;
    // Q14: texcoords set one member at a time, x then y of both (the original stores the four
    // floats separately in this order; brace-initialised they merge into two qword stores).
    Unk_HudVec2 uv0, uv1;
    uv0.x = 0.0f;
    uv1.x = 1.0f;
    uv0.y = 0.0f;
    uv1.y = 1.0f;
    Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8320(&quad, &rect, &offset, pColor, &uv0, &uv1, &color1);
    return quad;
}

// @func 0x00616f50
// Same with a plain rectangle (size and position, the 16 bytes sub_0af8210 reads of its rectangle)
// passed by value in two vector registers and scaled in place; the texcoords go separately.
// Argument order INFERRED as above.
Unk_HudQuad sub_0616f50(const Unk_Vec4f* pColor, Unk_HudSizePos rect, Unk_HudVec2 offset, float s)
{
    rect.m_x = s * rect.m_x;
    rect.m_w = s * rect.m_w;
    // Q14: texcoords set one member at a time, x then y of both (as in sub_0616ed0).
    Unk_HudVec2 uv0, uv1;
    uv0.x = 0.0f;
    uv1.x = 1.0f;
    uv0.y = 0.0f;
    uv1.y = 1.0f;
    Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    // The leading size/position part of Unk_HudRect; sub_0af8210 reads nothing past it.
    sub_0af8210(&quad, (const Unk_HudRect*)&rect, &offset, pColor, &uv0, &uv1, &color1);
    return quad;
}

// @func 0x00616fe0
Unk_Tu610Rect30 sub_0616fe0(Unk_Tu610Rect30 rect, float s)
{
    rect.m_w = s * rect.m_w;
    rect.m_x = s * rect.m_x;
    return rect;
}

// @func 0x00617020
// Offset for the language of category 1 (g_1a89630.m_current[1]); ids above 20 use entry 0.  [V]
Unk_HudVec2 sub_0617020(const Unk_Tu610LangOffsets* p)
{
    switch (g_1a89630.m_languages[g_1a89630.m_current[1]].m_id)
    {
    case 0:  return p->m_offsets[0];   // own jump-table entry (table 0..20) [V]
    case 1:  return p->m_offsets[1];
    case 2:  return p->m_offsets[2];
    case 3:  return p->m_offsets[3];
    case 4:  return p->m_offsets[4];
    case 5:  return p->m_offsets[5];
    case 6:  return p->m_offsets[6];
    case 7:  return p->m_offsets[7];
    case 8:  return p->m_offsets[8];
    case 9:  return p->m_offsets[9];
    case 10: return p->m_offsets[10];
    case 11: return p->m_offsets[11];
    case 12: return p->m_offsets[12];
    case 13: return p->m_offsets[13];
    case 14: return p->m_offsets[14];
    case 15: return p->m_offsets[15];
    case 16: return p->m_offsets[16];
    case 17: return p->m_offsets[17];
    case 18: return p->m_offsets[18];
    case 19: return p->m_offsets[19];
    case 20: return p->m_offsets[20];
    default: return p->m_offsets[0];
    }
}

// @func 0x00617150
// When the game interface's +0x2f4c option is set (joypad.cpp: INFERRED swap-sticks option), every
// occurrence of a in s (at most eight) is overwritten with b and every occurrence of b with a,
// copying strlen(a) bytes each time.  strlen(a) is taken before s is tested for NULL.  [V]
void sub_0617150(char* s, const char* a, const char* b)
{
    const uint8_t* game = (const uint8_t*)g_1524a70.field_00;
    if (*(const int32_t*)(game + 0x2f4c) == 0)
        return;
    const size_t len = strlen(a);
    if (s == NULL)
        return;
    char* pA[8];
    char* pB[8];
    int64_t nA = 0;
    int64_t nB = 0;
    for (char* p = strstr(s, a); p != NULL; )
    {
        pA[nA++] = p;
        p = strstr(p + 1, a);
        if (nA > 7)
            break;
    }
    for (char* p = strstr(s, b); p != NULL; )
    {
        pB[nB++] = p;
        p = strstr(p + 1, b);
        if (nB > 7)
            break;
    }
    for (int32_t i = 0; i < (int32_t)nA; ++i)
        memcpy(pA[i], b, (int32_t)len);
    for (int32_t i = 0; i < (int32_t)nB; ++i)
        memcpy(pB[i], a, (int32_t)len);
}

// INFERRED helpers for the draw below (each sequence is inlined at every use in the image).
// A layout text box (0x30 bytes) with x and width scaled by s, as sub_0616fe0 does.
static inline void Tu610_Text(const uint8_t* pBox, const Unk_HudVec2* pOff, float s, float alpha, const char* fmt,
                              const char* text)
{
    Unk_Tu610Rect30 box = sub_0616fe0(*(const Unk_Tu610Rect30*)pBox, s);
    sub_0af5c70((const Unk_NdHudTextBox*)&box, pOff, alpha, fmt, text);
}
// The same for a box followed by its common-db text id (the text is also the format string).
static inline void Tu610_IdText(const uint8_t* pBox, uint32_t id, const Unk_HudVec2* pOff, float s, float alpha)
{
    Unk_Tu610Rect30 box = sub_0616fe0(*(const Unk_Tu610Rect30*)pBox, s);
    const char* text = sub_0be50f0(&g_1a89460, id);
    sub_0af5c70((const Unk_NdHudTextBox*)&box, pOff, alpha, text, text);
}
static inline uint32_t Tu610_U32(const uint8_t* p, uint32_t off)
{
    return *(const uint32_t*)(p + off);
}
static inline float Tu610_F32(const uint8_t* p, uint32_t off)
{
    return *(const float*)(p + off);
}

// @func 0x006172a0
// Slot +0x18: the photo-mode overlay.  pMgr is the photo-mode manager g_158bf10 (photo-mode-manager.cpp,
// TU 370; fields read by byte offset, roles UNRESOLVED) and pLayout the record LookupPointer(0x9353ed16)
// (byte offsets; this TU reads +0x978..+0xf98).  Order: a full-screen quad (1280 x 720, alpha
// pMgr +0x188) with the material 0xf518a1aa and the manager texture (sub_02f44b0; the draw returns
// when that texture pair cannot be bound); with byte +0x1f8 a backing quad and three texts at
// offset 0; then, only with byte +0xd9, the panel at the per-language position (layout +0x978, x
// moved left by (scale - 1) * width of +0xa94): fixed texts, backing quads, a mode title (mode =
// i32 +0x78, list +0xcd0 / +0xcd8), one or two value lines chosen by mode (|LA| / |RA| swapped by
// sub_0617150) and a mode footer.  Text alpha is layout +0xce0 or +0xce4 (sub_02f0b00).  [V]
void Unk_Hud14c7b80::Draw(void* pBatch)
{
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    uint8_t* pMgr = g_158bf10;
    const int32_t mode = *(const int32_t*)(pMgr + 0x78);
    const float textAlpha = *(const float*)(sub_02f0b00(pMgr, mode, false) ? pLayout + 0xce0 : pLayout + 0xce4);

    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    // Full-screen quad, texcoords flipped vertically.
    {
        const Unk_HudVec2 p0 = {0.0f, 0.0f};
        const Unk_HudVec2 p1 = {1280.0f, 720.0f};
        const Unk_HudVec2 uv0 = {0.0f, 1.0f};
        const Unk_HudVec2 uv1 = {1.0f, 0.0f};
        const Unk_Vec4f top = {{1.0f, 1.0f, 1.0f, *(const float*)(pMgr + 0x188)}};
        const Unk_Vec4f bottom = top;
        const Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &top, &bottom, &uv0, &uv1, &color1);
        void* pTex = sub_02f44b0(pMgr);
        if (pTex != NULL)
        {
            if (!sub_0af9ce0(&state, sub_0af6920(sub_0af54e0(0xf518a1aa, 0)), pTex, NULL))
                return;
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    // Horizontal scale for the current language (sub_0617020 on the record at layout +0x978).
    const float s = sub_0617020((const Unk_Tu610LangOffsets*)(pLayout + 0x978)).x;
    Unk_HudVec2 pos = *(const Unk_HudVec2*)(pLayout + 0x978);
    const float grow = s + -1.0f;
    pos.x = pos.x - (0.0f > grow ? 0.0f : grow) * Tu610_F32(pLayout, 0xa94);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};

    if (pMgr[0x1f8] != 0)
    {
        const bool swap = pMgr[0x1f9] != 0;
        if (sub_0af9d10(&state, (void*)(pLayout + 0xe18), NULL))
        {
            const Unk_HudVec2 zero = {0.0f, 0.0f};
            const Unk_HudVec2 uv0 = {0.0f, 0.0f};
            const Unk_HudVec2 uv1 = {1.0f, 1.0f};
            const Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, (const Unk_HudColorRect*)(pLayout + 0xe28), &zero, &white, &uv0, &uv1, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
        Unk_HudVec2 off0 = {0.0f, 0.0f};
        const char* t0 = sub_0be50f0(&g_1a89460, Tu610_U32(pLayout, 0xdac));
        float alphaC = 1.0f;
        sub_0af5c70((const Unk_NdHudTextBox*)(pLayout + 0xd7c), &off0, 1.0f, t0, t0);
        const float dim = Tu610_F32(pLayout, 0xce4);
        Unk_HudVec2 off1 = {0.0f, 0.0f};
        const char* t1 = sub_0be50f0(&g_1a89460, Tu610_U32(pLayout, 0xde0));
        float alphaB = dim;
        if (swap)
        {
            alphaB = 1.0f;
            alphaC = dim;
        }
        sub_0af5c70((const Unk_NdHudTextBox*)(pLayout + 0xdb0), &off1, alphaB, t1, t1);
        Unk_HudVec2 off2 = {0.0f, 0.0f};
        const char* t2 = sub_0be50f0(&g_1a89460, Tu610_U32(pLayout, 0xe14));
        sub_0af5c70((const Unk_NdHudTextBox*)(pLayout + 0xde4), &off2, alphaC, t2, t2);
    }
    if (pMgr[0xd9] == 0)
        return;

    Tu610_IdText(pLayout + 0x980, Tu610_U32(pLayout, 0x9b0), &pos, s, 1.0f);
    Tu610_IdText(pLayout + 0x9b4, Tu610_U32(pLayout, 0x9e4), &pos, s, 1.0f);
    Tu610_IdText(pLayout + 0x9e8, Tu610_U32(pLayout, 0xa18), &pos, s, 1.0f);
    Tu610_IdText(pLayout + 0xa1c, Tu610_U32(pLayout, 0xa4c), &pos, s, 1.0f);
    if (pMgr[0x6b] != 0)
        Tu610_IdText(pLayout + 0xa50, Tu610_U32(pLayout, 0xa80), &pos, s, 1.0f);

    if (sub_0af9d10(&state, (void*)(pLayout + 0xa84), NULL))
    {
        const uint8_t* pRect = pMgr[0x6b] != 0 ? pLayout + 0xab4 : pLayout + 0xa94;
        Unk_HudQuad quad = sub_0616ed0(&white, pos, s, *(const Unk_HudColorRect*)pRect);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    const Unk_Vec4f barColor = *(const Unk_Vec4f*)(pLayout + 0xae4);
    if (sub_0af9d10(&state, (void*)(pLayout + 0xad4), NULL))
    {
        Unk_HudQuad quad = sub_0616f50(&barColor, *(const Unk_HudSizePos*)(pLayout + 0xaf4), pos, s);
        sub_0af9970(&state, &quad, 1.0f);
        quad = sub_0616f50(&barColor, *(const Unk_HudSizePos*)(pLayout + 0xb04), pos, s);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    Tu610_IdText(pLayout + 0xb14, Tu610_U32(pLayout, 0xb44), &pos, s, 1.0f);
    if (sub_0af9d10(&state, (void*)(pLayout + 0xc6c), NULL))
    {
        Unk_HudQuad quad = sub_0616ed0(&white, pos, s, *(const Unk_HudColorRect*)(pLayout + 0xc7c));
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    // Mode title, with a suffix (text 0xb1d57312 / 0xc8c4fc5e by a manager flag) in modes 2 and 5.
    char suffix[0x20];
    suffix[0] = 0;
    bool twoValues = false;   // mode 5: two extra value lines below
    bool hasSuffix = false;
    const uint8_t* pFlag = NULL;
    if (mode == 2)
    {
        pFlag = pMgr + 0x19d;
    }
    else if (mode == 5)
    {
        pFlag = pMgr + 0x1ec;
        twoValues = true;
    }
    if (pFlag != NULL)
    {
        // The text is the format string (no arguments), as in the image.
        snprintf(suffix, 0x20, sub_0be50f0(&g_1a89460, *pFlag != 0 ? 0xb1d57312u : 0xc8c4fc5eu));
        hasSuffix = true;
    }
    if (mode >= 0 && mode < *(const int32_t*)(pLayout + 0xcd0))
    {
        const uint32_t* pIds = *(const uint32_t* const*)(pLayout + 0xcd8);
        Unk_Tu610Rect30 box = sub_0616fe0(*(const Unk_Tu610Rect30*)(pLayout + 0xc9c), s);
        const char* text = sub_0be50f0(&g_1a89460, pIds[mode]);
        sub_0af5c70((const Unk_NdHudTextBox*)&box, &pos, textAlpha, text, text);
    }

    // Value lines (buf1, and buf2 when lines == 2).  INFERRED buffer size for num (0x10 is passed
    // to sub_0bea700; sprintf has no bound).
    char buf1[0x100];
    char buf2[0x100];
    char num[0x20];
    char num2[0x10];
    int32_t lines = 1;
    buf2[0] = 0;
    buf1[0] = 0;
    switch (mode)
    {
    case 3:
    {
        const uint8_t* pList = *(const uint8_t* const*)(pLayout + 0xd28);
        snprintf(buf1, 0x100,
                 sub_0be50f0(&g_1a89460, *(const uint32_t*)(pList + (int64_t)*(const int32_t*)(pMgr + 0x1d0) * 8)));
        sprintf(num, "%.0f", (double)(*(const float*)(pMgr + 0x1e0) * 100.0f));
        sub_0be51e0(&g_1a89460, buf2, 0x100, Tu610_U32(pLayout, 0xd18), num, NULL, NULL);
        lines = 2;
        break;
    }
    case 4:
    {
        const uint8_t* pList = *(const uint8_t* const*)(pLayout + 0xd00);
        uint32_t id = *(const uint32_t*)(pList + (int64_t)*(const int32_t*)(pMgr + 0x158) * 0x18);
        if (id == 0xbf38d339 || id == 0xb7c4d715)
            id = 0xabec669f;
        snprintf(buf1, 0x100, sub_0be50f0(&g_1a89460, id));
        break;
    }
    case 6:
        sprintf(num, "%.0f", (double)(*(const float*)(pMgr + 0x18c) * 100.0f));
        sub_0be51e0(&g_1a89460, buf1, 0x100, Tu610_U32(pLayout, 0xd08), num, NULL, NULL);
        break;
    case 7:
    {
        float v = *(const float*)(pMgr + 0x194);
        v = v > 0.0f ? v : 0.0f;
        v = v < 1.0f ? v : 1.0f;
        sprintf(num, "%.0f", (double)(v * 100.0f));
        sub_0be51e0(&g_1a89460, buf1, 0x100, Tu610_U32(pLayout, 0xd0c), num, NULL, NULL);
        break;
    }
    default:
        break;
    }
    if (mode == 2)
    {
        sub_0bea700(num, 0x10, *(const float*)(pMgr + 0x1b0), 1);
        sub_0be51e0(&g_1a89460, buf1, 0x100, Tu610_U32(pLayout, 0xd68), num, NULL, NULL);
        sub_0bea700(num2, 0x10, sub_02f0b90(pMgr), 1);
        sub_0be51e0(&g_1a89460, buf2, 0x100, Tu610_U32(pLayout, 0xd6c), num2, NULL, NULL);
        lines = 2;
    }
    else if (mode == 0)
    {
        snprintf(buf1, 0x100, sub_0be50f0(&g_1a89460, Tu610_U32(pLayout, 0xd74)));
        snprintf(buf2, 0x100, sub_0be50f0(&g_1a89460, Tu610_U32(pLayout, 0xd78)));
        lines = 2;
    }
    else if (mode == 1)
    {
        sub_0bea700(num, 0x10, *(const float*)(pMgr + 0x148), 1);
        sub_0be51e0(&g_1a89460, buf1, 0x100, Tu610_U32(pLayout, 0xd70), num, NULL, NULL);
    }
    if (twoValues)
    {
        sprintf(num, "%.2f", (double)*(const float*)(pMgr + 0x1f4));
        sub_0be51e0(&g_1a89460, buf1, 0x100, Tu610_U32(pLayout, 0xd38), num, NULL, NULL);
        sprintf(num, "%.0f", (double)(*(const float*)(pMgr + 0x1f0) * 100.0f));
        sub_0be51e0(&g_1a89460, buf2, 0x100, Tu610_U32(pLayout, 0xd34), num, NULL, NULL);
        lines = 2;
    }
    if (mode == 8)
    {
        uint32_t id;
        switch (*(const int32_t*)(pMgr + 0xe0))
        {
        case 1:  id = 0x35d644db; break;
        case 2:  id = 0x85346f1c; break;
        case 3:  id = 0x43a2b993; break;
        case 4:  id = 0x8080057b; break;
        default: id = 0x8db98d15; break;
        }
        const char* text = sub_0be50f0(&g_1a89460, id);
        sub_0be51e0(&g_1a89460, buf1, 0x100, 0x10ad5bcc, text != NULL ? text : "", NULL, NULL);
    }
    if (hasSuffix)
    {
        const int32_t len = (int32_t)strlen(buf1);
        // Original: the bound passed is 0x100 whatever the offset (kept).
        if (len <= 0xff)
            snprintf(buf1 + len, 0x100, "  %s", suffix);
    }
    const uint8_t* pBox1 = lines == 1 ? pLayout + 0xbdc : pLayout + 0xc0c;
    sub_0617150(buf1, "|LA|", "|RA|");
    Tu610_Text(pBox1, &pos, s, textAlpha, "%s", buf1);
    if (lines >= 2)
    {
        sub_0617150(buf2, "|LA|", "|RA|");
        Tu610_Text(pLayout + 0xc3c, &pos, s, textAlpha, "%s", buf2);
    }
    if (mode == 8 || mode == 4 || mode == 5 || mode == 2 || mode == 3)
    {
        const uint8_t* pBox = lines == 1 ? pLayout + 0xb48 : pLayout + 0xb78;
        Tu610_IdText(pBox, Tu610_U32(pLayout, 0xbd8), &pos, s, 1.0f);
    }
}

// @func 0x006189a0
void Unk_Hud14c7b80::vf_30(void* p)
{
}

// @func 0x006189b0
Unk_Hud14c7b80::Unk_Hud14c7b80()
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0xffffffffu;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
}

// @func 0x006189f0 sym=_ZN14Unk_Hud14c7b80D0Ev
// @func 0x006189e0 sym=_ZN14Unk_Hud14c7b80D2Ev
Unk_Hud14c7b80::~Unk_Hud14c7b80()
{
}
