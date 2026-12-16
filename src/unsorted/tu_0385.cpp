// TU 385, 0x32a8f0..0x32c585 (exclusive), 42 functions. Agent menu8.
// No source path string. INFERRED: game/menu, from the 0x3187d0 factory,
// the TU 383 column helpers and two data source vtables.
// UNRESOLVED: original class names and meanings of the numeric column keys.
#include "unk/game-menu.h"
#include "unk/menu-data.h"
#include "unk/menu-host.h"
#include "unk/game-net.h"
#include "unk/corelib-memory.h"
#include "unk/text.h"
#include <string.h>

// INFERRED: local views of the two factory allocations. The factory uses
// only the base interface. Offsets and row strides from 0x32a9d0 and 0x32b970.
struct Unk_14ad2a0
{
    void** table;
    int m_08, m_0c;
    U32 m_10;
    int count;
    struct Row
    {
        int kind, index, m_08;
        U32 color;
        int m_10;
    } rows[12];
    int m_108, m_10c;
    U32 columns;
    int selected, m_118;
};

struct Unk_14ad458
{
    void** table;
    int m_08, m_0c;
    U32 columns;
    int delta, m_18, page, board;
    U8 m_24;
};

static_assert(sizeof(Unk_14ad2a0) == 0x120, "0x319018");
static_assert(sizeof(Unk_14ad458) == 0x28, "0x318e60");

template<class T> static inline T& at(U8* base, ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(base + offset);
}

static inline const char* label(U32 key)
{
    return sub_0be50f0(&g_1a89460, key);
}

// @func 0x0032a8f0
void sub_032a8f0(void* self, int a, uint32_t id)
{
    auto* p = static_cast<Unk_14ad2a0*>(self);
    p->m_08 = 0;
    p->m_0c = 0;
    p->table = vt_14ad2a0 + 2;
    p->m_108 = a;
    p->m_10 = id;
    p->count = 0;
    p->m_118 = 0;
    p->selected = 0;
}

// @func 0x0032a940
int sub_032a940(Unk_14ad2a0* p)
{
    return p->selected;
}

// @func 0x0032a950
void sub_032a950(Unk_14ad2a0* p, int index)
{
    int slot = at<int>(g_158d680, 0x2890);
    if (g_151b7ec[slot] == -1) {
        p->selected = index;
        g_1590c88[slot] = p->rows[index].index;
    }
}

// @func 0x0032a990
U8* sub_032a990(Unk_14ad2a0* p)
{
    return g_15c3b60 + ((at<int>(g_15d5d40, 0x57a8) == 4 || p->m_10 == 0x2eb65ce8) ? 0x3f78 : 0x68);
}

// Slot +0x20 is a single ret.
// @func 0x0032a9c0
void sub_032a9c0(Unk_14ad2a0*) {}

static inline Unk_NetTeamInfo teamInfo(Unk_14ad2a0* p, int team)
{
    U8* stats = sub_032a990(p);
    int local = sub_03cc490(stats, 0);
    return GetTeamInfo(g_15d5d40, team, stats[0x5ef + ptrdiff_t(local) * 0xd4], true);
}

static inline void addRow(Unk_14ad2a0* p, int kind, int index, U32 color)
{
    auto& row = p->rows[p->count++];
    row.kind = kind;
    row.index = index;
    row.m_08 = -1;
    row.color = color;
}

static inline U32 playerColor(const Unk_NetTeamInfo& info, bool highlighted, U32 index)
{
    U32 color = info.m_08[highlighted ? 3 : 1 + (index & 1)];
    return (color & 0xffffff) | 0x80000000;
}

