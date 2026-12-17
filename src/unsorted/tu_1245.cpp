// Reconstruction of TU 1245 (0xab0390..0xab0978, 10 functions): the screen-layout block
// g_179f820 (output size, aspect, safe-area values) and its screeninfo.cfg file.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string other than the "%s/cfg/screeninfo.cfg" format.
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1245.cpp (src/unsorted/AGENTS.md).
// Render evidence: BeginFrame and render-mgr.cpp call sub_0ab0600, which sets the output size.
// render-options.cpp and GameLoopUpdate call sub_0ab0670.  Every window/HUD drawing TU reads
// g_179f820 (width +0x08, height +0x0c) [V].
//
// g_179f820 is declared in unk/ndlib-io.h as Unk_179f820, which only types the fields up to +0x64.
// The constructor here writes 0x80 bytes, so this file works through Unk_ScreenInfoView.  That is
// a file-local view of the same object, not a second type; folding its fields into Unk_179f820 is
// left to that header's owner.  This TU constructs the object (static initialiser 0xab08f0), so
// it is its home, but it is not defined here because the declared type is too short.
// UNRESOLVED: the definition of g_179f820.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/startup.h"     // g_1524a70, PushAllocator, PopAllocator
#include "unk/ndlib-io.h"    // Unk_179f820, g_179f820, Unk_FileSystem, g_1743038
#include "unk/render.h"      // sub_0ab0600, sub_0ab0670 (declared there)
#include "unk/nd-tu-statics.h"

// File-local view of g_179f820 (see the header comment).  Offsets and constants [V]; roles [I].
struct Unk_ScreenInfoView
{
    uint32_t m_00;
    uint8_t  m_04;
    uint8_t  m_05;
    uint8_t  pad_06[2];
    uint32_t m_width;          // +0x08 1920 at construction
    uint32_t m_height;         // +0x0c 1080
    float    m_10;             // +0x10 1.0; height * m_18 / width after sub_0ab0600
    uint32_t m_14;
    float    m_18;             // +0x18 16/9 (0x3fe38e39)
    uint32_t m_1c;             // +0x1c 2560
    uint32_t m_20;             // +0x20 1216
    uint32_t m_24[4];          // +0x24 {width, height, width / 8, height / 4}
    uint32_t m_34[8];          // +0x34 reset by sub_0ab0680 (not set by the constructor)
    float    m_54;             // +0x54 60.0
    uint32_t m_58;
    uint8_t  m_5c;             // +0x5c read from screeninfo.cfg
    uint8_t  pad_5d[3];
    uint32_t m_60;             // +0x60 1; read from / written to screeninfo.cfg
    uint32_t m_64;
    uint32_t m_68;             // +0x68 read from / written to screeninfo.cfg
    bool     m_6c;             // +0x6c true: sub_0ab07a0 loads the file
    uint8_t  pad_6d[3];
    uint8_t  m_70[0x10];       // +0x70 read from screeninfo.cfg
};

static inline Unk_ScreenInfoView* ScreenInfo(Unk_179f820* p) { return (Unk_ScreenInfoView*)p; }

static void ScreenInfo_Construct(Unk_ScreenInfoView* p)
{
    p->m_00 = 0;
    p->m_05 = 0;
    p->m_04 = 0;
    p->m_14 = 0;
    p->m_18 = 16.0f / 9.0f;
    p->m_54 = 60.0f;
    p->m_58 = 0;
    p->m_1c = 0xa00;
    p->m_20 = 0x4c0;
    p->m_68 = 0;
    p->m_6c = true;
    p->m_60 = 1;
    p->m_64 = 0;
    p->m_5c = 0;
    memset(p->m_70, 0, sizeof(p->m_70));
    p->m_width = 0x780;
    p->m_height = 0x438;
    p->m_10 = 1.0f;
    p->m_24[0] = 0x780;   // rodata 0x116bf10 (0x116bf30 in the static initialiser; same values) [V]
    p->m_24[1] = 0x438;
    p->m_24[2] = 0xf0;
    p->m_24[3] = 0x10e;
}

// @func 0x00ab0390 sym=_ZL11sub_0ab0390PcmPKcz
// @func 0x00ab0450 sym=_ZL11sub_0ab0450PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab0390, sub_0ab0450)

// @func 0x00ab0570
// Constructor of the block (out of line; no callers).  INFERRED: it is the constructor that the
// static initialiser inlines.
void sub_0ab0570(Unk_179f820* p)
{
    ScreenInfo_Construct(ScreenInfo(p));
}

