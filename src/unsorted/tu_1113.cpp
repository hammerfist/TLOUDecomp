// TU 1113, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009f6300 sym=_ZL11sub_09f6300PcmPKcz


// @func 0x009f63c0 sym=_ZL11sub_09f63c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f6300, sub_09f63c0)
#include <string.h>
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/corelib-memory.h"

void* sub_0c810b0(size_t,uint32_t);
namespace {
using Cache=Unk_AnimDataSub28;
using Xform=Unk_AnimJointXform;
using V=Unk_Vec4;
inline const Unk_RsxSkel* skel(const Cache* c) { return (const Unk_RsxSkel*)c->m_00; }
inline uint16_t count(const Cache* c,int off) { return *(const uint16_t*)((const uint8_t*)c->m_00+off); }
inline Locator* world(const Cache* c) { return (Locator*)c->m_10; }
inline Xform* local(const Cache* c) { return (Xform*)c->m_08; }
inline __m128 unitW() { return _mm_set_ps(1,0,0,0); }
inline __m128 point(__m128 v) { return _mm_blend_ps(v,unitW(),8); }
inline __m128 normalized(__m128 q) { return q*UnkV_RsqrtNR(UnkV_Dot4(q,q)); }
inline const uint8_t* names(const Cache* c,int off)
{
    auto* sk=(const uint8_t*)c->m_00;
    auto* table=sk+*(const uint32_t*)(sk+0x4c);
    return table+*(const uint32_t*)(table+off);
}
static void resetCache(Cache* c,const Unk_Mat44* transform)
{
    uint16_t n=count(c,0xc);
    if (n && c->m_10) {
        Unk_Mat44 basis;
        for (int i=0;i<3;++i) basis.row[i]=_mm_blend_ps(transform->row[i].m,_mm_setzero_ps(),8);
        basis.row[3]=point(transform->row[3].m);
        V rot;
        sub_0cd1060(&rot,basis);
        for (int i=0;i<n;++i) {
            world(c)[i].m_pos=basis.row[3];
            world(c)[i].m_rot=rot;
        }
    }
    if (count(c,0xe) && c->m_08) memcpy(c->m_08,sub_09bb0b0(skel(c)),48*count(c,0xe));
    if (count(c,0x20) && c->m_18) memset(c->m_18,0,4*count(c,0x20));
    if (count(c,0x22) && c->m_20) memset(c->m_20,0,4*count(c,0x22));
}
}

// @func 0x009f64e0
void sub_09f64e0(Cache* c) { c->m_00=c->m_08=c->m_10=c->m_18=c->m_20=nullptr; }

// @func 0x009f6500
void sub_09f6500(Cache* c,void* sk,const Unk_Mat44* transform,uint32_t mode)
{
    c->m_00=sk;
    if ((mode==1 || mode==2) && count(c,0xc)) c->m_10=sub_0c810b0(32*count(c,0xc),16);
    if (mode==2 && count(c,0xe)) c->m_08=sub_0c810b0(48*count(c,0xe),16);
    uint32_t rounded=(count(c,0x20)+3)&0xfffc;
    if (rounded) c->m_18=sub_0c810b0(rounded*4,16);
    if (count(c,0x22)) c->m_20=sub_0c810b0(4*count(c,0x22),16);
    resetCache(c,transform);
}

// @func 0x009f66e0
void sub_09f66e0(Cache* c,const Unk_Mat44* transform) { resetCache(c,transform); }

// @func 0x009f6820
void sub_09f6820(Cache* c)
{
    if (c->m_10) operator delete[](c->m_10);
    if (c->m_08) operator delete[](c->m_08);
    if (c->m_18) operator delete[](c->m_18);
    if (c->m_20) operator delete[](c->m_20);
    c->m_00=nullptr;
}

