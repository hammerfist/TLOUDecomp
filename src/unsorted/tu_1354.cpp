// Reconstruction of TU 1354 (0xba63b0..0xba6be7, 12 functions): an OpenEXR file writer for 16-bit
// float images (header and scan lines).
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  It lies between TU 1353 and TU 1355, neither of
// which has a path; ndlib/render/util/screen-shot-tga.cpp is TU 1357.  db/curated/tu_modules.csv
// gives ndlib/render/util (neighbour interpolation).  The file name stays tu_1354.cpp
// (src/unsorted/AGENTS.md).  The attribute names written below ("channels", "chlist",
// "dataWindow", ...) are the standard OpenEXR header names [V string stores 0xba66e0].
// TU 1362 is ndlib/render/util/exr-image.cpp, eight TUs away; nothing ties this TU to that
// path, so it is not used.
//
// What the code does [V]: screen-shot.cpp (DumpFloat16Image) calls sub_0ba66e0 for the header and
// sub_0ba6a30 for each scan line.  The first argument is a channel mask, not a compression mode
// (render.h calls it 'compression'): bits 8 / 4 / 2 / 1 are channels A / B / G / R of the RGBA
// half pixel, bits 0x20 / 0x40 are U / V and bit 0x10 is Z.  sub_0ba6690 counts bits 0..6 of the
// mask.  The eight small functions have no callers; they are out-of-line copies of the channel,
// box2i and v2f helpers that the two writers inline [I].
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/render.h"    // sub_0ba66e0, sub_0ba6a30 (screen-shot.cpp section)
#include "unk/nd-tu-statics.h"

// @func 0x00ba63b0 sym=_ZL11sub_0ba63b0PcmPKcz
// @func 0x00ba6470 sym=_ZL11sub_0ba6470PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba63b0, sub_0ba6470)

// OpenEXR chlist entry fields (after the name), box2i and v2f; file-local [V field order].
struct Unk_T1354Channel
{
    int32_t  m_type;      // +0x00 pixel type (1 = half)
    int32_t  m_xSamp;     // +0x04
    int32_t  m_ySamp;     // +0x08
    uint32_t m_pLinear;   // +0x0c written right after m_type (with the reserved bytes)
};
struct Unk_T1354Box2i
{
    int32_t m_xMin, m_yMin, m_xMax, m_yMax;
};
struct Unk_T1354V2f
{
    float m_x, m_y;
};

// Appends one 4-byte field at the write cursor and advances it.  The store is a byte copy:
// the cursor is reloaded after every store and the next field is read only after the
// cursor update, so the stores may alias both [V 0xba65a7, 0xba65b1].
static inline void T1354_Write4(uint32_t** pp, uint32_t value)
{
    memcpy(*pp, &value, 4);
    ++*pp;
}

// @func 0x00ba6590
void sub_0ba6590(Unk_T1354Channel* c, int32_t type, int32_t xSamp, int32_t ySamp, bool pLinear)
{
    c->m_type = type;
    c->m_xSamp = xSamp;
    c->m_ySamp = ySamp;
    c->m_pLinear = pLinear;
}

// @func 0x00ba65a0
// Writes the channel fields in file order: type, pLinear (+ reserved), xSampling, ySampling.
void sub_0ba65a0(const Unk_T1354Channel* c, uint32_t** pp)
{
    T1354_Write4(pp, (uint32_t)c->m_type);
    T1354_Write4(pp, (uint32_t)c->m_pLinear);
    T1354_Write4(pp, (uint32_t)c->m_xSamp);
    T1354_Write4(pp, (uint32_t)c->m_ySamp);
}

// @func 0x00ba65e0
bool sub_0ba65e0(const Unk_T1354Channel* a, const Unk_T1354Channel* b)
{
    return a->m_type == b->m_type && a->m_xSamp == b->m_xSamp && a->m_ySamp == b->m_ySamp &&
           a->m_pLinear == b->m_pLinear;
}

