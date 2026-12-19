#include <math.h>
// t1ps4/src/game/ai/characters/infected.cpp (TU 165, 0x132e00..0x139d3f, 108 functions).
// Reconstruction by ov-ai-1.  Path from the assert file string (GetParams 0x1336ab, Init 0x133501,
// SetupAnimOverlays 0x133a10, ConfigureDemeanor 0x133d30, ...).
//
// Infected (type record g_15790d0 "Infected", parent "Npc", flags 0xc0000; vtable 0x1487fc0,
// 0x4540 bytes [V factory 0x139970]).  Names with image evidence: Infected (type record,
// string-evidence), GetParams / Init / SetupAnimOverlays / ConfigureDemeanor (assert function
// names, string-evidence).  Everything else is a placeholder.
//
// Class layout.  Infected derives from Npc (npc.cpp, TU 105), which has no shared declaration:
// the class below derives from Character (unk/game-object.h) and reserves the Npc members as
// padding (INFERRED: Npc's data size is taken as 0x44b0, the first offset Infected's factory
// initialises).  Npc members are read by offset (UNK_AT), Npc virtual slots beyond the declared
// Character vtable (+0x928 and up) are called by offset (UNK_VCALL), as npc-follow.cpp and
// npc-snapshot.cpp do.  Overrides of Character slots are declared virtual; overrides of Npc slots
// are ordinary members (their slot offset in a comment): the rebuilt vtable therefore does not
// reproduce slots +0x928 and up (UNRESOLVED until Npc is declared).
//
// Vtable 0x1487fc0 slots owned by this TU (offset: function):
//   +0x000/+0x008 ~Infected (0x139a80 / 0x139a90), +0x010 0x1336e0, +0x060 Init 0x133010,
//   +0x078 0x1382b0, +0x260 0x135c80, +0x290 0x133730, +0x308 0x1387c0, +0x430 0x139ab0,
//   +0x480 0x1359e0, +0x4f8 0x135ac0, +0x668 0x1382a0, +0x8c0 0x1360d0, +0x8c8 0x136230,
//   +0x8f8 0x139670, +0x928 SetupAnimOverlays 0x1337e0, +0x930 0x133a50, +0x938 0x133af0,
//   +0x940 0x133b70, +0x950 ConfigureDemeanor 0x133d00, +0x958 0x133e10, +0x970 0x139ad0,
//   +0x978 0x139ae0, +0xaa0 0x1352a0, +0xaa8 0x134000, +0xad0 0x133f50, +0xb00 0x139af0,
//   +0xbb8 0x136010, +0xbf8 0x139b00, +0xc38 0x133f60, +0xc40 0x133f90, +0xc50 0x135320,
//   +0xc58 0x135370, +0xc70 0x139240, +0xc98 0x135de0, +0xca8 0x135e10, +0xcd0 0x1362d0,
//   +0xce0 0x1354a0, +0xcf0 0x135cc0, +0xd20 0x139b10, +0xd60 0x1358a0, +0xd68 0x1356c0,
//   +0xd90 0x135cb0, +0xd98 0x1359b0, +0xda8 0x135a10, +0xe10 0x138b40, +0xe18 0x139210,
//   +0xe70..+0xea0 0x139b20, 0x139b40, 0x139b60, 0x139b70, 0x139b90, 0x139ba0, 0x139bc0.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"            // Process, Unk_ProcessSpawnInfo, Unk_BoxedValue, sub_0becd80
#include "unk/ndlib-util.h"         // Unk_TypeRecord
#include "unk/script.h"             // LookupPointerOrDefault, StringToStringId
#include "unk/bound-frame.h"        // Locator
#include "unk/simd-vec.h"           // Unk_Vec4
#include "unk/game-object.h"        // Character, SetNavBlocker, sub_08879e0, sub_0870f40
#include "unk/game-ai.h"            // Unk_InfectedParams, TU 105 / TU 165 declarations
#include "unk/facts.h"              // FactDictionary, FactEntry, sub_0007480
#include "unk/common-audio.h"       // sub_0016fc0, g_1565d90
#include "unk/sfx-process.h"        // g_16207d0
#include "unk/nav.h"                // Unk_NavControl, Unk_NavControlFlags, g_167b450
#include "unk/anim-layer.h"         // Unk_AnimOverlays, sub_09fad80, sub_0a1b580, sub_0a1b630, sub_09f5120
#include "unk/gamelib-script.h"     // sub_07dea90, sub_07dcc00
#include "unk/gamelib-anim.h"       // sub_09f9630
#include "unk/nd-interact-init.h"   // sub_07de110
#include "unk/ai-controller.h"      // controller factories
#include "unk/player-nav-actions.h" // sub_0874a40
#include "unk/game-tasks.h"         // sub_0649970
#include "unk/ndlib-io.h"           // sub_0bcb980, sub_0bca420 (timed settings)
#include "unk/game-player.h"        // g_15f5110

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define INFECTED_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/characters/infected.cpp"
#define NPC_H_FILE ".\\game/ai/agent/npc.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Type record "Infected" (0x90 bytes, built by the static initialiser 0x139c70).  Declared in
// unk/game-ai.h (other TUs test NPCs against it).
Unk_TypeRecord g_15790d0;

// Nine U32 statics the static initialiser stores (0, 150, 300, 300, 150, 900, 900, 30, 600) [V
// 0x139c86]; read one at a time (mov [rip], so internal).  The runtime stores mean the type has a
// constructor; a one-member wrapper is used [I].  They are compared with differences of the clock
// frame (Clock::m_frame, 1/300 s ticks), so 0 .. 3 s [I].  Readers: 0x1348fb, 0x1366ce, 0x1398d8 (+0x20), 0x134e9f (+0x1c),
// 0x134eb6 (+0x14), 0x1369e8 (+0x18), 0x136d47 (+0x10).
struct Unk_InfectedConst
{
    U32 m_value;
    Unk_InfectedConst(U32 v) : m_value(v) {}
};
static Unk_InfectedConst g_1579080(0);
static Unk_InfectedConst g_1579084(150);
static Unk_InfectedConst g_1579088(300);
static Unk_InfectedConst g_157908c(300);
static Unk_InfectedConst g_1579090(150);
static Unk_InfectedConst g_1579094(900);
static Unk_InfectedConst g_1579098(900);
static Unk_InfectedConst g_157909c(30);
static Unk_InfectedConst g_15790a0(600);

// ---------------------------------------------------------------------------
// Members.
// ---------------------------------------------------------------------------

// 0xc8-byte block at +0x44b8, zero-initialised by Init [V 0x133090].  Layout UNRESOLVED.
struct Unk_Infected44b8
{
    U8 m_bytes[0xc8];
};

// 0xe60-byte block at +0x44c0 (Init builds it; only +0xe20..+0xe53 are initialised) [V 0x1330d3]:
// a locator (zero position, identity rotation) followed by zeros [I].
struct Unk_Infected44c0
{
    U8      pad_00[0xe20];
    Locator m_loc;        // +0xe20 [V] (0,0,0,0) (0,0,0,1)
    U8      field_e40[0x10];   // +0xe40 [V] 0
    U32     field_e50;    // +0xe50 [V] 0
    U8      pad_e54[0xc];

    Unk_Infected44c0()
    {
        m_loc.m_pos = _mm_setzero_ps();
        m_loc.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        for (int i = 0; i < 0x10; ++i)
            field_e40[i] = 0;
        field_e50 = 0;
    }
};

// Npc flag run at +0xcd0 (80 bits; clang loads and stores it as one i80 unit, hence the
// unchanged 16-bit rewrite of +0xcd8 [V 0x1333c2]).  Only the bits written here are named.
struct Unk_NpcFlagsCd0
{
    U64 bits_00 : 27;
    U64 b27 : 1;        // [V] set by Init (sub_00aca60 writes the same bit)
    U64 bits_28 : 19;
    U64 b47 : 1;        // [V] cleared by Init
    U64 bits_48 : 16;
    U64 bits_64 : 16;
} __attribute__((packed));

class Infected : public Character
{
public:
    // --- Character slot overrides ---
    // +0x000 / +0x008: the destructors 0x139a80 / 0x139a90 only run Npc's (free functions below).
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x1336e0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x133010 Init
    U32  sub_0133730();                                          // +0x290 (declared void vf_290 in NdGameObject;
                                                                 // this override returns a value [V], so not virtual here)

    // --- Npc slot overrides (slot offset in the comment; not virtual here, see the header) ---
    I32  SetupAnimOverlays(void* pAnimControl);                  // +0x928 0x1337e0
    void sub_0133a50(void* pAnimControl);                        // +0x930
    void sub_0133af0(void* pAnimControl);                        // +0x938
    void sub_0133b70();                                          // +0x940
    I32  ConfigureDemeanor(bool b);                              // +0x950 0x133d00
    U32  sub_0133e10();                                          // +0x958
    void sub_0133e60();                                          // (called by +0x958)
    void sub_0133f10();
    U32  sub_0133f50();                                          // +0xad0
    U32  sub_0133f60();                                          // +0xc38
    bool sub_0133f90();                                          // +0xc40
    void sub_0134000();                                          // +0xaa8
    void sub_0134110();                                          // (called by +0xaa8)
    void UpdateStunned();                                        // 0x134750 (called by +0xaa8)
    void UpdateSmokeBomb();                                      // 0x1348a0 (called by +0xaa8)
    void sub_0134a10();                                          // (called by +0xaa8)
    void sub_0134b30();                                          // (called by +0xaa8)
    void sub_0134f90();                                          // (called by +0xaa8)
    void sub_0135e10(Unk_ProcessHandle hTarget);                 // +0xca8
    bool sub_0139ab0();                                          // +0x430 (void vf_430 in NdGameObject; returns bool [V])
    U32  sub_0139ad0();                                          // +0x970
    U32  sub_0139ae0();                                          // +0x978
    U32  sub_0139af0();                                          // +0xb00
    U32  sub_0139b00();                                          // +0xbf8
    bool sub_0139b10();                                          // +0xd20
    void sub_0139b20(bool b);                                    // +0xe70
    void sub_0139b40(bool b);                                    // +0xe78
    bool sub_0139b60();                                          // +0xe80
    void sub_0139b70(bool b);                                    // +0xe88
    bool sub_0139b90();                                          // +0xe90
    void sub_0139ba0(bool b);                                    // +0xe98
    bool sub_0139bc0();                                          // +0xea0

    // Npc members (TU 105): reserved, read by offset.
    U8 pad_npc[0x44b0 - 0x5e8];   // from Character's data size 0x5e8 (tail padding reused)

