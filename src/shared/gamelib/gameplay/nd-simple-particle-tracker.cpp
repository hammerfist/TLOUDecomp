// nd-simple-particle-tracker.cpp
//
// TU 803, 9 functions, 0x007c3a50 .. 0x007c3ff5.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-simple-particle-tracker.cpp
//
// What it is: NdSimpleParticleTracker, a Process that spawns one particle effect at a
// locator, optionally bound to a rigid body, and keeps moving it there (unbound case)
// until the effect dies.  The spawn info at +0x28 is Unk_SimpleTrackerInfo below.
//
// Names with image evidence: NdSimpleParticleTracker, Process (registration strings);
// Init (assert function name in 0x7c3a90); m_particleOwner (assert text
// 'pInfo->m_particleOwner.HandleValid()').  The DB names ($TypeFactory, destructors) are
// kept.  Everything else is sub_/INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId
#include "unk/startup.h"        // sub_0c84a70
#include "unk/bound-frame.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

void sub_0a7f2f0(Process* p, const char* fmt, ...);   // formatted process error
void MsgSetThreadChannel(I32 channel);
extern "C" int snprintf(char* buf, size_t n, const char* fmt, ...);

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-simple-particle-tracker.cpp";

// Spawn description passed at spawn info +0x28 [V offsets, I names].
struct Unk_SimpleTrackerInfo
{
    StringId32      m_groupId;          // +0x00 particle group
    U32             pad_04[3];
    Locator         m_loc;              // +0x10
    Unk_EffHandle   m_particleOwner;    // +0x30 [N assert text] must be valid
    RigidBodyHandle m_body;             // +0x40
    U8              m_bound;            // +0x50 bind the frame to m_body (do not move the effect)
};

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

Unk_TypeRecord g_16457a0;
U8   g_1645770;        // debug: refresh the name buffer every update [I]
// Q14: The debug-name buffer is private to this tracker and addressed directly.
static char g_1645780[0x20];  // name buffer ("%u" of the process id)

static inline bool Unk_ParticleAlive(const Unk_ParticleRef& r)
{
    return r.m_p && r.m_gen && *(U32**)r.m_p && **(U32**)r.m_p == r.m_gen;
}

// @func 0x007c3a50
// INFERRED: debug name, the process id as text in a static buffer.
const char* NdSimpleParticleTracker::sub_07c3a50()
{
    snprintf(g_1645780, 0x1f, "%u", field_8c);
    return g_1645780;
}

// @func 0x007c3a90
// Init [N]: spawn the effect at the info's locator (bound to its body when m_bound).
I32 NdSimpleParticleTracker::vf_60(Unk_ProcessSpawnInfo* pSpawn)
{
    I32 rc = Process::vf_60(pSpawn);
    if (rc > 0)
        return rc;
    ChangeParentProcess(g_1769bb0.field_110);
    m_firstFrame = 1;
    const Unk_SimpleTrackerInfo* pInfo = *(const Unk_SimpleTrackerInfo* const*)((const U8*)pSpawn + 0x28);
    RECON_ASSERT(pInfo, "pInfo", kFile, "Init", 0x25);
    const Unk_EffHandle& owner = pInfo->m_particleOwner;
    RECON_ASSERT(owner.m_pRec && owner.m_id && owner.m_pRec->m_pProcess &&
                     owner.m_pRec->m_pProcess->field_8c == owner.m_id,
                 "pInfo->m_particleOwner.HandleValid()", kFile, "Init", 0x27);
    // Q14: Guard the process ID load with the record test.
    if (owner.m_pRec)
        Unk_ProcessFromHandle(owner.m_pRec, owner.m_id);   // result unused (access hooks only)
    const RigidBody* body = pInfo->m_body.ToBody();
    m_bound = pInfo->m_bound;
    m_frame = BoundFrame(pInfo->m_loc, Unk_Binding(body));
    if (m_bound) {
        m_particle = sub_08cffe0(g_16970f0, &m_frame, pInfo->m_groupId, NULL, 0, kFile, 0x30);
    } else {
        BoundFrame frame(pInfo->m_loc, Unk_Binding());
        m_particle = sub_08cffe0(g_16970f0, &frame, pInfo->m_groupId, NULL, 0, kFile, 0x35);
    }
    if (m_particle.m_p && m_particle.m_gen)
        return 0;
    sub_0a7f2f0(this, "NdSimpleParticleTracker: Unable to find particle group '%s'.\n", "");
    return 0xcf10003;
}

// @func 0x007c3d00
// INFERRED: move the unbound effect to the frame; die once the effect is gone (not on
// the first frame).
void NdSimpleParticleTracker::ProcessUpdate()
{
    bool bound;
    if (Unk_ParticleAlive(m_particle)) {
        bound = m_bound;
    } else {
        if (!m_firstFrame) {
            sub_0a7f5b0(this);
            m_firstFrame = 0;
            return;
        }
        bound = m_bound;
    }
    if (!bound) {
        const Unk_Vec4 pos = m_frame.GetLocatorWs().m_pos;
        const Unk_Vec4 rot = m_frame.GetLocatorWs().m_rot;
        sub_08cf040(g_16970f0, &m_particle, pos, rot);
    }
    if (g_1645770) {
        m_frame.GetLocatorWs();
        sub_07c3a50();
    }
    m_firstFrame = 0;
}

// @func 0x007c3e00
// @func 0x007c3e50 sym=_ZN23NdSimpleParticleTrackerD0Ev
NdSimpleParticleTracker::~NdSimpleParticleTracker()
{
    sub_08ce0a0(g_16970f0, &m_particle, false);
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
}

// @func 0x007c3eb0
void NdSimpleParticleTracker::vf_168(const char* pMessage)
{
    if (g_16970f0[0xf78]) {
        m_frame.GetLocatorWs();
        MsgSetThreadChannel(6);
        sub_0c84a70(pMessage);
    }
    sub_0a7f5b0(this);
}

// @func 0x007c3f10 sym=_ZL31NdSimpleParticleTracker_FactoryPvS_
static void* NdSimpleParticleTracker_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        // operator new(0x160) at 0x7c3f1e: the process is larger than sizeof(NdSimpleParticleTracker) as declared.
        b = operator new(0x160);
    return new (b) NdSimpleParticleTracker();
}

// @func 0x007c3f70
U32 NdSimpleParticleTracker::vf_80()
{
    return 0;
}

// @func 0x007c3f80 sym=_GLOBAL__sub_I_nd_simple_particle_tracker.cpp
static void RegisterTypes()
{
    static const char kName[] = "NdSimpleParticleTracker";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16457a0, (void*)kName, id, NdSimpleParticleTracker_Factory, 0x400,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16457a0, g_1520448);
}
static struct Unk_Init803 { Unk_Init803() { RegisterTypes(); } } s_init803;
