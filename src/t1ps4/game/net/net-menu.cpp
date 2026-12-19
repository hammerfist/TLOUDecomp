// t1ps4/src/game/net/net-menu.cpp, TU 435, 78 functions at 0x409e30..0x411420.
// Path evidence in GetFriendIconTexture.
// Menu info callbacks read the event at +0 and provide text at +0x48.
// [I] Event record types and field roles.
#include "unk/net-menu.h"
#include "unk/menu-host.h"
#include "unk/game-menu.h"
#include "unk/game-net.h"
#include "unk/save.h"
#include "unk/sce-net.h"
#include "unk/text.h"
#include "unk/render.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/level.h"
#include "unk/startup.h"
#include "unk/script.h"
#include <stdlib.h>
#include "../../../shared/corelib/system/platform/thread-ps4.h"
#include "unk/process.h"
#include "unk/menu-data.h"
#include "unk/ndlib-io.h"
#include "unk/state-script.h"
// File-local: only this TU touches them, always addressed directly (mov [rip+g]).
static int g_15dd560,g_15dd918,g_15dd9a0,g_15dd9a4,g_15dd9a8,g_15dd9b8,g_15dd9bc,g_15dd9c0,g_15dd9c4,g_15dd9c8,g_15dd9cc,g_15dd9d0,g_15dd9d8,g_15dd9dc,g_15dd9e0;
static float g_15dd5a4;
static bool g_15dd9d4;

// @func 0x0040ee00
void sub_040ee00(const int32_t* result)
{
    if (*result == 6) {
        sub_09958e0(&g_1520b80);
        if (*reinterpret_cast<const uint8_t*>(&g_1520b80))
            sub_03095f0(g_158d680);
    }
}

// @func 0x0040ee40
void sub_040ee40(const int32_t* result)
{
    if (*result == 6) {
        bool busy = g_saveMgr.IsBusy();
        bool pending = g_saveMgr.sub_080ad00();
        if (!busy && !pending)
            HandleControlClicked(g_158d680, 0xf27b1c7d, 0);
    }
}

// @func 0x0040ee90
void sub_040ee90(const int32_t* result)
{
    if (*result == 6) {
        bool busy = g_saveMgr.IsBusy();
        bool pending = g_saveMgr.sub_080ad00();
        if (!busy && !pending)
            HandleControlClicked(g_158d680, 0xc1279b3a, 0);
    }
}

// @func 0x0040eee0
void sub_040eee0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 2:
        if (!e->m_5c) {
            switch (e->value) {
            case 0: e->text = sub_0be50f0(&g_1a89460, 0x5214a2a0); break;
            case 1: e->text = sub_0be50f0(&g_1a89460, 0xc383798c); break;
            case 2: e->text = sub_0be50f0(&g_1a89460, 0x595dd50c); break;
            }
        }
        break;
    case 5: e->value = g_15dd9c4; break;
    case 6: e->value = 0; break;
    case 10: g_15dd9c4 = (int)e->value; break;
    case 23:
        switch (e->m_64) {
        case 0: sub_030f5f0(g_158d680, 0xcd71823a, sub_040ee40, nullptr); break;
        case 1: sub_030f5f0(g_158d680, 0xcd71823a, sub_040ee90, nullptr); break;
        case 2:
            if (!g_1524870->vf_38())
                sub_0309890(g_158d680, 0x61a3662e, 0xc6467f2d, 0, 0, 0, 0xe1e040aa);
            break;
        }
        break;
    case 24: g_15dd9c4 = 0; break;
    }
}

// @func 0x0040f040
void sub_040f040(Unk_NetMenuEvent* e)
{
    if (!sub_09a0b70(&g_151c030) && e->event == 1)
        e->text = "";
}

// @func 0x0040f070
bool sub_040f070(uint32_t key, const Unk_040f070List* list)
{
    for (int i = 0; i < list->count; ++i)
        if (list->keys[i] == key)
            return true;
    return false;
}

// @func 0x0040f0a0
bool sub_040f0a0(char* dst, const char* text, int size)
{
    if (strlen(dst) + strlen(text) >= (size_t)(size - 1))
        return false;
    strcat(dst, text);
    return true;
}

// @func 0x0040f0f0
void sub_040f0f0(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        int day = *reinterpret_cast<int*>(static_cast<uint8_t*>(sub_03a6f50(g_15c1f80)) + 0x1ad4);
        char buf[128];
        sub_0be5380(&g_1a89460, buf, sizeof(buf), 0xfe5d1faf, day / 7 + 1, day % 7 + 1);
        e->text = sub_031e190("%s", buf);
    }
}

// @func 0x00409e30
void SetBanPopup()
{
    char time[64];
    sub_0be54e0(&g_1a89460, time, sizeof(time), 0, *(uint32_t*)(g_15dee08 + 0x4d8), false);
    auto* reports = (const uint8_t*)LookupPointer(0xffac56f2);
    RECON_ASSERT(reports, "pReportArray", "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu.cpp",
                 "SetBanPopup", 0x66);
    int index = *(int*)(g_15dee08 + 0x4d4);
    auto* entries = *(const uint8_t* const*)(reports + 8);
    auto* reason = sub_0be50f0(&g_1a89460, *(const uint32_t*)(entries + index * 16 + 4));
    strcpy(g_15dda00, sub_031e190("%s\n%s", reason, time));
}

// @func 0x00409f00
void* sub_0409f00(void* p)
{
    auto* set = (const Unk_TextureCollectionSet*)p;
    if (set && GetNumTexturesByIndex(set, 0))
        GetTextureByIndex(set, 0, 0);
    return nullptr;
}

// @func 0x00409f40
void* sub_0409f40(void* p)
{
    auto* set = (const Unk_TextureCollectionSet*)p;
    if (set && sub_0afda50((const uint32_t* const*)p) && GetNumTexturesByIndex(set, 0))
        return GetTextureByIndex(set, 0, 0);
    return nullptr;
}

// @func 0x00409f90
void sub_0409f90(void* p, int key, int a, int b, uint32_t id, const void* arg)
{
    auto* data = (uint8_t*)p;
    memset(data, 0, 0xa0);
    auto* e = (Unk_NetMenuEvent*)p;
    e->event = (int)id;
    e->m_5c = e->m_60 = 0;
    e->m_98 = a;
    e->m_9c = b;
    e->arg = arg;
    for (auto* h = g_151f840; h->dispatch; ++h) {
        if (h->key == key) {
            e->handler = h;
            e->m_50 = h->label;
            break;
        }
    }
}

// @func 0x0040a020
void sub_040a020(void* p)
{
    auto* e = (Unk_NetMenuEvent*)p;
    auto* h = ((Unk_NetMenuEvent*)p)->handler;
    bool allow = h && (h->key == 22 || h->key == 60 || h->key == 87);
    if (Unk_NetIsNetGame() || allow || e->m_50 == 0x419b3108) {
        if (h) h->dispatch(e);
    } else {
        e->text = "";
    }
}

// @func 0x0040a080
bool sub_040a080(void* event, int* value, int count)
{
    auto* e = (Unk_NetMenuEvent*)event;
    int last = count - 1;
    if (e->event == 6) {
        e->value = last;
    } else if (e->event == 5 || e->event == 10) {
        int n = e->event == 5 ? *value : int(e->value);
        if (n < 0) n = 0;
        if (n > last) n = last;
        if (e->event == 5) e->value = n;
        else *value = n;
    } else {
        return false;
    }
    return true;
}

// @func 0x0040a0d0
int sub_040a0d0()
{
    auto* record = sub_03fafe0(g_15d5d40);
    if (!record) return 0;
    int loaded = 0, total = 1;
    auto add = [&](uint32_t id) {
        auto* level = sub_079f680(g_1524a70.field_48, id);
        if (level) {
            loaded += sub_079e560(level);
            total += sub_079e520(level);
        } else {
            total += 30;
        }
    };
    add(record[12]);
    auto* list = *(const uint8_t* const*)(record + 16);
    if (list) {
        for (int i = 0; i < *(const int*)list; ++i) {
            auto* entries = *(const uint8_t* const*)(list + 8);
            add(*(const uint32_t*)(entries + i * 16 + 8));
            list = *(const uint8_t* const*)(record + 16);
        }
    }
    return loaded * 100 / total;
}

// @func 0x0040a1d0
void sub_040a1d0(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (Unk_NetInfo4a8() == 2)
            e->text = sub_09a0b70(&g_151c030) ? sub_0be50f0(&g_1a89460, 0x92db2b96) : "";
    } else if (e->event == 8) {
        e->value = sub_09a0b70(&g_151c030);
    } else if (e->event == 9 && Unk_NetInfo4a8() == 2 && sub_09a0b70(&g_151c030)
               && *(int*)(g_151f734 + 0xc0) >= 0 && !sub_03170c0(g_158d680)) {
        int members = (int)g_151c030.sub_09a0910();
        int& limit = *(int*)((uint8_t*)g_156a488 + 0x34f4);
        if (members > limit) {
            limit = 11;
            if (sub_09a0b70(&g_151c030))
                g_151c030.sub_09a10f0(true);
            g_158d680[0x2895] = 0;
            HandleControlClicked(g_158d680, 0xe2707dbe, 0);
        }
    }
}

// @func 0x0040a320
void sub_040a320(uint32_t page)
{
    if (g_15ddb00) {
        g_15ddb00 = 0;
        if (Unk_NetInfo4a8() != 1 && g_151dc30.field_c8 && g_151dc30.field_18) {
            sub_0435960(0);
            sub_0435960(1);
            uint32_t id = g_151c030.sub_09a02c0()->field_e8;
            if ((int)g_151c030.sub_09a0c60() >= 2)
                sub_037c130(0x120, &id, sizeof(id));
            sub_0416250(g_15deb5c, id, 1);
        }
    }
    if (!page) {
        sub_030fcc0(g_158d680, false);
    } else {
        if (page == 0x69e10dad && (!sub_0395590(g_159b218) || !sub_0418450(g_15dee08)))
            page = 0x510aaee9;
        sub_030e8b0(g_158d680, page, 0, 0);
    }
}

// @func 0x0040a450
void sub_040a450(Unk_NetMenuEvent* e)
{
    if (Unk_NetInfo4a8() != 2) {
        e->value = 0;
        e->text = "";
    } else if (!sub_03eb200(g_15d5d40) || !sub_09a0b70(&g_151c030)) {
        e->text = "";
    } else {
        switch (e->event) {
        case 2: if (!e->m_5c) e->text = sub_03fda80(int(e->value) + 1); break;
        case 5: e->value = int(g_15d5d40[0x59ed]) - 1; break;
        case 6: e->value = 4; break;
        case 7: e->value = 0; break;
        case 10: g_15d5d40[0x59ed] = uint8_t(e->value + 1); break;
        }
    }
}

// @func 0x0040aa10
void sub_040aa10(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: e->text = sub_0be50f0(&g_1a89460, g_15dd9e4); break;
    case 5: e->value = g_15dd9e8; break;
    case 6: e->value = 100; break;
    }
}

// @func 0x0040aa70
void sub_040aa70(Unk_NetMenuEvent* e)
{
    if (e->event == 8)
        e->value = sub_09a0b70(&g_151c030);
}

// @func 0x0040aaa0
void sub_040aaa0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    // Q14: Place case 2 last to retain the observed order of the three event tests.
    case 7: e->value = 1; break;
    case 8: if (*(int*)(g_15d5d40 + 0x57a8)) e->value = 0; break;
    case 2: if (!e->m_5c) e->text = sub_03fda80(int(e->value)); break;
    }
}

