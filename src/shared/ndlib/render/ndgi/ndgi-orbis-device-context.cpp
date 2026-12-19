// Reconstruction of shared/src/ndlib/render/ndgi/ndgi-orbis-device-context.cpp (TU 1312,
// 0xb2e4d0..0xb32f0a, 148 functions; the thin wrappers are reconstructed here) by render-1.
// Path from the TU's unique __FILE__ string.
//
// The ndgi device context for Orbis.  The object starts with the Gnmx graphics context, which
// most functions here call directly with fixed arguments (unk/gnmx.h: prebuilt SDK code, kept
// as interfaces with placeholder names, so the meaning of those arguments is UNRESOLVED); the
// member at +0x2e8 receives the TU 1824 calls, with a shader-stage number 0..3 as the first
// argument.  The cached filters in cached-device-context.cpp (TU 1316) sit in front of several
// of these setters.
//
// All 148 functions are reconstructed.  The bare jump thunks (0xb301b0, 0xb32ad0, 0xb32ae0,
// 0xb32af0, 0xb32b50, 0xb32de0) are given the argument counts their callers pass, which the
// thunks themselves do not show.  Three original bugs are kept and commented: the dangling
// `&p` in 0xb307d0, the `(&pBuffer)[idx]` read in 0xb2f490, and the NULL reads in 0xb31740 /
// 0xb32090.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // Unk_JobDesc, sub_0c6ad30
#include "unk/job.h"     // Unk_JobNameRecord, sub_0002570
#include "unk/gnmx.h"
#include "unk/render.h"
#include "unk/ndlib-gui.h"   // sub_0b32ad0 / sub_0b32ae0 declarations
#include "unk/ndlib-fx.h"    // sub_0b309c0 declaration
#include "unk/camera.h"      // g_181a770

static inline Unk_GnmxGfxContext* Gnmx(Unk_GfxContext* pCtx)
{
    return (Unk_GnmxGfxContext*)pCtx;
}

static inline Unk_Gnmx1824* Gnmx1824(Unk_GfxContext* pCtx)
{
    return (Unk_Gnmx1824*)((uint8_t*)pCtx + 0x2e8);
}

static inline Unk_NdgiDeviceContext* View(Unk_GfxContext* pCtx)
{
    return (Unk_NdgiDeviceContext*)pCtx;
}

// @func 0x00b2e4d0 sym=_ZL11sub_0b2e4d0PcmPKcz
// @func 0x00b2e590 sym=_ZL11sub_0b2e590PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b2e4d0, sub_0b2e590)

// @func 0x00b2e6b0
void sub_0b2e6b0(void* p) { g_19b39b0 = p; }
// @func 0x00b2e6c0
void sub_0b2e6c0(void* p) { g_19b39b8 = p; }
// @func 0x00b2e6d0
void sub_0b2e6d0(void* p) { g_19b39c0 = p; }
// @func 0x00b2e6e0
void sub_0b2e6e0(void* p) { g_19b39c8 = p; }
// @func 0x00b2e6f0
void sub_0b2e6f0(void* p) { g_19b39d0 = p; }
// @func 0x00b2e700
void sub_0b2e700(void* p) { g_19b39d8 = p; }
// @func 0x00b2e710
void* sub_0b2e710(void) { return g_19b39b0; }
// @func 0x00b2e720
void* sub_0b2e720(void) { return g_19b39b8; }
// @func 0x00b2e730
void* sub_0b2e730(void) { return g_19b39c0; }
// @func 0x00b2e740
void* sub_0b2e740(void) { return g_19b39c8; }
// @func 0x00b2e750
void* sub_0b2e750(void) { return g_19b39d0; }
// @func 0x00b2e760
void* sub_0b2e760(void) { return g_19b39d8; }

// @func 0x00b2ea30
void sub_0b2ea30(Unk_GfxContext* pCtx, uint64_t a, uint64_t b, uint32_t dwords, bool c)
{
    sub_0b2e770(pCtx, a, b, dwords, !c);
}

// @func 0x00b2ec50
// Writes value into 8 bytes taken from sub_0dfbcb0 (only the low dword is stored).
void sub_0b2ec50(Unk_GfxContext* pCtx, uint32_t value)
{
    *(uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3) = value;
}

// @func 0x00b2ec70
void sub_0b2ec70(Unk_GfxContext* pCtx, void* p, uint32_t value)
{
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, p, 1, value, 0, 2);
}

// @func 0x00b2ecb0
void sub_0b2ecb0(Unk_GfxContext* pCtx, void* p, uint32_t value)
{
    sub_0dfcaf0(Gnmx(pCtx), p, 0xffffffffu, 3, value);
}

// @func 0x00b2f3b0
void sub_0b2f3b0(Unk_GfxContext* pCtx, void* p, uint32_t count)
{
    sub_0dd2ea0(Gnmx1824(pCtx), 2, 0, count, p);
}

// @func 0x00b2f480
// Empty (signature UNRESOLVED).
void sub_0b2f480(void)
{
}

// @func 0x00b2f710
void sub_0b2f710(Unk_GfxContext* pCtx, uint32_t index)
{
    sub_0dfa630(Gnmx(pCtx), sub_0b284f0((int32_t)index));
}

// A control word built in a temporary (uninitialised, then bit 30 cleared by sub_0df50a0): the
// image gives it its own 8-aligned stack slot (rbp-0x30, the slot the compiler gives a
// temporary; a plain local sits at rbp-0x2c) [V 0xb2f74d].  File-local; INFERRED form.
struct NdgiCtx_ControlWord {
    uint32_t value;
    NdgiCtx_ControlWord() {}
    uint32_t Disabled()
    {
        sub_0df50a0(&value, false);
        return value;
    }
};

// A data-format word returned by value and queried in place: the image passes the address of
// a temporary in its own 8-aligned slot [V 0xb309f8, 0xb30a9d].  File-local; INFERRED form.
struct NdgiCtx_DataFormat {
    uint32_t value;
    uint32_t BytesPerElement() const { return sub_0ddf5d0(&value); }
};

// @func 0x00b2f730
// Blend state: two dwords, a control word for each enabled render target (others get a control
// word with only bit 30 cleared, the rest of the stack word uninitialised: original behaviour),
// an optional blend factor, and the second word ANDed with *pMask (all bits when NULL).
void sub_0b2f730(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const void* pMaskArg,
                 uint8_t targetMask)
{
    const uint32_t* pMask = (const uint32_t*)pMaskArg;
    const uint32_t* state = (const uint32_t*)pBlendState;
    // Q14: one call per branch (the image keeps the loop rolled, 0xb2f760-0xb2f78f).
    for (uint32_t i = 0; i < 8; i++) {
        if ((targetMask >> i) & 1) {
            sub_0df9e90(Gnmx(pCtx), i, state[0]);
        } else {
            sub_0df9e90(Gnmx(pCtx), i, NdgiCtx_ControlWord().Disabled());
        }
    }
    if (pBlendFactor)
        sub_0df9ec0(Gnmx(pCtx), pBlendFactor[0], pBlendFactor[1], pBlendFactor[2], pBlendFactor[3]);
    sub_0df9e50(Gnmx(pCtx), state[1] & (pMask ? *pMask : 0xffffffffu));
}

// @func 0x00b2f7f0
// Depth state: three dwords at +0 / +5 (16 bits) / +8.  The middle call packs the reference
// into bits 0-7 and 24-31 around the 16 bits from +5.
void sub_0b2f7f0(Unk_GfxContext* pCtx, void* pDepthState, uint32_t stencilRef)
{
    const uint8_t* state = (const uint8_t*)pDepthState;
    sub_0df9fa0(Gnmx(pCtx), *(const uint32_t*)state);
    uint32_t bits = ((uint32_t)*(const uint16_t*)(state + 5) << 8) | (stencilRef & 0xff) | (stencilRef << 24);
    sub_0df9ef0(Gnmx(pCtx), bits);
    sub_0df9fd0(Gnmx(pCtx), *(const uint32_t*)(state + 8));
}

