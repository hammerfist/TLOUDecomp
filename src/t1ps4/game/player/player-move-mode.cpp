// t1ps4/src/game/player/player-move-mode.cpp (TU 468, 0x471aa0..0x476f24, 155 functions; 155 here).
// Reconstruction by o55-gply-12.  Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-mode.cpp' (Init,
// GetMovementSettings, GetMoveModeByOverlayName).
//
// The player's move mode object, embedded at player +0x2528 (Unk_PlayerMoveMode; class name
// UNRESOLVED, vtable 0x14b73a0 with one slot, Relocate 0x4728b0; no virtual destructor).  It
// holds the list of move sub-modes (m_numMoveModes <= kMaxNumberMoveModes, 32 [N assert in Init]),
// chooses the current one each frame (sub_0472bc0: highest kind whose slot +0x10 accepts the
// player), and maps move mode ids to records of a script symbol list (GetMovementSettings,
// GetMoveModeByOverlayName [N asserts]: 0xe0-byte records, id at +0x38, overlay set id at +0x48).
// The sub-modes are 17 small classes (vtables 0x14b73b8 .. 0x14b79b8, 10 slots each, no
// destructor slots, all allocated by Init with operator new).  Base defaults: slot +0x08
// 0x474a20, slots +0x30..+0x48 0x474af0..0x474b20.  Derived classes are deduced from shared slot
// functions: Unk_14b74d8 : Unk_14b73b8, Unk_14b75f8 : Unk_14b7598, Unk_14b7778 : Unk_14b7658,
// Unk_14b79b8 : Unk_14b7718 [I].
//
// Per-player (index player +0x27d4) string-id settings: thirteen u32[2] arrays g_15dff90 ..
// g_15dfff0 with their defaults g_15dff5c .. g_15dff8c (set by the static initialiser),
// registered with settings.cpp by sub_0472330 and set by thirteen setters 0x474190 .. 0x474910.
//
// Player fields used through the move mode (player +0x2528 + x): +0x164 crouch request [I],
// +0x165, +0x167, +0x160 a tension snapshot (sub_0649970), +0x168/+0x169 copies of
// g_15f5110 +0x2e0/+0x2e1 ('blizzard' / 'hunting' overlays).  Roles [I].
//
// Balance helpers and static initializer reconstructed by playerlead.
// The lateral steering output is stored as float bits in the caller's U32.
//
// Names with evidence: Init, GetMovementSettings, GetMoveModeByOverlayName, m_numMoveModes,
// kMaxNumberMoveModes (assert text).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/player-balance.h"
#include "unk/process.h"          // Process, Clock, Unk_ProcessFrames, Unk_BoxedValue, sub_0a71ca0, sub_0a80bb0
#include "unk/game-object.h"      // Character, sub_07dcc00
#include "unk/anim-layer.h"       // Unk_AnimOverlays, sub_09fa7a0
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/state-script.h"     // Unk_ScriptPointer, sub_002e8f0, g_1642b90, sub_0777390
#include "unk/ndlib-io.h"         // sub_00fad40, settings.cpp copies
#include "unk/script.h"           // sub_0be8610
#include "unk/startup.h"          // g_1524a70, g_156a488
#include "unk/facts.h"            // FactEntry, FactDictionary, sub_0007480
#include "unk/common-audio.h"     // g_1565d90
#include "unk/sfx-process.h"      // g_16207d0, g_1622210, sub_0723b60
#include "unk/game-ai.h"          // sub_0649970, sub_0017270, sub_049e590, tension.cpp
#include "unk/game-net.h"         // sub_03eb190, Unk_SpawnInfo_14d83b8, g_151dbf8
#include "unk/render.h"           // g_178c858, sub_0a9d180, Disable
#include "unk/gamelib-player.h"   // Unk_PlayerJoypad, sub_07be5c0, sub_07be600
#include "unk/game-player.h"      // g_15f5110, g_0015eed78, sub_04b0050, sub_04f4bd0, sub_04b2a90, TU 468 decls

void* operator new(size_t size);

#define PLAYER_MOVE_MODE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-mode.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// In-range pointer relocation (src/AGENTS.md idiom).
template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// ---------------------------------------------------------------------------
// Per-player settings (TU-owned .bss; extern-style access [V lea / GOT loads]).
// ---------------------------------------------------------------------------
U32 g_15dff58, g_15dff5c, g_15dff60, g_15dff64, g_15dff68;
U32 g_15dff6c, g_15dff70, g_15dff74, g_15dff78;
U32 g_15dff7c, g_15dff80, g_15dff84, g_15dff88, g_15dff8c;
U32 g_15dff90[2], g_15dff98[2], g_15dffa0[2], g_15dffa8[2], g_15dffb0[2], g_15dffb8[2];
U32 g_15dffc0[2], g_15dffc8[2], g_15dffd0[2], g_15dffd8[2], g_15dffe0[2], g_15dffe8[2];
U32 g_15dfff0[2];


// ---------------------------------------------------------------------------
// Types (file-local: other TUs only pass player +0x2528 as void*).
// ---------------------------------------------------------------------------
// Movement settings record (0xe0 bytes, element of the list at m_settings).  [V]
struct Unk_MoveModeSettings
{
    U8  pad_00[0x38];
    U32 m_moveModeId;    // +0x38 [V 0x472990] key of GetMovementSettings
    U8  pad_3c[0x0c];
    U32 m_overlaySetId;  // +0x48 [V 0x472a80] key of GetMoveModeByOverlayName; set by sub_04724c0
    U8  pad_4c[0x3c];
    U8  field_88;        // +0x88 [V 0x4725d9] 'crouch' flag [I from the overlay names]
    U8  pad_89[7];
    U64 field_90;        // +0x90 [V 0x47263e] tested != 0 ('sprint' [I])
    U8  pad_98[3];
    U8  field_9b;        // +0x9b [V 0x4726b8]
    U8  pad_9c[0x32];
    U8  field_ce;        // +0xce [V 0x4727ac] fact 0xfbe30bd8
    U8  pad_cf[2];
    U8  field_d1;        // +0xd1 [V 0x472550] allows 'blizzard-on'
    U8  pad_d2[0x0e];
};
struct Unk_MoveModeSettingsList   // value of the m_settings symbol [V]
{
    Unk_MoveModeSettings* m_pRecords;   // +0x00
    I32                   m_count;      // +0x08 (signed: jle)
};
struct Unk_MoveModeTableEntry     // 12 bytes [V 0x473ffe]
{
    U32   m_index;
    U32   m_stateId;
    float m_value;
};
struct Unk_MoveModeTable          // value of the m_table symbol [V]
{
    U32                     m_count;      // +0x00 (unsigned: jb)
    U32                     pad_04;
    Unk_MoveModeTableEntry* m_pEntries;   // +0x08
};

// Move sub-mode base (no vtable of its own in the image; all slots take the player in rsi).
class Unk_PlayerMoveSubMode
{
public:
    virtual void Enter(Character* pPlayer) = 0;     // +0x00 [V 0x472d5e] new current sub-mode
    virtual void vf_08(Character* pPlayer);         // +0x08 [V 0x472d46] previous current sub-mode
    virtual bool vf_10(Character* pPlayer) = 0;     // +0x10 [V 0x472c8b] candidate test
    virtual I32  vf_18() = 0;                       // +0x18 [V 0x472c6f] kind; also the priority (signed jge)
    virtual U32  vf_20(Character* pPlayer) = 0;     // +0x20 [V 0x472f51] move mode id
    virtual U32  vf_28(Character* pPlayer) = 0;     // +0x28 [V 0x472e8f] move mode id
    virtual bool vf_30(Character* pPlayer);         // +0x30 never called here; return type [I]
    virtual bool vf_38(Character* pPlayer);         // +0x38
    virtual bool vf_40(Character* pPlayer);         // +0x40 [V 0x472d04] test al
    virtual bool vf_48(Character* pPlayer);         // +0x48
};

class Unk_PlayerMoveMode
{
public:
    enum { kMaxNumberMoveModes = 32 };   // [N assert; V cmp 0x21]

    Unk_PlayerMoveMode();    // 0x471aa0
    ~Unk_PlayerMoveMode();   // 0x472e10 (not virtual: no slot)
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x00 0x4728b0

    void Init(Character* pPlayer, bool b);                               // 0x471b30 [N]
    const Unk_MoveModeSettings* GetMovementSettings(U32 moveModeId);     // 0x472930 [N]

    Character*             m_pPlayer;                          // +0x008 [V]
    U32                    m_numMoveModes;                     // +0x010 [N]
    U32                    pad_14;
    Unk_PlayerMoveSubMode* m_moveModes[kMaxNumberMoveModes];   // +0x018 [V]
    Unk_PlayerMoveSubMode* m_pCurrent;                         // +0x118 [V]
    I32                    field_120;                          // +0x120 [V] clock frame of the last sub-mode change
    U32                    pad_124;
    I64                    field_128;                          // +0x128 [V] frame stamp of the last update
    Unk_ScriptPointer      m_settings;                         // +0x130 [V] Unk_MoveModeSettingsList
    Unk_ScriptPointer      m_table;                            // +0x148 [V] Unk_MoveModeTable
    I32                    field_160;                          // +0x160 [V] sub_0649970() snapshot; 1 at construction
    U8                     field_164;                          // +0x164 [V] crouch request [I]
    bool                   field_165;                          // +0x165 [V] (bool: returned with a plain byte load [V 0x4730a0])
    U8                     field_166;                          // +0x166 [V] only cleared (Init dword store)
    U8                     field_167;                          // +0x167 [V]
    U8                     field_168;                          // +0x168 [V] copy of g_15f5110 +0x2e0
    U8                     field_169;                          // +0x169 [V] copy of g_15f5110 +0x2e1
};

