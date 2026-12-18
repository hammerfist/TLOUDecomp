// t1ps4/src/game/ai/knowledge/entity.cpp (TU 248, 0x20a550..0x212b95, 87 functions; see the list of
// reconstructed functions below).  Reconstruction by o55-gai-10.  Path from the assert of
// GetLikelyPositionPs (0x20cc60, 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/entity.cpp').
//
// An entity known to an NPC (an element of the knowledge's entity list, unk/game-ai.h
// Unk_AiEntity).  The struct in the header declares only what its callers prove, so the members
// this file touches are reached by offset (EN_AT below).  Offsets [V]:
//   +0x5c   three frame stamps (index 0..2; index -1 means the latest of 1 and 2)
//   +0x90   likely position (copied to +0xa0 when read)
//   +0x15c  two frame stamps (0xc0000000 = never), +0x164 a frame stamp
//   +0x1b0  three frame stamps, valid only when bit 7 of byte +0x1e4 is set; +0x1e0 a float
//   +0x1f8  a flag mask (set / tested by whole masks)
//   +0x1fc  a bit-field word: bit 8 'm_likelyPositionValid' [N], bit 11 tested in the assert
//           'pEntity->IsValid()' (avoid-skill.cpp), bits 14, 15, 16 cleared / set by 0x20c310
// Frame stamps are Unk_AiFrame values (1/300 s); 0xc0000000 is "never" (negative infinity).
//
// Names with image evidence: GetLikelyPositionPs (assert function name of 0x20cc60).  The source
// keeps the placeholder names already used by the callers' declarations in unk/game-ai.h.
//
// UNRESOLVED: the class name (the assert texts give only method names), the roles of the stamp
// arrays and of the flag bits.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"         // Unk_Event, g_17697c0, Unk_ProcessFromHandle, GetProcessDeltaTime
#include "unk/startup.h"         // g_156a480
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate
#include "unk/game-object.h"     // Character, NdLocatableObject, sub_07be670, sub_07e0050, sub_0acf4e0
#include "unk/ai-controller.h"   // Unk_NavCharacter, sub_08725d0
#include "unk/ai-coordinator.h"  // Unk_ProcessFromHandleNoCheck
#include "unk/game-ai.h"         // Unk_AiEntity, Unk_AiFrame, GetEntityByGuid

#define ENTITY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/entity.cpp"

// Members of the entity by offset (see the file header).
#define EN_AT(T, pEn, off)  (*(T*)((U8*)(pEn) + (off)))
#define EN_CAT(T, pEn, off) (*(const T*)((const U8*)(pEn) + (off)))

static const I32 kFrameNever = (I32)0xc0000000;   // [V] "never" stamp

// The mask at +0x1f8 and the bit-field word at +0x1fc (only this file's view; bits named by
// their offset).  The word is a 32-bit unit (0x20c310 reads and writes it as one dword). [V]
struct Unk_AiEntityBits
{
    U32 m_mask;                      // +0x1f8 set / tested by whole masks (0x20bc60, 0x20beb0)
    U32 bits_00 : 4;                 // +0x1fc bits 0..3, tested together (0x20bf60, 0x20c010)
    U32 bits_04 : 4;                 // bits 4..7, cleared together (0x20dbc0)
    U32 m_likelyPositionValid : 1;   // bit 8  [N] assert text in GetLikelyPositionPs
    U32 bit_09 : 1;                  // bit 9
    U32 m_hasGameObject : 1;         // bit 10 [N] assert text in InformOfProcessChange
    U32 bit_0b : 1;                  // bit 11 tested by sub_020aed0 ('pEntity->IsValid()')
    U32 bit_0c : 1;                  // bit 12
    U32 bit_0d : 1;                  // bit 13
    U32 bit_0e : 1;                  // bit 14
    U32 bit_0f : 1;                  // bit 15
    U32 bit_10 : 1;                  // bit 16
    U32 bit_11 : 1;                  // bit 17
    U32 bit_12 : 1;                  // bit 18
    U32 bits_13 : 2;                 // bits 19, 20 (not touched here)
    U32 bit_15 : 1;                  // bit 21
    U32 bits_16 : 3;                 // bits 22..24 (not touched here)
    U32 bit_19 : 1;                  // bit 25
    U32 bits_1a : 6;
};
static inline Unk_AiEntityBits& EnBits(Unk_AiEntity* p)             { return EN_AT(Unk_AiEntityBits, p, 0x1f8); }
static inline const Unk_AiEntityBits& EnBits(const Unk_AiEntity* p) { return EN_CAT(Unk_AiEntityBits, p, 0x1f8); }

// The byte at +0x1e4. [V 0x20c402, 0x20ca10]
struct Unk_AiEntityByte1e4
{
    U8 bits_0 : 3;
    U8 field_3 : 4;    // bits 3..6, set to 1 by 0x20c350
    U8 m_valid : 1;    // bit 7: the stamps +0x1b0 and the float +0x1e0 are valid [I]
};
static inline Unk_AiEntityByte1e4& EnByte1e4(Unk_AiEntity* p)             { return EN_AT(Unk_AiEntityByte1e4, p, 0x1e4); }
static inline const Unk_AiEntityByte1e4& EnByte1e4(const Unk_AiEntity* p) { return EN_CAT(Unk_AiEntityByte1e4, p, 0x1e4); }

// "Never" stamp. [V]
static inline Unk_AiFrame Unk_FrameNever()
{
    Unk_AiFrame f;
    f.m_value = kFrameNever;
    return f;
}

// Latest of two stamps; ties keep the first operand. [V cmovg / cmovge order]
static inline I32 Unk_FrameMax(I32 a, I32 b)
{
    return a < b ? b : a;   // Q14: this spelling gives the original cmov operand order (0x20d564)
}

// Noise slots: eight at +0xc0 (0x10 bytes each). [V 0x20ba50, 0x20bc70, 0x20a960]
struct Unk_AiEntitySlot
{
    U32   m_used;    // +0x0 0 = free
    I32   m_id;      // +0x4 -1 after initialisation
    I32   m_frame;   // +0x8 stamp
    float m_value;   // +0xc clamped to [0, 1]
};

// Statics of the TU, set by the static initialiser 0x212b30 (all accessed rip-relative, so
// internal).  Types [I]: the initialiser stores plain words and vectors.
U32         g_1586a20;   // 0, copied to +0x20 by sub_020a960
Unk_AiFrame g_1586a24;   // 150; UNRESOLVED use (functions not reconstructed)
Unk_AiFrame g_1586a28;   // 300; UNRESOLVED use
Unk_AiFrame g_1586a2c;   // 300; UNRESOLVED use
Unk_Vec4    g_1586a30;   // 0.01 splatted; compared with a squared distance (sub_020d8b0)
Unk_Vec4    g_1586a40;   // 0.01 splatted; UNRESOLVED use
Unk_Vec4    g_1586a50;   // 0.2 splatted; compared by sub_020ccd0
struct Unk_AiEntityLock         // UNRESOLVED: a lock word (atomic store of 0) and a cleared +0x10
{
    volatile I64 m_lock;   // +0x00
    I64          pad_08;
    I64          field_10; // +0x10
};
Unk_AiEntityLock g_1586a60;

// a.yzx * b - a * b.yzx, rotated back (cross product a x b). [V 0x20cbaa]
static inline __m128 Unk_Cross(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 9), b), _mm_mul_ps(a, _mm_permute_ps(b, 9)));
    return _mm_permute_ps(t, 9);
}