// @func 0x009f6870
void sub_09f6870(void* from,void* to)
{
    auto* c=(Cache*)from;
    auto* d=(Cache*)to;
    if (count(c,0xc)) memcpy(d->m_10,c->m_10,count(c,0xc)*32);
    if (count(c,0xe)) memcpy(d->m_08,c->m_08,count(c,0xe)*48);
    if (count(c,0x20)) memcpy(d->m_18,c->m_18,count(c,0x20)*4);
    if (count(c,0x22)) memcpy(d->m_20,c->m_20,count(c,0x22)*4);
}

// @func 0x009f6900
Xform* sub_09f6900(Cache* c) { return (Xform*)sub_09bb0b0(skel(c)); }

// @func 0x009f6910
const __m128* sub_09f6910(Cache* c) { return (const __m128*)sub_09bb0c0(skel(c)); }

// @func 0x009f6920
void sub_09f6920(Cache* c,int64_t delta,uintptr_t lo,uintptr_t hi)
{
    auto relocate=[=](void*& p) {
        uintptr_t a=(uintptr_t)p;
        if (a && a>=lo && a<hi) p=(void*)(a+delta);
    };
    relocate(c->m_18); relocate(c->m_20);
    relocate(c->m_08); relocate(c->m_10);
}

// @func 0x009f6990
V sub_09f6990(const Cache* c,float extra)
{
    __m128 minimum=_mm_set1_ps(__FLT_MAX__),maximum=_mm_set1_ps(-__FLT_MAX__);
    for (int i=0;i<count(c,0xc);++i) {
        auto p=point(world(c)[i].m_pos.m);
        minimum=_mm_min_ps(minimum,p);
        maximum=_mm_max_ps(maximum,p);
    }
    auto size=maximum-minimum;
    auto half=_mm_set1_ps(0.5f);
    auto radius=half*UnkV_SafeSqrt(UnkV_Dot3(size,size))+_mm_set1_ps(extra);
    return V(_mm_blend_ps((maximum+minimum)*half,radius,8));
}

// @func 0x009f6a80
const V* sub_09f6a80(const Cache* c,uint32_t i) { return &world(c)[i].m_pos; }

// @func 0x009f6a90
float sub_09f6a90(const Cache* c,uint32_t i) { return ((float*)c->m_18)[i]; }

// @func 0x009f6af0
uint32_t sub_09f6af0(const Cache* c,uint32_t i)
{
    // The table offset is read before the bounds test [V 0x9f6af5].
    auto* table=(const uint8_t*)c->m_00+*(const uint32_t*)((const uint8_t*)c->m_00+0x4c);
    return i<count(c,0x20) ? *((const uint32_t*)(table+*(const uint32_t*)(table+0xc))+i) : 0;
}

// @func 0x009f6aa0
float sub_09f6aa0(const Cache* c,uint32_t key)
{
    for (int i=0;i<count(c,0x20);++i)
        if (sub_09f6af0(c,i)==key) return ((float*)c->m_18)[i];
    return 0;
}

// @func 0x009f6b10
const void* sub_09f6b10(const Cache* c) { return count(c,0x20) ? names(c,0x18) : nullptr; }

// @func 0x009f6b30
float sub_09f6b30(void* p,int32_t i)
{
    auto* c=(Cache*)p;
    return uint32_t(i)<count(c,0x22) ? ((float*)c->m_20)[uint32_t(i)] : 0;
}

// @func 0x009f6ba0
int32_t sub_09f6ba0(void* p,int32_t i)
{
    auto* c=(Cache*)p;
    // The table offset is read before the bounds test; the index is zero-extended [V 0x9f6ba5].
    auto* table=(const uint8_t*)c->m_00+*(const uint32_t*)((const uint8_t*)c->m_00+0x4c);
    return uint32_t(i)<count(c,0x22) ? *((const int32_t*)(table+*(const uint32_t*)(table+0x10))+uint32_t(i)) : 0;
}

// @func 0x009f6b50
float sub_09f6b50(Cache* c,uint32_t key)
{
    for (uint32_t i=0;i<count(c,0x22);++i)
        if (uint32_t(sub_09f6ba0(c,i))==key) return ((float*)c->m_20)[i];
    return 0;
}

