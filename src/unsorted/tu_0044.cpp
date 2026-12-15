// TU 44, animation command generator. Address point 0x1476f68.
// The two joint channels use head-relative angles [I], one grid per side.
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include <math.h>
#include <string.h>
extern void* vt_1476f58[];
extern U8 g_15761d0[];
bool sub_0bebb00(const Unk_TypeRecord*,U32);
bool sub_086ae70(Process*,U32);
void* sub_07dea90(Process*);
void* sub_07dcc00(NdGameObject*);
struct Unk_Pose44 {
    void** table;
    Character* actor;
    float vertical[2],horizontal[2];
    float yaw[2],pitch[2];
    U32 field_30;
    U32 field_34;
};

// @func 0x00040500
void sub_0040500(void* storage,Character* actor)
{
    auto p=(Unk_Pose44*)storage;
    p->table=vt_1476f58+2;
    p->actor=actor;
    for (int i=0;i<2;++i) {
        p->vertical[i]=p->horizontal[i]=0.5f;
        p->yaw[i]=p->pitch[i]=0;
    }
    p->field_30=0;
    p->field_34=0;  // Upper half of the 64-bit clear at +0x30.
}
namespace {
float dot44(__m128 v,__m128 w)
{
    auto product=v*w;
    return product[2]+(product[0]+product[1]);
}
float angle44(__m128 v,__m128 forward,__m128 side)
{
    float s=dot44(v,v);
    float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(s)));
    r+=0.5f*r*(1-r*r*s);
    float d=dot44(v*_mm_set1_ps(r),forward);
    float angle=acosf(!(d<=1)?1:d<-1?-1:d);
    return dot44(v,side)>=0?angle:-angle;
}
float min44(float a,float b) { return a<b?a:b; }
float max44(float a,float b) { return a>b?a:b; }
float approach44(float current,float angle,bool enabled,float lo,float hi)
{
    float target=enabled?min44(1,max44(0,current-angle)):0.5f;
    float delta=max44(-0.1f,min44(0.1f,target-current));
    return min44(hi,max44(lo,current+delta));
}
}

// @func 0x00040530
void sub_0040530(Unk_Pose44* p)
{
    auto data=(Unk_AnimData*)sub_07dea90(p->actor);
    auto hierarchy=sub_09bb090((const Unk_RsxSkel*)data->m_20);
    auto frame=(BoundFrame*)((U8*)p->actor+0xd0);
    frame->GetLocatorWs();
    auto offset=p->actor->vf_768();
    auto parent=frame->GetParentSpace();
    auto target=parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,offset.m);
    bool allowed=true;
    if (sub_0bebb00((const Unk_TypeRecord*)p->actor->field_38,0x18803a69)) {
        auto controller=*(void**)((U8*)p->actor+0xad0);
        if (controller) allowed=((bool(*)(void*))(*(void***)controller)[0xb8/8])(controller);
    }
    bool enabled=g_15761d0[0xc4] || (sub_086ae70(p->actor,0) && allowed);
    static const U32 ids[]={0x2d74894b,0x9ef25799};
    for (int i=0;i<2;++i) {
        I32 index=data->FindJointIndex(ids[i]);
        I32 ancestor=hierarchy[index].m_parent;
        Unk_Mat44 bind;
        for (int j=0;j<4;++j) bind.row[j].m=_mm_setr_ps(j==0,j==1,j==2,j==3);
        sub_09f6ee0(&data->m_28,&bind,index);
        const auto joint=sub_09f6a80(&data->m_28,index);
        auto q=joint[1].m,delta=target-joint[0].m;
        sub_09f6900(&data->m_28);
        sub_09f6a80(&data->m_28,ancestor);
        float x=q[0],y=q[1],z=q[2],w=q[3];
        auto forward=_mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x));
        auto right=_mm_setr_ps(1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),2*(x*y+w*z));
        auto up=_mm_setr_ps(forward[1]*right[2]-forward[2]*right[1],
                            forward[2]*right[0]-forward[0]*right[2],
                            forward[0]*right[1]-forward[1]*right[0],0);
        float yaw=angle44(delta-up*_mm_set1_ps(dot44(delta,up)),forward,right);
        float pitch=angle44(delta-right*_mm_set1_ps(dot44(delta,right)),forward,up);
        p->yaw[i]=enabled?yaw*57.29578f:0;
        p->pitch[i]=enabled?pitch*57.29578f:0;
        p->horizontal[i]=approach44(p->horizontal[i],yaw,enabled,0.2f,0.8f);
        p->vertical[i]=approach44(p->vertical[i],pitch,enabled,0.4f,0.6f);
    }
}
struct Unk_Cmd44 {
    U32* words;
    U32 capacity,used,maxSlot;
    U32* reserve(U32 opcode,U32 size,U32 slot) {
        U32* out=words+used;
        out[0]=opcode|(size<<16);
        used+=size;
        if (slot>maxSlot) maxSlot=slot;
        return out;
    }
    void sample(const void* clip,U32 slot,float value) {
        auto out=reserve(8,5,slot);
        memcpy(out+1,&clip,8);
        out[3]=slot;
        memcpy(out+4,&value,4);
    }
    void blend(U32 a,U32 b,U32 dst,float value) {
        auto out=reserve(9,6,a>b?a:b);
        out[1]=a; out[2]=b; out[3]=dst; out[4]=1;
        memcpy(out+5,&value,4);
    }
    void clear(U32 slot) { reserve(13,2,slot)[1]=slot; }
    void grid(const void* clip,U32 base,float a,float b,float c,float d,float x,float y) {
        sample(clip,base,a);
        sample(clip,base+1,b);
        blend(base,base+1,base,x);
        sample(clip,base+1,c);
        sample(clip,base+2,d);
        blend(base+1,base+2,base+1,x);
        blend(base+1,base,base,y);
    }
};
static U32 skeleton44(const void* clip) { return (*(const U32* const*)((const U8*)clip+0x28))[1]; }

