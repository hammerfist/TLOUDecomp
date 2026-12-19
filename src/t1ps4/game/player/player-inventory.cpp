// t1ps4/src/game/player/player-inventory.cpp (TU 464, 0x459950..0x4678d5, 161 functions).
// Reconstruction by play-8.  Path: the __FILE__ string of this TU's asserts (Init 0x45b630,
// EventHandler 0x466f40).
//
//  * ProcessInventoryBackPack (type record g_15dfc50, parent NdSimpleObject, 0x440 bytes, vtable
//    0x14b5cd8, 209 slots): the backpack prop shown while the inventory is open; states "Active"
//    (g_15dfce0) and "Net" (g_15dfd00).
//  * Unk_14b6400 (named after its vtable, 77 slots, 0x510 bytes): the inventory move action
//    controller at player +0x11c0, created by sub_0459a50.  Holds the item store (TU 92,
//    Unk_InvStore) at +0x208, the menu selection at +0x3e0, the known-recipe mask and the 32 upgrade
//    levels.
//  * Unk_InventoryCloseAction (vtable 0x14b6678, 0x60 bytes): the common action that puts the
//    backpack away (channel 1, id 4).
//  * Player states "Inventory" (g_15dfd20) and "InventoryFail" (g_15dfd40).
//  * A script observer (g_15dfc18, vtable 0x14b6790) that refills the store when the item table is
//    reloaded [I].
//
// 129 of the 161 functions are reconstructed.  UNRESOLVED (declared only, no body here): vf_40 0x45c590
// (open), vf_48 0x45d850 (update), vf_50 0x45f140 (closed), vf_58 0x45fa40, vf_60 0x45fa80 (close), vf_188
// 0x461aa0 (HUD state), 0x466250, the close action 0x4663e0..0x466870, 0x4669f0, 0x466b50 (craft), the
// Player states 0x466f10..0x4672b0 and 0x467490..0x4675b0, the observer callback 0x467410 and the static
// initialiser 0x4675e0 (so the records and the observer below are not registered by this file yet).
//
// The menu pages are ids: 0x730d98ff craft, 0xdcfb0bb2 upgrades, 0xeab3b071 workbench, 0xf5c07c3a
// collectibles, 0xae4531e0 network store (roles [I] from their data).  DC tables: unk/game-player.h,
// section play-8.
//
// Names with evidence: ProcessInventoryBackPack / Active / Net, Player / Inventory / InventoryFail
// (registration strings), Init, EventHandler (assert function names).  Other names are placeholders
// or INFERRED roles.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/bound-frame.h"
#include "unk/anim-layer.h"
#include "unk/camera.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"
#include "unk/ndlib-gui.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"
#include "unk/script.h"
#include "unk/state-script.h"
#include "unk/startup.h"
#include "unk/facts.h"
#include "unk/common-audio.h"
#include "unk/sfx-process.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/game-weapon.h"
#include "unk/game-net.h"
#include "unk/game-hud.h"
#include "unk/game-faction.h"
#include "unk/game-interactable.h"
#include "unk/game-trophy.h"
#include "unk/gamelib-player.h"
#include "unk/gamelib-script.h"
#include "unk/gamelib-tasks.h"
#include "unk/joint-modifiers.h"
#include "unk/level.h"
#include "unk/movie.h"
#include "unk/nd-message-manager.h"
#include "unk/ndphys.h"
#include "unk/render.h"
#include "unk/save.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-inventory.cpp";

// Page ids of the menu (sub_045b020).
enum : U32
{
    kPageCraft       = 0x730d98ff,
    kPageUpgrade     = 0xdcfb0bb2,   // also the id of the item that pays kind 1 upgrades
    kPageWorkbench   = 0xeab3b071,
    kPageCollectible = 0xf5c07c3a,
    kPageNetStore    = 0xae4531e0,
};

// ---------------------------------------------------------------------------
// The backpack process.
// ---------------------------------------------------------------------------
class ProcessInventoryBackPack : public NdSimpleObject
{
public:
    ProcessInventoryBackPack() : m_pTarget(NULL), m_targetId(0), m_attach(false) {}
    virtual ~ProcessInventoryBackPack();
    virtual void vf_58();                             // +0x058 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 'Init' [N]
    virtual void vf_78(Unk_Event* pEvent);            // +0x078
    virtual U32  vf_260();                            // +0x260
    virtual bool vf_480(U64 a1);                      // +0x480
    virtual bool vf_490(U64 a1);                      // +0x490
    virtual U32  vf_4a0();                            // +0x4a0
    virtual void vf_680();                            // +0x680 request "Net"

    class Active;
    class Net;

    // 0x410: the tail of NdSimpleObject is fully used.
    Unk_ProcessHandleRec* m_pTarget;    // +0x410 [V 0x45bb7f] the player's handle [I]
    U32                   m_targetId;   // +0x418 [V]
    U8                    pad_41c[4];
    bool                  m_attach;     // +0x420 [V 0x45bbd0] Active follows the target's attach point
    U8                    pad_421[0x1f];
};
static_assert(sizeof(ProcessInventoryBackPack) == 0x440, "ProcessInventoryBackPack size");

class ProcessInventoryBackPack::Active : public NdDrawableObject::Active   // vtable 0x14b6370
{
public:
    virtual ~Active();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};
class ProcessInventoryBackPack::Net : public NdDrawableObject::Active      // vtable 0x14b63b8
{
public:
    virtual ~Net();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// ---------------------------------------------------------------------------
// The inventory controller.  File-local layouts (the HUD reads its own copy, 0x45ae10).
// ---------------------------------------------------------------------------
// Frame stamp: zeroed by the constructor (the stores are separate dwords) [V 0x459a9d..0x459adb].
struct Unk_InvStamp
{
    I32 m_value;
    Unk_InvStamp() : m_value(0) {}
};
// Menu selection: copied field by field to the HUD state [V 0x45ae2f..0x45aeb4].
struct Unk_InvSelection
{
    U32          m_recipe;       // +0x00 [V] recipe index
    I32          m_category;     // +0x04 [V] collectible category
    I32          m_entry;        // +0x08 [V] collectible in the category, -1 none
    bool         m_viewing;      // +0x0c [V] collectible viewer open [I]
    bool         m_0d;           // +0x0d [V]
    bool         m_0e;           // +0x0e [V] viewer opened by the inventory itself [I]
    bool         m_0f;           // +0x0f [V] animation set 'inventory-immediate-lookat' [N]
    I32          m_10;           // +0x10 [V] last viewed collectible, -1 none
    U8           m_14;           // +0x14 [V]
    bool         m_15;           // +0x15 [V]
    I32          m_18;           // +0x18 [V]
    Unk_InvStamp m_1c;           // +0x1c [V]
    I32          m_20;           // +0x20 [V]
    Unk_InvStamp m_24;           // +0x24 [V]
    int8_t       m_28;           // +0x28 [V]
    Unk_InvStamp m_2c;           // +0x2c [V]
    I32          m_row;          // +0x30 [V]
    Unk_InvStamp m_rowStamp;     // +0x34 [V]
    I32          m_col;          // +0x38 [V]
    Unk_InvStamp m_colStamp;     // +0x3c [V]
    int8_t           m_page;         // +0x40 [V] index into the page list of sub_045b020
    Unk_InvStamp m_pageStamp;    // +0x44 [V]
    int8_t           m_pageDir;      // +0x48 [V] +1 / -1

    Unk_InvSelection() : m_entry(-1), m_14(0) {}
};
static_assert(sizeof(Unk_InvSelection) == 0x4c, "Unk_InvSelection size");

struct Unk_SphereCastJobMember
{
    Unk_SphereCastJobMember() { sub_0936f00((Unk_CastJob*)m_job); }
    ~Unk_SphereCastJobMember() { sub_0927c10((Unk_CastJob*)m_job); }
    U8 m_job[0xd0];
};

// Purchase asked for by sub_045ab00.
struct Unk_InvPurchase
{
    U32 m_id;      // +0x00
    I32 m_04;      // +0x04 0 weapon upgrade, -1 ammo
    I32 m_cost;    // +0x08
    int8_t  m_0c;      // +0x0c new level, or ammo amount
};

class Unk_14b6400 : public MoveActionController
{
public:
    virtual ~Unk_14b6400();                                                       // +0x00 0x45bfc0 / 0x45c010
    virtual void          vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);      // +0x18
    virtual void          vf_30(Character* pPlayer, const U8* pSave);             // +0x30 (re)initialise
    virtual void          vf_38(Character* pPlayer, const void* pSave, const void* pSave2);   // +0x38 fill the store
    virtual void          vf_40();                                                // +0x40 open
    virtual void          vf_48();                                                // +0x48 update
    virtual void          vf_50();                                                // +0x50 closed
    virtual bool          vf_58();                                                // +0x58 still busy
    virtual void          vf_60(bool back);                                       // +0x60 close, or leave the viewer
    virtual void          vf_68();                                                // +0x68
    virtual void          vf_70();                                                // +0x70 camera
    virtual bool          vf_78();                                                // +0x78
    virtual I32           vf_80(U32 id, I32 count, bool quiet, bool sound, bool learn);   // +0x80 add
    virtual I32           vf_88(U32 category, I32 count, bool c);                 // +0x88
    virtual bool          vf_90(const Unk_InvRecipe* pRecipe, bool equip);        // +0x90 apply a recipe
    virtual I32           vf_98(U32 id, I32 count);                               // +0x98 remove
    virtual void          vf_a0(U32 id, U16 count);                               // +0xa0
    virtual I32           vf_a8(U32 id);                                          // +0xa8 count
    virtual U32           vf_b0(I32 slot);                                        // +0xb0
    virtual I32           vf_b8(U32 id);                                          // +0xb8 capacity
    virtual I32           vf_c0(U32 id);                                          // +0xc0
    virtual U32           vf_c8();                                                // +0xc8 selected recipe
    virtual const U16*    vf_d0();                                                // +0xd0
    virtual void          vf_d8();                                                // +0xd8
    virtual bool          vf_e0();                                                // +0xe0 may open
    virtual bool          vf_e8(U32 id);                                          // +0xe8
    virtual bool          vf_f0(U32 kind);                                        // +0xf0
    virtual bool          vf_f8(U32 id);                                          // +0xf8
    virtual I32           vf_100();                                               // +0x100
    virtual U32           vf_108(U32 id);                                         // +0x108 next item
    virtual U32           vf_110(U32 id);                                         // +0x110 previous item
    virtual bool          vf_118(U32 id);                                         // +0x118 craftable, by id
    virtual bool          vf_120(const Unk_InvRecipe* pRecipe);                   // +0x120 craftable
    virtual void          vf_128();                                               // +0x128 craft the selection
    virtual float         vf_130();                                               // +0x130 progress
    virtual int8_t*           vf_138();                                               // +0x138 upgrade levels
    virtual bool          vf_140(const Unk_InvItem* pItem);                       // +0x140
    virtual bool          vf_148(const Unk_InvItem* pItem);                       // +0x148
    virtual void          vf_150(U8* pSave);                                      // +0x150 save
    virtual void          vf_158();                                               // +0x158
    virtual const Unk_InvRecipe* vf_160(U32 index);                               // +0x160 known recipe
    virtual U32           vf_168();                                               // +0x168 recipe count
    virtual Process*      vf_170();                                               // +0x170
    virtual bool          vf_178(U32 id, bool b);                                 // +0x178 learn a recipe
    virtual bool          vf_180(U32 id);                                         // +0x180 recipe known
    virtual void          vf_188(U8* pOut);                                       // +0x188 fill the HUD state
    virtual I32           vf_190(U32 kind);                                       // +0x190
    virtual const Unk_InvUpgrade* vf_198(I32 n, U32 kind, U32* pIndex);           // +0x198
    virtual Unk_InvStore* vf_1a0();                                               // +0x1a0
    virtual Unk_InvStore* vf_1a8();                                               // +0x1a8
    virtual U32           vf_1b0();                                               // +0x1b0 recipe mask
    virtual bool          vf_1b8(I32 n, U32 kind);                                // +0x1b8
    virtual bool          vf_1c0(I32 n, U32 kind);                                // +0x1c0
    virtual void          vf_1c8(U32 id, int8_t level);                               // +0x1c8
    virtual void          vf_1d0(U32 index, int8_t level);                            // +0x1d0
    virtual I32           vf_1d8(U32 id);                                         // +0x1d8
    virtual I32           vf_1e0(U32 index);                                      // +0x1e0
    virtual const Unk_InvUpgrade* vf_1e8(U32 id, U32* pIndex);                    // +0x1e8
    virtual void          vf_1f0();                                               // +0x1f0
    virtual void          vf_1f8();                                               // +0x1f8
    virtual void          vf_200();                                               // +0x200 enter the workbench
    virtual void          vf_208();                                               // +0x208 leave the workbench
    virtual bool          vf_210(float f);                                        // +0x210 update the workbench
    virtual bool          vf_218();                                               // +0x218 workbench open
    virtual void          vf_220(Process* p);                                     // +0x220
    virtual void          vf_228(Process* p);                                     // +0x228
    virtual void          vf_230();                                               // +0x230
    virtual void          vf_238(U32 id);                                         // +0x238
    virtual void          vf_240(I32 mode);                                       // +0x240
    virtual I32           vf_248();                                               // +0x248
    virtual bool          vf_250();                                               // +0x250
    virtual float         vf_258(U32 id, float def);                              // +0x258
    virtual float         vf_260(U32 id);                                         // +0x260

    // Non-virtual members.
    void sub_0462d80(Unk_Joypad* pPad);                           // 0x462d80 menu input
    void sub_0462f50(Unk_Joypad* pPad, Unk_InvSelection* pSel);   // 0x462f50 craft page
    void sub_0463510(Unk_Joypad* pPad, Unk_InvSelection* pSel);   // 0x463510 upgrade page
    void sub_04638d0(Unk_Joypad* pPad, Unk_InvSelection* pSel);   // 0x4638d0 collectible page
    void sub_0464e40(Unk_Joypad* pPad, Unk_InvSelection* pSel);   // 0x464e40 network store page
    bool sub_0464f90(Unk_Joypad* pPad, Unk_InvSelection* pSel);   // 0x464f90 workbench page
    void sub_0465dd0(const void* pSlot);                          // 0x465dd0 buy ammo for a weapon slot
    bool sub_0465f10(U32 weaponId, Character* pPlayer);           // 0x465f10 the weapon is fully upgraded
    bool sub_0466030(const Unk_InvUpgrade* pUpgrade, I32 index);  // 0x466030 buy an upgrade level
    // INFERRED inline helpers of the pages.
    void StartSound(StringId32 id);
    bool QueueDialog(const Unk_InvSelection* pSel);
    void QueueDialogOf(const Unk_InvSelection* pSel);
    void EntryChanged(Unk_InvSelection* pSel, void* pViewer, bool next);
    void sub_0466250();                                           // 0x466250 create the close action
    void sub_04669f0();                                           // 0x4669f0 kick the camera sphere cast
    void sub_0466b50(U32 index);                                  // 0x466b50 craft recipe index

    // INFERRED inline helpers (NewMove is defined with vf_40).
    void            SetState(U32 state)
    {
        m_state = state;
        m_stateStamp.m_value = UNK_AT(I32, UNK_AT(void*, m_pOwner, 0xb0), 0x10);
    }
    Unk_CommonMove* NewMove() const;
    void            AddAction(Unk_CommonAction* pAction) { sub_07f4cd0(0, pAction); }

    bool                    m_128;           // +0x128 [V] an item was crafted
    U8                      pad_129[7];
    Unk_SphereCastJobMember m_castJob;       // +0x130 [V] camera probe
    bool                    m_200;           // +0x200 [V] cast result valid
    bool                    m_201;           // +0x201 [V] cast result
    U8                      pad_202[2];
    I32                     m_mode;          // +0x204 [V] 0 backpack, 1 weapons [I]
    Unk_InvStore            m_store;         // +0x208 [V]
    Unk_InvSelection        m_sel;           // +0x3e0 [V]
    U32                     m_recipeMask;    // +0x42c [V] known recipes
    U32                     m_lastCraftId;   // +0x430 [V]
    I32                     m_434;           // +0x434 [V]
    Unk_InvStamp            m_438;           // +0x438 [V]
    int8_t                      m_levels[32];    // +0x43c [V] upgrade levels, -1 = none
    U32                     m_state;         // +0x45c [V] 0 opening .. 6 closed
    Unk_InvStamp            m_stateStamp;    // +0x460 [V] player clock frame
    U32                     m_openId;        // +0x464 [V] recipe to select on open
    U32                     m_468;           // +0x468 [V] 0 craft, 1 upgrade
    U32                     pad_46c;
    Unk_ProcessHandleRec*   m_pSoundRec = NULL;   // +0x470 [V] craft sound
    U32                     m_soundId = 0;        // +0x478 [V]
    U32                     pad_47c;
    BoundFrame              m_apFrame;       // +0x480 [V]
    Unk_Vec4                m_apOffset;      // +0x4e0 [V]
    bool                    m_4f0;           // +0x4f0 [V]
    bool                    m_workbench;     // +0x4f1 [V]
    bool                    m_4f2;           // +0x4f2 [V]
    bool                    m_4f3;           // +0x4f3 [V]
    U32                     m_4f4;           // +0x4f4 [V]
    const char*             m_4f8;           // +0x4f8 [V]
    Unk_InvStamp            m_500;           // +0x500 [V]
    Unk_InvStamp            m_504;           // +0x504 [V] workbench hold start
    bool                    m_508;           // +0x508 [V]
    U8                      pad_509[7];
};
static_assert(offsetof(Unk_14b6400, m_castJob) == 0x130, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_store) == 0x208, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_sel) == 0x3e0, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_recipeMask) == 0x42c, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_levels) == 0x43c, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_pSoundRec) == 0x470, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_apFrame) == 0x480, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_workbench) == 0x4f1, "Unk_14b6400 layout");
static_assert(offsetof(Unk_14b6400, m_504) == 0x504, "Unk_14b6400 layout");
static_assert(sizeof(Unk_14b6400) == 0x510, "Unk_14b6400 size");

