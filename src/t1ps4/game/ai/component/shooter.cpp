// t1ps4/src/game/ai/component/shooter.cpp (TU 217, 0x1b0f10..0x1b2def, 33 functions).
// Reconstruction by o55-gaic-2.  Path from the assert strings ('m_hPhantomShooter.HandleValid()').
//
// A shooter (Unk_Shooter, unk/game-ai.h) names either an NPC or a phantom shooter
// (ProcessPhantomShooter, TU 96) by process handle.  Each query resolves the NPC handle first
// (process-access hooks, +0x46 store: Unk_ProcessFromHandle) and forwards to the NPC (a virtual
// slot or an npc.cpp / nav-character.cpp function); otherwise it forwards to the phantom shooter's
// counterpart in TU 96.  Some queries have no phantom counterpart and return 0 / false / true;
// some assert that the phantom handle is valid and still call through with the (possibly NULL)
// resolved process, as compiled.
//
// Names with image evidence: GetVoxController, GetDefaultLookAtPosWs, GetConfiguration, GetRay
// (assert function names), m_hPhantomShooter (assert expression), m_pConfiguration /
// GetConfiguration and m_pRayCaster / GetRayCaster (npc.h asserts, inlined).  The class name
// Unk_Shooter is a placeholder.  Roles of the NPC virtual slots are UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"   // Character, NdLocatableObject, sub_0866810, sub_0095ba0
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include "unk/game-ai.h"

#define SHOOTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/shooter.cpp"
#define NPC_H        ".\\game/ai/agent/npc.h"

// Virtual slot of a process (NPC) called through its vtable.
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// HandleValid(): the record still names a process with the same unique id (inlined).
static inline bool Unk_ShooterHandleValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec != NULL && h.m_id != 0 && h.m_pRec->m_pProcess != NULL &&
           h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// Handle -> process with the access hooks (Unk_ProcessFromHandle), reading the handle in memory:
// the id is loaded only after the record test and reloaded where the original reloads it
// (0x1b101a, 0x1b15c0).  INFERRED helper (inlined in the image).
static inline Process* Unk_ShooterProcess(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

static inline Character* Unk_ShooterNpc(const Unk_ProcessHandle& h)
{
    return (Character*)Unk_ShooterProcess(h);
}

static inline ProcessPhantomShooter* Unk_ShooterPhantom(const Unk_ProcessHandle& h)
{
    return (ProcessPhantomShooter*)Unk_ShooterProcess(h);
}

static inline Unk_ProcessHandle Unk_ShooterHandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

// @func 0x001b0f10 sym=_ZN11Unk_ShooterC2EP9Character
Unk_Shooter::Unk_Shooter(Character* pNpc)
{
    Unk_ProcessHandle h = Unk_ShooterHandleOf(pNpc);
    m_hNpc.m_pRec = h.m_pRec;
    m_hNpc.m_id = h.m_id;
    m_hPhantomShooter.m_pRec = NULL;
    m_hPhantomShooter.m_id = 0;
}

// @func 0x001b0f40 sym=_ZN11Unk_ShooterC2EP21ProcessPhantomShooter
Unk_Shooter::Unk_Shooter(ProcessPhantomShooter* pPhantom)
{
    m_hNpc.m_pRec = NULL;
    m_hNpc.m_id = 0;
    Unk_ProcessHandle h = Unk_ShooterHandleOf((const Process*)pPhantom);
    m_hPhantomShooter.m_pRec = h.m_pRec;
    m_hPhantomShooter.m_id = h.m_id;
}

// @func 0x001b0f70
bool Unk_Shooter::sub_01b0f70() const
{
    return Unk_ShooterHandleValid(m_hNpc) || Unk_ShooterHandleValid(m_hPhantomShooter);
}

// @func 0x001b0fc0
// Combat parameters of the NPC; with only a phantom shooter GetCombatParams(NULL) is called (as
// compiled).
const Unk_NpcCombatParams* Unk_Shooter::sub_01b0fc0() const
{
    if (!sub_01b0f70())
        return NULL;
    return GetCombatParams(Unk_ShooterNpc(m_hNpc));
}

// @func 0x001b10a0
// Firing pattern value +0x40 when the target entity's process is an NPC with flag 0x2 of +0x494.
float Unk_Shooter::sub_01b10a0() const
{
    Unk_AiEntity* pEntity = sub_01b11e0();
    const Unk_AiWeaponSkill* pSkill = sub_01b12e0();
    if (sub_01b0f70() && pEntity) {
        Character* pTarget = sub_0095ba0(Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id));
        if (pTarget) {
            if (pSkill && (pTarget->field_494 & 2) && Unk_WeaponSkillFiringPattern(pSkill))
                return Unk_WeaponSkillFiringPattern(pSkill)->field_40;
        }
    }
    return 0.0f;
}

