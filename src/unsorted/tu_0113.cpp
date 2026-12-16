// Reconstruction of TU 113 (0xe4f30..0xe517a, 6 functions) by opus-night.
// No source-path string; it sits between t1ps4/src/game/ai/agent/npc-follow.cpp (TU 112) and
// ai/simple/simple-locomotion.cpp (TU 114), and its callers are SimpleNpc code (0xed460, 0xf6c20,
// 0xf8910), so it is a game/ai/simple TU of unknown name.
//
// A small target record (Unk_SimpleTarget, unk/game-ai.h): a game object's handle and joint, a
// fixed point, or nothing.  sub_00e4fe0 resolves it: a live joint becomes the joint position in
// the space of pSpace; the fixed point is returned as stored; otherwise (no target, dead handle,
// no anim control) it is the point 20 units along +z of pDefault.
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"       // sub_09f6a80, Unk_AnimDataSub28
#include "unk/bound-frame.h"      // Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/game-ai.h"          // Unk_SimpleTarget
#include "unk/game-object.h"      // NdGameObject, sub_07dcc00
#include "unk/gamelib-script.h"   // sub_07e00e0
#include "unk/process.h"          // Unk_ProcessFromHandleNoMark

// @func 0x000e4f30
void sub_00e4f30(Unk_SimpleTarget* pTarget)
{
    pTarget->m_pRec = NULL;
    pTarget->m_id = 0;
    pTarget->m_joint = -2;
}

// @func 0x000e4f50
bool sub_00e4f50(Unk_SimpleTarget* pTarget, NdGameObject* pObj, StringId32 jointId)
{
    I32 joint = sub_07e00e0((Process*)pObj, jointId);
    if (joint < 0)
        return false;
    // Q14: the handle (record, id) is read whole before it is stored, as the original loads both first.
    Unk_ProcessHandleRec* pRec = ((Process*)pObj)->m_pHandle;
    U32 id = ((Process*)pObj)->field_8c;
    pTarget->m_pRec = pRec;
    pTarget->m_id = id;
    pTarget->m_joint = joint;
    return true;
}

// @func 0x000e4f90
bool sub_00e4f90(Unk_SimpleTarget* pTarget, NdGameObject* pObj, I32 joint)
{
    if (joint < 0)
        return false;
    // Q14: the handle (record, id) is read whole before it is stored, as the original loads both first.
    Unk_ProcessHandleRec* pRec = ((Process*)pObj)->m_pHandle;
    U32 id = ((Process*)pObj)->field_8c;
    pTarget->m_pRec = pRec;
    pTarget->m_id = id;
    pTarget->m_joint = joint;
    return true;
}

// @func 0x000e4fb0
bool sub_00e4fb0(Unk_SimpleTarget* pTarget, const Unk_Vec4* pPoint)
{
    pTarget->m_joint = -1;
    pTarget->m_point = *pPoint;
    return true;
}

// @func 0x000e4fd0
bool sub_00e4fd0(Unk_SimpleTarget* pTarget)
{
    pTarget->m_joint = -2;
    return true;
}

// @func 0x000e4fe0
// Returned through a hidden pointer (rax = rdi), written here as an explicit out parameter.
Unk_Vec4* sub_00e4fe0(Unk_Vec4* pOut, const Unk_SimpleTarget* pTarget, const Locator* pSpace,
                      const Locator* pDefault)
{
    if (pTarget->m_joint >= 0)
    {
        Process* p = Unk_ProcessFromHandleNoMark(pTarget->m_pRec, pTarget->m_id);
        if (p)
        {
            void* pCtrl = sub_07dcc00((NdGameObject*)p);
            if (pCtrl)
            {
                const Unk_AnimDataSub28* pJoints =
                    (const Unk_AnimDataSub28*)(*(U8**)((U8*)pCtrl + 0x18) + 0x28);   // INFERRED: anim data +0x28
                const Unk_Vec4* pJoint = sub_09f6a80(pJoints, (uint32_t)pTarget->m_joint);
                pOut->m = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(pJoint->m, pSpace->m_pos.m));
                return pOut;
            }
        }
    }
    else if (pTarget->m_joint == -1)
    {
        *pOut = pTarget->m_point;
        return pOut;
    }
    pOut->m = _mm_add_ps(UnkQ_Rotate(pDefault->m_rot.m, _mm_setr_ps(0.0f, 0.0f, 20.0f, 0.0f)),
                         pDefault->m_pos.m);
    return pOut;
}
