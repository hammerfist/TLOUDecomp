#pragma once
// Game net declarations (t1ps4/src/game/net): the net player tracker (net-player-tracker.cpp
// TU 397), the net game manager (net-game-manager.cpp TU 424), the buff manager
// (net-buff-manager.cpp TU 401) and their callers in that directory.
// NOT an original header.  Owner: o55-gnet-1.  Others may append; do not reorder.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_GAME_NET_H
#define UNK_GAME_NET_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Process, Unk_ProcessHandle, U8..U64

// Virtual call through a slot offset on an object whose class is not declared (same helper
// as unk/behavior.h's Unk_VirtualSlot, which this header does not pull in).
template <typename Fn>
static inline Fn Unk_NetVSlot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// Handle {own handle record, unique id} of a process; {NULL, 0} for NULL.  Inlined. [V 0x38da00]
static inline Unk_ProcessHandle Unk_NetHandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

// Scoped process write lock (process-critical-section.cpp, TU 1215).  Same declaration as the
// file-local copies in process-critical-section.cpp, ss-manager.cpp and ss-instance.cpp
// (proposal: move all of them to unk/process.h).
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;   // +0x00 [V]
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);   // 0xa76a80
    Unk_ScopedProcessWriteLock(Unk_ProcessHandleRec* pRec, U32 id, const char* file, int line, const char* func);
    ~Unk_ScopedProcessWriteLock();                                              // 0xa76c10
};

// ---------------------------------------------------------------------------
// Net game state and manager (net-info.cpp TU 445, net-game-manager.cpp TU 424).
// g_15dee08 / g_15d5d40 are also declared (same type) in unk/game-ai.h.
// ---------------------------------------------------------------------------
extern U8 g_15dee08[];   // net game state; byte +0x32 set in network games [V]
extern U8 g_15d5d40[];   // net game manager [V]
static inline bool Unk_NetIsNetGame() { return g_15dee08[0x32] != 0; }

struct Unk_NetPlayerTracker;   // net-player-tracker.cpp (TU 397); layout below where used
Unk_NetPlayerTracker* sub_03f4320(void* pMgr, Unk_ProcessHandleRec* pRec, U32 id); // 0x3f4320 tracker of a player handle [I]
Unk_NetPlayerTracker* sub_03f4800(void* pMgr, Process* pPlayer);            // 0x3f4800 tracker of a player [I]
Unk_NetPlayerTracker* GetMeNetPlayerTracker(void* pMgr, U32 index);         // 0x3ecb60 [N string-evidence]

// ---------------------------------------------------------------------------
// net-player-tracker.cpp (TU 397), as called from net-buff-manager.cpp.
// ---------------------------------------------------------------------------
// Source of a buff as reported by the buff queries: {id, kind, level}; kind 1 = booster
// (net-buff-manager 0x38dc60).  Cleared to all zero when there is none. [V]
struct Unk_NetBuffSource
{
    U32 m_id;      // +0x00 [V]
    U8  m_kind;    // +0x04 [V] 1: booster (sub_038dc60)
    U8  m_level;   // +0x05 [V] passed to sub_0403820
};
static inline void Unk_NetBuffSourceClear(Unk_NetBuffSource* p)
{
    p->m_id = 0;
    p->m_kind = 0;
    p->m_level = 0;
}
bool  sub_0381fb0(Unk_NetPlayerTracker* t, U32 buffId, Unk_NetBuffSource* pSource);              // 0x381fb0 has the buff [I]
float sub_0389290(Unk_NetPlayerTracker* t, U32 buffId, float base, Unk_NetBuffSource* pSource);  // 0x389290
float sub_03893c0(Unk_NetPlayerTracker* t, U32 a, U32 b, float base, Unk_NetBuffSource* pSource); // 0x3893c0
void  UpdateAppliedBuffs(Unk_NetPlayerTracker* t);                                                // 0x383190 [N string-evidence]

// GetNetWeaponLoadoutSelection (0x38a9a0) [N string-evidence]: returns a 0x28-byte record
// (sret); only the first word is read by its callers here.  'screenIndex' from its assert.
struct Unk_NetWeaponLoadoutSel
{
    U32 m_weaponId;     // +0x00 [V] compared with sub_06c0f30 of a weapon [I]
    U8  pad_04[0x24];
};
Unk_NetWeaponLoadoutSel GetNetWeaponLoadoutSelection(I32 screenIndex, I32 b, I32 c);

// ---------------------------------------------------------------------------
// Callees of net-buff-manager.cpp in other directories.
// ---------------------------------------------------------------------------
// player.cpp (TU 482): checked downcast to the player (type record g_15e19e0). [V]
extern U8 g_15e19e0[];
Process* sub_049c990(Process* p);                  // 0x49c990
// TU 502 (no path): type record of the player snapshot class [I] (&g_15eaab0). [V]
void*    sub_04d6c80();                            // 0x4d6c80
// processweapon.cpp (TU 662): checked downcast (type record g_160e650). [V]
Process* sub_067b840(Process* p);                  // 0x67b840
// process-weapon-base.cpp (TU 684): weapon definition by item id (script module g_1610348). [V]
struct Unk_NetWeaponDef
{
    U8  pad_00[8];
    I32 m_slotKind;    // +0x08 [V] 0, 1, 2: weapon slot range in net-buff-manager 0x38d98e
};
const Unk_NetWeaponDef* sub_06be9d0(U32 itemId);   // 0x6be9d0
// hud.cpp (TU 606): sets byte +0x11c4 of the object at +0x568 of g_15ff120. [V]
extern U8 g_15ff120[];
void     sub_0610870(void* pHud, bool value);      // 0x610870

// net-booster-manager.cpp (TU 430): booster lookup on g_15dd368.  sub_0403820 returns
// {icon, index} in (rax, edx); {NULL, -1} when missing ('Missing booster icon %s'). [V]
extern U8 g_15dd368[];
struct Unk_NetBoosterIcon
{
    void* m_pIcon;   // [V] rax
    I32   m_index;   // [V] edx
};
void*              sub_04034a0(void* pMgr, U32 boosterId);                 // 0x4034a0 NULL for id 0
Unk_NetBoosterIcon sub_0403820(void* pMgr, void* pBooster, U32 level);     // 0x403820

// ---------------------------------------------------------------------------
// net-buff-manager.cpp (TU 401).  The manager is the .data object g_151dbf8 (GameInitInternal
// calls Init on it); no member function reads 'this' (in-TU callers pass an undefined rdi).
// Class name INFERRED from the file name.
// ---------------------------------------------------------------------------
typedef bool (*Unk_NetHasBuffFn)(U32 buffId, Unk_ProcessHandle hPlayer, Unk_NetBuffSource* pSource);
extern Unk_NetHasBuffFn g_159a128;   // set by Unk_NetBuffManager::Init (owner TU UNRESOLVED) [V]

struct Unk_NetBuff
{
    U32   m_id;       // +0x00 [V] buff id (switched on)
    float m_amount;   // +0x04 [V] converted to int
    U32   m_itemId;   // +0x08 [V]
};

#pragma pack(push, 4)
// 0x2c-byte record returned by sub_038dc60 (no callers; role UNRESOLVED). [V]
struct Unk_NetBuffIconDesc
{
    U32                m_type;       // +0x00 [V] 0x31 for a booster, else 0
    U32                pad_04;
    U64                field_08;     // +0x08 [V] 0
    U32                field_10;     // +0x10 [V] 0
    void*              m_pIcon;      // +0x14 [V] sub_0403820 icon; NULL by default
    I32                m_iconIndex;  // +0x1c [V] sub_0403820 index; -1 by default
    U32                field_20;     // +0x20 [V] 0
    I32                field_24;     // +0x24 [V] -1
    float              field_28;     // +0x28 [V] 1.0
};
#pragma pack(pop)

struct Unk_ScriptPointer;
class Unk_NetBuffManager
{
public:
    void  Init();                                                                                  // 0x38d2f0
    bool  sub_038d380(U32 buffId, Unk_ProcessHandle hPlayer, Unk_NetBuffSource* pSource);          // 0x38d380
    float sub_038d490(U32 buffId, Unk_ProcessHandle hPlayer, float base, Unk_NetBuffSource* pSource); // 0x38d490
    float sub_038d6a0(U32 buffId, U32 index, float base, Unk_NetBuffSource* pSource);              // 0x38d6a0
    I32   sub_038d710(U32 buffId, Unk_ProcessHandle hPlayer, I32 base, Unk_NetBuffSource* pSource);  // 0x38d710
    float sub_038d730(U32 a, U32 b, Unk_ProcessHandle hPlayer, float base, Unk_NetBuffSource* pSource); // 0x38d730
    I32   sub_038d7c0(U32 a, U32 b, Unk_ProcessHandle hPlayer, I32 base, Unk_NetBuffSource* pSource);  // 0x38d7c0
    void  OnBuffAltered(const Unk_NetBuff* pBuff, Process* pPlayer, bool added);                   // 0x38d870 [N]
    void  sub_038dc50();                                                                           // 0x38dc50 empty
    Unk_NetBuffIconDesc sub_038dc60(const Unk_NetBuffSource& source);                              // 0x38dc60

    void* m_script[3];   // +0x00 [V] Unk_ScriptPointer (unk/state-script.h) of symbol 0x8a2f9764
};
extern Unk_NetBuffManager g_151dbf8;

// ---------------------------------------------------------------------------
// Added for net-late-join.cpp (TU 399).
// ---------------------------------------------------------------------------
#include "unk/sce-net.h"   // Unk_NetSession, Unk_1524840 (g_1524840), Unk_NpConnIface, Unk_WebApi

// Net player tracker (net-player-tracker.cpp TU 397): the object returned by
// AddOrUpdateNetPlayer, sub_03f1850, sub_03ec900, GetMeNetPlayerTracker.  Fields [V] at the
// net-late-join.cpp offsets given; roles [I].
struct Unk_NetPlayerTracker
{
    virtual U32  vf_00();             // +0x00 [V 0x38bb63] member id (stored in the late-join id table)
    virtual I32 vf_08(); virtual void vf_10(); virtual bool vf_18(); // [V 0x3417a0, 0x34177b]
    virtual bool vf_20(bool flag);    // +0x20 [V 0x38b876]

    Unk_ProcessHandleRec* field_08;   // +0x008 [V 0x37dd03] handle {rec, id} of the player process
    U32 field_10;                     // +0x010 [V 0x37dd0c]
    U8  pad_014[0x200];
    I32 field_214;                    // +0x214 [V 0x38bb53] -1 for a late joiner
    U8  pad_218[0x21];
    U8  field_239;                    // +0x239 [V 0x38bdda]
    U8  pad_23a[0x36];
    I32 field_270;                    // +0x270 [V 0x38bce8]
    U8  pad_274[0x25c];
    U32 field_4d0;                    // +0x4d0 [V] connection index (sub_03d8760, g_1524840 slot 0x48)
    U8  pad_4d4[0x30];
    U8  field_504;                    // +0x504 [V] leaving [I]
    U8  pad_505[8];
    U8  field_50d;                    // +0x50d [V 0x38bc99]
    U8  field_50e;                    // +0x50e [V]
    U8  pad_50f;
    U8  field_510;                    // +0x510 [V]
    U8  field_511;                    // +0x511 [V]
    U8  field_512;                    // +0x512 [V]
};
Unk_NetPlayerTracker* sub_03f1850(void* pMgr, U32 memberId);                 // 0x3f1850 by member id [I]
Unk_NetPlayerTracker* sub_03ec900(void* pMgr, U32 index);                    // 0x3ec900 by index [I]
Unk_NetPlayerTracker* sub_03f4a70(void* pMgr);                               // 0x3f4a70 [I]
Unk_NetPlayerTracker* AddOrUpdateNetPlayer(void* pMgr, Unk_NetSession* pSession, void* pMember,
                                           U32 a, bool b);                   // 0x3f3870 [N curated]
void  AssignTeamToNewMember(void* pMgr, U32 memberId);                       // 0x3f1560 [N curated]
void  SyncGameState(void* pMgr, U32 memberId);                               // 0x3f34d0 [N curated]
U32   sub_03f4080(void* pMgr, U32 memberId);                                 // 0x3f4080
bool  sub_03fdd90(void* pMgr);                                               // 0x3fdd90
bool  sub_03fdea0(void* pMgr);                                               // 0x3fdea0
bool  sub_03fdf10(void* pMgr);                                               // 0x3fdf10
void  sub_03f1eb0(void* pMgr, U32 a, U32 b, U32 c, U32 d, U32 e);            // 0x3f1eb0
void  sub_03ec480(void* pMgr);                                               // 0x3ec480

// net-info.cpp (TU 445): predicates / setters on g_15dee08.  sub_0418770 is declared in
// unk/game-ai.h.
bool  sub_0418430(void* pInfo);                // 0x418430
bool  sub_0418450(void* pInfo);                // 0x418450
bool  sub_0418720(void* pInfo);                // 0x418720
void  sub_0418580(void* pInfo, const I32* p);  // 0x418580 (frame stamp)
static inline I32& Unk_NetInfo4a8() { return *(I32*)(g_15dee08 + 0x4a8); }   // [V 0x38c66e]
static inline I32& Unk_NetInfo4cc() { return *(I32*)(g_15dee08 + 0x4cc); }   // [V 0x38c0d6]
static inline U64  Unk_NetInfo160() { return *(const U64*)(g_15dee08 + 0x160); }   // [V] session id [I]

