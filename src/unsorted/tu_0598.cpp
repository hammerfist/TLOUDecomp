// TU 598. No original source path. [N] "Melee Command Queue" at 0x603d90.
// [I] Player melee move controller. Factory 0x5fc550, vtable 0x14c7560,
// base MoveActionController, size 0xa60. Reconstruction by player10.

#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include <math.h>
#include "unk/game-ai.h"
#include "unk/nd-message-manager.h"
#include <float.h>
#include "unk/ndlib-io.h"
#include "unk/anim-layer.h"
#include "unk/game-net.h"
#include "unk/melee-magnet.h"

using Vec = Unk_Vec4;
using ProbeResult = Unk_MeleeProbeResult;
using Handle = Unk_ProcessHandle;
using Base = MoveActionController;
class Unk_PlayerJoypad;
class ProcessCharacterSyncNew;
void* operator new(size_t);
void* operator new[](size_t);
inline void* operator new(size_t, void* p) { return p; }
extern const uintptr_t vt_14c7560[];
extern void* vt_014e3a80[];
extern uint8_t g_15dee08[], g_15d5d40[];
bool sub_03eb200(void*);
Character* GetPlayer(int);
bool sub_05e18c0(Process*);
struct Unk_05b2d60;
struct Unk_05afd30;
void sub_05ae250(Unk_05b2d60*);
void sub_05af170(Unk_05afd30*);
void sub_05e2ff0(void*);
void sub_05c1c90(void*) __asm__("_ZN16Unk_MeleeHistory4InitEv");
void sub_05af3d0(Unk_05afd30*, Process*);
void sub_05afd50(Unk_05afd30*, intptr_t, uintptr_t, uintptr_t);
void sub_05d5b60(Process*, Character*);
void sub_05aeca0(int32_t*, Character*);
bool sub_05d4840(Process*, Character*);
bool sub_05e1730(Process*, Character*);
void sub_0602e80(void*);
bool sub_05d4220(void*);
void sub_041bc30(Character*, void*);
void sub_04b9c70(ProcessCharacterSyncNew*, Process*);
void* sub_05d4d90(Process*, int);
Clock* sub_0a74fc0();
bool sub_07be550(Unk_PlayerJoypad*, uint32_t);
void* sub_0604930(void*, void*, void*, bool);
bool sub_0603e40(void*, void*, Character*);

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
static inline Character* owner(void* p) { return at<Character*>(p, 0x118); }
static inline void* melee(Character* c) { return at<void*>(c, 0x1170); }
// Only the pointer and id are stored. Preserve the final four bytes of the slot.
static inline void storeHandle(Handle& dst, Handle value)
{
    dst.m_pRec = value.m_pRec;
    dst.m_id = value.m_id;
}
static inline Process* resolve(Handle& h) { return Unk_ProcessFromHandle(h); }
static inline Process* action(void* p) { return resolve(at<Handle>(p, 0x128)); }
// Q14: the same lookups through the handle overload; the call sites that use these read the handle as
// one value, the others as two fields.
static inline Process* resolveH(Handle& h) { return Unk_ProcessFromHandle(h); }
static inline Process* actionH(void* p) { return resolveH(at<Handle>(p, 0x128)); }
static inline int ticks(Character* c) { return at<int>(at<void*>(c, 0xb0), 0x10); }
static inline Unk_14c43f0*& probes(void* p) { return at<Unk_14c43f0*>(p, 0x138); }

// @func 0x005fc550
void* sub_05fc550()
{
    auto p = (uint8_t*)operator new(0xa60);
    new (p) Base;
    at<const uintptr_t*>(p, 0) = vt_14c7560 + 2;
    at<Handle>(p, 0x128) = {};
    probes(p) = nullptr;
    new (p + 0x150) BoundFrame;
    // Q14: the 12-byte clear is written as two stores (store order).
    at<uint64_t>(p, 0x1b0) = 0;
    at<uint32_t>(p, 0x1b8) = 0;
    __builtin_memset(p + 0x2c0, 0, 0x308);
    at<int>(p, 0x5d0) = 0;
    p[0x5d4] = 0;
    at<float>(p, 0x5d8) = -1;
    at<uint64_t>(p, 0x5dc) = 0;
    __builtin_memset(p + 0x5e8, 0, 0x10c);
    at<void*>(p, 0x6f8) = p + 0x5e8;
    at<int>(p, 0x700) = 16;
    sub_05ae250((Unk_05b2d60*)(p + 0x708));
    sub_05af170((Unk_05afd30*)(p + 0x720));
    at<int>(p, 0x990) = 0;
    at<int>(p, 0x9bc) = 0;
    p[0x9c0] = 0;
    at<int>(p, 0x9c4) = 0;
    at<__m128>(p, 0x9a0) = _mm_setzero_ps();
    at<int>(p, 0x9b0) = 0;
    p[0x9c8] = 1;
    new (p + 0x9d0) BoundFrame;
    at<uint64_t>(p, 0xa30) = 0;
    p[0xa38] = 0;
    at<Handle>(p, 0xa40) = {};
    sub_05e2ff0(p + 0xa50);
    at<int>(p, 0xa58) = 0;
    at<int>(p, 0x140) = 1;
    return p;
}

// @func 0x005fc710
Process* sub_05fc710(Character* c) { return call<Process*>(melee(c), 0x1a0); }

// @func 0x005fc720
Handle sub_05fc720(Character* c) { return call<Handle>(melee(c), 0x1a8); }

// @func 0x005fc730
bool sub_05fc730(Character* c)
{
    Process* process = call<Process*>(c, 0x7f8);
    return process && sub_05e18c0(process);
}

// @func 0x005fc750
Handle sub_05fc750(Process* p) { return sub_05ed730(p); }

// @func 0x005fc760
Handle sub_05fc760(Process* p) { return sub_05ed840(p); }

// @func 0x005fc770
void* sub_05fc770(Character* c) { return call<void*>(melee(c), 0x1b8); }

// @func 0x005fc780
const void* sub_05fc780(Character* c) { return call<void*>(melee(c), 0x1b8); }

// @func 0x005fc790
void sub_05fc790()
{
    if (GetPlayer(0)) call<void>(melee(GetPlayer(0)), 0x110);
    if (GetPlayer(1)) call<void>(melee(GetPlayer(1)), 0x110);
}

static inline void destroy(void* p)
{
    at<const uintptr_t*>(p, 0) = vt_14c7560 + 2;
    if (probes(p)) {
        delete probes(p);
        probes(p) = nullptr;
    }
    at<uint32_t>(p, 0x938) = 0;
    at<uint32_t>(p, 0x820) = 0;
    at<void**>(p, 0) = vt_014e3a80 + 2;
    sub_0c7ea10((Unk_Allocator*)addr(p, 0x10));
}

// @func 0x005fc7f0
void sub_05fc7f0(void* p) { destroy(p); }

// @func 0x005fc860
void sub_05fc860(void* p)
{
    destroy(p);
    operator delete(p);
}

// @func 0x005fc8d0
void sub_05fc8d0(Base* p, Character* player, PlayerMoveSequencer* seq)
{
    probes(p) = sub_05a97b0();
    p->Base::vf_10(player, seq);
    at<uint64_t>(p, 0x1b0) = 0;
    sub_05c1c90(addr(p, 0x1bc));
    sub_05af3d0((Unk_05afd30*)addr(p, 0x720), (Process*)player);
}

// @func 0x005fc930
void sub_05fc930(Base* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    p->Base::vf_18(delta, lo, hi);
    auto relocate = [&](int off) {
        auto& ptr = at<uintptr_t>(p, off);
        if (ptr && ptr >= lo && ptr < hi) ptr += delta;
    };
    relocate(0x138);
    relocate(0x6f8);
    sub_05afd50((Unk_05afd30*)addr(p, 0x720), delta, lo, hi);
}

// @func 0x005fcf90
bool sub_05fcf90(void*) { return false; }

// @func 0x005fe680
void sub_05fe680(void*) {}

