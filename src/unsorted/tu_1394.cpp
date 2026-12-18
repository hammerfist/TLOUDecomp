// Reconstruction of TU 1394 (0xbf0190..0xbf2c08, 21 functions).
// No source-path string; ndlib/util by neighbour interpolation.
//
// A 3D grid of bit sets over a world-space box (Unk_BitGrid, unk/ndlib-util.h): each
// cell holds `bitsPerCell` flags, so a set of objects (one bit each) can be marked in
// every cell they overlap and then gathered for a query region.  The layout routine
// spreads the cells that fit in the caller's buffer over x and z in proportion to the
// box (ny stays 1), optionally capped by a minimum cell size.  Outside users: the nav
// mesh code (gamelib/gameplay/nav/nav-mesh-shared.cpp, TU 901) calls the point and
// sphere gathers.  Two vector helpers (plane from point and normal, index of the
// largest component) open the TU.  All names are placeholders.

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/ndlib-util.h"

// ---------------------------------------------------------------------------
// Inlined helpers (each appears expanded in several functions of the TU).
// ---------------------------------------------------------------------------

// float -> uint32 through a 64-bit unsigned conversion (the 2^63 bias sequence).
static inline uint32_t FloatToU32(float f)
{
    return (uint32_t)(uint64_t)f;
}

// Largest valid cell index per axis; w repeats y (as built in the image).
static inline __m128 CellMax(const Unk_BitGrid *g)
{
    return _mm_setr_ps((float)(g->nx - 1), (float)(g->ny - 1), (float)(g->nz - 1),
                       (float)(g->ny - 1));
}

// World point -> clamped fractional cell coordinates.  NaN lanes clamp to the maximum
// (minps returns its second operand) and then stay there.
static inline __m128 ToCell(const Unk_BitGrid *g, __m128 p, __m128 cellMax)
{
    __m128 origin = _mm_setr_ps(g->origin[0], g->origin[1], g->origin[2], g->origin[1]);
    __m128 scale = _mm_setr_ps(g->cellScale[0], g->cellScale[1], g->cellScale[2],
                               g->cellScale[1]);
    __m128 c = _mm_mul_ps(scale, _mm_sub_ps(p, origin));
    c = _mm_min_ps(c, cellMax);
    return _mm_max_ps(c, _mm_setzero_ps());
}

static inline void StoreCell(uint32_t *out, __m128 c)
{
    float f[4];
    _mm_storeu_ps(f, c);
    out[0] = FloatToU32(f[0]);
    out[1] = FloatToU32(f[1]);
    out[2] = FloatToU32(f[2]);
}

static inline void BoxFromMinMax(const Unk_BitGrid *g, Unk_BitGridBox *box, __m128 lo, __m128 hi)
{
    __m128 cellMax = CellMax(g);
    StoreCell(box->lo, ToCell(g, lo, cellMax));
    StoreCell(box->hi, ToCell(g, hi, cellMax));
}

// Byte offset of cell (x, y, z).
static inline uint64_t CellIndex(const Unk_BitGrid *g, uint32_t x, uint32_t y, uint32_t z)
{
    return (((uint64_t)y * g->nz + z) * g->nx + x) * g->bytesPerCell;
}

// Reverses the bit order of a byte (multiply-and-mask method).
static inline uint8_t ReverseBits(uint32_t b)
{
    return (uint8_t)(((((b * 0x0802u) & 0x22110u) | ((b * 0x8020u) & 0x88440u)) * 0x10101u) >> 16);
}

// @func 0x00bf0190 sym=_ZL11sub_0bf0190PcmPKcz

// @func 0x00bf0250 sym=_ZL11sub_0bf0250PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bf0190, sub_0bf0250)

// @func 0x00bf0370
// Plane through `point` with normal `normal`: {normal.xyz, -dot3(point, normal)}.
// No callers.  INFERRED: the plane reading.
Unk_Vec4 sub_0bf0370(const Unk_Vec4 &point, const Unk_Vec4 &normal)
{
    __m128 n = normal.m;
    // Q14: the dot product adds the swapped pair second (vaddps x, t, swapped).
    __m128 d = _mm_sub_ps(_mm_setzero_ps(), UnkV_Dot3P(n, point.m));
    return Unk_Vec4(_mm_blend_ps(n, d, 8));
}

