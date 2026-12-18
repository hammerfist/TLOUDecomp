// Reconstruction of TU 1317 (0xb4c5f0..0xb4feb7, 21 functions, all reconstructed here): PM4
// command-buffer debugging (packet walkers, register names, hex dumps) and small Gnmx
// packet writers that build a command into a caller buffer and return its size.
// Reconstruction by render-56; sub_0b4c800 and sub_0b4f4d0 by render-73.
//
// Path UNRESOLVED.  The TU has no path string; its strings are AMD GPU register names, the
// '%08X ' / '0x%08X' formats and 'Unknown Opcode' [N 0x11797cd..0x117bbdb].  It sits between
// ndlib/render/ndgi/cached-device-context.cpp (TU 1316) and ndlib/render/ndgi/submit-queue.cpp
// (TU 1318); db/curated/tu_modules.csv gives ndlib/render/ndgi (neighbour interpolation).
//
// render-73: 0xb4c800 is the context-register name switch (387 names, taken mechanically from
// the binary-search leaves; signed compares, so the argument is int32_t).  0xb4f4d0 dumps a
// draw-replay state (ScanForUncompletedDrawCalls' callee); its bit-set walks have empty bodies
// in this build.  Unk_DrawReplayState / Unk_ShaderKeyQuery / Unk_ShaderKeySlots: unk/render.h
// (render-73 section).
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
    // Q14: the in-range lookup is the fall-through path [V 0xb4c7e0].
    if ((uint32_t)op <= 0x78)
        return g_14f09c0[op];
    return "Unknown Opcode";
}

