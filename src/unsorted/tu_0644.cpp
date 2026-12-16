// TU 644, 0x0664d70..0x06652cb, 9 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014ca650[];


// @func 0x00664d70
void* sub_0664d70()
{
    auto* p=::operator new(0x1d0);
    at<void**>(p,0)=vt_014ca650+2;
    sub_0936f00(job(p,0x30));
    sub_0936f00(job(p,0x100));
    return p;
}


// @func 0x00664db0
void sub_0664db0(void* p)
{
    at<void**>(p,0)=vt_014ca650+2;
    sub_0927c10(job(p,0x100));
    sub_0927c10(job(p,0x30));
}


// @func 0x00664df0
void sub_0664df0(void* p)
{
    sub_0664db0(p);
    ::operator delete(p);
}


// @func 0x00664e30
void sub_0664e30(void* p,Process* owner)
{
    at<Process*>(p,8)=owner;
    at<bool>(p,0x10)=false;   // Q14: two statements keep two byte stores [V 0x664e38]
    at<bool>(p,0x11)=false;
    memset((U8*)p+0x14,0,16);
}


// @func 0x00664e50
void sub_0664e50(void* p)
{
    auto* a=job(p,0x30);
    if (sub_0937210(a)) {
        sub_0927f80(a);
        for (int i=0;i<2;++i) {
            bool hit=sub_0937810(a,i,0);
            at<bool>(p,0x10+i)=!hit;
            if (hit) at<float>(p,0x14+4*i)=_mm_cvtss_f32(sub_0937970(a,i,0).m);
        }
    }
    auto* b=job(p,0x100);   // Q14: declared here; the original computes it after the first job [V 0x664ee4]
    if (sub_0937210(b)) {
        sub_0927f80(b);
        for (int i=0;i<2;++i)
            at<float>(p,0x1c+4*i)=sub_0937810(b,i,0) ? _mm_cvtss_f32(sub_09379b0(b,i,0).m) : 0;
    }
}


// @func 0x00664f70
void sub_0664f70(void* p)
{
    auto f=at<BoundFrame>(at<void*>(p,8),0xd0).GetLocatorWs();
    auto* a=job(p,0x30);
    auto* b=job(p,0x100);
    begin(a,2);
    begin(b,2);
    for (int i=0;i<2;++i) {
        float side=i ? -1 : 1;
        auto start=point(f,_mm_setr_ps(side,2,0,2));
        sphere(a,i,start,start.m+_mm_setr_ps(0,-1.45f,0,-1.45f),0.5f,2);
        sphere(b,i,point(f,_mm_setr_ps(side,1,0,1)),point(f,_mm_setr_ps(side,-1,0,-1)),0.25f,2);
    }
    sub_09370e0(a,"",0,"",2);
    sub_09370e0(b,"",0,"",2);
}


// First probe's result: blocked flag (+0x10) and hit distance (+0x14).  The original reads it as
// one 8-byte value returned by an inline accessor [V 0x66526b: qword load, shr 0x20].
struct FirstProbe { U8 blocked,blocked1; float dist; };   // U8: tested as a byte [V 0x665274]
static inline FirstProbe GetFirstProbe(void* p) { return at<FirstProbe>(p,0x10); }

// @func 0x00665260
U32 sub_0665260(void* p)
{
    if (at<bool>(p,0x11)) return 0x5a329348;
    FirstProbe first=GetFirstProbe(p);
    if (first.blocked || first.dist>at<float>(p,0x18)) return 0x82e223e7;
    return 0x5a329348;
}


// @func 0x00665290
float sub_0665290(void* p,U32 side)
{
    return at<float>(p,side==0x82e223e7 ? 0x1c : 0x20);
}


// @func 0x006652b0
void sub_06652b0(void* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    void*& owner=at<void*>(p,8);
    char* q=(char*)owner;
    if (q<(char*)hi && q>=(char*)lo && q)   // tests in this order [V 0x6652b4]
        owner=q+delta;
}
