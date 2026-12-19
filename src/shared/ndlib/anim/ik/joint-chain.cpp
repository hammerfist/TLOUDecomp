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
// o55-ndanim-24 (second pass) added the remaining 48 functions: limit table setup (0xa169a0,
// 0xa16ed0), bind-pose and name accessors, joint data from transform arrays or the owner's joint
// cache and the write-back (0xa17910..0xa182a0), slot 5 release (0xa184e0), UpdateAllJointLocsWs,
// the rotate / translate / set-world helpers (0xa186c0..0xa192b0), SetJointScaleIndex, the
// joint matrix and its inverse, slot 7 (0xa19a60: compose parent * local, resolving its
// signature), Unk_JointChain's Init(start, end) and slot 8, the JointTree slots (the class of
// vtable 0x14eb760 is JointTree [assert message]; slots 12-14 signatures resolved: slot 12 takes
// the joint count, slot 13 is a variadic Init forwarding to slot 14), the class of vtable
// 0x14eb7e8 (Unk_14eb7e8 below) and the empty functions.  Unk_JointChain::vf_60 now takes the
// joint count (slot 12 signature, [V 0xa179e9]); its body is unchanged.  Names with evidence
// added: UpdateAllJointLocsWs, SetJointScaleIndex (assert function strings).
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle
#include "unk/state-script.h"     // Unk_ScriptPointer, Unk_ScriptPointerGet
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[])
#include "unk/gamelib-script.h"   // sub_07dea90
#include "unk/anim-layer.h"       // joint chain classes, Unk_AnimData, Unk_JointLimitData
#include "unk/bound-frame.h"      // Locator, BoundFrame::GetLocatorWs, UnkQ_* (o55-ndanim-24)
#include "unk/game-object.h"      // NdLocatableObject::m_boundFrame, NdGameObject, sub_07dcab0
#include "unk/ndphys.h"           // sub_09bb0b0 (bind pose), Unk_JointParams, sub_09f6e60
#include "unk/job.h"              // GetActiveJobId
#include "unk/msg.h"              // ScopedTempAllocator, sub_0c79540; unk/startup.h: PushAllocator, sub_0c7d170

#define JOINT_CHAIN_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/ik/joint-chain.cpp"

// @func 0x00a16480 sym=_ZL11sub_0a16480PcmPKcz
// @func 0x00a16540 sym=_ZL11sub_0a16540PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a16480, sub_0a16540)

// ---- file-local layouts (only this TU touches them) ----

// Limit table of a chain (m_30): a DC symbol and one limit record per chain joint.
// [V 0xa170e0 (script pointer get), 0xa166d0 (destructor), 0xa167f0 (relocate), 0xa19910]
struct Unk_JointChainLimits
{
    // [V 0xa169d4] (inlined; o55-ndanim-24)
    Unk_JointChainLimits()
    {
        m_def.m_ptr = NULL;
        m_def.m_loadCount = -1;
        m_def.m_id = 0;
        m_def.m_pInfo = NULL;
    }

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
// +0x0c: joint count of the parent walk (sub_09f6e20) [V 0xa1a212] (o55-ndanim-24).
struct Unk_AnimJointHeader
{
    uint8_t  pad_00[0xc];
    uint16_t m_0c;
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

// Class of vtable 0x14eb7e8 (8 slots; its constructor 0xa1a800 has no caller).  Slots 0/1 are
// the destructor pair (0xa16660 empty, 0xa1a850 operator delete), slot 5 is 0xa1a840.  Slots 2,
// 3, 4, 6 and 7 are empty functions emitted in TUs 16, 10, 16, 60 and 10 (0x2de60, 0x17f00,
// 0x2de70, 0x56680, 0x17f20), so they are inline virtuals of a base class from a shared header.
// The constructor stores +0x08..+0x28, then the vtable, then +0x2c: the base constructor
// (inlined) initialises +0x08..+0x28 and the derived class adds +0x2c.  Names and signatures of
// both classes are UNRESOLVED (the empty slots take no visible arguments).  Only this TU touches
// them.  (o55-ndanim-24)
class Unk_14eb7e8Base
{
public:
    Unk_14eb7e8Base() : m_08(0), m_10(0), m_18(0), m_20(""), m_28(0) {}
    virtual ~Unk_14eb7e8Base() {}
    virtual void vf_10() {}         // 2  0x2de60 (TU 16 copy)
    virtual void vf_18() {}         // 3  0x17f00 (TU 10 copy)
    virtual void vf_20() {}         // 4  0x2de70 (TU 16 copy)
    virtual void vf_28();           // 5  base implementation UNRESOLVED (overridden below)
    virtual void vf_30() {}         // 6  0x56680 (TU 60 copy)
    virtual void vf_38() {}         // 7  0x17f20 (TU 10 copy)

    uint64_t    m_08;     // +0x08 [V 0xa1a812] 0
    uint64_t    m_10;     // +0x10 [V 0xa1a812] 0
    uint32_t    m_18;     // +0x18 [V 0xa1a817] 0
    uint32_t    pad_1c;
    const char* m_20;     // +0x20 [V 0xa1a81e] ""
    uint32_t    m_28;     // +0x28 [V 0xa1a822] 0
};
class Unk_14eb7e8 : public Unk_14eb7e8Base
{
public:
    Unk_14eb7e8();                  // 0xa1a800
    virtual ~Unk_14eb7e8();         // 0, 1  0xa16660, 0xa1a850
    virtual void vf_28();           // 5  0xa1a840

