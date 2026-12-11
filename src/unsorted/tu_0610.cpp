// tu_0610.cpp
//
// TU 610 (0x616da0..0x6189f5, 13 functions; 12 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 608 and TU 611, HUD element TUs used by hud.cpp, TU 606).
//
// One HUD element, Unk_Hud14c7b80 (unk/render.h), and helpers without callers in the image
// (out-of-line copies of inline helpers): horizontal scaling of HUD quads and rectangles, a
// per-language offset lookup, and a substring swap used by the draw.  Names are placeholders;
// roles INFERRED.
//
// Not reconstructed (claim released): 0x6172a0 (5874 bytes), the draw slot; it reads the layout
// record at LookupPointer(0x9353ed16), which has no layout yet.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/render.h"     // Unk_Hud14c7b80, Unk_HudQuad, Unk_HudColorRect, sub_0af8210, sub_0af8320
#include "unk/startup.h"    // g_1524a70
#include "unk/text.h"       // g_1a89630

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

// @func 0x00616ed0
// Builds a quad from a colour rectangle with its width and x scaled by s; texcoords (0,0)-(1,1),
// second colour white.  The order of the pointer/vector/float arguments is INFERRED (the registers
// do not fix it).
Unk_HudQuad sub_0616ed0(const Unk_Vec4f* pColor, Unk_HudVec2 offset, float s, Unk_HudColorRect rect)
{
    rect.m_x = s * rect.m_x;
    rect.m_w = s * rect.m_w;
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8320(&quad, &rect, &offset, pColor, &uv0, &uv1, &color1);
    return quad;
}

// @func 0x00616f50
// Same with a plain rectangle given as size and position (only those 16 bytes are written; the
// texcoord members of the rectangle are left unset as in the original, which passes the texcoords
// separately).  Argument order INFERRED as above.
Unk_HudQuad sub_0616f50(const Unk_Vec4f* pColor, Unk_HudVec2 size, Unk_HudVec2 pos, Unk_HudVec2 offset, float s)
{
    Unk_HudRect rect;
    rect.m_w = s * size.x;
    rect.m_h = size.y;
    rect.m_x = s * pos.x;
    rect.m_y = pos.y;
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8210(&quad, &rect, &offset, pColor, &uv0, &uv1, &color1);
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
