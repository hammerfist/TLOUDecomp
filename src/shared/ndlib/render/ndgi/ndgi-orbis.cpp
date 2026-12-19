// ndgi-orbis.cpp
// Original path: shared/src/ndlib/render/ndgi/ndgi-orbis.cpp (TU 1311)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/
//   ndgi-orbis.cpp' in the asserts.
// Address range 0x0b27270 - 0x0b2e4ce, 202 functions, all reconstructed by render-1 in batches:
// batch 1 covers 0xb27270 - 0xb2b040, batch 2 0xb2b040 - 0xb2ded0, and batch 4 the remaining
// mid-size functions and the static initialiser 0xb2dee0.
//
// The PS4 back end of ndgi: the pixel-format table (format, flags, bits per pixel, name),
// translation tables between ndgi enums and Gnm register values, the state-object creators
// (blend, depth-stencil, rasterizer, sampler, input layout) built on the Gnm control-word
// setters (unk/gnmx.h), shader-object release and small queries on Gnm shader headers, the
// frame submission (Flip 0xb28810, the pending-submission flush 0xb28a30), the end-of-pipe
// callback slots (Add 0xb28dd0 / 0xb28f30), the GPU event thread (0xb29420) and its queue
// teardown (0xb29690), the event-queue set-up (0xb29070) and handler (ProcessGpuEvent), the
// job-signal entries (AllocJobSignalEntry), the vertex / pixel shader creators (0xb2a760,
// 0xb2ab40), the compute copy (0xb2c6d0) and the compute context's Close (0xb2cfa0).  The bare
// jump thunks are given the argument counts their callers pass.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"            // Unk_SpinLock
#include "unk/startup.h"           // Unk_AllocContext
#include "unk/corelib-memory.h"    // sub_0c811e0, sub_0c81070, sub_0c7cfe0, sub_0c7e290
#include "unk/sce-kernel-io.h"     // sceKernelGetModuleList, sceKernelGetModuleInfo
#include "unk/gnmx.h"
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/sce-gnm.h"         // sub_0e0ce20
#include "unk/render.h"
#include "../../../corelib/system/platform/condition-variable-ps4.h"   // Lock, Unlock, Broadcast
#include "../../../corelib/system/platform/thread-ps4.h"               // CreateThread
#include <stdio.h>
#include "unk/camera.h"            // g_181a770
#include "unk/level.h"             // sub_0c81270

#define NDGI_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/ndgi-orbis.cpp"

// ---- the format table ----------------------------------------------------------------------
// One entry per ndgi format, 16 bytes [V 0xb27470: stride 0x10, 0x67 entries].
struct Unk_NdgiFormatInfo
{
    uint32_t    m_dataFormat;    // +0x00 Gnm DataFormat word [V GetFormat]
    uint8_t     m_04;            // +0x04 [V] 1 for some formats (role UNRESOLVED)
    uint8_t     m_bitSize;       // +0x05 [N 'GetBitSize'] bits per element
    uint8_t     pad_06[2];
    const char* m_name;          // +0x08 [N 'GetFormatString']
};
static const uint32_t kNumFormats = 0x67;   // [N 'format < kNumFormats']
static Unk_NdgiFormatInfo g_1972250[kNumFormats];

static inline void Ndgi_SetFormat(uint32_t i, uint32_t dataFormat, uint8_t a, uint8_t bits, const char* name)
{
    g_1972250[i].m_dataFormat = dataFormat;
    g_1972250[i].m_04 = a;
    g_1972250[i].m_bitSize = bits;
    g_1972250[i].m_name = name;
}

// ---- enum translation tables (rodata 0x1177210 ...) ----------------------------------------
// INFERRED sizes: the meaningful entries before the alignment padding; the code never bounds
// the unchecked look-ups.
static const uint32_t kBlendMultiplierToGnm[17] = {   // 0x1177210
    0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12,
};
static const uint32_t kBlendMultiplierFromGnm[19] = {   // 0x1177260
    0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0x0, 0x0, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10,
};
static const uint32_t kBlendFuncToGnm[5] = { 0x0, 0x2, 0x3, 0x1, 0x4 };     // 0x11772c0
static const uint32_t kBlendFuncFromGnm[5] = { 0x0, 0x3, 0x1, 0x2, 0x4 };   // 0x11772e0
static const uint32_t kCompareFuncToGnm[8] = { 0x1, 0x0, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9 };   // 0x1177300
static const uint32_t kAddressModeToGnm[5] = { 0x0, 0x1, 0x2, 0x6, 0x7 };   // 0x1177320
static const uint32_t k1177340[17] = {
    0x0, 0x1, 0x2, 0x3, 0x12, 0x4, 0x6, 0x5, 0x13, 0x14, 0x11, 0x15, 0x9, 0xa, 0xb, 0xc, 0xd,
};
static const uint32_t k1177390[5] = { 0x0, 0xb0, 0x45, 0xad, 0x200 };
static const uint32_t k11773b0[6] = { 0x0, 0x38, 0x3b, 0x3b, 0x33, 0x10 };

// ---- ndgi objects (allocated from the device's object pool g_1961d20) ----------------------
struct Ndgi_BlendState           // [V 0xb2a32a]
{
    uint32_t m_control;          // +0x00 Gnm BlendControl
    uint32_t m_writeMask;        // +0x04 [V] returned by sub_0b2a3f0
};

struct Ndgi_DepthStencilState    // [V 0xb2a48c..0xb2a4a9]
{
    uint32_t m_control;          // +0x00 Gnm DepthStencilControl
    uint8_t  m_04;               // +0x04 0
    uint8_t  m_05;               // +0x05 [V] stack argument 1
    uint8_t  m_06;               // +0x06 [V] stack argument 2
    uint8_t  m_07;               // +0x07 0
    uint32_t m_stencil[2];       // +0x08 Gnm StencilControl (sub_0df5a80 ...)
};

struct Ndgi_RasterizerState
{
    uint32_t m_primitiveSetup;   // +0x00 (sub_0df51b0 ...)
    uint32_t m_04;               // +0x04 second Gnm control word (sub_0df54b0 ...)
};

struct Ndgi_InputLayoutElem      // 0x28 bytes, cleared then copied from the caller [V 0xb2a6b0]
{
    uint8_t m_data[0x28];
};

struct Ndgi_InputLayout
{
    uint32_t              m_count;      // +0x00
    uint8_t               pad_04[4];
    Ndgi_InputLayoutElem* m_elements;   // +0x08 allocation context 0x2e
};

// Gnm shader binary header as read here: the first word packs flags (bit 23) and a usage-slot
// count (bits 24..31); the code address is (+0x0c << 40) | (+0x08 << 8).
struct Ndgi_GnmShader
{
    union {
        uint32_t m_word0;        // +0x00
        struct {
            uint32_t m_low:23;
            uint32_t m_flag:1;         // bit 23
            uint32_t m_usageCount:8;   // bits 24..31: number of 4-byte usage entries
        } m_bits;
    };
    uint8_t  pad_04[4];
    uint32_t m_08;               // +0x08
    uint32_t m_0c;               // +0x0c
};

struct Ndgi_VertexShader         // [V 0xb2a9b0]
{
    Ndgi_GnmShader* m_shader;    // +0x00
    void*           m_08;        // +0x08 freed with allocation context 0x2f
    uint8_t         pad_10[4];
    Unk_AllocContext m_allocContext;   // +0x14 context the code was allocated with
    uint8_t         m_18[1];     // +0x18 [V sub_0b2aa80 returns its address] (size UNRESOLVED)
};

struct Ndgi_PixelShader          // [V 0xb2aee0]
{
    Ndgi_GnmShader* m_shader;    // +0x00
    Unk_AllocContext m_allocContext;   // +0x08
    bool            m_0c;        // +0x0c shadow shader without bit 0x40 [V 0xb2b040 returns it as bool]
    uint8_t         m_0d[1];     // +0x0d [V sub_0b2af80 returns its address] (size UNRESOLVED)
};

static inline void* Ndgi_ShaderCode(const Ndgi_GnmShader* s)
{
    return (void*)(((uint64_t)s->m_0c << 40) | ((uint64_t)s->m_08 << 8));
}

// Every n-th 4-byte usage entry from `first` must have type 7 or 4 [V 0xb2aab0, 0xb2afb0].
static inline bool Ndgi_UsageTypesOk(const Ndgi_GnmShader* s, uint64_t first)
{
    const uint32_t w = s->m_word0;
    if (w < 0x2000000)
        return true;
    const uint64_t n = w >> 24;
    for (uint64_t i = first; ; ++i) {
        switch (((const uint8_t*)s)[i * 4]) {
        case 7:
        case 4:
            break;
        default:
            return false;
        }
        if (!(i - (first - 2) < n))
            return true;
    }
}

struct Ndgi_UsageEntry           // 4-byte usage entry [V 0xb2ab00, 0xb2c120]
{
    uint8_t m_type;              // +0x00
    uint8_t m_slot;              // +0x01 api slot
    uint8_t m_reg;               // +0x02 user-data register
    union {
        uint8_t m_3;             // +0x03
        struct {
            uint8_t m_wide:1;    // bit 0: 32-byte descriptor, else 16 [V 0xb2c1b0]
            uint8_t m_rest:7;
        } m_3bits;
    };
};

// The 4th byte of the first usage entry of type 10 at `offset`, 0 if none [V 0xb2ab00, 0xb2b000].
static inline uint32_t Ndgi_FindUsage10(const Ndgi_GnmShader* s, uint32_t offset)
{
    const Ndgi_UsageEntry* u = (const Ndgi_UsageEntry*)((const uint8_t*)s + offset);
    for (uint32_t i = 0; i < s->m_bits.m_usageCount; ++i)
        if (u[i].m_type == 10)
            return u[i].m_3;
    return 0;
}

static inline bool Ndgi_HeaderFlag(const Ndgi_GnmShader* s)
{
    return s->m_bits.m_flag || s->m_bits.m_usageCount == 0;
}


// @func 0x00b27270 sym=_ZL11sub_0b27270PcmPKcz
// @func 0x00b27330 sym=_ZL11sub_0b27330PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b27270, sub_0b27330)

// @func 0x00b27450
// Static initialiser of the format table: every entry 'Invalid', then the known formats.
// Entries 0x43..0x45 keep the default.
void sub_0b27450(void)
{
    for (uint32_t i = 0; i < kNumFormats; ++i) {
        g_1972250[i].m_dataFormat = 0;
        g_1972250[i].m_04 = 0;
        g_1972250[i].m_bitSize = 0;
        g_1972250[i].m_name = "Invalid";
    }
    Ndgi_SetFormat(0, 0, 0, 0, "Invalid");
    Ndgi_SetFormat(1, 0xfac70e, 1, 128, "R32G32B32A32Float");
    Ndgi_SetFormat(2, 0xfac70e, 0, 128, "R32G32B32A32Float");
    Ndgi_SetFormat(3, 0xfac40e, 0, 128, "R32G32B32A32Uint");
    Ndgi_SetFormat(4, 0xfac50e, 0, 128, "R32G32B32A32Sint");
    Ndgi_SetFormat(5, 0x3ac70d, 1, 96, "R32G32B32Float");
    Ndgi_SetFormat(6, 0x3ac70d, 0, 96, "R32G32B32Float");
    Ndgi_SetFormat(7, 0x1ac40d, 0, 96, "R32G32B32Uint");
    Ndgi_SetFormat(8, 0x1ac50d, 0, 96, "R32G32B32Sint");
    Ndgi_SetFormat(9, 0xfac70c, 1, 64, "R16G16B16A16Float");
    Ndgi_SetFormat(10, 0xfac70c, 0, 64, "R16G16B16A16Float");
    Ndgi_SetFormat(11, 0xfac00c, 0, 64, "R16G16B16A16Unorm");
    Ndgi_SetFormat(12, 0xfac40c, 0, 64, "R16G16B16A16Uint");
    Ndgi_SetFormat(13, 0xfac10c, 0, 64, "R16G16B16A16Snorm");
    Ndgi_SetFormat(14, 0xfac50c, 0, 64, "R16G16B16A16Sint");
    Ndgi_SetFormat(15, 0x22c70b, 1, 64, "R32G32Float");
    Ndgi_SetFormat(16, 0x22c70b, 0, 64, "R32G32Float");
    Ndgi_SetFormat(17, 0x2c40b, 0, 64, "R32G32Uint");
    Ndgi_SetFormat(18, 0x2c50b, 0, 64, "R32G32Sint");
    Ndgi_SetFormat(19, 0x0, 1, 0, "Invalid");
    Ndgi_SetFormat(20, 0x0, 0, 0, "Invalid");
    Ndgi_SetFormat(21, 0x0, 1, 0, "Invalid");
    Ndgi_SetFormat(22, 0x0, 1, 0, "Invalid");
    Ndgi_SetFormat(23, 0xfac409, 1, 32, "R10G10B10A2Uint");
    Ndgi_SetFormat(24, 0xfac009, 0, 32, "R10G10B10A2Unorm");
    Ndgi_SetFormat(25, 0xfac409, 0, 32, "R10G10B10A2Uint");
    Ndgi_SetFormat(26, 0x3ac706, 0, 32, "R11G11B10Float");
    Ndgi_SetFormat(27, 0xfac40a, 1, 32, "R8G8B8A8Uint");
    Ndgi_SetFormat(28, 0xfac00a, 0, 32, "R8G8B8A8Unorm");
    Ndgi_SetFormat(29, 0xfac90a, 0, 32, "R8G8B8A8UnormSrgb");
    Ndgi_SetFormat(30, 0xfac40a, 0, 32, "R8G8B8A8Uint");
    Ndgi_SetFormat(31, 0xfac10a, 0, 32, "R8G8B8A8Snorm");
    Ndgi_SetFormat(32, 0xfac50a, 0, 32, "R8G8B8A8Sint");
    Ndgi_SetFormat(33, 0x2c405, 1, 32, "R16G16Uint");
    Ndgi_SetFormat(34, 0x22c705, 0, 32, "R16G16Float");
    Ndgi_SetFormat(35, 0x22c005, 0, 32, "R16G16Unorm");
    Ndgi_SetFormat(36, 0x2c405, 0, 32, "R16G16Uint");
    Ndgi_SetFormat(37, 0x22c105, 0, 32, "R16G16Snorm");
    Ndgi_SetFormat(38, 0x2c505, 0, 32, "R16G16Sint");
    Ndgi_SetFormat(39, 0x4404, 1, 32, "R32Uint");
    Ndgi_SetFormat(40, 0x0, 0, 32, "Invalid");
    Ndgi_SetFormat(41, 0x204704, 0, 32, "R32Float");
    Ndgi_SetFormat(42, 0x4404, 0, 32, "R32Uint");
    Ndgi_SetFormat(43, 0x4504, 0, 32, "R32Sint");
    Ndgi_SetFormat(44, 0x0, 1, 32, "Invalid");
    Ndgi_SetFormat(45, 0x0, 0, 32, "Invalid");
    Ndgi_SetFormat(46, 0x0, 1, 32, "Invalid");
    Ndgi_SetFormat(47, 0x0, 1, 32, "Invalid");
    Ndgi_SetFormat(48, 0x2c403, 1, 16, "R8G8Uint");
    Ndgi_SetFormat(49, 0x22c003, 0, 16, "R8G8Unorm");
    Ndgi_SetFormat(50, 0x2c403, 0, 16, "R8G8Uint");
    Ndgi_SetFormat(51, 0x22c103, 0, 16, "R8G8Snorm");
    Ndgi_SetFormat(52, 0x2c503, 0, 16, "R8G8Sint");
    Ndgi_SetFormat(53, 0x4402, 1, 16, "R16Uint");
    Ndgi_SetFormat(54, 0x204702, 0, 16, "R16Float");
    Ndgi_SetFormat(55, 0x204002, 0, 16, "R16Unorm");
    Ndgi_SetFormat(56, 0x204002, 0, 16, "R16Unorm");
    Ndgi_SetFormat(57, 0x4402, 0, 16, "R16Uint");
    Ndgi_SetFormat(58, 0x204102, 0, 16, "R16Snorm");
    Ndgi_SetFormat(59, 0x4502, 0, 16, "R16Sint");
    Ndgi_SetFormat(60, 0x4401, 1, 8, "R8Uint");
    Ndgi_SetFormat(61, 0x204001, 0, 8, "R8Unorm");
    Ndgi_SetFormat(62, 0x4401, 0, 8, "R8Uint");
    Ndgi_SetFormat(63, 0x204101, 0, 8, "R8Snorm");
    Ndgi_SetFormat(64, 0x4501, 0, 8, "R8Sint");
    Ndgi_SetFormat(65, 0x800001, 0, 8, "A8Unorm");
    Ndgi_SetFormat(66, 0x0, 0, 8, "Invalid");
    Ndgi_SetFormat(70, 0xfac023, 1, 4, "Bc1Unorm");
    Ndgi_SetFormat(71, 0xfac023, 0, 4, "Bc1Unorm");
    Ndgi_SetFormat(72, 0xfac923, 0, 4, "Bc1UnormSrgb");
    Ndgi_SetFormat(73, 0xfac024, 1, 8, "Bc2Unorm");
    Ndgi_SetFormat(74, 0xfac024, 0, 8, "Bc2Unorm");
    Ndgi_SetFormat(75, 0xfac924, 0, 8, "Bc2UnormSrgb");
    Ndgi_SetFormat(76, 0xfac025, 1, 8, "Bc3Unorm");
    Ndgi_SetFormat(77, 0xfac025, 0, 8, "Bc3Unorm");
    Ndgi_SetFormat(78, 0xfac925, 0, 8, "Bc3UnormSrgb");
    Ndgi_SetFormat(79, 0x204026, 1, 4, "Bc4Unorm");
    Ndgi_SetFormat(80, 0x204026, 0, 4, "Bc4Unorm");
    Ndgi_SetFormat(81, 0x204126, 0, 4, "Bc4Snorm");
    Ndgi_SetFormat(82, 0x22c027, 1, 8, "Bc5Unorm");
    Ndgi_SetFormat(83, 0x22c027, 0, 8, "Bc5Unorm");
    Ndgi_SetFormat(84, 0x22c127, 0, 8, "Bc5Snorm");
    Ndgi_SetFormat(85, 0x32e010, 0, 16, "B5G6R5Unorm");
    Ndgi_SetFormat(86, 0xf2e011, 0, 16, "B5G5R5A1Unorm");
    Ndgi_SetFormat(87, 0xf2e00a, 0, 32, "B8G8R8A8Unorm");
    Ndgi_SetFormat(88, 0x32e00a, 0, 32, "B8G8R8X8Unorm");
    Ndgi_SetFormat(89, 0xfac009, 0, 32, "R10G10B10A2Unorm");
    Ndgi_SetFormat(90, 0xf2e00a, 1, 32, "B8G8R8A8Unorm");
    Ndgi_SetFormat(91, 0xf2e90a, 0, 32, "B8G8R8A8UnormSrgb");
    Ndgi_SetFormat(92, 0x32e00a, 1, 32, "B8G8R8X8Unorm");
    Ndgi_SetFormat(93, 0x32e90a, 0, 32, "B8G8R8X8UnormSrgb");
    Ndgi_SetFormat(94, 0x3ac028, 1, 8, "Bc6Uf16");
    Ndgi_SetFormat(95, 0x3ac028, 0, 8, "Bc6Uf16");
    Ndgi_SetFormat(96, 0x3ac128, 0, 8, "Bc6Sf16");
    Ndgi_SetFormat(97, 0xfac029, 1, 8, "Bc7Unorm");
    Ndgi_SetFormat(98, 0xfac029, 0, 8, "Bc7Unorm");
    Ndgi_SetFormat(99, 0xfac929, 0, 8, "Bc7UnormSrgb");
    Ndgi_SetFormat(100, 0xf2e70c, 0, 64, "B16G16R16A16Float");
    Ndgi_SetFormat(101, 0xf2e009, 0, 32, "B10G10R10A2Unorm");
    Ndgi_SetFormat(102, sub_0ddf180(2, 0, 0, 0, 0, 4), 0, 16, "Special");
}

