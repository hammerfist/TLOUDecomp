// t1ps4/src/game/player/jumps/player-climb-jumps-new.cpp
// TU 568, 167 functions, 0x588d90..0x590709. Reconstruction by player1.
// Path from the CheckProbeResults assertion at 0x589b53.
//
// [I] The four height variants and the swim variant have three address points:
// primary at +0, Unk_PlayerJump at +8 and a probe callback interface at +0x28.
// The two automatic jumps use Unk_PlayerJump as primary. Explicit vptr stores
// preserve the changes during construction, destruction and secondary thunks.
// Identical inline virtuals have separate markers where retained separately.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-anim.h"
#include "unk/player-climb-jumps.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"

void* operator new(size_t);
void* operator new[](size_t);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define CLIMB_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-climb-jumps-new.cpp"
#define PROBE_FILE ".\\game/player/jumps/player-jump-probes.h"
#define AT(T,p,off) (*(T*)((uint8_t*)(p) + (off)))
#define VF(R,p,off,...) ((R(*)(void*, ##__VA_ARGS__))AT(void**,p,0)[(off)/8])

namespace {
using Byte = uint8_t;
using Entry = Unk_JumpProbeEntry;

// [V] Capacity and count at +0xc/+8, cast job at +0x10, query stamp at +0xe4.
struct ProbeList {
    Entry* entries;
    uint32_t count, capacity;
    alignas(16) Byte cast[0xd0];
    uint32_t numProbes, stamp;
    Unk_CastJob* job() { return (Unk_CastJob*)cast; }
};
static_assert(offsetof(ProbeList, stamp) == 0xe4, "probe job extent");

inline void copyEntry(Entry* dst, const Entry& src)
{
    new (&dst->m_edge) Unk_FeatureEdgeRef(src.m_edge.m_handle.ToBody(), src.m_edge.m_pSrcEdge);
    dst->m_20 = src.m_20;
    dst->m_frame = src.m_frame;
    dst->m_94 = src.m_94;
    dst->m_score = src.m_score;
}

inline void setTables(Byte* p, const uintptr_t* table)
{
    AT(const uintptr_t*, p, 0)    = table + 2;
    AT(const uintptr_t*, p, 8)    = table + 0xc8 / 8;
    AT(const uintptr_t*, p, 0x28) = table + 0x230 / 8;
}

inline void destroyClimb(Byte* p)
{
    setTables(p, vt_14c07e0);
    sub_0927c10((Unk_CastJob*)(p + 0x40));
}

inline void initList(Byte* p)
{
    memset(p + 0x30, 0, 0x10);
    sub_0936f00((Unk_CastJob*)(p + 0x40));
    AT(uint32_t, p, 0x110) = 0;
    new (p + 0x120) BoundFrame;
}

inline void initClimb(Byte* p, const uintptr_t* table, int kind, int mode, const char* name)
{
    AT(const char*, p, 0x18) = name;
    p[0x20] = 1;
    AT(int, p, 0x10) = kind;
    AT(int, p, 0x14) = mode;
    setTables(p, vt_14c07e0);
    initList(p);
    AT(void*, p, 0x190) = NULL;
    AT(int, p, 0x198) = 0;
    AT(void*, p, 0x1a8) = NULL;
    AT(int, p, 0x1b0) = 0;
    new (p + 0x1a0) Unk_FeatureEdgeRef(NULL, NULL);
    setTables(p, table);
}

inline void destroyAuto(Byte* p)
{
    AT(const uintptr_t*, p, 0) = vt_14c13c8 + 2;
    AT(const uintptr_t*, p, 0x20) = vt_14c13c8 + 0x190 / 8;
    sub_0927c10((Unk_CastJob*)(p + 0x40));
}

inline void destroyFall(Byte* p)
{
    AT(const uintptr_t*, p, 0) = vt_14c1588 + 2;
    sub_0927c10((Unk_CastJob*)(p + 0x140));
    AT(const uintptr_t*, p, 0x20) = vt_14c43b0 + 2;
    sub_0927c10((Unk_CastJob*)(p + 0x40));
}

inline void startProbes(Byte* p, const Unk_Vec4& pos, void** edges)
{
    Byte* probes = p + 0x30;   // Q14: probe pointers taken before the position store, as in the image
    Byte* iface = p + 0x28;
    AT(Unk_Vec4, p, 0x180) = pos;
    uint32_t count = AT(uint32_t, *edges, 0);
    sub_058aa30(probes, iface, count > 32 ? 32 : count);   // Q14: clamp written as in the image (cmovbe)
}

inline void runClimb(Byte* p, Unk_JumpController* ctrl)
{
    int arg = AT(int, p, 0x1d4);   // Q14: argument read before the vtable, as in the image
    VF(void, p, 0x70, Unk_JumpController*, int)(p, ctrl, arg);
}

inline void swimFlag(Unk_JumpController* ctrl, bool set)
{
    uint16_t& flags = AT(uint16_t, AT(void*, ctrl, 0x118), 0x1400);
    if (set) flags |= 0x80;
    else flags &= ~0x80;
}

inline void sample(Character* c, uint32_t id, Locator* out)
{
    auto* anim = sub_0588d90(c, id);
    if (anim)
        sub_09dc5f0(c->vf_2c0(NULL), anim, 0xeb87513f, out, false, false, 0, 0.0f);
}
} // namespace

Byte *g_15f7880, *g_15f7888, *g_15f7890, *g_15f7898, *g_15f78a0, *g_15f78a8, *g_15f78b0;

#include "unk/player-ladder-jumps.h"  // shared move-action and probe callbacks

namespace {
inline float yOf(const Unk_Vec4& v) { return _mm_cvtss_f32(UnkV_Splat1(v.m)); }
inline float saturate(float t) { return t > 0.0f ? (t < 1.0f ? t : 1.0f) : 0.0f; }

inline void refreshMode(Character* c)
{
    auto* mode = (Unk_PlayerMoveMode*)((Byte*)c + 0x2528);
    sub_0473160(mode, true, false);
    sub_0472bc0(mode, true);
    sub_04724c0(mode, sub_0472860(mode));
}

inline void commonAction(Byte* p, void* move, void* finish, void* update)
{
    AT(uint32_t, p, 0x18) = 0;
    AT(int, p, 0x1c) = -1;
    AT(uint32_t, p, 0x20) = 0;
    AT(void*, p, 0x28) = NULL;
    AT(void*, p, 8) = p;
    AT(void*, p, 0x10) = p;
    AT(const uintptr_t*, p, 0) = vt_14b9260 + 2;
    AT(void*, p, 0x30) = move;
    AT(void*, p, 0x38) = finish;
    AT(void*, p, 0x40) = update;
    sub_049a280(p);
}

inline void* finishState(uint32_t id)
{
    void* finish = ::operator new(0x18);
    sub_0497a30(finish, id);
    return finish;
}

inline void* noMove()
{
    auto* move = (Byte*)::operator new(0x10);
    AT(const uintptr_t*, move, 0) = vt_14b9008 + 2;
    move[8] = 0;
    return move;
}

inline void destroyChains(Byte* p)
{
    auto& first = AT(Unk_JointChainBase, p, 0x30);   // Q14: address of the +0x30 chain taken first, as in the image
    AT(const uintptr_t*, p, 0) = vt_14b87a0 + 2;
    AT(Unk_JointChainBase, p, 0x80).Unk_JointChainBase::~Unk_JointChainBase();
    first.Unk_JointChainBase::~Unk_JointChainBase();
}

} // namespace

// File-local overlay, [V] result validity at +0x20.
struct Unk_ClimbAnimLocator {
    Locator loc;
    bool valid;
};

void sub_0589040(Byte*, const BoundFrame*, uint32_t, Character*, bool, bool, float);
bool sub_058b4a0(Byte*, Unk_Vec4, Character*, float);
void sub_058c270(Byte*, Character*);
void sub_058c580(Byte*, Character*);

namespace {
inline __m128 mul(__m128 v, float scale) { return _mm_mul_ps(v, _mm_set1_ps(scale)); }
inline __m128 up() { return _mm_setr_ps(0, 1, 0, 0); }
inline __m128 addY(__m128 v, float y) { return _mm_add_ps(v, _mm_setr_ps(0, y, 0, y)); }
inline __m128 xz(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 0xa); }
inline __m128 neg(__m128 v) { return _mm_sub_ps(_mm_setzero_ps(), v); }
inline __m128 unitOr(__m128 v, __m128 fallback) { return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback); }
inline __m128 sideOf(__m128 v)
{
    __m128 w = _mm_blend_ps(v, neg(UnkV_Splat0(v)), 8);
    return _mm_unpackhi_ps(w, UnkV_Splat1(v));
}
inline __m128 axisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = neg(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0, 0, 1, 0));
}
inline __m128 axisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = neg(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 c = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), up());
}

inline void probe(Unk_CastJob* job, int* i, const Unk_Vec4& a, const Unk_Vec4& b, float radius)
{
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x1000da;
    sub_0937240(job, *i, &a, &b);
    sub_09375a0(job, *i, &filter);
    sub_09372b0(job, *i, radius);
    ++*i;
}

inline void probePair(Unk_CastJob* job, int* i, __m128 origin, __m128 dir, float radius)
{
    __m128 end = _mm_add_ps(origin, mul(dir, 1.4f - radius));
    __m128 offset = mul(sideOf(dir), 0.5f - radius);
    probe(job, i, _mm_add_ps(origin, offset), _mm_add_ps(end, offset), radius);
    probe(job, i, _mm_sub_ps(origin, offset), _mm_sub_ps(end, offset), radius);
}
inline void autoProbes(Byte* p, const Locator& loc, Unk_CastJob* job, int* i, float scale)
{
    __m128 z = axisZ(loc.m_rot.m);
    float r = 0.3f * scale;
    __m128 from = addY(_mm_sub_ps(loc.m_pos.m, mul(z, r)), scale * 0.7f);
    probe(job, i, from, _mm_add_ps(from, mul(z, scale * 1.3f)), r);
    probe(job, i, _mm_add_ps(AT(Unk_Vec4, p, 0x180).m, up()), from, r);
}
} // namespace

