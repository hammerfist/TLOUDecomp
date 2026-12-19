// TU 769. Catmull-Rom interpolation, arc lookup, attachment and diagnostics.
// Layout names inferred from accesses and the manager's public interface.
#include "unk/spline.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
inline void* operator new(size_t,void* p) noexcept {return p;}

using Curve769=Unk_CatmullRom;
#define CATMULL_ROM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/spline/catmull-rom.cpp"
using Data769=Unk_CatmullRomData;
using Segment769=Unk_CatmullRomSegment;
using Vec769=Unk_Vec4;
using Param769=Unk_CatmullRomParam;
using Handle769=Unk_CatmullRomHandle;
template<class T> static T& at769(const void* p,U32 off){return *(T*)((U8*)p+off);}
extern bool g_164387c,g_164387d,g_1520600;
extern float g_15205f4,g_15205f8;
bool g_1520608=true;
void InitCommon(Curve769*,const Data769*,Level*);
void sub_0785ab0(const Curve769*,I32,Segment769*);

// @func 0x00783050
void sub_0783050(Unk_SplineDrawParams* p)
{
    p->field_00=0;
    p->field_08=g_15205f8;
    p->field_0c=g_15205f4;
    p->field_10=g_1643730;
    p->field_11=g_1520600;
    p->field_12=g_164387c;
    p->field_13=g_164387d;
    p->field_14=0;
    p->field_15=1;
    p->field_18=-1;
}

// @func 0x007830b0
void sub_07830b0(Curve769* p)
{
    at769<U32>(p,0)=0;
    p->m_pData=nullptr;
    p->m_pLevel=nullptr;
    for (U32 j=0;j<4;j++) {
        __m128 axis=_mm_setzero_ps();
        axis[j]=1;
        at769<Vec769>(p,32+j*16)=axis;
    }
    p->m_pFdData=nullptr;
    p->m_numTributaries=0;
    memset((U8*)p+128,0,32);
    new((U8*)p+0xb0) BoundFrame;
}

// @func 0x00783120
void sub_0783120(Curve769* p,const Data769* data,Level* level) {InitCommon(p,data,level);}

// @func 0x007835b0
void sub_07835b0(Curve769* p,const Data769* data) {InitCommon(p,data,nullptr);}

// @func 0x007841a0
void sub_07841a0(Curve769* p)
{
    auto* data=p->m_pData;
    bool inactive=true;
    if (data) {
        auto* e=sub_07a3700(0xf57d425d,data->m_numTags,data->m_tags);
        inactive=e&&at769<U32>(e,8)==1;
    }
    p->m_flags=(inactive<<2)|(p->m_flags&~4);
}

// @func 0x007841f0
const float* sub_07841f0(const Curve769* p)
{
    auto* lengths=at769<float*>(p,0x90);
    return !lengths&&g_1520608?at769<float*>(p->m_pData,0x48):lengths;
}

// @func 0x00784220
const float* sub_0784220(const Curve769* p)
{
    auto* table=at769<float*>(p,0x98);
    return !table&&g_1520608?at769<float*>(p->m_pData,0x40):table;
}
#define DATA769(p,fn,line) RECON_ASSERT((p)->m_pData,"m_pData",CATMULL_ROM_FILE,fn,line)

// @func 0x00784d80
const char* sub_0784d80(const Curve769* p) {DATA769(p,"GetName",545);return "";}

// @func 0x00785800
bool sub_0785800(const Curve769* p) {return !(p->m_flags&5);}

// @func 0x00785810
bool sub_0785810(const Curve769* p) {DATA769(p,"IsLooped",641);return ((const U8*)&p->m_pData->pad_14)[3]>>7;}

// @func 0x00785870
U32 sub_0785870(const Curve769* p)
{
    DATA769(p,"GetControlPointCount",647);
    // IsLooped validates the data before the point count is read.
    const bool looped=sub_0785810(p);
    return p->m_pData->field_28+looped;
}

// Looped curves count their starting point again at the end. An open
// curve with N points has N-1 segments unless it is empty.
static U32 segmentCount769(const Curve769* p)
{
    const U32 points=sub_0785870(p);
    return points ? points-1 : 0;
}

// @func 0x00785910
U32 sub_0785910(const Curve769* p)
{
    DATA769(p,"GetUniqueControlPointCount",654);
    return p->m_pData->field_28;
}

// @func 0x00785970
U32 sub_0785970(const Curve769* p,I32 i)
{
    DATA769(p,"ConstrainControlPointIndex",660);
    I32 n=sub_0785910(p);
    RECON_ASSERT(n,"uniquePointCount != 0",CATMULL_ROM_FILE,"ConstrainControlPointIndex",663);
    if (sub_0785810(p)) return I32(U32(i)+U32(n))%n;
    return i>=n?n-1:i<0?0:i;
}

// @func 0x00785ea0
float sub_0785ea0(const Curve769* p)
{
    DATA769(p,"GetTotalArcLength",771);
    auto* lengths=sub_07841f0(p);
    RECON_ASSERT(lengths,"afCumulSegArcLen",CATMULL_ROM_FILE,"GetTotalArcLength",774);
    U32 n=sub_0785870(p);
    if(n==0||n==1) return 0.f;
    return lengths[n-2];
}

// @func 0x00785ff0
float sub_0785ff0(const Curve769* p,U32 i)
{
    auto* lengths=sub_07841f0(p);
    return i?lengths[i]-lengths[i-1]:lengths[i];
}

// @func 0x00787470
float sub_0787470(const Curve769* p,U32 i)
{
    (void)sub_0785870(p);
    return i?sub_07841f0(p)[i-1]:0.f;
}

// @func 0x00783780
Vec769 sub_0783780(const Curve769* p,I32 index)
{
    Segment769 seg;
    sub_0785ab0(p,index,&seg);
    return seg.m_p[2].m-seg.m_p[1].m;
}

