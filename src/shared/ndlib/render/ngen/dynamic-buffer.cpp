// dynamic-buffer.cpp
//
// TU 1444 (0xc3bed0..0xc3c358, 7 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/dynamic-buffer.cpp
//
// A per-frame dynamic GPU buffer: each frame gets a CPU staging block (memory context
// 0x32, m_pCpuBufferStart [N]) of the buffer's size; Allocate [N] hands out aligned
// pieces of it (lock-free when the buffer is thread-safe), and Commit [N] copies what was
// used into GPU memory and submits it.  Create [N] sets up the GPU side.  The class name
// is a placeholder.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"    // RECON_ASSERT
#include "unk/startup.h"   // Unk_AllocContext, sub_0c812c0

#include <stdint.h>
#include <string.h>

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/dynamic-buffer.cpp";

// ngen buffer (TU 1302; names UNRESOLVED).
struct Unk_GpuBufferDesc
{
    U64 m_sizeAndAlign;   // size (low 32 bits) | alignment << 32
    U64 m_flags;          // 7
};
struct Unk_GpuBuffer;
Unk_GpuBuffer* sub_0b430f0(void* pMgr, const Unk_AllocContext* pCtx, const Unk_GpuBufferDesc* pDesc,
                           void* p, U32 arg, U32 count);
void  sub_0b43570(Unk_GpuBuffer** ppBuffer);
void* sub_0b436b0(Unk_GpuBuffer** ppBuffer, U64 size, void* pOut);
void  sub_0b437d0(Unk_GpuBuffer** ppBuffer, void* pCmd, void* pData, U32 size);

class Unk_DynamicBuffer
{
public:
    bool  Create(void* pMgr, const Unk_AllocContext* pCtx, U64 size, U16 align, U32 arg,
                 bool threadSafe);
    void  Release();
    void  BeginFrame();
    void* Allocate(U64 count, U64 elemSize, U64* pIndex);
    void  Commit(void* pCmd);

    bool           m_threadSafe;         // +0x00 [V]
    U8             pad_01[7];
    Unk_GpuBuffer* m_pGpuBuffer;         // +0x08 [V]
    U64            field_10;             // +0x10 [V] filled by sub_0b436b0
    U64            m_size;               // +0x18 [V]
    U8*            m_pCpuBufferStart;    // +0x20 [V][N]
    U64            pad_28;
    volatile U64   m_offset;             // +0x30 [V] bytes used this frame
};

// @func 0x00c3bed0 sym=_ZL11sub_0c3bed0PcmPKcz
// @func 0x00c3bf90 sym=_ZL11sub_0c3bf90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3bed0, sub_0c3bf90)

// @func 0x00c3c0b0
// Create [N assert func, line 0xc].
bool Unk_DynamicBuffer::Create(void* pMgr, const Unk_AllocContext* pCtx, U64 size, U16 align,
                               U32 arg, bool threadSafe)
{
    RECON_ASSERT(m_pCpuBufferStart == NULL, "m_pCpuBufferStart == NULL", s_file, "Create", 0xc);
    m_size = size;
    Unk_GpuBufferDesc desc;
    desc.m_sizeAndAlign = ((U64)align << 32) | (U32)size;
    desc.m_flags = 7;
    Unk_AllocContext ctx = *pCtx;
    m_pGpuBuffer = sub_0b430f0(pMgr, &ctx, &desc, NULL, arg, 1);
    __sync_lock_test_and_set(&m_offset, (U64)0);
    m_threadSafe = threadSafe;
    return true;
}

// @func 0x00c3c180
// INFERRED: release the GPU buffer.
void Unk_DynamicBuffer::Release()
{
    sub_0b43570(&m_pGpuBuffer);
}

// @func 0x00c3c190
// INFERRED: new staging block for this frame (caller UpdateRender).
void Unk_DynamicBuffer::BeginFrame()
{
    const U64 size = m_size;   // Q14: read before the context is built, as the original does
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    m_pCpuBufferStart = (U8*)sub_0c812c0(size, &ctx, 0x10);
    __sync_lock_test_and_set(&m_offset, (U64)0);
}

// @func 0x00c3c1d0
// Allocate [N assert func, line 0x34]: `count` elements of `elemSize` bytes aligned to
// elemSize; *pIndex receives the element index of the start.  NULL when full.
void* Unk_DynamicBuffer::Allocate(U64 count, U64 elemSize, U64* pIndex)
{
    RECON_ASSERT(m_pCpuBufferStart != NULL, "m_pCpuBufferStart != NULL", s_file, "Allocate", 0x34);
    const U64 bytes = count * elemSize;
    // The image loops until it has a non-NULL pointer (a failed exchange is retried).
    U8* p = NULL;
    do {
        const U64 cur = m_offset;
        const U64 index = (cur + elemSize - 1) / elemSize;
        const U64 start = index * elemSize;
        const U64 end = start + bytes;
        if (end >= m_size)
            return NULL;
        if (!m_threadSafe) {
            __sync_lock_test_and_set(&m_offset, end);
            *pIndex = index;
            return m_pCpuBufferStart + start;
        }
        if (__sync_val_compare_and_swap(&m_offset, cur, end) != cur)
            continue;
        p = m_pCpuBufferStart + start;
        *pIndex = index;
    } while (!p);
    return p;
}

// @func 0x00c3c2b0
void Unk_DynamicBuffer::Commit(void* pCmd)
{
    RECON_ASSERT(m_pCpuBufferStart != NULL, "m_pCpuBufferStart != NULL", s_file, "Commit", 0x66);
    U8* pSrc = m_pCpuBufferStart;
    const U64 used = m_offset;
    m_pCpuBufferStart = NULL;
    __sync_lock_test_and_set(&m_offset, (U64)0);
    void* pDst = sub_0b436b0(&m_pGpuBuffer, used, &field_10);
    memcpy(pDst, pSrc, used);
    sub_0b437d0(&m_pGpuBuffer, pCmd, pDst, (U32)used);
}
