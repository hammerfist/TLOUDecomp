// shared/src/gamelib/gameplay/nav/nav-map-core.cpp (TU 909, 0x8ab5f0..0x8b2c59, 42 functions).
// Reconstruction by o55-nav-6 (partial: 18 of 42 functions).  Path from the TU's
// unique-cpp-path string.
//
// The NavMap local grid (170 x 170 cells; local = (world - m_origin) * m_invCellSize) that
// TU 887 (nav-map.cpp) fills and path-searches on a job: cell-size / origin set-up, world
// to cell conversions (the bitmap-2d.h GetCellIndex asserts are inlined here), neighbour
// steps, a two-bitmap cell cost, and a u16 open list of cells.
//
// The remaining 24 functions below cover job setup, regular and reentrant
// ray casts, grid rasterization, cell search and path simplification.
// Scratch-buffer views and flag names are inferred from the job body.
//
// Names: none added; all placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/ndlib-util.h"   // kBitmap2dXDim / kBitmap2dZDim / kBitmap2dCellCount
#include "unk/nav.h"
#include "unk/simd-vec.h"

#define BITMAP_2D_H ".\\ndlib/util/bitmap-2d.h"

static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }
static inline float Lane1(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55)); }
static inline float Lane2(__m128 v) { return _mm_cvtss_f32(_mm_movehl_ps(v, v)); }

// Local-space (cell unit) position of a world point.
static inline __m128 ToLocal(const NavMap* pMap, const Unk_Vec4& pos)
{
    return _mm_mul_ps(_mm_sub_ps(pos.m, pMap->m_origin.m), _mm_set1_ps(pMap->m_invCellSize));
}

// @func 0x008ab5f0
// Empty function (a single ret; 0 callers).  Signature [I].
void sub_08ab5f0()
{
}

// @func 0x008ab600
// Cell index of a world point; the inlined bitmap-2d.h GetCellIndex asserts the range.
int32_t NavMap::sub_08ab600(const Unk_Vec4& pos) const
{
    const __m128 l = ToLocal(this, pos);
    const int32_t iX = (int32_t)Lane0(l);
    const int32_t iZ = (int32_t)Lane2(l);
    RECON_ASSERT(iX >= 0 && iX < kBitmap2dXDim, "iX >= 0 && iX < kXDim", BITMAP_2D_H, "GetCellIndex", 0xd4);
    RECON_ASSERT(iZ >= 0 && iZ < kBitmap2dZDim, "iZ >= 0 && iZ < kZDim", BITMAP_2D_H, "GetCellIndex", 0xd5);
    return iZ * kBitmap2dXDim + iX;
}

// @func 0x008ab6c0
// Grid spans 2 * size: m_cellSize = 2 * size / 170.
void NavMap::sub_08ab6c0(float size)
{
    m_cellSize = (size + size) / 170.0f;
    m_invCellSize = 1.0f / m_cellSize;
}

// @func 0x008ab6f0
// Origin = center minus half the grid extent, snapped (rounded) to whole cells in x and z;
// the w lane takes y.
void NavMap::sub_08ab6f0(const Unk_Vec4& center)
{
    const float cs = m_cellSize;
    const float inv = m_invCellSize;
    const __m128 corner = _mm_sub_ps(center.m,
        _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(cs), _mm_setr_ps(170.0f, 0.0f, 170.0f, 0.0f)),
                   _mm_set1_ps(0.5f)));
    const int32_t ix = (int32_t)(inv * Lane0(corner) + 0.5f);
    const int32_t iz = (int32_t)(inv * Lane2(corner) + 0.5f);
    const float y = Lane1(corner);
    m_origin.m = _mm_setr_ps(cs * (float)ix, y, cs * (float)iz, y);
}

// @func 0x008ab780
// UNRESOLVED: roles of the two blocks (+0x0000 0x1c40 bytes set to 0xff, +0x1c40 0xe20
// bytes cleared).
void NavMap::sub_08ab780()
{
    uint8_t* pSecond = pad_0000 + 0x1c40;   // Q14: address taken before the first call (lea before it)
    memset(pad_0000, 0xff, 0x1c40);
    memset(pSecond, 0, 0xe20);
}

// @func 0x008ab7c0
// Cell coordinates of a world point; false (outputs untouched) outside the grid.
bool NavMap::sub_08ab7c0(const Unk_Vec4& pos, int32_t* pX, int32_t* pZ) const
{
    const __m128 l = ToLocal(this, pos);
    const int32_t iZ = (int32_t)Lane2(l);
    const int32_t iX = (int32_t)Lane0(l);
    if ((uint32_t)iZ > 169 || (uint32_t)iX > 169)
        return false;
    *pX = iX;
    *pZ = iZ;
    return true;
}

// @func 0x008ab800
bool NavMap::sub_08ab800(const Unk_Vec4& posLs) const
{
    const int32_t iX = (int32_t)Lane0(posLs.m);
    const int32_t iZ = (int32_t)Lane2(posLs.m);
    return (uint32_t)iX < kBitmap2dXDim && (uint32_t)iZ < kBitmap2dZDim;
}

// @func 0x008ab830
// Cell one step in direction dir (m_dirOffsets), or -1 when that leaves the grid
// (row wrap at column 0 / 169 or out of the index range).
int32_t NavMap::sub_08ab830(uint32_t cell, uint32_t dir) const
{
    const uint32_t col = cell % kBitmap2dXDim;
    const int32_t off = m_dirOffsets[dir];
    const int32_t n = off + (int32_t)cell;
    if ((col == 0 && off == -1) || n < 0 || (col == kBitmap2dXDim - 1 && off == 1) ||
        n >= kBitmap2dCellCount)
        return -1;
    return n;
}

// @func 0x008ab8a0
// Cell index of a world point; false (output untouched) outside the grid.
bool NavMap::sub_08ab8a0(const Unk_Vec4& pos, int32_t* pCell) const
{
    const __m128 l = ToLocal(this, pos);
    const int32_t iZ = (int32_t)Lane2(l);
    const int32_t iX = (int32_t)Lane0(l);
    if ((uint32_t)iZ <= 169 && (uint32_t)iX <= 169) {
        *pCell = iZ * kBitmap2dXDim + iX;
        return true;
    }
    return false;
}

