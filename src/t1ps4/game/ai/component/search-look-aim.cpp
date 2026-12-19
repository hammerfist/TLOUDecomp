// t1ps4/src/game/ai/component/search-look-aim.cpp (TU 222)
// Reconstruction by pending2. Search controller offsets and local parameter names inferred.
#include "unk/ai-anim-controllers.h"
#include "unk/game-interactable.h"
#include <string.h>
using namespace Unk_Ctrl;
#define LOOK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/search-look-aim.cpp"

inline void* operator new(size_t,void* p) noexcept {return p;}
const void* sub_00c2c20(Character*);
const void* sub_0bc4d50(U32,U32,const void*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
struct LookParameters { U8 data[0x78]; };
struct alignas(16) LookQuery { U8 data[0x80]; };
static float clampLook(float v) { return __builtin_fminf(1,__builtin_fmaxf(0,v)); }
static Process* lookOwner(void* s) {
    return Unk_ProcessFromHandleNoMark(at<Unk_ProcessHandleRec*>(s,0x3c0),at<U32>(s,0x3c8));
}
static Locator eyeTransform(Character* p) { return slot<Locator>(p,0x7f0); }
static I32 lookTime() { return now(GetContextProcess()); }


// @func 0x001bf200 sym=_ZN21Unk_SearchLookAimModeC2Ev
Unk_SearchLookAimMode::Unk_SearchLookAimMode() {}

// @func 0x001c7a90
void sub_01c7a90() {}

// @func 0x001c7aa0
void sub_01c7aa0() {}

// @func 0x001c7ab0
void sub_01c7ab0() {}

// @func 0x001c7ac0
void sub_01c7ac0() {}

// @func 0x001c7a50
void sub_01c7a50() {}

// @func 0x001c7a60
void sub_01c7a60() {}

// @func 0x001c7a70
void sub_01c7a70() {}

// @func 0x001c7a80
void sub_01c7a80() {}

// @func 0x001c7ad0 sym=_ZN21Unk_SearchLookAimModeD1Ev
// Unk_SearchLookAimMode::~Unk_SearchLookAimMode is inline in unk/game-ai.h (empty; derived destructors
// call the base destructor directly); emitted here with the vtable.

// @func 0x001c7ae0 sym=_ZN21Unk_SearchLookAimModeD0Ev


// @func 0x001bf230
U32 Unk_SearchLookAimMode::vf_28() const { return 0x7af8f631; }

// @func 0x001bfc70
void Unk_SearchLookAimMode::vf_30() {}

// @func 0x001c7b00
Unk_LookAimMode* Unk_SearchLookAimMode::vf_20(void* mem) const { return new(mem) Unk_SearchLookAimMode; }


// @func 0x001bf3b0
bool sub_01bf3b0(void* s)
{
    auto* p=lookOwner(s);
    if (!p) return false;
    U32 id=sub_09cd890(sub_09fad80(anim(p)));
    return id==0x3daee117 || id==0xe07dccd;
}


// @func 0x001bfc80
bool sub_01bfc80(void* s,Unk_Vec4* pos)
{
    auto* p=lookOwner(s);
    if (!p) return false;
    auto* knowledge=at<void*>(p,0xf40);
    if (!knowledge) return false;
    auto* node=sub_021db50(knowledge);
    auto* end=sub_021db60(knowledge);
    for (;node!=end;node=at<Unk_AiEntityNode*>(node,8)) {
        auto* entity=slot<void*>(node,0x20);
        if (slot<U32>(entity,0)!=0xdf63802c) continue;
        auto* obj=slot<void*>(entity,8);
        if (!obj || !sub_0bebb00(at<Unk_TypeRecord*>(obj,0x38),0xf7eda26f)) continue;
        if (!at<U8>(entity,0x4c) && (g_15198f8.sub_00727f0()<3 || !at<U8>(entity,0x4d))) continue;
        if (pos) *pos=at<Unk_Vec4>(entity,0x10);
        return true;
    }
    return false;
}


// @func 0x001bfdd0
U32 sub_01bfdd0(I32 mode)
{
    switch (mode) {
    case -1: return 0x2b3b1bbc;
    case 0: return 0x9be7ea69;
    case 1: return 0xe4891e40;
    case 2: return 0xc12eaae7;
    case 3: return 0xee73cc35;
    case 4: return 0xd71fc5f0;
    default: return 0;
    }
}

// @func 0x001bfdf0
const char* sub_01bfdf0(I32 mode)
{
    static const char* const names[]={"mode-none","mode-idle","mode-surroundings","mode-suspicious","mode-look-open-space","mode-look-corridor"};
    return (U32)(mode+1)<6?names[mode+1]:"";
}

// @func 0x001c6e70
const void* sub_01c6e70(void*,U32 id) { return sub_0bc4d50(id,0x103810db,nullptr); }


// @func 0x001c1620
LookParameters* sub_01c1620(void* s,U32 id)
{
    auto* data=(void*)sub_01c6e70(s,0x3f3a275a);
    auto* params=at<LookParameters*>(data,8);
    for (I32 i=0;i<at<I32>(data,0);i++) if (at<U32>(&params[i],0)==id) return params+i;
    return nullptr;
}


// @func 0x001bfe10
Unk_Vec4 sub_01bfe10(U32 handle,LookParameters* params)
{
    auto* pack=(Unk_ActionPack*)sub_0898540(&handle);
    if (pack && pack->m_type==0xac710200)
        return at<BoundFrame>(pack,0x20).GetLocatorWs().m_pos.m+_mm_setr_ps(0,at<float>(params,0x54),0,0);
    if (pack && pack->m_type==0xac710201)
        return ((TraversalActionPack*)pack)->sub_0891040().m+_mm_setr_ps(0,at<float>(params,0x50),0,0);
    return _mm_setzero_ps();
}

static float lookSetting(void* s,LookParameters* config,bool weight)
{
    if (!at<U8>(s,0x2d0)) return weight?at<float>(config,0x5c):-1;
    I32 count=at<signed char>(s,0x2d2),i=at<signed char>(s,0x2d3);
    if (i>=0 && i<count && (count==2 || count==3))
        return at<float>(at<void*>(config,count==2?0x18:0x20),4*((weight?2:1)*count+i));
    return at<float>(config,weight?0x64:0x60);
}


// @func 0x001c2f70
float sub_01c2f70(void* s)
{
    I32 mode=at<I32>(s,0x3c);
    if (mode==-1 || at<I32>(s,0x348)==1) return 1;
    return lookSetting(s,sub_01c1620(s,sub_01bfdd0(mode)),true);
}


// @func 0x001bfbf0
Unk_BuddyLookAimResult sub_01bfbf0(void* s,Character* p)
{
    Unk_BuddyLookAimResult result;
    if (at<U8>(s,0x40)) {
        const Locator eye=eyeTransform(p);
        result.m_valid=true;
        result.field_10=eye.m_pos.m+at<Unk_Vec4>(s,0x180).m;
        result.field_20=result.field_10;
        result.field_34=sub_01c2f70(s);
    }
    return result;
}


// @func 0x001bfa50
Unk_BuddyLookAimResult Unk_SearchLookAimMode::Evaluate(Process* process)
{
    auto* p=sub_0095be0(process);
    RECON_ASSERT(p,"pNpc",LOOK_FILE,"Evaluate",0x5b);
    if (void* s=(void*)sub_00c2c20(p)) {
        auto result=sub_01bfbf0(s,p);
        if (result.m_valid) return result;
    }
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    Unk_Vec4 point=loc.m_pos.m+axisZ(loc.m_rot.m)*_mm_set1_ps(50);
    return Unk_BuddyLookAimResult(point,point);
}

bool sub_01bf460(void*,Character*,LookQuery*,bool,bool);
void sub_01bf6f0(void*,Character*,LookQuery*);

// @func 0x001bf240
void Unk_SearchLookAimMode::Update(Process* process)
{
    auto* p=sub_0095ba0(process);
    RECON_ASSERT(p,"pNpc",LOOK_FILE,"Update",0x33);
    auto* s=sub_00c2b20(p);
    if (!s || !at<U8>(s,0x344) || at<U8>(s,0x345)) return;
    bool force=g_15761d0[0x1c0]!=0,debug=g_15761d0[0x1c1]!=0;
    if (!force) {
        if (!(at<U16>(at<void*>(at<void*>(p,0xf40),0x118),4)&0x2000)) force=true;
        else force=sub_01bf3b0(s) && !debug && at<I32>(s,0x3c)!=2;
    }
    LookQuery query{};
    at<U32>(&query,4)=~0u;
    at<float>(&query,0xc)=-1;
    at<I32>(&query,0x10)=0xc0000000;
    sub_0898520(query.data+0x14,nullptr);
    at<U16>(&query,0x40)=at<U16>(&query,0x50)=0xffff;
    if (sub_01bf460(s,p,&query,force,debug)) sub_01bf6f0(s,p,&query);
}

static constexpr I32 kNeverLook=0xc0000000;
static bool finiteLook(__m128 v) { return __builtin_isfinite(v[0]) && __builtin_isfinite(v[1]) && __builtin_isfinite(v[2]); }
static __m128 flatFacing(float yaw) { return _mm_setr_ps(sinf(yaw),0,cosf(yaw),0); }
static float lookLength(__m128 v) { return sqrtf(dot(v,v)); }
// Q14: unit() and the quaternion Z axis with the swapped-pair horizontal sum (vaddps operand
// order of the original); the shared unit() keeps the other order for its matching callers.
static __m128 unitP(__m128 a,__m128 b) { return UnkV_NormalizeOr(a,UnkV_Dot3P(a,a),b); }
static __m128 lookAxisZ(__m128 q)
{
    __m128 x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    __m128 qq=_mm_mul_ps(q,q);
    __m128 a=_mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 c=_mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 b=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(UnkV_Splat0(qq),UnkV_Splat1(qq)));
    __m128 fwd=_mm_unpackhi_ps(_mm_unpackhi_ps(a,b),c);
    return _mm_add_ps(_mm_add_ps(fwd,fwd),_mm_setr_ps(0,0,1,0));
}


