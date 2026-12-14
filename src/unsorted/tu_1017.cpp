// TU 1017, 0x989e60..0x98a10e (3 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00989e60 sym=_ZL11sub_0989e60PcmPKcz
// @func 0x00989f20 sym=_ZL11sub_0989f20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0989e60, sub_0989f20)

#include "unk/sce-kernel-io.h"
#include "unk/net-player-data.h"

// LZF-style stream. The byte copy must allow an expanding, overlapping reference.

// @func 0x0098a040
I32 sub_098a040(const char* packed,I32 bytes,void* dest,I32 capacity) {
    auto in=(const U8*)packed;
    auto end=in+U32(bytes);
    auto out=(U8*)dest;
    auto limit=out+U32(capacity);
    auto fail=[](int error){ *__error()=error; return 0; };
    do {
        unsigned token=*in++;
        if (token<32) {
            unsigned len=token+1;
            if (out+len>limit) return fail(7);
            if (in+len>end) return fail(22);
            while (len--) *out++=*in++;
        } else {
            unsigned len=token>>5;
            if (in>=end) return fail(22);
            if (len==7) {
                len+=*in++;
                if (in>=end) return fail(22);
            }
            unsigned distance=((token&31)<<8) + *in++ + 1;
            len+=2;
            if (out+len>limit) return fail(7);
            if (distance>unsigned(out-(U8*)dest)) return fail(22);
            auto copy=out-distance;
            while (len--) *out++=*copy++;
        }
    } while (in<end);
    return I32(out-(U8*)dest);
}
