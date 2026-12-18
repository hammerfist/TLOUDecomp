// shared/src/ndlib/anim/pose-matching.cpp (TU 1103, 0x9e7540..0x9edb28, 17 functions).
// Reconstruction by o55-ndanim-9.  Path from the assert strings (ComputeJointDifference,
// ConvertJointWeights, ComputeJointDiffFrameInternal pass this file name).
//
// Pose matching: joint differences between frames of two anims, used to find the best
// transition frame.  Reconstructed here: the small helpers, a smoothing filter used by game code
// (sub_09e7760), the default initialisers of two parameter records, the joint sampler
// sub_09e78c0 and ConvertJointWeights.  Types in unk/anim-layer.h.
//
// Sampling, foot contact, difference and frame selection reconstructed by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator
#include "unk/startup.h"       // g_1524d10
#include "unk/script.h"        // sub_0bc4d50
#include "unk/anim-layer.h"

#define POSE_MATCHING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/pose-matching.cpp"

static_assert(sizeof(Unk_9e7760_State) == 0x60, "layout");
static_assert(offsetof(Unk_9ed470_Params, m_38) == 0x38, "layout");
static_assert(sizeof(Unk_JointWeight) == 0x10, "layout");
static_assert(sizeof(Unk_DcJointWeight) == 0xc, "layout");

// File-local overlay (only this TU touches it): the pose-matching input read by sub_09e78c0
// and sub_09e7a00.  [V 0x9e7958..0x9e7988]
struct Unk_PoseMatchInput
{
    uint8_t pad_00[0xd];
    uint8_t m_mirror;     // +0x0d [V] mirror the sampled joint in X [I role]
    uint8_t pad_0e[0x42];
    __m128  m_rows[3];    // +0x50 [V] 3x3 rotation applied to the joint translation
};

// @func 0x009e7540 sym=_ZL11sub_09e7540PcmPKcz
// @func 0x009e7600 sym=_ZL11sub_09e7600PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e7540, sub_09e7600)

// @func 0x009e7720
void sub_09e7720(Unk_9e7760_State* pState)
{
    memset(pState, 0, sizeof(*pState));
}

// @func 0x009e7740
void sub_09e7740(Unk_9e7760_State* pState)
{
    memset(pState, 0, sizeof(*pState));
}

// Rates of the two inputs ((new - last) / dt) smoothed by a critically damped spring with the
// stiffness at g_1524d10 +0xc4; exp(-x) approximated by 1 / (1 + x + 0.48x^2 + 0.235x^3).
// @func 0x009e7760
void sub_09e7760(Unk_9e7760_State* pState, const Unk_Vec4* pA, const Unk_Vec4* pB,
                 const Unk_Vec4* pC, Unk_9e7760_Out* pOut, float dt)
{
    __m128 lastA = pState->m_00.m;
    __m128 lastB = pState->m_10.m;
    float invDt = 0.0f;
    if (dt > 0.0f)
        invDt = 1.0f / dt;
    __m128 a = pA->m;
    __m128 vInv = _mm_set1_ps(invDt);
    __m128 rateA = _mm_mul_ps(_mm_sub_ps(a, lastA), vInv);
    __m128 rateB = _mm_mul_ps(_mm_sub_ps(pB->m, lastB), vInv);
    pState->m_00 = a;
    pState->m_10 = *pB;

    float omega = *(const float*)(g_1524d10 + 0xc4);
    float x = omega * dt;
    float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    __m128 vOmega = _mm_set1_ps(omega);
    __m128 vDt = _mm_set1_ps(dt);
    __m128 vE = _mm_set1_ps(e);

    __m128 change = _mm_sub_ps(pState->m_20.m, rateA);
    __m128 temp = _mm_mul_ps(vDt, _mm_add_ps(pState->m_40.m, _mm_mul_ps(change, vOmega)));
    pState->m_40 = _mm_mul_ps(_mm_sub_ps(pState->m_40.m, _mm_mul_ps(vOmega, temp)), vE);
    __m128 resA = _mm_add_ps(rateA, _mm_mul_ps(_mm_add_ps(change, temp), vE));
    pState->m_20 = resA;

    change = _mm_sub_ps(pState->m_30.m, rateB);
    temp = _mm_mul_ps(vDt, _mm_add_ps(pState->m_50.m, _mm_mul_ps(vOmega, change)));
    pState->m_50 = _mm_mul_ps(vE, _mm_sub_ps(pState->m_50.m, _mm_mul_ps(vOmega, temp)));
    pState->m_30 = _mm_add_ps(rateB, _mm_mul_ps(vE, _mm_add_ps(change, temp)));

    if (pOut) {
        pOut->m_00 = a;
        pOut->m_10 = pState->m_10;
        pOut->m_20 = resA;
        pOut->m_30 = pState->m_30;
        pOut->m_40 = *pC;
    }
}