// |dot(side, +0xb0)| splatted, `side` = normalised (dir x (0,1,0)) with dir = normalised
// (local position of the +0x10 process - likely position).  Inlined by 0x20ca70 / 0x20ccd0; the
// handle is read unchecked.  [V]
static inline __m128 Unk_EntitySideDot(const Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandleNoCheck(pEntity->field_10.m_pRec);
    __m128 procPos = static_cast<NdLocatableObject*>(p)->m_boundFrame.m_loc.m_pos.m;
    Unk_Vec4 likely = sub_020cc60(pEntity);
    __m128 d = _mm_sub_ps(procPos, likely.m);
    __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
    __m128 side = Unk_Cross(dir, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    side = UnkV_NormalizeOr(side, UnkV_Dot3(side, side), _mm_setzero_ps());
    return UnkV_Abs(UnkV_Dot3(side, EN_CAT(Unk_Vec4, pEntity, 0xb0).m));
}
// Q14: the same with the swapped-pair add order in both normalisations (0x20ca70).
static inline __m128 Unk_EntitySideDotP(const Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandleNoCheck(pEntity->field_10.m_pRec);
    __m128 procPos = static_cast<NdLocatableObject*>(p)->m_boundFrame.m_loc.m_pos.m;
    Unk_Vec4 likely = sub_020cc60(pEntity);
    __m128 d = _mm_sub_ps(procPos, likely.m);
    __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3P(d, d), _mm_setzero_ps());
    __m128 side = Unk_Cross(dir, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    side = UnkV_NormalizeOr(side, UnkV_Dot3P(side, side), _mm_setzero_ps());
    return UnkV_Abs(UnkV_Dot3(side, EN_CAT(Unk_Vec4, pEntity, 0xb0).m));
}

// Moves `cur` toward `target` by at most `maxStep` (negative steps count as 0). [V 0x20c1c4]
static inline float Unk_SeekLinear(float cur, float target, float maxStep)
{
    float step = maxStep > 0.0f ? maxStep : 0.0f;
    float diff = target - cur;
    if (0.0f > diff)
        step = diff > -step ? diff : -step;
    else
        step = diff < step ? diff : step;
    return cur + step;
}

// @func 0x0020a960
// Initialises an entity (constructor-like [I]; callers knowledge.cpp 0x219f20, 0x21b5b0 and
// CreateEntity).  Bits 28..31 of +0x1fc are kept; the floats +0xcc of the noise slots are not
// written.  +0x20 is copied from the .bss word g_1586a20.
void sub_020a960(Unk_AiEntity* pEntity)
{
    pEntity->field_10.m_pRec = NULL;
    pEntity->field_10.m_id = 0;
    EN_AT(U32, pEntity, 0x20) = g_1586a20;
    EN_AT(I32, pEntity, 0x24) = kFrameNever;
    EN_AT(I32, pEntity, 0x28) = kFrameNever;
    EN_AT(I32, pEntity, 0x2c) = kFrameNever;
    pEntity->field_38.m_pRec = NULL;
    pEntity->field_38.m_id = 0;
    pEntity->field_48 = 0;
    EN_AT(float, pEntity, 0x4c) = 0.0f;
    EN_AT(I32, pEntity, 0x50) = 0;
    EN_AT(I32, pEntity, 0x54) = kFrameNever;
    EN_AT(I32, pEntity, 0x58) = 0;
    EN_AT(I32, pEntity, 0x5c) = kFrameNever;
    EN_AT(I32, pEntity, 0x60) = kFrameNever;
    EN_AT(I32, pEntity, 0x64) = kFrameNever;
    EN_AT(float, pEntity, 0x68) = 1.7f;
    EN_AT(float, pEntity, 0x6c) = 0.0f;
    EN_AT(I32, pEntity, 0x70) = 0;
    EN_AT(I32, pEntity, 0x74) = kFrameNever;
    EN_AT(I32, pEntity, 0x78) = kFrameNever;
    EN_AT(I32, pEntity, 0x7c) = kFrameNever;
    EN_AT(I32, pEntity, 0x80) = kFrameNever;
    EN_AT(I32, pEntity, 0x84) = kFrameNever;
    EN_AT(I32, pEntity, 0x88) = kFrameNever;
    EN_AT(Unk_Vec4, pEntity, 0x90) = Unk_Vec4(_mm_setzero_ps());
    EN_AT(Unk_Vec4, pEntity, 0xa0) = Unk_Vec4(_mm_setzero_ps());
    EN_AT(Unk_Vec4, pEntity, 0xb0) = Unk_Vec4(_mm_setzero_ps());
    Unk_AiEntitySlot* pSlots = &EN_AT(Unk_AiEntitySlot, pEntity, 0xc0);
    for (I32 i = 0; i < 8; i++) {
        pSlots[i].m_used = 0;
        pSlots[i].m_id = -1;
        pSlots[i].m_frame = 0;
    }
    EN_AT(Unk_Vec4, pEntity, 0x140) = Unk_Vec4(_mm_setzero_ps());
    EN_AT(I32, pEntity, 0x150) = kFrameNever;
    EN_AT(I32, pEntity, 0x154) = kFrameNever;
    EN_AT(I32, pEntity, 0x158) = kFrameNever;
    EN_AT(I32, pEntity, 0x15c) = kFrameNever;
    EN_AT(I32, pEntity, 0x160) = kFrameNever;
    EN_AT(I32, pEntity, 0x164) = kFrameNever;
    EN_AT(I32, pEntity, 0x168) = kFrameNever;
    EN_AT(I32, pEntity, 0x16c) = kFrameNever;
    EN_AT(I32, pEntity, 0x170) = kFrameNever;
    EN_AT(I32, pEntity, 0x174) = 0;
    EN_AT(I32, pEntity, 0x178) = 0;
    EN_AT(float, pEntity, 0x17c) = -1.0f;
    EN_AT(float, pEntity, 0x180) = -1.0f;
    EN_AT(Unk_ProcessHandle, pEntity, 0x188).m_pRec = NULL;
    EN_AT(Unk_ProcessHandle, pEntity, 0x188).m_id = 0;
    EN_AT(Unk_ProcessHandle, pEntity, 0x198).m_pRec = NULL;
    EN_AT(Unk_ProcessHandle, pEntity, 0x198).m_id = 0;
    EN_AT(I32, pEntity, 0x1b0) = kFrameNever;
    EN_AT(I32, pEntity, 0x1b4) = kFrameNever;
    EN_AT(I32, pEntity, 0x1b8) = kFrameNever;
    EN_AT(I32, pEntity, 0x1bc) = kFrameNever;
    EN_AT(U8, pEntity, 0x1e4) = 0;
    EN_AT(float, pEntity, 0x1e0) = 3.4028234663852886e+38f;   // FLT_MAX
    EN_AT(I32, pEntity, 0x1c0) = kFrameNever;
    EnBits(pEntity).m_mask = 0;
    EN_AT(U32, pEntity, 0x1fc) &= 0xf0000000;   // every bit-field of the word below bit 28
}

// @func 0x0020ae90
Unk_AiFrame sub_020ae90()
{
    Unk_AiFrame now;
    now.m_value = g_156a480->field_58;
    return now;
}

// @func 0x0020aeb0
// Called for every entity by knowledge.cpp 0x21a520 with the relocation arguments the knowledge
// itself uses for its own pointers (delta, lo, hi); the entity relocates nothing. [V]
void sub_020aeb0(Unk_AiEntity* pEntity, ptrdiff_t delta, const void* lo, const void* hi)
{
}

// @func 0x0020aec0
// UNRESOLVED: no callers or references found; returns the empty string.
const char* sub_020aec0()
{
    return "";
}

// @func 0x0020aed0
bool sub_020aed0(const Unk_AiEntity* pEntity)
{
    return EnBits(pEntity).bit_0b;
}

// @func 0x0020b3c0
Unk_AiFrame sub_020b3c0(const Unk_AiEntity* pEntity, I32 index)
{
    const Unk_AiFrame* stamps = &EN_CAT(Unk_AiFrame, pEntity, 0x5c);
    Unk_AiFrame r;
    if (index != -1) {
        r = stamps[index];
        return r;
    }
    // Q14: Use strict comparisons so tied stamps retain the accumulated frame.
    r.m_value = kFrameNever;
    r.m_value = stamps[2].m_value > r.m_value ? stamps[2].m_value : r.m_value;
    r.m_value = stamps[1].m_value > r.m_value ? stamps[1].m_value : r.m_value;
    return r;
}

// @func 0x0020b6c0
// A position in the space of the entity's process (+0x10 handle) brought to world space (its
// parent space's rotation and translation); unchanged without the process.
Unk_Vec4 sub_020b6c0(const Unk_AiEntity* pEntity, const Unk_Vec4& pos)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    if (p == NULL)
        return pos;
    const Locator* pSpace = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetParentSpace();
    return Unk_Vec4(_mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, pos.m), pSpace->m_pos.m));
}

// @func 0x0020b7e0
// The same for a direction (rotation only).
Unk_Vec4 sub_020b7e0(const Unk_AiEntity* pEntity, const Unk_Vec4& dir)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    if (p == NULL)
        return dir;
    const Locator* pSpace = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetParentSpace();
    return Unk_Vec4(UnkQ_Rotate(pSpace->m_rot.m, dir.m));
}

// @func 0x0020b8f0
// The entity whose guid is the event's first parameter (the empty value without parameters).
Unk_AiEntity* sub_020b8f0(Character* pNpc, const Unk_Event* pEvent)
{
    const Unk_BoxedValue& param = pEvent->m_numParams > 0 ? pEvent->m_params[0] : g_17697c0;
    U32 guid = (U32)param.m_value;   // read before the knowledge pointer [V 0x20b907]
    return GetEntityByGuid(Unk_NpcKnowledge(pNpc), guid);
}

// @func 0x0020ba50
// Records a noise (caller: the noise-stimulus handler 0x210e30) in the first unused slot of the
// eight at +0xc0, or else in the one with the oldest stamp.  If every slot is used and no stamp
// is older than `now`, the index stays -1 and the record lands in the 16 bytes before the array
// (+0xb0): original behaviour, kept.  The value is clamped to [0, 1]; mask bit 0x40.
void sub_020ba50(Unk_AiEntity* pEntity, U32 used, I32 id, Unk_AiFrame now, float value)
{
    Unk_AiEntitySlot* pSlots = &EN_AT(Unk_AiEntitySlot, pEntity, 0xc0);
    I64 index;
    I32 oldestAge = 0;
    I64 oldest = -1;
    for (index = 0; index < 8; index++) {
        if (pSlots[index].m_used == 0)
            break;
        I32 age = now.m_value - pSlots[index].m_frame;
        if (age > oldestAge) {
            oldestAge = age;
            oldest = index;
        }
    }
    if (index == 8)
        index = oldest;
    pSlots[index].m_used = used;
    pSlots[index].m_id = id;
    pSlots[index].m_frame = now.m_value;
    float clamped = 0.0f <= value ? value : 0.0f;
    pSlots[index].m_value = value <= 1.0f ? clamped : 1.0f;
    EnBits(pEntity).m_mask |= 0x40;
}

