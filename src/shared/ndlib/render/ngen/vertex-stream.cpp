// shared/src/ndlib/render/ngen/vertex-stream.cpp (TU 1322, 0xb56350..0xb57767, 19 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// Vertex streams (Unk_VertexStream, unk/render.h): a GPU buffer, a packed header (attribute
// count, owns-buffer bit, stride, vertex count) and up to four packed attribute definitions.
// A stream set (Unk_VertexStreamSet) holds 32 streams; LinkToShader matches each shader input
// attribute to the last stream defining its semantic and fills the input-layout elements,
// falling back to the "error stream" (format 2, slot m_errorStreamIdx).  The error stream is a
// single shared stream of 0x1000 vertices filled with (0.5, 0.5, 0.5, 1.0), built on first use
// under a spin lock (sub_0b56530).
//
// Names with image evidence: BoundVertexStream, CreateErrorStream, LinkToShader (assert
// function names, curated).  0xb56630 and 0xb56b70 assert with function name 'Create', 0xb568d0
// with 'Init'; they keep placeholders because the short names are not unique.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // operator new[](size_t, uint32_t), sub_0c81070, Unk_AllocContext
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release
#include "unk/startup.h"          // sub_0b3a610
#include "unk/ndlib-fx.h"         // g_1a51360 (object cache)
#include "unk/render.h"           // Unk_VertexStream, Unk_Buffer, RequestInputLayout

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/vertex-stream.cpp";

static_assert(sizeof(Unk_VertexStream) == 0x30, "Unk_VertexStream");
static_assert(sizeof(Unk_InputElementDesc) == 0x28, "Unk_InputElementDesc");
static_assert(offsetof(Unk_VertexStreamSet, m_elements) == 0x608, "Unk_VertexStreamSet");

static const char s_attr[] = "ATTR";

// Error-stream lock (0x20 bytes, same shape as Unk_SpinLock): the static initialiser does
// `xchg [lock], 0` and clears +0x10 [V 0xb57755, 0xb5775c].  File-local overlay.
struct Unk_VertexStreamLock
{
    volatile int64_t m_word;   // +0x00
    uint64_t         m_08;
    uint64_t         m_10;     // +0x10
    uint64_t         m_18;
    Unk_VertexStreamLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        m_10 = 0;
    }
};

bool                 g_1a51308;   // error stream built
Unk_VertexStream     g_1a51310;   // the error stream
static Unk_VertexStreamLock g_1a51340;   // guards g_1a51308 / g_1a51310

static inline bool Unk_IsValid(const Unk_Buffer& buf)
{
    return buf.m_pMemory != NULL && buf.m_view.m_00 != 0;
}

// Release the owned buffer (the body of sub_0b56dd0, inlined at several sites).
static inline void Unk_VertexStreamRelease(Unk_VertexStream* pStream)
{
    if (pStream->m_ownsBuffer)
        pStream->m_vtxBuf.Destroy();
    pStream->m_ownsBuffer = 0;
}

// Copy another stream's header, definitions and buffer (the body of sub_0b56d20).
static inline void Unk_VertexStreamCopy(Unk_VertexStream* pStream, const Unk_VertexStream* pSrc,
                                        bool takeOwnership)
{
    Unk_VertexStreamRelease(pStream);
    pStream->m_numAttrDefs = pSrc->m_numAttrDefs;
    pStream->m_ownsBuffer = takeOwnership ? pSrc->m_ownsBuffer : 0;
    pStream->m_stride = pSrc->m_stride;
    pStream->m_numVertexes = pSrc->m_numVertexes;
    pStream->m_pData = pSrc->m_pData;
    for (int64_t i = 0; i < pStream->m_numAttrDefs; ++i)
        pStream->m_attrDefs[i] = pSrc->m_attrDefs[i];
    pStream->m_vtxBuf = pSrc->m_vtxBuf;
}

