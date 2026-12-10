// ingame-shaders.cpp
// Original path: shared/src/ndlib/render/ingame-shaders.cpp (TU 1233)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   ingame-shaders.cpp' in the asserts.
// Address range 0x0a98370 - 0x0a9a9d5, 26 functions; 25 reconstructed here.
// Reconstructed by render-1.
//
// The in-game shader library (one instance, g_178c798): four groups of shaders (vertex, pixel,
// geometry, compute), each a count, an array of 0x30-byte entries (name, name id) and a table
// of 8-byte shader slots; the vertex group has a second table of vertex-shader signatures.
// The loaders read '<root>/shaders/bytecode/<name><.vxo|.pxo|.cxo|.gxo>' for every entry,
// one job (LoadShaderBinary) per shader, and wait for all of them.
//
// Not reconstructed (released): sub_0a985e0 (2735 bytes), which reads
// '%s/shaders/src/files.json' (json-dom.cpp) to fill the entries and sets g_178c810.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"     // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/startup.h"    // g_1524a70, Unk_JobDesc, Unk_JobHandle, sub_0b3a610, sub_0c6b090
#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/job.h"        // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"   // Unk_FileData, sub_0c1ed20, sub_0c1ecf0, sub_037d320
#include "unk/corelib-memory.h"   // sub_0c81070
#include "unk/render.h"
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6aa30, sub_0c6abd0, sub_0c6ab40

#define IGS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ingame-shaders.cpp"

// File-local layouts: other TUs only pass g_178c798 to the functions below.
struct Igs_Entry                 // 0x30 bytes [V 0xa99e10: index * 0x30]
{
    uint8_t     pad_00[0x10];
    const char* m_name;          // +0x10 [V 0xa99e18]
    uint32_t    m_nameId;        // +0x18 [V 0xa9a3e0]
    uint8_t     pad_1c[0x14];
};

struct Igs_Group                 // 0x18 bytes (pixel, geometry, compute)
{
    uint32_t   m_count;          // +0x00
    uint8_t    pad_04[4];
    Igs_Entry* m_entries;        // +0x08
    void**     m_shaders;        // +0x10 one slot per entry
};

struct Igs_ShaderLib             // g_178c798
{
    uint8_t    pad_00[0x10];     // UNRESOLVED: not touched in this file's reconstructed functions
    uint32_t   m_vsCount;        // +0x10 [V]
    uint8_t    pad_14[4];
    Igs_Entry* m_vsEntries;      // +0x18 [V]
    void**     m_vsShaders;      // +0x20 [V]
    void**     m_vsSignatures;   // +0x28 [V]
    Igs_Group  m_ps;             // +0x30 [V 'GetPsShaderByName']
    Igs_Group  m_gs;             // +0x48 [V 'GetGsShaderByName']
    Igs_Group  m_cs;             // +0x60 [V 'GetCsShaderByName']
};

static_assert(sizeof(Igs_Entry) == 0x30, "Igs_Entry");
static_assert(offsetof(Igs_ShaderLib, m_ps) == 0x30, "m_ps");
static_assert(offsetof(Igs_ShaderLib, m_cs) == 0x60, "m_cs");
static_assert(sizeof(Igs_ShaderLib) == 0x78, "Igs_ShaderLib");

// Shader types of a load job [V 0xa99268 jump table; suffixes at 0x14ef090].
enum
{
    kIgsVertex   = 0,   // '.vxo'
    kIgsPixel    = 1,   // '.pxo'
    kIgsCompute  = 2,   // '.cxo'
    kIgsGeometry = 3,   // '.gxo'
};

// One load job's argument, 0x48 bytes [V 0xa9959c..0xa99606].
struct Igs_LoadJob
{
    int32_t        m_type;       // +0x00
    uint8_t        pad_04[4];
    Unk_GfxDevice* m_device;     // +0x08
    Igs_Entry*     m_entry;      // +0x10
    const char*    m_root;       // +0x18
    Unk_FileData*  m_file;       // +0x20
    char*          m_path;       // +0x28 0x400 bytes
    Unk_SpinLock*  m_lock;       // +0x30 shared by the batch
    void**         m_shader;     // +0x38
    void**         m_signature;  // +0x40 vertex shaders only; left unset for the others
};

