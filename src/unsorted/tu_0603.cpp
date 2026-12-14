// TU 603. Star spawner [N diagnostic at 0x608fb0]. Packed input and
// vertex layouts inferred from the eight and twenty byte strides.
#include "unk/ailib.h"
#include "unk/ndlib-util.h"
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void* LookupPointerOrDefault(U32,void*);
extern U8 g_1a85e50[];
struct Unk_608f70 {
    U32 flags,kind;
    float field_08,field_0c,field_10,field_14,field_18,gain,radius;
    struct Vertex { float x,y,z,w; U32 color; }* vertices;
    U8* level;
};
struct Unk_6091c0 {
    U32 count;
    struct Entry { I16 x,y,z,brightness; }* stars;
};
Unk_608f70 g_15f9018;

// @func 0x00608f70
void sub_0608f70(Unk_608f70* p)
{
    p->flags=0x101;
    p->kind=14;
    p->field_08=1;
    p->field_0c=p->field_10=0;
    p->field_14=4;
    p->field_18=10000;
    p->gain=12;
    p->radius=1000;
    p->vertices=nullptr;
    p->level=nullptr;
}
void sub_06091c0(Unk_608f70*);

// @func 0x00608fb0
void sub_0608fb0(Unk_608f70* p,const U8* spawner)
{
    U8* level=*(U8* const*)(spawner+0x58);
    if (!level) return;
    if (p->vertices) {
        sub_0c84610(6);
        sub_0c84a70("Star spawner \"%s\" in level %s can not allocate, there is already an active spawner in level %s\n",
                    *(const char* const*)(spawner+0x20),level+0x34,p->level+0x34);
        return;
    }
    auto data=(Unk_6091c0*)LookupPointerOrDefault(0x6817658a,nullptr);
    if (!data) return;
    p->level=level;
    p->vertices=(Unk_608f70::Vertex*)sub_0c810b0(data->count*sizeof(*p->vertices),16);
    sub_06091c0(p);
}

// @func 0x006091c0
void sub_06091c0(Unk_608f70* p)
{
    auto data=(Unk_6091c0*)LookupPointerOrDefault(0x6817658a,nullptr);
    if (!data || !p->vertices) return;
    p->gain=*(float*)(g_1a85e50+0x678);
    p->radius=*(float*)(g_1a85e50+0x680);
    for (U32 i=0;i<data->count;++i) {
        auto s=data->stars[i];
        float x=s.x/32768.f, y=s.y/32768.f, z=s.z/32768.f;
        float len2=z*z+(x*x+y*y);
        float inv=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(len2)));
        inv+=.5f*inv*(1.f-inv*inv*len2);
        float brightness=p->gain*(s.brightness/32768.f);
        U32 c=U8((brightness>0?(brightness<1?brightness:1):0)*255);
        p->vertices[i]={p->radius*(x*inv),p->radius*(y*inv),p->radius*(z*inv),0,
                        0xff000000u|(c<<16)|(c<<8)|c};
    }
}

// @func 0x00609350
void sub_0609350(Unk_608f70* p,U8* level)
{
    if (p->level==level) {
        p->level=nullptr;
        p->vertices=nullptr;
    }
}

// @func 0x00609360
void sub_0609360(Unk_608f70* p,float x,float y)
{
    p->field_08=x;
    p->field_0c=y;
}

// @func 0x00609370
void sub_0609370() {}

// @func 0x00609380
void sub_0609380() { sub_0608f70(&g_15f9018); }
