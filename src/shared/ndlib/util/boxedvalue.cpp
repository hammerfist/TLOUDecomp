// Reconstruction of TU 1386 (0xbec220..0xbed1f4, 31 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/boxedvalue.cpp
//
// BoxedValue: a 16-byte tagged value (see unk/ndlib-util.h).  Type descriptors
// ("boxable types") are registered in g_apBoxableTypes (max 32); the 13 built-in
// descriptors are the table g_153bb58, whose name strings give the type ids.
//
// Names with evidence (assert function-name strings): Register, Lookup, GetPointer,
// GetAsPoint, GetAsVector; the class name BoxedValue from an assert message.

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"

void *sub_0c81130(size_t size, uint32_t align);   // corelib operator new[] (size, align)

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/boxedvalue.cpp";

int sub_0bec400(char *buf, size_t size, const BoxedValue *v);
int sub_0bec430(char *buf, size_t size, const BoxedValue *v);
int sub_0bec440(char *buf, size_t size, const BoxedValue *v);
int sub_0bec450(char *buf, size_t size, const BoxedValue *v);
int sub_0bec470(char *buf, size_t size, const BoxedValue *v);
int sub_0bec490(char *buf, size_t size, const BoxedValue *v);
void *sub_0bec4b0(const void *src, size_t size, uint32_t align);
int sub_0bec500(char *buf, size_t size, const BoxedValue *v);
int sub_0bec530(char *buf, size_t size, const BoxedValue *v);

// 0x153bb58 (.data): built-in descriptors {clone, format, size, typeId, align, name}.
Unk_BoxableType g_153bb58[13] = {
    { NULL,        NULL,        0,    0,  0,    0, "invalid" },
    { NULL,        sub_0bec400, 1,    1,  0,    0, "bool" },
    { NULL,        sub_0bec430, 4,    2,  0,    0, "I32" },
    { NULL,        sub_0bec440, 4,    3,  0,    0, "U32" },
    { NULL,        sub_0bec450, 8,    4,  0,    0, "I64" },
    { NULL,        sub_0bec470, 8,    5,  0,    0, "U64" },
    { NULL,        sub_0bec490, 4,    6,  0,    0, "F32" },
    { NULL,        NULL,        8,    9,  0,    0, "const void*" },
    { NULL,        NULL,        8,    7,  0,    0, "const char*" },
    { NULL,        NULL,        0x10, 8,  0,    0, "ProcessHandle" },
    { sub_0bec4b0, sub_0bec500, 0x10, 10, 0x10, 0, "SMath::Point" },
    { sub_0bec4b0, sub_0bec530, 0x10, 11, 0x10, 0, "SMath::Vector" },
    { sub_0bec4b0, NULL,        0x20, 12, 0x10, 0, "Locator" },
};

Unk_BoxableType *g_1a8ad10[32];   // g_apBoxableTypes
uint32_t         g_1a8ae10;       // g_numRegisteredBoxableTypes
char             g_1a8ae20[0x100];

static inline void RegisterInline(Unk_BoxableType *type)
{
    if (!(g_1a8ae10 < 32)) {
        Unk_AssertHandler h = sub_0c86ae0();
        if (h)
            h("g_numRegisteredBoxableTypes < kMaxBoxableTypes", kThisFile, "Register", "",
              0x61, NULL);
        RECON_TRAP();
    }
    if (g_1a8ae10 < 32)
        g_1a8ad10[g_1a8ae10++] = type;
}

// Searches newest first; id 9 (const void*) short-circuits to its table entry; unknown
// ids give the "invalid" descriptor.
static inline const Unk_BoxableType *LookupInline(uint32_t typeId)
{
    if (typeId == 9)
        return &g_153bb58[7];
    for (int i = (int)g_1a8ae10 - 1; i >= 0; --i) {
        if (g_1a8ad10[i] == NULL) {
            Unk_AssertHandler h = sub_0c86ae0();
            if (h)
                h("g_apBoxableTypes[i]", kThisFile, "Lookup", "", 0x87, NULL);
            RECON_TRAP();
        }
        if (g_1a8ad10[i] != NULL && g_1a8ad10[i]->typeId == typeId)
            return g_1a8ad10[i];
    }
    return &g_153bb58[0];
}