// @func 0x0020bc60
void sub_020bc60(Unk_AiEntity* pEntity, U32 mask)
{
    EnBits(pEntity).m_mask |= mask;
}

// @func 0x0020bc70
// A slot (any, for id -1, else one with that id) stamped at most `window` ago with a value of at
// least `minValue`.  The used word of the slots is not tested.
bool sub_020bc70(const Unk_AiEntity* pEntity, Unk_AiFrame window, I32 id, float minValue)
{
    const Unk_AiEntitySlot* pSlots = &EN_CAT(Unk_AiEntitySlot, pEntity, 0xc0);
    I32 now = sub_020ae90().m_value;
    if (id == -1) {
        for (I32 i = 0; i < 8; i++) {
            if (now - pSlots[i].m_frame <= window.m_value && pSlots[i].m_value >= minValue)
                return true;
        }
    } else {
        for (I32 i = 0; i < 8; i++) {
            if (pSlots[i].m_id == id && now - pSlots[i].m_frame <= window.m_value &&
                pSlots[i].m_value >= minValue)
                return true;
        }
    }
    return false;
}

// @func 0x0020beb0
bool sub_020beb0(const Unk_AiEntity* pEntity, U32 mask)
{
    return (EnBits(pEntity).m_mask & mask) != 0;
}

// @func 0x0020bec0
bool sub_020bec0(const Unk_AiEntity* pEntity)
{
    return EnBits(pEntity).m_mask != 0;
}

// @func 0x0020bed0
// The entity is the current target entity of its own process (an NPC; sub_009c740).
bool sub_020bed0(const Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    return sub_009c740(static_cast<Character*>(p)) == pEntity;
}

// @func 0x0020bf60
// UNRESOLVED: no callers found.  Slot +0x750 of the character of the +0x38 handle when bits 0..3
// of +0x1fc are not all clear, else 0.
U32 sub_020bf60(const Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_38);
    Character* pChar = (Character*)sub_07be670(p);
    if (pChar == NULL || EnBits(pEntity).bits_00 == 0)
        return 0;
    return pChar->vf_750();
}

// @func 0x0020c010
// sub_07c2770 of the character of the +0x38 handle, given `pObj`'s draw-control sphere with the
// w lane (radius [I]) doubled; false without a character, a draw control, or with bits 0..3 of
// +0x1fc clear.
bool sub_020c010(const Unk_AiEntity* pEntity, Process* pObj)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_38);
    Character* pChar = (Character*)sub_07be670(p);
    void* pDrawControl = pObj ? sub_07e0050(pObj) : NULL;
    if (pDrawControl == NULL || pChar == NULL || EnBits(pEntity).bits_00 == 0)
        return false;
    __m128 s = ((const Unk_Vec4*)sub_0acf4e0(pDrawControl))->m;
    __m128 w = UnkV_Splat3(s);
    Unk_Vec4 sphere(_mm_blend_ps(s, _mm_add_ps(w, w), 8));
    return (U8)sub_07c2770(pChar, (U64)&sphere) != 0;
}

// @func 0x0020c110
bool sub_020c110(const Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    Unk_AiFrame limit;
    limit.m_value = 0x1194;   // 15 s
    return !sub_00bae10(static_cast<Character*>(p), limit);
}

// @func 0x0020c1b0
void sub_020c1b0(Unk_AiEntity* pEntity, bool b)
{
    EN_AT(float, pEntity, 0x4c) = 1.0f;
    float dt = GetProcessDeltaTime();
    EN_AT(float, pEntity, 0x4c) = Unk_SeekLinear(EN_AT(float, pEntity, 0x4c), 1.0f, dt);
    if (EN_AT(float, pEntity, 0x4c) == 1.0f) {
        if (!EnBits(pEntity).bit_0e) {
            EnBits(pEntity).bit_0f = 1;
            EN_AT(Unk_AiFrame, pEntity, 0x164) = sub_020ae90();
        }
        EnBits(pEntity).bit_0e = 1;
        EnBits(pEntity).bit_11 = 0;
        EnBits(pEntity).bit_12 = 0;
    }
    EnBits(pEntity).bit_10 = b;
}

// @func 0x0020c270
// UNRESOLVED: no callers found.  sub_020c1b0 without the reset of +0x4c and without bit 16.
void sub_020c270(Unk_AiEntity* pEntity)
{
    float dt = GetProcessDeltaTime();
    EN_AT(float, pEntity, 0x4c) = Unk_SeekLinear(EN_AT(float, pEntity, 0x4c), 1.0f, dt);
    if (EN_AT(float, pEntity, 0x4c) == 1.0f) {
        if (!EnBits(pEntity).bit_0e) {
            EnBits(pEntity).bit_0f = 1;
            EN_AT(Unk_AiFrame, pEntity, 0x164) = sub_020ae90();
        }
        EnBits(pEntity).bit_0e = 1;
        EnBits(pEntity).bit_11 = 0;
        EnBits(pEntity).bit_12 = 0;
    }
}

// @func 0x0020c310
void sub_020c310(Unk_AiEntity* pEntity)
{
    EN_AT(float, pEntity, 0x4c) = 0.0f;
    if (EnBits(pEntity).bit_0e) {
        EnBits(pEntity).bit_0f = 1;
        EN_AT(Unk_AiFrame, pEntity, 0x164) = sub_020ae90();
    }
    EnBits(pEntity).bit_0e = 0;
    EnBits(pEntity).bit_10 = 0;
}

// @func 0x0020c350
// Records the world position of the +0x38 process at +0x1d0 and the current frame at +0x1b4.
// The process is used without a NULL test (original behaviour: a gone process reads the bound
// frame at address 0xd0).
void sub_020c350(Unk_AiEntity* pEntity)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_38);
    // The bound frame address is formed as p + 0xd0 even for NULL (the original keeps the NULL
    // result); integer arithmetic keeps the compiler from deleting the handle checks as UB.
    BoundFrame* pFrame = (BoundFrame*)((uintptr_t)p + offsetof(NdLocatableObject, m_boundFrame));
    EN_AT(Unk_Vec4, pEntity, 0x1d0) = pFrame->GetLocatorWs().m_pos;
    EN_AT(Unk_AiFrame, pEntity, 0x1b4) = sub_020ae90();
    EnByte1e4(pEntity).field_3 = 1;
}

// @func 0x0020c870
// 3 for kind 5; 0 when the +0x38 process is gone; else the faction relation of the +0x10 and
// +0x38 processes' factions (NdGameObject +0x178): 1 friendly (sub_07ce520), else 2 | enemy
// (sub_07ce550).  The second and third handle reads are unchecked (as in the original).
I32 sub_020c870(const Unk_AiEntity* pEntity)
{
    if (pEntity->field_48 == 5)
        return 3;
    if (Unk_ProcessFromHandle(pEntity->field_38) == NULL)
        return 0;
    U8 factionA = static_cast<NdGameObject*>(Unk_ProcessFromHandleNoCheck(pEntity->field_10.m_pRec))->field_178;
    U8 factionB = static_cast<NdGameObject*>(Unk_ProcessFromHandleNoCheck(pEntity->field_38.m_pRec))->field_178;
    if (g_1645f10.sub_07ce520(factionA, factionB))
        return 1;
    return g_1645f10.sub_07ce550(factionA, factionB) | 2;
}

// @func 0x0020c9f0
Unk_AiFrame sub_020c9f0(const Unk_AiEntity* pEntity, Unk_AiFrame stamp)
{
    Unk_AiFrame age;
    age.m_value = sub_020ae90().m_value - stamp.m_value;
    return age;
}

// @func 0x0020ca10
Unk_AiFrame sub_020ca10(const Unk_AiEntity* pEntity, I32 index)
{
    Unk_AiFrame r;
    if (!EnByte1e4(pEntity).m_valid) {
        r.m_value = kFrameNever;
        return r;
    }
    const Unk_AiFrame* stamps = &EN_CAT(Unk_AiFrame, pEntity, 0x1b0);
    if (index != -1) {
        r = stamps[index];
        return r;
    }
    r.m_value = kFrameNever;
    r.m_value = Unk_FrameMax(stamps[2].m_value, r.m_value);
    r.m_value = Unk_FrameMax(stamps[1].m_value, r.m_value);
    return r;
}

// @func 0x0020ca70
// UNRESOLVED: no callers found.  |+0xb0 . side| (splatted), `side` being the unit horizontal
// perpendicular of the direction from the likely position to the entity process's local position.
Unk_Vec4 sub_020ca70(const Unk_AiEntity* pEntity)
{
    return Unk_Vec4(Unk_EntitySideDotP(pEntity));
}

// @func 0x0020cc60
// GetLikelyPositionPs [N assert function name].  Also stores the position at +0xa0 (a member
// the const method writes: mutable in the original [I]).
Unk_Vec4 sub_020cc60(const Unk_AiEntity* pEntity)
{
    RECON_ASSERT(EnBits(pEntity).m_likelyPositionValid, "m_likelyPositionValid", ENTITY_FILE,
                 "GetLikelyPositionPs", 0x896);
    return EN_AT(Unk_Vec4, (Unk_AiEntity*)pEntity, 0xa0) = EN_CAT(Unk_Vec4, pEntity, 0x90);
}

