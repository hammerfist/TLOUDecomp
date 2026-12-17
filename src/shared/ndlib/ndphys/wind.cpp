// wind.cpp
//
// TU 1196 (0xa6a260..0xa6b561, 29 functions).  Reconstruction by o55-gphys-5.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/wind.cpp
//
// Sphere winds: a game-side handle (Unk_SphereWind, 0x28 bytes, embedded in WindTest, TU 352) owns
// three library objects, a wind field (Unk_SphereWindField, vt 0x14ecef0: strength falls off
// linearly to zero at the radius), an AABB phantom around the sphere (Unk_WindPhantom, vt
// 0x14ecf28) and the library wind region that applies the field to what the phantom overlaps.
// Moving or resizing a wind puts it on a 16-entry moved list (g_1759200 / g_1759280); once per
// frame UpdateHavokWind re-boxes the listed phantoms and adds new ones to the world.  The handle
// can also oscillate the intensity: base + amplitude * sin(phase), phase advanced by rate * dt and
// wrapped at 2 pi.  Declarations in unk/ndphys.h.
//
// Names with image evidence (assert function strings): AddToMovedList, UpdateHavokWind, Init,
// SetPosition, SetRadius, SetIntensity, GetPosition, GetRadius, GetIntensity, UpdateOscillation,
// AddToWorldInternal, RemoveFromWorldInternal; IsAddedToWorld from the assert expression
// '!IsAddedToWorld()' whose inlined test is the body of 0xa6a710.  Member names m_wind,
// m_windRegion, m_windPhantom and the global g_numSphereWindsMoved from assert expressions.
//
// Left out (claims released): 0xa6b4d0 (returns 0) and 0xa6b560 (empty): inline virtuals of the
// library AABB phantom emitted in this object; they fill the same slots (+0x30, +0x70) of the
// library's own vtable 0x150a450, so they are Havok code, not reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/ndphys.h"

typedef uint8_t  U8;
typedef uint32_t U32;

#define WIND_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/wind.cpp"

enum { kMaxMovingSphereWinds = 16 };   // [N assert text] [V 0xa6a454]

// No infinite or NaN component in x, y, z (lane shuffle 0xa4 = x, y, z, z).
static inline bool IsFinite(const __m128& v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 p = _mm_permute_ps(v, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(p, inf), inf)) == 0;
}

// @func 0x00a6a260 sym=_ZL11sub_0a6a260PcmPKcz
// @func 0x00a6a320 sym=_ZL11sub_0a6a320PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6a260, sub_0a6a320)

// @func 0x00a6a440
void Unk_SphereWind::AddToMovedList()
{
    RECON_ASSERT(g_1759280 < kMaxMovingSphereWinds, "g_numSphereWindsMoved < kMaxMovingSphereWinds", WIND_FILE,
                 "AddToMovedList", 0x19);
    g_1759200[g_1759280++] = this;
}

// @func 0x00a6a4b0
// The assert repeats the one of AddToMovedList (a full list fires it here too).
void UpdateHavokWind()
{
    RECON_ASSERT(g_1759280 < kMaxMovingSphereWinds, "g_numSphereWindsMoved < kMaxMovingSphereWinds", WIND_FILE,
                 "UpdateHavokWind", 0x1f);
    if (g_1759280 == 0)
        return;
    for (U32 i = 0; i < g_1759280; i++) {
        Unk_SphereWind* pWind = g_1759200[i];
        if (pWind) {
            pWind->sub_0a6a640();
            if (!pWind->IsAddedToWorld())
                pWind->AddToWorldInternal();
        }
    }
    g_1759280 = 0;
}

// @func 0x00a6a640
// Phantom box from the current sphere.
void Unk_SphereWind::sub_0a6a640()
{
    Unk_HkAabb aabb;
    sub_0a6ab30(&aabb);
    m_windPhantom->sub_0f6f310(aabb);
}

// @func 0x00a6a710
bool Unk_SphereWind::IsAddedToWorld() const
{
    return m_windPhantom->m_pWorld != NULL;
}

// @func 0x00a6a720
void Unk_SphereWind::AddToWorldInternal()
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "AddToWorldInternal", 0x117);
    RECON_ASSERT(m_windPhantom, "m_windPhantom", WIND_FILE, "AddToWorldInternal", 0x118);
    RECON_ASSERT(m_windRegion, "m_windRegion", WIND_FILE, "AddToWorldInternal", 0x119);
    RECON_ASSERT(!IsAddedToWorld(), "!IsAddedToWorld()", WIND_FILE, "AddToWorldInternal", 0x11a);
    sub_0f75c90(g_16982c0.m_pWorld, m_windPhantom);
    sub_0f76bf0(g_16982c0.m_pWorld, m_windRegion);
}