// @func 0x00b2fd00
// Event 0x2f on a zeroed 8-byte block, then 0xb2ecb0's call on the same block.
void sub_0b2fd00(Unk_GfxContext* pCtx)
{
    uint64_t* block = (uint64_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    *block = 0;
    sub_0dfcf40(Gnmx(pCtx), 0x2f, block, 1);
    sub_0dfcaf0(Gnmx(pCtx), block, 0xffffffffu, 3, 1);
}

// @func 0x00b2ff00
// Raster state: two dwords.
void sub_0b2ff00(Unk_GfxContext* pCtx, void* pRasterState)
{
    const uint32_t* state = (const uint32_t*)pRasterState;
    sub_0dfc440(Gnmx(pCtx), state[0]);
    sub_0dfc320(Gnmx(pCtx), state[1]);
}

// @func 0x00b30560
// Empty (signature UNRESOLVED).
void sub_0b30560(void)
{
}

// @func 0x00b30570
void sub_0b30570(Unk_GfxContext* pCtx) { sub_0dfbb30(Gnmx(pCtx), 0x16); }

// @func 0x00b30580
void sub_0b30580(Unk_GfxContext* pCtx) { sub_0dfbb30(Gnmx(pCtx), 0x2e); }

// @func 0x00b30590
void sub_0b30590(Unk_GfxContext* pCtx) { sub_0dfccf0(Gnmx(pCtx), 0x3b, 0, 1); }

// @func 0x00b305b0
void sub_0b305b0(Unk_GfxContext* pCtx, uint32_t value) { sub_0dfccf0(Gnmx(pCtx), 0x3b, value, 1); }

// @func 0x00b306d0
// value is 64-bit here (moved whole, then truncated) [V 0xb306d0].
void sub_0b306d0(Unk_GfxContext* pCtx, void* p, uint64_t value)
{
    sub_0dfcaf0(Gnmx(pCtx), p, 0xffffffffu, 3, (uint32_t)value);
}

// @func 0x00b306f0
void sub_0b306f0(Unk_GfxContext* pCtx, void* p) { sub_0dfcaf0(Gnmx(pCtx), p, 0xffffffffu, 3, 1); }

// @func 0x00b30710
// Byte-identical to 0xb306f0.
void sub_0b30710(Unk_GfxContext* pCtx, void* p) { sub_0dfcaf0(Gnmx(pCtx), p, 0xffffffffu, 3, 1); }

// @func 0x00b30730
// Job entry: the job argument points at a function pointer, called with the argument itself.
void RunUserReadBackCallback(uint64_t arg)
{
    (*(void (**)(uint64_t))arg)(arg);
}

// @func 0x00b30850
// Empty (signature UNRESOLVED).
void sub_0b30850(void)
{
}

// @func 0x00b30860
// Empty (signature UNRESOLVED).
void sub_0b30860(void)
{
}

// @func 0x00b30870
// Empty (signature UNRESOLVED).
void sub_0b30870(void)
{
}

// @func 0x00b30880
// As 0xb2fd00 with event 0x30.
void sub_0b30880(Unk_GfxContext* pCtx)
{
    uint64_t* block = (uint64_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    *block = 0;
    sub_0dfcf40(Gnmx(pCtx), 0x30, block, 1);
    sub_0dfcaf0(Gnmx(pCtx), block, 0xffffffffu, 3, 1);
}

// @func 0x00b308e0
void sub_0b308e0(Unk_GfxContext* pCtx) { View(pCtx)->field_e888 = 1; }

// @func 0x00b308f0
void sub_0b308f0(Unk_GfxContext* pCtx) { View(pCtx)->field_e888 = 0; }

// @func 0x00b31160
void sub_0b31160(Unk_GfxContext* pCtx)
{
    sub_0dfbb30(Gnmx(pCtx), 0x2e);
    sub_0df9f70(Gnmx(pCtx), 2, 0xcc);
}

// @func 0x00b31190
void sub_0b31190(Unk_GfxContext* pCtx) { sub_0df9f70(Gnmx(pCtx), 1, 0xcc); }

// @func 0x00b311a0
void sub_0b311a0(Unk_GfxContext* pCtx, void* p, uint32_t value)
{
    sub_0dfc9a0(Gnmx(pCtx), 4, 0, p, 1, value, 0, 0);
}

// @func 0x00b31470
void sub_0b31470(Unk_GfxContext* pCtx)
{
    sub_0df9f70(Gnmx(pCtx), 1, 0xcc);
    sub_0dfbb30(Gnmx(pCtx), 0x2e);
}

// @func 0x00b31a70
void sub_0b31a70(Unk_GfxContext* pCtx, void* p, uint32_t bytes) { sub_0dd3670(Gnmx1824(pCtx), 2, p, bytes >> 2); }

// @func 0x00b31a90
void sub_0b31a90(Unk_GfxContext* pCtx, void* p, uint32_t bytes) { sub_0dd3670(Gnmx1824(pCtx), 1, p, bytes >> 2); }

// @func 0x00b31ab0
void sub_0b31ab0(Unk_GfxContext* pCtx, void* p, uint32_t bytes) { sub_0dd3670(Gnmx1824(pCtx), 3, p, bytes >> 2); }

// @func 0x00b31ad0
void sub_0b31ad0(Unk_GfxContext* pCtx, void* p, uint32_t bytes) { sub_0dd3670(Gnmx1824(pCtx), 0, p, bytes >> 2); }

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/ndgi-orbis-device-context.cpp";

// Inlined into all five constant-buffer setters (function name from the assert).  Buffer types
// 4, 7 and 8 (bt mask 0x190) must be unique dynamic single-frame copies; NULL entries are passed
// on unchecked.
static inline void SetConstantBuffers(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count,
                                      void* const* pp)
{
    for (; count != 0; count--, slot++, pp++) {
        void* buffer = *pp;
        if (buffer) {
            uint64_t bits = sub_0b43550(pp)->field_08;
            switch ((uint16_t)bits) {
            case 4:
            case 7:
            case 8:
                RECON_ASSERT((int64_t)bits < 0, "desc.m_bUniqueDynamicSingleFrameCopy", s_file,
                             "SetConstantBuffers", 0x688);
                break;
            default:
                break;
            }
        }
        sub_0dd21d0(Gnmx1824(pCtx), stage, slot, buffer);
    }
}

static inline void SetSamplers(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count,
                               void* const* pp)
{
    for (; count != 0; count--, slot++, pp++)
        sub_0dd19b0(Gnmx1824(pCtx), stage, slot, *pp);
}

// @func 0x00b31af0
// Same loop as SetConstantBuffers with the two increments in the other order [V 0xb31b8f].
void sub_0b31af0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp)
{
    for (; count != 0; count--, pp++, slot++) {
        void* buffer = *pp;
        if (buffer) {
            uint64_t bits = sub_0b43550(pp)->field_08;
            switch ((uint16_t)bits) {
            case 4:
            case 7:
            case 8:
                RECON_ASSERT((int64_t)bits < 0, "desc.m_bUniqueDynamicSingleFrameCopy", s_file,
                             "SetConstantBuffers", 0x688);
                break;
            default:
                break;
            }
        }
        sub_0dd21d0(Gnmx1824(pCtx), stage, slot, buffer);
    }
}

// @func 0x00b31bb0
// Stage 2 (VS: SetVsConstantBuffers).
void sub_0b31bb0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetConstantBuffers(pCtx, 2, slot, count, pp);
}

// @func 0x00b31c70
// Stage 1 (PS: SetPsConstantBuffers).
void sub_0b31c70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetConstantBuffers(pCtx, 1, slot, count, pp);
}

// @func 0x00b31d30
void sub_0b31d30(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetConstantBuffers(pCtx, 3, slot, count, pp);
}

// @func 0x00b31df0
void sub_0b31df0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetConstantBuffers(pCtx, 0, slot, count, pp);
}

// @func 0x00b31eb0
// Same loop as SetSamplers with the two increments in the other order [V 0xb31ef0].
void sub_0b31eb0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* pp)
{
    for (; count != 0; count--, pp++, slot++)
        sub_0dd19b0(Gnmx1824(pCtx), stage, slot, *pp);
}

// @func 0x00b31f10
// Stage 2 (VS: SetVsSamplers).
void sub_0b31f10(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetSamplers(pCtx, 2, slot, count, pp);
}

// @func 0x00b31f70
// Stage 1 (PS: SetPsSamplers).
void sub_0b31f70(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetSamplers(pCtx, 1, slot, count, pp);
}

// @func 0x00b31fd0
void sub_0b31fd0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetSamplers(pCtx, 3, slot, count, pp);
}

// @func 0x00b32030
void sub_0b32030(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    SetSamplers(pCtx, 0, slot, count, pp);
}

// @func 0x00b321b0
// Stage 2 (VS, by the cached caller SetVsTextures).
void sub_0b321b0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b32090(pCtx, 2, slot, count, pp);
}

// @func 0x00b321d0
// Stage 1 (PS, by the cached caller SetPsTextures).
void sub_0b321d0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b32090(pCtx, 1, slot, count, pp);
}

// @func 0x00b321f0
void sub_0b321f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b32090(pCtx, 3, slot, count, pp);
}

// @func 0x00b32210
void sub_0b32210(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b32090(pCtx, 0, slot, count, pp);
}

// @func 0x00b323f0
void sub_0b323f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b2fbd0(pCtx, 1, slot, count, pp);
}

// @func 0x00b32410
void sub_0b32410(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* pp)
{
    sub_0b2fbd0(pCtx, 0, slot, count, pp);
}

// @func 0x00b32920
void sub_0b32920(Unk_GfxContext* pCtx, uint32_t index)
{
    uint32_t v = sub_0b28520((int32_t)index);
    View(pCtx)->field_030c = v;
    sub_0dfbc40(Gnmx(pCtx), v);
}

// @func 0x00b32ab0
uint64_t sub_0b32ab0(Unk_GfxContext* pCtx, const uint64_t* p)
{
    (void)pCtx;
    return *p;
}

// @func 0x00b32ac0
// Empty (signature UNRESOLVED).
void sub_0b32ac0(void)
{
}

// @func 0x00b32d40
void sub_0b32d40(Unk_GfxContext* pCtx) { sub_0dfc2a0(Gnmx(pCtx), 1); }

// @func 0x00b32d50
void sub_0b32d50(Unk_GfxContext* pCtx) { sub_0dfc2a0(Gnmx(pCtx), 0); }

// @func 0x00b32df0
void sub_0b32df0(Unk_GfxContext* pCtx)
{
    uint32_t a = sub_0b3a660();
    uint32_t b = sub_0b3a620();
    sub_0dfcff0(Gnmx(pCtx), a, b);
}

// @func 0x00b32ef0
// Static initialiser of the TU: registers the RunUserReadBackCallback job under its name.
void sub_0b32ef0(void)
{
    sub_0002570(&g_19b39e0, "RunUserReadBackCallback", RunUserReadBackCallback);
}

// ================================ batch 2 (render-1) ================================

// The GPU address of an ndgi buffer: the first two words of the object a handle points to
// (40 bits: low word, then 12 bits of the second) [V 0xb2f324].
static inline uint64_t BufferAddress(const void* p)
{
    const uint32_t* w = (const uint32_t*)p;
    return (((uint64_t)w[1] & 0xfff) << 32) | w[0];
}

// @func 0x00b2f670
// Bind an index buffer: format 0x39 is 16-bit (index size 0), others 32-bit (index size 0x10,
// or 1 for format 0x2a).  The count is the buffer size past `offset` in indices.
void sub_0b2f670(Unk_GfxContext* pCtx, void* pIndexBuffer, uint32_t format, uint32_t offset)
{
    const uint32_t size = format == 0x2a ? 1 : 0x10;
    void* h = pIndexBuffer;
    const uint32_t* desc = sub_0b43550(&h);
    const uint32_t bytes = desc[0] - offset;
    const uint32_t indexSize = format != 0x39 ? size : 0;
    sub_0dfb430(Gnmx(pCtx), bytes >> ((format != 0x39) + 1));
    sub_0dfb3c0(Gnmx(pCtx), indexSize, 2);
    sub_0dfb400(Gnmx(pCtx), BufferAddress(h) + offset);
}

// @func 0x00b2ff30
void sub_0b2ff30(Unk_GfxContext* pCtx, void* hA, void* hB)
{
    void* h = hA;
    const uint32_t dwords = sub_0b3df60(&h) >> 2;
    const uint64_t a = (uint64_t)sub_0e08a60(h) << 8;
    const uint64_t b = (uint64_t)sub_0e08a60(hB) << 8;
    sub_0b2e770(pCtx, a, b, dwords, !View(pCtx)->field_e888);
}

// @func 0x00b2ffa0
// GPU copy between two ndgi buffers (the size is pSlot's).
void sub_0b2ffa0(Unk_GfxContext* pCtx, void* pSlot, void* pBuf)
{
    void* h = pSlot;
    const uint32_t* desc = sub_0b43550(&h);
    const uint32_t size = desc[0];
    sub_0b2e770(pCtx, BufferAddress(h), BufferAddress(pBuf), size >> 2, !View(pCtx)->field_e888);
}

// @func 0x00b30010
void sub_0b30010(void* pCmd, const uint32_t* pBuffer, uint32_t offset, const int32_t* p)
{
    if (p[1] < 0)
        return;
    const uint64_t addr = BufferAddress(pBuffer) + offset;
    sub_0ddbc20(pCmd, addr, sub_0b3aa50(p[1]), 4, 1);
}

// @func 0x00b301c0
void sub_0b301c0(Unk_GfxContext* pCtx, uint32_t count, uint32_t a, uint32_t b)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (v->field_e8c8 != b) {
        sub_0dfa680(Gnmx(pCtx), b);
        v->field_e8c8 = b;
    }
    sub_0dd7460(Gnmx1824(pCtx));
    sub_0dfaa70(Gnmx(pCtx), a, count, 0);
    sub_0dd7780(Gnmx1824(pCtx));
}

// @func 0x00b30230
void sub_0b30230(Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c)
{
    sub_0dfb450(Gnmx(pCtx), b);
    sub_0dfb1e0(Gnmx(pCtx), a, 1);
    sub_0dd7460(Gnmx1824(pCtx));
    sub_0dfaa70(Gnmx(pCtx), c, a, 0);
    sub_0dd7780(Gnmx1824(pCtx));
    sub_0dfb450(Gnmx(pCtx), 1);
    sub_0dfb1e0(Gnmx(pCtx), 1, 1);
}

