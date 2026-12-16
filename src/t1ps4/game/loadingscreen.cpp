// t1ps4/src/game/loadingscreen.cpp (TU 80, 0x746a0..0x74a21, 6 functions; 6 reconstructed).
// Reconstruction by opus55-nav-1.  Path from the source-file string passed by 0x74730.
//
// Loading-screen state: an enable flag and a small state machine (0..5) updated every
// frame by 0x74730 (a jump table over states 0..4 that
// spawns and fades an effect via 0x16970f0 using settings looked up by id 0x299caa9c).
// Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/loading-screen-state.h"

// @func 0x000746a0
int32_t sub_00746a0()
{
    return 0;
}

// @func 0x000746b0
Unk_LoadingScreen::Unk_LoadingScreen()
{
    m_enabled = false;
    field_01 = false;
    field_04 = 0;
    field_08 = 0;
    m_state = 5;
    m_frame = (int32_t)0xc0000000;
    field_1c = 0;
    m_spawned = false;
    m_hEffect = 0;
    field_30 = 0;
}

// @func 0x000746f0
// Callers sub_0377930, sub_06474d0, sub_0647740, sub_0648290, sub_064e2d0.
void Unk_LoadingScreen::SetEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    int32_t state = 0;
    if (!enabled)
        state = !m_state ? 4 : 3;   // Q14: negated test orders the cmov constants as the original
    m_state = state;
    m_frame = (int32_t)0xc0000000;
}

// @func 0x00074720
void sub_0074720()
{
}

#include "unk/game-object.h"
#include "unk/startup.h"
void* LookupPointerOrDefault(U32,void*);
void sub_08cd610(void*,bool);
// ModulePool is private to module-pool.cpp, use its member entry points.
bool ready80(void*,U32) asm("_ZNK10ModulePool11sub_08c2f90Ej");
void retain80(void*,U32) asm("_ZN10ModulePool11sub_08c2fd0Ej");
void release80(void*,U32) asm("_ZN10ModulePool11sub_08c3070Ej");

// @func 0x00074730
void Unk_LoadingScreen::sub_0074730()
{
    struct Settings {U32 module,effect;float delay,fade,z;};
    auto cfg=(Settings*)LookupPointerOrDefault(0x299caa9c,nullptr);
    if(!cfg || U32(m_state)>4) return;
    I32 frame=*(I32*)((U8*)g_156a480+0x130);
    float now=frame/300.f;
    auto pool=g_16970f0+0x48;
    bool valid=cfg->module && cfg->effect;
    Unk_ParticleRef ref;
    ref.m_p=(void*)m_hEffect;
    ref.m_gen=field_30;
    switch(m_state) {
    case 0:
        if(m_spawned) {
            sub_08ce0a0(g_16970f0,&ref,true);
            m_hEffect=field_30=0;
            release80(pool,cfg->module);
        }
        sub_08cd610(g_16970f0,false);
        if(valid) retain80(pool,cfg->module);
        m_time=now+cfg->delay;
        m_spawned=true;
        m_state=1;
        break;
    case 1:
        if(!(m_time-now<0)) return;
        if(valid) {
            if(!ready80(pool,cfg->module)) return;
            Locator loc(_mm_setr_ps(0,0,cfg->z,0),_mm_setr_ps(0,0,0,1));
            Unk_Binding binding;
            BoundFrame bound(loc,binding);
            ref=sub_08cffe0(g_16970f0,&bound,cfg->effect,nullptr,0,
                "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/loadingscreen.cpp",265);
            m_hEffect=(U64)ref.m_p;
            field_30=ref.m_gen;
        }
        m_state=2;
        break;
    case 3:
        if(valid) sub_08ce0a0(g_16970f0,&ref,true);
        m_time=now+cfg->fade;
        m_state=4;
        break;
    case 4:
        if(!(m_time-now<0)) {
            float alpha=(m_time-now)/cfg->fade;
            sub_08ce1a0(g_16970f0,&ref,0x5fb1272c,!(alpha<=1)?1:alpha>=0?alpha:0);
            return;
        }
        release80(pool,cfg->module);
        m_spawned=false;
        m_hEffect=field_30=0;
        m_state=5;
        break;
    default: return;
    }
    m_frame=frame;
}

// @func 0x00074a20
void sub_0074a20()
{
}
