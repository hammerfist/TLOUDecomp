// shared/src/gamelib/ndphys/collision-filter.cpp (TU 916, 0x8dbac0..0x8dc421, 19 functions).
// Reconstruction by o55-gphys-1.  Path from the assert file string.
//
// Collision layers: 24 layers, a name table and a one-character table (relro 0x14e7410 and
// 0x14e74d0, kept extern and not reproduced; the long names are 'kLayer...' enumerator strings),
// a SID -> layer lookup, and the game's collision filter: a class derived from the library's
// group filter (vtable 0x14e7590, five address points) that adds a rule for layer 15 and defers
// to the constraint pair filter.  havokInitCollisionFilters builds the layer matrix, installs
// the filter on the world and registers the constraint filter.
//
// Names with image evidence: havokInitCollisionFilters (assert function name).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/startup.h"   // g_1524a70

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;
typedef uint32_t StringId32;

#define COLLISION_FILTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/collision-filter.cpp"

enum { kNumLayers = 24 };   // [V] range checks 0x17 / 0x18

// The tables belong to this TU (accessed with lea, no GOT): declared with hidden visibility so
// that the reference compiles the same way without reproducing the strings here.
extern const char* const g_14e7410[kNumLayers] __attribute__((visibility("hidden")));   // layer enumerator names (index 23: NULL)
extern const char* const g_14e74d0[kNumLayers] __attribute__((visibility("hidden")));   // one-character layer tags (16 set, rest NULL)

// @func 0x008dbac0
// Name of a layer: the one-character tag when shortName, else the enumerator name; "?" out of
// range.
const char* sub_08dbac0(U32 layer, bool shortName)
{
    if (layer < kNumLayers) {
        if (shortName)
            return g_14e74d0[layer];
        return g_14e7410[layer];
    }
    return "?";
}

// @func 0x008dbaf0
// Writes one character per layer of a layer mask into buf (the layer's tag when its bit is set,
// '-' otherwise), at most bufSize-1 characters and 24 layers, and terminates it.  With buf NULL
// a static buffer and 32 characters are used.  Returns the buffer.
// INFERRED: the static buffer's size (0x40 bytes of bss before the next object).
char* sub_08dbaf0(U64 mask, char* buf, I32 bufSize)
{
    static char s_buf[0x40];
    U32 maxChars = 0x20;
    if (buf != NULL)
        maxChars = bufSize - 1;
    else
        buf = s_buf;
    char* p = buf;
    *p = 0;
    for (U32 i = 0; i < kNumLayers && i < maxChars; i++) {
        const char* tag = (mask & (1ull << i)) ? g_14e74d0[i] : "-";
        *p++ = tag[0];
    }
    *p = 0;
    return buf;
}

// Element of the SID -> layer table.  The id type has a user-provided (non-constexpr) default
// constructor that leaves the value alone: the table is initialised at run time under a guard,
// and the 24th element, which has no initialiser, gets layer 0 and no id store. [V 0x8dbc1d]
struct Unk_LayerSid
{
    struct Id
    {
        Id() {}
        Id(StringId32 v) : m_value(v) {}
        StringId32 m_value;
    };
    Id  m_sid;
    U32 m_layer;
};