// @func 0x00b302b0
void sub_0b302b0(Unk_GfxContext* pCtx, void* pArgsBuffer, uint32_t offset)
{
    sub_0dfa8d0(Gnmx(pCtx), 0, BufferAddress(pArgsBuffer));
    sub_0dfcb50(Gnmx(pCtx));
    sub_0b32e20(pCtx, offset, 0);
}

// @func 0x00b302f0
void sub_0b302f0(Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    sub_0dfa680(Gnmx(pCtx), b);
    sub_0dd7460(Gnmx1824(pCtx));
    sub_0dfa820(Gnmx(pCtx), a, 0);
    sub_0dd7780(Gnmx1824(pCtx));
}

static inline void Dispatch(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z)
{
    sub_0dd7790(Gnmx1824(pCtx));
    sub_0dfb0f0(Gnmx(pCtx), x, y, z, View(pCtx)->field_e855);
    sub_0dd7870(Gnmx1824(pCtx));
}

// @func 0x00b30340
void sub_0b30340(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z, void** ppLabel)
{
    Dispatch(pCtx, x, y, z);
    if (!ppLabel)
        return;
    uint32_t* label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    label[0] = 0;
    *ppLabel = label;
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label, 1, 1, 0, 2);
}

// @func 0x00b30400
void sub_0b30400(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z, void* p)
{
    Dispatch(pCtx, x, y, z);
    if (!p)
        return;
    *(uint32_t*)p = 0;
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, p, 1, 1, 0, 2);
}

// File-local view (INFERRED; only this TU's resource binders read it): an ndgi resource object as the
// slot binders see it.  The low two bits of the first word select the bind path [V 0xb2fa58].
struct Ndgi_BindRes
{
    uint32_t m_00;   // +0x00 bits 0..1 kind
    int32_t  m_04;   // +0x04 negative = not bound [V 0xb2fb38]
    void*    m_08;   // +0x08 payload handed to the Gnmx binder
};

// @func 0x00b2fa20
void sub_0b2fa20(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, Ndgi_BindRes* const* pp)
{
    for (; count != 0; --count, ++pp, ++slot) {
        const Ndgi_BindRes* p = *pp;
        if (p) {
            const uint32_t kind = p->m_00 & 3;
            if (kind == 1) {
                sub_0dd2c70(Gnmx1824(pCtx), stage, slot, p->m_08);
            } else {
                void* payload = NULL;
                if (kind == 2)
                    payload = p->m_08;
                else if (kind == 3)
                    payload = p->m_08;
                sub_0dd2720(Gnmx1824(pCtx), stage, slot, payload);
            }
        } else {
            sub_0dd2c70(Gnmx1824(pCtx), stage, slot, NULL);
            sub_0dd2720(Gnmx1824(pCtx), stage, slot, NULL);
        }
    }
}

// @func 0x00b2fae0
// Q14: the loop increments are listed in the order the original updates the induction registers,
// and the byte count is a local computed before the tail call's context argument.
void sub_0b2fae0(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count,
                 Ndgi_BindRes* const* pp, const int32_t* pIndex)
{
    const uint32_t base = stage * 16 + 0x400;
    const uint32_t end = count + slot;
    if (count != 0) {
        if (pIndex) {
            for (; count != 0; --count, ++pIndex, ++pp, ++slot) {
                const Ndgi_BindRes* p = *pp;
                if (p && p->m_04 >= 0 && *pIndex != -1)
                    sub_0ddc1b0(Gnmx(pCtx), base, slot, 1, *pIndex);
            }
        } else {
            for (; count != 0; --count, ++pp, ++slot) {
                const Ndgi_BindRes* p = *pp;
                if (p && p->m_04 >= 0)
                    sub_0ddc1b0(Gnmx(pCtx), base, slot, 1, 0);
            }
        }
    }
    const uint32_t endBytes = end * 4;
    sub_0dd34c0(Gnmx1824(pCtx), stage, base, endBytes);
}

// @func 0x00b2fd60
// Write a zeroed label, have the GPU write it at end of pipe, wait for it, then 0xcc.
void sub_0b2fd60(Unk_GfxContext* pCtx)
{
    uint32_t* label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    label[0] = 0;
    sub_0dfc9a0(Gnmx(pCtx), 4, 0, label, 1, 1, 0, 0);
    sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
    sub_0df9f70(Gnmx(pCtx), 1, 0xcc);
}

// @func 0x00b304a0
// Indirect dispatch from an argument buffer; optionally returns a new end-of-pipe label.
void sub_0b304a0(Unk_GfxContext* pCtx, void* pArgsBuffer, uint32_t offset, void** ppLabel)
{
    sub_0dfa8d0(Gnmx(pCtx), 0, BufferAddress(pArgsBuffer));
    sub_0dd7790(Gnmx1824(pCtx));
    sub_0dfb170(Gnmx(pCtx), offset, View(pCtx)->field_e855);
    sub_0dd7870(Gnmx1824(pCtx));
    if (!ppLabel)
        return;
    uint32_t* label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    label[0] = 0;
    *ppLabel = label;
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label, 1, 1, 0, 2);
}

// @func 0x00b305d0
// GPU copy of `size` bytes from an ndgi buffer to a GPU address.
void sub_0b305d0(Unk_GfxContext* pCtx, void* pBuffer, uint64_t dst, uint32_t size)
{
    void* h = pBuffer;
    sub_0b43550(&h);   // result unused [V 0xb305ea]
    sub_0b2e770(pCtx, BufferAddress(h), dst, size >> 2, !View(pCtx)->field_e888);
}

// @func 0x00b30630
void sub_0b30630(Unk_GfxContext* pCtx, void* pTex, void* a, void* b, uint32_t rows)
{
    void* h = pTex;
    const uint32_t wh = *(const uint32_t*)sub_0b3fa80(&h);
    const uint32_t height = wh >> 16;
    if (height < rows)
        rows = height;
    sub_0b2ea40(pCtx, a, b, wh & 0xffff, rows, View(pCtx)->field_e888);
}

// @func 0x00b30690
// GPU copy from a GPU address into an ndgi buffer; the size is rounded up to 16 bytes.
void sub_0b30690(Unk_GfxContext* pCtx, void* pBuffer, uint64_t src, uint32_t size)
{
    sub_0b2e770(pCtx, src, BufferAddress(pBuffer), ((size + 0xf) >> 2) & 0x3ffffffc,
                !View(pCtx)->field_e888);
}

// Read-back record built by 0xb307d0 in command-buffer memory and run by 0xb30740.
struct Ndgi_ReadBack   // INFERRED file-local view (0x28 bytes from sub_0dfbcb0)
{
    void   (*m_fn)(Ndgi_ReadBack*);   // +0x00
    uint64_t m_08;                    // +0x08
    uint64_t m_next;                  // +0x10 list at context +0xe898
    const void* m_src;                // +0x18 source GPU address
    Unk_NdgiReadBackDst* m_dst;       // +0x20
};

// @func 0x00b30740
void sub_0b30740(Ndgi_ReadBack* p)
{
    if (!p->m_src || !p->m_dst)
        return;
    memcpy(p->m_dst->m_08, p->m_src, p->m_dst->m_10);
    const uint64_t arg = (uint64_t)p->m_dst;
    Unk_JobDesc desc;
    desc.field_00 = RunUserReadBackCallback;
    desc.field_08 = arg;
    memset(desc.field_10, 0, sizeof(desc) - offsetof(Unk_JobDesc, field_10));   // +0x10..+0x3f [V 0xb307b3]
    sub_0c6ad30(&desc, 1, NULL, "", 0, "", 3, 0x3f);
}

// @func 0x00b307d0
void sub_0b307d0(Unk_GfxContext* pCtx, void* pBuffer, Unk_NdgiReadBackDst* pDst)
{
    Ndgi_ReadBack* p = (Ndgi_ReadBack*)sub_0dfbcb0(Gnmx(pCtx), 0x28, 3);
    p->m_fn = sub_0b30740;
    // Original code: m_08 receives the address of the local pointer variable, which dies on return
    // [V 0xb30800]; kept as is.
    p->m_08 = (uint64_t)&p;
    p->m_src = (const void*)BufferAddress(pBuffer);
    p->m_dst = pDst;
    Ndgi_ReadBack* pNode = p;
    pNode->m_next = View(pCtx)->field_e898;
    View(pCtx)->field_e898 = (uint64_t)pNode;
}

// @func 0x00b30900
void sub_0b30900(Unk_GfxContext* pCtx, void* a, uint32_t b, int32_t index)
{
    void* entry = AllocJobSignalEntry(g_1973690, a, b);
    sub_0dfca30(Gnmx(pCtx), 4, 0, entry, 2, 1, sub_0b28540(index), 0);
}

// @func 0x00b30960
void sub_0b30960(Unk_GfxContext* pCtx, void* a, uint32_t b, int32_t index)
{
    void* entry = AllocJobSignalEntry(g_1973690, a, b);
    sub_0dfca30(Gnmx(pCtx), 0x28, 0, entry, 2, 1, sub_0b28540(index), 0);
}

// @func 0x00b309c0
// Declared in ndlib-fx.h with 32-bit arguments; only their low bytes are read [V 0xb309e0, 0xb30a4f].
void sub_0b309c0(Unk_GfxContext* pCtx, void* pSurface, uint32_t shiftArg, uint32_t flagArg)
{
    const uint8_t shift = (uint8_t)shiftArg;
    const bool flag = (uint8_t)flagArg != 0;
    const uint32_t* t = (const uint32_t*)*(void* const*)pSurface;
    const uint32_t mask = 0x40u << shift;
    const uint32_t addr = sub_0df7a60(t);
    const uint32_t bpp = NdgiCtx_DataFormat{ sub_0df77d0(t) }.BytesPerElement();
    const uint32_t pitch = ((((t[2] << 6) & 0xfffffc0) + 0x40) * bpp) << ((t[5] >> 15) & 3);
    const uint32_t size = ((((t[3] >> 13) & 0x7ff) + 1) * pitch) >> 8;
    sub_0dfbb60(Gnmx(pCtx), addr, size, mask, flag ? 0x38 : 0, 0x2000000, 1);
}

// @func 0x00b30a70
void sub_0b30a70(Unk_GfxContext* pCtx, void* const* ppTarget, uint32_t, uint32_t, bool flag)
{
    const uint32_t* t = (const uint32_t*)*ppTarget;
    const uint32_t addr = sub_0de1460(t);
    const uint32_t bpp = NdgiCtx_DataFormat{ sub_0ddf410(t[0] & 3) }.BytesPerElement();
    const uint32_t pitch = ((((t[7] << 6) & 0xfffffc0) + 0x40) * bpp) << ((t[0] >> 2) & 3);
    const uint32_t size = ((((t[8] >> 13) & 0x7ff) + 1) * pitch) >> 8;
    sub_0dfbb60(Gnmx(pCtx), addr, size, 0x4000, flag ? 0x38 : 0, 0x4000000, 1);
}