// @func 0x005fe690
void sub_05fe690(void* p)
{
    if (Process* a = action(p)) sub_05d5b60(a, owner(p));
}

// @func 0x005fe730
void sub_05fe730(void* p)
{
    sub_05aeca0((int32_t*)addr(p, 0x708), owner(p));
    sub_05afe30((Unk_05afd30*)addr(p, 0x720), (Process*)owner(p));
}

// @func 0x005fe770
void sub_05fe770(void*) {}

// @func 0x005fe780
bool sub_05fe780(void* p)
{
    Process* a = actionH(p);
    return a && sub_05d4840(a, owner(p));
}

// @func 0x005feaf0
void sub_05feaf0(void* p)
{
    sub_0602e80(p);
    void* field = addr(p, 0xa50);
    if (sub_05d4220(field)) {
        sub_041bc30(owner(p), field);
        uint64_t empty;
        sub_05e2ff0(&empty);
        at<uint64_t>(p, 0xa50) = empty;
    }
}

// @func 0x005fed40
void sub_05fed40(void*) {}

// @func 0x005fed50
void sub_05fed50(void* p, const int* time) { at<int>(p, 0x1b0) = *time; }

// @func 0x005fed60
void sub_05fed60(void* p, const int* time) { at<int>(p, 0x1b4) = *time; }

// @func 0x005fed70
bool sub_05fed70(void* p)
{
    return !call<bool>(p, 0x130) && ticks(owner(p)) - at<int>(p, 0x1b4) > 3000;
}

// @func 0x005fedb0
void sub_05fedb0(void* p)
{
    if (Process* a = action(p)) {
        sub_04b9c70((ProcessCharacterSyncNew*)a, (Process*)owner(p));
        storeHandle(at<Handle>(p, 0x128), {});
    }
    at<int>(p, 0x140) = 1;
}

// @func 0x005fee60
bool sub_05fee60(void* p)
{
    Process* a = actionH(p);
    return a && sub_05e1730(a, owner(p));
}

// @func 0x005ff8f0
void sub_05ff8f0(void* p) { probes(p)->vf_10((NdGameObject*)owner(p), nullptr, 0, 6); }

// @func 0x005ff920
void sub_05ff920(void* p) { probes(p)->vf_18(); }

// @func 0x005ff930
bool sub_05ff930(void* p)
{
    bool network = g_15dee08[0x32] && !sub_03eb200(g_15d5d40);
    return g_15f8988[0x2c] && !network && call<bool>(p, 0x178);
}

// @func 0x005ff990
void* sub_05ff990(void* p) { return addr(p, 0x720); }

// @func 0x005ffee0
bool sub_05ffee0(void* p, void* input) { return sub_0603e40(addr(p, 0x2c0), input, owner(p)); }

// @func 0x005fff00
void sub_05fff00(void* p)
{
    for (int i = 0; i < 16; ++i) at<bool>(p, 0x2ec + i * 0x30) = true;
}

// @func 0x005fff80
void sub_05fff80(void* p) { ++at<int>(p, 0x140); }

// @func 0x005fff90
int sub_05fff90(void* p) { return at<int>(p, 0x140); }

// @func 0x00600360
bool sub_0600360(void* p)
{
    Process* a = actionH(p);
    if (!a) return false;
    auto* rec = sub_05d4110(a);
    return rec && (rec[0x18] & 0x40) && sub_05d51c0(a) == owner(p);
}

// @func 0x00600410
bool sub_0600410(void* p)
{
    Process* a = actionH(p);
    return a && (sub_05d4110(a)[0x18] & 2);
}

// @func 0x006004b0
void sub_06004b0(void* p) { call<void>(p, 0xe0); }

// @func 0x006004c0
ProbeResult sub_06004c0(void* p, NdGameObject* target)
{
    return probes(p)->vf_28((NdGameObject*)owner(p), target, 1, false);
}

// @func 0x00600500
ProbeResult sub_0600500(void* p, NdGameObject* source, NdGameObject* target)
{
    return probes(p)->vf_28(source, target, 1, false);
}

// @func 0x00600530
Process* sub_0600530(void* p) { return actionH(p); }

// @func 0x006005c0
Handle sub_06005c0(void* p) { return at<Handle>(p, 0x128); }

// @func 0x006005d0
void* sub_06005d0(void* p) { return addr(p, 0x1bc); }

// @func 0x006005e0
const void* sub_06005e0(void* p) { return addr(p, 0x1bc); }

// @func 0x006005f0
Character* sub_06005f0(void* p)
{
    Process* a = call<Process*>(p, 0x1a0);
    if (!a) return nullptr;
    Character* actor = sub_05d51c0(a);
    Character* c = owner(p);
    Character* other = sub_05d51e0(a);
    // The partner of the owner: the second participant when the owner is the first.
    if (actor == c) return other;
    return other == owner(p) ? sub_05d51c0(a) : nullptr;
}

// @func 0x00600660
void sub_0600660(void* p) { ++at<int>(p, 0x5d0); }

// @func 0x00600670
void sub_0600670(void* p) { at<int>(p, 0x5d0) = 0; }

// @func 0x00600680
int sub_0600680(void* p)
{
    return ticks(owner(p)) - at<int>(p, 0x1b0) <= 299 ? at<int>(p, 0x5d0) : 0;
}

// @func 0x00600880
bool sub_0600880(void* p)
{
    return at<int>(sub_0a74fc0(), 0x10) - at<int>(p, 0x5dc) < int(at<float>(p, 0x5e0) * 300);
}

// @func 0x006008c0
void sub_06008c0(void* p, float duration)
{
    at<int>(p, 0x5dc) = at<int>(sub_0a74fc0(), 0x10);
    at<float>(p, 0x5e0) = duration;
    if (g_15f8988[0x36]) at<BoundFrame>(owner(p), 0xd0).GetLocatorWs();
}

// @func 0x00600a20
bool sub_0600a20(void* p)
{
    auto* a = call<Process*>(p, 0x1a0);
    return !a || sub_05d4d90(a, 0x37);
}

// @func 0x00600d50
float sub_0600d50(void* p) { return at<float>(p, 0x5d8); }

// @func 0x00600d60
void sub_0600d60(void* p, float value) { at<float>(p, 0x5d8) = value; }

// @func 0x00600d70
void sub_0600d70(void*) {}

// @func 0x00600d80
void sub_0600d80(void*) {}

// @func 0x00600e90
bool sub_0600e90(void* p)
{
    auto* a = call<Process*>(owner(p), 0x7f8);
    return a && sub_05d4d90(a, 0x29);
}

// @func 0x00600ed0
bool sub_0600ed0(void* p)
{
    if (!g_15dee08[0x32]) return false;
    auto* a = call<Process*>(owner(p), 0x7f8);
    return a && !sub_05d4d90(a, 0x2a);
}

// @func 0x006010c0
uint32_t sub_06010c0(void* p)
{
    uint32_t first = sub_0be8750(0xb4837d9b, at<int>(owner(p), 0x27d4), true);
    return sub_0be8750(first, at<int>(p, 0x990), true);
}

// @func 0x00601100
uint32_t sub_0601100(void* p)
{
    ++at<int>(p, 0x990);
    return call<uint32_t>(p, 0x250);
}

// @func 0x00601110
void* sub_0601110(void* p) { return addr(p, 0x708); }

// @func 0x00601120
bool sub_0601120(void* p, void* input)
{
    if (sub_07be550(&at<Unk_PlayerJoypad>(owner(p), 0x1cb0), 0xeba1df44)) return false;
    alignas(16) uint8_t tmp[0x4d0];
    sub_0604930(tmp, p, input, false);
    return at<void*>(tmp, 0xe0) != nullptr;
}

// @func 0x00601180
void sub_0601180(void* p, Process* process)
{
    Handle& h = at<Handle>(p, 0xa40);
    h.m_pRec = nullptr;
    h.m_id = 0;
    auto* other = (Process*)sub_07be670(process);
    if (other && g_1645f10.sub_07ce550(at<uint8_t>(owner(p), 0x178), at<uint8_t>(other, 0x178))) {
        storeHandle(h, Handle{other->m_pHandle, other->field_8c});   // both words read first [V 0x6011d5]
    }
}