// @func 0x007865b0
Vec769 sub_07865b0(const Curve769* p,I32 index,float t)
{
    Segment769 seg;
    sub_0785ab0(p,index,&seg);
    auto a=seg.m_p[1].m;
    return a+_mm_set1_ps(t)*(seg.m_p[2].m-a);
}

// @func 0x0078aff0
void sub_078aff0(Handle769* h) {h->m_index=~0u;h->m_pData=nullptr;}

// @func 0x0078b000
void sub_078b000(Handle769* h,const Curve769* p)
{
    sub_078aff0(h);
    if (!p) return;
    auto* data=p->m_pData;
    for (I32 i=0;i<300;i++)   // signed: jl at 0x78b06f
        if (sub_0782cd0(&g_1643670)[i].m_pSplineData&&sub_0782cd0(&g_1643670)[i].m_spline.m_pData==data) {
            h->m_index=i;
            h->m_pData=data;
            return;
        }
}
static void relocate769(uintptr_t& q,I64 delta,uintptr_t low,uintptr_t high)
{
    if (q&&q>=low&&q<high) q+=delta;
}

// @func 0x0078b500
void sub_078b500(Data769* data,I64 delta,uintptr_t low,uintptr_t high)
{
    const int offsets[]={32,48,64,72,80};
    for (int off:offsets) relocate769(at769<uintptr_t>(data,off),delta,low,high);
}

// @func 0x0078b3f0
void sub_078b3f0(Curve769* p,I64 delta,uintptr_t low,uintptr_t high)
{
    if (p->m_pData) sub_078b500((Data769*)p->m_pData,delta,low,high);
    const int offsets[]={16,112,144,152};
    for (int off:offsets) relocate769(at769<uintptr_t>(p,off),delta,low,high);
}

// @func 0x0078b9e0
void sub_078b9e0(Curve769** pp,I64 delta,uintptr_t low,uintptr_t high)
{
    if (*pp) sub_078b3f0(*pp,delta,low,high);
    relocate769(at769<uintptr_t>(pp,0),delta,low,high);
}
struct Channels769 {
    U32 points,count;
    struct Channel {U32 key,type;const void* values;} *channels;
};

// @func 0x0078b880
I32 sub_078b880(const Channels769* table,U32 key,U32 mask)
{
    for (U32 j=0;j<table->count;j++) {
        auto& ch=table->channels[j];
        if (ch.key==key) return mask&(1u<<ch.type)?I32(j):-1;
    }
    return -1;
}
template<class T> static T read769(const Channels769* table,U32 key,U32 i,T fallback,U32 mask)
{
    if (i>=table->points) return fallback;
    int j=sub_078b880(table,key,mask);
    if (j<0) return fallback;
    return *(const T*)((const char*)table->channels[j].values + i*4);   // 32-bit byte offset (shl edx,2)
}
// Q14: Test the loop flag in the high byte of the flags word.
static U32 wrap769(const Data769* d,U32 i)
{
    return d->field_28 == i && (((const U8*)&d->pad_14)[3] & 0x80) ? 0 : i;
}

// @func 0x0078b620
U32 sub_078b620(const Channels769* tab,U32 key,U32 i,U32 def)
{
    return read769(tab,key,i,def,9);
}

// @func 0x0078b590
U32 sub_078b590(const Data769* d,U32 key,U32 i,U32 def)
{
    // Q14: Wrap the point index before testing the channel table.
    const U32 point = wrap769(d,i);
    auto* tab=at769<Channels769*>(d,0x50);
    return tab?sub_078b620(tab,key,point,def):0;
}

// @func 0x0078b720
I32 sub_078b720(const Channels769* tab,U32 key,U32 i,I32 def)
{
    return read769(tab,key,i,def,2);
}

// @func 0x0078b690
I32 sub_078b690(const Data769* d,U32 key,U32 i,I32 def)
{
    // Q14: Wrap the point index before testing the channel table.
    const U32 point = wrap769(d,i);
    auto* tab=at769<Channels769*>(d,0x50);
    return tab?sub_078b720(tab,key,point,def):0;
}

// @func 0x0078b820
float sub_078b820(const Channels769* tab,U32 key,U32 i,float def)
{
    return read769(tab,key,i,def,4);
}

// @func 0x0078b780
float sub_078b780(const Data769* d,U32 key,U32 i,float def)
{
    U32 j=wrap769(d,i);
    auto* tab=at769<Channels769*>(d,0x50);
    return tab?sub_078b820(tab,key,j,def):0;
}
struct Array769 {U32 count;Vec769* points;};

// @func 0x0078b8d0
Curve769* sub_078b8d0(const Array769* src)
{
    auto* data=(Data769*)operator new(0x58);
    memset(data,0,0x58);
    data->field_28=src->count;
    data->m_points=new Vec769[src->count];
    memcpy(data->m_points,src->points,16*src->count);
    if (src->count==2) data->pad_14=0x40000000;
    auto* p=new Curve769;
    InitCommon(p,data,nullptr);
    return p;
}

void sub_0c6eb80(Vec769*,const Vec769&);
float sub_1085fb0(float angle,I32 cosine,I32 mode);
static __m128 splat769(float n){return _mm_set1_ps(n);}
static float dot769(__m128 a,__m128 b)
{
    auto v=a*b;
    return v[0]+v[1]+v[2]+v[3];
}
static float len769(__m128 a){return sqrtf(dot769(a,a));}
static Locator parent769(const Curve769* p)
{
    auto loc=*at769<BoundFrame>(p,0xb0).GetParentSpace();
    if (p->m_flags&16) {
        Vec769 angles;
        const Vec769 rotation=loc.m_rot;
        sub_0c6eb80(&angles,rotation);
        float h=angles.m[1]*.5f;
        const float sine=sub_1085fb0(h,0,0);
        const float cosine=sub_1085fb0(h,1,0);
        const __m128 axis=_mm_setr_ps(0,1,0,0)*splat769(sine);
        const __m128 rot=_mm_blend_ps(axis,splat769(cosine),8);
        loc.m_rot=rot*UnkV_RsqrtNR(UnkV_Dot4(rot,rot));
    }
    return loc;
}
static Vec769 move769(const Locator& loc,Vec769 v)
{
    return loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,v.m);
}

