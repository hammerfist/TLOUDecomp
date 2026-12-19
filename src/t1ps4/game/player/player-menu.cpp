#include <string.h>
// TU 526. Player menu callbacks. [V] Event 4 executes an item.
#include "unk/player-menu.h"

// File-local menu item callbacks.
static bool sub_0519250(Unk_DMenuItem*, I32);
static bool sub_0519650(Unk_DMenuItem*, I32);
static bool sub_05198d0(Unk_DMenuItem*, I32);
static bool sub_0519a10(Unk_DMenuItem*, I32);
static bool sub_0519a80(Unk_DMenuItem*, I32);
static bool sub_0519b50(Unk_DMenuItem*, I32);
static bool sub_0519cf0(Unk_DMenuItem*, I32);
static bool sub_051c400(Unk_DMenuItem*, I32);
static bool sub_051c500(Unk_DMenuItem*, I32);
static bool sub_051c2a0(Unk_DMenuItem*, I32);

inline void* operator new(size_t, void* p) noexcept { return p; }
static I32 g_15f4f30;
Unk_TypeRecord g_15f4f38;
Unk_ProcessHandle g_15f4fc8;

U32 g_15f3e70, g_15f4fe0;
Unk_ProcessHandle g_15f3f20[128], g_15f4720[129];

static inline bool TiltInfoLive()
{
    auto h = g_15f4fc8;
    if (!h.m_pRec || !h.m_id)
        return false;
    auto* p = *(U8**)((U8*)h.m_pRec + 8);
    return p && *(U32*)(p + 0x8c) == h.m_id;
}

static inline Unk_DMenuItem* PlayerMenuItem(U32 size = 0xa0)
{
    return (Unk_DMenuItem*)::operator new(size);
}

static inline Unk_DMenu* PlayerMenu(const char* title)
{
    auto* menu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(menu, title, 0, 0);
    return menu;
}

static inline Unk_DMenuItem* Submenu(const char* title, Unk_DMenu* menu, Unk_DMenuCallback cb = nullptr)
{
    auto* it = PlayerMenuItem();
    sub_0a2cdc0(it, title, menu, cb, 0);
    return it;
}

static inline void Toggle(Unk_DMenu* m, const char* text, U8* flag)
{
    auto* it = PlayerMenuItem();
    sub_0a29830(it, text, (bool*)flag);
    sub_0a2dcc0(m, it);
}

static inline void Check(Unk_DMenu* m, const char* text, Unk_DMenuCallback cb, U8* flag = nullptr)
{
    auto* it = PlayerMenuItem();
    sub_0a29930(it, text, cb, (U64)flag, 0);
    sub_0a2dcc0(m, it);
}

static inline void Action(Unk_DMenu* m, const char* text, Unk_DMenuCallback cb)
{
    auto* it = PlayerMenuItem();
    sub_0a2c830(it, text, cb, 0, 0);
    sub_0a2dcc0(m, it);
}

static inline void PlayerSlider(Unk_DMenu* m, const char* text, void* value, float lo, float hi,
                                float step = 0.01f, float fast = 0.1f)
{
    auto* it = PlayerMenuItem(0xc8);
    sub_0a2b960(it, text, sub_0a2bbd0, 8, "%.2f", (float*)value);
    *(Unk_DMenuFloatPair*)((U8*)it + 0xb0) = {step, fast};
    sub_0a2bc70(it, lo, hi);
    sub_0a2dcc0(m, it);
}

static inline void FloatSetting(Unk_DMenu* m, const char* text, U8* value, float lo, float hi,
                                float step = 0.01f, float fast = 0.1f)
{
    auto* it = PlayerMenuItem(0xc8);
    Unk_DMenuFloatPair range = {lo, hi}, steps = {step, fast};
    sub_0a2ba30(it, text, (float*)value, &range, &steps);
    sub_0a2dcc0(m, it);
}

static U32 g_15f3e74;

static inline void* PlayerSlots()
{
    return *(void**)((U8*)GetPlayer(0) + 0x1088);
}

template<int Offset, class Result, class... Args>
static inline Result SlotCall(Args... args)
{
    void* slots = PlayerSlots();
    using Method = Result (*)(void*, Args...);
    return (*(Method*)(*(U8**)slots + Offset))(slots, args...);
}

static inline void AddSlot(Unk_DMenu* m, const char* text, const char* title, U32 slot)
{
    auto* sub = PlayerMenu(title);
    auto* it = PlayerMenuItem();
    sub_0a2cdc0(it, text, sub, sub_05198d0, slot);
    sub_0a2dcc0(m, it);
}

static inline bool ExtraSlot(I32 msg, U32 id)
{
    if (!GetPlayer(0))
        return true;
    if (msg == 4 && !sub_037cd90()) {
        void* inv = *(void**)((U8*)GetPlayer(0) + 0x11c0);
        using Add = void (*)(void*, U32, I32);
        (*(Add*)(*(U8**)inv + 0x1c8))(inv, id, 1);
    }
    void* inv = *(void**)((U8*)GetPlayer(0) + 0x11c0);
    using Query = int8_t (*)(void*, U32);
    return (*(Query*)(*(U8**)inv + 0x1d8))(inv, id) >= 0;
}

// @func 0x00518110
bool sub_0518110(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    sub_051fb40();
    sub_0a30870((Unk_1568970*)g_1524a70.field_20, 1);
    return true;
}

// @func 0x00518140
bool sub_0518140(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    sub_0483720(g_15e0f88);
    return true;
}

// @func 0x00518160
bool sub_0518160(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    *(U32*)(g_15e0f88 + 0x818) = 0;
    return true;
}