// @func 0x00b282a0
uint32_t GetFormat(uint32_t format)
{
    RECON_ASSERT(format < kNumFormats, "format < kNumFormats", NDGI_FILE, "GetFormat", 0xe6);
    return g_1972250[format].m_dataFormat;
}

// INFERRED: inline accessor, also inlined into GetFormatBitSize [V 0xb285c4].
static inline uint8_t Ndgi_GetBitSize(uint32_t format)
{
    RECON_ASSERT(format < kNumFormats, "format < kNumFormats", NDGI_FILE, "GetBitSize", 0xec);
    return g_1972250[format].m_bitSize;
}

// @func 0x00b28300
uint32_t GetBitSize(uint32_t format)
{
    return Ndgi_GetBitSize(format);
}

// @func 0x00b28360
uint32_t sub_0b28360(int32_t blend)
{
    return kBlendMultiplierToGnm[blend];
}

// @func 0x00b28370
uint32_t sub_0b28370(int32_t gnm)
{
    return kBlendMultiplierFromGnm[gnm];
}

// @func 0x00b28380
uint32_t sub_0b28380(int32_t func)
{
    return kBlendFuncToGnm[func];
}

// @func 0x00b28390
uint32_t sub_0b28390(int32_t gnm)
{
    return kBlendFuncFromGnm[gnm];
}

// @func 0x00b283a0
uint32_t sub_0b283a0(uint32_t value)
{
    return value;
}

// @func 0x00b283b0
uint32_t sub_0b283b0(uint32_t value)
{
    return value;
}

// @func 0x00b283c0
uint32_t sub_0b283c0(int32_t func)
{
    return kCompareFuncToGnm[func];
}

// @func 0x00b283d0
uint32_t sub_0b283d0(int32_t mode)
{
    return kAddressModeToGnm[mode];
}

// @func 0x00b283e0
// Split a filter code into three filter selections and a comparison flag (codes 9..17 compare).
// Codes 8 and 17 return true and leave the three outputs untouched.  INFERRED roles: min, mag
// and mip filters of a D3D-style filter enum.
bool sub_0b283e0(uint32_t filter, uint32_t* pA, uint32_t* pB, uint32_t* pC, bool* pCompare)
{
    switch (filter) {
    case 1:  *pA = 0; *pB = 0; *pC = 2; *pCompare = false; return false;
    case 2:  *pA = 0; *pB = 1; *pC = 1; *pCompare = false; return false;
    case 3:  *pA = 0; *pB = 1; *pC = 2; *pCompare = false; return false;
    case 4:  *pA = 1; *pB = 0; *pC = 1; *pCompare = false; return false;
    case 5:  *pA = 1; *pB = 0; *pC = 2; *pCompare = false; return false;
    case 6:  *pA = 1; *pB = 1; *pC = 1; *pCompare = false; return false;
    case 7:  *pA = 1; *pB = 1; *pC = 2; *pCompare = false; return false;
    case 8:  *pCompare = false; return true;
    case 9:  *pA = 0; *pB = 0; *pC = 1; *pCompare = true; return false;
    case 10: *pA = 0; *pB = 0; *pC = 2; *pCompare = true; return false;
    case 11: *pA = 0; *pB = 1; *pC = 1; *pCompare = true; return false;
    case 12: *pA = 0; *pB = 1; *pC = 2; *pCompare = true; return false;
    case 13: *pA = 1; *pB = 0; *pC = 1; *pCompare = true; return false;
    case 14: *pA = 1; *pB = 0; *pC = 2; *pCompare = true; return false;
    case 15: *pA = 1; *pB = 1; *pC = 1; *pCompare = true; return false;
    case 16: *pA = 1; *pB = 1; *pC = 2; *pCompare = true; return false;
    case 17: *pCompare = true; return true;
    default: *pA = 0; *pB = 0; *pC = 1; *pCompare = false; return false;
    }
}

// @func 0x00b284f0
uint32_t sub_0b284f0(int32_t index)
{
    if (!((uint32_t)index < 0x11))
        RECON_TRAP();   // assertion without a handler call: bare trap [V 0xb28503]
    if ((uint32_t)index < 0x11)
        return k1177340[index];
    return 4;
}

// @func 0x00b28510
uint32_t sub_0b28510(uint32_t value)
{
    // A four-case switch whose values map to themselves (folded to a range test) [V 0xb28510].
    switch (value) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    default:
        RECON_TRAP();   // [V 0xb28518]
        return 0;
    }
}

// @func 0x00b28520
uint32_t sub_0b28520(int32_t index)
{
    if (!((uint32_t)index < 5))
        RECON_TRAP();   // [V 0xb28533]
    if ((uint32_t)index < 5)
        return k1177390[index];
    return 0;
}

// @func 0x00b28540
uint32_t sub_0b28540(int32_t index)
{
    if (!((uint32_t)index < 6))
        RECON_TRAP();   // [V 0xb28553]
    if ((uint32_t)index < 6)
        return k11773b0[index];
    return 0;
}

// @func 0x00b28560
// One of 32 64-byte records of g_1972cd0 (extern: reached through the GOT [V 0xb28567]).
Unk_1972cd0* sub_0b28560(uint32_t index)
{
    return &g_1972cd0[index & 0x1f];
}

// @func 0x00b28580
// [N assert function 'GetFormatBitSize']; the placeholder name is kept (unk/render.h users).
uint32_t sub_0b28580(uint32_t format)
{
    RECON_ASSERT(format < kNumFormats, "format < kNumFormats", NDGI_FILE, "GetFormatBitSize", 0x1f9);
    return Ndgi_GetBitSize(format);
}

// @func 0x00b28610
const char* GetFormatString(uint32_t format)
{
    RECON_ASSERT(format < kNumFormats, "format < kNumFormats", NDGI_FILE, "GetFormatString", 0x1ff);
    return g_1972250[format].m_name;
}

// @func 0x00b28670
bool sub_0b28670(void)
{
    return sub_0e091d0() == 1;
}

static uint32_t g_19728c0[0x100];   // module handles [V 0xb286a4: 0x400 bytes]

// @func 0x00b28690
// True when libSceGpuDebugger is among the loaded modules.
bool IsGpuDebuggerPrxLoaded(void)
{
    memset(g_19728c0, 0, sizeof(g_19728c0));
    size_t count;
    int32_t ret = sceKernelGetModuleList((int32_t*)g_19728c0, 0x100, &count);
    RECON_ASSERTF(ret == 0, "SCE_OK == ret", NDGI_FILE, "IsGpuDebuggerPrxLoaded", 0x217,
                  "ERROR: sceKernelGetModuleList returned 0x%08X\n", ret);
    if (!count)
        return false;
    const uint32_t* pHandle = g_19728c0;
    for (size_t i = 0; i < count; ++i, ++pHandle) {
        Unk_KernelModuleInfo info;
        info.m_size = 0x160;
        ret = sceKernelGetModuleInfo((int32_t)*pHandle, &info);
        RECON_ASSERTF(ret == 0, "SCE_OK == ret", NDGI_FILE, "IsGpuDebuggerPrxLoaded", 0x222,
                      "ERROR: sceKernelGetModuleInfo returned 0x%08X\n", ret);
        if (strstr(info.m_name, "libSceGpuDebugger"))
            return true;
    }
    return false;
}

uint32_t g_19734d4;          // [V 0xb28d20] external: addressed through lea

// @func 0x00b28810
// Flip: build a small "Flip" context for this frame, make it write the frame's three labels
// (g_1972cd0[frame & 31]: +0x28 cleared, +0x20 set to the frame number at end of pipe, +0x18
// cleared), then queue a submit-and-flip request.  With g_181a770[+0x34] set, wait until the GPU
// has written the frame number.
void sub_0b28810(void)
{
    uint8_t* fp = sub_09b1f00();
    const uint64_t frame = *(const uint64_t*)fp;
    Unk_AllocContext ctx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0x800, (void*)"Flip", 0xffffffff, (void*)frame, &ctx);
    Unk_1972cd0* rec = &g_1972cd0[frame & 0x1f];
    *(uint64_t*)(rec->pad_30 + 8) = frame;                  // +0x38
    *(Unk_1972cd0**)(fp + 0x9e8) = rec;
    Unk_GnmxGfxContext* g = (Unk_GnmxGfxContext*)pCtx;
    sub_0dfbb30(g, 0x16);
    sub_0dfc9a0(g, 4, 0, rec->m_28, 4, 0, 0, 0);
    *(uint64_t*)rec->m_28 = 0;
    sub_0dfc9a0(g, 4, 0, rec->m_20, 2, frame, 0, 0);
    *(int64_t*)rec->m_20 = -1;
    sub_0dfca30(g, 4, 0, rec->m_18, 2, 1, 0, 0);
    *(uint64_t*)rec->m_18 = 0;
    sub_0dfd020(g);
    // Draw and constant command-buffer sizes: end - begin, computed in 32 bits [V 0xb28939].
    const uint8_t* c = (const uint8_t*)pCtx;
    const uint32_t drawSize = *(const uint32_t*)(c + 0x10) - *(const uint32_t*)(c + 0x00);
    const uint32_t constSize = *(const uint32_t*)(c + 0x90) - *(const uint32_t*)(c + 0x80);
    Unk_AllocContext ctx2 = { 0x32 };
    Unk_SubmitRequest* req = (Unk_SubmitRequest*)sub_0c81270(sizeof(Unk_SubmitRequest), &ctx2, 0x10);
    req->m_00 = true;
    req->m_08 = (Unk_FrameParams*)fp;
    req->m_28 = *(void* const*)(c + 0x00);
    req->m_30 = constSize != 0 ? *(void* const*)(c + 0x80) : NULL;
    req->m_38 = drawSize;
    req->m_3c = constSize;
    req->m_40 = g_181a770[0x30] ? 2 : 1;
    *(uint64_t*)&req->m_50 = sub_0b3a620();                 // stored as 64 bits [V 0xb289c3]
    *(int64_t*)&req->m_48 = (int32_t)sub_0b3a660();         // sign-extended [V 0xb289cc]
    req->m_58 = (int64_t)frame;
    sub_0b49e50(req);
    if (g_181a770[0x34]) {
        while (*(const uint64_t*)rec->m_20 != frame)
            sub_0c823f0(1);
    }
}

// Pending submission recorded in g_1a392d0 (0x30 bytes each from +0x00, count at +0x18000)
// [V 0xb28b20..0xb28c05].  File-local view; the writer is not reconstructed.
struct Ndgi_PendingSubmit
{
    uint64_t    m_00[2];   // +0x00 copied to the entry's +0x00 / +0x08
    void*       m_10;      // +0x10 -> entry +0x10
    uint32_t    m_18;      // +0x18 -> entry +0x18
    uint32_t    m_1c;      // +0x1c -> entry +0x1c
    int64_t     m_20;      // +0x20 id; -1 = none
    const char* m_28;      // +0x28 -> entry +0x30 (name)
};

// Id of the last pending submission seen by 0xb28a30 (-1 after a dummy context was inserted).
// INFERRED: defined in this TU (.data, initial value -1 [V 0x1538308]).
static int64_t g_1538308 = -1;

static inline void Ndgi_CopySubmit(Unk_SubmitEntry* e, const Ndgi_PendingSubmit* s)
{
    e->m_18 = s->m_18;
    e->m_10 = s->m_10;
    e->m_1c = s->m_1c;
    memcpy(e, s->m_00, 0x10);
    e->m_30 = s->m_28;
    memset(e->pad_38, 0, 0x10);
}

// @func 0x00b28a30
// Submit the pending command buffers recorded in g_1a392d0 (when submits are allowed and
// g_181a770[+0x32] is clear, or when `force` is set).  With g_181a770[+0x35] the allocators of
// contexts 0x31..0x33 get their +0x40 call first.  Each pending submission becomes an entry of the
// frame's submit list; with pDummy, a submission whose id repeats the previous one is preceded by
// pDummy's command buffers as "Dummy Context".  The new entries are queued as one request.
void sub_0b28a30(void* pDummy, uint32_t force)
{
    const bool allowed = sub_0e09000();
    if (!(allowed && !g_181a770[0x32]) && !(uint8_t)force)
        return;
    if (g_181a770[0x35]) {
        for (uint32_t id = 0x31; id <= 0x33; ++id) {
            Unk_AllocContext ctx = { id };
            Unk_Allocator* a = sub_0c7d170(&ctx);
            ((void (*)(Unk_Allocator*))a->vtbl->slot_00[8])(a);   // +0x40
        }
    }
    sub_09b33b0();
    Unk_FrameParams* fp = (Unk_FrameParams*)sub_09b1f00();
    (void)g_1a392d0.m_18000;
    const uint64_t first = fp->m_9f8;
    int32_t count = g_1a392d0.m_18000;
    Unk_FrameParams* fp2 = (Unk_FrameParams*)sub_09b1f00();
    if (count != 0) {
        Unk_SubmitEntry* entries = fp2->m_9f0;
        const Ndgi_PendingSubmit* s = (const Ndgi_PendingSubmit*)&g_1a392d0;
        for (; count != 0; --count, ++s) {
            if (pDummy) {
                const int64_t id = s->m_20;
                if (id != -1) {
                    if (g_1538308 == id || (id == 1 && g_1538308 == 1)) {
                        const uint8_t* c = (const uint8_t*)pDummy;
                        Unk_SubmitEntry* e = &entries[fp2->m_9f8++];
                        e->m_08 = *(void* const*)(c + 0x00);
                        e->m_18 = *(const uint32_t*)(c + 0x10) - *(const uint32_t*)(c + 0x00);
                        e->m_10 = *(void* const*)(c + 0x80);
                        e->m_1c = *(const uint32_t*)(c + 0x90) - *(const uint32_t*)(c + 0x80);
                        e->m_00 = NULL;
                        e->m_30 = "Dummy Context";
                        memset(e->pad_38, 0, 0x10);
                        *e->m_20 = *(const int64_t*)fp2;
                        g_1538308 = -1;
                    } else {
                        g_1538308 = id;
                    }
                }
            }
            Ndgi_CopySubmit(&entries[fp2->m_9f8++], s);
        }
    }
    const uint64_t n = fp->m_9f8 - first;
    Unk_AllocContext ctx = { 0x32 };
    Unk_SubmitRequest* req = (Unk_SubmitRequest*)sub_0c81270(sizeof(Unk_SubmitRequest), &ctx, 0x10);
    req->m_00 = false;
    req->m_01 = g_181a770[0x33] ? (bool)(g_181a770[0x34] ^ 1) : false;
    req->m_08 = fp;
    req->m_10 = (int64_t)n;
    req->m_18 = &fp->m_9f0[first];
    *(uint8_t**)req->pad_20 = fp->m_a00;
    sub_0b49e50(req);
    __sync_lock_test_and_set(&g_1a392d0.m_18000, 0);
}

// @func 0x00b28d20
void sub_0b28d20(uint32_t value)
{
    g_19734d4 = value;
}

// @func 0x00b28d30
// Post-increment of g_19734d4 (not atomic).
uint32_t sub_0b28d30(void)
{
    return g_19734d4++;
}

// File-local views of three objects whose constructors are here (types UNRESOLVED).
struct Ndgi_Obj180               // [V 0xb28d40, 0xb28d60]
{
    uint8_t      m_000[0x180];
    uint64_t     m_180;
    uint8_t      pad_188[8];
    Unk_SpinLock m_lock;         // +0x190
};

struct Ndgi_Obj200               // [V 0xb29030]
{
    uint8_t      pad_000[0x200];
    uint64_t     m_200[2];
    int64_t      m_210;          // -1
    uint64_t     m_218[4];
    uint64_t     m_238[4];
    uint8_t      pad_258[0x88];
    Unk_SpinLock m_lock;         // +0x2e0
};

static inline void Ndgi_ClearLock(Unk_SpinLock* pLock)
{
    __sync_lock_test_and_set(&pLock->m_word, (int64_t)0);
}

// @func 0x00b28d40
void sub_0b28d40(void* p)
{
    Ndgi_Obj180* self = (Ndgi_Obj180*)p;
    self->m_180 = 0;
    Ndgi_ClearLock(&self->m_lock);
    self->m_lock.field_10 = 0;
}

// @func 0x00b28d60
void sub_0b28d60(void* p)
{
    Ndgi_Obj180* self = (Ndgi_Obj180*)p;
    Ndgi_ClearLock(&self->m_lock);
    memset(self->m_000, 0, sizeof(self->m_000));
    self->m_180 = 0;
}

// Callback node chained from the slots of Ndgi_Obj180 (+0x80 + 8*i) [V 0xb28fd0].
struct Ndgi_Callback
{
    void         (*m_fn)(void*);   // +0x00
    void*          m_arg;          // +0x08
    Ndgi_Callback* m_next;         // +0x10
};