// @func 0x00785470
Vec769 sub_0785470(const Curve769* p)
{
    auto sphere=at769<Vec769>(p,0x60);
    auto center=move769(parent769(p),sphere);
    center.m[3]=sphere.m[3];
    return center;
}

// @func 0x007855e0
Vec769 sub_07855e0(const Curve769* p,I32 index)
{
    U32 n=sub_0785910(p),i=U32(index);
    i=sub_0785810(p)?i%n:(i<n?i:n-1);
    auto loc=parent769(p);
    return move769(loc,p->m_pData->m_points[i]);
}

// @func 0x00784f40
Segment769 sub_0784f40(const Curve769* p,U32 segment)
{
    U32 n=sub_0785870(p);
    U32 last=n?n-2:~0u;
    RECON_ASSERT(segment<=last,"iSegment <= iLastSegment",CATMULL_ROM_FILE,"GetSegment",614);
    Segment769 result;
    result.m_p[0]=sub_07855e0(p,segment?segment-1:0);
    result.m_p[1]=sub_07855e0(p,segment);
    result.m_p[2]=sub_07855e0(p,segment+1);
    result.m_p[3]=sub_07855e0(p,segment==last?segment+1:segment+2);
    return result;
}

// @func 0x00785ab0
void sub_0785ab0(const Curve769* p,I32 i,Segment769* out)
{
    I32 n=sub_0785870(p);
    I32 indices[]={i-1,i,i+1,i+2};
    if (sub_0785810(p)) {
        if (i<=0) indices[0]=n-2;
        indices[2]%=n-1;
        indices[3]%=n-1;
    } else {
        if (!i) indices[0]=i;
        if (i==n-2) indices[3]=i+1;
    }
    bool bound=at769<U8>(p,0xa0);
    Locator loc;
    if (bound) loc=parent769(p);
    for (int j=0;j<4;j++) {
        auto v=p->m_pData->m_points[indices[j]];
        if (bound) v=move769(loc,v);
        v.m[3]=1;
        out->m_p[j]=v;
    }
}
static Unk_Mat44 coefficients769(const Curve769* p,I32 i)
{
    auto* basis=sub_0782320();
    Segment769 seg;
    sub_0785ab0(p,i,&seg);
    Unk_Mat44 c;
    for (int j=0;j<4;j++) {
        auto row=basis->row[j].m;
        auto v=seg.m_p[0].m*splat769(row[0]);
        for (int k=1;k<4;k++) v+=seg.m_p[k].m*splat769(row[k]);
        v[3]=row[3];
        c.row[j]=v;
    }
    return c;
}
// The m_pData assert sits in each caller, with the caller's own line, where the original has one.
static bool linear769(const Curve769* p)
{
    return (p->m_pData->pad_14&0x40000000)!=0;
}
static Vec769 position769(const Unk_Mat44& m,float t)
{
    auto* r=m.row;
    auto v=r[0].m*splat769(t*t*t)+r[1].m*splat769(t*t)+r[2].m*splat769(t)+r[3].m;
    v[3]=1;
    return v;
}
static Vec769 tangent769(const Unk_Mat44& m,float t)
{
    auto* r=m.row;
    auto v=r[0].m*splat769(t*t*3)+r[1].m*splat769(t+t)+r[2].m;
    v[3]=0;
    return v;
}

// @func 0x00786340
Vec769 sub_0786340(const Curve769* p,I32 i,float t)
{
    DATA769(p,"EvaluatePointLocal",1005);
    return linear769(p)?sub_07865b0(p,i,t):position769(coefficients769(p,i),t);
}

// @func 0x00786600
Vec769 sub_0786600(const Curve769* p,I32 i,const Unk_Mat44* m,float t)
{
    DATA769(p,"EvaluatePointLocal",1024);
    return linear769(p)?sub_07865b0(p,i,t):position769(*m,t);
}

// @func 0x00786720
Vec769 sub_0786720(const Curve769* p,I32 i,float t)
{
    DATA769(p,"EvaluateDerivativeLocal",1040);
    if (!linear769(p)) return tangent769(coefficients769(p,i),t);
    auto dir=sub_0783780(p,i);
    if (i&&t==0) return dir.m*splat769(.5f)+sub_0783780(p,i-1).m;
    return dir;
}

// @func 0x007869c0
Vec769 sub_07869c0(const Curve769* p,I32 i,const Unk_Mat44* m,float t)
{
    DATA769(p,"EvaluateDerivativeLocal",1068);
    return linear769(p)?sub_0786720(p,i,t):tangent769(*m,t);
}

// @func 0x00786aa0
void EvaluateLocal(const Curve769* p,I32 i,float t,Vec769* pos,Vec769* velocity,Vec769* unit)
{
    DATA769(p,"EvaluateLocal",1082);
    if (linear769(p)) {
        *pos=sub_07865b0(p,i,t);
        *velocity=sub_0783780(p,i);
    } else {
        auto m=coefficients769(p,i);
        *pos=position769(m,t);
        *velocity=tangent769(m,t);
    }
    auto v=velocity->m;
    float sq=dot769(v,v);
    *unit=sq>1.e-30f?v/splat769(sqrtf(sq)):_mm_setr_ps(1,0,0,0);
}
struct Integral769 {const Curve769* p;I32 index;Unk_Mat44 m;};
float sub_0c6ecd0(float(*)(void*,float),void*,U32,float,float);

// @func 0x00786210
float sub_0786210(void* ctx,float x)
{
    auto* q=(Integral769*)ctx;
    const __m128 tangent=sub_07869c0(q->p,q->index,&q->m,x).m;
    return UnkV_SafeSqrt(UnkV_Dot3(tangent,tangent))[0];
}

