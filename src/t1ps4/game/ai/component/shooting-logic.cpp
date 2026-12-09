// t1ps4/src/game/ai/component/shooting-logic.cpp (TU 230, 0x1d26f0..0x1d2d81, 20 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// An abstract AI shooting-logic component (vtable 0x14951e0; slots +0x10, +0x18, +0x28,
// +0x30 pure, +0x40 shared with another TU at 0x1a2f10).  It holds a reference to its owner
// agent (m_self, the AI component reference of TU ~210, accessors 0x1b0f10..0x1b2cb0) and
// decides whether the agent may shoot: sub_01d2810 returns a reason code (0 is never
// returned; 1, 2, 3, 6, 8, 9, 10 as listed there), sub_01d2ac0 compares the aim accuracy
// with a threshold and formats an "INACCURATE" debug message.
//
// Names with image evidence: Init and m_self (assert function name / expression
// '!m_self.IsValid()'); the debug strings.  The class keeps a placeholder tag.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/simd-vec.h"

#define SHOOTING_LOGIC_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/shooting-logic.cpp"

extern "C" int snprintf(char* buf, size_t size, const char* fmt, ...);
bool sub_0bebb00(const void* pRecord, U32 typeId);   // type-record is-a test by name id (TU 1385)
extern U8 g_15761d0[];                               // debug settings; byte +0x11a [I]

// Objects reached through m_self (layouts: only the fields read here [V]).
struct Unk_ShootTarget
{
    U8                    pad_00[0x38];
    Unk_ProcessHandleRec* m_pRec;     // +0x38 target process handle
    U32                   m_id;       // +0x40
};
struct Unk_ShootConfig
{
    U32 m_flags;                      // +0x00 bit 8: ignore the weapon range
    U8  pad_04[0x24];
    U8  m_flags28;                    // +0x28 bit 1: cannot shoot
};
struct Unk_ShootWeaponDef
{
    U8    pad_00[0x14];
    float m_range;                    // +0x14
    U8    pad_18[0x18];
    float m_range2;                   // +0x30
};
struct Unk_ShootAim
{
    U8    pad_00[0x58];
    float m_accuracy;                 // +0x58
};
struct Unk_ShootAgent
{
    U8         pad_00[0xd0];
    BoundFrame m_boundFrame;          // +0xd0; its +0x40 (agent +0x110) is read as a position [V]
};
static inline __m128 Unk_AgentPos(const Unk_ShootAgent* p)
{
    return ((const Unk_Vec4*)((const U8*)p + 0x110))->m;
}
class Unk_ShootNpcComp
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual bool CanShoot();          // +0x60 [I]
};
Unk_ShootWeaponDef* sub_01a43a0(void* pWeapon);

// The AI component's reference to its agent (0x20 bytes): two {handle, id} pairs.
struct Unk_AiSelfRef
{
    Unk_AiSelfRef() : m_pRec0(NULL), m_id0(0), m_pRec1(NULL), m_id1(0) {}

    bool             IsValid() const;                              // 0x1b0f70
    void             Init(void* pOwner);                           // 0x1b0f10
    void             sub_01b15a0();                                // reset
    void*            sub_01b1f80() const;
    Unk_ShootAim*    sub_01b12e0() const;
    Unk_ShootTarget* sub_01b11e0() const;
    Unk_ShootConfig* sub_01b28c0() const;
    bool             sub_01b2820(bool a, bool b) const;
    bool             sub_01b2cb0() const;
    void*            sub_01b2a60() const;                          // weapon
    Unk_ShootAgent*  sub_01b15c0() const;                          // agent
    Unk_Vec4         sub_01b2080() const;                          // target position
    bool             sub_01b2550() const;
    float            sub_01b22b0(Process* pTarget, Unk_ShootAim* pAim, void* pOut) const;

    void* m_pRec0;   // +0x00
    U32   m_id0;     // +0x08
    void* m_pRec1;   // +0x10
    U32   m_id1;     // +0x18
};

