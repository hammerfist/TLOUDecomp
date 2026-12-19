// t1ps4/src/game/player/player-swim.cpp (TU471). Reconstructed by player5.
// [N] Path from AttachCarryObject assertion at 0x47f198.
#include "unk/static-init.h"
#include "unk/player-swim.h"
#include <string.h>
#include <math.h>

#define SWIM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-swim.cpp"

static Unk_StaticWord g_15e0100(0);
Unk_StateRecord g_15e0f58;

namespace {
using Swim = Unk_14b7bf0;
using Vec = Unk_Vec4;

// [V] Offsets below are byte displacements from the controller or object start.
template<class T> T& at(void* p, size_t off)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + off);
}
template<class T> const T& at(const void* p, size_t off)
{
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p) + off);
}
template<class R, class... A> R slot(void* p, size_t offset, A... args)
{
    auto fn = reinterpret_cast<R(*)(void*, A...)>((*static_cast<void***>(p))[offset / 8]);
    return fn(p, args...);
}
inline Character* player(Swim* s) { return s->move.m_pOwner; }
inline bool mode(Swim* s, int index)
{
    const auto* flags = sub_04a0fd0(player(s));
    return flags && flags[index];
}
// Q14: the same test written as an if-statement; some callers in the original
// branch to the result (mov al,1 / jne) instead of materialising it with setne.
inline bool modeIf(Swim* s, int index)
{
    const auto* flags = sub_04a0fd0(player(s));
    if (flags && flags[index])
        return true;
    return false;
}
inline uint32_t stateId(Swim* s)
{
    return sub_09cd890(sub_09fad80(sub_07dcc00(player(s))));
}
inline bool wet(Swim* s) { return at<bool>(s, 0xa29) && at<bool>(s, 0xb91); }
inline float depth(Swim* s) { return slot<float>(s, 0x130); }
inline Vec surface(Swim* s) { return slot<Vec>(s, 0x138); }
inline float threshold() { return at<float>(g_15f5110, 0x1f4); }
inline void assign(Unk_ProcessHandle& h, Process* p)
{
    Unk_ProcessHandleRec* const handleRec = p ? p->m_pHandle : nullptr;
    const U32 handleId = p ? p->field_8c : 0;
    h.m_pRec = handleRec;
    h.m_id = handleId;
}
inline Process* resolve(const Unk_ProcessHandle& h)
{
    return Unk_ProcessFromHandle(h);
}
} // namespace

// @func 0x00477810
void sub_0477810(Character* p, float value)
{
    at<float>(sub_09fa7b0(sub_07dcc00(p)), 0x2d8) = value;
}

// @func 0x004789d0
void* sub_04789d0(bool flag)
{
    void* p = ::operator new(0xd0);
    at<bool>(p, 8) = flag;
    at<void**>(p, 0) = vt_014b7a90 + 2;
    at<uint32_t>(p, 0x70) = 0;
    at<uint64_t>(p, 0xc0) = 0;
    memset(&at<uint8_t>(p, 0x20), 0, 0x30);
    memset(&at<uint8_t>(p, 0x7c), 0, 0x20);
    return p;
}

// @func 0x00478a20
Unk_ProcessStateObj* sub_0478a20(const Unk_StateRecord* rec, void*)
{
    auto* state = new Unk_14b7ad0;
    state->m_pRecord = rec;
    return state;
}

// @func 0x00478a50
bool sub_0478a50(Process* p)
{
    return sub_0a802a0(p, &g_15e0f58);
}

// @func 0x0047ace0
bool sub_047ace0(Unk_AnimStateInstance* state, Unk_AnimStateLayer*, void* context)
{
    auto* p = static_cast<Character*>(context);
    if (!p)
        return false;
    auto* data = sub_09fa7b0(sub_07dcc00(p));
    switch (state->sub_09e2b40()) {
    case 0x23a39ef1: at<bool>(data, 0x2dc) = true; break;
    case 0x833d47e3: at<bool>(data, 0x2dd) = true; break;
    case 0x8cd7093f: at<bool>(data, 0x2de) = true; break;
    case 0x3eca6250: at<bool>(data, 0x2df) = true; break;
    case 0xfd5dd40f:
    case 0x3eaaf767: at<bool>(data, 0x2e0) = true; break;
    }
    return true;
}

// @func 0x0047b100 sym=_ZN11Unk_14b7ad0D1Ev
// @func 0x0047b110 sym=_ZN11Unk_14b7ad0D0Ev
Unk_14b7ad0::~Unk_14b7ad0() {}

// @func 0x0047b330
void Unk_14b7ad0::Exit()
{
    auto* p = m_pOwner;
    if (!m_18)
        slot<void>(at<void*>(p, 0x1138), 0x60);
    slot<void>(at<void*>(p, 0x1138), 0x2f8);
}

// @func 0x0047b7b0
void Unk_14b7ad0::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t addr = reinterpret_cast<uintptr_t>(m_20);
    if (addr && addr >= lo && addr < hi)
        m_20 = reinterpret_cast<void*>(addr + delta);
    Unk_ProcessStateObj::Relocate(delta, lo, hi);
}

// @func 0x0047b7d0
void Unk_14b7ad0::vf_58()
{
    sub_07bec40(static_cast<Character*>(m_pOwner), 14);
    at<uint16_t>(m_pOwner, 0x1018) = 0x20;
}

// @func 0x0047b800
uint32_t sub_047b800(void*)
{
    return 0x9a5ee23b;
}

// @func 0x0047b810
Vec sub_047b810(void* p)
{
    return at<Vec>(p, 0x80).m * _mm_set1_ps(at<float>(p, 0x90));
}

// @func 0x0047b830
Vec sub_047b830(void* p)
{
    return at<Vec>(p, 0x320);
}

// @func 0x0047b840
bool sub_047b840(void*)
{
    return false;
}

// @func 0x0047b850
Vec sub_047b850(void*)
{
    return _mm_setzero_ps();
}

// @func 0x0047b860
bool sub_047b860(void*)
{
    return false;
}

// @func 0x0047b870
void sub_047b870(void* obj, Character* p, float f)
{
    const auto rot = f > 0 ? sub_074a020(at<int>(p, 0x27d4)).m_rot
                           : p->m_boundFrame.GetLocatorWs().m_rot;
    const auto q = rot.m;
    float x = q[0] * q[2] + q[3] * q[1];
    float y = q[1] * q[2] - q[3] * q[0];
    float z = -(q[0] * q[0] + q[1] * q[1]);
    __m128 base = _mm_setr_ps(0, 0, 1, 0);
    __m128 v = _mm_setr_ps(x, y, z, y);
    v = (v + v) + base;
    if (f > 0) {
        v = _mm_blend_ps(v, _mm_setzero_ps(), 10);
        v = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), base);
    }
    at<Vec>(obj, 0x320) = v;
}

// @func 0x0047baf0
void sub_047baf0(Swim* s, Character* p, PlayerMoveSequencer* seq)
{
    s->move.MoveActionController::vf_10(p, seq);
    at<bool>(s, 0xa28) = at<bool>(s, 0xa29) = at<bool>(s, 0xac0) = false;
    at<bool>(s, 0xa2a) = true;
    at<bool>(s, 0xbf9) = false;
    at<bool>(s, 0xbfa) = false;
    at<float>(s, 0xb30) = -0.6f;
    at<float>(s, 0xb34) = 0.6f;
    at<int>(s, 0xb60) = 0;
    at<int>(s, 0xb64) = 0;
    at<bool>(s, 0xb68) = false;
    at<float>(s, 0xbb8) = 15.0f;
    at<float>(s, 0xb6c) = 1.0f;
    at<int>(s, 0xb74) = 0;
    at<int>(s, 0xb70) = 0;
    at<uint32_t>(s, 0xb78) = 0xdc5746a6;
    at<bool>(s, 0x4e0) = false;
    memset(&at<uint8_t>(s, 0xb7c), 0, 14);
    memset(&at<uint8_t>(s, 0xb90), 0, 6);
    at<int>(s, 0xb8c) = -0x40000000;
    at<bool>(s, 0xbe0) = false;
    at<bool>(s, 0xbe1) = false;
    at<int>(s, 0x69c) = -1;
    at<int>(s, 0x6a0) = 0;
    at<bool>(s, 0x6a4) = false;
    memset(&at<uint8_t>(s, 0x6b0), 0, 0x20);
    auto loc = player(s)->m_boundFrame.GetLocatorWs();
    memcpy(&at<float>(s, 0x6d0), &loc.m_pos, 12);
    at<int>(s, 0x128) = 0;
    at<bool>(s, 0xbbc) = false;
    memset(&at<uint8_t>(s, 0x200), 0, 0x20);
    memset(&at<uint8_t>(s, 0x6e0), 0, 0x18);
    memset(&at<uint8_t>(s, 0xbe2), 0, 0x17);
}

