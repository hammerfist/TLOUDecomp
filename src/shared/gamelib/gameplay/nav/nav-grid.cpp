// shared/src/gamelib/gameplay/nav/nav-grid.cpp (TU 892, 0x894af0..0x8953f9, 23 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// Two pieces:
//  * NavGridResults: an open-addressed hash table of 181 (key, U8 value) pairs, keys -1
//    when free ('NavGridResults (a hash table) is full').
//  * A view of a level's nav heightmap (level data +0xe0): a grid of width x height cells
//    of 0.5 m, one byte per cell (bits 0..6 height in 1/8 m, bit 7 blocked), origin at the
//    heightmap +0x00, in the level's space (level data +0x80 position, +0x90 rotation).
//    Every accessor prints 'Missing heightmap data in level %s' once when the level has
//    none.
//
// Names with image evidence: NavGridResults, Set (assert text / function name).  The grid
// view keeps placeholder tags.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"

typedef uint8_t  U8;
typedef int32_t  I32;
typedef uint32_t U32;

#define NAV_GRID_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-grid.cpp"

void sub_0bedd70(const char* fmt, ...);   // error print

static const float kCellSize = 0.5f;
static const float kHeightScale = 0.125f;

// ---------------------------------------------------------------------------
// NavGridResults
// ---------------------------------------------------------------------------
struct NavGridResults
{
    enum { kSize = 181 };

    void Clear();
    void Set(I32 key, U8 value);
    bool Get(I32 key) const;

    U32 m_count;            // +0x000 UNRESOLVED: only cleared here
    I32 m_keys[kSize];      // +0x004
    U8  m_values[kSize];    // +0x2d8
};

// @func 0x00894af0
void NavGridResults::Clear()
{
    m_count = 0;
    memset(m_keys, 0xff, sizeof(m_keys));
}

// @func 0x00894b10
// Name: Set [string-evidence: assert function name].
void NavGridResults::Set(I32 key, U8 value)
{
    const I32 last = (key + kSize - 1) % kSize;
    for (I32 i = key % kSize; i != last; i = (i + 1) % kSize) {
        if (m_keys[i] == -1 || m_keys[i] == key) {
            m_keys[i] = key;
            m_values[i] = value;
            return;
        }
    }
    RECON_ASSERT(false, "!\"NavGridResults (a hash table) is full -- Talk to a programmer\"",
                 NAV_GRID_FILE, "Set", 0x28);
}

