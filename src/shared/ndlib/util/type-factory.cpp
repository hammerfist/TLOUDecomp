// Reconstruction of TU 1385 (0xbeb700..0xbec215, 25 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/type-factory.cpp
// plus inline code from .\ndlib/util/type-factory.h (assert in "Link").
//
// TypeFactory: a registry of type records keyed by a 32-bit id in 257 hash buckets.
// Each record keeps a 512-bit set of the indices of itself and its ancestors
// (m_parents, filled by StartUp by following parentId), so "is-a" is one bit test.
// A record also carries a factory callback (+0x68).  Secondary 0x20-byte records
// (aliases [I]) live in a plain list.  Most functions operate on the global
// instance g_1a89ce8 and initialise it on first use.
//
// Names: Register and StartUp come from the asserts' function-name strings; the
// class name TypeFactory from the assert message prefix.  Everything else keeps
// sub_ names.

#include <stdint.h>
#include <stddef.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/type-factory.cpp";

TypeFactory g_1a89ce8;   // 0x1a89ce8 (.bss)

static inline void ListInit(Unk_DLink *head)
{
    head->next = head;
    head->prev = head;
}

static inline void ListPushBack(Unk_DLink *head, Unk_DLink *node)
{
    node->prev = head->prev;
    node->next = head;
    node->prev->next = node;
    node->next->prev = node;
}

static inline void ListUnlink(Unk_DLink *node)
{
    node->next->prev = node->prev;
    node->prev->next = node->next;
    node->next = NULL;
    node->prev = NULL;
}

static inline void FactoryInit(TypeFactory *f)
{
    f->m_init = 1;
    f->m_typeCount = 0;
    for (int i = 0; i < 257; ++i)
        ListInit(&f->buckets[i]);
    ListInit(&f->aliases);
}

static inline Unk_TypeRecord *FactoryFind(TypeFactory *f, uint32_t id)
{
    Unk_DLink *head = &f->buckets[id % 257];
    for (Unk_DLink *n = head->next; n != head; n = n->next) {
        // Q14: read through a reference (4-aligned): the id is loaded on its own, not together
        // with the m_index word behind it.
        const uint32_t &nodeId = ((Unk_TypeRecord *)n)->id;
        if (nodeId == id)
            return (Unk_TypeRecord *)n;
    }
    return NULL;
}

// @func 0x00beb700 sym=_ZL11sub_0beb700PcmPKcz

// @func 0x00beb7c0 sym=_ZL11sub_0beb7c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0beb700, sub_0beb7c0)

// @func 0x00beb8e0
// Type record constructor: fills the record and registers it with g_1a89ce8.
// 224 callers (static initialisers of the registered types [I]).
void sub_0beb8e0(Unk_TypeRecord *rec, void *field70, uint32_t id, Unk_TypeCreateFn create,
                 int64_t field60, uint32_t parentId)
{
    rec->link.next = NULL;
    rec->link.prev = NULL;
    rec->id = id;
    rec->parentId = parentId;
    for (int i = 0; i < 8; ++i)
        rec->m_parents[i] = 0;
    rec->field_60 = field60;
    rec->create = create;
    rec->field_70 = field70;
    rec->locked = 0;
    ListInit(&rec->children);
    g_1a89ce8.Register(rec);
}

// @func 0x00beb940
// Adds a record unless its id is already present; assigns m_index.
void TypeFactory::Register(Unk_TypeRecord *rec)
{
    if (!m_init) {
        FactoryInit(this);
    } else if (FactoryFind(this, rec->id) != NULL) {
        return;
    }
    ListPushBack(&buckets[rec->id % 257], &rec->link);
    rec->m_index = m_typeCount;
    ++m_typeCount;
    if (!(m_typeCount <= 0x200)) {
        Unk_AssertHandler h = sub_0c86ae0();
        if (h) {
            Unk_AssertFormatter fmt = sub_0c86ad0();
            const char *msg = fmt ? fmt("TypeFactory: Out of bits in m_parents!") : "";
            h("m_typeCount <= reg.m_parents.GetMaxBitCount()", kThisFile, "Register", "",
              0xe0, msg);
        }
        RECON_TRAP();
    }
}

// @func 0x00bebaa0
// Removes a record from g_1a89ce8 (nothing when the factory was never initialised).
void sub_0bebaa0(Unk_TypeRecord *rec)
{
    if (g_1a89ce8.m_init) {
        ListUnlink(&rec->link);
        --g_1a89ce8.m_typeCount;
    }
}