// @func 0x0047bc90
void sub_047bc90(Swim* s, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    s->move.MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x0047bca0
bool sub_047bca0(Swim* s)
{
    auto* first = s->move.sub_07f4f20(0, false);
    return first && (first->m_state | 1) != 3;
}

// @func 0x0047bcd0
bool sub_047bcd0(Swim* s)
{
    return slot<bool>(s, 0x30) && s->move.sub_07f4f20(0, false)->m_id == 2;
}

// @func 0x0047bd10
void sub_047bd10(Swim* s)
{
    slot<void>(s, 0x340);
    slot<void>(s, 0x310);
    slot<void>(s, 0x318);
    auto& frame = at<int>(s, 0xb8c);
    auto& pending = at<bool>(s, 0xb89);
    if (pending && frame > 0) {
        if (GetContextProcess()->field_b0->m_frame - frame >= 1501) {
            pending = false;
            frame = -0x40000000;
            at<bool>(s, 0xb90) = false;
        }
        if (!slot<bool>(s, 0x68) && slot<bool>(s, 0x128) && at<bool>(s, 0xb93)) {
            at<bool>(s, 0xb90) = true;
            sub_04b0b80(player(s));
            pending = false;
            frame = -0x40000000;
        }
    }
}

// @func 0x0047fb40
Unk_MoveAction* sub_047fb40(Swim* s)
{
    auto* first = s->move.sub_07f4f20(0, false);
    // Q14: Start with a null result and assign it only for action zero.
    Unk_MoveAction* result = nullptr;
    if (first && first->m_id == 0) result = first;
    return result;
}

// @func 0x0047d200
void sub_047d200(Swim* s)
{
    if (!at<bool>(s, 0xa29))
        return;
    auto loc = player(s)->m_boundFrame.GetLocatorWs();
    __m128 yaw = _mm_blend_ps(_mm_setzero_ps(), loc.m_rot.m, 10);
    player(s)->sub_07cded0(yaw * UnkV_RsqrtNR(UnkV_Dot4(yaw, yaw)));
    at<bool>(s, 0xac0) = false;
    at<uint64_t>(s, 0xa20) = 0;
    slot<void>(s, 0x90);
    at<bool>(s, 0xa28) = true;
    slot<void>(s, 0x200, true);
    at<bool>(s, 0xbf9) = false;
    at<bool>(s, 0xbfa) = false;
    at<int>(s, 0xc60) = 0;
    at<bool>(s, 0xb85) = false;
    at<bool>(s, 0xb87) = false;
    assign(at<Unk_ProcessHandle>(s, 0xbc0), nullptr);
    assign(at<Unk_ProcessHandle>(s, 0xbd0), nullptr);
}

// @func 0x0047d3f0
bool sub_047d3f0(Swim* s)
{
    return at<bool>(s, 0xa28);
}

// @func 0x0047d400
bool sub_047d400(Swim* s)
{
    return mode(s, 0x6);
}

// @func 0x0047d430
bool sub_047d430(Swim* s)
{
    return mode(s, 0xd);
}

// @func 0x0047d460
bool sub_047d460(Swim* s)
{
    const auto* flags = sub_04a0fd0(player(s));
    return flags && flags[0xd] && flags[0xe];
}

// @func 0x0047d490
bool sub_047d490(Swim* s)
{
    const auto* flags = sub_04a0fd0(player(s));
    return flags && flags[0xd] && flags[0xf];
}

// @func 0x0047de50
bool sub_047de50(Swim* s)
{
    return at<bool>(s, 0xbf9);
}

// @func 0x0047de60
bool sub_047de60(Swim* s)
{
    return at<bool>(s, 0xbfa);
}

// @func 0x0047df50
void sub_047df50(Swim* s)
{
    at<bool>(s, 0xb88) = true;
}

// @func 0x0047df60
void sub_047df60(Swim* s, bool flag)
{
    at<bool>(s, 0xb89) = true;
    at<bool>(s, 0xb88) = flag;
    at<int>(s, 0xb8c) = GetContextProcess()->field_b0->m_frame;
}

// @func 0x0047dfa0
bool sub_047dfa0(Swim* s, float value)
{
    if (!wet(s))
        return false;
    float d = depth(s);
    const float standard = threshold();
    return d > (!(100.0f <= value) ? value : standard);
}

// @func 0x0047e010
bool sub_047e010(Swim* s, const Vec& p)
{
    if (!wet(s))
        return false;
    float d = depth(s);
    auto pos = surface(s);
    // Q14: Match the branch order at the return.
    if (d > -0.15f && p.m[1] - pos.m[1] < 0.45f) return true;
    return false;
}

// @func 0x0047e090
bool sub_047e090(Swim* s)
{
    return wet(s) && depth(s) > 2.35f;
}

// @func 0x0047e0d0
bool sub_047e0d0(Swim* s)
{
    return !wet(s) || depth(s) < -0.85f;
}

// @func 0x0047e110
bool sub_047e110(Swim* s)
{
    return wet(s) && depth(s) > 0.05f;
}

// @func 0x0047e150
bool sub_047e150(Swim* s)
{
    if (!wet(s) || !at<bool>(s, 0xb93))
        return false;
    const bool deep = depth(s) > -0.35f;
    const bool slow = at<float>(s, 0xbb4) < 1.5f;
    return deep && slow;
}

// @func 0x0047e1c0
bool sub_047e1c0(Swim* s, float value)
{
    return wet(s) && depth(s) > value - 0.85f;
}

// @func 0x0047e210
bool sub_047e210(Swim* s)
{
    if (!wet(s) || !at<bool>(s, 0xb93))
        return false;
    float value = at<float>(s, 0xbb4);
    float limit = threshold();
    return value > (slot<bool>(s, 0x68) ? limit - 0.2f : limit);
}

// @func 0x0047e2a0
bool sub_047e2a0(Swim* s)
{
    return wet(s) && at<bool>(s, 0xb93) && at<float>(s, 0xbb4) < threshold() - 0.1f;
}

// @func 0x0047e2f0
bool sub_047e2f0(Swim* s)
{
    return wet(s) && at<bool>(s, 0xb93) && at<bool>(s, 0xb95);
}

// @func 0x0047e320
bool sub_047e320(Swim* s)
{
    if (!at<bool>(s, 0xb91))
        return false;
    float d = depth(s);
    return d >= 0.75f && d < 2.0f;
}

// @func 0x0047e360
bool sub_047e360(Swim* s)
{
    if (!at<bool>(s, 0xb91))
        return false;
    float d = depth(s);
    return d >= 0.1f && d < 2.0f;
}

// @func 0x0047e3a0
bool sub_047e3a0(Swim* s)
{
    return at<bool>(s, 0xb91);
}

// @func 0x0047e3b0
float sub_047e3b0(Swim* s)
{
    return at<float>(s, 0xbb0);
}

// @func 0x0047e3c0
Vec sub_047e3c0(Swim* s)
{
    return at<Vec>(s, 0xba0);
}

// @func 0x0047e3d0
float sub_047e3d0(Swim* s)
{
    return at<bool>(s, 0xb91) ? surface(s).m[1] : 0.0f;
}

// @func 0x0047e410
float sub_047e410(Swim* s, float height)
{
    return wet(s) && at<bool>(s, 0xb93) ? surface(s).m[1] - height : 0.0f;
}

// @func 0x0047e470
float sub_047e470(Swim* s)
{
    float a = at<float>(g_15f5110, 0x144);
    float b = at<float>(slot<const void*>(s, 0x188), 0x58);
    return a > b ? a : b;
}

// @func 0x0047e4b0
void sub_047e4b0(Swim* s)
{
    at<bool>(s, 0xa29) = false;
}

// @func 0x0047e4c0
void sub_047e4c0(Swim* s)
{
    at<bool>(s, 0xa29) = true;
}

// @func 0x0047e4d0
bool sub_047e4d0(Swim* s)
{
    return at<bool>(s, 0xa29);
}

// @func 0x0047e4e0
void sub_047e4e0(Swim* s)
{
    at<bool>(s, 0xa2a) = false;
}

// @func 0x0047e4f0
void sub_047e4f0(Swim* s)
{
    at<bool>(s, 0xa2a) = true;
}

// @func 0x0047e500
bool sub_047e500(Swim* s)
{
    return at<bool>(s, 0xa2a);
}

// @func 0x0047e510
const void* sub_047e510(Swim*)
{
    if (g_15dee08[0x32])
        return LookupPointer(0x268f2c2a);
    return LookupPointer(0xbb9ed00b);
}

// @func 0x0047e540
const uint8_t* sub_047e540(Swim* s)
{
    auto* data = slot<const uint8_t*>(s, 0x188);
    int type = at<int>(s, 0x128);
    return type == 1 || type == 2 ? data + 0x24 : data;
}

// @func 0x0047e570
const void* sub_047e570(Swim*, uint32_t id)
{
    return sub_0bc4d50(id, 0xec7613aa, nullptr);
}

// @func 0x0047e580
const void* sub_047e580(Swim*)
{
    return sub_0bc4d50(0x98439bed, 0xec7613aa, nullptr);
}

// @func 0x0047e5a0
bool sub_047e5a0(Swim*)
{
    return false;
}

// @func 0x0047e5b0
bool sub_047e5b0(Swim*)
{
    return false;
}

// @func 0x0047e7d0
float sub_047e7d0(Swim* s)
{
    return at<float>(s, 0xb4c);
}

// @func 0x0047e7e0
uint32_t sub_047e7e0(Swim* s)
{
    if (slot<bool>(player(s), 0xb70))
        return 0x94538e6f;
    switch (at<int>(s, 0xb60)) {
    case 0: return 0x727ede40;
    case 1: return 0x8d09aa12;
    case 2: return 0x9f746485;
    default: return 0x727ede40;
    }
}

// @func 0x0047e830
bool sub_047e830(Swim* s)
{
    return mode(s, 0x13);
}

// @func 0x0047e860
bool sub_047e860(Swim* s)
{
    if (!slot<bool>(s, 0x68))
        return !slot<bool>(s, 0xc8, threshold() - 0.1f);
    if (slot<bool>(s, 0x230))
        return false;
    auto loc = player(s)->m_boundFrame.GetLocatorWs();
    return surface(s).m[1] - 0.1f < loc.m_pos.m[1];
}

// @func 0x0047e910
Unk_WaterDetector* sub_047e910(Swim* s)
{
    return &at<Unk_WaterDetector>(s, 0xa30);
}

// @func 0x0047e920
void sub_047e920(Swim* s, float* upper, float* lower)
{
    struct Entry { uint32_t id; float upper, lower; };
    const auto* table = LookupPointer(0xab056935);
    if (table) {
        auto id = stateId(s);
        unsigned count = at<unsigned>(table, 0);
        auto* rows = at<const Entry*>(table, 8);
        for (unsigned i = 0; i < count; ++i) {
            if (rows[i].id == id) {
                *upper = rows[i].upper;
                *lower = rows[i].lower;
                return;
            }
        }
    }
    *upper = at<float>(s, 0xb34);
    *lower = at<float>(s, 0xb30);
}

// @func 0x0047e9c0
bool sub_047e9c0(Swim* s)
{
    return at<bool>(s, 0x4e0);
}

// @func 0x0047e9d0
bool sub_047e9d0(Swim* s)
{
    return at<bool>(s, 0xb84);
}

// @func 0x0047e9e0
void sub_047e9e0(Swim* s, bool flag)
{
    at<bool>(s, 0xb84) = flag;
}

// @func 0x0047e9f0
float sub_047e9f0(Swim* s)
{
    return at<float>(s, 0xb34);
}

// @func 0x0047ea00
float sub_047ea00(Swim* s)
{
    return at<float>(s, 0xb30);
}

// @func 0x0047ed50
bool sub_047ed50(Swim* s)
{
    return at<bool>(s, 0xb85);
}

// @func 0x0047ed60
bool sub_047ed60(Swim* s)
{
    return at<bool>(s, 0xb87);
}

// @func 0x0047ed70
bool sub_047ed70(Swim* s)
{
    return mode(s, 0x7);
}

// @func 0x0047eda0
bool sub_047eda0(Swim* s)
{
    return mode(s, 10) || slot<bool>(s, 0x258) || slot<bool>(s, 0x260);
}

// @func 0x0047edf0
bool sub_047edf0(Swim* s)
{
    return modeIf(s, 0xb);
}

// @func 0x0047ee20
bool sub_047ee20(Swim* s)
{
    return modeIf(s, 0xc);
}

// @func 0x0047ee50
bool sub_047ee50(Swim* s)
{
    auto id = stateId(s);
    return id == 0xa38bad64 || id == 0xddeb3e88 || id == 0xf8317dbe || id == 0x26ea8de3;
}

// @func 0x0047eeb0
bool sub_047eeb0(Swim* s)
{
    return stateId(s) == 0xaf3d0a9c;
}

// @func 0x0047eee0
bool sub_047eee0(Swim* s)
{
    return stateId(s) == 0x2877f05c;
}

// @func 0x0047ef10
bool sub_047ef10(Swim* s)
{
    return mode(s, 0x8);
}

// @func 0x0047ef40
bool sub_047ef40(Swim* s)
{
    return mode(s, 0x9);
}

// @func 0x0047ef70
bool sub_047ef70(Swim* s)
{
    return stateId(s) == 0x8cd7093f;
}

// @func 0x0047efa0
bool sub_047efa0(Swim* s)
{
    return stateId(s) == 0x3eca6250;
}

// @func 0x0047efd0
bool sub_047efd0(Swim* s)
{
    return stateId(s) == 0x26ea8de3;
}

// @func 0x0047f000
bool sub_047f000(Swim* s)
{
    return stateId(s) == 0xddeb3e88;
}

// @func 0x0047f030
bool sub_047f030(Swim* s)
{
    return modeIf(s, 0x10) || modeIf(s, 0x11);
}

// @func 0x0047f080
Process* sub_047f080(Swim* s)
{
    return resolve(at<Unk_ProcessHandle>(s, 0xbd0));
}

// @func 0x0047f9e0
float sub_047f9e0(Swim* s)
{
    return at<float>(s, 0xb6c);
}

// @func 0x00480e60
bool sub_0480e60(Swim* s)
{
    return stateId(s) == 0xf8317dbe;
}

// @func 0x00480e90
bool sub_0480e90(Swim* s)
{
    return stateId(s) == 0x5019e329;
}

// [V] Five independent empty callbacks consisting of a single RET.
// @func 0x00479060
// Caller 0x526523 forwards ScriptArgIterator::NextFloat in xmm0.
void sub_0479060(float) {}
// @func 0x00479410
void sub_0479410(void*) {}
// @func 0x0047acd0
void sub_047acd0(void*) {}
// @func 0x00482330
void sub_0482330(void*) {}
// @func 0x00482960
void sub_0482960(void*) {}

static inline void initProbe(void* p)
{
    memset(&at<uint8_t>(p, 0x100), 0, 0x10);
    at<uint64_t>(p, 0x120) = 0;
    at<float>(p, 0x128) = -1.0f;
    at<int>(p, 0x150) = 0;
    memset(&at<uint8_t>(p, 0x130), 0, 0x1c);
}

// @func 0x00479070
Swim* sub_0479070()
{
    auto* s = new Swim;
    at<void**>(s, 0) = vt_014b7bf0 + 2;
    initProbe(new (&at<uint8_t>(s, 0x130)) Unk_AttachCtrl);
    initProbe(new (&at<uint8_t>(s, 0x2a0)) Unk_AttachCtrl);
    sub_0936f00(&at<Unk_CastJob>(s, 0x410));
    at<int>(s, 0x69c) = -1;
    at<int>(s, 0x6a0) = 0;
    at<Vec>(s, 0x6c0) = _mm_setzero_ps();
    sub_0936f00(&at<Unk_CastJob>(s, 0x700));
    initProbe(&at<Unk_CastJob>(s, 0x700));
    sub_0936f00(&at<Unk_CastJob>(s, 0x880));
    initProbe(&at<Unk_CastJob>(s, 0x880));
    at<int>(s, 0xa24) = 0;
    at<Unk_WaterDetector>(s, 0xa30).sub_0948730();
    new (&at<uint8_t>(s, 0xad0)) BoundFrame;
    at<int>(s, 0xb40) = 0;
    at<int>(s, 0xb44) = 0;
    assign(at<Unk_ProcessHandle>(s, 0xb50), nullptr);
    at<int>(s, 0xb8c) = 0;
    assign(at<Unk_ProcessHandle>(s, 0xbc0), nullptr);
    assign(at<Unk_ProcessHandle>(s, 0xbd0), nullptr);
    new (&at<uint8_t>(s, 0xc00)) BoundFrame;
    return s;
}

// @func 0x0047b9f0
void sub_047b9f0(Swim* s)
{
    at<void**>(s, 0) = vt_014b7bf0 + 2;
    sub_0927c10(&at<Unk_CastJob>(s, 0x880));
    sub_0927c10(&at<Unk_CastJob>(s, 0x700));
    sub_0927c10(&at<Unk_CastJob>(s, 0x410));
    at<Unk_AttachCtrl>(s, 0x2a0).~Unk_AttachCtrl();
    at<Unk_AttachCtrl>(s, 0x130).~Unk_AttachCtrl();
    s->move.MoveActionController::~MoveActionController();
}

// @func 0x0047ba70
void sub_047ba70(Swim* s)
{
    sub_047b9f0(s);
    sub_0c81050(s);
}

// @func 0x0047f570
void SwimToTarget(Swim* s, Process* p)
{
    assign(at<Unk_ProcessHandle>(s, 0xbc0), p);
    RECON_ASSERT(sub_0bebb00(static_cast<const Unk_TypeRecord*>(p->field_38), 0x32f2d823),
                 "pGameObj->IsKindOf(StringId(0x32f2d823U))", SWIM_FILE, "SwimToTarget", 0x871);
    at<bool>(s, 0xbe0) = true;
}

// @func 0x0047f5f0
bool sub_047f5f0(Swim* s, Vec* out)
{
    const auto& target = at<Unk_ProcessHandle>(s, 0xbc0);
    if (!resolve(target))
        return false;
    auto loc = at<BoundFrame>(resolve(target), 0xd0).GetLocatorWs();
    out->m = UnkQ_Rotate(loc.m_rot.m, _mm_setzero_ps()) + loc.m_pos.m;
    return true;
}

// @func 0x0047f8f0
void sub_047f8f0(Swim* s, uint32_t id, float value)
{
    at<uint32_t>(s, 0x6f0) = id;
    at<float>(s, 0x6f4) = value;
}

// @func 0x0047f900
Unk_SwimFilter sub_047f900(Swim* s)
{
    Unk_SwimFilter result;
    Process* ignore = nullptr;
    bool extra = slot<bool>(player(s), 0xb70);
    if (extra)
        ignore = slot<Process*>(player(s), 0x9b0);
    else if (!mode(s, 0x14) && !slot<bool>(player(s), 0xb78))
        extra = slot<bool>(s, 0x70) || (slot<bool>(s, 0x1d0) && at<bool>(s, 0xb68));
    result.flags = extra ? 0x17aa1e : 0x17aa1a;
    result.mask = 0x2000;
    assign(result.handle, ignore);
    result.end = 0;
    return result;
}

// @func 0x0047f9f0
void sub_047f9f0(Swim* s, float f)
{
    at<float>(s, 0xb6c) = f;
}

// @func 0x0047fa00
void sub_047fa00(Swim* s, uint32_t id)
{
    at<uint32_t>(s, 0xb7c) = id;
}

// @func 0x0047fa10
uint32_t sub_047fa10(Swim* s)
{
    return at<int>(s, 0x128) == 1 ? 0xe5e0710d : 0xe7a5cac7;
}

// @func 0x0047fa30
void sub_047fa30(Swim* s)
{
    auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(player(s)), 0x48);
    if (overlays)
        overlays->sub_09ee180(sub_04b0050("swim-off"), false);
}

