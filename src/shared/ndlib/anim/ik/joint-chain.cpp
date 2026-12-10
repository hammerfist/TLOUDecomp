// shared/src/ndlib/anim/ik/joint-chain.cpp (TU 1133, 0xa16480..0xa1a923, 95 functions).
// Reconstruction by o55-ndanim-10 (partial).  Path from the assert strings ('...anim/ik/joint-chain.cpp').
//
// Joint chains used by the IK solvers (armik.cpp, footik.cpp, jacobian-ik.cpp, leg IK).  A chain
// is a list of skeleton joints (m_20, skeleton joint index per chain joint, m_numJoints of them)
// of an owner process (handle m_08/m_10) with a joint data block (m_jointData: local and world
// locators, per-joint lengths, valid flags) and an optional limit table (m_30, one
// Unk_JointLimitData per joint, applied through ApplyJointLimit in joint-limits.cpp).
// Classes (unk/anim-layer.h): the base Unk_JointChainBase (vtable 0x14eb668), the linear chain
// Unk_JointChain (vtable 0x14eb6e0, type 2: parent of joint j is j - 1, world locators valid
// below m_38) and Unk_JointChain_14eb760 (type 1: explicit parent table and valid flags).
//
// Names with image evidence: GetJointLocLs (assert function), m_jointData, m_numJoints,
// m_jointValid (assert expressions).  Everything else is a placeholder; roles are INFERRED.
//
// Not reconstructed (claims released): the solver-side functions 0xa169a0..0xa16ed0,
// 0xa174b0, 0xa17910..0xa186c0, 0xa18900..0xa19120, 0xa192b0, 0xa194a0 (SetJointScaleIndex),
// 0xa195a0, 0xa196a0 (slot 7 signature UNRESOLVED), 0xa19730, 0xa197e0, 0xa19a60, 0xa19c00,
// 0xa19d50, 0xa19e60, the Unk_JointChain_14eb760 slots other than 4/10/11, the class of vtable
// 0x14eb7e8 (0xa16660, 0xa1a800, 0xa1a840, 0xa1a850) and the empty functions 0xa16670 (TU
// static initialiser), 0xa16680, 0xa19ff0, 0xa1a000.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle
#include "unk/state-script.h"     // Unk_ScriptPointer, Unk_ScriptPointerGet
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[])
#include "unk/gamelib-script.h"   // sub_07dea90
#include "unk/anim-layer.h"       // joint chain classes, Unk_AnimData, Unk_JointLimitData

#define JOINT_CHAIN_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/ik/joint-chain.cpp"

// @func 0x00a16480 sym=_ZL11sub_0a16480PcmPKcz
// @func 0x00a16540 sym=_ZL11sub_0a16540PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a16480, sub_0a16540)

// ---- file-local layouts (only this TU touches them) ----

// Limit table of a chain (m_30): a DC symbol and one limit record per chain joint.
// [V 0xa170e0 (script pointer get), 0xa166d0 (destructor), 0xa167f0 (relocate), 0xa19910]
struct Unk_JointChainLimits
{
    Unk_ScriptPointer   m_def;       // +0x00 [V 0xa170e0]
    Unk_JointLimitData* m_pLimits;   // +0x18 [V 0xa1991d] m_numJoints entries
};

// Joint-name table entry of the anim data (Unk_AnimData::m_58, 0x10 bytes, id first).
// [V 0xa172b9, 0xa19be9]
struct Unk_JointIdEntry
{
    uint32_t m_id;
    uint32_t pad_04[3];
};

// Header of Unk_AnimData::m_28.m_00: +0x0e is the number of skeleton joints. [V 0xa19bd7]
struct Unk_AnimJointHeader
{
    uint8_t  pad_00[0xe];
    uint16_t m_numJoints;
};

// Joint selection handed to sub_0a199d0: m_48 records of 0x30 bytes at m_40, each starting with
// a chain joint index.  Class UNRESOLVED.  [V 0xa199e7, 0xa19a00]
struct Unk_JointChainLimitSelEntry
{
    int32_t m_joint;
    uint8_t pad_04[0x2c];
};
struct Unk_JointChainLimitSel
{
    uint8_t                      pad_00[0x40];
    Unk_JointChainLimitSelEntry* m_pEntries;   // +0x40
    int32_t                      m_count;      // +0x48
};