// @func 0x00bf03b0
// Index (0..3) of the largest component; earlier components win ties and NaNs.
uint64_t sub_0bf03b0(const Unk_Vec4 &v)
{
    __m128 x = UnkV_Splat0(v.m);
    __m128 y = UnkV_Splat1(v.m);
    __m128 z = UnkV_Splat2(v.m);
    __m128 w = UnkV_Splat3(v.m);
    uint64_t index = 0;
    __m128 best = x;
    if (_mm_movemask_ps(_mm_cmplt_ps(best, y)) == 0xf) {
        index = 1;
        best = y;
    }
    if (_mm_movemask_ps(_mm_cmplt_ps(best, z)) == 0xf) {
        index = 2;
        best = z;
    }
    if (_mm_movemask_ps(_mm_cmplt_ps(best, w)) == 0xf)
        index = 3;
    return index;
}

// @func 0x00bf0420
// Attaches the bit storage: `buffer`, or new[] of `size` bytes when it is null.
void sub_0bf0420(Unk_BitGrid *g, uint32_t size, uint8_t *buffer)
{
    g->bufferSize = size;
    if (buffer == NULL)
        buffer = new uint8_t[size];
    g->bits = buffer;
}

// @func 0x00bf0450
// Layout for a box of size `extent` (x and z used): as many cells as the buffer
// holds, split between x and z in proportion to the box; when cellSize > 0 the counts
// are capped at extent / cellSize + 1.  Then cellScale = counts / max(extent, 0.1).
// A degenerate box (or no bits per cell) gives a 1 x 1 x 1 grid with zero scale.
void sub_0bf0450(Unk_BitGrid *g, const Unk_Vec4 &extent, float cellSize)
{
    __m128 ext = extent.m;
    float ex = _mm_cvtss_f32(ext);
    float ez = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(ext), 1)));
    if (g->bitsPerCell == 0 || !(ex > 0.0f) || !(ez > 0.0f)) {
        g->bytesPerCell = 1;
        g->nx = 1;
        g->ny = 1;
        g->nz = 1;
        g->cellScale[0] = 0.0f;
        g->cellScale[1] = 0.0f;
        g->cellScale[2] = 0.0f;
        return;
    }
    uint32_t bpc = (g->bitsPerCell + 7u) >> 3;
    g->bytesPerCell = (uint16_t)bpc;
    uint64_t cells = g->bufferSize / bpc;
    g->ny = 1;
    float s = sqrtf((float)(int64_t)cells / (ex * ez));
    float fx = s * ex;
    float fz = s * ez;
    uint32_t nx, nz;
    if (fz > fx) {
        uint64_t n = (uint64_t)floorf(fx + 0.5f);
        n = n > 1 ? n : 1;
        nx = (uint32_t)n;
        nz = (uint32_t)(cells / nx);
    } else {
        uint64_t n = (uint64_t)floorf(fz + 0.5f);
        n = n > 1 ? n : 1;
        nz = (uint32_t)n;
        nx = (uint32_t)(cells / nz);
    }
    g->nz = nz;
    g->nx = nx;
    if (cellSize > 0.0f) {
        __m128 inv = UnkV_RecipNR(_mm_set1_ps(cellSize));
        uint64_t mx = (uint64_t)_mm_cvtss_f32(_mm_mul_ps(UnkV_Splat0(ext), inv)) + 1;
        uint64_t mz = (uint64_t)_mm_cvtss_f32(_mm_mul_ps(UnkV_Splat2(ext), inv)) + 1;
        if (nx >= mx)
            nx = (uint32_t)mx;
        if (nz >= mz)
            nz = (uint32_t)mz;
        g->nx = nx;
        g->nz = nz;
    }
    __m128 r = UnkV_RecipNR(_mm_max_ps(_mm_set1_ps(0.1f), ext));
    __m128 scale = _mm_mul_ps(_mm_setr_ps((float)nx, 1.0f, (float)nz, 1.0f), r);
    float f[4];
    _mm_storeu_ps(f, scale);
    g->cellScale[0] = f[0];
    g->cellScale[1] = f[1];
    g->cellScale[2] = f[2];
}

// @func 0x00bf06c0
// Cell box covering the world box [lo, hi].
void sub_0bf06c0(const Unk_BitGrid *g, Unk_BitGridBox *box, const Unk_Vec4 &lo, const Unk_Vec4 &hi)
{
    BoxFromMinMax(g, box, lo.m, hi.m);
}

// @func 0x00bf0870
// Cell box of the single cell holding `p`.
void sub_0bf0870(const Unk_BitGrid *g, Unk_BitGridBox *box, const Unk_Vec4 &p)
{
    uint32_t c[3];
    StoreCell(c, ToCell(g, p.m, CellMax(g)));
    box->lo[0] = c[0];
    box->lo[1] = c[1];
    box->lo[2] = c[2];
    box->hi[0] = c[0];
    box->hi[1] = c[1];
    box->hi[2] = c[2];
}