static float NetMenuClock()
{
    uint64_t ticks = __rdtsc() - g_1b76778;
    uint64_t hz = g_153d958;
    return float(ticks / hz) + float(ticks % hz) / float(hz);
}

static int& MenuTeamIndex()
{
    return *(int*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x300);
}

// @func 0x0040a570
void sub_040a570(Unk_NetMenuEvent* e)
{
    using Query = bool (*)(void*);
    if ((*(Query**)g_156a488)[6](g_156a488)) return;
    if (Unk_NetInfo4a8() != 2 || sub_03eb200(g_15d5d40)) {
        e->value = 0;
        e->text = "";
        return;
    }
    switch (e->event) {
    case 1:
        if (!e->m_5c) {
            uint32_t key = 0x6a136d85;
            if (!(NetMenuClock() > g_15dd5a4 + 2.0)) {
                if (MenuTeamIndex()) {
                    int team = MenuTeamIndex() - 1;
                    key = GetTeamInfo(g_15d5d40, team, MenuTeamIndex() - 1, true).m_00;
                } else {
                    key = 0xb391faf1;
                }
            }
            e->text = sub_0be50f0(&g_1a89460, key);
        }
        // The fallthrough at 0x40a9ef overwrites the preceding lookup.
        e->text = sub_0be50f0(&g_1a89460, 0x6a136d85);
        break;
    case 5: e->value = MenuTeamIndex(); break;
    case 6: e->value = int(sub_03ee440(g_15d5d40) + 1); break;
    case 7: e->value = 0; break;
    case 9: {
        int action = sub_0314900(g_158d680, true, 0, nullptr);
        int selected = MenuTeamIndex();
        int last = sub_03ee440(g_15d5d40);
        int count = last + 1;
        if (action == 13 && !sub_03170c0(g_158d680)) {
            if (NetMenuClock() < g_15dd5a4 + 2.0) {
                selected = (selected + count + 1) % count;
                MenuTeamIndex() = selected;
                sub_03e71a0();
            }
            g_15dd5a4 = NetMenuClock();
        }
        if (selected > last) {
            MenuTeamIndex() = (selected + count) % count;
            sub_03e71a0();
        }
        break;
    }
    case 10:
        MenuTeamIndex() = int(e->value);
        sub_03e71a0();
        break;
    }
}

extern int g_15dd9ec, g_151f838;
static int g_15dd910, g_15dd7d4, g_15dd7d0;
extern uint32_t g_15ddb10[8], g_15ddb30;
extern Unk_NpId g_15c31a0, g_15c31f4, g_15c3218;
extern uint8_t g_151dc18;
extern char g_15dd614[][36];
extern uint8_t g_15d1a00[];
int sub_03e3300(void* mgr, int index);
void sub_030fa70(void* host, const uint32_t* values, bool skipEmpty);
void sub_03182f0(uint32_t* p, uint32_t id, uint32_t value);

template<class T>
static inline T& nmField(void* ptr, unsigned offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(ptr) + offset);
}

static inline float nmClamp(float value)
{
    return value > 0 ? (value < 1 ? value : 1) : 0;
}

// Q14: Copy the texture table and the tint/alpha pair in record order, one store per pair.
static inline void netMenuTexture(Unk_031cd10Params& p, const Unk_HudTexRef& ref)
{
    p.m_00 = 5;
    Unk_TextureMap* texture = nullptr;
    memcpy(p.m_08, &texture, sizeof(texture));
    p.m_08[2] = 0;
    memcpy(reinterpret_cast<U8*>(&p) + __builtin_offsetof(Unk_031cd10Params, m_08[3]),
           &ref.m_table, sizeof(ref.m_table));
    p.m_1c = ref.m_index;
    p.m_20 = 0;
    struct IconStyle { int32_t tint; float alpha; };
    const IconStyle style{-1, 1.0f};
    memcpy(reinterpret_cast<U8*>(&p) + __builtin_offsetof(Unk_031cd10Params, m_24), &style, sizeof(style));
}

static void nmImage(Unk_031cd10Params& p, int kind)
{
    p.m_00 = kind;
    p.m_08[0] = p.m_08[1] = p.m_08[2] = p.m_08[3] = 0;
    p.m_18 = p.m_20 = 0;
    p.m_1c = p.m_24 = -1;
    p.m_28 = 1;
}

// @func 0x0040b670
void sub_040b670(Unk_NetMenuEvent* e)
{
    static int count = 0;
    switch (e->event) {
    case 1: e->text = count ? sub_0be50f0(&g_1a89460, 0xb6bd34c3) : ""; break;
    case 2: if (!e->m_5c) e->text = g_15dd614[e->value]; break;
    case 5: e->value = g_15dd7d0; break;
    case 6: e->value = int64_t(count) - 1; break;
    case 9: count = 0; break;
    case 10: g_15dd7d0 = e->value; break;
    }
}

// @func 0x0040b750
void sub_040b750(Unk_NetMenuEvent* e)
{
    auto entry = sub_04057e0();
    char url[256];
    auto fetch = [&](int index) {
        sprintf(url, nmField<const char*>(entry, 0x18), index + 1);
        return g_16e6300.sub_0993c00(url, nullptr);
    };
    auto image = fetch(g_15dd7d4);
    switch (e->event) {
    case 4: {
        int end = nmField<int>(entry, 0x10) - 2;
        for (int i = g_15dd7d4 + 1; i < end; ++i) {
            fetch(i);
            if (i >= g_15dd7d4 + 8) break;
        }
        nmImage(e->params, image ? 3 : 20);
        if (image) __builtin_memcpy(e->params.m_08, &image, sizeof(image));
        break;
    }
    case 5: e->value = g_15dd7d4; break;
    case 6: e->value = int64_t(nmField<int>(entry, 0x10)) - 2; break;
    case 9: {
        int count = nmField<int>(entry, 0x10);
        if (sub_03170c0(g_158d680) || !image) break;
        int action = sub_0314900(g_158d680, true, 0, nullptr);
        if (action != 3 && action != 4) break;
        g_15dd7d4 += action == 3 ? -1 : 1;
        if (g_15dd7d4 < 0) g_15dd7d4 = 0;
        else if (g_15dd7d4 >= count) {
            g_15dd7d4 = count - 1;
            int id = nmField<int>(entry, 0xc);
            if (id != nmField<int>(sub_03a6f50(g_15c1f80), 0x2fc))
                sub_030e8b0(g_158d680, 0x606636f3, 0, 0);
        }
        break;
    }
    case 10: g_15dd7d4 = e->value; break;
    case 24: if (e->m_40) g_15dd7d4 = 0; break;
    }
}

// @func 0x0040b9a0
void sub_040b9a0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: {
        e->text = sub_0be50f0(&g_1a89460, sub_03f0420(g_15d5d40) ? 0x4bef8dc4 : 0x2df029e8);
        auto enabled = static_cast<const int*>(LookupPointer(0x33d2252a));
        if (!sub_0418450(g_15dee08) || !*enabled) break;
        auto& amount = nmField<int>(g_15dee08, 0x4bc);
        auto& bonus = nmField<int>(g_15dee08, 0x4c0);
        if (!g_151dc18) {
            auto a = static_cast<const int*>(LookupPointer(0x6badead5));
            auto b = static_cast<const int*>(LookupPointer(0x7265ff1f));
            int value = *static_cast<const int*>(LookupPointer(0xbe2ca34b));
            int level = sub_03e3300(g_15d1a00, 0) + 1;
            if (level <= 20) value /= 4;
            else if (level <= 40) value /= 2;
            bool extra = nmField<int>(sub_03a6f50(g_15c1f80), 0x310) != 0;
            amount = extra ? *b : *a;
            bonus = extra ? value : 0;
        }
        char grouped[64], number[64], text[256];
        sub_0bea390(grouped, sizeof(grouped), bonus);
        snprintf(number, sizeof(number), "%i", amount);
        sub_0be51e0(&g_1a89460, text, sizeof(text), bonus ? 0x9b0dd3c2 : 0xe012d5e3, number, grouped, nullptr);
        e->text = sub_031e190("%s\\\\%s", text, sub_0be50f0(&g_1a89460, 0x4bef8dc4));
        break;
    }
    case 2: e->text = sub_0be50f0(&g_1a89460, e->value ? 0x81493ae7 : 0x6318c53f); break;
    case 5: e->value = g_151f838; break;
    case 6: e->value = 1; break;
    case 10: g_151f838 = e->value; break;
    case 20: e->m_40 = e->value ? 0xfc5ba05d : 0xa7613ffe; break;
    }
}

// @func 0x0040c0f0
const char* sub_040c0f0(const char* label)
{
    int state = nmField<int>(g_15dee08, 0x4a8);
    float time = 0;
    if (state == 2) time = sub_0418500(g_15dee08);
    else if (state == 1 && nmField<int>(g_15dee08, 0x138) >= 2) time = sub_0418490(g_15dee08);
    if (!(time > 0)) return sub_031e190("%s", label);
    auto threshold = static_cast<const float*>(LookupPointerOrDefault(0xd3a16058, nullptr));
    int seconds = int(time) % 60;
    int minutes = int(time) / 60;
    float channel = seconds < (threshold ? int(*threshold) : 10) ? 0.0f : 1.0f;
    float phase = nmClamp(time - seconds);
    float alpha = nmClamp(fabsf(cosf(phase * 3.14159265f)) * 0.8f + 0.2f);
    uint32_t color = uint32_t(alpha * 255) << 24 | uint32_t(channel * 255) * 0x10100 | 0xff;
    return sub_031e190("%s - |@C%08x|%02d:%02d", label, color, minutes, seconds);
}

// @func 0x0040c950
void sub_040c950(Unk_NetMenuEvent* e)
{
    if (e->event != 4) return;
    auto tex = sub_0af54e0(0x8e5cca6e, 1);
    netMenuTexture(e->params, tex);
}

// @func 0x0040c9b0
void sub_040c9b0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: {
        auto tracker = nmField<Unk_NetPlayerTracker*>(g_15d5d40, 0x59c8);
        auto local = GetMeNetPlayerTracker(g_15d5d40, nmField<uint32_t>(g_158d680, 0x2890));
        if (!tracker || !local) break;
        auto team = sub_03888d0(tracker, local->field_214, 0);
        char name[256], text[256];
        snprintf(name, sizeof(name), "|@C%08x|%s|@CFFFFFFFF|", team.m_08[0] | 0xff000000,
                 reinterpret_cast<const char*>(tracker) + 0x160);
        sub_0be51e0(&g_1a89460, text, sizeof(text), 0xe8cf79e7, name, nullptr, nullptr);
        e->text = sub_031e190("%s", text);
        break;
    }
    case 2: e->text = sub_0be50f0(&g_1a89460, e->value ? 0x8c0b0a5c : 0x10e5f8ec); break;
    case 5: e->value = g_15dd910; break;
    case 6: e->value = 1; break;
    case 10: g_15dd910 = e->value; break;
    case 20: e->m_40 = e->value ? 0xfc5ba05d : 0x58310b01; break;
    }
}

// @func 0x0040cb10
const char* sub_040cb10(uint64_t elapsed)
{
    if (elapsed < 60) return sub_031e190("%lld seconds ago", elapsed);
    if (elapsed < 3600) return sub_031e190("%lld minutes ago", elapsed / 60);
    if (elapsed < 86400) return sub_031e190("%lld hours ago", elapsed / 3600);
    if (elapsed < 604800) return sub_031e190("%lld days ago", elapsed / 86400);
    return sub_031e190("%lld weeks ago", elapsed / 604800);
}

