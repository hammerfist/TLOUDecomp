// TU 589. [N] melee-attack-rater.cpp. Reconstruction by player10.
// [V] Spawn record +0xc8..+0xe0 consumed by ProcessMeleeAction::Init at 0x5d27d0.
// [I] Player and NPC roles depend on the order in the animation record.
#include "unk/player-melee-action.h"
#include "unk/melee-script.h"
#include "unk/state-script.h"
#include "unk/script.h"
#include "unk/msg.h"
#include <math.h>

using Vec = Unk_Vec4;
using Probe = Unk_MeleeProbeResult;
using Handle = Unk_ProcessHandle;
using Result = Unk_Action598;
using Request = Unk_Request598;
using Record = const uint8_t*;
using Node = Unk_05f0b40;
inline void* operator new(size_t, void* p) { return p; }
void sub_05e2ff0(void*);
bool sub_05d4220(void*);
Unk_9f99e0_Entry* sub_09f9a10(void*, uint32_t);
bool sub_05ee010(const uint32_t*);
bool sub_05ee100(const uint32_t*);
uint32_t sub_05ee200(const uint32_t*);
Unk_ProcessFrames sub_05ee5d0(const uint32_t*);

template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
static inline uint8_t* addr(void* p, int off) { return (uint8_t*)p + off; }
template<class R, class... A> static inline R call(void* p, int offset, A... args)
{
    auto fn = (R(*)(void*, A...))at<const uintptr_t*>(p, 0)[offset / 8];
    return fn(p, args...);
}
static inline Process* resolve(Handle& h) { return Unk_ProcessFromHandle(h.m_pRec, h.m_id); }
static inline bool player(Process* p) { return p && at<uint32_t>(p, 0x30) == 0xa5a63e9b; }
static inline bool npc(Process* p) { return p && Unk_TypeRecordIsA(at<void*>(p, 0x38), g_156feb0); }
static inline BoundFrame& frame(Process* p) { return at<BoundFrame>(p, 0xd0); }
static inline uint32_t* id(Record rec) { return (uint32_t*)rec; }
static inline Record move(Record rec, int i) { return at<Record>(rec, 0x20 + i*8); }
static inline uint32_t animId(Record rec, int i)
{
    auto m = move(rec, i);
    return m ? at<uint32_t>(m, 8) : 0;
}
static inline void flush(bool success)
{
    if (g_15f8988[0x20]) {
        sub_0c84ff0(24, success ? 4 : 1);
        sub_0c84ff0(24, 0);
    }
}

struct Unk_Context589
{
    Process* first;
    Process* second;
    Process* third;
    uint64_t pad;
    Probe probe;
    Vec dir;
    Process* action;
    uint8_t side[3];
    uint8_t maskA, maskB;
    bool enabled;
    int32_t relation[2];
    void* extra;
};
using Context = Unk_Context589;
static_assert(offsetof(Context, action) == 0x3d0, "action offset");
static_assert(offsetof(Context, extra) == 0x3e8, "context size");
void* g_15f8b38;

// @func 0x005e3630
bool sub_05e3630(Record rec) { return at<int32_t>(rec, 0x18) < 0; }

// @func 0x005e38e0
void sub_05e38e0(void* out)
{
    new (out) BoundFrame;
    new (addr(out, 0x60)) BoundFrame;
    at<uint8_t>(out, 0xc0) = 0;
    __builtin_memset(addr(out, 0xc8), 0, 0x41);
    at<uint8_t>(out, 0x110) = at<uint8_t>(out, 0x111) = 0;
    at<int>(out, 0x114) = 0;
    at<uint8_t>(out, 0x118) = 0;
    at<int>(out, 0x11c) = at<int>(out, 0x120) = 0;
    at<uint8_t>(out, 0x124) = 0;
    sub_05e2ff0(addr(out, 0x128));
    new (addr(out, 0x130)) Probe;
    int slot = Unk_NetIsNetGame() ? 7 : 1;
    at<int>(out, 0x11c) = at<int>(g_156a480, 0x58 + 0x48 * slot);
}

// @func 0x005e3e00
uint8_t sub_05e3e00(Context*, Process* p)
{
    return !p ? 0 : sub_05ebde0((NdGameObject*)p) ? 1 : 2;
}

static inline uint32_t* categories(Process* p)
{
    if (!npc(p)) return nullptr;
    auto data = at<void*>(at<void*>(p, 0x610), 8);
    auto object = at<void*>(data, 0x18);
    return object ? call<uint32_t*>(object, 0xc8) : nullptr;
}

// @func 0x005e3e30
uint8_t sub_05e3e30(Context*, Process* p)
{
    if (player(p) || (p && at<uint32_t>(p, 0x30) == 0xf2c86c22)) return 4;
    auto values = categories(p);
    return values && values[1] == 2 ? 2 : 1;
}

// @func 0x005e3ec0
uint8_t sub_05e3ec0(Context*, Process* p)
{
    if (player(p)) return 8;
    auto values = categories(p);
    return values && values[0] <= 2 ? 1u << values[0] : 1;
}

// @func 0x005e3f50
int sub_05e3f50(Context*, Process* a, Process* b)
{
    return b && npc(a) ? sub_05ed060((Character*)a, b) : -1;
}

// @func 0x005e3fa0
void* sub_05e3fa0() { return g_15f8b38; }

// @func 0x005e3fb0
void sub_05e3fb0(void* ctx) { g_15f8b38 = ctx; }

// @func 0x005e3fc0
void sub_05e3fc0() { g_15f8b38 = nullptr; }

// @func 0x005e3fd0
Process* sub_05e3fd0(Context* ctx)
{
    if (player(ctx->first)) return ctx->first;
    return player(ctx->second) ? ctx->second : nullptr;
}

// @func 0x005e4000
Process* sub_05e4000(Context* ctx)
{
    if (npc(ctx->first)) return ctx->first;
    return npc(ctx->second) ? ctx->second : nullptr;
}

static inline bool inState(Process* p, uint32_t state)
{
    return sub_0a7f180(p, state) || sub_0a7f1e0(p, state);
}

