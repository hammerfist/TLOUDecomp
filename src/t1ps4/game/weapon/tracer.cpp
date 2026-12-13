// tracer.cpp
//
// TU 680 (0x6b3b00..0x6b5024, 15 functions; 15 reconstructed).  Reconstruction by o55-weap-1 and gp6.
// Original path (assert file string of Init, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/tracer.cpp
//
// Tracer: a plain Process (vtable 0x14d3480, sizeof 0x260 [V factory]) that draws a bullet
// tracer.  Init reads the spawn data (spawn info +0x28): the shooter's handle, a direction and a
// start position, flags and a settings record.  It builds three bound frames (the muzzle frame
// m_frame, a point 100 units down the direction m_farFrame bound to the shooter's rigid body, and a
// copy m_effectFrame bound to the chosen body), then spawns up to two particle effects at
// m_effectFrame with two parameters (0 and a random float).  The state "Active" rebinds m_frame to
// the shooter's body each update once the state is two updates old, advances m_distance by
// m_speed * dt and calls the per-frame update 0x6b4600; when m_done is set it kills
// the first effect and the process m_hChild and leaves through Process::vf_50.
//
// Names with image evidence: Tracer, Tracer::Active (registrations in the static initialiser
// 0x6b4f70), Init (assert function name).  Field names are [I].
//
// Class layout: file-local overlay.  No other TU touches Tracer's members (the type is created by
// name through the type factory); the spawn data and settings record are file-local for the same
// reason (the spawner is in another TU, not identified).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // Unk_TypeRecord, StringToStringId
#include "unk/memory.h"          // sub_0c6f700 (random float)
#include "unk/simd-vec.h"        // UnkV_Dot3, UnkV_NormalizeOr, sub_0c6e230
#include "unk/bound-frame.h"     // BoundFrame, Unk_Binding, RigidBodyHandle, sub_0a6dec0
#include "unk/game-object.h"     // NdGameObject, Unk_ParticleRef, sub_08cffe0, sub_08ce0a0, Unk_StateRecord
#include "unk/game-player.h"     // g_15f5110
#include "unk/particle-ngen.h"   // Unk_PartEffectParam, sub_08ce360

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define TRACER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/tracer.cpp"

// Settings record (spawn data +0x70).  Offsets [V 0x6b3dd0, 0x6b401b..0x6b402d]; roles [I].
struct Unk_TracerSettings
{
    U8         pad_00[0x3c];
    float      nearDist,farDist;  // [I] speed interpolation bounds
    float      normalNear[2],normalFar[2],altNear[2],altFar[2];
    U8         pad_64[0x14];
    StringId32 m_effectA;      // +0x78 [V] first effect
    U32        pad_7c;
    StringId32 m_effectB;      // +0x80 [V] second effect
    StringId32 m_effectAAlt;   // +0x84 [V] replaces m_effectA when Tracer::m_alt and non-zero
    StringId32 m_effectBAlt;   // +0x88 [V] replaces m_effectB likewise
    U32        pad_8c;
    float      fadeOffset;    // [I] subtracted from length at 0x6b478d
    U8         pad_94[0xe0 - 0x94];
    U8         m_noBody;       // +0xe0 [V] do not bind to the shooter's rigid body
};

// Spawn data (Unk_ProcessSpawnInfo::field_28).  Offsets [V 0x6b3cd7..0x6b40e3]; roles [I].
struct Unk_TracerSpawn
{
    Unk_ProcessHandle   m_hShooter;   // +0x00 [V]
    U8                  pad_10[0x20];
    Unk_Vec4            m_dir;        // +0x30 [V] direction (normalised by Init)
    U8                  pad_40[0x10];
    Unk_Vec4            m_pos;        // +0x50 [V] start position
    U8                  pad_60[8];
    U16                 m_flags;      // +0x68 [V] 2: m_alt from g_15f5110 +0x200; 0x200: second
                                      //            effect; 0x400: body from the shooter's slot +0x418
    U8                  pad_6a[6];
    Unk_TracerSettings* m_pSettings;  // +0x70 [V]
};