// Sub-objects of the player, by byte offset from the untyped object pointer.
static inline Unk_PlayerMoveMode* MoveModeOf(void* pPlayer)
{
    return (Unk_PlayerMoveMode*)((U8*)pPlayer + 0x2528);
}
static inline U32 PlayerIndex(void* pPlayer) { return UNK_AT(U32, pPlayer, 0x27d4); }
static inline Unk_PlayerJoypad* Joypad(void* pPlayer)
{
    return (Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0);
}
static inline Unk_AnimOverlays* Overlays(Character* pPlayer)
{
    return UNK_AT(Unk_AnimOverlays*, sub_07dcc00(pPlayer), 0x48);
}
static inline const char* PlayerSuffix(void* pPlayer)
{
    return PlayerIndex(pPlayer) != 0 ? "-2" : "-1";
}
static inline void BroadcastNow(StringId32 msg)
{
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0; p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;   // Q14: tags stored before the values, as in the original
    p0.m_value = 0; p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
    sub_0777390(&g_1642b90, msg, &p0, &p1, &p2, &p3);
}
static inline bool NetFlag352e() { return ((const U8*)g_156a488)[0x352e] != 0; }
static inline bool NetFlag352f() { return ((const U8*)g_156a488)[0x352f] != 0; }

// Functions of this TU used before their definition.
void     sub_0472330(Character* pPlayer);
void     sub_04724c0(Unk_PlayerMoveMode* self, U32 moveModeId);
bool     sub_0473060(Unk_PlayerMoveMode* self);
void     sub_04732f0(Unk_PlayerMoveMode* self);
void     sub_0473330(Unk_PlayerMoveMode* self);
bool     sub_0474040(Unk_PlayerMoveMode* self);
void     sub_0474060(Unk_PlayerMoveMode* self);
void     sub_04740d0(Unk_PlayerMoveMode* self);
bool     sub_0474130(Unk_PlayerMoveMode* self);

// Move mode id of the overlay set currently on layer 0xb7ad9b2 (inlined everywhere).
static inline U32 OverlayMoveModeId(Unk_PlayerMoveMode* self)
{
    return sub_0472a20(self, Overlays(self->m_pPlayer)->sub_09ee550(0xb7ad9b2));
}

// The seventeen sub-modes, by vtable.  Kinds (slot +0x18) in the comments.
class Unk_14b73b8 : public Unk_PlayerMoveSubMode   // kind 0
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b7418 : public Unk_PlayerMoveSubMode   // kind 1
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b7478 : public Unk_PlayerMoveSubMode   // kind 2
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b74d8 : public Unk_14b73b8             // kind 7
{
public:
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
};
class Unk_14b7538 : public Unk_PlayerMoveSubMode   // kind 5
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b7598 : public Unk_PlayerMoveSubMode   // kind 4
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b75f8 : public Unk_14b7598             // kind 4
{
public:
    virtual bool vf_10(Character* pPlayer);
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b7658 : public Unk_PlayerMoveSubMode   // kind 9
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_40(Character* pPlayer);
};
class Unk_14b76b8 : public Unk_PlayerMoveSubMode   // kind 10; 0x10 bytes, built with new T() [V 0x4721b9]
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_40(Character* pPlayer);

    I32 m_startFrame = 0;   // +0x08 [V] clock frame, 0xc0000000 = unset
};
class Unk_14b7718 : public Unk_PlayerMoveSubMode   // kind 8
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_40(Character* pPlayer);
};
class Unk_14b7778 : public Unk_14b7658             // kind 0xd; 0x10 bytes [V 0x4721ec]
{
public:
    Unk_14b7778() : field_08((I32)0xc0000000) {}
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_38(Character* pPlayer);
    virtual bool vf_40(Character* pPlayer);

    I32 field_08;   // +0x08 [V] 0xc0000000 at construction; not read in this TU's reconstructed part
};
class Unk_14b77d8 : public Unk_PlayerMoveSubMode   // kind 0xf
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);   // 0x475940
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b7838 : public Unk_PlayerMoveSubMode   // kind 0x10
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_38(Character* pPlayer);
};
class Unk_14b7898 : public Unk_PlayerMoveSubMode   // kind 0xb
{
public:
    virtual void Enter(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_38(Character* pPlayer);
};
class Unk_14b78f8 : public Unk_PlayerMoveSubMode   // kind 0xc
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_48(Character* pPlayer);
};
class Unk_14b7958 : public Unk_PlayerMoveSubMode   // kind 6
{
public:
    virtual void Enter(Character* pPlayer);
    virtual void vf_08(Character* pPlayer);
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
};
class Unk_14b79b8 : public Unk_14b7718             // kind 0x12
{
public:
    virtual bool vf_10(Character* pPlayer);
    virtual I32  vf_18();
    virtual U32  vf_20(Character* pPlayer);
    virtual U32  vf_28(Character* pPlayer);
    virtual bool vf_40(Character* pPlayer);
};

// ===========================================================================
// Unk_PlayerMoveMode
// ===========================================================================

// @func 0x00471aa0 sym=_ZN18Unk_PlayerMoveModeC2Ev
// Called by Player::Player.  m_numMoveModes, +0x164 and +0x165 are left to Init.
Unk_PlayerMoveMode::Unk_PlayerMoveMode()
{
    m_pPlayer = NULL;
    m_pCurrent = NULL;
    field_120 = 0;
    field_128 = 0;
    m_settings.m_ptr = NULL;
    m_settings.m_loadCount = -1;
    m_settings.m_id = 0;
    m_settings.m_pInfo = NULL;
    m_table.m_ptr = NULL;
    m_table.m_loadCount = -1;
    m_table.m_id = 0;
    m_table.m_pInfo = NULL;
    field_160 = 1;
    field_167 = 0;
    field_168 = 0;
    field_169 = 0;
}

// @func 0x00471b30 sym=_ZN18Unk_PlayerMoveMode4InitEP9Characterb
// Binds the settings and table symbols (ids by game type: sub_03eb190, else by sub_049e590),
// resets this player's settings to the defaults and registers them by name ('<name>-1' /
// '<name>-2' by player index), selects the initial move mode and builds the sub-modes.
void Unk_PlayerMoveMode::Init(Character* pPlayer, bool b)
{
    U32 settingsId, tableId;
    if (sub_03eb190()) {
        settingsId = 0x3eed1cfb;
        tableId = 0xa8a22072;
    } else {
        settingsId = sub_049e590(pPlayer) ? 0x92b19a97 : 0xb35a5e92;
        tableId = sub_049e590(pPlayer) ? 0xd3dd37e6 : 0xb95473b7;
    }

    Unk_ScriptPointer settings;
    settings.m_ptr = NULL;
    settings.m_loadCount = -1;
    settings.m_id = settingsId;
    settings.m_pInfo = NULL;
    sub_002e8f0(&settings);
    m_settings = settings;

    Unk_ScriptPointer table;
    table.m_ptr = NULL;
    table.m_loadCount = -1;
    table.m_id = tableId;
    table.m_pInfo = NULL;
    sub_002e8f0(&table);
    m_table = table;

    const U32 idx = PlayerIndex(pPlayer);
    g_15dff90[idx] = g_15dff5c;
    g_15dff98[idx] = g_15dff60;
    g_15dffa0[idx] = g_15dff64;
    g_15dffb0[idx] = g_15dff6c;
    g_15dffb8[idx] = g_15dff70;
    g_15dffa8[idx] = g_15dff68;
    g_15dffc0[idx] = g_15dff74;
    g_15dffc8[idx] = g_15dff78;
    g_15dffd0[idx] = g_15dff7c;
    g_15dffd8[idx] = g_15dff80;
    g_15dffe0[idx] = g_15dff84;
    sub_0472330(pPlayer);

    if (pPlayer != NULL) {
        sub_0bcb8c0(sub_0be8610(0xee4406c7, PlayerSuffix(pPlayer), true), &g_15dff90[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0xa2ae6ef6, PlayerSuffix(pPlayer), true), &g_15dff98[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0xe944aa9f, PlayerSuffix(pPlayer), true), &g_15dffa0[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x4562f358, PlayerSuffix(pPlayer), true), &g_15dffc0[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x5865acd1, PlayerSuffix(pPlayer), true), &g_15dffa8[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x9a191d51, PlayerSuffix(pPlayer), true), &g_15dffc8[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x688f53de, PlayerSuffix(pPlayer), true), &g_15dffd0[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0xaf6bff54, PlayerSuffix(pPlayer), true), &g_15dffb8[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0xd5e82bf7, PlayerSuffix(pPlayer), true), &g_15dffb0[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x703a93b2, PlayerSuffix(pPlayer), true), &g_15dfff0[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x0ab94711, PlayerSuffix(pPlayer), true), &g_15dffe8[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x0333af9c, PlayerSuffix(pPlayer), true), &g_15dffd8[PlayerIndex(pPlayer)]);
        sub_0bcb8c0(sub_0be8610(0x92120d25, PlayerSuffix(pPlayer), true), &g_15dffe0[PlayerIndex(pPlayer)]);
    }

    m_pPlayer = pPlayer;
    m_numMoveModes = 0;
    m_pCurrent = NULL;
    field_164 = 0;
    field_165 = 0;
    field_166 = 0;
    field_167 = 0;
    if (b) {
        field_164 = 1;
        sub_04724c0(this, g_15dffd8[PlayerIndex(pPlayer)]);
    } else {
        sub_04724c0(this, OverlayMoveModeId(this));
    }

    m_moveModes[m_numMoveModes++] = new Unk_14b73b8;
    m_moveModes[m_numMoveModes++] = new Unk_14b7418;
    m_moveModes[m_numMoveModes++] = new Unk_14b7478;
    m_moveModes[m_numMoveModes++] = new Unk_14b74d8;
    m_moveModes[m_numMoveModes++] = new Unk_14b7538;
    m_moveModes[m_numMoveModes++] = new Unk_14b7598;
    m_moveModes[m_numMoveModes++] = new Unk_14b75f8;
    m_moveModes[m_numMoveModes++] = new Unk_14b7658;
    m_moveModes[m_numMoveModes++] = new Unk_14b76b8();
    m_moveModes[m_numMoveModes++] = new Unk_14b7778;
    m_moveModes[m_numMoveModes++] = new Unk_14b77d8;
    m_moveModes[m_numMoveModes++] = new Unk_14b7838;
    m_moveModes[m_numMoveModes++] = new Unk_14b7898;
    m_moveModes[m_numMoveModes++] = new Unk_14b78f8;
    m_moveModes[m_numMoveModes++] = new Unk_14b7718;
    m_moveModes[m_numMoveModes++] = new Unk_14b7958;
    m_moveModes[m_numMoveModes++] = new Unk_14b79b8;
    RECON_ASSERT(m_numMoveModes <= kMaxNumberMoveModes, "m_numMoveModes <= kMaxNumberMoveModes",
                 PLAYER_MOVE_MODE_FILE, "Init", 0x4a1);
}

