// t1ps4/src/game/menu/menuhost.cpp, TU 380, 0x3082c0..0x31a9af, 147 functions.
// Path evidence: __FILE__ of AddControlClickedHandler at 0x317ea0. Agent: menu3.
// [V] +0x3a0 holds up to 150 pages, +0x878 the page stack with signed top at +0xd28.
// [V] The saved top at +0xf88 indexes parallel page and control ID arrays.
// UNRESOLVED: original host, event and callback types. Offsets denote observed accesses.

#include "unk/menu-click.h"
#include "unk/menu-host.h"
#include "unk/menu-data.h"
#include "unk/game-menu.h"
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/save.h"

#include "unk/movie.h"
#include "unk/script.h"
#include "unk/level.h"
#include "unk/gamelib-tasks.h"

#include "unk/game-player.h"
#include "unk/game-tasks.h"
#include "unk/menu-page.h"
#include "unk/sce-net.h"
#include "../../../shared/corelib/system/platform/thread-ps4.h"
#include <string.h>

#include "unk/sfx-process.h"
#include "unk/game-trophy.h"
#include "unk/text.h"

#include "unk/render.h"
#include "unk/ndlib-io.h"
#include <math.h>

#include <stdio.h>
#include "unk/ndlib-util.h"

#include "unk/game-hud.h"
#include "unk/ndlib-gui.h"
#include <stdlib.h>
#include "unk/game-chapters.h"

#define HOST_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/menuhost.cpp"

inline void* operator new(size_t, void* p) noexcept { return p; }

namespace {
template<class T> inline T& at(void* p, ptrdiff_t off)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + off);
}
template<class T> inline const T& at(const void* p, ptrdiff_t off)
{
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p) + off);
}
inline void* stacked(const void* host, ptrdiff_t i)
{
    return at<void*>(host, 0x878 + 8*i);
}
inline void* findPage(const void* host, uint32_t id)
{
    for (int i = 0; i < 150; ++i) {
        void* page = at<void*>(host, 0x3a0 + 8*i);
        if (!page || at<uint32_t>(page, 0x10) == id)
            return page;
    }
    return nullptr;
}

// INFERRED: callback signature follows the wait popup declaration in game-net.h.
using Callback = Unk_ControlClickedFn;
struct Handler {
    uint32_t id;
    Callback function;
    void* user;
};
static_assert(sizeof(Handler) == 0x18, "handler stride");

// Body of 0x30f5f0, which 0x30e590, 0x30ef70 and 0x317b20 hold inline.  The handler search is
// written out in each popup function: every copy asserts with its own function name and line.
inline bool showWaitPopup(void* host, uint32_t id, Callback fn, void* user)
{
    at<uint32_t>(at<void*>(host, 0x15a0), 8) = id;
    int& count = at<int>(host, 0x2268);
    Handler* handlers = &at<Handler>(host, 0x2270);
    // Q14: the index is declared first and the result chosen with a conditional (register order).
    ptrdiff_t i = 0;
    Handler* found = nullptr;
    for (; i < count; ++i) {
        Handler* h = handlers + i;
        found = h->id != 0x471007a1 ? found : h; // last matching entry wins
    }
    if (!found) {
        RECON_ASSERT(count < 65, "m_numPageEventHandlers < kMaxPageEventHandlers", HOST_FILE, "ShowWaitPopup", 0x11cc);
        // Original proceeds even when the trap returns without reducing count.
        found = &at<Handler>(host, 0x2270 + ptrdiff_t(count++)*0x18);
    }
    found->id = 0x471007a1;
    found->function = fn;
    found->user = user;
    return sub_030e8b0(host, 0x471007a1, 0, 0);
}

inline void transition(void* host, Unk_WindowContext& context, int state)
{
    RunState(host, &context, 3);
    at<int>(host, 8) = state;
    at<float>(host, 0xd2c) = 0.0f;
    at<float>(host, 0xd30) = 1.0f;
    RunState(host, &context, 0);
}
} // namespace

static inline void* defaultResult(void* out, int kind);

// @func 0x003082c0
void sub_03082c0(void* host)
{
    new (host) Unk_14f05d0;
    auto* p = static_cast<uint8_t*>(host);
    at<void**>(p, 0) = vt_14a7ff8 + 2;
    memset(p + 0x158, 0, 0x11);
    memset(p + 0x178, 0, 0x11);
    at<int>(p, 0xd38) = 0;
    at<int>(p, 0xd40) = 0;
    at<int>(p, 0xd5c) = 0;
    at<int>(p, 0x1608) = 0;
    at<uint32_t>(p, 0x160c) = 0x99ab57c2;
    at<int>(p, 0x1610) = 0;
    for (int i = 0; i < 4; ++i)
        defaultResult(p + 0x2ac0 + i*0x30, 0);
    at<int>(p, 0xd64) = 0;
    p[0xd78] = 0;
    p[0xd85] = 0;
    p[0xf85] = 0;
    at<int>(p, 0xd7c) = 0;
    at<int>(p, 0x1660) = 0;
    at<int>(p, 0x2268) = 0;
    at<float>(p, 0xd48) = 0;
    at<float>(p, 0xd44) = 0;
    at<int>(p, 0x2888) = 0;
    memset(p + 0x858, 0, 0x14);
    memset(p + 0x1468, 0, 0x10);
    p[0x288c] = 1;
    at<int>(p, 0xd3c) = 0;
    p[0xd4c] = 0;
    p[0x165c] = 0;
    p[0xd84] = 0;
    at<int>(p, 0x2890) = 0;
    at<float>(p, 0x28b0) = 0;
    at<float>(p, 0x28b4) = 1;
    at<void*>(p, 0x28a8) = nullptr;
    at<float>(p, 0x28a0) = 1;
    p[0x165d] = 0;
    at<float>(p, 0xd50) = 0;
    at<float>(p, 0xd54) = 0;
    at<float>(p, 0xd58) = 0;
    p[0xd4d] = 0;
    p[0x2b84] = 0;
    p[0x2b85] = 0;
    memset(p + 0x28b8, 0, 0x204);
}

static inline void* newSource(size_t bytes, void** table, size_t zeroBytes)
{
    auto* obj = static_cast<uint8_t*>(::operator new(bytes));
    at<void**>(obj, 0) = table + 2;
    memset(obj + 8, 0, zeroBytes);
    return obj;
}

// @func 0x00308570
void sub_0308570(void* host)
{
    Unk_AllocContext allocator = {0x13};
    PushAllocator(&allocator, "", 0, "");
    at<void*>(host, 0x1478) = newSource(0x30, vt_14abe00, 0x1c);
    at<void*>(host, 0x1470) = newSource(0x30, vt_14abe00, 0x1c);
    at<void*>(host, 0x1468) = newSource(0x4d0, vt_14aacd0, 0xc);
    void* obj = ::operator new(0x628);
    sub_0321320(obj, 0);
    at<void*>(host, 0x1480) = obj;
    obj = ::operator new(0x8f0);
    sub_0321bc0(obj, 0);
    at<void*>(host, 0x1488) = obj;
    obj = ::operator new(0x20);
    sub_0322060(obj);
    at<void*>(host, 0x1490) = obj;
    obj = newSource(0x98, vt_14aae88, 0xc);
    at<uint8_t>(obj, 0x94) = 0;
    at<void*>(host, 0x1498) = obj;
    at<void*>(host, 0x15a0) = newSource(0x10, vt_14a9150, 8);
    at<void*>(host, 0x15b0) = newSource(0x10, vt_14a9150, 8);
    for (int i = 0; i < 2; ++i) {
        obj = ::operator new(0x4a0);
        sub_03222f0(obj, 0, i);
        at<void*>(host, 0x1450 + 8*i) = obj;
    }
    for (int i = 0; i < 8; ++i)
        at<void*>(host, 0x15b8 + 8*i) = newSource(0x10, vt_14a9150, 8);
    for (int i = 0; i < 32; ++i) {
        obj = ::operator new(0x220);
        sub_03233e0(obj, i);
        at<void*>(host, 0x14a0 + 8*i) = obj;
    }
    at<void*>(host, 0x15f8) = newSource(0x18, vt_14abfb8, 0x10);
    at<void*>(host, 0x1600) = newSource(0x18, vt_14ac170, 8);
    sub_031aff0(static_cast<uint8_t*>(host) + 0x10);
    CreateControlsFromDc(host, false);
    at<int>(host, 0x143c) = at<uint8_t>(g_156a488, 0x31d0) ^ 1;
    at<int>(host, 8) = -1;
    sub_0309060(host, 0, 1);
    {
        Unk_WindowContext context(0, nullptr);
        transition(host, context, 0);
    }
    PopAllocator();
}

namespace {
Unk_MenuDataSource* basicSource(uint32_t id = 0, uint32_t value = 0)
{
    auto* p = static_cast<Unk_MenuDataSource*>(newSource(16, vt_14a9150, 0));
    p->m_08 = id;
    p->m_0c = value;
    return p;
}

// [V] Inline constructors initialise the Control base and replace its vptr.
// Some derived types use bytes in the trailing padding of Control.
Control* inlineControl(size_t size, void** table, uint32_t id, Unk_MenuDataSource* src, int flags)
{
    auto* p = new (::operator new(size)) Control(id, src, flags);
    at<void**>(p, 0) = table + 2;
    return p;
}
Control* simpleControl(uint32_t id, Unk_MenuDataSource* src, int flags)
{
    Control* c = inlineControl(0xb0, vt_14ae708, id, src, flags);
    at<float>(c, 0xac) = 0;
    return c;
}
struct DcList { int count; uint8_t* items; };
} // namespace

// @func 0x003089b0
void CreateControlsFromDc(void* host, bool reload)
{
    Unk_AllocContext allocator = {reload ? 8u : 19u};
    PushAllocator(&allocator, "", 0, "");
    int& count = at<int>(host, 0x850);
    count = 0;
    at<int>(host, 0xd28) = -1;
    at<int>(host, 0xd74) = -1;
    at<int>(host, 0xd38) = 0;
    memset(&at<char>(host, 0x3a0), 0, 0x4b0);
    at<const void*>(host, 0x1440) = LookupPointer(0x74ffceeb);
    at<const void*>(host, 0x1448) = LookupPointer(0x4db7a61a);
    const DcList* lists[] = {at<const DcList*>(host, 0x1440), at<const DcList*>(host, 0x1448)};
    auto append = [&](Unk_14a7e40* page) {
        at<void*>(host, 0x3a0 + 8*ptrdiff_t(count++)) = page;
    };
    for (auto list : lists) {
        for (ptrdiff_t i = 0; i < list->count; ++i) {
            uint8_t* def = list->items + 0xa0*i;
            uint32_t type = at<uint32_t>(def, 0x54);
            uint32_t id = at<uint32_t>(def, 0x18);
            auto* src = type ? sub_03187d0(host, type, id, at<uint32_t>(def, 0x58), at<uint32_t>(def, 0x5c),
                                           at<uint32_t>(def, 0x60), at<uint32_t>(def, 0x64))
                             : basicSource(id, at<uint32_t>(def, 0x38));
            auto* page = new Unk_14a7e40(at<uint32_t>(def, 8), src, at<int>(def, 0x44));
            sub_02f83f0(page, def);
            DcList*& controls = at<DcList*>(def, 0x48);
            RECON_ASSERTF(controls, "menuPage.m_controls", HOST_FILE, "CreateControlsFromDc", 0x143b,
                          "Are the DC files out of date?");
            for (ptrdiff_t j = 0; j < controls->count; ++j) {
                auto* settings = reinterpret_cast<Unk_MenuControlSettings*>(controls->items + 0x70*j);
                if (auto* c = CreateControl(host, settings))
                    AddControl(page, c);
            }
            append(page);
        }
    }

    auto source = [&](int off) { return at<Unk_MenuDataSource*>(host, off); };
    auto special = [&](uint32_t id, int flags, int off) {
        auto* page = new Unk_14a7e40(id, basicSource(), flags);
        AddControl(page, new Unk_14ad9d0(host, source(off), 0));
        append(page);
    };
    special(0x719e9fec, 0x689, 0x1478);
    special(0x960d2b9d, 0x208, 0x1470);
    auto single = [&](uint32_t id, int flags, int off, int extra) {
        auto* page = new Unk_14a7e40(id, basicSource(), flags);
        AddControl(page, simpleControl(0, source(off), 0x20));
        if (extra)
            page->m_dc = extra;
        append(page);
    };
    single(0x471007a1, 0x609, 0x15a0, 0);
    auto* quick = new Unk_14a7e40(0x99ab57c2, source(0x15b0), 0x608);
    for (int i = 0; i < 8; ++i) {
        char name[64];
        snprintf(name, sizeof(name), "BUTTON_QUICKACTION_%i", i);
        name[63] = 0;
        AddControl(quick, new Unk_14ad788(host, StringToStringId(name, true), source(0x15b8 + 8*i), 0, false));
    }
    append(quick);
    single(0x453470dd, 0x608, 0x15f8, 0x128aa55b);
    single(0x1d84d11e, 0x608, 0x1600, 0);
    at<void*>(host, 0x870) = findPage(host, 0xd7bffebe);
    PopAllocator();
}

// @func 0x00309060
void sub_0309060(void* host, uint32_t mode, uint32_t reset)
{
    uint32_t oldMode = at<uint32_t>(host, 0xc);
    at<uint32_t>(host, 0xc) = mode;
    uint32_t id;
    if (mode) {
        if (g_1520720->vtbl->slot_38(g_1520720) || g_1600908)
            id = sub_0056a20(g_156a488, 0x400) ? 0x42637785 : 0xc29291e5;
        else if (Unk_NetIsNetGame())
            id = 0xf3026799;
        else if (at<bool (*)(void*)>(at<void*>(g_156a488, 0), 0x30)(g_156a488)
                 || sub_0056a20(g_156a488, 0x4400))
            id = 0xb8c303dc;
        else
            id = 0xf05cd578;
    } else {
        if (sub_03102f0(host))
            return;
        if (at<int>(host, 0x2888) == 1 && !g_saveMgr.sub_080b1c0() &&
            g_1a89630.sub_0bea2a0() && !sub_0056a20(g_156a488, 2))
            id = 0xaf74f029;
        else if (sub_0056a20(g_156a488, 0x400) || sub_0056a20(g_156a488, 0x4000))
            id = 0x0da46ad0;
        else
            id = 0x37656388;
    }
    at<int>(host, 0xd40) = 0;
    void* page = findPage(host, id);
    if (at<uint32_t>(host, 0xc) != oldMode || uint8_t(reset) || page != stacked(host, 0)) {
        at<int>(host, 0xd28) = 0;
        at<void*>(host, 0x878) = page;
    }
    if (uint8_t(reset)) {
        for (int i = 0; i != 150; ++i) {
            auto* p = at<Unk_14a7e40*>(host, 0x3a0 + i*8);
            if (p)
                sub_02f63e0(p);
        }
    }
}

// @func 0x00309250
void sub_0309250(void* host, int state)
{
    Unk_WindowContext context(0, nullptr);
    transition(host, context, state);
    if (state == 12)
        g_saveMgr.sub_0809ff0();
}

// @func 0x003092d0
bool sub_03092d0()
{
    return g_saveMgr.sub_0809ef0();
}

// @func 0x003092e0
void* sub_03092e0(const void* host, uint32_t id)
{
    if (void* page = sub_0309370(host))
        if (void* control = sub_02f63a0(page, id))
            return control;
    for (ptrdiff_t i = 0; i < at<int>(host, 0x850); ++i)
        if (void* control = sub_02f63a0(at<void*>(host, 0x3a0 + 8*i), id))
            return control;
    return nullptr;
}

// @func 0x00309370
void* sub_0309370(const void* host)
{
    int top = at<int>(host, 0xd28);
    return top < 0 ? nullptr : stacked(host, top);
}

// @func 0x00309390
void sub_0309390()
{
    sub_03095f0(g_158d680);
    sub_0034290(g_1518510);
    if (!sub_0648c20(true))
        return;
    sub_031be40(g_158d680 + 0x10, nullptr, true, 0, 0xffffffff, 0, 0, 0, 1);
    sub_031bfc0(g_158d680 + 0x10);
    sub_0842020(reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10), true);

    auto* mgr = g_1524a70.field_48;
    Level** it = mgr->m_ppLevels;
    while (it != mgr->m_ppLevels + mgr->m_numLevels) {
        Level* level = *it;
        if (sub_079bb70(level) && (at<uint8_t>(level, 0) & 1))
            break;
        ++it;
    }
    for (;;) {
        mgr = g_1524a70.field_48;
        if (it == mgr->m_ppLevels + mgr->m_numLevels)
            break;
        Level* level = *it;
        if (sub_079bb70(level) && !strncmp(level->m_name, "char-level", 10))
            sub_0798fb0(level);

        mgr = g_1524a70.field_48;
        if (it != mgr->m_ppLevels + mgr->m_numLevels) {
            for (++it; it != mgr->m_ppLevels + mgr->m_numLevels; ++it) {
                Level* next = *it;
                if (sub_079bb70(next) && (at<uint8_t>(next, 0) & 1))
                    break;
            }
        }
    }
}

// INFERRED: virtual signatures from the actual argument registers used at each call.
template<class F> static inline F slot(void* object, size_t offset)
{
    return at<F>(at<void*>(object, 0), offset);
}

static inline void setPageState(void* page, int a, int b)
{
    slot<void (*)(void*, int, int)>(page, 0x98)(page, a, b);
}

// Every caller in the original holds its own copy of this body: an inline function.
static inline void closePopup(void* host)
{
    void*& popup = at<void*>(host, 0x858);
    if (!popup)
        return;
    sub_030f3a0(14);
    setPageState(popup, 0, 0);
    sub_0310650(host, 3, at<uint32_t>(popup, 0x10));
    void* page = stacked(host, at<int>(host, 0xd28));
    if (!(at<uint8_t>(page, 0xab) & 1) || !at<uint8_t>(at<void*>(host, 0x870), 8))
        setPageState(page, 1, 1);
    at<void*>(host, 0x860) = popup;
    popup = nullptr;
    at<uint8_t>(host, 0x2b85) = 0;
}

// @func 0x003095f0
void sub_03095f0(void* host)
{
    closePopup(host);
}

static inline void trophyPopup(uint32_t id)
{
    sub_0309890(g_158d680, id, 0xc6467f2d, 0x52a9f855, 0, 0, 0);
}

// @func 0x003096a0
void sub_03096a0(const int32_t* event)
{
    if (*event != 6)
        return;
    uint32_t mask = 0;
    switch (g_15686f0.field_54) {
    case 1: trophyPopup(0x52268bdf); break;
    case 3: trophyPopup(0x4314feba); break;
    case 4: mask = 1; break;
    case 5: mask = 3; break;
    }
    uint32_t& flags = at<uint32_t>(g_156a488, 0x34dc);
    uint32_t added = mask & ~flags;
    if (!added) {
        if (mask)
            trophyPopup(0x4fecef37);
        return;
    }
    flags |= added;
    switch (added) {
    case 1: trophyPopup(0x264ad1ba); break;
    case 2: trophyPopup(0x228bcc0d); break;
    case 3: trophyPopup(0xf0cc0637); break;
    default: closePopup(g_158d680); break;
    }
}

static inline void setSaveDialog(void* p, uint32_t id, uint32_t a, uint32_t sub, uint32_t c, uint32_t other,
                                 uint32_t label, bool hasC, uint32_t b, uint32_t d)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0x14) = a;
    at<uint32_t>(p, 0x18) = sub;
    at<uint32_t>(p, 0x1c) = c;
    at<uint32_t>(p, 0x20) = other;
    at<int>(p, 0x10) = hasC;
    at<uint32_t>(p, 0x28) = b;
    at<uint32_t>(p, 0x2c) = d;
    at<uint32_t>(p, 0x24) = label;
}