// Search the streams from the last for an attribute definition with this semantic.
static inline bool Unk_FindSemanticFromLast(const Unk_VertexStreamSet* pSet, uint32_t semantic,
                                            Unk_VertexAttribLookup* pOut)
{
    for (int64_t s = pSet->m_streamCount; s > 0; --s) {
        const Unk_VertexStream* pStream = &pSet->m_streams[s - 1];
        for (uint64_t i = 0; i < pStream->m_numAttrDefs; ++i) {
            if ((uint8_t)pStream->m_attrDefs[i] == semantic) {
                pOut->m_streamIndex = (uint32_t)(s - 1);
                pOut->m_attrDef = pStream->m_attrDefs[i];
                pOut->m_pData = pStream->m_pData;
                pOut->m_stride = pStream->m_stride;
                return true;
            }
        }
    }
    return false;
}

// @func 0x00b56350 sym=_ZL11sub_0b56350PcmPKcz
// @func 0x00b56410 sym=_ZL11sub_0b56410PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b56350, sub_0b56410)

void sub_0b56630(Unk_VertexStream* pStream, void* pDevice, uint8_t semantic, uint16_t numVertexes,
                 uint32_t format, void* pData, uint32_t a, uint32_t b);

// @func 0x00b56530
// The shared error stream: built once (0x1000 vertices of (0.5, 0.5, 0.5, 1.0), semantic 0xf,
// format 2) from a temporary array that is freed afterwards.  Callers: CreateErrorStream,
// sub_0b6a7b0.
Unk_VertexStream* sub_0b56530(void)
{
    Unk_SpinLockAcquire(&g_1a51340.m_word);
    if (!g_1a51308) {
        Unk_AllocContext context;
        context.field_00 = 0x2e;   // [V 0xb5659e]
        Unk_Vec4f* pVertexes = (Unk_Vec4f*)sub_0c811e0(0x10000, &context);
        const Unk_Vec4f grey = { { 0.5f, 0.5f, 0.5f, 1.0f } };
        for (uint64_t offset = 0; offset != 0x10000; offset += 0x10)
            *(Unk_Vec4f*)((uint8_t*)pVertexes + offset) = grey;
        sub_0b56630(&g_1a51310, sub_0b3a610(), 0xf, 0x1000, 2, pVertexes, 1, 1);
        g_1a51308 = true;
        sub_0c81070(pVertexes);
    }
    Unk_SpinLockRelease(&g_1a51340.m_word);
    return &g_1a51310;
}

// @func 0x00b56630
// A one-attribute stream with its own buffer: the definition packs the semantic, the format's
// byte size and the format; the buffer is created with format word 0x10 [V 0xb566ba].
// Asserts with function name 'Create'.  Callers: sub_0b56530, sub_0b71620.
void sub_0b56630(Unk_VertexStream* pStream, void* pDevice, uint8_t semantic, uint16_t numVertexes,
                 uint32_t format, void* pData, uint32_t a, uint32_t b)
{
    const uint32_t bits = sub_0b28580(format);
    pStream->m_attrDefs[0] = semantic | (format << 24) | (((bits >> 3) & 0xff) << 16);
    pStream->m_numAttrDefs = 1;
    pStream->m_stride = bits >> 3;
    pStream->m_numVertexes = numVertexes;
    pStream->m_pData = pData;
    pStream->m_vtxBuf.Create3(pDevice, Unk_GpuFormat(0x10), (uint64_t)pData, numVertexes,
                              (bits >> 3) & 0xfff, a, b, format);
    RECON_ASSERT(Unk_IsValid(pStream->m_vtxBuf), "m_vtxBuf.IsValid()", s_file, "Create", 0x88);
    pStream->m_ownsBuffer = 1;
}

