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
    char name[0x80];
    sub_01316e0(name, "*%s-anim-overlay-priorities*", prefix);
    AllocateOverlays(pAnimControl, StringToStringId(name, true), true);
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
        sub_09f5120(pLayer, 1, 0.0f, 0.0f);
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
        if (frame.m_value == field_b0->m_frame)
            field_44f4[4] = field_b0->m_frame;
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
            sub_01aba50(field_44b8, pPoly);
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
    if (frame.m_value == field_b0->m_frame)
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
    Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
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
    if (pProcess == NULL)
        return NULL;
    return Unk_TypeRecordIsA(pProcess->field_38, &g_15790d0) ? (Character*)pProcess : NULL;
}

// @func 0x00139a40
// Second copy of the downcast (caller 0x1b6c70).
const Character* sub_0139a40(const Process* pProcess)
{
    if (pProcess == NULL)
        return NULL;
    return Unk_TypeRecordIsA(pProcess->field_38, &g_15790d0) ? (const Character*)pProcess : NULL;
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