// @func 0x00786030
float sub_0786030(const Curve769* p,I32 index,float t)
{
    Integral769 arg={p,index,coefficients769(p,index)};
    return sub_0c6ecd0(sub_0786210,&arg,3,0,t);
}

// @func 0x00786fc0
float sub_0786fc0(const Curve769* p,U32 index)
{
    const U32 points=sub_0785870(p);
    const U32 segments=points?points-1:0;
    if(!segments) return 0;
    const float count=float(segments);   // converted before the index [V 0x78706d]
    return float(index)/count;
}

// @func 0x00786e20
Param769 sub_0786e20(const Curve769* p,float t)
{
    U32 count=sub_0785870(p);
    if (!(t>=0)||count<=1) return {0,0};
    if (sub_0785810(p)) {
        t=__builtin_fmodf(t,1.f);
        if (t<0) t+=1;
    }
    if (t>=1) return {I32(count-2),1};
    float segment=(count-1)*t;
    const __m128 value=_mm_set_ss(segment);
    const __m128 base=_mm_round_ss(value,value,_MM_FROUND_TO_NEG_INF|_MM_FROUND_NO_EXC);
    return {I32(_mm_cvttss_si64(base)),segment-_mm_cvtss_f32(base)};
}


// @func 0x00787090
float LocalArcLengthToLocalParam(const Curve769* p,U32 segment,float arc)
{
    float length=sub_0785ff0(p,segment);
    if (!(length>0)) return 0;
    float t=arc/length;
    if (t<=0) return 0;
    if (t>=1) return 1;
    DATA769(p,"LocalArcLengthToLocalParam",1179);
    if (linear769(p)) return t;
    auto* table=sub_0784220(p)+31*segment;
    int i=I32(__builtin_floorf(t*32));
    float low=i==0?0:table[i-1];
    float high=i>30?1:table[i];
    return high>low?low+(t-i/32.f)*(high-low)*32:low;
}

// @func 0x00787200
Param769 sub_0787200(const Curve769* p,const I32* hint,float arc)
{
    U32 n=sub_0785870(p);
    float total=sub_0785ea0(p);
    Param769 result={0,0};
    if (n>1&&total>0) {
        if (sub_0785810(p)) {
            arc=__builtin_fmodf(arc,total);
            if (arc<0) arc+=total;
        }
        if (arc>=total) result={I32(n)-2,1};
        else if (arc>0) {
            U32 i=hint&&U32(*hint)<n-1?U32(*hint):0;
            auto* lengths=sub_07841f0(p);
            result={I32(n)-2,1};
            for (U32 j=1;j<n;j++,i=(i+1)%(n-1)) {
                float start=i?lengths[i-1]:0;
                if (arc>=start&&arc<lengths[i]) {
                    result={I32(i),LocalArcLengthToLocalParam(p,i,arc-start)};
                    break;
                }
            }
        }
    }
    if (hint) *const_cast<I32*>(hint)=result.m_segment; // written on all paths at 0x787433
    return result;
}

// @func 0x0078b090 sym=_ZN10FdIteratorC2EPK14Unk_CatmullRom
FdIterator::FdIterator(const Curve769* p)
    :m_cur{},m_step(0),m_uNumSteps(0),m_segment(0),m_numSegments(0),m_pFd(nullptr)
{
    if (p->m_pData&&p->m_pFdData) {
        m_pFd=p->m_pFdData;
        U32 count=sub_0785870(p);
        m_numSegments=count?count-1:0;
        m_cur=m_pFd[0];
        m_uNumSteps=U32(m_cur.m_steps.m[0]);
        RECON_ASSERT(m_uNumSteps<10000,"m_uNumSteps < 10000",CATMULL_ROM_FILE,"FdIterator",2183);
    }
    auto loc=parent769(p);
    m_locPos=loc.m_pos;
    m_locRot=loc.m_rot;
}

// @func 0x0078b260
Param769 sub_078b260(const Curve769* p,const Vec769* point,I32 i)
{
    Segment769 seg;
    sub_0785ab0(p,i,&seg);
    auto a=seg.m_p[1].m,delta=seg.m_p[2].m-a;
    const __m128 sq=UnkV_Dot3(delta,delta);
    const __m128 length=UnkV_SafeSqrt(sq);
    const __m128 dir=UnkV_NormalizeOr(delta,sq,_mm_setr_ps(1,0,0,0));
    const float d=UnkV_Dot3(dir,point->m-a)[0];
    const __m128 nearest=d>length[0]?seg.m_p[2].m:d>0?a+dir*splat769(d):a;
    const __m128 offset=nearest-a;
    const __m128 t=UnkV_SafeSqrt(UnkV_Dot3(offset,offset))*UnkV_RecipNR(length);
    // MINPS selects its second operand for an unordered fraction (zero length).
    return {i,_mm_max_ps(_mm_min_ps(t,splat769(1)),_mm_setzero_ps())[0]};
}

// @func 0x00788980
float sub_0788980(Curve769* p,Vec769* point,I32 first,I32 last)
{
    I32 count=I32(sub_0785870(p))-1;
    if (first<0) first=0;
    if (last<0||last>count) last=count;
    float t=sub_0787b80(p,point,first,nullptr);
    const __m128 low=_mm_set_ss(float(first)/count);
    const __m128 high=_mm_set_ss(float(last)/count);
    return _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(t),low),high));
}

void sub_0c741f0(Vec769*,const Vec769&);
void sub_0c742a0(Vec769*,const Vec769&,const Vec769&);

// @func 0x00784dd0
Locator sub_0784dd0(const Curve769* p){return parent769(p);}

// @func 0x007850f0
Segment769 sub_07850f0(const Segment769& s)
{
    // Bezier^-1 * Catmull-Rom, reduced to endpoint tangents.
    Segment769 out;
    out.m_p[0]=s.m_p[1];
    out.m_p[3]=s.m_p[2];
    auto k=splat769(1.f/6);
    out.m_p[1]=s.m_p[1].m+(s.m_p[2].m-s.m_p[0].m)*k;
    out.m_p[2]=s.m_p[2].m-(s.m_p[3].m-s.m_p[1].m)*k;
    return out;
}