// @func 0x005e39b0
void sub_05e39b0(Context* ctx, Process* a, Process* b, Process* other, const Probe* probe,
                 bool enabled, Process* old, const Vec* direction, void* extra)
{
    ctx->first = a;
    ctx->second = b;
    ctx->third = other;
    new (&ctx->probe) Probe(*probe);
    ctx->dir = *direction;
    ctx->action = old;
    ctx->side[0] = ctx->side[1] = ctx->side[2] = 0;
    ctx->maskA = ctx->maskB = 0;
    ctx->enabled = enabled;
    ctx->relation[0] = ctx->relation[1] = -1;
    ctx->extra = extra;
    if (auto character = sub_0095ba0(b)) {
        auto pos = frame(a ? a : b).GetLocatorWs().m_pos;
        if (call<int>(character, 0xd60, &pos) != 1) ctx->second = b = nullptr;
    }
    if (auto ch = sub_049c950(b)) {
        if (inState(ch, 0x25d76468) ? !(at<uint8_t>(at<void*>(ch, 0x1110), 0xc2) & 8)
                                    : inState(ch, 0x8772b249))
            ctx->second = b = nullptr;
    }
    if (b) {
        auto action = call<Process*>(b, 0x7f8);
        if (action && sub_05d4220(addr(action, 0x3b0)) && sub_05d51e0(action) == (Character*)b)
            ctx->second = b = nullptr;
    }
    ctx->side[0] = sub_05e3e00(ctx, a);
    ctx->side[1] = sub_05e3e00(ctx, b);
    ctx->side[2] = sub_05e3e00(ctx, other);
    ctx->maskA = sub_05e3e30(ctx, a);
    ctx->maskB = sub_05e3ec0(ctx, b);
    ctx->relation[0] = sub_05e3f50(ctx, a, b);
    ctx->relation[1] = sub_05e3f50(ctx, b, a);
}

// @func 0x005e4070
bool sub_05e4070(Context* ctx, const Unk_ScriptLambda* lambda, Record rec)
{
    if (!lambda) return true;
    Unk_ScriptValue args[11];
    args[0].m_u64 = uintptr_t(rec);
    args[1].m_u64 = ctx->first ? at<uint32_t>(ctx->first, 0xa8) : 0;
    args[2].m_u64 = ctx->second ? at<uint32_t>(ctx->second, 0xa8) : 0;
    args[3].m_u64 = ctx->third ? at<uint32_t>(ctx->third, 0xa8) : 0;
    args[4].m_u64 = uintptr_t(&ctx->probe);
    args[5].m_u64 = ctx->action ? uintptr_t(sub_05d4110(ctx->action)) : 0;
    for (int i = 0; i < 3; ++i) args[6+i].m_u64 = ctx->side[i];
    args[9].m_i64 = ctx->relation[0];
    args[10].m_i64 = ctx->relation[1];
    sub_0bbbb80(g_15f8988[0x20] ? 24 : 0);
    g_15f8b38 = ctx;
    auto result = EvalEx(lambda, 11, args);
    g_15f8b38 = nullptr;
    sub_0bbbb70();
    return result.m_i32 != 0;
}

// @func 0x005e4190
bool sub_05e4190(Record rec, Process* a, Process* b)
{
    Process* ch = a;
    Record m;
    switch (rec[12]) {
    case 1:
    case 8:
        m = a ? move(rec, 0) : nullptr;
        if (!m && b) { ch = b; m = move(rec, 1); }
        break;
    case 2: return true;
    case 3: m = move(rec, 0); break;
    case 4: ch = b; m = move(rec, 1); break;
    case 5:
        return b && sub_0bebb00(at<void*>(b, 0x38), 0xa5a63e9b) && at<int>(sub_09fa7a0(sub_07dcc00(b)), 0x20);
    case 6:
    case 7:
        if (!a) return false;
        return bool(at<uint8_t>(sub_09fbd50(sub_09fad80(sub_07dcc00(a))), 0x12c) & 1) == (rec[12] == 6);
    default: return false;
    }
    if (!ch || !m) return false;
    int i = sub_07e00e0(ch, 0xc00a46f7);
    int j = sub_07e00e0(ch, 0xf273a70c);
    auto cache = sub_09f88d0(sub_07dcc00(ch));
    auto left = sub_09f6a80(cache, i)->m_pos.m;
    auto right = sub_09f6a80(cache, j)->m_pos.m;
    auto origin = frame(ch).GetLocatorWs();
    auto inverse = UnkQ_Conj(origin.m_rot.m);
    float x = UnkQ_Rotate(inverse, left - origin.m_pos.m)[2];
    float y = UnkQ_Rotate(inverse, right - origin.m_pos.m)[2];
    return m[3] == 2 ? y < x : m[3] == 1 && !(y < x);
}

// @func 0x005e4420
bool sub_05e4420(Process* ch, uint32_t animation)
{
    if (sub_09f9a10(sub_07dcc00(ch), animation)) return true;
    sub_0776d40(&g_1642b90, "melee animation not found: '%s' in Character: '%s' Attack: %s\\%s \n",
                "", ch->vf_30(), "", "");
    return false;
}

// @func 0x005e4480
bool sub_05e4480(Record rec, Context* ctx)
{
    uint32_t a = animId(rec, 0), b = animId(rec, 1);
    return (!a || !ctx->first || sub_05e4420(ctx->first, a)) && (!b || !ctx->second || sub_05e4420(ctx->second, b));
}

// @func 0x005e9840
bool sub_05e9840()
{
    auto local = GetPlayer(0);
    if (!local) return false;
    auto history = call<uint32_t*>(local, 0x818);
    if (!history) return false;
    if (!history[64]) return false;
    for (uint32_t i = 0; i < history[64]; ++i)
        if (history[i] == 0xfeb20a6f) return int32_t(history[i+32]) > 0;
    return false;
}

#include "unk/level.h"
static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-attack-rater.cpp";

bool sub_05e4bf0(BoundFrame*, BoundFrame*, void**, void*, Record, Probe*, Process*, Process*,
                 Process*, Process*, Vec*, bool, void*, void*);