// @func 0x00bec220 sym=_ZL11sub_0bec220PcmPKcz

// @func 0x00bec2e0 sym=_ZL11sub_0bec2e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bec220, sub_0bec2e0)

// @func 0x00bec400
// bool formatter.
int sub_0bec400(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%s", *(const uint8_t *)&v->m_value ? "true" : "false");
}

// @func 0x00bec430
int sub_0bec430(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%d", *(const int32_t *)&v->m_value);
}

// @func 0x00bec440
int sub_0bec440(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%u", *(const uint32_t *)&v->m_value);
}

// @func 0x00bec450
int sub_0bec450(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%lld", (long long)v->m_value);
}

// @func 0x00bec470
int sub_0bec470(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%llu", (unsigned long long)v->m_value);
}

// @func 0x00bec490
int sub_0bec490(char *buf, size_t size, const BoxedValue *v)
{
    return snprintf(buf, size, "%g", (double)*(const float *)&v->m_value);
}

// @func 0x00bec4b0
// Clone callback of the heap-held types: aligned copy of `size` bytes (NULL for a null
// source, zero size, or a failed allocation).
void *sub_0bec4b0(const void *src, size_t size, uint32_t align)
{
    if (src == NULL || size == 0)
        return NULL;
    void *p = sub_0c81130(size, align);
    if (p == NULL)
        return NULL;
    memcpy(p, src, size);
    return p;
}

// @func 0x00bec500
// SMath::Point formatter (x, y, z).
int sub_0bec500(char *buf, size_t size, const BoxedValue *v)
{
    // The point is read as one 16-byte vector and its lanes extracted. [V]
    const __m128 p = ((const Unk_Vec4 *)(uintptr_t)v->m_value)->m;
    return snprintf(buf, size, "(%g, %g, %g)", (double)p[0], (double)p[1], (double)p[2]);
}

// @func 0x00bec530
// SMath::Vector formatter (same code as the Point one).
int sub_0bec530(char *buf, size_t size, const BoxedValue *v)
{
    // The point is read as one 16-byte vector and its lanes extracted. [V]
    const __m128 p = ((const Unk_Vec4 *)(uintptr_t)v->m_value)->m;
    return snprintf(buf, size, "(%g, %g, %g)", (double)p[0], (double)p[1], (double)p[2]);
}

// @func 0x00bec560
// Adds a descriptor to g_apBoxableTypes (asserts on overflow, then drops it).
void Register(Unk_BoxableType *type)
{
    RegisterInline(type);
}

// @func 0x00bec5d0
// Registers the 13 built-in descriptors in table order (only caller 0x9b3620).
void sub_0bec5d0(void)
{
    for (int i = 0; i < 13; ++i)
        RegisterInline(&g_153bb58[i]);
}

// @func 0x00beca60
const Unk_BoxableType *Lookup(uint32_t typeId)
{
    return LookupInline(typeId);
}

// @func 0x00becb20
// Stores a process handle (type 8) with load/store fences around the payload.
void sub_0becb20(BoxedValue *v, Unk_ProcessHandle h)
{
    __builtin_ia32_lfence();
    v->m_value = (uint64_t)(uintptr_t)h.m_pRec;
    v->m_extra = h.m_id;
    __builtin_ia32_sfence();
    v->m_type = 8;
}

// @func 0x00becb40
// Stores one pointer-sized word (162 callers).  UNRESOLVED: owning type.
void sub_0becb40(void **p, void *v)
{
    *p = v;
}

// @func 0x00becb50
void *BoxedValue::GetPointer() const
{
    if (m_type == 8) {
        Unk_AssertHandler h = sub_0c86ae0();
        if (h) {
            Unk_AssertFormatter fmt = sub_0c86ad0();
            const char *msg = fmt ? fmt("Never ask a BoxedValue for a pointer to a process with "
                                        "GetPtr(), use GetProcess<T>() instead")
                                  : "";
            h("!IsValid() || GetType() != DC::kBoxableTypeProcessHandle", kThisFile,
              "GetPointer", "", 0xc5, msg);
        }
        RECON_TRAP();
    }
    return m_type == 8 ? NULL : (void *)(uintptr_t)m_value;
}