// @func 0x0047fa70
Vec sub_047fa70(Swim* s)
{
    if (slot<bool>(s, 0x128)) {
        auto heels = GetIdealAlignFromHeels(player(s));
        auto pos = surface(s);
        float delta = pos.m[1] - heels.m[1];
        if (delta > -1.0f && delta < 5.0f) {
            if (!(pos.m[1] < heels.m[1]))
                heels.m[1] = pos.m[1];
            return heels;
        }
    }
    return player(s)->m_boundFrame.GetLocatorWs().m_pos;
}

// @func 0x00480810
float sub_0480810(Swim* s)
{
    return at<float>(slot<const void*>(s, 0x188), 0x5c);
}

// @func 0x00480830
float sub_0480830(Swim* s)
{
    return at<float>(slot<const void*>(s, 0x188), 0x60);
}

// @func 0x00480e20
const void* sub_0480e20(Swim* s)
{
    uint32_t id = at<uint32_t>(s, 0xb7c);
    if (!id)
        id = at<uint32_t>(s, 0xb78);
    return id ? sub_0bc4d50(id, 0xec7613aa, nullptr) : nullptr;
}

// @func 0x00482340
void sub_0482340(void* p)
{
    sub_0c81050(p);
}

// @func 0x00482970
void sub_0482970(void* p)
{
    sub_0c81050(p);
}

namespace {
struct RegisterSwim {
    RegisterSwim()
    {
        sub_001b9a0(&g_15e0f58, "Player", "Swim", sub_0478a20, StringToStringId("Swim", true), 5);
    }
};
// @func 0x00483570 sym=_GLOBAL__sub_I_player_swim.cpp
RegisterSwim registerSwim;
}

static inline void sendEvent(Process* p, uint32_t msg)
{
    Unk_BoxedValue out, a = {}, b = {}, c = {}, d = {};
    sub_0a71ca0(&out, nullptr, 0, msg, p ? p->m_pHandle : nullptr, p ? p->field_8c : 0,
                &a, &b, &c, &d);
}

static inline void sendEvent(Process* p, uint32_t msg,
                             Unk_BoxedValue& a, Unk_BoxedValue& b,
                             Unk_BoxedValue& c, Unk_BoxedValue& d, Unk_BoxedValue& out)
{
    auto* handle = p ? p->m_pHandle : nullptr;
    auto id = p ? p->field_8c : 0;
    // Q14: Clear the four argument types before their values, leaving m_extra untouched.
    a.m_type = 0;
    b.m_type = 0;
    c.m_type = 0;
    d.m_type = 0;
    a.m_value = 0;
    b.m_value = 0;
    c.m_value = 0;
    d.m_value = 0;
    sub_0a71ca0(&out, nullptr, 0, msg, handle, id, &a, &b, &c, &d);
}

// Q14: Each event has a constant message ID and shares the result between players.
template<uint32_t msg>
static inline void notifyPlayers()
{
    Unk_BoxedValue a0, b0, c0, d0, out;
    Unk_BoxedValue a1, b1, c1, d1;
    if (sub_04ab0c0(0))
        sendEvent(sub_04ab0c0(0), msg, a0, b0, c0, d0, out);
    if (sub_04ab0c0(1))
        sendEvent(sub_04ab0c0(1), msg, a1, b1, c1, d1, out);
}

// @func 0x00478a60
void sub_0478a60() { notifyPlayers<0xe25ac4d1>(); }

// @func 0x00478be0
void sub_0478be0() { notifyPlayers<0x71252693>(); }

// @func 0x00478d60
void sub_0478d60() { notifyPlayers<0x958e1bc0>(); }

// @func 0x00478ee0
void sub_0478ee0() { notifyPlayers<0x06f1f982>(); }

// @func 0x00479280
void SetInitialVelocity(void* obj, Character* p)
{
    __m128 v = at<Vec>(p, 0x1e90).m;
    __m128 sq = UnkV_Dot3P(v, v);   // Q14: swapped-pair add order of the dot products.
    if (sq[0] > 400.0f)
        v = UnkV_NormalizeOr(v, sq, _mm_setzero_ps()) * _mm_set1_ps(20);
    const auto* params = slot<const void*>(at<Swim*>(p, 0x1138), 0x1a0);
    v = _mm_blend_ps(v, _mm_set1_ps(sub_0866810(&at<Unk_PointCurve>(params, 4), v[1])), 2);
    RECON_ASSERT(UnkV_Dot3P(v, v)[0] < 1e14f, "LengthSqr(v) < Sqr(1e7f)", SWIM_FILE,
                 "SetInitialVelocity", 0x351);
    at<Vec>(obj, 0x30) = v;
    at<Vec>(obj, 0x40) = _mm_setzero_ps();
    at<int>(obj, 0x70) = 0;
    memset(&at<uint8_t>(obj, 0x10), 0, 0x20);
    auto loc = p->m_boundFrame.GetLocatorWs();
    at<Vec>(obj, 0x50) = at<Vec>(obj, 0x60) = _mm_set1_ps(loc.m_pos.m[1]);
    memset(&at<uint8_t>(obj, 0x74), 0, 0x48);
}

// @func 0x00482350
void sub_0482350(void* action, NdGameObject* p)
{
    sub_049a220(action, p);
    sub_04f9e90(&at<Unk_PlayerAnimRequest>(action, 0x48), p, nullptr);
}

// @func 0x00482380
void sub_0482380(void* action, NdGameObject* p)
{
    sub_049a3e0(action, p);
    sub_04f9f10(&at<Unk_PlayerAnimRequest>(action, 0x48), p, nullptr);
}

// @func 0x004823b0
void sub_04823b0(Swim* s)
{
    if (sub_09cd010(sub_09fad80(sub_07dcc00(player(s))), 0x145adb5f)) {
        auto frame = player(s)->m_boundFrame;
        sub_09cd8e0(sub_09fad80(sub_07dcc00(player(s))), 0x145adb5f, &frame, -1.0f);
        at<bool>(s, 0xb86) = true;
    }
}

// @func 0x004826e0
void sub_04826e0(Swim* s)
{
    auto& h = at<Unk_ProcessHandle>(s, 0xbd0);
    if (auto* p = resolve(h)) {
        sendEvent(p, 0x28dcc05a);
        assign(h, nullptr);
    }
}

// @func 0x0047d340
void sub_047d340(Swim* s)
{
    s->move.sub_07f4e80(0, false);
    sub_049dc80(player(s))->sub_07f4680(0x2ec5baec);
    sub_049dc80(player(s))->sub_07f4680(0x27425d91);
    sub_049dc80(player(s))->sub_07f4680(0x4cc5eb5c);
    auto* p = player(s);
    at<bool>(p, 0x22ac) = false;
    at<Vec>(p, 0x1ec0) = _mm_setzero_ps();
    at<int>(p, 0x22a8) = at<int>(p, 0x22bc);
    sub_04826e0(s);
    at<bool>(s, 0xa28) = false;
    at<bool>(s, 0xbf9) = false;
    at<bool>(s, 0xbfa) = false;
}

// @func 0x0047de70
void sub_047de70(Swim* s)
{
    if (!at<bool>(s, 0xa29))
        return;
    s->move.sub_07f4e80(0, true);
    s->move.CreateAction(1);
    void* memory = ::operator new(0x48);
    void* update = ::operator new(0x90);
    sub_0498530(update, 0x4ebec598, 0.2f, 0.2f, nullptr, 2);
    auto* action = new (memory) Unk_14b9260(nullptr);
    action->m_pUpdate = update;
    action->ValidatePointers();
    s->move.sub_07f4cd0(0, action);
    at<uint64_t>(s, 0xa20) = 0;
}

// @func 0x00482810
void sub_0482810(void* obj, Character* p)
{
    sub_09ce110(sub_09fa100(sub_07dcc00(p), at<uint32_t>(obj, 0xc)), 2);
    auto* layer = sub_09fa100(sub_07dcc00(p), at<uint32_t>(obj, 0xc));
    uint32_t id = at<uint32_t>(obj, 8);
    float start = at<float>(obj, 0x10);
    float end = at<float>(obj, 0x14);
    bool hasFrame = at<bool>(obj, 0x80);
    auto flag = at<uint8_t>(obj, 0x81);
    Unk_AnimFadeParams params;
    params.m_a0 = 0;
    params.m_a4 = start;
    params.m_a8 = end;
    params.m_c8 = flag;
    if (hasFrame)
        params.m_apRef = at<BoundFrame>(obj, 0x20);
    params.m_hasApRef = hasFrame;
    params.m_c9_9 = 0;
    at<uint32_t>(obj, 0x18) = sub_09cd0d0(layer, id, &params);
}

// @func 0x0047f790
Vec sub_047f790(Swim* s)
{
    auto id = at<uint32_t>(s, 0x6f0);
    if (!id || at<float>(s, 0x6f4) == 0)
        return _mm_setzero_ps();
    auto* spline = sub_07824a0(&g_1643670, id, 0);
    if (!spline)
        return _mm_setzero_ps();
    Vec pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    float splineParam=sub_0787b80(spline, &pos, -1, nullptr);
    auto param = sub_0786e20(spline,splineParam);
    auto t = sub_0786720(spline, param.m_segment, param.m_t).m;
    t = UnkV_NormalizeOr(t, UnkV_Dot3(t, t), _mm_setzero_ps());
    float scale = at<float>(g_15f5110, 0x1ec);
    if (!(scale > 0.0f))
        scale = at<float>(s, 0x6f4);
    return t * _mm_set1_ps(scale);
}

// @func 0x00483540
void sub_0483540(void* p)
{
    sub_003c7e0(p);
}

// @func 0x00483550
void sub_0483550(void* p)
{
    sub_003c7e0(p);
    sub_0c81050(p);
}

static inline Swim* controller(void* p) { return at<Swim*>(p, 0x1138); }
static inline Unk_PlayerJoypad* joypad(void* p) { return (Unk_PlayerJoypad*)((uint8_t*)p + 0x1cb0); }

// @func 0x0047b130
void Unk_14b7ad0::Enter()
{
    auto* p = static_cast<Character*>(m_pOwner);
    Unk_Binding binding;
    slot<void>(p, 0x1b0, &binding);
    auto* pad = joypad(p);
    float amount = sub_07be490(pad, 0);
    Vec direction = sub_07be3d0(pad, 0);
    void* obj = ::operator new(0x330);
    at<void**>(obj, 0) = vt_014b7b78 + 2;
    auto* input = &at<uint8_t>(obj, 0x10);
    sub_05355a0(input);
    at<void**>(input, 0) = vt_014b7bc0 + 2;
    at<Vec>(obj, 0x320) = _mm_setr_ps(0, 0, 1, 0);
    m_20 = obj;
    Vec copy = direction;
    sub_0537430(input, p, &copy, amount);
    slot<void>(obj, 0x30, p, &direction, amount);
    uint32_t settings = at<float>(m_pOwner, 0x1e94) < -3.0f ? 0xb8c4a23d : 0x24d2bc74;
    sub_084b110(at<int>(p, 0x27d4), settings, false, 1.0f, -1.0f);
    slot<void>(at<void*>(p, 0x1088), 0x68, -1, true);
    bool active = slot<bool>(controller(p), 0x68);
    slot<void>(controller(p), active ? 0x90 : 0x58);
    void* camera = &g_158afd0;
    uint64_t params = 0x20000012cull;
    sub_028c780(at<uint32_t>(p, 0x27d4), &camera, 0, &params, nullptr);
    m_18 = false;
}

static inline bool tryInteraction(Character* p)
{
    if (!slot<bool>(at<void*>(p, 0x10c8), 0x1c8))
        return false;
    auto check = [p](size_t off) {
        auto* obj = at<void*>(p, 0x10c8);
        Vec v = sub_07be3d0(joypad(p), 0);
        float amount = sub_07be490(joypad(p), 0);
        return slot<bool>(obj, off, &v, amount);
    };
    if (check(0x38) || check(0x40)) {
        slot<void>(p, 0xa48);
        return true;
    }
    auto* nearby = sub_07dbfd0(sub_04e8c10(at<uint32_t>(p, 0x27d4)));
    if (!nearby || !slot<bool>(nearby, 0x558) || !slot<bool>(nearby, 0x560, p))
        return false;
    if (!slot<NdInteractControl*>(nearby, 0x1e8)->IsWithinInteractionRadius(nearby, p))
        return false;
    slot<void>(at<void*>(p, 0x11a8), 0x90, nearby);
    slot<void>(p, 0xaf0);
    return true;
}

