// post-lut.cpp
// Original path: shared/src/ndlib/render/lighting/post-lut.cpp (TU 1306)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   lighting/post-lut.cpp' in the asserts of CreateDefaultLut, UpdateLutTextureHashTable,
//   ForceLoadLutSync, AllocateLutMemory, FreeLutMemory, Update, ProcessClosing, RequestLoadLut and
//   RequestUnloadLut.
// Address range 0x0b1f790 - 0x0b2271a, 37 functions.
// Reconstructed by render-1.
//
// Two objects live here.
//
// * The LUT table manager (g_1961b70, Unk_LutTableMgr; 'LutTableManager' in its log messages)
//   loads colour-grading LUTs by name from "<data root>/lut0/<name>".  A name is a .dds or .png
//   file, optionally followed by ",minX,maxX,minY,maxY,minZ,maxZ" bounds.  Eight entries are
//   reference counted; a load runs OpenAsync -> PreadAsync -> CloseAsync through Update
//   (sub_0b212d0), then builds the texture.  Raw LUTs (not .dds) are 32x32x32 RGBA8 volumes
//   (kTotalLutSize 0x20000 bytes) staged in slots of two loading-heap pages (four slots each).
//   Unloads are deferred by two frames (sub_0b22340).
// * The post LUT state (Unk_PostLut) of the post pipeline: an identity LUT, a blend target and a
//   compute pass (sub_0b1fd00) that blends two LUTs; sub_0b1ff40 picks this frame's LUT from the
//   render settings.

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, PushAllocator, PopAllocator, sub_0c84610, sub_0c84a70, sub_0b3a610, sub_0c812c0
#include "unk/corelib-memory.h"   // operator new[]
#include "unk/msg.h"              // ScopedTempAllocator, sub_0c84640, sub_0c84ff0
#include "unk/ndlib-io.h"         // Unk_FileSystem, g_1754c10, sub_0a4fd40, sub_0a50020, g_1820740
#include "unk/script.h"           // LookupPointer, sub_0bbdbf0, StringToStringId
#include "unk/level.h"            // sub_03e7420
#include "unk/ai-controller.h"    // sub_006dc00
#include "unk/ndlib-fx.h"         // g_1a75f30, sub_0b436b0, sub_0b437d0
#include "unk/render.h"

#define PLUT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/post-lut.cpp"

static const int32_t kTotalLutSize = 0x20000;           // 'kTotalLutSize' [N] (FreeLutMemory assert)
static const int32_t kLutPageSize = 4 * kTotalLutSize;  // [V 0xb20cb1]
static const int32_t kMaxLutUnloadRequests = 0x18;      // [N] value [V 0xb222d1]

static_assert(sizeof(Unk_LutEntry) == 0x60, "Unk_LutEntry size");
static_assert(offsetof(Unk_LutTableMgr, m_entries) == 0x100, "m_entries");
static_assert(offsetof(Unk_LutTableMgr, m_allocatedPages) == 0x410, "m_allocatedPages");
static_assert(offsetof(Unk_LutTableMgr, m_unloadRequests) == 0x428, "m_unloadRequests");
static_assert(offsetof(Unk_LutTableMgr, m_numLutUnloadRequests) == 0x4e8, "m_numLutUnloadRequests");
static_assert(offsetof(Unk_LutTableMgr, m_pDcHashTable) == 0x4f0, "m_pDcHashTable");
static_assert(offsetof(Unk_PostLut, m_cbAlloc) == 0x38, "Unk_PostLut");

// File-local view of the DC hash table (Unk_DcHashTable is defined in script-manager.cpp:
// m_count +0x00, m_keys +0x08, m_data +0x10).  Only sub_0b1fed0 reads it.
struct Plut_DcTableView
{
    int32_t      m_count;
    uint8_t      pad_04[4];
    uint32_t*    m_keys;
    const char** const* m_data;   // each value starts with a name pointer [V 0xb1ff0a]
};

// File-local view of the render settings fields sub_0b1ff40 / sub_0b209c0 read.  The settings
// type is UNRESOLVED.
struct Plut_SettingsView
{
    uint8_t  pad_000[0xb30];
    float    m_b30;          // +0xb30 [V] post LUT enabled above 0.5
    uint8_t  pad_b34[0xc];
    bool     m_b40;          // +0xb40 [V]
    uint8_t  pad_b41[3];
    uint32_t m_lutIdA;       // +0xb44 [V] key into the lut filename table
    uint32_t m_lutIdB;       // +0xb48 [V]
    float    m_blend;        // +0xb4c [V] weight of B
};

// Raw LUT texture: 32x32x32, RGBA8 (two 64-bit descriptor words) [V 0xb1fac5].
static const uint64_t kLutDesc0 = 0x1002000200020ull;
static const uint64_t kLutDesc1 = 0x80001001cull;

struct Plut_TexInit
{
    const void* m_pData;
    uint32_t    m_rowPitch;     // 0x80   [V]
    uint32_t    m_slicePitch;   // 0x1000 [V]
};