    // --- Infected members (offsets [V] from the factory and Init) ---
    I32               field_44b0;   // +0x44b0 [V] 0 (factory), 0xc0000000 (Init): frame stamp [I]
    U32               field_44b4;   // +0x44b4 [V] 0
    Unk_Infected44b8* field_44b8;   // +0x44b8 [V] relocated by vf_10
    Unk_Infected44c0* field_44c0;   // +0x44c0 [V] relocated by vf_10
    U32               field_44c8;   // +0x44c8 [V] random [0,1) < spawn float 0xb8d10896; copied to the nav control +0x38
    U32               field_44cc;   // +0x44cc [V] 0
    U32               field_44d0;   // +0x44d0 [V] 0
    U32               field_44d4;   // +0x44d4 [V] 0 (factory)
    U32               field_44d8;   // +0x44d8 [V] 0
    U32               field_44dc;   // +0x44dc [V] 0
    U64               field_44e0;   // +0x44e0 [V] 0 (factory)
    U32               field_44e8;   // +0x44e8 [V] 0 (factory)
    U32               pad_44ec;
    I32               field_44f0;   // +0x44f0 [V] 0
    I32               field_44f4[9];   // +0x44f4..+0x4514 [V] 0 (factory), 0xc0000000 (Init): frame stamps [I]
    float             field_4518;   // +0x4518 [V] 0
    float             field_451c;   // +0x451c [V] 0.1
    float             field_4520;   // +0x4520 [V] 0.5
    float             field_4524;   // +0x4524 [V] 1.0
    U32               field_4528;   // +0x4528 [V] 0
    U16               m_flag0 : 1;  // +0x452c bit 0 [V] from the controller +0x3e8 (sub_0133e60): selects the "bad" injured overlay
    U16               m_flag1 : 1;  // bit 1 [V] cleared by Init
    U16               m_flag2 : 1;  // bit 2 [V] cleared by Init
    U16               m_flag3 : 1;  // bit 3 [V] spawn bool 0x46c3e4b0; accessors 0x139b40 / 0x139b60
    U16               m_flag4 : 1;  // bit 4 [V] spawn bool 0xf7a3d0da; accessors 0x139b70 / 0x139b90
    U16               m_flag5 : 1;  // bit 5 [V] cleared by Init; accessors 0x139ba0 / 0x139bc0
    U16               m_bits6 : 4;  // bits 6..9 [V] cleared by Init
    U16               m_flag10 : 1; // bit 10 [V] spawn bool 0x1039bfe1, else params +0x9c
    U16               m_flag11 : 1; // bit 11 [V] cleared by Init
    U16               m_flag12 : 1; // bit 12 [V] set by Init; accessor 0x139b20; tested by 0x139ab0
    U16               m_bits13 : 3;
    U8                pad_452e[0x12];
};

static_assert(sizeof(Character) == 0x5f0, "Character size");
static_assert(offsetof(Infected, field_44b0) == 0x44b0, "Infected layout");
static_assert(offsetof(Infected, field_4528) == 0x4528, "Infected layout");
static_assert(sizeof(Infected) == 0x4540, "Infected size");

// State-layer callbacks at +0x508 / +0x510 (same type as player.cpp's).
typedef void (*Unk_LayerCallback)(void*, void*, const void*, I32, I32);

// Spawn-info getters (slots +0x18 float, +0x20 U32: key, pointer to the default) [V].
static inline float Unk_InfoGetFloat(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    return UNK_VCALL(float, p, 0x18, StringId32, const float*)(p, key, pDef);
}
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    return UNK_VCALL(bool, p, 0x08, StringId32, const bool*)(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    return UNK_VCALL(U32, p, 0x20, StringId32, const U32*)(p, key, pDef);
}

// npc.h GetConfiguration (inline; assert lines 0x303 and 0x304 are two copies) [N assert text].
static inline U32* Unk_NpcGetConfiguration(Character* pNpc)
{
    U32* p = UNK_AT(U32*, pNpc, 0xf30);
    if (p == NULL) {
        RECON_ASSERT_FAIL("m_pConfiguration", NPC_H_FILE, "GetConfiguration", "", 0x303);
        p = UNK_AT(U32*, pNpc, 0xf30);
    }
    return p;
}
static inline const U32* Unk_NpcGetConfigurationC(Character* pNpc)
{
    U32* p = UNK_AT(U32*, pNpc, 0xf30);
    if (p == NULL) {
        RECON_ASSERT_FAIL("m_pConfiguration", NPC_H_FILE, "GetConfiguration", "", 0x304);
        p = UNK_AT(U32*, pNpc, 0xf30);
    }
    return p;
}

// ---------------------------------------------------------------------------
// Functions.
// ---------------------------------------------------------------------------

// @func 0x00132e00
// Dialogue request a1 with the facts 0xb01c028e = the NPC's user id (+0xa8) and 0xf70f8f06 = a2
// (both U32 values, type 3).  24 callers in the infected skills.
void sub_0132e00(StringId32 a1, Character* pNpc, StringId32 a2)
{
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    {
        Unk_BoxedValue v;
        v.m_type = 3;
        *(U32*)&v.m_value = pNpc->field_a8;
        const FactEntry e(0xb01c028e, v);
        sub_0007480(&facts, &e);
    }
    {
        Unk_BoxedValue v;
        v.m_type = 3;
        *(U32*)&v.m_value = a2;
        const FactEntry e(0xf70f8f06, v);
        sub_0007480(&facts, &e);
    }
    sub_0016fc0(g_1565d90, a1, &facts, &g_16207d0, NULL);
}

// @func 0x00133010
// Init (slot +0x060) [N assert function name 'Init'].  Npc's Init first; then the Infected
// members, the spawn flags, three Npc-owned objects (+0xc30, +0xc38, +0xc48), the configuration
// and nav-control flags, the anim data and a nav blocker (unless g_15761d0[0xf2]).
I32 Infected::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 rc = sub_00969d0(this, pInfo);
    if (rc > 0)
        return rc;

    void* pAnim = sub_07dea90(this);
    if (pAnim != NULL)
        UNK_AT(U32, pAnim, 0x178) = 1;

    float r = sub_0104b10();
    float def = 0.0f;
    float chance = Unk_InfoGetFloat(pInfo, 0xb8d10896, &def);
    const bool lucky = chance > r;
    field_44b0 = (I32)0xc0000000;
    field_44b4 = 0;
    field_44b8 = new Unk_Infected44b8();
    field_44c0 = new Unk_Infected44c0;
    field_44c8 = lucky;
    field_44cc = 0;
    field_44d0 = 0;
    field_44d8 = 0;
    field_44dc = 0;
    field_44f0 = 0;
    for (int i = 0; i < 9; ++i)
        field_44f4[i] = (I32)0xc0000000;
    field_4518 = 0.0f;
    field_451c = 0.1f;
    field_4520 = 0.5f;
    field_4524 = 1.0f;
    field_4528 = 0;
    m_flag0 = 0;
    m_flag1 = 0;
    m_flag2 = 0;

    bool d3 = false;
    m_flag3 = Unk_InfoGetBool(pInfo, 0x46c3e4b0, &d3);
    bool d4 = false;
    m_flag4 = Unk_InfoGetBool(pInfo, 0xf7a3d0da, &d4);
    m_flag5 = 0;
    m_bits6 = 0;
    bool d10 = false;
    bool b10 = true;
    if (!Unk_InfoGetBool(pInfo, 0x1039bfe1, &d10))
        b10 = UNK_AT(U8, sub_0133640(this), 0x9c) != 0;
    m_flag10 = b10;
    m_flag11 = 0;
    m_flag12 = 1;

    U32 defId = 0;
    sub_00a12e0(this, Unk_InfoGetU32(pInfo, 0x5cd3eb87, &defId), -1);
    if (m_flag10) {
        vf_288();
        sub_07de110(this, pInfo);
    }
    sub_00c0e20(this);

    void* p;
    p = operator new(0x2870);
    sub_022b540(p, this);
    UNK_AT(void*, this, 0xc30) = p;
    p = operator new(0x25c0);
    sub_0232530(p, this);
    UNK_AT(void*, this, 0xc38) = p;
    p = operator new(0x1a20);
    sub_022e610(p, this);
    UNK_AT(void*, this, 0xc48) = p;

    Unk_NpcFlagsCd0& npcFlags = UNK_AT(Unk_NpcFlagsCd0, this, 0xcd0);
    npcFlags.b47 = 0;
    npcFlags.b27 = 1;

    U32* pConfig = Unk_NpcGetConfiguration(this);
    *pConfig = (*pConfig & ~0x18u) | 0x10;

    Unk_NavControl* pNav = sub_08681a0(this);
    if (pNav != NULL) {
        pNav->m_flags.m_bits = (pNav->m_flags.m_bits & 0xfe7f) | 0x80;
        pNav->field_2c = UNK_VCALL(U32, this, 0xad0)(this);
        pNav->field_38 = field_44c8;
        Unk_NavControlFlags flags = pNav->m_flags;
        flags.field_2 = 3;
        flags.m_bits = (flags.m_bits & 0xf1ff) | 0xc00;
        pNav->sub_089ebc0(flags);
    }

    if (sub_0870f40(this, false) == 0.0f)
        UNK_AT(float, this, 0x67c) = 0.49f;

    U8* pMove = (U8*)sub_0869610(this);
    UNK_AT(float, pMove, 0x18) = 1.0f;
    UNK_AT(float, pMove, 0x1c) = 6.0f;
    UNK_AT(float, pMove, 0x20) = 95.0f;
    UNK_AT(float, pMove, 0x24) = 15.0f;
    UNK_AT(float, pMove, 0x54) = 0.3f;
    UNK_AT(U8, pMove, 0x90) = 1;
    UNK_AT(float, pMove, 0x7c) = 1.4f;
    for (int i = 0; i < 6; ++i)
        UNK_AT(float, pMove, 0x5c + 4 * i) = 2.0f;

    Unk_AnimData* pAnimData = (Unk_AnimData*)sub_07dea90(this);
    RECON_ASSERT(pAnimData, "pAnimData", INFECTED_FILE, "Init", 0xc8);
    pAnimData->SetStateA(0, 1);
    pAnimData->SetStateB(0, 7);
    pAnimData->SetStateA(1, 0);
    pAnimData->SetStateB(1, 0);

    void* pAnimControl = sub_07dcc00(this);
    if (pAnimControl != NULL) {
        void* pOwner = sub_0a1b580();
        sub_0a1b630(pOwner, sub_07dea90(this));
        Unk_AnimStateLayer* pLayer = sub_09fad80(pAnimControl);
        UNK_AT(Unk_LayerCallback, pLayer, 0x508) = sub_0a1bc10;
        UNK_AT(Unk_LayerCallback, pLayer, 0x510) = sub_0a1bc60;
    }

    if (g_15761d0[0xf2] == 0) {
        SetNavBlocker(this, sub_08879e0(&g_167b450, this, 1, 0));
        U8* pBlocker = (U8*)field_260;
        if (pBlocker != NULL) {
            UNK_AT(U32, pBlocker, 0x18) = field_8c;
            UNK_AT(U8, pBlocker, 0x20) = field_178;
            UNK_AT(U8, pBlocker, 0x25) |= 1;
            UNK_AT(float, field_260, 0x28) = 0.1f;
        }
    }

    U8* pF20 = UNK_AT(U8*, this, 0xf20);
    if (pF20 != NULL)
        pF20[0x10] = 0;
    return rc;
}