// @func 0x0020ccd0
// Caller sub_020ddd0.  Sets bit 17 of +0x1fc when the latest of the stamps +0x5c / +0x64 is older
// than `limit`, or when it is at least 301 frames old, +0x6c exceeds g_151a1c4 and the side
// component (as sub_020ca70) exceeds g_1586a50 in every lane.  A "never" stamp has age 0.
void sub_020ccd0(Unk_AiEntity* pEntity, Unk_AiFrame limit)
{
    I32 latest = EN_AT(I32, pEntity, 0x5c);
    if (EN_AT(I32, pEntity, 0x64) >= latest)
        latest = EN_AT(I32, pEntity, 0x64);
    I32 age = 0;
    if (latest != kFrameNever)
        age = sub_020ae90().m_value - latest;
    if (age <= limit.m_value) {
        if (age < 0x12d)
            return;
        if (!(EN_AT(float, pEntity, 0x6c) > g_151a1c4))
            return;
        if (_mm_movemask_ps(_mm_cmplt_ps(g_1586a50.m, Unk_EntitySideDot(pEntity))) != 0xf)
            return;
    }
    EnBits(pEntity).bit_11 = 1;
}

// @func 0x0020d050
void sub_020d050(Unk_AiEntity* pEntity)
{
    EN_AT(Unk_AiFrame, pEntity, 0x160) = Unk_FrameNever();
    EN_AT(Unk_AiFrame, pEntity, 0x15c) = Unk_FrameNever();
}

// @func 0x0020d070
Unk_AiFrame sub_020d070(const Unk_AiEntity* pEntity, I32 index)
{
    return (&EN_CAT(Unk_AiFrame, pEntity, 0x15c))[index];
}

// @func 0x0020d080
// 1 when the stamp +0x160 is at most `limit` old, else 0 when +0x15c is, else -1.
I32 sub_020d080(const Unk_AiEntity* pEntity, Unk_AiFrame limit)
{
    I32 now = sub_020ae90().m_value;
    if (now - EN_CAT(I32, pEntity, 0x160) <= limit.m_value)
        return 1;
    if (now - EN_CAT(I32, pEntity, 0x15c) <= limit.m_value)
        return 0;
    return -1;
}

// @func 0x0020d0c0
bool sub_020d0c0(const Unk_AiEntity* pEntity, I32 index, Unk_AiFrame limit)
{
    Unk_AiFrame stamp = sub_020b3c0(pEntity, index);
    return sub_020ae90().m_value - stamp.m_value <= limit.m_value;
}

// @func 0x0020d100
bool sub_020d100(const Unk_AiEntity* pEntity)
{
    Unk_AiFrame stamp = sub_020b3c0(pEntity, -1);
    return sub_020ae90().m_value - stamp.m_value < 0x4c;
}

// @func 0x0020d130
float sub_020d130(const Unk_AiEntity* pEntity)
{
    if (!EnByte1e4(pEntity).m_valid)
        return 3.4028234663852886e+38f;   // FLT_MAX [V 0x10b3e48]
    return EN_CAT(float, pEntity, 0x1e0);
}

// @func 0x0020d550
bool sub_020d550(const Unk_AiEntity* pEntity)
{
    return sub_020b3c0(pEntity, -1).m_value != kFrameNever;
}

// @func 0x0020d580
// UNRESOLVED: no out-of-line callers found (inlined into sub_020d840).  Sets bit 21 of +0x1fc;
// on a change also stamps +0x158 and sets mask bit 0x80.
void sub_020d580(Unk_AiEntity* pEntity, bool b)
{
    if (EnBits(pEntity).bit_15 != b) {
        EN_AT(Unk_AiFrame, pEntity, 0x158) = sub_020ae90();
        EnBits(pEntity).bit_15 = b;
        EnBits(pEntity).m_mask |= 0x80;
    }
}

// @func 0x0020d5d0
// Takes the position and handle of the process `p` (called by the three stimulus handlers):
// world position at +0x200; when the +0x38 handle no longer names a live process it becomes
// p's handle, bit 10 of +0x1fc is set and, for a NavCharacter, +0x68 receives the eye height
// (sub_08725d0, lowered by 0.7 for kind 9).
void sub_020d5d0(Unk_AiEntity* pEntity, Process* p)
{
    if (p == NULL)
        return;
    EN_AT(Unk_Vec4, pEntity, 0x200) = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetLocatorWs().m_pos;
    Unk_ProcessHandle& h = EN_AT(Unk_ProcessHandle, pEntity, 0x38);
    if (h.m_pRec != NULL && h.m_id != 0 && h.m_pRec->m_pProcess != NULL && h.m_pRec->m_pProcess->field_8c == h.m_id)
        return;
    // both words are read before either store [V 0x20d62a]
    auto pRec = p->m_pHandle;
    U32 id = p->field_8c;
    h.m_pRec = pRec;
    h.m_id = id;
    EnBits(pEntity).m_hasGameObject = 1;
    if (!Unk_TypeRecordIsA(p->field_38, g_167af58))
        return;
    if (EN_AT(I32, pEntity, 0x48) == 9)
        EN_AT(float, pEntity, 0x68) = _mm_cvtss_f32(sub_08725d0((const Unk_NavCharacter*)p).m) + -0.7f;
    else
        EN_AT(float, pEntity, 0x68) = _mm_cvtss_f32(sub_08725d0((const Unk_NavCharacter*)p).m);
}

// @func 0x0020d820
// UNRESOLVED: no callers found.  Bit 25 of +0x1fc.
void sub_020d820(Unk_AiEntity* pEntity, bool b)
{
    EnBits(pEntity).bit_19 = b;
}

// @func 0x0020d840
// UNRESOLVED: no out-of-line callers found.  Changes the kind at +0x50 (0 is ignored, and so is
// any change away from 3): mask bit 0x10, stamp +0x74; kind 3 also does sub_020d580(true).
void sub_020d840(Unk_AiEntity* pEntity, I32 kind)
{
    if (kind == 0 || EN_AT(I32, pEntity, 0x50) == 3 || EN_AT(I32, pEntity, 0x50) == kind)
        return;
    EnBits(pEntity).m_mask |= 0x10;
    EN_AT(I32, pEntity, 0x50) = kind;
    EN_AT(Unk_AiFrame, pEntity, 0x74) = sub_020ae90();
    if (kind == 3)
        sub_020d580(pEntity, true);
}

// @func 0x0020d8b0
// UNRESOLVED: no out-of-line callers found.  Sets the likely position (+0x90 and +0xa0) unless
// it is already within 0.5 per axis (sub_06e0110); mask bit 2 when it was unset or moved at
// least g_1586a30 (squared distance); stamps +0x168.
void sub_020d8b0(Unk_AiEntity* pEntity, const Unk_Vec4& pos)
{
    Unk_Vec4& likely = EN_AT(Unk_Vec4, pEntity, 0x90);
    if (EnBits(pEntity).m_likelyPositionValid) {
        Unk_Vec4 eps(_mm_set1_ps(0.5f));
        if (sub_06e0110(pos, likely, eps))
            return;
    }
    if (!EnBits(pEntity).m_likelyPositionValid ||
        _mm_movemask_ps(_mm_sub_ps(UnkV_Dot3(_mm_sub_ps(likely.m, pos.m), _mm_sub_ps(likely.m, pos.m)), g_1586a30.m)) == 0)
        EnBits(pEntity).m_mask |= 2;
    EN_AT(Unk_AiFrame, pEntity, 0x168) = sub_020ae90();
    likely = pos;
    EN_AT(Unk_Vec4, pEntity, 0xa0) = pos;
    EnBits(pEntity).m_likelyPositionValid = 1;
}

// @func 0x0020dbc0
void sub_020dbc0(Unk_AiEntity* pEntity)
{
    EnBits(pEntity).bits_04 = 0;
    EnBits(pEntity).bit_0c = 0;
    EnBits(pEntity).bit_0d = 0;
    EnBits(pEntity).m_mask = 0;
    EN_AT(I32, pEntity, 0x150) = EN_AT(I32, pEntity, 0x28);
    EN_AT(Unk_Vec4, pEntity, 0x140) = EN_AT(Unk_Vec4, pEntity, 0x90);
}

// @func 0x0020ec20
// More than 600 frames (2 s) of the context clock since the stamp +0x30.
bool sub_020ec20(const Unk_AiEntity* pEntity)
{
    return GetContextProcess()->field_b0->m_frame - EN_CAT(I32, pEntity, 0x30) > 0x258;
}

// @func 0x0020f240
// UNRESOLVED: no callers found.  Stamp +0x5c[index] = now - stamp, or "never" (only when bit 9
// of +0x1fc is set) for a "never" stamp.
void sub_020f240(Unk_AiEntity* pEntity, I32 index, Unk_AiFrame now, Unk_AiFrame stamp)
{
    if (stamp.m_value != kFrameNever)
        (&EN_AT(I32, pEntity, 0x5c))[index] = now.m_value - stamp.m_value;
    else if (EnBits(pEntity).bit_09)
        (&EN_AT(I32, pEntity, 0x5c))[index] = kFrameNever;
}