// @func 0x00becbd0
// Assignment: plain copy for scalar ids (< 9); otherwise copies id and pointer and
// replaces the pointer with a clone when the descriptor has one.  m_extra is not copied
// on that path (as in the image).
void sub_0becbd0(BoxedValue *dst, const BoxedValue *src)
{
    if (dst == src)
        return;
    if ((int32_t)LookupInline(src->m_type)->typeId < 9) {
        *dst = *src;
        return;
    }
    dst->m_type = src->m_type;
    const Unk_BoxableType *t = LookupInline(dst->m_type);
    dst->m_value = src->m_value;
    if (dst->m_value != 0 && dst->m_type != 0 && t->clone != NULL && t->size != 0)
        dst->m_value = (uint64_t)(uintptr_t)t->clone((const void *)(uintptr_t)src->m_value,
                                                     t->size, t->align);
}

// @func 0x00becd80
// Copy (130 callers).
void sub_0becd80(BoxedValue *dst, const BoxedValue *src)
{
    *dst = *src;
}

// @func 0x00becd90
// Formats into the static buffer g_1a8ae20.  Returns the buffer, or NULL after writing
// "???" when the type has no formatter (as in the image).
const char *sub_0becd90(const BoxedValue *v)
{
    const Unk_BoxableType *t = LookupInline(v->m_type);
    if (t->format != NULL) {
        t->format(g_1a8ae20, 0x100, v);
        return g_1a8ae20;
    }
    strncpy(g_1a8ae20, "???", 0x100);
    g_1a8ae20[0xff] = 0;
    return NULL;
}

static inline float AbsF(float x)
{
    return __builtin_fabsf(x);
}

// @func 0x00bece90
// Equality of scalar values (same object: true; different ids: false; F32 relative
// tolerance 1e-4; other ids false).
bool sub_0bece90(const BoxedValue *a, const BoxedValue *b)
{
    if (b == a)
        return true;
    if (a->m_type != b->m_type)
        return false;
    switch (a->m_type) {
    case 1:
        return (*(const uint8_t *)&a->m_value != 0) == (*(const uint8_t *)&b->m_value != 0);
    case 2:
    case 3:
        return (uint32_t)a->m_value == (uint32_t)b->m_value;
    case 4:
    case 5:
        return a->m_value == b->m_value;
    case 6: {
        float x = *(const float *)&a->m_value;
        float y = *(const float *)&b->m_value;
        float m = AbsF(x) > AbsF(y) ? AbsF(x) : AbsF(y);
        return m * 0.0001f > AbsF(x - y);
    }
    default:
        return false;
    }
}

// @func 0x00becf20
// Value as bool; `def` for non-scalar ids.
bool sub_0becf20(const BoxedValue *v, bool def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value != 0;
    case 2:
    case 3: return (uint32_t)v->m_value != 0;
    case 4:
    case 5: return v->m_value != 0;
    case 6: return *(const float *)&v->m_value != 0.0f;
    default: return def;
    }
}

// @func 0x00becf70
// Value as I32.
// Each integer id reads its own type (I32, U32, I64, U64): the cases stay separate and the
// switch keeps its jump table, as in the original. [V]
int32_t sub_0becf70(const BoxedValue *v, int32_t def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value;
    case 2: return *(const int32_t *)&v->m_value;
    case 3: return *(const uint32_t *)&v->m_value;
    case 4: return (int32_t)(int64_t)v->m_value;
    case 5: return (int32_t)v->m_value;
    case 6: return (int32_t)*(const float *)&v->m_value;
    default: return def;
    }
}

