// TU 845, 0x8302a0 to 0x83287c, 43 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-845.h"

static Menu *g_164a750, *g_164a758;
static bool g_164a748, g_164a749, g_164a760, g_164a761;
template<class T> static T& at(void* p, int off)
{
    return *(T*)((U8*)p + off);
}
template<class R = void> static R invoke(void* p, int slot)
{
    return at<R(*)(void*)>(*(void**)p, slot)(p);
}
static U8* service(int offset = 0) { return at<U8*>(&g_1524a70, offset); }
static const char* name(void* p) { return *(const char**)p; }

static Menu* menu(const char* label)
{
    Menu* m = (Menu*)::operator new(0xb0);
    sub_0a2d900(m, label, 0, 0);
    return m;
}
static void separator(Menu* m)
{
    Item* i = (Item*)::operator new(0x90);
    sub_0a29510(i);
    sub_0a2dcc0(m, i);
}
static void child(Menu* m, const char* label, Menu* sub)
{
    Item* i = (Item*)::operator new(0xa0);
    sub_0a2cdc0(i, label, sub, nullptr, 0);
    sub_0a2dcc0(m, i);
}
static void option(Menu* m, const char* label, Unk_DMenuCallback cb, U64 flag = 0)
{
    Item* i = (Item*)::operator new(0xa0);
    sub_0a29930(i, label, cb, 0, flag);
    sub_0a2dcc0(m, i);
}
static void button(Menu* m, const char* label, Unk_DMenuCallback cb)
{
    Item* i = (Item*)::operator new(0xa0);
    sub_0a2c830(i, label, cb, 0, 0);
    sub_0a2dcc0(m, i);
}
static void toggle(Menu* m, const char* label, bool& value)
{
    Item* i = (Item*)::operator new(0xa0);
    sub_0a29830(i, label, &value);
    sub_0a2dcc0(m, i);
}

// @func 0x008307d0
void sub_08307d0(Menu* m)
{
    sub_0a2da80(m);
    sub_0832c30(sub_0834f10(g_164a780), 0x9cab8bc3, sub_0831680, m, false);
    sub_0a28820(0, 1);
}

// @func 0x00830820
void sub_0830820(Menu* m)
{
    sub_0a2da80(m);
    if (auto* g = sub_0834ea0(g_164a780, 0xd45f3154))
        sub_0832c30(g, 0x9cab8bc3, sub_0831680, m, false);
    sub_0a28820(0, 1);
}

// @func 0x00830870
void sub_0830870(Menu* m)
{
    sub_0a2da80(m);
    if (auto* g = sub_0834ea0(g_164a780, 0xf0f3d6c8))
        sub_0832c30(g, 0x9cab8bc3, sub_0831680, m, false);
    sub_0a28820(0, 1);
}

// @func 0x008308c0
void sub_08308c0(Menu* m)
{
    Unk_AllocContext allocator = {10};
    PushAllocator(&allocator, "", 0, "");
    sub_0a2da80(m);
    sub_0832c30(sub_0834f10(g_164a780), 0x9cab8bc3, sub_0831770, m, false);
    PopAllocator();
}

// @func 0x00830920
void sub_0830920(Menu* m)
{
    Unk_AllocContext allocator = {10};
    PushAllocator(&allocator, "", 0, "");
    sub_0a2da80(m);
    sub_0832c30(sub_0834ea0(g_164a780, 0xf0f3d6c8), 0x9cab8bc3, sub_0831770, m, false);
    PopAllocator();
}

// @func 0x00830990
bool sub_0830990(Item*, I32 msg)
{
    if (msg != 4)
        return false;
    Node* n = sub_0835960(g_164a780, false);
    if (!n)
        return false;
    auto* mgr = (Unk_1568970*)service(0x20);
    sub_0a307a0(mgr, nullptr);
    sub_0a30870(mgr, 0);
    invoke(service(), 0x110);
    sub_0836be0(n, sub_0836450(n));
    return true;
}

// @func 0x00830a10
bool sub_0830a10(Item*, I32) { return false; }

