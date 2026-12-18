// Reconstruction of TU 1359 (0xba9a30..0xbaa83a, 75 functions): an immediate-mode debug-draw
// interface that is compiled out in this build, plus screen / view conversion helpers.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1358 and TU 1360, which
// have no path; ndlib/render/util/screen-shot-tga.cpp is TU 1357.  db/curated/tu_modules.csv
// gives ndlib/render/util (neighbour interpolation).  The file name stays tu_1359.cpp
// (src/unsorted/AGENTS.md).
//
// What the code does [V]:
//   * 58 functions are a single `ret`.  Most have no callers.  The callers (tu_1363.cpp,
//     0x31b2e0, 0xbb3850, 0xc1e9a0, 0x6ea9f0) show begin / colour / vertex / end calls, so this
//     looks like an immediate-mode draw API whose bodies were removed in the final build [I].
//     Parameter lists come from the call sites; where no call site exists they are UNRESOLVED and
//     written as (void).
//   * Seven more stubs return a constant (0 or true), and two copy a value.
//   * sub_0ba9d50 / sub_0ba9d80 bind shader-library entries 5 / 8 on a window context.
//   * sub_0baa570 / sub_0baa5b0 map 1280x720 pixel coordinates to clip space (z 0.5).
//     sub_0baa5f0 projects a point with the matrix of render view 0 (sub_0aa82a0(0)) to
//     640x360-scaled screen space.  sub_0baa6a0 / sub_0baa7a0 build a view ray from a pixel.
//
// sub_0baa050 (the sphere-octant grid) was added by render-1.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/render.h"      // Unk_Vec4f, Unk_HudVec2, sub_0aa82a0, sub_0bb8ef0, g_1a7c208, sub_0ba4980
#include "unk/ndlib-gui.h"   // sub_0ba9d50
#include "unk/nd-tu-statics.h"

// @func 0x00ba9a30 sym=_ZL11sub_0ba9a30PcmPKcz
// @func 0x00ba9af0 sym=_ZL11sub_0ba9af0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba9a30, sub_0ba9af0)

typedef float Unk_T1359F4 __attribute__((vector_size(16)));

// 16-byte vector returned in memory (sret), as in the image: the type is not trivially copyable
// [V 0xba9e80, 0xbaa5f0].  File-local view; name INFERRED.
struct Unk_T1359Vec
{
    float m_v[4];
    Unk_T1359Vec() {}
    Unk_T1359Vec(const Unk_T1359Vec& o) { memcpy(m_v, o.m_v, sizeof(m_v)); }
};
static inline Unk_T1359F4 T1359_Load(const void* p)
{
    Unk_T1359F4 v;
    memcpy(&v, p, sizeof(v));
    return v;
}
static inline Unk_T1359F4 T1359_Splat(float f)
{
    Unk_T1359F4 v = { f, f, f, f };
    return v;
}

// Two (0, 0, 0, 1) quaternions, 32 bytes [V 0x1186f00].
struct Unk_T1359QuatPair
{
    float m_q[2][4];
};

// Render view 0 fields used here (sub_0aa82a0(0)); roles [I].
struct Unk_T1359View
{
    uint8_t pad_000[0xc0];
    float   m_0c0[4][4];   // +0x0c0 view-projection rows
    uint8_t pad_100[0x100];
    float   m_200[4];      // +0x200 right
    float   m_210[4];      // +0x210 up
    float   m_220[4];      // +0x220 forward
    float   m_230[4];      // +0x230 position
    float   m_240;         // +0x240 aspect [I]
    float   m_244;         // +0x244 projection scale [I]
};

// @func 0x00ba9c10
// called by tu_1363.cpp and 0xc1e9a0 (begin, primitive type 9)
void sub_0ba9c10(uint32_t primType)
{
}

// @func 0x00ba9c20
// end
void sub_0ba9c20(void)
{
}

// @func 0x00ba9c30
// colour
void sub_0ba9c30(const Unk_Vec4f* pColor)
{
}

// @func 0x00ba9c40
// 0xc1e9a0 passes pointers to 16-byte vectors [I]
void sub_0ba9c40(const Unk_Vec4f* p)
{
}