// In-range pointer fix-up (char* compares reproduce the original branch order).
template <typename T>
static inline void RelocateChainPtr(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// ---- Unk_JointChainBase ----

// @func 0x00a16690
// Inlined into every derived constructor; this out-of-line copy has no caller.
Unk_JointChainBase::Unk_JointChainBase()
    : m_08(NULL), m_10(0), m_type(0), m_numJoints(0), m_20(NULL), m_jointData(NULL), m_30(NULL)
{
}

// @func 0x00a166d0
// Frees the joint index array and the limit table (three arrays per joint record, the record
// array, the table itself).
Unk_JointChainBase::~Unk_JointChainBase()
{
    if (m_20)
        sub_0c81070(m_20);
    if (m_30) {
        for (int i = 0; i < m_numJoints; i++) {
            if (m_30->m_pLimits[i].m_ptrs[0])
                sub_0c81070(m_30->m_pLimits[i].m_ptrs[0]);
            if (m_30->m_pLimits[i].m_ptrs[1])
                sub_0c81070(m_30->m_pLimits[i].m_ptrs[1]);
            if (m_30->m_pLimits[i].m_ptrs[2])
                sub_0c81070(m_30->m_pLimits[i].m_ptrs[2]);
        }
        if (m_30->m_pLimits)
            sub_0c81070(m_30->m_pLimits);
        delete m_30;
    }
}

// @func 0x00a167b0 sym=_ZN18Unk_JointChainBaseD0Ev

// @func 0x00a167d0
bool Unk_JointChainBase::Init(Process* pObj)
{
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (pObj) {
        pRec = pObj->m_pHandle;
        id = pObj->field_8c;
    }
    m_08 = pRec;
    m_10 = id;
    return true;
}

// @func 0x00a167f0
// Relocate: the joint index array, the limit table (three pointers per record, the record
// array, the table), the joint data block (five arrays, the block).
void Unk_JointChainBase::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    RelocateChainPtr(m_20, delta, lo, hi);
    if (m_30) {
        for (int64_t i = 0; i < m_numJoints; i++) {
            RelocateChainPtr(m_30->m_pLimits[i].m_ptrs[0], delta, lo, hi);
            RelocateChainPtr(m_30->m_pLimits[i].m_ptrs[1], delta, lo, hi);
            RelocateChainPtr(m_30->m_pLimits[i].m_ptrs[2], delta, lo, hi);
        }
        RelocateChainPtr(m_30->m_pLimits, delta, lo, hi);
        RelocateChainPtr(m_30, delta, lo, hi);
    }
    if (m_jointData) {
        RelocateChainPtr(m_jointData->m_jointLocLs, delta, lo, hi);
        RelocateChainPtr(m_jointData->m_jointLocWs, delta, lo, hi);
        RelocateChainPtr(m_jointData->m_10, delta, lo, hi);
        RelocateChainPtr(m_jointData->m_18, delta, lo, hi);
        RelocateChainPtr(m_jointData->m_jointValid, delta, lo, hi);
        RelocateChainPtr(m_jointData, delta, lo, hi);
    }
}

// @func 0x00a170e0
// Value of the limit table's DC symbol (NULL without a table).
void* sub_0a170e0(Unk_JointChainBase* pChain)
{
    Unk_JointChainLimits* pLimits = pChain->m_30;
    if (!pLimits)
        return NULL;
    return Unk_ScriptPointerGet(&pLimits->m_def);
}

// @func 0x00a17130
// Owner process (handle m_08 / id m_10), with the process access hooks.
Process* sub_0a17130(Unk_JointChainBase* pChain)
{
    return Unk_ProcessFromHandle(pChain->m_08, pChain->m_10);
}

// @func 0x00a171b0
int32_t sub_0a171b0(Unk_JointChainBase* pChain, int joint)
{
    return pChain->m_20[joint];
}

// @func 0x00a171c0
int sub_0a171c0(const Unk_JointChainBase* pChain, int skelJoint)
{
    for (uint32_t i = 0; i < (uint32_t)pChain->m_numJoints; i++) {
        if (pChain->m_20[i] == skelJoint)
            return i;
    }
    return -1;
}

// @func 0x00a17200
// Chain joint whose skeleton joint has the name id `jointName`; joint 0 is never matched.
int32_t sub_0a17200(Unk_JointChainBase* pChain, uint32_t jointName)
{
    Process* pObj = Unk_ProcessFromHandle(pChain->m_08, pChain->m_10);
    if (pObj) {
        Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
        for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
            if (((const Unk_JointIdEntry*)pAnim->m_58)[pChain->m_20[i]].m_id == jointName)
                return i;
        }
    }
    return -1;
}