// @func 0x00a6a850
Unk_SphereWind::Unk_SphereWind()
    : m_wind(NULL), m_windRegion(NULL), m_windPhantom(NULL), field_18(0.0f), field_1c(0.0f), field_20(1.0f),
      field_24(0.0f)
{
}

// @func 0x00a6a870
// Creates the field, the phantom (filter info 0) and the region (factors 0.0 and 1.0), then
// queues the wind so the next UpdateHavokWind adds it to the world.
void Unk_SphereWind::Init(const __m128& pos, float radius, float intensity)
{
    RECON_ASSERT(IsFinite(pos), "IsFinite(pos)", WIND_FILE, "Init", 0x8b);
    RECON_ASSERT(radius > 0.0f, "radius > 0.0f", WIND_FILE, "Init", 0x8c);
    field_18 = intensity;
    m_wind = new Unk_SphereWindField(pos, radius, intensity);
    Unk_HkAabb aabb;
    sub_0a6ab30(&aabb);
    m_windPhantom = new Unk_WindPhantom(aabb);
    m_windRegion = new Unk_HkWindRegion(m_windPhantom, m_wind, 0.0f, 1.0f);
    AddToMovedList();
}

// @func 0x00a6ab30
// Box of the sphere: position -/+ radius.
void Unk_SphereWind::sub_0a6ab30(Unk_HkAabb* pAabb) const
{
    float radius = GetRadius();
    Unk_Vec4 pos = GetPosition();
    __m128 r = _mm_set1_ps(radius);
    pAabb->m_min = _mm_sub_ps(pos.m, r);
    pAabb->m_max = _mm_add_ps(pos.m, r);
}

// @func 0x00a6ac00
// Starts an oscillation of the intensity from phase 0.
void Unk_SphereWind::sub_0a6ac00(float amplitude, float rate)
{
    field_1c = amplitude;
    field_20 = rate;
    field_24 = 0.0f;
    UpdateOscillation(0.0f);
}

// @func 0x00a6acd0
void Unk_SphereWind::UpdateOscillation(float dt)
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "UpdateOscillation", 0xdc);
    field_24 += dt * field_20;
    if (field_24 > 6.28318548f)
        field_24 -= 6.28318548f;
    m_wind->m_intensity = field_18 + field_1c * sinf(field_24);
}

// @func 0x00a6ad80
void Unk_SphereWind::SetPosition(const __m128& pos)
{
    RECON_ASSERT(IsFinite(pos), "IsFinite(pos)", WIND_FILE, "SetPosition", 0xa6);
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "SetPosition", 0xa8);
    m_wind->m_center = pos;
    AddToMovedList();
}

// @func 0x00a6ae80
void Unk_SphereWind::SetRadius(float radius)
{
    RECON_ASSERT(radius > 0.0f, "radius > 0.0f", WIND_FILE, "SetRadius", 0xb0);
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "SetRadius", 0xb2);
    m_wind->m_radius = radius;
    AddToMovedList();
}

// @func 0x00a6af80
void Unk_SphereWind::SetIntensity(float intensity)
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "SetIntensity", 0xbb);
    field_18 = intensity;
    UpdateOscillation(0.0f);
}

// @func 0x00a6b080
Unk_Vec4 Unk_SphereWind::GetPosition() const
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "GetPosition", 0xc4);
    return Unk_Vec4(m_wind->m_center);
}

// @func 0x00a6b0e0
float Unk_SphereWind::GetRadius() const
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "GetRadius", 0xcc);
    return m_wind->m_radius;
}

// @func 0x00a6b140
float Unk_SphereWind::GetIntensity() const
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "GetIntensity", 0xd4);
    return m_wind->m_intensity;
}

// @func 0x00a6b1a0
// Removes the wind from the world under the world lock and drops the three library objects.
// The references are dropped without NULL tests.
void Unk_SphereWind::sub_0a6b1a0()
{
    sub_08e3df0();
    RemoveFromWorldInternal();
    sub_08e40f0();
    m_wind->sub_0e26d90();
    m_windRegion->sub_0e26d90();
    m_windPhantom->sub_0e26d90();
    m_wind = NULL;
    m_windRegion = NULL;
    m_windPhantom = NULL;
}

