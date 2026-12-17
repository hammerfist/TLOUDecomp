// shared/src/ailib/posts/post-criteria.cpp (TU 697, unique path in module map).
// Two player criteria at 0x6d5500..0x6d59cd, reconstructed by p5.
// Registrations at 0x6d9ba5 and 0x6d9bcb identify the criteria.
#include "unk/post-criteria-player.h"
#include <math.h>

// @func 0x006d5500
void sub_06d5500(const Unk_6d5500Params* params, Unk_6d5500Scores* scores, void*,
                 const Unk_AiPostSet* posts, void*, Unk_6d5500Context* context)
{
    U32 count = posts->m_count;
    if (!count)
        return;
    if (posts->m_1044 == ~0u) {
        for (U32 i = 0; i < count; ++i)
            scores->values[i] = context->field_658;
        return;
    }

    U32 mask = params->field_10 ? 0x40000 : 0x20;
    for (U32 i = 0; i < count; ++i) {
        const U64* bits = &scores->set.m_validBits;
        bool valid = (bits[i >> 6] >> (i & 63)) & 1;
        scores->values[i] = valid && !(posts->m_fa0[i] & mask) ? 1.f : context->field_658;
    }
}

// @func 0x006d55c0
void sub_06d55c0(const Unk_6d5500Params* params, Unk_6d5500Scores* scores, void*,
                 const Unk_AiPostSet* posts, void*, Unk_6d5500Context* context)
{
    bool second = params->field_10 != 0;
    if (!(context->flags & (second ? 0x10 : 1))) {
        U32 count = scores->set.m_postCount;
        if (count) {
            float value = context->field_658;
            for (U32 i = 0; i < count; ++i)
                scores->values[i] = value;
        }
        return;
    }

    U32 count = posts->m_count;
    if (!count)
        return;
    __m128 player = _mm_loadu_ps(second ? context->field_2a0 : context->field_260);
    for (U32 i = 0; i < count; ++i) {
        __m128 fallback = _mm_setr_ps(0.f, 0.f, 1.f, 0.f);
        __m128 a = player - _mm_loadu_ps(posts->m_000[i].m_v);
        a = UnkV_NormalizeOr(a, UnkV_Dot3(a, a), fallback);
        __m128 b = player - context->frame.GetLocatorWs().m_pos.m;
        b = UnkV_NormalizeOr(b, UnkV_Dot3(b, b), fallback);
        context->frame.GetLocatorWs(); // Second call at 0x6d58e0, result discarded.
        float angle = acosf(UnkV_Dot3(b, a)[0]);
        float value = 1.f;
        if (!(params->field_1c > posts->m_d20[i] / posts->m_aa0[i])) {
            float t = (angle * 57.29578f - params->field_18) / (params->field_14 - params->field_18);
            t = t > 0.f ? t : 0.f;
            t = t < 1.f ? t : 1.f;
            value = t * context->field_658 + (1.f - t);
        }
        scores->values[i] = value;
    }
}

// Remaining TU 697 criteria. Names from the registration table at 0x6d9a50.
// INFERRED: parameter offsets are local to each criterion type.
#include "unk/ailib-criteria-697.h"
#include <float.h>
using PostUtil::at;
using Scores697=Unk_6d5500Scores;
using V697=Unk_Vec4;

namespace {
inline float minimum697(const void* context) { return at<float>(context,0x658); }
inline float max697(float a,float b) { return a>b ? a : b; }
inline float min697(float a,float b) { return a<b ? a : b; }
inline float curve697(const void* param,int offset,float value) {
    return at<I32>(param,offset)>0 ? sub_0866810((const Unk_PointCurve*)((const U8*)param+offset),value) : value;
}
inline V697 vec697(const void* p,I32 off=0) {
    return V697(_mm_loadu_ps((const float*)((const U8*)p+off)));
}
inline V697 pos697(const Unk_AiPostSet* p,U32 i) { return vec697(&p->m_000[i]); }
inline V697 actor697(void* c) { return at<BoundFrame>(c,0x60).GetLocatorWs().m_pos; }
inline void fill697(Scores697* scores,float value) {
    for (U32 i=0;i<scores->set.m_postCount;++i) scores->values[i]=value;
}
}

// These five functions each consist solely of a single ret in the image.

// @func 0x006d4360
void sub_06d4360() {}

// @func 0x006d4cb0
void sub_06d4cb0() {}

// @func 0x006d4cc0
void sub_06d4cc0() {}

// @func 0x006d4f00
void sub_06d4f00() {}

// @func 0x006d92b0
void sub_06d92b0() {}


// @func 0x006d4370
bool sub_06d4370(V697* out,U32 kind,void* context) {
    int offset;
    switch (kind) {
        case 0: if (!(at<U8>(context,0x250)&1)) return false; offset=0x260; break;
        case 1:
            if (!(at<U8>(context,0x654)&1)) { *out=actor697(context); return true; }
            offset=0x2c0;
            break;
        case 2: *out=actor697(context); return true;
        case 3: if (!(at<U8>(context,0x654)&2)) return false; offset=0x6c0; break;
        case 4: if (!(at<U8>(context,0x250)&8)) return false; offset=0x290; break;
        case 5: if (!(at<U8>(context,0x250)&2)) return false; offset=0x270; break;
        case 6: if (!(at<U8>(context,0x250)&4)) return false; offset=0x280; break;
        case 7: if (!(at<U8>(context,0x250)&16)) return false; offset=0x2a0; break;
        case 8: if (!(at<U8>(context,0x250)&32)) return false; offset=0x2b0; break;
        default: return false;
    }
    *out=vec697(context,offset);
    return true;
}