static inline float gap(Process* a, Process* b)
{
    float y = frame(a).GetLocatorWs().m_pos.m[1];
    return __builtin_fabsf(y - frame(b).GetLocatorWs().m_pos.m[1]);
}
static inline bool relationAllowed(Record rec, Process* a, Process* b)
{
    if (!Unk_NetIsNetGame() || !sub_03eb200(g_15d5d40) || !a) return true;
    bool first = sub_0bebb00(at<void*>(a, 0x38), 0xf7eda26f);
    if (!b) return true;
    auto old = call<Process*>(b, 0x7f8);
    if (!old) return true;
    Process* other;
    if ((Process*)sub_05d51c0(old) == b) {
        other = (Process*)sub_05d51e0(old);
        if (!other) other = resolve(at<Handle>(old, 0x248));
    } else if ((Process*)sub_05d51e0(old) == b) other = (Process*)sub_05d51c0(old);
    else return true;
    if (!other) return true;
    bool second = sub_0bebb00(at<void*>(other, 0x38), 0xf7eda26f);
    bool friendly = a != other && g_1645f10.sub_07ce520(at<uint8_t>(other, 0x178), at<uint8_t>(a, 0x178));
    return !first || !second || friendly == bool(rec[0x1a] & 1);
}

// @func 0x005e4540
bool sub_05e4540(Record rec, Context* ctx)
{
    if (!sub_05ee010(id(rec))) return false;
    if (sub_05ee100(id(rec))) return sub_05e4480(rec, ctx);
    auto script = at<Unk_ScriptLambda*>(rec, 0x38);
    if (ctx->action && (at<uint8_t>(ctx->action, 0x290) & 8) && script) return false;
    auto flags = at<uint32_t>(rec, 0x18);
    if ((flags & 1) && !ctx->enabled) return false;
    if (ctx->maskA && rec[0x12] && !(ctx->maskA & rec[0x12])) return false;
    if (ctx->maskB && rec[0x13] && !(ctx->maskB & rec[0x13])) return false;
    if (move(rec, 2) && !ctx->third) return false;
    float cooldown = at<float>(rec, 0x80);
    if (cooldown > 0) {
        auto then = sub_05ee5d0(id(rec));
        if (at<int>(g_156a480, 0x58) - then.m_value < int(cooldown * 300)) return false;
    }
    auto a = ctx->first, b = ctx->second;
    auto ma = move(rec, 0), mb = move(rec, 1);
    if (ma && !(ma[4] & sub_05ec7f0(a))) return false;
    if (mb && !(mb[4] & sub_05ec7f0(b))) return false;
    if (!(ma && a) && !(mb && b)) return false;
    if (a && b) {
        if (!(flags & 0x80) && (at<uint8_t>(ctx, 0x3b0) & 1)) return false;
        if (!(flags & 0x100) && gap(a, b) > .5f) return false;
    }
    if (!relationAllowed(rec, a, b)) return false;
    bool mirror = sub_05e4190(rec, a, b);
    if (script) {
        if (rec[0x8a] && (!ctx->first || !ctx->second)) return false;
        bool pass = sub_05e4070(ctx, script, rec);
        flush(pass);
        if (!pass) return false;
    }
    if (!sub_05e4480(rec, ctx)) return false;
    a = ctx->first;
    b = ctx->second;
    if (b && call<int>(at<void*>(b, 0x3e8), 0xb0) > at<int>(rec, 0x84)) return false;
    if (ma && !ma[0x24] && ma[3] != ctx->side[0]) return false;
    if (mb && !mb[0x24] && mb[3] != ctx->side[1]) return false;
    if (rec[12] == 8 && ma && mb && ((ma[3] != ctx->side[0]) != (mb[3] != ctx->side[1]))) return false;
    if (a && b && !rec[14] && gap(a, b) > .5f) return false;
    if (sub_05e3630(rec) || (rec[14] >= 6 && rec[14] <= 13)) {
        BoundFrame start, end;
        struct Aux { uint64_t value; bool flag; } aux = {};
        void* extra = nullptr;
        return sub_05e4bf0(&start, &end, &extra, &aux, rec, &ctx->probe, a, b, ctx->third,
                           ctx->action, &ctx->dir, mirror, nullptr, ctx->extra);
    }
    return true;
}

// @func 0x005e54e0
bool sub_05e54e0(Record rec, Context* ctx)
{
    bool pass = sub_05e4540(rec, ctx);
    flush(pass);
    return pass;
}

struct Unk_Candidates589
{
    Record available[32];
    int count;
    uint32_t preferred[10];
    uint32_t numPreferred;
    uint8_t priority(Record rec) const
    {
        for (uint32_t i = 0; i < numPreferred; ++i)
            if (preferred[i] == *id(rec)) return 255;
        return rec[13];
    }
};
using Candidates = Unk_Candidates589;

// @func 0x005e91b0
void sub_05e91b0(Candidates* list, Record rec)
{
    if (list->count) {
        auto first = list->available[0];
        if (sub_05ee100(id(first)) || !sub_05ee100(id(rec))) {
            uint8_t old = list->priority(first), next = list->priority(rec);
            if (old > next) return;
            if (old == next) {
                uint32_t oldRank = sub_05ee200(id(first));
                uint32_t newRank = sub_05ee200(id(rec));
                if (oldRank <= newRank) {
                    if (oldRank != newRank || sub_05ee100(id(first)) != sub_05ee100(id(rec))) return;
                    RECON_ASSERT(uint32_t(list->count) < 32, "kMaxMoves > m_numAvailableMoves", file, "AddAttack", 0x7aa);
                    list->available[list->count++] = rec;
                    return;
                }
            }
        }
    }
    list->available[0] = rec;
    list->count = 1;
}

bool sub_011c350(const Node*, Context*);

