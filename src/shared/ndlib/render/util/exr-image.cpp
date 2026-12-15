// Reconstruction of shared/src/ndlib/render/util/exr-image.cpp (TU 1362, 0xbaf470..0xbb13d6,
// 12 functions; all reconstructed here) by render-1 and render-34 (InitializeExrImage 0xbaf7c0,
// the channel adder 0xbb0800, the writer 0xbb0f80).  Path from the TU's unique __FILE__ string.
//
// An OpenEXR image writer (Unk_ExrImage, unk/render.h) used by the cutscene-capture screenshot
// path: attributes (name, EXR type name, data; capacity 64) and channels, all buffers allocated
// in the image's allocator context.  The file is written uncompressed, one scan line per chunk.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"           // Unk_AllocContext
#include "unk/corelib-memory.h"    // sub_0c7cfe0, sub_0c7e290, sub_0c811e0, sub_0c81070
#include "unk/msg.h"               // ScopedTempAllocator, sub_0c79830
#include "unk/ndlib-io.h"          // Unk_FileSystem
#include "unk/render.h"
#include "unk/assert.h"
#include "unk/ailib.h"            // sub_06d42a0 (formatted print into a buffer)

// @func 0x00baf470 sym=_ZL11sub_0baf470PcmPKcz
// @func 0x00baf530 sym=_ZL11sub_0baf530PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0baf470, sub_0baf530)

// @func 0x00baf650
void sub_0baf650(Unk_ExrImage* p, const Unk_AllocContext* context)
{
    p->m_context = context->field_00;
    p->field_08 = NULL;
    p->field_10 = 0;
    p->field_18 = NULL;
    p->field_20 = 0;
    p->field_28 = 0;
    __builtin_memset(p->pad_2c, 0, sizeof(p->pad_2c));
    p->field_30 = 0;
    __builtin_memset(p->pad_34, 0, sizeof(p->pad_34));
}

// Each free is preceded by a context push for the image's allocator context (the
// sub_0c7cfe0 / sub_0c7e290 pair emitted by the delete-in-context macro), whether or not the
// pointer is NULL.
static inline void FreeInContext(const Unk_ExrImage* p, void* ptr)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext context;
    context.field_00 = p->m_context;
    sub_0c7e290(&context);
    if (ptr)
        sub_0c81070(ptr);
}

// @func 0x00baf670
void sub_0baf670(Unk_ExrImage* p)
{
    for (uint64_t i = 0; i < p->field_20; i++) {
        Unk_ExrAttribute* attr = &p->field_18[i];
        if (attr->m_flags & 1)
            continue;
        FreeInContext(p, (void*)attr->m_data);
    }
    FreeInContext(p, p->field_18);
    for (uint64_t i = 0; i < p->field_10; i++)
        FreeInContext(p, p->field_08[i].field_18);
    FreeInContext(p, p->field_08);
}

// @func 0x00baf7b0
// qsort comparator over Unk_ExrAttribute (by name).
int sub_0baf7b0(const void* a, const void* b)
{
    return strcmp(((const Unk_ExrAttribute*)a)->m_name, ((const Unk_ExrAttribute*)b)->m_name);
}

// File-local views (render-34).  Unk_ExrChannel is only touched by this TU; its known fields:
// name +0x00 [V strcmp 0xbb0850], EXR pixel type +0x08 (0 uint, 1 half, 2 float: 2-byte
// elements only for 1 [V 0xbaf8d9]) [V 0xbb0946], pixel buffer +0x18 [V 0xbb0978], bytes per
// pixel +0x20 [V 0xbaf909, 0xbb11c0].  Proposal: merge into Unk_ExrChannel in unk/render.h.
// The first 0x18 bytes are the caller's channel description (Unk_ExrChannelDesc, unk/render.h).
struct Unk_ExrChannelFields
{
    Unk_ExrChannelDesc m_desc;  // +0x00
    void*       m_data;         // +0x18 width * height elements
    uint64_t    m_pixelSize;    // +0x20
};
// Width and height are 64-bit words: InitializeExrImage stores them with 64-bit moves
// [V 0xbaf87d, 0xbaf888] and every reader loads 64 bits [V 0xbb08a6, 0xbb08af, 0xbb11ab].
// unk/render.h declares them uint32_t plus padding (proposal: make them uint64_t).
static inline uint64_t ExrWidth(const Unk_ExrImage* p)  { return *(const uint64_t*)&p->field_28; }
static inline uint64_t ExrHeight(const Unk_ExrImage* p) { return *(const uint64_t*)&p->field_30; }

