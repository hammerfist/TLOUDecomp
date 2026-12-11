// texture-mgr.cpp
// Original path: shared/src/ndlib/render/interface/texture-mgr.cpp (TU 1298)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/
//   texture-mgr.cpp' in the asserts (unique-cpp-path-string).
// Address range 0x0b043b0 - 0x0b0aef8, 50 functions; all 50 reconstructed here.
// Reconstructed by render-9.
//
// The derived part of the texture manager g_1820740 (Unk_TextureMgr in unk/render.h; the base part is
// texture-mgr-base.cpp, TU 1295).  This TU defines and constructs the object.  It contains:
//   * the VRAM loading path: package-mgr.cpp queues 0x30-byte commands (begin VRAM part, VRAM page) in
//     a ring of 32 under the manager's second spin lock; sub_0b067e0 runs them (at most 5 MiB of pages
//     per call).  A page command walks the package's VRAM item table (ProcessVramChunk2, inlined),
//     copies the bytes into each texture's memory (ConsumeData) and kicks TextureMgrItemEndJob when an
//     item is complete; finished pages go to a second ring that sub_0b048a0 hands back;
//   * TextureMgrItemEndJob: creates the GPU texture (CreateTextureWithSizeLimit or
//     CreatePreTiledTexture) and its view, then FinalizeLoad;
//   * the per-frame update job (KickUpdate / WaitUpdate / TextureMgrUpdateJob) and the render-frame
//     updates (sub_0b0a120, sub_0b0a8e0) that swap the high-mip textures in and out of the views;
//   * statistics and debug helpers.
//
// The three update variants sub_0b07090 (Update0), sub_0b07a90 ('Update1') and Update2 (0xb08610)
// were added by render-27: they share the start (loading commands, slot order, memory check)
// and differ in how high-mip requests are chosen (slot order, dictionary order, recent first).

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/startup.h"          // g_1524a70, g_153d958, Unk_AllocContext, sub_0c7d170, sub_0b3a610
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, sub_0c81070, PushAllocator
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/ndlib-io.h"         // g_1820740, Unk_Package, Unk_StreamingState
#include "unk/level.h"            // g_181a770
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/render.h"
#include "../../../corelib/job/job-system.h"   // sub_0c6a850, sub_0c6abd0, sub_0c6a820, sub_0c6ab40, sub_0c6b160

#define TM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-mgr.cpp"
#define TMB_HEADER ".\\ndlib/render/interface/texture-mgr-base.h"

enum {
    kTextureCUBE = 2,               // [N assert text] texture type 2
    kPviHasLoadedTextureBit = 2,    // [N assert text] m_streamFlags bit 2 (value 4)
};

// The manager object.  Size [I]: last field touched +0x116060; the next .bss object is at 0x19367b0.
uint8_t g_1820740[0x116070] __attribute__((aligned(16)));

static inline Unk_TextureMgr* Tm(void* p)
{
    return (Unk_TextureMgr*)p;
}

// ---------------------------------------------------------------------------------------------
// File-local types (no other TU reads inside them; package-mgr.cpp and data-loading.cpp pass the
// tables as opaque pointers).

// Texture item of a package's VRAM item table ('pTextureItem' [N]).
struct Tm_TextureItem
{
    uint32_t m_00;               // +0x00 [V] item ignored unless 0
    uint8_t  pad_04[4];
    uint64_t m_vramOffset;       // +0x08 [N 'item->m_vramOffset']
    uint32_t m_vramSize;         // +0x10 [N 'pTextureItem->m_vramSize']
    uint32_t m_uid;              // +0x14 [N 'item->m_uid']
    uint32_t m_textureType;      // +0x18 [V] 0 1D, 1 2D, 2 cubemap, 3 3D (ItemEndJob message)
    int32_t  m_format;           // +0x1c [V]
    uint8_t  pad_20[2];
    int8_t   m_variant;          // +0x22 [V] format variant (0 / 0x77 one table, else the other) [I]
    int8_t   m_numArrays;        // +0x23 [V]
    uint32_t m_numMips;          // +0x24 [V]
    uint32_t m_width;            // +0x28 [V]
    uint32_t m_height;           // +0x2c [V]
    uint8_t  pad_30[4];
    uint32_t m_streamFlags;      // +0x34 [N] bit 0 pre-tiled high mip allowed [I], bit 1 pre-tiled,
                                 //       bit 2 kPviHasLoadedTextureBit, bit 3 texture to finish
    union {
        const char*        m_pTextureFileName;   // +0x38 [N] before the texture is added
        Unk_LoadedTexture* m_pLoadedTexture;     // +0x38 [V] after AddTexture
    };
};

struct Tm_VramEntry              // entry of the item table; the texture item is at +0x20 [V 0xb04c70]
{
    uint8_t        pad_00[0x20];
    Tm_TextureItem m_item;
};

struct Tm_VramItemTable          // 'loadState.m_pVramItemTable' [N]
{
    uint32_t      m_count;       // +0x00 [V]
    uint32_t      pad_04;
    Tm_VramEntry* m_items[1];    // +0x08 [V] m_count entries
};

// Loading command, 0x30 bytes [V 0xb04a20, 0xb04b2c].
struct Unk_TexMgrCmd
{
    int32_t m_type;                          // +0x00 [V] 1 begin VRAM part, 2 VRAM page
    uint8_t pad_04[4];
    bool  (*m_fn)(Unk_TexMgrCmd* pCmd);      // +0x08 [V] returns false to be run again
    union {
        struct {
            Unk_Package*      m_pPackage;     // +0x10
            Tm_VramItemTable* m_pVramTable;   // +0x18
            uint8_t           m_unused[0x10]; // +0x20 never written (copied uninitialised)
        } m_begin;
        struct {
            void*          m_pPage;          // +0x10 page handed back when done
            uint32_t       m_pageSize;       // +0x18
            uint32_t       m_pageOffset;     // +0x1c
            uint32_t       m_offset;         // +0x20 VRAM offset of the bytes still to process
            uint32_t       m_size;           // +0x24 bytes still to process
            const uint8_t* m_pData;          // +0x28
        } m_page;
    };
};
static_assert(sizeof(Unk_TexMgrCmd) == 0x30, "Unk_TexMgrCmd size");

// 'loadState' [N]: state of the VRAM part being loaded (.bss 0x19367b0, 0x19 bytes cleared).
struct Tm_LoadState
{
    Unk_Package*      m_pPackage;            // +0x00 [V]
    Tm_VramItemTable* m_pVramItemTable;      // +0x08 [N]
    uint32_t          m_itemIndex;           // +0x10 [V]
    uint32_t          m_expectedVramOffset;  // +0x14 [N]
    bool              m_missingFileInfo;     // +0x18 [V] set by ItemEndJob when sub_0ac92a0 fails
};

// Ring of finished pages (.bss 0x19367d0).
struct Tm_PageQueue
{
    Unk_SpinLock m_lock;      // +0x00
    int32_t      m_head;      // +0x20
    int32_t      m_tail;      // +0x24
    int32_t      m_count;     // +0x28
    uint8_t      pad_2c[4];
    void**       m_data;      // +0x30
    int32_t      m_capacity;  // +0x38
};

// Debug colour returned by sub_0b0aba0 (four bytes).
struct Tm_Color
{
    uint8_t m_r, m_g, m_b, m_a;
    Tm_Color(uint32_t v) : m_r((uint8_t)v), m_g((uint8_t)(v >> 8)), m_b((uint8_t)(v >> 16)), m_a((uint8_t)(v >> 24)) {}
};

// The static Unk_StreamingState of KickUpdate is constructed by its reset [V 0xb06609].
struct Tm_StreamingState : Unk_StreamingState
{
    Tm_StreamingState() { sub_0a5a6a0(); }
};

// TU statics, all accessed rip-relative.
static Tm_LoadState       s_loadState;           // 0x19367b0
static Tm_PageQueue       s_donePages;           // 0x19367d0
static void*              s_donePageStorage[0x20];   // 0x1936810
static Unk_JobNameRecord  s_updateJobRecord;     // 0x1936910
static Unk_JobNameRecord  s_packageJobRecord;    // 0x1936978
static uint64_t           s_maxOrderTicks;       // 0x1936990 [V] sub_0b06a90 worst time
static bool               s_1936998;             // 0x1936998 [V] read by sub_0b0a8e0, never set here
static Unk_JobNameRecord  s_itemEndJobRecord;    // 0x19369f8

// ---------------------------------------------------------------------------------------------
// Inline helpers.

// Bit sets of 0x2000 bits (inlined iteration: blsi / lzcnt).
static inline int64_t Tm_LowestIndex(uint64_t word, uint64_t base)
{
    return (int64_t)((base | 63) - (uint64_t)__builtin_clzll(word & (0 - word)));
}

static inline int64_t Tm_FirstSet(const uint64_t* bits)
{
    for (uint32_t w = 0; w <= 0x7f; ++w)
        if (bits[w])
            return Tm_LowestIndex(bits[w], (uint64_t)w << 6);
    return -1;
}

static inline int64_t Tm_NextSet(const uint64_t* bits, int64_t index)
{
    uint64_t w = (uint64_t)index >> 6;
    const uint64_t bit = 1ull << (index & 63);
    const uint64_t rest = bits[w] & ~((bit - 1) | bit);
    if (rest)
        return Tm_LowestIndex(rest, (uint64_t)index);
    for (++w; w <= 0x7f; ++w)
        if (bits[w])
            return Tm_LowestIndex(bits[w], w << 6);
    return -1;
}

static inline uint64_t Tm_Rdtsc()
{
    return __builtin_ia32_rdtsc();
}

// INFERRED: tick count to milliseconds as texture-streamer.cpp does it [V 0xb09bf1..0xb09cc3].
static inline float Tm_TicksToMs(uint64_t ticks, uint64_t freq)
{
    return ((float)(ticks / freq) + (float)(ticks % freq) / (float)freq) * 1000.0f;
}

static inline void Tm_AddTime(Unk_TexMgrTimeStat* pStat, float ms)
{
    pStat->m_min = ms < pStat->m_min ? ms : pStat->m_min;
    pStat->m_max = ms > pStat->m_max ? ms : pStat->m_max;
    ++pStat->m_count;
    pStat->m_sum += ms;
    pStat->m_avg = (float)(pStat->m_sum / (double)pStat->m_count);
}

