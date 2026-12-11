// Reconstruction of TU 1352 (0xba5320..0xba6115, 10 functions): the bitmap font (BMFont text
// format) loader and its glyph / kerning lookups.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (no assert); its strings are the BMFont keywords
// and formats ("common lineHeight=%i base=%i ...", "char id=%i ...", "kerning first=%i ...")
// and "Failed to load font: %s\n".  It follows TU 1351 and precedes TU 1353;
// db/curated/tu_modules.csv gives ndlib/render/util (neighbour interpolation, medium).  The
// file name stays tu_1352.cpp (src/unsorted/AGENTS.md).
//
// The font object is 0x30 bytes (operator new(0x30) in 0xba55e0 and its callers): a sorted
// glyph table, a sorted kerning table and a few 16-bit metrics.  g_1a7bc10[] (unk/movie.h)
// holds the fonts by index, each created on first use with allocator context 0x13.
// sub_0ba56b0 (callers $cmd::reloadfont and GameInitInternal) fills a font from
// "<dir>/data/fonts/<name>"; its tables come from allocator context 0x13 and are never freed
// here.
//
// 0xba5500 and 0xba5510 are a bare `ret`: 0xba5500 is called after every operator new(0x30)
// of a font (unk/movie.h calls it the constructor); 0xba5510 has no caller (INFERRED: the
// destructor).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"       // g_1524a70, PushAllocator, PopAllocator, sub_0c812c0, sub_0c84a70
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/ndlib-io.h"      // Unk_FileSystem, Unk_FileStat
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/movie.h"         // g_1a7bc10, sub_0ba5500, sub_0ba5520
#include "unk/render.h"        // MsgSetThreadChannel

// @func 0x00ba5320 sym=_ZL11sub_0ba5320PcmPKcz
// @func 0x00ba53e0 sym=_ZL11sub_0ba53e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba5320, sub_0ba53e0)

// Glyph record, 0x16 bytes [V 0xba5d61]; the fields are the BMFont "char" values in sscanf
// order.  Only TU 1352 and its callers read it.
struct Unk_FontGlyph
{
    uint16_t m_id;          // +0x00 character code (sort key)
    uint16_t m_x;           // +0x02
    uint16_t m_y;           // +0x04
    uint16_t m_width;       // +0x06
    uint16_t m_height;      // +0x08
    uint16_t m_xoffset;     // +0x0a
    uint16_t m_yoffset;     // +0x0c
    uint16_t m_xadvance;    // +0x0e xadvance + extra advance (see sub_0ba56b0)
    uint16_t m_page;        // +0x10
    uint8_t  m_chnl[4];     // +0x12 0xff in the byte of the channel (4, 2, 1, other)
} __attribute__((packed));

// Kerning pair, 8 bytes [V 0xba6004]: (first << 16) | second, then the amount.
struct Unk_FontKerning
{
    uint32_t m_key;
    float    m_amount;
};

// The font object, 0x30 bytes [V].
struct Unk_Font
{
    Unk_FontGlyph*   m_glyphs;       // +0x00
    int32_t          m_numGlyphs;    // +0x08
    uint8_t          pad_0c[4];
    Unk_FontKerning* m_kernings;     // +0x10
    int32_t          m_numKernings;  // +0x18
    uint16_t         m_1c;           // +0x1c lineHeight + spacing y
    uint16_t         m_1e;           // +0x1e set to 0
    uint16_t         m_20;           // +0x20 lineHeight, then the height of the first glyph with a width
    uint16_t         m_22;           // +0x22 largest glyph width
    uint16_t         m_24;           // +0x24 smallest glyph width
    uint16_t         m_26;           // +0x26 scaleW
    uint16_t         m_28;           // +0x28 scaleH
    uint8_t          pad_2a[6];
};

// @func 0x00ba5500
// Empty [V]; called after each operator new(0x30) of a font.
void sub_0ba5500(void* self)
{
    (void)self;
}

// @func 0x00ba5510
// Empty [V]; no caller.  Argument UNRESOLVED.
void sub_0ba5510(void* self)
{
    (void)self;
}

// Binary search of the glyph table by code [V 0xba5520, inlined in 0xba55e0].
static inline const Unk_FontGlyph* Font_FindGlyph(const Unk_Font* pFont, uint32_t code)
{
    int32_t lo = 0;
    int32_t hi = pFont->m_numGlyphs - 1;
    while (lo <= hi)
    {
        const int32_t mid = (lo + hi) / 2;
        const Unk_FontGlyph* pGlyph = &pFont->m_glyphs[mid];
        if (pGlyph->m_id < code)
            lo = mid + 1;
        else if (pGlyph->m_id > code)
            hi = mid - 1;
        else
            return pGlyph;
    }
    return NULL;
}

// @func 0x00ba5520
const void* sub_0ba5520(const void* font, uint32_t code)
{
    return Font_FindGlyph((const Unk_Font*)font, code);
}