// @func 0x009e78b0
void sub_09e78b0()
{
}

// Joint transform of `frame`: from the align cache when the channel is cached (scale 1),
// else sampled from pSource; the translation is rotated by the input's 3x3 rows and, when
// m_mirror is set, mirrored in X (translation x negated, rotation (-x, y, z, -w)).
// No callers or references in the image.
// @func 0x009e78c0
void sub_09e78c0(const Unk_PoseMatchInput* pIn, const Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                 void* pSource, int32_t frame, Unk_AnimJointXform* pOut)
{
    Locator loc;
    Unk_AnimJointXform xf;
    if (ReadCachedChannel(&g_1721c50, pAnim->m_skelId, pAnim, channelId, &loc,
                          (float)frame * pAnim->field_28->field_24)) {
        xf.m_rot = loc.m_rot;
        xf.m_trans = loc.m_pos;
        xf.m_scale = _mm_set1_ps(1.0f);
    } else {
        sub_09f27d0(pSource, (uint16_t)frame, &xf);
    }

    const __m128 zero = _mm_setzero_ps();
    __m128 t = _mm_blend_ps(xf.m_trans.m, zero, 8);
    t = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(t), pIn->m_rows[2]),
                              _mm_add_ps(_mm_mul_ps(UnkV_Splat0(t), pIn->m_rows[0]),
                                         _mm_mul_ps(UnkV_Splat1(t), pIn->m_rows[1]))),
                   zero);
    xf.m_trans = t;
    if (pIn->m_mirror) {
        __m128 r = xf.m_rot.m;
        __m128 negX = _mm_xor_ps(UnkV_Splat0(t), _mm_set1_ps(-0.0f));
        t = _mm_blend_ps(t, negX, 1);
        // (0 - x, y, z, 0 - w)
        xf.m_rot = _mm_blend_ps(r, _mm_sub_ps(zero, r), 9);
        xf.m_trans = t;
    }
    *pOut = xf;
}

// @func 0x009ea340
void sub_09ea340(Unk_9ea340_Params* p)
{
    p->m_00 = 0;
    p->m_08 = 0;
    p->m_14 = 0;
    p->m_channel = 0xeb87513f;
    p->m_18[0] = 0.15f;
    p->m_18[1] = 0.16f;
    p->m_18[2] = 0.09f;
    p->m_18[3] = 0.1f;
    p->m_18[4] = 0.4f;
    p->m_18[5] = 1.0f;
    p->m_18[6] = 0.4f;
    p->m_18[7] = 0.8f;
}

// Joint weights of the DC settings `settingsId` (module 0x3be1d0f0) resolved against the
// skeleton `skelId`; nothing is written when the settings do not exist.
// @func 0x009ed2f0
void ConvertJointWeights(uint32_t settingsId, uint32_t skelId, uint32_t* pOut00,
                         Unk_JointWeight* pWeights, uint32_t* pCount, int32_t maxNumWeights)
{
    const Unk_DcJointWeightSettings* settings =
        (const Unk_DcJointWeightSettings*)sub_0bc4d50(settingsId, 0x3be1d0f0, NULL);
    if (!settings)
        return;
    RECON_ASSERT((int32_t)settings->m_count <= maxNumWeights, "settings->m_count <= maxNumWeights",
                 POSE_MATCHING_FILE, "ConvertJointWeights", 0x689);

    Unk_AnimSkelInfo* pSkel = sub_09d13b0(skelId);
    for (uint32_t i = 0; i < settings->m_count; i++) {
        Unk_JointWeight& newWeight = pWeights[i];
        newWeight.m_jointName = settings->m_pWeights[i].m_jointName;
        newWeight.m_jointIndex = sub_09de540(pSkel->m_38, pSkel->m_numJoints, newWeight.m_jointName);
        // UNRESOLVED: both %s arguments are "" in this build (names compiled out).
        RECON_ASSERTF(newWeight.m_jointIndex != -1, "newWeight.m_jointIndex != -1",
                      POSE_MATCHING_FILE, "ConvertJointWeights", 0x691,
                      "Can't find joint:%s on character, check %s\n", "", "");
        newWeight.m_08 = settings->m_pWeights[i].m_04;
        newWeight.m_0c = settings->m_pWeights[i].m_08;
    }
    // Q14: Snapshot both header words before writing either output.
    uint64_t header;
    memcpy(&header, settings, sizeof(header));
    *pOut00 = uint32_t(header);
    *pCount = uint32_t(header >> 32);
}