// Texture format -> ndgi format (inlined into the two create functions; out-of-line copy
// sub_0b04590).  Formats 1..0x66 are already ndgi formats.
static inline int32_t Tm_ConvertFormat(int32_t format, uint8_t variant)
{
    if (format > 0 && (uint32_t)format < 0x67)
        return format;
    if (variant == 0x77 || variant == 0) {
        switch (format) {
        case 0x600aae4: return 0x47;
        case 0x700aae4: return 0x4a;
        case 0x800aae4: return 0x4d;
        case 0x1a00aae4: return 0xa;
        case 0x500aa1b: return 0x57;
        case 0x500aa93: return 0x1c;
        }
    } else {
        switch (format) {
        case 0x600aae4: return 0x48;
        case 0x700aae4: return 0x4b;
        case 0x800aae4: return 0x4e;
        case 0x1a00aae4: return 0xa;
        case 0x500aa1b: return 0x5b;
        case 0x500aa93: return 0x1d;
        }
    }
    // UNRESOLVED: one path compares with 0x500aae4 before this trap without using the result
    // [V 0xb04640]: probably a case whose body is the same as the default.
    RECON_TRAP();
    return 0;
}

static inline const char* Tm_TextureTypeName(uint32_t type)
{
    switch (type) {
    case 0: return "1D";
    case 1: return "2D";
    case 2: return "cubemap";
    case 3: return "3D";
    }
    return "an unknown";
}

// ValidateOwnership (texture-mgr-base.h line 0xd8, inlined; reads g_1820740 through the GOT).
static inline void Tm_ValidateOwnership(const Unk_LoadedTexture* pLoadedTexture)
{
    const Unk_LoadedTexture* m_textures = Tm(g_1820740)->m_textures;
    RECON_ASSERT(m_textures <= pLoadedTexture && pLoadedTexture < m_textures + kMaxLoadedTextures,
                 "m_textures <= pLoadedTexture && pLoadedTexture < m_textures + kMaxLoadedTextures",
                 TMB_HEADER, "ValidateOwnership", 0xd8);
}

// Ring push of a command under the manager's command lock (inlined at 0xb049e0 and 0xb04aee).
static inline Unk_TexMgrCmd* Tm_LockedPushCmd(Unk_TextureMgr* self)
{
    int32_t i = self->m_cmdTail;
    ++self->m_cmdCount;
    int32_t next = i + 1;
    self->m_cmdTail = next == self->m_cmdCapacity ? 0 : next;
    return &self->m_cmdData[i];
}

static inline uint32_t Tm_GetDeviceFlag(uint32_t offset)
{
    return *(const uint32_t*)((const uint8_t*)&g_1524a70 + offset);   // g_1524a70 +0xb0 / +0xb8 [V]
}

static inline bool Tm_StreamingEnabled()
{
    return ((const uint8_t*)g_1524a70.field_00)[0x2e21] != 0;   // game interface +0x2e21 [V] [I role]
}

// @func 0x00b043b0 sym=_ZL11sub_0b043b0PcmPKcz
// @func 0x00b04470 sym=_ZL11sub_0b04470PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b043b0, sub_0b04470)

// @func 0x00b04590
// Out-of-line copy of the format conversion (caller: UpdateStreamingState).
int32_t sub_0b04590(int32_t format, uint8_t variant)
{
    return Tm_ConvertFormat(format, variant);
}

// @func 0x00b04680
// Init: the base Init, then this part's state.
void sub_0b04680(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    sub_0aff700(pTexMgr);
    self->m_pUpdateCounter = NULL;
    self->m_1015c8 = 0;
    self->m_freeMemory = 0;
    memset(self->m_101bf0, 0, sizeof(self->m_101bf0));
    self->m_109bf8[0] = 0;
    self->m_109bf8[1] = 0;
    self->m_109bf8[2] = 0;
    self->m_1015b8 = 0x2000000;
    sub_0b43d30(self->m_lastFrame, 0x2000);
    memset(self->m_recent, 0, 0x4414);   // m_recent .. m_11602c
    self->m_11602c = -1;
    self->m_updateMode = 2;
}

// @func 0x00b04730
// Shutdown of the base part under allocator context 8.
void sub_0b04730(void* pTexMgr)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    sub_0b014f0(pTexMgr);
    PopAllocator();
}

// @func 0x00b04770
// Queue a loading command (no callers in the image).
void sub_0b04770(void* pTexMgr, const Unk_TexMgrCmd* pCmd)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    *Tm_LockedPushCmd(self) = *pCmd;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
}

// @func 0x00b04830
// True while loading commands are queued.
bool sub_0b04830(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    const int32_t count = self->m_cmdCount;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    return count != 0;
}

// @func 0x00b048a0
// Hand back up to max finished pages; returns their number.
uint32_t sub_0b048a0(void** pOut, uint32_t max)
{
    Unk_SpinLockAcquire(&s_donePages.m_lock.m_word);
    uint32_t n = (uint32_t)s_donePages.m_count;
    if (n >= max)
        n = max;
    for (uint32_t i = 0; i < n; ++i) {
        pOut[i] = s_donePages.m_data[s_donePages.m_head];
        const int32_t next = s_donePages.m_head + 1;
        s_donePages.m_head = next - (next < s_donePages.m_capacity ? 0 : s_donePages.m_capacity);
        --s_donePages.m_count;
    }
    Unk_SpinLockRelease(&s_donePages.m_lock.m_word);
    return n;
}

// @func 0x00b04a60
// Command 1: start loading a VRAM part.
static bool sub_0b04a60(Unk_TexMgrCmd* pCmd)
{
    s_loadState.m_expectedVramOffset = 0;
    s_loadState.m_pPackage = pCmd->m_begin.m_pPackage;
    s_loadState.m_pVramItemTable = pCmd->m_begin.m_pVramTable;
    s_loadState.m_itemIndex = 0;
    return true;
}

// @func 0x00b04980
// Queue command 1 for a package's VRAM item table.
bool sub_0b04980(Unk_Package* pPackage, void* pVramTable)
{
    Unk_TextureMgr* self = Tm(g_1820740);
    Unk_TexMgrCmd cmd;   // bytes +0x20..+0x2f stay uninitialised, as in the original [V 0xb04a36]
    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    Unk_TexMgrCmd* p = Tm_LockedPushCmd(self);
    cmd.m_type = 1;
    cmd.m_fn = sub_0b04a60;
    cmd.m_begin.m_pPackage = pPackage;
    cmd.m_begin.m_pVramTable = (Tm_VramItemTable*)pVramTable;
    *p = cmd;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    return true;
}

// @func 0x00b04f80
// ConsumeData [N assert function]: copy length bytes at offset of a texture item into the item's
// texture memory, adding the loaded texture on the first chunk.  Returns false (only when
// allowFailure) when the memory cannot be allocated; ten such failures arm a countdown.
bool Unk_TextureMgr::ConsumeData(Unk_Package* pPackage, void* pItem, uint32_t offset, const uint8_t* pData,
                                 uint32_t length, bool allowFailure)
{
    Tm_TextureItem* pTextureItem = (Tm_TextureItem*)pItem;
    if (pTextureItem->m_00 != 0)
        return true;
    sub_0b3a610();   // result unused [V 0xb04fb7]
    Unk_LoadedTexture* pLoadedTexture;
    uint32_t flags = pTextureItem->m_streamFlags;
    if (flags & (1 << kPviHasLoadedTextureBit)) {
        pLoadedTexture = pTextureItem->m_pLoadedTexture;
    } else {
        pLoadedTexture = FindTextureById(this, pTextureItem->m_uid, true);
        if (pLoadedTexture != NULL) {
            flags = pTextureItem->m_streamFlags | (1 << kPviHasLoadedTextureBit);
        } else {
            Unk_LoadedTexture desc;
            sub_0b04330(&desc);
            sub_0c6b160(m_d14c8, 0, 0);
            void* texMemory;
            if (!(pTextureItem->m_streamFlags & 2)) {
                Unk_AllocContext ctx;
                ctx.field_00 = 0x30;
                texMemory = sub_0c812c0(pTextureItem->m_vramSize, &ctx, 0x80);
            } else if (allowFailure) {
                Unk_AllocContext ctx;
                ctx.field_00 = 0xe;
                Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
                // Allocator slot +0x50: same argument shape as slot +0x48 (texture-streamer.cpp).
                typedef void* (*AllocFn)(Unk_Allocator*, uint32_t, uint32_t, const char*, uint32_t, const char*);
                texMemory = ((AllocFn)pAlloc->vtbl->slot_50[0])(pAlloc, pTextureItem->m_vramSize, 0x4000, "", 0, "");
                if (texMemory == NULL) {
                    int32_t countdown = m_failCountdown;
                    if (countdown == 0) {
                        m_failedSize = pTextureItem->m_vramSize;
                        countdown = 10;
                        m_failCountdown = 10;
                    }
                    m_failCountdown = countdown - 1;
                    return false;
                }
                m_failCountdown = 0;
            } else {
                Unk_AllocContext ctx;
                ctx.field_00 = 0xe;
                texMemory = sub_0c812c0(pTextureItem->m_vramSize, &ctx, 0x4000);
                if (texMemory == NULL) {
                    RECON_ASSERT_FAIL("texMemory", TM_FILE, "ConsumeData", "", 0x2ba);
                    texMemory = NULL;
                }
            }
            RECON_ASSERT(pTextureItem->m_pTextureFileName, "pTextureItem->m_pTextureFileName", TM_FILE,
                         "ConsumeData", 0x2c2);
            Unk_AllocContext nameCtx;
            nameCtx.field_00 = 8;
            desc.m_fileName = sub_0b3aa30(pTextureItem->m_pTextureFileName, &nameCtx);
            Unk_AllocContext pkgCtx;
            pkgCtx.field_00 = 8;
            desc.m_20 = sub_0b3aa30(pPackage->field_0c4, &pkgCtx);
            desc.m_refCount = 1;
            desc.m_inTable = 1;
            desc.m_uid = pTextureItem->m_uid;
            desc.m_28 = (uint64_t)texMemory;
            desc.m_30 = offset;                       // 'm_startOffset' [N]
            desc.m_34 = pTextureItem->m_vramSize;
            const uint32_t generation = sub_0ac95a0(&g_17aaa40);
            UnGuardedFindTextureIndexAndDictionary(&g_17aaa40, &desc.m_60, &desc.m_58, &desc.m_50, desc.m_uid,
                                                   generation);
            sub_0ac9630(&g_17aaa40);
            pLoadedTexture = AddTexture(this, &desc);
            flags = pTextureItem->m_streamFlags | (1 << kPviHasLoadedTextureBit) | 8;
        }
        pTextureItem->m_streamFlags = flags;
        pTextureItem->m_pLoadedTexture = pLoadedTexture;
    }
    RECON_ASSERT(flags & (1 << kPviHasLoadedTextureBit),
                 "(pTextureItem->m_streamFlags & (1<<kPviHasLoadedTextureBit))", TM_FILE, "ConsumeData", 0x2fc);
    RECON_ASSERT(pLoadedTexture, "pLoadedTexture", TM_FILE, "ConsumeData", 0x2fd);
    if ((pTextureItem->m_streamFlags & 8) && pLoadedTexture->m_28 != 0) {
        RECON_ASSERT((int32_t)offset >= (int32_t)pLoadedTexture->m_30, "offset >= pLoadedTexture->m_startOffset",
                     TM_FILE, "ConsumeData", 0x301);
        RECON_ASSERT(offset + length <= pLoadedTexture->m_30 + pTextureItem->m_vramSize,
                     "offset + length <= pLoadedTexture->m_startOffset + pTextureItem->m_vramSize", TM_FILE,
                     "ConsumeData", 0x302);
        memcpy((uint8_t*)pLoadedTexture->m_28 + (int32_t)(offset - pLoadedTexture->m_30), pData, (int32_t)length);
    }
    return true;
}