// @func 0x0020f270
// Called by knowledge.cpp 0x21cfb0 on the previous target entity when the target changes [V];
// empty.
void sub_020f270(Unk_AiEntity* pEntity)
{
}

// @func 0x0020f280
// Called by knowledge.cpp 0x21cfb0 on the new target entity: stamps +0x1f0. [V]
void sub_020f280(Unk_AiEntity* pEntity)
{
    EN_AT(Unk_AiFrame, pEntity, 0x1f0) = sub_020ae90();
}

// @func 0x0020f2a0
// Age of the stamp +0x1f0, 0 while the entity is the current target of its own process (caller:
// $script::npc-get-time-since-targetted).
Unk_AiFrame sub_020f2a0(const Unk_AiEntity* pEntity)
{
    I32 frames = 0;
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    if (sub_009c740(static_cast<Character*>(p)) != pEntity)
        frames = sub_020ae90().m_value - EN_CAT(I32, pEntity, 0x1f0);
    Unk_AiFrame age;
    age.m_value = frames;
    return age;
}

// @func 0x0020fce0
void sub_020fce0(Unk_AiEntity* pEntity)
{
    EN_AT(Unk_AiFrame, pEntity, 0x170) = sub_020ae90();
}

// @func 0x0020fd00
// UNRESOLVED: no callers found.
Unk_AiFrame sub_020fd00(const Unk_AiEntity* pEntity)
{
    return EN_CAT(Unk_AiFrame, pEntity, 0x170);
}

// @func 0x00210c00
// UNRESOLVED: no callers found.  A world direction brought into the space of the entity's
// process (+0x10): the inverse rotation of sub_020b7e0; unchanged without the process.
Unk_Vec4 sub_0210c00(const Unk_AiEntity* pEntity, const Unk_Vec4& dir)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    if (p == NULL)
        return dir;
    const Locator* pSpace = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetParentSpace();
    return Unk_Vec4(UnkQ_InvRotate(pSpace->m_rot.m, dir.m));
}

// @func 0x00210d10
// UNRESOLVED: no callers found.  The inverse of sub_020b6c0 (world position to the process's
// parent space).
Unk_Vec4 sub_0210d10(const Unk_AiEntity* pEntity, const Unk_Vec4& pos)
{
    Process* p = Unk_ProcessFromHandle(pEntity->field_10);
    if (p == NULL)
        return pos;
    const Locator* pSpace = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetParentSpace();
    return Unk_Vec4(UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(pos.m, pSpace->m_pos.m)));
}