// @func 0x00ab0600
// Sets the output size for mode 1..8; any other mode gives 3840 x 2160 [V rodata 0x116bfa0 /
// 0x116bfc0].
void sub_0ab0600(Unk_179f820* p, uint32_t mode)
{
    static const uint32_t s_widths[8]  = { 0xe60, 0xdc0, 0xd20, 0xc80, 0xb40, 0xa00, 0x8c0, 0x780 };
    static const uint32_t s_heights[8] = { 0x816, 0x7bc, 0x762, 0x708, 0x654, 0x5a0, 0x4ec, 0x438 };
    Unk_ScreenInfoView* s = ScreenInfo(p);
    uint32_t h, w;  // Q14: declaration order (register order)
    int32_t index = (int32_t)mode - 1;
    if ((uint32_t)index <= 7) {
        w = s_widths[index];
        h = s_heights[index];
    } else {
        h = 0x870;
        w = 0xf00;
    }
    s->m_width = w;
    s->m_height = h;
    s->m_10 = (float)h * s->m_18 / (float)w;
    s->m_24[2] = w >> 3;
    s->m_24[3] = h >> 2;
    s->m_24[0] = w;
    s->m_24[1] = h;
}

// @func 0x00ab0670
// Returns true [V].
bool sub_0ab0670(const Unk_179f820* p)
{
    return true;
}

// @func 0x00ab0680
// Resets +0x34..+0x53 from the constant at 0x116bf40 [V] (called by GameSystemInitInternal).
void sub_0ab0680(Unk_179f820* p)
{
    static const uint32_t s_default[8] = { 0x49c, 0x2a4, 0x32, 0x16, 0x4cd, 0x2b9, 0x4ce, 0x2ba };
    memcpy(ScreenInfo(p)->m_34, s_default, sizeof(s_default));
}

// @func 0x00ab0690
// Empty; no callers [V].
void sub_0ab0690()
{
}

// @func 0x00ab06a0
// Writes the cfg file `path` in allocator context 8 (open flags 0x242) [V]:
//   a 0 byte, then a 1 byte where the loader reads +0x5c, then +0x68, then a fixed 16-byte block
//   {0, 0, 1080.0f, 720.0f} (rodata 0x116bf20) where the loader reads +0x70, then +0x60.
// Original behaviour kept: +0x5c and +0x70 themselves are not written.  No callers found.
void sub_0ab06a0(Unk_179f820* p, const char* path)
{
    Unk_ScreenInfoView* s = ScreenInfo(p);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    int32_t fh;
    if (g_1743038.sub_0a489b0(path, &fh, 0x242, 0) <= 0) {
        static const uint32_t s_block[4] = { 0, 0, 0x44870000, 0x44340000 };
        uint32_t block[4];
        memcpy(block, s_block, sizeof(block));
        uint8_t version = 0;
        uint8_t flag = 1;
        g_1743038.sub_0a48d30(fh, &version, 1, 0);
        g_1743038.sub_0a48d30(fh, &flag, 1, 0);
        g_1743038.sub_0a48d30(fh, &s->m_68, 4, 0);
        g_1743038.sub_0a48d30(fh, block, 0x10, 0);
        g_1743038.sub_0a48d30(fh, &s->m_60, 4, 0);
        g_1743038.sub_0a48ab0(fh);
    }
    PopAllocator();
}

// @func 0x00ab07a0
// When +0x6c is set, reads "<dir>/cfg/screeninfo.cfg": one byte that is skipped, then +0x5c,
// +0x68, +0x70 and +0x60 [V].  The directory is the text at game interface +0x918 (UNRESOLVED,
// as in tu_1283.cpp).  No callers found.
void sub_0ab07a0(Unk_179f820* p)
{
    Unk_ScreenInfoView* s = ScreenInfo(p);
    if (!s->m_6c)
        return;
    char path[0x100];
    sprintf(path, "%s/cfg/screeninfo.cfg", (const char*)g_1524a70.field_00 + 0x918);
    // The allocator context slot is reused for the file handle [V rbp-0x18].
    union { Unk_AllocContext ctx; int32_t fh; } u;
    u.ctx.field_00 = 8;
    PushAllocator(&u.ctx, "", 0, "");
    if (g_1743038.sub_0a489b0(path, &u.fh, 0, 0) <= 0) {
        uint8_t skipped;
        g_1743038.sub_0a48c00(u.fh, &skipped, 1, NULL, 0, 0);
        g_1743038.sub_0a48c00(u.fh, &s->m_5c, 1, NULL, 0, 0);
        g_1743038.sub_0a48c00(u.fh, &s->m_68, 4, NULL, 0, 0);
        g_1743038.sub_0a48c00(u.fh, s->m_70, 0x10, NULL, 0, 0);
        g_1743038.sub_0a48c00(u.fh, &s->m_60, 4, NULL, 0, 0);
        g_1743038.sub_0a48ab0(u.fh);
    }
    PopAllocator();
}

// @func 0x00ab08f0 sym=_GLOBAL__sub_I_tu_1245.cpp
// Static initialiser: the constructor above, inlined on g_179f820 [V].
static struct Unk_Init1245
{
    Unk_Init1245()
    {
        ScreenInfo_Construct(ScreenInfo(&g_179f820));
    }
} s_init1245;
