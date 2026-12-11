// bg-geometry.cpp
//
// TU 1296 (0xb02eb0..0xb0414a, 17 functions).  Reconstruction by o55-rnd-7.
// Original path (assert file string at 0xb034cf):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/bg-geometry.cpp
//
// Background geometry (Unk_BgGeometry, unk/render.h): the CreateBackgroundJob job [N job name,
// registered by the static initialiser] builds the material, mesh and mesh-instance groups of a
// level (geo-group.cpp code), counts the instances and creates one collection per geometry.
// GetMeshInstance [N] is inline code of ndlib/render/ngen/geo-group.h (line 0x8d).
//
// sub_0b033b0 CreateCollections [N] (array new with an inlined constructor loop, a VLA of
// per-prototype counters and per-collection arrays) and sub_0b03860 (per-instance cubemap probe
// selection, called by LoginInstances) were added by render-35.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"           // RECON_ASSERT / RECON_ASSERTF
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, sub_0c6ad30, sub_0c6b090, sub_0b3a610
#include "unk/corelib-memory.h"   // sub_0c81070, sub_0c81270
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"         // sub_0986f20 / sub_0986fb0, sub_0c6a740
#include "unk/level.h"            // g_181a770
#include "unk/render.h"
#include "unk/simd-vec.h"         // UnkV_* (render-35)
#include "../../../corelib/job/job-system.h"   // sub_0c6b2f0

#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/bg-geometry.cpp";

// GetMeshInstance (inline, ndlib/render/ngen/geo-group.h) [N function string].
static inline Unk_NgenMesh* GetMeshInstance(Unk_GeoMeshInstGroup* g, int32_t iMeshInstance)
{
    RECON_ASSERTF(iMeshInstance < g->m_08, "iMeshInstance < m_numMeshInstances",
                  ".\\ndlib/render/ngen/geo-group.h", "GetMeshInstance", 0x8d,
                  "Requesting mesh instance %d, but only %d instances in geo group!", iMeshInstance,
                  g->m_08);
    return g->m_10[iMeshInstance];
}

// @func 0x00b02eb0 sym=_ZL11sub_0b02eb0PcmPKcz
// @func 0x00b02f70 sym=_ZL11sub_0b02f70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b02eb0, sub_0b02f70)

// @func 0x00b03090
// INFERRED: initialiser: clears everything but +0x00 and +0x44.
void sub_0b03090(Unk_BgGeometry* self)
{
    self->m_48 = 0;
    self->m_08 = NULL;
    self->m_10 = NULL;
    self->m_18 = NULL;
    self->m_20 = NULL;
    self->m_28 = 0;
    self->m_2c = 0;
    self->m_30 = 0;
    self->m_34 = 0;
    self->m_38 = NULL;
    self->m_40 = false;
    self->m_50 = NULL;
    self->m_58 = NULL;
    self->m_60 = NULL;
}

// @func 0x00b030c0
// Job entry point [N job name]: the argument is the Unk_BgGeometry.
void CreateBackgroundJob(uint64_t pGeometry)
{
    sub_0b031a0((Unk_BgGeometry*)pGeometry);
}

// @func 0x00b030d0
// INFERRED: starts CreateBackgroundJob for this geometry; waits for it at once when
// g_1820738 is set.
void sub_0b030d0(Unk_BgGeometry* self, Unk_GeometryDesc* pSource, Unk_GeoBuildArgs* pArgs,
                 const char* name, uint8_t* pPackage)
{
    self->m_38 = name;
    self->m_00 = pSource;
    self->m_20 = pArgs;
    self->m_58 = pPackage;
    self->m_40 = pPackage[0x148];
    Unk_JobDesc desc;
    desc.field_00 = CreateBackgroundJob;
    desc.field_08 = (uint64_t)self;
    for (int i = 0; i < 5; ++i)
        desc.field_10[i] = 0;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, &self->m_60, "", 0, "", 7, sub_0c6b2f0() > 6 ? 0xc0 : 0x3e);
    if (self->m_60 != NULL && g_1820738) {
        sub_0c6b090(self->m_60, 0, 0);
        self->m_60 = NULL;
    }
}