namespace {
inline uint32_t startState(Unk_AnimStateLayer* layer, uint32_t id, const BoundFrame& frame,
                           float phase, float fade, int mode)
{
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = fade;
    params.m_c8 = 1;
    params.m_mode = mode;
    params.m_apRef = frame;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    return sub_09cd0d0(layer, id, &params);
}

inline void startHighClimb(Byte* p, Unk_JumpController* ctrl, uint32_t id)
{
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(0);
    auto* a = (Byte*)::operator new(0xc0);
    uint32_t first = VF(uint32_t, p, 0x88)(p);
    void* move = ::operator new(8);
    AT(const uintptr_t*, move, 0) = vt_14b93d0 + 2;
    commonAction(a, move, finishState(id), NULL);
    AT(const uintptr_t*, a, 0) = vt_14c1018 + 2;
    AT(uint32_t, a, 0x48) = id;
    new (a + 0x50) BoundFrame(AT(BoundFrame, p, 0x120));
    a[0xb0] = first == id;
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)a);
}

inline void finishHighClimb(Byte* p, Unk_JumpController* ctrl)
{
    ctrl->CreateAction(0);
    auto* a = (Byte*)::operator new(0xd0);
    int refresh = AT(int, p, 0x1d0);
    Byte flag = p[0x1d8];
    commonAction(a, noMove(), NULL, NULL);
    AT(const uintptr_t*, a, 0) = vt_14c1088 + 2;
    new (a + 0x50) BoundFrame(AT(BoundFrame, p, 0x120));
    sub_04f9e10((Unk_PlayerAnimRequest*)(a + 0xb0));
    AT(uint32_t, a, 0xc0) = g_1156a40;
    a[0xc4] = refresh != 0;
    a[0xbc] = flag;
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)a);
}
} // namespace

#include <float.h>

namespace {
inline __m128 axisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = neg(_mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 b = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(1, 0, 0, 0));
}
inline __m128 cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)),
                                     _mm_mul_ps(b, _mm_permute_ps(a, 9))), 9);
}
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); }
inline float lenXZ(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
}
inline float overshoot(Character* c, uint32_t id, const Unk_Vec4& pos, BoundFrame& frame)
{
    auto* a = sub_0588d90(c, id);
    Locator loc;
    if (!a || !sub_09dc5f0(c->vf_2c0(NULL), a, 0xeb87513f, &loc, false, false, 0, 0.0f))
        return FLT_MAX;
    float length = lenXZ(loc.m_pos.m);
    return lenXZ(_mm_sub_ps(frame.GetLocatorWs().m_pos.m, pos.m)) - length;
}

inline int jointIndex(Byte* chain)
{
    return sub_0a171b0((Unk_JointChainBase*)chain, AT(int8_t, chain, 0x40));
}
inline Locator jointLoc(Unk_AnimDataSub28* cache, Byte* chain)
{
    return *(const Locator*)sub_09f6a80(cache, jointIndex(chain));
}
inline void setTarget(Byte* dst, __m128 pos, float y)
{
    auto& t = AT(Unk_Vec3, dst, 0);
    t.x = _mm_cvtss_f32(pos);
    t.z = _mm_cvtss_f32(UnkV_Splat2(pos));
    t.y = y;
}
inline void correctJoint(Unk_AnimDataSub28* cache, Byte* chain, const Locator& oldLoc)
{
    int index = jointIndex(chain);
    __m128 now = jointLoc(cache, chain).m_rot.m;
    sub_09f7e00(cache, index, UnkQ_Mul(oldLoc.m_rot.m, UnkQ_Conj(now)));
}
} // namespace

void sub_058b050(Byte*, Character*);
void sub_058d3c0(Byte*, Character*);
Unk_ClimbAnimLocator* sub_058b0e0(Unk_ClimbAnimLocator*, void*, Unk_AnimStateLayer*, const Unk_ClimbAnimLocator*);

#include "unk/joint-modifiers.h"  // sub_0a74fc0

// [I] File-local view of the 0x30-byte edge candidates at 0x58dd42.
struct Unk_ClimbEdge {
    Unk_FeatureEdgeRef edge;
    Unk_Vec4 point;
    Unk_ClimbEdge() : edge(NULL, NULL) {}
};
struct Unk_ClimbEdges {
    uint32_t count;
    Unk_ClimbEdge* items;
};
static_assert(sizeof(Unk_ClimbEdge) == 0x30, "edge candidate stride");

void sub_058dbf0(Byte*, Unk_JumpController*, Unk_ClimbEdges*, Unk_Vec4*, float);
float sub_058deb0(Byte*, Unk_JumpController*, const Unk_Vec4&, const Unk_Vec4&,
                   const Unk_ClimbEdge*, Locator*, float, float, float);
void sub_058f740(Byte*, Unk_JumpController*, Unk_Vec4, Unk_ClimbEdges*, float);
void sub_058fa00(Unk_CastJob*, Character*, Unk_Vec4);
bool sub_058fd80(Byte*, Character*);
bool sub_0590150(Unk_CastJob*);

namespace {
inline void prepareCandidate(Entry& dst, Unk_ClimbEdges* edges, uint32_t i, const Locator& loc, float score)
{
    auto& src = edges->items[i];
    new (&dst.m_edge) Unk_FeatureEdgeRef(src.edge.m_handle.ToBody(), src.edge.m_pSrcEdge);
    dst.m_20 = src.point;
    dst.m_score = score;
    // The byte at +0x94 is left untouched until the probe result callback.
    RigidBody* body = edges->items[i].edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    dst.m_frame.sub_0a7c150(Unk_Binding(body));
    dst.m_frame.SetLocatorWs(loc);
}

inline float distance3(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
// Q14: swapped-pair add order variants for the callers whose image adds the halves the other way round.
inline float dotP(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3P(a, b)); }
inline float distance3P(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v, v))); }
inline __m128 unitOrP(__m128 v, __m128 fallback) { return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), fallback); }
inline Unk_Vec4 facingRot(const Unk_Vec4& dir) { return sub_0c6e230(dir, up(), true); }
inline __m128 crossP(__m128 a, __m128 b)
{
    __m128 right = _mm_mul_ps(_mm_permute_ps(a, 9), b);
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), right), 9);
}
inline __m128 worldPos(Character* owner) { return AT(BoundFrame, owner, 0xd0).GetLocatorWs().m_pos.m; }
inline __m128 worldRot(Character* owner) { return AT(BoundFrame, owner, 0xd0).GetLocatorWs().m_rot.m; }
inline __m128 velocity(Character* owner) { return AT(Unk_Vec4, owner, 0x1e90).m; }

inline float yaw(__m128 v)
{
    float angle = fmodf(atan2f(_mm_cvtss_f32(v), _mm_cvtss_f32(UnkV_Splat2(v))) * 57.29578f, 360.0f);
    if (angle < -180.0f)
        angle += 360.0f;
    else if (angle > 180.0f)
        angle -= 360.0f;
    return angle;
}

inline void setFacing(Character* owner, BoundFrame& frame)
{
    AT(float, owner, 0x1e14) = yaw(axisZ(frame.GetLocatorWs().m_rot.m));
    AT(bool, owner, 0x1e18) = true;
}

inline uint32_t dropState(float angle)
{
    if (angle > 45.0f && angle < 135.0f)
        return 0x2a991c47;
    if (angle < -45.0f && angle > -135.0f)
        return 0x5a06673d;
    return __builtin_fabsf(angle) > 135.0f ? 0xbfd89620 : 0xfafcb789;
}

inline bool longDrop(Byte* p, float scale)
{
    return AT(float, p, 0x28) > scale * AT(float, g_15f5110, 0x144) && !p[0x2c];
}
} // namespace

// @func 0x00588d90
Unk_9f99e0_Entry* sub_0588d90(Character* c, uint32_t animId)
{
    return (Unk_9f99e0_Entry*)sub_0588dc0(c, animId, NULL, NULL).m_10;
}

// @func 0x00588dc0
Unk_AnimTrack sub_0588dc0(Character* c, uint32_t animId, Unk_AnimTrack* track, void** cache)
{
    auto* rec = cache ? (const Unk_AnimTreeKeyRecord*)*cache : NULL;
    if (!rec || rec->m_key != animId) {
        auto* tree = (const Unk_AnimTreeKeySource*)sub_09fa7c0(sub_07dcc00(c));
        rec = sub_09b4c20(tree, animId);
        if (cache)
            *cache = (void*)rec;
    }
    Unk_AnimTrack local;
    if (!track)
        track = &local;
    if (rec)
        track->Set(AT(uint32_t, rec, 0x20));
    return sub_09f9790(sub_07dcc00(c), *track);
}

// @func 0x00588ea0
void* sub_0588ea0(void* out, uint32_t id, void*, Character* c)
{
    // sample() written out: the output address is formed after the virtual call, as in the image.
    auto* anim = sub_0588d90(c, id);
    if (anim)
        sub_09dc5f0(c->vf_2c0(NULL), anim, 0xeb87513f, (Locator*)((Byte*)out + 0x10), false, false, 0, 0.0f);
    AT(uint32_t, out, 0) = 0;
    return out;
}

// @func 0x00588f20
float sub_0588f20(uint32_t id, void*, Character* c)
{
    Locator loc;
    sample(c, id, &loc);
    return 0.0f;
}

// @func 0x00588f90
Unk_MoveAction* sub_0588f90(const BoundFrame* frame, uint32_t id, Character* c, bool flag, float blend)
{
    auto* p = (Byte*)::operator new(0x60);
    sub_0589040(p, frame, id, c, false, flag, blend);
    return (Unk_MoveAction*)p;
}

// @func 0x00588ff0
void* sub_0588ff0() { return g_15f7880; }