// @func 0x00784ed0
Vec769 sub_0784ed0(const Curve769* p,U32 segment)
{
    auto points=sub_07850f0(sub_0784f40(p,segment));
    Vec769 s;
    sub_0c742a0(&s,points.m_p[0],points.m_p[3]);
    sub_0c741f0(&s,points.m_p[1]);
    sub_0c741f0(&s,points.m_p[2]);
    return s;
}

// @func 0x00783f10
Vec769 sub_0783f10(const Curve769* p)
{
    const auto start=sub_0786e20(p,0);
    const auto first=sub_0786340(p,start.m_segment,start.m_t);
    const auto end=sub_0786e20(p,1);
    const auto last=sub_0786340(p,end.m_segment,end.m_t);
    Vec769 s;
    sub_0c742a0(&s,first,last);
    for(U32 i=0,n=segmentCount769(p);i<n;i++){
        auto points=sub_07850f0(sub_0784f40(p,i));
        for(auto& q:points.m_p) sub_0c741f0(&s,q);
    }
    return s;
}

// @func 0x007840c0
void transformVertsToWorldSpace(Curve769* p,const Locator& loc)
{
    DATA769(p,"transformVertsToWorldSpace",536);
    for(U32 i=0;i<p->m_pData->field_28;i++){
        auto& v=p->m_pData->m_points[i];
        v=move769(loc,v);
    }
}

// @func 0x007837c0
void sub_07837c0(Curve769* p)
{
    U32 segments=segmentCount769(p);
    auto table=at769<float*>(p,0x98);
    RECON_ASSERT(table,"m_afArcLengthToLocalParam != NULL",CATMULL_ROM_FILE,"calcSegmentArcLengths",851);
    RECON_ASSERT(p->m_pData && !linear769(p),"m_pData && !m_pData->m_flags.m_bLinear",
                 CATMULL_ROM_FILE,"calcSegmentArcLengths",852);
    float sum=0;
    for(U32 i=0;i<segments;i++,table+=31){
        Integral769 arg={p,I32(i),coefficients769(p,i)};
        float length=sub_0c6ecd0(sub_0786210,&arg,3,0,1);
        at769<float*>(p,0x90)[i]=sum+=length;
        for(int j=0;j<31;j++){
            float target=(j+1)/32.f, t=target;
            for(int step=0;step<7;step++){
                float error=sub_0c6ecd0(sub_0786210,&arg,3,0,t)/length-target;
                if(error*error<1.e-14f)break;
                float speed=sub_0786210(&arg,t)/length;
                if(!(speed>0))break;
                t-=error/speed;
            }
            table[j]=t;
        }
        // Clear invalid and reversed samples, interpolate each resulting gap.
        for(int pass=0;pass<3;pass++){
            bool dirty=false;
            for(int j=0;j<31;j++){
                if(!(table[j]>0&&table[j]<1)){table[j]=0;dirty=true;continue;}
                if(j&&table[j]<table[j-1]){table[j]=table[j-1]=0;dirty=true;}
            }
            if(!dirty)break;
            for(int j=0;j<31;j++){
                if(table[j]!=0)continue;
                int end=j+1;
                while(end<31&&!(table[end]>0))end++;
                float v=j?table[j-1]:0;
                float delta=((end==31?1:table[end])-v)/(end-j+1);
                for(;j<end;j++)table[j]=v+=delta;
            }
        }
    }
}
static void linearLengths769(Curve769* p,U32 count)
{
    float sum=0;
    for(U32 i=0;i<count;i++){
        Segment769 segment;
        sub_0785ab0(p,i,&segment);
        const auto delta=segment.m_p[2].m-segment.m_p[1].m;
        sum+=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
        at769<float*>(p,0x90)[i]=sum;
    }
}

// @func 0x007835c0
void sub_07835c0(Curve769* p)
{
    const U32 segments=segmentCount769(p);
    if(linear769(p))linearLengths769(p,segments);
    else{
        at769<float*>(p,0x90)=at769<float*>(p->m_pData,0x48);
        at769<float*>(p,0x98)=at769<float*>(p->m_pData,0x40);
        sub_07837c0(p);
    }
    at769<Vec769>(p,0x60)=sub_0783f10(p);
}

U32 g_1643880;
bool g_1643884;
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);

// @func 0x00783130
void InitCommon(Curve769* p,const Data769* d,Level* level)
{
    at769<U64>(p,8)=0;
    p->m_pLevel=level;
    p->m_pFdData=nullptr;
    p->m_numTributaries=0;
    memset((U8*)p+128,0,32);
    at769<BoundFrame>(p,0xb0)=BoundFrame();
    at769<U8>(p,0xa0)=0;
    at769<U32>(p,0)=2;
    U32 keys[]={0xf57d425d,0x35ee628,0x40ab6f86};
    for(U32 i=0;i<3;i++){
        auto* e=sub_07a3700(keys[i],d->m_numTags,d->m_tags);
        if(e&&at769<U32>(e,8)==1)p->m_flags|=4<<i;
    }
    if(d->field_08){
        auto h=at769<Unk_ProcessHandle>((void*)d->field_08,0x30);
        if(Unk_ProcessFromHandle(h.m_pRec,h.m_id)){
            sub_0c84610(6);
            sub_0c84a70("CATMULL ROM SPLINE INITED AFTER PARENT SPAWNER PROCESS HAS SPAWNED!\n");
        }
        p->m_flags|=1;
    }
    p->m_pData=d;
    if(level)for(U32 i=0;i<d->field_28;i++)d->m_points[i].m+=at769<Vec769>(level,32).m;
    U32 n=segmentCount769(p);
    if(n){
        if(n==1)const_cast<Data769*>(d)->pad_14|=0x40000000;
        if(linear769(p)){
            auto* lengths=new float[n];
            if(g_1520608)at769<float*>(d,0x48)=lengths;
            at769<float*>(p,0x90)=lengths;
            linearLengths769(p,n);
        }else if(!g_1520608||(!level&&!at769<float*>(d,0x48))){
            at769<float*>(p,0x90)=new float[n];
            at769<float*>(p,0x98)=new float[31*n];
            g_1643880+=128*n;
            sub_07837c0(p);
            if(g_1643884){
                RECON_ASSERT(at769<U32>(d,0x38)==31,"kArcLengthToLocalPointsPerSegment == splineData.m_arcLengthToLocalPointsPerSegment",
                             CATMULL_ROM_FILE,"InitCommon",336);
                RECON_ASSERT(at769<void*>(d,0x40),"splineData.m_afArcLengthToLocalParam != NULL",CATMULL_ROM_FILE,"InitCommon",337);
            }
        }
    }
    at769<Vec769>(p,0x60)=sub_0783f10(p);
}
static Vec769 rotate769(const Unk_Mat44& m,Vec769 v)
{
    return at769<Vec769>(&m,0).m*splat769(v.m[0])+at769<Vec769>(&m,16).m*splat769(v.m[1])+at769<Vec769>(&m,32).m*splat769(v.m[2]);
}

