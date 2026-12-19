// Reconstruction of TU 1400 (0xbfdfa0..0xc00f4d, 53 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/bitstream.cpp
//
// A bit stream over a caller-owned buffer (Unk_BitStream in unk/ndlib-util.h): bits
// are packed MSB first; reads and writes share the m_numBits cursor.  Values wider
// than 8 bits are split into byte-sized WriteBits8 / ReadBits8 steps, most
// significant byte first; 64-bit values are written low dword first.  On top of that
// sit typed writers / readers (bool, s8/u8, s16/u16, s32/u32, float, IEEE half,
// u64, raw bit buffers) and game-specific compressors: positions (18/17/18-bit fixed
// point, 1/512 and 1/256 units, raw floats outside +-255/127), quaternions (13 bits
// per component, omitted when |c| <= 1e-4), xyz * 255 as int16, and an 11-bit time in
// 1/150 units unwrapped against the current frame clock.  Callers are mostly network
// code (NetConnectionSend / NetConnectionReceive) and animation commands
// (FillAnimCmdBitStream).
//
// Names with evidence: WriteBits8 / ReadBits8 (assert function names); the member
// names m_numBits / m_maxBits (assert expressions).  The lead had named 0xbfe560
// "ReadBits8"; that string comes from the inlined ReadBits8 inside it, and the
// stand-alone ReadBits8 is 0xbfe3d0, so 0xbfe560 keeps a placeholder here.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"
#include "unk/ndlib-util.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/bitstream.cpp";

// @func 0x00bfdfa0 sym=_ZL11sub_0bfdfa0PcmPKcz

// @func 0x00bfe060 sym=_ZL11sub_0bfe060PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bfdfa0, sub_0bfe060)

// @func 0x00bfe180 sym=_ZN13Unk_BitStreamC2Ev
Unk_BitStream::Unk_BitStream()
{
    m_data = NULL;
    m_numBits = 0;
    m_maxBits = 0;
    field_10 = 0;
}

// @func 0x00bfe190
// Init over `bytes` bytes of `data` (the next three functions are identical copies,
// UNRESOLVED which overloads they are).
void Unk_BitStream::sub_0bfe190(void *data, uint32_t bytes)
{
    m_data = (uint8_t *)data;
    m_maxBits = bytes * 8;
    m_numBits = 0;
    field_10 = 0;
}

// @func 0x00bfe1b0
void Unk_BitStream::sub_0bfe1b0(void *data, uint32_t bytes)
{
    m_data = (uint8_t *)data;
    m_maxBits = bytes * 8;
    m_numBits = 0;
    field_10 = 0;
}

// @func 0x00bfe1d0
void Unk_BitStream::sub_0bfe1d0(const void *data, uint32_t bytes)
{
    m_data = (uint8_t *)data;
    m_maxBits = bytes * 8;
    m_numBits = 0;
    field_10 = 0;
}

// @func 0x00bfe1f0
void Unk_BitStream::sub_0bfe1f0(const void *data, uint32_t bytes)
{
    m_data = (uint8_t *)data;
    m_maxBits = bytes * 8;
    m_numBits = 0;
    field_10 = 0;
}

// @func 0x00bfe210
void Unk_BitStream::sub_0bfe210()
{
    m_numBits = 0;
}

// @func 0x00bfe220
// Zeroes the bytes written so far and rewinds.
void Unk_BitStream::sub_0bfe220()
{
    memset(m_data, 0, (m_numBits + 7) >> 3);
    field_10 = 0;
    m_numBits = 0;
}

// @func 0x00bfe260
uint32_t Unk_BitStream::sub_0bfe260() const
{
    return (m_numBits + 7) >> 3;
}

// @func 0x00bfe270
uint32_t Unk_BitStream::sub_0bfe270() const
{
    return m_numBits;
}

// @func 0x00bfe280
void Unk_BitStream::sub_0bfe280(uint32_t numBits)
{
    m_numBits = numBits;
}

// @func 0x00bfe290
uint32_t Unk_BitStream::sub_0bfe290() const
{
    return m_numBits;
}

// @func 0x00bfe2a0
void Unk_BitStream::sub_0bfe2a0()
{
}

