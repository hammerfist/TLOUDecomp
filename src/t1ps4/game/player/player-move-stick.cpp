// t1ps4/src/game/player/player-move-stick.cpp (TU 540, 0x535320..0x537b6b, 18 functions).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ strings.
//
// The player's move stick (placeholder Unk_14bd870, named after its vtable; at least 0x308
// bytes): the movement direction (+0x70, 'm_direction' [N assert in Init]), a bound frame, a
// sphere cast job (+0xa0) and a history of up to 8 recent pushes (+0x170, count +0x2f0).  The
// class has no virtual destructor: its vtable 0x14bd870 holds four slots (0x5356b0, 0x537b10,
// 0x536370, 0x5363a0), which the three derived vtables 0x14b7a60, 0x14b7bc0 and 0x14bc0d0 share.
// The destructor 0x535670 is called directly (10 callers).
//
// Names with evidence: Init (__FUNCTION__ of its assert 'IsFinite(m_direction)'; recorded as
// Unk_14bd870::Init because the short name is not unique).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/process.h"       // Clock
#include "unk/game-object.h"   // Character, sub_0927c10
#include "unk/ndphys.h"        // Unk_CastJob, Unk_CastProbe90, sub_0936f00, sub_092a3a0
#include "unk/joint-modifiers.h"   // sub_0a74fc0
#include "unk/startup.h"       // sub_0c84610
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/game-player.h"   // g_15f5110, sub_04b0530
#include <math.h>              // sinf, cosf, powf

#include "unk/player-stick-input.h"

#define PLAYER_MOVE_STICK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-stick.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Lanes x, y, z are finite (w ignored); same test as ik-ground-model.cpp's IsFinite3.
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// Sphere cast job (havok-collision-cast.cpp, TU 958): constructor 0x936f00, destructor 0x927c10.
struct Unk_MoveStickJob
{
    alignas(16) U8 m_data[0xd0];

    Unk_MoveStickJob() { sub_0936f00((Unk_CastJob*)m_data); }
    ~Unk_MoveStickJob() { sub_0927c10((Unk_CastJob*)m_data); }
    Unk_CastJob* Get() { return (Unk_CastJob*)m_data; }
};

// One recorded push (0x30 bytes) [V 0x535320].
struct Unk_MoveStickPush
{
    Unk_Vec4 m_pos;      // +0x00 [V]
    Unk_Vec4 m_vec;      // +0x10 [V]
    I32      m_frame;    // +0x20 [V] clock frame when recorded; 0 after construction
    float    m_length;   // +0x24 [V] length of m_vec
    U8       pad_28[8];

    Unk_MoveStickPush() : m_frame(0) {}
};

// Up to 8 recent pushes [V 0x535320, 0x535420].
struct Unk_MoveStickHistory
{
    Unk_MoveStickPush m_pushes[8];   // +0x000
    I32               m_count;       // +0x180 [V]

    Unk_MoveStickHistory() : m_count(0) {}
    void sub_0535420();
    void sub_0535320(const Unk_Vec4& pos, const Unk_Vec4& vec);
};

class Unk_14bd870
{
public:
    Unk_14bd870();
    ~Unk_14bd870();
    virtual bool  vf_00(Character*, float*, Unk_Vec4*, const Unk_Vec4*, Unk_Vec4*, Process*);   // 0x5356b0
    virtual bool  vf_08(void* a1, float* pOut, void* a3, const Unk_CastProbe90* p0,
                        const Unk_CastProbe90* p1);
    virtual float vf_10(float x);
    virtual float vf_18();

