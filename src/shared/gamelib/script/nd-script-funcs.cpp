// nd-script-funcs.cpp
//
// TU 844, 438 functions, 0x00813560 .. 0x00830293.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-funcs.cpp
//
// The general-purpose $script:: natives of gamelib: maths, camera, joypad,
// spawners and levels, joints and locators, push objects, particles, water,
// tasks, strings and DC data access.  426 natives (424 functions) are
// registered by the static initialiser at the end of the file.
//
// Conventions (see unk/gamelib-script.h):
//  * Native names come from the registration records (StringToStringId(name) +
//    sub_0bc3b70); the C++ identifiers stay sub_XXXXXXX except where an
//    __FUNCTION__ string names the function (DcGroundPrintsType, DcFacingPointP,
//    DcLookupSymbol, GetDcEnumName, ...).
//  * Arguments go through ScriptArgIterator with the "required" / "advance"
//    ints g_1520710 / g_1520714 (g_1647b94 / g_1647b98: zero values).
//  * Error messages go to it.sub_08118f0 (an empty printf in this build); their
//    format strings are those of the image.  "%s" native-name arguments are
//    it.sub_0811900().
//  * Fields of engine objects outside gamelib/script are read through raw
//    offsets where no shared type exists yet; each such access is commented.
//  * Q14: some natives build their result in a named Unk_ScriptValue `sv`
//    ("sv.m_u64 = 0; sv.m_float = x;" or "sv = Unk_SV(false); if (..) sv = ..")
//    instead of returning Unk_SVFloat(x) / Unk_SV(cond) directly.  Same value;
//    the named result is built in the return slot, so the conversion follows
//    the ~ScriptArgIterator call as in the original.
// Reconstructed in five address ranges (parts) and merged; the declarations
// below are grouped by the part that first needed them.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "unk/corelib-memory.h" // sub_0c811e0 operator new[] (size, context)
#include "unk/msg.h"            // sub_0c84610 MsgSetThreadChannel, sub_0c84640 PrintToActiveMsgOutput
#include "unk/ndlib-io.h"       // Unk_Joypad and the joypad.cpp / joypad-ps4.cpp functions
#include "unk/text.h"           // StringIdSelection
#include "unk/gamelib-script.h"
#include "unk/anim-layer.h"     // FindPointIndexById (attach-system.cpp)
#include "unk/nav.h"            // nav-mesh manager (g_1520860), Unk_FindNavMeshParams
#include "unk/feature.h"        // sub_06ed3b0 (feature-db-ref.cpp)
#include "unk/gamelib-tasks.h"  // task graph / task subnode functions (TUs 848/849)

// ---------------------------------------------------------------------------
// Declarations first needed by part 1 of the natives.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Settings-override system (TU 1377): a field is registered with its default
// (sub_0bcb980 bool / sub_0bcbaa0 float) and then overridden for this frame by
// an owner id with a priority (sub_0bca420 bool / sub_0bca690 float).  Roles [I].
// Argument order [V]: (owner sid, field, &value, priority, &arg5, blend f).
// ---------------------------------------------------------------------------
void sub_0bcb980(bool* pField, const bool* pDefault) __asm__("_Z11sub_0bcb980PhPKh");
void sub_0bcbaa0(float* pField, const float* pDefault);
void sub_0bca420(StringId32 owner, bool* pField, const bool* pValue, int priority, const int* pArg, float f) __asm__("_Z11sub_0bca420jPhPKhjPKif");
void sub_0bca690(StringId32 owner, float* pField, const float* pValue, U32 priority, const int* pArg, float f);

extern U8 g_1525030[];   // camera settings block (.data) [I]: +0x05 bool, +0x10 float fov, +0x20 bool, +0x3c float
extern U8 g_181a770[];   // render/screenshot settings (bss) [I]: +0x20 float near clip, +0xdd/+0xe5 bytes, +0x100 mode
extern U8 g_1524a48[];   // .data flags: +1 log joypad-disable, +2 joypad commands suppressed [I]
extern U8 g_172db10[];   // camera locator (bss), a Locator [I]
extern U8 g_1a7b960[];   // screenshot request object (bss) [I]

// The game interface object *g_1524a70.field_00 (raw view: settings at +0x2ea3..).
static inline U8* Unk_GameIfaceRaw()
{
    return (U8*)g_1524a70.field_00;
}
// Raw access to g_1524a70 beyond the fields startup.h names.
static inline U8* Unk_G1524a70Raw()
{
    return (U8*)&g_1524a70;
}

// Joypad i: g_1524a70.field_18 + 0x830 + i * 0x310 (ndlib/io joypad.cpp object). [V]
struct Unk_JoypadSlot
{
    Unk_Joypad m_joypad;
    U8         field_308[8];    // the array stride is 0x310 [V]
};
struct Unk_JoypadBlock
{
    U8             field_00[0x830];
    Unk_JoypadSlot m_slots[1];  // +0x830 [V], element count not known here
};
static inline Unk_Joypad* Unk_JoypadAt(I64 i)
{
    return &((Unk_JoypadBlock*)g_1524a70.field_18)->m_slots[i].m_joypad;
}

// Pad output object (rumble / light bar / button prompts [I]) at g_1524a70+0x60+i*8.
class Unk_PadOutput
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30();
    virtual void vf_38(U32 id, float f);                                         // +0x38 [V]
    virtual void vf_40();
    virtual void vf_48(U32 id, const void* p);                                   // +0x48 [V]
    virtual void vf_50(int slot, StringId32 cmd, const void* pCmd, const void* p); // +0x50 [V]
};
static inline Unk_PadOutput* Unk_PadOutputAt(I64 i)
{
    return ((Unk_PadOutput**)(Unk_G1524a70Raw() + 0x60))[i];
}

// ---- camera (TU 741) ----
void* GetPtr(int i);                          // 0x747420 [DB name] camera manager of player i [I]
void* sub_0748060(int i);                     // camera control object [I]
bool  sub_0748160(int i, const Unk_Vec4* pPos, float radius);
void  sub_0749a90(void* p);
void  sub_0749f00(void* p);
void  sub_074a6b0(void* p);
void  sub_074a6c0(void* p);
bool  sub_074a4f0(void* p);                   // camera animated [I]

// ---- render / view (TU 1240) ----
void* sub_0aa82a0(int i);                     // view of player i [I]
bool  sub_0aaa8a0(void* pView, const void* pBounds);
bool  sub_0aad820(void* pView, float* pX, float* pY, const void* pFrame);
class NdGameObject;
Unk_Vec4 sub_07dcbe0(NdGameObject* pObj); // bounding volume of an object [I] (TU 818)

// ---- look-at (TU 974) ----
void  sub_0955dc0(void* pOut, const void* pFrame);
void  sub_0955e60(void* pOut, Process* pObj, U8 attachIndex);   // stores the index byte at +0x90 [V 0x955eab]
void  sub_0955ec0(void* pOut, const void* pDir);
void  sub_0956510(void* pLookAt);
void  sub_0956570(void* pLookAt, const void* pTarget, float f0, float f1);

// ---- misc ----
void  sub_096d7f0();                          // empty function (TU 992)
bool  sub_0be1350(int i);                     // render settings underwater [I]
void  sub_0ba29c0(void* p, const char* dir, const char* name)
    asm("_ZN13ScreenShotAct11sub_0ba29c0EPKcS1_");
void  sub_0cd17e0(const void* pQuat, float* pX, float* pY, float* pZ, int order);   // quaternion -> euler [I]
void* sub_0c81190(size_t size, const Unk_AllocContext* context);                  // operator new (size, context)
void* sub_0c81270(uint64_t size, const Unk_AllocContext* context, uint32_t align); // operator new (size, context, align)

// ---- joypad: unk/ndlib-io.h (recon-io) ----
void  sub_0768600(void* pInst, int a, int slot);            // ss-instance.cpp [I]

// Index of the pad-output slot for a pad (1 for pads 1 and 3).  [V]
int  sub_08147e0(int pad);
int  sub_08147f0(int a);

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

void sub_0814bb0(int argc, Unk_ScriptValue* argv, const void* self, int mode);

// Rotated axes of a unit quaternion (x, y, z, w), operation for operation as
// inlined in this TU; lane 3 is left over from the shuffles.  INFERRED helpers.
//   X axis: (1 - 2(y^2 + z^2), 2(xy + wz), 2(xz - wy))
//   Y axis: (2(xy - wz), 1 - 2(x^2 + z^2), 2(yz + wx))
//   Z axis: (2(xz + wy), 2(yz - wx), 1 - 2(x^2 + y^2))
static inline __m128 Unk_QuatAxisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 Unk_QuatAxisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(n, c), b);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
}
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// v rotated by conj(q) as the transform-*-world-to-local natives inline it: the
// same sequence as UnkQ_InvRotate with v.yzx taken before q.yzx.
// Q14: evaluation order only (UnkQ_InvRotate keeps other callers).
static inline __m128 Unk_InvRotateVQ(__m128 q, __m128 v)
{
    __m128 vp = _mm_permute_ps(v, 9);
    __m128 qp = _mm_permute_ps(q, 9);
    __m128 t = _mm_sub_ps(_mm_mul_ps(v, qp), _mm_mul_ps(q, vp));
    __m128 u = _mm_permute_ps(t, 9);
    __m128 c = _mm_mul_ps(q, t);
    __m128 wu = _mm_mul_ps(UnkV_Splat3(q), u);
    __m128 f = _mm_sub_ps(_mm_permute_ps(c, 9), _mm_mul_ps(q, _mm_permute_ps(u, 9)));
    __m128 g = _mm_add_ps(wu, _mm_permute_ps(f, 9));
    return _mm_add_ps(v, _mm_add_ps(g, g));
}

// Virtual call through slot `off` of a polymorphic object whose class this file
// does not declare (or declares only up to an earlier slot).  INFERRED helper.
template <typename R, typename... A>
static inline R Unk_VCall(const void* pObj, U32 off, A... args)
{
    typedef R (*Fn)(const void*, A...);
    return (*(Fn*)(*(const U8* const*)pObj + off))(pObj, args...);
}
// Player object: Unk_GameIface slot +0x60 with 0 (NULL until the player is
// spawned: "called when player not spawned!").  BoundFrame at +0xd0.  [V][I]
static inline U8* Unk_GamePlayer()
{
    return Unk_VCall<U8*>(g_1524a70.field_00, 0x60, 0);
}

Locator sub_074a020(int i);       // camera locator of player i (TU 741) [I]
extern U8  g_1648058;             // debug-draw flag for joypad-stick-pressed-towards? (bss) [I]
extern U8  g_1520750;             // pad rumble enabled (.data) [I]
extern U8  g_1647cb0[];           // bss; +0x80 is returned by get-joypad-orientation without a pad [V]
extern U8  g_1a7f080[];           // script module registry (bss): list head +0xe0, first node +0xe8 [V]
extern int g_1647b98;             // bss "advance" for the peeked spawner-name argument [V]

// Level-name remapper (bss pointer, may be NULL): slot +0x30 rewrites an id.  [V]
class Unk_1644c70
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28();
    virtual void vf_30(StringId32* pId, U64* pArg);   // +0x30 [V]
};
extern Unk_1644c70* g_1644c70;

// ---- level manager / spawners (unk/level.h: not includable next to
// gamelib-script.h, sub_0761c10 / sub_0764c10 are declared there with other return
// types).  Declarations copied from it; layouts used as raw offsets:
//   Level: +0x34 m_name, +0x74 m_nameId, +0x198 m_pSpawners, +0x1a0, +0x2c0
//   EntitySpawner: +0x20 m_name, +0x28 m_nameId, +0x30 m_hProcess, +0x38 m_processId,
//                  +0x40 m_processType, +0x50 m_flags, +0x58 m_pLevel
//   Unk_EntitySpawnerGroup: +0x08 m_ppSpawners, +0x10 m_count
//   Unk_LevelMgr: +0x48 m_numLevels, +0x50 m_ppLevels
class EntitySpawner;
struct Unk_DebugPrinter;
// Unk_AttachObj: typedef of NdGameObject in unk/level.h (Phase 3d)
bool     sub_07a0370(const Unk_LevelMgr* pMgr, StringId32 id);   // level present and loaded
bool     sub_07a03b0(const Unk_LevelMgr* pMgr, StringId32 id);   // level fully spawned [I]
bool     sub_079a090(void* pLevel);                               // level fully spawned [I]
Process* sub_0796530(EntitySpawner* p, void* pArg, const Locator* pLoc, I16 spawnArg,
                     U32 arg64, U32 arg68);
void     sub_07972d0(const EntitySpawner* p, Unk_DebugPrinter* pOut);
void     sub_0797720(EntitySpawner* p);
Unk_AttachObj* sub_07dbfd0(Process* p);
void     sub_07cdd90(Process* p, const Locator* pLoc);            // teleport [I] (TU 818)
extern U8 g_1645df0[];                                            // type record tested before sub_07cdd90

// ---- state scripts (unk/state-script.h, same reason) ----
class  SsInstance;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void   sub_0776450(Unk_SsManager* pMgr, int flags, const char* fmt, ...);
void   sub_0777980(Unk_SsManager* pMgr, void (*fn)(SsInstance*, void*), void* pData); // for each instance
void   sub_07643b0(SsInstance* p, const char* reason);
void*  sub_0762560(void* pCtx, int depth);                        // group instance (-1 = top)
void   sub_07703b0(void* pTrack, void* pGroup);                   // wait one frame
void   sub_095b7d0(SsInstance* p, void* pOut, bool a);             // instance description [I]
void   sub_0bbd5a0(Unk_ScriptValue* argv);                        // suspend the calling script [I]
void   sub_0bbd5b0(Unk_ScriptValue* argv);                        // stop the calling script [I]

// ---- objects ----
void*  sub_07e0050(Process* pObj);                                // mesh set of an object [I] (TU 818)
void*  sub_0acf660(void* pMeshes, StringId32 id);                 // mesh by id [I]
StringIdSelection* sub_0a73e90();                                 // object selection [I]
uint32_t sub_0bee150(uint32_t id);                                // art group -> skeleton id [I]
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid, StringId32 msg,
                            Unk_ProcessHandleRec* targetRec, U32 targetPid, const Unk_BoxedValue* p0,
                            const Unk_BoxedValue* p1, const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
static inline void Unk_BoxClear(Unk_BoxedValue* v)
{
    v->m_value = 0;
    v->m_type = 0;
}

// Text ring-buffer message output (corelib/util/msg-mem.cpp, vtable 0x14f5020;
// class Unk_MsgMemRing_14f5020 there).  C-style view: the constructor,
// destructor and the +0x20 write are called directly, +0x28 (printf) and +0x60
// (wrapped) through the vtable.  [V]
struct Unk_TextRing;
struct Unk_TextRing_vtbl
{
    void* slot_00[5];
    void (*vf_28)(Unk_TextRing* self, const char* fmt, ...);   // +0x28 printf
    void* slot_30[6];
    bool (*vf_60)(Unk_TextRing* self);                          // +0x60 wrapped
};
struct Unk_TextRing
{
    const Unk_TextRing_vtbl* vtbl;   // +0x00
    const char* m_name;              // +0x08
    U8*  m_buf;                      // +0x10
    U32  m_bufLen;                   // +0x18
    U32  m_start;                    // +0x1c
    U32  m_write;                    // +0x20
    U32  field_24;                   // +0x24
};
void sub_0c852e0(Unk_TextRing* self, const char* name, void* buf, U32 len);   // constructor
void sub_0c85320(Unk_TextRing* self);                                         // destructor
void sub_0c85360(Unk_TextRing* self, const char* str);                        // write
// Terminate the text in the ring's buffer (inlined everywhere).  [V]
static inline void Unk_TextRingTerminate(Unk_TextRing* r, char* buf)
{
    I32 len = r->vtbl->vf_60(r) ? (I32)r->m_bufLen : (I32)(r->m_write - r->m_start);
    buf[len] = 0;
}

Unk_JoypadVec2 sub_0815b80(int argc, Unk_ScriptValue* argv, const void* self);
static Unk_ScriptValue sub_08167c0(int argc, Unk_ScriptValue* argv, const void* self);
Unk_ScriptValue sub_0816900(int argc, Unk_ScriptValue* argv, const void* self, bool stopCaller);
static bool sub_0816a50(Process* p, void* pData);
static void sub_0817a60(SsInstance* p, void* pData);
U64  sub_0817b80(ScriptArgIterator* it, StringId32 id, const BoundFrame* pFrame, bool wait, bool clearKilled);

// ---------------------------------------------------------------------------
// Declarations first needed by part 2 of the natives.
// ---------------------------------------------------------------------------
// q * rsqrt(dot4(q, q)) (no zero guard).  INFERRED helper.
static inline __m128 Unk_QuatNormalize(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}
// Rotation of `half * 2` radians about an axis vector (lanes 0..2), normalised:
// (axis * sin(half), cos(half)).  INFERRED helper (inlined in 0x81b600 / 0x81b980).
static inline __m128 Unk_QuatFromAxisHalfAngle(__m128 axis, float half)
{
    __m128 xyz = _mm_mul_ps(axis, _mm_set1_ps(_FSin(half, 0)));
    __m128 q = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), xyz, 7);
    return Unk_QuatNormalize(q);
}

// Script-return allocation: operator new (size, context 0xb, align 0x10).  [V]
static inline void* Unk_ScriptAlloc(uint64_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    return sub_0c81270(size, &ctx, 0x10);
}
extern U8  g_16487e0;     // bss flag: build "<native> (<object>)" debug names [I]

// Send `msg` with four empty parameters and no sender, response ignored.  [V]
static inline void Unk_SendEmptyEvent(StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid)
{
    Unk_BoxedValue e0, e1, e2, e3, r;
    e0.m_type = 0; e1.m_type = 0; e2.m_type = 0; e3.m_type = 0;
    e0.m_value = 0; e1.m_value = 0; e2.m_value = 0; e3.m_value = 0;
    sub_0a71ca0(&r, NULL, 0, msg, targetRec, targetPid, &e0, &e1, &e2, &e3);
}
Locator         sub_0795d20(const EntitySpawner* p);
bool            sub_0796030(const EntitySpawner* p);
Unk_Binding     sub_07962e0(const EntitySpawner* p);
void            sub_0796c40(EntitySpawner* p, BoundFrame* pFrame);
BoundFrame      sub_0796fb0(const EntitySpawner* p);

// EntitySpawner fields used here (unk/level.h offsets).  [V]
static inline const char* Unk_SpawnerName(const EntitySpawner* p)          // +0x20 m_name
{
    return *(const char* const*)((const U8*)p + 0x20);
}
static inline EntitySpawner* Unk_SpawnerParent(const EntitySpawner* p)     // +0x60 m_pParent
{
    return *(EntitySpawner* const*)((const U8*)p + 0x60);
}
static inline Process* Unk_SpawnerProcess(const EntitySpawner* p)          // +0x30 m_hProcess, +0x38 m_processId
{
    return Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)((const U8*)p + 0x30));
}
// Name id of a level object / spawner / region (+0x28).  [V]
static inline StringId32 Unk_LevelObjectId(const void* p)
{
    return *(const StringId32*)((const U8*)p + 0x28);
}

// ---- regions (TU 776 level manager lookup; TU 834 region geometry) ----
struct Unk_07a0120;                                                    // region [I]
Unk_07a0120* sub_07a0120(Unk_LevelMgr* pLevelMgr, StringId32 id);     // region by name id [I]
static inline void* Unk_RegionParent(const Unk_07a0120* p)             // +0x18 parent level object [V]
{
    return *(void* const*)((const U8*)p + 0x18);
}
Unk_Vec4 sub_0807480(const Unk_07a0120* pRegion);                     // local centre, w = radius [I]
void     sub_0805990(const Unk_07a0120* pRegion, Locator* pOut);      // region locator [I]

// ---- nav edges / covers (TU 709 / 713) ----
struct Unk_06e3960                     // sphere query, 0x30 bytes [V stack]
{
    U64 field_00;                      // +0x00 [V] cleared
    U8  pad_08[0x20 - 0x08];
    U32 field_20;                      // +0x20 [V] cleared
    U32 field_24;                      // +0x24 [V] cleared
    U8  field_28;                      // +0x28 [V] cleared
    U8  pad_29[7];
};
void sub_06e3960(Unk_06e3960* pQuery, U32 maxResults);                            // [I] init
void sub_06e3d60(Unk_06e3960* pQuery, const Unk_Vec4& center, const Unk_Vec4& radius) __asm__("_Z11sub_06e3d60PvPK8Unk_Vec4S2_"); // [I] set sphere
struct Unk_06e4270                     // one hit, 0x30 bytes [V stride]
{
    U8*  m_pEdge;                      // +0x00 [V] edge: U32 +0x30 flag 0x200, U8 +0x3d flag 2
    U8   pad_08[0x20 - 0x08];
    U8*  m_pCover;                     // +0x20 [V] cover: U16 +0x24 flag 0x80
    U64  pad_28;
};
struct Unk_06e4270List { U32 m_count; U32 m_capacity; Unk_06e4270* m_pData; };   // [V]
struct Unk_06ed3b0List { U32 m_count; U32 m_capacity; void** m_pData; };         // [V]
void sub_06e4270(const Unk_07a0120* pRegion, Unk_06e4270List* pHits, Unk_06e3960* pQuery,
                 Unk_06ed3b0List* pOther, bool background) __asm__("_Z11sub_06e4270P10Unk_RegionP15Unk_FeatureListI18Unk_FeatureEdgeHitEP19Unk_FeatureBodyListPS1_IP13Unk_FeatureDbEb");   // edges in a region [I]
void sub_06e4580(const Unk_07a0120* pRegion, Unk_06e4270List* pHits, Unk_06e3960* pQuery,
                 Unk_06ed3b0List* pOther) __asm__("_Z11sub_06e4580P10Unk_RegionP15Unk_FeatureListI20Unk_FeatureEdgePointEP19Unk_FeatureBodyListPS1_IP13Unk_FeatureDbE");                    // covers in a region [I]

// Centre of a region in world space, w = local w (radius).  [V] inlined
static inline __m128 Unk_RegionCenterWs(const Unk_07a0120* pRegion)
{
    Unk_Vec4 a = sub_0807480(pRegion);
    Locator loc;
    sub_0805990(pRegion, &loc);
    __m128 c = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, a.m), loc.m_pos.m);
    return _mm_blend_ps(c, a.m, 8);
}
void        sub_0acfe00(void* pDraw, StringId32 meshId, I32 a); // show mesh [I]
void        sub_0acf9a0(void* pDraw, StringId32 meshId, I32 a); // hide mesh [I]
void        sub_09ba2d0(void* p, StringId32 id);
I32         sub_09f6e20(void* pJoints, I32 index) __asm__("_Z11sub_09f6e20PK17Unk_AnimDataSub28i");              // parent joint index [I]
void        sub_07cddc0(void* pObj, const BoundFrame* pFrame);  // set object frame [I]
void        sub_07cdd90(void* pObj, const Locator* pLocWs);     // set world locator, keep binding [I]
I32         sub_0aebcc0(const void* p);                         // TU 1279 [I] render mode
Unk_Vec4    sub_0c6e230(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA);
Unk_Vec4    sub_0cd19b0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& t);   // TU 1584 quaternion slerp [I]

// Game-object bound frame (+0xd0).  [V]
static inline BoundFrame* Unk_ObjFrame(void* pObj)
{
    return (BoundFrame*)((U8*)pObj + 0xd0);
}
// Game-object virtuals past Process's table (class UNRESOLVED).  [V slots]
static inline void Unk_ObjVf188(void* pObj)
{
    typedef void (*Fn)(void*);
    (*(Fn*)(*(U8**)pObj + 0x188))(pObj);
}
static inline Locator Unk_ObjVf258(void* pObj, StringId32 id)   // locator by id (look-at) [I]
{
    typedef Locator (*Fn)(void*, StringId32);
    return (*(Fn*)(*(U8**)pObj + 0x258))(pObj, id);
}

// Joint locator overrides at game object +0x360 (16 slots).  [V]
struct Unk_0819fe0
{
    I16 m_joint[16];       // +0x000 joint index, < 0 = end of list
    U8  m_flags[16];       // +0x020 1 position, 2 rotation
    float m_pos[16][4];    // +0x030 position relative to the parent joint
    float m_rot[16][4];    // +0x130 rotation relative to the parent joint
    U32 field_230[16];     // +0x230 [V] moved with the entry
};
static inline Unk_0819fe0* Unk_JointOverrides(Process* pObj)
{
    return *(Unk_0819fe0**)((U8*)pObj + 0x360);
}

// ---------------------------------------------------------------------------
// Declarations first needed by part 3 of the natives.
// ---------------------------------------------------------------------------

// The context (0xb) is a temporary of the caller (a default argument), so it takes its place
// among the caller's own locals in the frame instead of ahead of them as an inlined local would.
static inline Unk_AllocContext Unk_ScriptAllocContext()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    return ctx;
}
static inline void* Unk_ScriptTempAlloc(uint64_t size, const Unk_AllocContext& ctx = Unk_ScriptAllocContext())
{
    return sub_0c81270(size, &ctx, 0x10);
}
static inline BoundFrame* Unk_DefaultFrame() { return (BoundFrame*)g_1647cb0; }
extern "C" int sprintf(char* buf, const char* fmt, ...);   // libc::sprintf
extern "C" float tanf(float x);                             // libc::tanf (PLT 0x10861e0)
extern "C" float atanf(float x);                            // libc::atanf (PLT 0x10861b0)

// Game-object views used here.  [V] offsets, roles [I].
static inline BoundFrame* Unk_ObjFrame(Process* p) { return (BoundFrame*)((U8*)p + 0xd0); }
static inline void* Unk_ObjComposite(Process* p) { return *(void**)((U8*)p + 0x210); }   // composite body (rigid-body table)

// Raw virtual call: slot `off` of the object's vtable (slots past Process's
// declared ones; the derived classes are not modelled).
#define UNK_VCALL(obj, off, FnType) ((FnType)((*(void***)(obj))[(off) / 8]))

// Locator algebra, operation for operation as inlined in this TU.
// parent * child: pos = parent.pos + parent.rot (x) child.pos, rot = parent.rot * child.rot.
static inline Locator Unk_TransformLocator(const Locator& parent, const Locator& child)
{
    Locator r;
    r.m_pos.m = _mm_add_ps(UnkQ_Rotate(parent.m_rot.m, child.m_pos.m), parent.m_pos.m);
    r.m_rot.m = UnkQ_Mul(parent.m_rot.m, child.m_rot.m);
    return r;
}

// INFERRED: frame accessors kept as inlined helpers; their locator temporary sits above
// the native's own locals in the frame [V 0x81fd80, 0x820a00].
static inline Unk_Vec4 Unk_FramePosWs(BoundFrame* pFrame)
{
    return pFrame->GetLocatorWs().m_pos;
}
static inline Unk_Vec4 Unk_FrameRotWs(BoundFrame* pFrame)
{
    return pFrame->GetLocatorWs().m_rot;
}
static inline Unk_Vec4 Unk_FrameAxisZWs(BoundFrame* pFrame)
{
    Locator loc = pFrame->GetLocatorWs();
    return Unk_Vec4(Unk_QuatAxisZ(loc.m_rot.m));
}

// ---- callees (declared provisionally; roles [I]) ----
// nd-game-object.cpp (TU 818)
void  sub_0884840(Process* p);                     // refresh nav blocking (flag byte +0x13c changed) [I]
void  sub_07dc5c0(Process* p, bool b);             // block nav poly under game object [I]
void  sub_07e0100(Process* p, bool b);             // enable nav blocker [I]
void  sub_07e74c0(Process* p);                     // disable platform control
void  sub_07e74f0(Process* p);                     // platform control: force register taps
void  sub_07e7520(Process* p);                     // regenerate cover action packs
void  sub_07e7530(Process* p, I32 which);          // remove cover action packs (-1 = all [I])
bool  sub_07e29d0(Process* p, StringId32 regionId);   // object in region [I]
void  sub_07ddf80(Process* p, float intensity);    // shimmer intensity
extern U8 g_167b378[];   // type record tested before sub_0884840 (class with the +0x13c nav flags) [I]
extern U8 g_1646278[];   // type record (game object class) [I] -- same declaration as ss-instance.cpp

// ndphys (TU 893 composite-body.cpp, rigid-body.cpp)
I32   sub_091c710(void* pComposite, I32 jointIndex);    // rigid-body index of a joint, -1 none
void  sub_091dd60(void* pComposite, U32 layer);         // set collision layer [I]
void  sub_0909670(void* pBody, U32 layer);              // set collision layer [I]

// ndlib/anim
void* sub_09fade0(void* pAnimControl);    // anim-control.cpp: base layer [I]
void* sub_09fbd30(void* pLayer);          // anim-state-layer-step.cpp: current instance [I]
U32   sub_09e2d50(void* pInstance) __asm__("_Z11sub_09e2d50PK21Unk_AnimStateInstance");       // apReference channel id of the instance [I]
float sub_09e2e50(void* pInstance) __asm__("_ZNK21Unk_AnimStateInstance11sub_09e2e50Ev");       // phase of the instance [I]
void  sub_09f6ee0(void* pJoints, Unk_Mat44* pOut, I32 index);   // bind-pose joint matrix [I]
Unk_Vec4 sub_0cd1360(float x, float y, float z, int order);   // euler -> quaternion [I]
void  sub_0becb40(void** p, void* v);                 // boxedvalue.cpp: store pointer
float sub_0bed080(const BoxedValue* v, float def);    // boxedvalue.cpp: as float
uint32_t sub_0be8750(uint32_t seed, int value, bool flag);   // tu_1381.cpp

// nav (nav-mesh-mgr.cpp, nav-mesh-handle.cpp): unk/nav.h.  The manager is *g_1520860.

// region (TU 834)
extern U8 g_1647396[];   // object passed as `this` (bss) [I]
bool  sub_0804610(void* p, StringId32 typeId, const Unk_Vec4* pPos, StringId32 regionId, const void* a5, float radius);

// Heading rotation of the "radial" natives: the horizontal direction d (y
// zeroed) turned into a rotation about +Y (sub_0c6e230 with up (0,1,0)).
// False when |d| < 0.001.  [V] sequence.
static inline bool Unk_RadialRotation(__m128 d, Unk_Vec4* pRot)
{
    d = _mm_blend_ps(d, _mm_setzero_ps(), 2);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    if (_mm_movemask_ps(_mm_add_ps(len, _mm_set1_ps(-0.001f))) != 0)
        return false;
    Unk_Vec4 dir(_mm_mul_ps(d, UnkV_RecipNR(len)));
    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    *pRot = sub_0c6e230(dir, up, true);
    return true;
}

// apReference channel argument of the object's current animation and, when
// asked, its phase.  Default channel 0xeb87513f.  [V] inlined in five natives.
static inline U32 Unk_ApChannel(Process* pObj, bool wantPhase, float* pPhase)
{
    U32 arg = 0xeb87513f;
    if (void* pAnim = sub_07dcc00(pObj)) {
        if (void* pLayer = sub_09fade0(pAnim)) {
            void* pInst = sub_09fbd30(pLayer);
            if (wantPhase && pInst)
                *pPhase = sub_09e2e50(pInst);
            if (pInst)
                arg = sub_09e2d50(pInst);
        }
    }
    return arg;
}

// Empty event parameter (value 0, type 0; m_extra left as is).  [V]
static inline void Unk_BoxNone(Unk_BoxedValue* v)
{
    v->m_value = 0;
    v->m_type = 0;
}

// Send an event with four parameters to a game object, now.
static inline void Unk_SendToObject(Unk_BoxedValue* pRet, Process* pObj, StringId32 msg,
                                    const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                    const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    sub_0a71ca0(pRet, NULL, 0, msg, pObj->m_pHandle, pObj->field_8c, p0, p1, p2, p3);
}

// Vtable slots used on game objects (classes not modelled).  [V] offsets, roles [I].
typedef void (*Unk_FnHighlight)(Process*, const void*, int);                    // +0x298
typedef void* (*Unk_FnGetBody)(Process*);                                        // +0x388 rigid body or NULL
typedef void (*Unk_FnSetRootLocator)(Process*, const Locator*);                  // +0x510
typedef void (*Unk_FnForceMoveTo)(Process*, const Locator*, float, float);       // +0x518
typedef void (*Unk_FnForceVelocity)(Process*, const void*, const void*);         // +0x520
typedef void (*Unk_FnDynamicTaps)(Process*, StringId32, StringId32, float, float, float); // +0x530
typedef void (*Unk_FnApplyForce)(Process*, const Unk_Vec4*, int, float);         // +0x5b0
typedef void (*Unk_FnApEnable)(void*, bool);                                     // action pack +0xc8

// ---------------------------------------------------------------------------
// Declarations first needed by part 4 of the natives.
// ---------------------------------------------------------------------------

// Frame clock i of g_1524a70.field_18 (0x48-byte records): +0x58 frame count
// (int, 300 per second), +0x60 frame delta (float).  The default clock is 7
// when byte +0x32 of *(g_1524a70+0x10) is set, else 1.  Roles [I].
static inline U8* Unk_ClockAt(U32 i)
{
    return (U8*)g_1524a70.field_18 + (U64)i * 0x48;
}
static inline I32 Unk_DefaultClock()
{
    return (*(U8**)(Unk_G1524a70Raw() + 0x10))[0x32] ? 7 : 1;
}

// vmaxss / vminss clamp to [0, 1] (as inlined).
static inline float Unk_Clamp01(float t)
{
    t = t > 0.0f ? t : 0.0f;
    return t < 1.0f ? t : 1.0f;
}

// SIMD point load {x, y, z, 0} from three floats (inlined insertps/unpckhps).
static inline __m128 Unk_LoadPoint(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], 0.0f);
}

void  sub_07e62b0(Process* pObj, bool b);                                     // freeze binding when non-physical [I]
float sub_0c72a80(const struct Unk_GradientNoise2D *self, float x, float y, float persistence, unsigned int octaves);
extern struct Unk_GradientNoise2D g_1aa4950;                                   // perlin noise object (bss) [I]
Unk_Vec4 sub_0cd1360(float x, float y, float z, int order);                     // euler -> quaternion [I]

// ---------------------------------------------------------------------------
// Particle manager g_16970f0 (TU of 0x8cxxxx; roles [I]).  Particle handles
// given to scripts are U64 (generation << 32) | index into the handle table at
// g_16970f0+0x9a8 (the natives take that address through the GOT, relro
// 0x1512ad8); +0x9b0 is the table size.  Internally a particle reference is
// {pointer, generation}, returned in rax:edx.
// ---------------------------------------------------------------------------
extern U8 g_16970f0[];
struct Unk_ParticleRef
{
    void* m_p;     // +0x00 [V]
    U32   m_gen;   // +0x08 [V]
};
static inline void* Unk_ParticleTable()
{
    return g_16970f0 + 0x9a8;
}
U32   sub_0b7adb0(void* pTable, void* p);      // pointer -> handle index [I]
void* sub_0b7ad50(void* pTable, U32 index);    // handle index -> pointer [I]
static inline U64 Unk_EncodeParticle(Unk_ParticleRef r)
{
    const U64 index = sub_0b7adb0(Unk_ParticleTable(), r.m_p);
    return ((U64)r.m_gen << 32) | index;
}
static inline Unk_ParticleRef Unk_DecodeParticle(U64 h)
{
    Unk_ParticleRef r;
    r.m_p = NULL;
    r.m_gen = 0;
    if (h) {
        r.m_p = sub_0b7ad50(Unk_ParticleTable(), (U32)h);
        r.m_gen = (U32)(h >> 32);
    }
    return r;
}
Unk_ParticleRef sub_08cfeb0(void* pMgr, StringId32 effect, Unk_ProcessHandleRec* rec, U32 pid, const char* file, int line);
Unk_ParticleRef sub_08cffe0(void* pMgr, const BoundFrame* pFrame, StringId32 effect, Unk_ProcessHandleRec* rec, U32 pid,
                            const char* file, int line);
bool  sub_08c2f90(void* pModules, StringId32 name);                            // g_16970f0+0x48: module loaded [I]
void  sub_08ce0a0(void* pMgr, const Unk_ParticleRef* pRef, bool b);           // kill
bool  sub_08cf1b0(void* pMgr, const Unk_ParticleRef* pRef, const BoundFrame* pFrame);
bool  sub_08cf490(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pColor);
bool  sub_08cf520(void* pMgr, const Unk_ParticleRef* pRef, float alpha);
bool  sub_08cf5a0(void* pMgr, const Unk_ParticleRef* pRef, float timeScale);
bool  sub_08cee40(void* pMgr, const Unk_ParticleRef* pRef, bool a, bool b);
bool  sub_08ce1a0(void* pMgr, const Unk_ParticleRef* pRef, U32 id, float f);
bool  sub_08ce270(void* pMgr, const Unk_ParticleRef* pRef, U32 id, const Unk_Vec4* pVec);
void  sub_08cd610(void* pMgr, int a);                                          // kill all

void  sub_0776d40(Unk_SsManager* pMgr, const char* fmt, ...);                 // ss-manager log [I]

// Particle spawn description filled by sub_07b8180 (0x198 bytes on the stack).
// Only the members the natives write are named.  [V] offsets, roles [I].
struct Unk_PartSpawnInfo
{
    U8         pad_00[0x68];
    U32        field_68;   // +0x68 attach index (joint variant)
    U32        field_6c;   // +0x6c attach index (attach variant)
    StringId32 field_70;   // +0x70
    U8         pad_74[0x1c];
    U32        field_90;   // +0x90
    U32        field_94;   // +0x94
    U8         pad_98[8];
    __m128     field_a0;   // +0xa0 offset
    __m128     field_b0;   // +0xb0 rotation (quaternion from euler angles)
    U8         pad_c0[0x14];
    U32        field_d4;   // +0xd4 flags | 1
    U8         pad_d8[0xc0];
};
void  sub_07b8180(Unk_PartSpawnInfo* pInfo, StringId32 type, StringId32 effect, Process* pObj, int a4, U32 a5,
                  Process* pOwner);
// Particle-spawner component at game object +0x160: vtable slots +0x40 (spawn)
// and +0x60 (last spawned particle).  [V] slots, roles [I].
struct Unk_GoParticles;
struct Unk_GoParticles_vtbl
{
    void*           slot_00[8];
    void            (*slot_40)(Unk_GoParticles* self, Unk_PartSpawnInfo* pInfo);
    void*           slot_48[3];
    Unk_ParticleRef (*slot_60)(Unk_GoParticles* self);
};
struct Unk_GoParticles
{
    Unk_GoParticles_vtbl* vtbl;
};
Unk_ScriptValue sub_08229f0(int argc, Unk_ScriptValue* argv, const void* self, int kind);

// Part spawners: process type records (the target must be one of them) and
// their events.  [V]
extern U8  g_1644488[];
extern U8  g_16460d8[];
static inline bool Unk_IsPartSpawner(Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, g_1644488) || Unk_TypeRecordIsA(p->field_38, g_16460d8);
}

// ---- rumble (TU of 0x84bxxx) [I] ----
void sub_084b110(int pad, StringId32 id, bool a, float f0, float f1);
void sub_084b1a0(int pad, const void* p, int a, float f0, float f1);
void sub_084b350(int pad, StringId32 id);
void sub_084b400();

// ---- water (globals in bss; roles [I]) ----
extern U8 g_1a999a0[];   // water manager
extern U8 g_1a926b0[];   // water animation channels
void  sub_0c1a790(void* pWater, int mode, bool b, float f0, float f1, float f2);
void  sub_0c1a910(void* pWater, float f0, float f1, float f2);
void  sub_0c1a930(void* pWater, Unk_Vec3f dir);
void* sub_0c19d40(void* pWater, I32 index);
bool  sub_0c16e90(void* pUnit, StringId32 id);
void  sub_0c16f50(void* pUnit, StringId32 id);
bool  sub_0c17020(void* pUnit, StringId32 id);
void  sub_0c170e0(void* pUnit, StringId32 id);
void  sub_0c100b0(void* pAnim, StringId32 a, StringId32 b, I32 c, I32 d, bool e);
void  sub_0c10170(void* pAnim, StringId32 a, StringId32 b, StringId32 c, const Unk_Vec4* pPos);
void  sub_0c101e0(void* pAnim, StringId32 a, StringId32 b, StringId32 c, const Unk_Vec4* pPos,
                  const Unk_ProcessHandle* pOwner, int trackArg);
void  sub_0c102c0(void* pAnim, StringId32 id);
void  sub_0c10310(void* pAnim, StringId32 id);
void  sub_0c10360(void* pAnim, I32 id);
void  sub_0c1a750(void* pWater);
void  sub_0c19670(void* pWater, bool b);
void  sub_0c19230(void* pWater, float t);
void  sub_0c1a5c0(void* pWater, int mode, float f);
void  sub_0c1a690(void* pWater, int mode, bool b, const Unk_Vec4* pVel);
Unk_Vec3f sub_0c1a140(void* pWater, I32 index);
void  sub_0c19eb0(void* pWater, U32 index, bool b);
bool  sub_0c1a030(void* pWater, I32 index);
void  sub_0bc7720(U32 index, const Unk_Vec4* pOffset, float seconds);
void  sub_0bc7620(const Unk_Vec4* pVel, const int* pTicks);
void  sub_0bc76f0();
void  sub_0bc77e0(float f0, float f1, float f2);
void* sub_0762560(void* ctx, int depth);                       // current ss instance (TU 757) [I]
Unk_ProcessHandle sub_07747a0(void* pInst);                    // owner handle of an ss instance [I]

// ---- rain / wind / wetness (roles [I]) ----
extern U8 g_1a94480[];   // rain
extern U8 g_172e520[];   // wind and character wetness
extern U8 g_1a93220[];   // ripples
void  sub_0c0f910(void* pRain, const Unk_Vec4* pVec, float f0, float f1, float f2, float f3, float f4, float f5, float f6);
void  sub_0a32e70(void* pWind, float f0, float f1, float f2, float f3, float f4, float f5, float f6, float f7, float f8,
                  Unk_Vec3f v);
Unk_Vec4 sub_0a337d0(void* pWind);
float sub_0a33890(void* pWind);
void  sub_0c14520(void* pRain, bool b, int which);
void  sub_0c119a0(void* pRipples, const Unk_Vec3f* pPos, int a, int b, float f0, float f1);
void  sub_0c12380(void* pRipples, const Unk_Vec3f* p0, const Unk_Vec3f* p1, float f);
void  sub_0c12300(void* pRipples, const Unk_Vec3f* pCenter);
// Ripple parameters (0x810 bytes; only the members the native writes). [V] offsets
struct Unk_RippleValues
{
    U64   field_00;
    U32   field_08;
    U32   field_0c[4];
    U32   field_1c;
    float field_20[5];
    U8    pad_34[0xc];
    U64   field_40;
    U8    pad_48[0x7c8];
};
void  sub_0c122d0(void* pRipples, const Unk_RippleValues* pValues);
void  sub_0a35410(void* pWet, float t);
void  sub_0a35b40(void* pWet, I32 id, float f, int a);
void  sub_0a34730(void* pWet, I32 id, bool b, int a);
void  sub_0a35a10(void* pWet, I32 id, int a, int b, float f1, float f2, float f3, float f4, float f0);
void  sub_0a35cc0(void* pWet, I32 id, float f);

// ---- reflections (render, TU 1240) [I] ----
extern U8 g_179ca70[];
U32   sub_0aa6500(void* pRefl);
void  sub_0aa66c0(void* pRefl, U32 idx, const Unk_Vec4* pPlane);
void  sub_0aa6700(void* pRefl, int a, int mode);
void  sub_0aa6a90(void* pRefl, U32 idx, const Unk_Vec4* pMin, const Unk_Vec4* pMax);
void  sub_0aa6ac0(void* pRefl, U32 idx, const Unk_Vec4* pCorners);
void  sub_0aa6b40(void* pRefl, U32 idx, U32 a, U32 b);
void  sub_0aa6b10(void* pRefl, U32 idx, float f0, float f1);

// ---------------------------------------------------------------------------
// Declarations first needed by part 5 of the natives.
// ---------------------------------------------------------------------------

// Assert file text of this TU (every assert below passes it).  [V]
#define UNK_NDSF_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-funcs.cpp"

// ---- part 5 ----
// Frame-timing block g_1524a70.field_18 (raw view): +0x28 frame count, +0x58 clock
// time in 1/300 s ticks.  [V] offsets, [I] roles.
static inline U8* Unk_FrameTimingRaw()
{
    return (U8*)g_1524a70.field_18;
}

extern "C" float powf(float x, float y);   // libc::powf (PLT 0x1085fc0); not in compat/math.h

// Game-interface virtuals (raw slots; unk/level.h is not included here).  [V] slots, [I] roles.
static inline bool Unk_GameIfaceVf38()                 // +0x38: Unk_GameIface::vf_38 (unk/level.h); "is-japan?"
{
    typedef bool (*Fn)(void*);
    void* pObj = g_1524a70.field_00;
    return (*(Fn**)pObj)[0x38 / 8](pObj);
}
static inline void* Unk_GameIfaceVf60(int i)         // +0x60: player process of index i [I]
{
    typedef void* (*Fn)(void*, int);
    void* pObj = g_1524a70.field_00;
    return (*(Fn**)pObj)[0x60 / 8](pObj, i);
}
static inline bool Unk_GameIfaceVfD0()                 // +0xd0: difficulty is BRUTAL [I] (message text)
{
    typedef bool (*Fn)(void*);
    void* pObj = g_1524a70.field_00;
    return (*(Fn**)pObj)[0xd0 / 8](pObj);
}

// Game-object virtuals beyond the Process vtable (raw slots).  [V] slots, [I] roles.
static inline const RigidBody* Unk_GetBindBody(Process* pObj, U32 jointId)   // +0x418: rigid body to bind to ("collision to serve as a bind target")
{
    typedef const RigidBody* (*Fn)(Process*, U32);
    return (*(Fn**)pObj)[0x418 / 8](pObj, jointId);
}
static inline void Unk_SetParentBody(void* pObj, const RigidBody* pBody)     // +0x1a8: parent to a body (NULL: unparent) [I]
{
    typedef void (*Fn)(void*, const RigidBody*);
    (*(Fn**)pObj)[0x1a8 / 8](pObj, pBody);
}
static inline bool Unk_IsDeadVcall(void* pObj)                               // +0x6c0: character is dead [I] (message text)
{
    typedef bool (*Fn)(void*);
    return (*(Fn**)pObj)[0x6c0 / 8](pObj);
}

// Task graph (task-graph-mgr.cpp, TU 848/849): the functions are declared in unk/gamelib-tasks.h
// (sub_0834db0, sub_0837a60, sub_0835960, sub_08359e0, sub_08349d0, sub_0836450, sub_0836460,
// sub_0836410, sub_0836190, sub_08378e0, sub_0837920).
extern U8      g_164a780[];   // task graph (same declaration as unk/level.h)
// Task node fields read here (raw): +0x30/+0x38 handle of the node's process,
// +0x50/+0x58 handle of a second process (encounter [I]), +0x66 I16 attempt count,
// +0x6c I32 start time (1/300 s ticks).  [V] offsets.
static inline U8* Unk_TaskNodeRaw(Unk_TaskNode* pNode)
{
    return (U8*)pNode;
}
// The task graph's own process handle (g_164a9c8 = g_164a780 + 0x248).  [V]
static inline Unk_ProcessHandleRec* Unk_TaskGraphRec()
{
    return *(Unk_ProcessHandleRec**)(g_164a780 + 0x248);
}
static inline U32 Unk_TaskGraphPid()
{
    return *(U32*)(g_164a780 + 0x250);
}
// Handle test without the access hooks (inlined in the image).  INFERRED helper.
static inline bool Unk_HandleAlive(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return false;
    Process* p = pRec->m_pProcess;
    return p != NULL && p->field_8c == id;
}
void sub_0762080(void* ctx);                     // TU 756: print the script call stack [I]
bool sub_0a7de70(const Process* p);              // process.cpp: has a current state
void sub_0c1a3e0(void* pMgr, U32 unit, U32 material);
void sub_0c19fa0(void* pMgr, U32 unit, U32 paramId);
void sub_0c1a450(void* pMgr, U32 a, U32 b, int mode);
void sub_0a37ca0(void* p, bool b);
void sub_0a37cd0(void* p, bool b);
void sub_0a35510(void* p, float f);
void sub_0a37d00(void* p, bool b);

// Game objects (nd-game-object.cpp, TU 818; roles [I]).
bool sub_07e4080(Process* pObj, int row, int col, float value);   // shader-instance parameter [row][col]
void sub_07ea770(Process* pObj, const void* pFrom, const void* pTo);
void sub_07ea820(Process* pObj);

// Render view (TU 1240).
void* sub_0aa82e0(int window);                   // view of a window [I]

// Strings / text / random.
uint32_t sub_0be8610(uint32_t seed, const char* str, bool flag);   // [DB sig]
struct Unk_TextDb;
extern Unk_TextDb g_1a89460;                     // "common" text db
const char* sub_0be4d80(Unk_TextDb* db, uint32_t sid);
float sub_0c6f700(void);                         // [DB sig] random float in [0, 1) [I]
void  sub_0bedd70(const char* fmt, ...);         // [DB sig] script error print
void* sub_0c812c0(uint64_t size, const Unk_AllocContext* context, uint32_t align);
void* sub_0c811e0(size_t size, const Unk_AllocContext* context);   // operator new[] (size, context)
extern char g_1649ea0[];                         // string<-float result buffer (0x200)

// Script manager (script-manager.cpp, TU 1372).
struct Unk_DcHashTable;
void* sub_0bbdbf0(const Unk_DcHashTable* table, uint32_t key);
Unk_AllocContext* sub_0bc2320(Unk_AllocContext* out, uint32_t heapId);
// sub_0bbe000 (add import module) / sub_0bbdd90 (add load module) return
// AddModuleRequest's result (bool, unk/level.h); the natives below return it.

// Misc (roles [I]).
extern U8 g_16477d0[];                           // save manager
bool  sub_080ad00(void* pSaveMgr);               // auto-save in progress
extern U8 g_1773ad0[];                           // replay state; +0x100 active
extern U8 g_1a75af0[];                           // per-window exposure, stride 0x21c
bool  sub_07a0260(Unk_LevelMgr* pMgr, StringId32 id);   // actor loaded [I]
void  sub_07a02d0(Unk_LevelMgr* pMgr, StringId32 id);
void  sub_0841560(void* p, StringId32 id);

// DC enum name table (LookupPointer result).  [V] layout
struct Unk_DcEnumNames
{
    const char** m_names;   // +0x00
    I32          m_count;   // +0x08 [N 'pNames->m_count']
};



// ===========================================================================
// Natives, in address order.
// ===========================================================================


// @func 0x00813560
// A one-instruction thunk to an empty function (sub_096d7f0, TU 992); no caller.
void sub_0813560()
{
    sub_096d7f0();
}

// $script::round
// @func 0x00813570
// floor(x + 0.5); the 64-bit conversion is truncated to 32 bits (as compiled).
static Unk_ScriptValue sub_0813570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    return Unk_SV((U32)(I64)floorf(f + 0.5f));
}

// $script::floor
// @func 0x008135e0
static Unk_ScriptValue sub_08135e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    return Unk_SV((U32)(I64)floorf(f));
}

// $script::ceiling
// @func 0x00813650
static Unk_ScriptValue sub_0813650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    return Unk_SV((U32)(I64)__builtin_ceilf(f));
}

// $script::get-quaternion-pitch
// @func 0x008136c0
// asin of the horizontal length of the quaternion's rotated Y axis, wrapped
// into [-pi, pi].  0 without a quaternion.
static Unk_ScriptValue sub_08136c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* pQuat = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float r = 0.0f;
    if (pQuat) {
        __m128 yAxis = Unk_QuatAxisY(pQuat->m);
        yAxis = _mm_blend_ps(yAxis, _mm_setzero_ps(), 2);   // drop the vertical component
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(yAxis, yAxis)));   // Q14: swapped-pair add order
        r = fmodf(asinf(len), 6.28318548f);
        if (r < -3.14159274f)
            r += 6.28318548f;
        else if (r > 3.14159274f)
            r += -6.28318548f;
    }
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::quat->euler
// @func 0x00813840
// Returns a new float[3] (allocator context 0xb), zero without a quaternion.
static Unk_ScriptValue sub_0813840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const void* pQuat = it.sub_0811b90(g_1520710, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    float* pEuler = (float*)sub_0c81190(0xc, &ctx);
    pEuler[0] = 0.0f;
    pEuler[1] = 0.0f;
    pEuler[2] = 0.0f;
    if (pQuat)
        sub_0cd17e0(pQuat, &pEuler[0], &pEuler[1], &pEuler[2], 0);
    return Unk_SVPtr(pEuler);
}

// $script::override-fov
// File-local stack objects with 8-byte slots (rbp-0x50 rather than rbp-0x4c), of which only the
// first dword is used.  UNRESOLVED: their types and second dwords (never touched here).
// Nsf_SettingArg: the fifth argument of the setting overrides sub_0bca420 / sub_0bca690.
// Nsf_IdSlot: a level id remapped in place by g_1644c70->vf_30.
struct Nsf_SettingArg
{
    int m_value;
    int m_unk04;
};
struct Nsf_IdSlot
{
    StringId32 m_id;
    U32        m_unk04;
};

// @func 0x008138f0
// Stores the fov (default 75) directly; the override registered for this frame
// is the blend field +0x3c, set to 1.
static Unk_ScriptValue sub_08138f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float fov = it.NextFloat(75.0f, g_1520714);
    *(float*)(g_1525030 + 0x10) = fov;
    float* pBlend = (float*)(g_1525030 + 0x3c);
    float def = 0.0f;
    sub_0bcbaa0(pBlend, &def);
    float one = 1.0f;
    Nsf_SettingArg arg;
    arg.m_value = 0;
    sub_0bca690(0x4d95edb1, pBlend, &one, 100, &arg.m_value, 1.0f);
    return Unk_SV(0);
}

// $script::signal-camera-cut
// @func 0x008139a0
// Cut type (default 2): 0, 1, 3, anything else.  UNRESOLVED: meaning of the types.
static Unk_ScriptValue sub_08139a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    I32 type = it.sub_08119f0(2, g_1520714);
    switch (type) {
    case 0: sub_0749f00(sub_0748060(0)); break;
    case 3: sub_074a6c0(sub_0748060(0)); break;
    case 1: sub_0749a90(sub_0748060(0)); break;
    default: sub_074a6b0(sub_0748060(0)); break;
    }
    return Unk_SV(0);
}

// $script::is-on-screen?
// @func 0x00813a40
// The float returned by NextFloat reaches 0x748160 in xmm0 at 0x813ab4.
static Unk_ScriptValue sub_0813a40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* pPos = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pPos) {
        float radius = it.NextFloat(0.0f, g_1520714);
        Unk_Vec4 pos = *pPos;
        sv = Unk_SV(sub_0748160(0, &pos, radius));
    }
    return sv;
}

// $script::is-object-on-screen?
// @func 0x00813ae0
static Unk_ScriptValue sub_0813ae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pObj) {
        void* pView = sub_0aa82a0(0);
        Unk_Vec4 bounds = sub_07dcbe0((NdGameObject*)pObj);
        sv = Unk_SV(sub_0aaa8a0(pView, &bounds));
    }
    return sv;
}

// $script::allow-camera-cut-from-zoom
// @func 0x00813b80
static Unk_ScriptValue sub_0813b80(int, Unk_ScriptValue*, const void*)
{
    bool* pField = (bool*)(g_1525030 + 0x20);
    bool def = false;
    *pField = true;
    sub_0bcb980(pField, &def);
    bool value = true;
    int arg = 0;
    sub_0bca420(0x4d95edb1, pField, &value, 100, &arg, 1.0f);
    return Unk_SV(0);
}

// $script::is-centered-on-screen?
// @func 0x00813be0
// Projects the frame into the 1280x720 view of a player and tests the distance
// from the screen centre (640, 360) against the radius.
static Unk_ScriptValue sub_0813be0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const void* pFrame = it.sub_0811b90(g_1520710, g_1520714);
    float radius = it.NextFloat(0.0f, g_1520714);
    U32 player = it.sub_0811a10(0, g_1520714);
    if (pFrame) {
        float x, y;
        if (sub_0aad820(sub_0aa82a0(player), &x, &y, pFrame)) {
            float dx = fabsf(640.0f - x);
            float dy = fabsf(360.0f - y);
            return Unk_SV(dx * dx + dy * dy <= radius * radius);
        }
    }
    return Unk_SV(false);
}

// $script::camera-locator
// @func 0x00813cd0
// New BoundFrame (allocator context 0xb, align 16) of the camera locator g_172db10.
static Unk_ScriptValue sub_0813cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    void* mem = sub_0c81270(0x60, &ctx, 0x10);
    Unk_Binding binding;
    BoundFrame* pFrame = new (mem) BoundFrame(*(const Locator*)g_172db10, binding);
    it.sub_0811990(pFrame);
    return Unk_SVPtr(pFrame);
}

// $script::is-camera-animated?
// @func 0x00813d60
static Unk_ScriptValue sub_0813d60(int, Unk_ScriptValue*, const void*)
{
    Unk_ScriptValue sv = Unk_SV(false);
    void* pCam = GetPtr(0);
    if (pCam)
        sv = Unk_SV(sub_074a4f0(pCam));
    return sv;
}

// $script::take-screenshot
// @func 0x00813d90
// (file name = "", format id = 0).  Each format has two accepted ids.
// UNRESOLVED: the strings behind the ids.
static Unk_ScriptValue sub_0813d90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const char* name = (const char*)it.sub_0811b70("", g_1520714);
    U32 format = it.sub_0811a90(0, g_1520714);
    I32* pMode = (I32*)(g_181a770 + 0x100);
    switch (format) {
    case 0xd2ab0c84: case 0x513e1ca2: *pMode = 0; break;
    case 0xa998347c: case 0x2a0d245a: *pMode = 1; break;
    case 0x6fb8597a: case 0xec2d495c: *pMode = 2; break;
    case 0x831cdbfd: case 0x0089cbdb: *pMode = 3; break;
    case 0x74d57c21: case 0x768ea280: *pMode = 4; break;
    case 0xdadb1b3f: case 0x594e0b19: *pMode = 5; break;
    case 0x836a43c1: case 0x00ff53e7: *pMode = 6; break;
    default: break;
    }
    g_181a770[0xdd] = 1;
    g_181a770[0xe5] = 0;
    if (name && name[0])
        sub_0ba29c0(g_1a7b960, nullptr, name);
    return Unk_SV(0);
}

// $script::force-fixed-rotate-around-y
// @func 0x00813f80
static Unk_ScriptValue sub_0813f80(int, Unk_ScriptValue*, const void*)
{
    bool* pField = (bool*)(g_1525030 + 5);
    bool def = false;
    sub_0bcb980(pField, &def);
    bool value = true;
    int arg = 0;
    sub_0bca420(0x4d95edb1, pField, &value, 100, &arg, 1.0f);
    return Unk_SV(0);
}

// $script::avoid-water-plane-dist
// @func 0x00813fe0
static Unk_ScriptValue sub_0813fe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float dist = it.NextFloat(0.0f, g_1520714);
    float def = 0.0f;
    sub_0bcbaa0((float*)(Unk_GameIfaceRaw() + 0x2ea4), &def);
    Nsf_SettingArg arg;
    arg.m_value = 0;
    sub_0bca690(0xbe56006c, (float*)(Unk_GameIfaceRaw() + 0x2ea4), &dist, 100, &arg.m_value, 1.0f);
    return Unk_SV(0);
}

// $script::force-render-settings-underwater
// @func 0x00814090
static Unk_ScriptValue sub_0814090(int, Unk_ScriptValue*, const void*)
{
    bool def = false;
    sub_0bcb980((bool*)(Unk_GameIfaceRaw() + 0x2ea3), &def);
    bool value = true;
    int arg = 0;
    sub_0bca420(0xf632561e, (bool*)(Unk_GameIfaceRaw() + 0x2ea3), &value, 100, &arg, 1.0f);
    return Unk_SV(0);
}

// $script::render-settings-is-underwater?
// @func 0x00814100
static Unk_ScriptValue sub_0814100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    I32 i = it.sub_08119f0(0, g_1520714);
    return Unk_SV(sub_0be1350(i));
}

// $script::debug-set-camera-position
// @func 0x00814160
static Unk_ScriptValue sub_0814160(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    if (pFrame) {
        bool def = false;
        sub_0bcb980((bool*)(Unk_GameIfaceRaw() + 0x31d1), &def);
        bool value = true;
        int arg = 0;
        sub_0bca420(0x6a172a7f, (bool*)(Unk_GameIfaceRaw() + 0x31d1), &value, 100, &arg, 1.0f);
        U8* gi = Unk_GameIfaceRaw();
        *(Locator*)(gi + 0x31e0) = pFrame->GetLocatorWs();
    }
    return Unk_SV(0);
}

// $script::camera-override-near-clip
// @func 0x00814250
static Unk_ScriptValue sub_0814250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float nearClip = it.NextFloat(0.0f, g_1520714);
    if (nearClip > 0.0f) {
        int arg = 0x14;
        sub_0bca690(0xec663650, (float*)(g_181a770 + 0x20), &nearClip, 100, &arg, 1.0f);
        *(float*)(g_181a770 + 0x20) = nearClip;
    }
    return Unk_SV(0);
}

// Look-at target buffer filled by sub_0955dc0 / sub_0955e60 / sub_0955ec0.
// Size UNRESOLVED (<= 0xa0 bytes of stack).
struct Unk_LookAtTarget
{
    alignas(16) U8 m_data[0xa0];
};
// The look-at controller of a camera manager (+0x2d8).  [V]
static inline void* Unk_CameraLookAt(void* pCam)
{
    return *(void**)((U8*)pCam + 0x2d8);
}

// $script::camera-look-at-locator
// @func 0x008142f0
// (frame, f0 = 1, f1 = -1, camera = 0).  UNRESOLVED: roles of f0 / f1.
static Unk_ScriptValue sub_08142f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    const void* pFrame = it.sub_0811b90(g_1520710, g_1520714);
    float f0 = it.NextFloat(1.0f, g_1520714);
    float f1 = it.NextFloat(-1.0f, g_1520714);
    I32 cam = it.sub_08119f0(0, g_1520714);
    if (pFrame) {
        void* pCam = GetPtr(cam);
        if (pCam) {
            void* pLookAt = Unk_CameraLookAt(pCam);
            Unk_LookAtTarget target;
            sub_0955dc0(&target, pFrame);
            sub_0956570(pLookAt, &target, f1, f0);
        }
    }
    return Unk_SV(0);
}

// $script::camera-look-at-object
// @func 0x008143e0
// (object, joint id, f0 = 1, f1 = -1, camera = 0).
static Unk_ScriptValue sub_08143e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U32 jointId = it.sub_0811a90(0, g_1520714);
    float f0 = it.NextFloat(1.0f, g_1520714);
    float f1 = it.NextFloat(-1.0f, g_1520714);
    I32 cam = it.sub_08119f0(0, g_1520714);
    if (pObj) {
        void* pCam = GetPtr(cam);
        if (pCam) {
            U8 index = FindPointIndexById((const Unk_AttachSystem*)sub_07e05f0(pObj), jointId);
            void* pLookAt = Unk_CameraLookAt(pCam);
            Unk_LookAtTarget target;
            sub_0955e60(&target, pObj, index);
            sub_0956570(pLookAt, &target, f1, f0);
        }
    }
    return Unk_SV(0);
}

// $script::camera-look-at-dir
// @func 0x00814500
// The direction is the frame's forward (Z) axis.
static Unk_ScriptValue sub_0814500(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float f0 = it.NextFloat(1.0f, g_1520714);
    float f1 = it.NextFloat(-1.0f, g_1520714);
    I32 cam = it.sub_08119f0(0, g_1520714);
    if (pFrame) {
        void* pCam = GetPtr(cam);
        if (pCam) {
            void* pLookAt = Unk_CameraLookAt(pCam);
            Unk_LookAtTarget target;
            Unk_Vec4 dir = Unk_FrameAxisZWs(pFrame);
            sub_0955ec0(&target, &dir);
            sub_0956570(pLookAt, &target, f1, f0);
        }
    }
    return Unk_SV(0);
}

// $script::camera-look-at-dir-vec
// @func 0x00814680
static Unk_ScriptValue sub_0814680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    const void* pDir = it.sub_0811b90(g_1520710, g_1520714);
    float f0 = it.NextFloat(1.0f, g_1520714);
    float f1 = it.NextFloat(-1.0f, g_1520714);
    I32 cam = it.sub_08119f0(0, g_1520714);
    if (pDir) {
        void* pCam = GetPtr(cam);
        if (pCam) {
            void* pLookAt = Unk_CameraLookAt(pCam);
            Unk_LookAtTarget target;
            sub_0955ec0(&target, pDir);
            sub_0956570(pLookAt, &target, f1, f0);
        }
    }
    return Unk_SV(0);
}

// $script::disable-camera-look-at
// @func 0x00814770
static Unk_ScriptValue sub_0814770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 cam = it.sub_08119f0(0, g_1520714);
    void* pCam = GetPtr(cam);
    if (pCam)
        sub_0956510(Unk_CameraLookAt(pCam));
    return Unk_SV(0);
}

// @func 0x008147e0
// Pads 1 and 3 use pad-output slot 1, the others slot 0.  [I]
int sub_08147e0(int pad)
{
    // A switch on the pad: clang folds the cases 1 and 3 into (pad | 2) == 3.
    switch (pad) {
    case 1:
    case 3:
        return 1;
    default:
        return 0;
    }
}

// @func 0x008147f0
// UNRESOLVED role: (a != 0) | 2.
int sub_08147f0(int a)
{
    return (a != 0) | 2;
}

// $script::joypad-command-clear
// @func 0x00814800
// (pad, command).  As compiled, an invalid pad (-1) still indexes the joypads.
static Unk_ScriptValue sub_0814800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    StringId32 cmd = it.NextStringId(g_1520710, g_1520714);
    sub_0a45930(Unk_JoypadAt(pad), cmd);
    return Unk_SV(0);
}

// $script::joypad-command-active?
// @func 0x008148a0
// (pad, command, b1, b2, prompt data (optional), f, b3).  When the command is
// queried (!b1 || b2) its button prompt may be shown (!b1) and the current
// state-script instance is told about it (unless b3), except for six command
// ids.  The result is sub_0a44b40(joypad, command, 1).
// UNRESOLVED: roles of b1/b2/b3 and of the excluded ids.
static Unk_ScriptValue sub_08148a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    StringId32 cmd = it.NextStringId(g_1520710, g_1520714);
    bool b1 = it.sub_08119d0(false, g_1520714);
    bool b2 = it.sub_08119d0(false, g_1520714);
    const void* pData = it.sub_0811b90(g_1647b94, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    bool b3 = it.sub_08119d0(false, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pad >= 0 && cmd && !g_1524a48[2]) {
        int slot = sub_08147e0(pad);
        Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        if (!b1 || b2) {
            const U8* pCmd = (const U8*)sub_0a44e30(pJoypad, cmd);
            if (pCmd && *(const U32*)(pCmd + 0x1c)) {
                if (!b1) {
                    Unk_PadOutput* pOut = Unk_PadOutputAt(slot);
                    if (*(const I32*)(pCmd + 0x3c)) {
                        pOut->vf_50(slot, cmd, pCmd, pData);
                    } else {
                        pOut->vf_38(*(const U32*)(pCmd + 0x1c), f);
                        if (pData)
                            Unk_PadOutputAt(slot)->vf_48(*(const U32*)(pCmd + 0x1c), pData);
                    }
                }
                if (sub_0761d60()) {
                    void* pInst = sub_07624b0(sub_0761c10(), -1);
                    if (!b3 && pInst) {
                        switch (*(const U32*)(pCmd + 0x1c)) {
                        case 0xb2e96256: case 0xf7cd43ff: case 0x85261c2c:
                        case 0x25d48223: case 0x573fddf0:
                            break;
                        case 0xb0601699: case 0xb2994803:
                            sub_0768600(pInst, 0, slot);
                            break;
                        default:
                            sub_0768600(pInst, 1, slot);
                            break;
                        }
                    }
                }
            }
        }
        sv = Unk_SV(sub_0a44b40(pJoypad, cmd, 1));
    }
    return sv;
}

// $script::show-button
// @func 0x00814b00
// (pad, button id): shows the prompt on the pad's output object.
static Unk_ScriptValue sub_0814b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 pad = it.sub_08119f0(0, g_1520714);
    U32 id = it.sub_0811a90(0, g_1520714);
    if (pad >= 0 && id)
        Unk_PadOutputAt(pad)->vf_38(id, 1.0f);
    return Unk_SV(0);
}

// $script::joypad-disable-commands
// @func 0x00814b90
static Unk_ScriptValue sub_0814b90(int argc, Unk_ScriptValue* argv, const void* self)
{
    sub_0814bb0(argc, argv, self, 2);
    return Unk_SV(0);
}

// @func 0x00814bb0
// Shared body of joypad-disable-commands (mode 2) and
// joypad-disable-all-commands-except (mode 1): (pad, command ids...), at most
// 0x16 ids.  Logs the call when g_1524a48[1] is set (the "%s" arguments are the
// compiled-out debug names "").
void sub_0814bb0(int argc, Unk_ScriptValue* argv, const void* self, int mode)
{
    int minArgs = (mode == 2) + 1;
    ScriptArgIterator it(argc, argv, self, minArgs);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    if (minArgs > argc || pad < 0)
        return;
    int count = argc - 1;
    if (argc < 2) {
        DisableCommands(Unk_JoypadAt(pad), pad, mode, 0, NULL, 0);
    } else {
        if (count >= 0x17) {
            it.sub_08118f0("joypad-disable-commands: too many excluded commands, taking the first %i\n", 0x16);
            count = 0x16;
        }
        U32 ids[0x16];
        for (I64 i = 0; i < count; i++)
            ids[i] = it.sub_0811a90(0, g_1520714);
        DisableCommands(Unk_JoypadAt(pad), pad, mode, 0, ids, count);
    }
    if (g_1524a48[1]) {
        it.sub_0813110(g_1647b94);
        sub_0c84610(2);
        if (mode == 2)
            sub_0c84640("%s - joypad-disable-commands - ", "");
        else
            sub_0c84640("%s - joypad-disable-all-commands-except - ", "");
        sub_0c84610(2);
        for (int i = count; i > 0; i--) {
            sub_0c84640("%s ", "");
            sub_0c84610(2);
        }
        sub_0c84640("\n");
    }
}

// $script::joypad-disable-all-commands-except
// @func 0x00814dd0
static Unk_ScriptValue sub_0814dd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    sub_0814bb0(argc, argv, self, 1);
    return Unk_SV(0);
}

// $script::joypad-disable-commands-timed
// @func 0x00814df0
// (pad, time, command ids...).  The id list is a variable-length stack array.
static Unk_ScriptValue sub_0814df0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float time = it.NextFloat(0.0f, g_1520714);
    if (argc >= 2 && pad >= 0) {
        if (argc >= 3) {
            int count = argc - 2;
            if (count >= 0x17) {
                it.sub_08118f0("joypad-disable-commands: too many excluded commands, taking the first %i\n", 0x16);
                count = 0x16;
            }
            U32* ids = (U32*)__builtin_alloca(((I64)count * 4 + 0xf) & ~(I64)0xf);
            for (I64 i = 0; i < count; i++)
                ids[i] = it.sub_0811a90(0, g_1520714);
            sub_0a46110(Unk_JoypadAt(pad), time, pad, ids, count);
        } else {
            // As compiled: with no ids the time is dropped (0.0f).
            sub_0a46110(Unk_JoypadAt(pad), 0.0f, pad, NULL, 0);
        }
    }
    return Unk_SV(0);
}

// $script::joypad-any-button-pressed?
// @func 0x00814f70
static Unk_ScriptValue sub_0814f70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pad >= 0)
        sv = Unk_SV(Unk_JoypadAt(pad)->m_pressed != 0);
    return sv;
}

// $script::joypad-any-button-held?
// @func 0x00815000
static Unk_ScriptValue sub_0815000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pad >= 0)
        sv = Unk_SV(Unk_JoypadAt(pad)->m_buttons != 0);
    return sv;
}

// $script::joypad-stick-pressed-towards?
// @func 0x00815090
// (pad, stick command, target frame, reference frame (optional; the player's
// frame by default)).  True when the stick, turned into a world direction around
// the camera heading, points within acos(0.7) of the target as seen in the
// reference frame's horizontal plane.  The g_1648058 branch is a compiled-out
// debug draw (only the locator / sin / cos calls remain).
static Unk_ScriptValue sub_0815090(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    StringId32 cmdId = it.NextStringId(g_1520710, g_1520714);
    BoundFrame* pTarget = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    U8* pPlayer = Unk_GamePlayer();
    if (!pPlayer) {
        it.sub_08118f0("joypad-stick-pressed-towards? called when player not spawned!\n");
        return Unk_SV(0);
    }
    BoundFrame* pRef = (BoundFrame*)it.sub_0811b90(g_1647b94, g_1520714);
    if (!pRef)
        pRef = (BoundFrame*)(pPlayer + 0xd0);
    bool r = false;
    if (pad >= 0 && pTarget) {
        Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        const Unk_JoypadCommand* pCmd = sub_0a44e30(pJoypad, cmdId);
        if (!pCmd || pCmd->m_stick == -1) {
            it.sub_08118f0("joypad-stick-pressed-towards?: %s not found or it doesn't have a stick\n", "");
            r = false;
        } else {
            Unk_JoypadVec2 stick = {0.0f, 0.0f};
            sub_0a457c0(pJoypad, &stick, pCmd->m_stick, 0.35f, 1.0f);
            Locator cam0 = sub_074a020(0);
            (void)cam0;
            Locator cam = sub_074a020(0);
            __m128 camFwd = Unk_QuatAxisZ(cam.m_rot.m);
            float inv = 1.0f / sqrtf(stick.x * stick.x + stick.y * stick.y);
            stick.x = stick.x * inv;
            stick.y = inv * stick.y;
            float angle = atan2f(-stick.y, -stick.x) + -1.57079637f;
            alignas(16) float fwd[4];
            _mm_store_ps(fwd, camFwd);
            angle = atan2f(fwd[2], fwd[0]) + angle;
            float c = cosf(angle);
            float s = sinf(angle);
            __m128 dir = _mm_setr_ps(c, 0.0f, s, 0.0f);
            __m128 targetPos = pTarget->GetLocatorWs().m_pos.m;
            __m128 delta = _mm_sub_ps(targetPos, pRef->GetLocatorWs().m_pos.m);
            __m128 up = Unk_QuatAxisY(pRef->GetLocatorWs().m_rot.m);
            __m128 d = UnkV_Dot3(up, delta);
            up = Unk_QuatAxisY(pRef->GetLocatorWs().m_rot.m);
            __m128 flat = _mm_sub_ps(delta, _mm_mul_ps(up, d));
            flat = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
            r = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(flat, dir))) > 0.7f;
            if (g_1648058) {
                pRef->GetLocatorWs();
                pRef->GetLocatorWs();
                sinf(0.397699416f);
                cosf(0.397699416f);
                pRef->GetLocatorWs();
                sinf(-0.397699416f);
                cosf(-0.397699416f);
                pRef->GetLocatorWs();
            }
        }
    }
    return Unk_SV(r);
}

// $script::joypad-stick-pressed-towards-screen-space?
// @func 0x008155f0
// Same arguments; the stick is mapped onto the camera's right / up axes
// (negated), and the target is projected onto the plane facing the camera.
// The fallback direction of a degenerate projection is the camera up axis.
// The error strings are those of joypad-stick-pressed-towards? (as compiled).
static Unk_ScriptValue sub_08155f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    StringId32 cmdId = it.NextStringId(g_1520710, g_1520714);
    BoundFrame* pTarget = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    U8* pPlayer = Unk_GamePlayer();
    if (!pPlayer) {
        it.sub_08118f0("joypad-stick-pressed-towards? called when player not spawned!\n");
        return Unk_SV(0);
    }
    BoundFrame* pRef = (BoundFrame*)it.sub_0811b90(g_1647b94, g_1520714);
    if (!pRef)
        pRef = (BoundFrame*)(pPlayer + 0xd0);
    bool r = false;
    if (pad >= 0 && pTarget) {
        Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        const Unk_JoypadCommand* pCmd = sub_0a44e30(pJoypad, cmdId);
        if (!pCmd || pCmd->m_stick == -1) {
            it.sub_08118f0("joypad-stick-pressed-towards?: %s not found or it doesn't have a stick\n", "");
            r = false;
        } else {
            Unk_JoypadVec2 stick = {0.0f, 0.0f};
            sub_0a457c0(pJoypad, &stick, pCmd->m_stick, 0.35f, 1.0f);
            __m128 right = Unk_QuatAxisX(sub_074a020(0).m_rot.m);
            __m128 up = Unk_QuatAxisY(sub_074a020(0).m_rot.m);
            __m128 dir = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(-stick.x), right),
                                    _mm_mul_ps(_mm_set1_ps(-stick.y), up));
            __m128 targetPos = pTarget->GetLocatorWs().m_pos.m;
            __m128 delta = _mm_sub_ps(targetPos, pRef->GetLocatorWs().m_pos.m);
            __m128 fwd = Unk_QuatAxisZ(sub_074a020(0).m_rot.m);
            __m128 d = UnkV_Dot3(fwd, delta);
            fwd = Unk_QuatAxisZ(sub_074a020(0).m_rot.m);
            __m128 flat = _mm_sub_ps(delta, _mm_mul_ps(fwd, d));
            flat = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), up);
            r = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(flat, dir))) > 0.7f;
            if (g_1648058) {
                pRef->GetLocatorWs();
                pRef->GetLocatorWs();
                sinf(0.397699416f);
                cosf(0.397699416f);
                pRef->GetLocatorWs();
                sinf(-0.397699416f);
                cosf(-0.397699416f);
                pRef->GetLocatorWs();
            }
        }
    }
    return Unk_SV(r);
}

// $script::get-joypad-stick-intensity
// @func 0x00815b50
static Unk_ScriptValue sub_0815b50(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_JoypadVec2 v = sub_0815b80(argc, argv, self);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = sqrtf(v.x * v.x + v.y * v.y);
    return sv;
}

// @func 0x00815b80
// (pad, stick command) -> stick value (dead zone 0.2), {0, 0} on any failure.
Unk_JoypadVec2 sub_0815b80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    StringId32 cmdId = it.NextStringId(g_1520710, g_1520714);
    Unk_JoypadVec2 v;
    if (pad >= 0) {
        Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        const Unk_JoypadCommand* pCmd = sub_0a44e30(pJoypad, cmdId);
        if (pCmd && pCmd->m_stick != -1) {
            v.x = 0.0f;
            v.y = 0.0f;
            sub_0a457c0(pJoypad, &v, pCmd->m_stick, 0.2f, 1.0f);
            return v;
        }
        it.sub_08118f0("joypad-stick-pressed-towards?: %s not found or it doesn't have a stick\n", "");
    }
    v.x = 0.0f;
    v.y = 0.0f;
    return v;
}

// $script::get-joypad-stick-x
// @func 0x00815c80
static Unk_ScriptValue sub_0815c80(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SVFloat(sub_0815b80(argc, argv, self).x);
}

// $script::get-joypad-stick-y
// @func 0x00815ca0
static Unk_ScriptValue sub_0815ca0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SVFloat(sub_0815b80(argc, argv, self).y);
}

// $script::get-joypad-analog-l2
// @func 0x00815cc0
static Unk_ScriptValue sub_0815cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->m_analog[2];
    return Unk_SVFloat(r);
}

// $script::get-joypad-analog-r2
// @func 0x00815d40
static Unk_ScriptValue sub_0815d40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->m_analog[3];
    return Unk_SVFloat(r);
}

// $script::disable-debug-fly
// @func 0x00815dc0
static Unk_ScriptValue sub_0815dc0(int, Unk_ScriptValue*, const void*)
{
    bool def = false;
    sub_0bcb980((bool*)(Unk_GameIfaceRaw() + 0x2e82), &def);
    bool value = true;
    int arg = 0;
    sub_0bca420(0x151b5d2e, (bool*)(Unk_GameIfaceRaw() + 0x2e82), &value, 100, &arg, 1.0f);
    return Unk_SV(0);
}

// $script::get-joypad-accel
// @func 0x00815e30
// New vector (context 0xb, align 16) of the smoothed acceleration; lane 3
// repeats y (as compiled).
static Unk_ScriptValue sub_0815e30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    __m128* pOut = (__m128*)sub_0c81270(0x10, &ctx, 0x10);
    _mm_storeu_ps((float*)pOut, _mm_setzero_ps());
    if (pad >= 0) {
        const Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        float y = pJoypad->m_accelSmooth[1];
        _mm_storeu_ps((float*)pOut, _mm_setr_ps(pJoypad->m_accelSmooth[0], y, pJoypad->m_accelSmooth[2], y));
    }
    return Unk_SVPtr(pOut);
}

// $script::get-joypad-touch-count
// @func 0x00815f00
static Unk_ScriptValue sub_0815f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    U32 r = 0;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->m_touchCount;
    return Unk_SV(r);
}

// $script::get-joypad-touch-id
// @func 0x00815f80
// (pad, touch index = -1) -> touch id, -1 when absent.
static Unk_ScriptValue sub_0815f80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    I32 index = it.sub_08119f0(-1, g_1520714);
    I64 r = -1;
    if (pad >= 0) {
        const Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        if (index >= 0 && index < pJoypad->m_touchCount)
            r = pJoypad->m_touchId[index];
        else
            it.sub_08118f0("get-joypad-touch-id: Touch index '%d' out of range\n", index);
    }
    return Unk_SV((U64)r);
}

// $script::get-joypad-touch-x
// @func 0x00816050
static Unk_ScriptValue sub_0816050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    I32 index = it.sub_08119f0(-1, g_1520714);
    float r = 0.0f;
    if (pad >= 0) {
        const Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        if (index >= 0 && index < pJoypad->m_touchCount) {
            r = pJoypad->m_touchX[index];
        } else {
            it.sub_08118f0("get-joypad-touch-x: Touch index '%d' out of range\n", index);
            r = 0.0f;
        }
    }
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::get-joypad-touch-y
// @func 0x00816120
static Unk_ScriptValue sub_0816120(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    I32 index = it.sub_08119f0(-1, g_1520714);
    float r = 0.0f;
    if (pad >= 0) {
        const Unk_Joypad* pJoypad = Unk_JoypadAt(pad);
        if (index >= 0 && index < pJoypad->m_touchCount) {
            r = pJoypad->m_touchY[index];
        } else {
            it.sub_08118f0("get-joypad-touch-y: Touch index '%d' out of range\n", index);
            r = 0.0f;
        }
    }
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::get-joypad-angular-x
// @func 0x008161f0
static Unk_ScriptValue sub_08161f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->field_58[0];
    return Unk_SVFloat(r);
}

// $script::get-joypad-angular-y
// @func 0x00816270
static Unk_ScriptValue sub_0816270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->field_58[1];
    return Unk_SVFloat(r);
}

// $script::get-joypad-angular-z
// @func 0x008162f0
static Unk_ScriptValue sub_08162f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->field_58[2];
    return Unk_SVFloat(r);
}

// $script::get-joypad-orientation
// @func 0x00816370
// New quaternion (context 0xb, align 16) of the pad; without a pad the constant
// at g_1647cb0+0x80 (UNRESOLVED: identity [I]).
static Unk_ScriptValue sub_0816370(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I64 pad = it.sub_0811b10(g_1520710, g_1520714);
    void* r;
    if (pad >= 0) {
        U8* joypads = (U8*)g_1524a70.field_18;
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        __m128* pOut = (__m128*)sub_0c81270(0x10, &ctx, 0x10);
        _mm_storeu_ps((float*)pOut, _mm_loadu_ps(((Unk_Joypad*)(joypads + pad * 0x310 + 0x830))->field_70));
        r = pOut;
    } else {
        r = g_1647cb0 + 0x80;
    }
    return Unk_SVPtr(r);
}

// $script::set-joypad-light-bar
// @func 0x00816430
// (pad, r, g, b): each channel clamped to [0, 255]; request priority 1000.
static Unk_ScriptValue sub_0816430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    I32 red = (I32)it.sub_0811a10(0, g_1520714);
    if (red < 0)
        red = 0;
    I32 green = (I32)it.sub_0811a10(0, g_1520714);
    if (green < 0)
        green = 0;
    I32 blue = (I32)it.sub_0811a10(0, g_1520714);
    if (blue < 0)
        blue = 0;
    if (pad >= 0) {
        if (blue >= 0x100)
            blue = 0xff;
        if (green >= 0x100)
            green = 0xff;
        if (red >= 0x100)
            red = 0xff;
        sub_0a4d160(pad, (uint8_t)red, (uint8_t)green, (uint8_t)blue, 1000);
    }
    return Unk_SV(0);
}

// $script::set-joypad-rumble
// @func 0x00816520
// (pad, strength 0, strength 1): both clamped to [0, 1] and applied as frame
// overrides (owner 0x1465dfc1, priority 0xa0) when g_1520750 is set.  The pad is
// read and ignored (as compiled).
static Unk_ScriptValue sub_0816520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    it.sub_0811b10(g_1520710, g_1520714);
    float a = it.NextFloat(0.0f, g_1520714);
    a = a > 0.0f ? a : 0.0f;
    a = a < 1.0f ? a : 1.0f;
    float b = it.NextFloat(0.0f, g_1520714);
    b = b > 0.0f ? b : 0.0f;
    b = b < 1.0f ? b : 1.0f;
    if (g_1520750) {
        bool bdef = false;
        sub_0bcb980((bool*)(Unk_GameIfaceRaw() + 0x31b9), &bdef);
        float fdef0 = 0.0f;
        sub_0bcbaa0((float*)(Unk_GameIfaceRaw() + 0x31bc), &fdef0);
        float fdef1 = 0.0f;
        sub_0bcbaa0((float*)(Unk_GameIfaceRaw() + 0x31c0), &fdef1);
        bool on = true;
        Nsf_SettingArg arg0;
        arg0.m_value = 0;
        sub_0bca420(0x1465dfc1, (bool*)(Unk_GameIfaceRaw() + 0x31b9), &on, 0xa0, &arg0.m_value, 1.0f);
        Nsf_SettingArg arg1;
        arg1.m_value = 0;
        sub_0bca690(0x1465dfc1, (float*)(Unk_GameIfaceRaw() + 0x31bc), &a, 0xa0, &arg1.m_value, 1.0f);
        Nsf_SettingArg arg2;
        arg2.m_value = 0;
        sub_0bca690(0x1465dfc1, (float*)(Unk_GameIfaceRaw() + 0x31c0), &b, 0xa0, &arg2.m_value, 1.0f);
    }
    return Unk_SV(0);
}

// $script::get-joypad-roll-angle
// @func 0x008166c0
static Unk_ScriptValue sub_08166c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->field_a4;
    return Unk_SVFloat(r);
}

// $script::get-joypad-pitch-angle
// @func 0x00816740
static Unk_ScriptValue sub_0816740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 pad = it.sub_0811b10(g_1520710, g_1520714);
    float r = 0.0f;
    if (pad >= 0)
        r = Unk_JoypadAt(pad)->field_a8;
    return Unk_SVFloat(r);
}

// $script::levels-fully-spawned-ignore-player?
// @func 0x008167c0
// (level names...): every named level (after the g_1644c70 remap) exists and is
// fully spawned; false without arguments.
Unk_ScriptValue sub_08167c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (argc != 0) {
        U32 i = 0;
        do {
            Nsf_IdSlot id;
            id.m_id = it.NextStringId(g_1520710, g_1647b98);
            if (g_1644c70) {
                U64 arg = 0;
                g_1644c70->vf_30(&id.m_id, &arg);
            }
            void* pLevel = sub_079f680(g_1524a70.field_48, id.m_id);
            if (!pLevel || !sub_079a090(pLevel))
                return Unk_SV(0);
            i++;
        } while (i < (U32)argc);
    }
    return Unk_SV(argc > 0);
}

// $script::levels-fully-spawned?
// @func 0x008168a0
// As levels-fully-spawned-ignore-player?, false until the player exists and has
// a state.
static Unk_ScriptValue sub_08168a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    U8* pPlayer = Unk_GamePlayer();
    if (pPlayer && sub_0a7dd80((Process*)pPlayer))
        return sub_08167c0(argc, argv, self);
    return Unk_SV(0);
}

// @func 0x00816900
// Shared body of kill-entity (stopCaller = true): kills the process (optional
// argument), stops its state-script instance ("kill-entity or terminate") and
// marks its spawner killed (flag 4).  When the instance is the calling script and
// stopCaller is set, the calling script is stopped first.
Unk_ScriptValue sub_0816900(int argc, Unk_ScriptValue* argv, const void* self, bool stopCaller)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    bool r = false;
    if (p) {
        SsInstance* pInst = (SsInstance*)sub_0764c10(p);
        if (pInst) {
            U8* pRegion = *(U8**)((U8*)pInst + 0x50);
            if (pRegion)
                **(U32**)(pRegion + 0x10) |= 0x40000000;
            if (pInst == sub_07624b0(sub_0761c10(), -1) && stopCaller)
                sub_0bbd5b0(argv);
            sub_07643b0(pInst, "kill-entity or terminate");
        }
        U8* pSpawner = (U8*)p->vf_138();
        if (pSpawner)
            pSpawner[0x50] |= 4;
        sub_0a7f5b0(p);
        r = true;
    }
    return Unk_SV(r);
}

// $script::kill-entity
// @func 0x008169f0
static Unk_ScriptValue sub_08169f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return sub_0816900(argc, argv, self, true);
}

// $script::kill-all-attachables
// @func 0x00816a00
// Sends message 0x9cd64d13 to every process under the attach and sub-attach trees.
Unk_ScriptValue sub_0816a00(int, Unk_ScriptValue*, const void*)
{
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_f8, sub_0816a50, NULL);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_108, sub_0816a50, NULL);
    return Unk_SV(0);
}

// @func 0x00816a50
// Process-walk callback of kill-all-attachables.  UNRESOLVED: message name.
bool sub_0816a50(Process* p, void*)
{
    Unk_ProcessHandleRec* rec = NULL;
    U32 pid = 0;
    if (p) {
        rec = p->m_pHandle;
        pid = p->field_8c;
    }
    Unk_BoxedValue e0, e1, e2, e3, r;
    Unk_BoxClear(&e0);
    Unk_BoxClear(&e1);
    Unk_BoxClear(&e2);
    Unk_BoxClear(&e3);
    sub_0a71ca0(&r, NULL, 0, 0x9cd64d13, rec, pid, &e0, &e1, &e2, &e3);
    return true;
}

// $script::entity-exists?
// @func 0x00816af0
static Unk_ScriptValue sub_0816af0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    return Unk_SV(p != NULL);
}

// $script::entity-name
// @func 0x00816b60
// Name id (+0x28) of the object.
static Unk_ScriptValue sub_0816b60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U8* p = (U8*)it.sub_0812560(g_1647b94, g_1520714);
    U32 r = 0;
    if (p)
        r = *(U32*)(p + 0x28);
    return Unk_SV(r);
}

// $script::get-art-group
// @func 0x00816bd0
// Game-object slot +0x260.  [V]
static Unk_ScriptValue sub_0816bd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U32 r = 0;
    if (pObj)
        r = Unk_VCall<U32>(pObj, 0x260);
    return Unk_SV(r);
}

// $script::get-object-skeleton
// @func 0x00816c40
static Unk_ScriptValue sub_0816c40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U32 r = 0;
    if (pObj)
        r = sub_0bee150(Unk_VCall<U32>(pObj, 0x260));
    return Unk_SV(r);
}

// $script::get-object-id
// @func 0x00816cc0
static Unk_ScriptValue sub_0816cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    U32 r = 0;
    if (p)
        r = p->vf_d0();
    return Unk_SV(r);
}

// $script::select-object
// @func 0x00816d30
// (object, clear = true): adds the object's snapshot user id to the selection
// (sub_0a73e90), clearing it first.
static Unk_ScriptValue sub_0816d30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    bool clear = it.sub_08119d0(true, g_1520714);
    bool r = false;
    if (p) {
        if (clear)
            sub_0a73e90()->sub_0beadc0();
        StringIdSelection* pSel = sub_0a73e90();
        r = true;
        Unk_ProcessHandleRec* rec = p->m_pHandle;
        U32 pid = p->field_8c;
        if (rec && pid) {
            Process* q = rec->m_pProcess;
            if (q && q->field_8c == pid) {
                sub_0a73a90((const ProcessSnapshot*)q->field_80);
                void* pClass = sub_0a73930();
                ProcessSnapshot* pSnap = (ProcessSnapshot*)q->field_80;
                if (!Unk_TypeRecordIsA(pSnap->m_pTypeRecord, pClass))
                    pSnap = NULL;
                pSel->sub_0beab90(pSnap->field_20);
                r = true;
            }
        }
    }
    return Unk_SV(r);
}

// $script::get-object-spawner
// @func 0x00816e50
static Unk_ScriptValue sub_0816e50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    U64 r = 0;
    if (p)
        r = p->vf_138();
    return Unk_SV(r);
}

// $script::get-spawner
// @func 0x00816ec0
static Unk_ScriptValue sub_0816ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = it.sub_0812490(g_1520710, g_1520714);
    return Unk_SVPtr(pSpawner);
}

// $script::spawner-exists?
// @func 0x00816f20
static Unk_ScriptValue sub_0816f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = it.sub_0812490(g_1647b94, g_1520714);
    return Unk_SV(pSpawner != NULL);
}

// $script::get-spawner-level
// @func 0x00816f90
// Name id of the spawner's level (EntitySpawner +0x58 -> Level +0x74).
static Unk_ScriptValue sub_0816f90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U8* pSpawner = (U8*)it.sub_0812490(g_1647b94, g_1520714);
    U32 r = 0;
    if (pSpawner) {
        U8* pLevel = *(U8**)(pSpawner + 0x58);
        r = 0;
        if (pLevel)
            r = *(U32*)(pLevel + 0x74);
    }
    return Unk_SV(r);
}

// $script::get-spawner-type
// @func 0x00817000
// Process type (+0x40) of the spawner; the id 0xcde4b742 (peeked, not consumed)
// answers 0xa5a63e9b.  UNRESOLVED: the strings behind both ids.
static Unk_ScriptValue sub_0817000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 r = 0xa5a63e9b;
    if (it.sub_0811a90(0, g_1647b98) != 0xcde4b742) {
        U8* pSpawner = (U8*)it.sub_0812490(g_1647b94, g_1520714);
        r = 0;
        if (pSpawner)
            r = *(U32*)(pSpawner + 0x40);
    }
    return Unk_SV(r);
}

// $script::audio-clear-gas-mask-flag
// @func 0x00817090
// Game-object slot +0x400.  [V]
static Unk_ScriptValue sub_0817090(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj)
        Unk_VCall<void>(pObj, 0x400);
    return Unk_SV(0);
}

// $script::audio-set-gas-mask-flag
// @func 0x00817100
// Game-object slot +0x3f8.  [V]
static Unk_ScriptValue sub_0817100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj)
        Unk_VCall<void>(pObj, 0x3f8);
    return Unk_SV(0);
}

// $script::object-contains-mesh?
// @func 0x00817170
static Unk_ScriptValue sub_0817170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 meshId = it.NextStringId(g_1520710, g_1520714);
    if (pObj && sub_07e0050(pObj) && sub_0acf660(sub_07e0050(pObj), meshId))
        return Unk_SV(true);
    return Unk_SV(false);
}

// $script::object-spawned?
// @func 0x00817220
static Unk_ScriptValue sub_0817220(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    return Unk_SV(p != NULL);
}

// $script::rename-object
// @func 0x00817290
// (object, new name id).  The log's second %s is the compiled-out id name "".
static Unk_ScriptValue sub_0817290(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    bool r = false;
    if (p) {
        StringId32 id = it.NextStringId(g_1520710, g_1520714);
        sub_0776450(&g_1642b90, 1, "rename-object '%s' -> '%s'", p->vf_30(), "");
        sub_0a802f0(p, id);
        r = true;
    }
    return Unk_SV(r);
}

// $script::get-object-state
// @func 0x00817350
// (object, quiet = false): id of the object's current state, 0 when absent.
static Unk_ScriptValue sub_0817350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    U32 r;
    if (p) {
        r = sub_0a7f240(p);
    } else {
        r = 0;
        if (!it.sub_08119d0(false, g_1520714)) {
            it.sub_08118f0("get-object-state: Object '%s' not found\n", "");
            r = 0;
        }
    }
    return Unk_SV(r);
}

// $script::get-self-id
// @func 0x00817400
// User id of the process named 0xffb75566 ("self" [I]).
static Unk_ScriptValue sub_0817400(int, Unk_ScriptValue*, const void*)
{
    Process* p = sub_0a7a3d0(&g_1769bb0, 0xffb75566);
    U32 r = 0;
    if (p)
        r = p->field_a8;
    return Unk_SV(r);
}

// $script::levels-info->string
// @func 0x00817430
// "((level (name N) (nav-mesh-count n) (region-count n) (spawner-count n)) ...)"
// in a new 0x1000-byte buffer (context 0xb).
static Unk_ScriptValue sub_0817430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    char* buf = (char*)sub_0c811e0(0x1000, &ctx);
    if (it.sub_0811990(buf)) {
        Unk_TextRing ring;
        sub_0c852e0(&ring, "temp", buf, 0x1000);
        sub_0c85360(&ring, "(");
        Unk_LevelMgr* pMgr = g_1524a70.field_48;
        U8* mgr = (U8*)pMgr;
        if (*(U32*)(mgr + 0x48)) {
            U8** ppLevel = *(U8***)(mgr + 0x50);
            do {
                U8* pLevel = *ppLevel;
                U64 regions = 0;
                U8* pRegionTable = *(U8**)(pLevel + 0x1a0);
                if (pRegionTable) {
                    const U64* pRegions = (const U64*)(pRegionTable + 8);   // NULL-terminated
                    while (pRegions[regions])
                        regions++;
                }
                U32 spawners = 0;
                U8* pGroup = *(U8**)(pLevel + 0x198);
                if (pGroup)
                    spawners = *(U32*)(pGroup + 0x10);
                ring.vtbl->vf_28(&ring, "(level (name %s)", (const char*)(pLevel + 0x34));
                const I32* pNav = *(const I32**)(pLevel + 0x2c0);
                if (pNav)
                    ring.vtbl->vf_28(&ring, " (nav-mesh-count %d)", *pNav);
                if ((U32)regions)
                    ring.vtbl->vf_28(&ring, " (region-count %d)", (U32)regions);
                if (spawners)
                    ring.vtbl->vf_28(&ring, " (spawner-count %d)", spawners);
                sub_0c85360(&ring, ")");
                ppLevel++;   // the end is count + array: the count is loaded first [V]
                if (ppLevel != *(U32*)(mgr + 0x48) + *(U8***)(mgr + 0x50))
                    sub_0c85360(&ring, " ");
            } while (ppLevel != *(U32*)(mgr + 0x48) + *(U8***)(mgr + 0x50));
        }
        sub_0c85360(&ring, ")");
        Unk_TextRingTerminate(&ring, buf);
        sub_0c85320(&ring);
    }
    return Unk_SVPtr(buf);
}

// $script::is-level-loaded?
// @func 0x00817660
static Unk_ScriptValue sub_0817660(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Nsf_IdSlot id;
    id.m_id = it.NextStringId(g_1520710, g_1647b98);
    if (g_1644c70) {
        U64 arg = 0;
        g_1644c70->vf_30(&id.m_id, &arg);
    }
    return Unk_SV(sub_07a0370(g_1524a70.field_48, id.m_id));
}

// $script::is-level-fully-spawned?
// @func 0x00817700
static Unk_ScriptValue sub_0817700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Nsf_IdSlot id;
    id.m_id = it.NextStringId(g_1520710, g_1647b98);
    if (g_1644c70) {
        U64 arg = 0;
        g_1644c70->vf_30(&id.m_id, &arg);
    }
    return Unk_SV(sub_07a03b0(g_1524a70.field_48, id.m_id));
}

// $script::entity-info->string
// @func 0x008177a0
// Spawner dump (sub_07972d0) in a new 0x400-byte buffer (context 0xb).
static Unk_ScriptValue sub_08177a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    char* buf = (char*)sub_0c811e0(0x400, &ctx);
    if (it.sub_0811990(buf)) {
        Unk_TextRing ring;
        sub_0c852e0(&ring, "temp", buf, 0x400);
        if (pSpawner) {
            sub_07972d0(pSpawner, (Unk_DebugPrinter*)&ring);
            Unk_TextRingTerminate(&ring, buf);
        }
        sub_0c85320(&ring);
    }
    return Unk_SVPtr(buf);
}

// $script::state-script->string
// @func 0x00817880
// Description of the object's state-script instance in a new 0x1000-byte
// buffer (context 0xb); "()" without one.
static Unk_ScriptValue sub_0817880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    const char* r = "()";
    if (p) {
        SsInstance* pInst = (SsInstance*)sub_0764c10(p);
        if (pInst) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0xb;
            char* buf = (char*)sub_0c811e0(0x1000, &ctx);
            if (it.sub_0811990(buf)) {
                Unk_TextRing ring;
                sub_0c852e0(&ring, "temp", buf, 0x1000);
                sub_095b7d0(pInst, &ring, 0);
                Unk_TextRingTerminate(&ring, buf);
                sub_0c85320(&ring);
                r = buf;
            }
        }
    }
    return Unk_SVPtr(r);
}

// $script::state-script-list
// @func 0x00817980
// "(id id ...)" of every state-script instance, new 0x1000-byte buffer (context 8).
static Unk_ScriptValue sub_0817980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    char* buf = (char*)sub_0c811e0(0x1000, &ctx);
    if (it.sub_0811990(buf)) {
        Unk_TextRing ring;
        sub_0c852e0(&ring, "temp", buf, 0x1000);
        sub_0c85360(&ring, "(");
        sub_0777980(&g_1642b90, sub_0817a60, &ring);
        sub_0c85360(&ring, ")");
        Unk_TextRingTerminate(&ring, buf);
        sub_0c85320(&ring);
    }
    return Unk_SVPtr(buf);
}

// @func 0x00817a60
// state-script-list callback: prints the instance's script id (+0x20).
void sub_0817a60(SsInstance* p, void* pData)
{
    Unk_TextRing* ring = (Unk_TextRing*)pData;
    ring->vtbl->vf_28(ring, "%d ", *(U32*)((U8*)p + 0x20));
}

// $script::module-list
// @func 0x00817a80
// "(name name ...)" of the loaded script modules, new 0x4000-byte buffer
// (context 8).  No argument iterator.
static Unk_ScriptValue sub_0817a80(int, Unk_ScriptValue*, const void*)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    char* buf = (char*)sub_0c811e0(0x4000, &ctx);
    Unk_TextRing ring;
    sub_0c852e0(&ring, "temp", buf, 0x4000);
    sub_0c85360(&ring, "(");
    U8* pHead = g_1a7f080 + 0xe0;
    for (U8* pNode = *(U8**)(g_1a7f080 + 0xe8); pNode != pHead; pNode = *(U8**)(pNode + 8))
        ring.vtbl->vf_28(&ring, "%s ", *(const char**)(pNode + 0x20));
    sub_0c85360(&ring, ")");
    Unk_TextRingTerminate(&ring, buf);
    sub_0c85320(&ring);
    return Unk_SVPtr(buf);
}

// @func 0x00817b80
// Spawn the spawner `id` (at pFrame when given).  An already spawned process is
// only moved to pFrame (type g_1645df0) unless the spawner has flag 0x1000.
// clearKilled clears flag 4 first.  With `wait` the calling track waits a frame
// and the calling script is suspended.  Returns the user id of the new process.
U64 sub_0817b80(ScriptArgIterator* it, StringId32 id, const BoundFrame* pFrame, bool wait, bool clearKilled)
{
    if (!id)
        return 0;
    U8* pSpawner = (U8*)sub_07a0730(g_1524a70.field_48, id);
    if (!pSpawner || (*(U16*)(pSpawner + 0x50) & 8))
        return 0;
    Process* p = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(pSpawner + 0x30), *(U32*)(pSpawner + 0x38));
    if (p && !(*(U16*)(pSpawner + 0x50) & 0x1000)) {
        if (pFrame && Unk_TypeRecordIsA(p->field_38, g_1645df0)) {
            Locator loc = ((BoundFrame*)pFrame)->GetLocatorWs();
            sub_07cdd90(p, &loc);
        }
        return 0;
    }
    const Locator* pLoc = NULL;
    Locator loc;
    if (pFrame) {
        loc = ((BoundFrame*)pFrame)->GetLocatorWs();
        pLoc = &loc;
    }
    if (clearKilled)
        pSpawner[0x50] &= 0xfb;
    if (!sub_0796530((EntitySpawner*)pSpawner, NULL, pLoc, 0, 0, 0xffffffff))
        return 0;
    U32 r = 0;   // returned zero-extended to 64 bits (callers use all of rax, 0x817e7e) [V]
    Process* q = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(pSpawner + 0x30), *(U32*)(pSpawner + 0x38));
    if (q)
        r = q->field_a8;
    if (sub_0761d60()) {
        void* pGroup = sub_0762560(sub_0761c10(), -1);
        void* pTrack = sub_0762610(sub_0761c10(), -1);
        if (pGroup && pTrack && wait) {
            sub_07703b0(pTrack, pGroup);
            sub_0bbd5a0(it->m_argv);
        }
    }
    return r;
}

// $script::spawn-entity
// @func 0x00817e10
// (spawner name, clear killed = false) -> user id.
static Unk_ScriptValue sub_0817e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool clearKilled = it.sub_08119d0(false, g_1520714);
    return Unk_SV(sub_0817b80(&it, id, NULL, false, clearKilled));
}

// $script::spawn-entity-at
// @func 0x00817ea0
static Unk_ScriptValue sub_0817ea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    bool clearKilled = it.sub_08119d0(false, g_1520714);
    return Unk_SV(sub_0817b80(&it, id, pFrame, false, clearKilled));
}

// $script::wait-spawn-entity
// @func 0x00817f40
static Unk_ScriptValue sub_0817f40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool clearKilled = it.sub_08119d0(false, g_1520714);
    return Unk_SV(sub_0817b80(&it, id, NULL, true, clearKilled));
}

// $script::wait-spawn-entity-at
// @func 0x00817fd0
static Unk_ScriptValue sub_0817fd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    bool clearKilled = it.sub_08119d0(false, g_1520714);
    return Unk_SV(sub_0817b80(&it, id, pFrame, true, clearKilled));
}

// $script::spawn-entity-type
// @func 0x00818080
// Spawns every spawner (all levels) whose process type is the argument.
static Unk_ScriptValue sub_0818080(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 type = it.NextStringId(g_1520710, g_1520714);
    bool clearKilled = it.sub_08119d0(false, g_1520714);
    U8* mgr = (U8*)g_1524a70.field_48;
    U32 numLevels = *(U32*)(mgr + 0x48);
    if (numLevels) {
        U8** ppLevels = *(U8***)(mgr + 0x50);
        for (U8** pp = ppLevels; pp != ppLevels + numLevels; pp++) {
            U8* pGroup = *(U8**)(*pp + 0x198);
            if (pGroup && *(I32*)(pGroup + 0x10)) {
                I32 count = *(I32*)(pGroup + 0x10);
                U8** ppSpawners = *(U8***)(pGroup + 8);
                for (U8** ps = ppSpawners; ps != ppSpawners + count; ps++) {
                    if (type == *(U32*)(*ps + 0x40)) {
                        sub_0817b80(&it, *(U32*)(*ps + 0x28), NULL, false, clearKilled);
                        ppSpawners = *(U8***)(pGroup + 8);
                        count = *(I32*)(pGroup + 0x10);
                    }
                }
                numLevels = *(U32*)(mgr + 0x48);
                ppLevels = *(U8***)(mgr + 0x50);
            }
        }
    }
    return Unk_SV(1);
}

// $script::entity-auto-spawn-once
// @func 0x008181b0
static Unk_ScriptValue sub_08181b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    bool r = false;
    if (pSpawner) {
        sub_0797720(pSpawner);
        r = true;
    }
    return Unk_SV(r);
}

// $script::swap-entity
// @func 0x00818220
// (object, spawner): spawns the (not yet spawned) spawner and, when the new
// process has an attach object, kills the old object and marks its spawner killed.
static Unk_ScriptValue sub_0818220(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U8* pSpawner = (U8*)it.sub_0812490(g_1520710, g_1520714);
    if (!pObj || !pSpawner)
        return Unk_SV(0);
    if (!Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(pSpawner + 0x30), *(U32*)(pSpawner + 0x38))
        && !(*(U16*)(pSpawner + 0x50) & 8)
        && sub_0796530((EntitySpawner*)pSpawner, NULL, NULL, 0, 0, 0xffffffff)) {
        Process* q = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)(pSpawner + 0x30));
        if (sub_07dbfd0(q)) {
            U8* pOldSpawner = (U8*)pObj->vf_138();
            if (pOldSpawner)
                pOldSpawner[0x50] |= 4;
            sub_0a7f5b0(pObj);
            return Unk_SV(1);
        }
    }
    it.sub_08118f0("swap-entity: FAILED to spawn %s\n", *(const char**)(pSpawner + 0x20));
    return Unk_SV(0);
}

// $script::set-visible
// @func 0x00818410
static Unk_ScriptValue sub_0818410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool visible = it.sub_08119d0(false, g_1520714);
    if (pObj) {
        sub_0776450(&g_1642b90, 1, "set-visible: Making '%s' %s", pObj->vf_30(),
                    visible ? "visible" : "invisible");
        if (visible)
            Unk_SendEmptyEvent(0x223e0be4, pObj->m_pHandle, pObj->field_8c);
        else
            Unk_SendEmptyEvent(0x2d7f5d3e, pObj->m_pHandle, pObj->field_8c);
    }
    return Unk_SV(0);
}

// $script::set-mesh-visible
// @func 0x00818600
static Unk_ScriptValue sub_0818600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 meshId = it.NextStringId(g_1520710, g_1520714);
    bool visible = it.sub_08119d0(false, g_1520714);
    if (pObj && sub_07dcc00(pObj)) {
        // The mesh name is "" (id -> string lookup compiled out).  [V]
        sub_0776450(&g_1642b90, 1, "set-mesh-visible: Making mesh '%s' on object '%s' %svisible",
                    "", pObj->vf_30(), visible ? "" : "in");
        void* pDraw = sub_07e0050(pObj);
        if (visible)
            sub_0acfe00(pDraw, meshId, -1);
        else
            sub_0acf9a0(pDraw, meshId, -1);
    }
    return Unk_SV(0);
}

// $script::sticky-spawner
// @func 0x00818700
static Unk_ScriptValue sub_0818700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    if (pSpawner) {
        Process* p = Unk_SpawnerProcess(pSpawner);
        if (p)
            Unk_SendEmptyEvent(0x3e68f7d8, p->m_pHandle, p->field_8c);
        else
            Unk_SendEmptyEvent(0x3e68f7d8, NULL, 0);
    }
    return Unk_SV(0);
}

// $script::unsticky-spawner
// @func 0x00818880
static Unk_ScriptValue sub_0818880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    if (pSpawner) {
        Process* p = Unk_SpawnerProcess(pSpawner);
        if (p)
            Unk_SendEmptyEvent(0x2246196e, p->m_pHandle, p->field_8c);
        else
            Unk_SendEmptyEvent(0x2246196e, NULL, 0);
    }
    return Unk_SV(0);
}

// $script::disable-background-edges-in-region
// @func 0x00818a00
static Unk_ScriptValue sub_0818a00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_0807480(pRegion);   // result unused [V]
        sub_06e4270(pRegion, &hits, NULL, &other, true);
        for (U64 i = 0; i < other.m_count; ++i)
            sub_06ed3b0(other.m_pData[i]);
        for (U64 i = 0; i < hits.m_count; ++i) {
            Unk_FeatureEdge* pEdge = (Unk_FeatureEdge*)hits.m_pData[i].m_pEdge;
            pEdge->m_flags |= 0x200;
            pEdge->field_3c |= 0x200;
        }
    } else {
        it.sub_08118f0("disable-edges-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::enable-background-edges-in-region
// @func 0x00818b80
static Unk_ScriptValue sub_0818b80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_0807480(pRegion);   // result unused [V]
        sub_06e4270(pRegion, &hits, NULL, &other, true);
        for (U64 i = 0; i < hits.m_count; ++i) {
            Unk_FeatureEdge* pEdge = (Unk_FeatureEdge*)hits.m_pData[i].m_pEdge;
            pEdge->m_flags &= ~0x200;
            pEdge->field_3c &= ~0x200;
        }
    } else {
        it.sub_08118f0("enable-edges-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::disable-foreground-edges-in-region
// @func 0x00818cc0
static Unk_ScriptValue sub_0818cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        __m128 c = Unk_RegionCenterWs(pRegion);
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e3960 query;
        query.field_24 = 0;
        query.field_28 = 0;
        query.field_00 = 0;
        query.field_20 = 0;
        sub_06e3960(&query, 0x400);
        sub_06e3d60(&query, Unk_Vec4(c), Unk_Vec4(UnkV_Splat3(c)));
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_06e4270(pRegion, &hits, &query, &other, false);
        for (U64 i = 0; i < other.m_count; ++i)
            sub_06ed3b0(other.m_pData[i]);
        for (U64 i = 0; i < hits.m_count; ++i) {
            Unk_FeatureEdge* pEdge = (Unk_FeatureEdge*)hits.m_pData[i].m_pEdge;
            pEdge->m_flags |= 0x200;
            pEdge->field_3c |= 0x200;
        }
    } else {
        it.sub_08118f0("disable-edges-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::enable-foreground-edges-in-region
// @func 0x00818f40
static Unk_ScriptValue sub_0818f40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        __m128 c = Unk_RegionCenterWs(pRegion);
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e3960 query;
        query.field_24 = 0;
        query.field_28 = 0;
        query.field_00 = 0;
        query.field_20 = 0;
        sub_06e3960(&query, 0x400);
        sub_06e3d60(&query, Unk_Vec4(c), Unk_Vec4(UnkV_Splat3(c)));
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_06e4270(pRegion, &hits, &query, &other, false);
        for (U64 i = 0; i < hits.m_count; ++i) {
            Unk_FeatureEdge* pEdge = (Unk_FeatureEdge*)hits.m_pData[i].m_pEdge;
            pEdge->m_flags &= ~0x200;
            pEdge->field_3c &= ~0x200;
        }
    } else {
        it.sub_08118f0("enable-edges-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::disable-background-covers-in-region
// @func 0x00819190
static Unk_ScriptValue sub_0819190(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_0807480(pRegion);   // result unused [V]
        sub_06e4580(pRegion, &hits, NULL, &other);
        for (U64 i = 0; i < other.m_count; ++i)
            sub_06ed3b0(other.m_pData[i]);
        for (U64 i = 0; i < hits.m_count; ++i)
            *(U16*)(hits.m_pData[i].m_pCover + 0x24) |= 0x80;
    } else {
        it.sub_08118f0("disable-covers-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::enable-background-covers-in-region
// @func 0x008192f0
static Unk_ScriptValue sub_08192f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_0807480(pRegion);   // result unused [V]
        sub_06e4580(pRegion, &hits, NULL, &other);
        for (U64 i = 0; i < hits.m_count; ++i)
            *(U16*)(hits.m_pData[i].m_pCover + 0x24) &= 0xff7f;
    } else {
        it.sub_08118f0("enable-covers-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::disable-foreground-covers-in-region
// @func 0x00819420
static Unk_ScriptValue sub_0819420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        __m128 c = Unk_RegionCenterWs(pRegion);
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e3960 query;
        query.field_24 = 0;
        query.field_28 = 0;
        query.field_00 = 0;
        query.field_20 = 0;
        sub_06e3960(&query, 0x400);
        sub_06e3d60(&query, Unk_Vec4(c), Unk_Vec4(UnkV_Splat3(c)));
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_06e4580(pRegion, &hits, &query, &other);
        for (U64 i = 0; i < other.m_count; ++i)
            sub_06ed3b0(other.m_pData[i]);
        for (U64 i = 0; i < hits.m_count; ++i)
            *(U16*)(hits.m_pData[i].m_pCover + 0x24) |= 0x80;
    } else {
        it.sub_08118f0("disable-covers-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::reset-animation-stream-phase
// @func 0x008196a0
static Unk_ScriptValue sub_08196a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    // No NULL checks.  [V]
    sub_09ba2d0(sub_09f99e0(sub_07dcc00(pObj), id), id);
    return Unk_SV(0);
}

// $script::enable-foreground-covers-in-region
// @func 0x00819740
static Unk_ScriptValue sub_0819740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, id);
    if (pRegion) {
        __m128 c = Unk_RegionCenterWs(pRegion);
        ScopedTempAllocator alloc("", 0, "");
        Unk_06e3960 query;
        query.field_24 = 0;
        query.field_28 = 0;
        query.field_00 = 0;
        query.field_20 = 0;
        sub_06e3960(&query, 0x400);
        sub_06e3d60(&query, Unk_Vec4(c), Unk_Vec4(UnkV_Splat3(c)));
        Unk_06e4270List hits;
        hits.m_count = 0;
        hits.m_capacity = 0x400;
        hits.m_pData = new Unk_06e4270[0x400];
        Unk_06ed3b0List other;
        other.m_count = 0;
        other.m_capacity = 0x64;
        other.m_pData = new void*[0x64];
        sub_06e4580(pRegion, &hits, &query, &other);
        for (U64 i = 0; i < hits.m_count; ++i)
            *(U16*)(hits.m_pData[i].m_pCover + 0x24) &= 0xff7f;
    } else {
        it.sub_08118f0("enable-covers-in-region: unknown region %s\n", "");
    }
    return Unk_SV(0);
}

// $script::get-locator-position
// @func 0x00819990
static Unk_ScriptValue sub_0819990(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    void* pResult = NULL;
    if (pFrame) {
        float* p = (float*)Unk_ScriptTempAlloc(0x10);
        _mm_storeu_ps(p, Unk_FramePosWs(pFrame).m);
        pResult = it.sub_0811990(p) ? p : NULL;
    }
    return Unk_SVPtr(pResult);
}

// $script::get-locator-rotation
// @func 0x00819a50
static Unk_ScriptValue sub_0819a50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    void* pResult = NULL;
    if (pFrame) {
        float* p = (float*)Unk_ScriptTempAlloc(0x10);
        _mm_storeu_ps(p, Unk_FrameRotWs(pFrame).m);
        pResult = it.sub_0811990(p) ? p : NULL;
    }
    return Unk_SVPtr(pResult);
}

// $script::set-locator-position
// @func 0x00819b10
static Unk_ScriptValue sub_0819b10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pPos = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    if (pFrame && pPos)
        pFrame->sub_0a7c000(*pPos);
    return Unk_SVPtr(pFrame);   // the frame, even when the position is missing [V]
}

// $script::set-locator-rotation
// @func 0x00819ba0
static Unk_ScriptValue sub_0819ba0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pRot = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    if (pFrame && pRot)
        pFrame->sub_0a7c0a0(*pRot);
    return Unk_SVPtr(pFrame);
}

// $script::get-spawner-position
// @func 0x00819c30
static Unk_ScriptValue sub_0819c30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    if (pSpawner) {
        float* p = (float*)Unk_ScriptAlloc(0x10);
        _mm_storeu_ps(p, sub_0795d20(pSpawner).m_pos.m);
        if (it.sub_0811990(p))
            return Unk_SVPtr(p);
    }
    return Unk_SVPtr(g_1647cb0 + 0x70);
}

// $script::get-locator-distance
// @func 0x00819cf0
static Unk_ScriptValue sub_0819cf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pA = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pB = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_ScriptValue r = Unk_SV(0);
    if (pA && pB) {
        __m128 a = pA->GetLocatorWs().m_pos.m;
        __m128 d = _mm_sub_ps(pB->GetLocatorWs().m_pos.m, a);
        r = Unk_SVFloat(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))));
    }
    return r;
}

// $script::dist-sq-between-points
// @func 0x00819e10
static Unk_ScriptValue sub_0819e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pA = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pB = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_ScriptValue r = Unk_SV(0);
    if (pA && pB) {
        __m128 d = _mm_sub_ps(_mm_loadu_ps((const float*)pA), _mm_loadu_ps((const float*)pB));
        r = Unk_SVFloat(_mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d))));   // Q14: swapped-pair add order
    }
    return r;
}

// $script::get-locator-distance-xz
// @func 0x00819ec0
static Unk_ScriptValue sub_0819ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pA = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pB = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_ScriptValue r = Unk_SV(0);
    if (pA && pB) {
        __m128 a = pA->GetLocatorWs().m_pos.m;
        __m128 d = _mm_sub_ps(a, pB->GetLocatorWs().m_pos.m);
        __m128 m = _mm_mul_ps(d, d);
        __m128 s = _mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m));
        r = Unk_SVFloat(_mm_cvtss_f32(UnkV_SafeSqrt(s)));
    }
    return r;
}

// $script::set-joint-locator-override
// @func 0x00819fe0
static Unk_ScriptValue sub_0819fe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 jointId = it.NextStringId(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);   // not NULL-checked [V]
    if (pObj) {
        Unk_0819fe0* t = Unk_JointOverrides(pObj);
        if (t) {
            I32 idx = sub_07e00e0(pObj, jointId);
            // Existing slot of the joint, else the first free one.  [V]
            I32 n = 0, found = -1;
            for (I32 i = 0; i < 16; ++i) {
                if (t->m_joint[i] < 0)
                    break;
                n = i + 1;
                if (t->m_joint[i] == idx) {
                    found = i;
                    break;
                }
            }
            I32 slot = found >= 0 ? found : n;
            if (slot <= 15) {
                U8* pAnim = (U8*)sub_07dea90(pObj);
                __m128 pos, rot;
                if (idx > 0) {
                    void* pJoints = pAnim + 0x28;
                    Locator parent = *sub_09f6a80(pJoints, sub_09f6e20(pJoints, idx));
                    Locator l = pFrame->GetLocatorWs();
                    pos = UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(l.m_pos.m, parent.m_pos.m));
                    rot = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), l.m_rot.m);
                } else {
                    Locator parent = Unk_ObjFrame(pObj)->GetLocatorWs();
                    Locator l = pFrame->GetLocatorWs();
                    pos = UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(l.m_pos.m, parent.m_pos.m));
                    rot = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), l.m_rot.m);
                }
                t->m_joint[slot] = (I16)idx;
                t->m_flags[slot] |= 1;
                _mm_storeu_ps(t->m_pos[slot], pos);
                t->m_flags[slot] |= 2;
                _mm_storeu_ps(t->m_rot[slot], rot);
            }
        }
    }
    return Unk_SV(0);
}

// $script::disable-joint-override
// @func 0x0081a560
static Unk_ScriptValue sub_081a560(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 jointId = it.NextStringId(g_1520710, g_1520714);
    if (pObj) {
        Unk_0819fe0* t = Unk_JointOverrides(pObj);
        if (t) {
            I32 idx = sub_07e00e0(pObj, jointId);
            I32 i;
            bool stop = false;
            for (i = 0; i < 16; ++i) {
                if (t->m_joint[i] < 0) {
                    stop = true;
                    break;
                }
                if (t->m_joint[i] == idx) {
                    t->m_joint[i] = -1;
                    t->m_flags[i] = 0;
                    stop = true;
                    break;
                }
            }
            if (stop) {
                // Move the last entry of the run into slot i.  The last slot itself
                // is not cleared (original behaviour).  [V]
                I32 last = i;
                while (last + 1 <= 15 && t->m_joint[last + 1] >= 0)
                    ++last;
                t->m_joint[i] = t->m_joint[last];
                t->m_flags[i] = t->m_flags[last];
                _mm_storeu_ps(t->m_pos[i], _mm_loadu_ps(t->m_pos[last]));
                _mm_storeu_ps(t->m_rot[i], _mm_loadu_ps(t->m_rot[last]));
                t->field_230[i] = t->field_230[last];
            }
        }
    }
    return Unk_SV(0);
}

// $script::is-3d?
// @func 0x0081a950
static Unk_ScriptValue sub_081a950(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(sub_0aebcc0(g_181a770) == 4);
}

// $script::set-sound-register
// @func 0x0081a970
static Unk_ScriptValue sub_081a970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 reg = it.sub_08119f0(-1, g_1520714);
    I32 value = it.sub_08119f0(0, g_1520714);
    // The register write is compiled out; only the checks remain.  [V]
    if ((U32)(reg - 1) >= 0x40)
        it.sub_08118f0("set-sound-register: register %d does not exist!\n", reg);
    else if ((U32)(value + 0x7f) >= 0xff)
        it.sub_08118f0("set-sound-register: trying to set register %d to invalid value %d!\n", reg, value);
    return Unk_SV(0);
}

// $script::get-sound-register
// @func 0x0081aa20
static Unk_ScriptValue sub_081aa20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 reg = it.sub_08119f0(-1, g_1520714);
    if ((U32)(reg - 1) >= 0x40)
        it.sub_08118f0("get-sound-register: register %d does not exist!\n", reg);
    return Unk_SV(0);   // always 0 in this build [V]
}

// $script::get-spawner-locator
// @func 0x0081aaa0
static Unk_ScriptValue sub_081aaa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    void* pResult = g_1647cb0;
    if (pSpawner) {
        Unk_Binding binding = sub_07962e0(pSpawner);
        if (sub_0796030(pSpawner)) {
            if (!binding.m_handle.ToBody() && Unk_SpawnerParent(pSpawner))
                it.sub_08118f0("get-spawner-locator: %s's parent %s has no collision!\n",
                               Unk_SpawnerName(pSpawner), Unk_SpawnerName(Unk_SpawnerParent(pSpawner)));
        } else {
            it.sub_08118f0("get-spawner-locator: Spawner %s's parent not spawned yet!\n",
                           Unk_SpawnerName(pSpawner));
        }
        BoundFrame* p = new (Unk_ScriptAlloc(0x60)) BoundFrame(sub_0795d20(pSpawner), binding);
        if (it.sub_0811990(p)) {
            p->GetLocatorWs();   // result unused [V]
            char name[0x100];
            if (g_16487e0)
                sprintf(name, "%s (%s)", "get-spawner-locator", Unk_SpawnerName(pSpawner));
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::set-spawner-locator
// @func 0x0081ac30
static Unk_ScriptValue sub_081ac30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    if (pSpawner) {
        BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
        if (pFrame) {
            sub_0796c40(pSpawner, pFrame);
            void* pGo = sub_07cd6c0(Unk_SpawnerProcess(pSpawner));
            if (pGo)
                sub_07cddc0(pGo, pFrame);
        }
    }
    return Unk_SV(0);
}

// $script::set-spawner-locator-keep-parent
// @func 0x0081ad50
static Unk_ScriptValue sub_081ad50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    if (pSpawner) {
        BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
        if (pFrame) {
            Locator loc = pFrame->GetLocatorWs();
            BoundFrame frame = sub_0796fb0(pSpawner);
            frame.SetLocatorWs(loc);
            sub_0796c40(pSpawner, &frame);
            void* pGo = sub_07cd6c0(Unk_SpawnerProcess(pSpawner));
            if (pGo)
                sub_07cdd90(pGo, &loc);
        }
    }
    return Unk_SV(0);
}

// $script::get-spawner-locator-default-rotation
// @func 0x0081aea0
static Unk_ScriptValue sub_081aea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    void* pResult = g_1647cb0;
    if (pSpawner) {
        Unk_Binding binding = sub_07962e0(pSpawner);
        if (!sub_0796030(pSpawner))
            it.sub_08118f0("get-spawner-locator: Spawner %s's parent not spawned yet!\n",
                           Unk_SpawnerName(pSpawner));
        BoundFrame* p = new (Unk_ScriptAlloc(0x60)) BoundFrame(sub_0795d20(pSpawner), binding);
        Unk_Vec4 identity(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        p->sub_0a7c0a0(identity);
        if (it.sub_0811990(p)) {
            p->GetLocatorWs();   // result unused [V]
            char name[0x100];
            if (g_16487e0)
                sprintf(name, "%s (%s)", "get-spawner-locator", Unk_SpawnerName(pSpawner));
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::get-spawner-locator-radial
// @func 0x0081b010
static Unk_ScriptValue sub_081b010(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    Process* pObj = it.sub_08127e0(0xcde4b742, g_1520710, g_1520714);
    it.sub_08119d0(true, g_1520714);   // read and ignored [V]
    bool away = it.sub_08119d0(false, g_1520714);
    void* pResult = g_1647cb0;
    if (pSpawner && pObj) {
        Locator loc = sub_0795d20(pSpawner);
        __m128 pos = loc.m_pos.m;
        __m128 dir = _mm_sub_ps(pos, Unk_ObjFrame(pObj)->GetLocatorWs().m_pos.m);
        if (away)
            dir = _mm_sub_ps(_mm_setzero_ps(), dir);
        dir = _mm_blend_ps(dir, _mm_setzero_ps(), 2);   // y = 0
        __m128 len = UnkV_SafeSqrt(UnkV_Dot3(dir, dir));
        bool rotated;
        if (_mm_movemask_ps(_mm_add_ps(len, _mm_set1_ps(-0.001f))) != 0) {
            rotated = false;
        } else {
            Unk_Vec4 fwd(_mm_mul_ps(dir, UnkV_RecipNR(len)));
            Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
            loc.m_rot = sub_0c6e230(fwd, up, true);
            rotated = true;
        }
        const char* pName = Unk_SpawnerName(pSpawner);
        char name[0x100];
        if (rotated) {
            if (g_16487e0)
                sprintf(name, "%s (%s)", "get-spawner-locator-radial", pName);
        } else {
            if (g_16487e0)
                sprintf(name, "%s (%s)", "get-spawner-locator-radial (not rotated)", pName);
        }
        void* pMem = Unk_ScriptAlloc(0x60);
        BoundFrame* p = new (pMem) BoundFrame(loc, sub_07962e0(pSpawner));
        pResult = it.sub_0811990(p) ? (void*)p : (void*)g_1647cb0;
    }
    return Unk_SVPtr(pResult);
}

// $script::get-spawner-locator-projected
// @func 0x0081b2c0
static Unk_ScriptValue sub_081b2c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    Process* pObj = it.sub_08127e0(0xcde4b742, g_1520710, g_1520714);
    BoundFrame* pResult = NULL;
    I32 axis = it.sub_08119f0(0, g_1520714);
    if (pSpawner && pObj) {
        Unk_Binding binding = sub_07962e0(pSpawner);
        BoundFrame* p = new (Unk_ScriptAlloc(0x60)) BoundFrame(sub_0795d20(pSpawner), binding);
        if (it.sub_0811990(p)) {
            Locator loc = p->GetLocatorWs();
            __m128 dir;
            if (axis == 1)
                dir = Unk_QuatAxisY(loc.m_rot.m);
            else if (axis == 0)
                dir = Unk_QuatAxisX(loc.m_rot.m);
            else
                dir = Unk_QuatAxisZ(loc.m_rot.m);
            // Project the object's position onto the axis through the spawner.  [V]
            __m128 d = _mm_sub_ps(Unk_ObjFrame(pObj)->GetLocatorWs().m_pos.m, loc.m_pos.m);
            loc.m_pos = _mm_add_ps(loc.m_pos.m, _mm_mul_ps(dir, UnkV_Dot3(dir, d)));
            p->SetLocatorWs(loc);
            char name[0x100];
            if (g_16487e0)
                sprintf(name, "%s (%s)", "get-spawner-locator-projected", Unk_SpawnerName(pSpawner));
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::rotate-locator-angle
// @func 0x0081b600
static Unk_ScriptValue sub_081b600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    I32 axis = it.sub_08119f0(0, g_1520714);
    float angleRad = it.NextFloat(0.0f, g_1520714) * 0.017453292f;
    RECON_ASSERTF(angleRad == angleRad, "angleRad == angleRad",
                  "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-funcs.cpp",
                  "DcRotateLocatorAngle", 0xaea, "NaN passed in as rotation angle!");
    BoundFrame* pResult = NULL;
    if (pFrame) {
        BoundFrame* p = new (Unk_ScriptAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(p)) {
            pResult = p;
            Locator loc = p->GetLocatorWs();
            __m128 q;
            if (axis == 2)
                q = Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), angleRad * 0.5f);
            else if (axis == 1)
                q = Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f), angleRad * 0.5f);
            else if (axis == 0)
                q = Unk_QuatFromAxisHalfAngle(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), angleRad * 0.5f);
            else
                q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            loc.m_rot = Unk_QuatNormalize(UnkQ_Mul(loc.m_rot.m, q));
            p->SetLocatorWs(loc);
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::rotate-locator-axis-angle
// @func 0x0081b980
static Unk_ScriptValue sub_081b980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pAxis = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    float angleDeg = it.NextFloat(0.0f, g_1520714);
    BoundFrame* pResult = NULL;
    if (pFrame && pAxis) {
        BoundFrame* p = new (Unk_ScriptAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(p)) {
            float angleRad = angleDeg * 0.017453292f;
            Locator loc = p->GetLocatorWs();
            __m128 v = _mm_setr_ps(pAxis[0], pAxis[1], pAxis[2], pAxis[1]);
            __m128 axis = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
            axis = _mm_blend_ps(axis, _mm_setzero_ps(), 8);
            __m128 q = Unk_QuatFromAxisHalfAngle(axis, angleRad * 0.5f);
            loc.m_rot = Unk_QuatNormalize(UnkQ_Mul(loc.m_rot.m, q));
            p->SetLocatorWs(loc);
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::rotate-vector
// @func 0x0081bca0
static Unk_ScriptValue sub_081bca0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const float* pVec = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pQuat = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    float* pResult = NULL;
    if (pVec && pQuat) {
        float* p = (float*)Unk_ScriptAlloc(0x10);
        _mm_storeu_ps(p, _mm_setzero_ps());
        if (it.sub_0811990(p)) {
            pResult = p;
            _mm_storeu_ps(p, UnkQ_Rotate(_mm_loadu_ps(pQuat), _mm_loadu_ps(pVec)));
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::rotate-quat-toward
// @func 0x0081bdd0
static Unk_ScriptValue sub_081bdd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    const Unk_Vec4* pFrom = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pTo = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float speedDeg = it.NextFloat(0.0f, g_1520714);
    bool full = it.sub_08119d0(false, g_1520714);   // INFERRED: slerp the whole rotation, not only the forward axis
    float* pResult = NULL;
    float* p = (float*)Unk_ScriptAlloc(0x10);   // allocated before the checks [V]
    if (pFrom && pTo && p) {
        pResult = p;
        __m128 z0 = Unk_QuatAxisZ(_mm_loadu_ps((const float*)pFrom));
        Unk_Vec4 z1(Unk_QuatAxisZ(_mm_loadu_ps((const float*)pTo)));
        __m128 d = UnkV_Dot3(z0, z1.m);
        d = _mm_min_ps(_mm_max_ps(d, _mm_setzero_ps()), _mm_set1_ps(1.0f));
        float angle = acosf(_mm_cvtss_f32(d));
        __m128 r;
        if (angle == 0.0f) {
            r = _mm_loadu_ps((const float*)(full ? pTo : pFrom));
        } else {
            float rate = speedDeg * 0.017453292f;
            float t = GetProcessDeltaTime() * rate;
            t = t < angle ? t : angle;
            t = t / angle;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            if (full) {
                r = sub_0cd19b0(*pFrom, *pTo, Unk_Vec4(_mm_set1_ps(t))).m;
            } else {
                Unk_Vec4 up(Unk_QuatAxisY(_mm_loadu_ps((const float*)pFrom)));
                Unk_Vec4 target = sub_0c6e230(z1, up, true);
                r = sub_0cd19b0(*pFrom, target, Unk_Vec4(_mm_set1_ps(t))).m;
            }
            r = Unk_QuatNormalize(r);
        }
        _mm_storeu_ps(p, r);
    }
    return Unk_SVPtr(pResult);
}

// $script::get-angle-between-quats
// @func 0x0081c170
static Unk_ScriptValue sub_081c170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const float* pA = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pB = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_ScriptValue r = Unk_SV(0);
    if (pA && pB) {
        __m128 d = UnkV_Dot3P(Unk_QuatAxisZ(_mm_loadu_ps(pA)), Unk_QuatAxisZ(_mm_loadu_ps(pB)));   // Q14: swapped-pair add order
        d = _mm_min_ps(_mm_max_ps(d, _mm_setzero_ps()), _mm_set1_ps(1.0f));
        r = Unk_SVFloat(acosf(_mm_cvtss_f32(d)) * 57.29578f);   // degrees between the forward axes
    }
    return r;
}

// $script::rotate-locator-lookat
// @func 0x0081c300
static Unk_ScriptValue sub_081c300(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pTarget = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float blend = it.NextFloat(1.0f, g_1520714);
    bool pitch = it.sub_08119d0(false, g_1520714);   // INFERRED: keep the vertical component
    BoundFrame* pResult = NULL;
    if (pFrame && pTarget) {
        __m128 targetPos = pTarget->GetLocatorWs().m_pos.m;
        __m128 dir = _mm_sub_ps(targetPos, pFrame->GetLocatorWs().m_pos.m);
        __m128 up = Unk_QuatAxisY(pFrame->GetLocatorWs().m_rot.m);
        if (!pitch) {
            dir = _mm_sub_ps(dir, _mm_mul_ps(up, UnkV_Dot3(up, dir)));
            dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        }
        Unk_Vec4 fwd(UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), up));
        Unk_Vec4 upv(up);
        Unk_Vec4 target = sub_0c6e230(fwd, upv, true);
        Unk_Vec4 cur(pFrame->GetLocatorWs().m_rot.m);
        float t = 0.0f <= blend ? blend : 0.0f;
        t = blend <= 1.0f ? t : 1.0f;
        Unk_Vec4 rot = sub_0cd19b0(cur, target, Unk_Vec4(_mm_set1_ps(t)));
        rot.m = Unk_QuatNormalize(rot.m);
        void* pMem = Unk_ScriptAlloc(0x60);
        BoundFrame* p = new (pMem) BoundFrame(pFrame->GetLocatorWs(), *pFrame);
        if (it.sub_0811990(p)) {
            p->sub_0a7c0a0(rot);
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::get-spawner-parent
// @func 0x0081c6d0
static Unk_ScriptValue sub_081c6d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
    StringId32 id = 0;
    if (pSpawner && Unk_SpawnerParent(pSpawner))
        id = Unk_LevelObjectId(Unk_SpawnerParent(pSpawner));
    return Unk_SV(id);
}

// $script::get-region-parent
// @func 0x0081c740
static Unk_ScriptValue sub_081c740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 regionId = it.sub_0811bf0(g_1520710, g_1520714);
    Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, regionId);
    StringId32 id = 0;
    if (pRegion && Unk_RegionParent(pRegion))
        id = Unk_LevelObjectId(Unk_RegionParent(pRegion));
    return Unk_SV(id);
}

// $script::get-parent
// @func 0x0081c7c0
static Unk_ScriptValue sub_081c7c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    // The same argument is read as a spawner and as a region id.  [V]
    EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1647b98);
    StringId32 regionId = it.sub_0811bf0(g_1520710, g_1520714);
    StringId32 id = 0;
    if (pSpawner) {
        if (Unk_SpawnerParent(pSpawner))
            id = Unk_LevelObjectId(Unk_SpawnerParent(pSpawner));
    } else {
        Unk_07a0120* pRegion = sub_07a0120(g_1524a70.field_48, regionId);
        if (pRegion && Unk_RegionParent(pRegion))
            id = Unk_LevelObjectId(Unk_RegionParent(pRegion));
    }
    return Unk_SV(id);
}

// $script::get-object-spawn-locator
// @func 0x0081c870
static Unk_ScriptValue sub_081c870(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = (Process*)it.sub_0812720(g_1520710, g_1520714);
    void* pResult = g_1647cb0;
    if (pObj && pObj->vf_138()) {
        // The context is a local of this function (rbp-0x48, below the iterator), not the
        // inlined Unk_ScriptAlloc's.
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        void* pMem = sub_0c81270(0x60, &ctx, 0x10);
        pResult = new (pMem) BoundFrame(sub_0796fb0((const EntitySpawner*)pObj->vf_138()));
    }
    return Unk_SVPtr(pResult);
}

// $script::get-object-locator

// @func 0x0081c920
static Unk_ScriptValue sub_081c920(int argc, Unk_ScriptValue* argv, const void* self)
{
    char name[0x100];   // debug name of the result, not used afterwards
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = (Process*)it.sub_0812720(g_1520710, g_1520714);
    if (pObj) {
        BoundFrame* pFrame = Unk_ObjFrame(pObj);
        (void)pFrame->GetLocatorWs().m_pos;   // result unused [V]
        const char* pName = pObj->vf_30();
        if (g_16487e0)
            sprintf(name, "%s (%s)", "get-object-locator", pName);
        BoundFrame* p = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(p))
            return Unk_SVPtr(p);
    }
    return Unk_SVPtr(g_1647cb0);
}

// $script::get-object-lookat
// @func 0x0081ca30
static Unk_ScriptValue sub_081ca30(int argc, Unk_ScriptValue* argv, const void* self)
{
    char name[0x100];
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1647b94, g_1520714);
    if (pObj) {
        BoundFrame* pFrame = Unk_ObjFrame(pObj);
        (void)pFrame->GetLocatorWs().m_pos;   // result unused [V]
        const char* pName = pObj->vf_30();
        if (g_16487e0)
            sprintf(name, "%s (%s)", "get-object-lookat", pName);
        void* pMem = Unk_ScriptTempAlloc(0x60);
        BoundFrame* p = new (pMem) BoundFrame(Unk_ObjVf258(pObj, 0xb7483642), *pFrame);
        if (it.sub_0811990(p))
            return Unk_SVPtr(p);
    }
    return Unk_SVPtr(g_1647cb0);
}

// $script::set-object-locator
// @func 0x0081cb60
static Unk_ScriptValue sub_081cb60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    void* pObj = it.sub_0812720(g_1647b94, g_1520714);
    if (pObj) {
        BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
        if (pFrame) {
            sub_07cddc0(pObj, pFrame);
            Unk_ObjVf188(pObj);
        }
    }
    return Unk_SV(0);
}

// $script::set-object-locator-keep-parent
// @func 0x0081cc00
static Unk_ScriptValue sub_081cc00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    void* pObj = it.sub_0812720(g_1520710, g_1520714);
    if (pObj) {
        BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
        if (pFrame) {
            Locator loc = pFrame->GetLocatorWs();
            sub_07cdd90(pObj, &loc);
            Unk_ObjVf188(pObj);
        }
    }
    return Unk_SV(0);
}

// $script::get-object-locator-default-rotation
// @func 0x0081ccb0
static Unk_ScriptValue sub_081ccb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    char name[0x100];
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = (Process*)it.sub_0812720(g_1520710, g_1520714);
    void* pResult = g_1647cb0;
    if (pObj) {
        BoundFrame* pFrame = Unk_ObjFrame(pObj);
        (void)pFrame->GetLocatorWs().m_pos;   // result unused [V]
        const char* pName = pObj->vf_30();
        if (g_16487e0)
            sprintf(name, "%s (%s)", "get-object-locator", pName);
        BoundFrame* p = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(p)) {
            Unk_Vec4 identity(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
            p->sub_0a7c0a0(identity);
            pResult = p;
        }
    }
    return Unk_SVPtr(pResult);
}

// $script::get-object-position
// @func 0x0081cde0
static Unk_ScriptValue sub_081cde0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    // Optional object, not advanced: the same argument is then read as a spawner.  [V]
    void* pObj = it.sub_0812720(g_1647b94, g_1647b98);
    float* p;
    __m128 pos;
    if (pObj) {
        p = (float*)Unk_ScriptAlloc(0x10);
        pos = Unk_ObjFrame(pObj)->GetLocatorWs().m_pos.m;
    } else {
        EntitySpawner* pSpawner = (EntitySpawner*)it.sub_0812490(g_1520710, g_1520714);
        if (!pSpawner)
            return Unk_SVPtr(g_1647cb0 + 0x70);
        p = (float*)Unk_ScriptAlloc(0x10);
        pos = sub_0795d20(pSpawner).m_pos.m;
    }
    _mm_storeu_ps(p, pos);
    if (it.sub_0811990(p))
        return Unk_SVPtr(p);
    return Unk_SVPtr(g_1647cb0 + 0x70);
}

// $script::get-object-offset-position
// @func 0x0081cf00
// World position of an offset given in the object's space.
static Unk_ScriptValue sub_081cf00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = (Process*)it.sub_0812720(g_1520710, g_1520714);
    Unk_Vec4 zero(_mm_setzero_ps());
    const Unk_Vec4* pOffset = (const Unk_Vec4*)it.sub_0812400(&zero, g_1520714);
    void* result = g_1647cb0;   // BUG kept: the fallback is the default BoundFrame, not the +0x70 point
    if (pObj) {
        Locator loc = Unk_ObjFrame(pObj)->GetLocatorWs();
        Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        p->m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, pOffset->m), loc.m_pos.m);
        if (it.sub_0811990(p))
            result = p;
    }
    return Unk_SVPtr(result);
}

// $script::get-object-offset-locator
// @func 0x0081d040
static Unk_ScriptValue sub_081d040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = (Process*)it.sub_0812720(g_1520710, g_1520714);
    Unk_Vec4 zero(_mm_setzero_ps());
    const Unk_Vec4* pOffset = (const Unk_Vec4*)it.sub_0812400(&zero, g_1520714);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj) {
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*Unk_ObjFrame(pObj));
        if (it.sub_0811990(bf)) {
            result = bf;
            bf->m_loc.m_pos.m = _mm_add_ps(UnkQ_Rotate(bf->m_loc.m_rot.m, pOffset->m), bf->m_loc.m_pos.m);
        }
    }
    return Unk_SVPtr(result);
}

// $script::offset-locator
// @func 0x0081d190
static Unk_ScriptValue sub_081d190(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4 zero(_mm_setzero_ps());
    const Unk_Vec4* pOffset = (const Unk_Vec4*)it.sub_0812400(&zero, g_1520714);
    BoundFrame* result = Unk_DefaultFrame();
    if (pFrame) {
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(bf)) {
            result = bf;
            bf->m_loc.m_pos.m = _mm_add_ps(UnkQ_Rotate(bf->m_loc.m_rot.m, pOffset->m), bf->m_loc.m_pos.m);
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-object-locator-radial
// @func 0x0081d2d0
// Locator at object 1 facing horizontally away from object 2 (towards it when
// the third argument is true), bound like object 1.
static Unk_ScriptValue sub_081d2d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    Process* pFrom = it.sub_0812890(g_1520710, g_1520714);
    bool flip = it.sub_08119d0(false, g_1520714);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && pFrom) {
        BoundFrame* pObjFrame = Unk_ObjFrame(pObj);
        Locator loc = pObjFrame->GetLocatorWs();
        Locator from = Unk_ObjFrame(pFrom)->GetLocatorWs();
        __m128 d = _mm_sub_ps(loc.m_pos.m, from.m_pos.m);
        if (flip)
            d = _mm_sub_ps(_mm_setzero_ps(), d);
        Unk_Vec4 rot;
        bool rotated = Unk_RadialRotation(d, &rot);
        if (rotated)
            loc.m_rot = rot;
        const char* name = pObj->vf_30();
        char label[256];
        if (rotated) {
            if (g_16487e0)
                sprintf(label, "%s (%s)", "get-object-locator-radial", name);
        } else {
            if (g_16487e0)
                sprintf(label, "%s (%s)", "get-object-locator-radial (not rotated)", name);
        }
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(loc, *pObjFrame);
        result = it.sub_0811990(bf) ? bf : Unk_DefaultFrame();
    }
    return Unk_SVPtr(result);
}

// $script::get-object-linear-velocity
// @func 0x0081d560
static Unk_ScriptValue sub_081d560(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
    p->m = _mm_setzero_ps();
    if (it.sub_0811990(p)) {
        if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
            p->m = *(const __m128*)((U8*)pObj + 0x230);   // [V] linear velocity
    } else {
        p = (Unk_Vec4*)(g_1647cb0 + 0x60);
    }
    return Unk_SVPtr(p);
}

// $script::get-object-angular-velocity
// @func 0x0081d610
static Unk_ScriptValue sub_081d610(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
    p->m = _mm_setzero_ps();
    if (it.sub_0811990(p)) {
        if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
            p->m = *(const __m128*)((U8*)pObj + 0x250);   // [V] angular velocity
    } else {
        p = (Unk_Vec4*)(g_1647cb0 + 0x60);
    }
    return Unk_SVPtr(p);
}

// $script::has-joint?
// @func 0x0081d6c0
static Unk_ScriptValue sub_081d6c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.NextStringId(g_1520710, g_1520714);
    if (pObj && sub_07dea90(pObj) && sub_07e00e0(pObj, joint) >= 0)
        return Unk_SV(true);
    return Unk_SV(false);
}

// $script::get-joint-string
// @func 0x0081d770
// Name string of a joint: entry +8 of the 16-byte joint-name table at
// skeleton+0x58.  [V]
static Unk_ScriptValue sub_081d770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.NextStringId(g_1520710, g_1520714);
    const char* result = NULL;
    if (pObj && sub_07dea90(pObj)) {
        I64 idx = sub_07e00e0(pObj, joint);
        if (idx >= 0) {
            const U8* pNames = *(const U8**)((U8*)sub_07dea90(pObj) + 0x58);
            result = *(const char* const*)(pNames + idx * 16 + 8);
        }
    }
    return Unk_SVPtr(result);
}

// $script::has-attach-point?
// File-local: the attach-point index out-parameter sits in an 8-byte stack slot (rbp-0x58,
// not rbp-0x51), so it is an 8-byte object whose first byte is the index.
// UNRESOLVED: the type of that object and its other bytes (never touched here).
struct Nsf_AttachIndexSlot
{
    U8 m_index;
    U8 m_unk01[7];
};

// @func 0x0081d830
static Unk_ScriptValue sub_081d830(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pObj) {
        if (void* pAttach = sub_07e05f0(pObj)) {
            Nsf_AttachIndexSlot index;   // INFERRED: attach-point index out
            index.m_index = 0xff;
            sv = Unk_SV(sub_0a053b0(pAttach, &index.m_index, id));
        }
    }
    return sv;
}

// $script::get-joint-locator
// @func 0x0081d8e0
// World locator of a joint, bound to the joint's rigid body when it has one.
static Unk_ScriptValue sub_081d8e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.NextStringId(g_1520710, g_1520714);
    Locator loc;
    I32 idx = it.sub_0812dd0(&loc, pObj, joint, g_1520710);
    loc.m_rot.m = _mm_mul_ps(loc.m_rot.m, UnkV_RsqrtNR(UnkV_Dot4(loc.m_rot.m, loc.m_rot.m)));
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && idx >= 0) {
        const RigidBody* pBody = NULL;
        if (void* pComposite = Unk_ObjComposite(pObj)) {
            I32 i = sub_091c710(pComposite, idx);
            if (i != -1)
                pBody = (const RigidBody*)(*(U8**)((U8*)Unk_ObjComposite(pObj) + 0x48) + (U32)i * 0x120);
        }
        BoundFrame* bf = (BoundFrame*)Unk_ScriptTempAlloc(0x60);
        Unk_Binding binding(pBody);
        new (bf) BoundFrame(loc, binding);
        if (it.sub_0811990(bf))
            result = bf;
    }
    return Unk_SVPtr(result);
}

// $script::get-joint-position
// @func 0x0081da70
// Calls the get-joint-locator native with the same arguments.
static Unk_ScriptValue sub_081da70(int argc, Unk_ScriptValue* argv, const void* self)
{
    BoundFrame* bf = (BoundFrame*)sub_081d8e0(argc, argv, self).m_ptr;
    Unk_Vec4* p;
    if (bf) {
        p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        *p = bf->GetLocatorWs().m_pos;
    } else {
        p = (Unk_Vec4*)(g_1647cb0 + 0x70);   // never taken: get-joint-locator does not return NULL
    }
    return Unk_SVPtr(p);
}

// $script::get-ap-ref-locator
// @func 0x0081dae0
// World locator of an apReference channel of the object's animation
// (optionally at the current phase).
static Unk_ScriptValue sub_081dae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool usePhase = it.sub_08119d0(false, g_1520714);
    float phase = 0.0f;
    U32 arg = Unk_ApChannel(pObj, usePhase, &phase);   // note: sub_07dcc00 runs before pObj is tested
    Locator ap;
    bool ok = it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, phase);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && ok) {
        Locator objLoc = Unk_ObjFrame(pObj)->GetLocatorWs();
        Locator world = Unk_TransformLocator(objLoc, ap);
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
        if (it.sub_0811990(bf)) {
            Unk_Binding binding;
            bf->sub_0a7c150(binding);
            bf->SetLocatorWs(world);
            result = bf;
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-ap-ref-from-align
// @func 0x0081dd90
// apReference locator placed relative to a given align, bound like the align.
// Expected count 4; three arguments are read.
static Unk_ScriptValue sub_081dd90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    BoundFrame* pAlign = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float phase = 0.0f;
    U32 arg = Unk_ApChannel(pObj, false, &phase);
    Locator ap;
    bool ok = it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, 0.0f);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && pAlign && ok) {
        Locator alignLoc = pAlign->GetLocatorWs();
        Locator world = Unk_TransformLocator(alignLoc, ap);
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
        if (it.sub_0811990(bf)) {
            Unk_Binding binding;
            bf->sub_0a7c150(binding);
            bf->SetLocatorWs(world);
            bf->sub_0a7c150(*pAlign);
            result = bf;
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-align-from-ap-ref
// @func 0x0081e010
// Inverse of get-ap-ref-from-align: the align that puts the apReference at the
// given locator.
static Unk_ScriptValue sub_081e010(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    BoundFrame* pApRef = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float phase = 0.0f;
    U32 arg = Unk_ApChannel(pObj, false, &phase);
    Locator ap;
    bool ok = it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, 0.0f);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && pApRef && ok) {
        Locator apRefLoc = pApRef->GetLocatorWs();
        Locator inv;
        inv.m_rot.m = UnkQ_Conj(ap.m_rot.m);
        inv.m_pos.m = UnkQ_Rotate(inv.m_rot.m, _mm_sub_ps(_mm_setzero_ps(), ap.m_pos.m));
        Locator world = Unk_TransformLocator(apRefLoc, inv);
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
        if (it.sub_0811990(bf)) {
            Unk_Binding binding;
            bf->sub_0a7c150(binding);
            bf->SetLocatorWs(world);
            bf->sub_0a7c150(*pApRef);
            result = bf;
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-origin-locator
// @func 0x0081e2e0
static Unk_ScriptValue sub_081e2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    BoundFrame* bf = (BoundFrame*)Unk_ScriptTempAlloc(0x60);
    // UNRESOLVED: the call passes esi = 0 as well; sub_0a7b8e0 is declared with
    // one parameter (bound-frame.h / DB signature).
    sub_0a7b8e0(bf);
    it.sub_0811990(bf);   // result ignored: bf is returned either way
    return Unk_SVPtr(bf);
}

// $script::get-align-locator
// @func 0x0081e350
// Align of a spawner's object such that the object's apReference lands on the
// spawner's locator; bound like the spawner.
static Unk_ScriptValue sub_081e350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    EntitySpawner* pSpawner = it.sub_0812490(g_1520710, g_1520714);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    float phase = 0.0f;
    U32 arg = Unk_ApChannel(pObj, false, &phase);
    Locator ap;
    bool ok = it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, 0.0f);
    BoundFrame* result = Unk_DefaultFrame();
    if (pSpawner && pObj && ok) {
        Locator inv;
        inv.m_pos.m = UnkQ_InvRotate(ap.m_rot.m, _mm_sub_ps(_mm_setzero_ps(), ap.m_pos.m));
        inv.m_rot.m = UnkQ_Mul(UnkQ_Conj(ap.m_rot.m), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        Locator spawnerLoc = sub_0795d20((const EntitySpawner*)pSpawner);
        Locator world = Unk_TransformLocator(spawnerLoc, inv);
        Unk_Binding binding = sub_07962e0((const EntitySpawner*)pSpawner);
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
        if (it.sub_0811990(bf)) {
            bf->sub_0a7c150(binding);
            bf->SetLocatorWs(world);
            result = bf;
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-joint-angle-diff-from-bindpose
// @func 0x0081e680
// Angle in degrees between a joint's current rotation (relative to the
// object) and its bind pose.
static Unk_ScriptValue sub_081e680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.NextStringId(g_1520710, g_1520714);
    Locator loc;
    I32 idx = it.sub_0812dd0(&loc, pObj, joint, g_1520710);
    float result = 0.0f;
    if (pObj && idx >= 0) {
        Locator objLoc = Unk_ObjFrame(pObj)->GetLocatorWs();
        Unk_Mat44 bind;
        sub_09f6ee0((U8*)sub_07dea90(pObj) + 0x28, &bind, idx);
        Unk_Mat44 m;
        __m128i zero = _mm_setzero_si128();
        m.row[0].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(bind.row[0].m), 0x3f));
        m.row[1].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(bind.row[1].m), 0x3f));
        m.row[2].m = _mm_castsi128_ps(_mm_blend_epi16(zero, _mm_castps_si128(bind.row[2].m), 0x3f));
        m.row[3].m = _mm_blend_ps(bind.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        Unk_Vec4 bindRot;
        sub_0cd1060(&bindRot, m);
        __m128 local = UnkQ_Mul(UnkQ_Conj(objLoc.m_rot.m), loc.m_rot.m);
        __m128 diff = UnkQ_Mul(UnkQ_Conj(bindRot.m), local);
        float w = _mm_cvtss_f32(_mm_permute_ps(diff, 0xe7));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(diff, diff)));
        float a = atan2f(len, w);
        result = (a + a) * 57.2957802f;
    }
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = result;
    return sv;
}

// $script::get-joint-locator-with-root-body
// @func 0x0081e910
// get-joint-locator, but a joint without a rigid body is bound to the body of
// joint 0x19d64d2a (INFERRED: the root joint).  The locator stays the joint's.
static Unk_ScriptValue sub_081e910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 joint = it.NextStringId(g_1520710, g_1520714);
    Locator loc;
    I32 idx = it.sub_0812dd0(&loc, pObj, joint, g_1520710);
    loc.m_rot.m = _mm_mul_ps(loc.m_rot.m, UnkV_RsqrtNR(UnkV_Dot4(loc.m_rot.m, loc.m_rot.m)));
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && idx >= 0) {
        const RigidBody* pBody = NULL;
        if (void* pComposite = Unk_ObjComposite(pObj)) {
            I32 i = sub_091c710(pComposite, idx);
            if (i == -1) {
                Locator rootLoc;   // unused
                I32 rootIdx = it.sub_0812dd0(&rootLoc, pObj, 0x19d64d2a, g_1520710);
                if (rootIdx >= 0)
                    i = sub_091c710(Unk_ObjComposite(pObj), rootIdx);
            }
            if (i != -1)
                pBody = (const RigidBody*)(*(U8**)((U8*)Unk_ObjComposite(pObj) + 0x48) + (U32)i * 0x120);
        }
        BoundFrame* bf = (BoundFrame*)Unk_ScriptTempAlloc(0x60);
        Unk_Binding binding(pBody);
        new (bf) BoundFrame(loc, binding);
        if (it.sub_0811990(bf))
            result = bf;
    }
    return Unk_SVPtr(result);
}

// $script::get-ap-ref-effect-locator
// @func 0x0081eae0
// apReference of an effect: the channel id is hash(0xe6d89ad0, index); the
// phase comes from the object's answer to event 0x5516acb.
static Unk_ScriptValue sub_081eae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    I32 index = it.sub_08119f0(0, g_1520714);
    BoundFrame* result = Unk_DefaultFrame();
    if (pObj && id) {
        U32 arg = sub_0be8750(0xe6d89ad0, index, true);
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U32*)&p0.m_value = 0;   // [V] only the low dword is written
        p0.m_type = 2;
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x5516acb, &p0, &p1, &p2, &p3);
        float phase = ret.m_type != 0 ? *(const float*)&ret.m_value : 0.0f;
        Locator ap;
        if (it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, phase)) {
            Locator objLoc = Unk_ObjFrame(pObj)->GetLocatorWs();
            Locator world = Unk_TransformLocator(objLoc, ap);
            BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
            if (it.sub_0811990(bf)) {
                Unk_Binding binding;
                bf->sub_0a7c150(binding);
                bf->SetLocatorWs(world);
                result = bf;
            }
        }
    }
    return Unk_SVPtr(result);
}

// $script::get-ap-ref-locator-radial
// @func 0x0081edf0
// apReference locator turned to face horizontally away from a target object.
static Unk_ScriptValue sub_081edf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    Process* pTarget = it.sub_08127e0(0xcde4b742, g_1520710, g_1520714);
    float phase = 0.0f;
    U32 arg = Unk_ApChannel(pObj, false, &phase);
    BoundFrame* result = Unk_DefaultFrame();
    Locator ap;
    if (pObj && id && pTarget && it.sub_0812fa0(&ap, pObj, id, arg, g_1520710, 0.0f)) {
        BoundFrame* pObjFrame = Unk_ObjFrame(pObj);
        Locator objLoc = pObjFrame->GetLocatorWs();
        Locator loc = Unk_TransformLocator(objLoc, ap);
        Locator unused = pObjFrame->GetLocatorWs();   // [V] result never read
        (void)unused;
        Locator target = Unk_ObjFrame(pTarget)->GetLocatorWs();
        Unk_Vec4 rot;
        bool rotated = Unk_RadialRotation(_mm_sub_ps(loc.m_pos.m, target.m_pos.m), &rot);
        if (rotated)
            loc.m_rot = rot;
        const char* name = pObj->vf_30();
        char label[256];
        const char* what;
        bool fmt = false;
        if (rotated) {
            if (g_16487e0) {
                what = "get-ap-ref-locator-radial";
                fmt = true;
            }
        } else {
            if (g_16487e0) {
                what = "get-ap-ref-locator-radial (not rotated)";
                fmt = true;
            }
        }
        if (fmt) {
            sprintf(label, "%s (%s)", what, name);
            sprintf(label, "%s (root)", what);
        }
        result = (BoundFrame*)Unk_ScriptTempAlloc(0x60);
        Unk_Binding binding;
        new (result) BoundFrame(loc, binding);
        it.sub_0811990(result);   // BUG kept: the frame is returned even when the check fails
    }
    return Unk_SVPtr(result);
}

// $script::reverse-locator
// @func 0x0081f1f0
// Copy of a locator turned 180 degrees about its own Y axis.  NULL on failure.
static Unk_ScriptValue sub_081f1f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* result = NULL;
    if (pFrame) {
        BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*pFrame);
        if (it.sub_0811990(bf)) {
            Unk_Vec4 turn;
            turn = sub_0cd1360(0.0f, 3.14159274f, 0.0f, 0);
            Locator loc = bf->GetLocatorWs();
            Unk_Vec4 rot(UnkQ_Mul(loc.m_rot.m, turn.m));
            bf->sub_0a7c0a0(rot);
            result = bf;
        }
    }
    return Unk_SVPtr(result);
}

// Nav blocking: game objects of class g_167b378 keep two flags in byte +0x13c
// (bit 1 block poly under object, bit 2 nav blocker) and are refreshed by
// sub_0884840; other game objects (g_1646278) forward to nd-game-object.cpp.

// $script::block-nav-poly-under-object
// @func 0x0081f360
static Unk_ScriptValue sub_081f360(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* p = it.sub_0812670(g_1520710, g_1520714)) {
        if (Unk_TypeRecordIsA(p->field_38, g_167b378)) {
            *((U8*)p + 0x13c) |= 2;
            sub_0884840(p);
        } else if (Unk_TypeRecordIsA(p->field_38, g_1646278)) {
            sub_07dc5c0(p, true);
        }
    }
    return Unk_SV(0);
}

// $script::unblock-nav-poly-under-object
// @func 0x0081f430
static Unk_ScriptValue sub_081f430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* p = it.sub_0812670(g_1520710, g_1520714)) {
        if (Unk_TypeRecordIsA(p->field_38, g_167b378)) {
            *((U8*)p + 0x13c) &= ~2;
            sub_0884840(p);
        } else if (Unk_TypeRecordIsA(p->field_38, g_1646278)) {
            sub_07dc5c0(p, false);
        }
    }
    return Unk_SV(0);
}

// $script::enable-nav-blocker-object
// @func 0x0081f4f0
static Unk_ScriptValue sub_081f4f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* p = it.sub_0812670(g_1520710, g_1520714)) {
        if (Unk_TypeRecordIsA(p->field_38, g_167b378)) {
            *((U8*)p + 0x13c) |= 4;
            sub_0884840(p);
        } else if (Unk_TypeRecordIsA(p->field_38, g_1646278)) {
            sub_07e0100(p, true);
        }
    }
    return Unk_SV(0);
}

// $script::disable-nav-blocker-object
// @func 0x0081f5c0
static Unk_ScriptValue sub_081f5c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* p = it.sub_0812670(g_1520710, g_1520714)) {
        if (Unk_TypeRecordIsA(p->field_38, g_167b378)) {
            *((U8*)p + 0x13c) &= ~4;
            sub_0884840(p);
        } else if (Unk_TypeRecordIsA(p->field_38, g_1646278)) {
            sub_07e0100(p, false);
        }
    }
    return Unk_SV(0);
}

// $script::disable-platform-control-on-object
// @func 0x0081f680
static Unk_ScriptValue sub_081f680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
        sub_07e74c0(pObj);
    return Unk_SV(0);
}

// $script::platform-control-force-register-taps
// @func 0x0081f6f0
static Unk_ScriptValue sub_081f6f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
        sub_07e74f0(pObj);
    return Unk_SV(0);
}

// $script::regenerate-cover-action-packs-from-object
// @func 0x0081f760
static Unk_ScriptValue sub_081f760(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
        sub_07e7520(pObj);
    return Unk_SV(0);
}

// $script::remove-cover-action-packs-from-object
// @func 0x0081f7d0
static Unk_ScriptValue sub_081f7d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714))
        sub_07e7530(pObj, -1);
    return Unk_SV(0);
}

// $script::get-action-pack-locator
// @func 0x0081f840
// Copy of the action pack's BoundFrame (+0x20).  The copy is returned even when
// the check fails; NULL without an action pack.
static Unk_ScriptValue sub_081f840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U8* pAp = (U8*)it.sub_0812c40(g_1520710, g_1520714);
    BoundFrame* bf = NULL;
    if (pAp) {
        bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame(*(const BoundFrame*)(pAp + 0x20));
        it.sub_0811990(bf);
    }
    return Unk_SVPtr(bf);
}

// $script::enable-action-pack
// @func 0x0081f8e0
static Unk_ScriptValue sub_081f8e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    void* pAp = it.sub_0812c40(g_1520710, g_1520714);
    bool enable = it.sub_08119d0(true, g_1520714);
    if (pAp)
        UNK_VCALL(pAp, 0xc8, Unk_FnApEnable)(pAp, enable);
    return Unk_SV(0);
}

// $script::action-pack-enabled?
// @func 0x0081f970
// Bit 0 of byte +0xb4 is the "disabled" flag [I].
static Unk_ScriptValue sub_081f970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U8* pAp = (U8*)it.sub_0812c40(g_1520710, g_1520714);
    U64 result = 0;
    if (pAp)
        result = (U8)(~pAp[0xb4] & 1);
    return Unk_SV(result);
}

// $script::set-nav-mesh-enable-by-name
// @func 0x0081f9e0
static Unk_ScriptValue sub_081f9e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool enable = it.sub_08119d0(true, g_1520714);
    Unk_NavMeshHandle hMesh = sub_089ad80(g_1520860, id);
    U64 idBits;
    __builtin_memcpy(&idBits, &hMesh, sizeof(idBits));   // whole 8-byte id tested [V]
    if (idBits)
        sub_089ae50(g_1520860, hMesh, enable);
    else
        // the name argument is "" (string-id-to-string compiled out) [V]
        it.sub_08118f0("set-nav-mesh-enable-by-name: navmesh \"%s\" NOT FOUND\n", "");
    return Unk_SV(0);
}

// $script::set-nav-mesh-enable-by-level
// @func 0x0081faa0
// Every loaded nav mesh whose level id (+0x30) matches.  Up to 0x400 meshes.
static Unk_ScriptValue sub_081faa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 level = it.NextStringId(g_1520710, g_1520714);
    bool enable = it.sub_08119d0(true, g_1520714);
    if (level) {
        Unk_NavMesh* meshes[0x400];
        U32 n = sub_089b320(g_1520860, meshes, 0x400);
        for (U32 i = 0; i < n; ++i) {
            const Unk_NavMesh* pMesh = meshes[i];
            if (*(const StringId32*)((const U8*)pMesh + 0x30) == level) {
                Unk_NavMeshHandle hMesh;
                sub_08990b0(&hMesh, pMesh);
                sub_089ae50(g_1520860, hMesh, enable);
            }
        }
    }
    return Unk_SV(0);
}

// $script::find-closest-point-on-nav-mesh
// @func 0x0081fb90
// Copy of the locator moved to the closest nav-mesh point (unchanged when none).
static Unk_ScriptValue sub_081fb90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float radius = it.NextFloat(1.0f, g_1520714);
    float height = it.NextFloat(5.0f, g_1520714);
    BoundFrame* bf = new (Unk_ScriptTempAlloc(0x60)) BoundFrame();
    *bf = *pFrame;   // no NULL check [V]
    Unk_FindNavMeshParams q;
    q.m_bindSpawnerId = 0;
    q.field_1c = 0;
    q.m_pPoly = NULL;
    q.m_pMesh = NULL;
    q.m_radius = radius;
    q.m_yThreshold = height;
    q.m_pos = pFrame->GetLocatorWs().m_pos;
    sub_089a6e0(g_1520860, &q);
    if (q.m_pMesh != NULL)
        bf->sub_0a7c000(q.m_nearestPos);
    return Unk_SVPtr(bf);
}

// $script::object-in-region?
// @func 0x0081fcf0
static Unk_ScriptValue sub_081fcf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 region = it.sub_0811bf0(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pObj && region)
        sv = Unk_SV(sub_07e29d0(pObj, region));
    return sv;
}

// $script::locator-in-region?
// @func 0x0081fd80
static Unk_ScriptValue sub_081fd80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 region = it.sub_0811bf0(g_1520710, g_1520714);
    Unk_ScriptValue sv = Unk_SV(false);
    if (pFrame && region) {
        Unk_Vec4 pos = Unk_FramePosWs(pFrame);
        sv = Unk_SV(sub_0804610(g_1647396, 0xcde4b742, &pos, region, NULL, 0.01f));
    }
    return sv;
}

// $script::set-shimmer-intensity
// @func 0x0081fe40
static Unk_ScriptValue sub_081fe40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    float intensity = it.NextFloat(1.0f, g_1520714);
    if (pObj)
        sub_07ddf80(pObj, intensity);
    return Unk_SV(0);
}

// $script::object-highlight
// @func 0x0081fed0
static Unk_ScriptValue sub_081fed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    void* pArg = it.sub_0811b90(g_1520710, g_1520714);
    U64 result = 0;
    if (pObj && pArg) {
        UNK_VCALL(pObj, 0x298, Unk_FnHighlight)(pObj, pArg, 3);
        result = 1;
    }
    return Unk_SV(result);
}

// $script::set-root-joint-rigid-body-locator
// @func 0x0081ff70
static Unk_ScriptValue sub_081ff70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        if (BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714)) {
            Unk_FnSetRootLocator fn = UNK_VCALL(pObj, 0x510, Unk_FnSetRootLocator);
            Locator loc = pFrame->GetLocatorWs();
            fn(pObj, &loc);
        }
    }
    return Unk_SV(0);
}

// $script::force-push-object-move-to
// @func 0x00820010
static Unk_ScriptValue sub_0820010(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
        float f0 = it.NextFloat(10.0f, g_1520714);
        float f1 = it.NextFloat(1.0f, g_1520714);
        if (pFrame) {
            Unk_FnForceMoveTo fn = UNK_VCALL(pObj, 0x518, Unk_FnForceMoveTo);
            Locator loc = pFrame->GetLocatorWs();
            fn(pObj, &loc, f0, f1);
        }
    }
    return Unk_SV(0);
}

// $script::force-set-push-object-velocity
// @func 0x00820100
static Unk_ScriptValue sub_0820100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        void* pLinear = it.sub_0811b90(g_1647b94, g_1520714);
        void* pAngular = it.sub_0811b90(g_1647b94, g_1520714);
        if (pLinear && pAngular)
            UNK_VCALL(pObj, 0x520, Unk_FnForceVelocity)(pObj, pLinear, pAngular);
    }
    return Unk_SV(0);
}

// Push-object / slide natives talk to the object through events (sent now).

// $script::object-start-slide
// @func 0x008201c0
static Unk_ScriptValue sub_08201c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    const void* pArg = it.sub_0811b70(NULL, g_1520714);
    if (pObj && pArg) {
        float f0 = it.NextFloat(0.2f, g_1520714);
        float f1 = it.NextFloat(0.3f, g_1520714);
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 9;
        sub_0becb40((void**)&p0.m_value, (void*)pArg);
        *(float*)&p1.m_value = f0;
        p1.m_type = 6;
        *(float*)&p2.m_value = f1;
        p2.m_type = 6;
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x8b7c5ac8, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// $script::object-stop-slide
// @func 0x00820330
static Unk_ScriptValue sub_0820330(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        Unk_BoxNone(&p0);
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x3507ad42, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// One bool parameter (type 1) to a push object.  [V] shared shape of three natives.
static inline void Unk_SendPushObjectBool(ScriptArgIterator& it, StringId32 msg)
{
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        bool b = it.sub_08119d0(false, g_1520714);
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U8*)&p0.m_value = b;
        p0.m_type = 1;
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, msg, &p0, &p1, &p2, &p3);
    }
}

// $script::push-object-set-no-push-fwd
// @func 0x00820420
static Unk_ScriptValue sub_0820420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Unk_SendPushObjectBool(it, 0x9cb080af);
    return Unk_SV(0);
}

// $script::push-object-set-no-pull-bkwd
// @func 0x00820520
static Unk_ScriptValue sub_0820520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Unk_SendPushObjectBool(it, 0x4dc952a);
    return Unk_SV(0);
}

// $script::push-object-set-no-rotation
// @func 0x00820620
static Unk_ScriptValue sub_0820620(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Unk_SendPushObjectBool(it, 0xd4f7b5a1);
    return Unk_SV(0);
}

// $script::push-object-set-game-driven
// @func 0x00820720
static Unk_ScriptValue sub_0820720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        Unk_BoxNone(&p0);
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0xdb8b1cd7, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// $script::enable-push-object-dynamic-tap-registration
// @func 0x00820810
static Unk_ScriptValue sub_0820810(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 6);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    StringId32 id0 = it.NextStringId(g_1520710, g_1520714);
    float f0 = it.NextFloat(0.25f, g_1520714);
    float f1 = it.NextFloat(5.0f, g_1520714);
    float f2 = it.NextFloat(0.1f, g_1520714);
    StringId32 id1 = it.NextStringId(g_1520710, g_1520714);
    if (pObj)
        UNK_VCALL(pObj, 0x530, Unk_FnDynamicTaps)(pObj, id0, id1, f0, f1, f2);
    return Unk_SV(0);
}

// $script::disable-push-object-dynamic-tap-registration
// @func 0x00820910
static Unk_ScriptValue sub_0820910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        Unk_BoxNone(&p0);
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x168f379c, &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// $script::push-object-apply-force
// @func 0x00820a00
// Force along the locator's local Z axis (only when the magnitude is > 0).
static Unk_ScriptValue sub_0820a00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float force = it.NextFloat(0.0f, g_1520714);
    if (pObj && pFrame && force > 0.0f) {
        Unk_FnApplyForce fn = UNK_VCALL(pObj, 0x5b0, Unk_FnApplyForce);
        Unk_Vec4 dir = Unk_FrameAxisZWs(pFrame);
        fn(pObj, &dir, 0, force);
    }
    return Unk_SV(0);
}

// $script::get-push-object-linear-delta
// @func 0x00820b40
static Unk_ScriptValue sub_0820b40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float result = 0.0f;
    U64 bits = 0;
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        Unk_BoxNone(&p0);
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x1c3f838, &p0, &p1, &p2, &p3);
        result = sub_0bed080(Unk_AsBoxed(&ret), 0.0f);
        return Unk_SVFloat(result);
    }
    return Unk_SV(bits);
}

// $script::get-push-object-rotation-delta-deg
// @func 0x00820c50
static Unk_ScriptValue sub_0820c50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float result = 0.0f;
    U64 bits = 0;
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        Unk_BoxNone(&p0);
        Unk_BoxNone(&p1);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        Unk_SendToObject(&ret, pObj, 0x9ad8cfa3, &p0, &p1, &p2, &p3);
        result = sub_0bed080(Unk_AsBoxed(&ret), 0.0f);
        return Unk_SVFloat(result);
    }
    return Unk_SV(bits);
}

// $script::make-player-pass-through
// @func 0x00820d60
// Collision layer 0xc on the object's rigid body (vtable +0x388), else on its
// composite body.
static Unk_ScriptValue sub_0820d60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    if (Process* pObj = it.sub_0812890(g_1520710, g_1520714)) {
        if (UNK_VCALL(pObj, 0x388, Unk_FnGetBody)(pObj)) {
            sub_0909670(UNK_VCALL(pObj, 0x388, Unk_FnGetBody)(pObj), 0xc);
        } else if (void* pComposite = Unk_ObjComposite(pObj)) {
            sub_091dd60(pComposite, 0xc);
        }
    }
    return Unk_SV(0);
}

// UNRESOLVED: the sin/cos call sites also zero esi (a third _FSin argument?);
// compat/math.h declares two parameters.

// $script::sin
// @func 0x00820e10
static Unk_ScriptValue sub_0820e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float r = sinf(it.NextFloat(0.0f, g_1520714));
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::cos
// @func 0x00820e80
static Unk_ScriptValue sub_0820e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float r = cosf(it.NextFloat(0.0f, g_1520714));
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::tan
// @func 0x00820ef0
static Unk_ScriptValue sub_0820ef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_ScriptValue r;
    r.m_u64 = 0;
    r.m_float = tanf(it.NextFloat(0.0f, g_1520714));
    return r;
}

// Clamp to [-1, 1] as compiled: vmaxss with -1, then 1 when !(x <= 1).  [V]
static inline float Unk_ClampUnit(float x)
{
    return x <= 1.0f ? (x > -1.0f ? x : -1.0f) : 1.0f;
}

// $script::arcsin
// @func 0x00820f60
static Unk_ScriptValue sub_0820f60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float r = asinf(Unk_ClampUnit(it.NextFloat(0.0f, g_1520714)));
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::arccos
// @func 0x00820ff0
static Unk_ScriptValue sub_0820ff0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float r = acosf(Unk_ClampUnit(it.NextFloat(0.0f, g_1520714)));
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::arctan
// @func 0x00821080
static Unk_ScriptValue sub_0821080(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float r = atanf(it.NextFloat(0.0f, g_1520714));
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::arctan2
// @func 0x008210f0
static Unk_ScriptValue sub_08210f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float y = it.NextFloat(0.0f, g_1520714);
    float x = it.NextFloat(1.0f, g_1520714);
    float r = atan2f(y, x);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::vector-magnitude
// @func 0x00821180
static Unk_ScriptValue sub_0821180(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* v = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    if (v)
        return Unk_SVFloat(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v->m, v->m))));   // Q14: swapped-pair add order
    return Unk_SV(0);
}

// $script::vector-normalize
// @func 0x00821250
// With a second argument, that vector is returned when the length is ~0.
static Unk_ScriptValue sub_0821250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* v = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    Unk_Vec4* result = NULL;
    if (v) {
        Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        if (it.sub_0811990(p)) {
            __m128 r;
            if (it.m_argc >= 2) {
                const Unk_Vec4* pFallback = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
                __m128 n = UnkV_Dot3P(v->m, v->m);   // Q14: swapped-pair add order
                __m128 inv = UnkV_RsqrtNR(n);
                if (pFallback)
                    r = _mm_blendv_ps(pFallback->m, _mm_mul_ps(v->m, inv), _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
                else
                    r = _mm_mul_ps(v->m, inv);
            } else {
                r = _mm_mul_ps(v->m, UnkV_RsqrtNR(UnkV_Dot3P(v->m, v->m)));   // Q14: swapped-pair add order
            }
            result = p;
            p->m = r;
        }
    }
    return Unk_SVPtr(result);
}

// $script::vector-add
// @func 0x008213f0
static Unk_ScriptValue sub_08213f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* a = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    const Unk_Vec4* b = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    Unk_Vec4* result = NULL;
    if (a && b) {
        Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        if (it.sub_0811990(p)) {
            result = p;
            p->m = _mm_add_ps(a->m, b->m);
        }
    }
    return Unk_SVPtr(result);
}

// $script::vector-sub
// @func 0x008214c0
static Unk_ScriptValue sub_08214c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* a = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    const Unk_Vec4* b = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    Unk_Vec4* result = NULL;
    if (a && b) {
        Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        if (it.sub_0811990(p)) {
            result = p;
            p->m = _mm_sub_ps(a->m, b->m);
        }
    }
    return Unk_SVPtr(result);
}

// $script::vector-dot
// @func 0x00821590
static Unk_ScriptValue sub_0821590(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* a = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    const Unk_Vec4* b = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    if (a && b)
        return Unk_SVFloat(_mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(a->m, b->m))));   // Q14: swapped-pair add order
    return Unk_SV(0);
}

// $script::vector-cross
// @func 0x00821640
static Unk_ScriptValue sub_0821640(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* a = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    const Unk_Vec4* b = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    Unk_Vec4* result = NULL;
    if (a && b) {
        Unk_Vec4* p = (Unk_Vec4*)Unk_ScriptTempAlloc(0x10);
        if (it.sub_0811990(p)) {
            result = p;
            __m128 t = _mm_sub_ps(_mm_mul_ps(a->m, _mm_permute_ps(b->m, 9)),
                                  _mm_mul_ps(_mm_permute_ps(a->m, 9), b->m));
            p->m = _mm_permute_ps(t, 9);
        }
    }
    return Unk_SVPtr(result);
}

// $script::cross-product
// @func 0x00821730
// Three-float version of vector-cross (required arguments, 12-byte result).
static Unk_ScriptValue sub_0821730(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec3f* a = (const Unk_Vec3f*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec3f* b = (const Unk_Vec3f*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec3f* result = NULL;
    if (a && b) {
        Unk_Vec3f* p = (Unk_Vec3f*)Unk_ScriptTempAlloc(0xc);
        p->x = a->y * b->z - a->z * b->y;
        p->y = a->z * b->x - a->x * b->z;
        p->z = a->x * b->y - a->y * b->x;
        if (it.sub_0811990(p))
            result = p;
    }
    return Unk_SVPtr(result);
}

// $script::get-local-x
// @func 0x00821840
// X axis of a rotation quaternion, as three floats.
static Unk_ScriptValue sub_0821840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* q = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec3f* result = NULL;
    if (q) {
        Unk_Vec3f* p = (Unk_Vec3f*)Unk_ScriptTempAlloc(0xc);
        __m128 v = Unk_QuatAxisX(q->m);
        p->x = _mm_cvtss_f32(v);
        p->y = _mm_cvtss_f32(_mm_permute_ps(v, 1));
        p->z = _mm_cvtss_f32(_mm_permute_ps(v, 2));
        if (it.sub_0811990(p))
            result = p;
    }
    return Unk_SVPtr(result);
}

// $script::get-local-y
// @func 0x00821960
static Unk_ScriptValue sub_0821960(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* q = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec3f* result = NULL;
    if (q) {
        Unk_Vec3f* p = (Unk_Vec3f*)Unk_ScriptTempAlloc(0xc);
        __m128 v = Unk_QuatAxisY(q->m);
        p->x = _mm_cvtss_f32(v);
        p->y = _mm_cvtss_f32(_mm_permute_ps(v, 1));
        p->z = _mm_cvtss_f32(_mm_permute_ps(v, 2));
        if (it.sub_0811990(p))
            result = p;
    }
    return Unk_SVPtr(result);
}

// $script::get-local-z
// @func 0x00821a80
// Z axis of a quaternion as a new 12-byte point.
static Unk_ScriptValue sub_0821a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Unk_Vec4* pRot = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float* r = NULL;
    if (pRot) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        float* p = (float*)sub_0c81270(0xc, &ctx, 0x10);
        __m128 z = Unk_QuatAxisZ(pRot->m);
        p[0] = _mm_cvtss_f32(z);
        p[1] = _mm_cvtss_f32(UnkV_Splat1(z));
        p[2] = _mm_cvtss_f32(UnkV_Splat2(z));
        r = NULL;
        if (it.sub_0811990(p))
            r = p;
    }
    return Unk_SVPtr(r);
}

// $script::transform-vector-local-to-world
// @func 0x00821ba0
// Quirk kept: the result is returned even when sub_0811990 reports an error.
static Unk_ScriptValue sub_0821ba0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pVec = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Locator loc = pFrame->GetLocatorWs();
    __m128 v = UnkQ_Rotate(loc.m_rot.m, pVec->m);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = v;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::transform-vector-world-to-local
// @func 0x00821cc0
static Unk_ScriptValue sub_0821cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pVec = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Locator loc = pFrame->GetLocatorWs();
    __m128 v = Unk_InvRotateVQ(loc.m_rot.m, pVec->m);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = v;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::transform-point-local-to-world
// @func 0x00821de0
static Unk_ScriptValue sub_0821de0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pPt = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Locator loc = pFrame->GetLocatorWs();
    __m128 v = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, pPt->m), loc.m_pos.m);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = v;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::transform-point-world-to-local
// @func 0x00821f00
static Unk_ScriptValue sub_0821f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pPt = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    Locator loc = pFrame->GetLocatorWs();
    __m128 d = _mm_sub_ps(pPt->m, loc.m_pos.m);
    __m128 v = Unk_InvRotateVQ(loc.m_rot.m, d);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = v;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::offset-position
// @func 0x00822020
// point + offset.  Quirk kept: the offset is loaded as (x, y, z, y), so lane 3
// of the result is point.w + offset.y.
static Unk_ScriptValue sub_0822020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_Vec4* pPt = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pOff = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4* r = NULL;
    if (pPt && pOff) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        r = NULL;
        if (it.sub_0811990(p)) {
            r = p;
            p->m = _mm_add_ps(_mm_setr_ps(pOff[0], pOff[1], pOff[2], pOff[1]), pPt->m);
        }
    }
    return Unk_SVPtr(r);
}

// $script::perlin-noise
// @func 0x00822100
static Unk_ScriptValue sub_0822100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    float persistence = it.NextFloat(1.0f, g_1520714);
    I32 octaves = it.sub_08119f0(1, g_1520714);
    float r = sub_0c72a80(&g_1aa4950, x, y, persistence, octaves);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::blend-position
// @func 0x008221c0
// a + clamp(t, 0, 1) * (b - a); no sub_0811990 check on the new point.
static Unk_ScriptValue sub_08221c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const Unk_Vec4* pA = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pB = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float t = it.NextFloat(0.0f, g_1520714);
    Unk_Vec4* p = NULL;
    if (pA && pB) {
        t = Unk_Clamp01(t);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        __m128 a = pA->m;
        p->m = _mm_add_ps(a, _mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(pB->m, a)));
    }
    return Unk_SVPtr(p);
}

// $script::blend-rotation
// @func 0x008222b0
static Unk_ScriptValue sub_08222b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const Unk_Vec4* pA = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pB = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float t = it.NextFloat(0.0f, g_1520714);
    Unk_Vec4* p = NULL;
    if (pA && pB) {
        t = Unk_Clamp01(t);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        *p = sub_0cd19b0(*pA, *pB, Unk_Vec4(_mm_set1_ps(t)));
    }
    return Unk_SVPtr(p);
}

// $script::blend-locator
// @func 0x008223b0
// New BoundFrame: position lerp and rotation slerp of the two world locators.
static Unk_ScriptValue sub_08223b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    BoundFrame* pA = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* pB = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float t = it.NextFloat(0.0f, g_1520714);
    BoundFrame* pFrame = NULL;
    if (pA && pB) {
        t = Unk_Clamp01(t);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        void* mem = sub_0c81270(0x60, &ctx, 0x10);
        pFrame = new (mem) BoundFrame();
        __m128 posA = pA->GetLocatorWs().m_pos.m;
        __m128 posB = pB->GetLocatorWs().m_pos.m;
        __m128 tv = _mm_set1_ps(t);
        Unk_Vec4 pos;
        pos.m = _mm_add_ps(posA, _mm_mul_ps(tv, _mm_sub_ps(posB, posA)));
        pFrame->sub_0a7c000(pos);
        Unk_Vec4 rotA = pA->GetLocatorWs().m_rot;
        Unk_Vec4 rotB = pB->GetLocatorWs().m_rot;
        Unk_Vec4 tt;
        tt.m = tv;
        Unk_Vec4 rot = sub_0cd19b0(rotA, rotB, tt);
        pFrame->sub_0a7c0a0(rot);
    }
    return Unk_SVPtr(pFrame);
}

// $script::freeze-binding-when-non-physical
// @func 0x00822570
static Unk_ScriptValue sub_0822570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    if (pObj)
        sub_07e62b0(pObj, b);
    return Unk_SV(0);
}

// $script::current-time
// @func 0x00822600
// Frame count of a clock in seconds (300 ticks per second).
static Unk_ScriptValue sub_0822600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 clock = (U32)it.sub_0812000(Unk_DefaultClock(), g_1520714);
    float r = (float)*(const I32*)(Unk_ClockAt(clock) + 0x58) / 300.0f;
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::elapsed-time
// @func 0x008226a0
// Frame delta of a clock (the float bits are returned as loaded).
static Unk_ScriptValue sub_08226a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 clock = (U32)it.sub_0812000(Unk_DefaultClock(), g_1520714);
    U32 bits = *(const U32*)(Unk_ClockAt(clock) + 0x60);
    return Unk_SV(bits);
}

// $script::units-per-frame
// @func 0x00822720
static Unk_ScriptValue sub_0822720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float units = it.NextFloat(0.0f, g_1520714);
    U32 clock = (U32)it.sub_0812000(Unk_DefaultClock(), g_1520714);
    float r = units * *(const float*)(Unk_ClockAt(clock) + 0x60);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::units-per-second
// @func 0x008227d0
// units / dt, 0 when dt <= 0.001.
static Unk_ScriptValue sub_08227d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float units = it.NextFloat(0.0f, g_1520714);
    U32 clock = (U32)it.sub_0812000(Unk_DefaultClock(), g_1520714);
    float dt = *(const float*)(Unk_ClockAt(clock) + 0x60);
    Unk_ScriptValue r = Unk_SV(0);
    if (dt > 0.001f)
        r = Unk_SVFloat(units / dt);
    return r;
}

// $script::spawn-effect
// @func 0x00822880
// Spawns a particle effect owned by a process (by user id); returns the U64
// particle handle, 0 on failure.
static Unk_ScriptValue sub_0822880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 effect = it.NextStringId(g_1520710, g_1520714);
    StringId32 owner = it.NextStringId(g_1520710, g_1520714);
    U64 h = 0;
    if (effect) {
        Process* p = sub_0a7a3d0(&g_1769bb0, owner);
        Unk_ProcessHandleRec* rec = NULL;
        U32 pid = 0;
        if (p) {
            rec = p->m_pHandle;
            pid = p->field_8c;
        }
        Unk_ParticleRef r = sub_08cfeb0(g_16970f0, effect, rec, pid,
            "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-funcs.cpp", 0x12b5);
        h = 0;
        if (r.m_p && r.m_gen)
            h = Unk_EncodeParticle(r);
    }
    return Unk_SV(h);
}

// $script::part-module-loaded?
// @func 0x00822970
static Unk_ScriptValue sub_0822970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 name = it.NextStringId(g_1520710, g_1520714);
    bool r = sub_08c2f90(g_16970f0 + 0x48, name);
    return Unk_SV(r);
}

// $script::spawn-particles-at-attach
// @func 0x008229e0
static Unk_ScriptValue sub_08229e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return sub_08229f0(argc, argv, self, 1);
}

// (no native name) shared body of spawn-particles-at-attach (kind 1) and
// spawn-particles-at-joint (kind 2)
// @func 0x008229f0
// Arguments [V]: effect, game object, attach/joint index, owner process
// (optional), flags, string id, u32, offset (optional), u32, euler angles
// (optional).  The spawn goes through the object's particle component at +0x160.
Unk_ScriptValue sub_08229f0(int argc, Unk_ScriptValue* argv, const void* self, int kind)
{
    ScriptArgIterator it(argc, argv, self, 3);
    StringId32 effect = it.NextStringId(g_1520710, g_1520714);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    U32 index = it.sub_0811a90(0, g_1520714);
    Process* pOwner = it.sub_0812670(g_1647b94, g_1520714);
    U32 flags = it.sub_0811a10(0, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    U32 a = it.sub_0811a10(0, g_1520714);
    const Unk_Vec4* pOffset = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    U32 b = it.sub_0811a10(0, g_1520714);
    const Unk_Vec4* pAngles = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    U64 h = 0;
    if (effect && pObj) {
        Unk_PartSpawnInfo info;
        sub_07b8180(&info, 0x68a84033, effect, pObj, 0, (flags & 0x10) >> 4, pOwner);
        void* pSkel = sub_07dcc00(pObj);
        info.field_70 = id;
        info.field_a0 = pOffset ? pOffset->m : _mm_setzero_ps();
        Unk_Vec4 rot;
        if (pAngles) {
            __m128 v = pAngles->m;
            rot = sub_0cd1360(_mm_cvtss_f32(v), _mm_cvtss_f32(_mm_movehdup_ps(v)),
                              _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))), 0);
        } else {
            rot = sub_0cd1360(0.0f, 0.0f, 0.0f, 0);
        }
        info.field_b0 = rot.m;
        info.field_d4 = flags | 1;
        info.field_90 = a;
        info.field_94 = b;
        if (index && (kind == 1 || pSkel)) {
            if (kind == 1)
                info.field_6c = index;
            else
                info.field_68 = index;
        }
        Unk_GoParticles* pParts = *(Unk_GoParticles**)((U8*)pObj + 0x160);
        pParts->vtbl->slot_40(pParts, &info);
        Unk_ParticleRef r = pParts->vtbl->slot_60(pParts);
        if (r.m_p && r.m_gen) {
            h = Unk_EncodeParticle(r);
        } else {
            h = 0;
            it.sub_08118f0("spawn-particles-at-%s: Particle effect '%s' failed to spawn!\n",
                           kind == 1 ? "attach" : "joint", "");
        }
    }
    return Unk_SV(h);
}

// $script::spawn-particles-at-joint
// @func 0x00822cc0
static Unk_ScriptValue sub_0822cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return sub_08229f0(argc, argv, self, 2);
}

// $script::spawn-particles-at-bound-frame
// @func 0x00822cd0
static Unk_ScriptValue sub_0822cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 effect = it.NextStringId(g_1520710, g_1520714);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 owner = it.NextStringId(g_1520710, g_1520714);
    U64 h = 0;
    if (effect && pFrame) {
        Process* p = sub_0a7a3d0(&g_1769bb0, owner);
        U32 pid = 0;
        Unk_ProcessHandleRec* rec = NULL;
        if (p) {
            rec = p->m_pHandle;
            pid = p->field_8c;
        }
        Unk_ParticleRef r = sub_08cffe0(g_16970f0, pFrame, effect, rec, pid,
            "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/nd-script-funcs.cpp", 0x12d6);
        h = 0;
        if (r.m_p && r.m_gen)
            h = Unk_EncodeParticle(r);
    }
    return Unk_SV(h);
}

// $script::kill-particles
// @func 0x00822de0
static Unk_ScriptValue sub_0822de0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 h = it.sub_0811a50(0, g_1520714);
    if ((U32)h < *(const U32*)(g_16970f0 + 0x9b0)) {
        Unk_ParticleRef r = Unk_DecodeParticle(h);
        bool b = it.sub_08119d0(false, g_1520714);
        sub_08ce0a0(g_16970f0, &r, b);
    } else {
        sub_0776d40(&g_1642b90, "kill-particles: passed an invalid particle handle! 0x%.16x\n", h);
    }
    return Unk_SV(0);
}

// $script::set-effect-bound-frame
// @func 0x00822ec0
static Unk_ScriptValue sub_0822ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    const BoundFrame* pFrame = (const BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    bool ok = false;
    if (pFrame && r.m_p && r.m_gen)
        ok = sub_08cf1b0(g_16970f0, &r, pFrame);
    return Unk_SV(ok);
}

// $script::set-effect-color-vec
// @func 0x00822fa0
static Unk_ScriptValue sub_0822fa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    Unk_Vec4 def;
    def.m = _mm_setzero_ps();
    Unk_Vec4 color = *(const Unk_Vec4*)it.sub_0812430(&def, g_1520714);
    bool ok = sub_08cf490(g_16970f0, &r, &color);
    return Unk_SV(ok);
}

// $script::set-effect-alpha
// @func 0x00823070
static Unk_ScriptValue sub_0823070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    float alpha = it.NextFloat(1.0f, g_1520714);
    bool ok = sub_08cf520(g_16970f0, &r, alpha);
    return Unk_SV(ok);
}

// $script::set-effect-time-scale
// @func 0x00823130
static Unk_ScriptValue sub_0823130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    float scale = it.NextFloat(1.0f, g_1520714);
    bool ok = sub_08cf5a0(g_16970f0, &r, scale);
    return Unk_SV(ok);
}

// $script::set-effect-camera-attached
// @func 0x008231f0
static Unk_ScriptValue sub_08231f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    bool a = it.sub_08119d0(false, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    bool ok = sub_08cee40(g_16970f0, &r, a, b);
    return Unk_SV(ok);
}

// $script::set-effect-float
// @func 0x008232c0
static Unk_ScriptValue sub_08232c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    U32 id = it.sub_0811a90(0, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    bool ok = sub_08ce1a0(g_16970f0, &r, id, f);
    return Unk_SV(ok);
}

// $script::set-effect-vector
// @func 0x00823390
static Unk_ScriptValue sub_0823390(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U64 h = it.sub_0811a50(0, g_1520714);
    Unk_ParticleRef r = Unk_DecodeParticle(h);
    U32 id = it.sub_0811a90(0, g_1520714);
    Unk_Vec4 def;
    def.m = _mm_setzero_ps();
    Unk_Vec4 v = *(const Unk_Vec4*)it.sub_0812430(&def, g_1520714);
    bool ok = sub_08ce270(g_16970f0, &r, id, &v);
    return Unk_SV(ok);
}

// $script::kill-all-particles
// @func 0x00823470
static Unk_ScriptValue sub_0823470(int, Unk_ScriptValue*, const void*)
{
    sub_08cd610(g_16970f0, 0);
    return Unk_SV(0);
}

// $script::kill-part-spawner
// @func 0x00823490
// Sends event 0x188467cc (bool param) to a part spawner process, then sets bit 2
// of byte +0x50 of the object returned by its vtable slot +0x138.  The first
// argument (spawner name) is peeked for the error message only.
static Unk_ScriptValue sub_0823490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1647b94, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U8*)&p0.m_value = b;
        p0.m_type = 1;
        Unk_BoxClear(&p1);
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0x188467cc, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        // UNRESOLVED: vtable slot +0x138 of the spawner (raw call).
        U8* q = ((U8* (*)(Process*))(*(void***)p)[0x138 / 8])(p);
        if (q)
            q[0x50] |= 4;
        return Unk_SV(1);
    }
    it.sub_08118f0("DcKillPartSpawner: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-color-vec
// @func 0x00823630
static Unk_ScriptValue sub_0823630(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    Unk_Vec4 def;
    def.m = _mm_setzero_ps();
    Unk_Vec4 color = *(const Unk_Vec4*)it.sub_0812430(&def, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_ProcessHandleRec* rec = p->m_pHandle;
        U32 pid = p->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 0xb;
        sub_0becb40((void**)&p0, &color);
        Unk_BoxClear(&p1);
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0xc519e08c, rec, pid, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartColorVec: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-alpha
// @func 0x008237f0
static Unk_ScriptValue sub_08237f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    float alpha = it.NextFloat(1.0f, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(float*)&p0.m_value = alpha;
        p0.m_type = 6;
        Unk_BoxClear(&p1);
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0x55c4007f, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartAlpha: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-time-scale
// @func 0x00823980
static Unk_ScriptValue sub_0823980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    float scale = it.NextFloat(1.0f, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(float*)&p0.m_value = scale;
        p0.m_type = 6;
        Unk_BoxClear(&p1);
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0x80ffb1c4, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartTimeScale: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-camera-attached
// @func 0x00823b10
static Unk_ScriptValue sub_0823b10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    bool a = it.sub_08119d0(false, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U8*)&p0.m_value = a;
        p0.m_type = 1;
        *(U8*)&p1.m_value = b;
        p1.m_type = 1;
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0x6fba720e, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartSpawnerCameraAttached: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-float
// @func 0x00823cb0
static Unk_ScriptValue sub_0823cb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    U32 id = it.sub_0811a90(0, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_BoxedValue p0, p1, p2, p3, ret;
        *(U32*)&p0.m_value = id;
        p0.m_type = 3;
        *(float*)&p1.m_value = f;
        p1.m_type = 6;
        Unk_BoxClear(&p2);
        Unk_BoxClear(&p3);
        sub_0a71ca0(&ret, NULL, 0, 0xbbe6f223, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartSpawnerFloat: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::set-part-spawner-vector
// @func 0x00823e50
static Unk_ScriptValue sub_0823e50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    it.sub_0811a90(0, g_1647b98);
    Process* p = it.sub_0812670(g_1520710, g_1520714);
    U32 id = it.sub_0811a90(0, g_1520714);
    Unk_Vec4 v;
    Unk_Vec4 def;
    def.m = _mm_setzero_ps();
    v = *(const Unk_Vec4*)it.sub_0812430(&def, g_1520714);
    if (p && Unk_IsPartSpawner(p)) {
        Unk_ProcessHandleRec* rec = p->m_pHandle;
        U32 pid = p->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 3;
        *(U32*)&p0.m_value = id;
        p1.m_type = 0xb;
        sub_0becb40((void**)&p1, &v);
        p2.m_type = 0;
        p3.m_type = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x51c96c5c, rec, pid, &p0, &p1, &p2, &p3);
        return Unk_SV(1);
    }
    it.sub_08118f0("DcSetPartSpawnerVector: could not find part spawner '%s'\n", "");
    return Unk_SV(0);
}

// $script::start-rumble
// @func 0x00824020
static Unk_ScriptValue sub_0824020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    I32 pad = it.sub_08119f0(0, g_1520714);
    if (id)
        sub_084b110(pad, id, 1, 1.0f, -1.0f);
    return Unk_SV(0);
}

// $script::do-rumble-ptr
// @func 0x008240c0
static Unk_ScriptValue sub_08240c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const void* pRumble = it.sub_0811b90(g_1520710, g_1520714);
    I32 pad = it.sub_08119f0(0, g_1520714);
    if (pRumble)
        sub_084b1a0(pad, pRumble, 1, 1.0f, -1.0f);
    return Unk_SV(0);
}

// $script::stop-script-rumbles
// @func 0x00824160
static Unk_ScriptValue sub_0824160(int, Unk_ScriptValue*, const void*)
{
    sub_084b400();
    return Unk_SV(0);
}

// $script::stop-rumble
// @func 0x00824170
static Unk_ScriptValue sub_0824170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    I32 pad = it.sub_08119f0(0, g_1520714);
    if (id)
        sub_084b350(pad, id);
    return Unk_SV(0);
}

// $script::set-water-clipmap-off
// @func 0x008241f0
// Overrides the bool setting at water+0x38dc with false for 60 ticks
// (owner 0x4d95edb1, priority 100).  No argument iterator.
static Unk_ScriptValue sub_08241f0(int, Unk_ScriptValue*, const void*)
{
    bool* pField = (bool*)(g_1a999a0 + 0x38dc);
    bool def = true;
    sub_0bcb980(pField, &def);
    bool value = false;
    int ticks = 0x3c;
    sub_0bca420(0x4d95edb1, pField, &value, 100, &ticks, 1.0f);
    return Unk_SV(1);
}

// $script::set-water-clipmap-parameters
// @func 0x00824250
static Unk_ScriptValue sub_0824250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 param = it.NextStringId(g_1520710, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    int mode = 0;
    float f0 = 0.0f, f1 = 0.0f, f2 = 0.0f;
    switch (param) {
    case 0x039fe354: f0 = it.NextFloat(0.0f, g_1520714); mode = 1; break;
    case 0x273b0414: f0 = it.NextFloat(0.0f, g_1520714); mode = 2; break;
    case 0xa865573e: mode = 3; break;
    case 0x6a44d617: mode = 4; break;
    case 0x1cb28274: f0 = it.NextFloat(0.0f, g_1520714); mode = 5; break;
    case 0xdc77e719: f0 = it.NextFloat(0.0f, g_1520714); mode = 6; break;
    case 0x2e76842f: f0 = it.NextFloat(0.0f, g_1520714); mode = 7; break;
    case 0xb32e16b4:
        f0 = it.NextFloat(0.0f, g_1520714);
        f1 = it.NextFloat(0.0f, g_1520714);
        f2 = it.NextFloat(0.0f, g_1520714);
        mode = 8;
        break;
    case 0x81246bda:
        f0 = it.NextFloat(0.0f, g_1520714);
        f1 = it.NextFloat(0.0f, g_1520714);
        f2 = it.NextFloat(0.0f, g_1520714);
        mode = 9;
        break;
    }
    sub_0c1a790(g_1a999a0, mode, b, f0, f1, f2);
    return Unk_SV(1);
}

// $script::set-water-clipmap-direction-distances
// @func 0x008244f0
static Unk_ScriptValue sub_08244f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(0.0f, g_1520714);
    float f2 = it.NextFloat(0.0f, g_1520714);
    sub_0c1a910(g_1a999a0, f0, f1, f2);
    return Unk_SV(1);
}

// $script::set-water-flow-direction
// @func 0x00824590
static Unk_ScriptValue sub_0824590(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Unk_Vec3f dir;
    dir.x = it.NextFloat(0.0f, g_1520714);
    dir.y = it.NextFloat(0.0f, g_1520714);
    dir.z = it.NextFloat(0.0f, g_1520714);
    sub_0c1a930(g_1a999a0, dir);
    return Unk_SV(1);
}

// $script::enable-water-portal-culling
// @func 0x00824630
static Unk_ScriptValue sub_0824630(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    U8* pUnit = (U8*)sub_0c19d40(g_1a999a0, index);
    if (pUnit)
        pUnit[0x22c] = b;
    return Unk_SV(0);
}

// $script::add-water-portal
// @func 0x008246c0
static Unk_ScriptValue sub_08246c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    void* pUnit = sub_0c19d40(g_1a999a0, index);
    bool r = false;
    if (pUnit)
        r = sub_0c16e90(pUnit, id);
    return Unk_SV(r);
}

// $script::remove-water-portal
// @func 0x00824770
static Unk_ScriptValue sub_0824770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    void* pUnit = sub_0c19d40(g_1a999a0, index);
    if (pUnit)
        sub_0c16f50(pUnit, id);
    return Unk_SV(0);
}

// $script::enable-water-exclusion-boxes
// @func 0x00824800
static Unk_ScriptValue sub_0824800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    bool b = it.sub_08119d0(true, g_1520714);
    U8* pUnit = (U8*)sub_0c19d40(g_1a999a0, index);
    if (pUnit)
        pUnit[0x2f8] = b;
    return Unk_SV(0);
}

// $script::add-water-exclusion-box
// @func 0x00824890
static Unk_ScriptValue sub_0824890(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    void* pUnit = sub_0c19d40(g_1a999a0, index);
    bool r = false;
    if (pUnit)
        r = sub_0c17020(pUnit, id);
    return Unk_SV(r);
}

// $script::remove-water-exclusion-box
// @func 0x00824940
static Unk_ScriptValue sub_0824940(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    void* pUnit = sub_0c19d40(g_1a999a0, index);
    if (pUnit)
        sub_0c170e0(pUnit, id);
    return Unk_SV(0);
}

// $script::start-water-anim
// @func 0x008249d0
static Unk_ScriptValue sub_08249d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    I32 c = it.sub_08119f0(0, g_1520714);
    I32 d = it.sub_08119f0(0, g_1520714);
    bool e = it.sub_08119d0(false, g_1520714);
    sub_0c100b0(g_1a926b0, a, b, c, d, e);
    return Unk_SV(1);
}

// $script::start-water-anim-with-spawner
// @func 0x00824aa0
static Unk_ScriptValue sub_0824aa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    StringId32 c = it.NextStringId(g_1520710, g_1520714);
    Unk_Vec4 pos = *(const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    sub_0c10170(g_1a926b0, a, b, c, &pos);
    return Unk_SV(1);
}

// $script::wait-water-anim-with-spawner
// @func 0x00824b70
// As start-water-anim-with-spawner, plus the owner of the current state-script
// instance and a 16-bit value of the current track (+0x18 -> +4); when that
// owner is alive the calling script is suspended (sub_0bbd5a0(argv)).
static Unk_ScriptValue sub_0824b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    StringId32 c = it.NextStringId(g_1520710, g_1520714);
    const Unk_Vec4* pPos = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    void* pInst = sub_0762560(sub_0761c10(), -1);
    Unk_ProcessHandle owner;
    owner.m_pRec = NULL;
    owner.m_id = 0;
    int trackArg = 0;
    if (pInst) {
        owner = sub_07747a0(pInst);
        U8* pTrack = (U8*)sub_0762610(sub_0761c10(), -1);
        trackArg = *(const I16*)(*(U8**)(pTrack + 0x18) + 4);
    }
    Unk_Vec4 pos = *pPos;
    sub_0c101e0(g_1a926b0, a, b, c, &pos, &owner, trackArg);
    if (owner.m_id && owner.m_pRec && owner.m_pRec->m_pProcess &&
        owner.m_pRec->m_pProcess->field_8c == owner.m_id)
        sub_0bbd5a0(argv);
    return Unk_SV(1);
}

// $script::stop-water-anim-water-id
// @func 0x00824cc0
static Unk_ScriptValue sub_0824cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    sub_0c102c0(g_1a926b0, id);
    return Unk_SV(1);
}

// $script::stop-water-anim-channel-id
// @func 0x00824d30
static Unk_ScriptValue sub_0824d30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    sub_0c10310(g_1a926b0, id);
    return Unk_SV(1);
}

// $script::reset-water-animated-grid
// @func 0x00824da0
static Unk_ScriptValue sub_0824da0(int, Unk_ScriptValue*, const void*)
{
    sub_0c1a750(g_1a999a0);
    return Unk_SV(1);
}

// $script::stop-water-anim-water
// @func 0x00824dc0
static Unk_ScriptValue sub_0824dc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 id = it.sub_08119f0(0, g_1520714);
    sub_0c10360(g_1a926b0, id);
    return Unk_SV(1);
}

// $script::set-water-joint-grid-active-state
// @func 0x00824e20
static Unk_ScriptValue sub_0824e20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    bool b = it.sub_08119d0(false, g_1520714);
    sub_0c19670(g_1a999a0, b);
    return Unk_SV(1);
}

// $script::set-water-relative-time
// @func 0x00824e90
static Unk_ScriptValue sub_0824e90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float t = it.NextFloat(0.0f, g_1520714);
    sub_0c19230(g_1a999a0, t);
    return Unk_SV(1);
}

// $script::set-water-waves-amplitude
// @func 0x00824ef0
// One id (0xd4eddca7) sets modes 3, 4 and 5 and then 0x63.
static Unk_ScriptValue sub_0824ef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 wave = it.NextStringId(g_1520710, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    int mode = 0;
    switch (wave) {
    case 0xc032d8de: mode = 1; break;
    case 0x3c6895f7: mode = 2; break;
    case 0x38a98840: mode = 3; break;
    case 0x35eaae99: mode = 4; break;
    case 0x312bb32e: mode = 5; break;
    case 0xb45c5587: mode = 0x64; break;
    case 0xd4eddca7:
        sub_0c1a5c0(g_1a999a0, 3, f);
        sub_0c1a5c0(g_1a999a0, 4, f);
        sub_0c1a5c0(g_1a999a0, 5, f);
        mode = 0x63;
        break;
    }
    sub_0c1a5c0(g_1a999a0, mode, f);
    return Unk_SV(1);
}

// $script::set-water-waves-velocity
// @func 0x00825050
// Unknown ids are ignored.  The velocity vector is (vx, 0, vz, 0).
static Unk_ScriptValue sub_0825050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 wave = it.NextStringId(g_1520710, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    float vx = it.NextFloat(0.0f, g_1520714);
    float vz = it.NextFloat(0.0f, g_1520714);
    int mode;
    // Q14: distinct constants written in the order that emits cmp 0x312bb32e, 0x38a98840, 0x35eaae99 [V]
    if (wave == 0x38a98840)
        mode = 3;
    else if (wave == 0x35eaae99)
        mode = 4;
    else if (wave == 0x312bb32e)
        mode = 5;
    else
        return Unk_SV(1);
    Unk_Vec4 vel;
    vel.m = _mm_setr_ps(vx, 0.0f, vz, 0.0f);
    sub_0c1a690(g_1a999a0, mode, b, &vel);
    return Unk_SV(1);
}

// $script::use-rain-intensity-values
// @func 0x00825150
static Unk_ScriptValue sub_0825150(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 8);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(0.0f, g_1520714);
    float f2 = it.NextFloat(0.0f, g_1520714);
    float f3 = it.NextFloat(0.0f, g_1520714);
    const float* pDir = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    float f4 = it.NextFloat(0.0f, g_1520714);
    float f5 = it.NextFloat(0.0f, g_1520714);
    float f6 = it.NextFloat(0.0f, g_1520714);
    Unk_Vec4 dir;
    dir.m = Unk_LoadPoint(pDir);
    sub_0c0f910(g_1a94480, &dir, f0, f1, f2, f3, f4, f5, f6);
    return Unk_SV(1);
}

// $script::use-wind-intensity-values
// @func 0x00825280
static Unk_ScriptValue sub_0825280(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 10);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(0.0f, g_1520714);
    float f2 = it.NextFloat(0.0f, g_1520714);
    float f3 = it.NextFloat(0.0f, g_1520714);
    float f4 = it.NextFloat(0.0f, g_1520714);
    float f5 = it.NextFloat(0.0f, g_1520714);
    float f6 = it.NextFloat(0.0f, g_1520714);
    float f7 = it.NextFloat(0.0f, g_1520714);
    float f8 = it.NextFloat(0.0f, g_1520714);
    const Unk_Vec3f* pDir = (const Unk_Vec3f*)it.sub_0811b90(g_1520710, g_1520714);
    sub_0a32e70(g_172e520, f0, f1, f2, f3, f4, f5, f6, f7, f8, *pDir);
    return Unk_SV(1);
}

// $script::use-rain-abstract-intensity-value
// @func 0x008253f0
static Unk_ScriptValue sub_08253f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    g_1a94480[0x548c] = 1;
    *(float*)(g_1a94480 + 0x5484) = f;
    return Unk_SV(0);
}

// $script::reset-rain-abstract-intensity
// @func 0x00825460
static Unk_ScriptValue sub_0825460(int, Unk_ScriptValue*, const void*)
{
    g_1a94480[0x548c] = 0;
    return Unk_SV(0);
}

// $script::get-wind-direction
// @func 0x00825480
static Unk_ScriptValue sub_0825480(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    Unk_Vec4* r = NULL;
    if (it.sub_0811990(p)) {
        *p = sub_0a337d0(g_172e520);
        r = p;
    }
    return Unk_SVPtr(r);
}

// $script::get-wind-speed
// @func 0x00825510
static Unk_ScriptValue sub_0825510(int, Unk_ScriptValue*, const void*)
{
    return Unk_SVFloat(sub_0a33890(g_172e520));
}

// $script::set-water-offset
// @func 0x00825530
// Quirks kept: the third (float) argument is forwarded in xmm0; the offset is
// loaded as (x, y, z, y).
static Unk_ScriptValue sub_0825530(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U32 index = it.sub_0811a10(0, g_1520714);
    const float* pOff = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    float seconds = it.NextFloat(0.0f, g_1520714);
    Unk_ScriptValue sv = Unk_SV(0);
    if (pOff) {
        Unk_Vec4 off;
        off.m = _mm_setr_ps(pOff[0], pOff[1], pOff[2], pOff[1]);
        sub_0bc7720(index, &off, seconds);
        sv = Unk_SV(1);
    }
    return sv;
}

// $script::get-water-time
// @func 0x00825600
static Unk_ScriptValue sub_0825600(int, Unk_ScriptValue*, const void*)
{
    return Unk_SVFloat(*(const float*)(g_1a999a0 + 0x5e8) + *(const float*)(g_1a999a0 + 0x5f0));
}

// $script::set-water-waves-velocity-timed
// @func 0x00825620
// Velocity (vx, 0, vz, 0) blended over `seconds` (converted to 300 Hz ticks).
static Unk_ScriptValue sub_0825620(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float vx = it.NextFloat(0.0f, g_1520714);
    float vz = it.NextFloat(0.0f, g_1520714);
    float seconds = it.NextFloat(0.0f, g_1520714);
    Unk_Vec4 vel;
    vel.m = _mm_setr_ps(vx, 0.0f, vz, 0.0f);
    // INFERRED: the tick count sits in its own 8-aligned slot (a small object)
    struct { I32 value; U32 unk; } ticks; // UNRESOLVED: second word never touched
    ticks.value = (int)(seconds * 300.0f);
    sub_0bc7620(&vel, &ticks.value);
    return Unk_SV(0);
}

// $script::clear-water-waves-velocity
// @func 0x008256e0
static Unk_ScriptValue sub_08256e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    sub_0bc76f0();
    return Unk_SV(0);
}

// $script::set-water-grid-influence
// @func 0x00825720
static Unk_ScriptValue sub_0825720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(1.0f, g_1520714);
    float f2 = it.NextFloat(0.0f, g_1520714);
    sub_0bc77e0(f0, f1, f2);
    return Unk_SV(0);
}

// $script::get-water-offset
// @func 0x008257c0
// Quirk kept: the new point is returned even when sub_0811990 fails.
static Unk_ScriptValue sub_08257c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 index = it.sub_08119f0(0, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec3f* p = (Unk_Vec3f*)sub_0c81270(0xc, &ctx, 0x10);
    if (it.sub_0811990(p))
        *p = sub_0c1a140(g_1a999a0, index);
    return Unk_SVPtr(p);
}

// $script::set-water-state
// @func 0x00825860
static Unk_ScriptValue sub_0825860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U32 index = it.sub_0811a10(0, g_1520714);
    U32 on = it.sub_0811a10(0, g_1520714);
    sub_0c19eb0(g_1a999a0, index, on != 0);
    return Unk_SV(1);
}

// $script::get-water-state
// @func 0x008258e0
static Unk_ScriptValue sub_08258e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 index = it.sub_08119f0(0, g_1520714);
    bool r = sub_0c1a030(g_1a999a0, index);
    return Unk_SV(r);
}

// $script::set-deformation-of-water-unit
// @func 0x00825950
// Reads its seven arguments and does nothing with them (compiled-out body).
static Unk_ScriptValue sub_0825950(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    it.sub_08119f0(0, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    it.NextFloat(0.0f, g_1520714);
    return Unk_SV(1);
}

// $script::use-reflections
// @func 0x00825a10
static Unk_ScriptValue sub_0825a10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 on = it.sub_0811a10(0, g_1520714);
    g_179ca70[0xee0] = on != 0;
    return Unk_SV(1);
}

// $script::use-reflection-plane
// @func 0x00825a80
static Unk_ScriptValue sub_0825a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    float a = it.NextFloat(0.0f, g_1520714);
    float b = it.NextFloat(0.0f, g_1520714);
    float c = it.NextFloat(0.0f, g_1520714);
    float d = it.NextFloat(0.0f, g_1520714);
    U32 idx = sub_0aa6500(g_179ca70);
    Unk_Vec4 plane;
    plane.m = _mm_setr_ps(a, b, c, d);
    sub_0aa66c0(g_179ca70, idx, &plane);
    sub_0aa6700(g_179ca70, 0, 6);
    return Unk_SV(1);
}

// $script::use-reflection-plane-with-bbox
// @func 0x00825b70
static Unk_ScriptValue sub_0825b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const Unk_Vec4* pPlane = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pMin = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* pMax = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4 plane = *pPlane;
    Unk_Vec4 bmin, bmax;
    bmin.m = Unk_LoadPoint(pMin);
    bmax.m = Unk_LoadPoint(pMax);
    U32 idx = sub_0aa6500(g_179ca70);
    sub_0aa66c0(g_179ca70, idx, &plane);
    sub_0aa6a90(g_179ca70, idx, &bmin, &bmax);
    sub_0aa6700(g_179ca70, 0, 7);
    return Unk_SV(1);
}

// $script::use-reflection-plane-with-corners
// @func 0x00825c90
static Unk_ScriptValue sub_0825c90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    const Unk_Vec4* pPlane = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const float* p0 = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* p1 = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* p2 = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    const float* p3 = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4 plane = *pPlane;
    Unk_Vec4 corners[4];
    corners[0].m = Unk_LoadPoint(p0);
    corners[1].m = Unk_LoadPoint(p1);
    corners[2].m = Unk_LoadPoint(p2);
    corners[3].m = Unk_LoadPoint(p3);
    U32 idx = sub_0aa6500(g_179ca70);
    sub_0aa66c0(g_179ca70, idx, &plane);
    sub_0aa6ac0(g_179ca70, idx, corners);
    sub_0aa6700(g_179ca70, 0, 8);
    return Unk_SV(1);
}

// $script::set-reflection-plane-info
// @func 0x00825e20
static Unk_ScriptValue sub_0825e20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    U32 a = it.sub_0811a90(0, g_1520714);
    U32 b = it.sub_0811a90(0, g_1520714);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(0.0f, g_1520714);
    U32 idx = sub_0aa6500(g_179ca70);
    sub_0aa6b40(g_179ca70, idx, a, b);
    sub_0aa6b10(g_179ca70, idx, f0, f1);
    sub_0aa6700(g_179ca70, 0, 0xc);
    return Unk_SV(1);
}

// $script::force-reflections
// @func 0x00825f00
// Same flag as use-reflections (+0xee0), read as I32.
static Unk_ScriptValue sub_0825f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 on = it.sub_08119f0(0, g_1520714);
    g_179ca70[0xee0] = on != 0;
    return Unk_SV(1);
}

// $script::set-rain-state
// @func 0x00825f70
static Unk_ScriptValue sub_0825f70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    bool on = it.sub_08119f0(0, g_1520714) != 0;
    sub_0c14520(g_1a94480, on, 0);
    sub_0c14520(g_1a94480, on, 1);
    return Unk_SV(1);
}

// $script::set-rain-ripples-state
// @func 0x00826000
static Unk_ScriptValue sub_0826000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 on = it.sub_08119f0(0, g_1520714);
    g_1a93220[0x1150] = on != 0;
    return Unk_SV(1);
}

// $script::add-ripple
// @func 0x00826070
// Position (x, 0, z); the third argument is passed after a constant 1.0.
static Unk_ScriptValue sub_0826070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float x = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    float f = it.NextFloat(1.0f, g_1520714);
    Unk_Vec3f pos;
    pos.x = x;
    pos.y = 0.0f;
    pos.z = z;
    sub_0c119a0(g_1a93220, &pos, 0, 0, 1.0f, f);
    return Unk_SV(1);
}

// $script::add-line-ripple
// @func 0x00826130
static Unk_ScriptValue sub_0826130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    float x0 = it.NextFloat(0.0f, g_1520714);
    float z0 = it.NextFloat(0.0f, g_1520714);
    float x1 = it.NextFloat(0.0f, g_1520714);
    float z1 = it.NextFloat(0.0f, g_1520714);
    float f = it.NextFloat(1.0f, g_1520714);
    Unk_Vec3f a, b;
    a.x = x0;
    a.y = 0.0f;
    a.z = z0;
    b.x = x1;
    b.y = 0.0f;
    b.z = z1;
    sub_0c12380(g_1a93220, &a, &b, f);
    return Unk_SV(1);
}

// $script::set-ripples-center-and-scale
// @func 0x00826230
// The scale goes to two members (+0x1154, +0x948) before the center is set.
static Unk_ScriptValue sub_0826230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float x = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    float scale = it.NextFloat(15.0f, g_1520714);
    Unk_Vec3f c;
    c.x = x;
    c.y = 0.0f;
    *(float*)(g_1a93220 + 0x1154) = scale;
    c.z = z;
    *(float*)(g_1a93220 + 0x948) = scale;
    sub_0c12300(g_1a93220, &c);
    return Unk_SV(1);
}

// $script::set-ripples-values
// @func 0x008262f0
// Defaults 0.96, 0.8, 10, 0.8, 0.8.  The rest of the 0x810-byte block is left
// uninitialised except the zeroed members (INFERRED: a partial constructor).
static Unk_ScriptValue sub_08262f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    Unk_RippleValues v;
    v.field_00 = 0;
    v.field_0c[0] = 0;
    v.field_0c[1] = 0;
    v.field_0c[2] = 0;
    v.field_0c[3] = 0;
    v.field_1c = 0;
    v.field_40 = 0;
    v.field_20[0] = it.NextFloat(0.96f, g_1520714);
    v.field_20[1] = it.NextFloat(0.8f, g_1520714);
    v.field_20[2] = it.NextFloat(10.0f, g_1520714);
    v.field_20[3] = it.NextFloat(0.8f, g_1520714);
    v.field_20[4] = it.NextFloat(0.8f, g_1520714);
    sub_0c122d0(g_1a93220, &v);
    return Unk_SV(1);
}

// $script::set-time-to-dry-period
// @func 0x00826410
static Unk_ScriptValue sub_0826410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float t = it.NextFloat(0.0f, g_1520714);
    sub_0a35410(g_172e520, t);
    return Unk_SV(1);
}

// $script::set-character-wet-mask-value
// @func 0x00826470
static Unk_ScriptValue sub_0826470(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 id = it.sub_08119f0(0, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    sub_0a35b40(g_172e520, id, f, 0);
    return Unk_SV(1);
}

// $script::set-character-wet-mask-state
// @func 0x008264f0
static Unk_ScriptValue sub_08264f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 id = it.sub_08119f0(0, g_1520714);
    I32 on = it.sub_08119f0(0, g_1520714);
    sub_0a34730(g_172e520, id, on != 0, 0);
    return Unk_SV(1);
}

// $script::set-character-wet-mask
// @func 0x00826580
// The first float argument is passed last (xmm4).
static Unk_ScriptValue sub_0826580(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 id = it.sub_08119f0(0, g_1520714);
    float f0 = it.NextFloat(0.0f, g_1520714);
    float f1 = it.NextFloat(0.0f, g_1520714);
    float f2 = it.NextFloat(0.0f, g_1520714);
    float f3 = it.NextFloat(0.0f, g_1520714);
    float f4 = it.NextFloat(0.0f, g_1520714);
    sub_0a35a10(g_172e520, id, 0, 0, f1, f2, f3, f4, f0);
    return Unk_SV(1);
}

// $script::set-max-character-wetness
// @func 0x00826670
static Unk_ScriptValue sub_0826670(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    *(float*)(g_172e520 + 0x2824) = f;
    return Unk_SV(1);
}

// $script::make-character-more-wet
// @func 0x008266e0
static Unk_ScriptValue sub_08266e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 id = it.sub_08119f0(0, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    sub_0a35cc0(g_172e520, id, f);
    return Unk_SV(1);
}

// $script::set-dry-iterations
// @func 0x00826760
static Unk_ScriptValue sub_0826760(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    *(U32*)(g_172e520 + 0xf950) = it.sub_0811a10(1, g_1520714);
    return Unk_SV(0);
}

// $script::is-water-pat?
// @func 0x008267c0
// Bit 14 of a pat (surface) value.
static Unk_ScriptValue sub_08267c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 pat = it.sub_0811a10(0, g_1520714);
    return Unk_SV((pat >> 14) & 1);
}

// $script::use-material-from-water-unit
// @func 0x00826820
static Unk_ScriptValue sub_0826820(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U32 a = it.sub_0811a10(0, g_1520714);
    U32 b = it.sub_0811a10(0, g_1520714);
    sub_0c1a3e0(g_1a999a0, a, b);
    return Unk_SV(1);
}

// $script::set-parameter-id-for-water-unit
// @func 0x008268a0
static Unk_ScriptValue sub_08268a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U32 a = it.sub_0811a10(0, g_1520714);
    U32 b = it.sub_0811a10(0, g_1520714);
    sub_0c19fa0(g_1a999a0, a, b);
    return Unk_SV(1);
}

// $script::override-settings-for-water-unit
// @func 0x00826920
// Mode from a symbol: 0x473fad3d -> 4, 0x1f21598 -> 2, 0x9d1dffdc -> 3; any other
// symbol skips the call.
static Unk_ScriptValue sub_0826920(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U32 a = it.sub_0811a10(0, g_1520714);
    U32 b = it.sub_0811a10(0, g_1520714);
    StringId32 kind = it.NextStringId(g_1520710, g_1520714);
    int mode = 2;
    switch (kind) {   // Q14: cases written in reverse of the emitted compare order [V]
    case 0x9d1dffdc: mode = 3; break;
    case 0x01f21598: break;
    case 0x473fad3d: mode = 4; break;
    default:
        return Unk_SV(1);
    }
    sub_0c1a450(g_1a999a0, a, b, mode);
    return Unk_SV(1);
}

// $script::set-state-character-accumulates-snow-from-ground
// @func 0x008269f0
static Unk_ScriptValue sub_08269f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 on = it.sub_08119f0(0, g_1520714);
    sub_0a37ca0(g_172e520, on != 0);
    return Unk_SV(1);
}

// $script::set-state-character-accumulates-snow-from-sky
// @func 0x00826a60
static Unk_ScriptValue sub_0826a60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 on = it.sub_08119f0(0, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    sub_0a37cd0(g_172e520, on != 0);
    sub_0a35510(g_172e520, f);
    return Unk_SV(1);
}

// $script::set-state-character-accumulates-from-water
// @func 0x00826b00
static Unk_ScriptValue sub_0826b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 on = it.sub_08119f0(0, g_1520714);
    sub_0a37d00(g_172e520, on != 0);
    return Unk_SV(1);
}

// $script::set-ground-prints-type
// @func 0x00826b70
// Unconditional assert ("0"): ground prints are not supported in this build.
static Unk_ScriptValue DcGroundPrintsType(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    it.sub_08119f0(0, g_1520714);
    RECON_ASSERT(false, "0", UNK_NDSF_FILE, "DcGroundPrintsType", 0x17cd);
    return Unk_SV(1);
}

// $script::ground-prints-enable
// @func 0x00826c00
static Unk_ScriptValue DcGroundPrintsEnable(int argc, Unk_ScriptValue* argv, const void* self)
{
    RECON_ASSERT(false, "0", UNK_NDSF_FILE, "DcGroundPrintsEnable", 0x17d4);
    return Unk_SV(1);
}

// $script::ground-prints-disable
// @func 0x00826c40
static Unk_ScriptValue DcGroundPrintsDisable(int argc, Unk_ScriptValue* argv, const void* self)
{
    RECON_ASSERT(false, "0", UNK_NDSF_FILE, "DcGroundPrintsDisable", 0x17db);
    return Unk_SV(1);
}

// $script::spawn-snow-disturb
// @func 0x00826c80
// Reads the frame and a float, then computes a random direction (sin / cos of
// 2*pi*rand) whose consumer is compiled out: nothing is spawned in this build.
// UNRESOLVED: the spawn call (removed by the compiler / build config).
static Unk_ScriptValue DcSpawnSnowDisturb(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* boundFrame = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float f = it.NextFloat(0.0f, g_1520714);
    (void)f;
    RECON_ASSERT(boundFrame, "boundFrame", UNK_NDSF_FILE, "DcSpawnSnowDisturb", 0x17e6);
    Locator loc = boundFrame->GetLocatorWs();
    (void)loc;
    float angle = sub_0c6f700() * 3.14159274f;
    angle += angle;
    volatile float s = sinf(angle);   // INFERRED: kept as in the image (results unused)
    volatile float c = cosf(angle);
    (void)s;
    (void)c;
    return Unk_SV(0);
}

// $script::set-shader-material-param
// @func 0x00826d70
// Reads (object name, parameter name, values...) and always reports failure:
// material parameters cannot be set in this build.
static Unk_ScriptValue sub_0826d70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const char* objName = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    const char* paramName = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    for (int i = 2; i < argc; ++i)
        it.sub_0811b90(g_1520710, g_1520714);
    it.sub_08118f0("set-shader-material-param - failed to set %s in %s\n", paramName, objName);
    return Unk_SV(0);
}

// $script::set-single-shader-instance-param
// @func 0x00826e40
// Parameter symbol -> (row, col) of the object's 4x4 shader-instance parameter
// block (16 symbols; row 0 uv/blend, 1 diffuse colour, 2 anim, 3 lighting).
static Unk_ScriptValue sub_0826e40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (!pObj)
        return Unk_SV(0);
    StringId32 param = it.NextStringId(g_1520710, g_1520714);
    float value = it.NextFloat(0.0f, g_1520714);
    int row, col;
    switch (param) {
    case 0xccb39f64: row = 0; col = 0; break;
    case 0xc87282d3: row = 0; col = 1; break;
    case 0xc531a40a: row = 0; col = 2; break;
    case 0xf4fc22d9: row = 0; col = 3; break;
    case 0xcd6b33e3: row = 1; col = 0; break;
    case 0xc9aa2e54: row = 1; col = 1; break;
    case 0xc4e9088d: row = 1; col = 2; break;
    case 0xf5248e5e: row = 1; col = 3; break;
    case 0xcf02c66a: row = 2; col = 0; break;
    case 0xcbc3dbdd: row = 2; col = 1; break;
    case 0xc680fd04: row = 2; col = 2; break;
    case 0xf74d7bd7: row = 2; col = 3; break;
    case 0xceda6aed: row = 3; col = 0; break;
    case 0xca1b775a: row = 3; col = 1; break;
    case 0xc7585183: row = 3; col = 2; break;
    case 0xf695d750: row = 3; col = 3; break;
    default:
        goto fail;
    }
    if (sub_07e4080(pObj, row, col, value))
        return Unk_SV(1);
fail:
    it.sub_08118f0("set-single-shader-instance-param - failed to set %s in %s\n", "", pObj->vf_30());
    return Unk_SV(0);
}

// $script::set-shader-instance-param
// @func 0x008270c0
// Sets a whole row (four floats); the four setters all run before the results
// are tested.
static Unk_ScriptValue sub_08270c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 6);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (!pObj)
        return Unk_SV(0);
    StringId32 param = it.NextStringId(g_1520710, g_1520714);
    float v0 = it.NextFloat(0.0f, g_1520714);
    float v1 = it.NextFloat(0.0f, g_1520714);
    float v2 = it.NextFloat(0.0f, g_1520714);
    float v3 = it.NextFloat(0.0f, g_1520714);
    int row;
    switch (param) {
    case 0x80b95849: row = 0; break;
    case 0x847845fe: row = 1; break;
    case 0x893b6327: row = 2; break;
    case 0x8dfa7e90: row = 3; break;
    default:
        goto fail;
    }
    {
        bool ok0 = sub_07e4080(pObj, row, 0, v0);
        bool ok1 = sub_07e4080(pObj, row, 1, v1);
        bool ok2 = sub_07e4080(pObj, row, 2, v2);
        bool ok3 = sub_07e4080(pObj, row, 3, v3);
        if (ok0 && ok1 && ok2 && ok3)
            return Unk_SV(1);
    }
fail:
    it.sub_08118f0("set-shader-instance-param - failed to set %s in %s\n", "", pObj->vf_30());
    return Unk_SV(0);
}

// $script::set-shader-instance-uv-offset
// @func 0x00827380
static Unk_ScriptValue sub_0827380(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (!pObj)
        return Unk_SV(0);
    float u = it.NextFloat(0.0f, g_1520714);
    float v = it.NextFloat(0.0f, g_1520714);
    bool okU = sub_07e4080(pObj, 0, 2, u);
    bool okV = sub_07e4080(pObj, 0, 3, v);
    bool ok = okU & okV;
    if (!ok)
        it.sub_08118f0("set-shader-instance-param - failed to set uv-offset in %s\n", pObj->vf_30());
    return Unk_SV(ok);
}

// One float parameter of the shader-instance block; shared shape of the
// natives below (inlined in every one of them).  INFERRED helper.
static inline Unk_ScriptValue Unk_SetShaderInstanceFloat(int argc, Unk_ScriptValue* argv, const void* self,
                                                         int row, int col, const char* failFmt)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (!pObj)
        return Unk_SV(0);
    float value = it.NextFloat(0.0f, g_1520714);
    bool ok = sub_07e4080(pObj, row, col, value);
    if (!ok)
        it.sub_08118f0(failFmt, pObj->vf_30());
    return Unk_SV(ok);
}

// $script::set-shader-instance-blend-offset
// @func 0x00827480
static Unk_ScriptValue sub_0827480(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 0, 0,
        "set-shader-instance-param - failed to set blend-offset in %s\n");
}

// $script::set-shader-instance-ao-brightness
// @func 0x00827540
static Unk_ScriptValue sub_0827540(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 0, 1,
        "set-shader-instance-param - failed to set ao-brightness in %s\n");
}

// $script::set-shader-instance-diffuse-color
// @func 0x00827600
static Unk_ScriptValue sub_0827600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 5);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (!pObj)
        return Unk_SV(0);
    float r = it.NextFloat(0.0f, g_1520714);
    float g = it.NextFloat(0.0f, g_1520714);
    float b = it.NextFloat(0.0f, g_1520714);
    float a = it.NextFloat(0.0f, g_1520714);
    bool ok = sub_07e4080(pObj, 1, 0, r);
    ok = sub_07e4080(pObj, 1, 1, g) & ok;
    ok = sub_07e4080(pObj, 1, 2, b) & ok;
    ok = sub_07e4080(pObj, 1, 3, a) & ok;
    if (!ok)
        it.sub_08118f0("set-shader-instance-param - failed to set diffuse-color in %s\n", pObj->vf_30());
    return Unk_SV(ok);
}

// $script::set-shader-instance-anim-period
// @func 0x00827760
static Unk_ScriptValue sub_0827760(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 2, 0,
        "set-shader-instance-param - failed to set anim-period in %s\n");
}

// $script::set-shader-instance-anim-phase
// @func 0x00827820
static Unk_ScriptValue sub_0827820(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 2, 1,
        "set-shader-instance-param - failed to set anim-phase in %s\n");
}

// $script::set-shader-instance-anim-amplitude
// @func 0x008278e0
static Unk_ScriptValue sub_08278e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 2, 2,
        "set-shader-instance-param - failed to set anim-amplitude in %s\n");
}

// $script::set-shader-instance-anim-offset
// @func 0x008279a0
static Unk_ScriptValue sub_08279a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 2, 3,
        "set-shader-instance-param - failed to set anim-offset in %s\n");
}

// $script::set-shader-instance-spec-brightness
// @func 0x00827a60
static Unk_ScriptValue sub_0827a60(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 3, 0,
        "set-shader-instance-param - failed to set spec-brightness in %s\n");
}

// $script::set-shader-instance-env-strength
// @func 0x00827b20
static Unk_ScriptValue sub_0827b20(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 3, 1,
        "set-shader-instance-param - failed to set env-strength in %s\n");
}

// $script::set-shader-instance-incandescence-strength
// @func 0x00827be0
static Unk_ScriptValue sub_0827be0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 3, 2,
        "set-shader-instance-param - failed to set incandescence-strength in %s\n");
}

// $script::set-shader-instance-fg-vertex-lighting-blend
// @func 0x00827ca0
static Unk_ScriptValue sub_0827ca0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SetShaderInstanceFloat(argc, argv, self, 3, 3,
        "set-shader-instance-param - failed to set fg-vertex-lighting-blend in %s\n");
}

// $script::change-object-material
// @func 0x00827d60
static Unk_ScriptValue sub_0827d60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj) {
        const void* pFrom = it.sub_0811b90(g_1520710, g_1520714);
        const void* pTo = it.sub_0811b90(g_1520710, g_1520714);
        sub_07ea770(pObj, pFrom, pTo);
    }
    return Unk_SV(0);
}

// $script::reset-object-materials
// @func 0x00827e10
static Unk_ScriptValue sub_0827e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj)
        sub_07ea820(pObj);
    return Unk_SV(0);
}

// Debug drawing is compiled out of this build: every debug-draw native is `return 0`.

// $script::debug-draw-line
// @func 0x00827e80
static Unk_ScriptValue sub_0827e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-line-2d
// @func 0x00827e90
static Unk_ScriptValue sub_0827e90(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-box-2d
// @func 0x00827ea0
static Unk_ScriptValue sub_0827ea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-cross
// @func 0x00827eb0
static Unk_ScriptValue sub_0827eb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-triangle
// @func 0x00827ec0
static Unk_ScriptValue sub_0827ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-locator
// @func 0x00827ed0
static Unk_ScriptValue sub_0827ed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-circle
// @func 0x00827ee0
static Unk_ScriptValue sub_0827ee0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-sphere
// @func 0x00827ef0
static Unk_ScriptValue sub_0827ef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-string
// @func 0x00827f00
static Unk_ScriptValue sub_0827f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-string-2d
// @func 0x00827f10
static Unk_ScriptValue sub_0827f10(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-draw-ngon
// @func 0x00827f20
static Unk_ScriptValue sub_0827f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::world-space-to-screen-space
// @func 0x00827f30
// Projects a point through the view of a window; returns a new (x, y, 0, y)
// vector (context 0xb, 16-byte aligned) or NULL without a point.
// INFERRED: lane 3 = y and the projected point's w = y are what the compiler
// left in the undefined lanes; the (x, y) result order is as stored.
static Unk_ScriptValue sub_0827f30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 window = it.sub_08119f0(0, g_1520714);
    const float* pPoint = (const float*)it.sub_0811b90(g_1520710, g_1520714);
    Unk_Vec4* pResult = NULL;
    if (pPoint) {
        void* pView = sub_0aa82e0(window);
        Unk_Vec4 pos(_mm_setr_ps(pPoint[0], pPoint[1], pPoint[2], pPoint[1]));
        float x, y;
        sub_0aad820(pView, &x, &y, &pos);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        pResult = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
        pResult->m = _mm_setr_ps(x, y, 0.0f, y);
        it.sub_0811990(pResult);
    }
    return Unk_SVPtr(pResult);
}

// $script::debug-draw-clear-all
// @func 0x00828040
static Unk_ScriptValue sub_0828040(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-break
// @func 0x00828050
// Unconditional assert with the message; the assert names the function
// 'DcDebugBreak' [N] (the native's C++ name in the original).
static Unk_ScriptValue sub_0828050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    const char* msg = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    RECON_ASSERTF(false, "false", UNK_NDSF_FILE, "DcDebugBreak", 0x1b40,
                  "Script debug-break %s", msg ? msg : "");
    return Unk_SV(0);
}

// $script::debug-pause
// @func 0x00828120
static Unk_ScriptValue sub_0828120(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// Boxed values (16 bytes, context 0xb): value at +0, type at +0xc
// (1 bool, 2 int, 3 symbol, 6 float; BoxedValue, boxedvalue.cpp TU 1386).

// $script::box-int
// @func 0x00828130
static Unk_ScriptValue sub_0828130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 v = it.sub_08119f0(0, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_BoxedValue* pBox = (Unk_BoxedValue*)sub_0c81190(0x10, &ctx);
    pBox->m_type = 2;
    *(I32*)&pBox->m_value = v;
    it.sub_0811990(pBox);
    return Unk_SVPtr(pBox);
}

// $script::box-float
// @func 0x008281c0
static Unk_ScriptValue sub_08281c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float v = it.NextFloat(0.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_BoxedValue* pBox = (Unk_BoxedValue*)sub_0c81190(0x10, &ctx);
    pBox->m_type = 6;
    *(float*)&pBox->m_value = v;
    it.sub_0811990(pBox);
    return Unk_SVPtr(pBox);
}

// $script::box-symbol
// @func 0x00828250
static Unk_ScriptValue sub_0828250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U32 v = it.sub_0811a90(0, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_BoxedValue* pBox = (Unk_BoxedValue*)sub_0c81190(0x10, &ctx);
    pBox->m_type = 3;
    *(U32*)&pBox->m_value = v;
    it.sub_0811990(pBox);
    return Unk_SVPtr(pBox);
}

// $script::box-bool
// @func 0x008282e0
static Unk_ScriptValue sub_08282e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    bool v = it.sub_08119d0(false, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_BoxedValue* pBox = (Unk_BoxedValue*)sub_0c81190(0x10, &ctx);
    pBox->m_type = 1;
    *(bool*)&pBox->m_value = v;
    it.sub_0811990(pBox);
    return Unk_SVPtr(pBox);
}

// $script::print-call-stack
// @func 0x00828370
static Unk_ScriptValue sub_0828370(int argc, Unk_ScriptValue* argv, const void* self)
{
    sub_0762080(sub_0761c10());
    return Unk_SV(0);
}

// Printing is compiled out of this build.

// $script::print-vector3
// @func 0x00828390
static Unk_ScriptValue sub_0828390(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::print-vector
// @func 0x008283a0
static Unk_ScriptValue sub_08283a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::print-point
// @func 0x008283b0
static Unk_ScriptValue sub_08283b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::string<-float
// @func 0x008283c0
// "%g" into one static buffer (each call overwrites the previous result).
static Unk_ScriptValue sub_08283c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float f = it.NextFloat(0.0f, g_1520714);
    snprintf(g_1649ea0, 0x1ff, "%g", (double)f);
    return Unk_SVPtr(g_1649ea0);
}

// $script::print-float
// @func 0x00828440
static Unk_ScriptValue sub_0828440(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::print-integer
// @func 0x00828450
static Unk_ScriptValue sub_0828450(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::print-symbol
// @func 0x00828460
static Unk_ScriptValue sub_0828460(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::display
// @func 0x00828470
static Unk_ScriptValue sub_0828470(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::string-length
// @func 0x00828480
static Unk_ScriptValue sub_0828480(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const char* s = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    U32 len = 0;
    if (s && *s)
        len = (U32)strlen(s);
    return Unk_SV(len);
}

// @func 0x008284f0
// Script printf (used by `format`; unnamed): copies fmt (max 0x1ff chars) and
// prints it piece by piece, each piece ending at a conversion character
// ('A'..'z' or '%'), taking the argument from the iterator:
//   X o u x -> U32, c d i n -> I32, a e f g A E F G -> float, p -> 64-bit value,
//   s -> string ("<null>" when missing), %% -> prints "%%" (the conversion is
//   patched to %s with the text "%%"), anything else -> "<!!unknown_format_character!!>".
// Bugs kept: a '%' at the very end steps past the terminator; %n reads an int;
// the trailing text is used as a format with no arguments.
char* sub_08284f0(char* out, int outSize, const char* fmt, ScriptArgIterator* it)
{
    char buf[0x200];
    *out = 0;
    strncpy(buf, fmt, 0x1ff);
    char* end = out + outSize - 1;
    char* dst = out;
    char* seg = buf;
    buf[0x1ff] = 0;
    for (char* p = buf; ; ++p) {
        char c = *p;
        if (c != '%') {
            if (c == 0)
                break;
            continue;
        }
        ++p;
        for (;;) {
            c = *p;
            if (c == 0 || c == '%' || (U8)(c - 'A') <= 0x39)
                break;
            ++p;
        }
        if (c == 0)
            continue;
        char* next = p + 1;
        char saved = *next;
        *next = 0;
        int room = (end > dst) ? (int)(end - dst) : 0;
        int n;
        switch (c) {
        case 'X': case 'o': case 'u': case 'x':
            n = snprintf(dst, room, seg, it->sub_0811a10(0, g_1520714));
            break;
        case 'c': case 'd': case 'i': case 'n':
            n = snprintf(dst, room, seg, it->sub_08119f0(0, g_1520714));
            break;
        case 'a': case 'e': case 'f': case 'g':
        case 'A': case 'E': case 'F': case 'G':
            n = snprintf(dst, room, seg, (double)it->NextFloat(0.0f, g_1520714));
            break;
        case 'p':
            n = snprintf(dst, room, seg, it->sub_0811b70(NULL, g_1520714));
            break;
        case 's':
            it->sub_0811a90(0, g_1647b98);   // INFERRED: peek at the value (debug name lookup compiled out)
            n = snprintf(dst, room, seg, (const char*)it->sub_0811b70("<null>", g_1520714));
            break;
        case '%':
            *p = 's';
            n = snprintf(dst, room, seg, "%%");
            break;
        default:
            *p = 's';
            n = snprintf(dst, room, seg, "<!!unknown_format_character!!>");
            break;
        }
        dst += n;
        *next = saved;
        seg = next;
    }
    if (*seg)
        snprintf(dst, (end > dst) ? (int)(end - dst) : 0, seg);
    return out;
}

// $script::format
// @func 0x008287a0
// Formats into a 0x800 stack buffer and returns a heap copy (context 0xb), or ""
// without a format string or when the allocation fails.
static Unk_ScriptValue sub_08287a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const char* fmt = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    const char* result = "";
    if (fmt) {
        char buf[0x800];
        sub_08284f0(buf, 0x800, fmt, &it);
        Unk_AllocContext ctx;
        ctx.field_00 = 0xb;
        char* p = (char*)sub_0c812c0(strlen(buf) + 1, &ctx, 1);
        if (p) {
            strcpy(p, buf);
            result = p;
        }
    }
    return Unk_SVPtr(result);
}

// $script::invalid-string-id
// @func 0x00828870
static Unk_ScriptValue sub_0828870(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::debug-string<-string-id
// @func 0x00828880
// The string-id -> text lookup is compiled out: always "".
static Unk_ScriptValue sub_0828880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    it.NextStringId(g_1520710, g_1520714);
    return Unk_SVPtr("");
}

// $script::string-id<-string
// @func 0x008288e0
static Unk_ScriptValue sub_08288e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const char* s = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 id = 0;
    if (s)
        id = StringToStringId(s, true);
    return Unk_SV(id);
}

// $script::string-id-concat-string
// @func 0x00828950
static Unk_ScriptValue sub_0828950(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    const char* s = (const char*)it.sub_0811b90(g_1520710, g_1520714);
    if (s)
        id = sub_0be8610(id, s, true);
    return Unk_SV(id);
}

// $script::string-id-concat-int32
// @func 0x008289e0
static Unk_ScriptValue sub_08289e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    I32 v = it.sub_08119f0(0, g_1520714);
    return Unk_SV(sub_0be8750(id, v, true));
}

// $script::cypher-get-text
// @func 0x00828a60
static Unk_ScriptValue sub_0828a60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    const char* text = sub_0be4d80(&g_1a89460, id);
    if (!text)
        it.sub_08118f0("cypher-get-text: Could not find string for id '%s'!", "");
    return Unk_SVPtr(text);
}

// $script::alloc-color
// @func 0x00828af0
// Four floats (default 1), 16 bytes aligned 4, context 0xb.
static Unk_ScriptValue sub_0828af0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float r = it.NextFloat(1.0f, g_1520714);
    float g = it.NextFloat(1.0f, g_1520714);
    float b = it.NextFloat(1.0f, g_1520714);
    float a = it.NextFloat(1.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    float* p = (float*)sub_0c81270(0x10, &ctx, 4);
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::alloc-vector
// @func 0x00828bf0
static Unk_ScriptValue sub_0828bf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    float w = it.NextFloat(1.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = _mm_setr_ps(x, y, z, w);
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::alloc-point
// @func 0x00828ce0
// INFERRED: lane 3 holds y, the value the compiler left in the point's
// undefined w lane.
static Unk_ScriptValue sub_0828ce0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = _mm_setr_ps(x, y, z, y);
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::alloc-quat
// @func 0x00828db0
// Normalised (four-component length) once the allocation is accepted.
static Unk_ScriptValue sub_0828db0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    float w = it.NextFloat(0.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_Vec4* p = (Unk_Vec4*)sub_0c81270(0x10, &ctx, 0x10);
    p->m = _mm_setr_ps(x, y, z, w);
    if (it.sub_0811990(p)) {
        __m128 q = p->m;
        p->m = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    }
    return Unk_SVPtr(p);
}

// $script::alloc-bound-frame
// @func 0x00828f00
// (point, [quat], [object]): world locator bound to the object's rigid body
// (game-object slot +0x418 with joint 0).  Identity rotation without a quat.
static Unk_ScriptValue sub_0828f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    const Unk_Vec4* pPos = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pRot = (const Unk_Vec4*)it.sub_0811b90(g_1647b94, g_1520714);
    Process* pObj = it.sub_0812890(g_1647b94, g_1520714);
    if (!pPos) {
        sub_0bedd70("Point passed in to alloc-bound-frame was NULL\n");
        return Unk_SVPtr(NULL);
    }
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    void* pMem = sub_0c81270(0x60, &ctx, 0x10);
    __m128 rot = pRot ? pRot->m : _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Locator loc(pPos->m, rot);
    const RigidBody* pBody = NULL;
    if (pObj)
        pBody = Unk_GetBindBody(pObj, 0);
    Unk_Binding binding(pBody);
    BoundFrame* pFrame = new (pMem) BoundFrame(loc, binding);
    it.sub_0811990(pFrame);
    return Unk_SVPtr(pFrame);
}

// $script::alloc-vector3
// @func 0x00829040
static Unk_ScriptValue sub_0829040(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    float z = it.NextFloat(0.0f, g_1520714);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    float* p = (float*)sub_0c81190(0xc, &ctx);
    p[0] = x;
    p[1] = y;
    p[2] = z;
    it.sub_0811990(p);
    return Unk_SVPtr(p);
}

// $script::facing-point?
// @func 0x00829110
// Is frame 2 within the cone (full angle in degrees, clamped to [0, 180]) around
// frame 1's forward (Z) axis?  Direction fallback (1, 0, 0).
static Unk_ScriptValue DcFacingPointP(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* boundFrame1 = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* boundFrame2 = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float angle = it.NextFloat(180.0f, g_1520714);
    angle = (180.0f < angle) ? 180.0f : angle;
    RECON_ASSERT(boundFrame1, "boundFrame1", UNK_NDSF_FILE, "DcFacingPointP", 0x1d0b);
    angle = (0.0f > angle) ? 0.0f : angle;
    RECON_ASSERT(boundFrame2, "boundFrame2", UNK_NDSF_FILE, "DcFacingPointP", 0x1d0c);
    __m128 target = boundFrame2->GetLocatorWs().m_pos.m;
    __m128 dir = _mm_sub_ps(target, boundFrame1->GetLocatorWs().m_pos.m);
    dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    __m128 fwd = Unk_QuatAxisZ(boundFrame1->GetLocatorWs().m_rot.m);
    __m128 dot = UnkV_Dot3(fwd, dir);
    float c = cosf(angle * 0.5f * 0.0174532924f);
    return Unk_SV(UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(c), dot)));
}

// $script::facing-point-xz?
// @func 0x008293c0
// Same test in the XZ plane (forward fallback (0, 1, 0)).
static Unk_ScriptValue DcFacingPointXZP(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    BoundFrame* boundFrame1 = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    BoundFrame* boundFrame2 = (BoundFrame*)it.sub_0811b90(g_1520710, g_1520714);
    float angle = it.NextFloat(180.0f, g_1520714);
    angle = (180.0f < angle) ? 180.0f : angle;
    RECON_ASSERT(boundFrame1, "boundFrame1", UNK_NDSF_FILE, "DcFacingPointXZP", 0x1d19);
    angle = (0.0f > angle) ? 0.0f : angle;
    RECON_ASSERT(boundFrame2, "boundFrame2", UNK_NDSF_FILE, "DcFacingPointXZP", 0x1d1a);
    __m128 zero = _mm_setzero_ps();
    __m128 target = boundFrame2->GetLocatorWs().m_pos.m;
    __m128 dir = _mm_sub_ps(target, boundFrame1->GetLocatorWs().m_pos.m);
    dir = _mm_blend_ps(dir, zero, 0xa);
    dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    __m128 fwd = Unk_QuatAxisZ(boundFrame1->GetLocatorWs().m_rot.m);
    fwd = _mm_blend_ps(fwd, zero, 0xa);
    fwd = UnkV_NormalizeOr(fwd, UnkV_Dot3(fwd, fwd), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 dot = UnkV_Dot3(fwd, dir);
    float c = cosf(angle * 0.5f * 0.0174532924f);
    return Unk_SV(UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(c), dot)));
}

// $script::pow-float
// @func 0x008296e0
static Unk_ScriptValue sub_08296e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float x = it.NextFloat(0.0f, g_1520714);
    float y = it.NextFloat(0.0f, g_1520714);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = powf(x, y);
    return sv;
}

// $script::random-float
// @func 0x00829770
static Unk_ScriptValue sub_0829770(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SVFloat(sub_0c6f700());
}

// $script::random-integer
// @func 0x00829780
// floor(rand * (a - b) + b); 0 without arguments.
static Unk_ScriptValue sub_0829780(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 a = it.sub_08119f0(0, g_1520714);
    I32 b = it.sub_08119f0(0, g_1520714);
    I64 r = 0;
    if (argc > 0) {
        float fb = (float)b;
        float range = (float)a - fb;
        r = (I32)floorf(sub_0c6f700() * range + fb);
    }
    return Unk_SV((U64)r);
}

// $script::uint64-upper-half
// @func 0x00829830
static Unk_ScriptValue sub_0829830(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 v = (U64)it.sub_0811a30(0, g_1520714);
    return Unk_SV(v >> 32);
}

// $script::disc?
// @func 0x00829890
static Unk_ScriptValue sub_0829890(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    return Unk_SV(id == *(U32*)(Unk_GameIfaceRaw() + 0x2eec));
}

// $script::is-japan?
// @func 0x00829910
static Unk_ScriptValue sub_0829910(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(Unk_GameIfaceVf38());
}

// $script::is-final-build?
// @func 0x00829930
static Unk_ScriptValue sub_0829930(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(1);
}

// $script::is-locked-at-30fps?
// @func 0x00829940
static Unk_ScriptValue sub_0829940(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(*(I32*)(Unk_GameIfaceRaw() + 0x2f64) != 0);
}

// $script::platform-windows?
// @func 0x00829960
static Unk_ScriptValue sub_0829960(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::replay-active?
// @func 0x00829970
static Unk_ScriptValue sub_0829970(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(*(I32*)(g_1773ad0 + 0x100) != 0);
}

// $script::get-delta-time
// @func 0x00829990
static Unk_ScriptValue sub_0829990(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SVFloat(GetProcessDeltaTime());
}

// $script::from-ups-no-dt
// @func 0x008299a0
// Units per second -> units this frame.
static Unk_ScriptValue sub_08299a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float ups = it.NextFloat(0.0f, g_1520714);
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = GetProcessDeltaTime() * ups;
    return sv;
}

// int32 array: {I32 count; I32* data at +8}.  [V]

// $script::int32-array-count
// @func 0x00829a10
static Unk_ScriptValue sub_0829a10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const I32* pArray = (const I32*)it.sub_0811b70(NULL, g_1520714);
    I64 n = 0;
    if (pArray)
        n = pArray[0];
    return Unk_SV((U64)n);
}

// $script::int32-array-at
// @func 0x00829a70
static Unk_ScriptValue sub_0829a70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const U8* pArray = (const U8*)it.sub_0811b70(NULL, g_1520714);
    I32 index = it.sub_08119f0(-1, g_1520714);
    I64 v = 0;
    if (pArray && index >= 0 && index < *(const I32*)pArray)
        v = (*(I32* const*)(pArray + 8))[index];
    return Unk_SV((U64)v);
}

// $script::auto-save-in-progress
// @func 0x00829b00
static Unk_ScriptValue sub_0829b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(sub_080ad00(g_16477d0));
}

// $script::hash-lookup
// @func 0x00829b20
static Unk_ScriptValue sub_0829b20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const Unk_DcHashTable* pTable = (const Unk_DcHashTable*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 key = it.NextStringId(g_1520710, g_1520714);
    return Unk_SVPtr(sub_0bbdbf0(pTable, key));
}

// $script::lookup-symbol
// @func 0x00829bb0
// (name, type): the DC symbol, asserting that it exists and has the type
// (ScriptManager::TypeOf(ptr) = the dword before the object).
static Unk_ScriptValue DcLookupSymbol(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 name = it.NextStringId(g_1520710, g_1520714);
    StringId32 type = it.NextStringId(g_1520710, g_1520714);
    const void* ptr = LookupPointer(name);
    if (!ptr) {
        RECON_ASSERT(ptr, "ptr", UNK_NDSF_FILE, "DcLookupSymbol", 0x1dac);
        return Unk_SVPtr(NULL);
    }
    RECON_ASSERT(type == ((const U32*)ptr)[-1], "type == ScriptManager::TypeOf(ptr)", UNK_NDSF_FILE,
                 "DcLookupSymbol", 0x1daf);
    return Unk_SVPtr(ptr);
}

// $script::add-import-module
// @func 0x00829cb0
// (module, [heap = 0x4d95edb1]); refused when the heap maps to context 8 (debug).
static Unk_ScriptValue sub_0829cb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 module = it.NextStringId(g_1520710, g_1520714);
    U32 heap = it.sub_0811a90(0x4d95edb1, g_1520714);
    Unk_AllocContext ctx;
    sub_0bc2320(&ctx, heap);
    U32 ok = 0;
    if (ctx.field_00 != 8) {
        Unk_AllocContext c = ctx;
        ok = sub_0bbe000(module, &c);
    }
    return Unk_SV(ok);
}

// $script::add-load-module
// @func 0x00829d50
static Unk_ScriptValue sub_0829d50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 module = it.NextStringId(g_1520710, g_1520714);
    U32 heap = it.sub_0811a90(0x4d95edb1, g_1520714);
    Unk_AllocContext ctx;
    sub_0bc2320(&ctx, heap);
    U32 ok = 0;
    if (ctx.field_00 != 8) {
        Unk_AllocContext c = ctx;
        ok = sub_0bbdd90(module, &c);
    }
    return Unk_SV(ok);
}

// $script::is-fma
// @func 0x00829df0
static Unk_ScriptValue sub_0829df0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(*(U8*)(Unk_GameIfaceRaw() + 0x2e7d));
}

// $script::parent
// @func 0x00829e10
// (child, parent, [joint]): binds the child to the parent's rigid body.
static Unk_ScriptValue sub_0829e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    void* pChild = it.sub_0812720(g_1520710, g_1520714);
    Process* pParent = it.sub_0812890(g_1520710, g_1520714);
    U32 joint = it.sub_0811a90(0, g_1520714);
    if (pChild && pParent) {
        const RigidBody* pBody = Unk_GetBindBody(pParent, joint);
        if (pBody) {
            Unk_SetParentBody(pChild, pBody);
        } else {
            const char* name = pParent->vf_30();
            if (joint)
                it.sub_08118f0("parent: Parent object '%s' has no collision to serve as a bind target for joint '%s'\n",
                               name, "");
            else
                it.sub_08118f0("parent: Parent object '%s' has no collision to serve as a bind target\n", name);
        }
    }
    return Unk_SV(0);
}

// $script::unparent
// @func 0x00829f10
static Unk_ScriptValue sub_0829f10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    void* pChild = it.sub_0812720(g_1520710, g_1520714);
    if (pChild)
        Unk_SetParentBody(pChild, NULL);
    return Unk_SV(0);
}

// $script::enable-player-parenting
// @func 0x00829f80
// Bit 29 of the object's flags at +0x144 is a "no player parenting" bit [I]:
// it is set to !enable.
static Unk_ScriptValue sub_0829f80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* pObj = it.sub_0812890(g_1520710, g_1520714);
    if (pObj) {
        bool enable = it.sub_08119d0(true, g_1520714);
        U32* pFlags = (U32*)((U8*)pObj + 0x144);
        *pFlags = (((U32)enable << 29) | (*pFlags & ~0x20000000u)) ^ 0x20000000u;
    }
    return Unk_SV(0);
}

// $script::task-subnode-complete
// @func 0x0082a020
// Sends 0x2061c32f to the subnode's process when it has a state, otherwise
// completes the subnode directly; nothing when the second (+0x50) process is
// alive.  Bug kept: the subnode is dereferenced without a NULL check.
static Unk_ScriptValue sub_082a020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    sub_0776450(&g_1642b90, 1, "task-complete! %s", pNode ? "" : "<unknown>");
    U8* raw = Unk_TaskNodeRaw(pNode);
    Process* pProcess = Unk_ProcessFromHandle(*(Unk_ProcessHandleRec**)(raw + 0x30), *(U32*)(raw + 0x38));
    if (!Unk_HandleAlive(*(Unk_ProcessHandleRec**)(raw + 0x50), *(U32*)(raw + 0x58))) {
        if (pProcess && sub_0a7de70(pProcess)) {
            Unk_BoxedValue ret;
            Unk_BoxedValue p0, p1, p2, p3;
            p0.m_value = 0; p0.m_type = 0;
            p1.m_value = 0; p1.m_type = 0;
            p2.m_value = 0; p2.m_type = 0;
            p3.m_value = 0; p3.m_type = 0;
            sub_0a71ca0(&ret, NULL, 0, 0x2061c32f, pProcess->m_pHandle, pProcess->field_8c, &p0, &p1, &p2, &p3);
        } else {
            sub_08378e0(pNode, 1);
        }
    }
    return Unk_SV(0);
}

// $script::task-subnode-active?
// @func 0x0082a210
static Unk_ScriptValue sub_082a210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    return Unk_SV(sub_0837a60(pNode));
}

// $script::task-subnode-get-active-continue
// @func 0x0082a280
// 0xf19e22dc when the active subnode has no continue set.
static Unk_ScriptValue sub_082a280(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    U32 id = 0;
    if (pNode && sub_0837a60(pNode)) {
        U32 c = sub_0836450(pNode);
        id = c ? c : 0xf19e22dc;
    }
    return Unk_SV(id);
}

// $script::task-subnode-set-active-continue
// @func 0x0082a310
// Bugs kept: the messages contain a bare '%' and print "" for the names.
static Unk_ScriptValue sub_082a310(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool b = it.sub_08119d0(false, g_1520714);
    if (id == 0xf19e22dc)
        id = 0;
    void* pPlayer = sub_07be670((Process*)Unk_GameIfaceVf60(0));
    if (Unk_GameIfaceVfD0()) {
        it.sub_08118f0("task-set-active-continue: can't set the active continue to %, because the difficulty is BRUTAL!\n");
    } else if (Unk_HandleAlive(*(Unk_ProcessHandleRec**)(Unk_TaskNodeRaw(pNode) + 0x50),
                               *(U32*)(Unk_TaskNodeRaw(pNode) + 0x58))) {
        it.sub_08118f0("task-set-active-continue: can't set the active continue to %, because the encounter was reset!\n");
    } else if (!pPlayer || Unk_IsDeadVcall(pPlayer)) {
        it.sub_08118f0("task-set-active-continue: can't set the active continue to %, because the player is dead!\n", "");
    } else if (!sub_0837a60(pNode)) {
        sub_0836190(pNode);
        it.sub_08118f0("task-set-active-continue: can't set the active continue to %, because the subnode %s is not active!\n",
                       "", "");
    } else if (!sub_0836460(pNode, id)) {
        sub_0836190(pNode);
        it.sub_08118f0("task-set-active-continue: can't set the active continue to %, because the subnode %s does not have that continue!\n",
                       "", "");
    } else {
        sub_0836410(pNode, id, 0, b, 1);
    }
    return Unk_SV(0);
}

// $script::task-subnode-play
// @func 0x0082a4c0
// (subnode, [time s], [flag]): mode 8 with the flag, else 2; time in 1/300 s ticks.
static Unk_ScriptValue sub_082a4c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    if (pNode) {
        float t = 0.0f;
        int mode = 2;
        if (argc >= 2) {
            t = it.NextFloat(0.0f, g_1520714);
            if (argc >= 3)
                mode = it.sub_08119d0(false, g_1520714) ? 8 : 2;
        }
        struct { I32 m_value; } ticks = { (I32)(t * 300.0f) };   // 8-aligned slot: a one-member object
        sub_08349d0(g_164a780, pNode, &ticks.m_value, mode, 1);
    }
    return Unk_SV(1);
}

// $script::task-subnode-disable
// @func 0x0082a5b0
static Unk_ScriptValue sub_082a5b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Unk_TaskNode* pNode = (Unk_TaskNode*)it.sub_0811b90(g_1520710, g_1520714);
    sub_0776450(&g_1642b90, 1, "task-disable! %s", !pNode ? "<unknown>" : "");
    sub_0837920(pNode);
    return Unk_SV(0);
}

// $script::task-node-active?
// @func 0x0082a650
static Unk_ScriptValue sub_082a650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    return Unk_SV(sub_08359e0(g_164a780, id));
}

// $script::task-find
// @func 0x0082a6c0
static Unk_ScriptValue sub_082a6c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    Unk_TaskNode* pNode = sub_0834db0(g_164a780, a, b);
    if (!pNode && (a | b))
        it.sub_08118f0("*** TASK NODE '%s '%s NOT FOUND ***\n", "", "");
    return Unk_SVPtr(pNode);
}

// $script::task-get-current
// @func 0x0082a780
static Unk_ScriptValue sub_082a780(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    Unk_TaskNode* pNode = sub_0835960(g_164a780, 0);
    if (!pNode)
        it.sub_08118f0("*** CURRENT TASK NODE NOT FOUND ***\n");
    return Unk_SVPtr(pNode);
}

// $script::task-want-load-levels-fully-spawned?
// @func 0x0082a7e0
// True while the task graph's process (handle at g_164a9c8) is alive.
static Unk_ScriptValue sub_082a7e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    return Unk_SV(Unk_ProcessFromHandle(g_164a9c8) != NULL);
}

// $script::task-attempt-count
// @func 0x0082a8a0
static Unk_ScriptValue sub_082a8a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    Unk_TaskNode* pNode = sub_0834db0(g_164a780, a, b);
    U32 n = 0;
    if (pNode)
        n = (U32)(I32)*(I16*)(Unk_TaskNodeRaw(pNode) + 0x66);
    else
        it.sub_08118f0("*** TASK NODE '%s '%s NOT FOUND ***\n", "", "");
    return Unk_SV(n);
}

// $script::task-fail!
// @func 0x0082a960
// Sends 0x17ee2ac8 with two floats (default -1) to the task graph's process.
static Unk_ScriptValue sub_082a960(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float f0 = it.NextFloat(-1.0f, g_1520714);
    float f1 = it.NextFloat(-1.0f, g_1520714);
    sub_0776450(&g_1642b90, 1, "task-failed!");
    Unk_BoxedValue ret;
    Unk_BoxedValue p0, p1, p2, p3;
    *(float*)&p0.m_value = f0; p0.m_type = 6;
    *(float*)&p1.m_value = f1; p1.m_type = 6;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&ret, NULL, 0, 0x17ee2ac8, Unk_TaskGraphRec(), Unk_TaskGraphPid(), &p0, &p1, &p2, &p3);
    return Unk_SV(0);
}

// $script::task-fail-if-active!
// @func 0x0082aa90
// Expected-argument count 1 although two ids are read (as compiled).
static Unk_ScriptValue sub_082aa90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    Unk_TaskNode* pNode = sub_0834db0(g_164a780, a, b);
    if (!pNode) {
        it.sub_08118f0("*** TASK NODE '%s '%s NOT FOUND ***\n", "", "");
    } else if (sub_0837a60(pNode)) {
        sub_0776450(&g_1642b90, 1, "task-failed! '%s '%s", "", "");
        U8* raw = Unk_TaskNodeRaw(pNode);
        Unk_BoxedValue ret;
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&ret, NULL, 0, 0x17ee2ac8, *(Unk_ProcessHandleRec**)(raw + 0x30), *(U32*)(raw + 0x38),
                    &p0, &p1, &p2, &p3);
    }
    return Unk_SV(0);
}

// $script::task-elapsed-time
// @func 0x0082ac10
// Seconds since the node started (clock ticks / 300).
static Unk_ScriptValue sub_082ac10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 a = it.NextStringId(g_1520710, g_1520714);
    StringId32 b = it.NextStringId(g_1520710, g_1520714);
    Unk_TaskNode* pNode = sub_0834db0(g_164a780, a, b);
    if (!pNode) {
        it.sub_08118f0("*** TASK NODE '%s '%s NOT FOUND ***\n", "", "");
        return Unk_SV(0);
    }
    I32 ticks = *(I32*)(Unk_FrameTimingRaw() + 0x58) - *(I32*)(Unk_TaskNodeRaw(pNode) + 0x6c);
    return Unk_SVFloat((float)ticks / 300.0f);
}

// $script::game-task-graph-login
// @func 0x0082ace0
static Unk_ScriptValue sub_082ace0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::get-process-user-id
// @func 0x0082acf0
static Unk_ScriptValue sub_082acf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const Process* p = (const Process*)it.sub_0811b70(NULL, g_1520714);
    U32 id = 0;
    if (p)
        id = p->field_a8;
    else
        it.sub_08118f0("get-process-user-id got a null process pointer\n");
    return Unk_SV(id);
}

// $script::get-parent-process-user-id
// @func 0x0082ad70
static Unk_ScriptValue sub_082ad70(int argc, Unk_ScriptValue* argv, const void* self)
{
    Process* p = GetContextProcess();
    if (!p)
        return Unk_SV(0);
    Process* pParent = sub_0a7dce0(p);
    if (!pParent)
        return Unk_SV(0);
    return Unk_SV(pParent->field_a8);
}

// $script::force-exposure-value
// @func 0x0082ada0
// Bug kept: the message says "<1" but windows 0 and 1 are accepted.
static Unk_ScriptValue sub_082ada0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float value = it.NextFloat(0.0f, g_1520714);
    U32 window = it.sub_0811a10(0, g_1520714);
    if (window >= 2) {
        it.sub_08118f0("window id needs to be <1\n");
    } else {
        U8* pWindow = g_1a75af0 + (U64)window * 0x21c;
        *(float*)(pWindow + 0x214) = value;
        pWindow[0x218] = 1;
    }
    return Unk_SV(0);
}

// $script::get-current-frame-count
// @func 0x0082ae50
static Unk_ScriptValue sub_082ae50(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV((U64)(I64)*(I32*)(Unk_FrameTimingRaw() + 0x28));
}

// $script::xz-plane-dist
// @func 0x0082ae60
// (point, origin, lineStart, lineEnd): (point - origin) projected on the XZ
// direction of the line (x and z terms only); 0 when any argument is missing.
static Unk_ScriptValue sub_082ae60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);
    const Unk_Vec4* pA = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pB = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pC = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    const Unk_Vec4* pD = (const Unk_Vec4*)it.sub_0811b90(g_1520710, g_1520714);
    float r = 0.0f;
    if (pA && pB && pC && pD) {
        __m128 zero = _mm_setzero_ps();
        __m128 dir = _mm_blend_ps(_mm_sub_ps(pD->m, pC->m), zero, 2);
        dir = UnkV_NormalizeOr(dir, UnkV_Dot3P(dir, dir), zero);   // Q14: swapped-pair add order
        __m128 m = _mm_mul_ps(dir, _mm_sub_ps(pA->m, pB->m));
        r = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m)));
    }
    Unk_ScriptValue sv;
    sv.m_u64 = 0;
    sv.m_float = r;
    return sv;
}

// $script::mark-actor-textures-for-load
// @func 0x0082afc0
// Reads the actor id; the request is compiled out.
static Unk_ScriptValue sub_082afc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    it.NextStringId(g_1520710, g_1520714);
    return Unk_SV(0);
}

// $script::mark-level-textures-for-load
// @func 0x0082b020
static Unk_ScriptValue sub_082b020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    sub_07a02d0(g_1524a70.field_48, id);
    return Unk_SV(0);
}

// @func 0x0082b090
// Name of entry `index` of the DC enum `enumId` (not a native).
const char* GetDcEnumName(StringId32 enumId, int index)
{
    const Unk_DcEnumNames* pNames = (const Unk_DcEnumNames*)LookupPointer(enumId);
    RECON_ASSERT(index >= 0 && index < pNames->m_count, "index>=0 && index<pNames->m_count", UNK_NDSF_FILE,
                 "GetDcEnumName", 0x1f6d);
    return pNames->m_names[index];
}

// @func 0x0082b0f0
// String id of the same name (StringToStringId(name, true), tail call).
StringId32 GetDcEnumNameId(StringId32 enumId, int index)
{
    const Unk_DcEnumNames* pNames = (const Unk_DcEnumNames*)LookupPointer(enumId);
    RECON_ASSERT(index >= 0 && index < pNames->m_count, "index>=0 && index<pNames->m_count", UNK_NDSF_FILE,
                 "GetDcEnumNameId", 0x1f74);
    return StringToStringId(pNames->m_names[index], true);
}

// $script::force-stall-for-level-load
// @func 0x0082b160
static Unk_ScriptValue sub_082b160(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(0);
}

// $script::force-stall-for-actor-load
// @func 0x0082b170
// When the actor is not loaded: remember it in the level manager (+0x108) and
// send 0xbaa90914 to the object at g_1524a70+0x78; returns whether it stalled.
static Unk_ScriptValue sub_082b170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 id = it.NextStringId(g_1520710, g_1520714);
    bool stalled = false;
    if (!sub_07a0260(g_1524a70.field_48, id)) {
        *(U32*)((U8*)g_1524a70.field_48 + 0x108) = id;
        sub_0841560(*(void**)(Unk_G1524a70Raw() + 0x78), 0xbaa90914);
        stalled = true;
    }
    return Unk_SV(stalled);
}

// $script::wrap-string
// @func 0x0082b210
// (string, width): new string (new[] in context 0xb) with '\n' inserted after the
// last space that fits in `width`, or after the next word when none fits.  The
// input is returned unchanged when width <= 0 or the string is shorter.
// Bug kept: a line that fits is copied with one extra character (its '\n', or
// the terminator of the last line) before the inserted '\n'; on the last line
// the source pointer steps past the terminator.  The compiler duplicated the
// loop for a negative width (unreachable).
static Unk_ScriptValue sub_082b210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const char* src = (const char*)it.sub_0811b70("", g_1520714);
    I32 width = it.sub_08119f0(-1, g_1520714);
    int len = (int)strlen(src);
    if (width <= 0 || len < width)
        return Unk_SVPtr(src);
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    I64 n = len + len / width + 1;
    char* out = (char*)sub_0c811e0(n > -2 ? (size_t)n : (size_t)-1, &ctx);
    char* dst = out;
    while (*src) {
        const char* nl = strchr(src, '\n');
        int lineLen = nl ? (int)(nl - src) : (int)strlen(src);
        int cut;
        if (lineLen >= 0 && lineLen <= width) {
            cut = lineLen + 1;
            memcpy(dst, src, cut);
            dst[cut] = '\n';
        } else {
            I64 i = width;
            while (src[i] != ' ' && i-- > 0) {
            }
            if (i >= 0 && src[i] == ' ') {
                cut = (int)i + 1;
            } else {
                const char* sp = strchr(src, ' ');
                int idx = sp ? (int)(sp - src) : -1;
                if (idx < 0)
                    idx = (int)strlen(src) - 1;
                cut = idx + 1;
            }
            memcpy(dst, src, cut);
            dst[cut] = '\n';
        }
        src += cut;
        dst += cut + 1;
    }
    *dst = 0;
    return Unk_SVPtr(out);
}

// $script::line-count?
// @func 0x0082b520
// Lines counted by '\n', plus one for trailing text that is not only spaces.
static Unk_ScriptValue sub_082b520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const char* s = (const char*)it.sub_0811b70(NULL, g_1520714);
    I64 n = 0;
    if (s) {
        int lines = 0;
        bool text = false;
        for (;; ++s) {
            char c = *s;
            if (c == '\n') {
                ++lines;
                text = false;
            } else if (c == ' ') {
            } else if (c == 0) {
                break;
            } else {
                text = true;
            }
        }
        n = lines + (int)text;
    }
    return Unk_SV((U64)n);
}

// ===========================================================================
// Static initialiser (.ctors) of nd-script-funcs.cpp: the default-value block
// g_1647cb0 and the registration of the 426 natives (424 functions; display /
// print-string and format / sprintf share one function each).  Records are
// 0x18-byte bss objects from 0x1647d40 on, in source order.  [V]
// ===========================================================================
extern Unk_ScriptNativeRecord g_1647d40, g_1647d58, g_1647d70, g_1647d88, g_1647da0, g_1647db8,
    g_1647dd0, g_1647de8, g_1647e00, g_1647e18, g_1647e30, g_1647e48, g_1647e60, g_1647e78,
    g_1647e90, g_1647ea8, g_1647ec0, g_1647ed8, g_1647ef0, g_1647f08, g_1647f20, g_1647f38,
    g_1647f50, g_1647f68, g_1647f80, g_1647f98, g_1647fb0, g_1647fc8, g_1647fe0, g_1647ff8,
    g_1648010, g_1648028, g_1648040, g_1648060, g_1648078, g_1648090, g_16480a8, g_16480c0,
    g_16480d8, g_16480f0, g_1648108, g_1648120, g_1648138, g_1648150, g_1648168, g_1648180,
    g_1648198, g_16481b0, g_16481c8, g_16481e0, g_16481f8, g_1648210, g_1648228, g_1648240,
    g_1648258, g_1648270, g_1648288, g_16482a0, g_16482b8, g_16482d0, g_16482e8, g_1648300,
    g_1648318, g_1648330, g_1648348, g_1648360, g_1648378, g_1648390, g_16483a8, g_16483c0,
    g_16483d8, g_16483f0, g_1648408, g_1648420, g_1648438, g_1648450, g_1648468, g_1648480,
    g_1648498, g_16484b0, g_16484c8, g_16484e0, g_16484f8, g_1648510, g_1648528, g_1648540,
    g_1648558, g_1648570, g_1648588, g_16485a0, g_16485b8, g_16485d0, g_16485e8, g_1648600,
    g_1648618, g_1648630, g_1648648, g_1648660, g_1648678, g_1648690, g_16486a8, g_16486c0,
    g_16486d8, g_16486f0, g_1648708, g_1648720, g_1648738, g_1648750, g_1648768, g_1648780,
    g_1648798, g_16487b0, g_16487c8, g_16487e8, g_1648800, g_1648818, g_1648830, g_1648848,
    g_1648860, g_1648878, g_1648890, g_16488a8, g_16488c0, g_16488d8, g_16488f0, g_1648908,
    g_1648920, g_1648938, g_1648950, g_1648968, g_1648980, g_1648998, g_16489b0, g_16489c8,
    g_16489e0, g_16489f8, g_1648a10, g_1648a28, g_1648a40, g_1648a58, g_1648a70, g_1648a88,
    g_1648aa0, g_1648ab8, g_1648ad0, g_1648ae8, g_1648b00, g_1648b18, g_1648b30, g_1648b48,
    g_1648b60, g_1648b78, g_1648b90, g_1648ba8, g_1648bc0, g_1648bd8, g_1648bf0, g_1648c08,
    g_1648c20, g_1648c38, g_1648c50, g_1648c68, g_1648c80, g_1648c98, g_1648cb0, g_1648cc8,
    g_1648ce0, g_1648cf8, g_1648d10, g_1648d28, g_1648d40, g_1648d58, g_1648d70, g_1648d88,
    g_1648da0, g_1648db8, g_1648dd0, g_1648de8, g_1648e00, g_1648e18, g_1648e30, g_1648e48,
    g_1648e60, g_1648e78, g_1648e90, g_1648ea8, g_1648ec0, g_1648ed8, g_1648ef0, g_1648f08,
    g_1648f20, g_1648f38, g_1648f50, g_1648f68, g_1648f80, g_1648f98, g_1648fb0, g_1648fc8,
    g_1648fe0, g_1648ff8, g_1649010, g_1649028, g_1649040, g_1649058, g_1649070, g_1649088,
    g_16490a0, g_16490b8, g_16490d0, g_16490e8, g_1649100, g_1649118, g_1649130, g_1649148,
    g_1649160, g_1649178, g_1649190, g_16491a8, g_16491c0, g_16491d8, g_16491f0, g_1649208,
    g_1649220, g_1649238, g_1649250, g_1649268, g_1649280, g_1649298, g_16492b0, g_16492c8,
    g_16492e0, g_16492f8, g_1649310, g_1649328, g_1649340, g_1649358, g_1649370, g_1649388,
    g_16493a0, g_16493b8, g_16493d0, g_16493e8, g_1649400, g_1649418, g_1649430, g_1649448,
    g_1649460, g_1649478, g_1649490, g_16494a8, g_16494c0, g_16494d8, g_16494f0, g_1649508,
    g_1649520, g_1649538, g_1649550, g_1649568, g_1649580, g_1649598, g_16495b0, g_16495c8,
    g_16495e0, g_16495f8, g_1649610, g_1649628, g_1649640, g_1649658, g_1649670, g_1649688,
    g_16496a0, g_16496b8, g_16496d0, g_16496e8, g_1649700, g_1649718, g_1649730, g_1649748,
    g_1649760, g_1649778, g_1649790, g_16497a8, g_16497c0, g_16497d8, g_16497f0, g_1649808,
    g_1649820, g_1649838, g_1649850, g_1649868, g_1649880, g_1649898, g_16498b0, g_16498c8,
    g_16498e0, g_16498f8, g_1649910, g_1649928, g_1649940, g_1649958, g_1649970, g_1649988,
    g_16499a0, g_16499b8, g_16499d0, g_16499e8, g_1649a00, g_1649a18, g_1649a30, g_1649a48,
    g_1649a60, g_1649a78, g_1649a90, g_1649aa8, g_1649ac0, g_1649ad8, g_1649af0, g_1649b08,
    g_1649b20, g_1649b38, g_1649b50, g_1649b68, g_1649b80, g_1649b98, g_1649bb0, g_1649bc8,
    g_1649be0, g_1649bf8, g_1649c10, g_1649c28, g_1649c40, g_1649c58, g_1649c70, g_1649c88,
    g_1649ca0, g_1649cb8, g_1649cd0, g_1649ce8, g_1649d00, g_1649d18, g_1649d30, g_1649d48,
    g_1649d60, g_1649d78, g_1649d90, g_1649da8, g_1649dc0, g_1649dd8, g_1649df0, g_1649e08,
    g_1649e20, g_1649e38, g_1649e50, g_1649e68, g_1649e80, g_164a0a0, g_164a0b8, g_164a0d0,
    g_164a0e8, g_164a100, g_164a118, g_164a130, g_164a148, g_164a160, g_164a178, g_164a190,
    g_164a1a8, g_164a1c0, g_164a1d8, g_164a1f0, g_164a208, g_164a220, g_164a238, g_164a250,
    g_164a268, g_164a280, g_164a298, g_164a2b0, g_164a2c8, g_164a2e0, g_164a2f8, g_164a310,
    g_164a328, g_164a340, g_164a358, g_164a370, g_164a388, g_164a3a0, g_164a3b8, g_164a3d0,
    g_164a3e8, g_164a400, g_164a418, g_164a430, g_164a448, g_164a460, g_164a478, g_164a490,
    g_164a4a8, g_164a4c0, g_164a4d8, g_164a4f0, g_164a508, g_164a520, g_164a538, g_164a550,
    g_164a568, g_164a580, g_164a598, g_164a5b0, g_164a5c8, g_164a5e0, g_164a5f8, g_164a610,
    g_164a628, g_164a640, g_164a658, g_164a670, g_164a688, g_164a6a0, g_164a6b8, g_164a6d0,
    g_164a6e8, g_164a700, g_164a718, g_164a730;

// Default-value block g_1647cb0 (0x90 bytes, bss of this TU).  [V]
alignas(16) U8 g_1647cb0[0x90];
struct Unk_1647cb0
{
    BoundFrame m_frame;      // +0x00 default frame
    Unk_Vec4   m_zero;       // +0x60 (0, 0, 0, 0)
    Locator    m_identity;   // +0x70 position 0, rotation (0, 0, 0, 1)
};

// @func 0x0082b5c0
void sub_082b5c0(void)
{
    // Default values handed out by natives whose argument is missing:
    // a BoundFrame (+0x00), a zero vector (+0x60) and an identity locator (+0x70).
    Unk_1647cb0* pDefaults = (Unk_1647cb0*)g_1647cb0;
    new (&pDefaults->m_frame) BoundFrame();
    alignas(16) U8 tmp[sizeof(BoundFrame)];   // constructed by sub_0a7b8e0 (rsi = 0 is passed as well [V])
    sub_0a7b8e0((BoundFrame*)tmp);
    pDefaults->m_frame = *(BoundFrame*)tmp;
    pDefaults->m_zero = Unk_Vec4(_mm_setzero_ps());
    pDefaults->m_identity = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));

    RECON_REGISTER_NATIVE(g_1647d40, "round", sub_0813570);
    RECON_REGISTER_NATIVE(g_1647d58, "floor", sub_08135e0);
    RECON_REGISTER_NATIVE(g_1647d70, "ceiling", sub_0813650);
    RECON_REGISTER_NATIVE(g_1647d88, "get-quaternion-pitch", sub_08136c0);
    RECON_REGISTER_NATIVE(g_1647da0, "quat->euler", sub_0813840);
    RECON_REGISTER_NATIVE(g_1647db8, "override-fov", sub_08138f0);
    RECON_REGISTER_NATIVE(g_1647dd0, "signal-camera-cut", sub_08139a0);
    RECON_REGISTER_NATIVE(g_1647de8, "is-on-screen?", sub_0813a40);
    RECON_REGISTER_NATIVE(g_1647e00, "is-object-on-screen?", sub_0813ae0);
    RECON_REGISTER_NATIVE(g_1647e18, "allow-camera-cut-from-zoom", sub_0813b80);
    RECON_REGISTER_NATIVE(g_1647e30, "is-centered-on-screen?", sub_0813be0);
    RECON_REGISTER_NATIVE(g_1647e48, "camera-locator", sub_0813cd0);
    RECON_REGISTER_NATIVE(g_1647e60, "is-camera-animated?", sub_0813d60);
    RECON_REGISTER_NATIVE(g_1647e78, "take-screenshot", sub_0813d90);
    RECON_REGISTER_NATIVE(g_1647e90, "force-fixed-rotate-around-y", sub_0813f80);
    RECON_REGISTER_NATIVE(g_1647ea8, "avoid-water-plane-dist", sub_0813fe0);
    RECON_REGISTER_NATIVE(g_1647ec0, "force-render-settings-underwater", sub_0814090);
    RECON_REGISTER_NATIVE(g_1647ed8, "render-settings-is-underwater?", sub_0814100);
    RECON_REGISTER_NATIVE(g_1647ef0, "debug-set-camera-position", sub_0814160);
    RECON_REGISTER_NATIVE(g_1647f08, "camera-override-near-clip", sub_0814250);
    RECON_REGISTER_NATIVE(g_1647f20, "camera-look-at-locator", sub_08142f0);
    RECON_REGISTER_NATIVE(g_1647f38, "camera-look-at-object", sub_08143e0);
    RECON_REGISTER_NATIVE(g_1647f50, "camera-look-at-dir", sub_0814500);
    RECON_REGISTER_NATIVE(g_1647f68, "camera-look-at-dir-vec", sub_0814680);
    RECON_REGISTER_NATIVE(g_1647f80, "disable-camera-look-at", sub_0814770);
    RECON_REGISTER_NATIVE(g_1647f98, "joypad-command-clear", sub_0814800);
    RECON_REGISTER_NATIVE(g_1647fb0, "joypad-command-active?", sub_08148a0);
    RECON_REGISTER_NATIVE(g_1647fc8, "show-button", sub_0814b00);
    RECON_REGISTER_NATIVE(g_1647fe0, "joypad-disable-commands", sub_0814b90);
    RECON_REGISTER_NATIVE(g_1647ff8, "joypad-disable-all-commands-except", sub_0814dd0);
    RECON_REGISTER_NATIVE(g_1648010, "joypad-disable-commands-timed", sub_0814df0);
    RECON_REGISTER_NATIVE(g_1648028, "joypad-any-button-pressed?", sub_0814f70);
    RECON_REGISTER_NATIVE(g_1648040, "joypad-any-button-held?", sub_0815000);
    RECON_REGISTER_NATIVE(g_1648060, "joypad-stick-pressed-towards?", sub_0815090);
    RECON_REGISTER_NATIVE(g_1648078, "joypad-stick-pressed-towards-screen-space?", sub_08155f0);
    RECON_REGISTER_NATIVE(g_1648090, "get-joypad-stick-intensity", sub_0815b50);
    RECON_REGISTER_NATIVE(g_16480a8, "get-joypad-stick-x", sub_0815c80);
    RECON_REGISTER_NATIVE(g_16480c0, "get-joypad-stick-y", sub_0815ca0);
    RECON_REGISTER_NATIVE(g_16480d8, "get-joypad-analog-l2", sub_0815cc0);
    RECON_REGISTER_NATIVE(g_16480f0, "get-joypad-analog-r2", sub_0815d40);
    RECON_REGISTER_NATIVE(g_1648108, "disable-debug-fly", sub_0815dc0);
    RECON_REGISTER_NATIVE(g_1648120, "get-joypad-accel", sub_0815e30);
    RECON_REGISTER_NATIVE(g_1648138, "get-joypad-touch-count", sub_0815f00);
    RECON_REGISTER_NATIVE(g_1648150, "get-joypad-touch-id", sub_0815f80);
    RECON_REGISTER_NATIVE(g_1648168, "get-joypad-touch-x", sub_0816050);
    RECON_REGISTER_NATIVE(g_1648180, "get-joypad-touch-y", sub_0816120);
    RECON_REGISTER_NATIVE(g_1648198, "get-joypad-angular-x", sub_08161f0);
    RECON_REGISTER_NATIVE(g_16481b0, "get-joypad-angular-y", sub_0816270);
    RECON_REGISTER_NATIVE(g_16481c8, "get-joypad-angular-z", sub_08162f0);
    RECON_REGISTER_NATIVE(g_16481e0, "get-joypad-orientation", sub_0816370);
    RECON_REGISTER_NATIVE(g_16481f8, "set-joypad-light-bar", sub_0816430);
    RECON_REGISTER_NATIVE(g_1648210, "set-joypad-rumble", sub_0816520);
    RECON_REGISTER_NATIVE(g_1648228, "get-joypad-roll-angle", sub_08166c0);
    RECON_REGISTER_NATIVE(g_1648240, "get-joypad-pitch-angle", sub_0816740);
    RECON_REGISTER_NATIVE(g_1648258, "levels-fully-spawned-ignore-player?", sub_08167c0);
    RECON_REGISTER_NATIVE(g_1648270, "levels-fully-spawned?", sub_08168a0);
    RECON_REGISTER_NATIVE(g_1648288, "kill-entity", sub_08169f0);
    RECON_REGISTER_NATIVE(g_16482a0, "kill-all-attachables", sub_0816a00);
    RECON_REGISTER_NATIVE(g_16482b8, "entity-exists?", sub_0816af0);
    RECON_REGISTER_NATIVE(g_16482d0, "entity-name", sub_0816b60);
    RECON_REGISTER_NATIVE(g_16482e8, "get-art-group", sub_0816bd0);
    RECON_REGISTER_NATIVE(g_1648300, "get-object-skeleton", sub_0816c40);
    RECON_REGISTER_NATIVE(g_1648318, "get-object-id", sub_0816cc0);
    RECON_REGISTER_NATIVE(g_1648330, "select-object", sub_0816d30);
    RECON_REGISTER_NATIVE(g_1648348, "get-object-spawner", sub_0816e50);
    RECON_REGISTER_NATIVE(g_1648360, "get-spawner", sub_0816ec0);
    RECON_REGISTER_NATIVE(g_1648378, "spawner-exists?", sub_0816f20);
    RECON_REGISTER_NATIVE(g_1648390, "get-spawner-level", sub_0816f90);
    RECON_REGISTER_NATIVE(g_16483a8, "get-spawner-type", sub_0817000);
    RECON_REGISTER_NATIVE(g_16483c0, "audio-clear-gas-mask-flag", sub_0817090);
    RECON_REGISTER_NATIVE(g_16483d8, "audio-set-gas-mask-flag", sub_0817100);
    RECON_REGISTER_NATIVE(g_16483f0, "object-contains-mesh?", sub_0817170);
    RECON_REGISTER_NATIVE(g_1648408, "object-spawned?", sub_0817220);
    RECON_REGISTER_NATIVE(g_1648420, "rename-object", sub_0817290);
    RECON_REGISTER_NATIVE(g_1648438, "get-object-state", sub_0817350);
    RECON_REGISTER_NATIVE(g_1648450, "get-self-id", sub_0817400);
    RECON_REGISTER_NATIVE(g_1648468, "levels-info->string", sub_0817430);
    RECON_REGISTER_NATIVE(g_1648480, "is-level-loaded?", sub_0817660);
    RECON_REGISTER_NATIVE(g_1648498, "is-level-fully-spawned?", sub_0817700);
    RECON_REGISTER_NATIVE(g_16484b0, "entity-info->string", sub_08177a0);
    RECON_REGISTER_NATIVE(g_16484c8, "state-script->string", sub_0817880);
    RECON_REGISTER_NATIVE(g_16484e0, "state-script-list", sub_0817980);
    RECON_REGISTER_NATIVE(g_16484f8, "module-list", sub_0817a80);
    RECON_REGISTER_NATIVE(g_1648510, "spawn-entity", sub_0817e10);
    RECON_REGISTER_NATIVE(g_1648528, "spawn-entity-at", sub_0817ea0);
    RECON_REGISTER_NATIVE(g_1648540, "wait-spawn-entity", sub_0817f40);
    RECON_REGISTER_NATIVE(g_1648558, "wait-spawn-entity-at", sub_0817fd0);
    RECON_REGISTER_NATIVE(g_1648570, "spawn-entity-type", sub_0818080);
    RECON_REGISTER_NATIVE(g_1648588, "entity-auto-spawn-once", sub_08181b0);
    RECON_REGISTER_NATIVE(g_16485a0, "swap-entity", sub_0818220);
    RECON_REGISTER_NATIVE(g_16485b8, "set-visible", sub_0818410);
    RECON_REGISTER_NATIVE(g_16485d0, "set-mesh-visible", sub_0818600);
    RECON_REGISTER_NATIVE(g_16485e8, "sticky-spawner", sub_0818700);
    RECON_REGISTER_NATIVE(g_1648600, "unsticky-spawner", sub_0818880);
    RECON_REGISTER_NATIVE(g_1648618, "disable-background-edges-in-region", sub_0818a00);
    RECON_REGISTER_NATIVE(g_1648630, "enable-background-edges-in-region", sub_0818b80);
    RECON_REGISTER_NATIVE(g_1648648, "disable-foreground-edges-in-region", sub_0818cc0);
    RECON_REGISTER_NATIVE(g_1648660, "enable-foreground-edges-in-region", sub_0818f40);
    RECON_REGISTER_NATIVE(g_1648678, "disable-background-covers-in-region", sub_0819190);
    RECON_REGISTER_NATIVE(g_1648690, "enable-background-covers-in-region", sub_08192f0);
    RECON_REGISTER_NATIVE(g_16486a8, "disable-foreground-covers-in-region", sub_0819420);
    RECON_REGISTER_NATIVE(g_16486c0, "reset-animation-stream-phase", sub_08196a0);
    RECON_REGISTER_NATIVE(g_16486d8, "enable-foreground-covers-in-region", sub_0819740);
    RECON_REGISTER_NATIVE(g_16486f0, "get-locator-position", sub_0819990);
    RECON_REGISTER_NATIVE(g_1648708, "get-locator-rotation", sub_0819a50);
    RECON_REGISTER_NATIVE(g_1648720, "set-locator-position", sub_0819b10);
    RECON_REGISTER_NATIVE(g_1648738, "set-locator-rotation", sub_0819ba0);
    RECON_REGISTER_NATIVE(g_1648750, "get-spawner-position", sub_0819c30);
    RECON_REGISTER_NATIVE(g_1648768, "get-locator-distance", sub_0819cf0);
    RECON_REGISTER_NATIVE(g_1648780, "dist-sq-between-points", sub_0819e10);
    RECON_REGISTER_NATIVE(g_1648798, "get-locator-distance-xz", sub_0819ec0);
    RECON_REGISTER_NATIVE(g_16487b0, "set-joint-locator-override", sub_0819fe0);
    RECON_REGISTER_NATIVE(g_16487c8, "disable-joint-override", sub_081a560);
    RECON_REGISTER_NATIVE(g_16487e8, "is-3d?", sub_081a950);
    RECON_REGISTER_NATIVE(g_1648800, "set-sound-register", sub_081a970);
    RECON_REGISTER_NATIVE(g_1648818, "get-sound-register", sub_081aa20);
    RECON_REGISTER_NATIVE(g_1648830, "get-spawner-locator", sub_081aaa0);
    RECON_REGISTER_NATIVE(g_1648848, "set-spawner-locator", sub_081ac30);
    RECON_REGISTER_NATIVE(g_1648860, "set-spawner-locator-keep-parent", sub_081ad50);
    RECON_REGISTER_NATIVE(g_1648878, "get-spawner-locator-default-rotation", sub_081aea0);
    RECON_REGISTER_NATIVE(g_1648890, "get-spawner-locator-radial", sub_081b010);
    RECON_REGISTER_NATIVE(g_16488a8, "get-spawner-locator-projected", sub_081b2c0);
    RECON_REGISTER_NATIVE(g_16488c0, "rotate-locator-angle", sub_081b600);
    RECON_REGISTER_NATIVE(g_16488d8, "rotate-locator-axis-angle", sub_081b980);
    RECON_REGISTER_NATIVE(g_16488f0, "rotate-vector", sub_081bca0);
    RECON_REGISTER_NATIVE(g_1648908, "rotate-quat-toward", sub_081bdd0);
    RECON_REGISTER_NATIVE(g_1648920, "get-angle-between-quats", sub_081c170);
    RECON_REGISTER_NATIVE(g_1648938, "rotate-locator-lookat", sub_081c300);
    RECON_REGISTER_NATIVE(g_1648950, "get-spawner-parent", sub_081c6d0);
    RECON_REGISTER_NATIVE(g_1648968, "get-region-parent", sub_081c740);
    RECON_REGISTER_NATIVE(g_1648980, "get-parent", sub_081c7c0);
    RECON_REGISTER_NATIVE(g_1648998, "get-object-spawn-locator", sub_081c870);
    RECON_REGISTER_NATIVE(g_16489b0, "get-object-locator", sub_081c920);
    RECON_REGISTER_NATIVE(g_16489c8, "get-object-lookat", sub_081ca30);
    RECON_REGISTER_NATIVE(g_16489e0, "set-object-locator", sub_081cb60);
    RECON_REGISTER_NATIVE(g_16489f8, "set-object-locator-keep-parent", sub_081cc00);
    RECON_REGISTER_NATIVE(g_1648a10, "get-object-locator-default-rotation", sub_081ccb0);
    RECON_REGISTER_NATIVE(g_1648a28, "get-object-position", sub_081cde0);
    RECON_REGISTER_NATIVE(g_1648a40, "get-object-offset-position", sub_081cf00);
    RECON_REGISTER_NATIVE(g_1648a58, "get-object-offset-locator", sub_081d040);
    RECON_REGISTER_NATIVE(g_1648a70, "offset-locator", sub_081d190);
    RECON_REGISTER_NATIVE(g_1648a88, "get-object-locator-radial", sub_081d2d0);
    RECON_REGISTER_NATIVE(g_1648aa0, "get-object-linear-velocity", sub_081d560);
    RECON_REGISTER_NATIVE(g_1648ab8, "get-object-angular-velocity", sub_081d610);
    RECON_REGISTER_NATIVE(g_1648ad0, "has-joint?", sub_081d6c0);
    RECON_REGISTER_NATIVE(g_1648ae8, "get-joint-string", sub_081d770);
    RECON_REGISTER_NATIVE(g_1648b00, "has-attach-point?", sub_081d830);
    RECON_REGISTER_NATIVE(g_1648b18, "get-joint-locator", sub_081d8e0);
    RECON_REGISTER_NATIVE(g_1648b30, "get-joint-position", sub_081da70);
    RECON_REGISTER_NATIVE(g_1648b48, "get-ap-ref-locator", sub_081dae0);
    RECON_REGISTER_NATIVE(g_1648b60, "get-ap-ref-from-align", sub_081dd90);
    RECON_REGISTER_NATIVE(g_1648b78, "get-align-from-ap-ref", sub_081e010);
    RECON_REGISTER_NATIVE(g_1648b90, "get-origin-locator", sub_081e2e0);
    RECON_REGISTER_NATIVE(g_1648ba8, "get-align-locator", sub_081e350);
    RECON_REGISTER_NATIVE(g_1648bc0, "get-joint-angle-diff-from-bindpose", sub_081e680);
    RECON_REGISTER_NATIVE(g_1648bd8, "get-joint-locator-with-root-body", sub_081e910);
    RECON_REGISTER_NATIVE(g_1648bf0, "get-ap-ref-effect-locator", sub_081eae0);
    RECON_REGISTER_NATIVE(g_1648c08, "get-ap-ref-locator-radial", sub_081edf0);
    RECON_REGISTER_NATIVE(g_1648c20, "reverse-locator", sub_081f1f0);
    RECON_REGISTER_NATIVE(g_1648c38, "block-nav-poly-under-object", sub_081f360);
    RECON_REGISTER_NATIVE(g_1648c50, "unblock-nav-poly-under-object", sub_081f430);
    RECON_REGISTER_NATIVE(g_1648c68, "enable-nav-blocker-object", sub_081f4f0);
    RECON_REGISTER_NATIVE(g_1648c80, "disable-nav-blocker-object", sub_081f5c0);
    RECON_REGISTER_NATIVE(g_1648c98, "disable-platform-control-on-object", sub_081f680);
    RECON_REGISTER_NATIVE(g_1648cb0, "platform-control-force-register-taps", sub_081f6f0);
    RECON_REGISTER_NATIVE(g_1648cc8, "regenerate-cover-action-packs-from-object", sub_081f760);
    RECON_REGISTER_NATIVE(g_1648ce0, "remove-cover-action-packs-from-object", sub_081f7d0);
    RECON_REGISTER_NATIVE(g_1648cf8, "get-action-pack-locator", sub_081f840);
    RECON_REGISTER_NATIVE(g_1648d10, "enable-action-pack", sub_081f8e0);
    RECON_REGISTER_NATIVE(g_1648d28, "action-pack-enabled?", sub_081f970);
    RECON_REGISTER_NATIVE(g_1648d40, "set-nav-mesh-enable-by-name", sub_081f9e0);
    RECON_REGISTER_NATIVE(g_1648d58, "set-nav-mesh-enable-by-level", sub_081faa0);
    RECON_REGISTER_NATIVE(g_1648d70, "find-closest-point-on-nav-mesh", sub_081fb90);
    RECON_REGISTER_NATIVE(g_1648d88, "object-in-region?", sub_081fcf0);
    RECON_REGISTER_NATIVE(g_1648da0, "locator-in-region?", sub_081fd80);
    RECON_REGISTER_NATIVE(g_1648db8, "set-shimmer-intensity", sub_081fe40);
    RECON_REGISTER_NATIVE(g_1648dd0, "object-highlight", sub_081fed0);
    RECON_REGISTER_NATIVE(g_1648de8, "set-root-joint-rigid-body-locator", sub_081ff70);
    RECON_REGISTER_NATIVE(g_1648e00, "force-push-object-move-to", sub_0820010);
    RECON_REGISTER_NATIVE(g_1648e18, "force-set-push-object-velocity", sub_0820100);
    RECON_REGISTER_NATIVE(g_1648e30, "object-start-slide", sub_08201c0);
    RECON_REGISTER_NATIVE(g_1648e48, "object-stop-slide", sub_0820330);
    RECON_REGISTER_NATIVE(g_1648e60, "push-object-set-no-push-fwd", sub_0820420);
    RECON_REGISTER_NATIVE(g_1648e78, "push-object-set-no-pull-bkwd", sub_0820520);
    RECON_REGISTER_NATIVE(g_1648e90, "push-object-set-no-rotation", sub_0820620);
    RECON_REGISTER_NATIVE(g_1648ea8, "push-object-set-game-driven", sub_0820720);
    RECON_REGISTER_NATIVE(g_1648ec0, "enable-push-object-dynamic-tap-registration", sub_0820810);
    RECON_REGISTER_NATIVE(g_1648ed8, "disable-push-object-dynamic-tap-registration", sub_0820910);
    RECON_REGISTER_NATIVE(g_1648ef0, "push-object-apply-force", sub_0820a00);
    RECON_REGISTER_NATIVE(g_1648f08, "get-push-object-linear-delta", sub_0820b40);
    RECON_REGISTER_NATIVE(g_1648f20, "get-push-object-rotation-delta-deg", sub_0820c50);
    RECON_REGISTER_NATIVE(g_1648f38, "make-player-pass-through", sub_0820d60);
    RECON_REGISTER_NATIVE(g_1648f50, "sin", sub_0820e10);
    RECON_REGISTER_NATIVE(g_1648f68, "cos", sub_0820e80);
    RECON_REGISTER_NATIVE(g_1648f80, "tan", sub_0820ef0);
    RECON_REGISTER_NATIVE(g_1648f98, "arcsin", sub_0820f60);
    RECON_REGISTER_NATIVE(g_1648fb0, "arccos", sub_0820ff0);
    RECON_REGISTER_NATIVE(g_1648fc8, "arctan", sub_0821080);
    RECON_REGISTER_NATIVE(g_1648fe0, "arctan2", sub_08210f0);
    RECON_REGISTER_NATIVE(g_1648ff8, "vector-magnitude", sub_0821180);
    RECON_REGISTER_NATIVE(g_1649010, "vector-normalize", sub_0821250);
    RECON_REGISTER_NATIVE(g_1649028, "vector-add", sub_08213f0);
    RECON_REGISTER_NATIVE(g_1649040, "vector-sub", sub_08214c0);
    RECON_REGISTER_NATIVE(g_1649058, "vector-dot", sub_0821590);
    RECON_REGISTER_NATIVE(g_1649070, "vector-cross", sub_0821640);
    RECON_REGISTER_NATIVE(g_1649088, "cross-product", sub_0821730);
    RECON_REGISTER_NATIVE(g_16490a0, "get-local-x", sub_0821840);
    RECON_REGISTER_NATIVE(g_16490b8, "get-local-y", sub_0821960);
    RECON_REGISTER_NATIVE(g_16490d0, "get-local-z", sub_0821a80);
    RECON_REGISTER_NATIVE(g_16490e8, "transform-vector-local-to-world", sub_0821ba0);
    RECON_REGISTER_NATIVE(g_1649100, "transform-vector-world-to-local", sub_0821cc0);
    RECON_REGISTER_NATIVE(g_1649118, "transform-point-local-to-world", sub_0821de0);
    RECON_REGISTER_NATIVE(g_1649130, "transform-point-world-to-local", sub_0821f00);
    RECON_REGISTER_NATIVE(g_1649148, "offset-position", sub_0822020);
    RECON_REGISTER_NATIVE(g_1649160, "perlin-noise", sub_0822100);
    RECON_REGISTER_NATIVE(g_1649178, "blend-position", sub_08221c0);
    RECON_REGISTER_NATIVE(g_1649190, "blend-rotation", sub_08222b0);
    RECON_REGISTER_NATIVE(g_16491a8, "blend-locator", sub_08223b0);
    RECON_REGISTER_NATIVE(g_16491c0, "freeze-binding-when-non-physical", sub_0822570);
    RECON_REGISTER_NATIVE(g_16491d8, "current-time", sub_0822600);
    RECON_REGISTER_NATIVE(g_16491f0, "elapsed-time", sub_08226a0);
    RECON_REGISTER_NATIVE(g_1649208, "units-per-frame", sub_0822720);
    RECON_REGISTER_NATIVE(g_1649220, "units-per-second", sub_08227d0);
    RECON_REGISTER_NATIVE(g_1649238, "spawn-effect", sub_0822880);
    RECON_REGISTER_NATIVE(g_1649250, "part-module-loaded?", sub_0822970);
    RECON_REGISTER_NATIVE(g_1649268, "spawn-particles-at-attach", sub_08229e0);
    RECON_REGISTER_NATIVE(g_1649280, "spawn-particles-at-joint", sub_0822cc0);
    RECON_REGISTER_NATIVE(g_1649298, "spawn-particles-at-bound-frame", sub_0822cd0);
    RECON_REGISTER_NATIVE(g_16492b0, "kill-particles", sub_0822de0);
    RECON_REGISTER_NATIVE(g_16492c8, "set-effect-bound-frame", sub_0822ec0);
    RECON_REGISTER_NATIVE(g_16492e0, "set-effect-color-vec", sub_0822fa0);
    RECON_REGISTER_NATIVE(g_16492f8, "set-effect-alpha", sub_0823070);
    RECON_REGISTER_NATIVE(g_1649310, "set-effect-time-scale", sub_0823130);
    RECON_REGISTER_NATIVE(g_1649328, "set-effect-camera-attached", sub_08231f0);
    RECON_REGISTER_NATIVE(g_1649340, "set-effect-float", sub_08232c0);
    RECON_REGISTER_NATIVE(g_1649358, "set-effect-vector", sub_0823390);
    RECON_REGISTER_NATIVE(g_1649370, "kill-all-particles", sub_0823470);
    RECON_REGISTER_NATIVE(g_1649388, "kill-part-spawner", sub_0823490);
    RECON_REGISTER_NATIVE(g_16493a0, "set-part-spawner-color-vec", sub_0823630);
    RECON_REGISTER_NATIVE(g_16493b8, "set-part-spawner-alpha", sub_08237f0);
    RECON_REGISTER_NATIVE(g_16493d0, "set-part-spawner-time-scale", sub_0823980);
    RECON_REGISTER_NATIVE(g_16493e8, "set-part-spawner-camera-attached", sub_0823b10);
    RECON_REGISTER_NATIVE(g_1649400, "set-part-spawner-float", sub_0823cb0);
    RECON_REGISTER_NATIVE(g_1649418, "set-part-spawner-vector", sub_0823e50);
    RECON_REGISTER_NATIVE(g_1649430, "start-rumble", sub_0824020);
    RECON_REGISTER_NATIVE(g_1649448, "do-rumble-ptr", sub_08240c0);
    RECON_REGISTER_NATIVE(g_1649460, "stop-script-rumbles", sub_0824160);
    RECON_REGISTER_NATIVE(g_1649478, "stop-rumble", sub_0824170);
    RECON_REGISTER_NATIVE(g_1649490, "set-water-clipmap-off", sub_08241f0);
    RECON_REGISTER_NATIVE(g_16494a8, "set-water-clipmap-parameters", sub_0824250);
    RECON_REGISTER_NATIVE(g_16494c0, "set-water-clipmap-direction-distances", sub_08244f0);
    RECON_REGISTER_NATIVE(g_16494d8, "set-water-flow-direction", sub_0824590);
    RECON_REGISTER_NATIVE(g_16494f0, "enable-water-portal-culling", sub_0824630);
    RECON_REGISTER_NATIVE(g_1649508, "add-water-portal", sub_08246c0);
    RECON_REGISTER_NATIVE(g_1649520, "remove-water-portal", sub_0824770);
    RECON_REGISTER_NATIVE(g_1649538, "enable-water-exclusion-boxes", sub_0824800);
    RECON_REGISTER_NATIVE(g_1649550, "add-water-exclusion-box", sub_0824890);
    RECON_REGISTER_NATIVE(g_1649568, "remove-water-exclusion-box", sub_0824940);
    RECON_REGISTER_NATIVE(g_1649580, "start-water-anim", sub_08249d0);
    RECON_REGISTER_NATIVE(g_1649598, "start-water-anim-with-spawner", sub_0824aa0);
    RECON_REGISTER_NATIVE(g_16495b0, "wait-water-anim-with-spawner", sub_0824b70);
    RECON_REGISTER_NATIVE(g_16495c8, "stop-water-anim-water-id", sub_0824cc0);
    RECON_REGISTER_NATIVE(g_16495e0, "stop-water-anim-channel-id", sub_0824d30);
    RECON_REGISTER_NATIVE(g_16495f8, "reset-water-animated-grid", sub_0824da0);
    RECON_REGISTER_NATIVE(g_1649610, "stop-water-anim-water", sub_0824dc0);
    RECON_REGISTER_NATIVE(g_1649628, "set-water-joint-grid-active-state", sub_0824e20);
    RECON_REGISTER_NATIVE(g_1649640, "set-water-relative-time", sub_0824e90);
    RECON_REGISTER_NATIVE(g_1649658, "set-water-waves-amplitude", sub_0824ef0);
    RECON_REGISTER_NATIVE(g_1649670, "set-water-waves-velocity", sub_0825050);
    RECON_REGISTER_NATIVE(g_1649688, "use-rain-intensity-values", sub_0825150);
    RECON_REGISTER_NATIVE(g_16496a0, "use-wind-intensity-values", sub_0825280);
    RECON_REGISTER_NATIVE(g_16496b8, "use-rain-abstract-intensity-value", sub_08253f0);
    RECON_REGISTER_NATIVE(g_16496d0, "reset-rain-abstract-intensity", sub_0825460);
    RECON_REGISTER_NATIVE(g_16496e8, "get-wind-direction", sub_0825480);
    RECON_REGISTER_NATIVE(g_1649700, "get-wind-speed", sub_0825510);
    RECON_REGISTER_NATIVE(g_1649718, "set-water-offset", sub_0825530);
    RECON_REGISTER_NATIVE(g_1649730, "get-water-time", sub_0825600);
    RECON_REGISTER_NATIVE(g_1649748, "set-water-waves-velocity-timed", sub_0825620);
    RECON_REGISTER_NATIVE(g_1649760, "clear-water-waves-velocity", sub_08256e0);
    RECON_REGISTER_NATIVE(g_1649778, "set-water-grid-influence", sub_0825720);
    RECON_REGISTER_NATIVE(g_1649790, "get-water-offset", sub_08257c0);
    RECON_REGISTER_NATIVE(g_16497a8, "set-water-state", sub_0825860);
    RECON_REGISTER_NATIVE(g_16497c0, "get-water-state", sub_08258e0);
    RECON_REGISTER_NATIVE(g_16497d8, "set-deformation-of-water-unit", sub_0825950);
    RECON_REGISTER_NATIVE(g_16497f0, "use-reflections", sub_0825a10);
    RECON_REGISTER_NATIVE(g_1649808, "use-reflection-plane", sub_0825a80);
    RECON_REGISTER_NATIVE(g_1649820, "use-reflection-plane-with-bbox", sub_0825b70);
    RECON_REGISTER_NATIVE(g_1649838, "use-reflection-plane-with-corners", sub_0825c90);
    RECON_REGISTER_NATIVE(g_1649850, "set-reflection-plane-info", sub_0825e20);
    RECON_REGISTER_NATIVE(g_1649868, "force-reflections", sub_0825f00);
    RECON_REGISTER_NATIVE(g_1649880, "set-rain-state", sub_0825f70);
    RECON_REGISTER_NATIVE(g_1649898, "set-rain-ripples-state", sub_0826000);
    RECON_REGISTER_NATIVE(g_16498b0, "add-ripple", sub_0826070);
    RECON_REGISTER_NATIVE(g_16498c8, "add-line-ripple", sub_0826130);
    RECON_REGISTER_NATIVE(g_16498e0, "set-ripples-center-and-scale", sub_0826230);
    RECON_REGISTER_NATIVE(g_16498f8, "set-ripples-values", sub_08262f0);
    RECON_REGISTER_NATIVE(g_1649910, "set-time-to-dry-period", sub_0826410);
    RECON_REGISTER_NATIVE(g_1649928, "set-character-wet-mask-value", sub_0826470);
    RECON_REGISTER_NATIVE(g_1649940, "set-character-wet-mask-state", sub_08264f0);
    RECON_REGISTER_NATIVE(g_1649958, "set-character-wet-mask", sub_0826580);
    RECON_REGISTER_NATIVE(g_1649970, "set-max-character-wetness", sub_0826670);
    RECON_REGISTER_NATIVE(g_1649988, "make-character-more-wet", sub_08266e0);
    RECON_REGISTER_NATIVE(g_16499a0, "set-dry-iterations", sub_0826760);
    RECON_REGISTER_NATIVE(g_16499b8, "is-water-pat?", sub_08267c0);
    RECON_REGISTER_NATIVE(g_16499d0, "use-material-from-water-unit", sub_0826820);
    RECON_REGISTER_NATIVE(g_16499e8, "set-parameter-id-for-water-unit", sub_08268a0);
    RECON_REGISTER_NATIVE(g_1649a00, "override-settings-for-water-unit", sub_0826920);
    RECON_REGISTER_NATIVE(g_1649a18, "set-state-character-accumulates-snow-from-ground", sub_08269f0);
    RECON_REGISTER_NATIVE(g_1649a30, "set-state-character-accumulates-snow-from-sky", sub_0826a60);
    RECON_REGISTER_NATIVE(g_1649a48, "set-state-character-accumulates-from-water", sub_0826b00);
    RECON_REGISTER_NATIVE(g_1649a60, "set-ground-prints-type", DcGroundPrintsType);
    RECON_REGISTER_NATIVE(g_1649a78, "ground-prints-enable", DcGroundPrintsEnable);
    RECON_REGISTER_NATIVE(g_1649a90, "ground-prints-disable", DcGroundPrintsDisable);
    RECON_REGISTER_NATIVE(g_1649aa8, "spawn-snow-disturb", DcSpawnSnowDisturb);
    RECON_REGISTER_NATIVE(g_1649ac0, "set-shader-material-param", sub_0826d70);
    RECON_REGISTER_NATIVE(g_1649ad8, "set-single-shader-instance-param", sub_0826e40);
    RECON_REGISTER_NATIVE(g_1649af0, "set-shader-instance-param", sub_08270c0);
    RECON_REGISTER_NATIVE(g_1649b08, "set-shader-instance-uv-offset", sub_0827380);
    RECON_REGISTER_NATIVE(g_1649b20, "set-shader-instance-blend-offset", sub_0827480);
    RECON_REGISTER_NATIVE(g_1649b38, "set-shader-instance-ao-brightness", sub_0827540);
    RECON_REGISTER_NATIVE(g_1649b50, "set-shader-instance-diffuse-color", sub_0827600);
    RECON_REGISTER_NATIVE(g_1649b68, "set-shader-instance-anim-period", sub_0827760);
    RECON_REGISTER_NATIVE(g_1649b80, "set-shader-instance-anim-phase", sub_0827820);
    RECON_REGISTER_NATIVE(g_1649b98, "set-shader-instance-anim-amplitude", sub_08278e0);
    RECON_REGISTER_NATIVE(g_1649bb0, "set-shader-instance-anim-offset", sub_08279a0);
    RECON_REGISTER_NATIVE(g_1649bc8, "set-shader-instance-spec-brightness", sub_0827a60);
    RECON_REGISTER_NATIVE(g_1649be0, "set-shader-instance-env-strength", sub_0827b20);
    RECON_REGISTER_NATIVE(g_1649bf8, "set-shader-instance-incandescence-strength", sub_0827be0);
    RECON_REGISTER_NATIVE(g_1649c10, "set-shader-instance-fg-vertex-lighting-blend", sub_0827ca0);
    RECON_REGISTER_NATIVE(g_1649c28, "change-object-material", sub_0827d60);
    RECON_REGISTER_NATIVE(g_1649c40, "reset-object-materials", sub_0827e10);
    RECON_REGISTER_NATIVE(g_1649c58, "debug-draw-line", sub_0827e80);
    RECON_REGISTER_NATIVE(g_1649c70, "debug-draw-line-2d", sub_0827e90);
    RECON_REGISTER_NATIVE(g_1649c88, "debug-draw-box-2d", sub_0827ea0);
    RECON_REGISTER_NATIVE(g_1649ca0, "debug-draw-cross", sub_0827eb0);
    RECON_REGISTER_NATIVE(g_1649cb8, "debug-draw-triangle", sub_0827ec0);
    RECON_REGISTER_NATIVE(g_1649cd0, "debug-draw-locator", sub_0827ed0);
    RECON_REGISTER_NATIVE(g_1649ce8, "debug-draw-circle", sub_0827ee0);
    RECON_REGISTER_NATIVE(g_1649d00, "debug-draw-sphere", sub_0827ef0);
    RECON_REGISTER_NATIVE(g_1649d18, "debug-draw-string", sub_0827f00);
    RECON_REGISTER_NATIVE(g_1649d30, "debug-draw-string-2d", sub_0827f10);
    RECON_REGISTER_NATIVE(g_1649d48, "debug-draw-ngon", sub_0827f20);
    RECON_REGISTER_NATIVE(g_1649d60, "world-space-to-screen-space", sub_0827f30);
    RECON_REGISTER_NATIVE(g_1649d78, "debug-draw-clear-all", sub_0828040);
    RECON_REGISTER_NATIVE(g_1649d90, "debug-break", sub_0828050);
    RECON_REGISTER_NATIVE(g_1649da8, "debug-pause", sub_0828120);
    RECON_REGISTER_NATIVE(g_1649dc0, "box-int", sub_0828130);
    RECON_REGISTER_NATIVE(g_1649dd8, "box-float", sub_08281c0);
    RECON_REGISTER_NATIVE(g_1649df0, "box-symbol", sub_0828250);
    RECON_REGISTER_NATIVE(g_1649e08, "box-bool", sub_08282e0);
    RECON_REGISTER_NATIVE(g_1649e20, "print-call-stack", sub_0828370);
    RECON_REGISTER_NATIVE(g_1649e38, "print-vector3", sub_0828390);
    RECON_REGISTER_NATIVE(g_1649e50, "print-vector", sub_08283a0);
    RECON_REGISTER_NATIVE(g_1649e68, "print-point", sub_08283b0);
    RECON_REGISTER_NATIVE(g_1649e80, "string<-float", sub_08283c0);
    RECON_REGISTER_NATIVE(g_164a0a0, "print-float", sub_0828440);
    RECON_REGISTER_NATIVE(g_164a0b8, "print-integer", sub_0828450);
    RECON_REGISTER_NATIVE(g_164a0d0, "print-symbol", sub_0828460);
    RECON_REGISTER_NATIVE(g_164a0e8, "display", sub_0828470);
    RECON_REGISTER_NATIVE(g_164a100, "print-string", sub_0828470);
    RECON_REGISTER_NATIVE(g_164a118, "string-length", sub_0828480);
    RECON_REGISTER_NATIVE(g_164a130, "format", sub_08287a0);
    RECON_REGISTER_NATIVE(g_164a148, "sprintf", sub_08287a0);
    RECON_REGISTER_NATIVE(g_164a160, "invalid-string-id", sub_0828870);
    RECON_REGISTER_NATIVE(g_164a178, "debug-string<-string-id", sub_0828880);
    RECON_REGISTER_NATIVE(g_164a190, "string-id<-string", sub_08288e0);
    RECON_REGISTER_NATIVE(g_164a1a8, "string-id-concat-string", sub_0828950);
    RECON_REGISTER_NATIVE(g_164a1c0, "string-id-concat-int32", sub_08289e0);
    RECON_REGISTER_NATIVE(g_164a1d8, "cypher-get-text", sub_0828a60);
    RECON_REGISTER_NATIVE(g_164a1f0, "alloc-color", sub_0828af0);
    RECON_REGISTER_NATIVE(g_164a208, "alloc-vector", sub_0828bf0);
    RECON_REGISTER_NATIVE(g_164a220, "alloc-point", sub_0828ce0);
    RECON_REGISTER_NATIVE(g_164a238, "alloc-quat", sub_0828db0);
    RECON_REGISTER_NATIVE(g_164a250, "alloc-bound-frame", sub_0828f00);
    RECON_REGISTER_NATIVE(g_164a268, "alloc-vector3", sub_0829040);
    RECON_REGISTER_NATIVE(g_164a280, "facing-point?", DcFacingPointP);
    RECON_REGISTER_NATIVE(g_164a298, "facing-point-xz?", DcFacingPointXZP);
    RECON_REGISTER_NATIVE(g_164a2b0, "pow-float", sub_08296e0);
    RECON_REGISTER_NATIVE(g_164a2c8, "random-float", sub_0829770);
    RECON_REGISTER_NATIVE(g_164a2e0, "random-integer", sub_0829780);
    RECON_REGISTER_NATIVE(g_164a2f8, "uint64-upper-half", sub_0829830);
    RECON_REGISTER_NATIVE(g_164a310, "disc?", sub_0829890);
    RECON_REGISTER_NATIVE(g_164a328, "is-japan?", sub_0829910);
    RECON_REGISTER_NATIVE(g_164a340, "is-final-build?", sub_0829930);
    RECON_REGISTER_NATIVE(g_164a358, "is-locked-at-30fps?", sub_0829940);
    RECON_REGISTER_NATIVE(g_164a370, "platform-windows?", sub_0829960);
    RECON_REGISTER_NATIVE(g_164a388, "replay-active?", sub_0829970);
    RECON_REGISTER_NATIVE(g_164a3a0, "get-delta-time", sub_0829990);
    RECON_REGISTER_NATIVE(g_164a3b8, "from-ups-no-dt", sub_08299a0);
    RECON_REGISTER_NATIVE(g_164a3d0, "int32-array-count", sub_0829a10);
    RECON_REGISTER_NATIVE(g_164a3e8, "int32-array-at", sub_0829a70);
    RECON_REGISTER_NATIVE(g_164a400, "auto-save-in-progress", sub_0829b00);
    RECON_REGISTER_NATIVE(g_164a418, "hash-lookup", sub_0829b20);
    RECON_REGISTER_NATIVE(g_164a430, "lookup-symbol", DcLookupSymbol);
    RECON_REGISTER_NATIVE(g_164a448, "add-import-module", sub_0829cb0);
    RECON_REGISTER_NATIVE(g_164a460, "add-load-module", sub_0829d50);
    RECON_REGISTER_NATIVE(g_164a478, "is-fma", sub_0829df0);
    RECON_REGISTER_NATIVE(g_164a490, "parent", sub_0829e10);
    RECON_REGISTER_NATIVE(g_164a4a8, "unparent", sub_0829f10);
    RECON_REGISTER_NATIVE(g_164a4c0, "enable-player-parenting", sub_0829f80);
    RECON_REGISTER_NATIVE(g_164a4d8, "task-subnode-complete", sub_082a020);
    RECON_REGISTER_NATIVE(g_164a4f0, "task-subnode-active?", sub_082a210);
    RECON_REGISTER_NATIVE(g_164a508, "task-subnode-get-active-continue", sub_082a280);
    RECON_REGISTER_NATIVE(g_164a520, "task-subnode-set-active-continue", sub_082a310);
    RECON_REGISTER_NATIVE(g_164a538, "task-subnode-play", sub_082a4c0);
    RECON_REGISTER_NATIVE(g_164a550, "task-subnode-disable", sub_082a5b0);
    RECON_REGISTER_NATIVE(g_164a568, "task-node-active?", sub_082a650);
    RECON_REGISTER_NATIVE(g_164a580, "task-find", sub_082a6c0);
    RECON_REGISTER_NATIVE(g_164a598, "task-get-current", sub_082a780);
    RECON_REGISTER_NATIVE(g_164a5b0, "task-want-load-levels-fully-spawned?", sub_082a7e0);
    RECON_REGISTER_NATIVE(g_164a5c8, "task-attempt-count", sub_082a8a0);
    RECON_REGISTER_NATIVE(g_164a5e0, "task-fail!", sub_082a960);
    RECON_REGISTER_NATIVE(g_164a5f8, "task-fail-if-active!", sub_082aa90);
    RECON_REGISTER_NATIVE(g_164a610, "task-elapsed-time", sub_082ac10);
    RECON_REGISTER_NATIVE(g_164a628, "game-task-graph-login", sub_082ace0);
    RECON_REGISTER_NATIVE(g_164a640, "get-process-user-id", sub_082acf0);
    RECON_REGISTER_NATIVE(g_164a658, "get-parent-process-user-id", sub_082ad70);
    RECON_REGISTER_NATIVE(g_164a670, "force-exposure-value", sub_082ada0);
    RECON_REGISTER_NATIVE(g_164a688, "get-current-frame-count", sub_082ae50);
    RECON_REGISTER_NATIVE(g_164a6a0, "xz-plane-dist", sub_082ae60);
    RECON_REGISTER_NATIVE(g_164a6b8, "mark-actor-textures-for-load", sub_082afc0);
    RECON_REGISTER_NATIVE(g_164a6d0, "mark-level-textures-for-load", sub_082b020);
    RECON_REGISTER_NATIVE(g_164a6e8, "force-stall-for-level-load", sub_082b160);
    RECON_REGISTER_NATIVE(g_164a700, "force-stall-for-actor-load", sub_082b170);
    RECON_REGISTER_NATIVE(g_164a718, "wrap-string", sub_082b210);
    RECON_REGISTER_NATIVE(g_164a730, "line-count?", sub_082b520);
}