// Q14: each menu callback dispatches its own constant message in place.
// Resolve through the handle so a null record exits before reading the ID.
template<U32 Message>
static inline bool sendTask()
{
    Process* p = Unk_ProcessFromHandle(g_164a9c8);
    if (!p)
        return false;

    // Q14: read the recipient before preparing the four empty arguments.
    auto* receiver = p->m_pHandle;
    const U32 receiverId = p->field_8c;

    // PushParam ignores m_extra when the type is invalid.
    Unk_BoxedValue a, b, c, d, reply;
    a.m_type = 0;
    a.m_value = 0;
    b.m_type = 0;
    b.m_value = 0;
    c.m_type = 0;
    c.m_value = 0;
    d.m_type = 0;
    d.m_value = 0;
    sub_0a71ca0(&reply, nullptr, 0, Message, receiver, receiverId, &a, &b, &c, &d);
    return true;
}

// @func 0x00830a20
bool sub_0830a20(Item*, I32 msg) { return msg == 4 && sendTask<0x17ee2ac8>(); }

// @func 0x00830b50
bool sub_0830b50(Item*, I32 msg) { return msg == 4 && sendTask<0x2061c32f>(); }

// Express the camera quaternion in the level or player frame. The output
// commands retain the conversions but no diagnostic print calls in this build.
static Vec relative(Vec base, Vec local)
{
    auto a = base.m, b = local.m;
    return _mm_setr_ps(
        a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
        a[3]*b[1]+a[1]*b[3]+a[2]*b[0]-a[0]*b[2],
        a[3]*b[2]+a[2]*b[3]+a[0]*b[1]-a[1]*b[0],
        a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]);
}
static Vec inverse(Vec q) { return _mm_setr_ps(-q.m[0], -q.m[1], -q.m[2], q.m[3]); }
static void convert(Vec q, bool charter)
{
    sub_0c73ed0(q, 0);
    if (charter) {
        float x = q.m[0], y = q.m[1], z = q.m[2], w = q.m[3];
        Vec forward = _mm_setr_ps(-2*(x*z+w*y), -2*(y*z-w*x), 2*(x*x+y*y)-1, 0);
        Vec up = _mm_setr_ps(2*(x*y-w*z), 1-2*(x*x+z*z), 2*(y*z+w*x), 0);
        sub_0c73ed0(sub_0c6e230(forward, up, true), 0);
    }
}
static Vec objectRotation(Process* object)
{
    auto loc = at<BoundFrame>(object, 0xd0).GetLocatorWs();
    return at<Vec>(&loc, 16);
}

// @func 0x00830c80
bool sub_0830c80(Item* item, I32 msg)
{
    if (msg != 4)
        return false;
    bool charter = at<U32>(item, 0x48) != 0;
    Node* n = sub_0835960(g_164a780, false);
    Level* level = nullptr;
    auto* levels = (Unk_LevelMgr*)service(0x48);
    if (n)
        level = sub_079f680(levels, n->field_20);
    else if (at<U32>(service(), 8))
        level = sub_079f680(levels, StringToStringId(at<const char*>(service(), 0x10), true));
    Vec frame = _mm_setr_ps(0,0,0,1);
    if (level && at<void*>(level, 0x1b0)) {
        alignas(64) U8 job[128];
        sub_0c6acc0((Unk_c6acc0_out*)job);
        if (void* root = at<void*>(level, 0x1b0)) {
            bool worker = sub_0c6acc0((Unk_c6acc0_out*)job);
            frame = inverse(at<Vec>(root, worker && (job[0x38] & 128) ? 0xc0 : 0xa0));
        }
    }
    convert(relative(frame, at<Vec>(g_172db10, 16)), charter);
    {
        const U32 ids[] = {0xcde4b742,0x14fef648,0x1537bd2d,0xf2e3e280,0x10be378c,
                           0x7c49572b,0x8b378975,0xaeac5744,0x3f283651,0x6ce7e451,0xe3d10a7a};
        for (U32 id : ids)
            if (auto* object = sub_07eaa10(id))
                convert(relative(frame, objectRotation(object)), false);
    }
    return false;
}

// @func 0x00831000
bool sub_0831000(Item*, I32 msg)
{
    if (msg == 4)
        if (auto* player = sub_07eaa10(0xcde4b742))
            convert(relative(inverse(objectRotation(player)), at<Vec>(g_172db10, 16)), true);
    return false;
}

