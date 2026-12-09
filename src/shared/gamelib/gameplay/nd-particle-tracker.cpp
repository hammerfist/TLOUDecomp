// nd-particle-tracker.cpp
//
// TU 802, 22 functions, 0x007c29b0 .. 0x007c3a4b.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-particle-tracker.cpp
//
// What it is: NdParticleTracker, a Process (not locatable) that keeps one particle effect
// glued to a game object (attach point / joint) or to a fixed frame.  It is spawned from
// an effect description (Unk_EffInfo, TU 786) passed in the spawn info at +0x28; only the
// tracker type 0x68a84033 is handled.  One state, "Active".
//
// Names with image evidence: NdParticleTracker, Process, Active (registration strings,
// 0x7c39a0); GetAttachLocator (assert function name and the message prefix
// 'NdParticleTracker::GetAttachLocator()').  The DB names ($TypeFactory, $StateFactory,
// destructors) are kept.  Everything else is sub_/INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, BoxedValue
#include "unk/startup.h"        // g_1524a70, sub_0c84a70
#include "unk/state-script.h"   // Unk_SsAction, Notify
#include "unk/gamelib-script.h" // sub_0a053b0, sub_09f6a80
#include "unk/simd-vec.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// Outside the batch (roles [I]).
void     sub_0a7f2f0(Process* p, const char* fmt, ...);   // formatted process error (passes the text to vf_168)
bool     sub_0a7f180(Process* p, StringId32 id);
I32      sub_07e1360(NdGameObject* p);                    // object state; 3 = gone [I]
void*    sub_07e3df0(NdGameObject* p);                    // attach system
Locator  GetLocator(void* pAttachSystem, U8 index);       // 0xa05520 (DB name)
I16      sub_09c78a0(void* pSkel, StringId32 joint);      // joint index, < 0 if missing
void     MsgSetThreadChannel(I32 channel);
// sub_0c6f700 (TU 1490, returns a random float in xmm0) is declared in unk/memory.h; the result is unused here.
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern const U8 g_115ae20;                                // invalid attach index (rodata)
extern const Unk_Vec4 g_111ea60;                          // identity quaternion
extern const Unk_Vec4 g_111eaa0;                          // identity quaternion (second copy)

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-particle-tracker.cpp";

class NdParticleTracker : public Process
{
public:
    NdParticleTracker() { sub_076e9c0(&m_action); }   // inlined into the factory 0x7c36d0 [V]
    virtual ~NdParticleTracker();                                 // 0x7c3940 / 0x7c3950
    virtual void vf_58();                                         // +0x058 0x7c3930 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);              // +0x060 0x7c2b80 Init
    virtual void vf_78(Unk_Event* pEvent);                        // +0x078 0x7c3600
    virtual U32  vf_80();                                         // +0x080 0x7c3650
    virtual void vf_158();                                        // +0x158 0x7c29b0 OnKillProcess
    virtual void vf_168(const char* pMessage);                    // +0x168 0x7c3660
    virtual void vf_180(const BoundFrame* pFrame);                // +0x180 0x7c2a60 spawn the effect at a frame [I]
    class Active;

    static Locator GetAttachLocator(NdGameObject* pGameObj, StringId32 joint, StringId32 attachPoint);
    void sub_07c2a10();
    void sub_07c2ab0(const Locator& loc);
    void sub_07c2f50(Locator* pOut);
    void sub_07c32b0();
    void sub_07c36a0(Process* pTarget);