    uint32_t    m_2c;     // +0x2c [V 0xa1a830] 0; 2 after slot 5 [V 0xa1a840]
};

// ---- math helpers (operation order as inlined in this TU; o55-ndanim-24) ----

// pOut = parentWs * jointLs, the local position (w = 1) scaled by the chain's uniform scale
// m_28.  Inlined in vf_38 (0xa19a60), both vf_40 overrides and sub_0a19d50.
static inline void JointChain_Compose(const Unk_JointChainData* pData, const Locator& parentWs,
                                      const Locator& jointLs, Locator* pOut)
{
    __m128 v = _mm_mul_ps(_mm_blend_ps(jointLs.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8),
                          _mm_set1_ps(pData->m_28));
    __m128 r = jointLs.m_rot.m;
    __m128 q = parentWs.m_rot.m;
    pOut->m_pos = _mm_add_ps(UnkQ_Rotate(q, v), parentWs.m_pos.m);
    pOut->m_rot = UnkQ_Mul(q, r);
}

// q / |q| (four-component length, Newton-refined reciprocal square root).
static inline __m128 JointChain_Normalize(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// a + t (b - a).
static inline __m128 JointChain_Lerp(__m128 a, __m128 b, __m128 t)
{
    return _mm_add_ps(a, _mm_mul_ps(t, _mm_sub_ps(b, a)));
}
// Q14: the same blend with the end point first: the original loads b before a here.
static inline __m128 JointChain_LerpB(__m128 b, __m128 a, __m128 t)
{
    return _mm_add_ps(a, _mm_mul_ps(t, _mm_sub_ps(b, a)));
}

// Length of the position part (x, y, z), 0 below FLT_MIN.
static inline float JointChain_Length3(__m128 p)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(p, p)));
}

// a x b through yzx shuffles.
static inline __m128 JointChain_Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
}

// Limit definition of chain joint `joint` (matched by joint name id), NULL when there is none.
// Inlined in sub_0a169a0 and sub_0a16ed0; the name is looked up again for every definition.
static inline const Unk_JointLimitDef* JointChain_FindLimitDef(Unk_JointChainBase* pChain,
                                                               const Unk_JointLimitDefs* pDefs, int joint)
{
    const Unk_JointLimitDef* pDef = NULL;
    for (int64_t k = 0; k < pDefs->m_count; k++) {
        if (sub_0a16e20(pChain, joint) == pDefs->m_pDefs[k].m_jointName) {
            pDef = &pDefs->m_pDefs[k];
            break;
        }
    }
    return pDef;
}

// In-range pointer fix-up (char* compares reproduce the original branch order).
template <typename T>
static inline void RelocateChainPtr(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// ---- Unk_14eb7e8 destructor and empty functions ----

// @func 0x00a16660 sym=_ZN11Unk_14eb7e8D2Ev
// Unk_14eb7e8's (trivial) destructor; its deleting form is 0xa1a850.
Unk_14eb7e8::~Unk_14eb7e8()
{
}

// @func 0x00a16670
// TU static initialiser (called through the init array, 0xd322): empty.  Compiler-generated in
// the original; the global it belongs to is UNRESOLVED.
void sub_0a16670()
{
}

// @func 0x00a16680
// Empty; no caller or table reference, so the owner and parameters are UNRESOLVED.
void sub_0a16680()
{
}

// ---- Unk_JointChainBase ----

// @func 0x00a16690
// Inlined into every derived constructor; this out-of-line copy has no caller.
// Q14: assigning the owner id and handle in the body (in this order) reproduces the store order
// of the inlined copies (0xa19b50); a full initialiser list stores them in member order.
Unk_JointChainBase::Unk_JointChainBase()
    : m_type(0), m_numJoints(0)
{
    m_10 = 0;
    m_08 = NULL;
    m_20 = NULL;
    m_jointData = NULL;
    m_30 = NULL;
}

// @func 0x00a166d0 sym=_ZN18Unk_JointChainBaseD2Ev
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

// @func 0x00a169a0
// Builds the limit table: the DC symbol `limitsName`, one limit record per chain joint holding
// the joint's bind-pose locator (origin / identity for joint 0), and for every joint but the first
// with a definition of at least three points three arrays of that many vectors.  Then sets the
// limits up (sub_0a16ed0).  Roles INFERRED.
void sub_0a169a0(Unk_JointChainBase* pChain, uint32_t limitsName)
{
    Unk_JointChainLimits* pTable = new Unk_JointChainLimits;
    pChain->m_30 = pTable;
    pTable->m_pLimits = new Unk_JointLimitData[pChain->m_numJoints];
    Unk_ScriptPointer def;
    def.m_ptr = NULL;
    def.m_loadCount = -1;
    def.m_id = limitsName;
    def.m_pInfo = NULL;
    sub_002e8f0(&def);
    pTable->m_def = def;

    for (int64_t i = 0; i < pChain->m_numJoints; i++) {
        Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[i];
        Locator bind;
        if (i > 0)
            bind = sub_0a16d50(pChain, (int)i);
        else
            bind = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        pLimit->m_00 = bind.m_pos;
        pLimit->m_10 = bind.m_rot;
        pLimit->m_20 = _mm_setzero_ps();
        pLimit->m_30 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        memset(pLimit->m_ptrs, 0, 0x38);   // +0x40..+0x77
    }

    if (Unk_ScriptPointerGet(&pChain->m_30->m_def)) {
        const Unk_JointLimitDefs* pDefs = (const Unk_JointLimitDefs*)Unk_ScriptPointerGet(&pChain->m_30->m_def);
        for (int64_t i = 1; i < pChain->m_numJoints; i++) {
            const Unk_JointLimitDef* pDef = JointChain_FindLimitDef(pChain, pDefs, (int)i);
            if (pDef && pDef->m_1c >= 3) {
                int64_t n = pDef->m_1c;
                Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[i];
                pLimit->m_ptrs[0] = new Unk_Vec4[n];
                pLimit->m_ptrs[1] = new Unk_Vec4[n];
                pLimit->m_ptrs[2] = new Unk_Vec4[n];
                pLimit->m_type = (int32_t)n;
            }
        }
    }
    sub_0a16ed0(pChain, true);
}

// INFERRED helper (inlined in the image): the owner process of the chain.
// Q14: the id is read only after the record test (0xa16d6f), as from the handle in memory.
static inline Process* JointChain_Owner(const Unk_JointChainBase* pChain)
{
    Unk_ProcessHandleRec* pRec = pChain->m_08;
    if (!pRec)
        return NULL;
    return Unk_ProcessFromHandle(pRec, pChain->m_10);
}

// @func 0x00a16d50
// Bind-pose (skeleton default) locator of chain joint `joint`.
Locator sub_0a16d50(Unk_JointChainBase* pChain, int joint)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    const Unk_JointParams* pBind = sub_09bb0b0((const Unk_RsxSkel*)pAnim->m_20);
    const Unk_JointParams& j = pBind[pChain->m_20[joint]];
    return Locator(j.m_trans, j.m_rot);
}

