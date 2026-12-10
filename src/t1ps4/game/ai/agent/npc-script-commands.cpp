// t1ps4/src/game/ai/agent/npc-script-commands.cpp (TU 111, 0xdab80..0xdb943, 28 functions).
// Reconstruction by o55-gagt-2.  Path from the assert file string (BeginScriptCommand 0xdac50).
// Name with evidence: BeginScriptCommand (assert function name) [string-evidence]; the command
// kind member from the assert text 'cmd.m_command.m_type != Npc::ScriptCommand::kCommandNone'.
//
// The setters a state script uses to give an NPC a command ($script::wait-npc, npc-turn-to,
// npc-give-player, wait-npc-aim-at-point, ... call them, function names of the callers in the
// database).  Each one starts the command with BeginScriptCommand(kind, group, arg, wait) and then
// fills the command's parameters in the NPC's script command block (Unk_NpcScriptCommand at Npc
// +0x1120, unk/game-ai.h).  Command kinds written here: 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd,
// 0xe, 0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18 (their names are UNRESOLVED).
// The NPC (class Npc, TU 105) is passed as a Character; roles of its members are INFERRED.
// Parameter roles are INFERRED; parameter names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"           // Process, Unk_ProcessFromHandle
#include "unk/bound-frame.h"       // BoundFrame, Unk_Binding, Locator
#include "unk/game-object.h"       // Character
#include "unk/game-ai.h"           // Unk_NpcScriptCommand, sub_00a0ca0, sub_00bf0c0, ...
#include "unk/state-script.h"      // Unk_SsAction, sub_076ea40, sub_076ec60, sub_07747a0, ...

#define NPC_SCRIPT_COMMANDS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc-script-commands.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static_assert(sizeof(Unk_NpcScriptCommand) == 0x12c0 - 0x1120, "script command block");

static inline Unk_SsAction* Unk_ScriptCmdAction(Unk_NpcScriptCommand* pCmd)
{
    return (Unk_SsAction*)pCmd->m_action;
}

