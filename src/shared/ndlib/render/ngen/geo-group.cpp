// shared/src/ndlib/render/ngen/geo-group.cpp (TU 1320, 0xb54870..0xb55dfa, 21 functions).
// Reconstruction by o55-rnd-8.  Path from the assert strings (unique-cpp-path-string); the
// GetBoundMaterial assert names the inline header '.\ndlib/render/ngen/geo-group.h'.
//
// Three containers of a geometry (types in unk/render.h, geo-group section):
//  * Unk_GeoMaterialGroup: material instances (0x20) and materials (0x70).  sub_0b54af0 builds
//    them, resolves texture ids and compiles every material in a job array
//    (CompileMaterialJob, registered by the static initialiser 0xb55de0).
//  * Unk_GeoMeshGroup: 0x270-byte meshes bound to a material each; a material carrying a
//    "MotionBlur" parameter with value "High-Instanced" or "High" sets a flag passed to every
//    mesh (only when g_181a770 byte +0x47c is set).
//  * Unk_GeoMeshInstGroup: pointers to 0x1f0-byte mesh objects (mesh.cpp).
// A geometry named "menu" gets no meshes / mesh instances.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, sub_0c6ad30, sub_0c6b090, sub_0b3a610
#include "unk/corelib-memory.h"   // operator new[] overloads, sub_0c81090
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"         // g_1754d68, sub_0a577b0, g_1820740, sub_0986f20 / sub_0986fb0
#include "unk/level.h"            // g_181a770
#include "unk/render.h"
#include "../../../corelib/job/job-system.h"   // sub_0c6b2f0

#define GEO_GROUP_FILE   "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/geo-group.cpp"
#define GEO_GROUP_H_FILE ".\\ndlib/render/ngen/geo-group.h"

// @func 0x00b54870 sym=_ZL11sub_0b54870PcmPKcz
// @func 0x00b54930 sym=_ZL11sub_0b54930PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b54870, sub_0b54930)

static_assert(sizeof(Unk_NgenMaterial) == 0x70, "material");
static_assert(sizeof(Unk_NgenMesh270) == 0x270, "mesh");
static_assert(sizeof(Unk_NgenMesh) == 0x1f0, "mesh object");
static_assert(sizeof(Unk_GeoMatSrc) == 0x48, "material record");
static_assert(sizeof(Unk_GeoMeshSrcRec) == 0x88, "mesh record");

// Parameter block of one CompileMaterialJob, 0x38 bytes on the stack of sub_0b54af0 [V].
struct Unk_CompileMaterialParams
{
    Unk_NgenMatInst*   m_00;
    Unk_NgenMaterial*  m_08;
    uint8_t            m_10;    // Forward the package byte to both material builders.
    Unk_GeoMatSrc*     m_18;
    Unk_GeoMatSource*  m_20;
    Unk_GeoBuildArgs*  m_28;
    Unk_Package*       m_30;
};

// Job-name record of CompileMaterialJob (.bss 0x1a512f0).
Unk_JobNameRecord g_1a512f0;

// Inline from geo-group.h (assert text).
static inline Unk_NgenMaterial* GetBoundMaterial(Unk_GeoMaterialGroup* mats, int64_t iMaterial)
{
    RECON_ASSERT(iMaterial < mats->m_00, "iMaterial < m_numMaterialInstances", GEO_GROUP_H_FILE,
                 "GetBoundMaterial", 0x33);
    return &mats->m_10[iMaterial];
}

// Inline from geo-group.h: string-table entry or the out-of-range marker.
static inline const char* GeoStringTableGet(const Unk_NgenStringTable* table, uint16_t index)
{
    return index < table->m_00 ? table->m_08[index] : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
}

// @func 0x00b54a50
void sub_0b54a50(Unk_GeoMaterialGroup* g)
{
    g->m_00 = 0;
    g->m_08 = NULL;
    g->m_10 = NULL;
}

// @func 0x00b54a60
// Job entry: builds one material instance and its material under the package's scope.
static void CompileMaterialJob(uint64_t arg)
{
    Unk_CompileMaterialParams* p = (Unk_CompileMaterialParams*)arg;
    uint64_t scope[0x78 / 8];   // allocator-levelmem.cpp scope object (0x78 bytes)
    sub_0986f20(scope, p->m_30, "", 0, "");
    sub_0b68fb0(p->m_00, 0, p->m_10, p->m_18, p->m_20, p->m_28);
    sub_0b6b770(p->m_08, sub_0b3a610(), 0, p->m_00, p->m_10, p->m_28, p->m_18);
    sub_0986fb0(scope);
}