// @func 0x00601360
bool sub_0601360(void* p)
{
    auto& h = at<Handle>(p, 0xa40);
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// @func 0x00603d90
void sub_0603d90(void* queue)
{
    const char* heading = "===== Melee Command Queue =====\n";
    sub_0c84610(2);
    sub_0c84640(heading);
    for (int i = 0; i < 16; ++i) {
        auto* e = addr(queue, 0x30 * i);
        if (!at<int>(e, 0) || e[0x2c]) continue;
        sub_0c84610(2);
        sub_0c84640("%s : %f - %f\n", "", at<float>(e, 0x24), at<float>(e, 0x28));
    }
    sub_0c84610(2);
    sub_0c84640(heading);
}

// @func 0x006045d0
void* sub_06045d0(void* p) { return at<void*>(p, 0x20); }

// @func 0x006045e0
void* sub_06045e0(void* p) { return at<void*>(p, 0x28); }

Locator sub_074a020(int);
bool sub_0841560(Unk_NdMessageManager*, uint32_t);
bool sub_05e01a0(Process*, int);
void sub_0603130(void*, Character*);
bool sub_0601a90(void*, Vec*, Vec*, uint8_t);
ProbeResult* sub_06023b0(ProbeResult*, void*, Vec*, Vec*, bool, float);
static inline Vec pos(void* o) { return at<BoundFrame>(o, 0xd0).GetLocatorWs().m_pos; }
static inline float distance(void* a, void* b)
{
    Vec origin = pos(a);
    __m128 d = pos(b).m - origin.m;
    return UnkV_SafeSqrt(UnkV_Dot3(d, d))[0];
}
// Q14: the original adds the swapped pair as `vaddps x, swapped, t` here.
static inline __m128 distanceV(void* a, void* b)
{
    Vec origin = pos(a);
    __m128 d = pos(b).m - origin.m;
    return UnkV_SafeSqrt(UnkV_Dot3P(d, d));
}
static inline __m128 normalize(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
static inline Process* targetOf(const ProbeResult& r)
{
    return Unk_ProcessFromHandle(r.field_10.m_pRec, r.field_10.m_id);
}
#include "unk/player-melee-action.h"
static inline void accept(void* p, Unk_Action598& result)
{
    at<int>(p, 0x140) = 1;
    sub_05dfc70(&result);
    sub_05fff00(p);
}

// @func 0x00601720
bool sub_0601720(void* p, Vec* dir, const void* pack, ProbeResult* probe, bool flag, void* extra, float)
{
    Unk_Request598 request;
    request.player = owner(p);
    request.target = targetOf(*probe);
    request.other = sub_05ed0d0((Process*)owner(p), request.target);
    request.useOther = true;
    request.probe = *probe;
    request.dir = *dir;
    request.flag = flag;
    request.extra = extra;
    Unk_Action598 result;
    sub_05e98b0(&result, &request, pack);
    if (!result.record) return false;
    Process* target = result.target;
    if (target) {
        uint32_t bit = at<uint32_t>(&g_15790d0, 0x14);
        auto* type = at<void*>(target, 0x38);
        if ((at<uint64_t>(type, 0x20 + (bit >> 6) * 8) & (1ull << (bit & 63))) &&
            call<bool>(target, 0xce0) && !sub_04a12f0(owner(p))) {
            switch (*result.record) {
            case 0x8651cc95: case 0xf3c8f8d0: case 0xf8fb7978: case 0x0f463dd4:
                break;
            default:
                sub_0841560((Unk_NdMessageManager*)(g_1512d60 + at<uint32_t>(owner(p), 0x27d4) * 0x1d0), 0x5b4a1739);
            }
        }
    }
    accept(p, result);
    return true;
}

// @func 0x005fc9b0
bool sub_05fc9b0(void* p, Vec* dir, uint32_t id, bool flag, float radius)
{
    if (g_15f8988[0x28] || g_15f8988[0x29]) return call<bool>(p, 0x288, dir);
    Vec start = pos(owner(p));
    auto first = call<ProbeResult>(p, 0xa8, dir, &start, false, radius);
    Process* c = (Process*)owner(p);
    auto* pack = sub_05ec450(id, c, targetOf(first));
    start = pos(owner(p));
    auto probe = call<ProbeResult>(p, 0xa8, dir, &start, false, radius);
    return sub_0601720(p, dir, pack, &probe, flag, nullptr, radius);
}

// @func 0x005fcb80
bool sub_05fcb80(void* p, Vec* dir, Vec* start, float radius)
{
    auto probe = call<ProbeResult>(p, 0xa8, dir, start, false, radius);
    Process* target = targetOf(probe);
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.dir = *dir;
    request.probe = probe;
    Unk_Action598 result;
    sub_05e98b0(&result, &request, sub_05ec450(0x1e1f36d6, nullptr, nullptr));
    if (!result.record) return false;
    accept(p, result);
    return true;
}

// @func 0x005fce40
bool sub_05fce40(void* p, Vec* dir, uint8_t kind)
{
    switch (sub_0a7f240((Process*)owner(p))) {
    case 0x812ac4c3: case 0xe1939f43: case 0xf60bc7de:
        break;
    case 0xbc9990a7:
        if (Process* a = sub_05fc710(owner(p))) {
            const uint8_t* info = sub_05d4110(a);
            bool special = uint8_t(kind - 0x2f) <= 1;
            if (special && (info[0x18] & 2)) return false;
            bool allow = sub_05d4d90(a, 0x37) != nullptr;
            if (special && sub_05d4d90(a, 0x3a)) allow = true;
            if (!allow) return false;
        }
        break;
    default: return false;
    }
    Vec start = pos(owner(p)), heading(*dir);
    if (!sub_0601a90(p, &start, &heading, kind)) return false;
    at<int>(p, 0x140) = 1;
    return true;
}

// @func 0x005fe820
ProbeResult* sub_05fe820(ProbeResult* out, void* p, Vec* dir, Vec* from, bool flag, float radius)
{
    sub_06023b0(out, p, dir, from, flag, radius);
    if (radius > 0 && !targetOf(*out) && !call<Process*>(p, 0x1a0)) {
        auto q = sub_074a020(at<int>(owner(p), 0x27d4)).m_rot.m;
        __m128 axis = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], 0, -(q[0]*q[0] + q[1]*q[1]), 0);
        Vec fallback(normalize(axis + axis + _mm_setr_ps(0, 0, 1, 0), dir->m));
        alignas(16) uint8_t tmp[sizeof(ProbeResult)];
        *out = *sub_06023b0((ProbeResult*)tmp, p, &fallback, from, flag, radius);
    }
    return out;
}

// @func 0x005ff9a0
bool sub_05ff9a0(void* p)
{
    switch (sub_0a7f240((Process*)owner(p))) {
    case 0xc6766de4: case 0xd5e3b1db: case 0xd69dcc37:
    case 0x12d842c0: case 0x3494d726: case 0x492861a1:
    case 0x812ac4c3: case 0xe1939f43: case 0xf60bc7de:
        return true;
    case 0xbc9990a7:
        // Q14: Use the same success path when the action is absent or its flag is clear.
        if (auto* a = action(p)) {
            if (sub_05d4110(a)[0x18] & 4) return false;
        }
        return true;
    default: return false;
    }
}

// @func 0x00602f60
Process* sub_0602f60(void* p)
{
    Unk_NpcManagerAccess access;
    uint32_t n = access.m_pMgr->m_numNpc;
    Process* best = nullptr;
    __m128 nearest = _mm_set1_ps(FLT_MAX);
    for (uint32_t i = 0; i < n; ++i) {
        auto* npc = sub_00c9250(access.m_pMgr, i);
        // INFERRED: slot 0xb90 returns a Process* (compared after an upcast of the owner;
        // the original keeps the loaded owner, not the call result, for the position).
        if (!npc || call<Process*>(npc, 0xb90) != owner(p)) continue;
        __m128 d = distanceV(owner(p), npc);
        // The distance stays a splatted vector: the compare is the sign of nearest - d.
        if (!_mm_movemask_ps(_mm_sub_ps(nearest, d))) {
            best = npc;
            nearest = d;
        }
    }
    return best;
}