// @func 0x00133640
// GetParams [N assert function name]: the NPC's infected params, looked up by the id at Npc
// +0x1060; asserts 'NPC %s has no infected params!'.  Inlined in most of this TU.
const Unk_InfectedParams* sub_0133640(Character* pNpc)
{
    const Unk_InfectedParams* pParams =
        (const Unk_InfectedParams*)LookupPointerOrDefault(UNK_AT(U32, pNpc, 0x1060), NULL);
    RECON_ASSERTF(pParams, "pParams", INFECTED_FILE, "GetParams", 0x46e,
                  "NPC %s has no infected params!", pNpc->vf_30());
    return pParams;
}

// @func 0x001336e0
// Slot +0x010: relocate the two blocks, then Npc's relocate (0xbb520).
void Infected::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)field_44b8;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_44b8 = (Unk_Infected44b8*)(q + delta);
    q = (char*)field_44c0;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_44c0 = (Unk_Infected44c0*)(q + delta);
    sub_00bb520(this, delta, lo, hi);
}

// @func 0x00133730
// Slot +0x290: 0x40 when params +0xa1 is set, else 0x2a.
U32 Infected::sub_0133730()
{
    return UNK_AT(U8, sub_0133640(this), 0xa1) != 0 ? 0x40 : 0x2a;
}

// @func 0x001337e0
// SetupAnimOverlays (slot +0x928) [N assert function name].  Allocates the overlays named
// "*<prefix>-anim-overlay-priorities*" (prefix from slot +0xa80), then selects the default sets
// ("<prefix>-<layer>-<set>" through sub_0108c90); 0xcf60004 when the control has no overlays.
I32 Infected::SetupAnimOverlays(void* pAnimControl)
{
    const char* prefix = UNK_VCALL(const char*, this, 0xa80)(this);
    // The 128-byte buffer sits 8-aligned at rbp-0xa8 [V 0x133806]: a plain char array would be
    // 16-aligned, so it is the member of a small object.  UNRESOLVED: that object's type.
    struct { char m_text[0x80]; } name;
    sub_01316e0(name.m_text, "*%s-anim-overlay-priorities*", prefix);
    AllocateOverlays(pAnimControl, StringToStringId(name.m_text, true), true);
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, pAnimControl, 0x48);
    if (pOverlays == NULL) {
        RECON_ASSERT_FAIL("pOverlays", INFECTED_FILE, "SetupAnimOverlays", "", 0x108);
        return 0xcf60004;
    }
    const char* gender = sub_0bee150(vf_260()) == 0x47332a86 ? "female" : "male";
    pOverlays->sub_09ee180(sub_0108c90(prefix, "base", "default"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "move", "walk"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "idle^move", "idle^move-fw"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "move^idle", "move^idle-fw"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "step", "fw"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "injured", "no-change"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "sleep", "no-change"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "demeanor", "ambient"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "melee-movement", "no-change"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "melee-attacks", "no-change"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "perform", "no-change"), false);
    pOverlays->sub_09ee180(sub_0108c90(prefix, "gender", gender), false);
    return 0;
}

// @func 0x00133a50
// Slot +0x930: Npc's (0x9e4d0), then the anim layers: two more (0x18b92640, 0x35d63c99) when
// bit 1 of Npc byte +0xad9 is set, the control's +0xf4 id and layer 0x8a0d59ee.
void Infected::sub_0133a50(void* pAnimControl)
{
    sub_009e4d0(this, pAnimControl);
    if (pAnimControl == NULL)
        return;
    if (UNK_AT(U8, this, 0xad9) & 2) {
        sub_09f8a20(pAnimControl, 0x18b92640, 1, 0x1b, 2);
        sub_09f8a20(pAnimControl, 0x35d63c99, 2, 0x12, 2);
    }
    void* pInfo = sub_09f9630(pAnimControl);
    if (pInfo != NULL)
        UNK_AT(U32, pInfo, 0xf4) = 0xe165bb38;
    sub_09f8a20(pAnimControl, 0x8a0d59ee, 2, 0xf, 2);
}

// @func 0x00133af0
// Slot +0x938: Npc's (0x93d00), then the layers added by slot +0x930 and a fade of layer
// 0x388a0699.
void Infected::sub_0133af0(void* pAnimControl)
{
    sub_0093d00(this, pAnimControl);
    if (pAnimControl == NULL)
        return;
    if (UNK_AT(U8, this, 0xad9) & 2) {
        sub_09f9c90(pAnimControl, 0x18b92640);
        sub_09f9c90(pAnimControl, 0x35d63c99);
    }
    AnimLayer* pLayer = sub_09fa9e0(pAnimControl, 0x388a0699);
    if (pLayer != NULL)
        sub_09f5120(pLayer, 0.0f, 0.0f, 1);
    sub_09f9c90(pAnimControl, 0x8a0d59ee);
}

// @func 0x00133b70
// Slot +0x940: installs the animation-action controllers in the NPC's nav actions (Npc +0x610).
void Infected::sub_0133b70()
{
    Unk_NavActions* pActions = UNK_AT(Unk_NavActions*, this, 0x610);
    sub_0874a40(pActions, 0, sub_0171070());
    sub_0874a40(pActions, 1, sub_01a0860());
    sub_0874a40(pActions, 2, sub_0169ea0());
    sub_0874a40(pActions, 3, sub_0190cd0());
    sub_0874a40(pActions, 4, sub_01955f0());
    sub_0874a40(pActions, 5, sub_0192a40());
    sub_0874a40(pActions, 6, (Unk_AnimActionController*)sub_018d850());
    sub_0874a40(pActions, 0xa, sub_0159860());
    sub_0874a40(pActions, 0xb, sub_0162a40());
    sub_0874a40(pActions, 0xe, sub_01593b0());
    sub_0874a40(pActions, 0x10, sub_01971b0());
    sub_0874a40(pActions, 0x11, sub_0159800());
    sub_0874a40(pActions, 0x12, sub_01a0bc0());
    sub_0874a40(pActions, 0x14, sub_016f450());
    U8* p = (U8*)operator new(0x190);
    sub_0194ad0(p, this);
    sub_0874a40(pActions, 0x18, (Unk_AnimActionController*)(p + 0x168));
    sub_0874a40(pActions, 0x13, sub_016c1b0());
}

// @func 0x00133d00
// ConfigureDemeanor (slot +0x950) [N assert function name]: the base's (0x8681d0), then
// Npc's (0x8e9d0); on success the demeanor record (0x8ec20, 0xcf10002 when none) is copied into
// Npc +0xc50..+0xc8c.
I32 Infected::ConfigureDemeanor(bool b)
{
    sub_08681d0(this, b);
    RECON_ASSERT(sub_07dcc00(this), "pAnimControl", INFECTED_FILE, "ConfigureDemeanor", 0x178);
    I32 rc = sub_008e9d0(this, 0);
    if (rc > 0)
        return rc;
    const U8* pRec = (const U8*)sub_008ec20(this, 0, 0);
    if (pRec == NULL)
        return 0xcf10002;
    UNK_AT(U32, this, 0xc50) = UNK_AT(const U32, pRec, 0x3c);
    UNK_AT(U32, this, 0xc54) = UNK_AT(const U32, pRec, 0x48);
    UNK_AT(U32, this, 0xc58) = UNK_AT(const U32, pRec, 0x24);
    UNK_AT(U32, this, 0xc5c) = UNK_AT(const U32, pRec, 0x28);
    UNK_AT(U32, this, 0xc60) = UNK_AT(const U32, pRec, 0x3c);
    UNK_AT(float, this, 0xc64) = 0.0f;
    UNK_AT(float, this, 0xc68) = 10000.0f;
    UNK_AT(U32, this, 0xc74) = UNK_AT(const U32, pRec, 0x1c);
    UNK_AT(U32, this, 0xc78) = UNK_AT(const U32, pRec, 0x20);
    UNK_AT(U32, this, 0xc7c) = UNK_AT(const U32, pRec, 0x0c);
    UNK_AT(U32, this, 0xc80) = UNK_AT(const U32, pRec, 0x10);
    UNK_AT(U32, this, 0xc84) = UNK_AT(const U32, pRec, 0x44);
    UNK_AT(U32, this, 0xc88) = UNK_AT(const U32, pRec, 0x40);
    UNK_AT(U32, this, 0xc8c) = UNK_AT(const U32, pRec, 0x38);
    return 0;
}

// @func 0x00133e10
// Slot +0x958: the base's (0x8682e0), the injured overlay (sub_0133e60), then the overlay set from
// slot +0xd98 (sub_01359b0) when non-zero.  Returns 0.
U32 Infected::sub_0133e10()
{
    sub_08682e0(this);
    sub_0133e60();
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(this), 0x48);
    if (pOverlays != NULL) {
        U32 setId = UNK_VCALL(U32, this, 0xd98)(this);
        if (setId != 0)
            pOverlays->sub_09ee180(setId, false);
    }
    return 0;
}

// @func 0x00133e60
// Flag bit 0 from the controller +0x3e8 (slot +0x38; true when g_15761d0[0x20f]), then the
// "injured" overlay: "bad" when set, else "no-change".
void Infected::sub_0133e60()
{
    bool b = true;
    if (g_15761d0[0x20f] == 0)
        b = UNK_VCALL(bool, field_3e8, 0x38)(field_3e8);
    m_flag0 = b;
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(this), 0x48);
    if (pOverlays == NULL)
        return;
    const char* prefix = UNK_VCALL(const char*, this, 0xa80)(this);
    StringId32 id;
    if (m_flag0)
        id = sub_0108c90(prefix, "injured", "bad");
    else
        id = sub_0108c90(prefix, "injured", "no-change");
    pOverlays->sub_09ee180(id, false);
}

// @func 0x00133f10
// The overlay set from slot +0xd98 when non-zero (no references in the image).
void Infected::sub_0133f10()
{
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(this), 0x48);
    if (pOverlays == NULL)
        return;
    U32 setId = UNK_VCALL(U32, this, 0xd98)(this);
    if (setId != 0)
        pOverlays->sub_09ee180(setId, false);
}

// @func 0x00133f50
// Slot +0xad0: Npc's mask (0x94720) without bits 0, 1, 2, 5, 8, 11 and 12.
U32 Infected::sub_0133f50()
{
    return sub_0094720(this) & 0xffffe6d9;
}