// @func 0x009f6bc0
Locator sub_09f6bc0(const Cache* c,uint32_t i)
{
    Locator loc=world(c)[i];
    loc.m_rot=normalized(loc.m_rot.m);
    return loc;
}

// @func 0x009f6c30
void sub_09f6c30(Cache* c,uint32_t i,const Locator* loc) { world(c)[i]=*loc; }

// @func 0x009f6c50
Xform* sub_09f6c50(Cache* c,uint32_t i) { return local(c)+i; }

// @func 0x009f6e20
int32_t sub_09f6e20(const Cache* c,int32_t i)
{
    return i>=0 && i<count(c,0xc) ? sub_09bb090(skel(c))[i].m_parent : -1;
}

// @func 0x009f6c60
Xform sub_09f6c60(const Cache* c,uint32_t i)
{
    if (i<count(c,0xe)) return local(c)[i];
    Xform result;
    result.m_scale=_mm_set1_ps(1);
    if (i<count(c,0xc)) {
        int parent=sub_09f6e20(c,i);
        __m128 q=parent<0 ? unitW() : world(c)[parent].m_rot.m;
        __m128 pos=parent<0 ? _mm_setzero_ps() : world(c)[parent].m_pos.m;
        result.m_rot=UnkQ_Mul(UnkQ_Conj(q),world(c)[i].m_rot.m);
        result.m_trans=UnkQ_InvRotate(q,world(c)[i].m_pos.m-pos);
    } else {
        result.m_rot=unitW();
        result.m_trans=_mm_setzero_ps();
    }
    return result;
}

static inline void bindMatrix(const Cache* c,Unk_Mat44* out,uint32_t i)
{
    // Q14: Widen the unsigned bone index before computing the three-row stride.
    auto* r = (const __m128*)sub_09bb0c0(skel(c)) + 3 * static_cast<size_t>(i);
    __m128 x=r[0],y=r[1],z=r[2],w=unitW();
    _MM_TRANSPOSE4_PS(x,y,z,w);
    out->row[0]=x;
    out->row[1]=y;
    out->row[2]=z;
    out->row[3]=w;
}

// @func 0x009f6e60
bool sub_09f6e60(const Cache* c,Unk_Mat44* out,int32_t i) {bindMatrix(c,out,i);return true;} // AL = 1
static inline __m128 cross3(__m128 a,__m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}

// @func 0x009f6ee0
void sub_09f6ee0(void* p,Unk_Mat44* out,int32_t i)
{
    Unk_Mat44 mat;
    bindMatrix((const Cache*)p,&mat,i);
    auto x=mat.row[0].m,y=mat.row[1].m,z=mat.row[2].m,t=_mm_setzero_ps()-mat.row[3].m;
    auto a=cross3(y,z),b=cross3(z,x),c=cross3(x,y),w=_mm_setzero_ps();
    auto inv=_mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(z,c)),w,8);
    _MM_TRANSPOSE4_PS(a,b,c,w);
    out->row[0]=a*inv;
    out->row[1]=b*inv;
    out->row[2]=c*inv;
    out->row[3]=(a*UnkV_Splat0(t)+b*UnkV_Splat1(t)+c*UnkV_Splat2(t))*inv+unitW();
}

// @func 0x009f7040
V sub_09f7040(const Unk_Mat44* m)
{
    auto x=m->row[0].m,y=m->row[1].m,z=m->row[2].m;
    // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
    auto a=UnkV_SafeSqrt(UnkV_Dot3P(x,x));
    auto b=UnkV_SafeSqrt(UnkV_Dot3P(y,y));
    auto c=UnkV_SafeSqrt(UnkV_Dot3P(z,z));
    return V(_mm_unpackhi_ps(_mm_unpackhi_ps(a,c),b));
}

// @func 0x009f7160
void sub_09f7160(Cache* c,uint32_t i,const Xform* value) {local(c)[i]=*value;}

// @func 0x009f7190
void sub_09f7190(void*,uint32_t,float) {} // single ret; arguments from its caller 0x6f4280