// @func 0x0047b370
void Unk_14b7ad0::Update()
{
    auto* p = static_cast<Character*>(m_pOwner);
    slot<void>(controller(p), 0x48);
    slot<void>(at<void*>(p, 0x10b0), 0x98, 0.2f);
    at<float>(p, 0x1070) = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    if (slot<bool>(controller(p), 0xa0)) {
        if (slot<bool>(controller(p), 0xa8) && !slot<bool>(controller(p), 0x38)) {
            sub_084b110(at<int>(p, 0x27d4), 0xda2bfb5a, false, 1.0f, -1.0f);
            sub_04b1590(p);
        }
    } else if (!tryInteraction(p)) {
        bool a = slot<bool>(controller(p), 0x110);
        bool b = slot<bool>(controller(p), 0x100);
        bool c = slot<bool>(controller(p), 0xa0);
        if (!a && !b && !c)
            slot<void>(controller(p), 0x98);
        else {
            if (slot<bool>(controller(p), 0xe0)) {
                bool deep = slot<bool>(controller(m_pOwner), 0xc8, __FLT_MAX__);
                if (!g_15f5110[0xd0] && !deep)
                    slot<void>(p, 0xa60);
            }
            auto* obj = m_20;
            auto* pad = joypad(p);
            float amount = sub_07be490(pad, 0);
            Vec direction = sub_07be3d0(pad, 0);
            Vec copy = direction;
            sub_0537550(&at<uint8_t>(obj, 0x10), p, &copy, amount);
            slot<void>(obj, 0x30, p, &direction, amount);
            slot<void>(controller(p), 0x50, m_20);
            sub_04a62c0(p);
            Unk_NearbySearchRequest req = {};
            req.m_00 = at<uint32_t>(p, 0x27d4);
            auto loc = p->m_boundFrame.GetLocatorWs();
            req.m_08 = &loc;
            req.m_28 = 1.0f;
            req.m_10 = sub_07be4e0(pad, 0x42f684d3, false);
            req.m_12 = sub_07be4e0(pad, 0xcace5954, false);
            req.m_11 = sub_07be4e0(pad, 0xf942d520, false);
            req.m_14 = true;
            sub_04e8b80(&req);
        }
    }
    sub_054ca70(this);
}

static inline Vec headPosition(Swim* s)
{
    auto* joints = static_cast<Unk_AnimDataSub28*>(sub_09f88d0(sub_07dcc00(player(s))));
    int index = sub_07e00e0(player(s), 0x1f67b8a5);
    RECON_ASSERT(index >= 0, "headIndex >= 0", SWIM_FILE, "GetPlayerHeadPosWs", 0xe6c);
    return *sub_09f6a80(joints, index);
}

static inline void finishProbe(Unk_CastJob* job, Unk_ProbeResult* result)
{
    result->m_t = -1;
    if (sub_0937210(job)) {
        sub_0927f80(job);
        sub_0923d00("", 0, "");
        sub_0924400(job, at<Vec>(job, 0xe0), result);
    }
}

static inline void beginProbe(Unk_CastJob* job, Vec from, Vec direction, float radius,
                              uint64_t mask, Character* ignore)
{
    at<Vec>(job, 0xd0) = from;
    at<Vec>(job, 0xe0) = direction;
    at<float>(job, 0xf0) = radius;
    sub_0936fc0(job, 1, 1, 0, 7, nullptr, 0);
    sub_0923d00("", 0, "");
    Unk_SwimFilter filter;
    filter.flags = mask;
    filter.mask = 0;
    assign(filter.handle, ignore);
    filter.end = 0;
    sub_0924380(job, &at<Vec>(job, 0xd0), &at<Vec>(job, 0xe0), &filter, at<float>(job, 0xf0));
}

static inline __m128 vertical(float y) { return _mm_setr_ps(0, y, 0, y); }

// @func 0x00480370
float sub_0480370(Swim* s, Unk_ProbeResult* cc)
{
    RECON_ASSERT(cc, "cc", SWIM_FILE, "UpdateWallProbe", 0x83d);
    auto* job = &at<Unk_CastJob>(s, 0x700);
    finishProbe(job, cc);
    auto pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    pos.m[1] = headPosition(s).m[1];
    __m128 forward = at<Vec>(s, 0xa10).m;
    pos.m += vertical(at<float>(s, 0xb30) + 0.6f);
    pos.m += forward * _mm_set1_ps(0.3f);
    beginProbe(job, pos, forward * _mm_set1_ps(1.3f), 0.3f, 0x1000fa, player(s));
    return cc->m_t;
}

// @func 0x004805d0
float sub_04805d0(Swim* s, Unk_ProbeResult* cc, float distance, float radius)
{
    RECON_ASSERT(cc, "cc", SWIM_FILE, "UpdateCeilingProbe", 0x853);
    auto* job = &at<Unk_CastJob>(s, 0x880);
    finishProbe(job, cc);
    auto pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    pos.m[1] = headPosition(s).m[1];
    beginProbe(job, pos.m - vertical(radius), vertical(distance), radius, 0x10001a, nullptr);
    return cc->m_t;
}

// @func 0x0047e5c0
void sub_047e5c0(Swim* s)
{
    struct { Unk_ProbeResult hit; int extra; } data;
    auto& result = data.hit;
    result.m_normal = _mm_setzero_ps();
    result.m_surface = 0;
    result.m_t = -1;
    memset(&result.m_hBody, 0, 0x1c);
    data.extra = 0;
    if (slot<bool>(s, 0xe0)) {
        at<bool>(s, 0xb48) = false;
        return;
    }
    if (!slot<bool>(s, 0x128))
        return;
    auto pos = surface(s);
    float distance = pos.m[1] - player(s)->m_boundFrame.GetLocatorWs().m_pos.m[1] + 1.1f;
    float t = slot<float>(s, 0x328, &result, distance, 0.2f);
    auto& h = at<Unk_ProcessHandle>(s, 0xb50);
    at<bool>(s, 0xb48) = t > 0 && t < 1;
    assign(h, nullptr);
    if (at<bool>(s, 0xb48)) {
        float y = player(s)->m_boundFrame.GetLocatorWs().m_pos.m[1];
        at<float>(s, 0xb4c) = t * distance + y;
        assign(h, resolve(at<Unk_ProcessHandle>(&result, 0x40)));
    }
}


// @func 0x0047d4c0
void sub_047d4c0(Swim* s)
{
    s->move.sub_07f4e80(0, true);
    stateId(s);
    uint32_t id = at<bool>(s, 0xb88) ? 0xfd5dd40f : 0x32a6ec5a;
    memset(&at<uint8_t>(s, 0xb85), 0, 4);
    s->move.CreateAction(0);
    auto* move = sub_04789d0(true);
    bool quick = at<bool>(s, 0xb90);
    void* update = ::operator new(0x90);
    at<void**>(update, 0) = vt_014b7fd0 + 2;
    at<uint32_t>(update, 8) = id;
    at<uint32_t>(update, 0xc) = 0x7339d08c;
    at<float>(update, 0x10) = quick ? 0.2f : 1.5f;
    at<float>(update, 0x14) = quick ? 0.2f : 0.5f;
    at<uint32_t>(update, 0x18) = g_1156a40;
    new (&at<uint8_t>(update, 0x20)) BoundFrame;
    at<uint16_t>(update, 0x80) = 0x200;
    auto* action = new (::operator new(0xa0)) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    at<void**>(action, 0) = vt_014b8018 + 2;
    memset(&at<uint8_t>(action, 0x48), 0, 0x14);
    memset(&at<uint8_t>(action, 0x60), 0, 0x3c);
    s->move.sub_07f4cd0(0, action);
    at<bool>(s, 0xb90) = false;
    auto q = player(s)->m_boundFrame.GetLocatorWs().m_rot.m;
    float x = q[0] * q[2] + q[3] * q[1];
    float y = q[1] * q[2] - q[3] * q[0];
    float z = -(q[0] * q[0] + q[1] * q[1]);
    __m128 v = _mm_setr_ps(x, y, z, y);
    at<Vec>(s, 0xa10) = (v + v) + _mm_setr_ps(0, 0, 1, 0);
    at<float>(s, 0xb38) = slot<float>(s, 0x208);
    at<float>(s, 0xb3c) = slot<float>(s, 0x210);
    at<uint64_t>(s, 0xb40) = 0;
}

// @func 0x0047ea10
void sub_047ea10(Swim* s, float dt)
{
    bool align = slot<bool>(s, 0x1f8);
    auto pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    float current = at<float>(player(s), 0x1ec4);
    float height = slot<float>(&at<uint8_t>(player(s), 0x1e30), 0x78, 0);
    float upper = 0, lower = 0;
    slot<void>(s, 0x1e8, &upper, &lower);

    // Critically damped relaxation, common decay for the two offsets.
    float x = dt * 5.0f;
    float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    auto advance = [=](float delta, float& velocity) {
        float step = (velocity + delta * 5.0f) * dt;
        velocity = decay * (velocity - step * 5.0f);
        return (delta + step) * decay;
    };
    float newOffset = advance(current - lower, at<float>(s, 0xb44)) + lower;
    float newHeight = advance(height - upper, at<float>(s, 0xb40)) + upper;
    auto head = headPosition(s);
    bool wasLocked = at<bool>(s, 0xac0);
    bool locked = wasLocked;
    if (!locked && __builtin_fabsf(pos.m[1] - head.m[1]) < 0.1f) {
        at<bool>(player(s), 0x22ac) = true;
        at<bool>(s, 0xac0) = true;
        locked = true;
    }
    float y;
    if (align && !locked) {
        at<float>(player(s), 0x22a8) = newHeight;
        float offset = slot<float>(&at<uint8_t>(player(s), 0x1e30), 0x70) - newHeight;
        player(s)->m_boundFrame.GetLocatorWs();
        y = head.m[1] - offset - pos.m[1];
    } else if (!wasLocked && locked) {
        y = lower;
    } else {
        at<float>(player(s), 0x22a8) = newHeight;
        y = newOffset;
    }
    at<Vec>(player(s), 0x1ec0) = vertical(y);
}

// @func 0x004832e0
void sub_04832e0(void* obj, Character* p, float a, float b, float c)
{
    auto* data = sub_09fa7b0(sub_07dcc00(p));
    float dt = GetProcessDeltaTime();
    auto smooth = [=](int offset, float target) {
        float speed = g_1520228;
        float x = dt * speed;
        float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
        auto& current = at<float>(obj, offset);
        auto& velocity = at<float>(obj, offset + 0x14);
        float delta = current - target;
        float step = dt * (velocity + speed * delta);
        velocity = decay * (velocity - speed * step);
        current = decay * (delta + step) + target;
        return current;
    };
    float x = smooth(0x74, a);
    float y = smooth(0x78, b);
    smooth(0x7c, c);
    auto split = [=](int offset, float value) {
        at<float>(data, offset) = value < 0 ? -value : 0;
        at<float>(data, offset + 4) = value < 0 ? 0 : value;
    };
    split(0x2c0, x);
    split(0x2c8, y);
    split(0x2d0, at<float>(obj, 0x7c));
}

// @func 0x00482440
void sub_0482440(Swim* s)
{
    sub_09cd8e0(sub_09fad80(sub_07dcc00(player(s))), 0x300e1fa9, nullptr, -1.0f);
    at<bool>(s, 0xb87) = false;
    sub_084b110(at<int>(player(s), 0x27d4), 0xb8c4a23d, false, 1.0f, -1.0f);
    Unk_BoxedValue a = {}, b = {}, c = {}, d = {};
    sub_0777390(&g_1642b90, 0xf29e85c8, &a, &b, &c, &d);
    FactEntry entries[16];
    FactDictionary dict = {entries, 16, 0};
    Unk_BoxedValue id = {at<uint32_t>(player(s), 0xa8), 0, 3};
    FactEntry entry(0xb01c028e, id);
    sub_0007480(&dict, &entry);
    sub_0016fc0(g_1565d90, 0xf29e85c8, &dict, &g_16207d0, nullptr);
}

static inline void attachAtBody(Swim* s, Process* target, const char* func, int line)
{
    auto* composite = at<Unk_CompositeBodyData*>(player(s), 0x210);
    uint32_t index = sub_091e340(composite, 0x56f87b24);
    RECON_ASSERT(index != 0xffffffff, "bodyIndex != CompositeBody::kInvalidBodyIndex",
                 SWIM_FILE, func, line);
    auto* p = player(s);
    uint8_t point = FindAttachPoint(p, 0xe446a2ce);
    Locator loc = GetLocator(sub_07e05f0(p), point);
    composite = at<Unk_CompositeBodyData*>(player(s), 0x210);
    auto* bodies = at<uint8_t*>(composite, 0x48);
    Unk_Binding binding(reinterpret_cast<const RigidBody*>(bodies + size_t(index) * 0x120));
    BoundFrame frame(loc, binding);
    static_cast<NdLocatableObject*>(target)->sub_07cddc0(frame);
}

// @func 0x00480ec0
void UpdateAttachObject(Swim* s)
{
    auto& target = at<Unk_ProcessHandle>(s, 0xbc0);
    if (resolve(target) && !at<bool>(s, 0xbe0)) {
        bool active = slot<bool>(s, 0x358);
        bool ready = slot<bool>(s, 0x358) &&
            sub_09fbd50(sub_09fad80(sub_07dcc00(player(s))))->sub_09e2e50() > 0.8f;
        if (ready || !active) {
            slot<void>(s, 0x2a8, resolve(target));
            assign(target, nullptr);
        }
    }
    if (auto* object = resolve(at<Unk_ProcessHandle>(s, 0xbd0)))
        attachAtBody(s, object, "UpdateAttachObject", 0x8c5);
}