// @func 0x00becfa0
// Value as U32 (F32 converted through a 64-bit integer).
// Each integer id reads its own type (I32, U32, I64, U64): the cases stay separate and the
// switch keeps its jump table, as in the original. [V]
uint32_t sub_0becfa0(const BoxedValue *v, uint32_t def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value;
    case 2: return *(const int32_t *)&v->m_value;
    case 3: return *(const uint32_t *)&v->m_value;
    case 4: return (uint32_t)(int64_t)v->m_value;
    case 5: return (uint32_t)v->m_value;
    case 6: return (uint32_t)*(const float *)&v->m_value;
    default: return def;
    }
}

// @func 0x00becfd0
// Value as I64 (I32 sign-extended, U32 zero-extended).
int64_t sub_0becfd0(const BoxedValue *v, int64_t def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value;
    case 2: return *(const int32_t *)&v->m_value;
    case 3: return *(const uint32_t *)&v->m_value;
    case 4:
    case 5: return (int64_t)v->m_value;
    case 6: return (int64_t)*(const float *)&v->m_value;
    default: return def;
    }
}

// @func 0x00bed010
// Value as U64.
uint64_t sub_0bed010(const BoxedValue *v, uint64_t def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value;
    case 2: return (uint64_t)(int64_t)*(const int32_t *)&v->m_value;
    case 3: return *(const uint32_t *)&v->m_value;
    case 4:
    case 5: return v->m_value;
    case 6: return (uint64_t)*(const float *)&v->m_value;
    default: return def;
    }
}

// @func 0x00bed080
// Value as F32 (bool gives 0/1; other ids 0 -- the default path returns xmm0 as passed,
// so `def` is INFERRED to be a float parameter).
float sub_0bed080(const BoxedValue *v, float def)
{
    switch (v->m_type) {
    case 1: return *(const uint8_t *)&v->m_value ? 1.0f : 0.0f;
    case 2: return (float)*(const int32_t *)&v->m_value;
    case 3: return (float)*(const uint32_t *)&v->m_value;
    case 4: return (float)(int64_t)v->m_value;
    case 5: return (float)v->m_value;
    case 6: return *(const float *)&v->m_value;
    default: return def;
    }
}

// @func 0x00bed100
// 32-bit integer for I32/U32 ids, else `def`.
int32_t sub_0bed100(const BoxedValue *v, int32_t def)
{
    if ((v->m_type | 1) == 3)
        return (int32_t)v->m_value;
    return def;
}

// @func 0x00bed110
// String (id 7, const char*) or `def`.
const char *sub_0bed110(const BoxedValue *v, const char *def)
{
    if (v->m_type == 7)
        return (const char *)(uintptr_t)v->m_value;
    return def;
}

// @func 0x00bed120
Unk_SMathVec4 BoxedValue::GetAsPoint() const
{
    // Q14: two separate tests (not one ||, which folds into a mask test), written in the reverse
    // of the original's compare order.
    if (m_type == 10)
        return *(const Unk_SMathVec4 *)(uintptr_t)m_value;
    if (m_type == 11)
        return *(const Unk_SMathVec4 *)(uintptr_t)m_value;
    Unk_AssertHandler h = sub_0c86ae0();
    if (h)
        h("false", kThisFile, "GetAsPoint", "", 0x188, NULL);
    RECON_TRAP();
    Unk_SMathVec4 r;
    r.v[0] = r.v[1] = r.v[2] = r.v[3] = 0.0f;
    return r;
}

// @func 0x00bed190
Unk_SMathVec4 BoxedValue::GetAsVector() const
{
    // Q14: two separate tests (not one ||, which folds into a mask test), written in the reverse
    // of the original's compare order.
    if (m_type == 11)
        return *(const Unk_SMathVec4 *)(uintptr_t)m_value;
    if (m_type == 10)
        return *(const Unk_SMathVec4 *)(uintptr_t)m_value;
    Unk_AssertHandler h = sub_0c86ae0();
    if (h)
        h("false", kThisFile, "GetAsVector", "", 0x199, NULL);
    RECON_TRAP();
    Unk_SMathVec4 r;
    r.v[0] = r.v[1] = r.v[2] = r.v[3] = 0.0f;
    return r;
}