    // Fields [V] (factory 0x7c36d0, Init 0x7c2b80); names [I].  Process dsize 0xc8.
    StringId32       m_type;          // +0xc8 Unk_EffInfo field_04; only 0x68a84033 is handled
    StringId32       m_groupId;       // +0xcc particle group (Unk_EffInfo field_08)
    Unk_EffHandle    m_hTarget;       // +0xd0 object followed (Unk_EffInfo m_hTarget)
    StringId32       m_attachPoint;   // +0xe0 position from this attach point ... (EffInfo +0x6c)
    StringId32       m_posJoint;      // +0xe4 ... or this joint (EffInfo +0x68)
    StringId32       m_rotJoint;      // +0xe8 rotation from this joint (EffInfo +0x70)
    float            field_ec;        // +0xec EffInfo +0x50
    U32              m_levelStamp;    // +0xf0 particle manager +0xf0c when spawned
    U32              pad_f4;
    Unk_ParticleRef  m_particle;      // +0xf8
    Unk_EffHandle    m_hParent;       // +0x108 owner passed to the particle manager (EffInfo field_108 process)
    Locator          m_loc;           // +0x120 last computed world locator
    Unk_EffHandle    field_140;       // +0x140 cleared by the constructor only
    BoundFrame       m_frame;         // +0x150 fallback frame (EffInfo m_frame)
    U8               m_flags;         // +0x1b0 bit 0: kill flag passed to the manager (EffInfo +0x5a)
    U8               pad_1b1[3];
    float            m_time;          // +0x1b4 seconds alive
    U8               m_dieWithTarget; // +0x1b8 EffInfo +0x5b
    U8               pad_1b9[7];
    Unk_EffInfo      m_info;          // +0x1c0 copy of the description; +0x90/+0x94 rotation modes, +0xa0 offset, +0xb0 rotation, +0x54 duration
    Unk_SsAction     m_action;        // +0x350 notified 0x2f18b82d after the first spawn
};

class NdParticleTracker::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();                                            // 0x7c3970 / 0x7c3980
    virtual void OnEvent(Unk_Event* pEvent);                      // +0x10 0x7c3790
    virtual void Update();                                        // +0x28 0x7c3840
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

Unk_TypeRecord  g_16456c0;
Unk_StateRecord g_1645750;

static inline NdGameObject* Unk_Resolve(const Unk_EffHandle& h)
{
    return (NdGameObject*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}
static inline bool Unk_ParticleAlive(const Unk_ParticleRef& r)
{
    return r.m_p && r.m_gen && *(U32**)r.m_p && **(U32**)r.m_p == r.m_gen;
}

// @func 0x007c29b0
// OnKillProcess: kill the effect, cancel the action, then the base.
void NdParticleTracker::vf_158()
{
    sub_08ce0a0(g_16970f0, &m_particle, m_flags & 1);
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
    sub_076ec60(&m_action);
    Process::vf_158();
}

// @func 0x007c2a10
// INFERRED: kill the effect.
void NdParticleTracker::sub_07c2a10()
{
    sub_08ce0a0(g_16970f0, &m_particle, m_flags & 1);
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
}

// @func 0x007c2a60
void NdParticleTracker::vf_180(const BoundFrame* pFrame)
{
    m_particle = sub_08cffe0(g_16970f0, pFrame, m_groupId, m_hParent.m_pRec, m_hParent.m_id, kFile, 0x45);
}

// @func 0x007c2ab0
// INFERRED: spawn the effect at a world locator; kill the tracker when the group is unknown.
void NdParticleTracker::sub_07c2ab0(const Locator& loc)
{
    m_levelStamp = *(const U16*)(g_16970f0 + 0xf0c);
    if (!m_groupId) {
        sub_0a7f2f0(this, "NdParticleTracker: Unable to find particle group NULL.\n");
        m_particle.m_p = NULL;
        m_particle.m_gen = 0;
        return;
    }
    Unk_Binding bind;
    BoundFrame frame(loc, bind);
    vf_180(&frame);
    if (!m_particle.m_p || !m_particle.m_gen) {
        sub_0a7f2f0(this, "NdParticleTracker: Unable to find particle group '%s'.\n", "");
        sub_0a7f5b0(this);
    }
}

// @func 0x007c2b80
// Init: copy the effect description (spawn info +0x28), resolve owner / target, spawn.
I32 NdParticleTracker::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = Process::vf_60(pInfo);
    if (rc > 0)
        return rc;
    const Unk_EffInfo* e = *(const Unk_EffInfo* const*)((const U8*)pInfo + 0x28);
    m_info = *e;
    Process* parent = (Process*)m_info.field_108;
    m_hParent.m_pRec = parent ? parent->m_pHandle : NULL;
    m_hParent.m_id = parent ? parent->field_8c : 0;
    m_groupId = e->field_08;
    if (!m_groupId) {
        sub_0a7f2f0(this, "NdParticleTracker Error: NULL particle group!");
        return 0xcf10002;
    }
    m_hTarget.m_id = e->m_hTarget.m_id;
    m_hTarget.m_pRec = e->m_hTarget.m_pRec;
    m_attachPoint = *(const U32*)((const U8*)e + 0x6c);
    m_posJoint = e->field_68;
    m_rotJoint = *(const U32*)((const U8*)e + 0x70);
    m_levelStamp = 0;
    m_particle.m_p = NULL;
    m_particle.m_gen = 0;
    field_ec = e->field_50;
    m_action.m_pProcessRec = m_pHandle;
    m_action.m_processId = field_8c;
    Process* waiter = *(Process* const*)((const U8*)e + 0x170);
    sub_076ea40(&m_action, waiter ? waiter->m_pHandle : NULL, waiter ? waiter->field_8c : 0, 0);
    m_frame = e->m_frame;
    m_flags = (m_flags & ~1) | ((const U8*)e)[0x5a];
    m_dieWithTarget = ((const U8*)e)[0x5b];
    m_time = 0.0f;
    if (Process* target = Unk_ProcessFromHandle(e->m_hTarget.m_pRec, e->m_hTarget.m_id))
        sub_0a7f3f0(this, target->m_pLevel);
    if (e->field_04 != 0x68a84033) {
        sub_0a7f2f0(this, "NdParticleTracker: unknown type\n");
        sub_0a7f5b0(this);
        return 0xcf10002;
    }
    m_type = 0x68a84033;
    sub_07c2f50(&m_loc);
    sub_07c2ab0(m_loc);
    Notify(&m_action, 0x2f18b82d);
    return 0;
}