class Unk_ShootingLogic   // vtable 0x14951e0
{
public:
    Unk_ShootingLogic();
    virtual void Init(void* pOwner);                  // +0x00
    virtual void Init2(void* pOwner);                 // +0x08
    virtual void vf_10() = 0;
    virtual void vf_18() = 0;
    virtual I32  CanShoot(U32 flags);                 // +0x20
    virtual void vf_28() = 0;
    virtual void vf_30() = 0;
    virtual bool vf_38();                             // +0x38
    virtual void vf_40();                             // +0x40 0x1a2f10 (other TU)
    virtual U32  vf_48();
    virtual U32  vf_50();
    virtual U32  vf_58();
    virtual void ResetMode();                         // +0x60
    virtual U32  vf_68();
    virtual void vf_70();
    virtual U32  vf_78();
    virtual void vf_80();
    virtual U32  vf_88();
    virtual U32  vf_90();
    virtual void Reset();                             // +0x98
    virtual void vf_a0();

    Unk_AiSelfRef* GetSelf();
    void SetMode(U8 mode);
    bool IsAccurateEnough(float bias, float scale);

    Unk_AiSelfRef m_self;     // +0x08
    float         field_28;   // +0x28 1.0 after Reset
    U8            m_mode;     // +0x2c low nibble 0xc after construction
};

// @func 0x001d26f0
Unk_ShootingLogic::Unk_ShootingLogic()
{
    // UNRESOLVED: the constructor keeps the high nibble of +0x2c (a bitfield), the setters
    // below write the whole byte.
    m_mode = (m_mode & 0xf0) | 0xc;
    m_self.sub_01b15a0();
    field_28 = 1.0f;
}

// @func 0x001d2750
// Name: Init [string-evidence: assert function name].
void Unk_ShootingLogic::Init(void* pOwner)
{
    RECON_ASSERT(!m_self.IsValid(), "!m_self.IsValid()", SHOOTING_LOGIC_FILE, "Init", 0x17);
    m_self.Init(pOwner);
}

// @func 0x001d27b0
// Name: Init [string-evidence: assert function name].
void Unk_ShootingLogic::Init2(void* pOwner)
{
    RECON_ASSERT(!m_self.IsValid(), "!m_self.IsValid()", SHOOTING_LOGIC_FILE, "Init", 0x1d);
    m_self.Init(pOwner);
}

// @func 0x001d2810
// INFERRED: may the agent shoot now?  Reason codes: 10 no agent / aim / shooting disabled,
// 1 sub_01b2cb0, 6 target out of weapon range, 8 target refuses or aim inaccurate (unless
// flags bit 2), 2 vf_38, 3 / 9 from sub_01b2550.
I32 Unk_ShootingLogic::CanShoot(U32 flags)
{
    if (!m_self.IsValid())
        return 10;
    void* pA = m_self.sub_01b1f80();
    Unk_ShootAim* pAim = m_self.sub_01b12e0();
    if (!pA || !pAim)
        return 10;
    if (m_self.sub_01b28c0()->m_flags28 & 2)
        return 10;
    if (!m_self.sub_01b2820(flags & 1, (flags & 2) >> 1))
        return 10;
    if (m_self.sub_01b2cb0())
        return 1;

    Unk_ShootTarget* pTarget = m_self.sub_01b11e0();
    void* pWeapon = m_self.sub_01b2a60();
    Unk_ShootConfig* pConfig = m_self.sub_01b28c0();
    if (pWeapon && !(pConfig->m_flags & 0x100)) {
        Unk_ShootWeaponDef* pDef = sub_01a43a0(pWeapon);
        if (pDef && pTarget) {
            const __m128 range = _mm_set1_ps(pDef->m_range > pDef->m_range2 ? pDef->m_range : pDef->m_range2);
            const __m128 origin = Unk_AgentPos(m_self.sub_01b15c0());
            const Unk_Vec4 targetPos = m_self.sub_01b2080();
            const __m128 d = _mm_sub_ps(targetPos.m, origin);
            const __m128 dist = UnkV_SafeSqrt(UnkV_Dot4(d, d));
            if (UnkV_AllTrue(_mm_cmplt_ps(range, dist)))
                return 6;
        }
    }

    Process* pTargetProc = Unk_ProcessFromHandle(pTarget->m_pRec, pTarget->m_id);
    if (pTargetProc && sub_0bebb00(pTargetProc->field_38, 0xa5a63e9b)) {
        Unk_ShootNpcComp* pComp = *(Unk_ShootNpcComp**)((U8*)pTargetProc + 0x1178);
        if (!pComp->CanShoot())
            return 8;
    }
    if (!(flags & 4)) {
        if (!IsAccurateEnough(0.0f, 1.0f))
            return 8;
    }
    if (vf_38())
        return 2;
    return m_self.sub_01b2550() ? 3 : 9;
}

