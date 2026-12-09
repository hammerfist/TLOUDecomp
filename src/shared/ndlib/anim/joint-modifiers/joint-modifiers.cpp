// shared/src/ndlib/anim/joint-modifiers/joint-modifiers.cpp (TU 1127, 0xa0cce0..0xa0d471, 13 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The joint modifiers of a character: one optional modifier per type
// (kJointModifierTypeCount = 8), a 0x410-byte scratch buffer and the list of joints
// the modifiers touch, handed to a 0x48-byte helper object (ctor 0xa1a010) that the
// owner's anim data keeps at +0x180.
//
// Names with image evidence: GetModifier (assert function name), kJointModifierTypeCount
// (assert text).  Other names are placeholders; slot roles are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"

#define JOINT_MODIFIERS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/joint-modifiers/joint-modifiers.cpp"

// @func 0x00a0cce0 sym=_ZL11sub_0a0cce0PcmPKcz
// @func 0x00a0cda0 sym=_ZL11sub_0a0cda0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0cce0, sub_0a0cda0)

void* operator new(size_t size);
void* sub_0c81090(size_t size, uint32_t align);   // aligned allocation
struct Process;
void* sub_07dea90(Process* pObj);                 // anim data of the object [I]

enum { kJointModifierTypeCount = 8 };

// Modifier interface (slots used here). [V]
class Unk_JointModifier
{
public:
    virtual ~Unk_JointModifier();                                          // 0, 1
    virtual void     Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);  // 2
    virtual void     vf_18();                                              // 3 before joint collection
    virtual void     vf_20();                                              // 4 before delete
    virtual void     vf_28();                                              // 5
    virtual void     vf_30();                                              // 6
    virtual void     vf_38();                                              // 7
    virtual void     vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual uint32_t GetJoints(uint32_t* pJoints, uint32_t maxJoints);       // 12
};

// Helper built over the collected joints (other TU, 0x48 bytes). [V]
class Unk_JointModifierSet
{
public:
    Unk_JointModifierSet();                                                // 0xa1a010
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);       // 3
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68();
    virtual bool Init(Process* pOwner, uint32_t id, uint32_t numJoints, uint32_t* pJoints); // 14

    uint8_t pad_08[0x40];
};

class Unk_JointModifiers
{
public:
    void Init();
    void Setup(Process* pOwner);
    void Destroy();
    void SetModifier(int type, Unk_JointModifier* pModifier);
    Unk_JointModifier* GetModifier(int type);
    const Unk_JointModifier* GetModifier(int type) const;
    void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);
    void Update28();
    void Update30();
    void Update38();

    Unk_JointModifier*    m_modifiers[kJointModifierTypeCount];   // +0x00
    uint8_t*              m_pBuffer;                              // +0x40 0x410 bytes
    Unk_JointModifierSet* m_pSet;                                 // +0x48
    uint32_t              m_joints[0x20];                         // +0x50
    uint32_t              m_numJoints;                            // +0xd0
};

#define UNK_RELOCATE(field, T)                                      \
    {                                                               \
        char* q = (char*)(field);                                   \
        if (q < (char*)hi && q >= (char*)lo && q)                   \
            (field) = (T)(q + delta);                               \
    }

// @func 0x00a0cec0
// Callers sub_03a87e0, sub_06bf510, sub_08677a0.
void Unk_JointModifiers::Init()
{
    __builtin_memset(m_modifiers, 0, sizeof(m_modifiers));
    m_pBuffer = (uint8_t*)sub_0c81090(0x410, 0x10);
    __builtin_memset(m_pBuffer, 0, 0x410);
    m_pSet = NULL;
    m_numJoints = 0;
}

// @func 0x00a0cf20
// Collects the joints of every modifier, then builds the joint set when there are any.
void Unk_JointModifiers::Setup(Process* pOwner)
{
    uint32_t joints[0x20];
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        Unk_JointModifier* pModifier = m_modifiers[i];
        if (!pModifier)
            continue;
        pModifier->vf_18();
        uint32_t n = pModifier->GetJoints(joints, 0x20);
        if (!n)
            continue;
        for (uint64_t j = 0; j < n; j++) {
            if (m_numJoints >= 0x20)
                break;
            m_joints[m_numJoints] = joints[j];
            m_numJoints++;
        }
    }
    if (!m_numJoints)
        return;
    m_pSet = new Unk_JointModifierSet;
    bool ok = m_pSet->Init(pOwner, 0x19d64d2a, m_numJoints, m_joints);
    uint8_t* pAnimData = (uint8_t*)sub_07dea90(pOwner);
    if (ok && pAnimData)
        *(Unk_JointModifierSet**)(pAnimData + 0x180) = m_pSet;
}

// @func 0x00a0d040
// Callers NetCharacter::~NetCharacter, ProcessWeaponBase::~ProcessWeaponBase, sub_0867600.
void Unk_JointModifiers::Destroy()
{
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        if (m_modifiers[i]) {
            m_modifiers[i]->vf_20();
            delete m_modifiers[i];
        }
    }
}

// @func 0x00a0d150
void Unk_JointModifiers::SetModifier(int type, Unk_JointModifier* pModifier)
{
    if (type < kJointModifierTypeCount)
        m_modifiers[(uint32_t)type] = pModifier;
}

// @func 0x00a0d160 sym=_ZN18Unk_JointModifiers11GetModifierEi
// Name: GetModifier [string-evidence: assert function name, expression
// 'type < kJointModifierTypeCount' (0x61)].
Unk_JointModifier* Unk_JointModifiers::GetModifier(int type)
{
    RECON_ASSERT(type < kJointModifierTypeCount, "type < kJointModifierTypeCount", JOINT_MODIFIERS_FILE,
                 "GetModifier", 0x61);
    return m_modifiers[(uint32_t)type];
}

// @func 0x00a0d1b0 sym=_ZNK18Unk_JointModifiers11GetModifierEi
// Name: GetModifier [string-evidence: as above, line 0x69].
const Unk_JointModifier* Unk_JointModifiers::GetModifier(int type) const
{
    RECON_ASSERT(type < kJointModifierTypeCount, "type < kJointModifierTypeCount", JOINT_MODIFIERS_FILE,
                 "GetModifier", 0x69);
    return m_modifiers[(uint32_t)type];
}

// @func 0x00a0d200
void Unk_JointModifiers::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        if (m_modifiers[i])
            m_modifiers[i]->Relocate(delta, lo, hi);
        UNK_RELOCATE(m_modifiers[i], Unk_JointModifier*);
    }
    UNK_RELOCATE(m_pBuffer, uint8_t*);
    if (m_pSet) {
        m_pSet->Relocate(delta, lo, hi);
        UNK_RELOCATE(m_pSet, Unk_JointModifierSet*);
    }
}

// @func 0x00a0d2c0
void Unk_JointModifiers::Update28()
{
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        if (m_modifiers[i])
            m_modifiers[i]->vf_28();
    }
}

// @func 0x00a0d350
void Unk_JointModifiers::Update30()
{
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        if (m_modifiers[i])
            m_modifiers[i]->vf_30();
    }
}

// @func 0x00a0d3e0
void Unk_JointModifiers::Update38()
{
    for (int i = 0; i < kJointModifierTypeCount; i++) {
        if (m_modifiers[i])
            m_modifiers[i]->vf_38();
    }
}

// @func 0x00a0d470
void sub_0a0d470()
{
}