// @func 0x00518180
bool sub_0518180(Unk_DMenuItem* , I32 msg)
{
    auto*& plot = *(Unk_0c02ef0_Rect**)(g_15761d0 + 0x120);
    if (msg == 4) {
        if (!plot) {
            Unk_AllocContext ctx = {8};
            auto* r = (Unk_0c02ef0_Rect*)sub_0c81270(0x9c, &ctx, 16);
            *r = {0, 1, -1, {0, 0, 1, 1}, 1, {}};
            auto* ring = (Unk_FloatRing*)sub_0c81270(0x4d0, &ctx, 16);
            ring->start = ring->write = ring->count = 0;
            ring->data = (float*)((U8*)ring + 0x1c);
            ring->capacity = 300;
            plot = r;
            *(Unk_FloatRing**)(g_15761d0 + 0x128) = ring;
        }
        plot->flag_00 = !plot->flag_00;
    }
    if (!plot)
        return false;
    sub_0c02f30(plot, "Player Damage");
    sub_0c02ef0(plot, false, 900, 20, 1200, 100);
    plot->flag_01 = 0;
    plot->value_04 = 10;
    return plot->flag_00 != 0;
}

// @func 0x005182d0
bool sub_05182d0(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4) {
        Unk_SpawnInfo_14ed1f0 info(0x60a9f937);
        sub_0a80bb0(&info, nullptr);
    }
    return false;
}

// @func 0x00518330
bool sub_0518330(Unk_DMenuItem* item, I32 msg)
{
    if (msg != 4)
        return false;
    U32 id = sub_0be8910((U64)item->m_data);
    if (id && GetPlayer(0))
        sub_0043600(GetPlayer(0), id);
    return true;
}

// @func 0x00518380
bool sub_0518380(U32 part, bool basic, bool execute)
{
    Unk_ProcessHandle selected[512] = {};
    U32 count = sub_0a75b90(sub_0a73e90(), (Unk_ProcessHandleOut*)selected, 512);
    bool all = true, found = false;
    for (U32 i = 0; i < count; ++i) {
        auto h = selected[i];
        auto* p = sub_049c950(Unk_ProcessFromHandle(h.m_pRec, h.m_id));
        if (!p)
            continue;
        found = true;
        using Query = Unk_PlayerDismemberment* (*)(Process*);
        auto* obj = (*(Query*)(*(U8**)p + 0x780))(p);
        Unk_DismembermentHit hit;
        hit.m_limbId = part;
        hit.m_kind = basic ? 0 : g_10ac890;
        hit.m_impulse.m = _mm_setzero_ps();
        hit.field_20 = hit.field_21 = 1;
        hit.field_22 = 0;
        if (obj && execute)
            obj->sub_01adc90(&hit);
        if (!obj || !sub_01ad8d0(obj, &hit))
            all = false;
    }
    return found && all;
}

// @func 0x005186d0
bool sub_05186d0(Unk_DMenuItem* item, I32 msg)
{
    return sub_0518380((U32)item->m_data, true, msg == 4);
}

// @func 0x005186f0
bool sub_05186f0(Unk_DMenuItem* item, I32 msg)
{
    return sub_0518380((U32)item->m_data, false, msg == 4);
}

// @func 0x00518720
void sub_0518720(Unk_DMenu* m)
{
    Toggle(m, "Show Dyno-Jump debugging", g_15f5110 + 0xe0);
    PlayerSlider(m, "Dyno-Jump Range", g_15f5110 + 0xe8, 0.5f, 8);
    PlayerSlider(m, "Dyno-Jump Minimum", g_15f5110 + 0xe4, 0.5f, 8);
    PlayerSlider(m, "Dyno-Jump Tolerance", g_15f5110 + 0xec, 0.5f, 8);
    PlayerSlider(m, "Reverse Dyno-Jump Tolerance", g_15f5110 + 0xf0, 0.5f, 8);
    PlayerSlider(m, "Dyno-Drop Range", g_15f5110 + 0xf4, 0.5f, 8);
    Toggle(m, "Enable Timed Drop", g_15f5110 + 0xa1);
    PlayerSlider(m, "Timed Drop Time", g_15f5110 + 0xa4, 0, 100, 0.1f, 1);
    PlayerSlider(m, "Corner Peek Speed", g_15f5110 + 0x1cc, 0, 5);
    PlayerSlider(m, "Corner Move Speed", g_15f5110 + 0x1d0, 0, 5);
    PlayerSlider(m, "Corner Dyno jump fudge dist", g_15f5110 + 0xf8, 0, 5);
    Toggle(m, "Use blended dyno-jumps", g_15f5110 + 0x1d4);
    Toggle(m, "Show broken arm IK", &g_172d860);
    Toggle(m, "Dyno-jump to farthest edge", g_15f5110 + 0x4e);
    Toggle(m, "Show Edge Hang Probe", g_15f5110 + 0x1d5);
    Toggle(m, "Disable all edge IK", g_15f5110 + 0x1da);
    Toggle(m, "Enable edge IK on Renderable Geometry", g_15f5110 + 0x1d8);
    Toggle(m, "Debug Tell", g_15f5110 + 0x1de);
}

// @func 0x00518c50
void sub_0518c50(Unk_DMenu* m)
{
    Toggle(m, "Enable climbing", g_15f5110 + 0x1ca);
    Toggle(m, "Enable fast climbing", g_15f5110 + 0x6d);
    Toggle(m, "Enable abortable climbs", g_15f5110 + 0x1dc);
    Toggle(m, "Enable climbing debug", g_15f5110 + 0x1dd);
    Toggle(m, "Enable climbing foot ik", g_15f5110 + 0x1d9);
    Toggle(m, "Enable longer climbs", g_15f5110 + 0x1df);
    Toggle(m, "Enable ladder climbing debug", g_15f5110 + 0x1e0);
    Toggle(m, "Draw Can Stand Probes", g_15f5110 + 0x27f);
}