// @func 0x006d4490
bool sub_06d4490(void* set,void* scores,U32 i) {
    if (at<U32>(set,0x1044)==~0u) return false;
    const U64* words=&at<U64>(scores,0xf8);
    const U64 bit=i;
    return (words[bit>>6] & (1ull<<(bit&63)))!=0;
}
static inline bool valid697(const Unk_AiPostSet* p,Scores697* s,U32 i) {
    return sub_06d4490((void*)p,s,i);
}

// ai-criterion-static-pathfind-cost

// @func 0x006d4f10
void sub_06d4f10(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    for (U32 i=0;i<posts->m_count;++i) {
        float floor=minimum697(context);
        float value=floor;
        if ((posts->m_fa0[i]&0x10) && valid697(posts,scores,i)) {
            float limit=at<float>(param,0x10);
            bool exposed=at<U8>(param,0x14) && posts->m_aa0[i]-1.f>posts->m_c80[i];
            value=max697(floor,limit-posts->m_b40[i])/limit;
            if (at<U8>(param,0x15)) value=at<float>(param,exposed || !(value>floor) ? 0x1c : 0x18);
        }
        scores->values[i]=value;
    }
}

static inline void tail697(const void* param,Scores697* scores,const Unk_AiPostSet* posts,
                           void* context,const float* field) {
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if ((posts->m_fa0[i]&0x10) && valid697(posts,scores,i)) {
            scores->values[i]=field[i];
            value=curve697(param,0x10,field[i]);
        }
        scores->values[i]=value;
    }
}
// ai-criterion-safe-tail-length

// @func 0x006d52c0
void sub_06d52c0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    tail697(param,scores,posts,context,posts->m_be0);
}
// ai-criterion-exposed-tail-length

// @func 0x006d5380
void sub_06d5380(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    tail697(param,scores,posts,context,posts->m_c80);
}
// ai-criterion-combat-vector-cost

// @func 0x006d5440
void sub_06d5440(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    tail697(param,scores,posts,context,posts->m_dc0);
}
// ai-criterion-valid-for-frustum

// @func 0x006d59d0
void sub_06d59d0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    U32 mask=at<U8>(param,0x14) ? 0x20000 : 0x200;
    float low=max697(minimum697(context),at<float>(param,0x10));
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=(posts->m_fa0[i]&mask) ? 1.f : low;
}
// ai-criterion-path-toward

// @func 0x006d8150
void sub_06d8150(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=valid697(posts,scores,i) && (posts->m_fa0[i]&0x40) ? 1.f : minimum697(context);
}
// ai-criterion-path-valid

// @func 0x006d8ea0
void sub_06d8ea0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=(posts->m_fa0[i]&0x10) ? 1.f : minimum697(context);
}
// ai-criterion-path-start-towards-goal

// @func 0x006d9400
void sub_06d9400(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    float low=max697(minimum697(context),at<float>(param,0x10));
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=(posts->m_fa0[i]&0x100000) ? low : 1.f;
}

namespace {
inline float dot697(V697 a,V697 b) { return UnkV_Dot3(a.m,b.m)[0]; }
inline float length697(V697 v) {
    __m128 d=UnkV_Dot3(v.m,v.m);
    __m128 r=_mm_rsqrt_ps(d);
    r+=r*_mm_set1_ps(.5f)*(_mm_set1_ps(1.f)-r*r*d);
    return d[0]>=1.17549435e-38f ? (d*r)[0] : 0.f;
}
inline V697 player697(const void* param, void* context) {
    U32 flags=at<U32>(context,0x250);
    if (at<U8>(param,0x14) && (flags&16)) return vec697(context,0x2a0);
    if (flags&1) return vec697(context,0x260);
    // 0x6d92c0 clears XMM0 here. 0x6d90f0 leaves it unspecified in this case.
    return V697(_mm_setzero_ps());
}
inline float penalty697(const void* param, void* context) {
    float x=at<float>(param,0x10);
    return x<0 ? minimum697(context) : x;
}
inline void avoid697(Scores697* scores,const Unk_AiPostSet* posts,void* context,bool smoke) {
    for (U32 i=0;i<posts->m_count;++i) {
        float floor=minimum697(context);
        float value=floor;
        if (valid697(posts,scores,i)) {
            U32 count=at<U16>(context,smoke ? 0x65e : 0x65c);
            value=1.f;
            for (U32 j=0;j<count;++j) {
                V697 d=pos697(posts,i).m-vec697(context,(smoke ? 0x330 : 0x470)+16*j).m;
                float r=at<float>(context,(smoke ? 0x5b0 : 0x600)+4*j);
                if ((smoke ? r*r : r)>dot697(d,d)) { value=floor; break; }
            }
        }
        scores->values[i]=value;
    }
}
}
// ai-criterion-exposure-dist

