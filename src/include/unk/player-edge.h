// Player edges and object queries (TU 461, 476, 510). Not an original header.
// INFERRED: field views at observed offsets, virtual signatures and action types.
// UNRESOLVED: unused arguments and return widths of zero-result leaf callbacks.
#pragma once
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/feature.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/ndlib-io.h"
#include "unk/render.h"
#include "unk/script.h"
#include "unk/corelib-memory.h"

namespace EdgeDetail {
using Controller = MoveActionController;
using Edge = Unk_FeatureEdgeRef;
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
inline Controller* control(const void* p) { return field<Controller*>(p, 0x10a0); }
inline bool finishing(const Unk_MoveAction* a) { return (a->m_state | 1) == 3; }
inline auto animData(Controller* c) -> decltype(sub_09fa7b0(nullptr))
{
    return sub_09fa7b0(sub_07dcc00(c->m_pOwner));
}
} // namespace EdgeDetail

extern Unk_StateRecord g_15df390, g_15df3b0;
extern void* vt_14b5530[];
extern void* vt_014e3a80[];
Unk_Vec4 GetDefaultCameraLookAtPoint(Character*);
void sub_0452520(MoveActionController*);

void* operator new(size_t, void*); extern U8* const g_1512af0;
extern void* vt_14b55d8[];
extern void* vt_14b9008[];
extern void* vt_14b8880[];
extern U32 g_15df388;
Unk_RenderCamera sub_04af780(int screen, bool adjust);
PlayerMoveSequencer* sub_049dc80(Character*);
float sub_07be3b0(Unk_PlayerJoypad*);
bool sub_04b1720(Character*, U32, float);
StringId32 sub_04d1c60(Character*, StringId32);
void sub_0498530(void*, U32, float, float, const BoundFrame*, int);
void sub_0c84610(U32);          // MsgSetThreadChannel
void sub_0c84a70(const char*, ...);

namespace EdgeDetail {
inline __m128 unit(__m128 v)
{
    auto sq = UnkV_Dot3(v, v);
    return _mm_and_ps(_mm_cmplt_ps(_mm_set1_ps(1.e-30f), sq), _mm_mul_ps(v, UnkV_RsqrtNR(sq)));
}
inline __m128 scale(__m128 v, float t) { return _mm_mul_ps(v, _mm_set1_ps(t)); }
inline __m128 forward(__m128 q)
{
    return UnkQ_Rotate(q, _mm_setr_ps(0, 0, 1, 0));
}
inline Unk_BoxedValue queryOwner(Process* owner, StringId32 msg)
{
    Unk_BoxedValue ret, args[4]{};
    sub_0a71ca0(&ret, nullptr, 0, msg, owner ? field<Unk_ProcessHandleRec*>(owner, 0x78) : nullptr,
                owner ? field<U32>(owner, 0x8c) : 0, args, args + 1, args + 2, args + 3);
    return ret;
}
inline void* message(PlayerMoveSequencer* seq)
{
    void* block = seq->m_blockHeap.sub_0c648e0();
    int64_t used = seq->m_blockHeap.field_38;
    // The original stores the high-water mark unconditionally (cmovge + store).
    seq->field_10 = int64_t(seq->field_10) > used ? seq->field_10 : used;
    if (!block) {
        sub_0c84610(6);
        sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
        // Q14: explicit null result; the original rematerialises it (xor) on this path.
        return nullptr;
    }
    return block;
}
inline void setBlock(Controller* c, U32 id, U32 value)
{
    auto* seq = sub_049dc80(c->m_pOwner);
    void* data = message(seq);
    if (data) field<U32>(data, 0) = value;
    seq->sub_07f4500(id, data);
}
} // namespace EdgeDetail
void sub_048a970(void* action, Character* player);

extern U8 g_15f5110[];
extern void* vt_14b5808[];
void* sub_04a0f70(Character*);
bool sub_0496240(Character*);
void sub_048abc0(void* action, Character* player);
struct Unk_NdPlayerCollision;
void FullyDettachFromHangingObject(Unk_NdPlayerCollision*);
void sub_0498630(void*, U32);
void sub_04a0d50(Character*, bool);
float sub_0c6f700();