// @func 0x00894bd0
// INFERRED: value of `key`; true when the key is not present.
bool NavGridResults::Get(I32 key) const
{
    const I32 last = (key + kSize - 1) % kSize;
    for (I32 i = key % kSize; i != last; i = (i + 1) % kSize) {
        if (m_keys[i] == key)
            return m_values[i] != 0;
        if (m_keys[i] == -1)
            return true;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Heightmap view
// ---------------------------------------------------------------------------
struct Unk_NavHeightmap
{
    Unk_Vec4 m_origin;       // +0x00
    U32      m_width;        // +0x10
    U32      m_height;       // +0x14
    U8       pad_18[8];
    U8       m_cells[1];     // +0x20 width * height
};

struct Unk_NavGridLevel      // level data (only the fields read here [V])
{
    U8                pad_00[0x2c];
    U32               field_2c;      // +0x2c
    U8                pad_30[0x10];
    void*             field_40;      // +0x40
    U8                pad_48[0x38];
    Unk_Vec4          m_pos;         // +0x80
    Unk_Vec4          m_rot;         // +0x90 quaternion
    U8                pad_a0[0x40];
    Unk_NavHeightmap* m_pHeightmap;  // +0xe0
};

struct Unk_NavGrid
{
    void* sub_0894c70() const;
    U32   sub_0894c80() const;
    void  Init(const Unk_NavGridLevel* pLevel);
    void  IndexToCell(U32 index, U32* pX, U32* pY);
    Unk_Vec4 WorldToLocal(const Unk_Vec4& posWs) const;
    Unk_Vec4 LocalToWorld(const Unk_Vec4& posLs) const;
    Unk_Vec4 GetOrigin();
    Unk_Vec4 GetCellSize() const;
    Unk_Vec4 GetCellPos(I32 x, I32 y);
    Unk_Vec4 GetCellPosLs(I32 x, I32 y);
    bool  GetGroundPoint(const Unk_Vec4& pos, Unk_Vec4* pOut);
    U32   GetWidth();
    float GetHeightDelta(I32 index, I32 x, I32 y);
    U32   GetHeight();
    bool  IsBlocked(I32 index);
    U32   GetNumCells();
    void  sub_08953a0();
    bool  HasHeightmap();

    const Unk_NavHeightmap* GetHeightmap()
    {
        const Unk_NavHeightmap* pMap = m_pLevel->m_pHeightmap;
        if (!pMap && !m_warned) {
            sub_0bedd70("Missing heightmap data in level %s\n", "");
            m_warned = true;
        }
        return pMap;
    }

    const Unk_NavGridLevel* m_pLevel;   // +0x00
    bool                    m_warned;   // +0x08
};

// Cross-product forms of the quaternion rotation in the image's operation order.
static inline __m128 Unk_Yzx(__m128 a) { return _mm_permute_ps(a, 9); }

static inline __m128 Unk_RotateInv(__m128 q, __m128 v)
{
    const __m128 c = _mm_sub_ps(_mm_mul_ps(Unk_Yzx(q), v), _mm_mul_ps(q, Unk_Yzx(v)));
    const __m128 c1 = Unk_Yzx(c);
    const __m128 a = _mm_mul_ps(_mm_permute_ps(q, 0xff), c1);
    const __m128 b = Unk_Yzx(_mm_sub_ps(Unk_Yzx(_mm_mul_ps(q, c)), _mm_mul_ps(q, Unk_Yzx(c1))));
    const __m128 t = _mm_add_ps(a, b);
    return _mm_add_ps(v, _mm_add_ps(t, t));
}

static inline __m128 Unk_Rotate(__m128 q, __m128 v)
{
    const __m128 c = _mm_sub_ps(_mm_mul_ps(q, Unk_Yzx(v)), _mm_mul_ps(Unk_Yzx(q), v));
    const __m128 c1 = Unk_Yzx(c);
    const __m128 a = _mm_mul_ps(_mm_permute_ps(q, 0xff), c1);
    const __m128 b = Unk_Yzx(_mm_sub_ps(_mm_mul_ps(q, Unk_Yzx(c1)), Unk_Yzx(_mm_mul_ps(q, c))));
    const __m128 t = _mm_add_ps(a, b);
    return _mm_add_ps(v, _mm_add_ps(t, t));
}

// Local-space centre of cell (x, y), at its height.
static inline __m128 Unk_CellPos(const Unk_NavHeightmap* pMap, I32 x, I32 y)
{
    const float h = (float)(pMap->m_cells[y * pMap->m_width + x] & 0x7f) * kHeightScale;
    const __m128 v = _mm_setr_ps(((float)x + kCellSize) * kCellSize, h, ((float)y + kCellSize) * kCellSize, h);
    return _mm_add_ps(v, pMap->m_origin.m);
}

// @func 0x00894c70
void* Unk_NavGrid::sub_0894c70() const
{
    return m_pLevel->field_40;
}

// @func 0x00894c80
U32 Unk_NavGrid::sub_0894c80() const
{
    return m_pLevel->field_2c;
}

// @func 0x00894c90
void Unk_NavGrid::Init(const Unk_NavGridLevel* pLevel)
{
    m_warned = false;
    m_pLevel = pLevel;
}

// @func 0x00894ca0
void Unk_NavGrid::IndexToCell(U32 index, U32* pX, U32* pY)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    // Q14: early return for the missing map (decides the order of the two zero stores).
    if (!pMap) {
        *pX = 0;
        *pY = 0;
        return;
    }
    *pX = index % pMap->m_width;
    *pY = index / pMap->m_width;
}

// @func 0x00894d10
Unk_Vec4 Unk_NavGrid::WorldToLocal(const Unk_Vec4& posWs) const
{
    return Unk_Vec4(Unk_RotateInv(m_pLevel->m_rot.m, _mm_sub_ps(posWs.m, m_pLevel->m_pos.m)));
}

// @func 0x00894d90
Unk_Vec4 Unk_NavGrid::LocalToWorld(const Unk_Vec4& posLs) const
{
    return Unk_Vec4(_mm_add_ps(Unk_Rotate(m_pLevel->m_rot.m, posLs.m), m_pLevel->m_pos.m));
}

// @func 0x00894e10
Unk_Vec4 Unk_NavGrid::GetOrigin()
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return pMap ? pMap->m_origin : Unk_Vec4(_mm_setzero_ps());
}