// @func 0x00b28dd0
// Add (assert text): reserve the lowest free callback slot of `self` (bitmap +0x180) under its
// lock, start the slot's list with the context's pending callbacks (+0xe898), and have the GPU
// write the slot's dword (+0x00 + 4*i) at end of pipe.
void sub_0b28dd0(void* p, Unk_GfxContext* pCtx)
{
    Ndgi_Obj180* self = (Ndgi_Obj180*)p;
    uint32_t* counts = (uint32_t*)self->m_000;
    uint64_t* lists = (uint64_t*)(self->m_000 + 0x80);
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    const uint64_t bits = self->m_180;
    const uint64_t freeBit = ~bits & (bits + 1);   // lowest clear bit
    uint64_t freeCallbackIndex = ~0ULL;
    if (freeBit)
        freeCallbackIndex = 63 - (uint64_t)__builtin_clzll(freeBit);
    RECON_ASSERTF(freeCallbackIndex != ~0ULL, "freeCallbackIndex != ~0ULL", NDGI_FILE, "Add", 0x582,
                  "Too many command buffers with callback submitted!");
    (&self->m_180)[freeCallbackIndex >> 6] |= (uint64_t)1 << (freeCallbackIndex & 63);
    counts[freeCallbackIndex] = 0;
    lists[freeCallbackIndex] = ((Unk_NdgiDeviceContext*)pCtx)->field_e898;
    sub_0dfc9a0((Unk_GnmxGfxContext*)pCtx, 4, 0, &counts[freeCallbackIndex], 1, 1, 0, 0);
    Unk_SpinLockRelease(&self->m_lock.m_word);
}

// @func 0x00b28f30
// Under the lock at +0x190, run every slot (0..31) whose bit is set in +0x180: call each chained
// callback with its argument, then clear the bit, the list head (+0x80) and the dword (+0x00).
void sub_0b28f30(void* p)
{
    Ndgi_Obj180* self = (Ndgi_Obj180*)p;
    uint32_t* counts = (uint32_t*)self->m_000;                    // +0x00, 32 dwords
    Ndgi_Callback** lists = (Ndgi_Callback**)(self->m_000 + 0x80); // +0x80, 32 heads
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    for (uint64_t i = 0; i < 0x20; ++i) {
        uint64_t* bits = &self->m_180 + (i >> 6);   // the original indexes words by i / 64 (always 0)
        if (!((*bits >> i) & 1))
            continue;
        for (Ndgi_Callback* c = lists[i]; c; c = c->m_next)
            c->m_fn(c->m_arg);
        *bits &= ~((uint64_t)1 << i);
        lists[i] = NULL;
        counts[i] = 0;
    }
    Unk_SpinLockRelease(&self->m_lock.m_word);
}

// @func 0x00b29030
void sub_0b29030(void* p)
{
    Ndgi_Obj200* self = (Ndgi_Obj200*)p;
    self->m_200[0] = 0;
    self->m_200[1] = 0;
    self->m_210 = -1;
    Ndgi_ClearLock(&self->m_lock);
    self->m_lock.field_10 = 0;
    memset(self->m_218, 0, sizeof(self->m_218) + sizeof(self->m_238));
}

// Argument of the GPU event thread 0xb29420 [V 0xb29437 / 0xb2943a].
struct Ndgi_EventThreadArg
{
    Ndgi_Obj200* m_00;     // +0x00 object holding the event queues (+0x218 + 8 * index)
    uint32_t     m_08;     // +0x08 queue kind; 0x40 = frame events [V 0xb2996e]
    int32_t      m_0c;     // +0x0c queue index
};

// @func 0x00b29070
// Set up the GPU job-signal object: 32 empty signal entries and their labels (allocation context
// 0x2e), eight event queues (+0x218; Gnm event 0x40 on the first, events 0..6 on the others,
// only the last result checked) and one handler thread per queue (0xb29420), each with the
// argument block at +0x258 + 16*i: {this, event kind, index}.
// Original bug, kept: the queue name is formatted into a buffer that is never used; every queue is
// created as "GPU NdJob Sync Queue" [V 0xb2913d].
void sub_0b29070(void* p)
{
    Ndgi_Obj200* self = (Ndgi_Obj200*)p;
    Unk_AllocContext ctx = { 0x2e };
    self->m_200[0] = (uint64_t)sub_0c812c0(0x100, &ctx, 0x10);
    for (uint32_t i = 0; i < 0x20; ++i) {
        *(uint64_t*)(self->pad_000 + i * 16) = 0;
        *(uint32_t*)(self->pad_000 + i * 16 + 8) = 0;
        ((uint64_t*)self->m_200[0])[i] = 0;
    }
    SceKernelEqueue* queues = (SceKernelEqueue*)self->m_218;   // m_218[4] and m_238[4]
    char name[0x20];
    for (int64_t i = 0; i < 8; ++i) {
        if (i != 0)
            snprintf(name, sizeof(name), "GPU NdJob Sync Compute%d Queue", (int32_t)(i - 1));
        else
            snprintf(name, sizeof(name), "GPU NdJob Sync GfxEop Queue");
        const int32_t ret = sceKernelCreateEqueue(&queues[i], "GPU NdJob Sync Queue");
        if (ret != 0) {
            sub_0c84610(6);
            sub_0c84a70("sceKernelCreateEqueue failed! 0x%08X\n", ret);
            return;
        }
    }
    Ndgi_EventThreadArg* args = (Ndgi_EventThreadArg*)((uint8_t*)p + 0x258);
    for (int32_t i = 0; i < 8; ++i) {
        args[i].m_00 = self;
        args[i].m_0c = i;
    }
    args[0].m_08 = 0x40;
    for (uint32_t i = 1; i < 8; ++i)
        args[i].m_08 = i - 1;
    sub_0e08e70(queues[0], 0x40, NULL);
    sub_0e08e70(queues[1], 0, NULL);
    sub_0e08e70(queues[2], 1, NULL);
    sub_0e08e70(queues[3], 2, NULL);
    sub_0e08e70(queues[4], 3, NULL);
    sub_0e08e70(queues[5], 4, NULL);
    sub_0e08e70(queues[6], 5, NULL);
    const int32_t ret = sub_0e08e70(queues[7], 6, NULL);
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sce::Gnm::addEqEvent failed! 0x%08X\n", ret);
        return;
    }
    for (int64_t i = 0; i < 8; ++i) {
        char threadName[0x20];
        if (i != 0)
            snprintf(threadName, sizeof(threadName), "GPU Interrupts Handler Compute%d", (int32_t)(i - 1));
        else
            snprintf(threadName, sizeof(threadName), "GPU Interrupts Handler GfxEop");
        Unk_ThreadAttr attr;
        attr.field_00 = 0x4000;
        attr.field_08 = 0x2bb;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 0;
        int64_t len = (int32_t)strlen(threadName);
        if ((int32_t)len > 0x1f)
            len = 0x1f;
        strncpy(attr.field_14, threadName, len);
        attr.field_14[len] = 0;
        Unk_Thread thread = CreateThread(&attr, sub_0b29420, &args[i]);
        sub_0c82720(&thread);
    }
    sub_103af00();
}

// @func 0x00b29420
// GPU event thread: wait on the queue (1 ms timeout unless g_181a770[+0x7ce] is set) for up to 8
// events; graphics events (filter -14) go to ProcessGpuEvent, any other is reported with the time
// since start-up.  After each batch, broadcast g_1a391d0.  Runs until the queue slot is cleared.
void* sub_0b29420(void* pArg)
{
    Ndgi_EventThreadArg* arg = (Ndgi_EventThreadArg*)pArg;
    Ndgi_Obj200* obj = arg->m_00;
    const int64_t index = arg->m_0c;
    while (obj->m_218[index] != 0) {
        SceKernelEqueue eq = (SceKernelEqueue)obj->m_218[index];
        int32_t count = 0;
        uint32_t timeout = 1000;
        SceKernelEvent events[8];
        const int32_t ret = sceKernelWaitEqueue(eq, events, 8, &count, g_181a770[0x7ce] ? NULL : &timeout);
        if (ret == (int32_t)0x8002003c)   // timed out
            continue;
        if (ret != 0) {
            sub_0c84610(6);
            sub_0c84a70("Can't Read Gfx EventQueue Properly - 0x%08X\n", ret);
            continue;
        }
        for (int64_t i = 0; i < count; ++i) {
            const int32_t filter = sceKernelGetEventFilter(&events[i]);
            if (filter == -14) {
                ProcessGpuEvent(pArg, &events[i]);
                continue;
            }
            const uint64_t delta = __builtin_ia32_rdtsc() - g_1b76778;
            const uint64_t freq = g_153d958;
            const uint64_t q = delta / freq;
            const float t = (float)q + (float)(delta - q * freq) / (float)freq;
            sub_0c84610(6);
            sub_0c84a70("%.7f - Unknown Event Occurred (%d)\n", (double)t, filter);
        }
        Lock(&g_1a391b0, 0xffffffff);
        Broadcast(&g_1a391d0, &g_1a391b0);
        Unlock(&g_1a391b0);
    }
    return NULL;
}

static inline void Ndgi_DeleteEqueue(uint64_t* pSlot)
{
    const int32_t ret = sceKernelDeleteEqueue((SceKernelEqueue)*pSlot);
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sceKernelDeleteEqueue failed! 0x%08X\n", ret);
    }
    *pSlot = 0;
}

// @func 0x00b29690
// Tear down the eight event queues at +0x218..+0x250: remove the Gnm events (event 0x40 on the
// first queue, 0..6 on the others; only the last result is checked), delete each queue and clear
// its slot, then call the empty 0x103af10.
void sub_0b29690(void* p)
{
    uint64_t* q = (uint64_t*)((uint8_t*)p + 0x218);   // m_218[4] and m_238[4] of Ndgi_Obj200
    sub_0e08e80((SceKernelEqueue)q[0], 0x40);
    sub_0e08e80((SceKernelEqueue)q[1], 0);
    sub_0e08e80((SceKernelEqueue)q[2], 1);
    sub_0e08e80((SceKernelEqueue)q[3], 2);
    sub_0e08e80((SceKernelEqueue)q[4], 3);
    sub_0e08e80((SceKernelEqueue)q[5], 4);
    sub_0e08e80((SceKernelEqueue)q[6], 5);
    const int32_t ret = sub_0e08e80((SceKernelEqueue)q[7], 6);
    if (ret != 0) {
        sub_0c84610(6);
        sub_0c84a70("sce::Gnm::deleteEqEvent failed! 0x%08X\n", ret);
    }
    for (int i = 0; i < 8; ++i)
        Ndgi_DeleteEqueue(&q[i]);
    sub_103af10();
}

// @func 0x00b29920
// ProcessGpuEvent (assert text).  For the frame event (thread kind 0x40, event data 0x40), walk up
// to five frames past the last finished one (+0x210): each frame whose end-of-pipe slot
// (g_1972cd0[frame & 31].m_18) reads 1 is finished — check its markers (first one only for the
// frame-params links), stamp the time into the record (+0x30) and the frame params' end-of-pipe
// tick, clear the slot and advance +0x210; stop at the first unfinished frame.  Then, under the
// lock at +0x2e0, every job-signal entry whose label was written updates its job counter
// (mode 0: set 0, 1: +1, 2: -1) and is freed.
void ProcessGpuEvent(void* pArg, SceKernelEvent* pEvent)
{
    Ndgi_EventThreadArg* arg = (Ndgi_EventThreadArg*)pArg;
    Ndgi_Obj200* obj = arg->m_00;
    const uint32_t kind = arg->m_08;
    const uint64_t data = sceKernelGetEventData(pEvent);
    (void)sceKernelGetEventData(pEvent);
    (void)sceKernelGetEventUserData(pEvent);
    (void)sceKernelGetEventId(pEvent);
    (void)sceKernelGetEventFilter(pEvent);
    if (kind == 0x40 && (uint16_t)data == 0x40) {
        (void)__builtin_ia32_rdtsc();
        const uint64_t end = (uint64_t)obj->m_210 + 6;
        bool first = true;
        for (uint64_t frame = (uint64_t)obj->m_210 + 1; frame < end; ++frame) {
            Unk_1972cd0* frameMarkers = &g_1972cd0[frame & 0x1f];
            const int64_t state = *(const int64_t*)frameMarkers->m_18;
            if (first && state == 1) {
                Unk_FrameParams* pRenderFrameParams = (Unk_FrameParams*)sub_09b1e60((int64_t)frame);
                RECON_ASSERT(*(Unk_1972cd0* const*)((const uint8_t*)pRenderFrameParams + 0x9e8) == frameMarkers,
                             "pRenderFrameParams->m_pGpuFrameMarkers == &frameMarkers", "", "ProcessGpuEvent", 0x63d);
                RECON_ASSERT(*(const uint64_t*)pRenderFrameParams == frame,
                             "pRenderFrameParams->m_frameNumber == expectedFrameNumber", "", "ProcessGpuEvent", 0x63e);
                RECON_ASSERT(*(const uint64_t*)frameMarkers->m_20 == frame,
                             "*frameMarkers.m_frameWriteBack == expectedFrameNumber", "", "ProcessGpuEvent", 0x643);
                first = false;
            }
            if (state != 1)
                break;
            RECON_ASSERT(*(const uint64_t*)frameMarkers->m_20 == frame,
                         "*frameMarkers.m_frameWriteBack == expectedFrameNumber", "", "ProcessGpuEvent", 0x64a);
            uint64_t* stamp = (uint64_t*)frameMarkers->pad_30;   // +0x30
            *stamp = __builtin_ia32_rdtsc();
            Unk_FrameParams* fp = (Unk_FrameParams*)sub_09b1e60((int64_t)frame);
            fp->m_gfxEopTick = *stamp;
            *(uint64_t*)frameMarkers->m_18 = 0;
            obj->m_210 = (int64_t)frame;
        }
    }
    Unk_SpinLockAcquire(&obj->m_lock.m_word);
    uint64_t bits = obj->m_200[1];
    uint64_t index = bits ? (uint64_t)__builtin_ctzll(bits) : ~0ULL;
    while (index != ~0ULL) {
        uint64_t* word = &obj->m_200[1] + (index >> 6);
        const uint64_t bit = (uint64_t)1 << (index & 63);
        if (((const uint64_t*)obj->m_200[0])[index] != 0) {
            uint8_t* slot = obj->pad_000 + index * 16;
            Unk_JobHandle* counter = *(Unk_JobHandle**)slot;
            uint32_t* mode = (uint32_t*)(slot + 8);
            volatile int64_t* value = (volatile int64_t*)&counter->field_20;
            switch (*mode) {
            case 0:
                __sync_lock_test_and_set(value, 0);
                sub_0c6a820(counter, 0);
                break;
            case 1:
                sub_0c6a820(counter, __sync_fetch_and_add(value, 1) + 1);
                break;
            case 2:
                sub_0c6a820(counter, __sync_fetch_and_add(value, -1) - 1);
                break;
            default:
                break;
            }
            *(Unk_JobHandle**)slot = NULL;
            *mode = 0;
            *word &= ~bit;
        }
        const uint64_t rest = *word & ~(bit | (bit - 1));   // entries above this one
        index = rest ? (index & ~63ull) + (uint64_t)__builtin_ctzll(rest) : ~0ULL;
    }
    Unk_SpinLockRelease(&obj->m_lock.m_word);
}

// @func 0x00b29cd0
// AllocJobSignalEntry (assert text): under the lock at +0x2e0, take the lowest free entry of the
// bitmap at +0x208 (GpuJobSystemCounterSync), store {pCounter, value} in its 16-byte slot at
// +0x00 + 16*index, clear its label in the array at +0x200 and return the label's address.
void* AllocJobSignalEntry(void* pPool, void* pCounter, uint32_t value)
{
    Ndgi_Obj200* self = (Ndgi_Obj200*)pPool;
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    RECON_ASSERT(pCounter, "pCounter", "", "AllocJobSignalEntry", 0x6e5);
    const uint64_t bits = self->m_200[1];
    const uint64_t freeBit = ~bits & (bits + 1);   // lowest clear bit
    uint64_t index = ~0ULL;
    if (freeBit)
        index = 63 - __builtin_clzll(freeBit);
    RECON_ASSERTF(index != ~0ULL, "index != ~0ULL", "", "AllocJobSignalEntry", 0x6e8,
                  "Increase GpuJobSystemCounterSync::kMaxEntries!");
    uint8_t* slot = self->pad_000 + index * 16;
    *(void**)slot = pCounter;
    *(uint32_t*)(slot + 8) = value;
    uint64_t* label = (uint64_t*)self->m_200[0] + index;
    *label = 0;
    (&self->m_200[1])[index >> 6] |= (uint64_t)1 << (index & 63);
    Unk_SpinLockRelease(&self->m_lock.m_word);
    return label;
}

// @func 0x00b29e50
// Sampler state: allocate one sampler (four dwords) in the device pools and fill it.  `a` (1..17)
// selects the filter bits of the third dword through a jump table [V 0x1176430]; b / c / d are
// address modes (kAddressModeToGnm, indexed without a range check), f0 / f1 the LOD range
// (clamped to 0..15.996, 8.8 fixed point), f2 the LOD bias (x256), e goes to bits 12..14 of the
// first dword and, for the anisotropic cases, f selects the anisotropy ratio.  g is not read.
bool sub_0b29e50(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, float f0, float f1, float f2, uint32_t e, uint32_t f, const void* g)
{
    (void)pDevice;
    (void)g;
    uint32_t* s = (uint32_t*)AllocateSamplerState(&g_1961d20, 1);
    *ppOut = s;
    if (!s)
        return false;
    uint32_t xy = 0x4000000, mip = 0, z = 0;
    bool aniso = false;
    switch (a) {
    case 1:  case 10: xy = 0x8000000;                              break;
    case 2:  case 11:                  mip = 0x400000;             break;
    case 3:  case 12: xy = 0x8000000;  mip = 0x400000;             break;
    case 4:  case 13:                                z = 0x100000; break;
    case 5:  case 14: xy = 0x8000000;                z = 0x100000; break;
    case 6:  case 15:                  mip = 0x400000; z = 0x100000; break;
    case 7:  case 16: xy = 0x8000000;  mip = 0x400000; z = 0x100000; break;
    case 8:  case 17: aniso = true;    xy = 0;                     break;
    default:                                                       break;   // includes 9
    }
    memset(s, 0, 0x10);
    *(uint64_t*)(s + 1) = 0x0500000000fff000ull;
    s = (uint32_t*)*ppOut;
    uint32_t w0 = (s[0] & 0xfffffe00) | (kAddressModeToGnm[(int32_t)b] & 7) |
                  ((kAddressModeToGnm[(int32_t)c] & 7) << 3) | ((kAddressModeToGnm[(int32_t)d] & 7) << 6);
    s[0] = w0;
    uint32_t w2 = s[2] & 0xf00fffff;
    if (aniso) {
        w2 |= 0x8f00000;
        w0 &= 0xfffff1ff;
        s[2] = w2;
        if (f >= 9)
            w0 |= 0x800;
        else if (f >= 5)
            w0 |= 0x600;
        else if (f >= 3)
            w0 |= 0x400;
        else if (f >= 2)
            w0 |= 0x200;
        s[0] = w0;
    } else {
        w2 = mip | z | w2 | xy;
        s[2] = w2;
    }
    s[3] = (s[3] & 0x3fffffff) | 0x40000000;
    const float lodMax = 15.99609375f;
    float lo = f0 > 0.0f ? f0 : 0.0f;
    float hi = f1 > 0.0f ? f1 : 0.0f;
    hi = hi < lodMax ? hi : lodMax;
    lo = lo < lodMax ? lo : lodMax;
    const int32_t maxLod = (int32_t)((double)hi * 256.0);
    const int32_t minLod = (int32_t)((double)lo * 256.0);
    s[1] = (s[1] & 0xff000000) | (((uint32_t)maxLod << 12) & 0xfff000) | ((uint32_t)minLod & 0xfff);
    s[2] = (w2 & 0xfff00000) | ((uint32_t)(int32_t)(f2 * 256.0f) & 0x3fff);
    s[0] = ((e & 7) << 12) | (w0 & 0xffef0fff);
    return true;
}