static inline Unk_FileSystem* Plut_Fs()
{
    return g_1524a70.field_28;
}

// Entry holding nameId with a live reference (no status test).
static inline int Plut_FindEntry(const Unk_LutTableMgr* self, uint32_t nameId)
{
    for (int i = 0; i < 8; ++i) {
        if (self->m_entries[i].m_nameId == nameId && self->m_entries[i].m_refCount > 0)
            return i;
    }
    return -1;
}

static inline uint32_t Plut_NameToId(const char* lutName)
{
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    return StringToStringId(path, true);
}


// @func 0x00b1f790 sym=_ZL11sub_0b1f790PcmPKcz
// @func 0x00b1f850 sym=_ZL11sub_0b1f850PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b1f790, sub_0b1f850)

// @func 0x00b1fbe0
// Fill a 32x32x32 RGBA8 identity LUT: each 5-bit coordinate widened to 8 bits as (c << 3) | (c >> 2).
// Red is the innermost axis.  Only red is asserted (line 0x43).
void CreateDefaultLut(Unk_PostLut* self, uint8_t* pLut)
{
    (void)self;
    for (uint64_t b = 0; b < 32; ++b) {
        const uint32_t blue = ((uint32_t)b << 3) + ((uint32_t)b >> 2);
        for (uint64_t g = 0; g < 32; ++g) {
            const uint32_t green = ((uint32_t)g << 3) + ((uint32_t)g >> 2);
            for (uint64_t r = 0; r < 32; ++r) {
                const uint32_t red = ((uint32_t)r << 3) + ((uint32_t)r >> 2);
                RECON_ASSERT(red <= 255, "red <= 255", PLUT_FILE, "CreateDefaultLut", 0x43);
                uint8_t* p = pLut + b * 0x1000 + g * 0x80 + r * 4;
                p[0] = (uint8_t)red;
                p[1] = (uint8_t)green;
                p[2] = (uint8_t)blue;
                p[3] = 0xff;
            }
        }
    }
}

// @func 0x00b1f970
// Create the identity LUT texture, the blend target (view + UAV) and the blend constant buffer.
void sub_0b1f970(Unk_PostLut* self)
{
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    Unk_AllocContext ctx = { 0xb };
    uint8_t* pLut = (uint8_t*)sub_0c812c0(0x20000, &ctx, 0x80);
    CreateDefaultLut(self, pLut);

    uint32_t memType = 0xe;
    uint64_t desc[2] = { kLutDesc0, kLutDesc1 };
    Plut_TexInit init = { pLut, 0x80, 0x1000 };
    void* pTex = sub_0b3fe40(pDevice, &memType, desc, &init);
    void* pView = sub_0b41010(pDevice, pTex, 0x1c);
    self->m_defaultView = pView;
    self->m_current = pView;

    // Blend target: same volume, different usage bits in the second descriptor word.
    uint32_t memType2 = 0xe;
    desc[1] = (desc[1] & 0xffff00000000ffffull) | 0x8800000000ull;
    void* pTarget = sub_0b3fe40(pDevice, &memType2, desc, NULL);
    self->m_blendedView = sub_0b41010(pDevice, pTarget, 0x1c);
    self->m_blendedUav = sub_0b418c0(pDevice, pTarget, 0x1c);

    uint32_t cbType = 0xf;
    self->m_cbAlloc = sub_0b49490(pDevice, &cbType, 0x10, 7, NULL);

    self->m_lutA = NULL;
    self->m_lutB = NULL;
    self->m_blend = -1.0f;
}

// @func 0x00b1fcf0
void sub_0b1fcf0(void)
{
}

// @func 0x00b1fd00
// Blend two LUTs into the blend target: compute shader (render globals +0x2f8), UAV 0, views
// 0/1, the weight in a 16-byte constant buffer, 4x4x4 groups.
void sub_0b1fd00(Unk_PostLut* self, Unk_GfxContext* pCtx, void* pLutA, void* pLutB, float blend)
{
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x2f8));
    void* uav = self->m_blendedUav;
    sub_0b322f0(pCtx, 0, 1, &uav, NULL);
    void* views[2] = { pLutA, pLutB };
    sub_0b32210(pCtx, 0, 2, views);

    void* pGpu = NULL;
    float* pCb = (float*)sub_0b436b0(&self->m_cbAlloc, 0x10, &pGpu);
    pCb[0] = blend;
    sub_0b437d0(&self->m_cbAlloc, pCtx, pCb, 0x10);
    sub_0b31df0(pCtx, 0, 1, &pGpu);
    sub_0b30400(pCtx, 4, 4, 4, (uint8_t*)g_180cb98 + 0x10);
    sub_0b30870(pCtx);
}

// @func 0x00b1fe10
void UpdateLutTextureHashTable(Unk_LutTableMgr* self)
{
    self->m_pDcHashTable = (const Unk_DcHashTable*)LookupPointer(0xad087087);
    RECON_ASSERTF(self->m_pDcHashTable, "m_pDcHashTable", PLUT_FILE, "UpdateLutTextureHashTable", 0xaa,
                  "*render-settings-lut-texture-filename-table* not found -- make sure it is defined in render-settings.dc");
}