// @func 0x00a16e20
// Name id of the skeleton joint of chain joint `joint`.
uint32_t sub_0a16e20(Unk_JointChainBase* pChain, int joint)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    return ((const Unk_JointIdEntry*)pAnim->m_58)[pChain->m_20[joint]].m_id;
}

// @func 0x00a16ed0
// With `setup`, lets sub_0a14900 (joint-limits.cpp) build the limit of every joint but the first
// that has a definition of at least three points, and copies the definition's +0x44 into it.
void sub_0a16ed0(Unk_JointChainBase* pChain, bool setup)
{
    if (pChain->m_30 && Unk_ScriptPointerGet(&pChain->m_30->m_def) && setup) {
        const Unk_JointLimitDefs* pDefs = (const Unk_JointLimitDefs*)Unk_ScriptPointerGet(&pChain->m_30->m_def);
        for (int64_t i = 1; i < pChain->m_numJoints; i++) {
            const Unk_JointLimitDef* pDef = JointChain_FindLimitDef(pChain, pDefs, (int)i);
            if (pDef && pDef->m_1c >= 3) {
                Unk_JointLimitData* pLimit = &pChain->m_30->m_pLimits[i];
                sub_0a14900(pLimit, pDef);
                pLimit->m_74 = pDef->m_44;
            }
        }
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
    return JointChain_Owner(pChain);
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

// @func 0x00a174b0
// Locator of chain joint `joint` relative to the owner (inverse of the owner's world locator
// times the joint's world locator, brought up to date first).
Locator sub_0a174b0(Unk_JointChainBase* pChain, int joint)
{
    pChain->vf_40(joint);
    Locator locWs = pChain->m_jointData->m_jointLocWs[joint];
    Process* pObj = JointChain_Owner(pChain);
    Locator objWs = static_cast<NdLocatableObject*>(pObj)->m_boundFrame.GetLocatorWs();
    __m128 q = objWs.m_rot.m;
    __m128 pos = UnkQ_InvRotate(q, _mm_sub_ps(locWs.m_pos.m, objWs.m_pos.m));
    __m128 rot = UnkQ_Mul(UnkQ_Conj(q), locWs.m_rot.m);
    return Locator(pos, rot);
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

// @func 0x00a17910
// Allocates the joint data block and fills it from a joint transform array indexed by skeleton
// joint - firstJoint (numXforms entries): local locators and scales, valid flags (joint 0 always
// valid, origin / identity when it has no skeleton joint), world locator of joint 0 = its local
// locator, the uniform scale and the scaled joint lengths.  Slot 12 gets the joint count.
void sub_0a17910(Unk_JointChainBase* pChain, const Unk_AnimJointXform* pXforms, int firstJoint,
                 uint32_t numXforms, float scale)
{
    Unk_JointChainData* pData = new Unk_JointChainData;
    pChain->m_jointData = pData;
    int64_t n = pChain->m_numJoints;
    pData->m_jointLocLs = new Locator[n];
    pData->m_jointLocWs = new Locator[n];
    pData->m_10 = new Unk_Vec4[n];
    pData->m_18 = new float[n];
    pData->m_jointValid = new bool[n];
    pChain->vf_60((int)n);

    pData = pChain->m_jointData;
    pData->m_30 = _mm_setzero_ps();
    pData->m_40 = _mm_setzero_ps();
    if (pChain->m_20[0] >= 0) {
        const Unk_AnimJointXform& xf = pXforms[(uint32_t)(pChain->m_20[0] - firstJoint)];
        pData->m_jointLocLs[0] = Locator(xf.m_trans.m, xf.m_rot.m);
        pData->m_10[0] = xf.m_scale;
    } else {
        pData->m_jointLocLs[0] = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    }
    pData->m_jointValid[0] = true;
    pData->m_jointLocWs[0] = pData->m_jointLocLs[0];
    pData->m_28 = scale;
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        uint32_t index = pChain->m_20[i] - firstJoint;
        if (index < numXforms) {
            const Unk_AnimJointXform& xf = pXforms[index];
            pData->m_jointLocLs[i] = Locator(xf.m_trans.m, xf.m_rot.m);
            pData->m_10[i] = xf.m_scale;
            pData->m_jointValid[i] = true;
        } else {
            pData->m_jointValid[i] = false;
        }
    }

    pData->m_18[0] = 0.0f;
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        Unk_JointChainData* d = pChain->m_jointData;
        if (d->m_jointValid[i])
            d->m_18[i] = JointChain_Length3(d->m_jointLocLs[i].m_pos.m) * d->m_28;
        else
            d->m_18[i] = 0.0f;
    }
}

// @func 0x00a17c00
// Blends the transforms of the valid joints (but the first) towards the chain's local locators
// and scales by `t`; with `release`, frees the joint data (slot 5).  numXforms is not read.
void sub_0a17c00(Unk_JointChainBase* pChain, Unk_AnimJointXform* pXforms, int firstJoint,
                 uint32_t numXforms, bool release, float t)
{
    (void)numXforms;
    __m128 tv = _mm_set1_ps(t);
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        if (pChain->m_jointData->m_jointValid[i]) {
            Unk_AnimJointXform* pXf = &pXforms[(uint32_t)(pChain->m_20[i] - firstJoint)];
            Unk_AnimJointXform xf = *pXf;
            const Locator& ls = pChain->m_jointData->m_jointLocLs[i];
            xf.m_trans = JointChain_Lerp(xf.m_trans.m, ls.m_pos.m, tv);
            xf.m_rot = sub_0cd19b0(xf.m_rot, Unk_Vec4(ls.m_rot.m), Unk_Vec4(tv));
            xf.m_scale = JointChain_LerpB(pChain->m_jointData->m_10[i].m, xf.m_scale.m, tv);
            *pXf = xf;
        }
    }
    if (release)
        pChain->vf_28();
}

