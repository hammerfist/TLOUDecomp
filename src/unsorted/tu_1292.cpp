// TU 1292 (0xafa9a0..0xafae8a, 10 functions), source path unknown.
// Reconstruction by render-41.
//
// No source-path string (the job calls pass "" as file); it sits between
// ndlib/render/interface/texture-map.cpp (TU 1291) and the next interface TUs.
// db/curated/tu_modules.csv labels it ndlib/render/interface (neighbour interpolation, medium).
// It starts with the two per-TU ndlib helpers.
//
// Content: the foreground counterpart of bg-geometry.cpp (TU 1296).  The CreateForegroundJob
// job [N job name, registered by the static initialiser] builds the material and mesh groups
// of a geometry (geo-group.cpp code) inside a level-memory scope of its package; the other
// functions start the job, poll it, destroy the groups and look up a prototype by name.
// Callers: level.cpp (+0x188 object: sub_0afad40 / sub_0afad80, LoginResItem), AddMesh and
// fg-instance.cpp (sub_0afae20).  The object type is a placeholder; "Fg" is INFERRED from the
// job name.  The object is file-local: other TUs only hold pointers to it.
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, sub_0c6ad30, sub_0c6b090, sub_0c84a70
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"         // sub_0986f20 / sub_0986fb0, sub_0c6a740
#include "unk/render.h"           // geo groups, PrepareBinary, sub_0b3a610, sub_0b60b90, sub_0afae20
#include "../shared/corelib/job/job-system.h"   // sub_0c6b2f0

#include <stdint.h>

// File-local (merge: renamed from Unk_FgGeometry, which unk/render.h now uses for another
// record).  0x40 bytes [V: clear in sub_0afab80 reaches +0x38].  Offsets [V], roles from the uses.
struct Unk_T1292Geometry {
    Unk_GeometryDesc*     m_00;   // +0x00 source (PrepareBinary(&m_00); passed as material / mesh source)
    Unk_GeoMeshGroup*     m_08;   // +0x08 new(0x10), sub_0b55140
    Unk_GeoMaterialGroup* m_10;   // +0x10 new(0x28), sub_0b54a50
    Unk_GeoBuildArgs*     m_18;   // +0x18 build arguments (may be NULL)
    uint8_t*              m_20;   // +0x20 package (level-memory scope; +0x148 flag)
    const char*           m_28;   // +0x28 name
    uint8_t               m_30;   // +0x30 raw byte at package[0x148]
    uint8_t               pad_31[7];
    Unk_JobHandle*        m_38;   // +0x38 job counter
};

static void CreateForegroundJob(uint64_t pGeometry);
void sub_0afac50(Unk_T1292Geometry* self);

// @func 0x00afa9a0 sym=_ZL11sub_0afa9a0PcmPKcz
// @func 0x00afaa60 sym=_ZL11sub_0afaa60PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0afa9a0, sub_0afaa60)

// @func 0x00afab80
// INFERRED: initialiser (caller LoginResItem): clears +0x08..+0x30 and the job counter;
// m_00 is left as is.
void sub_0afab80(Unk_T1292Geometry* self)
{
    self->m_08 = NULL;
    self->m_10 = NULL;
    self->m_18 = NULL;
    self->m_20 = NULL;
    self->m_28 = NULL;
    self->m_30 = false;
    self->m_38 = NULL;
}

// @func 0x00afaba0
// Job entry point [N job name]: the argument is the Unk_T1292Geometry.
void CreateForegroundJob(uint64_t pGeometry)
{
    sub_0afac50((Unk_T1292Geometry*)pGeometry);
}

// @func 0x00afabb0
// INFERRED: starts CreateForegroundJob for this geometry (caller LoginResItem).  Unlike
// sub_0b030d0 in bg-geometry.cpp it never waits for the job here.
void sub_0afabb0(Unk_T1292Geometry* self, Unk_GeometryDesc* pSource, Unk_GeoBuildArgs* pArgs,
                 const char* name, uint8_t* pPackage)
{
    self->m_28 = name;
    self->m_00 = pSource;
    self->m_18 = pArgs;
    self->m_20 = pPackage;
    self->m_30 = pPackage[0x148];
    Unk_JobDesc desc;
    desc.field_00 = CreateForegroundJob;
    desc.field_08 = (uint64_t)self;
    for (int i = 0; i < 5; ++i)
        desc.field_10[i] = 0;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, &self->m_38, "", 0, "", 7, sub_0c6b2f0() > 6 ? 0xc0 : 0x3e);
}

