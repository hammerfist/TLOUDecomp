// Shared provisional declarations for gamelib/script (TUs 841-844, 991).
// NOT an original header.  Owner: recon-gscript.
//
//   841 shared/src/gamelib/script/nd-script-arg-iterator.cpp   ScriptArgIterator
//   842 (no path)                                              seven `return 0` stubs
//   843 shared/src/gamelib/script/script-manager-menu.cpp      debug menu of loaded modules
//   844 shared/src/gamelib/script/nd-script-funcs.cpp          ~420 $script:: natives
//   991 shared/src/gamelib/script/nd-phys-script-funcs.cpp     physics natives
//
// Evidence tags: [V] read/written exactly as described by the machine code,
// [I] role/type inferred from behaviour, [N] name from image text.
//
// Natives: `Unk_ScriptValue fn(int argc, Unk_ScriptValue* argv, const void* self)`
// (unk/script.h).  Every native's name comes from its registration record
// (StringToStringId("name", true) + sub_0bc3b70 in the TU's static initialiser);
// the C++ identifiers stay sub_XXXXXXX because the original ones are unknown.
#ifndef UNK_GAMELIB_SCRIPT_H
#define UNK_GAMELIB_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"     // U8..U64, StringId32, Process, Unk_Event, g_1769bb0
#include "unk/script.h"      // Unk_ScriptValue, StringToStringId, LookupNativeKey
#include "unk/simd-vec.h"    // Unk_Vec4
#include "unk/startup.h"     // g_1524a70 (field_48: level manager)
#include "unk/bound-frame.h" // Locator, BoundFrame
#include "unk/level.h"       // EntitySpawner, Level, Unk_LevelMgr (recon-level)
#include "unk/state-script.h"// SsContext, SsInstance (recon-ss)

// ---------------------------------------------------------------------------
// "required" / "advance" arguments.  The natives pass these .data / .bss ints
// to every iterator accessor instead of literal constants (the compiler could
// not fold them, so they are ordinary non-const globals).  Initial values [V]:
//   g_1520710 = 1 (required), g_1520714 = 1 (advance), g_1647b94 = 0 (bss).
// g_1647b94 replaces "required" for the first argument of a native called from
// a state-script track that has arguments (ScriptArgIterator::sub_0811940).
// ---------------------------------------------------------------------------
extern int g_1520710;   // 1: "required"  [V]
extern int g_1520714;   // 1: "advance"   [V]
extern int g_1647b94;   // 0: "optional"  [V][I]

// Value helpers used by every native (INFERRED; the union is 8 bytes).
static inline Unk_ScriptValue Unk_SV(U64 v)
{
    Unk_ScriptValue r;
    r.m_u64 = v;
    return r;
}
static inline Unk_ScriptValue Unk_SVPtr(const void* p)
{
    Unk_ScriptValue r;
    r.m_ptr = (void*)p;
    return r;
}
// Float results are returned as `vmovd eax, xmm0` (upper half zero).  [V]
static inline Unk_ScriptValue Unk_SVFloat(float f)
{
    Unk_ScriptValue r;
    r.m_u64 = 0;
    r.m_float = f;
    return r;
}

// Native registration (same expansion as tu_1370.cpp): the function pointer
// goes to a stack slot, the name is hashed, then the record constructor runs.
// One per native, in source order, inside the TU's static initialiser.
#ifndef RECON_REGISTER_NATIVE
#define RECON_REGISTER_NATIVE(rec, name, func)                     \
    do {                                                           \
        Unk_ScriptNativeFn fn_ = (func);                           \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true)); \
    } while (0)
#endif

// ---------------------------------------------------------------------------
// Small value types returned by the iterator.
// ---------------------------------------------------------------------------
// RGBA colour, 16 bytes, returned through a hidden pointer (non-trivial copy,
// like Unk_Vec4).  Original type name UNRESOLVED.                          [V][I]
struct Unk_Color
{
    float r, g, b, a;
    Unk_Color() {}
    Unk_Color(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
    Unk_Color(const Unk_Color& o) : r(o.r), g(o.g), b(o.b), a(o.a) {}
    Unk_Color& operator=(const Unk_Color& o) { r = o.r; g = o.g; b = o.b; a = o.a; return *this; }
};
// Three floats, trivially copyable: returned in xmm0 (x, y) and xmm1 (z).  [V]
struct Unk_Vec3f
{
    float x, y, z;
};

// ---------------------------------------------------------------------------
// ScriptArgIterator (nd-script-arg-iterator.cpp, TU 841).
// Class name INFERRED from the file name (lead); member name m_argc [N] from
// the assert 'customColorIdx <= m_argc' in GetDebugColor [N].  0x30 bytes: the
// natives reserve 0x30 on the stack although only +0x00..+0x27 are accessed.
//
// Accessor shape (all of them): if m_index < m_argc, read argv[m_index] and,
// when `advance` is non-zero, ++m_index; otherwise return the default.  The
// "required" variants report an error when the value is missing/invalid.  The
// error printf is sub_08118f0, an EMPTY variadic member in this build: inside
// TU 841 it is inlined away, leaving only the native-name lookup
// (sub_0811900: LookupNativeKey(m_self), then m_name = "").  Other TUs still
// call it with their format strings.
// ---------------------------------------------------------------------------
// Objects found by id through the level manager (sub_07a0730) are entity
// spawners (unk/level.h; EntitySpawner::m_nameId at +0x28).

class ScriptArgIterator
{
public:
    U32              m_argc;      // +0x00 [V][N 'm_argc']
    U32              pad_04;
    Unk_ScriptValue* m_argv;      // +0x08 [V]
    U32              m_index;     // +0x10 [V] next argument
    U32              m_expected;  // +0x14 [V] ctor arg 4: minimum argument count [I]
    const void*      m_self;      // +0x18 [V] the native (LookupNativeKey key)
    const char*      m_name;      // +0x20 [V] native name, "" once looked up (name lookup compiled out) [I]
    U64              pad_28;      // +0x28 never accessed; the natives reserve 0x30 bytes for the object [I]