// Process of a handle record, with the access hooks but without the id test (the record was just
// validated by the caller; 0xdb82b reloads it).  INFERRED helper.
static inline Process* Unk_ProcessFromRecUnchecked(Unk_ProcessHandleRec* pRec)
{
    Process* p = pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

void BeginScriptCommand(Character* pNpc, U32 type, Unk_SsGroupInstance* pGroup, U32 arg, bool wait);

// ---------------------------------------------------------------------------

// Command 0xf.
// @func 0x00dab80
void sub_00dab80(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg)
{
    BeginScriptCommand(pNpc, 0xf, pGroup, arg, true);
}

// Command 0xf (same body as 0xdab80).
// @func 0x00daba0
void sub_00daba0(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg)
{
    BeginScriptCommand(pNpc, 0xf, pGroup, arg, true);
}

// Empty function without callers.  UNRESOLVED: role and parameters.
// @func 0x00dabc0
void sub_00dabc0() {}

// Starts a script command: cancels a started action, stores the kind and the start tick, marks
// the command active and, when the caller waits (pGroup and wait), starts the action with the
// group's owner as the process to notify.  Finally sets the NPC's +0xce0 byte unless
// sub_00a0ca0 holds.
// @func 0x00dabd0
void BeginScriptCommand(Character* pNpc, U32 type, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    if (cmd.m_actionStarted) {
        sub_076ec60(Unk_ScriptCmdAction(&cmd));
        cmd.m_actionStarted = 0;
        cmd.m_bit4 = 0;
    }
    cmd.m_startTick = pNpc->field_b0->m_frame;
    cmd.field_1198 = 0;
    cmd.m_type = type;
    cmd.m_active = 1;
    RECON_ASSERT(cmd.m_type != 0, "cmd.m_command.m_type != Npc::ScriptCommand::kCommandNone",
                 NPC_SCRIPT_COMMANDS_FILE, "BeginScriptCommand", 0x37);
    if (pGroup && wait) {
        Unk_SsAction* pAction = Unk_ScriptCmdAction(&cmd);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (pNpc) {
            pRec = pNpc->m_pHandle;
            id = pNpc->field_8c;
        }
        pAction->m_pProcessRec = pRec;
        pAction->m_processId = id;
        Unk_SsProcessHandle hOwner = sub_07747a0(pGroup);
        sub_076ea40(pAction, hOwner.m_pRec, hOwner.m_id, arg);
    }
    if (!sub_00a0ca0(pNpc))
        sub_00bf0c0(pNpc);
}

// Ends the scripted high-priority mode [I]: optionally (when a group is given and bit 2 of +0x1290
// is set) reads the group's definition name (result unused), clears the knowledge's +0x178 byte,
// calls sub_00a1b10(false), and when skill 0 exists lowers its priority, clears its +0x7e bit 1
// and stores a / b in bits 2 / 3 of +0x1290.
// @func 0x00dacf0
void sub_00dacf0(Character* pNpc, bool a, bool b, Unk_SsGroupInstance* pGroup)
{
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    if (a && pGroup && cmd.m_bit2) {
        if (const Unk_SsTrackGroupDef* pDef = sub_07745e0(pGroup))
            sub_0772dd0(pDef);   // UNRESOLVED: result unused
    }
    UNK_AT(U8, Unk_NpcKnowledge(pNpc), 0x178) = 0;
    sub_00a1b10(pNpc, false, "", 0, "");
    Unk_Skill* pSkill = sub_0276670(UNK_AT(void*, pNpc, 0xf10), 0);
    if (pSkill) {
        pSkill->SetHighPriority(false);
        UNK_AT(U8, pSkill, 0x7e) &= ~2;
        cmd.m_bit2 = a;
        cmd.m_bit3 = b;
    }
}

// Counterpart of 0xdacf0: stores b in the knowledge's +0x178 byte, and when skill 0 exists raises
// its priority, sets its +0x7e bit 1, stores a in bit 2 of +0x1290 and sets the NPC's +0xce0 byte
// unless sub_00a0ca0 holds.
// @func 0x00dadb0
void sub_00dadb0(Character* pNpc, bool a, bool b, Unk_SsGroupInstance* pGroup)
{
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    if (a && pGroup && cmd.m_bit2) {
        if (const Unk_SsTrackGroupDef* pDef = sub_07745e0(pGroup))
            sub_0772dd0(pDef);   // UNRESOLVED: result unused
    }
    UNK_AT(U8, Unk_NpcKnowledge(pNpc), 0x178) = b;
    Unk_Skill* pSkill = sub_0276670(UNK_AT(void*, pNpc, 0xf10), 0);
    if (pSkill) {
        pSkill->SetHighPriority(true);
        UNK_AT(U8, pSkill, 0x7e) |= 2;
        cmd.m_bit2 = a;
        if (!sub_00a0ca0(pNpc))
            sub_00bf0c0(pNpc);
    }
}

// Command 0xb: frame, +0x11b4, +0x11ac; a non-zero value goes to the cover controller.
// @func 0x00dae70
void sub_00dae70(Character* pNpc, const BoundFrame& frame, U32 v11b4, U32 v11ac, U32 coverValue,
                 Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0xb, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = frame;
    cmd.field_11b4 = v11b4;
    cmd.field_11ac = v11ac;
    if (coverValue)
        sub_019f9a0(UNK_AT(void*, UNK_AT(U8*, UNK_AT(U8*, pNpc, 0x610), 8), 8), coverValue);
}

// Command 0x12: +0x1198 = *pValue, frame.
// @func 0x00daf00
void sub_00daf00(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, const BoundFrame& frame, bool wait,
                 const U32* pValue)
{
    BeginScriptCommand(pNpc, 0x12, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.field_1198 = *pValue;
    cmd.m_frame = frame;
}

// Command 0x13.
// @func 0x00daf50
void sub_00daf50(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x13, pGroup, arg, wait);
}

// Command 0xc.
// @func 0x00daf70
void sub_00daf70(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0xc, pGroup, arg, wait);
}

// Command 0x18: target process handle {record, id} (two register arguments; a handle passed by
// value would use the same registers).
// @func 0x00daf90
void sub_00daf90(Character* pNpc, Unk_ProcessHandleRec* pTargetRec, U32 targetId, Unk_SsGroupInstance* pGroup,
                 U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x18, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_hTarget.m_pRec = pTargetRec;
    cmd.m_hTarget.m_id = targetId;
}

// Command 0x15: +0x11c4.
// @func 0x00dafe0
void sub_00dafe0(Character* pNpc, U32 v11c4, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x15, pGroup, arg, wait);
    Unk_NpcScriptCmd(pNpc)->field_11c4 = v11c4;
}

