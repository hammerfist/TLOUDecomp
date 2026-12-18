// Reconstruction of TU 1204 (0xa6f4f0..0xa71aba, 33 functions).
// No source-path string; it sits between processlist.cpp (1201) and
// process-tree.cpp (1203)/event code (1205).  The only file string is the
// inlined '.\ndlib/process/event.h' PushParam assert.
//
// Content: the event script natives ($script::event-arg-*, event-return-*,
// event-sender*, send-simple-event, send-event, broadcast-event,
// event-query-*, print-event, event-level?, event-my-level?) and their static
// registration (sub_0a71600).  Native names come from the registration table
// (StringToStringId(name) + sub_0bc3b70); C++ names stay sub_XXXXXXX.
//
// Patterns shared by all natives:
//  * ScriptArgIterator (TU 841) on the stack, 0x28 bytes; its "required" and
//    "advance" arguments are the ints g_1520710 / g_1520714 (event-sender and
//    sub_0a70930 use g_1647b94 as "required" instead).
//  * The current event is it.GetEvent(required) (sub_0813170).  Errors go to the
//    iterator's printf (sub_08118f0, an empty function in this build) and the
//    native returns 0.
//  * The "%s" event-name argument of the :return-events message is the TU-local
//    "" (a debug string-id lookup compiled out) [I].
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/script.h"
#include "unk/text.h"
#include "unk/assert.h"

// @func 0x00a6f4f0 sym=_ZL11sub_0a6f4f0PcmPKcz
// @func 0x00a6f5b0 sym=_ZL11sub_0a6f5b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6f4f0, sub_0a6f5b0)

static const char s_eventH[] = ".\\ndlib/process/event.h";

// ---------------------------------------------------------------------------
// ScriptArgIterator (gamelib/script/nd-script-arg-iterator.cpp, TU 841).  Local
// view: only the members used here.  Layout from its accessors (0x8119d0..0x811b90).
// The "def" argument is returned when the arguments are exhausted.
// ---------------------------------------------------------------------------
class ScriptArgIterator
{
public:
    U32              m_argc;     // +0x00 [V]
    U32              pad_04;
    Unk_ScriptValue* m_argv;     // +0x08 [V]
    U32              m_index;    // +0x10 [V] next argument
    U32              pad_14;
    const void*      m_self;     // +0x18 [V] native (LookupNativeKey key)
    const char*      field_20;   // +0x20 [V] native name cache
    U64              field_28;   // +0x28 size 0x30 from the callers' stack slots [I]

    ScriptArgIterator(int argc, Unk_ScriptValue* argv, const void* self, int expected);   // 0x8118a0
    ~ScriptArgIterator();                                                                  // 0x811930

    void        sub_08118f0(const char* fmt, ...);             // error printf (empty body)
    const char* sub_0811900();                                 // native name
    bool        sub_08119d0(bool def, int advance);            // next bool (value != 0)
    I32         sub_08119f0(I32 def, int advance);             // next I32
    U32         sub_0811a10(U32 def, int advance);             // next U32
    U64         sub_0811a50(U64 def, int advance);             // next 64-bit value
    float       NextFloat(float def, int advance);             // 0x811a70 [DB name]
    U32         sub_0811a90(U32 def, int advance);             // next 32-bit id
    StringId32  NextStringId(int required, int advance);       // 0x811ab0 [DB name]
    void*       sub_0811b90(int required, int advance);        // next pointer
    void*       sub_0813110(int required);                     // current state-script instance
    Unk_Event*  sub_0813170(int required);                     // current event
};

extern int g_1520710;   // "required" argument passed to the iterator [V]
extern int g_1520714;   // "advance" argument passed to the iterator [V]
extern int g_1647b94;   // alternative "required" argument (bss)       [V]

// BoxedValue (boxedvalue.cpp, TU 1386): unk/ndlib-util.h cannot be included next to
// process.h (Unk_ProcessHandle clash); this completes process.h's forward
// declaration with the same layout and the one member used here.
struct BoxedValue
{
    U64 m_value;
    U32 m_extra;
    U32 m_type;
    void* GetPointer() const;   // 0xbecb50
};
void sub_0becb40(void** p, void* v);   // boxedvalue.cpp: store pointer

