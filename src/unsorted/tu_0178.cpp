// TU 178, 0x0158d10..0x01594a1, 10 functions. No source path string.
// game/ai/controller inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

class Unk_1492308 : public Unk_AnimActionController {
public:
    Unk_1492308();
    ~Unk_1492308() override;
    void CtrlVf38() override;
    void UpdateStatus() override;
    bool CtrlVf60() const override;
    void sub_0158dd0(U32 id,const I32& duration);
    U32 sub_0159180();
    Unk_AnimTrack first,second;
    U32 overrideId;
    I32 expiry;
};
static_assert(sizeof(Unk_1492308)==0x60,"factory");

// @func 0x00158d10 sym=_ZN11Unk_1492308C2Ev
Unk_1492308::Unk_1492308() : overrideId(0), expiry((I32)0xc0000000)
{
    first.Clear();
    second.Set(0x2fdf49c2);
}

// @func 0x00158dd0
void Unk_1492308::sub_0158dd0(U32 id,const I32& duration)
{
    auto c=GetCharacter();
    overrideId=id;
    // Separate stores on each failing path, merged into one block only at the end [V 0x158e05, 0x158e0b].
    if (id && c) {
        if (duration>0) expiry=now(c)+duration;
        else expiry=(I32)0xc0000000;
    } else expiry=(I32)0xc0000000;
}
static void refreshTrack(void* ac,Unk_AnimSimpleLayer* layer,Unk_AnimTrack& track,Unk_1492308* owner)
{
    auto inst=sub_09b5ef0(layer);
    U32 current=inst?at<U32>(inst,0x68):0;
    if (owner) track.Set(owner->sub_0159180());
    auto resolved=sub_09f9790(ac,track);
    if (resolved.d!=current) {
        bool played=false;
        if (resolved.d && resolved.m_10) {
            Unk_AnimSimplePlayParams params;
            params.m_14=1;
            params.m_08=.2f;
            params.m_00=3;
            played=sub_09e1050(layer,resolved.d,&params);
        }
        sub_09f5120(layer, played?1.f:0.f, .2f, 3);
    }
    track=resolved;
}

// @func 0x00158e20
void Unk_1492308::CtrlVf38()
{
    auto c=GetCharacter();
    auto ac=anim(c);
    auto layer=sub_09f9d20(ac,0xd7d78739);
    if (!c || !layer) return;
    if (expiry!=(I32)0xc0000000 && now(c)>expiry) {
        overrideId=0;
        expiry=(I32)0xc0000000;
    }
    refreshTrack(ac,layer,first,this);
    if (auto other=sub_09f9d20(anim(c),0x8cb06980)) refreshTrack(ac,other,second,nullptr);
}
static bool inState(void* ac)
{
    if (!ac) return false;
    auto layer=(Unk_AnimStateLayer*)sub_09fade0(ac);
    if (!layer) return false;
    switch (sub_09cd890(layer)) {
        case 0xd7950aac: case 0xdd6c6502: case 0xe975bbd5:
        case 0x03a63797: case 0x1c1cd1e9: case 0x73c6269c: return true;
        default: return false;
    }
}

// @func 0x00159180
U32 Unk_1492308::sub_0159180()
{
    auto c=GetCharacter();
    bool recent=false;
    if (slot<bool>(c,0x738)) {
        I32 threshold=900, start=at<I32>(c,0x5b0);
        recent=!sub_0a7de20(Unk_NavCharProcess(c),&threshold,&start);
    }
    void* action=nullptr;
    bool active=false;
    if (auto ctrl=at<void*>(c,0x610)) {
        auto other=at<void*>(at<void*>(ctrl,8),0x18);
        action=slot<void*>(ctrl,0x68);
        if (other) active=slot<bool>(other,0x60);
    }
    bool state=inState(anim(c));
    bool special=action && slot<bool>(action,0x108);
    if (slot<bool>(c,0x6c0)) return 0xe2cdad37;
    if (overrideId) return overrideId;
    if (state) return 0x24488843;
    if (active) return 0x11d36b03;
    if (special) return 0x8d633f73;
    I32 index=recent ? slot<I32>(c,0x970) : (I32)sub_08682a0(c);
    auto info=at<void*>(c,0x998+index*8);
    if (!info) return 0;
    auto name=at<const char*>(info,0x18);
    return name && *name ? sub_0be8610(0xffc4eff8,name,true) : 0xe68905b4;
}

// @func 0x00159330
bool Unk_1492308::CtrlVf60() const { return false; }

// @func 0x00159340
bool sub_0159340(Unk_NavCharacter* c) { return c && inState(anim(c)); }

// @func 0x001593b0
Unk_AnimActionController* sub_01593b0() { return new Unk_1492308; }

// @func 0x00159480 sym=_ZN11Unk_1492308D2Ev


// @func 0x00159490 sym=_ZN11Unk_1492308D0Ev
Unk_1492308::~Unk_1492308() {}

// @func 0x001594a0
void Unk_1492308::UpdateStatus() {}
