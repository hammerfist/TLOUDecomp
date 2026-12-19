// tu_0811.cpp
//
// TU 811, 21 functions, 0x007ce1e0 .. 0x007cede7.  Source path unknown (no assert file
// string).
//
// What it is: the faction relation table (names, ids, friendly / enemy bit matrices),
// its text dump, and a debug menu that selects objects by faction or relation to the
// player.  Strings used as evidence: '<unknown>', '%c%c', the legend
// '(. = neutral, + = friendly, - = enemy)', menu items 'Deselect All Objects', 'Enemies',
// 'Just Friends', 'Player and Friends'.  All names are placeholders / INFERRED.
// Type declarations: src/include/unk/game-object.h (TU 811 section).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"         // g_1524a70, Unk_AllocContext
#include "unk/process.h"
#include "unk/ndlib-util.h"      // StringToStringId
#include "unk/text.h"          // StringIdSelection
#include "unk/game-object.h"

void* operator new(size_t size);
void* sub_0c811e0(size_t size, const Unk_AllocContext* context);   // operator new[] (size, context)
void  sub_0c81070(void* p);                                        // operator delete[]
extern "C" size_t strlen(const char* s);
extern "C" void* memset(void* p, int c, size_t n);

// Debug menus (unk/level.h declares the same functions; not included here because its
// sub_07dbfd0 prototype differs from game-object.h).
struct Unk_DMenu;
struct Unk_DMenuItem;
typedef bool (*Unk_DMenuCallback)(Unk_DMenuItem* pItem, I32 msg);
void sub_0a2d900(Unk_DMenu* m, const char* name, U32 a, U32 b);
void sub_0a2cdc0(Unk_DMenuItem* it, const char* name, Unk_DMenu* sub, Unk_DMenuCallback cb, U64 a);
void sub_0a2c830(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a);
void sub_0a2db80(Unk_DMenu* m, Unk_DMenuItem* it);
void sub_0a2dc80(Unk_DMenu* m, Unk_DMenuItem* it);     // append item (second variant) [I]
void sub_0a29510(Unk_DMenuItem* it);                    // separator item ctor [I]
Unk_DMenuItem* sub_0a74280(const char* name);           // "Deselect All Objects" item [I]
// Selection (process-snapshot side).
StringIdSelection* sub_0a73e90();                       // object selection set [I]
bool  sub_0a73a90(const ProcessSnapshot* p);
void* sub_0a73930();

Unk_FactionTable g_1645f10;
extern const char g_11200ec[];        // padding text (rodata)
extern const char g_11200f3[];        // line break text (rodata)
extern const char g_11200f5[];        // rule text (rodata)
extern const char* const g_14e08c0[]; // relation symbols by value (neutral, friendly, enemy)

static const char kUnknown[] = "<unknown>";

static inline bool Unk_TestBit(const U8* bits, U32 i) { return (bits[i >> 3] >> (i & 7)) & 1; }

// @func 0x007ce1e0
const char* sub_07ce1e0(const U8* pFaction)
{
    return g_1645f10.m_count > *pFaction ? g_1645f10.m_entries[*pFaction].m_name : kUnknown;
}

// @func 0x007ce210
const char* Unk_FactionTable::sub_07ce210(U8 i) const
{
    return i < m_count ? m_entries[i].m_name : kUnknown;
}

// @func 0x007ce230
StringId32 sub_07ce230(const U8* pFaction)
{
    return g_1645f10.m_count > *pFaction ? g_1645f10.m_entries[*pFaction].m_id : 0;
}

// @func 0x007ce250
StringId32 Unk_FactionTable::sub_07ce250(U8 i) const
{
    return i < m_count ? m_entries[i].m_id : 0;
}

// @func 0x007ce270
void Unk_FactionTable::sub_07ce270()
{
    m_count = 0;
    m_enemyBits = NULL;
    m_friendBits = NULL;
    m_entries = NULL;
}

// @func 0x007ce290
void Unk_FactionTable::sub_07ce290(const char* const* names, const char* const* names2)
{
    U32 n = 0;
    while (n < 0x100 && names[n])
        n++;
    const U32 bytes = (n * n + 7) >> 3;
    Unk_AllocContext c1 = { 0x39 };
    m_entries = (Unk_FactionEntry*)sub_0c811e0((size_t)n * sizeof(Unk_FactionEntry), &c1);
    Unk_AllocContext c2 = { 0x39 };
    m_enemyBits = (U8*)sub_0c811e0(bytes, &c2);
    Unk_AllocContext c3 = { 0x39 };
    m_friendBits = (U8*)sub_0c811e0(bytes, &c3);
    for (U32 i = 0; i < n; i++) {
        Unk_FactionEntry& e = m_entries[i];
        e.m_name = names[i];
        e.m_id = StringToStringId(names[i], true);
        e.m_id2 = 0;
        if (names2 && names2[i] && names2[i][0])
            e.m_id2 = StringToStringId(names2[i], true);
    }
    memset(m_enemyBits, 0, bytes);
    memset(m_friendBits, 0, bytes);
    m_count = (U8)n;
}