// File-local overlay (see the header comment).
class Tracer : public Process
{
public:
    Tracer() { m_hChild.m_pRec = NULL; m_hChild.m_id = 0; }   // inlined into the factory [V 0x6b3b7a]
    virtual ~Tracer();                                // +0x000 D1 0x06b3bc0, +0x008 D0 0x06b3c10
    virtual void vf_58();                             // +0x058 0x06b4f30 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x06b3c70 Init [N]
    virtual void vf_78(Unk_Event* pEvent);            // +0x078 0x06b41c0
    class Active;

    U8                  pad_c8[8];
    BoundFrame          m_frame;          // +0x0d0 [V] muzzle frame (rebound to the shooter's body)
    BoundFrame          m_farFrame;       // +0x130 [V] 100 units down the direction
    float               m_distance;       // +0x190 [V] advanced by m_speed * dt
    U32                 pad_194;
    Unk_TracerSettings* m_pSettings;      // +0x198 [V]
    Unk_ParticleRef     m_effectA;        // +0x1a0 [V] killed by the destructor, Exit and Update
    Unk_ParticleRef     m_effectB;        // +0x1b0 [V]
    Unk_ProcessHandle   m_hChild;         // +0x1c0 [V] killed by Exit / Update (set elsewhere)
    U8                  m_alt;            // +0x1d0 [V] use the alternative effects
    U8                  m_done;           // +0x1d1 [V] finish on the next update (set elsewhere)
    U8                  pad_1d2[6];
    RigidBodyHandle     m_hBody;          // +0x1d8 [V] shooter's rigid body
    BoundFrame          m_effectFrame;    // +0x1f0 [V] frame of the particle effects
    U8                  m_stopEarly;
    U8                  pad_251[3];
    float               m_speed;          // +0x254 [V] 0 after Init (set elsewhere)
    U8                  pad_258[8];       // sizeof 0x260 [V factory]
};

// State "Active" (vtable 0x14d3610, 7 slots).  OnEvent, Enter (0x2e490, shared) and Relocate are
// the base slots.
class Tracer::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();                                // 0x06b4f40 / 0x06b4f50
    virtual void Exit();                              // +0x20 0x06b4e90
    virtual void Update();                            // +0x28 0x06b4d90
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6b4f00
};

// 0x6b4600 (1926 bytes): per-frame update of a Tracer.  particle effects and child messages.
void sub_06b4600(Tracer* pTracer);

Unk_TypeRecord  g_1610108;   // "Tracer"
Unk_StateRecord g_1610198;   // Tracer "Active", priority 6

// UNRESOLVED: 32-bit variable zeroed by the static initialiser (mov to the rip-relative address,
// so internal in the original); no reader was found in the reconstructed functions.  External
// linkage here only so that the store is kept.
I32 g_1610100;

// Liveness of a process handle without the access hooks [V 0x6b4ec4..0x6b4ee9].
static inline bool Unk_HandleLive(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

// @func 0x006b3b00 sym=_ZL14Tracer_FactoryPvS_
// Name: DB 'Tracer::$TypeFactory' [string-evidence: type record].
static void* Tracer_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(Tracer));
    return new (b) Tracer();
}

// @func 0x006b3bc0 sym=_ZN6TracerD2Ev
// @func 0x006b3c10 sym=_ZN6TracerD0Ev
Tracer::~Tracer()
{
    sub_08ce0a0(g_16970f0, &m_effectA, false);
    m_effectA.m_p = NULL;
    m_effectA.m_gen = 0;
}

