// Reconstruction of TU 1361 (0xbaba60..0xbaf465, 36 functions): the bitmap-font text renderer.
// It turns text into glyph quads for the glyph batches of the window context (glyph.cpp), lays
// out debug text and HUD text (word wrap, alignment, ellipsis), and parses the '|name|' button
// markup of fonts 1 and 6.
// Reconstruction by render-52.
//
// Path UNRESOLVED.  The TU has no path string of its own: its only strings are the
// hud-draw-queue.h PushItem assert (an inlined header) and '%x'.  It sits between TU 1360 and
// TU 1362, after the font loader TU 1352 and glyph.cpp (TU 1356); db/curated/tu_modules.csv
// gives ndlib/render/util (neighbour interpolation).  The file name stays tu_1361.cpp
// (src/unsorted/AGENTS.md).
//
// Objects [V]:
// * g_1a7c100 (0xe8 bytes, this TU's static initialiser builds its spin lock): seven glyph
//   screen scales (one per font, glyph.cpp layout) at +0x20, a batch index at +0xe0 and a flag
//   at +0xe4 that selects the shader set the fourth glyph batch is drawn with.
// * g_1a7c1f0: index into the line-scale table {1.0, 1.5, 0.8} (0x1187314); markup sets it,
//   every top-level print resets it to 0.
// * The text-run block (Unk_NdTextRun below, 0xa0 bytes): position, clip rectangle, scale,
//   colour, font, flags, a 4x4 transform and the character.  Unk_HudTextParams (ndlib-gui.h)
//   shares its first 0x94 bytes and is cast to it where the image passes it directly.
//
// Flags at run +0x34 [V]: 1 centre, 2 right-align, 4 measure only (nothing drawn), 8 keep '_',
// 0x10 no wrap, 0x30 (both) ellipsis when the clip rectangle is set, 0x40 round the position up.
// Names of the markup string ids are UNRESOLVED (only their hashes are in the image).
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERTF
#include "unk/simd-vec.h"
#include "unk/memory.h"          // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/startup.h"         // g_1524a70, PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // sub_0c811e0
#include "unk/process.h"         // Unk_1524a70_20 (+0x17)
#include "unk/ndlib-io.h"        // g_179f820, sub_0a44e30, Unk_Joypad
#include "unk/text.h"            // g_1a89630
#include "unk/ndlib-util.h"      // StringToStringId
#include "unk/render.h"          // Unk_WindowContext, Unk_GlyphBatch, g_1a7b858, sub_0ba1150, ...
#include "unk/ndlib-gui.h"       // Unk_HudTextParams, g_181db90
#include "unk/movie.h"           // g_1a7bc10, sub_0ba5500, sub_0ba5520, sub_0bac160, ...

// @func 0x00baba60 sym=_ZL11sub_0baba60PcmPKcz
// @func 0x00babb20 sym=_ZL11sub_0babb20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0baba60, sub_0babb20)

// ---------------------------------------------------------------------------------------------
// Layouts (file-local).

// The text-run block [V offsets: 0xbac180..0xbac234, 0xbad1cd..0xbad219, 0xbacfa1..0xbacfdc].
// 0xa0 bytes: sub_0bad240 copies it with five 32-byte moves, and the stack copies are 0xa0
// apart.  nd-message-manager.cpp has a file-local view of the same block (0x98 bytes there).
// The constructor is the default block every printer builds (identity transform, clip off).
struct __attribute__((aligned(16))) Unk_NdTextRun
{
    Unk_NdTextRun()
    {
        m_08 = 0.0f;
        m_0c = 0.0f;
        m_clip[0] = 0.0f;
        m_clip[1] = -1.0f;
        m_clip[2] = 0.0f;
        m_clip[3] = -1.0f;
        m_2c = 1.0f;
        m_flags = 0;
        m_38 = NULL;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                m_rows[i][j] = i == j ? 1.0f : 0.0f;
        m_90 = 1.0f;
    }

    float       m_x;          // +0x00
    float       m_y;          // +0x04
    float       m_08;         // +0x08 not read here
    float       m_0c;         // +0x0c x shift of the two stereo copies (sub_0bac160)
    float       m_clip[4];    // +0x10 xmin, xmax, ymin, ymax; clipping on when xmax > xmin
    float       m_scale[2];   // +0x20
    uint32_t    m_color;      // +0x28 packed colour (byte-swapped on the way to the vertices)
    float       m_2c;         // +0x2c copied into every vertex +0x18
    uint32_t    m_font;       // +0x30 font index (g_1a7bc10[]); 7 = font 0 drawn into batch 7
    uint32_t    m_flags;      // +0x34 see the file header
    const void* m_38;         // +0x38 user pointer (nd-message-manager.cpp)
    uint32_t    m_40;         // +0x40 copied, not read here
    uint8_t     pad_44[0xc];
    float       m_rows[4][4]; // +0x50 transform rows (x, y, 0, 1) [V 0xbac9e0..0xbac9ff]
    float       m_90;         // +0x90 alpha for the button colour adjust (sub_0ba13d0)
    uint16_t    m_char;       // +0x94 character code
    uint8_t     pad_96[0xa];
};
static_assert(sizeof(Unk_NdTextRun) == 0xa0, "Unk_NdTextRun size");

typedef float (*Unk_T1361DrawFn)(void* ctx, const Unk_NdTextRun* run);

// Glyph record of TU 1352 (Unk_FontGlyph there, 0x16 bytes); the offsets are signed here
// (movsx [V 0xbac78f, 0xbac7b5]).
struct Unk_T1361Glyph
{
    uint16_t m_id;          // +0x00
    uint16_t m_x;           // +0x02
    uint16_t m_y;           // +0x04
    uint16_t m_width;       // +0x06
    uint16_t m_height;      // +0x08
    int16_t  m_xoffset;     // +0x0a
    int16_t  m_yoffset;     // +0x0c
    uint16_t m_xadvance;    // +0x0e
    uint16_t m_page;        // +0x10
    uint8_t  m_chnl[4];     // +0x12 copied into every vertex +0x20
} __attribute__((packed));

// Metrics of the TU 1352 font object (Unk_Font there) read here.
struct Unk_T1361FontView
{
    uint8_t  pad_00[0x1c];
    uint16_t m_1c;          // +0x1c line height + spacing y
    uint16_t m_1e;          // +0x1e
    uint16_t m_20;
    uint16_t m_22;          // +0x22 largest glyph width (tab stops)
};

// Same declaration as the file-local one in glyph.cpp (TU 1356).
struct Unk_GlyphScreenScale
{
    float m_refWidth;    // +0x00 1280
    float m_refHeight;   // +0x04 720
    float m_scaleX;      // +0x08
    float m_scaleY;      // +0x0c
    float m_invTexW;     // +0x10
    float m_invTexH;     // +0x14
};