// @func 0x00309890
bool sub_0309890(void* host, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    void* p = at<void*>(host, 0x1478);
    setSaveDialog(p, id, a, 0x11d8e78a, c, 0x1519fa3d, e ? e : (c == 0 ? 0x576ed245 : 0xd75be949), c != 0, b, d);
    return sub_030e8b0(host, 0x719e9fec, 0, 0);
}

static inline bool saveReady(const int32_t* event)
{
    if (*event != 6)
        return false;
    bool busy = g_saveMgr.IsBusy();
    bool other = g_saveMgr.sub_080ad00();
    return !busy && !other;
}

// @func 0x00309900
void sub_0309900(const int32_t* event)
{
    if (saveReady(event)) {
        closePopup(g_158d680);
        HandleControlClicked(g_158d680, 0xf7a5b490, 0);
    }
}

// @func 0x0030e3a0
void sub_030e3a0(const int32_t* event)
{
    if (saveReady(event)) {
        closePopup(g_158d680);
        HandleControlClicked(g_158d680, 0xb66336ad, 0);
    }
}

// @func 0x0030e4a0
void sub_030e4a0(const int32_t* event)
{
    if (saveReady(event)) {
        closePopup(g_158d680);
        sub_030e590();
    }
}

// The two story switches (0x30e590, 0x30ef70) have the same wait/retry path, each written out in
// full: their callers call them instead of inlining a thin wrapper [V 0x30e57f, 0x30ef5f].

// @func 0x0030e590
bool sub_030e590()
{
    if (g_saveMgr.IsBusy() || g_saveMgr.sub_080ad00()) {
        showWaitPopup(g_158d680, 0xcd71823a, sub_030e4a0, nullptr);
        return false;
    }
    Unk_SaveStoryId old = sub_0810aa0(g_1647ac0);
    if (old.m_value == g_1647ac0.m_value) {
        if (g_saveMgr.sub_080b200(1) || g_156942a)
            sub_030e8b0(g_158d680, 0x82d5c00b, 0, 0);
        else
            sub_030e8b0(g_158d680, 0x11fefb39, 0, 0);
        return true;
    }
    // INFERRED: stack storage up to the next local (0x13870 - 0x18).
    alignas(16) uint8_t tasks[0x13858];
    sub_0650e80(tasks);
    sub_0650f20(tasks);
    sub_0651ac0(tasks);
    g_saveMgr.sub_080a520();
    showWaitPopup(g_158d680, 0xcd71823a, sub_030e4a0, nullptr);
    return false;
}

// @func 0x0030e7b0
void sub_030e7b0(const int32_t* event)
{
    if (saveReady(event)) {
        closePopup(g_158d680);
        sub_030e8b0(g_158d680, 0x1bba4de1, 0, 0);
    }
}

static inline void notifyPageSound();
static inline void startPageSound(void* page);

// @func 0x0030e8b0
bool sub_030e8b0(void* host, uint32_t id, uint32_t reset, uint32_t silent)
{
    auto* page = static_cast<Unk_14a7e40*>(findPage(host, id));
    if (!page)
        return false;
    if (page->m_a8 & 0x400)
        return sub_03170e0(host, id);

    closePopup(host);
    int& top = at<int>(host, 0xd28);
    bool back = false;
    // The scan precedes the signed top check and uses an unsigned bound.
    for (uint32_t i = 0; i < uint32_t(top); ++i) {
        if (stacked(host, i) == page) {
            back = true;
            break;
        }
    }
    if (top >= 0 && !sub_0310650(host, back ? 3 : 2, at<uint32_t>(stacked(host, top), 0x10)))
        return false;
    if (!sub_0310650(host, 0, at<uint32_t>(page, 0x10)))
        return false;
    notifyPageSound();
    startPageSound(page);

    if (uint8_t(reset)) {
        if (top >= 0)
            setPageState(stacked(host, top), 0, 0);
        top = 0;
        at<void*>(host, 0x878) = page;
        sub_02f63e0(page);
        page->vf_98(true, false);
        page->vf_a8();
        sub_0310650(host, 1, at<uint32_t>(page, 0x10));
        sub_0309250(host, 4);
    } else if (stacked(host, top) == page) {
        sub_0310650(host, 1, at<uint32_t>(page, 0x10));
        sub_0309250(host, 12);
    } else if (back) {
        // Preserve the outgoing page immediately above the new top for transition 8.
        int i = top;
        while (stacked(host, i - 1) != page) {
            at<void*>(host, 0x870 + ptrdiff_t(i)*8) = stacked(host, i);
            --i;
        }
        top = i - 1;
        sub_0309250(host, 8);
        if (!uint8_t(silent))
            sub_030f3a0(at<uint8_t>(stacked(host, ptrdiff_t(top) + 1), 0xa9) & 4 ? 0 : 2);
    } else {
        ++top;
        at<void*>(host, 0x878 + 8*ptrdiff_t(top)) = page;
        if (page->m_a8 < 0) {
            sub_0316e10(host, 7);
            sub_0309250(host, 12);
        } else {
            sub_0309250(host, 7);
        }
    }
    return true;
}

// @func 0x0030ee20
void sub_030ee20(const int32_t* event)
{
    if (*event != 6)
        return;
    bool busy = g_saveMgr.IsBusy();
    bool other = g_saveMgr.sub_080ad00();
    if (!busy && !other)
        sub_030e8b0(g_158d680, Unk_NetIsNetGame() ? 0x584795ab : 0xc7597732, 0, 0);
}

// @func 0x0030ee80
void sub_030ee80(const int32_t* event)
{
    if (saveReady(event)) {
        closePopup(g_158d680);
        sub_030ef70();
    }
}

// @func 0x0030ef70
bool sub_030ef70()
{
    if (g_saveMgr.IsBusy() || g_saveMgr.sub_080ad00()) {
        showWaitPopup(g_158d680, 0xcd71823a, sub_030ee80, nullptr);
        return false;
    }
    Unk_SaveStoryId old = sub_0810aa0(g_1647ac4);
    if (old.m_value == g_1647ac4.m_value) {
        if (g_saveMgr.sub_080b200(2) || g_156942a)
            sub_030e8b0(g_158d680, 0x830c115f, 0, 0);
        else
            sub_030e8b0(g_158d680, 0xbe83a6ed, 0, 0);
        return true;
    }
    // INFERRED: stack storage up to the next local (0x13870 - 0x18).
    alignas(16) uint8_t tasks[0x13858];
    sub_0650e80(tasks);
    sub_0650f20(tasks);
    sub_0651ac0(tasks);
    g_saveMgr.sub_080a520();
    showWaitPopup(g_158d680, 0xcd71823a, sub_030ee80, nullptr);
    return false;
}

// @func 0x0030f190
void sub_030f190(const int32_t* event)
{
    if (saveReady(event))
        closePopup(g_158d680);
}

// @func 0x0030f280
void sub_030f280(const int32_t* event)
{
    if (*event != 6 || sub_0c82090(reinterpret_cast<const Unk_Thread*>(g_16e45e0.m_thread)))
        return;
    closePopup(g_158d680);
    if (!g_16e45e0.sub_098bcf0())
        sub_0309890(g_158d680, 0x17edca59, 0xc6467f2d, 0, 0, 0, 0);
    sub_030ef70();
}

// INFERRED: each action selects a sound and an index for shared timing.
// The two local statics have separate initialization guards (0x158d510, 0x158d670).
struct Unk_030f3a0 {
    struct Entry {
        uint32_t id;
        int group;
        int last;
    } entries[28];

    explicit Unk_030f3a0(bool network)
    {
        auto* p = reinterpret_cast<uint8_t*>(entries);
        if (network) {
            memcpy(p, g_10ca700, 0x140);
        } else {
            memcpy(p, g_10ca840, 0x40);
            memcpy(p + 0x40, g_10ca700 + 0x40, 0x40);
            memcpy(p + 0x80, g_10ca880, 0xa0);
            memcpy(p + 0x120, g_10ca700 + 0x120, 0x20);
        }
        memcpy(p + 0x140, g_10ca330, 0x10);
    }
};
static_assert(sizeof(Unk_030f3a0) == 0x150, "action table size");

// @func 0x0030f3a0
void sub_030f3a0(int action)
{
    static Unk_030f3a0 network(true);
    static Unk_030f3a0 local(false);
    auto* entries = (Unk_NetIsNetGame() ? network : local).entries;
    auto& e = entries[uint32_t(action)];
    if (!e.id)
        return;
    int& last = entries[e.group].last;
    int now = static_cast<int>(g_156a480->field_130);
    if (now < static_cast<int>(uint32_t(last) + 15))
        return;
    last = now;
    alignas(16) uint8_t info[0x220];
    sub_07033f0(info, e.id, 0);
    sub_0a80bb0(reinterpret_cast<Unk_ProcessSpawnInfo*>(info), nullptr);
}

// @func 0x0030f5f0
void sub_030f5f0(void* host, uint32_t id, void (*fn)(const int32_t*), void* user)
{
    showWaitPopup(host, id, fn, user);
}

// @func 0x0030f6d0
bool PlayMovie(void* host, uint32_t id, uint32_t arg)
{
    RECON_ASSERT(!g_1520720->vtbl->slot_38(g_1520720), "!g_moviePlayer->IsRunning()",
                 HOST_FILE, "PlayMovie", 0x126d);
    bool running = g_1520720->vtbl->slot_38(g_1520720);
    if (!id || running)
        return false;
    const void* entry = sub_0bc4d50(id, Unk_MovieDcModule(), nullptr);
    if (!entry)
        return false;
    const char* path = at<const char*>(entry, 0x40);
    if (!sub_078dba0(path) || !sub_078dcf0("sp"))
        return false;
    sub_0791110(path);
    bool flag = at<uint8_t>(g_156a488, 0x33e4) && id != 0xfb34f4;
    if (!reinterpret_cast<Unk_MoviePlayer*>(g_1520720)->Start(id, flag, true))
        return false;
    sub_0a30870(reinterpret_cast<Unk_1568970*>(g_1524a70.field_20), 0);
    at<uint32_t>(host, 0x2b80) = arg;
    at<int>(host, 0xd7c) = 2;
    at<uint8_t>(host, 0x2b84) = 0;
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 13);
    return true;
}

// @func 0x0030f880
bool sub_030f880(void* host, Unk_TaskNode* task)
{
    if (!task)
        return false;
    // 8-byte slot at rbp-0x78 below the inlined context [V 0x30f91b].  UNRESOLVED: the type of
    // the second word.  Q14: declared before the inlined call so the slots stay apart.
    struct { int value; uint32_t unk; } frames;
    sub_030ff20(host);
    frames.value = 0.1f > at<float>(g_1a85e50, 0xc50) ? 0 : 300;
    sub_0836bb0(task, 0, &frames.value);
    return true;
}

static inline void requestAutoSave()
{
    g_saveMgr.Request(1, sub_0810ac0(), g_saveMgr.m_autoSaveDataId, 0, 0, -1, false);
}

// @func 0x0030f940
void sub_030f940(void* host, bool back)
{
    if (back) {
        int top = at<int>(host, 0xd28);
        if (top > 0) {
            void* page = stacked(host, top);
            sub_0310650(host, 6, at<uint32_t>(page, 0x10));
            uint32_t id = at<uint32_t>(page, 0xdc);
            if (id)
                HandleControlClicked(host, id, 0);
            else
                sub_030fcc0(host, false);
            return;
        }
        if (at<int>(host, 0xc) != 1)
            return;
        int& saved = at<int>(g_156a488, 0x3514);
        if (saved != -1 && at<int>(g_156a488, 0x2f30) != saved) {
            saved = -1;
            requestAutoSave();
            return;
        }
    }
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 5);
}

// @func 0x0030fa70
void sub_030fa70(void* host, const uint32_t* values, bool skipEmpty)
{
    if (!values[2] && skipEmpty)
        return;
    for (int i = 0; i < 19; ++i)
        at<uint32_t>(host, 0x1608 + i*4) = values[i];
    at<uint32_t>(at<void*>(host, 0x15b0), 8) = values[0];
    int count = static_cast<int>(values[2]);
    uint32_t id = values[1];
    for (int i = 0; i < 8; ++i)
        at<uint32_t>(at<void*>(host, 0x15b8 + i*8), 8) = i < count ? values[3 + i*2] : 0;
    if (void* page = findPage(host, id))
        sub_02f63e0(static_cast<Unk_14a7e40*>(page));
    sub_030e8b0(host, id, 0, 0);
}

// @func 0x0030fc70
bool sub_030fc70(void* host, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    void* p = at<void*>(host, 0x1470);
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0x14) = a;
    at<uint32_t>(p, 0x18) = b;
    at<uint32_t>(p, 0x1c) = c;
    at<uint32_t>(p, 0x20) = d;
    at<int>(p, 0x10) = c != 0;
    at<uint32_t>(p, 0x28) = e;
    at<uint32_t>(p, 0x2c) = 0;
    at<uint32_t>(p, 0x24) = 0;
    return sub_030e8b0(host, 0x960d2b9d, 0, 0);
}

// @func 0x0030fcc0
bool sub_030fcc0(void* host, bool b)
{
    int state = at<int>(host, 8);
    int mode = at<int>(host, 0xc);
    if (!state || at<float>(host, 0xd54) != 0.0f)
        return false;
    int top = at<int>(host, 0xd28);
    if (top >= 0) {
        uint32_t id = at<uint32_t>(stacked(host, top), 0x10);
        if (id == 0xc33f4a99) {
            at<float>(host, 0xd54) = 1.0f;
            float remaining = 1.0f - at<float>(host, 0xd50);
            at<float>(host, 0xd58) = remaining + remaining;
            return false;
        }
        if (id == 0x84c708cf) {
            void* a = at<void*>(host, 0x1480);
            at<float>(a, 0x620) = 1.0f;
            at<float>(a, 0x624) = 0.0f;
            void* c = at<void*>(host, 0x1490);
            at<float>(c, 0x14) = 0.0f;
            at<float>(c, 0x18) = 1.0f;
        }
        if (top > 0) {
            if (!at<void*>(host, 0x858))
                id = at<uint32_t>(stacked(host, top - 1), 0x10);
            return sub_030e8b0(host, id, 0, b);
        }
    }
    if (mode != 1)
        return false;
    if (state != 5 && state != 6) {
        Unk_WindowContext context(0, nullptr);
        transition(host, context, 5);
    }
    return true;
}

// @func 0x0030fe30
void sub_030fe30(void* host, int index)
{
    void* page = at<void*>(host, 0x858);
    if (!page || index < 0 || at<uint32_t>(page, 0x10) != at<uint32_t>(host, 0x160c)
        || index >= at<int>(host, 0x1610))
        return;
    closePopup(host);
    HandleControlClicked(host, at<uint32_t>(host, 0x1618 + 8*ptrdiff_t(index)), 0);
}

// @func 0x0030ff20
void sub_030ff20(void* host)
{
    int state = at<int>(host, 8);
    if (state == 0 || state == 5 || state == 6)
        return;
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 5);
}

// @func 0x0030ffa0
void sub_030ffa0(void* host)
{
    ++at<uint32_t>(host, 0x2888);
    at<uint8_t>(host, 0xd4d) = 0;
    sub_0309060(host, 0, 1);
    int state;
    if (slot<bool (*)(void*)>(g_156a488, 0x20)(g_156a488))
        state = 1;
    else if (Unk_NetIsNetGame() || slot<bool (*)(void*)>(g_156a488, 0x30)(g_156a488))
        state = 4;
    else
        state = 1 + g_saveMgr.sub_080ad00();
    Unk_WindowContext context(0, nullptr);
    transition(host, context, state);
}

// @func 0x003100c0
void sub_03100c0(void* host, uint32_t a)
{
    int state = at<int>(host, 8);
    if (state == 0 || state == 5 || state == 6)
        return;
    at<uint32_t>(host, 0xd7c) = a;
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 5);
}

// @func 0x00310140
void sub_0310140(void* host, uint32_t id)
{
    bool inactive = at<int>(host, 8) == 0;
    if (inactive)
        sub_0309060(host, 1, 1);
    sub_030e8b0(host, id, inactive, 0);
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 12);
    g_saveMgr.sub_0809ff0();
}

// @func 0x003101f0
void sub_03101f0(void* host, int32_t id)
{
    if (at<int>(host, 8))
        return;
    void* entry = sub_0069180(g_156abe0, id);
    if (!entry || !sub_0069250(g_156abe0, id))
        return;
    at<int32_t>(host, 0xd3c) = id;
    at<uint32_t>(host, 0xd40) = g_156a480->field_130;
    sub_031be40(static_cast<uint8_t*>(host) + 0x10, at<const char*>(entry, 0x18),
                false, 0x18b39cf5, 0xffffffff, 0, 0, 0, 1);
}

static inline void notifyPageSound()
{
    auto* rec = g_158d388;
    uint32_t pid = g_158d390;
    if (rec && pid && rec->m_pProcess && rec->m_pProcess->field_8c == pid) {
        Unk_BoxedValue result, args[4];
        for (auto& arg : args) {
            arg.m_value = 0;
            arg.m_type = 0;
        }
        sub_0a71ca0(&result, nullptr, 0, 0xc799f880, rec, pid, args, args+1, args+2, args+3);
    }
}

static inline void startPageSound(void* page)
{
    void* data = at<void*>(page, 0xf8);
    if (!data || !at<uint32_t>(data, 0x9c))
        return;
    alignas(16) uint8_t info[0x220];
    sub_07033f0(info, at<uint32_t>(data, 0x9c), 0);
    Process* process = sub_0a80bb0(reinterpret_cast<Unk_ProcessSpawnInfo*>(info), nullptr);
    g_158d388 = process ? process->m_pHandle : nullptr;
    g_158d390 = process ? process->field_8c : 0;
}

// @func 0x003102a0
void sub_03102a0(void* host, uint32_t id)
{
    if (!at<int>(host, 8) && sub_06be9d0(id)) {
        at<uint32_t>(host, 0xd3c) = id;
        at<uint32_t>(host, 0xd40) = g_156a480->field_130;
    }
}

// @func 0x003102f0
bool sub_03102f0(void* host)
{
    int& saved = at<int>(host, 0xf88);
    if (at<int>(host, 0xc) || !saved)
        return false;
    int& top = at<int>(host, 0xd28);
    top = 0;
    while (top <= saved) {
        uint32_t id = at<uint32_t>(host, 0xf8c + 4*ptrdiff_t(top));
        at<void*>(host, 0x878 + 8*ptrdiff_t(top)) = findPage(host, id);
        auto* page = static_cast<Unk_14a7e40*>(stacked(host, top));
        page->vf_a0(at<uint32_t>(host, 0x11e4 + 4*ptrdiff_t(top)));
        ++top;
    }
    top = saved;
    sub_0310650(host, 0, at<uint32_t>(stacked(host, top), 0x10));
    sub_0310650(host, 1, at<uint32_t>(stacked(host, top), 0x10));
    notifyPageSound();
    startPageSound(stacked(host, top));
    return true;
}

// @func 0x00310510
void* sub_0310510(const void* host, uint32_t id)
{
    return findPage(host, id);
}

// @func 0x00310550
void sub_0310550(void* host)
{
    if (at<int>(host, 0xc))
        return;
    int& n = at<int>(host, 0xf88);
    n = 0;
    for (ptrdiff_t i = 0; i <= at<int>(host, 0xd28); ++i) {
        void* page = stacked(host, i);
        if (at<uint8_t>(page, 0xa9) & 2)
            continue;
        at<uint32_t>(host, 0xf8c + 4*ptrdiff_t(n)) = at<uint32_t>(page, 0x10);
        uint32_t control = sub_02f6c20(stacked(host, i));
        at<uint32_t>(host, 0x11e4 + 4*ptrdiff_t(n)) = control;
        ++n;
    }
    if (n)
        --n;
}