// @func 0x00518de0
void sub_0518de0(Unk_DMenu* m)
{
    auto* jumps = PlayerMenu("Jumps");
    *(void (**)(Unk_DMenu*))((U8*)jumps + 0x68) = sub_059d150;
    sub_0a2dcc0(m, Submenu("Jumps...", jumps));
}

// @func 0x00518e60
void sub_0518e60(Unk_DMenu* m)
{
    Toggle(m, "Enable Leg IK", &g_15206d1);
    Toggle(m, "Enable Leg Mesh Raycasts", &g_15206d0);
    Toggle(m, "Enable screenshot ik", g_15f5110 + 0x2f4);
}

// @func 0x00518f00
void sub_0518f00(Unk_DMenu* m)
{
    PlayerSlider(m, "Wall Jump - Horizontal Dist", &g_15202e8, 0, 5);
    PlayerSlider(m, "Wall Jump - Vertical Dist", &g_15202e4, 0, 2);
    PlayerSlider(m, "Wall Jump - Auto Aim angle", &g_15202f0, 0, 89, 1, 5);
    PlayerSlider(m, "Wall Jump - perp angle thresh", &g_15202ec, 0, 89, 1, 5);
    Toggle(m, "Show Wall-Jump debugging", &g_15f7801);
    Toggle(m, "Disable Wall-Jump Collision Check", &g_15f7802);
}

// @func 0x005190f0
Unk_DMenuItem* sub_05190f0()
{
    auto* m = PlayerMenu("Give Player Weapon");
    auto* parent = Submenu("Give Player Weapon...", m);
    if (auto* table = (const U8*)sub_06bee00()) {
        for (I32 i = 0; i < *(const I32*)table; ++i) {
            U32 id = (*(const U32* const*)(table + 8))[i];
            if (!id)
                continue;
            sub_06be9d0(id);
            auto* it = PlayerMenuItem();
            sub_0a2c830(it, "", sub_0519250, (*(const U32* const*)(table + 8))[i], 0);
            sub_0a2db80(m, it);
        }
    }
    auto* line = PlayerMenuItem(0x90);
    sub_0a29510(line);
    sub_0a2dc80(m, line);
    auto* sync = PlayerMenuItem();
    sub_0a29830(sync, "Sync Load Weapons", &g_152027f);
    sub_0a2dc80(m, sync);
    auto* remove = PlayerMenuItem();
    sub_0a2c830(remove, "Remove All Weapons", sub_0519650, 0, 0);
    sub_0a2dc80(m, remove);
    return parent;
}

// @func 0x00519250 sym=_ZL11sub_0519250P13Unk_DMenuItemi
static bool sub_0519250(Unk_DMenuItem* item, I32 msg)
{
    if (msg != 4 || !GetPlayer(0) || sub_037cd90())
        return true;
    U32 id = sub_0be8910((U64)item->m_data);
    auto* def = (const U8*)sub_06be9d0(id);
    if (!def)
        return true;
    U32 look = Unk_NetIsNetGame() ? *(const U32*)(def + 0x28) : 0;
    if (!look)
        look = StringToStringId(*(const char* const*)(def + 0x20), true);
    sub_0bee150(look);
    auto extra = [def]() { return *(const U8* const*)(def + 0x78); };
    if (g_152027f) {
        auto load = [](const char* name) {
            if (name && *name)
                sub_07a05b0(g_1524a70.field_48, name, true);
        };
        load(*(const char* const*)(def + 0x30));
        sub_07a05b0(g_1524a70.field_48, "", true);
        if (extra()) {
            load(*(const char* const*)(extra() + 0x18));
            load(*(const char* const*)(extra() + 0x20));
            load(*(const char* const*)(extra() + 0x28));
        }
    }
    auto ready = [](const char* name) {
        auto* mgr = g_1524a70.field_48;
        return sub_07a0260(mgr, StringToStringId(name, true));
    };
    if (!ready(""))
        return false;
    for (I32 i = 0; i < 2 && extra(); ++i) {
        auto* name = *(const char* const*)(extra() + 0x18 + i * 8);
        if (name && *name && !ready(name))
            return false;
    }
    U32 request[10] = {id, 10000, 0, 0, 0, 0, ~0u, ~0u, 0, 0};
    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
    Unk_BoxedValue p0 = {0, 0, 9}, p1 = {0, 0, 2}, p2 = {0, 0, 1}, p3 = {0, 0, 12};
    sub_0becb40((void**)&p0.m_value, request);
    sub_0becb40((void**)&p3.m_value, &loc);
    Unk_Event ev;
    sub_0084f80(&ev, 0xfb1091a3, nullptr, 0, &p0, &p1, &p2, &p3);
    for (I32 i = 0; i < 2; ++i) {
        RECON_ASSERT(ev.m_numParams < 64, "m_numParams < kMaxFixedParams",
                     "../../shared/src\\ndlib/process/event.h", "PushParam", 184);
        ev.m_params[ev.m_numParams++] = {1, 0, 1};
    }
    sub_0a72050(&ev, GetPlayer(0), false);
    sub_0a72680(&ev);
    return true;
}

// @func 0x00519650 sym=_ZL11sub_0519650P13Unk_DMenuItemi
static bool sub_0519650(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4 && GetPlayer(0) && !sub_037cd90())
        SlotCall<0x218, void>(0);
    return true;
}

