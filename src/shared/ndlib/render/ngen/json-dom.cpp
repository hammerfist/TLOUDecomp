// shared/src/ndlib/render/ngen/json-dom.cpp (TU 1324, 0xb59c00..0xb5ab8d, 15 functions).
// Reconstruction by o55-rnd-8.  Path from the assert strings (unique-cpp-path-string).
//
// A small DOM built from the callbacks of the BSD "JSON_parser.c" (TU 1172, declared in
// unk/ndlib-io.h).  sub_0b5a4a0 reads a whole file (TU 1433), feeds it character by character
// to the parser under allocator context 0x2e, and returns the root value or NULL.  Lists and
// maps are singly linked; the builder tracks the last element per nesting level (32 levels each).
// Types and the shared functions are in unk/render.h (json-dom section).
//
// Names [N] (assert text / function-name strings): Append, Callback, Release, GetValueFromKey,
// Elem, m_curr, m_lastMapElem, m_mapLevel, m_type, u_list, u_map, m_value, kList, kMap.
//
// Original behaviour kept as compiled:
//  * JSON_T_TRUE and JSON_T_FALSE share one case that stores true (jump table 0x117d550
//    entries 7 and 8 both go to 0xb5a012).
//  * Elem accepts index == count and then reads through a NULL element.
//  * sub_0b5a790 only walks to the end of the list/map and returns nothing.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c7d170
#include "unk/corelib-memory.h"   // sub_0c7d340, sub_0c81090
#include "unk/ndlib-io.h"         // JSON_parser, Unk_FileBuffer
#include "unk/ndlib-util.h"       // sub_0bfdd60
#include "unk/render.h"           // Unk_JsonDom*

#define JSON_DOM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/json-dom.cpp"

// @func 0x00b59c00 sym=_ZL11sub_0b59c00PcmPKcz
// @func 0x00b59cc0 sym=_ZL11sub_0b59cc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b59c00, sub_0b59cc0)

// JSON_parser.h value types (library-match).
enum {
    kJsonTArrayBegin  = 1,
    kJsonTArrayEnd    = 2,
    kJsonTObjectBegin = 3,
    kJsonTObjectEnd   = 4,
    kJsonTInteger     = 5,
    kJsonTFloat       = 6,
    kJsonTNull        = 7,
    kJsonTTrue        = 8,
    kJsonTFalse       = 9,
    kJsonTString      = 10,
    kJsonTKey         = 11
};

// File-local: only this TU builds the DOM.  0x218 bytes on the stack of sub_0b5a4a0 [V].
struct Unk_JsonDomBuilder
{
    void Append(Unk_JsonDomValue* v);
    bool Callback(int type, const Unk_JsonValue* value);
    Unk_JsonDomValue* NewValue();   // INFERRED: inline helper, repeated in every value case

    Unk_JsonDomValue*    m_00;                 // +0x000 root (first value created)
    Unk_JsonDomValue*    m_curr;               // +0x008 [N] open list/map
    Unk_JsonDomMapElem*  m_lastMapElem[32];    // +0x010 [N]
    Unk_JsonDomListElem* m_110[32];            // +0x110 last list element per level
    int32_t              m_mapLevel;           // +0x210 [N]
    int32_t              m_214;                // +0x214 list level
};

static bool sub_0b5ab80(void* ctx, int type, const Unk_JsonValue* value);

// The "not found" value returned by sub_0b5a8a0 and Elem.
Unk_JsonDomValue g_1538380 = { kJsonDomUndefined };

// @func 0x00b59de0
// Appends v to the open list or map (for a map, as the value of the last key).
void Unk_JsonDomBuilder::Append(Unk_JsonDomValue* v)
{
    if (m_curr == NULL)
        return;

    if (m_curr->m_type == kJsonDomMap) {
        RECON_ASSERT(m_curr->u_map && m_lastMapElem[m_mapLevel], "m_curr->u_map && m_lastMapElem[m_mapLevel]",
                     JSON_DOM_FILE, "Append", 0x28);
        RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32",
                     JSON_DOM_FILE, "Append", 0x29);
        m_lastMapElem[m_mapLevel]->m_08 = v;
    } else if (m_curr->m_type == kJsonDomList) {
        Unk_JsonDomList* list = m_curr->u_list;
        RECON_ASSERT(list, "m_curr->u_list", JSON_DOM_FILE, "Append", 0x2f);
        list = m_curr->u_list;
        Unk_JsonDomListElem* elem = new Unk_JsonDomListElem;
        elem->m_value = v;
        elem->m_08 = NULL;
        if (list->m_10) {
            m_110[m_214]->m_08 = elem;
            m_110[m_214] = elem;
            list->m_08++;
        } else {
            m_110[m_214] = elem;
            list->m_10 = elem;
            list->m_08 = 1;
        }
    } else {
        RECON_ASSERT(false, "false", JSON_DOM_FILE, "Append", 0x42);
    }
}

