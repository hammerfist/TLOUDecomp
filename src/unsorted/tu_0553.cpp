// TU 553. Player animation angle and angular velocity [I].
// [V] degrees at +4 and +0x90, degree wrapping in 0x566470.
#include "unk/player-carry-strafe.h"
#include "unk/ndlib-util.h"

using player_carry::field;
void* sub_09f9630(void*);

namespace {
void* control(Character* player) { return sub_07dcc00((NdGameObject*)player); }
float wrapDegrees(float a)
{
    a = fmodf(a,360);
    if (a < -180) return a+360;
    if (a > 180) return a-360;
    return a;
}
void writeAngles(Character* player, float current, float target)
{
    field<float>(sub_09fa7b0(control(player)),4) = current;
    field<float>(sub_09f9630(control(player)),0x90) = target;
    GetProcessDeltaTime();
}
}

// @func 0x00566440
void sub_0566440(void* turn) { field<float>(turn,0) = 0; }

// @func 0x00566450
float sub_0566450(void*, Character* player)
{
    return field<float>(sub_09fa7b0(control(player)),4);
}

// @func 0x00566470
float sub_0566470(void* turn, Character* player, int mode, float target, float omega, float limit)
{
    float angle = sub_0566450(turn,player);
    float& velocity = field<float>(turn,0);
    float next = sub_0bf7a70(&velocity,mode,angle,target,GetProcessDeltaTime(),omega);
    void* state = sub_04a0d90(player);
    if ((!state || !field<int>(state,0x18)) && fabsf(angle-next)/GetProcessDeltaTime() > limit) {
        float from = wrapDegrees(angle);
        float to = wrapDegrees(target);
        float step = GetProcessDeltaTime()*limit;
        step = step > 0 ? step : 0;
        float d = to-from;
        float near;   // from, moved to within half a turn of to [V 0x5665ba..0x566600]
        if (d >= 180) near = to+(360-d);
        else if (d <= -180) near = to-(d+360);
        else near = to-d;
        float delta = to-near;
        next = wrapDegrees(from+(delta < 0 ? (delta > -step ? delta : -step) : (delta < step ? delta : step)));
        velocity = (velocity < 0.f ? -1.f : velocity == 0.f ? 0.f : 1.f)*limit;
    }
    state = sub_04a0d90(player);
    if (state && field<int>(state,0x14)) {
        velocity = 0;
        next = target;
    }
    writeAngles(player,next,target);
    return next;
}

// @func 0x00566720
bool sub_0566720(void*, Character* player)
{
    void* state = sub_04a0d90(player);
    if (state && field<int>(state,0x18))
        return true;
    return false;
}

// @func 0x00566740
bool sub_0566740(void*, Character* player)
{
    void* state = sub_04a0d90(player);
    if (state && field<int>(state,0x14))
        return true;
    return false;
}

// @func 0x00566760
void sub_0566760(void*, Character* player, float angle, float target)
{
    writeAngles(player,angle,target);
}

// @func 0x005667c0
void sub_05667c0(void* turn, Character* player, float angle)
{
    field<float>(turn,0) = 0;
    writeAngles(player,angle,angle);
}

// @func 0x00566820
void sub_0566820(void* turn, Character* player)
{
    sub_05667c0(turn,player,0);
}

// @func 0x00566870
void sub_0566870(void* turn, Character* player)
{
    if (sub_0566740(turn,player)) return;
    void* state = sub_04a0d90(player);
    if (state && field<int>(state,0x10)) return;
    float angle = state ? field<float>(state,0x1c) : 0;
    writeAngles(player,angle,angle);
    field<float>(turn,0) = 0;
}

struct Unk_Visitor553 {
    const Unk_PlayerStateInfo* fallback;
    bool found;   // returned without normalisation [V 0x56694c]
};
bool sub_0566960(Unk_AnimStateInstance*, Unk_AnimStateLayer*, void*);

// @func 0x00566910
bool sub_0566910(void*, Character* player)
{
    Unk_Visitor553 ctx;
    ctx.found = false;   // stored before the call [V 0x56691c]
    ctx.fallback = sub_04a0d80();
    sub_09fe630(sub_09fad80(control(player)),sub_0566960,&ctx);
    return ctx.found;
}

// @func 0x00566960
bool sub_0566960(Unk_AnimStateInstance* instance, Unk_AnimStateLayer*, void* data)
{
    auto ctx = (Unk_Visitor553*)data;
    auto info = field<const Unk_PlayerStateInfo*>(instance,0xe8);
    if (!info) info = ctx->fallback;
    if (info && field<int>((void*)info,0x14)) ctx->found = true;
    return !ctx->found;
}