// @func 0x00519690
Unk_DMenuItem* sub_0519690()
{
    auto* m = PlayerMenu("Player Weapon Slots");
    auto* parent = Submenu("Player Weapon Slots...", m);
    AddSlot(m, "Short Gun 1...", "Short Gun 1", 0);
    AddSlot(m, "Short Gun 2...", "Short Gun 2", 1);
    AddSlot(m, "Long Gun 1...", "Long Gun 1", 2);
    AddSlot(m, "Long Gun 2...", "Long Gun 2", 3);
    auto* line = PlayerMenuItem(0x90);
    sub_0a29510(line);
    sub_0a2dcc0(m, line);
    Check(m, "Give 2nd Short Gun Holster", sub_0519a10);
    Check(m, "Give 2nd Long Gun Holster", sub_0519a80);
    return parent;
}

// @func 0x005198d0 sym=_ZL11sub_05198d0P13Unk_DMenuItemi
static bool sub_05198d0(Unk_DMenuItem* item, I32 msg)
{
    if (msg != 4 || !GetPlayer(0) || !PlayerSlots() || !item->m_pSubMenu)
        return true;
    auto* m = item->m_pSubMenu;
    Unk_AllocContext ctx = {8};
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(m);
    I32 slot = (I32)item->m_data;
    I32 kind = sub_054f530(slot);
    auto* entry = SlotCall<0x410, const U8*>();
    for (U64 i = 0; i < 15; ++i, entry += 0x30) {
        if (!entry[0x2c] || !*(const U32*)(entry + 4))
            continue;
        auto* def = sub_06be9d0(*(const U32*)(entry + 4));
        if (def && def->m_slotKind == kind) {
            auto* it = PlayerMenuItem();
            sub_0a29930(it, "", sub_051c400, slot, 0);
            sub_0a2dcc0(m, it);
        }
    }
    PopAllocator();
    return true;
}

// @func 0x00519a10 sym=_ZL11sub_0519a10P13Unk_DMenuItemi
static bool sub_0519a10(Unk_DMenuItem* , I32 msg)
{
    return ExtraSlot(msg, 0x6d3f69a5);
}

// @func 0x00519a80 sym=_ZL11sub_0519a80P13Unk_DMenuItemi
static bool sub_0519a80(Unk_DMenuItem* , I32 msg)
{
    return ExtraSlot(msg, 0x656d9371);
}

// @func 0x00519af0
Unk_DMenuItem* sub_0519af0()
{
    return Submenu("Player Buffs...", PlayerMenu("Player Buffs"), sub_0519b50);
}

// @func 0x00519b50 sym=_ZL11sub_0519b50P13Unk_DMenuItemi
static bool sub_0519b50(Unk_DMenuItem* item, I32 msg)
{
    auto* p = GetPlayer(0);
    if (msg != 4 || !p || !item->m_pSubMenu)
        return true;
    auto* m = item->m_pSubMenu;
    Unk_AllocContext ctx = {8};
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(m);
    auto* list = (const U8*)LookupPointer(0x1d2671be);
    auto* buffs = *(const U8* const*)(list + 8);
    for (U32 i = 0; i < *(const U32*)list; ++i) {
        auto* it = PlayerMenuItem(0xc8);
        sub_0a2ae00(it, "", (Unk_DMenuCallback)sub_051c4b0, 1, nullptr, (I32*)(U64)i, 0);
        sub_0a2b040(it, 0, *(const I32*)(buffs + 40*i + 16));
        sub_0a2b0a0(it, 1, 1);
        void* inventory = *(void**)((U8*)p + 0x11c0);
        using Query = int8_t (*)(void*, U32);
        *(I32*)((U8*)it + 0xa0) = 1 + (*(Query*)(*(U8**)inventory + 0x1e0))(inventory, i);
        sub_0a2dcc0(m, it);
    }
    PopAllocator();
    return true;
}

// @func 0x00519c90
Unk_DMenuItem* sub_0519c90(const char* title)
{
    return Submenu(title, PlayerMenu("Weapon Upgrades"), sub_0519cf0);
}

// @func 0x00519cf0 sym=_ZL11sub_0519cf0P13Unk_DMenuItemi
static bool sub_0519cf0(Unk_DMenuItem* item, I32 msg)
{
    if (msg != 4 || !GetPlayer(0) || !PlayerSlots() || !item->m_pSubMenu)
        return true;
    auto* m = item->m_pSubMenu;
    Unk_AllocContext ctx = {8};
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(m);
    if (GetPlayer(0) && PlayerSlots()) {
        auto* entry = SlotCall<0x410, const U8*>();
        for (U64 i = 0; i < 15; ++i, entry += 0x30) {
            if (entry[0x2c]) {
                U32 id = *(const U32*)(entry + 4);
                auto* sub = PlayerMenu("");
                auto* it = PlayerMenuItem();
                sub_0a2cdc0(it, "", sub, sub_051c500, id);
                sub_0a2dcc0(m, it);
            }
        }
    }
    PopAllocator();
    return true;
}

// @func 0x00519e50
void sub_0519e50(Unk_DMenu* m)
{
    auto* sub = PlayerMenu("Dismemberment");
    static const struct { const char* text; U32 id; } parts[] = {
        {"Head", 0x9c4fb3b0}, {"Left Arm", 0xf23d57ff}, {"Right Arm", 0xc7ccd918},
        {"Left Leg", 0xce0d66d3}, {"Right Leg", 0xbed82340}
    };
    for (const auto& part : parts) {
        auto* it = PlayerMenuItem();
        sub_0a29930(it, part.text, sub_05186d0, part.id, 0);
        sub_0a2dcc0(sub, it);
        char text[128];
        sub_01316e0(text, "%s (destroy)", part.text);
        it = PlayerMenuItem();
        sub_0a29930(it, text, sub_05186f0, part.id, 0);
        sub_0a2dcc0(sub, it);
    }
    sub_0a2dcc0(m, Submenu("Dismemberment...", sub));
}