// @func 0x00b1fe90
const Unk_DcHashTable* sub_0b1fe90(const Unk_LutTableMgr* self)
{
    return self->m_pDcHashTable;
}

// @func 0x00b1fea0
// File name of a LUT id in the table; "" for id 0 or a miss.
const char* sub_0b1fea0(const Unk_LutTableMgr* self, const Unk_DcHashTable* pTable, uint32_t id)
{
    (void)self;
    const char* name = "";
    if (id) {
        const char* const* p = (const char* const*)sub_0bbdbf0(pTable, id);
        if (p)
            name = *p;
    }
    return name;
}

// @func 0x00b1fed0
// Id of a LUT file name (case-insensitive); 0 when absent.
uint32_t sub_0b1fed0(const Unk_LutTableMgr* self, const Unk_DcHashTable* pTable, const char* name)
{
    (void)self;
    if (!name || !*name)
        return 0;
    const Plut_DcTableView* t = (const Plut_DcTableView*)pTable;
    const int64_t count = t->m_count;
    for (int64_t i = 0; i < count; ++i) {
        const char* const* pValue = t->m_data[i];
        if (pValue && strcasecmp(name, *pValue) == 0)
            return t->m_keys[i];
    }
    return 0;
}

// @func 0x00b20310
// Loaded data of a LUT, or NULL.  Original bug kept: the pending-unload test indexes the request
// array with the entry index instead of the request index, so it only looks at request [i].
Unk_LutData* sub_0b20310(Unk_LutTableMgr* self, uint32_t nameId)
{
    for (int i = 0; i < 8; ++i) {
        Unk_LutEntry& e = self->m_entries[i];
        if (e.m_nameId == nameId && e.m_refCount > 0 && e.m_status == kLutLoaded) {
            bool unloading = false;
            for (int j = 0; j < self->m_numLutUnloadRequests; ++j) {
                if (self->m_unloadRequests[i].m_entryIndex == i && e.m_refCount == 1)
                    unloading = true;
            }
            if (unloading)
                return NULL;
            return &e.m_data;
        }
    }
    return NULL;
}

// @func 0x00b1ff40
// Choose this frame's LUT from the settings: LUT A, LUT B, or both blended (m_lutA / m_lutB /
// m_blend, then m_current = the blend target); id 0 means the identity LUT.  With the
// force-load flag (g_181a770[0x70c]) a missing LUT is loaded synchronously.
// Original bug kept: after force-loading LUT B the lookup uses LUT A's id.
void sub_0b1ff40(Unk_PostLut* self, const void* pSettings)
{
    const Plut_SettingsView* s = (const Plut_SettingsView*)pSettings;
    const uint32_t idA = s->m_lutIdA;
    const uint32_t idB = s->m_lutIdB;
    const Unk_DcHashTable* pTable = g_1961b70->m_pDcHashTable;
    const char* nameA = sub_0b1fea0(g_1961b70, pTable, idA);
    const char* nameB = sub_0b1fea0(g_1961b70, pTable, idB);
    const uint32_t sidA = Plut_NameToId(nameA);
    const uint32_t sidB = Plut_NameToId(nameB);

    void* lutA = idA == 0 ? self->m_defaultView : NULL;
    void* lutB = idB == 0 ? self->m_defaultView : NULL;
    const float blend = s->m_blend;

    if (!lutA) {
        Unk_LutData* d = sub_0b20310(g_1961b70, sidA);
        lutA = d ? d->m_view : NULL;
    }
    if (!lutB) {
        Unk_LutData* d = sub_0b20310(g_1961b70, sidB);
        lutB = d ? d->m_view : NULL;
    }

    if (blend != 1.0f && !lutA) {
        sub_0c84ff0(2, 1);
        sub_0c84610(2);
        sub_0c84640("Trying to use LUT table [%s] that hasn't been loaded - check level settings in Builder!\n", nameA);
        sub_0c84ff0(2, 0);
    }
    if (blend != 0.0f && !lutB) {
        sub_0c84ff0(2, 1);
        sub_0c84610(2);
        sub_0c84640("Trying to use LUT table [%s] that hasn't been loaded - check level settings in Builder!\n", nameB);
        sub_0c84ff0(2, 0);
    }

    if (g_181a770[0x70c]) {
        if (nameA && 1.0f > blend && !lutA && *nameA) {
            ForceLoadLutSync(g_1961b70, nameA);
            Unk_LutData* d = sub_0b20310(g_1961b70, sidA);
            lutA = d ? d->m_view : NULL;
        }
        if (nameB && blend > 0.0f && !lutB && *nameB) {
            ForceLoadLutSync(g_1961b70, nameB);
            Unk_LutData* d = sub_0b20310(g_1961b70, sidA);   // sic: sidA
            lutB = d ? d->m_view : NULL;
        }
    }

    if ((blend == 0.0f && lutA) || (lutA && !lutB)) {
        self->m_current = lutA;
    } else if ((blend == 1.0f && lutB) || (lutB && !lutA)) {
        self->m_current = lutB;
    } else if (lutA && lutB) {
        self->m_lutA = lutA;
        self->m_lutB = lutB;
        self->m_blend = blend;
        self->m_current = self->m_blendedView;
    } else {
        self->m_current = self->m_defaultView;
    }
}

