// TU 421. The menu host starts at 0x15d1a58 (Refresh callers and
// the array base in the static initializer at 0x3e70b0).
#pragma once
#include "unk/process.h"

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

    U8                      m_numGameTypeInfos;   // +0x00 [V] Refresh and flow reset this byte
    Unk_NetMenuGameTypeInfo m_gameTypeInfos[kMaxGameTypeInfos];   // +0x08 [V]

    U8& Num() { return m_numGameTypeInfos; }

    void Refresh();
    I32  GetGameTypeIndex();
    I32  GetMapIndex();
    I32  sub_03e6a00();
    void SelectGameType(I32 index);
    void SelectMap(I32 index);
    void SelectVariation(I32 index);
};

static_assert(sizeof(Unk_NetMenuGameTypeInfo) == 0x308, "game type stride");
static_assert(__builtin_offsetof(Unk_NetMenuHost, m_gameTypeInfos) == 8, "game type array");
static_assert(__builtin_offsetof(Unk_NetMenuGameTypeInfo, m_numMapInfos) == 4, "map count");
extern Unk_NetMenuHost g_15d1a58;