// @func 0x007ce420
void Unk_FactionTable::sub_07ce420()
{
    if (m_entries)
        sub_0c81070(m_entries);
    if (m_enemyBits)
        sub_0c81070(m_enemyBits);
    if (m_friendBits)
        sub_0c81070(m_friendBits);
    m_count = 0;
    m_enemyBits = NULL;
    m_friendBits = NULL;
    m_entries = NULL;
}

// @func 0x007ce480
void sub_07ce480(U8* bits, U32 i)
{
    bits[i >> 3] |= (U8)(1 << (i & 7));
}

// @func 0x007ce4a0
void sub_07ce4a0(U8* bits, U32 i)
{
    bits[i >> 3] &= (U8)~(1 << (i & 7));
}

// @func 0x007ce4c0
bool sub_07ce4c0(const U8* bits, U32 i)
{
    return Unk_TestBit(bits, i);
}

// @func 0x007ce4e0
I32 Unk_FactionTable::sub_07ce4e0(U8 i, U8 j) const
{
    const U32 bit = m_count * j + i;
    if (Unk_TestBit(m_enemyBits, bit))
        return 2;
    return Unk_TestBit(m_friendBits, bit) ? 1 : 0;
}

// @func 0x007ce520
bool Unk_FactionTable::sub_07ce520(U8 i, U8 j) const
{
    return Unk_TestBit(m_friendBits, m_count * j + i);
}

// @func 0x007ce550
bool Unk_FactionTable::sub_07ce550(U8 i, U8 j) const
{
    return Unk_TestBit(m_enemyBits, m_count * j + i);
}

// @func 0x007ce580
void Unk_FactionTable::sub_07ce580(U8 i, U8 j, I32 rel)
{
    const U32 a = m_count * j + i;
    const U32 b = m_count * i + j;
    switch (rel) {
    case 0:
        sub_07ce4a0(m_friendBits, a);
        sub_07ce4a0(m_friendBits, b);
        sub_07ce4a0(m_enemyBits, a);
        sub_07ce4a0(m_enemyBits, b);
        break;
    case 1:
        sub_07ce480(m_friendBits, a);
        sub_07ce480(m_friendBits, b);
        sub_07ce4a0(m_enemyBits, a);
        sub_07ce4a0(m_enemyBits, b);
        break;
    case 2:
        sub_07ce4a0(m_friendBits, a);
        sub_07ce4a0(m_friendBits, b);
        sub_07ce480(m_enemyBits, a);
        sub_07ce480(m_enemyBits, b);
        break;
    }
}

// @func 0x007ce710
U8 Unk_FactionTable::sub_07ce710(StringId32 id) const
{
    for (U32 i = 0; i < m_count; i++)
        if (m_entries[i].m_id == id)
            return (U8)i;
    return 0xff;
}

// @func 0x007ce750
bool Unk_FactionTable::sub_07ce750(Unk_FactionArg i) const
{
    return i.m_index < m_count;
}

// @func 0x007ce760
StringId32 Unk_FactionTable::sub_07ce760(U8 i) const
{
    return i < m_count ? m_entries[i].m_id2 : 0;
}

// Text stream used by the dump: slot +0x20 writes a string, +0x28 is printf-like [V].
struct Unk_TextStream
{
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void Puts(const char* s);
    virtual void Printf(const char* fmt, ...);
};

// @func 0x007ce780
// INFERRED: print the relation matrix (row names padded to the longest name, column
// headers = first two letters, cells from g_14e08c0) and the legend.
void Unk_FactionTable::sub_07ce780(void* pStream) const
{
    Unk_TextStream* s = (Unk_TextStream*)pStream;
    const U32 n = m_count;
    U32 width = 8;
    for (U32 i = 0; i < n; i++) {
        const U32 len = (U32)strlen(m_entries[i].m_name) + 1;
        width = width > len ? width : len;
    }
    for (I32 k = (I32)width + 1; k > 0; k--)
        s->Puts(g_11200ec);
    for (U32 i = 0; i < (U8)n; i++) {
        const char* name = sub_07ce210((U8)i);
        s->Printf("%c%c", name[0], name[1]);
    }
    s->Puts(g_11200f3);
    for (I32 k = (I32)(width + n * 2 + 1); k > 0; k--)
        s->Puts(g_11200f5);
    s->Puts(g_11200f3);
    for (U32 i = 0; i < (U8)n; i++) {
        const char* name = sub_07ce210((U8)i);
        const U32 len = (U32)strlen(name);
        s->Puts(name);
        for (I32 k = (I32)(width - len); k > 0; k--)
            s->Puts(g_11200ec);
        for (U32 j = 0; j < n; j++)
            s->Puts(g_14e08c0[sub_07ce4e0((U8)i, (U8)j)]);
        s->Puts(g_11200f3);
    }
    s->Puts("\n   (. = neutral, + = friendly, - = enemy)\n");
}

