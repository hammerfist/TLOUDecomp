// process-char-cloth.cpp
//
// TU 819, 18 functions, 0x007eb550 .. 0x007ed331.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/process-char-cloth.cpp
//
// What it is: ProcessCharCloth (an NdMultiAttachable carrying a cloth simulation) and the
// script natives cloth-set-world-scale / cloth-set-wind-scale.
//
// Reconstructed here: constructor, destructors, factory, accessors, the cloth-event
// predicate, both natives and the static initialiser.  Not reconstructed (status named):
// Init 0x7eb6a0, vf_668 0x7eb9e0, vf_350 0x7ebd50, vf_348 0x7ec150, event handler 0x7ec440.
//
// Names with image evidence: ProcessCharCloth (type record), cloth-set-world-scale,
// cloth-set-wind-scale (native registrations).  Class declaration:
// src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// UNRESOLVED: unk/gamelib-script.h cannot be included next to unk/game-object.h (both
// declare sub_07cd6c0 with different return types), so the parts of ScriptArgIterator
// used here are repeated from it (same layout, same members).
class ScriptArgIterator
{
public:
    U32              m_argc;
    U32              pad_04;
    Unk_ScriptValue* m_argv;
    U32              m_index;
    U32              m_expected;
    const void*      m_self;
    const char*      m_name;
    U64              pad_28;

    ScriptArgIterator(int argc, Unk_ScriptValue* argv, const void* self, int expected);   // 0x8118a0
    ~ScriptArgIterator();                                                                  // 0x811930
    float    NextFloat(float def, int advance);            // 0x811a70
    U32      sub_0811a90(U32 def, int advance);
    Process* sub_0812890(int required, int advance);       // game object by id
};
extern int g_1520710;   // 1: "required"
extern int g_1520714;   // 1: "advance"
#ifndef RECON_REGISTER_NATIVE
#define RECON_REGISTER_NATIVE(rec, name, func)                         do {                                                                   Unk_ScriptNativeFn fn_ = (func);                                   sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true));     } while (0)
#endif

// ---- callees outside this TU (roles INFERRED) ----
void sub_0a360b0(void* pRegistry, I32 id);                 // release an id
extern U8 g_172e520[];                                      // id registry
void sub_0bca420(uint32_t nameId, uint8_t* addr, const uint8_t* value, uint32_t priority,
                 const int32_t* duration, float blend);     // settings.cpp: timed setting (1 byte)
void sub_0bca690(uint32_t nameId, float* addr, const float* value, uint32_t priority,
                 const int32_t* duration, float blend);     // settings.cpp: timed setting (float) [I]
void sub_0a71ca0(void* pOut, I32 a2, I32 a3, StringId32 msg, Unk_ProcessHandleRec* rec, U32 pid,
                 const Unk_BoxedValue* p0, const Unk_BoxedValue* p1, const Unk_BoxedValue* p2,
                 const Unk_BoxedValue* p3);                 // send an event
extern U8 g_15f7683;                                        // setting byte (name 0x4e0696e9)
extern U8 g_16e18f0[];                                      // settings block; +0x6c wind scale (name 0x258ef637)

Unk_TypeRecord         g_16464a8;
Unk_ScriptNativeRecord g_1646538;   // "cloth-set-world-scale"
Unk_ScriptNativeRecord g_1646550;   // "cloth-set-wind-scale"

// @func 0x007eb550
// UNRESOLVED: +0x6a8..+0x6c0 belong to NdMultiAttachable (TU 823), whose constructor is
// inlined here; written through raw offsets until that class declares its fields.
ProcessCharCloth::ProcessCharCloth()
{
    *(U64*)((U8*)this + 0x6a8) = 0;
    *(U32*)((U8*)this + 0x6b0) = 0;
    *(U64*)((U8*)this + 0x6b8) = 0;
    field_6c0 = 0;
    field_6d0[0] = 0;
    field_6d0[1] = 0;
    field_6e0 = 0;
    __builtin_memset(&field_6e4, 0, 13);
    field_6f4 = 1.0f;
    for (int i = 0; i < 4; i++)
        field_6f8[i] = 0;
    field_718 = 0;
    field_720 = -1;
    field_724 = -1;
}

// @func 0x007eb600
// @func 0x007eb650 sym=_ZN16ProcessCharClothD0Ev
ProcessCharCloth::~ProcessCharCloth()
{
    if (field_720 != -1) {
        sub_0a360b0(g_172e520, field_720);
        field_720 = -1;
    }
}