// @func 0x00b2a090
void sub_0b2a090(void** pp)
{
    if (*pp) {
        sub_0b38010(&g_1961d20, *pp);
        *pp = NULL;
    }
}

// @func 0x00b2a0c0
// Sampler word 2 bits 0..13 = value * 256 (fixed point) [V 0x1176418 = 256.0].
void sub_0b2a0c0(void** ppSampler, float value)
{
    uint32_t* s = (uint32_t*)*ppSampler;
    s[2] = ((int32_t)(value * 256.0f) & 0x3fff) | (s[2] & 0xfff00000);
}

// @func 0x00b2a0f0
// Rewrites the sampler's filter fields: unless word 0 bits 12..14 are set, either clear the
// two 2-bit fields of word 2 at bits 20 / 22 back to their base value (value == -1) or set
// word 0 bits 9..11 to `value` and re-encode them.  UNRESOLVED: the meaning of the fields.
void sub_0b2a0f0(void** ppSampler, uint32_t value)
{
    uint32_t* s = (uint32_t*)*ppSampler;
    const uint32_t w0 = s[0];
    if (w0 & 0x7000)
        return;
    const uint32_t w2 = s[2];
    const uint32_t lo = (w2 >> 20) & 3;
    const uint32_t hi = (w2 >> 22) & 3;
    const uint32_t rest = w2 & 0xff0fffff;
    if (value == ~0u) {
        uint32_t a = lo == 2 ? 0 : lo << 20;
        a = lo == 3 ? 0x100000 : a;
        uint32_t b = hi << 22;
        b = hi == 2 ? 0 : b;
        b = hi == 3 ? 0x400000 : b;
        s[2] = a | rest | b;
        return;
    }
    uint32_t a = lo ? lo << 20 : 0x200000;
    a = lo == 1 ? 0x300000 : a;
    uint32_t b = hi ? hi << 22 : 0x800000;
    b = hi == 1 ? 0xc00000 : b;
    s[2] = a | rest | b;
    s[0] = (w0 & 0xfffff1ff) | ((value & 7) << 9);
}

// @func 0x00b2a1b0
Unk_SSharp GetSSharp(void** ppSampler)
{
    RECON_ASSERT(*ppSampler, "m_pNdgiObject", NDGI_FILE, "GetSSharp", 0x783);
    const uint32_t* s = (const uint32_t*)*ppSampler;
    Unk_SSharp r;
    r.m_regs[0] = s[0];
    r.m_regs[1] = s[1];
    r.m_regs[2] = s[2];
    r.m_regs[3] = s[3];
    return r;
}

// @func 0x00b2a220
// A blend state with default settings.
bool sub_0b2a220(void** ppOut)
{
    Ndgi_BlendState* p = (Ndgi_BlendState*)AllocateBlendState(&g_1961d20, 1);
    *ppOut = p;
    if (!p)
        return false;
    sub_0df5090(&p->m_control);
    return true;
}

// @func 0x00b2a260
// Blend state.  Arguments by register order (unk/render.h): b enable, c / d source and
// destination colour multipliers, e colour function, f / g source and destination alpha
// multipliers (f == 8 becomes 6, g == 2 becomes 4), h alpha function, mask the write mask.
bool sub_0b2a260(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, uint32_t e, uint32_t f, uint32_t g, uint32_t h, uint32_t mask)
{
    (void)pDevice;
    (void)a;
    Ndgi_BlendState* p = (Ndgi_BlendState*)AllocateBlendState(&g_1961d20, 1);
    *ppOut = p;
    if (!p)
        return false;
    sub_0df5090(&p->m_control);
    sub_0df50a0(&((Ndgi_BlendState*)*ppOut)->m_control, (uint8_t)b);
    sub_0df50c0(&((Ndgi_BlendState*)*ppOut)->m_control, kBlendMultiplierToGnm[(int32_t)c],
                kBlendFuncToGnm[(int32_t)e], kBlendMultiplierToGnm[(int32_t)d]);
    const int64_t srcAlpha = f == 8 ? 6 : (int32_t)f;
    const int64_t dstAlpha = g == 2 ? 4 : (int32_t)g;
    sub_0df50e0(&((Ndgi_BlendState*)*ppOut)->m_control, kBlendMultiplierToGnm[srcAlpha],
                kBlendFuncToGnm[(int32_t)h], kBlendMultiplierToGnm[dstAlpha]);
    sub_0df5110(&((Ndgi_BlendState*)*ppOut)->m_control, true);
    ((Ndgi_BlendState*)*ppOut)->m_writeMask = mask;
    return true;
}

// @func 0x00b2a350
void sub_0b2a350(void** pp)
{
    if (*pp) {
        sub_0b374a0(&g_1961d20, *pp);
        *pp = NULL;
    }
}

// @func 0x00b2a380
uint32_t sub_0b2a380(void** ppBlend)
{
    return sub_0df5130((const uint32_t*)*ppBlend);
}

// @func 0x00b2a390
uint32_t sub_0b2a390(void** ppBlend)
{
    return kBlendMultiplierFromGnm[(int32_t)sub_0df5140((const uint32_t*)*ppBlend)];
}

// @func 0x00b2a3b0
uint32_t sub_0b2a3b0(void** ppBlend)
{
    return kBlendMultiplierFromGnm[(int32_t)sub_0df5160((const uint32_t*)*ppBlend)];
}

// @func 0x00b2a3d0
uint32_t sub_0b2a3d0(void** ppBlend)
{
    return kBlendFuncFromGnm[(int32_t)sub_0df5150((const uint32_t*)*ppBlend)];
}

// @func 0x00b2a3f0
uint32_t sub_0b2a3f0(void** ppBlend)
{
    return ((const Ndgi_BlendState*)*ppBlend)->m_writeMask;
}

// @func 0x00b2a400
// Depth-stencil state.  Arguments by register order (unk/render.h): a to sub_0df5910, b and c
// to sub_0df58b0, d to sub_0df5920, e / f two bytes stored at +5 / +6, g / i / h and k / m / l
// the two stencil op triples (compare table), j to sub_0df58d0, n to sub_0df58f0.
// UNRESOLVED: the Gnm meaning of each setter.
bool sub_0b2a400(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, uint32_t e, uint32_t f, uint32_t g, uint32_t h, uint32_t i,
                 uint32_t j, uint32_t k, uint32_t l, uint32_t m, uint32_t n)
{
    (void)pDevice;
    Ndgi_DepthStencilState* p = (Ndgi_DepthStencilState*)AllocateDepthStencilState(&g_1961d20, 1);
    *ppOut = p;
    if (!p)
        return false;
    sub_0df58a0(&p->m_control);
    sub_0df5910(&((Ndgi_DepthStencilState*)*ppOut)->m_control, (uint8_t)a);
    sub_0df58b0(&((Ndgi_DepthStencilState*)*ppOut)->m_control, (uint8_t)b, c);
    sub_0df5920(&((Ndgi_DepthStencilState*)*ppOut)->m_control, (uint8_t)d);
    sub_0df58d0(&((Ndgi_DepthStencilState*)*ppOut)->m_control, j);
    sub_0df5930(&((Ndgi_DepthStencilState*)*ppOut)->m_control, true);
    sub_0df58f0(&((Ndgi_DepthStencilState*)*ppOut)->m_control, n);
    Ndgi_DepthStencilState* q = (Ndgi_DepthStencilState*)*ppOut;
    *(uint32_t*)&q->m_04 = 0;
    q = (Ndgi_DepthStencilState*)*ppOut;
    q->m_04 = 0;
    q->m_05 = (uint8_t)e;
    q->m_06 = (uint8_t)f;
    q->m_07 = 0;
    sub_0df5a80(q->m_stencil);
    sub_0df5a90(((Ndgi_DepthStencilState*)*ppOut)->m_stencil, kCompareFuncToGnm[(int32_t)g],
                kCompareFuncToGnm[(int32_t)i], kCompareFuncToGnm[(int32_t)h]);
    sub_0df5ab0(((Ndgi_DepthStencilState*)*ppOut)->m_stencil, kCompareFuncToGnm[(int32_t)k],
                kCompareFuncToGnm[(int32_t)m], kCompareFuncToGnm[(int32_t)l]);
    return true;
}

// @func 0x00b2a520
void sub_0b2a520(void** pp)
{
    if (*pp) {
        sub_0b37870(&g_1961d20, *pp);
        *pp = NULL;
    }
}

// @func 0x00b2a550
// Rasterizer state.  Arguments by register order (unk/render.h): a (+1, twice) to
// sub_0df51e0, b (values >= 4 become 0) to sub_0df51c0, c inverted to sub_0df51d0 and the
// first stack argument inverted (twice) to sub_0df55d0.  UNRESOLVED: the Gnm meanings.
bool sub_0b2a550(void** ppOut, Unk_GfxDevice* pDevice, uint32_t a, uint32_t b, uint32_t c,
                 uint32_t d, float f0, float f1, uint32_t e, uint32_t f, uint32_t g,
                 uint32_t h)
{
    (void)pDevice;
    (void)f0;
    (void)f1;
    (void)f;
    (void)g;
    (void)h;
    Ndgi_RasterizerState* p = (Ndgi_RasterizerState*)AllocateRasterizerState(&g_1961d20, 1);
    *ppOut = p;
    if (!p)
        return false;
    const uint8_t stack0 = (uint8_t)e;
    sub_0df51b0(&p->m_primitiveSetup);
    sub_0df51c0(&((Ndgi_RasterizerState*)*ppOut)->m_primitiveSetup, b < 4 ? b : 0);
    sub_0df51d0(&((Ndgi_RasterizerState*)*ppOut)->m_primitiveSetup, (uint8_t)c ^ 1);
    const uint32_t mode = (uint8_t)a + 1;
    sub_0df51e0(&((Ndgi_RasterizerState*)*ppOut)->m_primitiveSetup, mode, mode);
    sub_0df54b0(&((Ndgi_RasterizerState*)*ppOut)->m_04);
    const uint32_t inv = stack0 ^ 1;
    sub_0df55d0(&((Ndgi_RasterizerState*)*ppOut)->m_04, inv, inv);
    sub_0df5550(&((Ndgi_RasterizerState*)*ppOut)->m_04, 1);
    (void)d;
    return true;
}

// @func 0x00b2a610
void sub_0b2a610(void** pp)
{
    if (*pp) {
        sub_0b37c40(&g_1961d20, *pp);
        *pp = NULL;
    }
}

// @func 0x00b2a640
// Input layout: a copy of `count` 0x28-byte elements (allocation context 0x2e).
bool sub_0b2a640(void** ppOut, Unk_GfxDevice* pDevice, const void* pElements, uint32_t count)
{
    (void)pDevice;
    Ndgi_InputLayout* p = (Ndgi_InputLayout*)AllocateInputLayout(&g_1961d20, 1);
    *ppOut = p;
    if (!p)
        return false;
    p->m_count = count;
    Unk_AllocContext ctx = { 0x2e };
    const size_t size = (size_t)count * sizeof(Ndgi_InputLayoutElem);
    Ndgi_InputLayoutElem* elems = (Ndgi_InputLayoutElem*)sub_0c811e0(size, &ctx);
    for (uint32_t i = 0; i < count; ++i)
        memset(&elems[i], 0, sizeof(elems[i]));
    ((Ndgi_InputLayout*)*ppOut)->m_elements = elems;
    memcpy(elems, pElements, size);
    return true;
}

// @func 0x00b2a6f0
void sub_0b2a6f0(void** pp)
{
    if (!*pp)
        return;
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = { 0x2e };
    sub_0c7e290(&ctx);
    Ndgi_InputLayout* p = (Ndgi_InputLayout*)*pp;
    if (p->m_elements) {
        sub_0c81070(p->m_elements);
        p = (Ndgi_InputLayout*)*pp;
    }
    sub_0b370d0(&g_1961d20, p);
    *pp = NULL;
}

// @func 0x00b2a750
uint32_t sub_0b2a750(void** ppLayout)
{
    return ((const Ndgi_InputLayout*)*ppLayout)->m_count;
}

// Shader description filled by sub_0ddce60 (SDK) [V 0xb2b40b].
struct Ndgi_ShaderInfo
{
    const uint8_t* m_header;
    const void*    m_code;
    uint32_t       m_codeSize;
    uint32_t       pad_14;
};

static inline void Ndgi_SetCodeAddress(Ndgi_GnmShader* h, uint64_t code)
{
    h->m_08 = (uint32_t)(code >> 8);
    h->m_0c = (uint32_t)(code >> 40);
}

// Size of a Gnm vertex-type shader header [V 0xb2b0c7].
static inline uint32_t Ndgi_VsHeaderSize(const uint8_t* h)
{
    const uint16_t w = *(const uint16_t*)(h + 0x24);   // one 16-bit load [V 0xb2a7e7]
    return ((h[3] + (w & 0xff)) * 4 + (w >> 8) * 2 + 0x2b) & 0xffc;
}

static const uint32_t kGraphicsScratchNum1KByteChunksPerWave = 1280;   // [N] value [V 0xb2a8e9: 0x140000]

// @func 0x00b2a760
// Vertex shader Create: the object comes from the vertex-shader pool (0xb381a0).  pData is either
// a raw block (magic 0x6000: header size +4, code size +8, header at +0x10, code after it) or an
// SDK shader file parsed by sub_0ddce60 (rejected unless header +0x0c is -1).  The code goes to
// the caller's allocation context, the header into pool memory, the name (its last 0x67
// characters) to +0x18; then the scratch size per wave is checked and the fetch shader is built
// in allocation context 0x2f (+0x08, modifier at +0x10).  `a` (r8) is not read.
bool sub_0b2a760(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData,
                 uint64_t a, const char* name, bool b)
{
    (void)pDevice;
    (void)a;
    (void)b;
    Ndgi_VertexShader* vs = (Ndgi_VertexShader*)sub_0b381a0(&g_1961d20, 1);
    *ppOut = vs;
    if (!vs)
        return false;
    const uint32_t* raw = (const uint32_t*)pData;
    Ndgi_ShaderInfo info;
    uint32_t headerSize;
    const void* header;
    const void* code;
    uint32_t codeSize;
    if (raw[0] == 0x6000) {
        headerSize = raw[1];
        header = raw + 4;
        codeSize = raw[2];
        code = (const uint8_t*)pData + 0x10 + headerSize;
    } else {
        sub_0ddce60(&info, pData);
        if (*(const int32_t*)(info.m_header + 0xc) != -1)
            return false;
        header = info.m_header;
        code = info.m_code;
        codeSize = info.m_codeSize;
        headerSize = Ndgi_VsHeaderSize(info.m_header);
        vs = (Ndgi_VertexShader*)*ppOut;
    }
    vs->m_allocContext = *pAllocCtx;
    const int64_t n = (int32_t)codeSize;
    Unk_AllocContext ctx = *pAllocCtx;
    // Q14: the size check of a new[] with a signed count (sub_0c813a0 as operator new[]).
    void* pCode = sub_0c813a0(n < 0 ? ~0ull : (uint64_t)n, &ctx, 0x100);
    Ndgi_GnmShader* hdr = (Ndgi_GnmShader*)AllocateOrbisMemoryBuffer(&g_1961d20, headerSize, 0x100, 1);
    memcpy(pCode, code, n);
    memcpy(hdr, header, (int32_t)headerSize);
    vs = (Ndgi_VertexShader*)*ppOut;
    vs->m_shader = hdr;
    Ndgi_SetCodeAddress(hdr, (uint64_t)pCode);
    const size_t len = strlen(name);
    const size_t count = len > 0x66 ? 0x67 : len;
    const size_t offset = len > 0x66 ? len - 0x67 : 0;
    memcpy(vs->m_18, name + offset, count);
    ((Ndgi_VertexShader*)*ppOut)->m_18[count] = 0;
    const uint32_t scratchSizePerWave = (uint32_t)*(const uint16_t*)((const uint8_t*)((Ndgi_VertexShader*)*ppOut)->m_shader + 6) << 8;
    RECON_ASSERTF(scratchSizePerWave <= kGraphicsScratchNum1KByteChunksPerWave * 1024,
                  "scratchSizePerWave <= orbis::kGraphicsScratchNum1KByteChunksPerWave * 1024", "",
                  "Create", 0x8af,
                  "Graphics scratch buffer size must be increased. Set kGraphicsScratchNum1KByteChunksPerWave to %d",
                  ((uint64_t)scratchSizePerWave + 0x3ff) >> 10);
    const uint32_t fetchSize = sub_0dd7d00(((Ndgi_VertexShader*)*ppOut)->m_shader);
    Unk_AllocContext ctx2 = { 0x2f };
    void* fetch = sub_0c813a0(fetchSize, &ctx2, 4);
    vs = (Ndgi_VertexShader*)*ppOut;
    vs->m_08 = fetch;
    sub_0dd7d80(fetch, vs->pad_10, vs->m_shader);
    return true;
}