// @func 0x00bfe2b0
void Unk_BitStream::sub_0bfe2b0()
{
}

// @func 0x00bfe2c0
// WriteBits8: appends the low `bits` (1..8) bits of `value`.  With `check` and
// bits < 8 the value range is asserted.  Execution continues after a failed assert.
void Unk_BitStream::WriteBits8(uint8_t value, int32_t bits, bool check)
{
    if (check && bits <= 7 && value >= (1 << bits))
        RECON_ASSERT_FAIL("value < (1 << bits)", kThisFile, "WriteBits8", "", 0x70);
    const uint32_t byteIndex = m_numBits >> 3;
    const uint32_t bitOffset = m_numBits & 7;
    const uint32_t avail = 8 - bitOffset;
    const uint8_t v = (uint8_t)(value << (8 - bits));
    m_data[byteIndex] = (uint8_t)((m_data[byteIndex] & (0xff << avail)) | (v >> bitOffset));
    if (avail < (uint32_t)bits)
        m_data[byteIndex + 1] = (uint8_t)(v << avail);
    m_numBits += bits;
    RECON_ASSERT(m_maxBits >= m_numBits, "m_maxBits >= m_numBits", kThisFile, "WriteBits8", 0x86);
}

// @func 0x00bfe3d0
// ReadBits8: returns the next `bits` (1..8) bits.  No callers (inlined elsewhere).
uint8_t Unk_BitStream::ReadBits8(int32_t bits)
{
    const uint32_t byteIndex = m_numBits >> 3;
    const uint32_t bitOffset = m_numBits & 7;
    const uint32_t avail = 8 - bitOffset;
    uint32_t v = (uint32_t)(uint8_t)(m_data[byteIndex] << bitOffset) >> (8 - bits);
    if (avail < (uint32_t)bits)
        v |= (uint32_t)m_data[byteIndex + 1] >> ((8 - bits) + avail);
    m_numBits += bits;
    RECON_ASSERTF(m_maxBits >= m_numBits, "m_maxBits >= m_numBits", kThisFile, "ReadBits8", 0x9b,
                  "NumBits %d exceeds MaxBits %d", m_numBits, m_maxBits);
    return (uint8_t)v;
}

// @func 0x00bfe4b0
// Writes the low `bits` (0..32) bits of `value`, most significant byte first.
void Unk_BitStream::sub_0bfe4b0(uint32_t value, int32_t bits, bool check)
{
    if (bits > 24) {
        WriteBits8((uint8_t)(value >> 24), bits - 24, check);
        bits = 24;
    }
    if (bits > 16) {
        WriteBits8((uint8_t)(value >> 16), bits - 16, check);
        bits = 16;
    }
    if (bits > 8) {
        WriteBits8((uint8_t)(value >> 8), bits - 8, check);
        bits = 8;
    }
    if (bits > 0)
        WriteBits8((uint8_t)value, bits, check);
}

// @func 0x00bfe560
// Reads `bits` (0..32) bits, most significant byte first (ReadBits8 inlined).
// Name: the lead's "ReadBits8" (string-evidence) is the inlined callee's assert text.
uint32_t Unk_BitStream::sub_0bfe560(int32_t bits)
{
    uint32_t result = 0;
    for (int32_t shift = 24; shift >= 0; shift -= 8) {
        if (bits > shift) {
            result |= (uint32_t)ReadBits8(bits - shift) << shift;
            bits = shift;
        }
    }
    return result;
}

// @func 0x00bfe6b0
void Unk_BitStream::sub_0bfe6b0(bool v)
{
    WriteBits8(v, 1, false);
}

// @func 0x00bfe770
void Unk_BitStream::sub_0bfe770(uint8_t v)
{
    WriteBits8(v, 8, false);
}

// @func 0x00bfe810
void Unk_BitStream::sub_0bfe810(int8_t v)
{
    WriteBits8((uint8_t)v, 8, false);
}

// @func 0x00bfe8b0
void Unk_BitStream::sub_0bfe8b0(uint16_t v)
{
    WriteBits8((uint8_t)(v >> 8), 8, false);
    WriteBits8((uint8_t)v, 8, false);
}

