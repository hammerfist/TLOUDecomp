// t1ps4/src/game/t1-blood-collider.cpp (TU 58, 0x4e4f0..0x4ea4b, 16 functions).
// Reconstruction by opus55-speech-1.  Path from the assert file string; the names
// T1BloodCollider, Process and Active from the registration strings and the error text
// "T1BloodCollider: Unable to find particle group '%s'."
//
// T1BloodCollider: a Process that owns one particle effect and dies with it.  It has a
// single state, "Active".  The TU also holds the blood-effect list helpers: the list of
// blood effect ids is the DC symbol 0xde2942c1 ({count, ids}); when it is missing an
// empty list is used.  Events 0x103b61ee carrying a blood effect (param 3) look up the
// frame of param 0; whatever used it is compiled out.  Everything but the image names is
// INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/ndlib-util.h"    // StringToStringId, BoxedValue
#include "unk/script.h"        // LookupPointerOrDefault
#include "unk/game-object.h"   // Unk_ParticleRef, Unk_ProcessStateObj, sub_001b9a0, g_16970f0, sub_08cffe0

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

void sub_0a7f2f0(Process* p, const char* fmt, ...);   // formatted process error

#define T1_BLOOD_COLLIDER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/t1-blood-collider.cpp"

// ---------------------------------------------------------------------------
// Blood effect list.
// ---------------------------------------------------------------------------
struct Unk_BloodEffectList
{
    U32               m_count;   // +0x00 [V]
    U32               pad_04;
    const StringId32* m_pIds;    // +0x08 [V]
};

struct Unk_NoBloodEffect
{
    Unk_NoBloodEffect() : m_id(0) {}   // dynamic initialisation (guarded static) [V]
    StringId32 m_id;
};

static Unk_BloodEffectList s_noBloodEffects;   // 0x156a100 [V]

// @func 0x0004e4f0
// The blood effect list (an empty one when the DC symbol is missing).
const Unk_BloodEffectList* sub_004e4f0()
{
    const Unk_BloodEffectList* pList = (const Unk_BloodEffectList*)LookupPointerOrDefault(0xde2942c1, NULL);
    if (pList)
        return pList;
    static Unk_NoBloodEffect s_none;   // 0x156a0f0, guard 0x156a0f8
    s_noBloodEffects.m_pIds = &s_none.m_id;
    s_noBloodEffects.m_count = 0;
    return &s_noBloodEffects;
}

// @func 0x0004e560
// Is `effect` a blood effect?  Caller FireEffect.
bool sub_004e560(StringId32 effect)
{
    const Unk_BloodEffectList* pList = sub_004e4f0();
    for (U32 i = 0; i < pList->m_count; i++)
        if (pList->m_pIds[i] == effect)
            return true;
    return false;
}

static inline const Unk_BoxedValue* Unk_EventParam(const Unk_Event* pEvent, I32 i)
{
    return pEvent->m_numParams > i ? &pEvent->m_params[i] : &g_17697c0;
}

// @func 0x0004e600
// Event 0x103b61ee: for a blood effect (param 3) the frame of param 0 is resolved; the
// use of the locator is compiled out.
void sub_004e600(Unk_Event* pEvent)
{
    StringId32 effect = *(const StringId32*)Unk_EventParam(pEvent, 3);
    const Unk_BloodEffectList* pList = sub_004e4f0();
    for (U32 i = 0; i < pList->m_count; i++) {
        if (effect == pList->m_pIds[i]) {
            BoundFrame* pFrame = (BoundFrame*)Unk_AsBoxed(Unk_EventParam(pEvent, 0))->GetPointer();
            Locator loc = pFrame->GetLocatorWs();
            (void)loc;
            return;
        }
    }
}

// @func 0x0004e6e0
// Spawns an effect at a frame; blood effects are owned by (bloodRec, bloodPid), others by
// (rec, pid).  Caller FireEffect.
Unk_ParticleRef sub_004e6e0(const BoundFrame* pFrame, StringId32 effect,
                            Unk_ProcessHandleRec* bloodRec, U32 bloodPid,
                            Unk_ProcessHandleRec* rec, U32 pid)
{
    if (sub_004e560(effect))
        return sub_08cffe0(g_16970f0, pFrame, effect, bloodRec, bloodPid, T1_BLOOD_COLLIDER_FILE, 0x55);
    return sub_08cffe0(g_16970f0, pFrame, effect, rec, pid, T1_BLOOD_COLLIDER_FILE, 0x57);
}

class T1BloodCollider : public Process
{
public:
    T1BloodCollider() {}
    virtual ~T1BloodCollider();
    virtual void vf_58();                       // +0x058 request "Active"
    virtual void vf_78(Unk_Event* pEvent);      // +0x078
    class Active;

    void SetParticle(Unk_ParticleRef ref);

    Unk_ParticleRef m_particle;   // +0xc8 [V]
    U64             field_d8;     // +0xd8 (size 0xe0 [V]; not touched here)
};

class T1BloodCollider::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void OnEvent(Unk_Event* pEvent);    // +0x10
    virtual void Update();                      // +0x28
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

Unk_TypeRecord  g_156a110;
Unk_StateRecord g_156a1a0;

// @func 0x0004e7d0
void T1BloodCollider::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x103b61ee)
        sub_004e600(pEvent);
    Process::vf_78(pEvent);
}

// @func 0x0004e800
// The effect this collider follows; without one it reports an error and dies.  Caller
// FireEffect.
void T1BloodCollider::SetParticle(Unk_ParticleRef ref)
{
    m_particle = ref;
    if (ref.m_p && ref.m_gen)
        return;
    sub_0a7f2f0(this, "T1BloodCollider: Unable to find particle group '%s'.\n", "");
    sub_0a7f5b0(this);
}

// @func 0x0004e850 sym=_ZL23T1BloodCollider_FactoryPvS_
static void* T1BloodCollider_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(T1BloodCollider));
    return new (b) T1BloodCollider();
}

// @func 0x0004e8a0
Unk_ProcessStateObj* T1BloodCollider::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0004e8d0
void T1BloodCollider::vf_58()
{
    sub_0a802a0(this, &g_156a1a0);
}

// @func 0x0004e8f0 sym=_ZN15T1BloodColliderD0Ev

// @func 0x0004e8e0 sym=_ZN15T1BloodColliderD2Ev
T1BloodCollider::~T1BloodCollider()
{
}

// @func 0x0004e920 sym=_ZN15T1BloodCollider6ActiveD0Ev

// @func 0x0004e910 sym=_ZN15T1BloodCollider6ActiveD2Ev
T1BloodCollider::Active::~Active()
{
}

// @func 0x0004e940
void T1BloodCollider::Active::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x103b61ee)
        sub_004e600(pEvent);
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x0004e970
// Dies once the effect is gone.
void T1BloodCollider::Active::Update()
{
    T1BloodCollider* self = (T1BloodCollider*)m_pOwner;
    const Unk_ParticleRef& r = self->m_particle;
    if (r.m_p && r.m_gen && *(U32**)r.m_p && **(U32**)r.m_p == r.m_gen)
        return;
    sub_0a7f5a0(self);
}

// @func 0x0004e9a0 sym=_GLOBAL__sub_I_t1_blood_collider.cpp
static void RegisterTypes()
{
    static const char kName[] = "T1BloodCollider";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_156a110, (void*)kName, id, T1BloodCollider_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_156a110, g_1520448);
    sub_001b9a0(&g_156a1a0, kName, "Active", T1BloodCollider::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init58 { Unk_Init58() { RegisterTypes(); } } s_init58;