// @func 0x00ba5590
// Kerning amount between two characters, 0 when the pair is absent [V].  Caller sub_0bad240.
float sub_0ba5590(const Unk_Font* pFont, uint32_t first, uint32_t second)
{
    const uint32_t key = (first << 16) | second;
    int32_t lo = 0;
    int32_t hi = pFont->m_numKernings - 1;
    while (lo <= hi)
    {
        const int32_t mid = (lo + hi) / 2;
        const Unk_FontKerning* pPair = &pFont->m_kernings[mid];
        if (pPair->m_key < key)
            lo = mid + 1;
        else if (pPair->m_key > key)
            hi = mid - 1;
        else
            return pPair->m_amount;
    }
    return 0.0f;
}

// @func 0x00ba55e0
// Advance of character c in font fontIndex; 0 for control characters (c < 0x20) and missing
// glyphs.  Creates the font object on first use.  The glyph is searched with c sign-extended
// from its low byte [V movsx 0xba563d].  No caller in the image.
uint32_t sub_0ba55e0(uint32_t fontIndex, int32_t c)
{
    if (c < 0x20)
        return 0;
    void*& font = g_1a7bc10[fontIndex];
    if (font == NULL)
    {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x13;
        PushAllocator(&ctx, "", 0, "");
        void* p = operator new(0x30);
        sub_0ba5500(p);
        font = p;
        PopAllocator();
    }
    const Unk_FontGlyph* pGlyph = Font_FindGlyph((const Unk_Font*)font, (uint32_t)(int32_t)(char)c);
    if (pGlyph == NULL)
        return 0;
    return pGlyph->m_xadvance;
}

// Compare functions for qsort (never 0).
// @func 0x00ba60e0
static int sub_0ba60e0(const void* a, const void* b)
{
    return (((const Unk_FontKerning*)a)->m_key < ((const Unk_FontKerning*)b)->m_key) ? -1 : 1;
}

// @func 0x00ba6100
static int sub_0ba6100(const void* a, const void* b)
{
    return (((const Unk_FontGlyph*)a)->m_id < ((const Unk_FontGlyph*)b)->m_id) ? -1 : 1;
}

// Line starts with `key` (inlined strncmp of strlen(key) characters) [V].
static inline bool Font_LineIs(const char* line, const char* key, size_t len)
{
    return strncmp(line, key, len) == 0;
}