// State-script side (gamelib/state-script, TUs 756/757/764/765).  Roles [I].
void* sub_0761c10();                         // ss-context.cpp: current context
void* sub_07624b0(void* ctx, int depth);     // ss-context.cpp: current instance
void* sub_0762560(void* ctx, int depth);     // ss-context.cpp: current track group [I]
bool  sub_0768110(void* inst, StringId32 msg);   // ss-instance.cpp: msg listed in :return-events
void* sub_0763700(void* inst);               // ss-instance.cpp: level record (+0x74 level id)
void  sub_0774bb0(void* trackGroup, const Unk_BoxedValue* v);   // ss-track-group.cpp: set return value
struct Unk_1642b90;
extern Unk_1642b90 g_1642b90;                // ss-manager object (tu_1388.cpp)
StringId32 sub_07784e0(Unk_1642b90* mgr);    // ss-manager.cpp: region-context sender id [I]
void  sub_0777390(Unk_1642b90* mgr, StringId32 msg, const Unk_BoxedValue* p0,
                  const Unk_BoxedValue* p1, const Unk_BoxedValue* p2,
                  const Unk_BoxedValue* p3);   // ss-manager.cpp: broadcast [I]

static inline Unk_ScriptValue Unk_SV(U64 v)
{
    Unk_ScriptValue r;
    r.m_u64 = v;
    return r;
}

// Event::PushParam (event.h, inlined).
static inline void Unk_EventPushParam(Unk_Event* ev, const Unk_BoxedValue& v)
{
    RECON_ASSERT(ev->m_numParams < 0x40, "m_numParams < kMaxFixedParams", s_eventH, "PushParam", 0xb8);
    ev->m_params[ev->m_numParams] = v;
    ev->m_numParams++;
}

// Event::GetParam (event.h, inlined): the empty value past the end.
static inline const Unk_BoxedValue* Unk_EventGetParam(const Unk_Event* ev, int i)
{
    return i < ev->m_numParams ? &ev->m_params[i] : &g_17697c0;
}

// The sender, dereferenced through its handle (with the access hooks).
static inline Process* Unk_EventSender(const Unk_Event* ev)
{
    return Unk_ProcessFromHandle(ev->m_senderRec, ev->m_senderPid);
}

// ===========================================================================
// event-arg-*
// ===========================================================================

// $script::event-arg-count
// @func 0x00a6f6d0
Unk_ScriptValue sub_0a6f6d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    I64 n = 0;
    Unk_Event* ev = it.sub_0813170(g_1520710);
    if (ev)
        n = ev->m_numParams;
    return Unk_SV((U64)n);
}

// $script::event-arg-symbol: string id parameter (type 3).
// @func 0x00a6f730
Unk_ScriptValue sub_0a6f730(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    U32 r = 0;
    if (ev) {
        int n = ev->m_numParams;
        if (idx < 0 || idx >= n)
            it.sub_08118f0("event-arg-symbol: Invalid argument index %d (event had %d args)\n", idx, n);
        else if (ev->m_params[idx].m_type == 3)
            r = (U32)ev->m_params[idx].m_value;
        else
            it.sub_08118f0("event-arg-symbol: Event arg %d was neither a string id nor a string\n", idx);
    }
    return Unk_SV(r);
}

// $script::event-arg-float
// @func 0x00a6f800
Unk_ScriptValue sub_0a6f800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    float f = 0.0f;
    if (ev) {
        int n = ev->m_numParams;
        if (idx < 0 || idx >= n) {
            it.sub_08118f0("event-arg-float: Invalid argument index %d (event had %d args)\n", idx, n);
        } else {
            const Unk_BoxedValue& p = ev->m_params[idx];
            switch (p.m_type) {
            case 2: f = (float)*(const I32*)&p.m_value; break;
            case 3: f = (float)*(const U32*)&p.m_value; break;
            case 4: f = (float)(I64)p.m_value; break;
            case 5: f = (float)p.m_value; break;
            case 6: f = *(const float*)&p.m_value; break;
            case 10:
            case 11:
                it.sub_08118f0("event-arg-float: Event arg %d is unsupported vector type\n", idx);
                break;
            default:
                it.sub_08118f0("event-arg-float: Event arg %d was not numeric\n", idx);
                break;
            }
        }
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    r.m_float = f;
    return r;
}

