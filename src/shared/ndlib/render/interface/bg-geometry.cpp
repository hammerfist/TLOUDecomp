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
// Not reconstructed (claims released): sub_0b033b0 CreateCollections [N] (911 bytes: array new
// with an inlined constructor loop, alloca'd per-prototype counters and per-collection arrays)
// and sub_0b03860 (1422 bytes).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"           // RECON_ASSERT / RECON_ASSERTF
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, sub_0c6ad30, sub_0c6b090, sub_0b3a610
#include "unk/corelib-memory.h"   // sub_0c81070, sub_0c81270
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"         // sub_0986f20 / sub_0986fb0, sub_0c6a740
#include "unk/level.h"            // g_181a770
#include "unk/render.h"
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