// @func 0x001b11e0
// The NPC's target entity.  For a phantom shooter sub_008d8f0 is called and its result dropped
// (UNRESOLVED why); NULL is returned.
Unk_AiEntity* Unk_Shooter::sub_01b11e0() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return sub_009c740(Unk_ShooterNpc(m_hNpc));
    if (Unk_ShooterHandleValid(m_hPhantomShooter))
        sub_008d8f0(Unk_ShooterPhantom(m_hPhantomShooter));
    return NULL;
}

// @func 0x001b12e0
const Unk_AiWeaponSkill* Unk_Shooter::sub_01b12e0() const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        return UNK_VCALL(const Unk_AiWeaponSkill*, pNpc, 0xd30)(pNpc);
    }
    if (Unk_ShooterHandleValid(m_hPhantomShooter))
        return sub_008d8e0(Unk_ShooterPhantom(m_hPhantomShooter));
    return NULL;
}

// @func 0x001b13e0
// Firing pattern curve (+0x38) evaluated at the XZ distance from the target entity's process to
// the entity position.  The entity process may be NULL: its frame is then read at 0xd0 (as
// compiled).  sub_01b0f70 is evaluated (inlined, 0x1b13fe) before the pointer tests.
float Unk_Shooter::sub_01b13e0() const
{
    Unk_AiEntity* pEntity = sub_01b11e0();
    const Unk_AiWeaponSkill* pSkill = sub_01b12e0();
    bool valid = sub_01b0f70();
    if (pSkill && pEntity && valid && Unk_WeaponSkillFiringPattern(pSkill) &&
        Unk_WeaponSkillFiringPattern(pSkill)->field_38) {
        Unk_Vec4 pos = sub_020cc60(pEntity);
        Process* p = Unk_ProcessFromHandle(pEntity->field_10.m_pRec, pEntity->field_10.m_id);
        Unk_Vec4 from = ((NdLocatableObject*)p)->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(pos.m, from.m);
        d = _mm_mul_ps(d, d);
        __m128 dist = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
        return sub_0866810(Unk_WeaponSkillFiringPattern(sub_01b12e0())->field_38, _mm_cvtss_f32(dist));
    }
    return 0.0f;
}

// @func 0x001b15a0
void Unk_Shooter::sub_01b15a0()
{
    m_hNpc.m_pRec = NULL;
    m_hNpc.m_id = 0;
    m_hPhantomShooter.m_pRec = NULL;
    m_hPhantomShooter.m_id = 0;
}

// @func 0x001b15c0
Process* Unk_Shooter::sub_01b15c0() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return Unk_ShooterProcess(m_hNpc);
    return Unk_ShooterProcess(m_hPhantomShooter);
}

// @func 0x001b16b0
// NPC +0x5b0 or phantom shooter +0x3d8 (frame stamps [I]); 0 without either.
Unk_AiFrame Unk_Shooter::sub_01b16b0() const
{
    Unk_AiFrame r;
    r.m_value = 0;
    if (Unk_ShooterHandleValid(m_hNpc))
        r.m_value = Unk_ShooterNpc(m_hNpc)->field_5b0;
    else if (Unk_ShooterHandleValid(m_hPhantomShooter))
        r.m_value = *(const I32*)((const U8*)Unk_ShooterPhantom(m_hPhantomShooter) + 0x3d8);
    return r;
}

// @func 0x001b17b0
bool Unk_Shooter::sub_01b17b0() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return (Unk_ShooterNpc(m_hNpc)->field_494 & 2) != 0;
    return false;
}

// @func 0x001b1840
// Slot +0x370 of the NPC or of the phantom shooter's process.
void* Unk_Shooter::GetVoxController() const
{
    Process* p;
    if (Unk_ShooterHandleValid(m_hNpc)) {
        p = Unk_ShooterProcess(m_hNpc);
    } else {
        RECON_ASSERT(Unk_ShooterHandleValid(m_hPhantomShooter), "m_hPhantomShooter.HandleValid()",
                     SHOOTER_FILE, "GetVoxController", 0x7d);
        p = Unk_ShooterProcess(m_hPhantomShooter);
    }
    return UNK_VCALL(void*, p, 0x370)(p);
}

