// shared/src/gamelib/gameplay/character-lip-sync.cpp (TU 821, 0x7eda40..0x7eddc1, 4 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// A small lip-sync weight smoother: an 8-byte object {current weight, last input}
// drives the weight of the animation layer 0x94bb3775 (animation 0x55c118a9) towards
// an input level, at speeds g_15206c8 / g_15206cc per second.  The TU also registers
// the debug console command "vox" (sends event 0x13011b9c with the argument string to
// the object returned by the game interface's slot +0x60).
//
// Names with image evidence: $cmd::vox (DB; command string "vox"), Update (assert
// function string).  The owning class name is UNRESOLVED (Unk_LipSyncWeight).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/ndlib-io.h"     // sub_09ada40, Unk_CmdHandler
#include "unk/startup.h"      // g_1524a70

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

#define LIP_SYNC_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/character-lip-sync.cpp"

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites; roles [I]).
// ---------------------------------------------------------------------------
void* sub_09f9d20(void* pAnimControl, StringId32 layer);
void* sub_09f9460(void* pAnimControl, StringId32 layer, U32 a, U32 b);
void* sub_09b5ef0(void* pLayer);
float GetProcessDeltaTime();
void  sub_0becb40(void** p, void* v);                 // boxedvalue.cpp: store pointer
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // send now
extern float g_15206c4;   // input level for full weight [I]
extern float g_15206c8;   // blend speed while talking [I]
extern float g_15206cc;   // blend speed when silent [I]
extern U8 g_1647230[];    // console command record of "vox"

// Play parameters of sub_09e1050 (as in ss-animate-simple.cpp; 0x90 bytes). [V offsets]
struct Unk_SimplePlayParams
{
    U8         field_00;      // +0x00 2
    U8         pad_01[3];
    float      m_startPhase;  // +0x04
    float      m_fadeIn;      // +0x08
    float      m_speed;       // +0x0c
    float      field_10;      // +0x10
    U8         m_loopForced;  // +0x14
    U8         field_15;      // +0x15
    U8         field_16;
    U8         m_loop;        // +0x17
    U8         m_userApRef;   // +0x18
    U8         field_19;      // +0x19
    U8         field_1a;      // +0x1a
    U8         pad_1b[5];
    BoundFrame m_apRef;       // +0x20
    I32        m_startMode;   // +0x80
    float      field_84;      // +0x84 0.3
    U8         field_88;      // +0x88 2
    U8         field_89;
    U8         pad_8a[6];
};
bool sub_09e1050(void* pLayer, StringId32 animId, const Unk_SimplePlayParams* pParams);

// The smoother (8 bytes). [V]
struct Unk_LipSyncWeight
{
    float m_weight;   // +0x00 current layer weight
    float m_last;     // +0x04 input of the previous update

    Unk_LipSyncWeight();
    void Update(float level, void* pAnimControl);
};

// ===========================================================================

// INFERRED: store a string in a boxed value (type 7).
static inline void BoxString(Unk_BoxedValue* pBox, char* str)
{
    pBox->m_type = 7;
    sub_0becb40((void**)&pBox->m_value, str);
}

// @func 0x007eda40 sym=_ZL7cmd_voxiPPc
// Name: DB '$cmd::vox' [string-evidence: command "vox"].  vox <name>: send event
// 0x13011b9c (name, 1.0, 0.0, none) from the context process to the game interface's
// object (slot +0x60 with argument 0).
static void cmd_vox(int argc, char** argv)
{
    if (argc != 2)
        return;
    Process* ctx = GetContextProcess();
    Unk_ProcessHandleRec* fromRec = ctx ? ctx->m_pHandle : NULL;
    U32 fromPid = ctx ? ctx->field_8c : 0;
    Unk_GameIface* gi = g_1524a70.field_00;
    Process* to = ((Process* (*)(Unk_GameIface*, U32))((*(void***)gi)[0x60 / 8]))(gi, 0);
    Unk_ProcessHandleRec* toRec = to ? to->m_pHandle : NULL;
    U32 toPid = to ? to->field_8c : 0;
    Unk_BoxedValue name;
    BoxString(&name, argv[1]);
    Unk_BoxedValue one;
    one.m_type = 6;
    *(float*)&one.m_value = 1.0f;
    Unk_BoxedValue zero;
    zero.m_type = 6;
    *(float*)&zero.m_value = 0.0f;
    Unk_BoxedValue none;
    none.m_type = 0;
    none.m_value = 0;
    Unk_BoxedValue r;
    sub_0a71ca0(&r, fromRec, fromPid, 0x13011b9c, toRec, toPid, &name, &one, &zero, &none);
}

// @func 0x007edb40
Unk_LipSyncWeight::Unk_LipSyncWeight()
{
    *(U64*)this = 0;
}

// @func 0x007edb50
// Name: 'Update' [string-evidence: assert function name].  Only while lip sync is
// enabled (g_1524a70+0x10 -> byte +0x32).
void Unk_LipSyncWeight::Update(float level, void* pAnimControl)
{
    if (*((U8*)*(void**)((U8*)&g_1524a70 + 0x10) + 0x32) == 0)
        return;
    void* pLayer = sub_09f9d20(pAnimControl, 0x94bb3775);
    if (pLayer == NULL) {
        pLayer = sub_09f9460(pAnimControl, 0x94bb3775, 1, 2);
        RECON_ASSERT(pLayer != NULL, "pLayer != NULL", LIP_SYNC_FILE, "Update", 0x32);
    }
    float level01 = level / g_15206c4;
    float target = 1.0f < level01 ? 1.0f : level01;
    if (target > 0.0f && sub_09b5ef0(pLayer) == NULL) {
        Unk_SimplePlayParams params;
        params.field_00 = 2;
        params.m_startPhase = 0.0f;
        params.m_fadeIn = 0.0f;
        params.m_speed = 1.0f;
        params.field_10 = 1.0f;
        params.field_1a = 0;
        *(U16*)&params.m_userApRef = 0;
        *(U32*)&params.m_loopForced = 0;
        params.m_startMode = 0;
        params.field_84 = 0.3f;
        *(U16*)&params.field_88 = 2;
        sub_09e1050(pLayer, 0x55c118a9, &params);
    }
    float rate, delta;
    if (level < 2.0f) {
        float speed = g_15206cc;
        float r = GetProcessDeltaTime() * speed;
        rate = r > 0.0f ? r : 0.0f;
        delta = 0.0f - m_weight;
    } else {
        float change = level - m_last;
        float speed = g_15206c8;
        float r = GetProcessDeltaTime() * speed * __builtin_fabsf(change);
        rate = r > 0.0f ? r : 0.0f;
        delta = target - m_weight;
    }
    float step;
    if (delta < 0.0f)
        step = delta > -rate ? delta : -rate;
    else
        step = delta < rate ? delta : rate;
    m_weight += step;
    sub_09f5120((AnimLayer*)pLayer, m_weight, 0.0f, true);
    m_last = level;
}

// @func 0x007edda0 sym=_GLOBAL__sub_I_character_lip_sync.cpp
// Static initialiser: console command "vox".
static void RegisterCommands()
{
    sub_09ada40(g_1647230, "vox", (Unk_CmdHandler)cmd_vox, NULL, true);
}
static struct Unk_Init821 { Unk_Init821() { RegisterCommands(); } } s_init821;