inline Unk_JsonDomValue* Unk_JsonDomBuilder::NewValue()
{
    Unk_JsonDomValue* v = (Unk_JsonDomValue*)sub_0c81090(sizeof(Unk_JsonDomValue), 8);
    v->m_type = kJsonDomNull;
    if (m_00 == NULL)
        m_00 = v;
    return v;
}

// @func 0x00b59f90
// JSON_parser callback: builds one value per event.  Always returns true.
bool Unk_JsonDomBuilder::Callback(int type, const Unk_JsonValue* value)
{
    Unk_AllocContext global = { 5 };   // INFERRED: kAllocGlobal (assert text)
    RECON_ASSERT(sub_0c7d340() != sub_0c7d170(&global),
                 "Memory::TopAllocator() != Memory::GetAllocator(kAllocGlobal)", JSON_DOM_FILE, "Callback", 0x49);

    Unk_JsonDomValue* v;
    switch (type) {
    case kJsonTArrayBegin: {
        v = NewValue();
        v->m_type = kJsonDomList;
        v->u_list = new Unk_JsonDomList;
        v->u_list->m_00 = m_curr;
        v->u_list->m_08 = 0;
        v->u_list->m_10 = NULL;
        m_110[++m_214] = NULL;
        m_curr = v;
        return true;
    }
    case kJsonTArrayEnd:
        m_214--;
        RECON_ASSERT(m_curr && m_curr->m_type == kJsonDomList && m_curr->u_list,
                     "m_curr && m_curr->m_type == kList && m_curr->u_list", JSON_DOM_FILE, "Callback", 0x8e);
        v = m_curr;
        m_curr = v->u_list->m_00;
        break;
    case kJsonTObjectBegin: {
        v = NewValue();
        v->m_type = kJsonDomMap;
        v->u_map = new Unk_JsonDomMap;
        v->u_map->m_00 = m_curr;
        v->u_map->m_08 = 0;
        v->u_map->m_10 = NULL;
        ++m_mapLevel;
        RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32",
                     JSON_DOM_FILE, "Callback", 0x57);
        m_lastMapElem[m_mapLevel] = NULL;
        m_curr = v;
        return true;
    }
    case kJsonTObjectEnd:
        RECON_ASSERT(m_curr && m_curr->m_type == kJsonDomMap && m_curr->u_map,
                     "m_curr && m_curr->m_type == kMap && m_curr->u_map", JSON_DOM_FILE, "Callback", 0x5e);
        v = m_curr;
        m_curr = v->u_map->m_00;
        m_mapLevel--;
        break;
    case kJsonTInteger:
        v = NewValue();
        v->m_type = kJsonDomInt;
        v->m_int = (int32_t)value->vu.integer_value;
        break;
    case kJsonTFloat:
        v = NewValue();
        v->m_type = kJsonDomFloat;
        v->m_float = (float)value->vu.float_value;
        break;
    case kJsonTNull:
        v = NewValue();
        v->m_type = kJsonDomNull;
        break;
    case kJsonTTrue:
    case kJsonTFalse:
        // Original behaviour: both cases store true.
        v = NewValue();
        v->m_type = kJsonDomBool;
        v->m_bool = true;
        break;
    case kJsonTString:
        v = NewValue();
        v->m_type = kJsonDomString;
        v->m_string = sub_0bfdd60(value->vu.str.value, "", 0, "");
        break;
    case kJsonTKey: {
        RECON_ASSERT(m_curr && m_curr->m_type == kJsonDomMap, "m_curr && m_curr->m_type == kMap",
                     JSON_DOM_FILE, "Callback", 0x67);
        Unk_JsonDomMapElem* elem = (Unk_JsonDomMapElem*)sub_0c81090(sizeof(Unk_JsonDomMapElem), 8);
        elem->m_00 = sub_0bfdd60(value->vu.str.value, "", 0, "");
        elem->m_08 = NULL;
        elem->m_10 = NULL;
        if (m_curr->u_map->m_10) {
            RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32",
                         JSON_DOM_FILE, "Callback", 0x75);
            m_lastMapElem[m_mapLevel]->m_10 = elem;
            m_lastMapElem[m_mapLevel] = elem;
            m_curr->u_map->m_08++;
        } else {
            m_curr->u_map->m_10 = elem;
            RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32",
                         JSON_DOM_FILE, "Callback", 0x6f);
            m_lastMapElem[m_mapLevel] = elem;
            m_curr->u_map->m_08 = 1;
        }
        return true;
    }
    default:
        return true;
    }
    Append(v);
    return true;
}