// @func 0x0047f110
void AttachCarryObject(Swim* s, Process* object)
{
    assign(at<Unk_ProcessHandle>(s, 0xbd0), object);
    at<bool>(s, 0xbe1) = true;
    RECON_ASSERT(sub_0bebb00(static_cast<const Unk_TypeRecord*>(object->field_38), 0x32f2d823),
                 "pCarryingObject->IsKindOf(StringId(0x32f2d823U))", SWIM_FILE,
                 "AttachCarryObject", 0x892);
    attachAtBody(s, object, "AttachCarryObject", 0x896);

    Unk_BoxedValue result, flag = {1, 0, 1}, b = {}, c = {}, d = {};
    sub_0a71ca0(&result, nullptr, 0, 0x5fd20db0, object->m_pHandle, object->field_8c,
                &flag, &b, &c, &d);
    Unk_SsAnimateParams anim;
    anim.m_animId = 0x6bfad716;
    anim.m_fadeIn = anim.m_fadeOut = 0.2f;
    Unk_ProcessHandle sender, target;
    assign(sender, GetContextProcess());
    assign(target, object);
    Unk_BoxedValue boxed = {0, 0, 15}, e = {}, f = {}, g = {};
    sub_0becb40(reinterpret_cast<void**>(&boxed.m_value), &anim);
    sub_0a71ca0(&result, sender.m_pRec, sender.m_id, 0x9a3f435, target.m_pRec, target.m_id,
                &boxed, &e, &f, &g);
    if (!sub_09fa100(sub_07dcc00(player(s)), 0x751015f8)) {
        auto* layer = sub_09f9540(sub_07dcc00(player(s)), 0x751015f8, 1, 0x12f);
        Unk_AnimFadeParams params;
        params.m_a0 = 0;
        params.m_a4 = params.m_a8 = 0.4f;
        params.m_c8 = 1;
        params.m_hasApRef = 0;
        params.m_c9_9 = 0;
        sub_09cd0d0(reinterpret_cast<Unk_AnimStateLayer*>(layer), 0x3a84174a, &params);
        sub_09f5120(layer, 1.0f, 0.4f, 1);
    }
}

static inline float heading(__m128 v)
{
    float angle = fmodf(atan2f(v[0], v[2]) * 57.29578f, 360.0f);
    if (angle < -180.0f)
        angle += 360.0f;
    else if (angle > 180.0f)
        angle -= 360.0f;
    return angle;
}

static inline __m128 forwardAxis(__m128 q)
{
    float x = q[0] * q[2] + q[3] * q[1];
    float y = q[1] * q[2] - q[3] * q[0];
    float z = -(q[0] * q[0] + q[1] * q[1]);
    __m128 v = _mm_setr_ps(x, y, z, y);
    return (v + v) + _mm_setr_ps(0, 0, 1, 0);
}

// @func 0x0047ad90
void sub_047ad90(void* obj, Character* p, Vec* rotation, const Vec* target, const Vec* scale)
{
    float desired = heading(target->m);
    float current = heading(forwardAxis(p->m_boundFrame.GetLocatorWs().m_rot.m));
    float diff = current - desired;
    if (diff >= 180.0f)
        desired = current + (360.0f - diff);
    else {
        if (diff <= -180.0f)
            diff += 360.0f;
        desired = current - diff;
    }
    diff = current - desired;
    float rate = scale->m[0] + 0.2f;
    rate = (rate > 0.7f ? rate : 0.7f) * 3.6f;
    float dt = GetProcessDeltaTime();
    float x = dt * rate;
    float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    auto& velocity = at<float>(obj, 0x70);
    float step = rate * (velocity + diff * dt);
    velocity = (velocity - dt * step) * decay;
    float delta = (diff + step) * decay;
    float lower = diff - GetProcessDeltaTime() * 360.0f;
    float upper = diff + GetProcessDeltaTime() * 360.0f;
    delta = delta > lower ? delta : lower;
    delta = delta < upper ? delta : upper;
    float halfAngle = (delta - diff) * 0.01745329252f * 0.5f;
    float sn = sinf(halfAngle);
    __m128 yaw = _mm_setr_ps(0, sn, 0, cosf(halfAngle));
    yaw *= UnkV_RsqrtNR(UnkV_Dot4(yaw, yaw));
    rotation->m = UnkQ_Mul(rotation->m, yaw);
}

// @func 0x0047fb60
void sub_047fb60(Swim* s)
{
    auto& valid = at<bool>(s, 0xb91);
    auto& level = at<float>(s, 0xbb0);
    auto& pos = at<Vec>(s, 0xba0);
    if (g_15f5110[0xd0]) {
        valid = true;
        level = 5.0f;
        auto loc = player(s)->m_boundFrame.GetLocatorWs();
        pos = vertical(level) + loc.m_pos.m;
        return;
    }
    auto* job = &at<Unk_CastJob>(s, 0x130);
    auto& start = at<Vec>(s, 0x200);
    auto& dir = at<Vec>(s, 0x210);
    auto& hit = at<Unk_ProbeResult>(s, 0x230);
    float t;
    if (sub_0935fa0(job)) {
        sub_0927f80(job);
        sub_0923d00("", 0, "");
        t = sub_09247e0(job, dir, &hit);
    } else {
        sub_0923d00("", 0, "");
        Unk_SwimFilter filter = {};
        filter.flags = 4;
        t = _SimpleProbe(&start, &dir, &hit, &filter, 0.0f, false, 0, 0.0f);
    }
    valid = t > 0 && (hit.m_surface & 0x4000);
    if (valid) {
        float y = start.m[1] + t * dir.m[1];
        pos = start;
        pos.m[1] = y;
        level = y - player(s)->m_boundFrame.GetLocatorWs().m_pos.m[1];
        if (g_15f5110[0x1e7]) {
            sub_0c84610(2);
            sub_0c84640("Water surface: %.2f\n", pos.m[1]);
            sub_0c84610(2);
            sub_0c84640("Water level: %.2f\n", level);
        }
    }
    auto origin = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    origin.m[1] = headPosition(s).m[1];
    start = origin.m + vertical(at<float>(s, 0xbb8));
    dir = vertical(-30.0f);
    sub_0935c70(job, 1, 1, 0, 7, nullptr, 0);
    Unk_SwimFilter filter = {};
    filter.flags = 4;
    sub_0923d00("", 0, "");
    sub_09245a0(job, &start, &dir, &filter);
    at<bool>(s, 0xb92) = valid;
}

// @func 0x00481f90
void sub_0481f90(Swim* s, uint32_t, const BoundFrame* frame)
{
    if (auto* layer = sub_09fa100(sub_07dcc00(player(s)), 0x751015f8))
        sub_09c6e90(reinterpret_cast<AnimLayer*>(layer), 0.4f, 1);
    s->move.sub_07f4e80(0, true);
    s->move.CreateAction(2);
    void* memory = ::operator new(0x58);
    void* update = ::operator new(0x90);
    sub_0498530(update, 0xb72ab432, 0.5f, 0.5f, frame, 2);
    void* move = ::operator new(0x10);
    at<void**>(move, 0) = vt_014b9008 + 2;
    at<bool>(move, 8) = false;
    auto* finish = new Unk_14b8cd8(0xb72ab432);
    auto* action = new (memory) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    at<void**>(action, 0) = vt_014b7f60 + 2;
    sub_04f9e10(&at<Unk_PlayerAnimRequest>(action, 0x48));
    s->move.sub_07f4cd0(0, action);
    Unk_BoxedValue a = {}, b = {}, c = {}, d = {};
    sub_0777390(&g_1642b90, 0x9a911bd6, &a, &b, &c, &d);
    FactEntry entries[16];
    FactDictionary dict = {entries, 16, 0};
    Unk_BoxedValue id = {at<uint32_t>(player(s), 0xa8), 0, 3};
    FactEntry entry(0xb01c028e, id);
    sub_0007480(&dict, &entry);
    sub_0016fc0(g_1565d90, 0x9a911bd6, &dict, &g_16207d0, nullptr);
    at<bool>(s, 0xbfa) = true;
}

// @func 0x0047bde0
void sub_047bde0(Swim* s)
{
    auto& detector = at<Unk_WaterDetector>(s, 0xa30);
    detector.sub_09487c0(0.2f);
    auto loc = player(s)->m_boundFrame.GetLocatorWs();
    detector.Update(loc.m_pos.m + vertical(-0.5f), 5.0f);
    UpdateAttachObject(s);
    sub_04811d0(s);
    slot<void>(s, 0x1b8);
    if (!at<bool>(s, 0xb91))
        return;
    float d = depth(s);
    auto pos = surface(s);
    float limit = slot<float>(s, 0x338);
    auto& state = at<int>(s, 0xb60);
    auto& delay = at<float>(s, 0xb64);
    auto& submerged = at<bool>(s, 0xb68);
    bool special = mode(s, 0x12);
    if (special || slot<bool>(s, 0x1d0)) {
        state = special ? 2 : 1;
        if (!special)
            delay = 0.2f;
        if (!submerged) {
            slot<bool>(s, 0x128);
            auto* camera = GetPtr(at<int>(player(s), 0x27d4));
            float y = at<float>(camera, 0x124);
            player(s)->m_boundFrame.GetLocatorWs();
            if (pos.m[1] - y > 0.2f)
                submerged = true;
        }
    } else {
        delay -= GetProcessDeltaTime();
        if (delay <= 0.0f && pos.m[1] - 0.1f < player(s)->m_boundFrame.GetLocatorWs().m_pos.m[1])
            state = 0;
        submerged = false;
    }
    auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(player(s)), 0x48);
    int next = slot<Process*>(s, 0x2a0) ? 2 : int(d > limit);
    if (at<int>(s, 0x128) != next) {
        at<int>(s, 0x128) = next;
        const char* name = next == 2 ? "swim-carry-object" : next == 1 ? "swim-underwater" : "swim-default";
        overlays->sub_09ee180(sub_04b0050(name), false);
        at<bool>(s, 0xbbc) = true;
    }
    void* camera = &g_158afd0;
    uint64_t params = 0x200000000ull | (state == 2 ? 300 : 600);
    sub_028c780(at<uint32_t>(player(s), 0x27d4), &camera, 0, &params, nullptr);
    if (at<float>(s, 0xb80) >= 0)
        at<float>(s, 0xb80) -= GetProcessDeltaTime();
}

// @func 0x0047ff00
void sub_047ff00(Swim* s)
{
    auto& ready = at<bool>(s, 0xb93);
    auto& pending = at<bool>(s, 0xb94);
    auto& flag = at<bool>(s, 0xb95);
    auto& distance = at<float>(s, 0xbb4);
    if (!at<bool>(s, 0xb91)) {
        ready = pending = flag = false;
        distance = 0;
        at<float>(s, 0xac4) = 0;
        return;
    }
    auto* ray = &at<Unk_CastJob>(s, 0x2a0);
    auto& start = at<Vec>(s, 0x370);
    auto& dir = at<Vec>(s, 0x380);
    auto& hit = at<Unk_ProbeResult>(s, 0x3a0);
    float t = -1;
    if (sub_0935fa0(ray)) {
        sub_0927f80(ray);
        sub_0923d00("", 0, "");
        t = sub_09247e0(ray, dir, &hit);
        ready = true;
    } else if (pending) {
        sub_0923d00("", 0, "");
        Unk_SwimFilter filter = {};
        filter.flags = 0x10001a;
        t = _SimpleProbe(&start, &dir, &hit, &filter, 0, false, 0, 0);
        ready = true;
    } else {
        ready = false;
        flag = false;
    }
    auto* sphere = &at<Unk_CastJob>(s, 0x410);
    if (sub_0937210(sphere)) {
        sub_0927f80(sphere);
        flag = sub_0937810(sphere, 0, 0) && (sub_0937ba0(sphere, 0, 0) & 0x400000);
        sub_0937230(sphere);
    } else {
        flag = false;
    }
    auto& water = at<Vec>(s, 0xba0);
    auto& range = at<float>(s, 0xbb8);
    if (ready) {
        distance = t > 0 ? -(t * dir.m[1]) : range;
        distance += water.m[1] - start.m[1];
        at<float>(s, 0xac4) = water.m[1] - distance;
    }
    auto pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    pos.m[1] = headPosition(s).m[1];
    pos.m += vertical(-0.5f);
    Vec origin = water.m[1] < pos.m[1] ? water : pos;
    start = origin;
    dir = vertical(-range);
    sub_0935c70(ray, 1, 1, 0, 7, nullptr, 0);
    Unk_SwimFilter filter = {};
    filter.flags = 0x10001a;
    sub_0923d00("", 0, "");
    sub_09245a0(ray, &start, &dir, &filter);
    sub_0936fc0(sphere, 1, 1, 0, 7, nullptr, 0);
    sub_09372b0(sphere, 0, 0.1f);
    Vec end = vertical(-range) + origin.m;
    sub_0937240(sphere, 0, &origin, &end);
    sub_09375a0(sphere, 0, &filter);
    sub_09370e0(sphere, "", 0, "", 0);
    pending = true;
}

static inline __m128 yawRotation(float halfAngle)
{
    float sn = sinf(halfAngle);
    __m128 q = _mm_setr_ps(0, sn, 0, cosf(halfAngle));
    return q * UnkV_RsqrtNR(UnkV_Dot4(q, q));
}

static inline __m128 normalized(__m128 v)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
}

struct SwimHit {
    Unk_ProbeResult hit;
    int extra;
    SwimHit() : extra(0)
    {
        hit.m_normal = _mm_setzero_ps();
        hit.m_surface = 0;
        hit.m_t = -1;
        memset(&hit.m_hBody, 0, sizeof(hit.m_hBody));
        hit.m_hRec = nullptr;
        hit.m_hPid = 0;
    }
    float cast(Vec start, Vec direction, float radius)
    {
        sub_0923d00("", 0, "");
        Unk_SwimFilter filter = {};
        filter.flags = 0x10001a;
        return _SimpleProbe(&start, &direction, &hit, &filter, radius, false, 0, 0);
    }
};