// @func 0x00b031a0
// Job body: builds the three groups inside a level-memory scope of the package, creates the
// collections and counts the instances.
void sub_0b031a0(Unk_BgGeometry* self)
{
    uint64_t levelMem[0x70 / 8];   // scoped level allocator; 0x70 bytes fit the frame [V 0xb031ab]
    sub_0986f20(levelMem, self->m_58, "", 0, "");

    Unk_GeoMeshInstGroup* pInstances = (Unk_GeoMeshInstGroup*)operator new(0x18);
    sub_0b556c0(pInstances);
    self->m_10 = pInstances;
    Unk_GeoMeshGroup* pMeshes = (Unk_GeoMeshGroup*)operator new(0x10);
    sub_0b55140(pMeshes);
    self->m_08 = pMeshes;
    Unk_GeoMaterialGroup* pMaterials = (Unk_GeoMaterialGroup*)operator new(0x28);
    sub_0b54a50(pMaterials);
    self->m_18 = pMaterials;

    (void)__rdtsc();   // timer read, result unused [V 0xb03223]
    PrepareBinary(&self->m_00);

    uint8_t flags[2];   // [V -0x98]: passed as the last argument of the mesh and instance builds
    flags[0] = 0;
    flags[1] = 0;
    uint8_t* pLevel = *(uint8_t**)(self->m_58 + 0x28);
    if (pLevel != NULL)
        flags[1] = pLevel[0x465] & 1;

    sub_0b54af0(self->m_18, sub_0b3a610(), false, (Unk_GeoMatSource*)self->m_00, self->m_38,
                self->m_40, self->m_20);
    sub_0b55150(self->m_08, sub_0b3a610(), (Unk_GeoMeshSource*)self->m_00, self->m_38, self->m_18,
                flags);
    sub_0b556d0(self->m_10, sub_0b3a610(), (Unk_GeoInstSource*)self->m_00, self->m_38, (Unk_GeoKeyedPtr*)self->m_08,
                self->m_20->m_28, flags);
    sub_0b3a610();   // result unused [V 0xb032db]
    sub_0b033b0(self);
    if (self->m_20 != NULL)
        sub_0afe130(self->m_20, self->m_18, 0);

    self->m_28 = 0;
    self->m_2c = 0;
    self->m_30 = 0;
    self->m_34 = 0;
    Unk_GeoMeshInstGroup* g = self->m_10;
    int64_t n = g->m_08;
    for (int64_t i = 0; i < n; ++i) {
        uint8_t* pMesh = (uint8_t*)g->m_10[i];
        Unk_NgenMeshE8* pE8 = *(Unk_NgenMeshE8**)(pMesh + 0xe8);
        if (pE8 != NULL && pE8->m_50 > 0) {
            ++self->m_28;
            if (*(const uint16_t*)(pMesh + 0xb0) & 8)
                ++self->m_30;
            if (*(const uint16_t*)(pMesh + 0xb0) & 0x10)
                ++self->m_2c;
            if (*(void* const*)(pMesh + 0xd8) != NULL)
                ++self->m_34;
        }
    }
    (void)__rdtsc();   // timer read, result unused [V 0xb03394]
    sub_0986fb0(levelMem);
}

// Overflow-checked size of an array new (mul; cmovno / cmovo -> all ones on overflow).
static inline uint64_t BgArraySize(uint64_t count, uint64_t elemSize)
{
    uint64_t size;
    if (__builtin_mul_overflow(count, elemSize, &size))
        size = ~(uint64_t)0;
    return size;
}