// @func 0x00831210
bool sub_0831210(Item*, I32 msg)
{
    if (msg == 4 && sub_08375f0())
        g_16477d0.Request(1, sub_0810ac0(), g_16477d0.m_autoSaveDataId, 0, 0, -1, false);
    return false;
}

// @func 0x00831270
bool sub_0831270(Item*, I32 msg)
{
    if (msg == 4 && sub_08375f0())
        g_16477d0.Request(2, sub_0810ac0(), g_16477d0.m_autoSaveDataId, 0, 0, -1, false);
    return false;
}

// @func 0x008312d0
bool sub_08312d0(Item*, I32 msg)
{
    if (msg == 4)
        if (Node* n = sub_0835960(g_164a780, false)) {
            sub_0836410(n, sub_0836450(n), false, true, true);
            return true;
        }
    return false;
}

// @func 0x00831320
bool sub_0831320(Item*, I32 msg)
{
    if (msg == 4)
        sub_0648940();
    return false;
}

// @func 0x00831340
bool sub_0831340(Item*, I32 msg)
{
    if (msg == 4) {
        auto* graph = sub_0834f10(g_164a780);
        g_164a760 = false;
        g_164a761 = false;
        sub_0832fb0(graph, 0xa4576adb, 0x8bd6e756, sub_0832740, nullptr, false);
    }
    return false;
}

// @func 0x008302a0
Menu* sub_08302a0()
{
    Menu* m = menu("Tasks");
    g_164a750 = menu("Play Task");
    at<void(*)(Menu*)>(g_164a750, 0x68) = sub_08307d0;
    child(m, "Play Task...", g_164a750);
    g_164a758 = menu("Play Dlc 1 Task");
    at<void(*)(Menu*)>(g_164a758, 0x68) = sub_0830820;
    child(m, "Play Dlc 1 Task...", g_164a758);
    option(m, "Re-play current task", sub_0830990);
    option(m, "Re-play last played task", sub_0830a10);
    option(m, "Fail current task", sub_0830a20);
    option(m, "Complete current task", sub_0830b50);
    separator(m);
    option(m, "Output continue spawners to TTY (Charter format)", sub_0830c80, 1);
    option(m, "Output continue spawners to TTY (Internal format)", sub_0830c80);
    option(m, "Output player relative camera spawner to TTY (Charter format)", sub_0831000);
    separator(m);
    button(m, "Save progress", sub_0831210);
    button(m, "Load progress", sub_0831270);
    button(m, "Remember checkpoint", sub_08312d0);
    toggle(m, "Enable savedata load log (y:/big4/savedata.log)", at<bool>(service(), 0x2e95));
    separator(m);
    toggle(m, "Keep Previous Inventory on Task Skip", at<bool>(service(), 0x2e96));
    toggle(m, "Suppress Active Task Display", g_164aa00);
    toggle(m, "Kill Player Before Next Task Complete", g_1600bf0);
    toggle(m, "Kill Player After Next Task Complete", g_1600bf1);
    button(m, "Set Completed Difficulty On All Tasks", sub_0831320);
    separator(m);
    toggle(m, "Capture gameplay", g_164a748);
    toggle(m, "Replay gameplay with continue screenshot", g_164a749);
    button(m, "Test minor checkpoint and rollback flags", sub_0831340);
    return m;
}

// @func 0x00831390
void sub_0831390(U32 id)
{
    char path[256];
    snprintf(path, sizeof(path), "%s/cfg/task.cfg", service() + 0x918);
    I32 file;
    if (g_1743038.sub_0a489b0(path, &file, 0x242, 0) <= 0) {
        g_1743038.sub_0a48d30(file, &id, sizeof(id), 0);
        g_1743038.sub_0a48ab0(file);
    }
}

// @func 0x00831420
void sub_0831420(Node* n)
{
    if (!n || !n->m_pDef)
        return;
    Def* d = n->m_pDef;
    auto* main = sub_0834ea0(g_164a780, 0x6e51b48f);
    auto* other = sub_0834ea0(g_164a780, 0xf0f3d6c8);
    auto* dlc = sub_0834ea0(g_164a780, 0xd45f3154);
    if (main && d->m_pGraph == main)
        sub_08314e0(g_164a750, d, n);
    else if ((!other || d->m_pGraph != other) && dlc && d->m_pGraph == dlc)
        sub_08314e0(g_164a758, d, n);
}