// Shared body of event-arg-int32 and event-arg-boolean (messages carry the
// native's name).  Name INFERRED.
// @func 0x00a6f990
Unk_ScriptValue sub_0a6f990(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    I32 r = 0;
    if (ev) {
        if (idx < 0 || idx >= ev->m_numParams) {
            it.sub_08118f0("%s: Invalid argument index %d (event had %d args)\n", it.sub_0811900(), idx,
                           (int)ev->m_numParams);
        } else {
            const Unk_BoxedValue& p = ev->m_params[idx];
            switch (p.m_type) {
            case 1: r = *(const U8*)&p.m_value; break;
            case 2:
            case 3:
            case 4:
            case 5: r = *(const I32*)&p.m_value; break;
            case 6: r = (I32)*(const float*)&p.m_value; break;
            case 10:
            case 11:
                it.sub_08118f0("%s: Event arg %d is unsupported vector type\n", it.sub_0811900(), idx);
                break;
            default:
                it.sub_08118f0("%s: Event arg %d was not numeric\n", it.sub_0811900(), idx);
                break;
            }
        }
    }
    return Unk_SV((U64)(I64)r);
}

// $script::event-arg-int32 (a thunk to the shared body)
// @func 0x00a6f980
Unk_ScriptValue sub_0a6f980(int argc, Unk_ScriptValue* argv, const void* self)
{
    return sub_0a6f990(argc, argv, self);
}

// $script::event-arg-uint64.  The messages reuse the event-arg-float strings
// (as compiled).
// @func 0x00a6fae0
Unk_ScriptValue sub_0a6fae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    U64 r = 0;
    if (ev) {
        int n = ev->m_numParams;
        if (idx < 0 || idx >= n) {
            it.sub_08118f0("event-arg-float: Invalid argument index %d (event had %d args)\n", idx, n);
        } else {
            const Unk_BoxedValue& p = ev->m_params[idx];
            switch (p.m_type) {
            case 2: r = (U64)(I64)*(const I32*)&p.m_value; break;
            case 3: r = *(const U32*)&p.m_value; break;
            case 4:
            case 5: r = p.m_value; break;
            case 10:
            case 11:
                it.sub_08118f0("event-arg-float: Event arg %d is unsupported vector type\n", idx);
                break;
            default:
                it.sub_08118f0("event-arg-float: Event arg %d was not numeric\n", idx);
                break;
            }
        }
    }
    return Unk_SV(r);
}

// $script::event-arg-boolean
// @func 0x00a6fbe0
Unk_ScriptValue sub_0a6fbe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(sub_0a6f990(argc, argv, self).m_i32 != 0);
}

// $script::event-arg-bound-frame: pointer parameters (types 9, 13, 14).
// @func 0x00a6fc00
Unk_ScriptValue sub_0a6fc00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    void* r = NULL;
    if (ev) {
        int n = ev->m_numParams;
        if (idx < 0 || idx >= n) {
            it.sub_08118f0("event-arg-bound-frame: Invalid argument index %d (event had %d args)\n", idx, n);
        } else {
            const Unk_BoxedValue& p = ev->m_params[idx];
            switch (p.m_type) {
            case 2:
            case 3:
            case 4:
            case 5:
                it.sub_08118f0("event-arg-bound-frame: Event arg %d should be a pointer\n", idx);
                break;
            case 9:
            case 13:
            case 14:
                r = ((const BoxedValue*)&p)->GetPointer();
                break;
            case 10:
            case 11:
                it.sub_08118f0("event-arg-bound-frame: Event arg %d is unsupported vector type\n", idx);
                break;
            default:
                it.sub_08118f0("event-arg-bound-frame: Event arg %d was not numeric\n", idx);
                break;
            }
        }
    }
    Unk_ScriptValue v;
    v.m_ptr = r;
    return v;
}