// @func 0x006d8de0
void sub_06d8de0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i) && (posts->m_fa0[i]&16)) {
            float x=posts->m_d20[i]+1.f;
            float r=_mm_rcp_ps(_mm_set1_ps(x))[0];
            value=r+r*(1.f-r*x);
        }
        scores->values[i]=value;
    }
}
// ai-criterion-black-list

// @func 0x006d8f00
void sub_06d8f00(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    avoid697(scores,posts,context,false);
}
// ai-criterion-avoid-smoke-bomb

// @func 0x006d8ff0
void sub_06d8ff0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    avoid697(scores,posts,context,true);
}
// ai-criterion-min-desired-dist

// @func 0x006d90f0
void sub_06d90f0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    auto player=player697(param,context);
    float threshold=min697(length697(actor697(context).m-player.m),at<float>(context,0x664));
    if (at<U16>(context,0x6b8)==1 && posts->m_1044==0) threshold+=2.f;
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=threshold>length697(player.m-pos697(posts,i).m) ? penalty697(param,context) : 1.f;
}
// ai-criterion-within-close-in-dist

// @func 0x006d92c0
void sub_06d92c0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    auto player=player697(param,context);
    actor697(context);
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=length697(player.m-pos697(posts,i).m)>at<float>(context,0x668) ? penalty697(param,context) : 1.f;
}
// ai-criterion-current-post

// @func 0x006d5f60
void sub_06d5f60(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    if (!(at<U8>(context,0x654)&2)) { fill697(scores,1.f); return; }
    auto& current=at<Unk_AiPostRef>(context,0x680);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            Unk_AiPostRef post;
            sub_06dabf0(&post,posts,current.m_3a,i,0);
            if (sub_06dad20(&post,&current)) value=1.f;
        }
        scores->values[i]=value;
    }
}