// @func 0x00b4c800
// render-73.  Name of a context (0x28000..) or SQ_TEX_RESOURCE (0x30000..) register by byte
// address; NULL when unknown.  Compiled as a signed binary search (jle / jg on edi), hence the
// int argument [V].  Caller sub_0b4f020 passes 0x28000 + 4 * index [V 0xb4f1ea].
const char* sub_0b4c800(int32_t regAddr)
{
    switch (regAddr) {
    case 0x28008: return "DB_DEPTH_VIEW";
    case 0x28014: return "DB_HTILE_DATA_BASE";
    case 0x28020: return "DB_DEPTH_BOUNDS_MIN";
    case 0x28024: return "DB_DEPTH_BOUNDS_MAX";
    case 0x28028: return "DB_STENCIL_CLEAR";
    case 0x2802c: return "DB_DEPTH_CLEAR";
    case 0x28030: return "PA_SC_SCREEN_SCISSOR_TL";
    case 0x28040: return "DB_Z_INFO";
    case 0x28044: return "DB_STENCIL_INFO";
    case 0x28048: return "DB_Z_READ_BASE";
    case 0x2804c: return "DB_STENCIL_READ_BASE";
    case 0x28050: return "DB_Z_WRITE_BASE";
    case 0x28054: return "DB_STENCIL_WRITE_BASE";
    case 0x28058: return "DB_DEPTH_SIZE";
    case 0x2805c: return "DB_DEPTH_SLICE";
    case 0x28140: return "SQ_ALU_CONST_BUFFER_SIZE_PS_0";
    case 0x28210: return "PA_SC_CLIPRECT_0_TL";
    case 0x28214: return "PA_SC_CLIPRECT_0_BR";
    case 0x28218: return "PA_SC_CLIPRECT_1_TL";
    case 0x2821c: return "PA_SC_CLIPRECT_1_BR";
    case 0x28220: return "PA_SC_CLIPRECT_2_TL";
    case 0x28224: return "PA_SC_CLIPRECT_2_BR";
    case 0x28228: return "PA_SC_CLIPRECT_3_TL";
    case 0x2822c: return "PA_SC_CLIPRECT_3_BR";
    case 0x28238: return "CB_TARGET_MASK";
    case 0x2823c: return "CB_SHADER_MASK";
    case 0x28250: return "PA_SC_VPORT_SCISSOR_0_TL";
    case 0x28254: return "PA_SC_VPORT_SCISSOR_0_BR";
    case 0x28258: return "PA_SC_VPORT_SCISSOR_1_TL";
    case 0x2825c: return "PA_SC_VPORT_SCISSOR_1_BR";
    case 0x28260: return "PA_SC_VPORT_SCISSOR_2_TL";
    case 0x28264: return "PA_SC_VPORT_SCISSOR_2_BR";
    case 0x28268: return "PA_SC_VPORT_SCISSOR_3_TL";
    case 0x2826c: return "PA_SC_VPORT_SCISSOR_3_BR";
    case 0x28270: return "PA_SC_VPORT_SCISSOR_4_TL";
    case 0x28274: return "PA_SC_VPORT_SCISSOR_4_BR";
    case 0x28278: return "PA_SC_VPORT_SCISSOR_5_TL";
    case 0x2827c: return "PA_SC_VPORT_SCISSOR_5_BR";
    case 0x28280: return "PA_SC_VPORT_SCISSOR_6_TL";
    case 0x28284: return "PA_SC_VPORT_SCISSOR_6_BR";
    case 0x28288: return "PA_SC_VPORT_SCISSOR_7_TL";
    case 0x2828c: return "PA_SC_VPORT_SCISSOR_7_BR";
    case 0x282d0: return "PA_SC_VPORT_ZMIN_0";
    case 0x282d4: return "PA_SC_VPORT_ZMAX_0";
    case 0x282d8: return "PA_SC_VPORT_ZMIN_1";
    case 0x282dc: return "PA_SC_VPORT_ZMAX_1";
    case 0x282e0: return "PA_SC_VPORT_ZMIN_2";
    case 0x282e4: return "PA_SC_VPORT_ZMAX_2";
    case 0x282e8: return "PA_SC_VPORT_ZMIN_3";
    case 0x282ec: return "PA_SC_VPORT_ZMAX_3";
    case 0x282f0: return "PA_SC_VPORT_ZMIN_4";
    case 0x282f4: return "PA_SC_VPORT_ZMAX_4";
    case 0x282f8: return "PA_SC_VPORT_ZMIN_5";
    case 0x282fc: return "PA_SC_VPORT_ZMAX_5";
    case 0x28300: return "PA_SC_VPORT_ZMIN_6";
    case 0x28304: return "PA_SC_VPORT_ZMAX_6";
    case 0x28308: return "PA_SC_VPORT_ZMIN_7";
    case 0x2830c: return "PA_SC_VPORT_ZMAX_7";
    case 0x28310: return "PA_SC_VPORT_ZMIN_8";
    case 0x28314: return "PA_SC_VPORT_ZMAX_8";
    case 0x28408: return "VGT_INDEX_OFFSET";
    case 0x28414: return "CB_BLEND_RED";
    case 0x28418: return "CB_BLEND_GREEN";
    case 0x2841c: return "CB_BLEND_BLUE";
    case 0x28420: return "CB_BLEND_ALPHA";
    case 0x2842c: return "DB_STENCIL_CONTROL";
    case 0x28430: return "DB_STENCIL_REFMASK";
    case 0x28434: return "DB_STENCIL_REFMASK_BF";
    case 0x28520: return "PA_CL_VPORT_YOFFSET_9";
    case 0x28534: return "PA_CL_VPORT_YSCALE_10";
    case 0x28548: return "PA_CL_VPORT_XOFFSET_11";
    case 0x28554: return "PA_CL_VPORT_ZSCALE_11";
    case 0x2855c: return "PA_CL_VPORT_XSCALE_12";
    case 0x28564: return "PA_CL_VPORT_YSCALE_12";
    case 0x28568: return "PA_CL_VPORT_YOFFSET_12";
    case 0x2856c: return "PA_CL_VPORT_ZSCALE_12";
    case 0x28574: return "PA_CL_VPORT_XSCALE_13";
    case 0x28578: return "PA_CL_VPORT_XOFFSET_13";
    case 0x2857c: return "PA_CL_VPORT_YSCALE_13";
    case 0x28580: return "PA_CL_VPORT_YOFFSET_13";
    case 0x28584: return "PA_CL_VPORT_ZSCALE_13";
    case 0x28588: return "PA_CL_VPORT_ZOFFSET_13";
    case 0x28644: return "SPI_PS_INPUT_CNTL_0";
    case 0x28698: return "SPI_PS_INPUT_CNTL_21";
    case 0x286c4: return "SPI_VS_OUT_CONFIG";
    case 0x286cc: return "SPI_PS_INPUT_ENA";
    case 0x286d0: return "SPI_PS_INPUT_ADDR";
    case 0x286d8: return "SPI_PS_IN_CONTROL";
    case 0x286e0: return "SPI_BARYC_CONTROL";
    case 0x286e8: return "SPI_TMPRING_SIZE";
    case 0x2870c: return "SPI_SHADER_POS_FORMAT";
    case 0x28710: return "SPI_SHADER_Z_FORMAT";
    case 0x28714: return "SPI_SHADER_COL_FORMAT";
    case 0x28720: return "GDS_ADDR_BASE";
    case 0x28780: return "CB_BLEND0_CONTROL";
    case 0x28784: return "CB_BLEND1_CONTROL";
    case 0x28788: return "CB_BLEND2_CONTROL";
    case 0x2878c: return "CB_BLEND3_CONTROL";
    case 0x28790: return "CB_BLEND4_CONTROL";
    case 0x28794: return "CB_BLEND5_CONTROL";
    case 0x28798: return "CB_BLEND6_CONTROL";
    case 0x2879c: return "CB_BLEND7_CONTROL";
    case 0x287e8: return "VGT_DMA_BASE";
    case 0x287f0: return "VGT_DRAW_INITIATOR";
    case 0x28800: return "DB_DEPTH_CONTROL";
    case 0x2880c: return "DB_SHADER_CONTROL";
    case 0x28810: return "PA_CL_CLIP_CNTL";
    case 0x28814: return "PA_SU_SC_MODE_CONTROL";
    case 0x2881c: return "PA_CL_VS_OUT_CONTROL";
    case 0x28830: return "SQ_LSTMP_RING_ITEMSIZE";
    case 0x28834: return "SQ_HSTMP_RING_ITEMSIZE";
    case 0x28840: return "SQ_PGM_START_PS";
    case 0x2885c: return "SQ_PGM_START_VS";
    case 0x28874: return "SQ_PGM_START_GS";
    case 0x2888c: return "SQ_PGM_START_ES";
    case 0x288a4: return "SQ_PGM_START_FS";
    case 0x288b8: return "SQ_PGM_START_HS";
    case 0x288d0: return "SQ_PGM_START_LS";
    case 0x28900: return "SQ_ESGS_RING_ITEMSIZE";
    case 0x28904: return "SQ_GSVS_RING_ITEMSIZE";
    case 0x28908: return "SQ_ESTMP_RING_ITEMSIZE";
    case 0x2890c: return "SQ_GSTMP_RING_ITEMSIZE";
    case 0x28910: return "SQ_VSTMP_RING_ITEMSIZE";
    case 0x28914: return "SQ_PSTMP_RING_ITEMSIZE";
    case 0x2891c: return "SQ_GS_VERT_ITEMSIZE";
    case 0x28920: return "SQ_GS_VERT_ITEMSIZE_1";
    case 0x28924: return "SQ_GS_VERT_ITEMSIZE_2";
    case 0x28928: return "SQ_GS_VERT_ITEMSIZE_3";
    case 0x2892c: return "SQ_GSVS_RING_OFFSET_1";
    case 0x28930: return "SQ_GSVS_RING_OFFSET_2";
    case 0x28934: return "SQ_GSVS_RING_OFFSET_3";
    case 0x28940: return "SQ_ALU_CONST_CACHE_PS_0";
    case 0x28944: return "SQ_ALU_CONST_CACHE_PS_1";
    case 0x28948: return "SQ_ALU_CONST_CACHE_PS_2";
    case 0x2894c: return "SQ_ALU_CONST_CACHE_PS_3";
    case 0x28950: return "SQ_ALU_CONST_CACHE_PS_4";
    case 0x28954: return "SQ_ALU_CONST_CACHE_PS_5";
    case 0x28958: return "SQ_ALU_CONST_CACHE_PS_6";
    case 0x2895c: return "SQ_ALU_CONST_CACHE_PS_7";
    case 0x28960: return "SQ_ALU_CONST_CACHE_PS_8";
    case 0x28964: return "SQ_ALU_CONST_CACHE_PS_9";
    case 0x28968: return "SQ_ALU_CONST_CACHE_PS_10";
    case 0x2896c: return "SQ_ALU_CONST_CACHE_PS_11";
    case 0x28970: return "SQ_ALU_CONST_CACHE_PS_12";
    case 0x28974: return "SQ_ALU_CONST_CACHE_PS_13";
    case 0x28978: return "SQ_ALU_CONST_CACHE_PS_14";
    case 0x2897c: return "SQ_ALU_CONST_CACHE_PS_15";
    case 0x28980: return "SQ_ALU_CONST_CACHE_VS_0";
    case 0x28984: return "SQ_ALU_CONST_CACHE_VS_1";
    case 0x28988: return "SQ_ALU_CONST_CACHE_VS_2";
    case 0x2898c: return "SQ_ALU_CONST_CACHE_VS_3";
    case 0x28990: return "SQ_ALU_CONST_CACHE_VS_4";
    case 0x28994: return "SQ_ALU_CONST_CACHE_VS_5";
    case 0x28998: return "SQ_ALU_CONST_CACHE_VS_6";
    case 0x2899c: return "SQ_ALU_CONST_CACHE_VS_7";
    case 0x289a0: return "SQ_ALU_CONST_CACHE_VS_8";
    case 0x289a4: return "SQ_ALU_CONST_CACHE_VS_9";
    case 0x289a8: return "SQ_ALU_CONST_CACHE_VS_10";
    case 0x289ac: return "SQ_ALU_CONST_CACHE_VS_11";
    case 0x289b0: return "SQ_ALU_CONST_CACHE_VS_12";
    case 0x289b4: return "SQ_ALU_CONST_CACHE_VS_13";
    case 0x289b8: return "SQ_ALU_CONST_CACHE_VS_14";
    case 0x289bc: return "SQ_ALU_CONST_CACHE_VS_15";
    case 0x289c0: return "SQ_ALU_CONST_CACHE_GS_0";
    case 0x289c4: return "SQ_ALU_CONST_CACHE_GS_1";
    case 0x289c8: return "SQ_ALU_CONST_CACHE_GS_2";
    case 0x289cc: return "SQ_ALU_CONST_CACHE_GS_3";
    case 0x289d0: return "SQ_ALU_CONST_CACHE_GS_4";
    case 0x289d4: return "SQ_ALU_CONST_CACHE_GS_5";
    case 0x289d8: return "SQ_ALU_CONST_CACHE_GS_6";
    case 0x289dc: return "SQ_ALU_CONST_CACHE_GS_7";
    case 0x289e0: return "SQ_ALU_CONST_CACHE_GS_8";
    case 0x289e4: return "SQ_ALU_CONST_CACHE_GS_9";
    case 0x289e8: return "SQ_ALU_CONST_CACHE_GS_10";
    case 0x289ec: return "SQ_ALU_CONST_CACHE_GS_11";
    case 0x289f0: return "SQ_ALU_CONST_CACHE_GS_12";
    case 0x289f4: return "SQ_ALU_CONST_CACHE_GS_13";
    case 0x289f8: return "SQ_ALU_CONST_CACHE_GS_14";
    case 0x289fc: return "SQ_ALU_CONST_CACHE_GS_15";
    case 0x28abc: return "DB_HTILE_SURFACE";
    case 0x28b38: return "VGT_GS_MAX_VERT_OUT";
    case 0x28b54: return "VGT_SHADER_STAGES_EN";
    case 0x28b5c: return "VGT_GS_VERT_ITEMSIZE";
    case 0x28b60: return "VGT_GS_VERT_ITEMSIZE_1";
    case 0x28b94: return "VGT_STRMOUT_CONFIG";
    case 0x28b98: return "VGT_STRMOUT_BUFFER_CONFIG";
    case 0x28b9c: return "CB_IMMED0_BASE";
    case 0x28ba0: return "CB_IMMED1_BASE";
    case 0x28ba4: return "CB_IMMED2_BASE";
    case 0x28ba8: return "CB_IMMED3_BASE";
    case 0x28bac: return "CB_IMMED4_BASE";
    case 0x28bb0: return "CB_IMMED5_BASE";
    case 0x28bb4: return "CB_IMMED6_BASE";
    case 0x28bb8: return "CB_IMMED7_BASE";
    case 0x28bbc: return "CB_IMMED8_BASE";
    case 0x28bc0: return "CB_IMMED9_BASE";
    case 0x28bc4: return "CB_IMMED10_BASE";
    case 0x28bc8: return "CB_IMMED11_BASE";
    case 0x28c60: return "CB_COLOR0_BASE";
    case 0x28c64: return "CB_COLOR0_PITCH";
    case 0x28c68: return "CB_COLOR0_SLICE";
    case 0x28c6c: return "CB_COLOR0_VIEW";
    case 0x28c70: return "CB_COLOR0_INFO";
    case 0x28c74: return "CB_COLOR0_ATTRIB";
    case 0x28c78: return "CB_COLOR0_DIM";
    case 0x28c7c: return "CB_COLOR0_CMASK";
    case 0x28c80: return "CB_COLOR0_CMASK_SLICE";
    case 0x28c84: return "CB_COLOR0_FMASK";
    case 0x28c88: return "CB_COLOR0_FMASK_SLICE";
    case 0x28c8c: return "CB_COLOR0_CLEAR_WORD0";
    case 0x28c90: return "CB_COLOR0_CLEAR_WORD1";
    case 0x28c94: return "CB_COLOR0_CLEAR_WORD2";
    case 0x28c98: return "CB_COLOR0_CLEAR_WORD3";
    case 0x28c9c: return "CB_COLOR1_BASE";
    case 0x28ca0: return "CB_COLOR1_PITCH";
    case 0x28ca4: return "CB_COLOR1_SLICE";
    case 0x28ca8: return "CB_COLOR1_VIEW";
    case 0x28cac: return "CB_COLOR1_INFO";
    case 0x28cb0: return "CB_COLOR1_ATTRIB";
    case 0x28cb4: return "CB_COLOR1_DIM";
    case 0x28cb8: return "CB_COLOR1_CMASK";
    case 0x28cbc: return "CB_COLOR1_CMASK_SLICE";
    case 0x28cc0: return "CB_COLOR1_FMASK";
    case 0x28cc4: return "CB_COLOR1_FMASK_SLICE";
    case 0x28cc8: return "CB_COLOR1_CLEAR_WORD0";
    case 0x28ccc: return "CB_COLOR1_CLEAR_WORD1";
    case 0x28cd0: return "CB_COLOR1_CLEAR_WORD2";
    case 0x28cd4: return "CB_COLOR1_CLEAR_WORD3";
    case 0x28cd8: return "CB_COLOR2_BASE";
    case 0x28cdc: return "CB_COLOR2_PITCH";
    case 0x28ce0: return "CB_COLOR2_SLICE";
    case 0x28ce4: return "CB_COLOR2_VIEW";
    case 0x28ce8: return "CB_COLOR2_INFO";
    case 0x28cec: return "CB_COLOR2_ATTRIB";
    case 0x28cf0: return "CB_COLOR2_DIM";
    case 0x28cf4: return "CB_COLOR2_CMASK";
    case 0x28cf8: return "CB_COLOR2_CMASK_SLICE";
    case 0x28cfc: return "CB_COLOR2_FMASK";
    case 0x28d00: return "CB_COLOR2_FMASK_SLICE";
    case 0x28d04: return "CB_COLOR2_CLEAR_WORD0";
    case 0x28d08: return "CB_COLOR2_CLEAR_WORD1";
    case 0x28d0c: return "CB_COLOR2_CLEAR_WORD2";
    case 0x28d10: return "CB_COLOR2_CLEAR_WORD3";
    case 0x28d14: return "CB_COLOR3_BASE";
    case 0x28d18: return "CB_COLOR3_PITCH";
    case 0x28d1c: return "CB_COLOR3_SLICE";
    case 0x28d20: return "CB_COLOR3_VIEW";
    case 0x28d24: return "CB_COLOR3_INFO";
    case 0x28d28: return "CB_COLOR3_ATTRIB";
    case 0x28d2c: return "CB_COLOR3_DIM";
    case 0x28d30: return "CB_COLOR3_CMASK";
    case 0x28d34: return "CB_COLOR3_CMASK_SLICE";
    case 0x28d38: return "CB_COLOR3_FMASK";
    case 0x28d3c: return "CB_COLOR3_FMASK_SLICE";
    case 0x28d40: return "CB_COLOR3_CLEAR_WORD0";
    case 0x28d44: return "CB_COLOR3_CLEAR_WORD1";
    case 0x28d48: return "CB_COLOR3_CLEAR_WORD2";
    case 0x28d4c: return "CB_COLOR3_CLEAR_WORD3";
    case 0x28d50: return "CB_COLOR4_BASE";
    case 0x28d54: return "CB_COLOR4_PITCH";
    case 0x28d58: return "CB_COLOR4_SLICE";
    case 0x28d5c: return "CB_COLOR4_VIEW";
    case 0x28d60: return "CB_COLOR4_INFO";
    case 0x28d64: return "CB_COLOR4_ATTRIB";
    case 0x28d68: return "CB_COLOR4_DIM";
    case 0x28d6c: return "CB_COLOR4_CMASK";
    case 0x28d70: return "CB_COLOR4_CMASK_SLICE";
    case 0x28d74: return "CB_COLOR4_FMASK";
    case 0x28d78: return "CB_COLOR4_FMASK_SLICE";
    case 0x28d7c: return "CB_COLOR4_CLEAR_WORD0";
    case 0x28d80: return "CB_COLOR4_CLEAR_WORD1";
    case 0x28d84: return "CB_COLOR4_CLEAR_WORD2";
    case 0x28d88: return "CB_COLOR4_CLEAR_WORD3";
    case 0x28d8c: return "CB_COLOR5_BASE";
    case 0x28d90: return "CB_COLOR5_PITCH";
    case 0x28d94: return "CB_COLOR5_SLICE";
    case 0x28d98: return "CB_COLOR5_VIEW";
    case 0x28d9c: return "CB_COLOR5_INFO";
    case 0x28da0: return "CB_COLOR5_ATTRIB";
    case 0x28da4: return "CB_COLOR5_DIM";
    case 0x28da8: return "CB_COLOR5_CMASK";
    case 0x28dac: return "CB_COLOR5_CMASK_SLICE";
    case 0x28db0: return "CB_COLOR5_FMASK";
    case 0x28db4: return "CB_COLOR5_FMASK_SLICE";
    case 0x28db8: return "CB_COLOR5_CLEAR_WORD0";
    case 0x28dbc: return "CB_COLOR5_CLEAR_WORD1";
    case 0x28dc0: return "CB_COLOR5_CLEAR_WORD2";
    case 0x28dc4: return "CB_COLOR5_CLEAR_WORD3";
    case 0x28dc8: return "CB_COLOR6_BASE";
    case 0x28dcc: return "CB_COLOR6_PITCH";
    case 0x28dd0: return "CB_COLOR6_SLICE";
    case 0x28dd4: return "CB_COLOR6_VIEW";
    case 0x28dd8: return "CB_COLOR6_INFO";
    case 0x28ddc: return "CB_COLOR6_ATTRIB";
    case 0x28de0: return "CB_COLOR6_DIM";
    case 0x28de4: return "CB_COLOR6_CMASK";
    case 0x28de8: return "CB_COLOR6_CMASK_SLICE";
    case 0x28dec: return "CB_COLOR6_FMASK";
    case 0x28df0: return "CB_COLOR6_FMASK_SLICE";
    case 0x28df4: return "CB_COLOR6_CLEAR_WORD0";
    case 0x28df8: return "CB_COLOR6_CLEAR_WORD1";
    case 0x28dfc: return "CB_COLOR6_CLEAR_WORD2";
    case 0x28e00: return "CB_COLOR6_CLEAR_WORD3";
    case 0x28e04: return "CB_COLOR7_BASE";
    case 0x28e08: return "CB_COLOR7_PITCH";
    case 0x28e0c: return "CB_COLOR7_SLICE";
    case 0x28e10: return "CB_COLOR7_VIEW";
    case 0x28e14: return "CB_COLOR7_INFO";
    case 0x28e18: return "CB_COLOR7_ATTRIB";
    case 0x28e1c: return "CB_COLOR7_DIM";
    case 0x28e20: return "CB_COLOR7_CMASK";
    case 0x28e24: return "CB_COLOR7_CMASK_SLICE";
    case 0x28e28: return "CB_COLOR7_FMASK";
    case 0x28e2c: return "CB_COLOR7_FMASK_SLICE";
    case 0x28e30: return "CB_COLOR7_CLEAR_WORD0";
    case 0x28e34: return "CB_COLOR7_CLEAR_WORD1";
    case 0x28e38: return "CB_COLOR7_CLEAR_WORD2";
    case 0x28e3c: return "CB_COLOR7_CLEAR_WORD3";
    case 0x28e40: return "CB_COLOR8_BASE";
    case 0x28e44: return "CB_COLOR8_PITCH";
    case 0x28e48: return "CB_COLOR8_SLICE";
    case 0x28e4c: return "CB_COLOR8_VIEW";
    case 0x28e50: return "CB_COLOR8_INFO";
    case 0x28e54: return "CB_COLOR8_ATTRIB";
    case 0x28e58: return "CB_COLOR8_DIM";
    case 0x28e5c: return "CB_COLOR9_BASE";
    case 0x28e60: return "CB_COLOR9_PITCH";
    case 0x28e64: return "CB_COLOR9_SLICE";
    case 0x28e68: return "CB_COLOR9_VIEW";
    case 0x28e6c: return "CB_COLOR9_INFO";
    case 0x28e70: return "CB_COLOR9_ATTRIB";
    case 0x28e74: return "CB_COLOR9_DIM";
    case 0x28e78: return "CB_COLOR10_BASE";
    case 0x28e7c: return "CB_COLOR10_PITCH";
    case 0x28e80: return "CB_COLOR10_SLICE";
    case 0x28e84: return "CB_COLOR10_VIEW";
    case 0x28e88: return "CB_COLOR10_INFO";
    case 0x28e8c: return "CB_COLOR10_ATTRIB";
    case 0x28e90: return "CB_COLOR10_DIM";
    case 0x28e94: return "CB_COLOR11_BASE";
    case 0x28e98: return "CB_COLOR11_PITCH";
    case 0x28e9c: return "CB_COLOR11_SLICE";
    case 0x28ea0: return "CB_COLOR11_VIEW";
    case 0x28ea4: return "CB_COLOR11_INFO";
    case 0x28ea8: return "CB_COLOR11_ATTRIB";
    case 0x28eac: return "CB_COLOR11_DIM";
    case 0x28f00: return "SQ_ALU_CONST_CACHE_HS_0";
    case 0x28f04: return "SQ_ALU_CONST_CACHE_HS_1";
    case 0x28f08: return "SQ_ALU_CONST_CACHE_HS_2";
    case 0x28f0c: return "SQ_ALU_CONST_CACHE_HS_3";
    case 0x28f10: return "SQ_ALU_CONST_CACHE_HS_4";
    case 0x28f14: return "SQ_ALU_CONST_CACHE_HS_5";
    case 0x28f18: return "SQ_ALU_CONST_CACHE_HS_6";
    case 0x28f1c: return "SQ_ALU_CONST_CACHE_HS_7";
    case 0x28f20: return "SQ_ALU_CONST_CACHE_HS_8";
    case 0x28f24: return "SQ_ALU_CONST_CACHE_HS_9";
    case 0x28f28: return "SQ_ALU_CONST_CACHE_HS_10";
    case 0x28f2c: return "SQ_ALU_CONST_CACHE_HS_11";
    case 0x28f30: return "SQ_ALU_CONST_CACHE_HS_12";
    case 0x28f34: return "SQ_ALU_CONST_CACHE_HS_13";
    case 0x28f38: return "SQ_ALU_CONST_CACHE_HS_14";
    case 0x28f3c: return "SQ_ALU_CONST_CACHE_HS_15";
    case 0x28f40: return "SQ_ALU_CONST_CACHE_LS_0";
    case 0x28f44: return "SQ_ALU_CONST_CACHE_LS_1";
    case 0x28f48: return "SQ_ALU_CONST_CACHE_LS_2";
    case 0x28f4c: return "SQ_ALU_CONST_CACHE_LS_3";
    case 0x28f50: return "SQ_ALU_CONST_CACHE_LS_4";
    case 0x28f54: return "SQ_ALU_CONST_CACHE_LS_5";
    case 0x28f58: return "SQ_ALU_CONST_CACHE_LS_6";
    case 0x28f5c: return "SQ_ALU_CONST_CACHE_LS_7";
    case 0x28f60: return "SQ_ALU_CONST_CACHE_LS_8";
    case 0x28f64: return "SQ_ALU_CONST_CACHE_LS_9";
    case 0x28f68: return "SQ_ALU_CONST_CACHE_LS_10";
    case 0x28f6c: return "SQ_ALU_CONST_CACHE_LS_11";
    case 0x28f70: return "SQ_ALU_CONST_CACHE_LS_12";
    case 0x28f74: return "SQ_ALU_CONST_CACHE_LS_13";
    case 0x28f78: return "SQ_ALU_CONST_CACHE_LS_14";
    case 0x28f7c: return "SQ_ALU_CONST_CACHE_LS_15";
    case 0x28f80: return "SQ_ALU_CONST_BUFFER_SIZE_HS_0";
    case 0x30000: return "SQ_TEX_RESOURCE_WORD0_0";
    case 0x30004: return "SQ_TEX_RESOURCE_WORD1_0";
    case 0x30008: return "SQ_TEX_RESOURCE_WORD2_0";
    case 0x3000c: return "SQ_TEX_RESOURCE_WORD3_0";
    case 0x30010: return "SQ_TEX_RESOURCE_WORD4_0";
    case 0x30014: return "SQ_TEX_RESOURCE_WORD5_0";
    case 0x30018: return "SQ_TEX_RESOURCE_WORD6_0";
    case 0x3001c: return "SQ_TEX_RESOURCE_WORD7_0";
    default: return NULL;
    }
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

// Inlined bit-array helpers of sub_0b4f4d0 (N 64-bit words) [V 0xb4f56d..0xb4fa17].
// Emptiness counts the zero words; the first / next set bit use blsi + lzcnt
// (index = word * 64 + 63 - lzcnt(w & -w)); 'none' is any index >= N * 64.
template <int N>
static inline bool T1317_AllClear(const uint64_t* w)
{
    int n = 0;
    for (int i = 0; i < N; ++i)
        n += (w[i] == 0);
    return n == N;
}
template <int N>
static inline uint64_t T1317_FirstSet(const uint64_t* w)
{
    for (int i = 0; i < N; ++i)
        if (w[i] != 0)
            return (uint64_t)i * 64 + 63 - __builtin_clzll(w[i] & (0 - w[i]));
    return (uint64_t)N * 64;
}
template <int N>
static inline uint64_t T1317_NextSet(const uint64_t* w, uint64_t bit)
{
    const uint64_t b = 1ull << (bit & 63);
    uint64_t word = bit >> 6;
    uint64_t v = w[word] & ~((b - 1) | b);
    while (v == 0) {
        if (++word > N - 1)
            return (uint64_t)N * 64;
        v = w[word];
    }
    return word * 64 + 63 - __builtin_clzll(v & (0 - v));
}

// @func 0x00b4f4d0
// Dump of a draw-replay state (sub_0b4f4d0's only caller is ScanForUncompletedDrawCalls,
// 0x103ac60).  Offsets [V]; roles INFERRED from the register indices: +0x1000 holds SH register
// values (dword per register from 0x2c00: +0x1020 SPI_SHADER_PGM_LO_PS, +0x1120 _VS, +0x1830
// COMPUTE_PGM_LO), +0x1c00 / +0x1d00 are bit sets of 0x400 / 0x300 registers (context / SH).
//  1. Hex dump of each recorded packet (+0x9d68, 16-byte records, count +0xdd68): its
//     len + 1 payload dwords, into a stack buffer that is never read.  The count is not bounded
//     (up to 0x4000 dwords into a ~0x940-byte buffer): original overflow, kept [V 0xb4f540].
//  2. Two walks over the set bits of both bit sets with empty bodies (the output is compiled
//     out in this build); the first is skipped when its set is empty [V 0xb4f6a3].
//  3. Looks the bound shaders up by program address (the key of sub_0c27d50 & co.): for a
//     compute state (+0xdd70 != 0) the compute shader (tail call, result dropped); otherwise the
//     vertex / pixel pair, in the material of +0xdd78 (its +0x28) when set, else in the
//     shader library and, when either slot is missing there, over every material table.
void sub_0b4f4d0(Unk_DrawReplayState* pState)
{
    const uint8_t* s = (const uint8_t*)pState;
    char text[0x101 * 9];   // INFERRED size (as in sub_0b4f020; frame 0x9c0)

    const int64_t numPackets = *(const int64_t*)(s + 0xdd68);
    for (int64_t i = 0; i < numPackets; ++i) {
        const uint32_t* p = *(const uint32_t* const*)(s + 0x9d68 + i * 0x10);
        uint32_t n = (((const uint16_t*)p)[1] & 0x3fff) + 1;
        const uint32_t* d = p + 1;
        char* q = text;
        do {
            sprintf(q, "%08X ", *d);
            ++d;
            q += 9;
        } while (--n != 0);
    }

    const uint64_t* ctxBits = (const uint64_t*)(s + 0x1c00);
    if (!T1317_AllClear<16>(ctxBits)) {
        for (uint64_t r = T1317_FirstSet<16>(ctxBits); r < 0x400; r = T1317_NextSet<16>(ctxBits, r)) {
            // empty in this build
        }
    }
    const uint64_t* shBits = (const uint64_t*)(s + 0x1d00);
    for (uint64_t r = T1317_FirstSet<12>(shBits); r < 0x300; r = T1317_NextSet<12>(shBits, r)) {
        // empty in this build
    }

    const uint32_t* sh = (const uint32_t*)(s + 0x1000);
    if (*(const int32_t*)(s + 0xdd70) != 0) {
        sub_0c27f10((uint64_t)sh[0x20d] << 40 | (uint64_t)sh[0x20c] << 8);
        return;
    }
    const uint64_t psKey = (uint64_t)sh[0x09] << 40 | (uint64_t)sh[0x08] << 8;
    const uint64_t vsKey = (uint64_t)sh[0x49] << 40 | (uint64_t)sh[0x48] << 8;
    Unk_ShaderKeyQuery query = {};
    query.m_key1 = psKey;
    query.m_key0 = vsKey;
    query.m_material = NULL;
    void* const pBound = *(void* const*)(s + 0xdd78);
    if (pBound != NULL) {
        sub_0c27f80(*(void* const*)((const uint8_t*)pBound + 0x28), &query);
        return;
    }
    Unk_ShaderKeySlots slots = {};
    slots.m_ps = psKey;
    slots.m_vs = vsKey;
    sub_0c281a0(&slots);
    if (slots.m_vsSlot == NULL || slots.m_psSlot == NULL) {
        query.m_key1 = psKey;
        query.m_key0 = vsKey;
        sub_0c280b0(&query);
    }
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
    if ((p[0] & 0x3fffff00) == 0x31000 && p[1] == 0xdeadcaab)
        return true;
    return false;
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