// @func 0x00bfe9f0
void Unk_BitStream::sub_0bfe9f0(int16_t v)
{
    const uint16_t u = (uint16_t)v;
    WriteBits8((uint8_t)(u >> 8), 8, false);
    WriteBits8((uint8_t)u, 8, false);
}

static inline void WriteU32Bytes(Unk_BitStream *s, uint32_t u)
{
    s->WriteBits8((uint8_t)(u >> 24), 8, false);
    s->WriteBits8((uint8_t)(u >> 16), 8, false);
    s->WriteBits8((uint8_t)(u >> 8), 8, false);
    s->WriteBits8((uint8_t)u, 8, false);
}

// @func 0x00bfeb40
void Unk_BitStream::sub_0bfeb40(uint32_t v)
{
    WriteU32Bytes(this, v);
}

// @func 0x00bfedb0
void Unk_BitStream::sub_0bfedb0(int32_t v)
{
    WriteU32Bytes(this, (uint32_t)v);
}

// @func 0x00bff020
// Writes the float's bit pattern.
void Unk_BitStream::sub_0bff020(float v)
{
    uint32_t u;
    memcpy(&u, &v, 4);
    WriteU32Bytes(this, u);
}

// @func 0x00bff290
// Writes `v` as an IEEE half: exponents <= 0x70 flush to (signed) zero, exponents
// above 0x8e become infinity, mantissas are truncated.  NaN becomes infinity.
void Unk_BitStream::sub_0bff290(float v)
{
    uint32_t x;
    memcpy(&x, &v, 4);
    const uint32_t e = (x >> 23) & 0xff;
    const uint32_t sign = (x >> 16) & 0x8000;
    uint32_t h = (e > 0x70) ? (((x << 3) & 0xffff0000u) + 0x40000000u) >> 16 : 0;
    if (e > 0x8e)
        h = 0x7c00;
    sub_0bfe9f0((int16_t)(h | sign));
}

// @func 0x00bff2f0
// Writes `bits` bits from a byte buffer: whole bytes, then the top bits of the last.
void Unk_BitStream::sub_0bff2f0(const uint8_t *src, int32_t bits)
{
    int32_t i = 0;
    for (; bits >= 8; bits -= 8)
        WriteBits8(src[i++], 8, false);
    if (bits > 0)
        WriteBits8((uint8_t)(src[i] >> (8 - bits)), bits, true);
}

// @func 0x00bff440
// 64-bit value, low dword first.
void Unk_BitStream::sub_0bff440(uint64_t v)
{
    WriteU32Bytes(this, (uint32_t)v);
    WriteU32Bytes(this, (uint32_t)(v >> 32));
}

// @func 0x00bff910
void Unk_BitStream::sub_0bff910(const int32_t *v)
{
    sub_0bfedb0(*v);
}

// @func 0x00bff920
void Unk_BitStream::sub_0bff920(bool *out)
{
    *out = sub_0bfe560(1) != 0;
}

// @func 0x00bff940
void Unk_BitStream::sub_0bff940(uint8_t *out)
{
    *out = (uint8_t)sub_0bfe560(8);
}

// @func 0x00bff960
void Unk_BitStream::sub_0bff960(int8_t *out)
{
    *out = (int8_t)sub_0bfe560(8);
}

// @func 0x00bff980
void Unk_BitStream::sub_0bff980(uint16_t *out)
{
    *out = (uint16_t)sub_0bfe560(16);
}

// @func 0x00bff9a0
void Unk_BitStream::sub_0bff9a0(int16_t *out)
{
    *out = (int16_t)sub_0bfe560(16);
}

// @func 0x00bff9c0
void Unk_BitStream::sub_0bff9c0(uint32_t *out)
{
    *out = sub_0bfe560(32);
}

// @func 0x00bff9e0
void Unk_BitStream::sub_0bff9e0(int32_t *out)
{
    *out = (int32_t)sub_0bfe560(32);
}

// @func 0x00bffa00
void Unk_BitStream::sub_0bffa00(float *out)
{
    uint32_t u = sub_0bfe560(32);
    memcpy(out, &u, 4);
}