// Kick TextureMgrItemEndJob for one item (inline code, also emitted as sub_0b063c0).
static inline void Tm_KickItemEndJob(Unk_TextureMgr* self, Tm_TextureItem* pItem)
{
    Unk_JobArray* pArray = sub_0c6a850(1, 0, 0, 0, 7, 0x3e);
    Unk_JobDesc desc;
    desc.field_00 = TextureMgrItemEndJob;
    desc.field_08 = (uint64_t)pItem;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    desc.field_10[0] = (uint64_t)self->m_d14c8;
    sub_0c6abd0(pArray, &desc, 1);
    sub_0c6a820(self->m_d14c8, (int64_t)__sync_fetch_and_add(&self->m_d14c8->field_20, 1) + 1);
    sub_0c6ab40(pArray);
}

// ProcessVramChunk2 [N assert function] (inlined): feed size bytes at VRAM offset 'offset' to the
// items of the current table.  Returns false when ConsumeData fails; *pProcessed is then the number
// of bytes consumed.
static inline bool Tm_ProcessVramChunk2(const uint8_t* pData, uint32_t offset, uint32_t size, uint32_t* pProcessed)
{
    RECON_ASSERT(s_loadState.m_expectedVramOffset == offset, "loadState.m_expectedVramOffset == offset", TM_FILE,
                 "ProcessVramChunk2", 0x1b9);
    s_loadState.m_expectedVramOffset += size;
    RECON_ASSERT(s_loadState.m_pVramItemTable, "loadState.m_pVramItemTable", TM_FILE, "ProcessVramChunk2", 0x1c5);
    if (size == 0)
        return true;
    const uint32_t end = offset + size;
    uint32_t curVramOffset = offset;
    Tm_TextureItem* item = &s_loadState.m_pVramItemTable->m_items[s_loadState.m_itemIndex]->m_item;
    while (curVramOffset < end && item->m_vramOffset < end) {
        uint32_t itemOffset = curVramOffset - (uint32_t)item->m_vramOffset;
        int32_t itemBytes = (int32_t)(end - curVramOffset);
        const int32_t avail = (int32_t)((uint32_t)item->m_vramOffset - curVramOffset + item->m_vramSize);
        if (avail <= itemBytes)
            itemBytes = avail;
        if (!Tm(g_1820740)->ConsumeData(s_loadState.m_pPackage, item, itemOffset, pData + (curVramOffset - offset),
                                        itemBytes, true)) {
            *pProcessed = curVramOffset - offset;
            s_loadState.m_expectedVramOffset += *pProcessed - size;
            return false;
        }
        itemOffset += itemBytes;
        RECON_ASSERT(itemOffset <= item->m_vramSize, "itemOffset + itemBytes <= item->m_vramSize", TM_FILE,
                     "ProcessVramChunk2", 0x214);
        curVramOffset += itemBytes;
        if (itemOffset >= item->m_vramSize) {
            Tm_KickItemEndJob(Tm(g_1820740), item);
            ++s_loadState.m_itemIndex;
            if (s_loadState.m_itemIndex >= s_loadState.m_pVramItemTable->m_count)
                break;
            item = &s_loadState.m_pVramItemTable->m_items[s_loadState.m_itemIndex]->m_item;
            RECON_ASSERT(curVramOffset <= item->m_vramOffset, "curVramOffset <= item->m_vramOffset", TM_FILE,
                         "ProcessVramChunk2", 0x22d);
            curVramOffset = (uint32_t)item->m_vramOffset;
        }
    }
    return true;
}

// @func 0x00b04b70
// RunProcessVramPageCmd [N assert function]: command 2.  When the page is consumed it goes to the
// finished-page ring; otherwise the command keeps the remaining bytes and is run again.
// INFERRED: the item end job descriptor here leaves +0x30 / +0x38 unwritten [V 0xb04da1]; the
// shared inline above writes them (no effect on the job).
static bool RunProcessVramPageCmd(Unk_TexMgrCmd* pCmd)
{
    const uint32_t offset = pCmd->m_page.m_offset;
    const uint32_t size = pCmd->m_page.m_size;
    uint32_t processed = 0;
    if (Tm_ProcessVramChunk2(pCmd->m_page.m_pData, offset, size, &processed)) {
        void* pPage = pCmd->m_page.m_pPage;
        Unk_SpinLockAcquire(&s_donePages.m_lock.m_word);
        const int32_t i = s_donePages.m_tail;
        ++s_donePages.m_count;
        const int32_t next = i + 1;
        s_donePages.m_tail = next == s_donePages.m_capacity ? 0 : next;
        s_donePages.m_data[i] = pPage;
        Unk_SpinLockRelease(&s_donePages.m_lock.m_word);
        return true;
    }
    pCmd->m_page.m_size = size - processed;
    pCmd->m_page.m_offset = offset + processed;
    pCmd->m_page.m_pData = (const uint8_t*)pCmd->m_page.m_pPage + pCmd->m_page.m_pageSize - (size - processed);
    RECON_ASSERT(size != processed, "size != 0", TM_FILE, "RunProcessVramPageCmd", 0x24a);
    return false;
}

// @func 0x00b04a90
// Queue command 2 for one VRAM page.
void sub_0b04a90(void* pPage, uint32_t size, uint32_t offset)
{
    Unk_TextureMgr* self = Tm(g_1820740);
    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    Unk_TexMgrCmd* p = Tm_LockedPushCmd(self);
    p->m_type = 2;
    p->m_fn = RunProcessVramPageCmd;
    p->m_page.m_pPage = pPage;
    p->m_page.m_pageSize = size;
    p->m_page.m_pageOffset = offset;
    p->m_page.m_offset = offset;
    p->m_page.m_size = size;
    p->m_page.m_pData = (const uint8_t*)pPage;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
}

// @func 0x00b04f60
// The VRAM part is complete: clear the load state.
void sub_0b04f60(void)
{
    s_loadState.m_pPackage = NULL;
    s_loadState.m_pVramItemTable = NULL;
    s_loadState.m_itemIndex = 0;
    s_loadState.m_expectedVramOffset = 0;
    s_loadState.m_missingFileInfo = false;
}

static inline void Tm_CreateView(Unk_LoadedTexture* pTex, void** ppTexture, Unk_GfxDevice* pDevice)
{
    void* texture = *ppTexture;
    sub_0b40af0(&pTex->m_view, pDevice, texture, sub_0b3fa80(ppTexture)->m_format, 0);
}

// @func 0x00b05390
// Job entry: create the texture of a completely loaded item, then FinalizeLoad.  Streamed textures
// (game interface flag +0x2e21 and a file location) get their base texture in m_volume (the high
// mip is streamed into m_texture later); the others get it in m_texture.
void TextureMgrItemEndJob(uint64_t arg)
{
    Tm_TextureItem* pTextureItem = (Tm_TextureItem*)arg;
    if (pTextureItem->m_00 != 0 || !(pTextureItem->m_streamFlags & 8))
        return;
    RECON_ASSERT(pTextureItem->m_streamFlags & (1 << kPviHasLoadedTextureBit),
                 "pTextureItem->m_streamFlags & (1<<kPviHasLoadedTextureBit)", TM_FILE, "ItemEndJob", 0x31c);
    Unk_LoadedTexture* pLoadedTexture = pTextureItem->m_pLoadedTexture;
    RECON_ASSERT(pLoadedTexture, "pLoadedTexture", TM_FILE, "ItemEndJob", 0x31f);
    Tm_ValidateOwnership(pLoadedTexture);
    pTextureItem->m_streamFlags &= ~8u;
    const uint32_t type = pTextureItem->m_textureType;
    if (type - 1 <= 1) {
        Unk_TexFileDesc fileDesc;
        fileDesc.m_pPackage = NULL;
        fileDesc.m_pInfo = NULL;
        fileDesc.m_fh = 0;
        fileDesc.m_14 = -1;
        const int32_t flagB0 = (int32_t)Tm_GetDeviceFlag(0xb0);
        const int32_t flagB8 = (int32_t)Tm_GetDeviceFlag(0xb8);
        Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
        const bool streaming = Tm_StreamingEnabled();
        pLoadedTexture->m_58 = 0;
        pLoadedTexture->m_50 = 0;
        Tm_TextureItem* it = pTextureItem;
        if (!(it->m_streamFlags & 2)) {
            if (streaming && sub_0ac92a0(&g_17aaa40, (Unk_TexDictFindResult*)&fileDesc, pLoadedTexture->m_uid)) {
                CreateTextureWithSizeLimit(&pLoadedTexture->m_volume, 0x20, pLoadedTexture, it->m_textureType,
                                           it->m_format, it->m_variant, it->m_numMips, it->m_numArrays, it->m_width,
                                           it->m_height, it->m_vramSize);
                Tm_CreateView(pLoadedTexture, &pLoadedTexture->m_volume, pDevice);
                pLoadedTexture->m_58 = *(const uint32_t*)(fileDesc.m_pPackage + 0x144);
                pLoadedTexture->m_50 = fileDesc.m_pInfo->m_offset;
            } else {
                CreateTextureWithSizeLimit(&pLoadedTexture->m_texture, 0x1000, pLoadedTexture, it->m_textureType,
                                           it->m_format, it->m_variant, it->m_numMips, it->m_numArrays, it->m_width,
                                           it->m_height, it->m_vramSize);
                Tm_CreateView(pLoadedTexture, &pLoadedTexture->m_texture, pDevice);
            }
        } else if (!streaming) {
            CreatePreTiledTexture(&pLoadedTexture->m_texture, pLoadedTexture, it->m_textureType, it->m_format,
                                  it->m_variant, it->m_numMips, it->m_numArrays, it->m_width, it->m_height,
                                  it->m_vramSize);
            Tm_CreateView(pLoadedTexture, &pLoadedTexture->m_texture, pDevice);
        } else if (flagB0 >= 0x31 && flagB8 >= 0x1f && (it->m_streamFlags & 1)) {
            CreatePreTiledTexture(&pLoadedTexture->m_texture, pLoadedTexture, it->m_textureType, it->m_format,
                                  it->m_variant, it->m_numMips, it->m_numArrays, it->m_width, it->m_height,
                                  it->m_vramSize);
            Tm_CreateView(pLoadedTexture, &pLoadedTexture->m_texture, pDevice);
            const uint32_t keep = sub_0b00320(g_1820740, pLoadedTexture->m_uid);
            if (keep != 0) {
                const uint32_t numMips = sub_0b43cc0(&pLoadedTexture->m_view);
                if (numMips != 0)
                    sub_0b43c50(&pLoadedTexture->m_view, keep < numMips ? keep : numMips, numMips);
            }
        } else {
            CreatePreTiledTexture(&pLoadedTexture->m_volume, pLoadedTexture, it->m_textureType, it->m_format,
                                  it->m_variant, it->m_numMips, it->m_numArrays, it->m_width, it->m_height,
                                  it->m_vramSize);
            Tm_CreateView(pLoadedTexture, &pLoadedTexture->m_volume, pDevice);
            if (sub_0ac92a0(&g_17aaa40, (Unk_TexDictFindResult*)&fileDesc, pLoadedTexture->m_uid)) {
                pLoadedTexture->m_50 = fileDesc.m_pInfo->m_offset;
                pLoadedTexture->m_58 = *(const uint32_t*)(fileDesc.m_pPackage + 0x144);
            } else {
                s_loadState.m_missingFileInfo = true;
            }
        }
    } else {
        RECON_ASSERTF(false, NULL, TM_FILE, "ItemEndJob", 0x386, "Can't handle %s texture format (0x%04x) for %s\n",
                      Tm_TextureTypeName(type), type, pLoadedTexture->m_fileName);
    }
    if (!(pTextureItem->m_streamFlags & 2)) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = 0x30;
        sub_0c7e290(&ctx);
        if (pLoadedTexture->m_28 != 0)
            sub_0c81070((void*)pLoadedTexture->m_28);
    }
    pLoadedTexture->m_28 = 0;
    FinalizeLoad(g_1820740, pLoadedTexture);
}

