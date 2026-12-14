#pragma once
#include "unk/process.h"
#include "unk/process-handle.h"

struct Unk_DismembermentHit;
struct Unk_DmLimbKey;
struct Unk_DmLimbDef;
struct Unk_DmLimbFx;
struct Unk_DmSet;

// TU 212, shared by NPC and ragdoll code. Size verified from allocation.
class Dismemberment
{
public:
    Dismemberment(Process* pChar, const Dismemberment* pSrc);
    ~Dismemberment();
    Process* owner() { return Unk_ProcessFromHandle(m_hChar.m_pRec,m_hChar.m_id); }
    bool sub_01ad100(const Unk_DismembermentHit*);
    U32 sub_01ad520(U32);
    Unk_ProcessHandle sub_01ad610(U32,U32);
    Unk_ProcessHandle sub_01ad710(U32,U32,const Unk_Vec4*,const Unk_Vec4*);
    bool sub_01ad8d0(const Unk_DismembermentHit*);
    bool sub_01adc90(const Unk_DismembermentHit*);
    bool sub_01ade60(const Unk_DismembermentHit*);
    bool sub_01ae060(const Unk_DismembermentHit*);
    bool sub_01ae520(const Unk_DismembermentHit*);
    bool sub_01aed00(const Unk_DismembermentHit*);
    bool sub_01aefd0(U32);
    bool sub_01af1f0(U32);
    bool sub_01af370(U32);
    U32 sub_01af500(U32);
    bool sub_01af5d0(U32,Unk_DmSet*,Unk_DmLimbDef*);
    U32 GatherMaterialsForHiddenRenderables(U32*,U32);
    void sub_01b0040(U32,Process*);
    void sub_01b0220(U32,U32,Process*);
    void  sub_01ac580(const Unk_DmSet* pSet, bool force);
    void* sub_01ac7b0();
    void  sub_01ac840();
    bool  sub_01ac870();
    void  sub_01aca90();
    const Unk_DmLimbDef* sub_01ad020(U32 index, StringId32 limbId);
    bool  sub_01ad040();
    bool  sub_01ad050(U32 index);
    bool  sub_01ad060(const Unk_DmLimbKey* pKey);
    bool  sub_01ad0a0(const Unk_DmLimbKey* pKey);
    bool  sub_01ad0f0(U32 index);
    bool  sub_01ad880();
    bool  sub_01ad890(const Unk_DmLimbKey* pKey);
    I32   sub_01adb30(const Unk_DmLimbKey* pKey);
    I32   sub_01adbd0(U32 pointId);
    bool  sub_01af470(U32 index);
    bool  sub_01af490(U32 index);
    U32   sub_01b0100(const Unk_DmLimbDef** pOut);

    Unk_ProcessHandle    m_hChar;                // +0x000 [V] the character
    const Unk_DmLimbDef* m_limbs[64];     // +0x010 [V]
    const Unk_DmLimbFx*  m_fx[64];        // +0x210 [V]
    U32                  m_410[64];       // +0x410 [V]
    U32                  m_510[64];       // +0x510 [V]
    U64                  m_610;                  // +0x610 [V]
    U32                  m_numLimbs;             // +0x618 [V]
    U32                  pad_61c;
    U64                  m_mask620;              // +0x620 [V] one bit per limb
    U64                  m_mask628;              // +0x628 [V] one bit per limb ('is dismembered' [I])
    U32                  m_630;                  // +0x630 [V] 0x41
    U32                  pad_634;
    U64                  m_638;                  // +0x638 [V]
};
static_assert(sizeof(Dismemberment)==0x640,"component size");