// ---------------------------------------------------------------------------
// HUD copies.
// ---------------------------------------------------------------------------
// Four weapon rows and eight boosters of the network store (0xb8 bytes) [V 0x45a5c0].
struct Unk_InvStoreWeapon
{
    U32  m_id;         // +0x00
    bool m_04;         // +0x04 1
    U8   pad_05[3];
    I32  m_ammo;       // +0x08
    I32  m_0c;         // +0x0c ammo bought at once [I]
    I32  m_10;         // +0x10 its cost [I]
    I32  m_level;      // +0x14
    I32  m_maxLevel;   // +0x18
    I32  m_cost;       // +0x1c of the next level
    U32  m_20;         // +0x20
};
struct Unk_InvStoreList
{
    Unk_InvStoreWeapon m_weapons[4];    // +0x00
    I32                m_numWeapons;    // +0x90
    U32                m_boosters[8];   // +0x94
    I32                m_numBoosters;   // +0xb4
};
static_assert(sizeof(Unk_InvStoreList) == 0xb8, "Unk_InvStoreList size");
// Source rows: 15 of them, 0x30 bytes [V 0x45a680].
struct Unk_InvWeaponSlotInfo
{
    U32  m_00;
    U32  m_id;       // +0x04
    I32  m_ammo;     // +0x08
    U8   pad_0c[0x20];
    bool m_valid;    // +0x2c
    U8   pad_2d[3];
};

// Page selection block of the HUD state (filled by sub_045ae10) [V].
struct Unk_InvHudPages
{
    Unk_InvSelection m_sel;            // +0x000
    U8               pad_04c[0xb4 - 0x4c];
    float            m_recipeFade[8];  // +0x0b4
    float            m_categoryFade[5];// +0x0d4
    float            m_entryFade[1];   // +0x0e8 (as many as the category has entries)
    U8               pad_0ec[0xd70 - 0xec];
    U32              m_pages[4];       // +0xd70
    U32              m_numPages;       // +0xd80
    U8               pad_d84[0xdb8 - 0xd84];
    I32              m_currency;       // +0xdb8
    Unk_InvStoreList m_store;          // +0xdbc
};
static_assert(offsetof(Unk_InvHudPages, m_currency) == 0xdb8, "Unk_InvHudPages layout");

// Collectible data behind g_156abe0 [V]: two copies, chosen by sub_0626d10().
struct Unk_Collectible                 // 0x48 bytes
{
    U32         m_id;        // +0x00
    U32         pad_04;
    U32         m_08;        // +0x08
    U32         m_0c;        // +0x0c
    const char* m_name;      // +0x10 model / texture name [I]
    U8          pad_18[8];
    float       m_20;        // +0x20 view parameters (sub_031be40)
    float       m_24;        // +0x24
    float       m_28;        // +0x28
    float       m_2c;        // +0x2c
    U8          pad_30[4];
    U32         m_type;      // +0x34 1, 2
    U8          pad_38[4];
    U32         m_3c;        // +0x3c id
    U32         m_40;        // +0x40
    U8          pad_44[4];
};
static_assert(sizeof(Unk_Collectible) == 0x48, "Unk_Collectible size");

// INFERRED inline accessors (the two base offsets are selected after the call everywhere).
static inline const Unk_Collectible* Collectible(I32 category, I32 entry)
{
    const U8* p = g_156abe0 + (I64)category * 0x21c0;
    I64 i = entry;
    return sub_0626d10() ? (const Unk_Collectible*)(p + 0xbb80) + i : (const Unk_Collectible*)(p + 0x12c0) + i;
}
static inline I32 CollectibleCount(I32 category)
{
    const U8* p = g_156abe0;
    return sub_0626d10() ? UNK_AT(const I32, p, 0x1645c + (I64)category * 4)
                         : UNK_AT(const I32, p, 0x16448 + (I64)category * 4);
}

// ---------------------------------------------------------------------------
// The close action and the Player states.
// ---------------------------------------------------------------------------
class Unk_InventoryCloseAction : public Unk_CommonAction       // vtable 0x14b6678; name INFERRED
{
public:
    Unk_InventoryCloseAction() : Unk_CommonAction(NULL, NULL, NULL), m_pRec(NULL), m_pid(0) {}
    virtual ~Unk_InventoryCloseAction();
    virtual void vf_10(void* pOwner);
    virtual void vf_18(void* pOwner);
    virtual void vf_28(void* pOwner);
    virtual void vf_38(void* pOwner);

    void sub_0466660(Character* pPlayer, float fade);
    void sub_0466870(Character* pPlayer, bool b);

    Unk_ProcessHandleRec* m_pRec;    // +0x48 [V] the backpack
    U32                   m_pid;     // +0x50 [V]
    U32                   pad_54;
    bool                  m_58;      // +0x58 [V]
};
static_assert(sizeof(Unk_InventoryCloseAction) == 0x60, "Unk_InventoryCloseAction size");

class Unk_PlayerInventory : public Unk_PlayerStateBase         // vtable 0x14b66e8
{
public:
    Unk_PlayerInventory() : m_80(_mm_setzero_ps()) {}
    virtual ~Unk_PlayerInventory();
    virtual void OnEvent(Unk_Event* pEvent);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void vf_58();
    virtual bool vf_90();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    void sub_04672b0();          // 0x4672b0 camera target spring

    BoundFrame m_lookAt;         // +0x20 [V]
    Unk_Vec4   m_80;             // +0x80 [V] spring velocity [I]
    bool       m_90;             // +0x90 [V]
    bool       m_91;             // +0x91 [V]
};
static_assert(sizeof(Unk_PlayerInventory) == 0xa0, "Unk_PlayerInventory size");

class Unk_PlayerInventoryFail : public Unk_PlayerStateBase     // vtable 0x14b67e0
{
public:
    virtual ~Unk_PlayerInventoryFail();
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Data of this TU.
extern Unk_ScriptPointer g_15dfc00;      // upgrade table (Unk_InvUpgradeTable)
Unk_TypeRecord  g_15dfc50;               // type "ProcessInventoryBackPack"
Unk_StateRecord g_15dfce0;               // ProcessInventoryBackPack / Active
Unk_StateRecord g_15dfd00;               // ProcessInventoryBackPack / Net
Unk_StateRecord g_15dfd20;               // Player / Inventory
Unk_StateRecord g_15dfd40;               // Player / InventoryFail

// This TU's functions used before their definition.
void sub_045a5c0(const Unk_InvWeaponSlotInfo* pSlots, Unk_InvStoreList* pOut);
U32  sub_045b020(U32* pOut, I32 maxCount, Character* pPlayer);
bool sub_045b220(U32 id, const int8_t* pLevels);
float sub_045b2e0(U32 id, const int8_t* pLevels, float def);
I32  sub_045b3d0(U32 id, const int8_t* pLevels);

// ---------------------------------------------------------------------------
// INFERRED inline helpers (inlined everywhere).
// ---------------------------------------------------------------------------
static inline const Unk_InvItemTable* ItemTable()
{
    return (const Unk_InvItemTable*)LookupPointer(Unk_NetIsNetGame() ? 0x8085ccc0 : 0xa4e73537);
}
static inline const Unk_InvRecipeTable* RecipeTable()
{
    return (const Unk_InvRecipeTable*)LookupPointer(Unk_NetIsNetGame() ? 0xf7331ce5 : 0xd173c974);
}
// The script pointer is refreshed once, then read through the checked accessor (sub_00fad40).
static inline const Unk_InvUpgradeTable* Upgrades()
{
    return (const Unk_InvUpgradeTable*)sub_00fad40(&g_15dfc00);
}
static inline Unk_BoxedValue Unk_BoxedNone()
{
    Unk_BoxedValue v;
    v.m_value = 0;
    v.m_type = 0;
    return v;
}
static inline Unk_BoxedValue Unk_BoxedId(StringId32 id)
{
    Unk_BoxedValue v;
    v.m_value = id;
    v.m_type = 3;
    return v;
}
static inline Unk_BoxedValue Unk_BoxedPtr(void* p, U32 type)
{
    Unk_BoxedValue v;
    v.m_type = type;
    sub_0becb40((void**)&v.m_value, p);
    return v;
}
static inline Unk_BoxedValue Unk_BoxedHandle(const Process* p)
{
    Unk_BoxedValue v;
    sub_0becb20(Unk_AsBoxed(&v), Unk_NetHandleOf(p));
    return v;
}
static inline Unk_14b6400* InventoryOf(void* pPlayer)
{
    return UNK_AT(Unk_14b6400*, pPlayer, 0x11c0);
}
// Weapon controller of the player (+0x1088), used through its vtable only.
static inline void* WeaponsOf(void* pPlayer)
{
    return UNK_AT(void*, pPlayer, 0x1088);
}
static inline U32 PlayerIndexOf(void* pPlayer)
{
    return UNK_AT(U32, pPlayer, 0x27d4);
}
static inline Unk_GameHud* HudOf(void* pPlayer)
{
    return (Unk_GameHud*)(g_1512a10 + (U64)PlayerIndexOf(pPlayer) * 0x5f0);
}
// Inventory block of a HUD (+0x568 of it).
static inline U8* HudStateOf(void* pPlayer)
{
    return UNK_AT(U8*, g_15ff120 + (U64)PlayerIndexOf(pPlayer) * 0x5f0, 0x568);
}
static inline Unk_NdMessageManager* MessagesOf(void* pPlayer)
{
    return (Unk_NdMessageManager*)(g_1512d60 + (U64)PlayerIndexOf(pPlayer) * 0x1d0);
}
static inline I32 FrameOf(Process* p)
{
    return UNK_AT(I32, UNK_AT(void*, p, 0xb0), 0x10);      // clock frame
}
// Send msg from one handle to a process with up to one parameter; returns the response.
static inline Unk_BoxedValue SendEvent(Unk_ProcessHandle from, StringId32 msg, Unk_ProcessHandle to,
                                       const Unk_BoxedValue& p0)
{
    Unk_BoxedValue p1 = Unk_BoxedNone(), p2 = Unk_BoxedNone(), p3 = Unk_BoxedNone();
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, from.m_pRec, from.m_id, msg, to.m_pRec, to.m_id, &p0, &p1, &p2, &p3);
    return ret;
}
static inline void PlaySound(StringId32 id)
{
    Unk_SpawnInfo_14d83b8 info(id, 0);
    sub_0a80bb0(&info, NULL);
}
// Sound process parented to the player.
static inline Process* PlayPlayerSound(Process* pPlayer, StringId32 id)
{
    U64 mem[0x220 / 8];
    sub_0702e10((Unk_SfxSpawnInfo*)mem, id, Unk_NetHandleOf(pPlayer), 0, 0x658ac43c, 3);
    return sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, NULL);
}
static inline FactEntry Fact(StringId32 key, StringId32 id)
{
    return FactEntry(key, Unk_BoxedId(id));
}

// Joypad of the player (pad index at +0x1cc0).
static inline Unk_Joypad* JoypadOf(void* pPlayer)
{
    U8* pPads = UNK_AT(U8*, &g_1524a70, 0x18);
    return (Unk_Joypad*)(pPads + (I64)UNK_AT(I32, pPlayer, 0x1cc0) * 0x310 + 0x830);
}

// @func 0x00459950 sym=_Z32ProcessInventoryBackPack_FactoryPvS_
// Name: DB 'ProcessInventoryBackPack::$TypeFactory' [string-evidence: type record].
// Not static here only because the static initialiser that takes its address is not reconstructed.
void* ProcessInventoryBackPack_Factory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(sizeof(ProcessInventoryBackPack));
    return new (pMem) ProcessInventoryBackPack;
}

// @func 0x004599d0 sym=_ZN24ProcessInventoryBackPack6Active12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* ProcessInventoryBackPack::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00459a00
void ProcessInventoryBackPack::vf_58()
{
    sub_0a802a0(this, &g_15dfce0);
}

// @func 0x00459a10 sym=_ZN24ProcessInventoryBackPack3Net12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* ProcessInventoryBackPack::Net::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Net* s = new Net;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00459a40
void ProcessInventoryBackPack::vf_680()
{
    sub_0a802a0(this, &g_15dfd00);
}

// @func 0x00459a50
// Factory of the controller (called by player.cpp 0x49d6b0).
MoveActionController* sub_0459a50()
{
    return new Unk_14b6400;
}

// INFERRED inline: the menu may not be opened now (both callers inline it).
static inline bool InventoryBlocked(Character* pPlayer)
{
    if (InventoryOf(pPlayer)->vf_218())
        return true;
    if (sub_04a5810(pPlayer))
        return true;
    void* p1138 = UNK_AT(void*, pPlayer, 0x1138);
    if (UNK_VCALL(bool, p1138, 0x118)(p1138))
        return true;
    U32 spawnerId = UNK_AT(U32, g_15f5110, 0x2e4);
    if (spawnerId != 0 && !UNK_AT(bool, g_15f5110, 0x2ec)) {
        if (sub_07a0730(g_1524a70.field_48, spawnerId) != NULL)
            return true;
    }
    return false;
}

// @func 0x00459b30
bool sub_0459b30(Character* pPlayer)
{
    return !InventoryBlocked(pPlayer);
}

// @func 0x00459bc0
// Open the inventory from the pad: button 0xd19c7696 (or force) opens the backpack; 0x5245fa93 with a
// pending message (+0x27a8, the HUD queue at +0x2f0 of its state) opens it on that recipe; 0x50ca8ea
// opens the weapon mode when a weapon of the current kind is not carried [I].  The weapon mode returns
// false although it requests the state [V 0x459f1c].
bool sub_0459bc0(Character* pPlayer, bool force)
{
    if (InventoryBlocked(pPlayer))
        return false;

    Unk_PlayerJoypad* pPad = (Unk_PlayerJoypad*)((U8*)pPlayer + 0x1cb0);
    bool open = sub_07be4e0(pPad, 0xd19c7696, false);
    const U8* pGui = (const U8*)&g_1568970;
    if ((pGui[0x17] | pGui[0x1a] | pGui[0x14]) == 0 && (open | force) && InventoryOf(pPlayer)->vf_e0()) {
        InventoryOf(pPlayer)->vf_238(0);
    } else if (UNK_AT(I32, pPlayer, 0x27a8) != 0 && sub_07be4e0(pPad, 0x5245fa93, false)
               && 0.1 > (double)sub_07be490(pPad, 0)) {
        U8* pHud = HudStateOf(pPlayer);
        I32 which = UNK_AT(I32, pPlayer, 0x27a8);
        U32 tableId = Unk_NetIsNetGame() ? (which > 0 ? 0x8152fdd8 : 0xa5534057)
                                         : (which > 0 ? 0x41c3490e : 0x2dc22ab2);
        const U8* pTable = (const U8*)LookupPointer(tableId);
        I32 n = UNK_AT(I32, pPlayer, 0x27a8);
        if (n < 0)
            n = -n;
        U32 count = UNK_AT(U32, pHud, 0x5b0);
        if (count == 0)
            return false;
        U32 id = UNK_AT(const U32*, pTable, 8)[(I64)n - 1];
        U32 i = 0;
        while (UNK_AT(U32, pHud, 0x2f0 + (U64)i * 0x2c) != id) {
            i++;
            if (i >= count)
                return false;
        }
        if (!UNK_AT(bool, pHud, 0x2f0 + (U64)i * 0x2c + 0x14))
            return false;
        InventoryOf(pPlayer)->vf_238(id);
        sub_04f4bd0(g_15eed78, 1, 0x5245fa93, 0);
    } else {
        if (Unk_NetIsNetGame())
            return false;
        if (!sub_07be4e0(pPad, 0x50ca8ea, true))
            return false;
        if (UNK_AT(I32, pPlayer, 0x27a4) < 0)
            return false;
        if (!(0.1 > (double)sub_07be490(pPad, 0)))
            return false;
        void* pWeapons = WeaponsOf(pPlayer);
        const void* pList = UNK_VCALL(const void*, pWeapons, 0x410)(pWeapons);
        pWeapons = WeaponsOf(pPlayer);
        void* pWeapon = UNK_VCALL(void*, pWeapons, 0x108, I32)(pWeapons, UNK_AT(I32, pPlayer, 0x27a4));
        I32 kind = pWeapon ? sub_06c1220(pWeapon) : -1;
        Unk_54efc0Entry entries[8];
        I32 count = sub_054efc0(pList, kind, entries, 8);
        if (count <= 0)
            return false;
        bool any = false;
        for (I32 i = 0; i < count; i++)
            if (entries[i].m_slot < 0)
                any = true;
        if (!any)
            return false;
        InventoryOf(pPlayer)->vf_240(1);
        if (sub_0472b10((U8*)pPlayer + 0x2528)[0xb8])
            UNK_VCALL(void, pPlayer, 0xb18)(pPlayer);
        else
            UNK_VCALL(void, pPlayer, 0xb10)(pPlayer);
        return false;
    }

    InventoryOf(pPlayer)->vf_240(0);
    if (sub_0472b10((U8*)pPlayer + 0x2528)[0xb8])
        UNK_VCALL(void, pPlayer, 0xb18)(pPlayer);
    else
        UNK_VCALL(void, pPlayer, 0xb10)(pPlayer);
    return true;
}