// @func 0x00b033b0
// CreateCollections [N assert function] (render-35): one collection (Unk_MeshInstGroup view of
// Unk_BgCollection) per geometry of the description; every mesh instance goes into the
// collection of its prototype (the geometry index its description resolves to).
void sub_0b033b0(Unk_BgGeometry* self)
{
    int64_t numCollections = self->m_00->m_18;
    self->m_48 = (int32_t)numCollections;
    if (numCollections == 0)
        return;

    // Array new with the element constructor inlined (no cookie) [V 0xb033f0..0xb03477].
    Unk_MeshInstGroup* pColl =
        (Unk_MeshInstGroup*)operator new[](BgArraySize((uint64_t)numCollections, 0xe8));
    for (Unk_MeshInstGroup* g = pColl; g != pColl + numCollections; ++g) {
        g->m_00 = NULL;
        g->m_numMeshes = 0;
        g->m_meshes = NULL;
        ((uint8_t*)g)[0xd0] = 0;   // +0xd0 flag byte (pad_d0 in the shared view)
        g->m_paInstancedSubMesh = NULL;
        g->m_numInstancedSubMeshes = 0;
        g->m_perViewDirty = true;
        memset(g->m_perViewCount, 0, sizeof(g->m_perViewCount));   // +0x18..+0x54
        memset(g->m_perView, 0, sizeof(g->m_perView));             // +0x58..+0xd0
    }
    self->m_50 = (Unk_BgCollection*)pColl;

    // Count the instances of each prototype.
    for (int64_t i = 0; i < self->m_10->m_08; ++i) {
        int64_t prototypeIndex = self->m_00->m_30[i]->m_08.m_08;
        RECON_ASSERT(prototypeIndex >= 0, "prototypeIndex >= 0", s_file, "CreateCollections", 0x1ac);
        ++((Unk_MeshInstGroup*)self->m_50)[prototypeIndex].m_numMeshes;
    }

    // Per collection: the mesh array and the 15 per-view arrays, each of m_numMeshes entries.
    int32_t counts[self->m_48];   // VLA [V alloca 0xb0350a]
    for (int64_t c = 0; c < self->m_48; ++c) {
        counts[c] = 0;
        Unk_MeshInstGroup* g = &((Unk_MeshInstGroup*)self->m_50)[c];
        if (g->m_numMeshes > 0) {
            g->m_meshes = new Unk_NgenMesh*[g->m_numMeshes];
            for (int v = 0; v < 15; ++v)
                ((Unk_MeshInstGroup*)self->m_50)[c].m_perView[v] =
                    new Unk_NgenMesh*[((Unk_MeshInstGroup*)self->m_50)[c].m_numMeshes];
        } else {
            g->m_meshes = NULL;
        }
    }

    // Fill them.
    for (int64_t i = 0; i < self->m_10->m_08; ++i) {
        Unk_GeometryDesc* desc = self->m_00;
        int64_t prototypeIndex = desc->m_30[i]->m_08.m_08;
        Unk_MeshInstGroup* g = &((Unk_MeshInstGroup*)self->m_50)[prototypeIndex];
        g->m_00 = desc->m_20[prototypeIndex];
        Unk_NgenMesh* pMesh = GetMeshInstance(self->m_10, (int32_t)i);
        g->m_meshes[counts[prototypeIndex]++] = pMesh;
        ((uint8_t*)&((Unk_MeshInstGroup*)self->m_50)[prototypeIndex])[0xd0] = 0;
    }
}

// @func 0x00b03740
// INFERRED: stores an id in the geometry and in every mesh instance (+0xb8).
void sub_0b03740(Unk_BgGeometry* self, uint32_t id)
{
    self->m_44 = id;
    Unk_GeoMeshInstGroup* g = self->m_10;
    if (g == NULL)
        return;
    uint32_t n = g->m_08;
    for (uint32_t i = 0; i != n; ++i)
        *(uint32_t*)((uint8_t*)GetMeshInstance(self->m_10, (int32_t)i) + 0xb8) = id;
}

// @func 0x00b03820
// INFERRED: true when the build job has finished (its counter is then released).
bool sub_0b03820(Unk_BgGeometry* self)
{
    bool done = true;
    if (self->m_60 != NULL) {
        if (self->m_60->field_20 != 0) {
            done = false;
        } else {
            sub_0c6a740(self->m_60);
            self->m_60 = NULL;
        }
    }
    return done;
}

