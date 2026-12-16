// god-ray-emitter.cpp
//
// TU 1191, 28 functions, 0x00a60cf0 .. 0x00a61d91.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/god-ray-emitter.cpp
//
// What it is: GodRayEmitter, an NdLocatableObject placed by an entity spawner that submits
// one god-ray quad per frame (state "Active") around its locator.  Regions tagged with the
// emitter's name (tag key 0xcbf8d2ce) switch it on and off: the region system calls
// RegionEntered / RegionExited, which send events 0x3d4eeb79 / 0xce553a5c to the named
// process; the emitter counts the regions it is in and is "Active" while the count is > 0.
// Its initial state (GoInitialState) is "Active" when a screen's camera is inside such a
// region, else "Off" or "Active" by the spawner property 0x37cacd11.
//
// Names with image evidence: GodRayEmitter, NdLocatableObject, states Active / Off (type and
// state registrations in the static initialiser 0xa61cb0); RegionEntered, RegionExited,
// GoInitialState (assert function names).  Everything else is sub_/vf_/INFERRED.
// Class declaration: src/include/unk/ndlib-fx.h.
//
// Reconstructed by o55-ndfx-1.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // StringToStringId, sub_0bedc00
#include "unk/level.h"          // EntitySpawner, entity-db getters, Unk_ParamEntry, sub_07a3830
#include "unk/region.h"         // sub_0806470, sub_07ff760, g_1647396
#include "unk/camera.h"         // g_172db10 (per-screen final cameras)
#include "unk/startup.h"        // g_177f750
#include "unk/simd-vec.h"
#include "unk/game-object.h"
#include "unk/ndlib-fx.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/god-ray-emitter.cpp";

// 'kMaxGodrayTags' [N assert text]; value 0x40 [V: max argument and assert compare].
static const I32 kMaxGodrayTags = 64;

Unk_TypeRecord  g_1757cd0;   // "GodRayEmitter"
Unk_StateRecord g_1757d60;   // GodRayEmitter "Active", priority 6
Unk_StateRecord g_1757d80;   // GodRayEmitter "Off", priority 6

// Number of screens (U32 at g_177f750 + 0x88) [V 0xa6120e]; the type of g_177f750 is
// incomplete in unk/startup.h.  INFERRED role.
static inline U32 Unk_NumScreens()
{
    return *(const U32*)((const char*)&g_177f750 + 0x88);
}

static inline float Unk_PropFloat(const EntitySpawner* sp, StringId32 key)
{
    float def = 0.0f;
    const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, key);
    return v ? sub_079ebe0(v, &def) : def;
}

// @func 0x00a60cf0 sym=_ZL11sub_0a60cf0PcmPKcz
// @func 0x00a60db0 sym=_ZL11sub_0a60db0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a60cf0, sub_0a60db0)

