// TU 654, 0x0670a80..0x0671bd5, 15 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/level.h"
#include "unk/gamelib-player.h"
#include "unk/startup.h"

Character* GetPlayer(I32);
Character* sub_06691a0(Process*,I32);
float sub_0788230(Unk_CatmullRom*,const Unk_Vec4*,int,void*);
float sub_1085fb0(float,I32,I32);
extern void* vt_014cb280[];

namespace Unk_HorseInput {
using V=Unk_Vec4;
using Path=Unk_CatmullRom;
struct Command {
    V direction;
    bool field_10,pressed,field_12,field_13,field_14,field_15;
    float scale;
};
struct Search { const bool* filter; const V* pos; Nearest* result; };
inline Process* horse(void* p) {
    return Unk_ProcessFromHandleNoMark(at<Unk_ProcessHandleRec*>(p,8),at<U32>(p,16));
}
inline Locator world(void* p) { return at<BoundFrame>(p,0xd0).GetLocatorWs(); }
inline Command idle() {
    return {_mm_setzero_ps(),false,false,false,false,true,false,1};
}
inline float length(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
inline __m128 unit(__m128 v) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps()); }
inline float clamp(float x) { return x>0 ? (x<1 ? x : 1) : 0; }
inline __m128 steer(__m128 q,__m128 delta) {
    float angle=0;
    if (length(delta)>.01f) {
        auto d=inverseRotate(q,delta);
        angle=wrap(atan2f(d[0],d[2])*57.29578f);
    }
    float a=wrap(angle)*.01745329252f;
    float x=sub_1085fb0(a,0,0);
    float z=sub_1085fb0(a,1,0);
    return rotate(q,_mm_setr_ps(x,0,z,0));
}
inline bool tagged(Path* path,U32 key) {
    auto info=at<void*>(path,16);
    if (!info) return false;
    int def=0;
    auto e=sub_07a3700(key,at<int>(info,24),at<Unk_ParamEntry*>(info,32));
    return e && *sub_07a3730(e,&def)==1;
}
}
using namespace Unk_HorseInput;
void sub_0671060(Path*,void*);
Command sub_0671820(void*,Process*);


// @func 0x00670a80
Command sub_0670a80(void* p) {
    auto& count=at<U32>(p,24);
    ++count;
    auto h=horse(p);
    auto player=h ? sub_06691a0(h,0) : nullptr;
    auto out=idle();
    if (player && slot<bool>(at<void*>(player,0x1180),0x90)) {
        auto pad=&at<Unk_PlayerJoypad>(player,0x1cb0);
        out.direction=sub_07be3d0(pad,0);
        out.field_10=count<3;
        out.pressed=sub_07be4e0(pad,0x3de433b4,false);
    } else out.field_12=true;
    return out;
}

// @func 0x00670bc0
void sub_0670bc0(void* p) { at<int>(p,24)=0; }

// @func 0x00670bd0
Command sub_0670bd0(void* p) {
    at<float>(p,0x3c)+=at<float>(g_156a480,12);
    auto out=idle();
    auto h=horse(p);
    if (!h) return out;
    auto pos=world(h).m_pos.m;
    bool close=at<bool>(p,0x40) || length(at<V>(p,0x20).m-pos)<=3;
    if (close && at<bool>(p,0x38)) at<bool>(p,0x40)=true;
    bool stop=false;
    if (at<bool>(p,0x3a) && at<float>(p,0x3c)>.5f) {
        if (auto player=sub_06691a0(h,0)) {
            auto control=at<void*>(player,0x1180);
            stop=control && slot<bool>(control,0x80);
        }
    }
    if (!close) out.direction=steer(world(h).m_rot.m,at<V>(p,0x20).m-pos);
    out.field_10=at<bool>(p,0x30);
    out.field_13=stop || (close && at<bool>(p,0x39));
    out.field_15=out.field_10 && at<int>(p,0x34)==1;
    return out;
}

// @func 0x00671010
Nearest sub_0671010(const V* pos,bool filter) {
    Nearest result;
    result.spline=nullptr;
    Search context={&filter,pos,&result};
    sub_0782020(&g_1643670,sub_0671060,&context,0);
    return result;
}