// @func 0x00ba6610
void sub_0ba6610(Unk_T1354Box2i* b, int32_t xMin, int32_t yMin, int32_t xMax, int32_t yMax)
{
    b->m_xMin = xMin;
    b->m_yMin = yMin;
    b->m_xMax = xMax;
    b->m_yMax = yMax;
}

// @func 0x00ba6620
void sub_0ba6620(const Unk_T1354Box2i* b, uint32_t** pp)
{
    T1354_Write4(pp, (uint32_t)b->m_xMin);
    T1354_Write4(pp, (uint32_t)b->m_yMin);
    T1354_Write4(pp, (uint32_t)b->m_xMax);
    T1354_Write4(pp, (uint32_t)b->m_yMax);
}

// @func 0x00ba6660
void sub_0ba6660(Unk_T1354V2f* v, float x, float y)
{
    v->m_x = x;
    v->m_y = y;
}

// @func 0x00ba6670
void sub_0ba6670(const Unk_T1354V2f* v, uint32_t** pp)
{
    T1354_Write4(pp, *(const uint32_t*)&v->m_x);
    T1354_Write4(pp, *(const uint32_t*)&v->m_y);
}

// @func 0x00ba6690
// Number of channels: set bits among bits 0..6 of the mask.
uint32_t sub_0ba6690(uint32_t mask)
{
    return (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1) + ((mask >> 3) & 1) + ((mask >> 4) & 1) +
           ((mask >> 5) & 1) + ((mask >> 6) & 1);
}

// Byte writers used by the header (inlined stores in the image).
static inline uint8_t* Exr_Bytes(uint8_t* p, const void* data, size_t size)
{
    memcpy(p, data, size);
    return p + size;
}
static inline uint8_t* Exr_U32(uint8_t* p, uint32_t v)
{
    memcpy(p, &v, 4);
    return p + 4;
}
static inline uint8_t* Exr_F32(uint8_t* p, float v)
{
    memcpy(p, &v, 4);
    return p + 4;
}
// One chlist entry: one-letter name, then the channel {half, linear 0, sampling 1 x 1}
// [V 16 bytes at 0x1186910].
static inline uint8_t* Exr_Channel(uint8_t* p, char name)
{
    *p++ = (uint8_t)name;
    *p++ = 0;
    p = Exr_U32(p, 1);
    p = Exr_U32(p, 0);
    p = Exr_U32(p, 1);
    return Exr_U32(p, 1);
}
static inline uint8_t* Exr_Box2i(uint8_t* p, const char* name, int32_t w, int32_t h)
{
    p = Exr_Bytes(p, name, strlen(name) + 1);
    p = Exr_Bytes(p, "box2i", 6);
    p = Exr_U32(p, 0x10);
    p = Exr_U32(p, 0);
    p = Exr_U32(p, 0);
    p = Exr_U32(p, (uint32_t)(w - 1));
    return Exr_U32(p, (uint32_t)(h - 1));
}

