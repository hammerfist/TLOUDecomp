// Reconstruction of shared/src/ndlib/render/dev/render-options.cpp (TU 1279,
// 0xaead30..0xaebfdb, 30 functions, all reconstructed here) by render-1; the constructor and
// the static initialiser by render-35.  Path from the
// __FILE__ string of its asserts.
//
// Accessors of the render debug options (Unk_RenderOptions, unk/render.h; one instance,
// g_181a770).  Most test the mode field_000 (values 1..6; their meaning is UNRESOLVED).
//
// The constructor 0xaeaf10 (render-35) is 3006 bytes of default stores over the whole 0x801
// byte block, most at offsets nothing else touches; it writes them through offset macros.  The
// static initialiser 0xaebfd0 calls it for g_181a770.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // g_1524a70
#include "unk/process.h"       // Unk_1524a70_18
#include "unk/ndlib-util.h"    // sub_09b1e60, sub_09b1f00
#include "unk/ndlib-io.h"      // g_179f820
#include "unk/simd-vec.h"
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/dev/render-options.cpp";

static const int32_t kMaxNumHirezCapturePass = 64;   // name from assert text; value [V]

// @func 0x00aead30 sym=_ZL11sub_0aead30PcmPKcz
// @func 0x00aeadf0 sym=_ZL11sub_0aeadf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aead30, sub_0aeadf0)

// @func 0x00aebad0
void sub_0aebad0(Unk_RenderOptions* p, float degrees)
{
    p->field_24c = degrees;
    p->field_250 = tanf(degrees * 3.14159274f / 360.0f);
}

// @func 0x00aebb10
void sub_0aebb10(Unk_RenderOptions* p)
{
    p->field_250 = tanf(p->field_24c * 3.14159274f / 360.0f);
}

// @func 0x00aebb50
bool sub_0aebb50(const Unk_RenderOptions* p) { return p->field_000 == 3; }

// @func 0x00aebb60
bool sub_0aebb60(const Unk_RenderOptions* p) { return p->field_000 == 2; }

// @func 0x00aebb70
bool sub_0aebb70(const Unk_RenderOptions* p)
{
    return p->field_000 == 2 || p->field_000 == 4 || p->field_000 == 5;
}

// @func 0x00aebb90
bool sub_0aebb90(const Unk_RenderOptions* p) { return p->field_000 == 2 || p->field_000 == 3; }

// @func 0x00aebba0
bool sub_0aebba0(const Unk_RenderOptions* p) { return p->field_000 == 4 || p->field_000 == 5; }

// @func 0x00aebbb0
bool sub_0aebbb0(const Unk_RenderOptions* p) { return p->field_000 == 5; }

// @func 0x00aebbc0
bool sub_0aebbc0(const Unk_RenderOptions* p)
{
    // Q14: cases 2 and 3 are separate bodies and the result is returned once: the original
    // tests 2 and 3 as two equalities (not a range) and shares the flag's ret with case 4/5.
    bool result;
    switch (p->field_000) {
    case 4:
    case 5:
        result = true;
        break;
    case 2:
        result = p->field_69e != 0;
        break;
    case 3:
        result = p->field_69e != 0;
        break;
    default:
        return false;
    }
    return result;
}

// @func 0x00aebbf0
bool sub_0aebbf0(const Unk_RenderOptions* p) { return p->field_000 == 4; }

// @func 0x00aebc00
bool sub_0aebc00(const Unk_RenderOptions* p)
{
    switch (p->field_000) {
    case 4:
    case 5:
        break;
    case 2:
    case 3:
        if (!p->field_69e)
            return false;
        break;
    default:
        return false;
    }
    return p->field_69f != 0;
}

// @func 0x00aebc30
bool sub_0aebc30(const Unk_RenderOptions* p) { return p->field_000 == 1 || p->field_000 == 6; }

// @func 0x00aebc50
bool sub_0aebc50(const Unk_RenderOptions* p)
{
    return sub_0aebb50(p) || sub_0aebc30(p);
}

// @func 0x00aebc70
// Used by the screenshot code to pick the raw output path.
bool sub_0aebc70(const Unk_RenderOptions* p)
{
    if (p->field_000 != 6)
        return false;
    return p->field_6a2 != 0;
}

// @func 0x00aebc90
bool sub_0aebc90(const Unk_RenderOptions* p) { return p->field_000 == 6; }

// @func 0x00aebca0
int32_t* sub_0aebca0(Unk_RenderOptions* p) { return &p->field_004; }

// @func 0x00aebcb0
int32_t* sub_0aebcb0(Unk_RenderOptions* p) { return &p->field_008; }

// @func 0x00aebcc0
int32_t sub_0aebcc0(const Unk_RenderOptions* p) { return p->field_000; }

