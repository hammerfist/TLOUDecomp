#pragma once
#include "unk/process.h"
#include "unk/anim-layer.h"
struct Unk_CurveItem;
struct Unk_CurveEntry;
struct Unk_CurveDesc
{
    U32   m_animId;    // +0x00
    U8    pad_04[8];
    float m_start;     // +0x0c phase range
    float m_end;       // +0x10
    U8    pad_14[0x48 - 0x14];
};
struct Unk_CurveDescArray
{
    const Unk_CurveDesc* m_data;   // +0x00
    U32                  m_count;  // +0x08
};

class Unk_CurveCache
{
public:
    bool           sub_07b1070(U32 numEntries, U32 numItems);
    U32            sub_07b1140(U32 key, const Unk_CurveDescArray* pDescs, U32 owner);
    Unk_CurveEntry* sub_07b13d0(U32 key);
    Unk_CurveItem* sub_07b14d0();
    float          sub_07b1570(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc, float value);
    Unk_CurveEntry* sub_07b1840(U32 key);
    void           sub_07b1890(Unk_CurveEntry* pEntry, void* pAnimTable);
    void           sub_07b18f0(U32 owner, I64 delta, uintptr_t lo, uintptr_t hi);
    void           sub_07b19f0(U32 owner);
    void*          sub_07b1bd0(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc);
    void           sub_07b1cf0(Unk_CurveItem* pItem, void* pAnimTable);

    Unk_CurveEntry* m_entries;      // +0x00
    U32            m_numEntries;    // +0x08
    U32            m_maxEntries;    // +0x0c
    Unk_CurveItem* m_pool;          // +0x10 numItems items (the mask limits use to 256)
    U64            m_used[4];       // +0x18 occupancy bits of the pool
};

extern Unk_CurveCache g_1644c78;
struct Unk_MoveCandidate;
bool sub_07d1150(void*, const Unk_CurveDesc*, void*, Unk_MoveCandidate*);
void sub_07d1720(const U8*, Unk_MoveCandidate*, U32);

Locator sub_07cfa30(U8*, const Unk_9f99e0_Entry*, const Unk_CurveDesc*, BoundFrame*);
bool sub_07d08a0(U8*, const Locator*, const Unk_CurveDesc*, BoundFrame*, const Locator*,
                 const Unk_Vec4*, Locator*, BoundFrame*, Unk_Vec4*);
float sub_07cf970(const U8*, const Unk_9f99e0_Entry*, const Unk_CurveDesc*, float);
bool sub_07d2100(const U8*, const Locator*, const Unk_Vec4*, const Unk_Vec4*);
#include "unk/game-object.h"
#include "unk/nav.h"
struct Unk_NavCharacter;
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
Unk_Vec4 sub_0c6e830(const Unk_Vec4&, const Unk_Vec4&);