// Match sessions (ndlib/net net-session.cpp; class in unk/sce-net.h).  g_151dc30 is
// 'g_matchSession' [N assert 'g_matchSession.IsHost()' at 0x38ba17]; g_151c030 is a second
// session [I].  The match session continues past the declared Unk_NetSession fields:
extern Unk_NetSession g_151dc30;
extern Unk_NetSession g_151c030;
static inline I32& Unk_MatchSession1af0() { return *(I32*)((U8*)&g_151dc30 + 0x1af0); }   // [V] connection index
static inline U8&  Unk_MatchSession1af4() { return *((U8*)&g_151dc30 + 0x1af4); }         // [V] flag

// net-event / net-message senders (TU 418): send message 'msg' with size bytes to a connection.
void  sub_03d8760(U32 connIndex, U32 msg, const void* pData, U32 size);   // 0x3d8760
void  sub_03d77c0(U32 memberId);    // 0x3d77c0
void  sub_03d7b30(U32 memberId);    // 0x3d7b30
void  sub_03d80b0();                // 0x3d80b0
void  sub_03d8360();                // 0x3d8360
void  sub_03d8690(U32 memberId);    // 0x3d8690

// net.cpp (TU 393) / flow (TU 409) / others: state machine and helpers.  The state name
// argument of sub_03afcc0 is not read by it (debug text only).
void  sub_037c3b0(U32 a, U32 msg, const Unk_NetSessionMember* pHost, U64 sessionId, U32 e);  // 0x37c3b0
void  sub_037adf0(Unk_NetSession* pSession);   // 0x37adf0
void  sub_037c880(U32 a);                      // 0x37c880
void  sub_03afcc0(I32 state, const char* name); // 0x3afcc0 net state = state, stamp = frame
I32   sub_03afd20();                           // 0x3afd20 net state
void* sub_03b59b0();                           // 0x3b59b0
void  sub_037da00(void* p, bool b);            // 0x37da00 (net.cpp TU 394)

// Menu host (menuhost.cpp TU 380) at g_158d680 (same U8[] view as net-email.cpp).
extern U8 g_158d680[];
bool  sub_030e8b0(void* pHost, StringId32 id, U32 a, U32 b);   // 0x30e8b0
void  sub_030f5f0(void* pHost, StringId32 id, void (*fn)(const I32*), void* pUser);  // 0x30f5f0
bool  sub_030fcc0(void* pHost, bool b);                         // 0x30fcc0
void  sub_0310550(void* pHost);                                 // 0x310550
bool  sub_0310600(void* pHost, StringId32 id);                  // 0x310600
void  sub_03095f0(void* pHost);                                 // 0x3095f0

// Others called by net-late-join.cpp.  Layouts UNRESOLVED.
extern U8 g_15c3b60[];      // net stats (net-stats.cpp TU 416)
void  AddPlayer(void* pList, Unk_NetPlayerTracker* t);   // 0x3cbd90 [N curated] (g_15c3b60 + 0x68)
void  sub_03d0990(void* pStats, U32 a);                   // 0x3d0990
void  sub_038d1e0(void* p);                               // 0x38d1e0 (TU 400) on g_15dee08 +0x160 [I]
extern U8 g_15ffd10[];
void  sub_0841af0(void* p, StringId32 id, U32 value);     // 0x841af0 (TU 856)
extern U8 g_151f734[];      // options; bytes +0xaf, +0xb0 tested [V]
extern U8 g_15d38c0[];
void  sub_03eaf10(void* p);                               // 0x3eaf10 (TU 423)
void  sub_0405460(void* pBoosters);                       // 0x405460 (net-booster-manager.cpp, on g_15dd368)
void  sub_0435960(U32 a);                                 // 0x435960 (TU 455)

// [V] Net game manager lookups called from TU 386. Entry and rules
// types are local to net-menu-host.cpp, so only forward declare here.
struct Unk_NetGameEntry;
struct Unk_NetGameRules;
const Unk_NetGameEntry* sub_03fb220(void*, int32_t);
const uint32_t* sub_03ee650(void*, uint32_t);
Unk_NetGameRules* sub_03fc230(void*, uint32_t);
const uint8_t* sub_03fb450(void*, int32_t);
int32_t sub_03fb8a0(void*, uint32_t);

extern U8 g_159b218[];
// Called from the results control at 0x3606c0 / 0x360830.
U32 sub_039cb70(void* mgr);
U32 sub_04064f0(void* mgr, U32 value);
U32 sub_0407580(void* mgr, U32 value);
void sub_03b5b30();
void* sub_0395590(void* p);                               // 0x395590 (TU 405)
void  sub_03c17d0(U64 sessionId);                         // 0x3c17d0 (TU 412)
extern void* g_15c1f80;
void* sub_03a6f50(void* p);                               // 0x3a6f50 (TU 407)
extern U8 g_15965c0[];
void sub_03730f0(void* p, float value); // TU 389
void  sub_0370eb0(void* p);                               // 0x370eb0 (TU 389)
void  sub_0371600(void* p);                               // 0x371600
void  sub_0372ff0(void* p, U32 a);                        // 0x372ff0
bool  sub_0373200(void* p);                               // 0x373200
bool  sub_0794e60(void* p, U32 a);                        // 0x794e60 (TU 771) on g_1524a70 +0x40
extern void* g_16f12d8;     // object with slot +0x40 (session, session id) -> int [V 0x38c188]
extern I32 g_159a120;       // frame stamp (sub_0a750c0) [V]
extern U32 g_159a124;       // counter [V]
extern U32 g_151dbe0[5];    // .data [V 0x38bf50]

extern U8 g_15c2e40;        // flag: leave the late join [V 0x38c3a5]

// net-late-join.cpp (TU 399).
bool sub_038b540(U32 memberId);            // 0x38b540
bool sub_038b600(bool all);                // 0x38b600
bool IsMeLateJoining();                    // 0x38b710 [N string-evidence]
void sub_038b780();                        // 0x38b780
I32  GetLateJoinSlotIndex();               // 0x38b8f0 [N string-evidence]
void LateJoin_Start_Host(U32 a);           // 0x38b9f0 [N string-evidence]
void sub_038ba70(void* pMember);           // 0x38ba70
void sub_038bc10();                        // 0x38bc10
void Callback_LateJoin_Host();             // 0x38bc50 [N string-evidence]
void sub_038bf50(U32 value);               // 0x38bf50
bool sub_038bf70(U32 value);               // 0x38bf70
void sub_038bfd0(const I32* pEvent);       // 0x38bfd0
void sub_038c5d0();                        // 0x38c5d0
void sub_038c660();                        // 0x38c660
void sub_038c6f0();                        // 0x38c6f0
bool sub_038c720();                        // 0x38c720
void sub_038c8d0(const I32* pEvent);       // 0x38c8d0


// ---------------------------------------------------------------------------
// Added for net.cpp (TU 394).
// ---------------------------------------------------------------------------
U32   sub_03ee2b0(void* pMgr);              // 0x3ee2b0 number of trackers [I]
void  sub_03100c0(void* pHost, U32 a);      // 0x3100c0 (menuhost.cpp TU 380)
void* sub_0991aa0(const char* path, const char* cryptPath, const char* key, char* pOut, void* e);  // 0x991aa0 (http.cpp TU 1022) [I]
extern U8 g_151dbb0[];                      // net script observer (.data; class UNRESOLVED)

// Update handlers: a table of 10 pointers (sub_037da50 / sub_037db40 / sub_037dbe0). [V]
class Unk_NetUpdateHandler
{
public:
    virtual ~Unk_NetUpdateHandler();        // +0x00 / +0x08 (deleting, called by sub_037db40)
    virtual void vf_10();                   // +0x10 [V 0x37db7a]
    virtual bool vf_18();                   // +0x18 [V 0x37db6c] finished [I]
    virtual void vf_20(U32 a);              // +0x20 [V 0x37dc1d]
};

// net.cpp (TU 394).
U32   sub_037d0e0();                                                 // 0x37d0e0
bool  sub_037d130(U32 mask);                                         // 0x37d130
I32   sub_037d270(const char* path);                                 // 0x37d270
int   sub_037d860(const char* a, const char* name, bool copy, char* pOut, void* e);   // 0x37d860
I32   sub_037d960();                                                 // 0x37d960
I32   sub_037d970(const char* path, void* buf, I32 size);           // 0x37d970
void  AddUpdateHandler(Unk_NetUpdateHandler** handlers, Unk_NetUpdateHandler* h);   // 0x37da50 [N string-evidence]
void  sub_037db40(Unk_NetUpdateHandler** handlers);                 // 0x37db40
void  sub_037dbe0(Unk_NetUpdateHandler** handlers, U32 a);          // 0x37dbe0
void  sub_037dc50();                                                 // 0x37dc50
U32   sub_037dc60(Process** out, U32 max);                          // 0x37dc60
struct Unk_BitStream;
class BoundFrame;
void  sub_037cdc0(Unk_BitStream* bs, BoundFrame* pFrame);            // 0x37cdc0 write a bound frame
void  sub_037cf60(Unk_BitStream* bs, BoundFrame* pFrame);            // 0x37cf60 read a bound frame

// gamedata.cpp (TU 837; class declared privately there) and net-drm.cpp (TU 1029).
class Unk_GameData;
extern Unk_GameData g_1647420;
char*       sub_0809680(Unk_GameData* pData);   // 0x809680 data directory [I]
const char* sub_0997a20();                      // 0x997a20 (net-drm.cpp)
// net-event-pickup.cpp (TU 4xx area, not reconstructed): request the interaction over the network
// (who, object user id).  Same prototype as carry-object-stand.cpp's local declaration; declared by
// o55-gint-1 for conversation-piece.cpp.
void sub_041d1a0(Process* pWho, StringId32 objUserId);

// ---------------------------------------------------------------------------
// Added by o55-gnet-2 for net-character-event-handler.cpp (TU 441).
// NetCharacter [N type record "NetCharacter", vtable 0x14b04a8, size 0xcc20; parent PlayerBase,
// itself a Character].  PlayerBase is not declared, so its members are part of this view.
// Fields [V] at the TU 441 addresses given; roles [I] unless noted.
// ---------------------------------------------------------------------------
#include "unk/game-object.h"   // Character, NdGameObject, BoundFrame, Unk_Vec4
#include "unk/ndlib-util.h"    // Unk_BitStream, Unk_PosRot, BoxedValue

class SsAnimate;

// Attack record carried by the attack event 0x539335e (param 0, a pointer; sub_003dd90).
// 'pAttack' and m_sourceWeaponId from the CheckAttackDamage assert [N].
struct Unk_NetAttack
{
    U8                    pad_00[8];
    Unk_ProcessHandleRec* m_attackerRec;     // +0x08 [V 0x41355] attacker handle
    U32                   m_attackerId;      // +0x10 [V]
    U8                    pad_14[0x8c];
    StringId32            m_sourceWeaponId;  // +0xa0 [N assert]
    I32                   m_kind;            // +0xa4 [V] 0, 1, 2 (5 tested): attack type [I]
    U8                    pad_a8[8];
    U32                   m_damage;          // +0xb0 [V] 'damageTotal' in the assert [I]
    U8                    pad_b4[0x840 - 0xb4];
    float                 field_840;         // +0x840 [V 0x413ed4] kept only inside the facing cone
    U8                    pad_844[0x878 - 0x844];
    U8                    field_878;         // +0x878 [V 0x4139c1] bit 3, bit 4: damage results
    U8                    pad_879[0x889 - 0x879];
    U8                    field_889;         // +0x889 [V] bit 1
    U8                    pad_88a[0x9b4 - 0x88a];
    U16                   field_9b4;         // +0x9b4 [V] bit 0
};

// Armor damage list (0x3020 bytes, constructor sub_003aac0 of TU 35: zero, then the 256
// piece indices to -1).  Filled by sub_003ab00 / sub_003b280. [V]
struct Unk_ArmorDamageEntry      // 0x30 bytes
{
    I32 m_amount;                // +0x00 [V 0x4144be] (list +0x20)
    I32 m_piece;                 // +0x04 [V] -1 after construction; 'iPiece' [N assert]
    U8  pad_08[0x28];
};
struct Unk_ArmorDamageList
{
    U32                  field_00;
    U32                  m_count;          // +0x04 [V 0x414447]
    U8                   pad_08[0x18];
    Unk_ArmorDamageEntry m_entries[256];   // +0x20 [V] INFERRED: entries start at +0x20

    Unk_ArmorDamageList();                 // 0x3aac0
};