// @func 0x0040cbd0
bool sub_040cbd0(uint32_t id)
{
    return sub_04064f0(g_15dd3b0, id) != 0;
}

// @func 0x0040cbf0
void sub_040cbf0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 2: e->text = sub_0be50f0(&g_1a89460, g_15ddb10[e->value]); break;
    case 5: e->value = g_15dd9ec; break;
    case 6: e->value = g_15ddb30 - 1; break;
    case 9: {
        uint32_t id = nmField<uint32_t>(g_158d680, 0x2890);
        g_15ddb30 = 0;
        if (nmField<uint32_t>(sub_03d05d0(g_15c3b60 + 0x3f78, id), 0xc))
            g_15ddb10[g_15ddb30++] = 0x03eb87fa;
        g_15ddb10[g_15ddb30++] = 0xfbbb6a1a;
        if (sub_04064f0(g_15dd3b0, id)) g_15ddb10[g_15ddb30++] = 0x9eb54405;
        break;
    }
    case 10: g_15dd9ec = e->value; break;
    }
}

// @func 0x0040cd10
void sub_040cd10(Unk_NetMenuEvent* e)
{
    if (e->event == 1) e->text = sub_031e190("%s", g_15c31a0.data);
}

// @func 0x0040cd40
void sub_040cd40(Unk_NetMenuEvent* e)
{
    if (e->event != 1) return;
    float t = float(int32_t(g_156a480->field_130)) / 300;
    int frame = int(t + t) % 4;
    if (frame < 0) frame = -frame;
    const char* formats[] = {"%s", "%s.", "%s..", "%s..."};
    e->text = sub_031e190(formats[frame], sub_0be50f0(&g_1a89460, 0xcd71823a));
}

// @func 0x0040d260
void sub_040d260(Unk_NetSessionMember* member, bool party)
{
    if (!member || (g_15dee08[0x30] && party && g_151c030.sub_09a0490(member->field_e8))) return;
    g_15c3218 = member->field_00;
    g_15c31a0 = member->field_00;
    g_15c31f4 = member->field_00;
    uint32_t values[19];
    sub_03182f0(values, 0, 0x8b4a7a57);
    auto add = [&](uint32_t label, uint32_t action) {
        if (int(values[2]) < 8) {
            int n = int(values[2]++);
            values[3 + 2*n] = label;
            values[4 + 2*n] = action;
        }
    };
    auto connection = g_1524840->vf_48(member->field_f0);
    bool muted = connection && connection->vf_60()->sub_09a3bf0();
    add(muted ? 0xfa9c4838 : 0xffbbac12, party ? 0x6547d63c : 0x7273924c);
    if (party && sub_09a0b70(&g_151c030)) {
        add(0x9fdf8887, 0x2d32c8b0);
        add(0x1e2955af, 0x7cc46b94);
    }
    if (!g_15dee08[0x30]) add(0x4040b706, 0x3fe6f70e);
    sub_030fa70(g_158d680, values, true);
}

// @func 0x0040d430
uint32_t sub_040d430(uint32_t first, uint32_t last, float t)
{
    t = nmClamp(t);
    uint32_t result = 0;
    for (int i = 0; i < 32; i += 8) {
        float a = ((first >> i) & 255) * (1.0f / 255);
        float b = ((last >> i) & 255) * (1.0f / 255);
        result |= uint32_t(255 * nmClamp(a + (b - a) * t)) << i;
    }
    return result;
}

// @func 0x0040e650
void sub_040e650(Unk_NetMenuEvent* e)
{
    if (e->event != 1 && e->event != 23)
        return;
    bool visible = (!reinterpret_cast<Unk_GameIface*>(g_156a488)->vf_30() ||
                    nmField<uint8_t>(g_156a488, 0x2e81)) && !g_1590210;
    if (e->event == 1) {
        if (!visible)
            e->text = "";
    } else if (visible) {
        sub_030e8b0(g_158d680, 0xa11742c1, 0, 0);
    }
}

// [V] Single ret at 0x40e710. Handler pointer at 0x151fb48.
// @func 0x0040e710
void sub_040e710(Unk_NetMenuEvent*)
{
}

// @func 0x0040e720
float sub_040e720()
{
    return int(g_156a480->field_130 - g_15dd9a8) / 300.0f;
}

struct Unk_NetTipFrame
{
    const char* image;
    uint32_t m_08;
    float duration;
};

struct Unk_NetTip
{
    uint32_t m_00;
    uint32_t type;
    struct Frames {
        int count;
        Unk_NetTipFrame* data;
    }* frames;
    int lower, upper;
    uint16_t order;
};
static_assert(sizeof(Unk_NetTip) == 0x20, "net tip stride");

// @func 0x0040e940
Unk_NetTip* GetValidNetTip(int index)
{
    struct Tips {
        int count;
        Unk_NetTip* data;
    };
    auto* tips = static_cast<const Tips*>(LookupPointer(0x7f306129));
    if (!tips || tips->count <= 0)
        return nullptr;
    auto* data = tips->data;
    if (tips->count > 1 && data[0].order == 0 && data[1].order == 0) {
        for (int i = 0; i < tips->count; ++i)
            data[i].order = i;
        for (int i = 0; i < tips->count; ++i) {
            int other = rand() % tips->count;
            uint16_t tmp = data[i].order;
            data[i].order = data[other].order;
            data[other].order = tmp;
        }
    }

    uint32_t type = sub_03ed940(g_15d5d40);
    int level = nmField<int>(sub_03a6f50(g_15c1f80), 0x1bb8);
    auto valid = [=](const Unk_NetTip& tip) {
        return (tip.lower < 0 || level >= tip.lower) &&
               (tip.upper < 0 || level <= tip.upper) &&
               (tip.type == 5 || tip.type == type);
    };
    int validCount = 0;
    for (int i = 0; i < tips->count; ++i)
        validCount += valid(data[i]);
    if (!validCount)
        return nullptr;
    RECON_ASSERT(validCount <= tips->count, "validCount <= pTips->m_num",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu.cpp",
                 "GetValidNetTip", 0xab8);
    int target = data[index % tips->count].order % validCount;
    for (int i = 0; i < tips->count; ++i)
        if (valid(data[i]) && target-- == 0)
            return &data[i];
    return nullptr;
}

// @func 0x0040e750
Unk_NetTipFrame* sub_040e750(Unk_NetTip** out)
{
    static int last = -0x40000000;
    int now = g_156a480->field_130;
    if (int(uint32_t(now) - last) >= 601)
        g_15dd9a8 = now;
    last = now;
    auto* tip = GetValidNetTip(g_15dd9b8);
    if (out)
        *out = tip;
    if (!tip)
        return nullptr;
    auto* frames = tip->frames;
    float duration = frames->data[g_15dd9bc % frames->count].duration;
    if (duration < 3.0f)
        duration = 3.0f;
    if ((now - g_15dd9a8) / 300.0f > duration) {
        int frame = g_15dd9bc + 1;
        int index = g_15dd9b8;
        if (frame >= frames->count) {
            frame = 0;
            ++index;
        }
        auto* next = GetValidNetTip(index);
        int skip = int(((now - g_15dd9a8) / 300.0f - duration) / 5.0f);
        for (int i = 0; i < skip && i < 10; ++i) {
            if (++frame >= next->frames->count) {
                frame = 0;
                next = GetValidNetTip(++index);
            }
        }
        if (next && g_16e6300.sub_0994640(next->frames->data[frame % next->frames->count].image)) {
            g_15dd9bc = frame;
            g_15dd9b8 = index;
            g_15dd9a8 = now;
        }
    }
    // The original uses the initial tip even after updating the selected frame.
    return &tip->frames->data[g_15dd9bc % tip->frames->count];
}

static void MenuFriendIcon(Unk_NetMenuEvent* e, int kind, const void* icon, int state = 0)
{
    e->params = {uint32_t(kind), 0, {0, 0, state, 0}, 0, -1, 0, -1, 1};
    __builtin_memcpy(e->params.m_08, &icon, sizeof(icon));
}

// [V 0x40dc17, 0x40e258] Original cache-key format for the legacy friend list.
static Unk_TextureMap* MenuSocialIcon(uint64_t id, const char* token, bool self = false)
{
    char path[512];
    if (self)
        snprintf(path, sizeof(path), "https://graph.facebook.com/me/picture?type=square&access_token=%s", token);
    else
        snprintf(path, sizeof(path), "https://graph.facebook.com/%lld/picture?type=square&access_token=%s",
                 (long long)id, token);
    return g_16e6300.sub_0993ff0(path);
}

static void MenuFriendStatus(Unk_NetMenuEvent* e, const void* entry)
{
    int status = sub_0c0d940(entry);
    if (sub_0c0d570(entry)) status = 2;
    MenuFriendIcon(e, 37, nullptr, status);
}

// @func 0x0040dff0
void sub_040dff0(Unk_NetMenuEvent* e)
{
    sub_0317300(g_158d680);
    auto* list = (uint8_t*)&g_1a92210;
    auto* thread = (const Unk_Thread*)(list + 0xd0);
    auto count = [&]() { return sub_0c82090(thread) ? 0 : *(int*)list; };
    int total = count();
    total += g_16e45e0.sub_098c280();
    switch (e->event) {
    case 1: e->text = ""; return;
    case 5: e->value = g_15dd9a4; return;
    case 6: e->value = total > 0 ? total - 1 : 0; return;
    case 8: e->value = 1; return;
    case 9: sub_0c0ccb0(list); return;
    case 10: g_15dd9a4 = int(e->value); return;
    }
    if (total <= 0) return;
    int i = int(e->value);
    uint8_t* entry = nullptr;
    if (!sub_0c82090(thread) && i >= 0 && uint32_t(i) < *(uint32_t*)list)
        entry = *(uint8_t**)(list + 8) + i * 0x250;
    Unk_FacebookFriend* other = nullptr;
    if (i >= count())
        other = g_16e45e0.sub_098b030(i - count());

    if (entry) {
        if (e->event == 8) {
            e->value = 1;
        } else if (e->event == 2 && !e->m_5c) {
            e->text = (const char*)entry + 1;
            auto id = StringToStringId(e->text, true);
            if (auto* match = g_16e45e0.sub_098c1b0(id))
                e->text = sub_031e190("|FB| %s", match->m_name);
        } else if (e->event == 4 && e->m_58 == 0xf5a294f3) {
            auto* token = g_16e45e0.sub_098bcf0();
            uint64_t id = *(uint64_t*)(entry + 0x1c8);
            if (!sub_0c0d940(entry)) {
                MenuFriendIcon(e, 37, nullptr);
            } else if (token && id) {
                auto* icon = MenuSocialIcon(id, token);
                MenuFriendIcon(e, icon ? 3 : 20, icon);
            } else if (entry[0x59]) {
                auto* icon = g_16e6300.sub_0993bf0((const char*)entry + 0x59);
                MenuFriendIcon(e, icon ? 3 : 20, icon);
            } else {
                MenuFriendStatus(e, entry);
            }
        }
    } else if (other) {
        if (e->event == 2) {
            switch (e->m_5c) {
            case 0: e->text = other->m_name; break;
            case 1: e->text = sub_0be50f0(&g_1a89460, other->field_10 ? 0x51663192 : 0x6ea711d6); break;
            case 2: if (other->m_pNpId) e->text = (const char*)other->GetNpId(); break;
            }
        } else if (e->event == 4) {
            if (e->m_58 == 0xf5a294f3) {
                auto* icon = MenuSocialIcon(other->m_id, g_16e45e0.sub_098bcf0());
                MenuFriendIcon(e, icon ? 3 : 0, icon);
            } else if (auto* friendEntry = sub_0c0d7f0(list, &g_16e45e0, other->m_id)) {
                MenuFriendStatus(e, friendEntry);
            }
        }
    }
}

