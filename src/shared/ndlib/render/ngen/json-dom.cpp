// Reconstruction of shared/src/ndlib/render/ngen/json-dom.cpp (TU 1324, 0xb59c00..0xb5ab8d,
// 15 functions) by render-1.  Path from the __FILE__ string of its asserts.
//
// A small DOM over the JSON_parser library (TU 1172, unk/ndlib-io.h).  sub_0b5a4a0 loads a
// file (sub_0c1ed20, TU 1433), feeds it to the parser character by character and builds
// Unk_JsonDomNode trees (unk/render.h) from the callbacks; the accessors look up map keys
// and list elements.  Callers: sub_0a985e0 (ingame-shaders.cpp) and ParseGeometryAlt.
//
// Original behaviour kept:
//   * JSON false is stored as true: both the true and the false callback build a bool node
//     with value 1 (jump table 0x117d550 sends types 8 and 9 to one case).
//   * Elem accepts index == count and then walks past the last element.
//   * The accessors assert on a NULL or non-map object and then dereference it.
//   * Integers are truncated to 32 bits, floats converted to single precision.
//   * Release leaks a node whose type is out of range (assert, then return).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c7d170
#include "unk/corelib-memory.h"   // sub_0c7d340, sub_0c81090, sub_0c81070
#include "unk/ndlib-io.h"         // JSON_parser
#include "unk/ndlib-util.h"       // sub_0bfdd60
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/json-dom.cpp";

// File-local overlay (no other TU touches it): the parse state, 0x218 bytes on the stack of
// sub_0b5a4a0.  'm_curr', 'm_lastMapElem' and 'm_mapLevel' are assert text.
struct Unk_JsonDomBuilder
{
    Unk_JsonDomNode*     field_000;          // +0x000 root: the first node created
    Unk_JsonDomNode*     m_curr;             // +0x008 open list or map
    Unk_JsonDomMapElem*  m_lastMapElem[32];  // +0x010 last element per map level
    Unk_JsonDomListElem* field_110[32];      // +0x110 last element per list level
    int32_t              m_mapLevel;         // +0x210 -1 when no map is open
    int32_t              field_214;          // +0x214 list level, -1 when no list is open

    void Append(Unk_JsonDomNode* value);                            // 0xb59de0
    bool sub_0b59f90(int32_t type, const Unk_JsonValue* value);     // 0xb59f90 'Callback'
};

static bool sub_0b5ab80(void* ctx, int type, const Unk_JsonValue* value);   // 0xb5ab80, below

// @func 0x00b59c00 sym=_ZL11sub_0b59c00PcmPKcz
// @func 0x00b59cc0 sym=_ZL11sub_0b59cc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b59c00, sub_0b59cc0)

// @func 0x00b59de0
// Adds a finished value to the open container: a new element at the end of a list, or the
// value of the map element whose key came last.  Nothing when no container is open (root).
void Unk_JsonDomBuilder::Append(Unk_JsonDomNode* value)
{
    if (!m_curr)
        return;
    if (m_curr->m_type == kList) {
        Unk_JsonDomList* list = m_curr->u_list;
        RECON_ASSERT(list, "m_curr->u_list", s_file, "Append", 0x2f);
        list = m_curr->u_list;
        Unk_JsonDomListElem* elem = new Unk_JsonDomListElem;
        elem->m_value = value;
        elem->field_08 = NULL;
        if (list->field_10) {
            field_110[field_214]->field_08 = elem;
            field_110[field_214] = elem;
            list->field_08++;
        } else {
            field_110[field_214] = elem;
            list->field_10 = elem;
            list->field_08 = 1;
        }
    } else if (m_curr->m_type == kMap) {
        RECON_ASSERT(m_curr->u_map && m_lastMapElem[m_mapLevel], "m_curr->u_map && m_lastMapElem[m_mapLevel]",
                     s_file, "Append", 0x28);
        RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32", s_file, "Append", 0x29);
        m_lastMapElem[m_mapLevel]->field_08 = value;
    } else {
        RECON_ASSERT(false, "false", s_file, "Append", 0x42);
    }
}