// @func 0x00ba9c50
// no callers; parameters UNRESOLVED
void sub_0ba9c50(void)
{
}

// @func 0x00ba9c60
// no callers; parameters UNRESOLVED
void sub_0ba9c60(void)
{
}

// @func 0x00ba9c70
// no callers; parameters UNRESOLVED
void sub_0ba9c70(void)
{
}

// @func 0x00ba9c80
// no callers; parameters UNRESOLVED
void sub_0ba9c80(void)
{
}

// @func 0x00ba9c90
// vertex
void sub_0ba9c90(const Unk_HudVec2* pVertex)
{
}

// @func 0x00ba9ca0
// 0x31b2e0 passes 0 [I]
void sub_0ba9ca0(uint32_t a)
{
}

// @func 0x00ba9cb0
// no callers; parameters UNRESOLVED
void sub_0ba9cb0(void)
{
}

// @func 0x00ba9cc0
// 0xc1e9a0 passes three floats [I]
void sub_0ba9cc0(float x, float y, float z)
{
}

// @func 0x00ba9cd0
// no callers; parameters UNRESOLVED
void sub_0ba9cd0(void)
{
}

// @func 0x00ba9ce0
// no callers; parameters UNRESOLVED
void sub_0ba9ce0(void)
{
}

// @func 0x00ba9cf0
// 0x31b2e0 / 0xc1e9a0 pass one float [I]
void sub_0ba9cf0(float f)
{
}

// @func 0x00ba9d00
// no callers; parameters UNRESOLVED
void sub_0ba9d00(void)
{
}

// @func 0x00ba9d10
// no callers; parameters UNRESOLVED
void sub_0ba9d10(void)
{
}

// @func 0x00ba9d20
// no callers; parameters UNRESOLVED
void sub_0ba9d20(void)
{
}

// @func 0x00ba9d30
// 0x31b2e0 / 0xbb3850 pass 0x183c among others [I]
void sub_0ba9d30(uint32_t a)
{
}

// @func 0x00ba9d40
// no callers; parameters UNRESOLVED
void sub_0ba9d40(void)
{
}

// @func 0x00ba9db0
// no callers; parameters UNRESOLVED
void sub_0ba9db0(void)
{
}

// @func 0x00ba9dc0
// no callers; parameters UNRESOLVED
void sub_0ba9dc0(void)
{
}

// @func 0x00ba9dd0
// no callers; parameters UNRESOLVED
void sub_0ba9dd0(void)
{
}

// @func 0x00ba9de0
// no callers; parameters UNRESOLVED
void sub_0ba9de0(void)
{
}

// @func 0x00ba9df0
// 0xbb3850 passes a pointer [I]
void sub_0ba9df0(void* p)
{
}

// @func 0x00ba9e00
// no callers; parameters UNRESOLVED
void sub_0ba9e00(void)
{
}

// @func 0x00ba9e10
// no callers; parameters UNRESOLVED
void sub_0ba9e10(void)
{
}

// @func 0x00ba9e20
// no callers; parameters UNRESOLVED
void sub_0ba9e20(void)
{
}

// @func 0x00ba9e30
// no callers; parameters UNRESOLVED
void sub_0ba9e30(void)
{
}

// @func 0x00ba9e40
// no callers; parameters UNRESOLVED
void sub_0ba9e40(void)
{
}

// @func 0x00ba9e50
// no callers; parameters UNRESOLVED
void sub_0ba9e50(void)
{
}

// @func 0x00ba9e60
// no callers; parameters UNRESOLVED
void sub_0ba9e60(void)
{
}

// @func 0x00ba9e70
// no callers; parameters UNRESOLVED
void sub_0ba9e70(void)
{
}

// @func 0x00ba9ec0
// no callers; parameters UNRESOLVED
void sub_0ba9ec0(void)
{
}

// @func 0x00ba9ed0
// no callers; parameters UNRESOLVED
void sub_0ba9ed0(void)
{
}

// @func 0x00ba9ee0
// no callers; parameters UNRESOLVED
void sub_0ba9ee0(void)
{
}

// @func 0x00ba9ef0
// no callers; parameters UNRESOLVED
void sub_0ba9ef0(void)
{
}

