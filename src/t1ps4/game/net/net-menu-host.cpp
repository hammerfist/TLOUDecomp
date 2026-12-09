// t1ps4/src/game/net/net-menu-host.cpp (TU 421, 0x3e6680..0x3e7105, 12 functions).
// Reconstruction by opus55-speech-1.  Path, the member names m_numGameTypeInfos /
// m_numMapInfos / m_numVariations, the limits kMaxGameTypeInfos / kMaxMapsPerGameType /
// kMaxVariationsPerMap and the function names Refresh / Set come from the assert strings.
//
// The host menu's view of the multiplayer game table: the distinct game types, for each
// the maps it is played on, and for each map the indices of the table rows (variations).
// The game table and the current settings live in the net game manager (g_15d5d40,
// net-game-manager.cpp, not reconstructed).
//
// Class names are INFERRED (Unk_).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // U8/U32/I16/I32

#define NET_MENU_HOST_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu-host.cpp"

// net-game-manager.cpp: one row of the game table (0x78 bytes).
struct Unk_NetGameEntry
{
    U32 field_0;
    U32 m_mapId;       // +0x04 [V]
    U32 m_variation;   // +0x08 [V]
    U32 m_gameType;    // +0x0c [V]
    U8  pad_10[0x68];
};
struct Unk_NetGameArray
{
    I32               m_num;       // +0x00 [V] asserted <= 256
    Unk_NetGameEntry* m_entries;   // +0x08 [V]
};
// The rules of a game type (sub_03fc230): time limit range in minutes.
struct Unk_NetGameRules
{
    U8  pad_00[0x10];
    I32 m_min;    // +0x10 [V]
    I32 m_max;    // +0x14 [V]
    I32 m_step;   // +0x18 [V]
};
// The 0x14-byte settings block of the manager (+0x59e0) passed to sub_03ec570.
struct Unk_NetGameSettings
{
    U32 field_0;
    I32 m_timeSeconds;   // +0x04 [V] snapped to whole minutes
    U32 field_8;
    U32 field_c;
    U32 field_10;
};
struct Unk_NetGameManager
{
    U8                  pad_0000[0x5740];
    I16                 m_curEntry;   // +0x5740 [V] row of the game table in use
    U8                  pad_5742[0x59e0 - 0x5742];
    Unk_NetGameSettings m_settings;   // +0x59e0 [V] (+0x59ed is a byte inside it, kept across type changes)
};
extern uint8_t g_15d5d40[];
#define g_netGameMgr (*(Unk_NetGameManager*)g_15d5d40)

Unk_NetGameArray*       sub_03fb210();
const Unk_NetGameEntry* sub_03fb220(void* pMgr, I32 index);
const Unk_NetGameEntry* sub_03ee260(void* pMgr);              // current row
const U32*              sub_03ee650(void* pMgr, U32 mapId);  // map record, first word its id
const U32*              sub_03fafe0(void* pMgr);              // current map record
U32                     sub_03ed940(void* pMgr);              // current game type
Unk_NetGameRules*       sub_03fc230(void* pMgr, U32 gameType);
void                    sub_03ec570(void* pMgr, I16 entry, const Unk_NetGameSettings* pSettings, U32 flags);

// A requested selection (game type, map, variation).
struct Unk_NetMenuSelection
{
    U32 m_gameType;
    U32 m_mapId;
    U32 m_variation;
};

struct Unk_NetMenuMapInfo   // 0x18 bytes
{
    const U32* m_pMap;               // +0x00 [V]
    U8         m_numVariations;      // +0x08 [V]
    U8         m_variations[0xf];    // +0x09 [V] rows of the game table, at most 8 used

    void Set(U32 gameType, U32 mapId);
};

struct Unk_NetMenuGameTypeInfo   // 0x308 bytes
{
    U32                m_gameType;        // +0x00 [V]
    U8                 m_numMapInfos;     // +0x04 [V]
    Unk_NetMenuMapInfo m_mapInfos[0x20];  // +0x08 [V]

    Unk_NetMenuGameTypeInfo() : m_numMapInfos(0) {}
    void Set(U32 gameType);
};

struct Unk_NetMenuHost
{
    enum { kMaxGameTypeInfos = 10, kMaxMapsPerGameType = 0x20, kMaxVariationsPerMap = 8 };

    U32                     m_numGameTypeInfos;   // +0x00 [V] byte accesses; the initialiser clears a dword
    Unk_NetMenuGameTypeInfo m_gameTypeInfos[kMaxGameTypeInfos];   // +0x08 [V]

    Unk_NetMenuHost() : m_numGameTypeInfos(0) {}
    U8& Num() { return *(U8*)&m_numGameTypeInfos; }