// @func 0x008ab9d0
// Cell cost from two optional bit grids: +10 when the cell is set in A, +100 when it is
// clear in B.
uint16_t NavMap::sub_08ab9d0(const uint64_t* pBitsA, const uint64_t* pBitsB, int32_t cell) const
{
    const bool a = pBitsA ? ((pBitsA[(uint64_t)(int64_t)cell >> 6] >> (cell & 63)) & 1) != 0 : false;
    const bool b = pBitsB ? ((pBitsB[(uint64_t)(int64_t)cell >> 6] >> (cell & 63)) & 1) == 0 : false;
    return a && b ? 110 : a ? 10 : b ? 100 : 0;
}

// Open list of grid cells (u16 cell numbers) with a float cost per slot and a cell -> slot
// map.  File-local overlay.  Offsets [V 0x8ac0e0..0x8ac340], roles [I].  Two instances of
// the same code exist; they differ only in the width of Pop's result variable (16-bit at
// 0x8ac190, 32-bit at 0x8ac280), hence the template parameter [I].
template <typename R>
struct Unk_CellOpenList
{
    uint16_t  m_count;     // +0x00
    uint16_t  field_02;    // +0x02 [V] set by Init, not read here
    uint8_t   pad_04[4];
    uint16_t* m_pSlotOf;   // +0x08 cell -> slot
    uint16_t  m_max;       // +0x10
    uint8_t   pad_12[6];
    uint16_t* m_pCells;    // +0x18 slot -> cell
    float*    m_pCosts;    // +0x20
    uint8_t   field_28;    // +0x28 [V] cleared by Init

    void Init(uint16_t* pCells, float* pCosts, uint16_t max, uint16_t* pSlotOf, uint16_t f02);
    int32_t Pop();
    void Push(int16_t cell, float cost);
    void Update(int32_t cell, float cost);
};

// @func 0x008ac0e0 sym=_ZN16Unk_CellOpenListIsE4InitEPtPftS1_t
// The capacity is rounded down to a multiple of 8; every cost starts at FLT_MAX.
template <typename R>
void Unk_CellOpenList<R>::Init(uint16_t* pCells, float* pCosts, uint16_t max, uint16_t* pSlotOf,
                               uint16_t f02)
{
    m_pCells = pCells;
    m_pCosts = pCosts;
    m_count = 0;
    m_max = max & 0xfff8;
    field_02 = f02;
    m_pSlotOf = pSlotOf;
    field_28 = 0;
    for (uint64_t i = 0; i < m_max; i++)
        pCosts[i] = 3.40282347e+38f;
}

// @func 0x008ac190 sym=_ZN16Unk_CellOpenListIsE3PopEv
// @func 0x008ac280 sym=_ZN16Unk_CellOpenListIiE3PopEv
// Cheapest cell (searched from the back), or -1; the last slot fills its place.  Both
// copies return a sign-extended 32-bit value; the result is held as R [I].
template <typename R>
int32_t Unk_CellOpenList<R>::Pop()
{
    R result = -1;
    if (m_count == 0)
        return result;
    // Q14: Retain the cost array for the search and replacement of the selected cell.
    float* costs = m_pCosts;
    float best = 3.40282347e+38f;
    int32_t iBest = -1;
    for (int64_t k = (int64_t)m_count - 1; k >= 0; k--) {
        if (costs[k] < best) {
            best = costs[k];
            iBest = (int32_t)k;
        }
    }
    if (iBest < 0)
        return result;
    const uint32_t last = m_count - 1u;
    // Q14: Read the selected cell before the last cell fills its slot.
    result = (int16_t)m_pCells[iBest];
    const uint16_t lastCell = m_pCells[last];
    m_pCells[iBest] = lastCell;
    costs[iBest] = costs[last];
    m_pSlotOf[lastCell] = (uint16_t)iBest;
    costs[last] = 3.40282347e+38f;
    m_count--;
    return result;
}

// @func 0x008ac230 sym=_ZN16Unk_CellOpenListIsE4PushEsf
// @func 0x008ac310 sym=_ZN16Unk_CellOpenListIiE4PushEsf
template <typename R>
void Unk_CellOpenList<R>::Push(int16_t cell, float cost)
{
    const uint32_t i = m_count;
    if (i < m_max) {
        m_count = (uint16_t)(i + 1);
        m_pSlotOf[cell] = (uint16_t)i;
        m_pCells[i] = (uint16_t)cell;
        m_pCosts[i] = cost;
    }
}

// @func 0x008ac260 sym=_ZN16Unk_CellOpenListIsE6UpdateEif
// @func 0x008ac340 sym=_ZN16Unk_CellOpenListIiE6UpdateEif
template <typename R>
void Unk_CellOpenList<R>::Update(int32_t cell, float cost)
{
    m_pCosts[m_pSlotOf[cell]] = cost;
}

// The image has these out-of-line copies with no callers.  INFERRED: the order of the two
// instances (16-bit first, by address).
template struct Unk_CellOpenList<int16_t>;
template void Unk_CellOpenList<int32_t>::Push(int16_t, float);
template void Unk_CellOpenList<int32_t>::Update(int32_t, float);
template int32_t Unk_CellOpenList<int32_t>::Pop();

// @func 0x008ac360
// True when the pointer at *pKey (non-NULL) is among the first count entries of pList.
// Signature [I] (0 callers): the first argument is only dereferenced once.
bool sub_08ac360(void* const* pKey, void* const* pList, uint32_t count)
{
    if (!pList || !count)
        return false;
    void* const key = *pKey;
    if (!key)
        return false;
    for (uint32_t i = 0; i < count; i++) {
        if (pList[i] == key)
            return true;
    }
    return false;
}

// Reconstruction by player8.
#include "unk/player-nav-map.h"

using namespace NavMapDetail;

// @func 0x0008ab8f0
Unk_Vec4 sub_08ab8f0(const NavMap* map, const Unk_Bitmap2d* first, const Unk_Bitmap2d* second, const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 cost = _mm_setzero_ps();
    if (first) cost = sub_0bf6f30(first,a,b,_mm_setzero_ps(),_mm_set1_ps(10)).m;
    if (second) cost = _mm_add_ps(cost,sub_0bf6f30(second,a,b,_mm_set1_ps(100),_mm_setzero_ps()).m);
    return cost;
}

