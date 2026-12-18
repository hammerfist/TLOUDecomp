// TU 488. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0488-more.h"
#include "unk/game-net.h"
#include "unk/camera.h"
#include "unk/script.h"
#include <float.h>
using namespace EdgeDetail;
bool sub_04a9c70(Character*);
class Clock;
Clock* sub_0a74fc0();
namespace {
inline I32 currentFrame() { return field<I32>(sub_0a74fc0(),0x10); }
inline void* animState(Character* p) { return field<void*>(sub_07dcc00(p),0x48); }
inline void fadeCurrent(Character* p)
{
    auto* layer = sub_09fad80(sub_07dcc00(p));
    U32 id = sub_09cd890(layer);
    auto phase = sub_09fbd50(layer)->sub_09e2e50();
    Unk_AnimFadeParams fade;
    fade.m_a0 = phase;
    fade.m_a4 = fade.m_a8 = .2f;
    fade.m_c8 = 1;
    fade.m_hasApRef = fade.m_c9_9 = 0;
    sub_09cd0d0(layer,id,&fade);
}
}

// @func 0x0004c0350
void sub_04c0350(Unk_PlayerStateBase* state)
{
    auto* mode = &field<U8>(player(state),0x2528);
    sub_04724c0(mode,slot<U32>(state,0x98));
    slot<void>(field<void*>(player(state),0x10a8),0x30);
    slot<void>(field<void*>(player(state),0x10b0),0x98,.2f);
    g_15f5110[0x6b] = 0;
    field<bool>(state,0x19) = true;
}

// @func 0x0004c03c0
void sub_04c03c0(Unk_PlayerStateBase* state)
{

}

// @func 0x0004c03d0
Unk_Vec4 sub_04c03d0(Unk_PlayerStateBase* state)
{
    auto* mode = sub_0472b10(&field<U8>(player(state),0x2528));
    return scale(sub_07be3d0(joy(player(state)),0).m,field<float>(mode,0x58));
}

// @func 0x0004c0430
Unk_Vec4 sub_04c0430(Unk_PlayerStateBase* state)
{
    return forward(sub_074a020(field<I32>(player(state),0x27d4)).m_rot.m);
}

// @func 0x0004c04d0
bool sub_04c04d0(Unk_PlayerStateBase* state)
{
    return sub_07be4e0(joy(player(state)),0xa399fa92,false) && sub_04a56a0(player(state));
}

// @func 0x0004c0510
void sub_04c0510(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    field<bool>(state,0x18) = false;
    auto& height = field<float>(p,0x1070);
    if (sub_07f9950(collision(p))) height = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    slot<void>(state,0xc0);
    if (slot<bool>(state,0xb8)) {
        sub_04b1590(player(state));
        return sub_054ca70(state);
    }
    auto movement = [&]() { return field<void*>(player(state),0x10a8); };
    slot<void>(movement(),0x78);
    auto stick = slot<Unk_Vec4>(state,0xe8);
    auto axis = slot<Unk_Vec4>(state,0xf0);
    auto flat = _mm_blend_ps(axis.m,_mm_setzero_ps(),2);
    axis.m = UnkV_NormalizeOr(flat,UnkV_Dot3(flat,flat),_mm_setr_ps(0,0,1,0));
    slot<void>(movement(),0x58,&axis);
    slot<void>(movement(),0x50,&stick);
    U64 id = 0;
    sub_0510ec0(field<void*>(player(state),0x1090),&id);
    U32 key = slot<U32>(state,0xc8);
    LookupPointer(key);
    LookupPointer(key);
    slot<void>(field<void*>(player(state),0x1088),0x2e0);
    slot<void>(state,0xb0);
    if (!sub_07f9950(collision(p))) {
        float drop = height-p->m_boundFrame.GetLocatorWs().m_pos.m[1];
        if (drop>slot<float>(state,0xd8)) sub_04a9c70(player(state));
    }
    auto* pad = joy(p);
    if (sub_04a56a0(player(state)) && !sub_07be4e0(pad,0xa399fa92,false)) {
        slot<void>(state,0xa8);
        return sub_054ca70(state);
    }
    bool stop = slot<bool>(field<void*>(player(state),0x1138),0xc8,FLT_MAX);
    if ((stop || g_15f5110[0xd0]) && !g_15f5110[2]) {
        sub_04b0b80(player(state));
        return sub_054ca70(state);
    }
    slot<void>(state,0xf8);
    if (slot<bool>(state,0xe0) && sub_07be4e0(pad,0xb420e516,false) && sub_07be490(joy(player(state)),0)>0.f) {
        auto vec = sub_07be3d0(pad,0);
        if (slot<bool>(field<void*>(p,0x10c8),0x30,&vec,sub_07be490(pad,0))) {
            slot<void>(p,0xa48);
            return sub_054ca70(state);
        }
    }
    Locator loc = p->m_boundFrame.GetLocatorWs();
    Unk_NearbySearchRequest search = {};
    search.m_00 = field<U32>(p,0x27d4);
    search.m_08 = &loc;
    search.m_28 = 1.f;
    search.m_10 = sub_07be4e0(pad,0x42f684d3,false);
    search.m_12 = sub_07be4e0(pad,0xcace5954,false);
    search.m_11 = sub_07be4e0(pad,0xf942d520,false);
    search.m_14 = true;
    sub_04e8b80(&search);
    slot<void>(movement(),0x70,field<bool>(state,0x19));
    slot<void>(movement(),0x68);
    sub_054ca70(state);
    field<bool>(state,0x19) = false;
}