// @func 0x00b56730
// Name: BoundVertexStream [string-evidence: assert function name, curated].  Points the stream
// at an existing buffer described by pDesc.  Caller: sub_0b72ab0.
void BoundVertexStream(Unk_VertexStream* pStream, const Unk_Buffer* pBuffer,
                       const Unk_VertexStreamDesc* pDesc, bool ownsBuffer)
{
    pStream->m_ownsBuffer = ownsBuffer;
    pStream->m_vtxBuf = *pBuffer;
    RECON_ASSERT(pDesc->m_numAttributes <= 4, "desc.GetNumAttributes() <= kMaxAttrDefs", s_file,
                 "BoundVertexStream", 0x32);
    RECON_ASSERT(pDesc->m_stride <= 0x1000, "desc.GetStride() <= kMaxStride", s_file,
                 "BoundVertexStream", 0x33);
    RECON_ASSERT((int32_t)(pDesc->m_size / pDesc->m_stride) <= 0x10000,
                 "desc.GetNumVertexes() <= kMaxVertexes", s_file, "BoundVertexStream", 0x34);
    pStream->m_numAttrDefs = pDesc->m_numAttributes;
    pStream->m_stride = pDesc->m_stride;
    pStream->m_numVertexes = pDesc->m_size / pDesc->m_stride;
    pStream->m_pData = pDesc->m_pData;
    RECON_ASSERT(pStream->m_numAttrDefs > 0, "m_numAttrDefs > 0", s_file, "BoundVertexStream", 0x3b);
    for (int64_t i = 0; i < pStream->m_numAttrDefs; ++i)
        pStream->m_attrDefs[i] = pDesc->m_pAttrDefs[i];
}

// @func 0x00b568d0
// As BoundVertexStream, for a stream without a buffer yet (asserts with function name 'Init').
// The attribute count is stored twice [V 0xb56a17, 0xb56a51].  No callers in the image.
void sub_0b568d0(Unk_VertexStream* pStream, const Unk_Buffer* pBuffer,
                 const Unk_VertexStreamDesc* pDesc, bool ownsBuffer)
{
    RECON_ASSERT(!Unk_IsValid(pStream->m_vtxBuf), "!m_vtxBuf.IsValid()", s_file, "Init", 0x43);
    RECON_ASSERT(pDesc->m_numAttributes <= 4, "desc.GetNumAttributes() <= kMaxAttrDefs", s_file,
                 "Init", 0x45);
    RECON_ASSERT(pDesc->m_stride <= 0x1000, "desc.GetStride() <= kMaxStride", s_file, "Init", 0x46);
    RECON_ASSERT((int32_t)(pDesc->m_size / pDesc->m_stride) <= 0x10000,
                 "desc.GetNumVertexes() <= kMaxVertexes", s_file, "Init", 0x47);
    pStream->m_vtxBuf = *pBuffer;
    pStream->m_numAttrDefs = pDesc->m_numAttributes;
    pStream->m_stride = pDesc->m_stride;
    pStream->m_numVertexes = pDesc->m_size / pDesc->m_stride;
    pStream->m_numAttrDefs = pDesc->m_numAttributes;
    pStream->m_pData = pDesc->m_pData;
    pStream->m_ownsBuffer = ownsBuffer;
    RECON_ASSERT(pStream->m_numAttrDefs > 0, "m_numAttrDefs > 0", s_file, "Init", 0x51);
    for (int64_t i = 0; i < pStream->m_numAttrDefs; ++i)
        pStream->m_attrDefs[i] = pDesc->m_pAttrDefs[i];
}

// @func 0x00b56ae0
// A one-attribute stream on an existing buffer (no asserts).  Callers: sub_0b6e330,
// sub_0b72ab0.
void sub_0b56ae0(Unk_VertexStream* pStream, const Unk_Buffer* pBuffer, uint8_t semantic,
                 uint32_t numVertexes, uint32_t format, bool ownsBuffer, void* pData)
{
    pStream->m_ownsBuffer = ownsBuffer;
    pStream->m_vtxBuf = *pBuffer;
    const uint32_t bits = sub_0b28580(format);
    pStream->m_attrDefs[0] = semantic | (format << 24) | (((bits >> 3) & 0xff) << 16);
    pStream->m_numAttrDefs = 1;
    pStream->m_stride = bits >> 3;
    pStream->m_numVertexes = numVertexes;
    pStream->m_pData = pData;
}