// @func 0x00133f60
// Slot +0xc38: slot +0xc40 when the current level (sub_0649970) is 3, else 0.
U32 Infected::sub_0133f60()
{
    if (sub_0649970() == 3)
        return UNK_VCALL(U32, this, 0xc40)(this);
    return 0;
}

// @func 0x00133f90
// Slot +0xc40: !slot +0x6c0 and configuration bit 11 clear.
bool Infected::sub_0133f90()
{
    bool b = UNK_VCALL(bool, this, 0x6c0)(this);
    const U32* pConfig = Unk_NpcGetConfigurationC(this);
    return !b & ((((const U8*)pConfig)[1] & 8) == 0);
}

struct Unk_PolyHistory;
void sub_01aba50(Unk_PolyHistory*,const Unk_NavPoly*);

// @func 0x00134000
// Slot +0xaa8 (per-frame update [I]): the sub-updates, the +0x4504 stamp, the injured overlay when
// flag bit 0 changes, the +0x44b8 object with the current nav poly, then Npc's 0xb3000.
void Infected::sub_0134000()
{
    sub_0134110();
    UpdateStunned();
    UpdateSmokeBomb();
    sub_0134a10();
    sub_0134b30();
    sub_0134f90();

    void* pAction = UNK_VCALL(void*, UNK_AT(void*, this, 0x610), 0x60)(UNK_AT(void*, this, 0x610));
    if (UNK_VCALL(bool, pAction, 0x108)(pAction)) {
        field_44f4[4] = field_b0->m_frame;
    } else {
        Unk_AiFrame frame = UNK_VCALL(Unk_AiFrame, pAction, 0x118)(pAction);
        I32 now = field_b0->m_frame;
        if (frame.m_value == now)
            field_44f4[4] = now;
    }

    bool b = true;
    if (g_15761d0[0x20f] == 0)
        b = UNK_VCALL(bool, field_3e8, 0x38)(field_3e8);
    if (b != m_flag0)
        sub_0133e60();

    Unk_NavControl* pNav = sub_08681a0(this);
    if (pNav != NULL) {
        Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)&pNav->m_hPoly);
        if (pPoly != NULL)
            sub_01aba50((Unk_PolyHistory*)field_44b8, (const Unk_NavPoly*)pPoly);
    }
    sub_00b3000(this);
}

// @func 0x00134750
// UpdateStunned [string-evidence: assert function name].  While flag bit 11 is set and the
// current action (+0x610 slot +0x60) is neither done (slot +0x60) nor stamped this frame
// (slot +0x118): every known entity gets flags 0x88 at +0x1fe, slot +0xca8 is told about the
// player (sub_04aac00(0)) and bit 11 is cleared.
void Infected::UpdateStunned()
{
    if (!m_flag11)
        return;
    void* pAction = UNK_VCALL(void*, UNK_AT(void*, this, 0x610), 0x60)(UNK_AT(void*, this, 0x610));
    if (UNK_VCALL(bool, pAction, 0x60)(pAction))
        return;
    Unk_AiFrame frame = UNK_VCALL(Unk_AiFrame, pAction, 0x118)(pAction);
    const Clock* pClock = field_b0;
    if (frame.m_value == pClock->m_frame)
        return;

    void* pKnowledge = UNK_AT(void*, this, 0xf40);
    if (pKnowledge != NULL) {
        Unk_AiEntity* pEntity = sub_021a990(pKnowledge);
        Unk_AiEntity* pEnd = sub_021a9a0(pKnowledge);
        for (; pEntity != pEnd; pEntity = UNK_AT(Unk_AiEntity*, pEntity, 0)) {
            RECON_ASSERT(pEntity, "pEntity", INFECTED_FILE, "UpdateStunned", 0x957);
            RECON_ASSERT(sub_020aed0(pEntity), "pEntity->IsValid()", INFECTED_FILE, "UpdateStunned", 0x958);
            UNK_AT(U8, pEntity, 0x1fe) |= 0x88;
        }
    }
    Unk_ProcessHandle hPlayer = sub_04aac00(0);
    UNK_VCALL(void, this, 0xca8, Unk_ProcessHandle)(this, hPlayer);
    m_flag11 = 0;
}

// @func 0x001348a0
// UpdateSmokeBomb [string-evidence: assert function name].  Inside a smoke cloud and at least
// g_15790a0 ticks after the +0x4500 stamp: every known entity of kind != 1 gets flags 0x88 at
// +0x1fe; when there is none of kind 1, slot +0xca8 is told about the player and bit 4 of Npc
// +0xcd1 is set.
void Infected::UpdateSmokeBomb()
{
    SmokeBombList* pList = sub_07c4000();
    Locator loc = m_boundFrame.GetLocatorWs();
    Unk_Vec4 pos = loc.m_pos;
    if (!pList->sub_07c4260(pos))
        return;
    if (field_b0->m_frame - field_44f4[3] < (I32)g_15790a0.m_value)
        return;

    void* pKnowledge = UNK_AT(void*, this, 0xf40);
    if (pKnowledge != NULL) {
        Unk_AiEntity* pEntity = sub_021a990(pKnowledge);
        Unk_AiEntity* pEnd = sub_021a9a0(pKnowledge);
        if (pEntity != pEnd) {
            bool bNoKind1 = true;
            do {
                RECON_ASSERT(pEntity, "pEntity", INFECTED_FILE, "UpdateSmokeBomb", 0x924);
                RECON_ASSERT(sub_020aed0(pEntity), "pEntity->IsValid()", INFECTED_FILE, "UpdateSmokeBomb", 0x925);
                if (pEntity->field_48 == 1)
                    bNoKind1 = false;
                else
                    UNK_AT(U8, pEntity, 0x1fe) |= 0x88;
                pEntity = UNK_AT(Unk_AiEntity*, pEntity, 0);
            } while (pEntity != pEnd);
            if (!bNoKind1)
                return;
        }
    }
    Unk_ProcessHandle hPlayer = sub_04aac00(0);
    UNK_VCALL(void, this, 0xca8, Unk_ProcessHandle)(this, hPlayer);
    UNK_AT(U8, this, 0xcd1) |= 0x10;
}

// @func 0x00134a10
// With infected params +0x9b: timed setting 0xd2f289f7 (byte g_15f5110 +0x58 := 1, priority
// 100, 30 ticks, blend 1.0) and nav control +0x38 := 1; otherwise nav control +0x38 := +0x44c8.
void Infected::sub_0134a10()
{
    if (UNK_AT(U8, sub_0133640(this), 0x9b) != 0) {
        U8* pSetting = g_15f5110 + 0x58;
        U8 def = 0;
        sub_0bcb980(pSetting, &def);
        U8 value = 1;
        I32 duration = 30;
        sub_0bca420(0xd2f289f7, pSetting, &value, 100, &duration, 1.0f);
        sub_08681a0(this)->field_38 = 1;
    } else {
        Unk_NavControl* pNav = sub_08681a0(this);
        pNav->field_38 = field_44c8;
    }
}

// ---------------------------------------------------------------------------
// 0x139970..0x139d3f: type factory, downcasts, destructors, small slot overrides, static init.
// ---------------------------------------------------------------------------

// @func 0x00139970 sym=_ZL16Infected_FactoryPvS_
// Name: DB 'Infected::$TypeFactory' [string-evidence: type record].  Npc's constructor (0x95c20),
// the image's Infected vtable, then the members the constructor clears.  Written out because the
// class here derives from Character (see the header).
static void* Infected_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(0x4540);
    sub_0095c20((Character*)b);
    Infected* p = (Infected*)b;
    *(void**)p = &vt_1487fc0[2];
    p->field_44b0 = 0;
    p->field_44b4 = 0;
    p->field_44d4 = 0;
    p->field_44e0 = 0;
    p->field_44e8 = 0;
    for (int i = 0; i < 8; i++)
        p->field_44f4[i] = 0;
    p->field_44f4[8] = 0;
    return p;
}

// @func 0x00139a00
// Checked downcast: pProcess when its type is (derived from) "Infected", else NULL.  Two copies
// (0x139a00, 0x139a40); callers 0x1bcdb0 and is-ambushing? (0x5cd5d0).  INFERRED: the second
// copy is the const overload.
Character* sub_0139a00(Process* pProcess)
{
    Character* pResult = NULL;
    if (pProcess != NULL && Unk_TypeRecordIsA(pProcess->field_38, &g_15790d0))
        pResult = (Character*)pProcess;
    return pResult;
}

// @func 0x00139a40
// Second copy of the downcast (caller 0x1b6c70).
const Character* sub_0139a40(const Process* pProcess)
{
    const Character* pResult = NULL;
    if (pProcess != NULL && Unk_TypeRecordIsA(pProcess->field_38, &g_15790d0))
        pResult = (const Character*)pProcess;
    return pResult;
}

// @func 0x00139a80
// Name: DB 'Infected::~Infected' [string-evidence]: tail call of Npc's destructor (0x964c0).
void sub_0139a80(Infected* p)
{
    sub_00964c0(p);
}

// @func 0x00139a90
// Name: DB 'Infected::~Infected [deleting]' [string-evidence].
void sub_0139a90(Infected* p)
{
    sub_00964c0(p);
    operator delete(p);
}

// @func 0x00139ab0
// Slot +0x430: Npc's 0xc3c00 when flag bit 12 is set, else false.
bool Infected::sub_0139ab0()
{
    if (!m_flag12)
        return false;
    return sub_00c3c00(this);
}

// @func 0x00139ad0
// Slot +0x970: 1.
U32 Infected::sub_0139ad0()
{
    return 1;
}

// @func 0x00139ae0
// Slot +0x978: 1.
U32 Infected::sub_0139ae0()
{
    return 1;
}

// @func 0x00139af0
// Slot +0xb00: 2.
U32 Infected::sub_0139af0()
{
    return 2;
}

// @func 0x00139b00
// Slot +0xbf8: 0.
U32 Infected::sub_0139b00()
{
    return 0;
}

// @func 0x00139b10
// Slot +0xd20: true.
bool Infected::sub_0139b10()
{
    return true;
}

// @func 0x00139b20
// Slot +0xe70: set flag bit 12.
void Infected::sub_0139b20(bool b)
{
    m_flag12 = b;
}

// @func 0x00139b40
// Slot +0xe78: set flag bit 3.
void Infected::sub_0139b40(bool b)
{
    m_flag3 = b;
}

// @func 0x00139b60
// Slot +0xe80: flag bit 3.
bool Infected::sub_0139b60()
{
    return m_flag3;
}

// @func 0x00139b70
// Slot +0xe88: set flag bit 4.
void Infected::sub_0139b70(bool b)
{
    m_flag4 = b;
}