// @func 0x00b05940
// CreatePreTiledTexture with the parameters of a texture item.
void sub_0b05940(void** ppOut, const Unk_LoadedTexture* pTexture, const void* pItem)
{
    const Tm_TextureItem* it = (const Tm_TextureItem*)pItem;
    CreatePreTiledTexture(ppOut, pTexture, it->m_textureType, it->m_format, it->m_variant, it->m_numMips,
                          it->m_numArrays, it->m_width, it->m_height, it->m_vramSize);
}

// @func 0x00b059a0
// CreateTextureWithSizeLimit with the parameters of a texture item.
void sub_0b059a0(void** ppOut, uint32_t sizeLimit, const Unk_LoadedTexture* pTexture, const void* pItem)
{
    const Tm_TextureItem* it = (const Tm_TextureItem*)pItem;
    CreateTextureWithSizeLimit(ppOut, sizeLimit, pTexture, it->m_textureType, it->m_format, it->m_variant,
                               it->m_numMips, it->m_numArrays, it->m_width, it->m_height, it->m_vramSize);
}

static inline void Tm_AssertPowerOfTwo(const Unk_LoadedTexture* pTexture, uint32_t baseW, uint32_t baseH,
                                       const char* func, uint32_t lineW)
{
    RECON_ASSERTF(((baseW - 1) & baseW) == 0, "((baseW - 1) & baseW) == 0", TM_FILE, func, lineW,
                  "%s has a non-power-of-two width!", pTexture->m_fileName);
    RECON_ASSERTF(((baseH - 1) & baseH) == 0, "((baseH - 1) & baseH) == 0", TM_FILE, func, lineW + 1,
                  "%s has a non-power-of-two height!", pTexture->m_fileName);
}

// Texture descriptor: width, height, mips, arrays and format packed in the first word; the second
// is a constant that differs for cube maps [V 0xb062c0..0xb0631a].
static inline void Tm_PackDesc(uint64_t* pDesc, uint32_t width, uint32_t height, uint32_t numMips,
                               uint32_t numArrays, uint32_t format, uint32_t textureType)
{
    pDesc[0] = (uint64_t)(uint16_t)width | (uint64_t)(uint32_t)(height << 16) | ((uint64_t)(numMips & 0xff) << 32) |
               ((uint64_t)(numArrays & 0xff) << 40) | ((uint64_t)format << 48);
    pDesc[1] = textureType == kTextureCUBE ? 0x4000800010001ull : 0x800010001ull;
}

// @func 0x00b05a10
// CreateTextureWithSizeLimit [N assert function].  Up to 6 mips are kept unless the debug flag
// g_181a770 +0x758 is set or at least 128 MiB of texture memory is free; then more of the top mips
// are dropped while both sides exceed sizeLimit.  The texture is created from the kept sub-resources
// and stored in *ppOut under the manager's access lock.
void CreateTextureWithSizeLimit(void** ppOut, uint32_t sizeLimit, const Unk_LoadedTexture* pTexture,
                                uint32_t textureType, int32_t format, int32_t variant, uint32_t numMips,
                                uint32_t numArrays, uint32_t width, uint32_t height, uint32_t size)
{
    const uint32_t fmt = (uint32_t)Tm_ConvertFormat(format, (uint8_t)variant);
    sub_0b28580(fmt);   // result unused [V 0xb05b64]
    RECON_ASSERT(textureType != kTextureCUBE || numArrays == 6, "(textureType != kTextureCUBE) || (numArrays == 6)",
                 TM_FILE, "CreateTextureWithSizeLimit", 0x3a8);
    RECON_ASSERT(numMips <= 16, "numMips <= 16", TM_FILE, "CreateTextureWithSizeLimit", 0x3a9);
    const bool blockCompressed = fmt - 0x46 <= 0xd;
    if (blockCompressed)
        Tm_AssertPowerOfTwo(pTexture, width, height, "CreateTextureWithSizeLimit", 0x3ad);

    const uint32_t numAll = numArrays * numMips;
    Unk_SubResDesc subRes[numAll];
    for (uint32_t i = 0; i < numAll; ++i) {
        subRes[i].m_data = NULL;
        subRes[i].m_rowPitch = 0;
        subRes[i].m_slicePitch = 0;
    }
    CreateSubResDescription(subRes, numArrays, numMips, width, height, fmt, (const void*)pTexture->m_28, size);

    const int64_t freeMemory = sub_0b346a0();
    uint32_t numKept = numMips < 6 ? numMips : 6;
    if (g_181a770[0x758])
        numKept = numMips;
    if (freeMemory >= 0x8000000)
        numKept = numMips;
    uint32_t skip = numMips - numKept;
    if (sizeLimit < width && sizeLimit < height) {
        uint32_t dropW = 0;
        uint32_t dropH = 0;
        if ((width >> skip) > sizeLimit)
            dropW = __builtin_popcount((width >> skip) / sizeLimit - 1);
        if ((height >> skip) > sizeLimit)
            dropH = __builtin_popcount((height >> skip) / sizeLimit - 1);
        const uint32_t drop = dropW < dropH ? dropW : dropH;
        numKept -= numKept > drop ? drop : numKept - 1;
        skip = numMips - numKept;
    }

    const uint32_t numUsed = numKept * numArrays;
    Unk_SubResDesc used[numUsed];
    for (uint32_t i = 0; i < numUsed; ++i) {
        used[i].m_data = NULL;
        used[i].m_rowPitch = 0;
        used[i].m_slicePitch = 0;
    }
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    uint32_t w = width >> skip;
    uint32_t h = height >> skip;
    if (blockCompressed) {
        w = w > 4 ? w : 4;
        h = h > 4 ? h : 4;
    }
    uint64_t desc[2];
    Tm_PackDesc(desc, w, h, numKept, numArrays, fmt, textureType);
    for (uint32_t a = 0, src = skip, dst = 0; a != numArrays && numKept != 0; ++a, src += numMips, dst += numKept)
        for (uint32_t m = 0; m < numKept; ++m)
            used[dst + m] = subRes[src + m];

    void* texture = NULL;
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    // UNRESOLVED: r9 (sixth argument) is not set at this call [V 0xb05f75]; NULL passed here.
    sub_0b3fae0(&texture, pDevice, &ctx, desc, used, NULL);
    sub_0b2dbb0((uint64_t*)&texture, pTexture->m_fileName);
    Unk_TextureMgr* self = Tm(g_1820740);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    *ppOut = texture;
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// @func 0x00b05ff0
// Tail call: free texture memory (no callers).
int64_t sub_0b05ff0(void)
{
    return sub_0b346a0();
}

// @func 0x00b06000
// CreatePreTiledTexture [N assert function]: the data is already tiled; all mips are kept.
void CreatePreTiledTexture(void** ppOut, const Unk_LoadedTexture* pTexture, uint32_t textureType, int32_t format,
                           int32_t variant, uint32_t numMips, uint32_t numArrays, uint32_t width, uint32_t height,
                           uint32_t size)
{
    const uint32_t fmt = (uint32_t)Tm_ConvertFormat(format, (uint8_t)variant);
    sub_0b28580(fmt);   // result unused [V 0xb0612f]
    RECON_ASSERT(textureType != kTextureCUBE || numArrays == 6, "(textureType != kTextureCUBE) || (numArrays == 6)",
                 TM_FILE, "CreatePreTiledTexture", 0x413);
    RECON_ASSERT(numMips <= 16, "numMips <= 16", TM_FILE, "CreatePreTiledTexture", 0x414);
    if (fmt - 0x46 <= 0xd) {
        Tm_AssertPowerOfTwo(pTexture, width, height, "CreatePreTiledTexture", 0x418);
        width = width > 4 ? width : 4;
        height = height > 4 ? height : 4;
    }
    uint64_t desc[2];
    Tm_PackDesc(desc, width, height, numMips, numArrays, fmt, textureType);
    void* texture = NULL;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    sub_0b3f920(&texture, pDevice, &ctx, (const void*)pTexture->m_28, size, desc);
    sub_0b2dbb0((uint64_t*)&texture, pTexture->m_fileName);
    Unk_TextureMgr* self = Tm(g_1820740);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    *ppOut = texture;
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// @func 0x00b063c0
// Kick TextureMgrItemEndJob for one item (no callers in the image).
void sub_0b063c0(void* pTexMgr, void* pTextureItem)
{
    Tm_KickItemEndJob(Tm(pTexMgr), (Tm_TextureItem*)pTextureItem);
}

// @func 0x00b06470
// Record the frame a texture was last used.
void sub_0b06470(void* pTexMgr, const Unk_LoadedTexture* pTexture, int32_t frame)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    self->m_lastFrame[(int32_t)(pTexture - self->m_textures)] = frame;
}

// @func 0x00b06490
// Unload [N assert function]: unlink the loaded textures of a package's item table, then pass the
// table to the animated texture streamer.
uint64_t Unk_TextureMgr::Unload(void* a, const void* pList)
{
    const Tm_VramItemTable* pTable = (const Tm_VramItemTable*)pList;
    Unk_SpinLockAcquire(&m_accessLock.m_word);
    for (uint32_t i = 0; i < pTable->m_count; ++i) {
        const Tm_TextureItem* item = &pTable->m_items[i]->m_item;
        if (item->m_00 != 0)
            continue;
        Unk_LoadedTexture* tex = item->m_pLoadedTexture;
        if (tex == NULL)
            continue;
        RECON_ASSERT(tex->m_uid == item->m_uid, "tex->m_uid == item->m_uid", TM_FILE, "Unload", 0x469);
        UnguardedUnlink(this, tex);
    }
    Unk_SpinLockRelease(&m_accessLock.m_word);
    return sub_0b0ef00(g_1959840, a, pList);
}

// @func 0x00b06590
// Job entry of the per-frame update (arg: the Unk_StreamingState copy of KickUpdate).
void TextureMgrUpdateJob(uint64_t arg)
{
    const Unk_StreamingState* pState = (const Unk_StreamingState*)arg;
    switch (Tm(g_1820740)->m_updateMode) {
    case 0:
        sub_0b07090(g_1820740, pState);
        break;
    case 1:
        sub_0b07a90(g_1820740, pState);
        break;
    default:
        Update2(g_1820740, pState);
        break;
    }
}

// @func 0x00b065d0
// KickUpdate [N]: copy the streaming state and start the update job (priority 3, all workers).
void KickUpdate(void* pTexMgr, const Unk_StreamingState* pState)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    static Tm_StreamingState s_state;   // 0x1936928, guard 0x1936970
    *(Unk_StreamingState*)&s_state = *pState;
    RECON_ASSERT(self->m_pUpdateCounter == NULL, "m_pUpdateCounter == NULL", TM_FILE, "KickUpdate", 0x499);
    Unk_JobDesc desc;
    desc.field_00 = TextureMgrUpdateJob;
    desc.field_08 = (uint64_t)&s_state;
    for (int i = 0; i < 5; ++i)
        desc.field_10[i] = 0;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, &self->m_pUpdateCounter, "", 0, "", 3, 0x3f);
}