// @func 0x00b2a9b0
// Release a vertex shader: its code (with the context it was allocated in), the 0x2f
// allocation at +0x08, the Gnm shader and the object.
void sub_0b2a9b0(void** ppShader)
{
    Ndgi_VertexShader* vs = (Ndgi_VertexShader*)*ppShader;
    if (!vs)
        return;
    void* code = Ndgi_ShaderCode(vs->m_shader);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = ((Ndgi_VertexShader*)*ppShader)->m_allocContext;
    sub_0c7e290(&ctx);
    if (code)
        sub_0c81070(code);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx2 = { 0x2f };
    sub_0c7e290(&ctx2);
    vs = (Ndgi_VertexShader*)*ppShader;
    if (vs->m_08) {
        sub_0c81070(vs->m_08);
        vs = (Ndgi_VertexShader*)*ppShader;
    }
    sub_0b383b0(&g_1961d20, vs->m_shader, 1);
    sub_0b38220(&g_1961d20, *ppShader, 1);
    *ppShader = NULL;
}

// @func 0x00b2aa80
void* sub_0b2aa80(void** ppShader)
{
    return ((Ndgi_VertexShader*)*ppShader)->m_18;
}

// @func 0x00b2aa90
bool sub_0b2aa90(void** ppShader)
{
    return Ndgi_HeaderFlag(((Ndgi_VertexShader*)*ppShader)->m_shader);
}

// @func 0x00b2aab0
bool sub_0b2aab0(void** ppShader)
{
    return Ndgi_UsageTypesOk(((Ndgi_VertexShader*)*ppShader)->m_shader, 0xb);
}

// @func 0x00b2ab00
uint32_t sub_0b2ab00(void** ppShader)
{
    return Ndgi_FindUsage10(((Ndgi_VertexShader*)*ppShader)->m_shader, 0x28);
}

// @func 0x00b2ab40
// Pixel shader Create (its own assert names 'Create', line 0x9c9).  The database name is the
// function inlined into it, whose asserts carry the name patchShaderEnableInterpolationAtSample:
// that part runs on every shader in this build.  The object comes from the pixel-shader pool
// (0xb38270); pData is a raw block (magic 0x6000) or an SDK shader file (rejected unless header
// +0x0c is -1).  Code and header are copied as for the vertex shader.  The patch then switches
// SPI_PS_INPUT_ENA / _ADDR (+0x20 / +0x24) from centre to sample interpolation, sets the field
// at +0x2c to 2 (bits 16..17) and bits 2..3 of the byte at +0x12.  With bPatchDepth, the control
// word at +0x30 is changed too: shaders with bits 0x140 get (w & ~0x30) | 0x20; otherwise, for
// names containing ".DepthOnly." or ".Shadow.", bits 0x1030 are cleared, else bit 0x1000 is set.
// +0x0c records "shadow shader without bit 0x40"; the last 0x72 characters of the name go to +0x0d.
// `a` (r8) is not read.
bool patchShaderEnableInterpolationAtSample(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx,
                                            const void* pData, uint64_t a, const char* name, bool bPatchDepth)
{
    (void)pDevice;
    (void)a;
    Ndgi_PixelShader* ps = (Ndgi_PixelShader*)sub_0b38270(&g_1961d20, 1);
    *ppOut = ps;
    if (!ps)
        return false;
    const uint32_t* raw = (const uint32_t*)pData;
    Ndgi_ShaderInfo info;
    uint32_t headerSize;
    const void* header;
    const void* code;
    uint32_t codeSize;
    if (raw[0] == 0x6000) {
        headerSize = raw[1];
        codeSize = raw[2];
        header = raw + 4;
        code = (const uint8_t*)pData + 0x10 + headerSize;
    } else {
        sub_0ddce60(&info, pData);
        if (*(const int32_t*)(info.m_header + 0xc) != -1)
            return false;
        code = info.m_code;
        codeSize = info.m_codeSize;
        header = info.m_header;
        headerSize = (info.m_header[0x38] * 2 + (*(const uint32_t*)info.m_header >> 24) * 4 + 0x3f) & 0xffc;
        ps = (Ndgi_PixelShader*)*ppOut;
    }
    ps->m_allocContext = *pAllocCtx;
    const int64_t n = (int32_t)codeSize;
    Unk_AllocContext ctx = *pAllocCtx;
    // Q14: the size check of a new[] with a signed count (sub_0c813a0 as operator new[]).
    void* pCode = sub_0c813a0(n < 0 ? ~0ull : (uint64_t)n, &ctx, 0x100);
    uint8_t* hdr = (uint8_t*)AllocateOrbisMemoryBuffer(&g_1961d20, headerSize, 0x100, 1);
    memcpy(pCode, code, n);
    memcpy(hdr, header, (int32_t)headerSize);
    const bool bShadow = strstr(name, ".DepthOnly.") != NULL || strstr(name, ".Shadow.") != NULL;
    ((Ndgi_PixelShader*)*ppOut)->m_shader = (Ndgi_GnmShader*)hdr;
    uint32_t* spiPsInputEna = (uint32_t*)(hdr + 0x20);
    uint32_t* spiPsInputAddr = (uint32_t*)(hdr + 0x24);
    RECON_ASSERT(*spiPsInputEna == *spiPsInputAddr,
                 "pPsShader->m_psStageRegisters.m_spiPsInputEna == pPsShader->m_psStageRegisters.m_spiPsInputAddr",
                 "", "patchShaderEnableInterpolationAtSample", 0x958);
    RECON_ASSERT(!(*spiPsInputEna & 1), "spiPsInput.ps_persp_sample_en == 0", "",
                 "patchShaderEnableInterpolationAtSample", 0x95b);
    RECON_ASSERT(*spiPsInputEna & 2, "spiPsInput.ps_persp_center_en == 1", "",
                 "patchShaderEnableInterpolationAtSample", 0x95c);
    RECON_ASSERT(!(*spiPsInputEna & 4), "spiPsInput.ps_persp_centroid_en == 0", "",
                 "patchShaderEnableInterpolationAtSample", 0x95d);
    const uint32_t input = (*spiPsInputEna & 0xfffffffc) | 1;
    *spiPsInputEna = input;
    *spiPsInputAddr = input;
    *(uint32_t*)(hdr + 0x2c) = (*(const uint32_t*)(hdr + 0x2c) & 0xfffcffff) | 0x20000;
    hdr[0x12] |= 0xc;
    if (bPatchDepth) {
        uint32_t* w = (uint32_t*)((uint8_t*)((Ndgi_PixelShader*)*ppOut)->m_shader + 0x30);
        uint32_t v = *w;
        if (v & 0x140)
            v = (v & 0xffffffcf) | 0x20;
        else if (bShadow)
            v &= 0xffffefcf;
        else
            v |= 0x1000;
        *w = v;
    }
    ps = (Ndgi_PixelShader*)*ppOut;
    Ndgi_SetCodeAddress(ps->m_shader, (uint64_t)pCode);
    ps->m_0c = bShadow ? !(((const uint8_t*)ps->m_shader)[0x30] & 0x40) : false;
    const size_t len = strlen(name);
    const size_t count = len > 0x71 ? 0x72 : len;
    memcpy(ps->m_0d, name + (len > 0x71 ? len - 0x72 : 0), count);
    ((Ndgi_PixelShader*)*ppOut)->m_0d[count] = 0;
    const uint32_t scratchSizePerWave = (uint32_t)*(const uint16_t*)((const uint8_t*)((Ndgi_PixelShader*)*ppOut)->m_shader + 6) << 8;
    RECON_ASSERTF(scratchSizePerWave <= kGraphicsScratchNum1KByteChunksPerWave * 1024,
                  "scratchSizePerWave <= orbis::kGraphicsScratchNum1KByteChunksPerWave * 1024", "",
                  "Create", 0x9c9,
                  "Graphics scratch buffer size must be increased. Set kGraphicsScratchNum1KByteChunksPerWave to %d",
                  ((uint64_t)scratchSizePerWave + 0x3ff) >> 10);
    return true;
}

// @func 0x00b2aee0
// Release a pixel shader: its code, the Gnm shader and the object.
void sub_0b2aee0(void** ppShader)
{
    Ndgi_PixelShader* ps = (Ndgi_PixelShader*)*ppShader;
    if (!ps)
        return;
    void* code = Ndgi_ShaderCode(ps->m_shader);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = ((Ndgi_PixelShader*)*ppShader)->m_allocContext;
    sub_0c7e290(&ctx);
    if (code)
        sub_0c81070(code);
    sub_0b383b0(&g_1961d20, ((Ndgi_PixelShader*)*ppShader)->m_shader, 1);
    sub_0b382f0(&g_1961d20, *ppShader, 1);
    *ppShader = NULL;
}

// @func 0x00b2af80
void* sub_0b2af80(void** ppShader)
{
    return ((Ndgi_PixelShader*)*ppShader)->m_0d;
}

// @func 0x00b2af90
bool sub_0b2af90(void** ppShader)
{
    return Ndgi_HeaderFlag(((Ndgi_PixelShader*)*ppShader)->m_shader);
}

// @func 0x00b2afb0
bool sub_0b2afb0(void** ppShader)
{
    return Ndgi_UsageTypesOk(((Ndgi_PixelShader*)*ppShader)->m_shader, 0x10);
}

// @func 0x00b2b000
uint32_t sub_0b2b000(void** ppShader)
{
    return Ndgi_FindUsage10(((Ndgi_PixelShader*)*ppShader)->m_shader, 0x3c);
}

// ================================ batch 2 (0xb2b040 - 0xb2ded0) ================================

// Geometry shader: two Gnm headers (the one at +0x08 embeds a second header after its usage
// table) and the allocation context of their code [V 0xb2b050, 0xb2b220].
struct Ndgi_GeometryShader
{
    Ndgi_GnmShader* m_00;            // +0x00
    Ndgi_GnmShader* m_08;            // +0x08
    Unk_AllocContext m_allocContext;  // +0x10
};

// Compute shader [V 0xb2b3d0, 0xb2b630].
struct Ndgi_ComputeShader
{
    uint8_t         pad_00[8];
    Ndgi_GnmShader* m_shader;        // +0x08
    Unk_AllocContext m_allocContext;  // +0x10
    char            m_name[0x6c];    // +0x14 the last 0x6b characters of the name
};

// What sub_0ddce60 / sub_0ddce90 fill in: header, code and code size [V 0xb2b087].
// The ndgi compute context (0x1b38 bytes, allocation context 0x2e / 0x31 / 0x32).  File-local
// view: no other TU reads its members.  Names from the asserts where tagged [N].
struct Ndgi_ComputeContext
{
    void*              m_callback;       // +0x0000 ComputeContextBufferFullCallback
    void*              m_userData;       // +0x0008 the handle (void**) that owns this object
    uint64_t           m_10;             // +0x0010 start of the Gnmx command buffer member
    uint64_t           pad_18;
    uint64_t           m_20;             // +0x0020
    uint8_t            pad_28[0x1958 - 0x28];
    uint8_t            m_1958;           // +0x1958 passed to the dispatch call
    uint8_t            pad_1959[0x1adc - 0x1959];
    uint8_t            m_1adc;           // +0x1adc when set, sub_0ddc6e0(+0x50) runs before a dispatch
    uint8_t            pad_1add[3];
    void*              m_1ae0;           // +0x1ae0 command memory
    void**             m_shader;         // +0x1ae8 current compute shader handle
    uint32_t*          m_extUserData;    // +0x1af0 extended user data (registers 16 and up)
    uint32_t           m_srtStart;       // +0x1af8 user register of the shader resource table
    uint32_t           m_srtDataCount;   // +0x1afc [N 'm_pNdgiObject->m_srtDataCount']
    void*              m_1b00;           // +0x1b00 freed with operator delete
    volatile uint64_t* m_1b08;           // +0x1b08 completion label
    volatile uint64_t* m_1b10;           // +0x1b10 start time stamp (written by the GPU)
    volatile uint64_t* m_1b18;           // +0x1b18 end time stamp (written by the GPU)
    double             m_1b20;           // +0x1b20 seconds between the two
    Unk_JobHandle*     m_1b28;           // +0x1b28 job counter to wait on
    uint8_t            m_1b30;           // +0x1b30
    bool               m_1b31;           // +0x1b31 closed flag, read back as bool [V 0xb2d120]
    uint8_t            pad_1b32[6];
};

static inline Unk_GnmxDcb* Ndgi_Dcb(Ndgi_ComputeContext* p)
{
    return (Unk_GnmxDcb*)((char*)p + 0x10);
}

static inline Ndgi_ComputeContext* Ndgi_Cmp(void** ppCompute)
{
    return (Ndgi_ComputeContext*)*ppCompute;
}

// The ndgi compute queue, 0xa0 bytes [V 0xb2d280].  File-local view.
struct Ndgi_ComputeQueue
{
    uint8_t      m_cmpQueue[8];      // +0x00 [N 'm_cmpQueue'] Gnmx compute queue (size UNRESOLVED)
    uint32_t     m_id;               // +0x08 non-zero while mapped (isMapped) [V 0xb2d45c]
    uint8_t      pad_0c[0x4c];
    uint32_t     m_ringSize;         // +0x58 bytes
    uint8_t      pad_5c[4];
    void*        m_ring;             // +0x60
    uint32_t*    m_readPtr;          // +0x68
    uint32_t     m_pipe;             // +0x70
    uint32_t     m_queue;            // +0x74
    uint8_t      pad_78[8];
    Unk_SpinLock m_lock;             // +0x80
};

static inline Ndgi_ComputeQueue* Ndgi_Queue(void** ppQueue)
{
    return (Ndgi_ComputeQueue*)*ppQueue;
}

static inline Unk_NdgiDeviceContext* Ndgi_View(Unk_GfxContext* pCtx)
{
    return (Unk_NdgiDeviceContext*)pCtx;
}

// @func 0x00b2b040
bool sub_0b2b040(void** ppShader)
{
    return ((const Ndgi_PixelShader*)*ppShader)->m_0c;
}

// @func 0x00b2b050
// Geometry shader: copies both headers into pool memory and both code blocks into memory of
// the caller's allocation context, and links them.  `size`, `name` (r8 / r9) and `bFlag` (stack)
// are not read; the only caller passes them [V 0xb3da54].
bool sub_0b2b050(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData,
                 uint64_t size, const char* name, bool bFlag)
{
    (void)pDevice;
    (void)size;
    (void)name;
    (void)bFlag;
    Ndgi_GeometryShader* gs = (Ndgi_GeometryShader*)sub_0b38400(&g_1961d20, 1);
    *ppOut = gs;
    if (!gs)
        return false;
    Ndgi_ShaderInfo b;
    Ndgi_ShaderInfo a;
    sub_0ddce90(&b, &a, pData);
    ((Ndgi_GeometryShader*)*ppOut)->m_allocContext = *pAllocCtx;
    Unk_AllocContext ctxA = *pAllocCtx;
    void* codeA = sub_0c813a0(a.m_codeSize, &ctxA, 0x100);
    Ndgi_GnmShader* hdrA =
        (Ndgi_GnmShader*)AllocateOrbisMemoryBuffer(&g_1961d20, Ndgi_VsHeaderSize(a.m_header), 0x100, 1);
    memcpy(codeA, a.m_code, a.m_codeSize);
    memcpy(hdrA, a.m_header, Ndgi_VsHeaderSize(a.m_header));
    Unk_AllocContext ctxB = *pAllocCtx;
    void* codeB = sub_0c813a0(b.m_codeSize, &ctxB, 0x100);
    uint32_t n = *(const uint32_t*)b.m_header >> 24;
    Ndgi_GnmShader* hdrB = (Ndgi_GnmShader*)AllocateOrbisMemoryBuffer(
        &g_1961d20, Ndgi_VsHeaderSize(b.m_header + n * 4 + 0x38) + n * 4 + 0x38, 0x100, 1);
    memcpy(codeB, b.m_code, b.m_codeSize);
    n = *(const uint32_t*)b.m_header >> 24;
    memcpy(hdrB, b.m_header, Ndgi_VsHeaderSize(b.m_header + n * 4 + 0x38) + n * 4 + 0x38);
    gs = (Ndgi_GeometryShader*)*ppOut;
    gs->m_08 = hdrB;
    Ndgi_SetCodeAddress(hdrB, (uint64_t)codeB);
    // The header embedded after hdrB's usage table gets the code of the first shader.
    Ndgi_SetCodeAddress((Ndgi_GnmShader*)((uint8_t*)hdrB + ((uint8_t*)hdrB)[3] * 4 + 0x38), (uint64_t)codeA);
    gs->m_00 = hdrA;
    Ndgi_SetCodeAddress(hdrA, (uint64_t)codeA);
    return true;
}

// @func 0x00b2b220
void sub_0b2b220(void** ppShader)
{
    if (!*ppShader)
        return;
    void* code = Ndgi_ShaderCode(((Ndgi_GeometryShader*)*ppShader)->m_00);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = ((Ndgi_GeometryShader*)*ppShader)->m_allocContext;
    sub_0c7e290(&ctx);
    if (code)
        sub_0c81070(code);
    code = Ndgi_ShaderCode(((Ndgi_GeometryShader*)*ppShader)->m_08);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx2 = ((Ndgi_GeometryShader*)*ppShader)->m_allocContext;
    sub_0c7e290(&ctx2);
    if (code)
        sub_0c81070(code);
    sub_0b383b0(&g_1961d20, ((Ndgi_GeometryShader*)*ppShader)->m_08, 1);
    sub_0b383b0(&g_1961d20, ((Ndgi_GeometryShader*)*ppShader)->m_00, 1);
    sub_0b38480(&g_1961d20, *ppShader, 1);
    *ppShader = NULL;
}

// @func 0x00b2b320
bool sub_0b2b320(void** ppShader)
{
    return Ndgi_HeaderFlag(((Ndgi_GeometryShader*)*ppShader)->m_08);
}

// @func 0x00b2b340
bool sub_0b2b340(void** ppShader)
{
    return Ndgi_UsageTypesOk(((Ndgi_GeometryShader*)*ppShader)->m_08, 0xf);
}

// @func 0x00b2b390
uint32_t sub_0b2b390(void** ppShader)
{
    return Ndgi_FindUsage10(((Ndgi_GeometryShader*)*ppShader)->m_08, 0x38);
}

static const uint32_t kComputeScratchNum1KByteChunksPerWave = 13;   // [N] value [V 0xb2b4f9: 0x3400]