// event-arg-vector / -point / -string: one parameter type each; the messages
// reuse the event-arg-bound-frame strings (as compiled).
template<U32 type>
static inline void* Unk_EventArgTyped(ScriptArgIterator& it, const char* wrongTypeMsg)
{
    I32 idx = it.sub_08119f0(-1, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    if (!ev)
        return NULL;
    int n = ev->m_numParams;
    if (idx < 0 || idx >= n) {
        it.sub_08118f0("event-arg-bound-frame: Invalid argument index %d (event had %d args)\n", idx, n);
        return NULL;
    }
    const Unk_BoxedValue& p = ev->m_params[idx];
    // Q14: Test the four non-pointer tags explicitly for the unsigned range check.
    if (p.m_type == 2 || p.m_type == 3 || p.m_type == 4 || p.m_type == 5) {
        it.sub_08118f0("event-arg-bound-frame: Event arg %d should be a pointer\n", idx);
        return NULL;
    }
    if (p.m_type == type)
        return ((const BoxedValue*)&p)->GetPointer();
    it.sub_08118f0(wrongTypeMsg, idx);
    return NULL;
}

// $script::event-arg-vector (type 11)
// @func 0x00a6fd10
Unk_ScriptValue sub_0a6fd10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_ScriptValue v;
    // Q14: Specialize the event argument check for this tag.
    v.m_ptr = Unk_EventArgTyped<11>(it, "event-arg-bound-frame: Event arg %d was not vector type\n");
    return v;
}

// $script::event-arg-point (type 10)
// @func 0x00a6fe00
Unk_ScriptValue sub_0a6fe00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_ScriptValue v;
    // Q14: Specialize the event argument check for this tag.
    v.m_ptr = Unk_EventArgTyped<10>(it, "event-arg-bound-frame: Event arg %d was not point type\n");
    return v;
}

// $script::event-arg-string (type 7)
// @func 0x00a6fef0
Unk_ScriptValue sub_0a6fef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_ScriptValue v;
    // Q14: Specialize the event argument check for this tag.
    v.m_ptr = Unk_EventArgTyped<7>(it, "event-arg-bound-frame: Event arg %d was not string type\n");
    return v;
}

// ===========================================================================
// event-return-*: store the response of the event being handled by the current
// state script.  Only events listed under :return-events may return a value.
// ===========================================================================
static inline bool Unk_CheckEventReturn(ScriptArgIterator& it)
{
    void* inst = sub_07624b0(sub_0761c10(), -1);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    if (!inst || !ev)
        return false;
    if (!sub_0768110(inst, ev->m_message)) {
        it.sub_08118f0("%s: Event '%s' not listed under :return-events in ss-options -- return value will be incorrect!\n",
                       it.sub_0811900(), "");
        return false;
    }
    return true;
}

// $script::event-return-symbol (type 3, a zero id is not stored)
// @func 0x00a6ffe0
Unk_ScriptValue sub_0a6ffe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    // Q14: Reload the event before testing the symbol ID and boxing a nonzero result.
    if (!Unk_CheckEventReturn(it))
        return Unk_SV(0);
    void* group = sub_0762560(sub_0761c10(), -1);
    if (group && it.sub_0813170(g_1520710) && sym != 0) {
        Unk_BoxedValue v;
        v.m_type = 3;
        *(U32*)&v.m_value = sym;
        sub_0774bb0(group, &v);
    }
    return Unk_SV(0);
}

// $script::event-return-float (type 6)
// @func 0x00a70100
Unk_ScriptValue sub_0a70100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    // Q14: Box the result only after the group and event checks.
    if (!Unk_CheckEventReturn(it))
        return Unk_SV(0);
    void* group = sub_0762560(sub_0761c10(), -1);
    if (group && it.sub_0813170(g_1520710)) {
        Unk_BoxedValue v;
        v.m_type = 6;
        *(float*)&v.m_value = f;
        sub_0774bb0(group, &v);
    }
    return Unk_SV(0);
}