// @func 0x00b30b20
void sub_0b30b20(Unk_GfxContext* pCtx, void* const* ppTarget, uint32_t, uint32_t, bool flag)
{
    const uint32_t* t = (const uint32_t*)*ppTarget;
    const uint32_t addr = sub_0de1a30(t);
    const uint32_t pitch = sub_0de1ca0(t);
    const uint32_t size = ((((t[8] >> 13) & 0x7ff) + 1) * pitch) >> 8;
    sub_0dfbb60(Gnmx(pCtx), addr, size, 0x4000, flag ? 0x38 : 0, 0x2000000, 1);
}

// @func 0x00b30fa0
// Clear a depth target (bit 0) and its stencil (bit 1) with a compute fill of the depth memory.
void sub_0b30fa0(Unk_GfxContext* pCtx, void* const* ppTarget, uint32_t flags, uint8_t stencil, uint32_t size,
                 float depth)
{
    if (!(flags & 1))
        return;
    sub_0dfbb30(Gnmx(pCtx), 0x2c);
    uint32_t value = 0xfffffff0;
    if (flags & 2) {
        sub_0dfa0b0(Gnmx(pCtx), stencil);
        value = 0xfffc0000;
    }
    uint32_t pattern[2];
    pattern[0] = value;
    pattern[1] = value;
    const uint32_t* t = (const uint32_t*)*ppTarget;
    const uint64_t addr = (uint64_t)t[9] << 8;
    MemSetCompute(pCtx, addr, pattern, (size * sub_0de1c30(t)) >> 3);
    sub_0dfa090(Gnmx(pCtx), depth);
    sub_0dfccf0(Gnmx(pCtx), 0x3b, 0, 1);
}

// @func 0x00b31050
void sub_0b31050(Unk_GfxContext* pCtx, void* pBuffer, void* p)
{
    // The buffer handle is read through the parameter's own slot [V store at 0xb3105f, before the call].
    sub_0dfbb30(Gnmx(pCtx), 0x31);
    const uint32_t n = sub_0b43d90((const uint64_t*)&pBuffer) >> 4;
    sub_0b2ee70(pCtx, sub_0b43d40((const uint64_t*)&pBuffer), p, n);
}

// @func 0x00b310b0
void sub_0b310b0(Unk_GfxContext* pCtx, const uint32_t* pTarget)
{
    uint64_t pattern = 0xfffc000ffffc000full;
    const uint64_t addr = (uint64_t)pTarget[9] << 8;
    MemSetCompute(pCtx, addr, &pattern, sub_0de1c30(pTarget) >> 3);
}

// @func 0x00b31100
// Same code as 0xb31050.
void sub_0b31100(Unk_GfxContext* pCtx, void* pBuffer, void* p)
{
    // The buffer handle is read through the parameter's own slot [V store at 0xb3105f, before the call].
    sub_0dfbb30(Gnmx(pCtx), 0x31);
    const uint32_t n = sub_0b43d90((const uint64_t*)&pBuffer) >> 4;
    sub_0b2ee70(pCtx, sub_0b43d40((const uint64_t*)&pBuffer), p, n);
}

// File-local: the Gnm register words built through the sub_0df5xxx helpers sit in 8-byte stack
// slots (rbp-0x18 with rbp-0x14 unused, rbp-0x20 for a second one), so each is an 8-byte object
// whose first dword is the register value.
// UNRESOLVED: the type of that object and its second dword (never touched here).
struct Ndgi_RegSlot
{
    uint32_t m_reg;
    uint32_t m_unk04;
};

// @func 0x00b311e0
void sub_0b311e0(Unk_GfxContext* pCtx, bool keep)
{
    Ndgi_RegSlot reg;
    sub_0df5330(&reg.m_reg);
    if (!keep) {
        sub_0df5390(&reg.m_reg, 1);
        sub_0df5380(&reg.m_reg, 1);
    }
    sub_0dfc270(Gnmx(pCtx), reg.m_reg);
}

// @func 0x00b31230
// The second argument (declared in render.h) is not read [V].
void sub_0b31230(Unk_GfxContext* pCtx, void* const*)
{
    sub_0dfbb30(Gnmx(pCtx), 0x2c);
    Ndgi_RegSlot reg;
    sub_0df5330(&reg.m_reg);
    sub_0df5390(&reg.m_reg, 1);
    sub_0df5380(&reg.m_reg, 1);
    sub_0dfc270(Gnmx(pCtx), reg.m_reg);
    sub_0df9f70(Gnmx(pCtx), 0, 0xcc);
}

// @func 0x00b313d0
void sub_0b313d0(Unk_GfxContext* pCtx)
{
    sub_0dfbb30(Gnmx(pCtx), 0x2e);
    Ndgi_RegSlot blend;
    sub_0df5090(&blend.m_reg);
    sub_0df50a0(&blend.m_reg, false);
    sub_0df9e90(Gnmx(pCtx), 0, blend.m_reg);
    sub_0df9e50(Gnmx(pCtx), 0xf);
    sub_0df9f70(Gnmx(pCtx), 5, 0xcc);
    Ndgi_RegSlot depth;
    sub_0df58a0(&depth.m_reg);
    sub_0df58b0(&depth.m_reg, false, 7);
    sub_0df5910(&depth.m_reg, true);
    sub_0df9fa0(Gnmx(pCtx), depth.m_reg);
}

// @func 0x00b31740
// Build a constant block in frame memory: `nConst` 16-byte constants, then the GPU addresses of
// `nBuf` buffers, then the descriptors of `nTex` textures (16 bytes, or 32 for kinds 2/3), and
// bind it for `stage` as a 2-dword (mode 1) or 4-dword (mode 3, with `extra`) user-data pointer.
void sub_0b31740(Unk_GfxContext* pCtx, uint32_t stage, void* const* ppBuf, uint32_t nBuf,
                 void* const* ppTexArg, uint32_t nTex, const void* pConst, uint32_t nConst,
                 void* extra, uint32_t mode)
{
    Ndgi_BindRes* const* ppTex = (Ndgi_BindRes* const*)ppTexArg;
    Unk_AllocContext ctx = {0x32};
    uint8_t* mem = (uint8_t*)sub_0c812c0(nTex * 32 + nBuf * 8 + nConst * 16, &ctx, 0x10);
    uint8_t* p = mem;
    const uint8_t* src = (const uint8_t*)pConst;
    for (uint32_t i = nConst; i != 0; --i, p += 0x10, src += 0x10)
        memcpy(p, src, 0x10);
    for (uint32_t i = nBuf; i != 0; --i, p += 8, ++ppBuf)
        *(uint64_t*)p = BufferAddress(*ppBuf);
    for (; nTex != 0; --nTex, ++ppTex) {
        sub_0b43d00((void* const*)ppTex, View(pCtx)->field_e8c0);
        const Ndgi_BindRes* r = *ppTex;
        const uint32_t kind = r->m_00 & 3;
        const void* desc;
        if (kind == 1) {
            desc = r->m_08;
        } else if (kind == 3 || kind == 2) {
            if (r->m_08) {
                memcpy(p, r->m_08, 0x20);
                sub_0e08d30(p, 0x10);
                p += 0x20;
                continue;
            }
            desc = NULL;
        } else {
            desc = NULL;
        }
        // Original code: for kind 0, and kinds 2/3 without a descriptor, the 16 bytes are read from
        // address 0 [V 0xb318a4]; kept as is.
        memcpy(p, desc, 0x10);
        sub_0dde5d0(p, 0x10);
        p += 0x10;
    }
    void* udata[2];
    if (mode == 1) {
        udata[0] = mem;
        sub_0dd3670(Gnmx1824(pCtx), stage, udata, 2);
    } else if (mode == 3) {
        udata[0] = mem;
        udata[1] = extra;
        sub_0dd3670(Gnmx1824(pCtx), stage, udata, 4);
    }
}

// @func 0x00b31930
void sub_0b31930(Unk_GfxContext* pCtx, void* const* ppBuf, uint32_t nBuf, void* const* ppTex,
                 uint32_t nTex, void* const* pConst, uint32_t nConst, void* extra, uint32_t mode)
{
    sub_0b31740(pCtx, 2, ppBuf, nBuf, ppTex, nTex, pConst, nConst, extra, mode);
}

// @func 0x00b31980
void sub_0b31980(Unk_GfxContext* pCtx, void* const* ppBuf, uint32_t nBuf, void* const* ppTex,
                 uint32_t nTex, void* extra, uint32_t mode)
{
    sub_0b31740(pCtx, 1, ppBuf, nBuf, ppTex, nTex, NULL, 0, extra, mode);
}

// @func 0x00b319d0
void sub_0b319d0(Unk_GfxContext* pCtx, void* const* ppBuf, uint32_t nBuf, void* const* ppTex,
                 uint32_t nTex, void* extra, uint32_t mode)
{
    sub_0b31740(pCtx, 3, ppBuf, nBuf, ppTex, nTex, NULL, 0, extra, mode);
}

// @func 0x00b31a20
void sub_0b31a20(Unk_GfxContext* pCtx, void* const* ppBuf, uint32_t nBuf, void* const* ppTex,
                 uint32_t nTex, void* extra, uint32_t mode)
{
    sub_0b31740(pCtx, 0, ppBuf, nBuf, ppTex, nTex, NULL, 0, extra, mode);
}

// @func 0x00b32a50
void sub_0b32a50(Unk_GfxContext* pCtx, void* p)
{
    sub_0dfc780(Gnmx(pCtx), 2, p);
    sub_0dfc2f0(Gnmx(pCtx), 1, 0);
}

// @func 0x00b32a80
void sub_0b32a80(Unk_GfxContext* pCtx, void* p)
{
    sub_0dfc780(Gnmx(pCtx), 1, p);
    sub_0dfc2f0(Gnmx(pCtx), 0, 0);
}

// @func 0x00b32b00
void sub_0b32b00(Unk_GfxContext* pCtx, bool enable)
{
    sub_0dfd270(Gnmx(pCtx), 0, 0);
    Ndgi_RegSlot reg;
    sub_0df66a0(&reg.m_reg);
    sub_0df66b0(&reg.m_reg, enable);
    sub_0dfd210(Gnmx(pCtx), reg.m_reg);
}

// @func 0x00b32c90
void sub_0b32c90(Unk_GfxContext* pCtx, uint32_t a)
{
    sub_0dfc5a0(Gnmx(pCtx), 1, 1);
    sub_0dfb320(Gnmx(pCtx), 0x20, 0, a == 0 ? 0xe0 : 0x20, 0x40, 0, 0);
    sub_0dfc2d0(Gnmx(pCtx), 0xfffe);
}

// @func 0x00b32cf0
void sub_0b32cf0(Unk_GfxContext* pCtx)
{
    sub_0dfc5a0(Gnmx(pCtx), 0, 1);
    sub_0dfb320(Gnmx(pCtx), 0x40, 0, 0, 0x40, 0, 0);
    sub_0dfc2d0(Gnmx(pCtx), 0);
}

// @func 0x00b32d60
// End-of-pipe write of `value` to `pLabel` (when given).
void sub_0b32d60(Unk_GfxContext* pCtx, void* pLabel, uint64_t value)
{
    if (pLabel)
        sub_0dfc9a0(Gnmx(pCtx), 4, 0, pLabel, 2, value, 0, 0);
}