static void MenuPartyIcon(Unk_NetMenuEvent* e, Unk_NetSessionMember* member, int variant)
{
    if (!e->m_58) {
        auto* connection = g_1524840->vf_48(member->field_f0);
        if (!connection) return;
        uint32_t id;
        if (connection->vf_60()->sub_09a3bf0()) {
            id = 0xc344a862;
        } else {
            if (!(connection->vf_60()->field_10 >= 1) || connection->vf_60()->sub_09a3bd0()) return;
            id = 0xb555d486;
        }
        auto tex = sub_0af54e0(id, 1);
        e->params = {5, 0, {0, 0, 0, int(tex.m_words[0])}, tex.m_words[1], int(tex.m_index), 0, -1, 1};
    } else if (e->m_58 == 0xf5a294f3) {
        const char* token = g_16e45e0.sub_098bcf0();
        auto* match = token ? g_16e45e0.sub_098c1b0(StringToStringId((const char*)member, true)) : nullptr;
        bool self = !member->field_e4 || g_151c030.sub_09a0490(member->field_e8);
        if ((token && self) || match) {
            auto* icon = MenuSocialIcon(self ? 0 : match->m_id, token, self);
            MenuFriendIcon(e, icon ? 3 : 20, icon);
        } else if (auto* data = g_151c030.sub_09a1020((const char*)member)) {
            MenuFriendIcon(e, 44, nullptr, *(const int*)(data + 0x10 + variant * 4));
        }
    }
}

// @func 0x0040d550
void sub_040d550(Unk_NetMenuEvent* e)
{
    if (sub_0418450(g_15dee08)) {
        sub_040ce30(e);
        return;
    }
    if (e->event == 9) {
        g_151c030.sub_09a0cf0(&g_15dd5a8, true);
        g_15dd918 = 0;
        for (uint32_t i = 0; i < g_15dd5a8.m_count; ++i) {
            g_15dd920[i].index = i;
            g_15dd920[i].flag = 0;
        }
        g_15dd918 = g_15dd5a8.m_count;
        return;
    }
    sub_0317300(g_158d680);
    uint64_t now;
    sub_09a2760(&now);
    auto* session = (uint8_t*)&g_151c030;
    float elapsed = float(now - *(uint64_t*)(session + 0x1b70)) / 1000000.0f;
    bool notice = session[0x1b2d] && elapsed >= 0 && elapsed < 2;
    int count = g_15dd918;
    switch (e->event) {
    case 1: e->text = ""; return;
    case 5: e->value = g_15dd9a0; return;
    case 6: e->value = uint32_t(count - 1) + int64_t(notice); return;
    case 8: e->value = 1; return;
    case 10: g_15dd9a0 = int(e->value); return;
    case 22: e->value = !e->m_50; break;
    }
    int index = e->event == 23 ? e->m_64 : int(e->value);
    int variant = 0;
    Unk_NetSessionMember* member = nullptr;
    if (index < count) {
        variant = g_15dd920[index].flag;
        member = g_15dd5a8.m_members[g_15dd920[index].index];
    }
    notice = notice && index == count;
    if (!notice && !member) return;
    auto age = [&]() { return float(now - member->field_d8) / 1000000.0f; };
    auto recent = [&](float t) {
        bool local = g_151c030.sub_09a0490(member->field_e8);
        return t < 2 && t >= 0 && !local;
    };
    switch (e->event) {
    case 2: {
        auto* data = member ? g_151c030.sub_09a1020((const char*)member) : nullptr;
        if (e->m_5c) return;
        if (index == count) {
            e->text = sub_031e190("|@Cffff0000|%s %s", (const char*)session + 0x1b2d,
                                  sub_0be50f0(&g_1a89460, 0x8bc23a69));
            return;
        }
        const char* name = member->sub_09a1fd0(variant, (const char*)data);
        char formatted[128];
        if ((int)e->m_50 >= 8) {
            sub_03f3fb0(g_15d5d40, formatted, sizeof(formatted), name, data);
            name = formatted;
        }
        auto* token = g_16e45e0.sub_098bcf0();
        auto* match = token ? g_16e45e0.sub_098c1b0(StringToStringId((const char*)member, true)) : nullptr;
        bool local = g_151c030.sub_09a0490(member->field_e8);
        if (g_16e45e0.m_myName[0] && local && token) name = g_16e45e0.m_myName;
        else if (token && match) name = match->m_name;
        if (recent(age())) {
            char joined[128];
            snprintf(joined, sizeof(joined), "|@Cff00ff00|%s %s", name, sub_0be50f0(&g_1a89460, 0x99229157));
            name = sub_031e190("%s", joined);
        }
        // The original can retain a pointer to the stack buffer here.
        // Keep those bytes in the menu formatter while the caller draws.
        e->text = name == formatted ? sub_031e190("%s", name) : name;
        break;
    }
    case 4:
        if (index != count && !recent(age())) MenuPartyIcon(e, member, variant);
        break;
    case 11:
        if (!e->m_54) e->m_40 = 1;
        else if (member && e->m_54 == 1 && member->field_f0 != -1)
            e->m_40 = g_1524840->vf_30(member->field_f0);
        break;
    case 21: {
        if (e->m_60 != 2) break;
        if (notice) {
            e->m_44 = sub_040d430(0xffffffff, 0xff000000, elapsed * 0.5f);
            break;
        }
        if (!member) break;
        if (Unk_NetInfo4a8() != 2) {
            e->value = 0;
            e->text = "";
        } else if (auto* data = g_151c030.sub_09a1020((const char*)member)) {
            int team = data[9];
            if (!team) e->m_44 = 0x80000000;
            else {
                auto* own = g_151c030.sub_09a02c0();
                g_151c030.sub_09a1020((const char*)own);
                uint8_t saved = g_159b218[0x34c];
                g_159b218[0x34c] = 0;
                e->m_44 = 0x80000000 | (GetTeamInfo(g_15d5d40, team - 1, 0, true).m_04 & 0xffffff);
                g_159b218[0x34c] = saved;
            }
        }
        float t = age();
        if (recent(t)) e->m_44 = sub_040d430(0xffffffff, e->m_44, t * 0.5f);
        break;
    }
    case 23: sub_040d260(member, true); break;
    }
}

// [V] Every icon callback preserves +0x04 and resets the two index words.
static void netMenuImage(Unk_031cd10Params& p, Unk_TextureMap* texture, int fallback = 0)
{
    p.m_00 = texture ? 3 : fallback;
    memcpy(p.m_08, &texture, sizeof(texture));
    p.m_08[2] = p.m_08[3] = 0;
    p.m_18 = p.m_20 = 0;
    p.m_1c = p.m_24 = -1;
    p.m_28 = 1.0f;
}

// @func 0x0040e580
Unk_031cd10Params GetFriendIconImage(const void* pFriend)
{
    RECON_ASSERT(pFriend, "pFriend",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu.cpp",
                 "GetFriendIconImage", 0x9ee);
    bool pending = false;
    auto* texture = GetFriendIconTexture(pFriend, &pending);
    Unk_031cd10Params image;
    netMenuImage(image, texture, pending ? 0x14 : 0);
    return image;
}

static int netStoryIndex(Unk_NetMenuEvent* e)
{
    if (e->m_98 != 2)
        return 0;
    return nmField<int>(sub_03a6f50(g_15c1f80), 0x1adc) + 1;
}

static void stampNetStory(int index)
{
    sub_0a750c0(&nmField<int>(g_159b218, 0x104 + 4 * index), 0.0f);
}

static bool finishNetMenuFade()
{
    if (sub_0309370(g_158d680) && nmField<float>(sub_0309370(g_158d680), 0x100) < 1.0f) {
        nmField<float>(sub_0309370(g_158d680), 0x100) = 1.0f;
        return true;
    }
    return false;
}

// @func 0x0040f190
void sub_040f190(Unk_NetMenuEvent* e)
{
    int index = netStoryIndex(e);
    switch (e->event) {
    case 4:
        if (auto* next = sub_0399690(g_159b218, index))
            g_16e6300.sub_0994640(next->image);
        if (auto* current = GetCurrentStory(g_159b218, index))
            netMenuImage(e->params, g_16e6300.sub_0994640(current->image));
        break;
    case 11:
        if (!e->m_54)
            e->m_40 = 1;
        break;
    case 23:
        if (sub_0317300(g_158d680) == 0xc0eddcb5) {
            if (!finishNetMenuFade())
                sub_03b6540(1);
        } else if (sub_0317300(g_158d680) == 0xa88d17a4) {
            if (!finishNetMenuFade())
                sub_030e8b0(g_158d680, 0xa5ce317d, 0, 0);
        } else if (g_159b218[0x2b4 + index] && sub_0317300(g_158d680) == 0xdc2b9885) {
            sub_03b7f30(1);
        }
        stampNetStory(index);
        break;
    }
}

static void netClanText(Unk_NetMenuEvent* e, uint32_t key)
{
    char buf[1024];
    sub_039c960(g_159b218, buf, sizeof(buf), key);
    e->text = sub_031e190("%s", buf);
}

// @func 0x0040f380
void sub_040f380(Unk_NetMenuEvent* e)
{
    int index = netStoryIndex(e);
    if (e->event == 1) {
        if (auto* current = GetCurrentStory(g_159b218, index))
            netClanText(e, current->text);
    } else if (e->event == 23) {
        stampNetStory(index);
    }
}

// @func 0x0040f440
void sub_040f440(Unk_NetMenuEvent* e)
{
    uint32_t labels[] = {0x6a022a4b, 0x6ec337fc};
    uint32_t descriptions[] = {0x6f24e29f, 0x6be5ff28};
    switch (e->event) {
    case 1: e->text = sub_0be50f0(&g_1a89460, labels[g_15dd9c8]); break;
    case 2: e->text = sub_0be50f0(&g_1a89460, descriptions[g_15dd9c8]); break;
    case 4: netMenuImage(e->params, g_16e6300.sub_0994640(g_14b2530[e->value])); break;
    case 5: e->value = g_15dd9c8; break;
    case 6: case 8: e->value = 1; break;
    case 10: g_15dd9c8 = int(e->value); break;
    case 23: {
        int selected = g_15dd9c8;
        nmField<int>(sub_03a6f50(g_15c1f80), 0x1adc) = selected;
        sub_0394d90(g_159b218, 0);
        if (sub_03c1860())
            sub_03b6540(1);
        else
            sub_03b7f30(1);
        break;
    }
    }
}

// @func 0x0040f590
void sub_040f590(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        e->text = sub_0be50f0(&g_1a89460, 0x9cf5354f);
    } else if (e->event == 4) {
        auto ref = sub_0af54e0(0xcbe5f247, 1);
        netMenuTexture(e->params, ref);
    } else if (e->event == 21 && e->m_60 == 3) {
        e->m_44 = 0xff00bfff;
    }
}