    void Refresh();
    I32  GetGameTypeIndex();
    I32  GetMapIndex();
    I32  sub_03e6a00();
    void SelectGameType(I32 index);
    void SelectMap(I32 index);
    void SelectVariation(I32 index);
};

Unk_NetMenuHost g_15d1a50;

// @func 0x003e6680
// Refresh (string-evidence): rebuild the list of distinct game types.
void Unk_NetMenuHost::Refresh()
{
    Num() = 0;
    Unk_NetGameArray* pGameArray = sub_03fb210();
    RECON_ASSERT(pGameArray->m_num <= 256, "pGameArray->m_num <= 256", NET_MENU_HOST_FILE, "Refresh", 0x17);
    for (I64 i = 0; i < pGameArray->m_num; i++) {
        U32 gameType = pGameArray->m_entries[i].m_gameType;
        for (I64 j = 0; j < Num(); j++) {
            if (m_gameTypeInfos[j].m_gameType == gameType)
                goto next;   // already listed
        }
        m_gameTypeInfos[Num()++].Set(gameType);
        RECON_ASSERT(Num() <= kMaxGameTypeInfos, "m_numGameTypeInfos <= kMaxGameTypeInfos",
                     NET_MENU_HOST_FILE, "Refresh", 0x27);
    next:;
    }
}

// @func 0x003e67b0
// Set (string-evidence): collect the maps of one game type.
void Unk_NetMenuGameTypeInfo::Set(U32 gameType)
{
    m_gameType = gameType;
    m_numMapInfos = 0;
    Unk_NetGameArray* pGameArray = sub_03fb210();
    for (I64 i = 0; i < pGameArray->m_num; i++) {
        const Unk_NetGameEntry& entry = pGameArray->m_entries[i];
        if (entry.m_gameType != m_gameType)
            continue;
        U32 mapId = entry.m_mapId;
        for (I64 j = 0; j < m_numMapInfos; j++) {
            if (*m_mapInfos[j].m_pMap == mapId)
                goto next;   // already listed
        }
        m_mapInfos[m_numMapInfos].Set(entry.m_gameType, mapId);
        if (m_mapInfos[m_numMapInfos].m_pMap != NULL) {
            m_numMapInfos++;
            RECON_ASSERT(m_numMapInfos <= Unk_NetMenuHost::kMaxMapsPerGameType,
                         "m_numMapInfos <= kMaxMapsPerGameType", NET_MENU_HOST_FILE, "Set", 0xf6);
        }
    next:;
    }
}

// @func 0x003e68d0
// Index of the current game type in the list, 0 when absent.
I32 Unk_NetMenuHost::GetGameTypeIndex()
{
    const Unk_NetGameEntry* pCur = sub_03ee260(g_15d5d40);
    if (pCur == NULL)
        return 0;
    for (I64 i = 0; i < Num(); i++) {
        if (m_gameTypeInfos[i].m_gameType == pCur->m_gameType)
            return i;
    }
    return 0;
}

// @func 0x003e6920
// Index, within the current game type, of the map holding the current row; 0 when absent.
I32 Unk_NetMenuHost::GetMapIndex()
{
    I32 cur = g_netGameMgr.m_curEntry;
    Unk_NetMenuGameTypeInfo& info = m_gameTypeInfos[GetGameTypeIndex()];
    for (I64 i = 0; i < info.m_numMapInfos; i++) {
        Unk_NetMenuMapInfo& map = info.m_mapInfos[i];
        for (I64 k = 0; k < map.m_numVariations; k++) {
            if (map.m_variations[k] == cur)
                return i;
        }
    }
    return 0;
}

// @func 0x003e6a00
// Searches every game type and map for the current row and returns its position in the
// map's variation list (0 when absent).  No callers found.
I32 Unk_NetMenuHost::sub_03e6a00()
{
    for (I64 g = 0; g < Num(); g++) {
        Unk_NetMenuGameTypeInfo& info = m_gameTypeInfos[g];
        for (I64 i = 0; i < info.m_numMapInfos; i++) {
            Unk_NetMenuMapInfo& map = info.m_mapInfos[i];
            for (I64 k = 0; k < map.m_numVariations; k++) {
                if (map.m_variations[k] == g_netGameMgr.m_curEntry)
                    return k;
            }
        }
    }
    return 0;
}

// @func 0x003e6aa0
// Snap value down onto the grid min + n*step, then clamp to [min, max].
I32 SnapToStep(I32 value, I32 min, I32 max, I32 step)
{
    if (step == 0)
        step = 1;
    I32 v = value - (value - min) % step;
    if (v < min)
        v = min;
    return v < max ? v : max;
}

