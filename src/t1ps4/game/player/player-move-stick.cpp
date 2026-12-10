// t1ps4/src/game/player/player-move-stick.cpp (TU 540, 0x535320..0x537b6b, 18 functions; 9
// reconstructed).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ strings.
//
// The player's move stick (placeholder Unk_14bd870, named after its vtable; at least 0x308
// bytes): the movement direction (+0x70, 'm_direction' [N assert in Init]), a bound frame, a
// sphere cast job (+0xa0) and a history of up to 8 recent pushes (+0x170, count +0x2f0).  The
// class has no virtual destructor: its vtable 0x14bd870 holds four slots (0x5356b0, 0x537b10,
// 0x536370, 0x5363a0), which the three derived vtables 0x14b7a60, 0x14b7bc0 and 0x14bc0d0 share.
// The destructor 0x535670 is called directly (10 callers).
//
// Not reconstructed (left for a later batch): 0x535420 (history decay), 0x5356b0 (slot 0),
// 0x535ae0, 0x5363b0, 0x536b20, 0x536eb0, ProcessResistWalk 0x5371d0, SetCurrentStick 0x537550
// and 0x5378e0.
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
    void sub_0535320(const Unk_Vec4& pos, const Unk_Vec4& vec);
};

class Unk_14bd870
{
public:
    Unk_14bd870();
    ~Unk_14bd870();
    virtual bool  vf_00(void* a1, void* a2, void* a3, void* a4, void* a5);   // 0x5356b0 (not reconstructed)
    virtual bool  vf_08(void* a1, float* pOut, void* a3, const Unk_CastProbe90* p0,
                        const Unk_CastProbe90* p1);
    virtual float vf_10(float x);
    virtual float vf_18();

    void  Init(Character* pPlayer, const Unk_Vec4& dir, float f);
    void  sub_0535ae0(Character* pPlayer, Unk_Vec4 dir, float f, float speed);   // not reconstructed
    void  sub_0537820(Character* pPlayer, float* pSpeed, Unk_Vec4* pDir);
    float sub_0537a40();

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
