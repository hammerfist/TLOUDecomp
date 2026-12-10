// shared/src/ndlib/render/ngen/shader-pool.cpp (TU 1443, 0xc3b850..0xc3bec3, 3 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// PatchGradientAdjust [N] walks a shader's GCN machine code and rewrites literal constants
// that were authored for a 1920x1080 target at quarter resolution (480.0, 270.0, 1/480,
// 1/270) with values for the current size, read from the render-target block g_17a1290
// (+0x1a6 width, +0x1a8 height; 1.0 when zero).  It also rewrites two opcodes (see below).
// The instruction-size logic decodes the GCN encodings: SOPP/SOPC/SOP1/SOPK/SOP2, VOPC/VOP1/
// VOP2/VOP3, SMRD, VINTRP, DS, MUBUF, MTBUF, MIMG, EXP; a 0xff source operand means a
// trailing 32-bit literal.  Encoding names are from the public GCN ISA, used here only as
// comments.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"      // g_17a1290, shader binary types

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/shader-pool.cpp";

static inline float Unk_U32AsFloat(const uint32_t* p)
{
    return *(const float*)p;
}

static inline void Unk_SetLiteral(uint32_t* p, float value)
{
    *(float*)p = value;
}

// @func 0x00c3b850 sym=_ZL11sub_0c3b850PcmPKcz
// @func 0x00c3b910 sym=_ZL11sub_0c3b910PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3b850, sub_0c3b910)