// @func 0x009ed470
void sub_09ed470(Unk_9ed470_Params* p)
{
    p->m_08 = 0;
    p->m_00 = 0;
    p->m_10[0] = p->m_10[1] = p->m_10[2] = p->m_10[3] = 0.0f;
    p->m_20 = 0;
    p->m_28 = 1.0f;
    p->m_30 = 0;
    p->m_38[0] = p->m_38[1] = p->m_38[2] = p->m_38[3] = 0.0f;
    p->m_channel = 0xeb87513f;
}
#include "unk/msg.h"

using Anim = Unk_9f99e0_Entry;
using Xform = Unk_AnimJointXform;
using V = Unk_Vec4;
void AnimateJoints(const Unk_Mat44*,Unk_AnimSkelInfo*,Anim*,const int*,int,Unk_Mat44*,float,void*,void*,void*);
#include <math.h>
float sub_1085fb0(float,int,int);

// @func 0x009e7a00
V sub_09e7a00(const Unk_PoseMatchInput* input, const Anim* anim, uint32_t channel,
                void* source, int n, int frame, bool loop, const Xform* cached, float rate)
{
    if (!source) return _mm_setzero_ps();
    int prev = frame>0 ? frame-1 : n-1-int(loop);
    if (prev<0) prev=0;
    int curr = frame%n;
    int next = (frame+1+(frame>=n-2 && loop))%n;
    auto sample = [&](int i) {
        if (cached) return cached[i].m_trans.m;
        Xform x;
        sub_09e78c0(input,anim,channel,source,uint16_t(i),&x);
        return x.m_trans.m;
    };
    auto a=sample(prev), b=sample(curr), c=sample(next);
    bool back = prev<curr || loop;
    auto before = back ? (b-a)*_mm_set1_ps(rate) : _mm_setzero_ps();
    if (next<=curr && !loop) return before;
    auto after = (c-b)*_mm_set1_ps(rate);
    return back ? before + (after-before)*_mm_set1_ps(.5f) : after;
}

namespace {
struct FrameBuffer { Xform* items; uint64_t field8; };
struct Frames { FrameBuffer* frames; int count; };
struct Score { uint32_t joint,kind; float raw,weighted; };
Unk_Mat44 poseMatrix(const Locator& loc)
{
    Unk_Mat44 mat;
    for (int i=0; i<3; ++i) {
        auto axis = _mm_setzero_ps();
        axis[i]=1;
        mat.row[i] = UnkQ_Rotate(loc.m_rot.m,axis);
    }
    mat.row[3] = _mm_blend_ps(loc.m_pos.m,_mm_set1_ps(1),8);
    return mat;
}
Locator sampleGround(uint32_t skeleton,const Anim* anim,uint32_t channel,float phase)
{
    Locator ref(_mm_setzero_ps(),_mm_set_ps(1,0,0,0)), loc;
    sub_09dc800(skeleton,anim,&ref,channel,&loc,false,phase);
    return loc;
}
}

// @func 0x009ecbb0 sym=_Z11sub_09ecbb0PvPKijjP16Unk_AnimSkelInfoPK16Unk_9f99e0_EntryjjP18Unk_AnimJointXformS8_S8_
void sub_09ecbb0(void* cached,const int* indices,unsigned n,uint32_t skeleton,
                  Unk_AnimSkelInfo* skel,const Anim* anim,uint32_t channel,unsigned frame,
                  Xform* current,Xform* end,Xform* start)
{
    const int frames = anim->field_28->field_22;
    RECON_ASSERT(frame<=unsigned(frames),"frame >= 0.f && frame <= numTotalFrames",
                 POSE_MATCHING_FILE,"SampleJointTransforms",0x556);
    auto sample = [&](int k,Xform* out) {
        if (auto c = (Frames*)cached) {
            RECON_ASSERT(k>=0 && k<c->count,"frame >= 0 && frame < m_numFrames",
                         ".\\ndlib/anim/pose-matching.h","GetFrameBuffer",0xe7);
            memcpy(out,c->frames[k].items,n*sizeof(Xform));
        } else {
            auto mat = poseMatrix(sampleGround(skeleton,anim,channel,float(k)/frames));
            AnimateJoints(&mat,skel,const_cast<Anim*>(anim),indices,n,nullptr,float(k),out,nullptr,nullptr);
        }
    };
    sample(frame,current);
    int last = frame ? int(frame) : (Unk_AnimEntryLoops(anim) ? frames-1 : 1);
    int prev = last-1;
    if (frames==1) last=prev=0;
    RECON_ASSERT(last>=0 && last<frames && prev>=0 && prev<frames,
                 "currFrame >= 0.f && currFrame < numTotalFrames && prevFrame >= 0.f && prevFrame < numTotalFrames",
                 POSE_MATCHING_FILE,"SampleJointTransforms",0x581);
    if (last==int(frame)) memcpy(end,current,n*sizeof(Xform));
    else sample(last,end);
    sample(prev,start);
}