// @func 0x00bebad0
// Removes a record from the given factory.
void sub_0bebad0(TypeFactory *f, Unk_TypeRecord *rec)
{
    if (f->m_init) {
        ListUnlink(&rec->link);
        --f->m_typeCount;
    }
}

Unk_TypeRecord *sub_0bebb70(TypeFactory *f, uint32_t id);

// @func 0x00bebb00
// Is-a test: true when the record registered under `id` in g_1a89ce8 is `rec` or one of
// its ancestors (bit m_index of rec->m_parents).  158 callers.
bool sub_0bebb00(const Unk_TypeRecord *rec, uint32_t id)
{
    Unk_TypeRecord *t = sub_0bebb70(&g_1a89ce8, id);
    if (t == NULL)
        return false;
    uint64_t bit = t->m_index;
    return (rec->m_parents[bit >> 6] >> (bit & 63)) & 1;
}

// @func 0x00bebb70
// Record lookup by id (NULL when absent or not initialised).
Unk_TypeRecord *sub_0bebb70(TypeFactory *f, uint32_t id)
{
    if (!f->m_init)
        return NULL;
    Unk_DLink *head = &f->buckets[id % 257];
    Unk_DLink *n = head;
    for (;;) {
        n = n->next;
        Unk_TypeRecord *found = NULL;
        if (n == head)
            return found;
        found = (Unk_TypeRecord *)n;
        const uint32_t &nodeId = found->id;   // Q14: as in FactoryFind
        if (nodeId == id)
            return found;
    }
}

// @func 0x00bebbc0
// Calls the record's factory callback.
void *sub_0bebbc0(Unk_TypeRecord *rec, void *a, void *b)
{
    return rec->create(a, b);
}

// @func 0x00bebbd0
// Re-initialises the children list unless the record is locked.
void sub_0bebbd0(Unk_TypeRecord *rec)
{
    if (!rec->locked)
        ListInit(&rec->children);
}

// @func 0x00bebbf0
// Inserts `node` at the front of the children list unless the record is locked
// (inline Link of type-factory.h, which asserts the head is initialised).
void sub_0bebbf0(Unk_TypeRecord *rec, Unk_DLink *node)
{
    if (rec->locked)
        return;
    Unk_DLink *head = &rec->children;
    if (!(head->prev != 0 && head->next != 0)) {
        Unk_AssertHandler h = sub_0c86ae0();
        if (h)
            h("m_pPrev != 0 && m_pNext != 0", ".\\ndlib/util/type-factory.h", "Link", "",
              0x30, NULL);
        RECON_TRAP();
    }
    Unk_DLink *first = head->next;
    first->prev = node;
    node->next = first;
    head->next = node;
    node->prev = head;
}

// @func 0x00bebc70
void sub_0bebc70(Unk_TypeRecord *rec)
{
    rec->locked = 1;
}

// @func 0x00bebc80
// Finds the child range containing `value` (base <= value < base + count, signed).
Unk_TypeRange *sub_0bebc80(Unk_TypeRecord *rec, uint32_t value)
{
    Unk_DLink *head = &rec->children;
    for (Unk_DLink *n = head->next; n != head; n = n->next) {
        Unk_TypeRange *r = (Unk_TypeRange *)n;
        if ((int64_t)value >= r->base && (int64_t)value < r->base + (int64_t)r->count)
            return r;
    }
    return NULL;
}

// @func 0x00bebcd0
// Alias record constructor: appends to g_1a89ce8's alias list (initialising the
// factory if needed).  8 callers.
void sub_0bebcd0(Unk_TypeAlias *a, uint32_t id, uint32_t field14, uint64_t field18)
{
    // Q14: the link is cleared after the fields are stored (0xbebce5).
    a->id = id;
    a->field_14 = field14;
    a->field_18 = field18;
    a->link.next = NULL;
    a->link.prev = NULL;
    if (!g_1a89ce8.m_init)
        FactoryInit(&g_1a89ce8);
    ListPushBack(&g_1a89ce8.aliases, &a->link);
}

// @func 0x00bebd70
// Appends an alias record to the given factory.
void sub_0bebd70(TypeFactory *f, Unk_TypeAlias *a)
{
    if (!f->m_init)
        FactoryInit(f);
    ListPushBack(&f->aliases, &a->link);
}

// @func 0x00bebdf0
// Unlinks an alias record (g_1a89ce8).
void sub_0bebdf0(Unk_TypeAlias *a)
{
    if (g_1a89ce8.m_init)
        ListUnlink(&a->link);
}