// @func 0x00afac50
// Job body: builds the mesh and material groups inside a level-memory scope of the package,
// then runs the build-argument pass when there are arguments.
void sub_0afac50(Unk_T1292Geometry* self)
{
    uint64_t levelMem[0x70 / 8];   // scoped level allocator [V frame 0xafac57]
    sub_0986f20(levelMem, self->m_20, "", 0, "");

    Unk_GeoMeshGroup* pMeshes = (Unk_GeoMeshGroup*)operator new(0x10);
    sub_0b55140(pMeshes);
    self->m_08 = pMeshes;
    Unk_GeoMaterialGroup* pMaterials = (Unk_GeoMaterialGroup*)operator new(0x28);
    sub_0b54a50(pMaterials);
    self->m_10 = pMaterials;

    PrepareBinary(&self->m_00);

    // INFERRED: a two-byte object, not a byte array: the original gives it an 8-aligned slot.
    struct { uint8_t m_0, m_1; } flags;   // [V word at -0x88, both bytes 0]: last argument of the mesh build
    flags.m_0 = 0;
    flags.m_1 = 0;

    sub_0b54af0(self->m_10, sub_0b3a610(), false, (Unk_GeoMatSource*)self->m_00, self->m_28,
                self->m_30, self->m_18);
    sub_0b55150(self->m_08, sub_0b3a610(), (Unk_GeoMeshSource*)self->m_00, self->m_28, self->m_10,
                &flags);
    if (self->m_18 != NULL)
        sub_0afe130(self->m_18, self->m_10, 0);

    sub_0986fb0(levelMem);
}

// @func 0x00afad40
// INFERRED: true when the build job has finished (its counter is then released).
// Callers LoginStep / Login (level.cpp, declared there with a void* argument).
bool sub_0afad40(void* p)
{
    Unk_T1292Geometry* self = (Unk_T1292Geometry*)p;
    bool done = true;
    if (self->m_38 != NULL) {
        if (self->m_38->field_20 != 0) {
            done = false;
        } else {
            sub_0c6a740(self->m_38);
            self->m_38 = NULL;
        }
    }
    return done;
}

// @func 0x00afad80
// INFERRED: waits for the job, then destroys the groups (inside a level-memory scope).
// Caller sub_079bd80 (level.cpp, declared there with a void* argument).
void sub_0afad80(void* p)
{
    Unk_T1292Geometry* self = (Unk_T1292Geometry*)p;
    uint64_t levelMem[0x70 / 8];   // [V frame 0xafad85]
    sub_0986f20(levelMem, self->m_20, "", 0, "");
    if (self->m_38 != NULL) {
        sub_0c6b090(self->m_38, 0, 0);
        self->m_38 = NULL;
    }
    if (self->m_10 != NULL) {
        sub_0b54ec0(self->m_10);
        delete self->m_10;
        self->m_10 = NULL;
    }
    if (self->m_08 != NULL) {
        sub_0b55660(self->m_08);
        delete self->m_08;
        self->m_08 = NULL;
    }
    sub_0986fb0(levelMem);
}

// @func 0x00afae20
// Prototype lookup by name (callers AddMesh, sub_0afb220): the geometry's section-B entry, or
// NULL with a message on channel 6 when the mesh group is gone.  Declared in unk/render.h
// returning sub_0b60b90's Unk_GeoDescGeom* (same type, so the lookup is a tail call).
Unk_GeoDescGeom* sub_0afae20(void* pMeshData, const char* prototypeName)
{
    Unk_T1292Geometry* self = (Unk_T1292Geometry*)pMeshData;
    if (self->m_08 != NULL)
        return sub_0b60b90(self->m_00, prototypeName);
    MsgSetThreadChannel(6);
    sub_0c84a70("Prototype '%s' does not exist, it was probably logged out already.",
                prototypeName != NULL ? prototypeName : "<unknown-name>");
    return NULL;
}

// Job-name record of CreateForegroundJob (.bss 0x181e648).
Unk_JobNameRecord g_181e648;

// @func 0x00afae70 sym=_GLOBAL__sub_I_tu_1292.cpp
// Static initialiser (init_array slot 0x1555450): registers the CreateForegroundJob job.
static struct Unk_Init1292 {
    Unk_Init1292() { sub_0002570(&g_181e648, "CreateForegroundJob", CreateForegroundJob); }
} s_init1292;
