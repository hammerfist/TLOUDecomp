#pragma once
#include "unk/player-edge.h"
struct Unk_PlayerAnim488 {
    void* table;
    Unk_ProcessHandle owner;
    I32 lastActive, changed;
    bool pending;
    Character* resolve()
    {
        return static_cast<Character*>(Unk_ProcessFromHandle(owner.m_pRec,owner.m_id));
    }
};
void sub_04c0350(Unk_PlayerStateBase* state);
void sub_04c03c0(Unk_PlayerStateBase* state);
Unk_Vec4 sub_04c03d0(Unk_PlayerStateBase* state);
Unk_Vec4 sub_04c0430(Unk_PlayerStateBase* state);
bool sub_04c04d0(Unk_PlayerStateBase* state);
void sub_04c0510(Unk_PlayerStateBase* state);
bool sub_04c0990(Unk_PlayerStateBase* state);
void sub_04c09a0(Unk_PlayerStateBase* state);
void sub_04c0a70(Unk_PlayerStateBase* state);
void sub_04c0aa0(Unk_PlayerStateBase* state, Unk_Event* event);
void sub_04c0b40(Unk_PlayerAnim488* s, Process* owner);
void sub_04c0b70(Unk_PlayerAnim488* s);
void sub_04c1070(Unk_PlayerAnim488* s);
void sub_04c1220(Unk_PlayerStateBase* state);
void sub_04c1230(Unk_PlayerStateBase* state);
bool sub_04c1250(Unk_PlayerStateBase* state);
float sub_04c1260(Unk_PlayerStateBase* state);
bool sub_04c1270(Unk_PlayerStateBase* state);