// @func 0x00784250
void sub_0784250(Curve769* p,const Unk_Mat44& m)
{
    DATA769(p,"changeSpace",444);
    auto pos=at769<Vec769>(&m,48).m;
    for(U32 i=0;i<p->m_pData->field_28;i++){
        auto& v=p->m_pData->m_points[i];
        v=rotate769(m,v).m+pos;
    }
    auto& sphere=at769<Vec769>(p,0x60);
    auto radius=sphere.m[3];
    sphere=rotate769(m,sphere).m+pos;
    sphere.m[3]=radius;
    if(p->m_pFdData)for(U32 i=0,n=segmentCount769(p);i<n;i++){
        auto& f=p->m_pFdData[i];
        f.m_point=rotate769(m,f.m_point).m+pos;
        f.m_d1=rotate769(m,f.m_d1);
        f.m_d2=rotate769(m,f.m_d2);
        f.m_d3=rotate769(m,f.m_d3);
    }
}

static Unk_Mat44 matrix769(Locator loc)
{
    Unk_Mat44 m;
    for(U32 i=0;i<3;i++){
        auto v=_mm_setzero_ps();v[i]=1;
        at769<Vec769>(&m,16*i)=UnkQ_Rotate(loc.m_rot.m,v);
    }
    loc.m_pos.m[3]=1;
    at769<Vec769>(&m,48)=loc.m_pos;
    return m;
}
static Locator relative769(const Locator& a,const Locator& b)
{
    return Locator(UnkQ_InvRotate(a.m_rot.m,b.m_pos.m-a.m_pos.m),UnkQ_Mul(UnkQ_Conj(a.m_rot.m),b.m_rot.m));
}

// @func 0x007844e0
void sub_07844e0(Curve769* p,NdGameObject* obj)
{
    auto* d=p->m_pData;
    if(!d||!d->field_08)return;
    Unk_Binding binding;
    if(obj){
        auto* e=sub_07a3700(0x990eb6f7,d->m_numTags,d->m_tags);
        U32 id=0;
        if(e&&at769<U32>(e,4)==4)id=at769<U32>(e,8);
        else if(e&&at769<U32>(e,4)==3)id=StringToStringId(at769<const char*>(e,8),true);
        using Body=RigidBody*(*)(NdGameObject*,U32);
        binding=Unk_Binding(at769<Body>(at769<void*>(obj,0),0x418)(obj,id));
    }
    auto& frame=at769<BoundFrame>(p,0xb0);
    if(frame==binding)return;
    auto& stored=at769<Unk_Mat44>(p,32);
    if(frame.IsValid())sub_0784250(p,stored);
    if(binding.IsValid()){
        RECON_ASSERT(obj,"pGo",CATMULL_ROM_FILE,"setParent",515);
        auto* spawner=(EntitySpawner*)obj->vf_138();
        RECON_ASSERT(spawner,"pParentSpawner",CATMULL_ROM_FILE,"determineWorldToFrameTransform",421);
        auto spawn=sub_07968d0(spawner);
        auto body=binding.RefreshParentSpace();
        auto world=at769<BoundFrame>(obj,0xd0).GetLocatorWs();
        auto relative=relative769(body,world);
        Locator local(UnkQ_Rotate(relative.m_rot.m,-UnkQ_InvRotate(spawn.m_rot.m,spawn.m_pos.m))+relative.m_pos.m,
                      UnkQ_Mul(relative.m_rot.m,UnkQ_Conj(spawn.m_rot.m)));
        stored=matrix769(relative769(local,Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1))));
        sub_0784250(p,matrix769(local));
        p->m_flags&=~1;
    }else p->m_flags|=1;
    at769<U8>(p,0xa0)=1;
    frame.sub_0a7c150(binding);
}
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0776450(Unk_SsManager*,int,const char*,...);

// @func 0x00789590
bool sub_0789590(float* out,StringId32 curveId,StringId32 entityId,const char* who)
{
    auto* entity=sub_07a0730(Unk_GetLevelMgr(),entityId);
    auto* curve=entity?sub_07824a0(&g_1643670,curveId,0):nullptr;
    if(!curve){*out=__FLT_MAX__;return false;}
    auto v=sub_0796a00(entity).m_pos;
    v.m[3]=1;
    I32 hint=-1;
    float arc=sub_0788d20(curve,&v,&hint);
    sub_0776450(&g_1642b90,1,"%s '%s' = %.2f meters (%s)",who,"",arc,"");
    *out=arc;
    return true;
}
static U32 g_16438ac;   // direct accesses, this TU only [V 0x78af6f]