// @func 0x005ffae0
bool sub_05ffae0(void* p)
{
    if (at<bool>(g_156a488, 0x352c)) return false;
    if (sub_0a7f180((Process*)owner(p), 0xbc9990a7)) return true;
    int last = at<int>(p, 0x1b0);
    if (last > 0) {
        int now = ticks(owner(p));
        float age = (now - last) / 300.0f;
        if (age < 10 && fabsf(age + (now - at<int>(owner(p), 0x1460)) / -300.0f) > 1) return true;
    }
    Process* npc = sub_0602f60(p);
    return npc && distance(owner(p), npc) <= 6;
}

// @func 0x005ffc60
Process* sub_05ffc60(void* p)
{
    Process* npc = sub_0602f60(p);
    return npc && distance(owner(p), npc) <= 8 ? npc : nullptr;
}

static inline void refresh(void* queue, Character* player)
{
    int frame = at<int>(g_156a480, 0x30);
    if ((at<float>(at<void*>(&g_1524a70, 0x18), 0x60) != 0 ||
         at<bool>(at<void*>(&g_1524a70, 0x20), 0x1a)) && at<int>(queue, 0x300) != frame) {
        at<int>(queue, 0x300) = frame;
        at<float>(queue, 0x304) = at<int>(sub_0a74fc0(), 0x10) / 300.0f;
        sub_0603130(queue, player);
    }
}

// @func 0x005ffd40
void sub_05ffd40(void* p)
{
    auto* c = owner(p);
    bool active = sub_05ae270(addr(p, 0x708), (Process*)c);
    struct Flags { uint8_t bits01 : 2; uint8_t bit2 : 1; uint8_t rest : 5; };
    at<Flags>(c, 0x5f0).bit2 = active;
    refresh(addr(p, 0x2c0), owner(p));
}

// @func 0x005ffe10
Vec sub_05ffe10(void* p, const Vec* fallback)
{
    Vec v = sub_07be3d0(&at<Unk_PlayerJoypad>(owner(p), 0x1cb0), 0);
    if (at<uint32_t>(p, 0x2c0)) v = at<Vec>(p, 0x2d0);
    return normalize(v.m, fallback->m);
}

// @func 0x006006b0
Process* sub_06006b0(void* p)
{
    auto id = at<uint32_t>(g_15f5110, 0x1fc);
    if (id) {
        auto* c = (Process*)sub_07be670(sub_0a7a3d0(&g_1769bb0, id));
        if (c) return c;
    }
    {
        Unk_NpcManagerAccess access;
        uint32_t n = access.m_pMgr->m_numNpc;
        for (uint32_t i = 0; i < n; ++i) {
            Process* npc = sub_00c9250(access.m_pMgr, i);
            if (!npc) continue;
            Process* a = call<Process*>(npc, 0x7f8);
            if (a && resolve(at<Handle>(a, 0x248)) == (Process*)owner(p)) return npc;
        }
    }
    return sub_0602f60(p);
}

// @func 0x00600d90
void sub_0600d90(void* p)
{
    auto* a = call<Process*>(owner(p), 0x7f8);
    if (!a) return;
    Unk_NpcManagerAccess access;
    uint32_t n = access.m_pMgr->m_numNpc;
    for (uint32_t i = 0; i < n; ++i) {
        auto* npc = (Character*)sub_00c9250(access.m_pMgr, i);
        if (!npc || !sub_05ec880(npc) || sub_05d4840(a, npc)) continue;
        void* obj = at<void*>(at<void*>(at<void*>(npc, 0x610), 8), 0x18);
        call<void>(call<void*>(obj, 0xe0), 8);
    }
}

// @func 0x00600f20
bool sub_0600f20(void* p)
{
    Unk_NpcManagerAccess access;
    uint32_t n = access.m_pMgr->m_numNpc;
    for (uint32_t i = 0; i < n; ++i) {
        auto* npc = sub_00c9250(access.m_pMgr, i);
        auto* a = call<Process*>(npc, 0x7f8);
        if (a && resolveH(at<Handle>(a, 0x248)) == (Process*)owner(p) &&
            (sub_05e01a0(a, 0x2f) || sub_05e01a0(a, 0x32) || sub_05e01a0(a, 0x33))) return true;
    }
    return false;
}

// @func 0x00601200
bool sub_0601200(void* p)
{
    auto* target = resolveH(at<Handle>(p, 0xa40));
    if (!target) return false;
    Unk_Action598 result;
    sub_0604930(&result, p, target, true);
    if (!result.record) return false;
    accept(p, result);
    return true;
}

// @func 0x00602e80
void sub_0602e80(void* p)
{
    if (auto* a = action(p)) {
        if (sub_05d4220(addr(a, 0x3b0))) at<uint64_t>(p, 0xa50) = at<uint64_t>(a, 0x3b0);
        sub_04b9c70((ProcessCharacterSyncNew*)a, (Process*)owner(p));
        storeHandle(at<Handle>(p, 0x128), {});
    }
}

const Unk_JoypadCommand* sub_07be4b0(Unk_PlayerJoypad*, uint32_t);
bool sub_04a5b70(Character*);
void sub_05e38e0(void*);
void sub_011c3f0(void*, bool);
void* LookupPointerOrDefault(uint32_t, void*);

struct Unk_Command598
{
    uint32_t id;
    uint8_t pad_04[12];
    Vec dir;
    float strength, start, end;
    bool consumed;
    uint8_t pad_2d[3];

    bool overlaps(float lo, float hi, float now) const
    {
        if (start >= lo && start <= hi) return true;
        float release = end == 0 ? now : end;
        return (!(release < lo || (lo < start && hi < release))) || (hi >= start && release >= hi);
    }
};
using Cmd = Unk_Command598;
static_assert(sizeof(Cmd) == 0x30, "command queue stride");
static inline Cmd* findFirst(Cmd* q, uint32_t id)
{
    for (int i = 0; i < 16; ++i) if (q[i].id == id) return &q[i];
    return nullptr;
}

static inline void closeCommand(Cmd* q, uint32_t id, float now)
{
    auto* entry = findFirst(q, id);
    if (entry && entry->end == 0) entry->end = now;
}

// @func 0x00603920
void sub_0603920(Cmd* q, uint32_t id, Vec* dir, bool hold, float strength, float now)
{
    if (hold) {
        Cmd* entry = findFirst(q, id);
        if (entry && entry->end == 0 && !entry->consumed) {
            entry->dir = *dir;
            entry->strength = strength;
            return;
        }
    }
    for (int i = 15; i > 0; --i) {
        q[i].id = q[i-1].id;
        q[i].dir = q[i-1].dir;
        __builtin_memcpy(&q[i].strength, &q[i-1].strength, 13);
    }
    q->id = id;
    q->dir = *dir;
    q->strength = strength;
    q->start = now;
    q->end = hold ? 0 : now;
    q->consumed = false;
}

// @func 0x00603ab0
void sub_0603ab0(Cmd* q, Unk_PlayerJoypad* pad, uint32_t id, Vec* dir, float strength, float now)
{
    const auto* command = sub_07be4b0(pad, id);
    bool hold = command != nullptr;
    if (command) {
        auto* list = command->m_buttons;
        for (uint32_t i = 0; i < (uint32_t)list->m_count; ++i) {
            if (list->m_items[i].m_type != 2) { hold = false; break; }
        }
    }
    if (sub_07be4e0(pad, id, false)) sub_0603920(q, id, dir, hold, strength, now);
    else if (hold) closeCommand(q, id, now);
}

