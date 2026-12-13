// TU 341 CameraControlExplosionDeath. Inferred state layout from 0x2a6f40.
#pragma once
#include "unk/camera.h"
#include "unk/game-player.h"
#include "unk/gamelib-script.h"
#include "unk/ndphys.h"
#include "unk/region.h"
#include "unk/ndlib-util.h"
#include <math.h>
void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

extern U8 g_158ac88, g_158ac89;
struct Unk_DeathFilter { U64 mask,flags,field10,field18,field20; };

class CameraControlExplosionDeath : public CameraControl
{
public:
    bool locked, follow, adjust;
    BoundFrame initial,target;
    Unk_Vec4 velocity;
    float height,radius;
    U8 pad[0x18];
    CameraControlExplosionDeath() : velocity(_mm_setzero_ps()) {}
    virtual ~CameraControlExplosionDeath();
    virtual Unk_CameraBlend vf_188(const Unk_CameraStartInfo& info);
    virtual Unk_CameraLocation vf_198(const Unk_CameraLocation& loc);
    virtual Unk_CameraLocation vf_1b8(const Unk_CameraLocation& loc);
    bool sub_02a72d0(const Unk_Vec4& end);
    bool sub_02a7c40(Unk_Vec4& result,const Unk_Vec4& center,Unk_DeathFilter filter);
    inline Process* subject() { return Unk_ProcessFromHandle(field_d0.m_pRec,field_d0.m_id); }
    inline void checkRegion(Process* p) {
        auto* a=(Unk_07fde00*)sub_07e29c0((NdGameObject*)p);
        auto* b=*(Unk_07fde00**)((U8*)sub_0748060(m_screenIndex)+0xf8);
        auto check=[&](Unk_07fde00* r) {
            auto* entry=sub_07fee70(r,0xbec6d900);
            if (entry && *(U32*)((U8*)entry+8)) {
                locked=true;
                initial.sub_0a7c150(Unk_Binding());
                target.sub_0a7c150(Unk_Binding());
            }
        };
        if (a) check(a);
        if (b && !locked) check(b);
    }
};
static_assert(__builtin_offsetof(CameraControlExplosionDeath,locked)==0x1cc,"state");
static_assert(sizeof(CameraControlExplosionDeath)==0x2c0,"factory size");
