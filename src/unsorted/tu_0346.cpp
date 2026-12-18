// TU 346, 0x02b80d0..0x02b8797, 11 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/camera-strafe.h"
using namespace Unk_Strafe;
extern void* vt_149db08[];
extern U8 g_1589f10[];
extern Unk_TypeRecord g_158aed8;
void* CameraControlStrafe_TypeFactory(void*,void*);
void sub_029aee0(CameraControl*);
U32 sub_0299700(void*);
ProbeFilter sub_02916c0(void*);
Unk_CameraBlend sub_0291a60(CameraControl*,const Unk_CameraStartInfo&);


// @func 0x002b80d0
void* CameraControlSwim_TypeFactory(void* a,void* p) {
    auto result=CameraControlStrafe_TypeFactory(a,p);
    at<void**>(result)=vt_149db08+2;
    return result;
}

// @func 0x002b81f0
void sub_02b81f0(void* p) { CameraControlSwim_TypeFactory(nullptr,p); }

// @func 0x002b82f0
U32 sub_02b82f0(void* p) {
    auto player=GetPlayer(indexAt(p,0xf0));
    bool photo=slot<bool>(p,0x180);
    bool active=slot<bool>(ref(player,0x1138),0x68);
    if (photo) {
        if (active && slot<U32>(ref(player,0x1138),0x1c8)==0x8d09aa12) return 0x1e52fbb1;
        return 0x9d857a56;
    }
    if (!active && !slot<bool>(player,0xb70)) return 0x727ede40;
    U32 id=slot<U32>(ref(player,0x1138),0x1c8);
    return id ? id : sub_0299700(p);
}

// @func 0x002b83b0
Unk_CameraBlend sub_02b83b0(CameraControl* p,const Unk_CameraStartInfo& info) {
    return sub_0291a60(p,info);
}

// @func 0x002b83d0
ProbeFilter sub_02b83d0(void* p) {
    auto player=GetPlayer(indexAt(p,0xf0));
    if (player) {
        auto controller=ref(player,0x1138);
        // The 0x6bbf0e20 test is reached only with a controller [V 0x2b83fe].
        if ((controller && (slot<bool>(controller,0x68) ||
                            sub_0a7f180((Process*)player,0x6bbf0e20))) ||
            slot<bool>(player,0xb70))
            return slot<ProbeFilter>(ref(player,0x1138),0x2d0);
    }
    return sub_02916c0(p);
}

// @func 0x002b8460
Locator sub_02b8460(void*,Process* player) {
    auto q=at<BoundFrame>(player,0xd0).GetLocatorWs().m_rot.m;
    auto yaw=_mm_blend_ps(_mm_setzero_ps(),q,10);
    Locator loc;
    loc.m_rot=UnkV_NormalizeOr(yaw,UnkV_Dot4(yaw,yaw),_mm_setr_ps(0,0,0,1));
    if (!sub_0a7f180(player,0x6bbf0e20) &&
        (slot<bool>(player,0xb40) || slot<bool>(player,0xb48) ||
         slot<bool>(player,0xb70) || slot<bool>(player,0xb78) ||
         slot<bool>(player,0x968) || !slot<bool>(player,0x3d8) ||
         slot<bool>(ref(player,0x1138),0x298))) {
        loc.m_pos=slot<V>(ref(player,0x1138),0x300);
    } else loc.m_pos=at<V>(player,0x1c80);
    return loc;
}

// @func 0x002b85c0
bool sub_02b85c0(void*) { return true; }

// @func 0x002b85d0
void sub_02b85d0(CameraControl* p) { sub_029aee0(p); }

// @func 0x002b8610
void sub_02b8610(CameraControl* p) { sub_029aee0(p); ::operator delete(p); }

// @func 0x002b8650
void* sub_02b8650(void*) { return g_1589f10; }

struct Unk_SwimStartInfo : Unk_CameraStartInfo {
    float offset;
    bool enabled;
    Unk_SwimStartInfo() : offset(-1),enabled(false) {}
};
static const char kSwimName[]="CameraControlSwim";

// @func 0x002b8660 sym=_GLOBAL__sub_I_tu_0346.cpp
static struct Unk_Init346 {
    Unk_Init346() {
        auto id=StringToStringId(kSwimName,true);
        sub_0beb8e0(&g_158aed8,(void*)kSwimName,id,CameraControlSwim_TypeFactory,
                    0xc000,StringToStringId("CameraControlStrafe",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158aed8,g_1520448);
    }
} s_init346;
Unk_SwimStartInfo g_158af70;
Unk_CameraConfig g_158afd0("kCameraSwim",kSwimName,&g_158af70,0x60,
                            Unk_CameraKind(2,0),Unk_CameraPriority(2));