// @func 0x006b3c70
// Init [N]: see the header comment.  Returns Process::vf_60's error code when it fails, else 0.
I32 Tracer::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 r = Process::vf_60(pInfo);
    if (r > 0)
        return r;

    if (pInfo->field_28 == NULL)
        RECON_ASSERT_FAIL("spawn.m_pUserData", TRACER_FILE, "Init", "", 0x2b);
    Unk_TracerSpawn* pSpawn = (Unk_TracerSpawn*)pInfo->field_28;

    RigidBody* pBody;
    if (Process* p = Unk_ProcessFromHandle(pSpawn->m_hShooter.m_pRec, pSpawn->m_hShooter.m_id)) {
        NdGameObject* pShooter = (NdGameObject*)p;
        RigidBodyHandle h;
        sub_0a6dec0(&h, pShooter->sub_07cdf20());
        m_hBody.m_pBody = h.m_pBody;   // the original copies the two fields, not 16 bytes
        m_hBody.m_id = h.m_id;
        if (pSpawn->m_flags & 0x400) {
            // INFERRED: slot +0x418 returns a rigid body here; game-object.h declares
            // NdGameObject::vf_418 as U32 vf_418(U64), so the slot is called directly (as in
            // platform-control.cpp).
            typedef RigidBody* (*Unk_BodyFn)(NdGameObject*, U64);
            const Unk_BodyFn fn = (Unk_BodyFn)(*(void***)pShooter)[0x418 / 8];
            pBody = fn(pShooter, 0);
        } else {
            pBody = m_hBody.ToBody();
        }
    } else {
        RigidBodyHandle h;
        sub_0a6dec0(&h, NULL);
        m_hBody.m_pBody = h.m_pBody;   // the original copies the two fields, not 16 bytes
        m_hBody.m_id = h.m_id;
        pBody = NULL;
    }

    m_pSettings = pSpawn->m_pSettings;
    if (m_pSettings->m_noBody) {
        RigidBodyHandle h;
        sub_0a6dec0(&h, NULL);
        m_hBody.m_pBody = h.m_pBody;   // the original copies the two fields, not 16 bytes
        m_hBody.m_id = h.m_id;
        pBody = NULL;
    }

    const __m128 v = pSpawn->m_dir.m;
    Unk_Vec4 dir;
    dir.m = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    Unk_Vec4 up;
    up.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    const Unk_Vec4 rot = sub_0c6e230(dir, up, true);

    m_frame = BoundFrame(Locator(pSpawn->m_pos.m, rot.m), Unk_Binding(pBody));

    Unk_Vec4 farPos;
    farPos.m = _mm_add_ps(_mm_mul_ps(dir.m, _mm_set1_ps(100.0f)), pSpawn->m_pos.m);
    m_farFrame = BoundFrame(farPos, Unk_Binding(m_hBody.ToBody()));

    m_effectFrame = m_frame;
    m_effectFrame.sub_0a7c150(Unk_Binding(pBody));

    m_speed = 0.0f;
    m_distance = 0.0f;
    m_alt = (pSpawn->m_flags & 2) ? (U8)(g_15f5110[0x200] ^ 1) : 0;
    m_effectA.m_p = NULL;
    m_effectA.m_gen = 0;
    m_effectB.m_p = NULL;
    m_effectB.m_gen = 0;

    StringId32 effectA = m_pSettings->m_effectA;
    StringId32 effectB = m_pSettings->m_effectB;
    if (m_alt) {
        if (m_pSettings->m_effectAAlt)
            effectA = m_pSettings->m_effectAAlt;
        if (m_pSettings->m_effectBAlt)
            effectB = m_pSettings->m_effectBAlt;
    }

    if (effectA) {
        m_effectA = sub_08cffe0(g_16970f0, &m_effectFrame, effectA, NULL, 0, TRACER_FILE, 0x62);
        Unk_PartEffectParam params[2];
        params[0].m_type = 2;
        params[0].m_id = 0xf402eb8c;   // UNRESOLVED: parameter SID
        params[0].m_value = 0.0f;
        params[1].m_type = 2;
        params[1].m_id = 0x5846562c;   // UNRESOLVED: parameter SID
        params[1].m_value = sub_0c6f700();
        sub_08ce360(g_16970f0, &m_effectA, params, 2);
    }
    if (effectB && (pSpawn->m_flags & 0x200)) {
        m_effectB = sub_08cffe0(g_16970f0, &m_effectFrame, effectB, NULL, 0, TRACER_FILE, 0x6b);
        Unk_PartEffectParam params[2];
        params[0].m_type = 2;
        params[0].m_id = 0xf402eb8c;
        params[0].m_value = 0.0f;
        params[1].m_type = 2;
        params[1].m_id = 0x5846562c;
        params[1].m_value = sub_0c6f700();
        sub_08ce360(g_16970f0, &m_effectB, params, 2);
    }

    m_done = 0;
    return 0;
}

