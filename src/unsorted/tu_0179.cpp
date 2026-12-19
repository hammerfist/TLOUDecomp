// TU 179, 0x01594b0..0x0159855, 7 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

class Unk_14923b0 : public Unk_AnimActionController {
public:
    ~Unk_14923b0() override;
    void CtrlVf20() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    bool sub_0159510(const Unk_Vec4& target);
    AnimAction action;
};
static_assert(sizeof(Unk_14923b0)==0x38,"factory");

// @func 0x001594b0
void Unk_14923b0::CtrlVf20() { action.Reset(); }

// @func 0x001594c0
void Unk_14923b0::UpdateStatus()
{
    auto c=GetCharacter();
    if (c) if (auto ac=anim(c)) action.Update(ac);
}

// @func 0x00159500
bool Unk_14923b0::CtrlVf60() const { return action.m_1c==1; }

// @func 0x00159510
bool Unk_14923b0::sub_0159510(const Unk_Vec4& target)
{
    auto c=GetCharacter();
    auto ac=anim(c);
    sub_09f9630(ac);
    BoundFrame frame(at<BoundFrame>(c,0xd0));
    auto forward=axisZ(frame.GetLocatorWs().m_rot.m);
    auto right=axisX(frame.GetLocatorWs().m_rot.m);
    auto direction=unit(target.m-frame.GetLocatorWs().m_pos.m,forward);
    float angle=wrap(atan2f(dot(direction,right),dot(direction,forward))*57.29578f);
    U32 id=angle<45 && angle>-45 ? 0x0906796c : angle>=45 ? 0x47dde4a7 : 0x2fba28ba;
    if (!sub_09f99e0(ac,id)) return false;
    sub_0107320(Unk_NavCharProcess(c),id,0,0,false);
    action.sub_09c80f0(ac,0x050a67d9,0,nullptr,false,false,.4f,.4f,1,2,0);
    return true;
}

// @func 0x00159800
Unk_AnimActionController* sub_0159800() { return new Unk_14923b0; }

// @func 0x00159840 sym=_ZN11Unk_14923b0D2Ev


// @func 0x00159850 sym=_ZN11Unk_14923b0D0Ev
Unk_14923b0::~Unk_14923b0() {}