static const char criteriaPath697[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/posts/post-criteria.cpp";
// ai-criterion-cover-ray

// @func 0x006d7730
void sub_06d7730(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    float low=max697(at<float>(param,0x10),minimum697(context));
    for (U32 i=0;i<posts->m_count;++i) {
        float value=low;
        if (valid697(posts,scores,i)) {
            RECON_ASSERTF(posts->m_1044==1,"postSet.GetType() == AiPost::kTypeCover",criteriaPath697,
                           "CoverRayEvaluate",0x4d2,"AiPostCriterionCoverRay used with non-cover post!");
            if ((posts->m_fa0[i]&3)!=3) value=at<float>(param,0x14);
        }
        scores->values[i]=value;
    }
}
// ai-criterion-open-crouch-vis

// @func 0x006d7890
void sub_06d7890(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    RECON_ASSERTF(posts->m_1044==0,"postSet.GetType() == AiPost::kTypeOpen",criteriaPath697,
                   "OpenCrouchVisEvaluate",0x4e8,"AiPostCriterionOpenCrouchVis used with non open post!");
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=(posts->m_fa0[i]&0x400) ? minimum697(context) : 1.f;
}
// ai-criterion-open-stand-vis

// @func 0x006d7980
void sub_06d7980(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    RECON_ASSERTF(posts->m_1044==0,"postSet.GetType() == AiPost::kTypeOpen",criteriaPath697,
                   "OpenStandVisEvaluate",0x4fc,"AiPostCriterionOpenStandVis used with non open post!");
    if (at<U8>(context,0x655)&1) { fill697(scores,1.f); return; }
    for (U32 i=0;i<posts->m_count;++i)
        scores->values[i]=(posts->m_fa0[i]&0x800) ? minimum697(context) : 1.f;
}
// ai-criterion-cover-type

// @func 0x006d9470
void sub_06d9470(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    for (U32 i=0;i<posts->m_count;++i) {
        if (!valid697(posts,scores,i)) { scores->values[i]=minimum697(context); continue; }
        U32 flags=posts->m_fa0[i]&0x200003;
        bool pass=false;
        switch (at<U32>(param,0x10)) {
            case 0: pass=flags==3; break;
            case 1: pass=flags==2; break;
            case 2: pass=(flags&0x200002)==0x200000; break;
            case 3: pass=flags==0x200001; break;
            case 4: pass=flags==0x200000; break;
            case 5: pass=!(flags&1); break;
        }
        scores->values[i]=pass ? 1.f : 0.f;
    }
}

static inline float saturate697(float x) { return min697(max697(x,0.f),1.f); }
// ai-criterion-path-exposure-ratio

// @func 0x006d5010
void sub_06d5010(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    float low=max697(at<float>(param,0x20),minimum697(context));
    bool alternate=at<U8>(param,0x10)!=0;
    if (alternate && !(posts->m_1048&1)) { fill697(scores,1.f); return; }
    for (U32 i=0;i<posts->m_count;++i) {
        float value=1.f;
        if ((posts->m_fa0[i]&(alternate ? 0x80000 : 16)) && valid697(posts,scores,i)) {
            if (alternate) {
                value=at<float>(posts->m_f00,4*i)/posts->m_e60[i];
            } else {
                float distance=min697(at<float>(param,0x18),posts->m_aa0[i]);
                value=saturate697((1.f+at<float>(param,0x1c))-saturate697(posts->m_d20[i]/distance));
            }
            scores->values[i]=value;
            if (value<at<float>(param,0x14)) value=low;
            else if (at<float>(param,0)<0.f) value=1.f;
        }
        scores->values[i]=value;
    }
}


namespace {
inline V697 forward697(V697 rotation) {
    auto q=rotation.m;
    float x=q[0]*q[2]+q[3]*q[1];
    float y=q[1]*q[2]-q[3]*q[0];
    float z=-(q[0]*q[0]+q[1]*q[1]);
    return V697(_mm_setr_ps(x+x,y+y,1.f+(z+z),y+y));
}
inline V697 norm697(V697 v,V697 fallback) {
    return UnkV_NormalizeOr(v.m,UnkV_Dot3(v.m,v.m),fallback.m);
}
inline float degrees697(V697 d,V697 direction) {
    return acosf(dot697(direction,norm697(d,direction)))*57.29578f;
}
inline const Unk_PointCurve* points697(const void* param,int offset=0x10) {
    return (const Unk_PointCurve*)((const U8*)param+offset);
}
enum Mode697 { Combat697, Angle697, Delta697, Dist697, Forward697, Movement697 };
template<Mode697 mode>
inline void combat697(const void* param,Scores697* scores,const Unk_AiPostSet* posts,void* context) {
    if (mode!=Forward697 && !at<U32>(param,0x10)) {
        fill697(scores,minimum697(context));
        return;
    }
    if (!(at<U8>(context,0x654)&(mode==Movement697 ? 0x20 : 0x40))) {
        fill697(scores,mode==Movement697 ? 1.f : minimum697(context));
        return;
    }
    if (!posts->m_count) return;
    V697 direction=mode==Movement697 ? vec697(context,0x320) : forward697(vec697(context,0x1d0));
    for (U32 i=0;i<posts->m_count;++i) {
        if (!valid697(posts,scores,i)) continue;
        V697 point=vec697(&posts->m_500[i]);
        float x;
        if (mode==Combat697) {
            x=sub_0866be0(point,vec697(context,0x1c0),direction,points697(context,0x1e0));
        } else if (mode==Dist697) {
            x=dot697(point.m-vec697(context,0x1c0).m,direction);
        } else {
            V697 delta=point.m-actor697(context).m;
            if (mode==Movement697 || mode==Angle697) x=degrees697(delta,direction);
            else x=-dot697(delta,direction);
        }
        if (mode==Forward697)
            scores->values[i]=x>at<float>(param,0x10) ? 1.f : minimum697(context);
        else scores->values[i]=sub_0866810(points697(param),x);
    }
}
}
// ai-criterion-combat-vector

// @func 0x006d6120
void sub_06d6120(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Combat697>(param,scores,posts,context);
}
// ai-criterion-combat-vector-angle

// @func 0x006d6400
void sub_06d6400(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Angle697>(param,scores,posts,context);
}
// ai-criterion-combat-vector-delta

// @func 0x006d6770
void sub_06d6770(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Delta697>(param,scores,posts,context);
}
// ai-criterion-combat-vector-dist

// @func 0x006d6a70
void sub_06d6a70(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Dist697>(param,scores,posts,context);
}
// ai-criterion-combat-vector-forward-filter

// @func 0x006d6d50
void sub_06d6d50(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Forward697>(param,scores,posts,context);
}
// ai-criterion-movement

// @func 0x006d6fb0
void sub_06d6fb0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    combat697<Movement697>(param,scores,posts,context);
}

static inline V697 axis697() { return V697(_mm_setr_ps(0.f,0.f,1.f,0.f)); }
// ai-criterion-disc

// @func 0x006d4cd0
void sub_06d4cd0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    V697 target;
    if (!sub_06d4370(&target,at<U32>(param,0x10),context)) target=actor697(context);
    float outer=at<U8>(param,0x20) ? at<float>(context,0x660) : at<float>(param,0x18);
    if (!(outer>0.f)) outer=3.402823466e38f;
    float inner=at<float>(param,0x14);
    float width=at<float>(param,0x1c);
    float start=max697(inner-width,0.f);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            float distance=length697(pos697(posts,i).m-target.m);
            float rise=saturate697((distance-start)/(inner-start));
            float fall=saturate697((distance-outer)/((outer+width)-outer));
            value=max697(min697(rise,1.f-fall),value);
        }
        scores->values[i]=value;
    }
}
// ai-criterion-exclude-moving-away

// @func 0x006d7b00
void sub_06d7b00(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    if (!(at<U8>(context,0x250)&1)) { fill697(scores,minimum697(context)); return; }
    V697 player=vec697(context,0x260);
    float limit=length697(actor697(context).m-player.m)+at<float>(param,0x10);
    for (U32 i=0;i<posts->m_count;++i) {
        bool close=valid697(posts,scores,i) && !(length697(vec697(&posts->m_500[i]).m-player.m)>limit);
        scores->values[i]=close ? 1.f : minimum697(context);
    }
}
// ai-criterion-maintain-forward-movement