// @func 0x00bffa20
// IEEE half to float.  Zero exponent+mantissa gives (signed) zero; values above
// 0x7bff OR the infinity pattern into the rebased bits (as compiled, no special case
// for denormals or NaN).
void Unk_BitStream::sub_0bffa20(float *out)
{
    const uint32_t h = sub_0bfe560(16);
    const uint32_t em = h & 0x7fff;
    const uint32_t mag = em ? (em << 13) + 0x38000000u : 0;
    const uint32_t inf = em > 0x7bff ? 0x7f800000u : 0;
    const uint32_t u = ((h << 16) & 0x80000000u) | inf | mag;
    memcpy(out, &u, 4);
}

// @func 0x00bffa80
void Unk_BitStream::sub_0bffa80(uint64_t *out)
{
    uint32_t lo = sub_0bfe560(32);
    uint32_t hi = sub_0bfe560(32);
    *out = (uint64_t)lo | ((uint64_t)hi << 32);
}

// @func 0x00bffad0
// Reads `bits` bits into a byte buffer; a partial last byte is left-aligned.
void Unk_BitStream::sub_0bffad0(uint8_t *dst, int32_t bits)
{
    int32_t i = 0;
    for (; bits >= 8; bits -= 8)
        dst[i++] = (uint8_t)sub_0bfe560(8);
    if (bits != 0)
        dst[i] = (uint8_t)(sub_0bfe560(bits) << (8 - bits));
}

// @func 0x00bffb70
void Unk_BitStream::sub_0bffb70(uint32_t *out)
{
    *out = sub_0bfe560(32);
}

// Quaternion component: one presence bit, then (c + 1) * 4095 in 13 bits.
static inline void WriteQuatComponent(Unk_BitStream *s, float c)
{
    const bool present = __builtin_fabsf(c) > 1.0e-4f;
    s->sub_0bfe6b0(present);
    if (present)
        s->sub_0bfe4b0((uint16_t)(int32_t)((c + 1.0f) * 4095.0f), 13, false);
}

// @func 0x00bffb90
// Compressed position (sub_0c00250) and quaternion.
void Unk_BitStream::sub_0bffb90(const Unk_PosRot *v)
{
    sub_0c00250(Unk_Vec4(_mm_loadu_ps(v->pos)));
    WriteQuatComponent(this, v->rot[0]);
    WriteQuatComponent(this, v->rot[1]);
    WriteQuatComponent(this, v->rot[2]);
    WriteQuatComponent(this, v->rot[3]);
}

// @func 0x00c00250
// Position: flag 0 and 18/17/18-bit fixed point (x, z in 1/512, y in 1/256) when
// |x| < 255, |y| < 127 and |z| < 255; otherwise flag 1 and three raw floats.
void Unk_BitStream::sub_0c00250(const Unk_Vec4 &pos)
{
    float p[4];
    _mm_storeu_ps(p, pos.m);
    if (__builtin_fabsf(p[0]) >= 255.0f || __builtin_fabsf(p[1]) >= 127.0f ||
        __builtin_fabsf(p[2]) >= 255.0f) {
        sub_0bfe6b0(true);
        sub_0bff020(p[0]);
        sub_0bff020(p[1]);
        sub_0bff020(p[2]);
        return;
    }
    sub_0bfe6b0(false);
    sub_0bfe4b0((uint32_t)(int32_t)(p[0] * 512.0f), 18, false);
    sub_0bfe4b0((uint32_t)(int32_t)(p[1] * 256.0f), 17, false);
    sub_0bfe4b0((uint32_t)(int32_t)(p[2] * 512.0f), 18, false);
}