// @func 0x00b204c0
// Load a LUT now (blocking read).  An entry that failed before is left alone.
void ForceLoadLutSync(Unk_LutTableMgr* self, const char* name)
{
    char lutName[0x100];
    lutName[0] = 0;
    float boundsMin[4], boundsMax[4];
    const bool isDds = sub_0b21780(name, lutName, boundsMin, boundsMax);
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    const uint32_t nameId = StringToStringId(path, true);

    Unk_LutEntry* e;
    const int found = Plut_FindEntry(self, nameId);
    if (found >= 0) {
        e = &self->m_entries[found];
        if (e->m_status == kLutFailed)
            return;
        sub_0b21230(self, e);
    } else {
        const int entryIndex = sub_0b21cb0(self);
        RECON_ASSERT(entryIndex >= 0, "(entryIndex >= 0) && \"LutTableManager - cannot find any free entry!\"",
                     PLUT_FILE, "ForceLoadLutSync", 0x34d);
        e = &self->m_entries[entryIndex];
        e->m_fh = 0;
        e->m_openOp = 0;
        e->m_readOp = 0;
        e->m_closeOp = 0;
        e->m_refCount = 1;
        e->m_nameId = nameId;
        e->m_status = kLutOpening;
        e->m_isDds = isDds;
        e->m_data.m_pMemory = AllocateLutMemory(g_1961b70);
        memcpy(e->m_boundsMin, boundsMin, sizeof(boundsMin));
        memcpy(e->m_boundsMax, boundsMax, sizeof(boundsMax));
    }

    Unk_FileSystem* fs = Plut_Fs();
    if (fs->sub_0a489b0(path, &e->m_fh, 0, 0) > 0) {
        e->m_status = kLutFailed;
        return;
    }
    if (!e->m_data.m_pMemory)
        e->m_data.m_pMemory = AllocateLutMemory(g_1961b70);
    fs->sub_0a48c00(e->m_fh, e->m_data.m_pMemory, 0x20000, NULL, 0, 0);
    fs->sub_0a48ab0(e->m_fh);
    e->m_fh = 0;
    e->m_status = kLutLoaded;

    const bool dds = e->m_isDds;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    if (dds) {
        uint32_t memType = 0xe;
        e->m_data.m_view = sub_0b020e0(g_1820740, pDevice, &memType, e->m_data.m_pMemory, e->m_data.m_size,
                                       "<dds-texture>", NULL, 0)->m_view;
    } else {
        uint64_t desc[2] = { kLutDesc0, kLutDesc1 };
        sub_0b21d30(e->m_data.m_pMemory);
        Plut_TexInit init = { e->m_data.m_pMemory, 0x80, 0x1000 };
        if (e->m_data.m_texture)
            sub_0b40420(&e->m_data.m_texture);
        if (e->m_data.m_view)
            sub_0b41620(&e->m_data.m_view);
        uint32_t memType = 0xe;
        void* pTex = sub_0b3fe40(pDevice, &memType, desc, &init);
        e->m_data.m_texture = pTex;
        e->m_data.m_view = sub_0b41010(pDevice, pTex, 0x1c);
    }
    FreeLutMemory(self, e->m_data.m_pMemory);
    e->m_data.m_pMemory = NULL;
}

// @func 0x00b209c0
void sub_0b209c0(Unk_PostLut* self, const void* pSettings)
{
    self->m_lutA = NULL;
    self->m_lutB = NULL;
    self->m_blend = -1.0f;
    const Plut_SettingsView* s = (const Plut_SettingsView*)pSettings;
    if (s && s->m_b30 > 0.5f && s->m_b40)
        sub_0b1ff40(self, pSettings);
}

// @func 0x00b20a00
void sub_0b20a00(Unk_PostLut* self)
{
    self->m_lutA = NULL;
    self->m_lutB = NULL;
    self->m_blend = 0.0f;
    self->m_14 = 0;
}

// @func 0x00b20a20
void sub_0b20a20(Unk_LutData* self)
{
    self->m_pMemory = AllocateLutMemory(g_1961b70);
}

// @func 0x00b20a50
uint8_t* AllocateLutMemory(Unk_LutTableMgr* self)
{
    for (int page = 0; page < 2; ++page) {
        if (self->m_allocatedPages[page]) {
            for (int entry = 0; entry < 4; ++entry) {
                if (!self->m_pageUsage[page][entry]) {
                    self->m_pageUsage[page][entry] = true;
                    return self->m_allocatedPages[page] + entry * kTotalLutSize;
                }
            }
        }
    }
    for (int page = 0; page < 2; ++page) {
        if (!self->m_allocatedPages[page]) {
            self->m_allocatedPages[page] = (uint8_t*)sub_0a4fd40(&g_1754c10);
            RECON_ASSERT(self->m_allocatedPages[page],
                         "m_allocatedPages[page] && \"Out of memory - Couldn't allocate memory page for LUT tables!\"",
                         PLUT_FILE, "AllocateLutMemory", 0x3c7);
            for (int entry = 0; entry < 4; ++entry)
                self->m_pageUsage[page][entry] = false;
            self->m_pageUsage[page][0] = true;
            return self->m_allocatedPages[page];
        }
    }
    RECON_ASSERT_FAIL("!\"Out of memory - Couldn't allocate memory page for LUT tables!\"", PLUT_FILE,
                      "AllocateLutMemory", "", 0x3d4);
    return NULL;
}

