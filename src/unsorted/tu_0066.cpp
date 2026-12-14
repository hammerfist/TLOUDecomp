// TU 66. Screen-player accessors and the stack-only construction pass.
// Reuse each known base lifetime and install the observed derived tables
// explicitly where the leaf class lives in a private translation unit.
#include "unk/level.h"
#include "unk/process-handle.h"
#include "unk/camera.h"
#include "unk/particle-tracker.h"
#include "unk/ndlib-fx.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
void sub_09b2e10();
void sub_06ed540();
void sub_06d1e70();
void sub_06ab540();
void sub_06f5860(void*);
extern void* const g_14d9de0[], *const g_14da048[], *const g_14dc4a8[];
extern void* const g_149fa70[], *const g_1479720[], *const g_147a3d0[];
void sub_07426b0(CameraControl*) asm("_ZN13CameraControlC2Ev");
class NdSimpleParticleTracker : public Process
{
public:
    NdSimpleParticleTracker() {}                                   // inlined into the factory 0x7c3f10
    virtual ~NdSimpleParticleTracker();                            // 0x7c3e00 / 0x7c3e50
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);               // +0x060 0x7c3a90 Init [N]
    virtual U32  vf_80();                                          // +0x080 0x7c3f70
    virtual void ProcessUpdate();                                  // +0x090 0x7c3d00
    virtual void vf_168(const char* pMessage);                     // +0x168 0x7c3eb0
    const char*  sub_07c3a50();

    Unk_ParticleRef m_particle;    // +0xc8 [V]
    U8              pad_d8[8];
    BoundFrame      m_frame;       // +0xe0 [V]
    U8              m_firstFrame;  // +0x140 [V] 1 from Init to the end of the first update
    U8              m_bound;       // +0x141 [V] Unk_SimpleTrackerInfo::m_bound
};



// @func 0x00061c50
Unk_ProcessHandle sub_0061c50(U32 id)
{
    switch(id) {
    case 0x27a25c5a:
    case 0xcde4b742: return Unk_GetGameIface()->vf_68(0);
    case 0x236341ed: return Unk_GetGameIface()->vf_68(1);
    default: return {};
    }
}

// @func 0x00061ca0
Process* sub_0061ca0(U32 id)
{
    auto h=sub_0061c50(id);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
namespace {
template<class T> void install(T& object,void* const* table) {
    *(void* const**)&object=table+2;
}
}

// @func 0x00061d60
void sub_0061d60()
{
    sub_09b2e10();
    sub_06ed540();
    sub_06d1e70();
    sub_06ab540();
    alignas(32) U8 semi[0x320],pivot[0x2a0];
    auto first=(CameraControl*)semi;
    sub_07426b0(first);
    install(*first,g_14d9de0);
    auto second=(CameraControl*)pivot;
    sub_07426b0(second);
    install(*second,g_14da048);
    new(pivot+0x230) BoundFrame;
    {
        SimplePhysicsObject physics;
        WaterfallEffectSpawner waterfall;
        Process annotation;
        install(annotation,g_14dc4a8);
        NdBgAnimObject background;
        NdSimpleParticleTracker simpleTracker;
        NdParticleTracker tracker;
        ProcessDynLight light;
        GodRayEmitter emitter;
        ParticleMultiSpawner particles;
        NdMultiAttachable multi;
        NdBuoyantObject buoyant;
        NdSimpleObject debris,explosive,wire;
        install(debris,g_149fa70);
        install(explosive,g_1479720);
        install(wire,g_147a3d0);
        Unk_LevelHandle handle;
        sub_07a6610(&handle,nullptr);
        sub_07a6630(&handle);
        alignas(8) U8 finalObject[0x28];
        sub_06f5860(finalObject);
    }
    second->CameraControl::~CameraControl();
    first->CameraControl::~CameraControl();
}