// @func 0x00472330
// Registers the default of each of this player's thirteen settings (settings.cpp).
void sub_0472330(Character* pPlayer)
{
    sub_0bcbce0(&g_15dffe8[PlayerIndex(pPlayer)], &g_15dff88);
    sub_0bcbce0(&g_15dfff0[PlayerIndex(pPlayer)], &g_15dff8c);
    sub_0bcbce0(&g_15dff90[PlayerIndex(pPlayer)], &g_15dff5c);
    sub_0bcbce0(&g_15dff98[PlayerIndex(pPlayer)], &g_15dff60);
    sub_0bcbce0(&g_15dffa0[PlayerIndex(pPlayer)], &g_15dff64);
    sub_0bcbce0(&g_15dffb0[PlayerIndex(pPlayer)], &g_15dff6c);
    sub_0bcbce0(&g_15dffb8[PlayerIndex(pPlayer)], &g_15dff70);
    sub_0bcbce0(&g_15dffa8[PlayerIndex(pPlayer)], &g_15dff68);
    sub_0bcbce0(&g_15dffc0[PlayerIndex(pPlayer)], &g_15dff74);
    sub_0bcbce0(&g_15dffc8[PlayerIndex(pPlayer)], &g_15dff78);
    sub_0bcbce0(&g_15dffd0[PlayerIndex(pPlayer)], &g_15dff7c);
    sub_0bcbce0(&g_15dffd8[PlayerIndex(pPlayer)], &g_15dff80);
    sub_0bcbce0(&g_15dffe0[PlayerIndex(pPlayer)], &g_15dff84);
}

// @func 0x004724c0
// Applies move mode moveModeId: the overlay sets of its settings record (and the weather,
// hunting, crouch-change and tension overlays), two anim-control values, a dialog line on
// some mode changes (by tension), and fact 0xfbe30bd8 in the player's facts (+0xf80).
void sub_04724c0(Unk_PlayerMoveMode* self, U32 moveModeId)
{
    const Unk_MoveModeSettings* pCur = self->GetMovementSettings(OverlayMoveModeId(self));
    const Unk_MoveModeSettings* pNew = pCur;
    if (pCur->m_moveModeId != moveModeId)
        pNew = self->GetMovementSettings(moveModeId);

    void* pAnimControl = sub_07dcc00(self->m_pPlayer);
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, pAnimControl, 0x48);

    U32 weather = sub_04b0050("blizzard-off");
    if (g_15f5110[0x2e0] && pNew->field_d1 && !pOverlays->IsOverlaySet(sub_04b0050("melee-tell-active")))
        weather = sub_04b0050("blizzard-on");
    pOverlays->sub_09ee180(weather, false);

    U32 hunting = sub_04b0050("hunting-off");
    if (g_15f5110[0x2e1])
        hunting = sub_04b0050("hunting-on");
    pOverlays->sub_09ee180(hunting, false);

    if (pCur == pNew) {
        pOverlays->sub_09ee180(sub_04b0050("crouch-change-none"), false);
        return;
    }

    pOverlays->sub_09ee180(pNew->m_overlaySetId, false);
    const bool wasCrouch = pCur->field_88 != 0;
    const bool isCrouch = pNew->field_88 != 0;
    U32 change = sub_04b0050("crouch-change-none");
    if (wasCrouch && !isCrouch)
        change = sub_04b0050("crouch-change-crouch^stand");
    else if (!wasCrouch && isCrouch)
        change = sub_04b0050("crouch-change-stand^crouch");
    else if (pCur->field_90 != 0 && pNew->field_90 == 0)
        change = sub_04b0050("crouch-change-sprint^walk");
    pOverlays->sub_09ee180(change, false);
    pOverlays->sub_09ee180(sub_04b0050(isCrouch ? "crouch-crouch" : "crouch-none"), false);

    UNK_AT(U32, sub_09f9630(pAnimControl), 0x88) = wasCrouch != isCrouch;
    UNK_AT(U32, sub_09fa7a0(pAnimControl), 0x18) = pNew->field_9b;

    const I32 tension = sub_0649970();
    const U32 oldId = pCur->m_moveModeId;
    const U32 newId = pNew->m_moveModeId;
    if (oldId == 0xe944aa9f) {
        if (newId != 0xe944aa9f)
            sub_0017270(g_1565d90, 0x379fbb0, self->m_pPlayer, NULL, &g_16207d0, NULL);
    } else if (newId == 0xe944aa9f) {
        sub_0017270(g_1565d90, 0x4b062aea, self->m_pPlayer, NULL, &g_16207d0, NULL);
    } else if (oldId != 0xf9262485 && newId == 0xf9262485) {
        sub_0017270(g_1565d90, 0xddee11bb, self->m_pPlayer, NULL, &g_16207d0, NULL);
    } else if (oldId != 0xf9262485 && oldId == 0x92120d25) {
        if ((tension == 0 || tension == 1) && newId != 0x92120d25)
            sub_0017270(g_1565d90, 0x379fbb0, self->m_pPlayer, NULL, &g_16207d0, NULL);
    } else if (newId == 0x92120d25) {
        if (tension == 0 || tension == 1)
            sub_0017270(g_1565d90, 0x4b062aea, self->m_pPlayer, NULL, &g_16207d0, NULL);
        else
            sub_0017270(g_1565d90, 0xddee11bb, self->m_pPlayer, NULL, &g_16207d0, NULL);
    }

    Character* pPlayer = self->m_pPlayer;
    if (UNK_AT(void*, pPlayer, 0xf88) != NULL) {
        Unk_BoxedValue v;
        v.m_type = 1;
        *(U8*)&v.m_value = pNew->field_ce;
        FactEntry entry(0xfbe30bd8, v);
        sub_0007480((FactDictionary*)((U8*)pPlayer + 0xf80), &entry);
    }

    U32 overlay = sub_04b0050("tension-normal");
    switch (tension) {
    case 0: overlay = sub_04b0050("tension-slow"); break;
    case 2: overlay = sub_04b0050("tension-unaware"); break;
    case 3: overlay = sub_04b0050("tension-combat"); break;
    case 4: overlay = sub_04b0050("tension-search"); break;
    default: break;
    }
    pOverlays->sub_09ee180(overlay, false);
}

// @func 0x00472860
uint32_t sub_0472860(void* pMoveMode)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_20(self->m_pPlayer);
    return OverlayMoveModeId(self);
}

// @func 0x004728b0 sym=_ZN18Unk_PlayerMoveMode8RelocateElmm
void Unk_PlayerMoveMode::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(m_pPlayer, delta, lo, hi);
    Unk_RelocPtr(m_pCurrent, delta, lo, hi);
    for (U64 i = 0; i < m_numMoveModes; ++i)
        Unk_RelocPtr(m_moveModes[i], delta, lo, hi);
}

// @func 0x00472930 sym=_ZN18Unk_PlayerMoveMode19GetMovementSettingsEj
const Unk_MoveModeSettings* Unk_PlayerMoveMode::GetMovementSettings(U32 moveModeId)
{
    const Unk_MoveModeSettingsList* pList = (const Unk_MoveModeSettingsList*)Unk_ScriptPointerGet(&m_settings);
    for (I64 i = 0; i < pList->m_count; ++i) {
        if (pList->m_pRecords[i].m_moveModeId == moveModeId)
            return &pList->m_pRecords[i];
    }
    // The '%s' argument is the empty string in this build (id-to-string is compiled out).
    RECON_ASSERTF(false, "false", PLAYER_MOVE_MODE_FILE, "GetMovementSettings", 0x4bc,
                  "Missing move setting '%s", "");
    return NULL;
}

// @func 0x00472a20
// GetMoveModeByOverlayName [N assert]: the move mode id of the record whose overlay set is setId.
uint32_t sub_0472a20(void* pMoveMode, uint32_t setId)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    const Unk_MoveModeSettingsList* pList =
        (const Unk_MoveModeSettingsList*)Unk_ScriptPointerGet(&self->m_settings);
    for (I64 i = 0; i < pList->m_count; ++i) {
        if (pList->m_pRecords[i].m_overlaySetId == setId)
            return pList->m_pRecords[i].m_moveModeId;
    }
    RECON_ASSERTF(false, "false", PLAYER_MOVE_MODE_FILE, "GetMoveModeByOverlayName", 0x4cb,
                  "Couldn't find overlay name Id '%s", "");
    return 0;
}

// @func 0x00472b10
// Settings record of the current overlay's move mode.
const uint8_t* sub_0472b10(void* pMoveMode)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    return (const uint8_t*)self->GetMovementSettings(OverlayMoveModeId(self));
}

// @func 0x00472b50
U32 sub_0472b50(Unk_PlayerMoveMode* self)
{
    return OverlayMoveModeId(self);
}

// @func 0x00472b80
bool sub_0472b80(Unk_PlayerMoveMode* self, U32 moveModeId)
{
    return OverlayMoveModeId(self) == moveModeId;
}

