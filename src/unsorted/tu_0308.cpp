// TU 308. Debug pad commands using the primary view and a scene query.
#include "unk/game-weapon.h"
#include "unk/game-explosion.h"
#include "unk/startup.h"

Clock* sub_0a74fc0();
extern U8 g_15761d0[];
void* sub_0aa82a0(U32);
bool sub_0104e90(const Unk_Vec4*,const Unk_Vec4*,float,Unk_Vec4*);
Unk_Vec4 sub_0c6e0b0(const Unk_Vec4&);


// @func 0x00276d50
void sub_0276d50()
{
    if (!g_15761d0[0x2b] || *(float*)((U8*)sub_0a74fc0()+0x18)==0) return;
    auto* view=(U8*)sub_0aa82a0(0);
    Unk_Vec4 dir(_mm_loadu_ps((float*)(view+0x220)));
    Unk_Vec4 pos(_mm_loadu_ps((float*)(view+0x230)));
    Unk_Vec4 target(dir.m+pos.m);
    sub_0104e90(&pos,&dir,1000.f,&target);
    pos.m+=_mm_setr_ps(-0.f,-1.f,-0.f,-1.f);
    auto delta=target.m-pos.m;
    if (delta[0]*delta[0]+delta[2]*delta[2]<.0001f) dir.m=_mm_setr_ps(0,0,1,0);

    auto buttons=[](int offset) { return *((U8*)g_156a480+offset); };
    U32 amount=(buttons(0xf30)&1)?1000000:0;
    auto spawn=[&](U32 settings) {
        Unk_BulletSpawn data(nullptr,&pos,&dir,settings);
        data.m_damageA=data.m_damageB=amount;
        Unk_SpawnInfo_14ed1f0 info(0xe1a7c9ab,nullptr,nullptr,&data);
        sub_0a80bb0(&info,nullptr);
    };
    if (buttons(0xf20)&0x40) spawn(0x9e2e0076);
    if (buttons(0xf20)&0x80) spawn(0xeaef8068);
    if (buttons(0xf20)&0x10) spawn(0x2437b2b0);
    if (!(buttons(0xf20)&0x20)) return;
    if (buttons(0xf31)&2) {
        Unk_ExplosionParams params;
        params.field_00=0xd2e75025;
        params.field_10=BoundFrame(target,Unk_Binding());
        BoundFrame frame(target,Unk_Binding());
        sub_00508d0(&params,&frame,false);
    } else {
        Locator loc(pos.m,sub_0c6e0b0(dir).m);
        Unk_Vec4 zero(_mm_setzero_ps());
        sub_067afe0(0x5db3d1a5,nullptr,&loc,&target,&zero,0xdd921670,0,5.f);
    }
}
