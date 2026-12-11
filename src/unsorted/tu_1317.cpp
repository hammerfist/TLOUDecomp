// Reconstruction of TU 1317 (0xb4c5f0..0xb4feb7, 21 functions; 18 reconstructed here): PM4
// command-buffer debugging (packet walkers, register names, hex dumps) and small Gnmx
// packet writers that build a command into a caller buffer and return its size.
// Reconstruction by render-56.
//
// Path UNRESOLVED.  The TU has no path string; its strings are AMD GPU register names, the
// '%08X ' / '0x%08X' formats and 'Unknown Opcode' [N 0x11797cd..0x117bbdb].  It sits between
// ndlib/render/ndgi/cached-device-context.cpp (TU 1316) and ndlib/render/ndgi/submit-queue.cpp
// (TU 1318); db/curated/tu_modules.csv gives ndlib/render/ndgi (neighbour interpolation).
//
// Not reconstructed (claims released): 0xb4c800 (9299 bytes, the context-register name switch
// called by 0xb4f020; declared below) and 0xb4f4d0 (1632 bytes, ScanForUncompletedDrawCalls'
// callee: packet dump plus two inlined bit-set walks and a shader look-up).
//
// Packet walk [V 0xb4eea0, 0xb4ef30, 0xb4f020, 0xb4f300]: header bits 30..31 are the PM4 packet
// type; type 2 is one dword, types 0 and 3 are ((header >> 16) & 0x3fff) + 2 dwords; type 3
// opcodes are bits 8..15.  Original bug kept: a type-1 header does not advance the cursor, so
// the walkers spin on it forever (0xb4eed7 / 0xb4ef78 / 0xb4f06a jump to themselves).
// The hex dumps format into stack buffers that are never read afterwards (the output call is
// compiled out in this build).  When g_181a770[0x40] is set, 0xb4f020 / 0xb4f300 skip a type-3
// opcode-0x79 packet whose first payload dword is 0x342 and whose second has bit 31 set,
// together with the packets embedded after it (count in that dword's low 24 bits) [V 0xb4f092].
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"    // g_181a770, sub_0c27d50, sub_0c27e30, render-56 section
#include "unk/gnmx.h"      // Unk_GnmxGfxContext, Unk_GnmCmdCursor, sub_0dd9a50, sub_0dfc9a0, ...
#include "unk/sce-gnm.h"   // Unk_GnmRing, sub_0e0ce20

// @func 0x00b4c5f0 sym=_ZL11sub_0b4c5f0PcmPKcz
// @func 0x00b4c6b0 sym=_ZL11sub_0b4c6b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b4c5f0, sub_0b4c6b0)

// Defined in this TU at 0xb4c800 (not reconstructed): name of a context register by byte
// address (0x28000 + 4 * index); NULL when unknown [V 0xb4f1ea].
const char* sub_0b4c800(uint32_t regAddr);

// Per-packet callback of sub_0b4eea0 (packet, user data) [V 0xb4eeec].
typedef void (*Unk_T1317PacketFn)(const uint32_t* pPacket, void* pUser);

// Local Gnmx contexts of the packet writers: the command cursor is at +0x00 of the graphics
// context and at +0x10 of the compute context [V 0xb4fb5a, 0xb4fbea].  The size is the stack
// room left for the object (0xe878 / 0x1ae0 bytes); INFERRED, the SDK size is not known.
struct Unk_T1317GfxCtx
{
    Unk_GnmCmdCursor m_dcb;
    uint8_t          m_rest[0xe878 - sizeof(Unk_GnmCmdCursor)];
};
struct Unk_T1317ComputeCtx
{
    uint8_t          m_00[0x10];
    Unk_GnmCmdCursor m_dcb;
    uint8_t          m_rest[0x1ae0 - 0x10 - sizeof(Unk_GnmCmdCursor)];
};