// @func 0x00472bc0
// Per-frame update (once per frame unless force): picks the sub-mode, runs its exit/enter, and
// refreshes the move action controller when the weather/hunting flags changed.
void sub_0472bc0(Unk_PlayerMoveMode* self, bool force)
{
    if (!force && self->field_128 == UNK_AT(I64, g_1524a70.field_18, 0x28))
        return;

    sub_0472330(self->m_pPlayer);
    bool keepBlocked;
    if (self->m_pPlayer != NULL && UNK_AT(void*, self->m_pPlayer, 0x3e8) != NULL) {
        void* pObj = UNK_AT(void*, self->m_pPlayer, 0x3e8);
        keepBlocked = UNK_VCALL(float, pObj, 0x178)(pObj) > 0.0f;
    } else {
        keepBlocked = false;
    }

    Unk_PlayerMoveSubMode* pBest = NULL;
    I32 bestKind = -1;
    for (U32 i = 0; i < self->m_numMoveModes; ++i) {
        Unk_PlayerMoveSubMode* pMode = self->m_moveModes[i];
        const I32 kind = pMode->vf_18();
        if (kind >= bestKind && pMode->vf_10(self->m_pPlayer)) {
            const bool blocked = pMode->vf_40(self->m_pPlayer);
            if (keepBlocked || !blocked) {
                bestKind = kind;
                pBest = pMode;
            }
        }
    }

    if (self->m_pCurrent != pBest) {
        if (self->m_pCurrent != NULL)
            self->m_pCurrent->vf_08(self->m_pPlayer);
        if (pBest != NULL)
            pBest->Enter(self->m_pPlayer);
        self->m_pCurrent = pBest;
        self->field_120 = self->m_pPlayer->field_b0->m_frame;
    }

    if (self->field_168 != g_15f5110[0x2e0] || self->field_169 != g_15f5110[0x2e1]) {
        void* pCtrl = UNK_AT(void*, self->m_pPlayer, 0x1190);
        UNK_VCALL(void, pCtrl, 0xa0)(pCtrl);
        self->field_168 = g_15f5110[0x2e0];
        self->field_169 = g_15f5110[0x2e1];
    }
    self->field_128 = UNK_AT(I64, g_1524a70.field_18, 0x28);
}

// @func 0x00472e10 sym=_ZN18Unk_PlayerMoveModeD2Ev
Unk_PlayerMoveMode::~Unk_PlayerMoveMode()
{
    if (m_pCurrent != NULL)
        m_pCurrent->vf_08(m_pPlayer);
}

// @func 0x00472e40
U32 sub_0472e40(Unk_PlayerMoveMode* self, bool b)
{
    if (self->m_pCurrent != NULL) {
        if (b)
            return self->m_pCurrent->vf_20(self->m_pPlayer);
        return self->m_pCurrent->vf_28(self->m_pPlayer);
    }
    return OverlayMoveModeId(self);
}

// @func 0x00472ea0
// Frames since the current sub-mode was chosen.
Unk_ProcessFrames sub_0472ea0(Unk_PlayerMoveMode* self)
{
    Unk_ProcessFrames r;
    r.m_value = self->m_pPlayer->field_b0->m_frame - self->field_120;
    return r;
}

// @func 0x00472ec0
uint32_t sub_0472ec0(void* pMoveMode)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_28(self->m_pPlayer);
    return OverlayMoveModeId(self);
}

// @func 0x00472f10
bool sub_0472f10(Unk_PlayerMoveMode* self)
{
    const U32 id = OverlayMoveModeId(self);
    U32 cur;
    if (self->m_pCurrent != NULL)
        cur = self->m_pCurrent->vf_20(self->m_pPlayer);
    else
        cur = OverlayMoveModeId(self);
    return id == cur;
}

// @func 0x00472f90
bool sub_0472f90(Unk_PlayerMoveMode* self)
{
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_18() == 4;
    return false;
}

// @func 0x00472fc0
bool sub_0472fc0(Unk_PlayerMoveMode* self)
{
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_18() == 5 || self->m_pCurrent->vf_18() == 3;
    return false;
}

// @func 0x00473010
bool sub_0473010(Unk_PlayerMoveMode* self)
{
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_18() == 0;
    return false;
}

// @func 0x00473030
bool sub_0473030(Unk_PlayerMoveMode* self)
{
    if (self->m_pCurrent != NULL)
        return self->m_pCurrent->vf_18() == 0xf;
    return false;
}

// @func 0x00473060
// Crouch request against the forced mode g_15f5110 +0xd4: 0 forces it on, 1 off.
bool sub_0473060(Unk_PlayerMoveMode* self)
{
    switch (*(const I32*)(g_15f5110 + 0xd4)) {
    case 0:
        self->field_164 = 1;
        return true;
    case 1:
        self->field_164 = 0;
        return false;
    default:
        return self->field_164 != 0;
    }
}

// @func 0x004730a0
bool sub_04730a0(Unk_PlayerMoveMode* self)
{
    return self->field_165;
}

// @func 0x004730b0
void sub_04730b0(Unk_PlayerMoveMode* self, bool b)
{
    if (b) {
        sub_0473160(self, true, false);
        if (!self->field_165)
            sub_04732f0(self);
    } else if (self->field_165) {
        sub_0473330(self);
    }
    self->field_165 = b;
}

// @func 0x00473160
// Sets the crouch request (forced when b, else subject to g_15f5110 +0xd4, the player's floats
// +0x28b4/+0x28bc and its +0x1138 slot +0x118), then reacts to the change: dialog line
// 0xdb80934e / 0x2f82a170 and the two joypad commands.
void sub_0473160(void* pMoveMode, bool a, bool b)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    const bool old = self->field_164 != 0;
    if (b) {
        self->field_164 = a;
    } else {
        switch (*(const I32*)(g_15f5110 + 0xd4)) {
        case 0:
            self->field_164 = 1;
            break;
        case 1:
            self->field_164 = 0;
            break;
        default:
            if (old && !a) {
                if (UNK_AT(float, self->m_pPlayer, 0x28b4) > UNK_AT(float, self->m_pPlayer, 0x28bc))
                    self->field_164 = 0;
            } else if (old != a) {
                self->field_164 = a;
            }
            if (self->field_164) {
                void* pObj = UNK_AT(void*, self->m_pPlayer, 0x1138);
                if (UNK_VCALL(bool, pObj, 0x118)(pObj))
                    self->field_164 = 0;
            }
            break;
        }
    }

    const bool now = self->field_164 != 0;
    if (!old && now) {
        sub_0017270(g_1565d90, 0xdb80934e, self->m_pPlayer, NULL, &g_16207d0, NULL);
        if (NetFlag352e())
            sub_04732f0(self);
    } else if (old && !now) {
        sub_0017270(g_1565d90, 0x2f82a170, self->m_pPlayer, NULL, &g_16207d0, NULL);
        sub_0473330(self);
    }
}

// @func 0x004732f0
void sub_04732f0(Unk_PlayerMoveMode* self)
{
    self->field_167 = 0;
    sub_07be5c0(Joypad(self->m_pPlayer), 0x30765b5b);
    sub_07be5c0(Joypad(self->m_pPlayer), 0xb404a69);
}

// @func 0x00473330
void sub_0473330(Unk_PlayerMoveMode* self)
{
    sub_07be600(Joypad(self->m_pPlayer), 0x30765b5b);
    sub_07be600(Joypad(self->m_pPlayer), 0xb404a69);
}

// @func 0x00473fb0
// Value of (index, stateId) in the m_table list; -1.0 when absent.
float sub_0473fb0(void* pMoveMode, uint32_t index, uint32_t stateId)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    for (U32 i = 0; i < ((const Unk_MoveModeTable*)sub_00fad40(&self->m_table))->m_count; ++i) {
        const Unk_MoveModeTableEntry* e = ((const Unk_MoveModeTable*)sub_00fad40(&self->m_table))->m_pEntries;
        if (e[i].m_index == index && e[i].m_stateId == stateId)
            return e[i].m_value;
    }
    return -1.0f;
}

// @func 0x00474040
bool sub_0474040(Unk_PlayerMoveMode* self)
{
    if (self->field_167)
        return sub_04b2a90(self->m_pPlayer);
    return false;
}

// @func 0x00474060
void sub_0474060(Unk_PlayerMoveMode* self)
{
    sub_0473160(self, false, false);
    if (self->field_165)
        sub_0473330(self);
    self->field_165 = false;
    sub_07be5c0(Joypad(self->m_pPlayer), 0x9dd0f896);
}

// @func 0x004740d0
void sub_04740d0(Unk_PlayerMoveMode* self)
{
    sub_07be600(Joypad(self->m_pPlayer), 0x9dd0f896);
}

// @func 0x004740f0
void sub_04740f0(void* pMoveMode, bool b)
{
    Unk_PlayerMoveMode* self = (Unk_PlayerMoveMode*)pMoveMode;
    if (!self->field_167 && b)
        self->field_160 = sub_0649970();
    self->field_167 = b;
}

// @func 0x00474130
bool sub_0474130(Unk_PlayerMoveMode* self)
{
    if (sub_064c2b0())
        return false;
    return (U32)(self->field_160 - 2) < 3;
}

// @func 0x00474160
void sub_0474160(Unk_PlayerMoveMode* self)
{
    if (self->field_167)
        self->field_160 = sub_0649970();
}

// File-local overlay: the value and duration words of the setters below each sit in an 8-aligned
// slot (rbp-0x20/-0x28 [V 0x4741a0]), the stack placement of a class object, not of a scalar (as
// 0x28c6f0 in camera-interface.cpp).  INFERRED: a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_MoveModeSettingWord { U32 m_value; };

// Thirteen setters: a timed setting (priority 1, duration 0, blend 1.0) of one of this player's
// settings, named '<name>-1' / '<name>-2'.  The default is registered first.
// Q14: the value is copied into a wrapper so it gets the original's 8-aligned slot.
#define UNK_MOVE_MODE_SETTER(fn, seed, arr, def)                                       \
    void fn(Unk_PlayerMoveMode* self, U32 value)                                       \
    {                                                                                  \
        Unk_MoveModeSettingWord setting;                                               \
        setting.m_value = value;                                                       \
        const U32 id = sub_0be8610(seed, PlayerSuffix(self->m_pPlayer), true);         \
        sub_0bcbce0(&arr[PlayerIndex(self->m_pPlayer)], &def);                         \
        U32* slot = &arr[PlayerIndex(self->m_pPlayer)];                                \
        Unk_MoveModeSettingWord duration;                                              \
        duration.m_value = 0;                                                          \
        sub_0bca830(id, slot, &setting.m_value, 1, (const I32*)&duration.m_value, 1.0f); \
    }