// @func 0x00139b90
// Slot +0xe90: flag bit 4.
bool Infected::sub_0139b90()
{
    return m_flag4;
}

// @func 0x00139ba0
// Slot +0xe98: set flag bit 5.
void Infected::sub_0139ba0(bool b)
{
    m_flag5 = b;
}

// @func 0x00139bc0
// Slot +0xea0: true when flag bit 5 is set, else infected params +0xb4 (GetParams inlined).
bool Infected::sub_0139bc0()
{
    if (m_flag5)
        return true;
    return UNK_AT(U8, sub_0133640(this), 0xb4) != 0;
}

// @func 0x00139c70 sym=_GLOBAL__sub_I_infected.cpp
// Static initialiser: the nine constants above, then type "Infected" (parent "Npc", 0xc0000).
static void RegisterTypes()
{
    StringId32 id = StringToStringId("Infected", true);
    sub_0beb8e0(&g_15790d0, (void*)"Infected", id, Infected_Factory, 0xc0000,
                StringToStringId("Npc", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15790d0, g_1520448);
}
static struct Unk_Init165 { Unk_Init165() { RegisterTypes(); } } s_init165;

#include "unk/ai-infected.h"
using namespace Infected165;


// @func 0x001352f0
bool sub_01352f0(Unk_Npc* n)
{
    // Q14: both tests are evaluated and or-ed, without a branch (0x135301..0x135310).
    I32 now=tick(n);
    bool deadline=at<I32>(n,0x44f8)!=none;
    return now<at<I32>(n,0x44f4)||deadline;
}


// @func 0x001352a0
void sub_01352a0(Unk_Npc* n)
{
    sub_00bc1a0(n);
    if(sub_01352f0(n))sub_004a380(sub_004abc0(),at<U32>(n,0xa8));
}


// @func 0x00135320
bool sub_0135320(Character* n)
{
    if(auto state=sub_00a07b0(n)){
        auto value=at<U32>(state,0x78);
        if(value==0xc23f2bb4||value==0xeb7183b8||value==0x2ee6fa71)return false;
    }
    return sub_021de90(at<void*>(n,0xf40))->sub_01ffbd0()>0;
}


// @func 0x00135370
bool sub_0135370(Character* n)
{
    auto state=sub_00a07b0(n);
    if(state&&at<U32>(state,0x78)==0x19aab09d)return false;
    auto& deadline=at<I32>(n,0x44b0);
    if(!sub_00a0880(n)){
        deadline=none;
        return false;
    }
    if(deadline==none)deadline=tick(n)+I32(at<float>(params(n),0xa8)*300);
    return tick(n)>deadline;
}


// @func 0x00135600
bool sub_0135600(Unk_Npc* n)
{
    const Clock* clock=at<Clock*>(n,0xb0);
    return at<I32>(n,0x44b4)>clock->m_frame;
}


// @func 0x00135620
bool sub_0135620(Character* n,U32 message)
{
    auto actor=(Process*)n;
    auto ctrl=sub_00ac0e0(actor);
    if(!ctrl)return false;
    Unk_Event event;
    sub_00134e0(&event,message,actor?actor->m_pHandle:nullptr,actor?actor->field_8c:0);
    slot<void>(ctrl,0x50,n,&event);
    bool yes=event.m_response.m_type&&U8(event.m_response.m_value);
    sub_0a72680(&event);
    return yes;
}


// @func 0x00135870
bool sub_0135870(Unk_Npc* n){return sub_01352f0(n)&&tick(n)>=at<I32>(n,0x44f8);}


// @func 0x001359b0
U32 sub_01359b0(Unk_Npc* n){return setId(n,"melee-attacks","no-change");}


// @func 0x001359e0
void sub_01359e0(Character* n,void* out)
{
    sub_009f080(n,out);
    if(!slot<bool>(n,0x6c0))at<U32>(out,8)=0x2d591c30;
}


// @func 0x00135b60
bool sub_0135b60(Character* n,const char* mode)
{
    auto layers=overlays(n);
    return layers&&layers->IsOverlaySet(setId(n,"perform",mode));
}


// @func 0x00135bc0
void sub_0135bc0(Unk_Npc* n,const char* mode)
{
    if(auto layers=overlays(n))layers->sub_09ee180(setId(n,"perform",mode),false);
}


// @func 0x00135c20
void sub_0135c20(Unk_Npc* n,const char* mode)
{
    if(auto layers=overlays(n))layers->sub_09ee180(setId(n,"sleep",mode),false);
}


// @func 0x00135c80
// Q14: the slot result is taken first and tested after the flag (the original tests the flag first).
bool sub_0135c80(Unk_Npc* n){void* p=slot<void*>(n,0x7f8);return g_15790c8||p;}


// @func 0x00135cb0
const I32* sub_0135cb0(Unk_Npc*,I32* count)
{
    static const I32 entries[]={13,14,15,16,17};
    *count=5;
    return entries;
}


// @func 0x00135cc0
float sub_0135cc0(Unk_Npc* n,U32 id)
{
    auto cfg=g_15198f8.sub_0072830();
    float scale=cfg?at<float>(cfg,0x78):1;
    return scale*sub_00a1200(n,id);
}


// @func 0x00135de0
void sub_0135de0(Unk_Npc* n,void* p,Unk_ProcessHandleRec* rec,U32 id,bool silent)
{
    sub_00a1c20(n,p,rec,id,silent);
    at<I32>(n,0x4508)=tick(n);
}


// @func 0x001363f0
bool sub_01363f0(Unk_Npc* n,void* src)
{
    if(slot<bool>(n,0xce0))return false;
    auto target=slot<void*>(src,0x20);
    auto owner=slot<void*>(target,8);
    if(!owner)return false;
    if(at<U8>(owner,0x178)==sub_0062a90()&&slot<bool>(n,0xea0))return false;
    auto rule=at<I32>(params(n),0xb0);
    return (rule==2||(rule==1&&sub_0135600(n)))&&!at<U8>(target,0x4e);
}


// @func 0x00136b50
bool sub_0136b50(Character* n){return sub_0135620(n,0xf664a5bb);}

// @func 0x00136bf0
bool sub_0136bf0(Character* n){return sub_0135620(n,0x2871dfd1);}

// @func 0x00136c90
bool sub_0136c90(Character* n){return sub_0135620(n,0x6c256e5e);}


// @func 0x00136d30
bool sub_0136d30(Unk_Npc* n)
{
    auto stamp=at<I32>(n,0x4500);
    return stamp!=none&&tick(n)<stamp+I32(g_1579090.m_value);
}


// @func 0x001371d0
bool sub_01371d0(Unk_AiEntity* target){return target&&at<U32>(target,0x48)-1<2;}

// @func 0x001371f0
void sub_01371f0(Unk_Npc* n){at<I32>(n,0x44b4)=tick(n)+150;}

// @func 0x00137210
void sub_0137210(Unk_Npc* n){at<I32>(n,0x44f4)=at<I32>(n,0x44f8)=none;}

// @func 0x00137310
void sub_0137310(Unk_Npc* n,bool active){at<I32>(n,0x44fc)=active?tick(n):none;}

// @func 0x001373f0
bool sub_01373f0(Unk_Npc* n,const I32* interval){return tick(n)-at<I32>(n,0xc90)<*interval;}


// @func 0x00137700
float sub_0137700(Unk_Npc* n)
{
    auto ws=at<BoundFrame>(n,0xd0).GetLocatorWs();
    Locator loc;
    ((void(*)(Locator*,Unk_Npc*))at<void**>(n,0)[0x7f0/8])(&loc,n);
    return __builtin_fabsf(loc.m_pos.m[1]-ws.m_pos.m[1]);
}


// @func 0x00137cf0
bool sub_0137cf0(Unk_Npc* n,const Unk_NavPoly* poly)
{
    return sub_01abba0(at<Unk_PolyHistory*>(n,0x44b8),poly);
}


// @func 0x00137fb0
bool sub_0137fb0(Unk_Npc* n){return !(at<U8>(n,0x452c)&6)&&tick(n)>at<I32>(n,0x44d4);}


// @func 0x00137fd0
bool sub_0137fd0(Unk_Npc* n,U32 a,U32 b)
{
    if(at<U8>(n,0x452c)&6)return false;
    if(a&&b){
        at<U32>(n,0x44cc)=a;
        at<U32>(n,0x44d0)=b;
    }
    auto ctrl=slot<void*>(at<void*>(n,0x610),0x30);
    bool result=slot<bool>(ctrl,0x1f8,at<U32>(n,0x44cc),at<U32>(n,0x44d0));
    at<U8>(n,0x452c)=(at<U8>(n,0x452c)&~2)|(result<<1);
    at<I32>(n,0x44d4)=tick(n);
    return result;
}


// @func 0x001382a0
void sub_01382a0(Unk_Npc*){}


// @func 0x00139010
bool sub_0139010(Unk_Npc* n,U32 signal,U32 type,Unk_ProcessHandleRec* rec,U32 id,float delay)
{
    if(sub_01352f0(n))return false;
    float duration=at<float>(params(n),0xfc);
    duration+=at<float>(params(n),0x100);
    sub_01073e0((Process*)n,signal,delay,duration);
    at<Unk_ProcessHandleRec*>(n,0x44e0)=rec;
    at<U32>(n,0x44e8)=id;
    at<U32>(n,0x44f0)=type;
    at<I32>(n,0x44f8)=tick(n)+I32(300*delay);
    at<I32>(n,0x44f4)=at<I32>(n,0x44f8)+I32(300*duration);
    return sub_01352f0(n);
}


// @func 0x00139210
bool sub_0139210(Unk_Npc* n,Unk_ProcessHandle target)
{
    sub_0139010(n,0x81dc7b7e,0xd5078efe,at<Unk_ProcessHandleRec*>(&target,0),at<U32>(&target,8),0);
    return true;
}


// @func 0x001354a0
bool sub_01354a0(Character* n)
{
    auto cfg=params(n);
    if(sub_00a11b0(n))return true;
    auto mode=at<I32>(cfg,0xb0);
    if(!mode||(mode==1&&!sub_0135600((Unk_Npc*)n)))return true;
    return sub_0135620(n,0x3b6cde52);
}


// @func 0x001356c0
bool sub_01356c0(Character* n,Process* target)
{
    if(!target||(at<U8>(target,0x144)&2))return false;
    auto p=(Process*)n;
    if(slot<bool>(n,0x6c0)||slot<bool>(n,0x9c0)||sub_0870fc0(p)||sub_00a0ca0(n)||slot<bool>(n,0xa58))return false;
    if(slot<bool>(at<void*>(at<void*>(at<void*>(n,0x610),8),0x18),0x60))return false;
    auto state=slot<void*>(at<void*>(n,0x610),0x68);
    if(slot<bool>(state,0x60))return false;
    U64 stamp;
    ((void(*)(U64*,void*))at<void**>(state,0)[0x118/8])(&stamp,state);
    const Clock* clock=at<Clock*>(n,0xb0);
    if(I32(stamp)==clock->m_frame)return false;
    auto entity=sub_00bab90(n,{target->m_pHandle,target->field_8c});
    if(!entity)return false;
    auto pos=at<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    if(sub_020fb20(entity,&pos)!=-1||sub_0135870((Unk_Npc*)n))return false;
    auto current=sub_00a07b0(n);
    return !current||slot<bool>(current,0x58,target);
}


// @func 0x001358a0
I32 sub_01358a0(Character* n)
{
    if(!slot<bool>(n,0x848)||slot<bool>(n,0x9c0)||sub_0872970((Unk_NavCharacter*)n)||sub_0135870((Unk_Npc*)n))return 0;
    if(slot<bool>(n,0x6c0)){
        if(sub_0a7f180((Process*)n,0xea3f5816)){
            U64 duration;
            ((void(*)(U64*,void*))at<void**>(n,0)[0xb0/8])(&duration,n);
            if(I32(duration)>600)return 0;
        }
        return !sub_07c0330(n);
    }
    if(!sub_0870fc0((Process*)n))return 1;
    auto ctrl=sub_0190750(at<void*>(n,0x610),24);
    return 2-((at<U32>(ctrl,0xc0)>>19)&1);
}


// @func 0x00135a10
I32 sub_0135a10(Character* n){return at<U32>(params(n),0xc8)?2:0;}

// @func 0x00135ac0
U32 sub_0135ac0(Character* n){return at<U32>(params(n),0x148);}

// @func 0x00135d10
float sub_0135d10(Character* n,U32 kind)
{
    auto cfg=params(n);
    switch(kind){
    case 1:return 1;
    case 2:return at<float>(cfg,0x28);
    case 3:return at<float>(cfg,0x2c);
    default:return 0;
    }
}


// @func 0x00136230
bool sub_0136230(Character* n){return at<bool>(params(n),0x9d);}


// @func 0x00137230
const char* sub_0137230(Character* n)
{
    ScopedTempAllocator temp("",0,"");
    int count=slot<int>(n,0x8e8);
    auto names=new const char*[count];
    U32 used=0;
    for(int i=0;i<count;i++){
        auto item=slot<U8*>(n,0x8f0)+0x18*i;
        if(!at<U32>(item,8))continue;
        auto name=at<const char*>(at<void*>(item,0),0x30);
        if(name&&*name)names[used++]=name;
    }
    return used?names[sub_0c6f800()%used]:nullptr;
}


// @func 0x00137330
float sub_0137330(Unk_Npc* n)
{
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(n,0xc98),at<U32>(n,0xca0));
    if(p){
        auto magnet=(Unk_05afd30*)((U8*)p+at<I64>(n,0xca8));
        if(magnet){
            auto result=sub_05b12c0(magnet,(Process*)n);
            if(U8(result.valid))return result.distance;
        }
    }
    return -1;
}