// @func 0x0004c0990
bool sub_04c0990(Unk_PlayerStateBase* state)
{
    return false;
}

// @func 0x0004c09a0
void sub_04c09a0(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    auto* control = field<void*>(p,0x1090);
    Unk_Vec4 face(forward(p->m_boundFrame.GetLocatorWs().m_rot.m));
    slot<void>(control,0x68,&face,1,1,0.f,0.f,60.f,60.f);
}

// @func 0x0004c0a70
void sub_04c0a70(Unk_PlayerStateBase* state)
{
    sub_07bec40(player(state),6);
    field<U16>(player(state),0x1018) = 0x100;
}

// @func 0x0004c0aa0
void sub_04c0aa0(Unk_PlayerStateBase* state, Unk_Event* event)
{
    U32 type = field<U32>(event,0);
    // Q14: the two exclusive event tests are written in the reverse of the order the original compares them.
    if (type==0x4825a9f1) {
        auto* p = field<Unk_ProcessHandleRec*>(event,8)->m_pProcess;
        if (g_177157b | g_177157c) CheckProcessAccessConflict(p);
        if (g_177157d) RecordProcessAccess(p,"",0,"");
        __builtin_ia32_lfence();
        p->field_46 = 1;
        __builtin_ia32_sfence();
        if (p->field_30!=0x310f465e) field<bool>(state,0x18) = true;
    }
    if (type==0x53c09e85) field<bool>(state,0x18) = true;
    state->Unk_PlayerStateBase::OnEvent(event);
}

// @func 0x0004c0b40
void sub_04c0b40(Unk_PlayerAnim488* s, Process* owner)
{
    // Q14: handle fields chosen into locals and stored once (the original selects the values,
    // then stores; ?: per field stores in each arm), counters cleared in field order.
    Unk_ProcessHandleRec* rec = nullptr;
    U32 id = 0;
    if (owner) {
        rec = owner->m_pHandle;
        id = owner->field_8c;
    }
    s->owner.m_pRec = rec;
    s->owner.m_id = id;
    s->lastActive = 0;
    s->changed = 0;
    s->pending = false;
}

// @func 0x0004c0b70
void sub_04c0b70(Unk_PlayerAnim488* s)
{
    Character* p = s->resolve();
    if (!slot<void*>(p,0x718)) return;
    I32 screen = field<I32>(p,0x27d4);
    auto& mgr = field<Unk_TargetManager>(g_1512a18,screen*0x43a0);
    auto* target = mgr.sub_04b5ee0(false,true,true,nullptr,nullptr,true,nullptr);
    if (target) {
        auto* other = target->sub_07b0b00();
        Unk_BoxedValue ret,args[4]{};
        sub_0a71ca0(&ret,p->m_pHandle,p->field_8c,0xbf0420a2,other ? other->m_pHandle : nullptr,
                    other ? other->field_8c : 0,args,args+1,args+2,args+3);
    }
    auto control = [&]() { return field<void*>(p,0x1088); };
    if (slot<bool>(field<void*>(p,0x1098),0x110) || s->pending) {
        auto* config = reinterpret_cast<const Unk_CameraConfig*>(g_158ad80);
        if (auto* camera = sub_028c7d0(screen,&config)) slot<void>(camera,0x1d0);
        if (!slot<bool>(control(),0x328)) {
            s->pending = true;
            if (slot<bool>(s,0x10,animState(p)) && currentFrame()-s->changed>=60) {
                slot<void>(control(),0x60,1);
                s->pending = false;
            }
            s->lastActive = currentFrame();
        }
        if (!slot<bool>(s,0x10,animState(p))) {
            slot<void>(s,0,animState(p));
            fadeCurrent(p);
            s->changed = currentFrame();
        }
    } else if (slot<bool>(s,0x10,animState(p)) && currentFrame()-s->lastActive>=150) {
        slot<void>(s,8,animState(p));
        fadeCurrent(p);
        s->changed = 0;
    }
    if (currentFrame()-s->lastActive<150) slot<void>(control(),0x3a0);
}

// @func 0x0004c1070
void sub_04c1070(Unk_PlayerAnim488* s)
{
    if (s->resolve() && sub_07dcc00(s->resolve())) slot<void>(s,8,animState(s->resolve()));
}

// @func 0x0004c1220
void sub_04c1220(Unk_PlayerStateBase* state)
{
    state->Unk_ProcessStateObj::~Unk_ProcessStateObj();
}

// @func 0x0004c1230
void sub_04c1230(Unk_PlayerStateBase* state)
{
    sub_04c1220(state);
    ::operator delete(state);
}

// @func 0x0004c1250
bool sub_04c1250(Unk_PlayerStateBase* state)
{
    return true;
}

// @func 0x0004c1260
float sub_04c1260(Unk_PlayerStateBase* state)
{
    return .5f;
}

// @func 0x0004c1270
bool sub_04c1270(Unk_PlayerStateBase* state)
{
    return false;
}
