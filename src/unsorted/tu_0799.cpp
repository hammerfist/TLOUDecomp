// tu_0799.cpp
//
// TU 799, 12 functions, 0x007bccc0 .. 0x007bd719.  Source path unknown (no assert file
// string).  Ten character / prop script natives (DB names '$script::<name>', from their
// registration records) and the static initialiser that registers them.
//
// All twelve functions are reconstructed (recon-obj-f: 0x7bccc0 and the initialiser;
// recon-obj-h: the ten natives).  Native C++ names are placeholders; the script names come
// from the registration records.
#include <stddef.h>
#include <stdint.h>

#include "unk/ndlib-util.h"     // StringToStringId
#include "unk/script.h"         // Unk_ScriptNativeRecord, sub_0bc3b70
#include "unk/gamelib-script.h" // ScriptArgIterator, g_1520710 / g_1520714, Unk_SV
#include "unk/game-object.h"    // Character, Unk_HealthIface

#define RECON_REGISTER_NATIVE(rec, name, func)                     \
    do {                                                           \
        Unk_ScriptNativeFn fn_ = (func);                           \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true)); \
    } while (0)

// Event send (tu_1205.cpp), declared as in nd-prop-control.cpp.
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
void sub_07c08b0(Character* self);   // character.cpp (TU 801): sleep the ragdoll [I]

// Character slot +0x6c0 returns a bool [V: `movzx ebx, al` after the call in 0x7bce92]; the
// frozen declaration in game-object.h says void, so the value is read through the slot.
// UNRESOLVED: proposed signature `bool vf_6c0()`.
static inline bool Unk_CharVf6c0(Character* c)
{
    typedef bool (*Fn)(Character*);
    return (*(Fn*)(*(char**)c + 0x6c0))(c);
}

static inline void Unk_BoxSet(Unk_BoxedValue* b, U64 v, U32 type)
{
    b->m_value = v;
    b->m_type = type;
}

static inline Character* Unk_ArgCharacter(ScriptArgIterator& it)
{
    return (Character*)it.sub_0812940(g_1520710, g_1520714);
}

// @func 0x007bccd0
// $script::character-set-invincibility (character mode, bool): mode -1 is reported as
// invalid but still applied.  The result of slot +0x6c0 is discarded [V].
Unk_ScriptValue Unk_Native_7bccd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Character* ch = Unk_ArgCharacter(it);
    I32 mode = it.sub_08119f0(-1, g_1520714);
    bool flag = it.sub_08119d0(false, g_1520714);
    if (ch) {
        if (mode == -1)
            it.sub_08118f0("%s: Setting invalid invincibility (%d) on character %s\n",
                           it.sub_0811900(), -1, ch->vf_30());
        ch->vf_6c0();
        ((Unk_HealthIface*)ch->field_3e8)->vf_130(mode, !flag);
    }
    return Unk_SV(0);
}

// @func 0x007bcdd0
// $script::character-sleep-ragdoll (character)
Unk_ScriptValue Unk_Native_7bcdd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Character* ch = Unk_ArgCharacter(it))
        sub_07c08b0(ch);
    return Unk_SV(0);
}

// @func 0x007bce40
// $script::character-is-dead? (character) -> slot +0x6c0
Unk_ScriptValue Unk_Native_7bce40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Character* ch = Unk_ArgCharacter(it);
    bool r = false;
    if (ch)
        r = Unk_CharVf6c0(ch);
    return Unk_SV(r);
}

// @func 0x007bceb0
// $script::character-is-down? (character) -> slot +0x6c8
Unk_ScriptValue Unk_Native_7bceb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Character* ch = Unk_ArgCharacter(it);
    bool r = false;
    if (ch)
        r = ch->vf_6c8();
    return Unk_SV(r);
}

// Sends a one-parameter event (parameter type 3 = string id / u32) to pObj and returns
// the reply.  INFERRED helper: the three natives below inline the same sequence.
static inline Unk_BoxedValue Unk_SendIdEvent(Process* pObj, StringId32 msg, U32 id)
{
    Unk_BoxedValue r, p0, p1, p2, p3;
    *(U32*)&p0.m_value = id;   // only the low dword is written [V]
    p0.m_type = 3;
    Unk_BoxSet(&p1, 0, 0);
    Unk_BoxSet(&p2, 0, 0);
    Unk_BoxSet(&p3, 0, 0);
    sub_0a71ca0(&r, NULL, 0, msg, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
    return r;
}

// @func 0x007bcf20
// $script::get-prop-id (game object, prop) -> the reply to event 0x3c757360, 0 without one.
Unk_ScriptValue Unk_Native_7bcf20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U32 id = it.sub_0811a90(0, g_1520714);
    U32 r = 0;
    if (pObj && id) {
        Unk_BoxedValue v = Unk_SendIdEvent(pObj, 0x3c757360, id);
        r = v.m_type ? (U32)v.m_value : 0;
    }
    return Unk_SV(r);
}