// @func 0x00b4c7d0
// Name of a type-3 packet's opcode (header bits 8..15) from the table g_14f09c0 (opcodes
// 0x10..0x88), else 'Unknown Opcode'.  No callers in the image.
const char* sub_0b4c7d0(const uint32_t* pPacket)
{
    const int op = (int)((*pPacket >> 8) & 0xff) - 0x10;
    if ((uint32_t)op > 0x78)
        return "Unknown Opcode";
    return g_14f09c0[op];
}

// @func 0x00b4ec60
// Name of a persistent (SH) register by index (0x2c00 + offset); NULL when unknown.
const char* sub_0b4ec60(uint32_t reg)
{
    switch (reg) {
    case 0x2c08: return "SPI_SHADER_PGM_LO_PS";
    case 0x2c09: return "SPI_SHADER_PGM_HI_PS";
    case 0x2c0a: return "SPI_SHADER_PGM_RSRC1_PS";
    case 0x2c0b: return "SPI_SHADER_PGM_RSRC2_PS";
    case 0x2c0c: return "SPI_SHADER_USER_DATA_PS_0";
    case 0x2c0d: return "SPI_SHADER_USER_DATA_PS_1";
    case 0x2c0e: return "SPI_SHADER_USER_DATA_PS_2";
    case 0x2c0f: return "SPI_SHADER_USER_DATA_PS_3";
    case 0x2c10: return "SPI_SHADER_USER_DATA_PS_4";
    case 0x2c11: return "SPI_SHADER_USER_DATA_PS_5";
    case 0x2c12: return "SPI_SHADER_USER_DATA_PS_6";
    case 0x2c13: return "SPI_SHADER_USER_DATA_PS_7";
    case 0x2c14: return "SPI_SHADER_USER_DATA_PS_8";
    case 0x2c15: return "SPI_SHADER_USER_DATA_PS_9";
    case 0x2c16: return "SPI_SHADER_USER_DATA_PS_10";
    case 0x2c17: return "SPI_SHADER_USER_DATA_PS_11";
    case 0x2c18: return "SPI_SHADER_USER_DATA_PS_12";
    case 0x2c19: return "SPI_SHADER_USER_DATA_PS_13";
    case 0x2c1a: return "SPI_SHADER_USER_DATA_PS_14";
    case 0x2c1b: return "SPI_SHADER_USER_DATA_PS_15";
    case 0x2c48: return "SPI_SHADER_PGM_LO_VS";
    case 0x2c49: return "SPI_SHADER_PGM_HI_VS";
    case 0x2c4a: return "SPI_SHADER_PGM_RSRC1_VS";
    case 0x2c4b: return "SPI_SHADER_PGM_RSRC2_VS";
    case 0x2c4c: return "SPI_SHADER_USER_DATA_VS_0";
    case 0x2c4d: return "SPI_SHADER_USER_DATA_VS_1";
    case 0x2c4e: return "SPI_SHADER_USER_DATA_VS_2";
    case 0x2c4f: return "SPI_SHADER_USER_DATA_VS_3";
    case 0x2c50: return "SPI_SHADER_USER_DATA_VS_4";
    case 0x2c51: return "SPI_SHADER_USER_DATA_VS_5";
    case 0x2c52: return "SPI_SHADER_USER_DATA_VS_6";
    case 0x2c53: return "SPI_SHADER_USER_DATA_VS_7";
    case 0x2c54: return "SPI_SHADER_USER_DATA_VS_8";
    case 0x2c55: return "SPI_SHADER_USER_DATA_VS_9";
    case 0x2c56: return "SPI_SHADER_USER_DATA_VS_10";
    case 0x2c57: return "SPI_SHADER_USER_DATA_VS_11";
    case 0x2c58: return "SPI_SHADER_USER_DATA_VS_12";
    case 0x2c59: return "SPI_SHADER_USER_DATA_VS_13";
    case 0x2c5a: return "SPI_SHADER_USER_DATA_VS_14";
    case 0x2c5b: return "SPI_SHADER_USER_DATA_VS_15";
    case 0x2e07: return "COMPUTE_NUM_THREAD_X";
    case 0x2e08: return "COMPUTE_NUM_THREAD_Y";
    case 0x2e09: return "COMPUTE_NUM_THREAD_Z";
    case 0x2e0c: return "COMPUTE_PGM_LO";
    case 0x2e0d: return "COMPUTE_PGM_HI";
    case 0x2e12: return "COMPUTE_PGM_RSRC1";
    case 0x2e13: return "COMPUTE_PGM_RSRC2";
    case 0x2e18: return "COMPUTE_TMPRING_SIZE";
    case 0x2e40: return "COMPUTE_USER_DATA_0";
    case 0x2e41: return "COMPUTE_USER_DATA_1";
    case 0x2e42: return "COMPUTE_USER_DATA_2";
    case 0x2e43: return "COMPUTE_USER_DATA_3";
    case 0x2e44: return "COMPUTE_USER_DATA_4";
    case 0x2e45: return "COMPUTE_USER_DATA_5";
    case 0x2e46: return "COMPUTE_USER_DATA_6";
    case 0x2e47: return "COMPUTE_USER_DATA_7";
    case 0x2e48: return "COMPUTE_USER_DATA_8";
    case 0x2e49: return "COMPUTE_USER_DATA_9";
    case 0x2e4a: return "COMPUTE_USER_DATA_10";
    case 0x2e4b: return "COMPUTE_USER_DATA_11";
    case 0x2e4c: return "COMPUTE_USER_DATA_12";
    default: return NULL;
    }
}

