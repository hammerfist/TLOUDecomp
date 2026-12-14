// TU 229, 0x01d2410..0x01d26ed, 1 functions. No source path string.
// game/ai/component inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

struct Unk_PhaseInfo {
    float begin, end;
    struct Window { float start, stop; } windows[2];
};

// @func 0x001d2410
bool sub_01d2410(NdGameObject* obj,const U32* data,Unk_PhaseInfo* out)
{
    auto entry=sub_09f99e0(anim(obj),data[0]);
    if (!entry || !at<void*>(entry,0x28)) return false;
    auto& clip=at<Unk_9f99e0_Clip*>(entry,0x28);
    *out={0,*(const float*)(data+4),{{0,0},{.75f,.9f}}};
    float first=1,last=0,low=1,high=0;
    auto events=at<void*>(entry,0x48);
    for (U32 i=0;events && i<at<U32>(events,4);i++) {
        auto event=at<U8*>(events,8)+24*i;
        U32 id=sub_0a0c2a0(event);
        auto phase=[&]{ return sub_09dc530(clip,sub_0a0c2b0(event)); };
        switch (id) {
        case 0xf472f811: {
            float p=phase();
            if (p<low) low=p;
            if (p>high) high=p;
            break;
        }
        case 0x63cb10d9: last=phase(); break;
        case 0x3fbc0302: first=phase(); break;
        case 0xe93e6bf3:
        case 0x1379cc87: {
            auto& w=out->windows[id==0x1379cc87];
            w.start=phase();
            auto param=sub_0a0c330(event,0x7aecd810);
            w.stop=w.start+sub_09dc570(clip,param?sub_09d4630(param):.2f);
            break;
        }
        }
    }
    low-=sub_09dc570(clip,.25f);
    out->begin=first<low?first:low;
    out->end=last>high?last:high;
    return true;
}