// @func 0x005e9010
void sub_05e9010(const Node* root, Context* ctx, Candidates* out)
{
    Unk_011c3f0 it;
    it.depth = 0;
    it.field_c8 = ctx;
    bool active = sub_011c350(root, ctx);
    auto& first = it.frames[0];
    auto idsEnd = root->ids->data + root->ids->count;
    auto childrenEnd = root->children->data + root->children->count;
    first = {root, active ? root->ids->data : idsEnd, active ? root->children->data : childrenEnd};
    if (first.id == idsEnd && first.child != childrenEnd) sub_011c3f0(&it, false);
    while (first.id != idsEnd || first.child != childrenEnd) {
        uint32_t key = *it.frames[it.depth].id;
        if (key) {
            auto rec = (Record)LookupPointerOrDefault(key, nullptr);
            if (!rec) sub_0776d40(&g_1642b90, "Cannot find melee move: %s\n", "");
            else if (at<uint32_t>(rec, -4) != 0x187bb094)
                sub_0776d40(&g_1642b90, "Cannot find melee move: '%s'\n", "");
            else if (sub_05e54e0(rec, ctx)) sub_05e91b0(out, rec);
        }
        sub_011c3f0(&it, true);
    }
}

// @func 0x005ea2a0
void sub_05ea2a0(Candidates* out, Process* ch)
{
    out->count = 0;
    out->numPreferred = 0;
    if (!npc(ch)) return;
    if (auto info = call<void*>(ch, 0x138)) {
        if (auto table = at<Unk_EntityDbTable*>(info, 0x68)) {
            for (auto it = sub_079eae0(table, 0xe7415c17); it != sub_079eb30(table) && it->m_key == 0xe7415c17; ++it) {
                uint32_t fallback = 0xf114b39d;
                uint32_t i = out->numPreferred++;
                out->preferred[i] = sub_079eba0(it->m_pValue, &fallback);
            }
        }
    }
    if (!out->numPreferred) {
        out->numPreferred = 1;
        RECON_ASSERT(at<void*>(ch, 0xec8), "m_pSpawnInfo", ".\\game/ai/agent/npc.h", "GetSpawnInfo", 0x301);
        out->preferred[0] = at<uint32_t>(at<void*>(ch, 0xec8), 0x50);
    }
}

extern float g_1526220;
extern uint8_t g_15eed78[];
uint32_t sub_0c6f800();
bool sub_0c6d560(const Unk_Aabb&);
void sub_05ecaf0(Unk_Aabb*, Record, const Locator*, Process*, Process*, Process*);
bool sub_05a94b0(void*, const void*);