// @func 0x00b56b70
// A stream with its own buffer, described by pDesc (asserts with function name 'Create').  A
// single-attribute stream passes the attribute's format to the buffer, otherwise 0.
// Callers: sub_0b50600, sub_0b6fe30, sub_0b70320, sub_0b72ab0.
void sub_0b56b70(Unk_VertexStream* pStream, void* pDevice, const Unk_VertexStreamDesc* pDesc,
                 uint32_t a, uint32_t b)
{
    RECON_ASSERT(pDesc->m_numAttributes <= 4, "desc.GetNumAttributes() <= kMaxAttrDefs", s_file,
                 "Create", 0x66);
    pStream->m_numAttrDefs = pDesc->m_numAttributes;
    RECON_ASSERT(pStream->m_numAttrDefs > 0, "m_numAttrDefs > 0", s_file, "Create", 0x68);
    for (int64_t i = 0; i < pStream->m_numAttrDefs; ++i)
        pStream->m_attrDefs[i] = pDesc->m_pAttrDefs[i];
    pStream->m_stride = pDesc->m_stride;
    pStream->m_numVertexes = pDesc->m_size / pDesc->m_stride;
    pStream->m_pData = pDesc->m_pData;
    const uint32_t format = pStream->m_numAttrDefs == 1 ? (uint8_t)(pStream->m_attrDefs[0] >> 24) : 0;
    pStream->m_vtxBuf.Create3(pDevice, Unk_GpuFormat(0x10), (uint64_t)pDesc->m_pData,
                              pStream->m_numVertexes, pDesc->m_stride & 0xfff, a, b, format);
    RECON_ASSERT(Unk_IsValid(pStream->m_vtxBuf), "m_vtxBuf.IsValid()", s_file, "Create", 0x75);
    pStream->m_ownsBuffer = 1;
}

// @func 0x00b56d20
// Copy another stream (releasing this one's buffer first); takeOwnership keeps the source's
// owns-buffer bit, otherwise the copy does not own the buffer.  Callers: sub_0b6e330,
// sub_0b72ab0.
void sub_0b56d20(Unk_VertexStream* pStream, const Unk_VertexStream* pSrc, bool takeOwnership)
{
    Unk_VertexStreamCopy(pStream, pSrc, takeOwnership);
}

// @func 0x00b56dd0
// Release the buffer if this stream owns it.
void sub_0b56dd0(Unk_VertexStream* pStream)
{
    Unk_VertexStreamRelease(pStream);
}

// @func 0x00b56e00
// Name: CreateErrorStream [string-evidence: assert function name, curated].  Appends a
// non-owning copy of the shared error stream and remembers its index.  numVertexes is only
// checked; the second argument is not read.  Callers: sub_0b50600, sub_0b72ab0.
void CreateErrorStream(Unk_VertexStreamSet* pSet, void* pUnused, uint32_t numVertexes)
{
    (void)pUnused;
    pSet->m_errorStreamIdx = pSet->m_streamCount;
    RECON_ASSERT(numVertexes < 65536, "numVertexes < 65536", s_file, "CreateErrorStream", 0xa9);
    RECON_ASSERT(pSet->m_streamCount < 32, "m_streamCount < kMaxVertexStreams", s_file,
                 "CreateErrorStream", 0xaa);
    Unk_VertexStream* pDst = &pSet->m_streams[pSet->m_streamCount++];
    const Unk_VertexStream* pError = sub_0b56530();
    Unk_VertexStreamCopy(pDst, pError, false);
}

// @func 0x00b56f50
// A copy of all streams in a new array (each copy keeps the owns-buffer bit); the count goes
// to *pCount.  Callers: sub_0b50600, sub_0b72ab0.
Unk_VertexStream* sub_0b56f50(const Unk_VertexStreamSet* pSet, int32_t* pCount)
{
    Unk_VertexStream* pCopy = new (16u) Unk_VertexStream[(int64_t)pSet->m_streamCount];
    for (int64_t i = 0; i < pSet->m_streamCount; ++i)
        Unk_VertexStreamCopy(&pCopy[i], &pSet->m_streams[i], true);
    *pCount = pSet->m_streamCount;
    return pCopy;
}