// @func 0x00138050
bool sub_0138050(Unk_Npc* n,float low,float high)
{
    auto& flags=at<U16>(n,0x452c);
    if(!(flags&6))return false;
    auto ctrl=slot<void*>(at<void*>(n,0x610),0x30);
    bool result=slot<bool>(ctrl,0x200,at<U32>(n,0x44cc));
    flags&=~2;
    at<I32>(n,0x44d4)=tick(n)+I32(sub_0104ae0(low,high)*300);
    if(flags&4){
        flags&=~4;
        at<U32>(n,0x44cc)=at<U32>(n,0x44d8);
        at<U32>(n,0x44d0)=at<U32>(n,0x44dc);
    }
    return result;
}


// @func 0x00139720
float sub_0139720(Character* n)
{
    auto cfg=params(n);
    return at<float>(cfg,g_15198f8.sub_00727f0()==3||g_15198f8.sub_00727f0()==4?0x70:0x68);
}


// @func 0x001397f0
float sub_01397f0(Character* n)
{
    auto cfg=params(n);
    return at<float>(cfg,g_15198f8.sub_00727f0()==3||g_15198f8.sub_00727f0()==4?0x74:0x6c);
}


// @func 0x001398c0
I32 sub_01398c0(Character* n,I32 mode,const V* point)
{
    auto elapsed=tick(n)-at<I32>(n,0x4500);
    auto threshold=I32(g_15790a0.m_value);
    V pos=*point;
    bool smoke=sub_021c6b0(at<void*>(n,0xf40),&pos);
    if(!smoke){
        auto list=sub_07c4000();
        pos=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        smoke=list->sub_07c4260(pos);
    }
    return smoke&&elapsed>=threshold?3:mode;
}


// @func 0x00135f30
bool sub_0135f30(Character* n,Unk_ProcessHandle handle,void* position,I32 kind)
{
    Unk_AiInferredStimulus event;
    event.field_70=event.field_10=handle;
    at<U8>(&event,0x81)=at<U8>(&event,0x82)=0;
    event.field_20=kind;
    event.field_24=tick(n);
    event.field_28=1;
    event.field_2c=tick(n);
    event.field_30=*(V*)position;
    event.field_40.m=_mm_setzero_ps();
    event.field_50=event.field_54=event.field_58=event.field_5c=tick(n);
    event.field_60=2;
    sub_021aeb0(at<void*>(n,0xf40),&event);
    return true;
}


// @func 0x00135e10
void Infected::sub_0135e10(Unk_ProcessHandle target)
{
    auto rec=at<Unk_ProcessHandleRec*>(&target,0);
    U32 id=at<U32>(&target,8);
    if(!rec||!id||!rec->m_pProcess||rec->m_pProcess->field_8c!=id)return;
    V pos=at<BoundFrame>(this,0xd0).GetLocatorWs().m_pos;
    sub_0135f30(this,target,&pos,1);
}


// @func 0x00136010
void sub_0136010(Character* n,Process* other)
{
    if(!other||!g_1645f10.sub_07ce550(at<U8>(n,0x178),at<U8>(other,0x178)))return;
    if(sub_0649970()!=3&&sub_0095be0(other)&&(at<U8>(other,0x494)&2))return;
    Locator loc=at<BoundFrame>(other,0xd0).GetLocatorWs();
    V position=loc.m_pos;
    sub_01d0bb0(0x760e442c,&position,other,I32(slot<U8>(other,0x6a8)),1);
    at<I32>(n,0x4500)=tick(n);
}


// @func 0x001360d0
bool sub_01360d0(Character* n)
{
    alignas(16) U8 key[0x30]={};
    at<U32>(key,0)=0x9c4fb3b0;
    key[0x20]=key[0x21]=1;
    bool enabled=at<U8>(params(n),0x99);
    bool missing=false;
    if(slot<void*>(n,0x788))missing=!slot<Dismemberment*>(n,0x788)->sub_01ad0a0((Unk_DmLimbKey*)key);
    if(enabled&&!missing)return false;
    auto info=at<void*>(n,0x1040);
    RECON_ASSERT(info,"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
    return at<U8>(info,0xb8);
}


// @func 0x001362d0
bool sub_01362d0(Unk_Npc* n,void* source)
{
    if(!source)return false;
    auto stimulus=slot<void*>(source,0x20);
    auto p=slot<Process*>(stimulus,8);
    if(!p)return false;
    if(at<U8>(p,0x178)==sub_0062a90()&&Unk_TypeRecordIsA(p->field_38,g_156feb0)){
        if(auto ctrl=at<void*>(p,0x610)){
            auto state=at<void*>(at<void*>(ctrl,8),0x78);
            if(state&&slot<bool>(state,0xb8))return false;
        }
    }
    if(slot<U32>(stimulus,0)==0xdf63802c)return sub_01363f0(n,source);
    if(slot<U32>(stimulus,0)==0x438e9ef3)return sub_0136530(n,source);
    if(slot<U32>(stimulus,0)==0x0ba58764)return sub_0136980(n,source);
    return false;
}


// Age of the entity's +0x28 stamp.  The stamp copy sits above the caller's locals in 0x136d60
// (an inlined helper's slot) [V rbp-0x30].
static inline Unk_AiFrame Unk_EntityStampAge(Unk_AiEntity* entity)
{
    return sub_020c9f0(entity,at<Unk_AiFrame>(entity,0x28));
}

// @func 0x00136d60
Unk_AiEntity* sub_0136d60(Unk_Npc* n)
{
    AiThreatGroup group;
    group.sub_01ffa00();
    Unk_AiEntity* best=nullptr;
    I32 minAge=3000000;
    sub_021e600(at<void*>(n,0xf40),&group);
    for(U32 i=0;i<group.sub_01ffbd0();i++){
        if(auto entity=group.GetThreat(i)){
            Unk_AiFrame age=Unk_EntityStampAge(entity);
            if(age.m_value<minAge){
                best=entity;
                minAge=age.m_value;
            }
        }
    }
    sub_021eef0(at<void*>(n,0xf40),&group);
    for(U32 i=0;i<group.sub_01ffbd0();i++){
        if(auto entity=group.GetThreat(i)){
            Unk_AiFrame age=Unk_EntityStampAge(entity);
            if(age.m_value<minAge){
                best=entity;
                minAge=age.m_value;
            }
        }
    }
    return best;
}


// @func 0x00137bf0
bool sub_0137bf0(Character* n,const V* ws,V* out,float inner,float radius)
{
    if(!out)return false;
    auto space=at<BoundFrame>(n,0xd0).GetParentSpace();
    V pos(UnkQ_InvRotate(space->m_rot.m,ws->m-space->m_pos.m));
    auto history=at<Unk_PolyHistory*>(n,0x44b8);
    auto source=sub_08693c0((Unk_NavCharacter*)n);
    if(auto poly=sub_01abc40(history,&pos,source,inner,radius)){
        *out=sub_0885150(poly);
        return true;
    }
    sub_01aba20(at<Unk_PolyHistory*>(n,0x44b8));
    return false;
}


// @func 0x00137d00
void sub_0137d00(Character*,const Locator* loc,Locator* points)
{
    auto q=loc->m_rot.m;
    // Build the two matrix axes before scaling. The fourth lane repeats y.
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto zero=_mm_setzero_ps();
    auto side=_mm_unpackhi_ps(_mm_unpackhi_ps(zero-(y*y+z*z),x*z-w*y),x*y+w*z);
    auto front=_mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y,zero-(x*x+y*y)),y*z-w*x);
    auto scale=_mm_set1_ps(2.5f);
    auto offset=(side+side+_mm_setr_ps(1,0,0,0))*scale;
    auto center=loc->m_pos.m+(front+front+_mm_setr_ps(0,0,1,0))*scale;
    points[0].m_pos=loc->m_pos;
    points[0].m_rot.m=center-offset;
    points[1].m_pos.m=points[1].m_rot.m=center+offset;
}