    ScriptArgIterator(int argc, Unk_ScriptValue* argv, const void* self, int expected);   // 0x8118a0
    ~ScriptArgIterator();                                                                  // 0x811930 (empty)

    void        sub_08118f0(const char* fmt, ...);          // error printf (empty body)
    const char* sub_0811900();                              // native name for messages
    int         sub_0811940(int required);                  // "required" for this argument (see g_1647b94)
    bool        sub_0811990(const void* p);                 // p != NULL, error otherwise

    // Plain reads with a default.
    bool        sub_08119d0(bool def, int advance);         // value (low dword) != 0
    I32         sub_08119f0(I32 def, int advance);
    U32         sub_0811a10(U32 def, int advance);
    I64         sub_0811a30(I64 def, int advance);
    U64         sub_0811a50(U64 def, int advance);
    float       NextFloat(float def, int advance);          // 0x811a70 [DB name, inferred]
    U32         sub_0811a90(U32 def, int advance);
    const void* sub_0811b70(const void* def, int advance);  // 64-bit value [I type]

    // Reads that report an error when required.
    StringId32  NextStringId(int required, int advance);    // 0x811ab0 [DB name, inferred]; error when 0
    I32         sub_0811b10(int required, int advance);     // value < 6, else -1 (6-value enum) [I]
    void*       sub_0811b90(int required, int advance);     // non-NULL pointer
    StringId32  sub_0811bf0(int required, int advance);     // string id; 0xffb75566 = name id of the current state-script instance
    U32         sub_0811d50(StringId32 id);                 // resolve an id to a user id (level object / process) [I]
    StringId32  sub_0811e00(int required, int advance);     // NextStringId + sub_0811d50
    I32         sub_0811f60(int required, int advance);     // sub_08dbb60(sid); 0x18 = invalid
    I32         sub_0812000(I32 def, int advance);          // debug-colour enum (0..9 except 4) or def
    I32         sub_0812040(int required, int advance);     // same, 10 when invalid
    Unk_Color   GetDebugColor(const Unk_Color& def, int advance, int customColorOffset);           // 0x8120b0 [N]
    bool        GetDebugColor(Unk_Color* pOut, int required, int advance, int customColorOffset);  // 0x8121f0 [N]
    Unk_Vec4    sub_0812360(const Unk_Vec4& def, int advance);   // *(Unk_Vec4*)argv[i] or def
    Unk_Vec3f   sub_08123a0(int advance);                         // *(Unk_Vec3f*)argv[i]; undefined when missing
    const void* sub_08123d0(const void* def, int advance);        // pointer or def (four identical bodies,
    const void* sub_0812400(const void* def, int advance);        //   distinct pointee types in the original [I])
    const void* sub_0812430(const void* def, int advance);
    const void* sub_0812460(const void* def, int advance);
    EntitySpawner* sub_0812490(int required, int advance);  // level object by id (cached)
    void*       sub_0812560(int required, int advance);              // non-NULL pointer (same body as sub_0811b90)
    Process*    sub_08125c0(StringId32 defId, int required, int advance); // process by user id (0 -> defId)
    Process*    sub_0812670(int required, int advance);              // process by user id
    void*       sub_0812720(int required, int advance);              // process by id, sub_07cd6c0 cast
    Process*    sub_08127e0(StringId32 defId, int required, int advance); // game object by id (sub_07eaa10)
    Process*    sub_0812890(int required, int advance);              // game object by id (sub_07eaa10)
    void*       sub_0812940(int required, int advance);              // sub_07c99c0 or process + sub_07be670
    Process*    sub_0812a20(const void* pClass, int required, int advance);  // game object of a class (type-bit test)
    Process*    sub_0812af0(StringId32 typeId, int required, int advance);   // game object of a type (sub_0bebb00)
    void*       sub_0812bb0(int required, int advance);              // level-manager lookup (sub_079f680 / sub_079f6c0)
    void*       sub_0812c40(int required, int advance);              // level object -> property 0x7dbc3381 -> handle target
    void*       sub_0812d60(U32 arg, int required, int advance);     // sub_07824a0(&g_1643670, id, arg)
    I32         sub_0812dd0(Locator* pOut, Process* pObj, StringId32 jointId, int required); // joint index + locator
    bool        sub_0812ee0(void* pOut, Process* pObj, StringId32 id, int required);         // {u8, i32} lookup
    bool        sub_0812fa0(void* pOut, Process* pObj, StringId32 id, U32 arg, int required, float f); // sub_09dc710
    SsInstance* sub_0813070(int required, int advance);              // state-script instance by id ("self" = current)
    SsInstance* sub_0813110(int required);                           // current state-script instance
    Unk_Event*  sub_0813170(int required);                           // current event (GetEvent)