static bool sub_07cec00(Unk_DMenuItem* pItem, I32 msg);

// @func 0x007cea20
// INFERRED: build the "select by faction" debug submenu: one item per faction, then
// 'Deselect All Objects' and the relation filters (-3 enemies, -2 friends only,
// -1 player and friends).
Unk_DMenuItem* sub_07cea20(const char* pTitle, const char* pMenuName)
{
    Unk_DMenu* menu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(menu, pMenuName, 0, 0);
    const I32 n = g_1645f10.m_count;
    for (I32 i = 0; i < n; i++) {
        const char* name = g_1645f10.m_entries[i].m_name;
        Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2c830(it, name, sub_07cec00, i, 0);
        sub_0a2db80(menu, it);
    }
    Unk_DMenuItem* sep = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(sep);
    sub_0a2dc80(menu, sep);
    sub_0a2dc80(menu, sub_0a74280("Deselect All Objects"));
    sep = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(sep);
    sub_0a2dc80(menu, sep);
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Enemies", sub_07cec00, (U64)-3, 0);
    sub_0a2dc80(menu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Just Friends", sub_07cec00, (U64)-2, 0);
    sub_0a2dc80(menu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Player and Friends", sub_07cec00, (U64)-1, 0);
    sub_0a2dc80(menu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, pTitle, menu, NULL, 0);
    return it;
}

static bool sub_07cec40(Process* p, void* pData);

// @func 0x007cec00
// INFERRED: menu callback; on activate (4) walk the process tree with the item's filter.
static bool sub_07cec00(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg != 4)
        return false;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_07cec40, *(void**)((U8*)pItem + 0x50));
    return true;
}

static inline U8 Unk_PlayerFaction()
{
    typedef U8 (*Fn)(void*, I32);
    void* gi = g_1524a70.field_00;
    return ((Fn)(*(void***)gi)[0x78 / 8])(gi, 0);
}
static inline Process* Unk_Player(I32 i)
{
    typedef Process* (*Fn)(void*, I32);
    void* gi = g_1524a70.field_00;
    return ((Fn)(*(void***)gi)[0x60 / 8])(gi, i);
}

// @func 0x007cec40
// INFERRED: process-walk callback; adds the game object to the selection when it matches
// the filter (faction index, or relation to the player's faction).  Always continues.
static bool sub_07cec40(Process* p, void* pData)
{
    const I64 filter = (I64)pData;
    NdGameObject* obj = sub_07dbfd0(p);
    if (!obj)
        return true;
    const U8 fac = *((const U8*)obj + 0x178);
    bool match;
    if (filter >= 0) {
        match = fac == (U8)filter;
    } else if (filter == -3) {
        match = Unk_TestBit(g_1645f10.m_enemyBits, g_1645f10.m_count * fac + Unk_PlayerFaction());
    } else if (filter == -2) {
        match = Unk_TestBit(g_1645f10.m_friendBits, g_1645f10.m_count * fac + Unk_PlayerFaction()) &&
                (Process*)obj != Unk_Player(0) && (Process*)obj != Unk_Player(1);
    } else if (filter == -1) {
        match = Unk_TestBit(g_1645f10.m_friendBits, g_1645f10.m_count * fac + Unk_PlayerFaction());
    } else {
        match = false;
    }
    if (!match)
        return true;
    StringIdSelection* sel = sub_0a73e90();
    Unk_ProcessHandleRec* rec = ((Process*)obj)->m_pHandle;
    const U32 id = ((Process*)obj)->field_8c;
    if (!rec || !id)
        return true;
    Process* q = rec->m_pProcess;
    if (!q || q->field_8c != id)
        return true;
    const U8* snap = (const U8*)q->field_80;
    sub_0a73a90((const ProcessSnapshot*)snap);
    const U32 bit = *(const U32*)((const U8*)sub_0a73930() + 0x14);
    const U64* typeBits = (const U64*)(*(const U8* const*)(snap + 8) + 0x20);
    const U8* s = ((typeBits[bit >> 6] >> (bit & 63)) & 1) ? snap : NULL;
    sel->sub_0beab90(*(const U32*)(s + 0x20));
    return true;
}