namespace {
__m128 sampleVelocity(const Anim* anim,uint32_t skeleton,uint32_t channel,unsigned frame)
{
    float n = anim->field_28->field_22;
    auto a = sampleGround(skeleton,anim,channel,frame ? (frame-1)/n : 0);
    auto b = sampleGround(skeleton,anim,channel,frame ? frame/n : 1/n);
    auto delta = UnkQ_InvRotate(a.m_rot.m,b.m_pos.m-a.m_pos.m);
    return delta * UnkV_RecipNR(_mm_set1_ps(anim->field_28->field_2c)) * UnkV_RecipNR(_mm_set1_ps(30));
}
__m128 rotationStep(__m128 a,__m128 b,float dt)
{
    auto delta = UnkQ_Mul(UnkQ_Conj(a),b);
    auto norm = UnkV_Dot3(delta,delta);
    float angle = 2*atan2f(UnkV_SafeSqrt(norm)[0],delta[3]);
    auto axis = norm[0]>1.e-30f ? delta*UnkV_RsqrtNR(norm) : _mm_setr_ps(1,0,0,0);
    float halfAngle = angle/dt/30*.5f;
    auto q = axis * _mm_set1_ps(sub_1085fb0(halfAngle,0,0));
    q[3] = sub_1085fb0(halfAngle,1,0);
    return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
}
float asFloat(uint32_t u) { float f; memcpy(&f,&u,4); return f; }
}

// @func 0x009ebb40
float ComputeJointDifference(void* cacheI,void* cacheJ,uint32_t channel,
                             const Unk_JointWeight* weights,uint32_t n,int16_t rootIndex,
                             uint32_t skeleton,const Anim* a,uint32_t frameI,
                             const Anim* b,uint32_t frameJ,void* scores,void* used,
                             uint32_t capacity,float groundWeight)
{
    if (!n) return __FLT_MAX__;
    auto skel = sub_09d13b0(skeleton);
    unsigned ni = a->field_28->field_22, nj = b->field_28->field_22;
#define CHECK_DIFF(c,t,l) RECON_ASSERT(c,t,POSE_MATCHING_FILE,"ComputeJointDifference",l)
    CHECK_DIFF(ni,"pAnimI->m_pClipData->m_numTotalFrames > 0",0x5ca);
    CHECK_DIFF(nj,"pAnimJ->m_pClipData->m_numTotalFrames > 0",0x5cb);
    CHECK_DIFF(frameI<=ni,"frameI >= 0.f && frameI <= totalFramesI",0x5cc);
    CHECK_DIFF(frameJ<=nj,"frameJ >= 0.f && frameJ <= totalFramesJ",0x5cd);
    CHECK_DIFF(rootIndex>=0,"rootIndex >= 0",0x5d1);
    CHECK_DIFF(channel,"groundApRef != INVALID_STRING_ID",0x5d2);
#undef CHECK_DIFF
    ScopedTempAllocator temp("",0,"");
    int* indices = new int[n];
    for (unsigned i=0; i<n; ++i) indices[i]=weights[i].m_jointIndex;
    auto x = new Xform[n], y = new Xform[n];
    auto xe = new Xform[n], ye = new Xform[n];
    auto xs = new Xform[n], ys = new Xform[n];
    sub_09ecbb0(cacheI,indices,n,skeleton,skel,a,channel,frameI,x,xe,xs);
    sub_09ecbb0(cacheJ,indices,n,skeleton,skel,b,channel,frameJ,y,ye,ys);
    auto score = [&](uint32_t id,uint32_t kind,__m128 v,float weight) {
        float raw = UnkV_Dot3(v,v)[0], result = raw*weight;
        if (scores && used && *(int*)used<int(capacity))
            ((Score*)scores)[(*(int*)used)++] = {id,kind,raw,result};
        return result;
    };
    auto vi = sampleVelocity(a,skeleton,channel,frameI);
    auto vj = sampleVelocity(b,skeleton,channel,frameJ);
    float ground = score(0x19d64d2a,0x6654dd90,vi-vj,groundWeight);
    float pose=0, motion=0;
    for (unsigned i=0; i<n; ++i) {
        auto& w = weights[i];
        auto q = UnkQ_Mul(UnkQ_Conj(y[i].m_rot.m),x[i].m_rot.m);
        pose += score(w.m_jointName,0xd9a0c75f,q*UnkV_RecipNR(_mm_set1_ps(2)),asFloat(w.m_08));
        if (ni>1 && nj>1) {
            auto u = rotationStep(xs[i].m_rot.m,xe[i].m_rot.m,a->field_28->field_2c);
            auto v = rotationStep(ys[i].m_rot.m,ye[i].m_rot.m,b->field_28->field_2c);
            motion += score(w.m_jointName,0x5adfdeac,UnkQ_Mul(UnkQ_Conj(v),u),asFloat(w.m_0c));
        }
    }
    return motion+(pose+ground);
}