// @func 0x0040f620
void sub_040f620(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 4:
        netMenuImage(e->params, g_16e6300.sub_0994640(
            e->m_98 == 1 ? "clan/tutorial-supplies-2" : "clan/tutorial-supplies-1"));
        break;
    case 11:
        if (e->m_98 == 1 && !e->m_54)
            e->m_40 = 1;
        break;
    case 23:
        if (sub_0317300(g_158d680) == 0xa5ce317d)
            sub_030fcc0(g_158d680, false);
        else
            sub_03b7f30(1);
        break;
    }
}

// @func 0x0040e450
Unk_TextureMap* GetFriendIconTexture(const void* pFriend, bool* pending)
{
    *pending = false;
    RECON_ASSERT(pFriend, "pFriend",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu.cpp",
                 "GetFriendIconTexture", 0x9c5);
    auto* entry = static_cast<const char*>(pFriend);
    const char* token = g_16e45e0.sub_098bcf0();
    Unk_TextureMap* texture;
    uint64_t id = 0;
    if (token)
        memcpy(&id, entry + 0x1c8, sizeof(id));
    if (id) {
        texture = MenuSocialIcon(id, token);
    } else if (entry[0x59]) {
        texture = g_16e6300.sub_0993bf0(entry + 0x59);
    } else {
        uint32_t key = sub_0c0d570(pFriend) ? 0x6f8a76d6 : 0xff48ddb5;
        auto* set = static_cast<Unk_TextureCollectionSet*>(sub_0af6920(sub_0af54e0(key, 0)));
        if (set && GetNumTexturesByIndex(set, 0))
            GetTextureByIndex(set, 0, 0);
        // [V 0x40e560] RBX is cleared before the lookup and used as the return value.
        return nullptr;
    }
    *pending = texture == nullptr;
    return texture;
}

// @func 0x0040f700
void sub_040f700(Unk_NetMenuEvent* e)
{
    if (e->event == 4) {
        netMenuImage(e->params, nullptr, 0x33);
        e->params.m_08[2] = e->m_98;
        return;
    }
    if (e->event != 11)
        return;

    auto score = [&](int type, float scale) {
        return sub_0399790(g_159b218, type, e->m_98, scale);
    };
    auto projected = [&](int type) {
        float base = nmField<int>(g_159b218, 0x18 + 4 * type);
        return base + sub_03999a0(g_159b218, type, e->m_98, -1.0f);
    };
    float result;
    switch (e->m_54) {
    case 0x9ccd8cc4: result = sub_0398a00(g_159b218, e->m_98); break;
    case 0xc70b43c3: result = sub_0398810(g_159b218, e->m_98); break;
    case 0xd30ac39d: result = sub_0398910(g_159b218, e->m_98); break;
    case 0x2db91bf3:
        result = sub_0398a00(g_159b218, e->m_98);
        result += sub_0398810(g_159b218, e->m_98);
        result += sub_0398910(g_159b218, e->m_98);
        break;
    case 0xac86963a: result = score(0, nmField<float>(g_159b218, 0x2c0)); break;
    case 0xdb45d0c3: result = score(4, nmField<float>(g_159b218, 0x2c0)); break;
    case 0x42f29dd2: result = score(1, -1.0f); break;
    case 0x1ab05900: result = score(2, -1.0f); break;
    case 0xa1c9f69d: result = score(3, -1.0f); break;
    case 0x6c9b8a98: result = projected(1); break;
    case 0xd7f27701: result = projected(2); break;
    case 0x7a5a38b9: result = projected(3); break;
    case 0xa37abd74: e->m_40 = int(score(4, 1.0f)); return;
    case 0xe4e3f13d:
        e->m_40 = nmField<uint32_t>(g_159b218, 4) - nmField<uint32_t>(g_159b218, 0x18);
        return;
    default: return;
    }
    float lower = floorf(result);
    e->m_40 = int(result - lower < 0.5f ? lower : __builtin_ceilf(result));
}

// @func 0x0040fb20
void sub_040fb20(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 4:
        if (auto* entry = sub_039ba10(g_159b218))
            netMenuImage(e->params, g_16e6300.sub_0994640(nmField<const char*>(entry, 8)));
        break;
    case 11:
        if (!e->m_54 && (sub_0317300(g_158d680) == 0x507d368b || sub_0317300(g_158d680) == 0xb8c6db1c))
            e->m_40 = 1;
        break;
    case 23:
        if (!finishNetMenuFade())
            sub_03b6540(1);
        break;
    }
}

// @func 0x0040fc30
void sub_040fc30(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* entry = sub_039ba10(g_159b218)) {
            netClanText(e, nmField<uint32_t>(entry, 0x10));
        }
    }
}

// @func 0x0040fca0
void sub_040fca0(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* entry = sub_039ba10(g_159b218)) {
            netClanText(e, nmField<uint32_t>(entry, 0));
        }
    }
}

// @func 0x0040fd10
void sub_040fd10(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* entry = sub_039ba10(g_159b218)) {
            netClanText(e, nmField<uint32_t>(entry, 0x14));
        }
    }
}

// @func 0x0040fd80
void sub_040fd80(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* entry = sub_039ba10(g_159b218)) {
            uint32_t index = nmField<uint32_t>(g_159b218, 0x120);
            netClanText(e, index <= 3 ? nmField<uint32_t>(entry, 0x30 + index * 4) : 0);
        }
    }
}

// @func 0x0040fe20
void sub_040fe20(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* entry = sub_039ba10(g_159b218)) {
            netClanText(e, nmField<uint32_t>(entry, 0x18));
        }
    }
}

uint32_t sub_032c590(uint32_t low, uint32_t high);
int sub_03e32c0(void* mgr, int level);
int sub_03e3430(void* mgr, int index);
void* sub_0411ee0(Unk_NetHelper_14b2980*) __asm__("_ZN21Unk_NetHelper_14b298011sub_0411ee0Ev");
uint32_t sub_03e8170(void* mgr, int player, uint32_t kind);
void* GetPart(void* mgr, uint32_t index, int group, int slot, int choice, int flag);
int sub_0996180(Unk_1520b80* self, int index, void* out);
void* sub_039bbb0(void* mgr);
extern int g_15d1a28, g_15dd914;

struct Unk_040c7b0
{
    const char* prefix;
    uint32_t m_08, label, action;
    bool m_14;
};
extern const Unk_040c7b0* const g_14b2540[][6];

static void nmTexture(Unk_031cd10Params& params, uint32_t id)
{
    auto tex = sub_0af54e0(id, 1);
    nmImage(params, 5);
    params.m_08[3] = tex.m_words[0];
    params.m_18 = tex.m_words[1];
    params.m_1c = tex.m_index;
}

// @func 0x0040bc00
void sub_040bc00(Unk_NetMenuEvent* e)
{
    int player = nmField<int>(g_158d680, 0x2890);
    if (e->event == 11) {
        if (e->m_54 != 0xdaf38e1e && e->m_54 != 0x4c4594db) return;
        int level = sub_03e3300(g_15d1a00, player);
        int start = sub_03e32c0(g_15d1a00, level);
        if (e->m_54 == 0xdaf38e1e) {
            e->m_40 = uint32_t(sub_03e3430(g_15d1a00, player)) < uint32_t(start);
        } else {
            int end = sub_03e32c0(g_15d1a00, level + 1);
            int delta = sub_03e3430(g_15d1a00, player) - start;
            e->m_40 = delta < 0 ? 0 : (100 * delta) / (end - start);
        }
        return;
    }
    if (e->event == 4) {
        if (e->m_58 == 0x4a392028) {
            nmImage(e->params, 3);
            auto ptr = g_1598730 + 0x58;
            __builtin_memcpy(e->params.m_08, &ptr, sizeof(ptr));
        } else if (e->m_58 == 0xd7340b28) {
            int sum = nmField<int>(sub_03a6f50(g_15c1f80), 0x1e34);
            sum += nmField<int>(sub_03a6f50(g_15c1f80), 0x1e38);
            sum += nmField<int>(sub_03a6f50(g_15c1f80), 0x1e5c);
            auto value = sub_032c590(sum / 7, nmField<int>(sub_03a6f50(g_15c1f80), 0x1e44));
            nmImage(e->params, 44);
            e->params.m_08[2] = value;
        }
        return;
    }
    if (e->event != 2 || e->m_5c) return;
    auto stat = [&](int offset) {
        auto record = static_cast<uint8_t*>(g_15c1f80) + uint32_t(player)*0xf170;
        return nmField<int>(sub_03a6f50(record), offset);
    };
    auto threshold = [&](int delta) { return sub_03e32c0(g_15d1a00, sub_03e3300(g_15d1a00, player) + delta); };
    auto number = [&](int value, const char* format) {
        char text[64];
        sub_031e340(text, sizeof(text), value);
        e->text = sub_031e190(format, text);
    };
    switch (e->value) {
    case 0x05134917: number(threshold(1), "%s"); break;
    case 0x1b489fcc: number(sub_03e3430(g_15d1a00, player), "%s"); break;
    case 0x2a31a0a7: number(stat(0x32c), "%s"); break;
    case 0x38ece8ef: number(threshold(0), "|@Cff7cce96|%s"); break;
    case 0x71c3e153: number(stat(0x31c), "%s"); break;
    case 0x86cb1dd2: number(stat(0x314), "%s"); break;
    case 0x9692d4fb: number(sub_03e3430(g_15d1a00, player), "$%s"); break;
    case 0xa8c8a69c: e->text = ""; break;
    case 0xb2f5351b: {
        int max = threshold(1);
        char left[64], right[64];
        sub_031e340(left, sizeof(left), sub_03e3430(g_15d1a00, player));
        sub_031e340(right, sizeof(right), max);
        e->text = sub_031e190("%s/%s", left, right);
        break;
    }
    default: {
        int badge = stat(0x654);
        char tag[8] = {char(badge)};
        auto name = player ? static_cast<const char*>(sub_0411ee0(&g_1520050)) : reinterpret_cast<const char*>(g_15dee08 + 0x38);
        e->text = badge ? sub_031e190("[%s] %s", tag, name) : name;
        break;
    }
    }
}

// @func 0x0040c7b0
const Unk_040c7b0* sub_040c7b0(int index, uint32_t group)
{
    auto item = g_14b2540[group][index];
    if (!item) return nullptr;
    auto check = Unk_NetVSlot<bool(*)(void*)>(g_156a488, 0x20);
    if (check(g_156a488) && !item->m_14) return nullptr;
    if (group == 12) {
        alignas(8) uint8_t data[0x30];
        if (sub_0996180(&g_1520b80, g_15dd9f0, data)) return nullptr;
        auto name = nmField<const char*>(data, 0x18);
        if (!name || strlen(name) <= 1) return nullptr;
    } else if (group == 13) {
        int id = nmField<int>(sub_04057e0(), 0xc);
        if (id == nmField<int>(sub_03a6f50(g_15c1f80), 0x2fc) || !nmField<uint8_t>(g_156a488, 0x2e3d)) return nullptr;
    }
    if (item->label == 0xa9ac1ac2 && !nmField<int>(g_15c3b60, 0x3f78)) return nullptr;
    if (item->label == 0x3ba9c1d1) {
        uint32_t kind = nmField<uint32_t>(g_15d38c0, 0x2304);
        auto selected = sub_03e8170(g_15d38c0, nmField<int>(g_158d680, 0x2890), kind);
        uint8_t state[0x28];
        sub_03e8200(state, g_15d38c0, selected, kind);
        void* part = GetPart(g_15d38c0, selected, state[1], g_15d1a28 - 2, state[g_15d1a28], 0);
        if (!part || !nmField<int>(part, 0x3c)) return nullptr;
        if (!sub_0406250(g_15dd3b0, nmField<int>(g_158d680, 0x2890), nmField<uint32_t>(part, 0), 0)) return nullptr;
    }
    return item;
}