// Command 0x16 ($script::wait-npc-scavenge calls it): frame, +0x11ac, and a duration in seconds
// kept as ticks (x300; 0xc0000000 when negative).
// @func 0x00db010
void sub_00db010(Character* pNpc, const BoundFrame& frame, U32 v11ac, Unk_SsGroupInstance* pGroup, U32 arg,
                 bool wait, float seconds)
{
    BeginScriptCommand(pNpc, 0x16, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = frame;
    cmd.field_11ac = v11ac;
    cmd.field_1284 = seconds < 0.0f ? (I32)0xc0000000 : (I32)(seconds * 300.0f);
}

// Command 9: frame, an optional second frame (bit 4 of +0x11fc says it was given; otherwise bit 5
// takes `b5`), and further parameters.
// @func 0x00db090
void sub_00db090(Character* pNpc, const BoundFrame& frame, const BoundFrame* pFrame2, bool b5, U32 v1200,
                 U32 v11b8, float f11a4, U64 v1208, U32 v1210, bool b2, Unk_SsGroupInstance* pGroup, U32 arg,
                 bool wait)
{
    BeginScriptCommand(pNpc, 9, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = frame;
    cmd.field_11a4 = f11a4;
    cmd.field_11b8 = v11b8;
    cmd.m_flag2 = b2;
    cmd.field_1200 = v1200;
    cmd.field_1210 = v1210;
    cmd.field_1208 = v1208;
    if (pFrame2) {
        cmd.field_1220 = *pFrame2;
        cmd.m_hasFrame2 = 1;
        cmd.m_flag5 = 0;
    } else {
        cmd.m_hasFrame2 = 0;
        cmd.m_flag5 = b5;
    }
}

// Command 3 ($script::wait-npc calls it): +0x1198 = now + seconds (ticks, x300).
// @func 0x00db170
void sub_00db170(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait, float seconds)
{
    BeginScriptCommand(pNpc, 3, pGroup, arg, wait);
    Unk_NpcScriptCmd(pNpc)->field_1198 = pNpc->field_b0->m_frame + (I32)(seconds * 300.0f);
}

// Command 2: frame and parameters.
// @func 0x00db1c0
void sub_00db1c0(Character* pNpc, const BoundFrame& frame, U32 v11ac, U32 v11b0, U32 v11b8, bool b2, float f11a4,
                 float f11c0, U32 v11bc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 2, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = frame;
    cmd.field_11a4 = f11a4;
    cmd.field_11b0 = v11b0;
    cmd.field_11ac = v11ac;
    cmd.field_11b8 = v11b8;
    cmd.m_flag2 = b2;
    cmd.field_11bc = v11bc;
    cmd.field_11c0 = f11c0;
}

// Command 4: +0x119c, one value in both +0x11ac and +0x11b0, parameters; +0x11bc/+0x11c0 cleared.
// @func 0x00db280
void sub_00db280(Character* pNpc, U32 v119c, U32 v11ac, U32 v11b8, bool b2, Unk_SsGroupInstance* pGroup, U32 arg,
                 bool wait, float f11a4)
{
    BeginScriptCommand(pNpc, 4, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.field_119c = v119c;
    cmd.field_11a4 = f11a4;
    cmd.field_11ac = v11ac;
    cmd.field_11b0 = v11ac;
    cmd.field_11b8 = v11b8;
    cmd.m_flag2 = b2;
    cmd.field_11bc = 0;
    cmd.field_11c0 = 0.0f;
}

// Command 7: frame at a world position (identity binding), +0x11a4, +0x1280, bit 6 = b6, bit 2
// cleared; +0x11bc/+0x11c0 cleared.  No callers in the image.
// @func 0x00db310
void sub_00db310(Character* pNpc, const Unk_Vec4& posWs, bool b6, Unk_SsGroupInstance* pGroup, U32 arg, bool wait,
                 float f11a4, float f1280)
{
    BeginScriptCommand(pNpc, 7, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = BoundFrame(posWs, Unk_Binding());
    cmd.field_11a4 = f11a4;
    cmd.field_1280 = f1280;
    cmd.m_flag2 = 0;
    cmd.m_flag6 = b6;
    cmd.field_11bc = 0;
    cmd.field_11c0 = 0.0f;
}

// Command 0x14: frame at a world position (identity binding), +0x11f0.  No callers in the image.
// @func 0x00db3f0
void sub_00db3f0(Character* pNpc, U32 v11f0, const Unk_Vec4& posWs, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x14, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = BoundFrame(posWs, Unk_Binding());
    cmd.field_11f0 = v11f0;
}

// Command 8: frame and parameters; +0x11bc/+0x11c0 cleared.
// @func 0x00db480
void sub_00db480(Character* pNpc, const BoundFrame& frame, U32 v11ac, U32 v11b0, U32 v11b8, bool b2, float f11a4,
                 Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 8, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = frame;
    cmd.field_11a4 = f11a4;
    cmd.field_11b0 = v11b0;
    cmd.field_11ac = v11ac;
    cmd.field_11b8 = v11b8;
    cmd.m_flag2 = b2;
    cmd.field_11bc = 0;
    cmd.field_11c0 = 0.0f;
}

// Command 0xa: as 0xdb280 with another kind.
// @func 0x00db520
void sub_00db520(Character* pNpc, U32 v119c, U32 v11ac, U32 v11b8, bool b2, Unk_SsGroupInstance* pGroup, U32 arg,
                 bool wait, float f11a4)
{
    BeginScriptCommand(pNpc, 0xa, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.field_119c = v119c;
    cmd.field_11a4 = f11a4;
    cmd.field_11ac = v11ac;
    cmd.field_11b0 = v11ac;
    cmd.field_11b8 = v11b8;
    cmd.m_flag2 = b2;
    cmd.field_11bc = 0;
    cmd.field_11c0 = 0.0f;
}

// Command 0xd ($script::npc-turn-to, wait-npc-turn-to): frame at a world position (identity
// binding), bit 1 = b1; +0x11bc/+0x11c0 cleared.
// @func 0x00db5b0
void sub_00db5b0(Character* pNpc, const Unk_Vec4& posWs, bool b1, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0xd, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.m_frame = BoundFrame(posWs, Unk_Binding());
    cmd.m_flag1 = b1;
    cmd.field_11bc = 0;
    cmd.field_11c0 = 0.0f;
}

// Command 6 ($script::npc-give-player, wait-npc-give-player): +0x11f4, +0x11f8, bit 0; clears bit 6
// of the NPC's +0xcd8 byte.
// @func 0x00db660
void sub_00db660(Character* pNpc, U32 v11f4, U32 v11f8, bool b0, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 6, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.field_11f4 = v11f4;
    cmd.field_11f8 = v11f8;
    cmd.m_flag0 = b0;
    UNK_AT(U8, pNpc, 0xcd8) &= ~0x40;
}

// Command 5 ($script::npc-move-to-player, wait-npc-move-to-player): clears bit 6 of the NPC's
// +0xcd8 byte.
// @func 0x00db6c0
void sub_00db6c0(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 5, pGroup, arg, wait);
    UNK_AT(U8, pNpc, 0xcd8) &= ~0x40;
}

// Command 0xe ($script::wait-for-npc-not-busy, wait-npc-holster-weapon).
// @func 0x00db6f0
void sub_00db6f0(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg)
{
    BeginScriptCommand(pNpc, 0xe, pGroup, arg, true);
}

// Command 0x10 ($script::wait-npc-aim-at-point, wait-npc-aim-at-object): optional frame, target
// process, +0x1198 = *pValue, +0x11a8, bit 1 of +0x1290; then aims (sub_086b4c0, mode 2) at the
// target's locator 0x3664cf97 (slot +0x258) when the target is alive, else at the frame's world
// position.
// @func 0x00db710
void sub_00db710(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait, float f11a8,
                 const BoundFrame* pFrame, Process* pTarget, const U32* pValue)
{
    BeginScriptCommand(pNpc, 0x10, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    if (pFrame)
        cmd.m_frame = *pFrame;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    cmd.m_hTarget.m_pRec = pRec;
    cmd.m_hTarget.m_id = id;
    cmd.field_1198 = *pValue;
    cmd.field_11a8 = f11a8;
    cmd.m_actionStarted = 1;

    Unk_Vec4 pos;
    if (Unk_ProcessFromHandle(pRec, id)) {
        Process* pObj = Unk_ProcessFromRecUnchecked(cmd.m_hTarget.m_pRec);
        pos = UNK_VCALL(Locator, pObj, 0x258, StringId32)(pObj, 0x3664cf97).m_pos;
    } else {
        pos = cmd.m_frame.GetLocatorWs().m_pos;
    }
    sub_086b4c0(pNpc, "", 0, "", &pos, 2);
}

// Command 0x11 ($script::npc-stop-aiming): sets bit 1 of +0x1290.
// @func 0x00db8d0
void sub_00db8d0(Character* pNpc, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x11, pGroup, arg, wait);
    Unk_NpcScriptCmd(pNpc)->m_actionStarted = 1;
}

// Command 0x17: +0x11f0, +0x11ac.
// @func 0x00db900
void sub_00db900(Character* pNpc, U32 v11f0, U32 v11ac, Unk_SsGroupInstance* pGroup, U32 arg, bool wait)
{
    BeginScriptCommand(pNpc, 0x17, pGroup, arg, wait);
    Unk_NpcScriptCommand& cmd = *Unk_NpcScriptCmd(pNpc);
    cmd.field_11f0 = v11f0;
    cmd.field_11ac = v11ac;
}