// @func 0x00b20c30
// Release a LUT's staging slot, texture and view.
void sub_0b20c30(Unk_LutData* self)
{
    if (self->m_pMemory) {
        FreeLutMemory(g_1961b70, self->m_pMemory);
        self->m_pMemory = NULL;
    }
    sub_0b40420(&self->m_texture);
    sub_0b41620(&self->m_view);
}

// @func 0x00b20c80
void FreeLutMemory(Unk_LutTableMgr* self, uint8_t* address)
{
    if (!address)
        return;
    for (int page = 0; page < 2; ++page) {
        uint8_t* base = self->m_allocatedPages[page];
        if (address >= base && base && address < base + kLutPageSize) {
            const int deallocEntry = (int)((address - base) / kTotalLutSize);
            RECON_ASSERT(self->m_pageUsage[page][deallocEntry] == true, "m_pageUsage[page][deallocEntry] == true",
                         PLUT_FILE, "FreeLutMemory", 0x3ee);
            RECON_ASSERT(self->m_allocatedPages[page] + kTotalLutSize * deallocEntry == address,
                         "m_allocatedPages[page] + kTotalLutSize * deallocEntry == address",
                         PLUT_FILE, "FreeLutMemory", 0x3ef);
            self->m_pageUsage[page][deallocEntry] = false;
            if (!self->m_pageUsage[page][0] && !self->m_pageUsage[page][1] &&
                !self->m_pageUsage[page][2] && !self->m_pageUsage[page][3]) {
                sub_0a50020(&g_1754c10, self->m_allocatedPages[page]);
                self->m_allocatedPages[page] = NULL;
            }
            return;
        }
    }
    RECON_ASSERT_FAIL("!\"Trying to deallocate memory that doesn't belong to LutManager\"", PLUT_FILE,
                      "FreeLutMemory", "", 0x408);
}

// @func 0x00b20e40
// Called from GameInitInternal before sub_0b20eb0: clears the handles.
void sub_0b20e40(Unk_LutTableMgr* self)
{
    for (int i = 0; i < 8; ++i) {
        self->m_entries[i].m_data.m_view = NULL;
        self->m_entries[i].m_data.m_texture = NULL;
    }
    self->m_pDcHashTable = NULL;
    self->m_defaultView = NULL;
    self->m_defaultTexture = NULL;
}

// @func 0x00b20ea0
void sub_0b20ea0(void)
{
}

// @func 0x00b210e0
// Return an entry to kFree and release its data.
void sub_0b210e0(Unk_LutTableMgr* self, Unk_LutEntry* pEntry)
{
    (void)self;
    pEntry->m_refCount = 0;
    pEntry->m_nameId = 0;
    pEntry->m_status = kLutFree;
    pEntry->m_fh = 0;
    pEntry->m_openOp = 0;
    pEntry->m_readOp = 0;
    pEntry->m_closeOp = 0;
    sub_0b20c30(&pEntry->m_data);
}

// @func 0x00b20eb0
// Init (GameInitInternal): the lut filename table, empty entries, the base path and the
// default (gray) LUT texture.
void sub_0b20eb0(Unk_LutTableMgr* self)
{
    self->m_pDcHashTable = NULL;
    UpdateLutTextureHashTable(self);

    self->m_allocatedPages[0] = NULL;
    self->m_allocatedPages[1] = NULL;
    memset(self->m_pageUsage, 0, sizeof(self->m_pageUsage));
    for (int i = 0; i < 8; ++i) {
        Unk_LutEntry& e = self->m_entries[i];
        e.m_refCount = 0;
        e.m_nameId = 0;
        e.m_status = kLutFree;
        e.m_fh = 0;
        e.m_openOp = 0;
        e.m_readOp = 0;
        e.m_closeOp = 0;
        // The original clears memory, size and view but not the texture before the release
        // below, and still re-reads m_pMemory (always NULL here).
        e.m_data.m_pMemory = NULL;
        e.m_data.m_size = 0;
        e.m_data.m_view = NULL;
        sub_0b20c30(&e.m_data);
    }

    sprintf(self->m_basePath, "%s/lut0", (const char*)g_1524a70.field_00 + 0x1998);
    self->m_numLutUnloadRequests = 0;

    char path[0x100];
    sub_006dc00(path, "%s/%s", self->m_basePath, "default-color-gray.dds");
    Unk_AllocContext ctx = { 0x2e };
    PushAllocator(&ctx, "", 0, "");
    uint32_t memType = 0xe;
    uint32_t outA, outB;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    // Original behaviour kept: the allocator context's stack slot receives the width output
    // [V 0xb21074].
    if (!sub_0b01ff0(pDevice, &self->m_defaultView, &memType, path, &outA, (uint32_t*)&ctx, &outB,
                     &self->m_defaultTexture, NULL)) {
        sub_0c84610(6);
        sub_0c84a70("LutTableManager - Texture %s not found or invalid.\n", path);
    }
    PopAllocator();
}

