#pragma once
// Game/weapon TUs 670 and 679. Reconstructed by gp8.
// INFERRED: the field names in this header are descriptive, offsets verified in the constructors.
#include "unk/game-weapon.h"
#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/assert.h"
#include "unk/memory.h"
#include <stddef.h>
#include <string.h>
#include <math.h>

void* operator new(size_t);
inline void* operator new(size_t,void* p) noexcept {return p;}
void operator delete(void*) noexcept;
void sub_06b0740(Process*,Process*);
const char* sub_0c86840(const I32*);
Unk_Vec4 sub_04ad590(Process*,const Unk_Vec4*);
float sub_00b8c70(const NdGameObject*,Process*,const void*,const Unk_Vec4*,int);
bool sub_07650d0(SsInstance*,StringId32,StringId32*);
bool sub_07652b0(SsInstance*,StringId32,const char**);
bool sub_0765430(SsInstance*,StringId32,float*);
bool sub_0765640(SsInstance*,StringId32,I32*);
bool sub_0765820(SsInstance*,StringId32,bool*);
bool sub_0765af0(SsInstance*,StringId32,Unk_Vec4*);

namespace Unk_Turret {
template<class T> inline T& at(void* p,int offset) { return *(T*)((U8*)p+offset); }
template<class T> inline const T& at(const void* p,int offset) { return *(const T*)((const U8*)p+offset); }
template<class T,class... A> inline T slot(void* p,int offset,A... args) {
    return at<T(*)(void*,A...)>(*(void**)p,offset)(p,args...);
}
inline Process* touch(Unk_ProcessHandleRec* rec) {
    auto p=rec->m_pProcess;
    if (g_177157b|g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    __builtin_ia32_lfence();
    p->field_46=1;
    __builtin_ia32_sfence();
    return p;
}
inline Process* object(void* p,int offset) {
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,offset),at<U32>(p,offset+8));
}
inline void set(void* p,int offset,Process* obj) {
    at<Unk_ProcessHandleRec*>(p,offset)=obj ? obj->m_pHandle : nullptr;
    at<U32>(p,offset+8)=obj ? obj->field_8c : 0;
}
inline __m128 axis(int i) {
    auto x=_mm_setzero_ps();
    x[i]=1;
    return x;
}
inline __m128 forward(__m128 q) { return UnkQ_Rotate(q,axis(2)); }
inline float dot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline float length(__m128 a) { return sqrtf(dot(a,a)); }
inline __m128 unit(__m128 a) { return UnkV_NormalizeOr(a,UnkV_Dot3(a,a),_mm_setzero_ps()); }
inline float clamp(float x,float low,float high) { return x<low ? low : x>high ? high : x; }
inline Locator pose(Process* p) {
    if (p) return ((NdLocatableObject*)p)->m_boundFrame.GetLocatorWs();
    return Locator(_mm_setzero_ps(),axis(3));
}
}

class AutoTurretBrain : public SsProcess {
public:
    AutoTurretBrain();
    ~AutoTurretBrain() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_80() override;
    void ProcessUpdate() override;
    void Fire();
    virtual bool vf_180(StringId32,Unk_Vec4*);

    // +0x290 and +0x294 occupy SsProcess::pad_290.
    alignas(16) U8 field_2a0[0xd0];
    Unk_Vec4 field_370;
    float field_380;
    U32 pad_384;
    Unk_ProcessHandle field_388;
    U8 pad_398[8];
    BoundFrame field_3a0;
    bool field_400;
    U8 pad_401[7];
    Unk_ProcessHandle field_408;
    U8 pad_418[8];
    Unk_Vec4 field_420, field_430;
    float field_440, field_444, field_448, field_44c, field_450, field_454, field_458;
    bool field_45c,field_45d,field_45e;
};
static_assert(sizeof(AutoTurretBrain)==0x460,"TU 670 factory size");
extern Unk_TypeRecord g_160f7d0;

#include "unk/anim-layer.h"
#include "unk/nav.h"
#include "unk/startup.h"
#include "unk/sfx-process.h"
struct Unk_LevelMgr;
Locator sub_0795d20(const EntitySpawner*);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,StringId32);
Process* sub_0796530(EntitySpawner*,void*,const Locator*,I16,U32,U32);
bool sub_0062a30();
bool sub_07e6650(NdGameObject*,const Unk_Vec4*,float,float);
void sub_041df00(Character*,U32,int);
void sub_0c6eb80(Unk_Vec4*,const Unk_Vec4&);

class Turret : public ProcessWeapon {
public:
    class Active;
    Turret();
    ~Turret() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_78(Unk_Event*) override;
    U32 vf_260() override;
    void vf_2f8(U64) override;
    void vf_348() override;
    void vf_378(U64) override;
    U32 vf_418(U64) override;
    bool vf_498() override;
    I32 vf_6c0() override;
    NdInteractControl* vf_760() override;
    Unk_Binding vf_768() override;
    Locator vf_798() override;
    virtual void vf_7a0(const Unk_Vec4*,const Unk_Vec4*,bool);
    virtual void vf_7a8(float,float);
    virtual BoundFrame vf_7b0();
    virtual BoundFrame vf_7b8();
    virtual bool vf_7c0();
    virtual bool vf_7c8();
    virtual bool vf_7d0();
    virtual void vf_7d8(float,float);
    void UpdateAiming();

    Unk_ProcessHandle field_9c0;
    U32 field_9d0,pad_9d4;
    Unk_ProcessHandle field_9d8;
    U32 field_9e8,field_9ec,field_9f0,field_9f4;
    U32 field_9f8;
    I16 field_9fc,pad_9fe;
    U32 field_a00,field_a04;
    I32 field_a08[8];
    float field_a28,field_a2c,m_desiredPitch,m_desiredYaw;
    float field_a38,field_a3c,field_a40,field_a44,field_a48,field_a4c;
    float field_a50,field_a54,field_a58,field_a5c;
    Unk_Vec4 m_targetPos,m_targetVel;
    float field_a80,field_a84,field_a88,field_a8c,field_a90;
    float field_a94,field_a98,field_a9c,field_aa0,field_aa4,field_aa8,field_aac;
    U32 field_ab0,field_ab4,field_ab8,field_abc;
    Unk_ProcessHandle field_ac0,field_ad0;
};
static_assert(sizeof(Turret)==0xae0,"TU 679 factory size");
class Turret::Active : public ProcessWeapon::Active {
public:
    Active();
    ~Active() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void OnEvent(Unk_Event*) override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    bool field_18;
};
class Unk_14d3368 : public Unk_14d4db0 {
public:
    ~Unk_14d3368() override;
    I32 vf_08(const void*,Unk_ProcessHandleRec*,U32) override;
    void vf_30(Process*,Process*,U32) override;
    void vf_38(Process*,U32,float) override;
};
struct Unk_TurretList {
    Unk_ProcessHandle field_00[32];
    U32 m_numTurrets;
};
extern U8 g_160fe48[];
extern Unk_TypeRecord g_1610050;
extern Unk_StateRecord g_16100e0;
bool sub_06b1a00(Process*,const Unk_Vec4&);
void sub_06b2c90(Process*);