// @func 0x00310600
bool sub_0310600(void* host, uint32_t id)
{
    if (at<int>(host, 0xc))
        return false;
    for (ptrdiff_t i = 0; i <= at<int>(host, 0xd28); ++i)
        if (at<uint32_t>(stacked(host, i), 0x10) == id)
            return true;
    return false;
}

// @func 0x00310640
void sub_0310640(void* host)
{
    at<int>(host, 0xf88) = 0;
}

// INFERRED: callback payload overlaid on the first integer in game-net.h.
struct Unk_0316fd0 {
    int32_t event;
    uint32_t id;
    void* user;
    uint8_t field_10, field_11, field_12;
};

// @func 0x00310650
bool sub_0310650(void* host, int event, uint32_t id)
{
    if (event == 6)
        sub_0316fd0(host, id);
    if (event == 2 || event == 3 || event == 4) {
        switch (id) {
        case 0x2ad3b7ab:
        case 0x8917d4ad:
        case 0xfed3ab05:
        case 0x23a0a3de:
        case 0x5c717aad:
        case 0x4cdf9353:
            g_saveMgr.Request(1, g_1647ac0, 10, 0, 4, -1, false);
            break;
        }
    }
    if (id == 0x3a37e7fc && event == 3) {
        auto* control = static_cast<Control*>(sub_03092e0(host, 0xef499093));
        auto* source = control->GetDataSource();
        int index = sub_031e3f0(source, source->vf_000());
        uint32_t language = g_1a89630.m_lists[2].m_indices[index];
        g_saveMgr.Request(1, g_1647ac0, 10, 0, 4, -1, false);
        g_1a89630.sub_0be9f40(2, g_1a89630.m_languages[language].m_id);
    }
    if (event == 6 && id == 0x37656388 && !sub_03170c0(host) && g_1a92110.sub_0c0a7b0()) {
        bool levels = sub_078dba0("mp-levels");
        if (levels && sub_078dcf0("mp"))
            HandleControlClicked(g_158d680, 0xed9d8ae1, 0);
        else if (g_1590222)
            g_1a92110.sub_0c0a900();
        else
            sub_0309890(g_158d680, levels ? 0x3230482e : 0x4d38ccd0, 0x0260a263,
                        0xe468d569, 0x075bc82d, 0xf24ff299, 0);
    }
    if (!event && id == 0x8917d4ad)
        at<int>(g_156a488, 0x3514) = at<int>(g_156a488, 0x2f30);

    uint8_t handled = 0;
    for (ptrdiff_t i = 0; i < at<int>(host, 0x2268); ++i) {
        Handler& h = at<Handler>(host, 0x2270 + 0x18*i);
        if ((!h.id || h.id == id) && h.function) {
            handled &= 1;
            Unk_0316fd0 payload = {event, id, h.user, 0, 1, handled};
            h.function(&payload.event);
            handled |= payload.field_10;
        }
    }
    return !(handled & 1);
}

// @func 0x00310ad0
void sub_0310ad0(void* host, uint32_t id)
{
    int& top = at<int>(host, 0xf88);
    // Original permits top == 149 before incrementing.
    if (top <= 149 && at<uint32_t>(host, 0xf8c + 4*ptrdiff_t(top)) != id) {
        ++top;
        at<uint32_t>(host, 0xf8c + 4*ptrdiff_t(top)) = id;
    }
}

// @func 0x00313330
void sub_0313330(void* host, Unk_WindowContext* win, void* arg)
{
    g_1590218 = host;
    g_1590210 = at<uint32_t>(host, 0x2890);
    float dt = at<float>(g_156a480, 0x138);
    const void* first = at<void*>(host, 0x1440);
    if (first != LookupPointer(0x74ffceeb) || at<void*>(host, 0x1448) != LookupPointer(0x4db7a61a)) {
        sub_03135a0(host);
        return;
    }
    uint32_t& delay = at<uint32_t>(host, 0xd34);
    if (at<void*>(&g_1568970, 0x20)) {
        delay = 2;
    } else {
        if (delay)
            --delay;
        uint32_t& pending = at<uint32_t>(host, 0xd70);
        if (pending) {
            HandleControlClicked(host, pending, 0);
            pending = 0;
        }
        at<float>(host, 0xd2c) += dt * at<float>(host, 0xd30);
        RunState(host, win, 1);
    }
    float& fade = at<float>(host, 0x868);
    if (at<void*>(host, 0x858)) {
        float v = dt * 5 + fade;
        fade = v < 1 ? v : 1;
    } else if (at<void*>(host, 0x860)) {
        float v = dt * -5 + fade;
        fade = v > 0 ? v : 0;
        if (!fade)
            at<void*>(host, 0x860) = nullptr;
    }
    sub_0313aa0(host);
    if (at<uint8_t>(host, 0x165c) && !at<uint8_t>(g_156a480, 8) && Unk_NetIsNetGame()) {
        void* page = stacked(host, at<int>(host, 0xd28));
        if (page && (at<uint8_t>(page, 0xa9) & 0x40))
            sub_03a60f0(g_15c1f80);
    }
    at<uint8_t>(host, 0x165c) = at<uint8_t>(g_156a480, 8);
    sub_0313e70(host, win, arg);
}

// @func 0x003135a0
void sub_03135a0(void* host)
{
    int& top = at<int>(host, 0xd28);
    int previous = top;
    uint32_t pages[150] = {};
    uint32_t controls[150] = {};
    uint8_t active[150] = {};
    for (ptrdiff_t i = 0; i <= top; ++i) {
        void* page = stacked(host, i);
        pages[i] = at<uint32_t>(page, 0x10);
        controls[i] = sub_02f6c20(page);
        active[i] = at<uint8_t>(stacked(host, i), 8);
    }
    memset(static_cast<uint8_t*>(host) + 0x878, 0, 0x4b0);
    sub_0318720(host);
    CreateControlsFromDc(host, true);

    top = previous;
    for (ptrdiff_t i = 0; i <= top; ++i) {
        auto* page = static_cast<Unk_14a7e40*>(findPage(host, pages[i]));
        at<void*>(host, 0x878 + 8*i) = page;
        page->vf_a0(controls[i]);
        setPageState(stacked(host, i), active[i], 0);
    }
    // The original still indexes the top slot after a negative saved index.
    sub_0310650(host, 0, at<uint32_t>(stacked(host, top), 0x10));
    if (at<int>(host, 0x2268) > 0)
        sub_0310650(host, 1, at<uint32_t>(stacked(host, top), 0x10));
    notifyPageSound();
    startPageSound(stacked(host, top));
}

static inline void menuSetting(int offset, const float& value, float blend, uint32_t priority, int duration)
{
    sub_0bca690(0xf6bf79f2, &at<float>(g_1a85e50, offset), &value, priority, &duration, blend);
}

// @func 0x00313aa0
void sub_0313aa0(void* host)
{
    at<uint8_t>(host, 0xd4c) = 0;
    float& target = at<float>(host, 0xd44);
    float& current = at<float>(host, 0xd48);
    float speed = 1;
    if (Unk_NetIsNetGame()) {
        if (at<int>(g_15d5d40, 0x57a8) == 3)
            speed = 100;
        if (g_15d5d40[0x6640]) {
            speed = 100;
            target = 0;
        }
    }
    float step = at<float>(g_156a480, 0x138) * 5;
    if (target > current) {
        float v = current + step;
        current = target < v ? target : v;
    } else if (current > target) {
        float v = current - speed * step;
        current = target > v ? target : v;
    }
    float blend = current;
    bool low = 0.0001f > blend;
    if (low && at<uint8_t>(host, 0x165d))
        return;
    at<uint8_t>(host, 0x165d) = low;
    float scale = slot<bool (*)(void*)>(host, 0)(host) ? 1.0f : 0.7f;
    float one = 1;
    menuSetting(0xcc8, one, blend, 0x47e, 1);
    for (int i = 0xce0; i <= 0xcec; i += 4)
        menuSetting(i, one, blend, 0x47e, 1);
    menuSetting(0xcf0, 0, blend, 0x47e, 1);
    menuSetting(0xcf4, 0.1f, blend, 0x47e, 1);
    menuSetting(0xcf8, 0.102f, blend, 0x47e, 1);
    menuSetting(0xcfc, 0.103f, blend, 0x47e, 1);
    menuSetting(0xccc, 1, blend, 0x47e, 1);
    menuSetting(0xc88, 0.3f, blend, 0x47e, 1);
    for (int i = 0xc70; i <= 0xc78; i += 4)
        menuSetting(i, scale, blend, 0x47e, 1);
}

// @func 0x00313e70
void sub_0313e70(void* host, Unk_WindowContext* context, void* arg)
{
    auto* renderer = static_cast<uint8_t*>(host) + 0x10;
    sub_031b2e0(renderer, context, arg);
    RunState(host, context, 2);
    sub_0313ef0(host, context);
    sub_031be30(renderer);
    uint32_t& frames = at<uint32_t>(host, 0xd7c);
    if (frames) {
        --frames;
        Unk_MenuRect rect(0, 0, 1280, 720);
        sub_031c120(renderer, context, &rect, 0xff000000);
    }
}

// Render the first queued notification, then advance its four-slot FIFO on expiry.
// @func 0x00313ef0
void sub_0313ef0(void* host, Unk_WindowContext* win)
{
    char* text = &at<char>(host, 0x28bc);
    if (!*text)
        return;

    void* renderer = &at<char>(host, 0x10);
    Unk_MenuColorXform base, font;
    font.m[0] = 0.7f;
    Unk_MenuColorXform measure(base);
    sub_031ac90(&measure, &font);
    Unk_MenuSize size = sub_031ce40(renderer, &measure, text, 350, true, false);
    auto* icon = &at<Unk_031cd10Params>(host, 0x2ac0);
    float margin = (!icon->m_00 || (icon->m_00 == 5 && !icon->m_08[3])) ? 0.f : 80.f;
    float x = 1180.f - size.x - margin - 8.f;
    float w = margin + size.x + 16.f;
    float h = (size.y > margin ? size.y : margin) + 16.f;
    float elapsed = int32_t(g_156a480->field_130)/300.f - at<float>(host, 0x28b8);
    float fadeOut = elapsed - 5.2f;
    if (!(fadeOut < 0.2f)) {
        for (int i = 0; i < 3; ++i) {
            strcpy(text + i*128, text + (i+1)*128);
            at<Unk_031cd10Params>(host, 0x2ac0 + i*48) = at<Unk_031cd10Params>(host, 0x2af0 + i*48);
        }
        text[3*128] = 0;
        defaultResult(&at<char>(host, 0x2b50), 0);
        if (*text)
            at<float>(host, 0x28b8) = int32_t(g_156a480->field_130)/300.f;
        return;
    }
    base.m[4] = elapsed < 0.2f ? elapsed/0.2f : 1.f;
    if (fadeOut > 0.f)
        base.m[4] = fadeOut/-0.2f + 1.f;
    auto layer = [&](Unk_Vec4 tint, int index, float inset) {
        Unk_MenuColorXform local, style(base);
        sub_031ac90(&style, sub_031aac0(&local, &tint));
        Unk_031cd10Params params;
        defaultResult(&params, 27);
        params.m_08[2] = index;
        Unk_MenuRect rect(x + inset, 72.f + inset, w - 2*inset, h - 2*inset);
        sub_031cd10(renderer, win, &style, &params, &rect, 1, 1);
    };
    layer(_mm_setr_ps(0.1f, 0.04f, 0, 0.8f), 0, -2);
    layer(_mm_setr_ps(0.4f, 0.2f, 0, 0.3f), 1, 2);
    Unk_MenuRect content(x+8, 80, w-16, h-16);
    Unk_Vec4 tint(_mm_setr_ps(242.f/255, 224.f/255, 179.f/255, 1));
    Unk_MenuColorXform label(base);
    sub_031aac0(&font, &tint);
    sub_031ac90(&label, &font);
    float rect[] = {content.x + margin, content.y, content.w - margin, content.h};
    float box[4];
    memcpy(box, rect, sizeof(box));
    sub_031c850(renderer, win, &label, text, rect, 0, 0, 1, box, true, false, false);
    content.w = margin;
    Unk_MenuColorXform identity, style(base);
    sub_031ac90(&style, &identity);
    sub_031cd10(renderer, win, &style, icon, &content, 1, 1);
}

// @func 0x003145d0
Unk_MenuRect* sub_03145d0(Unk_MenuRect* out)
{
    *out = Unk_MenuRect(0, 0, 1280, 720);
    return out;
}

// INFERRED: the pair at host +0x08 / +0x0c; 0x3145e0 and 0x314600 read it as one 8-byte value
// (mov rax, [rdi+8]; test eax; shr rax, 32).  File-local: no other TU reads it this way.
struct Unk_MenuHostPair
{
    int m_08;   // +0x00 (host +0x08)
    int m_0c;   // +0x04 (host +0x0c)
};

// Q14: the pair returned by value (in rax) gives the original's single 8-byte read; the callers
// test +0x0c before +0x08 (setcc order).
static inline Unk_MenuHostPair GetHostPair(const void* host)
{
    return at<Unk_MenuHostPair>(host, 8);
}

// @func 0x003145e0
bool sub_03145e0(const void* host)
{
    const Unk_MenuHostPair pair = GetHostPair(host);
    return pair.m_0c == 1 && pair.m_08 != 0;
}

// @func 0x00314600
bool sub_0314600(const void* host)
{
    const Unk_MenuHostPair pair = GetHostPair(host);
    return pair.m_0c == 0 && pair.m_08 != 0;
}

// @func 0x00314620
bool sub_0314620(const void* host)
{
    return sub_0314600(host) && at<uint8_t>(host, 0x2b84) != 0;
}

// @func 0x00314640
bool sub_0314640(void* host, uint8_t flag)
{
    auto* settings = g_156a488;
    uint32_t bit = at<uint32_t>(settings, 0x2f30);
    if (at<uint32_t>(settings, 0x3514) == bit || !at<int>(host, 0xc))
        return true;
    Unk_SaveStoryId story = sub_0810ac0();
    if (sub_00571c0(settings, bit, 1u << (story.m_value & 31)))
        return true;
    at<uint8_t>(host, 0x2b8c) = flag;
    sub_0309890(host, 0x87430b34, 0xc6467f2d, 0xd1f5ac31, g_158d384, 0x210af8d8, 0);
    return false;
}

// @func 0x00314730
void sub_0314730(void* host)
{
    int& top = at<int>(host, 0xd28);
    uint32_t& id = at<uint32_t>(host, 0x2b88);
    // Keep the current page. After removal, recheck the shifted entry.
    for (int i = 0; i < top; ++i) {
        void* page = stacked(host, i);
        if ((at<uint8_t>(page, 0xa9) & 2) || at<uint32_t>(page, 0x10) == id) {
            for (ptrdiff_t j = i; j < top; ++j)
                at<void*>(host, 0x878 + 8*j) = stacked(host, j + 1);
            --top;
            --i;
        }
    }
    id = 0;
}

// @func 0x003147b0
void sub_03147b0(void* host, float v)
{
    if (!at<uint8_t>(host, 0xd4c)) {
        at<float>(host, 0xd44) = v;
        at<uint8_t>(host, 0xd4c) = 1;
    }
}

// @func 0x003147d0
void sub_03147d0(void* host, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    bool inactive = !at<int>(host, 8);
    if (inactive)
        sub_0309060(host, 1, 1);
    void* p = at<void*>(host, 0x1478);
    setSaveDialog(p, id, a, 0x11d8e78a, c, 0x1519fa3d, e ? e : (c == 0 ? 0x576ed245 : 0xd75be949), c != 0, b, d);
    sub_030e8b0(host, 0x719e9fec, inactive, 0);
    Unk_WindowContext context(0, nullptr);
    transition(host, context, 12);
    g_saveMgr.sub_0809ff0();
}

// @func 0x00314900
int sub_0314900(void* host, bool flag, uint32_t, bool* out)
{
    auto* frame = reinterpret_cast<uint8_t*>(g_156a480);
    if ((frame[0x911] & 0x40) && !at<uint8_t>(g_156a488, 0x2e85)
        && at<uint8_t>(g_156a488, 0x2e81)) {
        if (out)
            *out = true;
        return 0;
    }
    const auto* pad = reinterpret_cast<const Unk_Joypad*>(
        frame + (at<int>(host, 0x2890) == 1 ? 0xb40 : 0x830));
    if (out)
        *out = (pad->m_buttons & 0x1c0ffff) != 0;
    if (frame[8])
        return 0;

    const auto* jog = reinterpret_cast<const Unk_JogShuttle*>(frame + 0x768);
    uint64_t pressed = pad->m_pressed;
    if (!at<int>(host, 0xd34)) {
        if ((pressed & 0x1000) && (!(pressed & 0x4000) || !at<uint8_t>(g_156a488, 0x2e81)))
            return 7;
        if (jog->m_pressed & 8)
            return 7;
    }
    if (pressed & 0x80) return at<int>(host, 0x143c) ? 6 : 5;
    if (pressed & 0x20) return at<int>(host, 0x143c) ? 5 : 6;
    if (pressed & 0x40) return 8;
    if (pressed & 0x10) return 9;
    if (pressed & 0x400) return 10;
    if (pressed & 0x100) return 11;
    if (pressed & 0x800) return 13;
    if (pressed & 0x200) return 14;
    if (pressed & 0x400000) return 12;
    if (jog->m_pressed & 0x200) return 5;
    if (jog->m_pressed & 0x800) return 6;

    // Priority is decided before repeat timing. A failed repeat returns zero immediately.
    uint64_t held = pad->m_buttons;
    if (held & 4) return 3 * sub_0a47160(pad, 4, 0.25f, 0.1f);
    if (flag && (held & 0x40000)) return 3 * sub_0a47160(pad, 0x40000, 0.25f, 0.1f);
    if (jog->m_buttons & 0x2000) return 3 * sub_0a47960(jog, 0x2000, 0.25f, 0.1f);
    if (held & 8) return 4 * sub_0a47160(pad, 8, 0.25f, 0.1f);
    if (flag && (held & 0x80000)) return 4 * sub_0a47160(pad, 0x80000, 0.25f, 0.1f);
    if (jog->m_buttons & 0x4000) return 4 * sub_0a47960(jog, 0x4000, 0.25f, 0.1f);
    if (held & 1) return sub_0a47160(pad, 1, 0.25f, 0.1f);
    if (flag && (held & 0x10000)) return sub_0a47160(pad, 0x10000, 0.25f, 0.1f);
    if (jog->field_18 < 0 || jog->field_10 < 0) return 1;
    if (held & 2) return 2 * sub_0a47160(pad, 2, 0.25f, 0.1f);
    if (flag && (held & 0x20000)) return 2 * sub_0a47160(pad, 0x20000, 0.25f, 0.1f);
    return (jog->field_18 > 0 || jog->field_10 > 0) ? 2 : 0;
}

// @func 0x00314c80
void sub_0314c80(void* host, Unk_WindowContext* win, const Unk_MenuColorXform* xform)
{
    if (at<uint8_t>(g_156a488, 0x2f60) || at<int>(g_16970f0, 0xf7c))
        return;
    alignas(8) uint8_t bytes[0x50];
    auto* ctx = static_cast<Unk_02f9ba0*>(sub_0315c20(bytes, host, xform));
    int channel = at<int>(host, 0xc) == 1 ? 4 : 1;
    float alpha = at<Unk_MenuColorXform>(bytes, 8).m[channel];
    auto* page = static_cast<Unk_14a7e40*>(stacked(host, at<int>(host, 0xd28)));
    if (!(page->m_a8 & 4))
        sub_0315ca0(host, win, xform);
    void* popup = at<void*>(host, 0x858);
    float fade = popup ? 1.0f - at<float>(host, 0x868) : 1.0f;
    bool special = (page->m_a8 & 0x600000) && !at<int>(host, 0xc);
    if (!popup && !at<void*>(host, 0x860))
        sub_02fb5a0(win, ctx, page, alpha);
    sub_0316c60(host, win, page, nullptr);
    popup = at<void*>(host, 0x858);
    if (!popup)
        popup = at<void*>(host, 0x860);
    if (popup)
        sub_02fbd30(win, ctx, page, static_cast<Unk_14a7e40*>(popup), 1, at<float>(host, 0x868), alpha);
    sub_0315040(host, win, special, (page->m_a8 >> 22) & 1, fade);
    sub_031bc70(static_cast<uint8_t*>(host) + 0x10, win);
}