// @func 0x00603130
void sub_0603130(void* queue, Character* player)
{
    auto* q = (Cmd*)queue;
    auto* pad = &at<Unk_PlayerJoypad>(player, 0x1cb0);
    float now = ticks(player) / 300.0f;
    Vec dir = sub_07be3d0(pad, 0);
    float strength = sub_07be490(pad, 0);
    auto tap = [&](uint32_t id) {
        if (sub_07be4e0(pad, id, false)) sub_0603920(q, id, &dir, false, strength, now);
    };
    auto update = [&](uint32_t id) { sub_0603ab0(q, pad, id, &dir, strength, now); };
    if (sub_07be4e0(pad, 0x187bb094, false)) {
        uint32_t id = sub_0a7f180((Process*)player, 0x812ac4c3) ? 0xb734df63 : 0x187bb094;
        sub_0603920(q, id, &dir, false, strength, now);
    }
    if (sub_07be4e0(pad, 0x34c51705, false)) sub_0603920(q, 0x34c51705, &dir, true, strength, now);
    else closeCommand(q, 0x34c51705, now);
    tap(0xff64385d);
    update(0xb734df63);
    update(0x36423f26);
    update(0xc5c40892);
    update(0x2dd95e4a);
    tap(0x5a1788f7);
    tap(0xeba1df44);
    tap(0xfda33c8a);
    tap(0xbafc218b);
    update(0xe94cb3fb);
    update(0x5d9093b4);
    if (g_15f8988[0x22]) sub_0603d90(queue);
}

static inline bool interrupts(uint32_t id, uint32_t other)
{
    switch (id) {
    case 0x187bb094: return other != 0x34c51705;
    case 0xb734df63: return other != 0xc5c40892 && other != 0x36423f26;
    case 0x36423f26: return other != 0xc5c40892;
    case 0xc5c40892: case 0xfda33c8a: case 0xff64385d: case 0x34c51705: case 0x5a1788f7: return true;
    default: return false;
    }
}

// @func 0x006041f0
Cmd* sub_06041f0(Cmd* q, uint32_t id, bool strict, float start, float end, float now, float start2, float end2)
{
    Cmd* found = nullptr;
    int index = 0;
    for (int i = 0; i < 16; ++i) {
        if (q[i].consumed) continue;
        if (q[i].id == id) {
            if (q[i].overlaps(start, end, now)) {
                found = &q[i];
                index = i;
                break;
            }
        } else if (strict && interrupts(id, q[i].id)) {
            break;
        }
    }
    if (start2 > 0) {
        for (int i = index + 1; i < 16; ++i)
            if (q[i].id == id && q[i].overlaps(start2, end2, now)) return found;
        return nullptr;
    }
    return found;
}

// @func 0x00603e40
bool sub_0603e40(void* queue, void* input, Character* player)
{
    if (!input || !player) return false;
    refresh(queue, player);
    float now = ticks(player) / 300.0f;
    float start = now - at<float>(g_15f8988, 0x10), end = now;
    float start2 = 0, end2 = 0;
    void*& anim = at<void*>(input, 0x48);
    float phase = anim ? call<float>(anim, 0x48) : 0;
    float duration = anim ? call<float>(anim, 0x50) : 0;
    auto window = [&](int off, float& lo, float& hi) {
        void*& record = at<void*>(input, off);
        if (!record || !anim) return;
        float a = sub_05d2340(record, duration);
        float b = sub_05d23c0(record, duration);
        if (a < -100000) a = 0;
        if (b > 100000) b = duration;
        float inv = 1.0f / call<float>(anim, 0x88);
        lo = now - (phase - a) / inv / 30;
        float latest = now - (phase - b) / inv / 30;
        hi = lo > latest ? lo : latest;
    };
    window(0x38, start, end);
    window(0x40, start2, end2);
    auto* match = sub_06041f0((Cmd*)queue, at<uint32_t>(input, 0), at<bool>(input, 0x30),
                               start, end, now, start2, end2);
    if (!match) return false;
    at<Vec>(input, 0x10).m = normalize(match->dir.m, at<Vec>(input, 0x20).m);
    at<float>(input, 0x50) = match->strength;
    return true;
}

template<class T> struct Unk_List598
{
    uint32_t count, capacity;
    T* data;
    void add(T value)
    {
        RECON_ASSERTF(count < capacity, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", count, capacity);
        data[count++] = value;
    }
};
using Ids = Unk_List598<uint32_t>;
using Visited = Unk_List598<const void*>;
using Select598 = void*(*)(void*);

// @func 0x006045f0
bool sub_06045f0(void* p, const void* record, Ids* ids, Visited* seen, Select598 select, bool nested)
{
    if (!record || !select) return false;
    for (uint32_t i = 0; i < seen->count; ++i) if (seen->data[i] == record) return true;
    if (seen->count == seen->capacity) return true;
    seen->add(record);
    void* info = select((void*)record);
    if (!info || (nested && !(at<float>(info, 0x1c) < 0.01))) return false;
    ids->add(at<uint32_t>(info, 8));
    auto*& branches = at<void*>(record, 0x40);
    if (!branches) return true;
    auto** entry = at<void**>(branches, 0);
    for (uint32_t i = 0; i < at<uint32_t>(branches, 8); ++i) {
        auto* branch = entry[i];
        if (at<uint32_t>(branch, -4) != 0xb2a07891) continue;
        auto* tree = at<void*>(branch, 0x10);
        if (!tree) continue;
        // [V] Advance walks the nested lists with a 24-byte record per depth.
        alignas(8) uint8_t iter[0xd0];
        at<int>(iter, 0xc0) = 0;
        at<uint64_t>(iter, 0xc8) = 0;
        at<void*>(iter, 0) = tree;
        at<void*>(iter, 8) = at<void*>(at<void*>(tree, 0x10), 8);
        at<void*>(iter, 16) = at<void*>(at<void*>(tree, 0x18), 0);
        auto endValues = [&]() {
            void* values = at<void*>(at<void*>(iter, 0), 0x10);
            return at<uint32_t*>(values, 8) + at<int>(values, 0);
        };
        auto endChildren = [&]() {
            void* children = at<void*>(at<void*>(iter, 0), 0x18);
            return at<void**>(children, 0) + at<uint32_t>(children, 8);
        };
        if (at<void*>(iter, 8) == endValues() && at<void*>(iter, 16) != endChildren()) sub_011c3f0(iter, false);
        while (at<void*>(iter, 8) != endValues() || at<void*>(iter, 16) != endChildren()) {
            int depth = at<int>(iter, 0xc0);
            uint32_t id = *at<uint32_t*>(iter, 8 + depth * 24);
            sub_06045f0(p, LookupPointerOrDefault(id, nullptr), ids, seen, select, true);
            sub_011c3f0(iter, true);
        }
    }
    return true;
}

// @func 0x00600920
void sub_0600920(void* p, uint32_t id, Ids* ids)
{
    if (!call<bool>(p, 0xa0)) return;
    auto* record = sub_05d4110(call<Process*>(p, 0x1a0));
    Select598 select = nullptr;
    if (sub_05d51c0(call<Process*>(p, 0x1a0)) == owner(p) && at<void*>(record, 0x20) &&
        at<uint32_t>(at<void*>(record, 0x20), 8) == id) select = sub_06045d0;
    else if (at<void*>(record, 0x28) && at<uint32_t>(at<void*>(record, 0x28), 8) == id) select = sub_06045e0;
    Visited seen = {0, ids->capacity, nullptr};
    if (seen.capacity) seen.data = new const void*[seen.capacity];
    sub_06045f0(p, record, ids, &seen, select, false);
}

// @func 0x00604930
void* sub_0604930(void* out, void* p, void* target, bool keepFlag)
{
    auto* player = owner(p);
    if (!target || !(at<float>(player, 0x28b4) > at<float>(player, 0x28bc)) ||
        !g_1645f10.sub_07ce550(at<uint8_t>(player, 0x178), at<uint8_t>(target, 0x178)) ||
        call<bool>(target, 0x6c0) || sub_0a7f180((Process*)target, 0xea3f5816)) {
        sub_05e38e0(out);
        return out;
    }
    sub_04a5b70(owner(p));
    Unk_Request598 request;
    request.player = owner(p);
    request.target = (Process*)target;
    request.field_3c0 = (uintptr_t)call<Process*>(p, 0x1a0);
    request.probe = probes(p)->vf_28((NdGameObject*)owner(p), (NdGameObject*)target, 0, true);
    request.flag = false;
    request.useOther = true;
    Vec point = pos(target);
    auto delta = _mm_blend_ps(point.m - pos(owner(p)).m, _mm_setzero_ps(), 10);
    uint8_t f40 = g_15f8988[0x40], f3f = g_15f8988[0x3f];
    g_15f8988[0x40] = 0;
    request.dir.m = normalize(delta, _mm_setr_ps(0, 0, 1, 0));
    if (!keepFlag) g_15f8988[0x3f] = 0;
    sub_05e98b0((Unk_Action598*)out, &request, sub_05ec450(0x097eef5b, nullptr, nullptr));
    g_15f8988[0x40] = f40;
    g_15f8988[0x3f] = f3f;
    return out;
}

bool sub_05ca0d0(Process*);
uint32_t sub_05ee770(uint32_t*, uint32_t);
void sub_05e2ba0(const void*, void*, float, float, float);
static inline __m128 forward(__m128 q)
{
    float yz = q[1]*q[2] - q[3]*q[0];
    __m128 v = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], yz, -(q[0]*q[0] + q[1]*q[1]), yz);
    return v + v + _mm_setr_ps(0, 0, 1, 0);
}
static inline Handle handle(Process* o)
{
    return o ? Handle{o->m_pHandle, o->field_8c} : Handle{};
}

