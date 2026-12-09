// shared/src/gamelib/gameplay/ai/zone.cpp (TU 870, 0x85ffe0..0x860c74, 16 functions).
// Reconstruction by o55-gai-1 (partial).  Path from the assert strings.
//
// An AI zone is either a region (m_regionHandle, region.cpp) or a cylinder given by a bound
// frame, a radius and a height; the setters assert that the zone has no region.
//
// Names with image evidence: SetRadius, SetHeight, SetTranslation (assert function names),
// m_regionHandle (assert text).  The class name is unknown (Unk_Zone).
// Not reconstructed (left for a later pass): the six constructors / reset functions
// 0x85ffe0..0x860260 (they build the bound frame with sub_0a7b8e0(frame, 0), a constructor
// whose declaration in unk/bound-frame.h is UNRESOLVED), GetBoundFrame 0x860320, and the large
// 0x860500 (989 bytes) and 0x8609a0 (724 bytes).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/region.h"

#define ZONE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/zone.cpp"

// AI zone (0x88 bytes [I]: the constructors write up to +0x87). [V offsets]
struct Unk_Zone
{
    Unk_RegionHandle m_regionHandle;   // +0x00 [N]
    BoundFrame       m_frame;          // +0x20 [V]
    float            m_radius;         // +0x80 [V] FLT_MAX in the default constructor [I name]
    float            m_height;         // +0x84 [V] 1.0 in the constructors [I name]

    float sub_0860410() const;
    void  SetRadius(float radius);
    void  SetHeight(float height);
    void  SetTranslation(const Unk_Vec4& posWs);
    float sub_0860940() const;
    void  sub_0860990();
};

// @func 0x00860410
// Height: the region's (sub_0805620) when the zone is a region, else m_height.
float Unk_Zone::sub_0860410() const
{
    Unk_Region* pRegion = m_regionHandle.sub_0808340();
    if (pRegion)
        return sub_0805620(pRegion);
    return m_height;
}

// @func 0x00860440
// Name: DB 'SetRadius' [string-evidence: assert function name].
void Unk_Zone::SetRadius(float radius)
{
    RECON_ASSERT(m_regionHandle.sub_0808340() == NULL, "m_regionHandle.GetTarget() == NULL",
                 ZONE_FILE, "SetRadius", 0x78);
    m_radius = radius;
}

// @func 0x008604a0
// Name: DB 'SetHeight' [string-evidence].
void Unk_Zone::SetHeight(float height)
{
    RECON_ASSERT(m_regionHandle.sub_0808340() == NULL, "m_regionHandle.GetTarget() == NULL",
                 ZONE_FILE, "SetHeight", 0x80);
    m_height = height;
}

// @func 0x008608e0
// Name: DB 'SetTranslation' [string-evidence].  Moves the bound frame to a world position.
void Unk_Zone::SetTranslation(const Unk_Vec4& posWs)
{
    RECON_ASSERT(m_regionHandle.sub_0808340() == NULL, "m_regionHandle.GetTarget() == NULL",
                 ZONE_FILE, "SetTranslation", 0xa5);
    m_frame.sub_0a7c000(posWs);
}

// @func 0x00860940
// Radius: the w lane of the region's sphere (sub_0807480) when the zone is a region, else
// m_radius.  The region is fetched twice, as compiled.
float Unk_Zone::sub_0860940() const
{
    if (m_regionHandle.sub_0808340()) {
        Unk_Vec4 sphere = sub_0807480(m_regionHandle.sub_0808340());
        return _mm_cvtss_f32(UnkV_Splat3(sphere.m));
    }
    return m_radius;
}

// @func 0x00860990
// Empty.  UNRESOLVED: which member this is (no direct callers).
void Unk_Zone::sub_0860990()
{
}