// Inverse of sub_0c00250.  w is set to y (as compiled: the vector is built from
// x, y, z with y repeated in the last lane).
static inline __m128 ReadPosition(Unk_BitStream *s)
{
    if (s->sub_0bfe560(1)) {
        uint32_t x = s->sub_0bfe560(32);
        uint32_t y = s->sub_0bfe560(32);
        uint32_t z = s->sub_0bfe560(32);
        __m128i v = _mm_setr_epi32((int)x, (int)y, (int)z, (int)y);
        return _mm_castsi128_ps(v);
    }
    int32_t x = (int32_t)(s->sub_0bfe560(18) << 14) >> 14;
    int32_t y = (int32_t)(s->sub_0bfe560(17) << 15) >> 15;
    int32_t z = (int32_t)(s->sub_0bfe560(18) << 14) >> 14;
    float fy = (float)y * (1.0f / 256.0f);
    return _mm_setr_ps((float)x * (1.0f / 512.0f), fy, (float)z * (1.0f / 512.0f), fy);
}

static inline float ReadQuatComponent(Unk_BitStream *s)
{
    float v = 4095.0f;
    if (s->sub_0bfe560(1))
        v = (float)s->sub_0bfe560(13);
    return v;
}

// @func 0x00c008c0
// Reads what sub_0bffb90 writes; the quaternion is renormalised (rsqrt + one
// Newton step).
void Unk_BitStream::sub_0c008c0(Unk_PosRot *out)
{
    _mm_storeu_ps(out->pos, ReadPosition(this));
    float a = ReadQuatComponent(this);
    float b = ReadQuatComponent(this);
    float c = ReadQuatComponent(this);
    float d = ReadQuatComponent(this);
    __m128 q = _mm_setr_ps(a / 4095.0f + -1.0f, b / 4095.0f + -1.0f,
                           c / 4095.0f + -1.0f, d / 4095.0f + -1.0f);
    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    _mm_storeu_ps(out->rot, q);
}

// @func 0x00c00b40
void Unk_BitStream::sub_0c00b40(Unk_Vec4 *out)
{
    out->m = ReadPosition(this);
}

// @func 0x00c00c40
// x, y, z * 255 truncated to int16.
void Unk_BitStream::sub_0c00c40(const Unk_Vec4 &v)
{
    float p[4];
    _mm_storeu_ps(p, v.m);
    sub_0bfe9f0((int16_t)(int32_t)(p[0] * 255.0f));
    sub_0bfe9f0((int16_t)(int32_t)(p[1] * 255.0f));
    sub_0bfe9f0((int16_t)(int32_t)(p[2] * 255.0f));
}

// @func 0x00c00cb0
// Inverse of sub_0c00c40; w is kept.
void Unk_BitStream::sub_0c00cb0(Unk_Vec4 *out)
{
    int16_t x = (int16_t)sub_0bfe560(16);
    int16_t y = (int16_t)sub_0bfe560(16);
    int16_t z = (int16_t)sub_0bfe560(16);
    float p[4];
    _mm_storeu_ps(p, out->m);
    p[0] = (float)x / 255.0f;
    p[1] = (float)y / 255.0f;
    p[2] = (float)z / 255.0f;
    out->m = _mm_loadu_ps(p);
}

// @func 0x00c00d40
void Unk_BitStream::sub_0c00d40(uint32_t v)
{
    sub_0bfeb40(v);
}

// @func 0x00c00d50
void Unk_BitStream::sub_0c00d50(uint32_t *out)
{
    *out = sub_0bfe560(32);
}

// @func 0x00c00d70
// Time in 1/150 units, low 11 bits (no range check).
void Unk_BitStream::sub_0c00d70(float t)
{
    sub_0bfe4b0((uint32_t)(t * 150.0f), 11, false);
}

// @func 0x00c00ed0
// Inverse of sub_0c00d70: the 11-bit value (period 2048/150) is moved forward by whole
// periods until it is within half a period (1024/150) of the current time, taken as
// the int at +0x250 of g_1524a70.field_18 divided by 300.  UNRESOLVED: that field's
// meaning (a frame / tick counter at 300 Hz [I]).
void Unk_BitStream::sub_0c00ed0(float *out)
{
    float t = (float)sub_0bfe560(11) / 150.0f;
    *out = t;
    const int32_t ticks = *(const int32_t *)((const uint8_t *)g_1524a70.field_18 + 0x250);
    const float now = (float)ticks / 300.0f;
    if (now - t > 6.826666831970215f) {
        do
            t += 13.65333366394043f;
        while (now - t > 6.826666831970215f);
        *out = t;
    }
}
