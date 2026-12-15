#pragma once
// Mirror of TU 464 private declarations in upstream player-inventory.cpp (b8c96b3).
// Kept identical for the companion implementation without changing upstream source.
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

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))
class ProcessInventoryBackPack : public NdSimpleObject
{
public:
    ProcessInventoryBackPack() : m_pTarget(NULL), m_targetId(0), m_attach(false) {}
    virtual ~ProcessInventoryBackPack();
    virtual void vf_58();                             // +0x058 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 'Init' [N]
    virtual void vf_78(Unk_Event* pEvent);            // +0x078
    virtual U32  vf_260();                            // +0x260
    virtual U32  vf_480(U64 a1);                      // +0x480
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

class Unk_InventoryObserver : public Unk_ScriptObserver
{
public:
    Unk_InventoryObserver() : Unk_ScriptObserver("", 0, "", 0), m_pChained(NULL) {}
    virtual ~Unk_InventoryObserver();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_pChained;   // +0x30 [V 0x467466] also notified; NULL after construction
};
extern Unk_InventoryObserver g_15dfc18;

#undef UNK_AT
// The existing TU 480 constructor symbol uses bool, but 0x46751f passes the integer 2.
void initPushUpdate(void*,U32,const BoundFrame*,int,float,float) __asm__("_ZN11Unk_14b7fe0C2EjPK10BoundFrameiff");

extern void* const g_1512c00;
extern void* const g_1512c10;
void sub_0c84610(U32);
extern void* vt_014b6678[];

void* ProcessInventoryBackPack_Factory(void*, void*);
extern Unk_TypeRecord g_15dfc50;
extern Unk_StateRecord g_15dfce0, g_15dfd00, g_15dfd20, g_15dfd40;

extern U8 g_17152a0;

struct Unk_InvHudPages;
struct Unk_InvWeaponSlotInfo;
void sub_045ae10(Unk_InvHudPages*, const Unk_InvSelection*, const Unk_InvWeaponSlotInfo*);
// TU 92, 0x8a010. Argument roles inferred at 0x461d2b.
void FillHudInventoryState(Unk_InvStore*, U8*, I32, I32, I32, void*, void*);

HudEventRec* sub_0611b80(Unk_GameHud*);
U32 sub_045b020(U32*, I32, Character*);

// TU 16 dialogue access and TU 72 collectible update. Prototypes from 0x45d9bd..45eabd.
void* sub_0023ae0(Character*, U32);
bool sub_0027960(void*, U32);
void AddPickedUpProfile(void*, U32, bool, U32);