// @func 0x00459f30 sym=_ZN19Unk_PlayerInventory12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerInventory::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerInventory* s = new Unk_PlayerInventory;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00459f80
// Request the Inventory state on p.
bool sub_0459f80(Process* p)
{
    return sub_0a802a0(p, &g_15dfd20);
}

// ---------------------------------------------------------------------------
// Observer of the item table (base class: unk/nd-message-manager.h).
// ---------------------------------------------------------------------------
// vtable 0x14b6790; name INFERRED.
class Unk_InventoryObserver : public Unk_ScriptObserver
{
public:
    Unk_InventoryObserver() : Unk_ScriptObserver("", 0, "", 0), m_pChained(NULL) {}
    virtual ~Unk_InventoryObserver();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_pChained;   // +0x30 [V 0x467466] also notified; NULL after construction
};
extern Unk_InventoryObserver g_15dfc18;

// @func 0x00459f90 sym=_ZN21Unk_InventoryObserverD1Ev
// @func 0x00467400 sym=_ZN21Unk_InventoryObserverD0Ev
Unk_InventoryObserver::~Unk_InventoryObserver()
{
}

// @func 0x00459fa0
// Register the observer (startup).
void sub_0459fa0()
{
    sub_0bba720(&g_15dfc18);
}

// @func 0x00459fb0
void sub_0459fb0()
{
}

// @func 0x00459fc0
const void* sub_0459fc0()
{
    return ItemTable();
}

// @func 0x00459fe0
const void* sub_0459fe0()
{
    return RecipeTable();
}

// @func 0x0045a000
// Item whose second id (+0x14) is id.
const Unk_InvItem* sub_045a000(U32 id)
{
    const Unk_InvItemTable* pTable = ItemTable();
    for (I64 i = 0; i < pTable->m_count; i++)
        if (pTable->m_pItems[i].m_14 == id)
            return &pTable->m_pItems[i];
    return NULL;
}

// @func 0x0045a070
I32 sub_045a070(U32 id)
{
    const Unk_InvItemTable* pTable = ItemTable();
    for (I64 i = 0; i < pTable->m_count; i++)
        if (pTable->m_pItems[i].m_id == id)
            return (I32)i;
    return -1;
}

// INFERRED inline of 0x45a0d0: index, then a second table lookup.
static inline const Unk_InvItem* FindItem(U32 id)
{
    I32 index = -1;
    const Unk_InvItemTable* pTable = ItemTable();
    for (I64 i = 0; i < pTable->m_count; i++) {
        if (pTable->m_pItems[i].m_id == id) {
            index = (I32)i;
            break;
        }
    }
    if (index == -1)
        return NULL;
    return &ItemTable()->m_pItems[index];
}

// @func 0x0045a0d0
void* sub_045a0d0(uint32_t id)
{
    return (void*)FindItem(id);
}

// @func 0x0045a160
// Recipe of id.  Unlike sub_045b580 the count is signed and the table is not NULL-tested.
void* sub_045a160(uint32_t id)
{
    const Unk_InvRecipeTable* pTable = RecipeTable();
    // Q14: Advance through the recipes while keeping the matching index for the return value.
    auto* recipe = pTable->m_pItems;
    for (I64 i = 0; i < (I32)pTable->m_count; ++i, ++recipe)
        if (recipe->m_id == id)
            return (void*)&pTable->m_pItems[i];
    return NULL;
}

// @func 0x0045a1d0
// Collect into pOut the distinct categories (+0x30) that the 16-bit item mask does not cover (bit n is
// the n-th item with a category); returns their number.  Neither list is bounded by maxCount [V].
I32 sub_045a1d0(U16 mask, U32* pOut, I32 maxCount)
{
    U32* pHeld = (U32*)__builtin_alloca((I64)maxCount * 4 + 15);
    pHeld = (U32*)(((uintptr_t)pHeld + 15) & ~(uintptr_t)15);
    memset(pHeld, 0, (I64)maxCount * 4);
    memset(pOut, 0, (I64)maxCount * 4);
    const Unk_InvItemTable* pTable = ItemTable();
    I32 numHeld = 0;
    if (mask != 0) {
        for (I32 bit = 0; bit != 16; bit++) {
            if (!((mask >> bit) & 1))
                continue;
            I32 ordinal = 0;
            for (I64 i = 0; i < pTable->m_count; i++) {
                U32 category = pTable->m_pItems[i].m_category;
                if (category == 0)
                    continue;
                if (bit != ordinal) {
                    ordinal++;
                    continue;
                }
                I64 j = 0;
                while (j < numHeld && pHeld[j] != category)
                    j++;
                if (j >= numHeld)
                    pHeld[numHeld++] = category;
                break;
            }
        }
    }
    I32 numOut = 0;
    for (I64 i = 0; i < pTable->m_count; i++) {
        if (pTable->m_pItems[i].m_category == 0)
            continue;
        U32 category = pTable->m_pItems[i].m_category;
        I64 j = 0;
        while (j < numHeld && pHeld[j] != category)
            j++;
        if (j < numHeld)
            continue;
        j = 0;
        while (j < numOut && pOut[j] != category)
            j++;
        if (j < numOut)
            continue;
        pOut[numOut++] = category;
    }
    return numOut;
}

// INFERRED inline: the NPC's item object (+0x610 -> +0x08 -> +0xb0), or NULL.
static inline void* NpcItems(Character* pNpc)
{
    return UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, pNpc, 0x610), 8), 0xb0);
}

// @func 0x0045a3d0
// Give count of item id to a player or an NPC.  The NPC's result is dropped (-1) [V 0x45a44e].
I32 sub_045a3d0(Process* p, U32 id, I32 count)
{
    Process* pPlayer = sub_049c950(p);
    if (pPlayer)
        return InventoryOf((Character*)pPlayer)->vf_80(id, count, true, false, false);
    Character* pNpc = sub_0095ba0(p);
    if (pNpc) {
        void* pItems = NpcItems(pNpc);
        if (pItems)
            UNK_VCALL(void, pItems, 0x90, U32, I32)(pItems, id, count);
    }
    return -1;
}

// @func 0x0045a460
I32 sub_045a460(Process* p, U32 id, I32 count, bool c)
{
    Process* pPlayer = sub_049c950(p);
    if (pPlayer)
        return InventoryOf((Character*)pPlayer)->vf_88(id, count, c);
    Character* pNpc = sub_0095ba0(p);
    if (pNpc) {
        void* pItems = NpcItems(pNpc);
        if (pItems)
            return UNK_VCALL(I32, pItems, 0x98, U32, I32, bool)(pItems, id, count, false);
    }
    return -1;
}

// INFERRED inline of 0x45a500: mask bit of an item (its ordinal among the items with a category).
static inline U16 ItemBit(const U32* pId)
{
    const Unk_InvItemTable* pTable = ItemTable();
    I32 ordinal = 0;
    for (I64 i = 0; i < pTable->m_count; i++) {
        if (pTable->m_pItems[i].m_category == 0)
            continue;
        if (pTable->m_pItems[i].m_id == *pId)
            return (U16)(1 << ordinal);
        ordinal++;
    }
    return 0;
}

// @func 0x0045a500
U16 sub_045a500(const U32* pId)
{
    return ItemBit(pId);
}

// @func 0x0045a580 sym=_ZN23Unk_PlayerInventoryFail12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerInventoryFail::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerInventoryFail* s = new Unk_PlayerInventoryFail;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x0045a5b0
// Request the InventoryFail state on p.
bool sub_045a5b0(Process* p)
{
    return sub_0a802a0(p, &g_15dfd40);
}

// @func 0x0045a5c0
// Rows of the network store: the loadout's two weapons first, then the other carried ones (at most 4),
// then the boosters that are owned or affect ammo / slot-2 weapons (at most 8).
void sub_045a5c0(const Unk_InvWeaponSlotInfo* pSlots, Unk_InvStoreList* pOut)
{
    pOut->m_numWeapons = 0;
    pOut->m_numBoosters = 0;
    Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!pTracker)
        return;
    Character* pPlayer = GetPlayer(0);
    const U8* pSave = sub_0381140(0);
    U32 sel0 = GetNetWeaponLoadoutSelection(0, 0, -1).m_weaponId;
    U32 sel1 = GetNetWeaponLoadoutSelection(0, 1, -1).m_weaponId;
    for (I32 pass = 0; pass != 2; pass++) {
        for (U64 i = 0; pOut->m_numWeapons < 4 && i <= 14; i++) {
            if (!pSlots[i].m_valid)
                continue;
            U32 id = pSlots[i].m_id;
            if (id == 0)
                continue;
            if (((sel1 == id) | (sel0 == id)) != (pass == 0))
                continue;
            Unk_InvStoreWeapon* pRow = &pOut->m_weapons[pOut->m_numWeapons++];
            pRow->m_04 = true;
            pRow->m_ammo = pSlots[i].m_ammo;
            pRow->m_id = pSlots[i].m_id;
            U32 itemId = sub_06c3fc0(pRow->m_id);
            I32 ammo, capacity;
            if (pPlayer && !sub_0384e30(pTracker)) {
                ammo = InventoryOf(pPlayer)->vf_a8(itemId);
                capacity = InventoryOf(pPlayer)->vf_b8(itemId);
            } else {
                const Unk_InvItemTable* pTable = ItemTable();
                U32 count = (U32)pTable->m_count;
                ammo = 0;
                capacity = 0;
                for (U64 j = 0; (U32)j < count; j++) {
                    if (pTable->m_pItems[j].m_id == itemId) {
                        ammo = UNK_AT(const U16, pSave, 0x380 + j * 2);
                        capacity = pTable->m_pItems[j].m_1c;
                        break;
                    }
                }
            }
            pRow->m_ammo += ammo;
            sub_054f350(0, ammo, capacity, pRow->m_id, &pRow->m_10, &pRow->m_0c);
            const Unk_WeaponUpgradeDef* pDef = sub_06c6700(pRow->m_id);
            if (pDef) {
                pRow->m_maxLevel = pDef->m_maxLevel;
                int8_t level = (int8_t)sub_0389f90(pTracker, pRow->m_id);
                pRow->m_level = level;
                I32 cost = 0;
                if (level < pRow->m_maxLevel)
                    cost = pDef->m_pCosts[level];
                pRow->m_cost = cost;
                pRow->m_20 = pDef->m_04;
            } else {
                pRow->m_level = 0;
                pRow->m_maxLevel = 0;
                pRow->m_cost = 0;
                pRow->m_20 = 0;
            }
        }
    }
    for (U32 i = 0; i < sub_0404e50(g_15dd368, 0) && pOut->m_numBoosters < 8; i++) {
        if (sub_0403e50(g_15dd368, 0, i)) {
            pOut->m_boosters[pOut->m_numBoosters++] = i;
            continue;
        }
        const void* pBooster = sub_0403a80(g_15dd368, 0, i, -1);
        if (!pBooster)
            continue;
        const Unk_NetBoosterLevel* pLevel =
            sub_0403800(g_15dd368, pBooster, GetInGameStoreBoosterLevelForSale(g_15dd368, 0, i, -1));
        if (!pLevel)
            continue;
        for (U64 j = 0; j < pLevel->m_numEffects; j++) {
            const Unk_NetBoosterEffect* e = &pLevel->m_pEffects[j];
            bool show = false;
            if (e->m_type == 0x47a25f2c) {
                const Unk_NetWeaponDef* pDef = sub_06be9d0(e->m_id);
                show = pDef && pDef->m_slotKind == 2;
            } else if (e->m_type == 0xf31d0f58 || e->m_type == 0x4c433cea) {
                show = true;
            }
            if (show) {
                pOut->m_boosters[pOut->m_numBoosters++] = i;
                break;
            }
        }
    }
}

// INFERRED inline: clear the row / column cursor of a page.
static inline void ResetCursor(Unk_InvSelection* pSel)
{
    pSel->m_row = 0;
    pSel->m_rowStamp.m_value = 0;
    pSel->m_col = 0;
    pSel->m_colStamp.m_value = 0;
}

// @func 0x0045a9f0
void sub_045a9f0(Unk_InvSelection* pSel)
{
    ResetCursor(pSel);
    pSel->m_pageStamp.m_value = g_156a480->field_a0;
}

// @func 0x0045aa10
// Page buttons; *pSound is the sound of the change, or 0.
void sub_045aa10(Unk_Joypad* pPad, Unk_InvSelection* pSel, I32 numPages, U32* pSound)
{
    *pSound = 0;
    if (sub_0a44b40(pPad, 0xa4d91661, true) && !pSel->m_viewing) {
        pSel->m_page = (int8_t)((pSel->m_page + 1) % numPages);
        ResetCursor(pSel);
        pSel->m_pageStamp.m_value = g_156a480->field_a0;
        pSel->m_pageDir = 1;
        *pSound = 0xab590971;
    } else if (sub_0a44b40(pPad, 0xe9f32781, true) && !pSel->m_viewing) {
        pSel->m_page = (int8_t)((numPages + pSel->m_page - 1) % numPages);
        ResetCursor(pSel);
        pSel->m_pageStamp.m_value = g_156a480->field_a0;
        pSel->m_pageDir = -1;
        *pSound = 0xd4966e96;
    }
}

// @func 0x0045ab00
// Network store input (game type 3 only): rows are the weapons (column 0 ammo, column 1 upgrade) and the
// boosters.  *pOut receives a weapon purchase; boosters are bought here.
void sub_045ab00(U32 playerIndex, Unk_Joypad* pPad, Unk_InvSelection* pSel,
                 const Unk_InvWeaponSlotInfo* pSlots, Unk_InvPurchase* pOut)
{
    if (UNK_AT(I32, g_15d5d40, 0x57a8) != 3)
        return;
    Unk_InvStoreList list;
    sub_045a5c0(pSlots, &list);
    if (sub_0a44b40(pPad, 0x1453252a, true)) {
        if (pSel->m_row > 0) {
            pSel->m_row--;
            pSel->m_col = 0;
            pSel->m_colStamp.m_value = 0;
        }
        pSel->m_rowStamp.m_value = g_156a480->field_a0;
        PlaySound(0x3e2b8e4d);
    } else if (sub_0a44b40(pPad, 0xeee6b233, true)) {
        if (pSel->m_row < list.m_numBoosters + list.m_numWeapons - 1) {
            pSel->m_row++;
            pSel->m_col = 0;
            pSel->m_colStamp.m_value = 0;
        }
        pSel->m_rowStamp.m_value = g_156a480->field_a0;
        PlaySound(0x3e2b8e4d);
    } else if (pSel->m_row < list.m_numWeapons) {
        const Unk_InvStoreWeapon* pRow = &list.m_weapons[pSel->m_row];
        const Unk_WeaponUpgradeDef* pDef = sub_06c6700(pRow->m_id);
        if (sub_0a44b40(pPad, 0xbbab4066, true)) {
            if (pSel->m_col > 0)
                pSel->m_col--;
            pSel->m_colStamp.m_value = g_156a480->field_a0;
            PlaySound(0x3e2b8e4d);
        } else if (sub_0a44b40(pPad, 0xe5aa8fd7, true)) {
            if (pSel->m_col < (pDef != NULL))
                pSel->m_col++;
            pSel->m_colStamp.m_value = g_156a480->field_a0;
            PlaySound(0x3e2b8e4d);
        } else if (sub_0a44b40(pPad, 0x1fb1b78d, true)) {
            if (pSel->m_col > 0) {
                if (pRow->m_level < pRow->m_maxLevel) {
                    pOut->m_id = pRow->m_id;
                    pOut->m_04 = 0;
                    pOut->m_cost = pRow->m_cost;
                    pOut->m_0c = (int8_t)(pRow->m_level + 1);
                }
            } else {
                pOut->m_id = pRow->m_id;
                pOut->m_cost = pRow->m_10;
                pOut->m_0c = (int8_t)pRow->m_0c;
                pOut->m_04 = -1;
            }
        }
    } else if (sub_0a44b40(pPad, 0x1fb1b78d, true)) {
        I32 i = pSel->m_row - list.m_numWeapons;
        if (i < list.m_numBoosters)
            sub_0404220(g_15dd368, playerIndex, list.m_boosters[i]);
    }
    I32 last = list.m_numBoosters + list.m_numWeapons - 1;
    if (last < 0)
        last = 0;
    I32 row = pSel->m_row >= 0 ? pSel->m_row : 0;
    if (row > last)
        row = last;
    pSel->m_row = row;
}