// @func 0x001c0760
void InternalLookAtVecLsToAngle(const Unk_Vec4& v,float* yaw,float* pitch,float overridePitch)
{
    RECON_ASSERT(finiteLook(v.m),"IsFinite(v)",LOOK_FILE,"InternalLookAtVecLsToAngle",0x142);
    auto flat=_mm_blend_ps(v.m,_mm_setzero_ps(),2);
    float len=lookLength(flat);
    *pitch=overridePitch>=0?overridePitch:len<.01f?0:atanf(v.m[1]/len)*57.29578f;
    float z=unit(flat,_mm_setzero_ps())[2];
    float angle=acosf(__builtin_fmaxf(-1,__builtin_fminf(z,1)));
    RECON_ASSERT(__builtin_isfinite(angle),"IsFinite(radLs)",LOOK_FILE,"InternalLookAtVecLsToAngle",0x161);
    *yaw=(v.m[0]>=0?angle:-angle)*57.29578f;
    RECON_ASSERT(__builtin_isfinite(*yaw),"IsFinite(*outHoriDegLs)",LOOK_FILE,"InternalLookAtVecLsToAngle",0x167);
    RECON_ASSERT(__builtin_isfinite(*pitch),"IsFinite(*outVertDegLs)",LOOK_FILE,"InternalLookAtVecLsToAngle",0x168);
}


// @func 0x001c0b00
float AngularMoveTo(float old,float desired,float delta)
{
    RECON_ASSERT(__builtin_isfinite(old),"IsFinite(old)",LOOK_FILE,"AngularMoveTo",0x193);
    RECON_ASSERT(__builtin_isfinite(desired),"IsFinite(desired)",LOOK_FILE,"AngularMoveTo",0x194);
    RECON_ASSERT(__builtin_isfinite(delta),"IsFinite(delta)",LOOK_FILE,"AngularMoveTo",0x195);
    if (delta>fabsf(old-desired)) return desired;
    return desired>old?old+delta:old>desired?old-delta:desired;
}


// @func 0x001c0c60
Unk_Vec4 InternalLookAtAngleToVecLs(float yaw,float pitch)
{
    RECON_ASSERT(__builtin_isfinite(yaw),"IsFinite(horiDegLs)",LOOK_FILE,"InternalLookAtAngleToVecLs",0x12c);
    RECON_ASSERT(__builtin_isfinite(pitch),"IsFinite(vertDegLs)",LOOK_FILE,"InternalLookAtAngleToVecLs",0x12d);
    auto flat=flatFacing(yaw*.017453293f);
    RECON_ASSERT(finiteLook(flat),"IsFinite(desiredLookAtHoriVecLs)",LOOK_FILE,"InternalLookAtAngleToVecLs",0x133);
    float angle=pitch*.017453293f;
    auto v=flat*_mm_set1_ps(cosf(angle))+_mm_setr_ps(0,sinf(angle),0,sinf(angle));
    RECON_ASSERT(finiteLook(v),"IsFinite(finalDesiredVecLs)",LOOK_FILE,"InternalLookAtAngleToVecLs",0x136);
    auto n=unit(v,_mm_setzero_ps());
    RECON_ASSERT(finiteLook(n),"IsFinite(finalDesiredLsNorm)",LOOK_FILE,"InternalLookAtAngleToVecLs",0x13a);
    return n;
}


// @func 0x001c0f30
Unk_Vec4 sub_01c0f30(void* target) { return InternalLookAtAngleToVecLs(at<float>(target,0x30),at<float>(target,0x34)); }

// @func 0x001c09e0
Unk_Vec4 sub_01c09e0(void* target,const Locator* loc)
{
    auto local=sub_01c0f30(target);
    return UnkQ_Rotate(loc->m_rot.m,local.m);
}


// @func 0x001c0a80
void sub_01c0a80(const Unk_Vec4& dir,const Locator* loc,float* yaw,float* pitch,float angle)
{
    InternalLookAtVecLsToAngle(UnkQ_InvRotate(loc->m_rot.m,dir.m),yaw,pitch,angle);
}

// @func 0x001c0f60
void sub_01c0f60(void* target,const Unk_Vec4& dir,float angle)
{
    at<U32>(target,0)=1;
    at<Unk_Vec4>(target,0x20)=_mm_setzero_ps();
    InternalLookAtVecLsToAngle(dir,&at<float>(target,0x30),&at<float>(target,0x34),angle);
}