// Net snapshot (net-snapshot.cpp, TU 434): constructor 0x407800 (fields up to +0x490), anim
// command list +0x498 / +0x1d18 ('m_numAnimCommands < kMaxAnimCommands' [N], kMaxAnimCommands
// = 0xc4 [V]).  The class is probably the file's NetSnapshot ('NetSnapshot::kAnimCmdCustomPlugin'
// in the parser 0x4083a0) [I]; the anim list being part of the same object is INFERRED (it
// starts right after the last constructor field).  Also the data of NetCharacter event
// 0x883551b9 (param 0, a pointer).
struct Unk_NetSnapshotPart18   // +0x18, 0x218 bytes, constructor sub_00954f0 (TU 104 area) [V]
{
    Unk_NetSnapshotPart18();   // 0x954f0
    U8 m_data[0x218];
};

// Animation state block (0x90 bytes) at snapshot +0x3e0: constructor 0x407940 (inlined in
// 0x407800), bit-stream write 0x407c80 / read 0x4079a0.  Roles UNRESOLVED.
struct Unk_NetAnimState
{
    U32     m_anim[8];       // +0x00 [V] 7 bits each in the stream
    U16     field_20[8];     // +0x20 [V]
    U16     field_30[8];     // +0x30 [V]
    U8      field_40[8];     // +0x40 [V] 0xff after construction
    U8      field_48;        // +0x48 [V]
    int8_t  field_49;        // +0x49 [V]
    U32     field_4c;        // +0x4c [V] 1 bit; 1 after construction
    float   field_50;        // +0x50 [V] 3 bits, in 1/7 units
    U32     field_54;        // +0x54 [V] sent when non-zero
    U32     field_58;        // +0x58 [V] sent with field_60 when non-zero
    U32     pad_5c;
    Unk_PosRot field_60;     // +0x60 [V] (0, identity) after construction
    bool    field_80;        // +0x80 [V]
    bool    field_81;        // +0x81 [V]
    bool    field_82;        // +0x82 [V] (not set by the constructor)
    bool    field_83;        // +0x83 [V] (not set by the constructor)
    U8      field_84 : 2;    // +0x84 [V] bits 0..1
    U8      field_84_hi : 6; // [I] other bits untouched here
    U8      pad_85[3];
    float   field_88;        // +0x88 [V] sent only when field_84 bits are 0
    U32     pad_8c;

    Unk_NetAnimState();                       // 0x407940
    void sub_04079a0(Unk_BitStream* bs);      // 0x4079a0 read
    void sub_0407c80(Unk_BitStream* bs);      // 0x407c80 write
};

// Anim command (0x20 bytes).  Field use by type from the player 0x408210 [V].
struct Unk_NetAnimCmd
{
    union {
        U32         m_id;      // +0x00 types 0, 1, 5, 10
        const void* m_ptr;     // +0x00 types 2, 8
    };
    U32   m_08;                // +0x08
    U32   m_0c;                // +0x0c types 0, 1
    float m_10;                // +0x10 types 0, 1, 2, 8
    U32   m_14;                // +0x14 types 0, 1, 8, 10
    U32   m_type;              // +0x18 [V] 0..10 (kAnimCmd* [N 'NetSnapshot::kAnimCmdCustomPlugin'])
    U32   pad_1c;
};

// BoundFrame built by the second BoundFrame constructor sub_0a7b8e0 (unk/bound-frame.h). [V]
struct Unk_NetBoundFrame2
{
    alignas(16) U8 m_data[0x60];
    Unk_NetBoundFrame2() { sub_0a7b8e0((BoundFrame*)m_data); }
    BoundFrame&       Get()       { return *(BoundFrame*)m_data; }
    const BoundFrame& Get() const { return *(const BoundFrame*)m_data; }
};
#pragma pack(push, 1)
struct Unk_NetSnapshot31c
{
    U8  field_00[0x10];        // +0x31c
    U32 m_flags;               // +0x32c [V 0x4133d5] bits 6..11, 13 copied to the character
    U8  field_14;              // +0x330
};
#pragma pack(pop)

struct Unk_NetSnapshot
{
    U16        field_00;       // +0x000 [V]
    U8         field_02;       // +0x002 [V]
    U8         pad_03;
    U16        field_04;       // +0x004 [V]
    U16        pad_06;
    U32        field_08;       // +0x008 [V]
    U32        pad_0c;
    U64        field_10;       // +0x010 [V]
    Unk_NetSnapshotPart18 field_18;   // +0x018 [V]
    Unk_NetBoundFrame2 field_230;   // +0x230 [V]
    Unk_Vec4   field_290;      // +0x290 [V]
    BoundFrame field_2a0;      // +0x2a0 [V]
    U8         field_300[0x1c];
    Unk_NetSnapshot31c field_31c;   // +0x31c [V] 0x15 bytes, value-initialised (memset)
    U8         pad_331[0xf];
    Unk_NetBoundFrame2 m_frame;     // +0x340 [V]
    Unk_Vec4   m_dir;          // +0x3a0 [V] facing direction
    float      m_yaw;          // +0x3b0 [V] passed to sub_07c2580
    U32        field_3b4;      // +0x3b4 [V]
    I32        m_mode;         // +0x3b8 [V] sub_07bec40
    U32        pad_3bc;
    U32        field_3c0;      // +0x3c0 [V] (low 16 bits read by NetCharacter)
    I32        field_3c4;      // +0x3c4 [V] -1
    U8         pad_3c8[0x10];
    U8         field_3d8;      // +0x3d8 [V]
    U8         pad_3d9[7];
    Unk_NetAnimState field_3e0;   // +0x3e0 [V]
    Unk_Vec4   field_470;      // +0x470 [V]
    Unk_Vec4   field_480;      // +0x480 [V]
    U32        field_490;      // +0x490 [V]
    U32        pad_494;
    Unk_NetAnimCmd m_animCommands[0xc4];   // +0x498 [V]
    I32        m_numAnimCommands;          // +0x1d18 [N assert]

    Unk_NetSnapshot();                                                  // 0x407800
    void PreparseAddAnimCmd(const Unk_NetAnimCmd& cmd);                 // 0x409c00 [N assert]
    void sub_0409550(const void* p, U32 b, float f);                    // 0x409550 type 2
    void sub_0409610(U32 a, U32 b, U32 c, U32 d, float f);              // 0x409610 type 0
    void sub_04096f0(U32 a, U32 b, U32 c, U32 d, float f);              // 0x4096f0 type 1
    void sub_0409b50(U32 a, U32 b, U32 c);                              // 0x409b50 type 10
    void sub_0409d40(const void* p, U32 b, U32 c, float f);             // 0x409d40 type 8
};

// net-snapshot.cpp (TU 434): package item of an anim art group [N assert 'GetAnimArtGroup'].
void* GetAnimArtGroup(U32 netAnimGroup, U32 artGroup);   // 0x4076c0
extern I32 g_15dd548;   // .bss: high-water mark of Unk_NetSnapshot::m_numAnimCommands [V 0x4095eb]

// Anim command player (base vtable 0x14b24d0, 12 slots; default slots in
// net-anim-command-generator.cpp TU 403 and in TU 434).  Name UNRESOLVED.
class Unk_NetAnimCmdPlayer
{
public:
    virtual void Reset();                                               // +0x00 0x4081d0
    virtual void vf_08(U32 a, U32 b, U32 c, U32 d, float f);            // +0x08 type 0
    virtual void vf_10(U32 a, U32 b, U32 c, U32 d, float f);            // +0x10 type 1
    virtual void vf_18(const void* p, U32 b, float f);                  // +0x18 type 2 (0x409e10 empty)
    virtual void vf_20(U32 a);                                          // +0x20 type 3
    virtual void vf_28(U32 a);                                          // +0x28 type 4
    virtual void vf_30(U32 a);                                          // +0x30 type 9
    virtual void vf_38(U32 a, U32 b);                                   // +0x38 type 5
    virtual void vf_40();                                               // +0x40 type 6
    virtual void vf_48();                                               // +0x48 type 7
    virtual void vf_50(const void* p, U32 b, float f, U32 d);           // +0x50 type 8 (0x409e20 empty)
    virtual void vf_58(U32 a, U32 b, U32 c);                            // +0x58 type 10

    // 0x408210: Reset, then play the snapshot's commands until m_stop.  rdx (and any further
    // arguments of the callers in TU 403) are not read.
    void sub_0408210(const Unk_NetSnapshot* pSnapshot, const void* pUnused, U32 a, U32 b);

    U32        field_08;       // +0x08 [V] set by sub_0408210
    U32        field_0c;       // +0x0c [V]
    BoundFrame field_10;       // +0x10 [V] reset by slot 0
    U8         pad_70[4];
    bool       m_stop;         // +0x74 [V] cleared by slot 0, ends the loop
};

class NetCharacter : public Character
{
public:
    // net-character-event-handler.cpp (TU 441).
    void EventHandler(Unk_Event* pEvent);                     // 0x412740 vtable slot +0x78 [N assert]
    void HandleAttackEvent(Unk_Event* pEvent);                // 0x413530 [N assert]
    void ForwardAttackEvent(Unk_NetAttack* pAttack);          // 0x413c40 [N assert]
    bool CheckAttackDamage(Unk_NetAttack* pAttack, bool* pA, bool* pB, bool* pC);   // 0x413f00 [N assert]
    void sub_0414130(Unk_NetAttack* pAttack);                 // 0x414130
    void sub_04142d0(Unk_NetAttack* pAttack);                 // 0x4142d0
    void sub_0414370(Unk_NetAttack* pAttack);                 // 0x414370
    I32  HandleLocalArmorDamage(I32 damage, Unk_NetAttack* pAttack);   // 0x4143c0 [N assert]

    U8                    pad_5e8[0x5f0 - 0x5e8];
    U8                    field_5f0;        // +0x5f0 [V 0x41346e] bit 2
    U8                    pad_5f1[3];
    I32                   field_5f4;        // +0x5f4 [V] frame stamp
    I32                   field_5f8;        // +0x5f8 [V] frame stamp
    U8                    pad_5fc[0xfb0 - 0x5fc];
    Unk_Vec4              field_fb0;        // +0xfb0 [V]
    U8                    pad_fc0[0xfe0 - 0xfc0];
    void*                 field_fe0;        // +0xfe0 [V] passed to sub_07aabd0 / sub_07aad80
    U8                    field_fe8;        // +0xfe8 [V] armor slot 0 present [I]
    U8                    field_fe9;        // +0xfe9 [V] armor slot 1 present [I]
    U8                    pad_fea[0x1018 - 0xfea];
    U16                   field_1018;       // +0x1018 [V]
    U8                    pad_101a[0x1030 - 0x101a];
    U8                    field_1030[0xc230 - 0x1030];   // +0x1030 [V] object (sub_038f5a0, sub_0390660)
    U8                    field_c230;       // +0xc230 [V]
    U8                    field_c231;       // +0xc231 [V] 0, 1, 2
    U8                    pad_c232[0xc240 - 0xc232];
    U8                    field_c240[0xc2c0 - 0xc240];   // +0xc240 [V] object (sub_04d4f90)
    U8                    field_c2c0;       // +0xc2c0 [V]
    U8                    pad_c2c1[3];
    float                 field_c2c4;       // +0xc2c4 [V] sub_06c44d0 of the weapon
    I32                   field_c2c8;       // +0xc2c8 [V]
    U32                   pad_c2cc;
    I32                   field_c2d0;       // +0xc2d0 [V] frame of the last attack
    U8                    pad_c2d4[0xc390 - 0xc2d4];
    Unk_ProcessHandleRec* m_beltAttachmentRec;   // +0xc390 'm_beltAttachment' [N assert] handle
    U32                   m_beltAttachmentId;    // +0xc398
    U32                   pad_c39c;
    U8                    pad_c3a0[0x10];
    void*                 m_pReaction;      // +0xc3b0 [V] hit-reaction controller (net-character-reaction.cpp,
                                            //        vtable 0x14b0450): +0x28 (attack), +0x30, +0x38, +0x40
    SsAnimate*            field_c3b8;       // +0xc3b8 [V] returned by the animate controller (slot +0x20)
    void*                 field_c3c0;       // +0xc3c0 [V] slot +0x20 (BoundFrame*, U32)
    void*                 field_c3c8;       // +0xc3c8 [V] sub_002cf90 / sub_002d1d0 / sub_002d380
    void*                 field_c3d0;       // +0xc3d0 [V] slot +0x28 (U32)
    U8                    pad_c3d8[8];
    BoundFrame            field_c3e0;       // +0xc3e0 [V]
    U32                   field_c440;       // +0xc440 [V]
    U8                    pad_c444[0xc788 - 0xc444];
    U32                   field_c788;       // +0xc788 [V] script face anim id ('set-script-face-anim-id')
    U8                    pad_c78c[0xcb68 - 0xc78c];
    U32                   field_cb68;       // +0xcb68 [V]
    U8                    pad_cb6c[0xcbe0 - 0xcb6c];
    U8                    field_cbe0[0xcc10 - 0xcbe0];   // +0xcbe0 [V] object (sub_04e1190 / sub_04e11b0)
    U16                   field_cc10;       // +0xcc10 [V] flag bits 0, 2, 4..7, 9, 10
    U8                    pad_cc12[0xcc20 - 0xcc12];
};