// @func 0x006d7d90
void sub_06d7d90(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    if (!(at<U8>(context,0x250)&1)) { fill697(scores,minimum697(context)); return; }
    V697 player=vec697(context,0x260);
    for (U32 i=0;i<posts->m_count;++i) {
        if (!valid697(posts,scores,i)) { scores->values[i]=minimum697(context); continue; }
        V697 dir=norm697(player.m-actor697(context).m,axis697());
        V697 side=norm697(_mm_setr_ps(-dir.m[2],0.f,dir.m[0],0.f),axis697());
        V697 d=pos697(posts,i).m-actor697(context).m;
        float t=saturate697(fabsf(dot697(d,side))/at<float>(param,0x10));
        float low=at<float>(param,0x14);
        float forward=saturate697((dot697(d,dir)-low)/((low+2.f)-low));
        scores->values[i]=(t*at<float>(param,0x18)+(1.f-t))*forward;
    }
}
// ai-criterion-roughly-unexposed

// @func 0x006d8b80
void sub_06d8b80(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    if (!at<void*>(context,0x158)) { fill697(scores,minimum697(context)); return; }
    auto origin=&at<V697>(context,0x1a0);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            V697 delta=vec697(&posts->m_500[i]).m-vec697(context,0x230).m;
            V697 local=UnkQ_InvRotate(vec697(context,0x240).m,delta.m);
            bool occupied=false;
            if (sub_06d27e0(origin,at<void*>(context,0x158),at<float>(context,0x194),&local,&occupied)
                && !occupied && !sub_06d2940(origin,at<void*>(context,0x158),at<float>(context,0x194),&local))
                value=1.f;
        }
        scores->values[i]=value;
    }
}

namespace {
inline bool hasPath697(U32 kind,U8 flags,void* context) {
    switch (kind) {
        case 0: return flags&1;
        case 1: return true;
        case 4: return (flags&2) && !(at<U8>(context,0x654)&0x80);
        case 5: return flags&8;
        case 6: return flags&4;
        default: return false;
    }
}
inline float pathDistance697(U32 kind,const Unk_AiPostSet* posts,U32 i) {
    switch (kind) {
        case 0: case 4: case 5: case 6: return posts->m_e60[i];
        case 1: return posts->m_aa0[i];
        default: RECON_ASSERT_FAIL("0",criteriaPath697,"GetPathDistance","",129); return FLT_MAX;
    }
}
struct Curve697 {
    I32 count;
    struct Point { float x,y; } points[8];
};
}

// @func 0x006d44d0
void sub_06d44d0(const void* param,Scores697* scores,const Unk_AiPostSet* posts,int,void* context) {
    V697 target;
    bool usePath=at<U32>(param,4)==0xec46dbec;
    U32 kind=at<U32>(param,0x10);
    if (!sub_06d4370(&target,kind,context) || !at<I32>(param,0x14) ||
        (usePath && !hasPath697(kind,posts->m_1048,context))) {
        fill697(scores,minimum697(context));
        return;
    }
    float low=FLT_MAX,high=0.f;
    for (U32 i=0;i<posts->m_count;++i) {
        float d=usePath ? pathDistance697(kind,posts,i) : length697(pos697(posts,i).m-target.m);
        if (valid697(posts,scores,i)) {
            low=min697(d,low);
            high=max697(d,high);
        }
        scores->values[i]=d;
    }
    // Two-point curves can stretch to the range of candidate distances.
    auto curve=at<Curve697>(param,0x14);
    if (curve.count==2) {
        if (at<U8>(param,0x58)) curve.points[0].x=low*.9999f;
        if (at<U8>(param,0x59)) curve.points[1].x=(high==low ? low+.001f : high)*1.0001f;
    }
    float last=FLT_MAX;
    float tail=minimum697(context);
    if (curve.count>=2 && curve.points[curve.count-1].x>FLT_MAX*.5f) {
        --curve.count;
        last=curve.points[curve.count-1].x;
        tail=curve.points[curve.count-1].y;
    }
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            if (i>=scores->set.m_postCount)
                RECON_ASSERT_FAIL("iPost >= 0 && iPost < m_postCount",".\\ailib/posts/analyzed-post-set.h","GetScore","",175);
            float d=scores->values[i];
            value=sub_0866810((const Unk_PointCurve*)&curve,d);
            if (d>last && d-last>0.f) value=tail/(1.f+(d-last)*at<float>(param,0x5c));
        }
        scores->values[i]=value;
    }
}
// ai-criterion-distance

// @func 0x006d44c0
void sub_06d44c0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    sub_06d44d0(param,scores,posts,index,context);
}
// ai-criterion-path-distance

// @func 0x006d4ca0
void sub_06d4ca0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    sub_06d44d0(param,scores,posts,index,context);
}

// ai-criterion-avoid