// @func 0x00b32da0
void sub_0b32da0(Unk_GfxContext* pCtx, void* pLabel, uint64_t value)
{
    if (pLabel)
        sub_0dfca30(Gnmx(pCtx), 4, 0, pLabel, 2, value, 0, 0);
}

// Bind loop shared by 0xb2fa20, 0xb2fdf0, 0xb32230 and 0xb322f0 (inlined in each).
static inline void BindResources(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count,
                                 Ndgi_BindRes* const* pp)
{
    for (; count != 0; --count, ++pp, ++slot) {
        const Ndgi_BindRes* p = *pp;
        if (p) {
            const uint32_t kind = p->m_00 & 3;
            if (kind == 1) {
                sub_0dd2c70(Gnmx1824(pCtx), stage, slot, p->m_08);
            } else {
                void* payload = NULL;
                if (kind == 2)
                    payload = p->m_08;
                else if (kind == 3)
                    payload = p->m_08;
                sub_0dd2720(Gnmx1824(pCtx), stage, slot, payload);
            }
        } else {
            sub_0dd2c70(Gnmx1824(pCtx), stage, slot, NULL);
            sub_0dd2720(Gnmx1824(pCtx), stage, slot, NULL);
        }
    }
}

// @func 0x00b2fbd0
// Wait for the GPU (end-of-pipe label when `eop`, else a 64-bit label written by sub_0dfcf40),
// then rebind the global-resource-table entries of `count` resources from `slot` on.
void sub_0b2fbd0(Unk_GfxContext* pCtx, uint32_t eop, uint32_t slot, uint32_t count, void* const* ppRes)
{
    Ndgi_BindRes* const* pp = (Ndgi_BindRes* const*)ppRes;
    void* label = sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    if (eop) {
        *(uint32_t*)label = 0;
        sub_0dfc9a0(Gnmx(pCtx), 4, 0, label, 1, 1, 0, 0);
        sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
        sub_0df9f70(Gnmx(pCtx), 1, 0xcc);
    } else {
        *(uint64_t*)label = 0;
        sub_0dfcf40(Gnmx(pCtx), 0x2f, label, 1);
        sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
    }
    for (; count != 0; ++pp, ++slot, --count) {
        const Ndgi_BindRes* p = *pp;
        if (p && p->m_04 >= 0)
            sub_0ddc250(Gnmx(pCtx), sub_0b3aa50(p->m_04), 0x400, slot, 1);
    }
}

// @func 0x00b2fdf0
// Set render targets, then bind `count` pixel-shader resources from `slot` (p6: resources, p7: their
// global-resource-table indices).
void sub_0b2fdf0(Unk_GfxContext* pCtx, uint32_t count, void* const* ppSurfaces, void* const* ppDepth,
                 uint32_t slot, uint32_t nRes, void* p6, void* p7)
{
    sub_0b2f840(pCtx, count, ppSurfaces, ppDepth, -1);
    BindResources(pCtx, 1, slot, nRes, (Ndgi_BindRes* const*)p6);
    sub_0b2fae0(pCtx, 1, slot, nRes, (Ndgi_BindRes* const*)p6, (const int32_t*)p7);
}

// @func 0x00b32230
void sub_0b32230(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppUavs)
{
    BindResources(pCtx, 0, slot, count, (Ndgi_BindRes* const*)ppUavs);
}

// @func 0x00b322f0
void sub_0b322f0(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppUavs,
                 const void* pCounts)
{
    Ndgi_BindRes* const* pp = (Ndgi_BindRes* const*)ppUavs;
    BindResources(pCtx, 0, slot, count, pp);
    sub_0b2fae0(pCtx, 0, slot, count, pp, (const int32_t*)pCounts);
}

// @func 0x00b32740
// SetGsShader (assert text; name not recorded). Geometry shaders are not supported: any non-NULL shader asserts.  The file argument of this
// assert is the empty string [V 0xb32791].
void sub_0b32740(Unk_GfxContext* pCtx, void* pShader)
{
    (void)pCtx;
    if (pShader)
        RECON_ASSERTF(false, "false", s_file, "SetGsShader", 0x75b, "GS shader types are not supported yet!\n");
}

// @func 0x00b32e20
// Draw tail: issue sub_0dfacd0 with the user-data layout of the bound shader for the current
// shader-stage configuration (+0x30c).  The shader record holds two 4-bit counts in one byte (+0x19 or
// +0x27) [V 0xb32e8c].
void sub_0b32e20(Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    sub_0dd7460(Gnmx1824(pCtx));
    // Q14: case order chosen for the compare order [V 0xb32e69].
    switch (v->field_030c) {
    case 0: {
        const uint8_t packed = *(const uint8_t*)(v->field_e6e8 + 0x27);
        const uint8_t hi = packed >> 4, lo = packed & 0xf;
        sub_0dfacd0(Gnmx(pCtx), a, 2, lo, hi, b);
        break;
    }
    case 0xb0: {
        const uint8_t packed = *(const uint8_t*)(v->field_e710 + 0x19);
        const uint8_t hi = packed >> 4, lo = packed & 0xf;
        sub_0dfacd0(Gnmx(pCtx), a, 4, lo, hi, b);
        break;
    }
    case 0x1ad: case 0x145: case 0xad: case 0x45: {
        const uint8_t packed = *(const uint8_t*)(v->field_e700 + 0x19);
        const uint8_t hi = packed >> 4, lo = packed & 0xf;
        sub_0dfacd0(Gnmx(pCtx), a, 6, lo, hi, b);
        break;
    }
    }
    sub_0dd7780(Gnmx1824(pCtx));
}

// @func 0x00b2f150
// Initialise the ndgi part of a device context after the Gnmx part (sub_0dd9a50).
void sub_0b2f150(Unk_GfxContext* pCtx, void* p)
{
    sub_0dd9a50(Gnmx(pCtx));   // p stays in rsi only because it is this function's own argument [V 0xb2f157]
    Unk_NdgiDeviceContext* v = View(pCtx);
    v->field_e88c = 0;
    v->field_e88d = 0;
    v->field_e888 = 0;
    v->field_e889 = 0;
    v->field_e88a = 0;
    v->m_closed = 0;
    v->field_e890 = p;
    v->field_e898 = 0;
    v->field_e8c0 = (void*)~(uintptr_t)0;
    v->field_e8c8 = 0xffffffff;
}

// Vertex-input element as the stream binders read it (INFERRED file-local view, 0x28 bytes [V 0xb2f454]).
struct Ndgi_VertexElement
{
    uint8_t  pad_00[0xc];
    uint32_t m_0c;       // +0x0c user-data slot
    uint32_t m_10;       // +0x10 ndgi format
    uint32_t m_14;       // +0x14 stream index
    uint32_t m_18;       // +0x18 byte offset in the stream
    uint8_t  pad_1c[0xc];
};
struct Ndgi_VertexLayout   // INFERRED file-local view
{
    uint32_t m_numInputElements;         // +0x00 [N assert in PrepareVertexStreams]
    uint8_t  pad_04[4];
    Ndgi_VertexElement* m_elements;      // +0x08
};

// @func 0x00b2f2d0
// Build the V# of one vertex element.  The element count is the stream size past the offset, or
// stride * `count` when `count` is not -1; it is divided by the stride when there is one.
void sub_0b2f2d0(void* pVSharp, void* pDesc16, const Ndgi_VertexElement* e, void* const* ppBuf,
                 const uint32_t* pStrides, const uint32_t* pOffsets, uint32_t count)
{
    const Unk_NdgiBufferDesc* d = sub_0b43550(&ppBuf[e->m_14]);
    if (pDesc16)
        memcpy(pDesc16, d, 0x10);
    const uint32_t idx = e->m_14;
    const uint32_t stride = pStrides[idx];
    uint64_t addr = BufferAddress(ppBuf[idx]);
    const uint32_t off = pOffsets ? pOffsets[idx] : 0;
    uint32_t size = *(const uint32_t*)d - off;
    if (count != 0xffffffff)
        size = stride * count;
    addr += e->m_18 + off;
    const uint32_t fmt = GetFormat(e->m_10);
    if (stride)
        sub_0dde540(pVSharp, addr, fmt, stride, size / stride);
    else
        sub_0dde540(pVSharp, addr, fmt, 0, size);
}

// @func 0x00b2f3d0
// Bind the V# of every element of a vertex layout to the vertex-shader user data.  Arguments 3, 4
// and 7 are not read [abi].
void sub_0b2f3d0(Unk_GfxContext* pCtx, const Ndgi_VertexLayout* pLayout, void*, void*, void* const* ppBuf,
                 const uint32_t* pStrides, void*, const uint32_t* pOffsets, uint32_t count)
{
    if (!pLayout || pLayout->m_numInputElements == 0)
        return;
    for (uint64_t i = 0; i < pLayout->m_numInputElements; ++i) {
        Unk_VSharp vsharp;
        const Ndgi_VertexElement* e = &pLayout->m_elements[i];
        sub_0b2f2d0(&vsharp, NULL, e, ppBuf, pStrides, pOffsets, count);
        sub_0dd2ea0(Gnmx1824(pCtx), 2, e->m_0c, 1, &vsharp);
    }
}

// @func 0x00b32950
void BeginQuery(Unk_GfxContext* pCtx, void* hQuery)
{
    RECON_ASSERT(hQuery, "hQuery.Get()", s_file, "BeginQuery", 0x789);
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, hQuery, 4, 0, 0, 0);
}

// @func 0x00b329d0
void EndQuery(Unk_GfxContext* pCtx, void* hQuery)
{
    RECON_ASSERT(hQuery, "hQuery.Get()", s_file, "EndQuery", 0x792);
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, hQuery, 4, 0, 0, 0);
}

// Thunks into the Gnmx graphics context (one jmp each); parameter types from the callee's register
// use [abi] or from callers.

// @func 0x00b301b0
void sub_0b301b0(Unk_GfxContext* pCtx, uint16_t a, uint32_t b, uint16_t c, uint32_t d)
{
    sub_0dfc0c0(Gnmx(pCtx), a, b, c, d);
}

// @func 0x00b32ad0
// Debug marker push (callers pass a name, e.g. hud-draw-queue.cpp).
void sub_0b32ad0(Unk_GfxContext* pCtx, const char* name)
{
    sub_0dfcd70(Gnmx(pCtx), name);
}

// @func 0x00b32ae0
// Debug marker pop.
void sub_0b32ae0(Unk_GfxContext* pCtx)
{
    sub_0dfce20(Gnmx(pCtx));
}

// @func 0x00b32af0
void sub_0b32af0(Unk_GfxContext* pCtx, void* p)
{
    sub_0dfc660(Gnmx(pCtx), p);
}

// @func 0x00b32b50
void sub_0b32b50(Unk_GfxContext* pCtx, uint32_t a)
{
    sub_0dfd230(Gnmx(pCtx), a);
}

// @func 0x00b32de0
void sub_0b32de0(Unk_GfxContext* pCtx)
{
    sub_0dda0a0(Gnmx(pCtx));
}

