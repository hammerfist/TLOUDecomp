// TU 1018, 0x98a110..0x98a777 (3 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x0098a110 sym=_ZL11sub_098a110PcmPKcz
// @func 0x0098a1d0 sym=_ZL11sub_098a1d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_098a110, sub_098a1d0)

#include "unk/net-player-data.h"

// Caller supplies the 16K-entry match table. A control byte precedes
// each run of at most 32 literals or an 8K-window back-reference.

// @func 0x0098a2f0
I32 sub_098a2f0(const void* data,I32 bytes,char* packed,I32 capacity,void* work) {
    if (!bytes || !capacity) return 0;
    auto start=(const U8*)data,in=start,end=start+U32(bytes);
    auto out=(U8*)packed+1,limit=(U8*)packed+U32(capacity);
    auto table=(const U8**)work;
    unsigned literals=0;
    auto literal=[&]() {
        *out++=*in++;
        if (++literals==32) {
            out[-33]=31;
            ++out;
            literals=0;
        }
    };
    unsigned key=bytes>2 ? (unsigned(in[0])<<8)|in[1] : 0;
    auto remember=[&](const U8* p) {
        key=(key<<8)|p[2];
        unsigned h=((key>>10)-5*key)&0x3fff;
        const U8* prior=table[h];
        table[h]=p;
        return prior;
    };
    while (end-in>2) {
        auto ref=remember(in);
        auto offset=uintptr_t(in)-uintptr_t(ref)-1;
        if (offset>8191 || end-in<=4 || ref<=start ||
            ref[0]!=in[0] || ref[1]!=in[1] || ref[2]!=in[2]) {
            if (out>=limit) return 0;
            literal();
            continue;
        }
        if (out+(literals ? 4 : 3)>=limit) return 0;
        out[-1-int(literals)]=U8(literals-1);
        if (!literals) --out;
        literals=0;
        unsigned bound=unsigned(end-in)-2;
        if (bound>264) bound=264;
        unsigned len=3;
        // The unrolled comparison in the image checks bytes 3..18.
        if (bound>=17) while (len<19 && in[len]==ref[len]) ++len;
        if (bound<17 || len==19)
            while (len<bound && in[len]==ref[len]) ++len;
        unsigned code=len-2;
        if (code<7) *out++=U8((code<<5)+(offset>>8));
        else {
            *out++=U8(224+(offset>>8));
            *out++=U8(code-7);
        }
        *out++=U8(offset);
        ++out;
        in+=len;
        if (end-in>2) {
            key=(unsigned(in[-2])<<8)|in[-1];
            remember(in-2);
            remember(in-1);
        }
    }
    if (out+3>limit) return 0;
    while (in<end) literal();
    out[-1-int(literals)]=U8(literals-1);
    return I32(out-(U8*)packed)-(literals==0);
}
