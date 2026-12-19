// TU 205, 0x01a1f10..0x01a2f44, 40 functions. No source path string.
// game/ai/component inferred by neighbour-interpolation+call-graph. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

// Follow-up to Unk_ShootingLogic in shooting-logic.cpp. Its class definition is
// local to that TU, so reuse the entry points by ABI without restating the class.
struct Unk_PatternLogic {
    U8 base[0x2c];
    // INFERRED: one-bit fields; bit 1 is stored as a bit-field (and 0xfd, or into the old byte [V 0x1a276d]).
    U8 flag0:1,flag1:1,:6;
    bool enabled;
    bool special,acted;
    I32 enabledAt;
    float duration;
    U32 previous,state;
    I32 stateAt;
    U32 limit;
    bool fixed;
    bool alternate;
    float pause;
    U32 batch;
    I32 delay;
    U32 completed,attempts;
};
static_assert(sizeof(Unk_PatternLogic)==0x60,"counter offsets");
using Pattern=Unk_PatternLogic;

// The branch tests compare the entire stored byte against zero.
static inline bool patternFlag(const bool& flag) {
    return *reinterpret_cast<const U8*>(&flag) != 0;
}

void patternInit(Pattern*,void*) __asm__("_ZN17Unk_ShootingLogic4InitEPv");
void patternInit2(Pattern*,void*) __asm__("_ZN17Unk_ShootingLogic5Init2EPv");
void patternReset(Pattern*) __asm__("_ZN17Unk_ShootingLogic5ResetEv");
void patternResetMode(Pattern*) __asm__("_ZN17Unk_ShootingLogic9ResetModeEv");
bool patternTest(Pattern*,float,float) __asm__("_ZN17Unk_ShootingLogic16IsAccurateEnoughEff");
Unk_Shooter* shooter(Pattern*) __asm__("_ZN17Unk_ShootingLogic7GetSelfEv");
U32 sub_0104ce0(const U32*);
bool sub_06c1730(void*);
void* sub_0072830(void*) asm("_ZN11Unk_15198f811sub_0072830Ev");
extern U8 g_15198f8[];
float GetProcessDeltaTime();

static I32 tick(Pattern* p) { return now(shooter(p)->sub_01b15c0()); }
static I32 elapsed(Pattern* p) { return I32(U32(tick(p))-U32(p->stateAt)); }
static void change(Pattern* p,U32 next)
{
    if (p->state==next) return;
    p->previous=p->state;
    p->state=next;
    p->stateAt=tick(p);
}
static void restart(Pattern* p)
{
    change(p,1);
    p->limit=0;
    p->batch=0;
    p->pause=0;
    p->alternate=false;
    p->completed=0;
    p->attempts=0;
}
static void clearPattern(Pattern* p)
{
    p->enabled=false;
    p->acted=false;
    p->special=false;
    p->delay=0;
    p->fixed=false;
    p->duration=0;
    p->previous=0;
    p->state=0;
    p->stateAt=0;
    restart(p);
}
void sub_01a2260(Pattern*);
void sub_01a22b0(Pattern*);
void sub_01a2350(Pattern*);
void sub_01a23c0(Pattern*);
void sub_01a2440(Pattern*);
void sub_01a27e0(Pattern*);
void sub_01a2b10(Pattern*);
void sub_01a2d10(Pattern*);


// @func 0x001a1f10
void sub_01a1f10(Pattern* p,void* owner)
{
    patternInit(p,owner);
    clearPattern(p);
}

// @func 0x001a1f90
void sub_01a1f90(Pattern* p) { clearPattern(p); }

// @func 0x001a2010
void sub_01a2010(Pattern* p,void* owner)
{
    patternInit2(p,owner);
    clearPattern(p);
}

// @func 0x001a2090
void sub_01a2090(Pattern* p) { restart(p); }

// @func 0x001a20f0
void sub_01a20f0(Pattern* p)
{
    auto s=shooter(p);
    if (!s) return;
    auto obj=s->sub_01b1f80();
    auto skill=s->sub_01b12e0();
    if (!obj || !skill) return;
    switch (p->state) {
    case 1: sub_01a2260(p); break;
    case 2: sub_01a22b0(p); break;
    case 3: sub_01a2350(p); break;
    case 4: sub_01a23c0(p); break;
    }
    sub_01a2440(p);
}

// @func 0x001a2260
void sub_01a2260(Pattern* p)
{
    if (shooter(p)->sub_01b11e0() && !slot<bool>(p,0x48)) slot<void>(p,0x80);
}

// @func 0x001a22b0
void sub_01a22b0(Pattern* p)
{
    auto target=shooter(p)->sub_01b11e0();
    if (!target) { restart(p); return; }
    Unk_AiFrame limit;
    limit.m_value=300;
    if (sub_020d0c0(target,2,limit)) sub_01a2d10(p);
}