// One glyph vertex (0x24 bytes) as built here [V 0xbaca03..0xbaca23]; glyph.cpp copies four of
// them (Unk_GlyphQuad) without reading them.
struct Unk_T1361Vertex
{
    float    m_pos[4];      // +0x00 transformed position
    float    m_u;           // +0x10
    float    m_v;           // +0x14
    float    m_18;          // +0x18 run +0x2c
    uint32_t m_color;       // +0x1c
    uint8_t  m_chnl[4];     // +0x20 glyph channel mask
};
struct Unk_T1361Quad
{
    Unk_T1361Vertex m_v[4];
};
static_assert(sizeof(Unk_T1361Quad) == 0x90, "Unk_T1361Quad size");

// g_1a7c100 [V]: lock, per-font screen scales, the batch index and the override flag.
struct Unk_1a7c100
{
    Unk_1a7c100()
    {
        __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
        m_lock.field_10 = 0;
    }

    void sub_0babc40();
    void sub_0babc60(float w, float h, float aspect);
    void sub_0babd70(float w, float h, float aspect);
    void sub_0babe90(Unk_WindowContext* pWin, uint32_t index, const Unk_T1361Quad* pQuad);
    void sub_0babee0(bool b);
    void sub_0babf50(Unk_WindowContext* pWin);

    Unk_SpinLock         m_lock;        // +0x00
    Unk_GlyphScreenScale m_scales[7];   // +0x20 one per font
    uint8_t              m_c8[0x18];    // +0xc8 only its address is used (see sub_0babf50)
    uint32_t             m_e0;          // +0xe0 batch index of the last glyph in batches 3..6
    uint8_t              m_e4;          // +0xe4 draw batch 3 with shader set 0
};

// Markup token filled by sub_0baed70 [V 0xbaed96..0xbaeda7].
struct Unk_T1361Markup
{
    uint32_t m_code;        // +0x00 glyph code in m_font, 0 = nothing to draw
    uint32_t m_font;        // +0x04 2 by default (the button font [I])
    float    m_scale;       // +0x08
    float    m_yoff;        // +0x0c
};

// Debug text item of the HUD draw queue (type 0x3046, 0x38 bytes) [V 0xbadc29..0xbadc60];
// hud-draw-queue.cpp's Draw passes the fields back to sub_0bada70.
struct Unk_T1361DebugTextItem : Unk_HudDrawItem
{
    float       m_x;        // +0x14
    float       m_y;        // +0x18
    float       m_scaleX;   // +0x1c
    float       m_scaleY;   // +0x20
    uint32_t    m_color;    // +0x24
    uint32_t    m_font;     // +0x28
    const char* m_text;     // +0x30
};
static_assert(sizeof(Unk_T1361DebugTextItem) == 0x38, "Unk_T1361DebugTextItem size");

// ---------------------------------------------------------------------------------------------
// @func 0x00baf450 sym=_GLOBAL__sub_I_tu_1361.cpp
// Static initialiser (init_array slot 0x1555558): the spin lock of g_1a7c100.
Unk_1a7c100 g_1a7c100;
static uint32_t g_1a7c1f0;   // line-scale index (mov [rip] access: internal [V])

// Line-scale table at 0x1187314 [V rodata].
static const float s_lineScales[3] = { 1.0f, 1.5f, 0.8f };

static const char s_hudQueueHeader[] = ".\\ndlib/render/gui/hud-draw-queue.h";

// ---------------------------------------------------------------------------------------------
// Inlined helpers.

// The font of index i, created on first use (allocator context 0x13) [V 0xbabce0..0xbabd23].
static inline void* T1361_GetFont(uint32_t i)
{
    void*& font = g_1a7bc10[i];
    if (!font) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x13;
        PushAllocator(&ctx, "", 0, "");
        void* p = operator new(0x30);
        sub_0ba5500(p);
        font = p;
        PopAllocator();
    }
    return font;
}

// Shader set i of g_1a7b858 (tu_1347.cpp: seven sets of three pointers at +0x40).
static inline void** T1361_Set(uint32_t i)
{
    return (void**)(g_1a7b858 + 0x40 + i * 0x18);
}

// The draw callback of a HUD text parameter block: a pointer at +0xa0 [V 0xbadeda, 0xbae057];
// INFERRED: unk/ndlib-gui.h declares floats m_94[3] / m_a4 over it.  NULL selects sub_0bac160.
static inline Unk_T1361DrawFn T1361_ParamsDrawFn(const Unk_HudTextParams* p)
{
    Unk_T1361DrawFn fn = *(const Unk_T1361DrawFn*)((const uint8_t*)p + 0xa0);
    return fn ? fn : sub_0bac160;
}

// Member-wise copy of the shared 0x94-byte part (+0x44..+0x4f are skipped) [V 0xbae4f7..0xbae556].
static inline void T1361_CopyParams(Unk_NdTextRun* dst, const Unk_HudTextParams* src)
{
    memcpy(dst, src, 0x44);
    memcpy(&dst->m_rows, &src->m_rows, 0x44);
}

// UTF-8 (1..3 bytes) to 16-bit text, at most n units; a stray continuation byte is copied as
// is; the last unit is always cleared when n >= 2 [V 0xbace80..0xbacf0f].
static inline void T1361_Utf8ToWide(uint16_t* out, const char* in, uint32_t n)
{
    uint32_t pos = 0;
    for (uint64_t i = 0; i < n; ++i) {
        uint16_t c = (uint8_t)in[pos];   // 16-bit: mov ax, si / test ax, ax [V 0xbadfc3, 0xbadfcd]
        uint32_t next = pos + 1;
        if (c & 0x80) {
            if ((c & 0xe0) == 0xe0) {
                c = (c << 12) | (((uint8_t)in[pos + 1] & 0x3f) << 6) | ((uint8_t)in[pos + 2] & 0x3f);
                next = pos + 3;
            } else if ((c & 0xc0) == 0xc0) {
                c = ((c & 0x1f) << 6) | ((uint8_t)in[pos + 1] & 0x3f);
                next = pos + 2;
            } else {
                out[i] = c;
                pos = next;
                continue;
            }
        }
        out[i] = c;
        if (c == 0)
            break;
        pos = next;
    }
    if (n >= 2)
        out[n - 1] = 0;
}

// One character of UTF-8 text, advancing *pp (same rules) [V 0xbae34b..0xbae3c3].
static inline uint16_t T1361_DecodeUtf8(const char** pp)
{
    const char* s = *pp;
    uint32_t c = (uint8_t)s[0];
    uint32_t len = 1;
    if (c & 0x80) {
        if ((c & 0xe0) == 0xe0) {
            c = (uint16_t)((c << 12) | (((uint8_t)s[1] & 0x3f) << 6) | ((uint8_t)s[2] & 0x3f));
            len = 3;
        } else if ((c & 0xc0) == 0xc0) {
            c = (uint16_t)(((c & 0x1f) << 6) | ((uint8_t)s[1] & 0x3f));
            len = 2;
        }
    }
    *pp = s + len;
    return (uint16_t)c;
}