namespace {
struct Candidate { int frame; float cost; };
void sortCandidates(Candidate* values,int n)
{
    if (n<2) return;
    ScopedTempAllocator temp("",0,"");
    auto stack = new int[n*2];
    int depth = 0, lo = 0, hi = n-1;
    auto swap = [&](int i,int j) {
        auto t=values[i]; values[i]=values[j]; values[j]=t;
    };
    for (;;) {
        if (hi-lo<7) {
            for (int i=lo+1; i<=hi; ++i) {
                auto p = values[i];
                int j = i;
                while (j>0 && values[j-1].cost>p.cost) {
                    values[j] = values[j-1];
                    --j;
                }
                values[j] = p;
            }
            if (!depth) break;
            hi=stack[--depth]; lo=stack[--depth];
            continue;
        }
        swap((lo+hi)/2,lo+1);
        if (values[lo].cost>values[hi].cost) swap(lo,hi);
        if (values[lo+1].cost>values[hi].cost) swap(lo+1,hi);
        if (values[lo].cost>values[lo+1].cost) swap(lo,lo+1);
        auto pivot=values[lo+1];
        int i=lo+1, j=hi;
        for (;;) {
            do { ++i; } while (i<=j && values[i].cost<pivot.cost);
            do { --j; } while (j>=i && values[j].cost>pivot.cost);
            if (j<i) break;
            swap(i,j);
        }
        swap(lo+1,j);
        // The bound is the stack size in bytes (n*8), compared against an entry index, as in the original.
        RECON_ASSERT(depth+2<=n*8,"jstack <= (I32)bufferSize",".\\corelib/util/bigsort.h","QuickSort",79);
        if (hi-i>=j-lo-1) {
            stack[depth++]=i; stack[depth++]=hi; hi=j-1;
        } else {
            stack[depth++]=lo; stack[depth++]=j-1; lo=i;
        }
    }
}
}

// @func 0x009ed4b0
bool sub_09ed4b0(const Unk_9ed470_Params* p,void*,void*,void*,void*,int* result)
{
    auto first = (const Anim* const*)p->m_10;
    auto a=first[0], b=first[1];
    unsigned skeleton=p->m_00>>32;
    int frame=int(p->m_20);
    // 0x9ed4e6 jumps over the upper-bound comparison for nonnegative frames.
    if (frame<0 && frame>=a->field_28->field_22) return false;
    int n=b->field_28->field_22;
    auto clamp = [&](float t) {
        int f=int(t*n);
        return f<0 ? 0 : f>n ? n : f;
    };
    int begin=clamp(asFloat(p->m_20>>32)), end=clamp(p->m_28);
    uint32_t weight=0,count=0;
    Unk_JointWeight weights[64];
    ConvertJointWeights(uint32_t(p->m_00),skeleton,&weight,weights,&count,64);
    if (!count) return false;
    auto skel=sub_09d13b0(skeleton);
    auto root=sub_09de540(skel->m_38,skel->m_numJoints,0x19d64d2a);
    ScopedTempAllocator temp("",0,"");
    RECON_ASSERT(n>=2,"numTotalFramesJ >= 2",POSE_MATCHING_FILE,"ComputeJointDiffFrameInternal",0x6d1);
    Candidate* candidates = new Candidate[n];
    for (int i=0; i<n; ++i) candidates[i]={i,__FLT_MAX__};
    auto cache=(void* const*)p->m_38;
    for (int i=begin; i<end; ++i)
        candidates[i].cost = ComputeJointDifference(cache[0],cache[1],p->m_channel,weights,count,
                                                    root,skeleton,a,frame,b,i,nullptr,nullptr,0,asFloat(weight));
    sortCandidates(candidates,n);
    if (!(candidates[0].cost<__FLT_MAX__)) return false;
    *result=candidates[0].frame;
    return true;
}