    // Inlined native-name lookup (the body of sub_0811900).
    const char* Unk_Name()
    {
        if (!m_name) {
            LookupNativeKey((Unk_ScriptNativeFn)m_self);
            m_name = "";
        }
        return m_name;
    }
};

// Entity-spawner cache of TU 841: 32 slots, ring index g_1647ca0.          [V]
void                   sub_0811ca0(const void* pObj);   // clear every slot holding pObj
EntitySpawner* sub_0811cd0(StringId32 id);      // cached lookup (no caller in the image)
// The cache arrays g_1647ba0 / g_1647ca0 are static in nd-script-arg-iterator.cpp (every image
// reference is from TU 841).

// ---------------------------------------------------------------------------
// Callees outside gamelib/script (declared provisionally; owners noted).
// ---------------------------------------------------------------------------
// gamelib/state-script (TU 756 ss-context.cpp, TU 757 ss-instance.cpp; recon-ss).
// sub_0761c10 / sub_07624b0 / sub_0764c10 come from unk/state-script.h and
// unk/level.h; the rest is declared here with the same parameter types.
bool       sub_0761d60();                               // a state-script context is active [I]
void*      sub_0762610(SsContext* pCtx, int depth);     // current track (+0x24 argument count [I])
Unk_Event* GetEvent(SsContext* pCtx, int depth);        // 0x7626c0 [DB name]

// gamelib/level (TU 776 level-mgr.cpp; recon-level): sub_07a0730 (spawner by id)
// and sub_079f680 (level by name id) are declared in unk/level.h.
void*      sub_079f6c0(const Unk_LevelMgr* pLevelMgr, StringId32 id);   // second lookup after sub_079f680 [I]

// gamelib/gameplay and others (roles [I]).
Process*   sub_07eaa10(StringId32 id);                        // nd-game-object.cpp: game object by user id
class NdLocatableObject;   // unk/game-object.h (Phase 3d)
NdLocatableObject* sub_07cd6c0(Process* p);                 // checked downcast (to NdLocatableObject, TU 809)
void*      sub_07c99c0(void* p, StringId32 id);               // lookup in *g_1645d10
void*      sub_07be670(Process* p);                           // checked downcast
extern void* g_1645d10;
I32        sub_08dbb60(StringId32 id);                        // enum from string id (0x18 = none)
bool       sub_0bebb00(const void* pRecord, U32 typeId);      // type-record is-a test (TU 1385)
void       sub_0898520(void* pHandle, const void* p);         // handle constructor [I]
void*      sub_0898540(void* pHandle);                        // handle target [I]
// CatmullRomManager (catmull-rom-manager.cpp, TU 768): the lock object and the locked find-by-name.
// Same declarations as unk/spline.h (repeated here because spline-tracker.cpp keeps file-local
// spline types that conflict with that header).
struct Unk_CatmullRom;
struct Unk_CatmullRomLock;
extern Unk_CatmullRomLock g_1643670;
Unk_CatmullRom* sub_07824a0(void* pLock, StringId32 nameId, U32 mode);
void*      sub_07dea90(Process* pObj);                        // anim/skeleton data of the object [I]
I32        sub_07e00e0(Process* pObj, StringId32 jointId);    // joint index, < 0 when absent
const Locator* sub_09f6a80(void* pJoints, I32 index) __asm__("_Z11sub_09f6a80PK17Unk_AnimDataSub28j");         // joint locator
void*      sub_07e05f0(Process* pObj);
bool       sub_0a053b0(void* p, void* pOut, StringId32 id);
class NdGameObject;
void*      sub_07dcc00(NdGameObject* pObj);
// Script object handles expose only Process. TU 818 takes an NdGameObject.
inline void* sub_07dcc00(Process* pObj) {
    return sub_07dcc00(reinterpret_cast<NdGameObject*>(pObj));
}
bool       sub_09dc710(void* p, StringId32 id, U32 arg, void* pOut, U64 a5, U64 a6, U64 a7, float f);
// Appended by o55-glp-1 (TU 1113, path-less, not reconstructed): called with sub_07dea90(obj) +
// 0x28 and the object's world locator [V 0x7ef6b3].  Same prototype as nd-attachable-object.cpp's
// local declaration.  Role UNRESOLVED.
void       sub_09f75e0(void* p, const Locator* pLoc);

#endif // UNK_GAMELIB_SCRIPT_H