// 16-byte aligned stack buffer of n 16-bit units [V 0xbace43..0xbace61].
#define T1361_ALLOCA_WIDE(n) \
    ((uint16_t*)(((uintptr_t)__builtin_alloca((size_t)(n) * 2 + 16) + 15) & ~(uintptr_t)15))

// Languages drawn with font 6 (ids 0xf, 0x12, 0x13, 0x14) [V 0xbac23d..0xbac26f].
static inline bool T1361_IsFont6Language(uint32_t id)
{
    return id == 0x14 || id == 0x12 || id == 0x13 || id == 0xf;
}

bool sub_0baed70(Unk_T1361Markup* pTok, uint32_t* pIndex, float* pScale, Unk_NdTextRun* pRun,
                 const uint16_t* text, const Unk_NdTextRun* pParams);
void sub_0bad240(void* ctx, const Unk_NdTextRun* pParams, const uint16_t* text, Unk_T1361DrawFn draw,
                 float* pSize, int32_t* pFit, float maxX);
void sub_0bad810(Unk_WindowContext* pWin, float x, float y, uint32_t color, uint32_t font,
                 const char* text, float scaleX, float scaleY);

// ---------------------------------------------------------------------------------------------
// g_1a7c100 members.

// @func 0x00babc40
// No caller; inlined in sub_0bac100.
void Unk_1a7c100::sub_0babc40()
{
    m_e0 = 3;
    m_e4 = 0;
}

// @func 0x00babc60
// Fill the seven screen scales from the fonts (creating them) for a w x h target.
void Unk_1a7c100::sub_0babc60(float w, float h, float aspect)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    for (uint32_t i = 0; i < 7; ++i)
        sub_0ba7ef0(&m_scales[i], (const Unk_GlyphTexture*)T1361_GetFont(i), w, h, aspect);
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00babd70
// The scale part only, for every font.
void Unk_1a7c100::sub_0babd70(float w, float h, float aspect)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    for (uint32_t i = 0; i < 7; ++i)
        sub_0ba7f60(&m_scales[i], w, h, aspect);
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00babe90
// Append a quad to glyph batch min(index, 3); indices 3..6 are remembered in m_e0 (no caller;
// inlined in sub_0bac160).
void Unk_1a7c100::sub_0babe90(Unk_WindowContext* pWin, uint32_t index, const Unk_T1361Quad* pQuad)
{
    const uint32_t buffer = index <= 3 ? index : 3;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 7:
        index = m_e0;
        break;
    default:
        break;
    }
    m_e0 = index;
    ((Unk_GlyphBatch*)pWin->GetGlyphBuffer(buffer))
        ->FillVerts((Unk_GlyphRenderCtx*)pWin, (const Unk_GlyphQuad*)pQuad);
}

// @func 0x00babee0
// No caller; inlined in sub_0bac080.
void Unk_1a7c100::sub_0babee0(bool b)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    m_e4 = b;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00babf50
// Draw the four glyph batches: 0..2 with shader sets 0..2, 3 with set m_e0 (set 0 when m_e4 is
// set or g_1524a70 +0x20 byte +0x17 is set).
// UNRESOLVED: every Draw call also passes rcx = this + 0xc8, which Unk_GlyphBatch::Draw never
// reads (glyph.cpp declares three parameters); it is not reproduced.
void Unk_1a7c100::sub_0babf50(Unk_WindowContext* pWin)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    ((Unk_GlyphBatch*)pWin->GetGlyphBuffer(0))->Draw((Unk_GlyphRenderCtx*)pWin, T1361_Set(0));
    ((Unk_GlyphBatch*)pWin->GetGlyphBuffer(1))->Draw((Unk_GlyphRenderCtx*)pWin, T1361_Set(1));
    ((Unk_GlyphBatch*)pWin->GetGlyphBuffer(2))->Draw((Unk_GlyphRenderCtx*)pWin, T1361_Set(2));
    uint32_t set = 0;
    if (!m_e4 && !g_1524a70.field_20->field_17)
        set = m_e0;
    ((Unk_GlyphBatch*)pWin->GetGlyphBuffer(3))->Draw((Unk_GlyphRenderCtx*)pWin, T1361_Set(set));
    Unk_SpinLockRelease(&m_lock.m_word);
}

// ---------------------------------------------------------------------------------------------
// Global entry points of g_1a7c100.

// @func 0x00bac080
void sub_0bac080(bool b)
{
    g_1a7c100.sub_0babee0(b);
}

// @func 0x00bac100
// Caller GameInitInternal.
void sub_0bac100(float w, float h, float aspect)
{
    g_1a7c100.sub_0babc60(w, h, aspect);
    g_1a7c100.sub_0babc40();
}

// @func 0x00bac130
void sub_0bac130(float w, float h, float aspect)
{
    g_1a7c100.sub_0babd70(w, h, aspect);
}

// @func 0x00bac140
void sub_0bac140(Unk_WindowContext* pWin)
{
    g_1a7c100.sub_0babf50(pWin);
}

