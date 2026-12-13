// TU 446, 0x418b40..0x4199b3, 38 functions. No source path string.
// Reconstructed by netlead.
// After net-info.cpp and before net-event-pickup.cpp. Network menu event
// adapters identified by calls into TU 435 and the vtable at 0x14b2cf0.
#include "unk/net-menu-source.h"

// @func 0x00418b40
void sub_0418b40(void* p, uint32_t id, uint32_t key, uint32_t a, uint32_t b)
{
    auto* self = (Unk_NetMenuSource*)p;
    self->id = id;
    self->cleared = 0;
    self->table = vt_014b2cf0 + 2;
    self->key = key;
    self->a = a;
    self->b = b;
}

// @func 0x00418b70
void sub_0418b70(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 9);
    sub_040a020(&e);
}

// @func 0x00418bc0
bool sub_0418bc0(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 8);
    e.value = 1;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x00418c20
const char* sub_0418c20(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 1);
    sub_040a020(&e);
    return e.text ? e.text : sub_031e350((Unk_MenuDataSource*)self);
}

// @func 0x00418c80
int sub_0418c80(Unk_NetMenuSource* self, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 3);
    e.value = i;
    e.m_40 = 1;
    sub_040a020(&e);
    return e.m_40;
}

// @func 0x00418cf0
Unk_031cd10Params sub_0418cf0(Unk_NetMenuSource* self, int i, uint32_t key)
{
    Unk_NetMenuEvent e;
    self->init(e, 4);
    e.value = i;
    e.m_58 = key;
    sub_040a020(&e);
    return e.params;
}

// @func 0x00418d80
int sub_0418d80(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 5);
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00418dd0
void sub_0418dd0(Unk_NetMenuSource* self, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 10);
    e.value = i;
    sub_040a020(&e);
}

// @func 0x00418e30
int sub_0418e30(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 7);
    e.value = 0;
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00418e90
int sub_0418e90(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 6);
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00418ee0
const char* sub_0418ee0(Unk_NetMenuSource* self, int i, int col)
{
    Unk_NetMenuEvent e;
    self->init(e, 2);
    e.value = i;
    e.m_5c = col;
    sub_040a020(&e);
    return e.text ? e.text : "";
}

// @func 0x00418f60
uint32_t sub_0418f60(Unk_NetMenuSource* self, int i, uint32_t key)
{
    Unk_NetMenuEvent e;
    self->init(e, 11);
    e.value = i;
    e.m_54 = key;
    sub_040a020(&e);
    return e.m_40;
}

// @func 0x00418fd0
uint32_t sub_0418fd0(Unk_NetMenuSource* self, int i, int col)
{
    Unk_NetMenuEvent e;
    self->init(e, 21);
    e.value = i;
    e.m_60 = col;
    sub_040a020(&e);
    return (col | e.m_44) ? e.m_44 : 0xffffffffu;
}

// @func 0x00419040
uint32_t sub_0419040(Unk_NetMenuSource* self, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 20);
    e.value = i;
    sub_040a020(&e);
    return e.m_40;
}

// @func 0x004190a0
Unk_031a540 sub_04190a0(Unk_NetMenuSource* self, int row, int col)
{
    Unk_NetMenuEvent e;
    self->init(e, 13);
    __builtin_memcpy(e.pad_68, &row, sizeof(row));
    __builtin_memcpy(e.pad_68 + 4, &col, sizeof(col));
    sub_040a020(&e);
    Unk_031a540 out;
    __builtin_memcpy(&out, e.pad_68 + 8, sizeof(out));
    return out;
}

// @func 0x00419120
const char* sub_0419120(Unk_NetMenuSource* self, int row, int col)
{
    Unk_NetMenuEvent e;
    self->init(e, 14);
    __builtin_memcpy(e.pad_68, &row, sizeof(row));
    __builtin_memcpy(e.pad_68 + 4, &col, sizeof(col));
    sub_040a020(&e);
    return e.text ? e.text : "";
}

// @func 0x00419190
Unk_031cd10Params sub_0419190(Unk_NetMenuSource* self, int row, int col)
{
    Unk_NetMenuEvent e;
    self->init(e, 15);
    __builtin_memcpy(e.pad_68, &row, sizeof(row));
    __builtin_memcpy(e.pad_68 + 4, &col, sizeof(col));
    sub_040a020(&e);
    return e.params;
}