// @func 0x006d5a50
void sub_06d5a50(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    U32 flags=at<U32>(param,0x18);
    V697 points[64];
    U32 n=0;
    auto append=[&](V697 v) { if (n<64) points[n++]=v; };
    auto appendList=[&](int data,int count) {
        for (U32 j=0;j<at<U8>(context,count) && n<64;++j)
            append(vec697(at<void*>(context,data),16*j));
    };
    if ((flags&1) && (at<U8>(context,0x250)&1)) append(vec697(context,0x260));
    if (flags&16) appendList(0x2e0,0x650);
    if ((flags&2) && (at<U8>(context,0x654)&2)) append(vec697(context,0x6c0));
    if (flags&4) {
        appendList(0x2d8,0x1b1);
        if (!(flags&8) && n<64) append(actor697(context));
    }
    if ((flags&32) && (at<U8>(context,0x654)&4)) append(vec697(context,0x300));
    if (flags&64) appendList(0x2e8,0x651);
    if (flags&128) appendList(0x2f0,0x652);
    if (!n) { fill697(scores,1.f); return; }

    float gain=at<float>(param,0x10);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            float nearest=FLT_MAX;
            for (U32 j=0;j<n;++j) {
                V697 d=pos697(posts,i).m-points[j].m;
                d.m[1]=0.f;
                nearest=min697(nearest,length697(d));
            }
            float x=max697(0.f,nearest-at<float>(param,0x14));
            float weight=x==0.f ? 1.f : 0.f;
            if (gain>0.f) {
                float denom=x*(gain*x)+1.f;
                float r=_mm_rcp_ps(_mm_set1_ps(denom))[0];
                weight=1.f-(r+r*(1.f-denom*r));
            }
            if (!(weight<FLT_EPSILON)) value=max697(value,weight);
        }
        scores->values[i]=value;
    }
}

namespace {
inline V697 gridLocal697(void* context,V697 p) {
    return UnkQ_InvRotate(vec697(context,0x240).m,p.m-vec697(context,0x230).m);
}
inline bool inGrid697(V697 cell) {
    return (U32)(I32)cell.m[2]<170 && (U32)(I32)cell.m[0]<170;
}
inline int ray697(const Unk_Bitmap2d* grid,void* context,V697 start,V697 end,bool check) {
    V697 origin=vec697(context,0x180);
    __m128 scale=_mm_set1_ps(at<float>(context,0x190));
    V697 cell=(start.m-origin.m)*scale;
    if (check && (!inGrid697(cell) || !inGrid697((end.m-origin.m)*scale))) return -1;
    Unk_Bitmap2dRay ray;
    ray.result=0;
    _mm_storeu_ps(ray.origin,cell.m);
    _mm_storeu_ps(ray.dir,(end.m-start.m)*scale);
    sub_0bf2e90(grid,&ray,false);
    return ray.result&127;
}
}
// ai-criterion-available

// @func 0x006d72a0
void sub_06d72a0(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    U32 flags=at<U32>(param,0x10);
    Unk_Bitmap2d grid;
    for (U32 j=0;j<452;++j) grid.words[j]=~at<U64*>(context,0x168)[j]&at<U64*>(context,0x160)[j];
    for (U32 i=0;i<posts->m_count;++i) {
        float value=1.f;
        if (posts->m_1044==1) {
            U32 id=posts->m_a00[i];
            U32 current=at<U32>(context,0x674);
            if (((flags&8) && !(posts->m_fa0[i]&128) && id!=current) ||
                ((flags&4) && id==at<U32>(context,0x670))) value=minimum697(context);
            else if (id!=current) {
                auto q=vec697(&posts->m_780[i]).m;
                float x=-(q[1]*q[1]+q[2]*q[2]);
                float y=q[0]*q[1]+q[3]*q[2];
                float z=q[0]*q[2]-q[3]*q[1];
                __m128 side=_mm_setr_ps(1.f+(x+x),y+y,z+z,y+y)*_mm_set1_ps(.45f);
                V697 center=vec697(&posts->m_280[i]);
                int status=ray697(&grid,context,gridLocal697(context,center.m+side),
                                  gridLocal697(context,center.m-side),false);
                if (status!=0 && status!=3 && status!=4) value=minimum697(context);
            }
        }
        scores->values[i]=value;
    }
}
// ai-criterion-nav-map-clear

// @func 0x006d8200
void sub_06d8200(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    U16 flags=at<U16>(context,0x654);
    if (!(flags&4)) { fill697(scores,1.f); return; }
    V697 target=vec697(context,0x300);
    if (flags&8) target.m-=vec697(context,0x310).m;
    target=gridLocal697(context,target);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            V697 p=vec697(&posts->m_500[i]);
            if (posts->m_1044!=1) p.m-=forward697(vec697(&posts->m_780[i])).m;
            V697 start=gridLocal697(context,p);
            V697 end=_mm_blend_ps(start.m,target.m,13);
            if (sub_06e0110(start,end,V697(_mm_set1_ps(1.57499993f)))) value=1.f;
            else {
                V697 step=norm697(end.m-start.m,_mm_setzero_ps()).m*_mm_set1_ps(.75f);
                if (ray697(at<Unk_Bitmap2d*>(context,0x160),context,start.m+step.m,end.m-step.m,true)==4)
                    value=1.f;
            }
        }
        scores->values[i]=value;
    }
}

// ai-criterion-buddy-front