// @func 0x0008aba30
void NavMap::sub_08aba30(const uint64_t* bits, Unk_Bitmap2dRay* ray, bool flag) const
{
    auto local = localRay(this,*ray);
    sub_0bf2e90(reinterpret_cast<const Unk_Bitmap2d*>(bits),&local,flag);
    copyHit(ray,local,world(this,_mm_loadu_ps(local.hitPos)));
}

// @func 0x0008abb10
void NavMap::ProbeReentrantPs(const uint64_t* bits, Unk_Bitmap2dRay* ray) const
{
    auto* grid = reinterpret_cast<const Unk_Bitmap2d*>(bits);
    auto local = localRay(this,*ray);
    sub_0bf2e90(grid,&local,true);
    ray->result &= 0x7f;
    switch (local.result & 0x7f) {
    case 4:
        local.result = 1;
        // fall through
    case 0:
    case 3:
        copyHit(ray,local,_mm_loadu_ps(ray->origin));
        return;
    case 1:
    case 2:
        break;
    default:
        RECON_ASSERT(false,"0","c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-map-core.cpp","ProbeReentrantPs",0xe8);
    }

    // Restart half a cell beyond the first crossing.
    __m128 dir = _mm_loadu_ps(local.dir);
    __m128 step = mul(_mm_mul_ps(dir,UnkV_RsqrtNR(UnkV_Dot3(dir,dir))),.5f);
    __m128 hit = _mm_loadu_ps(local.hitPos);
    __m128 end = _mm_add_ps(_mm_loadu_ps(local.origin),dir);
    _mm_storeu_ps(local.origin,_mm_add_ps(hit,step));
    _mm_storeu_ps(local.dir,_mm_sub_ps(_mm_sub_ps(end,hit),step));
    sub_0bf2e90(grid,&local,false);
    copyHit(ray,local,world(this,_mm_loadu_ps(local.hitPos)));
    ray->result |= 0x80;
    _mm_storeu_ps(ray->field_20,world(this,_mm_loadu_ps(local.origin)));
}

// @func 0x0008abd20
void sub_08abd20(const NavMap* map, const Unk_Bitmap2d* bits, Unk_Bitmap2dRay* ray, bool flag)
{
    auto local = localRay(map,*ray);
    sub_0bf34e0(bits,&local,flag);
    copyHit(ray,local,world(map,_mm_loadu_ps(local.hitPos)));
}

// @func 0x0008abe00
bool sub_08abe00(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, int* cell, float radius)
{
    const __m128 scale = _mm_set1_ps(map->m_invCellSize);
    Unk_Vec4 local = _mm_mul_ps(_mm_sub_ps(pos.m, map->m_origin.m), scale);
    Unk_Vec4 range = _mm_mul_ps(_mm_set1_ps(radius), scale);
    return sub_0bf6370(bits,false,local,range,cell);
}