// @func 0x00b2b3d0
// Compute shader: header into pool memory, code into the caller's allocation context, the
// name (its last 0x6b characters), then a check of the scratch size per wave.  The assert
// names its function 'Create'.  `a` (r8) and `b` (stack; the caller passes 0 [V 0xb3da24]) are not read.
bool sub_0b2b3d0(void** ppOut, Unk_GfxDevice* pDevice, const Unk_AllocContext* pAllocCtx, const void* pData,
                 uint64_t a, const char* name, bool b)
{
    (void)pDevice;
    (void)a;
    (void)b;
    Ndgi_ComputeShader* cs = (Ndgi_ComputeShader*)sub_0b384d0(&g_1961d20, 1);
    *ppOut = cs;
    if (!cs)
        return false;
    Ndgi_ShaderInfo info;
    sub_0ddce60(&info, pData);
    ((Ndgi_ComputeShader*)*ppOut)->m_allocContext = *pAllocCtx;
    Unk_AllocContext ctx = *pAllocCtx;
    void* code = sub_0c813a0(info.m_codeSize, &ctx, 0x100);
    Ndgi_GnmShader* hdr = (Ndgi_GnmShader*)AllocateOrbisMemoryBuffer(
        &g_1961d20,
        (*(const uint32_t*)info.m_header >> 24) * 4 + (*(const uint16_t*)(info.m_header + 0x24) & 0xfc) + 0x28,
        0x100, 1);
    memcpy(code, info.m_code, info.m_codeSize);
    memcpy(hdr, info.m_header,
           (*(const uint32_t*)info.m_header >> 24) * 4 + (*(const uint16_t*)(info.m_header + 0x24) & 0xfc) + 0x28);
    cs = (Ndgi_ComputeShader*)*ppOut;
    cs->m_shader = hdr;
    Ndgi_SetCodeAddress(hdr, (uint64_t)code);
    const size_t len = strlen(name);
    const size_t count = len > 0x6a ? 0x6b : len;
    const size_t offset = len > 0x6a ? len - 0x6b : 0;
    memcpy(cs->m_name, name + offset, count);
    ((Ndgi_ComputeShader*)*ppOut)->m_name[count] = 0;
    const uint64_t scratchSizePerWave =
        (uint64_t)*(const uint16_t*)((const uint8_t*)((Ndgi_ComputeShader*)*ppOut)->m_shader + 6) << 8;
    RECON_ASSERTF((uint32_t)scratchSizePerWave <= kComputeScratchNum1KByteChunksPerWave * 1024,
                  "scratchSizePerWave <= orbis::kComputeScratchNum1KByteChunksPerWave * 1024", NDGI_FILE,
                  "Create", 0xa83,
                  "Compute scratch buffer size must be increased. Set kComputeScratchNum1KByteChunksPerWave to %d.",
                  (scratchSizePerWave + 0x3ff) >> 10);
    return true;
}

// @func 0x00b2b580
bool sub_0b2b580(void** ppShader)
{
    return Ndgi_HeaderFlag(((Ndgi_ComputeShader*)*ppShader)->m_shader);
}

// @func 0x00b2b5a0
bool sub_0b2b5a0(void** ppShader)
{
    return Ndgi_UsageTypesOk(((Ndgi_ComputeShader*)*ppShader)->m_shader, 0xb);
}

// @func 0x00b2b5f0
uint32_t sub_0b2b5f0(void** ppShader)
{
    return Ndgi_FindUsage10(((Ndgi_ComputeShader*)*ppShader)->m_shader, 0x28);
}

// @func 0x00b2b630
void sub_0b2b630(void** ppShader)
{
    if (!*ppShader)
        return;
    void* code = Ndgi_ShaderCode(((Ndgi_ComputeShader*)*ppShader)->m_shader);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = ((Ndgi_ComputeShader*)*ppShader)->m_allocContext;
    sub_0c7e290(&ctx);
    if (code)
        sub_0c81070(code);
    sub_0b383b0(&g_1961d20, ((Ndgi_ComputeShader*)*ppShader)->m_shader, 1);
    Ndgi_ComputeShader* pShader = (Ndgi_ComputeShader*)*ppShader;
    pShader->m_shader = NULL;
    sub_0b38550(&g_1961d20, pShader, 1);
    *ppShader = NULL;
}

// @func 0x00b2b6d0
// Command-buffer-full callback of the device context (installed by 0xb2b790 / Begin; the user
// data is the context).  Always fails the request.
bool CommandContextFullCallback(void* a, void* b, uint32_t c, void* pUserData)
{
    (void)a;
    (void)b;
    (void)c;
    if (Ndgi_View((Unk_GfxContext*)pUserData)->m_closed)
        RECON_ASSERTF(false, NULL, NDGI_FILE, "CommandContextFullCallback", 0xac8, "Command context closed! See TTY!");
    else
        RECON_ASSERTF(false, NULL, NDGI_FILE, "CommandContextFullCallback", 0xad2, "Command context full! See TTY!");
    return false;
}

// @func 0x00b2b790
// Initialise the device context.  With dcbSize 0 the context gets no buffers of its own and
// Begin / End attach the shared ones instead.  Original bug kept: the second buffer is cleared
// with the first buffer's size.
bool sub_0b2b790(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, void* c, uint32_t d, const Unk_AllocContext* pAllocCtx)
{
    Unk_NdgiDeviceContext* v = Ndgi_View(pCtx);
    v->field_e8c0 = c;
    v->field_e878 = 0xd01ebeaf;
    if (pAllocCtx->field_00 == 0x31) {
        v->field_e87c = d;
        v->field_e880 = sub_0b3a810(d);
    } else {
        if (d == ~0u)
            d = g_19734d4++;
        v->field_e87c = d;
        v->field_e880 = sub_0b3a800(d & 1);
    }
    v->field_e898 = 0;
    v->field_e889 = 0;
    v->field_e88a = 0;
    v->m_closed = 0;
    v->field_e88d = 0;
    if (!a) {
        v->field_e88c = 1;
        return true;
    }
    v->field_e88c = 0;
    Unk_AllocContext ctx = { pAllocCtx->field_00 };
    void* dcb = sub_0c812c0(a, &ctx, 0x400);
    if (!dcb)
        return false;
    if (g_181a770[0xd8])
        memset(dcb, 0, a);
    Unk_AllocContext ctx2 = { pAllocCtx->field_00 };
    void* ccb = sub_0c812c0(b, &ctx2, 0x400);
    if (!ccb)
        return false;
    if (g_181a770[0xd8])
        memset(ccb, 0, a);
    sub_0dd9ab0((Unk_GnmxGfxContext*)pCtx, v->field_e880, 0x80, dcb, a, ccb, b);
    v->field_00c8 = (void*)&CommandContextFullCallback;
    v->field_00d0 = pCtx;
    sub_0dd9b90((Unk_GnmxGfxContext*)pCtx);
    v->field_e88a = 1;
    return true;
}

static const uint32_t kNumCommandBuffers = 2;   // [N] value [V 0xb2b998]

// INFERRED: inline from ndlib/render/ndgi/ndgi.h (its own __FILE__ string).
static inline Unk_NdgiCommandBuffer* Ndgi_GetCommandBuffer(Unk_NdgiCommandBuffer* pBuffers, uint32_t iCommandbuffer)
{
    RECON_ASSERT(iCommandbuffer < kNumCommandBuffers, "iCommandbuffer < kNumCommandBuffers",
                 ".\\ndlib/render/ndgi/ndgi.h", "GetCommandBuffer", 0x627);
    return &pBuffers[iCommandbuffer];
}

// @func 0x00b2b930
// Begin: attach shared command buffer `iCommandBuffer` (contexts initialised without buffers).
void sub_0b2b930(Unk_GfxContext* pCtx, uint32_t iCommandBuffer)
{
    Unk_NdgiDeviceContext* v = Ndgi_View(pCtx);
    if (!v->field_e88c)
        return;
    RECON_ASSERT(!v->m_closed, "!m_closed", NDGI_FILE, "Begin", 0xb34);
    Unk_NdgiCommandBuffer& cmdBuf = *Ndgi_GetCommandBuffer(sub_0b3a8e0(), iCommandBuffer);
    RECON_ASSERT(cmdBuf.m_bInUse == false, "cmdBuf.m_bInUse == false", NDGI_FILE, "Begin", 0xb37);
    cmdBuf.m_bInUse = true;
    sub_0dd9ab0((Unk_GnmxGfxContext*)pCtx, v->field_e880, 0x80, cmdBuf.m_dcbCur,
                (uint32_t)(cmdBuf.m_dcbEnd - cmdBuf.m_dcbCur), cmdBuf.m_ccbCur,
                (uint32_t)(cmdBuf.m_ccbEnd - cmdBuf.m_ccbCur));
    v->field_00c8 = (void*)&CommandContextFullCallback;
    v->field_00d0 = pCtx;
    sub_0dd9b90((Unk_GnmxGfxContext*)pCtx);
    v->field_e88a = 1;
    v->field_e88d = 0;
}

// @func 0x00b2ba90
// End: hand the shared buffer back with the context's write positions (+0x100, UNRESOLVED why)
// and update the high-water marks.
void sub_0b2ba90(Unk_GfxContext* pCtx, uint32_t iCommandBuffer)
{
    Unk_NdgiDeviceContext* v = Ndgi_View(pCtx);
    if (!v->field_e88c)
        return;
    Unk_NdgiCommandBuffer& cmdBuf = *Ndgi_GetCommandBuffer(sub_0b3a8e0(), iCommandBuffer);
    RECON_ASSERT(cmdBuf.m_bInUse == true, "cmdBuf.m_bInUse == true", NDGI_FILE, "End", 0xb4c);
    cmdBuf.m_bInUse = false;
    char* dcb = v->field_0010 + 0x100;
    cmdBuf.m_dcbCur = dcb;
    char* ccb = v->field_0090 + 0x100;
    cmdBuf.m_ccbCur = ccb;
    if (dcb - cmdBuf.m_dcbBegin > cmdBuf.m_dcbMax)
        cmdBuf.m_dcbMax = (uint32_t)(dcb - cmdBuf.m_dcbBegin);
    if (ccb - cmdBuf.m_ccbBegin > cmdBuf.m_ccbMax)
        cmdBuf.m_ccbMax = (uint32_t)(ccb - cmdBuf.m_ccbBegin);
}

// @func 0x00b2bba0
// Close the context once.
void sub_0b2bba0(Unk_GfxContext* pCtx, void* pLabel)
{
    Unk_NdgiDeviceContext* v = Ndgi_View(pCtx);
    if (v->m_closed)
        return;
    sub_0b32d60(pCtx, pLabel, 1);
    sub_0dfcfa0((Unk_GnmxGfxContext*)pCtx, 6);
    sub_0dfcfa0((Unk_GnmxGfxContext*)pCtx, 7);
    v->field_0008 = v->field_0010;
    v->field_0138 = v->field_0010;
    v->field_0088 = v->field_0090;
    v->field_0148 = v->field_0090;
    v->m_closed = 1;
}

// @func 0x00b2bc10
void sub_0b2bc10(void* p)
{
    sub_0b39880(&g_1961d20, p);
}

struct Ndgi_NamedRef   // [V 0xb2bc30]
{
    void*       m_00;
    const char* m_name;
};

// @func 0x00b2bc30
void sub_0b2bc30(void* pOut, const char* name)
{
    Ndgi_NamedRef* p = (Ndgi_NamedRef*)pOut;
    p->m_00 = NULL;
    p->m_name = name ? name : "Unknown ComputeContext";
}

// @func 0x00b2bd00
// Buffer-full callback of the compute contexts: always fails.
bool ComputeContextBufferFullCallback(void* a, void* b, uint32_t c, void* pUserData)
{
    (void)a;
    (void)b;
    (void)c;
    (void)pUserData;
    RECON_ASSERTF(false, NULL, NDGI_FILE, "ComputeContextBufferFullCallback", 0xb7a,
                  "Command context dcb full! Increase size!\n");
    return false;
}

// @func 0x00b2bc50
// Compute context with a `size`-byte command buffer; type 0 / 1 / other selects allocation
// context 0x31 / 0x32 / 0x2e.
bool sub_0b2bc50(void** ppOut, uint32_t type, uint32_t size)
{
    const uint32_t id = type == 0 ? 0x31 : (type == 1 ? 0x32 : 0x2e);
    Unk_AllocContext ctx = { id };
    Ndgi_ComputeContext* p = (Ndgi_ComputeContext*)sub_0c81270(sizeof(Ndgi_ComputeContext), &ctx, 0x10);
    sub_0dcffa0((Unk_GnmxComputeContext*)p);
    *ppOut = p;
    Unk_AllocContext ctx2 = { id };
    void* buf = sub_0c812c0(size, &ctx2, 4);
    p = Ndgi_Cmp(ppOut);
    p->m_1ae0 = buf;
    sub_0dcffc0((Unk_GnmxComputeContext*)p, buf, size);
    p = Ndgi_Cmp(ppOut);
    p->m_callback = (void*)&ComputeContextBufferFullCallback;
    p->m_userData = ppOut;
    p->m_1b00 = NULL;
    p->m_1b31 = 0;
    return true;
}

// @func 0x00b2bd70
void sub_0b2bd70(void** ppCompute)
{
    sub_0dd0270((Unk_GnmxComputeContext*)*ppCompute);
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    if (p->m_1ae0) {
        sub_0c81070(p->m_1ae0);
        p = Ndgi_Cmp(ppCompute);
    }
    if (p->m_1b00) {
        ::operator delete(p->m_1b00);
        p = Ndgi_Cmp(ppCompute);
    }
    if (p) {
        sub_0dcffb0((Unk_GnmxComputeContext*)p);
        ::operator delete(p);
    }
    *ppCompute = NULL;
}

// @func 0x00b2bdd0
void* sub_0b2bdd0(void** ppCompute, uint32_t size)
{
    return sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), size, 3);
}

// @func 0x00b2bdf0
// Reset the compute context: two time-stamp slots, cleared state, and a write of the start
// time stamp (sel 3).
void sub_0b2bdf0(void** ppCompute, bool flag)
{
    __builtin_ia32_sfence();
    Ndgi_Cmp(ppCompute)->m_1b31 = 0;
    sub_0dd0270((Unk_GnmxComputeContext*)*ppCompute);
    volatile uint64_t* pStamp = (volatile uint64_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3);
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    p->m_1b10 = pStamp;
    pStamp = (volatile uint64_t*)sub_0e0c320(Ndgi_Dcb(p), 8, 3);
    p = Ndgi_Cmp(ppCompute);
    p->m_1b18 = pStamp;
    *p->m_1b10 = 0;
    *Ndgi_Cmp(ppCompute)->m_1b18 = 0;
    p = Ndgi_Cmp(ppCompute);
    p->m_1b28 = NULL;
    p->m_1b08 = NULL;
    p->m_1b30 = flag;
    p->m_1b20 = 0;
    p->m_shader = NULL;
    p->m_extUserData = NULL;
    p->m_srtStart = 0;
    p->m_srtDataCount = 0;
    sub_0e0c760(Ndgi_Dcb(p), 0x2f, 0, (void*)p->m_1b10, 3, 0, 0, 2);
}

// @func 0x00b2bef0
// Bind a compute shader and lay out its user data from the usage table: SRT (type 10),
// extended user data (type 0x1b) and the registers past 15 that types 0 / 2 / 4 need.
void SetCsShader(void** ppCompute, void** ppShader)
{
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    p->m_shader = ppShader;
    p->m_extUserData = NULL;
    sub_0e0c290(Ndgi_Dcb(p), (const uint8_t*)((Ndgi_ComputeShader*)*ppShader)->m_shader + 8, 0);
    const Ndgi_GnmShader* s = ((Ndgi_ComputeShader*)*Ndgi_Cmp(ppCompute)->m_shader)->m_shader;
    const Ndgi_UsageEntry* u = (const Ndgi_UsageEntry*)((const uint8_t*)s + 0x28);
    int32_t extendedUserDataStartRegister = -1;
    int32_t numExtendedRegisterSlots = -1;
    for (int64_t i = 0; i < s->m_bits.m_usageCount; ++i) {
        const Ndgi_UsageEntry* e = &u[i];
        switch (e->m_type) {
        case 0x1b:
            extendedUserDataStartRegister = e->m_reg;
            break;
        case 0:
        case 2:
        case 4:
            if ((int32_t)(e->m_reg - 0x10) >= 0) {
                const int32_t slots = e->m_reg + e->m_3bits.m_wide * 4 - 0xc;
                if (numExtendedRegisterSlots < slots)
                    numExtendedRegisterSlots = slots;
            }
            break;
        case 0xa:
            Ndgi_Cmp(ppCompute)->m_srtStart = e->m_reg;
            Ndgi_Cmp(ppCompute)->m_srtDataCount = e->m_3 + 1;
            break;
        default:
            RECON_ASSERTF(false, "false", NDGI_FILE, "SetCsShader", 0xc0c, "Unknown/unsupported usage type: %d.\n",
                          e->m_type);
            break;
        }
    }
    RECON_ASSERT((extendedUserDataStartRegister == -1 && numExtendedRegisterSlots == -1) ||
                     (extendedUserDataStartRegister >= 0 && numExtendedRegisterSlots >= 0),
                 "(extendedUserDataStartRegister == -1 && numExtendedRegisterSlots == -1) || "
                 "(extendedUserDataStartRegister >= 0 && numExtendedRegisterSlots >= 0)",
                 NDGI_FILE, "SetCsShader", 0xc11);
    if (extendedUserDataStartRegister < 0)
        return;
    const size_t size = numExtendedRegisterSlots * sizeof(uint32_t);
    void* data = sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), (uint32_t)size, 3);
    Ndgi_Cmp(ppCompute)->m_extUserData = (uint32_t*)data;
    memset(data, 0, size);
    p = Ndgi_Cmp(ppCompute);
    sub_0e0c460(Ndgi_Dcb(p), extendedUserDataStartRegister, p->m_extUserData);
}

// Descriptors for API slots start .. start + count - 1 of usage type `type`: registers up to
// 15 through Gnmx, higher ones into the extended user data (4 or 8 dwords) [V 0xb2c120].
static inline void Ndgi_SetCsDescs(void** ppCompute, uint32_t type, uint32_t start, uint32_t count,
                                   const void* const* ppDescs)
{
    const Ndgi_GnmShader* s = ((Ndgi_ComputeShader*)*Ndgi_Cmp(ppCompute)->m_shader)->m_shader;
    const uint8_t* hdr = (const uint8_t*)s;
    const Ndgi_UsageEntry* u = (const Ndgi_UsageEntry*)(hdr + 0x28);
    for (int64_t i = 0; i < s->m_bits.m_usageCount; ++i) {
        const Ndgi_UsageEntry* e = &u[i];
        if (e->m_type != type)
            continue;
        const uint32_t slot = e->m_slot;
        if (slot < start || slot >= start + count)
            continue;
        const uint32_t reg = e->m_reg;
        const int32_t index = (int32_t)(slot - start);
        Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
        if (reg <= 0xf)
            sub_0e0c3a0(Ndgi_Dcb(p), reg, ppDescs[index]);
        else
            memcpy(p->m_extUserData + reg - 0x10, ppDescs[index], e->m_3bits.m_wide * 16 + 16);
    }
}