// @func 0x005fd650
bool sub_05fd650(void* p, const void* pack, Process* target, void*, Vec* dir, bool reverse)
{
    Process* self = (Process*)owner(p);
    auto probe = probes(p)->vf_28((NdGameObject*)self, (NdGameObject*)target, 0, false);
    Unk_Request598 request;
    request.player = (Character*)(reverse ? target : self);
    request.target = reverse ? self : target;
    request.other = sub_05ed0d0((Process*)request.player, request.target);
    request.useOther = true;
    request.probe = probe;
    request.dir = *dir;
    Unk_Action598 result;
    sub_05e98b0(&result, &request, pack);
    if (!result.record) return false;
    sub_05dfc70(&result);
    sub_05fff00(p);
    return true;
}

// @func 0x005fd8c0
bool sub_05fd8c0(void* p, Process* target)
{
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.probe = call<ProbeResult>(p, 0x198, owner(p), target);
    auto* player = owner(p);
    __m128 v = _mm_blend_ps(at<__m128>(player, 0x230), _mm_setzero_ps(), 10);
    auto loc = at<BoundFrame>(player, 0xd0).GetLocatorWs();
    request.dir.m = normalize(v, forward(loc.m_rot.m));
    Unk_Action598 result;
    sub_05e98b0(&result, &request, sub_05ec450(0x873eb50f, nullptr, nullptr));
    if (!result.record) return false;
    sub_05dfc70(&result);
    return true;
}

struct Unk_AnimRef598
{
    Process* object;
    const Unk_AnimStateLayer* layer;
    Unk_AnimStateInstance* instance;
};

// @func 0x006022d0
Unk_AnimRef598 sub_06022d0(Handle* source)
{
    if (at<int>(source, 0x1c) != 1) return {};
    Process* object = Unk_ProcessFromHandleNoMark(source->m_pRec, source->m_id);
    if (!object) return {};
    auto* control = sub_07dcc00((NdGameObject*)object);
    if (!control) return {};
    const auto* layer = sub_09fabc0(control, at<uint32_t>(source, 0x10));
    if (!layer) return {};
    auto* instance = sub_09cdf30(const_cast<Unk_AnimStateLayer*>(layer), at<uint32_t>(source, 0x14));
    return {object, layer, instance};
}

// @func 0x005fe280
int sub_05fe280(void* p, void* input)
{
    auto& record = at<const void*>(p, 0x9a0);
    if (!record) return 0;
    auto* instance = sub_06022d0(&at<Handle>(p, 0x9a8)).instance;
    if (!instance) return 0;
    float current = sub_05d2320(instance->sub_09b6bb0());
    float previous = sub_05d2320(instance->sub_09b6c00());
    float end = instance->sub_09b6c50();
    ScopedTempAllocator temp("", 0, "");
    Visited events = {0, 16, new const void*[16]};
    auto valid = [](const void* item) {
        return item && at<uint32_t>(item, -4) == 0x9a6c91db && at<uint8_t>(item, 0x38) == 0x2b;
    };
    sub_05e2ba0(record, &events, previous, current, end);
    for (uint32_t i = 0; i < events.count; ++i) {
        const void* item = events.data[i];
        if (!valid(item)) continue;
        auto* pack = at<void*>(item, 0x10);
        void* extra = at<uint32_t>(record, 0x18) & 0x1000 ? &record : nullptr;
        Vec* dir = &at<Vec>(input, 0x10);
        float radius = at<float>(input, 0x50);
        Vec start = pos(owner(p));
        auto probe = call<ProbeResult>(p, 0xa8, dir, &start, false, radius);
        if (sub_0601720(p, dir, pack, &probe, true, extra, radius)) return 2;
    }
    events.count = 0;
    sub_05e2ba0(record, &events, previous, end, end);
    for (uint32_t i = 0; i < events.count; ++i) if (valid(events.data[i])) return 1;
    return 0;
}

// @func 0x005fe570
void sub_05fe570(void* p, Process* a)
{
    if (!a) return;
    auto* layer = (Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00((NdGameObject*)owner(p)));
    auto* instance = sub_09fbd30(layer);
    if (!(at<uint8_t>(instance, 0xfb) & 0x40)) return;
    at<const void*>(p, 0x9a0) = sub_05d4110(a);
    const Handle h = handle((Process*)owner(p));
    const uint32_t layerId = layer ? at<uint32_t>(layer, 0x20) : 0;
    const uint32_t instanceId = instance ? instance->m_164 : 0;
    at<Handle>(p, 0x9a8) = h;
    at<uint32_t>(p, 0x9b8) = layerId;
    at<uint32_t>(p, 0x9bc) = instanceId;
    at<bool>(p, 0x9c0) = false;
    at<int>(p, 0x9c4) = 1;
    at<bool>(p, 0x9c8) = true;
    at<BoundFrame>(p, 0x9d0) = instance->sub_09e2d40();
    at<bool>(p, 0xa38) = at<bool>(a, 0x3c0);
    at<uint64_t>(p, 0xa30) = at<uint64_t>(a, 0x3b8);
}

// @func 0x005feb50
void sub_05feb50(void* p, Process* a)
{
    call<void>(at<void*>(owner(p), 0x1178), 0xb0);
    sub_0602e80(p);
    if (a && call<bool>(p, 0x1e8)) sub_05d4110(a);
    auto& id = at<uint64_t>(p, 0xa50);
    auto clear = [&]() {
        uint64_t empty;
        sub_05e2ff0(&empty);
        id = empty;
    };
    if (a && sub_05d4220(addr(a, 0x3b0)) && sub_05e3010((const uint32_t*)addr(a, 0x3b0), (const uint32_t*)&id)) clear();
    storeHandle(at<Handle>(p, 0x128), handle(a));
    at<int>(p, 0x1b0) = ticks(owner(p));
    at<const void*>(p, 0x9a0) = nullptr;
    storeHandle(at<Handle>(p, 0x9a8), {});
    // UNRESOLVED: +0x9b8 receives a stack word with no visible initializer.
    at<int>(p, 0x9bc) = 0;
    at<bool>(p, 0x9c0) = false;
    at<int>(p, 0x9c4) = 0;
    at<bool>(p, 0x9c8) = true;
    at<BoundFrame>(p, 0x9d0) = BoundFrame();
    at<bool>(p, 0xa38) = false;
    at<uint64_t>(p, 0xa30) = 0;
    if (sub_05d4220(&id)) {
        sub_041bc30(owner(p), &id);
        clear();
    }
}