// @func 0x00b54af0
// Builds the material group from src: allocates the instances and materials, resolves texture
// ids, then compiles every material that has a record (+0x18) in one job array and waits.
// The second argument is not read.
void sub_0b54af0(Unk_GeoMaterialGroup* g, void* unused, bool flag, Unk_GeoMatSource* src, const char* pkgName,
                 uint8_t jobFlag, Unk_GeoBuildArgs* args)
{
    (void)unused;
    g->m_00 = src->m_48;
    g->m_20 = flag;
    if (g->m_00 == 0)
        return;

    g->m_08 = new Unk_NgenMatInst[g->m_00];
    g->m_10 = new Unk_NgenMaterial[g->m_00];

    for (uint32_t i = 0; i < (uint32_t)g->m_00; i++) {
        Unk_GeoMatSrc* rec = &src->m_50[(int32_t)i];
        for (uint32_t j = 0; j < rec->m_38; j++) {
            Unk_GeoTexSlot* slot = &rec->m_28[j];
            uint32_t id = 0;
            if (slot->m_18 != -1) {
                id = src->m_40[slot->m_18].m_08;
                FindTextureById(g_1820740, id, 0);   // result not used
            }
            slot->m_20 = id;
        }
    }

    (void)__builtin_ia32_rdtsc();   // timing; value discarded
    Unk_CompileMaterialParams params[g->m_00];
    Unk_JobDesc descs[g->m_00];
    Unk_Package* pkg = sub_0a577b0(&g_1754d68, pkgName);

    int32_t numJobs = 0;
    for (uint32_t i = 0; i < (uint32_t)g->m_00; i++) {
        Unk_GeoMatSrc* rec = &src->m_50[(int32_t)i];
        if (rec->m_18 == NULL)
            continue;
        Unk_CompileMaterialParams* p = &params[numJobs];
        p->m_00 = &g->m_08[i];
        p->m_08 = &g->m_10[i];
        p->m_10 = jobFlag;
        p->m_18 = rec;
        p->m_20 = src;
        p->m_28 = args;
        p->m_30 = pkg;
        Unk_JobDesc* d = &descs[numJobs];
        d->field_00 = CompileMaterialJob;
        d->field_08 = (uint64_t)p;
        for (int k = 0; k < 5; k++)
            d->field_10[k] = 0;
        d->field_38 = 0;
        d->field_38 = (d->field_38 & 0xf) | 0x20;   // bitfield store as compiled
        numJobs++;
    }

    if (numJobs > 0) {
        Unk_JobHandle* h;
        sub_0c6ad30(descs, numJobs, &h, "", 0, "", 6, sub_0c6b2f0() < 7 ? 0x3e : 0xc0);
        sub_0c6b090(h, 0, 0);
    }
    g->m_18 = args->m_28;
}

// @func 0x00b54e70
void sub_0b54e70(Unk_GeoMaterialGroup* g)
{
    for (int32_t i = 0; i < g->m_00; i++)
        sub_0b6bfb0(&g->m_10[i]);
}

// @func 0x00b54ec0
// Tears the group down: passes the materials through eight temporary constant-buffer sets
// (scoped temp allocation), then releases the materials and, when m_20, the instances.
void sub_0b54ec0(Unk_GeoMaterialGroup* g)
{
    ScopedTempAllocator scope("", 0, "");
    Unk_NgenCbSet* cb = new (16u) Unk_NgenCbSet[8];
    for (int k = 0; k < 8; k++)
        sub_0b65840(&cb[k]);
    for (int32_t i = 0; i < g->m_00; i++)
        sub_0b6c070(&g->m_10[i], cb);
    for (int32_t i = 0; i < g->m_00; i++)
        sub_0b6bfb0(&g->m_10[i]);
    sub_0b65a70(&g_1a75690, cb);
    for (int k = 0; k < 8; k++)
        sub_0b65a10(&cb[k]);

    if (g->m_10) {
        for (uint32_t i = 0; i < (uint32_t)g->m_00; i++)
            sub_0b6bdf0(&g->m_10[i]);
        delete[] g->m_10;
        g->m_10 = NULL;
    }
    if (g->m_08) {
        for (uint32_t i = 0; i < (uint32_t)g->m_00; i++)
            sub_0b69220(&g->m_08[i], g->m_20);
        if (g->m_20)
            delete[] g->m_08;
        g->m_08 = NULL;
    }
}

// @func 0x00b55140
void sub_0b55140(Unk_GeoMeshGroup* g)
{
    g->m_00 = 0;
    g->m_08 = NULL;
}