// @func 0x009edb20
bool sub_09edb20(const Unk_9ed470_Params* p,int32_t* result)
{
    return sub_09ed4b0(p,nullptr,nullptr,nullptr,nullptr,result);
}

namespace {
struct FootSegment { int state,first,last; };
struct FootInfo { FootSegment segments[64]; int count; };
struct FootPose { Unk_Mat44 mat[4]; V speed[4]; };
Locator fromFootMatrix(const Unk_Mat44& m)
{
    auto t=m;
    for (int i=0; i<4; ++i) t.row[i].m[3]=(i==3);
    V q;
    sub_0cd1060(&q,t);
    return Locator(t.row[3].m,q.m);
}
}

// @func 0x009ea370 sym=_Z11sub_09ea370PK17Unk_9ea340_ParamsPvS2_
bool sub_09ea370(const Unk_9ea340_Params* p,void* right,void* left)
{
    RECON_ASSERT(right,"outRightFootInfo != NULL",POSE_MATCHING_FILE,"AnalyzeFootContact2",0x3ff);
    RECON_ASSERT(left,"outLeftFootInfo != NULL",POSE_MATCHING_FILE,"AnalyzeFootContact2",0x400);
    auto skel=sub_09d13b0(p->m_00);
    auto anim=(Anim*)p->m_08;
    int n=anim->field_28->field_22;
    if (!n) return false;
    auto joint = [&](unsigned id) { return sub_09de540(skel->m_38,skel->m_numJoints,id); };
    int indices[] = {joint(0xc00a46f7),0,joint(0xf273a70c),0};
    indices[1]=joint(0xe7dc1982);
    indices[3]=joint(0x97095c11);
    for (int index:indices) if (index<0) return false;
    auto poses=(FootPose*)__builtin_alloca(n*sizeof(FootPose));
    bool loop=Unk_AnimEntryLoops(anim);
    for (int i=0; i<n; ++i) {
        auto mat = poseMatrix(sampleGround(p->m_00,anim,p->m_channel,float(i)/n));
        AnimateJoints(&mat,skel,anim,indices,4,poses[i].mat,float(i),nullptr,nullptr,nullptr);
    }
    for (int j=0; j<4; ++j) {
        auto delta = [&](int i) {
            auto a=fromFootMatrix(poses[i].mat[j]);
            auto b=fromFootMatrix(poses[i+1].mat[j]);
            return UnkQ_InvRotate(a.m_rot.m,b.m_pos.m-a.m_pos.m);
        };
        auto speed = [&](int prev,int next) {
            auto a=delta(prev);
            auto d = prev==next ? a : a+(delta(next)-a)*_mm_set1_ps(.5f);
            auto sq=UnkV_Dot3(d,d);
            auto len=UnkV_SafeSqrt(sq);
            if (!(len[0]>0 && sq[0]>1.e-30f)) return _mm_setzero_ps();
            return d*UnkV_RsqrtNR(sq)*(len*_mm_set1_ps(anim->field_28->field_1c));
        };
        for (int i=1; i<n-1; ++i) poses[i].speed[j]=speed(i-1,i);
        if (n==1) poses[0].speed[j]=_mm_setzero_ps();
        else if (loop) poses[0].speed[j]=poses[n-1].speed[j]=speed(n-2,0);
        else {
            poses[0].speed[j]=speed(0,0);
            poses[n-1].speed[j]=speed(n-2,n-2);
        }
    }
    for (int foot=0; foot<2; ++foot) {
        auto states=(int*)__builtin_alloca(n*sizeof(int));
        for (int i=0; i<n; ++i) {
            int band=i && states[i-1]>2;
            auto contact = [&](int k) {
                int j=foot*2+k;
                auto velocity=poses[i].speed[j].m;
                auto loc=fromFootMatrix(poses[i].mat[j]);
                float threshold=p->m_18[4+k*2+band];
                return loc.m_pos.m[1]<p->m_18[k*2+foot] && UnkV_Dot3(velocity,velocity)[0]<threshold*threshold;
            };
            bool ankle=contact(0), toe=contact(1);
            states[i]=ankle ? (toe ? 1 : 3) : (toe ? 2 : 4);
        }
        // Collapse a one-frame toe segment when both neighbouring samples
        // and the frame following it return to the same contact mode.
        for (int i=1; i+2<n; ++i) {
            int before=states[i-1];
            if (states[i]==2 && states[i+1]!=2 && (before==1 || before==4) && states[i+2]==before) {
                states[i]=states[i+1]=before;
                i+=2;
            }
        }
        auto out=(FootInfo*)(foot ? left : right);
        int start=0;
        for (int i=0; i<n; ++i) {
            if (i<n-1 && states[i+1]==states[i]) continue;
            if (foot) RECON_ASSERT(out->count<64,"leftFootInfo.m_numSegments < SingleFootSegmentInfo::kMaxNumFootSegments",
                                   POSE_MATCHING_FILE,"AppendNewFootStateSegment",0x33c);
            else RECON_ASSERT(out->count<64,"rightFootInfo.m_numSegments < SingleFootSegmentInfo::kMaxNumFootSegments",
                              POSE_MATCHING_FILE,"AppendNewFootStateSegment",0x336);
            out->segments[out->count++]={states[i],start,i};
            start=i+1;
        }
    }
    return true;
}