static bool selectItem(Menu* m, Item* entry)
{
    if (!m || !entry)
        return false;
    I32 index = sub_0a2e5c0(m, entry);
    if (index < 0)
        return false;
    sub_0a2f2a0(m, index);
    return true;
}

// @func 0x008314e0
void sub_08314e0(Menu* m, Def* d, Node* n)
{
    if (!m || !d || !n)
        return;
    Item* parent = sub_0a2f3e0(m);
    if (!selectItem(sub_0a2f410(m), parent))
        return;
    char label[128];
    snprintf(label, sizeof(label), "%s...", name(d));
    Item* entry = sub_0a2de60(m, label, 0);
    if (entry && invoke<bool>(entry, 0x40) && selectItem(m, entry))
        if (Menu* child = at<Menu*>(entry, 0x98))
            selectItem(child, sub_0a2de60(child, name(n), 0));
}

// @func 0x00831610
void sub_0831610(bool refresh)
{
    if (g_164a750) {
        invoke(g_164a750, 0x20);
        invoke(g_164a758, 0x20);
        if (refresh) {
            invoke(g_164a750, 0x38);
            invoke(g_164a758, 0x38);
        }
    }
}

// @func 0x00831670
Unk_ScriptValue sub_0831670(int, Unk_ScriptValue*, const void*) { return Unk_SV(0); }

// Q14: each task menu callback embeds its own null-check policy and
// passes its corresponding visitor directly to the graph traversal.
template<bool Check>
static inline bool addTask(void* graph, U32 id, Menu* m)
{
    if (id == 0x9cab8bc3 || id == 0xb02f292d)
        return true;
    if (id == 0xe54a145) {
        separator(m);
        return true;
    }
    Def* d = sub_0832ba0(graph, id);
    if (Check && !d)
        return true;
    // Q14: allocate the submenu before reading the definition's name.
    Menu* sub = (Menu*)::operator new(0xb0);
    sub_0a2d900(sub, name(d), 0, 0);
    sub_0833a30(d, 0x9cab8bc3, Check ? sub_0832670 : sub_0831930, sub, false);
    char label[128];
    snprintf(label, sizeof(label), "%s...", name(d));
    child(m, label, sub);
    return true;
}

// @func 0x00831680
bool sub_0831680(void* graph, U32 id, void* m)
{
    return addTask<false>(graph, id, (Menu*)m);
}

// @func 0x00831770
bool sub_0831770(void* graph, U32 id, void* m)
{
    return addTask<true>(graph, id, (Menu*)m);
}
// Empty hook in this build (single ret).

// @func 0x00831870
void sub_0831870() {}

// @func 0x00831880
U32 sub_0831880()
{
    char path[256];
    snprintf(path, sizeof(path), "%s/cfg/task.cfg", service() + 0x918);
    I32 file;
    if (g_1743038.sub_0a489b0(path, &file, 0, 0) > 0)
        return 0;
    U32 id;
    g_1743038.sub_0a48c00(file, &id, sizeof(id), nullptr, 0, 0);
    g_1743038.sub_0a48ab0(file);
    return id;
}

static Node* task(Item* i) { return at<Node*>(i, 0xa0); }
static char* label(Item* i) { return (char*)i + 0xa8; }
// Q14: Inline this helper to match its callers.
static inline void addEntry(Menu* parent, Node* n, const char* text, U32 id, Menu* sub = nullptr)
{
    Item* i = (Item*)::operator new(sub ? 0xe8 : 0xf0);
    if (sub) {
        sub_0a2cdc0(i, text, sub, nullptr, 0);
        *(U8**)i = g_14e3cd8 + 16;
    } else {
        sub_0a29040(i, text, 0);
        *(U8**)i = g_14e3c38 + 16;
        at<U64>(i, 0x90) = 0;
        at<U8>(i, 0x98) = 0;
        at<U32>(i, 0xe8) = id;
    }
    at<Node*>(i, 0xa0) = n;
    at<U32>(i, 0x80) = 1;
    const char* extra = nullptr;
    if (n->m_flags88 & 0x10)
        extra = sub_0be4d80(&g_1a89460, at<U32>(n, 0x10));
    if (extra)
        snprintf(label(i), 64, "%s (%s)", sub_0a28cd0(i), extra);
    else
        snprintf(label(i), 64, "%s", sub_0a28cd0(i));
    sub_0a2dcc0(parent, i);
}

