// t1ps4/src/game/character-util.cpp (TU 30, 0x36790..0x38265, 10 functions; 10 here).
// Reconstruction by o55-gply-3.  Path from the assert __FILE__ string in CountCustomAttachPoints.
//
// Character helpers: custom attach points from a spec array (joint name + offset locator given
// as position and Euler angles in degrees), a melee / camera test (sub_0037b70) and small leaf
// functions.
//
// Names with evidence: CountCustomAttachPoints, AddCustomAttachPoints (__FUNCTION__ of their
// asserts, expressions 'pObj' and 'pSpecArray').
//
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"         // Process, Unk_BoxedValue, sub_0a71ca0
#include "unk/bound-frame.h"     // Locator
#include "unk/ndlib-util.h"      // sub_0becb40, sub_0becf20
#include "unk/game-object.h"     // Character, sub_07be6b0, Unk_CustomAttachSpecArray, sub_0927c10
#include "unk/gamelib-script.h"  // sub_07e00e0, sub_07e05f0
#include "unk/anim-layer.h"      // Unk_AttachPointSpec, Unk_AttachSystem, sub_0a05200
#include "unk/mat33.h"           // sub_0c73ab0
#include "unk/camera.h"          // sub_028c6b0
#include "unk/game-ai.h"         // GetPlayer
#include "unk/game-player.h"     // sub_05d51c0, sub_05d51e0

#define CHARACTER_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/character-util.cpp"

// @func 0x00036790
// No callers or table references found; role UNRESOLVED.
void sub_0036790(U8* p)
{
    *p = 0;
}

// @func 0x00037240
// Releases a cast job (referenced from 0x367a0 and from the table slot 0x14e8698).
void sub_0037240(Unk_CastJob* job)
{
    sub_0927c10(job);
}

// @func 0x00037890
// Empty; its 27 callers pass arguments (debug output compiled out [I]).
void sub_0037890(...)
{
}

static const StringId32 kNoJoint = 0xa7cd2ff2;   // UNRESOLVED name of the id

// @func 0x000378a0
// Number of specs whose joint exists on pObj (or that have no joint).
U32 CountCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray)
{
    RECON_ASSERT(pObj, "pObj", CHARACTER_UTIL_FILE, "CountCustomAttachPoints", 0x1f1);
    RECON_ASSERT(pSpecArray, "pSpecArray", CHARACTER_UTIL_FILE, "CountCustomAttachPoints", 0x1f2);
    U32 count = 0;
    for (U32 i = 0; i < pSpecArray->m_count; i++) {
        const StringId32 jointId = pSpecArray->m_pSpecs[i].m_jointId;
        I32 jointIndex = -1;
        if (jointId != kNoJoint)
            jointIndex = sub_07e00e0(pObj, jointId);
        count += (jointId == kNoJoint || jointIndex != -1);
    }
    return count;
}

// @func 0x000379a0
// Adds one attach point per spec to pObj's attach system; specs naming a missing joint are
// skipped.  The position and angle vectors carry the y value in lane 3, as built in the image.
void AddCustomAttachPoints(Process* pObj, const Unk_CustomAttachSpecArray* pSpecArray)
{
    RECON_ASSERT(pObj, "pObj", CHARACTER_UTIL_FILE, "AddCustomAttachPoints", 0x206);
    RECON_ASSERT(pSpecArray, "pSpecArray", CHARACTER_UTIL_FILE, "AddCustomAttachPoints", 0x207);
    Unk_AttachSystem* pSys = (Unk_AttachSystem*)sub_07e05f0(pObj);
    for (U32 i = 0; i < pSpecArray->m_count; i++) {
        const Unk_CustomAttachSpec& spec = pSpecArray->m_pSpecs[i];
        I32 jointIndex = -1;
        if (spec.m_jointId != kNoJoint) {
            jointIndex = sub_07e00e0(pObj, spec.m_jointId);
            if (jointIndex == -1)
                continue;
        }
        const __m128 pos = _mm_setr_ps(spec.m_pos[0], spec.m_pos[1], spec.m_pos[2], spec.m_pos[1]);
        const float kDegToRad = 0.017453292f;   // 0x108d854
        const float ay = kDegToRad * spec.m_angles[1];
        const Unk_Vec4 angles(_mm_setr_ps(kDegToRad * spec.m_angles[0], ay, kDegToRad * spec.m_angles[2], ay));
        const Unk_Vec4 rot = sub_0c73ab0(angles, 0);
        const Locator loc(pos, rot.m);
        Unk_AttachPointSpec point(spec.m_id, jointIndex, loc);
        sub_0a05200(pSys, &point);
    }
}