    void  Init(Character* pPlayer, const Unk_Vec4& dir, float f);
    void  sub_0535ae0(Character* pPlayer, Unk_Vec4 dir, float f, float speed);
    void  sub_0537820(Character* pPlayer, float* pSpeed, Unk_Vec4* pDir);
    float sub_0537a40();
    void sub_05378e0(const Unk_Vec4& pos, const Unk_Vec4& vec);
    void sub_05363b0(Character*, float*, Unk_Vec4*, float);
    void sub_0536b20(Character*, float*, Unk_Vec4*);
    Unk_Vec4 sub_0536eb0(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
    void ProcessResistWalk(Character*, float*, Unk_Vec4*);
    void SetCurrentStick(Character*, Unk_Vec4&, float);

    U64                  pad_08;
    BoundFrame           m_frame;        // +0x010 [V] default-constructed
    Unk_Vec4             m_direction;    // +0x070 [N 'm_direction'] (0, 0, 1, 0) initially
    float                field_80;       // +0x080 [V]
    float                field_84;       // +0x084 [V]
    U32                  field_88;       // +0x088 [V]
    U32                  field_8c;       // +0x08c [V]
    bool                 field_90;       // +0x090 [V] set by vf_08
    bool                 field_91;       // +0x091 [V]
    U8                   pad_92[2];
    float                field_94;       // +0x094 [V] 0.35: speed scale (vf_10) unless g_15f5110 +0x9c
    U8                   pad_98[8];
    Unk_MoveStickJob     m_job;          // +0x0a0 [V]
    Unk_MoveStickHistory m_history;      // +0x170 [V] (0x190 bytes with its 16-byte alignment)
    float                field_300;      // +0x300 [V] start shove factor ('Start shove Factor' debug print)
    I32                  field_304;      // +0x304 [V] clock frame
};

// Settings record 0xacb550ac (player.cpp sub_04b0530): two floats read here.
struct Unk_ShoveSettings
{
    U8    pad_00[0x10];
    float field_10;   // +0x10 [V] shove factor scale
    float field_14;   // +0x14 [V] time scale in seconds
    float minimum;    // +0x18 [V] lower bound
};

// @func 0x00535320
// Records a push (position, vector, frame and length) while fewer than 8 are recorded.  No
// caller or table reference in the image (UNRESOLVED how it is reached).
void Unk_MoveStickHistory::sub_0535320(const Unk_Vec4& pos, const Unk_Vec4& vec)
{
    if (m_count >= 0 && m_count < 8) {
        m_pushes[m_count].m_pos = pos;
        m_pushes[m_count].m_vec = vec;
        m_pushes[m_count].m_frame = sub_0a74fc0()->m_frame;
        __m128 v = vec.m;
        m_pushes[m_count].m_length = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
        m_count = m_count + 1;
    }
}

// @func 0x005355a0
// Constructor (7 callers: the derived classes' constructors).
Unk_14bd870::Unk_14bd870() : m_frame(), field_88(0), field_8c(0), m_job(), m_history()
{
    m_direction.m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    field_80 = 0.0f;
    field_84 = 0.0f;
    field_88 = 0;
    field_8c = 0;
    field_90 = false;
    field_91 = false;
    field_94 = 0.35f;
    field_300 = 0.0f;
    field_304 = 0;
}

// @func 0x00535670
// Destructor (not virtual): releases the cast job before destroying it.
Unk_14bd870::~Unk_14bd870()
{
    sub_092a3a0(m_job.Get(), NULL);
}

// @func 0x00536370
float Unk_14bd870::vf_10(float x)
{
    return (g_15f5110[0x9c] ? 1.5f : field_94) * x;
}

// @func 0x005363a0
float Unk_14bd870::vf_18()
{
    return 30.0f;
}

// @func 0x00537430
// Starts the stick: the player's slot 0x1a0, the direction and speed fields, then 0x535ae0
// with the speed scaled as in vf_10; the shove factor restarts at 1 (frame 0).
void Unk_14bd870::Init(Character* pPlayer, const Unk_Vec4& dir, float f)
{
    UNK_VCALL(void, pPlayer, 0x1a0)(pPlayer);
    field_8c = 0;
    field_80 = f;
    field_84 = f;
    field_91 = false;
    field_90 = false;
    field_88 = 0;
    m_direction = dir;
    RECON_ASSERT(IsFinite3(m_direction.m), "IsFinite(m_direction)", PLAYER_MOVE_STICK_FILE, "Init", 0x1e8);
    float scale = g_15f5110[0x9c] ? 1.5f : field_94;
    sub_0535ae0(pPlayer, dir, f, f * scale);
    field_300 = 1.0f;
    field_304 = 0;
}

// @func 0x00537820
// When the player's byte +0x1e18 is set and the speed is positive: if the stick direction
// points along the heading (sin, 0, cos) of the angle +0x1e14 (degrees), the direction and the
// speed are cleared; otherwise the byte is cleared.  The first argument is not read.
void Unk_14bd870::sub_0537820(Character* pPlayer, float* pSpeed, Unk_Vec4* pDir)
{
    if (UNK_AT(U8, pPlayer, 0x1e18) && *pSpeed > 0.0f) {
        float angle = UNK_AT(float, pPlayer, 0x1e14) * 0.017453292f;
        float s = sinf(angle);
        float c = cosf(angle);
        __m128 heading = _mm_setr_ps(s, 0.0f, c, 0.0f);
        if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(heading, pDir->m))) > 0.0f) {
            pDir->m = _mm_setzero_ps();
            *pSpeed = 0.0f;
        } else {
            UNK_AT(U8, pPlayer, 0x1e18) = 0;
        }
    }
}

