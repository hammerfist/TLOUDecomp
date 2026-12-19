// TU 200, 0x01951b0..0x01956a5, 9 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

extern U8 g_15761d0[];

class Unk_1494798 : public Unk_AnimActionController {
public:
    Unk_1494798();
    ~Unk_1494798() override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    void CtrlVf20() override;
    virtual bool vf_90(U32 id);
    AnimAction action;
    I32 lastTick;
    Unk_AnimTrack track;
    U8 token;
    static constexpr U32 layerId=0x8a0d59ee;
};
static_assert(sizeof(Unk_1494798)==0x68,"factory");

// @func 0x001951b0 sym=_ZN11Unk_1494798C2Ev
Unk_1494798::Unk_1494798() : lastTick(0x70000000),token(0)
{
    track.Set(layerId);
}

// @func 0x00195240
bool Unk_1494798::vf_90(U32 id)
{
    auto c=GetCharacter();
    if (!c) return false;
    sub_0107320(Unk_NavCharProcess(c),id,0,0,false);
    action.sub_09c80f0(anim(c),0xd831fe14,0,&at<BoundFrame>(c,0xd0),false,false,.4f,.4f,1,2,0);
    return true;
}

// @func 0x001952e0
void Unk_1494798::CtrlVf38()
{
    auto c=GetCharacter();
    auto ac=anim(c);
    U32 state=0;
    if (auto sl=sub_09fad80(ac)) {
        if (auto current=sub_09fbd50(sl)) state=current->sub_09e2b40();
    }
    auto layer=sub_09f9d20(ac,layerId);
    if (!layer) return;
    auto clock=at<void*>(c,0xb0);
    track=sub_09f9790(ac,track);
    auto target=track.m_10;
    auto instance=sub_09b5ef0(layer);
    auto fade=sub_09c6e50((AnimLayer*)layer);
    auto playing=instance ? at<void*>(instance,0x60) : nullptr;
    I32 delay=I32(at<float>(g_15761d0,0x238)*300);
    bool eligible=state==0x5d2424dc && target;
    if (I32(at<U32>(clock,0x10)-U32(lastTick))>=delay && eligible) {
        if (playing==target) return;
        Unk_AnimSimplePlayParams params;
        params.m_14=1;
        params.m_08=at<float>(g_15761d0,0x23c);
        params.m_00=g_15761d0[0x240];
        params.m_04=sub_0104b10();
        if (sub_09e1050(layer,layerId,&params)) {
            token=at<U8>(sub_09b5ef0(layer),0x9b);
            sub_09f5120((AnimLayer*)layer, 1, at<float>(g_15761d0,0x23c), g_15761d0[0x240]);
            return;
        }
        token=0;
        sub_09f5120((AnimLayer*)layer, 0, at<float>(g_15761d0,0x244), g_15761d0[0x248]);
        return;
    }
    if (!eligible) lastTick=now(c);
    if ((instance && at<U8>(instance,0x9b)==token) || fade>=1) {
        sub_09f5120((AnimLayer*)layer, 0, at<float>(g_15761d0,0x244), g_15761d0[0x248]);
        token=0;
    }
}

// @func 0x001955a0
void Unk_1494798::UpdateStatus()
{
    // Q14: the anim control is taken into a local before the member call, as in the image.
    auto ac=anim(GetCharacter());
    action.Update(ac);
}

// @func 0x001955d0
bool Unk_1494798::CtrlVf60() const { return action.m_1c==1; }

// @func 0x001955e0
void Unk_1494798::CtrlVf20() { action.Reset(); }

// @func 0x001955f0
Unk_AnimActionController* sub_01955f0() { return new Unk_1494798; }

// @func 0x00195690 sym=_ZN11Unk_1494798D2Ev


// @func 0x001956a0 sym=_ZN11Unk_1494798D0Ev
Unk_1494798::~Unk_1494798() {}