// @func 0x006b41c0
// Forwards to the base handler.
void Tracer::vf_78(Unk_Event* pEvent)
{
    Process::vf_78(pEvent);
}

// The speed samples use independent rolls even when both use the same range.
static inline float TracerSpeed(Tracer* t)
{
    auto s=t->m_pSettings;
    const auto nearSpeed=(t->m_alt && s->altNear[0]>0) ? s->altNear : s->normalNear;
    const auto farSpeed=(t->m_alt && s->altFar[0]>0) ? s->altFar :
                         s->normalFar[0]>0 ? s->normalFar : nearSpeed;
    float a=nearSpeed[0], b=nearSpeed[1], c=farSpeed[0], d=farSpeed[1];
    float start=a+sub_0c6f700()*(b-a);
    float r=sub_0c6f700();
    s=t->m_pSettings;
    float range=s->farDist-s->nearDist;
    if (s->farDist<=0 || range<=0) return start;
    float end=c+r*(d-c);
    auto point=t->m_farFrame.GetLocatorWs().m_pos.m;
    auto delta=point-t->m_frame.GetLocatorWs().m_pos.m;
    float length=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
    s=t->m_pSettings;
    float clamped=length<s->nearDist ? s->nearDist : length>s->farDist ? s->farDist : length;
    float f=(clamped-s->nearDist)/range;
    return start*(1-f)+end*f;
}


// @func 0x006b41d0
void sub_06b41d0(Process* pTracer, const BoundFrame* frame, U32 stopEarly)
{
    auto t=(Tracer*)pTracer;
    t->m_farFrame=*frame;
    t->m_stopEarly=(U8)stopEarly;
    t->m_speed=TracerSpeed(t);
}


// @func 0x006b43f0
float sub_06b43f0(Tracer* t)
{
    return TracerSpeed(t);
}

static inline void TracerEffect(Unk_ParticleRef& effect, Unk_Vec4& pos, Unk_Vec4* rot, float fraction)
{
    if (!effect.m_p || !effect.m_gen) return;
    auto generation=*(const U32**)effect.m_p;
    if (!generation || *generation!=effect.m_gen) return;
    if (rot) sub_08cf040(g_16970f0,&effect,pos,*rot);
    else sub_08ceed0(g_16970f0,&effect,&pos);
    sub_08ce1a0(g_16970f0,&effect,0xf402eb8c,fraction);
}

static inline void TracerMessage(Unk_ProcessHandle child,U32 id,U32 type,Unk_Vec4* v)
{
    Unk_BoxedValue out,param,empty={};
    param.m_type=type;
    sub_0becb40((void**)&param.m_value,v);
    sub_0a71ca0(&out,nullptr,0,id,child.m_pRec,child.m_id,&param,&empty,&empty,&empty);
}