// The compute shader held by one of the six slots g_19b39b0.. (setters / getters 0xb2e6b0..0xb2e760):
// the slot's value points at a pointer to an object whose +8 is the shader [V 0xb2e7b6].
static inline uint8_t* SlotShader(void* slotValue)
{
    uint8_t* obj = *(uint8_t**)slotValue;
    return *(uint8_t**)(obj + 8);
}

// Bind a compute shader: reload its resource table into +0x2590 unless it is the current one
// (+0xe6f8), then hand both to the Gnmx compute setter.  Inlined in every compute helper.
static inline void BindComputeShader(Unk_GfxContext* pCtx, uint8_t* shader)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (shader && v->field_e6f8 != shader)
        sub_0dd61e0(v->field_2590, shader + 0x28, shader[3]);
    sub_0dd4910(Gnmx1824(pCtx), shader, v->field_2590);
}

// @func 0x00b2e910
// Copy `count` dwords from `src` to `dst` with `shader`, in `groups` thread groups.
void sub_0b2e910(Unk_GfxContext* pCtx, uint8_t* shader, uint64_t dst, uint64_t src, uint32_t count,
                 uint32_t groups)
{
    BindComputeShader(pCtx, shader);
    uint8_t udata[32];
    uint8_t t[16];
    sub_0dde680(t, src, 0x4404, count);
    sub_0dde5d0(t, 0x10);
    memcpy(udata, t, 16);
    sub_0dde680(t, dst, 0x4404, count);
    sub_0dde5d0(t, 0x6d);
    memcpy(udata + 16, t, 16);
    sub_0dd3670(Gnmx1824(pCtx), 0, udata, 8);
    sub_0dd7790(Gnmx1824(pCtx));
    sub_0dfb0f0(Gnmx(pCtx), groups, 1, 1, View(pCtx)->field_e855);
    sub_0dd7870(Gnmx1824(pCtx));
}

// @func 0x00b2e770
// GPU copy of `dwords` dwords: whole 64-dword blocks with the slot-0 shader, the rest with the
// slot-1 shader one dword per group; with `wait`, each part ends with a label the GPU waits on.
void sub_0b2e770(Unk_GfxContext* pCtx, uint64_t dst, uint64_t src, uint32_t dwords, bool wait)
{
    const uint32_t blocks = dwords >> 6;
    const uint32_t whole = blocks << 6;
    uint32_t* label1 = NULL;
    if (blocks) {
        sub_0b2e910(pCtx, SlotShader(g_19b39b0), dst, src, whole, blocks);
        if (wait) {
            label1 = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
            label1[0] = 0;
            sub_0dfcf40(Gnmx(pCtx), 0x2f, label1, 1);
        }
    }
    uint32_t* label2 = NULL;
    if (whole != dwords) {
        const uint32_t rest = dwords - whole;
        sub_0b2e910(pCtx, SlotShader(g_19b39b8), dst + whole * 4ull, src + whole * 4ull, rest, rest);
        if (wait) {
            label2 = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
            label2[0] = 0;
            sub_0dfcf40(Gnmx(pCtx), 0x2f, label2, 1);
        }
    }
    if (!label1 && !label2)
        return;
    if (label1)
        sub_0dfcaf0(Gnmx(pCtx), label1, 0xffffffff, 3, 1);
    if (label2)
        sub_0dfcaf0(Gnmx(pCtx), label2, 0xffffffff, 3, 1);
}

// @func 0x00b2ea40
// Copy `rows` rows of `width` elements from `src` into a texture (an RW buffer of kind 2) with the
// slot-5 shader in 8x8 groups; waits for completion unless `noWait`.  The assert names the original
// function MemCpyToTextureCompute (name not recorded).
void sub_0b2ea40(Unk_GfxContext* pCtx, void* pTex, void* src, uint32_t width, uint32_t rows, uint8_t noWait)
{
    uint32_t* label = NULL;
    if (!noWait) {
        label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
        label[0] = 0;
    }
    BindComputeShader(pCtx, SlotShader(g_19b39d8));
    uint8_t* cb = (uint8_t*)sub_0dfbcb0(Gnmx(pCtx), 0x34, 2);
    *(uint32_t*)(cb + 0x30) = width;
    uint8_t t[16];
    sub_0dde680(t, (uint64_t)src, 0xfac70e, rows * width);
    sub_0dde5d0(t, 0x10);
    memcpy(cb, t, 16);
    const Ndgi_BindRes* r = (const Ndgi_BindRes*)pTex;
    if ((r->m_00 & 3) == 2)
        memcpy(cb + 0x10, r->m_08, 0x20);
    else
        RECON_ASSERTF(false, NULL, s_file, "MemCpyToTextureCompute", 0x163, "Unsupported RwBuffer type!");
    void* udata[1] = { cb };
    sub_0dd3670(Gnmx1824(pCtx), 0, udata, 2);
    sub_0dd7790(Gnmx1824(pCtx));
    sub_0dfb0f0(Gnmx(pCtx), width >> 3, rows >> 3, 1, View(pCtx)->field_e855);
    sub_0dd7870(Gnmx1824(pCtx));
    if (label) {
        label[0] = 0;
        sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label, 1, 1, 0, 2);
        sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
    }
}

// @func 0x00b2ecd0
// Fill `numElements` 8-byte elements at `addr` with the 8-byte pattern using the slot-2 shader,
// then wait for the GPU.
void MemSetCompute(Unk_GfxContext* pCtx, uint64_t addr, const void* pPattern, uint32_t numElements)
{
    struct { uint8_t m_buffer[16]; uint32_t m_value[2]; uint8_t pad[8]; } udata;   // 8 dwords
    udata.m_value[0] = ((const uint32_t*)pPattern)[0];
    udata.m_value[1] = ((const uint32_t*)pPattern)[1];
    BindComputeShader(pCtx, SlotShader(g_19b39c0));
    uint8_t t[16];
    sub_0dde680(t, addr, 0x2c40b, numElements);
    sub_0dde5d0(t, 0x6e);
    memcpy(udata.m_buffer, t, 16);
    sub_0dd3670(Gnmx1824(pCtx), 0, &udata, 8);
    uint32_t* label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    label[0] = 0;
    RECON_ASSERT((numElements & 0x3f) == 0, "(numElements & 0x3f) == 0", s_file, "MemSetCompute", 0x192);
    sub_0dd7790(Gnmx1824(pCtx));
    sub_0dfb0f0(Gnmx(pCtx), numElements >> 6, 1, 1, View(pCtx)->field_e855);
    sub_0dd7870(Gnmx1824(pCtx));
    sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label, 1, 1, 0, 2);
    sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
}

// @func 0x00b2ee70
// Fill `count` 16-byte elements at `pDst` with the 16-byte pattern: whole 64-element blocks with the
// slot-3 shader, the rest with the slot-4 shader one element per group; then wait for both parts.
void sub_0b2ee70(Unk_GfxContext* pCtx, void* pDst, void* pPattern, uint32_t count)
{
    struct { uint8_t m_buffer[16]; uint8_t m_pattern[16]; } udata;   // 8 dwords
    memcpy(udata.m_pattern, pPattern, 16);
    const uint32_t blocks = count >> 6;
    const uint32_t whole = blocks << 6;
    uint32_t* label1 = NULL;
    uint8_t t[16];
    if (blocks) {
        BindComputeShader(pCtx, SlotShader(g_19b39c8));
        sub_0dde680(t, (uint64_t)pDst, 0xfac40e, whole);
        sub_0dde5d0(t, 0x6d);
        memcpy(udata.m_buffer, t, 16);
        sub_0dd3670(Gnmx1824(pCtx), 0, &udata, 8);
        sub_0dd7790(Gnmx1824(pCtx));
        sub_0dfb0f0(Gnmx(pCtx), blocks, 1, 1, View(pCtx)->field_e855);
        sub_0dd7870(Gnmx1824(pCtx));
        label1 = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
        label1[0] = 0;
        sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label1, 1, 1, 0, 2);
    }
    uint32_t* label2 = NULL;
    if (whole != count) {
        const uint32_t rest = count - whole;
        BindComputeShader(pCtx, SlotShader(g_19b39d0));
        sub_0dde680(t, (uint64_t)pDst + (uint64_t)whole * 16, 0xfac40e, rest);
        sub_0dde5d0(t, 0x6d);
        memcpy(udata.m_buffer, t, 16);
        sub_0dd3670(Gnmx1824(pCtx), 0, &udata, 8);
        sub_0dd7790(Gnmx1824(pCtx));
        sub_0dfb0f0(Gnmx(pCtx), rest, 1, 1, View(pCtx)->field_e855);
        sub_0dd7870(Gnmx1824(pCtx));
        label2 = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
        label2[0] = 0;
        sub_0dfc9a0(Gnmx(pCtx), 0x28, 0, label2, 1, 1, 0, 2);
    }
    if (!label1 && !label2)
        return;
    if (label1)
        sub_0dfcaf0(Gnmx(pCtx), label1, 0xffffffff, 3, 1);
    if (label2)
        sub_0dfcaf0(Gnmx(pCtx), label2, 0xffffffff, 3, 1);
}

// Buffer-creation request handed to AddBuffer (0xb36a20) (INFERRED file-local view, built on the stack of
// 0xb2f1b0).  Each iteration clears bit 63 of +0x18 and +0x20 before sub_0b2f2d0 overwrites +0x10..+0x1f
// [V 0xb2f259], which is what a bitfield member's default initialisation compiles to.
struct Ndgi_StreamDesc
{
    uint64_t m_00 : 64;   // one 16-byte bitfield unit: clearing the top bit rewrites both words [V 0xb2f25c]
    uint64_t m_08 : 63;
    uint64_t m_top : 1;
};
struct Ndgi_StreamRequest
{
    uint8_t     m_vsharp[16];      // +0x00
    Ndgi_StreamDesc m_10;          // +0x10 buffer descriptor copied by sub_0b2f2d0
    uint32_t    m_20;              // +0x20 0x44 when submitted
    uint8_t     pad_24[4];
    const char* m_name;            // +0x28
};

// @func 0x00b2f1b0
// Build one buffer per vertex-layout element ("prepared-vertex-stream") and store it at
// ppOut[element slot].  Arguments 3 and 6 are not read [abi].
void PrepareVertexStreams(void** ppOut, const void* hLayoutArg, void*, void* const* ppBuf,
                          const uint32_t* pStrides, void*, const uint32_t* pOffsets, uint32_t count)
{
    const Ndgi_VertexLayout* hLayout = (const Ndgi_VertexLayout*)hLayoutArg;
    if (!hLayout)
        return;
    RECON_ASSERT(hLayout->m_numInputElements < 16, "hLayout.Get()->m_numInputElements < 16", s_file,
                 "PrepareVertexStreams", 0x223);
    if (hLayout->m_numInputElements == 0)
        return;
    Ndgi_StreamRequest req;
    for (uint64_t i = 0; i < hLayout->m_numInputElements; ++i) {
        const Ndgi_VertexElement* e = &hLayout->m_elements[i];
        req.m_10.m_top = 0;
        req.m_20 = 0;
        sub_0b2f2d0(req.m_vsharp, &req.m_10, e, ppBuf, pStrides, pOffsets, count);
        req.m_20 = 0x44;
        req.m_name = "prepared-vertex-stream";
        const uint32_t slot = e->m_0c;
        ppOut[slot] = AddBuffer((Unk_NdgiDevicePools*)&g_1961d20, (const Unk_NdgiBufferObj*)&req, 0);
    }
}