// @func 0x00314f80
Unk_MenuColorXform sub_0314f80(void*, float t, bool reverse)
{
    float clamped = 1.0f < t ? 1.0f : t;
    Unk_MenuColorXform transparent;
    sub_031aa60(&transparent, 0x00ffffff);
    float remaining = 1.0f - clamped;
    float blend = 1.0f - remaining * remaining;
    Unk_MenuColorXform normal;
    if (reverse)
        return sub_031ab10(&transparent, &normal, blend);
    return sub_031ab10(&normal, &transparent, blend);
}

// Gallery preview. [V] The TU 861 calls return zero in this build. Retain the
// caller's tests and draw path for the case where a preview is available.
// @func 0x00315040
void sub_0315040(void* host, Unk_WindowContext* win, uint32_t enabled, uint32_t hidden, float fade)
{
    Unk_HudQuadState state;
    state.m_batch = win;
    memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    uint64_t ticks = __rdtsc() - g_1b76778;
    uint64_t freq = g_153d958;
    float now = float(ticks/freq) + float(ticks%freq)/float(freq);
    auto& player = g_16786d0;
    auto active = [&]() { return player.m_4d0 == 0xcea2b085 && player.m_390; };
    if (at<int>(g_15dee08, 0x138) == 2) {
        float remaining = sub_0418490(g_15dee08);
        fade *= 1.f < remaining ? 1.f : remaining;
        if (fade < 0.1)
            sub_084bb00(&player);
    }
    bool& toggled = at<bool>(host, 0x2894);
    if (!at<bool>(host, 0x2895) || at<int>(g_15dee08, 0x138) > 2 || Unk_NetInfo4cc() > 0 ||
        !g_151f734[0xb6] || uint8_t(enabled) != 1) {
        toggled = false;
        if (active())
            sub_084bb00(&player);
        return;
    }
    float& volume = at<float>(host, 0x289c);
    uint32_t& index = at<uint32_t>(host, 0x2898);
    auto play = [&]() {
        auto* list = static_cast<const DcList*>(LookupPointer(0xb73c44d4));
        if (list && list->count > 0) {
            void* clip = at<void*>(list->items, 0x18*ptrdiff_t(index % list->count) + 0x10);
            if (sub_084bae0(&player, clip, 0xcea2b085, 0) < 0)
                g_158d3a8 = now + 5.f;
        }
    };
    if (!active()) {
        if (now > g_158d3a8) {
            toggled = false;
            volume = 0;
            index = rand();
            play();
        }
        return;
    }

    int action = sub_0314900(host, true, 0, nullptr);
    if (volume != 0)
        at<NdMusicManager*>(&g_1524a70, 0x90)->sub_0727c90(2);
    sub_084baf0(&player, volume);
    if (action == 6)
        toggled = false;
    else if (action == 11)
        toggled = !toggled;
    else if (action == 14)
        volume = 1.f - volume;
    if ((active() || sub_0a582a0(&g_1754d68)) && now > g_158d3a8 && (action == 7 || !active())) {
        ++index;
        sub_084bb00(&player);
        play();
    }
    if (!active())
        return;
    Level* level = sub_079f680(Unk_GetLevelMgr(), 0x1ad3445f);
    if (!level)
        return;
    auto* materials = at<Unk_MaterialTable*>(level, 0x178);
    uint32_t slot = sub_0afe000(materials, "general/hud/gallery/Default");
    if (slot == 0xffffffff)
        return;
    auto* material = at<uint8_t*>(materials, 8) + ptrdiff_t(slot)*0x28;
    if (!material || uint8_t(hidden))
        return;

    sub_0bac140(win);
    float w = float(sub_084bb40(&player));
    float h = float(sub_084bb50(&player));
    float x = (1280.f - w)*0.5f;
    float y = (720.f - h)*0.5f;
    auto draw = [&](float x0, float y0, float x1, float y1, float rgb, float alpha, void* mat, void* texture) {
        Unk_HudQuad quad;
        Unk_HudVec2 p0{x0, y0}, p1{x1, y1}, uv0{0, 1}, uv1{1, 0};
        Unk_Vec4f tint{{rgb, rgb, rgb, alpha}}, white{{1, 1, 1, 1}};
        sub_0af8000(&quad, &p0, &p1, &tint, &tint, &uv0, &uv1, &white);
        if (sub_0af9ce0(&state, mat, texture, nullptr)) {
            sub_0af9970(&state, &quad, 1);
            sub_0af9ab0(&state, false);
        }
    };
    draw(0, 0, 1280, 720, 0, float(fade*0.9), nullptr, nullptr);
    draw(x, y-30, x+w, (y-30)+(h+30), 0, fade, nullptr, nullptr);
    x += 2;
    y += 2;
    w -= 4;
    h -= 4;
    if (void* texture = sub_084bac0(&player))
        draw(x, y, x+w, y+h, 1, fade, material, texture);

    float rect[] = {x, y-30, w, 30};
    auto label = [&](uint32_t key, float* bounds, int mode, int align, bool right) {
        Unk_MenuColorXform style;
        style.m[0] = 0.6f;
        style.m[4] = fade;
        if (right)
            style.m[6] = style.m[7] = 1;
        float empty[4] = {};
        sub_031c850(&at<char>(host, 0x10), win, &style, sub_0be50f0(&g_1a89460, key),
                    bounds, mode, align, !right, right ? bounds : empty, false, false, false);
    };
    label(0xba1bc549, rect, 0, 1, false);
    rect[2] *= 0.5f;
    rect[0] += rect[2];
    label(0x8e6ddf3d, rect, 2, 2, true);
    if (volume == 0) {
        float muted[] = {x+4, y+4, w-8, h-8};
        label(0xe9a0dd67, muted, 0, 0, false);
    }
    sub_0bac140(win);
}

// INFERRED: extended Unk_MenuDrawCtx result used by this TU. +0x45..47 padding untouched.
// @func 0x00315c20
void* sub_0315c20(void* out, void* host, const Unk_MenuColorXform* xform)
{
    int mode = at<int>(host, 0xc);
    uint32_t value = at<uint32_t>(host, 0x143c);
    float time = static_cast<int32_t>(g_156a480->field_130) / 300.0f;
    at<void*>(out, 0) = static_cast<uint8_t*>(host) + 0x10;
    new (static_cast<uint8_t*>(out) + 8) Unk_MenuColorXform(*xform);
    at<Unk_MenuRect>(out, 0x30) = Unk_MenuRect(0, 0, 1280, 720);
    at<float>(out, 0x40) = time;
    at<uint8_t>(out, 0x44) = mode == 1;
    at<uint32_t>(out, 0x48) = value;
    return out;
}

// @func 0x00315ca0
void sub_0315ca0(void* host, Unk_WindowContext* win, const Unk_MenuColorXform* xform)
{
    Level* level = sub_079f680(Unk_GetLevelMgr(), 0xd006e7b5);
    auto* node = sub_0832af0(sub_0834f10(g_164a780), 0x96414b8e);
    void* renderer = &at<char>(host, 0x10);
    int& top = at<int>(host, 0xd28);
    if (!Unk_NetIsNetGame()) {
        sub_079f680(Unk_GetLevelMgr(), StringToStringId(reinterpret_cast<char*>(g_15d5d40 + 0x6640), true));
        if (!level || !node || !sub_0837a60(node))
            at<int>(host, 0x28b0) = 0;
    } else {
        auto special = [&]() {
            return sub_0310600(host, 0x69e10dad) || sub_0310600(host, 0x510aaee9) ||
                   sub_0310600(host, 0x394523e7) || sub_0310600(host, 0xee2e22e7);
        };
        bool darken = sub_0310600(host, 0x85d761b5) || !sub_0310600(host, 0x00bdd724) || special();
        void* page = sub_0309370(host);
        bool solid = (page && (at<uint32_t>(page, 0xa8) & 0x20000000)) || !g_15c2610 ||
                     (top >= 0 && at<uint32_t>(page, 0x10) == 0x9e1863b1);
        float& alpha = at<float>(host, 0x28a0);
        float step = at<float>(g_156a480, 0x138)*4.f;
        alpha += darken ? step : -step;
        if (alpha < 0.f) alpha = 0.f;
        if (alpha > 1.f) alpha = 1.f;

        if (level && node && sub_0837a60(node)) {
            auto band = [&](float y0, float y1, float a0, float a1, bool textured = false,
                            void* texture = nullptr, bool flip = false, float rgb = 0.f, float inset = 0.f) {
                Unk_HudVertex v[4];
                for (int i = 0; i < 4; ++i) {
                    bool right = i == 1 || i == 2;
                    v[i].m_pos[0] = right ? 1280.f : 0.f;
                    v[i].m_pos[1] = i < 2 ? y0 : y1;
                    v[i].m_pos[2] = 0;
                    v[i].m_uv = {right ? 1.f - inset : inset, (i >= 2) != flip ? 1.f : 0.f};
                    v[i].m_color0.m = _mm_setr_ps(rgb, rgb, rgb, i < 2 ? a0 : a1);
                }
                Unk_HudQuad quad;
                sub_0af7f30(&quad, v, v+1, v+2, v+3);
                if (textured)
                    sub_031d6a0(renderer, win, texture, &quad);
                else
                    sub_031c2b0(renderer, win, 9, &quad);
            };
            if (solid) {
                band(720, 0, 1, 1);
            } else {
                float a = alpha;
                band(640, 520, 1, a);
                band(720, 640, 1, 1);
                band(200, 520, a, a);
                band(80, 200, 1, a);
                band(0, 80, 1, 1);
                void* texture = at<int>(host, 8) == 5 ? nullptr : g_16e6300.sub_0994640("logo/background_mp");
                auto* record = special() ? sub_03fafe0(g_15d5d40) : nullptr;
                if (record) {
                    texture = g_16e6300.sub_0994640(at<const char*>(record, 0x10));
                    band(720, 0, alpha, alpha, true, texture, true, 0.3f);
                } else if (texture) {
                    band(720, 0, alpha, alpha, true, texture, false, 1.f, 0.001f);
                }
            }
        }
    }

    sub_031c0e0(renderer, xform->m[4], 0);
    bool small = g_179f820.field_0c < 720 && at<uint32_t>(stacked(host, top), 0x10) == 0x8917d4ad;
    if (slot<bool (*)(void*)>(host, 0)(host) && at<float>(host, 0xd48) > 0) {
        // [V] Guard at 0x158d3a0. The calculation below uses a constant even on small displays.
        static float initialScale = small ? 0.3f : 0.85f;
        (void)initialScale;
        int opacity = int(at<float>(host, 0xd48)*0.85f*255.f);
        if (opacity < 0) opacity = 0;
        if (opacity > 255) opacity = 255;
        Unk_MenuRect rect(0, 0, 1280, 720);
        sub_031c120(renderer, win, &rect, uint32_t(opacity) << 24);
    }

    bool modal = slot<bool (*)(void*)>(host, 0)(host);
    uint32_t flags = at<uint32_t>(stacked(host, top), 0xa8);
    float target = 0;
    if (!modal || small || (flags & 0x40000000)) {
        bool suppress = flags & 0x2000;
        int state = at<int>(host, 8);
        if (state == 0 || state == 5)
            return;
        if (state == 7 || state == 8) {
            void* other = stacked(host, top + (state == 7 ? -1 : 1));
            bool otherSuppress = at<uint32_t>(other, 0xa8) & 0x2000;
            if (otherSuppress && suppress)
                return;
            if (!suppress)
                target = otherSuppress ? 1.f : xform->m[1];
        } else if (!suppress) {
            target = xform->m[1];
        }
    }
    if (!at<bool>(host, 0xd4c)) {
        at<float>(host, 0xd44) = target;
        at<bool>(host, 0xd4c) = true;
    }
}

// @func 0x00316c60
void sub_0316c60(void* host, Unk_WindowContext* win, const Unk_14a7e40* page, const Unk_14a7e40* other)
{
    Unk_MenuColorXform xform;
    alignas(8) uint8_t context[0x50];
    sub_0315c20(context, host, &xform);
    bool current = (page->m_a8 & 0x1000000) != 0;
    bool previous = other && (other->m_a8 & 0x1000000);
    if (!current && !previous)
        return;
    float alpha = 1.0f;
    if (other && current != previous) {
        float t = at<float>(host, 0xd2c);
        float v = current ? t + t - 1.0f : t * -2.0f + 1.0f;
        // The unordered comparison also leaves alpha at 1.
        if (v <= 1.0f) {
            if (v <= 0.0f)
                return;
            alpha = v;
        }
    }
    at<float>(context, 0x18) = alpha;
    auto* overlay = static_cast<Unk_14a7e40*>(findPage(host, 0xd7bffebe));
    sub_02fb5a0(win, reinterpret_cast<const Unk_02f9ba0*>(context), overlay, 1.0f);
}

// @func 0x00316e10
void sub_0316e10(void* host, int state)
{
    int top = at<int>(host, 0xd28);
    auto* page = static_cast<Unk_14a7e40*>(stacked(host, top));
    if (!page)
        return;
    setPageState(stacked(host, ptrdiff_t(top) + (state == 7 ? -1 : 1)), 0, 0);
    page->vf_98(true, false);
    if (state == 7)
        page->vf_a8();
    closePopup(host);
    sub_0314730(host);
    sub_0310650(host, 1, at<uint32_t>(stacked(host, at<int>(host, 0xd28)), 0x10));
}

// @func 0x00316fd0
void sub_0316fd0(void* host, uint32_t id)
{
    if (id == 0x453470dd)
        return;
    auto* page = static_cast<Unk_14a7e40*>(findPage(host, id));
    if (!page)
        return;
    uint8_t allow = 1;
    for (ptrdiff_t i = 0; i < at<int>(host, 0x2268); ++i) {
        Handler& h = at<Handler>(host, 0x2270 + 0x18*i);
        if (h.id == id && h.function) {
            Unk_0316fd0 event = {5, id, h.user, 0, 1, 0};
            h.function(&event.event);
            allow &= event.field_11;
        }
    }
    page->m_e9 = !(allow & 1);
}

// @func 0x003170c0
uint32_t sub_03170c0(const void* host)
{
    void* page = at<void*>(host, 0x858);
    return page ? at<uint32_t>(page, 0x10) : 0;
}

// @func 0x003170e0
bool sub_03170e0(void* host, uint32_t id)
{
    void* page = findPage(host, id);
    if (!page)
        return false;
    void*& popup = at<void*>(host, 0x858);
    if (popup) {
        setPageState(popup, 0, 0);
        sub_0310650(host, 3, at<uint32_t>(popup, 0x10));
    } else {
        at<int>(host, 0x868) = 0;
    }
    sub_030f3a0(18);
    popup = page;
    setPageState(stacked(host, at<int>(host, 0xd28)), 0, 0);
    setPageState(popup, 1, 0);
    if (!popup)
        return false;
    sub_0310650(host, 0, at<uint32_t>(popup, 0x10));
    sub_0310650(host, 1, at<uint32_t>(popup, 0x10));
    notifyPageSound();
    startPageSound(page);
    return true;
}

// @func 0x00317300
uint32_t sub_0317300(const void* host)
{
    int top = at<int>(host, 0xd28);
    return top < 0 ? 0 : at<uint32_t>(stacked(host, top), 0x10);
}

// @func 0x00317320
uint32_t sub_0317320(const void* host)
{
    if (at<int>(host, 8) != 7)
        return 0;
    int top = at<int>(host, 0xd28);
    return top > 0 ? at<uint32_t>(stacked(host, top - 1), 0x10) : 0;
}

// @func 0x00317340
void* sub_0317340(const void* host)
{
    return at<void*>(host, 0x870);
}

// @func 0x00317350
bool sub_0317350(void* host, uint32_t id)
{
    void* page = findPage(host, id);
    if (!page)
        return false;
    int& top = at<int>(host, 0xd28);
    // Original tests the upper bound unsigned even though the next test is signed.
    for (uint32_t i = 0; i < static_cast<uint32_t>(top); ++i) {
        if (stacked(host, i) != page)
            continue;
        if (top < 2)
            return false;
        at<uint32_t>(host, 0x2b88) = at<uint32_t>(stacked(host, top), 0x10);
        void** slot = &at<void*>(host, 0x870 + ptrdiff_t(top)*8);
        while (*slot != page) {
            *slot = stacked(host, top);
            slot = &at<void*>(host, 0x868 + ptrdiff_t(top)*8);
            --top;
        }
        return true;
    }
    return false;
}

// @func 0x00317430
void sub_0317430(void* host, Unk_WindowContext* win, uint32_t id, const float* offset, float alpha)
{
    if (at<int>(g_158d680, 8))
        return;
    void* page = findPage(host, id);
    if (!page)
        return;

    Unk_MenuColorXform xform;
    xform.m[4] = alpha;
    alignas(8) uint8_t context[0x50];
    sub_0315c20(context, host, &xform);
    context[0x44] = 1;
    Unk_MenuColorXform translation;
    translation.m[8] = offset[0];
    translation.m[9] = offset[1];
    sub_031ac90(&at<Unk_MenuColorXform>(context, 8), &translation);

    int action = sub_0314900(host, false, 0, nullptr);
    if (action != 1 && action != 2 && action != 5)
        action = 0; // 0x10caff0 maps 1..5 to {1,2,0,0,5}
    setPageState(page, 1, 0);
    alignas(8) uint8_t event[0x18];
    at<void*>(event, 0) = host;
    at<int>(event, 8) = action;
    at<uint32_t>(event, 0xc) = at<uint32_t>(g_156a480, 0x138);
    event[0x10] = 0;
    slot<void (*)(void*, void*)>(page, 0x30)(page, event);

    // INFERRED: three consecutive scratch records, only the observed fields initialized.
    alignas(16) uint8_t scratch[0x320];
    for (int i = 0; i < 3; ++i) {
        uint8_t* record = scratch + 0x108*i;
        at<int>(record, 0) = 0;
        at<int>(record, 4) = 0;
        at<int>(record, 8) = 0;
        at<int>(record, 0x10) = 0;
    }
    sub_02f7390(page, context, scratch);
    DrawControls(page, win, context);
}

// @func 0x00317670
void sub_0317670(void* host, uint32_t id)
{
    if (void* page = findPage(host, id))
        at<int>(page, 0xf0) = 2;
}

// @func 0x003176b0
void sub_03176b0(void* host)
{
    float& value = at<float>(host, 0xd50);
    float& target = at<float>(host, 0xd54);
    float& rate = at<float>(host, 0xd58);
    uint32_t& stamp = at<uint32_t>(host, 0xd5c);
    float dt = at<float>(g_156a480, 0x138);
    if (target > value && rate > 0) {
        value += dt * rate;
        if (value >= target) {
            value = target;
            stamp = g_156a480->field_130;
            at<uint8_t>(host, 0xd4d) = sub_0317300(host) == 0x8669062b;
        }
    } else if (value > target && rate < 0) {
        value += dt * rate;
        if (target >= value) {
            value = target;
            rate = 0;
        }
    } else {
        if (value != 1.0f)
            return;
        if (int32_t(stamp + 300) <= int32_t(g_156a480->field_130)) {
            target = 0;
            rate = -2;
            uint32_t page = sub_0317300(host);
            if (page == 0xc33f4a99)
                sub_030e8b0(host, 0x8669062b, 0, 0);
            else if (page == 0x8669062b)
                sub_030e8b0(host, 0xc33f4a99, 0, 0);
        }
    }
    for (int i = 0xc70; i <= 0xc78; i += 4)
        menuSetting(i, (1.0f - value) * 0.7f, 1.0f, 0x47f, 0);
}