static inline __m128 axisX() { return _mm_setr_ps(1, 0, 0, 0); }
static inline __m128 axisY() { return _mm_setr_ps(0, 1, 0, 0); }
static inline __m128 axisZ() { return _mm_setr_ps(0, 0, 1, 0); }
static inline __m128 normalize(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
static inline float distanceXZ(__m128 d)
{
    d *= d;
    return UnkV_SafeSqrt(_mm_set1_ps(d[0] + d[2]))[0];
}
static inline Locator combine(const Locator& a, const Locator& b)
{
    return Locator(UnkQ_Rotate(a.m_rot.m, b.m_pos.m) + a.m_pos.m, UnkQ_Mul(a.m_rot.m, b.m_rot.m));
}
static inline Locator relative(const Locator& a, const Locator& b)
{
    auto inv = UnkQ_Conj(a.m_rot.m);
    return Locator(UnkQ_Rotate(inv, b.m_pos.m - a.m_pos.m), UnkQ_Mul(inv, b.m_rot.m));
}
static inline void expand(Unk_Aabb& box, __m128 point)
{
    box.min.m = _mm_min_ps(box.min.m, point);
    box.max.m = _mm_max_ps(box.max.m, point);
}

// @func 0x005e3640
bool sub_05e3640(const Locator* in, Record rec, void* query, Process* a, Process* b, Process* other,
                 Locator* out, const Probe* probe, void* aux)
{
    Unk_Aabb bounds;
    Locator loc = *in;
    sub_05ecaf0(&bounds, rec, &loc, a, b, other);
    *out = *in;
    bool ok = true;
    if (sub_0c6d560(bounds)) {
        auto margin = _mm_setr_ps(.5f, 0, .5f, 0);
        expand(bounds, bounds.min.m - margin);
        expand(bounds, bounds.max.m + margin);
        expand(bounds, bounds.max.m + axisY());
        expand(bounds, bounds.min.m - axisY());
        bounds.max.m[2] -= .6f;
        struct Query { Locator loc; Unk_Aabb bounds; } test = {*in, bounds};
        ok = sub_05a94b0(query, &test);
        if (!ok) {
            auto step = UnkQ_Rotate(in->m_rot.m, axisX()) * _mm_set1_ps(.25f);
            for (int i = 0; i < 2; ++i) {
                test.loc.m_pos.m = i ? in->m_pos.m - step : in->m_pos.m + step;
                ok = sub_05a94b0(query, &test);
                if (ok) {
                    if (probe && aux) at<bool>(aux, 8) = (at<uint16_t>(probe, 0x390) >> (12 - i)) & 1;
                    break;
                }
            }
        }
        if (!ok) {
            sub_04f4bd0(g_15eed78, 1, 0x08759941, 0);
            return false;
        }
        *out = test.loc;
    }
    return !sub_05e3630(rec) || at<bool>(aux, 8);
}

static inline float phaseAt(Record rec, Unk_9f99e0_Entry* entry)
{
    auto data = at<void*>(entry, 0x28);
    return at<float>(rec, 0x78) / 30 * at<float>(data, 0x1c) * at<float>(data, 0x24);
}
static inline bool channel(Process* ch, Unk_9f99e0_Entry* entry, uint32_t key, Locator& out,
                           bool mirror, float phase)
{
    return sub_09dc5f0(call<uint32_t>(ch, 0x2c0, 0), entry, key, &out, mirror, false, 0, phase);
}

// @func 0x005e89f0
bool sub_05e89f0(Record rec, Process* a, Process* b, bool mirror, const Vec* up,
                 BoundFrame* start, BoundFrame* end)
{
    auto ch = move(rec, 0) ? a : b;
    auto m = move(rec, 0) ? move(rec, 0) : move(rec, 1);
    if (!m || !ch) return false;
    auto entry = sub_09f9a10(sub_07dcc00(ch), at<uint32_t>(m, 8));
    Locator local;
    channel(ch, entry, 0xeb87513f, local, mirror, phaseAt(rec, entry));
    auto origin = frame(ch).GetLocatorWs();
    auto forward = UnkQ_Rotate(origin.m_rot.m, axisZ());
    auto projected = forward - up->m * UnkV_Dot3(up->m, forward);
    origin.m_rot = sub_0c6e230(normalize(projected, axisZ()), *up, true);
    start->SetLocatorWs(combine(origin, local));
    start->sub_0a7c150(frame(ch));
    *end = *start;
    return true;
}

// @func 0x005e8d10
float sub_05e8d10(Record rec, Process* ch, void*, void*, BoundFrame* end)
{
    if (!rec) return 0;
    auto flags = rec[0x18];
    if (flags & 8) {
        auto entry = sub_09f9a10(sub_07dcc00(ch), animId(rec, 0));
        if (!entry) return at<float>(rec, 0x78);
        Locator loc;
        channel(ch, entry, 0xeb87513f, loc, false, 0);
        float offset = distanceXZ(loc.m_pos.m);
        auto pos = frame(ch).GetLocatorWs().m_pos.m;
        float remaining = offset - distanceXZ(pos - end->GetLocatorWs().m_pos.m);
        float phase = ComputePhaseToTravelDistance(entry, false, 0, remaining > 0 ? remaining : 0, 0, 100);
        return (phase > 1 ? 1 : phase < 0 ? 0 : phase) / at<float>(at<void*>(entry, 0x28), 0x24);
    }
    if (!ch || !(flags & 0x10)) return at<float>(rec, 0x78);
    auto previous = call<Process*>(ch, 0x7f8);
    if (!previous || !(sub_05d4110(previous)[0x19] & 4)) return 0;
    auto layer = sub_09fad80(sub_07dcc00(ch));
    auto state = layer ? sub_09fbd50(layer) : nullptr;
    if (!state) return 0;
    float frames;
    if (auto map = at<const Unk_DcMap*>(rec, 0x90)) {
        auto value = (float*)sub_0bc4820(map, at<uint32_t>(state, 0x108));
        if (!value) return 0;
        frames = *value;
    } else frames = at<float>(rec, 0x7c);
    auto entry = state->sub_09b6a30();
    if (!entry) return 0;
    auto data = at<void*>(entry, 0x28);
    float elapsed = state->sub_09e2e50() / at<float>(data, 0x24) / at<float>(data, 0x1c);
    float diff = elapsed - (frames > 0 ? frames / 30 : 0);
    return (diff > 0 ? diff : 0) * 30;
}

struct Unk_Pose589
{
    BoundFrame ref;
    uint8_t pad_60[0x20];
    uint64_t field_80;
    uint64_t field_88;
    Vec value;
    Unk_Pose589() : field_80(0), field_88(0), value(_mm_setzero_ps()) {}
};
static_assert(sizeof(Unk_Pose589) == 0xa0, "pose stride");

// @func 0x005e93e0
Record sub_05e93e0(Unk_Pose589* result, void*, void** out, Probe* probe, void*, void*, Context* ctx)
{
    if (!player(ctx->first)) return nullptr;
    // [V] The candidate array and probe are constructed, but there is no
    // intervening call to fill the selection before 0x5e970f tests it.
    struct Selection {
        Record selected;
        Probe probe;
        float distance;
        Unk_Pose589* pose;
        Unk_Pose589 poses[16];
        Selection() : selected(nullptr), distance(__FLT_MAX__), pose(nullptr) {}
    } state;
    if (!state.selected) return nullptr;
    *probe = state.probe;
    *out = at<void*>(state.pose, 0x90);
    *result = *state.pose;
    return state.selected;
}

static inline void copyResult(Result* dst, Result& src)
{
    new (dst) BoundFrame(at<BoundFrame>(&src, 0));
    new (addr(dst, 0x60)) BoundFrame(at<BoundFrame>(&src, 0x60));
    __builtin_memcpy(addr(dst, 0xc0), addr(&src, 0xc0), 0x70);
    new (addr(dst, 0x130)) Probe(at<Probe>(&src, 0x130));
}

// @func 0x005e98b0
void sub_05e98b0(Result* out, Request* request, const void* pack)
{
    if (!pack || g_1526220 == 0 || sub_05e9840()) {
        sub_05e38e0(out);
        return;
    }
    if (!request->useOther) {
        request->other = nullptr;
        request->useOther = true;
    }
    auto a = (Process*)request->player;
    auto b = request->target;
    auto old = (Process*)request->field_3c0;
    auto selected = a ? a : b;
    g_15f8988[0x20] = 0;
    if ((g_15f8988[0x3f] && sub_049c950(selected)) || (g_15f8988[0x40] && sub_0095ba0(selected))) {
        g_15f8988[0x20] = 1;
        sub_0c84ff0(24, 2);
        sub_0c84ff0(24, 0);
    }
    Result result;
    sub_05e38e0(&result);
    alignas(16) uint8_t storage[sizeof(Context)];
    auto ctx = (Context*)storage;
    sub_05e39b0(ctx, a, b, (Process*)request->other, &request->probe, request->flag, old,
                 &request->dir, request->extra);
    Candidates candidates;
    sub_05ea2a0(&candidates, b);
    sub_05e9010((const Node*)pack, ctx, &candidates);
    Record rec = nullptr;
    if (candidates.count > 0) {
        flush(true);
        rec = candidates.available[sub_0c6f800() % uint32_t(candidates.count)];
    }
    if (rec) {
        auto& attachment = at<void*>(&result, 0xf8);
        if (old) attachment = resolve(at<Handle>(old, 0x278));
        Unk_Pose589 pose;
        result.record = id(rec);
        at<Process*>(&result, 0xc8) = a;
        result.target = ctx->second;
        at<Character*>(&result, 0xd8) = request->other;
        bool mirror = sub_05e4190(rec, a, b);
        at<bool>(&result, 0xc0) = mirror;
        auto& start = at<BoundFrame>(&result, 0);
        auto& end = at<BoundFrame>(&result, 0x60);
        sub_05e4bf0(&start, &end, &at<void*>(&result, 0xf0), addr(&result, 0x100), rec, &request->probe,
                   a, b, (Process*)request->other, old, &request->dir, mirror, &pose, request->extra);
        at<float>(&result, 0xec) = sub_05e8d10(rec, a, nullptr, nullptr, &end);
        if (rec[14] == 14 && old) {
            for (int i = 0; i < 2; ++i) {
                auto& handle = at<Handle>(old, 0x268 + 16*i);
                if (resolve(handle)) at<Process*>(&result, 0xf0 + 8*i) = resolve(handle);
            }
        }
        if (!a || !((NdLocatableObject*)a)->sub_07cdf20()) {
            if (b) ((NdLocatableObject*)b)->sub_07cdf20();
        }
        at<bool>(&result, 0x110) = old && (at<uint8_t>(old, 0x290) & 8);
        if (!attachment && b)
            if (auto ch = sub_049c950(b)) attachment = sub_04af130(ch);
        at<Probe>(&result, 0x130) = request->probe;
    }
    if (g_15f8988[0x20]) {
        sub_0c84ff0(24, 2);
        sub_0c84ff0(24, 0);
    }
    g_15f8988[0x20] = 0;
    copyResult(out, result);
}

static inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 10); }
static inline __m128 facing(__m128 v) { return normalize(flat(v), axisZ()); }
static inline __m128 yaw(__m128 from, __m128 to)
{
    float dot = UnkV_Dot3(from, to)[0];
    auto identity = _mm_set_ps(1, 0, 0, 0);
    if (!(dot < .999999f)) return identity;
    float cross = from[2]*to[0] - from[0]*to[2];
    if (__builtin_fabsf(cross) <= .00001f) return dot < 0 ? axisY() : identity;
    float w = .5f + .5f*dot;
    float s = .5f - .5f*dot;
    float y = s > 0 ? __builtin_sqrtf(s) : 0;
    return _mm_set_ps(w > 0 ? __builtin_sqrtf(w) : 0, 0, cross < 0 ? -y : y, 0);
}