static const char* const kIgsSuffix[4] = { ".vxo", ".pxo", ".cxo", ".gxo" };   // 0x14ef090

static bool g_178c810;   // set by sub_0a985e0 (not reconstructed) [V 0xa9864b]
static Unk_JobNameRecord g_178c818;

static inline Igs_ShaderLib* Igs(void* p)
{
    return (Igs_ShaderLib*)p;
}

// The data root of the game interface object (two paths at +0x1dd8 / +0x21d8, mode at +0x2e38).
static inline const uint8_t* Igs_Iface()
{
    return (const uint8_t*)g_1524a70.field_00;
}

static inline uint32_t Igs_IfaceMode()
{
    return *(const uint32_t*)(Igs_Iface() + 0x2e38);
}

// INFERRED inline string equality (a byte loop in the original) [V 0xa99e40].
static inline bool Igs_StrEqual(const char* a, const char* b)
{
    while (*a && *b && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

// INFERRED: the path buffer is a fixed string assigned from a formatted temporary (strncpy of
// 0x3ff bytes and a terminator, skipped on self-assignment) [V 0xa9910c].
static inline void Igs_FormatPath(char* pPath, const char* root, const char* name, const char* suffix)
{
    char tmp[0x400];
    sub_037d320(tmp, "%s/shaders/bytecode/%s%s", root, name, suffix);
    if (tmp != pPath) {
        strncpy(pPath, tmp, 0x3ff);
        pPath[0x3ff] = 0;
    }
}


// @func 0x00a98370 sym=_ZL11sub_0a98370PcmPKcz
// @func 0x00a98430 sym=_ZL11sub_0a98430PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a98370, sub_0a98430)

// @func 0x00a98550
// Load every shader of g_178c798 with the current device.
void sub_0a98550(void)
{
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    sub_0a99400(g_178c798, pDevice);
    sub_0a99680(g_178c798, pDevice);
    sub_0a99b60(g_178c798, pDevice);
    sub_0a998f0(g_178c798, pDevice);
}

// @func 0x00a985a0
void sub_0a985a0(void* pLib, Unk_GfxDevice* pDevice)
{
    sub_0a99400(pLib, pDevice);
    sub_0a99680(pLib, pDevice);
    sub_0a99b60(pLib, pDevice);
    sub_0a998f0(pLib, pDevice);
}

// @func 0x00a99090
// Job: read one shader's bytecode file and create the shader in its slot (releasing the old one).
void LoadShaderBinary(uint64_t arg)
{
    Igs_LoadJob* job = (Igs_LoadJob*)arg;
    ScopedTempAllocator tempAlloc("", 0, "");
    const char* suffix = NULL;
    if ((uint64_t)(int64_t)job->m_type <= 3)
        suffix = kIgsSuffix[job->m_type];
    const char* name = job->m_entry->m_name;
    Igs_FormatPath(job->m_path, job->m_root, name, suffix);
    bool loaded = sub_0c1ed20(job->m_file, job->m_path);
    if (!loaded && Igs_IfaceMode() <= 1 && !g_178c810) {
        Igs_FormatPath(job->m_path, (const char*)(Igs_Iface() + 0x21d8), name, suffix);
        loaded = sub_0c1ed20(job->m_file, job->m_path);
    }
    RECON_ASSERTF(loaded, "bLoaded", IGS_FILE, "LoadFile", 0xb8, "Could not load shader '%s' bytecode at %s!", name,
                  job->m_path);

    Unk_SpinLockAcquire(&job->m_lock->m_word);
    switch ((uint32_t)job->m_type) {
    case kIgsVertex: {
        sub_0b2a9b0(job->m_shader);
        sub_0b2d880(job->m_signature);
        const uint32_t memType = 0xf;
        sub_0b3d9e0(job->m_device, &memType, job->m_shader, job->m_file->m_00, job->m_file->m_08, job->m_path);
        sub_0b2d850(job->m_signature, job->m_file->m_00, job->m_file->m_08);
        break;
    }
    case kIgsPixel: {
        sub_0b2aee0(job->m_shader);
        const uint32_t memType = 0xf;
        sub_0b3d9b0(job->m_device, &memType, job->m_shader, job->m_file->m_00, job->m_file->m_08, job->m_path);
        break;
    }
    case kIgsCompute: {
        sub_0b2b630(job->m_shader);
        const uint32_t memType = 0xf;
        sub_0b3da10(job->m_device, &memType, job->m_shader, job->m_file->m_00, job->m_file->m_08, job->m_path);
        break;
    }
    case kIgsGeometry: {
        sub_0b2b220(job->m_shader);
        const uint32_t memType = 0xf;
        sub_0b3da40(job->m_device, &memType, job->m_shader, job->m_file->m_00, job->m_file->m_08, job->m_path);
        break;
    }
    default:
        RECON_ASSERTF(false, NULL, IGS_FILE, "LoadShaderBinary", 0x118, "Unknown shader type %d!", job->m_type);
        break;
    }
    Unk_SpinLockRelease(&job->m_lock->m_word);
    sub_0c1ecf0(job->m_file);
}

// The batch loader shared by the four groups (inlined four times in the original; the
// signature table is passed only for vertex shaders) [V 0xa99400, 0xa99680, 0xa998f0, 0xa99b60].
static inline __attribute__((always_inline)) void
Igs_LoadGroup(int32_t type, uint32_t count, Igs_Entry* entries, void** shaders, void** signatures,
              Unk_GfxDevice* pDevice, const uint32_t* pCount)
{
    const char* root = (const char*)(Igs_Iface() + 0x1dd8);
    if (!g_178c810)
        root = (const char*)(Igs_Iface() + 0x21d8);
    if (Igs_IfaceMode() >= 2)
        root = (const char*)(Igs_Iface() + 0x21d8);
    Unk_FileData files[count];
    if (count)
        memset(files, 0, sizeof(Unk_FileData) * count);
    char paths[*pCount][0x400];
    for (uint32_t i = 0; i < *pCount; ++i)
        paths[i][0] = 0;
    Unk_SpinLock lock;
    __sync_lock_test_and_set(&lock.m_word, (int64_t)0);
    lock.field_10 = 0;
    Unk_JobHandle* pCounter = sub_0c6a5e0("", 0, "", *pCount);
    Unk_JobArray* pArray = sub_0c6aa30(*pCount, 3, 0x3f);
    Igs_LoadJob jobs[*pCount];
    for (uint32_t i = 0; i < *pCount; ++i) {
        Igs_LoadJob* job = &jobs[i];
        job->m_device = pDevice;
        job->m_type = type;
        job->m_entry = &entries[i];
        job->m_root = root;
        job->m_file = &files[i];
        job->m_path = paths[i];
        job->m_lock = &lock;
        job->m_shader = &shaders[i];
        if (signatures)
            job->m_signature = &signatures[i];
        Unk_JobDesc desc;
        desc.field_00 = LoadShaderBinary;
        desc.field_08 = (uint64_t)job;
        memset(desc.field_10, 0, 0x40);   // INFERRED: 0x40 bytes cleared from +0x10 [V 0xa99620]
        desc.field_10[0] = (uint64_t)pCounter;
        sub_0c6abd0(pArray, &desc, 1);
    }
    sub_0c6ab40(pArray);
    sub_0c6b090(pCounter, 0, 0);
}

// @func 0x00a99400
void sub_0a99400(void* pLib, Unk_GfxDevice* pDevice)
{
    Igs_ShaderLib* lib = Igs(pLib);
    Igs_LoadGroup(kIgsVertex, lib->m_vsCount, lib->m_vsEntries, lib->m_vsShaders, lib->m_vsSignatures, pDevice,
                  &lib->m_vsCount);
}

// @func 0x00a99680
void sub_0a99680(void* pLib, Unk_GfxDevice* pDevice)
{
    Igs_ShaderLib* lib = Igs(pLib);
    Igs_LoadGroup(kIgsPixel, lib->m_ps.m_count, lib->m_ps.m_entries, lib->m_ps.m_shaders, NULL, pDevice,
                  &lib->m_ps.m_count);
}

// @func 0x00a998f0
void sub_0a998f0(void* pLib, Unk_GfxDevice* pDevice)
{
    Igs_ShaderLib* lib = Igs(pLib);
    Igs_LoadGroup(kIgsCompute, lib->m_cs.m_count, lib->m_cs.m_entries, lib->m_cs.m_shaders, NULL, pDevice,
                  &lib->m_cs.m_count);
}

// @func 0x00a99b60
void sub_0a99b60(void* pLib, Unk_GfxDevice* pDevice)
{
    Igs_ShaderLib* lib = Igs(pLib);
    Igs_LoadGroup(kIgsGeometry, lib->m_gs.m_count, lib->m_gs.m_entries, lib->m_gs.m_shaders, NULL, pDevice,
                  &lib->m_gs.m_count);
}

// Look-up by name: the slot of the first entry with that name in `table`; asserts when none.
static inline __attribute__((always_inline)) void**
Igs_FindByName(uint32_t count, const Igs_Entry* entries, void** table, const char* name, const char* func,
               uint32_t line, const char* message)
{
    if (!name)
        return NULL;
    for (uint64_t i = 0; i < count; ++i)
        if (Igs_StrEqual(entries[i].m_name, name))
            return &table[i];
    RECON_ASSERTF(false, NULL, IGS_FILE, func, line, message, name);
    return NULL;
}

// Look-up by name id.  Original behaviour kept: the message gets "" instead of the id.
static inline __attribute__((always_inline)) void**
Igs_FindByNameId(uint32_t count, const Igs_Entry* entries, void** table, uint32_t nameId, const char* func,
                 uint32_t line, const char* message)
{
    if (!nameId)
        return NULL;
    for (uint64_t i = 0; i < count; ++i)
        if (entries[i].m_nameId == nameId)
            return &table[i];
    RECON_ASSERTF(false, NULL, IGS_FILE, func, line, message, "");
    return NULL;
}

// @func 0x00a99dd0
void** sub_0a99dd0(void* pLib, const char* name)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByName(lib->m_vsCount, lib->m_vsEntries, lib->m_vsShaders, name, "GetVsShaderByName", 0x1b8,
                          "No VS shader with name '%s'");
}

// @func 0x00a99f00
Unk_VsSignature* sub_0a99f00(void* pLib, const char* name)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return (Unk_VsSignature*)Igs_FindByName(lib->m_vsCount, lib->m_vsEntries, lib->m_vsSignatures, name,
                                            "GetVsSignatureByName", 0x1c6, "No VS shader with name '%s'");
}