// @func 0x0040c2a0
void sub_040c2a0(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: {
        uint32_t id = e->m_98;
        switch (id) {
        case 0: break;
        case 0xda03f575: {
            auto entry = sub_039bbb0(g_159b218);
            if (!entry) return;
            auto label = sub_0be50f0(&g_1a89460, nmField<uint32_t>(entry, 4));
            e->text = sub_031e190("%s %s", label, sub_0be50f0(&g_1a89460, 0x4a0d5edc));
            break;
        }
        case 0x04333f76: {
            auto& count = nmField<int>(g_15dee08, 0x138);
            if (count < 2) e->text = sub_0be50f0(&g_1a89460, id);
            else {
                auto text = sub_0be50f0(&g_1a89460, 0x95d26cce);
                e->text = count == 2 ? sub_040c0f0(text) : text;
            }
            break;
        }
        case 0xf75b3a65: {
            int days = nmField<int>(sub_03a6f50(g_15c1f80), 0x1ad4);
            char text[128];
            sub_0be5380(&g_1a89460, text, sizeof(text), 0xfe5d1faf, days / 7 + 1, days % 7 + 1);
            e->text = nmField<int>(g_15dee08, 0x138) == 2 ? sub_040c0f0(text) : sub_031e190("%s", text);
            break;
        }
        case 0x60fd836a: case 0x7028a1ec: case 0x82e01207: case 0x914e3a2f:
        case 0xa6c16b99: case 0x45d9c8d1: case 0xff5990d0: case 0x7a99e3d8:
        case 0x7da0edbf: case 0xe8c06eb2:
            e->text = sub_040c0f0(sub_0be50f0(&g_1a89460, id));
            break;
        default: e->text = sub_0be50f0(&g_1a89460, id); break;
        }
        break;
    }
    case 2: {
        if (e->m_5c) return;
        auto item = sub_040c7b0(e->value, e->m_50);
        if (!item) return;
        if (item->action == 0x8ae4d8af && g_16e45e0.sub_098bcf0()) {
            e->text = sub_031e190("|T|%s", sub_0be50f0(&g_1a89460, 0xa9017b5a));
            return;
        }
        uint32_t label = item->label;
        if (label == 0x5ba2fdfb || label == 0x8994a031) {
            static const uint32_t ids[] = {0x24f1ee2b, 0xe85ff0f3, 0x715ec11b, 0xd820e47b};
            unsigned i = nmField<uint32_t>(g_15debb0, 0xc0);
            if (i < 4) label = ids[(i + (label == 0x5ba2fdfb ? 2 : 0)) & 3];
        }
        e->text = sub_031e190("%s%s", item->prefix, sub_0be50f0(&g_1a89460, label));
        if (item->prefix[0] && item->prefix[1] == 'X' && nmField<uint8_t>(g_156a488, 0x31d0))
            e->text = sub_031e190("|C|%s", sub_0be50f0(&g_1a89460, label));
        break;
    }
    case 4:
        if (e->m_58 != 0xe22838bd && e->m_50 <= 3 && e->m_50 != 1 && e->m_98 != 0x19491ce1)
            nmTexture(e->params, g_15dd580[nmField<uint32_t>(g_15dee08, 0x4a8)][1]);
        break;
    case 6: e->value = e->m_50 == 1 ? 2 : 3; break;
    case 11: {
        auto item = sub_040c7b0(e->value, e->m_50);
        if (item) e->m_40 = item->m_08;
        break;
    }
    case 20: {
        auto item = sub_040c7b0(e->value, e->m_50);
        if (!item) return;
        if (e->m_50 == 10 && (g_15d1a00[1] || sub_02f6c20(sub_0309370(g_158d680)) != 0xaabd52f3)) return;
        e->m_40 = item->action;
        break;
    }
    }
}

struct Unk_040ce30Row
{
    int kind;
    uint32_t pad_04;
    Unk_NpConnIface* connection;
    Unk_NetSessionMember* member;
    bool local, party;
    uint8_t index, pad_1b[0x15];
};

struct Unk_040ce30List
{
    Unk_040ce30Row rows[12];
    int count;
};
static_assert(offsetof(Unk_040ce30List, count) == 0x240, "network menu list");
extern Unk_040ce30List g_15c34f8;

// @func 0x0040ce30
void sub_040ce30(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: e->text = ""; return;
    case 5: e->value = g_15dd914; return;
    case 6: {
        int n = 0;
        while (n < g_15c34f8.count && n < 8 && g_15c34f8.rows[n].member) ++n;
        e->value = n ? n - 1 : 0;
        return;
    }
    case 8: e->value = 1; return;
    case 10: g_15dd914 = int(e->value); return;
    case 22: e->value = 1; break;
    }
    int index = e->event == 23 ? e->m_64 : int(e->value);
    if (index >= g_15c34f8.count) return;
    auto& row = g_15c34f8.rows[index];
    auto member = row.member;
    if (!member) return;
    if (e->event == 23 && row.kind == 2) {
        sub_040d260(member, row.party);
    } else if (e->event == 11 && !e->m_54) {
        e->m_40 = row.kind == 2;
    } else if (e->event == 2 && !e->m_5c) {
        if (row.kind == 0 || row.kind == 1) {
            e->text = sub_0be50f0(&g_1a89460, row.kind ? 0xa91680a8 : 0xc0759450);
        } else if (row.kind == 2) {
            auto data = (row.party ? g_151c030 : g_151dc30).sub_09a1020(member->field_00.data);
            auto name = member->sub_09a1fd0(row.index, reinterpret_cast<const char*>(data));
            char out[128];
            sub_03f3fb0(g_15d5d40, out, sizeof(out), name, data);
            e->text = sub_031e190("%s", out);
        }
    } else if (e->event == 4) {
        switch (e->m_58) {
        case 0:
            if (row.kind == 2 && row.connection) {
                auto p = row.connection;
                if (p->vf_60()->sub_09a3bf0()) nmTexture(e->params, 0xc344a862);
                else if (p->vf_60()->field_10 >= 1 && !p->vf_60()->sub_09a3bd0()) nmTexture(e->params, 0xb555d486);
            }
            break;
        case 2:
            if (!row.local) {
                int signal = g_1524840->vf_70(member->field_f0);
                nmImage(e->params, 34);
                e->params.m_08[2] = signal;
                int status = g_1524840->vf_30(member->field_f0);
                e->params.m_24 = status == 0 ? 0x800000ff : status == 1 ? 0x80ff0000 : status == 2 ? 0x8000ff00 : 0x80808080;
            }
            break;
        case 0xf5a294f3:
            if (row.kind == 0) nmImage(e->params, 20);
            else if (row.kind == 2) {
                auto data = (row.party ? g_151c030 : g_151dc30).sub_09a1020(member->field_00.data);
                if (data) {
                    nmImage(e->params, 44);
                    e->params.m_08[2] = reinterpret_cast<const int*>(data + 0x10)[row.index];
                }
            }
            break;
        }
    }
}

// @func 0x0040fe90
void sub_040fe90(Unk_NetMenuEvent* e)
{
    struct Entry { uint8_t pad[16]; uint32_t id; uint8_t tail[20]; };
    struct List { int count; const Entry* data; };
    auto* list = static_cast<const List*>(sub_0bc4d50(0x4360c988, 0x4240ef2e, nullptr));
    auto complete = [](uint32_t slot) {
        auto* player = static_cast<int*>(sub_03a6f50(g_15c1f80));
        return player[2 + (slot + 0x6fb)] >= 5;
    };
    switch (e->event) {
    case 11:
        if (e->m_54 == 0x05fc7ecf) {
            e->m_40 = 0;
            if (complete(e->value))
                e->m_40 = 1;
        }
        // fall through
    case 2:
        if (!e->m_5c) {
            auto* item = sub_039bb40(g_159b218, list->data[e->value].id);
            e->text = sub_0be50f0(&g_1a89460, *item);
            if (complete(e->value))
                e->text = sub_0be50f0(&g_1a89460, 0x4a0d5edc);
        }
        break;
    case 5: e->value = g_15dd9cc; break;
    case 6: e->value = int64_t(list->count) - 1; break;
    case 9: {
        auto key = list->data[g_15dd9cc].id;
        nmField<uint32_t>(sub_03a6f50(g_15c1f80), 0x1bc4) = key;
        sub_039b530(g_159b218, 0);
        break;
    }
    case 10: g_15dd9cc = int(e->value); break;
    case 23:
        if (complete(e->m_64)) {
            sub_030f3a0(9);
        } else {
            nmField<int>(sub_03a6f50(g_15c1f80), 0x1bd0) = 1;
            sub_03b6540(1);
        }
        break;
    }
}

static void netMenuRef(Unk_031cd10Params& p, uint64_t table, int index)
{
    netMenuImage(p, nullptr, 5);
    memcpy(reinterpret_cast<uint8_t*>(&p) + 0x14, &table, sizeof(table));
    p.m_1c = index;
}

// @func 0x00410050
void sub_0410050(Unk_NetMenuEvent* e)
{
    if (!g_159b218[0x2c4]) {
        memset(g_159b218 + 0x2c8, 0, 0x84);
        g_159b218[0x2c4] = 1;
    }
    int slots[4] = {};
    int count = 0;
    auto& limit = nmField<int>(g_159b218, 0x12c);
    auto* members = &nmField<int>(g_159b218, 0x130);
    auto& selected = nmField<int>(g_159b218, 0x2c8);
    auto* checked = &nmField<int>(g_159b218, 0x2cc);
    if (limit == 1 || limit == 2) {
        for (int i = 0; i < 3; ++i)
            if (sub_0396380(g_159b218, members[i]))
                slots[count++] = i;
    }
    switch (e->event) {
    case 2:
        if (!e->m_5c) {
            if (e->value == 3)
                e->text = sub_0be50f0(&g_1a89460, 0x9d39d946);
            else if (count == 3)
                e->text = sub_031e190("%s", GetClanMemberName(g_15c1f80, members[slots[e->value]]));
        }
        break;
    case 4:
        if (e->value != 3 && e->m_58 == 0xf5a294f3 && checked[slots[e->value]]) {
            auto ref = sub_0af54e0(0x479bd5d6, 1);
            netMenuRef(e->params, ref.m_table, ref.m_index);
        }
        break;
    case 5: e->value = g_15dd9d0; break;
    case 6: e->value = count > 2 ? 3 : 0; break;
    case 8: e->value = count > 2; break;
    case 10: g_15dd9d0 = int(e->value); break;
    case 11:
        if (e->m_54 == 0x8581a8d1)
            e->m_40 = 0;
        break;
    case 23:
        if (sub_0309370(g_158d680) && nmField<float>(sub_0309370(g_158d680), 0x100) < 1.0f)
            break;
        if (e->m_64 == 3) {
            sub_03170e0(g_158d680, 0xa0f9734a);
            g_15dd9d0 = 0;
        } else if (checked[slots[e->m_64]]) {
            checked[slots[e->m_64]] = 0;
            --selected;
        } else if (selected < limit) {
            checked[slots[e->m_64]] = 1;
            ++selected;
        }
        break;
    }
}