// @func 0x00a17d80
// Allocates the joint data block and fills it from the owner's joint cache (Unk_AnimData +0x28):
// joint 0 from its cache locator, or the owner's world locator when it has no skeleton joint;
// the uniform scale is joint 0's x scale; every joint valid.
void sub_0a17d80(Unk_JointChain* pChain)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    Unk_JointChainData* pData = new Unk_JointChainData;
    pChain->m_jointData = pData;
    int64_t n = pChain->m_numJoints;
    pData->m_jointLocLs = new Locator[n];
    pData->m_jointLocWs = new Locator[n];
    pData->m_10 = new Unk_Vec4[n];
    pData->m_18 = new float[n];
    pData->m_jointValid = new bool[n];
    pChain->vf_60((int)n);

    pChain->m_jointData->m_30 = _mm_setzero_ps();
    pChain->m_jointData->m_40 = _mm_setzero_ps();
    if (pChain->m_20[0] >= 0) {
        // (explicit argument types: unk/gamelib-script.h declares a second sub_09f6a80 overload)
        const Unk_Vec4* pLoc = sub_09f6a80((const Unk_AnimDataSub28*)&pAnim->m_28, (uint32_t)pChain->m_20[0]);
        pChain->m_jointData->m_jointLocLs[0] = Locator(pLoc[0].m, pLoc[1].m);
        pChain->m_jointData->m_10[0] = sub_09f6c50(&pAnim->m_28, pChain->m_20[0])->m_scale;
    } else {
        pChain->m_jointData->m_jointLocLs[0] = static_cast<NdLocatableObject*>(pObj)->m_boundFrame.GetLocatorWs();
        pChain->m_jointData->m_10[0] = sub_09f6c50(&pAnim->m_28, 0)->m_scale;
    }
    pChain->m_jointData->m_jointValid[0] = true;
    pChain->m_jointData->m_jointLocWs[0] = pChain->m_jointData->m_jointLocLs[0];
    pChain->m_jointData->m_28 = _mm_cvtss_f32(sub_09f6c50(&pAnim->m_28, 0)->m_scale.m);
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        const Unk_AnimJointXform* pXf = sub_09f6c50(&pAnim->m_28, pChain->m_20[i]);
        Unk_JointChainData* d = pChain->m_jointData;
        d->m_jointLocLs[i] = Locator(pXf->m_trans.m, pXf->m_rot.m);
        d->m_10[i] = pXf->m_scale;
        d->m_jointValid[i] = true;
    }

    pChain->m_jointData->m_18[0] = 0.0f;
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        Unk_JointChainData* d = pChain->m_jointData;
        d->m_18[i] = JointChain_Length3(d->m_jointLocLs[i].m_pos.m) * d->m_28;
    }
}

// @func 0x00a180d0
// Writes the valid joints (but the first) back into the owner's joint cache: local locator and
// scale.  With `setRoot`, passes the owner's world locator and the skeleton joint of chain joint
// 1 to sub_09f7310.  Then frees the joint data (slot 5).
void sub_0a180d0(Unk_JointChain* pChain, bool setRoot)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        if (pChain->m_jointData->m_jointValid[i]) {
            int skelJoint = pChain->m_20[i];
            Unk_AnimJointXform xf = *sub_09f6c50(&pAnim->m_28, skelJoint);
            xf.m_trans = pChain->m_jointData->m_jointLocLs[i].m_pos;
            xf.m_rot = pChain->m_jointData->m_jointLocLs[i].m_rot;
            xf.m_scale = pChain->m_jointData->m_10[i];
            sub_09f7160(&pAnim->m_28, skelJoint, &xf);
        }
    }
    if (setRoot) {
        Locator loc = static_cast<NdLocatableObject*>(pObj)->m_boundFrame.GetLocatorWs();
        sub_09f7310(&pAnim->m_28, &loc, pChain->m_20[1]);
    }
    pChain->vf_28();
}

// @func 0x00a182a0
// sub_0a180d0 with the cache transforms blended towards the chain by `t`.
void sub_0a182a0(Unk_JointChain* pChain, bool setRoot, float t)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    __m128 tv = _mm_set1_ps(t);
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        if (pChain->m_jointData->m_jointValid[i]) {
            int skelJoint = pChain->m_20[i];
            Unk_AnimJointXform xf = *sub_09f6c50(&pAnim->m_28, skelJoint);
            const Locator& ls = pChain->m_jointData->m_jointLocLs[i];
            xf.m_trans = JointChain_Lerp(xf.m_trans.m, ls.m_pos.m, tv);
            xf.m_rot = sub_0cd19b0(xf.m_rot, Unk_Vec4(ls.m_rot.m), Unk_Vec4(tv));
            xf.m_scale = JointChain_LerpB(pChain->m_jointData->m_10[i].m, xf.m_scale.m, tv);
            sub_09f7160(&pAnim->m_28, skelJoint, &xf);
        }
    }
    if (setRoot) {
        Unk_AnimDataSub28* pCache = &pAnim->m_28;
        const Locator& loc = static_cast<NdLocatableObject*>(pObj)->m_boundFrame.GetLocatorWs();
        sub_09f7310(pCache, &loc, pChain->m_20[1]);
    }
    pChain->vf_28();
}