// Callees of net-character-event-handler.cpp.  Signatures from `abi` and the call sites [I].
void   sub_002cf90(void* p, Unk_Event* pEvent);          // 0x2cf90 (on NetCharacter +0xc3c8)
void   sub_002d1d0(void* p, Unk_Event* pEvent);          // 0x2d1d0
void   sub_002d380(void* p, Unk_Event* pEvent);          // 0x2d380
void   sub_038f5a0(void* p, void* pData);                // 0x38f5a0 (TU 403 area)
void   sub_0390660(void* p, void* a, void* b);           // 0x390660
void   sub_03abd70(NetCharacter* p, void* pData);        // 0x3abd70 (net-character.cpp)
void   sub_04690b0(Character* p, Unk_Event* pEvent);     // 0x4690b0 event handler of the parent class [I]
void   sub_04d4f90(void* p);                             // 0x4d4f90
void   sub_04e1190(void* p, float t);                    // 0x4e1190
void   sub_04e11b0(void* p, float t);                    // 0x4e11b0
float  sub_06c44d0(void* pWeapon);                       // 0x6c44d0
void   sub_07aabd0(void* p, U32 id);                     // 0x7aabd0
void   sub_07aad80(void* p, U32 id);                     // 0x7aad80
Unk_NetAttack* sub_003dd90(const Unk_Event* pEvent);     // 0x3dd90 param 0 as a pointer, NULL without params
void   sub_00367a0(NetCharacter* p, Unk_NetAttack* pAttack);   // 0x367a0
bool   sub_03f3780(void* pMgr);                          // 0x3f3780 (net-game-manager.cpp; ignores pMgr)
void   sub_04f57e0(void* p, StringId32 weaponId, U32 b); // 0x4f57e0 (on g_0015eed78)
void   sub_04b92d0(void* pEntry, NetCharacter* p, bool a, bool b);   // 0x4b92d0
void   sub_0436630(Process* pPlayer, void* p);           // 0x436630
void   sub_03d88a0(Unk_Event* pEvent, U32 userId, U32 c);   // 0x3d88a0 (TU 418 area) send [I]
I32    sub_0380940(void* p, I32 amount, I32 slot, float time);   // 0x380940
I32    sub_03809b0(void* p, U8 a, I32 b, I32 c, I32 d, I32 e, float time);   // 0x3809b0
struct Unk_NetWeaponInfo
{
    U8 pad_00[0x39];
    U8 field_39;                                         // +0x39 [V 0x4140c4]
    U8 field_3a;                                         // +0x3a [V]
};
const Unk_NetWeaponInfo* sub_06bf230(StringId32 weaponId);   // 0x6bf230 (process-weapon-base.cpp)
I32    sub_003ab00(NetCharacter* p, Unk_NetAttack* pAttack, Unk_ArmorDamageList* pList, U32 d);   // 0x3ab00
I32    sub_003b280(NetCharacter* p, Unk_NetAttack* pAttack, Unk_ArmorDamageList* pList);          // 0x3b280
void   sub_003b7d0(NetCharacter* p, Unk_NetAttack* pAttack, Unk_ArmorDamageList* pList);          // 0x3b7d0
const U32* sub_04d82e0(NetCharacter* p, Unk_NetAttack* pAttack, BoundFrame* pOut);   // 0x4d82e0
const U32* sub_04db710(NetCharacter* p, Unk_NetAttack* pAttack, BoundFrame* pOut);   // 0x4db710
bool   sub_05ed970(Process* p);                          // 0x5ed970 (same as net-character-reaction.cpp)
bool   sub_05edb00(NetCharacter* p, Unk_NetAttack* pAttack);   // 0x5edb00
void   sub_041a2c0(Unk_NetAttack* pAttack, NetCharacter* p);   // 0x41a2c0
void   sub_042f700(Unk_NetAttack* pAttack, NetCharacter* p);   // 0x42f700
extern U8* const g_1512a18;      // relro: table of 0x43a0-byte records indexed by player +0x27d4 [V]
extern U8* g_15c2aa0;            // object; +0x10 frame counter [V 0x414500]
// Spawn info built by sub_07033f0 (TU 724): vtable 0x14d83b8, 0x220 bytes. [V]
struct Unk_SpawnInfo_14d83b8 : public Unk_ProcessSpawnInfo
{
    Unk_SpawnInfo_14d83b8(StringId32 id, U32 b);         // 0x7033f0
    U8 pad_58[0x220 - 0x58];
};


// ---------------------------------------------------------------------------
// Added by o55-gnet-2 for net-event/net-event-character-move.cpp (TU 451).
// Character-move net events.  Base (vtable 0x14b3838, 11 slots, +0x20 pure) and two
// subclasses: type 0xd (vtable 0x14b38a0, 0x380 bytes [I]) and type 0xe (vtable 0x14b3908).
// Class names INFERRED ('NetEventCharacterMove - ...' messages of this file).
// This is a layout-identical view of Unk_NetEvent (unk/sce-net.h) rather than a subclass:
// that header declares ~Unk_NetEvent out of line, while the destructors here are empty
// ('ret').  Slots +0x28, +0x30, +0x40 are the base event implementations (0x996c50,
// 0x996d60, 0x3dd9c0), declared but not defined here.
// ---------------------------------------------------------------------------
class Unk_NetEventConnection;
class Unk_NetEventCharMove
{
public:
    explicit Unk_NetEventCharMove(U8 type);                    // 0x4230d0
    virtual ~Unk_NetEventCharMove();                           // +0x00 0x426c10, +0x08 0x426c20
    virtual void vf_10(Unk_BitStream* bs);                     // +0x10 0x423150 read
    virtual void vf_18(Unk_BitStream* bs);                     // +0x18 0x423290 write
    virtual void vf_20(Unk_NetEventConnection* conn) = 0;      // +0x20 execute (pure here)
    virtual void vf_28(Unk_NetEventConnection* conn, U32 count, const U16* data);   // +0x28 0x996c50 (base)
    virtual void vf_30(Unk_NetEventConnection* conn, U64 arg); // +0x30 0x996d60 (base)
    virtual bool vf_38();                                      // +0x38 0x423120 expired [I]
    virtual bool vf_40();                                      // +0x40 0x3dd9c0 (base)
    virtual void* vf_48();                                     // +0x48 0x426c30 NULL (subclasses: +0x60)
    virtual Process* vf_50();                                  // +0x50 0x426c40 NULL (subclasses: the character [I])

    // Unk_NetEvent members (unk/sce-net.h).
    U8    m_type;              // +0x08
    U8    field_09;            // +0x09 delivery: 2 here
    U8    m_refCount;          // +0x0a
    bool  field_0b;            // +0x0b
    bool  field_0c;            // +0x0c
    bool  m_sendToObjectOwner; // +0x0d
    U8    pad_0e[2];
    U32   field_10;            // +0x10
    // Character move members [V 0x423150 / 0x423290]; roles [I].
    float m_time;              // +0x14 11-bit time (sub_0c00d70); compared with the clock
    U32   field_18;            // +0x18 14 bits; bit 0 selects the width of field_1c / field_2c
    U32   field_1c;            // +0x1c 13 or 32 bits: object id
    U32   field_20;            // +0x20 5 bits: mode (1..3 carry field_28 / field_30; 11..12 a frame)
    U32   field_24;            // +0x24
    float field_28;            // +0x28
    U32   field_2c;            // +0x2c 3 bits
    Unk_Vec4 field_30;         // +0x30
    U8    m_flag0 : 1;         // +0x40 bit 0: field_44 / field_48 present
    U8    m_flag1 : 1;         // +0x40 bit 1 (type 0xd)
    U8    m_flag2 : 1;         // +0x40 bit 2 (not touched here)
    U8    m_flag3 : 1;         // +0x40 bit 3 (type 0xe)
    U8    m_flagsHi : 4;
    U8    pad_41[3];
    float field_44;            // +0x44 8 bits in 1/255
    float field_48;            // +0x48 8 bits in 1/255
    bool  field_4c;            // +0x4c field_50..58 present
    U8    pad_4d[3];
    U32   field_50;            // +0x50
    float field_54;            // +0x54
    float field_58;            // +0x58
};

// Type 0xd (vtable 0x14b38a0).
class Unk_NetEventCharMove_d : public Unk_NetEventCharMove
{
public:
    Unk_NetEventCharMove_d();                                  // 0x4251d0
    virtual ~Unk_NetEventCharMove_d();                         // 0x426c50, 0x426c60
    virtual void vf_10(Unk_BitStream* bs);                     // 0x425260
    virtual void vf_18(Unk_BitStream* bs);                     // 0x425330
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x425400 (not reconstructed)
    virtual void* vf_48();                                     // 0x426c70
    virtual Process* vf_50();                                  // 0x425e50

    U32              m_numBits;      // +0x5c [V] 12 bits (tail padding of the base)
    U8               m_data[0x200];  // +0x60 [V] bit data
    Unk_NetAnimState field_260;      // +0x260 [V]
    Unk_NetBoundFrame2 field_2f0;    // +0x2f0 [V] sent for modes 11..12
    Unk_Vec4         field_350;      // +0x350 [V] 0x25 bytes from here cleared together
    Unk_Vec4         field_360;      // +0x360 [V]
    I32              field_370;      // +0x370 [V]
    U8               field_374;      // +0x374 [V]
    U8               pad_375[3];
    float            field_378;      // +0x378 [V]
};

// Type 0xe (vtable 0x14b3908).
class Unk_NetEventCharMove_e : public Unk_NetEventCharMove
{
public:
    Unk_NetEventCharMove_e();                                  // 0x426190
    virtual ~Unk_NetEventCharMove_e();                         // 0x426c80, 0x426c90
    virtual void vf_10(Unk_BitStream* bs);                     // 0x426200
    virtual void vf_18(Unk_BitStream* bs);                     // 0x4262a0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x426340 (not reconstructed)
    virtual void* vf_48();                                     // 0x426ca0
    virtual Process* vf_50();                                  // 0x426a50

    U32   m_numBits;           // +0x5c [V] 12 bits
    U8    m_data[0xc8];        // +0x60 [V]
    U32   field_128;           // +0x128 [V]
    I32   field_12c;           // +0x12c [V] -1..2 (sent + 1 in 2 bits)
    bool  field_130;           // +0x130 [V]
    U8    pad_131;
    I16   field_132;           // +0x132 [V]
};

// net-game-manager.cpp (TU 424): handle of the object with id `id` [I].
const Unk_ProcessHandle* sub_03f5870(void* pMgr, U32 id);   // 0x3f5870

// Appended by o55-gply-4 for player/player-event-handler.cpp (TU 560).  [V abi]
bool sub_0384e30(Unk_NetPlayerTracker* t);                            // 0x384e30 (net-player-tracker.cpp)
I32  sub_03f0470(void* pMgr);                                         // 0x3f0470 (net-game-manager.cpp), called on g_15d5d40

// net-interactable-manager.cpp (TU 436) and net-event-pickup.cpp (TU 448), as called by
// process-pickup.cpp (o55-gint-2).  net-interactable-manager.cpp (the definition, member names
// from there) and carry-object-stand.cpp keep file-local copies of the class.
class NetInteractableManager
{
public:
    bool AddNetInteractable(Process* pObj, const int32_t* pFrame);   // 0x411830 [DB name]
    void RemoveNetInteractable(uint32_t userId, bool kill);          // 0x411970
    void SetLocked(uint32_t userId, bool locked);                    // 0x411c80
};
extern NetInteractableManager g_15deb40;
void sub_041da90(Process* pWho, StringId32 objUserId, float respawnDelay);      // 0x41da90 net pickup event [I role]

// hud.cpp (TU 606): interaction icon records handed to the HUD of a screen (g_15ff120 + screen *
// 0x5f0, reached through the GOT slot 0x1512a10).  Record layout from the builders in
// interactable.cpp (TU 359, o55-gint-2) [V 0x2d1db4..0x2d1ecf, 0x2d2a11..0x2d2b73]; roles [I].
struct Unk_HudInteractRecord
{
    U32                   m_icon;      // +0x00 [V] icon id (control +0x98 / definition +0x84)
    U32                   pad_04;
    Unk_ProcessHandleRec* m_pRec;      // +0x08 [V] handle of the interactable
    U32                   m_id;        // +0x10 [V]
    U32                   pad_14;
    I32                   field_18;    // +0x18 [V] frame (g_1524a70.field_18 +0xa0)
    I32                   m_avail;     // +0x1c [V] GetAvailability
    U32                   field_20;    // +0x20 [V] control +0xa8 (not set on the 0x610e80 path)
    U8                    field_24;    // +0x24 [V]
    U8                    pad_25[3];
    U32                   field_28;    // +0x28 [V] 0
    U8                    field_2c;    // +0x2c [V] 0
    U8                    field_2d;    // +0x2d [V] interactable present
    U8                    pad_2e[2];
    BoundFrame            m_frame;     // +0x30 [V]
    Unk_Vec4              field_90;    // +0x90 [V]
    Unk_Vec4              field_a0;    // +0xa0 [V]
    float                 field_b0;    // +0xb0 [V] float (vmovss in hud.cpp 0x61110d, 0x6114cb; render-50)
    float                 field_b4;    // +0xb4 [V] float (same evidence)
    float                 field_b8;    // +0xb8 [V] 1.0 after the hud.cpp resets (render-50, hud.cpp 0x60f764)
    U32                   pad_bc;