// @func 0x00b4eea0
// Walks sizeBytes of PM4 packets and calls fn(packet, pUser) for every type-3 packet; the
// length is re-read after the call.  Callers RenderFrameJob, sub_0b3ac80, sub_103aac0.
void sub_0b4eea0(const uint32_t* p, uint32_t sizeBytes, Unk_T1317PacketFn fn, void* pUser)
{
    const uint32_t* end = (const uint32_t*)((const uint8_t*)p + sizeBytes);
    while (p < end) {
        const uint32_t h = *p;
        switch (h >> 30) {
        case 1:
            break;   // original bug: no advance (see the file header)
        case 2:
            p += 1;
            break;
        case 3:
            fn(p, pUser);
            p += ((*p >> 16) & 0x3fff) + 2;
            break;
        default:
            p += ((h >> 16) & 0x3fff) + 2;
            break;
        }
    }
}

// @func 0x00b4ef30
// Hex dump of every type-3 packet's payload (len + 1 dwords, 9 characters each; each
// sprintf also writes its terminator over the next slot's first byte).  No callers.
void sub_0b4ef30(const uint32_t* p, uint32_t sizeBytes)
{
    char text[0x101 * 9];   // INFERRED size (0xb4f020 bounds its copy at 0x101 entries)
    const uint32_t* end = (const uint32_t*)((const uint8_t*)p + sizeBytes);
    while (p < end) {
        const uint32_t h = *p;
        switch (h >> 30) {
        case 1:
            break;   // original bug: no advance
        case 2:
            p += 1;
            break;
        case 3: {
            const uint32_t n = ((h >> 16) & 0x3fff) + 1;
            char* q = text;
            for (uint32_t i = 0; i != n; ++i, q += 9)
                sprintf(q, "%08X ", p[i + 1]);
            p += ((*p >> 16) & 0x3fff) + 2;
            break;
        }
        default:
            p += ((h >> 16) & 0x3fff) + 2;
            break;
        }
    }
}

