#pragma once
// ProcessWeapon animation and flashlight extensions (TU 674 and 668, gp7).
#include "unk/game-weapon.h"
#include "unk/game-player.h"
#include "unk/gamelib-script.h"
#include "unk/anim-layer.h"
#include "unk/state-script.h"
#include "unk/ndphys.h"
#include "unk/corelib-memory.h"

bool sub_04b16d0(Character*,void*);
Process* sub_049c950(Process*);
extern U8 g_15c2338[];
void sub_09f7830(Unk_AnimDataSub28*,int,const Unk_Vec4*);
void sub_09f7e00(Unk_AnimDataSub28*,U32,const Unk_Vec4&);
void sub_051d470(void*,Character*,ProcessWeapon*) __asm__("_ZN10Unk_51c8e011sub_051d470EP9CharacterP13ProcessWeapon");
void sub_051daf0(void*) __asm__("_ZN10Unk_51c8e011sub_051daf0Ev");

namespace Unk_WeaponPose {
template<class T> inline T& at(void* p,int n) { return *(T*)((U8*)p+n); }
template<class R,class... A> inline R slot(void* p,int n,A... args) {
    return at<R(*)(void*,A...)>(*(void**)p,n)(p,args...);
}
inline Unk_Vec4 forward(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0)); }
inline Unk_Vec4 up(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(0,1,0,0)); }
inline bool player(Process* p) { return p && Unk_TypeRecordIsA(p->field_38,g_15e19e0); }
inline Process* holder(NdAttachableObject* o) { return Unk_ProcessFromHandle(o->field_3e0,o->field_3e8); }
inline Process* access(Unk_ProcessHandleRec* rec) {
    auto p=rec->m_pProcess;
    if (g_177157b || g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    __builtin_ia32_lfence();
    p->field_46=1;
    __builtin_ia32_sfence();
    return p;
}
}
// Vtable 0x14cfd30, allocation size at 0x6a0260. The first joint index
// occupies tail padding of ProcessWeapon, immediately after m_updateFrame.
class ProcessWeaponBow : public ProcessWeapon {
public:
    class Active;
    virtual ~ProcessWeaponBow();
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void vf_348() override;
    void vf_350() override;
    Locator vf_728() override;
    I32 vf_770() override;
    float vf_778() override;
    void vf_780(float) override;
    I32 field_9bc;
    U8 field_9c0;
    float field_9c4;
    U8 pad_9c8[0x18];
};
static_assert(offsetof(ProcessWeaponBow,field_9bc)==0x9bc && sizeof(ProcessWeaponBow)==0x9e0,"ProcessWeaponBow");
class ProcessWeaponBow::Active : public ProcessWeapon::Active {
public:
    virtual ~Active();
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};

#include "unk/sfx-process.h"
#include "unk/startup.h"
#include "unk/camera.h"
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0c84a70(const char*,...);
void sub_03919c0(void*,BoundFrame*,float*);
Locator sub_074a020(I32);
Unk_Vec4 sub_0748de0(I32,const Unk_Vec4*,float);
extern U8 g_181a770[];
extern Unk_ProcessHandle g_164a9c8;
#include "unk/movie.h"
struct Unk_160f600;
extern Unk_160f600 g_160f600[];
bool sub_08ce1a0(void*,const Unk_ParticleRef*,U32,float);
bool sub_07e4080(Process*,int,int,float);

// INFERRED: flash sequence data and cursor layout. 0x6990b0 uses the
// looping sequence when the selected phase has reached its last segment.
struct Unk_696210_Segment {
    float m_minDuration;
    U32 field_04;
    float field_08,field_0c,field_10,field_14,field_18,field_1c;
};
struct Unk_696210_List { I32 count; Unk_696210_Segment* seg; };
struct Unk_696210_Groups { I32 count; Unk_696210_List* list; };
struct Unk_696210_Config {
    struct Loop { U64 pad_00; Unk_696210_List* data; };
    Loop* loop;
    Unk_696210_Groups* phases;
};
class ProcessWeaponFlashlight : public ProcessWeaponBase {
public:
    class Active;
    ProcessWeaponFlashlight() : field_780(),field_7a0(_mm_setzero_ps()),field_7b0(0),field_7d0(0) {}
    virtual ~ProcessWeaponFlashlight();
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void vf_158() override;
    void vf_350() override;
    I32 vf_6b8() override;
    bool vf_708() override;
    virtual void vf_768(bool*,float*,float*);
    I32 field_760;
    Unk_Vec4 field_770;
    Unk_ParticleRef field_780;
    Unk_Vec4 field_790,field_7a0;
    I32 field_7b0;
    Unk_Vec4 field_7c0;
    I32 field_7d0;
    float field_7d4;
    I32 field_7d8,field_7dc,field_7e0;
    float field_7e4,field_7e8;
    U8 field_7ec,field_7ed;
    U8 pad_7ee[0x12];
};
class ProcessWeaponFlashlight::Active : public ProcessWeaponBase::Active {
public:
    virtual ~Active();
    void Update() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
};
static_assert(offsetof(ProcessWeaponFlashlight,field_760)==0x760 && sizeof(ProcessWeaponFlashlight)==0x800,"flashlight");