    Unk_HudInteractRecord() : m_pRec(NULL), m_id(0), field_18(0) {}   // inlined [V 0x2d1dbb..0x2d1dda]
};
void sub_0610e80(void* pHud, const Unk_HudInteractRecord* pRec);   // 0x610e80
void sub_0611210(void* pHud, const Unk_HudInteractRecord* pRec);   // 0x611210
void sub_06115d0(void* pHud, const Unk_HudInteractRecord* pRec);   // 0x6115d0 permanent icon [I]
// processweapon.cpp (TU 662): type record of the processed weapons (sub_067b840).
extern Unk_TypeRecord g_160e650;

// net-game-manager.cpp (TU 424), appended by o55-gmel-1 for melee-probes.cpp.  [V abi]
Unk_NetPlayerTracker* sub_03f42e0(void* pMgr, Process* p);   // 0x3f42e0 tracker of a process (calls sub_049c990) [I]
bool sub_03eb190();                                          // 0x3eb190 no arguments, 8-bit result

// net-character.cpp (TU 408), appended by o55-gmel-1 for net-character-melee-control.cpp.  [V abi]
void sub_03aa4f0(Process* pChar);                    // 0x3aa4f0
void sub_03adbb0(Process* pChar, Process* pAction);  // 0x3adbb0 (tail-calls through a vtable)

// ---- render-51 (callees of TU 623, src/unsorted/tu_0623.cpp) ----
U32 sub_03ed940(void* pMgr);             // 0x3ed940 (TU 424) game type; compared with 2 at 0x645a34 [V]
U32 GetRespawnPool(void* pMgr, U32 index);   // 0x3f04d0 [N string-evidence] (rdi, esi) [V abi]
extern U8 g_1598b28[];
void* sub_03ee260(void* pMgr);           // 0x3ee260 (TU 424); result tested by 0x63f664 [V abi]                   // per-player bytes indexed by the player index [V 0x63f562]
// ---- end render-51 ----
// Menu host (menuhost.cpp TU 380 / TU 382), appended by o55-gmenu-1 for menutreasurescene.cpp.  [V]
// sub_03145e0: (u32 at +0x08 != 0) && (u32 at +0x0c == 1) of the host [V 0x3145e0]; role [I].
bool  sub_03145e0(const void* pHost);                // 0x3145e0
// sub_031bfe0: stores p at +0x16b8 of the host's +0x60 object (the treasure scene) [V 0x31bfe0].
void  sub_031bfe0(void* pHost, void* p);             // 0x31bfe0 (TU 382)

// net-event-weapon.cpp (TU 453) 0x4315b0, not reconstructed: called by simple-explosive.cpp in
// network games with (object, source process) before it explodes [V 0x4c780].  Role [I].
// Appended by o55-gmisc-2.
void  sub_04315b0(Process* pObj, Process* pSrc);     // 0x4315b0

// hud.cpp (TU 606) 0x612850, not reconstructed: called by trophymanager.cpp with the HUD of a
// screen (g_15ff120 + screen * 0x5f0) and a 16-byte trophy record (index, texture reference
// from sub_0af54e0 stored unaligned at +4) [V 0x31253..0x31269, 0x312e3..0x312ff].  Roles [I].
// Appended by o55-gmisc-2.
struct __attribute__((packed)) Unk_HudTrophyMsg
{
    I32 m_index;      // +0x00 [V] trophy table index
    U64 m_texId;      // +0x04 [V] Unk_HudTexRef::m_table (packed id)
    U32 m_texIndex;   // +0x0c [V] Unk_HudTexRef::m_index
};
void sub_0612850(void* pHud, const Unk_HudTrophyMsg* pMsg);   // 0x612850

// Appended by o55-gunk-3 for tu_0591.cpp.  [V abi]  Roles UNRESOLVED.
// TU 592 (no path, not reconstructed): a test on a player process like sub_05ed970 (NULL: false;
// looks at its melee action, slot +0x7f8) [V 0x5ed9f0].
bool sub_05ed9f0(Process* p);                                      // 0x5ed9f0
// TU 447 (no path, not reconstructed): called on a tracker whose +0x6c0 is non-zero with a
// pointer to a 32-bit value (reads *p) [V 0x41c3a3].
void sub_041c2f0(Unk_NetPlayerTracker* t, const int32_t* p);        // 0x41c2f0

// Appended by o55-gunk-4 for tu_0592.cpp: net-game-manager.cpp (TU 424), called on g_15d5d40
// (same declaration as the file-local one in net-character-reaction.cpp).  [V abi]
bool sub_03eb200(void* pMgr);                                       // 0x3eb200

// ---------------------------------------------------------------------------
// Appended by o55-gply-20: net-info.cpp (TU 445), the net game state object g_15dee08 (vtable
// 0x14b2c30, 22 slots, no destructor slot; base class constructor sub_0996fe0 in TU 1027, base
// vtable 0x14ea020).  The other net-info functions above (sub_0418430, sub_0418450,
// sub_0418720, sub_0418580) and sub_0418770 (unk/game-ai.h) take the same void* object.
// Layout [V] from the TU 445 functions; size >= 0x4e2 (not proven).
struct Unk_NetInfo
{
    void* m_vtable;             // +0x000 [V] vt_14b2c30 + 0x10
    U8    pad_008[0xfc - 0x8];  // base class (TU 1027) up to at least +0x107
    U32   m_fc;                 // +0x0fc [V ctor] 0
    U32   m_100;                // +0x100 [V ctor] 0
    U8    pad_104[4];
    U32   m_108;                // +0x108 [V] version bits 0..11 (GetVersion)
    U32   m_10c;                // +0x10c [V] or-ed with m_110 into version bits 12..19
    U32   m_110;                // +0x110 [V] (sub_04186a0)
    bool  m_114;                // +0x114 [V]
    U8    pad_115[3];
    U32   m_118;                // +0x118 [V]
    U32   m_11c;                // +0x11c [V]
    U32   m_120;                // +0x120 [V]
    bool  m_124;                // +0x124 [V]
    U8    pad_125[3];
    I32   m_128;                // +0x128 [V] clock frame (g_15c2aa0 +0x10) when m_12c was set
    I32   m_12c;                // +0x12c [V] frame stamp (1/300 s); 0xc0000000 initially
    I32   m_130;                // +0x130 [V] frame stamp against g_156a480 +0x130; 0xc0000000 = unset
    U8    m_134;                // +0x134 [V ctor] cleared with +0x128..+0x133
    U8    pad_135[3];
    U32   m_138;                // +0x138 [V] tested != 0 (sub_0418450)
    U32   m_13c;                // +0x13c [V ctor] 0
    U8    pad_140[0x158 - 0x140];
    U32   m_158;                // +0x158 [V ctor] 0xc
    U8    pad_15c[0x198 - 0x15c];
    char  m_198[0x80];          // +0x198 [V] string, strncpy 0x80 (sub_04188e0)
    char  m_218[0x4a0 - 0x218]; // +0x218 [V] string (strcpy, sub_04189a0); length INFERRED
    U32   m_4a0;                // +0x4a0 [V]
    U8    pad_4a4[4];
    I32   m_4a8;                // +0x4a8 [V] == 2 tested (sub_0418970)
    U8    pad_4ac;
    U8    m_4ad;                // +0x4ad [V ctor] 0
    U8    pad_4ae[0x4b8 - 0x4ae];
    U32   m_4b8;                // +0x4b8 [V ctor] 0
    U32   m_4bc;                // +0x4bc [V ctor] 0
    U32   m_4c0;                // +0x4c0 [V ctor] 0
    U8    pad_4c4[4];
    U32   m_4c8;                // +0x4c8 [V ctor] 0
    I32   m_4cc;                // +0x4cc [V 0x38c0d6]
    bool  m_4d0;                // +0x4d0 [V ctor] false
    bool  m_4d1;                // +0x4d1 [V] forces m_110 = 0 (sub_04186a0)
    bool  m_4d2;                // +0x4d2 [V] true unless the product code is listed (sub_0418850)
    U8    pad_4d3;
    I32   m_4d4;                // +0x4d4 [V ctor] -1
    U8    pad_4d8[4];
    U8    m_4dc[2];             // +0x4dc [V] two bytes (sub_04189d0)
    U8    pad_4de[2];
    bool  m_4e0;                // +0x4e0 [V] m_198 is not empty
    bool  m_4e1;                // +0x4e1 [V ctor] false
};

struct Unk_AiFrame;   // unk/game-ai.h
extern void* vt_14b2c30[];                    // vtable of g_15dee08 (net-info.cpp) [V 0x4182fe]
void  sub_0996fe0(void* p);                   // 0x996fe0 base class constructor (TU 1027) [V]
const U32* sub_03fafe0(void* pMgr);           // 0x3fafe0 (net-game-manager.cpp) record; NULL: none [V 0x418400]
void  sub_03d9df0(U32 a, U32 b, Unk_AiFrame frame);   // 0x3d9df0 (net-event.cpp) [V abi]
extern U8 g_1569190[];                        // returned by vf_30 of g_15dee08 [V 0x4187c4]
extern U8 g_156921c[];                        // returned by vf_30 of g_15dee08 (GOT slot 0x1512df8) [V]

void        sub_04182f0(void* pInfo);                              // 0x4182f0 constructor
U32         sub_0418400(void* pInfo);                              // 0x418400 vf_08
void        sub_0418440(void* pInfo, bool b);                      // 0x418440
void        sub_0418460(void* pInfo, U32 v);                       // 0x418460
Unk_AiFrame sub_0418470(void* pInfo);                              // 0x418470 m_12c (sret)
Unk_AiFrame sub_0418480(void* pInfo);                              // 0x418480 m_128 (sret)
float       sub_0418490(void* pInfo);                              // 0x418490 seconds until m_12c
void        sub_04184c0(void* pInfo, const I32* p);                // 0x4184c0 same body as sub_0418580
Unk_AiFrame sub_04184e0(void* pInfo);                              // 0x4184e0 same body as sub_0418470
Unk_AiFrame sub_04184f0(void* pInfo);                              // 0x4184f0 same body as sub_0418480
float       sub_0418500(void* pInfo);                              // 0x418500
void        sub_0418530(void* pInfo);                              // 0x418530
Unk_AiFrame sub_0418540(void* pInfo);                              // 0x418540 (sret)
U32         GetVersion(void* pInfo, U32 mode, U32 playlist);       // 0x4185a0 vf_00 [N string-evidence]
U32         sub_0418670(void* pInfo);                              // 0x418670
void        sub_0418680(void* pInfo, U32 v);                       // 0x418680
void        sub_0418690(void* pInfo, U32 v);                       // 0x418690
void        sub_04186a0(void* pInfo, U32 v);                       // 0x4186a0
void        sub_04186d0(void* pInfo);                              // 0x4186d0
U32         sub_04186e0(void* pInfo);                              // 0x4186e0
void        sub_04186f0(void* pInfo, U32 v);                       // 0x4186f0
U32         sub_0418700(void* pInfo);                              // 0x418700
void        sub_0418710(void* pInfo, U32 v);                       // 0x418710
void        sub_0418730(void* pInfo, bool b);                      // 0x418730
void        sub_0418780(void* pInfo, U32 a, U32 b, Unk_AiFrame frame);   // 0x418780 vf_18
void*       sub_04187b0(void* pInfo);                              // 0x4187b0 vf_30
U32         sub_04187e0(void* pInfo);                              // 0x4187e0
const U8*   sub_0418800(void* pInfo);                              // 0x418800
void        sub_0418850(void* pInfo);                              // 0x418850
void        sub_04188e0(void* pInfo, const char* s);               // 0x4188e0 vf_48
const char* sub_0418910(void* pInfo);                              // 0x418910 vf_50
const char* sub_0418940(void* pInfo);                              // 0x418940 vf_a0
U32         sub_0418950(void* pInfo);                              // 0x418950
void        sub_0418960(void* pInfo, U32 v);                       // 0x418960
bool        sub_0418970(void* pInfo);                              // 0x418970 vf_38
bool        sub_0418980(void* pInfo);                              // 0x418980 vf_40
char*       sub_0418990(void* pInfo);                              // 0x418990 vf_68
void        sub_04189a0(void* pInfo, const char* s);               // 0x4189a0 vf_70
U32         sub_04189b0(void* pInfo);                              // 0x4189b0 vf_78
void        sub_04189c0(void* pInfo, U32 v);                       // 0x4189c0 vf_80
void        sub_04189d0(void* pInfo, const U8* p);                 // 0x4189d0 vf_88
U8*         sub_04189f0(void* pInfo);                              // 0x4189f0 vf_90
U32         sub_0418a00(void* pInfo);                              // 0x418a00 vf_98
U32         sub_0418a10(void* pInfo);                              // 0x418a10 vf_a8