// @func 0x0078add0
void sub_078add0(const Curve769* p,U32 index,const Vec769* sphere,const Vec769* inner)
{
    auto* d=p->m_pData;
    if(!d)return;
    for(U32 i=0;i<d->field_28;i++){
        auto q=sub_07855e0(p,i);q.m[3]=0;
        if(!sub_0c743f0(q,*sphere)||!sub_0c743f0(q,*inner))continue;
        char buf[512];
        if(g_1643733)sprintf(buf,"%u:%.2f m (%s)",index,i?sub_07841f0(p)[i-1]:0,"");
        else sprintf(buf,"%u:%u (%s)",index,i,"");
        U32 size=strlen(buf);
        if(size>g_16438ac)g_16438ac=size;
        RECON_ASSERT(size<511,"len < sizeof(label)/sizeof(label[0]) - 1",CATMULL_ROM_FILE,"DrawPoints",2113);
    }
}


// @func 0x00787530
Vec769 sub_0787530(const Curve769* p,const Vec769* point,I32 hint,I32* out)
{
    I32 count=segmentCount769(p);
    if(out)*out=0;
    if(!count)return _mm_setzero_ps();
    I32 start=hint>=0&&hint<=count?hint:0;
    I32 limit=sub_0785810(p)?start+count:count;
    I32 cutoff=count/6>3?count/6:3;
    float best=__FLT_MAX__,param=0;
    I32 rising=0,previous=start;
    auto a=sub_07855e0(p,start).m;
    for(I32 i=start;i<limit;i++){
        auto b=sub_07855e0(p,i+1).m;
        auto delta=b-a,rel=point->m-a;
        float len2=dot769(delta,delta);
        float f=len2<__FLT_EPSILON__?0:dot769(rel,delta)/len2;
        f=f<0?0:f>1?1:f;
        float distance=len769(rel-delta*splat769(f));
        if(distance<best){
            I32 segment=i%p->m_pData->field_28;
            best=distance;
            param=segment+f;
            if(out)*out=segment;
        }else if(hint!=-1&&distance>best){
            rising=previous==i-1?rising+1:0;
            if(rising>=cutoff)break;
            previous=i;
        }
        a=b;
    }
    return splat769(param/count);
}
static float closest769(Curve769* p,const Vec769* point,I32 hint,void* out,bool monotonic)
{
    float t=sub_0787530(p,point,hint,(I32*)out).m[0];
    const U32 segments=sub_0785870(p)-1;
    if(linear769(p))return t;
    float last=__FLT_MAX__,prev=t;
    for(int step=0;step<4;step++){
        auto q=sub_0786e20(p,t);
        auto m=coefficients769(p,q.m_segment);
        auto tangent=tangent769(m,q.m_t).m;
        auto delta=point->m-position769(m,q.m_t).m;
        float dist=dot769(delta,delta);
        if(monotonic&&last<dist)return prev;
        last=dist;
        prev=t;
        t+=dot769(delta,tangent)/(dot769(tangent,tangent)*segments);
        if(t<0){if(!sub_0785810(p))return 0;t+=1;}
        else if(t>1){if(!sub_0785810(p))return 1;t-=1;}
    }
    return t;
}

// @func 0x00787b80
float sub_0787b80(Curve769* p,const Vec769* point,I32 hint,void* out)
{
    return closest769(p,point,hint,out,false);
}

// @func 0x00788230
float sub_0788230(Curve769* p,const Vec769* point,I32 hint,void* out)
{
    return closest769(p,point,hint,out,true);
}

// @func 0x00788a80
float sub_0788a80(const Curve769* p,float t)
{
    if(!p->m_pData)return 0;
    auto q=sub_0786e20(p,t);
    return sub_0786030(p,q.m_segment,q.m_t)+sub_0787470(p,q.m_segment);
}

// @func 0x00788d20
float sub_0788d20(const Curve769* p,const void* pos,I32* hint)
{
    if(!p->m_pData)return 0;
    return sub_0788a80(p,sub_0787b80(const_cast<Curve769*>(p),(const Vec769*)pos,hint?*hint:-1,hint));
}

// @func 0x00788fd0
float sub_0788fd0(Curve769* p,const Vec769* pos,Vec769* closest,float* param,I32* hint)
{
    if(!p->m_pData){*param=0;return 0;}
    float t=sub_0787b80(p,pos,hint?*hint:-1,hint);
    auto q=sub_0786e20(p,t);
    float arc=sub_0786030(p,q.m_segment,q.m_t)+sub_0787470(p,q.m_segment);
    Vec769 velocity,unit;
    EvaluateLocal(p,q.m_segment,q.m_t,closest,&velocity,&unit);
    *param=t;
    return arc;
}

// @func 0x007892e0
float sub_07892e0(const Curve769* p,const Vec769* point,I32 first,I32 last)
{
    if(!p->m_pData)return 0;
    return sub_0788a80(p,sub_0788980(const_cast<Curve769*>(p),const_cast<Vec769*>(point),first<0?0:first,last));
}

// @func 0x00789670
float sub_0789670(Curve769* p,float t,float distance)
{
    static const __m128 maxStep=splat769(.1f);
    __m128 param=splat769(t);
    __m128 remaining=splat769(distance);
    while(fabsf(remaining[0])>.0001f&&param[0]>=0&&param[0]<=1){
        const __m128 step=remaining[0]>maxStep[0]?maxStep:
                          remaining[0]<-maxStep[0]?-maxStep:remaining;
        const auto q=sub_0786e20(p,param[0]);
        const __m128 tangent=sub_0786720(p,q.m_segment,q.m_t).m;
        const __m128 length=UnkV_SafeSqrt(UnkV_Dot3(tangent,tangent));
        const __m128 speed=length*splat769(float(segmentCount769(p)));
        remaining-=step;
        param+=step*UnkV_RecipNR(speed);
    }
    return _mm_min_ps(splat769(1),_mm_max_ps(_mm_setzero_ps(),param))[0];
}
float g_152060c=10,g_1520610=13;

