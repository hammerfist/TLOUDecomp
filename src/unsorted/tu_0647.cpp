// TU 647, 0x0666a80..0x0666e37, 8 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/region.h"
extern void* vt_014ca710[];
I32 sub_07ff8a0(void*,const U32**,I32,const Unk_Vec4*,U32,float);

namespace {
bool tagged(const Unk_Vec4& pos)
{
    const U32* tags[32];
    int count=sub_07ff8a0(g_1647396,tags,32,&pos,0xcde4b742,1.0f);
    for (int i=0;i<count;++i)
        if (*tags[i]==0x0c252387 || *tags[i]==0x6daaaee6) return true;
    return false;
}
}


// @func 0x00666a80
void* sub_0666a80()
{
    auto* p=::operator new(0xf0);
    at<void**>(p,0)=vt_014ca710+2;
    sub_0935bc0(job(p,0x10));
    at<bool>(p,0xe0)=false;
    at<void*>(p,0xe8)=nullptr;
    return p;
}


// @func 0x00666ad0
void sub_0666ad0(void* p)
{
    at<void**>(p,0)=vt_014ca710+2;
    sub_0927c10(job(p,0x10));
}


// @func 0x00666af0
void sub_0666af0(void* p)
{
    sub_0666ad0(p);
    ::operator delete(p);
}


// @func 0x00666b20
void sub_0666b20(void* p,Process* owner) { at<Process*>(p,0xe8)=owner; }


// @func 0x00666b30
void sub_0666b30(void* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    relocate(at<void*>(p,0xe8),delta,lo,hi);
}


// @func 0x00666b60
void sub_0666b60(void* p)
{
    auto* j=job(p,0x10);
    auto& hit=at<U8>(p,0xe0);
    if (sub_0935fa0(j)) {
        sub_0927f80(j);
        hit=sub_0936800(j,0,0);
        if (hit && !tagged(sub_0936a50(j,0,0))) hit=false;
    }
    if (hit) {
        Unk_Vec4 pos=at<BoundFrame>(at<void*>(p,0xe8),0xd0).GetLocatorWs().m_pos;   // copied out [V 0x666c7d]
        if (!tagged(pos)) hit=false;
    }
}


// @func 0x00666ce0
void sub_0666ce0(void* p,const Locator& loc)
{
    auto* j=job(p,0x10);
    sub_0935c70(j,1,1,0,7,nullptr,0);
    auto pos=loc.m_pos.m+_mm_setr_ps(0,2.7f,0,2.7f);
    auto dir=forward(loc.m_rot.m);
    float reach=at<I32>(at<void*>(p,0xe8),0x3e8)>0 ? 3.0f : 1.2f;
    Unk_Vec4 from=pos-dir*_mm_set1_ps(0.3f), to=pos+dir*_mm_set1_ps(reach);
    sub_0935fd0(j,0,&from,&to);
    Unk_ProcessHandle ignore;   // only the two members are written [V 0x666df4]
    ignore.m_pRec=nullptr;
    ignore.m_id=0;
    sub_0936310(j,0,2,0,&ignore);
    sub_0935e50(j,"",0,"",1);
}


// @func 0x00666e30
bool sub_0666e30(void* p) { return at<bool>(p,0xe0); }