// @func 0x00317ab0
bool sub_0317ab0(void* host, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    at<uint8_t>(host, 0x2b85) = 1;
    void* p = at<void*>(host, 0x1478);
    setSaveDialog(p, id, a, 0x11d8e78a, c, 0x1519fa3d, e ? e : (c == 0 ? 0x576ed245 : 0xd75be949), c != 0, b, d);
    return sub_030e8b0(host, 0x719e9fec, 0, 0);
}

// @func 0x00317b20
bool sub_0317b20(void* host, uint32_t id, Callback fn, void* user)
{
    at<uint8_t>(host, 0x2b85) = 1;
    return showWaitPopup(host, id, fn, user);
}

// @func 0x00317c00
bool ShowCountdownPopup(void* host, uint32_t id, int seconds, uint32_t a, uint32_t b, Callback fn, void* user)
{
    at<uint32_t>(host, 0x1654) = a;
    at<uint32_t>(host, 0x1658) = b;
    if (void* page = findPage(host, 0x453470dd))
        at<uint8_t>(page, 0xe9) = b == 0;
    void* data = at<void*>(host, 0x15f8);
    at<uint32_t>(data, 8) = id;
    sub_03246e0(data, seconds);
    int& count = at<int>(host, 0x2268);
    Handler* handlers = &at<Handler>(host, 0x2270);
    // Q14: the index is declared first and the result chosen with a conditional (register order).
    ptrdiff_t i = 0;
    Handler* found = nullptr;
    for (; i < count; ++i) {
        Handler* h = handlers + i;
        found = h->id != 0x453470dd ? found : h; // last matching entry wins
    }
    if (!found) {
        RECON_ASSERT(count < 65, "m_numPageEventHandlers < kMaxPageEventHandlers", HOST_FILE, "ShowCountdownPopup", 0x11f6);
        // Original proceeds even when the trap returns without reducing count.
        found = &at<Handler>(host, 0x2270 + ptrdiff_t(count++)*0x18);
    }
    found->id = 0x453470dd;
    found->function = fn;
    found->user = user;
    return sub_030e8b0(host, 0x453470dd, 0, 0);
}

// @func 0x00317d30
bool ShowProgressPopup(void* host, uint32_t id, int* value, Callback fn, void* user)
{
    void* data = at<void*>(host, 0x1600);
    at<uint32_t>(data, 8) = id;
    sub_0324790(data, value);
    int& count = at<int>(host, 0x2268);
    Handler* handlers = &at<Handler>(host, 0x2270);
    // Q14: the index is declared first and the result chosen with a conditional (register order).
    ptrdiff_t i = 0;
    Handler* found = nullptr;
    for (; i < count; ++i) {
        Handler* h = handlers + i;
        found = h->id != 0x1d84d11e ? found : h; // last matching entry wins
    }
    if (!found) {
        RECON_ASSERT(count < 65, "m_numPageEventHandlers < kMaxPageEventHandlers", HOST_FILE, "ShowProgressPopup", 0x1215);
        // Original proceeds even when the trap returns without reducing count.
        found = &at<Handler>(host, 0x2270 + ptrdiff_t(count++)*0x18);
    }
    found->id = 0x1d84d11e;
    found->function = fn;
    found->user = user;
    return sub_030e8b0(host, 0x1d84d11e, 0, 0);
}

// @func 0x00317e10
bool sub_0317e10(const void* host, const void* page)
{
    for (int i = 0; i < at<int>(host, 0xd28); ++i)
        if (stacked(host, i) == page)
            return true;
    return false;
}

// @func 0x00317e40
void sub_0317e40()
{
    // Original consists of a single ret.
}

// @func 0x00317e50
void sub_0317e50(void* host, bool first)
{
    uint32_t* pSrc = first ? &at<uint32_t>(host, 0xd68) : &at<uint32_t>(host, 0xd6c);
    at<uint32_t>(host, 0xd70) = *pSrc;
}

// @func 0x00317e70
void sub_0317e70(void*, void* host)
{
    at<uint8_t>(host, 0xf85) = 0;
}

// @func 0x00317e80
void sub_0317e80(void* host)
{
    at<uint32_t>(host, 0xd80) = at<uint32_t>(g_156a488, 0x2f30);
}

// @func 0x00317ea0
void AddControlClickedHandler(void* host, uint32_t id, Callback fn, void* user)
{
    int& count = at<int>(host, 0x1660);
    RECON_ASSERT(count < 128, "m_numControlClickedHandlers < kMaxControlClickedHandlers",
                 HOST_FILE, "AddControlClickedHandler", 0x12fd);
    if (count < 128) {
        Handler& h = at<Handler>(host, 0x1668 + 0x18*ptrdiff_t(count++));
        h.id = id;
        h.function = fn;
        h.user = user;
    }
}

// @func 0x00317f40
void sub_0317f40(void* host, uint32_t id, Callback fn, void* user)
{
    int& count = at<int>(host, 0x2268);
    if (count < 65) {
        Handler& h = at<Handler>(host, 0x2270 + 0x18*ptrdiff_t(count++));
        h.id = id;
        h.function = fn;
        h.user = user;
    }
}

// @func 0x00317f80
void* sub_0317f80(void*, uint32_t id, uint32_t* first, uint32_t* second)
{
    auto* settings = reinterpret_cast<uint8_t*>(g_156a488);
    void* result;
    switch (id) {
    case 0x014d5f0d:
        *first = 0x28d4cff0;
        *second = 0x45e05b47;
        return settings + 0x2f48;
    case 0x19d81965: result = settings + 0x33e8; break;
    case 0x1d1904d2: result = settings + 0x33f0; break;
    case 0xb0823807: result = settings + 0x2f4c; break;
    case 0xe998f3f7: result = settings + 0x2f38; break;
    case 0xed59ee40: result = settings + 0x2f40; break;
    default:
        switch (id) {
        case 0x04ea4379: result = settings + 0x2ec4; break;
        case 0x1fd9c44d: result = settings + 0x2ec8; break;
        case 0x218dc76b: result = settings + 0x2ec0; break;
        case 0x346ae9ca: result = reinterpret_cast<uint8_t*>(&g_181dc20) + 0x140; break;
        case 0x35aaa32a: result = settings + 0x2eb8; break;
        case 0x37ab373a: result = settings + 0x350c; break;
        case 0x7337f79f: result = settings + 0x2ebc; break;
        case 0x7bb6fcea: result = settings + 0x3510; break;
        case 0x907b8e2d: result = settings + 0x3508; break;
        case 0x92d9442c: result = g_158bf10 + 0x74; break;
        case 0x9a7ea6e5: result = settings + 0x2f64; break;
        case 0xb7d6ac06: result = g_181a770 + 0x7e4; break;
        case 0xc1465d7c: result = settings + 0x33e0; break;
        case 0xcd9335b9: result = settings + 0x33f8; break;
        case 0xdc96b2e4: result = settings + 0x2eb4; break;
        case 0xe8bf2b93: result = settings + 0x2eb0; break;
        default: return nullptr;
        }
        *first = 0x32066ec9;
        *second = 0xd1831446;
        return result;
    }
    *first = 0xf52b2ef9;
    *second = 0x3fd92158;
    return result;
}

// @func 0x003182b0
void* sub_03182b0(void*, uint32_t id, float* low, float* high)
{
    *low = 0.0f;
    *high = 1.0f;
    void* result = nullptr;
    switch (id) {
    case 0x1abac2d6:
        result = g_15ea780 + 0x20;
        break;
    case 0xb8580b40:
        *low = 0.2f;
        result = g_181a770 + 0x6b8; // through GOT 0x1512a80
        break;
    }
    return result;
}

// @func 0x003182f0
void sub_03182f0(uint32_t* p, uint32_t id, uint32_t value)
{
    p[0] = id;
    p[1] = value ? value : 0x99ab57c2;
    p[2] = 0;
}

// Screen wipe with an opaque centre and two 400-pixel gradient edges.
// @func 0x00318310
void sub_0318310(void* host, Unk_WindowContext* win, bool forward)
{
    float w = g_179f820.field_08, h = g_179f820.field_0c;
    float span = w + 400.f + 200.f;
    float t = at<float>(host, 0xd2c);
    float x = forward ? powf(t, 1.5f)*span : -(powf(1.f-t, 1.5f)*span);
    float low = x - 200.f;
    float far = x + w;
    float right = far + 200.f;
    auto strip = [&](float a, float b, float c, float d, float leftAlpha, float rightAlpha) {
        Unk_HudVertex v[4];
        float xs[] = {a, b, c, d};
        for (int i = 0; i < 4; ++i) {
            v[i].m_pos[0] = xs[i];
            v[i].m_pos[1] = i < 2 ? 0.f : h;
            v[i].m_pos[2] = 0;
            v[i].m_uv = {0, 0};
            v[i].m_color0.m = _mm_setr_ps(0, 0, 0, i == 0 || i == 3 ? leftAlpha : rightAlpha);
        }
        Unk_HudQuad quad;
        sub_0af7f30(&quad, v, v+1, v+2, v+3);
        sub_031c2b0(&at<char>(host, 0x10), win, 9, &quad);
    };
    strip(x-400, x, low, low-400, 0, 1);
    strip(x, right, far, low, 1, 1);
    strip(right, right+400, far+400, far, 1, 0);
}

// @func 0x00318720
void sub_0318720(void* host)
{
    Unk_AllocContext allocator = {0x13};
    PushAllocator(&allocator, "", 0, "");
    for (ptrdiff_t i = 0; i < at<int>(host, 0x850); ++i) {
        if (void* page = at<void*>(host, 0x3a0 + 8*i))
            slot<void (*)(void*)>(page, 0x28)(page);
    }
    __builtin_memset(static_cast<uint8_t*>(host) + 0x3a0, 0, 0x4b4);
    sub_02fcb30();
    void*& p = at<void*>(host, 0x28a8);
    if (p) {
        slot<void (*)(void*)>(p, 0x28)(p);
        p = nullptr;
    }
    PopAllocator();
}

// DC data source factory. [V] Two settings lookups are inlined in the image.
// Sizes below include uninitialised derived fields and trailing arrays.
namespace {
using MenuPage = Unk_14a7e40;

// [V] Each vf_30 call gets a fresh copy. Only bytes 0..0x10 are initialised.
void updateMenuPage(MenuPage* page, void* host, int action, float dt, bool repeat = false)
{
    struct Update { void* host; int action; float dt; bool repeat; };
    Update event{host, action, dt, repeat};
    page->vf_30(&event);
}

Unk_NdMessageManager* hostMessages()
{
    return at<Unk_NdMessageManager*>(&g_1524a70, 0x78);
}

Unk_MoviePlayer* hostMovie()
{
    return reinterpret_cast<Unk_MoviePlayer*>(g_1520720);
}

void lockInput(int offset = 0xe50, int priority = 2)
{
    sub_0a44aa0(&at<Unk_Joypad>(g_156a480, offset), true, priority);
}

bool promptPending()
{
    return g_saveMgr.field_1a8 && g_181a770[0x7db] && !at<int>(g_181a770, 0x7dc) && g_181a770[0x7e0];
}

void applyStory(const Unk_SaveStoryId& story, int mode)
{
    // [I] Same four-byte nontrivial value under both provisional TU names.
    const auto& slotId = reinterpret_cast<const Unk_SaveSlot&>(story);
    if (mode)
        CreateFromGameState(g_saveMgr.sub_080b890(), mode, slotId, -1, false);
    ApplyToGameState(g_saveMgr.sub_080b890(), slotId);
}

void openMenuFromGame(void* host)
{
    auto* clock = g_156a480;
    int pad = Unk_NetIsNetGame() && sub_0411e40(&g_1520050);
    bool pressed = (at<uint8_t>(g_156a480, 0x901 + pad*0x310) & 0x10) || (at<uint8_t>(clock, 0x768) & 8);
    if (promptPending()) {
        at<int>(g_181a770, 0x7dc) = 1;
        sub_03147d0(g_158d680, 0x9c60c685, 0x075bc82d, 0xc2fdb5f6, 0x0260a263, 0xb0783a74, 0);
        pressed = false;
    }
    if (at<int>(host, 0xd34) || (at<bool>(g_156a488, 0x2e81) && (at<uint8_t>(clock, 0x911) & 0x40)))
        pressed = false;

    bool blocked = g_1519a60[0x20] || at<int>(g_16970f0, 0xf7c);
    bool restricted = slot<bool (*)(void*)>(g_156a488, 0x10)(g_156a488);
    auto* node = sub_0834370(g_164a780);
    if (!node || sub_06473d0() || restricted || blocked)
        pressed = false;
    for (; node; node = sub_0835930(g_164a780, node)) {
        auto* def = at<void*>(node, 0xd0);
        if (def && at<uint32_t>(def, 4) == 0x6ab1147d) {
            pressed = false;
            break;
        }
    }
    if (at<float>(g_156a480, 0xa8) == 0 && !at<bool>(hostMessages(), 0x98))
        pressed = false;
    if (Unk_NetIsNetGame() && at<int>(g_15d5d40, 0x57a8) != 3)
        pressed = false;
    if (sub_0610d70(reinterpret_cast<Unk_GameHud*>(g_15ff120)) || !pressed)
        return;

    if (hostMovie()->vf_38()) {
        for (auto* n = sub_0834370(g_164a780); n; n = sub_0835930(g_164a780, n)) {
            uint32_t movieId = at<uint32_t>(at<void*>(n, 0xd0), 0xc);
            if (movieId) {
                auto* movie = sub_0bc4d50(movieId, Unk_MovieDcModule(), nullptr);
                if (movie && (at<uint8_t>(movie, 0x1c) & 2)) {
                    hostMovie()->vf_18(true);
                    return;
                }
            }
        }
    }
    uint32_t now = g_156a480->field_130;
    if (hostMovie()->vf_38())
        at<int>(host, 0xd3c) = 0;
    int top = at<int>(host, 0xd28);
    bool reset = at<int>(host, 0xc) != 1 || int32_t(now - at<uint32_t>(host, 0xd38)) > 4500 ||
                 (top && (at<uint8_t>(stacked(host, top), 0xa8) & 8));
    sub_0309060(host, 1, reset);

    auto* messages = reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10);
    auto*& list = at<Unk_MenuDataSource*>(host, 0x1498);
    if (sub_0842aa0(messages) == 0x9251b270 && list) {
        int value = at<int>(at<void*>(g_15ff120, 0x568), 0x26c4);
        if (value > 0) {
            SetStatBit(g_15eed78, value & 31, sub_0be8750(0xf14ce6d1, value >> 5, true));
            list->vf_028();
            for (int i = 0; i <= list->vf_050(); ++i) {
                if (list->vf_078(i, 0) == uint32_t(value)) {
                    auto* current = list;
                    current->vf_008(sub_031e3f0(current, i));
                    break;
                }
            }
            sub_0841d70(messages, 0x9251b270);
            sub_030e8b0(host, 0x643cf66e, 0, 0);
            sub_030e8b0(host, 0x87d02607, 0, 0);
        }
    }
    at<int>(host, 0x2890) = 0;
    sub_0309250(host, 3);
}

void updateActiveMenu(void* host, MenuPage* page, float dt)
{
    bool repeat = false;
    int action = sub_0314900(host, true, 0, &repeat);
    lockInput();
    auto*& popup = at<MenuPage*>(host, 0x858);
    MenuPage* active = popup ? popup : page;
    if (promptPending()) {
        at<int>(g_181a770, 0x7dc) = 1;
        void* source = at<void*>(g_158d680, 0x1478);
        at<uint32_t>(source, 8) = 0x9c60c685;
        memcpy(&at<char>(source, 0x10), g_10ca980, 32);
        sub_030e8b0(g_158d680, 0x719e9fec, 0, 0);
        action = 0;
    }
    if ((action == 7 || g_1a92110.sub_0c0a7b0()) && at<int>(host, 0xc) == 1 && !popup && sub_02f8290(page)) {
        if (page->m_id != 0x8917d4ad || sub_0314640(host, 0))
            sub_0309250(host, 5);
        return;
    }
    if (action == 6 && !active->vf_68() && !active->vf_70()) {
        if (popup) {
            if (popup->m_dc)
                HandleControlClicked(host, popup->m_dc, 0);
            else if (sub_02f8220(popup))
                closePopup(host);
            sub_0310650(host, 6, page->m_id);
        } else if (sub_02f8220(page)) {
            if (page->m_id != 0x8917d4ad || sub_0314640(host, 1))
                sub_030f940(host, true);
        } else {
            updateMenuPage(page, host, 6, dt);
        }
        return;
    }
    if (!at<int>(host, 0xc)) {
        auto* rec = g_158d388;
        bool playing = rec && g_158d390 && rec->m_pProcess && rec->m_pProcess->field_8c == g_158d390;
        sub_0723b60(&g_1622210, playing ? 0xa71b5c3e : 0);
    }
    if (popup) {
        updateMenuPage(popup, host, action, dt);
        if (popup) {
            sub_0310650(host, 6, popup->m_id);
            if (popup && popup->m_id == 0x453470dd && sub_0324710(at<void*>(host, 0x15f8))) {
                closePopup(host);
                HandleControlClicked(host, at<uint32_t>(host, 0x1654), 0);
            }
        }
        updateMenuPage(page, host, 0, dt);
    } else if (page->m_a8 & 0x1000000) {
        auto* overlay = at<MenuPage*>(host, 0x870);
        updateMenuPage(overlay, host, overlay->m_08 ? action : 0, dt);
        updateMenuPage(page, host, page->m_08 ? action : 0, dt);
    } else {
        bool fading = at<bool>(host, 0x288c);
        updateMenuPage(page, host, fading ? 0 : action, dt, !fading && repeat);
    }
    sub_0310650(host, 6, page->m_id);
}

void updateMenuMovie(void* host)
{
    lockInput(0xe50, 5);
    lockInput(0x1160, 5);
    int action = sub_0314900(host, true, 0, nullptr);
    bool& shown = at<bool>(host, 0x2b84);
    if (action == 5 || action == 6) {
        if (action == 6)
            at<int>(host, 0x2b80) = -1;
        hostMovie()->vf_18(true);
    } else if (action == 7) {
        alignas(16) uint8_t info[0x220];
        sub_07033f0(info, 0x058c5e13, 0);
        sub_0a80bb0(reinterpret_cast<Unk_ProcessSpawnInfo*>(info), nullptr);
        if (shown) {
            sub_0841d70(hostMessages(), 0x122da634);
            shown = false;
        } else {
            sub_0841560(hostMessages(), 0x122da634);
            shown = true;
        }
    }
    if (hostMovie()->vf_38())
        return;

    bool alternate = hostMovie()->vf_68() == 0xd5afe532 && !hostMovie()->vf_70() && at<bool>(g_156a488, 0x33e4);
    uint32_t id = 0xf5bca6c5;
    if (!alternate) {
        int which = at<int>(host, 0x2b80);
        if (which < 0)
            return sub_0309250(host, 12);
        auto* source = at<Unk_MenuDataSource*>(host, which ? 0x1458 : 0x1450);
        int index = sub_031e3f0(source, source->vf_000());
        if (index == source->vf_050())
            return sub_0309250(host, 12);
        source->vf_008(sub_031e3f0(source, index + 1));
        index = sub_031e3f0(source, source->vf_000());
        id = StringToStringId(source->vf_058(index, 5), true);
    }
    const void* entry = sub_0bc4d50(id, Unk_MovieDcModule(), nullptr);
    if (!sub_078dba0(at<const char*>(entry, 0x40)) || !sub_078dcf0("sp"))
        return sub_0309250(host, 12);
    if (!hostMovie()->Start(id, !alternate && at<bool>(g_156a488, 0x33e4), true))
        sub_0309250(host, 12);
    shown = false;
    at<int>(host, 0xd7c) = 2;
}
} // namespace