// @func 0x00b06760
// WaitUpdate [N].
void WaitUpdate(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    RECON_ASSERT(self->m_pUpdateCounter, "m_pUpdateCounter", TM_FILE, "WaitUpdate", 0x4a1);
    sub_0c6b090(self->m_pUpdateCounter, 0, 0);
    self->m_pUpdateCounter = NULL;
}

// @func 0x00b067d0
// Job entry: run the queued loading commands.
void TextureMgrUpdatePackageLoadingJob(uint64_t arg)
{
    (void)arg;
    sub_0b067e0(g_1820740);
}

// @func 0x00b067e0
// Run queued commands in order until one asks to be run again, the queue is empty or 5 MiB of
// pages were processed.
void sub_0b067e0(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    uint32_t pageBytes = 0;
    bool done = true;
    while (done && pageBytes < 0x500000) {
        Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
        if (self->m_cmdCount == 0) {
            Unk_SpinLockRelease(&self->m_cmdLock.m_word);
            return;
        }
        Unk_TexMgrCmd* pCmd = &self->m_cmdData[self->m_cmdHead % self->m_cmdCapacity];
        Unk_SpinLockRelease(&self->m_cmdLock.m_word);
        if (pCmd == NULL)
            return;
        done = pCmd->m_fn(pCmd);
        if (pCmd->m_type == 2)
            pageBytes += pCmd->m_page.m_pageSize;
        if (!done)
            return;
        Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
        --self->m_cmdCount;
        int32_t head = self->m_cmdHead + 1;
        self->m_cmdHead = head;
        if (head - self->m_cmdCapacity >= 0)
            self->m_cmdHead = head - self->m_cmdCapacity;
        Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    }
}

// @func 0x00b06970
// From the least recently used end of m_order: mark for dropping (m_c98) the high mip of every
// referenced texture that has one and a base texture and was not used since frame - 4.
void sub_0b06970(void* pTexMgr, uint64_t frame)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    for (int64_t i = (int64_t)self->m_numOrder - 1; i >= 0; --i) {
        const uint32_t idx = self->m_order[i];
        Unk_LoadedTexture* tex = &self->m_textures[idx];
        if (tex->m_refCount == 0)
            continue;
        const uint64_t w = idx >> 6;
        const uint64_t bit = 1ull << (idx & 63);
        if (!((self->m_used[w] >> (idx & 63)) & 1))
            continue;
        if (self->m_c98[w] & bit)
            continue;
        if (!(self->m_has2d[w] & bit))
            continue;
        if (tex->m_volume == NULL)
            continue;
        if ((uint64_t)self->m_lastFrame[idx] + 2 >= frame - 2)
            continue;
        sub_0b3df60(&tex->m_texture);   // result unused [V 0xb06a58]
        self->m_c98[w] |= bit;
    }
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// @func 0x00b06a90
// Rebuild m_order: slots used in the last two frames, then the previously recent ones, then the
// others in their previous order.  m_recent becomes the new recent set.  Keeps the worst time.
void sub_0b06a90(void* pTexMgr, uint32_t frame)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    uint64_t recent[0x80];
    memset(recent, 0, sizeof(recent));
    const uint64_t start = Tm_Rdtsc();
    for (int64_t i = Tm_FirstSet(self->m_used); i != -1; i = Tm_NextSet(self->m_used, i))
        if (self->m_lastFrame[i] + 2 >= frame)
            recent[(uint64_t)i >> 6] |= 1ull << (i & 63);
    uint64_t previous[0x80];
    memset(previous, 0, sizeof(previous));
    for (int w = 0; w < 0x80; ++w)
        previous[w] = self->m_recent[w] & ~recent[w];
    uint16_t order[0x2000];
    uint64_t n = 0;
    for (int64_t i = Tm_FirstSet(recent); i != -1; i = Tm_NextSet(recent, i))
        order[n++] = (uint16_t)i;
    for (int64_t i = Tm_FirstSet(previous); i != -1; i = Tm_NextSet(previous, i))
        order[n++] = (uint16_t)i;
    uint64_t others[0x80];
    memset(others, 0, sizeof(others));
    for (int w = 0; w < 0x80; ++w)
        others[w] = ~(previous[w] | recent[w]);
    for (uint64_t k = 0; k < self->m_numOrder; ++k) {
        const uint16_t idx = self->m_order[k];
        if ((others[idx >> 6] >> (idx & 63)) & 1)
            order[n++] = idx;
    }
    self->m_numOrder = n;
    memcpy(self->m_recent, recent, sizeof(recent));
    memcpy(self->m_order, order, sizeof(order));
    uint64_t ticks = Tm_Rdtsc() - start;
    if (ticks <= s_maxOrderTicks)
        ticks = s_maxOrderTicks;
    s_maxOrderTicks = ticks;
}

// @func 0x00b06f40
// Clamp the last-used frame of every slot to frame (no callers in the image).
void sub_0b06f40(void* pTexMgr, int64_t frame)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    for (int64_t i = Tm_FirstSet(self->m_used); i != -1; i = Tm_NextSet(self->m_used, i))
        if ((int64_t)self->m_lastFrame[i] > frame)
            self->m_lastFrame[i] = (uint32_t)frame;
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// @func 0x00b07070
// Run the update variant selected by m_updateMode (callers pass NULL).
void sub_0b07070(void* pTexMgr, const Unk_StreamingState* pState)
{
    switch (Tm(pTexMgr)->m_updateMode) {
    case 0:
        sub_0b07090(pTexMgr, pState);
        break;
    case 1:
        sub_0b07a90(pTexMgr, pState);
        break;
    default:
        Update2(pTexMgr, pState);
        break;
    }
}

// ---------------------------------------------------------------------------------------------
// Update variants (render-27).

// INFERRED fields inside the padding of Unk_TextureMgr (proposal: declare them there).
static inline bool Tm_RequestsEnabled(const Unk_TextureMgr* self)   // +0x101510 [V 0xb070aa]
{
    return *((const uint8_t*)self + 0x101510) != 0;
}
// m_109bf8[2] (+0x109c08): the slot after which the request scan resumes, +1 [V 0xb0773e].

// UnguardedTryAddReference returns the old reference count in eax (sign-extended 31-bit field,
// read before the increment) and Update0 / Update1 test it [V 0xb00c52, 0xb07884].  The shared
// declaration is void (proposal: int32_t), so the value is read here before the call.
static inline int32_t Tm_TryAddReference(Unk_TextureMgr* self, Unk_LoadedTexture* tex)
{
    const int32_t old = tex->m_refCount;
    UnguardedTryAddReference(self, tex);
    return old;
}

// Free bytes of the texture memory allocator (0xe), slot +0x98.
static inline uint64_t Tm_FreeTextureMemory()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    return pAlloc->vtbl->slot_98(pAlloc);
}

// Common start of the update variants: run the loading commands, refresh the slot order and count
// the recent slots with a requested high mip; returns the frame (NULL frame data: no update).
static inline uint64_t Tm_CountRecentRequests(Unk_TextureMgr* self, uint64_t* pBits)
{
    for (int w = 0; w < 0x80; ++w)
        pBits[w] = self->m_recent[w] & self->m_hasVolume[w];
    uint64_t count = 0;
    for (uint64_t w = 0; w < 0x80; ++w)
        count += __builtin_popcountll(pBits[w]);
    return count;
}

