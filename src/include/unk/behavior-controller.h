// NPC behavior controllers, game/ai/behavior TUs 125-142. NOT an original header.
// Owner pending3. [V] controller table accesses, [I] slot signatures and names.
#pragma once
#include "unk/behavior.h"
#include "unk/anim-layer.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/ndlib-util.h"

inline void* operator new(size_t,void* p) noexcept { return p; }

namespace Unk_BehaviorCtrl {
template<typename T> inline T& at(void* p, int off) {
    return *(T*)((U8*)p+off);
}
template<typename R,class... Args> inline R slot(void* p,int off,Args... args) {
    return at<R(*)(void*,Args...)>(*(void**)p,off)(p,args...);
}
inline void* ctrl(Unk_Npc* n, int off) {
    return at<void*>(at<void*>(at<void*>(n,0x610),8),off);
}
inline void* anim(Unk_Npc* n) { return sub_07dcc00((NdGameObject*)n); }
}

void sub_01987c0(void*);
void sub_01985d0(void*);

void sub_00c19f0(Character*,float);
void sub_01d2cc0(void*,U32);
bool sub_01991c0(void*,const BoundFrame*,U32);
void sub_01991d0(void*);
void sub_019d970(void*);
I32 sub_00993e0(Character*);
Unk_Vec4 sub_00c0ea0(Character*,const Unk_Vec4&);
void* sub_09f9630(void*);

void sub_00b4de0(Character*);
bool sub_00b1200(Character*,const Unk_Vec4&);
bool sub_00b1c20(Character*,const Unk_Vec4&,float);
bool sub_00b0c10(Character*);
bool sub_01b3c00(void*,Character*);
bool sub_00d3900(Unk_NpcManager*,Character*);
Locator sub_074a020(I32);
struct Unk_NavCharacter;
void sub_086b570(Unk_NavCharacter*,U32);
extern U64 g_1512b58,g_1512b60;

// BehaviorShoot [N] TU 132, 0x10e800. Shared with BehaviorShootMoving (TU 137).
// Two one-byte flag groups of the shoot behaviours' parameters, each set by its own constructor [I]:
// the image writes and copies them one byte at a time [V 0x10e8a0, 0x1110a5].
struct Unk_ShootFlagsA { U8 a : 3; U8 b : 5; Unk_ShootFlagsA() { a=0; } };
struct Unk_ShootFlagsB { U8 c : 4; U8 d : 4; Unk_ShootFlagsB() { c=12; } };
class BehaviorShoot : public BehaviorFsm {
public:
    class Active : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Active() override;
        void OnEnter() override {} // 0x10d1b0, emitted in TU 129
        void OnExit() override;
        bool vf_30() override;
        bool sub_010ec10();
        bool sub_010ef80();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
    };
    struct Params {
        Params();
        Unk_BehaviorId m_typeId;
        Unk_ShootFlagsA flagsA;
        Unk_ShootFlagsB flagsB;
        U8 field_06;
    };
    explicit BehaviorShoot(const void*);
    ~BehaviorShoot() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void sub_010e990();
    Params params;
};

void sub_086adc0(Unk_NavCharacter*,U32);
void sub_086a930(Unk_NavCharacter*,const Unk_Vec4*,U32);
void sub_086b390(Character*,const char*,U32,const char*,const Unk_Vec4*,I32);
bool sub_00add70(Character*);
Unk_Vec4 sub_02118a0(const Unk_AiEntity*,const Unk_Vec4&);
Unk_Vec4 sub_086bef0(Unk_NavCharacter*);
const char* sub_08684c0(const Unk_NavCharacter*,I32);
const char* sub_0874ca0(U32,bool);
void sub_086a330(Process*,I32);

// TU 126 used by BehaviorInfectedListen at 0x109950 / 0x109e60.
class BehaviorSurprise : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
        Unk_Vec4 point;
        I32 mode,field_24;
        bool field_28;
    };
    explicit BehaviorSurprise(const void* raw);
    ~BehaviorSurprise() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;

};

// TU 150 used by BehaviorInfectedListen at 0x109950 / 0x109e60.
class BehaviorInfectedCanvass : public BehaviorFsm {
public:
    class CanvassNear : public Unk_BehaviorFsmState {
    public:
        explicit CanvassNear(const Unk_FsmStateDesc* d) { m_pDesc=d; }   // descriptor stored after the vptr [V]
        ~CanvassNear() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class CanvassFar : public Unk_BehaviorFsmState {
    public:
        explicit CanvassFar(const Unk_FsmStateDesc* d) { m_pDesc=d; }   // descriptor stored after the vptr [V]
        ~CanvassFar() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorInfectedCanvass() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params();
        U32 m_typeId;
        Unk_Vec4 point,other;
        float radius,duration;
        U8 flags : 3;
    };
    explicit BehaviorInfectedCanvass(const void*);
    void vf_48() override;
    void sub_011dc00();
    I32 sub_011dcc0(Unk_Npc*);   // 0 or 1 in a 32-bit register (0x11dcfd)
    void sub_011dd90();
    Params params;
    U32 nearAttempts,farAttempts;
    I32 started;
};

Unk_AiEntity* sub_0136ea0(Unk_Npc*,bool);
bool sub_01371d0(Unk_AiEntity*);
void sub_0137310(Unk_Npc*,bool);
void sub_0135bc0(Unk_Npc*,const char*);
void sub_086aa70(Unk_NavCharacter*,const Unk_Vec4*,U32);
Unk_Vec4 sub_086a310(const Unk_NavCharacter*);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);

Unk_Vec4 sub_086b590(Character*);

ProcessSnapshot* sub_07c27c0(ProcessSnapshot*);
void* sub_07dc960();
void sub_01089a0(Character*,float);
void* sub_08682c0(const Unk_NavCharacter*);
bool sub_086a5b0(Unk_NavCharacter*,U32);
bool sub_086b810(const Unk_NavCharacter*);