// @func 0x00b2c120
void sub_0b2c120(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs)
{
    Ndgi_SetCsDescs(ppCompute, 2, start, count, ppDescs);
}

// @func 0x00b2c1f0
void sub_0b2c1f0(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs)
{
    Ndgi_SetCsDescs(ppCompute, 0, start, count, ppDescs);
}

// @func 0x00b2c2c0
void sub_0b2c2c0(void** ppCompute, uint32_t start, uint32_t count, const void* const* ppDescs)
{
    Ndgi_SetCsDescs(ppCompute, 4, start, count, ppDescs);
}

// @func 0x00b2c390
void SetCsSrt(void** ppCompute, const void* pData, uint32_t size)
{
    RECON_ASSERT(size / sizeof(uint32_t) == Ndgi_Cmp(ppCompute)->m_srtDataCount,
                 "size/sizeof(U32) == m_pNdgiObject->m_srtDataCount", NDGI_FILE, "SetCsSrt", 0xc76);
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    sub_0e0c490(Ndgi_Dcb(p), p->m_srtStart, pData, p->m_srtDataCount);
}

static inline void Ndgi_Dispatch(Ndgi_ComputeContext* p, uint32_t x, uint32_t y, uint32_t z)
{
    uint8_t a = 0;
    if (p->m_1adc) {
        sub_0ddc6e0((char*)p + 0x50);
        a = p->m_1958;
    }
    sub_0e0beb0(Ndgi_Dcb(p), x, y, z, a);
}

// @func 0x00b2c400
// Dispatch; with ppLabel, also a label (0, 0xdeadbeef) in the command buffer that the GPU sets
// to 1 when the dispatch is done.
void sub_0b2c400(void** ppCompute, uint32_t x, uint32_t y, uint32_t z, uint32_t** ppLabel)
{
    Ndgi_Dispatch(Ndgi_Cmp(ppCompute), x, y, z);
    if (!ppLabel)
        return;
    uint32_t* label = (uint32_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3);
    label[0] = 0;
    label[1] = 0xdeadbeef;
    *ppLabel = label;
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, label, 1, 1, 0, 2);
}

// @func 0x00b2c4d0
void sub_0b2c4d0(void** ppCompute, uint32_t value)
{
    uint32_t* p = (uint32_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3);
    p[0] = value;
    p[1] = 0xdeadbeef;
}

// @func 0x00b2c500
void sub_0b2c500(void** ppCompute, void* pDst, uint32_t value)
{
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, pDst, 1, value, 0, 2);
}

// @func 0x00b2c540
// Dispatch, then the GPU writes 1 to the caller's label (cleared first).
void sub_0b2c540(void** ppCompute, uint32_t x, uint32_t y, uint32_t z, uint32_t* pLabel)
{
    Ndgi_Dispatch(Ndgi_Cmp(ppCompute), x, y, z);
    if (!pLabel)
        return;
    *pLabel = 0;
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, pLabel, 1, 1, 0, 2);
}

// @func 0x00b2c5f0
// Wait until the label holds 1.
void sub_0b2c5f0(void** ppCompute, void* pLabel)
{
    sub_0e0cb10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), pLabel, ~0u, 3, 1);
}

// @func 0x00b2c610
void sub_0b2c610(void** ppCompute, void* pLabel, uint32_t value)
{
    sub_0e0cb10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), pLabel, ~0u, 3, value);
}

// @func 0x00b2c630
// Push a debug marker on the compute command buffer (Gnm push marker [V 0xe0cc10]).
void sub_0b2c630(void** ppCompute, const char* name)
{
    sub_0e0cc10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), name);
}

// @func 0x00b2c640
// Pop the debug marker (Gnm pop marker [V 0xe0ccc0]).
void sub_0b2c640(void** ppCompute)
{
    sub_0e0ccc0(Ndgi_Dcb(Ndgi_Cmp(ppCompute)));
}

// @func 0x00b2c650
// Set a debug marker (Gnm set marker [V 0xe0c590]).
void sub_0b2c650(void** ppCompute, const char* name)
{
    sub_0e0c590(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), name);
}

// @func 0x00b2c660
void sub_0b2c660(void** ppCompute, void** ppObject)
{
    sub_0e0cee0(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), ((const uint32_t*)*ppObject)[2]);
}

// @func 0x00b2c680
void sub_0b2c680(void** ppCompute, int32_t index)
{
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);   // Q14: loaded before the mapping, as the image does
    const uint32_t value = sub_0b28540(index);
    sub_0e0cbd0(Ndgi_Dcb(p), value, 0);
}

// @func 0x00b2c6b0
void sub_0b2c6b0(void** ppCompute, uint32_t a)
{
    sub_0e0ceb0(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), a, 1);
}

// An 8-byte label {0, 0xdeadbeef} in the compute command buffer, waited on after a copy pass.
static inline uint32_t* Ndgi_NewCopyLabel(void** ppCompute)
{
    uint32_t* label = (uint32_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3);
    label[0] = 0;
    label[1] = 0xdeadbeef;
    return label;
}

// One pass of the compute copy: SRT = {source buffer, destination buffer} (8 dwords), dispatch
// `groups` x 1 x 1, then (with pLabel) a new label written at end of pipe replaces *pLabel.
static inline void Ndgi_CopyPass(void** ppCompute, void* shader, uint64_t dst, uint64_t src, uint32_t count,
                                 uint32_t groups, uint32_t** pLabel)
{
    SetCsShader(ppCompute, (void**)shader);
    struct { uint8_t m_data[16]; } buffer;
    sub_0dde680(&buffer, src, 0x4404, count);
    sub_0dde5d0(&buffer, 0x10);
    uint8_t srt[0x20];
    memcpy(srt, &buffer, 0x10);
    sub_0dde680(&buffer, dst, 0x4404, count);
    sub_0dde5d0(&buffer, 0x6d);
    memcpy(srt + 0x10, &buffer, 0x10);
    SetCsSrt(ppCompute, srt, sizeof(srt));   // inlined in the original [V 0xb2c7d9]
    Ndgi_Dispatch(Ndgi_Cmp(ppCompute), groups, 1, 1);
    if (pLabel) {
        uint32_t* label = Ndgi_NewCopyLabel(ppCompute);
        *pLabel = label;
        sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, label, 1, 1, 0, 2);
    }
}

// @func 0x00b2c6d0
// Copy `dwords` dwords from src to dst with compute shaders: the multiple of 64 with 0xb2e710's
// shader (one group per 64 dwords), the rest with 0xb2e720's (one group per dword).  With bWait
// each pass gets a completion label and both are waited on at the end.
// Original quirk, kept: each pass allocates a label before the dispatch that is replaced by the one
// written after it, so the first allocation is never used [V 0xb2c73a / 0xb2c88f].
void sub_0b2c6d0(void** ppCompute, uint64_t dst, uint64_t src, uint32_t dwords, bool bWait)
{
    uint32_t* label0 = NULL;
    uint32_t* label1 = NULL;
    const uint32_t groups = dwords >> 6;
    const uint32_t bulk = groups << 6;
    if (groups != 0) {
        if (bWait)
            label0 = Ndgi_NewCopyLabel(ppCompute);
        Ndgi_CopyPass(ppCompute, sub_0b2e710(), dst, src, bulk, groups, bWait ? &label0 : NULL);
    }
    if (bulk != dwords) {
        const uint32_t rest = dwords - bulk;
        if (bWait)
            label1 = Ndgi_NewCopyLabel(ppCompute);
        Ndgi_CopyPass(ppCompute, sub_0b2e720(), dst + (uint64_t)bulk * 4, src + (uint64_t)bulk * 4, rest, rest,
                      bWait ? &label1 : NULL);
    }
    if (label0 || label1) {
        if (label0)
            sub_0e0cb10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), label0, 0xffffffff, 3, 1);
        if (label1)
            sub_0e0cb10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), label1, 0xffffffff, 3, 1);
    }
}

// @func 0x00b2cb30
void sub_0b2cb30(void** ppCompute, uint64_t dst, uint64_t src, uint32_t dwords, bool b)
{
    sub_0b2c6d0(ppCompute, dst, src, dwords, b);
}

// Gnm data format as a class object: its 4 bytes take an 8-aligned stack slot [V 0xb2cba8].
struct Ndgi_DataFormat { uint32_t m_asInt; };

// @func 0x00b2cb40
// GPU copy between two depth targets (Gnm objects; which is source is UNRESOLVED): the depth
// data for the smaller mip count, then the +0x24 surfaces when both have one, then the
// surfaces sub_0de1730 / sub_0de1a30 report.  Field meanings UNRESOLVED; the arithmetic is the
// code's.
void sub_0b2cb40(void** ppCompute, void** ppA, void** ppB)
{
    const uint32_t* b = (const uint32_t*)*ppB;
    const uint32_t* a = (const uint32_t*)*ppA;
    const uint32_t la = (a[8] >> 13) & 0x7ff;
    uint32_t levels = (b[8] >> 13) & 0x7ff;
    if (la < levels)
        levels = la;
    ++levels;
    const uint64_t dst = (uint64_t)sub_0de1460(a) << 8;
    const uint64_t src = (uint64_t)sub_0de11a0(b) << 8;
    Ndgi_DataFormat format = { sub_0ddf410(a[0] & 3) };
    const uint32_t bits = sub_0ddf5d0(&format.m_asInt);
    const uint32_t size = ((((a[7] << 6) & 0xfffffc0) + 0x40) * bits << ((((const uint8_t*)a)[0] >> 2) & 3)) * levels;
    sub_0b2c6d0(ppCompute, dst, src, size >> 2, false);
    const uint64_t b24 = b[9];
    if (b24) {
        const uint64_t a24 = a[9];
        if (a24) {
            const uint64_t s24 = b24 << 8;
            const uint64_t d24 = a24 << 8;
            sub_0b2c6d0(ppCompute, d24, s24, sub_0de1c30(b) * levels >> 2, false);
        }
    }
    if (sub_0de1730(b) && sub_0de1a30(a)) {
        const uint64_t d = (uint64_t)sub_0de1a30(a) << 8;
        const uint64_t s = (uint64_t)sub_0de1730(b) << 8;
        sub_0b2c6d0(ppCompute, d, s, levels * sub_0de1ca0(b) >> 2, false);
    }
}

struct Ndgi_FillSrt   // [V 0xb2cd27: 8 dwords, SetCsSrt checks m_srtDataCount == 8]
{
    uint8_t  m_buffer[16];   // Gnm buffer descriptor
    uint32_t m_value[2];
    uint8_t  pad_18[8];
};

// @func 0x00b2ccf0
// Fill `count` 8-byte elements at addr with *pValue using the compute shader sub_0b2e730
// returns, then wait for it.
void sub_0b2ccf0(void** ppCompute, uint64_t addr, const uint32_t* pValue, uint32_t count)
{
    struct { uint8_t m_data[16]; } buffer;
    sub_0dde680(&buffer, addr, 0x2c40b, count);
    sub_0dde5d0(&buffer, 0x6d);
    Ndgi_FillSrt srt;
    srt.m_value[0] = pValue[0];
    srt.m_value[1] = pValue[1];
    memcpy(srt.m_buffer, &buffer, sizeof(buffer));
    SetCsShader(ppCompute, (void**)sub_0b2e730());
    SetCsSrt(ppCompute, &srt, sizeof(srt));
    uint32_t* label;
    sub_0b2c400(ppCompute, (count + 0x3f) >> 6, 1, 1, &label);
    sub_0b2c5f0(ppCompute, label);
}

// @func 0x00b2cca0
// Fill the +0x24 surface of a depth target with 0xfffc000ffffc000f.
void sub_0b2cca0(void** ppCompute, const void* pTarget)
{
    uint64_t value = 0xfffc000ffffc000full;
    const uint64_t addr = (uint64_t)((const uint32_t*)pTarget)[9] << 8;
    sub_0b2ccf0(ppCompute, addr, (const uint32_t*)&value, sub_0de1c30(pTarget) >> 3);
}

// @func 0x00b2ce70
// GPU copy into an ndgi buffer (its base address from the descriptor sub_0b43550 resolves).
void sub_0b2ce70(void** ppCompute, void* hBuffer, uint64_t src, uint32_t size)
{
    void* h = hBuffer;
    sub_0b43550(&h);
    const uint32_t* d = (const uint32_t*)h;
    sub_0b2c6d0(ppCompute, (((uint64_t)d[1] & 0xfff) << 32) | d[0], src, size >> 2, false);   // Q14: operand order gives the original load order
}

// @func 0x00b2ced0
void sub_0b2ced0(void** ppCompute, uint64_t value)
{
    *(uint64_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3) = value;
}

// @func 0x00b2cf00
void sub_0b2cf00(void** ppCompute, void* pDst, uint64_t value)
{
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, pDst, 2, value, 0, 2);
}

// @func 0x00b2cf40
void sub_0b2cf40(void** ppCompute, void* pLabel, uint64_t value)
{
    sub_0e0cb10(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), pLabel, ~0u, 3, (uint32_t)value);
}

// @func 0x00b2cf60
void sub_0b2cf60(void** ppCompute, void* pDst)
{
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, pDst, 3, 0, 0, 2);
}

// Third-to-last argument of the end-of-pipe label write in Close, by its argument (0..5) [V 0x11773b0].
static const uint32_t s_closeEventArg[6] = { 0, 0x38, 0x3b, 0x3b, 0x33, 0x10 };

// @func 0x00b2cfa0
// Close (assert text): end the compute command buffer.  With +0x1b30 set the completion label is a
// job-signal entry for a new job counter (+0x1b28), otherwise 8 bytes of command memory set to 0.
// Writes the end time stamp, then the 0xc0d315deadc0ffee completion value, pads with two 7-dword
// NOPs and marks the context closed (+0x1b31).
void sub_0b2cfa0(void** ppCompute, uint32_t kind)
{
    RECON_ASSERT(!Ndgi_Cmp(ppCompute)->m_1b31, "!Closed()", "", "Close", 0xdb3);
    if (Ndgi_Cmp(ppCompute)->m_1b30) {
        Unk_JobHandle* counter = sub_0c6a5e0("", 0, "", 1);
        Ndgi_Cmp(ppCompute)->m_1b28 = counter;
        Ndgi_Cmp(ppCompute)->m_1b08 = (volatile uint64_t*)AllocJobSignalEntry(g_1973690, counter, 2);
    } else {
        uint64_t* label = (uint64_t*)sub_0e0c320(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 8, 3);
        Ndgi_Cmp(ppCompute)->m_1b08 = label;
        *label = 0;
    }
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    sub_0e0c760(Ndgi_Dcb(p), 0x2f, 0, (void*)p->m_1b18, 3, 0, 0, 2);
    p = Ndgi_Cmp(ppCompute);
    uint32_t arg = 0;
    if (kind < 6)
        arg = s_closeEventArg[(int32_t)kind];
    sub_0e0c6e0(Ndgi_Dcb(p), 0x2f, 0, p->m_1b08, 2, 0xc0d315deadc0ffeeull, arg, 2);
    sub_0e0ce20((Unk_GnmRing*)Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 7);
    sub_0e0ce20((Unk_GnmRing*)Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 7);
    Ndgi_Cmp(ppCompute)->m_1b31 = 1;
}

// @func 0x00b2d120
bool sub_0b2d120(void** ppCompute)
{
    return Ndgi_Cmp(ppCompute)->m_1b31;
}

// @func 0x00b2d130
// Wait for the compute work (job counter, or the 0xc0d315deadc0ffee label), then store the
// time between the two stamps in seconds (100 MHz clock [V 0x1176428 = 1e8]).
void sub_0b2d130(void** ppCompute)
{
    Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    if (p->m_1b28) {
        sub_0c6b090(p->m_1b28, 0, 0);
        Ndgi_Cmp(ppCompute)->m_1b28 = NULL;
    } else {
        volatile uint64_t* label = p->m_1b08;
        while (*label != 0xc0d315deadc0ffeeull) {
        }
    }
    __builtin_ia32_lfence();
    p = Ndgi_Cmp(ppCompute);
    const uint64_t start = *p->m_1b10;
    p->m_1b20 = (double)(*p->m_1b18 - start) / 1e8;
}

// @func 0x00b2d1e0
// Thunk to EnqueueContext (0xb3d630, TU 1313; name from its assert): asserts the compute
// context is closed and hands it to the submit queue.  Arguments as the thunk forwards them.
void sub_0b2d1e0(void** ppCompute, void** ppArg)
{
    sub_0b3d630(ppCompute, ppArg);
}

// @func 0x00b2d1f0
void sub_0b2d1f0(void** ppCompute, void* pDst)
{
    sub_0e0c760(Ndgi_Dcb(Ndgi_Cmp(ppCompute)), 0x2f, 0, pDst, 4, 0, 0, 2);
}

// @func 0x00b2d230
void* sub_0b2d230(void** ppCompute)
{
    return *ppCompute;
}

// @func 0x00b2d240
// Bytes written to the command buffer, 0 without a context.
uint32_t sub_0b2d240(void** ppCompute)
{
    const Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    if (!p)
        return 0;
    return ((uint32_t)p->m_20 - (uint32_t)p->m_10) & ~3u;
}

// @func 0x00b2d260
double sub_0b2d260(void** ppCompute)
{
    const Ndgi_ComputeContext* p = Ndgi_Cmp(ppCompute);
    if (!p)
        return 0.0;
    return p->m_1b20;
}

// @func 0x00b2d280
// Compute queue with a `size`-byte ring and a read pointer (allocation context 0x2e).
bool sub_0b2d280(void** ppOut, uint32_t size)
{
    Unk_AllocContext ctx = { 0x2e };
    Ndgi_ComputeQueue* q = (Ndgi_ComputeQueue*)sub_0c81270(sizeof(Ndgi_ComputeQueue), &ctx, 0x10);
    Ndgi_ClearLock(&q->m_lock);
    q->m_lock.field_10 = 0;
    *ppOut = q;
    q->m_ringSize = size;
    Unk_AllocContext ctx2 = { 0x2e };
    uint32_t* readPtr = (uint32_t*)sub_0c81270(4, &ctx2, 0x10);
    Ndgi_Queue(ppOut)->m_readPtr = readPtr;
    *readPtr = 0;
    Unk_AllocContext ctx3 = { 0x2e };
    void* ring = sub_0c812c0(size, &ctx3, 0x100);
    Ndgi_Queue(ppOut)->m_ring = ring;
    memset(ring, 0, size);
    q = Ndgi_Queue(ppOut);
    q->m_pipe = ~0u;
    q->m_queue = ~0u;
    Ndgi_ClearLock(&q->m_lock);
    return true;
}

