// shared/src/gamelib/gameplay/ai/agent and gameplay/nav (TU 874, 883).
// NOT an original header. Owner player8. [V] accessed offsets, [I] inferred types.
// INFERRED: virtual signatures reflect the slots used here. Unobserved arguments
// and zero-return widths in default callbacks remain UNRESOLVED.
#pragma once
#include "unk/player-nav-actions.h"
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/gamelib-script.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"

// [V] Character +0x600 holds the machine. Its +0x1d0 points back at the character.
// Access only the observed fields, leaving the unverified ranges opaque.
namespace NavDetail {
using Machine = Unk_Fsm_14f2948;
template<class T> inline T& field(void* p, ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
template<class T> inline const T& field(const void* p, ptrdiff_t offset)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p) + offset);
}
template<class R, class... A> inline R slot(void* p, size_t offset, A... args)
{
    using Fn = R (*)(void*, A...);
    return field<Fn>(field<void*>(p, 0), offset)(p, args...);
}
inline Machine* machine(const void* p) { return field<Machine*>(p, 0x600); }
inline Character* character(const Machine* m) { return field<Character*>(m, 0x1d0); }
inline U32 frame(const void* p) { return field<U32>(field<void*>(p, 0xb0), 0x10); }
inline void* controller(void* p, size_t offset) { return slot<void*>(field<void*>(p, 0x610), offset); }
inline const Unk_FsmStateDesc* current(const Machine* m)
{
    return m->m_pState ? m->m_pState->field_10 : nullptr;
}
inline Unk_ActionPack* resolve(Machine* m, size_t offset)
{
    return static_cast<Unk_ActionPack*>(sub_0898540(&field<U32>(m, offset)));
}
inline U32 emptyHandle()
{
    U32 h;
    sub_0898520(&h, nullptr);
    return h;
}
} // namespace NavDetail






void sub_089e6d0(Unk_NavControl*, const Unk_Vec4*, Unk_NavCharacter*);
Process* sub_08a8a80(Unk_ActionPack*);

extern const char* const g_14e5b20[];