// @func 0x00831930
bool sub_0831930(void* owner, U32 id, void* context)
{
    Menu* m = (Menu*)context;
    if (id == 0x9cab8bc3 || id == 0xb02f292d)
        return true;
    if (id == 0xe54a145) {
        separator(m);
        return true;
    }
    Node* n = sub_0833650(owner, id);
    const char* title = name(n);
    if (sub_08364b0(n)) {
        Menu* sub = menu(name(n));
        addEntry(sub, n, "default", 0);
        for (I32 i = 0; i < sub_08364b0(n); ++i) {
            auto* entry = sub_08364d0(n, i);
            addEntry(sub, n, name(entry), entry->m_id);
        }
        char text[256];
        sprintf(text, "%s...", title);
        addEntry(m, n, text, 0, sub);
    } else {
        addEntry(m, n, title, 0);
    }
    return true;
}

// @func 0x00831e10
void sub_0831e10(Item* i) { sub_0a28c60(i); }

// @func 0x00831e20
void sub_0831e20(Item* i)
{
    sub_0a28c60(i);
    ::operator delete(i);
}

// Q14: Inline this helper to match its callers.
static inline void measure(Item* item, I32 mode)
{
    U32 font = mode != 0;
    I32 width = sub_0bacdb0(font, label(item), 1.f);
    if (!g_1a7bc10[font]) {
        Unk_AllocContext alloc = {19};
        PushAllocator(&alloc, "", 0, "");
        void* metrics = ::operator new(0x30);
        sub_0ba5500(metrics);
        g_1a7bc10[font] = metrics;
        PopAllocator();
    }
    U32 height = at<U32>(g_1a7bc10[font], 0x1c);
    at<U16>(item, 0x44) = width + 44;
    at<U16>(item, 0x46) = height + (height >> 16);
}

// @func 0x00831e40
void sub_0831e40(Item* item, I32 mode) { measure(item, mode); }

// @func 0x00831ef0
void sub_0831ef0(Item* item, I32 msg)
{
    if (msg != 4)
        return;
    if (service(0x10)[0x32])
        sub_03b4b70();
    sub_0a501e0(&g_1754c10);
    invoke(service(), 0x110);
    bool same = sub_0837a60(task(item)) && sub_0836450(task(item)) == at<U32>(item, 0xe8);
    sub_0834390(g_164a780, 2);
    if (!same)
        sub_0836be0(task(item), at<U32>(item, 0xe8));
}

// @func 0x00831fb0
void sub_0831fb0(Item* item, const char* prefix)
{
    if (!g_172e1a8)
        return;
    char path[256], command[1024];
    if (prefix)
        sprintf(path, "%s%s", prefix, sub_0a28cd0(item));
    else
        strcpy(path, GetFullPath((Unk_DMenuNode*)item));
    sprintf(command, R"({"name":"setMenu", "path":"%s", "type":"task", "v":%d})", path, 0);
    g_1754370.sub_0a4b350(command, "cmdfromgametotools");
}

// The submenu and leaf renderers use different offsets for active and unavailable tasks.
// Q14: Inline this helper to match its callers.
static inline U32 textColor(Item* item, bool leaf, I32& shift)
{
    Node* n = task(item);
    shift = 0;
    if (sub_0837a60(n)) {
        shift = -2;
        if (leaf && sub_0836450(n) != at<U32>(item, 0xe8))
            return 0xffebebeb;
        if (sub_08360e0(n) && (n->m_flags88 & 1))
            return 0xff0082ff;
        if (leaf && sub_08360e0(n) && sub_0836730(n))
            return 0xff329bc8;
        return sub_08360e0(n) || n->m_pInfo->m_kind == 0xf114b39d ? 0xff00ffff : 0xffffb4b4;
    }
    if (sub_0837ad0(n)) {
        if (n->m_flags88 & 1)
            return 0xff648264;
        if (leaf && sub_0836730(n))
            return 0xff646482;
        return sub_08360e0(n) || n->m_pInfo->m_kind == 0xf114b39d ? 0xff646464 : 0xff826464;
    }
    if (sub_0837ac0(n))
        return 0xf0323232;
    if (leaf && (!strncmp(label(item), "cs-", 3) || !strncmp(label(item), "bs-", 3))) {
        shift = 2;
        return 0xffc83232;
    }
    if (!sub_08360e0(n)) {
        shift = 2;
        return n->m_pInfo->m_kind == 0xf114b39d ? 0xff963232 : 0xffc83232;
    }
    if (n->m_flags88 & 1)
        return 0xff32eb32;
    return leaf && sub_0836730(n) ? 0xff50509b : 0xffebebeb;
}