// @func 0x00589000
void* sub_0589000() { return g_15f7888; }

// @func 0x00589010
void* sub_0589010() { return g_15f7890; }

// @func 0x00589020
void* sub_0589020() { return g_15f7898; }

// @func 0x00589030
void* sub_0589030() { return g_15f78b0; }

// @func 0x00589040
void sub_0589040(Byte* p, const BoundFrame* frame, uint32_t id, Character* c, bool refresh, bool flag, float blend)
{
    auto* update = (Byte*)::operator new(0x140);
    Locator loc;
    sample(c, id, &loc);
    AT(const uintptr_t*, update, 0) = vt_14b5b38 + 2;
    sub_06fa6c0(update + 0x10, id, 1, *frame, 0.2f, 0.2f, blend, 0.0f, 2, 1);
    void* move = noMove();
    commonAction(p, move, finishState(id), update);
    AT(const uintptr_t*, p, 0) = vt_14c0510 + 2;
    sub_04f9e10((Unk_PlayerAnimRequest*)(p + 0x48));
    p[0x58] = 0;
    p[0x59] = refresh;
    p[0x54] = flag;
}

// @func 0x005891e0
void sub_05891e0(void*) {}

// @func 0x005891f0
void sub_05891f0(void* p) { sub_0c81050(p); }

// @func 0x00589200
void sub_0589200(Byte* p, Character* c)
{
    sub_049a220(p, c);
    sub_04f9e90((Unk_PlayerAnimRequest*)(p + 0x48), c, NULL);
}

// @func 0x00589230
void sub_0589230(Byte* p, Character* c)
{
    sub_049a3e0(p, c);
    auto* req = (Unk_PlayerAnimRequest*)(p + 0x48);
    sub_04f9e90(req, c, NULL);
    sub_04f9f10(req, c, NULL);
    if (p[0x59] && p[0x58])
        refreshMode(c);
    p[0x58] = 1;
}

// @func 0x005892c0
Unk_PlayerJump* sub_05892c0()
{
    auto* p = (Byte*)::operator new(0x1e0);
    initClimb(p, vt_14c0580, 15, 0, "T1ClimbJump1M");
    g_15f7880 = p;
    return (Unk_PlayerJump*)(p + 8);
}

// @func 0x005893d0
void* sub_05893d0(Byte* p) { return p + 0x30; }

// @func 0x005893e0
void sub_05893e0(Byte* p) { destroyClimb(p); }

// @func 0x00589420
void sub_0589420(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x00589470
float sub_0589470(void*) { return 0.0f; }

// @func 0x00589480
void sub_0589480(Byte* p, Entry* edge, const Locator& loc, Unk_CastJob* job, int* index, float scale)
{
    __m128 z = axisZ(loc.m_rot.m);
    __m128 y = axisY(loc.m_rot.m);
    auto step = [&](float offset, float back, float drop) {
        __m128 from = addY(AT(Unk_Vec4, p, 0x180).m, offset * scale);
        __m128 to = _mm_sub_ps(loc.m_pos.m, mul(z, back * scale));
        to = _mm_add_ps(mul(mul(y, drop), scale), to);
        float lift = VF(float, p, 0x18)(p);
        probe(job, index, from, _mm_add_ps(mul(y, lift * scale), to), 0.2f * scale);
    };
    step(0.75f, 0.4f, -0.1f);
    step(0.5f, 0.55f, -0.4f);

    __m128 origin = addY(loc.m_pos.m, 0.7f);
    __m128 delta = xz(_mm_sub_ps(loc.m_pos.m, AT(Unk_Vec4, p, 0x180).m));
    probePair(job, index, origin, unitOr(delta, z), scale * 0.3f);
    probePair(job, index, origin, neg(edge->m_edge.GetWallNormal(up()).m), scale * 0.3f);
    Unk_Vec4 normal = edge->m_edge.GetWallNormal(up());
    Unk_Vec4 pos = loc.m_pos;
    sub_05614f0(job, index, &pos, &normal, NULL, scale, 0.8f, 0.6f);
    pos = loc.m_pos;
    sub_0563040(job, index, &pos, &normal, scale);
}

// @func 0x00589b10
uint32_t sub_0589b10(void*) { return 10; }

// @func 0x00589b20
bool sub_0589b20(void*, Unk_CastJob*, int)
{
    RECON_ASSERT_FAIL("false", CLIMB_FILE, "CheckProbeResults", "", 0x288);
    return false;
}

// @func 0x00589b60
bool sub_0589b60(Byte* p, Entry* edge, Unk_CastJob* job, int index, float scale)
{
    if (sub_0937810(job, index, 0) || sub_0937810(job, index + 1, 0) ||
        !sub_0561960(job, index + 6, NULL))
        return false;
    edge->m_94 = sub_05631c0(job, index + 9) != 1;
    p[0x1d8] = 1;
    for (int i = 2; i < 6; ++i) {
        if (sub_0937810(job, index + i, 0)) {
            p[0x1d8] = 0;
            Unk_Vec4 hit = sub_0937e10(job, index + i, 0);
            __m128 d = _mm_sub_ps(hit.m, edge->m_frame.GetLocatorWs().m_pos.m);
            __m128 sq = _mm_mul_ps(d, d);
            __m128 len = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
            if (_mm_cvtss_f32(len) < 0.8f)
                return false;
        }
    }
    return true;
}

// @func 0x00589ed0
bool sub_0589ed0(void*) { return false; }

// @func 0x00589ee0
void sub_0589ee0(Byte* p, Unk_JumpController*, const Unk_Vec4& pos, Unk_Vec4*, void** edges, float)
{
    startProbes(p, pos, edges);
}

// @func 0x00589f10
void sub_0589f10(Byte* p, float angle) { sub_058aaf0(p + 0x30, p + 0x28, angle); }

// @func 0x00589f20
void sub_0589f20(void*) {}

// @func 0x00589f30
void sub_0589f30(Byte* p, Unk_JumpController* ctrl) { runClimb(p, ctrl); }

// @func 0x00589f40
float sub_0589f40(void*) { return 0.3f; }

// @func 0x00589f50
void sub_0589f50(Byte* p, Unk_JumpController* ctrl, uint32_t id)
{
    auto& frame = AT(BoundFrame, p, 0x120);
    float height = yOf(frame.GetLocatorWs().m_pos) - yOf(AT(Unk_Vec4, p, 0x180));
    ctrl->CreateAction(0);
    float blend = height < 1.0f ? 0.4f : -1.0f;
    auto* action = (Byte*)::operator new(0x60);
    sub_0589040(action, &frame, id, ctrl->m_pOwner, AT(int, p, 0x1d0) != 0, AT(bool, p, 0x1d8), 0.4f);
    AT(const uintptr_t*, action, 0) = vt_14c0a40 + 2;
    AT(float, action, 0x5c) = blend;
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);

    ctrl->CreateAction(0);
    auto* adjust = (Byte*)::operator new(0x1f0);
    height -= 1.0f;
    sub_048a970(adjust, ctrl->m_pOwner);
    AT(const uintptr_t*, adjust, 0) = vt_14c0ab0 + 2;
    adjust[0x170] = 1;
    new (adjust + 0x180) BoundFrame(frame);
    AT(float, adjust, 0x1e0) = height;
    AT(uint32_t, adjust, 0x1e4) = id;
    AT(float, adjust, 0xe8) = 0.0f;
    adjust[0x20] |= 2;
    ctrl->sub_07f4cd0(3, (Unk_MoveAction*)adjust);
}

// @func 0x0058a0e0
bool sub_058a0e0(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    // Q14: dead read of the direction; it keeps the copy that the callers pass in rcx.
    const Unk_Vec4 unusedDir = *dir;
    (void)unusedDir;
    if (stick == 0.0f)
        return false;
    ctrl->m_pOwner->vf_1a0();
    AT(Unk_Vec4, p, 0x180) = pos;
    RigidBodyHandle h;
    sub_0a6dec0(&h, ctrl->m_pOwner->sub_07cdf20());
    AT(uint32_t, p, 0x198) = h.m_id;
    AT(RigidBody*, p, 0x190) = h.m_pBody;
    float t = ctrl->m_pOwner->vf_1a0();
    if (!sub_058b4a0(p, pos, ctrl->m_pOwner, t))
        return false;
    if (!AT(uint8_t, g_156a488, 0x352d) && !(AT(Unk_FeatureEdgeRef, p, 0x1a0).GetFlags() & 2))
        return false;
    AT(uint32_t, p, 0x1d4) = 0;
    uint64_t selection = VF(uint64_t, p, 0x80, Unk_JumpController*, Unk_Vec4)(p, ctrl, pos);
    if (!(selection & 0xff00000000ull))
        return false;
    AT(uint32_t, p, 0x1d4) = (uint32_t)selection;
    return true;
}

// @func 0x0058a200
uint64_t sub_058a200(Byte* p, Unk_JumpController* ctrl, Unk_Vec4 pos)
{
    auto& target = AT(BoundFrame, p, 0x120);
    uint32_t a = VF(uint32_t, p, 0x90)(p);
    float first = overshoot(ctrl->m_pOwner, a, pos, target);
    uint32_t b = VF(uint32_t, p, 0x90)(p);
    void* mode = AT(void*, ctrl->m_pOwner, 0x1190);
    if (VF(bool, mode, 0xc8)(mode))
        b = VF(uint32_t, p, 0x88)(p);
    float second = overshoot(ctrl->m_pOwner, b, pos, target);
    const uint64_t valid = 1ull << 32;
    if (first < 0.3f && second < 0.3f)
        return valid | (__builtin_fabsf(first) > __builtin_fabsf(second) ? b : a);
    if (second < 0.3f)
        return valid | b;
    return (first < 0.3f ? valid : 0) | a;
}

// @func 0x0058a5a0
uint32_t sub_058a5a0(void*) { return 0x52aea86c; }

// @func 0x0058a5b0
uint32_t sub_058a5b0(void*) { return 0x52b7e88d; }