// Appended by o55-gply-25 (player/player-heal.cpp, TU 459).  [V abi]
bool sub_0388d70(Unk_NetPlayerTracker* t);   // 0x388d70 (net-player-tracker.cpp) predicate [I]
// net-event/net-event-player.cpp (TU 455, not reconstructed): called with the player, another
// player, an amount (-1, or a buff value) and a frame stamp.  Role UNRESOLVED.
void sub_0436b10(Process* pPlayer, Process* pOther, I32 amount, const Unk_ProcessFrames* pTime);   // 0x436b10
// net-stats.cpp (TU 416, not reconstructed): IncrementDcNetStat [N string-evidence], called on
// g_15c3b60 + 0x68 with a tracker, NULL, a stat id, an amount, a frame stamp and 0 (7th argument
// on the stack).  Roles of the 3rd and 7th arguments UNRESOLVED.  [V abi, call 0x44787b]
void IncrementDcNetStat(void* pStats, Unk_NetPlayerTracker* t, void* p, StringId32 statId, I32 amount,
                        const Unk_ProcessFrames* pTime, I32 g);   // 0x3cdb60

// net-event-pickup.cpp (TU 448): called with a process's user id (Process::field_a8) by
// net-interactable-manager.cpp (local copy there) and dropped-weapon-limiter.cpp.  [V abi]
void sub_041ef90(uint32_t userId);   // 0x41ef90

// ---- render-68 (callees of TU 623, src/unsorted/tu_0623.cpp) ----
// GetTeamInfo (net-game-manager.cpp 0x3fc6c0, [N string-evidence]): 0x18-byte record returned
// through sret: the table entry of team (a, or a == 0 when the options byte +0x34c is set), with
// +0x04 / +0x08..+0x17 replaced by the entry's or entry +0x34 colours (byte-swapped when c);
// rsi (the manager) is not read [V 0x3fc6c0].  Roles INFERRED.
struct Unk_NetTeamInfo
{
    U32 m_00;
    U32 m_04;        // packed colour
    U32 m_08[4];     // packed colours; tu_0623.cpp reads m_08[1]
};
Unk_NetTeamInfo GetTeamInfo(void* pMgr, I32 a, I32 b, bool c);   // 0x3fc6c0
// 0x3edb40: *pOut = g_156a480 +0x250 - mgr +0x5754; returns pOut (INFERRED: sret of a 4-byte
// non-trivial type) [V].
I32* sub_03edb40(I32* pOut, void* pMgr);
I32  sub_03eddd0(void* pMgr);                // 0x3eddd0 mgr +0x59fc, or +0x59e4 when negative [V]
bool sub_03f05a0(void* pMgr);                // 0x3f05a0 [V abi]
void* sub_03fed30(void* pMgr, I32* p);       // 0x3fed30 [V abi]; returns a record pointer (64-bit test at 0x6455bb; render-77)
I32  sub_03feeb0(void* pMgr);                // 0x3feeb0 [V abi]; result unused by TU 623
// net-player-tracker.cpp (TU 397) queries [V abi].
bool  sub_0389020(Unk_NetPlayerTracker* t);                  // 0x389020
float sub_0381bf0(Unk_NetPlayerTracker* t, void* p, I32 c);  // 0x381bf0
float sub_0382020(Unk_NetPlayerTracker* t, void* p, I32 c);  // 0x382020
bool  sub_0388a00(Unk_NetPlayerTracker* t);                  // 0x388a00
bool  sub_0388ac0(Unk_NetPlayerTracker* t);                  // 0x388ac0
// net-booster-manager.cpp (TU 430) on g_15dd368 [V abi].
U32   sub_0404e50(void* pMgr, U32 a);        // 0x404e50 3 in network games else 0; arguments not read
bool  sub_0403e50(void* pMgr, U32 a, U32 b);  // 0x403e50
void* sub_0403a80(void* pMgr, U32 a, U32 b, I32 c);   // 0x403a80 booster record or NULL
I32   sub_0404040(void* pMgr, U32 a, U32 b);  // 0x404040
I32   GetInGameStoreBoosterLevelForSale(void* pMgr, U32 a, U32 b, I32 c);   // 0x403ac0 [N string-evidence]
// process-weapon-base.cpp (TU 684): qword +0 of the sub_0bc4820 entry for id, or NULL [V 0x6bf260].
void* sub_06bf260(U32 id);
// net-player-tracker.cpp 0x3888d0: GetTeamInfo(g_15d5d40, t +0x214, a, true); b is not read
// (the TU 623 caller clears ecx) [V].
Unk_NetTeamInfo sub_03888d0(Unk_NetPlayerTracker* t, I32 a, I32 b);
// tu_0613.cpp 0x61c240 (render-74's claim; declared here for TU 623's Draw slot): called on
// Unk_14c8490 +0x7d0 [V 0x63f6a1, abi rdi].
void sub_061c240(void* p);
void* sub_0388f40(Unk_NetPlayerTracker* t);   // 0x388f40 record (text at +0xe0 drawn by TU 623) [V abi]
U32   sub_0388f80(Unk_NetPlayerTracker* t);   // 0x388f80 emblem id, 0 for none [V abi]
extern U8 g_15df2f8;                          // .bss byte selecting TU 623's caption 0xfabf214c (owner unknown) [V 0x643a7e]
// ---- end render-68 ----

// ---- render-72: net-player-tracker.cpp (TU 397) 0x388fc0, not reconstructed: when byte +0x24c is
// set, sub_03ec900(g_15d5d40, dword +0x248), else NULL [V].  Called by TU 617.
Unk_NetPlayerTracker* sub_0388fc0(Unk_NetPlayerTracker* t);
// 0x31c030 (TU 382), not reconstructed: called by TU 617 on
// g_158d680 +0x10; stores f at +0x1684 of the object at p +0x60 [V].
void sub_031c030(void* p, float f);
// ---- end render-72 ----

// ---- render-66: callees of hud-inventory.cpp 0x62c2d0 (not reconstructed) ----
// process-weapon-base.cpp (TU 684): LookupPointer(0xdd82985a in network games, else 0x1ff2f208),
// then sub_0bbdbf0(map, id); NULL when the lookup fails [V 0x6c2540].  The hud reads 11 records of
// 0x10 bytes from the result (count +0, pointer +8) [V 0x62d3a0].
const void* sub_06c2540(U32 id);
// player-inventory.cpp (TU 464): record for id or NULL; writes its index to *pIndex when found
// [V 0x45b559..0x45b561].
const void* sub_045b4a0(U32 id, U32* pIndex);
// net-booster-manager.cpp (TU 430), called by hud-inventory.cpp 0x62eb40 [V abi]: a bool test on the
// manager (gate of the booster page) and the description text of a booster at a level (rdi is not
// read; the result is passed as a format string).
bool        sub_0403a70(void* pMgr);                                // 0x403a70
const char* sub_04052b0(void* pMgr, void* pBooster, U32 level);     // 0x4052b0
// ---- end render-66 ----

// ---- render-74: TU 382 (no path) 0x31bfc0, not reconstructed: tail-calls sub_0300e70 with
// *(p +0x60) [V].  Called by hud.cpp 0x60fd30 with g_158d680 +0x10.  Role UNRESOLVED.
void sub_031bfc0(void* p);
// ---- end render-74 ----

// ---- render-77: callees of TU 623 (src/unsorted/tu_0623.cpp) [V abi] ----
bool  sub_03fc910(void* pMgr, I32 team);   // 0x3fc910 net-game-manager.cpp (GetCurrentNetSubtask assert inlined)
I32   sub_03ff0e0(void* pMgr);             // 0x3ff0e0 (TU 424); 1..4 select a threshold of the sub_03fed30 record
I32   sub_03ee1f0(void* pMgr);             // 0x3ee1f0 mgr +0x59e8, at most 7
// 0x3d05d0 (net-stats.cpp TU 416): over the *pList entries (stride 0xd4, in use when byte +0x5f2
// is set) finds the first whose word +0x5e8 under bextr 0x10c equals id and returns
// pList + 0xc88 + i * 0x24c, else &g_15c3914; TU 623 passes g_15c3b60 + 0x68 [V].
void* sub_03d05d0(void* pList, U32 id);
// ---- end render-77 ----

// ---- render-76: callees of hud-inventory.cpp 0x6298f0 (player-inventory.cpp, TU 464; not reconstructed) ----
// Each tail-calls LookupPointer with an id chosen by the byte g_15dee08 +0x32: 0x8085ccc0 when set, else
// 0xa4e73537 (sub_0459fc0); 0xf7331ce5, else 0xd173c974 (sub_0459fe0) [V 0x459fc0, 0x459fe0].
const void* sub_0459fc0();   // 0x459fc0
const void* sub_0459fe0();   // 0x459fe0
// ---- end render-76 ----

// ---- render-78: callees of TU 623 0x640d10 (src/unsorted/tu_0623.cpp) [V abi] ----
I32   sub_03ee150(void* pMgr, I32 team);           // 0x3ee150 net-game-manager.cpp; TU 623 compares the result with 1
bool  sub_0388d70(Unk_NetPlayerTracker* t);        // 0x388d70 net-player-tracker.cpp (8-bit result)
// ---- end render-78 ----

// ---- render-80: callees of hud-inventory.cpp 0x6327d0 [V abi] ----
I32  GetDcNetStat(void* pList, U32 id);   // 0x3d0040 net-stats.cpp (TU 416) [N string-evidence]; 0x6327d0 passes g_15c3b60 + 0x68
bool sub_03f0420(void* pMgr);             // 0x3f0420 net-game-manager.cpp; rdi (&g_15d5d40) not read; al tested
I32  sub_03956d0(void* pMgr);             // 0x3956d0 net-clan-manager.cpp; rdi (&g_159b218) not read
I32  sub_0395830(void* pMgr);             // 0x395830 net-clan-manager.cpp; rdi (&g_159b218) not read
// ---- end render-80 ----

// ---- render-79: callees of TU 616 0x61e200 [V abi; roles I] ----
Unk_Vec4 sub_0388900(Unk_NetPlayerTracker* t);           // 0x388900 sub_03880f0 + constant (sret)
bool     sub_0388930(Unk_NetPlayerTracker* t, I32 i);    // 0x388930 byte t +0x304 + i
bool     sub_0388b70(Unk_NetPlayerTracker* t);           // 0x388b70 g_1524840 slot query on t +0x4d0
bool     sub_0388d70(Unk_NetPlayerTracker* t);           // 0x388d70
Process* sub_03adf10(Process* p);                        // 0x3adf10 (net-character.cpp) p when its type bit is set, else NULL
bool     sub_03f82c0(void* pMgr, Unk_NetPlayerTracker* a, Unk_NetPlayerTracker* b);   // 0x3f82c0 a == b or same +0x214; pMgr not read
const void* sub_03fce00(void* pMgr, I32 i);              // 0x3fce00 entry i (0x28 bytes) of LookupPointer(0x5a4731d2); pMgr not read
// ---- end render-79 ----

// ---- play-4: senders called by the projectile processes (net-event-weapon.cpp / net-event.cpp) ----
void SendNetEventEmitGrenade(Process* pGrenade);             // 0x42bc40 [string-evidence] kills the tree on failure
void sub_03d8f10(void* pObject);                             // 0x3d8f10 position update of an object [I] (same prototype as tu_0395.cpp's)
// ---- end play-4 ----


// ---- play-1: net-interactable area (TU 448) 0x41d5e0, not reconstructed, called by weapon/process-weapon-base.cpp:
// net request of the process pWho for the object with user id `objUserId` [V abi: rdi, esi; I role]. ----
void sub_041d5e0(Process* pWho, U32 objUserId);   // 0x41d5e0
// ---- end play-1 ----