// @func 0x008dbb60
// Layer of a layer-name SID; 24 when not found.  The SIDs are those of the lower-case, hyphenated
// layer names (CRC check of each value against the name).  Layer 19 has no entry.
U32 sub_08dbb60(StringId32 sid)
{
    static Unk_LayerSid s_table[kNumLayers] = {
        { 0xcae64c5c, 0x00 },   // SID("unfiltered")
        { 0x63503670, 0x01 },   // SID("background")
        { 0xd2313c20, 0x02 },   // SID("water")
        { 0xd2ee0683, 0x03 },   // SID("game-object")
        { 0xa262b3ad, 0x04 },   // SID("game-object-shootable")
        { 0xcde4b742, 0x05 },   // SID("player")
        { 0x977a1f3d, 0x06 },   // SID("npc")
        { 0x896e656b, 0x07 },   // SID("allied-npc")
        { 0xe336ab7b, 0x08 },   // SID("no-collide")
        { 0x442444b3, 0x09 },   // SID("small")
        { 0xb7fedfef, 0x0a },   // SID("breakable-cover")
        { 0x15dd1ffe, 0x0b },   // SID("small-shootable")
        { 0x0041d22e, 0x0c },   // SID("player-pass-through")
        { 0x48f1fec8, 0x0d },   // SID("pass-through")
        { 0xc9205dc3, 0x0e },   // SID("snow")
        { 0x7855e51e, 0x0f },   // SID("vegetation")
        { 0x4f0cff90, 0x10 },   // SID("ragdoll")
        { 0xc21518a4, 0x11 },   // SID("ragdoll-only")
        { 0xc2d1a123, 0x12 },   // SID("ragdoll-env-only")
        { 0xd2263302, 0x14 },   // SID("vehicle")
        { 0xba709b51, 0x15 },   // SID("big-physics-blocker")
        { 0x49ce5e29, 0x16 },   // SID("vegetation-blocker")
        { 0xb8a45fe8, 0x17 },   // SID("mover")
    };
    for (U32 i = 0; i < kNumLayers; i++) {
        if (s_table[i].m_sid.m_value == sid)
            return s_table[i].m_layer;
    }
    return kNumLayers;
}

// ---- the game's collision filter ------------------------------------------------------------

// vt 0x14e7590 (no RTTI): primary 12 slots, then the four interface vtables.  Same size as the
// base (0x248, operator new at 0x8dbdac).
class Unk_NdCollisionFilter : public Unk_HkGroupFilter
{
public:
    Unk_NdCollisionFilter() {}
    virtual ~Unk_NdCollisionFilter();
    virtual void vf_20(Unk_HkWorld* pWorld);
    virtual Unk_HkBool vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b);
};

// @func 0x008dbd80
// Name: havokInitCollisionFilters [string-evidence: assert function name].
// INFERRED: the meaning of each layer-bit / layer-pair call (the base filter's methods are
// placeholders).
void havokInitCollisionFilters()
{
    Unk_Havok& havok = g_16982c0;
    havok.field_b8 = "Collision filters";

    Unk_NdCollisionFilter* pFilter = new Unk_NdCollisionFilter;
    havok.field_4f8 = pFilter;

    pFilter->sub_0a6db20(-1, -1);
    pFilter->sub_0a6dbc0(0x4, 0xfffffe);
    pFilter->sub_0a6dbc0(0x100, 0xfffffe);
    pFilter->sub_0a6dbc0(0x2000, 0xffdffe);
    pFilter->sub_0a6dbc0(0x80000, 0xfffffe);
    pFilter->sub_0a6dbc0(0x200000, 0xefffe6);
    pFilter->sub_0a6dbc0(0x400000, 0xff7ffe);
    pFilter->sub_0a6dbc0(0x800000, 0xefffe4);
    pFilter->sub_0a6db90(1, 1);
    pFilter->sub_0a6db90(12, 5);
    pFilter->sub_0a6db90(12, 6);
    pFilter->sub_0a6db90(12, 7);
    pFilter->sub_0a6dbc0(0x1000, 0x78a00);
    pFilter->sub_0a6db90(14, 1);
    pFilter->sub_0a6db90(14, 5);
    pFilter->sub_0a6db90(14, 6);
    pFilter->sub_0a6db90(14, 7);
    pFilter->sub_0a6db90(6, 6);
    pFilter->sub_0a6db90(7, 7);
    pFilter->sub_0a6db90(6, 7);
    pFilter->sub_0a6dbc0(0x400, 0xfffffe);
    pFilter->sub_0a6db90(5, 5);
    pFilter->sub_0a6db90(5, 6);
    pFilter->sub_0a6db90(5, 7);
    pFilter->sub_0a6dbc0(0x20000, 0xfcfffe);
    pFilter->sub_0a6db90(18, 16);

    RECON_ASSERT(havok.m_pWorld != NULL, "g_havok.m_pWorld != NULL", COLLISION_FILTER_FILE,
                 "havokInitCollisionFilters", 0xf4);
    sub_0f79650(havok.m_pWorld, pFilter, 1, 0, 1);
    pFilter->sub_0e26d90();

    Unk_HkConstraintFilter* pConstraintFilter = new Unk_HkConstraintFilter(havok.field_4f8);
    havok.field_500 = pConstraintFilter;
    sub_0f76880(havok.m_pWorld, pConstraintFilter);

    // UNRESOLVED: the object at g_1524a70+0xa8 and its slot +0x08.
    Unk_1524a70_a8* pObj = *(Unk_1524a70_a8**)((U8*)&g_1524a70 + 0xa8);
    pObj->vf_08();
}

