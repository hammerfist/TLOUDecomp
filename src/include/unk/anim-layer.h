// Animation layers (shared/src/ndlib/anim): the AnimLayer base and the animation command list
// the layers write into.  Provisional; offsets [V], roles [I] unless noted.
//
// Class names AnimLayer / AnimPoseLayer / AnimSnapshotLayer come from the assert messages
// "This variant of AnimLayer::Setup() is not intended to be used on AnimPoseLayer" (and
// "... on AnimSnapshotLayer") [string-evidence].  The base class lives in TU 1078
// (0x9c6d60..0x9c6f00), not reconstructed here.
#pragma once

#include <stddef.h>
#include <stdint.h>

// Growing array of 32-bit command words.  A command starts with a header word
// (u16 opcode, u16 length in words).
struct Unk_AnimCmdList
{
    uint32_t* m_pWords;        // +0x00
    uint32_t  m_capacity;      // +0x08 INFERRED
    uint32_t  m_numWords;      // +0x0c
    uint32_t  m_maxInstance;   // +0x10 largest instance index referenced so far
};

static inline void AnimCmdHeader(uint32_t* pWords, uint32_t at, uint16_t opcode, uint16_t numWords)
{
    uint16_t* h = (uint16_t*)&pWords[at];
    h[0] = opcode;
    h[1] = numWords;
}

class AnimLayer
{
public:
    AnimLayer(uint32_t type, void* a, void* b);                       // 0x9c6d60

    virtual void  Relocate(int64_t delta, uintptr_t lo, uintptr_t hi); // slot 0 (base 0x9c6db0)
    virtual float GetCurrentFade() const;                             // slot 1 (0x9c6ee0, +0x28) INFERRED name
    virtual float vf_10() const;                                      // slot 2 (0x9c6ef0, +0x30)
    virtual bool  vf_18() const;                                      // slot 3
    virtual bool  vf_20() const;                                      // slot 4
    virtual void  Setup(uint32_t a, uint32_t b);                      // slot 5 (name: assert function)
    virtual void  vf_30(void* pArg, float f);                         // slot 6 (0x9f5050) INFERRED params (AnimCmdGeneratorLayer)
    virtual void  vf_38();                                            // slot 7 (0x9f5110)
    virtual void  vf_40();                                            // slot 8 (0x9c6f00)
    virtual void  Setup(uint32_t a, uint32_t b, void* pData);         // slot 9 (base 0x9c6df0) INFERRED overload

    uint8_t  pad_08[0x18];
    uint32_t m_20;     // +0x20 Setup a
    uint32_t m_24;     // +0x24 Setup b
    float    m_fade;   // +0x28
    uint8_t  pad_2c[4];
    float    m_30;     // +0x30
    uint8_t  pad_34[0xa];
    uint8_t  m_3e;     // +0x3e when set, BeginStepInternal passes NULL instead of the control [I role]
    uint8_t  pad_3f;
};

// Pose layer (type 4, vt_14f2c18): plays a fixed pose.
struct Unk_AnimPose
{
    uint64_t m_00;
    uint64_t m_08;
    uint64_t m_10;
};

class AnimPoseLayer : public AnimLayer
{
public:
    AnimPoseLayer(void* a, void* b);
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool vf_18() const;
    virtual bool vf_20() const;
    virtual void Setup(uint32_t a, uint32_t b);
    virtual void Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimPose* m_pPose;   // +0x40
};

// Snapshot layer (type 8, vt_14f2c78): plays a captured snapshot.
struct Unk_AnimSnapshot
{
    uint64_t m_00;
    uint64_t m_08;
    uint64_t m_10;
    uint32_t m_id;     // +0x18 compared with the context's id
};

class AnimSnapshotLayer : public AnimLayer
{
public:
    AnimSnapshotLayer(void* a, void* b);
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool vf_18() const;
    virtual bool vf_20() const;
    virtual void Setup(uint32_t a, uint32_t b);
    virtual void Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimSnapshot* m_pSnapshot;   // +0x40
};

// Command generator driven by an AnimCmdGeneratorLayer (+0x40).  Interface only. [V slots]
struct Unk_AnimCmdGenResult    // returned through a hidden pointer; contents UNRESOLVED
{
    uint64_t m_00;
    Unk_AnimCmdGenResult(const Unk_AnimCmdGenResult& o) : m_00(o.m_00) {}
};
class Unk_AnimCmdGenerator
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void Generate(Unk_AnimCmdList* pList, void* a, void* b, bool instance);   // +0x10 INFERRED
    virtual Unk_AnimCmdGenResult vf_18();                                            // +0x18
    virtual void vf_20(void* pArg);                                                  // +0x20
    virtual void vf_28();
    virtual void vf_30(void* pArg);                                                  // +0x30
    virtual float vf_38();                                                           // +0x38 fade scale
};

// Command-generator layer (type 0x10, vt_14eb3c8): forwards to a command generator.
// Class name from the assert message "This variant of AnimLayer::Setup() is not intended to
// be used on AnimCmdGeneratorLayer"; member name m_pAnimCmdGenerator from assert text.
class AnimCmdGeneratorLayer : public AnimLayer
{
public:
    AnimCmdGeneratorLayer(void* a, void* b);
    virtual void  Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual float GetCurrentFade() const;
    virtual bool  vf_20() const;
    virtual void  Setup(uint32_t a, uint32_t b);
    virtual void  vf_30(void* pArg, float f);
    virtual void  vf_38();
    virtual void  Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimCmdGenerator* m_pAnimCmdGenerator;   // +0x40
};