// @func 0x00894e70
Unk_Vec4 Unk_NavGrid::GetCellSize() const
{
    return Unk_Vec4(_mm_set1_ps(kCellSize));
}

// @func 0x00894e80
// INFERRED: cell centre for a given heightmap.
Unk_Vec4 sub_0894e80(const Unk_NavHeightmap* pMap, I32 x, I32 y)
{
    return Unk_Vec4(Unk_CellPos(pMap, x, y));
}

// @func 0x00894ee0
Unk_Vec4 Unk_NavGrid::GetCellPosLs(I32 x, I32 y)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return Unk_Vec4(pMap ? Unk_CellPos(pMap, x, y) : _mm_setzero_ps());
}

// @func 0x00894f80
// UNRESOLVED: the cell centre goes through the inverse (world-to-level) transform.
Unk_Vec4 Unk_NavGrid::GetCellPos(I32 x, I32 y)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    const __m128 pos = pMap ? Unk_CellPos(pMap, x, y) : _mm_setzero_ps();
    return Unk_Vec4(Unk_RotateInv(m_pLevel->m_rot.m, _mm_sub_ps(pos, m_pLevel->m_pos.m)));
}

// @func 0x00895090
// INFERRED: ground point under `pos` (y = origin y + cell height); false outside the grid.
bool Unk_NavGrid::GetGroundPoint(const Unk_Vec4& pos, Unk_Vec4* pOut)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    if (!pMap)
        return false;
    const __m128 invCell = UnkV_RecipNR(_mm_set1_ps(kCellSize));
    const __m128 origin = pMap->m_origin.m;
    const __m128 d = _mm_add_ps(_mm_sub_ps(pos.m, origin), _mm_setzero_ps());
    const I32 x = (I32)_mm_cvtss_f32(_mm_mul_ps(UnkV_Splat0(d), invCell));
    if (x < 0)
        return false;
    const I32 y = (I32)_mm_cvtss_f32(_mm_mul_ps(UnkV_Splat2(d), invCell));
    if (y < 0 || (U32)x >= pMap->m_width || (U32)y >= pMap->m_height)
        return false;
    const float h = (float)(pMap->m_cells[y * pMap->m_width + x] & 0x7f) * kHeightScale;
    pOut->m = _mm_add_ps(UnkV_Splat1(origin), _mm_set1_ps(h));
    return true;
}

// @func 0x00895190
U32 Unk_NavGrid::GetWidth()
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return pMap ? pMap->m_width : 0;
}

// @func 0x008951e0
// INFERRED: height of cell `index` minus height of cell (x, y); FLT_MAX outside the grid.
float Unk_NavGrid::GetHeightDelta(I32 index, I32 x, I32 y)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    if (!pMap)
        return 0.0f;
    if (x < 0 || (I32)pMap->m_width <= x || y < 0 || (I32)pMap->m_height <= y)
        return 3.40282347e+38f;
    const float h0 = (float)(pMap->m_cells[index] & 0x7f) * kHeightScale;
    const float h1 = (float)(pMap->m_cells[y * pMap->m_width + x] & 0x7f) * kHeightScale;
    return h0 - h1;
}

// @func 0x00895280
U32 Unk_NavGrid::GetHeight()
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return pMap ? pMap->m_height : 0;
}

// @func 0x008952d0
bool sub_08952d0(const Unk_NavHeightmap* pMap, I32 index)
{
    return pMap->m_cells[index] >> 7;
}

// @func 0x008952e0
bool Unk_NavGrid::IsBlocked(I32 index)
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return pMap ? pMap->m_cells[index] >> 7 : false;
}

// @func 0x00895340
U32 Unk_NavGrid::GetNumCells()
{
    const Unk_NavHeightmap* pMap = GetHeightmap();
    return pMap ? pMap->m_width * pMap->m_height : 0;
}

// @func 0x008953a0
void Unk_NavGrid::sub_08953a0()
{
}

// @func 0x008953b0
bool Unk_NavGrid::HasHeightmap()
{
    // The GetHeightmap warning, written out: the original returns the bool directly (true kept
    // in a register across the warning call), not a test of the returned pointer.
    if (m_pLevel->m_pHeightmap)
        return true;
    if (!m_warned) {
        sub_0bedd70("Missing heightmap data in level %s\n", "");
        m_warned = true;
    }
    return false;
}
