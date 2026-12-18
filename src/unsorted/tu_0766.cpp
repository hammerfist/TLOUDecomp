// TU 766, 0x77a710 to 0x77bb9e, 18 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-766.h"

using SV = Unk_ScriptValue;
using Iter = ScriptArgIterator;
using Box = Unk_BoxedValue;
using Dict = FactDictionary;

static Dict* nextDict(Iter& it)
{
    U32 id = it.sub_0811a90(0, g_1520714);
    if (!id)
        return nullptr;
    Dict* d = GetDictionary(g_1643645, id);
    if (!d)
        it.sub_08118f0("%s: can't find '%s' fact dictionary\n", it.sub_0811900(), "");
    return d;
}

static void set(Dict* d, U32 key, const Box* value)
{
    Box copy;
    sub_0becd80(Unk_AsBoxed(&copy), Unk_AsBoxed(value));
    FactEntry entry(key, copy);
    sub_0007480(d, &entry);
}

static void setPairs(Iter& it, Dict* d)
{
    while (U32 key = it.sub_0811a90(0, g_1520714))
        if (Box* v = (Box*)it.sub_0811b90(g_1647b94, g_1520714))
            set(d, key, v);
}

// Return only in this build.

// @func 0x0077a710
void sub_077a710() {}

// @func 0x0077a720
SV sub_077a720(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 0);
    Unk_AllocContext ctx = {11};
    FactEntry* entries = (FactEntry*)sub_0c811e0(sizeof(FactEntry) * 8, &ctx);
    for (U32 i = 0; i < 8; ++i)
        new (&entries[i]) FactEntry;
    Dict* d = (Dict*)sub_0c81190(sizeof(Dict), &ctx);
    d->m_entries = entries;
    d->m_capacity = 8;
    d->m_count = 0;
    if (it.sub_0811990(entries) && it.sub_0811990(d))
        setPairs(it, d);
    return Unk_SVPtr(d);
}

// Q14: Inline this helper to match its callers.
static inline Box* lookup(Iter& it, bool readFlag)
{
    Dict* d = (Dict*)it.sub_0811b90(g_1520710, g_1520714);
    U32 key = it.NextStringId(g_1520710, g_1520714);
    bool warn = readFlag && it.sub_08119d0(true, g_1520714);
    if (!d || !key)
        return nullptr;
    Box* value = sub_077c4c0(g_1643645, key, d);
    if (!value && warn)
        it.sub_08118f0("%s: Key %s not found\n", it.sub_0811900(), "");
    return value;
}

// @func 0x0077a8f0
SV sub_077a8f0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    return Unk_SV(lookup(it, false) != nullptr);
}

// @func 0x0077a990
SV sub_077a990(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = lookup(it, true);
    return Unk_SV(v ? U32(v->m_value) : 0);
}

// @func 0x0077aa80
SV sub_077aa80(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = lookup(it, true);
    return Unk_SVFloat(v ? sub_0bed080(Unk_AsBoxed(v), 0.f) : 0.f);
}

// @func 0x0077ab80
SV sub_077ab80(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = lookup(it, true);
    return Unk_SV(v ? sub_0becf70(Unk_AsBoxed(v), 0) : 0);
}

// @func 0x0077ac80
SV sub_077ac80(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = lookup(it, true);
    return Unk_SV(v && sub_0becf20(Unk_AsBoxed(v), false));
}


// @func 0x0077ad90
SV sub_077ad90(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Dict* target = nextDict(it);
    Dict* src = (Dict*)it.sub_0811b90(g_1520710, g_1520714);
    if (target && src) {
        U64 count = src->m_count;
        FactEntry* entries = src->m_entries;
        // Q14: walk the original entry range with a cursor and a fixed end pointer.
        auto* entriesEnd = entries + count;
        for (auto* entryIt = entries; entryIt != entriesEnd; ++entryIt)
            sub_0007480(target, entryIt);
    }
    return Unk_SV(0);
}

// @func 0x0077ae80
SV sub_077ae80(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 1);
    if (Dict* d = nextDict(it))
        setPairs(it, d);
    else
        it.sub_08118f0("%s: dict '%s not found\n", it.sub_0811900(), "");
    return Unk_SV(0);
}

// @func 0x0077afe0
SV sub_077afe0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 1);
    if (Dict* d = nextDict(it)) {
        U32 key = it.sub_0811a90(0, g_1520714);
        return Unk_SV(key && sub_00158b0((Unk_00158b0Array*)d, &key));
    }
    it.sub_08118f0("%s: dict '%s not found\n", it.sub_0811900(), "");
    return Unk_SV(0);
}

// @func 0x0077b0e0
SV sub_077b0e0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 3);
    Dict* d = nextDict(it);
    U32 key = it.NextStringId(g_1520710, g_1520714);
    auto* amount = (BoxedValue*)it.sub_0811b90(g_1520710, g_1520714);
    if (!d || !key || !amount) {
        it.sub_08118f0("%s: dict '%s not found\n", it.sub_0811900(), "");
        return Unk_SV(0);
    }
    Box* old = sub_077c4c0(g_1643645, key, d);
    if (!old) {
        it.sub_08118f0("%s: key '%s not found in dict '%s\n", it.sub_0811900(), "", "");
        return Unk_SV(0);
    }
    Box result;
    sub_0becd80(Unk_AsBoxed(&result), Unk_AsBoxed(old));
    switch (old->m_type) {
    case 1:
        it.sub_08118f0("%s: value at key '%s in dict '%s is of type boolean -- cannot add to its value\n",
                       it.sub_0811900(), "", "");
        break;
    case 2:
        *(U32*)&result.m_value = U32(old->m_value) + U32(sub_0becf70(amount, 0));
        result.m_type = 2;
        break;
    case 3: {
        I64 sum = I64(U64(U32(old->m_value)) + U64(sub_0becfd0(amount, 0)));
        *(U32*)&result.m_value = sum < 0 ? 0 : (sum < 0xffffffffLL ? U32(sum) : 0xffffffffu);
        result.m_type = 3;
        break;
    }
    case 6:
        *(float*)&result.m_value = *(float*)&old->m_value + sub_0bed080(amount, 0.f);
        result.m_type = 6;
        break;
    }
    set(d, key, &result);
    return Unk_SV(0);
}