// ---------------------------------------------------------------------------------------------
// @func 0x00bac160
// Draw one glyph: font selection (font 6 for the languages above), character substitutions,
// fallback fonts 3..6 (or '@') for a missing glyph, clipping against the run's rectangle, the
// four vertices through the run's transform, and, in render-options mode 4, two copies shifted
// by +-run +0x0c.  Returns the advance (0 when not even '@' exists).
float sub_0bac160(void* ctx, const Unk_NdTextRun* run)
{
    Unk_WindowContext* pWin = (Unk_WindowContext*)ctx;
    const float x = run->m_x;
    float y = run->m_y;
    const uint32_t color = run->m_color;
    const __m128 row0 = _mm_loadu_ps(run->m_rows[0]);
    const __m128 row1 = _mm_loadu_ps(run->m_rows[1]);
    const __m128 row2 = _mm_loadu_ps(run->m_rows[2]);
    const __m128 row3 = _mm_loadu_ps(run->m_rows[3]);
    const float sx = run->m_scale[0];
    float sy = run->m_scale[1];
    const float clipX0 = run->m_clip[0];
    const float clipX1 = run->m_clip[1];
    uint32_t code = run->m_char;

    uint32_t font = run->m_font != 7 ? run->m_font : 0;
    if ((font | 2) != 2) {
        if (T1361_IsFont6Language(g_1a89630.m_languages[g_1a89630.m_current[1]].m_id) ||
            T1361_IsFont6Language(g_1a89630.m_languages[g_1a89630.m_current[3]].m_id))
            font = 6;
    }
    void* pFont = T1361_GetFont(font);

    switch (code) {
    case 0x5f:
        if (run->m_font != 0 && !(run->m_flags & 8))
            code = 0x20;
        break;
    case 0x81:
    case 0x91:
    case 0x2bc:
    case 0x2019:
        code = 0x27;
        break;
    case 0xad:
    case 0x2013:
        code = 0x2d;
        break;
    case 0xb0:
        code = 0xba;
        break;
    case 0x107:
        if (font != 6)
            code = 0x63;
        break;
    default:
        break;
    }

    const Unk_GlyphScreenScale* pScale = &g_1a7c100.m_scales[font];
    const Unk_T1361Glyph* g = (const Unk_T1361Glyph*)sub_0ba5520(pFont, code);
    bool fallback = false;
    if (g == NULL) {
        if (*T1361_Set(3)) {
            font = 3;
            y += sy * 4.0f;
        } else if (*T1361_Set(4)) {
            font = 4;
            y += sy * 6.0f;
        } else if (*T1361_Set(5)) {
            font = 5;
            y += sy * 4.0f;
        } else if (*T1361_Set(6)) {
            font = 6;
            y += sy * -2.0f;
        }
        pFont = T1361_GetFont(font);
        pScale = &g_1a7c100.m_scales[font];
        g = (const Unk_T1361Glyph*)sub_0ba5520(pFont, code);
        if (g == NULL) {
            g = (const Unk_T1361Glyph*)sub_0ba5520(pFont, 0x40);
            if (g == NULL)
                return 0.0f;
            fallback = true;
        }
    }

    uint32_t batch = font;
    uint32_t vertexColor = color;
    float scaleX = sx;
    bool isButton = false;
    if (fallback) {
        batch = 1;
    } else {
        isButton = font == 2;
        // The inner test is redundant (font is 2 here) but present in the image [V 0xbac6be].
        if (isButton && !(font == 5 || font == 6)) {
            vertexColor = sub_0ba13d0(color, true, run->m_90);
            scaleX = sx * 0.8f;
            sy = sy * 0.8f;
            batch = 2;
        }
    }

    const float advance = scaleX * (float)g->m_xadvance;
    if (run->m_flags & 4)
        return advance;
    if (!(code != 0x20 || isButton))
        return advance;

    float w = scaleX * (float)g->m_width;
    float h = sy * (float)g->m_height;
    float ypos = sy * (float)g->m_yoffset + y;
    float xpos = scaleX * (float)g->m_xoffset + x;
    float u0 = pScale->m_invTexW * (float)g->m_x;
    float v0 = pScale->m_invTexH * (float)g->m_y;
    float du = (float)g->m_width * pScale->m_invTexW;
    float dv = (float)g->m_height * pScale->m_invTexH;

    if (clipX1 > clipX0) {
        if (run->m_clip[0] > xpos + w)
            return advance;
        if (xpos > run->m_clip[1])
            return advance;
        if (run->m_clip[2] > ypos + h)
            return advance;
        if (ypos > run->m_clip[3])
            return advance;
        if (run->m_clip[2] > ypos) {
            const float t = (run->m_clip[2] - ypos) / h;
            v0 += dv * t;
            ypos += h * t;
            h *= 1.0f - t;
            dv *= 1.0f - t;
        }
        if (h + ypos > run->m_clip[3]) {
            const float t = 1.0f - (h + ypos - run->m_clip[3]) / h;
            h *= t;
            dv *= t;
        }
        if (run->m_clip[0] > xpos) {
            const float t = (run->m_clip[0] - xpos) / w;
            u0 += du * t;
            xpos += w * t;
            w *= 1.0f - t;
            du *= 1.0f - t;
        }
        if (w + xpos > run->m_clip[1]) {
            const float t = 1.0f - (w + xpos - run->m_clip[1]) / w;
            du *= t;
            w *= t;
        }
    }

    const float offs[4][2] = { { 0.0f, 0.0f }, { 0.0f, h }, { w, h }, { w, 0.0f } };
    const float uvs[4][2] = { { 0.0f, 0.0f }, { 0.0f, dv }, { du, dv }, { du, 0.0f } };
    const __m128 row2z = _mm_mul_ps(row2, _mm_setzero_ps());
    Unk_T1361Quad quad;
    for (int k = 0; k < 4; ++k) {
        Unk_T1361Vertex& v = quad.m_v[k];
        const float px = (xpos + offs[k][0] - 0.5f * pScale->m_refWidth) * pScale->m_scaleX;
        const float py = -((ypos + offs[k][1] - 0.5f * pScale->m_refHeight) * pScale->m_scaleY);
        const __m128 pos = _mm_add_ps(
            row3, _mm_add_ps(row2z, _mm_add_ps(_mm_mul_ps(row0, _mm_set1_ps(px)),
                                               _mm_mul_ps(row1, _mm_set1_ps(py)))));
        _mm_storeu_ps(v.m_pos, pos);
        v.m_u = u0 + uvs[k][0];
        v.m_v = v0 + uvs[k][1];
        v.m_color = vertexColor;
        v.m_18 = run->m_2c;
        v.m_chnl[0] = g->m_chnl[0];
        v.m_chnl[1] = g->m_chnl[1];
        v.m_chnl[2] = g->m_chnl[2];
        v.m_chnl[3] = g->m_chnl[3];
    }

    if (!(quad.m_v[0].m_pos[1] > -1.0f))
        return advance;
    if (!(1.0f > quad.m_v[1].m_pos[1]))
        return advance;

    const uint32_t index = run->m_font == 7 ? 7 : batch;
    if (sub_0aebbf0((const Unk_RenderOptions*)g_181a770)) {
        const float height = (float)g_179f820.field_0c;
        const float a = (height + -30.0f) * 0.5f / height;
        const float b = (height + 30.0f) * 0.5f / height;
        for (int k = 0; k < 4; ++k) {
            quad.m_v[k].m_pos[1] = a * quad.m_v[k].m_pos[1] - b;
            quad.m_v[k].m_pos[0] = run->m_0c + quad.m_v[k].m_pos[0];
        }
        g_1a7c100.sub_0babe90(pWin, index, &quad);
        for (int k = 0; k < 4; ++k) {
            quad.m_v[k].m_pos[1] = b + b + quad.m_v[k].m_pos[1];
            quad.m_v[k].m_pos[0] = quad.m_v[k].m_pos[0] - (run->m_0c + run->m_0c);
        }
    }
    g_1a7c100.sub_0babe90(pWin, index, &quad);
    return advance;
}

// @func 0x00bacda0
// Entry i of the line-scale table (no caller).
float sub_0bacda0(uint32_t i)
{
    return s_lineScales[i];
}

// @func 0x00bacdb0
// Width of 'text' in pixels.  The float is converted through a 64-bit cvttss2si (an unsigned
// conversion [V 0xbacdcb]).
int32_t sub_0bacdb0(uint32_t a, const char* text, float scale)
{
    float size[2];
    void sub_0bacde0(float* pSize, uint32_t font, const char* text, float scale);
    sub_0bacde0(size, a, text, scale);
    return (int32_t)(uint32_t)size[0];
}

