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
// Not reconstructed (claims released): every other function over about 100 bytes (including
// MemSetCompute, PrepareVertexStreams, ClearRenderSurface, BeginQuery and EndQuery), the
// address-splitting wrappers, the job-signal wrappers 0xb30900 / 0xb30960 (two arguments not
// read), 0xb2f150 (passes rsi on to Gnmx), and the bare jump thunks 0xb301b0, 0xb32ad0,
// 0xb32ae0, 0xb32af0, 0xb32b50 and 0xb32de0, whose argument count the code does not show.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/job.h"     // Unk_JobNameRecord, sub_0002570
#include "unk/gnmx.h"
#include "unk/render.h"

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

// @func 0x00b2f730
// Blend state: two dwords, a control word for each enabled render target (others get a control
// word with only bit 30 cleared, the rest of the stack word uninitialised: original behaviour),
// an optional blend factor, and the second word ANDed with *pMask (all bits when NULL).
void sub_0b2f730(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const uint32_t* pMask,
                 uint8_t targetMask)
{
    const uint32_t* state = (const uint32_t*)pBlendState;
    uint32_t disabled;
    for (uint32_t i = 0; i != 8; i++) {
        uint32_t control;
        if ((targetMask >> i) & 1) {
            control = state[0];
        } else {
            sub_0df50a0(&disabled, false);
            control = disabled;
        }
        sub_0df9e90(Gnmx(pCtx), i, control);
    }
    if (pBlendFactor)
        sub_0df9ec0(Gnmx(pCtx), pBlendFactor[0], pBlendFactor[1], pBlendFactor[2], pBlendFactor[3]);
    uint32_t mask = pMask ? *pMask : 0xffffffffu;
    sub_0df9e50(Gnmx(pCtx), mask & state[1]);
}

// @func 0x00b2f7f0
// Depth state: three dwords at +0 / +5 (16 bits) / +8.  The middle call packs the reference
// into bits 0-7 and 24-31 around the 16 bits from +5.
void sub_0b2f7f0(Unk_GfxContext* pCtx, void* pDepthState, uint32_t stencilRef)
{
    const uint8_t* state = (const uint8_t*)pDepthState;
    sub_0df9fa0(Gnmx(pCtx), *(const uint32_t*)state);
    uint32_t bits = (stencilRef & 0xff) | (stencilRef << 24) | ((uint32_t)*(const uint16_t*)(state + 5) << 8);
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