// Every value node: 0x10 bytes, 8-aligned; type 0 first, the first node becomes the root.
static inline Unk_JsonDomNode* NewNode(Unk_JsonDomBuilder* b)
{
    Unk_JsonDomNode* node = (Unk_JsonDomNode*)sub_0c81090(sizeof(Unk_JsonDomNode), 8);
    node->m_type = kJsonDomType0;
    if (!b->field_000)
        b->field_000 = node;
    return node;
}

// @func 0x00b59f90
// JSON_parser callback ('Callback' in the asserts).  Types are JSON_parser's: 1 array begin,
// 2 array end, 3 object begin, 4 object end, 5 integer, 6 float, 7 null, 8 true, 9 false,
// 10 string, 11 key.
bool Unk_JsonDomBuilder::sub_0b59f90(int32_t type, const Unk_JsonValue* value)
{
    Unk_AllocContext global;
    Unk_Allocator* top = sub_0c7d340();
    global.field_00 = 5;
    RECON_ASSERT(top != sub_0c7d170(&global), "Memory::TopAllocator() != Memory::GetAllocator(kAllocGlobal)",
                 s_file, "Callback", 0x49);

    Unk_JsonDomNode* node;
    switch (type) {
    case 1: {
        node = NewNode(this);
        node->m_type = kList;
        node->u_list = new Unk_JsonDomList;
        node->u_list->field_00 = m_curr;
        node->u_list->field_08 = 0;
        node->u_list->field_10 = NULL;
        field_110[++field_214] = NULL;
        m_curr = node;
        return true;
    }
    case 2: {
        field_214--;
        RECON_ASSERT(m_curr && m_curr->m_type == kList && m_curr->u_list,
                     "m_curr && m_curr->m_type == kList && m_curr->u_list", s_file, "Callback", 0x8e);
        node = m_curr;
        m_curr = node->u_list->field_00;
        break;
    }
    case 3: {
        node = NewNode(this);
        node->m_type = kMap;
        node->u_map = new Unk_JsonDomMap;
        node->u_map->field_00 = m_curr;
        node->u_map->field_08 = 0;
        node->u_map->field_10 = NULL;
        m_mapLevel++;
        RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32", s_file, "Callback", 0x57);
        m_lastMapElem[m_mapLevel] = NULL;
        m_curr = node;
        return true;
    }
    case 4: {
        RECON_ASSERT(m_curr && m_curr->m_type == kMap && m_curr->u_map,
                     "m_curr && m_curr->m_type == kMap && m_curr->u_map", s_file, "Callback", 0x5e);
        node = m_curr;
        m_curr = node->u_map->field_00;
        m_mapLevel--;
        break;
    }
    case 5:
        node = NewNode(this);
        node->m_type = kJsonDomType1;
        node->u_08_int = (int32_t)value->vu.integer_value;
        break;
    case 6:
        node = NewNode(this);
        node->m_type = kJsonDomType2;
        node->u_08_float = (float)value->vu.float_value;
        break;
    case 7:
        node = NewNode(this);
        node->m_type = kJsonDomType0;
        break;
    case 8:
    case 9:
        // Original bug kept: false is stored as true.
        node = NewNode(this);
        node->m_type = kJsonDomType3;
        node->u_08_bool = true;
        break;
    case 10:
        node = NewNode(this);
        node->m_type = kJsonDomType4;
        node->u_08_string = sub_0bfdd60(value->vu.str.value, "", 0, "");
        break;
    case 11: {
        RECON_ASSERT(m_curr && m_curr->m_type == kMap, "m_curr && m_curr->m_type == kMap", s_file, "Callback", 0x67);
        Unk_JsonDomMapElem* elem = (Unk_JsonDomMapElem*)sub_0c81090(sizeof(Unk_JsonDomMapElem), 8);
        elem->field_00 = sub_0bfdd60(value->vu.str.value, "", 0, "");
        elem->field_08 = NULL;
        elem->field_10 = NULL;
        if (m_curr->u_map->field_10) {
            RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32", s_file, "Callback", 0x75);
            m_lastMapElem[m_mapLevel]->field_10 = elem;
            m_lastMapElem[m_mapLevel] = elem;
            m_curr->u_map->field_08++;
        } else {
            m_curr->u_map->field_10 = elem;
            RECON_ASSERT(m_mapLevel >= 0 && m_mapLevel < 32, "m_mapLevel >= 0 && m_mapLevel < 32", s_file, "Callback", 0x6f);
            m_lastMapElem[m_mapLevel] = elem;
            m_curr->u_map->field_08 = 1;
        }
        return true;
    }
    default:
        return true;
    }
    Append(node);
    return true;
}