// Dwords of a skipped opcode-0x79 block (see the file header); n starts at the block
// header's own length [V 0xb4f0bd..0xb4f103].  Written inline in both walkers.
#define T1317_SKIP_BLOCK(p, h, n)                                                     \
    do {                                                                              \
        const uint32_t w = (p)[2];                                                    \
        int left = (w & 0xffffff) == 0 ? 0 : (int)(w & 0xffffff) - 4;                 \
        n = (((h) >> 16) & 0x3fff) + 2;                                               \
        while (left > 0) {                                                            \
            const uint32_t d = ((p)[n] >> 16) & 0x3fff;                               \
            left = left + (left < 5) * 4 - 8;                                         \
            n = n + d + 2;                                                            \
        }                                                                             \
    } while (0)

// @func 0x00b4f020
// Debug dump of a command buffer: for each type-3 packet the payload as hex, then for
// SET_SH_REG (0x76) / SET_CONTEXT_REG (0x69) packets each register's name (or '0x%08X' of its
// address).  A SET_SH_REG starting at SPI_SHADER_PGM_LO_PS (8) / _VS (0x48) looks up the pixel /
// vertex shader with the program address as key.  Callers RenderFrameJob, sub_0839780,
// PerformSubmissionThread.
void sub_0b4f020(const uint32_t* p, uint32_t sizeBytes)
{
    char name[0x100];         // INFERRED size
    char text[0x101 * 9];
    const uint32_t* end = (const uint32_t*)((const uint8_t*)p + sizeBytes);
    while (p < end) {
        const uint32_t h = *p;
        const uint32_t type = h >> 30;
        if (type == 1)
            continue;   // original bug: no advance
        if (type == 2) {
            p += 1;
            continue;
        }
        if (type != 3) {
            p += ((h >> 16) & 0x3fff) + 2;
            continue;
        }
        const uint32_t* pData = p + 1;
        if (g_181a770[0x40] != 0 && (h & 0xff00) == 0x7900 && *pData == 0x342 && (int32_t)p[2] < 0) {
            uint32_t n;
            T1317_SKIP_BLOCK(p, h, n);
            p += n;
            continue;
        }
        const uint32_t len = (h >> 16) & 0x3fff;
        int64_t i = 1;
        char* q = text;
        for (;;) {
            sprintf(q, "%08X ", p[i]);
            if (i - 1 >= (int64_t)len)
                break;
            q += 9;
            if (i >= 0x101)
                break;
            ++i;
        }
        text[(int32_t)(i * 9) - 1] = '\0';
        const uint32_t op = (h >> 8) & 0xff;
        if (op == 0x76) {
            for (uint32_t k = 0; k < len; ++k) {
                const uint32_t reg = *pData + k + 0x2c00;
                if (sub_0b4ec60(reg) == NULL)
                    sprintf(name, "0x%08X", reg);
            }
            if (*pData == 8)
                sub_0c27d50((uint64_t)p[3] << 40 | (uint64_t)p[2] << 8);
            if (*pData == 0x48)
                sub_0c27e30((uint64_t)p[3] << 40 | (uint64_t)p[2] << 8);
        } else if (op == 0x69) {
            for (uint32_t k = 0; k < len; ++k) {
                const uint32_t reg = *pData + k;
                if (sub_0b4c800(reg * 4 + 0x28000) == NULL)
                    sprintf(name, "0x%08X", (uint64_t)reg * 4 + 0x28000);   // 64-bit argument [V 0xb4f200]
            }
        }
        p += ((*p >> 16) & 0x3fff) + 2;
    }
}

// @func 0x00b4f300
// sub_0b4ef30 with the opcode-0x79 skip of sub_0b4f020.  No callers.
void sub_0b4f300(const uint32_t* p, uint32_t sizeBytes)
{
    char text[0x101 * 9];
    const uint32_t* end = (const uint32_t*)((const uint8_t*)p + sizeBytes);
    while (p < end) {
        const uint32_t h = *p;
        const uint32_t type = h >> 30;
        if (type == 1)
            continue;   // original bug: no advance
        if (type == 2) {
            p += 1;
            continue;
        }
        if (type != 3) {
            p += ((h >> 16) & 0x3fff) + 2;
            continue;
        }
        if (g_181a770[0x40] != 0 && (h & 0xff00) == 0x7900 && p[1] == 0x342 && (int32_t)p[2] < 0) {
            uint32_t n;
            T1317_SKIP_BLOCK(p, h, n);
            p += n;
            continue;
        }
        const uint32_t n = ((h >> 16) & 0x3fff) + 1;
        char* q = text;
        for (uint32_t i = 0; i != n; ++i, q += 9)
            sprintf(q, "%08X ", p[i + 1]);
        p += ((*p >> 16) & 0x3fff) + 2;
    }
}