// @func 0x005fef00
bool sub_05fef00(void* p)
{
    Process* old = actionH(p);
    if (!sub_05ae280((I32*)addr(p, 0x708), (Process*)owner(p)))
        sub_05b0310((Unk_05afd30*)addr(p, 0x720), (Process*)owner(p));
    if (!actionH(p) || actionH(p) == old) return false;
    at<int>(p, 0x1b8) = at<int>(sub_0a74fc0(), 16);
    return true;
}

// @func 0x005ff0f0
bool sub_05ff0f0(void* p)
{
    Process* target = nullptr;
    {
        Unk_NpcManagerAccess access;
        uint32_t n = access.m_pMgr->m_numNpc;
        float closest = FLT_MAX;
        for (uint32_t i = 0; i < n; ++i) {
            Process* npc = sub_00c9250(access.m_pMgr, i);
            if (call<bool>(npc, 0x6c0)) continue;
            if (!g_1645f10.sub_07ce550(at<uint8_t>(npc, 0x178), at<uint8_t>(owner(p), 0x178))) continue;
            float d = distance(npc, owner(p));
            if (d < closest) {
                closest = d;
                target = npc;
            }
        }
    }
    if (!target) return false;
    Unk_Request598 request;
    request.player = (Character*)target;
    request.target = (Process*)owner(p);
    Unk_Action598 result;
    sub_05e98b0(&result, &request, sub_05ec450(0x339acad8, nullptr, nullptr));
    if (!result.record) return false;
    accept(p, result);
    return true;
}

// @func 0x005ff430
bool sub_05ff430(void* p, const void* pack)
{
    ProbeResult results[10];
    uint32_t n = probes(p)->vf_20(results, 10);
    for (uint32_t i = 0; i < n; ++i) {
        auto* target = targetOf(results[i]);
        if (!target || call<bool>(at<void*>(target, 0x3e8), 0x28)) continue;
        if (!g_1645f10.sub_07ce550(at<uint8_t>(owner(p), 0x178), at<uint8_t>(target, 0x178))) continue;
        float d = distance(target, owner(p));
        if (sub_05d4840(action(p), (Character*)target) || !(d <= 1.5f)) continue;
        Unk_Request598 request;
        request.player = (Character*)target;
        request.target = (Process*)owner(p);
        request.probe = ProbeResult();
        Unk_Action598 result;
        sub_05e98b0(&result, &request, pack);
        if (result.record) {
            sub_05dfc70(&result);
            return true;
        }
    }
    return false;
}

// @func 0x005fffa0
int sub_05fffa0(void* p, Process* npc)
{
    if (sub_05ca0d0(npc)) return 10;
    if (npc) {
        uint32_t bit = at<uint32_t>(g_156feb0, 0x14);
        if (at<uint64_t>(at<void*>(npc, 0x38), 0x20 + (bit >> 6) * 8) & (1ull << (bit & 63))) {
            Vec origin = pos(owner(p));
            if (call<int>(npc, 0xd60, &origin) == 2) return 10;
        }
    }
    if (g_15dee08[0x32]) return 1;
    if (actionH(p) && ((Process*)sub_05d51e0(actionH(p)) == npc || resolveH(at<Handle>(actionH(p), 0x248)) == npc))
        return at<int>(p, 0x140);
    if (action(p) && (Process*)sub_05d51c0(action(p)) == npc) return at<int>(p, 0x140);
    return 1;
}

// @func 0x00600a50
Process* sub_0600a50(void* p)
{
    Vec dir(forward(at<BoundFrame>(owner(p), 0xd0).GetLocatorWs().m_rot.m));
    Vec origin = pos(owner(p));
    auto probe = call<ProbeResult>(p, 0xa8, &dir, &origin, false, 1.0f);
    Process* target = targetOf(probe);
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.probe = probe;
    request.dir = dir;
    request.flag = false;
    Unk_Action598 result;
    sub_05e98b0(&result, &request, sub_05ec450(0x097eef5b, nullptr, nullptr));
    return result.record ? target : nullptr;
}

// @func 0x006013a0
bool sub_06013a0(void* p, Vec* dir)
{
    uint32_t entries[8];
    uint32_t count = sub_05ee770(entries, 8);
    Vec start = pos(owner(p));
    auto probe = call<ProbeResult>(p, 0xa8, dir, &start, false, 1.0f);
    Process* target = targetOf(probe);
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.probe = probe;
    request.dir = *dir;
    if (g_15f8988[0x29]) {
        request.player = (Character*)target;
        request.target = (Process*)owner(p);
    }
    struct IdList { uint32_t count; uint32_t* data; } ids = {count, entries};
    struct Children { const void** data; uint32_t count; } children = {};
    struct Pack { uint64_t fields[2]; IdList* ids; Children* children; } pack = {{}, &ids, &children};
    Unk_Action598 result;
    sub_05e98b0(&result, &request, &pack);
    if (!result.record) return false;
    accept(p, result);
    return true;
}

void sub_0438130(Unk_NetPlayerTracker*, const void*, uint32_t, int);

// @func 0x005fcfa0
bool sub_05fcfa0(void* p, const void* pack, Process* expected, Process* old, Vec* dir)
{
    ProbeResult probe;
    Vec origin = pos(owner(p));
    probe = call<ProbeResult>(p, 0xa8, dir, &origin, false, 1.0f);
    Process* target = targetOf(probe);
    if (old && !target && ((sub_05d4110(old)[0x18] & 2) || (sub_05d4110(old)[0x19] & 0x10)))
        target = expected;
    if (old && (sub_05d4110(old)[0x18] & 4)) target = expected;
    if (target != expected && expected && target) return false;
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.useOther = true;
    request.probe = probe;
    request.dir = *dir;
    request.field_3c0 = (uintptr_t)old;
    request.flag = !call<bool>(p, 0x1e8);
    if (!sub_0472b10(addr(owner(p), 0x2528))[0xce]) call<void>(at<void*>(owner(p), 0x1088), 0x190);
    Unk_Action598 result;
    sub_05e98b0(&result, &request, pack);
    if (!result.record) return false;
    bool same = false, reversed = false;
    if (old) {
        auto& actor = at<Character*>(&result, 0xc8);
        auto matches = [&](Process* c) {
            return (Process*)sub_05d51e0(old) == c || resolveH(at<Handle>(old, 0x248)) == c;
        };
        same = sub_05d51c0(old) == owner(p) && sub_05d51c0(old) == actor && matches(result.target) && result.target;
        reversed = actor == owner(p) && (Process*)sub_05d51c0(old) == result.target && matches((Process*)actor) && result.target;
    }
    sub_05dfc70(&result);
    sub_05fff00(p);
    auto* current = call<Process*>(p, 0x1a0);
    if (!same && !reversed && current != old) at<int>(p, 0x140) = 1;
    return true;
}

// @func 0x005fdb60
bool sub_05fdb60(void* p, uint32_t id)
{
    auto* tracker = sub_03f42e0(g_15d5d40, (Process*)owner(p));
    if (!tracker) return false;
    Process* current = call<Process*>(owner(p), 0x7f8);
    if (!current) return false;
    int slot = at<int>(owner(p), 0x27d4);
    int now = at<int>(g_15c2aa0, 0x10), latest = 0;
    Process* partner = nullptr;
    for (int i = 0; i < 8; ++i) {
        auto* other = sub_03ec900(g_15d5d40, i);
        if (!other || call<int>(other, 0) == call<int>(tracker, 0) || !call<bool>(other, 0x20, false)) continue;
        Handle& h = at<Handle>(other, 8);
        if (!resolveH(h)) continue;
        int time = at<int>(other, 0x6c4 + 4 * slot);
        if (time > latest && time != 0 && now < time) {
            partner = resolve(h);
            latest = time;
        }
    }
    if (!partner) return false;
    Process* target = (Process*)sub_05d51c0(current);
    if (!target) target = resolve(at<Handle>(current, 0x258));
    Unk_Request598 request;
    request.player = owner(p);
    request.target = target;
    request.other = (Character*)partner;
    request.useOther = true;
    request.probe = probes(p)->vf_28((NdGameObject*)request.player, (NdGameObject*)target, 0, false);
    request.dir.m = forward(at<BoundFrame>(owner(p), 0xd0).GetLocatorWs().m_rot.m);
    if (!request.player || !request.target || !request.useOther) return false;
    Unk_Action598 result;
    sub_05e98b0(&result, &request, sub_05ec450(id, nullptr, nullptr));
    if (!result.record) return false;
    for (int i = 0; i < 8; ++i) {
        auto* other = sub_03ec900(g_15d5d40, i);
        if (other) at<int>(other, 0x6c4 + 4 * at<int>(owner(p), 0x27d4)) = 0;
    }
    sub_05dfc70(&result);
    if (auto* other = sub_03f4800(g_15d5d40, partner)) sub_0438130(other, nullptr, 0xae22a49d, 1);
    return true;
}