// @func 0x00b21150
// Shutdown (GameCloseInternal).
void sub_0b21150(Unk_LutTableMgr* self)
{
    for (int i = 0; i < 8; ++i) {
        Unk_LutEntry* e = &self->m_entries[i];
        if (e->m_refCount > 0) {
            sub_0b21230(self, e);
            sub_0b210e0(self, e);
        }
    }
    sub_0b41620(&self->m_defaultView);
    sub_0b3fbf0(&self->m_defaultTexture);
}

// @func 0x00b21230
// Wait for and release an entry's pending file operations.
void sub_0b21230(Unk_LutTableMgr* self, Unk_LutEntry* pEntry)
{
    (void)self;
    if (pEntry->m_openOp) {
        Plut_Fs()->sub_0a49590(pEntry->m_openOp);
        Plut_Fs()->ReleaseOp(pEntry->m_openOp);
        pEntry->m_openOp = 0;
    }
    if (pEntry->m_readOp) {
        Plut_Fs()->sub_0a49590(pEntry->m_readOp);
        Plut_Fs()->ReleaseOp(pEntry->m_readOp);
        pEntry->m_readOp = 0;
    }
    if (pEntry->m_closeOp) {
        Plut_Fs()->sub_0a49590(pEntry->m_closeOp);
        Plut_Fs()->ReleaseOp(pEntry->m_closeOp);
        pEntry->m_closeOp = 0;
    }
}

// File-local: the error out-parameter of the two polls below sits in an 8-byte stack slot
// (rbp-0x18, with rbp-0x14 unused), so it is an 8-byte object, not a bare int; only its first
// dword is initialised (mov dword 0) and written by sub_0a495b0.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct Plut_PollErr
{
    int m_code;
    int m_unk04;
};

// @func 0x00b214d0
// Opening: when the open finishes, start the read (or mark the entry failed).
void sub_0b214d0(Unk_LutTableMgr* self, Unk_LutEntry* pEntry)
{
    (void)self;
    Plut_PollErr err;
    err.m_code = 0;
    if (!Plut_Fs()->sub_0a495b0(pEntry->m_openOp, &err.m_code, NULL))
        return;
    Plut_Fs()->ReleaseOp(pEntry->m_openOp);
    pEntry->m_openOp = 0;
    if (err.m_code <= 0 && pEntry->m_fh == 0) {
        pEntry->m_status = kLutFailed;
        return;
    }
    pEntry->m_status = kLutReading;
    Plut_Fs()->PreadAsync(pEntry->m_fh, pEntry->m_data.m_pMemory, 0, 0x20000, &pEntry->m_readOp, 0, 0);
}

// @func 0x00b21570
// Reading: when the read finishes, keep the byte count and start the close.
void sub_0b21570(Unk_LutTableMgr* self, Unk_LutEntry* pEntry)
{
    (void)self;
    Plut_PollErr err;
    err.m_code = 0;
    int64_t count = 0;
    if (!Plut_Fs()->sub_0a495b0(pEntry->m_readOp, &err.m_code, &count))
        return;
    pEntry->m_data.m_size = count;
    Plut_Fs()->ReleaseOp(pEntry->m_readOp);
    pEntry->m_readOp = 0;
    pEntry->m_status = kLutClosing;
    Plut_Fs()->CloseAsync(pEntry->m_fh, &pEntry->m_closeOp);
}

// @func 0x00b215f0
// Closing: when the close finishes, build the texture and free the staging slot.
void ProcessClosing(Unk_LutTableMgr* self, Unk_LutEntry* pEntry)
{
    if (!Plut_Fs()->sub_0a495b0(pEntry->m_closeOp, NULL, NULL))
        return;
    Plut_Fs()->ReleaseOp(pEntry->m_closeOp);
    pEntry->m_closeOp = 0;
    pEntry->m_fh = 0;
    pEntry->m_status = kLutLoaded;

    const bool dds = pEntry->m_isDds;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    if (dds) {
        uint32_t memType = 0xe;
        const bool result = CreateDdsTextureFromMemory(pDevice, &pEntry->m_data.m_view, &memType,
                                                       pEntry->m_data.m_pMemory, pEntry->m_data.m_size, 0,
                                                       NULL, NULL, NULL, NULL, &pEntry->m_data.m_texture, 0);
        RECON_ASSERT(result, "result", PLUT_FILE, "ProcessClosing", 0x291);
    } else {
        uint64_t desc[2] = { kLutDesc0, kLutDesc1 };
        sub_0b21d30(pEntry->m_data.m_pMemory);
        Plut_TexInit init = { pEntry->m_data.m_pMemory, 0x80, 0x1000 };
        uint32_t memType = 0xe;
        void* pTex = sub_0b3fe40(pDevice, &memType, desc, &init);
        pEntry->m_data.m_texture = pTex;
        pEntry->m_data.m_view = sub_0b41010(pDevice, pTex, 0x1c);
    }
    FreeLutMemory(self, pEntry->m_data.m_pMemory);
    pEntry->m_data.m_pMemory = NULL;
}