// @func 0x00ba56b0
// Loads font `name` into pFont; returns 0, or 0xcf10000 when the file cannot be opened
// (after printing "Failed to load font").  With archives (game object byte +0x2e3d) the
// file is opened under directory +0xd18; otherwise both directories (+0x918 first, B; then
// +0xd18, A) are stat'ed: A is used when B's stat fails, B when only A's fails, and when
// both succeed the one with the larger stat word +0x10 (B on a tie).  extraAdvance + 1 is
// added to every glyph's xadvance.  The padding values are read and never used [V].
uint32_t sub_0ba56b0(Unk_Font* pFont, const char* name, bool extraAdvance)
{
    ScopedTempAllocator scope("", 0, "");
    const uint8_t* pGame = (const uint8_t*)g_1524a70.field_00;
    Unk_FileSystem* pFs = g_1524a70.field_28;

    char dirA[0x400];
    char dirB[0x400];
    sprintf(dirA, "%s/data/fonts", (const char*)pGame + 0xd18);
    sprintf(dirB, "%s/data/fonts", (const char*)g_1524a70.field_00 + 0x918);

    int32_t fh;
    char pathB[0x400];
    if (*((const uint8_t*)g_1524a70.field_00 + 0x2e3d) != 0)
    {
        sprintf(pathB, "%s/%s", dirA, name);
        pFs->sub_0a489b0(pathB, &fh, 0, 0);
    }
    else
    {
        Unk_FileStat statB;
        Unk_FileStat statA;
        char pathA[0x400];
        sprintf(pathB, "%s/%s", dirB, name);
        const int errB = pFs->sub_0a488c0(pathB, &statB);
        sprintf(pathA, "%s/%s", dirA, name);
        const int errA = pFs->sub_0a488c0(pathA, &statA);
        bool useB;
        if (errA > 0 || errB > 0)
            useB = errB <= 0 && errA > 0;
        else
            useB = (int64_t)statB.field_10 >= (int64_t)statA.field_10;
        pFs->sub_0a489b0(useB ? pathB : pathA, &fh, 0, 0);
    }

    if (fh == 0)
    {
        MsgSetThreadChannel(6);
        sub_0c84a70("Failed to load font: %s\n", name);
        return 0xcf10000;
    }

    Unk_FileStat st;
    pFs->sub_0a48b00(fh, &st);
    ScopedTempAllocator readScope("", 0, "");
    char* pText = (char*)sub_0c810b0(st.field_00 + 1, 0x10);
    int64_t numRead;
    pFs->sub_0a48c00(fh, pText, st.field_00, &numRead, 0, 0);
    pText[numRead] = 0;
    pFs->sub_0a48ab0(fh);

    memset(pFont, 0, 0x30);
    int32_t padUp = 0, padRight = 0, padDown = 0, padLeft = 0;
    int32_t spacingX = 0, spacingY = 0;

    if (pText != NULL)
    {
        bool haveWidth = false;
        const char* line = pText;
        do
        {
            if (*line == 0)
                break;
            int32_t v[10];
            if (Font_LineIs(line, "info", 4))
            {
                const char* p = strstr(line, "padding");
                if (p != NULL)
                    sscanf(p, "padding=%i,%i,%i,%i", &padUp, &padRight, &padDown, &padLeft);
                p = strstr(line, "spacing");
                if (p != NULL)
                    sscanf(p, "spacing=%i,%i", &spacingX, &spacingY);
            }
            else if (Font_LineIs(line, "common", 6))
            {
                sscanf(line, "common lineHeight=%i base=%i scaleW=%i scaleH=%i pages=%i packed=%i",
                       &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]);
                pFont->m_20 = (uint16_t)v[0];
                pFont->m_1c = (uint16_t)(v[0] + spacingY);
                pFont->m_1e = 0;
                pFont->m_26 = (uint16_t)v[2];
                pFont->m_28 = (uint16_t)v[3];
            }
            else if (Font_LineIs(line, "page", 4))
            {
            }
            else if (Font_LineIs(line, "chars", 5))
            {
                sscanf(line, "chars count=%i", &pFont->m_numGlyphs);
                Unk_AllocContext ctx;
                ctx.field_00 = 0x13;
                pFont->m_glyphs = (Unk_FontGlyph*)sub_0c812c0((uint64_t)(uint32_t)pFont->m_numGlyphs * 0x16, &ctx, 4);
                pFont->m_numGlyphs = 0;
            }
            else if (Font_LineIs(line, "char", 4))
            {
                sscanf(line, "char id=%i x=%i y=%i width=%i height=%i xoffset=%i yoffset=%i xadvance=%i page=%i chnl=%i",
                       &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]);
                Unk_FontGlyph* pGlyph = &pFont->m_glyphs[(uint32_t)pFont->m_numGlyphs++];
                pGlyph->m_id = (uint16_t)v[0];
                pGlyph->m_x = (uint16_t)v[1];
                pGlyph->m_y = (uint16_t)v[2];
                pGlyph->m_width = (uint16_t)v[3];
                pGlyph->m_height = (uint16_t)v[4];
                pGlyph->m_xoffset = (uint16_t)v[5];
                pGlyph->m_yoffset = (uint16_t)v[6];
                pGlyph->m_xadvance = (uint16_t)(v[7] + (int32_t)extraAdvance + 1);
                pGlyph->m_page = (uint16_t)v[8];
                memset(pGlyph->m_chnl, 0, 4);
                if (v[9] == 4)
                    pGlyph->m_chnl[0] = 0xff;
                else if (v[9] == 2)
                    pGlyph->m_chnl[1] = 0xff;
                else if (v[9] == 1)
                    pGlyph->m_chnl[2] = 0xff;
                else
                    pGlyph->m_chnl[3] = 0xff;
                if (v[3] != 0)
                {
                    const uint16_t width = (uint16_t)v[3];
                    if (!haveWidth)
                    {
                        // m_20 (the lineHeight from "common") is replaced by this glyph's
                        // height (as in the image).
                        pFont->m_20 = (uint16_t)v[4];
                        pFont->m_22 = width;
                        pFont->m_24 = width;
                        haveWidth = true;
                    }
                    else
                    {
                        if (pFont->m_22 <= width)
                            pFont->m_22 = width;
                        if (pFont->m_24 >= width)
                            pFont->m_24 = width;
                    }
                }
            }
            else if (Font_LineIs(line, "kernings", 8))
            {
                sscanf(line, "kernings count=%i", &pFont->m_numKernings);
                Unk_AllocContext ctx;
                ctx.field_00 = 0x13;
                pFont->m_kernings = (Unk_FontKerning*)sub_0c812c0((uint64_t)(uint32_t)pFont->m_numKernings * 8, &ctx, 4);
                pFont->m_numKernings = 0;
            }
            else if (Font_LineIs(line, "kerning", 7))
            {
                sscanf(line, "kerning first=%i second=%i amount=%i", &v[0], &v[1], &v[2]);
                Unk_FontKerning* pPair = &pFont->m_kernings[(uint32_t)pFont->m_numKernings++];
                pPair->m_key = ((uint32_t)v[0] << 16) | (uint32_t)v[1];
                pPair->m_amount = (float)v[2];
            }
            line = strchr(line + 1, '\n');
            if (line == NULL)
                break;
            ++line;
        } while (true);
    }

    qsort(pFont->m_kernings, (uint32_t)pFont->m_numKernings, 8, sub_0ba60e0);
    qsort(pFont->m_glyphs, (uint32_t)pFont->m_numGlyphs, 0x16, sub_0ba6100);
    return 0;
}