// @func 0x00a60ed0
// Send 0x3d4eeb79 (region entered) to every process named by a 0xcbf8d2ce tag of the region.
void RegionEntered(Unk_Region* pRegion)
{
    const Unk_ParamEntry* tags[kMaxGodrayTags];
    const I32 godRayCount = sub_0806470(pRegion, tags, kMaxGodrayTags, 0xcbf8d2ce);
    RECON_ASSERT(godRayCount < kMaxGodrayTags, "godRayCount < kMaxGodrayTags", kFile, "RegionEntered", 22);
    for (I32 i = 0; i < godRayCount; i++) {
        StringId32 def = 0;
        const StringId32 id = *sub_07a3830(tags[i], &def);
        if (id) {
            if (Process* p = sub_0a7a3d0(&g_1769bb0, id)) {
                Unk_BoxedValue p0, p1, p2, p3, r;   // four empty parameters, response
                p0.m_value = 0; p0.m_type = 0;
                p1.m_value = 0; p1.m_type = 0;
                p2.m_value = 0; p2.m_type = 0;
                p3.m_value = 0; p3.m_type = 0;
                sub_0a71ca0(&r, NULL, 0, 0x3d4eeb79, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
            }
        }
    }
}

// @func 0x00a61060
// Same with 0xce553a5c (region exited).
void RegionExited(Unk_Region* pRegion)
{
    const Unk_ParamEntry* tags[kMaxGodrayTags];
    const I32 godRayCount = sub_0806470(pRegion, tags, kMaxGodrayTags, 0xcbf8d2ce);
    RECON_ASSERT(godRayCount < kMaxGodrayTags, "godRayCount < kMaxGodrayTags", kFile, "RegionExited", 41);
    for (I32 i = 0; i < godRayCount; i++) {
        StringId32 def = 0;
        const StringId32 id = *sub_07a3830(tags[i], &def);
        if (id) {
            if (Process* p = sub_0a7a3d0(&g_1769bb0, id)) {
                Unk_BoxedValue p0, p1, p2, p3, r;   // four empty parameters, response
                p0.m_value = 0; p0.m_type = 0;
                p1.m_value = 0; p1.m_type = 0;
                p2.m_value = 0; p2.m_type = 0;
                p3.m_value = 0; p3.m_type = 0;
                sub_0a71ca0(&r, NULL, 0, 0xce553a5c, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
            }
        }
    }
}

// @func 0x00a611f0
// GoInitialState [N assert function name]: for every screen, find the 0xcbf8d2ce tags of the
// regions of kind 0x7f9f90df around the camera position; a tag naming this process counts as
// "region entered" (event 0x3d4eeb79 to itself).  Without any, go to "Off" when field_13c,
// else "Active".
void GodRayEmitter::vf_70()
{
    bool entered = false;
    for (U64 screen = 0; screen < Unk_NumScreens(); screen++) {
        const Unk_ParamEntry* tags[kMaxGodrayTags];
        Unk_Vec4 pos = g_172db10[screen].m_loc.m_pos;
        const I32 count = sub_07ff760(g_1647396, tags, kMaxGodrayTags, &pos, 0x7f9f90df, 0xcbf8d2ce, 0.0f);
        RECON_ASSERT(count < kMaxGodrayTags, "count < kMaxGodrayTags", kFile, "GoInitialState", 64);
        for (I32 i = 0; i < count; i++) {
            StringId32 def = 0;
            if (field_a8 == *sub_07a3830(tags[i], &def)) {
                // INFERRED: a handle built from `this` (null-checked in the original).
                Unk_BoxedValue p0, p1, p2, p3, r;   // four empty parameters, response
                p0.m_value = 0; p0.m_type = 0;
                p1.m_value = 0; p1.m_type = 0;
                p2.m_value = 0; p2.m_type = 0;
                p3.m_value = 0; p3.m_type = 0;
                sub_0a71ca0(&r, NULL, 0, 0x3d4eeb79, this ? m_pHandle : NULL, this ? field_8c : 0, &p0, &p1, &p2, &p3);
                entered = true;
            }
        }
    }
    if (!entered) {
        if (field_13c)
            vf_1d0();
        else
            vf_58();
    }
}

// @func 0x00a61520
// Init: attach to the spawner's level, NdLocatableObject init, user id from the spawn info,
// then read the god-ray parameters from the spawner's properties (a spawner is required).
I32 GodRayEmitter::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    // INFERRED: the spawn info is the vt_14ed1f0 kind (spawner at +0x58).
    sub_0a7f3f0(this, ((Unk_SpawnInfo_14ed1f0*)pInfo)->sub_0a6ed30());
    I32 rc = NdLocatableObject::vf_60(pInfo);
    if (rc > 0)
        return rc;
    sub_0a802f0(this, pInfo->GetNameId(field_a8));
    m_flags &= ~0x20000u;
    field_140 = 0;
    if (!m_pSpawner)
        return 0xcf10002;
    field_144 = Unk_PropFloat(m_pSpawner, 0x58ac65bd);
    field_148 = Unk_PropFloat(m_pSpawner, 0x081fe4df);
    field_14c = Unk_PropFloat(m_pSpawner, 0xc1924e9a);
    field_150 = Unk_PropFloat(m_pSpawner, 0x07db7c79);
    field_170 = Unk_PropFloat(m_pSpawner, 0x4468f46d);
    field_174 = Unk_PropFloat(m_pSpawner, 0x214d140d);
    field_178 = Unk_PropFloat(m_pSpawner, 0xf600c20a);
    field_17c = Unk_PropFloat(m_pSpawner, 0xb393b95f);
    field_13c = Unk_PropFloat(m_pSpawner, 0x37cacd11) != 0.0f;
    {
        Unk_Vec4 def = _mm_set1_ps(1.0f);
        const Unk_EntityDbValue* v = sub_079ea80(m_pSpawner->m_pProps, 0x3bc11f95);
        field_160 = v ? sub_079ec10(v, &def) : Unk_Vec4(_mm_set1_ps(1.0f));
    }
    {
        I32 def = 0;
        const Unk_EntityDbValue* v = sub_079ea80(m_pSpawner->m_pProps, 0x1f7a72c5);
        field_13d = v ? sub_079eb40(v, &def) != 0 : false;
    }
    ChangeParentProcess(g_1769bb0.field_110);   // "EffectTree"
    return 0;
}

// @func 0x00a61870
GodRayEmitter::GodRayEmitter()
{
}

// @func 0x00a618a0
// @func 0x00a618b0 sym=_ZN13GodRayEmitterD0Ev
GodRayEmitter::~GodRayEmitter()
{
}

// @func 0x00a618d0
void GodRayEmitter::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    NdLocatableObject::vf_10(delta, lo, hi);
}

// @func 0x00a618e0
// Region enter (0x3d4eeb79): the first one switches to "Active".  Region exit (0xce553a5c):
// the last one switches to "Off"; an exit without an enter is reported.
void GodRayEmitter::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x3d4eeb79:
        if (field_140 == 0)
            vf_58();
        field_140++;
        return;
    case 0xce553a5c:
        if (field_140 <= 0) {
            // The '%s' argument is the empty string in this build (a debug name compiled out [I]).
            sub_0bedc00("Error with god-ray-spawner '%s' (region enter/exit mismatch)\n", "");
        }
        if (field_140 > 0) {
            if (--field_140 == 0)
                vf_1d0();
        }
        return;
    default:
        NdLocatableObject::vf_78(pEvent);
        return;
    }
}