// @func 0x00b57100
// Input layout from packed definitions without a stream set: each shader attribute takes the
// last definition with its semantic (slot 0), otherwise the error element (format 2, slot
// 0x22, class 1, step 1) [V constant 0x117d100].  Caller: sub_0af8810.
void* sub_0b57100(const uint32_t* pAttrDefs, uint32_t numAttrDefs,
                  const Unk_ShaderInputAttrib* pAttribs, uint32_t numShaderAttribs, void* a, void* b)
{
    Unk_InputElementDesc* pElements =
        (Unk_InputElementDesc*)__builtin_alloca(sizeof(Unk_InputElementDesc) * numShaderAttribs);
    for (uint32_t i = 0; i < numShaderAttribs; ++i) {
        Unk_InputElementDesc zero = {};
        pElements[i] = zero;
    }
    memset(pElements, 0, sizeof(Unk_InputElementDesc) * numShaderAttribs);
    for (uint32_t i = 0; i != numShaderAttribs; ++i) {
        int32_t j = (int32_t)numAttrDefs - 1;
        for (; j >= 0; --j) {
            if ((uint8_t)pAttrDefs[j] == pAttribs[i].m_semantic)
                break;
        }
        Unk_InputElementDesc* pElement = &pElements[i];
        if (j >= 0) {
            const uint8_t* pDef = (const uint8_t*)&pAttrDefs[j];
            pElement->m_pSemanticName = s_attr;
            pElement->m_semanticIndex = pDef[0];
            pElement->m_0c = pAttribs[i].m_08;
            pElement->m_format = pDef[3];
            pElement->m_inputSlot = 0;
            pElement->m_byteOffset = (uint32_t)(int32_t)(int8_t)pDef[1];
            pElement->m_1c = 0;
            pElement->m_20 = 0;
        } else {
            pElement->m_pSemanticName = s_attr;
            pElement->m_semanticIndex = pAttribs[i].m_semantic;
            pElement->m_0c = pAttribs[i].m_08;
            pElement->m_format = 2;
            pElement->m_inputSlot = 0x22;
            pElement->m_byteOffset = 0;
            pElement->m_1c = 1;
            pElement->m_20 = 1;
        }
    }
    return RequestInputLayout(g_1a51360, pElements, numShaderAttribs, a, b);
}

// @func 0x00b572a0
// The last stream defining this semantic.  Callers: sub_0b6e840, sub_0b704d0, sub_0b72ab0.
bool sub_0b572a0(const Unk_VertexStreamSet* pSet, uint32_t semantic, Unk_VertexAttribLookup* pOut)
{
    return Unk_FindSemanticFromLast(pSet, semantic, pOut);
}

// @func 0x00b57330
// The first stream defining this semantic.  No callers in the image.
bool sub_0b57330(const Unk_VertexStreamSet* pSet, uint32_t semantic, Unk_VertexAttribLookup* pOut)
{
    for (int64_t s = 0; s < pSet->m_streamCount; ++s) {
        const Unk_VertexStream* pStream = &pSet->m_streams[s];
        for (uint64_t i = 0; i < pStream->m_numAttrDefs; ++i) {
            if ((uint8_t)pStream->m_attrDefs[i] == semantic) {
                pOut->m_streamIndex = (uint32_t)s;
                pOut->m_attrDef = pStream->m_attrDefs[i];
                pOut->m_pData = pStream->m_pData;
                pOut->m_stride = pStream->m_stride;
                return true;
            }
        }
    }
    return false;
}