// @func 0x00211760
// InformOfProcessChange [N assert function name]: the game object of the +0x38 handle was
// replaced (caller knowledge.cpp 0x21a810).  pGoNew is tested again after the assert.
void sub_0211760(Unk_AiEntity* pEntity, Process* pGoOld, Process* pGoNew)
{
    RECON_ASSERT(pGoOld && pGoNew, "pGoOld && pGoNew", ENTITY_FILE, "InformOfProcessChange", 0x764);
    if (Unk_ProcessFromHandle(pEntity->field_38) != pGoOld)
        return;
    RECON_ASSERT(EnBits(pEntity).m_hasGameObject, "m_hasGameObject", ENTITY_FILE, "InformOfProcessChange", 0x767);
    Unk_ProcessHandle& h = EN_AT(Unk_ProcessHandle, pEntity, 0x38);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pGoNew) {
        pRec = pGoNew->m_pHandle;
        id = pGoNew->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// @func 0x00212b30 sym=_GLOBAL__sub_I_entity.cpp
// Static initialiser (init_array slot 0x15547b0).
static struct Unk_EntityStaticInit
{
    Unk_EntityStaticInit()
    {
        g_1586a20 = 0;
        g_1586a24.m_value = 0x96;
        g_1586a28.m_value = 0x12c;
        g_1586a2c.m_value = 0x12c;
        g_1586a30 = Unk_Vec4(_mm_set1_ps(0.01f));
        g_1586a40 = Unk_Vec4(_mm_set1_ps(0.01f));
        g_1586a50 = Unk_Vec4(_mm_set1_ps(0.2f));
        __atomic_store_n(&g_1586a60.m_lock, (I64)0, __ATOMIC_SEQ_CST);
        g_1586a60.field_10 = 0;
    }
} s_entityStaticInit;
#include "unk/ai-entity-248.h"


// @func 0x0020a550
void sub_020a550(E* e){
    at<U64>(e,0)=at<U64>(e,8)=0;
    at<I32>(e,0x30)=0;
    at<I32>(e,0x1f0)=at<I32>(e,0x1f4)=0;
    at<U64>(e,0x218)=0;
    at<I32>(e,0x220)=-1;
    at<I32>(e,0x224)=0;
    at<U64>(e,0x228)=0;
    sub_020a960(e);
}


// @func 0x0020abb0
void sub_020abb0(E* e,Character* n,U32 guid){
    sub_020a960(e);
    at<U32>(e,0x20)=guid;
    assign(e->field_10,n);
    at<I32>(e,0x170)=at<I32>(e,0x158)=0;
    auto& flags=at<U32>(e,0x1fc);
    flags&=0xe0000000;
    at<I32>(e,0x24)=now();
    at<I32>(e,0x5c)=at<I32>(e,0x30)=kFrameNever;
    flags|=0xa00200;
    at<I32>(e,0x1f0)=at<I32>(e,0x1f4)=kFrameNever;
    at<I32>(e,0x210)=0;
}


// @func 0x0020aee0
// The handle form: the original loads the id only after the record test (src/AGENTS.md).
bool sub_020aee0(const E* e){
    auto obj=sub_07be670(Unk_ProcessFromHandle(at<H>(e,0x38)));
    return obj&&slot<bool>(obj,0x6c0);
}


// @func 0x0020af80
bool sub_020af80(E* e){
    auto n=owner(e);
    if(n){
        auto coord=at<Coordinator*>(n,0xec0);
        if(coord&&sub_01de670(coord,e))return false;
    }
    bool live=false;
    if((at<U8>(e,0x1fd)&4)&&e->field_48!=1&&e->field_48!=2){
        auto obj=target(e);
        if(!obj)return true;
        if(auto p=sub_07be6b0(obj)){
            if(n&&(at<U64>(n,0xcd0)&(1ULL<<57))){
                V point=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
                if(!sub_0860500(sub_00b8630(n),&point,nullptr,.5f)&&now()-at<I32>(e,0x28)>1800)return true;
            }
            if(slot<bool>(p,0x6c8))return true;
            live=true;
        }
    }
    I32 age=1500;
    switch(e->field_48){
    case 1:case 8:{
        auto current=sub_009c740(n);
        if(current&&current->field_48!=1&&latest(current)+1500>latest(e))return true;
        auto knowledge=at<void*>(n,0xf40);
        auto first=sub_021ac60(knowledge);
        auto end=sub_021ac70(knowledge);
        for(auto other=first;other!=end;other=at<E*>(other,0)){
            if(other!=e&&at<U32>(other,32)==at<U32>(e,32)&&latest(other)+1500>latest(e))return true;
        }
        break;
    }
    case 2:age=300;break;
    case 5:age=30;live=false;break;
    case 6:if(at<U8>(e,0x1fd)&64)return true;break;
    case 7:case 9:return false;
    }
    return !live&&now()-at<I32>(e,0x28)>age&&sub_009c740(owner(e))!=e&&(at<U8>(e,0x1fe)&0x80);
}


// @func 0x0020b400
void sub_020b400(const E* e,void* out){
    I32 time=recent(e);
    at<U32>(out,8)=e->field_38.m_id;
    at<Unk_ProcessHandleRec*>(out,0)=e->field_38.m_pRec;
    at<I32>(out,0x10)=e->field_48;
    at<I32>(out,0x14)=at<I32>(e,0x16c);
    at<I32>(out,0x18)=at<I32>(e,0x50);
    at<I32>(out,0x1c)=at<I32>(e,0x74);
    U32 flags=at<U32>(e,0x1fc);
    at<U8>(out,0x50)=(at<U8>(out,0x50)&~11)|((flags>>14)&1)|((flags>>21)&2)|((flags>>25)&8);
    at<I32>(out,0x44)=at<I32>(e,0x164);
    at<I32>(out,0x48)=at<I32>(e,0x168);
    at<V>(out,0x20)=world(e,at<V>(e,0x90));
    at<I32>(out,0x40)=time;
    at<V>(out,0x30)=world(e,at<V>(e,0xb0),false);
    at<I32>(out,0x4c)=at<I32>(e,0x170);
}


// @func 0x0020b920
U32 sub_020b920(const E* e){
    if(e->field_48==1){
        U32 id=at<U32>(e,0x58);
        if(id&&id!=0xc6fe7863&&at<I32>(e,0x54)>recent(e))return id;
    }else if(U32 id=sub_01062e0(e->field_48))return id;
    auto p=target(e);
    if(!p)return 0;
    auto source=slot<void*>(p,0x1e8);
    if(!source)return 0;
    auto context=slot<void*>(at<void*>(&g_1524a70,0),0x60,0);
    return slot<U32>(source,0x98,p,context);
}


// @func 0x0020cf10
V sub_020cf10(const E* e,const V* arg,bool* flag,bool mode){
    V start=sub_020cc60(e);
    V dir=at<V>(e,0xb0);
    auto n=(Unk_NavCharacter*)owner(e);
    return n?sub_0871ac0(n,&start,&dir,arg,flag,mode):start;
}


// @func 0x0020d6b0
void sub_020d6b0(E* e,I32 updatedId){
    if(e->field_48==updatedId)return;
    target(e);
    if(updatedId==1&&U32(e->field_48)-3<2)return;
    RECON_ASSERT(updatedId!=0,"updatedId != DC::kAiEntityIdUnknown",ENTITY_FILE,"UpgradeEntityId",0x3bc);
    if(e->field_48==0||e->field_48==1||U32(e->field_48)-3<2){
        at<U8>(e,0x1f8)|=8;
        e->field_48=updatedId;
        at<I32>(e,0x16c)=now();
    }
}


// @func 0x0020d9b0
V sub_020d9b0(E* e,const V& pos){
    auto n=owner(e);
    RECON_ASSERT(n,"pNpc",ENTITY_FILE,"ConstrainToNavMeshPs",0x415);
    if(!n)return pos;
    auto loc=parent(n);
    Unk_FindNavMeshParams params{};
    params.m_radius=1;
    params.m_yThreshold=4;
    params.m_bindSpawnerId=g_1133080;
    params.m_pos.m=UnkQ_Rotate(loc->m_rot.m,pos.m)+loc->m_pos.m;
    sub_089a6e0(g_1520860,&params);
    if(!params.m_pPoly)return pos;
    V result(UnkQ_InvRotate(loc->m_rot.m,params.m_nearestPos.m-loc->m_pos.m));
    result.m[1]=pos.m[1];
    return result;
}


// @func 0x0020dc00
void sub_020dc00(E* e,void* stimulus){
    slot<void>(stimulus,0x38,e);
    auto& flags=at<U32>(e,0x1fc);
    bool valid=flags&0x800;
    auto& time=at<I32>(e,0x28);
    if(time<slot<Frame>(stimulus,0x40).m_value)flags|=0x1800;
    if(slot<bool>(stimulus,0x28))flags|=0x2000;
    time=Unk_FrameMax(time,slot<Frame>(stimulus,0x40).m_value);
    flags&=~0x80000;
    if(!valid){
        auto n=owner(e);
        Unk_BoxedValue out{},args[4]{};
        args[0].m_type=3;
        args[0].m_value=at<U32>(e,32);
        sub_0a71ca0(&out,nullptr,0,0xfdc2e204,n?n->m_pHandle:nullptr,n?n->field_8c:0,args,args+1,args+2,args+3);
    }
}


// @func 0x0020e260
void sub_020e260(E* e){
    if(!(at<U8>(e,0x1fd)&0x20))return;
    auto n=Unk_ProcessFromHandleNoCheck(e->field_10.m_pRec);
    auto params=LookupPointerOrDefault(at<U32>(n,0x1058),nullptr);
    RECON_ASSERTF(params,"pSurpriseParams",ENTITY_FILE,"UpdateSurprise",0x5b2,"NPC %s has no surprise params!",((Process*)n)->vf_30());
    I32 i=sub_020f360(e,params,&at<V>(e,0x90),&at<V>(e,0x140),at<Frame>(e,0x168),g_15761d0[16]);
    if(i!=-1)at<I32>(e,0x15c+4*i)=now();
}


// @func 0x0020fb20
I32 sub_020fb20(E* e,const V* point){
    auto n=owner(e);
    auto loc=parent(n);
    V ps(UnkQ_InvRotate(loc->m_rot.m,point->m-loc->m_pos.m));
    auto params=LookupPointerOrDefault(at<U32>(n,0x1058),nullptr);
    RECON_ASSERTF(params,"pSurpriseParams",ENTITY_FILE,"PredictSurpriseWs",0x5a0,"NPC %s has no surprise params!",((Process*)n)->vf_30());
    return sub_020f360(e,params,&ps,&at<V>(e,0x90),at<Frame>(e,0x168),false);
}


// @func 0x002118a0
V sub_02118a0(const E* e,const V& pos){
    float h=at<float>(e,0x68);
    return V(pos.m+_mm_setr_ps(0,h,0,h));
}


// @func 0x002118c0
V sub_02118c0(const E*,const V& pos){return V(pos.m+_mm_setr_ps(0,.5f,0,.5f));}


// @func 0x002118e0
V sub_02118e0(const E*,const V& pos){return V(pos.m+_mm_setr_ps(0,1.25f,0,1.25f));}


// @func 0x00211900
void sub_0211900(){}


// @func 0x00211910
void sub_0211910(){}


// @func 0x00211920
I32 sub_0211920(const void* a,const void* b){
    if(at<U32>(a,0)&&at<U32>(b,0))return I32(at<U32>(b,8)-at<U32>(a,8));
    return at<U32>(a,0)?-1:1;
}


// @func 0x00211940
bool sub_0211940(const E* e){
    auto obj=sub_07be670(Unk_ProcessFromHandle(at<H>(e,0x38)));
    return obj&&slot<bool>(obj,0x848);
}


// @func 0x00211f80
V sub_0211f80(const E* e){return joint(e,0x3664cf97);}


// @func 0x002121c0
V sub_02121c0(const E* e){return local(e,sub_0211f80(e));}


// @func 0x002122e0
V sub_02122e0(const E* e){return joint(e,0x4fd13579);}


// @func 0x00212520
V sub_0212520(const E* e){return local(e,sub_02122e0(e));}


// @func 0x0020c420
void sub_020c420(E* e){
    auto n=(Character*)Unk_ProcessFromHandleNoCheck(e->field_10.m_pRec);
    Character* player=nullptr;
    if(!(at<U8>(n,0x494)&2))player=(Character*)sub_049c950(target(e));
    else if(sub_020c870(e)==3){
        player=GetPlayer(0);
        n=sub_0095ba0(target(e));
    }else n=nullptr;
    auto& flags=at<U8>(e,0x1e4);
    flags&=0x7f;
    if(!player||!n)return;
    auto targetable=sub_07e27b0(n);
    auto info=sub_04b4140(g_1512a18+0x43a0*at<U32>(player,0x27d4),targetable,false);
    I32 state=0;
    if(info&&(info[0x8c]&2)){
        V point=pos(n);
        V screen=sub_0749040(at<I32>(player,0x27d4),(const Unk_Vec4f*)&point);
        bool selected=at<I32>(info,0x38)==1&&(info[0x8c]&1);
        bool distant=selected&&screen.m[0]>25;
        I32 next=0;
        if(info[0x8b]){
            if(selected)next=distant?1:2;
        }else if((info[0x8c]&8)&&at<float>(info,16)<4&&selected&&!distant){
            I32 last=kFrameNever;
            if(flags&128)last=Unk_FrameMax(last,Unk_FrameMax(at<I32>(e,0x1b4),at<I32>(e,0x1b8)));
            if(now()-last<300)next=1;
        }
        if(next){
            at<V>(e,0x1d0)=pos(n);
            auto& first=at<I32>(e,0x1bc);
            if(flags&0x78)state=next;
            else{
                if(first==kFrameNever)first=now();
                if(now()>=first){
                    first=kFrameNever;
                    state=next;
                }
            }
        }
    }
    auto query=(Unk_05afd30*)sub_00a0930(n);
    if(query&&sub_05afd30(query)){
        auto sample=sub_05b12c0(query,n);
        if(sample.valid&255){
            auto& distance=at<float>(e,0x1e0);
            auto& changed=at<I32>(e,0x1c0);
            I32 trend=sample.distance<distance-1?1:sample.distance>distance+1?2:0;
            if(trend||now()-changed>300){
                flags=(flags&~7)|trend;
                distance=sample.distance;
                changed=now();
            }
        }
    }
    at<I32>(e,0x1b0+4*state)=now();
    flags=(flags&7)|(state<<3)|128;
}


// @func 0x0020d150
bool sub_020d150(const E* e){
    auto player=(Character*)sub_049c950(target(e));
    if(!player)return false;
    if(sub_04ae4f0(player)||sub_0a7f240(player)==0x683456b5||sub_04ae530(player,owner(e)))return true;
    if(player->field_b0->m_frame-at<I32>(player,0x5b4)<1500)return true;
    Vec velocity=at<Vec>(player,0x230);
    if(!(length(velocity)>2))return false;
    auto loc=at<BoundFrame>(player,0xd0).GetLocatorWs();
    Vec dir=norm(velocity,UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,1,0)));
    V point=pos(owner(e));
    Vec delta=norm(point.m-pos(player).m,dir);
    return dir[0]*delta[0]+dir[2]*delta[2]>.70710678f;
}