// @func 0x00481620
bool sub_0481620(Swim* s, uint32_t id, const Locator* source, int, Locator* out, Locator* adjusted)
{
    Locator ref = *source;
    Locator pose(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    auto* control = sub_07dcc00(player(s));
    if (!sub_09dcbd0(control, id, source, &pose, false, 1.0f))
        return false;
    float startY = source->m_pos.m[1];
    SwimHit ground;
    if (ground.cast(pose.m_pos.m + vertical(1), vertical(-2), 0.1f) < 0)
        return false;
    float offset = ground.hit.m_point.m[1] - startY;
    if (__builtin_fabsf(offset) > 1.2f && offset < 0)
        return false;
    ref.m_pos.m += vertical((offset + 0.1f) + 0.05f);
    Locator end(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    if (sub_09dcbd0(control, id, &ref, &end, false, 1.0f)) {
        __m128 delta = end.m_pos.m - ref.m_pos.m;
        __m128 dir = normalized(delta);
        __m128 from = ref.m_pos.m + vertical(0.2f);
        __m128 to = dir * _mm_set1_ps(0.2f) + (delta + from);
        SwimHit path;
        float correction = 0;
        if (path.cast(from, to - from, 0.1f) >= 0) {
            float length = UnkV_SafeSqrt(UnkV_Dot3(delta, delta))[0];
            correction = length - length * path.hit.m_t;
            if (correction > 0.1f)
                return false;
        }
        __m128 flat = normalized(_mm_blend_ps(dir, _mm_setzero_ps(), 2));
        __m128 left = UnkQ_Rotate(yawRotation(0.7853982f), flat) * _mm_set1_ps(0.5f);
        __m128 right = UnkQ_Rotate(yawRotation(-0.7853982f), flat) * _mm_set1_ps(0.5f);
        for (int i = 0; i <= 2; ++i) {
            SwimHit side;
            __m128 origin = vertical(i * 0.4f + 0.1f) + end.m_pos.m;
            auto blocked = [&](const __m128 v) {
                float t = side.cast(origin, (origin + v) - origin, 0.05f);
                return (t < 0 ? 0.5f : t * 0.5f) < 0.35f;
            };
            if (blocked(left) || blocked(right))
                return false;
        }
        if (correction != 0)
            ref.m_pos.m += dir * _mm_set1_ps(-correction);
    }
    *out = pose;
    *adjusted = ref;
    return true;
}

// @func 0x004811d0
void sub_04811d0(Swim* s)
{
    if (!at<bool>(s, 0xbf9) || at<bool>(s, 0xbfa))
        return;
    static const uint32_t id = 0x7b92fdfe;
    auto& frame = at<BoundFrame>(s, 0xc00);
    auto pos = frame.GetLocatorWs().m_pos;
    auto& base = at<uint32_t>(s, 0xc60);
    for (uint32_t i = base; i < base + 4; ++i) {
        float angle = float(i) * 3.1415927f * 0.0625f;
        Locator plus(pos.m, UnkQ_Mul(frame.GetLocatorWs().m_rot.m, yawRotation(angle * 0.5f)));
        Locator minus(pos.m, UnkQ_Mul(frame.GetLocatorWs().m_rot.m, yawRotation(angle * -0.5f)));
        Locator out(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1)), adjusted = out;
        if (sub_0481620(s, id, &plus, base, &out, &adjusted) ||
            (i && sub_0481620(s, id, &minus, base + 1, &out, &adjusted))) {
            BoundFrame result(adjusted, frame);
            sub_0481f90(s, id, &result);
            return;
        }
    }
    base += 4;
    if (int32_t(base) >= 16)
        at<bool>(s, 0xbf9) = false;
}

static inline float damp(float& current, float& velocity, float target, float speed, float dt)
{
    float x = dt * speed;
    float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    float delta = current - target;
    float step = dt * (velocity + speed * delta);
    velocity = decay * (velocity - speed * step);
    current = decay * (delta + step) + target;
    return current;
}

// @func 0x00482df0
void UpdateAdditiveValues(void* obj, Character* p, const Vec* scale, float angle, float reference)
{
    float radians = angle * 0.01745329252f;
    __m128 axis = _mm_setr_ps(0, 0, 1, 0);
    __m128 a = UnkQ_Rotate(yawRotation(radians * 0.5f), axis);
    __m128 b = UnkQ_Rotate(yawRotation(reference * 0.01745329252f * 0.5f), axis);
    float dot = UnkV_Dot3(a, b)[0];
    dot = dot > -1.0f ? dot : -1.0f;
    float difference = acosf(dot < 1.0f ? dot : 1.0f);
    float x = -sinf(radians);
    float y = -cosf(radians);
    float degrees = difference * 57.29578f;
    if (scale->m[0] < 0.2f)
        x = y = degrees = 0;
    auto* settings = slot<const void*>(controller(p), 0x188);
    float dt = GetProcessDeltaTime();
    auto& horizontal = at<float>(settings, 0x84);
    RECON_ASSERT(horizontal >= 0.0f, "pSwimSettings->m_additiveHoriAngleDeltaDeg >= 0.f",
                 SWIM_FILE, "UpdateAdditiveValues", 0x271);
    float h = damp(at<float>(obj, 0x80), at<float>(obj, 0x94), degrees / horizontal,
                   at<float>(settings, degrees > horizontal ? 0x88 : 0x8c), dt);
    float delta = at<float>(obj, 0x58) - at<float>(obj, 0x54);
    float limit = at<float>(settings, 0x90);
    float v = damp(at<float>(obj, 0x84), at<float>(obj, 0x98), delta / limit,
                   at<float>(settings, __builtin_fabsf(delta) > limit ? 0x94 : 0x98), dt);
    h = h > 0 ? h : 0;
    h = h < 1 ? h : 1;
    v = v < 1 ? v : 1;
    v = v > -1 ? v : -1;
    sub_04832e0(obj, p, h * x, y * h, v);
}

// @func 0x00482980
void sub_0482980(void* action, Character* p)
{
    sub_049a3e0(action, p);
    auto forward = forwardAxis(p->m_boundFrame.GetLocatorWs().m_rot.m);
    auto flat = _mm_blend_ps(at<Vec>(action, 0x60).m, _mm_setzero_ps(), 10);
    auto direction = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), forward);
    float desired = heading(direction);
    float angle = fmodf(desired - heading(forward), 360.0f);
    if (angle < -180)
        angle += 360;
    else if (angle > 180)
        angle -= 360;
    auto& target = at<float>(action, 0x48);
    auto& speed = at<float>(action, 0x4c);
    damp(speed, at<float>(action, 0x70), target, 8.0f, GetProcessDeltaTime());
    at<float>(sub_09f9630(sub_07dcc00(p)), 0x78) = speed;
    float reference = at<float>(sub_09fa7b0(sub_07dcc00(p)), 4);
    auto* turn = &at<uint8_t>(p, 0x1e20);
    if (target > 0) {
        int side = 0;
        if (!(angle * reference >= 0) && !(speed < 0.1f)) {
            bool a = slot<bool>(controller(p), 0x268);
            bool b = slot<bool>(controller(p), 0x270);
            bool c = slot<bool>(controller(p), 0x278);
            bool d = slot<bool>(controller(p), 0x280);
            bool e = slot<bool>(controller(p), 0x288);
            bool f = slot<bool>(controller(p), 0x280);
            if (a || c || e) {
                if (angle < 0 && reference > 0)
                    side = 2;
                else if (angle > 0 && reference < 0)
                    side = 1;
            }
            if (!side && (b || d || f)) {
                if (angle < 0 && reference > 0)
                    side = 1;
                else if (angle > 0 && reference < 0)
                    side = 2;
            }
        }
        sub_0566470(turn, p, side, angle, 4.0f, 36000.0f);
    } else if (target == 0 && speed < 0.02f) {
        sub_05667c0(turn, p, 0.0f);
    }
    Vec amount = _mm_set1_ps(speed);
    UpdateAdditiveValues(action, p, &amount, angle, reference);
    at<float>(action, 0x50) = speed;
}

// Shortest arc between unit vectors. Keep the original fixed half-turn fallback.
static inline __m128 arc(__m128 from, __m128 to)
{
    auto identity = _mm_setr_ps(0, 0, 0, 1);
    float d = UnkV_Dot3(from, to)[0];
    if (!(d < 0.999999f))
        return identity;
    auto c = from * _mm_permute_ps(to, 9) - to * _mm_permute_ps(from, 9);
    auto axis = _mm_permute_ps(c, 9);
    float length = UnkV_SafeSqrt(UnkV_Dot3(axis, axis))[0];
    if (!(length > 1e-5f))
        return d < 0 ? _mm_setr_ps(0, 1, 0, 0) : identity;
    float w2 = d * 0.5f + 0.5f;
    float s2 = 0.5f - d * 0.5f;
    float scale = (s2 <= 0 ? 0 : __builtin_sqrtf(s2)) / length;
    axis *= _mm_set1_ps(scale);
    axis[3] = w2 <= 0 ? 0 : __builtin_sqrtf(w2);
    return axis;
}

// @func 0x0047d770
void sub_047d770(Swim* s)
{
    if (!at<bool>(s, 0xa29) || !at<bool>(s, 0xb93))
        return;
    Vec pos = player(s)->m_boundFrame.GetLocatorWs().m_pos;
    pos.m[1] = at<float>(s, 0xac4);
    BoundFrame initial = player(s)->m_boundFrame;
    auto q = initial.GetLocatorWs().m_rot.m;
    auto yAxis = _mm_setr_ps(0, 1, 0, 0);
    float x = q[0] * q[1] - q[3] * q[2];
    float y = -(q[0] * q[0] + q[2] * q[2]);
    float z = q[1] * q[2] + q[3] * q[0];
    auto v = _mm_setr_ps(x, y, z, y);
    __m128 rot = UnkQ_Mul(q, arc(v + v + yAxis, yAxis));
    initial.sub_0a7c000(pos);
    initial.sub_0a7c0a0(rot);
    BoundFrame result = initial;
    __m128 motion = _mm_blend_ps(at<Vec>(player(s), 0x1e90).m, _mm_setzero_ps(), 2);
    if (UnkV_Dot3(motion, motion)[0] > 0.01f) {
        result.sub_0a7c0a0(UnkQ_Mul(rot, arc(forwardAxis(rot), normalized(motion))));
        SwimHit ground;
        auto point = result.GetLocatorWs().m_pos;
        if (ground.cast(point.m + vertical(0.5f), vertical(-1), 0.05f) >= 0) {
            point.m[1] = ground.hit.m_point.m[1];
            result.sub_0a7c000(point);
        }
    }
    at<bool>(s, 0xbf9) = true;
    at<BoundFrame>(s, 0xc00) = result;
    at<int>(s, 0xc60) = 0;
    at<bool>(s, 0xbfa) = false;
}

namespace {
struct SettingPatch {
    uint32_t base;
    const Unk_ScriptLambda* lambda;
};
const SettingPatch* lookupPatch(uint32_t id)
{
    auto* p = sub_0bc4d50(id, 0xfcdeaa5a, nullptr);
    if (!p)
        p = sub_0bc4d50(id, 0x4bd6aa97, nullptr);
    return static_cast<const SettingPatch*>(p);
}
void applyPatch(const SettingPatch* patch, void* dst)
{
    if (patch->lambda) {
        Unk_ScriptValue arg;
        arg.m_ptr = dst;
        EvalEx(patch->lambda, 1, &arg);
    }
}
void blendBreathEffect(Swim* s)
{
    auto* patch = lookupPatch(0x3f6ee436);
    auto* p = player(s);
    alignas(16) uint8_t base[0x1110], target[0x1110];
    memcpy(base, g_1a85e50 + at<uint32_t>(p, 0x27d4) * sizeof(base), sizeof(base));
    memcpy(target, g_1a85e50 + at<uint32_t>(p, 0x27d4) * sizeof(target), sizeof(target));
    auto alternate = sub_0be0120(at<int>(p, 0x27d4));
    auto id = sub_0be0080(at<int>(player(s), 0x27d4));
    if (sub_0be1350(at<int>(player(s), 0x27d4)))
        id = alternate;
    auto* src = LookupPointerOrDefault(id, nullptr);
    if (src) {
        memcpy(target, src, sizeof(target));
        applyPatch(patch, target);
    } else if (auto* current = lookupPatch(id)) {
        if (auto* data = LookupPointerOrDefault(current->base, nullptr)) {
            memcpy(base, data, sizeof(base));
            applyPatch(current, base);
            memcpy(target, base, sizeof(target));
            applyPatch(patch, target);
        }
    }
    sub_0bd4360(at<int>(player(s), 0x27d4), src ? src : base, target, 100,
                player(s), at<float>(s, 0xbf0));
}
} // namespace

// @func 0x00480850
void sub_0480850(Swim* s)
{
    auto* params = slot<const void*>(s, 0x348);
    if (!params)
        return;
    float dt = GetProcessDeltaTime();
    auto& breath = at<float>(s, 0xb6c);
    auto& delay = at<float>(s, 0xb70);
    auto& timer = at<float>(s, 0xb74);
    auto& rise = at<float>(s, 0xbe4);
    auto& fall = at<float>(s, 0xbe8);
    auto& rate = at<float>(s, 0xbec);
    auto& value = at<float>(s, 0xbf0);
    auto& peak = at<float>(s, 0xbf4);
    auto& clear = at<bool>(s, 0xbf8);
    if (slot<bool>(s, 0x1d8) || !g_15f5110[0x1f0]) {
        breath += dt / at<float>(params, 8);
        timer = 0;
        delay = at<float>(params, 0xc);
        if (value > 0)
            clear = true;
    } else if (delay > 0) {
        delay -= dt;
        if (!(delay > 0))
            delay = 0;
    } else {
        breath -= dt / at<float>(params, 4);
    }
    breath = breath < 1 ? breath : 1;
    breath = breath > 0 ? breath : 0;
    if (g_15f5110[0x1e4]) {
        sub_0c84610(2);
        sub_0c84640("Breath Level: %0.2f\n", breath);
    }
    value += dt * rate;
    if (value >= peak) {
        value = peak;
        rate = -fall;
    } else if (value <= 0) {
        rise = fall = rate = value = peak = 0;
        if (clear) {
            clear = false;
            sub_0bdec70(at<uint32_t>(player(s), 0x27d4), reinterpret_cast<RenderSettingProcess*>(player(s)));
        }
    }
    const auto* settings = slot<const void*>(s, 0x188);
    auto& level = at<float>(settings, 0xa4);
    if (level >= breath && (timer += dt) >= 1.0f) {
        float amount = slot<float>(at<void*>(player(s), 0x3e8), 0x108);
        float weight = at<float>(settings, 0xa8);
        peak = (1 - amount) * (1 - weight) + weight * ((level - breath) / level);
        rise = (peak - value) / at<float>(settings, 0x9c);
        fall = peak / at<float>(settings, 0xa0);
        rate = rise;
        if (breath > 0)
            timer = 0;
    }
    if (breath == 0 && at<bool>(slot<const void*>(s, 0x188), 0x80) && timer >= 1.0f) {
        alignas(16) uint8_t rec[0x880];
        sub_003c350(rec, 6);
        at<void**>(rec, 0) = vt_014b8088 + 2;
        auto& handle = at<Unk_ProcessHandle>(rec, 8);
        assign(handle, player(s));
        at<int>(rec, 0xb0) = at<int>(params, 0x10);
        sub_003c800(rec, handle.m_pRec, handle.m_id);
        timer = 0;
        sub_003c7e0(rec);
    }
    if (value > 0)
        blendBreathEffect(s);
}