// @func 0x00c3ba30
// Name: PatchGradientAdjust [string-evidence: function-name string with the assert at 0xc3bb0d].
void PatchGradientAdjust(void* pShader)
{
    const uint16_t width16  = *(const uint16_t*)(g_17a1290 + 0x1a6);
    const float width  = width16 ? (float)width16 : 1.0f;
    const uint16_t height16 = *(const uint16_t*)(g_17a1290 + 0x1a8);
    const float height = height16 ? (float)height16 : 1.0f;

    const uint32_t* pHeader;
    uint32_t* p;
    if (*(const uint32_t*)pShader == 0x6000) {
        const uint8_t* pBytes = (const uint8_t*)pShader;
        pHeader = (const uint32_t*)(pBytes + 0x10);
        p = (uint32_t*)(pBytes + *(const uint32_t*)(pBytes + 4) + 0x10);
    } else {
        Unk_ShaderCodeView view;
        sub_0ddce60(&view, pShader);
        pHeader = view.m_pHeader;
        if (pHeader[3] != 0xffffffff)
            return;
        p = view.m_pCode;
    }

    const uint32_t codeBytes = pHeader[0] & 0x7fffff;
    const Unk_ShaderBinaryInfo* pShaderBinaryInfo =
        (const Unk_ShaderBinaryInfo*)((uint8_t*)p + codeBytes - 0x1c);
    RECON_ASSERT((pShaderBinaryInfo->m_signature & 0xffffffffffffffull) == 0x7264685362724full,
                 "(((U64&)pShaderBinaryInfo->m_signature) & kShaderBinaryInfoSignatureMask) == "
                 "kShaderBinaryInfoSignatureU64",
                 s_file, "PatchGradientAdjust", 0x190);

    uint32_t* const pEnd = p + (pShaderBinaryInfo->m_08 >> 10);
    if (p >= pEnd)
        return;

    const float quarterWidth  = width * 0.25f;    // replaces 480.0
    const float invQuarterW   = 4.0f / width;     // replaces 1/480
    const float invQuarterH   = 4.0f / height;    // replaces 1/270
    const float quarterHeight = height * 0.25f;   // replaces 270.0

    do {
        uint32_t insn = *p;
        if ((insn & 0xff800000) == 0xbf800000) {            // SOPP
            p += 1;
        } else if ((insn & 0xff800000) == 0xbf000000) {     // SOPC
            p += (insn & 0xff) == 0xff ? 2 : ((insn & 0xff00) == 0xff00) + 1;
        } else if ((insn & 0xff800000) == 0xbe800000) {     // SOP1
            const uint32_t src0 = insn & 0xff;
            if ((insn & 0xffff) == 0x3ff) {                 // s_mov_b32 sdst, literal
                const float lit = Unk_U32AsFloat(p + 1);
                if (lit == 1.0f / 480.0f)
                    Unk_SetLiteral(p + 1, invQuarterW);
                else if (lit == 1.0f / 270.0f)
                    Unk_SetLiteral(p + 1, invQuarterH);
            }
            p += (src0 == 0xff) + 1;
        } else if ((insn & 0xf0000000) == 0xb0000000) {     // SOPK
            p += 1;
        } else if ((insn & 0xc0000000) == 0x80000000) {     // SOP2
            p += (insn & 0xff) == 0xff ? 2 : ((insn & 0xff00) == 0xff00) + 1;
        } else if ((insn & 0xfe000000) == 0x7c000000) {     // VOPC
            p += ((insn & 0x1ff) == 0xff) + 1;
        } else if ((insn & 0xfe000000) == 0x7e000000) {     // VOP1
            const uint32_t src0 = insn & 0x1ff;
            const uint32_t op = (insn >> 9) & 0xff;
            if (src0 == 0xff && op == 1) {                  // v_mov_b32 vdst, literal
                const float lit = Unk_U32AsFloat(p + 1);
                if (lit == 480.0f)
                    Unk_SetLiteral(p + 1, quarterWidth);
                else if (lit == 270.0f)
                    Unk_SetLiteral(p + 1, quarterHeight);
            } else if (op == 0x3a) {
                // Opcode 0x3a becomes op 1 with source 0x80 (v_mov_b32 vdst, 0).  UNRESOLVED: why.
                *p = (insn & 0xfffe0000) | 0x280;
            }
            p += (src0 == 0xff) + 1;
        } else if ((insn & 0xfc000000) == 0xd0000000) {     // VOP3
            p += 2;
        } else if ((int32_t)insn >= 0) {                    // VOP2
            const uint32_t op = (insn >> 25) & 0x3f;
            uint32_t src0;
            if (op == 3 || op == 8) {                       // two float ALU ops with a literal
                src0 = insn & 0x1ff;
                if (src0 == 0xff) {
                    const float lit = Unk_U32AsFloat(p + 1);
                    if (lit == 480.0f)
                        Unk_SetLiteral(p + 1, quarterWidth);
                    else if (lit == 270.0f)
                        Unk_SetLiteral(p + 1, quarterHeight);
                    else if (lit == 1.0f / 480.0f)
                        Unk_SetLiteral(p + 1, invQuarterW);
                    else if (lit == 1.0f / 270.0f)
                        Unk_SetLiteral(p + 1, invQuarterH);
                }
            } else {
                src0 = insn & 0x1ff;
            }
            // Ops 0x20 / 0x21 always carry a literal.
            p += src0 != 0xff ? ((op | 1) == 0x21) + 1 : 2;
        } else if ((insn & 0xf8000000) == 0xc0000000) {     // SMRD
            p += ((insn & 0xff) == 0xff) + 1;
        } else {
            switch ((int32_t)(insn & 0xfc000000)) {
            case (int32_t)0xd8000000:                       // DS
            case (int32_t)0xe0000000:                       // MUBUF
            case (int32_t)0xe8000000:                       // MTBUF
            case (int32_t)0xf8000000:                       // EXP
                p += 2;
                break;
            case (int32_t)0xf0000000: {                     // MIMG
                const uint32_t op = (insn >> 18) & 0x7f;
                switch (op) {
                // Mask 0x636360db63636363 at 0xc3bb51, ops 0x20 + bit.  Bit 0 of the first
                // dword is set for these.  UNRESOLVED: meaning of the bit and of the op set.
                case 0x20: case 0x21: case 0x25: case 0x26: case 0x28: case 0x29: case 0x2d: case 0x2e:
                case 0x30: case 0x31: case 0x35: case 0x36: case 0x38: case 0x39: case 0x3d: case 0x3e:
                case 0x40: case 0x41: case 0x43: case 0x44: case 0x46: case 0x47: case 0x4d: case 0x4e:
                case 0x50: case 0x51: case 0x55: case 0x56: case 0x58: case 0x59: case 0x5d: case 0x5e:
                    *p = insn | 1;
                    break;
                default:
                    if ((insn & 0x1fc0000) == 0x40000)       // op 1 becomes op 0
                        *p = insn & 0xfe03ffff;
                    break;
                }
                p += 2;
                break;
            }
            default:                                        // VINTRP (0xc8000000) and anything else
                p += 1;
                break;
            }
        }
    } while (p < pEnd);
}