// @func 0x005e5520
void sub_05e5520(BoundFrame* out, uint32_t anim, Process* ch, BoundFrame* base, bool mirror,
                 uint32_t key, Process* other, float time, float alignTime)
{
    auto entry = sub_09f9a10(sub_07dcc00(ch), anim);
    auto data = at<void*>(entry, 0x28);
    float phase = time / 30 * at<float>(data, 0x1c) * at<float>(data, 0x24);
    Locator root;
    channel(ch, entry, 0xeb87513f, root, mirror, phase);
    auto origin = base->GetLocatorWs();
    if (key && other) {
        float alignPhase = alignTime < 0 ? phase : alignTime;
        Locator align;
        if (channel(ch, entry, key, align, mirror, alignPhase)) {
            Locator src, dst;
            channel(ch, entry, 0x76655cc5, src, mirror, phase);
            channel(ch, entry, 0x76655cc5, dst, mirror, alignPhase);
            auto world = combine(origin, relative(src, combine(dst, align)));
            auto target = frame(other).GetLocatorWs();
            auto desired = facing(target.m_pos.m - origin.m_pos.m);
            auto current = facing(world.m_pos.m - origin.m_pos.m);
            origin.m_rot = UnkQ_Mul(origin.m_rot.m, yaw(current, desired));
        }
    }
    out->SetLocatorWs(combine(origin, root));
    out->sub_0a7c150(*base);
}

static inline Locator inverse(const Locator& a)
{
    auto q = UnkQ_Conj(a.m_rot.m);
    return Locator(UnkQ_Rotate(q, _mm_setzero_ps() - a.m_pos.m), q);
}

// @func 0x005e7f10
void sub_05e7f10(BoundFrame* out, Record rec, Process* a, Process* b, BoundFrame* first,
                 BoundFrame* second, bool mirror, float weight)
{
    float time = at<float>(rec, 0x78);
    if (a && !b) {
        sub_05e5520(out, animId(rec, 0), a, first, mirror, 0, nullptr, time, 0);
        return;
    }
    if (!a && b) {
        sub_05e5520(out, animId(rec, 1), b, second, mirror, 0, nullptr, time, 0);
        return;
    }
    if (move(rec, 0) && !move(rec, 1)) {
        sub_05e5520(out, animId(rec, 0), a, first, mirror, 0x47882ff8, b, time, 1);
        return;
    }
    if (!move(rec, 0) && move(rec, 1)) {
        sub_05e5520(out, animId(rec, 1), b, second, mirror, 0x8342dfda, a, time, -1);
        return;
    }
    auto base = second->GetLocatorWs();
    Locator locB, locA;
    sub_09dc710(sub_07dcc00(b), animId(rec, 1), 0xeb87513f, &locB, mirror, 0, 0, 0);
    auto ref = combine(base, locB);
    sub_09dc710(sub_07dcc00(a), animId(rec, 0), 0xeb87513f, &locA, mirror, 0, 0, 0);
    auto local = inverse(locA);
    auto delta = combine(ref, local).m_pos.m - base.m_pos.m;
    auto desired = first->GetLocatorWs().m_pos.m - base.m_pos.m;
    base.m_rot = UnkQ_Mul(base.m_rot.m, yaw(facing(delta), facing(desired)));
    ref = combine(base, locB);
    auto offset = first->GetLocatorWs().m_pos.m - combine(ref, local).m_pos.m;
    ref.m_pos.m += offset + _mm_set1_ps(weight) * (_mm_setzero_ps() - offset);
    out->SetLocatorWs(ref);
    out->sub_0a7c150(*first);
}

void sub_05e5bc0(bool*, BoundFrame*, BoundFrame*, void**, void*, Record, Probe*, Process*, Process*,
                 Process*, Process*, Vec*, bool, void*, void*);