// @func 0x001c0f90
void SetDesiredLookAtPointWs(void* target,const Unk_Vec4& pos)
{
    at<U32>(target,0)=2;
    at<Unk_Vec4>(target,0x20)=pos;
    // Q14: test xyz together, repeating z in the last lane so w does not affect the result.
    const __m128 xyz = _mm_permute_ps(at<Unk_Vec4>(target,0x20).m, _MM_SHUFFLE(2, 2, 1, 0));
    const __m128 exponent = _mm_set1_ps(__builtin_inff());
    const __m128 invalid = _mm_cmpeq_ps(_mm_and_ps(xyz, exponent), exponent);
    RECON_ASSERT(!_mm_movemask_ps(invalid),"IsFinite(m_desiredLookAtPointWs)",LOOK_FILE,"SetDesiredLookAtPointWs",0x186);
}

// @func 0x001c1000
void sub_01c1000(void* target,Character* p)
{
    at<Unk_Vec4>(target,0x10)=unitP(lookAxisZ(eyeTransform(p).m_rot.m),_mm_setzero_ps());
}

static void clearLookQuery(void* query)
{
    at<U8>(query,0)=0;
    at<I32>(query,4)=-1;
    at<U32>(query,8)=0;
    at<float>(query,0xc)=-1;
    at<I32>(query,0x10)=kNeverLook;
    sub_0898520((U8*)query+0x14,nullptr);
    memset((U8*)query+0x20,0,0x20);
    at<U16>(query,0x40)=at<U16>(query,0x50)=0xffff;
    memset((U8*)query+0x60,0,0x20);
}

// @func 0x001c4240
void sub_01c4240(void* s)
{
    at<U8>(s,0x2d0)=0;
    at<U8>(s,0x2d1)&=~3;
    at<U32>(s,0x330)=0;
}
static void resetCorridor(void* s)
{
    at<U8>(s,0x381)=0xff;   // two byte stores, high byte first [V 0x1c4271]
    at<U8>(s,0x380)=0xff;
    memset((U8*)s+0x390,0,32);
}


// @func 0x001c4260
void sub_01c4260(void* s)
{
    at<Unk_Vec4>(s,0x3b0)=at<Unk_Vec4>(s,0x60);
    resetCorridor(s);
}

// @func 0x001c4290
void sub_01c4290(void* s) { at<I32>(s,0x340)=kNeverLook; }

// @func 0x001c2320
void sub_01c2320(void* s,I32 mode)
{
    if (mode==3) sub_01c4240(s);
    if (mode==4) sub_01c4260(s);
}

// @func 0x001c10f0
void sub_01c10f0(void* s)
{
    for (U32 i=0;i<15;++i) at<I32>(s,i*4)=kNeverLook;
    at<I32>(s,0x3c)=-1;
    clearLookQuery((U8*)s+0x40);
    for (U32 i=0;i<8;i++) {
        auto* r=(U8*)s+0xc0+20*i;
        at<I32>(r,0)=-1;
        at<U16>(r,4)=0xffff;
        sub_0898520(r+8,nullptr);
        at<I32>(r,12)=at<I32>(r,16)=kNeverLook;
    }
    at<U8>(s,0x2d0)=0;
    at<U8>(s,0x2d1)&=~3;
    at<U16>(s,0x2d2)=0xff00;
    at<Unk_Vec4>(s,0x320)=_mm_setzero_ps();
    at<U32>(s,0x340)=0;
    resetCorridor(s);
    at<void*>(s,0x3c0)=nullptr;
    at<U32>(s,0x3c8)=0;
    memset((U8*)s+0x1b0,0,9*32);
}


// @func 0x001c1690
Unk_Vec4 LookAroundMapIndexToDirectionLs(LookParameters* config,I32 index)
{
    RECON_ASSERT((U32)index<9,"index >= 0 && index < maxResolution",LOOK_FILE,"LookAroundMapIndexToDirectionLs",0x400);
    float t=clampLook(index*.125f);
    return flatFacing(((1-t)*at<float>(config,0x30)+t*at<float>(config,0x34))*.017453293f);
}

// @func 0x001c1840
void sub_01c1840(void* s)
{
    for (U32 i=0;i<9;++i) at<U32>(s,0x1c0+i*32)=0;
    at<U32>(s,0x160)=0;
    at<Unk_Vec4>(s,0x370)=_mm_setzero_ps();
    at<Unk_Vec4>(s,0x3b0)=_mm_setzero_ps();
    memset((U8*)s+0x34c,0,24);
    resetCorridor(s);
    at<I32>(s,0x170)=0;
    memset((U8*)s+0x180,0,40);
}

// @func 0x001c13c0
void sub_01c13c0(void* s,Character* p)
{
    auto* config=sub_01c1620(s,0xee73cc35);
    for (U16 i=0;i<9;++i) {
        at<Unk_Vec4>(s,0x1b0+i*32)=LookAroundMapIndexToDirectionLs(config,i);
        at<U16>(s,0x1c4+i*32)=i;
    }
    clearLookQuery((U8*)s+0x40);
    sub_01c1840(s);
    at<U16>(s,0x344)=0;
    at<U32>(s,0x348)=0;
    sub_01c4240(s);
    sub_01c4290(s);
    at<void*>(s,0x3c0)=p?at<void*>(p,0x78):nullptr;
    at<U32>(s,0x3c8)=p?at<U32>(p,0x8c):0;
}

// @func 0x001c1770
void sub_01c1770(void* s,I32 kind)
{
    sub_01c1840(s);
    at<U8>(s,0x344)=1;
    at<I32>(s,0x348)=kind;
}

// @func 0x001c1910
void sub_01c1910(void* s)
{
    sub_01c1840(s);
    at<U8>(s,0x344)=0;
    at<I32>(s,0x348)=0;
}

// @func 0x001c19f0
void sub_01c19f0(void* s,Character*) { at<U8>(s,0x345)=1; }

// @func 0x001c1a00
void sub_01c1a00(void* s,Character* p)
{
    at<U8>(s,0x345)=0;
    sub_01c1000((U8*)s+0x170,p);
}

// @func 0x001c3600
void sub_01c3600() {}

// @func 0x001c3610
void sub_01c3610() {}

struct Unk_Npc;
class Unk_EnvAnalyzer;
const Unk_EnvAnalyzer* sub_00c2c50(Unk_Npc*);
Unk_Vec4 sub_0219ab0(const Unk_Vec4&,const U16*);
bool sub_0748160(I32,const Unk_Vec4*,float);
struct alignas(16) LookCandidate {
    U32 handle; U32 pad[3]; Unk_Vec4 point; I32 stamp; float costs[7];
};
struct LookHistory { I32 mode; U16 index,pad; U32 handle; I32 begin,end; };
I32 sub_01c68a0(void*,Character*,LookCandidate*,I32);
I32 sub_01c50a0(void*,Character*);
void sub_01c45a0(void*,LookQuery*);
void sub_01c3730(void*,Character*,float);
void sub_01c1cb0(void*,Character*);
void UpdateCurrentLookAt(void*,Character*,LookParameters*,bool,float,float,float);


// @func 0x001c5c30
I32 sub_01c5c30(void* s,LookHistory* out,const I32* stamp,I32 limit,float duration)
{
    I32 n=0;
    for (;n<at<I32>(s,0x160);++n) {
        auto& item=at<LookHistory>(s,0xc0+20*n);
        if (item.begin<=*stamp-(I32)(duration*300)) break;
        out[n]=item;
        if (n+1>=limit) return n+1;
    }
    return n;
}