namespace EdgeDetail {
inline float length(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
inline float clamp01(float x) { return __builtin_fminf(1.f, __builtin_fmaxf(0.f, x)); }
inline __m128 normQ(__m128 q) { return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q))); }
inline void dampInput(Controller* c, __m128 target, bool reset)
{
    auto decay = [](float t) { return 1.f / (1.f + t + t*(t*0.48f) + t*(t*(t*0.235f))); };
    auto& value = field<Unk_Vec4>(c, 0x220).m;
    auto& velocity = field<Unk_Vec4>(c, 0x230).m;
    float dt = GetProcessDeltaTime();
    float rate = field<float>(g_15f5110, 0xfc);
    float k = decay(dt * rate);
    auto delta = _mm_sub_ps(value, target);
    auto step = scale(_mm_add_ps(velocity, scale(delta, rate)), dt);
    velocity = scale(_mm_sub_ps(velocity, scale(step, rate)), k);
    value = _mm_add_ps(target, scale(_mm_add_ps(delta, step), k));
    if (!reset) value = _mm_blend_ps(value, _mm_setzero_ps(), 4);
    float goal = reset ? 0.f : _mm_cvtss_f32(value) > 0.f ? -1.f : 1.f;
    dt = GetProcessDeltaTime();
    rate = field<float>(g_15f5110, 0xfc);
    k = decay(dt * rate);
    auto& side = field<float>(c, 0x240);
    auto& speed = field<float>(c, 0x244);
    float d = side - goal;
    float stepSide = dt * (speed + rate * d);
    speed = (speed - rate * stepSide) * k;
    side = goal + k * (d + stepSide);
}
inline void ensureAction7(Controller* c)
{
    if (c->sub_07f4d20(3, 7, false)) return;
    c->CreateAction(7);
    auto* a = static_cast<Unk_MoveAction*>(::operator new(0x300));
    sub_048abc0(a, c->m_pOwner);
    c->sub_07f4cd0(3, a);
}
inline bool motionKind3(Controller* c)
{
    auto* body = c->m_pOwner->sub_07cdf20();
    auto* dynamicBody = body ? sub_0a6c290(body) : nullptr;
    return dynamicBody && sub_08e97a0(reinterpret_cast<Unk_RigidBodyData*>(dynamicBody)) == 3;
}
inline Unk_AnimStateInstance* instance(Character* p)
{
    return sub_09fbd50(sub_09fad80(sub_07dcc00(p)));
}
} // namespace EdgeDetail

#include "unk/msg.h"
extern U8 g_15dee08[], g_15d5d40[];
U32 sub_04b0050(const char*);
void sub_0571870(Character*, bool);
struct Unk_PlayerMoveMode;
struct Unk_NetPlayerTracker;
U32 sub_0472860(void*);
bool sub_0472b80(Unk_PlayerMoveMode*, U32);
void sub_04724c0(Unk_PlayerMoveMode*, U32);
const U8* sub_0472b10(void*);
Unk_NetPlayerTracker* sub_03f4800(void*, Process*);
Locator sub_04af340(I32, bool);
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad*, U32);
namespace EdgeDetail {
inline Character* player(const void* state) { return field<Character*>(state, 8); }
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); }
inline __m128 right(__m128 q) { return UnkQ_Rotate(q, _mm_setr_ps(1, 0, 0, 0)); }
inline __m128 neg(__m128 v) { return _mm_sub_ps(_mm_setzero_ps(), v); }
inline Unk_FeatureFilter probeFilter()
{
    Unk_FeatureFilter filter{};
    if (field<U32>(g_15f5110, 0x110)) sub_06ecf90(&filter, nullptr);
    else filter.m_mask = 0xc0;
    return filter;
}
} // namespace EdgeDetail

#include "unk/player-wall-shimmy.h"
#include "unk/player-ledge-drop.h"
#include "unk/startup.h"