namespace {
struct PoseGoal {
    uint8_t enabled, useVelocity;
    uint8_t pad[2];
    uint32_t channel;
    uint64_t unknown;
    V pos, velocity;
};
struct GoalSet {
    float begin, end, stop;
    uint8_t relative, mirror;
    uint8_t pad[18];
    V up;
    uint8_t extra[0x60];
    PoseGoal goals[16];
};
static_assert(offsetof(GoalSet,goals)==0x90,"goal layout");
struct MatchList {
    float threshold, phases[128], costs[128];
    unsigned count;
};
struct Target {
    uint32_t channel;
    void* source;
    bool useVelocity;
    __m128 pos,velocity;
};
float saturate(float t) { return !(t<=1) ? 1 : t>=0 ? t : 0; }
float dot(__m128 a,__m128 b) { return UnkV_Dot3(a,b)[0]; }
float horizontal(__m128 a,__m128 b) { return a[0]*b[0]+a[2]*b[2]; }
__m128 unitVector(__m128 v)
{
    auto sq=UnkV_Dot3(v,v);
    return sq[0]>1.e-30f ? v*UnkV_RsqrtNR(sq) : _mm_setzero_ps();
}
__m128 between(__m128 a,__m128 b)
{
    float d=dot(a,b);
    auto identity=_mm_setr_ps(0,0,0,1);
    if (!(d<.999999f)) return identity;
    auto c=_mm_setr_ps(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0);
    float len=UnkV_SafeSqrt(UnkV_Dot3(c,c))[0];
    if (!(len>1.e-5f)) return d<0 ? _mm_setr_ps(0,1,0,0) : identity;
    auto q=c*_mm_set1_ps((d<1 ? __builtin_sqrtf(.5f-.5f*d) : 0)/len);
    q[3]=d>-1 ? __builtin_sqrtf(.5f+.5f*d) : 0;
    return q;
}
float poseCost(__m128 pos,__m128 goal,__m128 velocity,__m128 desired,bool relative,
               bool useVelocity,__m128 rootVelocity,__m128 rootGoal)
{
    auto u=unitVector(velocity),v=unitVector(desired);
    if (!relative) {
        auto error=pos-goal;
        return horizontal(error,error)+__builtin_fabsf(error[1])-(useVelocity ? horizontal(u,v) : 0);
    }
    float d=dot(unitVector(pos),unitVector(goal));
    if (!useVelocity) {
        float c=saturate(d);
        return 1/(c>__FLT_MIN__ ? c : __FLT_MIN__);
    }
    auto a=unitVector(rootVelocity), b=unitVector(rootGoal);
    float sim=__builtin_fabsf(UnkV_Dot4(between(a,u),between(b,v))[0]);
    float x=horizontal(a,b), y=horizontal(u,v);
    float s=sim*(x<y ? x : y);
    float r=__builtin_sqrtf(__builtin_fabsf(s));
    if (s<0) r=-r;
    return 12-10*d*d*d-r*r*r;
}
}