// @func 0x00bf09b0
// Cell box of the sphere {centre.xyz, radius in w}.
void sub_0bf09b0(const Unk_BitGrid *g, Unk_BitGridBox *box, const Unk_Vec4 &sphere)
{
    __m128 r = UnkV_Splat3(sphere.m);
    BoxFromMinMax(g, box, _mm_sub_ps(sphere.m, r), _mm_add_ps(sphere.m, r));
}

// @func 0x00bf0b70
// Sets flag `bit` in every cell of the box.
void sub_0bf0b70(Unk_BitGrid *g, uint64_t bit, const Unk_BitGridBox *box)
{
    uint32_t bpc = g->bytesPerCell;
    uint8_t mask = (uint8_t)(0x80u >> (bit & 7));
    uint32_t cy = box->hi[1] + 1 - box->lo[1];
    uint32_t cz = box->hi[2] + 1 - box->lo[2];
    uint32_t cx = box->hi[0] + 1 - box->lo[0];
    if (cy == 0 || cz == 0 || cx == 0)
        return;
    uint64_t zStride = (uint64_t)g->nx * bpc;
    uint64_t yStride = (uint64_t)g->nz * zStride;
    uint8_t *plane = g->bits + box->lo[1] * yStride + box->lo[2] * zStride +
                     ((bit >> 3) + (uint64_t)box->lo[0] * bpc);
    for (uint64_t y = cy; y != 0; --y, plane += yStride) {
        uint8_t *row = plane;
        for (uint64_t z = cz; z != 0; --z, row += zStride) {
            uint8_t *p = row;
            for (uint64_t x = cx; x != 0; --x, p += bpc)
                *p |= mask;
        }
    }
}

// @func 0x00bf0c50
// Clears flag `bit` in every cell of the box.
void sub_0bf0c50(Unk_BitGrid *g, uint64_t bit, const Unk_BitGridBox *box)
{
    uint32_t bpc = g->bytesPerCell;
    uint8_t mask = (uint8_t)~(0x80u >> (bit & 7));
    uint32_t cy = box->hi[1] + 1 - box->lo[1];
    uint32_t cz = box->hi[2] + 1 - box->lo[2];
    uint32_t cx = box->hi[0] + 1 - box->lo[0];
    if (cy == 0 || cz == 0 || cx == 0)
        return;
    uint64_t zStride = (uint64_t)g->nx * bpc;
    uint64_t yStride = (uint64_t)g->nz * zStride;
    uint8_t *plane = g->bits + box->lo[1] * yStride + box->lo[2] * zStride +
                     ((bit >> 3) + (uint64_t)box->lo[0] * bpc);
    for (uint64_t y = cy; y != 0; --y, plane += yStride) {
        uint8_t *row = plane;
        for (uint64_t z = cz; z != 0; --z, row += zStride) {
            uint8_t *p = row;
            for (uint64_t x = cx; x != 0; --x, p += bpc)
                *p &= mask;
        }
    }
}

// @func 0x00bf0d40
// ORs the flags of every cell in the box into `out` (bytesPerCell bytes), with the
// bit order of each byte reversed (cell bit i becomes bit (i & 7) of out[i >> 3]).
// bytesPerCell is re-read after every byte store (out may alias the grid).
void sub_0bf0d40(const Unk_BitGrid *g, uint8_t *out, const Unk_BitGridBox *box)
{
    uint32_t bpc = g->bytesPerCell;
    uint32_t cy = box->hi[1] + 1 - box->lo[1];
    uint32_t cz = box->hi[2] + 1 - box->lo[2];
    uint32_t cx = box->hi[0] + 1 - box->lo[0];
    if (cy == 0 || cz == 0)
        return;
    uint64_t zStride = (uint64_t)g->nx * bpc;
    uint64_t yStride = (uint64_t)g->nz * zStride;
    const uint8_t *plane = g->bits + box->lo[1] * yStride +
                           ((uint64_t)box->lo[0] * bpc + box->lo[2] * zStride);
    for (uint64_t y = cy; y != 0; --y, plane += yStride) {
        if (cx == 0)
            continue;
        const uint8_t *row = plane;
        for (uint64_t z = cz; z != 0; --z, row += zStride) {
            const uint8_t *cell = row;
            for (uint64_t x = cx; x != 0; --x, cell += bpc) {
                for (uint64_t i = 0; i < g->bytesPerCell; ++i)
                    out[i] |= ReverseBits(cell[i]);
            }
        }
    }
}

// @func 0x00bf1780
// Clears all bit storage (bufferSize bytes).
void sub_0bf1780(Unk_BitGrid *g)
{
    memset(g->bits, 0, g->bufferSize);
}