// @func 0x0045ae10
// Copy the selection to the HUD, advance its highlight fades (slow in, immediate out) and refill its lists.
void sub_045ae10(Unk_InvHudPages* pHud, const Unk_InvSelection* pSel, const Unk_InvWeaponSlotInfo* pSlots)
{
    pHud->m_sel = *pSel;
    pHud->m_numPages = sub_045b020(pHud->m_pages, 4, GetPlayer(0));
    U32 page = pHud->m_pages[pSel->m_page];
    float* pFade = NULL;
    I32 count = 0;
    U32 selected = 0;
    if (page == kPageCollectible) {
        I32 entry = pSel->m_entry;
        if (entry != -1) {
            count = CollectibleCount(pSel->m_category);
            pFade = pHud->m_entryFade;
            selected = entry;
        } else {
            count = 5;
            pFade = pHud->m_categoryFade;
            selected = pSel->m_category;
        }
    } else if (page == kPageCraft) {
        count = 8;
        pFade = pHud->m_recipeFade;
        selected = pSel->m_recipe;
    }
    if (count != 0) {
        static const float kRates[2] = { 1000.0f, 4.0f };   // 0x10db600
        I64 toSelected = selected;
        do {
            bool isSelected = toSelected == 0;
            float target = isSelected ? 1.0f : 0.0f;
            float step = GetProcessDeltaTime() * kRates[isSelected];
            step = step > 0.0f ? step : 0.0f;
            float delta = target - *pFade;
            if (0.0f > delta)
                step = delta > -step ? delta : -step;
            else
                step = delta < step ? delta : step;
            toSelected--;
            *pFade++ += step;
        } while (--count != 0);
    }
    sub_045a5c0(pSlots, &pHud->m_store);
    pHud->m_currency = GetInGameStoreCurrencyAvailable(g_15dd368, 0);
}

// @func 0x0045b020
// Pages available to pPlayer, in order; returns their number (at most 4; maxCount is not read [V]).
U32 sub_045b020(U32* pOut, I32 maxCount, Character* pPlayer)
{
    (void)maxCount;
    bool hasInventory = false;
    U32 n = 0;
    Unk_14b6400* pInv = NULL;
    if (pPlayer && !UNK_VCALL(bool, pPlayer, 0x6c0)(pPlayer)) {
        pInv = InventoryOf(pPlayer);
        if (pInv) {
            if (pInv->m_workbench) {
                pOut[0] = kPageWorkbench;
                return 1;
            }
            hasInventory = true;
            if (pInv->m_recipeMask != 0 && !UNK_AT(bool, g_15f5110, 0x2f5)) {
                n = 1;
                pOut[0] = kPageCraft;
            }
        }
    }
    if (Unk_NetIsNetGame()) {
        pOut[n++] = kPageNetStore;
        return n;
    }
    if (hasInventory & (UNK_AT(U8, g_15f5110, 0x2fc) == 0)) {
        bool show = false;
        if (Unk_ScriptPointerGet(&g_15dfc00)) {
            for (U32 i = 0; i < Upgrades()->m_count; i++) {
                if (pInv->m_levels[i] >= 0 && Upgrades()->m_pItems[i].m_kind == 1) {
                    show = true;
                    break;
                }
            }
        }
        if (show || pInv->vf_a8(0xdcfb0bb2) > 0)
            pOut[n++] = kPageUpgrade;
    }
    const U8* pData = g_156abe0;
    if ((sub_0626d10() ? UNK_AT(const I32, pData, 0x16444) : UNK_AT(const I32, pData, 0x16440)) != 0)
        pOut[n++] = kPageCollectible;
    return n;
}

// @func 0x0045b210
bool sub_045b210(const Unk_InvSelection* pSel)
{
    return pSel->m_viewing || pSel->m_entry != -1;
}

// @func 0x0045b220
// The upgrade id is owned (level >= 0).
bool sub_045b220(U32 id, const int8_t* pLevels)
{
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++)
            if (Upgrades()->m_pItems[i].m_id == id && pLevels[i] >= 0)
                return true;
    }
    return false;
}

// @func 0x0045b2e0
// Value of upgrade id at its level, or def.
float sub_045b2e0(U32 id, const int8_t* pLevels, float def)
{
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            const Unk_InvUpgrade* pUpgrade = &Upgrades()->m_pItems[i];
            if (pUpgrade->m_id == id) {
                I64 level = pLevels[i];
                if (level < 0)
                    return def;
                return pUpgrade->m_pLevels[level].m_value;
            }
        }
    }
    return def;
}

// @func 0x0045b3d0
I32 sub_045b3d0(U32 id, const int8_t* pLevels)
{
    int8_t level = -1;
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            if (Upgrades()->m_pItems[i].m_id == id) {
                level = pLevels[i];
                break;
            }
        }
    }
    return level;
}

// @func 0x0045b4a0
const void* sub_045b4a0(U32 id, U32* pIndex)
{
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            const Unk_InvUpgrade* pUpgrade = &Upgrades()->m_pItems[i];
            if (pUpgrade->m_id == id) {
                *pIndex = i;
                return pUpgrade;
            }
        }
    }
    return NULL;
}

// @func 0x0045b580
const Unk_InvRecipe* sub_045b580(U32 id)
{
    const Unk_InvRecipeTable* pTable = RecipeTable();
    if (!pTable)
        return NULL;
    for (U64 i = 0; (U32)i < pTable->m_count; i++)
        if (pTable->m_pItems[i].m_id == id)
            return &pTable->m_pItems[i];
    return NULL;
}

// INFERRED inline: index of a recipe, or -1 (unsigned count, NULL-tested table).
static inline I32 RecipeIndex(U32 id)
{
    const Unk_InvRecipeTable* pTable = RecipeTable();
    if (pTable)
        for (U32 i = 0; i < pTable->m_count; i++)
            if (pTable->m_pItems[i].m_id == id)
                return (I32)i;
    return -1;
}

// ---------------------------------------------------------------------------
// ProcessInventoryBackPack
// ---------------------------------------------------------------------------
// @func 0x0045b600 sym=_ZN24ProcessInventoryBackPackD1Ev
// @func 0x0045b610 sym=_ZN24ProcessInventoryBackPackD0Ev
ProcessInventoryBackPack::~ProcessInventoryBackPack()
{
}

// @func 0x0045b630
// 'Init' [N assert function name].  Adds four attach points.
I32 ProcessInventoryBackPack::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 result = NdSimpleObject::vf_60(pInfo);
    if (result > 0)
        return result;
    Unk_AttachSystem* pAs = (Unk_AttachSystem*)sub_07e05f0(this);
    RECON_ASSERT(pAs, "pAs", s_file, "Init", 0x6c);
    sub_0a04e30(pAs, 4);
    {
        Unk_AttachPointSpec spec(0x35fb1cb6, sub_07e00e0(this, 0xfe05ce1));
        sub_0a05200(pAs, &spec);
    }
    {
        __m128 rot = _mm_setr_ps(0.003f, 0.999f, -0.014f, -0.006f);
        Locator loc(_mm_setr_ps(-0.03f, -0.107f, -0.061f, -0.107f),
                    _mm_mul_ps(UnkV_RsqrtNR(UnkV_Dot4(rot, rot)), rot));
        Unk_AttachPointSpec spec(0x4f62cd9d, sub_07e00e0(this, 0x14845006), loc);
        sub_0a05200(pAs, &spec);
    }
    if (UNK_AT(U8, g_15f5110, 0x2fc)) {
        I32 joint = sub_07e00e0(this, 0x9264ff6a);
        Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        Unk_AttachPointSpec spec(0x2b9b90f9, joint, loc);
        sub_0a05200(pAs, &spec);
    } else {
        I32 joint = sub_07e00e0(this, 0xa2d0974e);
        Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        Unk_AttachPointSpec spec(0x2b9b90f9, joint, loc);
        sub_0a05200(pAs, &spec);
    }
    {
        Unk_AttachPointSpec spec(0xa6621927, sub_07e00e0(this, 0x14845006));
        sub_0a05200(pAs, &spec);
    }
    void* pDrawControl = sub_07e0050(this);
    if (pDrawControl)
        sub_0ad0930(pDrawControl, 0x820);
    return result;
}

// INFERRED inline: handle of the process in an event's first parameter (dead handles become empty).
static inline Unk_ProcessHandle EventTarget(const Unk_Event* pEvent)
{
    const Unk_BoxedValue* v = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    return Unk_NetHandleOf(Unk_ProcessFromHandle((Unk_ProcessHandleRec*)v->m_value, v->m_extra));
}

// @func 0x0045b850
void ProcessInventoryBackPack::vf_78(Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x312861c1: {                       // show in the network game [I]
        Unk_ProcessHandle h = EventTarget(pEvent);
        m_pTarget = h.m_pRec;
        m_targetId = h.m_id;
        sub_0acf840(sub_07e0050(this), -1);
        vf_680();
        break;
    }
    case 0x41e4f473: {                       // set the target
        Unk_ProcessHandle h = EventTarget(pEvent);
        m_pTarget = h.m_pRec;
        m_targetId = h.m_id;
        break;
    }
    case 0x46c1d53e: {                       // attach to the target
        Unk_ProcessHandle h = EventTarget(pEvent);
        m_pTarget = h.m_pRec;
        m_targetId = h.m_id;
        m_attach = true;
        UNK_AT(U8, this, 0x400) = 0;         // low byte of NdSimpleObject::field_400
        break;
    }
    case 0x6526a549:                         // get the target
        pEvent->m_response = Unk_BoxedHandle(Unk_ProcessFromHandle(m_pTarget, m_targetId));
        break;
    }
    NdDrawableObject::vf_78(pEvent);
}

// @func 0x0045bc00
// Id from the table of the current save position, unless it is the current story; which of the two
// positions counts depends on byte g_15f5110 +0x2fc.
U32 ProcessInventoryBackPack::vf_260()
{
    const U8* pRecord;
    I32 index;
    if (g_156aad0.m_14 >= 0 && UNK_AT(U8, g_15f5110, 0x2fc)
        && sub_0810ac0().m_value != g_1647ac4.m_value) {
        pRecord = (const U8*)LookupPointer(0xecf46f98);
        index = g_156aad0.m_14;
    } else if (g_156aad0.m_0c >= 0 && !UNK_AT(U8, g_15f5110, 0x2fc)
               && sub_0810ac0().m_value != g_1647ac4.m_value) {
        pRecord = (const U8*)LookupPointer(0x9cb6ad64);
        index = g_156aad0.m_0c;
    } else {
        return NdSimpleObject::vf_260();
    }
    const U8* pTable = UNK_AT(const U8*, pRecord, 0x48);     // {I32 count; entries of 0x10 bytes}
    if (index < UNK_AT(const I32, pTable, 0))
        return UNK_AT(const U32, UNK_AT(const U8*, pTable, 8), (I64)index * 0x10 + 8);
    return NdSimpleObject::vf_260();
}

// @func 0x0045bcc0
// Returns 1 in al only (a bool in the original; the base declaration is U32).
bool ProcessInventoryBackPack::vf_480(U64 a1)
{
    (void)a1;
    return 1;
}

// @func 0x0045bcd0
bool ProcessInventoryBackPack::vf_490(U64 a1)
{
    (void)a1;
    return true;
}

// @func 0x0045bce0
U32 ProcessInventoryBackPack::vf_4a0()
{
    return 0;
}

// @func 0x0045bcf0 sym=_ZN24ProcessInventoryBackPack6ActiveD1Ev
// @func 0x0045bd00 sym=_ZN24ProcessInventoryBackPack6ActiveD0Ev
ProcessInventoryBackPack::Active::~Active()
{
}

// @func 0x0045bd20
// Keep the backpack's animation frame on the target's attach point 0x4f62cd9d.
void ProcessInventoryBackPack::Active::Update()
{
    ProcessInventoryBackPack* self = (ProcessInventoryBackPack*)m_pOwner;
    if (self->m_attach) {
        Process* pTarget = Unk_ProcessFromHandle(self->m_pTarget, self->m_targetId);
        if (pTarget) {
            void* pAttach = sub_07e3df0((NdGameObject*)pTarget);
            if (pAttach) {
                Locator loc = GetLocator(pAttach, FindPointIndexById((const Unk_AttachSystem*)pAttach, 0x4f62cd9d));
                Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(self), 0x7339d08c);
                if (pLayer) {
                    BoundFrame frame(sub_09d07a0(sub_09b5ef0(pLayer)));
                    frame.SetLocatorWs(loc);
                    sub_09d0790(sub_09b5ef0(pLayer), frame);
                }
            }
        }
    }
    NdDrawableObject::Active::Update();
}

// @func 0x0045be70 sym=_ZN24ProcessInventoryBackPack3NetD1Ev
// @func 0x0045be80 sym=_ZN24ProcessInventoryBackPack3NetD0Ev
ProcessInventoryBackPack::Net::~Net()
{
}

// @func 0x0045bea0
// The DB name 'GetNetController' comes from the assert of the inlined accessor.
void ProcessInventoryBackPack::Net::Update()
{
    ProcessInventoryBackPack* self = (ProcessInventoryBackPack*)m_pOwner;
    RECON_ASSERT(UNK_AT(void*, self, 0x2e0), "m_pNetController",
                 "../../shared/src\\gamelib/gameplay/nd-game-object.h", "GetNetController", 0x293);
    if (((Unk_NetController*)UNK_AT(void*, self, 0x2e0))->sub_0c04fb0((uint64_t)self)) {
        sub_0acfc90(sub_07e0050(self), -1);
        // Q14: Read the target ID only when the process record is present.
        Process* target = self->m_pTarget ? Unk_ProcessFromHandle(self->m_pTarget, self->m_targetId) : nullptr;
        Character* pPlayer = sub_046ef40(target);
        if (pPlayer && UNK_AT(void*, pPlayer, 0xfe0))
            sub_07aaa10(UNK_AT(void*, pPlayer, 0xfe0), 2);
    }
    NdDrawableObject::Active::Update();
}

// ---------------------------------------------------------------------------
// The controller.  More INFERRED inline helpers.
// ---------------------------------------------------------------------------
// The backpack process (player +0xff8) when it is alive.
static inline Process* BackpackOf(Character* pPlayer)
{
    return Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandle, pPlayer, 0xff8));
}
// Flags of the current move mode (player +0x2528).
static inline const U8* MoveModeOf(Character* pPlayer)
{
    return (const U8*)sub_0472b10((U8*)pPlayer + 0x2528);
}
// Animation of the backpack: from the prop definition (+0x88), else a default.
static inline U32 BackpackAnim(Character* pPlayer, U32 offFlag, U32 offNoFlag, U32 idFlag, U32 idNoFlag)
{
    I32 index = sub_07a96d0(UNK_AT(void*, pPlayer, 0xfe0), 2);
    if (index != -1) {
        const U8* pDef = UNK_AT(Unk_GamePropCtrl*, pPlayer, 0xfe0)->sub_07a9a80(index);
        if (pDef && UNK_AT(const U8* const, pDef, 0x88)) {
            bool flag = MoveModeOf(pPlayer)[0x88] != 0;
            const U8* pAnims = UNK_AT(const U8* const, pDef, 0x88);
            return UNK_AT(const U32, pAnims, flag ? offFlag : offNoFlag);
        }
    }
    return MoveModeOf(pPlayer)[0x88] ? idFlag : idNoFlag;
}
// Full-body animation on the action's ap-reference.  The mode byte +0x81 of Unk_14b7fe0 is 2 here.
static inline Unk_CommonUpdate* NewAnimUpdate(U32 stateId, const BoundFrame* pApRef, float f10, float f14)
{
    return new Unk_14b7fe0(stateId, pApRef, 2, f10, f14);
}
static inline void PlayBackpackAnim(Process* pBackpack, Unk_SsAnimateParams* pParams)
{
    SendEvent(Unk_NetHandleOf(GetContextProcess()), 0x9a3f435, Unk_NetHandleOf(pBackpack),
              Unk_BoxedPtr(pParams, 0xf));
}
static inline Unk_ProcessHandle NoProcess()
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    return h;
}

// @func 0x0045bfc0 sym=_ZN11Unk_14b6400D1Ev
// @func 0x0045c010 sym=_ZN11Unk_14b6400D0Ev
Unk_14b6400::~Unk_14b6400()
{
}