// ndjob::IsRenderFrameJob() (the sub_0c6acc0 sign test inlined everywhere; background.cpp).
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// INFERRED: an inlined affine inverse and point transform.  The probe record holds three rows
// r0..r2 (+0x60..+0x80); transposed with (0, 0, 0, 1) they give the rows c0..c3 of a 4x4
// matrix.  The inverse 3x3 is the cofactor rows times 1/det (RecipNR), its translation
// -(c3.x R0 + c3.y R1 + c3.z R2) / det; returns pos (splatted px, py, pz) in probe space
// [V 0xb03a05..0xb03b42].
static inline __m128 BgProbeLocalPos(const Unk_0ac5f60Dst* rec, __m128 px, __m128 py, __m128 pz)
{
    __m128 c0 = UnkR_Load(rec->m_00.m[6]);
    __m128 c1 = UnkR_Load(rec->m_00.m[7]);
    __m128 c2 = UnkR_Load(rec->m_00.m[8]);
    __m128 c3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(c0, c1, c2, c3);
    const __m128 zero = _mm_setzero_ps();
    __m128 x01 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(c0, _mm_permute_ps(c1, 9)),
                                           _mm_mul_ps(c1, _mm_permute_ps(c0, 9))), 9);   // c0 x c1
    __m128 x12 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(c1, _mm_permute_ps(c2, 9)),
                                           _mm_mul_ps(c2, _mm_permute_ps(c1, 9))), 9);   // c1 x c2
    __m128 x20 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(c2, _mm_permute_ps(c0, 9)),
                                           _mm_mul_ps(c0, _mm_permute_ps(c2, 9))), 9);   // c2 x c0
    __m128 det = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(c2, x01)));
    __m128 inv = _mm_blend_ps(UnkV_RecipNR(det), zero, 8);
    __m128 lo = _mm_unpacklo_ps(x12, x20);
    __m128 hi = _mm_unpackhi_ps(x12, x20);
    __m128 r0 = _mm_shuffle_ps(lo, x01, 0x04);
    __m128 r1 = _mm_shuffle_ps(lo, x01, 0x1e);
    __m128 r2 = _mm_shuffle_ps(hi, x01, 0x24);
    __m128 t = _mm_sub_ps(zero, c3);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(t), r2),
                           _mm_add_ps(_mm_mul_ps(UnkV_Splat0(t), r0), _mm_mul_ps(UnkV_Splat1(t), r1)));
    tr = _mm_add_ps(_mm_mul_ps(tr, inv), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    __m128 p = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r2, inv), pz),
                          _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r0, inv), px), _mm_mul_ps(_mm_mul_ps(r1, inv), py)));
    return _mm_add_ps(tr, p);
}