// @func 0x00b4f4c0
// Empty function (a lone `ret`); no callers, arguments unknown.
void sub_0b4f4c0()
{
}

// @func 0x00b4fb30
// Writes one sub_0dfc9a0 command (0x28, 0, pDst, 2, value, 0, 0) through a temporary Gnmx
// graphics context into the 0x18-byte buffer p; returns 0x18.  No callers.
uint32_t sub_0b4fb30(uint32_t* p, void* pDst, uint64_t value)
{
    Unk_T1317GfxCtx ctx;
    sub_0dd9a50((Unk_GnmxGfxContext*)&ctx);
    ctx.m_dcb.m_pCmd = p;
    ctx.m_dcb.m_pBegin = p;
    ctx.m_dcb.m_pEnd = (uint32_t*)((uint8_t*)p + 0x18);
    sub_0dfc9a0((Unk_GnmxGfxContext*)&ctx, 0x28, 0, pDst, 2, value, 0, 0);
    sub_0dd9a80((Unk_GnmxGfxContext*)&ctx);
    return 0x18;
}

// @func 0x00b4fbc0
// The same through a temporary compute context: sub_0e0c760(0x2f, 0, pDst, 2, value, 0, 0)
// into 0x1c bytes; returns 0x1c.  No callers.
uint32_t sub_0b4fbc0(uint32_t* p, void* pDst, uint64_t value)
{
    Unk_T1317ComputeCtx ctx;
    sub_0dcffa0((Unk_GnmxComputeContext*)&ctx);
    ctx.m_dcb.m_pCmd = p;
    ctx.m_dcb.m_pBegin = p;
    ctx.m_dcb.m_pEnd = (uint32_t*)((uint8_t*)p + 0x1c);
    sub_0e0c760((Unk_GnmxDcb*)&ctx.m_dcb, 0x2f, 0, pDst, 2, value, 0, 0);
    sub_0dcffb0((Unk_GnmxComputeContext*)&ctx);
    return 0x1c;
}

// @func 0x00b4fc50
// sub_0dfcaf0(q, 0xffffffff, 3, a) into 0x1c bytes; returns 0x1c.  No callers.
uint32_t sub_0b4fc50(uint32_t* p, void* q, uint32_t a)
{
    Unk_T1317GfxCtx ctx;
    sub_0dd9a50((Unk_GnmxGfxContext*)&ctx);
    ctx.m_dcb.m_pCmd = p;
    ctx.m_dcb.m_pBegin = p;
    ctx.m_dcb.m_pEnd = (uint32_t*)((uint8_t*)p + 0x1c);
    sub_0dfcaf0((Unk_GnmxGfxContext*)&ctx, q, 0xffffffff, 3, a);
    sub_0dd9a80((Unk_GnmxGfxContext*)&ctx);
    return 0x1c;
}

// @func 0x00b4fcd0
// sub_0dfd0a0(1) into 0xc bytes; returns 0xc.  Caller sub_0010670.
uint32_t sub_0b4fcd0(uint32_t* p)
{
    Unk_T1317GfxCtx ctx;
    sub_0dd9a50((Unk_GnmxGfxContext*)&ctx);
    ctx.m_dcb.m_pCmd = p;
    ctx.m_dcb.m_pBegin = p;
    ctx.m_dcb.m_pEnd = (uint32_t*)((uint8_t*)p + 0xc);
    sub_0dfd0a0((Unk_GnmxGfxContext*)&ctx, 1);
    sub_0dd9a80((Unk_GnmxGfxContext*)&ctx);
    return 0xc;
}