// @func 0x008dc0d0
// Empty, unreferenced.  UNRESOLVED: role and parameters.
void sub_08dc0d0()
{
}

// The original emits the class's members after havokInitCollisionFilters (inline members in
// vtable order); they are written out of line here.  The destructor has an empty body.
// INFERRED: stock clang folds an empty in-class destructor into the base destructor, so it is
// defined out of line to keep a separate complete-object destructor like the original's.
// @func 0x008dc0e0 sym=_ZN21Unk_NdCollisionFilterD1Ev
// @func 0x008dc0f0 sym=_ZN21Unk_NdCollisionFilterD0Ev
// @func 0x008dc200 sym=_ZThn16_N21Unk_NdCollisionFilterD1Ev
// @func 0x008dc210 sym=_ZThn16_N21Unk_NdCollisionFilterD0Ev
// @func 0x008dc310 sym=_ZThn24_N21Unk_NdCollisionFilterD1Ev
// @func 0x008dc320 sym=_ZThn24_N21Unk_NdCollisionFilterD0Ev
// @func 0x008dc370 sym=_ZThn32_N21Unk_NdCollisionFilterD1Ev
// @func 0x008dc380 sym=_ZThn32_N21Unk_NdCollisionFilterD0Ev
// @func 0x008dc3d0 sym=_ZThn40_N21Unk_NdCollisionFilterD1Ev
// @func 0x008dc3e0 sym=_ZThn40_N21Unk_NdCollisionFilterD0Ev
Unk_NdCollisionFilter::~Unk_NdCollisionFilter()
{
}

// @func 0x008dc130
// Slot 4: empty.  INFERRED parameter (the world).
void Unk_NdCollisionFilter::vf_20(Unk_HkWorld* pWorld)
{
}

// @func 0x008dc140
// @func 0x008dc260 sym=_ZThn16_N21Unk_NdCollisionFilter5vf_28ERK16Unk_HkCollidableS2_
// Slot 5 (collidable pair; 0x8dc260 is the interface-1 thunk, a full copy in the original):
// the base filter's test first; then, when both collidables are on layer 15, the pair is
// rejected if either owning body passes sub_08e4660; otherwise the constraint filter decides.
Unk_HkBool Unk_NdCollisionFilter::vf_28(const Unk_HkCollidable& a, const Unk_HkCollidable& b)
{
    if (!Unk_HkGroupFilter::vf_28(a, b))
        return false;
    Unk_HkRigidBody* pBodyA = a.GetRigidBody();
    Unk_HkRigidBody* pBodyB = b.GetRigidBody();
    if ((a.m_filterInfo & 0x3f) == 15 && (b.m_filterInfo & 0x3f) == 15) {
        if (sub_08e4660(pBodyA) || sub_08e4660(pBodyB))
            return false;
    }
    return g_16982c0.field_500->sub_0f5dd90(pBodyA, pBodyB);
}

// @func 0x008dc1f0
// Slot 11: returns 0.  UNRESOLVED: return type.
// Both vtables point here [V 0x14ed138, 0x14e75f8].
I32 Unk_HkGroupFilter::vf_58()
{
    return 0;
}