// [N] RunState at 0x312ea1. [I] Events 0..3 are entry, update, draw and exit.
// @func 0x00310b00
void RunState(void* host, Unk_WindowContext* win, int event)
{
    int& top = at<int>(host, 0xd28);
    auto* page = static_cast<MenuPage*>(stacked(host, top));
    if (!page)
        return;

    int& state = at<int>(host, 8);
    int& mode = at<int>(host, 0xc);
    float& time = at<float>(host, 0xd2c);
    float& rate = at<float>(host, 0xd30);
    int& slotId = at<int>(host, 0xd74);
    bool& intro = at<bool>(host, 0x288c);
    float dt = at<float>(g_156a480, 0x138);
    at<int>(host, 0x2890) = 0;
    auto blackout = [&](float opacity = 1.f) {
        Unk_MenuRect rect(0, 0, 1280, 720);
        int a = int(opacity * 255);
        if (a < 0) a = 0;
        if (a > 255) a = 255;
        sub_031c120(&at<char>(host, 0x10), win, &rect, uint32_t(a) << 24);
    };
    auto draw = [&](float alpha = 1.f) {
        Unk_MenuColorXform xform;
        xform.m[4] = alpha;
        sub_0314c80(host, win, &xform);
    };
    auto clamp = [](float f) { return f > 0.f ? (f < 1.f ? f : 1.f) : 0.f; };
    switch (state) {
    case 0:
        if (event == 0) {
            sub_0314730(host);
            if (mode == 1)
                at<uint32_t>(host, 0xd38) = g_156a480->field_130;
        } else if (event == 1) {
            sub_03147b0(host, 0);
            openMenuFromGame(host);
        } else if (event == 3) {
            at<int>(host, 0xd3c) = 0;
        }
        break;

    case 1:
        if (event == 0) {
            auto old = sub_0810ac0();
            if (old.m_value == g_1647abc.m_value)
                sub_0810aa0(g_1647ac0);
            if (at<int>(host, 0x2888) >= 2) {
                g_saveMgr.Request(3, g_1647abc, -1, 0, 0, -1, false);
                if (g_1590223)
                    g_1590223 = 0;
                else
                    g_saveMgr.sub_080a520();
                if (old.m_value != sub_0810ac0().m_value)
                    sub_030f5f0(g_158d680, 0xcd71823a, sub_030f190, nullptr);
                sub_0309060(host, 0, 1);
                sub_0309250(host, 4);
            }
            if (!g_saveMgr.sub_080b130(2))
                sub_0309250(host, 4);
        } else if (event == 1) {
            int result = g_saveMgr.sub_080b130(2);
            int trophies = at<bool>(&g_15686f0, 0xd8) ? at<int>(&g_15686f0, 0) : 0;
            int request = g_saveMgr.sub_080b180();
            int amount = trophies + request + sub_0809670() - g_saveMgr.sub_080b880();
            if (result != 1 && amount > 0) {
                auto* text = &at<char>(host, 0xd85);
                sub_0be5380(&g_1a89460, text, 512, 0x9cb017ea, amount, 0);
                while (char* slash = strchr(text, '\\'))
                    *slash = '\n';
                sub_0309060(host, 0, 1);
                if (!g_saveMgr.sub_080b1c0() && g_1a89630.sub_0bea2a0()) {
                    sub_0309250(host, 4);
                    g_1590221 = 1;
                } else {
                    sub_0309250(host, 14);
                }
            } else if (result != 1) {
                sub_0309060(host, 0, 1);
                sub_0309250(host, 4);
            }
        } else if (event == 2) {
            blackout();
        } else if (event == 3 && at<int>(host, 0x2888) == 1) {
            g_saveMgr.sub_080ac10();
        }
        break;
    case 2:
        if (event == 1 && time > 3 && !g_saveMgr.IsBusy()) {
            sub_0309060(host, 0, 1);
            sub_0309250(host, 4);
        } else if (event == 2) {
            blackout();
            Unk_MenuColorXform style;
            style.m[0] = 1.25f;
            float bounds[] = {500, 500, 280, -280}, empty[4] = {};
            sub_031c850(&at<char>(host, 0x10), win, &style, sub_0be50f0(&g_1a89460, 0xd705c534),
                        bounds, 1, 1, 1, empty, false, false, false);
        }
        break;
    case 3:
        if (event == 0) {
            page->vf_98(true, false);
            rate = mode == 1 ? 4.f : 1.f;
            if (!at<bool>(g_156a488, 0x2e3d) && !at<bool>(g_156a488, 0x34e4))
                intro = false;
            if (mode == 1)
                sub_030f3a0(6);
        } else if (event == 1) {
            lockInput();
            updateMenuPage(page, host, 0, dt);
            if (time > (intro ? 6.5f : 1.f))
                sub_0309250(host, 12);
        } else if (event == 2) {
            if (mode) {
                auto xform = sub_0314f80(host, time, true);
                sub_0314c80(host, win, &xform);
            } else {
                draw(intro ? 0.f : 1.f);
                if (time < (intro ? 6.5f : 1.f))
                    blackout(intro ? 1.f - clamp((time-2.5f)*0.25f) : 1.f - time);
            }
        }
        break;
    case 4:
        if (event == 1) {
            at<bool>(Unk_GetGameIface(), 0x2e9a) = true;
            Level* level = sub_079f680(Unk_GetLevelMgr(), 0x02fe016e);
            bool ready = level && sub_079bb70(level);
            bool loaded = sub_07a0370(Unk_GetLevelMgr(), 0xd006e7b5);
            if (!at<void*>(&g_1a89460, 0x38) && loaded && (ready || Unk_NetIsNetGame()))
                sub_0309250(host, 3);
        } else if (event == 2) {
            blackout();
        }
        break;
    case 5: case 6:
        if (event == 0) {
            page->vf_98(false, false);
            rate = mode == 1 ? 4.f : 1.f;
            if (mode == 1 && !sub_0056a20(g_156a488, 2))
                sub_030f3a0(7);
            if (!mode && slotId >= 0)
                g_1519a60[1] = 1;
            sub_0310650(host, 4, page->m_id);
            closePopup(host);
        } else if (event == 1) {
            sub_03147b0(host, 0);
            lockInput();
            updateMenuPage(page, host, 0, dt);
            if (sub_0056a20(g_156a488, 0x4000) ? time > 2.f : (time > 1.f || !mode))
                sub_0309250(host, 0);
        } else if (event == 2) {
            sub_0315040(host, win, 0, 0, 0);
            if (mode) {
                auto xform = sub_0314f80(host, time, false);
                sub_0314c80(host, win, &xform);
            } else {
                draw();
                blackout();
            }
        } else if (event == 3) {
            sub_0ba1140(1);
            if (state == 6) {
                at<int>(host, 0xd7c) = 2;
                g_saveMgr.sub_080b170(false);
            }
        }
        break;
    case 7: case 8: {
        int dir = state == 7 ? 1 : -1;
        auto* other = static_cast<MenuPage*>(stacked(host, top - dir));
        if (event == 0) {
            if ((other->m_a8 | page->m_a8) & 0x400)
                rate = 4;
            else
                rate = (g_saveMgr.sub_080b1e0(-1) || Unk_NetIsNetGame()) ? 3.f : 1.5f;
            if (other->m_id == 0x37656388)
                rate = 1;
            other->vf_98(false, false);
            page->vf_98(true, false);
            setPageState(at<void*>(host, 0x870), 0, 0);
            if (state == 7)
                page->vf_a8();
            closePopup(host);
            if ((page->m_a8 & 0x200000) && !mode)
                at<bool>(host, 0x2895) = true;
        } else if (event == 1) {
            lockInput();
            if (time > 1.f)
                return sub_0309250(host, 12);
            updateMenuPage(other, host, 0, dt);
            updateMenuPage(page, host, 0, dt);
        } else if (event == 2) {
            alignas(8) uint8_t bytes[0x50];
            Unk_MenuColorXform xform;
            auto* context = static_cast<Unk_02f9ba0*>(sub_0315c20(bytes, host, &xform));
            sub_0315ca0(host, win, &at<Unk_MenuColorXform>(bytes, 8));
            uint32_t flags = other->m_a8 | page->m_a8;
            bool special = (flags & 0x600000) && !mode;
            sub_0316c60(host, win, page, other);
            sub_02fbd30(win, context, other, page, dir, time, 1);
            sub_0315040(host, win, special, (flags >> 22) & 1, 1);
        } else if (event == 3) {
            sub_0314730(host);
            sub_0310650(host, 1, at<uint32_t>(stacked(host, top), 0x10));
        }
        break;
    }

    case 9: case 10:
        if (event == 0) {
            int dataId = 12, kind = 0, arg = -1;
            if (state == 9) {
                RECON_ASSERTF(at<int>(g_156a488, 0x34c8), "g_pGameInfo->m_enableNpTrophies", HOST_FILE,
                              "RunState", 0xb5c, "Save data cannot be from another user on PS4, yet we THINK it is!");
                if (!at<int>(g_156a488, 0x34c8))
                    dataId = g_saveMgr.m_autoSaveDataId;
            } else {
                kind = slotId >= 0 ? 3 : at<bool>(host, 0xd78) ? 2 : 1;
                arg = slotId >= 0 ? slotId : -1;
            }
            bool ok = g_saveMgr.Request(1, sub_0810ac0(), dataId, 0, kind, arg, false);
            g_saveMgr.Request(1, g_1647ac0, 10, 0, 4, -1, false);
            if (!ok)
                sub_0309250(host, 12);
        } else if (event == 1) {
            int result = g_saveMgr.sub_080b130(2);
            if (result == 1)
                return;
            if (state != 10)
                return sub_0309250(host, 12);
            if (result == 2) {
                auto story = sub_0810ac0();
                applyStory(story, slotId >= 0 ? 0 : at<bool>(host, 0xd78) ? 2 : 1);
                sub_0309250(host, 6);
            } else {
                auto* source = at<void*>(host, 0x1470);
                at<uint32_t>(source, 8) = slotId >= 0 ? 0x66dac6c4 : 0x66bcb9ce;
                memcpy(&at<char>(source, 0x10), slotId >= 0 ? g_10ca940 : g_10ca960, 32);
                sub_030e8b0(host, 0x960d2b9d, 0, 0);
            }
        } else if (event == 2) {
            draw();
        }
        break;

    case 11:
        if (event == 0) {
            if (!g_saveMgr.Request(2, sub_0810ac0(), 12, 0, 0, -1, false))
                sub_0309250(host, 12);
        } else if (event == 1) {
            int result = g_saveMgr.sub_080b130(2);
            if (result == 1)
                return;
            if (result != 2)
                return sub_0309250(host, 12);
            if (mode) {
                if (!g_saveMgr.sub_080b170(true))
                    return sub_0309250(host, 12);
                sub_0842020(reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10), true);
                sub_0842020(reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10 + 0x1d0), true);
            } else {
                if (g_16107e0 && sub_0810ac0().m_value == g_1647ac0.m_value)
                    return sub_0309250(host, 12);
                if (g_16107e1 && sub_0810ac0().m_value == g_1647ac4.m_value) {
                    slotId = -1;
                    applyStory(sub_0810ac0(), 1);
                }
                g_1519a60[1] = 1;
                sub_030e8b0(host, 0x82d5c00b, 0, 0);
                sub_0309250(host, 6);
            }
        } else if (event == 2) {
            draw();
        }
        break;

    case 12:
        if (event == 1) {
            updateActiveMenu(host, page, dt);
        } else if (event == 2) {
            float alpha = intro ? clamp(time) : 1.f;
            if (time >= 1.f)
                intro = false;
            draw(alpha);
        } else if (event == 3 && !mode) {
            sub_0723b60(&g_1622210, 0);
        }
        break;
    case 13:
        if (event == 0) {
            sub_0723b60(&g_1622210, 0x8a503fd5);
            at<bool>(host, 0x2b84) = false;
            sub_0841d70(hostMessages(), 0x122da634);
        } else if (event == 1) {
            updateMenuMovie(host);
        } else if (event == 3) {
            sub_0723b60(&g_1622210, 0);
            hostMovie()->vf_18(true);
            sub_0841d70(hostMessages(), 0x122da634);
            at<int>(host, 0xd7c) = 20;
            at<bool>(host, 0x2b84) = false;
        }
        break;
    case 14:
        if (event == 0)
            at<bool>(host, 0xf85) = false;
        else if (event == 1 && !at<bool>(host, 0xf85))
            at<bool>(host, 0xf85) = true;
        else if (event == 2)
            blackout();
        break;
    }
}


namespace {
// [V] The two popup controls use distinct host data sources, with eight
// parameter words following a key and a four-byte gap.
void showHostPrompt(void* host, uint32_t key, const uint8_t* params, bool alternate = false)
{
    void* src = at<void*>(host, alternate ? 0x1470 : 0x1478);
    at<uint32_t>(src, 8) = key;
    memcpy(&at<char>(src, 0x10), params, 32);
    sub_030e8b0(host, alternate ? 0x960d2b9d : 0x719e9fec, 0, 0);
}

void resetHostRenderer()
{
    sub_031be40(g_158d680 + 0x10, nullptr, true, 0, 0xffffffff, 0, 0, 0, 1);
    sub_031bfc0(g_158d680 + 0x10);
}

void requestMainStory()
{
    g_saveMgr.Request(1, g_1647ac0, 10, 0, 4, -1, false);
}

void requestCurrentStory()
{
    auto story = sub_0810ac0();
    g_saveMgr.Request(1, story, g_saveMgr.m_autoSaveDataId, 0, 0, -1, false);
}

int selectedIndex(Unk_MenuDataSource* source)
{
    return sub_031e3f0(source, source->vf_000());
}

bool signedIn()
{
    return slot<bool (*)(void*)>(g_1524870, 0x38)(g_1524870);
}

void refreshSocialSignIn(bool reset)
{
    if (reset)
        g_151b7d4 = 1;
    at<int>(sub_03a6f50(g_15c1f80), 0x1df8) = 1;
    g_16e45e0.sub_098bc20(1);
    sub_030f5f0(g_158d680, 0xf48d50e8, sub_030f280, nullptr);
}

void activateMenuTask(void* host, uint32_t id)
{
    sub_030f880(host, sub_0832af0(sub_0834f10(g_164a780), id));
}

bool menuFlag(uint32_t mask)
{
    return sub_0056a20(g_156a488, mask);
}

void selectDemoTask(void* host, bool second)
{
    if (menuFlag(0x4000)) {
        g_1590220 = second;
        at<uint32_t>(g_156a488, 0x34f8) = second ? 0x2453e2d4 : 0x1756fe9a;
        sub_030e8b0(host, 0x0896f18b, 0, 0);
    } else if (menuFlag(0x40)) {
        activateMenuTask(host, second ? 0x0469f8a9 : 0xf9cf5c8c);
    } else if (menuFlag(0x80) || menuFlag(0x100)) {
        activateMenuTask(host, second ? 0x81bdc31c : 0xc584c0df);
    } else if (second) {
        RECON_ASSERTF(false, "false", HOST_FILE, "HandleControlClicked", 0x38b,
                      "Nothing connected to BUTTON_KIOSK_DEMO_TASK2");
    } else if (menuFlag(0x400)) {
        auto story = sub_0810ac0();
        sub_06489a0(0, reinterpret_cast<const Unk_StoryId&>(story), 0);
        activateMenuTask(host, 0x0ab5a12b);
    } else {
        RECON_ASSERTF(false, "false", HOST_FILE, "HandleControlClicked", 0x371,
                      "Nothing connected to BUTTON_KIOSK_DEMO_TASK1");
    }
}

void menuLanguage(void* host, int index)
{
    uint32_t row = at<uint32_t>(&g_1a89630, 0x54c + ptrdiff_t(index)*4);
    g_1a89630.sub_0be9f40(0, at<uint32_t>(&g_1a89630, ptrdiff_t(row)*64 + 8));
    if (g_1590221) {
        int amount = g_saveMgr.sub_080b180();
        if (at<bool>(&g_15686f0, 0xd8))
            amount += at<int>(&g_15686f0, 0);
        amount += sub_0809670();
        amount -= g_saveMgr.sub_080b880();
        char* text = &at<char>(host, 0xd85);
        sub_0be5380(&g_1a89460, text, 512, 0x9cb017ea, amount, 0);
        while (char* slash = strchr(text, '\\'))
            *slash = '\n';
        sub_0309250(host, 14);
    } else {
        requestMainStory();
        sub_030e8b0(host, 0x37656388, 0, 0);
        sub_0021b20();
    }
}

void notifyClick(void* host, uint32_t id, uint32_t arg)
{
    struct Click { int32_t id; uint32_t arg; void* user; };
    for (ptrdiff_t i = 0; i < at<int>(host, 0x1660); ++i) {
        auto& handler = at<Handler>(host, 0x1668 + i*0x18);
        if (!handler.id || handler.id == id) {
            Click click{int32_t(id), arg, handler.user};
            handler.function(&click.id);
        }
    }
    if (void* page = sub_0309370(host)) {
        auto* current = static_cast<Control*>(sub_02f63a0(page, sub_02f6c20(page)));
        if (current && current->sub_0338390() && current->sub_0338390()->m_10 == 30)
            return;
    }
    sub_030f3a0(0);
}
} // namespace