// @func 0x001a2350
void sub_01a2350(Pattern* p)
{
    if (elapsed(p)/300.f>p->pause) {
        if (slot<bool>(p,0x88)) slot<void>(p,0x80);
        sub_01a2b10(p);
        sub_01a2d10(p);
    }
}

// @func 0x001a23c0
void sub_01a23c0(Pattern* p)
{
    auto s=shooter(p);
    s->sub_01b1f80();
    auto clock=at<void*>(shooter(p)->sub_01b15c0(),0xb0);
    I32 delay=p->delay;
    I32 stamp=s->sub_01b16b0().m_value;
    if (I32(at<U32>(clock,0x10)-U32(stamp))>=delay) sub_01a2d10(p);
}
// Both single-ret callbacks are empty in the image.

// @func 0x001a2430
void sub_01a2430(Pattern*) {}

// @func 0x001a2440
void sub_01a2440(Pattern* p)
{
    p->acted=false;
    if (!slot<bool>(p,0x48)) return;
    auto s=shooter(p);
    auto ctrl=slot<void*>(s->sub_01b19a0(),0x40);
    if (p->state==1) { slot<void>(p,0x80); return; }
    if (p->state!=5 || !slot<bool>(ctrl,0x138)) return;
    if (p->flag0 || patternTest(p,0,1)) {
        p->acted=true;
        ++p->attempts;
        if (slot<bool>(p,0x90)) ++p->completed;
        auto entity=s->sub_01b11e0();
        Process* target=nullptr;
        if (entity) target=Unk_ProcessFromHandle(entity->field_38);
        if (target && p->special) s->sub_01b21a0(nullptr);
        else {
            auto faction=at<U8>(s->sub_01b15c0(),0x178);
            bool enemy=g_1645f10.sub_07ce550(faction,sub_0062b50(0));
            auto result=s->sub_01b2400(target,enemy,1);
            s->sub_01b25d0(result,false);
        }
    }
    change(p,slot<bool>(p,0x90) ? 3 : 4);
}

// @func 0x001a2640
void sub_01a2640(Pattern*) {}

// @func 0x001a2650
float sub_01a2650(Pattern* p)
{
    if (p->state!=3) return -1;
    const float seconds=elapsed(p)/300.f;
    return p->pause-seconds;
}

// @func 0x001a26a0
Unk_AiFrame sub_01a26a0(Pattern* p)
{
    Unk_AiFrame frame;
    frame.m_value=elapsed(p);
    return frame;
}

// @func 0x001a26e0
bool sub_01a26e0(Pattern* p) { return p->state-1<4; }

// @func 0x001a26f0
// Only the low byte of flags is read (mov cl, r14b; test r14b, 1): a U8 parameter.
U32 sub_01a26f0(Pattern* p,U8 flags)
{
    auto s=shooter(p);
    if (!s) return 10;
    auto obj=s->sub_01b1f80();
    auto skill=s->sub_01b12e0();
    if (!obj || !skill) return 10;
    if (!slot<bool>(obj,0x708)) return 1;
    if (p->state==1) {
        p->flag1=(flags>>1)&1;
        slot<void>(p,0x80);
    }
    if (slot<bool>(p,0x38)) return 2;
    if (!(flags&1) && !patternTest(p,0,1)) return 8;
    if (p->state!=5) return 10;
    sub_01a27e0(p);
    return 3;
}

// @func 0x001a27e0
void sub_01a27e0(Pattern* p)
{
    auto s=shooter(p);
    if (s->sub_01b11e0()) s->sub_01b21a0(nullptr);
    else s->sub_01b25d0(0,false);
    ++p->attempts;
    change(p,4);
}

// @func 0x001a2850
void sub_01a2850(Pattern* p)
{
    patternReset(p);
    p->special=false;
    p->delay=0;
    p->duration=0;
    p->previous=0;
    p->state=0;
    p->stateAt=0;
}

// @func 0x001a2880
// The prologue saves the bool before spilling the float: the float parameter comes first.
bool sub_01a2880(Pattern* p,float duration,bool special)
{
    auto s=shooter(p);
    if (!s) return false;
    auto obj=s->sub_01b1f80();
    auto skill=s->sub_01b12e0();
    if (!obj || !skill) return false;
    p->enabledAt=now(s->sub_01b15c0());
    p->enabled=true;
    p->acted=false;
    p->duration=duration;
    p->special=special;
    return true;
}

// @func 0x001a2910
void sub_01a2910(Pattern* p)
{
    if (!patternFlag(p->enabled)) return;
    patternResetMode(p);
    p->duration=0;
    p->special=false;
    p->enabledAt=0;
    p->enabled=false;
}

