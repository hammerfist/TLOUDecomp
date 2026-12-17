// t1ps4/src/game/net/net-character-animate.cpp (TU 439, 0x411f20..0x41263a, 18 functions; 17 reconstructed).
// Path and the names HookGetScriptInfo /
// GetLookatScriptInfo from the assert strings.
//
// Two SsAnimate subclasses (unk/state-script.h): an abstract intermediate class (vtable
// 0x14b2998; only its constructor and destructors are emitted) and the concrete net
// character animate (vtable 0x14b2a48, 0x170 bytes) created by 0x411f50 for layer
// 0x7339d08c.  The concrete class reads the script info of the owner's anim control and
// adds three virtuals (+0x88, +0x90, +0x98).
//
// Not reconstructed (UNRESOLVED, notes in the DB): slot +0x70 0x412400, which fades
// layer type 2 of the owner to state 0x41c84248 with a 0xd0-byte fade parameter block
// (the block of player-face.cpp; not yet shared).
//
// Class names are INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/gamelib-script.h"   // sub_07dcc00(Process*)
#include "unk/state-script.h"     // SsAnimate, Unk_SsAnimateRequest, sub_075d1d0

#define NET_CHARACTER_ANIMATE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character-animate.cpp"

// anim-control.cpp (TU 1114): the anim control's script info block [I].
uint8_t* sub_09fa7b0(void* pAnimControl);

// event sending (TU 1205): build an event and send it now; returns the response.
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
bool sub_0a7de90(const Process* p);                     // process.cpp: a state change is pending
bool sub_0a7f180(const Process* p, StringId32 stateId); // process.cpp: in state

// Send a parameterless event to the owner, with no sender.
static inline void Unk_SendToOwner(Process* pOwner, StringId32 msg)
{
    // Q14: the target handle is read before the parameters are built, and each parameter
    // clears its type before its value; same values, the original's store order.
    Unk_ProcessHandleRec* pRec = pOwner->m_pHandle;
    U32 pid = pOwner->field_8c;
    // Empty parameters: the BoxedValue constructor clears the value and the type only.
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0; p0.m_value = 0;
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, NULL, 0, msg, pRec, pid, &p0, &p1, &p2, &p3);
}

class Unk_NetAnimateBase : public SsAnimate
{
public:
    Unk_NetAnimateBase(Process* pOwner, StringId32 layer);
    virtual ~Unk_NetAnimateBase();
};

class Unk_NetCharacterAnimate : public Unk_NetAnimateBase
{
public:
    Unk_NetCharacterAnimate(Process* pOwner, StringId32 layer) : Unk_NetAnimateBase(pOwner, layer) {}
    virtual ~Unk_NetCharacterAnimate();

    virtual bool vf_10();
    virtual void vf_20();
    virtual Unk_SsAnimatePlayback* vf_38();   // HookGetScriptInfo
    virtual const void* vf_40(bool b);        // GetLookatScriptInfo
    virtual StringId32 HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping);
    virtual void vf_58();
    virtual void vf_60();
    virtual bool vf_70();                     // 0x412400 (not reconstructed)
    virtual bool vf_80();
    virtual I32  vf_88(I32 value);
    virtual bool vf_90();
    virtual Process* vf_98();

    U64 field_168;   // +0x168 (size 0x170 [V]; not touched here)
};

// @func 0x00411f20
Unk_NetAnimateBase::Unk_NetAnimateBase(Process* pOwner, StringId32 layer)
    : SsAnimate(pOwner, layer)
{
}

// @func 0x00411f50
// Factory (caller sub_03a87e0).
SsAnimate* sub_0411f50(Process* pOwner)
{
    return new Unk_NetCharacterAnimate(pOwner, 0x7339d08c);
}

// @func 0x00411f90 sym=_ZN18Unk_NetAnimateBaseD2Ev
Unk_NetAnimateBase::~Unk_NetAnimateBase()
{
}

// @func 0x00411fa0 sym=_ZN18Unk_NetAnimateBaseD0Ev

// @func 0x00411fc0 sym=_ZN23Unk_NetCharacterAnimateD2Ev
Unk_NetCharacterAnimate::~Unk_NetCharacterAnimate()
{
}