// @func 0x00a6b1f0
// Also clears the wind's entries in the moved list.
void Unk_SphereWind::RemoveFromWorldInternal()
{
    RECON_ASSERT(m_wind, "m_wind", WIND_FILE, "RemoveFromWorldInternal", 0x122);
    RECON_ASSERT(m_windPhantom, "m_windPhantom", WIND_FILE, "RemoveFromWorldInternal", 0x123);
    RECON_ASSERT(m_windRegion, "m_windRegion", WIND_FILE, "RemoveFromWorldInternal", 0x124);
    if (IsAddedToWorld()) {
        sub_0f76370(g_16982c0.m_pWorld, m_windPhantom);
        sub_0f76c60(g_16982c0.m_pWorld, m_windRegion);
    }
    for (U32 i = 0; i < g_1759280; i++) {
        if (g_1759200[i] == this)
            g_1759200[i] = NULL;
    }
}

// @func 0x00a6b320
// sub_0a6b1a0 when the wind was created (called by the WindTest destructors).
void Unk_SphereWind::sub_0a6b320()
{
    if (m_wind) {
        sub_08e3df0();
        RemoveFromWorldInternal();
        sub_08e40f0();
        m_wind->sub_0e26d90();
        m_windRegion->sub_0e26d90();
        m_windPhantom->sub_0e26d90();
        m_wind = NULL;
        m_windRegion = NULL;
        m_windPhantom = NULL;
    }
}

// @func 0x00a6b380 sym=_ZN19Unk_SphereWindFieldD1Ev
// @func 0x00a6b390 sym=_ZN19Unk_SphereWindFieldD0Ev
Unk_SphereWindField::~Unk_SphereWindField()
{
}

// @func 0x00a6b3d0
// Wind at pos: d * intensity * max(0, radius - |d|) / |d| with d = pos - center (the length by
// reciprocal square root, zero below FLT_MIN; the division by a reciprocal estimate).
void Unk_SphereWindField::vf_20(const __m128& pos, __m128& windOut) const
{
    __m128 d = _mm_sub_ps(pos, m_center);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    __m128 falloff = _mm_max_ps(_mm_setzero_ps(), _mm_sub_ps(_mm_set1_ps(m_radius), len));
    __m128 scale = _mm_mul_ps(_mm_set1_ps(m_intensity), falloff);
    windOut = _mm_mul_ps(d, _mm_mul_ps(scale, UnkV_RecipNR(len)));
}

// @func 0x00a6b480 sym=_ZN15Unk_WindPhantomD1Ev
// @func 0x00a6b490 sym=_ZN15Unk_WindPhantomD0Ev
Unk_WindPhantom::~Unk_WindPhantom()
{
}

// Constant slot (xor eax,eax; ret) held by vtables 0x14ecfa8, 0x150a4c0, 0x150a550, 0x150b810.
// UNRESOLVED: slot role and argument list.
// @func 0x00a6b4d0
uint32_t sub_0a6b4d0(void*) { return 0; }

// @func 0x00a6b4e0
// Overlap filter: passes a body to the library only when the owner's user data (+0x18, tag in the
// low two bits) is a game rigid body with flag 2 at +0xaf (tag 1) or a listener with byte +0xb1
// set whose slot +0x28 returns NULL (tag 2).
void Unk_WindPhantom::vf_48(Unk_HkCollidable* pCollidable)
{
    // UNRESOLVED: a collidable not owned by a rigid body is passed to the library here and then
    // still goes through the user-data test below (no return in the original).
    if (pCollidable->m_type != 1)
        Unk_HkAabbPhantom::vf_48(pCollidable);
    Unk_HkRigidBody* pOwner = pCollidable->GetOwner();
    // INFERRED: user data of the library world object at +0x18 (Unk_HkRigidBody has no field there).
    U32 tag = *(const U32*)((const U8*)pOwner + 0x18) & 3;
    switch (tag) {
    case 1: {
        RigidBody* pBody = sub_0904fa0(pOwner);
        // INFERRED: flag byte +0xaf of RigidBody (not declared in unk/bound-frame.h).
        if (((const U8*)pBody)[0xaf] & 2)
            Unk_HkAabbPhantom::vf_48(pCollidable);
        break;
    }
    case 2: {
        Unk_ContactListener* pListener = sub_08da690(pOwner);
        // INFERRED: byte +0xb1 of the listener (not declared in Unk_ContactListener).
        if (((const U8*)pListener)[0xb1] != 0 && pListener->vf_28() == NULL)
            Unk_HkAabbPhantom::vf_48(pCollidable);
        break;
    }
    }
}

// Empty slot (a single 'ret') held by vtables 0x14ecf68 and 0x150a480.  No callers.
// UNRESOLVED: slot role and argument list.
// @func 0x00a6b560
void sub_0a6b560(void*) {}