// @func 0x00a172e0
// Skeleton joint of a joint name id, -1 when not in the chain (or chain joint 0).
int sub_0a172e0(Unk_JointChainBase* pChain, uint32_t jointName)
{
    int joint = sub_0a17200(pChain, jointName);
    if (joint > 0)
        return pChain->m_20[joint];
    return -1;
}

// @func 0x00a17310
bool sub_0a17310(Unk_JointChainBase* pChain, int joint, int childJoint)
{
    for (int j = childJoint; j >= 0; j = pChain->vf_20(j)) {
        if (j == joint)
            return true;
    }
    return false;
}

// @func 0x00a17360
// Name: GetJointLocLs [string-evidence: assert function string].
const Locator* GetJointLocLs(const Unk_JointChainBase* pChain, int jointOffset)
{
    RECON_ASSERT(pChain->m_jointData, "m_jointData", JOINT_CHAIN_FILE, "GetJointLocLs", 0x12d);
    RECON_ASSERT(jointOffset >= 0 && jointOffset < pChain->m_numJoints,
                 "jointOffset >= 0 && jointOffset < m_numJoints", JOINT_CHAIN_FILE, "GetJointLocLs", 0x12e);
    RECON_ASSERT(pChain->m_jointData->m_jointValid, "m_jointData->m_jointValid", JOINT_CHAIN_FILE,
                 "GetJointLocLs", 0x12f);
    RECON_ASSERT(pChain->m_jointData->m_jointValid[jointOffset], "m_jointData->m_jointValid[jointOffset]",
                 JOINT_CHAIN_FILE, "GetJointLocLs", 0x130);
    return &pChain->m_jointData->m_jointLocLs[jointOffset];
}

// @func 0x00a17480
// World locator of `joint` ([0] position, [1] rotation), brought up to date by slot 8.
const Unk_Vec4* sub_0a17480(Unk_JointChainBase* pChain, int joint)
{
    pChain->vf_40(joint);
    return &pChain->m_jointData->m_jointLocWs[joint].m_pos;
}

// @func 0x00a17660
const Locator* sub_0a17660(const Unk_JointChainBase* pChain, int skelJoint)
{
    return GetJointLocLs(pChain, sub_0a171c0(pChain, skelJoint));
}

// @func 0x00a176b0
const Unk_Vec4* sub_0a176b0(Unk_JointChainBase* pChain, int skelJoint)
{
    return sub_0a17480(pChain, sub_0a171c0(pChain, skelJoint));
}

// @func 0x00a17710
Locator sub_0a17710(Unk_JointChainBase* pChain, int skelJoint)
{
    return sub_0a174b0(pChain, sub_0a171c0(pChain, skelJoint));
}

// @func 0x00a17760
const Unk_Vec4* sub_0a17760(Unk_JointChainBase* pChain, uint32_t jointName)
{
    return sub_0a17480(pChain, sub_0a17200(pChain, jointName));
}

// @func 0x00a17830
// Sum of m_18 over childJoint and its parents up to (not including) `joint`.
float sub_0a17830(Unk_JointChainBase* pChain, int joint, int childJoint)
{
    float sum = 0.0f;
    for (int j = childJoint; j >= 0 && j != joint; j = pChain->vf_20(j))
        sum += pChain->m_jointData->m_18[j];
    return sum;
}

// @func 0x00a178a0
float sub_0a178a0(const Unk_JointChainBase* pChain)
{
    return pChain->m_jointData->m_28;
}

// @func 0x00a178b0
// True when the skeleton joint of every chain joint but the first lies in
// [firstJoint, firstJoint + 128) and its bit (MSB first in 64-bit words) is set in pBits.
bool sub_0a178b0(const Unk_JointChainBase* pChain, const uint64_t* pBits, int firstJoint)
{
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        uint32_t bit = pChain->m_20[i] - firstJoint;
        if (bit > 0x7f)
            return false;
        if (!(pBits[bit >> 6] & (0x8000000000000000ull >> (bit & 63))))
            return false;
    }
    return true;
}

// @func 0x00a188c0
const Unk_Vec4* sub_0a188c0(Unk_JointChainBase* pChain, int joint)
{
    return sub_0a17480(pChain, pChain->vf_20(joint));
}

// @func 0x00a190f0
void sub_0a190f0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag)
{
    pChain->m_jointData->m_jointLocLs[joint].m_rot = rot;
    pChain->vf_48(joint, flag);
}