static inline __m128 Unk_PickRot(U32 mode, __m128 attachRot, __m128 jointRot, __m128 objRot)
{
    if (mode == 0)
        return g_111ea60.m;
    if (mode == 1)
        return jointRot;
    if (mode == 3)
        return objRot;
    return attachRot;
}

// Rotate v by the unit quaternion q.
static inline __m128 Unk_QuatRotate(__m128 q, __m128 v)
{
    const __m128 t = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_mul_ps(_mm_permute_ps(q, 9), v));
    const __m128 t9 = _mm_permute_ps(t, 9);
    __m128 c = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(t9, 9)), _mm_mul_ps(q, t9));
    c = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), t9), _mm_permute_ps(c, 9));
    return _mm_add_ps(v, _mm_add_ps(c, c));
}

static inline __m128 Unk_QuatMul(__m128 a, __m128 b)
{
    const __m128 na = _mm_sub_ps(_mm_setzero_ps(), a);
    __m128 r = _mm_add_ps(_mm_mul_ps(a, UnkV_Splat3(b)), _mm_setzero_ps());
    r = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a, na, 0x1b), UnkV_Splat0(b)), r);
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(b), _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(na, a, 9)), 1))), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(b), _mm_permute_ps(_mm_blend_ps(na, a, 0xa), 0xb1)), r);
}