// @func 0x0032a9d0
void sub_032a9d0(Unk_14ad2a0* p)
{
    p->count = 0;
    U8* stats = sub_032a990(p);
    switch (sub_03ed940(g_15d5d40)) {
    case 0: p->columns = 0xe58f7894; break;
    case 1: p->columns = 0xfbdbb37b; break;
    case 2: p->columns = 0x5886e97f; break;
    case 3: p->columns = 0xd2c39490; break;
    case 4: p->columns = 0x86d75abb; break;
    }

    if (g_151f734[0x5a]) {
        U32 teams = sub_03ee440(g_15d5d40);
        U32 slots = 8 / teams; // Original divides before testing for zero.
        for (U32 t = 0; t < teams; ++t) {
            Unk_NetTeamInfo info = teamInfo(p, t);
            U32 color = info.m_04 | 0x40000000;
            addRow(p, 0, t, color);
            for (U32 i = 0; i < slots; ++i)
                addRow(p, 2, 0, playerColor(info, p->count == p->selected, i));
            addRow(p, 1, t, color);
        }
        p->m_118 = p->count;
        return;
    }

    U32 members[2] = {};
    for (U32 i = 0; i < at<U32>(stats, 0); ++i) {
        if (stats[0xc89 + i * 0x24c])
            ++members[stats[0x5ef + i * 0xd4]];
    }
    bool omitTotals = sub_03eb200(g_15d5d40);
    for (int t = 0; t < 2; ++t) {
        if (!members[t])
            continue;
        Unk_NetTeamInfo info = teamInfo(p, t);
        U32 color = info.m_04 | 0x40000000;
        addRow(p, 0, t, color);
        U32 slot = at<U32>(g_158d680, 0x2890);
        for (U32 i = 0; i < at<U32>(stats, 0); ++i) {
            U8* player = stats + 0x5e8 + i * 0xd4;
            if (player[7] != t || !stats[0xc89 + i * 0x24c])
                continue;
            int row = p->count;
            p->rows[row].m_10 = i;
            addRow(p, 2, i, playerColor(info, player[10] != 0, i));
            if (at<int>(player, 0) == g_151b7ec[slot]) {
                p->selected = row;
                g_1590c88[slot] = i;
            }
        }
        if (!omitTotals)
            addRow(p, 1, t, color);
    }
    p->m_118 = p->count > 0 ? p->count : 0;
}

// @func 0x0032af00
Unk_NetTeamInfo sub_032af00(Unk_14ad2a0* p, int team)
{
    return teamInfo(p, team);
}

// @func 0x0032af80
bool sub_032af80(Unk_14ad2a0* p, int row)
{
    return p->rows[row].kind == 2;
}

// @func 0x0032af90
void sub_032af90(Unk_14ad2a0* p, int row)
{
    if (!sub_032af80(p, row))
        return;
    U32 id = at<U32>(sub_032a990(p), 0x5e8 + ptrdiff_t(p->rows[row].index) * 0xd4);
    auto* member = sub_099fdb0(&g_151dc30, id);
    if (!member)
        return;
    auto* connection = g_1524840->vf_48(member->field_f0);
    if (connection) {
        auto* voice = connection->vf_60();
        voice->sub_09a3bb0(!connection->vf_60()->sub_09a3bf0());
    }
}

// @func 0x0032b050
const char* sub_032b050(Unk_14ad2a0*) { return ""; }

// @func 0x0032b060
int sub_032b060(Unk_14ad2a0* p) { return p->count; }

// @func 0x0032b070
int sub_032b070(Unk_14ad2a0* p, int row)
{
    return row >= 0 && row < p->count && p->rows[row].kind == 2 ? row - 1 : -1;
}

// @func 0x0032b0a0
int sub_032b0a0(Unk_14ad2a0* p)
{
    auto* columns = static_cast<int*>(sub_031e430(p->columns));
    return columns ? *columns : 0;
}

// @func 0x0032b0c0
const char* sub_032b0c0(Unk_14ad2a0* p, int row, int column)
{
    U8* stats = sub_032a990(p);
    int kind = p->rows[row].kind;
    if (unsigned(kind) > 2)
        return "";
    int i = p->rows[row].index;
    U32 key = sub_031e550(p->columns, column);
    if (!kind) {
        switch (key) {
        case 0x81a78ae3: return label(0x37b66f50);
        case 0x86cb1dd2: return label(0x49f5e231);
        case 0x8e7ae9cd: return label(0xdb085a56);
        case 0xcde4b742: return sub_03eb200(g_15d5d40) ? "" : label(teamInfo(p, i).m_00);
        case 0xd897a1a3: return label(0x6e864410);
        case 0xe923725d: return label(0x715ec11b);
        case 0x0e2aec2d: return label(0xcd3394e9);
        case 0x182c98a0: return label(0xdb35e064);
        case 0x23a0da04: return label(0x615e46df);
        case 0x2a31a0a7: return label(0xf2083786);
        case 0x4d3297b9: return label(0x9ca05319);
        case 0x702afce2: return label(0xfa43374a);
        default: return "";
        }
    }
    U8* record = stats + (kind == 2 ? 0xc88 : 0x2380) + ptrdiff_t(i) * 0x24c;
    switch (key) {
    case 0xcde4b742:
        if (kind == 1)
            return label(0xcaa6cd51);
        return sub_031e190("%s", reinterpret_cast<char*>(stats + 0x620 + ptrdiff_t(i) * 0xd4));
    case 0x702afce2: return sub_031e190("%i", at<int>(record, 0x18));
    case 0x8e7ae9cd:
    case 0x2a31a0a7: return sub_031e190("%i", at<int>(record, 0x14));
    case 0x86cb1dd2: return sub_031e190("%i", sub_03d06c0(record, 0x5c494554));
    case 0x0e2aec2d: return sub_031e190("%i", sub_03d06c0(record, 0x230015b3));
    default: return "";
    }
}