// @func 0x00b03860
// (render-35) Called by LoginInstances (background.cpp).  For every mesh instance with flag
// bit 0x40000 (in either word of +0x148) picks the nearest cubemap probe of the background
// whose box contains the instance position (+0x40), gives the mesh a 0x40-byte block (+0x120,
// first word the probe texture or the default g_1a39240) and grows its 0x330-byte constant
// block (+0x118) to 0x4e0: probe constants at +0x330 (sub_0ac6b90), the transposed background
// locator matrix at +0x490 and the probe's +0xbc byte (1 without a probe) at +0x4d0.
void sub_0b03860(Unk_BgGeometry* self, Unk_Background* pBg)
{
    int32_t n = self->m_10->m_08;
    for (int32_t i = 0; i < n; ++i) {
        Unk_NgenMesh* pMesh = GetMeshInstance(self->m_10, i);
        uint8_t* pMeshBytes = (uint8_t*)pMesh;
        if (!(*(const uint64_t*)(pMeshBytes + 0x148) & 0x0004000000040000ULL))
            continue;

        Unk_CubemapSet* pSet = pBg->m_0e0;
        Unk_CubemapEntry* pBest = NULL;
        if (pSet != NULL && (int32_t)pSet->m_numCubemaps > 0) {
            int32_t numCubemaps = (int32_t)pSet->m_numCubemaps;
            __m128 pos = UnkR_Load(pMesh->m_10[3]);
            __m128 px = UnkV_Splat0(pos), py = UnkV_Splat1(pos), pz = UnkV_Splat2(pos);
            float bestDist = 3.40282347e+38f;
            for (int32_t k = 0; k < numCubemaps; ++k) {
                Unk_CubemapEntry* pEntry = &pSet->m_entries[k];
                const Unk_0ac5f60Dst* rec = (const Unk_0ac5f60Dst*)pEntry->m_pos;
                Unk_CubemapConsts consts;   // filled, not read [V 0xb03a00]
                sub_0ac6b90(pSet, &consts, rec, true);
                __m128 local = BgProbeLocalPos(rec, px, py, pz);
                __m128 d = _mm_sub_ps(pos, UnkR_Load(rec->m_00.m[0]));
                float dist = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
                bool inside = (_mm_movemask_ps(_mm_cmple_ps(UnkR_Load(rec->m_00.m[9]), local)) & 7) == 7 &&
                              (_mm_movemask_ps(_mm_cmple_ps(local, UnkR_Load(rec->m_00.m[10]))) & 7) == 7;
                bool better = bestDist > dist && inside;
                if (better)
                    bestDist = dist;
                if (better)
                    pBest = pEntry;
            }
        }

        uint64_t* pBlock = (uint64_t*)operator new(0x40);
        memset(pBlock, 0, 0x40);
        *(uint64_t**)(pMeshBytes + 0x120) = pBlock;
        uint8_t* pConsts = (uint8_t*)sub_0c81090(0x4e0, 0x10);
        if (pMesh->m_118 != NULL)
            memcpy(pConsts, pMesh->m_118, 0x330);
        pMesh->m_118 = pConsts;

        if (pBest != NULL && pBest->m_res != NULL) {
            pBlock[0] = (uint64_t)pBest->m_res->m_10;
            sub_0ac6b90(pSet, (Unk_CubemapConsts*)(pConsts + 0x330), (const Unk_0ac5f60Dst*)pBest->m_pos,
                        true);
            const Unk_Vec4f* loc = IsRenderFrameJob() ? &pBg->m_0b0 : &pBg->m_090;
            // Rotation rows of the locator quaternion loc[1] and (loc[0].xyz, 1) (as in
            // background.cpp UpdateTransform), stored transposed [V 0xb03c9a..0xb03d88].
            const __m128 zero = _mm_setzero_ps();
            __m128 q = UnkR_Load(loc[1]);
            __m128 q2 = _mm_add_ps(q, q);
            __m128 qyzx = _mm_permute_ps(q, 9);
            __m128 qzxy = _mm_permute_ps(q, 0x12);
            __m128 sq = _mm_mul_ps(q, q2);
            __m128 w2 = UnkV_Splat3(q2);
            __m128 dg = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
            __m128 a = _mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, w2));
            __m128 b = _mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, w2));
            dg = _mm_blend_ps(dg, zero, 8);
            a = _mm_blend_ps(a, zero, 8);
            b = _mm_blend_ps(b, zero, 8);
            __m128 row0 = _mm_blend_ps(_mm_blend_ps(a, dg, 1), b, 4);
            __m128 row1 = _mm_blend_ps(_mm_blend_ps(dg, b, 1), a, 4);
            __m128 row2 = _mm_blend_ps(_mm_blend_ps(b, a, 1), dg, 4);
            __m128 row3 = _mm_blend_ps(UnkR_Load(loc[0]), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
            _MM_TRANSPOSE4_PS(row0, row1, row2, row3);
            _mm_storeu_ps((float*)(pConsts + 0x490), row0);
            _mm_storeu_ps((float*)(pConsts + 0x4a0), row1);
            _mm_storeu_ps((float*)(pConsts + 0x4b0), row2);
            _mm_storeu_ps((float*)(pConsts + 0x4c0), row3);
            *(uint32_t*)(pConsts + 0x4d0) = ((const uint8_t*)pBest->m_pos)[0xbc];
        } else {
            *(uint32_t*)(pConsts + 0x4d0) = 1;
            pBlock[0] = (uint64_t)g_1a39240;
        }
    }
}