// @func 0x00537a40
// Shove factor: field_300 + scale * (seconds since field_304 / time scale)^4, at most 1; printed
// when g_15f5110 +0xa9 is set.  Caller 0x5378e0.
float Unk_14bd870::sub_0537a40()
{
    const Unk_ShoveSettings* pSettings = (const Unk_ShoveSettings*)sub_04b0530();
    float t = (float)(sub_0a74fc0()->m_frame - field_304) / 300.0f / pSettings->field_14;
    float factor = powf(t, 4.0f) * pSettings->field_10 + field_300;
    factor = factor < 1.0f ? factor : 1.0f;
    if (g_15f5110[0xa9]) {
        sub_0c84610(2);
        sub_0c84640("Shove Factor: %f\n", factor);
        sub_0c84610(2);
        sub_0c84640("Start shove Factor: %f\n", field_300);
    }
    return factor;
}

// @func 0x00537b10
// Both probes hit (+0x30 >= 0) and their normals (+0x50) are at least as far apart as
// dot <= 0.86: sets field_90, clears *pOut and returns true.
bool Unk_14bd870::vf_08(void* a1, float* pOut, void* a3, const Unk_CastProbe90* p0,
                        const Unk_CastProbe90* p1)
{
    if (0.0f > p0->field_30)
        return false;
    if (0.0f > p1->field_30)
        return false;
    if (!(0.86f >= _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(p0->field_50.m, p1->field_50.m)))))
        return false;
    field_90 = true;
    *pOut = 0.0f;
    return true;
}

static_assert(offsetof(Unk_14bd870, m_job) == 0xa0, "Unk_14bd870 layout");
static_assert(offsetof(Unk_14bd870, field_300) == 0x300, "Unk_14bd870 layout");

namespace {
inline void initializeProbes(Unk_CastProbe90* probes)
{
    for (U32 i = 0; i < 9; ++i) {
        probes[i].m_start.m = probes[i].m_dir.m = _mm_setzero_ps();
        probes[i].m_radius = 0;
        probes[i].field_30 = -1;
        probes[i].field_40.m = probes[i].field_50.m = _mm_setzero_ps();
        probes[i].field_60.m = probes[i].field_70.m = _mm_setzero_ps();
        probes[i].field_80 = 0;
    }
}
}