// @func 0x00b07090
// Update0 [I] (m_updateMode 0): per-frame texture streaming update.  Runs the loading commands,
// updates the animated textures and the slot order, counts the recent requested high mips, drops
// high mips when the texture memory is short (and keeps doing so for 5 frames), updates the
// streamer and, when requests are enabled and no loading command is pending, queues up to
// min(streamer limit, 128) high-mip requests from the requested slots, resuming the scan where
// the last call stopped.  Otherwise the queued requests are dropped.
void sub_0b07090(void* pTexMgr, const Unk_StreamingState* pState)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    bool requests = Tm_RequestsEnabled(self);
    if (pState != NULL && pState->sub_0a5a750().m_value == 0)
        requests = false;
    const uint64_t* pFrame = (const uint64_t*)sub_09b1f00();
    sub_0b067e0(self);
    if (pFrame == NULL)
        return;
    const uint64_t frame = *pFrame;
    ((Unk_AnimTexStreamer*)g_1959840)->sub_0b0efc0();
    sub_0b06a90(self, (uint32_t)frame);

    uint64_t bits[0x80];
    memset(bits, 0, sizeof(bits));
    self->m_d14c0 = (uint32_t)Tm_CountRecentRequests(self, bits);
    if (g_181a770[0x7cc]) {
        Unk_SpinLockAcquire(&self->m_accessLock.m_word);
        g_181a770[0x7cc] = 0;
        Unk_SpinLockRelease(&self->m_accessLock.m_word);
    }

    const uint64_t freeBytes = Tm_FreeTextureMemory();
    if (freeBytes < self->m_1015b8 ||
        self->m_failedSize + g_1937528.m_failedBytes > freeBytes - self->m_1015b8) {
        sub_0b06970(self, frame);
        self->m_116028 = 5;
    }
    int32_t countdown = self->m_116028 - 1;
    self->m_116028 = countdown < 0 ? 0 : countdown;
    self->m_failedSize = 0;

    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    const int32_t pending = self->m_cmdCount;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    if (!g_181a770[0x7c7] && Tm_StreamingEnabled())
        g_1937528.UpdateStreamingState();

    if (!requests || pending != 0) {
        Unk_SpinLockAcquire(&self->m_accessLock.m_word);
        g_1937528.sub_0b0d100();
        Unk_SpinLockRelease(&self->m_accessLock.m_word);
        return;
    }

    Unk_StreamRequest* pRequests = NULL;
    uint32_t maxRequests = 0;
    uint32_t c = 0;
    uint64_t d = 0;
    g_1937528.sub_0b0cc00(&pRequests, &maxRequests, &c, &d);
    maxRequests = maxRequests < 0x80 ? maxRequests : 0x80;
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    const uint64_t resume = self->m_109bf8[2] - 1;
    int64_t i = resume <= 0x1fff ? Tm_NextSet(self->m_hasVolume, (int64_t)resume) : Tm_FirstSet(self->m_hasVolume);
    if (i != -1 && maxRequests != 0) {
        const uint64_t window = frame <= 0x78 ? frame : 0x78;
        uint32_t n = 0;
        do {
            Unk_LoadedTexture* tex = &self->m_textures[i];
            if (Tm_TryAddReference(self, tex) != 0) {
                if (tex->m_44 == 0 && tex->m_58 != 0) {
                    tex->m_44 = 1;
                    Unk_StreamRequest* pReq = &pRequests[n];
                    pReq->m_key = (int64_t)tex->m_50;
                    pReq->m_index = (uint32_t)i;
                    pReq->m_08 = tex->m_58;
                    pReq->m_generation = tex->m_5c;
                    pReq->m_flag = !(frame < self->m_lastFrame[i] + window);
                    ++n;
                } else {
                    UnguardedUnlink(self, tex);
                }
            }
            i = Tm_NextSet(self->m_hasVolume, i);
        } while (i != -1 && n < maxRequests);
        self->m_109bf8[2] = (uint64_t)i;
        if (n != 0)
            g_1937528.AddRequests(n);
    } else {
        self->m_109bf8[2] = (uint64_t)i;
    }
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// Bit set of 0x4000 bits (Update1's unified-index set): the same inlined iteration as
// Tm_FirstSet / Tm_NextSet over 0x100 words.
static inline int64_t Tm_FirstSet4000(const uint64_t* bits)
{
    for (uint32_t w = 0; w <= 0xff; ++w)
        if (bits[w])
            return Tm_LowestIndex(bits[w], (uint64_t)w << 6);
    return -1;
}

static inline int64_t Tm_NextSet4000(const uint64_t* bits, int64_t index)
{
    uint64_t w = (uint64_t)index >> 6;
    const uint64_t bit = 1ull << (index & 63);
    const uint64_t rest = bits[w] & ~((bit - 1) | bit);
    if (rest)
        return Tm_LowestIndex(rest, (uint64_t)index);
    for (++w; w <= 0xff; ++w)
        if (bits[w])
            return Tm_LowestIndex(bits[w], w << 6);
    return -1;
}

// @func 0x00b07a90
// Update1 [N assert function name] (m_updateMode 1): as Update0, but the recent requested high
// mips are counted under the lock, the texture memory test uses m_freeMemory, the dictionary
// indices are refreshed when the dictionary generation changed, and the requests are made in
// dictionary order: every requested slot with a dictionary index (m_60) is placed at that index
// ('unifiedIndex', < 2 * kMaxLoadedTextures), and up to min(streamer limit, 32) slots are
// visited from where the last call stopped; the requests go to AddPresortedRequests.
void sub_0b07a90(void* pTexMgr, const Unk_StreamingState* pState)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    bool requests = Tm_RequestsEnabled(self);
    if (pState != NULL && pState->sub_0a5a750().m_value == 0)
        requests = false;
    const uint64_t* pFrame = (const uint64_t*)sub_09b1f00();
    sub_0b067e0(self);
    if (pFrame == NULL)
        return;
    const uint64_t frame = *pFrame;
    ((Unk_AnimTexStreamer*)g_1959840)->sub_0b0efc0();
    sub_0b06a90(self, (uint32_t)frame);

    uint16_t order[0x4000];
    uint64_t bits[0x80];
    memset(bits, 0, sizeof(bits));
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    for (int w = 0; w < 0x80; ++w)
        bits[w] = self->m_recent[w] & self->m_hasVolume[w];
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
    uint64_t count = 0;
    for (uint64_t w = 0; w < 0x80; ++w)
        count += __builtin_popcountll(bits[w]);
    self->m_d14c0 = (uint32_t)count;
    if (g_181a770[0x7cc]) {
        Unk_SpinLockAcquire(&self->m_accessLock.m_word);
        g_181a770[0x7cc] = 0;
        Unk_SpinLockRelease(&self->m_accessLock.m_word);
    }

    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    sub_0c7d170(&ctx);   // result unused [V 0xb07f7a]
    const uint64_t freeBytes = (uint32_t)self->m_freeMemory;
    if (freeBytes < self->m_1015b8 ||
        self->m_failedSize + g_1937528.m_failedBytes > freeBytes - self->m_1015b8) {
        sub_0b06970(self, frame);
        self->m_116028 = 5;
    }
    int32_t countdown = self->m_116028 - 1;
    self->m_116028 = countdown < 0 ? 0 : countdown;
    self->m_failedSize = 0;

    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    const int32_t pending = self->m_cmdCount;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    const bool streaming = !g_181a770[0x7c7] && Tm_StreamingEnabled();
    const uint32_t generation = sub_0ac95a0(&g_17aaa40);
    if (generation != (uint32_t)self->m_11602c) {
        sub_0b099d0(self, generation);
        self->m_11602c = (int32_t)generation;
    }
    if (streaming)
        g_1937528.UpdateStreamingState();

    uint64_t unified[0x100];
    memset(unified, 0, sizeof(unified));
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    memset(order, 0xff, sizeof(order));
    memset(unified, 0, sizeof(unified));
    for (int64_t i = Tm_FirstSet(self->m_hasVolume); i != -1; i = Tm_NextSet(self->m_hasVolume, i)) {
        const uint64_t unifiedIndex = self->m_textures[i].m_60;
        if (unifiedIndex == 0xffffffffu)
            continue;
        RECON_ASSERT(unifiedIndex < kMaxLoadedTextures * 2, "unifiedIndex< kMaxLoadedTextures*2", TM_FILE,
                     "Update1", 0x68c);
        unified[unifiedIndex >> 6] |= 1ull << (unifiedIndex & 63);
        order[unifiedIndex] = (uint16_t)i;
    }

    if (!requests || pending != 0) {
        g_1937528.sub_0b0d100();
    } else {
        Unk_StreamRequest* pRequests = NULL;
        uint32_t maxRequests = 0;
        uint32_t c = 0;
        uint64_t d = 0;
        g_1937528.sub_0b0cc00(&pRequests, &maxRequests, &c, &d);
        maxRequests = maxRequests < 0x20 ? maxRequests : 0x20;
        const uint64_t resume = self->m_109bf8[2] - 1;
        int64_t i = resume <= 0x3fff ? Tm_NextSet4000(unified, (int64_t)resume) : Tm_FirstSet4000(unified);
        if (i == -1) {
            self->m_109bf8[2] = (uint64_t)-1;
        } else {
            uint32_t n = 0;
            for (uint32_t visited = 0; visited < maxRequests; ++visited) {
                const uint32_t idx = order[i];
                if (idx != 0xffff) {
                    Unk_LoadedTexture* tex = &self->m_textures[idx];
                    if (Tm_TryAddReference(self, tex) != 0) {
                        if (tex->m_44 == 0 && tex->m_58 != 0) {
                            tex->m_44 = 1;
                            Unk_StreamRequest* pReq = &pRequests[n++];
                            pReq->m_key = (int64_t)tex->m_50;
                            pReq->m_index = idx;
                            pReq->m_08 = tex->m_58;
                            pReq->m_generation = tex->m_5c;
                        } else {
                            UnguardedUnlink(self, tex);
                        }
                    }
                }
                i = Tm_NextSet4000(unified, i);
                if (i == -1 || n >= maxRequests)
                    break;
            }
            self->m_109bf8[2] = (uint64_t)i;
            if (n != 0)
                g_1937528.AddPresortedRequests(n);
        }
    }
    sub_0ac9630(&g_17aaa40);
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// Start of a request scan over a 0x4000-bit set: after the cursor - 1, wrapping to the first set
// bit when nothing follows and the cursor is not 0 [V 0xb09357..0xb09453].
static inline int64_t Tm_ScanStart4000(const uint64_t* bits, uint64_t cursor)
{
    const uint64_t resume = cursor - 1;
    int64_t i = resume <= 0x3fff ? Tm_NextSet4000(bits, (int64_t)resume) : Tm_FirstSet4000(bits);
    if (i == -1 && cursor != 0)
        i = Tm_FirstSet4000(bits);
    return i;
}