// @func 0x00ba9f00
// no callers; parameters UNRESOLVED
void sub_0ba9f00(void)
{
}

// @func 0x00ba9f10
// no callers; parameters UNRESOLVED
void sub_0ba9f10(void)
{
}

// @func 0x00ba9f20
// no callers; parameters UNRESOLVED
void sub_0ba9f20(void)
{
}

// @func 0x00ba9f30
// no callers; parameters UNRESOLVED
void sub_0ba9f30(void)
{
}

// @func 0x00ba9f40
// no callers; parameters UNRESOLVED
void sub_0ba9f40(void)
{
}

// @func 0x00ba9f50
// no callers; parameters UNRESOLVED
void sub_0ba9f50(void)
{
}

// @func 0x00ba9f60
// no callers; parameters UNRESOLVED
void sub_0ba9f60(void)
{
}

// @func 0x00ba9f70
// no callers; parameters UNRESOLVED
void sub_0ba9f70(void)
{
}

// @func 0x00ba9f80
// no callers; parameters UNRESOLVED
void sub_0ba9f80(void)
{
}

// @func 0x00ba9f90
// no callers; parameters UNRESOLVED
void sub_0ba9f90(void)
{
}

// @func 0x00ba9fa0
// no callers; parameters UNRESOLVED
void sub_0ba9fa0(void)
{
}

// @func 0x00ba9fb0
// no callers; parameters UNRESOLVED
void sub_0ba9fb0(void)
{
}

// @func 0x00ba9fc0
// no callers; parameters UNRESOLVED
void sub_0ba9fc0(void)
{
}

// @func 0x00ba9fd0
// no callers; parameters UNRESOLVED
void sub_0ba9fd0(void)
{
}

// @func 0x00ba9fe0
// no callers; parameters UNRESOLVED
void sub_0ba9fe0(void)
{
}

// @func 0x00baa030
// no callers; parameters UNRESOLVED
void sub_0baa030(void)
{
}

// @func 0x00baa040
// no callers; parameters UNRESOLVED
void sub_0baa040(void)
{
}

// A grid point of sub_0baa050 (12 bytes [V 0x6c-byte rows of 9]).  The user-provided empty
// constructor reproduces the function-local static guard that guards nothing [V 0xbaa061..].
struct Unk_T1359Point
{
    Unk_T1359Point() {}
    float m_v[3];
};

// The midpoint of two grid points, normalised (scale 1 when the length is at most 2^-63).
static inline void T1359_Mid(Unk_T1359Point* pOut, const Unk_T1359Point* a, const Unk_T1359Point* b)
{
    pOut->m_v[0] = a->m_v[0] + b->m_v[0];
    pOut->m_v[1] = a->m_v[1] + b->m_v[1];
    const float z = a->m_v[2] + b->m_v[2];
    const float x = pOut->m_v[0];
    const float y = pOut->m_v[1];
    const float len = __builtin_sqrtf(x * x + y * y + z * z);
    float s = 1.0f;
    if (!(1.0842021724855044e-19f >= len))
        s = 1.0f / len;
    pOut->m_v[0] = x * s;
    pOut->m_v[1] = y * s;
    pOut->m_v[2] = z * s;
}