// @func 0x00a184e0
// Slot 5: frees the joint data block (four arrays, the block; m_jointValid is not freed) unless
// the current allocator is the one of context 0xb or the calling job's scoped temp block, then
// forgets it in every case.  Allocator roles INFERRED.
void Unk_JointChainBase::vf_28()
{
    if (m_jointData) {
        int64_t jobId = GetActiveJobId();
        Unk_AllocContext context;
        context.field_00 = 0xb;
        Unk_Allocator* pContextAlloc = sub_0c7d170(&context);
        AllocatorHeap* pJobBlock = NULL;
        if (jobId >= 0)
            pJobBlock = sub_0c79540(jobId);
        Unk_Allocator* pCurrent = sub_0c7d340();
        if (pCurrent != pContextAlloc && (void*)pCurrent != (void*)pJobBlock) {
            if (m_jointData->m_jointLocLs)
                sub_0c81070(m_jointData->m_jointLocLs);
            if (m_jointData->m_jointLocWs)
                sub_0c81070(m_jointData->m_jointLocWs);
            if (m_jointData->m_18)
                sub_0c81070(m_jointData->m_18);
            if (m_jointData->m_10)
                sub_0c81070(m_jointData->m_10);
            delete m_jointData;
        }
        m_jointData = NULL;
    }
}

// @func 0x00a185b0
// Name: UpdateAllJointLocsWs [string-evidence: assert function string].  World locators of the
// valid joints (but the first) from their parents' (slot 7), each marked up to date (slot 11).
void UpdateAllJointLocsWs(Unk_JointChainBase* pChain)
{
    for (uint32_t i = 1; i < (uint32_t)pChain->m_numJoints; i++) {
        if (pChain->m_jointData->m_jointValid[i]) {
            int parentOffset = pChain->vf_20(i);
            RECON_ASSERT(parentOffset >= 0, "parentOffset >= 0", JOINT_CHAIN_FILE, "UpdateAllJointLocsWs", 0x2a8);
            Locator jointLs = pChain->m_jointData->m_jointLocLs[i];
            pChain->vf_38(pChain->m_jointData->m_jointLocWs[parentOffset], jointLs,
                          &pChain->m_jointData->m_jointLocWs[i]);
            pChain->vf_58(i);
        }
    }
}

// Inlined in sub_0a186c0 and sub_0a189e0.
static inline Unk_Vec4 JointChain_RotateJointWs(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rotWs,
                                                bool flag)
{
    int parent = pChain->vf_20(joint);
    pChain->vf_40(parent);
    __m128 p = pChain->m_jointData->m_jointLocWs[parent].m_rot.m;
    Unk_Vec4 r = UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(p), rotWs.m), p);
    sub_0a18900(pChain, joint, r, flag);
    return r;
}

// @func 0x00a186c0
// Rotates `joint` by the world-space rotation `rotWs`: the rotation in the parent's frame
// (conj(parent) * rotWs * parent) is applied through sub_0a18900 and returned.
Unk_Vec4 sub_0a186c0(Unk_JointChain* pChain, int joint, const Unk_Vec4& rotWs, bool flag)
{
    return JointChain_RotateJointWs(pChain, joint, rotWs, flag);
}

// @func 0x00a188c0
const Unk_Vec4* sub_0a188c0(Unk_JointChainBase* pChain, int joint)
{
    return sub_0a17480(pChain, pChain->vf_20(joint));
}

// @func 0x00a18900
// Local rotation of `joint` = normalize(rot * local rotation); slot 9 with `flag`.
void sub_0a18900(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag)
{
    Locator& ls = pChain->m_jointData->m_jointLocLs[joint];
    ls.m_rot = JointChain_Normalize(UnkQ_Mul(rot.m, ls.m_rot.m));
    pChain->vf_48(joint, flag);
}

// @func 0x00a189e0
// sub_0a186c0 by skeleton joint (-1 when not in the chain).
Unk_Vec4 sub_0a189e0(Unk_JointChainBase* pChain, int skelJoint, const Unk_Vec4& rotWs, bool flag)
{
    return JointChain_RotateJointWs(pChain, sub_0a171c0(pChain, skelJoint), rotWs, flag);
}

// @func 0x00a18c10
// Local rotation of `joint` = normalize(local rotation * rot); slot 9 with `flag`.
void sub_0a18c10(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag)
{
    Locator& ls = pChain->m_jointData->m_jointLocLs[joint];
    ls.m_rot = JointChain_Normalize(UnkQ_Mul(ls.m_rot.m, rot.m));
    pChain->vf_48(joint, flag);
}

// @func 0x00a18cf0
// Same code as sub_0a18c10 (a second function in the original).
void sub_0a18cf0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag)
{
    Locator& ls = pChain->m_jointData->m_jointLocLs[joint];
    ls.m_rot = JointChain_Normalize(UnkQ_Mul(ls.m_rot.m, rot.m));
    pChain->vf_48(joint, flag);
}

// @func 0x00a18dd0
// Moves `joint` by the world-space offset `offsetWs` (expressed in the parent's frame, added to
// the local position); returns the local offset.
Unk_Vec4 sub_0a18dd0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& offsetWs, bool flag)
{
    int parent = pChain->vf_20(joint);
    pChain->vf_40(parent);
    Unk_JointChainData* pData = pChain->m_jointData;
    Unk_Vec4 offset = UnkQ_InvRotate(pData->m_jointLocWs[parent].m_rot.m, offsetWs.m);
    pData->m_jointLocLs[joint].m_pos = _mm_add_ps(offset.m, pData->m_jointLocLs[joint].m_pos.m);
    pChain->vf_48(joint, flag);
    return offset;
}

// @func 0x00a18ec0
// Moves `joint` by `offsetLs` rotated by its own local rotation; returns the rotated offset.
Unk_Vec4 sub_0a18ec0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& offsetLs, bool flag)
{
    Locator& ls = pChain->m_jointData->m_jointLocLs[joint];
    Unk_Vec4 offset = UnkQ_Rotate(ls.m_rot.m, offsetLs.m);
    ls.m_pos = _mm_add_ps(offset.m, ls.m_pos.m);
    pChain->vf_48(joint, flag);
    return offset;
}