// @func 0x00b5a4a0
// Reads the file at path and parses it.  On a parse error the text is cut after the line
// following the last complete line before the error (UNRESOLVED: the use of that text is
// compiled out).  Returns the root, or NULL on a read or parse error.
Unk_JsonDomValue* sub_0b5a4a0(const char* path)
{
    Unk_AllocContext ctx = { 0x2e };
    PushAllocator(&ctx, "", 0, "");
    Unk_JsonDomValue* result = NULL;

    Unk_FileBuffer buf = { NULL, 0 };
    (void)__builtin_ia32_rdtsc();   // timing; values discarded
    if (sub_0c1ed20(&buf, path)) {
        (void)__builtin_ia32_rdtsc();
        char*    data = buf.m_00;
        uint64_t size = buf.m_08;
        (void)__builtin_ia32_rdtsc();

        Unk_JsonDomBuilder builder;
        builder.m_00 = NULL;
        builder.m_curr = NULL;
        builder.m_mapLevel = -1;
        builder.m_214 = -1;

        Unk_JsonConfig config;
        init_JSON_config(&config);
        config.callback = (Unk_JsonCallback)sub_0b5ab80;
        config.callback_ctx = &builder;
        Unk_JsonParser* jc = new_JSON_parser(&config);

        bool ok = true;
        (void)__builtin_ia32_rdtsc();
        (void)__builtin_ia32_rdtsc();
        uint32_t prevLine = 0;
        uint32_t line = 0;
        for (uint64_t i = 0; i < size;) {
            int c = data[i++];
            if (c == '\n') {
                prevLine = line;
                line = (uint32_t)i;
            }
            if (!JSON_parser_char(jc, c) && JSON_parser_get_last_error(jc)) {
                ok = false;
                bool seen = false;
                for (uint32_t j = prevLine; j < size; j++) {
                    if (data[j] == '\n') {
                        if (seen) {
                            data[j] = 0;
                            break;
                        }
                        seen = true;
                    }
                }
                break;
            }
        }
        (void)__builtin_ia32_rdtsc();
        JSON_parser_done(jc);
        delete_JSON_parser(jc);
        if (!ok)
            sub_0b5a680(builder.m_00);
        result = ok ? builder.m_00 : NULL;
        sub_0c1ecf0(&buf);
    }
    PopAllocator();
    return result;
}

// @func 0x00b5a680
// Release: frees v and everything below it.
void sub_0b5a680(Unk_JsonDomValue* v)
{
    if (v == NULL)
        return;

    switch (v->m_type) {
    case kJsonDomNull:
    case kJsonDomInt:
    case kJsonDomFloat:
    case kJsonDomBool:
        break;
    case kJsonDomString:
        delete[] v->m_string;
        break;
    case kJsonDomList: {
        for (Unk_JsonDomListElem* e = v->u_list->m_10; e;) {
            Unk_JsonDomListElem* next = e->m_08;
            sub_0b5a680(e->m_value);
            delete e;
            e = next;
        }
        delete v->u_list;
        break;
    }
    case kJsonDomMap: {
        for (Unk_JsonDomMapElem* e = v->u_map->m_10; e;) {
            Unk_JsonDomMapElem* next = e->m_10;
            delete[] e->m_00;
            sub_0b5a680(e->m_08);
            delete e;
            e = next;
        }
        delete v->u_map;
        break;
    }
    default:
        RECON_ASSERT(false, "false", JSON_DOM_FILE, "Release", 0x190);
        return;
    }
    delete v;
}