// @func 0x00b5a4a0
// Loads 'path' and parses it with allocator context 0x2e pushed.  Returns the root node, or
// NULL when the file cannot be loaded or does not parse (the partial tree is released).  On a
// parse error the buffer is cut at the second line break after the start of the previous
// line; nothing reads it afterwards (a message was probably compiled out).
Unk_JsonDomNode* sub_0b5a4a0(const char* path)
{
    union {
        Unk_AllocContext   context;   // the same stack slot is reused (lifetimes do not overlap)
        Unk_JsonDomBuilder builder;
    } u;
    Unk_JsonDomNode* result = NULL;
    u.context.field_00 = 0x2e;
    PushAllocator(&u.context, "", 0, "");

    Unk_FileData file;
    (void)__builtin_ia32_rdtsc();
    file.m_00 = NULL;
    file.m_08 = 0;
    if (sub_0c1ed20(&file, path)) {
        (void)__builtin_ia32_rdtsc();
        const uint8_t* data = file.m_00;
        uint64_t size = file.m_08;

        Unk_JsonConfig config;
        (void)__builtin_ia32_rdtsc();
        u.builder.field_000 = NULL;
        u.builder.m_curr = NULL;
        u.builder.m_mapLevel = -1;
        u.builder.field_214 = -1;
        init_JSON_config(&config);
        config.callback = (Unk_JsonCallback)sub_0b5ab80;
        config.callback_ctx = &u.builder;
        Unk_JsonParser* jc = new_JSON_parser(&config);
        bool ok = true;
        (void)__builtin_ia32_rdtsc();
        (void)__builtin_ia32_rdtsc();

        uint32_t lineStart = 0;
        uint32_t prevLineStart = 0;
        for (uint64_t i = 0; i < size;) {
            int c = (signed char)data[i];
            i++;
            if (c == '\n') {
                prevLineStart = lineStart;
                lineStart = (uint32_t)i;
            }
            if (!JSON_parser_char(jc, c) && JSON_parser_get_last_error(jc)) {
                ok = false;
                int newlines = 0;
                for (uint32_t j = prevLineStart; j < size; j++) {
                    if (file.m_00[j] == '\n') {
                        if (newlines) {
                            file.m_00[j] = 0;
                            break;
                        }
                        newlines = 1;
                    }
                }
                break;
            }
        }

        (void)__builtin_ia32_rdtsc();
        JSON_parser_done(jc);
        delete_JSON_parser(jc);
        if (!ok)
            sub_0b5a680(u.builder.field_000);
        result = ok ? u.builder.field_000 : NULL;
        sub_0c1ecf0(&file);
    }
    PopAllocator();
    return result;
}

// @func 0x00b5a680
// 'Release': frees a node and everything below it.
void sub_0b5a680(Unk_JsonDomNode* node)
{
    if (!node)
        return;
    switch (node->m_type) {
    case kJsonDomType0:
    case kJsonDomType1:
    case kJsonDomType2:
    case kJsonDomType3:
        break;
    case kJsonDomType4:
        if (node->u_08_string)
            sub_0c81070(node->u_08_string);
        break;
    case kList: {
        Unk_JsonDomList* list = node->u_list;
        for (Unk_JsonDomListElem* elem = list->field_10; elem;) {
            Unk_JsonDomListElem* next = elem->field_08;
            sub_0b5a680(elem->m_value);
            delete elem;
            elem = next;
        }
        delete node->u_list;
        break;
    }
    case kMap: {
        Unk_JsonDomMap* map = node->u_map;
        for (Unk_JsonDomMapElem* elem = map->field_10; elem;) {
            Unk_JsonDomMapElem* next = elem->field_10;
            if (elem->field_00)
                sub_0c81070(elem->field_00);
            sub_0b5a680(elem->field_08);
            delete elem;
            elem = next;
        }
        delete node->u_map;
        break;
    }
    default:
        RECON_ASSERT(false, "false", s_file, "Release", 0x190);
        return;   // original: the node itself is not freed
    }
    delete node;
}