// @func 0x00410340
void sub_0410340(Unk_NetMenuEvent* e)
{
    if (e->event != 1)
        return;
    auto* entry = sub_039ba10(g_159b218);
    if (!entry)
        return;
    int count = 0;
    for (int i = 0; i < 3; ++i)
        count += sub_0396380(g_159b218, nmField<int>(g_159b218, 0x130 + 4*i));
    int limit = nmField<int>(g_159b218, 0x12c);
    char temp[256], text[256];
    if (count >= 3 && (limit == 1 || limit == 2)) {
        sub_0be5380(&g_1a89460, temp, sizeof(temp), nmField<uint32_t>(entry, 0x40), 3, limit);
    } else if (nmField<int>(g_159b218, 0x120)) {
        e->text = "";
        return;
    } else {
        auto key = nmField<uint32_t>(entry, 0x44);
        int score = GetCurrentEventResult(g_159b218, sub_039ba10(g_159b218), 0);
        sub_0be5380(&g_1a89460, temp, sizeof(temp), key, score, 0);
    }
    sub_039c990(g_159b218, text, sizeof(text), temp);
    e->text = sub_031e190("%s", text);
}

// @func 0x004104b0
void sub_04104b0(Unk_NetMenuEvent* e)
{
    if (e->event == 4) {
        auto* fallback = static_cast<const char* const*>(sub_0bc4d50(0xd87d886b, 0x4240ef2e, nullptr));
        auto* item = sub_039bad0(g_159b218);
        auto* image = item && sub_0398790(g_159b218) ? nmField<const char*>(item, 8) : fallback[3];
        netMenuImage(e->params, g_16e6300.sub_0994640(image));
    } else if (e->event == 11) {
        if (!e->m_54 && (sub_0317300(g_158d680) == 0x507d368b || sub_0317300(g_158d680) == 0xb8c6db1c))
            e->m_40 = 1;
    } else if (e->event == 23) {
        sub_03b6540(1);
    }
}

// @func 0x004105b0
void sub_04105b0(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        if (auto* item = sub_039bad0(g_159b218))
            netClanText(e, nmField<uint32_t>(item, 0x10));
    }
}

// @func 0x00410620
void sub_0410620(Unk_NetMenuEvent* e)
{
    auto* player = sub_03a6f50(g_15c1f80);
    int state;
    switch (e->event) {
    case 2: case 4:
        state = nmField<int>(player, 0x1bbc);
        if (e->event == 2 && state)
            e->text = "";
        if (e->m_58 != 0x1d63916f) {
            netMenuImage(e->params, g_16e6300.sub_0994640("clan/intro-world"));
        } else if (!state) {
            auto* list = sub_04036a0(g_15dd368, 7);
            auto key = list->ids[e->value == 0 ? 1 : e->value == 1 ? 3 : 7];
            auto icon = sub_0403820(g_15dd368, sub_04034a0(g_15dd368, key), 0);
            netMenuRef(e->params, reinterpret_cast<uintptr_t>(icon.m_pIcon), icon.m_index);
        }
        break;
    case 11:
        if (e->m_54 == 0xcd0d25f7)
            e->m_40 = 1;
        break;
    case 21:
        if (e->m_60 == 3)
            e->m_44 = 0xffffffff;
        break;
    }
}

// [V] xor eax,eax and ret. AL tested at 0x3b4c9f and 0x3bba14.
// @func 0x00410770
bool sub_0410770()
{
    return false;
}

// @func 0x00410780
void sub_0410780(const int32_t* result)
{
    if (*result == 0) {
        g_15dd9d4 = sub_0c0e6d0(g_1a926a8);
    } else if (*result == 3) {
        sub_0c0e7b0(g_1a926a8, true);
    } else if (*result == 6) {
        if (sub_0c0e7b0(g_1a926a8, false))
            g_15dd9d4 = false;
        if (!g_15dd9d4)
            sub_03095f0(g_158d680);
    }
}

static int g_15dd610;
extern uint64_t g_15c31c8;
void* sub_0c0d270(void* list, const Unk_NpId* id);
int sub_0c0d410(void* list, const Unk_NpId* id);
bool sub_0c0d8e0(const void* entry);
bool sub_0c0d950(const void* entry);

struct Unk_NetMenuPresence
{
    uint32_t m_00;
    uint8_t state, players, pad_06[2], m_08, pad_09[11];
    int16_t game;
    uint8_t pad_16[10];
    int64_t end;
};
static_assert(offsetof(Unk_NetMenuPresence, end) == 0x20, "presence timestamp");
const Unk_NetMenuPresence* sub_0c0d520(const void* entry);

static const char* nmPresenceTitle()
{
    auto config = sub_09b0ec0(g_1524a70.field_00);
    return sub_0be50f0(&g_1a89460, (nmField<uint8_t>(config, 0x1cc) & 8) ? 0x9370719d : 0x99defcb5);
}

static void nmPresenceTime(int64_t end)
{
    char time[128] = {};
    if (end) {
        int seconds = int(end) - int(sub_09a27e0(0));
        sub_0be54e0(&g_1a89460, time, sizeof(time), 0x93ac6446,
                    seconds < 0 ? 0 : seconds > 0x34bc0 ? 0x34bc0 : seconds, false);
    }
}

// @func 0x0040ab00
void sub_040ab00(Unk_NetMenuEvent* e)
{
    auto list = reinterpret_cast<uint8_t*>(&g_1a92210);
    auto thread = reinterpret_cast<const Unk_Thread*>(list + 0xd0);
    auto entryAt = [&](int index) -> char* {
        if (sub_0c82090(thread) || index < 0 || uint32_t(index) >= nmField<uint32_t>(list, 0)) return nullptr;
        return nmField<char*>(list, 8) + index * 0x250;
    };
    auto last = [&]() {
        int n = sub_0c82090(thread) ? 0 : nmField<int>(list, 0);
        return n > 0 ? n - 1 : 0;
    };
    auto clamp = [](int i, int max) { return i < 0 ? 0 : i > max ? max : i; };
    switch (e->event) {
    case 5: {
        int max = last();
        e->value = clamp(sub_0c0d410(list, &g_15c31a0), max);
        return;
    }
    case 6: e->value = last(); return;
    case 9: {
        sub_0c0ccb0(list);
        int i = sub_0c0d410(list, &g_15c31a0);
        if (i >= 0) g_15dd610 = i;
        int max = last();
        g_15dd610 = clamp(g_15dd610, max);
        if (auto entry = entryAt(g_15dd610)) memcpy(&g_15c31a0, entry + 1, sizeof(g_15c31a0));
        return;
    }
    case 10: {
        if (auto entry = entryAt(int(e->value))) memcpy(&g_15c31a0, entry + 1, sizeof(g_15c31a0));
        int max = last();
        g_15dd610 = clamp(sub_0c0d410(list, &g_15c31a0), max);
        return;
    }
    case 2: case 4: break;
    default: return;
    }
    char* entry = entryAt(int(e->value));
    if (!entry) return;
    if (e->event == 4) {
        switch (e->m_58) {
        case 0xf5a294f3: {
            int state = sub_0c0d940(entry);
            if (sub_0c0d570(entry)) state = 2;
            nmImage(e->params, 37);
            e->params.m_08[2] = state;
            break;
        }
        case 0:
            if (sub_0c0d950(entry)) {
                int status = sub_0c0d520(entry)->m_08;
                nmImage(e->params, 38);
                e->params.m_08[2] = status ? status : 1;
            } else if (sub_0c0d8e0(entry)) nmImage(e->params, 38);
            break;
        case 0x2138a9b2:
            if (auto icon = g_16e6300.sub_0993bf0(entry + 0x59)) netMenuImage(e->params, icon);
            break;
        }
        return;
    }
    if (!e->m_5c) {
        e->text = entry + 1;
        return;
    }
    if (e->m_5c != 3) return;
    if (!sub_0c0d950(entry)) {
        if (sub_0c0d8e0(entry)) {
            auto title = nmPresenceTitle();
            e->text = sub_031e190("|@H|%s\n|@N|\n%s", title, sub_0be50f0(&g_1a89460, 0x77f62775));
        } else if (sub_0c0d940(entry)) e->text = sub_0be50f0(&g_1a89460, 0x953825d0);
        return;
    }
    auto presence = sub_0c0d520(entry);
    if (!presence) return;
    char players[128];
    sub_0be5380(&g_1a89460, players, sizeof(players), 0xba8db526, presence->players, 0);
    uint32_t label;
    const char* format = "|@H|%s\n|@N|\n%s%s%s";
    switch (presence->state) {
    case 0: label = 0x84041d79; break;
    case 1: label = 0x98ebc5ed; break;
    case 2: {
        auto game = sub_03ee260(g_15d5d40);
        if (!game || !sub_03ee650(g_15d5d40, nmField<uint32_t>(game, 4))) return;
        nmPresenceTime(presence->end);
        label = 0xcf292b57;
        format = "|@H|%s\n|@N|\n%s%s%s\n";
        break;
    }
    default: return;
    }
    auto title = nmPresenceTitle();
    bool multiple = presence->players > 1;
    e->text = sub_031e190(format, title, multiple ? players : "", multiple ? "\n" : "", sub_0be50f0(&g_1a89460, label));
}

// @func 0x0040b1f0
void sub_040b1f0(Unk_NetMenuEvent* e)
{
    void* entry = sub_0c0d270(&g_1a92210, &g_15c31a0);
    Unk_FacebookFriend* other = nullptr;
    if (g_15c31c8) {
        other = g_16e45e0.sub_098c170(g_15c31c8);
        entry = sub_0c0d7f0(&g_1a92210, &g_16e45e0, g_15c31c8);
    }
    if (!entry) return;
    auto gameEntry = [&]() -> const uint32_t* {
        auto presence = sub_0c0d520(entry);
        return presence ? reinterpret_cast<const uint32_t*>(sub_03fb220(g_15d5d40, presence->game)) : nullptr;
    };
    switch (e->event) {
    case 1:
        e->text = other ? other->m_name : static_cast<char*>(entry) + 1;
        break;
    case 2: {
        if (e->value == 0) {
            if (sub_0c0d950(entry) || sub_0c0d8e0(entry)) e->text = nmPresenceTitle();
            else if (sub_0c0d940(entry)) e->text = sub_0be50f0(&g_1a89460, 0x953825d0);
            return;
        }
        if (e->value != 1 || !sub_0c0d950(entry)) return;
        auto presence = sub_0c0d520(entry);
        if (!presence) return;
        char players[128];
        sub_0be5380(&g_1a89460, players, sizeof(players), 0xba8db526, presence->players, 0);
        switch (presence->state) {
        case 0: e->text = sub_0be50f0(&g_1a89460, 0x84041d79); break;
        case 1: e->text = sub_0be50f0(&g_1a89460, 0x98ebc5ed); break;
        case 2: {
            auto game = gameEntry();
            if (!game) return;
            auto map = sub_03ee650(g_15d5d40, game[1]);
            if (!map) return;
            nmPresenceTime(presence->end);
            auto title = sub_0be50f0(&g_1a89460, map[1]);
            auto rules = sub_03fc230(g_15d5d40, game[3]);
            e->text = sub_031e190("- %s / %s", title, sub_0be50f0(&g_1a89460, nmField<uint32_t>(rules, 0)));
            break;
        }
        }
        break;
    }
    case 4: {
        auto game = gameEntry();
        switch (e->m_58) {
        case 0x0a071025:
            if (game) {
                nmImage(e->params, 39);
                e->params.m_08[2] = game[1];
            }
            break;
        case 0xb81e2263:
            if (other) {
                auto token = g_16e45e0.sub_098bcf0();
                if (token) netMenuImage(e->params, MenuSocialIcon(other->m_id, token));
            } else if (auto icon = g_16e6300.sub_0993bf0(static_cast<char*>(entry) + 0x59)) netMenuImage(e->params, icon);
            break;
        case 0x57135906:
            if (game) nmTexture(e->params, nmField<uint32_t>(sub_03fc230(g_15d5d40, game[3]), 8));
            break;
        }
        break;
    }
    case 9: sub_0c0ccb0(&g_1a92210); break;
    }
}

