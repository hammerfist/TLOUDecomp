// TU 745, 0x07534c0..0x0753891, 8 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;

// @func 0x007534c0
void sub_07534c0(void* dst,Unk_Joypad* pad)
{
    auto* out=(Unk_JoypadVec2*)dst;
    memset(out,0,32);
    bool force=sub_0a44b40(pad,0xe92e6b62,true) && !sub_07bd8a0();
    auto read=[&](U32 key,int index) {
        if (!force && sub_0a456c0(pad,key)) return;
        auto* cmd=sub_0a44e30(pad,key);
        if (!cmd) return;
        sub_0a457c0(pad,out+index,cmd->m_stick,0.2f,1);
        int stick=cmd->m_stick;
        if (at<int>(game(),0x2f4c)) stick=(stick+1)%2;
        int offset=stick?6:4;
        out[index+2]={pad->m_raw[offset],pad->m_raw[offset+1]};
    };
    read(0x0b7ad9b2,0);
    read(0x89335b6e,1);
}

// @func 0x00753620
float sub_0753620(const void* p,U32 screen)
{
    float x=fl(p,8);
    return ((const int*)(game()+0x2f38))[screen] ? -x : x;   // 64-bit index (mov eax,esi)
}

// @func 0x00753650
float sub_0753650(const void* p,U32 screen)
{
    float y=fl(p,12);
    return ((const int*)(game()+0x2f40))[screen] ? -y : y;   // 64-bit index (mov eax,esi)
}

// @func 0x00753680
float sub_0753680(const void* p) { return fl(p,8); }

// @func 0x00753690
float sub_0753690(const void* p) { return fl(p,12); }

// @func 0x007536a0
float sub_07536a0(const void* p,U32 screen)
{
    return vertical(sub_0753620(p,screen),sub_0753650(p,screen));
}

// @func 0x00753770
float sub_0753770(const void* p)
{
    return vertical(fl(p,8),fl(p,12));
}

// @func 0x00753810
void* sub_0753810(void* out,const void* from,const void* to,float blend)
{
    for (int i=0;i<32;i+=4)
        fl(out,i)=(1-blend)*fl(from,i)+blend*fl(to,i);
    return out;
}