// @func 0x00bebe20
void sub_0bebe20(TypeFactory *f, Unk_TypeAlias *a)
{
    if (f->m_init)
        ListUnlink(&a->link);
}

// @func 0x00bebe40
// Factory initialisation (empty buckets and alias list).
void sub_0bebe40(TypeFactory *f)
{
    FactoryInit(f);
}

// @func 0x00bebe80
// Fills every record's m_parents with its own index and those of its ancestors.
// The parent chain is resolved through g_1a89ce8 even when `this` is another factory
// (as in the image); the walk stops at the first id that is not registered.
void TypeFactory::StartUp()
{
    for (int b = 0; b < 257; ++b) {
        Unk_DLink *head = &buckets[b];
        for (Unk_DLink *n = head->next; n != head; n = n->next) {
            Unk_TypeRecord *pType = (Unk_TypeRecord *)n;
            for (int i = 0; i < 8; ++i)
                pType->m_parents[i] = 0;
            Unk_TypeRecord *pParent = pType;
            for (;;) {
                if (!(pParent->m_index < 0x200)) {
                    Unk_AssertHandler h = sub_0c86ae0();
                    if (h) {
                        Unk_AssertFormatter fmt = sub_0c86ad0();
                        const char *msg = fmt ? fmt("TypeFactory: Out of bits in m_parents!") : "";
                        h("pParent->m_index < pType->m_parents.GetMaxBitCount()", kThisFile,
                          "StartUp", "", 0x94, msg);
                    }
                    RECON_TRAP();
                }
                uint32_t bit = pParent->m_index;
                pType->m_parents[bit >> 6] |= (uint64_t)1 << (bit & 63);
                if (!g_1a89ce8.m_init)
                    break;
                pParent = FactoryFind(&g_1a89ce8, pParent->parentId);
                if (pParent == NULL)
                    break;
            }
        }
    }
}

// @func 0x00bebfe0
// Alias lookup by id.
Unk_TypeAlias *sub_0bebfe0(TypeFactory *f, uint32_t id)
{
    if (!f->m_init)
        return NULL;
    // Q14: walk typed as the alias (the head is cast too); a do/while with the end test first.
    Unk_TypeAlias *a = (Unk_TypeAlias *)&f->aliases;
    do {
        a = (Unk_TypeAlias *)a->link.next;
        if (a == (Unk_TypeAlias *)&f->aliases)
            return NULL;
    } while (a->id != id);
    return a;
}

// @func 0x00bec020
// Creates an instance of the type `id` through its callback; NULL when unknown.
void *sub_0bec020(TypeFactory *f, uint32_t id, void *a, void *b)
{
    if (!f->m_init)
        return NULL;
    Unk_TypeRecord *t = FactoryFind(f, id);
    if (t == NULL)
        return NULL;
    return t->create(a, b);
}

// @func 0x00bec070
// field_70 of the type `id` (NULL when unknown).
void *sub_0bec070(TypeFactory *f, uint32_t id)
{
    if (!f->m_init)
        return NULL;
    Unk_TypeRecord *t = FactoryFind(f, id);
    return t ? t->field_70 : NULL;
}

// @func 0x00bec0c0
// field_60 of the type `id` (-1 when unknown).
int64_t sub_0bec0c0(TypeFactory *f, uint32_t id)
{
    if (!f->m_init)
        return -1;
    Unk_TypeRecord *t = FactoryFind(f, id);
    return t ? t->field_60 : -1;
}

// @func 0x00bec120
// True when `id` names a type record or an alias.
bool sub_0bec120(TypeFactory *f, uint32_t id)
{
    if (!f->m_init)
        return false;
    bool isType = FactoryFind(f, id) != NULL;
    Unk_TypeAlias *alias = NULL;
    for (Unk_DLink *n = f->aliases.next; n != &f->aliases; n = n->next) {
        if (((Unk_TypeAlias *)n)->id == id) {
            alias = (Unk_TypeAlias *)n;
            break;
        }
    }
    return alias != NULL || isType;
}

// @func 0x00bec1b0
// Writes the ids of up to `max` records into `out`, bucket order; returns the number
// written.  Does not check m_init (an uninitialised factory has null bucket links).
int sub_0bec1b0(TypeFactory *f, uint32_t *out, int max)
{
    int n = 0;
    for (int b = 0; b < 257; ++b) {
        Unk_DLink *head = &f->buckets[b];
        for (Unk_DLink *node = head->next; node != head; node = node->next) {
            if (n < max)
                out[n++] = ((Unk_TypeRecord *)node)->id;
        }
    }
    return n;
}