// @func 0x00baa050
// Debug draw of an octant of the unit sphere [I]: once, builds a 9x9 grid (rows i, columns j,
// used where i + j <= 8) from the corners (0,0,1), (0,1,0) and (1,0,0) by normalised midpoint
// subdivision in steps of 8, 4 and 2; then walks the grid at step 8 / 4 / 2 / 1 for detail level
// min(level, 3).  The walk is eight empty loops in the image (the draw calls were removed); they
// have no effect and a modern compiler deletes them.  Only ecx is read: the first three
// arguments are UNRESOLVED.  No caller.
void sub_0baa050(void* a, void* b, void* c, uint32_t level)
{
    (void)a; (void)b; (void)c;
    static Unk_T1359Point s_grid[9][9];   // 0x1a7bd00, guard 0x1a7c0d0
    static bool s_built;                  // 0x1a7bcf0
    static uint8_t s_steps[4];            // 0x1a7c0d8
    if (!s_built)
    {
        s_steps[0] = 8;
        s_steps[1] = 4;
        s_steps[2] = 2;
        s_grid[0][0].m_v[0] = 0.0f;
        s_grid[0][0].m_v[1] = 0.0f;
        s_grid[0][0].m_v[2] = 1.0f;
        s_grid[8][0].m_v[0] = 1.0f;
        s_grid[8][0].m_v[1] = 0.0f;
        s_grid[8][0].m_v[2] = 0.0f;
        s_grid[0][8].m_v[0] = 0.0f;
        s_steps[3] = 1;
        s_grid[0][8].m_v[1] = 1.0f;
        s_grid[0][8].m_v[2] = 0.0f;
        uint32_t half = 8;
        uint32_t step;
        do
        {
            step = half;
            half >>= 1;
            const uint32_t n = 9 - step;
            for (uint32_t i = 0; i < n; i += step)
            {
                uint32_t k = 8 - i;
                for (uint32_t j = 0; j < n - i; j += step, k -= step)
                {
                    T1359_Mid(&s_grid[i][j + half], &s_grid[i][j], &s_grid[i][j + step]);
                    T1359_Mid(&s_grid[j + half][i], &s_grid[j][i], &s_grid[j + step][i]);
                    T1359_Mid(&s_grid[k - half][i + half], &s_grid[k][i], &s_grid[k - step][i + step]);
                }
            }
        } while (step > 3);
        s_built = true;
    }
    const uint32_t step = s_steps[level < 3 ? level : 3];
    const uint32_t n = 9 - step;
    // Eight walks over the grid, each `for i += step; for j += step while j < n - i` with an
    // empty body [V 0xbaa3c0..0xbaa52a].
    for (int pass = 0; pass < 8; ++pass)
        for (uint32_t i = 0; i < n; i += step)
            for (uint32_t j = 0; j < n - i; j += step)
            {
            }
}

// @func 0x00baa550
// 0x6ea9f0 passes a pointer in rsi; rdi UNRESOLVED [I]
void sub_0baa550(void* a, void* b)
{
}

// @func 0x00baa560
// no callers; parameters UNRESOLVED
void sub_0baa560(void)
{
}

// @func 0x00ba9d50
void sub_0ba9d50(Unk_WindowContext* pWin)
{
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
}

// @func 0x00ba9d80
void sub_0ba9d80(Unk_WindowContext* pWin)
{
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 8));
}

// @func 0x00ba9e80
Unk_T1359Vec sub_0ba9e80(void* pSelf, const Unk_T1359Vec& v)
{
    (void)pSelf;
    return v;
}