// @func 0x0077b350
SV sub_077b350(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 1);
    return Unk_SVPtr(nextDict(it));
}

// Q14: Inline this helper to match its callers.
static inline Box* resolve(Iter& it, bool warn)
{
    U32 dict = it.NextStringId(warn ? g_1520710 : g_1647b94, g_1520714);
    U32 fact = it.NextStringId(g_1520710, g_1520714);
    Unk_FactKey key = {dict, fact, 0};
    Box* v = sub_077d3a0(g_1643645, &key, nullptr, nullptr, false);
    if (v && v->m_type)
        return v;
    if (warn) {
        const char* owner = it.sub_0811900();
        if (dict)
            it.sub_08118f0("%s: Key ('%s '%s) not found\n", owner, "", "");
        else
            it.sub_08118f0("%s: Key '%s not found\n", owner, "");
    }
    return nullptr;
}

// @func 0x0077b3f0
SV sub_077b3f0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    return Unk_SV(resolve(it, false) != nullptr);
}

// @func 0x0077b4a0
SV sub_077b4a0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = resolve(it, true);
    return Unk_SV(v ? U32(v->m_value) : 0);
}

// @func 0x0077b5a0
SV sub_077b5a0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 2);
    Box* v = resolve(it, true);
    return Unk_SVFloat(v ? sub_0bed080(Unk_AsBoxed(v), 0.f) : 0.f);
}

// @func 0x0077b6b0
SV sub_077b6b0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 1);
    Box* v = resolve(it, true);
    return Unk_SV(v ? sub_0becf70(Unk_AsBoxed(v), 0) : 0);
}

// @func 0x0077b7b0
SV sub_077b7b0(int argc, SV* argv, const void* self)
{
    Iter it(argc, argv, self, 1);
    Box* v = resolve(it, true);
    return Unk_SV(v && sub_0becf20(Unk_AsBoxed(v), false));
}

static Unk_ScriptNativeRecord g_1642dc8;
static Unk_ScriptNativeRecord g_1642de0;
static Unk_ScriptNativeRecord g_1642df8;
static Unk_ScriptNativeRecord g_1642e10;
static Unk_ScriptNativeRecord g_1642e28;
static Unk_ScriptNativeRecord g_1642e40;
static Unk_ScriptNativeRecord g_1642e58;
static Unk_ScriptNativeRecord g_1642e70;
static Unk_ScriptNativeRecord g_1642e88;
static Unk_ScriptNativeRecord g_1642ea0;
static Unk_ScriptNativeRecord g_1642eb8;
static Unk_ScriptNativeRecord g_1642ed0;
static Unk_ScriptNativeRecord g_1642ee8;
static Unk_ScriptNativeRecord g_1642f00;
static Unk_ScriptNativeRecord g_1642f18;
static Unk_ScriptNativeRecord g_1642f30;

// @func 0x0077b8b0
void sub_077b8b0()
{
    RECON_REGISTER_NATIVE(g_1642dc8, "new-fact-dictionary", sub_077a720);
    RECON_REGISTER_NATIVE(g_1642de0, "fact-exists-in-dict?", sub_077a8f0);
    RECON_REGISTER_NATIVE(g_1642df8, "fact-lookup-symbol", sub_077a990);
    RECON_REGISTER_NATIVE(g_1642e10, "fact-lookup-float", sub_077aa80);
    RECON_REGISTER_NATIVE(g_1642e28, "fact-lookup-int", sub_077ab80);
    RECON_REGISTER_NATIVE(g_1642e40, "fact-lookup-bool", sub_077ac80);
    RECON_REGISTER_NATIVE(g_1642e58, "fact-set-from-dict", sub_077ad90);
    RECON_REGISTER_NATIVE(g_1642e70, "fact-set", sub_077ae80);
    RECON_REGISTER_NATIVE(g_1642e88, "fact-remove", sub_077afe0);
    RECON_REGISTER_NATIVE(g_1642ea0, "fact-increment-by", sub_077b0e0);
    RECON_REGISTER_NATIVE(g_1642eb8, "fact-get-dictionary", sub_077b350);
    RECON_REGISTER_NATIVE(g_1642ed0, "fact-exists?", sub_077b3f0);
    RECON_REGISTER_NATIVE(g_1642ee8, "fact-symbol", sub_077b4a0);
    RECON_REGISTER_NATIVE(g_1642f00, "fact-float", sub_077b5a0);
    RECON_REGISTER_NATIVE(g_1642f18, "fact-int", sub_077b6b0);
    RECON_REGISTER_NATIVE(g_1642f30, "fact-bool", sub_077b7b0);
}