// @func 0x00037b70
// False when the process sub_028c6b0(0) answers message 0xf29e6405 (parameter: pObj, boxed
// type 9) with a false value, or when pObj is a Character whose slot-0x7f8 object (melee action
// [I]) has the player as either of its two participants; true otherwise.  Callers 0x37ca0,
// 0xf3f50.
bool sub_0037b70(Process* pObj)
{
    Process* pTarget = sub_028c6b0(0);
    if (pTarget) {
        Unk_ProcessHandleRec* targetRec = pTarget->m_pHandle;
        U32 targetId = pTarget->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 9;
        sub_0becb40((void**)&p0.m_value, pObj);
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xf29e6405, targetRec, targetId, &p0, &p1, &p2, &p3);
        if (ret.m_type != 0 && !sub_0becf20(Unk_AsBoxed(&ret), false))
            return false;
    }
    Character* pChar = (Character*)sub_07be6b0(pObj);
    if (pChar) {
        void* pAction = (void*)pChar->vf_7f8();
        if (pAction) {
            if (sub_05d51c0(pAction) == GetPlayer(0))
                return false;
            if (sub_05d51e0(pAction) == GetPlayer(0))
                return false;
        }
    }
    return true;
}


#include "unk/game-net.h"
#include "unk/ndphys.h"
#include "unk/render.h"
#include "unk/sfx-process.h"
#include <math.h>