// @func 0x00b4fd30
// SET_SH_REG packet (0xc0037600) at SH offset 8 (SPI_SHADER_PGM_LO_PS): program address >> 8
// and >> 40, then a and b.  Writes 6 dwords but returns 0x14 [V 0xb4fd4b].  No callers.
uint32_t sub_0b4fd30(uint32_t* p, uint64_t addr, uint32_t a, uint32_t b)
{
    p[0] = 0xc0037600;
    p[1] = 8;
    p[2] = (uint32_t)(addr >> 8);
    p[3] = (uint32_t)(addr >> 40);
    p[4] = a;
    p[5] = b;
    return 0x14;
}

// @func 0x00b4fd60
// The same at SH offset 0x48 (SPI_SHADER_PGM_LO_VS).  Original difference kept: the low
// dword is addr >> 32, not addr >> 8 [V 0xb4fd74].  No callers.
uint32_t sub_0b4fd60(uint32_t* p, uint64_t addr, uint32_t a, uint32_t b)
{
    p[0] = 0xc0037600;
    p[1] = 0x48;
    p[2] = (uint32_t)(addr >> 32);
    p[3] = (uint32_t)(addr >> 40);
    p[4] = a;
    p[5] = b;
    return 0x14;
}

// @func 0x00b4fd90
// Sets dword 1 of p to 0x80000000.  Caller sub_00106a0.
void sub_0b4fd90(uint32_t* p)
{
    p[1] = 0x80000000;
}

// @func 0x00b4fda0
// True for the marker packet written by sub_0b4fdc0 / sub_0b4fe40: a type-0x10 header with
// length 3 (masked 0x3fffff00 == 0x31000) followed by 0xdeadcaab.
bool sub_0b4fda0(const uint32_t* p)
{
    return (p[0] & 0x3fffff00) == 0x31000 && p[1] == 0xdeadcaab;
}

// @func 0x00b4fdc0
// Marker in a graphics context's command stream: 5 dwords filled with 0xcc, overwritten by
// sub_0dfcfa0(5), then 0xdeadcaab and 'kind'; for kind 5 the last two dwords become a NOP
// (sub_0de8310 on a cursor over them).  Returns the marker.  No callers.
uint32_t* sub_0b4fdc0(Unk_GnmxGfxContext* pCtx, uint32_t kind)
{
    uint32_t* p = ((Unk_GnmRing*)pCtx)->m_10;
    memset(p, 0xcc, 0x14);
    sub_0dfcfa0(pCtx, 5);
    p[1] = 0xdeadcaab;
    p[2] = kind;
    if (kind == 5) {
        Unk_GnmCmdCursor c;
        c.m_pCmd = p + 3;
        c.m_pBegin = p + 3;
        c.m_pEnd = p + 5;
        sub_0de8310(&c, 2);
    }
    return p;
}

// @func 0x00b4fe40
// The same in a compute context (command ring at +0x10, padding through sub_0e0ce20).
uint32_t* sub_0b4fe40(Unk_GnmxComputeContext* pCtx, uint32_t kind)
{
    Unk_GnmRing* pRing = (Unk_GnmRing*)((uint8_t*)pCtx + 0x10);
    uint32_t* p = pRing->m_10;
    memset(p, 0xcc, 0x14);
    sub_0e0ce20(pRing, 5);
    p[1] = 0xdeadcaab;
    p[2] = kind;
    if (kind == 5) {
        Unk_GnmCmdCursor c;
        c.m_pCmd = p + 3;
        c.m_pBegin = p + 3;
        c.m_pEnd = p + 5;
        sub_0de8310(&c, 2);
    }
    return p;
}