// $script::event-return-int32 (type 2)
// @func 0x00a70220
Unk_ScriptValue sub_0a70220(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 i = it.sub_08119f0(0, g_1520714);
    // Q14: Box the result only after the group and event checks.
    if (!Unk_CheckEventReturn(it))
        return Unk_SV(0);
    void* group = sub_0762560(sub_0761c10(), -1);
    if (group && it.sub_0813170(g_1520710)) {
        Unk_BoxedValue v;
        v.m_type = 2;
        *(I32*)&v.m_value = i;
        sub_0774bb0(group, &v);
    }
    return Unk_SV(0);
}

// $script::event-return-uint32 (type 3)
// @func 0x00a70330
Unk_ScriptValue sub_0a70330(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 u = it.sub_0811a10(0, g_1520714);
    // Q14: Box the result only after the group and event checks.
    if (!Unk_CheckEventReturn(it))
        return Unk_SV(0);
    void* group = sub_0762560(sub_0761c10(), -1);
    if (group && it.sub_0813170(g_1520710)) {
        Unk_BoxedValue v;
        v.m_type = 3;
        *(U32*)&v.m_value = u;
        sub_0774bb0(group, &v);
    }
    return Unk_SV(0);
}

// $script::event-return-boolean (type 1)
// @func 0x00a70440
Unk_ScriptValue sub_0a70440(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    bool b = it.sub_08119d0(false, g_1520714);
    // Q14: Box the result only after the group and event checks.
    if (!Unk_CheckEventReturn(it))
        return Unk_SV(0);
    void* group = sub_0762560(sub_0761c10(), -1);
    if (group && it.sub_0813170(g_1520710)) {
        Unk_BoxedValue v;
        v.m_type = 1;
        *(bool*)&v.m_value = b;
        sub_0774bb0(group, &v);
    }
    return Unk_SV(0);
}

// ===========================================================================
// Sender queries
// ===========================================================================

// $script::event-sender?: is the sender the process with this user id (+0xa8)?
// @func 0x00a70550
Unk_ScriptValue sub_0a70550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    // Q14: Resolve the sender conditionally and share one zero return for all failures.
    Process* s = id && ev ? Unk_EventSender(ev) : nullptr;
    if (s && s->field_a8 == id) return Unk_SV(1);
    return Unk_SV(0);
}

// $script::event-sender-is-type?: compares the sender's type id (+0x30).
// @func 0x00a70650
Unk_ScriptValue sub_0a70650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 type = it.NextStringId(g_1520710, g_1520714);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    // Q14: Resolve the sender conditionally and share one zero return for all failures.
    Process* s = type && ev ? Unk_EventSender(ev) : nullptr;
    if (s && s->field_30 == type) return Unk_SV(1);
    return Unk_SV(0);
}

// $script::event-sender: the sender's user id; outside an event, the region
// context's id from the state-script manager.
// @func 0x00a70740
Unk_ScriptValue sub_0a70740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    U32 r = 0;
    Unk_Event* ev = it.sub_0813170(g_1647b94);
    if (ev) {
        Process* s = Unk_EventSender(ev);
        if (s)
            r = s->field_a8;
    } else {
        r = sub_07784e0(&g_1642b90);
        if (!r)
            it.sub_08118f0("%s: Not in a state script context or a region context\n", it.sub_0811900());
    }
    return Unk_SV(r);
}

// ===========================================================================
// Sending
// ===========================================================================

// $script::send-simple-event (receiver, message): parameterless, may be deferred.
// @func 0x00a70860
Unk_ScriptValue sub_0a70860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 receiver = it.NextStringId(g_1520710, g_1520714);
    StringId32 msg = it.NextStringId(g_1520710, g_1520714);
    Process* ctx = GetContextProcess();
    Unk_Event ev;
    sub_00134e0(&ev, msg, ctx ? ctx->m_pHandle : NULL, ctx ? ctx->field_8c : 0);
    sub_0a73120(&ev, receiver, NULL, -1.0f);
    sub_0a72680(&ev);
    return Unk_SV(0);
}