// TU 30 remaining character helpers. Polymorphic effect records inferred from slot access.
template<class T> static T& at30(const void* p,U32 off){return *(T*)((U8*)p+off);}
extern struct Unk_156a488_target* g_156a488;
extern struct Unk_1524a70 g_1524a70;
BoundFrame sub_0059630(const Unk_Vec4&,float);
void SpawnSingleBloodMaskEffect(NdGameObject*,U32,const BoundFrame*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
bool sub_08cfe20(const void*);

// @func 0x00037250
void sub_0037250(Character* obj,Unk_NetAttack* attack,bool phase,bool)
{
    if (!at30<U32>(g_156a488,0x33e0)) return;
    auto count=[&](){return ((U32(*)(void*))(*(void***)attack)[3])(attack);};
    I32 n=count();
    if (!obj||n<=0||!sub_08cfe20(g_16970f0)) return;
    bool all=at30<U8>(at30<void*>(&g_1524a70,16),0x32);
    for (U32 j=0;j<count();j++) {
        auto* entry=((void*(*)(void*,U32))(*(void***)attack)[4])(attack,j);
        if (at30<U8>(entry,0x25)!=phase||(!all&&at30<U8>(entry,0x26))) continue;
        U32 id=at30<U32>(entry,0);
        if (at30<U8>(entry,0x24)) {
            auto f=sub_0059630(at30<Unk_Vec4>(entry,16),at30<float>(entry,32));
            SpawnSingleBloodMaskEffect(obj,id,&f);
        } else {
            auto pos=at30<Unk_Vec4>(attack,0xc0);
            Unk_Vec4 up=_mm_setr_ps(0,1,0,0);
            auto rot=sub_0c6e230(at30<Unk_Vec4>(attack,0xd0),up,true);
            BoundFrame f(pos,rot,Unk_Binding());
            sub_08cffe0(g_16970f0,&f,id,nullptr,0,CHARACTER_UTIL_FILE,308);
        }
    }
    if (attack->m_sourceWeaponId!=0x8229e42a&&attack->m_sourceWeaponId!=0x6c1ec28e&&at30<U32>(attack,0xb4)) {
        alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
        sub_0703250(info,0x82c3f6e1,at30<Unk_Vec4>(attack,0xc0),0);
        sub_0a80bb0((Unk_SfxSpawnInfo*)info,nullptr);
    }
}
void sub_07bef60(Character*,U8*,U32);

// @func 0x000375a0
void sub_00375a0(Character* obj)
{
    const U32 ids[][6]={
        {0x624a6ae4,0xe97a5677},{0x12249e7c,0xb5afab6e},
        {0x794d7025},{0x12249e7c},
        {0x1012644e,0x313c47a9,0xeeffd48f},{0x20ba5985,0x16192022,0xa26ac005}
    };
    U32 type=obj->vf_260();
    Unk_EffInfo entries[6];
    for (int j=0;j<6;j++) {
        auto* p=&entries[j];
        at30<U32>(p,4)=0x68a84033;
        at30<Unk_ProcessHandleRec*>(p,32)=obj->m_pHandle;
        at30<U32>(p,40)=obj->field_8c;
        at30<U8>(p,0x58)=at30<U8>(p,0x59)=1;
        at30<Character*>(p,0x170)=obj;
        at30<Unk_Vec4>(p,0x40)=_mm_setr_ps(__FLT_MAX__,__FLT_MAX__,0,1);
        at30<U32>(p,0xd8)=at30<U8>(p,0x5c)=0;
        int pair;
        switch (type) {
        case 0xb11a3e6c:pair=2;break;
        case 0xecba2f55:pair=4;break;
        case 0xbc9685f9:case 0xf1307a1d:case 0x30811233:case 0xfe3e7d83:pair=0;break;
        default:continue;
        }
        at30<U32>(p,8)=ids[pair][j];
        at30<U32>(p,0x68)=ids[pair+1][j];
    }
    sub_07bef60(obj,(U8*)entries,6);
}
extern U8 g_15761d0[];
void* sub_07e3df0(NdGameObject*);
Character* sub_0095be0(Process*);
bool sub_0870fc0(Process*);
void* sub_05d5290(Process*,Character*);
bool sub_0ad0340(const IDrawControl*);
void* sub_0aa82a0(U32);

// @func 0x00037ca0
bool sub_0037ca0(Character* p,void* context,U32 recent,U32 force)
{
    if (!p||!context||!sub_07e3df0(p)) return false;
    auto* npc=sub_0095be0(p);
    if (!force) {
        if (npc&&!recent&&sub_0870fc0(npc)) return false;
        auto h=p->vf_800();
        if (h.m_pRec&&h.m_id&&at30<void*>(h.m_pRec,8)&&at30<U32>(at30<void*>(h.m_pRec,8),0x8c)==h.m_id) {
            Unk_ScopedProcessWriteLock lock("",0,"");
            auto* mgr=(Process*)p->vf_7f8();
            auto* active=sub_05d5290(mgr,sub_05d51e0((void*)p->vf_7f8()));
            if (active&&((bool(*)(void*))(*(void***)active)[13])(active)) return false;
        }
    }
    float extra=sub_0ad0340((IDrawControl*)sub_07e0050(p))?.1f:0;
    float scale=force?.55f:1;
    auto* camera=(Unk_RenderCamera*)sub_0aa82a0(0);
    bool debug=g_15761d0[0x62];
    Unk_Vec4 normal=at30<Unk_Vec4>(camera,0x220);
    Unk_Vec4 origin=at30<Unk_Vec4>(camera,0x230).m+normal.m*_mm_set1_ps(at30<float>(camera,0x248));
    auto dot=[](__m128 x,__m128 y){auto v=x*y;return v[0]+v[1]+v[2]+v[3];};
    auto delta=origin.m-at30<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
    if (!debug&&dot(delta,delta)>9) return false;
    Unk_Vec4 corners[8],zero=_mm_setzero_ps();
    sub_0aaa4a0(camera,(Unk_Vec4f*)corners,(Unk_Vec4f*)&zero,0,0);
    auto edge=origin.m-corners[0].m;
    float extent=sqrtf(dot(edge,edge));
    bool intersect=false;
    auto* group=at30<void*>(p,0x210);
    for (U32 i=0;i<at30<U32>(group,16);i++) {
        auto* shape=at30<U8*>(group,0x48)+i*0x120;
        if ((at30<U32>(shape,0xac)&0xe000)!=0x4000) continue;
        auto* spec=at30<float*>(shape,0xe8);
        if (!spec) continue;
        float half=.5f*spec[9];
        auto axis=UnkQ_Rotate(at30<Unk_Vec4>(shape,16).m,_mm_setr_ps(0,half,0,half))*_mm_set1_ps(scale);
        float radius=((spec[8]>0?spec[8]:__builtin_fmaxf(spec[10],spec[11]))+extra)*scale;
        Unk_Vec4 a=at30<Unk_Vec4>(shape,0).m-axis,b=at30<Unk_Vec4>(shape,0).m+axis,point;
        sub_0924c90(origin,normal,a,b,&point,nullptr);
        float offset=dot(normal.m,origin.m-point.m);
        if (fabsf(offset)>radius) continue;
        auto radial=point.m+normal.m*_mm_set1_ps(offset)-origin.m;
        float length=sqrtf(dot(radial,radial));
        if (length>extent) radial*=_mm_set1_ps(extent/length);
        auto diff=point.m-(origin.m+radial);
        if (dot(diff,diff)<radius*radius) {
            intersect=true;
            if (!debug) break;
        }
    }
    return intersect&&(force||sub_0037b70(p));
}

Character* sub_046ef40(Process*);
void* LookupPointerOrDefault(U32,void*);
uint64_t sub_0bc4820(const struct Unk_DcMap*,U32);
void* sub_06bf0a0(U32);
Clock* sub_0a74fc0();
extern struct Unk_SsManager g_1642b90;
SsProcess* sub_07762f0(Unk_SsManager*,U32,void*,void*,bool,U32,void*);
bool sub_0766220(SsInstance*,U32,I32);
void sub_0a6dec0(RigidBodyHandle*,const RigidBody*);
void rayInit30(void*) asm("_ZN13Unk_958RayJobC1Ev");
void sub_0929fd0(Unk_CastJob*,const Unk_CastProbe90*,U32,const Unk_ProbeFilter28*,U32,I32);
U32 sub_092a090(Unk_CastJob*,Unk_CastProbe90*,U32);
struct Ray30 {
    alignas(16) U8 data[0xd0];
    Ray30() {rayInit30(data);}
    ~Ray30() {sub_0037240((Unk_CastJob*)data);}
};
static Unk_Vec4 rotation30(__m128 v)
{
    if (!(v[1]<.999999f)) return _mm_setr_ps(0,0,0,1);
    float len=sqrtf(v[0]*v[0]+v[2]*v[2]);
    if (len<=.00001f) return v[1]<0?_mm_setr_ps(0,1,0,0):_mm_setr_ps(0,0,0,1);
    float k=sqrtf(.5f-.5f*v[1])/len;
    return _mm_setr_ps(v[2]*k,0,-v[0]*k,sqrtf(.5f+.5f*v[1]));
}

// @func 0x000367a0 sym=_Z11sub_00367a0P12NetCharacterP13Unk_NetAttack
void sub_00367a0(NetCharacter* victim,Unk_NetAttack* a)
{
    auto* p=(Character*)victim;
    if (sub_046ef40(p)&&a->m_kind==1) {
        if (!g_15dee08[0x32]||sub_05edb00(victim,a)) return;
        auto* map=(Unk_DcMap*)LookupPointerOrDefault(0xe21f328d,nullptr);
        if (!map) return;
        auto* spec=(U32*)sub_0bc4820(map,a->m_sourceWeaponId);
        if (!spec) return;
        Unk_ProcessHandle parent={p->m_pHandle,p->field_8c,0};
        alignas(16) U8 data[sizeof(Unk_SfxSpawnInfo)];
        auto* spawn=(Unk_SfxSpawnInfo*)data;
        sub_0702e10(spawn,spec[0],parent,0,0x1f67b8a5,3);
        sub_0a80bb0(spawn,nullptr);
        if (at30<U32>(g_156a488,0x33e0)) {
            U32 id=a->m_sourceWeaponId;
            if (auto* script=sub_07762f0(&g_1642b90,spec[1],nullptr,nullptr,true,0,nullptr)) {
                auto* inst=(SsInstance*)((U8*)script+0xc8);
                sub_0766220(inst,0x65a83ddc,at30<U32>(p,0xa8));
                sub_0766220(inst,0x5b75de8f,id);
                auto* proc=(Process*)script;
                Unk_BoxedValue out,args[4]={};
                sub_0a71ca0(&out,nullptr,0,0x24d1e722,proc->m_pHandle,proc->field_8c,args,args+1,args+2,args+3);
            }
        }
        if (spec[2]) {
            auto* target=(void*)p->vf_370();
            ((void(*)(void*,U32,U32,U32,U32))(*(void***)target)[22])(target,spec[2],0,0,0);
        }
        return;
    }
    if (!at30<U32>(g_156a488,0x33e0)||p->vf_6c0()||a->m_kind) return;
    auto* def=sub_06bf0a0(a->m_sourceWeaponId);
    auto* params=sub_06bf260(a->m_sourceWeaponId);
    if (!def||!params) return;
    U32 effect=at30<U32>(a,0x8e0)==3?0xc6feef59:0xa7ecc90;
    auto* limits=LookupPointer(0x72200521);
    auto& count=at30<I32>(p,0x468);
    auto& last=at30<I32>(p,0x464);
    auto now=[](){return at30<I32>(sub_0a74fc0(),16);};
    if (count++>=at30<I32>(limits,4)||now()-last>I32(at30<float>(limits,0)*300)) {
        count=0;
        last=now();
    } else {
        effect=at30<U32>(limits,8);
        if (effect==0xe500d9f3) return;
    }
    auto* settings=LookupPointerOrDefault(at30<U32>(def,0x120),nullptr);
    if (settings&&at30<U8>(settings,0xdf)) return;
    auto lookup=[](const void* table,U32 fallback,bool first) {
        if (table) {
            auto* entries=at30<const U32*>(table,0);
            for (U32 i=0;i<at30<U32>(table,8);++i)
                if (entries[2*i]==0x278ef99) {
                    fallback=entries[2*i+1];
                    if (first) break;
                }
        }
        return fallback;
    };
    effect=lookup(at30<void*>(settings,8),effect,false);
    auto* impacts=at30<void*>(settings,16);
    struct alignas(16) Payload {
        U32 id;
        alignas(16) Unk_Vec4 pos,rot;
        Unk_ProcessHandle parent;
        RigidBodyHandle body;
        U8 enabled;
    } payload={};
    payload.parent={p->m_pHandle,p->field_8c,0};
    sub_0a6dec0(&payload.body,p->sub_07cdf20());
    payload.enabled=1;
    auto spawn=[&](U32 id,Unk_Vec4 pos,__m128 dir) {
        payload.id=id;
        payload.pos=pos;
        payload.rot=rotation30(dir);
        Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d,g_1769bb0.field_f8,nullptr,&payload);
        sub_0a80bb0(&info,nullptr);
    };
    auto unit=[](__m128 v) {
        auto q=v*v;
        float len=q[0]+q[1]+q[2]+q[3];
        return len>1.e-30f?v/_mm_set1_ps(sqrtf(len)):_mm_setzero_ps();
    };
    if (effect&&at30<U32>(a,0xb4)) {
        U32 step=at30<U32>(params,0x44);
        for (U32 i=0;i<at30<U32>(a,0xb4)/step;i++) {
            U32 off=0xc0+80*i;
            spawn(effect,at30<Unk_Vec4>(a,off),unit(at30<Unk_Vec4>(a,off+(impacts?16:32)).m));
        }
    }
    if (U32 id=lookup(impacts,0,true)) {
        static Ray30 ray;
        static Unk_CastProbe90 probe=[](){Unk_CastProbe90 c={};c.field_30=-1;return c;}();
        auto* job=(Unk_CastJob*)ray.data;
        auto dir=unit(at30<Unk_Vec4>(a,0xd0).m);
        probe.m_start=at30<Unk_Vec4>(a,0xc0).m+dir;
        probe.m_dir=_mm_setzero_ps()-dir;
        probe.m_radius=.001f;
        sub_0929d40("",0,"");
        Unk_ProbeFilter28 filter={};
        filter.m_layers=0xe0;
        sub_0929fd0(job,&probe,1,&filter,0,1);
        sub_092a090(job,&probe,1);
        if (probe.field_30>0) spawn(id,at30<Unk_Vec4>(&probe,0x40),dir);
    }
    sub_0037250(p,a,false,false);
}