// @func 0x00bacde0
// Measure 'text' in font 'font' at horizontal scale 'scale' (flag 4: nothing drawn); the size
// is written to pSize[0..1] by sub_0bad240.  INFERRED: an out pointer (it may be an sret
// return of a two-float object: the caller passes an 8-byte stack slot).
void sub_0bacde0(float* pSize, uint32_t font, const char* text, float scale)
{
    g_1a7c1f0 = 0;
    const uint32_t len = text ? (uint32_t)strlen(text) + 1 : 1;
    const uint32_t n = len < 0x4000 ? len : 0x4000;
    uint16_t* wide = T1361_ALLOCA_WIDE(n);
    if (n != 0)
        T1361_Utf8ToWide(wide, text, n);
    Unk_NdTextRun run;
    run.m_x = 0.0f;
    run.m_y = 0.0f;
    run.m_scale[0] = scale;
    run.m_scale[1] = 1.0f;
    run.m_color = 0;
    run.m_font = font;
    run.m_flags = 4;
    sub_0bad240(NULL, &run, wide, sub_0bac160, pSize, NULL, 0.0f);
}

// @func 0x00bad000
// Formatted debug text (va_list).  Fonts >= 7 become 0; the colour is byte-swapped here and
// again by sub_0bad240.
void sub_0bad000(Unk_WindowContext* pWin, float x, float y, float c, float d, uint32_t a, uint32_t b,
                 const char* fmt, va_list args)
{
    char buf[0x800];
    uint16_t wide[0x800];
    g_1a7c1f0 = 0;
    b = b < 7 ? b : 0;
    vsnprintf(buf, 0x800, fmt, args);
    T1361_Utf8ToWide(wide, buf, 0x800);
    Unk_NdTextRun run;
    run.m_x = x;
    run.m_y = y;
    run.m_scale[0] = c;
    run.m_scale[1] = d;
    run.m_color = __builtin_bswap32(a);
    run.m_font = b;
    run.m_flags = 8;
    sub_0bad240(pWin, &run, wide, sub_0bac160, NULL, NULL, 0.0f);
}

// @func 0x00bad240
// Lay out and draw (through 'draw') a 16-bit string: kerning, tab stops (4 x the widest glyph),
// newlines, and for fonts 1 and 6 the '|name|' markup.  Returns early, writing nothing, when the
// font's screen scale is not set up.  pSize gets the extent, pFit the last index whose end is
// <= maxX.  With pSize set the runs carry flag 4 (measure only).
void sub_0bad240(void* ctx, const Unk_NdTextRun* pParams, const uint16_t* text, Unk_T1361DrawFn draw,
                 float* pSize, int32_t* pFit, float maxX)
{
    const uint32_t font = pParams->m_font != 7 ? pParams->m_font : 0;
    const Unk_T1361FontView* pFont = (const Unk_T1361FontView*)T1361_GetFont(font);
    if (g_1a7c100.m_scales[font].m_invTexW == 0.0f)
        return;

    const float lineH = (float)(int32_t)(pFont->m_1c + pFont->m_1e);
    float x = pParams->m_x;
    float y = pParams->m_y;
    float sizeScale = s_lineScales[g_1a7c1f0];
    Unk_NdTextRun run = *pParams;
    run.m_color = __builtin_bswap32(pParams->m_color);
    run.m_flags |= pSize != NULL ? 4 : (pParams->m_flags & 4);

    uint32_t i = 0;
    float maxW = x;
    float lineMax = lineH;
    int32_t fit = 0;
    uint16_t prev = 0;
    for (uint16_t c = text[0]; c != 0; c = text[++i]) {
        if ((pParams->m_font == 6 || pParams->m_font == 1) && c == 0x7c) {
            Unk_T1361Markup tok;
            if (!sub_0baed70(&tok, &i, &sizeScale, &run, text, pParams))
                continue;
            if (tok.m_code != 0) {
                const Unk_T1361Glyph* g =
                    (const Unk_T1361Glyph*)sub_0ba5520(T1361_GetFont(tok.m_font), tok.m_code);
                float yoff = 0.0f;
                if (g)
                    yoff = sizeScale * (float)(int32_t)(pFont->m_1c - g->m_height) * 0.5f + 2.0f;
                const float s = sizeScale;
                run.m_char = (uint16_t)tok.m_code;
                run.m_font = tok.m_font;
                const float k = sizeScale * tok.m_scale;
                run.m_scale[0] = k * pParams->m_scale[0];
                run.m_scale[1] = k * pParams->m_scale[1];
                run.m_x = x;
                run.m_y = run.m_scale[1] * (yoff + tok.m_yoff) + y;
                x += draw(ctx, &run);
                if (g) {
                    const float gh = (float)g->m_height * tok.m_scale;
                    lineMax = (lineH > gh ? lineH : gh) * s;
                }
            }
        } else if (c == 9) {
            const float tabW = 4.0f * g_1a7c100.m_scales[font].m_scaleX * (float)pFont->m_22;
            x = x - fmodf(x, tabW) + tabW;
        } else if (c == 10) {
            y += lineMax * sizeScale * pParams->m_scale[1];
            x = pParams->m_x;
        } else {
            run.m_char = c;
            const float kern = sub_0ba5590((const Unk_Font*)pFont, prev, c);
            x += kern * sizeScale * pParams->m_scale[0];
            run.m_font = pParams->m_font;
            run.m_scale[0] = sizeScale * pParams->m_scale[0];
            run.m_scale[1] = sizeScale * pParams->m_scale[1];
            run.m_x = x;
            run.m_y = y;
            x = draw(ctx, &run) + x;
            prev = run.m_char;
        }
        maxW = x > maxW ? x : maxW;
        if (x <= maxX)
            fit = i;
    }

    if (pSize) {
        pSize[0] = maxW - pParams->m_x;
        pSize[1] = y - pParams->m_y + lineMax;
    }
    if (pFit)
        *pFit = fit;
}

// @func 0x00bad810
// sub_0bad000 for an unformatted UTF-8 string (any length, at most 0x4000 units).
// Parameter order [V 0xbadd70]: the wrapper clears edx with xor after loading the 1.0 scales, which
// needs the position before the integers, as in sub_0badd90.
void sub_0bad810(Unk_WindowContext* pWin, float x, float y, uint32_t color, uint32_t font,
                 const char* text, float scaleX, float scaleY)
{
    g_1a7c1f0 = 0;
    font = font < 7 ? font : 0;
    const uint32_t len = text ? (uint32_t)strlen(text) + 1 : 1;
    const uint32_t n = len < 0x4000 ? len : 0x4000;
    uint16_t* wide = T1361_ALLOCA_WIDE(n);
    if (n != 0)
        T1361_Utf8ToWide(wide, text, n);
    Unk_NdTextRun run;
    run.m_x = x;
    run.m_y = y;
    run.m_scale[0] = scaleX;
    run.m_scale[1] = scaleY;
    run.m_color = __builtin_bswap32(color);
    run.m_font = font;
    run.m_flags = 8;
    sub_0bad240(pWin, &run, wide, sub_0bac160, NULL, NULL, 0.0f);
}