// @func 0x00a9a030
void** sub_0a9a030(void* pLib, const char* name)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByName(lib->m_ps.m_count, lib->m_ps.m_entries, lib->m_ps.m_shaders, name, "GetPsShaderByName",
                          0x1d5, "No PS shader with name '%s'");
}

// @func 0x00a9a160
void** sub_0a9a160(void* pLib, const char* name)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByName(lib->m_gs.m_count, lib->m_gs.m_entries, lib->m_gs.m_shaders, name, "GetGsShaderByName",
                          0x1e3, "No GS shader with name '%s'");
}

// @func 0x00a9a290
void** sub_0a9a290(void* pLib, const char* name)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByName(lib->m_cs.m_count, lib->m_cs.m_entries, lib->m_cs.m_shaders, name, "GetCsShaderByName",
                          0x1f1, "No CS shader with name '%s'");
}

// @func 0x00a9a3c0
void** sub_0a9a3c0(void* pLib, uint32_t nameId)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByNameId(lib->m_vsCount, lib->m_vsEntries, lib->m_vsShaders, nameId, "GetVsShaderByNameId",
                            0x201, "No VS shader with name '%s'");
}

// @func 0x00a9a470
void** sub_0a9a470(void* pLib, uint32_t nameId)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByNameId(lib->m_vsCount, lib->m_vsEntries, lib->m_vsSignatures, nameId,
                            "GetVsSignatureByNameId", 0x211, "No VS shader with name '%s'");
}

