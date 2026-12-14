// TU 1049, 0x9ac980..0x9acf4c (6 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x009ac980 sym=_ZL11sub_09ac980PcmPKcz
// @func 0x009aca40 sym=_ZL11sub_09aca40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ac980, sub_09aca40)

#include "unk/sce-net.h"
#include <string.h>

// @func 0x009acb60
void sub_09acb60(uint8_t* out,const uint32_t* words,uint32_t bytes) {
    for (uint32_t i=0;i<bytes;i+=4) {
        uint32_t word=*words++;
        for (int j=0;j<4;++j) out[i+j]=word>>(8*j);
    }
}
static uint32_t rotateWord(uint32_t x,int n) { return (x<<n)|(x>>(32-n)); }
enum class Direction { Send,Receive,Absorb };
static void updateWords(uint32_t* state,const void* source,int32_t count,Direction mode) {
    uint32_t a=state[0],b=state[1],c=state[2],d=state[3];
    auto p=(const uint8_t*)source;
    while (count>0) {
        int n=count<4?count:4;
        uint32_t input=0;
        memcpy(&input,p,n);
        d^=0x5b3aa654;
        c=rotateWord(c+a+d,7);
        b=rotateWord(b+d+c,11);
        c^=0x75970a4d;
        a=rotateWord(a+b+c,17);
        d+=(~b&c)|(b&a);
        a=~a; b=~b;
        uint32_t result=d^input;
        if (mode!=Direction::Absorb) memcpy((void*)p,&result,n);
        if (mode==Direction::Receive)
            d=n==4?input:input|(result&(~0u<<(8*n)));
        else d=result;
        p+=n;
        count-=n;
    }
    state[0]=a; state[1]=b; state[2]=c; state[3]=d;
}

// @func 0x009acbb0
void sub_09acbb0(uint32_t* state,void* buf,int32_t n) {
    updateWords(state,buf,n,Direction::Send);
}

// @func 0x009acce0
void sub_09acce0(uint32_t* state,void* buf,int32_t n) {
    updateWords(state,buf,n,Direction::Receive);
}

// @func 0x009ace20
void sub_09ace20(uint32_t* state,const void* buf,int32_t n) {
    updateWords(state,buf,n,Direction::Absorb);
}
