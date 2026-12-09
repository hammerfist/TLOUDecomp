// t1ps4/src/game/process-platform.cpp (TU 79, 0x73fa0..0x74697, 12 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// ProcessPlatform: an NdDrawableObject (vtable 0x147bdf0, 0x400 bytes, process heap
// 0x10000) parented to the process manager's "PlatformTree".  Spawn keys pick a mode and
// three parameters; state Active updates it every frame:
//   mode 0  spin around +Y: the phase (in turns) advances by speed * 60 / 360 per second and
//           the rotation is the spawner's rotation times the yaw quaternion of the phase;
//   mode 1  ping-pong along +Y: the offset advances by speed * 60 / 100 per second towards
//           the sign of the range and reverses at +-range.
//
// Names with image evidence: ProcessPlatform, ProcessPlatform::Active (type and state
// records), Init (assert function name, expressions 'GetTargetable()', 'GetDrawControl()').
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/simd-vec.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define PROCESS_PLATFORM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/process-platform.cpp"

// ---- callees outside this TU (roles INFERRED from the call sites) ----
class EntitySpawner;
Locator sub_0795d20(const EntitySpawner* p);          // entity-spawner.cpp: spawn locator
void  sub_07b0920(void* pTargetable, NdGameObject* pOwner);   // targetable constructor (0x320 bytes)
void  sub_07e27a0(NdGameObject* pObj, void* pTargetable);    // nd-game-object.cpp: set targetable
void* sub_07e27b0(NdGameObject* pObj);                        // GetTargetable()
void* sub_07e0050(NdGameObject* pObj);                        // GetDrawControl()
bool  sub_0062a30();                                          // UNRESOLVED (game setting)
bool  sub_08a0420(void* p);                                   // spawn-info +0x58 test (TU 900 area)
void  sub_091dd60(void* pBody, U32 a);                        // composite body
void  InitPlatformControl(NdGameObject* pObj, bool a, bool b, U32 jointId);   // nd-game-object.cpp
extern "C" float _FSin(float x, unsigned int quadrant);       // libc: sin (0) / cos (1)

class ProcessPlatform : public NdDrawableObject
{
public:
    ProcessPlatform();
    virtual ~ProcessPlatform();                                  // +0x000 D1 0x74570, +0x008 D0 0x74580
    virtual void vf_58();                                        // +0x058 0x74560 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x74010 Init

    void sub_0074280();
    class Active;

    float m_speed;    // +0x3e0 spawn key 0x9379fa82 (1.0)
    float m_phase;    // +0x3e4 spawn key 0x3bbe722e (1.0)
    float m_range;    // +0x3e8 spawn key 0x6463376d (1.0); sign is the direction (mode 1)
    I32   m_mode;     // +0x3ec spawn key 0x8795e5a7 (0)
    U8    pad_3f0[0x10];
};

class ProcessPlatform::Active : public NdDrawableObject::Active   // vtable 0x147c458
{
public:
    virtual ~Active();                                                 // 0x745a0 / 0x745b0
    virtual void Update();                                             // 0x745d0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x74530
};

Unk_TypeRecord  g_156c468;   // type record "ProcessPlatform"
Unk_StateRecord g_156c4f8;   // ProcessPlatform "Active", priority 6

// Typed calls of spawn-info getter slots +0x10 / +0x18.
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline float Unk_InfoGetF32(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}

// @func 0x00073fe0
ProcessPlatform::ProcessPlatform()
{
}

// @func 0x00073fa0 sym=_ZL23ProcessPlatform_FactoryPvS_
// Name: DB 'ProcessPlatform::$TypeFactory' [string-evidence: type record].
static void* ProcessPlatform_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessPlatform));
    return new (b) ProcessPlatform();
}


// @func 0x00074010
// Name: Init [string-evidence: assert function name].
I32 ProcessPlatform::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_144b[1] |= 0x20;
    const I32 result = NdDrawableObject::vf_60(pInfo);
    if (result > 0)
        return result;
    ChangeParentProcess(g_1769bb0.field_b8);

    I32 defMode = 0;
    m_mode = Unk_InfoGetI32(pInfo, 0x8795e5a7, &defMode);
    float defSpeed = 1.0f;
    m_speed = Unk_InfoGetF32(pInfo, 0x9379fa82, &defSpeed);
    float defPhase = 1.0f;
    m_phase = Unk_InfoGetF32(pInfo, 0x3bbe722e, &defPhase);
    float defRange = 1.0f;
    m_range = Unk_InfoGetF32(pInfo, 0x6463376d, &defRange);

    void* pTargetable = operator new(0x320);
    sub_07b0920(pTargetable, this);
    sub_07e27a0(this, pTargetable);
    RECON_ASSERT(sub_07e27b0(this), "GetTargetable()", PROCESS_PLATFORM_FILE, "Init", 0x58);
    RECON_ASSERT(sub_07e0050(this), "GetDrawControl()", PROCESS_PLATFORM_FILE, "Init", 0x5a);
    sub_07e0050(this);   // UNRESOLVED: result not used
    vf_3b8(sub_0062a30());

    Unk_CompositeBodyDesc desc;
    desc.m_pOwner = NULL;
    desc.field_08 = 0;
    desc.field_10 = 0;
    desc.m_count = 0;
    desc.m_pPhysFxSet = NULL;
    desc.m_pCloths = NULL;
    desc.m_pClothInst = NULL;
    desc.field_30 = 0;
    desc.field_34 = 0;
    desc.m_numCloths = 0;
    desc.m_pSrcA = NULL;
    desc.m_pSrcB = NULL;
    desc.field_50 = 1.0f;
    desc.field_54 = -1.0f;
    desc.field_58 = 0;  desc.field_59 = 1;  desc.field_5a = 0;  desc.field_5b = 1;  desc.field_5c = 0;
    desc.field_60 = _mm_setzero_ps();
    desc.field_70 = 1;
    desc.field_74 = 0;
    desc.field_78 = 0;
    desc.field_10 = 2;
    vf_380((U64)&desc);
    if (field_210)
        sub_091dd60(field_210, 3);

    if (sub_08a0420(*(void**)((U8*)pInfo + 0x58)))
        InitPlatformControl(this, false, false, 0);
    return 0;
}