// QuickSort of corelib/util/bigsort.h (assert 'jstack <= (I32)bufferSize', line 0x4f), inlined
// into InitializeExrImage for the channels, compared by name with strcmp; the same algorithm
// as the FactEntry instance 0x77eec0 (fact-manager.cpp).  Swaps copy whole 0x28-byte channels.
static inline void ExrSortChannels(Unk_ExrChannelFields* arr, uint32_t n, int32_t* istack, uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    Unk_ExrChannelFields a;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (strcmp(arr[i].m_desc.m_name, a.m_desc.m_name) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            Unk_ExrChannelFields t = arr[k];
            arr[k] = arr[l + 1];
            arr[l + 1] = t;
            if (strcmp(arr[l].m_desc.m_name, arr[ir].m_desc.m_name) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (strcmp(arr[l + 1].m_desc.m_name, arr[ir].m_desc.m_name) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (strcmp(arr[l].m_desc.m_name, arr[l + 1].m_desc.m_name) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && strcmp(arr[i].m_desc.m_name, a.m_desc.m_name) < 0);
                do
                    --j;
                while (j >= i && strcmp(arr[j].m_desc.m_name, a.m_desc.m_name) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// Window attribute data as written (four 64-bit words, 0x20 bytes, although EXR's box2i is four
// 32-bit integers: kept as compiled) [V 0xbb02ea..0xbb02fe].
struct Unk_ExrBox
{
    uint64_t m_xMin;
    uint64_t m_yMin;
    uint64_t m_xMax;
    uint64_t m_yMax;
};

static const char kExrFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/exr-image.cpp";

// @func 0x00baf7c0
// 'InitializeExrImage' [N assert function name].  Allocates the attribute array (64) and the
// channels of pDescs (each a copy of its description, a width * height buffer of 2 bytes for
// half and 4 otherwise, cleared or filled as its flags say), sorts the channels by name,
// builds the "chlist" data, and adds the standard attributes (channels, compression none,
// data and display windows, line order, pixel aspect 1, screen window centre (0, 0) and width
// 1) and the strings "NdiGameInfo" ("<name> build <n>") and "NdiUser".  Always true.
// Callers 0x75b440, 0x75b5d0 (cutscene capture).
bool InitializeExrImage(Unk_ExrImage* p, const Unk_ExrChannelDesc* pDescs, uint64_t numChannels, uint64_t width,
                        uint64_t height)
{
    Unk_AllocContext attrContext;
    attrContext.field_00 = p->m_context;
    p->field_18 = (Unk_ExrAttribute*)sub_0c811e0(0x40 * sizeof(Unk_ExrAttribute), &attrContext);
    memset(p->field_18, 0, 0x40 * sizeof(Unk_ExrAttribute));
    Unk_AllocContext channelContext;
    channelContext.field_00 = p->m_context;
    Unk_ExrChannelFields* const pChannels = new (&channelContext) Unk_ExrChannelFields[numChannels];
    p->field_08 = (Unk_ExrChannel*)pChannels;
    memset(pChannels, 0, numChannels * sizeof(Unk_ExrChannelFields));
    *(uint64_t*)&p->field_28 = width;
    *(uint64_t*)&p->field_30 = height;

    uint64_t namesSize = 0;
    const uint64_t numPixels = height * width;
    for (uint64_t i = 0; i < numChannels; i++) {
        const Unk_ExrChannelDesc* pDesc = &pDescs[i];
        Unk_ExrChannelFields* ch = &pChannels[p->field_10++];
        ch->m_desc = *pDesc;
        const uint64_t pixelSize = (pDesc->m_type == 1) ? 2 : 4;
        ch->m_pixelSize = pixelSize;
        Unk_AllocContext context;
        context.field_00 = p->m_context;
        void* pData = sub_0c811e0(pixelSize * numPixels, &context);
        ch->m_data = pData;
        if (pDesc->m_flags & 2) {
            memset(pData, 0, pixelSize * numPixels);
        } else if (pDesc->m_flags & 1) {
            if (pDesc->m_type == 1) {
                uint16_t* pOut = (uint16_t*)pData;
                for (uint64_t k = 0; k < numPixels; k++)
                    *pOut++ = *(const uint16_t*)&pDesc->m_fill;
            } else if (pDesc->m_type == 2) {
                uint32_t* pOut = (uint32_t*)pData;
                for (uint64_t k = 0; k < numPixels; k++)
                    *pOut++ = pDesc->m_fill;
            } else {
                uint32_t* pOut = (uint32_t*)pData;
                for (uint64_t k = 0; k < numPixels; k++)
                    *pOut++ = pDesc->m_fill;
            }
        }
        namesSize += strlen(pDesc->m_name) + 1;
    }

    const uint64_t numSorted = p->field_10;
    if ((uint32_t)numSorted >= 2) {
        ScopedTempAllocator temp("", 0, "");
        const uint32_t bufferSize = (uint32_t)numSorted * (uint32_t)sizeof(Unk_ExrChannelFields);
        int32_t* istack = (int32_t*)new uint8_t[(uint64_t)(uint32_t)numSorted * sizeof(Unk_ExrChannelFields)];
        ExrSortChannels(pChannels, (uint32_t)numSorted, istack, bufferSize);
    }

    // chlist: per channel the name with its terminator, pixel type, pLinear, reserved (written
    // as 1) and y sampling (1), then a 0 byte.  The third word is written as 1 although EXR
    // reads it as pLinear + three reserved bytes, then x sampling: kept as compiled.
    const uint64_t chlistSize = namesSize + p->field_10 * 16 + 1;
    Unk_AllocContext chlistContext;
    chlistContext.field_00 = p->m_context;
    uint8_t* const pData = (uint8_t*)sub_0c811e0(chlistSize, &chlistContext);
    uint8_t* pCur = pData;
    for (uint64_t i = 0; i < p->field_10; i++) {
        const Unk_ExrChannelFields* ch = &((const Unk_ExrChannelFields*)p->field_08)[i];
        const char* name = ch->m_desc.m_name;
        const size_t len = strlen(name);
        memcpy(pCur, name, len + 1);
        *(uint32_t*)(pCur + len + 1)   = ch->m_desc.m_type;
        *(uint32_t*)(pCur + len + 5)   = ~(ch->m_desc.m_flags >> 2) & 1;
        *(uint32_t*)(pCur + len + 9)   = 1;
        *(uint32_t*)(pCur + len + 0xd) = 1;
        pCur += len + 0x11;
    }
    *pCur++ = 0;
    RECON_ASSERT(pCur - pData == chlistSize, "pCur - pData == chlistSize", kExrFile, "InitializeExrImage", 0x96);

    sub_0bb06d0(p, "channels", "chlist", pData, chlistSize, 1);
    const uint8_t compression = 0;
    sub_0bb06d0(p, "compression", "compression", &compression, 1, 0);
    Unk_ExrBox box;
    box.m_xMin = 0;
    box.m_yMin = 0;
    box.m_xMax = width - 1;
    box.m_yMax = height - 1;
    sub_0bb06d0(p, "dataWindow", "box2i", &box, sizeof(box), 0);
    sub_0bb06d0(p, "displayWindow", "box2i", &box, sizeof(box), 0);
    const uint8_t lineOrder = 0;
    sub_0bb06d0(p, "lineOrder", "lineOrder", &lineOrder, 1, 0);
    const float pixelAspectRatio = 1.0f;
    sub_0bb06d0(p, "pixelAspectRatio", "float", &pixelAspectRatio, 4, 0);
    const float screenWindowCenter[2] = { 0.0f, 0.0f };
    sub_0bb06d0(p, "screenWindowCenter", "v2f", screenWindowCenter, 8, 0);
    const float screenWindowWidth = 1.0f;
    sub_0bb06d0(p, "screenWindowWidth", "float", &screenWindowWidth, 4, 0);

    // UNRESOLVED: size of the text buffer (the stack slot at -0xc8 is shared with earlier locals).
    char gameInfo[128];
    const uint8_t* pIface = (const uint8_t*)g_1524a70.field_00;
    sub_06d42a0(gameInfo, "%s build %d", *(const char* const*)(pIface + 0x110), g_1524a70.field_c8);   // [V 0xbb04b5]
    sub_0bb0760(p, "NdiGameInfo", gameInfo);
    sub_0bb0760(p, "NdiUser", *(const char* const*)(pIface + 0x2f58));   // [V 0xbb0548]
    return true;
}

// @func 0x00bb06d0
// Appends an attribute; copies the data into the image's context unless flags bit 0 is set.
// False when the attribute array is missing or full (64).
bool sub_0bb06d0(Unk_ExrImage* p, const char* name, const char* type, const void* data,
                 uint64_t size, uint32_t flags)
{
    Unk_ExrAttribute* attrs = p->field_18;
    if (!attrs)
        return false;
    uint64_t n = p->field_20;
    if (n >= 0x40)
        return false;
    p->field_20 = n + 1;
    Unk_ExrAttribute* attr = &attrs[n];
    attr->m_name = name;
    attr->m_type = type;
    attr->m_size = size;
    attr->m_flags = flags;
    if (flags & 1) {
        attr->m_data = data;
    } else {
        Unk_AllocContext context;
        context.field_00 = p->m_context;
        void* copy = sub_0c811e0(size, &context);
        attr->m_data = copy;
        memcpy(copy, data, size);
    }
    return true;
}

// @func 0x00bb0760
// A "string" attribute (no terminator).  The copy is made before the capacity test, so it
// leaks when the attribute cannot be added (original behaviour).
bool sub_0bb0760(Unk_ExrImage* p, const char* name, const char* value)
{
    size_t len = strlen(value);
    Unk_AllocContext context;
    context.field_00 = p->m_context;
    void* copy = sub_0c811e0(len, &context);
    memcpy(copy, value, len);
    Unk_ExrAttribute* attrs = p->field_18;
    if (!attrs)
        return false;
    uint64_t n = p->field_20;
    if (n >= 0x40)
        return false;
    p->field_20 = n + 1;
    Unk_ExrAttribute* attr = &attrs[n];
    attr->m_name = name;
    attr->m_type = "string";
    attr->m_size = len;
    attr->m_flags = 1;
    attr->m_data = copy;
    return true;
}

static inline uint32_t ExrFloatBits(float f)
{
    uint32_t b;
    memcpy(&b, &f, 4);
    return b;
}
static inline float ExrBitsFloat(uint32_t b)
{
    float f;
    memcpy(&f, &b, 4);
    return f;
}
// Float to half by truncation: exponents <= 0x70 give 0, > 0x8e give infinity (no NaN, no
// denormals, no rounding) [V 0xbb0b40..0xbb0b89].
static inline uint16_t ExrFloatToHalf(uint32_t f)
{
    const uint32_t e = (f >> 23) & 0xff;
    uint32_t h = (((f << 3) & 0xfc000000) + ((f << 3) & 0x3ff0000) + 0x40000000) >> 16;
    if (e <= 0x70)
        h = 0;
    if (e > 0x8e)
        h = 0x7c00;
    return (uint16_t)(h | ((f >> 16) & 0x8000));
}
// Half to float bits: zero stays zero, otherwise rebias; magnitudes above 0x7bff also OR in
// 0x7f800000 [V 0xbb0c97..0xbb0cdb].
static inline uint32_t ExrHalfToFloatBits(int32_t h)
{
    const uint32_t m = h & 0x7fff;
    const uint32_t bits = m ? (m << 13) + 0x38000000 : 0;
    const uint32_t inf  = m > 0x7bff ? 0x7f800000 : 0;
    return ((uint32_t)(h << 16) & 0x80000000) | inf | bits;
}
// Source samples (the type argument): 0 int8, 1 uint8, 2 int16, 3 uint16, 4 int32, 5 uint32
// (normalised by 127, 255, 32767, 65535, 2^31, 2^32), 6 half, 7 float; others read as 0.
// Type names [I] from the loads (movsx / movzx byte, word, dword).
static inline float ExrNormalised(const uint8_t* src, int32_t type)
{
    switch (type) {
    case 0: return (float)*(const int8_t*)src / 127.0f;
    case 1: return (float)*src / 255.0f;
    case 2: return (float)*(const int16_t*)src / 32767.0f;
    case 3: return (float)*(const uint16_t*)src / 65535.0f;
    case 4: return (float)*(const int32_t*)src * (1.0f / 2147483648.0f);
    case 5: return (float)*(const uint32_t*)src * (1.0f / 4294967296.0f);
    }
    return 0.0f;
}
static inline uint16_t ExrSampleHalf(const uint8_t* src, int32_t type)
{
    switch (type) {
    case 0: case 1: case 2: case 3: case 4: case 5:
        return ExrFloatToHalf(ExrFloatBits(ExrNormalised(src, type)));
    case 6: return *(const uint16_t*)src;
    case 7: return ExrFloatToHalf(*(const uint32_t*)src);
    }
    return 0;
}
static inline uint32_t ExrSampleUint(const uint8_t* src, int32_t type)
{
    switch (type) {
    case 0: return (uint32_t)(int32_t)*(const int8_t*)src;
    case 1: return *src;
    case 2: return (uint32_t)(int32_t)*(const int16_t*)src;
    case 3: return *(const uint16_t*)src;
    case 4: case 5: return *(const uint32_t*)src;
    case 6: return (uint32_t)(ExrBitsFloat(ExrHalfToFloatBits(*(const int16_t*)src)) * 4294967296.0f);
    case 7: return (uint32_t)(*(const float*)src * 4294967296.0f);
    }
    return 0;
}
static inline float ExrSampleFloat(const uint8_t* src, int32_t type)
{
    switch (type) {
    case 0: case 1: case 2: case 3: case 4: case 5:
        return ExrNormalised(src, type);
    case 6: return ExrBitsFloat(ExrHalfToFloatBits(*(const int16_t*)src));
    case 7: return *(const float*)src;
    }
    return 0.0f;
}

// @func 0x00bb0800
// Copies a source rectangle into the channel `name`: x0/y0 is the origin in the image and x1/y1
// are used as the column and row counts (the source row pitch is x1 * xStride + yStride bytes;
// yStride is the padding after a row).  Each sample is converted to the channel's pixel type.
// False only when the channel does not exist; a rectangle outside the image returns true.
// Kept as compiled: x0..y1 are signed in the code [V js 0xbb0891, 0xbb08c4] (the header keeps
// uint32_t); a negative origin compares as a huge unsigned value against the width / height and
// returns at once, so the clipping of negative origins below never runs; after that clipping the
// row loop runs up to the clipped count, not origin + count; clipping on the right subtracts
// from the row padding instead of adding to it.  INFERRED: parameter meanings.
bool sub_0bb0800(Unk_ExrImage* p, const char* name, uint32_t x0, uint32_t y0, uint32_t x1,
                 uint32_t y1, const void* data, int32_t type, uint64_t xStride, uint64_t yStride)
{
    Unk_ExrChannelFields* const pChannels = (Unk_ExrChannelFields*)p->field_08;
    Unk_ExrChannelFields* ch = NULL;
    for (uint64_t i = 0; i < p->field_10; i++) {
        if (strcmp(pChannels[i].m_desc.m_name, name) == 0) {
            ch = &pChannels[i];
            break;
        }
    }
    if (!ch)
        return false;

    int32_t x = (int32_t)x0;
    int32_t y = (int32_t)y0;
    int32_t w = (int32_t)x1;
    int32_t h = (int32_t)y1;
    if (y + h < 0 || x + w < 0)
        return true;
    const uint64_t width  = ExrWidth(p);
    const uint64_t height = ExrHeight(p);
    if (y >= height || x >= width)
        return true;

    const uint8_t* src = (const uint8_t*)data;
    if (y < 0) {
        src += (int64_t)(-y) * ((int64_t)w * xStride + yStride);
        h += y;
        y = 0;
    }
    if (x < 0) {
        src += (int64_t)(-x) * xStride;
        w += x;
        x = 0;
    }
    if (h > height)
        h = (int32_t)height;
    if (w > width) {
        yStride += (width - w) * xStride;
        w = (int32_t)width;
    }

    switch (ch->m_desc.m_type) {
    case 0: {
        if (y >= h)
            return true;
        uint32_t* pRow = (uint32_t*)ch->m_data + (width * y + x);
        for (int64_t row = y; row < h; row++) {
            uint32_t* pDst = pRow;
            for (int64_t col = x; col < w; col++) {
                *pDst++ = ExrSampleUint(src, type);
                src += xStride;
            }
            src += yStride;
            pRow += width;
        }
        return true;
    }
    case 1: {
        if (y >= h)
            return true;
        uint16_t* pRow = (uint16_t*)ch->m_data + (width * y + x);
        for (int64_t row = y; row < h; row++) {
            uint16_t* pDst = pRow;
            for (int64_t col = x; col < w; col++) {
                *pDst++ = ExrSampleHalf(src, type);
                src += xStride;
            }
            src += yStride;
            pRow += width;
        }
        return true;
    }
    case 2: {
        if (y >= h)
            return true;
        float* pRow = (float*)ch->m_data + (width * y + x);
        for (int64_t row = y; row < h; row++) {
            float* pDst = pRow;
            for (int64_t col = x; col < w; col++) {
                *pDst++ = ExrSampleFloat(src, type);
                src += xStride;
            }
            src += yStride;
            pRow += width;
        }
        return true;
    }
    }
    return true;
}

// @func 0x00bb0f30
// A channel covering the whole image: (0, 0)..(field_28, field_30).
bool sub_0bb0f30(Unk_ExrImage* p, const char* name, const void* data, int32_t type,
                 uint64_t xStride, uint64_t yStride)
{
    return sub_0bb0800(p, name, 0, 0, p->field_28, p->field_30, data, type, xStride, yStride);
}

// @func 0x00bb0f70
// Returns 0; no callers (signature UNRESOLVED).
int sub_0bb0f70(void)
{
    return 0;
}

// @func 0x00bb0f80
// Writes the image as a scan-line OpenEXR file to `path` (caller
// CutsceneCaptureRenderSaveScreenshotBufferToDisk): magic and version 0x01312f76, 2; every
// attribute as name, type name, 32-bit size and data; a 0 byte; the table of line offsets; then
// one chunk per line (line number, byte count, then the line of each channel in order).  The
// header, the offset table and the line chunks are built in temporary-allocator memory, the
// lines in batches of as many as fit in the free temporary space.  False when the image has no
// attributes or channels or the file cannot be created.
bool sub_0bb0f80(Unk_ExrImage* p, const char* path)
{
    if (!p->field_18)
        return false;
    if (!p->field_08)
        return false;
    Unk_FileSystem* pFs = g_1524a70.field_28;
    int32_t fh;
    if (pFs->sub_0a489b0(path, &fh, 0x241, 0) > 0)
        return false;

    const uint64_t numAttrs = p->field_20;
    uint64_t nameLen[numAttrs];   // VLAs [V 0xbb0fec]
    uint64_t typeLen[numAttrs];
    uint64_t headerSize = 9;      // magic, version and the terminating 0
    for (uint64_t i = 0; i < p->field_20; i++) {
        const Unk_ExrAttribute* attr = &p->field_18[i];
        nameLen[i] = strlen(attr->m_name) + 1;
        typeLen[i] = strlen(attr->m_type) + 1;
        headerSize += typeLen[i] + nameLen[i] + attr->m_size + 4;
    }

    {
        ScopedTempAllocator temp("", 0, "");
        uint8_t* pHeader = new uint8_t[headerSize];
        *(uint64_t*)pHeader = 0x201312f76ull;
        uint8_t* pOut = pHeader + 8;
        for (uint64_t i = 0; i < p->field_20; i++) {
            const Unk_ExrAttribute* attr = &p->field_18[i];
            const uint64_t nLen = nameLen[i];
            const uint64_t tLen = typeLen[i];
            const uint32_t size = (uint32_t)attr->m_size;
            memcpy(pOut, attr->m_name, nLen);
            pOut += nLen;
            memcpy(pOut, attr->m_type, tLen);
            *(uint32_t*)(pOut + tLen) = size;
            pOut += tLen + 4;
            memcpy(pOut, attr->m_data, attr->m_size);
            pOut += attr->m_size;
        }
        *pOut = 0;
        pFs->sub_0a48d30(fh, pHeader, headerSize, 0);
    }

    const Unk_ExrChannelFields* pChannels = (const Unk_ExrChannelFields*)p->field_08;
    uint64_t lineBytes;
    uint64_t chunkSize;
    {
        ScopedTempAllocator temp("", 0, "");
        lineBytes = 0;
        for (uint64_t c = 0; c < p->field_10; c++)
            lineBytes += pChannels[c].m_pixelSize * ExrWidth(p);
        const uint64_t height = ExrHeight(p);
        uint64_t* pOffsets = new uint64_t[height];
        chunkSize = lineBytes + 8;
        for (uint64_t y = 0; y < height; y++)
            pOffsets[y] = headerSize + height * 8 + y * chunkSize;
        pFs->sub_0a48d30(fh, pOffsets, height * 8, 0);
    }

    {
        ScopedTempAllocator temp("", 0, "");
        const uint64_t linesPerBatch = sub_0c79830(&temp) / chunkSize;
        uint8_t* pBatch = new uint8_t[linesPerBatch * chunkSize];
        for (uint64_t y = 0; y < ExrHeight(p); y += linesPerBatch) {
            const uint64_t count = (y + linesPerBatch < ExrHeight(p)) ? linesPerBatch : ExrHeight(p) - y;
            uint8_t* pOut = pBatch;
            for (uint64_t k = 0; k < count; k++) {
                const uint64_t line = k + y;
                *(uint32_t*)pOut       = (uint32_t)line;
                *(uint32_t*)(pOut + 4) = (uint32_t)lineBytes;
                pOut += 8;
                for (uint64_t c = 0; c < p->field_10; c++) {
                    const uint64_t n = ExrWidth(p) * pChannels[c].m_pixelSize;
                    memcpy(pOut, (const uint8_t*)pChannels[c].m_data + n * line, n);
                    pOut += n;
                }
            }
            pFs->sub_0a48d30(fh, pBatch, count * chunkSize, 0);
        }
    }
    pFs->sub_0a48ab0(fh);
    return true;
}