EntitySpawner* sub_07a0730(const Unk_LevelMgr*, StringId32 id);
Locator sub_0795d20(const EntitySpawner*);
struct Unk_ShimmyEdgeList {
    U32 count, capacity;
    Unk_LedgeCandidate* items;
};
struct Unk_ShimmyEdgeResult {
    U64 field_00;
    alignas(16) BoundFrame frame;
    Unk_LedgeCandidate hit;
    Unk_CatmullRomHandle handle;
    Unk_ShimmyEdgeResult() : field_00(0), hit{{NULL,NULL}, {}} { sub_078aff0(&handle); }
};
static_assert(__builtin_offsetof(Unk_ShimmyEdgeResult,hit) == 0x70, "hit offset");
namespace EdgeDetail {
inline Unk_Vec4 projectStick(const Locator& camera, const Unk_Vec4* stick, const Locator* loc)
{
    auto dir = _mm_blend_ps(forward(camera.m_rot.m), _mm_setzero_ps(), 0xa);
    dir = dot(dir, dir) > 1.e-30f ? unit(dir) : _mm_setr_ps(0, 0, 1, 0);
    float x = _mm_cvtss_f32(stick->m);
    float y = _mm_cvtss_f32(UnkV_Splat1(stick->m));
    auto side = _mm_setr_ps(_mm_cvtss_f32(UnkV_Splat2(dir)), 0, -_mm_cvtss_f32(dir), -_mm_cvtss_f32(dir));
    auto movement = _mm_add_ps(scale(dir, -y), scale(side, -x));
    auto axis = neg(forward(loc->m_rot.m));
    auto lateral = right(loc->m_rot.m);
    if (__builtin_fabsf(dot(dir, axis)) < __builtin_fabsf(dot(dir, lateral)) &&
        __builtin_fabsf(x) < __builtin_fabsf(y))
        axis = dot(dir, neg(lateral)) < 0.f ? neg(lateral) : lateral;
    return scale(_mm_setr_ps(0, 1, 0, 0), -dot(movement, axis));
}
}

extern void* vt_14b5a18[];
Unk_MoveAction* sub_05719b0(U32, const Unk_FeatureEdgeRef*, const void*, bool);
namespace EdgeDetail {
inline __m128 vertical(__m128 q) { return UnkQ_Rotate(q, _mm_setr_ps(0, 1, 0, 0)); }
inline Unk_FeatureFilter makeFilter(U64 mask, Process* owner = nullptr)
{
    Unk_FeatureFilter filter{};
    filter.m_mask = mask;
    if (owner) {
        filter.field_10 = field<U64>(owner, 0x78);
        filter.field_18 = field<U32>(owner, 0x8c);
    }
    return filter;
}
inline float cast(const Unk_Vec4& start, const Unk_Vec4& dir, float radius,
                  const Unk_FeatureFilter& filter, Unk_ProbeResult* result = nullptr)
{
    sub_0923d00("", 0, "");
    return _SimpleProbe(&start, &dir, result, &filter, radius, false, 0, 0.f);
}
} // namespace EdgeDetail

extern U8 g_156feb0[];
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
void SetHangingOnObject(Unk_NdPlayerCollision*, RigidBody*);
void sub_084b110(I32, StringId32, bool, float, float);
bool sub_049e590(Process*);
float sub_04a5ad0(bool, bool);
namespace EdgeDetail {
inline Unk_NdPlayerCollision* collision(Character* p) { return &field<Unk_NdPlayerCollision>(p, 0x1e30); }
inline void releaseEdge(Character* p, bool clear)
{
    SetVelocity(collision(p), _mm_mul_ps(field<Unk_Vec4>(p, 0x1e90).m, _mm_setr_ps(0, 1, 0, 1)));
    if (clear) control(p)->sub_07f4e80(0, true);
    slot<void>(p, 0xa60);
}
inline Unk_PlayerJoypad* joy(Character* p) { return &field<Unk_PlayerJoypad>(p, 0x1cb0); }
inline float y(__m128 v) { return _mm_cvtss_f32(UnkV_Splat1(v)); }
} // namespace EdgeDetail
Unk_Vec4 sub_044d070(void*, Character*, const Unk_Vec4*, const Locator*);

namespace EdgeDetail {
inline Unk_Vec4 stickDirection(Unk_PlayerStateBase* state, Character* p)
{
    auto input = sub_07be450(joy(player(state)), 0);
    Unk_Vec4 stick(_mm_setr_ps(input.x, input.y, 0, input.y));
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    return sub_044d070(&field<U8>(state, 0x40), p, &stick, &loc);
}
} // namespace EdgeDetail