// @func 0x00b573c0
// Name: LinkToShader [string-evidence: assert function name, curated].  Fills m_elements for
// the shader's input attributes; an attribute no stream defines reads the error stream.  The
// fourth argument is not read.  Callers: sub_0b57630, sub_0b57680.
void LinkToShader(Unk_VertexStreamSet* pSet, const Unk_ShaderInputAttrib* pAttribs,
                  uint32_t numShaderAttribs, uint32_t unused)
{
    (void)unused;
    RECON_ASSERT(numShaderAttribs < 16, "numShaderAttribs < kMaxVertexAttributes", s_file,
                 "LinkToShader", 0x10d);
    RECON_ASSERT(pSet->m_errorStreamIdx > 0, "m_errorStreamIdx > 0", s_file, "LinkToShader", 0x10e);
    for (uint32_t i = 0; i != numShaderAttribs; ++i) {
        const uint32_t semantic = pAttribs[i].m_semantic;
        Unk_VertexAttribLookup found;
        Unk_InputElementDesc* pElement = &pSet->m_elements[i];
        if (Unk_FindSemanticFromLast(pSet, semantic, &found)) {
            const uint32_t format = found.m_attrDef >> 24;
            RECON_ASSERT(format != 0, "found.m_attrDef.m_format != ndgi::kFormatUnknown", s_file,
                         "LinkToShader", 0x116);
            pElement->m_pSemanticName = s_attr;
            pElement->m_semanticIndex = pAttribs[i].m_semantic;
            pElement->m_0c = pAttribs[i].m_08;
            pElement->m_format = format;
            pElement->m_inputSlot = found.m_streamIndex;
            pElement->m_byteOffset = (uint32_t)(int32_t)(int8_t)(found.m_attrDef >> 8);
        } else {
            pElement->m_pSemanticName = s_attr;
            pElement->m_semanticIndex = semantic;
            pElement->m_0c = pAttribs[i].m_08;
            pElement->m_format = 2;
            pElement->m_inputSlot = pSet->m_errorStreamIdx;
            pElement->m_byteOffset = 0;
        }
        pElement->m_1c = 0;
        pElement->m_20 = 0;
    }
}

// @func 0x00b57630
// LinkToShader, then the input layout for the filled elements.  No callers in the image.
void* sub_0b57630(Unk_VertexStreamSet* pSet, const Unk_ShaderInputAttrib* pAttribs,
                  uint32_t numShaderAttribs, void* a, void* b, uint32_t c)
{
    LinkToShader(pSet, pAttribs, numShaderAttribs, c);
    return RequestInputLayout(g_1a51360, pSet->m_elements, numShaderAttribs, a, b);
}

// A shader as sub_0b57680 reads it: +0x20 points to its input description.  File-local
// overlay; roles [I].
struct Unk_ShaderInputInfo
{
    uint8_t                      m_00[0x10];
    uint32_t                     m_numAttribs;   // +0x10
    const Unk_ShaderInputAttrib* m_pAttribs;     // +0x18
    uint8_t                      m_20[8];
    void*                        m_28;           // +0x28 passed to RequestInputLayout
    void*                        m_30;           // +0x30 passed to RequestInputLayout
};
struct Unk_ShaderWithInputs
{
    uint8_t              m_00[0x20];
    Unk_ShaderInputInfo* m_pInputs;              // +0x20
};

// @func 0x00b57680
// One input layout per shader slot (32), named "submesh-vtx-layout"; NULL for empty slots.
// Caller: sub_0b50600.
void sub_0b57680(Unk_VertexStreamSet* pSet, void** ppLayouts, Unk_ShaderWithInputs* const* ppShaders)
{
    for (uint64_t i = 0; i != 32; ++i) {
        ppLayouts[i] = NULL;
        if (ppShaders[i] != NULL) {
            const Unk_ShaderInputInfo* pInputs = ppShaders[i]->m_pInputs;
            const uint32_t numAttribs = pInputs->m_numAttribs;
            void* const a = pInputs->m_28;
            void* const b = pInputs->m_30;
            LinkToShader(pSet, pInputs->m_pAttribs, numAttribs, (uint32_t)i);
            void* pLayout = RequestInputLayout(g_1a51360, pSet->m_elements, numAttribs, a, b);
            if (pLayout != NULL) {
                sub_0b2dc30(&pLayout, "submesh-vtx-layout");
                ppLayouts[i] = pLayout;
            }
        }
    }
}

// @func 0x00b57740 sym=_GLOBAL__sub_I_vertex_stream.cpp
// Static initialiser (init_array slot 0x15554b8): constructs g_1a51310 and g_1a51340 (the
// constructors above).