// @func 0x00535420
void Unk_MoveStickHistory::sub_0535420()
{
    for (I32 i = m_count - 1; i >= 0; --i) {
        auto& push = m_pushes[i];
        __m128 v = push.m_vec.m;
        float elapsed = (sub_0a74fc0()->m_frame - push.m_frame) / 300.0f;
        float length = (1 - powf(elapsed, 3.0f)) * push.m_length;
        if (length < 1) {
            push = m_pushes[--m_count];
        } else {
            __m128 norm = UnkV_RecipNR(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
            push.m_vec.m = _mm_mul_ps(_mm_set1_ps(length), _mm_mul_ps(norm, push.m_vec.m));
        }
    }
}

// @func 0x005356b0
bool Unk_14bd870::vf_00(Character* p, float* speed, Unk_Vec4* direction,
                         const Unk_Vec4* normal, Unk_Vec4* pos, Process* obstacle)
{
    if (normal->m[1] > 0.5f)
        return false;
    auto isNpc = [&]() { return obstacle && Unk_TypeRecordIsA(obstacle->field_38, g_156feb0); };
    if (isNpc() && sub_04b0510(p) &&
        (UNK_VCALL(bool, obstacle, 0xa50, Character*)(obstacle, p) ||
         UNK_VCALL(bool, obstacle, 0xa58)(obstacle)))
        return false;
    __m128 zero = _mm_setzero_ps();
    __m128 n = _mm_blend_ps(normal->m, zero, 2);
    n = UnkV_NormalizeOr(n, UnkV_Dot3(n, n), _mm_setr_ps(1, 0, 0, 0));
    __m128 original = direction->m;
    p->m_boundFrame.GetLocatorWs();
    bool bindNpc = g_15f5110[0x9c] && isNpc();
    if (!bindNpc && cosf(vf_18() * 0.017453292f) > __builtin_fabsf(UnkV_Dot3(original, n)[0])) {
        __m128 tangent = _mm_sub_ps(direction->m, _mm_mul_ps(n, UnkV_Dot3(n, direction->m)));
        direction->m = UnkV_NormalizeOr(tangent, UnkV_Dot3(tangent, tangent), _mm_setr_ps(0, 0, 1, 0));
        return false;
    }
    field_90 = true;
    *speed = 0;
    pos->m = _mm_blend_ps(pos->m, p->m_boundFrame.GetLocatorWs().m_pos.m, 2);
    m_frame.sub_0a7c000(_mm_sub_ps(pos->m, _mm_mul_ps(normal->m, _mm_set1_ps(0.2f))));
    m_frame.sub_0a7c0a0(sub_0c6e230(_mm_sub_ps(zero, n), _mm_setr_ps(0, 1, 0, 0), true));
    if (bindNpc)
        m_frame.sub_0a7c150(static_cast<NdLocatableObject*>(obstacle)->sub_07cdf80());
    else
        m_frame.sub_0a7c150(p->m_boundFrame);
    return true;
}

// @func 0x00535ae0
void Unk_14bd870::sub_0535ae0(Character* p, Unk_Vec4 dir, float scale, float speed)
{
    Locator loc = p->m_boundFrame.GetLocatorWs();
    auto& collision = UNK_AT(Unk_14b8110, p, 0x1e30);
    float x = collision.vf_80();
    float z = collision.vf_88();
    Unk_Vec4 origin = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(x, 0, z, 0)));
    Unk_CastProbe90 probes[9];
    initializeProbes(probes);
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = Unk_NetIsNetGame() ? 0x10001a : g_15f5110[0x61] ? 0x10005a : 0x1000da;
    Process* ignore = sub_0485ee0(&collision, origin, 0.2f);
    auto& push = UNK_AT(void*, p, 0x11a8);
    if (push && UNK_VCALL(Process*, push, 0x80)(push))
        ignore = UNK_VCALL(Process*, push, 0x80)(push);
    filter.field_10 = ignore ? ignore->m_pHandle : nullptr;
    filter.field_18 = ignore ? ignore->field_8c : 0;

    // Three heights, each with a center cast and a shortened cast to either side.
    float radius = scale * 0.2f;
    auto center = [&](U32 i, float y) {
        probes[i].m_start.m = _mm_add_ps(origin.m, _mm_mul_ps(_mm_set1_ps(scale), _mm_setr_ps(0, y, 0, y)));
        probes[i].m_dir.m = _mm_mul_ps(_mm_set1_ps(speed), dir.m);
        probes[i].m_radius = radius;
    };
    center(0, 0.4f);
    center(3, collision.vf_70() - 0.2f);
    __m128 diff = _mm_sub_ps(probes[3].m_start.m, probes[0].m_start.m);
    probes[6].m_start.m = _mm_add_ps(probes[0].m_start.m, _mm_mul_ps(diff, _mm_set1_ps(0.25f)));
    probes[6].m_dir = probes[3].m_dir;
    probes[6].m_radius = radius;
    float width = collision.vf_78(0);
    __m128 offset = _mm_mul_ps(_mm_setr_ps(dir.m[2], 0, -dir.m[0], 0),
                               _mm_set1_ps(width - radius + 0.03f));
    for (U32 i = 0; i < 9; i += 3) {
        __m128 v = probes[i].m_dir.m;
        __m128 d2 = UnkV_Dot3(v, v);
        __m128 unit = UnkV_NormalizeOr(v, d2, _mm_setzero_ps());
        for (U32 side = 1; side <= 2; ++side) {
            __m128 shift = side == 1 ? _mm_sub_ps(_mm_setzero_ps(), offset) : offset;
            __m128 depth = _mm_sub_ps(_mm_set1_ps(width * width), UnkV_Dot3(shift, shift));
            __m128 trim = _mm_sub_ps(_mm_set1_ps(width), UnkV_SafeSqrt(depth));
            auto& dst = probes[i + side];
            dst.m_start.m = _mm_add_ps(probes[i].m_start.m, shift);
            dst.m_dir.m = _mm_mul_ps(unit, _mm_sub_ps(UnkV_SafeSqrt(d2), trim));
            dst.m_radius = probes[i].m_radius;
        }
    }
    sub_0929d40("", 0, "");
    sub_092a4f0(m_job.Get(), probes, 9, &filter, 0, 8);
}

