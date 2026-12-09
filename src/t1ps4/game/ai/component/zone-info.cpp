// t1ps4/src/game/ai/component/zone-info.cpp (TU 213, 0x1b04b0..0x1b0a18, 6 functions).
// Reconstruction by opus55-speech-1.  Path, SetFromRegion / SetFromSpawner /
// SetUpdateMethod, m_zone and the Zone accessors GetBoundFrame / IsRegion come from the
// assert strings.
//
// The NPC's zone information: a Zone (zone.cpp) plus the id it was built from, an
// update method and, for method 4, the process it follows.  The class name
// Unk_ZoneInfo and the Zone layout are INFERRED; Zone values come back by sret from
// zone.cpp and are assigned member by member (BoundFrame::operator= for the frame).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // Unk_ProcessFromHandle
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/level.h"         // EntitySpawner, entity-db property lookups

#define ZONE_INFO_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/zone-info.cpp"

// zone.cpp (TU 870).
struct Unk_Zone   // 0x90 bytes (16-byte aligned)
{
    U32        m_type;    // +0x00 [V] non-zero: a region (IsRegion) [I]
    U32        pad_04;
    U64        field_08;  // +0x08 [V]
    U64        field_10;  // +0x10 [V]
    U32        field_18;  // +0x18 [V]
    U32        pad_1c;
    BoundFrame m_frame;   // +0x20 [V]
    U64        field_80;  // +0x80 [V]

    bool IsRegion() const { return m_type != 0; }

    // Member-wise assignment (the image copies each field separately, never as one block) [I].
    Unk_Zone& operator=(const Unk_Zone& o)
    {
        m_type = o.m_type;
        field_08 = o.field_08;
        field_10 = o.field_10;
        field_18 = o.field_18;
        m_frame = o.m_frame;
        field_80 = o.field_80;
        return *this;
    }
};
Unk_Zone   sub_085ffe0();                                       // empty zone [I]
Unk_Zone   sub_0860100(U32 regionId);                            // zone of a region [I]
Unk_Zone   sub_0860030(BoundFrame frame, float radius);         // sphere zone [I]
BoundFrame sub_0860320(const Unk_Zone* pZone);                   // GetBoundFrame [N]

static inline bool Unk_IsFinite3(__m128 v)
{
    const __m128 expMask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 xyz = _mm_permute_ps(v, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, expMask), expMask)) == 0;
}

class Unk_ZoneInfo
{
public:
    void Clear();
    void SetFromRegion(U32 regionId);
    void SetFromFrame(const BoundFrame& frame, float radius);
    void SetFromSpawner(const EntitySpawner* pSpawner, float radius);
    void SetFollow(float radius, Unk_ProcessHandleRec* pRec, U32 id);
    void SetUpdateMethod(I32 method);

    Unk_Zone              m_zone;           // +0x00 [V][N]
    U32                   m_id;             // +0x90 [V] region / spawner / process id [I]
    I32                   m_updateMethod;   // +0x94 [V]
    Unk_ProcessHandleRec* m_hRec;           // +0x98 [V]
    U32                   m_hId;            // +0xa0 [V]
};

// @func 0x001b04b0
// Callers sub_00969d0, sub_009a020, sub_00b85d0.
void Unk_ZoneInfo::Clear()
{
    m_zone = sub_085ffe0();
    m_id = 0;
}

// @func 0x001b0520
// SetFromRegion (string-evidence).  Caller sub_00cff90.
void Unk_ZoneInfo::SetFromRegion(U32 regionId)
{
    m_zone = sub_0860100(regionId);
    m_id = regionId;
    m_updateMethod = 0;
    RECON_ASSERT(Unk_IsFinite3(sub_0860320(&m_zone).GetLocatorWs().m_pos.m),
                 "IsFinite(m_zone.GetBoundFrame().GetTranslation())", ZONE_INFO_FILE, "SetFromRegion", 0x14);
}

// @func 0x001b0610
// Caller sub_00d00e0.
void Unk_ZoneInfo::SetFromFrame(const BoundFrame& frame, float radius)
{
    m_zone = sub_0860030(frame, radius);
    m_updateMethod = 0;
}

// @func 0x001b06b0
// SetFromSpawner (string-evidence): id from property 0x3ae640b8 (default the spawner's
// name id), radius from property 0xa28a0aec (default the argument).
void Unk_ZoneInfo::SetFromSpawner(const EntitySpawner* pSpawner, float radius)
{
    StringId32 id = pSpawner->m_nameId;
    if (const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x3ae640b8))
        id = sub_079eba0(v, &id);
    m_id = id;
    float r;
    if (const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0xa28a0aec))
        r = sub_079ebe0(v, &radius);
    else
        r = radius;
    m_zone = sub_0860030(sub_0796fb0(pSpawner), r);
    m_updateMethod = 0;
    RECON_ASSERT(Unk_IsFinite3(sub_0860320(&m_zone).GetLocatorWs().m_pos.m),
                 "IsFinite(m_zone.GetBoundFrame().GetTranslation())", ZONE_INFO_FILE, "SetFromSpawner", 0x25);
}

// @func 0x001b0820
// Zone around a followed process (update method 4); m_id is the process's +0xa8 id.
// Caller sub_00d0240.
void Unk_ZoneInfo::SetFollow(float radius, Unk_ProcessHandleRec* pRec, U32 id)
{
    m_zone = sub_0860030(BoundFrame(), radius);
    m_id = Unk_ProcessFromHandle(pRec, id) ? *(U32*)((U8*)Unk_ProcessFromHandle(pRec, id) + 0xa8) : 0;
    m_hRec = pRec;
    m_hId = id;
    m_updateMethod = 4;
}

// @func 0x001b09b0
// SetUpdateMethod (string-evidence, assert '!m_zone.IsRegion()' line 0x34).  Caller sub_00d01b0.
void Unk_ZoneInfo::SetUpdateMethod(I32 method)
{
    if (method != 0)
        RECON_ASSERT(!m_zone.IsRegion(), "!m_zone.IsRegion()", ZONE_INFO_FILE, "SetUpdateMethod", 0x34);
    if (m_updateMethod != method) {
        m_updateMethod = method;
        m_id = 0;
    }
}
