#pragma once
#include "unk/bound-frame.h"

struct Unk_Ray
{
    void SetSourcePosWs(const Unk_Vec4& pointWs);
    void SetDestPosWs(const Unk_Vec4& pointWs);
    RigidBody* GetHitBody() const;
    void SetHitBody(const RigidBody* pBody);

    Unk_Vec4        m_sourcePosWs;   // +0x00
    Unk_Vec4        m_destPosWs;     // +0x10
    U32             m_filter;        // +0x20 0x10001a by default
    U16             m_filter2;       // +0x24 0x100 by default
    U16             m_result;        // +0x26 from the job
    U8              pad_28[8];
    Unk_Vec4        m_hitNormal;     // +0x30 (0, 1, 0, 0) by default
    float           m_hitFraction;   // +0x40 -1 by default
    U8              pad_44[4];
    RigidBodyHandle m_hBody;         // +0x48 body hit
    I16             m_jobIndex;      // +0x58 -1: not in the job
    bool            m_enabled   : 1; // +0x5a bit 0
    bool            m_hasResult : 1; //        bit 1
    bool            m_hit       : 1; //        bit 2
    U8              pad_5b[5];
};