// @func 0x00aebcd0
int32_t sub_0aebcd0(const Unk_RenderOptions* p)
{
    int32_t side = 2 * p->field_48c - 1;
    return side * side + 1;
}

// @func 0x00aebce0
int32_t sub_0aebce0(const Unk_RenderOptions* p, int32_t n)
{
    (void)p;
    int32_t side = 2 * n - 1;
    return side * side + 1;
}

// @func 0x00aebcf0
// True when the pass's frame has been fully processed: the frame block of the recorded frame
// number (sub_09b1e60) still holds that frame and its +0x9e0 word is set.
bool IsHiresCaptureFrameDone(const Unk_RenderOptions* p, uint32_t frame)
{
    RECON_ASSERT(frame < (uint32_t)kMaxNumHirezCapturePass, "frame >= 0 && frame < kMaxNumHirezCapturePass", s_file,
                 "IsHiresCaptureFrameDone", 0x2c0);
    if (!p->field_498[(int32_t)frame])
        return false;
    const uint8_t* block = (const uint8_t*)sub_09b1e60(p->field_498[(int32_t)frame]);
    if (*(const int64_t*)block != p->field_498[(int32_t)frame])
        return false;
    return *(const uint64_t*)(block + 0x9e0) != 0;
}

// @func 0x00aebd70
// For pass m_subPixelIdx (1 .. (2n-1)^2): scale n and the tile offset (col + 1 - n,
// row + 1 - n) of pass - 1 in a (2n-1)-wide grid; records the current frame number for the
// pass the first time.  Otherwise (1, 1, 0, 0).
Unk_Vec4 GetCameraScaleOffset(Unk_RenderOptions* p)
{
    int32_t idx = p->m_subPixelIdx;
    if (idx > 0) {
        int32_t side = 2 * p->field_48c - 1;
        if ((uint32_t)idx < (uint32_t)(side * side + 1)) {
            int32_t row = (idx - 1) / side;
            int32_t col = (idx - 1) % side;
            RECON_ASSERT(idx < kMaxNumHirezCapturePass, "m_subPixelIdx < kMaxNumHirezCapturePass", s_file,
                         "GetCameraScaleOffset", 0x2d2);
            if (!p->field_498[p->m_subPixelIdx])
                p->field_498[p->m_subPixelIdx] = *(const int64_t*)sub_09b1f00();
            int32_t n = p->field_48c;
            float scale = (float)(uint32_t)n;
            float x = (float)(col + (1 - n));
            float y = (float)(row + (1 - n));
            return Unk_Vec4(_mm_setr_ps(scale, scale, x, y));
        }
    }
    return Unk_Vec4(_mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
}

// @func 0x00aebea0
void sub_0aebea0(Unk_RenderOptions* p, int32_t value) { p->field_008 = value; }

// @func 0x00aebeb0
// field_000 = field_004, or field_008 when field_004 is 0; a value of 4 becomes 1 when
// sub_0ab0670 says no (it always says yes).
void sub_0aebeb0(Unk_RenderOptions* p)
{
    int32_t a = p->field_004;
    int32_t b = p->field_008;
    int32_t second = (b == 4 && !sub_0ab0670(&g_179f820)) ? 1 : b;
    int32_t mode = (a == 4 && !sub_0ab0670(&g_179f820)) ? 1 : a;
    if (mode == 0)
        mode = second;
    if (p->field_000 != mode)
        p->field_000 = mode;
}

// @func 0x00aebf30
int32_t sub_0aebf30(const Unk_RenderOptions* p)
{
    int32_t value = p->field_414;
    int32_t result = (*(const int32_t*)(g_1526120 + 0x98) == 0) ? value : 0;
    return value == 0 ? value : result;
}

// @func 0x00aebf50
// On: default clock period 30 and, unless field_0e5, three game-interface flags set; off:
// the flags cleared and the period 10.
void sub_0aebf50(Unk_RenderOptions* p, bool on)
{
    if (p->field_470 == on)
        return;
    if (on) {
        g_1524a70.field_18->field_20 = 30.0f;
        if (!p->field_0e5) {
            uint8_t* iface = (uint8_t*)g_1524a70.field_00;
            iface[0x2e85] = 1;
            iface[0x2e89] = 1;
            iface[0x2e87] = 1;
        }
    } else {
        uint8_t* iface = (uint8_t*)g_1524a70.field_00;
        iface[0x2e85] = 0;
        iface[0x2e89] = 0;
        iface[0x2e87] = 0;
        g_1524a70.field_18->field_20 = 10.0f;
    }
    p->field_470 = on;
}

// Field stores of the constructor, by offset.  INFERRED: the field types (int, float, byte)
// are chosen from the stored constants; stores the compiler merged (word/dword/qword writes
// of 0/1 bytes at odd offsets) are written as byte stores.  The fields are not declared in
// Unk_RenderOptions because no reconstructed code reads them yet.
#define RO_U8(p, off)  (*(uint8_t*)((uint8_t*)(p) + (off)))
#define RO_U16(p, off) (*(uint16_t*)((uint8_t*)(p) + (off)))
#define RO_I32(p, off) (*(int32_t*)((uint8_t*)(p) + (off)))
#define RO_F32(p, off) (*(float*)((uint8_t*)(p) + (off)))
#define RO_I64(p, off) (*(int64_t*)((uint8_t*)(p) + (off)))

// @func 0x00aeaf10
// Constructor of the render options (0x801 bytes: the other caller, 0xef90, constructs a copy
// in an allocated block and copies 0x801 bytes).  Stores the defaults in the order the
// machine code does; +0x0c8..+0x0ca, +0x035, +0x0cf and +0x7b8 are written twice (the second
// group is kept: the original stores both).  The field_498 array is not initialised.
void sub_0aeaf10(Unk_RenderOptions* p)
{
    RO_I32(p, 0x000) = 1;
    RO_I32(p, 0x004) = 0;
    RO_I32(p, 0x008) = 1;
    RO_I32(p, 0x00c) = -1;
    RO_U8(p, 0x010) = 0;
    RO_U8(p, 0x011) = 0;
    RO_I64(p, 0x018) = 0;
    RO_F32(p, 0x020) = 0.1f;
    RO_F32(p, 0x024) = 1.0f;
    RO_I32(p, 0x028) = 2;
    RO_I32(p, 0x02c) = 2;
    RO_U8(p, 0x030) = 0;
    RO_U8(p, 0x031) = 1;
    RO_U8(p, 0x032) = 1;
    RO_U8(p, 0x033) = 1;
    RO_U16(p, 0x034) = 0;
    RO_U8(p, 0x036) = 0;
    RO_U8(p, 0x040) = 0;
    RO_I64(p, 0x038) = 0;
    RO_U8(p, 0x0c8) = 1;
    RO_U8(p, 0x0c9) = 1;
    RO_U16(p, 0x0d2) = 0;
    RO_U8(p, 0x0ca) = 0;
    RO_U8(p, 0x0cb) = 0;
    RO_U8(p, 0x0cc) = 0;
    RO_U8(p, 0x0cd) = 0;
    RO_U8(p, 0x0ce) = 0;
    RO_U8(p, 0x0cf) = 0;
    RO_U8(p, 0x0d0) = 0;
    RO_U8(p, 0x0d1) = 0;
    RO_U8(p, 0x0d4) = 1;
    RO_U8(p, 0x0d5) = 0;
    RO_U8(p, 0x0d6) = 0;
    RO_U8(p, 0x0d7) = 1;
    RO_U8(p, 0x0d8) = 0;
    RO_U8(p, 0x0d9) = 1;
    RO_U8(p, 0x0da) = 1;
    RO_U8(p, 0x0e8) = 0;
    RO_U8(p, 0x0e9) = 0;
    RO_U8(p, 0x0eb) = 0;
    RO_U8(p, 0x0ec) = 0;
    RO_U8(p, 0x0e3) = 0;
    RO_U8(p, 0x0e4) = 0;
    RO_U8(p, 0x0e5) = 0;
    RO_U8(p, 0x0e6) = 0;
    RO_U8(p, 0x0db) = 0;
    RO_U8(p, 0x0dc) = 0;
    RO_U8(p, 0x0dd) = 0;
    RO_U8(p, 0x0de) = 0;
    RO_U8(p, 0x0df) = 0;
    RO_U8(p, 0x0e0) = 0;
    RO_U8(p, 0x0e1) = 0;
    RO_U8(p, 0x0e2) = 0;
    RO_U8(p, 0x0ed) = 1;
    RO_I32(p, 0x0f0) = 8;
    RO_U8(p, 0x0fa) = 1;
    RO_U8(p, 0x0fc) = 0;
    RO_U8(p, 0x0fd) = 1;
    RO_I32(p, 0x100) = 3;
    RO_I32(p, 0x104) = 0;
    RO_I32(p, 0x10c) = 0x40;
    RO_I32(p, 0x110) = 4;
    RO_I32(p, 0x114) = 2;
    RO_F32(p, 0x118) = 1.0f;
    RO_F32(p, 0x11c) = 0.0f;
    RO_F32(p, 0x120) = 0.0f;
    RO_F32(p, 0x124) = 1.0f;
    RO_F32(p, 0x128) = 8e+01f;
    RO_I32(p, 0x130) = 0;
    RO_I32(p, 0x134) = 1;
    RO_F32(p, 0x138) = 3.6e+02f;
    RO_I32(p, 0x13c) = 0x24;
    RO_U8(p, 0x140) = 0;
    RO_F32(p, 0x144) = 0.5f;
    RO_U16(p, 0x148) = 0;
    RO_U8(p, 0x14a) = 0;
    RO_U8(p, 0x14f) = 1;
    RO_U8(p, 0x150) = 1;
    RO_U8(p, 0x14b) = 1;
    RO_U8(p, 0x14c) = 1;
    RO_U8(p, 0x14d) = 1;
    RO_U8(p, 0x14e) = 1;
    RO_U8(p, 0x151) = 0;
    RO_U8(p, 0x152) = 0;
    RO_U8(p, 0x153) = 1;
    RO_U8(p, 0x154) = 1;
    RO_U8(p, 0x155) = 0;
    RO_U8(p, 0x156) = 0;
    RO_U8(p, 0x157) = 0;
    RO_I32(p, 0x158) = 1;
    RO_I32(p, 0x15c) = 4;
    RO_I32(p, 0x160) = 4;
    RO_I32(p, 0x164) = 6;
    RO_U8(p, 0x168) = 0;
    RO_U8(p, 0x169) = 0;
    RO_U8(p, 0x16b) = 0;
    RO_U8(p, 0x16c) = 1;
    RO_U8(p, 0x16d) = 1;
    RO_U8(p, 0x16e) = 0;
    RO_U8(p, 0x16f) = 0;
    RO_U8(p, 0x170) = 0;
    RO_U8(p, 0x171) = 1;
    RO_U8(p, 0x172) = 0;
    RO_U8(p, 0x173) = 0;
    RO_U8(p, 0x174) = 1;
    RO_U8(p, 0x175) = 1;
    RO_U8(p, 0x176) = 1;
    RO_U8(p, 0x177) = 1;
    RO_U16(p, 0x178) = 0;
    RO_U8(p, 0x17a) = 1;
    RO_U8(p, 0x183) = 0;
    RO_U8(p, 0x17b) = 0;
    RO_U8(p, 0x17c) = 0;
    RO_U8(p, 0x17d) = 0;
    RO_U8(p, 0x17e) = 0;
    RO_U8(p, 0x17f) = 0;
    RO_U8(p, 0x180) = 0;
    RO_U8(p, 0x181) = 0;
    RO_U8(p, 0x182) = 0;
    RO_F32(p, 0x184) = 1.0f;
    RO_F32(p, 0x188) = 1.5f;
    RO_I32(p, 0x198) = 0;
    RO_U8(p, 0x19c) = 0;
    RO_U16(p, 0x194) = 0;
    RO_I64(p, 0x18c) = 0;
    RO_F32(p, 0x1a0) = 0.4f;
    RO_F32(p, 0x1a4) = 0.7f;
    RO_F32(p, 0x1a8) = 0.7f;
    RO_F32(p, 0x1ac) = 0.0f;
    RO_I32(p, 0x1b0) = 0;
    RO_U8(p, 0x1b8) = 1;
    RO_U8(p, 0x1b4) = 1;
    RO_U8(p, 0x1b5) = 1;
    RO_U8(p, 0x1b6) = 1;
    RO_U8(p, 0x1b7) = 1;
    RO_F32(p, 0x1bc) = 0.75f;
    RO_F32(p, 0x1c0) = 0.166f;
    RO_F32(p, 0x1c4) = 0.0833f;
    RO_F32(p, 0x1c8) = 16.0f;
    RO_F32(p, 0x1cc) = 16.0f;
    RO_I32(p, 0x1d0) = 0;
    RO_U8(p, 0x1d4) = 0;
    RO_U8(p, 0x1d5) = 1;
    RO_U8(p, 0x1d6) = 1;
    RO_I32(p, 0x1d8) = 8;
    RO_I32(p, 0x1dc) = 0;
    RO_I32(p, 0x1e0) = 0;
    RO_I32(p, 0x1e4) = 0;
    RO_I32(p, 0x1e8) = -1;
    RO_I32(p, 0x1ec) = 0;
    RO_I32(p, 0x1f0) = -1;
    RO_U8(p, 0x1f4) = 0;
    RO_F32(p, 0x1f8) = 1.0f;
    RO_U8(p, 0x1fc) = 0;
    RO_U8(p, 0x1fd) = 0;
    RO_U8(p, 0x1fe) = 0;
    RO_F32(p, 0x200) = 4.0f;
    RO_U8(p, 0x209) = 0;
    RO_U8(p, 0x20a) = 0;
    RO_U8(p, 0x20b) = 0;
    RO_U8(p, 0x20c) = 0;
    RO_U8(p, 0x20d) = 0;
    RO_U8(p, 0x20e) = 0;
    RO_U8(p, 0x20f) = 0;
    RO_U8(p, 0x210) = 0;
    RO_I64(p, 0x204) = 0;
    RO_U8(p, 0x211) = 1;
    RO_U8(p, 0x212) = 0;
    RO_U8(p, 0x213) = 0;
    RO_U8(p, 0x214) = 0;
    RO_U8(p, 0x215) = 0;
    RO_U8(p, 0x216) = 1;
    RO_U8(p, 0x217) = 1;
    RO_U8(p, 0x218) = 0;
    RO_U8(p, 0x219) = 1;
    RO_U8(p, 0x21a) = 1;
    RO_U8(p, 0x21b) = 1;
    RO_U8(p, 0x21c) = 0;
    RO_U8(p, 0x21d) = 0;
    RO_F32(p, 0x220) = 0.7f;
    RO_F32(p, 0x224) = 1.0f;
    RO_F32(p, 0x228) = 75.0f;
    RO_F32(p, 0x22c) = 0.0f;
    RO_I32(p, 0x230) = 0;
    RO_F32(p, 0x234) = 1.0f;
    RO_U8(p, 0x238) = 0;
    RO_F32(p, 0x23c) = 4.0f;
    RO_F32(p, 0x240) = 0.3f;
    RO_F32(p, 0x244) = 5.0f;
    RO_I32(p, 0x248) = 1;
    RO_F32(p, 0x254) = 0.1f;
    RO_F32(p, 0x338) = 1.0f;
    RO_F32(p, 0x33c) = 0.4f;
    RO_F32(p, 0x340) = 0.1f;
    RO_U8(p, 0x34c) = 1;
    // +0x34d..+0x35c: one 16-byte zero store (byte fields assumed).
    RO_U8(p, 0x34d) = 0;
    RO_U8(p, 0x34e) = 0;
    RO_U8(p, 0x34f) = 0;
    RO_U8(p, 0x350) = 0;
    RO_U8(p, 0x351) = 0;
    RO_U8(p, 0x352) = 0;
    RO_U8(p, 0x353) = 0;
    RO_U8(p, 0x354) = 0;
    RO_U8(p, 0x355) = 0;
    RO_U8(p, 0x356) = 0;
    RO_U8(p, 0x357) = 0;
    RO_U8(p, 0x358) = 0;
    RO_U8(p, 0x359) = 0;
    RO_U8(p, 0x35a) = 0;
    RO_U8(p, 0x35b) = 0;
    RO_U8(p, 0x35c) = 0;
    RO_F32(p, 0x360) = 1.0f;
    RO_U8(p, 0x364) = 1;
    RO_U8(p, 0x365) = 0;
    RO_I32(p, 0x368) = 0;
    RO_I32(p, 0x378) = 0;
    RO_I32(p, 0x37c) = 3;
    RO_U8(p, 0x380) = 0;
    RO_F32(p, 0x384) = 3e+01f;
    RO_F32(p, 0x388) = 4e+01f;
    RO_F32(p, 0x38c) = 1.0f;
    RO_U8(p, 0x394) = 0;
    RO_F32(p, 0x398) = 2.0f;
    RO_I32(p, 0x39c) = 0;
    RO_I32(p, 0x3a0) = 0;
    RO_I32(p, 0x3a4) = 1;
    RO_U8(p, 0x3a8) = 0;
    RO_U8(p, 0x3a9) = 0;
    RO_I32(p, 0x3ac) = 0x10;
    RO_U8(p, 0x3b8) = 0;
    RO_I64(p, 0x3b0) = 0;
    RO_I32(p, 0x3bc) = -1;
    RO_I32(p, 0x3c0) = -1;
    RO_I32(p, 0x3c4) = 1;
    RO_U8(p, 0x3c8) = 0;
    RO_U8(p, 0x3c9) = 0;
    RO_U8(p, 0x3ca) = 0;
    RO_F32(p, 0x3cc) = 1.0f;
    RO_F32(p, 0x3d0) = 1.0f;
    RO_F32(p, 0x3d4) = 0.8f;
    RO_I32(p, 0x3d8) = 0x14;
    RO_U8(p, 0x3dc) = 1;
    RO_U8(p, 0x3dd) = 0;
    RO_U8(p, 0x3de) = 0;
    RO_U8(p, 0x3df) = 0;
    RO_U8(p, 0x3e0) = 0;
    RO_U8(p, 0x3e1) = 0;
    RO_U8(p, 0x3e2) = 0;
    RO_U8(p, 0x3e3) = 0;
    RO_U8(p, 0x3e4) = 0;
    RO_F32(p, 0x3e8) = 15.0f;
    RO_U8(p, 0x3ed) = 0;
    RO_U8(p, 0x3ee) = 0;
    RO_U8(p, 0x3ef) = 0;
    RO_U8(p, 0x3f0) = 0;
    RO_U8(p, 0x3f2) = 0;
    RO_U8(p, 0x3f3) = 0;
    RO_U8(p, 0x3f4) = 0;
    RO_U8(p, 0x3f5) = 0;
    RO_U8(p, 0x3f6) = 1;
    RO_F32(p, 0x3f8) = 0.0f;
    RO_F32(p, 0x3fc) = 5e+01f;
    RO_F32(p, 0x400) = 1e+02f;
    RO_F32(p, 0x404) = 0.0f;
    RO_U8(p, 0x408) = 0;
    RO_U8(p, 0x409) = 0;
    RO_U8(p, 0x40a) = 1;
    RO_F32(p, 0x40c) = 6.0f;
    RO_U8(p, 0x410) = 0;
    RO_U8(p, 0x411) = 0;
    RO_U8(p, 0x412) = 1;
    RO_I32(p, 0x414) = 1;
    RO_U8(p, 0x418) = 1;
    RO_I32(p, 0x41c) = 0x50;
    RO_F32(p, 0x420) = 25.0f;
    RO_F32(p, 0x424) = 0.8f;
    RO_I32(p, 0x428) = 0;
    RO_U8(p, 0x42c) = 0;
    RO_U8(p, 0x42d) = 0;
    RO_U8(p, 0x42e) = 1;
    RO_U8(p, 0x42f) = 1;
    RO_F32(p, 0x430) = 0.001f;
    RO_F32(p, 0x434) = 2.0f;
    RO_F32(p, 0x438) = 1.0f;
    RO_F32(p, 0x43c) = 0.8f;
    RO_F32(p, 0x440) = 0.002f;
    RO_I32(p, 0x444) = 1;
    RO_I32(p, 0x448) = 1;
    RO_I32(p, 0x44c) = 0;
    RO_I32(p, 0x450) = 1;
    RO_I32(p, 0x454) = 2;
    RO_F32(p, 0x458) = 0.0f;
    RO_F32(p, 0x45c) = 0.0f;
    RO_F32(p, 0x460) = 0.0f;
    RO_F32(p, 0x464) = 1.0f;
    RO_F32(p, 0x468) = 1.0f;
    RO_F32(p, 0x46c) = 1.0f;
    RO_U8(p, 0x470) = 0;
    RO_U8(p, 0x471) = 0;
    RO_U8(p, 0x472) = 0;
    RO_U8(p, 0x473) = 1;
    RO_U8(p, 0x474) = 0;
    RO_U8(p, 0x475) = 0;
    RO_U8(p, 0x476) = 0;
    RO_F32(p, 0x478) = 1.0f;
    RO_U8(p, 0x47c) = 0;
    RO_U8(p, 0x47d) = 0;
    RO_I32(p, 0x488) = 0;
    RO_U8(p, 0x486) = 0;
    RO_U16(p, 0x484) = 0;
    RO_I32(p, 0x480) = 0;
    RO_I32(p, 0x48c) = 2;
    RO_I32(p, 0x490) = -1;
    RO_U8(p, 0x69e) = 0;
    RO_U16(p, 0x69c) = 0;
    RO_I32(p, 0x698) = 0;
    RO_U8(p, 0x69f) = 1;
    RO_U8(p, 0x6a0) = 0;
    RO_U8(p, 0x6a1) = 0;
    RO_U8(p, 0x6a2) = 0;
    RO_I32(p, 0x6a4) = 0;
    RO_I32(p, 0x6a8) = 0;
    RO_F32(p, 0x6ac) = 0.3f;
    RO_F32(p, 0x6b0) = 2.0f;
    RO_F32(p, 0x6b4) = 0.3f;
    RO_F32(p, 0x6b8) = 1.0f;
    RO_F32(p, 0x6bc) = 2.0f;
    RO_F32(p, 0x6c0) = -1.2f;
    RO_F32(p, 0x6c4) = 0.1f;
    RO_F32(p, 0x6c8) = 0.0f;
    RO_I32(p, 0x6cc) = 0;
    RO_I32(p, 0x6d0) = 0;
    RO_U8(p, 0x6d4) = 1;
    RO_U8(p, 0x6d5) = 1;
    RO_U8(p, 0x6d6) = 0;
    RO_U8(p, 0x6d7) = 1;
    RO_U8(p, 0x6d8) = 1;
    RO_U8(p, 0x6de) = 0;
    RO_U8(p, 0x6da) = 0;
    RO_U8(p, 0x6db) = 0;
    RO_U8(p, 0x6dc) = 0;
    RO_U8(p, 0x6dd) = 0;
    RO_U8(p, 0x6df) = 1;
    RO_U8(p, 0x6e0) = 1;
    RO_U8(p, 0x6e5) = 0;
    RO_U8(p, 0x6e1) = 0;
    RO_U8(p, 0x6e2) = 0;
    RO_U8(p, 0x6e3) = 0;
    RO_U8(p, 0x6e4) = 0;
    RO_U8(p, 0x6e6) = 1;
    RO_U8(p, 0x6e7) = 1;
    RO_I32(p, 0x6f0) = 0;
    RO_U16(p, 0x6ec) = 0;
    RO_I32(p, 0x6e8) = 0;
    RO_I32(p, 0x708) = 7;
    RO_U8(p, 0x70c) = 0;
    RO_U8(p, 0x70d) = 0;
    RO_U8(p, 0x70e) = 0;
    RO_U8(p, 0x70f) = 1;
    RO_F32(p, 0x710) = 3.0f;
    RO_F32(p, 0x714) = 1.5f;
    RO_F32(p, 0x718) = 7.0f;
    RO_I32(p, 0x71c) = 0;
    RO_F32(p, 0x720) = 0.3f;
    RO_F32(p, 0x724) = 0.6f;
    RO_U8(p, 0x728) = 0;
    RO_I32(p, 0x72c) = 0x80;
    RO_F32(p, 0x730) = 15.0f;
    RO_U8(p, 0x734) = 0;
    RO_F32(p, 0x738) = 0.1f;
    RO_U8(p, 0x73c) = 0;
    RO_U8(p, 0x73d) = 0;
    RO_I32(p, 0x740) = 0;
    RO_I32(p, 0x744) = -1;
    RO_I32(p, 0x748) = 0;
    RO_U8(p, 0x74c) = 1;
    RO_I64(p, 0x750) = 0;
    RO_U8(p, 0x758) = 0;
    RO_U8(p, 0x7ac) = 1;
    RO_U8(p, 0x7ad) = 1;
    RO_U8(p, 0x7ae) = 0;
    RO_U8(p, 0x7af) = 0;
    RO_U8(p, 0x7b0) = 0;
    RO_U8(p, 0x7b5) = 1;
    RO_U8(p, 0x7b1) = 1;
    RO_U8(p, 0x7b2) = 1;
    RO_U8(p, 0x7b3) = 1;
    RO_U8(p, 0x7b4) = 1;
    RO_I32(p, 0x7b8) = 0;
    RO_I32(p, 0x7bc) = 1;
    RO_U8(p, 0x7ca) = 0;
    RO_U8(p, 0x7cb) = 0;
    RO_U8(p, 0x7cc) = 0;
    RO_U8(p, 0x7cd) = 0;
    RO_U8(p, 0x7c2) = 0;
    RO_U8(p, 0x7c3) = 0;
    RO_U8(p, 0x7c4) = 0;
    RO_U8(p, 0x7c5) = 0;
    RO_U8(p, 0x7c6) = 0;
    RO_U8(p, 0x7c7) = 0;
    RO_U8(p, 0x7c8) = 0;
    RO_U8(p, 0x7c9) = 0;
    RO_U8(p, 0x7ce) = 1;
    RO_U8(p, 0x7cf) = 0;
    RO_U8(p, 0x7d0) = 0;
    RO_U8(p, 0x7d1) = 1;
    RO_U8(p, 0x7d2) = 0;
    RO_I32(p, 0x7d4) = 0x65;
    RO_U8(p, 0x7d8) = 0;
    RO_U8(p, 0x7d9) = 1;
    RO_I32(p, 0x7e4) = 0;
    RO_U8(p, 0x7e0) = 0;
    RO_U16(p, 0x7de) = 0;
    RO_U8(p, 0x7da) = 0;
    RO_U8(p, 0x7db) = 0;
    RO_U8(p, 0x7dc) = 0;
    RO_U8(p, 0x7dd) = 0;
    RO_I32(p, 0x7e8) = -1;
    RO_I32(p, 0x7ec) = 0;
    RO_F32(p, 0x7f0) = 3e+02f;
    RO_F32(p, 0x7f4) = 1e+01f;
    RO_F32(p, 0x7f8) = 1.0f;
    RO_I32(p, 0x7fc) = 0;
    RO_U8(p, 0x800) = 1;
    // +0x24c / +0x250: 75 degrees and its folded tanf(75 * pi / 360), the values
    // sub_0aebad0(p, 75.0f) would store.
    RO_F32(p, 0x24c) = 75.0f;
    RO_F32(p, 0x250) = 0.7673271f;
    RO_I32(p, 0x258) = 1;
    RO_U8(p, 0x344) = 0;
    RO_F32(p, 0x264) = 1e+07f;
    RO_F32(p, 0x268) = 0.9f;
    RO_F32(p, 0x270) = 10.1f;
    RO_F32(p, 0x278) = 1.74f;
    RO_F32(p, 0x280) = 0.05f;
    RO_F32(p, 0x288) = 0.2f;
    RO_F32(p, 0x320) = 0.43f;
    RO_F32(p, 0x328) = 1.3f;
    RO_F32(p, 0x330) = 0.0134f;
    RO_F32(p, 0x75c) = 0.005f;
    RO_F32(p, 0x760) = 3e+01f;
    RO_F32(p, 0x764) = 0.0f;
    RO_F32(p, 0x768) = 1.0f;
    RO_F32(p, 0x76c) = 0.75f;
    RO_F32(p, 0x770) = 0.0f;
    RO_F32(p, 0x774) = 1.0f;
    RO_F32(p, 0x778) = 1.0f;
    RO_I32(p, 0x77c) = 0;
    RO_I32(p, 0x780) = 0;
    RO_F32(p, 0x784) = 1.0f;
    RO_I32(p, 0x788) = 0;
    RO_F32(p, 0x78c) = 0.0f;
    RO_F32(p, 0x790) = 0.0f;
    RO_F32(p, 0x794) = 1.0f;
    RO_F32(p, 0x798) = 0.0f;
    RO_F32(p, 0x79c) = 0.0f;
    RO_F32(p, 0x7a0) = 1.0f;
    RO_F32(p, 0x7a4) = 0.0f;
    RO_F32(p, 0x7a8) = 0.0f;
    RO_F32(p, 0x26c) = 7.4f;
    RO_F32(p, 0x274) = 5.0f;
    RO_F32(p, 0x27c) = 0.28f;
    RO_F32(p, 0x284) = 0.054f;
    RO_F32(p, 0x28c) = 0.143f;
    RO_F32(p, 0x324) = 0.43f;
    RO_F32(p, 0x32c) = 0.5f;
    RO_F32(p, 0x334) = 0.01f;
    RO_F32(p, 0x2b8) = 5.2f;
    RO_F32(p, 0x2c0) = -0.55f;
    RO_F32(p, 0x298) = 1.55e+04f;
    RO_F32(p, 0x29c) = 1.34e+04f;
    RO_F32(p, 0x2a0) = 1.55e+04f;
    RO_F32(p, 0x2a4) = 1.34e+04f;
    RO_F32(p, 0x2a8) = 1.55e+04f;
    RO_F32(p, 0x2ac) = 1.23e+04f;
    RO_F32(p, 0x2b0) = 8.55f;
    RO_F32(p, 0x2b4) = 4.05f;
    RO_F32(p, 0x2bc) = 2.2f;
    RO_F32(p, 0x2c4) = -0.55f;
    RO_F32(p, 0x2e8) = 1e+01f;
    RO_F32(p, 0x2ec) = 3.3f;
    RO_F32(p, 0x2f0) = 0.0f;
    RO_F32(p, 0x2f4) = 0.0f;
    RO_F32(p, 0x2f8) = 0.2f;
    RO_F32(p, 0x2fc) = 0.2f;
    RO_F32(p, 0x300) = 0.2f;
    RO_F32(p, 0x304) = 0.2f;
    RO_F32(p, 0x308) = 0.0f;
    RO_F32(p, 0x30c) = 0.0f;
    RO_F32(p, 0x310) = 0.5f;
    RO_F32(p, 0x314) = 0.5f;
    RO_F32(p, 0x318) = 1.0f;
    RO_F32(p, 0x31c) = 1.0f;
    RO_F32(p, 0x25c) = 6397442.5f;
    RO_F32(p, 0x260) = 6367442.5f;
    RO_F32(p, 0x2c8) = 1.92e+04f;
    RO_F32(p, 0x2cc) = 6e+03f;
    RO_F32(p, 0x2d0) = 1.0f;
    RO_F32(p, 0x2d4) = 1.0f;
    RO_F32(p, 0x2d8) = 1.0f;
    RO_F32(p, 0x2dc) = 0.7f;
    RO_F32(p, 0x2e0) = 0.7f;
    RO_F32(p, 0x2e4) = 0.9f;
    RO_U8(p, 0x0cf) = 0;
    RO_U8(p, 0x035) = 0;
    RO_U8(p, 0x0c8) = 0;
    RO_U8(p, 0x0c9) = 0;
    RO_U8(p, 0x0ca) = 0;
    RO_I32(p, 0x7b8) = 1;
    RO_I32(p, 0x7bc) = 1;
    if (sub_0b28670())
        RO_U8(p, 0x42c) = 1;
}

#undef RO_U8
#undef RO_U16
#undef RO_I32
#undef RO_F32
#undef RO_I64

// @func 0x00aebfd0 sym=_GLOBAL__sub_I_render_options.cpp
// Static initialiser: constructs the one instance, g_181a770 (declared as a byte array).
static struct Unk_RenderOptionsInit
{
    Unk_RenderOptionsInit() { sub_0aeaf10((Unk_RenderOptions*)g_181a770); }
} s_renderOptionsInit;