// [N] HandleControlClicked at 0x30a8e4. A return inside the switch skips
// handler notification. A break runs the common callback and sound path.
// @func 0x00309a00
void HandleControlClicked(void* host, uint32_t id, uint32_t arg)
{
    auto* control = static_cast<Control*>(sub_03092e0(host, id));
    if (control) {
        if (auto* settings = control->sub_0338390()) {
            uint32_t target = at<uint32_t>(settings, 0x58);
            if (target) {
                if (target == 0x8917d4ad)
                    target = menuFlag(0x400) ? 0x63b620a0 : at<uint32_t>(settings, 0x58);
                sub_030e8b0(host, target, 0, 0);
                return sub_030f3a0(0);
            }
        }
    }

    auto open = [&](uint32_t key) { sub_030e8b0(host, key, 0, 0); };
    auto data = [&](int off) { return at<Unk_MenuDataSource*>(host, off); };
    auto* global = g_158d680;
    auto& save = g_saveMgr;
    int& index = at<int>(host, 0xd74);
    bool& alternate = at<bool>(host, 0xd78);
    switch (id) {
    // Popup routing, including the eight quick-action buttons.
    case 0x11d8e78a: case 0x1519fa3d:
        if (auto* popup = at<MenuPage*>(host, 0x858)) {
            if (popup->m_id == 0x719e9fec) {
                closePopup(host);
                return HandleControlClicked(host, at<uint32_t>(data(0x1478), id == 0x11d8e78a ? 0x28 : 0x2c), 0);
            }
        }
        break;
    case 0x373f6916: return sub_030fe30(host, 0);
    case 0x33fe74a1: return sub_030fe30(host, 1);
    case 0x3ebd5278: return sub_030fe30(host, 2);
    case 0x3a7c4fcf: return sub_030fe30(host, 3);
    case 0x243b1fca: return sub_030fe30(host, 4);
    case 0x20fa027d: return sub_030fe30(host, 5);
    case 0x2db924a4: return sub_030fe30(host, 6);
    case 0x29783913: return sub_030fe30(host, 7);
    case 0x128aa55b: return HandleControlClicked(host, at<uint32_t>(host, 0x1658), 0);
    case 0x3daf73dd: case 0xf24ff299:
        g_1a92110.sub_0c0a900();
        closePopup(host);
        break;
    case 0x6ef5d551: case 0xa4919c2c:
        closePopup(host);
        break;
    case 0x38a05cbd: sub_030ff20(host); break;
    case 0xfc5ba05d: sub_030fcc0(host, false); return;
    case 0x27a8ce71:
        if (!sub_030fcc0(host, false))
            sub_030e8b0(host, 0x82d5c00b, 1, 0);
        break;
    case 0x96267efa:
        at<float>(host, 0xd54) = 1;
        at<float>(host, 0xd58) = 2*(1.f - at<float>(host, 0xd50));
        break;
    case 0x57485aac: open(slot<bool (*)(void*)>(host, 0)(host) ? 0x15ac7631 : 0xee61a6e7); break;
    case 0xc79a65b5: open(Unk_NetIsNetGame() ? 0xe665aaf8 : 0x8917d4ad); break;
    case 0x5af959ba: open(0x79c496d3); break;
    case 0xe8569a6d: open(0xc3815c33); break;
    case 0xf0f5c24e: open(0x8733caa1); break;
    case 0xae6f9dc9: open(0xf4ad4f1c); break;
    case 0xc46d754d:
        open(0x966f9777);
        return HandleControlClicked(host, 0xed9d8ae1, 0);
    case 0x267a0732: sub_030f5f0(host, 0xdffa83c3, sub_03096a0, nullptr); break;
    case 0xe4191a64: showHostPrompt(host, 0xfa5e9cfb, g_10ca640, true); break;
    case 0xfdcd24df: showHostPrompt(host, 0x0a4fb94e, g_10ca620, true); break;
    case 0xe9bf0e4a:
        return static_cast<Control*>(sub_03092e0(host, 0xef499093))->GetDataSource()->vf_038();
    case 0x459d1f91:
        if (control) {
            auto* src = control->GetDataSource();
            int value = src->vf_078(selectedIndex(control->GetDataSource()), 0);
            SetStatBit(g_15eed78, value & 31, sub_0be8750(0xf14ce6d1, value >> 5, true));
        }
        open(0x87d02607);
        break;

    // Menu options and volume defaults.
    case 0xfdef355a: menuLanguage(host, int32_t(arg)); break;
    case 0xfbccebea: {
        ptrdiff_t i = at<uint32_t>(host, 0x2890);
        at<float>(g_15ea780, 0x20 + 80*i) = 0.5f;
        at<int>(g_156a488, 0x33e8 + 4*i) = 0;
        at<int>(g_156a488, 0x33f0 + 4*i) = 0;
        at<int>(g_156a488, 0x2f38 + 4*i) = 0;
        at<int>(g_156a488, 0x2f40 + 4*i) = 0;
        at<int>(g_156a488, 0x33f8) = 0;
        at<uint64_t>(g_156a488, 0x2f48) = 0;
        break;
    }
    case 0xd0a439fc: {
        at<int>(g_181a770, 0x3f8) = 0;
        at<float>(g_181a770, 0x3fc) = 50;
        at<int>(g_181a770, 0x404) = 0;
        at<int>(g_156a488, 0x2f64) = 0;
        sub_0b3a670(50);
        auto* options = reinterpret_cast<Unk_RenderOptions*>(g_181a770);
        if (!sub_0aebb90(options))
            sub_0aebea0(options, 1);
        at<int>(g_181a770, 0x7e4) = g_181a770[0x7da];
        at<int>(g_181a770, 0x7fc) = 0;
        break;
    }
    case 0x0e0ffad7: {
        int channels[] = {0, 4, 14, 1, 2, 3, 5, 13};
        for (int channel : channels)
            sub_070d480(&g_1622210, channel, 1);
        break;
    }
    case 0xbd8365e9:
        sub_070b1c0(&g_1622210);
        sub_070b1f0(&g_1622210, 0);
        sub_070b220(&g_1622210, 0);
        sub_070b290(&g_1622210, 0);
        sub_070b2b0(&g_1622210, 0);
        sub_070b2d0(&g_1622210, 0);
        sub_070b2f0(&g_1622210, false);
        break;
    case 0x5abc1e48: case 0xaceceab7: case 0xb0783a74: case 0xc2fdb5f6:
        if (id == 0xaceceab7 || id == 0xb0783a74)
            at<int>(g_181a770, 0x7e4) = 1;
        if (id == 0xb0783a74 || id == 0xc2fdb5f6)
            sub_030ff20(host);
        return requestMainStory();


    // Save slots, chapters and story selection.
    case 0x2211e8fb: {
        int& saved = at<int>(g_156a488, 0x3514);
        if (saved != -1 && at<int>(g_156a488, 0x2f30) != saved) {
            saved = -1;
            requestCurrentStory();
        }
        sub_0af1c30(&g_181dc20, false);
        sub_030f880(host, sub_0646f90());
        resetHostRenderer();
        break;
    }
    case 0xb2ed2298:
        if (sub_0648c20(false)) {
            sub_0309250(host, 5);
            resetHostRenderer();
            sub_0842020(reinterpret_cast<Unk_NdMessageManager*>(g_15ffd10), true);
        }
        break;
    case 0x210af8d8:
        at<int>(g_156a488, 0x2f30) = at<int>(g_156a488, 0x3514);
        at<int>(g_156a488, 0x3514) = -1;
        sub_030f940(host, at<bool>(host, 0x2b8c));
        break;
    case 0xd1f5ac31:
        at<int>(g_156a488, 0x3514) = -1;
        if (sub_0648c20(false)) {
            requestCurrentStory();
            sub_030f940(host, at<bool>(host, 0x2b8c));
        }
        break;
    case 0x2bbbb5c5:
        if (menuFlag(0x40) || menuFlag(0x100) || menuFlag(0x4000))
            open(0x0da46ad0);
        else if (slot<bool (*)(void*)>(g_156a488, 0x20)(g_156a488))
            HandleControlClicked(global, 0xed9d8ae1, 0);
        else if (!at<int>(g_16970f0, 0xf7c))
            open(0x966f9777);
        break;
    case 0xee5feea1: selectDemoTask(host, false); break;
    case 0xe31cc878: selectDemoTask(host, true); break;
    case 0xb861a261:
        if (menuFlag(0x40))
            activateMenuTask(host, 0xf9cf5c8c);
        else if (menuFlag(0x80) || menuFlag(0x100))
            activateMenuTask(host, 0xc584c0df);
        else if (menuFlag(0x1000))
            activateMenuTask(host, 0x693d2871);
        else if (sub_0810ac0().m_value == g_1647ac4.m_value)
            open(0x37988dfe);
        else {
            index = -1;
            alternate = false;
            open(0x85bffff6);
        }
        break;
    case 0x371aa848: case 0xfed7a445: case 0xd9c77f24: {
        at<int>(g_156a488, 0x2f30) = id == 0x371aa848 ? 1 : id == 0xfed7a445 ? 2 : 3;
        auto* graph = sub_0834f10(g_164a780);
        sub_030f880(host, sub_0832af0(graph, at<uint32_t>(g_156a488, 0x34f8)));
        break;
    }
    case 0xe7ddd5cf: case 0xea9ef316: case 0xf99a85ca: {
        auto& flags = at<uint32_t>(g_156a488, 0x351c);
        flags = (flags & ~0x34u) | (id == 0xe7ddd5cf ? 0 : id == 0xea9ef316 ? 0x10 : 0x30);
        at<const char*>(g_156a488, 0x3500) = id == 0xe7ddd5cf ? ".." : id == 0xea9ef316 ? "." : "-";
        activateMenuTask(host, id == 0xf99a85ca ? 0xb9b887ba : 0x38cfcc10);
        break;
    }
    case 0x54eb396b:
        at<int>(g_156a488, 0x2f34) = 0;
        RECON_ASSERT(sub_0810ac0().m_value == g_1647ac0.m_value,
                     "SaveWorker::GetCurrentStory() == SaveWorker::STORY_MAIN", HOST_FILE, "HandleControlClicked", 0x5a3);
        sub_0309250(host, 10);
        break;
    case 0x0c9b4ab6: case 0xd8e3038b: case 0xfa2c9871: case 0xa25cebac: case 0xc8d44e0b:
        at<int>(g_156a488, 0x2f34) = id == 0x0c9b4ab6 ? 1 : id == 0xd8e3038b ? 2 :
                                    id == 0xfa2c9871 ? 3 : id == 0xa25cebac ? 4 : 5;
        sub_0309250(host, 10);
        break;
    case 0x46d0ec7d: sub_0309250(host, 10); break;
    case 0xb66336ad: sub_0309250(global, 9); break;
    case 0x94b72eb4:
        index = selectedIndex(data(0x1480));
        at<int>(g_156a488, 0x2f34) = at<int>(g_156a488, 0x2f30);
        sub_0309250(host, 10);
        break;
    case 0x4edba895:
        index = -1;
        alternate = true;
        open(0xf08d9786);
        break;
    case 0x00d8eec9: case 0xd1e57184:
        at<bool>(g_156a488, 0x2ecd) = id == 0x00d8eec9;
        at<int>(g_156a488, 0x2ec4) = id == 0xd1e57184;
        index = -1;
        alternate = false;
        open(0x85bffff6);
        break;
    case 0x96b65d82:
        at<int>(data(0x1480), 0x620) = 0;
        at<float>(data(0x1480), 0x624) = 0;
        at<float>(data(0x1490), 0x14) = 0;
        open(0xf48d0867);
        break;
    case 0xd65ccdbc: {
        auto* src = data(0x1488);
        selectedIndex(src);
        index = at<int>(src, 0x10) + at<int>(src, 0x8e8);
        if (index >= 0)
            open(0x85bffff6);
        break;
    }
    case 0x1e5deb0e: {
        auto story = sub_0810ac0();
        bool direct = story.m_value == g_1647ac4.m_value;
        int choice = selectedIndex(data(0x1480));
        if (direct) {
            index = choice;
            if (index >= 0)
                open(0x85bffff6);
        } else {
            auto* src = data(0x1488);
            at<int>(src, 0x8e4) = choice;
            src->vf_038();
            at<int>(data(0x1490), 0x10) = choice;
            at<float>(data(0x1490), 0x14) = 1;
            at<int>(data(0x1480), 0x620) = 0;
            at<float>(data(0x1480), 0x624) = 1;
            open(0x84c708cf);
        }
        break;
    }
    case 0xebaf3f3c: case 0x8e4c50de: {
        auto story = sub_0810ac0();
        save.m_autoSaveDataId = -1;
        const auto& slotId = reinterpret_cast<const Unk_SaveSlot&>(story);
        auto* buffer = save.sub_080b890();
        CreateFromGameState(buffer, id == 0xebaf3f3c ? 3 : alternate ? 2 : 1,
                            slotId, id == 0xebaf3f3c ? index : -1, false);
        ApplyToGameState(save.sub_080b890(), slotId);
        sub_0309250(host, 6);
        break;
    }
    case 0x161522f1:
        if (g_16107e1 && sub_0810ac0().m_value == g_1647ac4.m_value) {
            index = -1;
            applyStory(sub_0810ac0(), 1);
        }
        g_1519a60[1] = 1;
        sub_0309250(host, 6);
        break;
    case 0xf2db7cd9: case 0x62ca5c41:
        save.Request(3, g_1647abc, -1, 0, 0, -1, false);
        sub_030f5f0(global, 0xe58009e8, id == 0xf2db7cd9 ? sub_0309900 : sub_030e3a0, nullptr);
        break;
    case 0xf7a5b490:
        if (save.IsBusy() || save.sub_080ad00())
            return sub_030f5f0(global, 0xe58009e8, sub_0309900, nullptr);
        sub_0309250(host, 11);
        break;
    case 0xfa872aa5:
        if (save.IsBusy() || save.sub_080ad00())
            sub_030f5f0(global, 0xcd71823a, sub_030ee20, nullptr);
        else
            sub_030e8b0(global, Unk_NetIsNetGame() ? 0x584795ab : 0xc7597732, 0, 0);
        break;

    // Movie selectors and playback controls.
    case 0x2be77c25: PlayMovie(host, 0x00fb34f4, -1); break;
    case 0x26ab40cb: PlayMovie(host, 0xace51cfc, -1); break;
    case 0xe642b52b: case 0xfbea8a47: {
        auto* name = data(0x1458)->vf_058(int(arg), 5);
        PlayMovie(host, StringToStringId(name, true), id == 0xe642b52b ? 1 : -1);
        break;
    }
    case 0xa8598408: case 0xf700ae93: {
        auto* src = data(0x1450);
        uint32_t movie = StringToStringId(src->vf_058(selectedIndex(src), 5), true);
        auto* entry = sub_0bc4d50(movie, Unk_MovieDcModule(), nullptr);
        if (!sub_078dba0(at<const char*>(entry, 0x40)) || !sub_078de70() || !sub_078e000("core"))
            return;
        PlayMovie(host, movie, id == 0xa8598408 ? 0 : -1);
        break;
    }
    case 0x3f54fd47: {
        Unk_BoxedValue result, args[4] = {};
        sub_0a71ca0(&result, nullptr, 0, 0xb217b1fa, at<Unk_ProcessHandleRec*>(g_164a9d8, 0),
                    at<uint32_t>(g_164a9d8, 8), args, args+1, args+2, args+3);
        hostMovie()->vf_18(true);
        sub_030ff20(host);
        break;
    }


    // Build context actions directly from the selected record's capability bits.
    case 0xe914caf1: {
        auto* item = sub_0033c20(g_1518510, g_1518510[0]);
        if (!item)
            break;
        uint32_t choices[19] = {0, 0x551d393b};
        auto append = [&](uint32_t key, uint32_t action) {
            uint32_t row = choices[2]++;
            choices[3 + 2*row] = key;
            choices[4 + 2*row] = action;
        };
        uint64_t flags = sub_0033f90(g_1518510, item).m_00;
        if (flags & 0x100) {
            append(g_158d384, 0x568718be);
            append(0x0f4799af, 0xb95a0755);
        }
        if (flags & (uint64_t(1) << 48))
            append(0x19a0c7f9, 0x6ad196ce);
        else if (flags & (uint64_t(1) << 56))
            append(0xc02bfdc6, 0x5c8df1f8);
        sub_030fa70(host, choices, false);
        break;
    }
    case 0xb95a0755: {
        auto* item = sub_0033c20(g_1518510, g_1518510[0]);
        if (item && !sub_00342c0(g_1518510, item))
            showHostPrompt(host, 0x7331fda6, g_10ca660);
        break;
    }
    case 0xcf32e490: {
        auto* item = sub_0033c20(g_1518510, g_1518510[0]);
        if (item) {
            if (sub_0034190(g_1518510, item))
                sub_0309390();
            else
                showHostPrompt(host, 0x21be747a, g_10ca660);
        }
        break;
    }
    case 0x5c8df1f8: case 0x6ad196ce: {
        auto* item = sub_0033c20(g_1518510, g_1518510[0]);
        if (at<int>(item, 4) == 6) {
            sub_0034370(g_1518510, at<uint32_t>(item, 8), id == 0x6ad196ce);
        } else {
            uint32_t choices[19] = {0, 0xccbe94c3, 2, g_158d384, 0x568718be, 0xc6467f2d, 0xcf32e490};
            sub_030fa70(host, choices, false);
        }
        break;
    }
    case 0xef2a1452:
        g_15d1a1c = g_1598730[8 + 8*ptrdiff_t(at<uint32_t>(g_1598730, 0x198))];
        break;
    case 0x4b09865a:
        RECON_ASSERTF(false, "false", HOST_FILE, "HandleControlClicked", 0x423,
                      "This callback never happens, so the code that was here was irrelevant!");
        break;

    // Availability checks, language chunks and sign-in prompts.
    case 0xe789553e:
        if (!sub_078dba0("world-home"))
            return showHostPrompt(global, 0x32f7ab37, g_10ca6c0);
        if (!sub_078dcf0("sp"))
            return showHostPrompt(global, 0x3230482e, g_10ca6c0);
        if (!sub_030e590())
            return;
        break;
    case 0x011e2d9b: {
        if (!sub_078dba0("world-mall"))
            return showHostPrompt(global, 0xca1b30af, g_10ca6c0);
        if (!sub_078dcf0("sp"))
            return showHostPrompt(global, 0x3230482e, g_10ca6c0);
        if (at<bool>(g_156a488, 0x2e3d) && !sub_006ef60(g_156aed8, 3)) {
            Unk_NpId np;
            if (sceNpGetNpId(sub_09a6dd0(), &np) && !signedIn())
                return showHostPrompt(global, 0x61a3662e, g_10ca6a0);
            break;
        }
        bool busy = save.IsBusy() || save.sub_080ad00();
        if (!busy)
            at<int>(sub_03a6f50(g_15c1f80), 0x1df8) = 0;
        bool prompt = !g_16e45e0.sub_098bcf0() && !g_151b7d4 && g_1647ab8;
        if (busy)
            return sub_030f5f0(global, 0xcd71823a, prompt ? sub_030e7b0 : sub_030ee80, nullptr);
        if (prompt)
            open(0x1bba4de1);
        else if (!sub_030ef70())
            return;
        break;
    }
    case 0xc384d56e:
        if (auto* page = sub_0309370(global)) {
            switch (sub_02f6c20(page)) {
            case 0x011e2d9b: sub_078d9f0("world-mall"); sub_078db40("sp"); break;
            case 0xed9d8ae1: sub_078d9f0("mp-levels"); sub_078db40("mp"); break;
            case 0xe789553e: sub_078d9f0("world-home"); sub_078db40("sp"); break;
            }
        }
        closePopup(host);
        break;
    case 0xe468d569:
        sub_078d9f0("mp-levels");
        sub_078db40("mp");
        closePopup(host);
        g_1a92110.sub_0c0a900();
        g_1590222 = 1;
        break;
    case 0xa066a259:
        sub_03b4b70();
        sub_030e8b0(global, 0x37656388, 1, 0);
        break;
    case 0x7ce251cd: {
        auto* config = sub_09b0ec0(reinterpret_cast<Unk_GameIface*>(g_156a488));
        if (at<int>(config, 0x1b4) == 2)
            showHostPrompt(global, 0xe132a272, g_10ca680);
        else
            sub_030e8b0(global, 0xda1f28d9, 0, 0);
        break;
    }
    case 0x3d623676:
        if (g_16e45e0.sub_098bcf0()) {
            at<int>(sub_03a6f50(g_15c1f80), 0x1df8) = 0;
            g_16e45e0.sub_098aa10();
        } else {
            if (!signedIn())
                return showHostPrompt(global, 0x61a3662e, g_10ca6a0);
            refreshSocialSignIn(false);
        }
        break;
    case 0x255670d7:
        if (!signedIn())
            return showHostPrompt(global, 0x61a3662e, g_10ca6a0);
        refreshSocialSignIn(true);
        break;
    case 0xd73a4dcb:
        g_151b7d4 = 1;
        at<int>(sub_03a6f50(g_15c1f80), 0x1df8) = 0;
        g_16e45e0.sub_098aa10();
        if (!sub_030ef70())
            return;
        break;
    case 0x99efbaa0: {
        bool a = at<int>(sub_03a6f50(g_15c1f80), 0x1ea8) > 0;
        bool b = at<int>(sub_03a6f50(g_15c1f80), 0x1ea4) == 0;
        if ((at<uint8_t>(sub_09b0ec0(Unk_GetGameIface()), 0x1cc) & 8) &&
            !sub_006ef60(g_156aed8, 5) && !sub_006ef60(g_156aed8, 6) && !a && !b)
            sub_030e8b0(global, 0xcfab6358, 0, 0);
        else
            HandleControlClicked(global, 0xed9d8ae1, 0);
        break;
    }
    case 0x7b7c2870: {
        uint32_t error = slot<uint32_t (*)(void*)>(g_1524870, 0x50)(g_1524870);
        if (!error) {
            if (sub_0995ef0(&g_1520b80))
                sub_030e8b0(global, 0xcfab6358, 0, 0);
        } else {
            uint32_t offset = error + 0x7faafffa;
            uint32_t msg = 0x88a082af;
            if (offset <= 10) {
                if ((1u << offset) & 0x53)
                    msg = 0x61a3662e;
                else if (offset >= 7)
                    msg = 0x7c04a885;
                else if (offset == 5)
                    msg = 0x817e4e50;
            }
            showHostPrompt(global, msg, g_10ca6a0);
        }
        break;
    }
    case 0xecdb04fc:
        if (!signedIn())
            return showHostPrompt(global, 0x61a3662e, g_10ca6a0);
        if (arg <= 1) {
            const char* product = "LBONLYMULTIPLAYR";
            if (arg == 1)
                product = (sub_006ef60(g_156aed8, 5) || sub_006ef60(g_156aed8, 6)) ?
                          "LBSAFULLGAMEMP01" : "LBSAFULLGAMEMP00";
            char key[17];
            memcpy(key, product, 17);
            sub_09958b0(&g_1520b80, key, 0);
        }
        break;
    case 0x6cbe3905: {
        auto* list = static_cast<const DcList*>(LookupPointer(0x835e1915));
        for (ptrdiff_t i = 0; i < list->count; ++i) {
            if (!sub_006ef60(g_156aed8, at<int>(list->items, 16*i)))
                sub_09958b0(&g_1520b80, at<void*>(list->items, 16*i + 8), 0);
        }
        break;
    }
    case 0x43f8fbd4: case 0x4737b342: case 0x5b89e5c8: case 0xe5156164:
        return;
    }
    notifyClick(host, id, arg);
}