extern Unk_FsmStateDesc g_167b330;   // [N] Stopped, registration 0x883bf0
extern void* vt_14e56d0[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x87f690
extern Unk_FsmStateDesc g_167b270;   // [N] Starting, registration 0x883bf0
extern void* vt_14e5728[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x87fab0
extern void* vt_14e5780[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x8806d0
extern Unk_FsmStateDesc g_167b348;   // [N] Stopping, registration 0x883bf0
extern void* vt_14e57d8[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x882590
extern void* vt_14e5830[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x8826d0
extern Unk_FsmStateDesc g_167b2d0;   // [N] PlayingEnterAnimation, registration 0x883bf0
extern void* vt_14e5888[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x8827f0
extern Unk_FsmStateDesc g_167b360;   // [N] PlayingGivenAnimation, registration 0x883bf0
extern void* vt_14e58e0[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x882eb0
extern Unk_FsmStateDesc g_167b2b8;   // [N] Interrupted, registration 0x883bf0
extern void* vt_14e5a68[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x883050
extern Unk_FsmStateDesc g_167b258;   // [N] UsingActionPack, registration 0x883bf0
extern void* vt_14e5938[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x883090
extern Unk_FsmStateDesc g_167b2a0;   // [N] StartingToExitActionPack, registration 0x883bf0
extern void* vt_14e5990[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x883150
extern Unk_FsmStateDesc g_167b2e8;   // [N] ExitingActionPack, registration 0x883bf0
extern void* vt_14e59e8[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x8833c0
extern Unk_FsmStateDesc g_167b318;   // [N] BlindMoving, registration 0x883bf0
extern void* vt_14e5ac0[];   // [V] vtable object: 9 slots from +0x10 (the factory loads the base, then adds 0x10), factory 0x883870

#include "unk/leg-ik.h"
#include "unk/region.h"
#include "unk/player-main.h"
#include "unk/game-net.h"
void sub_054de30(void*, Unk_NavCharacter*);


bool sub_0873d30(Unk_Vec4*, NavMap*, void*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*);
Locator sub_09e74c0(void*, const Locator*, const Locator*, float, float, float);

namespace NavDetail {
// [V] Quaternion Z basis, including the fourth lane produced by the unpack sequence.
inline __m128 forward(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(x, x), _mm_mul_ps(y, y)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
}
// [V] The look-at methods assert out-of-range priorities then use entry zero.
inline void* lookAt(Unk_NavCharacter* p, U32 priority)
{
    U8* entry = field<U8*>(p, 0x620) + (priority < 2 ? priority * 0x70 : 0);
    field<void*>(entry, 0x28) = nullptr;
    field<U32>(entry, 0x30) = 0;
    entry[0x38] = g_115ae20;
    field<U32>(entry, 0x3c) = ~0u;
    return entry;
}
} // namespace NavDetail

#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/script.h"
const char* sub_0866e80(I32);
const char* sub_0866ea0(I32);
void sub_09fb7e0(void*, const U32*);


void sub_0974f40(Unk_Vec4*, Character*);
bool sub_08aa4d0(void*, Character*);
void sub_0bf2e90(const Unk_Bitmap2d*, Unk_Bitmap2dRay*, bool);
Unk_Vec4 sub_0985cd0(const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, bool*, bool);

namespace NavDetail {
// [V] Stack request at 0x869710 and machine records at +0x80 / +0x120.
// Copy only the live fields. BoundFrame has reference-aware assignment.
struct Request {
    U32 command;
    U8 params[0x1d];
    U8 pad_21[15];
    BoundFrame target;
    U32 handle, field_94;
    void reset()
    {
        command = 0;
        __builtin_memset(params, 0, sizeof(params));
        alignas(BoundFrame) U8 storage[sizeof(BoundFrame)];
        auto* blank = reinterpret_cast<BoundFrame*>(storage);
        sub_0a7b8e0(blank);
        target = *blank;
        handle = emptyHandle();
        field_94 = 0;
    }
    Request() : command(0), params{}, handle(~0u) { reset(); }
    void copyFrom(const Request& other)
    {
        command = other.command;
        __builtin_memcpy(params, other.params, sizeof(params));
        target = other.target;
        handle = other.handle;
        field_94 = other.field_94;
    }
};
static_assert(sizeof(Request) == 0xa0, "nav request stride");
inline bool findMesh(Unk_NavControl* control, const Locator* parent, __m128 local, float threshold)
{
    Unk_FindNavMeshParams q;
    q.m_pos = _mm_add_ps(UnkQ_Rotate(parent->m_rot.m, local), parent->m_pos.m);
    q.m_radius = 0.1f;
    q.m_yThreshold = threshold < 0 ? 2.0f : threshold;
    q.m_bindSpawnerId = control->field_28;
    q.field_1c = 0;
    q.m_pPoly = nullptr;
    q.m_pMesh = nullptr;
    sub_089a6e0(g_1520860, &q);
    return q.m_pPoly != nullptr;
}
inline __m128 unitOrZero(__m128 v)
{
    __m128 sq = UnkV_Dot3(v, v);
    return _mm_blendv_ps(_mm_setzero_ps(), _mm_mul_ps(v, UnkV_RsqrtNR(sq)),
                         _mm_cmplt_ps(_mm_set1_ps(1.0e-30f), sq));
}
} // namespace NavDetail

#include "unk/joint-modifiers.h"
extern void* vt_14e45b8[];
extern void (*g_167aff0)(void*, void*);
bool sub_09e6c80(void*, Unk_AnimStateInstance*, Locator*);
// TU 1127 defines Destroy in its .cpp, but joint-modifiers.h omits the method.
void sub_0a0d040(Unk_JointModifiers*) __asm__("_ZN18Unk_JointModifiers7DestroyEv");
#include "unk/level.h"
void sub_0a0d200(Unk_JointModifiers*, ptrdiff_t, uintptr_t, uintptr_t) __asm__("_ZN18Unk_JointModifiers8RelocateElmm");
extern const char* const g_14e5b90[];
extern const char* const g_14e5b60[];
extern const char* const g_14e5bd0[];

#include "unk/memory.h"
#include "unk/msg.h"
inline void* operator new(size_t, void* p) noexcept { return p; }
extern void* vt_14e5a40[];
const void* sub_09f9670(const void*);
void* sub_09fa7c0(void*);
// Anim node library method is defined privately in TU 1110.
U32 sub_09f4e30(const Unk_AnimNodeLibrary*) __asm__("_ZNK19Unk_AnimNodeLibrary14GetMaxNodeSizeEv");
namespace NavDetail {
inline void drainPath(Machine* m)
{
    auto& pending = field<Unk_PathFindResults*>(m, 0x3c0);
    if (!pending) return;
    Unk_PathFindResults result;
    __builtin_memset(&result, 0, 0x470);
    result.field_410 = -1;
    result.field_444 = 3.402823466e38f;
    sub_08681a0(character(m))->sub_089ff00(pending, &result);
    pending = nullptr;
}
}
void sub_0899400(Unk_ReachablePolysResults*);
struct Unk_LipSyncWeight {
    float m_weight;
    float m_last;
    Unk_LipSyncWeight();
    void Update(float level, void* pAnimControl);
};
// Character is abstract. Refer to its base-object constructor in character.cpp.
void sub_07be6f0(Character*) __asm__("_ZN9CharacterC2Ev");
#include "unk/ndlib-fx.h"

extern "C" int sprintf(char*, const char*, ...);
namespace NavDetail {
inline float distance3(__m128 a, __m128 b)
{
    auto delta = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
}
inline float distanceXZ(__m128 a, __m128 b)
{
    auto delta = _mm_sub_ps(a, b);
    auto sq = _mm_mul_ps(delta, delta);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
}
inline Process* blockingOwner(Machine* m)
{
    auto* pack = resolve(m, 0x2d8);
    if (!pack || field<U32>(pack, 8) != 0xac710200) return nullptr;
    auto* owner = sub_08a8a80(pack);
    return owner != character(m) ? owner : nullptr;
}
inline __m128 cross3(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)),
                                     _mm_mul_ps(b, _mm_permute_ps(a, 9))), 9);
}
}
void sub_0a0d2c0(Unk_JointModifiers*) __asm__("_ZN18Unk_JointModifiers8Update28Ev");
void sub_0a0d350(Unk_JointModifiers*) __asm__("_ZN18Unk_JointModifiers8Update30Ev");
void sub_0a0d3e0(Unk_JointModifiers*) __asm__("_ZN18Unk_JointModifiers8Update38Ev");
AnimLayer* sub_09fa650(void*, U32);
void sub_09e6720(Unk_AnimStateLayer*, const Locator*, Locator*, float);
void sub_07ccb40(ProcessPhysRope*, Process*, const Unk_Vec4*, const Unk_Vec4*, bool);
bool sub_09df520(Unk_AnimStateLayer*, U32, void*, void*, void*, U32, bool);
float sub_07c2650(float);

void sub_07bb4f0(Unk_LegRaycaster*, const Unk_Vec4*);
Unk_PathFindResults* sub_089fd80(Unk_NavControl*, const Locator&, Process*, const Unk_Vec4&,
                                 const Unk_Vec4&, Unk_NavId, Unk_NavId, U32, const char*, U32, const char*, U32);
namespace NavDetail {
inline U32 waypointCount(const void* path)
{
    RECON_ASSERT(field<U32>(path, 0) <= 64, "m_count >= 0 && m_count <= kMaxCount",
                 ".\\gamelib/gameplay/nav/path-waypoints.h", "GetWaypointCount", 38);
    U32 count = field<U32>(path, 0);
    return count <= 64 ? count : 0;
}
inline Unk_Vec4 localPosition(const Locator* parent, const Unk_Vec4& pos)
{
    return UnkQ_InvRotate(parent->m_rot.m, _mm_sub_ps(pos.m, parent->m_pos.m));
}
}
#include "unk/text.h"
bool sub_08990f0(const Unk_NavMeshHandle*);
#include "unk/sfx-process.h"
#include "unk/state-script.h"
void sub_0929e30(Unk_CastJob*, const Unk_Vec4*, const Unk_Vec4*, const Unk_ProbeFilter28*, U32, I32);
U32 sub_0a0c2a0(const void*);
const void* sub_0a0c330(const void*, U32);
float sub_09d4630(const void*);
U32 sub_09d4640(const void*);
bool sub_089ffa0(Unk_NavControl*, const Locator&, Process*, const Unk_Vec4&,
                 const Unk_Vec4&, Unk_NavId, Unk_NavId, Unk_PathFindResults*);
bool sub_0975430(Character*, const void*);
void sub_08a9e40(void*, Character*);
namespace NavDetail {
inline void transition(Machine* m, const Unk_FsmStateDesc* state)
{
    m->SetupNextState(state, nullptr, 0);
    m->sub_0c02960();
}
inline void* locomotion(Machine* m) { return slot<void*>(field<void*>(m, 0x1c8), 0x30); }
inline void* actionFor(Machine* m, U32 type)
{
    return slot<void*>(field<void*>(m, 0x1c8), 0x20, type);
}
inline Unk_NavCharacter* npc(Machine* m)
{
    return reinterpret_cast<Unk_NavCharacter*>(character(m));
}
}
extern U8* (*g_167afe8)(Character*, U32*);
extern void* vt_14e5138[];
void sub_0c852e0(void*, const char*, U8*, U32) __asm__("_ZN22Unk_MsgMemRing_14f5020C2EPKcPhj");
void sub_0a0cec0(Unk_JointModifiers*) __asm__("_ZN18Unk_JointModifiers4InitEv");
void sub_0a0cf20(Unk_JointModifiers*, Process*) __asm__("_ZN18Unk_JointModifiers5SetupEP7Process");
namespace NavDetail {
inline float angleBetween(__m128 a, __m128 b)
{
    float cosine = _mm_cvtss_f32(UnkV_Dot3(a, b));
    cosine = !(cosine <= 1) ? 1 : cosine > -1 ? cosine : -1;
    return __builtin_acosf(cosine);
}
inline const char* actionName(Unk_ActionPack* pack)
{
    U32 index = field<U32>(pack, 8) - 0xac710200;
    return index <= 6 ? g_14e5b90[index] : "???";
}
inline float targetDistance(Machine* m)
{
    return field<U32>(m, 0x3b4) <= 2 ? field<float>(sub_0869610(character(m)), 0x54)
                                      : field<float>(m, 0x2c0);
}
}
namespace NavDetail {
inline bool freeCell(Machine* m, const Unk_Vec4& pos)
{
    auto* map = sub_08681a0(character(m))->m_pNavMap;
    int32_t cell = 0;
    if (!map->sub_08ab8a0(pos, &cell)) return false;
    return !((field<U64>(map, 0xe20 + 8 * (U32(cell) >> 6)) >> (cell & 63)) & 1);
}
inline Unk_Vec4 lastPoint(void* path)
{
    U32 count = waypointCount(path);
    return count ? field<Unk_Vec4>(path, count * 16) : Unk_Vec4(_mm_setzero_ps());
}
}
extern const char* const g_14e5c00[];

extern void* vt_14e5158[];
extern void* vt_14e51a8[];
extern void* vt_14e51e0[];
bool sub_09e18c0(const Unk_AnimSimpleLayer*, const Locator*, Locator*);
Unk_Vec4 sub_0c6e910(const Unk_Vec4&, const Unk_Vec4&, float);
Unk_Vec4 sub_0874130(Character*, Unk_NavMesh*, Unk_NavPoly*, const Unk_Vec4*, float);
void* sub_0866f20(void*, void*);
Process* sub_0866f30(Process* p);
void* sub_0866fb0(void* out, Unk_NavCharacter* p);
void sub_0867230(void* entry, Character* p, const Unk_Vec4* pos);
void sub_08672c0(Unk_NavCharacter* p);
void sub_0867600(void* p);
void sub_0867780(void* p);
I32 sub_08677a0(Character* p, Unk_ProcessSpawnInfo* spawn);
void sub_08681b0(void*);
U32 sub_08681c0(void*);
U32 sub_08681d0(NdGameObject* p);
U32 sub_08682b0(const Unk_NavCharacter* p);
void* sub_08682c0(const Unk_NavCharacter* p);
U32 sub_08682e0(Unk_NavCharacter* p);
void sub_0868320(Unk_NavCharacter* p, const void* const* definitions, U32 count);
const char* sub_08684c0(const Unk_NavCharacter* p, I32 index);
U32 sub_08684e0(const Unk_NavCharacter* p, I32 index);
U32 sub_0868500(const Unk_NavCharacter* p, I32 index);
U32 sub_0868520(Unk_NavCharacter* p, void* anim);
void sub_08685a0(void*);
void sub_08685b0(void*);
void sub_08685c0(Character* p);
void sub_08685d0(Character* p, I64 delta, uintptr_t lo, uintptr_t hi);
const Unk_ActionPack* sub_0868860(const Unk_NavCharacter* p);
bool sub_08688b0(Unk_NavCharacter* p);
bool sub_08688f0(const Unk_NavCharacter* p, const Unk_ActionPack* pack);
bool sub_0868930(const Unk_NavCharacter* p);
Unk_ProcessFrames sub_0868960(const Unk_NavCharacter* p);
Unk_ProcessFrames sub_0868980(const Unk_NavCharacter* p);
Unk_ProcessFrames sub_08689a0(const Unk_NavCharacter* p);
Unk_ProcessFrames sub_08689c0(const Unk_NavCharacter* p);
bool sub_08689e0(const Unk_NavCharacter* p);
void sub_08689f0(Character* p, RigidBody* body);
void sub_0868c70(Unk_NavCharacter* p, const Unk_Mat44* transform, const Locator*, const Locator*);
void sub_0869190(Unk_NavCharacter* p);
U32 sub_08692b0(void*);
bool sub_08692c0(const Unk_NavCharacter* p);
bool sub_08692f0(const Unk_NavCharacter* p);
bool sub_0869350(const Unk_NavCharacter* p);
void sub_0869360(Unk_NavCharacter* p, U32 bit);
void sub_0869380(Unk_NavCharacter* p, U32 bit);
bool sub_08693a0(const Unk_NavCharacter* p, U32 bit);
void sub_08696c0(Unk_NavCharacter* p, const void* request);
bool sub_08698b0(Unk_NavCharacter* p, const Unk_Vec4* pos, float threshold);
void MoveToActionPack(Character* p, const Unk_ActionPack* pack, const Unk_NavMoveParams* params);
void sub_0869c30(Unk_NavCharacter* p, U32 id, const Unk_NavMoveParams* params);
void sub_0869e40(Unk_NavCharacter* p, Unk_ActionPack* pack);
void sub_0869e60(Unk_NavCharacter* p, Unk_ActionPack* pack, U8 mode, bool force);
void sub_086a100(Unk_NavCharacter* p, U8 value);
void sub_086a120(Unk_NavCharacter* p, U8 value);
void sub_086a140(Unk_NavCharacter* p, const U32* v);
void* sub_086a160(Unk_NavCharacter* p);
U32 sub_086a300(const Unk_NavCharacter* p);
Unk_Vec4 sub_086a310(const Unk_NavCharacter* p);
void sub_086a3b0(Character* p, U32 mode);
bool sub_086a420(NdGameObject* p);
void sub_086a470(Unk_NavCharacter* p, const void* data);
void* sub_086a4d0(Character* p);
U32 sub_086a4e0(Unk_NavCharacter* p);
bool sub_086a540(Unk_NavCharacter* p, U32 mode);
bool sub_086a5b0(Unk_NavCharacter* p, U32 mode);
bool sub_086a620(Unk_NavCharacter* p);
Unk_Vec4 sub_086a770(const Unk_NavCharacter* p);
Unk_Vec4 sub_086a810(Unk_NavCharacter* p);
void* sub_086a920(const Unk_NavCharacter* p, U32 i);
void sub_086a930(Unk_NavCharacter* p, const Unk_Vec4* pos, U32 priority);
void sub_086aa70(Unk_NavCharacter* p, const Unk_Vec4* pos, U32 priority);
void sub_086ab30(Unk_NavCharacter* p, Process* obj, U32 attachment, U32 priority);
void sub_086ac20(Unk_NavCharacter* p, Process* obj, U32 joint, U32 priority);
void sub_086ad10(Unk_NavCharacter* p, void* a, void* b, U32 priority);
void sub_086adc0(Unk_NavCharacter* p, U32 priority);
U32 sub_086aeb0(const Unk_NavCharacter* p);
Unk_Vec4 sub_086aee0(Character* p);
void sub_086b390(Character* p, const char*, U32, const char*, const Unk_Vec4* pos, I32 mode);
void sub_086b3c0(Character* p, const Unk_Vec4* pos, I32 i, U32 mode);
void sub_086b480(Character* p, const Unk_Vec4* pos, I32 i, U32 mode);
void sub_086b570(Unk_NavCharacter* p, U32 mode);
Unk_Vec4 sub_086b590(Character* p);
Unk_Vec4 sub_086b690(Character* p, I32 i);
Unk_Vec4 sub_086b6e0(Character* p, I32 i);
bool sub_086b7f0(const Unk_NavCharacter* p);
bool sub_086b810(const Unk_NavCharacter* p);
bool sub_086b840(const Unk_NavCharacter* p);
bool sub_086b880(const Unk_NavCharacter* p);
bool sub_086b890(const Unk_NavCharacter* p);
bool sub_086b8a0(const Unk_NavCharacter* p);
void sub_086b900(void*);
void sub_086b910(Unk_NavCharacter* p);
Locator sub_086b930(Character* p);
Unk_Vec4 sub_086bef0(Unk_NavCharacter* p);
void sub_086bf80(Character* p);
U32 sub_086c220(Unk_NavCharacter* p);
bool sub_086c360(void*);
void sub_086c370(Character* p, void* event);
void sub_086cb90(Character* p);
U32 sub_086cf50(void*);
bool sub_086cf60(Unk_NavCharacter* p);
void sub_086d150(void*);
void sub_086d160(Character* p);
void sub_086d590(Unk_NavCharacter* p);
void sub_086d5f0(Character* p);
void sub_086da10(Character* p);
void sub_086f1b0(Character* p);
Process* sub_086f5f0(Unk_NavCharacter* p);
void sub_086f680(Character* p);
void sub_086f6d0(Character* p);
void sub_086fb10(Unk_NavCharacter* p);
void sub_086fb50(Character* p, const BoundFrame* source);
void sub_086fd20(void*);
void sub_086fd30(void*);
Unk_Vec4 sub_086fd40(Unk_NavCharacter* p, const Unk_Vec4* target, const Unk_Vec4* direction);
Unk_Vec4 sub_086fee0(Unk_NavCharacter* p, const Unk_Vec4* from, const Unk_Vec4* to);
void sub_0870530(Unk_NavCharacter* p);
BoundFrame sub_0870540(Unk_NavCharacter* p, BoundFrame* source);
Locator sub_0870770(Unk_NavCharacter* p, const Locator* source);
Locator sub_0870a00(Unk_NavCharacter* p, const Locator* source);
void sub_0870c90(Character* p, void* anim);
bool sub_0870f10(Unk_NavCharacter* p, void*, U8* out);
void sub_0870f30(void*);
bool sub_0870fe0(Unk_NavCharacter* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, const Unk_Vec4* offsets, U32 count, bool firstGrid);
bool sub_0871150(Process* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, bool firstGrid);
void sub_08711e0(void*);
bool sub_08711f0(Process* p, const Unk_Vec4* pos, bool firstGrid);
Unk_Vec4 sub_0871240(Unk_NavCharacter* p, const Unk_Vec4* start, const Unk_Vec4* end, const Unk_Vec4* offsets, U32 count, bool firstGrid);
bool sub_0871370(Unk_NavCharacter* p, Unk_Vec4* out, const Unk_Vec4* start, const Unk_Vec4* end, bool firstGrid);
Unk_Vec4 sub_08715a0(Unk_NavCharacter* p, const Unk_Vec4* pos, const Unk_Vec4* dir, const Unk_Vec4* arg, bool* flag, bool mode);
Unk_Vec4 sub_0871960(Unk_NavCharacter* p, const Unk_Vec4* pos, const Unk_Vec4* start);
Unk_Vec4 sub_0871ac0(Unk_NavCharacter* p, const Unk_Vec4* start, const Unk_Vec4* dir, const Unk_Vec4* arg, bool* flag, bool mode);
void sub_0871c30(Unk_NavCharacter* p, Process* rope);
void sub_0871cf0(Unk_NavCharacter* p);
bool sub_0871d90(const Unk_NavCharacter* p);
bool sub_0871de0(Character* p);
bool sub_0871e10(const Unk_NavCharacter* p);
void sub_0871e20(Unk_NavCharacter* p, U8 value);
bool sub_0871e40(const Unk_NavCharacter* p);
void sub_0871e50(Unk_NavCharacter* p, U8 value);
bool sub_0871e70(const Unk_NavCharacter* p);
float sub_0871e80(const Unk_NavCharacter* p);
void sub_0871e90(Unk_NavCharacter* p, float value);
void sub_0871ea0(Unk_NavCharacter* p, const void* entries);
void sub_0871f40(Unk_NavCharacter* p);
void sub_0871f50(Character* p);
void sub_0871f90(Unk_NavCharacter* p, void* arg, U8 mode);
void sub_0871fc0(Unk_NavCharacter* p);
void sub_0872000(void*);
void sub_0872010(void*);
Unk_Vec4 sub_0872020(const Unk_NavCharacter* p);
bool sub_08720b0(Unk_NavCharacter* p);
bool sub_0872130(Unk_NavCharacter* p);
U32 sub_0872360(const Unk_NavCharacter* p);
void sub_0872390(Character* p, bool reset);
void sub_08723d0(void*);
Locator sub_08723e0(const Unk_NavCharacter* p, U32 joint);
Locator sub_08724a0(const Unk_NavCharacter* p);
void sub_0872730(Unk_NavCharacter* p);
float sub_08727c0(Unk_NavCharacter* p);
bool sub_08727e0(Unk_NavCharacter* p, const Unk_Vec4* pos, float threshold);
bool sub_0872970(const Unk_NavCharacter* p);
U32 sub_08729b0(void*);
bool sub_08729c0(Process* p);
U32 sub_08729e0(void*);
void sub_0872a80(Unk_NavCharacter* p);
float sub_0872a90(Unk_NavCharacter* p);
void sub_0872b00(void* p);
bool sub_0872b10(void* p, void*, Unk_NavCharacter* owner);
void sub_0872b50(void*);
void sub_0872b60(void* p);
bool sub_0872b70(void* p, Unk_AnimStateInstance* state, Locator* out);
Locator sub_0872d30(void* context, const Locator* a, const Locator* b, float t0, float t1, float t);
void sub_0872d50(Locator* out, void* p, Unk_AnimStateInstance* state);
void sub_0872ee0(void* self, void* arg);
Locator sub_0872f60(void* p, const Locator* source);
void sub_0873260(void* p);
float sub_0873270(void*);
bool sub_0873280(void* p, Unk_AnimStateInstance* state, float* out);
float sub_08733e0(void*, const float* a, const float* b, float, float, float t);
void sub_0873400(void* p);
float sub_0873410(void*);
bool sub_0873420(void* p, Unk_AnimStateInstance* state, float* out);
float sub_0873590(void*, const float* a, const float* b, float, float, float t);
float sub_08735b0(void* p);
bool sub_08736c0(Unk_AnimStateInstance* state, void*, const void* data);
void sub_0873750();
void sub_0878ae0(void*);
void sub_0878af0(void*);
void sub_0878b00(Unk_CinematicParams* out, Unk_ActionPack* pack, Unk_NavCharacter* p);
void sub_0878d70(NavDetail::Machine* m);
void sub_0879090(NavDetail::Machine* m, void* actions, void*, Character* p);
void sub_08792a0(NavDetail::Machine* m, float distance);
void sub_08793b0(NavDetail::Machine* m, intptr_t delta, const void* lo, const void* hi);
void sub_0879420(void*);
void sub_0879430(void*);
void sub_0879440(void*);
void sub_0879450(void*);
void sub_0879460(void*);
Unk_Vec4 sub_0879470(NavDetail::Machine* m);
const char* sub_0879520(NavDetail::Machine* m);
void sub_08795a0(NavDetail::Machine* m, U32 mode, const Unk_Vec4* pos);
bool sub_08795c0(NavDetail::Machine* m);
bool sub_08795d0(NavDetail::Machine* m);
Process* sub_08795e0(NavDetail::Machine* m);
bool sub_0879630(NavDetail::Machine* m);
bool sub_0879660(NavDetail::Machine* m);
Unk_ProcessFrames sub_08796a0(NavDetail::Machine* m);
U32 sub_0879700(NavDetail::Machine* m, const void* data);
void sub_0879a60(NavDetail::Machine* m);
void sub_0879ba0(NavDetail::Machine* m);
void sub_0879fd0(NavDetail::Machine* m);
void sub_087a930(NavDetail::Machine* m);
void* sub_087a980(void* out, NavDetail::Machine* m);
bool sub_087aa30(NavDetail::Machine* m);
void sub_087aa40(NavDetail::Machine* m);
void sub_087ab20(NavDetail::Machine* m);
bool sub_087acb0(NavDetail::Machine* m, void* request);
bool sub_087ad30(NavDetail::Machine* m);
void sub_087ad40(NavDetail::Machine* m);
bool sub_087ad80(NavDetail::Machine* m);
void sub_087aee0(NavDetail::Machine* m, Unk_ActionPack* pack);
bool sub_087b090(NavDetail::Machine* m);
bool sub_087b0a0(NavDetail::Machine* m);
bool sub_087b0b0(NavDetail::Machine* m);
void sub_087b0c0(NavDetail::Machine* m);
void sub_087b3e0(NavDetail::Machine* m, U32 mode);
void sub_087b780(NavDetail::Machine* m, U32 mode);
void sub_087b910(NavDetail::Machine* m);
void sub_087b930(NavDetail::Machine* m);
void sub_087ba80(NavDetail::Machine* m, Unk_ActionPack* pack);
bool sub_087bca0(NavDetail::Machine* m);
void sub_087bcb0(NavDetail::Machine* m);
void sub_087be20(NavDetail::Machine* m, const char* file, U32 line, const char* func);
bool sub_087bfc0(NavDetail::Machine* m);
void sub_087bfd0(NavDetail::Machine* m);
bool sub_087c280(NavDetail::Machine* m, const Unk_ActionPack* pack);
void sub_087c340(NavDetail::Machine* m, Unk_ActionPack* pack);
bool sub_087c520(NavDetail::Machine* m);
void sub_087c530(NavDetail::Machine* m);
bool sub_087c600(NavDetail::Machine* m, const Unk_Vec4* pos);
bool sub_087c670(NavDetail::Machine* m, void* path);
float sub_087ca50(NavDetail::Machine* m);
bool sub_087ca90(const Unk_Vec4* a, const Unk_Vec4* b, float radius);
bool sub_087cc30(NavDetail::Machine* m);
void sub_087cc50(NavDetail::Machine* m);
bool sub_087d210(NavDetail::Machine* m);
void sub_087d450(NavDetail::Machine* m, void* data, bool flag);
void sub_087d9d0(NavDetail::Machine* m, Unk_PathWaypoints* path);
bool sub_087df90(NavDetail::Machine* m);
bool sub_087e220(NavDetail::Machine* m);
void sub_087e360(NavDetail::Machine* m, void* path);
void sub_087e6e0(NavDetail::Machine* m, void* data);
void sub_087e730(NavDetail::Machine* m, void* data);
void sub_087ef20(NavDetail::Machine* m, const Unk_Mat44* transform);
void sub_087f060(NavDetail::Machine* m, void* path, bool flag);
void sub_087f240(void*);
void sub_087f250(void*);
Unk_ActionPack* sub_087f260(NavDetail::Machine* m);
bool sub_087f290(NavDetail::Machine* m, Unk_ActionPack* pack);
void sub_087f370(NavDetail::Machine* m, Unk_ActionPack* pack);
void sub_087f3e0(NavDetail::Machine* m);
void sub_087f420(NavDetail::Machine* m);
void sub_087f430(Unk_BehaviorFsmState* s);
void sub_087f510(Unk_BehaviorFsmState*, const char* fmt, ...);
void sub_087f5d0(Unk_BehaviorFsmState*, const char* fmt, ...);
Unk_BehaviorFsmState* sub_087f690(const Unk_FsmStateDesc* desc, void*);
void sub_087f6d0(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_087fab0(const Unk_FsmStateDesc* desc, void*);
void sub_087faf0(Unk_BehaviorFsmState* s, void* path);
bool sub_0880640(NavDetail::Machine* m);
bool sub_0880650(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_08806d0(const Unk_FsmStateDesc* desc, void*);
void sub_0880710(Unk_BehaviorFsmState* s, void* path, bool constrained);
bool sub_0881900(NavDetail::Machine* m);
void sub_0881910(Unk_BehaviorFsmState* s, void* path);
Unk_BehaviorFsmState* sub_0882590(const Unk_FsmStateDesc* desc, void*);
void sub_08825d0(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_08826d0(const Unk_FsmStateDesc* desc, void*);
void sub_0882710(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_08827f0(const Unk_FsmStateDesc* desc, void*);
void sub_0882830(Unk_BehaviorFsmState* s);
bool sub_0882e60(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_0882eb0(const Unk_FsmStateDesc* desc, void*);
bool sub_0882ef0(NavDetail::Machine* m);
void sub_0882f00(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_0883050(const Unk_FsmStateDesc* desc, void*);
Unk_BehaviorFsmState* sub_0883090(const Unk_FsmStateDesc* desc, void*);
void sub_08830d0(Unk_BehaviorFsmState* s);
Unk_BehaviorFsmState* sub_0883150(const Unk_FsmStateDesc* desc, void*);
void sub_0883190(Unk_BehaviorFsmState* s, void* path);
bool sub_08833b0(NavDetail::Machine* m);
Unk_BehaviorFsmState* sub_08833c0(const Unk_FsmStateDesc* desc, void*);
void sub_0883400(Unk_BehaviorFsmState* s, void* path);
Unk_BehaviorFsmState* sub_0883870(const Unk_FsmStateDesc* desc, void*);
void sub_08838b0(void*);
void sub_08838c0(void* p);
void sub_08838d0(Unk_BehaviorFsmState* s);
void sub_0883970(void*);
void sub_0883980(void*);
void sub_0883990(void* p);
bool sub_08839a0(void*);
void sub_08839b0(void*);
void sub_08839c0(void* p);
void sub_08839d0(void*);
void sub_08839e0(void* p);
bool sub_08839f0(void*);
void sub_0883a00(void*);
void sub_0883a10(void* p);
bool sub_0883a20(void*);
void sub_0883a30(void*);
void sub_0883a40(void* p);
bool sub_0883a50(void*);
void sub_0883a60(void*);
void sub_0883a70(void* p);
void sub_0883a80(void*);
void sub_0883a90(void* p);
bool sub_0883aa0(void*);
void sub_0883ab0(void*);
void sub_0883ac0(void* p);
bool sub_0883ad0(void*);
void sub_0883ae0(void*);
void sub_0883af0(void* p);
bool sub_0883b00(void*);
void sub_0883b10(void*);
void sub_0883b20(void* p);
bool sub_0883b30(void*);
void sub_0883b40(NavDetail::Machine* m);
void sub_0883b50(NavDetail::Machine* m);
void sub_0883b70(void*);
void sub_0883b80(void* p);
void sub_0883b90(void*);
bool sub_0883ba0(void*);
void sub_0883bb0(void*);
void sub_0883bc0(void* p);
void sub_0883bd0(void*);
bool sub_0883be0(void*);
void sub_0883bf0();
