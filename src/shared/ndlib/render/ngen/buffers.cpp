// shared/src/ndlib/render/ngen/buffers.cpp (TU 1321, 0xb55e00..0xb56349, 10 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// GPU buffer wrappers: each Create* forwards to a lower-level allocation (0xb49xxx), then
// builds the read view (+0x08) and, for read/write buffers, the RW view (+0x10) on the
// allocated memory (+0x00), and returns the buffer's 32-bit id.  The format argument is a
// 4-byte object with a user copy constructor (passed through a temporary copy).
//
// Names with image evidence: CreateRawBuffer (assert function name; expressions
// '(bindFlag & ndgi::kBindRwBuffer) == 0' / '!= 0'), ndgi::kBindRwBuffer (bit 7).
// Class and parameter names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // Unk_AllocContext
#include "unk/render.h"    // Unk_Buffer classes, TU 1314 buffer wrappers

#define BUFFERS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/buffers.cpp"

// @func 0x00b55e00 sym=_ZL11sub_0b55e00PcmPKcz
// @func 0x00b55ec0 sym=_ZL11sub_0b55ec0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b55e00, sub_0b55ec0)

static const uint32_t kBindRwBuffer = 0x80;   // ndgi::kBindRwBuffer

// Unk_GpuFormat, Unk_BufferView, Unk_BufferRwView, Unk_Buffer and Unk_RwBuffer are declared in
// unk/render.h (the file-local copy was moved there by render-64), as are the TU 1314 wrappers
// sub_0b492c0 .. sub_0b497f0.  Those take the 4-byte context by pointer and the device as
// Unk_GfxDevice*: each forward copies the format into a local context and passes its address,
// which is the same code as passing the format object by value [V 0xb55feb..0xb55ffa].

// Lower level (other TUs), parameter types as this file uses them.
void sub_0b43a10(Unk_BufferView* pView, void* pDesc, void* pMemory, uint32_t flags);
void sub_0b423c0(Unk_BufferRwView* pView, void* pDesc, void* pMemory, uint8_t flags);
void sub_0b41620(Unk_BufferView* pView);
void sub_0b421e0(Unk_BufferRwView* pView);
const uint32_t* sub_0b43550(Unk_Buffer* p);   // id
void sub_0b43570(Unk_Buffer* p);              // release the memory

// @func 0x00b55fe0
// Callers sub_0a3e840, sub_0b5bbb0, sub_0b6d9f0, sub_0b72ab0.
uint32_t Unk_Buffer::Create(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c, uint64_t d)
{
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b495f0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, a, b, c, (const void*)d);
    sub_0b43a10(&m_view, pDesc, m_pMemory, 0);
    return *sub_0b43550(this);
}

// @func 0x00b56030 sym=_ZN10Unk_Buffer15CreateRawBufferEPv13Unk_GpuFormatjjjhm
// Name: CreateRawBuffer [string-evidence: assert function name].
uint32_t Unk_Buffer::CreateRawBuffer(void* pDesc, Unk_GpuFormat fmt, uint32_t a, uint32_t b,
                                     uint32_t bindFlag, uint8_t c, uint64_t d)
{
    RECON_ASSERT((bindFlag & kBindRwBuffer) == 0, "(bindFlag & ndgi::kBindRwBuffer) == 0",
                 BUFFERS_FILE, "CreateRawBuffer", 0x10);
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b497f0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, a, b, bindFlag, c, (const void*)d);
    sub_0b43a10(&m_view, pDesc, m_pMemory, 0);
    return *sub_0b43550(this);
}

// @func 0x00b560f0
uint32_t Unk_Buffer::Create2(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                             uint32_t d, uint32_t viewFlags)
{
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b493f0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, (const void*)a, b, c, d, viewFlags);
    sub_0b43a10(&m_view, pDesc, m_pMemory, viewFlags);
    return *sub_0b43550(this);
}

// @func 0x00b56150
uint32_t Unk_Buffer::Create3(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                             uint32_t d, uint32_t e, uint32_t viewFlags)
{
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b492c0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, (const void*)a, b, c, d, e, viewFlags);
    sub_0b43a10(&m_view, pDesc, m_pMemory, viewFlags);
    return *sub_0b43550(this);
}

// @func 0x00b561c0
void Unk_Buffer::Destroy()
{
    sub_0b41620(&m_view);
    sub_0b43570(this);
}

// @func 0x00b561e0
// Callers include InitComputeBuffers.
uint32_t Unk_RwBuffer::Create(void* pDesc, Unk_GpuFormat fmt, uint64_t a, uint64_t b, uint64_t c,
                              uint8_t rwFlag, uint64_t d)
{
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b496e0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, a, b, c, (const void*)d);
    sub_0b43a10(&m_view, pDesc, m_pMemory, 0);
    sub_0b423c0(&m_rwView, pDesc, m_pMemory, rwFlag);
    return *sub_0b43550(this);
}

// @func 0x00b56250 sym=_ZN12Unk_RwBuffer15CreateRawBufferEPv13Unk_GpuFormatjjjhm
// Name: CreateRawBuffer [string-evidence: assert function name].
uint32_t Unk_RwBuffer::CreateRawBuffer(void* pDesc, Unk_GpuFormat fmt, uint32_t a, uint32_t b,
                                       uint32_t bindFlag, uint8_t c, uint64_t d)
{
    RECON_ASSERT((bindFlag & kBindRwBuffer) != 0, "(bindFlag & ndgi::kBindRwBuffer) != 0",
                 BUFFERS_FILE, "CreateRawBuffer", 0x40);
    Unk_AllocContext ctx;
    ctx.field_00 = fmt.m_value;
    sub_0b497f0(&m_pMemory, (Unk_GfxDevice*)pDesc, &ctx, a, b, bindFlag, c, (const void*)d);
    sub_0b43a10(&m_view, pDesc, m_pMemory, 0);
    sub_0b423c0(&m_rwView, pDesc, m_pMemory, 0);
    return *sub_0b43550(this);
}

// @func 0x00b56320
void Unk_RwBuffer::Destroy()
{
    sub_0b421e0(&m_rwView);
    sub_0b41620(&m_view);
    sub_0b43570(this);
}