// @func 0x00832050
void sub_0832050(Item* item, Unk_WindowContext* win, U32 x, U32 y)
{
    I32 shift;
    U32 color = textColor(item, true, shift);
    Node* n = task(item);
    if (float* rgb = at<float*>(n, 0x108)) {
        bool finished = sub_0837ad0(n);
        if (finished || !sub_0837a60(n)) {
            float scale = finished ? 128.f : 255.f;
            color = 0xff000000 | U8(rgb[0]*scale) | (U8(rgb[1]*scale)<<8) | (U8(rgb[2]*scale)<<16);
        }
    }
    sub_0badcd0(win, color, 0, "%s", float(x + shift + 12), float(y), label(item));
}

// @func 0x008323e0
void sub_08323e0(Item* i) { sub_0a2ce30(i); }

// @func 0x008323f0
void sub_08323f0(Item* i)
{
    sub_0a2ce30(i);
    ::operator delete(i);
}

// @func 0x00832410
void sub_0832410(Item* item, I32 mode) { measure(item, mode); }

// @func 0x008324c0
bool sub_08324c0(Item*) { return true; }

// @func 0x008324d0
void sub_08324d0(Item* item, Unk_WindowContext* win, U32 x, U32 y)
{
    I32 shift;
    U32 color = textColor(item, false, shift);
    sub_0badcd0(win, color, 0, "%s", float(x + shift + 12), float(y), label(item));
}

// Menu callbacks of 0x832670, internal to the TU: 0x832670 takes their addresses with a direct
// `lea` [V 0x8326a3, 0x8326cc], and the image has no other reference to them.
static bool sub_0832700(Item* i, I32 msg);
static const char* sub_0832730(const Item* i);

// @func 0x00832670
bool sub_0832670(void* owner, U32 id, void* context)
{
    if (Node* n = sub_0833650(owner, id)) {
        Item* i;
        if (sub_0837ad0(n)) {
            i = (Item*)::operator new(0x98);
            sub_0a29600(i, sub_0832730, 0xff808080, (const char*)n);
        } else {
            i = (Item*)::operator new(0xa0);
            sub_0a29930(i, name(n), sub_0832700, U64(n), 0);
        }
        sub_0a2dcc0((Menu*)context, i);
    }
    return true;
}

// @func 0x00832700
static bool sub_0832700(Item* i, I32 msg)
{
    Node* n = at<Node*>(i, 0x50);
    if (msg == 4)
        sub_08378e0(n, 1);
    return sub_0837a60(n);
}

// @func 0x00832730
static const char* sub_0832730(const Item* i)
{
    return name(at<Node*>((void*)i, 0x50));
}

static void badNode(Node* n, const char* message)
{
    sub_0c84610(6);
    sub_0836190(n);
    sub_0c84a70(message, "");
    sub_0836190(n);
    sub_0bedc00(message, "");
}

// @func 0x00832740
bool sub_0832740(void* owner, U32 id, void*)
{
    if (Node* n = sub_0833650(owner, id)) {
        if (g_164a760 && !sub_0836730(n))
            badNode(n, "Bad node, had a minor checkpoint before but is not a minor continue: %s\n");
        g_164a760 = sub_0837af0(n);
        if (g_164a761 && !sub_08366f0(n))
            badNode(n, "Bad node, had a will rollback before but is not a rollback node: %s\n");
        g_164a761 = sub_0837b10(n);
    }
    return true;
}

static Unk_ScriptNativeRecord g_164a768;

// @func 0x00832840
void sub_0832840()
{
    RECON_REGISTER_NATIVE(g_164a768, "update-task-menu", sub_0831670);
}