// @func 0x005363b0
void Unk_14bd870::sub_05363b0(Character* p, float* speed, Unk_Vec4* direction, float scale)
{
    field_90 = false;
    Unk_Vec4 original = *direction;
    float phase = sub_0534fe0(p);
    float distance = vf_10(scale);
    p->m_boundFrame.GetLocatorWs();
    Unk_CastProbe90 probes[9];
    initializeProbes(probes);
    sub_092a5c0(m_job.Get(), probes, 9);
    auto hit = [&](I32 i) { return probes[i].field_30 >= 0; };
    auto object = [&](I32 i) {
        auto* rec = UNK_AT(Unk_ProcessHandleRec*, &probes[i], 0x78);
        return Unk_ProcessFromHandle(rec, probes[i].field_80);
    };
    auto test = [&](I32 i, Unk_Vec4* dir) {
        auto normal = probes[i].field_50;
        auto point = probes[i].field_40;
        return vf_00(p, speed, dir, &normal, &point, object(i));
    };
    bool stopped = true;
    if (phase == 1.0f) {
        if ((hit(2) || hit(8) || hit(5)) && (hit(1) || hit(7) || hit(4))) {
            field_90 = true;
            *speed = 0;
        } else {
            stopped = hit(0) ? test(0, direction) : hit(6) && test(6, direction);
        }
    }
    field_91 = false;
    if (hit(3)) {
        Unk_Vec4 adjusted = original;
        field_91 = test(3, &adjusted);
        if (field_91 && !stopped)
            *direction = adjusted;
        if (auto* other = object(3)) {
            if (Unk_TypeRecordIsA(other->field_38, g_156feb0))
                field_91 = false;
        }
    }
    sub_0536b20(p, speed, direction);
    sub_0535ae0(p, original, scale, distance);
}

// @func 0x00536b20
void Unk_14bd870::sub_0536b20(Character* p, float*, Unk_Vec4* direction)
{
    Unk_Vec4 origin = p->m_boundFrame.GetLocatorWs().m_pos;
    Unk_AiProcessHandle targets[16];
    RECON_ASSERT(g_161f5c0, "s_pAiPotentialTargets", "../../shared/src\\ailib/util/potential-targets.h", "Get", 0x17);
    Unk_AiVec4 sphere = _mm_blend_ps(origin.m, _mm_set1_ps(4), 8);
    U32 count = g_161f5c0->sub_06e1800(sphere, targets, 16);
    for (U32 i = 0; i < count; ++i) {
        auto* npc = sub_0095ba0(targets[i].ToProcess());
        if (!npc)
            continue;
        void* pack = UNK_VCALL(void*, npc, 0x850)(npc);
        if (!pack || UNK_AT(U32, pack, 8) != 0xac710200)
            continue;
        Unk_ProcessHandle owner = {p->m_pHandle, p->field_8c, 0};
        if (sub_06078f0(owner, npc, pack))
            continue;
        auto pos = UNK_AT(BoundFrame, pack, 0x20).GetLocatorWs().m_pos;
        *direction = sub_0536eb0(pos, _mm_set1_ps(0.75f), origin, *direction);
    }
}

// @func 0x00536eb0
Unk_Vec4 Unk_14bd870::sub_0536eb0(const Unk_Vec4& center, const Unk_Vec4& radius,
                                      const Unk_Vec4& origin, const Unk_Vec4& direction)
{
    __m128 zero = _mm_setzero_ps(), one = _mm_set1_ps(1);
    __m128 end = _mm_add_ps(origin.m, _mm_mul_ps(direction.m, _mm_set1_ps(3)));
    __m128 step = _mm_sub_ps(end, origin.m);
    __m128 delta = _mm_sub_ps(center.m, origin.m);
    __m128 t = _mm_mul_ps(UnkV_Dot3(step, delta), UnkV_RecipNR(UnkV_Dot3(step, step)));
    t = _mm_min_ps(_mm_max_ps(t, zero), one);
    __m128 error = _mm_sub_ps(center.m, _mm_add_ps(origin.m, _mm_mul_ps(step, t)));
    __m128 distance = UnkV_SafeSqrt(UnkV_Dot3(error, error));
    if (_mm_movemask_ps(_mm_cmple_ps(radius.m, distance)) == 15 ||
        _mm_movemask_ps(_mm_cmplt_ps(UnkV_Dot3(direction.m, delta), zero)) == 15)
        return direction;
    __m128 away = _mm_sub_ps(origin.m, center.m);
    __m128 hyp = UnkV_SafeSqrt(_mm_add_ps(UnkV_Dot3(away, away), _mm_mul_ps(radius.m, radius.m)));
    __m128 fallback = _mm_setr_ps(0, 0, 1, 0);
    __m128 axis = UnkV_NormalizeOr(away, UnkV_Dot3(away, away), fallback);
    __m128 sine = _mm_mul_ps(radius.m, UnkV_RecipNR(hyp));
    __m128 cosine = UnkV_SafeSqrt(_mm_sub_ps(one, _mm_mul_ps(sine, sine)));
    __m128 side = _mm_setr_ps(axis[2], 0, -axis[0], 0);
    if (UnkV_Dot3(direction.m, side)[0] < 0)
        side = _mm_sub_ps(zero, side);
    __m128 point = _mm_add_ps(center.m, _mm_mul_ps(_mm_mul_ps(radius.m, axis), sine));
    point = _mm_add_ps(point, _mm_mul_ps(_mm_mul_ps(radius.m, side), cosine));
    __m128 result = _mm_sub_ps(point, origin.m);
    return UnkV_NormalizeOr(result, UnkV_Dot3(result, result), fallback);
}