// @func 0x0045c060
void Unk_14b6400::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x0045c070
// Initialise from a save record (or NULL).  The kind 2 upgrades get the number of collected entries
// of table 0x8ad2cfce minus one.
void Unk_14b6400::vf_30(Character* pPlayer, const U8* pSave)
{
    MoveActionController::vf_10(pPlayer, sub_049dc80(pPlayer));
    m_200 = false;
    m_201 = false;
    m_state = 6;
    memset((void*)&m_sel, 0, 0x54);      // selection, recipe mask, last crafted id
    m_sel.m_entry = -1;
    if (pSave) {
        memcpy(m_levels, pSave + 0xe0, sizeof(m_levels));
        m_recipeMask = UNK_AT(const U32, pSave, 0x100);
    } else {
        memset(m_levels, -1, sizeof(m_levels));
    }
    if (sub_006ef60(g_156aed8, 0)) {
        U8* pMgr = (U8*)g_156a488;
        if (UNK_AT(I32, pMgr, 0x2ec8) != 0 && !UNK_VCALL(bool, pMgr, 0x50)(pMgr)) {
            if (Unk_ScriptPointerGet(&g_15dfc00)) {
                for (U32 i = 0; i < Upgrades()->m_count; i++) {
                    U32 id = Upgrades()->m_pItems[i].m_id;
                    if ((id == 0x117f9036 || id == 0x81f23da) && m_levels[i] < 0)
                        m_levels[i] = 0;
                }
            }
        }
    }
    vf_38(pPlayer, pSave, pSave ? pSave + 0x70 : NULL);
    if (!Unk_NetIsNetGame()) {
        const U8* pTable = (const U8*)LookupPointer(0x8ad2cfce);   // {U32 count; entries of 0x60 bytes}
        const void* pUpgrades = Unk_ScriptPointerGet(&g_15dfc00);
        if (pTable && pUpgrades) {
            for (U32 i = 0; i < Upgrades()->m_count; i++) {
                const Unk_InvUpgrade* pUpgrade = &Upgrades()->m_pItems[i];
                if (pUpgrade->m_kind != 2)
                    continue;
                int8_t level = -1;
                for (U32 j = 0; j < UNK_AT(const U32, pTable, 0); j++) {
                    const U8* pEntry = UNK_AT(const U8* const, pTable, 8) + (U64)j * 0x60;
                    if (UNK_AT(const U32, pEntry, 0x40) == pUpgrade->m_id)
                        level += sub_0069250(g_156abe0, UNK_AT(const U32, pEntry, 0));
                }
                m_levels[i] = level;
            }
        }
    }
    m_workbench = false;
    m_4f2 = false;
    m_4f3 = false;
}

// INFERRED inline: top the store up with the items a tracker's boosters of one type grant.
static inline void AddBoosterItems(Unk_InvStore* pStore, Unk_NetPlayerTracker* pTracker, U32 type)
{
    for (I32 slot = 0; slot != 11; slot++) {
        const Unk_NetBoosterLevel* pLevel = sub_03824a0(pTracker, slot);
        if (!pLevel)
            continue;
        for (U32 i = 0; i < pLevel->m_numEffects; i++) {
            const Unk_NetBoosterEffect* e = &pLevel->m_pEffects[i];
            if (e->m_type != type)
                continue;
            I32 n = (I32)__builtin_floorf(e->m_value);
            if (n <= 0)
                continue;
            n -= sub_0089540(pStore, e->m_id);
            if (n > 0)
                sub_0088f30(pStore, e->m_id, n);
        }
    }
}

// @func 0x0045c390
// Fill the store; in a network game add the player's booster items (0xbeebbb3b) and those that
// trackers with the same slot +0x30 value (team [I]) share (0xad0098c0).
void Unk_14b6400::vf_38(Character* pPlayer, const void* pSave, const void* pSave2)
{
    sub_0088d00(&m_store, Unk_NetIsNetGame() ? 0x8085ccc0 : 0xa4e73537, pSave, pSave2, pPlayer);
    m_sel.m_recipe = 0;
    if (!Unk_NetIsNetGame())
        return;
    Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, (Process*)pPlayer);
    if (!pTracker)
        return;
    AddBoosterItems(&m_store, pTracker, 0xbeebbb3b);
    for (I32 i = 0; i != 8; i++) {
        Unk_NetPlayerTracker* pOther = sub_03ec900(g_15d5d40, i);
        if (!pOther)
            continue;
        I32 team = UNK_VCALL(I32, pOther, 0x30)(pOther);
        if (team == UNK_VCALL(I32, pTracker, 0x30)(pTracker))
            AddBoosterItems(&m_store, pOther, 0xad0098c0);
    }
}

// @func 0x00460210
void Unk_14b6400::vf_68()
{
    sub_07f4e80(0, true);
    m_state = 5;
}

// @func 0x00460240
// Camera: the animated inventory camera while the body layer is in one of four states and the probe
// (sub_04669f0) has a result; which animation instance is used depends on the result.
void Unk_14b6400::vf_70()
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_castJob.m_job;
    if (sub_0937210(pJob)) {
        ::sub_0927f80(pJob);
        m_201 = sub_0937810(pJob, 0, 0);
        m_200 = true;
    }
    sub_04669f0();
    if (!m_200)
        return;
    switch (sub_09cd890(sub_09fad80(sub_07dcc00((NdGameObject*)m_pOwner)))) {
    case 0xa256bb87:
    case 0xfd8a8902:
    case 0x352883a3:
    case 0x2ab1f677: {
        Unk_CameraAnimIterator it;
        it.m_pAnimControl = sub_07dcc00((NdGameObject*)m_pOwner);
        it.m_frame = UNK_AT(BoundFrame, m_pOwner, 0xd0);
        it.m_index = m_201 ? 2 : 0;
        UNK_AT(void*, &it, 0x68) = sub_09fbd50(sub_09fad80(sub_07dcc00((NdGameObject*)m_pOwner)));
        Unk_CameraAnimParams params;
        if (!it.sub_0740520(&params))
            break;
        Unk_CameraAnimatedStartInfo info;
        info.m_kind = 0x40000000;
        info.field_5c = !m_sel.m_viewing;
        info.field_64 = true;
        info.field_54 = it.m_index;
        void* pCamera = &g_158aeb0;
        uint64_t blend = 0x200000168ull;
        sub_028c780(PlayerIndexOf(m_pOwner), &pCamera, 0, &blend, &info);
        const Unk_CameraConfig* pConfig = &g_158aeb0;
        CameraControl* pControl = sub_028c7d0(PlayerIndexOf(m_pOwner), &pConfig);
        if (!pControl)
            break;
        ((CameraControlAnimated*)pControl)->sub_0740ed0(params, 2, 0);
        return;
    }
    default:
        break;
    }
    void* pCamera = g_158ad80;
    uint64_t blend = 0x200000168ull;
    sub_028c780(PlayerIndexOf(m_pOwner), &pCamera, 0, &blend, NULL);
}

// @func 0x00460530
bool Unk_14b6400::vf_78()
{
    return m_128;
}

// @func 0x00460540
// Add count of item id (pickup message unless quiet, statistics, score, sound, first-time messages;
// learn also teaches the recipe of the same id).  Returns the amount added.
I32 Unk_14b6400::vf_80(U32 id, I32 count, bool quiet, bool sound, bool learn)
{
    I32 before = vf_a8(id);
    I32 added = sub_0088f30(&m_store, id, count);
    I32 after = vf_a8(id);
    const Unk_InvItem* pItem = sub_0088ed0(&m_store, id);
    if (pItem) {
        if (!quiet) {
            I32 type = 3;
            bool show = false;
            if (pItem->m_kind == 0 || pItem->m_kind == 2) {
                show = true;
            } else if (pItem->m_kind == 3) {
                type = 1;
                show = true;
            }
            if (show)
                sub_0611be0(HudOf(m_pOwner), id, after, before, 3, type, NULL, 5, -1, false);
        }
        sub_04f5070(g_15eed78, added, 0x888f6b5, id);
        sub_04f5690(g_15eed78, 0xa8818cb4, m_pOwner, id, 0, 0);
        if (Unk_NetIsNetGame() && pItem->m_50 != 0)
            sub_0438130(sub_03f4800(g_15d5d40, (Process*)m_pOwner), NULL, pItem->m_50, added);
        if (sound)
            sub_06c3ac0((Process*)m_pOwner, pItem->m_34);
        if (id == 0x21056c8b) {
            if (UnlockTutorialMessage(HudOf(m_pOwner), 0xf155d631)) {
                void* pMgr = g_156a488;
                if (!UNK_VCALL(bool, pMgr, 0x50)(pMgr))
                    sub_0841560(MessagesOf(m_pOwner), 0x9251b270);
            }
        } else {
            if (id == 0xdcfb0bb2 && before == 0 && added > 0)
                sub_0841560(MessagesOf(m_pOwner), 0xa3d4be6b);
            if (id == 0xeb88bb5e && before == 0 && added > 0)
                sub_0841560(MessagesOf(m_pOwner), 0xa75d67c7);
        }
    }
    if (learn) {
        const Unk_InvRecipe* pRecipe = sub_045b580(id);
        if (pRecipe && pRecipe->m_kind == 0 && !vf_180(id))
            vf_178(id, false);
    }
    return added;
}

// @func 0x00460830
I32 Unk_14b6400::vf_88(U32 category, I32 count, bool c)
{
    (void)c;
    const Unk_InvItem* pItem = NULL;
    return sub_00892a0(&m_store, category, count, &pItem);
}

// @func 0x00460860
// Produce the result of a recipe: 1 an event to weapon slot 7, 2 upgrades the melee weapon with the
// ingredients' item mask, 3 refits the attachment 0xfc346332, otherwise the item itself [I].
bool Unk_14b6400::vf_90(const Unk_InvRecipe* pRecipe, bool equip)
{
    U32 kind = pRecipe->m_kind;
    if (kind == 1) {
        void* pWeapons = WeaponsOf(m_pOwner);
        Process* pWeapon = UNK_VCALL(Process*, pWeapons, 0x108, I32)(pWeapons, 7);
        if (!pWeapon)
            return false;
        SendEvent(NoProcess(), 0x81465454, Unk_NetHandleOf(pWeapon), Unk_BoxedNone());
        return true;
    }
    if (kind == 3) {
        void* pWeapons = WeaponsOf(m_pOwner);
        U8* pEntry = UNK_VCALL(U8*, pWeapons, 0x420, U32)(pWeapons, 0xfc346332);
        if (!pEntry)
            return false;
        if (!UNK_AT(bool, pEntry, 0x28))
            return false;
        pWeapons = WeaponsOf(m_pOwner);
        Process* pWeapon = UNK_VCALL(Process*, pWeapons, 0x108, I32)(pWeapons, UNK_AT(I32, pEntry, 0x2c));
        Process* pProcessed = sub_067b840(pWeapon);
        if (pProcessed)
            UNK_AT(I32, pProcessed, 0x9b0) = 10;
        else
            UNK_AT(I32, pEntry, 0x24) = 10;
        return true;
    }
    if (kind == 2) {
        void* pWeapons = WeaponsOf(m_pOwner);
        void* pMelee = UNK_VCALL(void*, pWeapons, 0x1d0)(pWeapons);
        if (!pMelee)
            return false;
        U16 mask = 0;
        for (U64 i = 0; i < pRecipe->m_pIngredients->m_count; i++) {
            const Unk_InvItem* pItem = FindItem(pRecipe->m_pIngredients->m_pItems[i].m_id);
            if (pItem)
                mask |= ItemBit(&pItem->m_id);
        }
        I32 amount = g_151dbf8.sub_038d710(0xa92deceb, Unk_NetHandleOf((Process*)m_pOwner), 0, NULL);
        UNK_VCALL(void, pMelee, 0x730, U16, I32)(pMelee, mask, amount);
        return true;
    }
    const Unk_InvItem* pItem = FindItem(pRecipe->m_id);
    if (!pItem)
        return false;
    I32 amount = pItem->m_24;
    amount += g_151dbf8.sub_038d710(sub_0be8610(pRecipe->m_id, "-parts", true),
                                    Unk_NetHandleOf((Process*)m_pOwner), 0, NULL);
    vf_80(pRecipe->m_id, amount, true, false, false);
    m_128 = true;
    if (equip && pRecipe->m_id != 0x2ce414c0) {
        void* pWeapons = WeaponsOf(m_pOwner);
        UNK_VCALL(void, pWeapons, 0x3e0, U32, bool, bool)(pWeapons, pRecipe->m_id, true, false);
        pWeapons = WeaponsOf(m_pOwner);
        UNK_VCALL(void, pWeapons, 0x50, I32)(pWeapons, 5);
    }
    return true;
}

// @func 0x00460d40
// Remove count of item id; returns the count left (-1: unknown item [I]).
I32 Unk_14b6400::vf_98(U32 id, I32 count)
{
    I32 removed = 0;
    I32 left = sub_0089490(&m_store, id, count, &removed);
    if (sub_0088ea0(&m_store, id) != -1) {
        sub_04f5070(g_15eed78, removed, 0x77d2ab38, id);
        sub_04f5690(g_15eed78, 0xdea144e4, m_pOwner, id, 0, 0);
    }
    if (left == 0) {
        const Unk_InvItem* pItem = sub_0088ed0(&m_store, id);
        if (pItem && pItem->m_kind == 2) {
            void* pWeapons = WeaponsOf(m_pOwner);
            UNK_VCALL(void, pWeapons, 0x220, void*, bool)(pWeapons,
                UNK_VCALL(void*, pWeapons, 0x118, U32)(pWeapons, id), false);
        }
    }
    return left;
}

// @func 0x00460e10
void Unk_14b6400::vf_a0(U32 id, U16 count)
{
    sub_0089500(&m_store, id, count);
}

// @func 0x00460e20
I32 Unk_14b6400::vf_a8(U32 id)
{
    return sub_0089540(&m_store, id);
}

// @func 0x00460e30
U32 Unk_14b6400::vf_b0(I32 slot)
{
    return sub_0089580(&m_store, slot);
}

// @func 0x00460e40
I32 Unk_14b6400::vf_b8(U32 id)
{
    return sub_0089d40(&m_store, id);
}

// @func 0x00460e50
I32 Unk_14b6400::vf_c0(U32 id)
{
    return sub_0089660(&m_store, id);
}

// @func 0x00460e60
U32 Unk_14b6400::vf_c8()
{
    return m_sel.m_recipe;
}

// @func 0x00460e70
const U16* Unk_14b6400::vf_d0()
{
    return sub_0089b60(&m_store);
}

// @func 0x00460e80
void Unk_14b6400::vf_d8()
{
    void* pWeapons = WeaponsOf(m_pOwner);
    UNK_VCALL(void, pWeapons, 0x468)(pWeapons);
}

// @func 0x00460ea0
// The menu has a page and, in single player, the player answers event 0x993613bc with true.
bool Unk_14b6400::vf_e0()
{
    U32 pages[8];
    if (sub_045b020(pages, 8, m_pOwner) == 0)
        return false;
    if (Unk_NetIsNetGame())
        return true;
    Unk_BoxedValue ret = SendEvent(NoProcess(), 0x993613bc, Unk_NetHandleOf((Process*)m_pOwner), Unk_BoxedNone());
    return sub_0becf20(Unk_AsBoxed(&ret), false);
}

// @func 0x00460f90
bool Unk_14b6400::vf_e8(U32 id)
{
    return sub_00895a0(&m_store, id);
}

// @func 0x00460fa0
bool Unk_14b6400::vf_f0(U32 kind)
{
    return sub_00897a0(&m_store, kind);
}

// @func 0x00460fb0
bool Unk_14b6400::vf_f8(U32 id)
{
    return sub_0089850(&m_store, id);
}

// @func 0x00460fc0
I32 Unk_14b6400::vf_100()
{
    return sub_00898f0(&m_store);
}

// @func 0x00460fd0
// Next item of the store that vf_140 accepts, or id.
U32 Unk_14b6400::vf_108(U32 id)
{
    U32 cur = sub_0089950(&m_store, id);
    // Q14: reject a full cycle before entering the loop. Each subsequent
    // step stops at either the original ID or a stationary cursor.
    if (cur == id)
        return id;
    for (;;) {
        if (vf_140(sub_0088ed0(&m_store, cur)))
            return cur;
        U32 next = sub_0089950(&m_store, cur);
        if (next == id || next == cur)
            break;
        cur = next;
    }
    return id;
}

// @func 0x00461050
// Previous item of the store that vf_140 accepts, or id.
U32 Unk_14b6400::vf_110(U32 id)
{
    U32 cur = sub_0089a10(&m_store, id);
    // Q14: reject a full cycle before entering the loop. Each subsequent
    // step stops at either the original ID or a stationary cursor.
    if (cur == id)
        return id;
    for (;;) {
        if (vf_140(sub_0088ed0(&m_store, cur)))
            return cur;
        U32 next = sub_0089a10(&m_store, cur);
        if (next == id || next == cur)
            break;
        cur = next;
    }
    return id;
}

// @func 0x004610d0
bool Unk_14b6400::vf_118(U32 id)
{
    const Unk_InvRecipe* pRecipe = sub_045b580(id);
    return pRecipe ? vf_120(pRecipe) : false;
}

