// ingame-shaders.cpp
// Original path: shared/src/ndlib/render/ingame-shaders.cpp (TU 1233)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   ingame-shaders.cpp' in the asserts.
// Address range 0x0a98370 - 0x0a9a9d5, 26 functions; all reconstructed here.
// Reconstructed by render-1.
//
// The in-game shader library (one instance, g_178c798): four groups of shaders (vertex, pixel,
// geometry, compute), each a count, an array of 0x30-byte entries (name, name id) and a table
// of 8-byte shader slots; the vertex group has a second table of vertex-shader signatures.
// The loaders read '<root>/shaders/bytecode/<name><.vxo|.pxo|.cxo|.gxo>' for every entry,
// one job (LoadShaderBinary) per shader, and wait for all of them.
//
// render-47 added sub_0a985e0 (Init: reads '%s/shaders/src/files.json' through json-dom.cpp,
// counts and fills the entries and sets g_178c810).  The file is complete.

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
#include "unk/script.h"          // StringToStringId (render-47)
#include "unk/ndlib-util.h"       // sub_0bfdd60 (render-47)
#include "unk/ai-controller.h"    // sub_006dc00 (render-47)
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6aa30, sub_0c6abd0, sub_0c6ab40

#define IGS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ingame-shaders.cpp"

// File-local layouts: other TUs only pass g_178c798 to the functions below.
struct Igs_Entry                 // 0x30 bytes [V 0xa99e10: index * 0x30]
{
    uint16_t    m_file;          // +0x00 index into Igs_ShaderLib::m_files [V 0xa98eaf] (render-47)
    uint16_t    m_index;         // +0x02 index in its group [V 0xa98eb3] (render-47)
    uint8_t     pad_04[4];
    const char* m_fileName;      // +0x08 [V 0xa98eb8] (render-47)
    const char* m_name;          // +0x10 [V 0xa99e18]
    uint32_t    m_nameId;        // +0x18 [V 0xa9a3e0]
    uint32_t    m_profileId;     // +0x1c [V 0xa98ec7] (render-47)
    const char* m_20;            // +0x20 element 3[0] of the json entry [V 0xa98ecf] (render-47)
    const char* m_28;            // +0x28 element 3[1] [V 0xa98ed4] (render-47)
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
    uint32_t     m_numFiles;     // +0x00 files in files.json [V 0xa98bfe] (render-47)
    uint8_t      pad_04[4];
    const char** m_files;        // +0x08 their "File" names [V 0xa98c0b] (render-47)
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

static bool g_178c810;   // set by sub_0a985e0 [V 0xa9864b]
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

// (render-47) New entries: file and index 0xffff (one 32-bit store), the rest cleared
// [V 0xa98a00..0xa98a0b].  INFERRED: an inlined constructor.
static inline Igs_Entry* Igs_NewEntries(uint32_t count)
{
    Igs_Entry* entries = (Igs_Entry*)::operator new[]((uint64_t)count * sizeof(Igs_Entry));
    for (Igs_Entry* e = entries; e != entries + count; ++e) {
        e->m_file = 0xffff;
        e->m_index = 0xffff;
        e->m_fileName = NULL;
        e->m_name = NULL;
        e->m_nameId = 0;
        e->m_profileId = 0;
        e->m_20 = NULL;
        e->m_28 = NULL;
    }
    return entries;
}
static inline void** Igs_NewSlots(uint32_t count)
{
    void** slots = (void**)::operator new[]((uint64_t)count * 8);
    if (count)
        memset(slots, 0, (uint64_t)count * 8);
    return slots;
}
static inline void Igs_SetEntry(Igs_Entry* e, uint64_t file, int32_t index, const char* fileName, const char* name,
                                uint32_t nameId, uint32_t profileId, const char* s20, const char* s28)
{
    e->m_file = (uint16_t)file;
    e->m_index = (uint16_t)index;
    e->m_fileName = fileName;
    e->m_name = name;
    e->m_nameId = nameId;
    e->m_profileId = profileId;
    e->m_20 = s20;
    e->m_28 = s28;
}

// @func 0x00a985e0
// (render-47) Init of the shader library (assert function 'Init'; caller PostShaderLoading).
// Sets g_178c810 when '<root>/shaders' exists, parses '<root>/shaders/src/files.json' (falling
// back to the second data root like LoadShaderBinary; assert 'root'), counts the entries of
// every file's "Entries" list by profile (element 1: vs_5_0, ps_5_0, cs_5_0, gs_5_0; anything
// else asserts "Unknown shader profile"), allocates the four groups and the file-name table
// under allocation context 0x36, and fills each entry: file index, index in its group, the
// file name, the name (element 0, with element 2 appended when present) and its id, the
// profile id and the two strings of element 3 when there are four elements.
void sub_0a985e0(void* pLib)
{
    Igs_ShaderLib* lib = Igs(pLib);
    const char* root = Igs_IfaceMode() >= 2 ? (const char*)(Igs_Iface() + 0x21d8)
                                            : (const char*)(Igs_Iface() + 0x1dd8);
    char path[0x400];
    sub_037d320(path, "%s/shaders", root);
    g_178c810 = g_1743038.sub_0a48690(path);
    char jsonPath[0x400];
    sub_037d320(jsonPath, "%s/shaders/src/files.json", root);
    Unk_JsonDomValue* pRoot = sub_0b5a4a0(jsonPath);
    if (pRoot == NULL && Igs_IfaceMode() <= 1 && !g_178c810) {
        char altPath[0x400];
        sub_037d320(altPath, "%s/shaders/src/files.json", (const char*)(Igs_Iface() + 0x21d8));
        pRoot = sub_0b5a4a0(altPath);
    }
    RECON_ASSERT(pRoot, "root", IGS_FILE, "Init", 0x42);

    // Count the entries of each profile.
    if (pRoot->m_type == kJsonDomList) {
        for (Unk_JsonDomListElem* f = pRoot->u_list->m_10; f != NULL; f = f->m_08) {
            const Unk_JsonDomValue* pEntries = sub_0b5a8a0(f->m_value, "Entries");
            if (pEntries->m_type != kJsonDomList)
                continue;
            for (Unk_JsonDomListElem* e = pEntries->u_list->m_10; e != NULL; e = e->m_08) {
                const char* profile = Elem(e->m_value, 1)->m_string;
                if (Igs_StrEqual(profile, "vs_5_0"))
                    lib->m_vsCount++;
                else if (Igs_StrEqual(profile, "ps_5_0"))
                    lib->m_ps.m_count++;
                else if (Igs_StrEqual(profile, "cs_5_0"))
                    lib->m_cs.m_count++;
                else if (Igs_StrEqual(profile, "gs_5_0"))
                    lib->m_gs.m_count++;
                else
                    RECON_ASSERTF(false, NULL, IGS_FILE, "Init", 0x4f, "Unknown shader profile '%s'!", profile);
            }
        }
    }

    Unk_AllocContext ctx = { 0x36 };
    PushAllocator(&ctx, "", 0, "");
    if (lib->m_vsCount) {
        lib->m_vsEntries = Igs_NewEntries(lib->m_vsCount);
        lib->m_vsShaders = Igs_NewSlots(lib->m_vsCount);
        lib->m_vsSignatures = Igs_NewSlots(lib->m_vsCount);
    }
    if (lib->m_gs.m_count) {
        lib->m_gs.m_entries = Igs_NewEntries(lib->m_gs.m_count);
        lib->m_gs.m_shaders = Igs_NewSlots(lib->m_gs.m_count);
    }
    if (lib->m_ps.m_count) {
        lib->m_ps.m_entries = Igs_NewEntries(lib->m_ps.m_count);
        lib->m_ps.m_shaders = Igs_NewSlots(lib->m_ps.m_count);
    }
    if (lib->m_cs.m_count) {
        lib->m_cs.m_entries = Igs_NewEntries(lib->m_cs.m_count);
        lib->m_cs.m_shaders = Igs_NewSlots(lib->m_cs.m_count);
    }
    lib->m_numFiles = (uint32_t)sub_0b5a880(pRoot);
    lib->m_files = (const char**)::operator new[]((uint64_t)lib->m_numFiles * 8);

    // Fill the entries.
    if (pRoot->m_type == kJsonDomList) {
        int32_t numVs = 0, numPs = 0, numCs = 0, numGs = 0;
        uint64_t file = 0;
        for (Unk_JsonDomListElem* f = pRoot->u_list->m_10; f != NULL; f = f->m_08, ++file) {
            const char* fileName = sub_0bfdd60(sub_0b5a8a0(f->m_value, "File")->m_string, "", 0, "");
            const Unk_JsonDomValue* pEntries = sub_0b5a8a0(f->m_value, "Entries");
            lib->m_files[file] = fileName;
            if (pEntries->m_type != kJsonDomList)
                continue;
            for (Unk_JsonDomListElem* e = pEntries->u_list->m_10; e != NULL; e = e->m_08) {
                const char* name = Elem(e->m_value, 0)->m_string;
                const char* profile = Elem(e->m_value, 1)->m_string;
                char fullName[0x400];   // INFERRED size
                if (sub_0b5a880(e->m_value) >= 3) {
                    const char* suffix = Elem(e->m_value, 2)->m_string;
                    if (suffix != NULL) {
                        sub_006dc00(fullName, "%s%s", name, suffix);
                        name = fullName;
                    }
                }
                const char* nameCopy = sub_0bfdd60(name, "", 0, "");
                const uint32_t nameId = StringToStringId(nameCopy, true);
                const uint32_t profileId = StringToStringId(profile, true);
                const char* s20 = NULL;
                if (sub_0b5a880(e->m_value) >= 4)
                    s20 = sub_0bfdd60(Elem(Elem(e->m_value, 3), 0)->m_string, "", 0, "");
                const char* s28 = NULL;
                if (sub_0b5a880(e->m_value) >= 4)
                    s28 = sub_0bfdd60(Elem(Elem(e->m_value, 3), 1)->m_string, "", 0, "");
                switch (profileId) {
                case 0xd2f4e15d:   // vertex group
                    Igs_SetEntry(&lib->m_vsEntries[numVs], file, numVs, fileName, nameCopy, nameId, profileId, s20, s28);
                    numVs++;
                    break;
                case 0x8804ce4d:   // pixel group
                    Igs_SetEntry(&lib->m_ps.m_entries[numPs], file, numPs, fileName, nameCopy, nameId, profileId, s20,
                                 s28);
                    numPs++;
                    break;
                case 0x133d13f2:   // compute group
                    Igs_SetEntry(&lib->m_cs.m_entries[numCs], file, numCs, fileName, nameCopy, nameId, profileId, s20,
                                 s28);
                    numCs++;
                    break;
                case 0x7f9d2612:   // geometry group
                    Igs_SetEntry(&lib->m_gs.m_entries[numGs], file, numGs, fileName, nameCopy, nameId, profileId, s20,
                                 s28);
                    numGs++;
                    break;
                default:
                    RECON_ASSERTF(false, NULL, IGS_FILE, "Init", 0xa2, "Unknown shader profile '%s'!", profile);
                    break;
                }
            }
        }
    }
    sub_0b5a680(pRoot);
    PopAllocator();
}

// @func 0x00a99090
// Job: read one shader's bytecode file and create the shader in its slot (releasing the old one).
// Internal linkage: every reference is a direct `lea` from this TU [V 0xa9a999].
static void LoadShaderBinary(uint64_t arg)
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

// Q14: Read the count after validating the ID and the shader table only on a hit.
// Look-up by name id.  Original behaviour kept: the message gets "" instead of the id.
static inline __attribute__((always_inline)) void**
Igs_FindByNameId(const uint32_t& count, const Igs_Entry* entries, void** const& table, uint32_t nameId, const char* func,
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
    // Q14: Walk shader slots by pointer and use the matching index for the result.
    auto* slot = lib->m_vsShaders;
    for (uint64_t i = 0; i < lib->m_vsCount; ++i, ++slot)
        if (Igs_ShaderKey(*(void**)(*slot)) == key)
            return &lib->m_vsShaders[i];
    return NULL;
}

// @func 0x00a9a780
// The same for pixel shaders.
void** sub_0a9a780(void* pLib, uint64_t key)
{
    Igs_ShaderLib* lib = Igs(pLib);
    // Q14: Walk shader slots by pointer and use the matching index for the result.
    auto* slot = lib->m_ps.m_shaders;
    for (uint64_t i = 0; i < lib->m_ps.m_count; ++i, ++slot)
        if (Igs_ShaderKey(*(void**)(*slot)) == key)
            return &lib->m_ps.m_shaders[i];
    return NULL;
}

// @func 0x00a9a7d0
// The same for compute shaders, whose key object is at +0x08 of the shader.
void** sub_0a9a7d0(void* pLib, uint64_t key)
{
    Igs_ShaderLib* lib = Igs(pLib);
    // Q14: Walk shader slots by pointer and use the matching index for the result.
    auto* slot = lib->m_cs.m_shaders;
    for (uint64_t i = 0; i < lib->m_cs.m_count; ++i, ++slot)
        if (Igs_ShaderKey(((void**)(*slot))[1]) == key)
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