// @func 0x005371d0
void Unk_14bd870::ProcessResistWalk(Character* p, float*, Unk_Vec4* direction)
{
    ScopedTempAllocator temp("", 0, "");
    struct List { U32 count, capacity; U8* data; };
    List edges = {0, 1024, new U8[1024 * 0x30]};
    Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
    Unk_Vec4 up = _mm_setr_ps(0, 1, 0, 0);
    I32 count = sub_0924dc0(&pos, &edges.count, UNK_AT(void*, p, 0x1e08), &up, 1.0f, 0.5f);
    RECON_ASSERT(count < 1024, "numEdges < kMaxNumEdgesResistWalk", PLAYER_MOVE_STICK_FILE,
                 "ProcessResistWalk", 0x1c8);
    for (I32 i = 0; i < count; ++i) {
        auto& edge = UNK_AT(Unk_FeatureEdgeRef, edges.data, i * 0x30);
        if (!(edge.GetFlags() & 8))
            continue;
        auto normal = edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
        float dot = UnkV_Dot3(normal.m, direction->m)[0];
        if (dot > 0) {
            float t = (dot - 0.7f) / (0.9f - 0.7f);
            t = t > 0 ? (t < 1 ? t : 1) : 0;
            __m128 adjusted = _mm_sub_ps(direction->m, _mm_mul_ps(normal.m, _mm_set1_ps(dot * (1 - t))));
            direction->m = UnkV_NormalizeOr(adjusted, UnkV_Dot3(adjusted, adjusted), _mm_setr_ps(1, 0, 0, 0));
        }
    }
}

// @func 0x00537550
void Unk_14bd870::SetCurrentStick(Character* player, Unk_Vec4& direction, float speed)
{
    sub_0537820(player, &speed, &direction);
    if (field_84 * 0.8f > speed)
        field_88 = sub_0a74fc0()->m_frame;
    RECON_ASSERT(IsFinite3(direction.m), "IsFinite(direction)", PLAYER_MOVE_STICK_FILE, "SetCurrentStick", 0x1ff);
    RECON_ASSERT(IsFinite3(m_direction.m), "IsFinite(m_direction)", PLAYER_MOVE_STICK_FILE, "SetCurrentStick", 0x200);
    direction.m = UnkV_NormalizeOr(direction.m, UnkV_Dot3(direction.m, direction.m), m_direction.m);
    if (I32(sub_0a74fc0()->m_frame - field_88) <= 29) {
        field_80 = 0;
    } else {
        field_80 = speed * speed;
        m_direction = direction;
    }
    field_84 = field_80;
    RECON_ASSERT(IsFinite3(m_direction.m), "IsFinite(m_direction)", PLAYER_MOVE_STICK_FILE, "SetCurrentStick", 0x214);
    sub_05363b0(player, &field_80, &m_direction, sub_04a4c20(player));
}

// @func 0x005378e0
void Unk_14bd870::sub_05378e0(const Unk_Vec4& pos, const Unk_Vec4& vec)
{
    auto* settings = static_cast<const Unk_ShoveSettings*>(sub_04b0530());
    float factor = sub_0537a40() * (1 - settings->field_10);
    field_300 = settings->minimum > factor ? settings->minimum : factor;
    field_304 = GetContextProcess()->field_b0->m_frame;
    m_history.sub_0535320(pos, vec);
}