// @func 0x001b19a0
void* Unk_Shooter::sub_01b19a0() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return *(void* const*)((const U8*)Unk_ShooterNpc(m_hNpc) + 0x610);
    return NULL;
}

// @func 0x001b1a30
Unk_Vec4 Unk_Shooter::sub_01b1a30() const
{
    Unk_Vec4 r = _mm_setzero_ps();
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        r = UNK_VCALL(Unk_Vec4, pNpc, 0x9a0)(pNpc);
    } else if (Unk_ShooterHandleValid(m_hPhantomShooter)) {
        r = sub_008d710(Unk_ShooterPhantom(m_hPhantomShooter));
    }
    return r;
}

// @func 0x001b1b50
Unk_Vec4 Unk_Shooter::sub_01b1b50() const
{
    Unk_Vec4 r = _mm_setzero_ps();
    if (Unk_ShooterHandleValid(m_hNpc))
        r = sub_086b5d0(Unk_ShooterNpc(m_hNpc));
    else if (Unk_ShooterHandleValid(m_hPhantomShooter))
        r = sub_008d3f0(Unk_ShooterPhantom(m_hPhantomShooter));
    return r;
}

// @func 0x001b1c70
void Unk_Shooter::sub_01b1c70(const Unk_Vec4* pPos) const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        sub_086b4c0(Unk_ShooterNpc(m_hNpc), "", 0, "", pPos, 0);
    else if (Unk_ShooterHandleValid(m_hPhantomShooter))
        sub_008d360(Unk_ShooterPhantom(m_hPhantomShooter), pPos);
}

// @func 0x001b1d80
bool Unk_Shooter::sub_01b1d80() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return sub_0869230(Unk_ShooterNpc(m_hNpc));
    return false;
}

// @func 0x001b1e10
Unk_Vec4 Unk_Shooter::GetDefaultLookAtPosWs() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return sub_086afb0(Unk_ShooterNpc(m_hNpc));
    RECON_ASSERT(Unk_ShooterHandleValid(m_hPhantomShooter), "m_hPhantomShooter.HandleValid()",
                 SHOOTER_FILE, "GetDefaultLookAtPosWs", 0xb6);
    return sub_008d850(Unk_ShooterPhantom(m_hPhantomShooter));
}

// @func 0x001b1f80
Process* Unk_Shooter::sub_01b1f80() const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        return UNK_VCALL(Process*, pNpc, 0x718)(pNpc);
    }
    if (Unk_ShooterHandleValid(m_hPhantomShooter))
        return sub_008d670(Unk_ShooterPhantom(m_hPhantomShooter));
    return NULL;
}

// @func 0x001b2080
Unk_Vec4 Unk_Shooter::sub_01b2080() const
{
    Unk_Vec4 r = _mm_setzero_ps();
    if (Unk_ShooterHandleValid(m_hNpc))
        r = sub_00baca0(Unk_ShooterNpc(m_hNpc));
    else if (Unk_ShooterHandleValid(m_hPhantomShooter))
        r = sub_008d900(Unk_ShooterPhantom(m_hPhantomShooter));
    return r;
}

// @func 0x001b21a0
void Unk_Shooter::sub_01b21a0(void* p) const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        UNK_VCALL(void, pNpc, 0xa10, void*)(pNpc, p);
    } else if (Unk_ShooterHandleValid(m_hPhantomShooter)) {
        sub_008d9c0(Unk_ShooterPhantom(m_hPhantomShooter), p);
    }
}

// @func 0x001b22b0
// NPC only: a point for pTarget (sub_00ae460) brought into the NPC's parent space, passed on to
// sub_00ba300 (slot +0xc78).  XMM0 starts at 1.0f (0x1b22c4) and carries the result
// of the virtual call for valid NPCs. The caller compares this float at 0x1d2bd7.
float Unk_Shooter::sub_01b22b0(Process* pTarget, const void* a2, void* a3) const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        const Locator* pParent = ((NdLocatableObject*)pNpc)->m_boundFrame.GetParentSpace();
        Unk_Vec4 posWs = sub_00ae460(pNpc, pTarget, 0, false);
        Unk_Vec4 posPs = UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(posWs.m, pParent->m_pos.m));
        return sub_00ba300(pNpc, pTarget, &posPs, a2, a3);
    }
    return 1.0f;
}

// @func 0x001b2400
U32 Unk_Shooter::sub_01b2400(Process* pTarget, bool b, float f) const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        return UNK_VCALL(U32, pNpc, 0xd58, Process*, bool, I32, float)(pNpc, pTarget, b, 0, f);
    }
    if (Unk_ShooterHandleValid(m_hPhantomShooter))
        return sub_008dfb0(Unk_ShooterPhantom(m_hPhantomShooter), pTarget, b, f);
    return 0;
}