// ABI adapter to the upstream ProcessWeaponBase member, used for the game's melee tuning.
void* sub_06c10b0(void*) __asm__("_ZN17ProcessWeaponBase11sub_06c10b0Ev");
void* sub_06bf2a0(uint32_t);
const void* LookupPointer(uint32_t);
bool sub_0748160(I32, const Vec*, float);
extern "C" int sprintf(char*, const char*, ...);

static inline void* tuning598(Character* player)
{
    void* current = call<void*>(player, 0x720);
    void* table = current ? sub_06c10b0(current) : nullptr;
    return table ? table : sub_06bf2a0(0x49d93e76);
}
static inline float horizontal598(__m128 delta)
{
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
    return UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0];
}
static inline bool enemy598(void* candidate, Character* player)
{
    return g_1645f10.sub_07ce550(at<U8>(candidate, 0x178), at<U8>(player, 0x178));
}

// @func 0x00601a90
bool sub_0601a90(void* p, Vec* start, Vec* heading, uint8_t kind)
{
    auto* player = owner(p);
    Vec stick = sub_07be3d0((Unk_PlayerJoypad*)addr(player, 0x1cb0), 0);
    auto rot = player->m_boundFrame.GetLocatorWs().m_rot.m;
    heading->m = normalize(stick.m, forward(rot));
    Vec axis(normalize(heading->m, _mm_setr_ps(0, 0, 1, 0)));
    ProbeResult results[30];
    int count = probes(p)->vf_20(results, 30);
    float range = 3.0f;
    float best = 10000;
    ProbeResult* selected = nullptr;
    for (int i = 0; i < count; ++i) {
        auto* candidate = targetOf(results[i]);
        Locator joint = call<Locator>(candidate, 0x258, 0x0fb430ffu);
        auto motion = at<BoundFrame>(candidate, 0xd0).sub_0a7c430();
        __m128 predicted = joint.m_pos.m + _mm_blend_ps(motion.m_pos.m, _mm_set1_ps(1), 8);
        if (void* table = tuning598(owner(p)))
            range = at<float>(table, 0x14);
        __m128 delta = predicted - start->m;
        if (!(UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0] < range) || !enemy598(candidate, owner(p)))
            continue;
        delta = predicted - start->m;
        __m128 direction = normalize(delta * _mm_setr_ps(1, 0, 1, 0), axis.m);
        float dot = UnkV_Dot3(axis.m, direction)[0];
        if (g_15f8988[0xc] && dot < 0)
            continue;
        float dist = horizontal598(delta);
        char label[256];
        sprintf(label, "%f", dist);
        if (!call<bool>(candidate, 0x6c0)) {
            void* control = at<void*>(at<void*>(at<void*>(candidate, 0x610), 8), 0x18);
            Process* current = call<Process*>(call<void*>(control, 0xe0), 0x20);
            void* command = current ? sub_05d4d90(current, kind) : nullptr;
            if (command && call<bool>(p, 0x58, at<void*>(command, 0x10), candidate, current, heading, true)) {
                at<int>(p, 0xa58) = ticks(owner(p));
                return true;
            }
        }
        float score = dist - dot * range;
        if (score < best) {
            best = score;
            selected = &results[i];
        }
    }
    if (selected)
        targetOf(*selected);
    return false;
}

// @func 0x006023b0
ProbeResult* sub_06023b0(ProbeResult* out, void* p, Vec* dir, Vec* from, bool debug, float radius)
{
    auto* player = owner(p);
    Vec input = *dir;
    void* table = tuning598(player);
    float limit = 2.5f;
    if (table) {
        void* state = at<void*>(owner(p), 0x1190);
        bool recent = state && call<bool>(state, 0x30);
        if (state && !recent) {
            struct Stamp { int tick; uint8_t data[0x1c]; };
            auto last = call<Stamp>(state, 0x50);
            recent = last.tick && ticks(owner(p)) - last.tick < 75;
        }
        limit = at<float>(table, recent ? 12 : 8);
    }
    if (radius <= 0)
        limit = *(const float*)LookupPointer(0x867048a4);
    const auto* settings = (const float*)LookupPointer(radius <= 0 ? 0xf635d639 : 0x017a55f1);
    float minDot = sinf(settings[0] * 0.017453292f);
    ProbeResult results[10];
    int count = probes(p)->vf_20(results, 10);
    __m128 axis = normalize(input.m, _mm_setr_ps(0, 0, 1, 0));
    ProbeResult* primary = nullptr;
    ProbeResult* fallback = nullptr;
    float best = 10000;
    float nearest = 10000;
    for (int i = 0; i < count; ++i) {
        ProbeResult& result = results[i];
        auto* c = targetOf(result);
        if (!c || !enemy598(c, owner(p)) || call<bool>(c, 0x6c0))
            continue;
        bool obstructed = at<uint16_t>(&result, 0x390) & 1;
        if (g_15dee08[0x32]) {
            Character* npc = sub_0095ba0(c);
            if (npc && sub_009cde0(npc) && call<Character*>(at<void*>(owner(p), 0x1178), 0x78) != npc)
                continue;
            if (sub_046ef40(c) && obstructed)
                continue;
        }
        Vec target = pos(c);
        float dist = horizontal598(target.m - from->m);
        if (limit < dist)
            continue;
        int screen = at<int>(owner(p), 0x27d4);
        Vec head(pos(c).m + _mm_setr_ps(0, 1.3f, 0, 1.3f));
        if (!sub_0748160(screen, &head, 0.4f)) {
            __m128 facing = forward(owner(p)->m_boundFrame.GetLocatorWs().m_rot.m);
            __m128 flat = _mm_blend_ps(target.m - from->m, _mm_setzero_ps(), 10);
            if (UnkV_Dot3(facing, flat)[0] < 0)
                continue;
        }
        __m128 delta = target.m - from->m;
        if (__builtin_fabsf(delta[1]) > 3.0f)
            continue;
        __m128 direction = normalize(_mm_blend_ps(delta, _mm_setzero_ps(), 10), axis);
        float dot = UnkV_Dot3(axis, direction)[0];
        if (minDot > dot)
            continue;
        float rating = settings[2] * dist - (dot * limit) * settings[2];
        if (obstructed)
            rating += 2;
        if (debug) {
            char label[256];
            sprintf(label, "Dist: %1.2f\nDot: %1.2f\nRating: %.2f\n", dist, dot, rating);
            call<Locator>(c, 0x258, 0x0fb430ffu);
        }
        if (!call<bool>(c, 0x6c0)) {
            auto* layer = sub_09fad80(sub_07dcc00((NdGameObject*)c));
            if (layer && sub_09fbd50(layer) && (at<U8>(sub_09fbd50(layer), 0xfb) & 0x40))
                continue;
        }
        if (!call<bool>(c, 0x6c0)) {
            if (rating < best) {
                best = rating;
                primary = &result;
            }
        } else if (dist < nearest) {
            nearest = rating;
            fallback = &result;
        }
    }
    if (primary) {
        Process* target = targetOf(*primary);
        if (debug)
            call<Locator>(target, 0x258, 0x0fb430ffu);
    }
    if (primary || fallback)
        return new (out) ProbeResult(*(primary ? primary : fallback));
    return new (out) ProbeResult;
}