// @func 0x0008abe60
bool NavMap::sub_08abe60(const uint64_t* grid, const Unk_Vec4& pos, Unk_Vec4* out, float radius) const
{
    auto* map = this;
    auto* bits = reinterpret_cast<const Unk_Bitmap2d*>(grid);

    int cell;
    if (!sub_08abe00(map,bits,pos,&cell,radius)) return false;
    RECON_ASSERT(unsigned(cell)<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
    *out = world(map,center(cell));
    return true;
}

// @func 0x0008abf70
bool sub_08abf70(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, int* cell, float radius)
{
    const __m128 scale = _mm_set1_ps(map->m_invCellSize);
    Unk_Vec4 local = _mm_mul_ps(_mm_sub_ps(pos.m, map->m_origin.m), scale);
    Unk_Vec4 range = _mm_mul_ps(_mm_set1_ps(radius), scale);
    return sub_0bf6370(bits,true,local,range,cell);
}

// @func 0x0008abfd0
bool sub_08abfd0(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, Unk_Vec4* out, float radius)
{
    int cell;
    if (!sub_08abf70(map,bits,pos,&cell,radius)) return false;
    RECON_ASSERT(unsigned(cell)<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
    *out = world(map,center(cell));
    return true;
}

// @func 0x0008ac3a0
void sub_08ac3a0(const NavMap* map, Unk_Bitmap2d* bits, const Unk_Vec4& pos, const Unk_Vec4& radius, bool set)
{
    Unk_0bf4700 edges;
    sub_0bf47c0(&edges,ToLocal(map,pos),mul(radius.m,map->m_invCellSize));
    sub_0bf5120(bits,&edges,set);
}

// @func 0x0008ac420
void sub_08ac420(const NavMap* map, Unk_Bitmap2d* bits, const Unk_Vec4* points, int count, bool set)
{
    Unk_Vec4 quad[4];
    for (int i=0; i<count && i<4; ++i) quad[i] = ToLocal(map,points[i]);
    if (count==3) quad[3] = quad[0];
    Unk_0bf4700 edges;
    MakeQuadLs(&edges,quad);
    sub_0bf5120(bits,&edges,set);
}

// @func 0x0008ac4d0
void sub_08ac4d0(const NavMap* map, Unk_Bitmap2d* bits, const NavPolyHandle* handle, const Locator& frame, bool set)
{
    auto* poly = sub_08991d0(handle);
    if (!poly) return;
    auto* mesh = sub_08991b0(handle);
    if (!mesh || (poly->m_flags61&0x10)) return;
    Unk_Vec4 points[4];
    for (unsigned i=0; i<poly->m_numAdjacent; ++i)
        points[i] = relative(frame,vertex(mesh,poly,i));
    sub_08ac420(map,bits,points,poly->m_numAdjacent,set);
}

// @func 0x0008ac710
void sub_08ac710(const NavMap* map, Unk_Bitmap2d* bits, const NavPolyHandle* handle, const Locator& frame, const Unk_NavMeshHandle* reference)
{
    auto* poly = sub_08991d0(handle);
    if (!poly) return;
    auto* mesh = sub_08991b0(handle);
    if (!mesh || (poly->m_flags61&0x10)) return;
    float height = Lane1(map->m_origin.m);
    for (unsigned i=0; i<poly->m_numAdjacent; ++i) {
        if (poly->m_adjacent[i]!=~0u) continue;
        auto a = vertex(mesh,poly,i);
        auto b = vertex(mesh,poly,(i+1)&3);
        if (idBits(poly->m_meshId)!=idBits(reference->m_id)) {
            float dyA = Lane1(a)-height, dyB = Lane1(b)-height;
            if ((dyA<0)==(dyB<0) && fabsf(dyA)>.25f && fabsf(dyB)>.25f) continue;
        }
        sub_0bf4ef0(bits,ToLocal(map,relative(frame,a)),ToLocal(map,relative(frame,b)),true);
    }
}

// @func 0x0008acaa0
void sub_08acaa0(const NavMap* map, Unk_Bitmap2d* bits, const Unk_NavMapJob* job, const Unk_NavMeshHandle* meshes, unsigned count, Unk_NavId* out, unsigned* size, unsigned capacity, uint64_t skip)
{
    for (unsigned i=0; i<count; ++i) {
        auto* mesh = sub_08990d0(&meshes[i]);
        if (!mesh) continue;
        for (unsigned j=0; j<mesh->m_numPolys; ++j) {
            Unk_NavId id = meshes[i].m_id;
            id.m_iPoly = j;
            if (*size>=capacity || idBits(id)==skip) continue;
            auto* handle = reinterpret_cast<const NavPolyHandle*>(&id);
            auto* poly = sub_08991d0(handle);
            if (!poly || !(poly->m_flags61&0x60)) continue;
            RECON_ASSERT(poly->m_iLink<mesh->m_linkCount,"i < m_linkCount",
                         "nav-mesh.h","GetLink",0x125);
            auto link = at<Unk_NavId>(mesh,0x140+32*poly->m_iLink);
            if (contains(meshes,count,link)) continue;
            out[(*size)++] = id;
            sub_08ac4d0(map,bits,handle,at<Locator>(job,0xc50),false);
        }
    }
}

// @func 0x0008acc40
void sub_08acc40(const NavMap* map, Unk_Bitmap2d* fill, Unk_Bitmap2d* edges, const Unk_NavMapJob* job, Unk_NavMeshHandle* meshes, unsigned* count, unsigned capacity)
{
    const auto& frame = at<Locator>(job,0xc50);
    for (unsigned i=0; i<at<uint8_t>(job,0xc48); ++i) {
        auto* handle = &at<NavPolyHandle>(job,0x450+i*8);
        Unk_NavMeshHandle mesh{handle->m_id};
        mesh.m_id.m_iPoly = 0;
        if (!sub_08990d0(&mesh)) continue;
        sub_08ac4d0(map,fill,handle,frame,false);
        sub_08ac710(map,edges,handle,frame,meshes);
        if (*count<capacity && !contains(meshes,*count,mesh.m_id))
            meshes[(*count)++] = mesh;
    }
}

// @func 0x0008ace10
void sub_08ace10(const NavMap* map, Unk_Bitmap2d* first, Unk_Bitmap2d* second, Unk_Bitmap2d* third, Unk_Bitmap2d* saved, const Unk_NavMeshHandle* meshes, unsigned count, const Unk_NavMapJob* job)
{
    auto* mesh = sub_08990d0(meshes);
    if (!mesh) return;
    auto* buffer = job->m_pBlockerBuffer;
    float padding = halfValue(at<uint16_t>(job,0x10));
    auto pos = xyz(job,4);
    int cell = 0;
    map->sub_08ab8a0(pos,&cell);
    unsigned factionRow = at<uint8_t>(job,0x13)*at<uint8_t>(buffer,0x80);
    float range = map->m_cellSize*.5f*170;
    for (unsigned i=0; i<at<uint32_t>(buffer,0x88); ++i) {
        auto& b = at<Unk_NavQuad906>(buffer,0x98+i*0x48);
        uint32_t flags;
        memcpy(&flags,b.flags,sizeof(flags));
        if ((flags&0x80) && at<uint32_t>(job,0x14)<at<uint32_t>(&b,0x1c)) continue;
        auto* ownerMesh = sub_08990d0(&b.mesh);
        if (!ownerMesh || ownerMesh->m_bindSpawnerId!=mesh->m_bindSpawnerId ||
            !idBits(b.mesh.m_id) || !contains(meshes,count,b.mesh.m_id)) continue;
        unsigned id = at<uint32_t>(&b,0x18);
        if (id && (id==at<uint32_t>(job,0x444) || id==at<uint32_t>(job,0x448))) continue;
        unsigned bit = factionRow+b.field_20[0];
        bool enemy = at<uint8_t>(buffer,bit/8) & (1u<<(bit%8));
        if (enemy) {
            if (!(flags&0x8000) || !(job->pad_000[0]&0x80)) continue;
        } else if (!(flags&0x10000)) continue;

        auto* grid = (flags&0x400) ? first : (flags&0x800) ? second : (flags&0x1000) ? third : second;
        bool protect = !(flags&0x20000) && !testBit(*grid,cell);
        if (protect) *saved = *grid;
        float y = halfValue(b.field_00>>16);
        __m128 origin = _mm_setr_ps(halfValue(b.field_00),y,halfValue(b.field_00>>32),y);
        if (!(flags&0x200)) {
            Unk_Vec4 corners[4];
            for (int j=0; j<4; ++j)
                corners[j] = _mm_add_ps(origin,xz(b.points[j].x,b.points[j].z));
            sub_08ac420(map,grid,corners,4,true);
        } else {
            auto* p = &at<float>(&b,0x28);
            float radius = p[0];
            if (radius<=0) continue;
            auto delta = _mm_sub_ps(origin,pos.m);
            float distance = length(xz(Lane0(delta),Lane2(delta)));
            if (distance<radius+range && !(enemy && (job->pad_000[1]&1))) {
                if (flags&0x800) {
                    if (length(xz(p[1],p[2]))<=.2f)
                        sub_08ac3a0(map,grid,origin,_mm_set1_ps(radius+padding),true);
                    if (flags&0x2000)
                        sub_08ac3a0(map,grid,xz(p[3],p[4]),_mm_set1_ps(p[5]+padding),true);
                } else if (flags&0x400) {
                    sub_08ac3a0(map,grid,origin,_mm_set1_ps(radius),true);
                } else if (flags&0x1000) {
                    sub_08ac3a0(map,grid,origin,_mm_set1_ps(radius+padding),true);
                }
            }
            float extra = halfValue(at<uint16_t>(job,0x440));
            if ((job->pad_000[1]&2) && enemy && distance<extra+range && (flags&0x800))
                sub_08ac3a0(map,third,origin,_mm_set1_ps(extra),true);
        }
        // A blocker which covers the starting cell is discarded as a whole.
        if (protect && testBit(*grid,cell)) *grid = *saved;
    }
}

// @func 0x0008ada10
Unk_Vec4 sub_08ada10(const NavMap* map, int x, int z, const Unk_Vec4& pos)
{
    __m128 c = world(map,_mm_setr_ps(x+.5f,0,z+.5f,0));
    __m128 delta = _mm_sub_ps(pos.m,c);
    float dx = Lane0(delta), dz = Lane2(delta);
    __m128 axis = fabsf(dx)>fabsf(dz) ? _mm_setr_ps(dx>=0 ? 1 : -1,0,0,0)
                                      : _mm_setr_ps(0,0,dz>=0 ? 1 : -1,0);
    // Project the point onto the nearer edge of the inset cell.
    __m128 offset = mul(axis,map->m_cellSize*.48f);
    __m128 tangent = _mm_permute_ps(offset,0x46);
    __m128 mid = _mm_add_ps(c,offset);
    __m128 start = _mm_add_ps(mid,tangent);
    __m128 edge = _mm_sub_ps(_mm_sub_ps(mid,tangent),start);
    __m128 denom = _mm_max_ps(UnkV_Dot3(edge,edge),_mm_set1_ps(FLT_MIN));
    __m128 inv = _mm_rcp_ps(denom);
    inv = _mm_add_ps(inv,_mm_mul_ps(inv,_mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(denom,inv))));
    __m128 t = _mm_mul_ps(inv,UnkV_Dot3(edge,_mm_sub_ps(pos.m,start)));
    t = _mm_max_ps(_mm_min_ps(t,_mm_set1_ps(1)),_mm_setzero_ps());
    return _mm_add_ps(start,_mm_mul_ps(edge,t));
}

// @func 0x0008adb90
bool sub_08adb90(const NavMap* map, Unk_Vec4* out, const Unk_NavMapJob* job)
{
    auto& bits = at<Unk_Bitmap2d>(job->m_pScratch,0xe20);
    Unk_Vec4 point = xyz(job,4);
    int cell;
    if (map->sub_08ab8a0(point,&cell) && testBit(bits,cell)) {
        if (!sub_08abe00(map,&bits,point,&cell,1.f)) return false;
        RECON_ASSERT(unsigned(cell)<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
        point = sub_08ada10(map,cell%170,cell/170,point);
    }
    *out = point;
    return true;
}

// @func 0x0008ade50
bool sub_08ade50(const NavMap* map, Unk_Vec4* out, const Unk_NavMapJob* job)
{
    // ABI: 8adf4c/51 copy stale xmm0/1 into the ray output fields.
    // The sole caller at 8b051a leaves xmm1 clobbered by 8adb90, and
    // the query consumes neither output field as input.
    auto* scratch = job->m_pScratch;
    unsigned count = at<unsigned>(job,0x30);
    RECON_ASSERT(count<=64,"m_count >= 0 && m_count <= kMaxCount","path-waypoints.h","GetWaypointCount",0x26);
    if (count>64 || count<2) return false;
    Unk_Vec4 points[16];
    points[0] = at<Unk_Vec4>(map,0x38d0);
    int last = 0;
    for (unsigned i=1; i<count && i<16; ++i) {
        const auto& next = at<Unk_Vec4>(job,0x40+16*i);
        Unk_Bitmap2dRay ray{};
        _mm_storeu_ps(ray.origin,ToLocal(map,points[i-1]));
        _mm_storeu_ps(ray.dir,mul(_mm_sub_ps(next.m,points[i-1].m),map->m_invCellSize));
        sub_0bf2e90(&at<Unk_Bitmap2d>(scratch,0x5650),&ray,false);
        int hit = ray.result&0x7f;
        if (hit==4) {
            points[++last] = next;
            continue;
        }
        if (hit==2 || hit==3) {
            int cell = ray.lastCell;
            RECON_ASSERT(unsigned(cell)<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
            points[++last] = sub_08ada10(map,cell%170,cell/170,next);
        }
        break;
    }
    if (!last) return false;

    auto& blocked = at<Unk_Bitmap2d>(scratch,0xe20);
    float radius = halfValue(at<uint16_t>(job,0x10))+.5f;
    if (radius<.35f) radius=.35f;
    int cell;
    if (job->pad_000[0]&0x40) {
        if (!map->sub_08ab8a0(points[0],&cell)) return false;
        if (testBit(blocked,cell) && !sub_08abe00(map,&blocked,points[0],&cell,1)) return false;
        auto& reachable = at<Unk_Bitmap2d>(scratch,0x7290);
        auto& goals = at<Unk_Bitmap2d>(scratch,0x6470);
        const auto& mask = at<Unk_Bitmap2d>(map,0x1c40);
        memset(&reachable,0,sizeof(reachable));
        setBit(reachable,cell);
        sub_0bf38a0(&reachable,&blocked,cell/170);
        for (int i=0; i<452; ++i) goals.words[i] = mask.words[i]&reachable.words[i];
        while (last>=0 && !sub_08abf70(map,&goals,points[last],&cell,radius)) --last;
        if (last<0) return false;
    } else if (!sub_08abe00(map,&blocked,points[last],&cell,radius)) return false;
    RECON_ASSERT(unsigned(cell)<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
    auto p = sub_08ada10(map,cell%170,cell/170,points[last]);
    *out = _mm_blend_ps(p.m,points[last].m,2);
    return true;
}

// @func 0x0008ae920
bool sub_08ae920(const NavMap* map, const Unk_Vec4& pos, const Unk_NavMeshHandle* handle)
{
    auto* mesh = sub_08990d0(handle);
    if (!mesh) return false;
    Unk_Vec4 local = _mm_sub_ps(pos.m,mesh->m_50.m);
    return sub_089c9a0(mesh,&local,.5f) != nullptr;
}

// @func 0x0008ae970
void sub_08ae970(NavMap* map, Unk_NavMapJob* job)
{
    auto* buf = job->m_pScratch;
    Unk_Vec4 start = at<Unk_Vec4>(buf,0x7e50);
    Unk_Vec4 end = at<Unk_Vec4>(buf,0x7e60);
    sub_08ae9d0(map,job,&at<Route>(buf,0x5a50),&at<uint16_t>(buf,0x5650),
                start,end,at<unsigned>(buf,0x7e70));
}

// @func 0x0008ae9d0
void sub_08ae9d0(NavMap* map, const Unk_NavMapJob* job, NavMapDetail::Route* route, uint16_t* cells, const Unk_Vec4& start, const Unk_Vec4& end, unsigned count)
{
    auto* scratch = job->m_pScratch;
    auto* costs = (job->pad_000[1]&0x10) ? nullptr : &at<Unk_Bitmap2d>(scratch,0);
    auto* grid = &at<Unk_Bitmap2d>(scratch,0xe20);
    float& total = at<float>(map,0x39e0);
    total = 0;
    int prefix = job->pad_000[3];
    if ((job->pad_000[0]&4) && prefix>=2) {
        auto prev = at<Unk_Vec4>(job,0x40).m;
        append(map,prev);
        if (prefix>=4) {
            for (int i=1; i<prefix-2; ++i) {
                auto p = at<Unk_Vec4>(job,0x40+16*i).m;
                append(map,p);
                total += horizontal(_mm_sub_ps(p,prev));
                prev = p;
            }
        }
    }

    auto prev = start.m;
    if (!(job->pad_000[0]&0x10)) {
        append(map,prev);
        cells[count] = cells[count-1];
        int step = 0;
        for (unsigned i=0; i<count; ++i) {
            int diff = cells[i+1]-cells[i];
            if (diff==step) continue;
            step = diff;
            RECON_ASSERT(cells[i]<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
            auto p = world(map,center(cells[i]));
            append(map,p);
            total += horizontal(_mm_sub_ps(p,prev));
            prev = p;
        }
        total += horizontal(_mm_sub_ps(end.m,prev));
        append(map,end.m);
        return;
    }

    auto* points = route->points;
    auto* next = route->next;
    uint16_t back[512]{};
    unsigned last = count-1;
    for (unsigned i=0; i<count; ++i) {
        RECON_ASSERT(cells[i]<kBitmap2dCellCount,"iCell<kCellCount",BITMAP_2D_H,"GetGridCoords",0xdb);
        points[i] = center(cells[i]);
        next[i] = i+1;
    }
    points[0] = ToLocal(map,start);
    points[last] = ToLocal(map,end);
    for (unsigned i=0; i<last; i=next[i]) {
        int step = cells[i+1]-cells[i];
        while (next[i]<last && cells[next[i]+1]-cells[next[i]]==step) ++next[i];
    }

    float freeStart = costs && sub_0bf3250(costs,reinterpret_cast<const float*>(&points[0])) ? 2.5f*map->m_invCellSize : 0;
    float freeEnd = costs && sub_0bf3250(costs,reinterpret_cast<const float*>(&points[last])) ? 2.5f*map->m_invCellSize : 0;
    for (int pass=0; pass<3; ++pass) {
        for (unsigned i=0; i<last;) {
            unsigned j = next[i], k = next[j];
            if (k>=count) break;
            auto a = points[i].m, b = points[j].m, c = points[k].m;
            float t = shortcut(grid,costs,a,b,c,i==0 ? freeStart : 0);
            if (t==1) {
                next[i] = k;
                back[k] = i;
            } else {
                points[j] = _mm_add_ps(b,mul(_mm_sub_ps(c,b),t));
                back[k] = j;
                i = j;
            }
        }
        for (unsigned i=last; i && back[i];) {
            unsigned j = back[i], k = back[j];
            auto a = points[i].m, b = points[j].m, c = points[k].m;
            float t = shortcut(grid,costs,a,b,c,i==last ? freeEnd : 0);
            if (t==1) {
                back[i] = k;
                next[k] = i;
            } else {
                points[j] = _mm_add_ps(b,mul(_mm_sub_ps(c,b),t));
                i = j;
            }
        }
    }

    bool changed;
    do {
        changed = false;
        for (unsigned i=0; i<last;) {
            unsigned j = next[i], k = next[j];
            if (k>=count) break;
            auto a = points[i].m, b = points[j].m, c = points[k].m;
            if (clearSegment(grid,a,c) && segmentPenalty(costs,a,c)<=segmentPenalty(costs,a,b)+segmentPenalty(costs,b,c)) {
                next[i] = k;
                changed = true;
            } else i = j;
        }
    } while (changed);

    float distance = 0;
    for (unsigned i=0; i<count; i=next[i]) {
        auto p = world(map,points[i].m);
        append(map,p);
        distance += horizontal(_mm_sub_ps(prev,p));
        prev = p;
    }
    total += distance;
}

// @func 0x0008b0390
void NavMap::sub_08b0390(Unk_NavMapJob* job)
{
    pad_39f0 = 0;
    at<int>(this,0x39e8) = 0;
    if (job->pad_000[0]&0x20) sub_08ab6f0(xyz(job,4));
    sub_08b1220(this,job);
    if (job->pad_000[0]&1) {
        m_numPath = 0;
        unsigned n = at<unsigned>(job,0x30);
        RECON_ASSERT(n<=64,"m_count >= 0 && m_count <= kMaxCount","path-waypoints.h","GetWaypointCount",0x26);
        auto& start = at<Unk_Vec4>(this,0x38b0);
        auto& goal = at<Unk_Vec4>(this,0x38c0);
        if (n>=2 && n<=64 && sub_08adb90(this,&start,job)) {
            at<Unk_Vec4>(this,0x38d0) = start;
            bool found = sub_08ade50(this,&goal,job);
            field_39f1 = !sub_08ae920(this,goal,&at<Unk_NavMeshHandle>(job,0x18));
            if (found && sub_08b2150(this,job)) sub_08ae970(this,job);
        }
    }

    if ((job->pad_000[1]&4) && m_numPath>=3) {
        auto* grid = &at<Unk_Bitmap2d>(job->m_pScratch,0xe20);
        float total = 0, traveled = 0;
        for (int i=1; i<m_numPath; ++i)
            total += horizontal(_mm_sub_ps(m_path[i].m,m_path[i-1].m));

        // Move interior bends towards the clearance midpoint. The path
        // length is measured on the original points, even when edited.
        auto original = m_path[0].m;
        for (int i=1; i<m_numPath-1; ++i) {
            auto a = m_path[i-1].m;
            auto b = m_path[i].m;
            auto c = m_path[i+1].m;
            auto d = flat(_mm_sub_ps(b,original));
            original = b;
            traveled += length(d);
            float margin = total-traveled < traveled ? total-traveled : traveled;
            float radius = margin<2.f ? .33f*margin*.5f : .33f;
            auto incoming = dot(d,d)>1e-30f ? direction(d) : xz(1,0);
            auto outgoing = direction(_mm_sub_ps(b,c));
            auto bisector = _mm_add_ps(incoming,outgoing);
            if (length(bisector)<.1f) {
                if (i>1) incoming = direction(_mm_sub_ps(a,m_path[i-2].m));
                else if (i<m_numPath-2) outgoing = direction(_mm_sub_ps(c,m_path[i+2].m));
                else continue;
                bisector = _mm_add_ps(incoming,outgoing);
                if (length(bisector)<.1f) continue;
            }

            auto axis = direction(bisector);
            auto reach = mul(axis,radius*2);
            Unk_Bitmap2dRay ray{};
            _mm_storeu_ps(ray.origin,_mm_add_ps(b,mul(axis,.1f)));
            _mm_storeu_ps(ray.dir,reach);
            sub_08aba30(grid->words,&ray,false);
            if ((ray.result&0x7f)<2) continue;
            auto mid = _mm_add_ps(b,mul(_mm_sub_ps(_mm_loadu_ps(ray.hitPos),b),.5f));
            if (i>=2) {
                auto before = direction(_mm_sub_ps(a,m_path[i-2].m));
                auto normal = xz(Lane2(before),-Lane0(before));
                if ((dot(incoming,normal)<0)!=(dot(direction(_mm_sub_ps(mid,a)),normal)<0)) {
                    float t = dot(flat(_mm_sub_ps(a,b)),normal)/dot(reach,normal);
                    mid = _mm_add_ps(b,mul(reach,t));
                }
            }
            if (!clearSegment(grid,ToLocal(this,a),ToLocal(this,mid))) continue;
            if (clearSegment(grid,ToLocal(this,mid),ToLocal(this,c)) ||
                clearSegment(grid,ToLocal(this,mid),ToLocal(this,_mm_add_ps(mid,mul(_mm_sub_ps(c,mid),.5f)))))
                m_path[i] = mid;
        }
    }
    pad_39f0 = 1;
}

// @func 0x0008b1220
void sub_08b1220(NavMap* map, const Unk_NavMapJob* job)
{
    // Build the nav grids. The scratch bitmaps are reused for the path
    // search once obstacle and inter-mesh rasterization is finished.
    auto* buf = job->m_pScratch;
    auto& walk = at<Unk_Bitmap2d>(map,0);
    auto& combined = at<Unk_Bitmap2d>(map,0xe20);
    auto& corridor = at<Unk_Bitmap2d>(map,0x1c40);
    auto& obstacles = at<Unk_Bitmap2d>(map,0x2a60);
    auto& costs = at<Unk_Bitmap2d>(buf,0);
    auto& blocked = at<Unk_Bitmap2d>(buf,0xe20);
    auto& links = at<Unk_Bitmap2d>(buf,0x5650);
    auto& edges = at<Unk_Bitmap2d>(buf,0x6470);
    auto& small = at<Unk_Bitmap2d>(buf,0x7290);
    auto& solid = at<Unk_Bitmap2d>(buf,0x80b0);
    auto& backup = at<Unk_Bitmap2d>(buf,0x8ed0);
    auto start = xyz(job,4);
    memset(&walk,0xff,sizeof(walk));
    memset(&corridor,0,sizeof(corridor));
    memset(&obstacles,0,sizeof(obstacles));
    Unk_NavMeshHandle meshes[32]{};
    unsigned meshCount = 1;
    meshes[0] = at<Unk_NavMeshHandle>(job,0x18);
    auto other = at<Unk_NavMeshHandle>(job,0x20);
    bool different = idBits(other.m_id) && idBits(other.m_id)!=idBits(meshes[0].m_id);
    if (different) meshes[meshCount++] = other;
    memset(&blocked,0xff,sizeof(blocked));
    Unk_NavId polyIds[128]{};
    unsigned numIds = 0;
    sub_08acaa0(map,&blocked,job,meshes,meshCount,polyIds,&numIds,128,at<uint64_t>(job,0x28));
    RECON_ASSERTF(numIds<128,"linkPolyCount < kMaxLinkPolyCount","c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-map-core.cpp","Build",0x972,"NavMap: Overflowed max known links! Have a programmer increase it");

    memset(&edges,0,sizeof(edges));
    sub_08acc40(map,&walk,&edges,job,meshes,&meshCount,32);
    memset(&small,0,sizeof(small));
    memset(&solid,0,sizeof(solid));
    memset(&costs,0,sizeof(costs));
    sub_08ace10(map,&solid,&small,&costs,&backup,meshes,meshCount,job);

    unsigned count = at<unsigned>(job,0x30);
    RECON_ASSERT(count<=64,"m_count >= 0 && m_count <= kMaxCount","path-waypoints.h","GetWaypointCount",0x26);
    if (count>=2 && count<=64 && !(job->pad_000[1]&0x20)) {
        auto a = start.m;
        auto radius = _mm_set1_ps(1.5f);
        sub_08ac3a0(map,&corridor,a,radius,true);
        for (unsigned i=1; i<count; ++i) {
            auto b = at<Unk_Vec4>(job,0x40+i*16).m;
            auto d = _mm_sub_ps(b,a);
            auto side = xz(Lane2(d),-Lane0(d));
            auto norm = UnkV_Dot3(side,side);
            if (!(Lane0(norm)>FLT_EPSILON)) continue;
            side = mul(_mm_mul_ps(side,UnkV_RsqrtNR(norm)),1.5f);
            Unk_Vec4 quad[] = {_mm_add_ps(a,side),_mm_sub_ps(a,side),
                               _mm_sub_ps(b,side),_mm_add_ps(b,side)};
            sub_08ac420(map,&corridor,quad,4,true);
            sub_08ac3a0(map,&corridor,b,radius,true);
            a = b;
        }
    } else memset(&corridor,0xff,sizeof(corridor));

    for (int i=0; i<452; ++i) {
        obstacles.words[i] = solid.words[i]|small.words[i];
        walk.words[i] |= solid.words[i];
        blocked.words[i] |= solid.words[i];
    }
    Convolve(&walk,&walk,job->pad_000[0x12]);
    Convolve(&blocked,&blocked,job->pad_000[0x12]);
    for (int i=0; i<452; ++i) {
        walk.words[i] |= edges.words[i];
        blocked.words[i] |= small.words[i];
        combined.words[i] = walk.words[i]|small.words[i];
    }

    memset(&links,0,sizeof(links));
    const auto& frame = at<Locator>(job,0xc50);
    for (unsigned i=0; different && i<numIds; ++i) {
        auto* handle = reinterpret_cast<const NavPolyHandle*>(&polyIds[i]);
        auto* p = sub_08991d0(handle);
        if (!p) continue;
        auto* mesh = sub_08991b0(handle);
        if (!mesh) continue;
        sub_08ac4d0(map,&links,handle,frame,true);
        if ((p->m_flags61&0x50)!=0x40) continue;
        for (unsigned j=0; j<p->m_numAdjacent; ++j) {
            unsigned adj = p->m_adjacent[j];
            if (adj==~0u) continue;
            RECON_ASSERT(adj<mesh->m_numPolys,"i < m_numPolys","nav-mesh.h","GetPoly",0x124);
            if (!(mesh->m_pPolys[adj].m_flags61&0x20)) continue;
            auto a = relative(frame,vertex(mesh,p,j));
            auto b = relative(frame,vertex(mesh,p,(j+1)&3));
            sub_0bf4ef0(&links,ToLocal(map,a),ToLocal(map,b),true);
        }
    }
    int cell;
    if (map->sub_08ab8a0(start,&cell)) links.words[cell/64] &= ~(uint64_t(1)<<(cell%64));
    for (int i=0; i<452; ++i) blocked.words[i] |= links.words[i];
}

// @func 0x0008b2150
bool sub_08b2150(NavMap* map, Unk_NavMapJob* job)
{
    // Iterative cost bound, with an intrusive list of cells still to expand.
    // The high bit denotes membership and the low 15 bits are the next cell.
    constexpr uint16_t none = 0x7fff, active = 0x8000;
    constexpr int steps[] = {-1,1,-170,170,0};
    auto* buf = job->m_pScratch;
    auto* link = &at<uint16_t>(buf,0x5a50);
    auto* from = &at<uint8_t>(buf,0x13c18);
    auto* cost = &at<uint16_t>(buf,0x1acfc);
    memset(link,0,0x152ac);
    memset(cost,0xff,0xe1c8);
    auto& blocked = at<Unk_Bitmap2d>(buf,0xe20);
    const auto* penalty = (job->pad_000[1]&0x10) ? nullptr : &at<uint64_t>(buf,0);
    const auto* allowed = (job->pad_000[1]&0x20) ? nullptr : &at<uint64_t>(map,0x1c40);

    int n = job->pad_000[3];
    bool resume = (job->pad_000[0]&4) && n>=2;
    auto start = resume ? at<Unk_Vec4>(job,0x40+(n-2)*16) : at<Unk_Vec4>(map,0x38b0);
    auto end = at<Unk_Vec4>(map,0x38c0);
    int src, dst;
    if (!map->sub_08ab8a0(start,&src) || testBit(blocked,src)) return false;
    if (!resume) at<int>(map,0x38a8) = src;
    if (!map->sub_08ab8a0(end,&dst) || testBit(blocked,dst)) return false;

    auto distance = [dst](int cell) {
        int dx = dst%170-cell%170;
        int dz = dst/170-cell/170;
        return (dx<0 ? -dx : dx)+(dz<0 ? -dz : dz);
    };
    uint16_t head = src, bound = distance(src);
    link[src] = active|none;
    cost[src] = 0;
    from[src] = 4;
    while (cost[dst]==0xffff) {
        if (head==none) return false;
        uint16_t limit = 0xffff, previous = none;
        for (uint16_t cell=head; cell!=none && cell!=dst; cell=link[cell]&none) {
            int remaining = distance(cell);
            uint16_t estimate = cost[cell]+remaining;
            if (estimate>bound) {
                if (estimate<limit) limit = estimate;
                previous = cell;
                continue;
            }

            int x = cell%170;
            int parent = cell+steps[from[cell]&7];
            for (int dir=0; dir<4; ++dir) {
                int neighbor = cell+steps[dir];
                if ((dir==0 && !x) || (dir==1 && x==169) || neighbor<0 ||
                    neighbor>=kBitmap2dCellCount || neighbor==parent) continue;
                uint16_t candidate = cost[cell]+1;
                if (remaining>3) candidate += map->sub_08ab9d0(penalty,allowed,neighbor);
                if (cost[neighbor]<=candidate) continue;
                if (testBit(blocked,neighbor)) {
                    cost[neighbor] = 0;
                    from[neighbor] &= ~7;
                    continue;
                }
                if (!(link[neighbor]&active)) {
                    link[neighbor] = link[cell];
                    link[cell] = active|neighbor;
                }
                cost[neighbor] = candidate;
                from[neighbor] = (from[neighbor]&~7)|(dir^1);
            }
            if (previous==none) head = link[cell]&none;
            else link[previous] = link[cell];
            link[cell] &= none;
        }
        bound = limit;
    }

    auto* path = &at<uint16_t>(buf,0x5650);
    int count = 0, cell = dst;
    do {
        path[count++] = cell;
        if (count>510) break;
        cell += steps[from[cell]&7];
    } while (cell!=src);
    path[count++] = src;
    for (int i=0; i<count/2; ++i) {
        uint16_t tmp = path[i];
        path[i] = path[count-1-i];
        path[count-1-i] = tmp;
    }
    at<Unk_Vec4>(buf,0x7e50) = start;
    at<Unk_Vec4>(buf,0x7e60) = end;
    at<int>(buf,0x7e70) = count;
    return true;
}