// @func 0x00b03df0
// INFERRED: destroys the groups and collections (inside a level-memory scope).
void sub_0b03df0(Unk_BgGeometry* self)
{
    uint64_t levelMem[0x70 / 8];   // [V frame 0xb03df7]
    sub_0986f20(levelMem, self->m_58, "", 0, "");
    if (self->m_60 != NULL) {
        sub_0c6b090(self->m_60, 0, 0);
        self->m_60 = NULL;
    }
    if (self->m_10 != NULL) {
        sub_0b55d60(self->m_10);
        delete self->m_10;
        self->m_10 = NULL;
    }
    if (self->m_18 != NULL) {
        sub_0b54ec0(self->m_18);
        delete self->m_18;
        self->m_18 = NULL;
    }
    if (self->m_08 != NULL) {
        sub_0b55660(self->m_08);
        delete self->m_08;
        self->m_08 = NULL;
    }
    if (self->m_50 != NULL) {
        for (uint32_t i = 0; i < (uint32_t)self->m_48; ++i)
            sub_0b54100(&self->m_50[i]);
        if (self->m_50 != NULL)
            sub_0c81070(self->m_50);
        self->m_50 = NULL;
    }
    sub_0986fb0(levelMem);
}

// @func 0x00b03f00
void sub_0b03f00(Unk_BgGeometry* self)
{
    for (int64_t i = 0; i < self->m_48; ++i)
        sub_0b533c0(&self->m_50[i]);
}

// @func 0x00b03f50
// INFERRED: per-frame submit.  Without the g_181a770 +0x7ac switch the instance group draws
// itself (sub_0b55cd0); with it, every collection is submitted with a 0x40-byte block
// (allocation context 0x34) holding the post LUT of m_44 (or the default one) at +0x20.
void sub_0b03f50(Unk_BgGeometry* self, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                 int32_t a7, void* a8, void* a9)
{
    if (!g_181a770[0x7ac]) {
        if (self->m_10 != NULL)
            sub_0b55cd0(self->m_10, a1, a2, a3, a4, a5, a6, a7, a8, a9);
        return;
    }
    if (self->m_48 == 0)
        return;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    uint8_t* pBlock = (uint8_t*)sub_0c81270(0x40, &ctx, 0x10);
    memset(pBlock, 0, 0x40);
    void* pLut;
    uint8_t* pRec;
    if (self->m_44 != 0 && (pRec = (uint8_t*)sub_0b20310(g_1961b70, self->m_44)) != NULL)
        pLut = *(void**)(pRec + 0x10);
    else
        pLut = *(void**)((uint8_t*)g_1961b70 + 0x400);
    *(void**)(pBlock + 0x20) = pLut;
    for (int64_t i = 0; i < self->m_48; ++i)
        sub_0b534b0(&self->m_50[i], a1, a2, a3, a4, a5, a6, a7, a8, pBlock, a9);
}

// @func 0x00b04100
int32_t sub_0b04100(const Unk_BgGeometry* self)
{
    return self->m_10 != NULL ? self->m_10->m_08 : 0;
}

// @func 0x00b04110
void sub_0b04110(Unk_BgGeometry* self, Unk_NgenMeshPageTable* table, void* a2, void* a3)
{
    sub_0b55bc0(self->m_10, table, a2, a3);
}

// @func 0x00b04120
// INFERRED: clears the byte its second argument points to (first argument not read).
void sub_0b04120(void* p, uint8_t* pOut)
{
    *pOut = 0;
}

// Job-name record of CreateBackgroundJob (.bss 0x1820720).
Unk_JobNameRecord g_1820720;

// @func 0x00b04130 sym=_GLOBAL__sub_I_bg_geometry.cpp
// Static initialiser: registers the CreateBackgroundJob job under its name.
static struct Unk_Init1296 {
    Unk_Init1296() { sub_0002570(&g_1820720, "CreateBackgroundJob", CreateBackgroundJob); }
} s_init1296;