namespace EdgeDetail {
inline Unk_Vec4 grabRotation(const Edge& edge)
{
    switch (field<U32>(g_15f5110, 0x110)) {
    case 1: return edge.sub_06ebae0();
    case 2: return edge.GetGrabQuaternionSpiderMode();
    default: return edge.sub_06ec2c0();
    }
}
inline bool sameEdge(const Edge& a, const Edge& b)
{
    return a.m_pSrcEdge == b.m_pSrcEdge && a.m_handle.ToBody() == b.m_handle.ToBody();
}
inline Edge adjacent(const Edge& edge, bool next)
{
    auto* body = edge.m_handle.ToBody();
    auto* src = edge.m_pSrcEdge;
    U16 index = next ? src->field_3a : src->field_38;
    Edge neighbor(body, index == 0xffff ? nullptr : src + (int(index) - src->field_3e));
    if (neighbor.sub_06ecd90(_mm_setr_ps(0, 1, 0, 0), _mm_set1_ps(0.707f))) return neighbor;
    return Edge(nullptr, nullptr);
}
} // namespace EdgeDetail

#include "unk/region.h"
bool sub_04b0540(Character*,int);
void sub_04a62c0(Character*);
I32 sub_0649970();
void sub_04b0b80(Character*);
Locator* sub_07be280(Locator*, Unk_PlayerJoypad*);

extern void* vt_14b87a0[];
extern void* vt_14b8810[];
extern void* vt_14b88f0[];
extern void* vt_14b8928[];
extern BoundFrame g_15e1870[2];
namespace EdgeDetail {
struct TrackSample {
    Locator loc;
    float weight;
    bool valid;
};
struct TrackVisitor {
    void** table;
    float weight;
    void* cache;
    bool option;
    U32 idA, idB;
};
inline void initAction(void* self, void** table)
{
    auto* a = static_cast<Unk_MoveAction*>(self);
    field<void**>(a, 0) = table + 2;
    field<void*>(a, 8) = field<void*>(a, 0x10) = a;
    a->m_state = 0;
    a->m_id = -1;
    a->m_flags = 0;
    a->m_pOwner = nullptr;
}
inline Unk_ArmIkChain* arm(void* p, int i) { return &field<Unk_ArmIkChain>(p, i * 0x50); }
inline Unk_LegIkChain* leg(void* p, int i) { return &field<Unk_LegIkChain>(p, i * 0x48); }
inline void* part(void* p, int off) { return static_cast<U8*>(p) + off; }
} // namespace EdgeDetail

Unk_FeatureEdgeRef sub_044cfd0(Character* p);
#include <math.h>
extern U8 g_15e1930;
namespace EdgeDetail {
inline void approach(float& current, float goal, float rate)
{
    float step = __builtin_fmaxf(GetProcessDeltaTime() * rate, 0.f);
    float d = goal - current;
    current += d < 0.f ? __builtin_fmaxf(d, -step) : __builtin_fminf(d, step);
}
inline bool edgeSupportsIk(Character* p)
{
    auto* c = control(p);
    auto edge = sub_044cfd0(p);
    auto& held = field<Edge>(c, 0x128);
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    if (field<U32>(g_15f5110, 0x110) && held.sub_06ecf50()) up = held.GetTopNormal();
    return edge.sub_06ecd90(up, _mm_set1_ps(0.707f)) || sub_0496240(p);
}
struct HandData {
    Locator joint;
    Locator goal;
    Edge edge;
    float blend;
    bool active;
    HandData() : edge(nullptr, nullptr) {}
};
static_assert(sizeof(HandData) == 0x60, "hand stride");
} // namespace EdgeDetail

namespace EdgeDetail {
inline __m128 lerp(__m128 a, __m128 b, float t) { return _mm_add_ps(a, scale(_mm_sub_ps(b,a),t)); }
inline void initHits(Unk_SimpleProbe* probes)
{
    for (int i = 0; i != 3; ++i) probes[i].m_result.m_t = -1.f;
}
inline const Unk_Vec4* joint(Unk_JointChain* chain, int off = 0x40)
{
    return sub_0a17480(chain, field<int8_t>(chain, off));
}
} // namespace EdgeDetail