// @func 0x006d8680
void sub_06d8680(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    // Each vector has a separate local-static guard. No following read occurs in this body.
    static V697 g_16153e0(_mm_set1_ps(3.f));
    static V697 g_1615400(_mm_set1_ps(2.f));
    static V697 g_1615420(_mm_set1_ps(.57357645f));
    static V697 g_1615440(_mm_set1_ps(3.f));
    if (!(at<U8>(context,0x654)&4)) { fill697(scores,1.f); return; }
    V697 actor=actor697(context);
    V697 buddy=vec697(context,0x300);
    V697 forward=vec697(context,0x310);
    V697 right=_mm_setr_ps(forward.m[2],forward.m[1],-forward.m[0],forward.m[1]);
    bool side=dot697(norm697(actor.m-buddy.m,axis697()),right)>=0.f;
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i) && (posts->m_fa0[i]&16)) {
            V697 dir=norm697(vec697(&posts->m_500[i]).m-buddy.m,axis697());
            float angle=acosf(dot697(dir,forward))*57.29578f;
            float angular=sub_0866810(points697(param),angle);
            float distance=sub_0866810(points697(param,0x54),posts->m_e60[i]);
            value=distance*angular*((dot697(dir,right)>=0.f)==side ? 1.f : .01f);
        }
        scores->values[i]=value;
    }
}
// ai-criterion-path-length-difference

// @func 0x006d9650
void sub_06d9650(const void* param, Scores697* scores, void*, const Unk_AiPostSet* posts, int index, void* context, bool) {
    bool alternate=at<U8>(param,0x14)!=0;
    if (!(posts->m_1048&1) || !(alternate ? at<U8>(context,0x655)&2 : at<U8>(context,0x250)&1)) {
        fill697(scores,minimum697(context));
        return;
    }
    float baseline=alternate ? at<float>(context,0x66c) : length697(vec697(context,0x260).m-actor697(context).m);
    for (U32 i=0;i<posts->m_count;++i) {
        float value=minimum697(context);
        if (valid697(posts,scores,i)) {
            float distance=posts->m_e60[i];
            if (!alternate) distance+=posts->m_aa0[i];
            float ratio=distance/baseline;
            scores->values[i]=ratio;
            if (!(ratio>at<float>(param,0x10))) value=1.f;
        }
        scores->values[i]=value;
    }
}

// One linked registration per criterion. The two existing player callbacks
// use the six-argument view of the same SysV register arguments.
static Unk_CriterionReg g_1615140;
static Unk_CriterionReg g_1615158;
static Unk_CriterionReg g_1615170;
static Unk_CriterionReg g_1615188;
static Unk_CriterionReg g_16151a0;
static Unk_CriterionReg g_16151b8;
static Unk_CriterionReg g_16151d0;
static Unk_CriterionReg g_16151e8;
static Unk_CriterionReg g_1615200;
static Unk_CriterionReg g_1615218;
static Unk_CriterionReg g_1615230;
static Unk_CriterionReg g_1615248;
static Unk_CriterionReg g_1615260;
static Unk_CriterionReg g_1615278;
static Unk_CriterionReg g_1615290;
static Unk_CriterionReg g_16152a8;
static Unk_CriterionReg g_16152c0;
static Unk_CriterionReg g_16152d8;
static Unk_CriterionReg g_16152f0;
static Unk_CriterionReg g_1615308;
static Unk_CriterionReg g_1615320;
static Unk_CriterionReg g_1615338;
static Unk_CriterionReg g_1615350;
static Unk_CriterionReg g_1615368;
static Unk_CriterionReg g_1615380;
static Unk_CriterionReg g_1615398;
static Unk_CriterionReg g_16153b0;
static Unk_CriterionReg g_16153c8;
static Unk_CriterionReg g_1615458;
static Unk_CriterionReg g_1615470;
static Unk_CriterionReg g_1615488;
static Unk_CriterionReg g_16154a0;
static Unk_CriterionReg g_16154b8;
static Unk_CriterionReg g_16154d0;
static Unk_CriterionReg g_16154e8;
static Unk_CriterionReg g_1615500;
static Unk_CriterionReg g_1615518;
static Unk_CriterionReg g_1615530;