// Pushes the remaining script arguments as (type tag, value) pairs:
// 0 bool, 1 int32, 2 uint32, 3 float, 4 string id, 5 vector pointer (skipped
// when noPointers or NULL), 6 pointer, 7 text id (looked up in the common text
// table, pushed as a pointer), 8 uint64.  Unknown tags are skipped.  Tag names
// INFERRED from the BoxedValue types they produce.
// @func 0x00a70930
void sub_0a70930(Unk_Event* ev, ScriptArgIterator* it, bool noPointers)
{
    U32 argc = it->m_argc;
    U32 i = it->m_index;
    for (; i < argc - 1; i += 2) {
        Unk_BoxedValue v;
        switch (it->sub_08119f0(0, g_1520714)) {
        case 0:
            *(bool*)&v.m_value = it->sub_08119d0(false, g_1520714);
            v.m_type = 1;
            break;
        case 1:
            *(I32*)&v.m_value = it->sub_08119f0(0, g_1520714);
            v.m_type = 2;
            break;
        case 2:
            *(U32*)&v.m_value = it->sub_0811a10(0, g_1520714);
            v.m_type = 3;
            break;
        case 3:
            *(float*)&v.m_value = it->NextFloat(0.0f, g_1520714);
            v.m_type = 6;
            break;
        case 4:
            *(U32*)&v.m_value = it->sub_0811a90(0, g_1520714);
            v.m_type = 3;
            break;
        case 5: {
            if (noPointers)
                continue;
            void* p = it->sub_0811b90(g_1647b94, g_1520714);
            if (!p)
                continue;
            v.m_type = 11;
            sub_0becb40((void**)&v.m_value, p);
            break;
        }
        case 6: {
            void* p = it->sub_0811b90(g_1647b94, g_1520714);
            v.m_type = 9;
            sub_0becb40((void**)&v.m_value, p);
            break;
        }
        case 7: {
            const char* s = sub_0be50f0(&g_1a89460, it->sub_0811a90(0, g_1520714));
            v.m_type = 9;
            sub_0becb40((void**)&v.m_value, (void*)s);
            break;
        }
        case 8:
            v.m_value = it->sub_0811a50(0, g_1520714);
            v.m_type = 5;
            break;
        default:
            continue;
        }
        Unk_EventPushParam(ev, v);
    }
    if (i != argc)
        it->sub_08118f0("%s: Uneven number of event arguments passed\n", it->sub_0811900());
}

// Builds an event with the iterator's remaining arguments, sends it at once and
// converts the response to a script value (bool, int32 sign-extended, uint32 /
// float bits, uint64; other types and failed sends give 0).
// @func 0x00a70e10
U64 sub_0a70e10(StringId32 msg, StringId32 receiverId, ScriptArgIterator* it)
{
    Process* ctx = GetContextProcess();
    Unk_Event ev;
    sub_00134e0(&ev, msg, ctx ? ctx->m_pHandle : NULL, ctx ? ctx->field_8c : 0);
    sub_0a70930(&ev, it, false);
    U64 r = 0;
    if (sub_0a73120(&ev, receiverId, NULL, -1.0f) == 0) {
        Unk_BoxedValue resp;
        sub_0becd80(Unk_AsBoxed(&resp), Unk_AsBoxed(&ev.m_response));
        switch (resp.m_type) {
        case 1: r = *(const U8*)&resp.m_value; break;
        case 2: r = (U64)(I64)*(const I32*)&resp.m_value; break;
        case 3:
        case 6: r = *(const U32*)&resp.m_value; break;
        case 5: r = resp.m_value; break;
        default: r = 0; break;
        }
    }
    sub_0a72680(&ev);
    return r;
}

// $script::send-event (message, receiver, args...)
// @func 0x00a70f20
Unk_ScriptValue sub_0a70f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 msg = it.NextStringId(g_1520710, g_1520714);
    StringId32 receiver = it.NextStringId(g_1520710, g_1520714);
    U64 r = 0;
    if (msg && receiver)
        r = sub_0a70e10(msg, receiver, &it);
    return Unk_SV(r);
}