// @func 0x001c24d0
void sub_01c24d0(void* s,I32 mode,U16 index,U32 handle,const I32* begin,const I32* end)
{
    auto& count=at<I32>(s,0x160);
    count=count+1<9 ? count+1 : 8;   // min(count+1, 8): a count above 8 is clamped back (cmovl)
    auto* history=&at<LookHistory>(s,0xc0);
    for (I32 i=count-1;i>0;--i) history[i]=history[i-1];
    // Stored field by field; the pad at +6 is left as it was.
    history[0].mode=mode; history[0].index=index; history[0].handle=handle;
    history[0].begin=*begin; history[0].end=*end;
}


// @func 0x001c66b0
float sub_01c66b0(void*,LookParameters* config,bool traversal,bool fixed)
{
    if (fixed) return at<float>(config,0x10);
    return traversal?sub_0104ae0(at<float>(config,0x28),at<float>(config,0x2c)):
                     sub_0104ae0(at<float>(config,4),at<float>(config,8));
}


// @func 0x001c4f90
Unk_Vec4 GenerateLookAimResultFromPostIndex(void* s,I32 i,LookParameters* config)
{
    RECON_ASSERT((U32)i<9,"index >= 0 && index < LookAroundEntry::kLookAroundResolution",LOOK_FILE,"GenerateLookAimResultFromPostIndex",0x4b1);
    auto dir=at<Unk_Vec4>((U8*)s+(I64)i*32,0x1b0).m;
    if (config) dir=_mm_blend_ps(dir,_mm_set1_ps(sub_0104ae0(at<float>(config,0x48),at<float>(config,0x4c))),2);
    return unitP(dir,_mm_setzero_ps());
}

// Q14: `mode` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x1c6090 and 0x1c63c0 each hold the full body).
template<I32 mode>
static bool lookDirection(void* s,bool fixed,I32 index,LookQuery* result)
{
    at<bool>(result,0)=true;
    at<I32>(result,4)=mode;
    at<I32>(result,8)=1;
    auto* config=sub_01c1620(s,sub_01bfdd0(mode));
    at<float>(result,0xc)=sub_01c66b0(s,config,false,fixed);
    at<Unk_Vec4>(result,0x20)=_mm_setzero_ps();
    at<U16>(result,0x40)=index;
    at<Unk_Vec4>(result,0x30)=GenerateLookAimResultFromPostIndex(s,index,config);
    return true;
}

// @func 0x001c6090
bool sub_01c6090(void* s,Character*,bool fixed,I32 index,LookQuery* q) { return lookDirection<0>(s,fixed,index,q); }

// @func 0x001c63c0
bool sub_01c63c0(void* s,Character*,bool fixed,I32 index,LookQuery* q) { return lookDirection<3>(s,fixed,index,q); }


// @func 0x001c6230
bool sub_01c6230(void* s,Character* p,LookQuery* q)
{
    LookCandidate items[64];
    for (auto& item:items) {
        sub_0898520(&item.handle,nullptr);
        item.point=_mm_setzero_ps();
        item.stamp=kNeverLook;
        for (auto& cost:item.costs) cost=-1;
    }
    if (sub_01c68a0(s,p,items,64)<=0) return false;
    at<U8>(q,0)=1;
    at<I32>(q,4)=1;
    at<I32>(q,8)=2;
    auto* config=sub_01c1620(s,0xe4891e40);
    at<U32>(q,0x14)=items[0].handle;
    at<Unk_Vec4>(q,0x20)=items[0].point;
    auto* ap=(Unk_ActionPack*)sub_0898540(&at<U32>(q,0x14));
    at<float>(q,0xc)=sub_01c66b0(s,config,ap && ap->m_type==0xac710201,false);
    at<Unk_Vec4>(q,0x30)=_mm_setzero_ps();
    return true;
}
static Unk_Vec4 lookWorld(Character* p,Unk_Vec4 point)
{
    auto* space=at<BoundFrame>(p,0xd0).GetParentSpace();
    return space->m_pos.m+UnkQ_Rotate(space->m_rot.m,point.m);
}

// @func 0x001c6560
bool sub_01c6560(void* s,Character* p,LookQuery* q)
{
    Unk_Vec4 point;
    if (!sub_01bfc80(s,&point)) return false;
    at<U8>(q,0)=1;
    at<I32>(q,4)=2;
    at<I32>(q,8)=2;
    auto* config=sub_01c1620(s,0xc12eaae7);
    at<Unk_Vec4>(q,0x20)=lookWorld(p,point);
    sub_0898520(q->data+0x14,nullptr);
    at<float>(q,0xc)=sub_01c66b0(s,config,false,false);
    at<Unk_Vec4>(q,0x30)=_mm_setzero_ps();
    return true;
}


// @func 0x001c7970
bool sub_01c7970(float yaw)
{
    // Q14: Test the two signed yaw ranges separately to keep the early exit.
    return (yaw >= 55 && yaw <= 80) || (yaw >= -80 && yaw <= -55);
}

// @func 0x001c66e0
bool sub_01c66e0(void*,Character* p,const U16* pair,Unk_Vec4* result)
{
    if ((*pair&255)>31 || (*pair>>8)>31) return false;
    auto eye=eyeTransform(p);
    sub_00c2c50((Unk_Npc*)p);
    auto dir=sub_0219ab0(eye.m_pos,pair);
    auto local=UnkQ_InvRotate(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m,dir.m);
    if (!finiteLook(local)) return false;
    float yaw=0,pitch=0;
    InternalLookAtVecLsToAngle(local,&yaw,&pitch,-1);
    if (!sub_01c7970(yaw)) return false;
    *result=eyeTransform(p).m_pos.m+dir.m*_mm_set1_ps(5);
    return true;
}


// @func 0x001c30c0
bool GetLookCorridor(void* s,LookQuery* result)
{
    auto* p=(Character*)lookOwner(s);
    if (!p || lookTime()-at<I32>(s,0x34)<0x41a) return false;
    eyeTransform(p);
    auto* env=(void*)sub_00c2c50((Unk_Npc*)p);
    if (!env) return false;
    for (int i=0;i<at<signed char>(env,0x2e0);i++) {
        RECON_ASSERT(i>=0 && i<at<signed char>(env,0x2e0),"index >= 0 && index < m_openSpace.m_numLookCorridors",LOOK_FILE,"GetLookCorridor",0x117);
        auto* entry=(U8*)env+0x220+i*48;
        Unk_Vec4 point;
        if (!sub_01c66e0(s,p,(U16*)entry,&point)) continue;
        auto delta=at<Unk_Vec4>(s,0x3b0).m-point.m;
        if (dot(delta,delta)<=49) continue;
        at<U16>(result,0x50)=at<U16>(entry,0);
        memcpy(result->data+0x60,entry+0x10,32);
        return true;
    }
    return false;
}