// @func 0x009f71a0
void sub_09f71a0() {} // single ret
static inline void composeWorld(Cache* c,const Locator& parent,int i,__m128 scale)
{
    auto& x=local(c)[i];
    auto& out=world(c)[i];
    auto pos=UnkQ_Rotate(parent.m_rot.m,point(x.m_trans.m)*scale)+parent.m_pos.m;
    auto rot=UnkQ_Mul(parent.m_rot.m,x.m_rot.m);
    out.m_pos=pos;
    out.m_rot=rot;
}

// @func 0x009f71b0
void sub_09f71b0(Cache* c,int32_t i)
{
    int parent=sub_09f6e20(c,i);
    if (parent!=-1) composeWorld(c,world(c)[parent],i,UnkV_Splat0(local(c)->m_scale.m));
}

// @func 0x009f7310
void sub_09f7310(Cache* c,const Locator* loc,int joint)
{
    if (!joint) composeWorld(c,*loc,0,UnkV_Splat0(local(c)->m_scale.m));
    else sub_09f71b0(c,joint);
    auto* hierarchy=sub_09bb090(skel(c));
    int first=int32_t(hierarchy[joint].field_08);
    if (first==joint || first==0 || first==-1) return;
    for (int child=first;child!=-1;) {
        sub_09f7310(c,loc,child);
        int next=int32_t(hierarchy[child].field_08>>32);
        if (next==first || next==child) break;
        child=next;
    }
}

// @func 0x009f75e0
void sub_09f75e0(void* p,const Locator* loc)
{
    auto* c=(Cache*)p;
    auto scale=UnkV_Splat0(local(c)->m_scale.m);
    composeWorld(c,*loc,0,scale);
    for (int i=1;i<count(c,0xe);++i) {
        uint32_t parent=sub_09f6e20(c,i);
        composeWorld(c,world(c)[parent],i,scale);
    }
}

// @func 0x009f7830
void sub_09f7830(Cache* c,int i,const V* offset)
{
    int parent=sub_09f6e20(c,i);
    if (parent==-1) return;
    auto& trans=local(c)[i].m_trans;
    trans=trans.m+UnkQ_Rotate(UnkQ_Conj(world(c)[parent].m_rot.m),offset->m);
    sub_09f71b0(c,i);
}

// @func 0x009f7a40
void sub_09f7a40(void* p,int i,const V* rot)
{
    auto* c=(Cache*)p;
    auto& q=local(c)[i].m_rot;
    q=UnkQ_Mul(rot->m,q.m);
    sub_09f71b0(c,i);
}

// @func 0x009f7c20
void sub_09f7c20(Cache* c,int i,const V* rot)
{
    auto& q=local(c)[i].m_rot;
    q=UnkQ_Mul(q.m,rot->m);
    sub_09f71b0(c,i);
}
static inline __m128 rotateInFrame(__m128 frame,__m128 delta,__m128 q)
{
    auto change=UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(frame),delta),frame);
    return normalized(UnkQ_Mul(change,q));
}

// @func 0x009f7e00
void sub_09f7e00(Cache* c,uint32_t i,const V& rot)
{
    int parent=sub_09f6e20(c,i);
    if (parent==-1) return;
    auto& q=local(c)[i].m_rot;
    q=rotateInFrame(world(c)[parent].m_rot.m,rot.m,q.m);
    sub_09f71b0(c,i);
}

// @func 0x009f8120
void sub_09f8120(Cache* c,const V* delta,const Locator* frame)
{
    auto& root=*local(c);
    auto offset=UnkQ_InvRotate(frame->m_rot.m,delta->m);
    root.m_trans=root.m_trans.m+UnkV_Splat0(root.m_scale.m)*offset;
    for (int i=0;i<count(c,0xc);++i) {
        auto& pos=world(c)[i].m_pos;
        pos=pos.m+delta->m;
    }
}

// @func 0x009f81d0
void sub_09f81d0(Cache* c,const V* delta,const Locator* frame)
{
    auto& q=local(c)->m_rot;
    q=rotateInFrame(frame->m_rot.m,delta->m,q.m);
}