// $script::broadcast-event (message, args...): at most four parameters reach
// the state-script manager's broadcast.
// @func 0x00a70fc0
Unk_ScriptValue sub_0a70fc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 msg = it.NextStringId(g_1520710, g_1520714);
    if (msg) {
        Process* ctx = GetContextProcess();
        Unk_Event ev;
        sub_00134e0(&ev, msg, ctx ? ctx->m_pHandle : NULL, ctx ? ctx->field_8c : 0);
        sub_0a70930(&ev, &it, false);
        Unk_BoxedValue e0, e1, e2, e3;   // BoxedValue(): value 0, type 0
        e0.m_value = 0; e0.m_type = 0;
        e1.m_value = 0; e1.m_type = 0;
        e2.m_value = 0; e2.m_type = 0;
        e3.m_value = 0; e3.m_type = 0;
        switch (ev.m_numParams) {
        case 0:
            sub_0777390(&g_1642b90, msg, &e0, &e1, &e2, &e3);
            break;
        case 1:
            sub_0777390(&g_1642b90, msg, &ev.m_params[0], &e1, &e2, &e3);
            break;
        case 2:
            sub_0777390(&g_1642b90, msg, &ev.m_params[0], Unk_EventGetParam(&ev, 1), &e2, &e3);
            break;
        case 3:
            sub_0777390(&g_1642b90, msg, &ev.m_params[0], Unk_EventGetParam(&ev, 1),
                        Unk_EventGetParam(&ev, 2), &e3);
            break;
        default:
            it.sub_08118f0("broadcast-event only supports up to 4 arguments currently -- dropping the rest.");
            // fall through
        case 4:
            sub_0777390(&g_1642b90, msg, Unk_EventGetParam(&ev, 0), Unk_EventGetParam(&ev, 1),
                        Unk_EventGetParam(&ev, 2), Unk_EventGetParam(&ev, 3));
            break;
        }
        sub_0a72680(&ev);
    }
    return Unk_SV(0);
}

// $script::event-query-boolean (message, receiver, args...): same body as send-event.
// @func 0x00a712b0
Unk_ScriptValue sub_0a712b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 msg = it.NextStringId(g_1520710, g_1520714);
    StringId32 receiver = it.NextStringId(g_1520710, g_1520714);
    U64 r = 0;
    if (msg && receiver)
        r = sub_0a70e10(msg, receiver, &it);
    return Unk_SV(r);
}

// $script::event-query-symbol: same body as send-event.
// @func 0x00a71350
Unk_ScriptValue sub_0a71350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 msg = it.NextStringId(g_1520710, g_1520714);
    StringId32 receiver = it.NextStringId(g_1520710, g_1520714);
    U64 r = 0;
    if (msg && receiver)
        r = sub_0a70e10(msg, receiver, &it);
    return Unk_SV(r);
}

// @func 0x00a713f0
// Empty function between the natives (no callers).  Role UNRESOLVED.
void sub_0a713f0(void)
{
}

// $script::print-event: dereferences the sender (access hooks only); the
// printing is compiled out in this build.
// @func 0x00a71400
Unk_ScriptValue sub_0a71400(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_Event* ev = it.sub_0813170(g_1520710);
    if (ev)
        Unk_EventSender(ev);
    return Unk_SV(0);
}

// $script::event-level? (level): is parameter 0 of the event this level id?
// Calls event-arg-symbol directly with argv = { 0 }.
// @func 0x00a714c0
Unk_ScriptValue sub_0a714c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 level = it.NextStringId(g_1520710, g_1520714);
    U64 r = 0;
    if (level) {
        Unk_ScriptValue arg0;
        arg0.m_u64 = 0;
        r = sub_0a6f730(1, &arg0, self).m_u32 == level;
    }
    return Unk_SV(r);
}