static inline EntitySpawner* spawner(uint32_t key)
{
    return key ? sub_07a0730(g_1524a70.field_48, key) : nullptr;
}
static inline __m128 forward(BoundFrame* ref)
{
    return UnkQ_Rotate(ref->GetLocatorWs().m_rot.m, axisZ());
}
static inline void face(BoundFrame* ref, const Vec& dir)
{
    auto up = UnkQ_Rotate(ref->GetLocatorWs().m_rot.m, axisY());
    ref->sub_0a7c0a0(sub_0c6e230(dir, up, true));
}

// @func 0x005e4bf0
bool sub_05e4bf0(BoundFrame* start, BoundFrame* end, void** attachment, void* aux, Record rec, Probe* probe,
                 Process* a, Process* b, Process* other, Process* old, Vec* dir, bool mirror, void* pose, void* extra)
{
    bool valid = true;
    sub_05e5bc0(&valid, start, end, attachment, aux, rec, probe, a, b, other, old, dir, mirror, pose, extra);
    if (!a || !((NdLocatableObject*)a)->sub_07cdf20()) {
        if (b) ((NdLocatableObject*)b)->sub_07cdf20();
    }
    if (rec[0x1a] & 8) {
        uint32_t key = at<uint32_t>(g_1524a70.field_00, 0x3200);
        Vec up;
        if (key) {
            auto entity = spawner(key);
            up = axisY();
            if (entity) {
                auto ref = sub_0796fb0(entity);
                up = UnkQ_Rotate(ref.GetLocatorWs().m_rot.m, axisY());
            }
        } else up = call<Vec>(b ? b : a, 0x890);
        if (!sub_05e89f0(rec, a, b, mirror, &up, start, end)) return false;
    }
    if (rec[14] == 14) return valid;
    uint32_t posKey = at<uint32_t>(g_15f8988, 0x50);
    uint32_t bothKey = at<uint32_t>(g_15f8988, 0x48);
    uint32_t key = posKey ? posKey : bothKey ? bothKey : at<uint32_t>(g_15f8988, 0x4c);
    if (auto entity = spawner(key)) {
        auto z = UnkQ_Rotate(sub_0795d20(entity).m_rot.m, axisZ());
        if (posKey) {
            if (UnkV_Dot3(z, forward(end))[0] < 0) z = _mm_setzero_ps() - z;
            face(end, z);
            end->sub_0a7c000(sub_0795d20(entity).m_pos);
            *start = *end;
        } else {
            end->GetLocatorWs();
            face(end, z);
            if (bothKey) face(start, z);
        }
        valid = true;
    }
    if (auto entity = spawner(at<uint32_t>(g_15f8988, 0x54))) {
        end->sub_0a7c0a0(sub_0795d20(entity).m_rot);
        end->sub_0a7c000(sub_0795d20(entity).m_pos);
        valid = true;
    }
    return valid;
}

Locator sub_0667200(Process*, int32_t);
static inline void orient(BoundFrame& out, BoundFrame& base, BoundFrame& other, bool reverse)
{
    auto pos = base.GetLocatorWs().m_pos.m;
    auto d = pos - other.GetLocatorWs().m_pos.m;
    out.sub_0a7c000(base.GetLocatorWs().m_pos);
    out.sub_0a7c0a0(sub_0c6e0b0(reverse ? _mm_setzero_ps() - d : d));
}
static inline void placeAgainstWall(BoundFrame& end, BoundFrame& wall, const Vec& normal)
{
    auto pos = wall.GetLocatorWs().m_pos;
    auto rot = sub_0c6e230(_mm_setzero_ps() - normal.m, axisY(), true);
    end = BoundFrame(Locator(pos.m, rot.m), wall);
}