// @func 0x00411fd0 sym=_ZN23Unk_NetCharacterAnimateD0Ev

// @func 0x00411ff0
// Busy while the base says so or a request is pending.
bool Unk_NetCharacterAnimate::vf_10()
{
    return sub_075daa0() || m_request.m_pending;
}

// @func 0x00412020
void Unk_NetCharacterAnimate::vf_20()
{
}

// @func 0x00412030
// HookGetScriptInfo (string-evidence).
Unk_SsAnimatePlayback* Unk_NetCharacterAnimate::vf_38()
{
    void* pAnimControl = sub_07dcc00(GetOwner());
    RECON_ASSERT(pAnimControl, "pAnimControl", NET_CHARACTER_ANIMATE_FILE, "HookGetScriptInfo", 0x2d);
    uint8_t* pInfo = sub_09fa7b0(pAnimControl);
    RECON_ASSERT(pInfo, "pInfo", NET_CHARACTER_ANIMATE_FILE, "HookGetScriptInfo", 0x2f);
    return (Unk_SsAnimatePlayback*)(pInfo + 0x6c);
}

// @func 0x004120d0
// GetLookatScriptInfo (string-evidence): one of two look-at blocks of the script info.
const void* Unk_NetCharacterAnimate::vf_40(bool b)
{
    void* pAnimControl = sub_07dcc00(GetOwner());
    RECON_ASSERT(pAnimControl, "pAnimControl", NET_CHARACTER_ANIMATE_FILE, "GetLookatScriptInfo", 0x37);
    uint8_t* pInfo = sub_09fa7b0(pAnimControl);
    RECON_ASSERT(pInfo, "pInfo", NET_CHARACTER_ANIMATE_FILE, "GetLookatScriptInfo", 0x39);
    return b ? pInfo + 0xa0 : pInfo + 0xd4;
}

// @func 0x00412190
// Pluggable state: by looping and by whether the request has an ap reference
// (resolved, or flag bit 5).
StringId32 Unk_NetCharacterAnimate::HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping)
{
    BoundFrame apRef;
    bool hasAp = sub_075d1d0(&req, &apRef, GetOwner(), NULL) || ((req.m_flags >> 5) & 1);
    if (looping)
        return hasAp ? 0xe1e93ae1 : 0x0c928feb;
    return hasAp ? 0xdce2afae : 0xd0bbe3b9;
}

// @func 0x00412210
// Entering the script state: tell the owner (event 0xc6aeda48).
void Unk_NetCharacterAnimate::vf_58()
{
    Unk_SendToOwner(GetOwner(), 0xc6aeda48);
}

// @func 0x004122b0
// Leaving the script state: tell the owner (event 0x0f4e6508) unless the request's
// field_34 is 7.
void Unk_NetCharacterAnimate::vf_60()
{
    Unk_SsAnimateRequest req = m_request;
    if (req.field_34 != 7)
        Unk_SendToOwner(GetOwner(), 0x0f4e6508);
}

// @func 0x00412590
// True while the owner is in state 0x25d76468 with no state change pending.
bool Unk_NetCharacterAnimate::vf_80()
{
    Process* pOwner = GetOwner();
    if (sub_0a7f180(pOwner, 0x25d76468))
        return !sub_0a7de90(pOwner);
    return false;
}

// @func 0x004125d0
// Clamp a value by the request mode (low word of params +0x48; meaning UNRESOLVED).
I32 Unk_NetCharacterAnimate::vf_88(I32 value)
{
    // Q14: the 0 and 2 cases are selects (cmp 2; cmovae), not if-assignments (cmp 1; cmova).
    switch ((U32)m_request.field_48) {
    case 0:
        value = (U32)value < 2 ? value : -1;
        break;
    case 2:
        value = (U32)value < 2 ? value : 0;
        break;
    case 4:
    case 5:
        return (U32)(value - 2) < 3 ? value : 2;
    case 6:
        value = -1;
        break;
    }
    return value;
}

// @func 0x00412620
bool Unk_NetCharacterAnimate::vf_90()
{
    return m_request.m_animId == 0x9f3ac935;
}

// @func 0x00412630
Process* Unk_NetCharacterAnimate::vf_98()
{
    return GetOwner();
}
