// Shared provisional declarations for the game's effect helpers (t1ps4/src/game/effect-control.cpp,
// TU 63).  NOT an original header.  Owner: o55-weap-1 (created for weapon/shell-casing.cpp).
// Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_GAME_EFFECT_H
#define UNK_GAME_EFFECT_H

#include <stdint.h>

#include "unk/process.h"   // StringId32, U8
#include "unk/simd-vec.h"  // Unk_Vec4

// effect-control.cpp (TU 63).  [N 'GetSoundForImpact', own assert function name]
// SID of "sfx-<prefix>-<surface name>" (snprintf into 0x40 bytes); the surface name comes from the
// 0x49-entry table g_1519620 indexed by the low byte of `surface`, 'invalid-data' above 0x48.
// Asserts 'prefix' (non-NULL).  [V 0x580e0]
StringId32 GetSoundForImpact(const char* prefix, U64 surface);   // 0x580e0

// ---- blood-mask-util.cpp (TU 50; o55-weap-1) ----
// Script data read through sub_0bc4d50(id, 0x4307d69e, NULL).  Offsets [V 0x43480..0x43db1];
// roles [I].  The symbol named by vf_4e8 of a game object is a map of {key, value} pairs; the
// values (and the ids passed to sub_0043600) name sets of groups of per-mesh records.
struct Unk_BloodMaskPair             // 8 bytes
{
    U32 m_key;                       // +0x00 [V]
    U32 m_value;                     // +0x04 [V]
};
struct Unk_BloodMaskMap
{
    U32                      m_count;   // +0x00 [V]
    U32                      pad_04;
    const Unk_BloodMaskPair* m_pItems;  // +0x08 [V]
};
// Effect record (0x18 bytes) spawned by sub_0043600.
struct Unk_BloodMaskEffect
{
    U32             m_meshId;        // +0x00 [V] mesh of the draw control (sub_0acf660); 0xf19e22dc fallback
    StringId32      m_effect;        // +0x04 [V] particle effect
    const Unk_Vec4* m_pPos;          // +0x08 [V] position
    float           m_angle;         // +0x10 [V] degrees about z
    U8              m_mask;          // +0x14 [V] spawn as a blood-mask effect (SpawnSingleBloodMaskEffect)
    U8              m_gated;         // +0x15 [V] only when g_1524a70.field_10[0x32] is set
    U8              pad_16[2];
};
struct Unk_BloodMaskEffectGroup
{
    U32                        m_count;   // +0x00 [V]
    U32                        pad_04;
    const Unk_BloodMaskEffect* m_pItems;  // +0x08 [V]
};
struct Unk_BloodMaskEffectSet
{
    U32                             m_count;    // +0x00 [V]
    U32                             pad_04;
    const Unk_BloodMaskEffectGroup* m_pGroups;  // +0x08 [V]
};
struct Unk_BloodMaskEffectSym
{
    U8                            pad_00[8];
    const Unk_BloodMaskEffectSet* m_pSet;       // +0x08 [V]
};
// Decal record (0x20 bytes) gathered by sub_0043940.
struct Unk_BloodMaskDecal
{
    U32             m_meshId;        // +0x00 [V] as Unk_BloodMaskEffect::m_meshId
    U32             field_04;        // +0x04 [V]
    U64             pad_08;
    const Unk_Vec4* m_pVec;          // +0x10 [V]
    U32             field_18;        // +0x18 [V]
    U8              field_1c;        // +0x1c [V]
    U8              field_1d;        // +0x1d [V]
    U8              field_1e;        // +0x1e [V] skipped unless the caller's flag is set
    U8              pad_1f;
};
struct Unk_BloodMaskDecalGroup
{
    U32                       m_count;   // +0x00 [V]
    U32                       pad_04;
    const Unk_BloodMaskDecal* m_pItems;  // +0x08 [V]
};
struct Unk_BloodMaskDecalSet
{
    U32                            m_count;    // +0x00 [V]
    U32                            pad_04;
    const Unk_BloodMaskDecalGroup* m_pGroups;  // +0x08 [V]
};
// Output record of sub_0043940 (0x30 bytes; the array is cleared with memset first).
struct Unk_BloodMaskDecalOut
{
    U32      field_00;               // +0x00 [V] Unk_BloodMaskDecal::field_04
    U8       pad_04[0xc];
    Unk_Vec4 m_vec;                  // +0x10 [V] *Unk_BloodMaskDecal::m_pVec
    U32      field_20;               // +0x20 [V]
    U8       field_24;               // +0x24 [V]
    U8       field_25;               // +0x25 [V]
    U8       field_26;               // +0x26 [V]
    U8       pad_27[9];
};
class NdGameObject;
class BoundFrame;
U32  sub_0043480(NdGameObject* pObj, U32 key);                                          // value of key in the object's map, 0 without
void SpawnSingleBloodMaskEffect(NdGameObject* pObj, StringId32 effect, const BoundFrame* pFrame);   // [N assert function name]
void sub_0043600(NdGameObject* pObj, StringId32 setId);                                 // spawn the effects of a set
const Unk_BloodMaskEffectGroup* sub_0043820(NdGameObject* pObj, StringId32 setId);      // group matching a mesh of the object
I32  sub_0043940(NdGameObject* pObj, U32 key, U32 unused, bool all, Unk_BloodMaskDecalOut* pOut, I32 max);   // count written

#endif // UNK_GAME_EFFECT_H