// @func 0x00474190 sym=_Z11sub_0474190P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474190, 0xee4406c7, g_15dff90, g_15dff5c)
// @func 0x00474230 sym=_Z11sub_0474230P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474230, 0xa2ae6ef6, g_15dff98, g_15dff60)
// @func 0x004742d0 sym=_Z11sub_04742d0P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_04742d0, 0xe944aa9f, g_15dffa0, g_15dff64)
// @func 0x00474370 sym=_Z11sub_0474370P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474370, 0x4562f358, g_15dffc0, g_15dff74)
// @func 0x00474410 sym=_Z11sub_0474410P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474410, 0x5865acd1, g_15dffa8, g_15dff68)
// @func 0x004744b0 sym=_Z11sub_04744b0P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_04744b0, 0x9a191d51, g_15dffc8, g_15dff78)
// @func 0x00474550 sym=_Z11sub_0474550P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474550, 0x688f53de, g_15dffd0, g_15dff7c)
// @func 0x004745f0 sym=_Z11sub_04745f0P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_04745f0, 0xd5e82bf7, g_15dffb0, g_15dff6c)
// @func 0x00474690 sym=_Z11sub_0474690P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474690, 0xaf6bff54, g_15dffb8, g_15dff70)
// @func 0x00474730 sym=_Z11sub_0474730P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474730, 0x703a93b2, g_15dfff0, g_15dff8c)
// @func 0x004747d0 sym=_Z11sub_04747d0P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_04747d0, 0x0ab94711, g_15dffe8, g_15dff88)
// @func 0x00474870 sym=_Z11sub_0474870P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474870, 0x0333af9c, g_15dffd8, g_15dff80)
// @func 0x00474910 sym=_Z11sub_0474910P18Unk_PlayerMoveModej
UNK_MOVE_MODE_SETTER(sub_0474910, 0x92120d25, g_15dffe0, g_15dff84)

// ===========================================================================
// Sub-modes
// ===========================================================================

// @func 0x004749b0 sym=_ZN11Unk_14b73b85EnterEP9Character
void Unk_14b73b8::Enter(Character*)
{
    BroadcastNow(0xcb0a1f1c);
}

// @func 0x00474a20 sym=_ZN21Unk_PlayerMoveSubMode5vf_08EP9Character
void Unk_PlayerMoveSubMode::vf_08(Character*)
{
}

// @func 0x00474a30 sym=_ZN11Unk_14b73b85vf_10EP9Character
bool Unk_14b73b8::vf_10(Character*)
{
    return true;
}

// @func 0x00474a40 sym=_ZN11Unk_14b73b85vf_18Ev
I32 Unk_14b73b8::vf_18()
{
    return 0;
}

// @func 0x00474a50 sym=_ZN11Unk_14b73b85vf_20EP9Character
U32 Unk_14b73b8::vf_20(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (sub_0474040(pMode)) {
        if (!NetFlag352f())
            sub_0473160(pMode, false, false);
        return g_15dffa0[PlayerIndex(pPlayer)];
    }
    return g_15dff90[PlayerIndex(pPlayer)];
}

// @func 0x00474ad0 sym=_ZN11Unk_14b73b85vf_28EP9Character
U32 Unk_14b73b8::vf_28(Character* pPlayer)
{
    return g_15dff98[PlayerIndex(pPlayer)];
}

// @func 0x00474af0 sym=_ZN21Unk_PlayerMoveSubMode5vf_30EP9Character
bool Unk_PlayerMoveSubMode::vf_30(Character*)
{
    return false;
}

// @func 0x00474b00 sym=_ZN21Unk_PlayerMoveSubMode5vf_38EP9Character
bool Unk_PlayerMoveSubMode::vf_38(Character*)
{
    return false;
}

// @func 0x00474b10 sym=_ZN21Unk_PlayerMoveSubMode5vf_40EP9Character
bool Unk_PlayerMoveSubMode::vf_40(Character*)
{
    return false;
}

// @func 0x00474b20 sym=_ZN21Unk_PlayerMoveSubMode5vf_48EP9Character
bool Unk_PlayerMoveSubMode::vf_48(Character*)
{
    return false;
}

// @func 0x00474b30 sym=_ZN11Unk_14b78985EnterEP9Character
void Unk_14b7898::Enter(Character*)
{
}

// @func 0x00474b40 sym=_ZN11Unk_14b74185EnterEP9Character
void Unk_14b7418::Enter(Character*)
{
}

// @func 0x00474b50 sym=_ZN11Unk_14b74185vf_10EP9Character
bool Unk_14b7418::vf_10(Character*)
{
    return sub_0649970() == 0;
}

// @func 0x00474b60 sym=_ZN11Unk_14b74185vf_18Ev
I32 Unk_14b7418::vf_18()
{
    return 1;
}

// @func 0x00474b70 sym=_ZN11Unk_14b74185vf_20EP9Character
U32 Unk_14b7418::vf_20(Character* pPlayer)
{
    return g_15dff98[PlayerIndex(pPlayer)];
}

// @func 0x00474b90 sym=_ZN11Unk_14b74185vf_28EP9Character
U32 Unk_14b7418::vf_28(Character* pPlayer)
{
    return g_15dff98[PlayerIndex(pPlayer)];
}

// @func 0x00474bb0 sym=_ZN11Unk_14b74785EnterEP9Character
void Unk_14b7478::Enter(Character* pPlayer)
{
    if (!NetFlag352f() && NetFlag352e())
        sub_0474060(MoveModeOf(pPlayer));
}

// @func 0x00474c50 sym=_ZN11Unk_14b74785vf_08EP9Character
void Unk_14b7478::vf_08(Character* pPlayer)
{
    sub_04740d0(MoveModeOf(pPlayer));
}

// @func 0x00474c70 sym=_ZN11Unk_14b74785vf_10EP9Character
bool Unk_14b7478::vf_10(Character* pPlayer)
{
    if (sub_0649970() != 0)
        return false;
    return sub_0474040(MoveModeOf(pPlayer));
}

// @func 0x00474cb0 sym=_ZN11Unk_14b74785vf_18Ev
I32 Unk_14b7478::vf_18()
{
    return 2;
}

// @func 0x00474cc0 sym=_ZN11Unk_14b74785vf_20EP9Character
U32 Unk_14b7478::vf_20(Character* pPlayer)
{
    return g_15dff90[PlayerIndex(pPlayer)];
}

// @func 0x00474ce0 sym=_ZN11Unk_14b74785vf_28EP9Character
U32 Unk_14b7478::vf_28(Character* pPlayer)
{
    return g_15dff90[PlayerIndex(pPlayer)];
}

// @func 0x00474d00 sym=_ZN11Unk_14b74d85vf_10EP9Character
bool Unk_14b74d8::vf_10(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (sub_0474040(pMode) && !sub_0474130(pMode))
        return sub_0649970() != 0;
    return false;
}

// @func 0x00474d60 sym=_ZN11Unk_14b74d85vf_18Ev
I32 Unk_14b74d8::vf_18()
{
    return 7;
}

// @func 0x00474d70 sym=_ZN11Unk_14b75385EnterEP9Character
void Unk_14b7538::Enter(Character*)
{
    BroadcastNow(0x733e8352);
}

// @func 0x00474de0 sym=_ZN11Unk_14b75385vf_10EP9Character
bool Unk_14b7538::vf_10(Character*)
{
    if (g_15f5110[0x204])
        return false;
    return sub_064c120();
}

// @func 0x00474e00 sym=_ZN11Unk_14b75385vf_18Ev
I32 Unk_14b7538::vf_18()
{
    return 5;
}

// @func 0x00474e10 sym=_ZN11Unk_14b75385vf_20EP9Character
U32 Unk_14b7538::vf_20(Character* pPlayer)
{
    return g_15dffb0[PlayerIndex(pPlayer)];
}

// @func 0x00474e30 sym=_ZN11Unk_14b75385vf_28EP9Character
U32 Unk_14b7538::vf_28(Character* pPlayer)
{
    return g_15dffb8[PlayerIndex(pPlayer)];
}

// @func 0x00474e50 sym=_ZN11Unk_14b75985EnterEP9Character
void Unk_14b7598::Enter(Character*)
{
    BroadcastNow(0xdb9d6583);
}

// @func 0x00474ec0 sym=_ZN11Unk_14b75985vf_10EP9Character
bool Unk_14b7598::vf_10(Character*)
{
    if (g_15f5110[0x204])
        return sub_064c1b0();
    return false;
}

// @func 0x00474ee0 sym=_ZN11Unk_14b75985vf_18Ev
I32 Unk_14b7598::vf_18()
{
    return 4;
}

// @func 0x00474ef0 sym=_ZN11Unk_14b75985vf_20EP9Character
U32 Unk_14b7598::vf_20(Character* pPlayer)
{
    return g_15dffa8[PlayerIndex(pPlayer)];
}

// @func 0x00474f10 sym=_ZN11Unk_14b75985vf_28EP9Character
U32 Unk_14b7598::vf_28(Character* pPlayer)
{
    return g_15dffc0[PlayerIndex(pPlayer)];
}

// @func 0x00474f30 sym=_ZN11Unk_14b75f85vf_10EP9Character
bool Unk_14b75f8::vf_10(Character*)
{
    if (g_15f5110[0x204])
        return false;
    return sub_064c1b0();
}

// @func 0x00474f50 sym=_ZN11Unk_14b75f85vf_20EP9Character
U32 Unk_14b75f8::vf_20(Character* pPlayer)
{
    return g_15dffa8[PlayerIndex(pPlayer)];
}

// @func 0x00474f70 sym=_ZN11Unk_14b75f85vf_28EP9Character
U32 Unk_14b75f8::vf_28(Character* pPlayer)
{
    return g_15dffc0[PlayerIndex(pPlayer)];
}

// @func 0x00474f90 sym=_ZN11Unk_14b76585EnterEP9Character
void Unk_14b7658::Enter(Character* pPlayer)
{
    BroadcastNow(0xd6dbcab1);
    sub_04f4bd0(g_0015eed78, 1, 0xe837c56c, 0);
    if (!NetFlag352f() && NetFlag352e())
        sub_0474060(MoveModeOf(pPlayer));
}

// @func 0x004750a0 sym=_ZN11Unk_14b76585vf_08EP9Character
void Unk_14b7658::vf_08(Character* pPlayer)
{
    sub_04740d0(MoveModeOf(pPlayer));
}