// @func 0x001b2550
bool Unk_Shooter::sub_01b2550() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return sub_00ba380(Unk_ShooterNpc(m_hNpc));
    return true;
}

// @func 0x001b25d0
void Unk_Shooter::sub_01b25d0(U32 a1, bool a2) const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        UNK_VCALL(void, pNpc, 0xa18, U32, bool)(pNpc, a1, a2);
    } else if (Unk_ShooterHandleValid(m_hPhantomShooter)) {
        sub_008dcc0(Unk_ShooterPhantom(m_hPhantomShooter), a1, a2);
    }
}

// @func 0x001b2700
Unk_Vec4 Unk_Shooter::sub_01b2700() const
{
    Unk_Vec4 r = _mm_setzero_ps();
    if (Unk_ShooterHandleValid(m_hNpc))
        r = sub_00adf60(Unk_ShooterNpc(m_hNpc));
    else if (Unk_ShooterHandleValid(m_hPhantomShooter))
        r = sub_008e020(Unk_ShooterPhantom(m_hPhantomShooter));
    return r;
}

// @func 0x001b2820
bool Unk_Shooter::sub_01b2820(bool a1, bool a2) const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return sub_00ada10(Unk_ShooterNpc(m_hNpc), a1, a2);
    return true;
}

// @func 0x001b28c0
// The NPC's configuration (npc.h GetConfiguration, inlined with its assert) or the phantom
// shooter's (+0x400).
const void* Unk_Shooter::GetConfiguration() const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        RECON_ASSERT(*(void* const*)((const U8*)pNpc + 0xf30), "m_pConfiguration", NPC_H, "GetConfiguration", 0x303);
        return *(void* const*)((const U8*)pNpc + 0xf30);
    }
    RECON_ASSERT(Unk_ShooterHandleValid(m_hPhantomShooter), "m_hPhantomShooter.HandleValid()",
                 SHOOTER_FILE, "GetConfiguration", 0x141);
    return sub_008e010(Unk_ShooterPhantom(m_hPhantomShooter));
}

// @func 0x001b2a60
void* Unk_Shooter::sub_01b2a60() const
{
    if (Unk_ShooterHandleValid(m_hNpc))
        return *(void* const*)((const U8*)Unk_ShooterNpc(m_hNpc) + 0xf18);
    return NULL;
}

// @func 0x001b2af0
// Ray of the NPC's ray caster (npc.h GetRayCaster, inlined with its assert) or of the phantom
// shooter.  Returned by reference: neither callee is tail-called (0x1b2bc1, 0x1b2c94), as when
// the return attributes (reference vs pointer) differ.  INFERRED.
Unk_Ray& Unk_Shooter::GetRay(U32 index) const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        RECON_ASSERT(*(Unk_RayCaster* const*)((const U8*)pNpc + 0xf38), "m_pRayCaster", NPC_H, "GetRayCaster", 0x306);
        return *(*(Unk_RayCaster* const*)((const U8*)pNpc + 0xf38))->GetRay(index);
    }
    RECON_ASSERT(Unk_ShooterHandleValid(m_hPhantomShooter), "m_hPhantomShooter.HandleValid()",
                 SHOOTER_FILE, "GetRay", 0x151);
    return *sub_008e0b0(Unk_ShooterPhantom(m_hPhantomShooter), index);
}

// @func 0x001b2cb0
// NPC slot +0x9b8 asked with a stack pair {0, 1} and 1; false without an NPC.  Meaning of the
// pair UNRESOLVED.  The pair is built in registers (0x1b2cb9 vmovq/vpslldq), i.e. two element
// stores, not a constant-initialised array.
bool Unk_Shooter::sub_01b2cb0() const
{
    U64 args[2];
    args[0] = 0;
    args[1] = 1;
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        return UNK_VCALL(bool, pNpc, 0x9b8, const U64*, I32)(pNpc, args, 1);
    }
    return false;
}

// @func 0x001b2d60
// bool: the slot +0x9c0 call is not tail-called (0x1b2dd2) and each false path sets eax only,
// the shape of a zeroext bool return.
bool Unk_Shooter::sub_01b2d60() const
{
    if (Unk_ShooterHandleValid(m_hNpc)) {
        Character* pNpc = Unk_ShooterNpc(m_hNpc);
        return UNK_VCALL(bool, pNpc, 0x9c0)(pNpc);
    }
    return 0;
}