// ---- play-7: callees of player-base.cpp (TU 465) in the net directory [V abi] ----
// net-player-tracker.cpp (TU 397).
void EquipAllNetArmor(Unk_NetPlayerTracker* t, Process* pPlayer, bool a3);   // 0x389ee0 [N assert function name]; the third argument is not read
// custom-player-manager.cpp (TU 423).  Customisation slots are 0..0xc; the part choice of a slot is
// stored per category: sub_03e72e0 maps slot 0..3 to 4, 1, 2, 3 and every other slot to 1.
struct Unk_CustomPartMesh      // 0x10 bytes [V 0x468590]
{
    U64 field_00;       // +0x00
    U32 m_meshId;       // +0x08
    U32 field_0c;       // +0x0c
};
template <class T> struct Unk_DcList   // {count, pointer} list of the DC data [V]
{
    I32      m_count;   // +0x00
    U32      pad_04;
    const T* m_items;   // +0x08
};
struct Unk_NetArmorDef         // part +0x48 (armor parts only)
{
    U8         pad_00[0x10];
    const U32* m_meshIds;      // +0x10 [V 0x46d0d0]
    U32        m_numMeshes;    // +0x18 [V] signed and unsigned compares both occur
    U8         pad_1c[8];
    I32        m_maxHits;      // +0x24 [V 0x46d377]
    float      m_meshScale;    // +0x28 [V] 0..1
    U8         pad_2c[0x10];
    U32        m_effect3c;     // +0x3c [V] effect while hits remain [I]
    U32        m_effect40;     // +0x40 [V]
    U32        m_effect44;     // +0x44 [V] used instead of +0x40 when sub_00a2a40 holds
    const Unk_DcList<U32>* m_pDebrisLooks;    // +0x48 [V 0x46d650]
    const Unk_DcList<U32>* m_pDebrisAttach;   // +0x50 [V] attach point ids
};
struct Unk_CustomPart
{
    U8                                     pad_00[8];
    const Unk_DcList<Unk_CustomPartMesh>*  m_pMeshes;   // +0x08 [V]
    const Unk_DcList<U32>*                 m_pList10;   // +0x10 [V] copied to look +0x28 (cubemap/ao id [I])
    const Unk_DcList<U32>*                 m_pList18;   // +0x18 [V]
    const Unk_DcList<U8>*                  m_pList20;   // +0x20 [V] per mesh: hidden in the main view [I]
    U32                                    m_propSetId; // +0x28 [V]
    U8                                     pad_2c[0x10];
    U32                                    m_tintId;    // +0x3c [V] DC tint table (Unk_LookTint), 0 = none
    U8                                     pad_40[8];
    const Unk_NetArmorDef*                 m_pArmor;    // +0x48 [V]
};
I32 sub_03e72e0(I32 slot);                                                       // 0x3e72e0
I32 sub_03e7cb0(void* pMgr, I32 team);                                           // 0x3e7cb0 [N 'FirstEntryIndex'] character entry of a team
const Unk_CustomPart* GetPart(void* pMgr, I32 type, I32 b, I32 slot, I32 partIndex, bool flag);   // 0x3e88f0 [N assert function name]
// TU 35 (no path).
bool sub_003ba90(const Unk_NetArmorDef* pDef, U32 meshId);                       // 0x3ba90 meshId is one of m_meshIds
I32  sub_003bc50(const Unk_NetArmorDef* pDef);                                   // 0x3bc50 (I32)ceil(m_maxHits * clamp(m_meshScale))
// TU 395 (no path): tu_0395.cpp declares it locally with one argument; the code reads three [V abi].
extern U8 g_1598730[];
void sub_0380350(void* p, Process* pPlayer, I32 a3);                             // 0x380350
// ---- end play-7 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
class CarryObject;
// TU 36 (event-attack.h, not reconstructed): attack info object, 0x9c0 bytes (Unk_NetAttack above
// is the same record).  g_1476240: vtable of the derived class the callers install after 0x3c350.
extern void* const g_1476240[];
void sub_003c350(Unk_NetAttack* pAttack, I32 kind);   // 0x3c350 base constructor; kind -> +0xa4
void sub_003c7e0(Unk_NetAttack* pAttack);             // 0x3c7e0 destructor (empty)
void sub_003c800(Unk_NetAttack* pAttack, Unk_ProcessHandleRec* targetRec, U32 targetPid);   // 0x3c800 send to the target
// net-event-carry-object.cpp (TU 449) and net-event.cpp (TU 418), not reconstructed.
void sub_0421260(Process* pPlayer, CarryObject* pObj, U32 a);   // 0x421260 drop event
void sub_0421570(CarryObject* pObj);                            // 0x421570 drop / destroy event
// net-interactable-manager.cpp (TU 436); same prototype as carry-object-stand.cpp's local one.
bool sub_0411a30(NetInteractableManager* pMgr, StringId32 objUserId, U32 trackerId, U32 a);   // 0x411a30
// ---- end play-5 ----

// ---- play-3: net-character.cpp (TU 408) 0x3aded0: checked downcast (type record g_15c2338), NULL-safe [V] ----
Process* sub_03aded0(Process* p);
// ---- end play-3 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callees of player-inventory.cpp.  Prototypes from abi and the call sites [V]; roles [I].
struct Unk_NetBoosterEffect      // 0xc bytes [V 0x45a940]
{
    U32   m_type;    // +0x00
    float m_value;   // +0x04
    U32   m_id;      // +0x08
};
struct Unk_NetBoosterLevel
{
    U8                          pad_00[8];
    U32                         m_numEffects;   // +0x08 [V]
    U32                         pad_0c;
    const Unk_NetBoosterEffect* m_pEffects;     // +0x10 [V]
};
U8*  sub_0381140(U32 index);                                                  // 0x381140 save record of a local player
const Unk_NetBoosterLevel* sub_03824a0(Unk_NetPlayerTracker* t, U32 slot);    // 0x3824a0 booster in a loadout slot
I32  sub_0389f90(Unk_NetPlayerTracker* t, U32 weaponId);                      // 0x389f90 upgrade level (callers keep al)
const Unk_ProcessHandle* sub_03fea40(void* pMgr, U32 playerIndex);            // 0x3fea40 record with a handle at +8
const Unk_NetBoosterLevel* sub_0403800(void* pMgr, const void* pBooster, I32 level);   // 0x403800
bool sub_0404220(void* pMgr, U32 a, U32 b);                                   // 0x404220 buy a booster
I32  GetInGameStoreCurrencyAvailable(void* pMgr, U32 a);                      // 0x404b60 [N string-evidence]
bool SpendInGameStoreCurrency(void* pMgr, U32 a, I32 cost);                   // 0x404d10 [N string-evidence]
void IncrementAmmoPurchaseCountForWeaponSlot(void* pMgr, U32 a, U32 slot);    // 0x405690 [N string-evidence]
void sub_04316c0(Unk_NetPlayerTracker* t, U32 weaponId, U32 level);           // 0x4316c0 send a weapon upgrade
void sub_0438130(Unk_NetPlayerTracker* t, const void* a, U32 eventId, I32 count);   // 0x438130 score event
I32  sub_0387820(U32 playerIndex, U32 weaponId);                              // 0x387820
void sub_038a0e0(Unk_NetPlayerTracker* t);                                    // 0x38a0e0
// ---- end play-8 ----

// ---- play-4: callees of weapon/projectile-throwable.cpp [V abi; roles I] ----
// net-event-weapon.cpp (TU 453).
void SendNetEventKillProjectileThrowable(Process* pProjectile);                                   // 0x42b560 [N]
void sub_0430e50(const BoundFrame* pFrame, U32 effectA, U32 effectB, Process* pOwner);            // 0x430e50 send the flash effect 0x6ba550
// net-event-pickup.cpp (TU 448): register a dropped weapon with the net game.
void sub_041ea00(NdGameObject* pObj);                                                             // 0x41ea00
// ---- end play-4 ----

// ---- play-2: callees of weapon/processweapon.cpp [V abi; roles I] ----
extern void* const g_147a168[];   // TU 36: derived vtable installed after sub_003c350(p, 2), cf. g_1476240
void sub_03fe1b0(void* pMgr, Process* pWeapon);   // 0x3fe1b0 net-game-manager.cpp (TU 424), not reconstructed
void SendNetEventAttackExplosion(Unk_NetAttack* pAttack, Process* pSource, Process* pTarget);   // 0x430170 [N] net-event-weapon.cpp (TU 453), not reconstructed
// ---- end play-2 ----



// custom-player-manager.cpp, selected team changed by 0x31fee0 and 0x31ffd0. [I] return types.
void sub_03eada0(void* manager, int team);
void sub_03e8230(void* manager);

const char* sub_03fda80(int value); // [V] net-game-manager.cpp, text returned to 0x321ec5

void sub_03a60f0(void* playerData); // [V] net-player-data.cpp, called at 0x2f6f42

struct Unk_04057e0_Entry;
Unk_04057e0_Entry* sub_04057e0(); // TU 431, menu action label at 0x2fab1a

// [V] Network statistics and tracker queries called by TU 385 (0x32a9d0..0x32b91f).
int sub_03cc490(void* list, int index);
U32 sub_03ee440(void* manager);
int sub_03d06c0(void* record, U32 key);
bool sub_0388bc0(Unk_NetPlayerTracker* t);
bool sub_0388c10(Unk_NetPlayerTracker* t);

// [V] 0x417fc0 and 0x417fe0 index parallel records with strides 128 and 64.
extern U8 g_15debb0[];
bool sub_0416b40(void* board);
bool sub_0416b70(void* board, U32 key, int page);
int sub_0416cf0(void* board);
const char* sub_0417fc0(void* board, int index);
const U32* sub_0417fe0(void* board, int index);


// [V] Multiplayer preview dependencies at 0x370eb0, 0x371600, 0x371ac0 and 0x372fd0.
void sub_03adcd0(Process*);
void sub_03addf0(Process*, float);
const void* sub_0383e90(Unk_NetPlayerTracker*);
U32 sub_03e9f30(void*);
void* sub_03e8200(void* out, void*, U32, U32);
void sub_03e9550(void*);


// [V] Custom player manager calls at 0x372b70, 0x372db3, 0x3737b2.
bool sub_03e8d90(void*, const void*);
void sub_03e9e90(void*, Process*);
bool sub_03e8f30(void*);

// [V] Menu category access at 0x322962..0x322b8e. [I] opaque manager and item types.
extern U8 g_15dd3b0[], g_15c3398[];
bool sub_0406250(void* manager, int a, uint32_t id, int b);
void* sub_0405e90(void* manager, uint32_t id, int a);
void* sub_03bbe80(void* manager, int id);
bool sub_03c1860();
bool sub_03b42a0();
void sub_040ee00(const int32_t* result);

// [V] TU 388, list membership lookup at 0x366760 and count selector at 0x35d3a0.
struct Unk_04036a0
{
    int32_t count;
    uint32_t pad_04;
    const uint32_t* ids;
};
const Unk_04036a0* sub_04036a0(void* mgr, int kind);
int sub_039bfc0(void* mgr);


// TU 438, class local to tu_0438.cpp. Use its direct symbol (not virtual dispatch).
class Unk_NetHelper_14b2980;
extern Unk_NetHelper_14b2980 g_1520050;
bool sub_0411e40(Unk_NetHelper_14b2980*) __asm__("_ZN21Unk_NetHelper_14b29808IsActiveEv");
// Appended by night-b for tasks/tension.cpp: net-event.cpp (TU 418), send the tension level [V abi].
void sub_03db550(U32 level);   // 0x3db550
#endif // UNK_GAME_NET_H

// TU 405 reads clan data to populate the timed menu panels.
struct Unk_031cd10Params;
void sub_0397500(void* mgr, int index, const char** text);
int sub_039b1c0(void* mgr);
void sub_039c820(void* mgr, int index, Unk_031cd10Params* params);

void sub_03b4b70(); // TU 409
extern uint8_t g_1598730[]; // TU 395
extern uint32_t g_15d1a1c; // [V] 0x30d0aa
void* sub_039ba10(void* mgr); // [V 0x36c180] +0x20 percentage
void* sub_039bad0(void* mgr); // [V 0x36cf60] +0x48 day
U32 sub_0399bb0(void* mgr);
U32 sub_0399c20(void* mgr);
const float* sub_039a0b0(void* mgr);
const float* sub_039a070(void* mgr);
const float* sub_039a090(void* mgr);
U32 sub_0399c90(void* mgr);
const char* sub_039c6b0(void* mgr);
void* sub_039bec0(void* mgr, int* index);
U32 sub_039bf60(void* mgr, int index, int slot);
const float* sub_039b1e0(void* mgr);
int sub_039c030(void* mgr, void* entry, int mode);
void sub_039c990(void* mgr, char* dst, int size, const char* text);
int sub_04074b0(void* mgr, int value);
void* sub_04066c0(void* mgr, U32 value, U32 index);
void* sub_039cea0(U32 id, U32 variant);
const char* sub_03a7d50(void* mgr, int index);