// @func 0x00b2f490
// Bind the V# of every element of a vertex layout from one buffer (the single-stream form of
// 0xb2f3d0 / 0xb2f2d0, inlined).  Argument 6 is not read [abi].
void sub_0b2f490(Unk_GfxContext* pCtx, void* pLayout, uint32_t, void* pBuffer, uint32_t stride,
                 uint32_t, uint32_t offset, uint32_t count)
{
    const Ndgi_VertexLayout* layout = (const Ndgi_VertexLayout*)pLayout;
    if (!layout || layout->m_numInputElements == 0)
        return;
    for (uint64_t i = 0; i < layout->m_numInputElements; ++i) {
        const Ndgi_VertexElement* e = &layout->m_elements[i];
        // Original code: the descriptor comes from (&pBuffer)[stream index], which is only pBuffer
        // itself for stream 0 [V 0xb2f4f9]; the address always comes from pBuffer.  Kept as is.
        void* const* ph = &(&pBuffer)[e->m_14];
        const Unk_NdgiBufferDesc* d = sub_0b43550(ph);
        uint32_t size = *(const uint32_t*)d - offset;
        if (count != 0xffffffff)
            size = stride * count;
        const uint64_t addr = BufferAddress(pBuffer) + (uint32_t)(e->m_18 + offset);
        const uint32_t fmt = GetFormat(e->m_10);
        uint8_t vsharp[16];
        if (stride)
            sub_0dde540(vsharp, addr, fmt, stride, size / stride);
        else
            sub_0dde540(vsharp, addr, fmt, 0, size);
        sub_0dd2ea0(Gnmx1824(pCtx), 2, e->m_0c, 1, vsharp);
    }
}

// The slice fields of a CB_COLOR_VIEW / DB_DEPTH_VIEW word: start (bits 0..10) and last (13..23).
static inline uint32_t SliceBits(int32_t slice)
{
    return ((uint32_t)slice & 0x7ff) | (((uint32_t)slice << 13) & 0xffe000);
}

// @func 0x00b2f840
// Set `count` render targets (slots up to 8 cleared) and the depth target.  A single colour target
// without depth and with `slice` != -1 is copied into command memory with its slice view patched.
// The depth target is always copied, its slice bits cleared or set to `slice`.
void sub_0b2f840(Unk_GfxContext* pCtx, uint32_t count, void* const* ppSurfaces, void* const* ppDepth,
                 int32_t slice)
{
    // Q14: the negated test keeps the three conditions as separate branches [V 0xb2f860].
    if (count != 1 || ppDepth || slice == -1) {
        uint32_t i = 0;
        for (; i < count; ++i) {
            void* const* h = (void* const*)ppSurfaces[i];
            sub_0dcfc40(Gnmx(pCtx), i, h ? *h : NULL);
        }
        for (; i < 8; ++i)
            sub_0dcfc40(Gnmx(pCtx), i, NULL);
    } else {
        uint8_t* rt = (uint8_t*)sub_0dfbcb0(Gnmx(pCtx), 0x40, 4);
        memcpy(rt, *(void* const*)ppSurfaces[0], 0x40);
        uint32_t* view = (uint32_t*)(rt + 0xc);
        *view = (*view & 0xff001800) | SliceBits(slice);
        sub_0dcfc40(Gnmx(pCtx), 0, rt);
        for (uint32_t i = 1; i < 8; ++i)
            sub_0dcfc40(Gnmx(pCtx), i, NULL);
    }
    if (!ppDepth) {
        sub_0dfa210(Gnmx(pCtx), NULL);
        return;
    }
    uint8_t* ds = (uint8_t*)sub_0dfbcb0(Gnmx(pCtx), 0x34, 4);
    memcpy(ds, *ppDepth, 0x34);
    uint32_t view = *(uint32_t*)(ds + 0x20) & 0xff001800;
    if (slice != -1)
        view |= SliceBits(slice);
    *(uint32_t*)(ds + 0x20) = view;
    sub_0dfa210(Gnmx(pCtx), ds);
}

// @func 0x00b30060
// Viewport: scale (w/2, -h/2, 1) and offset (x + w/2, y + h/2, 0), kept at +0xe8a8 / +0xe8b4, then
// the screen, window and generic scissor rectangles from the truncated corners.
void sub_0b30060(Unk_GfxContext* pCtx, float x, float y, float w, float h, float zMin, float zMax)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    const float sx = w * 0.5f;
    const float sy = h * -0.5f;
    const float ox = sx + x;
    const float oy = h * 0.5f + y;
    float scale[3] = { sx, sy, 1.0f };
    float offset[3] = { ox, oy, 0.0f };
    v->field_e8a8[0] = sx;
    v->field_e8b4[0] = ox;
    v->field_e8a8[1] = sy;
    v->field_e8b4[1] = oy;
    v->field_e8a8[2] = 1.0f;
    v->field_e8b4[2] = 0.0f;
    sub_0dfbff0(Gnmx(pCtx), 0, zMin, zMax, scale, offset);
    const float right = x + w;
    const float bottom = y + h;
    sub_0dfc0c0(Gnmx(pCtx), (uint16_t)x, (uint32_t)(int32_t)y, (uint16_t)right,
                (uint32_t)(int32_t)bottom);
    const uint32_t l = (uint32_t)(int64_t)x;
    const uint32_t t = (uint32_t)(int64_t)y;
    const uint32_t r = (uint32_t)(int64_t)right;
    const uint32_t b = (uint32_t)(int64_t)bottom;
    sub_0dfc0f0(Gnmx(pCtx), l, t, r, b, 0);
    sub_0dfc150(Gnmx(pCtx), l, t, r, b, 0);
}

static inline uint32_t DepthPitchBytes(const uint32_t* t);   // defined below

// @func 0x00b312a0
// Wait for the GPU, reset the depth-render control, then flush the depth target's memory range.
// The second argument is read as a pointer to the depth-target handle.
void sub_0b312a0(Unk_GfxContext* pCtx, void* const* ppDepth)
{
    uint32_t* label = (uint32_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    label[0] = 0;
    sub_0dfc9a0(Gnmx(pCtx), 4, 0, label, 1, 1, 0, 0);
    sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
    sub_0df9f70(Gnmx(pCtx), 1, 0xcc);
    Ndgi_RegSlot reg;
    sub_0df5330(&reg.m_reg);
    sub_0dfc270(Gnmx(pCtx), reg.m_reg);
    const uint32_t addr = sub_0de11a0(*ppDepth);
    const uint32_t* t = (const uint32_t*)*ppDepth;
    const uint32_t pitch = DepthPitchBytes(t);
    const uint32_t* t2 = (const uint32_t*)*ppDepth;
    const uint32_t size = ((((t2[8] >> 13) & 0x7ff) + 1) * pitch) >> 8;
    sub_0dfbb60(Gnmx(pCtx), addr, size, 0x4000, 0x38, 0x4000000, 1);
}

// @func 0x00b32090
// Per-stage resource binder through the other two Gnmx setters (sub_0dd0ba0 for 32-byte texture
// descriptors, sub_0dd1160 for 16-byte buffer descriptors).
void sub_0b32090(Unk_GfxContext* pCtx, uint32_t stage, uint32_t slot, uint32_t count, void* const* ppRes)
{
    Ndgi_BindRes* const* pp = (Ndgi_BindRes* const*)ppRes;
    for (; count != 0; --count, ++slot, ++pp) {
        const Ndgi_BindRes* p = *pp;
        if (!p) {
            sub_0dd0ba0(Gnmx1824(pCtx), stage, slot, NULL);
            sub_0dd1160(Gnmx1824(pCtx), stage, slot, NULL);
            continue;
        }
        const uint32_t kind = p->m_00 & 3;
        const void* src = NULL;
        const void* pTexture = NULL;
        if (kind == 1)
            src = p->m_08;
        else if (kind == 3 || kind == 2)
            pTexture = p->m_08;
        if (pTexture) {
            uint8_t t[32];
            memcpy(t, pTexture, 32);
            sub_0e08d30(t, 0x10);
            sub_0dd0ba0(Gnmx1824(pCtx), stage, slot, t);
            continue;
        }
        // Original code: for kind 0, and kinds 2/3 without a descriptor, 16 bytes are read from
        // address 0 [V 0xb32165]; kept as is.
        uint8_t t[16];
        memcpy(t, src, 16);
        sub_0dde5d0(t, 0x10);
        sub_0dd1160(Gnmx1824(pCtx), stage, slot, t);
    }
}

// Shader-setter tail shared by 0xb32430 / 0xb325c0 (inlined in both): when the settings flag
// g_181a770[+0xd7] is set and this has not happened yet in the frame (+0xe88d), a shader with a
// non-zero u16 at +6 makes the context load the three TU 1313 objects and two control registers.
static inline void ShaderExtraSetup(Unk_GfxContext* pCtx, const uint8_t* s)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (!g_181a770[0xd7] || v->field_e88d || *(const uint16_t*)(s + 6) == 0)
        return;
    sub_0dd5fb0(Gnmx1824(pCtx), sub_0b3a700());
    sub_0dd5fc0(Gnmx1824(pCtx), 0, sub_0b3a7e0());
    sub_0df9df0(Gnmx(pCtx), 0x120, 0x500);
    sub_0dd5fc0(Gnmx1824(pCtx), 1, sub_0b3a7f0());
    sub_0df9e20(Gnmx(pCtx), 0x120, 0xd);
    v->field_e88d = 1;
}

// With g_181a770[+0xd5] set, the shader's code range is registered with sub_0dfa530 first.
static inline void ShaderCodeRange(Unk_GfxContext* pCtx, const uint8_t* s)
{
    const uint32_t* w = (const uint32_t*)s;
    const uint64_t addr = ((uint64_t)w[3] << 40) | ((uint64_t)w[2] << 8);
    sub_0dfa530(Gnmx(pCtx), 0xc, 0x3022c, 3, addr, w[0] & 0x7fffff, 0);
}

// @func 0x00b32430
// Set the vertex shader: pVs points at {shader, +8 fetch shader, +0x10 modifier}.
void sub_0b32430(Unk_GfxContext* pCtx, void* pVs)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (!pVs) {
        sub_0dd4540(Gnmx1824(pCtx), NULL, 0, NULL, v->field_55e0);
        return;
    }
    uint8_t* const* obj = *(uint8_t* const* const*)pVs;
    uint8_t* s = obj[0];
    if (g_181a770[0xd5])
        ShaderCodeRange(pCtx, s);
    obj = *(uint8_t* const* const*)pVs;
    const uint32_t modifier = *(const uint32_t*)((const uint8_t*)obj + 0x10);
    void* fetch = obj[1];
    if (s && v->field_e6e8 != s)
        sub_0dd61e0(v->field_55e0, s + 0x28, s[3]);
    sub_0dd4540(Gnmx1824(pCtx), s, modifier, fetch, v->field_55e0);
    ShaderExtraSetup(pCtx, s);
}