// @func 0x003187d0
Unk_MenuDataSource* sub_03187d0(void* host, uint32_t type, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    using Source = Unk_MenuDataSource;
    auto create = [](size_t size, void** table, uint32_t key) {
        auto* p = static_cast<Source*>(newSource(size, table, 8));
        p->m_08 = key;
        return p;
    };
    auto alloc = [](size_t size) { return static_cast<Source*>(::operator new(size)); };
    Source* p;
    switch (type) {
    case 0: return basicSource(id);
    case 1: case 0x25: {
        uint32_t first, second;
        void* value = sub_0317f80(host, a, &first, &second);
        if (!value)
            return nullptr;
        p = type == 1 ? create(0x28, vt_14a9308, id) : create(0x30, vt_14a94c0, id);
        at<void*>(p, 0x10) = value;
        at<int>(p, 0x18) = 0;
        at<int>(p, 0x1c) = 1;
        at<uint32_t>(p, 0x20) = first;
        at<uint32_t>(p, 0x24) = second;
        if (type == 0x25) {
            at<uint32_t>(p, 0x28) = b;
            at<bool>(p, 0x2c) = true;
        }
        return p;
    }
    case 2: {
        float low, high;
        void* value = sub_03182b0(host, a, &low, &high);
        if (!value)
            return nullptr;
        p = create(0x28, vt_14a9678, id);
        at<void*>(p, 0x10) = value;
        at<int>(p, 0x18) = 10;
        at<float>(p, 0x1c) = low;
        at<float>(p, 0x20) = (low + high)*0.5f;
        at<float>(p, 0x24) = high;
        return p;
    }
    case 3:
        p = create(0x18, vt_14aba90, id);
        at<void*>(p, 0x10) = a ? reinterpret_cast<uint8_t*>(g_156a488) + 0x2f30 : &at<uint8_t>(host, 0xd80);
        return p;
    case 4:
        p = create(0x20, vt_14a9830, id);
        at<uint32_t>(p, 0x18) = a;
        at<bool>(p, 0x10) = b != 0;
        return p;
    case 5: {
        int kind;
        switch (a) {
        case 0xbbb7d9f5: kind = 0; break;
        case 0xfb9947d4: kind = 1; break;
        case 0xb30a5731: kind = 2; break;
        case 0x5541898d: kind = 3; break;
        case 0xff3dd5d0: kind = 13; break;
        default: return nullptr;
        }
        p = create(0x18, vt_14a9d58, id);
        at<int>(p, 0x10) = kind;
        at<int>(p, 0x14) = 20;
        return p;
    }
    case 6: return create(0x10, vt_14a9f10, id);
    case 7:
        p = create(0x28, vt_14aa0c8, id);
        at<int>(p, 0x20) = 0;
        return p;
    case 8: return create(0x10, vt_14aa280, id);
    case 9: return create(0x10, vt_14aa438, id);
    case 10:
        p = create(0x20, vt_14aa5f0, id);
        at<int>(p, 0x1c) = 0;
        return p;
    case 11: return create(0x10, vt_14aa7a8, id);
    case 12:
        p = create(0x18, vt_14aa960, id);
        at<uint32_t>(p, 0x10) = a;
        at<uint16_t>(p, 0x14) = 0;
        return p;
    case 13: return static_cast<Source*>(newSource(0x4d0, vt_14aacd0, 12));
    case 14:
        p = static_cast<Source*>(newSource(0x160, vt_14ab040, 16));
        at<uint32_t>(p, 0x158) = a;
        return p;
    case 15: return static_cast<Source*>(newSource(0x18, vt_14ab1f8, 12));
    case 16:
        p = alloc(0x18);
        sub_0321160(p, id, a);
        return p;
    case 17: return at<Source*>(host, 0x1480);
    case 18: return at<Source*>(host, 0x1488);
    case 19: return at<Source*>(host, 0x1490);
    case 20:
        p = create(0x20, vt_14ab3b0, 0);
        at<void*>(p, 0x10) = host;
        return p;
    case 22:
        p = static_cast<Source*>(newSource(0x318, vt_14ab568, 12));
        at<int>(p, 0x314) = 0;
        return p;
    case 24:
        if (a < 32)
            return at<Source*>(host, 0x14a0 + 8*a);
        // Fall through on an out-of-range index.
    case 23: return at<Source*>(host, a ? 0x1458 : 0x1450);
    case 25: case 46:
        p = create(0x18, type == 25 ? vt_14ab720 : vt_14ab8d8, id);
        at<uint32_t>(p, 0x10) = a;
        at<bool>(p, 0x14) = true;
        return p;
    case 26:
        p = create(0x30, vt_14abe00, id);
        at<int>(p, 0x10) = c != 0;
        at<uint32_t>(p, 0x14) = a;
        at<uint32_t>(p, 0x18) = b;
        at<uint32_t>(p, 0x1c) = c;
        at<uint32_t>(p, 0x20) = d;
        memset(&at<char>(p, 0x24), 0, 12);
        return p;
    case 27:
        p = alloc(0x20);
        sub_0418b40(p, id, a, b, c);
        return p;
    case 28:
        p = alloc(0x120);
        sub_032a8f0(p, a, b);
        return p;
    case 29: case 32: case 35:
        p = create(0x18, type == 29 ? vt_14ac328 : type == 32 ? vt_14aca08 : vt_14acbc0, type == 35 ? id : 0);
        at<uint32_t>(p, 0x10) = a;
        return p;
    case 30: return create(0x10, vt_14ac698, id);
    case 31: return create(0x10, vt_14ac850, 0);
    case 34: return create(0x10, vt_14a8020, 0);
    case 36: return create(0x10, vt_14ac4e0, 0);
    case 38:
        p = create(0x18, vt_14abc48, id);
        at<bool>(p, 0x10) = a != 0;
        return p;
    case 39:
        p = alloc(0x28);
        sub_032b920(p, a, b);
        return p;
    case 40: return create(0x10, vt_14acd78, id);
    case 41: return create(0x10, vt_14acf30, id);
    case 42:
        p = alloc(0x28);
        sub_0325510(p, id);
        return p;
    case 43: return at<Source*>(host, 0x1498);
    case 45: return create(0x18, vt_14aab18, id);
    case 47:
        p = create(0x418, vt_14a9ba0, id);
        at<uint32_t>(p, 0x10) = id;
        at<bool>(p, 0x14) = false;
        return p;
    case 48: return create(0x10, vt_14ad0e8, id);
    case 50:
        p = alloc(0x18);
        sub_0322d70(p, id);
        return p;
    case 51:
        p = alloc(0x18);
        sub_0322880(p, id);
        return p;
    case 52: return create(0x10, vt_14a99e8, id);
    default: return nullptr;
    }
}

// @func 0x003197f0
Control* CreateControl(void* host, Unk_MenuControlSettings* settings)
{
    uint32_t id = at<uint32_t>(settings, 8);
    Unk_MenuDataSource* src = nullptr;
    // [V] Quick-action ids use the host's existing source if present.
    static const uint32_t quickIds[] = {
        0x373f6916, 0x33fe74a1, 0x3ebd5278, 0x3a7c4fcf,
        0x243b1fca, 0x20fa027d, 0x2db924a4, 0x29783913
    };
    for (int i = 0; i < 8; ++i) {
        if (id == quickIds[i]) {
            src = at<Unk_MenuDataSource*>(host, 0x15b8 + 8*i);
            break;
        }
    }
    if (!src) {
        src = sub_03187d0(host, settings->m_30, at<uint32_t>(settings, 0x28), settings->m_34,
                          at<uint32_t>(settings, 0x38), at<uint32_t>(settings, 0x3c), at<uint32_t>(settings, 0x40));
        if (!src)
            return nullptr;
    }

    int flags = at<int>(settings, 0x14);
    int limit = at<int>(settings, 0x18);
    bool option = at<int16_t>(settings, 0x6a) != 0;
    uint32_t type = settings->m_10;
    Control* c;
    switch (type) {
    case 0: c = simpleControl(id, src, flags); break;
    case 1: c = inlineControl(0xb0, vt_14ae7b0, 0, basicSource(), flags); break;
    case 2: c = new Unk_14ad788(host, id, src, flags, option); break;
    case 3: c = new Unk_14ad900(id, src, flags); break;
    case 4: c = new Unk_14ad9d0(host, src, flags); break;
    case 5: c = new Unk_14adaa0(id, src, flags); break;
    case 6: c = new Unk_14adb70(id, src, flags); break;
    case 7: c = new Unk_14adce8(host, id, src, limit, flags, settings->m_66, option); break;
    case 8: c = new Unk_14ad610(host, id, src, flags, option); break;
    case 9: case 10: case 11: case 12:
        c = new Unk_14adc40(host, id, src, flags, type != 9, type == 11, type == 12);
        break;
    case 13: c = new Unk_14adf30(host, id, src); break;
    case 14:
        c = new Unk_14ad830(id, src, flags, false);
        at<void**>(c, 0) = vt_14ae858 + 2;
        break;
    case 15: c = inlineControl(0xb0, vt_14ae9d0, id, src, flags); break;
    case 16: c = new Unk_14addb8(host, id, src, flags, settings->m_66, at<int16_t>(settings, 0x68)); break;
    case 17: c = new Unk_14ae000(id, src, flags); break;
    case 18: c = new Unk_14ae1a0(id, src, flags); break;
    case 19: c = new Unk_14ae4e8(host, id, src, flags); break;
    case 20: c = new Unk_14ae398(id, src, flags); break;
    case 21: c = new Unk_14ae440(id, src, flags); break;
    case 22: c = inlineControl(0xb8, vt_14aeb20, id, src, flags); break;
    case 24:
        c = inlineControl(0xb8, vt_14ae928, id, src, flags);
        memset(&at<char>(c, 0xac), 0, 8);
        break;
    case 25: c = new Unk_14ae590(id, src, flags); break;
    case 26:
        c = inlineControl(0xe8, vt_14aebc8, id, src, 0);
        at<int>(c, 0xac) = 0;
        at<int>(c, 0xc0) = 0;
        at<void*>(c, 0xd8) = nullptr;
        at<int>(c, 0xe0) = 0;
        break;
    case 27: c = inlineControl(0xb0, vt_14aec70, id, src, 0); break;
    case 28: c = inlineControl(0xb0, vt_14aed18, id, src, flags); break;
    case 29: c = inlineControl(0xb0, vt_14aedc0, id, src, flags); break;
    case 30: c = new Unk_14a7f50(id, src, flags); break;
    case 31: c = new Unk_14ae0d0(id, src, flags); break;
    case 32: c = inlineControl(0xb0, vt_14aef10, id, src, flags); break;
    case 33: c = inlineControl(0xb0, vt_14aefb8, id, src, flags); break;
    case 34: c = inlineControl(0xb0, vt_14af060, id, src, flags); break;
    case 35: c = inlineControl(0xb0, vt_14af108, id, src, flags); break;
    case 36: c = inlineControl(0xb0, vt_14af1b0, id, src, flags); break;
    case 37: c = inlineControl(0xb0, vt_14af258, id, src, flags); break;
    case 38: c = inlineControl(0xb0, vt_14af300, id, src, flags); break;
    case 39: c = inlineControl(0xb0, vt_14af450, id, src, flags); break;
    case 40: c = inlineControl(0xb0, vt_14af4f8, id, src, flags); break;
    case 41: c = inlineControl(0xb0, vt_14af3a8, id, src, flags); break;
    case 42: c = inlineControl(0xb0, vt_14af5a0, id, src, flags); break;
    case 43: c = inlineControl(0xb0, vt_14aea78, id, src, flags); break;
    case 44: c = new Unk_14ae248(id, src, flags); break;
    case 45: c = new Unk_14ae2f0(id, src, flags); break;
    case 46:
        c = inlineControl(0xb0, vt_14af648, id, src, flags);
        at<int>(c, 0xac) = 0;
        break;
    case 47: c = new (::operator new(0x130)) Unk_14ae660(id, src, flags); break;
    case 49: c = inlineControl(0xb0, vt_14aee68, id, src, flags); break;
    case 50: c = new Unk_14ade60(host, id, src, limit, flags, settings->m_66, option); break;
    default:
        RECON_ASSERT(false, "false", HOST_FILE, "CreateControl", 0x1500);
        return nullptr;
    }
    sub_0338380(c, settings);
    return c;
}

// INFERRED: stack argument copied with overlapping 32-byte loads at +0 and +12.
struct Unk_031a240 { uint8_t bytes[44]; };

// @func 0x0031a240
int sub_031a240(void* host, const char* text, Unk_031a240 value)
{
    if (static_cast<uint32_t>(strlen(text)) > 127)
        return -1;
    for (int i = 0; i < 4; ++i) {
        char* slot = static_cast<char*>(host) + 0x28bc + 128*i;
        if (*slot)
            continue;
        strcpy(slot, text);
        at<Unk_031a240>(host, 0x2ac0 + 48*i) = value;
        if (!i)
            at<float>(host, 0x28b8) = static_cast<int32_t>(g_156a480->field_130) / 300.0f;
        return 0;
    }
    return -1;
}

// Data source defaults, first observed table at 0x14a8030. Empty bodies are
// single-ret functions in the image. UNRESOLVED: unused arguments and exact
// integer vs pointer types for zero results. Large results use explicit sret.
// INFERRED: both 0x31a420 and 0x31a570 leave +4..+7 untouched.
static inline void* defaultResult(void* out, int kind)
{
    at<int>(out, 0) = kind;
    memset(static_cast<uint8_t*>(out) + 8, 0, 20);
    at<int>(out, 0x1c) = -1;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<int>(out, 0x24) = -1;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// @func 0x0031a350
int vf_031a350(void*)
{
    return 0;
}

// @func 0x0031a360
void vf_031a360(void*, int)
{
}

// @func 0x0031a370
void vf_031a370(void*)
{
}

// @func 0x0031a380
void vf_031a380(void* p)
{
    ::operator delete(p);
}

// @func 0x0031a390
void vf_031a390(void*)
{
}

// @func 0x0031a3a0
void vf_031a3a0(void*)
{
}

// @func 0x0031a3b0
void vf_031a3b0(void*, float*)
{
}

// @func 0x0031a3c0
void vf_031a3c0(void*)
{
}

// @func 0x0031a3d0
const char* vf_031a3d0(void*)
{
    return " ";
}

// @func 0x0031a3e0
int vf_031a3e0(void*)
{
    return 0;
}

// @func 0x0031a3f0
int vf_031a3f0(void*)
{
    return 0;
}

// @func 0x0031a400
uint32_t vf_031a400(void*, int, int)
{
    return 0xffffffffu;
}

// @func 0x0031a410
int vf_031a410(void*)
{
    return 1;
}

// @func 0x0031a420
void* vf_031a420(void* out, void*)
{
    return defaultResult(out, 0x17);
}

// @func 0x0031a460
uint32_t vf_031a460(void*, int, uint32_t)
{
    return 0;
}

// @func 0x0031a470
bool vf_031a470(void*)
{
    return true;
}

// @func 0x0031a480
void vf_031a480(void*)
{
}

// @func 0x0031a490
void vf_031a490(void*)
{
}

// @func 0x0031a4a0
int vf_031a4a0(void*)
{
    return 0;
}

// @func 0x0031a4b0
bool vf_031a4b0(void*)
{
    return 0;
}

// @func 0x0031a4c0
float vf_031a4c0(void*)
{
    return 0.0f;
}

// @func 0x0031a4d0
float vf_031a4d0(void*)
{
    return 0.0f;
}

// @func 0x0031a4e0
float vf_031a4e0(void*)
{
    return 0.0f;
}

// @func 0x0031a4f0
float vf_031a4f0(void*)
{
    return 0.0f;
}

// @func 0x0031a500
float vf_031a500(void*)
{
    return 1.0f;
}

// @func 0x0031a510
int vf_031a510(void*)
{
    return 0;
}

// @func 0x0031a520
int vf_031a520(void*)
{
    return 0;
}

// @func 0x0031a530
float vf_031a530(void*)
{
    return 1.0f;
}

// @func 0x0031a540
void* vf_031a540(void* out, void*)
{
    __builtin_memset(out, 0, 0x1c);
    return out;
}

// @func 0x0031a560
const char* vf_031a560(void*)
{
    return "";
}

// @func 0x0031a570
void* vf_031a570(void* out, void*)
{
    return defaultResult(out, 0);
}

// @func 0x0031a5b0
int vf_031a5b0(void*)
{
    return 0;
}

// @func 0x0031a5c0
int vf_031a5c0(void*)
{
    return -1;
}

// @func 0x0031a5d0
int vf_031a5d0(void*)
{
    return 0;
}

// @func 0x0031a5e0
int vf_031a5e0(void*)
{
    return 0;
}

// @func 0x0031a5f0
int vf_031a5f0(void*)
{
    return 0;
}

// @func 0x0031a600
uint32_t vf_031a600(void*)
{
    return 0x40000000;
}

// @func 0x0031a610
uint32_t vf_031a610(void*, int)
{
    return 0;
}

// @func 0x0031a620
bool vf_031a620(void*)
{
    return true;
}

// @func 0x0031a630
int32_t vf_031a630(void*, uint32_t)
{
    return -1;
}

// @func 0x0031a640
int vf_031a640(void*, uint32_t, int)
{
    return 1;
}

// @func 0x0031a650
bool vf_031a650(void*, uint32_t, int)
{
    return true;
}

// @func 0x0031a660
bool vf_031a660(void*, uint32_t, int*)
{
    return 0;
}

// @func 0x0031a670
bool vf_031a670(void*, uint32_t, int, bool on)
{
    return on;
}

// @func 0x0031a680
bool vf_031a680(void*, uint32_t, int)
{
    return true;
}

// @func 0x0031a690
void vf_031a690(void*, uint32_t, Unk_MenuDrawItem*)
{
}

// @func 0x0031a6a0
void vf_031a6a0(void*, uint32_t, int)
{
}

// @func 0x0031a6b0
bool vf_031a6b0(void*, uint32_t, int, int)
{
    return true;
}

// @func 0x0031a6c0
bool vf_031a6c0(void*, uint32_t, int)
{
    return false;
}

// @func 0x0031a6d0
void sub_031a6d0()
{
    g_158d380 = 0;
    g_158d384 = 0x81493ae7;
    sub_03082c0(g_158d680);
    g_158d388 = nullptr;
    g_158d390 = 0;
}