// @func 0x006b4600
void sub_06b4600(Tracer* t)
{
    auto end=t->m_farFrame.GetLocatorWs().m_pos.m;
    auto delta=end-t->m_frame.GetLocatorWs().m_pos.m;
    auto length=UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
    auto reciprocal=_mm_rcp_ps(length);
    reciprocal+=reciprocal*(_mm_set1_ps(1)-reciprocal*length);
    Unk_Vec4 direction=delta*reciprocal;
    if (t->m_stopEarly && t->m_distance>length[0]-3) {
        sub_08ce0a0(g_16970f0,&t->m_effectA,false);
        t->m_effectA.m_p=nullptr;
        t->m_effectA.m_gen=0;
        if (Unk_HandleLive(t->m_hChild)) sub_0a7f5c0(t->m_hChild.m_pRec,t->m_hChild.m_id);
    }
    float ratio=t->m_distance/(length[0]-t->m_pSettings->fadeOffset);
    float fraction=ratio<=1 ? (ratio>=0 ? ratio : 0) : 1;
    Unk_Vec4 pos,rot;
    bool arrived=t->m_distance>length[0];
    if (arrived) {
        auto parent=t->m_effectFrame.GetParentSpace();
        auto target=t->m_farFrame.GetLocatorWs().m_pos.m;
        pos=UnkQ_InvRotate(parent->m_rot.m,target-parent->m_pos.m);
        t->m_done=1;
    } else {
        rot=sub_0c6e230(direction,_mm_setr_ps(0,1,0,0),true);
        auto from=t->m_frame.GetLocatorWs();
        auto to=t->m_farFrame.GetLocatorWs();
        auto f=_mm_set1_ps(t->m_distance/length[0]);
        pos=from.m_pos.m+(to.m_pos.m-from.m_pos.m)*f;
        sub_0cd19b0(from.m_rot,to.m_rot,f); // return is discarded by the caller
        auto parent=t->m_effectFrame.GetParentSpace();
        pos=UnkQ_InvRotate(parent->m_rot.m,pos.m-parent->m_pos.m);
        parent=t->m_effectFrame.GetParentSpace();
        rot=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),rot.m);
    }
    TracerEffect(t->m_effectA,pos,arrived ? nullptr : &rot,fraction);
    TracerEffect(t->m_effectB,pos,arrived ? nullptr : &rot,fraction);
    if (Unk_HandleLive(t->m_hChild)) {
        TracerMessage(t->m_hChild,0xf4e74c83,10,&pos);
        auto child=t->m_hChild;
        auto velocity=direction.m*_mm_set1_ps(t->m_speed);
        Unk_Vec4 step=velocity*_mm_set1_ps(GetProcessDeltaTime());
        TracerMessage(child,0x09702065,11,&step);
    }
}

// @func 0x006b4d90
// Update: see the header comment.
void Tracer::Active::Update()
{
    Tracer* pSelf = (Tracer*)m_pOwner;
    if (pSelf->m_done) {
        sub_08ce0a0(g_16970f0, &pSelf->m_effectA, false);
        pSelf->m_effectA.m_p = NULL;
        pSelf->m_effectA.m_gen = 0;
        if (Unk_HandleLive(pSelf->m_hChild))
            sub_0a7f5c0(pSelf->m_hChild.m_pRec, pSelf->m_hChild.m_id);
        pSelf->vf_50();
        return;
    }
    if (sub_0a7dda0(pSelf) >= 2) {
        pSelf->m_frame.sub_0a7c150(Unk_Binding(pSelf->m_hBody.ToBody()));
        pSelf->m_distance += pSelf->m_speed * GetProcessDeltaTime();
        sub_06b4600(pSelf);
    }
}

// @func 0x006b4e90
// Exit: kill the first effect and the child process.
void Tracer::Active::Exit()
{
    Tracer* pSelf = (Tracer*)m_pOwner;
    sub_08ce0a0(g_16970f0, &pSelf->m_effectA, false);
    pSelf->m_effectA.m_p = NULL;
    pSelf->m_effectA.m_gen = 0;
    if (Unk_HandleLive(pSelf->m_hChild))
        sub_0a7f5c0(pSelf->m_hChild.m_pRec, pSelf->m_hChild.m_id);
}

// @func 0x006b4f00
// Name: DB 'Tracer::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* Tracer::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x006b4f30
// Go to state Active.
void Tracer::vf_58()
{
    sub_0a802a0(this, &g_1610198);
}

// @func 0x006b4f40 sym=_ZN6Tracer6ActiveD2Ev
// @func 0x006b4f50 sym=_ZN6Tracer6ActiveD0Ev
Tracer::Active::~Active()
{
}

// @func 0x006b4f70 sym=_GLOBAL__sub_I_tracer.cpp
// Static initialiser: g_1610100 = 0, type "Tracer" (parent "Process", 0x1000) and state "Active"
// (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "Tracer";
    g_1610100 = 0;
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1610108, (void*)kName, id, Tracer_Factory, 0x1000, StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1610108, g_1520448);
    sub_001b9a0(&g_1610198, kName, "Active", Tracer::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init680 { Unk_Init680() { RegisterTypes(); } } s_init680;