// @func 0x00b2d350
void Map(void** ppQueue, uint32_t pipe, uint32_t queue, uint32_t mode)
{
    Ndgi_ComputeQueue* q = Ndgi_Queue(ppQueue);
    q->m_pipe = pipe;
    q->m_queue = queue;
    sub_0dd0380((Unk_GnmxComputeQueue*)q);
    q = Ndgi_Queue(ppQueue);
    const bool ok = sub_0dd03a0((Unk_GnmxComputeQueue*)q, q->m_ring, q->m_ringSize >> 2, q->m_readPtr);
    if (ok && (mode == 0 || mode == 1)) {
        sub_0e08f40(Ndgi_Queue(ppQueue)->m_id);
        q = Ndgi_Queue(ppQueue);
        const int32_t status =
            sub_0e08ef0(&q->m_id, pipe, queue, q->m_ring, q->m_ringSize >> 2, &q->m_readPtr, mode);
        RECON_ASSERT(!status, "!status", NDGI_FILE, "Map", 0xe4c);
    }
}

// @func 0x00b2d420
void sub_0b2d420(void** ppQueue)
{
    sub_0dd0400((Unk_GnmxComputeQueue*)*ppQueue);
    Ndgi_ComputeQueue* q = Ndgi_Queue(ppQueue);
    q->m_pipe = ~0u;
    q->m_queue = ~0u;
}

// @func 0x00b2d450
// Release the queue.  Original bug kept: the ring and read-pointer members are cleared
// through the pointer after the object was deleted (and through NULL when it was NULL).
void sub_0b2d450(void** ppQueue)
{
    RECON_ASSERT(Ndgi_Queue(ppQueue)->m_id == 0, "!m_pNdgiObject->m_cmpQueue.isMapped()", NDGI_FILE, "Release",
                 0xe59);
    Ndgi_ComputeQueue* q = Ndgi_Queue(ppQueue);
    if (q->m_ring) {
        sub_0c81070(q->m_ring);
        q = Ndgi_Queue(ppQueue);
    }
    if (q->m_readPtr) {
        ::operator delete(q->m_readPtr);
        q = Ndgi_Queue(ppQueue);
    }
    if (q) {
        ::operator delete(q);
        q = Ndgi_Queue(ppQueue);
    }
    q->m_ring = NULL;
    q->m_readPtr = NULL;
    *ppQueue = NULL;
}

// @func 0x00b2d4f0
void Submit(void** ppQueue, void** ppCompute)
{
    volatile int64_t* lock = &Ndgi_Queue(ppQueue)->m_lock.m_word;
    Unk_SpinLockAcquire(lock);
    const int32_t status = sub_0dd0610((Unk_GnmxComputeQueue*)*ppQueue, (Unk_GnmxComputeContext*)*ppCompute);
    RECON_ASSERT(status == 0, "status == sce::Gnmx::ComputeQueue::kSubmitOK", NDGI_FILE, "Submit", 0xe6a);
    Unk_SpinLockRelease(lock);
}

// @func 0x00b2d5b0
uint32_t sub_0b2d5b0(void** ppQueue)
{
    return Ndgi_Queue(ppQueue)->m_pipe;
}

// @func 0x00b2d5c0
uint32_t sub_0b2d5c0(void** ppQueue)
{
    return Ndgi_Queue(ppQueue)->m_queue;
}

// @func 0x00b2d5d0
uint32_t sub_0b2d5d0(void** ppQueue)
{
    return Ndgi_Queue(ppQueue)->m_id;
}

// @func 0x00b2d5e0
// Two pairs of overlapping stores [V]. The seven bytes at +0x39..+0x3f are untouched.
void sub_0b2d5e0(void* p)
{
    memset(p, 0, 0x39);
    memset((unsigned char*)p + 0x40, 0, 0x39);
}

// One command-buffer range: begin, current, end [V 0xb2d62f..0xb2d64e].
struct Ndgi_CmdRange
{
    uint8_t* m_begin;   // +0x00
    uint8_t* m_cur;     // +0x08
    uint8_t* m_end;     // +0x10
};

// Two halves (draw + constants) of a double-buffered command buffer pair (0x80 bytes) [V 0xb2d600].
struct Ndgi_CmdBufferPair
{
    Ndgi_CmdRange m_draw0;        // +0x00
    Ndgi_CmdRange m_const0;       // +0x18
    uint8_t       m_30[8];        // +0x30 not accessed
    uint8_t       m_38;           // +0x38
    uint8_t       pad_39[7];
    Ndgi_CmdRange m_draw1;        // +0x40
    Ndgi_CmdRange m_const1;       // +0x58
    uint8_t       m_70[8];        // +0x70 not accessed
    uint8_t       m_78;           // +0x78
    uint8_t       pad_79[7];
};

static inline uint8_t* Ndgi_AllocRange(Ndgi_CmdRange* r, uint32_t size, Unk_AllocContext& ctx)
{
    ctx.field_00 = 0x32;
    uint8_t* p = (uint8_t*)sub_0c812c0(size, &ctx, 0x400);
    r->m_cur = p;
    r->m_begin = p;
    if (p)
        r->m_end = p + size;
    return p;
}

// @func 0x00b2d600
// Allocate both halves of a command-buffer pair: half of sizeA for the first draw + constants
// buffers, half of sizeB for the second pair (allocator context 0x32, 1 KiB aligned).
bool sub_0b2d600(void* p, uint32_t sizeA, uint32_t sizeB)
{
    Ndgi_CmdBufferPair* self = (Ndgi_CmdBufferPair*)p;
    const uint32_t a = sizeA >> 1;
    uint32_t b;
    // One context object per allocation, each with its own stack slot [V 0xb2d615..0xb2d6a6].
    Unk_AllocContext ctxDraw0, ctxConst0, ctxDraw1, ctxConst1;
    if (!Ndgi_AllocRange(&self->m_draw0, a, ctxDraw0))
        goto noDraw;
    if (!Ndgi_AllocRange(&self->m_const0, a, ctxConst0))
        goto noConst;
    self->m_38 = 0;
    b = sizeB >> 1;   // [V 0xb2d66f]
    if (!Ndgi_AllocRange(&self->m_draw1, b, ctxDraw1))
        goto noDraw;
    if (!Ndgi_AllocRange(&self->m_const1, b, ctxConst1))
        goto noConst;
    self->m_78 = 0;
    return true;
noDraw:
    sub_0c84610(6);
    sub_0c84a70("Cannot allocate the draw command buffer memory\n");
    return false;
noConst:
    sub_0c84610(6);
    sub_0c84a70("Cannot allocate the constants command buffer memory\n");
    return false;
}

// @func 0x00b2d720
void sub_0b2d720(void)
{
    memset(g_1972cd0, 0, sizeof(Unk_1972cd0) * 32);
    Unk_AllocContext ctx = { 0x2e };
    uint8_t* slots = (uint8_t*)sub_0c811e0(0x300, &ctx);
    for (uint32_t i = 0; i < 32; ++i) {
        g_1972cd0[i].m_18 = slots;
        g_1972cd0[i].m_20 = slots + 8;
        g_1972cd0[i].m_28 = slots + 0x10;
        slots += 0x18;
    }
}

// Declared as bytes in unk/render.h (TU 1313 passes it to sub_0b28f30); viewed here as Ndgi_Obj180.
uint8_t g_19734e0[sizeof(Ndgi_Obj180)] __attribute__((aligned(8)));   // [V 0xb2d7a6]

// @func 0x00b2d7a0
void sub_0b2d7a0(void)
{
    sub_0b28d60(g_19734e0);
    sub_0b29070(g_1973690);
    g_1a392d0.m_18010 = 0;
    __sync_lock_test_and_set(&g_1a392d0.m_18000, 0);
}

// @func 0x00b2d850
// pData and size (unk/render.h) are not read.
void sub_0b2d850(void** ppSignature, const void* pData, uint64_t size)
{
    (void)pData;
    (void)size;
    *ppSignature = sub_0b387b0(&g_1961d20, 1);
}

// @func 0x00b2d880
void sub_0b2d880(void** ppSignature)
{
    sub_0b38820(&g_1961d20, *ppSignature, 1);
    *ppSignature = NULL;
}

// @func 0x00b2d8b0
void sub_0b2d8b0(void** pp)
{
    sub_0b38950(&g_1961d20, *pp, 1);
    *pp = NULL;
}

// @func 0x00b2d8e0
void sub_0b2d8e0(void** pp)
{
    sub_0b389a0(&g_1961d20, *pp, 1);
    *pp = NULL;
}

// @func 0x00b2d910
// Clears the 32 qwords *ppObject points to (one store each [V]).
void sub_0b2d910(void* ppObject)
{
    uint64_t* p = *(uint64_t**)ppObject;
    for (int i = 0; i < 32; ++i)
        p[i] = 0;
}

// @func 0x00b2da50
// True when every one of 8 (16 with sub_0e091d0() == 1) pairs of qwords has bit 63 set in both.
bool sub_0b2da50(void** pp)
{
    const uint64_t* p = (const uint64_t*)*pp;
    const uint64_t n = sub_0e091d0() == 1 ? 16 : 8;
    uint64_t r = 0x8000000000000000ull;
    for (uint64_t i = 0; i < n; ++i)
        r &= p[i * 2] & p[i * 2 + 1];
    return r >> 63;
}

// @func 0x00b2daa0
// Sum of (second - first) over the same pairs.
uint64_t sub_0b2daa0(void** pp)
{
    const uint64_t* p = (const uint64_t*)*pp;
    const uint64_t n = sub_0e091d0() == 1 ? 16 : 8;
    uint64_t sum = 0;
    for (uint64_t i = 0; i < n; ++i)
        sum += p[i * 2 + 1] - p[i * 2];
    return sum;
}

// Side table of the pool objects (g_1973990), indexed by the object's entry in g_1961d20.
static inline int16_t* Ndgi_SlotOf(const void* p)
{
    int64_t i = ((const uint8_t*)p - g_1961d20.m_1a0) >> 4;
    if (!((uint64_t)i < g_1961d20.m_1c8))
        i = -1;
    // Q14: indexed from the second element (slot -1 is the first), not as [i + 1]: the +1 stays
    // in the address instead of being folded into the out-of-range select.
    return &(&g_1973990.m_10[1])[i];
}

// @func 0x00b2de00
// Take and drop the 2-D texture pool lock of g_1961d20 (0xb3a530).
void sub_0b2de00(void)
{
    sub_0b3a530((Unk_NdgiDevicePools*)&g_1961d20);
}

// @func 0x00b2de10
// The same through 0xb3a590 (identical code in TU 1313).
void sub_0b2de10(void)
{
    sub_0b3a590((Unk_NdgiDevicePools*)&g_1961d20);
}

// @func 0x00b2de20
void sub_0b2de20(const void* p, uint32_t value)
{
    g_1973990.m_data[*Ndgi_SlotOf(p)] = value;
}

// @func 0x00b2de60
uint32_t sub_0b2de60(const void* p)
{
    return g_1973990.m_data[*Ndgi_SlotOf(p)];
}

// @func 0x00b2dea0
void sub_0b2dea0(const void* p, int16_t slot)
{
    *Ndgi_SlotOf(p) = slot;
}

// Lone `ret` functions.  Those with callers take the arguments the callers pass; for the rest
// the argument list is UNRESOLVED and written as (void).

// @func 0x00b2daf0
void sub_0b2daf0(void)
{
}

// @func 0x00b2db00
void sub_0b2db00(void)
{
}

// @func 0x00b2db10
void sub_0b2db10(void)
{
}

// @func 0x00b2db20
void sub_0b2db20(void)
{
}

// @func 0x00b2db30
void sub_0b2db30(void)
{
}

// @func 0x00b2db40
void sub_0b2db40(void)
{
}

// @func 0x00b2db50
void sub_0b2db50(void)
{
}

// @func 0x00b2db60
void sub_0b2db60(void)
{
}

// @func 0x00b2db70
void sub_0b2db70(void)
{
}

// @func 0x00b2db80
void sub_0b2db80(void)
{
}

// @func 0x00b2db90
void sub_0b2db90(void* pObj, const char* name)
{
    (void)pObj;
    (void)name;
}

// @func 0x00b2dba0
void sub_0b2dba0(void** pp)
{
    (void)pp;
}

// @func 0x00b2dbb0
void sub_0b2dbb0(uint64_t* pTexture, const char* name)
{
    (void)pTexture;
    (void)name;
}

// @func 0x00b2dbc0
void sub_0b2dbc0(void** pp)
{
    (void)pp;
}

// @func 0x00b2dbd0
void sub_0b2dbd0(void)
{
}

// @func 0x00b2dbe0
void sub_0b2dbe0(void)
{
}

// @func 0x00b2dbf0
void sub_0b2dbf0(void)
{
}

// @func 0x00b2dc00
void sub_0b2dc00(void)
{
}

// @func 0x00b2dc10
void sub_0b2dc10(void)
{
}

// @func 0x00b2dc20
void sub_0b2dc20(void)
{
}

// @func 0x00b2dc30
void sub_0b2dc30(void* pObj, const char* name)
{
    (void)pObj;
    (void)name;
}

// @func 0x00b2dc40
void sub_0b2dc40(void)
{
}

// @func 0x00b2dc50
void sub_0b2dc50(void** pp, void* p)
{
    (void)pp;
    (void)p;
}

// @func 0x00b2dc60
void sub_0b2dc60(void)
{
}

// @func 0x00b2dc70
void sub_0b2dc70(void** pp, void* p)
{
    (void)pp;
    (void)p;
}

// @func 0x00b2dc80
void sub_0b2dc80(void)
{
}

// @func 0x00b2dc90
void sub_0b2dc90(void)
{
}

// @func 0x00b2dca0
void sub_0b2dca0(void)
{
}

// @func 0x00b2dcb0
void sub_0b2dcb0(void)
{
}

// @func 0x00b2dcc0
void sub_0b2dcc0(void)
{
}

// @func 0x00b2dcd0
void sub_0b2dcd0(void)
{
}

// @func 0x00b2dce0
void sub_0b2dce0(void)
{
}

// @func 0x00b2dcf0
void sub_0b2dcf0(void)
{
}

// @func 0x00b2dd00
void sub_0b2dd00(void)
{
}

// @func 0x00b2dd10
void sub_0b2dd10(void)
{
}

// @func 0x00b2dd20
void sub_0b2dd20(void)
{
}

// @func 0x00b2dd30
void sub_0b2dd30(void)
{
}

// @func 0x00b2dd40
void sub_0b2dd40(void)
{
}

// @func 0x00b2dd50
void sub_0b2dd50(void)
{
}

// @func 0x00b2dd60
void sub_0b2dd60(void)
{
}

// @func 0x00b2dd70
void sub_0b2dd70(void* p, const char* name)
{
    (void)p;
    (void)name;
}

// @func 0x00b2dd80
void sub_0b2dd80(void)
{
}

// @func 0x00b2dd90
void sub_0b2dd90(void)
{
}

// @func 0x00b2dda0
void sub_0b2dda0(void)
{
}

// @func 0x00b2ddb0
void sub_0b2ddb0(void)
{
}

// @func 0x00b2ddc0
void sub_0b2ddc0(void)
{
}

// @func 0x00b2ddd0
void sub_0b2ddd0(void* pView, const char* name)
{
    (void)pView;
    (void)name;
}

// @func 0x00b2dde0
void sub_0b2dde0(void** pp)
{
    (void)pp;
}

// @func 0x00b2ddf0
void sub_0b2ddf0(void)
{
}

// @func 0x00b2ded0
// Install the side table of g_1973990: data pointer at +0x00, second argument at +0x08 (the
// tail of sub_0b43d30, which passes a count).
void sub_0b2ded0(uint32_t* pData, uint64_t count)
{
    g_1973990.m_data = pData;
    *(uint64_t*)g_1973990.pad_08 = count;   // INFERRED: +0x08 holds the count
}

// ---- TU globals still to define, in .bss order ------------------------------------------------
// 0x1972cc0: filled by sub_0a854b0 (TU 1227) with the name "ComputeContext" [V 0xb2e499].
// File-local layout: no other TU touches it.
struct Unk_1972cc0
{
    uint64_t    m_00;     // +0x00 result of sub_0a82870(sub_0a81b60(), 1) [V 0xa854d1]
    const char* m_08;     // +0x08 name [V 0xa854bd]
};
Unk_1972cc0 g_1972cc0;
Unk_1972cd0 g_1972cd0[32];
uint8_t     g_1973690[sizeof(Ndgi_Obj200)] __attribute__((aligned(8)));   // [V 0xb2e443..0xb2e491]
Unk_1973990 g_1973990;

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00b2dee0 sym=_GLOBAL__sub_I_ndgi_orbis.cpp
// Static initialiser (no callers; its address is in the init table at 0x1555498).  In order: the
// device pools' constructor (0xb34710), byte +5 of every format entry cleared, the first 0x18
// bytes of the 32 frame records cleared, the two inlined constructors 0xb28d40 / 0xb29030, the
// "ComputeContext" record, and the side table (slots set to 0xffff, header cleared).
// INFERRED: written as one constructor; in the original these are the constructors of the
// separate globals, inlined into the TU's initialiser.
struct Unk_InitNdgiOrbis
{
    Unk_InitNdgiOrbis()
    {
        sub_0b34710((Unk_NdgiDevicePools*)(void*)&g_1961d20);
        for (uint32_t i = 0; i < kNumFormats; ++i)
            g_1972250[i].m_bitSize = 0;
        for (uint32_t i = 0; i < 32; ++i)
            memset(g_1972cd0[i].pad_00, 0, sizeof(g_1972cd0[i].pad_00));
        sub_0b28d40(g_19734e0);   // inlined in the original [V 0xb2e431..0xb2e44e]
        sub_0b29030(g_1973690);   // inlined in the original [V 0xb2e460..0xb2e491]
        sub_0a854b0(&g_1972cc0, 1, "ComputeContext");
        memset(g_1973990.m_10, 0xff, sizeof(g_1973990.m_10));
        g_1973990.m_data = NULL;
        memset(g_1973990.pad_08, 0, sizeof(g_1973990.pad_08));
    }
} s_initNdgiOrbis;
}  // namespace