// @func 0x00a18f60
// Applies a local delta locator: translation along the joint's axes (slot 9 without the flag),
// then the rotation (sub_0a18c10 with `flag`).
void sub_0a18f60(Unk_JointChainBase* pChain, int joint, const Locator& delta, bool flag)
{
    sub_0a18ec0(pChain, joint, delta.m_pos, false);
    sub_0a18c10(pChain, joint, delta.m_rot, flag);
}

// @func 0x00a190f0
void sub_0a190f0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag)
{
    pChain->m_jointData->m_jointLocLs[joint].m_rot = rot;
    pChain->vf_48(joint, flag);
}

// @func 0x00a19120
// Sets the world locator of `joint`: its local locator becomes conj(parent) * locWs.
void sub_0a19120(Unk_JointChainBase* pChain, int joint, const Locator& locWs, bool flag)
{
    int parent = pChain->vf_20(joint);
    pChain->vf_40(parent);
    Unk_JointChainData* pData = pChain->m_jointData;
    __m128 q = pData->m_jointLocWs[parent].m_rot.m;
    __m128 pos = UnkQ_InvRotate(q, _mm_sub_ps(locWs.m_pos.m, pData->m_jointLocWs[parent].m_pos.m));
    __m128 rot = UnkQ_Mul(UnkQ_Conj(q), locWs.m_rot.m);
    pData->m_jointLocLs[joint].m_pos = pos;
    pData->m_jointLocLs[joint].m_rot = rot;
    pChain->vf_48(joint, flag);
}

// @func 0x00a19270
void sub_0a19270(Unk_JointChainBase* pChain, int joint, const Locator& loc, bool flag)
{
    pChain->m_jointData->m_jointLocLs[joint] = loc;
    pChain->vf_48(joint, flag);
}

// @func 0x00a192b0
// sub_0a19120 by skeleton joint (-1 when not in the chain).
void sub_0a192b0(Unk_JointChainBase* pChain, int skelJoint, const Locator& locWs, bool flag)
{
    sub_0a19120(pChain, sub_0a171c0(pChain, skelJoint), locWs, flag);
}

// @func 0x00a19430
void sub_0a19430(Unk_JointChainBase* pChain, int skelJoint, const Locator& loc, bool flag)
{
    sub_0a19270(pChain, sub_0a171c0(pChain, skelJoint), loc, flag);
}

// @func 0x00a194a0
// Name: SetJointScaleIndex [string-evidence: assert function string].  Scale of the chain joint
// of skeleton joint `skelJoint`.
void SetJointScaleIndex(Unk_JointChainBase* pChain, int skelJoint, const Unk_Vec4& scale, bool flag)
{
    int offset = sub_0a171c0(pChain, skelJoint);
    RECON_ASSERT(pChain->m_jointData, "m_jointData", JOINT_CHAIN_FILE, "SetJointScaleIndex", 0x32e);
    RECON_ASSERT(offset < pChain->m_numJoints, "offset < GetNumJoints()", JOINT_CHAIN_FILE,
                 "SetJointScaleIndex", 0x32f);
    pChain->m_jointData->m_10[offset] = scale;
    pChain->vf_48(offset, flag);
}

// @func 0x00a195a0
// Moves the chain by `offset`: when chain joint 1 is not skeleton joint 0, joint 0 is moved
// directly (local and world locator); otherwise joint 1 is moved through sub_0a18dd0.
void sub_0a195a0(Unk_JointChain* pChain, const Unk_Vec4& offset, bool flag)
{
    if (pChain->m_20[1] != 0) {
        Unk_JointChainData* pData = pChain->m_jointData;
        pData->m_jointLocLs[0].m_pos = _mm_add_ps(pData->m_jointLocLs[0].m_pos.m, offset.m);
        pData->m_jointLocWs[0] = pData->m_jointLocLs[0];
        pChain->vf_48(1, flag);
    } else {
        sub_0a18dd0(pChain, 1, offset, flag);
    }
}

// @func 0x00a196a0
// World locator `joint` would have with its bind-pose local locator under its current parent.
// The parent's world locator is fetched in the argument list (the slot 7 pointer is loaded
// before it, as in the original).
Locator sub_0a196a0(Unk_JointChainBase* pChain, int joint)
{
    Locator locWs;
    pChain->vf_38(*(const Locator*)sub_0a188c0(pChain, joint), sub_0a16d50(pChain, joint), &locWs);
    return locWs;
}

// @func 0x00a19730
// 4x4 matrix of chain joint `joint` from the owner's joint cache.
void sub_0a19730(Unk_JointChainBase* pChain, int joint, Unk_Mat44* pOut)
{
    Process* pObj = JointChain_Owner(pChain);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dcab0(static_cast<NdGameObject*>(pObj));
    sub_09f6e60(&pAnim->m_28, pOut, pChain->m_20[joint]);
}