// @func 0x00ba9e90
void sub_0ba9e90(Unk_T1359QuatPair* pOut)
{
    static const Unk_T1359QuatPair kIdentity = { { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };
    *pOut = kIdentity;
}

// @func 0x00ba9ea0
uint32_t sub_0ba9ea0()
{
    return 0;
}

// @func 0x00ba9eb0
uint32_t sub_0ba9eb0()
{
    return 0;
}

// @func 0x00ba9ff0
bool sub_0ba9ff0()
{
    return true;
}

// @func 0x00baa000
bool sub_0baa000()
{
    return true;
}

// @func 0x00baa010
bool sub_0baa010()
{
    return true;
}

// @func 0x00baa020
bool sub_0baa020()
{
    return true;
}

// @func 0x00baa540
uint32_t sub_0baa540()
{
    return 0;
}

// Returned in xmm0 (x, y) and xmm1 (z).
struct Unk_T1359Vec3
{
    float m_x, m_y, m_z;
};

// @func 0x00baa570
Unk_T1359Vec3 sub_0baa570(int32_t x, int32_t y)
{
    Unk_T1359Vec3 r;
    r.m_x = ((float)x / 1280.0f) + ((float)x / 1280.0f) + -1.0f;
    r.m_y = ((float)y / -720.0f) + ((float)y / -720.0f) + 1.0f;
    r.m_z = 0.5f;
    return r;
}

// @func 0x00baa5b0
Unk_T1359Vec3 sub_0baa5b0(float x, float y)
{
    Unk_T1359Vec3 r;
    r.m_x = (x / 1280.0f) + (x / 1280.0f) + -1.0f;
    r.m_y = (y / -720.0f) + (y / -720.0f) + 1.0f;
    r.m_z = 0.5f;
    return r;
}

// @func 0x00baa5f0
// Projects p (x, y, z, 1) with view 0's matrix, divides by w (reciprocal estimate plus one
// Newton step) and maps clip space to 640x360 screen space: ((v * (1, -1, 1, 1)) + (1, 1, 0, 0)) *
// (640, 360, 1, 1).
Unk_T1359Vec sub_0baa5f0(const Unk_T1359Vec& p)
{
    const Unk_T1359View* pView = (const Unk_T1359View*)sub_0aa82a0(0);
    const Unk_T1359F4 v = T1359_Load(p.m_v);
    Unk_T1359F4 r = T1359_Splat(v[0]) * T1359_Load(pView->m_0c0[0]) +
                    T1359_Splat(v[1]) * T1359_Load(pView->m_0c0[1]);
    r = T1359_Splat(v[2]) * T1359_Load(pView->m_0c0[2]) + r;
    r = r + T1359_Load(pView->m_0c0[3]);
    const Unk_T1359F4 w = T1359_Splat(r[3]);
    const Unk_T1359F4 e = __builtin_ia32_rcpps(w);
    const Unk_T1359F4 inv = e + e * (T1359_Splat(0.0f) - (e * w + T1359_Splat(-1.0f)));
    const Unk_T1359F4 kSign = { 1.0f, -1.0f, 1.0f, 1.0f };
    const Unk_T1359F4 kBias = { 1.0f, 1.0f, 0.0f, 0.0f };
    const Unk_T1359F4 kScale = { 640.0f, 360.0f, 1.0f, 1.0f };
    const Unk_T1359F4 s = ((r * inv) * kSign + kBias) * kScale;
    Unk_T1359Vec out;
    memcpy(out.m_v, &s, sizeof(out.m_v));
    return out;
}

// View ray direction for a 1280x720 pixel: forward - x' * right + y' * up, with
// x' = ndc.x / m_244 and y' = ndc.y * (m_240 / m_244).
static inline Unk_T1359F4 T1359_RayDir(const Unk_T1359View* pView, const float* pPixel)
{
    const float nx = (pPixel[0] / 1280.0f) + (pPixel[0] / 1280.0f) + -1.0f;
    const float ny = (pPixel[1] / -720.0f) + (pPixel[1] / -720.0f) + 1.0f;
    const float a = nx / pView->m_244;
    const float b = ny * (pView->m_240 / pView->m_244);
    return T1359_Load(pView->m_220) - T1359_Splat(a) * T1359_Load(pView->m_200) +
           T1359_Splat(b) * T1359_Load(pView->m_210);
}

// @func 0x00baa6a0
// Point on the ray through the pixel at the depth of q along the view forward axis (dot over
// x, y, z of (q - position) * forward): position + depth * direction.
Unk_T1359Vec sub_0baa6a0(const float* pPixel, const Unk_T1359Vec& q)
{
    const Unk_T1359F4 dir = T1359_RayDir((const Unk_T1359View*)sub_0aa82a0(0), pPixel);
    const Unk_T1359View* pView = (const Unk_T1359View*)sub_0aa82a0(0);
    // Q14: q is read before the position; the image loads [q] before view +0x230.
    const Unk_T1359F4 qv = T1359_Load(q.m_v);
    const Unk_T1359F4 pos = T1359_Load(pView->m_230);
    // Q14: the dot product adds the swapped pair second (vaddps x, t, swapped).
    const Unk_T1359F4 depth = UnkV_Dot3P(qv - pos, T1359_Load(pView->m_220));
    const Unk_T1359F4 r = pos + depth * dir;
    Unk_T1359Vec out;
    memcpy(out.m_v, &r, sizeof(out.m_v));
    return out;
}

// @func 0x00baa7a0
Unk_T1359Vec sub_0baa7a0(const float* pPixel)
{
    const Unk_T1359F4 r = T1359_RayDir((const Unk_T1359View*)sub_0aa82a0(0), pPixel);
    Unk_T1359Vec out;
    memcpy(out.m_v, &r, sizeof(out.m_v));
    return out;
}