// @func 0x00671060
void sub_0671060(Path* path,void* user) {
    const Search ctx=*(const Search*)user;
    const U8 filter=*(const U8*)ctx.filter;
    auto& best=*ctx.result;
    if (!tagged(path,0x71eea63a) || (filter && !tagged(path,0x87f13bc2))) return;
    float param=sub_0788230(path,ctx.pos,-1,nullptr);
    auto u=sub_0786e20(path,param);
    V point=sub_0786340(path,u.m_segment,u.m_t);
    auto d=point.m-ctx.pos->m;
    float sq=UnkV_Dot3(d,d)[0];
    if (best.spline && sq>=best.squared) return;
    best.spline=path;
    best.point=point;
    best.squared=sq;
    best.param=param;
}

// @func 0x006711a0
Command sub_06711a0(void* p) {
    auto h=horse(p);
    if (!h) return idle();
    if (!at<bool>(p,0x18)) return sub_0671820(p,h);
    V pos=world(h).m_pos;
    auto near=sub_0671010(&pos,true);
    auto player=GetPlayer(0);
    if (!player || !near.spline) return idle();
    auto playerPos=world(player).m_pos;
    bool filter=false;
    Nearest other;
    other.spline=nullptr;
    Search ctx={&filter,&playerPos,&other};
    sub_0671060(near.spline,&ctx);
    if (!other.spline || other.param<=near.param) return idle();
    auto gap=near.point.m-other.point.m;
    if (UnkV_Dot3(gap,gap)[0]<=25) return idle();
    pos=world(h).m_pos;
    auto delta=near.point.m-pos.m;
    if (UnkV_Dot3(delta,delta)[0]>=25) {
        pos=world(h).m_pos;
        near=sub_0671010(&pos,false);
        if (!near.spline) return idle();
    }
    float t=1-clamp(.5f*sqrtf(near.squared));
    pos=world(h).m_pos;
    auto dir=steer(world(h).m_rot.m,near.point.m-pos.m);
    auto u=sub_0786e20(near.spline,near.param);
    auto tangent=unit(sub_0786720(near.spline,u.m_segment,u.m_t).m);
    auto out=idle();
    out.direction=unit(_mm_blend_ps(dir+_mm_set1_ps(t)*(tangent-dir),_mm_setzero_ps(),10));
    out.field_14=false;
    return out;
}

// @func 0x00671820
Command sub_0671820(void* p,Process* h) {
    auto out=idle();
    auto id=at<U32>(p,0x1c);
    if (!id) return out;
    auto path=sub_07824a0(&g_1643670,id,0);
    if (!path) return out;
    auto pos=world(h).m_pos;
    float param=sub_0787b80(path,&pos,-1,nullptr);
    auto u=sub_0786e20(path,param);
    auto point=sub_0786340(path,u.m_segment,u.m_t);
    u=sub_0786e20(path,param);
    auto tangent=sub_0786720(path,u.m_segment,u.m_t).m;
    struct { void** vt; Unk_ProcessHandleRec* rec; U32 id,pad,count; }
        input={vt_014cb280+2,h->m_pHandle,h->field_8c,0,128};
    auto stick=sub_0670a80(&input).direction.m;
    auto delta=point.m-pos.m;
    auto toward=unit(delta);
    float d=length(delta),radius=at<float>(p,0x20);
    float a=1-clamp((radius-d)/.2f),b=clamp((d-(radius+3))*.5f);
    auto desired=stick+_mm_set1_ps(a)*(toward-stick);
    auto axis=unit(tangent);
    auto biased=tangent+_mm_set1_ps(8)*(desired-axis*UnkV_Dot3(axis,desired));
    out.direction=_mm_blend_ps(unit(biased+_mm_set1_ps(b)*(toward-biased)),_mm_setzero_ps(),10);
    out.field_10=at<bool>(p,0x24);
    return out;
}

// @func 0x00671b60
void sub_0671b60(void* p) {}

// @func 0x00671b70
void sub_0671b70(void* p) { ::operator delete(p); }

// @func 0x00671b80
void sub_0671b80(void* p) {}

// @func 0x00671b90
void sub_0671b90(void* p) {}

// @func 0x00671ba0
void sub_0671ba0(void* p) { ::operator delete(p); }

// @func 0x00671bb0
void sub_0671bb0(void* p) {}

// @func 0x00671bc0
void sub_0671bc0(void* p) {}

// @func 0x00671bd0
void sub_0671bd0(void* p) { ::operator delete(p); }