// @func 0x00a197e0
// Inverse of the affine joint matrix of sub_0a19730: the adjugate rows of the 3x3 part times a
// Newton-refined reciprocal of the determinant, translation -(t N), row 3 w = 1.
void sub_0a197e0(Unk_JointChainBase* pChain, int joint, Unk_Mat44* pOut)
{
    Unk_Mat44 m;
    sub_0a19730(pChain, joint, &m);
    __m128 r0 = m.row[0].m;
    __m128 r1 = m.row[1].m;
    __m128 r2 = m.row[2].m;
    __m128 zero = _mm_setzero_ps();
    __m128 c01 = JointChain_Cross(r0, r1);
    __m128 c20 = JointChain_Cross(r2, r0);
    __m128 c12 = JointChain_Cross(r1, r2);
    __m128 nt = _mm_sub_ps(zero, m.row[3].m);
    __m128 det = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(r2, c01)));
    __m128 rcp = _mm_rcp_ps(det);
    __m128 inv = _mm_add_ps(rcp, _mm_mul_ps(rcp, _mm_sub_ps(zero, _mm_add_ps(_mm_mul_ps(rcp, det), _mm_set1_ps(-1.0f)))));
    __m128 lo = _mm_unpacklo_ps(c12, c20);
    __m128 hi = _mm_unpackhi_ps(c12, c20);
    __m128 n0 = _mm_shuffle_ps(lo, c01, 0x04);
    __m128 n1 = _mm_shuffle_ps(lo, c01, 0x1e);
    __m128 n2 = _mm_shuffle_ps(hi, c01, 0x24);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nt), n0), _mm_mul_ps(UnkV_Splat1(nt), n1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nt), n2), tr);
    __m128 s = _mm_blend_ps(inv, zero, 8);
    pOut->row[0] = _mm_mul_ps(n0, s);
    pOut->row[1] = _mm_mul_ps(n1, s);
    pOut->row[2] = _mm_mul_ps(n2, s);
    pOut->row[3] = _mm_add_ps(_mm_mul_ps(tr, s), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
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

// @func 0x00a19a60
// Slot 7: *pJointWs = parentWs * jointLs (local position scaled by m_jointData->m_28).
void Unk_JointChainBase::vf_38(const Locator& parentWs, const Locator& jointLs, Locator* pJointWs)
{
    JointChain_Compose(m_jointData, parentWs, jointLs, pJointWs);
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

// @func 0x00a19c00 sym=_ZN14Unk_JointChain4InitEP7Processjj
// Chain from joint name `startJoint` down to `endJoint`: chain joint 0 is the parent of the start
// joint, then the joints from the start to the end joint.  False when the end joint is not below
// the start joint (the joint count is already set, nothing allocated).
bool Unk_JointChain::Init(Process* pObj, uint32_t startJoint, uint32_t endJoint)
{
    Unk_JointChainBase::Init(pObj);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    int start = sub_07e00e0(pObj, startJoint);
    int end = sub_07e00e0(pObj, endJoint);
    int rootParent = sub_09f6e20(&pAnim->m_28, start);
    int16_t n = 2;
    for (int j = end; j != start; n++) {
        if (j < 0)
            return false;
        j = sub_09f6e20(&pAnim->m_28, j);
    }
    m_numJoints = n;
    m_20 = new int16_t[n];
    for (int j = end, k = n - 1; j != -1; k--) {
        m_20[k] = j;
        if (j == start)
            break;
        j = sub_09f6e20(&pAnim->m_28, j);
    }
    m_20[0] = rootParent;
    return true;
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

// @func 0x00a19d50
// World locator of `joint` from the given parent world locator (no caller in the image).
void sub_0a19d50(Unk_JointChainBase* pChain, int joint, const Locator& parentWs)
{
    JointChain_Compose(pChain->m_jointData, parentWs, pChain->m_jointData->m_jointLocLs[joint],
                       &pChain->m_jointData->m_jointLocWs[joint]);
    pChain->vf_58(joint);
}

// @func 0x00a19e60
// Slot 8: world locators from the first stale joint (m_38) up to `joint`, each from joint - 1.
void Unk_JointChain::vf_40(int joint)
{
    for (int j = m_38; j <= joint; j++) {
        JointChain_Compose(m_jointData, m_jointData->m_jointLocWs[j - 1], m_jointData->m_jointLocLs[j],
                           &m_jointData->m_jointLocWs[j]);
        vf_58(j);
    }
}

// @func 0x00a19fb0
void Unk_JointChain::vf_48(int joint, bool flag)
{
    m_38 = m_38 > joint ? joint : m_38;
}

// @func 0x00a19fc0
void Unk_JointChain::vf_60(int numJoints)
{
    (void)numJoints;   // o55-ndanim-24: slot 12 receives the joint count [V 0xa179e9], unused here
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

// @func 0x00a19ff0
// Empty; no caller or table reference, so the owner and parameters are UNRESOLVED.
void sub_0a19ff0()
{
}

// @func 0x00a1a000
// Empty; called on a chain right after sub_0a17d80 (0x6edd6a).
void sub_0a1a000(Unk_JointChain* pChain)
{
    (void)pChain;
}

// ---- Unk_JointChain_14eb760 (vtable 0x14eb760) ----

// @func 0x00a1a010
// Q14: the members are assigned after the type, as the stores at 0xa1a044 order them.
Unk_JointChain_14eb760::Unk_JointChain_14eb760()
{
    m_type = 1;
    m_parents = NULL;
    m_valid = NULL;
}

// @func 0x00a1a050 sym=_ZN22Unk_JointChain_14eb760D2Ev
// Frees the parent table only (m_valid is left alone, as in the original).
Unk_JointChain_14eb760::~Unk_JointChain_14eb760()
{
    if (m_parents)
        sub_0c81070(m_parents);
}

// @func 0x00a1a090 sym=_ZN22Unk_JointChain_14eb760D0Ev

// @func 0x00a1a0d0
// Slot 13: Init from a root joint name and `count` end joint names passed as variadic
// arguments (copied into a stack array), forwarded to slot 14.
bool Unk_JointChain_14eb760::vf_68(Process* pObj, uint32_t rootJoint, int count, ...)
{
    // Q14: 16 spare bytes, then rounded up to 16 [V 0xa1a122..0xa1a14e].
    uint32_t* endJoints = (uint32_t*)(((uintptr_t)__builtin_alloca(count * sizeof(uint32_t) + 0x10) + 0xf) & ~(uintptr_t)0xf);
    va_list args;
    va_start(args, count);
    for (int i = 0; i < count; i++)
        endJoints[i] = va_arg(args, uint32_t);
    va_end(args);
    return vf_70(pObj, rootJoint, count, endJoints);
}

// @func 0x00a1a1c0
// Slot 14: tree of the skeleton joints on the paths from each end joint up to the root joint
// (end joints above the root, or already on a path, are skipped).  Chain joint 0 is the root's
// parent, then the marked joints in skeleton order with their parent chain joint (-1 for none).
// The mark array lives in a scoped temp allocator; the chain arrays go to the allocator that was
// current on entry.  False when the root joint is missing.
bool Unk_JointChain_14eb760::vf_70(Process* pObj, uint32_t rootJoint, int count, const uint32_t* pEndJoints)
{
    Unk_JointChainBase::Init(pObj);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
    uint32_t numSkelJoints = ((const Unk_AnimJointHeader*)pAnim->m_28.m_00)->m_0c;
    Unk_Allocator* pAlloc = sub_0c7d340();
    bool result;
    {
        ScopedTempAllocator scratch("", 0, "");
        bool* pMarked = new bool[numSkelJoints];
        PushAllocator(pAlloc, "", 0, "");
        memset(pMarked, 0, numSkelJoints);
        // UNRESOLVED: the count is read again and compared with its first read (as in the original).
        if (((const Unk_AnimJointHeader*)pAnim->m_28.m_00)->m_0c > numSkelJoints) {
            result = false;
        } else {
            int root = sub_07e00e0(pObj, rootJoint);
            if (root < 0) {
                result = false;
            } else {
                Unk_AnimDataSub28* pCache = &pAnim->m_28;
                pMarked[root] = true;
                int rootParent = sub_09f6e20(pCache, root);
                for (int i = 0; i < count; i++) {
                    int j = sub_07e00e0(pObj, pEndJoints[i]);
                    if (j >= root && !pMarked[j]) {
                        while (j >= 0 && j != root) {
                            pMarked[j] = true;
                            j = sub_09f6e20(pCache, j);
                        }
                    }
                }
                int numJoints = 1;
                for (int64_t i = 0; i < ((const Unk_AnimJointHeader*)pCache->m_00)->m_0c; i++)
                    numJoints += pMarked[i];
                m_numJoints = (int16_t)numJoints;
                m_20 = new int16_t[m_numJoints];
                m_20[0] = (int16_t)rootParent;
                m_parents = new int16_t[m_numJoints];
                m_parents[0] = -1;
                int c = 1;
                for (int64_t i = 0; i < ((const Unk_AnimJointHeader*)pCache->m_00)->m_0c; i++) {
                    if (pMarked[i]) {
                        m_20[c] = (int16_t)i;
                        int parent = sub_09f6e20(pCache, (int32_t)i);
                        m_parents[c] = -1;
                        for (int k = 0; k < c; k++) {
                            if (parent == m_20[k])
                                m_parents[c] = (int16_t)k;
                        }
                        c++;
                    }
                }
                result = true;
            }
        }
        PopAllocator();
    }
    return result;
}

// @func 0x00a1a4f0
// Slot 3: relocate; the parent table too (m_valid is not relocated).
void Unk_JointChain_14eb760::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointChainBase::vf_18(delta, lo, hi);
    RelocateChainPtr(m_parents, delta, lo, hi);
}

// @func 0x00a1a540
int Unk_JointChain_14eb760::vf_20(int joint)
{
    return m_parents[joint];
}

// @func 0x00a1a550
// Slot 6: a joint stays valid only while its parent is valid.
void Unk_JointChain_14eb760::vf_30()
{
    for (int64_t i = 1; i < m_numJoints; i++)
        m_valid[i] = m_valid[m_parents[i]] ? m_valid[i] : false;
}

// @func 0x00a1a5a0
// Slot 12: one valid flag per joint, all clear but joint 0's.
void Unk_JointChain_14eb760::vf_60(int numJoints)
{
    bool* pValid = new bool[numJoints];
    m_valid = pValid;
    memset(pValid, 0, numJoints);
    pValid[0] = true;
}

// @func 0x00a1a5f0
// Slot 5: the base release, then the valid flags (the pointer is not cleared).
void Unk_JointChain_14eb760::vf_28()
{
    Unk_JointChainBase::vf_28();
    if (m_valid)
        sub_0c81070(m_valid);
}

// @func 0x00a1a620
// Slot 8: brings the parent up to date first (recursively), then the joint.
void Unk_JointChain_14eb760::vf_40(int joint)
{
    if (m_valid[joint])
        return;
    int parent = vf_20(joint);
    vf_40(parent);
    JointChain_Compose(m_jointData, m_jointData->m_jointLocWs[parent], m_jointData->m_jointLocLs[joint],
                       &m_jointData->m_jointLocWs[joint]);
    vf_58(joint);
}

// @func 0x00a1a780
// Slot 9: invalidates `joint`; with `flag`, the joints after it whose parent is invalid too.
void Unk_JointChain_14eb760::vf_48(int joint, bool flag)
{
    m_valid[joint] = false;
    if (flag) {
        for (int i = joint + 1; i < m_numJoints; i++)
            m_valid[i] = m_valid[m_parents[i]] ? m_valid[i] : false;
    }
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

// ---- Unk_14eb7e8 (vtable 0x14eb7e8) ----

// @func 0x00a1a800
Unk_14eb7e8::Unk_14eb7e8()
    : m_2c(0)
{
}

// @func 0x00a1a840
void Unk_14eb7e8::vf_28()
{
    m_2c = 2;
}

// @func 0x00a1a850 sym=_ZN11Unk_14eb7e8D0Ev

// @func 0x00a1a860 sym=_ZN14Unk_JointChainD1Ev
// @func 0x00a1a870 sym=_ZN14Unk_JointChainD0Ev
// Unk_JointChain::~Unk_JointChain is inline in unk/anim-layer.h (empty; derived destructors call the
// base destructor directly); emitted here with the vtable.

// @func 0x00a1a890
// Slot 0 (inline in joint-chain.h:0xec): this form of Init must not be used for JointTree.
bool Unk_JointChain_14eb760::Init(Process* pObj)
{
    RECON_ASSERTF(false, "false", ".\\ndlib/anim/ik/joint-chain.h", "Init", 0xec,
                  "this variant of Init() it not intended to be used for JointTree");
    return Unk_JointChainBase::Init(pObj);
}
// @func 0x00a177a0
Locator GetRawJointLocWs(Unk_JointChainBase* pChain, int jointOffset)
{
    RECON_ASSERT(pChain->vf_50(jointOffset), "IsJointWorldSpaceValid(jointOffset)",
                 JOINT_CHAIN_FILE, "GetRawJointLocWs", 0x170);
    return pChain->m_jointData->m_jointLocWs[jointOffset];
}