// @func 0x00b5a790
// Walks to the end link of a list or map and discards it; no callers.
// UNRESOLVED: what used the end link (the code returns nothing a caller could use).
void sub_0b5a790(const Unk_JsonDomNode* node)
{
    if (node->m_type == kList) {
        Unk_JsonDomListElem* const* link = &node->u_list->field_10;
        while (*link)
            link = &(*link)->field_08;
    } else if (node->m_type == kMap) {
        Unk_JsonDomMapElem* const* link = &node->u_map->field_10;
        while (*link)
            link = &(*link)->field_10;
    }
}

// @func 0x00b5a7e0
const Unk_JsonDomNode* GetValueFromKey(const Unk_JsonDomNode* obj, const char* key)
{
    RECON_ASSERT(obj && obj->m_type == kMap, "obj && obj->m_type == kMap", s_file, "GetValueFromKey", 0x1bc);
    for (const Unk_JsonDomMapElem* elem = obj->u_map->field_10; elem; elem = elem->field_10) {
        if (!strcmp(elem->field_00, key))
            return elem->field_08;
    }
    return NULL;
}

// @func 0x00b5a880
int32_t sub_0b5a880(const Unk_JsonDomNode* node)
{
    if ((node->m_type == kList || node->m_type == kMap) && node->u_list)
        return node->u_list->field_08;
    return -1;
}

// @func 0x00b5a8a0
// Like GetValueFromKey without the assert; a missing key or a non-map gives g_1538380.
const Unk_JsonDomNode* sub_0b5a8a0(const Unk_JsonDomNode* obj, const char* key)
{
    const Unk_JsonDomNode* result = NULL;
    if (obj->m_type == kMap) {
        for (const Unk_JsonDomMapElem* elem = obj->u_map->field_10; elem; elem = elem->field_10) {
            if (!strcmp(elem->field_00, key)) {
                result = elem->field_08;
                break;
            }
        }
    }
    if (!result)
        result = &g_1538380;
    return result;
}

// @func 0x00b5a910
// Original bug kept: index == count passes the range test.
const Unk_JsonDomNode* Elem(const Unk_JsonDomNode* list, int32_t index)
{
    if (list->m_type != kList || index < 0 || !list->u_list || list->u_list->field_08 < index)
        return &g_1538380;
    const Unk_JsonDomListElem* p = list->u_list->field_10;
    for (; index; index--)
        p = p->field_08;
    RECON_ASSERT(p->m_value, "p->m_value", s_file, "Elem", 0x1e4);
    return p->m_value;
}

// @func 0x00b5a990
// Integer value of a key, or 'def'.  GetValueFromKey is inlined (its assert text).
int32_t sub_0b5a990(const Unk_JsonDomNode* obj, const char* key, int32_t def)
{
    const Unk_JsonDomNode* value = GetValueFromKey(obj, key);
    if (value && value->m_type == kJsonDomType1)
        return value->u_08_int;
    return def;
}

// @func 0x00b5aa30
bool sub_0b5aa30(const Unk_JsonDomNode* obj, const char* key, bool def)
{
    const Unk_JsonDomNode* value = GetValueFromKey(obj, key);
    if (value && value->m_type == kJsonDomType3)
        return value->u_08_bool;
    return def;
}

// @func 0x00b5aad0
const char* sub_0b5aad0(const Unk_JsonDomNode* obj, const char* key)
{
    const Unk_JsonDomNode* value = GetValueFromKey(obj, key);
    if (value && value->m_type == kJsonDomType4)
        return value->u_08_string;
    return NULL;
}

// @func 0x00b5ab80
// Static callback handed to the parser: ignores Callback's result.
// INFERRED: declared with a bool result (mov al, 1) and cast to the library's int callback.
static bool sub_0b5ab80(void* ctx, int type, const Unk_JsonValue* value)
{
    ((Unk_JsonDomBuilder*)ctx)->sub_0b59f90(type, value);
    return true;
}
