// shared/src/ndlib/anim/ik/ik-chain-setup.cpp (TU 1134, 0xa1a930..0xa1b0b5, 14 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// IK chain setup: the joint indices of a chain from an end joint up to the skeleton root
// (base class, vtable 0x14eb848), and two derived setups that also look up named joints
// of the chain (vtables 0x14eb878 and 0x14eb8a8).  Slot order: Init, destructor (two
// entries), slot 3 (empty, shared).
//
// Names with image evidence: Init (assert function name), IkChainSetupData,
// kMaxJointIndices, numJoints (assert text).  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"

#define IK_CHAIN_SETUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/ik/ik-chain-setup.cpp"

// @func 0x00a1a930 sym=_ZL11sub_0a1a930PcmPKcz
// @func 0x00a1a9f0 sym=_ZL11sub_0a1a9f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1a930, sub_0a1a9f0)

struct IkChainSetupData
{
    // [V: the assert compares a signed count unsigned (jb 16), so the constant is unsigned]
    static const uint32_t kMaxJointIndices = 15;
};

// Skeleton (other TU): joint lookup by name, hierarchy at +0x28.
struct Unk_JointHierarchy;
struct Unk_Skeleton
{
    uint8_t            pad_00[0x28];
    Unk_JointHierarchy* Hierarchy() { return (Unk_JointHierarchy*)((uint8_t*)this + 0x28); }
};
int16_t sub_09c78a0(Unk_Skeleton* pSkel, uint32_t jointName);              // joint index, < 0 if absent
int32_t sub_09f6e20(Unk_JointHierarchy* pHier, int32_t joint);            // parent, < 0 at the root
struct Unk_AnimDataSub28;
struct Unk_Mat44;
bool sub_09f6e60(const Unk_AnimDataSub28*, Unk_Mat44*, int32_t);

class Unk_IkChainSetup
{
public:
    virtual bool Init(uint32_t endJoint, Unk_Skeleton* pSkel);
    virtual ~Unk_IkChainSetup();
    virtual void vf_18();

    int32_t GetChainIndex(uint32_t jointName, Unk_Skeleton* pSkel) const;

    uint8_t pad_08[8];
    int32_t m_numJoints;                                          // +0x10
    int32_t m_jointIndices[IkChainSetupData::kMaxJointIndices];  // +0x14 end joint first
};

// Chain setup with three named joints and a direction (vtable 0x14eb878).
class Unk_IkChainSetupA : public Unk_IkChainSetup
{
public:
    virtual bool Init(uint32_t endJoint, Unk_Skeleton* pSkel);
    virtual ~Unk_IkChainSetupA();

    int32_t m_50;   // +0x50 chain indices of the named joints
    int32_t m_54;
    int32_t m_58;
    int32_t pad_5c;
    __m128  m_dir;  // +0x60 [I]
};

// Chain setup with four named joints (vtable 0x14eb8a8).
class Unk_IkChainSetupB : public Unk_IkChainSetup
{
public:
    virtual bool Init(uint32_t endJoint, Unk_Skeleton* pSkel);
    virtual ~Unk_IkChainSetupB();

    int32_t m_50;
    int32_t m_54;
    int32_t m_58;
    int32_t m_5c;
};

// @func 0x00a1ab10
// Name: Init [string-evidence: assert function name, expression
// 'numJoints <= IkChainSetupData::kMaxJointIndices' (0x1e)].  Callers sub_0279ba0 and the
// derived Init functions.
bool Unk_IkChainSetup::Init(uint32_t endJoint, Unk_Skeleton* pSkel)
{
    int16_t end = sub_09c78a0(pSkel, endJoint);
    if (end < 0)
        return false;
    int32_t joint = end;
    int32_t numJoints = 0;
    int32_t parent = joint;
    do {
        parent = sub_09f6e20(pSkel->Hierarchy(), parent);
        numJoints++;
    } while (parent >= 0);
    RECON_ASSERT(numJoints <= IkChainSetupData::kMaxJointIndices, "numJoints <= IkChainSetupData::kMaxJointIndices",
                 IK_CHAIN_SETUP_FILE, "Init", 0x1e);
    m_numJoints = numJoints;
    m_jointIndices[0] = joint;
    for (int64_t i = 1; i < m_numJoints; i++) {
        joint = sub_09f6e20(pSkel->Hierarchy(), joint);
        m_jointIndices[i] = joint;
    }
    return true;
}