static inline void Tm_PushRequest(Unk_StreamRequest* pRequests, uint32_t* pN, Unk_LoadedTexture* tex,
                                  uint32_t idx, uint32_t flag)
{
    tex->m_44 = 1;
    Unk_StreamRequest* pReq = &pRequests[(*pN)++];
    pReq->m_key = (int64_t)tex->m_50;
    pReq->m_index = idx;
    pReq->m_08 = tex->m_58;
    pReq->m_generation = tex->m_5c;
    pReq->m_flag = flag;
}

// @func 0x00b08610
// Update2 [N] (m_updateMode >= 2): as Update1, but nothing is refreshed or requested unless
// requests are enabled and no loading command is pending, a dictionary generation with 0x4000 or
// more entries is not used, and the requested slots are split by dictionary index into the recent
// ones (requested first, flag 0) and all of them (flag 1).  The number of requests is limited by
// the free space of the streamer's queue (kMaxRequestsPerFrame 32).
void Update2(void* pTexMgr, const Unk_StreamingState* pState)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    bool requests = Tm_RequestsEnabled(self);
    if (pState != NULL && pState->sub_0a5a750().m_value == 0)
        requests = false;
    const uint64_t* pFrame = (const uint64_t*)sub_09b1f00();
    sub_0b067e0(self);
    if (pFrame == NULL)
        return;
    const uint64_t frame = *pFrame;
    ((Unk_AnimTexStreamer*)g_1959840)->sub_0b0efc0();
    sub_0b06a90(self, (uint32_t)frame);

    uint16_t order[0x4000];
    uint64_t bits[0x80];
    memset(bits, 0, sizeof(bits));
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    for (int w = 0; w < 0x80; ++w)
        bits[w] = self->m_recent[w] & self->m_hasVolume[w];
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
    uint64_t count = 0;
    for (uint64_t w = 0; w < 0x80; ++w)
        count += __builtin_popcountll(bits[w]);
    self->m_d14c0 = (uint32_t)count;
    if (g_181a770[0x7cc]) {
        Unk_SpinLockAcquire(&self->m_accessLock.m_word);
        g_181a770[0x7cc] = 0;
        Unk_SpinLockRelease(&self->m_accessLock.m_word);
    }

    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    sub_0c7d170(&ctx);   // result unused [V 0xb08abb]
    const uint64_t freeBytes = (uint32_t)self->m_freeMemory;
    if (freeBytes < self->m_1015b8 ||
        self->m_failedSize + g_1937528.m_failedBytes > freeBytes - self->m_1015b8) {
        sub_0b06970(self, frame);
        self->m_116028 = 5;
    }
    int32_t countdown = self->m_116028 - 1;
    self->m_116028 = countdown < 0 ? 0 : countdown;
    self->m_failedSize = 0;

    Unk_SpinLockAcquire(&self->m_cmdLock.m_word);
    const int32_t pending = self->m_cmdCount;
    Unk_SpinLockRelease(&self->m_cmdLock.m_word);
    if (!g_181a770[0x7c7] && Tm_StreamingEnabled())
        g_1937528.UpdateStreamingState();

    if (!requests || pending != 0) {
        Unk_SpinLockAcquire(&self->m_accessLock.m_word);
        g_1937528.sub_0b0d100();
        Unk_SpinLockRelease(&self->m_accessLock.m_word);
        return;
    }

    const uint32_t generation = sub_0ac95a0(&g_17aaa40);
    if (generation != (uint32_t)self->m_11602c) {
        if (UnGuardedGetNumEntries(&g_17aaa40, generation) >= 0x4000) {
            sub_0ac9630(&g_17aaa40);
            return;
        }
        sub_0b099d0(self, generation);
        self->m_11602c = (int32_t)generation;
    }
    uint64_t recent[0x100];
    memset(recent, 0, sizeof(recent));
    uint64_t all[0x100];
    memset(all, 0, sizeof(all));
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    uint64_t requested[0x80];
    memset(requested, 0, sizeof(requested));
    for (int w = 0; w < 0x80; ++w)
        requested[w] = self->m_recent[w] & self->m_hasVolume[w];
    memset(order, 0xff, sizeof(order));
    for (int64_t i = Tm_FirstSet(requested); i != -1; i = Tm_NextSet(requested, i)) {
        const uint64_t unifiedIndex = self->m_textures[i].m_60;
        if (unifiedIndex == 0xffffffffu)
            continue;
        RECON_ASSERT(unifiedIndex < 0x4000, "unifiedIndex< kmaxTotalOrderIndex", TM_FILE, "Update2", 0x7a0);
        recent[unifiedIndex >> 6] |= 1ull << (unifiedIndex & 63);
        order[unifiedIndex] = (uint16_t)i;
    }
    for (int64_t i = Tm_FirstSet(self->m_hasVolume); i != -1; i = Tm_NextSet(self->m_hasVolume, i)) {
        const uint64_t unifiedIndex = self->m_textures[i].m_60;
        if (unifiedIndex == 0xffffffffu)
            continue;
        RECON_ASSERT(unifiedIndex < 0x4000, "unifiedIndex< kmaxTotalOrderIndex", TM_FILE, "Update2", 0x7ae);
        all[unifiedIndex >> 6] |= 1ull << (unifiedIndex & 63);
        order[unifiedIndex] = (uint16_t)i;
    }

    Unk_StreamRequest* pRequests = NULL;
    uint32_t maxRequests = 0;
    uint32_t c = 0;
    uint64_t d = 0;
    g_1937528.sub_0b0cc00(&pRequests, &maxRequests, &c, &d);
    const uint32_t space = 0x20 - (uint32_t)g_1937528.m_end + (uint32_t)g_1937528.m_begin;
    maxRequests = maxRequests < space ? maxRequests : space;
    RECON_ASSERT(maxRequests <= 0x20, "maxRequests <= kMaxRequestsPerFrame", TM_FILE, "Update2", 0x7be);
    if (maxRequests != 0) {
        uint32_t n = 0;
        // Recent slots first.
        const int64_t start = Tm_ScanStart4000(recent, self->m_109bf8[2]);
        int64_t i = start;
        while (i != -1 && maxRequests != 0) {
            const uint32_t idx = order[(uint32_t)i];
            if (idx != 0xffff) {
                Unk_LoadedTexture* tex = &self->m_textures[idx];
                if (Tm_TryAddReference(self, tex) != 0) {
                    if (tex->m_44 == 0 && tex->m_58 != 0)
                        Tm_PushRequest(pRequests, &n, tex, idx, 0);
                    else
                        UnguardedUnlink(self, tex);
                }
            }
            i = Tm_NextSet4000(recent, i);
            if (i == start)
                break;
            self->m_109bf8[2] = (uint64_t)i;
            if (n >= maxRequests)
                break;
        }
        if (i == -1) {
            // Then all requested slots.  NOTE: the loop stops at the start of the first scan, not
            // its own (original behaviour) [V 0xb09930].
            int64_t j = Tm_ScanStart4000(all, self->m_109bf8[2]);
            while (n < maxRequests && j != -1) {
                const uint32_t idx = order[(uint32_t)j];
                if (idx != 0xffff) {
                    Unk_LoadedTexture* tex = &self->m_textures[idx];
                    if (Tm_TryAddReference(self, tex) != 0) {
                        if (tex->m_44 == 0 && tex->m_58 != 0)
                            Tm_PushRequest(pRequests, &n, tex, idx, 1);
                        else
                            UnguardedUnlink(self, tex);
                    }
                }
                j = Tm_NextSet4000(all, j);
                if (j == start)
                    break;
                self->m_109bf8[2] = (uint64_t)j;
            }
        }
        g_1937528.AddPresortedRequests(n);
    }
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
    sub_0ac9630(&g_17aaa40);
}

// @func 0x00b099c0
// Empty (no callers).
void sub_0b099c0(void)
{
}

// @func 0x00b099d0
// Refresh the dictionary index (m_60) of every registered texture for a dictionary generation; a
// texture without a high mip that is found in a dictionary gets its high mip requested.  Times the
// whole call and the part inside the lock.
void sub_0b099d0(void* pTexMgr, uint32_t generation)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    const uint64_t t0 = Tm_Rdtsc();
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    const uint64_t t1 = Tm_Rdtsc();
    for (int64_t i = Tm_FirstSet(self->m_used); i != -1; i = Tm_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tex = &self->m_textures[i];
        if (!tex->m_inTable)
            continue;
        if (tex->m_58 != 0) {
            tex->m_60 = UnGuardedFindTextureIndex(&g_17aaa40, tex->m_uid, generation);
            continue;
        }
        const uint64_t w = (uint64_t)i >> 6;
        const uint64_t bit = 1ull << (i & 63);
        if ((self->m_has2d[w] >> (i & 63)) & 1)
            continue;
        UnGuardedFindTextureIndexAndDictionary(&g_17aaa40, &tex->m_60, &tex->m_58, &tex->m_50, tex->m_uid,
                                               generation);
        if (tex->m_58 != 0 && !(self->m_has2d[w] & bit))
            self->m_hasVolume[w] |= bit;
    }
    const uint64_t t2 = Tm_Rdtsc();
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
    const uint64_t t3 = Tm_Rdtsc();
    const uint64_t freq = g_153d958;
    const float totalMs = Tm_TicksToMs(t3 - t0, freq);
    const float lockedMs = Tm_TicksToMs(t2 - t1, freq);
    Tm_AddTime(&self->m_lockedTime, lockedMs);
    Tm_AddTime(&self->m_totalTime, totalMs);
}

// @func 0x00b09dd0
// Texture memory statistics (byte counts and counters) over the used slots.  'frames' selects the
// recent window; the visible window is the last 5 frames.
void sub_0b09dd0(uint8_t* pMgr, uint64_t* pMissing, uint64_t* pVisibleMissing, uint64_t* pPotential,
                 uint64_t* pCurrent, uint64_t* pResident, uint64_t* pRecent, int64_t frames,
                 uint64_t* pNoStreamingMemory)
{
    Unk_TextureMgr* self = Tm(pMgr);
    const uint64_t frame = *(const uint64_t*)sub_09b1f00();
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    *pPotential = 0;
    *pCurrent = 0;
    *pRecent = 0;
    *pResident = 0;
    *pMissing = 0;
    *pVisibleMissing = 0;
    *pNoStreamingMemory = 0;
    for (int64_t i = Tm_FirstSet(self->m_used); i != -1; i = Tm_NextSet(self->m_used, i)) {
        Unk_LoadedTexture* tex = &self->m_textures[i];
        const uint64_t baseSize = sub_0b3df60(&tex->m_volume);
        *pResident += sub_0b3df60(&tex->m_volume);
        uint64_t total;
        uint64_t missing;
        if (tex->m_texture != NULL) {
            void* base = tex->m_volume;
            total = sub_0b3df60(&tex->m_texture) + baseSize;
            *pResident += sub_0b3df60(&tex->m_texture);
            if (base == NULL)
                *pNoStreamingMemory += sub_0b3df60(&tex->m_texture);
            missing = 0;
        } else {
            Unk_TexFileDesc fileDesc;
            fileDesc.m_pPackage = NULL;
            fileDesc.m_pInfo = NULL;
            fileDesc.m_fh = 0;
            fileDesc.m_14 = -1;
            total = baseSize;
            missing = 0;
            if (sub_0ac92a0(&g_17aaa40, (Unk_TexDictFindResult*)&fileDesc, tex->m_uid)) {
                missing = 1;
                total += fileDesc.m_pInfo->m_size;
            }
        }
        *pPotential += total;
        *pMissing += missing;
        if (sub_0b43d10(&tex->m_view) > frame - 5) {
            *pCurrent += total;
            *pVisibleMissing += missing;
        }
        if (sub_0b43d10(&tex->m_view) > frame - frames)
            *pRecent += total;
    }
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
}