// @func 0x0020e3b0
void sub_020e3b0(E* e){
    auto n=owner(e);
    I32 time=now();
    auto& id=at<U32>(e,32);
    if(at<U32>(e,0x1f8))signal(n,sub_020c870(e)==1?0xefb500af:0x738ced7b,id);
    auto& flags=at<U32>(e,0x1fc);
    if((flags&0xf0)==0x20&&(flags&15)!=2){
        signal(n,0x2cb16d68,id);
        if(!(flags&0x40000)){
            at<I32>(e,0x154)=time;
            signal(n,0x19ccd42a,id);
            flags|=0x40000;
        }
    }
    if(sub_009c740(owner(e))==e&&(flags&0x8000)){
        Unk_BoxedValue a{},b{},c{},d{};
        a.m_type=b.m_type=3;
        a.m_value=at<U32>(n,0xa8);
        b.m_value=id;
        sub_0777390(&g_1642b90,(flags&0x4000)?0x4c5a44be:0x09a48018,&a,&b,&c,&d);
    }
    flags&=~0x8000;
}


// @func 0x0020e8e0
void sub_020e8e0(E* e){
    auto n=owner(e);
    U32 flags=at<U32>(e,0x1fc);
    if(!(flags&256)||(flags&15))return;
    I32 age=now()-recent(e);
    I32 elapsed=now()-at<I32>(e,0x78);
    auto obj=target(e);
    float duration=at<float>(g_15761d0,0x14);
    if(obj&&hasType(n,&g_15790d0)&&hasType(obj,g_156feb0)
       &&g_1645f10.sub_07ce550(at<U8>(n,0x178),at<U8>(obj,0x178))){
        elapsed=Unk_FrameMax(elapsed,now()-at<I32>(e,0x54));
        duration=5;
    }
    if(g_15198f8.sub_00727f0()>=5)duration*=at<float>(g_15198f8.sub_0072830(),0x80);
    if(age>=I32(duration*3*300)||!obj||elapsed>=I32(duration*300))return;
    V point=pos(obj);
    auto loc=parent(n);
    at<V>(e,0x90).m=UnkQ_InvRotate(loc->m_rot.m,point.m-loc->m_pos.m);
    at<V>(e,0xa0)=at<V>(e,0x90);
    at<I32>(e,0x28)=GetContextProcess()->field_b0->m_frame;
}


// @func 0x0020ddd0
void sub_020ddd0(E* e){
    auto n=owner(e);
    auto& flags=at<U32>(e,0x1fc);
    if(sub_020c870(e)==1&&!sub_020aee0(e))
        flags=(flags&~0xf0u)|(now()-at<I32>(e,0x78)<300?0x20:0);
    if((flags&15)!=((flags>>4)&15))at<U8>(e,0x1f8)|=1;
    sub_020e260(e);
    if(flags&0x1000)sub_021d1f0(at<void*>(n,0xf40),e);
    float dt=GetProcessDeltaTime();
    float x=dt*10;
    auto& speed=at<float>(e,0x174);
    auto& current=at<float>(e,0x178);
    float goal=at<float>(e,0x70);
    float decay=1/(1+x+.48f*x*x+.235f*x*x*x);
    float delta=current-goal;
    float step=(speed+10*delta)*dt;
    speed=(speed-step*10)*decay;
    current=goal+decay*(delta+step);
    sub_020e3b0(e);
    sub_020e8e0(e);
    if(!(flags&0xf0))at<I32>(e,0x5c)=now();
    flags=(flags&0xfffffdf0)|((flags>>4)&15);
    auto point=sub_020cc60(e);
    if(length(point.m-pos(owner(e)).m)>8)at<I32>(e,0x30)=GetContextProcess()->field_b0->m_frame;
    sub_020c420(e);
    if(!g_15761d0[15])sub_020ccd0(e,stamp(I32(at<float>(g_15761d0,24)*300)));
    if(auto obj=target(e))at<V>(e,0x200)=pos(obj);
}


// @func 0x0020ec50
bool sub_020ec50(E* e){
    auto obj=target(e);
    if(!obj||e->field_48!=3)return false;
    auto n=Unk_ProcessFromHandleNoCheck(e->field_10.m_pRec);
    U32 id=at<U32>(n,0x1058);
    auto& lock=g_1586a60.m_lock;
    for(U32 i=1;;++i){
        I64 unlocked=0;
        if(!__atomic_load_n(&lock,__ATOMIC_RELAXED)&&
           __atomic_compare_exchange_n(&lock,&unlocked,-1,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))break;
        if(i>10000)sub_0c823f0(1);
        __builtin_ia32_pause();
    }
    __builtin_ia32_lfence();
    auto& cached=at<Unk_ScriptPointer>(e,0x218);
    if(at<U32>(e,0x210)!=id){
        at<U32>(e,0x210)=id;
        Unk_ScriptPointer temp{nullptr,-1,id,nullptr};
        sub_002e8f0(&temp);
        cached=temp;
    }
    __builtin_ia32_sfence();
    __atomic_exchange_n(&lock,0,__ATOMIC_SEQ_CST);
    RECON_ASSERTF(Unk_ScriptPointerGet(&cached),"m_pCachedSurpriseParams",ENTITY_FILE,"HasTargetSnuckAway",0x4da,"NPC %s has no surprise params!",((Process*)n)->vf_30());
    V actual=pos(obj);
    V expected=world(e,at<V>(e,0x90));
    Vec segment=pos(n).m-expected.m;
    Vec delta=actual.m-expected.m;
    float square=dot(segment,segment);
    if(square>=__FLT_EPSILON__)delta-=segment*_mm_set1_ps(clamp(dot(delta,segment)/square));
    float distance=length(delta);
    Unk_BoxedValue result{},args[4]{};
    sub_0becb20((BoxedValue*)args,{obj->m_pHandle,obj->field_8c});
    sub_0a71ca0(&result,nullptr,0,0x58a7db89,n->m_pHandle,n->field_8c,args,args+1,args+2,args+3);
    if(result.m_type&&!at<U8>(&result,0))return false;
    return !(distance>at<float>(sub_00fad40(&cached),16));
}


// @func 0x0020f360
I32 sub_020f360(E* e,void* params,const V* point,const V* previous,Frame,bool debug){
    if(sub_020c870(e)==1)return -1;
    auto n=owner(e);
    if(!target(e))return -1;
    auto p=Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec);
    if(!sub_0bebb00(at<Unk_TypeRecord*>(p,0x38),0xf7eda26f))return -1;
    bool created=now()==at<I32>(e,0x24);
    I32 state=sub_00a07a0(n);
    I32 result=-1;
    if(created||state==21||GetContextProcess()->field_b0->m_frame-at<I32>(e,0x164)<60
       ||((at<U8>(e,0x1f8)&8)&&e->field_48==3)){
        auto threats=sub_021de90(at<void*>(n,0xf40));
        result=1;
        for(I32 i=0;i<threats->sub_01ffbd0();++i){
            auto other=threats->GetThreat(i);
            if(other==e)continue;
            V a=world(other,sub_020cc60(other));
            V b=world(e,sub_020cc60(e));
            float radius=at<float>(params,16);
            Vec delta=a.m-b.m;
            if(dot(delta,delta)<radius*radius)result=-1;
        }
    }else{
        auto control=sub_00ac0e0(n);
        if(!control)return -1;
        if(slot<void*>(n,0x850)&&at<U32>(slot<void*>(n,0x850),8)==0xac710200){
            BoundFrame frame=at<BoundFrame>(slot<void*>(n,0x850),32);
            auto loc=frame.GetLocatorWs();
            Vec dir=UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,1,0));
            if(dot(dir,norm(point->m-pos(n).m,_mm_setzero_ps()))<0)result=1;
        }
        I32 score=slot<I32>(control,0xb8,e,params,point,previous);
        if(score>result)result=score;
    }
    if(result!=-1&&debug){
        char text[32];
        snprintf(text,32,"%s",result==1?"STRONG SURPRISE!":result==0?"MILD SURPRISE":"not surprised");
        pos(n);
    }
    return result;
}


// @func 0x0020fd10
void ApplyStimulus(E* e,const Unk_AiVisionStimulus* stimulus){
    auto n=owner(e);
    auto seen=(NdGameObject*)read(stimulus,0x30);
    RECON_ASSERT(seen,"pSeenObject",ENTITY_FILE,"ApplyStimulus",0x617);
    if(!seen)return;
    I32 time=now();
    auto loc=parent(n);
    V point=at<V>(stimulus,16);
    point.m[1]=UnkQ_InvRotate(loc->m_rot.m,pos(seen).m-loc->m_pos.m)[1];
    I32 level=0;
    auto& flags=at<U32>(e,0x1fc);
    if(at<I32>(stimulus,0x54)>0){
        level=at<I32>(stimulus,0x58);
        if(level==1)level+=((flags>>17)&1);
        flags=(flags&~0xf0u)|((level&15)<<4);
        if(level>0){
            flags|=0x10000000;
            at<I32>(e,0x5c+4*level)=time;
            setVelocity(e,at<Vec>(stimulus,32));
            setLikely(e,point);
            clearLost(e);
        }
    }
    at<float>(e,0x6c)=at<float>(stimulus,0x40);
    at<float>(e,0x70)=at<float>(stimulus,0x50);
    sub_020d5d0(e,seen);
    flags|=0x400000;
    U8 faction=at<U8>(seen,0x178),own=at<U8>(n,0x178);
    if(!g_1645f10.sub_07ce520(faction,own)){
        g_1645f10.sub_07ce550(faction,own);
        if((at<bool>(stimulus,0x4d)?sub_0649970()!=3:!at<bool>(stimulus,0x4f))&&U32(e->field_48)<=1){
            sub_020d6b0(e,1);
            return;
        }
        if(!level||(at<bool>(stimulus,0x4e)&&e->field_48==1))return;
    }
    sub_020d6b0(e,sub_01061e0(seen));
    if(sub_0bebb00(at<Unk_TypeRecord*>(seen,0x38),0xa5a63e9b)){
        if(!slot<bool>(seen,0x750)&&!slot<bool>(at<void*>(seen,0x1178),0x58))return;
        setKind(e,kind(seen));
        flags=(flags&~0x2000000u)|(slot<bool>(at<void*>(seen,0x1178),0x58)?0x2000000:0);
    }else setKind(e,kind(seen));
}