// @func 0x007c2f50
// INFERRED: world locator of the effect.  With a live target: its world locator, or the
// attach point / joint positions when set; otherwise the fallback frame.  Then the
// description's offset (rotated by rotation mode +0x90) and rotation (after mode +0x94).
void NdParticleTracker::sub_07c2f50(Locator* pOut)
{
    __m128 pos, attachRot, jointRot, objRot;
    Locator parentLoc;
    if (NdGameObject* target = Unk_Resolve(m_hTarget)) {
        const Locator ws = target->m_boundFrame.GetLocatorWs();
        objRot = ws.m_rot.m;
        if (m_attachPoint | m_posJoint) {
            const Locator a = GetAttachLocator(target, m_posJoint, m_attachPoint);
            const Locator j = GetAttachLocator(target, m_rotJoint, 0);
            pos = a.m_pos.m;
            attachRot = a.m_rot.m;
            jointRot = j.m_rot.m;
        } else {
            pos = ws.m_pos.m;
            attachRot = jointRot = ws.m_rot.m;
        }
        if (!target->vf_2e8((U64)&parentLoc))   // UNRESOLVED: vf_2e8 fills a Locator (result unused)
            parentLoc = ws;
    } else {
        const Locator ws = m_frame.GetLocatorWs();
        pos = ws.m_pos.m;
        attachRot = jointRot = objRot = ws.m_rot.m;
        parentLoc = ws;
    }
    const U32 posMode = *(const U32*)((const U8*)&m_info + 0x90);
    const U32 rotMode = *(const U32*)((const U8*)&m_info + 0x94);
    const __m128 qPos = Unk_PickRot(posMode, attachRot, jointRot, objRot);
    const __m128 qRot = Unk_PickRot(rotMode, attachRot, jointRot, objRot);
    const __m128 offset = *(const __m128*)((const U8*)&m_info + 0xa0);
    pOut->m_pos = _mm_add_ps(pos, Unk_QuatRotate(qPos, offset));
    pOut->m_rot = UnkV_NormalizeOr(Unk_QuatMul(qRot, m_info.m_rot.m), _mm_setzero_ps(), g_111ea60.m);
}

// @func 0x007c32b0
// INFERRED: per-frame update of type 0x68a84033: recompute the locator, respawn after a
// particle-manager reset, die with the target, move the effect while within its duration.
void NdParticleTracker::sub_07c32b0()
{
    sub_07c2f50(&m_loc);
    if (m_levelStamp != *(const U16*)(g_16970f0 + 0xf0c)) {
        sub_08ce0a0(g_16970f0, &m_particle, m_flags & 1);
        m_particle.m_p = NULL;
        m_particle.m_gen = 0;
        sub_07c2ab0(m_loc);
    }
    if (m_dieWithTarget) {
        if (NdGameObject* target = Unk_Resolve(m_hTarget))
            if (sub_07e1360(target) == 3)
                sub_0a7f5b0(this);
    }
    const Unk_Vec4 pos = m_loc.m_pos;
    const Unk_Vec4 rot = m_loc.m_rot;
    if (Unk_ParticleAlive(m_particle)) {
        const float duration = m_info.field_54;
        if (duration == -1.0f || duration > m_time)
            sub_08cf040(g_16970f0, &m_particle, pos, rot);
    } else if (!((const U8*)g_1524a70.field_00)[0x33c8]) {
        sub_0a7f5b0(this);
    }
}

// @func 0x007c3460
// GetAttachLocator [N].  Attach point first, then joint; leaves *out untouched when both are 0.
Locator NdParticleTracker::GetAttachLocator(NdGameObject* pGameObj, StringId32 joint, StringId32 attachPoint)
{
    Locator out;
    RECON_ASSERT(pGameObj, "pGameObj", kFile, "GetAttachLocator", 0xdb);
    if (attachPoint) {
        U8 index = g_115ae20;
        if (sub_0a053b0(sub_07e3df0(pGameObj), &index, attachPoint)) {
            out = GetLocator(sub_07e3df0(pGameObj), index);
        } else {
            MsgSetThreadChannel(6);
            sub_0c84a70("NdParticleTracker: Failed finding attach point '%s'\n", "");
            out.m_pos = _mm_setzero_ps();
            out.m_rot = g_111eaa0;
        }
    } else if (joint) {
        U8* skel = (U8*)sub_07dcab0(pGameObj);
        const I16 idx = sub_09c78a0(skel, joint);
        if (idx >= 0) {
            out = *sub_09f6a80(skel + 0x28, idx);
        } else {
            out = *sub_09f6a80(skel + 0x28, 0);
            char buf[0x80];
            sprintf(buf, "Failed finding joint '%s'\n", "");
            MsgSetThreadChannel(6);
            sub_0c84a70("NdParticleTracker::GetAttachLocator(): %s\n", buf);
            sub_0c6f700();
        }
    }
    return out;
}