// @func 0x00461150
// The recipe is known, its result is useful now and every ingredient is carried.
bool Unk_14b6400::vf_120(const Unk_InvRecipe* pRecipe)
{
    if (!pRecipe)
        return false;
    if (pRecipe->m_kind == 0 && vf_e8(pRecipe->m_id))
        return false;
    if (!vf_180(pRecipe->m_id))
        return false;
    const Unk_InvItemTable* pTable = ItemTable();
    if (pRecipe->m_kind == 2) {
        void* pWeapons = WeaponsOf(m_pOwner);
        if (!UNK_VCALL(void*, pWeapons, 0x1d0)(pWeapons))
            return false;
    }
    if (pRecipe->m_kind == 3) {
        void* pWeapons = WeaponsOf(m_pOwner);
        U8* pEntry = UNK_VCALL(U8*, pWeapons, 0x420, U32)(pWeapons, 0xfc346332);
        if (!pEntry)
            return false;
        if (!UNK_AT(bool, pEntry, 0x28))
            return false;
        pWeapons = WeaponsOf(m_pOwner);
        Process* pWeapon = UNK_VCALL(Process*, pWeapons, 0x108, I32)(pWeapons, UNK_AT(I32, pEntry, 0x2c));
        Process* pProcessed = sub_067b840(pWeapon);
        if (pProcessed && UNK_AT(I32, pProcessed, 0x9b0) > 0)
            return false;
        if (UNK_AT(I32, pEntry, 0x24) > 0)
            return false;
    }
    if (pRecipe->m_kind == 1) {
        void* pWeapons = WeaponsOf(m_pOwner);
        U8* pWeapon = sub_0699380(UNK_VCALL(Process*, pWeapons, 0x108, I32)(pWeapons, 7));
        if (!pWeapon)
            return false;
        if (UNK_AT(I32, pWeapon, 0x7dc) <= 0 && UNK_AT(I32, pWeapon, 0x7d8) <= 0)
            return false;
    }
    for (U64 i = 0; i < pRecipe->m_pIngredients->m_count; i++) {
        Unk_InvIngredient need = pRecipe->m_pIngredients->m_pItems[i];
        I64 slot = 0;
        while (slot < pTable->m_count && pTable->m_pItems[slot].m_id != need.m_id)
            slot++;
        if (slot >= pTable->m_count)
            return false;
        if (sub_0089580(&m_store, (I32)slot) < (U32)need.m_count)
            return false;
    }
    return true;
}

// @func 0x00461340
void Unk_14b6400::vf_128()
{
    sub_0466b50(m_sel.m_recipe);
}

// @func 0x00461350
// Progress of the workbench button hold, or (at most 1) of the craft animation.
float Unk_14b6400::vf_130()
{
    if (m_workbench && m_504.m_value > 0) {
        const U8* pSettings = (const U8*)LookupPointerInModule(0x9353ed16, 0x863652c5);
        const U8* p = UNK_AT(const U8* const, pSettings, 0x5e8);
        return (float)(g_156a480->field_a0 - m_504.m_value) / 300.0f / UNK_AT(const float, p, 0x18d4);
    }
    if (m_state != 1)
        return 0.0f;
    float duration = UNK_AT(const float, LookupPointer(0x75435dfa), 8);
    duration *= g_151dbf8.sub_038d490(0x81f23da, Unk_NetHandleOf((Process*)m_pOwner), 1.0f, NULL);
    const Unk_InvRecipe* pRecipe = vf_160(m_sel.m_recipe);
    if (pRecipe && pRecipe->m_kind == 2)
        duration *= g_151dbf8.sub_038d490(0xc9b59a9f, Unk_NetHandleOf((Process*)m_pOwner), 1.0f, NULL);
    float t = (float)(FrameOf((Process*)m_pOwner) - m_stateStamp.m_value) / 300.0f / duration;
    return t < 1.0f ? t : 1.0f;
}

// @func 0x004614c0
int8_t* Unk_14b6400::vf_138()
{
    return m_levels;
}

// @func 0x004614d0
// A kind 2 item that is no recipe's result, whose recipe is known, or that is carried.
bool Unk_14b6400::vf_140(const Unk_InvItem* pItem)
{
    if (!pItem || pItem->m_kind != 2)
        return false;
    I32 index = RecipeIndex(pItem->m_id);
    if (index == -1)
        return true;
    if (m_recipeMask & (1u << (index & 31)))
        return true;
    return vf_a8(pItem->m_id) > 0;
}

// @func 0x00461570
// A kind 3 item that a known, craftable recipe uses.
bool Unk_14b6400::vf_148(const Unk_InvItem* pItem)
{
    if (pItem->m_kind != 3)
        return false;
    const Unk_InvRecipeTable* pTable = RecipeTable();
    if (!pTable)
        return false;
    for (U32 i = 0; i < pTable->m_count; i++) {
        if (!(m_recipeMask & (1u << (i & 31))))
            continue;
        const Unk_InvRecipe* pRecipe = &pTable->m_pItems[i];
        for (U32 j = 0; j < pRecipe->m_pIngredients->m_count; j++)
            if (pRecipe->m_pIngredients->m_pItems[j].m_id == pItem->m_id && vf_120(pRecipe))
                return true;
    }
    return false;
}

// @func 0x00461680
// Save; game type 3 drops the counts (first 56 U16 of the record) of everything but ammo and item
// 0x9d6d748c.
void Unk_14b6400::vf_150(U8* pSave)
{
    sub_0089ad0(&m_store, pSave);
    UNK_AT(U32, pSave, 0x100) = m_recipeMask;
    memcpy(pSave + 0xe0, m_levels, sizeof(m_levels));
    if (Unk_NetIsNetGame() && sub_03ed940(g_15d5d40) == 3) {
        for (I64 i = 0; i != 0x38; i++) {
            U32 id = sub_0089590(&m_store, (I32)i);
            if (id != 0x9d6d748c && sub_06c4060(id) == 0)
                UNK_AT(U16, pSave, i * 2) = 0;
        }
    }
}

// @func 0x00461730
void Unk_14b6400::vf_158()
{
}

// @func 0x00461740
const Unk_InvRecipe* Unk_14b6400::vf_160(U32 index)
{
    const Unk_InvRecipeTable* pTable = RecipeTable();
    if (pTable->m_count > index && (m_recipeMask & (1u << (index & 31))))
        return &pTable->m_pItems[index];
    return NULL;
}

// @func 0x004617a0
U32 Unk_14b6400::vf_168()
{
    return RecipeTable()->m_count;
}

// @func 0x004617d0
Process* Unk_14b6400::vf_170()
{
    if (!Unk_NetIsNetGame())
        return NULL;
    const void* pRecord = sub_03fea40(g_15d5d40, PlayerIndexOf(m_pOwner));
    if (!pRecord)
        return NULL;
    return Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandle, pRecord, 8));
}

// @func 0x00461890
// Learn recipe id and top its ingredients up; returns whether it was new.
bool Unk_14b6400::vf_178(U32 id, bool b)
{
    (void)b;
    const Unk_InvRecipeTable* pTable = RecipeTable();
    if (!pTable)
        return false;
    for (U64 i = 0; (U32)i < pTable->m_count; i++) {
        if (pTable->m_pItems[i].m_id != id)
            continue;
        U32 bit = 1u << (i & 31);
        bool known = (m_recipeMask & bit) != 0;
        m_recipeMask |= bit;
        const Unk_InvRecipe* pRecipe = &pTable->m_pItems[i];
        bool played = false;
        for (U32 j = 0; j < pRecipe->m_pIngredients->m_count; j++) {
            const Unk_InvIngredient* pNeed = &pRecipe->m_pIngredients->m_pItems[j];
            I32 missing = pNeed->m_count;
            missing -= vf_a8(pNeed->m_id);
            if (missing <= 0)
                continue;
            vf_80(pNeed->m_id, missing, true, false, false);
            const Unk_InvItem* pItem = sub_0088ed0(&m_store, pNeed->m_id);
            if (!played && pItem) {
                sub_06c3ac0((Process*)m_pOwner, pItem->m_34);
                played = true;
            }
        }
        if (known)
            return false;
        ShowTutorialMessage(HudOf(m_pOwner), id, false, 0);
        sub_004cf10(id);
        return true;
    }
    return false;
}

// @func 0x00461a30
bool Unk_14b6400::vf_180(U32 id)
{
    I32 index = RecipeIndex(id);
    if (index == -1)
        return false;
    return (m_recipeMask & (1u << (index & 31))) != 0;
}

// INFERRED inline: two upgrades are not offered depending on a progress value.
static inline bool UpgradeHidden(U32 index)
{
    if (Upgrades()->m_pItems[index].m_id == 0x4a36b3a6 && g_15198f8.sub_00727f0() == 1)
        return true;
    return Upgrades()->m_pItems[index].m_id == 0x1410c6bd && g_15198f8.sub_00727f0() > 3;
}

// @func 0x004621d0
// Number of offered upgrades of a kind.
I32 Unk_14b6400::vf_190(U32 kind)
{
    I32 n = 0;
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++)
            if (Upgrades()->m_pItems[i].m_kind == kind && !UpgradeHidden(i))
                n++;
    }
    return n;
}

// @func 0x004622f0
// n-th offered upgrade of a kind; *pIndex (optional) receives its table index.
const Unk_InvUpgrade* Unk_14b6400::vf_198(I32 n, U32 kind, U32* pIndex)
{
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        I32 seen = 0;
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            if (Upgrades()->m_pItems[i].m_kind != kind || UpgradeHidden(i))
                continue;
            if (seen == n) {
                if (pIndex)
                    *pIndex = i;
                return &Upgrades()->m_pItems[i];
            }
            seen++;
        }
    }
    return NULL;
}

// @func 0x00462470
Unk_InvStore* Unk_14b6400::vf_1a0()
{
    return &m_store;
}

// @func 0x00462480
Unk_InvStore* Unk_14b6400::vf_1a8()
{
    return &m_store;
}

// @func 0x00462490
U32 Unk_14b6400::vf_1b0()
{
    return m_recipeMask;
}

// INFERRED inline: item that pays an upgrade of a kind, 0 when it is not paid.
static inline U32 UpgradePayItem(U32 kind)
{
    switch (kind) {
    case 0:  return 0xeb88bb5e;
    case 1:  return 0xdcfb0bb2;
    default: return 0;
    }
}

// @func 0x004624a0
// The next level of an upgrade can be bought: level left, tier reached, price carried.
bool Unk_14b6400::vf_1b8(I32 n, U32 kind)
{
    I32 index;
    const Unk_InvUpgrade* pUpgrade = vf_198(n, kind, (U32*)&index);
    if (!pUpgrade)
        return false;
    int8_t next = (int8_t)(m_levels[index] + 1);
    if (next >= pUpgrade->m_numLevels)
        return false;
    U32 payId = UpgradePayItem(pUpgrade->m_kind);
    if (payId == 0)
        return false;
    const Unk_InvUpgradeLevel* pLevel = &pUpgrade->m_pLevels[next];
    if (UNK_AT(const U32, g_156abe0, 0x16458) < pLevel->m_tier)
        return false;
    return vf_a8(payId) >= pLevel->m_cost;
}

// @func 0x00462540
bool Unk_14b6400::vf_1c0(I32 n, U32 kind)
{
    U32 index;
    const Unk_InvUpgrade* pUpgrade = vf_198(n, kind, &index);
    return sub_0466030(pUpgrade, index);
}

// INFERRED inline: tell the buff manager that an upgrade changed.
static inline void UpgradeChanged(U32 id, Character* pPlayer)
{
    Unk_NetBuff buff;
    buff.m_id = id;
    buff.m_amount = 0.0f;
    buff.m_itemId = 0;
    g_151dbf8.OnBuffAltered(&buff, (Process*)pPlayer, true);
}

// @func 0x00462570
// Raise upgrade id to at least level (clamped).  0xc9f3320e changes sub_0089660 of item 0x2ce414c0, so
// the carried packs are topped up.
void Unk_14b6400::vf_1c8(U32 id, int8_t level)
{
    if (!Unk_ScriptPointerGet(&g_15dfc00))
        return;
    for (U32 i = 0; i < Upgrades()->m_count; i++) {
        const Unk_InvUpgrade* pUpgrade = &Upgrades()->m_pItems[i];
        if (pUpgrade->m_id != id)
            continue;
        I32 oldSize = 0;
        if (id == 0xc9f3320e)
            oldSize = vf_c0(0x2ce414c0);
        int8_t last = (int8_t)(pUpgrade->m_numLevels - 1);
        if (m_levels[i] >= level)
            level = m_levels[i];
        if (level > last)
            level = last;
        m_levels[i] = level;
        sub_0a7db10((Process*)m_pOwner);
        if (id == 0xc9f3320e) {
            I32 newSize = vf_c0(0x2ce414c0);
            I32 have = vf_a8(0x2ce414c0);
            I32 packs = have / oldSize + (have % oldSize > 0);
            vf_80(0x2ce414c0, packs * (newSize - oldSize), true, false, true);
        }
        UpgradeChanged(pUpgrade->m_id, m_pOwner);
        return;
    }
}

// @func 0x00462740
void Unk_14b6400::vf_1d0(U32 index, int8_t level)
{
    if (!Unk_ScriptPointerGet(&g_15dfc00))
        return;
    if (Upgrades()->m_count <= index)
        return;
    if (level >= Upgrades()->m_pItems[index].m_numLevels)
        return;
    m_levels[index] = level;
    UpgradeChanged(Upgrades()->m_pItems[index].m_id, m_pOwner);
}

// @func 0x00462830
// Level of upgrade id, -1 when there is none.
I32 Unk_14b6400::vf_1d8(U32 id)
{
    int8_t level = -1;
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            if (Upgrades()->m_pItems[i].m_id == id) {
                level = m_levels[i];
                break;
            }
        }
    }
    return level;
}

// @func 0x00462900
I32 Unk_14b6400::vf_1e0(U32 index)
{
    return m_levels[index];
}

// @func 0x00462910
const Unk_InvUpgrade* Unk_14b6400::vf_1e8(U32 id, U32* pIndex)
{
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            const Unk_InvUpgrade* pUpgrade = &Upgrades()->m_pItems[i];
            if (pUpgrade->m_id == id) {
                *pIndex = i;
                return pUpgrade;
            }
        }
    }
    return NULL;
}

// @func 0x004629f0
// Learn every recipe.
void Unk_14b6400::vf_1f0()
{
    m_recipeMask = 0xffffffff;
    sub_004cf10(0xe0692bd3);
}

// @func 0x00462a10
void Unk_14b6400::vf_1f8()
{
    m_recipeMask = 0;
}

// @func 0x00462a20
void Unk_14b6400::vf_200()
{
    m_sel.m_page = 0;
    m_workbench = true;
    m_504.m_value = 0;
}

// @func 0x00462a40
void Unk_14b6400::vf_208()
{
    UNK_AT(U32, HudStateOf(m_pOwner), 0x1180) = 0;
    m_workbench = false;
    m_504.m_value = 0;
}

// @func 0x00462a80
// Workbench update: HUD fade f, timed setting 0xde27d166, then the page input.
bool Unk_14b6400::vf_210(float f)
{
    sub_0af1e10(&g_181dc20);
    U8* pHud = g_15ff120 + (U64)PlayerIndexOf(m_pOwner) * 0x5f0;
    UNK_AT(float, UNK_AT(U8*, pHud, 0x568), 0x1180) = f;
    struct { uint32_t value; uint32_t unk; } value;     // 8-byte slots; the second words are
    struct { int32_t value; uint32_t unk; } duration;   // never written [V 0x462afb]
    value.value = 0x85a17ade;
    duration.value = 0;
    sub_0bca830(0xde27d166, (uint32_t*)(g_15f5110 + 0x32c), &value.value, 100, &duration.value, 1.0f);
    Unk_Joypad* pPad = JoypadOf(m_pOwner);
    sub_0af4740(pHud, 0x40);
    return sub_0464f90(pPad, &m_sel);
}

// @func 0x00462b60
bool Unk_14b6400::vf_218()
{
    return m_workbench;
}

// @func 0x00462b70
// Set the backpack process.
void Unk_14b6400::vf_220(Process* p)
{
    U8* pOwner = (U8*)m_pOwner;
    Unk_ProcessHandle h = Unk_NetHandleOf(p);
    UNK_AT(Unk_ProcessHandleRec*, pOwner, 0xff8) = h.m_pRec;
    UNK_AT(U32, pOwner, 0x1000) = h.m_id;
    vf_d8();
}

// @func 0x00462bb0
// Kill the backpack when it is p.
void Unk_14b6400::vf_228(Process* p)
{
    if (BackpackOf(m_pOwner) == p) {
        ((PlayerBase*)m_pOwner)->sub_046e3d0();
        vf_d8();
    }
}

// @func 0x00462c80
void Unk_14b6400::vf_230()
{
    sub_008a8b0(&m_store);
}

// @func 0x00462c90
void Unk_14b6400::vf_238(U32 id)
{
    m_openId = id;
}

// @func 0x00462ca0
void Unk_14b6400::vf_240(I32 mode)
{
    m_mode = mode;
}

// @func 0x00462cb0
I32 Unk_14b6400::vf_248()
{
    return m_mode;
}

// @func 0x00462cc0
// The player is in state 0x3494d726 with the body layer in 0xfd8a8902 or 0x2ab1f677 (crafting).
bool Unk_14b6400::vf_250()
{
    if (!sub_0a7f180((Process*)m_pOwner, 0x3494d726))
        return false;
    U32 state = sub_09cd890(sub_09fad80(sub_07dcc00((NdGameObject*)m_pOwner)));
    // Q14: Match the branch order at the return.
    if (state == 0xfd8a8902 || state == 0x2ab1f677) return true;
    return false;
}