// @func 0x00a19270
void sub_0a19270(Unk_JointChainBase* pChain, int joint, const Locator& loc, bool flag)
{
    pChain->m_jointData->m_jointLocLs[joint] = loc;
    pChain->vf_48(joint, flag);
}

// @func 0x00a19430
void sub_0a19430(Unk_JointChainBase* pChain, int skelJoint, const Locator& loc, bool flag)
{
    sub_0a19270(pChain, sub_0a171c0(pChain, skelJoint), loc, flag);
}

// @func 0x00a19910
void sub_0a19910(Unk_JointChainBase* pChain, int joint)
{
    Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[joint];
    if (pLimit->m_type != 0) {
        uint8_t scratch[0x50];
        ApplyJointLimit(pChain, pLimit, 0, joint, scratch);
    }
}

// @func 0x00a19950
void sub_0a19950(Unk_JointChainBase* pChain)
{
    uint8_t scratch[0x50];
    for (int64_t i = 1; i < pChain->m_numJoints; i++) {
        Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[i];
        if (pLimit->m_type != 0)
            ApplyJointLimit(pChain, pLimit, 0, (int)i, scratch);
    }
}

// @func 0x00a199d0
void sub_0a199d0(Unk_JointChainBase* pChain, const Unk_JointChainLimitSel* pSel)
{
    uint8_t scratch[0x50];
    for (int64_t i = 0; i < pSel->m_count; i++) {
        int joint = pSel->m_pEntries[i].m_joint;
        Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[joint];
        if (pLimit->m_type != 0)
            ApplyJointLimit(pChain, pLimit, 0, joint, scratch);
    }
}

// ---- Unk_JointChain (vtable 0x14eb6e0) ----

// @func 0x00a19b50
Unk_JointChain::Unk_JointChain()
{
    m_type = 2;
    m_38 = -1;
}

// @func 0x00a19ba0
// Chain over the whole skeleton: from the first to the last joint of the name table.
bool Unk_JointChain::Init(Process* pObj)
{
    Unk_JointChainBase::Init(pObj);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    uint16_t numJoints = ((const Unk_AnimJointHeader*)pAnim->m_28.m_00)->m_numJoints;
    const Unk_JointIdEntry* pIds = (const Unk_JointIdEntry*)pAnim->m_58;
    return Init(pObj, pIds[0].m_id, pIds[numJoints - 1].m_id);
}

// @func 0x00a19d30
int Unk_JointChain::vf_20(int joint)
{
    return joint - 1;
}

// @func 0x00a19d40
void Unk_JointChain::vf_30()
{
}

// @func 0x00a19fb0
void Unk_JointChain::vf_48(int joint, bool flag)
{
    m_38 = m_38 > joint ? joint : m_38;
}

// @func 0x00a19fc0
void Unk_JointChain::vf_60()
{
    m_38 = 1;
}

// @func 0x00a19fd0
bool Unk_JointChain::vf_50(int joint)
{
    return m_38 > joint;
}

// @func 0x00a19fe0
void Unk_JointChain::vf_58(int joint)
{
    m_38 = joint + 1;
}

// ---- Unk_JointChain_14eb760 (vtable 0x14eb760) ----

// @func 0x00a1a010
Unk_JointChain_14eb760::Unk_JointChain_14eb760()
    : m_parents(NULL), m_valid(NULL)
{
    m_type = 1;
}

// @func 0x00a1a050
// Frees the parent table only (m_valid is left alone, as in the original).
Unk_JointChain_14eb760::~Unk_JointChain_14eb760()
{
    if (m_parents)
        sub_0c81070(m_parents);
}

// @func 0x00a1a090 sym=_ZN22Unk_JointChain_14eb760D0Ev

// @func 0x00a1a540
int Unk_JointChain_14eb760::vf_20(int joint)
{
    return m_parents[joint];
}

// @func 0x00a1a7e0
bool Unk_JointChain_14eb760::vf_50(int joint)
{
    return m_valid[joint];
}

// @func 0x00a1a7f0
void Unk_JointChain_14eb760::vf_58(int joint)
{
    m_valid[joint] = true;
}

// Unk_JointChain's implicit destructor, emitted here with its vtable.
// @func 0x00a1a860 sym=_ZN14Unk_JointChainD2Ev
// @func 0x00a1a870 sym=_ZN14Unk_JointChainD0Ev