// @func 0x005e5bc0 sym=_Z11sub_05e5bc0PbP10BoundFrameS1_PPvS2_PKhP20Unk_MeleeProbeResultP7ProcessS9_S9_S9_P8Unk_Vec4bS2_S2_
void sub_05e5bc0(bool* valid, BoundFrame* start, BoundFrame* end, void** attachment, void* aux, Record rec,
                 Probe* probe, Process* a, Process* b, Process* other, Process* old, Vec* dir,
                 bool mirror, void* pose, void* extra)
{
    const char* fn = "_GetApRefForMeleeAttack";
    *valid = true;
    auto ch = player(a) ? a : player(b) ? b : nullptr;
    *attachment = resolve(at<Handle>(probe, 0x200));
    BoundFrame first, second;
    if (a) {
        first = frame(a);
        if (b && resolve(at<Handle>(probe, 0x10)) == b) first.sub_0a7c000(probe->field_00);
    }
    if (b) {
        second = frame(b);
        if (a && resolve(at<Handle>(probe, 0x10)) == a) second.sub_0a7c000(probe->field_00);
    }
    auto align = [&](float weight) { sub_05e7f10(start, rec, a, b, &first, &second, mirror, weight); };
    if (sub_05ee100(id(rec))) {
        align(.5f);
        *end = *start;
        return;
    }
    uint8_t kind = rec[14];
    switch (kind) {
    case 0:
    case 1:
        if (!b) align(0);
        else if (!a) {
            *start = second;
            start->sub_0a7c0a0(sub_0c6e0b0(*dir));
        } else {
            orient(*start, second, first, kind == 1);
            start->sub_0a7c150(first);
        }
        *end = *start;
        break;
    case 2:
        if (a && b) orient(*start, first, second, false);
        else if (a) {
            *start = first;
            start->sub_0a7c0a0(sub_0c6e0b0(*dir));
        }
        *end = *start;
        break;
    case 3:
        *start = *sub_044cfb0(ch);
        *end = *sub_044cfb0(ch);
        break;
    case 6: case 7: case 8: case 9:
    case 10: case 11: case 12: case 13: {
        static const char* const checks[] = {
            "probeResults.m_againstLowCover || probeResults.m_againstHighWall",
            "probeResults.m_againstLowCoverLeft || probeResults.m_againstHighWallLeft",
            "probeResults.m_againstLowCoverRight || probeResults.m_againstHighWallRight",
            "probeResults.m_againstLowCoverLong || probeResults.m_againstHighWallLong"
        };
        static const int lines[] = {0x55f, 0x5ba, 0x572, 0x584, 0x596, 0x5a8, 0x5e6, 0x5d6};
        static const int indices[] = {0, 0, 1, 2, 1, 2, 3, 3};
        int slot = indices[kind - 6];
        uint16_t bits = at<uint16_t>(probe, 0x390);
        bool hit = bits & (0xc << (2 * slot));
        RECON_ASSERTF(hit, checks[slot], file, fn, lines[kind - 6],
                      "Melee attack: '%s' using an env apRef without checking the probes!\n", "");
        auto& wall = at<BoundFrame>(probe, 0x20 + slot * 0x60);
        if (kind == 7) {
            if (!hit) {
                sub_0776d40(&g_1642b90, "Attack move: %s wants a wall ap ref when the probes didn't hit a wall!\n", "");
                align(.5f);
                return;
            }
            *start = wall;
            *end = wall;
        } else {
            align(kind == 6 ? 1 : .5f);
            if (kind < 10) {
                *end = wall;
                if (kind == 6) end->sub_0a7c150(*start);
            } else {
                placeAgainstWall(*end, wall, probe->field_1a0[slot]);
                if (kind == 12) end->sub_0a7c0a0(start->GetLocatorWs().m_rot);
            }
        }
        *attachment = resolve(at<Handle>(probe, 0x200 + 16 * slot));
        at<uint64_t>(aux, 0) = at<uint64_t>(probe, 0x360 + slot * 8);
        if (!slot) at<bool>(aux, 8) = (bits >> 10) & 1;
        Locator loc = end->GetLocatorWs(), adjusted;
        *valid = sub_05e3640(&loc, rec, probe, a, b, other, &adjusted,
                            slot ? nullptr : probe, slot ? nullptr : aux);
        if (*valid) {
            end->SetLocatorWs(adjusted);
            if (kind == 7 || kind == 13) start->SetLocatorWs(adjusted);
        }
        break;
    }
    case 14:
        if (old) {
            *start = at<BoundFrame>(old, 0x1c0);
            *end = at<BoundFrame>(old, 0x1c0);
            at<bool>(aux, 8) = at<bool>(old, 0x3c0);
            at<uint64_t>(aux, 0) = at<uint64_t>(old, 0x3b8);
        } else if (extra) {
            *start = at<BoundFrame>(extra, 0x30);
            *end = at<BoundFrame>(extra, 0x30);
            at<bool>(aux, 8) = at<bool>(extra, 0x98);
            at<uint64_t>(aux, 0) = at<uint64_t>(extra, 0x90);
        } else {
            sub_0776d40(&g_1642b90, "Melee error!\nUsing melee ap-ref-type use-prev-atk when there is no previous attack in move %s\n", "");
            align(.5f);
            *end = *start;
        }
        if (sub_05e3630(rec) && !at<bool>(aux, 8)) *valid = false;
        break;
    case 15: case 16: case 17:
        align(kind == 16 ? 1 : kind == 17 ? 0 : .5f);
        *end = *start;
        break;
    case 18:
        if (old) {
            *start = at<BoundFrame>(old, 0x100);
            *end = at<BoundFrame>(old, 0x1c0);
        } else {
            sub_09ce530(sub_09fad80(sub_07dcc00(a)), start);
            *end = *start;
        }
        break;
    case 19:
        RECON_ASSERT(b, "pDefender", file, fn, 0x607);
        sub_09ce530(sub_09fad80(sub_07dcc00(b)), start);
        *end = *start;
        break;
    case 20:
        if (pose) {
            *start = at<BoundFrame>(pose, 0);
            *end = *start;
        }
        break;
    case 21:
        *start = ch ? *sub_044cfb0(ch) : b ? second : first;
        *end = *start;
        break;
    case 22:
        if (a) {
            *start = first;
            start->sub_0a7c0a0(sub_0c6e0b0(*dir));
        }
        *end = *start;
        break;
    case 23:
        if (a && b) {
            RECON_ASSERT(!move(rec, 1), "pAttack->m_defenderInfo == NULL", file, fn, 0x4ef);
            align(0);
            auto origin = frame(a).GetLocatorWs();
            auto predicted = start->GetLocatorWs().m_pos.m;
            auto actual = frame(b).GetLocatorWs().m_pos.m;
            auto delta = yaw(facing(predicted - origin.m_pos.m), facing(actual - origin.m_pos.m));
            auto turned = origin;
            turned.m_rot = UnkQ_Mul(origin.m_rot.m, delta);
            Locator loc = combine(turned, relative(origin, start->GetLocatorWs()));
            loc.m_rot.m *= UnkV_RsqrtNR(UnkV_Dot4(loc.m_rot.m, loc.m_rot.m));
            start->SetLocatorWs(loc);
            orient(*end, second, first, false);
            end->sub_0a7c150(first);
            if (rec[0x18] & 8) *start = *end;
        } else if (b) {
            *start = second;
            start->sub_0a7c0a0(sub_0c6e0b0(*dir));
            *end = *start;
        } else if (a) {
            align(0);
            *end = *start;
        }
        break;
    case 24: case 25: case 26: case 27: {
        static const float degrees[4] = {0, 90, -90, 180};
        *start = second;
        start->sub_0a7c000(frame(b).GetLocatorWs().m_pos);
        auto rotation = start->GetLocatorWs().m_rot.m;
        float half = degrees[kind - 24] * .01745329238f * .5f;
        start->sub_0a7c0a0(UnkQ_Mul(rotation, _mm_set_ps(cosf(half), 0, sinf(half), 0)));
        *end = *start;
        break;
    }
    case 28: case 29:
        if (!ch) *start = b ? second : first;
        else {
            auto horse = (Process*)sub_04af130(ch);
            if (kind == 28) *start = frame(horse);
            else *start = BoundFrame(sub_0667200(horse, 0), Unk_Binding());
        }
        *end = *start;
        break;
    default:
        RECON_ASSERT_FAIL("false && \"ap ref type not implemented\"", file, fn, "", 0x64a);
    }
}