// @func 0x00b55150
// Builds one mesh per source record; records with a negative material index are skipped.
void sub_0b55150(Unk_GeoMeshGroup* g, void* a1, Unk_GeoMeshSource* src, const char* name,
                 Unk_GeoMaterialGroup* mats, void* a5)
{
    g->m_00 = src->m_08;
    Unk_NgenMesh270* meshes = NULL;
    if (Unk_NgenStrEq(name, "menu"))
        g->m_00 = 0;
    else if (g->m_00 > 0)
        meshes = new Unk_NgenMesh270[g->m_00];
    g->m_08 = meshes;

    bool motionBlur = false;
    if (g_181a770[0x47c]) {
        for (int64_t i = 0; i < g->m_00; i++) {
            int32_t iMaterial = src->m_10[i].m_50;
            if (iMaterial < 0)
                continue;
            Unk_NgenMaterial* mat = GetBoundMaterial(mats, iMaterial);
            uint32_t n = mat->m_00;
            if (n == 0 || mat->m_08 == NULL)
                continue;
            const Unk_NgenStringTable* table = mats->m_18;
            for (uint32_t j = 0; j < n; j++) {
                Unk_NgenMatParam* param = mat->m_08[(int32_t)j];
                if (param == NULL)
                    continue;
                Unk_NgenStrPair pair = *param->m_20->m_98;
                const char* key   = GeoStringTableGet(table, pair.m_00);
                const char* value = GeoStringTableGet(table, pair.m_02);
                if ((Unk_NgenStrEq(key, "MotionBlur") && Unk_NgenStrEq(value, "High-Instanced")) ||
                    (Unk_NgenStrEq(key, "MotionBlur") && Unk_NgenStrEq(value, "High"))) {
                    motionBlur = true;
                    break;
                }
            }
        }
    }

    int64_t offset = 0;
    for (int64_t i = 0; i < g->m_00; i++) {
        Unk_GeoMeshSrcRec* rec = &src->m_10[i];
        if (rec->m_50 < 0)
            continue;
        Unk_NgenMesh270* mesh = &g->m_08[i];
        Unk_NgenMaterial* mat = GetBoundMaterial(mats, rec->m_50);
        sub_0b6fe30(mesh, a1, rec, mat, mats->m_18, a5, motionBlur, offset);
        offset += g->m_08[i].m_04;
    }
}

// @func 0x00b55660
void sub_0b55660(Unk_GeoMeshGroup* g)
{
    if (g->m_08) {
        for (uint32_t i = 0; i < (uint32_t)g->m_00; i++)
            sub_0b71230(&g->m_08[i]);
        delete[] g->m_08;
        g->m_08 = NULL;
    }
}

// @func 0x00b556c0
void sub_0b556c0(Unk_GeoMeshInstGroup* g)
{
    g->m_08 = 0;
    g->m_10 = NULL;
}

// @func 0x00b556d0
// Creates one mesh object per source record that names a geometry (NULL otherwise); records
// with parameters get a copy of g_1a79d60 with their values stored by slot (+0x2a0).
void sub_0b556d0(Unk_GeoMeshInstGroup* g, void* pDevice, Unk_GeoInstSource* src, const char* name,
                 Unk_GeoKeyedPtr* a4, void* a5, void* a6)
{
    g->m_00 = a5;
    g->m_08 = src->m_28;
    if (Unk_NgenStrEq(name, "menu")) {
        g->m_08 = 0;
        return;
    }
    if (g->m_08 <= 0)
        return;

    g->m_10 = new Unk_NgenMesh*[g->m_08];
    for (int64_t i = 0; i < g->m_08; i++) {
        Unk_GeoInstRec* rec = src->m_30[i];
        if (rec->m_10 < 0) {
            g->m_10[i] = NULL;
            continue;
        }
        void* pGeo = src->m_20[rec->m_10];
        g->m_10[i] = new Unk_NgenMesh;
        sub_0b76570(g->m_10[i], pDevice, name, pGeo, rec, src, a4->m_08, a5, a6, NULL, -1, 1, 0);
        if (rec->m_28 != 0) {
            Unk_NgenMeshBlock330* block = (Unk_NgenMeshBlock330*)sub_0c81090(sizeof(Unk_NgenMeshBlock330), 16);
            *block = g_1a79d60;
            for (uint64_t k = 0; k < rec->m_28; k++)
                block->m_2a0[rec->m_50[k].m_00] = rec->m_50[k].m_10;
            g->m_10[i]->m_118 = block;
        }
    }
}