// @func 0x0032b4e0
void* sub_032b4e0(void* out, Unk_14ad2a0* p, int row, int column)
{
    sub_031e460(out, p->columns, column);
    at<int>((U8*)out, 12) = p->rows[row].m_08;
    if (!p->rows[row].kind)
        at<float>((U8*)out, 8) = 0.75f;
    return out;
}

// @func 0x0032b530
U32 sub_032b530(Unk_14ad2a0* p, int row) { return p->rows[row].color; }

static inline U32 dim(U8 channel)
{
    float f = float(channel) * (1.0f / 255.0f) * 0.55f;
    f = f > 0 ? f : 0;
    f = f < 1 ? f : 1;
    return U8(f * 255.0f);
}

// @func 0x0032b540
U32 sub_032b540(Unk_14ad2a0* p)
{
    U32 color = teamInfo(p, p->m_10c).m_04;
    return 0xbf000000 | (dim(color >> 16) << 16) | (dim(color >> 8) << 8) | dim(color);
}

// @func 0x0032b670
U32 sub_032b670(Unk_14ad2a0*, int, U32) { return 0; }

// INFERRED: image descriptor. Preserve the unwritten dword at +4.
static inline Unk_031cd10Params* imageParams(Unk_031cd10Params* out, U32 type = 0, U32 value = 0)
{
    out->m_00 = type;
    out->m_08[0] = out->m_08[1] = 0;
    out->m_08[2] = value;
    out->m_08[3] = 0;
    out->m_18 = 0;
    out->m_1c = -1;
    out->m_20 = 0;
    out->m_24 = -1;
    out->m_28 = 1.0f;
    return out;
}

static inline Unk_031cd10Params* texture(Unk_031cd10Params* out, U32 id, U32 flag = 1)
{
    Unk_HudTexRef tex = sub_0af54e0(id, flag);
    imageParams(out, 5);
    memcpy((U8*)out + 0x14, &tex, 12);
    return out;
}

// @func 0x0032b680
Unk_031cd10Params* sub_032b680(Unk_031cd10Params* out, Unk_14ad2a0* p, int row, int column)
{
    auto& r = p->rows[row];
    if (r.kind != 2)
        return imageParams(out);
    U8* stats = sub_032a990(p);
    auto* tracker = p->m_10 == 0x2eb65ce8 ? nullptr : sub_03ec900(g_15d5d40, r.index);
    U32 key = sub_031e550(p->columns, column);
    U8* player = stats + 0x5e8 + ptrdiff_t(r.index) * 0xd4;
    switch (key) {
    case 0x182c98a0:
        if (at<int>(g_15d5d40, p->m_10 == 0x2d21023c ? 0x574c : 0x5750) == player[7])
            return texture(out, 0xfd423708, 0);
        break;
    case 0x2b38314f:
        return imageParams(out, 0x23, (U32(int8_t(player[4])) << 16) | (U32(int8_t(player[5])) & 0xffffff));
    case 0xe6e0b346:
        return imageParams(out, 0x2c, at<U32>(player, 12));
    case 0x1d63916f:
        if (tracker && at<int>(g_15d5d40, 0x57a8) && sub_0384e30(tracker))
            return texture(out, 0x88be7967);
        if (auto* entry = static_cast<const U32*>(sub_03fce00(g_15d5d40, player[6])))
            return texture(out, entry[8]);
        break;
    case 0x004c217b:
        if (tracker) {
            if (sub_0388bc0(tracker))
                return texture(out, 0xc344a862);
            if (sub_0388b70(tracker) && !sub_0388c10(tracker))
                return texture(out, 0xb555d486);
        }
        break;
    }
    return imageParams(out);
}

// @func 0x0032b920
void sub_032b920(void* self, int, uint32_t)
{
    auto* p = static_cast<Unk_14ad458*>(self);
    p->m_08 = 0;
    p->m_0c = 0;
    p->table = vt_14ad458 + 2;
}

// @func 0x0032b940
int sub_032b940(Unk_14ad458* p) { return -p->page; }