// @func 0x00bada70
// Formatted debug text: drawn at once into pWin, or, without a window, copied (allocator context
// 0x31) into a 0x3046 item of the HUD draw queue g_181db90 (hud-draw-queue.h PushItem inlined).
// Text longer than 0x7ff characters is dropped in the queued form.
void sub_0bada70(Unk_WindowContext* pWin, uint32_t a, uint32_t b, const char* fmt, float x, float y,
                 float c, float d, ...)
{
    va_list args;
    va_start(args, d);
    if (pWin) {
        sub_0bad000(pWin, x, y, c, d, a, b, fmt, args);
    } else {
        char buf[0x800];
        const uint32_t n = (uint32_t)vsnprintf(buf, 0x800, fmt, args);
        if (n <= 0x7ff) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x31;
            char* copy = (char*)sub_0c811e0(n + 1, &ctx);
            memcpy(copy, buf, n + 1);
            Unk_HudListNode zero = { NULL, NULL };
            void* itemPlace = g_181db90.m_arena.Allocate(sizeof(Unk_T1361DebugTextItem), 0x10);
            RECON_ASSERTF(itemPlace, "itemPlace", s_hudQueueHeader, "PushItem", 0xcc,
                          "HudDrawQueue is out of space");
            Unk_T1361DebugTextItem* pItem = (Unk_T1361DebugTextItem*)itemPlace;
            *(Unk_HudListNode*)pItem = zero;
            pItem->m_type = 0x3046;
            pItem->m_x = x;
            pItem->m_y = y;
            pItem->m_scaleX = c;
            pItem->m_scaleY = d;
            pItem->m_color = a;
            pItem->m_font = b;
            pItem->m_text = copy;
            Unk_HudListNode* pLast = g_181db90.m_list.m_prev;
            pItem->m_next = pLast->m_next;
            pItem->m_prev = pLast;
            pItem->m_next->m_prev = pItem;
            pItem->m_prev->m_next = pItem;
        }
    }
    va_end(args);
}

// @func 0x00badc90
void sub_0badc90(Unk_WindowContext* pWin, uint32_t color, uint32_t font, const char* fmt, va_list args,
                 float x, float y)
{
    sub_0bad000(pWin, x, y, 1.0f, 1.0f, color, font, fmt, args);
}

// @func 0x00badcb0
void sub_0badcb0(Unk_WindowContext* pWin, uint32_t color, uint32_t font, const char* text, float x,
                 float y)
{
    sub_0bad810(pWin, x, y, color, font, text, 1.0f, 1.0f);
}

// @func 0x00badcd0
void sub_0badcd0(Unk_WindowContext* pWin, uint32_t color, uint32_t font, const char* fmt, float x,
                 float y, ...)
{
    va_list args;
    va_start(args, y);
    sub_0bad000(pWin, x, y, 1.0f, 1.0f, color, font, fmt, args);
    va_end(args);
}

// @func 0x00badd50
void sub_0badd50(Unk_WindowContext* pWin, uint32_t color, const char* fmt, va_list args, float x,
                 float y)
{
    sub_0bad000(pWin, x, y, 1.0f, 1.0f, color, 0, fmt, args);
}

// @func 0x00badd70
void sub_0badd70(Unk_WindowContext* pWin, uint32_t color, const char* text, float x, float y)
{
    sub_0bad810(pWin, x, y, color, 0, text, 1.0f, 1.0f);
}

// @func 0x00badd90
// Prototype of unk/movie.h (same registers as (pWin, color, fmt, x, y, ...)).
void sub_0badd90(Unk_WindowContext* ctx, float x, float y, uint32_t color, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    sub_0bad000(ctx, x, y, 1.0f, 1.0f, color, 0, fmt, args);
    va_end(args);
}

// @func 0x00bade20
void sub_0bade20(Unk_WindowContext* pWin, uint32_t color, const char* fmt, va_list args, float x,
                 float y, float scaleX, float scaleY)
{
    sub_0bad000(pWin, x, y, scaleX, scaleY, color, 0, fmt, args);
}

// @func 0x00bade30
void sub_0bade30(Unk_WindowContext* pWin, uint32_t color, const char* text, float x, float y,
                 float scaleX, float scaleY)
{
    sub_0bad810(pWin, x, y, color, 0, text, scaleX, scaleY);
}

// @func 0x00bade40
void sub_0bade40(Unk_WindowContext* pWin, uint32_t color, const char* fmt, float x, float y,
                 float scaleX, float scaleY, ...)
{
    va_list args;
    va_start(args, scaleY);
    sub_0bad000(pWin, x, y, scaleX, scaleY, color, 0, fmt, args);
    va_end(args);
}

// @func 0x00badec0
// Draw HUD text in one piece (no layout) through the block's callback, into a temporary window
// context (type 0, no device context).
void sub_0badec0(const Unk_HudTextParams* pParams, const char* text)
{
    const Unk_T1361DrawFn draw = T1361_ParamsDrawFn(pParams);
    g_1a7c1f0 = 0;
    const uint32_t len = text ? (uint32_t)strlen(text) + 1 : 1;
    const uint32_t n = len < 0x4000 ? len : 0x4000;
    uint16_t* wide = T1361_ALLOCA_WIDE(n);
    if (n != 0)
        T1361_Utf8ToWide(wide, text, n);
    Unk_WindowContext wctx(0, NULL);
    sub_0bad240(&wctx, (const Unk_NdTextRun*)pParams, wide, draw, NULL, NULL, 0.0f);
}