// @func 0x00b55940
// Reallocates the pointer array for count entries, keeping the first m_08 and clearing the
// rest.  m_08 itself is not updated.
void sub_0b55940(Unk_GeoMeshInstGroup* g, int32_t count)
{
    Unk_NgenMesh** old = g->m_10;
    g->m_10 = new Unk_NgenMesh*[count];
    // Q14: Compare the low 32 bits of the array index against the entry count.
    for (int64_t i = 0; int32_t(i) < count; i++) {
        if (i < g->m_08)
            g->m_10[i] = old[i];
        else
            g->m_10[i] = NULL;
    }
    delete[] old;
}

// @func 0x00b559f0
// Initialises the next preallocated mesh object (no geometry name: "<unknown>") and returns it.
Unk_NgenMesh* sub_0b559f0(Unk_GeoMeshInstGroup* g, void* pDevice, void* pGeo, Unk_GeoInstRec* rec,
                          Unk_GeoInstSource* src, Unk_GeoKeyedPtr* a5, void* a6)
{
    sub_0b76570(g->m_10[g->m_08], pDevice, "<unknown>", pGeo, rec, src, a5->m_08, g->m_00, a6, NULL,
                -1, 0, 0);
    return g->m_10[g->m_08++];
}

// @func 0x00b55a80
void sub_0b55a80(Unk_GeoMeshInstGroup* g, uint32_t start, uint32_t end)
{
    for (uint32_t i = start; i < end; i++) {
        if (g->m_10[i])
            sub_0b77b80(g->m_10[i]);
    }
}

// @func 0x00b55ad0
void UpdateRootTransform(Unk_GeoMeshInstGroup* g, const void* xform, uint32_t start, uint32_t end)
{
    RECON_ASSERT(end <= (uint32_t)g->m_08, "iStart >= 0 && iEnd <= m_numMeshInstances", GEO_GROUP_FILE,
                 "UpdateRootTransform", 0x23e);
    for (uint32_t i = start; i < end; i++) {
        if (g->m_10[i])
            sub_0b77c40(g->m_10[i], xform);
    }
}

// @func 0x00b55b60
void sub_0b55b60(Unk_GeoMeshInstGroup* g, uint32_t start, uint32_t end)
{
    for (uint32_t i = start; i < end; i++) {
        Unk_NgenMesh* m = g->m_10[i];
        if (m && m->m_e8 && m->m_e8->m_50 > 0)
            sub_0b77d60(m);
    }
}

// @func 0x00b55bc0
// Appends every mesh object to the page table and hands it a2/a3.
void sub_0b55bc0(Unk_GeoMeshInstGroup* g, Unk_NgenMeshPageTable* table, void* a2, void* a3)
{
    for (uint32_t i = 0; i < (uint32_t)g->m_08; i++) {
        if (g->m_10[i] == NULL)
            continue;
        // page-table.h Allocate, inlined.
        const uint64_t currPage = table->m_count >> 11;
        RECON_ASSERT(currPage < 16, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate",
                     0x2d);
        if (!table->m_pages[currPage]) {
            Unk_AllocContext ctx;
            ctx.field_00 = table->m_allocCtx;
            table->m_pages[currPage] = (Unk_NgenMesh**)operator new[](0x4000, &ctx, 0x10);
            table->m_pageCount[currPage] = 0;
        }
        table->m_count++;
        Unk_NgenMesh** slot = &table->m_pages[currPage][table->m_pageCount[currPage]++];
        if (slot)   // placement-new NULL test as compiled
            *slot = g->m_10[i];
        sub_0b776c0(g->m_10[i], a2, a3);
    }
}

// @func 0x00b55cd0
void sub_0b55cd0(Unk_GeoMeshInstGroup* g, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                 int32_t a7, void* a8, void* a9)
{
    for (uint32_t i = 0; i < (uint32_t)g->m_08; i++) {
        if (g->m_10[i])
            sub_0b79a20(g->m_10[i], a1, a2, a3, a4, a5, a6, a7, a8, a9);
    }
}

// @func 0x00b55d60
void sub_0b55d60(Unk_GeoMeshInstGroup* g)
{
    if (g->m_10) {
        for (uint32_t i = 0; i < (uint32_t)g->m_08; i++) {
            if (g->m_10[i]) {
                sub_0b76f10(g->m_10[i]);
                delete g->m_10[i];
                g->m_10[i] = NULL;
            }
        }
        delete[] g->m_10;
        g->m_10 = NULL;
    }
}

// @func 0x00b55de0
// Static initialiser: registers CompileMaterialJob under its name.
void sub_0b55de0(void)
{
    sub_0002570(&g_1a512f0, "CompileMaterialJob", CompileMaterialJob);
}