// @func 0x00b5a790
// Walks to the end of a map's or list's element chain; nothing else (no callers).
// UNRESOLVED: whatever the loop bodies did is compiled out.
void sub_0b5a790(const Unk_JsonDomValue* v)
{
    if (v->m_type == kJsonDomList) {
        for (Unk_JsonDomListElem* e = v->u_list->m_10; e; e = e->m_08) {
        }
    } else if (v->m_type == kJsonDomMap) {
        for (Unk_JsonDomMapElem* e = v->u_map->m_10; e; e = e->m_10) {
        }
    }
}

// @func 0x00b5a7e0
Unk_JsonDomValue* GetValueFromKey(const Unk_JsonDomValue* obj, const char* key)
{
    RECON_ASSERT(obj && obj->m_type == kJsonDomMap, "obj && obj->m_type == kMap", JSON_DOM_FILE,
                 "GetValueFromKey", 0x1bc);
    for (Unk_JsonDomMapElem* e = obj->u_map->m_10; e; e = e->m_10) {
        if (strcmp(e->m_00, key) == 0)
            return e->m_08;
    }
    return NULL;
}

// @func 0x00b5a880
// Element count of a list or map; -1 for other values.
int32_t sub_0b5a880(const Unk_JsonDomValue* v)
{
    switch (v->m_type) {
    case kJsonDomList:
    case kJsonDomMap:
        if (v->u_list)
            return v->u_list->m_08;
    }
    return -1;
}

// @func 0x00b5a8a0
// Like GetValueFromKey without the assert; &g_1538380 when v is not a map or the key is absent.
Unk_JsonDomValue* sub_0b5a8a0(const Unk_JsonDomValue* v, const char* key)
{
    Unk_JsonDomValue* result = NULL;
    if (v->m_type == kJsonDomMap) {
        for (Unk_JsonDomMapElem* e = v->u_map->m_10; e; e = e->m_10) {
            if (strcmp(e->m_00, key) == 0) {
                result = e->m_08;
                break;
            }
        }
    }
    if (result == NULL)
        result = &g_1538380;
    return result;
}

// @func 0x00b5a910
Unk_JsonDomValue* Elem(const Unk_JsonDomValue* v, int32_t index)
{
    if (v->m_type == kJsonDomList && index >= 0) {
        Unk_JsonDomList* list = v->u_list;
        // Original bug kept: index == count passes this check.
        if (list && index <= list->m_08) {
            Unk_JsonDomListElem* p = list->m_10;
            for (int32_t i = index; i != 0; i--)
                p = p->m_08;
            RECON_ASSERT(p->m_value, "p->m_value", JSON_DOM_FILE, "Elem", 0x1e4);
            return p->m_value;
        }
    }
    return &g_1538380;
}

// @func 0x00b5a990
// Integer value of key, or def when absent or not an integer.
int32_t sub_0b5a990(const Unk_JsonDomValue* obj, const char* key, int32_t def)
{
    const Unk_JsonDomValue* v = GetValueFromKey(obj, key);
    if (v && v->m_type == kJsonDomInt)
        return v->m_int;
    return def;
}

// @func 0x00b5aa30
// Boolean value of key, or def when absent or not a boolean.
bool sub_0b5aa30(const Unk_JsonDomValue* obj, const char* key, bool def)
{
    const Unk_JsonDomValue* v = GetValueFromKey(obj, key);
    if (v && v->m_type == kJsonDomBool)
        return v->m_bool;
    return def;
}

// @func 0x00b5aad0
// String value of key, or NULL when absent or not a string.
const char* sub_0b5aad0(const Unk_JsonDomValue* obj, const char* key)
{
    const Unk_JsonDomValue* v = GetValueFromKey(obj, key);
    if (v && v->m_type == kJsonDomString)
        return v->m_string;
    return NULL;
}

// @func 0x00b5ab80
// JSON_parser callback trampoline (ctx is the builder).
static bool sub_0b5ab80(void* ctx, int type, const Unk_JsonValue* value)
{
    ((Unk_JsonDomBuilder*)ctx)->Callback(type, value);
    return true;
}