// Quaternion product a * b (x, y, z, w), in the operation order of the image.
static inline __m128 Unk_QuatMul(__m128 a, __m128 b)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 na = _mm_sub_ps(zero, a);
    __m128 r = _mm_add_ps(_mm_mul_ps(a, UnkV_Splat3(b)), zero);
    r = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a, na, 0x1b), UnkV_Splat0(b)), r);
    const __m128 ay = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(na, a, 9)), 1));
    r = _mm_add_ps(_mm_mul_ps(ay, UnkV_Splat1(b)), r);
    r = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(_mm_blend_ps(na, a, 0xa), 0xb1), UnkV_Splat2(b)), r);
    return r;
}

// @func 0x00074280
// Per-frame update (from Active::Update).
void ProcessPlatform::sub_0074280()
{
    if (m_mode == 0) {
        const float speed = m_speed;
        const float turns = GetProcessDeltaTime() * speed * 60.0f * (1.0f / 360.0f) + m_phase;
        m_phase = turns - (float)(I32)turns;
        const Locator spawn = sub_0795d20((const EntitySpawner*)vf_138());
        const __m128 rot = spawn.m_rot.m;
        const float halfAngle = m_phase * 3.14159265f * 2.0f * 0.5f;
        const __m128 axis = _mm_mul_ps(_mm_set1_ps(_FSin(halfAngle, 0)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        __m128 q = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(_FSin(halfAngle, 1)), 0x24), axis, 7);
        q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
        const Unk_Vec4 rotWs(Unk_QuatMul(rot, q));
        sub_07cded0(rotWs);
    } else if (m_mode == 1) {
        const float speed = m_speed;
        const float step = GetProcessDeltaTime() * speed * 60.0f / 100.0f;
        const float range = m_range;
        const float sign = range < 0.0f ? -1.0f : (range == 0.0f ? 0.0f : 1.0f);
        m_phase = step * sign + m_phase;
        const float absRange = __builtin_fabsf(range);
        if (!(__builtin_fabsf(m_phase) < absRange)) {
            float phase = m_phase > -absRange ? m_phase : -absRange;
            m_phase = phase < absRange ? phase : absRange;
            m_range = -range;
        }
        const Locator spawn = sub_0795d20((const EntitySpawner*)vf_138());
        __m128 pos = spawn.m_pos.m;
        pos = _mm_blend_ps(pos, _mm_add_ps(UnkV_Splat1(pos), _mm_set1_ps(m_phase)), 2);
        const Unk_Vec4 posWs(pos);
        sub_07cde20(posWs);
    }
}

// @func 0x00074530
Unk_ProcessStateObj* ProcessPlatform::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00074560
void ProcessPlatform::vf_58()
{
    sub_0a802a0(this, &g_156c4f8);
}

// @func 0x00074580 sym=_ZN15ProcessPlatformD0Ev

// @func 0x00074570 sym=_ZN15ProcessPlatformD1Ev
ProcessPlatform::~ProcessPlatform()
{
}

// @func 0x000745b0 sym=_ZN15ProcessPlatform6ActiveD0Ev

// @func 0x000745a0 sym=_ZN15ProcessPlatform6ActiveD1Ev
ProcessPlatform::Active::~Active()
{
}

// @func 0x000745d0
void ProcessPlatform::Active::Update()
{
    NdDrawableObject::Active::Update();
    ((ProcessPlatform*)m_pOwner)->sub_0074280();
}

// @func 0x000745f0 sym=_GLOBAL__sub_I_process_platform.cpp
// Static initialiser: type "ProcessPlatform" (parent NdDrawableObject, 0x10000), state
// "Active" (6).
static void RegisterTypes()
{
    static const char kName[] = "ProcessPlatform";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_156c468, (void*)kName, id, ProcessPlatform_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_156c468, g_1520448);
    sub_001b9a0(&g_156c4f8, kName, "Active", ProcessPlatform::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init79 { Unk_Init79() { RegisterTypes(); } } s_init79;