// @func 0x0051a190
Unk_DMenuItem* sub_051a190()
{
    struct Entry { const char* text; U32 id; };
    static const Entry states[] = {
        {"none", 0xffffffff}, {"facial-calm-a", 0xfe9226f2},
        {"face-cover-return-alert", 0x10cf8334}, {"face-land-hard-4", 0x1d2d8da5},
        {"face-land-hard-3", 0x036adda0}, {"face-fight-idm", 0x966c684b},
        {"face-fight-kill", 0xac26f379}, {"face-dead-1", 0x1a841e79}, {}
    };
    auto* m = PlayerMenu("Face");
    auto* parent = Submenu("Face...", m);
    auto* it = PlayerMenuItem(0xc0);
    sub_0a29d30(it, "Face animation override", states, sub_0a29e90, (U64)&g_1520284, 0, 0);
    sub_0a2dcc0(m, it);
    return parent;
}

// @func 0x0051a340
bool sub_051a340(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4) {
        auto h = Unk_NetHandleOf(GetPlayer(0));
        Unk_BoxedValue r, empty = {};
        sub_0a71ca0(&r, nullptr, 0, 0xaa0d375, h.m_pRec, h.m_id,
                    &empty, &empty, &empty, &empty);
    }
    return false;
}

// @func 0x0051a400 sym=_ZL27ProcessDrawTiltInfo_FactoryPvS_
static void* ProcessDrawTiltInfo_Factory(void*, void* mem)
{
    if (!mem)
        mem = ::operator new(sizeof(ProcessDrawTiltInfo));
    return new (mem) ProcessDrawTiltInfo;
}

// @func 0x0051a440
bool sub_051a440(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4) {
        if (TiltInfoLive())
            sub_0a7f5c0(g_15f4fc8.m_pRec, g_15f4fc8.m_id);
        else {
            Unk_SpawnInfo_14ed1f0 info(0xa93715b1);
            g_15f4fc8 = Unk_NetHandleOf(sub_0a80bb0(&info, nullptr));
        }
    }
    return TiltInfoLive();
}

// @func 0x0051a530
void sub_051a530(U32 damage)
{
    auto* p = GetPlayer(0);
    if (!p || sub_0a7f180(p, 0x4f875693))
        return;
    U8 a = g_15f5110[0x71], b = g_15f5110[0xb6];
    U32& state = *(U32*)((U8*)p + 0x136c);
    U32 old = state;
    g_15f5110[0x71] = g_15f5110[0xb6] = 0;
    state = 0;
    auto q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    auto dir = UnkQ_Rotate(q, _mm_setr_ps(0, 0, 1, 0));
    alignas(16) U8 data[0x9c0];
    auto* event = (Unk_NetAttack*)data;
    sub_003c350(event, 0);
    *(void* const**)data = g_1476240 + 2;
    sub_0a7b8e0((BoundFrame*)(data + 0x880));
    *(U32*)(data + 0x8e0) = 1;
    memset(data + 0x8f0, 0, 0xc4);
    event->field_9b4 &= 0xfc00;
    *(U32*)(data + 0xb4) = 1;
    event->m_damage = damage;
    *(U32*)(data + 0x108) = damage;
    _mm_store_ps((float*)(data + 0xc0), _mm_sub_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, dir));
    _mm_store_ps((float*)(data + 0xd0), dir);
    event->field_878 &= ~2;
    event->field_9b4 &= ~0x80;
    auto h = Unk_NetHandleOf(p);
    sub_003c800(event, h.m_pRec, h.m_id);
    g_15f5110[0x71] = a;
    g_15f5110[0xb6] = b;
    state = old;
    sub_003c7e0(event);
}

// @func 0x0051a760
bool sub_051a760(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4 && GetPlayer(0))
        sub_051a530(10);
    return false;
}

// @func 0x0051a790
bool sub_051a790(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4 && GetPlayer(0))
        sub_051a530(10000);
    return false;
}

// @func 0x0051a7c0
bool sub_051a7c0(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4) {
        if (sub_04ab0c0(0)) {
            sub_049c6d0(0);
            sub_0749b30(sub_0748060(0));
        } else {
            sub_049c760(0);
            // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x51a7f6].
            struct { I32 value; U32 unk; } t;
            t.value = 0;
            sub_0bc8410(0, 150, &t.value, 1, 0);
            sub_0749df0(sub_0748060(0));
        }
    }
    return sub_04ab0c0(0) != nullptr;
}

// @func 0x0051a840
bool sub_051a840(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4) {
        if (sub_04ab0c0(1)) {
            sub_049c6d0(1);
            sub_0749b30(sub_0748060(1));
        } else {
            sub_049c760(1);
            sub_0749df0(sub_0748060(1));
        }
    }
    return sub_04ab0c0(1) != nullptr;
}

// @func 0x0051a8a0
bool sub_051a8a0(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    for (I32 i = 0; i < 2; ++i) {
        if (auto* p = GetPlayer(i)) {
            auto* hp = (Unk_HealthIface*)p->field_3e8;
            hp->vf_50(hp->vf_b8());
        }
    }
    return true;
}

// @func 0x0051a920
bool sub_051a920(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    ResetStats(g_15eed78, 0, 0);
    return true;
}