// @func 0x007c3600
void NdParticleTracker::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message != 0xe31ee130) {
        Process::vf_78(pEvent);
        return;
    }
    if (!sub_0a7f180(this, 0xc82fa912))
        sub_0a7f5b0(this);
}

// @func 0x007c3650
U32 NdParticleTracker::vf_80()
{
    return 0x40;
}

// @func 0x007c3660
void NdParticleTracker::vf_168(const char* pMessage)
{
    if (g_16970f0[0xf78]) {
        MsgSetThreadChannel(6);
        sub_0c84a70(pMessage);
    }
    sub_0a7f5b0(this);
}

// @func 0x007c36a0
// INFERRED: set the followed object.
void NdParticleTracker::sub_07c36a0(Process* pTarget)
{
    m_hTarget.m_pRec = pTarget ? pTarget->m_pHandle : NULL;
    m_hTarget.m_id = pTarget ? pTarget->field_8c : 0;
}

// @func 0x007c36d0 sym=_ZL25NdParticleTracker_FactoryPvS_
static void* NdParticleTracker_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(NdParticleTracker));
    return new (b) NdParticleTracker();
}

// @func 0x007c3790
// Active event handler: 0xe31ee130 kills the effect; 0x9a4b9490 (param 0: an Unk_EffInfo)
// stops this tracker when the description matches (type, group, +0x64).
void NdParticleTracker::Active::OnEvent(Unk_Event* pEvent)
{
    NdParticleTracker* self = (NdParticleTracker*)m_pOwner;
    if (pEvent->m_message == 0xe31ee130) {
        sub_08ce0a0(g_16970f0, &self->m_particle, true);
        return;
    }
    if (pEvent->m_message != 0x9a4b9490)
        return;
    const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    const Unk_EffInfo* e = (const Unk_EffInfo*)Unk_AsBoxed(v)->GetPointer();
    if (!e || !e->field_08)
        return;
    const U32 key = *(const U32*)((const U8*)&self->m_info + 0x64);
    const bool other = key ? key != *(const U32*)((const U8*)e + 0x64) : false;
    if (self->m_type != e->field_04)
        return;
    if (other || self->m_groupId != e->field_08)
        return;
    if (((const U8*)e)[0x5a])
        sub_08ce0a0(g_16970f0, &self->m_particle, true);
    else
        sub_0a7f5b0(self);
}

// @func 0x007c3840
void NdParticleTracker::Active::Update()
{
    NdParticleTracker* self = (NdParticleTracker*)m_pOwner;
    self->m_time += self->field_b0->m_deltaTime;
    Unk_Resolve(self->m_hTarget);   // result unused (access hooks only)
    if (self->m_type == 0x68a84033)
        self->sub_07c32b0();
}

// @func 0x007c3900
Unk_ProcessStateObj* NdParticleTracker::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007c3930
void NdParticleTracker::vf_58()
{
    sub_0a802a0(this, &g_1645750);
}

// @func 0x007c3940
// @func 0x007c3950 sym=_ZN17NdParticleTrackerD0Ev
NdParticleTracker::~NdParticleTracker()
{
}

// @func 0x007c3970
// @func 0x007c3980 sym=_ZN17NdParticleTracker6ActiveD0Ev
NdParticleTracker::Active::~Active()
{
}

// @func 0x007c39a0 sym=_GLOBAL__sub_I_nd_particle_tracker.cpp
static void RegisterTypes()
{
    static const char kName[] = "NdParticleTracker";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16456c0, (void*)kName, id, NdParticleTracker_Factory, 0x8000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16456c0, g_1520448);
    sub_001b9a0(&g_1645750, kName, "Active", NdParticleTracker::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init802 { Unk_Init802() { RegisterTypes(); } } s_init802;