// @func 0x0032b950
int sub_032b950(Unk_14ad458* p) { return sub_0416cf0(g_15debb0) - p->page; }

// @func 0x0032b970
void sub_032b970(Unk_14ad458* p)
{
    U8* board = g_15debb0;
    if (sub_0416b40(board))
        return;
    int event = sub_0314900(g_158d680, true, 0, nullptr);
    if (event == 3 || event == 4) {
        board[0xc4] ^= 1;
        sub_030f3a0(4);
    }
    p->page = at<int>(board, 0xa4);
    if (board[0xbc]) {
        p->board = -1;
        p->columns = p->delta = p->m_18 = p->page = 0;
        p->m_24 = 0;
        board[0xbc] = 0;
    }
    if (p->delta) {
        int previous = p->page;
        p->page += p->delta;
        p->delta = 0;
        int last = sub_0416cf0(board);
        if (p->page < 0)
            p->page = 0;
        if (p->page > last)
            p->page = last;
        if (p->page == previous)
            return;
    } else if (p->board == at<int>(board, 0xc0) && p->m_24 == board[0xc4] && !board[0xc5]) {
        return;
    }
    if (board[0xc5]) {
        p->page = 0;
        board[0xc5] = 0;
    }
    if (p->board != at<int>(board, 0xc0) || p->m_24 != board[0xc4])
        p->page = -1;
    p->m_24 = board[0xc4];
    p->board = at<int>(board, 0xc0);
    sub_0416b70(board, g_10cbe10[p->board][0], p->page);
    p->columns = g_10cbe10[p->board][1];
}

// @func 0x0032bb30
const char* sub_032bb30(Unk_14ad458* p)
{
    const char* name = label(g_10cbe10[p->board][2]);
    return sub_031e190("%s - %s", name, label(!p->m_24 ? 0xe663a74e : 0x6e83df53));
}

// @func 0x0032bba0
int sub_032bba0(Unk_14ad458*) { return 11; }

// @func 0x0032bbb0
int sub_032bbb0(Unk_14ad458*) { return -1; }

// @func 0x0032bbc0
int sub_032bbc0(Unk_14ad458* p)
{
    return p->columns ? *static_cast<int*>(sub_031e430(p->columns)) : 0;
}

static inline const char* elapsed(U32 seconds)
{
    int days = seconds / 86400;
    int hours = seconds / 3600 % 24;
    int minutes = seconds / 60 % 60;
    const char* d = days ? label(0xd34e2d8c) : nullptr;
    const char* h = (days || hours) ? label(0x8a16df90) : nullptr;
    const char* m = label(0xf363343c);
    if (days)
        return sub_031e190("%i%s %i%s %i%s", days, d, hours, h, minutes, m);
    if (hours)
        return sub_031e190("%i%s %i%s", hours, h, minutes, m);
    return sub_031e190("%i%s", minutes, m);
}

