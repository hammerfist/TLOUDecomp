// TU 495. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0495-more.h"
#include "unk/player-nav-packs.h"
using namespace NavPackDetail;
namespace {
inline bool customResponse(Process* p) { return p && p->field_30==0x683456b5; }
inline void notify(Process* p, RigidBody* body, const Unk_Vec4& pos, const Unk_Vec4* dir, float strength)
{
    using Respond = void (*)(Process*, RigidBody*, const Unk_Vec4&, const Unk_Vec4*, float, float);
    at<Respond>(at<void*>(p,0),0x5a8)(p,body,pos,dir,strength,sub_08e41b0());
}
inline RigidBody* platform(Character* player)
{
    auto* body = player->sub_07cdf20();
    auto* dynamic = body ? sub_0a6c290(body) : nullptr;
    if (!dynamic || customResponse(sub_0a6c2d0(dynamic))) return nullptr;
    return dynamic;
}
}

// @func 0x0004ccd00
void sub_04ccd00(Character* player)
{
    auto* body = platform(player);
    if (!body) return;
    U32 state = sub_0a7f240(player);
    if (state!=0x12d842c0 && state!=0xe1939f43) return;
    auto point = player->m_boundFrame.GetLocatorWs().m_pos;
    float force = -1200.f*sub_08e41b0();
    Unk_Vec4 impulse(_mm_setr_ps(0,force,0,force));
    sub_090c2c0(body,&point,&impulse);
}

// @func 0x0004ccdd0
void sub_04ccdd0(Character* player, const Unk_Vec4& direction, float scale)
{
    auto* body = platform(player);
    if (!body) return;
    auto dir = unit(_mm_add_ps(direction.m,_mm_setr_ps(0,.25f,0,.25f)),direction.m);
    auto point = at<BoundFrame>(player,0x2490).GetLocatorWs().m_pos;
    Unk_Vec4 impulse(mul(mul(mul(dir,1000.f),scale),sub_08e41b0()));
    sub_090c2c0(body,&point,&impulse);
}

// @func 0x0004ccf20
void sub_04ccf20(Unk_Vec4 pos, Character* player, const Unk_Vec4* direction)
{
    auto* body = player->sub_07cdf20();
    if (body) {
        auto* dynamic = sub_0a6c290(body);
        if (!dynamic) return;
        auto* p = sub_0a6c2d0(body);
        if (customResponse(p)) notify(p,body,pos,direction,1.f);
        else {
            Unk_Vec4 impulse(mul(mul(direction->m,20000.f),sub_08e41b0()));
            sub_090c2c0(dynamic,&pos,&impulse);
        }
    } else if (at<U8>(player,0x1f92)) {
        auto& handle = at<Unk_ProcessHandle>(player,0x1fe0);
        auto* p = Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
        if (customResponse(p)) notify(p,nullptr,pos,direction,1.f);
    }
}

// @func 0x0004cd0e0
void sub_04cd0e0(Process* p, Unk_Vec4 pos, const Unk_Vec4* dir, float strength)
{
    if (customResponse(p)) notify(p,nullptr,pos,dir,strength);
}
