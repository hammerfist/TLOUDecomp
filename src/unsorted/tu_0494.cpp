// Reconstruction of TU 494 (0x4ccb30..0x4cccf5, initial 4 of 5 functions) by o55-weap-1.
// No source-path string; the TU follows player/player-ride-horse.cpp (TU 493).  Module:
// game/player (tu_modules.csv, neighbour interpolation, medium).
//
// * sub_04ccb30: the sub-object of a process selected by the process's type id (+0x30):
//   +0xc240 for 0xf2c86c22, +0x18a0 for 0xa5a63e9b, NULL otherwise (or for NULL).
// * sub_04ccb60: a record test (4 callers): false unless flag bit 2 of +0x5a; then true when the
//   distance between the two points (+0x00, +0x10) is under 1 m or exceeds +0x40 by more than 0.1.
// * the destructor pair of the 0x20-byte login chunk (vtable 0x14bb228) created by sub_04ccc00.
//
// * sub_04ccc00: spawner login data, with optional deferred registration on the parent.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_Dot3, UnkV_SafeSqrt

void operator delete(void* p) noexcept;

// File-local overlay of the record tested by sub_04ccb60.  [V offsets]
struct Unk_04ccb60_Rec
{
    Unk_Vec4 field_00;      // +0x00 [V]
    Unk_Vec4 field_10;      // +0x10 [V]
    uint8_t  pad_20[0x20];
    float    field_40;      // +0x40 [V]
    uint8_t  pad_44[0x16];
    uint8_t  field_5a;      // +0x5a [V] bit 2 tested
};

// File-local overlay of the 0x20-byte login chunk (vtable 0x14bb228; slots 2..4 in TU 102).
class Unk_LoginChunk_14bb228
{
public:
    virtual ~Unk_LoginChunk_14bb228();
    void* field_08;   // +0x08 [V 0x4ccca1] next (0)
    void* field_10;   // +0x10 [V] the owner
    void* field_18;   // +0x18 [V] the 0x80-byte record
};

// @func 0x004ccb30
uint8_t* sub_04ccb30(uint8_t* pProcess)
{
    if (pProcess == NULL)
        return NULL;
    switch (*(const uint32_t*)(pProcess + 0x30))
    {
    case 0xa5a63e9b:
        return pProcess + 0x18a0;
    case 0xf2c86c22:
        return pProcess + 0xc240;
    }
    return NULL;
}

// @func 0x004ccb60
bool sub_04ccb60(const Unk_04ccb60_Rec* p)
{
    if (!(p->field_5a & 4))
        return false;
    __m128 d = _mm_sub_ps(p->field_10.m, p->field_00.m);
    // Q14: swapped-pair dot form (vaddps operand order, 0x4ccb8a).
    float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
    // Both comparisons are evaluated (seta / seta / or) [V 0x4ccbe2].
    return (1.0f > len) | (len - p->field_40 > 0.1f);
}

// @func 0x004ccce0 sym=_ZN22Unk_LoginChunk_14bb228D2Ev
Unk_LoginChunk_14bb228::~Unk_LoginChunk_14bb228()
{
}

// @func 0x004cccf0 sym=_ZN22Unk_LoginChunk_14bb228D0Ev
// (deleting destructor)

// Additional reconstruction by player8.
#include "unk/player-tu0494-more.h"

void* operator new(size_t);

// Same type as TU 463 (grenade-hint-mgr.cpp), whose header exposes the
// manager and a forward declaration of the hint record.
struct Unk_GrenadeHint
{
    uint32_t m_index;
    uint8_t pad_04[0xc];
    BoundFrame m_frame;
    void* m_pOwner;
};
static_assert(sizeof(Unk_GrenadeHint)==0x80,"login record size");

// @func 0x0004ccc00
void sub_04ccc00(EntitySpawner* spawner)
{
    auto* level = spawner->m_pLevel;
    if (!level) return;
    auto loc = sub_0795d20(spawner);
    BoundFrame frame(loc,Unk_Binding());
    auto* hint = new Unk_GrenadeHint{~0u,{},frame,level};
    spawner->m_pLoginData = hint;
    if (auto* parent = spawner->m_pParent) {
        auto* chunk = new Unk_LoginChunk_14bb228;
        chunk->field_08 = nullptr;
        chunk->field_10 = spawner;
        chunk->field_18 = hint;
        AddLoginChunk(parent,reinterpret_cast<Unk_LoginChunk*>(chunk));
    } else {
        g_15df3f0.Register(hint);
    }
}