// @func 0x00138110
bool sub_0138110(Unk_Npc* n,U32 id)
{
    auto& flags=at<U16>(n,0x452c);
    if(flags&4)return false;
    if((flags&6)&&sub_0138050(n,0,0)){
        at<U32>(n,0x44d8)=at<U32>(n,0x44cc);
        at<U32>(n,0x44dc)=at<U32>(n,0x44d0);
    }
    bool ok=sub_0137fd0(n,0x72ac6972,id);
    flags=(flags&~4)|(ok?4:0);
    if(!ok){
        at<U32>(n,0x44cc)=at<U32>(n,0x44d8);
        at<U32>(n,0x44d0)=at<U32>(n,0x44dc);
    }
    return ok;
}


// @func 0x00139670
void sub_0139670(Character* n,const Unk_NetAttack* attack,I32 index,bool show)
{
    OnPiecewiseHealthDepleted(n,attack,index,show);
    auto part=slot<U8*>(n,0x8f0)+index*24;
    if(!at<void*>(part,0))return;
    for(U32 i=0;i<slot<U32>(n,0x8e8);i++){
        auto item=at<void*>(slot<U8*>(n,0x8f0),i*24);
        if(sub_003b240(at<Unk_NetArmorDef*>(part,0),at<U32>(item,0x1c))){
            at<I32>(n,0xc94)=tick(n);
            return;
        }
    }
}


// @func 0x00136530
bool sub_0136530(Unk_Npc* n,void* source)
{
    auto s=slot<void*>(source,0x20);
    auto owner=slot<void*>(s,8);
    if(!owner)return false;
    U32 kind=at<U32>(s,0x5c);
    if(kind-5>=3){
        if(kind-9<2)return false;
        if(at<U8>(owner,0x178)==sub_0062a90()&&slot<bool>(n,0xea0))return false;
    }
    if(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(s,0x40),at<U32>(s,0x48))==(Process*)n)return false;
    auto& frame=at<BoundFrame>(n,0xd0);
    auto parent=frame.GetParentSpace();
    V point(parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,at<V>(s,0x10).m));
    int mode=sub_01398c0((Character*)n,at<I32>(source,0xac),&point);
    if(kind==2){
        if((at<U8>(n,0x452c)&0x80)||(owner==n&&at<U32>(s,0x58)==0x70bb9931))return false;
        Vec delta=point.m-frame.GetLocatorWs().m_pos.m;
        Vec sq=UnkV_Dot3(delta,delta);
        float radius=sub_0139720((Character*)n);
        if(radius*radius>sq[0]){
            auto dir=delta/_mm_sqrt_ps(sq);
            auto back=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,-1,0));
            if(UnkV_Dot3(back,dir)[0]>cosf(sub_01397f0((Character*)n)*0.5f*0.017453292f))return false;
        }
    }else if(kind==4){
        if(mode!=1||g_15198f8.sub_00727f0()==1||g_15198f8.sub_00727f0()==2||!sub_0137410(n,&point))return false;
    }
    return sub_01d1560((Character*)n,&point,at<U32>(s,0x58),mode,at<float>(s,0x54));
}

// @func 0x00136980
bool sub_0136980(Unk_Npc* n,void* source)
{
    auto s=slot<void*>(source,0x20);
    auto owner=slot<void*>(s,8);
    if(!owner)return false;
    if(at<U8>(owner,0x178)==sub_0062a90()&&slot<bool>(n,0xea0))return false;
    if(tick(n)-at<I32>(s,0x58)>I32(g_1579098.m_value))return false;
    if(sub_07c4000()->sub_07c4260(at<V>(s,0x30)))return false;
    if(!at<U8>(s,0x81)&&at<U8>(owner,0x178)==sub_0062a70()){
        Vec delta=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m;
        float radius=at<float>(params(n),0xac);
        if(UnkV_Dot3(delta,delta)[0]>radius*radius)return false;
    }
    return true;
}

// @func 0x00136ea0
Unk_AiEntity* sub_0136ea0(Unk_Npc* n,bool useThreat)
{
    auto current=sub_009c740((Character*)n);
    auto threat=sub_0136d60(n);
    bool c=current&&!(at<U8>(current,0x1fe)&8), t=threat&&useThreat&&!(at<U8>(threat,0x1fe)&8);
    auto age=[](Unk_AiEntity* e){return sub_020c9f0(e,at<Unk_AiFrame>(e,0x28)).m_value;};
    auto chosen=c&&(!t||age(current)<age(threat))?current:t?threat:nullptr;
    if(!chosen)return nullptr;
    bool group=chosen==threat;
    if(auto knowledge=at<void*>(n,0xf40)){
        auto e=sub_021a990(knowledge);
        auto end=sub_021a9a0(knowledge);
        for(;e!=end;e=at<Unk_AiEntity*>(e,0)){
            RECON_ASSERT(e,"pEntity",INFECTED_FILE,"UpdateCurrentEntity",0x44e);
            RECON_ASSERT(sub_020aed0(e),"pEntity->IsValid()",INFECTED_FILE,"UpdateCurrentEntity",0x44f);
            if(!(at<U8>(e,0x1fe)&8)&&(group||sub_01371d0(e))&&age(chosen)<age(e))at<U8>(e,0x1fe)|=0x88;
        }
    }
    at<U8>(n,0x452c)=(at<U8>(n,0x452c)&~64)|(group<<6);
    at<U8>(chosen,0x1fe)=(at<U8>(chosen,0x1fe)&~0x80)|(!group<<7);
    return chosen;
}

// @func 0x00137410
bool sub_0137410(Unk_Npc* n,const V* goal)
{
    auto cfg=params(n);
    Locator eye;
    ((void(*)(Locator*,Unk_Npc*))at<void**>(n,0)[0x7f0/8])(&eye,n);
    float height=sub_0137700(n);
    auto inside=[&](int off){
        Unk_Cylinder cylinder{eye.m_pos,__builtin_fabsf(at<float>(cfg,off)),height};
        return sub_0c6f100(cylinder,*goal);
    };
    if(!inside(0x7c))return false;
    if(inside(0x78))return true;
    auto delta=goal->m-eye.m_pos.m;
    auto dir=delta/_mm_sqrt_ps(UnkV_Dot3(delta,delta));
    auto facing=UnkQ_Rotate(at<BoundFrame>(n,0xd0).GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    return UnkV_Dot3(facing,dir)[0]>=cosf(at<float>(cfg,0x80)*0.5f*0.017453292f);
}

// @func 0x00137de0
U32 sub_0137de0(Character* n,const V* pos,U32 type,Unk_ActionPack** out,U32 max,float radius)
{
    auto nav=sub_08681a0(n);
    if(!nav)return 0;
    auto adjusted=nav->sub_089f320(*pos);
    Vec delta=adjusted.m-pos->m;
    radius+=__builtin_sqrtf(UnkV_Dot3(delta,delta)[0]);
    float previous=at<float>(nav,0x18),size=at<float>(nav,0x24);
    nav->SetPathYThreshold(radius);
    U32 count=nav->sub_089f550(adjusted,type,out,max,radius);
    nav->SetPathYThreshold(previous);
    auto zone=sub_00b8630(n);
    if(at<float>(zone,0x80)<__FLT_MAX__)
        for(U32 i=0;i<count&&out[i];){
            V point=sub_0878610(out[i],V(_mm_set1_ps(size)));
            if(inZone119(zone,&point,nullptr,0.5f))++i;
            else if(--count)out[i]=out[count];
        }
    return count;
}


// @func 0x00134b30
void Infected::sub_0134b30()
{
    auto& start=at<I32>(this,0x44f4);
    auto& end=at<I32>(this,0x44f8);
    if(tick(this)<start||end!=none){
        if(tick(this)<end)return;
        if(auto action=slot<Process*>(this,0x7f8))
            if(sub_05d51e0(action)==this||(sub_05d4110(action)[0x18]&64))return;
        auto controller=at<void*>(at<void*>(at<void*>(this,0x610),8),0x18);
        if(controller&&slot<bool>(controller,0x60))
            if(auto state=slot<void*>(controller,0xe0))slot<void>(state,0x10);
        return;
    }
    if(start!=none)start=end=none;
    V pos=sub_07dcbe0(this);
    if(!sub_004ace0(&pos))return;
    static const U32 joints[]={0xf273a70c,0xc00a46f7,0x81dc7b7e,0xb42df599};
    for(U32 joint:joints){
        I32 index=sub_07e00e0(this,joint);
        V point=sub_09f6a80(sub_09f88d0(sub_07dcc00(this)),index)->m_pos;
        point.m[3]=0.25f;
        auto flame=sub_004aab0(sub_004abc0(),&point);
        if(!flame||!sub_0c743f0(sub_0049db0(flame),point))continue;
        auto& stamp=at<I32>(this,0x4514);
        if(stamp==none)stamp=tick(this);
        else if(tick(this)-stamp>=I32(g_157909c.m_value)){
            stamp=none;
            auto& expiry=at<I32>(flame,0x64);
            int cap=tick(this)+I32(g_1579094.m_value);
            if(expiry>cap)expiry=cap;
            sub_0139010((Unk_Npc*)this,joint,0,at<Unk_ProcessHandleRec*>(flame,0x70),
                at<U32>(flame,0x78),at<float>(params(this),0xf8));
        }
        break;
    }
}

// @func 0x00134f90
void Infected::sub_0134f90()
{
    if(!(at<U8>(this,0x452d)&4))return;
    auto draw=sub_07e0050(this);
    V pos=draw?at<V>(sub_0acf4e0(draw),0):at<BoundFrame>(this,0xd0).GetLocatorWs().m_pos;
    float sum=0;
    for(auto& light:g_15f3600){
        if(!at<U8>(&light,0x52))continue;
        auto luminance=UnkV_Dot3(at<V>(&light,0x20).m,_mm_setr_ps(.30f,.59f,.11f,0))[0];
        auto delta=pos.m-at<V>(&light,0).m;
        float dist=__builtin_sqrtf(UnkV_Dot3(delta,delta)[0]);
        float weight=1-__builtin_fminf(1,dist/(at<float>(&light,0x3c)+.0001f));
        float angle=__builtin_acosf(UnkV_Dot3(at<V>(&light,0x10).m,delta/_mm_set1_ps(dist+.0001f))[0]);
        float inner=at<float>(&light,0x38)*.5f*.017453292f;
        float outer=at<float>(&light,0x34)*.5f*.017453292f;
        if(angle<inner)sum+=weight*luminance;
        else if(angle<outer)sum+=weight*luminance*(1-(angle-inner)/(outer-inner));
    }
    float dt=GetProcessDeltaTime();
    auto& value=at<float>(this,0x4518);
    auto& elapsed=at<float>(this,0x4528);
    if(sum>0){
        elapsed=0;
        value=__builtin_fminf(1,value+sum*dt);
    }else{
        elapsed+=dt;
        if(elapsed>at<float>(this,0x4524))value=__builtin_fmaxf(0,value-dt*at<float>(this,0x4520));
    }
    sub_07e4080(this,3,2,value);
}


// @func 0x00134110
void Infected::sub_0134110()
{
    float rangeSq=at<float>(params(this),0x88);
    auto controller=at<void*>(at<void*>(at<void*>(this,0x610),8),0x18);
    if(controller&&slot<bool>(slot<void*>(controller,0xe8),0x38))
        rangeSq=at<float>(params(this),0x8c);
    auto origin=at<BoundFrame>(this,0xd0).GetLocatorWs().m_pos;
    auto near=[&](V point){
        auto delta=point.m-origin.m;
        return rangeSq>UnkV_Dot3(delta,delta)[0];
    };
    if(sub_0649970()==3){
        Unk_NpcManagerAccess2 lock;
        auto mgr=lock.m_pMgr;
        I32 count=at<I32>(mgr,0);
        I32 self=sub_00cb010(mgr,this);
        U8 faction=at<U8>(this,0x178);
        for(I32 i=0;i<count;++i){
            if(i==self)continue;
            auto handle=sub_00d1380(mgr,i);
            auto rec=at<Unk_ProcessHandleRec*>(&handle,0);
            U32 id=at<U32>(&handle,8);
            auto proc=Unk_ProcessFromHandle(rec,id);
            if(!proc)continue;
            auto snap=at<ProcessSnapshot*>(proc,0x80);
            if(!snap||!sub_0a73a90(snap))continue;
            auto bit=at<U32>(sub_00c6a30(),0x14);
            snap=at<ProcessSnapshot*>(proc,0x80);
            if(!snap||!(at<U64>(at<void*>(snap,8),0x20+8*(bit>>6))&(1ull<<(bit&63))))continue;
            if((at<U8>(snap,0x655)&12)||g_1645f10.sub_07ce520(at<U8>(snap,0x1b2),faction))continue;
            auto& frame=at<BoundFrame>(snap,0x60);
            if(!near(frame.GetLocatorWs().m_pos))continue;
            handle=sub_00d1380(mgr,i);
            auto point=frame.GetLocatorWs().m_pos;
            sub_0135f30(this,handle,&point,3);
            at<I32>(this,0x4500)=tick(this);
        }
    }
    auto player=sub_04aac60(0);
    if(!player||(at<U8>(player,0x110)&2)||(at<U8>(player,0x129)&2))return;
    auto point=at<BoundFrame>(player,0x60).GetLocatorWs().m_pos;
    if(near(point)){
        sub_0135f30(this,sub_04aac00(0),&point,3);
        at<I32>(this,0x4500)=tick(this);
    }
}


// @func 0x00137760 sym=_Z11sub_0137760P7Unk_NpcP12Unk_AiEntityPKi
int sub_0137760(Unk_Npc* n,Unk_AiEntity* e,const int* age)
{
    auto cfg=params(n);
    auto test=[&](I32 id,float threshold){
        Unk_AiFrame window;
        window.m_value=*age;
        return sub_020bc70(e,window,id,threshold);
    };
    if(test(1,0))return 1;
    auto meets=[&](int offset){
        float a=at<float>(cfg,offset),b=at<float>(cfg,offset+4);
        float c=at<float>(cfg,offset+8),d=at<float>(cfg,offset+12);
        return test(5,a)||test(6,a)||test(7,a)||test(2,b)||test(4,b)||test(3,c)||
            test(0,d)||test(1,d)||test(8,d);
    };
    if(meets(at<I32>(n,0x44fc)==none?0:16))return 1;
    if(meets(16))return 2;
    return test(-1,0)?3:0;
}

static Process* source165(const void* p)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,8),at<U32>(p,16));
}

