// net-drm.cpp
//
// TU 1029 (0x997840..0x997d4b, 9 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-drm.cpp
//
// Network payload protection: NetCryptAndSign [N] pads the payload to a multiple of 8
// bytes with room for a 20-byte HMAC (sub_09ad850, keyed with a 64-byte key) of
// everything before it, then encrypts every 8-byte block (big-endian word pair) with the
// block cipher of TU 1050 (context g_15247c0, set up with a 20-byte key).
// NetDecryptAndVerify [N] reverses it and returns the payload length, or -1 when the
// HMAC does not match.
//
// The two keys are data in the image (0x114fb3f, 64 bytes; 0x114fb80, 20 bytes).  They
// are deliberately NOT reproduced in this repository (LEGAL.md: no keys); the source
// refers to them as external symbols.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT

#include <stdint.h>
#include <string.h>

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-drm.cpp";

extern const char g_114fb3f[];   // 64-byte HMAC key (not reproduced)
extern const char g_114fb80[];   // 20-byte cipher key (not reproduced)

// TU 1050 / 1051 (cipher and HMAC; names UNRESOLVED).
struct Unk_BlockCipher;
extern Unk_BlockCipher* g_15247c0;
void sub_09ad630(Unk_BlockCipher* p);                                 // reset
void sub_09ad230(Unk_BlockCipher* p, const char* key, U32 keyLen);    // set key
void sub_09ad130(Unk_BlockCipher* p, U32* pLeft, U32* pRight);        // encrypt one block
void sub_09ad1b0(Unk_BlockCipher* p, U32* pLeft, U32* pRight);        // decrypt one block
void sub_09ad850(const char* key, U32 keyLen, const void* pData, U32 dataLen, U8 digest[20]);   // HMAC

enum { kDigestSize = 20 };

static inline U32 Unk_LoadBE(const U8* p) { return __builtin_bswap32(*(const U32*)p); }
static inline void Unk_StoreBE(U8* p, U32 v) { *(U32*)p = __builtin_bswap32(v); }

// @func 0x00997840 sym=_ZL11sub_0997840PcmPKcz
// @func 0x00997900 sym=_ZL11sub_0997900PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0997840, sub_0997900)

// @func 0x00997a20
// The HMAC key (5 callers).
const char* sub_0997a20()
{
    return g_114fb3f;
}

// @func 0x00997a30
// INFERRED: Init (caller GameInitInternal).
void sub_0997a30()
{
    sub_09ad630(g_15247c0);
    sub_09ad230(g_15247c0, g_114fb80, kDigestSize);
}

// @func 0x00997a60
// INFERRED: Shutdown (caller GameCloseInternal).
U32 sub_0997a60()
{
    if (g_15247c0)
        sub_09ad630(g_15247c0);
    return 0;
}

// @func 0x00997a80
U64 NetCryptAndSign(U8* buf, U64 len)
{
    RECON_ASSERT(len > 0, "len > 0", s_file, "NetCryptAndSign", 0x27);
    const U32 total = ((U32)len + kDigestSize + 7) & ~7u;
    memset(buf + len, 0, total - len);
    U8 digest[kDigestSize];
    sub_09ad850(g_114fb3f, 0x40, buf, total - kDigestSize, digest);
    memcpy(buf + total - kDigestSize, digest, kDigestSize);
    for (U32 n = ((U32)len + kDigestSize + 7) >> 3; n != 0; n--, buf += 8) {
        U32 left = Unk_LoadBE(buf);
        U32 right = Unk_LoadBE(buf + 4);
        sub_09ad130(g_15247c0, &left, &right);
        Unk_StoreBE(buf, left);
        Unk_StoreBE(buf + 4, right);
    }
    return total;
}

// Decrypt every whole 8-byte block (inlined in NetDecryptAndVerify).
static inline void Unk_DecryptBlocks(U8* buf, U64 len)
{
    U32* words = (U32*)buf;
    U32 i = 1;
    for (U32 n = (U32)(len >> 3); n != 0; n--, i += 2) {
        U32 left = __builtin_bswap32(words[i - 1]);
        U32 right = __builtin_bswap32(words[i]);
        sub_09ad1b0(g_15247c0, &left, &right);
        words[i - 1] = __builtin_bswap32(left);
        words[i] = __builtin_bswap32(right);
    }
}

// @func 0x00997ba0
I32 NetDecryptAndVerify(U8* buf, U64 len)
{
    if (len >= kDigestSize) {
        Unk_DecryptBlocks(buf, len);
        U8 digest[kDigestSize];
        const U32 payloadLen = (U32)len - kDigestSize;
        sub_09ad850(g_114fb3f, 0x40, buf, payloadLen, digest);
        return memcmp(digest, buf + len - kDigestSize, kDigestSize) == 0 ? (I32)payloadLen : -1;
    }
    RECON_ASSERT(false, "len >= 20", s_file, "NetDecryptAndVerify", 0x42);
    return -1;
}

// @func 0x00997cc0
// INFERRED: decrypt only (caller sub_0991620).
U32 sub_0997cc0(U8* buf, U64 len)
{
    Unk_DecryptBlocks(buf, len);
    return 0;
}