#include "unk/ndlib-util.h"
float sub_0bf7870(Unk_SpringTracker*, float, float, float);
namespace EdgeDetail {
inline __m128 ikCross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)), _mm_mul_ps(b,_mm_permute_ps(a,9))),9);
}
inline void smoothIk(float& value, float& velocity, float goal, float dt, float rate)
{
    float t = dt * rate;
    float decay = 1.f / (1.f + t + t*(t*0.48f) + t*(t*(t*0.235f)));
    float delta = value - goal;
    float move = dt * (velocity + delta * rate);
    velocity = decay * (velocity - rate * move);
    value = goal + decay * (delta + move);
}
} // namespace EdgeDetail

#include "unk/job.h"
#include "unk/nd-interactable.h"
#include "unk/state-script.h"
struct Unk_NearbySearchRequest;
class ItemPickup;
class OpenableObject;
Character* GetPlayer(I32 index);
ItemPickup* sub_02c0810(Process*);
OpenableObject* sub_02bd300(Process*);
bool sub_04a5810(Character*);
bool sub_04e7530(void*, Unk_NearbySearchRequest*, bool);
namespace EdgeDetail {
struct NearbyCandidate {
    Unk_ProcessHandleRec* rec;
    U32 id;
    Unk_Vec4 point;
    U32 job;
    int priority;
    bool visible;
    U8 flags[2];
    Process* resolve() const { return Unk_ProcessFromHandle(rec,id); }
};
static_assert(sizeof(NearbyCandidate) == 0x30, "candidate stride");
struct NearbySearch {
    int count;
    NearbyCandidate candidates[32];
    alignas(16) U8 jobs[64 * 0xd0];
    float scale;
    Locator loc;
    bool special;
    bool flag;
    const void* filter;
    U32 filterCount;
    Unk_ProcessHandleRec* selected;
    U32 selectedId;
    U32 pad;
    U32 field_3a68;
    U32 screen;
    Unk_JobHandle* pending;
};
static_assert(sizeof(NearbySearch) == 0x3a80, "screen stride");
inline NdInteractControl* interaction(Process* obj) { return slot<NdInteractControl*>(obj,0x1e8); }
} // namespace EdgeDetail
extern EdgeDetail::NearbySearch g_15eb1b0[];
extern U32 g_15eb1a0;
extern Unk_JobNameRecord g_15eec30;
void sub_04e6090(EdgeDetail::NearbySearch* search, const Locator* loc, bool special, bool, const void* filter, U32 count, float scale);
void sub_04e4b00(EdgeDetail::NearbyCandidate* candidate, U32 screen, void* jobs, float scale);