static inline auto swimLayer(Swim* s) -> Unk_AnimStateLayer*
{
    return sub_09fad80(sub_07dcc00(player(s)));
}
static inline void playSwim(Swim* s, uint32_t id, const BoundFrame* frame = nullptr)
{
    sub_09cd8e0(swimLayer(s), id, frame, -1.0f);
}

static inline void writeMoveBlock(PlayerMoveSequencer* seq, uint32_t id, __m128 value)
{
    void* block = seq->m_blockHeap.sub_0c648e0();
    auto& high = at<int64_t>(seq, 0x10);
    auto count = at<int64_t>(seq, 0xa0);
    if (count > high)
        high = count;
    if (block) {
        at<Vec>(block, 0) = value;
    } else {
        sub_0c84610(6);
        sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
    }
    seq->sub_07f4500(id, block);
}

static inline void swimTransitions(Swim* s, const uint8_t* flags, float d, float bottom,
                                   bool canChange)
{
    bool transition = slot<bool>(s, 0x258);
    if (at<bool>(s, 0xb93))
        player(s)->m_boundFrame.GetLocatorWs();
    bool carrying = slot<bool>(s, 0x358);
    bool blocked = slot<bool>(s, 0x1f8);
    bool up = sub_07be4e0(joypad(player(s)), 0xabd6b2bd, false);
    bool down = sub_07be4e0(joypad(player(s)), 0x59c6a3da, false);
    bool allowShallow = flags[0x15];
    bool allowDeep = flags[0x16];
    Process* object = nullptr;
    if (at<bool>(player(s), 0x1f92))
        object = resolve(at<Unk_ProcessHandle>(player(s), 0x1fc0));
    float low = slot<float>(s, 0x330);
    float high = slot<float>(s, 0x338);
    if (at<bool>(s, 0xbe0)) {
        playSwim(s, 0x73168099);
        at<bool>(s, 0xbe0) = false;
        return;
    }
    if (at<bool>(s, 0xbe1)) {
        playSwim(s, 0x2a2e301d);
        at<bool>(s, 0xbe1) = false;
        return;
    }
    if (at<bool>(s, 0xb86)) {
        if (!mode(s, 0x10))
            at<bool>(s, 0xb86) = false;
        return;
    }
    auto& dive = at<bool>(s, 0xb85);
    auto& rise = at<bool>(s, 0xb87);
    auto& cooldown = at<float>(s, 0xb80);
    auto canDive = [&]() {
        return !dive && !carrying && slot<bool>(s, 0x180) && canChange && !blocked && cooldown <= 0;
    };
    if (down) {
        if (canDive() && allowShallow && at<bool>(s, 0xb93) && high > d && bottom > low) {
            BoundFrame frame = player(s)->m_boundFrame;
            playSwim(s, 0xd41b2025, &frame);
            cooldown = at<float>(slot<const void*>(s, 0x188), 0x48);
            Unk_BoxedValue a = {}, b = {}, c = {}, e = {};
            sub_0777390(&g_1642b90, 0xe7a4dfcc, &a, &b, &c, &e);
            dive = true;
            return;
        }
        if (canDive() && allowShallow && at<bool>(s, 0xb93) && high > d && low > bottom) {
            sub_04823b0(s);
            return;
        }
        if (canDive() && allowDeep && d > high && at<bool>(s, 0xb93)) {
            playSwim(s, 0xd41b2025);
            dive = true;
            return;
        }
    } else if (!transition && dive && !carrying) {
        if (sub_09cd010(swimLayer(s), 0x2a2e301d))
            playSwim(s, 0x2a2e301d);
        dive = false;
        return;
    }
    if (up) {
        if (!rise && !carrying && slot<bool>(s, 0x230) && d > high && canChange) {
            playSwim(s, 0xeb3fb2b5);
            rise = true;
            return;
        }
    } else if (rise && d > high && !carrying && !slot<bool>(s, 0x350)) {
        if (sub_09cd010(swimLayer(s), 0x2a2e301d))
            playSwim(s, 0x2a2e301d);
        rise = false;
        return;
    }
    if (high > d && !carrying &&
        (!at<bool>(s, 0xb48) || at<float>(s, 0xb4c) > slot<float>(s, 0x140)) &&
        sub_09cd010(swimLayer(s), 0x300e1fa9)) {
        sub_0482440(s);
        return;
    }
    if (!(at<float>(s, 0xbb0) > high) || slot<bool>(s, 0x230) ||
        !object || !slot<bool>(object, 0x550))
        return;
    auto& frame = at<BoundFrame>(object, 0xd0);
    float y = frame.GetLocatorWs().m_pos.m[1];
    if (!(player(s)->m_boundFrame.GetLocatorWs().m_pos.m[1] < y) || rise || carrying)
        return;
    auto pos = frame.GetLocatorWs().m_pos;
    auto delta = pos.m - player(s)->m_boundFrame.GetLocatorWs().m_pos.m;
    Vec dir = normalized(_mm_blend_ps(delta, _mm_setzero_ps(), 2));
    slot<void>(object, 0x5b0, &dir, true, 2.5f);
}

// @func 0x0047c180
void sub_047c180(Swim* s, void* input)
{
    auto* flags = sub_04a0fd0(player(s));
    float speed = at<float>(flags, 0);
    float amount = sub_07be490(joypad(player(s)), 0);
    bool moving = amount > 0.01;
    if (moving)
        at<Vec>(s, 0xa10) = sub_07be3d0(joypad(player(s)), 0);
    auto* action = slot<void*>(s, 0x308);
    if (input && action) {
        float magnitude = at<float>(input, 0x90);
        auto v = slot<Vec>(input, 8);
        at<float>(action, 0x48) = magnitude;
        at<Vec>(action, 0x60) = v;
    }
    SwimHit wall;
    float t = slot<float>(s, 0x320, &wall.hit);
    if (t >= 0) {
        t = t > 0.2f ? t : 0.2f;
        if (amount > t) {
            float y = __builtin_fabsf(wall.hit.m_normal.m[1]);
            amount = y * amount + t * (1.0f - y);
        }
    }
    if (!at<bool>(s, 0xb91))
        return;
    float d = depth(s);
    float bottom = at<float>(s, 0xbb4);
    float factor = 1.0f;
    if (slot<bool>(player(s), 0x950)) {
        auto* data = LookupPointer(0x9a1edcd5);
        if (g_15dee08[0x32])
            data = LookupPointer(0x93926082);
        factor = at<float>(data, 0xc);
    }
    float blend = amount * 1.5f;
    blend = 0.5f > blend ? 0.5f : blend;
    sub_0477810(player(s), (blend < 1 ? blend : 1) * factor);
    auto forward = forwardAxis(player(s)->m_boundFrame.GetLocatorWs().m_rot.m);
    float dot = UnkV_Dot3(forward, at<Vec>(s, 0xa10).m)[0];
    float front = at<float>(slot<const void*>(s, 0x188), 0x70);
    float side = at<float>(slot<const void*>(s, 0x188), 0x74);
    auto* settings = slot<const void*>(s, 0x188);
    float weight = dot >= 0 ? dot * front + (1 - dot) * side
                            : (dot + 1) * side - dot * at<float>(settings, 0x78);
    auto* params = slot<const void*>(s, 0x190);
    weight = weight > 0 ? weight : 0;
    float desired = (weight < 1 ? weight : 1) * speed * amount;
    desired = desired > 0 ? desired : 0;
    float spring = at<float>(params, moving ? 0xc : 0x10);
    auto& current = at<float>(s, 0xa20);
    if (g_15f5110[0x1e6]) {
        sub_0c84610(2);
        sub_0c84640("Forward Speed: current: %0.2f desired:%0.2f spring:%0.2f\n", current, desired, spring);
    }
    damp(current, at<float>(s, 0xa24), desired, spring, GetProcessDeltaTime());
    bool canChange = !at<bool>(s, 0xb84);
    if (!at<bool>(slot<const void*>(s, 0x188), 0x64) && !slot<bool>(s, 0x1d8))
        canChange = false;
    if (g_15f5110[0x1e6]) {
        sub_0c84610(2);
        sub_0c84640("Forward speed: %.2f\n", current);
    }
    sub_09ce110(swimLayer(s), 2);
    swimTransitions(s, flags, d, bottom, canChange);
    if (g_15f5110[0x1e4]) {
        sub_0c84610(2);
        sub_0c84640("RequestDiveDown:%d, RequestFloatUp:%d\n", at<bool>(s, 0xb85), at<bool>(s, 0xb87));
    }
    auto* seq = sub_049dc80(player(s));
    writeMoveBlock(seq, 0x2ec5baec, at<Vec>(s, 0xa10).m);
    writeMoveBlock(sub_049dc80(player(s)), 0x27425d91, _mm_set1_ps(amount));
    seq = sub_049dc80(player(s));
    writeMoveBlock(seq, 0x4cc5eb5c, _mm_set1_ps(current));
}

namespace {
struct SwimPoints {
    Unk_WetTestPoint points[18];
    SwimPoints()
    {
        const uint32_t ids[] = {
            0x56b68bd7, 0xce0d66d3, 0x63470530, 0xbed82340, 0x1ec37151, 0x4f62cd9d,
            0xf23d57ff, 0x879756d8, 0xc7ccd918, 0x3411880a, 0xd5132d8f, 0xa5c6681c,
            0x9c4fb3b0, 0x4f62cd9d, 0x4f62cd9d, 0x8e1d5eef, 0x1ec37151, 0x9c4fb3b0
        };
        const float y[] = {-0.2f, 0.1f, 0.1f, -0.6f, 0.2f};
        for (unsigned i = 0; i != 18; ++i) {
            auto& point = points[i];
            point.m_attachId = ids[i];
            point.m_rot = _mm_setr_ps(0, 0, 0, 1);
            point.m_useDetector = i < 13;
            point.m_applyOffset = i >= 13;
            point.m_offY = i < 13 ? 0 : y[i - 13];
            point.m_offZ = i == 17 ? 0.2f : 0;
            point.m_detector = -1;
        }
    }
};
} // namespace

// @func 0x00477840
void sub_0477840(Process* p)
{
    switch (sub_0a7f240(p)) {
    case 0x4f875693:
    case 0x5ec9a3e7:
    case 0x6bbf0e20:
    case 0xc51f0c80:
    case 0xd69dcc37:
        return;
    }
    static SwimPoints points;
    // [V] Segment offsets 0x0c and 0x20 carry float settings, provisionally
    // called padding by the shared header. Store the exact float bit patterns.
    static Unk_WetSegment segments[] = {
        {0, 1, .1f, 0x3df5c28f, {}, 0, 0x3e4ccccd, 1, {{.48f, 0, 1, .1f}}},
        {2, 3, .1f, 0x3df5c28f, {}, 0, 0x3e4ccccd, 1, {{0, 0, .5f, .1f}}},
        {0, 1, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.48f, .1f, 1, .15f}}},
        {2, 3, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{0, .1f, .5f, .15f}}},
        {1, 1, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.48f, .15f, 1, .33f}}},
        {3, 3, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{0, .15f, .5f, .33f}}},
        {1, 4, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.48f, .33f, 1, .4f}}},
        {3, 4, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{0, .33f, .5f, .4f}}},
        {4, 4, .5f, 0x3e19999a, {}, 0, 0x3e4ccccd, 1, {{0, .4f, 1, .52f}}},
        {6, 6, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.1f, .8f, .5f, .94f}}},
        {8, 8, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.48f, .8f, .9f, .94f}}},
        {7, 7, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 3,
         {{.55f, .72f, .71f, .81f}, {.75f, .7f, .91f, .82f}, {.17f, .94f, .4f, 1}}},
        {9, 9, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 3,
         {{.1f, .72f, .23f, .81f}, {.31f, .7f, .45f, .82f}, {.62f, .94f, .81f, 1}}},
        {13, 13, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 1, {{.25f, .65f, .7f, .82f}}},
        {16, 15, .5f, 0x3d75c28f, {}, 0, 0x3e4ccccd, 1, {{.3f, .55f, .65f, .65f}}},
        {14, 14, .5f, 0x3e4ccccd, {}, 0, 0x3e4ccccd, 2,
         {{0, .65f, .26f, .82f}, {.7f, .65f, 1, .82f}}},
        {15, 15, .5f, 0x3dcccccd, {}, 0, 0x3e4ccccd, 2,
         {{0, .5f, .26f, .68f}, {.65f, .5f, 1, .68f}}},
        {17, 17, .5f, 0x3e19999a, {}, 0, 0x3d4ccccd, 1, {{0, 0, 1, 1}}}
    };
    static Unk_WetEmitter emitters[] = {
        {6, 6, {}, -.85f, .85f, 0x47f060fb, {}},
        {8, 8, {}, -.85f, .85f, 0x376f1b81, {}},
        {7, 7, {}, -.85f, .85f, 0x726218ad, {}},
        {9, 9, {}, -.85f, .85f, 0x02fd63d7, {}},
        {7, 9, {}, -.85f, .85f, 0x678e49c0, {}},
        {17, 17, {}, -1, 1, 0xbda168bd, {}}
    };
    static Unk_WetCounters counters;
    uint32_t flags = 0;
    sub_0a35dd0(g_172e520, p, 18, points.points, 18, segments, 11, g_15200f0,
                6, emitters, &counters, 1, &flags, true, true, true, true, true);
}