// @func 0x00b0a0a0
bool sub_0b0a0a0(const void* pTexMgr)
{
    return ((const Unk_TextureMgr*)pTexMgr)->m_d14c0 == 0;
}

// @func 0x00b0a0b0
// No high mip requested (32-bit count).
bool sub_0b0a0b0(const void* pTexMgr)
{
    const Unk_TextureMgr* self = (const Unk_TextureMgr*)pTexMgr;
    uint64_t count = 0;
    for (int w = 0; w < 0x80; ++w)
        count += __builtin_popcountll(self->m_hasVolume[w]);
    return (uint32_t)count == 0;
}

// @func 0x00b0a0e0
uint64_t sub_0b0a0e0(const void* pTexMgr)
{
    const Unk_TextureMgr* self = (const Unk_TextureMgr*)pTexMgr;
    uint64_t count = 0;
    for (int w = 0; w < 0x80; ++w)
        count += __builtin_popcountll(self->m_hasVolume[w]);
    return count;
}

// @func 0x00b0a110
int32_t sub_0b0a110(const void* pTexMgr)
{
    return ((const Unk_TextureMgr*)pTexMgr)->m_116028 != 0;
}

// Drop the high mips of the slots in pBits (the view goes back to the base texture; the high mip
// is queued for release) [V 0xb0a2a9..0xb0a36e, 0xb0aa19..0xb0aadd].
static inline void Tm_DropHighMips(Unk_TextureMgr* self, uint64_t* pBits, uint32_t frame)
{
    for (int64_t i = Tm_FirstSet(pBits); i != -1; i = Tm_NextSet(pBits, i)) {
        Unk_LoadedTexture* tex = &self->m_textures[i];
        UpdateMap(&tex->m_view, tex->m_volume);
        void* highMip = tex->m_texture;
        tex->m_texture = NULL;
        UnguardedQueueMap2DRelease(self, highMip, frame);
        self->m_has2d[(uint64_t)i >> 6] &= ~(1ull << (i & 63));
        self->m_hasVolume[(uint64_t)i >> 6] |= 1ull << (i & 63);
    }
}

// @func 0x00b0a120
// Render-frame update: drop the high mips marked in m_c98 (all of them when the debug flag
// g_181a770 +0x7c4 is set), then point the views of the slots in m_1098 that have a high mip at it.
void sub_0b0a120(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    uint64_t drop[0x80];
    memset(drop, 0, sizeof(drop));
    uint64_t update[0x80];
    memset(update, 0, sizeof(update));
    self->m_freeMemory = pAlloc->vtbl->slot_98(pAlloc);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    memcpy(drop, self->m_c98, sizeof(drop));
    memset(self->m_c98, 0, sizeof(self->m_c98));
    const uint32_t frame = *(const uint32_t*)sub_09b1f00();
    sub_0b011f0(self);
    if (g_181a770[0x7c4]) {
        for (uint64_t i = 0; i < 0x2000; ++i)
            if (self->m_textures[i].m_volume != NULL && self->m_textures[i].m_texture != NULL)
                drop[i >> 6] |= 1ull << (i & 63);
        g_181a770[0x7c4] = 0;
    }
    Tm_DropHighMips(self, drop, frame);
    Unk_SpinLockRelease(&self->m_accessLock.m_word);

    Unk_SpinLockAcquire(&self->m_14a0.m_word);
    memcpy(update, self->m_1098, sizeof(update));
    Unk_SpinLockRelease(&self->m_14a0.m_word);
    for (int64_t i = Tm_FirstSet(update); i != -1; i = Tm_NextSet(update, i)) {
        Unk_LoadedTexture* tex = &self->m_textures[i];
        if (tex->m_texture == NULL)
            continue;
        UpdateMap(&tex->m_view, tex->m_texture);
        if (tex->m_38 != 0) {
            const uint32_t numMips = sub_0b43cc0(&tex->m_view);
            if (numMips != 0)
                sub_0b43c50(&tex->m_view, tex->m_38 < numMips ? tex->m_38 : numMips, numMips);
        }
        update[(uint64_t)i >> 6] &= ~(1ull << (i & 63));
    }
    Unk_SpinLockAcquire(&self->m_14a0.m_word);
    for (int w = 0; w < 0x80; ++w)
        self->m_1098[w] &= update[w];
    Unk_SpinLockRelease(&self->m_14a0.m_word);
    sub_0b0e260(g_1959840);
}

// @func 0x00b0a8e0
// Variant of sub_0b0a120 (no callers): drops the marked high mips and refreshes every view.
void sub_0b0a8e0(void* pTexMgr)
{
    Unk_TextureMgr* self = Tm(pTexMgr);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    self->m_freeMemory = pAlloc->vtbl->slot_98(pAlloc);
    Unk_SpinLockAcquire(&self->m_accessLock.m_word);
    const uint32_t frame = *(const uint32_t*)sub_09b1f00();
    sub_0b011f0(self);
    if (g_181a770[0x7c4]) {
        for (uint64_t i = 0; i < 0x2000; ++i)
            if (self->m_textures[i].m_volume != NULL && self->m_textures[i].m_texture != NULL)
                self->m_c98[i >> 6] |= 1ull << (i & 63);
        g_181a770[0x7c4] = 0;
    }
    Tm_DropHighMips(self, self->m_c98, frame);
    memset(self->m_c98, 0, sizeof(self->m_c98));
    for (int i = 0; i < 0x2000; ++i) {
        Unk_LoadedTexture* tex = &self->m_textures[i];
        if (tex->m_texture != NULL) {
            UpdateMap(&tex->m_view, tex->m_texture);
            if (s_1936998) {
                const uint32_t numMips = sub_0b43cc0(&tex->m_view);
                if (numMips != 0)
                    sub_0b43c50(&tex->m_view, numMips - 1, numMips);
            }
        } else if (tex->m_volume != NULL) {
            UpdateMap(&tex->m_view, tex->m_volume);
        }
    }
    Unk_SpinLockRelease(&self->m_accessLock.m_word);
    sub_0b0e260(g_1959840);
}

// @func 0x00b0aba0
// Debug colour of a slot: none (unreferenced), red / orange (no texture; orange when it has a
// dictionary), green (base and high mip), yellow (high mip only), white (base only).
Tm_Color sub_0b0aba0(const Unk_LoadedTexture* pTexture)
{
    static Tm_Color s_black(0xff000000);    // 0x193699c, never returned
    static Tm_Color s_none(0xff0000ff);     // 0x19369a8
    static Tm_Color s_noneDict(0xff0033cc); // 0x19369b8
    static Tm_Color s_both(0xff00ff00);     // 0x19369c8
    static Tm_Color s_highOnly(0xff00cccc); // 0x19369d8
    static Tm_Color s_baseOnly(0xffffffff); // 0x19369e8
    (void)s_black;
    if (pTexture->m_refCount == 0)
        return Tm_Color(0);
    const bool noBase = pTexture->m_volume == NULL;
    const bool noHigh = pTexture->m_texture == NULL;
    if (noHigh && noBase)
        return pTexture->m_58 != 0 ? s_noneDict : s_none;
    if (!noBase && !noHigh)
        return s_both;
    if (noBase && !noHigh)
        return s_highOnly;
    return s_baseOnly;
}

// @func 0x00b0ad70
void sub_0b0ad70(void)
{
}

// @func 0x00b0ad80
void sub_0b0ad80(void)
{
}

// @func 0x00b0ad90
void sub_0b0ad90(void)
{
}

// @func 0x00b0ada0
void sub_0b0ada0(void)
{
}

// @func 0x00b0adb0
// Static initialiser of the TU (_GLOBAL__sub_I_texture_mgr.cpp): constructs g_1820740 and the
// TU statics, and registers the three jobs under their names.  Written as a plain function, like
// the other TUs' static initialisers.
void sub_0b0adb0(void)
{
    Unk_TextureMgr* self = Tm(g_1820740);
    sub_0aff510(self);
    self->m_cmdHead = 0;
    self->m_cmdTail = 0;
    self->m_cmdCount = 0;
    self->m_cmdData = (Unk_TexMgrCmd*)self->m_cmdStorage;
    self->m_cmdCapacity = 0x20;
    memset(self->m_recent, 0, sizeof(self->m_recent));
    self->m_lockedTime.m_min = 3.40282347e+38f;   // FLT_MAX
    self->m_lockedTime.m_max = 0.0f;
    self->m_lockedTime.m_avg = 0.0f;
    self->m_lockedTime.m_count = 0;
    self->m_lockedTime.m_sum = 0.0;
    self->m_totalTime.m_min = 3.40282347e+38f;
    self->m_totalTime.m_max = 0.0f;
    self->m_totalTime.m_avg = 0.0f;
    self->m_totalTime.m_count = 0;
    self->m_totalTime.m_sum = 0.0;
    sub_0b04f60();
    __sync_lock_test_and_set(&s_donePages.m_lock.m_word, (int64_t)0);
    s_donePages.m_head = 0;
    s_donePages.m_tail = 0;
    s_donePages.m_count = 0;
    s_donePages.m_data = s_donePageStorage;
    s_donePages.m_lock.field_10 = 0;
    s_donePages.m_capacity = 0x20;
    sub_0002570(&s_itemEndJobRecord, "TextureMgrItemEndJob", TextureMgrItemEndJob);
    sub_0002570(&s_updateJobRecord, "TextureMgrUpdateJob", TextureMgrUpdateJob);
    sub_0002570(&s_packageJobRecord, "TextureMgrUpdatePackageLoadingJob", TextureMgrUpdatePackageLoadingJob);
}
