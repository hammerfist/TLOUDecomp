// TU 859, 0x849ee0 to 0x84add7, 9 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-859.h"

using Menu = Unk_DMenu;
using Item = Unk_DMenuItem;
static RumbleMenu g_1677168;

// @func 0x00849ee0
bool sub_0849ee0(Item* item, I32 msg)
{
    if (msg == 4) {
        const char* name = *(const char**)((U8*)item + 0x28);
        sub_084b110(0, StringToStringId(name, true), false, 1.f, -1.f);
    }
    return true;
}

// @func 0x00849f20
bool sub_0849f20(Item*, I32 msg)
{
    if (msg == 4)
        sub_084b4c0();
    return true;
}
// Observer non-deleting destructor contains only a return.

// @func 0x00849f40
void sub_0849f40(void*) {}

// @func 0x00849f50
void sub_0849f50()
{
    if (!g_1677168.registered) {
        sub_0bba720((Unk_ScriptObserver*)&g_1677168);
        g_1677168.registered = true;
    }
}

// @func 0x00849f80
void sub_0849f80(Menu* parent)
{
    sub_0849fa0(&g_1677168, parent);
}

static void sortNames(const char** names, I32 count)
{
    if (count < 2)
        return;
    ScopedTempAllocator temp("", 0, "");
    I32* stack = new I32[count * 2];
    I32 depth = 0, lo = 0, hi = count - 1;
    auto exchange = [&](I32 a, I32 b) {
        const char* t = names[a];
        names[a] = names[b];
        names[b] = t;
    };
    for (;;) {
        if (hi - lo < 7) {
            for (I32 i = lo + 1; i <= hi; ++i) {
                const char* key = names[i];
                I32 j = i;
                while (j > 0 && sub_1085e50(names[j - 1], key) > 0) {
                    names[j] = names[j - 1];
                    --j;
                }
                names[j] = key;
            }
            if (!depth)
                return;
            hi = stack[depth--];
            lo = stack[depth--];
            continue;
        }
        exchange((lo + hi) / 2, lo + 1);
        if (sub_1085e50(names[lo], names[hi]) > 0) exchange(lo, hi);
        if (sub_1085e50(names[lo + 1], names[hi]) > 0) exchange(lo + 1, hi);
        if (sub_1085e50(names[lo], names[lo + 1]) > 0) exchange(lo, lo + 1);
        const char* pivot = names[lo + 1];
        I32 i = lo + 1, j = hi;
        for (;;) {
            do { ++i; } while (sub_1085e50(names[i], pivot) < 0);
            do { --j; } while (sub_1085e50(names[j], pivot) > 0);
            if (i >= j)
                break;
            exchange(i, j);
        }
        exchange(lo + 1, j);
        depth += 2;
        RECON_ASSERT(depth <= count * 8, "jstack <= (I32)bufferSize",
                     ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
        if (hi - i + 1 >= j - lo) {
            stack[depth] = hi;
            stack[depth - 1] = i;
            hi = j - 1;
        } else {
            stack[depth] = j - 1;
            stack[depth - 1] = lo;
            lo = i;
        }
    }
}

static Menu* menu(const char* label)
{
    Menu* m = (Menu*)::operator new(0xb0);
    sub_0a2d900(m, label, 0, 0);
    return m;
}

static void addMenu(Menu* parent, const char* label, Menu* child)
{
    auto* entry = (Item*)::operator new(0xa0);
    sub_0a2cdc0(entry, label, child, nullptr, 0);
    sub_0a2dcc0(parent, entry);
}

static void addButton(Menu* parent, const char* label, Unk_DMenuCallback fn)
{
    auto* entry = (Item*)::operator new(0xa0);
    sub_0a2c830(entry, label, fn, 0, 0);
    sub_0a2dcc0(parent, entry);
}

// @func 0x00849fa0
void sub_0849fa0(RumbleMenu* self, Menu* parent)
{
    Menu* main = menu("Vibration");
    Item* enabled = (Item*)::operator new(0xa0);
    sub_0a29830(enabled, "Rumble Enabled", &g_1520750);
    sub_0a2dcc0(main, enabled);
    addButton(main, "Stop All Rumbles", sub_0849f20);
    Item* separator = (Item*)::operator new(0x90);
    sub_0a29510(separator);
    sub_0a2dcc0(main, separator);

    Unk_AllocContext ctx = {11};
    PushAllocator(&ctx, "", 0, "");
    const char** groups = new const char*[self->count];
    const char** names = new const char*[self->count];
    PopAllocator();
    U32 used = 0;
    for (U32 i = 0; i < self->count; ++i) {
        const char* group = self->entries[i].group;
        U32 j = 0;
        while (j < used && sub_1085e40(groups[j], group) != 0)
            ++j;
        if (j == used)
            groups[used++] = group;
    }
    sortNames(groups, used);
    for (U32 i = 0; i < used; ++i) {
        Menu* child = menu(groups[i]);
        I32 n = 0;
        for (U32 j = 0; j < self->count; ++j)
            if (sub_1085e40(groups[i], self->entries[j].group) == 0)
                names[n++] = self->entries[j].name;
        sortNames(names, n);
        for (I32 j = 0; j < n; ++j)
            addButton(child, names[j], sub_0849ee0);
        char label[256];
        snprintf(label, 255, "%s...", groups[i]);
        addMenu(main, label, child);
    }
    PushAllocator(&ctx, "", 0, "");
    delete[] names; // Only the second temporary array is explicitly freed here.
    PopAllocator();
    addMenu(parent, "Controller Vibration...", main);
}

// @func 0x0084ad40
void sub_084ad40(void* p) { ::operator delete(p); }

// @func 0x0084ad50
void sub_084ad50(RumbleMenu* self, void*, U32 id)
{
    if (self->count < 127) {
        auto& e = self->entries[self->count++];
        e.name = e.group = "";
        e.id = id;
    }
}

// @func 0x0084ad90
void sub_084ad90()
{
    g_1677168.vptr = g_14e4470 + 16;
    g_1677168.links[0] = g_1677168.links[1] = nullptr;
    g_1677168.id = 0x5716d7cf;
    g_1677168.name = "";
    g_1677168.flags = 0;
    __builtin_memset(g_1677168.entries, 0, 0xc05);
}
