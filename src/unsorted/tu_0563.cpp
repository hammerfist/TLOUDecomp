// TU 563. [V] Called at player +0x27e0 by player.cpp and player-active.cpp.
// [I] Overhead clearance, from an upward sphere cast and the hit's Y component.
// The +0xdc default is copied by the constructor, but unused here.
#include "unk/ndphys.h"
#include "unk/game-object.h"

void sub_092a240(Unk_CastJob*,const Unk_Vec4*,const Unk_Vec4*,float,
                 const Unk_ProbeFilter28*,U32,I32);
void constructSphere563(void*) __asm__("_ZN16Unk_958SphereJobC1Ev");

namespace {
struct Clearance {
    U8 job[0xd0];
    float startY, clearance, reach, field_dc;
    bool hit;
};
}

// @func 0x0057eb70
void sub_057eb70(void* self)
{
    constructSphere563(self);
    auto probe = (Clearance*)self;
    probe->startY = 0;
    probe->clearance = probe->reach = 2.5f;
    probe->field_dc = 1.8f;
    probe->hit = false;
}

// @func 0x0057eba0
void sub_057eba0(void* self,Character* p)
{
    auto probe = (Clearance*)self;
    auto& frame = *(BoundFrame*)((U8*)p+0xd0);
    Unk_Vec4 start = frame.GetLocatorWs().m_pos.m+_mm_setr_ps(0,.1f,0,0);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    Unk_Vec4 direction = _mm_setr_ps(0,probe->reach,0,probe->reach);
    sub_0929d40("",0,"");
    auto collision = (U8*)p+0x1e30;
    auto size = ((float(*)(void*,int))(*(void***)collision)[0x78/8])(collision,0);
    sub_092a240((Unk_CastJob*)self,&start,&direction,size*.5f,&filter,0,1);
    probe->startY = start.m[1];
}

// @func 0x0057ec70
void sub_057ec70(void* self)
{
    auto probe = (Clearance*)self;
    Unk_951Hit hit = {};
    hit.fraction = -1;
    bool found = sub_092a3a0((Unk_CastJob*)self,&hit)>=0;
    probe->clearance = found ? hit.point.m[1]-probe->startY : probe->reach;
    probe->hit = found;
}
