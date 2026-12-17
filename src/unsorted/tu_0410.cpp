// TU 410, 0x3bbc10..0x3bbf5f, 7 functions. No source path.
// Reconstructed by netlead.
// Between flow.cpp and lobby-flow.cpp. Entitlement labels and archive mask.
#include "unk/net-tu410.h"

// @func 0x003bbc10
int sub_03bbc10(U64* bits)
{
    bits[0] = bits[1] = bits[2] = 0;
    return 0;
}

// @func 0x003bbc30
void sub_03bbc30(U64* bits, int id, bool enabled)
{
    if (id > 167)
        return;
    const U64 bit = id;
    U64 mask = U64(1) << (bit & 63);
    if (enabled)
        bits[bit >> 6] |= mask;
    else
        bits[bit >> 6] &= ~mask;
}

// @func 0x003bbc60
const Unk_NetContent* sub_03bbc60(void*, int id)
{
    const auto* table = Unk_GetContentTable();
    for (int i=0; i<table->count; ++i)
        if (table->entries[i].id == id)
            return table->entries+i;
    return nullptr;
}

// @func 0x003bbcc0
void sub_03bbcc0(void* mgr, int value)
{
    if (!g_1524870->vf_38())
        return;
    g_16f7c68.sub_09ab730();
    U64* bits = (U64*)mgr;
    const auto* table = Unk_GetContentTable();
    for (int i=0; i<table->count; ++i) {
        if (value && table->entries[i].id != value)
            continue;
        if (g_16f7c68.sub_09abcd0(table->entries[i].label)) {
            int id = table->entries[i].id;
            bits[(U64)id >> 6] |= U64(1) << (id & 63);
        }
    }
}

// @func 0x003bbdd0
bool sub_03bbdd0(const U64* bits, int id)
{
    return (bits[(U64)id >> 6] >> (id & 63)) & 1;
}

// @func 0x003bbdf0
U32 sub_03bbdf0(void* mgr)
{
    U32 mounted = g_16f7c68.m_archiveMask;
    U32 mask = 0;
    for (int i=0; i<8; ++i)
        if (sub_03bbdd0((U64*)mgr, i ? 0x52+i : 0x27))
            mask |= 1u << i;
    const U8* config = (const U8*)sub_09b0ec0(g_1524a70.field_00);
    return (mounted & mask) | (*(const U32*)(config+0x1cc) & 8);
}

// @func 0x003bbe80
void* sub_03bbe80(void* manager, int id)
{
    if (id == -1)
        return nullptr;
    auto* entry = sub_03bbc60(manager,id);
    if (!entry)
        return nullptr;
    const char* text = entry->label;
    if (entry->display) {
        int first = Unk_NetContentVariant();
        int second = Unk_NetContentVariant();
        if (first == 2 && entry->variant2)
            text = entry->variant2;
        else if (second == 4 && entry->variant4)
            text = entry->variant4;
        else
            text = entry->display;
    }
    __builtin_strncpy(g_15c33b0,text,16);
    g_15c33b0[16] = 0;
    return g_15c33b0;
}