// @func 0x00040be0
void sub_0040be0(Unk_Pose44* p,Unk_Cmd44* out,const void* source,void*,U32 base)
{
    auto control=sub_07dcc00(p->actor);
    U32 skeleton=skeleton44(source);
    p->field_30=0;
    p->field_34=0;  // Upper half of the 64-bit clear at +0x30.
    if (g_15761d0[0xc6]) {
        auto left=sub_09f99e0(control,0xf2605444);
        auto right=sub_09f99e0(control,0x82ff2f3e);
        if (!left || !right) { out->clear(base); return; }
        for (U32 i=0;i<2;++i) {
            auto clip=i?right:left;
            if (skeleton44(clip)!=skeleton) { out->clear(base+i); continue; }
            float x=p->vertical[i],y=p->horizontal[i];
            float corner=(x>=0.5f?3:0)+(y>=0.5f?1:0);
            x=2*(x<0.5f?x:x-0.5f);
            y=2*(y<0.5f?y:y-0.5f);
            out->grid(clip,base+i,corner+1,corner+4,corner,corner+3,x,y);
        }
        out->blend(base,base+1,base,1);
    } else {
        auto clip=sub_09f99e0(sub_07dcc00(p->actor),0x86c396dd);
        if (!clip || skeleton44(clip)!=skeleton) { out->clear(base); return; }
        out->grid(clip,base,1,2,4,3,(p->vertical[0]+p->vertical[1])*0.5f,
                  (p->horizontal[0]+p->horizontal[1])*0.5f);
    }
}
// The following empty entries are individual ret instructions.

// @func 0x00041200
void sub_0041200() {}

// @func 0x00041210
void sub_0041210(Unk_Pose44*) {}

// @func 0x00041220
void sub_0041220(Unk_Pose44* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    uintptr_t address=(uintptr_t)p->actor;
    if (address && address>=lo && address<hi) p->actor=(Character*)(address+delta);
}

// @func 0x00041240
void sub_0041240(Unk_Pose44*) {}

// @func 0x00041250
void sub_0041250(Unk_Pose44* p) { ::operator delete(p); }

// @func 0x00041260
void sub_0041260(void*) {}

// @func 0x00041270
float sub_0041270(void*) { return 1.0f; }
