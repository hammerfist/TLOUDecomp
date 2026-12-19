// TU 588. [N] ProcessMeleeAction. Reconstructed by player10.
// Offsets verified from the 0x5d27d0 spawn and 0x5d2440 factory. [I] Roles
// for the three animation controls follow the +0x230/+0x238/+0x240 getters.
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/ndlib-io.h"
#include <float.h>
#include <math.h>

using Control = Unk_14c4430;
using Handle = Unk_ProcessHandle;
static const char file[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/process-melee-action.cpp";
extern uint8_t g_15d5d40[];
extern Unk_StateRecord g_15f8a80;
extern Unk_TypeRecord g_15f8aa8;
extern const uintptr_t vt_14c5328[], vt_14c54e8[];
Process* sub_03aded0(Process*);
void* LookupPointerOrDefault(uint32_t, void*);
int sub_04b9630(Process*, Unk_ProcessSpawnInfo*) __asm__("_ZN23ProcessCharacterSyncNew5vf_68EP20Unk_ProcessSpawnInfo");
void sub_04b9c80(Process*) __asm__("_ZN23ProcessCharacterSyncNew6vf_158Ev");
void* operator new(size_t);
void operator delete(void*) noexcept;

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
static inline Process* resolve(Handle& h) { return Unk_ProcessFromHandle(h); }
static inline Control*& ctrl(void* p, int i) { return at<Control*>(p, 0x230 + 8*i); }
static inline Process* actor(void* p, int i)
{
    Control* c = ctrl(p, i);
    return c ? c->vf_60() : nullptr;
}

static inline bool player(Process* p) { return p && at<uint32_t>(p, 0x30) == 0xa5a63e9b; }
static inline bool npc(Process* p) { return p && Unk_TypeRecordIsA(at<void*>(p, 0x38), g_156feb0); }
static inline float roundTime(float f) { return floorf(f * 100 + .5f) / 100; }
static inline float unpack(int16_t h)
{
    const uint32_t m = h & 0x7fff;
    const uint32_t mant = m ? (m << 13) + 0x38000000 : 0;
    const uint32_t inf = m > 0x7bff ? 0x7f800000 : 0;
    const uint32_t bits = ((uint32_t)h << 16 & 0x80000000u) | inf | mant;
    float f;
    __builtin_memcpy(&f, &bits, sizeof(f));
    return f;
}

// @func 0x005d22e0
float sub_05d22e0(float f) { return roundTime(f); }

// @func 0x005d2300
float sub_05d2300(void* p) { return at<float>(p, 0x74) * at<float>(g_15f8988, 4); }

// @func 0x005d2320
float sub_05d2320(float f) { return roundTime(f); }

// File-local view of the flag byte +4 of a frame range (start half at +0, end half at +2).
// Bits 0..3 are tested one at a time [V 0x5d2343, 0x5d2394, 0x5d23c3]; the byte is read with
// mov al, as a bit-field unit is.  Names INFERRED from the getters below; bits 4..7 UNRESOLVED.
struct RangeFlags
{
    uint8_t hasEnd : 1;
    uint8_t hasStart : 1;
    uint8_t endRelative : 1;
    uint8_t startRelative : 1;
    uint8_t rest : 4;
};

// @func 0x005d2340
float sub_05d2340(void* p, float f)
{
    const RangeFlags flags = at<RangeFlags>(p, 4);
    float start = flags.hasStart ? unpack(at<int16_t>(p, 0)) : -FLT_MAX;
    return roundTime(flags.startRelative ? f - start : start);
}

// @func 0x005d23c0
float sub_05d23c0(void* p, float f)
{
    const RangeFlags flags = at<RangeFlags>(p, 4);
    float end = flags.hasEnd ? unpack(at<int16_t>(p, 2)) : FLT_MAX;
    return roundTime(flags.endRelative ? f - end : end);
}

// @func 0x005d2770
void sub_05d2770(uint8_t* p)
{
    uint8_t value = 0;
    sub_0bcb980(p + 0x42, &value);
}

// @func 0x005d2790
float sub_05d2790()
{
    struct Clock { int time; uint8_t pad[0x44]; };
    int slot = at<uint8_t>(g_1524a70.field_10, 0x32) ? 7 : 1;
    return (&at<Clock>(g_1524a70.field_18, 0x58))[slot].time / 300.f;
}

// @func 0x005d4110
const uint8_t* sub_05d4110(Process* p)
{
    auto attack = (const uint8_t*)LookupPointerOrDefault(at<uint32_t>(p, 0x228), nullptr);
    RECON_ASSERTF(attack, "pAttack != NULL", file, "GetMeleeAttack", 386, "Missing attack '%s'", "");
    return attack;
}

// @func 0x005d41a0
Process* sub_05d41a0(Process* p)
{
    for (int i = 0; i < 3; ++i) {
        auto a = actor(p, i);
        if (player(a)) return a;
    }
    return nullptr;
}

// @func 0x005d4220
bool sub_05d4220(void* p) { return at<int>(p, 0) != 0; }

// @func 0x005d4230
uint64_t sub_05d4230(Process* p)
{
    auto tracker = GetMeNetPlayerTracker(g_15d5d40, 0);
    // INFERRED: the key is built as two 32-bit halves in memory (tracker index low, process id
    // high), which gives the original's load order.
    uint32_t halves[2];
    halves[0] = call<uint32_t>(tracker, 0);
    halves[1] = at<uint32_t>(p, 0x8c);
    uint64_t key;
    __builtin_memcpy(&key, halves, sizeof(key));
    return key;
}

// @func 0x005d4620
int sub_05d4620(Process* p, Unk_ProcessSpawnInfo* info)
{
    int result = sub_04b9630(p, info);
    for (int i = 0; i < 3; ++i)
        if (Control* c = ctrl(p, i)) c->vf_18();
    return result;
}

// @func 0x005d4800
void sub_05d4800(Process* p)
{
    sub_0bcac50(addr(g_156a480, 0x90), p);
    sub_0bcac50(addr(g_156a480, 0x48), p);
}

// @func 0x005d4760
void sub_05d4760(Process* p)
{
    for (int i = 0; i < 3; ++i) {
        if (Control* c = ctrl(p, i)) {
            delete c;
            ctrl(p, i) = nullptr;
        }
    }
    sub_05d4800(p);
    sub_04b9c80(p);
}

// @func 0x005d4840
bool sub_05d4840(Process* p, Character* other)
{
    // Q14: the last slot's compare is the result (sete in the original), the first two return early.
    for (int i = 0; i < 2; ++i)
        if (ctrl(p, i) && ctrl(p, i)->vf_60() == (Process*)other) return true;
    return ctrl(p, 2) && ctrl(p, 2)->vf_60() == (Process*)other;
}

// @func 0x005d51a0
Character* sub_05d51a0(void* p) { return (Character*)actor(p, 2); }

// @func 0x005d51c0
Character* sub_05d51c0(void* p) { return (Character*)actor(p, 0); }

// @func 0x005d51e0
Character* sub_05d51e0(void* p) { return (Character*)actor(p, 1); }

// @func 0x005e17c0
Control* sub_05e17c0(void* p, Process* other)
{
    if (actor(p, 0) == other) return ctrl(p, 0);
    if (actor(p, 1) == other) return ctrl(p, 1);
    if (actor(p, 2) == other) return ctrl(p, 2);
    return nullptr;
}

// @func 0x005d5200
void sub_05d5200(Process* p, Process* other)
{
    if (auto c = sub_05e17c0(p, other)) c->vf_38();
}

// @func 0x005d5290
void* sub_05d5290(Process* p, Character* other) { return sub_05e17c0(p, (Process*)other); }

// @func 0x005d5310
void sub_05d5310() {} // [V] single ret

// @func 0x005d5320
Process* sub_05d5320(Process* p)
{
    auto a = resolve(at<Handle>(p, 0x248));
    return player(a) ? a : nullptr;
}

// @func 0x005d53b0
Process* sub_05d53b0(Process* p)
{
    for (int i = 0; i < 2; ++i) {
        auto a = actor(p, i);
        if (npc(a)) return a;
    }
    return nullptr;
}

// @func 0x005d5440
Process* sub_05d5440(Process* p)
{
    auto a = resolve(at<Handle>(p, 0x248));
    return npc(a) ? a : nullptr;
}

// @func 0x005d54f0
Process* sub_05d54f0(Process* p)
{
    if (ctrl(p, 0))
        if (auto a = sub_03aded0(actor(p, 0))) return a;
    return ctrl(p, 1) ? sub_03aded0(actor(p, 1)) : nullptr;
}

// @func 0x005d5550
Process* sub_05d5550(Process* p) { return sub_03aded0(resolve(at<Handle>(p, 0x248))); }

// @func 0x005d55e0
Handle sub_05d55e0(Process* p) { return ctrl(p, 0) ? ctrl(p, 0)->vf_58() : Handle{}; }

// @func 0x005d5600
Handle sub_05d5600(Process* p) { return ctrl(p, 1) ? ctrl(p, 1)->vf_58() : Handle{}; }

// @func 0x005d5620
Control* sub_05d5620(Process* p)
{
    if (player(actor(p, 0))) return ctrl(p, 0);
    if (player(actor(p, 1))) return ctrl(p, 1);
    if (player(actor(p, 2))) return ctrl(p, 2);
    return nullptr;
}

// @func 0x005d56c0
Control* sub_05d56c0(Process* p)
{
    if (npc(actor(p, 0))) return ctrl(p, 0);
    if (npc(actor(p, 1))) return ctrl(p, 1);
    if (npc(actor(p, 2))) return ctrl(p, 2);
    return nullptr;
}

// @func 0x005d57b0
bool sub_05d57b0(Process* p) { return at<uint8_t>(p, 0x290) & 4; }

// @func 0x005d5d80
bool sub_05d5d80(uint32_t id)
{
    id -= 3;
    return id <= 52 && ((0x100000000010a3ULL >> id) & 1);
}

// @func 0x005d62f0
Control* sub_05d62f0(Process* p)
{
    auto c = ctrl(p, 0);
    return c && c->vf_60() ? c : ctrl(p, 1);
}

// @func 0x005deac0
uint32_t sub_05deac0(uint32_t level)
{
    return uint32_t(exp2f(float(level - 1)) * 60 / 7 + 1);
}

// @func 0x005e00a0
bool sub_05e00a0(void* p)
{
    auto data = at<uint8_t*>(p, 0);
    // Q14: Match the branch order at the return.
    if (data && data[4] == 10 && !at<uint16_t>(data, 0)) return true;
    return false;
}

// @func 0x005e0ef0
void sub_05e0ef0() {} // [V] single ret

// @func 0x005e1100
Unk_ProcessStateObj* sub_05e1100(const Unk_StateRecord* p, void*)
{
    void* state = operator new(0x18);
    at<const uintptr_t*>(state, 0) = vt_14c54e8 + 2;
    at<const Unk_StateRecord*>(state, 0x10) = p;
    return (Unk_ProcessStateObj*)state;
}

// @func 0x005e1130
bool sub_05e1130(Process* p) { return sub_0a802a0(p, &g_15f8a80); }

// @func 0x005e1730
bool sub_05e1730(Process* p, Character* a)
{
    auto c = sub_05e17c0(p, (Process*)a);
    return c && c->vf_a8();
}

// @func 0x005e18c0
bool sub_05e18c0(Process* p) { return at<uint8_t>(p, 0x290) >> 7; }

// @func 0x005e2e90
int sub_05e2e90(Process* p)
{
    // Q14: Accumulate the three occupancy flags in slot order.
    int count = ctrl(p, 0) != nullptr;
    for (int i = 1; i < 3; ++i)
        if (ctrl(p, i)) ++count;
    return count;
}

// @func 0x005e2ff0
void sub_05e2ff0(void* p) { at<uint64_t>(p, 0) = 0; }

// @func 0x005e3000
void sub_05e3000(uint32_t* p, uint32_t a, uint32_t b) { p[0] = a; p[1] = b; }

// @func 0x005e3010
bool sub_05e3010(const uint32_t* a, const uint32_t* b)
{
    return a[0] && a[0] == b[0] && a[1] == b[1];
}

// @func 0x005e3030
void* sub_05e3030(void* p) { return sub_0bebbc0(&g_15f8aa8, p, nullptr); }

// @func 0x005e3050
void* sub_05e3050(void* p) { return sub_0bebbc0(&g_15f8aa8, p, nullptr); }

// @func 0x005e3250
void* sub_05e3250(void* p)
{
    return p && Unk_TypeRecordIsA(at<void*>(p, 8), &g_15f8aa8) ? p : nullptr;
}

// @func 0x005e3330
const void* sub_05e3330() { return &g_15f8aa8; }

// @func 0x005e3340
void* sub_05e3340(void* p)
{
    void* result = nullptr;
    if (p && Unk_TypeRecordIsA(at<void*>(p, 8), &g_15f8aa8))
        result = p;
    return result;
}

// @func 0x005e3380
void sub_05e3380(Process* p)
{
    at<const uintptr_t*>(p, 0) = vt_14c5328 + 2;
    sub_0927c10((Unk_CastJob*)addr(p, 0x2a0));
    p->Process::~Process();
}

// @func 0x005e33c0
void sub_05e33c0(Process* p)
{
    sub_05e3380(p);
    operator delete(p);
}

// @func 0x005e3400
void sub_05e3400(Unk_ProcessStateObj* p) { p->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x005e3410
void sub_05e3410(Unk_ProcessStateObj* p)
{
    sub_05e3400(p);
    operator delete(p);
}

// @func 0x005e3430
bool sub_05e3430(uint8_t* p, uint8_t* args)
{
    if (args[0x28] & 1) return p[8];
    if (args[0x28] & 2) return p[9];
    return true;
}

#include "unk/ndphys.h"
#include "unk/msg.h"

class ProcessCharacterSyncNew;
void sub_04b9c70(ProcessCharacterSyncNew*, Process*);
void sub_04b9de0(Process*) __asm__("_ZN23ProcessCharacterSyncNew6vf_188Ev");
Character* GetPlayer(int);
inline void* operator new(size_t, void* p) { return p; }
static inline void clear(Handle& h) { h.m_pRec = nullptr; h.m_id = 0; }

// @func 0x005d2440
void* sub_05d2440(void*, void* mem)
{
    if (!mem) mem = operator new(0x780);
    Process* p = new (mem) Process;
    at<const uintptr_t*>(p, 0) = vt_14c5328 + 2;
    for (int i = 0; i < 3; ++i) clear(at<Handle>(p, 0xc8 + 16*i));
    for (int i = 0; i < 3; ++i) new (addr(p, 0x100 + 0x60*i)) BoundFrame;
    at<uint8_t>(p, 0x224) = at<uint8_t>(p, 0x225) = 0;
    at<int>(p, 0x228) = 0;
    for (int i = 0; i < 3; ++i) ctrl(p, i) = nullptr;
    for (int i = 0; i < 4; ++i) clear(at<Handle>(p, 0x248 + 16*i));
    sub_0936f00((Unk_CastJob*)addr(p, 0x2a0));
    at<int>(p, 0x374) = 0;
    at<uint8_t>(p, 0x390) = 0;
    __builtin_memset(addr(p, 0x3a0), 0, 0x20);
    at<uint8_t>(p, 0x3c0) = 0;
    new (addr(p, 0x3d0)) Unk_MeleeProbeResult;
    return p;
}

// @func 0x005d26b0
bool sub_05d26b0(Process* p, BoundFrame* ref, float radius)
{
    if (!p) return false;
    __m128 pos = at<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos.m;
    __m128 d = pos - ref->GetLocatorWs().m_pos.m;
    __m128 sq = d * d;
    return radius > UnkV_SafeSqrt(_mm_set1_ps(sq[0] + sq[2]))[0];
}

// @func 0x005d4670
void sub_05d4670(Process* p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (int i = 0; i < 3; ++i) {
        auto& c = ctrl(p, i);
        if (!c) continue;
        c->vf_98(delta, lo, hi);
        uintptr_t ref = uintptr_t(c);
        if (ref && ref >= lo && ref < hi) c = (Control*)(ref + delta);
    }
    p->Process::vf_10(delta, lo, hi);
}

// @func 0x005d48b0
void sub_05d48b0(Process* p)
{
    sub_04b9de0(p);
    for (int i = 0; i < 3; ++i)
        if (Control* c = ctrl(p, i)) c->UpdateMovement();
    if (ctrl(p, 0) && *at<uint8_t*>(sub_05d4110(p), 0x20) == 4)
        ctrl(p, 0)->sub_05b3870();
}

// @func 0x005d5ab0
void sub_05d5ab0(BoundFrame* ref)
{
    auto rot = ref->GetLocatorWs().m_rot;
    if (sub_0c6e5d0(rot)) return;
    __m128 q = ref->GetLocatorWs().m_rot.m;
    ref->sub_0a7c0a0(Unk_Vec4(q * UnkV_RsqrtNR(UnkV_Dot4(q, q))));
}

// @func 0x005df540
bool sub_05df540(Process* p)
{
    auto job = (Unk_CastJob*)addr(p, 0x2a0);
    if (!sub_0937210(job)) return false;
    sub_0927f80(job);
    return sub_09377f0(job, 0) != 0;
}

struct Unk_Action598;

// @func 0x005dfc70
void sub_05dfc70(Unk_Action598* params)
{
    Unk_SpawnInfo_14ed1f0 info(0x1aaee48a, g_1769bb0.field_e8, nullptr, params);
    sub_0a80bb0(&info, nullptr);
}

// @func 0x005e00c0
uint64_t sub_05e00c0(Process* p, void* arg)
{
    if (!sub_05e00a0(arg)) return 0;
    Control* c = at<uint8_t>(arg, 8) & 2 ? ctrl(p, 1) : sub_05d62f0(p);
    if (!c) return 0;
    float t = c->vf_48();
    float rate = c->vf_88() * 30;
    float offset = t + GetProcessDeltaTime() * rate - c->sub_05b3490();
    uint32_t bits;
    __builtin_memcpy(&bits, &offset, sizeof(bits));
    return 0x100000000ULL | bits;
}

// @func 0x005e01a0
bool sub_05e01a0(Process* p, int kind)
{
    auto rec = sub_05d4110(p);
    if (!rec) return false;
    auto list = at<void*>(rec, 0x40);
    if (!list) return false;
    for (uint32_t i = 0; i < at<uint32_t>(list, 8); ++i) {
        auto event = at<uint8_t**>(list, 0)[i];
        if (at<uint32_t>(event, -4) == 0x9a6c91db && event[0x38] == uint8_t(kind)) return true;
    }
    return false;
}

// @func 0x005e0270
float sub_05e0270(Process* p)
{
    auto c = sub_05d5620(p);
    if (!c) return -1;
    float rate = c->vf_88();
    return rate / sub_05d2300((void*)sub_05d4110(p));
}
static inline float saturate(float t) { return t > 0 ? (t < 1 ? t : 1) : 0; }

// @func 0x005e0670
float sub_05e0670(float base, float weight)
{
    auto ch = GetPlayer(0);
    if (!ch) return base;
    auto p = call<Process*>(ch, 0x7f8);
    if (!p) return base;
    float t = sub_05e0270(p);
    float amount = saturate(t < 0 ? -0.249999985f : (t - .8f) / -.8f);
    return (1 - weight) * base + (base + amount * 25) * weight;
}

// @func 0x005e0730
void sub_05e0730(Process* p)
{
    for (int i = 0; i < 3; ++i) {
        Control* c = ctrl(p, i);
        if (c && !c->vf_b0()) {
            c->vf_e8();
            if (Process* a = c->vf_60()) sub_04b9c70((ProcessCharacterSyncNew*)p, a);
        }
    }
}

// @func 0x005e0810
void sub_05e0810(Process* p)
{
    for (int i = 0; i < 3; ++i)
        if (Control* c = ctrl(p, i)) c->vf_b8();
}

// @func 0x005e1670
float sub_05e1670(Process* p, Process* a)
{
    if (!a) return -1;
    Control* c;
    if (actor(p, 0) == a) c = ctrl(p, 0);
    else if (actor(p, 1) == a) c = ctrl(p, 1);
    else return -1;
    float t = c->vf_50();
    float remaining = c->vf_48() / -30 + t;
    return remaining / c->vf_88();
}

Handle g_15f8978;
void sub_05d6330(Process*, void*, bool, float, float);

// @func 0x005e18d0
void sub_05e18d0(void* event)
{
    if (Process* p = resolve(g_15f8978)) sub_05d6330(p, event, false, 0, 0);
}

// @func 0x005e1970
void sub_05e1970()
{
    if (Process* p = resolve(g_15f8978)) at<bool>(p, 0x225) = true;
}

void* sub_05df7e0(Process*, uint32_t, void*);

// @func 0x005e2dc0
bool sub_05e2dc0(Process* p, Process* a)
{
    return !at<bool>(p, 0x226) && resolve(at<Handle>(p, 0x248)) == a && sub_05df7e0(p, 0x303de816, nullptr);
}

// @func 0x005e2ec0
bool sub_05e2ec0(void* p, Process* a)
{
    auto first = actor(p, 0);
    auto second = actor(p, 1);
    auto third = actor(p, 2);
    if (a != first && a != second && a != third) return false;
    auto flags = at<uint64_t>(sub_05d4110((Process*)p), 0x18);
    return (flags & 0x40000) || (a == second && (flags & 0x10000000))
        || (a == first && (flags & 0x8000000));
}

static inline void copyHandle(Handle& dst, const Handle& src)
{
    dst.m_pRec = src.m_pRec;
    dst.m_id = src.m_id;
}

// @func 0x005e3070
void sub_05e3070(Process* p, ProcessSnapshot* snapshot)
{
    RECON_ASSERT(snapshot, "pSnapshot", file, "RefreshSnapshot", 0xe57);
    p->Process::RefreshSnapshot(snapshot);
    void* out = sub_05e3250(snapshot);
    copyHandle(at<Handle>(out, 0x58), sub_05d55e0(p));
    copyHandle(at<Handle>(out, 0x68), sub_05d5600(p));
    copyHandle(at<Handle>(out, 0x78), at<Handle>(p, 0x248));
    copyHandle(at<Handle>(out, 0x88), at<Handle>(p, 0x258));
    auto flags = at<uint64_t>(sub_05d4110(p), 0x18);
    auto& bits = at<uint8_t>(out, 0xa0);
    bits = (bits & ~1) | ((flags >> 14) & 1);
    at<int>(out, 0x98) = at<int>(p, 0x228);
    at<int>(out, 0x9c) = at<int>(p, 0x3c8);
}

extern const uintptr_t vt_14c5548[];

// @func 0x005e3290
void* sub_05e3290(void* owner, void* mem)
{
    if (!mem) mem = operator new(0xa8);
    new (mem) ProcessSnapshot((Process*)owner, StringToStringId("ProcessMeleeActionSnapshot", true));
    at<const uintptr_t*>(mem, 0) = vt_14c5548 + 2;
    for (int i = 0; i < 4; ++i) clear(at<Handle>(mem, 0x58 + i*16));
    return mem;
}

uint32_t g_15f8970;
uint8_t g_15f8988[0x68];
Unk_TypeRecord g_15f89f0, g_15f8aa8;
Unk_StateRecord g_15f8a80;

// @func 0x005e3450 sym=_Z11sub_05e3450v
__attribute__((constructor)) void sub_05e3450()
{
    static const char name[] = "ProcessMeleeAction";
    static const char snapshot[] = "ProcessMeleeActionSnapshot";
    g_15f8970 = 0;
    clear(g_15f8978);
    auto id = StringToStringId(name, true);
    sub_0beb8e0(&g_15f89f0, (void*)name, id, sub_05d2440, 0x10000, StringToStringId("ProcessCharacterSyncNew", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f89f0, g_1520448);
    auto cfg = g_15f8988;
    at<float>(cfg, 0) = .4f;
    at<float>(cfg, 4) = 1;
    at<int>(cfg, 8) = 20;
    cfg[12] = 0;
    at<float>(cfg, 0x10) = .25f;
    cfg[0x14] = 1;
    cfg[0x15] = 0;
    cfg[0x16] = 1;
    __builtin_memset(cfg + 0x17, 0, 4);
    at<float>(cfg, 0x1c) = 5;
    at<int>(cfg, 0x20) = 0;
    at<int>(cfg, 0x24) = 3;
    cfg[0x28] = cfg[0x29] = cfg[0x2a] = 0;
    cfg[0x2c] = 1;
    cfg[0x2d] = 0;
    at<int>(cfg, 0x30) = 0;
    at<uint16_t>(cfg, 0x34) = 0x100;
    __builtin_memset(cfg + 0x36, 0, 9);
    __builtin_memset(cfg + 0x41, 0, 4);
    __builtin_memset(cfg + 0x48, 0, 16);
    at<int>(cfg, 0x58) = -1;
    cfg[0x5c] = 0;
    at<int>(cfg, 0x60) = 0;
    at<uint16_t>(cfg, 0x64) = 1;
    sub_001b9a0(&g_15f8a80, name, "Active", sub_05e1100, StringToStringId("Active", true), 4);
    id = StringToStringId(snapshot, true);
    sub_0beb8e0(&g_15f8aa8, (void*)snapshot, id, sub_05e3290, 0xa8, StringToStringId("ProcessSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f8aa8, g_1520448);
}

#include "unk/melee-script.h"
#include "unk/spline.h"

// @func 0x005e03e0
Locator sub_05e03e0(const Locator& in, float weight)
{
    auto ch = GetPlayer(0);
    if (!ch) return in;
    auto p = call<Process*>(ch, 0x7f8);
    if (!p) return in;
    float t = sub_05e0270(p);
    float amount = saturate(t < 0 ? -0.249999985f : (t - .8f) / -.8f);
    float angle = 25 * amount * .01745329238f;
    alignas(16) uint8_t ref[0x60];
    auto getRef = (void(*)(void*, Character*, uint32_t))at<const uintptr_t*>(ch, 0)[0x258/8];
    getRef(ref, ch, 0xb7483642);
    __m128 d = at<__m128>(ref, 0) - in.m_pos.m;
    __m128 length = UnkV_SafeSqrt(UnkV_Dot4(d, d));
    __m128 tangent = _mm_set1_ps(tanf((angle + 1.308996916f) * .5f));
    __m128 inv = _mm_rcp_ps(tangent);
    inv += inv * (_mm_set1_ps(1) - inv * tangent);
    __m128 z = UnkQ_Rotate(in.m_rot.m, _mm_set_ps(0, 1, 0, 0));
    __m128 target = in.m_pos.m + z * (length - inv * (length * _mm_set1_ps(.767326951f)));
    __m128 w = _mm_set1_ps(weight);
    return Locator(in.m_pos.m + (target - in.m_pos.m) * w, sub_0cd19b0(in.m_rot, in.m_rot, w).m);
}

struct Unk_Events588
{
    uint8_t** entries;
    uint32_t count;
};

float sub_05e1440(const Unk_05f0b40*, void*);

// @func 0x005e1140
float sub_05e1140(const uint8_t* rec, void* anim, float time)
{
    if (!rec) return -1;
    auto move = at<void*>(rec, 0x20);
    auto events = at<Unk_Events588*>(rec, 0x40);
    if (!move || !events) return -1;
    auto entry = sub_09f99e0(anim, at<uint32_t>(move, 8));
    if (!entry) return -1;
    float frames = sub_09dc500(entry) * 30;
    float now = time > 0 ? time : 0;
    float best = 10000;
    bool found = false;
    for (uint32_t i = 0; i < events->count; ++i) {
        auto event = events->entries[i];
        uint32_t type = at<uint32_t>(event, -4);
        if (type != 0xb2a07891 && (type != 0x9a6c91db || event[0x38] != 9)) continue;
        auto range = at<uint8_t*>(event, 0);
        if ((range[4] & 1) && now >= sub_05d23c0(range, frames)) continue;
        float start = now;
        if (range[4] & 2) {
            if (sub_05d2340(range, frames) > frames) continue;
            float frame = unpack(at<int16_t>(range, 0));
            start = frame > now ? frame : now;
        }
        float wait = (start - now) / sub_05d2300((void*)rec) / 30;
        if (type == 0xb2a07891) {
            float child = sub_05e1440(at<Unk_05f0b40*>(event, 0x10), anim);
            if (!(child > 0)) continue;
            wait += child;
        }
        if (wait < best) best = wait;
        found = true;
    }
    return found ? best : -1;
}

// @func 0x005e1440
float sub_05e1440(const Unk_05f0b40* root, void* anim)
{
    if (!root) return -1;
    Unk_011c3f0 it;
    it.depth = 0;
    it.field_c8 = nullptr;
    auto& first = it.frames[0];
    first = {root, root->ids->data, root->children->data};
    if (!root->ids->count && root->children->count) sub_011c3f0(&it, false);
    float best = 10000;
    bool found = false;
    while (first.id != root->ids->data + root->ids->count ||
           first.child != root->children->data + root->children->count) {
        auto id = *it.frames[it.depth].id;
        auto rec = (const uint8_t*)LookupPointerOrDefault(id, nullptr);
        if (rec) {
            float t = sub_05e1140(rec, anim, -1);
            if (t > 0) {
                if (t < best) best = t;
                found = true;
            }
        }
        sub_011c3f0(&it, true);
    }
    return found ? best : -1;
}

// @func 0x005e1590
float sub_05e1590(Process* p)
{
    auto a = actor(p, 0);
    if (!a) return -1;
    auto rec = sub_05d4110(p);
    auto anim = sub_07dcc00(a);
    return sub_05e1140(rec, anim, ctrl(p, 0)->vf_48());
}

// @func 0x005e1840
Unk_Vec4 sub_05e1840(const Unk_Vec4& pos)
{
    auto id = at<uint32_t>(g_15f8988, 0x30);
    auto spline = id ? sub_07824a0(&g_1643670, id, 0) : nullptr;
    if (!spline) return pos;
    float splineParam=sub_0787b80(spline, &pos, -1, nullptr);
    auto param = sub_0786e20(spline,splineParam);
    return sub_0786340(spline, param.m_segment, param.m_t);
}

// @func 0x005e29f0
Locator sub_05e29f0(Process* p)
{
    auto& origin = at<BoundFrame>(p, 0xd0);
    auto anim = call<Process*>(p, 0x7f8) ? sub_07dcc00(p) : nullptr;
    auto layer = anim ? (Unk_AnimStateLayer*)sub_09fade0(anim) : nullptr;
    auto state = layer ? sub_09fbd30(layer) : nullptr;
    if (!state || !(at<uint8_t>(state, 0xfb) & 0x40)) return origin.GetLocatorWs();
    auto entry = state->sub_09b6a30();
    if (!entry) return origin.GetLocatorWs();
    float phase = state->sub_09e2e50();
    auto data = at<void*>(entry, 0x28);
    float step = at<float>(data, 0x24) * at<float>(data, 0x1c) * at<float>(at<void*>(p, 0xb0), 0x18);
    uint32_t skeleton = call<uint32_t>(p, 0x2c0, 0);
    auto base = const_cast<BoundFrame&>(state->sub_09e2d40()).GetLocatorWs();
    Locator loc;
    if (!sub_09dc800(skeleton, entry, &base, 0xeb87513f, &loc, at<uint8_t>(state, 0x12c) & 1,
                     saturate(phase + step))) return origin.GetLocatorWs();
    loc.m_pos.m[1] = loc.m_pos.m[3] = origin.GetLocatorWs().m_pos.m[1];
    return loc;
}

struct Unk_EventList588
{
    uint32_t size, capacity;
    uint8_t** data;
};

// @func 0x005e2ba0
void sub_05e2ba0(const void* rec, void* out, float begin, float end, float frames)
{
    if (!rec) return;
    auto& list = *(Unk_EventList588*)out;
    auto events = at<Unk_Events588*>(rec, 0x40);
    for (uint32_t i = 0; i < events->count; ++i) {
        auto event = events->entries[i];
        auto range = at<uint8_t*>(event, 0);
        if ((range[4] & 1) && begin >= sub_05d23c0(range, frames)) continue;
        if ((range[4] & 2) && sub_05d2340(range, frames) > end) continue;
        RECON_ASSERTF(list.size < list.capacity, "m_size < m_allocSize",
                       "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
                       "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list.size, list.capacity);
        list.data[list.size++] = event;
    }
}

#include "unk/script.h"
#include "unk/leg-ik.h"

struct Unk_Participants588
{
    Process* first;
    Process* second;
    Process* third;
    Unk_Participants588(Process* a, Process* b, Process* c) : first(a), second(b), third(c) {}
    explicit Unk_Participants588(Process* p) : first(actor(p, 0)), second(actor(p, 1)), third(actor(p, 2))
    {
        if (!second) second = resolve(at<Handle>(p, 0x248));
        if (!first) first = resolve(at<Handle>(p, 0x258));
    }
};
static inline uint32_t userId(Process* p) { return p ? at<uint32_t>(p, 0xa8) : 0; }

// @func 0x005d4270
uint64_t sub_05d4270(Process* p, const Unk_ScriptLambda* lambda)
{
    if (!lambda) return 0;
    Unk_Participants588 chars(p);
    ScopedTempAllocator temp("", 0, "");
    auto frame = new (sub_0c81090(0x60, 16)) BoundFrame(at<BoundFrame>(p, 0x100));
    Unk_ScriptValue args[7];
    args[0].m_u64 = uintptr_t(sub_05d4110(p));
    args[1].m_u64 = userId(chars.first);
    args[2].m_u64 = userId(chars.second);
    args[3].m_u64 = userId(chars.third);
    auto& h = at<Handle>(p, 0x268);
    args[4].m_u64 = resolve(h) ? userId(resolve(h)) : 0;
    args[5].m_u64 = uintptr_t(frame);
    args[6].m_u64 = uintptr_t(addr(p, 0x3d0));
    sub_0bbbb80(24);
    auto result = EvalEx(lambda, 7, args);
    sub_0bbbb70();
    return result.m_u64;
}

static inline bool overlaps(uint8_t* range, float from, float to, float duration)
{
    if ((range[4] & 1) && from >= sub_05d23c0(range, duration)) return false;
    if ((range[4] & 2) && sub_05d2340(range, duration) > to) return false;
    return true;
}

// @func 0x005d4d90
void* sub_05d4d90(Process* p, int kind)
{
    auto c = ctrl(p, 0) ? ctrl(p, 0) : ctrl(p, 1);
    if (!c) return nullptr;
    auto rec = sub_05d4110(p);
    if (!rec || !at<void*>(rec, 0x40)) return nullptr;
    auto t = c->sub_05b3510();
    if (__builtin_fabsf(t.y - t.x) < .01f) t.y = t.x - c->vf_88();
    auto other = ctrl(p, 1);
    float duration = other ? other->vf_50() : t.z;
    auto events = at<Unk_Events588*>(rec, 0x40);
    for (uint32_t i = 0; i < events->count; ++i) {
        auto event = events->entries[i];
        if (at<uint32_t>(event, -4) != 0x9a6c91db) continue;
        if ((event[8] & 2) && !other) continue;
        if (!overlaps(at<uint8_t*>(event, 0), t.y, t.x, (event[8] & 2) ? duration : t.z)) continue;
        if (event[0x38] == uint8_t(kind)) return event;
    }
    return nullptr;
}

void sub_05c1dc0(void*, void*, bool) __asm__("_ZN16Unk_MeleeHistory7RestoreEP15Unk_TypedObjectb");
static inline void stop(Process* p, int i)
{
    if (auto c = ctrl(p, i)) c->vf_38();
}

// @func 0x005d49b0
void sub_05d49b0(Process* p, Process* ch)
{
    auto rec = sub_05d4110(p);
    Control* removed = nullptr;
    const Unk_ScriptLambda* callback = nullptr;
    bool first = false, second = false;
    for (int i = 0; i < 3; ++i) {
        if (!ctrl(p, i) || actor(p, i) != ch) continue;
        callback = rec ? at<Unk_ScriptLambda*>(rec, 0x48 + i*8) : nullptr;
        if (i == 0) first = true;
        if (i == 1) {
            second = true;
            auto character = sub_07be670(ch);
            auto& h = at<Handle>(p, 0x248);
            h.m_pRec = character ? at<Unk_ProcessHandleRec*>(character, 0x78) : nullptr;
            h.m_id = character ? at<uint32_t>(character, 0x8c) : 0;
        }
        removed = ctrl(p, i);
        ctrl(p, i) = nullptr;
    }
    sub_05d4270(p, callback);
    if (removed) removed->vf_d0();
    if (sub_0a7dce0(p) == ch) {
        Process* parent = actor(p, 0);
        if (!parent || player(parent)) {
            auto next = actor(p, 1);
            if (next) parent = next;
            if (!next || player(next)) {
                if (auto third = actor(p, 2)) parent = third;
            }
        }
        if (parent) p->ChangeParentProcess(parent);
    }
    auto& flags = at<uint16_t>(p, 0x290);
    flags = (flags & ~0x60) | (first << 5) | (second << 6);
    if ((flags & 4) && at<bool>(removed, 0x120)) {
        if (removed != ctrl(p, 1)) stop(p, 1);
        if (removed != ctrl(p, 0)) stop(p, 0);
        if (removed != ctrl(p, 2)) stop(p, 2);
    } else {
        if ((flags & 4) && first && !sub_05d4d90(p, 0x47)) stop(p, 1);
        if (second && (flags & 4) && !sub_05d4d90(p, 0x48)) stop(p, 0);
        if (actor(p, 2) && !actor(p, 0) && !actor(p, 1)) stop(p, 2);
    }
    if (auto character = sub_07be670(ch))
        if (auto history = call<void*>(character, 0x818))
            sub_05c1dc0(history, character, !(flags & 8));
    if (!at<int>(p, 0xf8)) sub_0a7f5b0(p);
}

void* sub_0a0d160(void*, int) __asm__("_ZN18Unk_JointModifiers11GetModifierEi");

// @func 0x005d5b60
void sub_05d5b60(Process* p, Character* ch)
{
    if (!player((Process*)ch)) return;
    Unk_LegIkHeightsResult heights;
    if (auto other = sub_05d53b0(p)) {
        auto modifier = sub_0a0d160(call<void*>(other, 0x308), 1);
        heights = call<Unk_LegIkHeightsResult>(modifier, 0x88);
    }
    if (auto c = sub_05d5620(p)) {
        auto other = sub_05d53b0(p);
        // [V] the TU 577 slot has additional arguments here.
        call<void>(c, 0x78, &heights, other, actor(p, 2));
    }
}

struct Unk_EventArgs588
{
    void* pack;
    Unk_Participants588 chars;
    Process* self;
    void* field_28;
    bool flag;
    bool field_31;
    uint16_t pad;
    int field_34;
    uint64_t field_38;
};
static_assert(sizeof(Unk_EventArgs588) == 64, "event argument block");
bool sub_05decb0(Process*, uint8_t*, Unk_EventArgs588);

// @func 0x005dc430
void sub_05dc430(Process* p, bool done, uint8_t* event)
{
    if (done) return;
    Unk_Participants588 chars(p);
    sub_05decb0(p, event, {at<void*>(event, 0x10), chars, p, nullptr, bool(event[8] & 4),
                          bool(at<uint8_t>(p, 0x290) & 8), 0, at<int>(p, 0x370), at<uint64_t>(p, 0x3b0)});
}

// @func 0x005dc640
void sub_05dc640(Process* p, bool done, uint8_t* event)
{
    if (done) return;
    auto lambda = at<Unk_ScriptLambda*>(event, 0x28);
    if (!lambda || !int(sub_05d4270(p, lambda)) || !at<void*>(event, 0x10)) return;
    Unk_Participants588 chars(p);
    sub_05decb0(p, event, {at<void*>(event, 0x10), chars, p, nullptr, bool(event[8] & 4), false, 0, 0, 0});
}

static inline bool valid(const Locator& loc)
{
    auto pos = loc.m_pos.m;
    auto rot = loc.m_rot.m;
    for (int i = 0; i < 3; ++i) if (!__builtin_isfinite(pos[i])) return false;
    for (int i = 0; i < 4; ++i) if (!__builtin_isfinite(rot[i])) return false;
    return true;
}

// @func 0x005d57c0
void sub_05d57c0(BoundFrame& ref)
{
    const char* fn = "CheckBoundFrame";
    RECON_ASSERT(valid(ref.GetLocatorWs()), "IsFinite(apReference)", file, fn, 764);
    RECON_ASSERT(valid(*ref.GetParentSpace()), "IsFinite(apReference.GetParentSpace())", file, fn, 765);
    RECON_ASSERT(sub_0c6e5d0(ref.GetParentSpace()->m_rot),
                 "IsNormal(apReference.GetParentSpace().GetRotation())", file, fn, 766);
    RECON_ASSERT(valid(ref.m_loc), "IsFinite(apReference.GetLocatorPs())", file, fn, 767);
    RECON_ASSERT(sub_0c6e5d0(ref.m_loc.m_rot), "IsNormal(apReference.GetRotationPs())", file, fn, 768);
    RECON_ASSERT(valid(ref.GetLocatorWs()), "IsFinite(apReference.GetLocator())", file, fn, 769);
    RECON_ASSERT(sub_0c6e5d0(ref.GetLocatorWs().m_rot), "IsNormal(apReference.GetRotation())", file, fn, 770);
}

// @func 0x005deaf0
bool sub_05deaf0(Process*, Process* a, Process* b, float limitSq, float threshold)
{
    if (!a || !b || a == b) return false;
    if (g_1645f10.sub_07ce520(at<uint8_t>(a, 0x178), at<uint8_t>(b, 0x178))) return false;
    auto& frame = at<BoundFrame>(a, 0xd0);
    auto src = frame.GetLocatorWs().m_pos.m;
    auto d = at<BoundFrame>(b, 0xd0).GetLocatorWs().m_pos.m - src;
    auto n = UnkV_Dot3(d, d);
    if (n[0] > limitSq) return false;
    auto z = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, _mm_set_ps(0, 1, 0, 0));
    auto dir = n[0] > 1.e-30f ? d * UnkV_RsqrtNR(n) : _mm_setzero_ps();
    return !(threshold > UnkV_Dot3(dir, z)[0]);
}

// @func 0x005df580
void sub_05df580(Process* p, void* event, float now, float duration, float power)
{
    auto range = at<void*>(event, 0);
    float start = sub_05d2340(range, duration);
    float end = sub_05d23c0(range, duration);
    if (start < 0) start = 0;
    if (end > duration) end = duration;
    float t = saturate((now - start) / (end - start));
    if (power != 1) t = powf(t, power);
    at<float>(p, 0x220) = t;
    auto& ref = at<BoundFrame>(p, 0x100);
    auto& from = at<BoundFrame>(p, 0x160);
    auto& to = at<BoundFrame>(p, 0x1c0);
    Locator a = from.GetLocatorWs();
    Locator b = to.GetLocatorWs();
    auto w = _mm_set1_ps(at<float>(p, 0x220));
    ref.SetLocatorWs(Locator(a.m_pos.m + w * (b.m_pos.m - a.m_pos.m), sub_0cd19b0(a.m_rot, b.m_rot, w).m));
    sub_05d57c0(ref);
    sub_05d57c0(from);
    sub_05d57c0(to);
    if (sub_05d57b0(p)) {
        if (ctrl(p, 0)) ctrl(p, 0)->vf_70(ref);
        if (ctrl(p, 1)) ctrl(p, 1)->vf_70(ref);
    }
}

// @func 0x005df7e0
void* sub_05df7e0(Process* p, uint32_t type, void* filter)
{
    auto c = ctrl(p, 0) ? ctrl(p, 0) : ctrl(p, 1);
    if (!c) return nullptr;
    auto rec = sub_05d4110(p);
    if (!rec || !at<void*>(rec, 0x40)) return nullptr;
    auto t = c->sub_05b3510();
    if (__builtin_fabsf(t.y - t.x) < .01f) t.y = t.x - c->vf_88();
    auto other = ctrl(p, 1);
    float duration = other ? other->vf_50() : t.z;
    auto events = at<Unk_Events588*>(rec, 0x40);
    for (uint32_t i = 0; i < events->count; ++i) {
        auto event = events->entries[i];
        if (at<uint32_t>(event, -4) != type || ((event[8] & 2) && !other)) continue;
        if (!overlaps(at<uint8_t*>(event, 0), t.y, t.x, (event[8] & 2) ? duration : t.z)) continue;
        if (!filter || call<bool>(filter, 0, event)) return event;
    }
    return nullptr;
}

extern const uintptr_t vt_14c5530[];

// @func 0x005dfce0
void* sub_05dfce0(Process* p, Process* ch)
{
    struct Filter { const uintptr_t* table; bool first, second; };
    Filter filter = { vt_14c5530 + 2, actor(p, 0) == ch, actor(p, 1) == ch };
    auto event = sub_05df7e0(p, 0xf73e7692, &filter);
    if (!event || !at<void*>(event, 0x20)) return event;
    auto first = actor(p, 0);
    auto second = actor(p, 1);
    auto third = actor(p, 2);
    if (!second) second = resolve(at<Handle>(p, 0x248));
    ScopedTempAllocator temp("", 0, "");
    auto frame = new (sub_0c81090(0x60, 16)) BoundFrame(at<BoundFrame>(p, 0x100));
    Unk_ScriptValue args[7];
    args[0].m_u64 = uintptr_t(sub_05d4110(p));
    args[1].m_u64 = userId(first);
    args[2].m_u64 = userId(second);
    args[3].m_u64 = userId(third);
    args[4].m_u64 = userId(ch);
    auto& h = at<Handle>(p, 0x268);
    args[5].m_u64 = resolve(h) ? userId(resolve(h)) : 0;
    args[6].m_u64 = uintptr_t(frame);
    sub_0bbbb80(24);
    auto result = EvalEx(at<Unk_ScriptLambda*>(event, 0x20), 7, args);
    sub_0bbbb70();
    return result.m_i32 ? event : nullptr;
}

// @func 0x005e0f00
void sub_05e0f00(Process* p)
{
    auto job = (Unk_CastJob*)addr(p, 0x2a0);
    if (sub_0937210(job)) sub_0937230(job);
    auto first = actor(p, 0);
    auto second = actor(p, 1);
    if (!second) second = resolve(at<Handle>(p, 0x248));
    if (!first || !second) return;
    auto offset = _mm_set_ps(1, 0, 1, 0);
    Unk_Vec4 start = offset + at<BoundFrame>(first, 0xd0).GetLocatorWs().m_pos.m;
    auto d = offset + at<BoundFrame>(second, 0xd0).GetLocatorWs().m_pos.m - start.m;
    sub_0936fc0(job, 1, 1, 0, 7, nullptr, 0);
    Unk_Vec4 end = start.m + d;
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    sub_0937240(job, 0, &start, &end);
    sub_09375a0(job, 0, &filter);
    sub_09372b0(job, 0, .2f);
    sub_09370e0(job, "", 0, "", 0);
}

#include "unk/gamelib-player.h"
void sub_05dc870(Process*, uint8_t*, float, float);
bool sub_05ee100(const uint32_t*);
void sub_05ee6e0(const uint32_t*);
void sub_04b9e90(void*) __asm__("_ZN23ProcessCharacterSyncNew6Active6UpdateEv");
void sub_01d0bb0(uint32_t, const Unk_Vec4*, Process*, int32_t, float);

static inline float distanceXZ(BoundFrame& a, BoundFrame& b)
{
    auto pos = a.GetLocatorWs().m_pos.m;
    auto d = pos - b.GetLocatorWs().m_pos.m;
    auto sq = d * d;
    return UnkV_SafeSqrt(_mm_set1_ps(sq[0] + sq[2]))[0];
}

// @func 0x005dddb0
void sub_05dddb0(Process* p, uint8_t* event)
{
    auto first = actor(p, 0);
    auto& ref = at<BoundFrame>(p, 0x100);
    float radius = at<float>(event, 0x28);
    if (first == sub_05d41a0(p)) {
        auto ch = sub_05d41a0(p);
        if (!ch || ch != actor(p, 0)) return;
        auto other = resolve(at<Handle>(p, 0x248));
        if (other && radius < distanceXZ(at<BoundFrame>(other, 0xd0), ref)) other = nullptr;
        at<uint8_t>(p, 0x290) &= 0x7f;
        if (sub_05decb0(p, event, {at<void*>(event, 0x10), {ch, other, nullptr}, p,
                                   nullptr, bool(event[8] & 4), false, 0, 0, 0}))
            at<uint8_t>(p, 0x290) |= 0x80;
        return;
    }
    auto npcChar = sub_05d53b0(p);
    if (npcChar != actor(p, 0)) return;
    npcChar = sub_05d53b0(p);
    auto ch = sub_05d41a0(p);
    if (!ch) ch = sub_05d5320(p);
    if (!npcChar || !ch || !at<void*>(event, 0x10) || sub_0a7f180(ch, 0x812ac4c3)) return;
    if (!call<bool>(at<void*>(ch, 0x1170), 0x128)) return;
    if (!(distanceXZ(ref, at<BoundFrame>(ch, 0xd0)) <= radius)) return;
    if (sub_05decb0(p, event, {at<void*>(event, 0x10), {actor(p, 0), ch, nullptr}, p,
                               nullptr, bool(event[8] & 4), false, 0, 0, 0}))
        call<void>(ch, 0xa90);
}

// @func 0x005d5da0
void sub_05d5da0(Process* p)
{
    sub_05d4800(p);
    auto rec = sub_05d4110(p);
    auto c = ctrl(p, 0);
    if (!c || !c->vf_60()) {
        c = ctrl(p, 1);
        if (!c || !c->vf_60()) return;
    }
    if (!at<void*>(rec, 0x40) || !c->vf_60()) return;
    auto t = c->sub_05b3510();
    bool done = g_15f8988[0x2a] && sub_05ee100((const uint32_t*)rec);
    auto second = ctrl(p, 1);
    float duration = second ? second->sub_05b3510().z : t.z;
    if (__builtin_fabsf(t.y - t.x) < .01f) t.y = t.x - c->vf_88();
    auto& flags = at<uint16_t>(p, 0x290);
    if (t.x >= 0 && (flags & 0x100)) {
        flags &= ~0x100;
        t.y = -1;
    }
    g_15f8978.m_pRec = at<Unk_ProcessHandleRec*>(p, 0x78);
    g_15f8978.m_id = at<uint32_t>(p, 0x8c);
    auto events = at<Unk_Events588*>(rec, 0x40);
    for (uint32_t i = 0; i < events->count; ++i) {
        auto e = events->entries[i];
        if ((e[8] & 2) && !second) continue;
        float length = e[8] & 2 ? duration : t.z;
        if (!overlaps(at<uint8_t*>(e, 0), t.y, t.x, length)) continue;
        bool skip = (flags & 8) && !(e[8] & 0x40);
        switch (at<uint32_t>(e, -4)) {
        case 0x9a6c91db:
            if (!skip || sub_05d5d80(e[0x38])) sub_05d6330(p, e, done, t.x, length);
            break;
        case 0xa5029a97:
            if (!skip) sub_05dc640(p, done, e);
            break;
        case 0xb2a07891:
            if (!skip) sub_05dc430(p, done, e);
            break;
        case 0xf73e7692: break;
        case 0x303de816: sub_05dc870(p, e, t.x, t.z); break;
        case 0x74bb012d: sub_05dddb0(p, e); break;
        default: RECON_ASSERT_FAIL("false", file, "ProcessEvents", "", 0x3e6);
        }
        if (at<uint8_t>(p, 0x40) & 4) break;
    }
    clear(g_15f8978);
}

static inline void emit(Process* p, int i, uint32_t id)
{
    auto pos = at<BoundFrame>(actor(p, i), 0xd0).GetLocatorWs().m_pos;
    sub_01d0bb0(id, &pos, actor(p, i), 0, 1);
}

// @func 0x005e0870
void sub_05e0870(void* state)
{
    sub_04b9e90(state);
    auto p = at<Process*>(state, 8);
    at<int>(p, 0x288) = at<int>(g_156a480, 0x28);
    sub_05ee6e0((const uint32_t*)sub_05d4110(p));
    auto c = sub_05d5620(p);
    sub_05e0810(p);
    if (c) {
        auto ch = c->vf_60();
        auto& flags = at<uint16_t>(p, 0x290);
        if (flags & 2) {
            bool held = sub_07be4e0((Unk_PlayerJoypad*)addr(ch, 0x1cb0), 0x34c51705, false);
            flags = (flags & ~2) | (held ? 3 : 0);
            if (!held && (flags & 1)) at<float>(p, 0x28c) = c->vf_48();
        }
    }
    auto rec = sub_05d4110(p);
    if (!(at<uint64_t>(rec, 0x18) & 0x4000)) {
        for (int i = 0; i < 2; ++i) {
            if (!actor(p, i)) continue;
            emit(p, i, 0xbffc9108);
            if (call<bool>(g_156a488, 0x50)) emit(p, i, 0x3fa66a31);
        }
    } else if (actor(p, 0) && actor(p, 1)) {
        bool alt = Unk_TypeRecordIsA(at<void*>(actor(p, 0), 0x38), g_15e19e0) && sub_049e590(actor(p, 0));
        emit(p, 0, alt ? 0x981d3c0f : 0x70bb9931);
    }
    sub_05d5da0(p);
    sub_05e0730(p);
    if (sub_05e01a0(p, 0x22)) sub_05e0f00(p);
}

#include "unk/player-melee-action.h"
static inline Unk_MeleeProbeResult probeFor(Process* ch, Process* a, Process* b)
{
    return call<Unk_MeleeProbeResult>(at<void*>(ch, 0x1170), 0x198, a, b);
}

// @func 0x005decb0
bool sub_05decb0(Process* p, uint8_t* event, Unk_EventArgs588 args)
{
    Unk_MeleeProbeResult probe;
    if (args.field_28) probe = *(Unk_MeleeProbeResult*)args.field_28;
    Process *a, *b, *other;
    if (auto order = at<uint8_t*>(event, 0x20)) {
        Process* chars[] = {actor(p, 0), actor(p, 1), actor(p, 2), nullptr};
        a = chars[order[0]];
        b = chars[order[1]];
        other = chars[order[2]];
    } else {
        a = args.flag ? args.chars.second : args.chars.first;
        b = args.flag ? args.chars.first : args.chars.second;
        other = args.chars.third;
        if (!other) other = (Process*)sub_05ed0d0(a, b);
    }
    Process* ch = sub_049c950(a);
    if (!ch) ch = sub_049c950(b);
    if (!args.field_28) {
        if (ch) probe = probeFor(ch, a, b);
        else {
            auto local = (Process*)GetPlayer(0);
            if (!a && local) probe = probeFor(local, local, b);
        }
    }
    Unk_Request598 request;
    request.player = (Character*)a;
    request.target = b;
    request.useOther = true;
    if (!other && b) {
        auto h = call<Handle>(b, 0x828);
        other = resolve(h);
        if (other == a) other = nullptr;
        if (!other) {
            if (auto player = sub_049c950(b)) {
                other = (Process*)sub_07be670(call<Process*>(at<void*>(player, 0x1178), 0x78));
                if (other == a) other = nullptr;
            }
        }
    }
    request.other = (Character*)other;
    request.probe = probe;
    request.field_3c0 = uintptr_t(args.self);
    if (ch) request.dir = sub_07be3d0((Unk_PlayerJoypad*)addr(ch, 0x1cb0), 0);
    Unk_Action598 action;
    sub_05e98b0(&action, &request, args.pack);
    if (!action.record) return false;
    for (int i = 0; i < 3; ++i) {
        auto move = at<void*>(action.record, 0x20 + i*8);
        if (move && at<float>(move, 0x1c) <= 0) {
            auto timing = sub_05e00c0(p, event);
            at<uint32_t>(&action, 0x114) = uint32_t(timing);
            at<uint8_t>(&action, 0x118) = timing >> 32;
            break;
        }
    }
    at<bool>(&action, 0x110) = at<bool>(&action, 0x111) = args.field_31;
    at<int>(&action, 0x120) = args.field_34;
    at<uint64_t>(&action, 0x128) = args.field_38;
    sub_05dfc70(&action);
    return true;
}

static inline Locator rebase(BoundFrame& frame, BoundFrame& ref, BoundFrame& next)
{
    auto dest = next.GetLocatorWs();
    auto src = ref.GetLocatorWs();
    auto loc = frame.GetLocatorWs();
    auto inv = UnkQ_Conj(src.m_rot.m);
    auto pos = UnkQ_Rotate(inv, loc.m_pos.m - src.m_pos.m);
    auto rot = UnkQ_Mul(inv, loc.m_rot.m);
    return Locator(UnkQ_Rotate(dest.m_rot.m, pos) + dest.m_pos.m, UnkQ_Mul(dest.m_rot.m, rot));
}
static inline __m128 unitQuat(__m128 q) { return q * UnkV_RsqrtNR(UnkV_Dot4(q, q)); }

// @func 0x005d3910
void sub_05d3910(Process* p, BoundFrame& next, bool moveStart, bool moveEnd)
{
    if (!sub_05d57b0(p)) return;
    auto& ref = at<BoundFrame>(p, 0x100);
    auto& start = at<BoundFrame>(p, 0x160);
    auto& end = at<BoundFrame>(p, 0x1c0);
    sub_05d57c0(ref);
    sub_05d57c0(start);
    sub_05d57c0(end);
    sub_05d57c0(next);
    auto a = rebase(start, ref, next);
    auto b = rebase(end, ref, next);
    auto kind = sub_05d4110(p)[0xe];
    if (kind == 6 || kind == 8 || kind == 9) b = end.GetLocatorWs();
    b.m_rot = unitQuat(b.m_rot.m);
    a.m_rot = unitQuat(a.m_rot.m);
    RECON_ASSERT(sub_0c6e5d0(b.m_rot), "IsNormal(newEnd.GetRotation())", file, "SetAp", 801);
    if (moveStart) start.SetLocatorWs(a);
    if (moveEnd) end.SetLocatorWs(b);
    ref = next;
    sub_05d5ab0(&ref);
    sub_05d5ab0(&start);
    sub_05d5ab0(&end);
    sub_05d57c0(ref);
    sub_05d57c0(start);
    sub_05d57c0(end);
}

#include "unk/state-script.h"
int sub_04b9600(Process*, Unk_ProcessSpawnInfo*) __asm__("_ZN23ProcessCharacterSyncNew5vf_60EP20Unk_ProcessSpawnInfo");
void sub_04b9940(Process*, Process*) __asm__("_ZN23ProcessCharacterSyncNew12AddCharacterEP7Process");
void sub_05ee2f0(const uint32_t*);
void sub_041b7e0(Unk_Action598*);

static inline void saveActor(Handle& h, Process* ch)
{
    h.m_pRec = ch ? at<Unk_ProcessHandleRec*>(ch, 0x78) : nullptr;
    h.m_id = ch ? at<uint32_t>(ch, 0x8c) : 0;
}
static inline void flushLog()
{
    if (g_151f734[0x22]) {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
    }
}
static inline bool continuing(Process* ch)
{
    if (!ch || !call<Process*>(ch, 0x7f8)) return false;
    auto current = call<Process*>(ch, 0x7f8);
    return current == resolve(g_15f8978);
}

// @func 0x005d27d0
int sub_05d27d0(Process* p, Unk_ProcessSpawnInfo* info)
{
    at<bool>(p, 0x227) = false;
    at<float>(p, 0x3c8) = sub_05d2790();
    at<bool>(p, 0x226) = false;
    auto& flags = at<uint16_t>(p, 0x290);
    flags = (flags & 0xfe1f) | 0x180;
    int result = sub_04b9600(p, info);
    if (result > 0) return result;
    at<int>(p, 0xfc) = 4;
    at<int>(p, 0x288) = 0;
    auto args = at<Unk_Action598*>(info, 0x28);
    auto rec = args->record;
    at<uint32_t>(p, 0x228) = *rec;
    RECON_ASSERT(rec, "pMeleeSpawnInfo->m_pAttack", file, "Init", 139);
    Process* chars[] = {at<Process*>(args, 0xc8), args->target, at<Process*>(args, 0xd8)};
    RECON_ASSERT(chars[0] || chars[1], "pMeleeSpawnInfo->m_pAttacker || pMeleeSpawnInfo->m_pDefender", file, "Init", 141);
    RECON_ASSERT(chars[0] != chars[1], "pMeleeSpawnInfo->m_pAttacker != pMeleeSpawnInfo->m_pDefender", file, "Init", 142);
    at<Unk_MeleeProbeResult>(p, 0x3d0) = at<Unk_MeleeProbeResult>(args, 0x130);
    saveActor(at<Handle>(p, 0x248), chars[1]);
    if (!at<void*>(rec, 0x20)) saveActor(at<Handle>(p, 0x248), chars[0]);
    saveActor(at<Handle>(p, 0x258), chars[0]);
    uint32_t anim[3] = {};
    for (int i = 0; i < 3; ++i) {
        auto move = at<uint8_t*>(rec, 0x20 + 8*i);
        if (move) anim[i] = at<uint32_t>(move, 8);
        if (i < 2) at<uint8_t>(p, 0x292 + i) = move ? move[3] : 0;
    }
    bool resume[] = {continuing(chars[0]), continuing(chars[1]), continuing(chars[2])};
    for (int i = 0; i < 3; ++i) {
        if (chars[i] && at<void*>(rec, 0x20 + 8*i))
            ctrl(p, i) = sub_05b3050(anim[i], !i, chars[i], p);
    }
    if (at<uint8_t>(args, 0x124))
        for (int i = 0; i < 3; ++i)
            if (ctrl(p, i)) at<uint8_t>(ctrl(p, i), 0x105) = 1;
    flushLog();
    for (int i = 0; i < 3; ++i) {
        auto c = ctrl(p, i);
        if (!c) continue;
        auto move = at<uint8_t*>(args->record, 0x20 + 8*i);
        c->Start(move[0x28] ? nullptr : args, at<uint8_t>(args, 0xc0), addr(args, 0x114),
                 resume[i], at<float>(args, 0xec));
        sub_04b9940(p, chars[i]);
    }
    RECON_ASSERT(ctrl(p, 1) || ctrl(p, 0), "m_pDefenderInfo || m_pAttackerInfo", file, "Init", 228);
    flags |= 4;
    auto& ref = at<BoundFrame>(p, 0x100);
    ref = at<BoundFrame>(args, 0);
    at<BoundFrame>(p, 0x160) = at<BoundFrame>(args, 0);
    at<BoundFrame>(p, 0x1c0) = at<BoundFrame>(args, 0x60);
    at<float>(p, 0x220) = 0;
    sub_05d3910(p, ref, true, true);
    if (!at<bool>(args, 0x110)) sub_05ee2f0(args->record);
    saveActor(at<Handle>(p, 0x268), at<Process*>(args, 0xf0));
    saveActor(at<Handle>(p, 0x278), at<Process*>(args, 0xf8));
    at<uint8_t>(p, 0x3c0) = at<uint8_t>(args, 0x108);
    at<uint64_t>(p, 0x3b8) = at<uint64_t>(args, 0x100);
    if (at<uint32_t>(sub_05d4110(p), 0x70) && at<void*>(args, 0xf8)) {
        Unk_SsAnimateParams params;
        params.m_animId = at<uint32_t>(sub_05d4110(p), 0x70);
        OverrideApOrigin(&params, ref);
        Handle target;
        saveActor(target, at<Process*>(args, 0xf8));
        Unk_BoxedValue ret, empty[3] = {};
        Unk_BoxedValue value;
        value.m_type = 9;
        sub_0becb40((void**)&value.m_value, &params);
        sub_0a71ca0(&ret, at<Unk_ProcessHandleRec*>(p, 0x78), at<uint32_t>(p, 0x8c), 0x09a3f435,
                    target.m_pRec, target.m_id, &value, empty, empty + 1, empty + 2);
    }
    flags &= ~3;
    at<float>(p, 0x28c) = 0;
    if (auto ch = sub_05d41a0(p)) {
        bool held = sub_07be4e0((Unk_PlayerJoypad*)addr(ch, 0x1cb0), 0x34c51705, false);
        flags = (flags & ~2) | (held ? 3 : 0);
    }
    flags &= ~8;
    if (Unk_NetIsNetGame()) {
        auto& key = at<uint64_t>(p, 0x3b0);
        if (at<bool>(args, 0x110)) key = at<uint64_t>(args, 0x128);
        else if (!sub_049c950(actor(p, 0)) || !sub_049c950(actor(p, 1)) ||
                 (ctrl(p, 2) && !sub_049c950(actor(p, 2)))) {
            if (at<uint32_t>(args, 0x128)) {
                key = at<uint64_t>(args, 0x128);
                sub_041b7e0(args);
            } else {
                key = sub_05d4230(p);
                Unk_Action598 copy;
                new (&copy) BoundFrame(at<BoundFrame>(args, 0));
                new (addr(&copy, 0x60)) BoundFrame(at<BoundFrame>(args, 0x60));
                __builtin_memcpy(addr(&copy, 0xc0), addr(args, 0xc0), 0x70);
                new (addr(&copy, 0x130)) Unk_MeleeProbeResult(at<Unk_MeleeProbeResult>(args, 0x130));
                at<uint64_t>(&copy, 0x128) = key;
                sub_041b7e0(&copy);
            }
        }
        flags = (flags & ~0x18) | (at<uint8_t>(args, 0x110) << 3) | (at<uint8_t>(args, 0x111) << 4);
    }
    flags = (flags & ~0x80) | (ctrl(p, 1) ? 0x80 : 0);
    at<uint32_t>(p, 0x370) = at<uint32_t>(args, 0x120);
    at<uint32_t>(p, 0x374) = at<uint32_t>(args, 0x11c);
    flushLog();
    for (int i = 0; i < 2; ++i) {
        int offset = 0x60 + i*8;
        if (ctrl(p, i) && at<void*>(sub_05d4110(p), offset))
            sub_05d4270(p, at<Unk_ScriptLambda*>(sub_05d4110(p), offset));
    }
    return result;
}

extern uint8_t g_15f8aa0;

static inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 10); }
static inline __m128 unit(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
static inline float distance(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v, v))[0]; }
static inline __m128 forwardAxis() { return _mm_set_ps(0, 1, 0, 0); }
static inline __m128 turnToward(__m128 oldDir, __m128 target, float degrees)
{
    float cosine = UnkV_Dot3(oldDir, target)[0];
    float angle = acosf(cosine > 1 ? 1 : cosine < -1 ? -1 : cosine);
    float step = GetProcessDeltaTime() * (degrees * .01745329238f);
    if (step < 0) step = 0;
    if (angle > step) angle = step;
    if (oldDir[2] * target[0] - target[2] * oldDir[0] < 0) angle = -angle;
    return unitQuat(_mm_set_ps(cosf(angle * .5f), 0, sinf(angle * .5f), 0));
}

static inline bool contextual(Process* p)
{
    auto kind = sub_05d4110(p)[0xe];
    if (kind < 6 || kind > 13) return false;
    sub_0776d40(&g_1642b90, "Melee move '%s', track target not supported for contectual ap\n", "");
    return true;
}

struct Unk_Alignment588
{
    __m128 local;
    __m128 predicted;
    __m128 phase;
    bool haveChannels;
    bool sample(Process* ch, BoundFrame& ref, __m128 fallback, uint32_t channel)
    {
        auto anim = sub_09fbd50(sub_09fad80(sub_07dcc00(ch)));
        auto entry = anim->sub_09b6a30();
        if (!entry) return false;
        uint32_t skeleton = call<uint32_t>(ch, 0x2c0, 0);
        Unk_AnimJointSqt root, align;
        Unk_AnimChannelRequest req = {};
        req.m_pAnim = entry;
        req.m_channel = 0xeb87513f;
        req.m_phase = 1;
        bool haveRoot = sub_09f3640(skeleton, &req, &root);
        req.m_channel = channel;
        bool haveAlign = sub_09f3640(skeleton, &req, &align);
        haveChannels = haveRoot && haveAlign;
        if (!haveChannels) {
            sub_0776d40(&g_1642b90, "Track event with out an apref-def-align channel\n");
            predicted = fallback;
            local = phase = _mm_setzero_ps();
        } else {
            local = UnkQ_Rotate(UnkQ_Conj(root.m_rot.m), align.m_trans.m - root.m_trans.m);
            Locator origin = ref.GetLocatorWs();
            predicted = origin.m_pos.m + UnkQ_Rotate(origin.m_rot.m, local);
            req.m_phase = anim->sub_09e2e50();
            sub_09f3640(skeleton, &req, &align);
            phase = align.m_trans.m;
        }
        return true;
    }
};

static inline Locator rotateAbout(const Locator& loc, const Locator& src, const Locator& dest)
{
    auto inv = UnkQ_Conj(src.m_rot.m);
    auto local = UnkQ_Rotate(inv, loc.m_pos.m - src.m_pos.m);
    auto rotation = UnkQ_Mul(inv, loc.m_rot.m);
    return Locator(UnkQ_Rotate(dest.m_rot.m, local) + dest.m_pos.m,
                   unitQuat(UnkQ_Mul(dest.m_rot.m, rotation)));
}

// @func 0x005e1a00
void sub_05e1a00(Process* p, uint8_t* e, float now, float length)
{
    auto ch = actor(p, 0);
    auto target = resolve(at<Handle>(p, 0x248));
    if (contextual(p) || !ch || !target || actor(p, 1) || !(now >= 0)) return;
    float rate = ctrl(p, 0)->vf_88();
    float baseRate = sub_05d2300((void*)sub_05d4110(p));
    auto& targetFrame = at<BoundFrame>(target, 0xd0);
    auto dest = targetFrame.GetLocatorWs().m_pos.m;
    if (!e[0x20]) {
        at<__m128>(p, 0x380) = dest;
        at<bool>(p, 0x390) = true;
    }
    auto& frame = at<BoundFrame>(ch, 0xd0);
    auto& ref = at<BoundFrame>(p, 0x100);
    auto& end = at<BoundFrame>(p, 0x1c0);
    auto src = frame.GetLocatorWs().m_pos.m;
    auto fallback = ref.GetLocatorWs().m_pos.m;
    Unk_Alignment588 align;
    if (!align.sample(ch, ref, fallback, 0x47882ff8)) return;
    auto pos = src + unit(align.predicted - src, _mm_setzero_ps()) * _mm_set1_ps(distance(align.phase));
    if (!align.haveChannels)
        pos = fallback;
    auto dir = unit(flat(pos - src), forwardAxis());
    if (e[0x20]) {
        auto startPos = ref.GetLocatorWs().m_pos.m;
        auto targetPos = targetFrame.GetLocatorWs().m_pos.m;
        auto desired = unit(flat(targetPos - src), dir);
        end.sub_0a7c000(startPos + flat(targetPos - pos));
        float dot = UnkV_Dot3(dir, desired)[0];
        if (dot > 0) {
            auto rot = ref.GetLocatorWs().m_rot.m;
            auto delta = _mm_set_ps(1, 0, 0, 0);
            float cross = dir[2]*desired[0] - dir[0]*desired[2];
            if (dot < .999999f && __builtin_fabsf(cross) > .00001f) {
                float y = __builtin_sqrtf(.5f - .5f * dot);
                delta = _mm_set_ps(__builtin_sqrtf(.5f + .5f * dot), 0, cross < 0 ? -y : y, 0);
            }
            end.sub_0a7c0a0(UnkQ_Mul(rot, delta));
        }
        sub_05df580(p, e, now, length, 1);
    } else {
        auto desired = unit(flat(dest - src), forwardAxis());
        float ratio = rate / baseRate;
        auto origin = frame.GetLocatorWs();
        auto oldRef = ref.GetLocatorWs();
        auto delta = turnToward(dir, desired, at<float>(e, 0x10));
        auto turned = origin;
        turned.m_rot = UnkQ_Mul(origin.m_rot.m, delta);
        auto next = rotateAbout(oldRef, origin, turned);
        float dt = at<float>(at<void*>(ch, 0xb0), 0x18);
        float step = distance(flat(dest - src)) - distance(flat(pos - src));
        float hi = ratio * at<float>(e, 0x14) * dt;
        float lo = -ratio * __builtin_fabsf(at<float>(e, 0x18)) * dt;
        if (step > hi) step = hi;
        if (step < lo) step = lo;
        next.m_pos.m = _mm_blend_ps(next.m_pos.m + desired * _mm_set1_ps(step), pos, 2);
        BoundFrame updated(ref);
        updated.SetLocatorWs(next);
        sub_05d3910(p, updated, true, true);
        ctrl(p, 0)->vf_70(ref);
        ref.GetLocatorWs();
    }
}

// @func 0x005dc870
void sub_05dc870(Process* p, uint8_t* e, float now, float length)
{
    if (at<uint8_t>(p, 0x226)) return;
    if (g_15f8aa0) {
        sub_05e1a00(p, e, now, length);
        return;
    }
    auto ch = actor(p, 0);
    auto target = resolve(at<Handle>(p, 0x248));
    if (contextual(p)) return;
    bool primary = ch && target && !actor(p, 1) && now >= 0;
    bool reverse = actor(p, 1) && resolve(at<Handle>(p, 0x258)) && !actor(p, 0) && now >= 0;
    Control* c;
    uint32_t channel;
    if (primary && !e[0x21]) {
        c = ctrl(p, 0);
        channel = 0x47882ff8;
    } else if (reverse && e[0x21]) {
        target = resolve(at<Handle>(p, 0x258));
        ch = actor(p, 1);
        c = ctrl(p, 1);
        channel = 0x8342dfda;
    } else return;
    if (target && ch) {
        auto other = call<Process*>(target, 0x7f8);
        if (other && sub_05e2dc0(other, ch)) {
            if (!sub_049c950(ch)) at<uint8_t>(p, 0x226) = 1;
            return;
        }
    }
    float rate = c->vf_88();
    float baseRate = sub_05d2300((void*)sub_05d4110(p));
    auto dest = sub_05e29f0(target).m_pos.m;
    auto& frame = at<BoundFrame>(ch, 0xd0);
    auto& ref = at<BoundFrame>(p, 0x100);
    auto& start = at<BoundFrame>(p, 0x160);
    auto& end = at<BoundFrame>(p, 0x1c0);
    auto src = frame.GetLocatorWs().m_pos.m;
    auto fallback = ref.GetLocatorWs().m_pos.m;
    Unk_Alignment588 align;
    if (!align.sample(ch, ref, fallback, channel)) return;
    auto desired = unit(flat(dest - src), forwardAxis());
    end.GetLocatorWs();
    auto dir = unit(flat(align.predicted - src), forwardAxis());
    auto origin = frame.GetLocatorWs();
    auto turned = origin;
    ref.GetLocatorWs();
    float speed = e[0x20] ? 1000 : at<float>(e, 0x14);
    float ratio = rate / baseRate;
    auto delta = turnToward(dir, desired, at<float>(e, 0x10));
    turned.m_rot = UnkQ_Mul(origin.m_rot.m, delta);
    auto a = rotateAbout(start.GetLocatorWs(), origin, turned);
    auto b = rotateAbout(end.GetLocatorWs(), origin, turned);
    auto current = rotateAbout(ref.GetLocatorWs(), origin, turned);
    start.SetLocatorWs(a);
    end.SetLocatorWs(b);
    ref.SetLocatorWs(current);
    auto base = end.GetLocatorWs().m_pos.m;
    auto updated = end.GetLocatorWs();
    auto predicted = UnkQ_Rotate(updated.m_rot.m, align.local) + updated.m_pos.m;
    auto goal = base + flat(dest - predicted);
    auto d = goal - end.GetLocatorWs().m_pos.m;
    float step = ratio * speed * at<float>(at<void*>(ch, 0xb0), 0x18);
    float limit = distance(d);
    auto offset = unit(d, _mm_setzero_ps()) * _mm_set1_ps(step < limit ? step : limit);
    end.sub_0a7c000(offset + end.GetLocatorWs().m_pos.m);
    sub_05df580(p, e, now + 2, length, at<float>(e, 0x1c));
}

extern const uintptr_t vt_14b3110[];
void sub_003c350(Unk_NetAttack*, I32);
void sub_003d290(Unk_NetAttack*, Process*) __asm__("_Z11sub_003d290P13Unk_NetAttackP12NdGameObject");
void sub_003c7e0(Unk_NetAttack*);
void sub_0438130(Unk_NetPlayerTracker*, const void*, U32, I32);
bool sub_06c1390(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c1390Ev");
bool sub_06c13d0(void*);
bool sub_06c14d0(void*, bool = false) __asm__("_ZN17ProcessWeaponBase11sub_06c14d0Eb");
const void* LookupPointer(uint32_t);

static inline void message588(Process* receiver, uint32_t id)
{
    Unk_BoxedValue ret, args[4] = {};
    sub_0a71ca0(&ret, nullptr, 0, id, receiver ? receiver->m_pHandle : nullptr,
                receiver ? receiver->field_8c : 0, args, args + 1, args + 2, args + 3);
}
static inline void* behavior588(Process* ch)
{
    return at<void*>(at<void*>(at<void*>(ch, 0x610), 8), 0x18);
}

// @func 0x005de490
void sub_05de490(Process* p, Process* source, Process* target, int amount, int floor,
                 bool special, bool flag)
{
    at<bool>(p, 0x224) = true;
    if (!target || sub_03aded0(source))
        return;
    if (npc(target))
        call<void>(call<void*>(behavior588(target), 0xe0), 0x70);

    amount = sub_05edc80(source, amount);
    Unk_NetAttack attack;
    sub_003c350(&attack, 1);
    at<const uintptr_t*>(&attack, 0) = vt_14b3110 + 2;
    attack.m_attackerRec = source ? source->m_pHandle : nullptr;
    attack.m_attackerId = source ? source->field_8c : 0;
    attack.m_damage = amount;
    at<U32>(&attack, 0x87c) = at<U32>(p, 0x228);
    auto& bits = attack.field_889;
    bits = (bits & 0xc0) | (special ? 2 : 0);
    bits |= ((at<U64>(sub_05d4110(p), 0x18) >> 9) & 8) | (special ? 16 : 0);
    attack.field_878 = (attack.field_878 & ~2) | (!flag ? 2 : 0);
    at<U64>(&attack, 0x880) = at<U64>(p, 0x3b0);
    at<U8>(&attack, 0x888) = sub_05d4110(p)[0x98];
    bits |= (at<U64>(sub_05d4110(p), 0x18) >> 9) & 32;
    if (floor > 0) {
        int available = call<int>(at<void*>(target, 0x3e8), 0xb0) - floor;
        attack.m_damage = amount < available ? amount : available;
    } else if (sub_05d4110(p)[0x18] & 0x40) {
        bits |= 4;
    }
    attack.m_sourceWeaponId = 0x49d93e76;
    if (source) {
        void* item = call<void*>(source, 0x720);
        if (item && (sub_06c1390(item) || ((sub_05d4110(p)[0x1a] & 0x40) &&
                                           sub_06c13d0(item) && !sub_06c14d0(item))))
            attack.m_sourceWeaponId = sub_06c0f30(item);
    }
    if (g_15dee08[0x32]) {
        if (auto* tracker = sub_03f4800(g_15d5d40, source))
            attack.field_878 = (attack.field_878 & ~1) | at<U8>(tracker, 0xabe);
    }
    if (g_151f734[0x22]) {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
    }
    sub_003d290(&attack, target);
    if (attack.m_damage)
        message588(target, 0x13caf9c4);
    if (player(source)) {
        if (call<bool>(target, 0x6c0))
            call<void>(at<void*>(source, 0x1170), 0x1f0, *(const float*)LookupPointer(0xa084d0d1));
        if (g_15dee08[0x32])
            sub_0438130(sub_03f4800(g_15d5d40, source), nullptr, 0x7b2269c0, 1);
    }
    sub_003c7e0(&attack);
}

#include "unk/game-vehicle.h"
#include "unk/camera.h"
void sub_0bca190(float*, const float*, U32, void*, float);
void sub_07be580(Unk_PlayerJoypad*, U32);
bool sub_04b14c0(Character*);
bool sub_01680f0(Process*);
void sub_00c01b0(Process*);
NdGameObject* sub_05f5f10(const Locator&, U32*, float);
Process* sub_05f70e0(NdGameObject*, Process*, const char*, U32);
void* sub_06c10b0(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c10b0Ev");
void* sub_06bf2a0(uint32_t);

// [V] Stack block at rbp-0x730 passed to player melee slot +0x150.
// [I] The output locator and speed feed +0x30, +0x48, +0x50 and +0x58.
struct Unk_EventQuery588
{
    U32 id;
    U32 pad[3];
    Unk_Vec4 pos, dir;
    bool flag;
    U8 pad31[7];
    float scale[4];
    Control* control;
    float speed;
};
static_assert(offsetof(Unk_EventQuery588, control) == 0x48, "event control");

static inline Process* target588(Process* p) { return resolve(at<Handle>(p, 0x248)); }
static inline void* melee588(Process* ch) { return at<void*>(ch, 0x1170); }
static inline Unk_PlayerJoypad* pad588(Process* ch) { return (Unk_PlayerJoypad*)addr(ch, 0x1cb0); }
static inline BoundFrame& frame588(Process* ch) { return at<BoundFrame>(ch, 0xd0); }
static inline Locator world588(Process* ch) { return frame588(ch).GetLocatorWs(); }
static inline __m128 axis588(Process* ch) { return UnkQ_Rotate(world588(ch).m_rot.m, forwardAxis()); }
static inline Process* npc588(Process* p, bool includeTarget)
{
    for (int i = 0; i < 2; ++i)
        if (auto* a = actor(p, i)) if (npc(a)) return a;
    auto* a = includeTarget ? target588(p) : nullptr;
    return npc(a) ? a : nullptr;
}
static inline void applyScale588(Process* p, float value)
{
    sub_0bca190((float*)addr(g_156a480, 0x90), &value, 100, p, 1);
    sub_0bca190((float*)addr(g_156a480, 0x48), &value, 100, p, 1);
}
static inline void attach588(Process* p, Process* a, bool named)
{
    auto* move = at<void*>(sub_05d4110(p), 0x20);
    bool flip = ctrl(p, 0)->vf_90();
    auto entry = sub_09f99e0(sub_07dcc00(a), at<U32>(move, 8));
    Locator src, dst;
    bool first = sub_09dc5f0(call<U32>(a, 0x2c0, 0), entry, 0xeb87513f, &src, flip, false, 0, 0);
    bool second = sub_09dc5f0(call<U32>(a, 0x2c0, 0), entry, 0xbfd56e6b, &dst, flip, false, 0, 0);
    if (!first || !second) return;
    auto end = at<BoundFrame>(p, 0x1c0).GetLocatorWs();
    Locator loc = rotateAbout(dst, src, end);
    U32 point = 0;
    if (auto* obj = sub_05f5f10(loc, &point, .5f)) {
        const char* name = named ? (flip ? "leftHand" : "rightHand") : nullptr;
        ctrl(p, 0)->sub_05b3190(sub_05f70e0(obj, a, name, point));
    }
}

// [V] 76 entries relative to 0x10f8e00. Several entries share the epilogue.
// The event flags are separate from the action flags at +0x290.
// @func 0x005d6330 sym=_Z11sub_05d6330P7ProcessPvbff
void sub_05d6330(Process* p, void* event, bool done, float time, float length)
{
    auto* e = (U8*)event;
    U8 kind = e[0x38];
    U8 flags = e[8];
    float value = at<float>(e, 0x40), aux = at<float>(e, 0x44);
    auto& bits = at<U16>(p, 0x290);
    auto& ref = at<BoundFrame>(p, 0x100);
    auto post = [&](Process* a, Process* b, Process* c, void* probe) {
        return sub_05decb0(p, e, {at<void*>(e, 0x10), {a,b,c}, p, probe, bool(flags & 4), false, 0, 0, 0});
    };
    auto hit = [&](Process* a, Process* b, int amount, bool special, bool flag) {
        sub_05de490(p, a, b, amount, int(aux) > 0 ? int(aux) : 0, special, flag);
    };
    auto forget = [&](Process* ch) { sub_04b9c70((ProcessCharacterSyncNew*)p, ch); };
    Unk_EventQuery588 query = {};
    auto test = [&](Process* ch, U32 id, bool forward, Control* c) {
        query.id = id;
        query.control = c;
        __builtin_memcpy(query.scale, e + 0x28, sizeof(query.scale));
        query.flag = kind == 48;
        if (forward) query.dir = axis588(ch);
        return call<bool>(melee588(ch), 0x150, &query);
    };

    switch (kind) {
    case 1: case 2: case 3: case 4: {
        auto a = actor(p, 0);
        auto b = actor(p, 1);
        bool special = kind == 1 && !b;
        if (special) b = target588(p);
        if (kind <= 2 && (!a || !b)) return;
        if (kind == 1) {
            call<int>(at<void*>(b, 0x3e8), 0xb0);
            hit(a, b, int(value), special, flags & 32);
            if (player(a) && at<bool>(g_15f8988, 0x16)) {
                call<void>(melee588(a), 0x160);
                call<void>(melee588(a), 0x1c8);
            }
        } else if (kind == 2) {
            hit(b, a, int(value), false, false);
        } else {
            if (kind == 4) { auto t = a; a = b; b = t; }
            sub_05de490(p, a, b, 10000, 0, false, kind == 3);
            if (player(a)) call<void>(melee588(a), 0x1c8);
            message588(b, 0xb3c3dd34);
        }
        return;
    }
    case 5: case 35: {
        if (kind == 5 && at<bool>(g_15dee08, 0x32)) return;
        if (kind == 35 && !ctrl(p, 0)) return;
        auto timing = at<void*>(event, 0);
        float start = sub_05d2340(timing, length), end = sub_05d23c0(timing, length);
        if (kind == 35) {
            call<void>(ctrl(p, 0), 0xa0, end - start, time - start, 1.f);
        } else {
            if (start < 0) start = 0;
            if (end > length) end = length;
            float t = saturate((time - start) / (end - start));
            if (!value) value = .1f;
            if (!(aux > 0)) aux = value;
            applyScale588(p, __builtin_fmaxf(.1f, (1 - t)*value + t*aux));
        }
        return;
    }
    case 6: {
        if (!at<bool>(g_15f8988, 0x15) || at<bool>(g_15dee08, 0x32)) return;
        auto b = target588(p);
        float scale = 1;
        if (b && distance(flat(world588(b).m_pos.m - ref.GetLocatorWs().m_pos.m)) < .75f)
            scale = __builtin_fmaxf(value, .1f);
        applyScale588(p, scale);
        return;
    }
    case 7: {
        auto pl = sub_05d41a0(p);
        if (!pl || !test(pl, 0x36423f26, false, sub_05d5620(p)))
            applyScale588(p, __builtin_fmaxf(value, .1f));
        return;
    }
    case 8: return sub_05df580(p, e, time, length, 1);
    case 9: {
        auto a = actor(p, 0);
        auto b = target588(p);
        if (!a || !b) return;
        auto current = call<void*>(a, 0x720);
        auto table = current ? sub_06c10b0(current) : sub_06bf2a0(0x49d93e76);
        float radius = table ? at<float>(table, player(a) ? 0x10 : 0x1c) : .75f;
        auto other = call<Process*>(b, 0x7f8);
        bool within = distance(flat(world588(b).m_pos.m - ref.GetLocatorWs().m_pos.m)) < radius;
        if (other && (sub_05d4110(other)[0x18] & 2) &&
            UnkV_Dot3(axis588(a), axis588(b))[0] < -.2f) within = false;
        bits = (bits & ~0x80) | (within ? 0x80 : 0);
        if (within) hit(a, b, int(value), false, false);
        if (!done && at<void*>(e, 0x10) && post(a, within ? b : nullptr, nullptr, nullptr)) {
            auto pl = sub_049c950(b);
            if (within && pl) call<void>(pl, 0xa90);
        }
        return;
    }
    case 10: {
        auto b = target588(p);
        if (!actor(p, 0) || !b || actor(p, 1) || time < 0) return;
        ref.sub_0a7c000(_mm_blend_ps(world588(b).m_pos.m, ref.GetLocatorWs().m_pos.m, 2));
        ref.sub_0a7c150(frame588(b));
        ctrl(p, 0)->vf_70(ref);
        return;
    }

    case 11: case 12: {
        auto pl = sub_05d41a0(p);
        if (!pl || time < 0 || (kind == 11 && actor(p, 0) && actor(p, 1) && (bits & 4))) return;
        auto loc = world588(pl);
        auto forward = UnkQ_Rotate(loc.m_rot.m, forwardAxis());
        auto stick = unit(sub_07be3d0(pad588(pl), 0).m, forward);
        auto wrap = [](float angle) {
            float v = fmodf(angle, 360);
            return v > 180 ? v - 360 : v < -180 ? v + 360 : v;
        };
        auto yaw = [&](const __m128 v) { return wrap(atan2f(v[0], v[2]) * 57.29578f); };
        float delta = wrap(yaw(stick) - yaw(forward));
        float step = __builtin_fminf((value ? value : 90) * GetProcessDeltaTime(), fabsf(delta));
        float angle = wrap(delta < 0 ? -step : step) * .01745329238f * .5f;
        auto turn = _mm_set_ps(cosf(angle), 0, sinf(angle), 0);
        BoundFrame next;
        sub_09ce530(sub_09fad80(sub_07dcc00(pl)), &next);
        Locator dest(loc.m_pos.m, UnkQ_Mul(turn, loc.m_rot.m));
        next.SetLocatorWs(rotateAbout(next.GetLocatorWs(), loc, dest));
        if (bits & 4) {
            sub_05d3910(p, next, true, true);
            for (int i = 0; i < 2; ++i) if (auto c = ctrl(p, i)) c->vf_70(next);
        } else if (auto c = sub_05d5620(p)) c->vf_70(next);
        return;
    }
    case 13:
        if (auto pl = sub_05d41a0(p)) call<void>(melee588(pl), 0x100, at<void*>(event, 0x10));
        return;
    case 14: {
        auto pl = sub_05d41a0(p);
        auto n = npc588(p, false);
        if (pl && n) {
            sub_0a7f5b0(p);
            call<void>(at<void*>(pl, 0x1178), 0x30, n);
            call<void>(pl, 0xa98);
        }
        return;
    }
    case 15: bits &= ~4; return;
    case 16: {
        auto n = npc588(p, false);
        if (!n || done) return;
        auto config = at<void*>(n, 0xf30);
        RECON_ASSERT(config, "m_pConfiguration", ".\\game/ai/agent/npc.h", "GetConfiguration", 771);
        if (!at<void*>(config, 0x20)) return;
        auto other = sub_05d41a0(p);
        if (!other) other = target588(p);
        if (n == other) return;
        {
            Unk_NpcManagerAccess access;
            for (U32 i = 0; i < access.m_pMgr->m_numNpc; ++i) {
                auto peer = sub_00c9250(access.m_pMgr, i);
                if (!peer) continue;
                auto action = call<Process*>(peer, 0x7f8);
                if (action && action != p && target588(action) == other && actor(action, 0) != n)
                    return;
            }
        }
        post(n, other, nullptr, nullptr);
        return;
    }
    case 17: case 18:
        if (auto ch = resolve(at<Handle>(p, 0x268)))
            message588(ch, kind == 17 ? 0x98d727ce : 0x4dca7d1c);
        return;
    case 19:
        if (auto pl = sub_05d41a0(p)) call<void>(melee588(pl), 0x160);
        return;
    case 20: {
        auto a = actor(p, 0);
        auto b = target588(p);
        if (!a || !b || distance(flat(world588(b).m_pos.m - ref.GetLocatorWs().m_pos.m)) >= .75f)
            return;
        float t = saturate((at<float>(p, 0x28c) - 3) / 1.5f);
        hit(a, b, int(U32(value) * (1 + t * 8)), false, false);
        return;
    }
    case 21: {
        auto a = actor(p, 0);
        if (!a || done) return;
        auto pl = (Process*)GetPlayer(0);
        auto action = pl ? call<Process*>(pl, 0x7f8) : nullptr;
        if (action && !sub_05df7e0(action, 0xb2a07891, nullptr) && target588(action) == a)
            post(npc588(p, false), pl, nullptr, nullptr);
        return;
    }
    case 22: {
        auto pl = sub_05d41a0(p);
        if (!pl) return;
        Unk_Vec4 forward = axis588(pl);
        auto dir = call<Unk_Vec4>(melee588(pl), 0x148, &forward);
        auto pos = ref.GetLocatorWs().m_pos;
        auto probe = call<Unk_MeleeProbeResult>(melee588(pl), 0xa8, &dir, &pos, 0, 1.f);
        auto& handle = at<Handle>(&probe, 0x10);
        if (resolve(handle)) at<Handle>(p, 0x248) = handle;
        return;
    }
    case 23: case 24:
        if (auto a = actor(p, 0)) attach588(p, a, kind == 24);
        return;
    case 25:
        if (auto c = ctrl(p, 0)) c->sub_05b31b0();
        return;
    case 26:
        if (auto c = ctrl(p, 0)) c->sub_05b3240();
        return;
    case 27: case 30: {
        auto ch = kind == 27 ? sub_05d41a0(p) : actor(p, 1);
        if (player(ch)) {
            auto state = at<void*>(ch, 0x1088);
            call<void>(state, 0x230, call<U32>(state, 0x90));
        } else if (npc(ch)) sub_00c01b0(ch);
        return;
    }
    case 28: actor(p, 0); return;
    case 29:
        if (auto n = npc588(p, false)) if (sub_01680f0(n)) forget(n);
        return;
    case 32:
        if (auto pl = sub_05d41a0(p))
            sub_084b110(at<I32>(pl, 0x27d4), at<U32>(e, 0x3c), false, 1, -1);
        return;
    case 34:
        if (ctrl(p, 0) && sub_05df540(p)) {
            ctrl(p, 0)->vf_38();
            if (auto ch = actor(p, 0)) forget(ch);
        }
        return;
    case 39:
        if (auto ch = resolve(at<Handle>(p, 0x278))) call<void>(ch, 0x390, 3);
        return;

    case 43: case 52: case 53: case 54: {
        auto pl = sub_05d41a0(p);
        if (!pl || done) return;
        auto n = npc588(p, true);
        U32 id = kind == 43 ? 0x187bb094 : kind == 52 ? 0xeba1df44 :
                 kind == 53 ? 0xfda33c8a : 0xbafc218b;
        query.dir = axis588(pl);
        if ((sub_05d4110(p)[0x18] & 2) && n)
            query.dir = unit(world588(n).m_pos.m - world588(pl).m_pos.m, query.dir.m);
        if (test(pl, id, false, sub_05d5620(p)))
            call<void>(melee588(pl), 0x50, at<void*>(event, 0x10), n, p, &query.pos);
        return;
    }
    case 44: case 45:
        if ((kind == 44 ? (bits & 3) == 1 : (bits & 2) != 0) && !done && sub_05d41a0(p))
            post(actor(p, 0), npc588(p, true), nullptr, nullptr);
        return;
    case 46: {
        auto pl = sub_05d41a0(p);
        if (pl && !done && test(pl, 0x187bb094, true, sub_05d5620(p))) {
            auto b = actor(p, 1);
            post(actor(p, 0), b ? b : target588(p), actor(p, 2), nullptr);
        }
        return;
    }
    case 47: case 48: case 50: {
        if (done) return;
        U32 id = kind == 47 ? 0xb734df63 : kind == 48 ? 0x36423f26 : 0xff64385d;
        auto pl = sub_05d41a0(p);
        bool fromTarget = !pl;
        if (!pl) pl = target588(p);
        if (!player(pl)) return;
        if (test(pl, id, true, fromTarget ? sub_05d56c0(p) : sub_05d5620(p))) {
            if (fromTarget) call<void>(melee588(pl), 0x40, &query.pos, U32(kind));
            else call<void>(melee588(pl), 0x58, at<void*>(e, 0x10), npc588(p, true),
                            p, &query.pos, bool(flags & 4));
        } else if (fromTarget && query.id == 0x36423f26)
            sub_07be4e0(pad588(pl), query.id, false);
        return;
    }
    case 49: {
        auto pl = sub_05d41a0(p);
        if (!pl || done) return;
        if (!test(pl, 0xc5c40892, false, sub_05d5620(p))) {
            Unk_EventQuery588 fallback = {};
            fallback.id = 0x36423f26;
            fallback.control = sub_05d5620(p);
            if (call<bool>(melee588(pl), 0x150, &fallback)) return;
        }
        npc588(p, true);
        if (!post(actor(p, 0), actor(p, 1), actor(p, 2), nullptr) && ctrl(p, 0))
            ctrl(p, 0)->vf_38();
        return;
    }
    case 55: case 57: case 58: {
        if (g_15dee08[0x32] && !sub_03eb200(g_15d5d40) && at<U64>(p, 0x3b0)) {
            sub_0776d40(&g_1642b90, "Melee abort events not supported in pvp synchronized melee moves: %s", "");
            return;
        }
        auto pl = sub_05d41a0(p);
        if (!pl) return;
        auto pad = pad588(pl);
        auto held = [&](U32 id) { return sub_07be4e0(pad, id, false); };
        if (kind != 58) {
            Unk_NearbySearchRequest req = {};
            auto loc = world588(pl);
            req.m_00 = at<U32>(pl, 0x27d4);
            req.m_08 = &loc;
            req.m_10 = held(0x42f684d3);
            req.m_12 = held(0xcace5954);
            req.m_13 = held(0xf942d520);
            req.m_11 = held(0x4c92a407);
            req.m_14 = true;
            req.m_28 = 1;
            sub_04e8b80(&req);
        }
        if (((flags & 8) && actor(p, 0) != pl) || ((flags & 16) && actor(p, 1) != pl)) return;
        if (kind == 58) {
            if (test(pl, 0x36423f26, true, sub_05d5620(p))) call<bool>(melee588(pl), 0x48, &query.pos);
            return;
        }
        auto mode = addr(pl, 0x2528);
        if (kind == 55 && !sub_04af130(pl) && test(pl, 0x187bb094, true, sub_05d5620(p))) {
            if (!sub_0472b10(mode)[0xce]) call<void>(at<void*>(pl, 0x1088), 0x190);
            if (call<bool>(melee588(pl), 0x30, &query.pos, 0x7595906bu,
                           !call<bool>(melee588(pl), 0x1e8), query.speed)) return;
        }
        auto ch = (Character*)pl;
        if (sub_07be490(pad, 0) <= 0 && !sub_04a56a0(ch) && !held(0x90e7b79c) && !held(0xe83a8507)) {
            sub_04a5c90(ch, true);
            return;
        }
        if (held(0xe83a8507)) {
            sub_07be580(pad, 0x0152af70);
            sub_04a5c90(ch, true);
        }
        sub_0473160(mode, sub_04b14c0(ch), false);
        call<void>(melee588(pl), 0x78, p);
        if (auto c = sub_05d5620(p)) c->vf_d8();
        forget(pl);
        return;
    }
    case 59: case 60: case 61: case 62: {
        auto pl = sub_05d41a0(p);
        if (!pl || done || sub_07be490(pad588(pl), 0) <= .5f) return;
        auto stick = sub_07be3d0(pad588(pl), 0);
        bool flip = sub_05d5620(p)->vf_90();
        auto axis = kind == 59 || kind == 62 ? forwardAxis() : _mm_set_ps(0,0,0,1);
        auto dir = UnkQ_Rotate(world588(pl).m_rot.m, axis);
        if (kind == 62 || ((kind == 60 || kind == 61) && (flip != (kind == 61)))) dir = -dir;
        if (UnkV_Dot3(dir, stick.m)[0] >= .707f)
            post(actor(p, 0), actor(p, 1), actor(p, 2), nullptr);
        return;
    }
    case 63: case 64: case 65: case 66: case 67: case 68: case 69: case 70: {
        if (done) return;
        int i = kind >= 67 ? 0 : 1;
        int point = (kind - 63 + 2) & 3;
        auto ch = actor(p, i);
        Process* other = nullptr;
        Locator loc;
        if (!ch || !ctrl(p, i) || !ctrl(p, i)->field_20.sub_05c6dd0(point, &loc, &other)) return;
        loc.m_pos.m = _mm_blend_ps(loc.m_pos.m, world588(ch).m_pos.m, 2);
        Unk_MeleeProbeResult probe;
        auto& mask = at<U16>(&probe, 0x390);
        mask = (mask & ~12) | ((point & 1) ? 4 : 8);
        saveActor(at<Handle>(&probe, 0x10), ch);
        probe.field_20.SetLocatorWs(loc);
        probe.field_20.sub_0a7c150(frame588(ch));
        saveActor(at<Handle>(&probe, 0x200), other);
        auto a = actor(p, 0);
        if (a) probe.field_00 = world588(a).m_pos;
        post(a, actor(p, 1), actor(p, 2), &probe);
        return;
    }
    case 71:
        if ((bits & 0x24) == 0x24) if (auto b = actor(p, 1)) post(nullptr, b, nullptr, nullptr);
        return;
    case 72:
        if ((bits & 0x44) == 0x44) if (auto a = actor(p, 0)) post(a, nullptr, nullptr, nullptr);
        return;
    case 75: case 76: {
        auto pl = sub_05d41a0(p);
        auto horse = pl ? (Process*)sub_04af130(pl) : nullptr;
        if (!horse) return;
        if (kind == 76) return sub_0669710(horse, nullptr, 0);
        BoundFrame mount(sub_0667200(horse, 0), Unk_Binding{});
        ref = at<BoundFrame>(p, 0x160) = at<BoundFrame>(p, 0x1c0) = mount;
        bool first = bits & 4;
        sub_05d3910(p, mount, true, true);
        for (int i = first ? 0 : 1; i < 3; ++i) if (auto c = ctrl(p, i)) c->vf_70(mount);
        return;
    }
    case 31: case 33: case 36: case 37: case 38: case 41:
    case 42: case 51: case 56: case 73: case 74:
        return;
    default:
        RECON_ASSERT(false, "false && \"Event type not implemented\"", file, "HandleMeleeEvent", 2213);
        return;
    }
}