// @func 0x004750c0 sym=_ZN11Unk_14b76585vf_10EP9Character
bool Unk_14b7658::vf_10(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (NetFlag352e() && !(UNK_AT(float, pPlayer, 0x28b4) > UNK_AT(float, pPlayer, 0x28bc)) &&
        sub_0473060(pMode))
        return false;
    void* pObj = UNK_AT(void*, pPlayer, 0x1140);
    if (!UNK_VCALL(bool, pObj, 0x50)(pObj))
        return false;
    const bool flag = g_15f5110[0x204] != 0;
    const bool ok = sub_064c120();
    if (flag) {
        if (!ok)
            return false;
        if (sub_0473060(pMode))
            return false;
        return sub_0a7f180(pPlayer, 0xf60bc7de);
    }
    if (!ok)
        return false;
    return sub_0474040(pMode) && sub_0474130(pMode);
}

// @func 0x004751f0 sym=_ZN11Unk_14b76585vf_18Ev
I32 Unk_14b7658::vf_18()
{
    return 9;
}

// @func 0x00475200 sym=_ZN11Unk_14b76585vf_20EP9Character
U32 Unk_14b7658::vf_20(Character* pPlayer)
{
    return g_15dffc8[PlayerIndex(pPlayer)];
}

// @func 0x00475220 sym=_ZN11Unk_14b76585vf_28EP9Character
U32 Unk_14b7658::vf_28(Character* pPlayer)
{
    return g_15dffc8[PlayerIndex(pPlayer)];
}

// @func 0x00475240 sym=_ZN11Unk_14b76585vf_40EP9Character
bool Unk_14b7658::vf_40(Character*)
{
    return true;
}

// @func 0x00475250 sym=_ZN11Unk_14b76b85EnterEP9Character
void Unk_14b76b8::Enter(Character* pPlayer)
{
    if (!NetFlag352f() && NetFlag352e())
        sub_0474060(MoveModeOf(pPlayer));
}

// @func 0x004752f0 sym=_ZN11Unk_14b76b85vf_08EP9Character
void Unk_14b76b8::vf_08(Character* pPlayer)
{
    sub_04740d0(MoveModeOf(pPlayer));
    sub_04740d0(MoveModeOf(pPlayer));
}

// @func 0x00475330 sym=_ZN11Unk_14b76b85vf_10EP9Character
// Accepts after the player's +0x2640 state (kinds 8, 9, 0x12) has lasted the move action
// controller's time (+0x1190 slot +0xb0, float +4, seconds at 300 ticks) under a speed of 30,
// or (kind 10) while the speed is at most 40.  Roles [I].
bool Unk_14b76b8::vf_10(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (!sub_0474040(pMode) || sub_064c2b0() ||
        !UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1140), 0x50)(UNK_AT(void*, pPlayer, 0x1140))) {
        m_startFrame = (I32)0xc0000000;
        return false;
    }
    const float speed = __builtin_fabsf(sub_0566450((U8*)pPlayer + 0x1e20, pPlayer));
    void* pState = UNK_AT(void*, pPlayer, 0x2640);
    I32 kind = -1;
    if (pState != NULL)
        kind = UNK_VCALL(I32, pState, 0x18)(pState);
    if (kind == 0x12 || (kind | 1) == 9) {
        if (!(30.0f > speed))
            return false;
        if (m_startFrame == (I32)0xc0000000)
            m_startFrame = pPlayer->field_b0->m_frame;
        void* pCtrl = UNK_AT(void*, pPlayer, 0x1190);
        const float t = UNK_AT(float, UNK_VCALL(void*, pCtrl, 0xb0)(pCtrl), 4);
        if (!(t >= 0.0f))
            return false;
        return pPlayer->field_b0->m_frame - m_startFrame >= (I32)(t * 300.0f);
    }
    if (kind != 10)
        return false;
    if (speed > 40.0f) {
        m_startFrame = (I32)0xc0000000;
        return false;
    }
    return true;
}

// @func 0x00475450 sym=_ZN11Unk_14b76b85vf_18Ev
I32 Unk_14b76b8::vf_18()
{
    return 10;
}

// @func 0x00475460 sym=_ZN11Unk_14b76b85vf_20EP9Character
U32 Unk_14b76b8::vf_20(Character* pPlayer)
{
    return g_15dffd0[PlayerIndex(pPlayer)];
}

// @func 0x00475480 sym=_ZN11Unk_14b76b85vf_28EP9Character
U32 Unk_14b76b8::vf_28(Character* pPlayer)
{
    return g_15dffd0[PlayerIndex(pPlayer)];
}

// @func 0x004754a0 sym=_ZN11Unk_14b76b85vf_40EP9Character
bool Unk_14b76b8::vf_40(Character*)
{
    return true;
}

// @func 0x004754b0 sym=_ZN11Unk_14b77185EnterEP9Character
void Unk_14b7718::Enter(Character* pPlayer)
{
    BroadcastNow(0xd6dbcab1);
    sub_04f4bd0(g_0015eed78, 1, 0xe837c56c, 0);
    if (!NetFlag352f() && NetFlag352e())
        sub_0474060(MoveModeOf(pPlayer));
}

// @func 0x004755c0 sym=_ZN11Unk_14b77185vf_08EP9Character
void Unk_14b7718::vf_08(Character* pPlayer)
{
    sub_04740d0(MoveModeOf(pPlayer));
}

// @func 0x004755e0 sym=_ZN11Unk_14b77185vf_10EP9Character
bool Unk_14b7718::vf_10(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (NetFlag352e() && !(UNK_AT(float, pPlayer, 0x28b4) > UNK_AT(float, pPlayer, 0x28bc)) &&
        sub_0473060(pMode))
        return false;
    if (!sub_064c1b0())
        return false;
    return sub_0474040(pMode) && sub_0474130(pMode);
}

// @func 0x004756a0 sym=_ZN11Unk_14b77185vf_18Ev
I32 Unk_14b7718::vf_18()
{
    return 8;
}

// @func 0x004756b0 sym=_ZN11Unk_14b77185vf_20EP9Character
U32 Unk_14b7718::vf_20(Character* pPlayer)
{
    return g_15dffc8[PlayerIndex(pPlayer)];
}

// @func 0x004756d0 sym=_ZN11Unk_14b77185vf_28EP9Character
U32 Unk_14b7718::vf_28(Character* pPlayer)
{
    return g_15dffc8[PlayerIndex(pPlayer)];
}

// @func 0x004756f0 sym=_ZN11Unk_14b77185vf_40EP9Character
bool Unk_14b7718::vf_40(Character*)
{
    return true;
}

// @func 0x00475700 sym=_ZN11Unk_14b77785EnterEP9Character
void Unk_14b7778::Enter(Character*)
{
    BroadcastNow(0xd6dbcab1);
    sub_04f4bd0(g_0015eed78, 1, 0xe837c56c, 0);
}

// @func 0x00475790 sym=_ZN11Unk_14b77785vf_10EP9Character
bool Unk_14b7778::vf_10(Character* pPlayer)
{
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (sub_0474040(pMode) && NetFlag352e())
        return false;
    if (!sub_0473060(pMode))
        return false;
    return sub_0474040(pMode);
}

// @func 0x00475830 sym=_ZN11Unk_14b77785vf_18Ev
I32 Unk_14b7778::vf_18()
{
    return 0xd;
}

// @func 0x00475840 sym=_ZN11Unk_14b77785vf_20EP9Character
U32 Unk_14b7778::vf_20(Character* pPlayer)
{
    return g_15dffe0[PlayerIndex(pPlayer)];
}

// @func 0x00475860 sym=_ZN11Unk_14b77785vf_28EP9Character
U32 Unk_14b7778::vf_28(Character* pPlayer)
{
    return g_15dffe0[PlayerIndex(pPlayer)];
}

// @func 0x00475880 sym=_ZN11Unk_14b77785vf_38EP9Character
bool Unk_14b7778::vf_38(Character*)
{
    return true;
}

// @func 0x00475890 sym=_ZN11Unk_14b77785vf_40EP9Character
bool Unk_14b7778::vf_40(Character*)
{
    return true;
}

// @func 0x004758a0 sym=_ZN11Unk_14b77d85EnterEP9Character
void Unk_14b77d8::Enter(Character* pPlayer)
{
    BroadcastNow(0x93520674);
    void* pObj = UNK_AT(void*, pPlayer, 0x1088);
    if (UNK_VCALL(bool, pObj, 0xc8)(pObj)) {
        pObj = UNK_AT(void*, pPlayer, 0x1088);
        UNK_VCALL(void, pObj, 0x1a8)(pObj);
    }
}

// @func 0x00475c40 sym=_ZN11Unk_14b77d85vf_18Ev
I32 Unk_14b77d8::vf_18()
{
    return 0xf;
}

// @func 0x00475c50 sym=_ZN11Unk_14b77d85vf_20EP9Character
U32 Unk_14b77d8::vf_20(Character* pPlayer)
{
    U32 result = 0xd0322da9;   // Q14: one result register with branches, as the original (not a cmov)
    if (sub_0649970() != 0 || sub_0474040(MoveModeOf(pPlayer)))
        result = 0x9cd84598;
    return result;
}

// @func 0x00475c90 sym=_ZN11Unk_14b77d85vf_28EP9Character
U32 Unk_14b77d8::vf_28(Character*)
{
    return 0xd0322da9;
}

// @func 0x00476120 sym=_ZN11Unk_14b78385EnterEP9Character
void Unk_14b7838::Enter(Character* pPlayer)
{
    if (pPlayer != NULL && UNK_AT(void*, pPlayer, 0x11a0) != NULL && sub_07dcc00(pPlayer) != NULL) {
        void* pObj = UNK_AT(void*, pPlayer, 0x11a0);
        const U32 setId = UNK_VCALL(U32, pObj, 0x128)(pObj);
        if (setId != 0)
            Overlays(pPlayer)->sub_09ee180(setId, false);
    }
}

// @func 0x00476180 sym=_ZN11Unk_14b78385vf_08EP9Character
void Unk_14b7838::vf_08(Character* pPlayer)
{
    if (pPlayer != NULL && sub_07dcc00(pPlayer) != NULL) {
        void* pCtrl = UNK_AT(void*, pPlayer, 0x1190);
        if (pCtrl != NULL)
            UNK_VCALL(void, pCtrl, 0xa0)(pCtrl);
        Overlays(pPlayer)->sub_09ee180(sub_04b0050("carry-move-default"), false);
    }
}