// @func 0x001a2950
bool sub_01a2950(Pattern* p) { return p->acted; }

// @func 0x001a2960
bool sub_01a2960(Pattern* p) { return p->enabled; }

// @func 0x001a2970
void sub_01a2970(Pattern*) {} // single ret

// @func 0x001a2980
void sub_01a2980(Pattern* p) { restart(p); }

// @func 0x001a29e0
void sub_01a29e0(Pattern* p,U32 state) { change(p,state); }

// @func 0x001a2a20
float sub_01a2a20(Pattern* p,const float* range,I32 high)
{
    // Q14: the element is chosen by address (lea; cmove), not by index [V 0x1a2a2c].
    return patternFlag(p->fixed) ? *(high ? &range[1] : &range[0]) : sub_0104c60(range);
}

// @func 0x001a2a40
U32 sub_01a2a40(Pattern* p,const U32* range,I32 high)
{
    if (!range) return 0;
    return patternFlag(p->fixed) ? *(high ? &range[1] : &range[0]) : sub_0104ce0(range);
}

// @func 0x001a2a70
void sub_01a2a70(Pattern* p) { change(p,4); }

// @func 0x001a2ab0
void sub_01a2ab0(Pattern* p)
{
    p->completed=0;
    p->attempts=0;
    p->limit=0;
    auto s=shooter(p);
    auto skill=s ? s->sub_01b12e0() : nullptr;
    if (!skill) return;
    // The original stores nothing when the skill has no firing pattern (limit stays 0).
    if (auto range=(const U32*)Unk_WeaponSkillFiringPattern(skill)) p->limit=sub_01a2a40(p,range,1);
}

// @func 0x001a2b10
void sub_01a2b10(Pattern* p)
{
    auto s=shooter(p);
    auto skill=s ? s->sub_01b12e0() : nullptr;
    auto obj=s->sub_01b1f80();
    auto data=skill ? (const U8*)Unk_WeaponSkillFiringPattern(skill) : nullptr;
    if (!data) {
        p->alternate=false;
        p->batch=0;
        p->pause=0;
    } else {
        p->alternate=obj && sub_06c1730(obj) && (patternFlag(p->fixed) || sub_0104b10()>=*(const float*)(data+0x18));
        auto range=data+(p->alternate ? 8 : 0x1c);
        p->batch=sub_01a2a40(p,(const U32*)(range+8),1);
        p->pause=sub_01a2a20(p,(const float*)range,0);
        if (auto extra=sub_0072830(g_15198f8)) {
            float delay=at<float>(extra,0x3c);
            if (at<U8>((void*)s->sub_01b12e0(),0x24)) p->pause+=delay;
        }
        p->pause+=s->sub_01b13e0();
        p->pause+=s->sub_01b10a0();
    }
    p->attempts=0;
    p->delay=0;
}

// @func 0x001a2ca0
void sub_01a2ca0(Pattern* p)
{
    sub_01a2ab0(p);
    sub_01a2b10(p);
    sub_01a2d10(p);
}

// @func 0x001a2d10
void sub_01a2d10(Pattern* p)
{
    auto s=shooter(p);
    change(p,5);
    auto obj=s->sub_01b1f80();
    if (!obj) { restart(p); return; }
    float interval=slot<float>(obj,0x720,0);
    if (!p->alternate) {
        if (auto skill=s->sub_01b12e0())
            interval=sub_01a2a20(p,(const float*)((const U8*)Unk_WeaponSkillFiringPattern(skill)+0x2c),1);
    }
    p->delay=I32(interval*300);
    I32 stamp=now(s->sub_01b15c0());
    I32 excess=I32(U32(stamp)-U32(s->sub_01b16b0().m_value)-U32(p->delay));
    if (excess>0 && excess<I32(GetProcessDeltaTime()*300)) p->delay-=excess;
}

// @func 0x001a2e70
bool sub_01a2e70(Pattern* p) { return p->completed>=p->limit; }

// @func 0x001a2e80
bool sub_01a2e80(Pattern* p) { return p->attempts>=p->batch; }

// @func 0x001a2e90
void sub_01a2e90(Pattern* p) { change(p,2); }

// @func 0x001a2ed0
void sub_01a2ed0(Pattern* p) { change(p,3); }

// @func 0x001a2f10
bool sub_01a2f10(Pattern*) { return false; }

// @func 0x001a2f20
bool sub_01a2f20(Pattern* p) { return slot<bool>(p,0x88); }

// @func 0x001a2f30
void sub_01a2f30(Pattern* p,bool fixed) { p->fixed=fixed; }

// @func 0x001a2f40
bool sub_01a2f40(Pattern* p) { return p->fixed; }