// @func 0x0058a5c0
float sub_058a5c0(void*, void* c)
{
    void* state = AT(void*, c, 0x1190);
    return VF(bool, state, 0xc8)(state) ? 45.0f : 0.0f;
}

// @func 0x0058a5f0
float sub_058a5f0(void*) { return 0.25f; }

// @func 0x0058a600
void sub_058a600(Byte* p) { destroyClimb(p - 8); }

// @func 0x0058a640
void sub_058a640(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x0058a690
void sub_058a690(void*) {}

// @func 0x0058a6a0
bool sub_058a6a0(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_058a0e0(p - 8, ctrl, pos, dir, edges, stick);
}

// @func 0x0058a6b0
void sub_058a6b0(Byte* p, Unk_JumpController* ctrl) { runClimb(p - 8, ctrl); }

// @func 0x0058a6d0
bool sub_058a6d0(void*) { return false; }

// @func 0x0058a6e0
bool sub_058a6e0(void*) { return false; }

// @func 0x0058a6f0
int sub_058a6f0(void*) { return 0; }

// @func 0x0058a700
void sub_058a700(void*) {}

// @func 0x0058a710
float sub_058a710(void*) { return 0.25f; }

// @func 0x0058a720
void sub_058a720(Byte* p, Unk_JumpController*, const Unk_Vec4& pos, Unk_Vec4*, void** edges, float)
{
    startProbes(p - 8, pos, edges);
}

// @func 0x0058a750
void sub_058a750(Byte* p, float angle) { sub_058aaf0(p + 0x28, p + 0x20, angle); }

// @func 0x0058a760
void sub_058a760(void* p, Entry* edge, Unk_CastJob* job, int* index, float angle)
{
    auto build = VF(void, p, 0x18, Entry*, const Locator&, Unk_CastJob*, int*, float);
    build(p, edge, edge->m_frame.GetLocatorWs(), job, index, angle);
}

// @func 0x0058a7c0
bool sub_058a7c0(Byte* p, Entry* edge, Unk_CastJob* job, int index, float scale)
{
    return sub_0589b60(p - 0x28, edge, job, index, scale);
}

// @func 0x0058a7d0
// `i` is not passed on: the slot load is folded into the tail jump, which clang 3.8 does only when
// the tail call forwards no argument besides the object.
int sub_058a7d0(void* p, int) { return VF(int, p, 0x28)(p); }

// @func 0x0058a7e0
void sub_058a7e0(Byte* p, Entry* edge, const Locator& loc, Unk_CastJob* job, int* index, float scale)
{
    sub_0589480(p - 0x28, edge, loc, job, index, scale);
}

// @func 0x0058a7f0
bool sub_058a7f0(void*, Unk_CastJob*, int)
{
    RECON_ASSERT_FAIL("false", CLIMB_FILE, "CheckProbeResults", "", 0x288);
    return false;
}

// @func 0x0058a830
uint32_t sub_058a830(void*) { return 10; }

// @func 0x0058a840
void sub_058a840(Byte* p) { destroyClimb(p); }

// @func 0x0058a880
void sub_058a880(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x0058a8d0
void sub_058a8d0(Byte* p, Unk_JumpController* ctrl, uint32_t id)
{
    auto& frame = AT(BoundFrame, p, 0x120);
    float height = yOf(frame.GetLocatorWs().m_pos) - yOf(AT(Unk_Vec4, p, 0x180));
    ctrl->CreateAction(0);
    auto* action = (Byte*)::operator new(0x60);
    Character* c = ctrl->m_pOwner;
    float blend = VF(float, p, 0x68, float)(p, height);
    sub_0589040(action, &frame, id, c, AT(int, p, 0x1d0) != 0, AT(bool, p, 0x1d8), blend);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
}

// @func 0x0058a990
void sub_058a990(Byte* p) { destroyClimb(p - 8); }

// @func 0x0058a9d0
void sub_058a9d0(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x0058aa20
bool sub_058aa20(void* p, Entry*, Unk_CastJob* job, int i, float angle)
{
    return VF(bool, p, 0x20, Unk_CastJob*, int, float)(p, job, i, angle);
}

// @func 0x0058aa30
void sub_058aa30(void* probes, void* iface, uint32_t capacity)
{
    // Q14: dead read of the probe interface; it keeps the argument that every caller passes in rsi.
    const void* vtbl = *(void* const*)iface;
    (void)vtbl;
    auto* list = (ProbeList*)probes;
    if (capacity) {
        Unk_AllocContext ctx = {12};
        PushAllocator(&ctx, "", 0, "");
        list->entries = new Entry[capacity];
        PopAllocator();
    } else {
        list->entries = NULL;
    }
    list->count = 0;
    list->capacity = capacity;
    list->stamp = sub_08e41f0();
}

// @func 0x0058aaf0
void sub_058aaf0(void* probes, void* iface, float angle)
{
    auto* list = (ProbeList*)probes;
    auto* job = list->job();
    if (sub_0937210(job))
        sub_0937230(job);
    if (!list->count)
        return;
    uint32_t perEdge = VF(uint32_t, iface, 0x10, int)(iface, 0);
    sub_0936fc0(job, list->count * perEdge, 1, 0x1000, 7, NULL, 0);
    int index = 0;
    for (uint64_t i = 0; i < list->count; ++i) {
        int initial = index;
        VF(void, iface, 0, Entry*, Unk_CastJob*, int*, float)(iface, &list->entries[i], job, &index, angle);
        RECON_ASSERT((uint32_t)(index - initial) == perEdge,
                     "currentProbeIndex - initialIndex == probesPerEdge", PROBE_FILE, "Kick", 0x5f);
    }
    list->numProbes = index;
    sub_09370e0(job, "", 0, "", index);
}

// @func 0x0058ac40
void sub_058ac40(void*) {}

// @func 0x0058ac50
void sub_058ac50(void* p) { sub_0c81050(p); }

// @func 0x0058ac60
void sub_058ac60(Byte* p, Character* c)
{
    auto* update = AT(Byte*, p, 0x40);
    AT(float, update, 0x130) = AT(float, p, 0x5c);
    update[0x105] = 2;
    sub_0589200(p, c);
}

// @func 0x0058aca0
void sub_058aca0(Byte* p) { destroyChains(p); }

// @func 0x0058acd0
void sub_058acd0(Byte* p)
{
    destroyChains(p);
    sub_0c81050(p);
}

// @func 0x0058ad10
void sub_058ad10(Byte* p, Character* c)
{
    if (p[0x170] || sub_0a7f180(c, 0x5ec9a3e7)) {
        sub_058b050(p, c);
        auto* cache = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(c));
        Locator l = jointLoc(cache, p + 0x30);
        Locator r = jointLoc(cache, p + 0x80);
        struct { const uintptr_t* table; uint32_t id; } visitor = {vt_14c0b20 + 2, AT(uint32_t, p, 0x1e4)};
        Unk_ClimbAnimLocator out, init;
        init.valid = false;
        sub_058b0e0(&out, &visitor, sub_09fad80(sub_07dcc00(c)), &init);
        if (out.valid)
            AT(float, p, 0x1e0) = yOf(AT(BoundFrame, p, 0x180).GetLocatorWs().m_pos) - yOf(out.loc.m_pos);
        float dy = AT(float, p, 0x1e0) * AT(float, p, 0xe8);
        setTarget(p + 0xd0, l.m_pos.m, yOf(l.m_pos) + dy);
        setTarget(p + 0xdc, r.m_pos.m, yOf(r.m_pos) + dy);
        sub_048aab0(p);
        correctJoint(cache, p + 0x30, l);
        correctJoint(cache, p + 0x80, r);
    } else {
        AT(int, p, 0x18) = 3;
    }
    p[0x170] = 0;
}

// @func 0x0058b050
void sub_058b050(Byte* p, Character* c)
{
    auto* layer = sub_09fad80(sub_07dcc00(c));
    uint32_t id = sub_09cd890(layer);
    AT(float, p, 0xe8) = 0.0f;
    if (id == 0x52aea86c || id == 0x52b7e88d) {
        float t = saturate(sub_09fbd30(layer)->sub_09e2e50() * 4.0f);
        AT(float, p, 0xe8) = saturate(t + (1.0f - t) * 0.0f);
    }
}

// @func 0x0058b0e0
Unk_ClimbAnimLocator* sub_058b0e0(Unk_ClimbAnimLocator* out, void* visitor, Unk_AnimStateLayer* layer, const Unk_ClimbAnimLocator* init)
{
    using Result = Unk_ClimbAnimLocator;
    auto blend = [&](const Result& a, const Result& b, float t, float s, float u) {
        Result r;
        using Fn = Result* (*)(Result*, void*, const Result&, const Result&, float, float, float);
        ((Fn)AT(void**, visitor, 0)[4])(&r, visitor, a, b, t, s, u);
        return r;
    };
    Result total = *init;
    if (layer) {
        uint32_t n = layer->m_numTracks;
        for (uint32_t k = 0; k < n; ++k) {
            auto* track = layer->m_ppTracks[n - 1 - k];
            if (!track)
                continue;
            Result local = total;
            int last = track->m_numInstances - 1;
            for (int j = last; j >= 0; --j) {
                auto* inst = track->sub_09b7380(j);
                if (!inst)
                    continue;
                Result sample;
                sample.valid = false;
                if (VF(bool, visitor, 0x18, const Unk_AnimStateInstance*, Result*)(visitor, inst, &sample)) {
                    float a = j == last ? 1.0f : inst->m_148;
                    float b = j == last ? 1.0f : inst->m_154;
                    local = blend(local, sample, b < a ? b : a, a, b);
                }
            }
            float t = k ? track->sub_09b7760() : 1.0f;
            float s = k ? track->sub_09b7790() : 1.0f;
            float u = k ? track->sub_09b77c0() : 1.0f;
            total = blend(total, local, t, s, u);
        }
    }
    *out = total;
    return out;
}

// @func 0x0058b360
void sub_058b360(void*) {}

// @func 0x0058b370
void sub_058b370(void* p) { sub_0c81050(p); }

// @func 0x0058b380
Byte* sub_058b380(Byte* p)
{
    p[0x20] = 0;
    return p;
}

// @func 0x0058b390
bool sub_058b390(Byte* p, const Unk_AnimStateInstance* state, Unk_ClimbAnimLocator* out)
{
    if (state->sub_09e2b40() == AT(uint32_t, p, 8)) {
        out->loc = const_cast<BoundFrame&>(state->sub_09e2d40()).GetLocatorWs();
        out->valid = true;
    }
    return true;
}

// @func 0x0058b3f0
Unk_ClimbAnimLocator* sub_058b3f0(Unk_ClimbAnimLocator* out, void*, const Unk_ClimbAnimLocator* a, const Unk_ClimbAnimLocator* b, float t)
{
    if (a->valid && b->valid) {
        __m128 weight = _mm_set1_ps(t);
        __m128 delta = _mm_sub_ps(b->loc.m_pos.m, a->loc.m_pos.m);
        __m128 pos = _mm_add_ps(a->loc.m_pos.m, _mm_mul_ps(delta, weight));
        Unk_Vec4 rot = sub_0cd19b0(a->loc.m_rot, b->loc.m_rot, weight);
        out->loc = Locator(pos, rot.m);
        out->valid = true;
    } else if (b->valid) {
        out->loc = b->loc;
        out->valid = b->valid;
    } else {
        out->valid = false;
    }
    return out;
}

// @func 0x0058b4a0
bool sub_058b4a0(Byte* p, Unk_Vec4 pos, Character* c, float scale)
{
    Entry best;
    if (!sub_058b910(p + 0x30, p + 0x28, &best, NULL, NULL, scale))
        return false;
    auto* edge = new (p + 0x1a0) Unk_FeatureEdgeRef(best.m_edge.m_handle.ToBody(), best.m_edge.m_pSrcEdge);
    AT(Unk_Vec4, p, 0x1c0) = best.m_20;
    auto& frame = AT(BoundFrame, p, 0x120);
    frame = best.m_frame;
    frame.SetLocatorWs(sub_0495670(frame.GetLocatorWs(), edge));
    __m128 z = axisZ(frame.GetLocatorWs().m_rot.m);
    __m128 x = axisX(frame.GetLocatorWs().m_rot.m);
    __m128 dir = unitOr(xz(_mm_sub_ps(frame.GetLocatorWs().m_pos.m, pos.m)), z);
    float angle = atan2f(dot(dir, x), dot(z, dir));
    float limit = VF(float, p, 0x98, Character*)(p, c) * 0.0174532924f;
    angle = angle > -limit ? angle : -limit;
    angle = limit < angle ? limit : angle;
    __m128 q = frame.GetLocatorWs().m_rot.m;
    float sine = sinf(angle * 0.5f);
    float cosine = cosf(angle * 0.5f);
    __m128 rot = _mm_blend_ps(mul(up(), sine), _mm_set1_ps(cosine), 8);
    rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    frame.sub_0a7c0a0(UnkQ_Mul(q, rot));
    AT(int, p, 0x1d0) = best.m_94 ^ 1;
    return true;
}

// @func 0x0058b910
bool sub_058b910(void* probes, void* iface, void* best, void* previous, bool* hasPrevious, float angle)
{
    if (hasPrevious)
        *hasPrevious = false;
    auto* list = (ProbeList*)probes;
    auto* job = list->job();
    if (!sub_0937210(job) || sub_08e41f0() > list->stamp + 1)
        return false;
    sub_0927f80(job);
    uint32_t perEdge = VF(uint32_t, iface, 0x10, int)(iface, 0);
    float low = 100000.0f, prev = low;
    Entry *winner = NULL, *last = NULL;
    for (uint32_t i = 0, index = 0; i < list->count; ++i, index += perEdge) {
        if (!VF(bool, iface, 8, Entry*, Unk_CastJob*, int, float)(iface, &list->entries[i], job, index, angle))
            continue;
        Entry* e = &list->entries[i];
        if (e->m_score < low) {
            // The previous record holder, not necessarily the second lowest score.
            prev = low;
            last = winner;
            low = e->m_score;
            winner = e;
        }
    }
    if (prev < 100000.0f) {
        if (previous)
            copyEntry((Entry*)previous, *last);
        if (hasPrevious)
            *hasPrevious = true;
    }
    if (!(low < 100000.0f))
        return false;
    if (best)
        copyEntry((Entry*)best, *winner);
    return true;
}

// @func 0x0058bb50
Unk_PlayerJump* sub_058bb50()
{
    auto* p = (Byte*)::operator new(0x1e0);
    initClimb(p, vt_14c0b58, 15, 0, "T1ClimbJump15M");
    g_15f7888 = p;
    return (Unk_PlayerJump*)(p + 8);
}

// @func 0x0058bc60
void sub_058bc60(Byte* p) { destroyClimb(p); }

// @func 0x0058bca0
void sub_058bca0(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x0058bcf0
float sub_058bcf0(void*) { return 0.3f; }

// @func 0x0058bd00
uint32_t sub_058bd00(void*) { return 0xd8a4b390; }

// @func 0x0058bd10
uint32_t sub_058bd10(void*) { return 0xf69d98ef; }

// @func 0x0058bd20
void sub_058bd20(Byte* p) { destroyClimb(p - 8); }

// @func 0x0058bd60
void sub_058bd60(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x0058bdb0
Unk_PlayerJump* sub_058bdb0()
{
    auto* p = (Byte*)::operator new(0x1e0);
    initClimb(p, vt_14c0db8, 13, 0, "T1ClimbJump2M");
    g_15f7890 = p;
    return (Unk_PlayerJump*)(p + 8);
}

// @func 0x0058bec0
void sub_058bec0(Byte* p) { destroyClimb(p); }

// @func 0x0058bf00
void sub_058bf00(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x0058bf50
void sub_058bf50(Byte* p, Unk_JumpController* ctrl, uint32_t id)
{
    startHighClimb(p, ctrl, id);
    finishHighClimb(p, ctrl);
}

// @func 0x0058c160
uint32_t sub_058c160(void*) { return 0x2045f7bf; }

// @func 0x0058c170
uint32_t sub_058c170(void*) { return 0x205cb75e; }

// @func 0x0058c180
void sub_058c180(Byte* p) { destroyClimb(p - 8); }

// @func 0x0058c1c0
void sub_058c1c0(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x0058c210
void sub_058c210(void*) {}

// @func 0x0058c220
void sub_058c220(void* p) { sub_0c81050(p); }

// @func 0x0058c230
void sub_058c230(Byte* p, Character* c)
{
    if (p[0xb0])
        sub_058c270(p, c);
    else
        sub_058c580(p, c);
    sub_049a220(p, c);
}

// @func 0x0058c270
void sub_058c270(Byte* p, Character* c)
{
    auto& target = AT(BoundFrame, p, 0x50);
    auto& origin = AT(BoundFrame, c, 0xd0);
    __m128 pos = target.GetLocatorWs().m_pos.m;
    __m128 delta = xz(_mm_sub_ps(pos, origin.GetLocatorWs().m_pos.m));
    __m128 dir = unitOr(delta, axisZ(origin.GetLocatorWs().m_rot.m));
    Unk_Vec4 start = origin.GetLocatorWs().m_pos;
    Locator from(start.m, sub_0c6e0b0(dir).m), out;
    auto* anim = sub_0588d90(c, AT(uint32_t, p, 0x48));
    sub_09dce40(c->vf_2c0(NULL), anim, &from, &out, false, 0.0f);
    BoundFrame frame(target);
    frame.SetLocatorWs(out);
    auto* layer = sub_09fad80(sub_07dcc00(c));
    startState(layer, AT(uint32_t, p, 0x48), frame, 0.0f, 0.2f, 0);
}

// @func 0x0058c580
void sub_058c580(Byte* p, Character* c)
{
    auto& target = AT(BoundFrame, p, 0x50);
    Locator loc;
    // The original reads the sampled position even on a failed lookup.
    sample(c, AT(uint32_t, p, 0x48), &loc);
    __m128 pos = target.GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(pos, AT(BoundFrame, c, 0xd0).GetLocatorWs().m_pos.m);
    BoundFrame frame(target);
    __m128 current = frame.GetLocatorWs().m_pos.m;
    float dy = yOf(loc.m_pos) - yOf(delta);
    frame.sub_0a7c000(addY(current, dy));
    auto* layer = sub_09fad80(sub_07dcc00(c));
    startState(layer, AT(uint32_t, p, 0x48), frame, 0.0f, 0.2f, 0);
}

// @func 0x0058c7a0
void sub_058c7a0(void*) {}

// @func 0x0058c7b0
void sub_058c7b0(void* p) { sub_0c81050(p); }

// @func 0x0058c7c0
void sub_058c7c0(Byte* p, Character* c)
{
    sub_049a220(p, c);
    auto* layer = sub_09fad80(sub_07dcc00(c));
    uint32_t key = AT(uint32_t, sub_09fbd50(layer), 0x108);
    float duration = sub_09dc500(sub_09f99e0(sub_07dcc00(c), key));
    duration /= AT(float, sub_09fa7a0(sub_07dcc00(c)), 0x84);
    float remaining = (1.0f - sub_09fbd50(layer)->sub_09e2e50()) * duration;
    BoundFrame frame(AT(BoundFrame, p, 0x50));
    uint32_t id = sub_09cd890(layer);
    float phase = sub_09fbd50(layer)->sub_09e2e50();
    AT(uint32_t, p, 0xc0) = startState(layer, id, frame, phase, remaining > 0.0f ? remaining : 0.0f, 2);
    sub_04f9e90((Unk_PlayerAnimRequest*)(p + 0xb0), c, NULL);
}

// @func 0x0058c9d0
void sub_058c9d0(Byte* p, Character* c)
{
    sub_049a3e0(p, c);
    sub_04f9f10((Unk_PlayerAnimRequest*)(p + 0xb0), c, NULL);
    if (p[0xc4] && sub_09cdde0(sub_09fad80(sub_07dcc00(c)), AT(uint32_t, p, 0xc0)) == 0x10)
        refreshMode(c);
}

// @func 0x0058ca60
Unk_PlayerJump* sub_058ca60()
{
    auto* p = (Byte*)::operator new(0x1e0);
    initClimb(p, vt_14c10f8, 12, 0, "T1ClimbJump3M");
    g_15f7898 = p;
    return (Unk_PlayerJump*)(p + 8);
}

// @func 0x0058cb70
void sub_058cb70(Byte* p) { destroyClimb(p); }

// @func 0x0058cbb0
void sub_058cbb0(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x0058cc00
void sub_058cc00(Byte* p, Unk_JumpController* ctrl, uint32_t id)
{
    startHighClimb(p, ctrl, id);
    auto& frame = AT(BoundFrame, p, 0x120);
    frame.sub_0a7c0a0(AT(Unk_FeatureEdgeRef, p, 0x1a0).sub_06ec2c0());
    finishHighClimb(p, ctrl);
    ctrl->CreateAction(0);
    auto* a = (Byte*)::operator new(0x210);
    sub_048a970(a, ctrl->m_pOwner);
    AT(const uintptr_t*, a, 0) = vt_14c1358 + 2;
    a[0x170] = 1;
    memcpy(a + 0x180, p + 0x1a0, 0x18);
    AT(Unk_Vec4, a, 0x1a0) = AT(Unk_Vec4, p, 0x1c0);
    new (a + 0x1b0) BoundFrame(frame);
    AT(float, a, 0xe8) = 1.0f;
    a[0x20] |= 2;
    ctrl->sub_07f4cd0(3, (Unk_MoveAction*)a);
}

// @func 0x0058ced0
uint32_t sub_058ced0(void*) { return 0xa3364106; }

// @func 0x0058cee0
uint32_t sub_058cee0(void*) { return 0xd00a10ca; }

// @func 0x0058cef0
void sub_058cef0(Byte* p) { destroyClimb(p - 8); }

// @func 0x0058cf30
void sub_058cf30(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x0058cf80
void sub_058cf80(Byte* p) { destroyChains(p); }

// @func 0x0058cfb0
void sub_058cfb0(Byte* p)
{
    destroyChains(p);
    sub_0c81050(p);
}

// @func 0x0058cff0
void sub_058cff0(Byte* p, Character* c)
{
    if (p[0x170] || sub_0a7f180(c, 0x5ec9a3e7)) {
        sub_058d3c0(p, c);
        auto* cache = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(c));
        Unk_Vec4 l = jointLoc(cache, p + 0x30).m_pos;
        Unk_Vec4 r = jointLoc(cache, p + 0x80).m_pos;
        Locator loc = AT(BoundFrame, p, 0x1b0).GetLocatorWs();
        auto& edge = AT(Unk_FeatureEdgeRef, p, 0x180);
        __m128 tangent = edge.sub_06eb310().m;
        __m128 normal = neg(edge.GetWallNormal(up()).m);
        Unk_Vec4 rot = sub_0c6e230(axisZ(loc.m_rot.m), cross(tangent, normal), true);
        auto height = [&](const Unk_Vec4& v) {
            __m128 local = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(v.m, loc.m_pos.m));
            return yOf(loc.m_pos) + yOf(UnkQ_Rotate(rot.m, local));
        };
        setTarget(p + 0xd0, l.m, height(l));
        setTarget(p + 0xdc, r.m, height(r));
        sub_048aab0(p);
        jointLoc(cache, p + 0x30);
        jointLoc(cache, p + 0x80);
    } else {
        AT(int, p, 0x18) = 3;
    }
    p[0x170] = 0;
}

// @func 0x0058d3c0
void sub_058d3c0(Byte* p, Character* c)
{
    auto* layer = sub_09fad80(sub_07dcc00(c));
    uint32_t id = sub_09cd890(layer);
    AT(float, p, 0xe8) = 0.0f;
    if (id == 0xe76e8920) {
        float t = saturate((sub_09fbd30(layer)->sub_09e2e50() - 0.25f) * 4.0f);
        AT(float, p, 0xe8) = saturate(t * 0.0f + (1.0f - t));
    } else if (id == 0xa601d1a6) {
        AT(float, p, 0xe8) = 1.0f;
    } else if (id == 0x9f0bcbe4) {
        AT(float, p, 0xe8) = sub_09fbd30(layer)->sub_09e2e50();
    }
}

// @func 0x0058d480
Unk_PlayerJump* sub_058d480()
{
    auto* p = (Byte*)::operator new(0x190);
    AT(const char*, p, 0x10) = "T1AutoClimbJump";
    p[0x18] = 1;
    AT(int, p, 8) = 0;
    AT(int, p, 0xc) = 0;
    AT(const uintptr_t*, p, 0) = vt_14c13c8 + 2;
    AT(const uintptr_t*, p, 0x20) = vt_14c13c8 + 0x190 / 8;
    initList(p);
    g_15f78a0 = p;
    return (Unk_PlayerJump*)p;
}

// @func 0x0058d510
void sub_058d510(Byte* p) { destroyAuto(p); }

// @func 0x0058d540
void sub_058d540(Byte* p)
{
    destroyAuto(p);
    sub_0c81050(p);
}

// @func 0x0058d580
void sub_058d580(void*) {}

// @func 0x0058d590
bool sub_058d590(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    if (stick == 0.0f)
        return false;
    float t = ctrl->m_pOwner->vf_1a0();
    Entry best;
    if (!sub_058b910(p + 0x30, p + 0x20, &best, NULL, NULL, t))
        return false;
    auto& frame = AT(BoundFrame, p, 0x120);
    frame = best.m_frame;
    // The locator and the stick vector share one stack slot: both are read through lambdas.
    __m128 delta = _mm_sub_ps([&] { return frame.GetLocatorWs().m_pos.m; }(), pos.m);
    __m128 input = [&] { return sub_07be3d0((Unk_PlayerJoypad*)((Byte*)ctrl->m_pOwner + 0x1cb0), 0).m; }();
    return !(_mm_cvtss_f32(UnkV_Dot3P(delta, input)) <= 0.0f);   // Q14: swapped-pair add order, as in the image
}

// @func 0x0058d6c0
void sub_058d6c0(Byte* p, Unk_JumpController* ctrl)
{
    ctrl->CreateAction(0);
    auto* action = (Byte*)::operator new(0x60);
    Character* c = ctrl->m_pOwner;
    __m128 v = AT(Unk_Vec4, c, 0x230).m;
    __m128 sq = _mm_mul_ps(v, v);
    float speed = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
    uint32_t id = speed < 0.2f ? 0xab7abb0d : 0x965921db;
    sub_0589040(action, (BoundFrame*)(p + 0x120), id, c, false, true, 0.3f);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
}

// @func 0x0058d7a0
void sub_058d7a0(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float)
{
    AT(Unk_Vec4, p, 0x180) = pos;
    uint32_t count = AT(uint32_t, *edges, 0);
    sub_058aa30(p + 0x30, p + 0x20, count > 10 ? 10 : count);   // Q14: clamp written as in the image (cmovbe)
    float scale = ctrl->m_pOwner->vf_1a0();
    sub_058dbf0(p, ctrl, (Unk_ClimbEdges*)*edges, dir, scale);
}

// @func 0x0058d810
void sub_058d810(Byte* p, float angle) { sub_058aaf0(p + 0x30, p + 0x20, angle); }

// @func 0x0058d820
void sub_058d820(Byte* p, Entry* edge, const Locator& loc, Unk_CastJob* job, int* index, float scale)
{
    autoProbes(p, loc, job, index, scale);
}

// @func 0x0058d9b0
uint32_t sub_058d9b0(void*) { return 2; }

// @func 0x0058d9c0
bool sub_058d9c0(void*, Unk_CastJob* job, int index)
{
    return !sub_0937810(job, index, 0) && !sub_0937810(job, index + 1, 0);
}

// @func 0x0058da00
void sub_058da00(Byte* p, Entry* edge, const Locator& loc, Unk_CastJob* job, int* index, float scale)
{
    autoProbes(p - 0x20, loc, job, index, scale);
}

// @func 0x0058db90
bool sub_058db90(void*, Unk_CastJob* job, int index)
{
    return !sub_0937810(job, index, 0) && !sub_0937810(job, index + 1, 0);
}

// @func 0x0058dbe0
uint32_t sub_058dbe0(void*) { return 2; }

// @func 0x0058dbf0
void sub_058dbf0(Byte* p, Unk_JumpController* ctrl, Unk_ClimbEdges* edges, Unk_Vec4* dir, float scale)
{
    Unk_Vec4 pos = worldPos(ctrl->m_pOwner);
    Locator anim;
    bool sampled = sub_09dc710(sub_07dcc00(ctrl->m_pOwner), 0x0f8e9f9a, 0xeb87513f, &anim, 0, 0, 0, 0.0f);
    float reach = sampled ? lenXZ(anim.m_pos.m) : 0.75f;
    for (uint32_t i = 0; i < edges->count; ++i) {
        Unk_ClimbEdge scratch;
        Locator loc;
        float score = sub_058deb0(p, ctrl, *dir, pos, &edges->items[i], &loc, scale, reach, 0.0f);
        if (score < FLT_MAX) {
            Entry entry;
            prepareCandidate(entry, edges, i, loc, score);
            sub_058e260(p + 0x30, &entry);
        }
    }
}

// @func 0x0058deb0
float sub_058deb0(Byte*, Unk_JumpController*, const Unk_Vec4& dir, const Unk_Vec4& pos, const Unk_ClimbEdge* item, Locator* loc, float scale, float reach, float)
{
    const auto& edge = item->edge;
    if (!(edge.GetFlags() & 2))
        return FLT_MAX;
    __m128 delta = _mm_sub_ps(item->point.m, pos.m);
    float height = yOf(delta);
    if (!(scale * 0.6f >= height && height >= scale * 0.3f))
        return FLT_MAX;
    __m128 flat = _mm_blend_ps(delta, _mm_setzero_ps(), 2);
    if (distance3P(flat) > scale * reach)
        return FLT_MAX;
    Unk_Vec4 normal = edge.GetWallNormal(up());
    if (dotP(dir.m, normal.m) > 0.0f || dotP(normal.m, flat) > 0.0f)
        return FLT_MAX;
    Unk_Vec4 pt;
    Unk_Vec4 plane = crossP(dir.m, up());
    Unk_Vec4 a = edge.GetVert0(), b = edge.GetVert1();
    float t = _mm_cvtss_f32(sub_0924c90(pos, plane, a, b, &pt, NULL).m);
    if (t < 0.0f || t > 1.0f)
        return FLT_MAX;
    float distance = lenXZ(_mm_sub_ps(pos.m, pt.m));
    if (distance > scale * 1.1f)
        return FLT_MAX;
    loc->m_pos = pt;
    loc->m_rot = facingRot(dir);
    float facing = dotP(unitOrP(_mm_sub_ps(pt.m, pos.m), _mm_set_ss(1.0f)), dir.m);
    return facing < 0.0f ? FLT_MAX : distance - 5.0f * facing;
}

// @func 0x0058e260
void sub_058e260(void* probes, const void* entry)
{
    auto* list = (ProbeList*)probes;
    if (list->count < list->capacity) {
        auto& e = *(const Entry*)entry;
        RECON_ASSERT(__builtin_isfinite(e.m_score),
                     "IsFinite(const_cast<TProbeRating&>(climbEdgeInfo).GetRating())",
                     PROBE_FILE, "AddEdge", 0x4c);
        copyEntry(&list->entries[list->count], e);
        ++list->count;
    }
}

// @func 0x0058e360
Unk_PlayerJump* sub_058e360()
{
    auto* p = (Byte*)::operator new(0x290);
    AT(const char*, p, 0x10) = "T1AutoDropFall";
    p[0x18] = 1;
    AT(int, p, 8) = 2;
    AT(int, p, 0xc) = 3;
    AT(const uintptr_t*, p, 0) = vt_14c1588 + 2;
    sub_05a7d50(p + 0x20);
    sub_0936f00((Unk_CastJob*)(p + 0x140));
    new (p + 0x220) BoundFrame;
    AT(int, p, 0x280) = 0;
    sub_05a7dc0(p + 0x20, 1.5f);
    AT(float, p, 0x288) = 0.0f;
    g_15f78a8 = p;
    return (Unk_PlayerJump*)p;
}

// @func 0x0058e400
void sub_058e400(Byte* p) { destroyFall(p); }

// @func 0x0058e450
void sub_058e450(Byte* p)
{
    destroyFall(p);
    sub_0c81050(p);
}

// @func 0x0058e4a0
void sub_058e4a0(void*) {}

// @func 0x0058e4b0
void sub_058e4b0(void*) {}

// @func 0x0058e4c0
bool sub_058e4c0(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    bool ok = VF(bool, p, 0x158, Unk_JumpController*, Unk_Vec4, Unk_Vec4, void**, float)(
        p, ctrl, pos, *dir, edges, stick);
    if (sub_0473030((Unk_PlayerMoveMode*)((Byte*)ctrl->m_pOwner + 0x2528)) &&
        VF(bool, g_156a488, 0x50)(g_156a488))
        return false;
    if (!ok)
        return false;
    switch (sub_0a7f240(ctrl->m_pOwner)) {
    case 0xb67442a2:
    case 0xf34dd4be:
    case 0x6954787b:
    case 0x12d842c0:
        if (longDrop(p, ctrl->m_pOwner->vf_1a0()))
            setFacing(ctrl->m_pOwner, AT(BoundFrame, p, 0x220));
        return false;
    default:
        return true;
    }
}

// @func 0x0058e6b0
void sub_058e6b0(Byte* p, Unk_JumpController* ctrl)
{
    AT(uint32_t, p, 0x280) = AT(uint32_t, sub_0a74fc0(), 0x10);
    p[0x284] = 0;
    auto& target = AT(BoundFrame, p, 0x220);
    bool far = longDrop(p, ctrl->m_pOwner->vf_1a0());
    uint32_t id = 0x4ddaa909;
    if (far) {
        __m128 pt = target.GetLocatorWs().m_pos.m;
        __m128 delta = _mm_sub_ps(pt, worldPos(ctrl->m_pOwner));
        id = dropState(yaw(UnkQ_InvRotate(worldRot(ctrl->m_pOwner), delta)));
    }
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(0);
    auto* action = (Byte*)::operator new(0x48);
    void* update = ::operator new(0xa0);
    if (!far) {
        Locator loc;
        sample(ctrl->m_pOwner, id, &loc);
    }
    sub_0497bf0(update, id, &target, false, false, 0.2f, far ? 0.4f : 0.3f, 0.0f);
    auto* move = (Byte*)::operator new(0x10);
    move[8] = 1;
    AT(const uintptr_t*, move, 0) = (far ? vt_14b9008 : vt_14b9048) + 2;
    if (!far)
        move[9] = 0;
    commonAction(action, move, far ? NULL : finishState(id), update);
    ctrl->sub_07f4cd0(0, (Unk_MoveAction*)action);
    p[0x285] = !far;
    if (far)
        setFacing(ctrl->m_pOwner, target);
}

// @func 0x0058ebd0
bool sub_058ebd0(void*) { return false; }

// @func 0x0058ebe0
// +0x285 is a bool flag (stored as !far at 0x58e6b0); returned unextended [V].
bool sub_058ebe0(Byte* p) { return AT(bool, p, 0x285); }

// @func 0x0058ebf0
int sub_058ebf0(Byte* p)
{
    // Q14: the two flag bytes are read as one 16-bit word, as in the image.
    uint16_t flags = AT(uint16_t, p, 0x284);
    return (uint8_t)flags ? 6 : flags >> 8;
}

// @func 0x0058ec10
bool sub_058ec10(void*) { return true; }

// @func 0x0058ec20
float sub_058ec20(void*) { return 10.0f; }

// @func 0x0058ec30
void sub_058ec30(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4&, Unk_Vec4* dir, void** edges, float)
{
    __m128 horizontal = xz(velocity(ctrl->m_pOwner));
    // Q14: unitOr and distance3 written out to use the swapped-pair add order of the dot product.
    __m128 lengthSq = UnkV_Dot3P(horizontal, horizontal);
    dir->m = UnkV_NormalizeOr(horizontal, lengthSq, _mm_setzero_ps());
    float length = _mm_cvtss_f32(UnkV_SafeSqrt(lengthSq));
    float amount = !(length <= 1.0f) ? 1.0f : (length >= 0.0f ? length : 0.0f);
    if (amount > 0.0f) {
        Byte* tracker = p + 0x20;
        void* settings = VF(void*, ctrl, 0x190)(ctrl);
        sub_05a7dd0(tracker, AT(float, settings, 0x5c));
        uint32_t count = AT(uint32_t, *edges, 0);
        sub_05a8920(tracker, count > 10 ? 10 : count);   // Q14: clamp written as in the image (cmovbe)
        float scale = ctrl->m_pOwner->vf_1a0();
        sub_058f740(p, ctrl, *dir, (Unk_ClimbEdges*)*edges, scale);
        sub_058fa00((Unk_CastJob*)(p + 0x140), ctrl->m_pOwner, *dir);
    }
    AT(float, p, 0x288) = amount;
}

// @func 0x0058edb0
void sub_058edb0(Byte* p, float angle)
{
    if (AT(float, p, 0x288) > 0.0f)
        sub_05a8940(p + 0x20, angle);
}

// @func 0x0058edd0
bool sub_058edd0(Byte* p, Unk_JumpController* ctrl, Unk_Vec4 pos, Unk_Vec4, void**, float stick)
{
    void* water = AT(void*, ctrl->m_pOwner, 0x1138);
    if (water && VF(bool, water, 0x120)(water))
        return false;
    switch (sub_09cd890(sub_09fad80(sub_07dcc00(ctrl->m_pOwner)))) {
    case 0xbfd89620:
    case 0xfafcb789:
    case 0x2a991c47:
    case 0x5a06673d:
        return false;
    }
    if (stick == 0.0f)
        return false;
    float scale = ctrl->m_pOwner->vf_1a0();
    Entry best;
    if (!sub_05a8950(p + 0x20, ctrl->m_pOwner, &best, NULL, NULL, scale))
        return sub_058fd80(p, ctrl->m_pOwner);
    auto& frame = AT(BoundFrame, p, 0x220);
    frame = best.m_frame;
    if (lenXZ(_mm_sub_ps(pos.m, best.m_frame.GetLocatorWs().m_pos.m)) > 0.5f)
        return false;
    __m128 point = frame.GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(point, worldPos(ctrl->m_pOwner));
    __m128 dir = unitOr(xz(delta), _mm_setzero_ps());
    if (dot(dir, velocity(ctrl->m_pOwner)) <= 0.0f)
        return false;
    if (longDrop(p, scale)) {
        frame.sub_0a7c0a0(sub_0c6e0b0(best.m_edge.GetWallNormal(up())));
        return true;
    }
    if (sub_058fd80(p, ctrl->m_pOwner))
        return true;
    if (sub_0472b10((Byte*)ctrl->m_pOwner + 0x2528)[0xcd])
        return false;
    if (AT(bool, ctrl->m_pOwner, 0x1ad0)) {
        void* settings = VF(void*, ctrl, 0x190)(ctrl);
        if (AT(float, settings, 0x60) > stick)
            return false;
        if (g_1520231 && sub_04ae3b0(ctrl->m_pOwner, &best.m_edge) &&
            !sub_07be4e0((Unk_PlayerJoypad*)((Byte*)ctrl->m_pOwner + 0x1cb0), 0xb420e516, false))
            return false;
    }
    dir = unitOr(xz(_mm_sub_ps(frame.GetLocatorWs().m_pos.m, pos.m)), _mm_setzero_ps());
    Unk_Vec4 input = sub_07be3d0((Unk_PlayerJoypad*)((Byte*)ctrl->m_pOwner + 0x1cb0), 0);
    if (dot(dir, input.m) <= 0.0f)
        return false;
    return !(0.707f > dot(axisZ(worldRot(ctrl->m_pOwner)), dir));
}

// @func 0x0058f340
float sub_058f340(Byte*, const Unk_ClimbEdge* item, const Unk_Vec4& pos, const Unk_Vec4& dir, Locator* loc, float scale)
{
    const auto& edge = item->edge;
    if (!(edge.GetFlags() & 2) && !(edge.GetFlags() & 8))
        return FLT_MAX;
    __m128 delta = _mm_sub_ps(item->point.m, pos.m);
    float height = yOf(delta);
    if (!(scale * 0.5f >= height && height >= -0.5f * scale))
        return FLT_MAX;
    Unk_Vec4 normal = edge.GetWallNormal(up());
    if (dotP(dir.m, normal.m) < 0.0f || dotP(_mm_blend_ps(delta, _mm_setzero_ps(), 2), normal.m) < 0.0f)
        return FLT_MAX;
    Unk_Vec4 pt, hit;
    Unk_Vec4 plane = crossP(dir.m, up());
    Unk_Vec4 a = edge.GetVert0(), b = edge.GetVert1();
    float t = _mm_cvtss_f32(sub_0924c90(pos, plane, a, b, &pt, &hit).m);
    if ((t < 0.0f || t > 1.0f) && distance3P(_mm_sub_ps(hit.m, pt.m)) > 0.25f)
        return FLT_MAX;
    float distance = lenXZ(_mm_sub_ps(pos.m, pt.m));
    if (distance > (g_1520231 ? 2.0f : 0.5f) * scale)
        return FLT_MAX;
    loc->m_pos = pt;
    loc->m_rot = facingRot(dir);
    float facing = dotP(unitOrP(_mm_sub_ps(pt.m, pos.m), _mm_set_ss(1.0f)), dir.m);
    if (facing < 0.0f)
        return FLT_MAX;
    float score = distance - 5.0f * facing;
    if (edge.GetFlags() & 8)
        score -= 100.0f;
    return score;
}

// @func 0x0058f740
void sub_058f740(Byte* p, Unk_JumpController* ctrl, Unk_Vec4 dir, Unk_ClimbEdges* edges, float scale)
{
    Unk_Vec4 pos = worldPos(ctrl->m_pOwner);
    dir.m = unitOr(dir.m, axisZ(worldRot(ctrl->m_pOwner)));
    for (uint32_t i = 0; i < edges->count; ++i) {
        Locator loc;
        float score = VF(float, p, 0x160, const Unk_ClimbEdge*, const Unk_Vec4&, const Unk_Vec4&, Locator*, float)(
            p, &edges->items[i], pos, dir, &loc, scale);
        if (score < FLT_MAX) {
            Entry entry;
            prepareCandidate(entry, edges, i, loc, score);
            sub_05a8990(p + 0x20, &entry);
        }
    }
}

// @func 0x0058fa00
void sub_058fa00(Unk_CastJob* job, Character* c, Unk_Vec4 dir)
{
    if (AT(float, g_15f5110, 0x144) > 100.0f)
        return;
    __m128 forward = unitOr(xz(dir.m), _mm_setr_ps(0, 0, 1, 0));
    AT(Unk_Vec4, job, 0xd0) = forward;
    float speed = lenXZ(velocity(c));
    speed = speed > 0.8f ? speed : 0.8f;
    Byte* collision = (Byte*)c + 0x1e30;
    float radius = VF(float, collision, 0x78, int)(collision, 0);
    Unk_Vec4 from = _mm_add_ps(mul(up(), radius + 0.05f), worldPos(c));
    float h = AT(float, g_15f5110, 0x144) + 0.5f;
    float dt = sqrtf((h + h) / 9.8f) / 30.0f;
    if (sub_0937210(job))
        sub_0937230(job);
    __m128 vel = mul(forward, speed);
    sub_0936fc0(job, 5, 1, 0x1000, 0, NULL, 0);
    __m128 dv = mul(_mm_setr_ps(0, -9.8f, 0, -9.8f), dt);
    for (int i = 0; i < 5; ++i) {
        Unk_Vec4 to = from;
        for (int j = 0; j < 6; ++j) {
            to.m = _mm_add_ps(mul(vel, dt), to.m);
            vel = _mm_add_ps(dv, vel);
        }
        sub_0937240(job, i, &from, &to);
        sub_09372b0(job, i, radius * 0.9f);
        from = to;
    }
    void* water = AT(void*, c, 0x1138);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a + 4 * VF(uint8_t, water, 0x168)(water);
    sub_09374a0(job, &filter);
    sub_09370e0(job, "", 0, "", 5);
}

// @func 0x0058fd80
bool sub_058fd80(Byte* p, Character* c)
{
    if (sub_0590150((Unk_CastJob*)(p + 0x140)))
        return false;
    auto& frame = AT(BoundFrame, p, 0x220);
    frame = AT(BoundFrame, c, 0xd0);
    AT(float, p, 0x28) = 1000.0f;
    p[0x2c] = 0;
    __m128 dir = AT(Unk_Vec4, p, 0x210).m;
    Locator start = frame.GetLocatorWs();
    uint32_t id = dropState(yaw(UnkQ_InvRotate(worldRot(c), dir)));
    if (id == 0x2a991c47)
        dir = _mm_blend_ps(neg(sideOf(dir)), UnkV_Splat1(dir), 0xa);
    else if (id == 0x5a06673d)
        dir = sideOf(dir);
    else if (id == 0xbfd89620)
        dir = neg(dir);
    start.m_rot = sub_0c6e0b0(dir);
    auto* anim = sub_0588d90(c, id);
    Locator end;
    if (anim && sub_09dce40(c->vf_2c0(NULL), anim, &start, &end, false, 1.0f)) {
        frame.SetLocatorWs(end);
        __m128 delta = xz(_mm_sub_ps(end.m_pos.m, worldPos(c)));
        __m128 offset = mul(unitOr(delta, _mm_setzero_ps()), 0.01f);
        frame.sub_0a7c000(_mm_add_ps(offset, worldPos(c)));
    }
    return true;
}

// @func 0x00590150
bool sub_0590150(Unk_CastJob* job)
{
    if (!sub_0937210(job))
        return true;
    sub_0927f80(job);
    for (int i = 0; i < 5; ++i) {
        if (sub_0937810(job, i, 0) && !(sub_0937ba0(job, i, 0) & 0x200000))
            return true;
    }
    return false;
}

// @func 0x00590250
Unk_PlayerJump* sub_0590250()
{
    auto* p = (Byte*)::operator new(0x1e0);
    initClimb(p, vt_14c1700, 0, 9, "FromSwimClimb");
    g_15f78b0 = p;
    return (Unk_PlayerJump*)(p + 8);
}

// @func 0x00590360
void sub_0590360(Byte* p) { destroyClimb(p); }

// @func 0x005903a0
void sub_05903a0(Byte* p)
{
    destroyClimb(p);
    sub_0c81050(p);
}

// @func 0x005903f0
void sub_05903f0(void*, Unk_JumpController* ctrl) { swimFlag(ctrl, false); }

// @func 0x00590410
void sub_0590410(Byte* p, Unk_JumpController* ctrl)
{
    runClimb(p, ctrl);
    swimFlag(ctrl, true);
}

// @func 0x00590440
bool sub_0590440(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    Unk_Vec4 a = pos, b = *dir;
    if (!sub_058a0e0(p, ctrl, a, &b, edges, stick))
        return false;
    Character* owner = ctrl->m_pOwner;
    if (!VF(bool, owner, 0x3d8)(owner))
        return false;
    void* water = AT(void*, ctrl->m_pOwner, 0x1138);
    float y = VF(float, water, 0x140)(water);
    return !(y > yOf(AT(Unk_FeatureEdgeRef, p, 0x1a0).sub_06eb560()));
}

// @func 0x005904e0
uint32_t sub_05904e0(void*) { return 0xe55b2d98; }

// @func 0x005904f0
uint32_t sub_05904f0(void*) { return 0xe55b2d98; }

// @func 0x00590500
float sub_0590500(void*) { return 0.0f; }

// @func 0x00590510
void sub_0590510(Byte* p) { destroyClimb(p - 8); }

// @func 0x00590550
void sub_0590550(Byte* p)
{
    destroyClimb(p - 8);
    sub_0c81050(p - 8);
}

// @func 0x005905a0
void sub_05905a0(void*, Unk_JumpController* ctrl) { swimFlag(ctrl, false); }

// @func 0x005905c0
bool sub_05905c0(Byte* p, Unk_JumpController* ctrl, const Unk_Vec4& pos, Unk_Vec4* dir, void** edges, float stick)
{
    return sub_0590440(p - 8, ctrl, pos, dir, edges, stick);
}

// @func 0x00590670
void sub_0590670(Byte* p, Unk_JumpController* ctrl)
{
    runClimb(p - 8, ctrl);
    swimFlag(ctrl, true);
}

// @func 0x005906b0 sym=_ZL11sub_05906b0v
__attribute__((constructor, used)) static void sub_05906b0()
{
    sub_059cde0(sub_05892c0);
    sub_059cde0(sub_058bb50);
    sub_059cde0(sub_058bdb0);
    sub_059cde0(sub_058ca60);
    sub_059cde0(sub_058d480);
    sub_059cde0(sub_058e360);
    sub_059cde0(sub_0590250);
}