extern U8 g_181a770[], g_160fe48[];
extern Unk_TypeRecord g_1569448;
extern float g_152026c;
Locator sub_074a020(I32);
void* sub_06aeb40(void*, const Unk_Vec4*, const Unk_Vec4*, float);
I32 sub_07ad410(Character*, int, Process**);
I32 sub_07d9ab0(const void*, const U32*, int, Process**, int);
void sub_07e64b0(Process*);
namespace EdgeDetail {
inline bool inView(const Locator& loc, __m128 point)
{
    auto dir = forward(loc.m_rot.m);
    auto delta = _mm_sub_ps(_mm_add_ps(point,scale(dir,0.7f)),loc.m_pos.m);
    delta = _mm_blend_ps(delta,_mm_setzero_ps(),2);
    float ahead = dot(delta,dir);
    return ahead > 0 && __builtin_fabsf(dot(delta,right(loc.m_rot.m))) < ahead;
}
inline bool isKind(Process* p, const Unk_TypeRecord& type)
{
    auto* rec = field<Unk_TypeRecord*>(p,0x38);
    return (rec->m_parents[type.m_index >> 6] >> (type.m_index & 63)) & 1;
}
} // namespace EdgeDetail
bool sub_04497c0(U32 id);
bool sub_04497f0(U32 id);
Unk_Vec4 sub_0449850(const Unk_Vec4* pos, const Unk_Vec4* direction, int screen);
Unk_Vec4 sub_0449980(const Unk_Vec4* pos, const Unk_Vec4* direction, const Unk_RenderCamera* cam);
void sub_0449aa0(const Unk_FeatureEdgeRef* edge);
void sub_0449b40(const Unk_FeatureEdgeRef* edge);
bool sub_0449be0(Character* p, const Locator* loc, float size);
Unk_FeatureEdgeRef sub_0449f40(Unk_FeatureEdgeRef* edge, Locator* loc, bool clamp, bool allowSteep, bool turnCorner);
Unk_Vec4 sub_044ae70(const Unk_FeatureEdgeRef* edge, const Unk_Vec4* pos, const Unk_Vec4* direction, Character* p, bool turnCorner);
Unk_ProcessStateObj* sub_044c6a0(const Unk_StateRecord* record, void*);
bool sub_044c780(Process* p);
bool sub_044c790(Process* p);
bool sub_044c7a0(const Unk_FeatureEdgeRef* edge);
bool sub_044c7c0(const Unk_FeatureEdgeRef* edge);
MoveActionController* sub_044c820();
bool sub_044c850(const Unk_FeatureEdgeRef* edge, const Unk_Vec4* pos, float height);
bool sub_044c930(const Unk_FeatureEdgeRef* edge);
Unk_Vec4 sub_044c950(Character* p, const Unk_Vec4* stick, const Locator* loc);
Unk_Vec4 sub_044cc40(Character*, const Unk_Vec4* stick, const Locator* loc, const Locator* camera);
bool sub_044cee0(const Unk_FeatureEdgeRef* edge);
BoundFrame* sub_044cfb0(Process* p);
BoundFrame* sub_044cfc0(Process* p);
void sub_044d000(Character* p, const Unk_FeatureEdgeRef& edge, const Locator& loc);
void sub_044d050(Character* p, const BoundFrame& frame);
Unk_Vec4 sub_044d070(void* cache, Character* p, const Unk_Vec4* stick, const Locator* loc);
void sub_044d3f0(void* self);
void sub_044d400(void* self);
void sub_044d410(Unk_ProcessStateObj* state);
void sub_044d440(Unk_ProcessStateObj* state);
void sub_044d950(void* self);
void sub_044dab0(Unk_PlayerStateBase* state);
void sub_044f6c0(void* self);
Unk_Vec4 sub_044fa50(void* self);
void sub_044fa70(void* self);
bool sub_044fb40(const void*);
void sub_044fb50(void* self);
void sub_044fcc0(void* self);
bool sub_044fe90(Unk_PlayerStateBase* state, Character* p);
bool sub_0450470(Unk_PlayerStateBase* state);
bool sub_0450a00(Unk_PlayerStateBase* state);
bool sub_0450e60(void* self, float* distance, float size);
bool sub_04510a0(void* self);
void sub_0451180(void* self, void* data, bool, bool* flagA, bool* flagB, bool* flagC, bool* flagD, Unk_Vec4* vec, U32* id);
bool sub_04512e0(void* self);
void sub_0451360(void* self, const Unk_Vec4* target, bool hasTarget, bool reset, bool special);
bool sub_04516c0(void* self, Unk_ShimmyEdgeList* list);
void sub_0451990(void* self);
void sub_0451c40(Unk_CastJob* job, const Locator* loc, bool async, float size);
float sub_0451f50(Unk_CastJob* job);
bool sub_04520b0(void*, const Unk_FeatureEdgeRef* edge, Character* p);
float sub_0452290(void* self, const Unk_Vec4* target);
void sub_0452520(MoveActionController* c);
void sub_0452ad0(MoveActionController* c);
void sub_0452b60(MoveActionController* c);
void sub_0452bf0(MoveActionController* c, Character* owner, PlayerMoveSequencer* sequencer);
void sub_0452c50(MoveActionController* c, intptr_t delta, uintptr_t lo, uintptr_t hi);
void sub_0452ca0(MoveActionController* c);
void sub_0452cf0(MoveActionController* c, const Unk_FeatureEdgeRef* edge, const Locator* loc, bool alt);
bool sub_0453240(const void*);
bool sub_0453250(MoveActionController* c);
bool sub_04532d0(const void*);
bool sub_04532e0(MoveActionController* c);
bool sub_0453300(MoveActionController* c);
void sub_0453330(MoveActionController* c);
bool sub_0453420(MoveActionController* c);
void sub_04534d0(MoveActionController* c);
bool sub_04535d0(MoveActionController* c);
bool sub_0453600(MoveActionController* c, const Unk_FeatureEdgeRef* edge);
void sub_0453630(MoveActionController* c, const Unk_FeatureEdgeRef* edge);
void sub_0453660(MoveActionController* c);
Locator sub_0453670(MoveActionController*, const Unk_FeatureEdgeRef* edge, Locator* loc);
void sub_0453870(MoveActionController* c, const Unk_Vec4* pos);
void sub_04539e0(MoveActionController* c, float x, float y);
void sub_0453bc0(MoveActionController* c);
void sub_0453d20(MoveActionController* c);
void sub_0453d40(MoveActionController* c);
void sub_0453d60(MoveActionController* c);
void sub_0453d70(MoveActionController* c);
void sub_0453d80(MoveActionController* c);
U32 sub_0453e70(MoveActionController* c);
void sub_0453e80(MoveActionController* c);
void sub_0453ea0(MoveActionController* c);
bool sub_0453eb0(MoveActionController* c, const void* climb, bool flag);
bool sub_04541a0(MoveActionController* c);
bool sub_04541f0(MoveActionController* c);
void sub_0454240(MoveActionController* c);
bool sub_0454290(MoveActionController* c);
void sub_04542d0(MoveActionController* c, const void* params);
void sub_0454310(MoveActionController* c);
void sub_0454440(MoveActionController* c);
void sub_04544c0(MoveActionController* c);
void sub_04547f0(MoveActionController* c);
void sub_0454870(MoveActionController* c);
void sub_0454920(MoveActionController* c, const Unk_FeatureEdgeRef* edge, BoundFrame* frame);
void sub_0454a40(MoveActionController* c);
void sub_0454ac0(MoveActionController* c);
void sub_0454b50(MoveActionController* c);
void sub_0454b80(MoveActionController* c);
void sub_0454cf0(MoveActionController* c);
void sub_0454d00(MoveActionController* c);
bool sub_0454f00(MoveActionController* c);
void sub_0454f10(MoveActionController* c, const Unk_FeatureEdgeRef* edge, const Locator* loc);
void sub_0454fd0(MoveActionController* c, const BoundFrame& frame);
void* sub_0454fe0(MoveActionController* c);
void* sub_0454ff0(MoveActionController* c);
void* sub_0455000(MoveActionController* c);
void* sub_0455010(MoveActionController* c);
U32 sub_0455020(MoveActionController* c);
void sub_0455030(MoveActionController* c, U32 value);
void* sub_0455040(MoveActionController* c, U32 index);
bool sub_0455060(MoveActionController* c);
void sub_04551e0(MoveActionController* c, U32 id, bool flag, const BoundFrame& frame);
void* sub_04552c0(MoveActionController* c);
void sub_04552d0(MoveActionController* c);
void sub_04552f0(MoveActionController* c);
BoundFrame* sub_04553a0(MoveActionController* c);
BoundFrame* sub_04553b0(MoveActionController* c);
Unk_FeatureEdgeRef sub_04553c0(MoveActionController* c);
void sub_04553e0(MoveActionController* c);
void sub_0455400(MoveActionController* c);
void sub_0455440(void* self, Character* p);
void sub_04555c0(MoveActionController* c);
void sub_04556c0();
float sub_048a550(const Unk_AnimStateLayer* layer);
void sub_048a590(void*);
float sub_048a5a0(void* p, const Unk_AnimStateLayer* layer, bool option, U32 idA, U32 idB, Locator* out, float weight);
EdgeDetail::TrackSample sub_048a640(EdgeDetail::TrackVisitor* visitor, const Unk_AnimStateLayer* layer, const EdgeDetail::TrackSample* initial);
void sub_048a950(void*);
void sub_048a960(void* self);
void sub_048aa30(Unk_MoveAction* action, intptr_t delta, uintptr_t lo, uintptr_t hi);
void sub_048aa90(void*);
void sub_048aaa0(void*);
void sub_048aab0(void* self);
void sub_048ad00(Unk_MoveAction* action, intptr_t delta, uintptr_t lo, uintptr_t hi);
void sub_048ada0(void* self, Character* p);
void sub_048af60(void* self, Character* p);
void sub_048b230(void* self, Character* p);
void sub_048b730(void* self, Character* p, EdgeDetail::HandData* hands);
void sub_048bd00(void* self, Character* p);
void sub_048d110(void* self, Character* p, EdgeDetail::HandData* hands);
void sub_048dba0(void*, Character* p);
bool sub_048dc10(void*, Character* p);
void sub_048dc40(void* self, const Locator* loc, const Unk_Vec4* axis, const Unk_Vec4* feet, bool immediate, float size);
void sub_048df40(void* self, Character* p, Unk_SimpleProbe* probes, bool update);
void sub_048e500(void* self, Character* p, const Unk_ArmIkRequest* requests);
void sub_048ed10(Unk_MoveAction* action, const void* params);
void sub_048ed70(void* self, Character* p);
void sub_048ef70(void* self, Character* p);
void sub_048f1f0(void* self);
void sub_048f220(void* self);
void sub_048f260(void*);
void sub_048f270(void*);
void sub_048f280(void*);
void sub_048f290(void* self);
void sub_048f2c0(void* self);
void sub_048f300(void* self);
void sub_048f360(void* self);
void sub_048f3d0(void* self);
float sub_048f3e0(const void*);
bool sub_048f3f0(const void* self, Unk_AnimStateInstance* state, float* out);
float sub_048f4f0(const void*, const float& a, const float& b, float, float t, float);
void sub_048f510(void* self);
EdgeDetail::TrackSample* sub_048f520(EdgeDetail::TrackSample* out);
bool sub_048f550(EdgeDetail::TrackVisitor* visitor, Unk_AnimStateInstance* state, EdgeDetail::TrackSample* out);
EdgeDetail::TrackSample sub_048f9c0(void*, const EdgeDetail::TrackSample& a, const EdgeDetail::TrackSample& b, float, float t, float);
void sub_048fb00();
void sub_04e3c10(void*);
void sub_04e3c20(EdgeDetail::NearbyCandidate* candidate, Process* obj, int priority, void* jobs, U32 index);
void sub_04e3cc0(EdgeDetail::NearbyCandidate* candidate, Process* obj, int priority);
bool sub_04e3d00(const EdgeDetail::NearbyCandidate* candidate, const Locator* loc, I32 screen, float range);
void sub_04e42f0(const EdgeDetail::NearbyCandidate* candidate, U32 screen, Unk_CastProbe90* probes, Unk_CastProbe90* direct, float size);
U16 sub_04e4a90(const void* traces, U32 count);
Unk_FeatureFilter sub_04e51c0(const EdgeDetail::NearbyCandidate* candidate);
void sub_04e5390(EdgeDetail::NearbyCandidate* candidate, U32 screen, void* jobs, float scale);
float sub_04e57c0(const EdgeDetail::NearbyCandidate* candidate, const Locator*, U32 screen, bool ignoreVisibility);
bool sub_04e59b0(const void* search);
bool sub_04e59c0(const EdgeDetail::NearbyCandidate* candidate, Character* p);
void sub_04e6040(EdgeDetail::NearbySearch* search);
void sub_04e68d0(void*);
int sub_04e68e0(EdgeDetail::NearbySearch* search, const Locator* loc, bool ignoreVisibility);
void sub_04e69c0(EdgeDetail::NearbySearch* search);
bool sub_04e6d50(Process* obj, U32 screen);
void sub_04e7090(EdgeDetail::NearbySearch* search);
void sub_04e8860(uint64_t arg);
void sub_04e8870(EdgeDetail::NearbySearch* search);
void sub_04e8930(EdgeDetail::NearbySearch* search);
void sub_04e8960(EdgeDetail::NearbySearch* search);
void sub_04e8a50(I32 screen);
void sub_04e8b30(I32 screen);
void sub_04e8b80(Unk_NearbySearchRequest* request);
Process* sub_04e8c10(I32 screen);
void sub_04e8cb0(I32 screen);
void sub_04e8d30(EdgeDetail::NearbySearch* search);
void sub_04e9340(EdgeDetail::NearbySearch* search);
void sub_04e9660();