// @func 0x0032bbe0
const char* sub_032bbe0(Unk_14ad458* p, int row, int column)
{
    if (!row) {
        switch (sub_031e550(p->columns, column)) {
        case 0x0978e776:
        case 0xb7b2f8de: return label(0x4915c4b7);
        case 0x0e2aec2d: return label(0xcd3394e9);
        case 0x112920f4: return label(0xa3aeaba9);
        case 0xcde4b742: return label(0x489c2169);
        case 0xe3c29bb8: return label(0x9ca05319);
        case 0x430a49eb: return label(0x0dd2d724);
        case 0x57e9ae39: return label(0x966fa9ae);
        case 0x71c3e153: return label(0xb9602dbb);
        case 0x80a038c1: return label(0xc0cd1b00);
        case 0x86cb1dd2: return label(0x49f5e231);
        case 0xe923725d: return label(0xc89614a8);
        case 0xef33f778: return label(0x8fa06091);
        case 0x9a5c9733: return label(0x77d057bd);
        case 0xb5876511: return label(0x71105357);
        case 0x26e7f6a0: return label(0x98fcfdba);
        case 0x31114f42: return label(0xf2083786);
        case 0x9075bd59: return label(0x780b62e0);
        case 0x94e03562: return label(0x29ea0b34);
        default: return "";
        }
    }
    if (sub_0416b40(g_15debb0)) {
        if (p->page > 0 && sub_031e550(p->columns, column) == 0xb5876511)
            return sub_031e190("%i", row + 10 * p->page);
        return "";
    }

    const char* entry = sub_0417fc0(g_15debb0, row - 1);
    const U32* stats = sub_0417fe0(g_15debb0, row - 1);
    if (!entry)
        return "";
    U32 denominator = stats[3], seconds = stats[1], numerator = stats[2];
    char score[32], a[32], b[32];
    sub_031e340(score, 32, *(const int*)(entry + 0x70));
    sub_031e340(a, 32, denominator);
    sub_031e340(b, 32, numerator);
    switch (sub_031e550(p->columns, column)) {
    case 0x31114f42:
    case 0x71c3e153: return sub_031e190("%s", score);
    case 0x430a49eb: return sub_031e190("%d", int(stats[8]));
    case 0x80a038c1: return sub_031e190("%s%s", label(0x9b5b3c66), score);
    case 0x86cb1dd2: return sub_031e190("%s", b);
    case 0xe3c29bb8: return sub_031e190("%d", int(stats[9]));
    case 0xe923725d: return sub_031e190("%d", int(stats[6]));
    case 0x9a5c9733: return sub_031e190("%.1f", float(*(const int64_t*)(entry + 0x70)) / 100.0f);
    case 0xb5876511: return sub_031e190("%i", *(const int*)(entry + 0x5c));
    case 0x112920f4:
        // Original passes the entire qword to %d (only its low word is formatted).
        return sub_031e190("%d", *(const int64_t*)(entry + 0x70));
    case 0x26e7f6a0:
        if (!denominator)
            return sub_031e190("-");
        return sub_031e190("%3.2f", float(numerator) / float(denominator));
    case 0x9075bd59: return elapsed(seconds);
    case 0x94e03562: return sub_031e190("%d", int(stats[7]));
    case 0xef33f778: return sub_031e190("%d", int(stats[0]));
    case 0x0e2aec2d: return sub_031e190("%s", a);
    case 0xc4c6f3cc: return sub_031e190("%i", 1);
    case 0xcde4b742: return entry;
    default: return "";
    }
}

// @func 0x0032c370
void* sub_032c370(void* out, Unk_14ad458* p, int row, int column)
{
    sub_031e460(out, p->columns, column);
    if (!row)
        at<float>((U8*)out, 8) = 0.5f;
    return out;
}

// @func 0x0032c3a0
bool sub_032c3a0(Unk_14ad458*) { return sub_0416b40(g_15debb0); }

// @func 0x0032c3b0
U32 sub_032c3b0(Unk_14ad458*, int) { return 0; }

// @func 0x0032c3c0
U32 sub_032c3c0(Unk_14ad458*) { return 0x20b02020; }

// @func 0x0032c3d0
U32 sub_032c3d0(Unk_14ad458* p, int row, U32 key)
{
    if (key == 0xffce262d || key == 0x348751f2)
        return 1;
    using Busy = bool (*)(Unk_14ad458*);
    if (!row || key != 0x6a9b4a0c || reinterpret_cast<Busy>(p->table[0x138 / 8])(p))
        return 0;
    const char* entry = sub_0417fc0(g_15debb0, row - 1);
    if (entry && !strcmp(entry, (const char*)g_15dee08 + 0x38))
        return 1;
    return 0;
}

// @func 0x0032c440
Unk_031cd10Params* sub_032c440(Unk_031cd10Params* out, Unk_14ad458* p, int row, int column)
{
    if (row && !sub_0416b40(g_15debb0)) {
        const char* entry = sub_0417fc0(g_15debb0, row - 1);
        const U32* stats = sub_0417fe0(g_15debb0, row - 1);
        if (entry) {
            U32 value = stats[4];
            if (sub_031e550(p->columns, column) == 0xc4c6f3cc)
                return imageParams(out, 0x2c, value);
        }
    }
    return imageParams(out);
}

// D1 and D0 of vt_14ad2a0. D1 is a single ret.
// @func 0x0032c510
void sub_032c510(Unk_14ad2a0*) {}

// @func 0x0032c520
void sub_032c520(Unk_14ad2a0* p) { sub_0c81050(p); }

// @func 0x0032c530
int sub_032c530(Unk_14ad2a0*) { return 0; }

// @func 0x0032c540
int sub_032c540(Unk_14ad2a0* p) { return p->m_118 - 1; }

// @func 0x0032c550
int sub_032c550(Unk_14ad458* p) { return p->delta; }

// @func 0x0032c560
void sub_032c560(Unk_14ad458* p, int value) { p->delta = value; }

// D1 and D0 of vt_14ad458. D1 is a single ret.
// @func 0x0032c570
void sub_032c570(Unk_14ad458*) {}

// @func 0x0032c580
void sub_032c580(Unk_14ad458* p) { sub_0c81050(p); }