// @func 0x00789950
void sub_0789950(const Curve769* p)
{
    U32 segments=segmentCount769(p);
    for(U32 i=0;i<segments;i++){
        if(sub_0785ff0(p,i)==0)continue;
        float t=0;
        do{
            sub_0786030(p,i,t);
            if(t>=1)break;
            t+=1/g_152060c;
        }while(true);
    }
    for(U32 i=0;i<segments;i++){
        float length=sub_0785ff0(p,i);
        if(length==0)continue;
        float step=length/g_1520610;
        for(float arc=0;;arc+=step){
            sub_0786030(p,i,LocalArcLengthToLocalParam(p,i,arc));
            if(arc>=length-step*.5f)break;
        }
    }
}

void* sub_0aa82a0(U32);
bool sub_0aaae10(const void*,const Vec769*);
float sub_0a74fe0();
float g_1520604=5;
bool g_164387e,g_164387f;
static float g_16438a8,g_1520614=1;   // direct accesses, this TU only [V 0x78ac34, 0x78ac6d]
static void labels769(const Curve769* p,const Channels769* table)
{
    auto cam=sub_0aa82a0(0);
    for(U32 i=0;i<p->m_pData->field_28;i++){
        auto v=sub_07855e0(p,i);
        if(len769(v.m-at769<Vec769>(cam,0x230).m)>50||!sub_0aaae10(cam,&v))continue;
        char buf[128]={};
        size_t used=0;
        for(U32 j=0;j<table->count&&used<sizeof buf-1;j++){
            auto& channel=table->channels[j];
            auto* dst=buf+used;
            auto size=sizeof buf-used;
            auto* data=channel.values;
            switch(channel.type){
            case 0:__builtin_snprintf(dst,size,"%s = %u\n","",((U32*)data)[i]);break;
            case 1:__builtin_snprintf(dst,size,"%s = %i\n","",((I32*)data)[i]);break;
            case 2:__builtin_snprintf(dst,size,"%s = %4.2f\n","",((float*)data)[i]);break;
            case 3:if(((const char**)data)[i])__builtin_snprintf(dst,size,"%s = %s\n","",((const char**)data)[i]);break;
            }
            used=strlen(buf);
        }
    }
}

// @func 0x00789f20
void sub_0789f20(const Curve769* p,const Unk_SplineDrawParams* params)
{
    Unk_SplineDrawParams defaults;
    if(!params){sub_0783050(&defaults);params=&defaults;}
    if(!params->field_10&&(p->m_flags&1))return;
    void* cam=params->field_00?nullptr:sub_0aa82a0(0);
    Vec769 eye=cam?at769<Vec769>(cam,0x230):*(Vec769*)params->field_00;
    auto forward=cam?at769<Vec769>(cam,0x220).m:_mm_setr_ps(0,0,1,0);
    auto sphere=eye;
    sphere.m[3]=params->field_08;
    auto* state=at769<void*>(&g_1524a70,0x18);
    if(!sub_0c743f0(sub_0785470(p),sphere)&&at769<float>(state,0xa8)!=0)return;
    if(params->field_15){
        for(int end=0;end<2;end++){
            auto q=sub_0786e20(p,float(end));
            sub_0786340(p,q.m_segment,q.m_t);
            sub_0784d80(p);
        }
        Vec769 probe=eye.m+forward*splat769(15);
        auto q=sub_0786e20(p,sub_0787b80(const_cast<Curve769*>(p),&probe,-1,nullptr));
        sub_0786340(p,q.m_segment,q.m_t);
        sub_0784d80(p);
    }
    I32 first=I32(params->field_18),last=I32(params->field_18>>32);
    if(last<0)last=segmentCount769(p);
    for(I32 i=first<0?0:first;i<last;i++){
        auto bound=sub_0784ed0(p,i);
        if(!sub_0c743f0(bound,sphere)&&at769<float>(state,0xa8)!=0)continue;
        if(linear769(p)){Segment769 seg;sub_0785ab0(p,i,&seg);continue;}
        float ratio=len769(sphere.m-bound.m)/__builtin_fmaxf(1,params->field_0c);
        float length=sub_0785ff0(p,i);
        float spacing=__builtin_fmaxf(.1f,ratio*length+(1-ratio)*.1f);
        float step=spacing/(length<.1f?spacing:length);
        if(!(step>0))continue;
        step=1.f/I32(1.f/__builtin_fminf(1,step));
        sub_0786340(p,i,0);
        sub_0786340(p,i,1);
        for(float t=step;;t+=step){
            float q=__builtin_fminf(1,t);
            sub_0786340(p,i,q);
            sub_0786720(p,i,q);
            if(q>=1)break;
        }
    }
    if(params->field_12){
        for(U32 i=0,n=sub_0785870(p);i<n;i++){
            const float t=sub_0786fc0(p,i);
            sub_07855e0(p,i);
            auto q=sub_0786e20(p,t);
            sub_0786720(p,q.m_segment,q.m_t);
        }
    }
    if(params->field_13){
        auto table=at769<Channels769*>(p->m_pData,0x50);
        if(table)labels769(p,table);
    }
    if(g_164387f&&at769<float>(state,0x60)!=0){
        auto q=sub_0787200(p,nullptr,g_16438a8);
        Vec769 pos,vel,dir;
        EvaluateLocal(p,q.m_segment,q.m_t,&pos,&vel,&dir);
        auto r=sub_0787200(p,nullptr,g_1520614);
        auto target=sub_0786340(p,r.m_segment,r.m_t);
        char buf[256];
        sprintf(buf,"%.2f",len769(pos.m+dir.m-target.m));
        float length=sub_0785ea0(p),delta=g_1520604*sub_0a74fe0();
        g_16438a8+=delta;
        g_1520614+=delta;
        if(g_16438a8>length)g_16438a8-=length;
        if(g_1520614>length)g_1520614-=length;
    }
    if(g_164387e){g_164387e=false;sub_0789950(p);}
}