// @func 0x00bf17a0
// Sets flag `bit` in the cell holding `p`.
void sub_0bf17a0(Unk_BitGrid *g, uint64_t bit, const Unk_Vec4 &p)
{
    uint32_t c[3];
    StoreCell(c, ToCell(g, p.m, CellMax(g)));
    g->bits[CellIndex(g, c[0], c[1], c[2]) + (bit >> 3)] |= (uint8_t)(0x80u >> (bit & 7));
}

// @func 0x00bf1920
// Clears flag `bit` in the cell holding `p`.
void sub_0bf1920(Unk_BitGrid *g, uint64_t bit, const Unk_Vec4 &p)
{
    uint32_t c[3];
    StoreCell(c, ToCell(g, p.m, CellMax(g)));
    g->bits[CellIndex(g, c[0], c[1], c[2]) + (bit >> 3)] &= (uint8_t)~(0x80u >> (bit & 7));
}

// @func 0x00bf1aa0
// Set-up for the world box [lo, hi] with `bitsPerCell` flags per cell; the layout
// (sub_0bf0450) is inlined.
void sub_0bf1aa0(Unk_BitGrid *g, uint16_t bitsPerCell, const Unk_Vec4 &lo, const Unk_Vec4 &hi,
                 float cellSize)
{
    g->origin[0] = _mm_cvtss_f32(lo.m);
    g->origin[1] = _mm_cvtss_f32(UnkV_Splat1(lo.m));
    g->origin[2] = _mm_cvtss_f32(UnkV_Splat2(lo.m));
    g->bitsPerCell = bitsPerCell;
    sub_0bf0450(g, Unk_Vec4(_mm_sub_ps(hi.m, lo.m)), cellSize);
}

// @func 0x00bf1d10
// Gathers (sub_0bf0d40) the flags of the cell holding `p` into `out`.
void sub_0bf1d10(const Unk_BitGrid *g, uint8_t *out, const Unk_Vec4 &p)
{
    Unk_BitGridBox box;
    sub_0bf0870(g, &box, p);
    sub_0bf0d40(g, out, &box);
}

// @func 0x00bf1e70
// Gathers the flags of every cell overlapping the world box [lo, hi].
void sub_0bf1e70(const Unk_BitGrid *g, uint8_t *out, const Unk_Vec4 &lo, const Unk_Vec4 &hi)
{
    Unk_BitGridBox box;
    BoxFromMinMax(g, &box, lo.m, hi.m);
    sub_0bf0d40(g, out, &box);
}

// @func 0x00bf2820
// Gathers the flags around the sphere (pos.xyz, radius); while nothing at all is set
// in `out`, grows the cell box by one cell on every side that is not at the grid
// border and gathers again, until something is found or the box cannot grow.
void sub_0bf2820(const Unk_BitGrid *g, uint8_t *out, const Unk_Vec4 &pos, float radius)
{
    __m128 r = _mm_set1_ps(radius);
    __m128 c = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(radius), 0x24), pos.m, 7);
    Unk_BitGridBox box;
    BoxFromMinMax(g, &box, _mm_sub_ps(c, r), _mm_add_ps(r, c));
    sub_0bf0d40(g, out, &box);
    uint32_t bpc = g->bytesPerCell;
    for (;;) {
        uint8_t any = 0;
        for (uint32_t i = 0; i < bpc; ++i)
            any |= out[i];
        if (any != 0)
            return;
        uint64_t grew = 0;
        if (box.lo[0] != 0) {
            --box.lo[0];
            grew = 1;
        }
        if (box.hi[0] < g->nx - 1) {
            ++box.hi[0];
            ++grew;
        }
        if (box.lo[1] != 0) {
            --box.lo[1];
            ++grew;
        }
        if (box.hi[1] < g->ny - 1) {
            ++box.hi[1];
            ++grew;
        }
        if (box.lo[2] != 0) {
            --box.lo[2];
            ++grew;
        }
        if (box.hi[2] < g->nz - 1) {
            ++box.hi[2];
            ++grew;
        }
        sub_0bf0d40(g, out, &box);
        if (grew == 0)
            return;
    }
}