// @func 0x0040eb50
void sub_040eb50(Unk_NetMenuEvent* e)
{
    struct Choice { uint32_t label; int map, pack; uint8_t alternate; };
    struct List { int count; uint32_t id; const Choice* choices; };
    Unk_ScriptPointer ref = {nullptr, -1, uint32_t(e->m_98), nullptr};
    sub_002e8f0(&ref);
    auto* list = static_cast<const List*>(Unk_ScriptPointerGet(&ref));
    switch (e->event) {
    case 2:
        if (!e->m_5c)
            e->text = sub_0be50f0(&g_1a89460, list->choices[e->value].label);
        break;
    case 5: e->value = g_15dd9c0; break;
    case 6: e->value = int64_t(list->count) - 1; break;
    case 10: g_15dd9c0 = int(e->value); break;
    case 23: {
        sub_03e6ad0(&g_15d1a58, list->id);
        auto item = list->choices[e->m_64];
        if (item.alternate) {
            HandleControlClicked(g_158d680, 0x7d593924, 0);
            return;
        }
        sub_03bbcc0(g_15c3398, 0);
        if (item.pack) {
            uint32_t mask = 1u << ((uint32_t(item.pack) - 1) & 31);
            if (!(g_151c030.sub_09a1d20() & mask) && int(g_151c030.sub_09a0c60()) >= 2) {
                sub_0309890(g_158d680, 0x58d7fbb3, 0xc6467f2d, 0x13cabc15, 0, 0, 0xe1e040aa);
                return;
            }
            if (!(sub_03bbdf0(g_15c3398) & mask)) {
                if (int(g_151c030.sub_09a0c60()) > 1 || sub_03c1860())
                    return;
                char product[256];
                sprintf(product, "THELASTOFUSDLC0%d", item.pack);
                if (sub_03b42a0())
                    sub_0309890(g_158d680, 0x10ed00db, 0xc6467f2d, 0, 0, 0, 0);
                else if (!sub_09958b0(&g_1520b80, product, 0))
                    sub_030f5f0(g_158d680, 0x310c1d9f, sub_040ee00, nullptr);
                return;
            }
        }
        if (sub_03fb450(g_15d5d40, item.map)) {
            nmField<int>(g_15dee08, 0x4a8) = 1;
            nmField<int>(sub_03a6f50(g_15c1f80), 0x2f8) = item.map;
            HandleControlClicked(g_158d680, 0x70e80076, 0);
        }
        break;
    }
    }
}

static void netStoreEmpty()
{
    if (!nmField<uint8_t>(&g_1520b80, 2) || sub_0996170(&g_1520b80) || sub_03170c0(g_158d680))
        return;
    sub_030fcc0(g_158d680, false);
    sceNetCtlInit();
    int state;
    uint32_t reason = 0x88a082af;
    if (sceNetCtlGetState(&state) < 0 || state != 3) {
        sub_0309890(g_158d680, reason, 0xc6467f2d, 0, 0, 0, 0xe1e040aa);
        return;
    }
    if (!g_1524870->vf_38()) {
        sub_0309890(g_158d680, 0x61a3662e, 0xc6467f2d, 0, 0, 0, 0xe1e040aa);
        return;
    }
    uint32_t status = g_1524870->vf_50();
    if (!status) {
        sub_0317b20(g_158d680, 0xaf7b6806, sub_0410780, nullptr);
        return;
    }
    uint32_t index = status - 0x80550006;
    if (index <= 10) {
        if ((1u << index) & 0x53)
            reason = 0x61a3662e;
        else if ((1u << index) & 0x780)
            reason = 0x7c04a885;
        else if (index == 5)
            reason = 0x817e4e50;
    }
    sub_0309890(g_158d680, reason, 0xc6467f2d, 0, 0, 0, 0xe1e040aa);
    Unk_WebApiInvitation invitation;
    g_1a92110.sub_0c0a7c0(&invitation);
}

// @func 0x004107f0
void GetMenuInfo_PsnStoreUpgrade(Unk_NetMenuEvent* e)
{
    // [V] 0x996180 copies 48 bytes and tests the pointers at +8 and +16.
    struct Item {
        void* id;
        const char* m_productName;
        const char* image;
        void* m_18;
        const char* price;
        uint8_t m_28, m_29;
    } item;
    static_assert(sizeof(Item) == 48, "store item");
    if (g_15dee08[0x32]) {
        int value = *static_cast<const int*>(LookupPointer(0x9158bb1e));
        nmField<int>(sub_03a6f50(g_15c1f80), 0x1e64) = value;
    }
    switch (e->event) {
    case 10:
        g_15dd9d8 = int(e->value);
        g_15dd9f0 = int(e->value);
        // fall through
    case 2:
        if (sub_0996180(&g_1520b80, e->value, &item) || sub_03170c0(g_158d680))
            return;
        switch (e->m_5c) {
        case 0:
            RECON_ASSERT(uintptr_t(item.m_productName) != 1, "uintptr_t(item.m_productName) != 1",
                         "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-menu.cpp",
                         "GetMenuInfo_PsnStoreUpgrade", 0x1032);
            e->text = item.m_productName;
            break;
        case 1: e->text = ""; break;
        case 2:
            e->text = item.price ? sub_031e190("%s", item.price) : sub_0be50f0(&g_1a89460, 0xb23bf35b);
            break;
        }
        break;
    case 4:
        if (sub_0996180(&g_1520b80, e->value, &item) != -1 &&
            !sub_03170c0(g_158d680) && !e->m_58 && e->value >= 0) {
            auto* icon = item.image && *item.image ? g_16e6300.sub_0993c00(item.image, nullptr) : nullptr;
            netMenuImage(e->params, icon, 0x14);
        }
        break;
    case 5: e->value = g_15dd9d8; break;
    case 6: {
        int last = sub_0996170(&g_1520b80) - 1;
        e->value = last < 0 ? 0 : last;
        break;
    }
    case 9: netStoreEmpty(); break;
    case 11:
        if (e->m_54 == 0x3dcece4c)
            e->m_40 = sub_0996180(&g_1520b80, e->value, &item) || sub_03170c0(g_158d680) ? 0 : item.m_28;
        break;
    case 23:
        if (sub_0996180(&g_1520b80, e->m_64, &item) || sub_03170c0(g_158d680) ||
            int(g_151c030.sub_09a0c60()) > 1 || sub_03c1860())
            return;
        if (sub_03b42a0())
            sub_0309890(g_158d680, 0x10ed00db, 0xc6467f2d, 0, 0, 0, 0);
        else if (sub_09958b0(&g_1520b80, item.id, item.m_29) >= 0)
            sub_0317b20(g_158d680, 0xaf7b6806, sub_040ee00, nullptr);
        break;
    }
}

// @func 0x00410cb0
int sub_0410cb0()
{
    auto* page = sub_0309370(g_158d680);
    if (!page)
        return 5;
    auto* control = static_cast<Control*>(sub_02f63a0(page, sub_02f6c20(page)));
    if (!control || uint8_t(control->vf_68()))
        return 5;
    switch (control->m_id) {
    case 0xff29d9d9: return 2;
    case 0x0ab8827b: return 3;
    case 0x23b8e1fe: return 4;
    default: return 5;
    }
}

static uint32_t netRuleColor(int delay)
{
    float time = int(g_156a480->field_130 - delay - g_15dd9dc) / 300.0f;
    float alpha = time + time;
    alpha = alpha < 0 ? 0 : alpha > 1 ? 1 : alpha;
    return (uint32_t(alpha * 255.0f) << 24) | 0xffffff;
}

// @func 0x00410d30
void sub_0410d30(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        auto key = nmField<uint32_t>(sub_03fc230(g_15d5d40, sub_0410cb0()), 0);
        e->text = key ? sub_0be50f0(&g_1a89460, key) : "";
    } else if (e->event == 9) {
        int current = sub_0410cb0();
        if (current != g_151f83c) {
            g_151f83c = current;
            g_15dd9dc = g_156a480->field_130;
        }
    } else if (e->event == 21 && !e->m_60) {
        e->m_44 = netRuleColor(150);
    }
}

// @func 0x00410f60
void sub_0410f60(Unk_NetMenuEvent* e)
{
    switch (e->event) {
    case 1: e->text = g_15dda00; break;
    case 2: e->text = sub_0be50f0(&g_1a89460, 0xc6467f2d); break;
    case 5: e->value = g_15dd9e0; break;
    case 6: e->value = 0; break;
    case 10: g_15dd9e0 = int(e->value); break;
    case 20: e->m_40 = 0xfc5ba05d; break;
    }
}

// @func 0x00410fe0
void sub_0410fe0(Unk_NetMenuEvent* e)
{
    if (e->event == 1) {
        auto key = nmField<uint32_t>(sub_03fc230(g_15d5d40, sub_0410cb0()), 4);
        e->text = key ? sub_0be50f0(&g_1a89460, key) : "";
    } else if (e->event == 21 && !e->m_60) {
        e->m_44 = netRuleColor(240);
    }
}

// @func 0x00411150
uint32_t sub_0411150()
{
    return g_15ddb10[g_15dd9ec];
}

// @func 0x00411170
void sub_0411170()
{
    g_15dd560 = 0;
    g_15dd5a8.m_count = 0;
    g_15dd9a8 = g_15dd9dc = -0x40000000;
    const Unk_NetMenuPrompt prompts[] = {
        {"|SELECT|",   12, 0xa9ac1ac2, 0xf0f5c24e, true},
        {"|D-PAD-LR|", 11, 0x19ff1bd3, 0x95b1f3eb, true},
        {"|R1|",       10, 0x8994a031, 0x035e68ef, true},
        {"|L1|",       11, 0x5ba2fdfb, 0xd1683525, true},
        {"|S|",         8, 0x320a6fc8, 0x61f5718d, true},
        {"|S|",         8, 0x3ba9c1d1, 0x54f69976, true},
        {"|S|",         8, 0x2a8eff6b, 0x8d703d6c, true},
        {"|S|",         8, 0xe7aad40d, 0xa066d39b, true},
        {"|ENTER|",     5, 0x121aa97b, 0xdb648992, true},
        {"|ENTER|",     5, 0xe249384d, 0xdb648992, true},
        {"|ENTER|",     5, 0x3b0bd611, 0xdb648992, true},
        {"|T| ",        9, 0x00c41eb3, 0x9c451af1, true},
        {"|T| ",        9, 0x8c850436, 0xd9ff5698, true}
    };
    for (int i = 0; i < 13; ++i) {
        auto& dst = g_15dd7d8[i];
        dst.button = prompts[i].button;
        dst.index = prompts[i].index;
        dst.id = prompts[i].id;
        dst.label = prompts[i].label;
        dst.enabled = prompts[i].enabled;
    }
    const uint32_t ids[3][3] = {
        {0xbdb14168, 0xb530fe7b, 0x022b777d},
        {0x04333f76, 0xb530fe7b, 0x022b777d},
        {0x00d93d9d, 0x7e2c2757, 0xa7304dd3}
    };
    memcpy(g_15dd580, ids, sizeof(ids));
}