// @func 0x004761f0 sym=_ZN11Unk_14b78385vf_10EP9Character
bool Unk_14b7838::vf_10(Character* pPlayer)
{
    const bool inState = sub_0a7f180(pPlayer, 0xd5e3b1db) || sub_0a7f180(pPlayer, 0x5146cdef);
    void* pObj = UNK_AT(void*, pPlayer, 0x11a0);
    const bool c = UNK_VCALL(bool, pObj, 0xb0)(pObj);
    if (!inState && !c) {
        if (!sub_0a7f180(pPlayer, 0x8772b249))
            return false;
        pObj = UNK_AT(void*, pPlayer, 0x11a0);
        return UNK_VCALL(bool, pObj, 0x158)(pObj);
    }
    return !c;
}

// @func 0x00476270 sym=_ZN11Unk_14b78385vf_18Ev
I32 Unk_14b7838::vf_18()
{
    return 0x10;
}

// @func 0x00476280 sym=_ZN11Unk_14b78385vf_20EP9Character
U32 Unk_14b7838::vf_20(Character* pPlayer)
{
    void* pObj = UNK_AT(void*, pPlayer, 0x11a0);
    return UNK_VCALL(U32, pObj, 0x118, void*)(pObj, MoveModeOf(pPlayer));
}

// @func 0x004762a0 sym=_ZN11Unk_14b78385vf_28EP9Character
U32 Unk_14b7838::vf_28(Character* pPlayer)
{
    void* pObj = UNK_AT(void*, pPlayer, 0x11a0);
    return UNK_VCALL(U32, pObj, 0x120, void*)(pObj, MoveModeOf(pPlayer));
}

// @func 0x004762c0 sym=_ZN11Unk_14b78385vf_38EP9Character
bool Unk_14b7838::vf_38(Character* pPlayer)
{
    if (sub_0473060(MoveModeOf(pPlayer)))
        return true;
    return false;
}

// @func 0x00476300 sym=_ZN11Unk_14b78985vf_10EP9Character
bool Unk_14b7898::vf_10(Character* pPlayer)
{
    void* pObj = UNK_AT(void*, pPlayer, 0x1140);
    if (UNK_VCALL(bool, pObj, 0x38)(pObj))
        return true;
    pObj = UNK_AT(void*, pPlayer, 0x1198);
    if (UNK_VCALL(bool, pObj, 0x58)(pObj))
        return true;
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (sub_0474040(pMode) && NetFlag352e()) {
        if (UNK_AT(float, pPlayer, 0x28b4) > UNK_AT(float, pPlayer, 0x28bc))
            return false;
        return sub_0473060(pMode);
    }
    pObj = UNK_AT(void*, pPlayer, 0x1140);
    if (UNK_VCALL(bool, pObj, 0x40)(pObj))
        return false;
    return sub_0473060(pMode);
}

// @func 0x004763f0 sym=_ZN11Unk_14b78985vf_18Ev
I32 Unk_14b7898::vf_18()
{
    return 0xb;
}

// @func 0x00476400 sym=_ZN11Unk_14b78985vf_20EP9Character
U32 Unk_14b7898::vf_20(Character* pPlayer)
{
    return g_15dffd8[PlayerIndex(pPlayer)];
}

// @func 0x00476420 sym=_ZN11Unk_14b78985vf_28EP9Character
U32 Unk_14b7898::vf_28(Character* pPlayer)
{
    return g_15dffd8[PlayerIndex(pPlayer)];
}

// @func 0x00476440 sym=_ZN11Unk_14b78985vf_38EP9Character
bool Unk_14b7898::vf_38(Character*)
{
    return true;
}

// @func 0x00476450 sym=_ZN11Unk_14b78f85EnterEP9Character
void Unk_14b78f8::Enter(Character*)
{
    sub_0a9d180(g_178c858, 0);
    Unk_SpawnInfo_14d83b8 info(0x94bd6bb, 0);
    sub_0a80bb0(&info, NULL);
    sub_0723b60(&g_1622210, 0xf99cfcbe);
}

// @func 0x004764b0 sym=_ZN11Unk_14b78f85vf_08EP9Character
void Unk_14b78f8::vf_08(Character* pPlayer)
{
    Disable(g_178c858, 0);
    Unk_SpawnInfo_14d83b8 info(0xe486b2fc, 0);
    sub_0a80bb0(&info, NULL);
    sub_0723b60(&g_1622210, 0);
    Unk_PlayerMoveMode* pMode = MoveModeOf(pPlayer);
    if (pMode->field_165)
        sub_0473330(pMode);
    pMode->field_165 = false;
}

// @func 0x00476550 sym=_ZN11Unk_14b78f85vf_10EP9Character
bool Unk_14b78f8::vf_10(Character* pPlayer)
{
    return MoveModeOf(pPlayer)->field_165;
}

// @func 0x00476560 sym=_ZN11Unk_14b78f85vf_18Ev
I32 Unk_14b78f8::vf_18()
{
    return 0xc;
}

// @func 0x00476570 sym=_ZN11Unk_14b78f85vf_20EP9Character
U32 Unk_14b78f8::vf_20(Character* pPlayer)
{
    Unk_ProcessHandle h;
    h.m_pRec = pPlayer != NULL ? pPlayer->m_pHandle : NULL;
    h.m_id = pPlayer != NULL ? pPlayer->field_8c : 0;
    if (g_151dbf8.sub_038d380(0x9522c613, h, NULL))
        return g_15dffd8[PlayerIndex(pPlayer)];
    return 0x9dd0f896;
}

// @func 0x004765d0 sym=_ZN11Unk_14b78f85vf_28EP9Character
U32 Unk_14b78f8::vf_28(Character* pPlayer)
{
    Unk_ProcessHandle h;
    h.m_pRec = pPlayer != NULL ? pPlayer->m_pHandle : NULL;
    h.m_id = pPlayer != NULL ? pPlayer->field_8c : 0;
    if (g_151dbf8.sub_038d380(0x9522c613, h, NULL))
        return g_15dffd8[PlayerIndex(pPlayer)];
    return 0x9dd0f896;
}

// @func 0x00476630 sym=_ZN11Unk_14b78f85vf_48EP9Character
bool Unk_14b78f8::vf_48(Character*)
{
    return true;
}

// @func 0x00476640 sym=_ZN11Unk_14b79585EnterEP9Character
void Unk_14b7958::Enter(Character* pPlayer)
{
    BroadcastNow(0x3d2e9e90);
    Overlays(pPlayer)->sub_09ee180(sub_04b0050("melee-in-melee"), false);
}

// @func 0x004766e0 sym=_ZN11Unk_14b79585vf_08EP9Character
void Unk_14b7958::vf_08(Character* pPlayer)
{
    Overlays(pPlayer)->sub_09ee180(sub_04b0050("melee-default"), false);
}

// @func 0x00476710 sym=_ZN11Unk_14b79585vf_10EP9Character
// Response of the player to event 0xf781b021 (no sender), as a bool.
bool Unk_14b7958::vf_10(Character* pPlayer)
{
    Unk_ProcessHandleRec* pRec = pPlayer != NULL ? pPlayer->m_pHandle : NULL;
    const U32 pid = pPlayer != NULL ? pPlayer->field_8c : 0;
    // Q14: ret declared first and the types cleared before the values give the original's frame
    // layout and store order.
    Unk_BoxedValue ret;
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0; p0.m_value = 0;
    p1.m_type = 0; p1.m_value = 0;
    p2.m_type = 0; p2.m_value = 0;
    p3.m_type = 0; p3.m_value = 0;
    sub_0a71ca0(&ret, NULL, 0, 0xf781b021, pRec, pid, &p0, &p1, &p2, &p3);
    return ret.m_type != 0 && *(const U8*)&ret.m_value;
}

// @func 0x004767c0 sym=_ZN11Unk_14b79585vf_18Ev
I32 Unk_14b7958::vf_18()
{
    return 6;
}

// @func 0x004767d0 sym=_ZN11Unk_14b79585vf_20EP9Character
U32 Unk_14b7958::vf_20(Character*)
{
    return 0x2565bfed;
}

// @func 0x004767e0 sym=_ZN11Unk_14b79585vf_28EP9Character
U32 Unk_14b7958::vf_28(Character*)
{
    return 0x3862e064;
}

// @func 0x004767f0 sym=_ZN11Unk_14b79b85vf_10EP9Character
bool Unk_14b79b8::vf_10(Character* pPlayer)
{
    void* pObj = UNK_AT(void*, pPlayer, 0x11d8);
    if (UNK_VCALL(bool, pObj, 0x58)(pObj))
        return false;
    const bool a = sub_0a7f180(pPlayer, 0x9a3985af);
    bool b;
    if (sub_0a7f180(pPlayer, 0xf60bc7de) && sub_0a7f1b0(pPlayer, 0x9a3985af))
        b = pPlayer->vf_b0().m_value < 0x1c2;
    else
        b = false;
    return a | b;
}

// @func 0x00476880 sym=_ZN11Unk_14b79b85vf_18Ev
I32 Unk_14b79b8::vf_18()
{
    return 0x12;
}

// @func 0x00476890 sym=_ZN11Unk_14b79b85vf_20EP9Character
U32 Unk_14b79b8::vf_20(Character*)
{
    return 0xf5fdd558;
}

// @func 0x004768a0 sym=_ZN11Unk_14b79b85vf_28EP9Character
U32 Unk_14b79b8::vf_28(Character*)
{
    return 0xf5fdd558;
}

// @func 0x004768b0 sym=_ZN11Unk_14b79b85vf_40EP9Character
bool Unk_14b79b8::vf_40(Character*)
{
    return true;
}