// @func 0x00a9a520
void** sub_0a9a520(void* pLib, uint32_t nameId)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByNameId(lib->m_ps.m_count, lib->m_ps.m_entries, lib->m_ps.m_shaders, nameId,
                            "GetPsShaderByNameId", 0x222, "No PS shader with name '%s'");
}

// @func 0x00a9a5d0
void** sub_0a9a5d0(void* pLib, uint32_t nameId)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByNameId(lib->m_gs.m_count, lib->m_gs.m_entries, lib->m_gs.m_shaders, nameId,
                            "GetGsShaderByNameId", 0x232, "No GS shader with name '%s'");
}

// @func 0x00a9a680
void** sub_0a9a680(void* pLib, uint32_t nameId)
{
    Igs_ShaderLib* lib = Igs(pLib);
    return Igs_FindByNameId(lib->m_cs.m_count, lib->m_cs.m_entries, lib->m_cs.m_shaders, nameId,
                            "GetCsShaderByNameId", 0x242, "No CS shader with name '%s'");
}

// The key compared by the look-ups by shader object: dword +0x0c << 40 | dword +0x08 << 8.
// UNRESOLVED: what the two dwords of the shader object hold.
static inline uint64_t Igs_ShaderKey(const void* pShader)
{
    const uint32_t* p = (const uint32_t*)pShader;
    return ((uint64_t)p[3] << 40) | ((uint64_t)p[2] << 8);
}