// @func 0x00b212d0
// Update (assert function name 'Update'; called from PreProcessUpdate): advance every entry's load.
void sub_0b212d0(Unk_LutTableMgr* self)
{
    for (int i = 0; i < 8; ++i) {
        Unk_LutEntry& currEntry = self->m_entries[i];
        const int32_t status = currEntry.m_status;
        if (currEntry.m_refCount == 0) {
            RECON_ASSERT(status == kLutFree, "currEntry.m_status == kFree", PLUT_FILE, "Update", 0x1d6);
            continue;
        }
        switch (status) {
        case kLutClosing:
            ProcessClosing(self, &currEntry);
            break;
        case kLutReading:
            sub_0b21570(self, &currEntry);
            break;
        case kLutOpening:
            sub_0b214d0(self, &currEntry);
            break;
        }
    }
}

// @func 0x00b21780
// Split a LUT name: lower-cased copy up to and including ".dds" / ".png" into pOutName, and
// the optional ",minX,maxX,minY,maxY,minZ,maxZ" suffix into the bounds (default +-FLT_MAX).
// Returns whether it is a .dds file.  With the game flag at +0x2e9d the ".png" is upper-cased;
// original bug kept: that write happens before the NULL test.
bool sub_0b21780(const char* name, char* pOutName, float* pBoundsMin, float* pBoundsMax)
{
    char lower[0x100];
    for (uint64_t i = 0; i < 0x100; ++i) {
        const char c = name[i];
        lower[i] = (uint8_t)(c - 'A') < 26 ? (char)(c + 0x20) : c;
        if (!c)
            break;
    }
    lower[0xff] = 0;

    bool isDds;
    char* ext = strstr(lower, ".dds");
    if (ext) {
        isDds = true;
        ext += 4;
    } else {
        ext = strstr(lower, ".png");
        if (*((const uint8_t*)g_1524a70.field_00 + 0x2e9d)) {
            ext[1] = 'P';
            ext[2] = 'N';
            ext[3] = 'G';
            ext += 4;
        } else if (ext) {
            ext += 4;
        } else {
            ext = lower + strlen(lower);
        }
        isDds = false;
    }

    float v[6] = { -3.4028235e38f, 3.4028235e38f, -3.4028235e38f, 3.4028235e38f, -3.4028235e38f, 3.4028235e38f };
    const int n = sscanf(ext, ",%f,%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]);
    *ext = 0;
    if (n != -1 && n != 6) {
        sub_0c84610(6);
        sub_0c84a70("LutTableManager - Failed to extract bounds from string \"%s\".\n", name);
    }
    // w: the original copies the second component (vinsertps of the same register).
    pBoundsMin[0] = v[0];
    pBoundsMin[1] = v[2];
    pBoundsMin[2] = v[4];
    pBoundsMin[3] = v[2];
    pBoundsMax[0] = v[1];
    pBoundsMax[1] = v[3];
    pBoundsMax[2] = v[5];
    pBoundsMax[3] = v[3];
    sub_03e7420(pOutName, "%s", lower);
    return isDds;
}

// @func 0x00b21990
// Add a reference to a LUT, starting an async load for a new one.
void RequestLoadLut(Unk_LutTableMgr* self, const char* name)
{
    char lutName[0x100];
    lutName[0] = 0;
    float boundsMin[4], boundsMax[4];
    const bool isDds = sub_0b21780(name, lutName, boundsMin, boundsMax);
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    const uint32_t nameId = StringToStringId(path, true);

    const int found = Plut_FindEntry(self, nameId);
    if (found >= 0) {
        self->m_entries[found].m_refCount++;
        return;
    }

    const int64_t newEntryIndex = sub_0b21cb0(self);
    RECON_ASSERT(newEntryIndex >= 0, "( newEntryIndex >= 0 ) && \"LutTableManager - cannot find any free entry!\"",
                 PLUT_FILE, "RequestLoadLut", 0x236);
    Unk_LutEntry* e = &self->m_entries[newEntryIndex];
    e->m_fh = 0;
    e->m_openOp = 0;
    e->m_readOp = 0;
    e->m_closeOp = 0;
    e->m_refCount = 1;
    e->m_nameId = nameId;
    e->m_status = kLutOpening;
    e->m_isDds = isDds;
    e->m_data.m_pMemory = AllocateLutMemory(g_1961b70);
    memcpy(e->m_boundsMin, boundsMin, sizeof(boundsMin));
    memcpy(e->m_boundsMax, boundsMax, sizeof(boundsMax));
    g_1524a70.field_28->OpenAsync(path, &e->m_fh, &e->m_openOp, 0, 0);
}

// @func 0x00b21cb0
// First kFree entry, or -1.
int32_t sub_0b21cb0(const Unk_LutTableMgr* self)
{
    for (int i = 0; i < 8; ++i) {
        if (self->m_entries[i].m_status == kLutFree)
            return i;
    }
    return -1;
}

// @func 0x00b21d30
// With the game flag at +0x2e9d: reorder a raw LUT whose texels are stored in 3D Morton order
// (bit k of the coordinate c at index bit 3k + c) into linear z/y/x order, rotating each texel
// right by 8 bits.  Works in a 0x20000-byte scoped temporary.
void sub_0b21d30(uint8_t* pLut)
{
    if (!*((const uint8_t*)g_1524a70.field_00 + 0x2e9d))
        return;
    ScopedTempAllocator temp("", 0, "");
    uint32_t* pOut = new uint32_t[0x8000];
    const uint32_t* pIn = (const uint32_t*)pLut;
    for (uint64_t z = 0; z < 32; ++z) {
        for (uint64_t y = 0; y < 32; ++y) {
            for (uint64_t x = 0; x < 32; ++x) {
                const uint64_t index = (z << 10) + (y << 5) + x;
                const uint32_t i = (uint32_t)index;
                uint32_t c0 = 0, c1 = 0, c2 = 0;
                for (int bit = 4; bit >= 0; --bit) {
                    c0 = (c0 << 1) | ((i >> (3 * bit)) & 1);
                    c1 = (c1 << 1) | ((i >> (3 * bit + 1)) & 1);
                    c2 = (c2 << 1) | ((i >> (3 * bit + 2)) & 1);
                }
                const uint32_t v = pIn[index];
                pOut[(((c2 << 5) + c1) << 5) + c0] = (v >> 8) | (v << 24);
            }
        }
    }
    memcpy(pLut, pOut, 0x20000);
}

// @func 0x00b221a0
// Drop a reference two frames from now (sub_0b22340).
void RequestUnloadLut(Unk_LutTableMgr* self, const char* name)
{
    char lutName[0x100];
    lutName[0] = 0;
    float boundsMin[4], boundsMax[4];
    sub_0b21780(name, lutName, boundsMin, boundsMax);
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    const uint32_t nameId = StringToStringId(path, true);

    const int found = Plut_FindEntry(self, nameId);
    if (found < 0)
        return;
    RECON_ASSERT(self->m_numLutUnloadRequests < kMaxLutUnloadRequests,
                 "m_numLutUnloadRequests < kMaxLutUnloadRequests", PLUT_FILE, "RequestUnloadLut", 0x2c8);
    Unk_LutUnloadRequest& r = self->m_unloadRequests[self->m_numLutUnloadRequests];
    r.m_entryIndex = found;
    r.m_framesLeft = 2;
    self->m_numLutUnloadRequests++;
}

// @func 0x00b22340
// Per frame (GameFramePreRenderUpdate): count down the unload requests; at zero drop the
// reference (freeing the entry at zero) and remove the request by swapping in the last one.
void sub_0b22340(Unk_LutTableMgr* self)
{
    for (int64_t j = 0; j < self->m_numLutUnloadRequests;) {
        if (--self->m_unloadRequests[j].m_framesLeft != 0) {
            ++j;
            continue;
        }
        Unk_LutEntry* e = &self->m_entries[self->m_unloadRequests[j].m_entryIndex];
        if (--e->m_refCount == 0) {
            sub_0b21230(self, e);
            sub_0b210e0(self, e);
        }
        const int64_t last = self->m_numLutUnloadRequests - 1;
        if (j < last) {
            const Unk_LutUnloadRequest t = self->m_unloadRequests[last];
            self->m_unloadRequests[last] = self->m_unloadRequests[j];
            self->m_unloadRequests[j] = t;
        }
        self->m_numLutUnloadRequests--;
    }
}

// @func 0x00b22480
// Is the LUT loaded?
bool sub_0b22480(Unk_LutTableMgr* self, const char* name)
{
    char lutName[0x100];
    lutName[0] = 0;
    float boundsMin[4], boundsMax[4];
    sub_0b21780(name, lutName, boundsMin, boundsMax);
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    const uint32_t nameId = StringToStringId(path, true);
    const int found = Plut_FindEntry(self, nameId);
    return found >= 0 && self->m_entries[found].m_status == kLutLoaded;
}

// @func 0x00b225d0
// Did the LUT fail to load?
bool sub_0b225d0(Unk_LutTableMgr* self, const char* name)
{
    char lutName[0x100];
    lutName[0] = 0;
    float boundsMin[4], boundsMax[4];
    sub_0b21780(name, lutName, boundsMin, boundsMax);
    char path[0x100];
    sub_006dc00(path, "%s/%s", g_1961b70->m_basePath, lutName);
    const uint32_t nameId = StringToStringId(path, true);
    const int found = Plut_FindEntry(self, nameId);
    return found >= 0 && self->m_entries[found].m_status == kLutFailed;
}