// @func 0x001c32c0
bool sub_01c32c0(void* s)
{
    auto* p=(Character*)lookOwner(s);
    Unk_Vec4 point{};
    if (!sub_01bfc80(s,&point)) return false;
    auto& frame=at<BoundFrame>(p,0xd0);
    auto pos=frame.GetLocatorWs().m_pos;
    if (!sub_0748160(0,&pos,.5f)) return false;
    auto* settings=sub_01c1620(s,0xe4891e40);
    if (!settings) return false;
    auto world=lookWorld(p,point);
    auto* vision=at<void*>(p,0xf18);
    auto* config=at<void*>(p,0xf30);
    RECON_ASSERT(config,"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x304);
    config=at<void*>(p,0xf30);
    if (!vision || (at<U32>(config,0)&0x100) || !sub_01a43a0(vision)) return false;
    auto delta=world.m-frame.GetLocatorWs().m_pos.m;
    float distance=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
    float limit=at<float>(settings,0x6c);
    if (g_15198f8.sub_00727f0()<=1) limit=at<float>(settings,0x68);
    else if (g_15198f8.sub_00727f0()==3) limit=at<float>(settings,0x70);
    else if (g_15198f8.sub_00727f0()>=4) limit=at<float>(settings,0x74);
    return distance<limit;
}


// @func 0x001c2580
bool sub_01c2580(void* s,Character* p,I32 mode,bool force,LookQuery* q)
{
    if (mode==4) {
        at<U8>(q,0)=1;
        at<I32>(q,4)=4;
        at<I32>(q,8)=2;
        at<float>(q,0xc)=sub_01c66b0(s,sub_01c1620(s,0xd71fc5f0),false,false);
        bool valid=sub_01c66e0(s,p,&at<U16>(q,0x50),&at<Unk_Vec4>(q,0x20));
        RECON_ASSERT(valid,"valid",LOOK_FILE,"GenerateNextLookAimTarget",0x44e);
        at<U16>(q,0x40)=0xffff;
        at<Unk_Vec4>(q,0x30)=_mm_setzero_ps();
        return true;
    }
    if ((U32)mode>3) return false;
    clearLookQuery(q);
    if (mode==0) return sub_01c6090(s,p,false,4,q);
    if (mode==1 && sub_01c6230(s,p,q)) return true;
    if (mode==2 && sub_01c6560(s,p,q)) return true;
    bool fixed=force && mode==3;
    return sub_01c63c0(s,p,fixed,fixed?4:sub_01c50a0(s,p),q);
}


// @func 0x001c2d70
bool sub_01c2d70(void* s,Character* p,LookQuery* q) { return sub_01c2580(s,p,3,true,q); }

// @func 0x001c2d90
bool sub_01c2d90(void* s,Character* p,LookQuery* q) { return sub_01c2580(s,p,3,false,q); }
static bool lookNext(void* s,Character* p,LookQuery* q,U32 timer,I32 mode)
{
    if (GetLookCorridor(s,q)) return sub_01c2580(s,p,4,false,q);
    if (sub_01c32c0(s)) return sub_01c2580(s,p,2,false,q);
    return lookTime()>=at<I32>(s,timer) && sub_01c2580(s,p,mode,false,q);
}

// @func 0x001c2db0
bool sub_01c2db0(void* s,Character* p,LookQuery* q) { return lookNext(s,p,q,0x14,3); }

// @func 0x001c2e30
bool sub_01c2e30(void* s,Character* p,LookQuery* q)
{
    return !sub_01bfc80(s,nullptr) && lookTime()>=at<I32>(s,0x20) && sub_01c2d90(s,p,q);
}

// @func 0x001c2e90
bool sub_01c2e90(void* s,Character* p,LookQuery* q) { return lookNext(s,p,q,0x2c,1); }

// @func 0x001c2f10
bool sub_01c2f10(void* s,Character* p,LookQuery* q)
{
    if (sub_01c32c0(s)) return sub_01c2580(s,p,2,false,q);
    return lookTime()>=at<I32>(s,0x38) && sub_01c2d90(s,p,q);
}


// @func 0x001bf460
bool sub_01bf460(void* s,Character* p,LookQuery* q,bool force,bool debug)
{
    I32 mode=at<I32>(s,0x3c);
    if (force && mode!=0) return sub_01c2580(s,p,0,false,q);
    if (debug) return mode!=2 && sub_01c2580(s,p,2,false,q);
    switch (mode) {
    case -1:return sub_01c2d70(s,p,q);
    case 0:return !force && sub_01c2d90(s,p,q);
    case 1:return sub_01c2db0(s,p,q);
    case 2:return sub_01c2e30(s,p,q);
    case 3:return sub_01c2e90(s,p,q);
    case 4:return sub_01c2f10(s,p,q);
    default:return false;
    }
}

static inline void genericLook(void* s,LookQuery* q)
{
    auto* target=(U8*)s+0x170;
    switch (at<I32>(q,8)) {
    case 1: {
        // Q14: select the angle before forming the direction argument.
        const float angle = at<I32>(s,0x348) == 1 ? 0.0f : 10.0f;
        sub_01c0f60(target, at<Unk_Vec4>(q,0x30), angle);
        break;
    }
    case 2: SetDesiredLookAtPointWs(target,at<Unk_Vec4>(q,0x20)); break;
    default: RECON_ASSERT(false,"0",LOOK_FILE,"GenericSetResult",0x338);
    }
}

// @func 0x001c42a0
void sub_01c42a0(void* s,LookQuery* q) { genericLook(s,q); }

// @func 0x001c43a0
void sub_01c43a0(void* s,LookQuery* q) { genericLook(s,q); }

// @func 0x001c44a0
void sub_01c44a0(void* s,LookQuery* q) { genericLook(s,q); }

// @func 0x001c4e90
void sub_01c4e90(void* s,LookQuery* q) { genericLook(s,q); }

// @func 0x001c4d60
void sub_01c4d60(void* s,LookQuery* q)
{
    at<Unk_Vec4>(s,0x3b0)=at<Unk_Vec4>(q,0x20);
    at<U16>(s,0x380)=at<U16>(q,0x50);
    // Q14: copy one vector at a time, loading the second only after the first store.
    at<Unk_Vec4>(s,0x390) = at<Unk_Vec4>(q,0x60);
    at<Unk_Vec4>(s,0x3a0) = at<Unk_Vec4>(q,0x70);
    genericLook(s,q);
}

// @func 0x001c2370
void sub_01c2370(void* s,LookQuery* q)
{
    switch (at<I32>(q,4)) {
    case 0:sub_01c42a0(s,q);break;
    case 1:sub_01c43a0(s,q);break;
    case 2:sub_01c44a0(s,q);break;
    case 3:sub_01c45a0(s,q);break;
    case 4:sub_01c4d60(s,q);break;
    }
}


// @func 0x001bf6f0
void sub_01bf6f0(void* s,Character* p,LookQuery* q)
{
    auto& mode=at<I32>(s,0x3c);
    auto next=at<I32>(q,4);
    RECON_ASSERT((U32)next<5,"result.m_newMode > kModeNone && result.m_newMode < kModeCount",LOOK_FILE,"NotifyPointUpdated",0x227);
    I32 tick=now(p);
    if (mode!=-1) at<I32>(s,12*mode+4)=tick;
    if (next==-1) return;
    sub_01c6e70(s,0x3f3a275a);
    auto* timer=&at<I32>(s,12*next);
    timer[0]=tick;
    timer[2]=tick+(I32)(at<float>(q,0xc)*300);
    sub_01c2320(s,mode);
    RECON_ASSERT((U32)(next+1)<6,"iMode >= kModeNone && iMode < kModeCount",".\\game/ai/component/search-look-aim.h","SetCurrentMode",0x13f);
    mode=next;
    sub_01c2370(s,q);
    at<LookQuery>(s,0x40)=*q;
    at<I32>(s,0x50)=tick;
    eyeTransform(p);
    sub_01c1000((U8*)s+0x170,p);
    sub_01c24d0(s,next,at<U16>(q,0x40),at<U32>(q,0x14),timer,timer+2);
}

static float lookStep(void* step,LookParameters* config,bool weight)
{
    if (!at<U8>(step,0)) return at<float>(config,weight?0x5c:0x3c);
    I32 count=at<signed char>(step,2),i=at<signed char>(step,3);
    if (i>=0 && i<count && (count==2 || count==3))
        return at<float>(at<void*>(config,count==2?0x18:0x20),4*((weight?2:1)*count+i));
    return at<float>(config,weight?0x64:0x60);
}

// @func 0x001c2280
float sub_01c2280(void* step,LookParameters* config) { return lookStep(step,config,false); }

// @func 0x001c79b0
float sub_01c79b0(void* step,LookParameters* config) { return lookStep(step,config,true); }


// @func 0x001c3620
void sub_01c3620(void* s,Character* p)
{
    Unk_Vec4 point;
    if (sub_01bfc80(s,&point)) SetDesiredLookAtPointWs((U8*)s+0x170,lookWorld(p,point));
}

// @func 0x001c4180
void sub_01c4180(void* s,Character* p)
{
    if (sub_00c2c50((Unk_Npc*)p)) {
        Unk_Vec4 point=_mm_setzero_ps();   // cleared before the call [V 0x1c41a2]
        if (sub_01c66e0(s,p,&at<U16>(s,0x380),&point))
            SetDesiredLookAtPointWs((U8*)s+0x170,point);
    }
}

// @func 0x001c2100
void sub_01c2100(void* s,I32 mode,Character* p,float dt)
{
    if (mode==2) sub_01c3620(s,p);
    if (mode==3) sub_01c3730(s,p,dt);
    if (mode==4) sub_01c4180(s,p);
}

// @func 0x001c1b00
void sub_01c1b00(void* s,Character* p)
{
    if (!at<U8>(s,0x344)) return;
    float dt=GetProcessDeltaTime();
    sub_01c1cb0(s,p);
    sub_01c2100(s,at<I32>(s,0x3c),p,dt);
    auto* config=sub_01c1620(s,sub_01bfdd0(at<I32>(s,0x3c)));
    if (!config) return;
    bool active=at<U8>(s,0x2d0);
    float rate=active?sub_01c2280((U8*)s+0x2d0,config):-1;
    UpdateCurrentLookAt((U8*)s+0x170,p,config,active,dt,rate,at<I32>(s,0x348)==1?0:20);
}


// @func 0x001bfea0
void UpdateCurrentLookAt(void* target,Character* p,LookParameters* config,bool active,float dt,float rate,float angle)
{
    auto& frame=at<BoundFrame>(p,0xd0);
    auto& current=at<Unk_Vec4>(target,0x10);
    auto& yaw=at<float>(target,0x30);
    auto& pitch=at<float>(target,0x34);
    if (at<I32>(target,0)==2) {
        auto body=frame.GetLocatorWs();
        auto desired=at<Unk_Vec4>(target,0x20).m-eyeTransform(p).m_pos.m;
        sub_01c0a80(desired,&body,&yaw,&pitch,angle);
        RECON_ASSERT(__builtin_isfinite(yaw),"IsFinite(m_desiredLookAtHoriAngleDegLs)",LOOK_FILE,"UpdateCurrentLookAt",0x103);
        RECON_ASSERT(__builtin_isfinite(pitch),"IsFinite(m_desiredLookAtVertAngleDegLs)",LOOK_FILE,"UpdateCurrentLookAt",0x104);
    }
    if (lookLength(current.m)<.01f) current=axisZ(frame.GetLocatorWs().m_rot.m);
    if (at<U8>(config,0x38)) {
        auto body=frame.GetLocatorWs();
        auto desired=sub_01c09e0(target,&body).m;
        float t=dt*(active?rate:at<float>(config,0x3c));
        float a=acosf(__builtin_fmaxf(-1,__builtin_fminf(1,dot(current.m,desired))));
        float divisor=sinf(a);
        if (divisor<1.e-6f)
            current=unit(current.m*_mm_set1_ps(1-t)+desired*_mm_set1_ps(t),desired);
        else current=(current.m*_mm_set1_ps(sinf((1-t)*a))+desired*_mm_set1_ps(sinf(t*a)))/_mm_set1_ps(divisor);
        RECON_ASSERT(finiteLook(current.m),"IsFinite(m_currentLookAtWs)",LOOK_FILE,"UpdateCurrentLookAt",0x114);
    } else if (at<U8>(config,0x40)) {
        auto body=frame.GetLocatorWs();
        float delta=dt*at<float>(config,0x44),a=0,b=0;
        sub_01c0a80(current,&body,&a,&b,-1);
        a=AngularMoveTo(a,yaw,delta);
        b=AngularMoveTo(b,pitch,delta);
        RECON_ASSERT(__builtin_isfinite(a),"IsFinite(newHoriDegLs)",LOOK_FILE,"UpdateCurrentLookAt",0x11e);
        a=__builtin_fmaxf(at<float>(config,0x30),__builtin_fminf(a,at<float>(config,0x34)));
        RECON_ASSERT(__builtin_isfinite(a),"IsFinite(newHoriDegLs)",LOOK_FILE,"UpdateCurrentLookAt",0x121);
        RECON_ASSERT(__builtin_isfinite(b),"IsFinite(newVertDegLs)",LOOK_FILE,"UpdateCurrentLookAt",0x122);
        current=UnkQ_Rotate(body.m_rot.m,InternalLookAtAngleToVecLs(a,b).m);
        RECON_ASSERT(finiteLook(current.m),"IsFinite(m_currentLookAtWs)",LOOK_FILE,"UpdateCurrentLookAt",0x125);
    }
}

// Eye forward (Z axis of the eye rotation); axis extraction uses packed products rather than a
// vector rotation.
static __m128 defaultLook(Character* p) { return lookAxisZ(eyeTransform(p).m_rot.m); }
static bool hasLook(void* s) { return at<U8>(s,0x344) && at<U8>(s,0x40); }

// @func 0x001c7530
Unk_Vec4 sub_01c7530(void* s,Character* p)
{
    __m128 dir;
    if (hasLook(s)) {
        auto body=at<BoundFrame>(p,0xd0).GetLocatorWs();
        dir=sub_01c09e0((U8*)s+0x170,&body).m;
    } else dir=defaultLook(p);
    return unitP(dir,_mm_setzero_ps());
}

// @func 0x001c76d0
Unk_Vec4 sub_01c76d0(void* s,Character* p)
{
    auto dir=hasLook(s)?at<Unk_Vec4>(s,0x180).m:defaultLook(p);
    return unitP(dir,_mm_setzero_ps());
}

// @func 0x001c77e0
Unk_Vec4 sub_01c77e0(void* s,Character* p)
{
    auto v=sub_01c76d0(s,p);
    return UnkQ_InvRotate(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m,v.m);
}

// @func 0x001c5cb0
Unk_Vec4 sub_01c5cb0(void* s,Character* p)
{
    auto local=sub_01c77e0(s,p).m;
    return unit(_mm_blend_ps(local,_mm_setzero_ps(),2),_mm_setzero_ps());
}


// @func 0x001c5eb0
float sub_01c5eb0(const Unk_Vec4& a,const Unk_Vec4& b)
{
    auto zero=_mm_setzero_ps();
    auto first=_mm_blend_ps(unitP(a.m,zero),zero,8);
    auto second=_mm_blend_ps(unitP(b.m,zero),zero,8);
    auto q=sub_0cd1ad0(first,second);
    float len=UnkV_SafeSqrt(UnkV_Dot3P(q.m,q.m))[0];
    return fabsf(2*atan2f(len,q.m[3]));
}

// @func 0x001c6030
float sub_01c6030(void* s) { return at<float>(sub_01c1620(s,0xee73cc35),0x58)*.017453293f; }

// @func 0x001c1cb0
void sub_01c1cb0(void* s,Character* p)
{
    if (!at<U8>(s,0x344)) return;
    auto dir=sub_01c5cb0(s,p);
    float dt=GetProcessDeltaTime();
    for (U32 i=0;i<9;++i) {
        auto& age=at<float>(s,0x1c0+i*32);
        float angle=sub_01c5eb0(dir,at<Unk_Vec4>(s,0x1b0+i*32));
        age=angle>fabsf(sub_01c6030(s))?age+dt:0;
    }
}

bool lookIsClear(const Unk_EnvAnalyzer*,const Unk_Vec4&,float) __asm__("_ZNK15Unk_EnvAnalyzer11sub_02196b0ERK8Unk_Vec4f");
float lookDistance(const Unk_EnvAnalyzer*,const Unk_Vec4&) __asm__("_ZNK15Unk_EnvAnalyzer11sub_02196e0ERK8Unk_Vec4");

// @func 0x001c73a0
I32 FindSafestDirectionToLook(void* s,Character* p)
{
    auto* env=sub_00c2c50((Unk_Npc*)p);
    auto rot=at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m;
    float best=-1;
    I32 index=-1;
    for (I32 i=0;i<9;++i) {
        auto dir=unit(at<Unk_Vec4>(s,0x1b0+i*32).m,_mm_setzero_ps());
        float length=lookDistance(env,UnkQ_Rotate(rot,dir));
        if (length>best) { best=length; index=i; }
    }
    RECON_ASSERT(index>=0,"index >= 0",LOOK_FILE,"FindSafestDirectionToLook",0x59e);
    return index;
}

// @func 0x001c6e60
Unk_Vec4 sub_01c6e60(void*,Character*,LookCandidate* item) { return item->point; }

// @func 0x001c7370
I32 sub_01c7370(const LookCandidate* a,const LookCandidate* b)
{
    return a->costs[6]<b->costs[6]?-1:(I32)(a->costs[6]>b->costs[6]);
}

#include "unk/msg.h"


// @func 0x001c3730
void sub_01c3730(void* s,Character* p,float dt)
{
    auto* env=sub_00c2c50((Unk_Npc*)p);
    auto* config=sub_01c1620(s,0xee73cc35);
    float pitch=at<I32>(s,0x348)==1?0:10;
    auto& elapsed=at<float>(s,0x330);
    auto* target=(U8*)s+0x170;
    if (at<U32>(target,0)!=1) return;
    auto choose=[&](I32 index) {
        auto dir=GenerateLookAimResultFromPostIndex(s,index,config);
        sub_01c0f60(target,dir,pitch);
        elapsed=0;
    };
    bool active=at<U8>(s,0x2d0);
    auto& i=at<signed char>(s,0x2d3);
    auto turns=at<signed char>(s,0x2d2);
    Unk_Vec4 dir=at<Unk_Vec4>(s,0x180);
    if (active) {
        RECON_ASSERT(turns<=4,"m_quickLookScanInfo.m_numTurns <= QuickLookScan::kMaxNumTurns",LOOK_FILE,"UpdateLookOpenSpace",0x5af);
        if (i<0 || i>=turns) return;
        auto local=GenerateLookAimResultFromPostIndex(s,at<signed char>(s,0x2d4+i),nullptr);
        dir=UnkQ_Rotate(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m,local.m);
    }
    if (env && !lookIsClear(env,dir,2.5f)) elapsed+=dt;
    if (elapsed>.2f) choose(FindSafestDirectionToLook(s,p));
    if (active && lookTime()>=at<I32>(s,0x320+4*i)) {
        ++i;
        elapsed=0;
        if (i<turns) choose(at<signed char>(s,0x2d4+i));
    }
}


// @func 0x001c45a0
void sub_01c45a0(void* s,LookQuery* result)
{
    genericLook(s,result);
    if (at<U32>(result,8)!=1) { sub_01c4240(s); return; }
    I32 nowTick=lookTime();
    I32 index=at<I16>(result,0x40);
    auto* p=index==4?nullptr:(Character*)lookOwner(s);
    if (!p) { sub_01c4240(s); return; }
    at<float>(s,0x330)=0;
    auto* env=sub_00c2c50((Unk_Npc*)p);
    auto* config=sub_01c1620(s,0xee73cc35);
    bool edge=index==0 || index==8;
    auto& turns=at<signed char>(s,0x2d2);
    at<U8>(s,0x2d0)=1;
    at<U8>(s,0x2d1)|=1;
    turns=edge?2:3;
    at<U8>(s,0x2d3)=0;
    at<U8>(s,0x2d4)=index;
    auto schedule=[&](float duration) {
        auto* fractions=at<float*>(config,turns==2?0x18:0x20);
        for (I32 i=0;i<turns;++i) at<I32>(s,0x320+4*i)=nowTick+(I32)(duration*fractions[i]*300);
    };
    schedule(at<float>(result,0xc));
    if (!edge) at<U8>(s,0x2d5)=index<5?0:8;
    I32 opposite=index<5?6:2;
    auto dir=GenerateLookAimResultFromPostIndex(s,opposite,config);
    auto world=UnkQ_Rotate(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m,dir.m);
    if (env && !lookIsClear(env,world,5)) {
        if (edge) {
            at<U8>(s,0x2d0)=0;
            at<I32>(s,0x2c)=nowTick+(I32)(at<float>(config,0xc)*300);
        } else {
            turns=2;
            schedule(at<float>(config,0xc));
        }
        return;
    }
    auto& last=at<U8>(s,0x2d4+turns-1);
    last=opposite+(sub_0c6f800()%3)-1;
    if (edge) {
        RECON_ASSERT(last<9,"m_quickLookScanInfo.GetEntryIndex(1) >= 0 && m_quickLookScanInfo.GetEntryIndex(1) < LookAroundEntry::kLookAroundResolution",LOOK_FILE,"ModeLookOpenSpaceStart",0x38a);
    } else {
        RECON_ASSERT(last<9,"m_quickLookScanInfo.GetEntryIndex(2) >= 0 && m_quickLookScanInfo.GetEntryIndex(2) < LookAroundEntry::kLookAroundResolution",LOOK_FILE,"ModeLookOpenSpaceStart",0x3ad);
    }
}

// Both rankings use the same iterative median-of-three sort with insertion sort
// for intervals shorter than eight entries. The explicit stack holds index pairs.
template<class Item,class Compare>
static void sortLook(Item* data,I32 count,Compare compare,I32* stack,I32 size)
{
    I32 lo=0,hi=count-1,depth=0;
    auto swapItem=[](Item& a,Item& b){ Item tmp=a; a=b; b=tmp; };
    for (;;) {
        if (hi-lo<7) {
            for (I32 i=lo+1;i<=hi;i++) {
                Item item=data[i];
                I32 j=i;
                while (j>lo && compare(&data[j-1],&item)>0) { data[j]=data[j-1]; --j; }
                data[j]=item;
            }
            if (!depth) break;
            hi=stack[depth--];
            lo=stack[depth--];
        } else {
            swapItem(data[(lo+hi)/2],data[lo+1]);
            if (compare(&data[lo],&data[hi])>0) swapItem(data[lo],data[hi]);
            if (compare(&data[lo+1],&data[hi])>0) swapItem(data[lo+1],data[hi]);
            if (compare(&data[lo],&data[lo+1])>0) swapItem(data[lo],data[lo+1]);
            Item pivot=data[lo+1];
            I32 i=lo+1,j=hi;
            for (;;) {
                do { ++i; } while (i<hi && compare(&data[i],&pivot)<0);
                do { --j; } while (j>lo && compare(&data[j],&pivot)>0);
                if (i>=j) break;
                swapItem(data[i],data[j]);
            }
            data[lo+1]=data[j];
            data[j]=pivot;
            depth+=2;
            RECON_ASSERT(depth<=size,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
            if (hi-i+1>=j-lo) {
                stack[depth-1]=i; stack[depth]=hi; hi=j-1;
            } else {
                stack[depth-1]=lo; stack[depth]=j-1; lo=i;
            }
        }
    }
}


// @func 0x001c50a0
I32 sub_01c50a0(void* s,Character* p)
{
    struct alignas(16) Direction { Unk_Vec4 dir; float age; U16 index; U8 padding[10]; };
    Direction map[9];
    memcpy(map,(U8*)s+0x1b0,sizeof(map));
    auto rot=at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot;
    auto* env=sub_00c2c50((Unk_Npc*)p);
    if (env) for (auto& item:map) {
        if (!lookIsClear(env,UnkQ_Rotate(rot.m,item.dir.m),6)) item.age-=10000;
    }
    LookHistory recent[16];
    I32 stamp=lookTime();
    I32 n=sub_01c5c30(s,recent,&stamp,16,10);
    for (I32 i=0;i<n;++i) {
        if (recent[i].mode!=3) continue;
        U16 index=recent[i].index;
        RECON_ASSERT(index<9,"h.m_lastLookEntryIndex >= 0 && h.m_lastLookEntryIndex < LookAroundEntry::kLookAroundResolution",LOOK_FILE,"GetLookAroundIndexLongestIgnoredRandom",0x3d5);
        map[index].age=__builtin_fmaxf(map[index].age-10,0);
    }
    {
        ScopedTempAllocator temp("",0,"");
        auto* stack=new I32[sizeof(map)/4];
        sortLook(map,9,[](Direction* a,Direction* b){ return a->age>b->age?-1:a->age<b->age?1:0; },stack,sizeof(map));
    }
    return map[sub_0c6f800()%3].index;
}

using LookCompare=I32(*)(const LookCandidate*,const LookCandidate*);

// @func 0x001c7b30
void sub_01c7b30(LookCandidate* data,I32 count,LookCompare compare,I32* stack,I32 size)
{
    sortLook(data,count,compare,stack,size);
}


// @func 0x001c6e80
bool CalculateLookSurroundingCost(void* s,void* config,Character* p,Unk_ActionPack* pack,float* costs)
{
    RECON_ASSERT(config,"pCostDef",LOOK_FILE,"CalculateLookSurroundingCost",0x52e);
    if (!pack) return false;
    auto& frame=at<BoundFrame>(p,0xd0);
    auto pos=frame.GetLocatorWs().m_pos;
    auto delta=at<BoundFrame>(pack,0x20).GetLocatorWs().m_pos.m-pos.m;
    auto dir=unit(delta,_mm_setzero_ps());
    float length=lookLength(delta);
    auto* env=sub_00c2c50((Unk_Npc*)p);
    if (env && !lookIsClear(env,dir,length)) return false;
    float facing=dot(axisZ(frame.GetLocatorWs().m_rot.m),dir);
    if (at<U8>(config,0x20) && facing<0) return false;
    float angleCost=powf(clampLook(1-facing),at<float>(config,0x1c));
    LookHistory recent[32];
    I32 stamp=lookTime(),n=sub_01c5c30(s,recent,&stamp,32,20);
    float penalty=0;
    for (I32 i=0;i<n;++i) {
        if (recent[i].mode==1 && sub_0898540(&recent[i].handle)==pack) {
            if (at<U8>(config,0x28)) return false;
            penalty=at<float>(config,0x24);
            break;
        }
    }
    costs[0]=fabsf(at<float>(config,4)-length);
    costs[1]=length<at<float>(config,8)?at<float>(config,0xc)-length:0;
    costs[2]=pack->m_type==0xac710201?at<float>(config,0x10):0;
    costs[3]=pack->m_type==0xac710200?at<float>(config,0x14):0;
    costs[4]=angleCost*at<float>(config,0x18);
    costs[5]=penalty;
    costs[6]=costs[0]+costs[1]+costs[2]+costs[3]+costs[4]+costs[5];
    return true;
}

extern U64 g_1512b88;

// @func 0x001c68a0
I32 sub_01c68a0(void* s,Character* p,LookCandidate* out,I32 limit)
{
    auto point=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
    auto* planner=at<Unk_SearchPathPlanner*>(at<void*>(p,0xf40),0x120);
    auto valid=[](Unk_PathWaypoints* path) {
        RECON_ASSERT((U32)path->m_count<=64,"m_count >= 0 && m_count <= kMaxCount","../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
        return path->m_count>=2 && path->m_count<=64;
    };
    if (planner && sub_0220ad0(planner) && valid(GetBestSearchPostWaypointPath(planner))) {
        auto* state=at<void*>(p,0x600);
        auto* current=at<void*>(state,0x10);
        auto* path=&at<Unk_PathWaypoints>(state,0x440);
        if ((!current || at<U64>(current,0x10)!=g_1512b88) && valid(path)) point=path->sub_0897b70(7);
    }
    auto* nav=sub_08693c0((Unk_NavCharacter*)p);
    auto* config=(void*)sub_01c6e70(s,0x48d93655);
    auto* params=sub_01c1620(s,0xe4891e40);
    LookCandidate items[32];
    for (auto& item:items) {
        sub_0898520(&item.handle,nullptr);
        item.point=_mm_setzero_ps();
        item.stamp=kNeverLook;
        for (auto& value:item.costs) value=-1;
    }
    Unk_ActionPack* packs[8];
    I32 count=nav->sub_089f3a0(point,3,packs,8,8);
    for (I32 i=0;i<count;) {
        auto& item=items[i];
        sub_0898520(&item.handle,packs[i]);
        item.point=sub_01bfe10(item.handle,params);
        if (CalculateLookSurroundingCost(s,config,p,packs[i],item.costs)) ++i;
        else {
            --count;
            for (I32 j=i;j<count;++j) packs[j]=packs[j+1];
        }
    }
    if (count>=2) {
        ScopedTempAllocator temp("",0,"");
        I32 size=count*sizeof(LookCandidate);
        sub_01c7b30(items,count,sub_01c7370,new I32[size/4],size);
    }
    I32 written=0;
    for (;written<count && written<=limit;++written) out[written]=items[written];
    return written;
}