// @func 0x00419210
uint32_t sub_0419210(Unk_NetMenuSource* self, int row)
{
    Unk_NetMenuEvent e;
    self->init(e, 16);
    __builtin_memcpy(e.pad_68, &row, sizeof(row));
    sub_040a020(&e);
    return e.m_44;
}

// @func 0x00419270
uint32_t sub_0419270(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 17);
    sub_040a020(&e);
    return uint32_t(e.value);
}

// @func 0x004192c0
int sub_04192c0(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 18);
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00419310
uint32_t sub_0419310(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 19);
    e.m_44 = 0x20000000;
    sub_040a020(&e);
    return e.m_44;
}

// @func 0x00419370
bool sub_0419370(Unk_NetMenuSource* self, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 22);
    e.m_64 = i;
    e.value = 1;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004193e0
void sub_04193e0(Unk_NetMenuSource* self, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 23);
    e.m_64 = i;
    sub_040a020(&e);
}

// @func 0x00419430
void sub_0419430(Unk_NetMenuSource* self, bool active)
{
    Unk_NetMenuEvent e;
    self->init(e, 24);
    e.m_40 = active;
    sub_040a020(&e);
}

// @func 0x00419490
bool sub_0419490(Unk_NetMenuSource* self)
{
    Unk_NetMenuEvent e;
    self->init(e, 25);
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004194f0
int sub_04194f0(Unk_NetMenuSource* self, uint32_t key, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 26);
    e.m_40 = key;
    e.m_64 = i;
    e.value = 1;
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00419560
bool sub_0419560(Unk_NetMenuSource* self, uint32_t key, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 30);
    e.m_40 = key;
    e.m_64 = i;
    e.value = 1;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004195e0
bool sub_04195e0(Unk_NetMenuSource* self, uint32_t key, int* i)
{
    Unk_NetMenuEvent e;
    self->init(e, 31);
    e.m_40 = key;
    e.m_64 = *i;
    e.value = 0;
    sub_040a020(&e);
    *i = e.m_64;
    return e.value != 0;
}

// @func 0x00419660
bool sub_0419660(Unk_NetMenuSource* self, uint32_t key, int i, bool on)
{
    Unk_NetMenuEvent e;
    self->init(e, 32);
    e.m_40 = key;
    e.m_64 = i;
    e.value = on;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004196e0
int sub_04196e0(Unk_NetMenuSource* self, uint32_t key)
{
    Unk_NetMenuEvent e;
    self->init(e, 27);
    e.m_40 = key;
    e.value = -1;
    sub_040a020(&e);
    return int(e.value);
}

// @func 0x00419750
bool sub_0419750(Unk_NetMenuSource* self, uint32_t key, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 28);
    e.m_40 = key;
    e.m_64 = i;
    e.value = 1;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004197d0
void sub_04197d0(Unk_NetMenuSource* self, uint32_t key, Unk_MenuDrawItem* item)
{
    Unk_NetMenuEvent e;
    self->init(e, 29);
    e.m_40 = key;
    e.value = int64_t(item);
    sub_040a020(&e);
}

// @func 0x00419830
bool sub_0419830(Unk_NetMenuSource* self, uint32_t key, int i, int what)
{
    Unk_NetMenuEvent e;
    self->init(e, 33);
    e.m_40 = key;
    e.m_64 = i;
    e.value = what;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x004198b0
bool sub_04198b0(Unk_NetMenuSource* self, uint32_t key, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 35);
    e.m_40 = key;
    e.m_64 = i;
    e.value = 0;
    sub_040a020(&e);
    return e.value != 0;
}

// @func 0x00419930
void sub_0419930(Unk_NetMenuSource* self, uint32_t key, int i)
{
    Unk_NetMenuEvent e;
    self->init(e, 34);
    e.m_40 = key;
    e.m_64 = i;
    sub_040a020(&e);
}

// @func 0x00419990
void sub_0419990(Unk_NetMenuSource*) {} // single ret

// @func 0x004199a0
void sub_04199a0(Unk_NetMenuSource* self) { operator delete(self); }

// @func 0x004199b0
bool sub_04199b0(Unk_NetMenuSource*) { return false; }