// @func 0x00462d20
float Unk_14b6400::vf_258(U32 id, float def)
{
    return sub_045b2e0(id, vf_138(), def);
}

// @func 0x00462d50
float Unk_14b6400::vf_260(U32 id)
{
    return (float)sub_045b220(id, vf_138());
}

// @func 0x00462d80
// Input of the open menu: page change, then the current page.
void Unk_14b6400::sub_0462d80(Unk_Joypad* pPad)
{
    U32 pages[4];
    U32 numPages = sub_045b020(pages, 4, m_pOwner);
    U32 sound;
    sub_045aa10(pPad, &m_sel, numPages, &sound);
    if (sound != 0) {
        // Q14: PlayPlayerSound written out; the spawn info then follows pages[] in the frame.
        U64 mem[0x220 / 8];
        sub_0702e10((Unk_SfxSpawnInfo*)mem, sound, Unk_NetHandleOf((Process*)m_pOwner), 0, 0x658ac43c, 3);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, NULL);
    }
    switch (pages[m_sel.m_page]) {
    case kPageCraft:
        sub_0462f50(pPad, &m_sel);
        break;
    case kPageUpgrade:
        sub_0463510(pPad, &m_sel);
        break;
    case kPageWorkbench:
        sub_0464f90(pPad, &m_sel);
        break;
    case kPageCollectible:
        sub_04638d0(pPad, &m_sel);
        break;
    case kPageNetStore:
        sub_0464e40(pPad, &m_sel);
        break;
    }
}

// INFERRED inline: interface sound spawned through sub_07033f0.
static inline void PlayMenuSound(StringId32 id)
{
    U64 mem[0x220 / 8];
    sub_07033f0(mem, id, 0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, NULL);
}

// INFERRED inline: player sound whose handle is kept (so that it can be stopped).
inline void Unk_14b6400::StartSound(StringId32 id)
{
    Unk_ProcessHandle h = Unk_NetHandleOf(PlayPlayerSound((Process*)m_pOwner, id));
    m_pSoundRec = h.m_pRec;
    m_soundId = h.m_id;
}

// @func 0x00462f50
// Craft page: choose a known recipe, start crafting it (also without the button when the menu was
// opened on a recipe).
void Unk_14b6400::sub_0462f50(Unk_Joypad* pPad, Unk_InvSelection* pSel)
{
    U32 old = m_sel.m_recipe;
    if (sub_0a44b40(pPad, 0x1453252a, true)) {
        I32 i = (I32)pSel->m_recipe;
        while (i > 0) {
            i--;
            if (m_recipeMask & (1u << (i & 31))) {
                pSel->m_recipe = i;
                break;
            }
        }
        if (old != m_sel.m_recipe)
            PlayMenuSound(0x85d65714);
        return;
    }
    if (sub_0a44b40(pPad, 0xeee6b233, true)) {
        U32 i = pSel->m_recipe;
        while (++i < vf_168()) {
            if (m_recipeMask & (1u << (i & 31))) {
                pSel->m_recipe = i;
                break;
            }
        }
        if (old != m_sel.m_recipe)
            PlayMenuSound(0x85d65714);
        return;
    }
    if (m_openId == 0 && !sub_0a44b40(pPad, 0x1fb1b78d, true))
        return;
    const Unk_InvRecipe* pRecipe = vf_160(pSel->m_recipe);
    if (!pRecipe || !vf_120(pRecipe))
        return;

    sub_07f4e80(0, true);
    CreateAction(1);
    {
        Unk_CommonUpdate* pUpdate = NewAnimUpdate(0x2ab1f677, &m_apFrame, 0.3f, 0.3f);
        Unk_CommonMove* pMove = new Unk_14b9018;
        AddAction(new Unk_CommonAction(pMove, new Unk_14b8ce8(0x2ab1f677), pUpdate));
    }
    m_468 = 0;
    SetState(1);
    pRecipe = vf_160(pSel->m_recipe);
    if (pRecipe) {
        U32 sound = pRecipe->m_1c;
        if (pRecipe->m_kind == 2) {
            void* pWeapons = WeaponsOf(m_pOwner);
            void* pMelee = UNK_VCALL(void*, pWeapons, 0x1d0)(pWeapons);
            if (pMelee) {
                switch (sub_06c0f30(pMelee)) {
                case 0x8cf13d78: sound = 0xa248914a; break;
                case 0xed1ca185: sound = 0xb56f1110; break;
                case 0x226d348e: sound = 0x363ac53c; break;
                case 0x37ed08bb: sound = 0x23baf909; break;
                case 0x4419ee1d: sound = 0x0bb3ca77; break;
                }
            }
        }
        StartSound(sound);
    }
    m_openId = 0;
    Process* pBackpack = BackpackOf(m_pOwner);
    if (pBackpack) {
        U32 animId = BackpackAnim(m_pOwner, 0x24, 0x20, 0x63e942ee, 0x61adcc98);
        Unk_SsAnimateParams params;
        params.m_fadeIn = 0.3f;
        params.m_animId = animId;
        params.m_startPhase = 1.0f;
        OverrideApOrigin(&params, m_apFrame);
        PlayBackpackAnim(pBackpack, &params);
    }
}

// @func 0x00463510
// Upgrade page: choose one of the kind 1 upgrades, start buying its next level.
void Unk_14b6400::sub_0463510(Unk_Joypad* pPad, Unk_InvSelection* pSel)
{
    UNK_AT(U8, UNK_AT(U8*, g_15ff120, 0x568), 0x24e8) = 0;     // always the first player's HUD [V]
    if (sub_0a44b40(pPad, 0x1453252a, true)) {
        int8_t old = pSel->m_28;
        I32 n = old - 1;
        pSel->m_28 = (int8_t)(n < 0 ? 0 : n);
        pSel->m_2c.m_value = g_156a480->field_a0;
        PlayPlayerSound((Process*)m_pOwner, old != pSel->m_28 ? 0x4fa99b1c : 0x387abe56);
    } else if (sub_0a44b40(pPad, 0xeee6b233, true)) {
        int8_t old = pSel->m_28;
        I32 last = vf_190(1) - 1;
        I32 n = pSel->m_28 + 1;
        pSel->m_28 = (int8_t)(last < n ? last : n);
        pSel->m_2c.m_value = g_156a480->field_a0;
        PlayPlayerSound((Process*)m_pOwner, old != pSel->m_28 ? 0x4fa99b1c : 0x387abe56);
    } else if (sub_0a44b40(pPad, 0x1fb1b78d, true)) {
        if (vf_1b8(pSel->m_28, 1)) {
            sub_07f4e80(0, true);
            CreateAction(1);
            Unk_CommonUpdate* pUpdate = NewAnimUpdate(0x2ab1f677, &m_apFrame, 0.2f, 0.2f);
            Unk_CommonMove* pMove = new Unk_14b9018;
            AddAction(new Unk_CommonAction(pMove, new Unk_14b8ce8(0x2ab1f677), pUpdate));
            m_468 = 1;
            SetState(1);
            StartSound(0xc2cc70f5);
        } else {
            PlayPlayerSound((Process*)m_pOwner, 0xf4312027);
        }
    }
}

// Sounds per collectible category.
static const U32 kCategoryEnterSounds[4]  = { 0xe6c03e22, 0x20165ad2, 0xcd2e284c, 0x974b4384 };   // 0x10db7d0
static const U32 kCategoryViewSounds[4]   = { 0x0c846911, 0x4c5ede80, 0x262455bc, 0xe3bd47f3 };   // 0x10db7e0
static const U32 kCategoryListenSounds[4] = { 0x2c0168d7, 0x6cdbdf46, 0x06a1547a, 0xc3384635 };   // 0x10db7f0

static inline void PlayCategorySound(Process* pPlayer, const U32* pSounds, I32 category)
{
    if ((U64)(I64)category <= 3)
        PlayPlayerSound(pPlayer, pSounds[category]);
}

// INFERRED inline: the viewer is at rest.
static inline bool ViewerIdle(void* pViewer)
{
    return !sub_031bf40(pViewer) && !sub_031bed0(pViewer) && !sub_031bf60(pViewer) && sub_031c040(pViewer) == 0.0f;
}

// INFERRED inline: previous / next entry of the category with wrap-around; m_14 is the first visible one
// and byte +0x520 of the settings the number of visible ones (read as a dword in one place [V 0x464496]).
static inline void PreviousEntry(Unk_InvSelection* pSel, const U8* pSettings)
{
    I32 old = pSel->m_entry;
    if (old == 0) {
        pSel->m_entry = CollectibleCount(pSel->m_category) - 1;
        if ((U32)CollectibleCount(pSel->m_category) < UNK_AT(const U8, pSettings, 0x520))
            pSel->m_14 = 0;
        else
            pSel->m_14 = (U8)(CollectibleCount(pSel->m_category) - UNK_AT(const I32, pSettings, 0x520));
    } else {
        pSel->m_entry = old - 1;
        if (old == pSel->m_14)
            pSel->m_14--;
    }
}
static inline void NextEntry(Unk_InvSelection* pSel, const U8* pSettings)
{
    if (pSel->m_entry == CollectibleCount(pSel->m_category) - 1) {
        pSel->m_entry = 0;
        pSel->m_14 = 0;
    } else {
        pSel->m_entry++;
        if (pSel->m_entry == UNK_AT(const U8, pSettings, 0x520) + pSel->m_14)
            pSel->m_14++;
    }
}

// INFERRED inline: remember the collectible for its dialog line (started by vf_48) unless the statistic
// "<id>-dialog" says that it was already spoken.
inline bool Unk_14b6400::QueueDialog(const Unk_InvSelection* pSel)
{
    U32 id = Collectible(pSel->m_category, pSel->m_entry)->m_id;
    m_4f4 = id;
    int32_t spoken = 0;
    sub_04f4990(g_15eed78, &spoken, sub_0be8610(id, "-dialog", true));
    if (spoken != 0)
        return false;
    m_4f8 = Collectible(pSel->m_category, pSel->m_entry)->m_name;
    m_500.m_value = sub_0a74fc0()->m_frame;
    return true;
}
inline void Unk_14b6400::QueueDialogOf(const Unk_InvSelection* pSel)
{
    U32 speaker = Collectible(pSel->m_category, pSel->m_entry)->m_3c;
    if (speaker != 0x3f9961fa && speaker != 0xb15a3dd3)
        return;
    if (!QueueDialog(pSel))
        return;
    if (speaker == 0xb15a3dd3)
        m_4f3 = true;
    else if (speaker == 0x3f9961fa)
        m_4f2 = true;
}

// INFERRED inline: after the viewer moved to another entry.
inline void Unk_14b6400::EntryChanged(Unk_InvSelection* pSel, void* pViewer, bool next)
{
    m_4f2 = false;
    m_4f3 = false;
    PlayPlayerSound((Process*)m_pOwner, 0x36c7fcca);
    if ((U32)CollectibleCount(pSel->m_category) < 2)
        return;
    pSel->m_0d = false;
    if (sub_0068dd0(g_156abe0)) {
        sub_0068d20(g_156abe0);
        if (!m_508 && m_sel.m_10 != -1)
            m_sel.m_10 = -1;
    }
    if (next)
        sub_031bea0(pViewer);
    else
        sub_031beb0(pViewer);
    QueueDialogOf(pSel);
}

// @func 0x004638d0
// Collectibles page.  Three levels: categories (m_entry == -1), entries, and the viewer (m_viewing).
void Unk_14b6400::sub_04638d0(Unk_Joypad* pPad, Unk_InvSelection* pSel)
{
    I32 lastCategory = 3;
    if (CollectibleCount(3) == 0)
        lastCategory = UNK_AT(U8, g_15f5110, 0x2fc) ? 1 : 2;
    void* pMgr = g_156a488;
    if (UNK_VCALL(bool, pMgr, 0x50)(pMgr))
        lastCategory = 0;

    if (pSel->m_viewing) {
        const U8* pSettings = UNK_AT(const U8* const, UNK_AT(const U8* const, LookupPointer(0x9353ed16), 0x5e8), 0);
        void* pViewer = g_158d680 + 0x10;
        if (sub_0a44b40(pPad, 0xab885c65, true) && ViewerIdle(pViewer) && !pSel->m_15 && !pSel->m_0f) {
            NextEntry(pSel, pSettings);
            EntryChanged(pSel, pViewer, true);
            return;
        }
        if (sub_0a44b40(pPad, 0x536225b2, true) && ViewerIdle(pViewer) && !pSel->m_15 && !pSel->m_0f) {
            PreviousEntry(pSel, pSettings);
            EntryChanged(pSel, pViewer, false);
            return;
        }
        if (sub_0a44b40(pPad, 0x59b8ed4a, true) && !sub_031bf40(pViewer) && !sub_031bf60(pViewer)
            && sub_031c040(pViewer) == 0.0f) {
            if (sub_031bf20(pViewer)) {
                sub_031be80(pViewer);
                PlayCategorySound((Process*)m_pOwner, kCategoryViewSounds, pSel->m_category);
            } else if (sub_031bef0(pViewer)) {
                sub_031be90(pViewer);
                PlayPlayerSound((Process*)m_pOwner, 0x127d59ff);
            }
            pSel->m_0d = false;
            return;
        }
        if (sub_0a44b40(pPad, 0x964f408d, true) && !sub_031bf60(pViewer) && !sub_031bf40(pViewer)
            && !sub_031bed0(pViewer) && sub_031c040(pViewer) == 0.0f) {
            if (Collectible(pSel->m_category, pSel->m_entry)->m_type == 1) {
                sub_031bec0(pViewer);
                pSel->m_0d = false;
                PlayCategorySound((Process*)m_pOwner, kCategoryListenSounds, pSel->m_category);
                if (Collectible(pSel->m_category, pSel->m_entry)->m_3c == 0xa7dc18cc && QueueDialog(pSel))
                    m_4f2 = true;
            } else if (Collectible(pSel->m_category, pSel->m_entry)->m_type == 2) {
                if (sub_0068dd0(g_156abe0))
                    return;
                sub_0068c60(g_156abe0, Collectible(pSel->m_category, pSel->m_entry)->m_3c);
                if (!m_sel.m_0e && m_sel.m_10 != -1)
                    m_508 = true;
                Unk_TaskNode* pNode = sub_0835010(&g_164a780_obj, Collectible(pSel->m_category, pSel->m_entry)->m_40);
                if (pNode && sub_0837a60(pNode)) {
                    int32_t seen = 0;
                    sub_04f4990(g_15eed78, &seen, Collectible(pSel->m_category, pSel->m_entry)->m_id);
                    if (seen == 0) {
                        m_sel.m_10 = pSel->m_entry;
                        return;
                    }
                }
                if (!m_508)
                    m_sel.m_10 = -1;
            }
            return;
        }
        if (sub_0a44b40(pPad, 0x9f3c1a4c, true) && !sub_031bf60(pViewer) && !sub_031bf40(pViewer)
            && !sub_031bed0(pViewer) && sub_031c040(pViewer) == 0.0f) {
            if ((sub_031bf80(pViewer) && Collectible(pSel->m_category, pSel->m_entry)->m_08 != 0)
                || (sub_031bfa0(pViewer) && Collectible(pSel->m_category, pSel->m_entry)->m_0c != 0)) {
                PlayPlayerSound((Process*)m_pOwner, pSel->m_0d ? 0x127d59ff : 0x2a47a0c6);
                pSel->m_0d = !pSel->m_0d;
                sub_0af4de0();
            }
        }
        return;
    }

    if (pSel->m_entry != -1) {
        const U8* pSettings = UNK_AT(const U8* const, UNK_AT(const U8* const, LookupPointer(0x9353ed16), 0x5e8), 0);
        if (sub_0a47160(pPad, 1, 0.25f, 0.1f)) {
            PreviousEntry(pSel, pSettings);
            PlayPlayerSound((Process*)m_pOwner, 0x36c7fcca);
        } else if (sub_0a47160(pPad, 2, 0.25f, 0.1f)) {
            NextEntry(pSel, pSettings);
            PlayPlayerSound((Process*)m_pOwner, 0x36c7fcca);
        } else if (sub_0a44b40(pPad, 0xbbab4066, true)) {
            UNK_AT(U32, UNK_AT(U8*, g_15ffd00, 0x568), 0x1828 + (I64)pSel->m_entry * 4) = 0;
            pSel->m_entry = -1;
            PlayPlayerSound((Process*)m_pOwner, 0x127d59ff);
        } else if (sub_0a44b40(pPad, 0x471acd7a, true)) {
            pSel->m_viewing = true;
            QueueDialogOf(pSel);
            const Unk_Collectible* pItem = Collectible(pSel->m_category, pSel->m_entry);
            float x0 = pItem->m_20;
            float x1 = pItem->m_24;
            float x2 = pItem->m_28;
            float x3 = Collectible(pSel->m_category, pSel->m_entry)->m_2c;
            const char* name = Collectible(pSel->m_category, pSel->m_entry)->m_name;
            sub_031be40(g_158d680 + 0x10, name, true, 0, -1, x0, x1, x2, x3);
            PlayCategorySound((Process*)m_pOwner, kCategoryViewSounds, pSel->m_category);
        }
        return;
    }

    // Categories: 2 is skipped when byte g_15f5110 +0x2fc is set.
    if (sub_0a47160(pPad, 1, 0.25f, 0.1f)) {
        pSel->m_14 = 0;
        I32 category = pSel->m_category == 0 ? lastCategory : pSel->m_category - 1;
        if (category == 2 && UNK_AT(U8, g_15f5110, 0x2fc))
            category = 1;
        pSel->m_category = category;
        PlayPlayerSound((Process*)m_pOwner, 0x36c7fcca);
    } else if (sub_0a47160(pPad, 2, 0.25f, 0.1f)) {
        pSel->m_14 = 0;
        I32 category = pSel->m_category == lastCategory ? 0 : pSel->m_category + 1;
        if (category == 2 && UNK_AT(U8, g_15f5110, 0x2fc))
            category = 3;
        pSel->m_category = category;
        PlayPlayerSound((Process*)m_pOwner, 0x36c7fcca);
    } else if (sub_0a44b40(pPad, 0xe5aa8fd7, true) || sub_0a44b40(pPad, 0x471acd7a, true)) {
        if (CollectibleCount(pSel->m_category) != 0) {
            pSel->m_entry = 0;
            pSel->m_14 = 0;
            PlayCategorySound((Process*)m_pOwner, kCategoryEnterSounds, pSel->m_category);
        }
    }
}