// @func 0x00ba66e0
// Header: magic and version 2, the channel list of the mask (A, B, G, R, U, V, Z order),
// compression 0 (none), data and display windows 0..width-1 x 0..height-1, line order 0,
// pixel aspect ratio 1, screen window centre (0, 0) and width 1, then the offset table of
// 'height' 64-bit scan-line offsets (header size + 8 * height, step 8 + 2 * width * channels).
// Returns the bytes written.
uint32_t sub_0ba66e0(int32_t compression, uint32_t width, uint32_t height, uint8_t* pOut)
{
    const uint32_t mask = (uint32_t)compression;
    uint8_t* p = pOut;
    p = Exr_U32(p, 0x1312f76);
    p = Exr_U32(p, 2);
    p = Exr_Bytes(p, "channels", 9);
    p = Exr_Bytes(p, "chlist", 7);
    uint8_t* pSize = p;
    p += 4;
    if (mask & 8)
        p = Exr_Channel(p, 'A');
    if (mask & 4)
        p = Exr_Channel(p, 'B');
    if (mask & 2)
        p = Exr_Channel(p, 'G');
    if (mask & 1)
        p = Exr_Channel(p, 'R');
    if (mask & 0x20)
        p = Exr_Channel(p, 'U');
    if (mask & 0x40)
        p = Exr_Channel(p, 'V');
    if (mask & 0x10)
        p = Exr_Channel(p, 'Z');
    *p++ = 0;
    Exr_U32(pSize, (uint32_t)(p - (pSize + 4)));

    p = Exr_Bytes(p, "compression", 12);
    p = Exr_Bytes(p, "compression", 12);
    p = Exr_U32(p, 1);
    *p++ = 0;
    p = Exr_Box2i(p, "dataWindow", (int32_t)width, (int32_t)height);
    p = Exr_Box2i(p, "displayWindow", (int32_t)width, (int32_t)height);
    p = Exr_Bytes(p, "lineOrder", 10);
    p = Exr_Bytes(p, "lineOrder", 10);
    p = Exr_U32(p, 1);
    *p++ = 0;
    p = Exr_Bytes(p, "pixelAspectRatio", 17);
    p = Exr_Bytes(p, "float", 6);
    p = Exr_U32(p, 4);
    p = Exr_F32(p, 1.0f);
    p = Exr_Bytes(p, "screenWindowCenter", 19);
    p = Exr_Bytes(p, "v2f", 4);
    p = Exr_U32(p, 8);
    p = Exr_F32(p, 0.0f);
    p = Exr_F32(p, 0.0f);
    p = Exr_Bytes(p, "screenWindowWidth", 18);
    p = Exr_Bytes(p, "float", 6);
    p = Exr_U32(p, 4);
    p = Exr_F32(p, 1.0f);
    *p++ = 0;

    uint32_t offset = (uint32_t)(p - pOut) + height * 8;
    const uint32_t step = width * sub_0ba6690(mask) * 2 + 8;
    for (uint32_t y = 0; y < height; y++) {
        const uint64_t o = offset;
        memcpy(p, &o, 8);
        p += 8;
        offset += step;
    }
    return (uint32_t)(p - pOut);
}

// @func 0x00ba6a30
// One scan line: y, the data size (2 * width * channels), then each channel's half values for
// the whole line, in A, B, G, R, U, V, Z order.  A / B / G / R are read from pRow (8-byte RGBA
// half pixels, A at +6 .. R at +0); U / V from the last argument used as a pointer (+0 / +2,
// 8-byte stride); Z again from pRow +6 [V 0xba6bbd].  Returns the bytes written.
// screen-shot.cpp passes a row offset (render.h names it rowOffset) where a pointer is read; only
// mask bits 0x20 / 0x40 read it.
uint32_t sub_0ba6a30(int32_t compression, uint32_t y, uint32_t width, uint8_t* pOut, const uint8_t* pRow,
                     uint64_t rowOffset)
{
    const uint32_t mask = (uint32_t)compression;
    const uint8_t* pUv = (const uint8_t*)rowOffset;
    uint32_t* pHead = (uint32_t*)pOut;
    pHead[0] = y;
    pHead[1] = sub_0ba6690(mask) * width * 2;
    uint16_t* o = (uint16_t*)(pOut + 8);
    if (mask & 8)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pRow + i * 8 + 6);
    if (mask & 4)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pRow + i * 8 + 4);
    if (mask & 2)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pRow + i * 8 + 2);
    if (mask & 1)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pRow + i * 8);
    if (mask & 0x20)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pUv + i * 8);
    if (mask & 0x40)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pUv + i * 8 + 2);
    if (mask & 0x10)
        for (uint32_t i = 0; i < width; i++)
            *o++ = *(const uint16_t*)(pRow + i * 8 + 6);
    return (uint32_t)((uint8_t*)o - pOut);
}