// @func 0x00a1ac00
// Returns true; no callers or vtable references found.
bool sub_0a1ac00()
{
    return true;
}

// @func 0x00a1ac10 sym=_ZN16Unk_IkChainSetupD2Ev
Unk_IkChainSetup::~Unk_IkChainSetup()
{
}

// @func 0x00a1ac20 sym=_ZN16Unk_IkChainSetupD0Ev

// @func 0x00a1ac30
// Slot 3 of all three vtables: empty.
void Unk_IkChainSetup::vf_18()
{
}

// @func 0x00a1ac40
// Position of a named joint in the chain, -1 if it is not part of it.
int32_t Unk_IkChainSetup::GetChainIndex(uint32_t jointName, Unk_Skeleton* pSkel) const
{
    int16_t joint = sub_09c78a0(pSkel, jointName);
    for (int64_t i = 0; i < m_numJoints; i++) {
        if (joint == m_jointIndices[i])
            return (int32_t)i;
    }
    return -1;
}

// @func 0x00a1ac90
// Joint names by chain: end joint 0x5fc3888 or another.
bool Unk_IkChainSetupB::Init(uint32_t endJoint, Unk_Skeleton* pSkel)
{
    bool ok = Unk_IkChainSetup::Init(endJoint, pSkel);
    if (endJoint == 0x5fc3888) {
        m_50 = GetChainIndex(0x43cd3726, pSkel);
        m_54 = GetChainIndex(0x64819adf, pSkel);
        m_58 = GetChainIndex(0x658ac43c, pSkel);
        m_5c = GetChainIndex(0x5fc3888, pSkel);
    } else {
        m_50 = GetChainIndex(0x756e4e81, pSkel);
        m_54 = GetChainIndex(0x56f87b24, pSkel);
        m_58 = GetChainIndex(0x57f325c7, pSkel);
        m_5c = GetChainIndex(0xa7479ec2, pSkel);
    }
    return ok;
}

// @func 0x00a1aef0
// Joint names by chain (end joint 0xc00a46f7 or another); the direction is the bind-pose
// -z axis of the first named joint, (0, 1, 0) without a bind pose.
bool Unk_IkChainSetupA::Init(uint32_t endJoint, Unk_Skeleton* pSkel)
{
    uint32_t namesA[5] = { 0x6051b77f, 0x9ac23022, 0xf273a70c, 0xd4d0e3f2, 0xce1363b3 };
    uint32_t namesB[5] = { 0x0d9c305d, 0xaf33bec5, 0xc00a46f7, 0xe1216d15, 0xfbe2ed54 };
    bool ok = Unk_IkChainSetup::Init(endJoint, pSkel);
    const uint32_t* pNames = endJoint == 0xc00a46f7 ? namesB : namesA;
    m_50 = GetChainIndex(pNames[0], pSkel);
    m_54 = GetChainIndex(pNames[1], pSkel);
    m_58 = GetChainIndex(pNames[2], pSkel);
    m_dir = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 rows[4];
    if (sub_09f6e60((const Unk_AnimDataSub28*)pSkel->Hierarchy(), (Unk_Mat44*)rows, sub_09c78a0(pSkel, pNames[0]))) {
        __m128i zero = _mm_setzero_si128();
        __m128 x = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(rows[0]), 0x3f));
        __m128 y = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(rows[1]), 0x3f));
        __m128 z = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(rows[2]), 0x3f));
        __m128 zf = _mm_castsi128_ps(zero);
        m_dir = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(x, zf), _mm_mul_ps(y, zf)), z);
    }
    return ok;
}

// @func 0x00a1b080 sym=_ZN17Unk_IkChainSetupAD2Ev
Unk_IkChainSetupA::~Unk_IkChainSetupA()
{
}

// @func 0x00a1b090 sym=_ZN17Unk_IkChainSetupAD0Ev

// @func 0x00a1b0a0 sym=_ZN17Unk_IkChainSetupBD2Ev
Unk_IkChainSetupB::~Unk_IkChainSetupB()
{
}

// @func 0x00a1b0b0 sym=_ZN17Unk_IkChainSetupBD0Ev