// @func 0x00464e40
// Network store page: buy the weapon upgrade or the ammo that sub_045ab00 asks for.
void Unk_14b6400::sub_0464e40(Unk_Joypad* pPad, Unk_InvSelection* pSel)
{
    void* pWeapons = WeaponsOf(m_pOwner);
    const Unk_InvWeaponSlotInfo* pSlots = UNK_VCALL(const Unk_InvWeaponSlotInfo*, pWeapons, 0x410)(pWeapons);
    Unk_InvPurchase buy;
    buy.m_id = 0;
    sub_045ab00(PlayerIndexOf(m_pOwner), pPad, pSel, pSlots, &buy);
    U32 id = buy.m_id;
    if (id == 0)
        return;
    if (buy.m_04 < 0) {
        pWeapons = WeaponsOf(m_pOwner);
        const void* pSlot = UNK_VCALL(const void*, pWeapons, 0x420, U32)(pWeapons, id);
        if (pSlot)
            sub_0465dd0(pSlot);
        return;
    }
    if (!Unk_NetIsNetGame())
        return;
    Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, (Process*)m_pOwner);
    if (!pTracker)
        return;
    if (!SpendInGameStoreCurrency(g_15dd368, PlayerIndexOf(m_pOwner), buy.m_cost))
        return;
    I32 level = buy.m_0c;
    sub_04316c0(pTracker, id, level);
    pWeapons = WeaponsOf(m_pOwner);
    UNK_VCALL(void, pWeapons, 0x458, U32, I32)(pWeapons, id, level);
    // Q14: PlayMenuSound written out; the spawn info then follows the other locals in the frame.
    U64 mem[0x220 / 8];
    sub_07033f0(mem, 0xd8156d0, 0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, NULL);
}

// INFERRED inline helpers of the workbench page.
static inline void ScriptEvent(StringId32 msg, const Unk_BoxedValue& p0, const Unk_BoxedValue& p1,
                               const Unk_BoxedValue& p2)
{
    Unk_BoxedValue p3 = Unk_BoxedNone();
    sub_0777390(&g_1642b90, msg, &p0, &p1, &p2, &p3);
}
static inline void ScriptEvent(StringId32 msg)
{
    ScriptEvent(msg, Unk_BoxedNone(), Unk_BoxedNone(), Unk_BoxedNone());
}
static inline Unk_BoxedValue Unk_BoxedInt(I32 n)
{
    Unk_BoxedValue v;
    UNK_AT(I32, &v.m_value, 0) = n;      // 32-bit store
    v.m_type = 2;
    return v;
}
// A workbench row: the weapon can be upgraded and is carried (+0x28) [I].
static inline bool UpgradableEntry(const Unk_54efc0Entry* e)
{
    return sub_06c2540(e->m_id) != NULL && UNK_AT(const bool, e, 0x28);
}
static inline U32 CollectibleTotal()
{
    const U8* p = g_156abe0;
    return sub_0626d10() ? UNK_AT(const U32, p, 0x1646c) : UNK_AT(const U32, p, 0x16458);
}

// @func 0x00464f90
// Workbench page.  Row 0 is the pair of holster upgrades (0x6d3f69a5 / 0x656d9371) when no weapon has
// that row, the other rows are the upgradable weapons of both kinds; columns are the upgrade types.
// The button must be held for +0x18d4 seconds; the sound and the script events 0xed7fb6ec (start),
// 0x9c11a144 (stop) accompany it.  Returns whether the leave button was pressed.
bool Unk_14b6400::sub_0464f90(Unk_Joypad* pPad, Unk_InvSelection* pSel)
{
    void* pWeapons = WeaponsOf(m_pOwner);
    const void* pSlots = UNK_VCALL(const void*, pWeapons, 0x410)(pWeapons);
    Unk_54efc0Entry longGuns[8];         // kind 0 [I]
    Unk_54efc0Entry shortGuns[8];        // kind 1 [I]
    I32 numLong  = sub_054efc0(pSlots, 0, longGuns, 8);
    I32 numShort = sub_054efc0(pSlots, 1, shortGuns, 8);
    I32 numRows = 1;
    const Unk_54efc0Entry* pEntry = NULL;
    for (I32 i = 0; i != numLong; i++) {
        if (!UpgradableEntry(&longGuns[i]))
            continue;
        if (pSel->m_18 == numRows)
            pEntry = &longGuns[i];
        numRows++;
    }
    for (I32 i = 0; i != numShort; i++) {
        if (!UpgradableEntry(&shortGuns[i]))
            continue;
        if (pSel->m_18 == numRows)
            pEntry = &shortGuns[i];
        numRows++;
    }

    int8_t level = 0;
    int8_t maxLevel = 0;
    I32 type = 0;
    I32 numCols = 0;
    const Unk_WeaponUpgradeLevel* pLevel = NULL;
    if (pEntry) {
        const Unk_WeaponUpgradeData* pData = (const Unk_WeaponUpgradeData*)sub_06c2540(pEntry->m_id);
        if (pData) {
            for (I32 i = 0; i != 11; i++) {
                I32 n = pData->m_types[i].m_count;
                if (n <= 0)
                    continue;
                if (pSel->m_20 == numCols) {
                    level = UNK_AT(const int8_t, pEntry, 8 + i);
                    pLevel = n > level ? &pData->m_types[i].m_pLevels[level] : NULL;
                    maxLevel = (int8_t)n;
                    type = i;
                }
                numCols++;
            }
        }
    } else if (pSel->m_18 == 0) {
        numCols = 2;
        type = pSel->m_20;
        if (type == 1)
            level = (int8_t)(vf_1d8(0x656d9371) + 1);
        else if (type == 0)
            level = (int8_t)(vf_1d8(0x6d3f69a5) + 1);
        maxLevel = 1;
    }

    U32 index;
    if (m_504.m_value > 0) {
        const U8* pSettings = UNK_AT(const U8* const, LookupPointerInModule(0x9353ed16, 0x863652c5), 0x5e8);
        float held = (float)(g_156a480->field_a0 - m_504.m_value) / 300.0f;
        if (!(held > UNK_AT(const float, pSettings, 0x18d4))) {
            if (sub_0a44b40(pPad, 0xbe3728e6, true))
                return false;
            sub_0a7f5c0(m_pSoundRec, m_soundId);
            m_504.m_value = 0;
            ScriptEvent(0x9c11a144);
            return false;
        }
        if (pLevel) {
            if (CollectibleTotal() < UNK_AT(const U32, pLevel, 0x1c))
                return false;
            if (vf_a8(0xeb88bb5e) < UNK_AT(const I32, pLevel, 0))
                return false;
            vf_98(0xeb88bb5e, UNK_AT(const I32, pLevel, 0));
            I32 newLevel = level + 1;
            pWeapons = WeaponsOf(m_pOwner);
            UNK_VCALL(void, pWeapons, 0x450, U32, I32, I32)(pWeapons, pEntry->m_id, type, newLevel);
            sub_0a7f5c0(m_pSoundRec, m_soundId);
            ScriptEvent(0x678d2c35, Unk_BoxedId(pEntry->m_id), Unk_BoxedInt(type), Unk_BoxedInt(newLevel));
            m_504.m_value = 0;
            ScriptEvent(0x9c11a144);
            sub_04f4bd0(g_15eed78, 1, 0xeab3b071, 0);
            if (newLevel != maxLevel || !sub_0465f10(pEntry->m_id, m_pOwner))
                return false;
            sub_04f4bd0(g_15eed78, 1, 0x21e654d7, 0);
            const void* pIds = sub_06bee00();        // {I32 count; U32* ids at +8}
            if (!pIds)
                return false;
            for (I64 i = 0; i < UNK_AT(const I32, pIds, 0); i++) {
                U32 id = UNK_AT(const U32* const, pIds, 8)[i];
                if (id != 0x8229e42a && id != pEntry->m_id && !sub_0465f10(id, m_pOwner))
                    return false;
            }
            sub_04f49d0(g_15eed78, 1, 0x549794d6, false);
            return false;
        }
        if (level != 0 || pSel->m_18 != 0)
            return false;
        const Unk_InvUpgrade* pUpgrade = vf_1e8(type == 0 ? 0x6d3f69a5 : 0x656d9371, &index);
        if (!pUpgrade || !sub_0466030(pUpgrade, index))
            return false;
        sub_0a7db10((Process*)m_pOwner);
        ScriptEvent(0x66f9022f, Unk_BoxedId(type == 0 ? 0xbaa4820c : 0xd09d7e11), Unk_BoxedNone(), Unk_BoxedNone());
        sub_0a7f5c0(m_pSoundRec, m_soundId);
        m_504.m_value = 0;
        ScriptEvent(0x9c11a144);
        const Unk_54efc0Entry* e = type == 0 ? longGuns : shortGuns;
        I32 count = type == 0 ? numLong : numShort;
        for (; count != 0; count--, e++) {
            if (UNK_AT(const bool, e, 0x28) && e->m_slot < 0) {
                pWeapons = WeaponsOf(m_pOwner);
                UNK_VCALL(void, pWeapons, 0x440, I32, U32)(pWeapons, type != 0 ? 3 : 1, e->m_id);
            }
        }
        return false;
    }

    if (sub_0a44b40(pPad, 0xbbab4066, true)) {
        I32 old = pSel->m_18;
        pSel->m_18 = old - 1 < 0 ? 0 : old - 1;
        pSel->m_1c.m_value = g_156a480->field_a0;
        pSel->m_20 = 0;
        PlayPlayerSound((Process*)m_pOwner, old != pSel->m_18 ? 0x85112e44 : 0xf4312027);
        return false;
    }
    if (sub_0a44b40(pPad, 0xe5aa8fd7, true)) {
        I32 old = pSel->m_18;
        pSel->m_18 = old + 1 <= numRows - 1 ? old + 1 : numRows - 1;
        pSel->m_1c.m_value = g_156a480->field_a0;
        pSel->m_20 = 0;
        PlayPlayerSound((Process*)m_pOwner, old != pSel->m_18 ? 0x85112e44 : 0xf4312027);
        return false;
    }
    if (sub_0a44b40(pPad, 0x1453252a, true)) {
        pSel->m_20 = pSel->m_20 - 1 < 0 ? 0 : pSel->m_20 - 1;
        pSel->m_24.m_value = g_156a480->field_a0;
        PlayPlayerSound((Process*)m_pOwner, 0xde6825a1);
        return false;
    }
    if (sub_0a44b40(pPad, 0xeee6b233, true)) {
        pSel->m_20 = pSel->m_20 + 1 <= numCols - 1 ? pSel->m_20 + 1 : numCols - 1;
        pSel->m_24.m_value = g_156a480->field_a0;
        PlayPlayerSound((Process*)m_pOwner, 0xde6825a1);
        return false;
    }
    if (sub_0a44b40(pPad, 0x1fb1b78d, true)) {
        bool canBuy;
        if (pLevel)
            canBuy = CollectibleTotal() >= UNK_AT(const U32, pLevel, 0x1c)
                     && vf_a8(0xeb88bb5e) >= UNK_AT(const I32, pLevel, 0);
        else
            canBuy = level == 0 && pSel->m_18 == 0
                     && vf_1e8(type == 0 ? 0x6d3f69a5 : 0x656d9371, &index) && vf_1b8(type, 0);
        if (canBuy) {
            m_504.m_value = g_156a480->field_a0;
            ScriptEvent(0xed7fb6ec);
            StartSound(0x1cf74a34);
        } else {
            PlayPlayerSound((Process*)m_pOwner, 0xf4312027);
        }
        return false;
    }
    return sub_0a44b40(pPad, 0x66af8814, true);
}

// @func 0x00465dd0
// Buy ammo for a weapon slot record (id +0x00, carried +0x28) in the network store.
void Unk_14b6400::sub_0465dd0(const void* pSlot)
{
    if (!sub_0403a70(g_15dd368))
        return;
    if (!UNK_AT(const bool, pSlot, 0x28))
        return;
    if (UNK_AT(const U32, pSlot, 0) == 0)
        return;
    I32 amount = 0;
    I32 cost = 0;
    U32 itemId = sub_06c3fc0(UNK_AT(const U32, pSlot, 0));
    I32 ammo = vf_a8(itemId);
    I32 capacity = vf_b8(itemId);
    if (!sub_054f350(PlayerIndexOf(m_pOwner), ammo, capacity, UNK_AT(const U32, pSlot, 0), &cost, &amount))
        return;
    if (!SpendInGameStoreCurrency(g_15dd368, PlayerIndexOf(m_pOwner), cost))
        return;
    I32 slot = sub_0387820(PlayerIndexOf(m_pOwner), UNK_AT(const U32, pSlot, 0));
    IncrementAmmoPurchaseCountForWeaponSlot(g_15dd368, PlayerIndexOf(m_pOwner), slot);
    vf_80(itemId, amount, true, false, false);
    // Q14: PlayMenuSound written out; the spawn info then follows the other locals in the frame.
    U64 mem[0x220 / 8];
    sub_07033f0(mem, 0xb25ffc0b, 0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, NULL);
}

// @func 0x00465f10
// Every upgrade type of the weapon is at its last level; true for weapons without upgrades or that
// are not carried.
bool Unk_14b6400::sub_0465f10(U32 weaponId, Character* pPlayer)
{
    const Unk_WeaponUpgradeData* pData = (const Unk_WeaponUpgradeData*)sub_06c2540(weaponId);
    if (!pData)
        return true;
    void* pWeapons = WeaponsOf(pPlayer);
    const void* pSlot = UNK_VCALL(const void*, pWeapons, 0x420, U32)(pWeapons, weaponId);
    if (!pSlot)
        return true;
    for (I32 i = 0; i < 11; i++) {
        I32 n = pData->m_types[i].m_count;
        if (n > 0 && n != UNK_AT(const int8_t, pSlot, 8 + i))
            return false;
    }
    return true;
}

// @func 0x00466030
// Buy the next level of an upgrade.  Statistics: kind 1 upgrades 0x52d8a03e, completed ones 0x614005ac,
// 0x47a386b9 once every (counted) kind 1 upgrade is at its last level.
bool Unk_14b6400::sub_0466030(const Unk_InvUpgrade* pUpgrade, I32 index)
{
    if (!pUpgrade)
        return false;
    I32 next = (int8_t)(m_levels[index] + 1);
    if (next >= pUpgrade->m_numLevels)
        return false;
    const Unk_InvUpgradeLevel* pLevel = &pUpgrade->m_pLevels[next];
    U32 payId = UpgradePayItem(pUpgrade->m_kind);
    if (payId == 0)
        return false;
    if (vf_a8(payId) < pLevel->m_cost)
        return false;
    if (UNK_AT(const U32, g_156abe0, 0x16458) < pLevel->m_tier)
        return false;
    if (pUpgrade->m_kind == 1) {
        sub_04f4bd0(g_15eed78, 1, 0x52d8a03e, 0);
        if (next == pUpgrade->m_numLevels - 1)
            sub_04f4bd0(g_15eed78, 1, 0x614005ac, 0);
    }
    vf_1c8(pUpgrade->m_id, (int8_t)next);
    vf_98(payId, pLevel->m_cost);
    if (pUpgrade->m_kind == 1 && Unk_ScriptPointerGet(&g_15dfc00)) {
        bool any = false;
        for (U32 i = 0; i < Upgrades()->m_count; i++) {
            const Unk_InvUpgrade* p = &Upgrades()->m_pItems[i];
            if (p->m_kind != 1 || p->m_id == 0x1410c6bd || p->m_id == 0x4a36b3a6)
                continue;
            any = true;
            if (m_levels[i] != (int8_t)(p->m_numLevels - 1))
                return true;
        }
        if (any)
            sub_04f49d0(g_15eed78, 1, 0x47a386b9, false);
    }
    return true;
}