// @func 0x007bd050
// $script::spawn-prop (character, prop): event 0x5a1263f6.
Unk_ScriptValue Unk_Native_7bd050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Character* ch = Unk_ArgCharacter(it);
    U32 id = it.sub_0811a90(0, g_1520714);
    if (ch && id)
        Unk_SendIdEvent(ch, 0x5a1263f6, id);
    return Unk_SV(0);
}

// @func 0x007bd160
// $script::destroy-prop (character, prop): event 0x74cb6920.
Unk_ScriptValue Unk_Native_7bd160(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Character* ch = Unk_ArgCharacter(it);
    U32 id = it.sub_0811a90(0, g_1520714);
    if (ch && id)
        Unk_SendIdEvent(ch, 0x74cb6920, id);
    return Unk_SV(0);
}

// @func 0x007bd270
// $script::get-vulnerability (character) -> Character +0x5a0 (sign-extended), 0 without one.
Unk_ScriptValue Unk_Native_7bd270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Character* ch = Unk_ArgCharacter(it);
    I64 r = 0;
    if (ch)
        r = ch->field_5a0;
    return Unk_SV((U64)r);
}

// @func 0x007bd2e0
// $script::character-play-additive-hit-reaction (character, anim id, float = 1.0, bool):
// event 0x9ac4db2c {id (3), float (6), bool (1)}.  Sent even without a character (to a
// NULL handle) [V].
Unk_ScriptValue Unk_Native_7bd2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    Character* ch = Unk_ArgCharacter(it);
    StringId32 anim = it.NextStringId(g_1520710, g_1520714);
    float f = it.NextFloat(1.0f, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    Unk_ProcessHandleRec* rec = NULL;
    U32 pid = 0;
    if (ch) {
        rec = ch->m_pHandle;
        pid = ch->field_8c;
    }
    Unk_BoxedValue r, p0, p1, p2, p3;
    *(U32*)&p0.m_value = anim;
    p0.m_type = 3;
    *(float*)&p1.m_value = f;
    p1.m_type = 6;
    *(U8*)&p2.m_value = b;
    p2.m_type = 1;
    Unk_BoxSet(&p3, 0, 0);
    sub_0a71ca0(&r, NULL, 0, 0x9ac4db2c, rec, pid, &p0, &p1, &p2, &p3);
    return Unk_SV(0);
}

// @func 0x007bd430
// $script::character-abort-additive-hit-reaction (character, float = 0.2): event 0xafa2d404.
Unk_ScriptValue Unk_Native_7bd430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Character* ch = Unk_ArgCharacter(it);
    float f = it.NextFloat(0.2f, g_1520714);
    Unk_ProcessHandleRec* rec = NULL;
    U32 pid = 0;
    if (ch) {
        rec = ch->m_pHandle;
        pid = ch->field_8c;
    }
    Unk_BoxedValue r, p0, p1, p2, p3;
    *(float*)&p0.m_value = f;
    p0.m_type = 6;
    Unk_BoxSet(&p1, 0, 0);
    Unk_BoxSet(&p2, 0, 0);
    Unk_BoxSet(&p3, 0, 0);
    sub_0a71ca0(&r, NULL, 0, 0xafa2d404, rec, pid, &p0, &p1, &p2, &p3);
    return Unk_SV(0);
}

Unk_ScriptNativeRecord g_1645438, g_1645450, g_1645468, g_1645480, g_1645498,
                       g_16454b0, g_16454c8, g_16454e0, g_16454f8, g_1645510;

// @func 0x007bccc0
// INFERRED: empty function; its only caller is 0x6ed540.
void sub_07bccc0()
{
}

// @func 0x007bd540 sym=_GLOBAL__sub_I_tu_0799.cpp
// Static initialiser: register the ten natives, in source order.
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_1645438, "character-set-invincibility", Unk_Native_7bccd0);
    RECON_REGISTER_NATIVE(g_1645450, "character-sleep-ragdoll", Unk_Native_7bcdd0);
    RECON_REGISTER_NATIVE(g_1645468, "character-is-dead?", Unk_Native_7bce40);
    RECON_REGISTER_NATIVE(g_1645480, "character-is-down?", Unk_Native_7bceb0);
    RECON_REGISTER_NATIVE(g_1645498, "get-prop-id", Unk_Native_7bcf20);
    RECON_REGISTER_NATIVE(g_16454b0, "spawn-prop", Unk_Native_7bd050);
    RECON_REGISTER_NATIVE(g_16454c8, "destroy-prop", Unk_Native_7bd160);
    RECON_REGISTER_NATIVE(g_16454e0, "get-vulnerability", Unk_Native_7bd270);
    RECON_REGISTER_NATIVE(g_16454f8, "character-play-additive-hit-reaction", Unk_Native_7bd2e0);
    RECON_REGISTER_NATIVE(g_1645510, "character-abort-additive-hit-reaction", Unk_Native_7bd430);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init799 { Unk_Init799() { RegisterNatives(); } } s_init799;
}  // namespace