// @func 0x009e7ec0
float sub_09e7ec0(void* animation,void* request,void* output)
{
    auto anim=(Anim*)animation;
    auto p=(GoalSet*)request;
    auto input=(Unk_PoseMatchInput*)request;
    auto results=(MatchList*)output;
    if (!anim) return -1;
    for (auto& g:p->goals)
        if (g.enabled) g_1721c50.TryCacheAnim(anim,g.channel,0,1);
    float rate=anim->field_28->field_2c;
    bool loop=Unk_AnimEntryLoops(anim);
    auto align=between(p->up.m,_mm_setr_ps(0,1,0,0));
    Target targets[16];
    int count=0,n=-1;
    for (auto& g:p->goals) {
        if (!g.enabled) continue;
        auto src=const_cast<void*>(sub_09f2960(anim,g.channel));
        if (!src) continue;
        int frames=*(uint16_t*)src;
        if (n>=0 && frames!=n) return -1;
        n=frames;
        targets[count++]={g.channel,src,bool(g.useVelocity),UnkQ_Rotate(align,g.pos.m),
                          UnkQ_Rotate(align,g.velocity.m)};
    }
    if (!count) return -1;
    if (count==1 && p->relative) return 0;
    int start=int(n*p->begin), end=int(n*p->end)+1;
    int span=(end<n ? end : n)-start;
    if (span<0) return -1;
    if (!span) span=1;
    ScopedTempAllocator temp("",0,"");
    auto cache=g_1524d10[0xc3] ? nullptr : new Xform[count*span];
    auto sample = [&](int j,int i) {
        Xform x;
        sub_09e78c0(input,anim,targets[j].channel,targets[j].source,uint16_t(i),&x);
        return x;
    };
    if (cache) for (int j=0; j<count; ++j)
        for (int i=0; i<span; ++i) cache[j*span+i]=sample(j,i);

    __m128 a[16],b[16],c[16],before[16],after[16];
    auto position = [&](int j,int i) {
        if (cache && unsigned(i)<unsigned(span)) return cache[j*span+i].m_trans.m;
        return sample(j,i).m_trans.m;
    };
    auto velocity = [&](int j,int i) {
        auto& t=targets[j];
        // The channel sampler can wrap to either end of the clip.
        auto cached=cache && span==n ? cache+j*span : nullptr;
        return sub_09e7a00(input,anim,t.channel,t.source,n,i,loop,cached,rate).m;
    };
    int previous=loop ? span-2 : 0;
    int first=loop ? 0 : 1;
    for (int j=0; j<count; ++j) {
        int f=(previous+start)%n;
        a[j]=position(j,f);
        b[j]=position(j,(first+start)%n);
        c[j]=position(j,(f+2)%n);
        before[j]=velocity(j,previous);
    }
    float best=__FLT_MAX__, bestPhase=0, step=1.f/(n-1);
    auto clamp = [&](float t) {
        float v=t>=p->begin ? t : p->begin;
        return t<=p->end ? v : p->end;
    };
    for (int i=first; i<span; previous=i++) {
        int lo=(start+previous)%n, hi=(start+i)%n;
        for (int j=0; j<count; ++j) {
            a[j]=b[j];
            b[j]=c[j];
            c[j]=position(j,(hi+1)%n);
            after[j]=velocity(j,i);
        }
        int skip = p->relative!=0;
        auto offset = [&](const __m128* v,int j) { return skip ? v[j]-v[0] : v[j]; };
        auto wanted = [&](int j) {
            return skip ? targets[j].pos-targets[0].pos : targets[j].pos;
        };
        float sum=0;
        for (int j=skip; j<count; ++j) {
            auto pos=offset(a,j), d=offset(b,j)-pos;
            auto sq=UnkV_Dot3(d,d);
            if (sq[0]>=__FLT_EPSILON__)
                sum+=saturate(dot(d,wanted(j)-pos)*UnkV_RecipNR(sq)[0]);
        }
        float t=sum*(1.f/(count-skip));
        auto lerp = [&](__m128 u,__m128 v) { return u+(v-u)*_mm_set1_ps(t); };
        auto rootVelocity=lerp(before[0],after[0]);
        float cost=0;
        for (int j=skip; j<count; ++j) {
            auto& target=targets[j];
            float score=poseCost(lerp(offset(a,j),offset(b,j)),wanted(j),lerp(before[j],after[j]),
                                 target.velocity,skip,target.useVelocity && !g_1524d10[0xc2],
                                 rootVelocity,targets[0].velocity);
            if (t>__FLT_MIN__ && t<1) score-=.25f;
            cost+=score;
        }
        float x=lo*step, y=hi*step;
        float phase=y<x ? fmodf(x+t*(1-x+y),1) : x*(1-t)+y*t;
        if (cost<best) {
            best=cost;
            bestPhase=phase;
            if (p->stop>cost && p->stop>0) break;
        }
        if (results && results->count<128 && results->threshold>cost) {
            results->phases[results->count]=clamp(phase);
            results->costs[results->count++]=cost;
        }
        for (int j=0; j<count; ++j) before[j]=after[j];
    }
    return clamp(bestPhase);
}