// @func 0x00b325c0
// Set the pixel shader (NULL, or one sub_0b2b040 rejects, unbinds it).
void sub_0b325c0(Unk_GfxContext* pCtx, void* pPs)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (!pPs || sub_0b2b040((void**)pPs)) {
        sub_0dd4700(Gnmx1824(pCtx), NULL, v->field_3db8);
        return;
    }
    uint8_t* s = **(uint8_t* const* const*)pPs;
    if (g_181a770[0xd5])
        ShaderCodeRange(pCtx, s);
    if (s && v->field_e6f0 != s)
        sub_0dd61e0(v->field_3db8, s + 0x3c, s[3]);
    sub_0dd4700(Gnmx1824(pCtx), s, v->field_3db8);
    ShaderExtraSetup(pCtx, s);
}

// @func 0x00b327b0
// Set the compute shader for the graphics context: pCs points at an object whose +8 is the shader.
void sub_0b327b0(Unk_GfxContext* pCtx, void* pShader)
{
    Unk_NdgiDeviceContext* v = View(pCtx);
    if (!pShader) {
        sub_0dd4910(Gnmx1824(pCtx), NULL, v->field_2590);
        return;
    }
    uint8_t* s = *(uint8_t**)(*(uint8_t* const*)pShader + 8);
    if (g_181a770[0xd5])
        ShaderCodeRange(pCtx, s);
    if (s && v->field_e6f8 != s)
        sub_0dd61e0(v->field_2590, s + 0x28, s[3]);
    sub_0dd4910(Gnmx1824(pCtx), s, v->field_2590);
    ShaderExtraSetup(pCtx, s);
}

// File-local: the Gnm sample-locations object of sub_0b32b60.  It sits directly below the saved
// registers at rbp-0x68 [V 0xb32b6f], an 8-aligned slot, so it is an object rather than a 16-aligned
// byte array.  INFERRED: size from the frame; the layout is the SDK's (not reconstructed).
struct Ndgi_SampleLocations
{
    uint8_t m_bytes[0x48];
};

// @func 0x00b32b60
// Program a fixed 4-sample pattern (offsets of +-4, sign flipped by `flip`) for all four pixels,
// sample count 4, and the AA control word.
void sub_0b32b60(Unk_GfxContext* pCtx, uint32_t flip)
{
    const int32_t d = flip == 0 ? -4 : 4;
    Ndgi_SampleLocations locations;
    sub_0df5f20(&locations);
    sub_0df5fb0(&locations, 0, 0, d, 0);
    sub_0df5fb0(&locations, 0, 1, -d, 0);
    sub_0df5fb0(&locations, 1, 0, d, 0);
    sub_0df5fb0(&locations, 1, 1, -d, 0);
    sub_0df5fb0(&locations, 2, 0, -d, 0);
    sub_0df5fb0(&locations, 2, 1, d, 0);
    sub_0df5fb0(&locations, 3, 0, -d, 0);
    sub_0df5fb0(&locations, 3, 1, d, 0);
    sub_0dfc600(Gnmx(pCtx), &locations);
    sub_0dfc5d0(Gnmx(pCtx), 1, 4);
    Ndgi_RegSlot reg;
    sub_0df5b40(&reg.m_reg);
    sub_0df5b60(&reg.m_reg, 1);
    sub_0dfa000(Gnmx(pCtx), reg.m_reg);
}

// Byte size of a depth target's Z surface (pitch from +0x1c, tiling shift from bits 2..3 of +0x00,
// rows from bits 13..23 of +0x20), as the flushes of 0xb30a70 / 0xb312a0 / 0xb314a0 compute it.
static inline uint32_t DepthPitchBytes(const uint32_t* t)
{
    Ndgi_RegSlot fmt;
    fmt.m_reg = sub_0ddf410(t[0] & 3);
    const uint32_t bpp = sub_0ddf5d0(&fmt.m_reg);
    return ((((t[7] << 6) & 0xfffffc0) + 0x40) * bpp) << ((t[0] >> 2) & 3);
}

static inline void FlushDepth(Unk_GfxContext* pCtx, const uint32_t* t)
{
    const uint32_t addr = sub_0de1460(t);
    const uint32_t pitch = DepthPitchBytes(t);
    const uint32_t size = ((((t[8] >> 13) & 0x7ff) + 1) * pitch) >> 8;
    sub_0dfbb60(Gnmx(pCtx), addr, size, 0x4000, 0x38, 0x4000000, 1);
}

// @func 0x00b314a0
// Copy depth target *ppSrc into *ppDst over the smaller of the two heights: flush both, copy the Z
// data, then HTILE (+0x24, when both have one) and stencil (when both have one), and wait.
void sub_0b314a0(Unk_GfxContext* pCtx, void* const* ppA, void* const* ppB)
{
    // Q14: the source handle is read before the destination, as the original loads them [V 0xb314b1].
    const uint32_t* src = (const uint32_t*)*ppB;
    const uint32_t* dst = (const uint32_t*)*ppA;
    const uint32_t hDst = (dst[8] >> 13) & 0x7ff;
    uint32_t rows = (src[8] >> 13) & 0x7ff;
    if (hDst < rows)
        rows = hDst;
    rows += 1;
    FlushDepth(pCtx, src);
    FlushDepth(pCtx, dst);
    sub_0dfbb30(Gnmx(pCtx), 0x2c);
    const uint64_t zDst = (uint64_t)sub_0de1460(dst) << 8;
    const uint64_t zSrc = (uint64_t)sub_0de11a0(src) << 8;
    sub_0b2e770(pCtx, zDst, zSrc, (DepthPitchBytes(dst) * rows) >> 2, true);
    const uint64_t hSrc = src[9];
    if (hSrc != 0) {
        const uint64_t hDstAddr = dst[9];
        if (hDstAddr != 0)
            sub_0b2e770(pCtx, hDstAddr << 8, hSrc << 8, (sub_0de1c30(src) * rows) >> 2, true);
    }
    if (sub_0de1730(src) != 0 && sub_0de1a30(dst) != 0) {
        const uint64_t sDst = (uint64_t)sub_0de1a30(dst) << 8;
        const uint64_t sSrc = (uint64_t)sub_0de1730(src) << 8;
        sub_0b2e770(pCtx, sDst, sSrc, (rows * sub_0de1ca0(src)) >> 2, true);
    }
    uint64_t* label = (uint64_t*)sub_0dfbcb0(Gnmx(pCtx), 8, 3);
    *label = 0;
    sub_0dfcf40(Gnmx(pCtx), 0x2f, label, 1);
    sub_0dfcaf0(Gnmx(pCtx), label, 0xffffffff, 3, 1);
}

// float bits -> half-float bits as ClearRenderSurface computes them inline: the exponent is
// rebiased in 16 bits; negative results flush to 0 (sign kept), above 31 saturate to 0x7c00 [V 0xb30ccf].
static inline uint32_t ClearHalfBits(uint32_t x)
{
    const uint16_t e = (uint16_t)(((x >> 23) & 0xff) + 0xff90);
    uint32_t expBits;
    if ((int16_t)e < 0)
        expBits = 0;
    else if ((int16_t)e > 31)
        expBits = 0x7c00;
    else
        expBits = (uint32_t)(e & 0x3f) << 10;
    return ((x >> 13) & 0x3ff) | expBits | ((x >> 16) & 0x8000);
}

static const uint32_t s_fastClearPattern[2] = { 0, 0 };   // 0x117764c

// @func 0x00b30ba0
// Clear a colour surface to pColor (4 floats).  Fast clear fills the CMASK with zeros and stores the
// packed colour in the target (+0x2c / +0x30); otherwise the colour memory is filled with it.  The
// last argument is not read.
void ClearRenderSurface(Unk_GfxContext* pCtx, void* pSurface, const void* pColor, uint32_t a, uint32_t)
{
    const bool bFastClear = (uint8_t)a != 0;
    void* const* view = (void* const*)pSurface;
    const float* c = (const float*)pColor;
    const uint32_t* cw = (const uint32_t*)pColor;
    sub_0dfbb30(Gnmx(pCtx), 0x31);
    uint32_t clear[2] = { 0, 0 };
    const uint32_t* t = (const uint32_t*)*view;
    uint32_t bytes;
    if (bFastClear) {
        bytes = ((t[8] << 7) & 0x1fff80) + 0x80;
    } else {
        uint32_t fmt = sub_0df77d0(t);
        const uint32_t bpp = sub_0ddf5d0(&fmt);
        const uint32_t pitch = ((((t[2] << 6) & 0xfffffc0) + 0x40) * bpp) << ((t[5] >> 15) & 3);
        t = (const uint32_t*)*view;
        bytes = (((t[3] >> 13) & 0x7ff) + 1) * pitch;
    }
    uint32_t fmt = sub_0df77d0(t);
    uint32_t lo, hi;
    switch (sub_0ddf540(&fmt)) {
    case 8: {
        const uint32_t v = (uint8_t)(int32_t)(c[0] * 255.0f);
        lo = hi = v | (v << 8) | (v << 16) | (v << 24);
        clear[0] = clear[1] = lo;
        break;
    }
    case 16: {
        const uint32_t r = (uint8_t)(int32_t)(c[0] * 255.0f);
        const uint32_t g = (uint8_t)(int32_t)(c[1] * 255.0f);
        lo = hi = r | (g << 8) | (r << 16) | (g << 24);
        clear[0] = clear[1] = lo;
        break;
    }
    case 32:
        lo = hi = (uint8_t)(int32_t)(c[0] * 255.0f) | ((uint32_t)(uint8_t)(int32_t)(c[1] * 255.0f) << 8) |
                  ((uint32_t)(uint8_t)(int32_t)(c[2] * 255.0f) << 16) | ((uint32_t)(int32_t)(c[3] * 255.0f) << 24);
        clear[0] = clear[1] = lo;
        break;
    case 64:
        lo = ClearHalfBits(cw[0]) | (ClearHalfBits(cw[1]) << 16);
        clear[0] = lo;
        hi = ClearHalfBits(cw[2]) | (ClearHalfBits(cw[3]) << 16);
        clear[1] = hi;
        break;
    default:
        RECON_ASSERTF(false, "false", s_file, "ClearRenderSurface", 0x506,
                      "Unsupported render-surface format in ClearRenderSurface()");
        lo = hi = 0;
        break;
    }
    bytes >>= 3;
    if (bFastClear) {
        RECON_ASSERT(((const uint8_t*)*view)[0x11] & 0x20,
                     "!bFastClear || view->Get()->m_renderTarget.getCmaskFastClearEnable()", s_file,
                     "ClearRenderSurface", 0x509);
        uint32_t* rt = (uint32_t*)*view;
        MemSetCompute(pCtx, (uint64_t)rt[7] << 8, s_fastClearPattern, bytes);
        rt = (uint32_t*)*view;
        rt[0x2c / 4] = lo;
        rt[0x30 / 4] = hi;
    } else {
        MemSetCompute(pCtx, (uint64_t)sub_0df7a60(*view) << 8, clear, bytes);
    }
    sub_0dfccf0(Gnmx(pCtx), 0x3b, 0, 1);
}