// @func 0x001d2ac0
// INFERRED: accuracy test: true when the aim value reaches bias + accuracy * scale.
bool Unk_ShootingLogic::IsAccurateEnough(float bias, float scale)
{
    if (!m_self.IsValid())
        return false;
    void* pA = m_self.sub_01b1f80();
    Unk_ShootAim* pAim = m_self.sub_01b12e0();
    if (!pA || !pAim)
        return false;
    Unk_ShootTarget* pTarget = m_self.sub_01b11e0();
    if (!pTarget)
        return false;
    Process* pTargetProc = Unk_ProcessFromHandle(pTarget->m_pRec, pTarget->m_id);
    if (!pTargetProc)
        return false;
    U8 out[4];
    const float value = m_self.sub_01b22b0(pTargetProc, pAim, out);
    const float accuracy = pAim->m_accuracy;
    const float threshold = accuracy * scale + bias;
    if (!(threshold > value))
        return true;
    char text[0x80];
    if (threshold != accuracy)
        snprintf(text, sizeof(text), "INACCURATE (%.3f < %.3f (%.3f))", (double)value, (double)threshold, (double)accuracy);
    else
        snprintf(text, sizeof(text), "INACCURATE (%.3f < %.3f)", (double)value, (double)threshold);
    if (g_15761d0[0x11a])
        (void)m_self.sub_01b15c0()->m_boundFrame.GetLocatorWs();   // debug text draw compiled out
    return false;
}

// @func 0x001d2c70
void Unk_ShootingLogic::Reset()
{
    m_self.sub_01b15a0();
    field_28 = 1.0f;
}

// @func 0x001d2c90
Unk_AiSelfRef* Unk_ShootingLogic::GetSelf()
{
    return m_self.IsValid() ? &m_self : NULL;
}

// @func 0x001d2cc0
void Unk_ShootingLogic::SetMode(U8 mode)
{
    m_mode = mode;
}

// @func 0x001d2cd0
void Unk_ShootingLogic::ResetMode()
{
    m_mode = 0xc;
}

// @func 0x001d2ce0
bool Unk_ShootingLogic::vf_38() { return false; }

// @func 0x001d2cf0
U32 Unk_ShootingLogic::vf_48() { return 0; }

// @func 0x001d2d00
U32 Unk_ShootingLogic::vf_50() { return 0; }

// @func 0x001d2d10
U32 Unk_ShootingLogic::vf_58() { return 0; }

// @func 0x001d2d20
U32 Unk_ShootingLogic::vf_68() { return 0; }

// @func 0x001d2d30
void Unk_ShootingLogic::vf_70() {}

// @func 0x001d2d40
U32 Unk_ShootingLogic::vf_78() { return 0; }

// @func 0x001d2d50
void Unk_ShootingLogic::vf_80() {}

// @func 0x001d2d60
U32 Unk_ShootingLogic::vf_88() { return 0; }

// @func 0x001d2d70
U32 Unk_ShootingLogic::vf_90() { return 0; }

// @func 0x001d2d80
void Unk_ShootingLogic::vf_a0() {}