// @func 0x00bae030
// Lay out and draw HUD text: words (split at ' ', and for wide characters when shader set 3 or
// 5 exists and the text may wrap), lines broken at '\\', '\n', the end, and (unless flag 0x10)
// at the box width m_94[0]; centred (flag 1) or right-aligned (flag 2); with flags 0x30 and a
// clip rectangle a word that does not fit gets "..." and ends the text.  Flag 4 only measures.
// The block is written back [V]: m_94[0] / m_94[1] (measure only), m_94[2] the widest line,
// the end position in m_00, and m_34 restored.
// The declaration (unk/ndlib-gui.h) takes a const pointer; the block is written through it.
// A NULL text is dereferenced unless measuring [V 0xbae34b] (original behaviour).
void sub_0bae030(const Unk_HudTextParams* pParamsC, const char* text)
{
    Unk_HudTextParams* p = const_cast<Unk_HudTextParams*>(pParamsC);
    Unk_WindowContext wctx(0, NULL);
    const Unk_T1361DrawFn draw = T1361_ParamsDrawFn(p);
    g_1a7c1f0 = 0;
    const uint32_t flags = p->m_34;
    const uint32_t measure = flags & 4;
    if (measure && (text == NULL || text[0] == 0)) {
        p->m_94[0] = 0.0f;
        const float s = p->m_20[1];
        const Unk_T1361FontView* f = (const Unk_T1361FontView*)T1361_GetFont(p->m_30);
        p->m_94[1] = s * (float)(int32_t)(f->m_1c + f->m_1e);
        return;
    }

    const uint32_t roundUp = flags & 0x40;
    const Unk_T1361FontView* pFont = (const Unk_T1361FontView*)T1361_GetFont(p->m_30);
    float curX = p->m_00[0];
    float curY = p->m_00[1];
    if (roundUp) {
        curX = __builtin_ceilf(curX);
        curY = __builtin_ceilf(curY);
    }

    float ellipsisW = 0.0f;
    uint16_t probe[2];
    probe[0] = 0x20;
    probe[1] = 0;
    float size[2];
    sub_0bad240(&wctx, (const Unk_NdTextRun*)p, probe, draw, size, NULL, 0.0f);
    const float spaceW = size[0];
    const float lineH = (float)(int32_t)(pFont->m_1c + pFont->m_1e) * p->m_20[1];
    const uint32_t align = flags & 0x30;
    if (align == 0x30 && p->m_08[3] > p->m_08[2]) {
        probe[0] = 0x2e;
        sub_0bad240(&wctx, (const Unk_NdTextRun*)p, probe, draw, size, NULL, 0.0f);
        ellipsisW = size[0] * 3.0f;
    }
    const uint32_t noWrap = flags & 0x10;
    bool breakAnywhere = false;
    if (*T1361_Set(5) || *T1361_Set(3))
        breakAnywhere = noWrap == 0 || !(p->m_08[3] > p->m_08[2]);
    const float maxX = p->m_00[0] + p->m_94[0];

    const char* s = text;
    uint16_t c = T1361_DecodeUtf8(&s);

    uint16_t line[0x400];
    uint16_t word[0x400];
    Unk_NdTextRun run;
    float maxW = 0.0f;
    uint32_t wordLen = 0;
    uint32_t lineLen = 0;
    bool brk = false;
    line[0] = 0;
    int32_t pending = 0;
    const uint32_t wrapOff = noWrap >> 4;
    const uint32_t right = flags & 2;
    const uint32_t centre = flags & 1;

    for (;;) {
        if (c == 0 && (lineLen | wordLen) == 0)
            break;
        if (c == 0x20 || (c > 0x100 && breakAnywhere)) {
            word[wordLen++] = c;
            brk = true;
        } else if (c == 0x5c || c == 10 || c == 0) {
            if (wordLen != 0)
                brk = true;
            ++pending;
        } else {
            word[wordLen++] = c;
        }

        bool truncated = false;
        float wordW = 0.0f;
        if (brk) {
            word[wordLen] = 0;
            T1361_CopyParams(&run, p);
            run.m_x = curX;
            run.m_y = curY;
            const bool ellipsize = align == 0x30 && p->m_08[3] > p->m_08[2];
            const float limit =
                ellipsize ? run.m_clip[1] - ellipsisW - curX + run.m_clip[0] : 10000.0f;
            int32_t fit;
            sub_0bad240(&wctx, &run, word, draw, size, &fit, limit);
            if (ellipsize && word[fit + 1] != 0) {
                word[fit + 1] = 0x2e;
                word[fit + 2] = 0x2e;
                word[fit + 3] = 0x2e;
                word[fit + 4] = 0;
                wordLen = fit + 4;
                fit = fit + 4;
                sub_0bad240(&wctx, &run, word, draw, size, NULL, 0.0f);
                truncated = true;
            }
            wordW = size[0];
            const float oldX = curX;
            curX = curX + wordW;
            float endX = curX;
            if (word[wordLen - 1] == 0x20)
                endX = curX - spaceW;
            if (!truncated && endX > maxX) {
                curX = oldX;
                pending += wrapOff ^ 1;
            } else {
                memcpy(&line[lineLen], word, wordLen * 2 + 2);
                lineLen += wordLen;
                wordLen = 0;
                brk = false;
                pending += truncated;
            }
        }

        while (pending > 0) {
            if (lineLen != 0) {
                --lineLen;
                if (line[lineLen] == 0x20) {
                    curX -= spaceW;
                    line[lineLen] = 0;
                }
            }
            float startX = p->m_00[0];
            if (centre)
                startX = p->m_00[0] + (p->m_94[0] - (curX - p->m_00[0])) * 0.5f;
            else if (right)
                startX = p->m_00[0] + (p->m_94[0] - (curX - p->m_00[0]));
            if (!measure) {
                T1361_CopyParams(&run, p);
                run.m_x = startX;
                run.m_y = curY;
                sub_0bad240(&wctx, &run, line, draw, NULL, NULL, 0.0f);
            }
            const float x0 = p->m_00[0];
            const float w = curX - x0;
            --pending;
            lineLen = 0;
            curX = x0;
            line[0] = 0;
            maxW = maxW > w ? maxW : w;
            curY += lineH * s_lineScales[g_1a7c1f0];
            if (brk) {
                // The word that did not fit starts the next line.
                memcpy(line, word, wordLen * 2 + 2);
                lineLen = wordLen;
                curX = x0 + wordW;
                wordLen = 0;
                brk = false;
                if (noWrap) {
                    const float w2 = curX - x0;
                    lineLen = 0;
                    maxW = maxW > w2 ? maxW : w2;
                }
            }
        }

        if (truncated)
            break;
        if (c != 0)
            c = T1361_DecodeUtf8(&s);
    }

    if (measure) {
        p->m_94[0] = maxW;
        p->m_94[1] = curY - p->m_00[1];
    }
    p->m_94[2] = maxW;
    p->m_00[0] = curX;
    p->m_00[1] = curY;
    p->m_34 = flags;
    g_1a7c1f0 = 0;
}

// @func 0x00baeca0
// Queue the text on the HUD draw queue with m_90 from sub_0ba1150 (writes the block).
void sub_0baeca0(const Unk_HudTextParams* pParams, const char* text)
{
    Unk_HudTextParams* p = const_cast<Unk_HudTextParams*>(pParams);
    p->m_90 = sub_0ba1150();
    g_181db90.PushDrawGameTextItem(p, text);
}

// @func 0x00baecd0
// Queue the text once (flag 4 marks it as queued; the block is then only measured), then lay it
// out with sub_0bae030.
void sub_0baecd0(Unk_HudTextParams* pParams, const char* text)
{
    if (!(pParams->m_34 & 4)) {
        pParams->m_90 = sub_0ba1150();
        g_181db90.PushDrawGameTextItem(pParams, text);
        pParams->m_34 |= 4;
    }
    sub_0bae030(pParams, text);
}

// @func 0x00baed20
// sub_0baecd0 that queues only when p is NULL (p's type UNRESOLVED; only tested).
void sub_0baed20(const void* p, Unk_HudTextParams* pParams, const char* text)
{
    if (p == NULL && !(pParams->m_34 & 4)) {
        pParams->m_90 = sub_0ba1150();
        g_181db90.PushDrawGameTextItem(pParams, text);
        pParams->m_34 |= 4;
    }
    sub_0bae030(pParams, text);
}