// @func 0x00a9a730
// The vertex-shader slot whose shader has key `key`, NULL if none.
void** sub_0a9a730(void* pLib, uint64_t key)
{
    Igs_ShaderLib* lib = Igs(pLib);
    for (uint64_t i = 0; i < lib->m_vsCount; ++i)
        if (Igs_ShaderKey(*(void**)lib->m_vsShaders[i]) == key)
            return &lib->m_vsShaders[i];
    return NULL;
}

// @func 0x00a9a780
// The same for pixel shaders.
void** sub_0a9a780(void* pLib, uint64_t key)
{
    Igs_ShaderLib* lib = Igs(pLib);
    for (uint64_t i = 0; i < lib->m_ps.m_count; ++i)
        if (Igs_ShaderKey(*(void**)lib->m_ps.m_shaders[i]) == key)
            return &lib->m_ps.m_shaders[i];
    return NULL;
}

// @func 0x00a9a7d0
// The same for compute shaders, whose key object is at +0x08 of the shader.
void** sub_0a9a7d0(void* pLib, uint64_t key)
{
    Igs_ShaderLib* lib = Igs(pLib);
    for (uint64_t i = 0; i < lib->m_cs.m_count; ++i)
        if (Igs_ShaderKey(((void**)lib->m_cs.m_shaders[i])[1]) == key)
            return &lib->m_cs.m_shaders[i];
    return NULL;
}

// @func 0x00a9a820
void sub_0a9a820(void* pLib)
{
    (void)pLib;
}

// Release one table: each slot through `release`, then the table itself.
static inline __attribute__((always_inline)) void
Igs_ReleaseTable(void*** pTable, const uint32_t* pCount, void (*release)(void**))
{
    if (!*pTable)
        return;
    for (uint32_t i = 0; i < *pCount; ++i)
        release(&(*pTable)[i]);
    if (*pTable)
        sub_0c81070(*pTable);
    *pTable = NULL;
}

// @func 0x00a9a830
// Release every shader, signature and table.  The entry arrays are kept.
void sub_0a9a830(void* pLib)
{
    Igs_ShaderLib* lib = Igs(pLib);
    Igs_ReleaseTable(&lib->m_vsShaders, &lib->m_vsCount, sub_0b2a9b0);
    Igs_ReleaseTable(&lib->m_vsSignatures, &lib->m_vsCount, sub_0b2d880);
    Igs_ReleaseTable(&lib->m_ps.m_shaders, &lib->m_ps.m_count, sub_0b2aee0);
    Igs_ReleaseTable(&lib->m_gs.m_shaders, &lib->m_gs.m_count, sub_0b2b220);
    Igs_ReleaseTable(&lib->m_cs.m_shaders, &lib->m_cs.m_count, sub_0b2b630);
}

// @func 0x00a9a980
// Static initialiser: clear the four groups and register the load job by name.
void sub_0a9a980(void)
{
    Igs_ShaderLib* lib = Igs(g_178c798);
    lib->m_vsCount = 0;
    lib->m_ps.m_count = 0;
    lib->m_vsEntries = NULL;
    lib->m_vsShaders = NULL;
    lib->m_ps.m_entries = NULL;
    lib->m_ps.m_shaders = NULL;
    lib->m_gs.m_count = 0;
    lib->m_gs.m_entries = NULL;
    lib->m_gs.m_shaders = NULL;
    lib->m_cs.m_count = 0;
    lib->m_cs.m_entries = NULL;
    lib->m_cs.m_shaders = NULL;
    sub_0002570(&g_178c818, "LoadShaderBinary", LoadShaderBinary);
}