// @func 0x00476e70 sym=_Z11sub_0476e70v
__attribute__((constructor)) void sub_0476e70()
{
    g_15dff58=0;
    g_15dff60=0xb5ed2dac;
    g_15dff64=0xe944aa9f;
    g_15dff5c=0x25a767cf;
    g_15dff68=0xe93272d5;
    g_15dff6c=0xd5e82bf7;
    g_15dff70=0xaf6bff54;
    g_15dff74=0xa5d81ae4;
    g_15dff78=0xf9262485;
    g_15dff7c=0xcff95c19;
    g_15dff80=0x2bbd8499;
    g_15dff84=0x92120d25;
    g_15dff88=g_15dff8c=0;
}

namespace {
using Curve=Unk_CatmullRom;
using Vec=Unk_Vec4;
Curve* g_15e0000[32];

float balanceDot(__m128 a,__m128 b) {return UnkV_Dot3(a,b)[0];}
float balanceLength(__m128 v) {return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0];}
__m128 balanceUnit(__m128 v,__m128 fallback) {return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);}
Vec balancePoint(Curve* spline,float t)
{
    auto param=balanceParam(spline,t);
    return sub_0786340(spline,param.m_segment,param.m_t);
}
Vec balanceTangent(Curve* spline,float t)
{
    auto param=balanceParam(spline,t);
    return sub_0786720(spline,param.m_segment,param.m_t);
}

bool projectOnSpan(const Vec& pos,const Vec& a,const Vec& b,Vec& near,Vec& tangent)
{
    auto span=b.m-a.m;
    auto axis=balanceUnit(span,_mm_set_ss(1));
    float t=balanceDot(pos.m-a.m,axis);
    near=t>balanceLength(span)?b.m:t>0?a.m+axis*_mm_set1_ps(t):a.m;
    if(balanceLength(near.m-a.m)<.2f || balanceLength(near.m-b.m)<.2f ||
       !(balanceLength(near.m-pos.m)<1.f)) return false;
    tangent=balanceUnit(span,_mm_setzero_ps());
    return true;
}
}

// @func 0x00475ca0
I32 GetNearbyBalanceSplines(Unk_14b77d8*,Vec pos,I32 count,Curve*** list,bool includeEnds,float radius)
{
    I32 n=0;
    for(I32 i=0;i<count;++i) {
        auto* spline=(*list)[i];
        auto nearest=balancePoint(spline,sub_0787b80(spline,&pos,-1,nullptr));
        if(!includeEnds) {
            Vec a=balancePoint(spline,0);
            Vec b=balancePoint(spline,1);
            if(balanceLength(nearest.m-a.m)<.2f || balanceLength(nearest.m-b.m)<.2f) continue;
        }
        float distance=balanceLength(nearest.m-pos.m);
        float fallback=1;
        const float* width=&fallback;
        if(auto* data=spline->m_pData) {
            if(auto* entry=sub_07a3700(0x97823b33,data->m_numTags,data->m_tags))
                width=sub_07a3790(entry,&fallback);
        }
        if((radius>0?radius:*width)>distance) {
            g_15e0000[n++]=spline;
            RECON_ASSERT(n<32,"numApplySplines < kMaxApplySplines",PLAYER_MOVE_MODE_FILE,
                         "GetNearbyBalanceSplines",756);
        }
    }
    *list=g_15e0000;
    return n;
}

// @func 0x00476010
bool sub_0476010(Unk_14b77d8*,Character* player,Vec* a,Vec* b)
{
    if(!sub_07f9950((const Unk_NdPlayerCollision*)((U8*)player+0x1e30))) return false;
    auto& h=UNK_AT(Unk_ProcessHandle,player,0x1fd0);
    Process* p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    if(!p || UNK_AT(U32,p,0x30)!=0x310f465e) return false;
    auto* obj=sub_02c1ad0(p);
    if(!UNK_VCALL(bool,obj,0x3e8)(obj) || !UNK_VCALL(bool,obj,0x3f0)(obj)) return false;
    sub_02ce1f0(obj,a,b);
    return true;
}

// @func 0x00475940 sym=_ZN11Unk_14b77d85vf_10EP9Character
bool Unk_14b77d8::vf_10(Character* player)
{
    Vec pos=player->m_boundFrame.GetLocatorWs().m_pos;
    Curve* found[512];
    int count=sub_07827b0(&g_1643670,pos,found,512,0xd8e10df,0,1.5f);
    Curve** list=found;
    if(GetNearbyBalanceSplines(this,pos,count,&list,false,1)>0) return true;
    Vec a=_mm_setzero_ps(),b=_mm_setzero_ps(),near,tangent;
    return sub_0476010(this,player,&a,&b) && projectOnSpan(pos,a,b,near,tangent);
}

namespace {
Curve* selectBalanceCurve(Curve** list,int count,const Vec& pos,const Vec& direction)
{
    Curve* selected=nullptr;
    float best=__FLT_MAX__;
    for(int i=0;i<count;++i) {
        float t=sub_0787b80(list[i],&pos,-1,nullptr);
        auto diff=balancePoint(list[i],t).m-pos.m;
        diff[1]=0;
        float distance=balanceLength(diff);
        auto tangent=balanceTangent(list[i],t);
        if(distance<1) {
            float cost=1-__builtin_fabsf(balanceDot(tangent.m,direction.m));
            if(cost<best) {
                best=cost;
                selected=list[i];
            }
        }
    }
    return selected;
}
}

// @func 0x004768c0
void sub_04768c0(Unk_14b77d8*,Character* player,Vec* direction,U32* output,bool* nearEnd,
                 const Vec* pos,const Vec* nearest,const Vec* start,const Vec* end,
                 const Vec* tangent,float low,float high)
{
    auto fallback=_mm_setr_ps(0,0,1,0);
    auto forward=balanceUnit(tangent->m,fallback);
    auto side=balanceUnit(_mm_setr_ps(-forward[2],0,forward[0],0),fallback);
    float lateral=balanceDot(side,direction->m);
    float along=balanceDot(forward,direction->m);
    float absSide=__builtin_fabsf(lateral);
    float t=(absSide-low)/(high-low);
    t=t>0?t:0;
    t=t<1?t:1;
    float response=absSide<low?0.f:(1-t)*10+t*20;
    if(along<0?lateral>0:lateral<0) response=-response;
    __builtin_memcpy(output,&response,4);
    auto offset=nearest->m-pos->m;
    offset[1]=0;
    float da=balanceLength(start->m-pos->m);
    float db=balanceLength(end->m-pos->m);
    bool limit=(da<db?da:db)<1;
    bool correct=true,restrictMotion=true;
    if(limit) {
        *output=0;
        *nearEnd=true;
        if(!(balanceDot(offset,direction->m)>0)) {
            if(balanceLength(tangent->m)<.25f) correct=false;
            else restrictMotion=false;
        }
    }
    if(restrictMotion)
        direction->m=balanceUnit(direction->m-side*_mm_set1_ps(lateral),direction->m);
    if(correct) {
        Vec origin=player->m_boundFrame.GetLocatorWs().m_pos;
        float displacement=balanceDot(offset,side);
        Vec next=origin.m+side*_mm_set1_ps(GetProcessDeltaTime()*displacement*4);
        player->sub_07cde20(next);
    }
}

// @func 0x00473440
Vec sub_0473440(Unk_14b77d8* mode,Character* player,Vec pos,Vec direction,U32* output,
                bool,bool* nearEnd,float low,float high)
{
    *nearEnd=false;
    Curve* found[512];
    int count=sub_07827b0(&g_1643670,pos,found,512,0xd8e10df,0,1.5f);
    Curve** list=found;
    count=GetNearbyBalanceSplines(mode,pos,count,&list,false,1);
    Vec ahead=pos.m+direction.m*_mm_set1_ps(.25f);
    Vec a,b,near,tangent;
    if(count>0) {
        auto* spline=selectBalanceCurve(list,count,pos,direction);
        if(!spline) return direction;
        float t=sub_0787b80(spline,&ahead,-1,nullptr);
        near=balancePoint(spline,t);
        tangent=balanceTangent(spline,t);
        tangent.m[1]=0;
        a=balancePoint(spline,0);
        b=balancePoint(spline,1);
    } else {
        a=b=_mm_setzero_ps();
        if(!sub_0476010(mode,player,&a,&b) || !projectOnSpan(ahead,a,b,near,tangent)) return direction;
    }
    sub_04768c0(mode,player,&direction,output,nearEnd,&pos,&near,&a,&b,&tangent,low,high);
    return direction;
}

// @func 0x00473370
Vec sub_0473370(Unk_PlayerMoveMode* self,const Vec* pos,const Vec* direction,U32* out,
                bool moving,bool* nearEnd,float low,float high)
{
    for(U32 i=0;i<self->m_numMoveModes;++i) {
        if(self->m_moveModes[i]->vf_18()==15)
            return sub_0473440((Unk_14b77d8*)self->m_moveModes[i],self->m_pPlayer,*pos,*direction,
                               out,moving,nearEnd,low,high);
    }
    return _mm_setzero_ps();
}

// @func 0x00473bf0
Vec sub_0473bf0(Unk_14b77d8* mode,Vec pos,Vec direction,U32*,bool,float,float)
{
    Curve* found[512];
    int count=sub_07827b0(&g_1643670,pos,found,512,0xd8e10df,0,1.5f);
    Curve** list=found;
    count=GetNearbyBalanceSplines(mode,pos,count,&list,false,1);
    auto* spline=selectBalanceCurve(list,count,pos,direction);
    if(!spline) return direction;
    float t=sub_0787b80(spline,&pos,-1,nullptr);
    balancePoint(spline,t);
    Vec axis=balanceTangent(spline,t);
    axis.m[1]=0;
    axis.m=balanceUnit(axis.m,_mm_setr_ps(0,0,1,0));
    float sign=balanceDot(axis.m,direction.m);
    return axis.m*_mm_set1_ps(sign>=0?1.f:sign<0?-1.f:0.f);
}

// @func 0x00473b30
Vec sub_0473b30(Unk_PlayerMoveMode* self,const Vec* pos,const Vec* direction,U32* out,
                bool moving,float low,float high)
{
    for(U32 i=0;i<self->m_numMoveModes;++i) {
        if(self->m_moveModes[i]->vf_18()==15)
            return sub_0473bf0((Unk_14b77d8*)self->m_moveModes[i],*pos,*direction,out,moving,low,high);
    }
    return _mm_setzero_ps();
}