// $script::event-my-level?: like event-level? with the level of the current
// state-script instance (record +0x74).
// @func 0x00a71550
Unk_ScriptValue sub_0a71550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    U64 r = 0;
    void* inst = it.sub_0813110(g_1520710);
    if (inst) {
        U8* level = (U8*)sub_0763700(inst);
        StringId32 id = level ? *(StringId32*)(level + 0x74) : 0;
        if (id) {
            Unk_ScriptValue arg0;
            arg0.m_u64 = 0;
            r = sub_0a6f730(1, &arg0, self).m_u32 == id;
        } else {
            it.sub_08118f0("event-my-level?: Unable to determine 'my' level - returning #f\n");
        }
    }
    return Unk_SV(r);
}

// ===========================================================================
// Registration (static initialiser of the TU)
// ===========================================================================
extern Unk_ScriptNativeRecord g_1769530, g_1769548, g_1769560, g_1769578, g_1769590,
    g_17695a8, g_17695c0, g_17695d8, g_17695f0, g_1769608, g_1769620, g_1769638,
    g_1769650, g_1769668, g_1769680, g_1769698, g_17696b0, g_17696c8, g_17696e0,
    g_17696f8, g_1769710, g_1769728, g_1769740, g_1769758, g_1769770, g_1769788;

// INFERRED: registration macro shape (see src/unsorted/tu_1370.cpp).
#define RECON_REGISTER_NATIVE(rec, name, func)                     \
    do {                                                            \
        Unk_ScriptNativeFn fn_ = (func);                            \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true));  \
    } while (0)

// @func 0x00a71600
void sub_0a71600(void)
{
    RECON_REGISTER_NATIVE(g_1769530, "event-arg-count", sub_0a6f6d0);
    RECON_REGISTER_NATIVE(g_1769548, "event-arg-symbol", sub_0a6f730);
    RECON_REGISTER_NATIVE(g_1769560, "event-arg-float", sub_0a6f800);
    RECON_REGISTER_NATIVE(g_1769578, "event-arg-int32", sub_0a6f980);
    RECON_REGISTER_NATIVE(g_1769590, "event-arg-uint64", sub_0a6fae0);
    RECON_REGISTER_NATIVE(g_17695a8, "event-arg-boolean", sub_0a6fbe0);
    RECON_REGISTER_NATIVE(g_17695c0, "event-arg-bound-frame", sub_0a6fc00);
    RECON_REGISTER_NATIVE(g_17695d8, "event-arg-vector", sub_0a6fd10);
    RECON_REGISTER_NATIVE(g_17695f0, "event-arg-point", sub_0a6fe00);
    RECON_REGISTER_NATIVE(g_1769608, "event-arg-string", sub_0a6fef0);
    RECON_REGISTER_NATIVE(g_1769620, "event-return-symbol", sub_0a6ffe0);
    RECON_REGISTER_NATIVE(g_1769638, "event-return-float", sub_0a70100);
    RECON_REGISTER_NATIVE(g_1769650, "event-return-int32", sub_0a70220);
    RECON_REGISTER_NATIVE(g_1769668, "event-return-uint32", sub_0a70330);
    RECON_REGISTER_NATIVE(g_1769680, "event-return-boolean", sub_0a70440);
    RECON_REGISTER_NATIVE(g_1769698, "event-sender?", sub_0a70550);
    RECON_REGISTER_NATIVE(g_17696b0, "event-sender-is-type?", sub_0a70650);
    RECON_REGISTER_NATIVE(g_17696c8, "event-sender", sub_0a70740);
    RECON_REGISTER_NATIVE(g_17696e0, "send-simple-event", sub_0a70860);
    RECON_REGISTER_NATIVE(g_17696f8, "send-event", sub_0a70f20);
    RECON_REGISTER_NATIVE(g_1769710, "broadcast-event", sub_0a70fc0);
    RECON_REGISTER_NATIVE(g_1769728, "event-query-boolean", sub_0a712b0);
    RECON_REGISTER_NATIVE(g_1769740, "event-query-symbol", sub_0a71350);
    RECON_REGISTER_NATIVE(g_1769758, "print-event", sub_0a71400);
    RECON_REGISTER_NATIVE(g_1769770, "event-level?", sub_0a714c0);
    RECON_REGISTER_NATIVE(g_1769788, "event-my-level?", sub_0a71550);
}