// @func 0x00baed70
// '|name|' markup at text[*pIndex] ('|'): reads the name up to the next '|' (leaving *pIndex on
// it), maps it through the joypad command of that string id (its name at command +0x20) and
// fills *pTok.  Returns false when nothing is to be drawn: no closing '|', a line-scale change
// (*pScale and g_1a7c1f0), a colour change ('@C<hex>' multiplies, '@R<hex>' tints by the
// brightest channel of the base colour), or a failed '%x'.  Unknown names return true with
// code 0.  The two ids of cases 5 and 2 swap with the byte at game object +0x31d0 (the same
// byte swaps two pad buttons in joypad.cpp).
bool sub_0baed70(Unk_T1361Markup* pTok, uint32_t* pIndex, float* pScale, Unk_NdTextRun* pRun,
                 const uint16_t* text, const Unk_NdTextRun* pParams)
{
    char name[0x40];
    pTok->m_code = 0;
    pTok->m_yoff = 4.0f;
    pTok->m_font = 2;
    pTok->m_scale = 1.0f;
    const uint32_t start = (*pIndex)++;
    uint32_t n = 0;
    uint16_t ch;
    while ((ch = text[start + n + 1]) != 0 && ch != 0x7c) {
        *pIndex = start + n + 2;
        name[n++] = (char)ch;
    }
    name[n] = 0;
    if (ch == 0)
        return false;

    uint32_t sid = StringToStringId(name, true);
    const Unk_JoypadCommand* pCmd =
        sub_0a44e30((Unk_Joypad*)((uint8_t*)g_1524a70.field_18 + 0xe50), sid);
    if (pCmd != NULL) {
        // INFERRED: a name pointer at command +0x20 (inside pad_1c of Unk_JoypadCommand).
        const char* alias = *(const char* const*)((const uint8_t*)pCmd + 0x20);
        if (alias != NULL) {
            strcpy(name, alias);
            sid = StringToStringId(name, true);
        }
    }

    if (sid == 0x5e9f46bfu) {
        pTok->m_code = 5;
        return true;
    }
    const bool swap = ((const uint8_t*)g_1524a70.field_00)[0x31d0] != 0;
    if (sid == (swap ? 0x369abd42u : 0x4c88cc2fu)) {
        pTok->m_code = 5;
        return true;
    }
    if (sid == 0x39c556aeu || sid == (swap ? 0x4c88cc2fu : 0x369abd42u)) {
        pTok->m_code = 2;
        return true;
    }

    switch ((int32_t)sid) {
    case (int32_t)0x539a5849: pTok->m_code = 9;    goto scale15a;
    case (int32_t)0x2c553fae: pTok->m_code = 7;
    scale15a:
        pTok->m_scale = 1.5f;
        pTok->m_yoff += -5.0f;
        return true;
    case (int32_t)0x5ed97e90: pTok->m_code = 8;    goto scale15b;
    case (int32_t)0x21161977: pTok->m_code = 6;
    scale15b:
        pTok->m_scale = 1.5f;
        pTok->m_yoff += -10.0f;
        return true;
    case (int32_t)0x4ad9ca1f:
        pTok->m_code = 1;
        pTok->m_scale = 0.8f;
        pTok->m_yoff += 6.0f;
        return true;
    case (int32_t)0x1042a19e: pTok->m_code = 0x12; goto scale07;
    case (int32_t)0x51c0836d: pTok->m_code = 0xc;  goto scale07;
    case (int32_t)0xdf26d59b: pTok->m_code = 0x15; goto scale07;
    case (int32_t)0x4f570c32: pTok->m_code = 0xd;
    scale07:
        pTok->m_scale = 0.7f;
        pTok->m_yoff += 10.0f;
        return true;
    case (int32_t)0x178cf9e1: pTok->m_code = 0x16; goto scale10;
    case (int32_t)0x8191ec26: pTok->m_code = 0x13; goto scale10;
    case (int32_t)0x96a2c505: pTok->m_code = 0x17; goto scale10;
    case (int32_t)0xeff713d3: pTok->m_code = 0x1a; goto scale10;
    case (int32_t)0x02eba4eb: pTok->m_code = 0x14;
    scale10:
        pTok->m_scale = 1.0f;
        return true;
    case (int32_t)0xc1a20490: pTok->m_code = 0x10; return true;
    case (int32_t)0x1c8b7ff8: pTok->m_code = 0x1c; return true;
    case (int32_t)0x999498f3: pTok->m_code = 0x1b; return true;
    case (int32_t)0x575b45fe: pTok->m_code = 0x18; return true;
    case (int32_t)0xe9786dfa: pTok->m_code = 0xb;  return true;
    case (int32_t)0x28942219: pTok->m_code = 0x19; return true;
    case (int32_t)0x75d48dde: pTok->m_code = 3;    return true;
    case (int32_t)0xbe6d6377: pTok->m_code = 0xf;  return true;
    case (int32_t)0x582cbc18: pTok->m_code = 0xe;  return true;
    case (int32_t)0x30476dc0: pTok->m_code = 0xa;  return true;
    case (int32_t)0x6b93dddb: pTok->m_code = 4;    return true;
    case (int32_t)0x3492e192:
        g_1a7c1f0 = 2;
        *pScale = 0.8f;
        return false;
    case (int32_t)0x53c8f183:
        g_1a7c1f0 = 1;
        *pScale = 1.5f;
        return false;
    case (int32_t)0x494ebc31:
        g_1a7c1f0 = 0;
        *pScale = 1.0f;
        pRun->m_color = __builtin_bswap32(pParams->m_color);
        return false;
    case (int32_t)0x50bfa21c:
        pRun->m_color = 0xd0ffff;
        return true;
    default:
        break;
    }

    if (name[0] != '@')
        return true;
    if (name[1] == 'C') {
        uint32_t v = 0xffffffff;
        if (sscanf(name + 2, "%x", &v) != 1)
            return false;
        const uint32_t raw = v;
        v = __builtin_bswap32(raw);
        const uint32_t base = pParams->m_color;
        uint32_t out;
        if (raw < 0x1000000) {
            out = v | (base & 0xff);
        } else {
            out = ((((v >> 24) * (base >> 24)) >> 8) << 24) |
                  (((((v >> 16) & 0xff) * ((base >> 16) & 0xff)) >> 8) << 16) |
                  (((((v >> 8) & 0xff) * ((base >> 8) & 0xff)) >> 8) << 8) |
                  (((v & 0xff) * (base & 0xff)) >> 8);
        }
        pRun->m_color = __builtin_bswap32(out);
        return false;
    }
    if (name[1] == 'R') {
        uint32_t v = 0xffffffff;
        if (sscanf(name + 2, "%x", &v) != 1)
            return false;
        v &= 0xffffff;
        const uint32_t base = pParams->m_color;
        if (v == 0xffffff) {
            pRun->m_color = __builtin_bswap32(base);
            return false;
        }
        uint32_t m = (base >> 8) & 0xff;
        if (((base >> 16) & 0xff) > m)
            m = (base >> 16) & 0xff;
        if ((base >> 24) > m)
            m = base >> 24;
        pRun->m_color = (base & 0xff) | (((v & 0xff) * m / 255) << 24) |
                        ((((v >> 8) & 0xff) * m / 255) << 16) | ((((v >> 16) & 0xff) * m / 255) << 8);
        return false;
    }
    return true;
}