// @func 0x006d9a50
void sub_06d9a50() {
    sub_06dae40(&g_1615140,(Unk_CriterionEvaluateFn)sub_06d44c0,StringToStringId("ai-criterion-distance",true));
    sub_06dae40(&g_1615158,(Unk_CriterionEvaluateFn)sub_06d4ca0,StringToStringId("ai-criterion-path-distance",true));
    sub_06dae40(&g_1615170,(Unk_CriterionEvaluateFn)sub_06d4cd0,StringToStringId("ai-criterion-disc",true));
    sub_06dae40(&g_1615188,(Unk_CriterionEvaluateFn)sub_06d4f10,StringToStringId("ai-criterion-static-pathfind-cost",true));
    sub_06dae40(&g_16151a0,(Unk_CriterionEvaluateFn)sub_06d5010,StringToStringId("ai-criterion-path-exposure-ratio",true));
    sub_06dae40(&g_16151b8,(Unk_CriterionEvaluateFn)sub_06d52c0,StringToStringId("ai-criterion-safe-tail-length",true));
    sub_06dae40(&g_16151d0,(Unk_CriterionEvaluateFn)sub_06d5380,StringToStringId("ai-criterion-exposed-tail-length",true));
    sub_06dae40(&g_16151e8,(Unk_CriterionEvaluateFn)sub_06d5440,StringToStringId("ai-criterion-combat-vector-cost",true));
    sub_06dae40(&g_1615200,(Unk_CriterionEvaluateFn)sub_06d5500,StringToStringId("ai-criterion-static-pathfind-not-near-player",true));
    sub_06dae40(&g_1615218,(Unk_CriterionEvaluateFn)sub_06d55c0,StringToStringId("ai-criterion-not-behind-the-player",true));
    sub_06dae40(&g_1615230,(Unk_CriterionEvaluateFn)sub_06d59d0,StringToStringId("ai-criterion-valid-for-frustum",true));
    sub_06dae40(&g_1615248,(Unk_CriterionEvaluateFn)sub_06d5a50,StringToStringId("ai-criterion-avoid",true));
    sub_06dae40(&g_1615260,(Unk_CriterionEvaluateFn)sub_06d5f60,StringToStringId("ai-criterion-current-post",true));
    sub_06dae40(&g_1615278,(Unk_CriterionEvaluateFn)sub_06d6120,StringToStringId("ai-criterion-combat-vector",true));
    sub_06dae40(&g_1615290,(Unk_CriterionEvaluateFn)sub_06d6400,StringToStringId("ai-criterion-combat-vector-angle",true));
    sub_06dae40(&g_16152a8,(Unk_CriterionEvaluateFn)sub_06d6770,StringToStringId("ai-criterion-combat-vector-delta",true));
    sub_06dae40(&g_16152c0,(Unk_CriterionEvaluateFn)sub_06d6a70,StringToStringId("ai-criterion-combat-vector-dist",true));
    sub_06dae40(&g_16152d8,(Unk_CriterionEvaluateFn)sub_06d6d50,StringToStringId("ai-criterion-combat-vector-forward-filter",true));
    sub_06dae40(&g_16152f0,(Unk_CriterionEvaluateFn)sub_06d6fb0,StringToStringId("ai-criterion-movement",true));
    sub_06dae40(&g_1615308,(Unk_CriterionEvaluateFn)sub_06d72a0,StringToStringId("ai-criterion-available",true));
    sub_06dae40(&g_1615320,(Unk_CriterionEvaluateFn)sub_06d7730,StringToStringId("ai-criterion-cover-ray",true));
    sub_06dae40(&g_1615338,(Unk_CriterionEvaluateFn)sub_06d7890,StringToStringId("ai-criterion-open-crouch-vis",true));
    sub_06dae40(&g_1615350,(Unk_CriterionEvaluateFn)sub_06d7980,StringToStringId("ai-criterion-open-stand-vis",true));
    sub_06dae40(&g_1615368,(Unk_CriterionEvaluateFn)sub_06d7b00,StringToStringId("ai-criterion-exclude-moving-away",true));
    sub_06dae40(&g_1615380,(Unk_CriterionEvaluateFn)sub_06d7d90,StringToStringId("ai-criterion-maintain-forward-movement",true));
    sub_06dae40(&g_1615398,(Unk_CriterionEvaluateFn)sub_06d8150,StringToStringId("ai-criterion-path-toward",true));
    sub_06dae40(&g_16153b0,(Unk_CriterionEvaluateFn)sub_06d8200,StringToStringId("ai-criterion-nav-map-clear",true));
    sub_06dae40(&g_16153c8,(Unk_CriterionEvaluateFn)sub_06d8680,StringToStringId("ai-criterion-buddy-front",true));
    sub_06dae40(&g_1615458,(Unk_CriterionEvaluateFn)sub_06d8b80,StringToStringId("ai-criterion-roughly-unexposed",true));
    sub_06dae40(&g_1615470,(Unk_CriterionEvaluateFn)sub_06d8de0,StringToStringId("ai-criterion-exposure-dist",true));
    sub_06dae40(&g_1615488,(Unk_CriterionEvaluateFn)sub_06d8ea0,StringToStringId("ai-criterion-path-valid",true));
    sub_06dae40(&g_16154a0,(Unk_CriterionEvaluateFn)sub_06d8f00,StringToStringId("ai-criterion-black-list",true));
    sub_06dae40(&g_16154b8,(Unk_CriterionEvaluateFn)sub_06d8ff0,StringToStringId("ai-criterion-avoid-smoke-bomb",true));
    sub_06dae40(&g_16154d0,(Unk_CriterionEvaluateFn)sub_06d90f0,StringToStringId("ai-criterion-min-desired-dist",true));
    sub_06dae40(&g_16154e8,(Unk_CriterionEvaluateFn)sub_06d92c0,StringToStringId("ai-criterion-within-close-in-dist",true));
    sub_06dae40(&g_1615500,(Unk_CriterionEvaluateFn)sub_06d9400,StringToStringId("ai-criterion-path-start-towards-goal",true));
    sub_06dae40(&g_1615518,(Unk_CriterionEvaluateFn)sub_06d9470,StringToStringId("ai-criterion-cover-type",true));
    sub_06dae40(&g_1615530,(Unk_CriterionEvaluateFn)sub_06d9650,StringToStringId("ai-criterion-path-length-difference",true));
}