namespace {
inline __m128 readMoveBlock(Character* p, uint32_t key)
{
    auto* block = sub_049dc80(p)->sub_07f4490(key);
    return block ? at<Vec>(block, 0).m : _mm_setzero_ps();
}

inline __m128 dampVector(__m128 current, Vec& velocity, __m128 target, float speed, float dt)
{
    float x = dt * speed;
    float decay = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    __m128 delta = current - target;
    auto spring = _mm_set1_ps(speed);
    auto step = _mm_set1_ps(dt) * (velocity.m + spring * delta);
    velocity.m = _mm_set1_ps(decay) * (velocity.m - spring * step);
    return target + _mm_set1_ps(decay) * (delta + step);
}

inline float animationSpeed(Character* p, const void* curve, float phase, bool restricted,
                            float baseSpeed, float factor)
{
    if (!curve || !at<bool>(curve, 4)) {
        float speed = baseSpeed * factor;
        return restricted ? speed / 3.0f : speed;
    }
    float speed = sub_0866810(&at<Unk_PointCurve>(curve, 8), phase);
    if (slot<bool>(controller(p), 0x268)) {
        auto* data = sub_09fa7b0(sub_07dcc00(p));
        if (at<bool>(data, 0x2dd))
            speed /= 5.0f;
        else if (at<bool>(data, 0x2e0) && at<bool>(data, 0x2dc))
            speed /= 3.0f;
    }
    if (slot<bool>(controller(p), 0x270)) {
        auto* data = sub_09fa7b0(sub_07dcc00(p));
        if (at<bool>(data, 0x2dc))
            speed /= 5.0f;
        else if (at<bool>(data, 0x2e0) && at<bool>(data, 0x2dd))
            speed /= 3.0f;
    }
    return speed;
}

inline float clampRange(float x, float lo, float hi)
{
    x = x > lo ? x : lo;
    return x < hi ? x : hi;
}

void steerSwimmer(void* obj, Character* p, bool underwater, bool diving, bool rising,
                  bool special, bool restricted, float dt)
{
    auto camera = forwardAxis(sub_074a020(at<int>(p, 0x27d4)).m_rot.m);
    auto flat = _mm_blend_ps(camera, _mm_setzero_ps(), 10);
    Vec cameraForward = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_setr_ps(0, 0, 1, 0));
    auto forward = forwardAxis(p->m_boundFrame.GetLocatorWs().m_rot.m);
    Vec direction = _mm_blend_ps(forward, _mm_setzero_ps(), 2);
    Vec up = _mm_setr_ps(0, 1, 0, 0);
    Vec rotation = sub_0c6e230(direction, up, true);
    auto approachZero = [dt](float x) {
        float step = dt > 0 ? dt : 0;
        return x + clampRange(-x, -step, step);
    };
    rotation.m[0] = approachZero(rotation.m[0]);
    rotation.m[2] = approachZero(rotation.m[2]);
    Vec scale = _mm_set1_ps(2.0f);
    sub_047ad90(obj, p, &rotation, &cameraForward, &scale);

    float target = 0;
    if ((underwater || diving) && g_15f5110[0x1f1] && !restricted && !special) {
        target = camera[1] * (camera[1] > 0 ? -1.0f : -2.2f);
        if (rising)
            target = clampRange(target, 0.3926991f, 1.0471976f);
        target = clampRange(target, -1.0471976f, 1.0471976f);
    }
    auto& pitch = at<float>(obj, 0xb8);
    damp(pitch, at<float>(obj, 0x98), target, 5.0f, dt);
    if (auto* action = slot<void*>(controller(p), 0x308)) {
        at<float>(action, 0x54) = pitch * 57.29578f;
        at<float>(action, 0x58) = target * 57.29578f;
    }
    float half = pitch * 0.5f;
    float sn = sinf(half);
    auto tilt = _mm_setr_ps(sn, 0, 0, cosf(half));
    tilt *= UnkV_RsqrtNR(UnkV_Dot4(tilt, tilt));
    auto q = UnkQ_Mul(rotation.m, tilt);
    p->sub_07cded0(q * UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

void updateWaterHeight(void* obj, Character* p, float dt)
{
    auto* water = slot<Unk_WaterDetector*>(controller(p), 0x1e0);
    float y;
    if (g_15f5110[0xd0]) {
        y = p->m_boundFrame.GetLocatorWs().m_pos.m[1] + 5.0f;
    } else if (water->m_80) {
        if (!at<bool>(water, 0x30) || !at<bool>(water, 0x31))
            return;
        y = at<Vec>(water, 0x40).m[1];
    } else {
        if (!water->m_pResult || !at<bool>(water->m_pResult, 0x38))
            return;
        y = at<Vec>(water->m_pResult, 0x10).m[1];
    }
    at<Vec>(obj, 0x50) = _mm_set1_ps(y);
    auto flow = slot<Vec>(controller(p), 0x2c0);
    auto& drift = at<Vec>(obj, 0x10);
    drift = dampVector(drift.m, at<Vec>(obj, 0x20), flow.m, 15.0f, dt);
}

void notifySurface(Character* p)
{
    Unk_BoxedValue a = {}, b = {}, c = {}, d = {};
    sub_0777390(&g_1642b90, 0x496478de, &a, &b, &c, &d);
    FactEntry entries[16];
    FactDictionary dict = {entries, 16, 0};
    Unk_BoxedValue id = {at<uint32_t>(p, 0xa8), 0, 3};
    FactEntry entry(0xb01c028e, id);
    sub_0007480(&dict, &entry);
    sub_0016fc0(g_1565d90, 0x496478de, &dict, &g_16207d0, nullptr);
}

float surfaceSpeed(void* obj, float position, float water, float dt)
{
    if (water - position > 1)
        water = position + 1;
    auto& height = at<Vec>(obj, 0x60);
    height = dampVector(_mm_set1_ps(position), at<Vec>(obj, 0x40), _mm_set1_ps(water), 4, dt);
    float speed = (height.m[0] - position) * UnkV_RecipNR(_mm_set1_ps(dt))[0];
    at<float>(obj, 0xb4) = speed;
    return speed;
}

inline float easeVelocity(float& progress, float dt)
{
    progress += dt;
    if (progress > 1)
        progress = 1;
    float t = 1 - progress;
    float fifth = 1.5f * powf(t, 5.0f);
    return 1 - (2.5f * powf(t, 3.0f) - fifth);
}

inline float vectorLength(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v))[0];
}

inline float cameraSpeed(Character* p, __m128 direction, __m128 velocity)
{
    auto view = at<Vec>(&g_172db10[at<uint32_t>(p, 0x27d4)], 0x260).m;
    float y = UnkV_Dot3(view, direction)[0] < 0 ? -view[1] : view[1];
    float slope = y * UnkV_RecipNR(_mm_set1_ps(vectorLength(view)))[0];
    float sign = slope < 0 ? -1 : slope == 0 ? 0 : 1;
    float amount = powf(__builtin_fabsf(slope + 0.01f), 0.8f) * sign;
    return vectorLength(velocity) * amount;
}
} // namespace


// [N] GetInitialVelocity assertion at 0x47a34a. The name may belong to
// an inlined accessor. This callback also steers and dispatches the move.
// @func 0x00479420
void GetInitialVelocity(void* obj, Character* p)
{
    auto direction = readMoveBlock(p, 0x2ec5baec);
    auto magnitude = readMoveBlock(p, 0x27425d91);
    auto forward = readMoveBlock(p, 0x4cc5eb5c);
    auto flags = at<uint16_t>(sub_04a0fd0(p), 4);
    bool restricted = slot<bool>(controller(p), 0x1f8);
    if (auto* layer = sub_09fad80(sub_07dcc00(p))) {
        auto* data = sub_09fa7b0(sub_07dcc00(p));
        memset(&at<uint8_t>(data, 0x2dc), 0, 5);
        sub_09fe4c0(layer, sub_047ace0, p);
        at<bool>(sub_09fa7b0(sub_07dcc00(p)), 0x2e1) = restricted;
    }
    auto* settings = slot<const void*>(controller(p), 0x188);
    auto* params = slot<const void*>(controller(p), 0x190);
    float factor = 1.0f;
    if (slot<bool>(p, 0x950)) {
        auto* data = LookupPointer(0x9a1edcd5);
        if (g_15dee08[0x32])
            data = LookupPointer(0x93926082);
        factor = at<float>(data, 8);
    }
    float baseSpeed = at<float>(params, 0);
    uint32_t id = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(p)))->sub_09e2e50();
    auto* curve = slot<const void*>(controller(p), 0x198, id);
    float desired = animationSpeed(p, curve, phase, restricted, baseSpeed, factor);
    float dt = GetProcessDeltaTime();
    float speed = damp(at<float>(obj, 0x9c), at<float>(obj, 0x7c), desired, at<float>(params, 4), dt);
    auto& motion = at<Vec>(obj, 0xa0);
    motion = dampVector(motion.m, at<Vec>(obj, 0x80), (forward * direction) * _mm_set1_ps(speed),
                        at<float>(params, 8), dt);
    __m128 horizontal = motion.m;
    if (g_1520224)
        horizontal += at<Vec>(obj, 0x10).m;
    bool underwater = slot<bool>(controller(p), 0x230);
    bool diving = slot<bool>(controller(p), 0x238);
    bool rising = slot<bool>(controller(p), 0x240);
    bool special = slot<bool>(controller(p), 0x298);
    steerSwimmer(obj, p, underwater, diving, rising, special, restricted, dt);
    Vec pos = p->m_boundFrame.GetLocatorWs().m_pos;
    updateWaterHeight(obj, p, dt);
    horizontal[1] = 0;
    float water = at<Vec>(obj, 0x50).m[0];
    slot<bool>(controller(p), 0x228);
    bool requested = slot<bool>(controller(p), 0x220);
    bool transition = slot<bool>(controller(p), 0x258);
    Vec target = _mm_setzero_ps();
    bool hasTarget = slot<bool>(controller(p), 0x2b8, &target);
    bool submerged = slot<bool>(controller(p), 0x1d8);
    bool align = (flags >> 8) != 0;
    float verticalSpeed = 0;
    if (flags & 0xff) {
        at<Vec>(obj, 0x40) = _mm_setzero_ps();
        float y = at<float>(p, 0x1ea4) * UnkV_RecipNR(_mm_set1_ps(dt))[0];
        verticalSpeed = clampRange(y, -2, 2);
    } else if (align && hasTarget) {
        float left = clampRange(1 - phase, 0.05f, 1);
        auto delta = target.m - p->m_boundFrame.GetLocatorWs().m_pos.m;
        auto velocity = delta * UnkV_RecipNR(_mm_set1_ps(left));
        horizontal = _mm_blend_ps(velocity, _mm_setzero_ps(), 2);
        verticalSpeed = velocity[1];
        at<float>(obj, 0x74) = at<float>(obj, 0x78) = 1;
    } else if (!align && !diving && !requested) {
        if (underwater) {
            verticalSpeed = damp(at<float>(obj, 0xb4), at<float>(obj, 0x94), 0,
                                 at<float>(params, 0x1c), dt);
        } else {
            verticalSpeed = surfaceSpeed(obj, pos.m[1], water, dt);
            if (submerged && slot<bool>(controller(p), 0x1f8) &&
                __builtin_fabsf(at<float>(p, 0x1e94)) < 0.2f) {
                slot<void>(controller(p), 0x200, false);
                notifySurface(p);
            }
        }
    }
    if (restricted && underwater)
        slot<void>(controller(p), 0x200, false);

    auto initial = at<Vec>(obj, 0x30).m;
    RECON_ASSERT(UnkV_Dot3(initial, initial)[0] < 1e14f, "LengthSqr(m_initialVelocity) < Sqr(1e7f)",
                 SWIM_FILE, "GetInitialVelocity", 0x350);
    float limit = at<float>(settings, 0x6c);
    if (limit > initial[1])
        initial[1] = limit;
    bool falling = initial[1] > -3.0f && initial[1] < 0;
    float xz = easeVelocity(at<float>(obj, 0x74), dt * 0.5f);
    float y = easeVelocity(at<float>(obj, 0x78), dt * (falling ? 3.0f : 2.0f));
    if (!(xz >= 1)) {
        auto from = _mm_blend_ps(initial, _mm_setzero_ps(), 2);
        horizontal = from + _mm_set1_ps(xz) * (horizontal - from);
    }
    horizontal[1] = y >= 1 ? 0 : (1 - y) * initial[1];
    if (!align && !transition && requested) {
        if (curve && at<bool>(curve, 5))
            verticalSpeed += sub_0866810(&at<Unk_PointCurve>(curve, 0x4c), phase);
    } else if (!align && underwater && magnitude[0] > 0 && forward[0] > 0) {
        verticalSpeed += cameraSpeed(p, direction, horizontal);
    }
    float spring = at<float>(params, !submerged || requested ? 0x1c : 0x20);
    float extra = damp(at<float>(obj, 0xb0), at<float>(obj, 0x90), verticalSpeed, spring, dt);
    if (extra != 0)
        horizontal[1] += extra;
    auto* collision = &at<Unk_NdPlayerCollision>(p, 0x1e30);
    SetVelocity(collision, horizontal);
    slot<void>(controller(p), 0x218, dt);
    if (at<bool>(obj, 8))
        SwimMoveAtCurrentVelocity(collision);
    else
        sub_07f7130(collision);
}