// ---- BEGIN ov-net-1 (net-event-player.cpp, TU 455) ----
// Own guard: this block follows the #endif of UNK_GAME_NET_H.
#ifndef UNK_GAME_NET_OV_NET_1
#define UNK_GAME_NET_OV_NET_1
// Callees of net-event/net-event-player.cpp (TU 455) in other net files.  Signatures from the
// call sites [V abi]; roles UNRESOLVED unless stated.  Event classes: unk/net-event.h.
class BoundFrame;
void sub_0382380(Unk_NetPlayerTracker* t, I32 slot, I32 id, I32 level);  // 0x382380 (net-player-tracker.cpp) booster slot
void NetRespawn(Unk_NetPlayerTracker* t, U32 spawnerId, bool hasFrame, const BoundFrame* pFrame);  // 0x3845e0 [DB name]
bool sub_0384f00(Unk_NetPlayerTracker* t, U32 a);                       // 0x384f00
bool sub_03851d0(Unk_NetPlayerTracker* t, I32 a);                       // 0x3851d0
void SetRespawnPool(void* pMgr, I32 team, I32 pool);                    // 0x3f0530 [DB name]
U32  GetRespawnPointId(void* pMgr, Unk_NetPlayerTracker* t, bool b);    // 0x3f5e40 [DB name]
void sub_03f6e70(void* pMgr, void* pEvent);     // 0x3f6e70 forward an event to the other members (SendNetEventMask)
void sub_03f72e0(void* pMgr, void* pEvent, U32 memberId);   // 0x3f72e0 send an event to a member
void sub_03f7660(void* pMgr, void* pEvent);     // 0x3f7660 send an event to the host
U32  sub_03f97d0(void* pMgr, void* p);          // 0x3f97d0
void sub_03fec50(U8* p);                        // 0x3fec50
I32   sub_04037d0(void* pBoosters, U32 a, I32 slot, I32 b);   // 0x4037d0 (g_15dd368)
void* sub_04037a0(void* pBoosters, I32 id);                    // 0x4037a0
I32   sub_0403180(void* pBoosters, U32 a, I32 slot, I32 b);   // 0x403180
// 40-byte record copied between the events of type 0x2c and the tracker (+0x520, +0x548),
// returned by sub_03ea450 and held at g_15d38c0 +0x23c0 / +0x23e8 [V 0x435808].  Contents UNRESOLVED.
struct Unk_NetPlRecord28
{
    U32 m[10];
};
// {count, data} list returned by sub_038ae00 [V 0x435596].
struct Unk_NetPlIdList
{
    I32  m_count;    // +0x00
    U8   pad_04[4];
    I32* m_pData;    // +0x08
};
U32  GetLoadoutData(void* pData, I32 item, I32 loadout);              // 0x3a7100 (net-player-data.cpp) [N curated]
void SetLoadoutData(void* pData, I32 item, U32 value, I32 loadout);   // 0x3a7210 (net-player-data.cpp) [N curated]
void* sub_03a6fe0(void* pRecord);               // 0x3a6fe0 (net-player-data.cpp) 32-byte block of a player data record
extern U8  g_15c1f88[];   // per player data slot [V 0x435527]; the four arrays follow g_15c1f80
extern I32 g_15c1f8c[];   // [V 0x43551c]
extern U8  g_15c1f94[];   // [V 0x4355c4] copy of g_15c1f88
extern I32 g_15c1f98[];   // [V 0x4355bd] copy of g_15c1f8c
I32  sub_03e5bf0(I32* pOut);                    // 0x3e5bf0 fills up to 6 ids, returns the count [I]
void* sub_038ac80(I32 id);                      // 0x38ac80 (net-player-tracker.cpp)
Unk_NetPlIdList* sub_038ae00();                 // 0x38ae00 (net-player-tracker.cpp)
uint32_t sub_032c590(uint32_t low, uint32_t high);   // 0x32c590 (src/unsorted/tu_0386.cpp)
Unk_NetPlRecord28 sub_03ea450(void* p, I32 a, I32 b);   // 0x3ea450 (custom-player-manager.cpp) sret
void sub_0388330(Unk_NetPlayerTracker* t, U32 v);        // 0x388330 (net-player-tracker.cpp)
void sub_03882b0(Unk_NetPlayerTracker* t, const U8* p);  // 0x3882b0 (net-player-tracker.cpp) 32-byte block
void sub_0384770(Unk_NetPlayerTracker* t, U32 a, U32 b, U32 c, U32 d, Unk_ProcessFrames time);   // 0x384770 (net-player-tracker.cpp)
void sub_03cbad0(void* pStats, Unk_BitStream* bs);               // 0x3cbad0 (net-stats.cpp) write
void sub_03cbb90(void* pStats, Unk_BitStream* bs);               // 0x3cbb90 (net-stats.cpp) read
void sub_03cbc50(void* pStats, I32 index, Unk_BitStream* bs);    // 0x3cbc50 (net-stats.cpp) write entry
void sub_03cbcd0(void* pStats, I32 index, Unk_BitStream* bs);    // 0x3cbcd0 (net-stats.cpp) read entry
void sub_03f8bd0(void* pMgr, I32* pA, I32* pB);                  // 0x3f8bd0 (net-game-manager.cpp) [I outputs]
void sub_03f8cd0(void* pMgr, I32 a, I32 b);                      // 0x3f8cd0 (net-game-manager.cpp)
bool sub_0388c60(Unk_NetPlayerTracker* t);                       // 0x388c60 (net-player-tracker.cpp)
void sub_0404fe0(void* pBoosters, U32 memberId, I32 a, I32 b, U32 c);   // 0x404fe0 (net-booster-manager.cpp)
#endif // UNK_GAME_NET_OV_NET_1
// ---- END ov-net-1 ----

// ---- BEGIN ov-net-1 (net-event-player.cpp, TU 455) ----
// Own guard: this block follows the #endif of UNK_GAME_NET_H.
#ifndef UNK_GAME_NET_OV_NET_1
#define UNK_GAME_NET_OV_NET_1
// Callees of net-event/net-event-player.cpp (TU 455) in other net files.  Signatures from the
// call sites [V abi]; roles UNRESOLVED unless stated.  Event classes: unk/net-event.h.
class BoundFrame;
void sub_0382380(Unk_NetPlayerTracker* t, I32 slot, I32 id, I32 level);  // 0x382380 (net-player-tracker.cpp) booster slot
void NetRespawn(Unk_NetPlayerTracker* t, U32 spawnerId, bool hasFrame, const BoundFrame* pFrame);  // 0x3845e0 [DB name]
bool sub_0384f00(Unk_NetPlayerTracker* t, U32 a);                       // 0x384f00
bool sub_03851d0(Unk_NetPlayerTracker* t, I32 a);                       // 0x3851d0
void SetRespawnPool(void* pMgr, I32 team, I32 pool);                    // 0x3f0530 [DB name]
U32  GetRespawnPointId(void* pMgr, Unk_NetPlayerTracker* t, bool b);    // 0x3f5e40 [DB name]
void sub_03f6e70(void* pMgr, void* pEvent);     // 0x3f6e70 forward an event to the other members (SendNetEventMask)
void sub_03f72e0(void* pMgr, void* pEvent, U32 memberId);   // 0x3f72e0 send an event to a member
void sub_03f7660(void* pMgr, void* pEvent);     // 0x3f7660 send an event to the host
U32  sub_03f97d0(void* pMgr, void* p);          // 0x3f97d0
void sub_03fec50(U8* p);                        // 0x3fec50
I32   sub_04037d0(void* pBoosters, U32 a, I32 slot, I32 b);   // 0x4037d0 (g_15dd368)
void* sub_04037a0(void* pBoosters, I32 id);                    // 0x4037a0
I32   sub_0403180(void* pBoosters, U32 a, I32 slot, I32 b);   // 0x403180
// 40-byte record copied between the events of type 0x2c and the tracker (+0x520, +0x548),
// returned by sub_03ea450 and held at g_15d38c0 +0x23c0 / +0x23e8 [V 0x435808].  Contents UNRESOLVED.
struct Unk_NetPlRecord28
{
    U32 m[10];
};
// {count, data} list returned by sub_038ae00 [V 0x435596].
struct Unk_NetPlIdList
{
    I32  m_count;    // +0x00
    U8   pad_04[4];
    I32* m_pData;    // +0x08
};
U32  GetLoadoutData(void* pData, I32 item, I32 loadout);              // 0x3a7100 (net-player-data.cpp) [N curated]
void SetLoadoutData(void* pData, I32 item, U32 value, I32 loadout);   // 0x3a7210 (net-player-data.cpp) [N curated]
void* sub_03a6fe0(void* pRecord);               // 0x3a6fe0 (net-player-data.cpp) 32-byte block of a player data record
extern U8  g_15c1f88[];   // per player data slot [V 0x435527]; the four arrays follow g_15c1f80
extern I32 g_15c1f8c[];   // [V 0x43551c]
extern U8  g_15c1f94[];   // [V 0x4355c4] copy of g_15c1f88
extern I32 g_15c1f98[];   // [V 0x4355bd] copy of g_15c1f8c
I32  sub_03e5bf0(I32* pOut);                    // 0x3e5bf0 fills up to 6 ids, returns the count [I]
void* sub_038ac80(I32 id);                      // 0x38ac80 (net-player-tracker.cpp)
Unk_NetPlIdList* sub_038ae00();                 // 0x38ae00 (net-player-tracker.cpp)
uint32_t sub_032c590(uint32_t low, uint32_t high);   // 0x32c590 (src/unsorted/tu_0386.cpp)
Unk_NetPlRecord28 sub_03ea450(void* p, I32 a, I32 b);   // 0x3ea450 (custom-player-manager.cpp) sret
void sub_0388330(Unk_NetPlayerTracker* t, U32 v);        // 0x388330 (net-player-tracker.cpp)
void sub_03882b0(Unk_NetPlayerTracker* t, const U8* p);  // 0x3882b0 (net-player-tracker.cpp) 32-byte block
void sub_0384770(Unk_NetPlayerTracker* t, U32 a, U32 b, U32 c, U32 d, Unk_ProcessFrames time);   // 0x384770 (net-player-tracker.cpp)
void sub_03cbad0(void* pStats, Unk_BitStream* bs);               // 0x3cbad0 (net-stats.cpp) write
void sub_03cbb90(void* pStats, Unk_BitStream* bs);               // 0x3cbb90 (net-stats.cpp) read
void sub_03cbc50(void* pStats, I32 index, Unk_BitStream* bs);    // 0x3cbc50 (net-stats.cpp) write entry
void sub_03cbcd0(void* pStats, I32 index, Unk_BitStream* bs);    // 0x3cbcd0 (net-stats.cpp) read entry
void sub_03f8bd0(void* pMgr, I32* pA, I32* pB);                  // 0x3f8bd0 (net-game-manager.cpp) [I outputs]
void sub_03f8cd0(void* pMgr, I32 a, I32 b);                      // 0x3f8cd0 (net-game-manager.cpp)
bool sub_0388c60(Unk_NetPlayerTracker* t);                       // 0x388c60 (net-player-tracker.cpp)
void sub_0404fe0(void* pBoosters, U32 memberId, I32 a, I32 b, U32 c);   // 0x404fe0 (net-booster-manager.cpp)
void sub_0388410(Unk_NetPlayerTracker* t);                       // 0x388410 (net-player-tracker.cpp)
void sub_0389980(Unk_NetPlayerTracker* t, U32 userId, const Unk_ProcessFrames* pTime);   // 0x389980 (net-player-tracker.cpp)
void sub_03d0620(void* pStats, Unk_NetPlayerTracker* t, I32 amount);   // 0x3d0620 (net-stats.cpp) player score
void sub_03d06a0(void* pStats, I32 team, I32 amount);            // 0x3d06a0 (net-stats.cpp) team score, tail UpdateTeamTallies
const void* sub_03e8220(void* pMgr);                             // 0x3e8220 (custom-player-manager.cpp), as in unk/player-main.h
#endif // UNK_GAME_NET_OV_NET_1
// ---- END ov-net-1 ----
// ---- opus-night: TU 414 ----
extern uint8_t g_15d1a00[];                    // net progression manager (net-menu.cpp: sub_03e3300 / sub_03e32c0) [V]
int  sub_03e3430(void* mgr, int index);        // 0x3e3430 (as declared in net-menu.cpp)
int  sub_03f8dc0(void* pMgr);                  // 0x3f8dc0 (net-game-manager.cpp) [V abi: rdi in, eax out]
void sub_03c8da0();                            // 0x3c8da0 (TU 414) post the presence status block [I]
int  sub_03e3300(void* mgr, int index);        // 0x3e3300 (as declared in net-menu.cpp)
void sub_03e7110(U32 msg, const void* pData, U32 size);   // 0x3e7110 (TU 422) send to every match-session member
void sub_03e71a0();                            // 0x3e71a0 (TU 422) publish the local member data (as in net-menu.h)
// ---- end opus-night ----
// ---- opus-night: TU 443 (tu_0443.cpp) ----
// t1ps4/src/game/net/lobby-flow.cpp entry points tail-called by the TU 443 dialog
// handlers [V abi: no arguments read; results unused].
void sub_03bc2a0();   // 0x3bc2a0
void sub_03bf460();   // 0x3bf460
void sub_03c02b0();   // 0x3c02b0
void sub_03c0c40();   // 0x3c0c40
void sub_03c1340();   // 0x3c1340
// custom-player-manager.cpp, called on g_15d38c0 [V abi].
void sub_03eab30(void* pMgr, U32 a);   // 0x3eab30
void sub_03eac00(void* pMgr);          // 0x3eac00
void sub_03eace0(void* pMgr, U32 a);   // 0x3eace0
// TU 443: dialog handlers (function pointers stored by lobby-flow.cpp) and a 16-entry member-id
// set (sub_0416250 is also declared in net-menu.h with the same prototype).
struct Unk_LobbyDialogResult;
void sub_0416140(const Unk_LobbyDialogResult* pResult);
void sub_0416150(const Unk_LobbyDialogResult* pResult);
void sub_0416160(const Unk_LobbyDialogResult* pResult);
void sub_0416170(Unk_LobbyDialogResult* pResult);
void sub_0416230(void* pSet);                                   // clear
void sub_0416250(void* state, uint32_t id, int value);          // add (value != 0) or remove id
bool sub_04162d0(const void* pSet, uint32_t id);                // contains
bool sub_0416300(const void* pSet, Unk_NetSession* pSession);   // every session member in the set
// ---- end opus-night TU 443 ----
// ---- opus-night: TU 437 (tu_0437.cpp) ----
// 'Net Character' vox controller (string at 0x411d60): only the vox.cpp base object, 0x328
// bytes (operator new size [V 0x411cd6]), vtable vt_014b27e0 (+0x10 is the first slot).  The
// base constructor / destructor are vox.cpp's sub_0026640 / sub_0026b40 (unk/player-speech.h).
extern void* vt_014b27e0[];
struct Unk_14b27e0
{
    void**  vtable;        // +0x000
    uint8_t data[0x320];   // +0x008 vox.cpp base state (not touched here)
};
Unk_14b27e0* sub_0411cd0();   // 0x411cd0 factory (caller sub_03a87e0)
// ---- end opus-night TU 437 ----
