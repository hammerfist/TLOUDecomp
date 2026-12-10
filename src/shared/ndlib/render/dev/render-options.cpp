// Reconstruction of shared/src/ndlib/render/dev/render-options.cpp (TU 1279,
// 0xaead30..0xaebfdb, 30 functions; 28 reconstructed here) by render-1.  Path from the
// __FILE__ string of its asserts.
//
// Accessors of the render debug options (Unk_RenderOptions, unk/render.h; one instance,
// g_181a770).  Most test the mode field_000 (values 1..6; their meaning is UNRESOLVED).
//
// Not reconstructed (claims released): the constructor 0xaeaf10 (3006 bytes of field stores
// over the whole 0x6a3+ byte block, most at offsets nothing else touches) and the static
// initialiser 0xaebfd0 that calls it for g_181a770.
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
    switch (p->field_000) {
    case 4:
    case 5:
        return true;
    case 2:
    case 3:
        return p->field_69e != 0;
    default:
        return false;
    }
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
