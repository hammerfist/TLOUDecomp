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
    virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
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
extern U8 g_159b218[];
void* sub_0395590(void* p);                               // 0x395590 (TU 405)
void  sub_03c17d0(U64 sessionId);                         // 0x3c17d0 (TU 412)
extern void* g_15c1f80;
void* sub_03a6f50(void* p);                               // 0x3a6f50 (TU 407)
extern U8 g_15965c0[];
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

#endif // UNK_GAME_NET_H