// @func 0x00210450
void sub_0210450(E* e,const Unk_AiInferredStimulus* stimulus){
    owner(e);
    I32 time=now();
    auto& flags=at<U32>(e,0x1fc);
    U8 bits=at<U8>(stimulus,0x60);
    if(bits&8)flags|=0x10000000;
    sub_020d5d0(e,read(stimulus,0x10));
    if(at<I32>(stimulus,0x24)>at<I32>(e,0x16c))sub_020d6b0(e,at<I32>(stimulus,0x20));
    if(at<I32>(stimulus,0x2c)>at<I32>(e,0x74))setKind(e,at<U32>(stimulus,0x28));
    flags|=0x100000|((bits&2)<<15);
    at<I32>(e,0x88)=time;
    I32 last=recent(e);
    if(at<bool>(stimulus,0x83)){
        at<I32>(e,0x54)=GetContextProcess()->field_b0->m_frame;
        if(slot<bool>(g_156a488,0x50))clearLost(e);
    }
    if(at<bool>(stimulus,0x81))flags|=0x1000000;
    if(flags&0x1000000)flags|=0x4000000;
    if(at<I32>(stimulus,0x50)>last)setVelocity(e,local(e,at<V>(stimulus,0x40),false).m);
    if(bits&4)flags|=0x8000000;
    if(at<I32>(stimulus,0x58)>at<I32>(e,0x168)){
        setLikely(e,local(e,at<V>(stimulus,0x30)));
        at<I32>(e,0x168)=at<I32>(stimulus,0x58);
    }
    if(at<I32>(stimulus,0x54)>=at<I32>(e,0x164)&&(bits&1)){
        auto& amount=at<float>(e,0x4c);
        amount=1;
        amount=Unk_SeekLinear(amount,1,GetProcessDeltaTime());
        if(amount==1){
            if(!(flags&0x4000)){
                flags|=0x8000;
                at<I32>(e,0x164)=now();
            }
            flags=(flags&0xfff9bfff)|0x4000;
        }
        at<I32>(e,0x164)=at<I32>(stimulus,0x54);
    }
    if(at<I32>(stimulus,0x5c)>=at<I32>(e,0x170))at<I32>(e,0x170)=at<I32>(stimulus,0x5c);
}


// @func 0x00210e30
void sub_0210e30(E* e,const Unk_AiNoiseEvent* noise){
    auto obj=(NdGameObject*)read(noise,0x30);
    auto n=owner(e);
    I32 time=now();
    at<I32>(e,0x54)=time;
    at<U32>(e,0x58)=at<U32>(noise,0x58);
    at<U32>(e,0x1fc)|=0x10000000;
    I32 category=at<I32>(noise,0x5c);
    sub_020ba50(e,at<U32>(noise,0x58),category,stamp(time),at<float>(noise,0x50));
    setLikely(e,at<V>(noise,0x10));
    sub_020d5d0(e,obj);
    setVelocity(e,at<Vec>(noise,0x20));
    bool active=sub_00a07a0(n)==27||sub_00a07a0(n)==4||sub_00a07a0(n)==7;
    if(e->field_48==3&&sub_0649970()==3&&active)clearLost(e);
    I32 id=sub_01061e0(obj);
    U32 item=kind(obj);
    auto send=[&](U32 message){
        H h{};
        assign(h,obj);
        Unk_BoxedValue out{},args[4]{};
        sub_0becb20((BoxedValue*)args,h);
        sub_0a71ca0(&out,nullptr,0,message,n?n->m_pHandle:nullptr,n?n->field_8c:0,args,args+1,args+2,args+3);
    };
    switch(category){
    case 0:sub_020d6b0(e,1);break;
    case 1:sub_020d6b0(e,2);break;
    case 2:case 3:case 4:
        if(!hasType(n,&g_15790d0)&&length(pos(n).m-at<Vec>(noise,16))>=5){
            U32 mode=sub_0649970();
            if(mode<=4&&mode!=3)id=1;
        }
        sub_020d6b0(e,id);
        break;
    case 5:sub_020d6b0(e,id);send(0x23c88288);break;
    case 6:case 7:
        sub_020d6b0(e,id);
        setKind(e,item);
        mark(e,category==6);
        send(category==6?0xd91e2558:0x22ae337e);
        break;
    case 8:sub_020d6b0(e,id);break;
    case 9:sub_020d6b0(e,5);break;
    case 10:sub_020d6b0(e,6);break;
    case 11:sub_020d6b0(e,9);break;
    }
    at<H>(e,0x198).m_id=at<H>(noise,0x40).m_id;
    at<H>(e,0x198).m_pRec=at<H>(noise,0x40).m_pRec;
}


// @func 0x00212640
void sub_0212640(Unk_AiEntitySlot* data,I32 size,I32 (*compare)(const void*,const void*),I32* stack,I32 capacity){
    using T=Unk_AiEntitySlot;
    T temp{};
    auto exchange=[&](I32 a,I32 b){
        temp=data[a];
        data[a]=data[b];
        data[b]=temp;
    };
    I32 lo=0,hi=size-1,depth=0;
    for(;;){
        if(hi-lo<7){
            for(I32 j=lo+1;j<=hi;++j){
                temp=data[j];
                I32 i=j-1;
                while(i>=0&&compare(&data[i],&temp)>0){data[i+1]=data[i];--i;}
                data[i+1]=temp;
            }
            if(!depth)break;
            hi=stack[depth--];
            lo=stack[depth--];
            continue;
        }
        exchange((lo+hi)/2,lo+1);
        if(compare(data+lo,data+hi)>0)exchange(lo,hi);
        if(compare(data+lo+1,data+hi)>0)exchange(lo+1,hi);
        if(compare(data+lo,data+lo+1)>0)exchange(lo,lo+1);
        T pivot=data[lo+1];
        I32 i=lo+1,j=hi;
        for(;;){
            do{++i;}while(i<hi&&compare(data+i,&pivot)<0);
            do{--j;}while(j>lo&&compare(data+j,&pivot)>0);
            if(j<=i)break;
            exchange(i,j);
        }
        data[lo+1]=data[j];
        data[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=capacity,"jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if(hi-i+1>=j-lo){
            stack[depth]=hi;stack[depth-1]=i;hi=j-1;
        }else{
            stack[depth]=j-1;stack[depth-1]=lo;lo=i;
        }
    }
}


// @func 0x002119e0
void sub_02119e0(E* e,void*,I32 index){
    auto flags=at<U32>(e,0x1fc);
    if(!(flags&0x800)){
        sub_0c84610(2);
        sub_0c84640("%i: INVALID\n",index);
        return;
    }
    I32 time=now();
    I32 strong=at<I32>(e,0x160),mild=at<I32>(e,0x15c);
    auto label=sub_0106750(time-strong<=300?1:time-mild<=300?0:-1);
    float speed=length(at<Vec>(e,0xb0));
    auto obj=target(e);
    sub_0c84610(2);
    auto name=obj?slot<const char*>(obj,0x30):"<null>";
    sub_01062e0(e->field_48);
    sub_0106300(at<U32>(e,0x50));
    auto relation=sub_0106320(sub_020c870(e));
    auto visibility=sub_0106340(I32(flags<<28)>>28);
    auto current=sub_009c740(owner(e))==e;
    auto lost=(flags&0x4000)?" (LOST)":sub_00bae10(owner(e),stamp(4500))?"":" (missing)";
    sub_0c84640("%2i: Obj=%s Id=%s Weap=%s Rel=%s Vis=%s (Pct=%.2f Qual=%.2f SQual=%.2f)\n"
                "    GUID=%s Surprise=%s (Str=%.2f Mild=%.2f) Speed=%3.1f%s%s%s\n",
                index,name,"","",relation,visibility,at<float>(e,0x6c),at<float>(e,0x70),at<float>(e,0x178),
                "",label,strong<=kFrameNever?-1.f:(now()-strong)/300.f,mild<=kFrameNever?-1.f:(now()-mild)/300.f,
                speed,current?" TARGET":"",flags&0x20000?" (RECOGNIZED)":"",lost);
    if(!g_15761d0[14])return;
    Unk_AiEntitySlot slots[8];
    __builtin_memcpy(slots,(U8*)e+0xc0,sizeof(slots));
    I32 stack[32];
    sub_0212640(slots,8,sub_0211920,stack,sizeof(stack));
    for(auto& slot:slots){
        if(!slot.m_used)break;
        sub_0c84610(2);
        sub_0c84640("    %8.2f sec: %s\n",(time-slot.m_frame)/-300.f,"");
    }
}