// @func 0x0051a940
bool OnExecuteForcePostPerTaskStats(Unk_DMenuItem*, I32 msg)
{
    if (msg != 4)
        return false;
    auto* manager = Unk_ProcessFromHandle(g_164a9c8.m_pRec, g_164a9c8.m_id);
    RECON_ASSERT(manager && *(void**)((U8*)manager + 0xc8),
                 "pTaskMgr && pTaskMgr->m_gameTaskSubnode",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-menu.cpp", "OnExecuteForcePostPerTaskStats", 1411);
    sub_04f9950(g_15eed78, *(void**)((U8*)manager + 0xc8), false);
    return true;
}

// @func 0x0051aa30
bool OnExecuteForcePostPerDeathStats(Unk_DMenuItem*, I32 msg)
{
    if (msg != 4)
        return false;
    auto* manager = Unk_ProcessFromHandle(g_164a9c8.m_pRec, g_164a9c8.m_id);
    RECON_ASSERT(manager && *(void**)((U8*)manager + 0xc8),
                 "pTaskMgr && pTaskMgr->m_gameTaskSubnode",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-menu.cpp", "OnExecuteForcePostPerDeathStats", 1423);
    sub_04f9950(g_15eed78, *(void**)((U8*)manager + 0xc8), true);
    return true;
}

// @func 0x0051ab30
bool sub_051ab30(Unk_DMenuItem* , I32 msg)
{
    if (msg != 4)
        return false;
    sub_04f8f30(g_15eed78);
    return true;
}

// @func 0x0051ab50
bool sub_051ab50(Unk_DMenuItem* , I32 msg)
{
    auto* p = GetPlayer(0);
    if (!p)
        return false;
    auto flag = [p]() -> bool& {
        void* ctl = *(void**)((U8*)p + 0x1190);
        using Query = U8* (*)(void*);
        return *(bool*)&(*(Query*)(*(U8**)ctl + 0x120))(ctl)[0xd0];
    };
    if (msg == 4) {
        bool before = flag();
        flag() = !before;
    }
    return flag();
}

// @func 0x0051abd0
void sub_051abd0(Unk_DMenu* m)
{
    Check(m, "Player1", sub_051a7c0);
    Check(m, "Player2", sub_051a840);
}

// @func 0x0051ac50
void sub_051ac50(Unk_DMenu* m)
{
    Check(m, "Camera based cover transitions", sub_0a298a0, g_15f5110 + 0x20f);
    auto* line = PlayerMenuItem(0x90);
    sub_0a29510(line);
    sub_0a2dcc0(m, line);
    Toggle(m, "Inside Switch Camera", g_15f5110 + 0x6e);
    Toggle(m, "Disable shared cover", g_15f5110 + 0x203);
    Action(m, "Draw cover probes", sub_051ab50);
}

// @func 0x0051ad60
void sub_051ad60(Unk_DMenu* m, float* speed)
{
    PlayerSlider(m, "Swim Speed Normal", speed, 0, 100);
    PlayerSlider(m, "Swim Speed Spring", speed + 1, 0, 100, 0.1f, 1);
    PlayerSlider(m, "Swim Velocity Spring", speed + 2, 0, 100, 0.1f, 1);
    PlayerSlider(m, "Swim Speed Start Spring", speed + 3, 0, 100, 0.1f, 1);
    PlayerSlider(m, "Swim Speed Stop Spring", speed + 4, 0, 100, 0.1f, 1);
    PlayerSlider(m, "Dive Y Speed Start", speed + 5, -100, 0, 0.1f, 1);
    PlayerSlider(m, "Dive Y Speed Loop", speed + 6, -100, 0, 0.1f, 1);
    PlayerSlider(m, "Dive Y Speed Spring", speed + 7, 0, 100, 0.1f, 1);
}

// @func 0x0051b050
void sub_051b050(Unk_DMenu* m)
{
    auto* swim = (float*)LookupPointer(0xbb9ed00b);
    Check(m, "Swim debug output", sub_0a298a0, g_15f5110 + 0x1e4);
    Check(m, "Swim debug Animation", sub_0a298a0, g_15f5110 + 0x1e5);
    Check(m, "Swim debug Velocity", sub_0a298a0, g_15f5110 + 0x1e6);
    Check(m, "Swim debug Water Info", sub_0a298a0, g_15f5110 + 0x1e7);
    Check(m, "Swim display Water Probe", sub_0a298a0, g_15f5110 + 0x1e8);
    Check(m, "Swim debug Exit Water", sub_0a298a0, g_15f5110 + 0x1e9);
    FloatSetting(m, "Debug Flow Strength", g_15f5110 + 0x1ec, 0, 1);
    auto* normal = PlayerMenu("Default speed");
    sub_051ad60(normal, swim);
    sub_0a2dcc0(m, Submenu("Default speed...", normal));
    auto* underwater = PlayerMenu("Underwater speed");
    sub_051ad60(underwater, swim + 9);
    sub_0a2dcc0(m, Submenu("Underwater speed...", underwater));
    PlayerSlider(m, "Redive delay", swim + 18, 0, 100);
    PlayerSlider(m, "Surface underwater damage level", swim + 20, 0, 1);
    PlayerSlider(m, "Dive underwater damage level", swim + 21, 0, 1);
    Check(m, "Enable swim meter", sub_0a298a0, g_15f5110 + 0x1f0);
    Check(m, "Enable swim tilted Y", sub_0a298a0, g_15f5110 + 0x1f1);
    FloatSetting(m, "Swimmable Water Level", g_15f5110 + 0x1f4, 0, 3);
}

// @func 0x0051b4a0
void sub_051b4a0(Unk_DMenu* m)
{
    Check(m, "Push Object Enable Hand Ik", sub_0a298a0, g_15f5110 + 0x265);
    Check(m, "Push Object Player Predict Collision", sub_0a298a0, g_15f5110 + 0x258);
    Check(m, "Push Object Box Predict Collision", sub_0a298a0, g_15f5110 + 0x257);
    Check(m, "Draw Push Object Physics Info", sub_0a298a0, g_15f5110 + 0x259);
    Check(m, "Draw Push Object Ik", sub_0a298a0, g_15f5110 + 0x25a);
    Check(m, "Draw Push Object Anim Info", sub_0a298a0, g_15f5110 + 0x25b);
    Check(m, "Draw Push Object Impulse Arc", sub_0a298a0, g_15f5110 + 0x25c);
    Check(m, "Draw Push Object Force Direction", sub_0a298a0, g_15f5110 + 0x25d);
    Check(m, "Draw Push Object Grab Ap", sub_0a298a0, g_15f5110 + 0x25e);
    Check(m, "Draw Push Object Magnet Probes", sub_0a298a0, g_15f5110 + 0x25f);
    Check(m, "Draw Push Object Tap Registration", sub_0a298a0, g_15f5110 + 0x260);
    Check(m, "Draw Push Object Location History", sub_0a298a0, g_15f5110 + 0x261);
    Check(m, "Lower Object Center Of Mass By Code", sub_0a298a0, g_15f5110 + 0x262);
    FloatSetting(m, "Override Mass", g_15f5110 + 0x268, 100, 10000, 10, 100);
    FloatSetting(m, "Override Friction", g_15f5110 + 0x26c, 0, 1);
    FloatSetting(m, "Override Damping", g_15f5110 + 0x270, 0, 10, 0.1f, 1);
    FloatSetting(m, "Follow Spline Path Rotation Force Factor", g_15f5110 + 0x274, 0, 20, 0.1f, 1);
    Check(m, "Force All Push Object Physics Driven", sub_0a298a0, g_15f5110 + 0x263);
    Check(m, "Force All Push Object Game Driven", sub_0a298a0, g_15f5110 + 0x264);
    Check(m, "Allow Push Object Dynamic Tap Registration Anywhere", sub_0a298a0, g_15f5110 + 0x266);
    Check(m, "Debug Draw Buoyancy", sub_0a298a0, *(U8**)&g_1512ea8 + 0x604);
    Check(m, "Test Ellie Exit Pallet", sub_0a298a0, g_15f5110 + 0x267);
}

// @func 0x0051b9e0
void sub_051b9e0(Unk_DMenu* m)
{
    Check(m, "Draw Lean Probes", sub_0a298a0, g_15f5110 + 0x278);
    Check(m, "Draw Lean Find Top Probes", sub_0a298a0, g_15f5110 + 0x27c);
    Check(m, "Draw Gap Detection Probes", sub_0a298a0, g_15f5110 + 0x279);
    Check(m, "Draw Gap Detection Probes (Sweep)", sub_0a298a0, g_15f5110 + 0x27a);
    Check(m, "Draw Gap Detection Probes (Extra)", sub_0a298a0, g_15f5110 + 0x27b);
    Check(m, "Draw Putdown Detection Probes", sub_0a298a0, g_15f5110 + 0x27d);
    Check(m, "Draw Vertical Drop Probes", sub_0a298a0, g_15f5110 + 0x27e);
    Check(m, "Debug Carry Object Attach", sub_0a298a0, g_15f5110 + 0x282);
    FloatSetting(m, "Plank Place Start Distance", g_15f5110 + 0x284, 0, 2);
    FloatSetting(m, "Plank Distance Increment", g_15f5110 + 0x288, 0, 2);
    Check(m, "Allow Leaning Ladders Anywhere (no region)", sub_0a298a0, g_15f5110 + 0x2cd);
    Check(m, "Draw Ladder/Plank Pickup Probes", sub_0a298a0, g_15f5110 + 0x280);
    Check(m, "Draw Ladder/Plank Taps", sub_0a298a0, g_15f5110 + 0x281);
    FloatSetting(m, "Lean Object Y Offset 0", g_15f5110 + 0x28c, 0, 3);
    FloatSetting(m, "Lean Object Y Offset 1", g_15f5110 + 0x290, 0, 3);
    FloatSetting(m, "Lean Object Zero Value Leaner", g_15f5110 + 0x298, 0, 6);
    FloatSetting(m, "Put Down Y Offset 2", g_15f5110 + 0x294, 0, 3);
    FloatSetting(m, "Lean Object Probe Length", g_15f5110 + 0x29c, 0, 5);
    FloatSetting(m, "Pull Ladder Up Horizontal Offset", g_15f5110 + 0x2a0, 0, 5);
    FloatSetting(m, "Find Ladder Top Tap Distance", g_15f5110 + 0x2a4, 0, 5);
    FloatSetting(m, "Find No Place Down Ladder Plank Distance", g_15f5110 + 0x2a8, 0, 5);
    FloatSetting(m, "Find No Pickup Ladder Plank Distance", g_15f5110 + 0x2a8, 0, 5);
    FloatSetting(m, "Vertical Drop Find Ground Offset 0", g_15f5110 + 0x2b0, 0, 5);
    FloatSetting(m, "Vertical Drop Find Ledge Offset 0", g_15f5110 + 0x2b4, 0, 5);
    FloatSetting(m, "Vertical Drop Min Height", g_15f5110 + 0x2bc, 0, 5);
    FloatSetting(m, "Vertical Drop Max Height", g_15f5110 + 0x2c0, 0, 7);
    FloatSetting(m, "Generator Minigame Debug Percent 0", g_15f5110 + 0x2c4, 0, 1);
    FloatSetting(m, "Generator Minigame Debug Percent 1", g_15f5110 + 0x2c8, 0, 1);
}

// @func 0x0051c1f0
void sub_051c1f0(Unk_DMenu* m)
{
    auto* it = PlayerMenuItem(0xc8);
    const I32 count = (I32)g_15686f0.sub_00313c0();
    Unk_DMenuIntPair range = {0, count}, steps = {1, 1};
    sub_0a2aed0(it, "Test Medal Index", &g_15f4f30, &range, &steps);
    sub_0a2dcc0(m, it);
    Action(m, "Display Selected Medal Popup", sub_051c2a0);
}

// @func 0x0051c2a0 sym=_ZL11sub_051c2a0P13Unk_DMenuItemi
static bool sub_051c2a0(Unk_DMenuItem* , I32 msg)
{
    if (msg == 4)
        g_15686f0.sub_00312a0(0, g_15f4f30);
    return true;
}

// @func 0x0051c2d0
void sub_051c2d0(Unk_DMenu* m)
{
    Toggle(m, "Always Enable Photo Mode", g_158bf10 + 0x68);
    Toggle(m, "Hide Only the Player", g_158bf10 + 0x6b);
    Toggle(m, "Show Exit Popup", g_158bf10 + 0x69);
    Toggle(m, "No FOV Limit in IGCs", g_158bf10 + 0x6a);
    FloatSetting(m, "Forced Ceiling Clip Height (0 = off)", g_158bf10 + 0x6c, 0, 10, 0.1f, 1);
}

// @func 0x0051c400 sym=_ZL11sub_051c400P13Unk_DMenuItemi
static bool sub_051c400(Unk_DMenuItem* item, I32 msg)
{
    if (!GetPlayer(0) || !PlayerSlots())
        return false;
    I32 slot = (I32)item->m_data;
    U32 id = StringToStringId(*(const char**)((U8*)item + 0x28), false);
    if (msg == 4)
        SlotCall<0x440, void>(slot, id);
    auto* current = SlotCall<0x108, void*>(slot);
    return current && sub_06c0f30(current) == id;
}

// @func 0x0051c4b0
I32 sub_051c4b0(Unk_DMenuItem* item, I32 msg, I32 value)
{
    auto* p = GetPlayer(0);
    if (msg == 4 && p) {
        void* inventory = *(void**)((U8*)p + 0x11c0);
        using Set = void (*)(void*, U32, int8_t);
        (*(Set*)(*(U8**)inventory + 0x1d0))(inventory, (U32)item->m_data, (int8_t)(value - 1));
    }
    return value;
}

// @func 0x0051c500 sym=_ZL11sub_051c500P13Unk_DMenuItemi
static bool sub_051c500(Unk_DMenuItem* item, I32 msg)
{
    if (msg != 4 || !item->m_pSubMenu || !GetPlayer(0) || !PlayerSlots())
        return true;
    auto* m = item->m_pSubMenu;
    Unk_AllocContext ctx = {8};
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(m);
    U32 id = (U32)item->m_data;
    int8_t levels[11] = {};
    if (auto* active = SlotCall<0x438, const U8*>(id))
        memcpy(levels, active + 0x700, 11);
    else if (auto* stored = SlotCall<0x420, const U8*>(id))
        memcpy(levels, stored + 8, 11);
    g_15f3e74 = id;
    if (auto* limits = (const U8*)sub_06c2540(id)) {
        for (I32 i = 0; i < 11; ++i, limits += 16) {
            if (*(const I32*)limits <= 0)
                continue;
            auto* it = PlayerMenuItem(0xc8);
            sub_0a2ae00(it, sub_06c2590(i), (Unk_DMenuCallback)sub_051c6d0, 2, nullptr, (I32*)(U64)i, 0);
            sub_0a2b040(it, 0, *(const I32*)limits);
            sub_0a2b0a0(it, 1, 1);
            *(I32*)((U8*)it + 0xa0) = levels[i];
            sub_0a2dcc0(m, it);
        }
    }
    PopAllocator();
    return true;
}

// @func 0x0051c6d0
I32 sub_051c6d0(Unk_DMenuItem* item, I32 msg, I32 value)
{
    if (msg == 4 && GetPlayer(0) && PlayerSlots()) {
        I32 index = (I32)item->m_data;
        if (auto* active = SlotCall<0x438, ProcessWeaponBase*>(g_15f3e74))
            active->sub_06c23f0(index, (int8_t)value, 0);
        else if (auto* stored = SlotCall<0x420, U8*>(g_15f3e74))
            stored[8 + index] = (U8)value;
    }
    return value;
}

// @func 0x0051c780 sym=_ZN19ProcessDrawTiltInfoD1Ev
// @func 0x0051c790 sym=_ZN19ProcessDrawTiltInfoD0Ev
ProcessDrawTiltInfo::~ProcessDrawTiltInfo() {}

// @func 0x0051c7b0
I32 ProcessDrawTiltInfo::vf_60(Unk_ProcessSpawnInfo*)
{
    return 0;
}

// @func 0x0051c7c0
U32 ProcessDrawTiltInfo::vf_80()
{
    return 0;
}

// @func 0x0051c7d0
void ProcessDrawTiltInfo::ProcessUpdate()
{
    sub_0a47290((Unk_Joypad*)(*(U8**)((U8*)&g_1524a70 + 0x18) + 0x830));
}

// @func 0x0051c7f0
void sub_051c7f0()
{
    g_15f3e70 = 0;
    static const char name[] = "ProcessDrawTiltInfo";
    StringId32 id = StringToStringId(name, true);
    sub_0beb8e0(&g_15f4f38, (void*)name, id, ProcessDrawTiltInfo_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15f4f38, g_1520448);
    g_15f4fc8 = {};
    for (auto& h : g_15f3f20)
        h = {};
    for (auto& h : g_15f4720)
        h = {};
    g_15f4fe0 = 0;
}

// Unreferenced leaves (player8).
// Each has a separate .eh_frame range in this TU, no incoming code xref
// or relocated pointer, and no register or stack parameter reads. The
// empty argument lists model the observed ABI only. Original parameters,
// class membership and source-level types cannot be established.

// @func 0x000518710
void sub_0518710()
{
    // [V] Single ret, with no side effects.
}

// @func 0x00051c3f0
void sub_051c3f0()
{
    // [V] Single ret, with no side effects.
}