static inline void GetCurrentSelection(Unk_NetMenuSelection* pSel)
{
    const U32* pMap = sub_03fafe0(g_15d5d40);
    const Unk_NetGameEntry* pCur = sub_03ee260(g_15d5d40);
    pSel->m_gameType = sub_03ed940(g_15d5d40);
    pSel->m_mapId = pMap ? *pMap : 0;
    if (pCur)
        pSel->m_variation = pCur->m_variation;
}

static void ApplySelection(const Unk_NetMenuSelection* pSel);

// @func 0x003e6ad0
void Unk_NetMenuHost::SelectGameType(I32 index)
{
    Unk_NetMenuSelection sel;
    GetCurrentSelection(&sel);
    sel.m_gameType = m_gameTypeInfos[index].m_gameType;
    ApplySelection(&sel);
    Refresh();
}

// @func 0x003e6b60
// Pick the table row best matching the selection (exact, else same map, else same game
// type) and make it current.  Changing the game type keeps the manager's byte +0x59ed;
// keeping it re-applies the settings with the time limit snapped to the type's rules.
static void ApplySelection(const Unk_NetMenuSelection* pSel)
{
    U32 gameType = pSel->m_gameType;
    U32 curType = sub_03ed940(g_15d5d40);
    Unk_NetGameArray* pGameArray = sub_03fb210();
    I32 num = pGameArray->m_num;
    if (num <= 0)
        return;
    I32 firstType = -1, firstMap = -1, index = -1;
    for (I64 i = 0; i < num; i++) {
        const Unk_NetGameEntry& entry = pGameArray->m_entries[i];
        if (entry.m_gameType != pSel->m_gameType)
            continue;
        if (firstType < 0)
            firstType = i;
        if (entry.m_mapId != pSel->m_mapId)
            continue;
        if (firstMap < 0)
            firstMap = i;
        if (gameType == curType && entry.m_variation == pSel->m_variation) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        index = firstMap >= 0 ? firstMap : firstType;
        if (index < 0)
            return;
    }
    if (gameType != curType) {
        U8 saved = g_15d5d40[0x59ed];
        sub_03ec570(g_15d5d40, (I16)index, NULL, 0xc);
        g_15d5d40[0x59ed] = saved;
        return;
    }
    Unk_NetGameRules* pRules = sub_03fc230(g_15d5d40, pSel->m_gameType);
    Unk_NetGameSettings settings = g_netGameMgr.m_settings;
    if (pRules->m_step != 0)
        settings.m_timeSeconds = SnapToStep(settings.m_timeSeconds / 60, pRules->m_min, pRules->m_max, pRules->m_step) * 60;
    sub_03ec570(g_15d5d40, (I16)index, &settings, 0xc);
}

// @func 0x003e6d20
void Unk_NetMenuHost::SelectMap(I32 index)
{
    Unk_NetMenuSelection sel;
    GetCurrentSelection(&sel);
    sel.m_mapId = *m_gameTypeInfos[GetGameTypeIndex()].m_mapInfos[index].m_pMap;
    ApplySelection(&sel);
    Refresh();
}

// @func 0x003e6e10
void Unk_NetMenuHost::SelectVariation(I32 index)
{
    Unk_NetMenuSelection sel;
    GetCurrentSelection(&sel);
    I32 mapIndex = GetMapIndex();
    U8 row = m_gameTypeInfos[GetGameTypeIndex()].m_mapInfos[mapIndex].m_variations[index];
    if (const Unk_NetGameEntry* pEntry = sub_03fb220(g_15d5d40, row)) {
        sel.m_variation = pEntry->m_variation;
        ApplySelection(&sel);
        Refresh();
    }
}

// @func 0x003e6fc0
// Set (string-evidence): collect the table rows of one game type on one map.
void Unk_NetMenuMapInfo::Set(U32 gameType, U32 mapId)
{
    m_numVariations = 0;
    m_pMap = sub_03ee650(g_15d5d40, mapId);
    if (m_pMap == NULL)
        return;
    Unk_NetGameArray* pGameArray = sub_03fb210();
    for (I64 i = 0; i < pGameArray->m_num; i++) {
        const Unk_NetGameEntry& entry = pGameArray->m_entries[i];
        if (entry.m_gameType != gameType || entry.m_mapId != mapId)
            continue;
        m_variations[m_numVariations++] = (U8)i;
        RECON_ASSERT(m_numVariations <= Unk_NetMenuHost::kMaxVariationsPerMap,
                     "m_numVariations <= kMaxVariationsPerMap", NET_MENU_HOST_FILE, "Set", 0x10d);
    }
}

// @func 0x003e70b0 sym=_GLOBAL__sub_I_net_menu_host.cpp
// Static initialiser of g_15d1a50 (constructors above).