// 0x7eb6a0 vf_60 (Init), 0x7eb9e0 vf_668, 0x7ebd50 vf_350, 0x7ec150 vf_348 and 0x7ec440
// vf_78 are not reconstructed (status named).

// @func 0x007ec430
U32 ProcessCharCloth::vf_4c8()
{
    return field_724;
}

// @func 0x007ece40 sym=_ZL24ProcessCharCloth_FactoryPvS_
// Name: DB 'ProcessCharCloth::$TypeFactory' [string-evidence: type record].
static void* ProcessCharCloth_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessCharCloth));
    return new (b) ProcessCharCloth();
}

// @func 0x007ecf10
// INFERRED: is the event one of the cloth messages?  (NdDrawableObject forwards these
// to its props.)
bool sub_07ecf10(const Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x6262ca4e: case 0x6f7bf7a7: case 0x7b3a70c1: case 0xcc394467: case 0xe0f8ddab:
    case 0x06ab7515: case 0x1e8ed5be: case 0xf2fc6dce: case 0xf6e1067e: case 0x3a7f24da:
    case 0x42b90e92: case 0xeab205f0: case 0xf12948c3: case 0x267b0136: case 0x341f9da3:
    case 0x04a510f4: case 0x05c54076:
        return true;
    default:
        return false;
    }
}

// @func 0x007ed000
// INFERRED: empty function (no references found).
void sub_07ed000()
{
}

// @func 0x007ed010
// Native cloth-set-world-scale (object, scale [, a3]): sends event 0x4a510f4 (scale,
// a3) to the object; for user name 0xa5a63e9b also sets setting 0x4e0696e9 for 30 frames.
static Unk_ScriptValue ClothSetWorldScale(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* p = it.sub_0812890(g_1520710, g_1520714);
    const float scale = it.NextFloat(-1.0f, g_1520714);
    const U32 a3 = it.sub_0811a90(0, g_1520714);
    if (p && scale >= 0.0f) {
        if (p->field_30 == 0xa5a63e9b) {
            U8 one = 1;
            I32 frames = 30;
            g_15f7683 = 1;
            sub_0bca420(0x4e0696e9, &g_15f7683, &one, 100, &frames, 1.0f);
        }
        Unk_BoxedValue v0, v1, v2, v3;
        *(float*)&v0.m_value = scale;
        v0.m_type = 6;
        v1.m_value = a3;
        v1.m_type = 3;
        v2.m_value = 0;
        v2.m_type = 0;
        v3.m_value = 0;
        v3.m_type = 0;
        U8 result[0x10];
        sub_0a71ca0(result, 0, 0, 0x4a510f4, p->m_pHandle, p->field_8c, &v0, &v1, &v2, &v3);
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x007ed190
// Native cloth-set-wind-scale (scale): global wind scale (setting 0x258ef637, 30 frames).
static Unk_ScriptValue ClothSetWindScale(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float scale = it.NextFloat(-1.0f, g_1520714);
    if (scale >= 0.0f) {
        I32 frames = 30;
        float* p = (float*)(g_16e18f0 + 0x6c);
        *p = scale;
        sub_0bca690(0x258ef637, p, &scale, 100, &frames, 1.0f);
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x007ed230
U32 ProcessCharCloth::vf_4d0()
{
    return field_720;
}

// @func 0x007ed240
void ProcessCharCloth::vf_4d8(U64 a1)
{
    field_720 = (I32)a1;
}

// @func 0x007ed250
U32 ProcessCharCloth::vf_508()
{
    return 1;
}

// @func 0x007ed260 sym=_GLOBAL__sub_I_process_char_cloth.cpp
// Static initialiser: type "ProcessCharCloth" (parent NdMultiAttachable, 0x40000) and the
// two natives.
static void RegisterTypes()
{
    static const char kName[] = "ProcessCharCloth";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16464a8, (void*)kName, id, ProcessCharCloth_Factory, 0x40000,
                StringToStringId("NdMultiAttachable", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16464a8, g_1520448);
    RECON_REGISTER_NATIVE(g_1646538, "cloth-set-world-scale", ClothSetWorldScale);
    RECON_REGISTER_NATIVE(g_1646550, "cloth-set-wind-scale", ClothSetWindScale);
}
static struct Unk_Init819 { Unk_Init819() { RegisterTypes(); } } s_init819;