// @func 0x00a61980 sym=_ZL21GodRayEmitter_FactoryPvS_
// Name: DB 'GodRayEmitter::$TypeFactory' [string-evidence: type record].
static void* GodRayEmitter_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(GodRayEmitter));
    return new (b) GodRayEmitter();
}

// @func 0x00a619c0
Unk_ProcessStateObj* GodRayEmitter::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a619f0
void GodRayEmitter::vf_58()
{
    sub_0a802a0(this, &g_1757d60);
}

// @func 0x00a61a00
Unk_ProcessStateObj* GodRayEmitter::Off::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Off* s = new Off;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00a61a30
void GodRayEmitter::vf_1d0()
{
    sub_0a802a0(this, &g_1757d80);
}

// @func 0x00a61a40
// @func 0x00a61a50 sym=_ZN13GodRayEmitter6ActiveD0Ev
GodRayEmitter::Active::~Active()
{
}

// @func 0x00a61a70
// Event 0xe31ee130 switches the owner to "Off".
void GodRayEmitter::Active::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0xe31ee130) {
        ((GodRayEmitter*)m_pOwner)->vf_1d0();
        return;
    }
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x00a61a90
void GodRayEmitter::Active::Enter()
{
}

// @func 0x00a61aa0
void GodRayEmitter::Active::Exit()
{
}

// Cross product in the vector library's form: rotate((a * b.yzx) - (a.yzx * b)).
static inline __m128 Unk_Cross(__m128 a, __m128 b)
{
    const __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    return _mm_permute_ps(t, 9);
}

// v rotated by the unit quaternion q: v + 2 (q.w (q x v) + q x (q x v)), w lane cleared.
static inline __m128 Unk_RotateVector(__m128 q, __m128 v)
{
    const __m128 c = Unk_Cross(q, v);
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c), Unk_Cross(q, c));
    r = _mm_add_ps(_mm_add_ps(r, r), v);
    return _mm_blend_ps(r, _mm_setzero_ps(), 8);
}

// @func 0x00a61ab0
// Submit the quad: the locator position (w = 1) +- local X * field_144 +- local Y *
// field_148, with the colour and the other parameters, to the god-ray list g_17585f0.
void GodRayEmitter::Active::Update()
{
    GodRayEmitter* o = (GodRayEmitter*)m_pOwner;
    const Locator loc = o->m_boundFrame.GetLocatorWs();
    const __m128 pos = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const __m128 x = _mm_mul_ps(Unk_RotateVector(loc.m_rot.m, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)),
                                _mm_set1_ps(o->field_144));
    const __m128 y = _mm_mul_ps(Unk_RotateVector(loc.m_rot.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                _mm_set1_ps(o->field_148));
    const __m128 left = _mm_sub_ps(pos, x);
    const __m128 right = _mm_add_ps(pos, x);
    Unk_Vec4 corners[4];
    corners[0] = _mm_add_ps(left, y);
    corners[1] = _mm_add_ps(right, y);
    corners[2] = _mm_sub_ps(right, y);
    corners[3] = _mm_sub_ps(left, y);
    Unk_Vec4 color = o->field_160;
    sub_0a6a110(g_17585f0, 0xfafafafa, corners, &color, o->field_14c, o->field_150,
                o->field_170, o->field_174, o->field_178, o->field_17c, o->field_13d);
}

// @func 0x00a61c40
// @func 0x00a61c50 sym=_ZN13GodRayEmitter3OffD0Ev
GodRayEmitter::Off::~Off()
{
}

// @func 0x00a61c70
// Event 0x93f72b34 switches the owner to "Active".
void GodRayEmitter::Off::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x93f72b34) {
        ((GodRayEmitter*)m_pOwner)->vf_58();
        return;
    }
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x00a61c90
void GodRayEmitter::Off::Enter()
{
}

// @func 0x00a61ca0
void GodRayEmitter::Off::Update()
{
}

// @func 0x00a61cb0 sym=_GLOBAL__sub_I_god_ray_emitter.cpp
// Static initialiser: type "GodRayEmitter" (parent NdLocatableObject, 0x10000), states
// "Active" and "Off" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "GodRayEmitter";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1757cd0, (void*)kName, id, GodRayEmitter_Factory, 0x10000,
                StringToStringId("NdLocatableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1757cd0, g_1520448);
    sub_001b9a0(&g_1757d60, kName, "Active", GodRayEmitter::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_1757d80, kName, "Off", GodRayEmitter::Off::StateFactory,
                StringToStringId("Off", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init1191 { Unk_Init1191() { RegisterTypes(); } } s_init1191;
}  // namespace
