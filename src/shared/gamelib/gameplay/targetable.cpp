// targetable.cpp
//
// TU 787, 10 functions, 0x007b0890 .. 0x007b1061.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/targetable.cpp
//
// Aim/target spots of a game object (Unk_Targetable, game-object.h section TU 787):
// up to 15 spots that follow attach points, plus the owner's velocity estimated
// from its position change per frame.  Callers are the player targeting code
// (GetOnScreenTargetPoints, GetAllTargets, TU ~470).
//
// Names: AddSpot / RemoveSpot (DB names, __FUNCTION__ strings), IsSpotValid and
// kNumSpots (assert text).  Everything else is sub_ / Unk_ / INFERRED.
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"   // GetAttachPosition (attach-system.cpp, TU 1118)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/targetable.cpp";

// nd-game-object.cpp (TU 818): the targetable of a game object (+0x170).
Unk_Targetable* sub_07e27b0(Process* pObj);

// World locator of a game object: the bound frame at +0xd0 (NdLocatableObject). [V]
static inline BoundFrame* Unk_ObjFrame(Process* pObj)
{
    return (BoundFrame*)((U8*)pObj + 0xd0);
}

// @func 0x007b0890
Unk_Targetable* sub_07b0890(const Unk_ProcessHandle* pHandle)
{
    Process* p = Unk_ProcessFromHandle(pHandle->m_pRec, pHandle->m_id);
    if (!p)
        return NULL;
    return sub_07e27b0(p);
}

// @func 0x007b0920
Unk_Targetable::Unk_Targetable(Process* pOwner)
{
    field_314 = 0;
    Unk_EffHandle h;
    if (pOwner) {
        h.m_pRec = pOwner->m_pHandle;
        h.m_id = pOwner->field_8c;
    }
    m_hOwner = h;
    m_validMask = 0;
    m_numSpots = 0;
    field_310 = 0;
    m_velocity = Unk_Vec4(_mm_setzero_ps());
    m_lastPos = Unk_ObjFrame(pOwner)->GetLocatorWs().m_pos;   // UNRESOLVED: NULL owner not guarded [V]
    field_318 = 0;
}

// @func 0x007b0b00
Process* Unk_Targetable::sub_07b0b00()
{
    // Q14: Check the owner record before reading its ID.
    if (!m_hOwner.m_pRec)
        return NULL;
    return Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
}

// @func 0x007b0b90
Process* Unk_Targetable::sub_07b0b90() const
{
    // Q14: Check the owner record before reading its ID.
    if (!m_hOwner.m_pRec)
        return NULL;
    return Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
}

// @func 0x007b0c20
void Unk_TargetSpot::sub_07b0c20(const void* pAttachSystem)
{
    m_prevPos = m_pos;
    m_pos = GetAttachPosition((const Unk_AttachSystem*)pAttachSystem, m_attachIdx);
}

// @func 0x007b0c60
// Per-frame update: owner velocity, then every valid spot.
void Unk_Targetable::sub_07b0c60(const void* pAttachSystem)
{
    Unk_Vec4 pos = Unk_ObjFrame(sub_07b0b00())->GetLocatorWs().m_pos;
    __m128 cur = pos.m;
    __m128 last = m_lastPos.m;
    __m128 vel = _mm_setzero_ps();
    if (GetProcessDeltaTime() > 0.0f) {
        __m128 delta = _mm_sub_ps(cur, last);
        __m128 dt = _mm_set1_ps(GetProcessDeltaTime());
        vel = _mm_mul_ps(UnkV_RecipNR(dt), delta);
    }
    m_velocity = Unk_Vec4(vel);
    m_lastPos = Unk_ObjFrame(sub_07b0b00())->GetLocatorWs().m_pos;
    for (U32 i = 0; i < kNumSpots; ++i) {
        if (m_validMask & (1u << i))
            m_spots[i].sub_07b0c20(pAttachSystem);
    }
}

// @func 0x007b0e90
U32 Unk_Targetable::AddSpot(U32 index, const Unk_TargetSpot& spot)
{
    if (index >= kNumSpots)
        RECON_ASSERT_FAIL("index < kNumSpots", s_file, "AddSpot", "", 0x55);
    else if (IsSpotValid(index))
        RECON_ASSERT_FAIL("!IsSpotValid(index)", s_file, "AddSpot", "", 0x56);
    m_spots[index] = spot;
    m_validMask |= (U16)(1u << index);
    ++m_numSpots;
    return index;
}

// @func 0x007b0f80
// Moves the last spot into the freed slot, then clears the slot's valid bit (the
// moved spot is therefore invalid; original behaviour kept).
void Unk_Targetable::RemoveSpot(U32 index)
{
    RECON_ASSERT(IsSpotValid(index), "IsSpotValid(index)", s_file, "RemoveSpot", 0x63);
    --m_numSpots;
    m_spots[index] = m_spots[m_numSpots];
    m_validMask &= (U16)~(1u << index);
}

// @func 0x007b1050
U32 sub_07b1050(void* pUnused, U32 a)
{
    (void)pUnused;
    return (a + 1) & 0xe;
}

// @func 0x007b1060
void sub_07b1060()
{
}