static void notify165(void* n,const NdGameObject* obj)
{
    slot<void>(n,0xca8,obj?at<Unk_ProcessHandleRec*>(obj,0x78):nullptr,obj?at<U32>(obj,0x8c):0);
}

// @func 0x001382b0
void sub_01382b0(Unk_Npc* n,Unk_Event* ev)
{
    sub_00a86c0(n,ev);
    I16 count=at<I16>(ev,0x428);
    switch(ev->m_message){
    case 0xfdc2e204:
        if(count>0){
            auto e=GetEntityByGuid(at<void*>(n,0xf40),at<U32>(ev,0x28));
            if(e&&at<U32>(e,0x48)-1<2)at<U8>(e,0x1fe)&=127;
        }
        break;
    case 0x4dca7d1c:
        at<I32>(n,0x4500)=tick(n);
        break;
    case 0xc6c29e22:{
        if(at<U8>(n,0x452d)&1)return;
        auto obj=source165(ev);
        auto vision=at<void*>(n,0xf18);
        if(!obj||!vision)return;
        auto cfg=sub_01a43a0(vision);
        if(!cfg)return;
        float range=at<float>(cfg,0x14);
        auto here=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        auto delta=at<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos.m-here.m;
        if(range*range>=UnkV_Dot3(delta,delta)[0])at<I32>(n,0xc90)=tick(n);
        break;
    }
    case 0xf018cf8c:
        notify165(n,sub_07dbfd0(source165(ev)));
        break;
    case 0x539335e:{
        auto attack=sub_003dd90(ev);
        if(!attack)return;
        auto player=sub_049c950(source165(attack));
        if(!player||at<U32>(attack,0xa4))return;
        auto e=sub_009c740((Character*)n);
        auto body=at<RigidBodyHandle>(attack,0xf0).ToBody();
        if(body)body=sub_0a6c290(body);
        bool accept=e&&slot<bool>(n,0x898,body)&&at<U8>(params(n),0x9f);
        bool same=at<I32>(n,0xc94)==tick(n);
        if(!accept&&!same&&!(at<U8>(attack,0x9b4)&1))return;
        if(slot<I32>(at<void*>(n,0x3e8),0x128,0)==2)return;
        sub_04b92d0(g_1512a18+at<U32>(player,0x27d4)*0x43a0,(NetCharacter*)n,same,true);
        break;
    }
    case 0x235edc7e:{
        bool state=!count||(count>0?at<U8>(ev,0x28):at<U8>(g_1512a38,0));
        at<U8>(n,0x452d)=(at<U8>(n,0x452d)&~2)|(state<<1);
        break;
    }
    }
}

// @func 0x001387c0
void sub_01387c0(Character* n,void* event)
{
    auto data=at<void*>(event,8);
    auto id=sub_0a0c2a0(data);
    switch(id){
    case 0xbaf1bd70:
    case 0xbbdfcc06:{
        at<I32>(n,0x44b4)=tick(n)+150;
        auto map=at<void*>(n,0x44c0);
        if(map&&id==0xbbdfcc06){
            V pos=at<V>(n,0x110);
            Vec q=at<V>(n,0x120).m;
            Vec end=pos.m+UnkQ_Rotate(q,_mm_setr_ps(0,0,2.5f,0));
            Vec side=UnkQ_Rotate(q,_mm_setr_ps(2.5f,0,0,0));
            V quad[]={pos,V(end-side),V(end+side),V(end+side)};
            addQuad165(map,quad);
        }
        return;
    }
    case 0xcc6507cb:
    case 0x3aca9e20:{
        auto listener=sub_00ac0e0(n);
        if(!listener)return;
        auto tag=sub_0a0c330(data,0xcea7d51);
        Unk_BoxedValue value{},empty{};
        value.m_value=tag?sub_09d4640(tag):0x61a48e01;
        value.m_type=3;
        Unk_Event ev;
        sub_0084f80(&ev,id,at<Unk_ProcessHandleRec*>(n,0x78),at<U32>(n,0x8c),&value,&empty,&empty,&empty);
        slot<void>(listener,0x50,n,&ev);
        sub_0a72680(&ev);
        return;
    }
    default:sub_00acb00(n,event);
    }
}

static void request165(Process* player,U32 id)
{
    FactEntry entries[16];
    FactDictionary dict{entries,16,0};
    Unk_BoxedValue value{};
    value.m_value=at<U32>(player,0xa8);
    value.m_type=3;
    FactEntry fact(0xb01c028e,value);
    sub_0007480(&dict,&fact);
    sub_0017270(g_1565d90,id,(const U8*)player,nullptr,&g_16207d0,nullptr);
}

// @func 0x00138b40
void sub_0138b40(Character* n,Unk_NetAttack* attack,Unk_ArmorDamageList* list)
{
    U32 kind=at<U32>(attack,0xa4);
    if(!kind)notify165(n,sub_07dc010(source165(attack)));
    else if(kind==2){
        U32 mode=at<U32>(attack,0x8f4);
        if(mode==5)at<U8>(n,0x452d)|=8;
        else if(mode==3&&at<U32>(attack,0x8f0)!=4){
            auto cfg=LookupPointer(at<U32>(attack,0x87c));
            if(cfg&&at<U8>(cfg,0x18))sub_0139010((Unk_Npc*)n,0x81dc7b7e,at<U32>(attack,0xa0),
                at<Unk_ProcessHandleRec*>(attack,8),at<U32>(attack,16),0);
        }
    }
    auto health=[&](){return slot<float>(at<void*>(n,0x3e8),0x108);};
    float before=health();
    sub_00a1e40(n,attack,list);
    float after=health();
    if(slot<bool>(n,0x6c0))return;
    float threshold=at<float>(params(n),0xa4);
    if(threshold>=after&&before>threshold&&threshold>0)
        if(auto p=source165(attack))
            if(Unk_TypeRecordIsA(p->field_38,(Unk_TypeRecord*)g_15dfea8))request165(p,0xbf892661);
}

// @func 0x00139240
void sub_0139240(Character* n,const Unk_NetAttack* attack)
{
    OnKilledByPlayer(n,attack);
    auto player=source165(attack);
    if(!player)return;
    if(!at<U32>(attack,0xa4)&&(at<U8>(attack,0x9b4)&1)&&at<U8>(params(n),0x99)){
        alignas(16) U8 hit[0x30];
        at<U32>(hit,0)=0x9c4fb3b0;
        at<U32>(hit,4)=0xd1061f2d;
        at<V>(hit,16)=at<V>(attack,0xd0);
        hit[32]=hit[33]=1;
        hit[34]=0;
        if(!slot<Dismemberment*>(n,0x780)->sub_01ad0a0((Unk_DmLimbKey*)hit))
            slot<Dismemberment*>(n,0x780)->sub_01adc90((Unk_DismembermentHit*)hit);
    }
    if(at<U8>(params(n),0x9e))request165(player,0x7de0fd28);
}