namespace GridClip1394 {
static inline __m128 axis(unsigned i) {
    return _mm_setr_ps(i==0,i==1,i==2,0);
}
static inline __m128 cross(__m128 a,__m128 b) {
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
static inline void slab(Unk_Vec4* planes,__m128 p,__m128 n,float radius) {
    __m128 d=n*_mm_set1_ps(radius);
    planes[0]=sub_0bf0370(p+d,n);
    planes[1]=sub_0bf0370(p-d,-n);
}

// Reject a cell when its corner nearest the inside of a clipping plane
// lies outside it. Swept gathers use an open boundary, triangles a closed one.
template<class Visit>
static void clip(const Unk_BitGrid* g,const Unk_BitGridBox& box,const Unk_Vec4* planes,
                 int count,bool open,Visit visit) {
    __m128 scale=_mm_setr_ps(g->cellScale[0],g->cellScale[1],g->cellScale[2],g->cellScale[1]);
    __m128 step=UnkV_RecipNR(scale);
    __m128 origin=_mm_setr_ps(g->origin[0],g->origin[1],g->origin[2],1.f);
    __m128 row=origin+step*_mm_setr_ps(box.lo[0],box.lo[1],box.lo[2],0);
    __m128 dx=_mm_setr_ps(step[0],0,0,0),dy=_mm_setr_ps(0,step[1],0,0),dz=_mm_setr_ps(0,0,step[2],0);
    for (uint32_t y=box.lo[1];y<=box.hi[1];++y,row+=dy) {
        __m128 line=row;
        for (uint32_t z=box.lo[2];z<=box.hi[2];++z,line+=dz) {
            __m128 cell=line;
            for (uint32_t x=box.lo[0];x<=box.hi[0];++x,cell+=dx) {
                bool inside=true;
                for (int j=0;j<count;++j) {
                    __m128 p=planes[j].m;
                    __m128 corner=_mm_blendv_ps(cell+step,cell,_mm_cmpge_ps(p,_mm_setzero_ps()));
                    __m128 m=p*_mm_blend_ps(corner,_mm_set1_ps(1.f),8);
                    float d=(m[0]+m[1])+(m[2]+m[3]);
                    if (open ? d>=0 : d>0) { inside=false; break; }
                }
                if (inside) visit(g->bits+CellIndex(g,x,y,z));
            }
        }
    }
}
}

// @func 0x00bf0e80
void sub_0bf0e80(Unk_BitGrid* g,uint64_t bit,const Unk_Vec4& a,
                  const Unk_Vec4& b,const Unk_Vec4& c) {
    using namespace GridClip1394;
    Unk_BitGridBox box;
    BoxFromMinMax(g,&box,_mm_min_ps(_mm_min_ps(a.m,b.m),c.m),_mm_max_ps(_mm_max_ps(a.m,b.m),c.m));
    __m128 n=cross(b.m-a.m,c.m-a.m);
    __m128 sq=UnkV_Dot3(n,n);
    const float epsilon=1.08420217e-19f;
    if (!(sq[0]>epsilon)) {
        sub_0bf0b70(g,bit,&box);
        return;
    }
    n*=UnkV_RsqrtNR(sq);
    unsigned major=sub_0bf03b0(UnkV_Abs(n));
    __m128 direction=axis(major);
    if (n[major]<0) direction=-direction;
    Unk_Vec4 planes[5];
    __m128 point[]={a.m,b.m,c.m,a.m};
    for (int i=0;i<3;++i) {
        __m128 side=cross(point[i+1]-point[i],direction);
        __m128 length2=UnkV_Dot3(side,side);
        if (!(length2[0]>epsilon)) {
            sub_0bf0b70(g,bit,&box);
            return;
        }
        planes[i]=sub_0bf0370(point[i],side*UnkV_RsqrtNR(length2));
    }
    slab(planes+3,a.m,n,.001f);
    clip(g,box,planes,5,false,[&](uint8_t* cell){ cell[bit>>3]|=0x80u>>(bit&7); });
}

// @func 0x00bf2030
void sub_0bf2030(const Unk_BitGrid* g,uint8_t* out,const Unk_Vec4& p,
                  const Unk_Vec4& delta,float radius) {
    using namespace GridClip1394;
    __m128 end=p.m+delta.m,r=_mm_set1_ps(radius);
    Unk_BitGridBox box;
    BoxFromMinMax(g,&box,_mm_min_ps(p.m,end)-r,_mm_max_ps(p.m,end)+r);
    unsigned major=sub_0bf03b0(_mm_blend_ps(UnkV_Abs(delta.m),_mm_setzero_ps(),8));
    Unk_Vec4 planes[4];
    for (int i=0;i<2;++i) {
        __m128 n=cross(delta.m,axis((major+i+1)%3));
        slab(planes+2*i,p.m,n*UnkV_RsqrtNR(UnkV_Dot3(n,n)),radius);
    }
    clip(g,box,planes,4,true,[&](const uint8_t* cell) {
        for (unsigned j=0;j<g->bytesPerCell;++j) out[j]|=cell[j];
    });
}
