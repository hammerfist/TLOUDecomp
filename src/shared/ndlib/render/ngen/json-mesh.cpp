// shared/src/ndlib/render/ngen/json-mesh.cpp (TU 1442, 0xc28210..0xc3b84f, 259 functions).
// Path from the assert strings (unique-cpp-path-string).  Reconstruction by render-5 (part 1:
// 106 functions, 0xc28210..0xc31670 with gaps) and render-22 (part 2: 150 functions: prototypes,
// instances, textures, material instances, adjacency info, ParseGeometryAlt and the effect file
// parser ParseEffect).  render-49 (part 3: 3 functions): the sub-mesh parser constructor 0xc2b090,
// its StructEnd 0xc2d750 and Unk_Jm14f2f78::Finalize 0xc30e70 (vertex weights -> skinning record).
// 259 of 259 functions; still open: none (UNRESOLVED fields are marked in place).  See
// docs/subsystems/ndlib-render.md, "ngen/json-mesh.cpp".
// Unk_JmIntTarget's constructor leaves m_10 untouched [V 0xc2bfb7, 0xc2f8ca,
// 0xc32277, 0xc3acd2].
//
// A streaming (SAX-style) reader for the JSON geometry and effect descriptions.  The BSD
// "JSON_parser.c" (TU 1172, unk/ndlib-io.h) calls Callback<> for every event; Callback hands the
// event to the parser object on top of a stack (Unk_JmState::m_curr) and acts on the returned
// Unk_JmResult:
//     0 pop      the current parser is done; its parent gets OnReturn(child)
//     1 consumed stay on the current parser
//     2 push     m_ptr becomes the current parser (event consumed)
//     3 redo     m_ptr becomes the current parser and gets the same event
//     4 error    m_ptr is the error text; parsing stops
// Parser families (all file-local; no other TU touches them):
//   * StructParser [N 'StructParser', default class name in "Didn't visit key %s::%s"]: a JSON
//     object with up to 32 keys, each bound to a child parser.  Its derived classes override the
//     hooks StructBegin [N 0xc38009] and StructEnd [N 0xc32874].
//   * integer, boolean and string value parsers (slot 2: Int [N 0xc2af82], ...).
//   * array parsers: scalar arrays (ArrayBegin / ArrayElement [N 0xc2db7b, 0xc2dc27]) and
//     arrays of objects (element parser m_pElementParser [N], ArrayElementEnd [N 0xc36e65]).
// Slot names: OnData [N 0xc2dd51, the slot-0 override of vt_14f2f78], OnReturn [N 0xc2e597,
// slot 1].  Other slots keep vf_XX names (offset in the vtable).  Several classes are template
// instances: their functions are byte-identical and assert with the same line numbers (for
// example ArrayBegin line 0x5cc in 0xc2db50 and 0xc2e250); the template parameter is a tag
// (INFERRED: the real parameters are unknown).
//
// Original behaviour kept as compiled (see the comments at each place):
//  * StructParser::OnData reports "expected key or ']'" inside an object.
//  * PrintOutCallback: JSON_T_ARRAY_END falls through into JSON_T_OBJECT_BEGIN.
//  * Unk_JmU16List::ArrayElement rejects values below 0x10000 ("Integer value out of range").
//  * The sub-mesh parser's "ModFlags" member (0xc2ea90) binds a ninth key past the object's end.
//  * ParseGeometryAlt reads the counts and the "SubMesh" entries from a DOM, never releases the
//    DOM and always returns false.
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[]), operator new[](size_t, uint32_t)
#include "unk/ndlib-io.h"         // JSON_parser, Unk_JsonValue
#include "unk/ndlib-util.h"       // sub_0bfdd60
#include "unk/render.h"           // Unk_GeometryDesc, Unk_FileData, json-dom, Unk_NgenStrEq

#define JSON_MESH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/json-mesh.cpp"

// @func 0x00c28210 sym=_ZL11sub_0c28210PcmPKcz
// @func 0x00c282d0 sym=_ZL11sub_0c282d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c28210, sub_0c282d0)

// JSON_parser.h value types (library-match), as in json-dom.cpp.
enum {
    kJmArrayBegin  = 1,
    kJmArrayEnd    = 2,
    kJmObjectBegin = 3,
    kJmObjectEnd   = 4,
    kJmInteger     = 5,
    kJmFloat       = 6,
    kJmNull        = 7,
    kJmTrue        = 8,
    kJmFalse       = 9,
    kJmString      = 10,
    kJmKey         = 11
};

// ---------------------------------------------------------------------------------------------
// Parser results
// ---------------------------------------------------------------------------------------------
enum {
    kJmPop      = 0,
    kJmConsumed = 1,
    kJmPush     = 2,
    kJmRedo     = 3,
    kJmError    = 4
};
struct Unk_JmResult {                // 16 bytes, returned in rax:rdx [V 0xc28cf3]
    int32_t     m_action;
    const void* m_ptr;               // parser (push, redo) or error text (error)
};

// The six result constructors.  They have no callers (every use is inlined) but are emitted.
// @func 0x00c28f90
Unk_JmResult sub_0c28f90()
{
    Unk_JmResult r = { kJmPop, NULL };
    return r;
}

// @func 0x00c28fa0
Unk_JmResult sub_0c28fa0()
{
    Unk_JmResult r = { kJmConsumed, NULL };
    return r;
}

class Unk_JmParser;

// @func 0x00c28fb0
Unk_JmResult sub_0c28fb0(Unk_JmParser* p)
{
    Unk_JmResult r = { kJmPush, p };
    return r;
}

// @func 0x00c28fc0
Unk_JmResult sub_0c28fc0(Unk_JmParser* p)
{
    Unk_JmResult r = { kJmRedo, p };
    return r;
}

// @func 0x00c28fd0
Unk_JmResult sub_0c28fd0(const char* error)
{
    Unk_JmResult r = { kJmError, error };
    return r;
}

// @func 0x00c28fe0
// UNRESOLVED: returns NULL; argument list unknown (no callers, nothing read).
const char* sub_0c28fe0()
{
    return NULL;
}

// @func 0x00c28ff0
// UNRESOLVED: returns its first argument (no callers).
const char* sub_0c28ff0(const char* error)
{
    return error;
}

// @func 0x00c29000
// The error when there is one, else r.
Unk_JmResult sub_0c29000(const char* error, Unk_JmResult r)
{
    if (error)
        return sub_0c28fd0(error);
    return r;
}

// @func 0x00c28e40
// UNRESOLVED: empty function (no callers, no arguments read).
void sub_0c28e40()
{
}

// ---------------------------------------------------------------------------------------------
// Parser base and the JSON_parser callback
// ---------------------------------------------------------------------------------------------
class Unk_JmParser {
public:
    virtual Unk_JmResult OnData(int type, const Unk_JsonValue* value) = 0;   // +0x00 [N]
    virtual const char*  OnReturn(Unk_JmParser* parser);                       // +0x08 [N]

    Unk_JmParser* m_08;              // +0x08 parent (set when a parser is pushed or bound to a key)
};

// @func 0x00c2a570 sym=_ZN12Unk_JmParser8OnReturnEPS_
// Base OnReturn: nothing to do.  INFERRED: inline (no base vtable is emitted).
inline const char* Unk_JmParser::OnReturn(Unk_JmParser*)
{
    return NULL;
}

// The callback context of ParseGeometry / ParseEffect (16 bytes on the caller's stack).
struct Unk_JmState {
    Unk_JmParser* m_curr;            // +0x00 [N 'm_curr'] top of the parser stack
    const char*   m_error;           // +0x08 first error, stops the parse loop
};

// JSON_parser callback.  Two byte-identical copies with the same assert line (0x1024): a template
// instantiated twice (INFERRED parameter).  Returns false at the end of the root value or on
// an error (then m_error is set when a parser reported it).
template <int kTag>
bool Callback(void* ctx, int type, const Unk_JsonValue* value)
{
    Unk_JmState* state = (Unk_JmState*)ctx;
    Unk_JmParser* cur = state->m_curr;
    RECON_ASSERT(cur, "m_curr", JSON_MESH_FILE, "Callback", 0x1024);
    cur = state->m_curr;

    for (;;) {
        Unk_JmResult r = cur->OnData(type, value);
        Unk_JmParser* p = (Unk_JmParser*)r.m_ptr;
        switch (r.m_action) {
        case kJmPop: {
            Unk_JmParser* parent = cur->m_08;
            state->m_curr = parent;
            if (parent == NULL)
                return false;
            const char* error = parent->OnReturn(cur);
            if (error == NULL)
                return true;
            state->m_error = error;
            return false;
        }
        case kJmConsumed:
            state->m_curr = cur;
            return true;
        case kJmPush:
            p->m_08 = cur;
            state->m_curr = p;
            return true;
        case kJmRedo:
            p->m_08 = cur;
            cur = p;
            continue;
        case kJmError:
            state->m_error = (const char*)r.m_ptr;
            return false;
        default:
            return true;
        }
    }
}

// @func 0x00c28c80 sym=_Z8CallbackILi0EEbPviPK13Unk_JsonValue
// @func 0x00c28d60 sym=_Z8CallbackILi1EEbPviPK13Unk_JsonValue
// 0xc28d60 has no references; INFERRED: its use was optimised away after instantiation.
template bool Callback<0>(void* ctx, int type, const Unk_JsonValue* value);
template bool Callback<1>(void* ctx, int type, const Unk_JsonValue* value);

// ---------------------------------------------------------------------------------------------
// Debug print callback (the printing is compiled out)
// ---------------------------------------------------------------------------------------------
static bool    s_bIsKey;             // 0x1aa0160 [N '!s_bIsKey']
static int32_t g_1aa0164;            // nesting depth

// @func 0x00c28e50
void PrintOutCallback(int type)
{
    switch (type) {
    case kJmArrayBegin:
        s_bIsKey = false;
        g_1aa0164++;
        return;
    case kJmArrayEnd:
        RECON_ASSERT(!s_bIsKey, "!s_bIsKey", JSON_MESH_FILE, "PrintOutCallback", 0xf7);
        if (g_1aa0164 > 0)
            g_1aa0164--;
        // Original behaviour: no break, falls into the JSON_T_OBJECT_BEGIN case [V 0xc28f17].
    case kJmObjectBegin:
        s_bIsKey = false;
        g_1aa0164++;
        return;
    case kJmObjectEnd:
        RECON_ASSERT(!s_bIsKey, "!s_bIsKey", JSON_MESH_FILE, "PrintOutCallback", 0x102);
        if (g_1aa0164 > 0)
            g_1aa0164--;
        return;
    case kJmInteger:
    case kJmFloat:
    case kJmNull:
    case kJmTrue:
    case kJmFalse:
    case kJmString:
        s_bIsKey = false;
        return;
    case kJmKey:
        s_bIsKey = true;
        return;
    default:
        RECON_ASSERT(false, "0", JSON_MESH_FILE, "PrintOutCallback", 0x126);
        return;
    }
}

// ---------------------------------------------------------------------------------------------
// Vertex format helpers
// ---------------------------------------------------------------------------------------------

// @func 0x00c28850
// Format code for (a, b); only b == 7 is handled.  INFERRED roles; the values are the switch
// table at 0x1192c90.
int32_t sub_0c28850(int32_t a, int32_t b)
{
    if (b == 7) {
        switch (a) {
        case 1:  return 0x36;
        case 3:  return 0x29;
        case 4:  return 0x22;
        case 10: return 0x10;
        case 11: return 0x0a;
        case 12: return 0x06;
        case 13: return 0x02;
        default:
            RECON_ASSERT(false, "0", JSON_MESH_FILE, "MakeFormat", 0x7e);
            return 0;
        }
    }
    RECON_ASSERT(false, "0", JSON_MESH_FILE, "MakeFormat", 0x83);
    return 0;
}

// Component bit layouts searched by sub_0c288e0 (24 entries, .rodata 0x1192c30).
static const uint8_t kFormatBits[24][4] = {
    {  8,  0,  0,  0 }, { 16,  0,  0,  0 }, {  8,  8,  0,  0 }, { 32,  0,  0,  0 },
    { 16, 16,  0,  0 }, { 10, 11, 11,  0 }, { 11, 11, 10,  0 }, { 10, 10, 10,  2 },
    {  2, 10, 10, 10 }, {  8,  8,  8,  8 }, { 32, 32,  0,  0 }, { 16, 16, 16, 16 },
    { 32, 32, 32,  0 }, { 32, 32, 32, 32 }, {  5,  6,  5,  0 }, {  1,  5,  5,  5 },
    {  5,  5,  5,  1 }, {  4,  4,  4,  4 }, {  8, 24,  0,  0 }, { 24,  8,  0,  0 },
    { 24,  8, 32,  0 }, {  5,  9,  9,  9 }, {  4,  4,  0,  0 }, {  6,  5,  5,  0 },
};

// @func 0x00c288e0
// Parses "a,b,c,d" (one- or two-digit bit counts) and looks the layout up in kFormatBits.
// On success: *pIndex = table index, *pCount = non-zero components, *pBits = total bits.
// Original behaviour: no bound on the number of components written to the 4-byte buffer, and a
// character other than a digit, ',' or the terminator is skipped without starting a new token.
bool sub_0c288e0(int32_t* pIndex, int32_t* pCount, int32_t* pBits, const char* s)
{
    uint8_t bits[4] = { 0, 0, 0, 0 };
    int32_t n = 0;
    const char* token = s;
    const char* p = s;
    for (;;) {
        while ((uint8_t)(*p - '0') < 10)
            p++;
        uint8_t v;
        int32_t len = (int32_t)(p - token);
        if (len == 2)
            v = (uint8_t)(token[0] * 10 + token[1] - 0x10);   // == (t0-'0')*10 + (t1-'0') mod 256
        else if (len == 1)
            v = (uint8_t)(token[0] - '0');
        else
            return false;
        bits[n++] = v;
        if (*p == ',')
            token = p + 1;
        else if (*p == 0)
            break;
        p++;
    }

    for (uint64_t i = 0; i < 24; i++) {
        if (kFormatBits[i][0] == bits[0] && kFormatBits[i][1] == bits[1] &&
            kFormatBits[i][2] == bits[2] && kFormatBits[i][3] == bits[3]) {
            if ((int32_t)i < 0)
                return false;
            *pIndex = (int32_t)i;
            *pCount = (bits[0] != 0) + (bits[1] != 0) + (bits[2] != 0) + (bits[3] != 0);
            *pBits = bits[0] + bits[1] + bits[2] + bits[3];
            return true;
        }
    }
    return false;
}

// @func 0x00c28a50
// Component selector: "0", "1", "X", "Y", "Z", "W" -> 0..5, anything else 6.
int32_t sub_0c28a50(const char* s)
{
    if (Unk_NgenStrEq(s, "0")) return 0;
    if (Unk_NgenStrEq(s, "1")) return 1;
    if (Unk_NgenStrEq(s, "X")) return 2;
    if (Unk_NgenStrEq(s, "Y")) return 3;
    if (Unk_NgenStrEq(s, "Z")) return 4;
    if (Unk_NgenStrEq(s, "W")) return 5;
    return 6;
}

// @func 0x00c283f0
// Number format name -> code (13 when unknown).  The compiled code tests first characters
// before each comparison; the order of the original tests is unknown.
// UNRESOLVED: after "ub", a third character 'n' returns 13 at once [V 0xc2847a] (a merged
// "ubn..." candidate with the default value, or an optimiser artefact).
int32_t sub_0c283f0(const char* s)
{
    if (Unk_NgenStrEq(s, "unorm"))    return 0;
    if (Unk_NgenStrEq(s, "snorm"))    return 1;
    if (Unk_NgenStrEq(s, "uscaled"))  return 2;
    if (Unk_NgenStrEq(s, "sscaled"))  return 3;
    if (Unk_NgenStrEq(s, "uint"))     return 4;
    if (Unk_NgenStrEq(s, "sint"))     return 5;
    if (Unk_NgenStrEq(s, "snormogl")) return 6;
    if (Unk_NgenStrEq(s, "float"))    return 7;
    if (Unk_NgenStrEq(s, "srgb"))     return 8;
    if (Unk_NgenStrEq(s, "ubint"))    return 0xb;
    if (Unk_NgenStrEq(s, "ubscaled")) return 0xc;
    return 0xd;
}

// uv0..uv3 semantic codes (.rodata 0x11910c0).
static const int32_t kUvSemantic[4] = { 1, 0xc, 5, 0xb };

// @func 0x00c29010
// Vertex semantic name -> code; *pFound is cleared (and 0 returned) for an unknown name.
// "uv" is followed by one digit 0..3 and the rest of the string is not checked [V 0xc292d2].
int32_t sub_0c29010(const char* s, bool* pFound)
{
    *pFound = true;
    switch (s[0]) {
    case 'b':
        if (Unk_NgenStrEq(s, "basis3Indirect"))                 return 8;
        if (Unk_NgenStrEq(s, "basis3Direct"))                   return 9;
        if (Unk_NgenStrEq(s, "basis3WorldSpaceLightDirection")) return 0xa;
        break;
    case 'c':
        if (Unk_NgenStrEq(s, "color"))  return 4;
        if (Unk_NgenStrEq(s, "color1")) return 6;
        break;
    case 'e':
        if (Unk_NgenStrEq(s, "errorColor")) return 0xf;
        break;
    case 'i':
        if (Unk_NgenStrEq(s, "indirectLighting")) return 8;
        break;
    case 'n':
        if (Unk_NgenStrEq(s, "normal")) return 2;
        break;
    case 'p':
        if (Unk_NgenStrEq(s, "position")) return 0;
        break;
    case 't':
        if (Unk_NgenStrEq(s, "tangent")) return 3;
        break;
    case 'u':
        if (s[1] == 'v' && (uint32_t)(s[2] - '0') < 4)
            return kUvSemantic[s[2] - '0'];
        break;
    case 'w':
        if (Unk_NgenStrEq(s, "wrinklemapscalar")) return 0xe;
        break;
    }
    *pFound = false;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Error text buffer
// ---------------------------------------------------------------------------------------------
// INFERRED: a 256-byte string class; only the append-format method is emitted (3 callers).
// Each error site keeps a function-local static instance (0x1aa0168, 0x1aa0270, 0x1aa0378).
struct Unk_JmString256 {
    Unk_JmString256() { m_buf[0] = 0; }
    Unk_JmString256& sub_0c30310(const char* fmt, ...);
    char m_buf[0x100];
};

// @func 0x00c30310
// Appends vsnprintf output after the current text.
Unk_JmString256& Unk_JmString256::sub_0c30310(const char* fmt, ...)
{
    size_t len = strlen(m_buf);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(m_buf + len, 0x100 - len, fmt, ap);
    va_end(ap);
    return *this;
}

// ---------------------------------------------------------------------------------------------
// StructParser: a JSON object whose keys are bound to child parsers
// ---------------------------------------------------------------------------------------------
struct Unk_JmKeyEntry {              // 0x18 bytes
    Unk_JmKeyEntry() : m_name(NULL), m_parser(NULL), m_visited(false), m_required(false) {}
    const char*   m_name;            // +0x00
    Unk_JmParser* m_parser;          // +0x08
    bool          m_visited;         // +0x10 set when the child returned
    bool          m_required;        // +0x11 INFERRED role: StructEnd fails when set and not visited
};
struct Unk_JmKeyDesc {               // INFERRED: the local {name, parser} list of the constructors
    const char*   m_name;
    Unk_JmParser* m_parser;
};

class StructParser : public Unk_JmParser {
public:
    StructParser() : m_10(false), m_18(0), m_20(NULL), m_28(0) { m_08 = NULL; }

    Unk_JmResult OnData(int type, const Unk_JsonValue* value);       // 0xc2a230
    const char*  OnReturn(Unk_JmParser* parser);                       // 0xc2a2b0
    virtual const char*  vf_10();                                      // 0xc2a310 object opened
    virtual const char*  vf_18();                                      // 0xc2a340 object closed
    virtual Unk_JmResult vf_20(const char* key);                       // 0xc2a410 key
    virtual const char*  StructBegin();                                // +0x28 [N] 0xc2a530
    virtual const char*  vf_30(const char* key, Unk_JmParser* parser); // 0xc2a540 before a child
    virtual const char*  vf_38(const char* key, Unk_JmParser* parser); // 0xc2a550 after a child
    virtual const char*  StructEnd();                                  // +0x40 [N] 0xc2a560

    // INFERRED helpers (inlined in every constructor).
    void AddKey(const char* name, Unk_JmParser* parser, bool required)
    {
        m_30[m_28].m_name = name;
        m_30[m_28].m_parser = parser;
        m_30[m_28].m_visited = false;
        m_30[m_28].m_required = required;
        parser->m_08 = this;
        m_28++;
    }
    template <size_t N>
    void SetKeys(const Unk_JmKeyDesc (&keys)[N], bool required)
    {
        m_28 = 0;
        for (size_t i = 0; i < N; i++)
            AddKey(keys[i].m_name, keys[i].m_parser, required);
    }
    // INFERRED helper (render-49, inlined in 0xc2d750): the visited flag of the first key
    // called name; false when there is none.
    bool IsVisited(const char* name)
    {
        for (size_t i = 0; i < m_28; i++) {
            if (Unk_NgenStrEq(m_30[i].m_name, name))
                return m_30[i].m_visited;
        }
        return false;
    }
    void SetRequired(const char* name, bool required)
    {
        for (size_t i = 0; i < m_28; i++) {
            if (Unk_NgenStrEq(m_30[i].m_name, name)) {
                m_30[i].m_required = required;
                break;
            }
        }
    }

    bool           m_10;             // +0x10 inside the object
    uint64_t       m_18;             // +0x18 UNRESOLVED: cleared by the constructor only
    const char*    m_20;             // +0x20 class name for messages (NULL: "StructParser")
    size_t         m_28;             // +0x28 key count
    Unk_JmKeyEntry m_30[32];         // +0x30
};                                   // 0x330 bytes [V 0xc2aee0 derived fields at +0x330]

// @func 0x00c2a230 sym=_ZN12StructParser6OnDataEiPK13Unk_JsonValue
Unk_JmResult StructParser::OnData(int type, const Unk_JsonValue* value)
{
    if (!m_10) {
        if (type != kJmObjectBegin)
            return sub_0c28fd0("Expected '{'");
        m_10 = true;
        return sub_0c29000(vf_10(), sub_0c28fa0());
    }
    if (type == kJmObjectEnd) {
        m_10 = false;
        return sub_0c29000(vf_18(), sub_0c28f90());
    }
    if (type == kJmKey)
        return vf_20(value->vu.str.value);
    // Original text: ']' although an object ends with '}'.
    return sub_0c28fd0("expected key or ']'");
}

// @func 0x00c2a2b0 sym=_ZN12StructParser8OnReturnEP12Unk_JmParser
// A child is done: mark its key visited and run the hook.
const char* StructParser::OnReturn(Unk_JmParser* parser)
{
    for (uint32_t i = 0; i < m_28; i++) {
        if (m_30[i].m_parser == parser) {
            m_30[i].m_visited = true;
            return vf_38(m_30[i].m_name, parser);
        }
    }
    return "Didn't find key";
}

// @func 0x00c2a310 sym=_ZN12StructParser5vf_10Ev
const char* StructParser::vf_10()
{
    for (size_t i = 0; i < m_28; i++)
        m_30[i].m_visited = false;
    return StructBegin();
}

// @func 0x00c2a340 sym=_ZN12StructParser5vf_18Ev
// StructEnd, then the first required key that was not visited is an error.
const char* StructParser::vf_18()
{
    const char* error = StructEnd();
    for (size_t i = 0; i < m_28; i++) {
        if (!m_30[i].m_visited && m_30[i].m_required) {
            static Unk_JmString256 s_error;   // 0x1aa0270
            s_error.m_buf[0] = 0;
            return s_error.sub_0c30310("Didn't visit key %s::%s", m_20 ? m_20 : "StructParser",
                                       m_30[i].m_name).m_buf;
        }
    }
    return error;
}

// @func 0x00c2a410 sym=_ZN12StructParser5vf_20EPKc
// A key: push its parser after the vf_30 hook.
Unk_JmResult StructParser::vf_20(const char* key)
{
    for (uint32_t i = 0; i < m_28; i++) {
        if (Unk_NgenStrEq(m_30[i].m_name, key)) {
            Unk_JmParser* parser = m_30[i].m_parser;
            if (parser == NULL)
                break;
            return sub_0c29000(vf_30(key, parser), sub_0c28fb0(parser));
        }
    }
    static Unk_JmString256 s_error;   // 0x1aa0378
    s_error.m_buf[0] = 0;
    s_error.sub_0c30310("unknown key \"%s\"", key);
    return sub_0c28fd0(s_error.m_buf);
}

// @func 0x00c2a530 sym=_ZN12StructParser11StructBeginEv
const char* StructParser::StructBegin()
{
    return NULL;
}

// @func 0x00c2a540 sym=_ZN12StructParser5vf_30EPKcP12Unk_JmParser
const char* StructParser::vf_30(const char*, Unk_JmParser*)
{
    return NULL;
}

// @func 0x00c2a550 sym=_ZN12StructParser5vf_38EPKcP12Unk_JmParser
const char* StructParser::vf_38(const char*, Unk_JmParser*)
{
    return NULL;
}

// @func 0x00c2a560 sym=_ZN12StructParser9StructEndEv
const char* StructParser::StructEnd()
{
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Fields of the sub-mesh description (Unk_GeoDescMesh, 0x88 bytes, unk/render.h, owned by the
// geometry-desc.cpp area) that the header leaves as padding.  Names [N] from the assert text of
// this TU.  Proposal: name them in unk/render.h; until then these accessors read them by offset.
// ---------------------------------------------------------------------------------------------
struct Unk_JmFormatEntry {           // 4 bytes, one vertex attribute [V 0xc30030, 0xc2ff60]
    uint8_t m_00;                    // semantic (sub_0c29010)
    uint8_t m_01;                    // byte offset in the vertex
    int8_t  m_02;                    // size in bytes
    uint8_t m_03;                    // format code (sub_0c28850)
};
struct Unk_JmVertexStreamDesc {      // 0x18 bytes, m_vertexStreams / m_instanceStreams elements
    uint16_t           m_00;         // attribute count [V 0xc2ff9b]
    uint16_t           m_02;         // bytes per vertex [V 0xc2fd4d, "bytes/vertex" message]
    uint32_t           m_04;         // stream size in bytes [V 0xc2fd60]
    Unk_JmFormatEntry* m_08;         // attributes [V 0xc2ffcb]
    void*              m_10;         // data
};
static inline int32_t& SubMeshNumVertexes(Unk_GeoDescMesh* m) { return *(int32_t*)((char*)m + 0x1c); }
static inline int32_t& SubMeshNumVertexStreams(Unk_GeoDescMesh* m) { return *(int32_t*)((char*)m + 0x24); }
static inline int32_t& SubMeshNumInstanceStreams(Unk_GeoDescMesh* m) { return *(int32_t*)((char*)m + 0x28); }
static inline Unk_JmVertexStreamDesc*& SubMeshVertexStreams(Unk_GeoDescMesh* m)
{
    return *(Unk_JmVertexStreamDesc**)((char*)m + 0x30);
}
static inline Unk_JmVertexStreamDesc*& SubMeshInstanceStreams(Unk_GeoDescMesh* m)
{
    return *(Unk_JmVertexStreamDesc**)((char*)m + 0x38);
}
static inline int32_t& SubMeshNumJoints(Unk_GeoDescMesh* m) { return *(int32_t*)((char*)m + 0x58); }

// render-49 (0xc2b090, 0xc2d750, 0xc30e70).  Roles from the keys bound to them; no field names in
// the image except the ones marked [N].
static inline bool* SubMeshFlagBytes(Unk_GeoDescMesh* m) { return (bool*)((char*)m + 0x10); }   // "kHasMotionBlurData" +0x10, "kHasSpuWind" +0x11
static inline uint64_t& SubMeshModFlags(Unk_GeoDescMesh* m) { return *(uint64_t*)((char*)m + 0x12); }  // the eight kModFlag... bytes
static inline bool& SubMeshModFlagWind(Unk_GeoDescMesh* m) { return *(bool*)((char*)m + 0x1a); }  // "kModFlagWind"
static inline int32_t& SubMeshNumIndexes(Unk_GeoDescMesh* m) { return *(int32_t*)((char*)m + 0x20); }   // "NumIndexes"
static inline int16_t*& SubMeshIndexes(Unk_GeoDescMesh* m) { return *(int16_t**)((char*)m + 0x40); }   // "Indexes"

// Skinning record at sub-mesh +0x60 (0x28 bytes, sub_0c81090(0x28, 16)) [V 0xc2d99f, 0xc31178].
// INFERRED: unk/render.h types +0x60 as `const uint32_t*` ("word 1 read", render-3): word 1 is m_04.
struct Unk_JmSkinning {
    uint32_t m_00;                   // UNRESOLVED: never written by this TU
    int32_t  m_04;                   // total influence count ("TotalWeightCount")
    int16_t* m_08;                   // influences per vertex ("NumWeightTable")
    int16_t* m_10;                   // first influence of each vertex ("InfluenceIndexes")
    int16_t* m_18;                   // joint index per influence ("JointIndexTable")
    float*   m_20;                   // weight per influence ("JointWeightTable")
};
static inline Unk_JmSkinning*& SubMeshSkinning(Unk_GeoDescMesh* m) { return *(Unk_JmSkinning**)((char*)m + 0x60); }

struct Unk_JmWrinkleChannel;
// Wrinkle record at sub-mesh +0x78 (0x10 bytes, operator new) [V 0xc2d9f6].
struct Unk_JmWrinkleInfo {
    int32_t               m_00;      // always 1
    int32_t               m_04;      // channel count ("NumWrinkleChannels")
    Unk_JmWrinkleChannel* m_08;      // channels ("WrinkleChannels")
};
static inline Unk_JmWrinkleInfo*& SubMeshWrinkle(Unk_GeoDescMesh* m) { return *(Unk_JmWrinkleInfo**)((char*)m + 0x78); }

// new Unk_GeoDescMesh[n] as compiled [V 0xc2b001..0xc2b063, 0xc295f1..0xc29653]: an element
// constructor clears +0x10..+0x1a, +0x1c..+0x2b, +0x30..+0x47, +0x60..+0x67 and +0x78..+0x87.
// INFERRED: Unk_GeoDescMesh has no constructor in unk/render.h, so the loop is written out.
static Unk_GeoDescMesh* NewSubMeshDescs(int32_t n)
{
    size_t bytes;
    if (__builtin_mul_overflow((size_t)(int64_t)n, sizeof(Unk_GeoDescMesh), &bytes))
        bytes = (size_t)-1;
    Unk_GeoDescMesh* a = (Unk_GeoDescMesh*)operator new[](bytes);
    for (int64_t i = 0; i != n; i++) {
        char* e = (char*)&a[i];
        *(uint64_t*)(e + 0x60) = 0;
        e[0x1a] = 0;
        *(uint16_t*)(e + 0x18) = 0;
        *(uint64_t*)(e + 0x10) = 0;
        memset(e + 0x1c, 0, 0x10);
        memset(e + 0x30, 0, 0x10);
        *(uint64_t*)(e + 0x40) = 0;
        memset(e + 0x78, 0, 0x10);
    }
    return a;
}

// Counters of the geometry parse (0x18 bytes on ParseGeometry's stack) [V 0xc2aee0, 0xc2d700].
struct Unk_JmGeoCounts {
    Unk_JmGeoCounts() : m_00(0), m_04(0), m_08(0), m_0c(0), m_10(0), m_14(0) {}
    int32_t  m_00;                   // sub-meshes parsed
    int32_t  m_04;                   // prototypes [N m_currPrototype]
    int32_t  m_08;                   // instances
    int32_t  m_0c;                   // material instances
    int32_t  m_10;                   // texture slots of the current material instance [N m_currTexture] (render-22)
    int32_t  m_14;                   // sub-meshes of the current instance [V 0xc34d20, 0xc35cf0] (render-22)
};

// ---------------------------------------------------------------------------------------------
// Value parsers
// ---------------------------------------------------------------------------------------------
class Unk_JmIntParser : public Unk_JmParser {
public:
    Unk_JmIntParser() { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2af30
    virtual Unk_JmResult Int(int32_t value) = 0;                   // +0x10 [N]
};

// @func 0x00c2af30 sym=_ZN15Unk_JmIntParser6OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_JmIntParser::OnData(int type, const Unk_JsonValue* value)
{
    if (type == kJmInteger)
        return Int((int32_t)value->vu.integer_value);
    return sub_0c28fd0("expected integer");
}

// Integer stored through a pointer (vt_14f31b0, 0x20 bytes).
class Unk_JmIntTarget : public Unk_JmIntParser {
public:
    explicit Unk_JmIntTarget(int32_t* target) : m_18(target) {}
    Unk_JmResult Int(int32_t value);   // 0xc2f2b0

    void*    m_10;                   // +0x10 UNRESOLVED
    int32_t* m_18;                   // +0x18 target
};

// @func 0x00c2f2b0 sym=_ZN15Unk_JmIntTarget3IntEi
Unk_JmResult Unk_JmIntTarget::Int(int32_t value)
{
    if (m_18)
        *m_18 = value;
    return sub_0c28f90();
}

// Integer parsers of the geometry counts (0x20 bytes: counters, description).
class Unk_JmGeoIntParser : public Unk_JmIntParser {
public:
    Unk_JmGeoIntParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : m_10(counts), m_18(desc) {}

    Unk_JmGeoCounts*  m_10;          // +0x10
    Unk_GeometryDesc* m_18;          // +0x18 [N m_pGeo]
};

// "NumSubMeshes" (vt_14f2ec0).
class Unk_Jm14f2ec0 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f2ec0(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : Unk_JmGeoIntParser(counts, desc) {}
    Unk_JmResult Int(int32_t value);   // 0xc2af50
};

// @func 0x00c2af50 sym=_ZN13Unk_Jm14f2ec03IntEi
// Allocates the sub-mesh descriptions and resets the sub-mesh counter.
Unk_JmResult Unk_Jm14f2ec0::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_08 == 0, "m_pGeo->m_numSubMeshes == 0", JSON_MESH_FILE, "Int", 0x3ce);
    RECON_ASSERT(m_18->m_10 == NULL, "m_pGeo->m_aSubMeshDesc == NULL", JSON_MESH_FILE, "Int", 0x3cf);
    if (value > 0) {
        m_18->m_08 = value;
        m_18->m_10 = NewSubMeshDescs(value);
    }
    m_10->m_00 = 0;
    return sub_0c28f90();
}

// "NumPrototypes", "NumInstances", "NumTextures", "NumMaterialInstances" (defined with their TU
// neighbours; declared here for the StaticGeoParser constructor).
class Unk_Jm14f3498 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f3498(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : Unk_JmGeoIntParser(counts, desc) {}
    Unk_JmResult Int(int32_t value);   // 0xc31670
};
class Unk_Jm14f36d8 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f36d8(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : Unk_JmGeoIntParser(counts, desc) {}
    Unk_JmResult Int(int32_t value);   // 0xc33a70
};
class Unk_Jm14f3958 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f3958(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : Unk_JmGeoIntParser(counts, desc) {}
    Unk_JmResult Int(int32_t value);   // 0xc36050
};
class Unk_Jm14f3ab0 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f3ab0(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : Unk_JmGeoIntParser(counts, desc) {}
    Unk_JmResult Int(int32_t value);   // 0xc36eb0
};

// "NumVertexStreams" of a sub-mesh (vt_14f31d8).
class Unk_Jm14f31d8 : public Unk_JmIntParser {
public:
    // render-49: allocated with operator new(0x18) by 0xc2b090 [V 0xc2c006], so no +0x18 field.
    explicit Unk_Jm14f31d8(Unk_GeoDescMesh* sub) : m_10(sub) {}
    Unk_JmResult Int(int32_t value);   // 0xc2f2c0

    Unk_GeoDescMesh* m_10;           // +0x10 [N m_pSubMesh]
};

// @func 0x00c2f2c0 sym=_ZN13Unk_Jm14f31d83IntEi
Unk_JmResult Unk_Jm14f31d8::Int(int32_t value)
{
    RECON_ASSERT(SubMeshNumVertexStreams(m_10) == 0, "m_pSubMesh->m_numVertexStreams == 0", JSON_MESH_FILE,
                 "Int", 0x3e5);
    RECON_ASSERT(SubMeshVertexStreams(m_10) == NULL, "m_pSubMesh->m_vertexStreams == NULL", JSON_MESH_FILE,
                 "Int", 0x3e6);
    if (value > 0) {
        Unk_GeoDescMesh* sub = m_10;
        SubMeshNumVertexStreams(sub) = value;
        SubMeshVertexStreams(sub) = new Unk_JmVertexStreamDesc[value]();
    }
    return sub_0c28f90();
}

// "NumInstanceVertexStreams" of a sub-mesh (vt_14f3200).
class Unk_Jm14f3200 : public Unk_JmIntParser {
public:
    // render-49: as built by 0xc2b090 [V 0xc2c046..0xc2c08a, operator new(0x28)].
    Unk_Jm14f3200(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc, Unk_GeoDescMesh* sub)
        : m_10(counts), m_18(desc), m_20(sub) {}
    Unk_JmResult Int(int32_t value);   // 0xc2f3c0

    Unk_JmGeoCounts*  m_10;          // +0x10 stored by the constructor, not read by Int
    Unk_GeometryDesc* m_18;          // +0x18 stored by the constructor, not read by Int
    Unk_GeoDescMesh*  m_20;          // +0x20 [N m_pSubMesh]
};

// @func 0x00c2f3c0 sym=_ZN13Unk_Jm14f32003IntEi
Unk_JmResult Unk_Jm14f3200::Int(int32_t value)
{
    RECON_ASSERT(SubMeshNumInstanceStreams(m_20) == 0, "m_pSubMesh->m_numInstanceStreams == 0",
                 JSON_MESH_FILE, "Int", 0x3fd);
    RECON_ASSERT(SubMeshInstanceStreams(m_20) == NULL, "m_pSubMesh->m_instanceStreams == NULL",
                 JSON_MESH_FILE, "Int", 0x3fe);
    if (value > 0) {
        Unk_GeoDescMesh* sub = m_20;
        SubMeshNumInstanceStreams(sub) = value;
        SubMeshInstanceStreams(sub) = new Unk_JmVertexStreamDesc[value]();
    }
    return sub_0c28f90();
}

// Boolean stored through a pointer (vt_14f3168, 0x20 bytes).
class Unk_JmBoolTarget : public Unk_JmParser {
public:
    // render-22: as built by 0xc2ea90 (default) and the constructors that allocate them.
    Unk_JmBoolTarget() : m_10(NULL), m_18(1) { m_08 = NULL; }
    Unk_JmBoolTarget(bool* target, int32_t store) : m_10(target), m_18(store) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2f130

    bool*   m_10;                    // +0x10 target
    int32_t m_18;                    // +0x18 zero: store the inverted value
};

// @func 0x00c2f130 sym=_ZN16Unk_JmBoolTarget6OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_JmBoolTarget::OnData(int type, const Unk_JsonValue*)
{
    if ((type | 1) != kJmFalse)   // Q14: kJmTrue/kJmFalse tested as one (or 1; cmp 9)
        return sub_0c28fd0("expected boolean");
    if (m_10) {
        bool value = (type == kJmTrue);
        if (!m_18)
            value = (type != kJmTrue);   // m_18 == 0 stores the negation
        *m_10 = value;
    }
    return sub_0c28f90();
}

// String parsers: the string is copied (sub_0bfdd60) and handed to vf_10.
class Unk_JmStringParser : public Unk_JmParser {
public:
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2f170
    virtual Unk_JmResult vf_10(char* name) = 0;
};

// @func 0x00c2f170 sym=_ZN18Unk_JmStringParser6OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_JmStringParser::OnData(int type, const Unk_JsonValue* value)
{
    if (type != kJmString)
        return sub_0c28fd0("expected string");
    RECON_ASSERT(value->vu.str.value, "value->vu.str.value", JSON_MESH_FILE, "OnData", 0x1d9);
    RECON_ASSERT(strlen(value->vu.str.value) < 1024, "strlen(value->vu.str.value) < 1024", JSON_MESH_FILE,
                 "OnData", 0x1da);
    char* name = sub_0bfdd60(value->vu.str.value, "", 0, "");
    RECON_ASSERT(name, "name", JSON_MESH_FILE, "OnData", 0x1dc);
    return vf_10(name);
}

// String stored through a pointer (vt_14f3188, 0x18 bytes).
class Unk_JmStringTarget : public Unk_JmStringParser {
public:
    explicit Unk_JmStringTarget(const char** target) : m_10(target) { m_08 = NULL; }
    Unk_JmResult vf_10(char* name);    // 0xc2f290

    const char** m_10;               // +0x10 target
};

// @func 0x00c2f290 sym=_ZN18Unk_JmStringTarget5vf_10EPc
Unk_JmResult Unk_JmStringTarget::vf_10(char* name)
{
    if (m_10)
        *m_10 = name;
    return sub_0c28f90();
}

// ---------------------------------------------------------------------------------------------
// Scalar array parsers
// ---------------------------------------------------------------------------------------------
class Unk_JmArrayParser : public Unk_JmParser {
public:
    Unk_JmArrayParser() : m_10(0), m_14(false) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2dac0
    virtual const char* ArrayBegin() = 0;                                                  // +0x10 [N]
    virtual const char* vf_18(int32_t count) = 0;                                          // array end
    virtual const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value) = 0;  // +0x20 [N]

    int32_t m_10;                    // +0x10 element index
    bool    m_14;                    // +0x14 inside the array
};

// @func 0x00c2dac0 sym=_ZN17Unk_JmArrayParser6OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_JmArrayParser::OnData(int type, const Unk_JsonValue* value)
{
    if (!m_14) {
        if (type != kJmArrayBegin)
            return sub_0c28fd0("Expected array '['");
        m_14 = true;
        m_10 = 0;
        return sub_0c29000(ArrayBegin(), sub_0c28fa0());
    }
    if (type == kJmArrayEnd) {
        m_14 = false;
        return sub_0c29000(vf_18(m_10), sub_0c28f90());
    }
    return sub_0c29000(ArrayElement(m_10++, type, value), sub_0c28fa0());
}

// Integer array into a new int16 table of m_size elements, values checked against [min, max].
// Template (INFERRED tag): vt_14f2f40 (tag 0) and vt_14f3008 (tag 1).
template <int kTag>
class Unk_JmIntArray : public Unk_JmArrayParser {
public:
    Unk_JmIntArray(int32_t& size, int32_t min, int32_t max) : m_size(size), m_pData(NULL), m_28(min), m_2c(max) {}
    const char* ArrayBegin();
    const char* vf_18(int32_t count);
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);

    int32_t& m_size;                 // +0x18 [N]
    int16_t* m_pData;                // +0x20 [N]
    int32_t  m_28;                   // +0x28 minimum
    int32_t  m_2c;                   // +0x2c maximum
};

template <int kTag>
const char* Unk_JmIntArray<kTag>::ArrayBegin()
{
    RECON_ASSERT(m_size >= 0, "m_size >= 0", JSON_MESH_FILE, "ArrayBegin", 0x5cc);
    m_pData = m_size > 0 ? new (16u) int16_t[m_size] : NULL;
    return NULL;
}

template <int kTag>
const char* Unk_JmIntArray<kTag>::vf_18(int32_t count)
{
    return m_size == count ? NULL : "Array size mismatch";
}

template <int kTag>
const char* Unk_JmIntArray<kTag>::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmInteger)
        return "Expected integer";
    RECON_ASSERT(m_pData, "m_pData", JSON_MESH_FILE, "ArrayElement", 0x5d5);
    if (m_size <= index)
        return "Too many elements in array";
    long long v = value->vu.integer_value;
    if (v < m_28 || v > m_2c)
        return "Integer value out of bounds";
    m_pData[index] = (int16_t)v;
    return NULL;
}

// @func 0x00c2db50 sym=_ZN14Unk_JmIntArrayILi0EE10ArrayBeginEv
// @func 0x00c2dbd0 sym=_ZN14Unk_JmIntArrayILi0EE5vf_18Ei
// @func 0x00c2dbf0 sym=_ZN14Unk_JmIntArrayILi0EE12ArrayElementEiiPK13Unk_JsonValue
template class Unk_JmIntArray<0>;
// @func 0x00c2e250 sym=_ZN14Unk_JmIntArrayILi1EE10ArrayBeginEv
// @func 0x00c2e2d0 sym=_ZN14Unk_JmIntArrayILi1EE5vf_18Ei
// @func 0x00c2e2f0 sym=_ZN14Unk_JmIntArrayILi1EE12ArrayElementEiiPK13Unk_JsonValue
template class Unk_JmIntArray<1>;

// Float array into a new table of m_size floats (vt_14f3040).
template <int kTag>
class Unk_JmFloatArray : public Unk_JmArrayParser {
public:
    explicit Unk_JmFloatArray(int32_t& size) : m_size(size), m_pData(NULL) {}
    const char* ArrayBegin();
    const char* vf_18(int32_t count);
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);

    int32_t& m_size;                 // +0x18 [N]
    float*   m_pData;                // +0x20 [N]
};

template <int kTag>
const char* Unk_JmFloatArray<kTag>::ArrayBegin()
{
    RECON_ASSERT(m_size >= 0, "m_size >= 0", JSON_MESH_FILE, "ArrayBegin", 0x5fa);
    m_pData = m_size > 0 ? new (16u) float[m_size] : NULL;
    return NULL;
}

template <int kTag>
const char* Unk_JmFloatArray<kTag>::vf_18(int32_t count)
{
    return m_size == count ? NULL : "Array size mismatch";
}

template <int kTag>
const char* Unk_JmFloatArray<kTag>::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmFloat)
        return "Expected float value";
    RECON_ASSERT(m_pData, "m_pData", JSON_MESH_FILE, "ArrayElement", 0x603);
    if (m_size <= index)
        return "Too many elements in array";
    m_pData[index] = (float)value->vu.float_value;
    return NULL;
}

// @func 0x00c2e3a0 sym=_ZN16Unk_JmFloatArrayILi0EE10ArrayBeginEv
// @func 0x00c2e420 sym=_ZN16Unk_JmFloatArrayILi0EE5vf_18Ei
// @func 0x00c2e440 sym=_ZN16Unk_JmFloatArrayILi0EE12ArrayElementEiiPK13Unk_JsonValue
template class Unk_JmFloatArray<0>;

// Integer list into a caller-provided uint16 buffer of m_20 entries (vt_14f2f98, 0x30 bytes).
class Unk_JmU16List : public Unk_JmArrayParser {
public:
    // render-49: m_18, m_20 and m_28 are not initialised [V 0xc2b41a..0xc2b453].
    Unk_JmU16List() {}
    const char* ArrayBegin();                                                  // 0xc2e190
    const char* vf_18(int32_t count);                                          // 0xc2e1a0
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc2e1b0

    uint16_t* m_18;                  // +0x18 buffer
    size_t    m_20;                  // +0x20 capacity
    int64_t   m_28;                  // +0x28 count
};

// @func 0x00c2e190 sym=_ZN13Unk_JmU16List10ArrayBeginEv
const char* Unk_JmU16List::ArrayBegin()
{
    m_28 = 0;
    return NULL;
}

// @func 0x00c2e1a0 sym=_ZN13Unk_JmU16List5vf_18Ei
const char* Unk_JmU16List::vf_18(int32_t count)
{
    m_28 = count;
    return NULL;
}

// @func 0x00c2e1b0 sym=_ZN13Unk_JmU16List12ArrayElementEiiPK13Unk_JsonValue
const char* Unk_JmU16List::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmInteger)
        return "Expected integer value";
    if ((size_t)(int64_t)index >= m_20)
        return "Too many values in list";
    long long v = value->vu.integer_value;
    // Original behaviour: the test is inverted, values below 0x10000 are rejected [V 0xc2e1c1].
    if (v < 0x10000)
        return "Integer value out of range";
    m_18[index] = (uint16_t)v;
    return NULL;
}

// Float list into a caller-provided buffer of m_20 entries (vt_14f2fd0, 0x30 bytes).
class Unk_JmFloatList : public Unk_JmArrayParser {
public:
    // render-49: m_18, m_20 and m_28 are not initialised [V 0xc2b42e..0xc2b470].
    Unk_JmFloatList() {}
    const char* ArrayBegin();                                                  // 0xc2e1f0
    const char* vf_18(int32_t count);                                          // 0xc2e200
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc2e210

    float*  m_18;                    // +0x18 buffer
    size_t  m_20;                    // +0x20 capacity
    int64_t m_28;                    // +0x28 count
};

// @func 0x00c2e1f0 sym=_ZN15Unk_JmFloatList10ArrayBeginEv
const char* Unk_JmFloatList::ArrayBegin()
{
    m_28 = 0;
    return NULL;
}

// @func 0x00c2e200 sym=_ZN15Unk_JmFloatList5vf_18Ei
const char* Unk_JmFloatList::vf_18(int32_t count)
{
    m_28 = count;
    return NULL;
}

// @func 0x00c2e210 sym=_ZN15Unk_JmFloatList12ArrayElementEiiPK13Unk_JsonValue
const char* Unk_JmFloatList::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmFloat)
        return "Expected float value";
    if ((size_t)(int64_t)index >= m_20)
        return "Too many elements in table";
    m_18[index] = (float)value->vu.float_value;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Vertex weights: [[joints...], [weights...], ...], two arrays per vertex (vt_14f2f78, 0x88 bytes)
// ---------------------------------------------------------------------------------------------
struct Unk_JmVertexWeights {         // 0x18 bytes
    int32_t   m_numWeights;          // +0x00 [N]
    uint16_t* m_08;                  // +0x08 joint indices [N m_indexes, 0xc30e70 assert text]
    float*    m_10;                  // +0x10 weights
};

class Unk_Jm14f2f78 : public Unk_JmParser {
public:
    // render-49: as built by 0xc2b090 [V 0xc2b408..0xc2b4bf]; m_80 is not initialised.
    explicit Unk_Jm14f2f78(Unk_GeoDescMesh* sub) : m_10(sub), m_78(0), m_7c(false) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2dca0
    const char*  OnReturn(Unk_JmParser* parser);                   // 0xc2de70
    void         Finalize(int32_t numTotalSkinningInfluences);      // 0xc30e70 [N]

    Unk_GeoDescMesh*     m_10;       // +0x10 [N m_pSubMesh]
    Unk_JmU16List        m_18;       // +0x18 joint list of one vertex
    Unk_JmFloatList      m_48;       // +0x48 weight list of one vertex
    int32_t              m_78;       // +0x78 [N m_index, 0xc30ec4] lists read (two per vertex)
    bool                 m_7c;       // +0x7c inside the outer array
    Unk_JmVertexWeights* m_80;       // +0x80 [N m_aVertexWeights]
};

// @func 0x00c2dca0 sym=_ZN13Unk_Jm14f2f786OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_Jm14f2f78::OnData(int type, const Unk_JsonValue*)
{
    if (m_7c) {
        if (type == kJmArrayBegin)
            return sub_0c28fc0((m_78 & 1) ? (Unk_JmParser*)&m_48 : (Unk_JmParser*)&m_18);
        if (type != kJmArrayEnd)
            return sub_0c28fd0("expected array element or ']'");
        m_7c = false;
        if (SubMeshNumVertexes(m_10) * 2 != m_78)
            return sub_0c28fd0("Weight table size mismatch");
        delete[] m_18.m_18;
        m_18.m_18 = NULL;
        m_18.m_20 = 0;
        delete[] m_48.m_18;
        m_48.m_18 = NULL;
        m_48.m_20 = 0;
        return sub_0c28f90();
    }
    if (type != kJmArrayBegin)
        return sub_0c28fd0("expected array '['");
    m_7c = true;
    m_78 = 0;
    RECON_ASSERT(SubMeshNumVertexes(m_10) > 0, "m_pSubMesh->m_numVertexes > 0", JSON_MESH_FILE, "OnData", 0x726);
    RECON_ASSERT(SubMeshNumJoints(m_10) > 0, "m_pSubMesh->m_numJoints > 0", JSON_MESH_FILE, "OnData", 0x727);
    m_80 = new (16u) Unk_JmVertexWeights[SubMeshNumVertexes(m_10)];
    m_18.m_20 = SubMeshNumJoints(m_10);
    m_18.m_18 = new (16u) uint16_t[SubMeshNumJoints(m_10)];
    m_48.m_20 = SubMeshNumJoints(m_10);
    m_48.m_18 = new (16u) float[SubMeshNumJoints(m_10)];
    return sub_0c28fa0();
}

// @func 0x00c2de70 sym=_ZN13Unk_Jm14f2f788OnReturnEP12Unk_JmParser
// Copies the list that just ended into the vertex's weight record.
const char* Unk_Jm14f2f78::OnReturn(Unk_JmParser* parser)
{
    if (parser == &m_18) {
        int32_t n = (int32_t)m_18.m_28;
        int32_t vtxIdx = m_78 / 2;
        auto& weights = m_80[vtxIdx];   // m_80 is read once for these two stores [V 0xc2e147]
        weights.m_numWeights = n;
        if (n == 0) {
            weights.m_08 = NULL;
        } else {
            m_80[vtxIdx].m_08 = new uint16_t[n];
            for (int32_t i = 0; i < n; i++)
                m_80[vtxIdx].m_08[i] = m_18.m_18[i];
        }
    } else if (parser == &m_48) {
        int32_t len = (int32_t)m_48.m_28;
        int32_t vtxIdx = m_78 / 2;
        RECON_ASSERT(m_80[vtxIdx].m_numWeights == len, "m_aVertexWeights[vtxIdx].m_numWeights == len",
                     JSON_MESH_FILE, "OnReturn", 0x760);
        if (len == 0) {
            m_80[vtxIdx].m_10 = NULL;
        } else {
            m_80[vtxIdx].m_10 = new float[len];
            for (int32_t i = 0; i < len; i++)
                m_80[vtxIdx].m_10[i] = m_48.m_18[i];
        }
    } else {
        RECON_ASSERT(false, "0", JSON_MESH_FILE, "OnReturn", 0x767);
    }
    m_78++;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Arrays of objects: m_pElementParser parses each element (template, INFERRED parameter)
// ---------------------------------------------------------------------------------------------
template <class TElem>
class Unk_JmObjArray : public Unk_JmParser {
public:
    explicit Unk_JmObjArray(TElem* element) : m_10(0), m_14(false), m_pElementParser(element) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);
    const char*  OnReturn(Unk_JmParser* parser);
    virtual const char* vf_10() = 0;                                                  // array begin
    virtual const char* vf_18(int32_t index, int type, const Unk_JsonValue* value) = 0;  // element begin
    virtual const char* ArrayElementEnd(int32_t index) = 0;                           // +0x20 [N]
    virtual const char* vf_28(int32_t count) = 0;                                     // array end

    int32_t m_10;                    // +0x10 element index
    bool    m_14;                    // +0x14 inside the array
    TElem*  m_pElementParser;        // +0x18 [N]
};

template <class TElem>
Unk_JmResult Unk_JmObjArray<TElem>::OnData(int type, const Unk_JsonValue* value)
{
    if (!m_14) {
        if (type != kJmArrayBegin)
            return sub_0c28fd0("Expected array '['");
        m_14 = true;
        m_10 = 0;
        return sub_0c29000(vf_10(), sub_0c28fa0());
    }
    if (type == kJmArrayEnd) {
        m_14 = false;
        return sub_0c29000(vf_28(m_10), sub_0c28f90());
    }
    return sub_0c29000(vf_18(m_10, type, value), sub_0c28fc0(m_pElementParser));
}

template <class TElem>
const char* Unk_JmObjArray<TElem>::OnReturn(Unk_JmParser* parser)
{
    RECON_ASSERT(parser == m_pElementParser, "parser == m_pElementParser", JSON_MESH_FILE, "OnReturn", 0x39b);
    return ArrayElementEnd(m_10++);
}

// ---------------------------------------------------------------------------------------------
// Wrinkle channels (vt_14f30b8 element, vt_14f3078 array)
// ---------------------------------------------------------------------------------------------
struct Unk_JmWrinkleChannel {        // 0x20 bytes
    const char* m_00;                // "WrinkleGeometryChannel"
    int32_t     m_08;                // "NumWrinkleVertexes"
    int16_t*    m_10;                // "WrinkleVertexes"
    float*      m_18;                // "WrinkleWeights"
};

class Unk_JmWrinkleParser : public StructParser {
public:
    Unk_JmWrinkleParser();                       // 0xc2e670
    const char* StructBegin();                   // 0xc2ea50
    const char* vf_30(const char* key, Unk_JmParser* parser);   // 0xc2ea60
    const char* StructEnd();                     // 0xc2ea70

    Unk_JmWrinkleChannel m_330;
    Unk_JmStringTarget   m_350;
    Unk_JmIntTarget      m_368;
    Unk_JmIntArray<0>    m_388;
    Unk_JmFloatArray<0>  m_3b8;
};                                   // 0x3e0 bytes

// @func 0x00c2e670 sym=_ZN19Unk_JmWrinkleParserC2Ev
Unk_JmWrinkleParser::Unk_JmWrinkleParser()
    : m_350(&m_330.m_00), m_368(&m_330.m_08), m_388(m_330.m_08, (int32_t)0x80000000, 0x7fffffff),
      m_3b8(m_330.m_08)
{
    const Unk_JmKeyDesc keys[] = {
        { "WrinkleGeometryChannel", &m_350 },
        { "NumWrinkleVertexes", &m_368 },
        { "WrinkleVertexes", &m_388 },
        { "WrinkleWeights", &m_3b8 },
    };
    SetKeys(keys, true);
}

// @func 0x00c2ea50 sym=_ZN19Unk_JmWrinkleParser11StructBeginEv
const char* Unk_JmWrinkleParser::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c2ea60 sym=_ZN19Unk_JmWrinkleParser5vf_30EPKcP12Unk_JmParser
const char* Unk_JmWrinkleParser::vf_30(const char*, Unk_JmParser*)
{
    return NULL;
}

// @func 0x00c2ea70 sym=_ZN19Unk_JmWrinkleParser9StructEndEv
const char* Unk_JmWrinkleParser::StructEnd()
{
    m_330.m_10 = m_388.m_pData;
    m_330.m_18 = m_3b8.m_pData;
    return NULL;
}

class Unk_Jm14f3078 : public Unk_JmObjArray<Unk_JmWrinkleParser> {
public:
    // Built by the sub-mesh parser constructor 0xc2b090; m_28 is not initialised [V 0xc2ba48..0xc2bb39].
    Unk_Jm14f3078(Unk_JmWrinkleParser* element, int32_t* count)
        : Unk_JmObjArray<Unk_JmWrinkleParser>(element), m_20(count) {}
    const char* vf_10();                                                       // 0xc2e5d0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc2e610
    const char* ArrayElementEnd(int32_t index);                                // 0xc2e620
    const char* vf_28(int32_t count);                                          // 0xc2e650

    int32_t*              m_20;      // +0x20 channel count
    Unk_JmWrinkleChannel* m_28;      // +0x28 channels
};

// @func 0x00c2e4d0 sym=_ZN14Unk_JmObjArrayI19Unk_JmWrinkleParserE6OnDataEiPK13Unk_JsonValue
// @func 0x00c2e570 sym=_ZN14Unk_JmObjArrayI19Unk_JmWrinkleParserE8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_JmWrinkleParser>;

// @func 0x00c2e5d0 sym=_ZN13Unk_Jm14f30785vf_10Ev
const char* Unk_Jm14f3078::vf_10()
{
    m_28 = new (16u) Unk_JmWrinkleChannel[*m_20];
    return NULL;
}

// @func 0x00c2e610 sym=_ZN13Unk_Jm14f30785vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3078::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c2e620 sym=_ZN13Unk_Jm14f307815ArrayElementEndEi
const char* Unk_Jm14f3078::ArrayElementEnd(int32_t index)
{
    if (*m_20 <= index)
        return "Too many wrinkle channels";
    m_28[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c2e650 sym=_ZN13Unk_Jm14f30785vf_28Ei
const char* Unk_Jm14f3078::vf_28(int32_t count)
{
    return *m_20 == count ? NULL : "Num wrinkle channels not corresponding";
}

// "ModFlags" of an instance sub-mesh (vt_14f3110, 0x440 bytes): eight flag bytes and the
// "kModFlagWind" bool (render-22).
class Unk_Jm14f3110 : public StructParser {
public:
    Unk_Jm14f3110();                 // 0xc2ea90 (DB name SetBoolParser, from the inlined helper's assert)
    const char* StructBegin();       // 0xc2f110

    // INFERRED: inline helper [N 'SetBoolParser', assert "count < kNumBoolValueParsers" line 0x8b7];
    // count is the key count.
    enum { kNumBoolValueParsers = 8 };
    void SetBoolParser(const char* name, bool* target, bool required)
    {
        size_t count = m_28;
        RECON_ASSERT(count < kNumBoolValueParsers, "count < kNumBoolValueParsers", JSON_MESH_FILE,
                     "SetBoolParser", 0x8b7);
        m_340[count].m_10 = target;
        m_340[count].m_18 = 1;
        AddKey(name, &m_340[count], required);
    }

    uint64_t         m_330;          // kModFlag... bytes 0..7
    bool             m_338;          // "kModFlagWind"
    Unk_JmBoolTarget m_340[kNumBoolValueParsers];
};
static_assert(sizeof(Unk_Jm14f3110) == 0x440, "Unk_Jm14f3110");

// @func 0x00c2ea90 sym=_ZN13Unk_Jm14f3110C2Ev
// Original bug kept: nine keys for eight boolean parsers.  The ninth call ("kModFlagWind") fails
// the assert and then writes past m_340 (into the next member of the 0xdd0-byte instance
// sub-mesh parser, and past the object's end for the next key's parser link).
// Byte 3 is "kModFlagNoCastShadow" and byte 4 "kModFlagNoOccludeRain" (key order differs).
Unk_Jm14f3110::Unk_Jm14f3110()
{
    m_28 = 0;
    bool* flags = (bool*)&m_330;
    SetBoolParser("kModFlagInvisible", &flags[0], true);
    SetBoolParser("kModFlagHasLightMap", &flags[1], true);
    SetBoolParser("kModFlagNoDrawMainView", &flags[2], true);
    SetBoolParser("kModFlagNoOccludeRain", &flags[4], true);
    SetBoolParser("kModFlagNoCastShadow", &flags[3], true);
    SetBoolParser("kModFlagNoReflect", &flags[5], true);
    SetBoolParser("kModFlagNoSunShadowRender", &flags[6], true);
    SetBoolParser("kModFlagRecomputeNormals", &flags[7], false);
    SetBoolParser("kModFlagWind", &m_338, false);
}

// @func 0x00c2f110 sym=_ZN13Unk_Jm14f311011StructBeginEv
const char* Unk_Jm14f3110::StructBegin()
{
    m_338 = false;
    m_330 = 0;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Vertex streams: { "Format": [[...8 attribute fields...], ...], "NumStreamElements": n,
//                   "Stream": [numbers...] }
// ---------------------------------------------------------------------------------------------

// One attribute of the "Format" list ("Not 8 elements"): [semantic, number format, surface
// format, 4 selectors, repeat] (vt_14f3300, 0x48 bytes).
class Unk_Jm14f3300 : public Unk_JmArrayParser {
public:
    const char* ArrayBegin();                                                  // 0xc30010
    const char* vf_18(int32_t count);                                          // 0xc30030
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc30110

    int32_t             m_18;        // semantic (sub_0c29010)
    int32_t             m_1c;        // number format (sub_0c283f0)
    int32_t             m_20;        // surface format index (sub_0c288e0)
    int32_t             m_24;        // component count (sub_0c288e0)
    int32_t             m_28;        // bit size (sub_0c288e0)
    int32_t             m_2c[4];     // selectors (sub_0c28a50)
    int32_t             m_3c;        // repeat
    Unk_JmFormatEntry   m_40;        // result
};

// @func 0x00c30010 sym=_ZN13Unk_Jm14f330010ArrayBeginEv
const char* Unk_Jm14f3300::ArrayBegin()
{
    m_24 = 0;
    *(uint32_t*)&m_40 = 0;
    return NULL;
}

// @func 0x00c30030 sym=_ZN13Unk_Jm14f33005vf_18Ei
const char* Unk_Jm14f3300::vf_18(int32_t count)
{
    if (count != 8)
        return "Not 8 elements";
    if (m_28 == 0 || (m_28 & 7) != 0)
        return "Bit size not a multiple of 8";
    m_40.m_00 = (uint8_t)m_18;
    m_40.m_01 = 0xff;
    m_40.m_02 = (int8_t)((uint32_t)m_28 >> 3);
    m_40.m_03 = (uint8_t)sub_0c28850(m_20, m_1c);   // inlined MakeFormat
    return NULL;
}

// @func 0x00c30110 sym=_ZN13Unk_Jm14f330012ArrayElementEiiPK13Unk_JsonValue
const char* Unk_Jm14f3300::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    switch (index) {
    case 0: {
        if (type != kJmString)
            return "Expected a string";
        bool found;
        m_18 = sub_0c29010(value->vu.str.value, &found);
        return found ? NULL : "Invalid attribute type";
    }
    case 1:
        if (type != kJmString)
            return "Expected a string";
        m_1c = sub_0c283f0(value->vu.str.value);
        return m_1c == 0xd ? "Invalid number format" : NULL;
    case 2:
        if (type != kJmString)
            return "Expected a string";
        return sub_0c288e0(&m_20, &m_24, &m_28, value->vu.str.value) ? NULL : "Surface format string misformed";
    case 3:
    case 4:
    case 5:
    case 6: {
        if (type != kJmString)
            return "Expected a string";
        int32_t sel = sub_0c28a50(value->vu.str.value);
        if (sel == 6)
            return "Invalid selector";
        m_2c[index - 3] = sel;
        return NULL;
    }
    case 7:
        if (type != kJmInteger)
            return "Expected an integer for repeat";
        m_3c = (int32_t)value->vu.integer_value;
        return NULL;
    default:
        return "Too many attribute definition elements";
    }
}

// "Format": the attribute list of one stream (vt_14f32c0, 0xa8 bytes).
class Unk_Jm14f32c0 : public Unk_JmObjArray<Unk_Jm14f3300> {
public:
    Unk_Jm14f32c0(Unk_Jm14f3300* element, Unk_JmVertexStreamDesc* stream)
        : Unk_JmObjArray<Unk_Jm14f3300>(element), m_a0(stream) {}
    const char* vf_10();                                                       // 0xc2ff10
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc2ff20
    const char* ArrayElementEnd(int32_t index);                                // 0xc2ff40
    const char* vf_28(int32_t count);                                          // 0xc2ff60

    int32_t                 m_20[16];    // component counts
    Unk_JmFormatEntry       m_60[16];
    Unk_JmVertexStreamDesc* m_a0;        // stream being described
};

// @func 0x00c2fe10 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3300E6OnDataEiPK13Unk_JsonValue
// @func 0x00c2feb0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3300E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3300>;

// @func 0x00c2ff10 sym=_ZN13Unk_Jm14f32c05vf_10Ev
const char* Unk_Jm14f32c0::vf_10()
{
    return NULL;
}

// @func 0x00c2ff20 sym=_ZN13Unk_Jm14f32c05vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f32c0::vf_18(int32_t index, int, const Unk_JsonValue*)
{
    return index < 16 ? NULL : "More than 16 formats";
}

// @func 0x00c2ff40 sym=_ZN13Unk_Jm14f32c015ArrayElementEndEi
const char* Unk_Jm14f32c0::ArrayElementEnd(int32_t index)
{
    m_20[index] = m_pElementParser->m_24;
    m_60[index] = m_pElementParser->m_40;
    return NULL;
}

// @func 0x00c2ff60 sym=_ZN13Unk_Jm14f32c05vf_28Ei
// Assigns the attribute offsets and stores the attribute table in the stream.
const char* Unk_Jm14f32c0::vf_28(int32_t count)
{
    int32_t offset = 0;
    for (int32_t i = 0; i < count; i++) {
        m_60[i].m_01 = (uint8_t)offset;
        offset += m_60[i].m_02;
    }
    Unk_JmVertexStreamDesc* stream = m_a0;
    stream->m_00 = (uint16_t)count;
    if (count > 0) {
        stream->m_08 = new Unk_JmFormatEntry[count];
        stream->m_02 = (uint16_t)offset;
        memcpy(stream->m_08, m_60, (size_t)count * sizeof(Unk_JmFormatEntry));
    } else {
        stream->m_08 = NULL;
        stream->m_02 = (uint16_t)offset;
    }
    return NULL;
}

// "Stream": the stream data as floats into a table of m_20 bytes (vt_14f3338, 0x28 bytes).
class Unk_Jm14f3338 : public Unk_JmArrayParser {
public:
    Unk_Jm14f3338() : m_18(NULL), m_20(0) {}
    const char* ArrayBegin();                                                  // 0xc30240
    const char* vf_18(int32_t count);                                          // 0xc302a0
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc302c0

    float* m_18;                     // +0x18 data
    size_t m_20;                     // +0x20 [N m_size] in bytes
};

// @func 0x00c30240 sym=_ZN13Unk_Jm14f333810ArrayBeginEv
const char* Unk_Jm14f3338::ArrayBegin()
{
    RECON_ASSERT(m_20 > 0, "m_size > 0", JSON_MESH_FILE, "ArrayBegin", 0x4e3);
    m_18 = (float*)operator new[](m_20, 16u);
    return NULL;
}

// @func 0x00c302a0 sym=_ZN13Unk_Jm14f33385vf_18Ei
const char* Unk_Jm14f3338::vf_18(int32_t count)
{
    return (size_t)(int64_t)count * sizeof(float) == m_20 ? NULL : "Size not set up properly";
}

// @func 0x00c302c0 sym=_ZN13Unk_Jm14f333812ArrayElementEiiPK13Unk_JsonValue
const char* Unk_Jm14f3338::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    float f;
    if (type == kJmInteger || type == kJmFloat)
        f = type == kJmInteger ? (float)value->vu.integer_value : (float)value->vu.float_value;
    else
        return "Strided stream elements must be integer or float";
    size_t at = (size_t)(int64_t)index * sizeof(float);
    if (at >= m_20)
        return "Too many elements in stream";
    *(float*)((char*)m_18 + at) = f;
    return NULL;
}

// One vertex stream (vt_14f3268, 0x490 bytes).
class Unk_JmStreamParser : public StructParser {
public:
    explicit Unk_JmStreamParser(int32_t* numVertexes);     // 0xc2f660
    const char* StructBegin();                             // 0xc2fca0
    const char* vf_30(const char* key, Unk_JmParser* parser);   // 0xc2fcc0
    const char* StructEnd();                               // 0xc2fd10

    Unk_JmVertexStreamDesc m_330;    // result
    int32_t                m_348;    // "NumStreamElements"
    int32_t*               m_350;    // vertex count of the sub-mesh (may be NULL)
    Unk_JmIntTarget        m_358;
    Unk_Jm14f32c0          m_378;
    Unk_Jm14f3300          m_420;
    Unk_Jm14f3338          m_468;
};

// @func 0x00c2f660 sym=_ZN18Unk_JmStreamParserC2EPi
Unk_JmStreamParser::Unk_JmStreamParser(int32_t* numVertexes)
    : m_350(numVertexes), m_358(&m_348), m_378(&m_420, &m_330)
{
    const Unk_JmKeyDesc keys[] = {
        { "Format", &m_378 },
        { "NumStreamElements", &m_358 },
        { "Stream", &m_468 },
    };
    SetKeys(keys, true);
    SetRequired("NumStreamElements", false);
}

// @func 0x00c2fca0 sym=_ZN18Unk_JmStreamParser11StructBeginEv
const char* Unk_JmStreamParser::StructBegin()
{
    memset(&m_330, 0, 0x1c);         // m_330 and m_348
    return NULL;
}

// @func 0x00c2fcc0 sym=_ZN18Unk_JmStreamParser5vf_30EPKcP12Unk_JmParser
// Sizes the "Stream" table before it is parsed.
const char* Unk_JmStreamParser::vf_30(const char*, Unk_JmParser* parser)
{
    if (parser != &m_468)
        return NULL;
    int64_t size;
    if (m_348 > 0) {
        size = (int64_t)m_348 * sizeof(float);
    } else {
        if (!m_350)
            return "Shouldn't happen";
        size = m_330.m_02 * (int64_t)*m_350;
    }
    m_468.m_20 = size;
    return NULL;
}

// @func 0x00c2fd10 sym=_ZN18Unk_JmStreamParser9StructEndEv
const char* Unk_JmStreamParser::StructEnd()
{
    m_330.m_10 = m_468.m_18;
    m_348 = (int32_t)(m_468.m_20 >> 2);
    if (!m_350) {
        m_330.m_04 = m_348 * sizeof(float);
        return NULL;
    }
    m_330.m_04 = m_330.m_02 * *m_350;
    if ((int64_t)m_348 * sizeof(float) == m_330.m_04)
        return NULL;
    static Unk_JmString256 s_error;   // 0x1aa0168
    s_error.m_buf[0] = 0;
    s_error.sub_0c30310("Got %d elements (size=%d), but stream is of size %d (%d vertexes @ %d bytes/vertex)",
                        m_348, (int64_t)m_348 * sizeof(float), m_330.m_04, *m_350, m_330.m_02);
    return s_error.m_buf;
}

// @func 0x00c2f4c0 sym=_ZN14Unk_JmObjArrayI18Unk_JmStreamParserE6OnDataEiPK13Unk_JsonValue
// @func 0x00c2f560 sym=_ZN14Unk_JmObjArrayI18Unk_JmStreamParserE8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_JmStreamParser>;

// "VertexStreams" of a sub-mesh (vt_14f3228, 0x4b8 bytes with the element parser at +0x28).
class Unk_Jm14f3228 : public Unk_JmObjArray<Unk_JmStreamParser> {
public:
    // render-49: as built by 0xc2b090 [V 0xc2c095..0xc2c0cd].
    Unk_Jm14f3228(Unk_GeoDescMesh* sub, int32_t* numVertexes)
        : Unk_JmObjArray<Unk_JmStreamParser>(&m_28), m_20(sub), m_28(numVertexes) {}
    const char* vf_10();                                                       // 0xc2f5c0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc2f5d0
    const char* ArrayElementEnd(int32_t index);                                // 0xc2f5f0
    const char* vf_28(int32_t count);                                          // 0xc2f640

    Unk_GeoDescMesh*   m_20;         // [N m_pSubMesh]
    Unk_JmStreamParser m_28;         // element parser
};

// @func 0x00c2f5c0 sym=_ZN13Unk_Jm14f32285vf_10Ev
const char* Unk_Jm14f3228::vf_10()
{
    return NULL;
}

// @func 0x00c2f5d0 sym=_ZN13Unk_Jm14f32285vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3228::vf_18(int32_t index, int, const Unk_JsonValue*)
{
    return index < SubMeshNumVertexStreams(m_20) ? NULL : "Too many vertex streams";
}

// @func 0x00c2f5f0 sym=_ZN13Unk_Jm14f322815ArrayElementEndEi
const char* Unk_Jm14f3228::ArrayElementEnd(int32_t index)
{
    if (SubMeshNumVertexStreams(m_20) <= index)
        return "Too many elements";
    Unk_JmVertexStreamDesc* d = &SubMeshVertexStreams(m_20)[index];
    const Unk_JmVertexStreamDesc& s = m_pElementParser->m_330;
    d->m_00 = s.m_00;
    d->m_02 = s.m_02;
    d->m_04 = s.m_04;
    d->m_08 = s.m_08;
    d->m_10 = s.m_10;
    return NULL;
}

// @func 0x00c2f640 sym=_ZN13Unk_Jm14f32285vf_28Ei
const char* Unk_Jm14f3228::vf_28(int32_t count)
{
    return SubMeshNumVertexStreams(m_20) == count ? NULL : "Num streams not compatible with submesh NumVertexStream";
}

// "InstanceVertexStreams" of a sub-mesh (vt_14f3370, 0x4b8 bytes with the element parser at +0x28).
class Unk_Jm14f3370 : public Unk_JmObjArray<Unk_JmStreamParser> {
public:
    // render-49: as built by 0xc2b090 [V 0xc2c0ec..0xc2c124]; the element parser also gets the
    // sub-mesh vertex count.
    Unk_Jm14f3370(Unk_GeoDescMesh* sub, int32_t* numVertexes)
        : Unk_JmObjArray<Unk_JmStreamParser>(&m_28), m_20(sub), m_28(numVertexes) {}
    const char* vf_10();                                                       // 0xc303d0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc303e0
    const char* ArrayElementEnd(int32_t index);                                // 0xc30400
    const char* vf_28(int32_t count);                                          // 0xc30450

    Unk_GeoDescMesh*   m_20;         // [N m_pSubMesh]
    Unk_JmStreamParser m_28;         // element parser
};

// @func 0x00c303d0 sym=_ZN13Unk_Jm14f33705vf_10Ev
const char* Unk_Jm14f3370::vf_10()
{
    return NULL;
}

// @func 0x00c303e0 sym=_ZN13Unk_Jm14f33705vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3370::vf_18(int32_t index, int, const Unk_JsonValue*)
{
    return index < SubMeshNumInstanceStreams(m_20) ? NULL : "Too many instance streams";
}

// @func 0x00c30400 sym=_ZN13Unk_Jm14f337015ArrayElementEndEi
const char* Unk_Jm14f3370::ArrayElementEnd(int32_t index)
{
    if (SubMeshNumInstanceStreams(m_20) <= index)
        return "Too many elements";
    Unk_JmVertexStreamDesc* d = &SubMeshInstanceStreams(m_20)[index];
    const Unk_JmVertexStreamDesc& s = m_pElementParser->m_330;
    d->m_00 = s.m_00;
    d->m_02 = s.m_02;
    d->m_04 = s.m_04;
    d->m_08 = s.m_08;
    d->m_10 = s.m_10;
    return NULL;
}

// @func 0x00c30450 sym=_ZN13Unk_Jm14f33705vf_28Ei
const char* Unk_Jm14f3370::vf_28(int32_t count)
{
    return SubMeshNumInstanceStreams(m_20) == count ? NULL : "Num instance streams not correct";
}

// ---------------------------------------------------------------------------------------------
// Adjacency info of a sub-mesh (m_adjInfo, sub-mesh +0x80; "AdjacencyInfoParser")
// ---------------------------------------------------------------------------------------------
struct Unk_JmAdjInfo {               // 0x28 bytes [V 0xc30480, 0xc30e30]
    int32_t m_00;
    int32_t m_04;
    void*   m_08;                    // "Adjacencies" (int16 table) [V 0xc30e30] (render-22)
    void*   m_10;                    // "Valences" (int16 table)
    void*   m_18;                    // "Offsets" (int16 table)
    void*   m_20;                    // "Mask" (int16 table)
};
// INFERRED: unk/render.h types +0x80 as `const Unk_GeoMeshSkinRef*` (render-3); this TU stores a
// 0x28-byte record there, accessed by offset until the two views are reconciled.
static inline Unk_JmAdjInfo*& SubMeshAdjInfo(Unk_GeoDescMesh* m) { return *(Unk_JmAdjInfo**)((char*)m + 0x80); }

// vt_14f33b0: allocates the adjacency record.
class Unk_Jm14f33b0 : public Unk_JmIntParser {
public:
    explicit Unk_Jm14f33b0(Unk_GeoDescMesh* sub) : m_10(sub) {}   // render-49 [V 0xc2c23d]
    Unk_JmResult Int(int32_t value);   // 0xc30470

    Unk_GeoDescMesh* m_10;           // [N m_pSubMesh]
};

// @func 0x00c30470 sym=_ZN13Unk_Jm14f33b03IntEi
Unk_JmResult Unk_Jm14f33b0::Int(int32_t value)
{
    if (value > 0) {
        Unk_JmAdjInfo* adj = new Unk_JmAdjInfo;
        SubMeshAdjInfo(m_10) = adj;
        adj->m_00 = value;
    }
    return sub_0c28f90();
}

// vt_14f33d8: second count of the adjacency record.
class Unk_Jm14f33d8 : public Unk_JmIntParser {
public:
    explicit Unk_Jm14f33d8(Unk_GeoDescMesh* sub) : m_10(sub) {}   // render-49 [V 0xc2c276]
    Unk_JmResult Int(int32_t value);   // 0xc304a0

    Unk_GeoDescMesh* m_10;           // [N m_pSubMesh]
};

// @func 0x00c304a0 sym=_ZN13Unk_Jm14f33d83IntEi
Unk_JmResult Unk_Jm14f33d8::Int(int32_t value)
{
    if (value > 0) {
        RECON_ASSERT(SubMeshAdjInfo(m_10) != NULL, "m_pSubMesh->m_adjInfo != NULL", JSON_MESH_FILE, "Int", 0x6c4);
        SubMeshAdjInfo(m_10)->m_04 = value;
    }
    return sub_0c28f90();
}

// "AdjacencyInfoParser" (vt_14f3400, 0x408 bytes; render-22).  Four integer tables, none required.
class Unk_Jm14f3400 : public StructParser {
public:
    explicit Unk_Jm14f3400(Unk_GeoDescMesh* sub);   // 0xc30510
    const char* StructBegin();       // 0xc30e20
    const char* StructEnd();         // 0xc30e30

    Unk_GeoDescMesh*  m_330;         // [N m_pSubMesh]
    uint8_t           m_338[14];     // UNRESOLVED: cleared by the constructor only
    Unk_JmIntArray<0> m_348;         // "Adjacencies", size m_adjInfo->m_04
    Unk_JmIntArray<0> m_378;         // "Valences", size m_adjInfo->m_00
    Unk_JmIntArray<0> m_3a8;         // "Offsets", size m_adjInfo->m_00
    Unk_JmIntArray<0> m_3d8;         // "Mask", size m_adjInfo->m_00
};
static_assert(sizeof(Unk_Jm14f3400) == 0x408, "Unk_Jm14f3400");

// @func 0x00c30510 sym=_ZN13Unk_Jm14f3400C2EP15Unk_GeoDescMesh
// Original: the table sizes are references into the sub-mesh's m_adjInfo record taken when the
// parser is constructed (m_adjInfo is read here, before any sub-mesh is parsed).
Unk_Jm14f3400::Unk_Jm14f3400(Unk_GeoDescMesh* sub)
    : m_330(sub),
      m_348(SubMeshAdjInfo(sub)->m_04, (int32_t)0x80000000, 0x7fffffff),
      m_378(SubMeshAdjInfo(sub)->m_00, (int32_t)0x80000000, 0x7fffffff),
      m_3a8(SubMeshAdjInfo(sub)->m_00, (int32_t)0x80000000, 0x7fffffff),
      m_3d8(SubMeshAdjInfo(sub)->m_00, (int32_t)0x80000000, 0x7fffffff)
{
    memset(m_338, 0, sizeof(m_338));
    const Unk_JmKeyDesc keys[] = {
        { "Adjacencies", &m_348 },
        { "Valences", &m_378 },
        { "Offsets", &m_3a8 },
        { "Mask", &m_3d8 },
    };
    SetKeys(keys, true);
    SetRequired("Adjacencies", false);
    SetRequired("Valences", false);
    SetRequired("Offsets", false);
    SetRequired("Mask", false);
    m_20 = "AdjacencyInfoParser";
}

// @func 0x00c30e20 sym=_ZN13Unk_Jm14f340011StructBeginEv
const char* Unk_Jm14f3400::StructBegin()
{
    return NULL;
}

// @func 0x00c30e30 sym=_ZN13Unk_Jm14f34009StructEndEv
const char* Unk_Jm14f3400::StructEnd()
{
    Unk_JmAdjInfo* adj = SubMeshAdjInfo(m_330);
    adj->m_08 = m_348.m_pData;
    adj->m_10 = m_378.m_pData;
    adj->m_18 = m_3a8.m_pData;
    adj->m_20 = m_3d8.m_pData;
    return NULL;
}

// @func 0x00c30e70 sym=_ZN13Unk_Jm14f2f788FinalizeEi
// render-49.  Converts the per-vertex "Weights" lists into the sub-mesh skinning record and frees
// them.  numTotalSkinningInfluences [N] is "TotalWeightCount"; when zero it is the sum of the vertex
// weight counts, and a zero sum leaves the sub-mesh without a skinning record.
void Unk_Jm14f2f78::Finalize(int32_t numTotalSkinningInfluences)
{
    RECON_ASSERT(SubMeshNumVertexes(m_10) > 0, "m_pSubMesh->m_numVertexes > 0", JSON_MESH_FILE, "Finalize", 0x76f);
    RECON_ASSERT(m_78 % 2 == 0, "m_index % 2 == 0", JSON_MESH_FILE, "Finalize", 0x770);
    if (numTotalSkinningInfluences == 0) {
        int32_t numVertexes = SubMeshNumVertexes(m_10);
        for (int32_t i = 0; i < numVertexes; i++)
            numTotalSkinningInfluences += m_80[i].m_numWeights;
        if (numTotalSkinningInfluences == 0) {
            SubMeshSkinning(m_10) = NULL;
            return;
        }
    }

    Unk_JmSkinning* skin = (Unk_JmSkinning*)sub_0c81090(sizeof(Unk_JmSkinning), 16);
    SubMeshSkinning(m_10) = skin;
    SubMeshSkinning(m_10)->m_08 = new (16u) int16_t[SubMeshNumVertexes(m_10)];
    SubMeshSkinning(m_10)->m_10 = new (16u) int16_t[SubMeshNumVertexes(m_10)];
    SubMeshSkinning(m_10)->m_18 = new (16u) int16_t[numTotalSkinningInfluences];
    skin = SubMeshSkinning(m_10);
    skin->m_20 = new (16u) float[numTotalSkinningInfluences];
    skin->m_04 = numTotalSkinningInfluences;

    int32_t baseOffset = 0;
    for (int32_t iVertex = 0; iVertex < SubMeshNumVertexes(m_10); iVertex++) {
        int32_t numWeights = m_80[iVertex].m_numWeights;
        RECON_ASSERT(baseOffset >= 0, "baseOffset >= 0", JSON_MESH_FILE, "Finalize", 0x792);
        RECON_ASSERT(baseOffset < 32768, "baseOffset < 32768", JSON_MESH_FILE, "Finalize", 0x793);
        SubMeshSkinning(m_10)->m_08[iVertex] = (int16_t)numWeights;
        SubMeshSkinning(m_10)->m_10[iVertex] = (int16_t)baseOffset;
        for (int32_t iInfluence = 0; iInfluence < numWeights; iInfluence++) {
            RECON_ASSERT(baseOffset + iInfluence >= 0, "baseOffset + iInfluence >= 0", JSON_MESH_FILE,
                         "Finalize", 0x79a);
            RECON_ASSERT(baseOffset + iInfluence < numTotalSkinningInfluences,
                         "baseOffset + iInfluence < numTotalSkinningInfluences", JSON_MESH_FILE, "Finalize", 0x79b);
            RECON_ASSERT(m_80[iVertex].m_08[iInfluence] <= 32768,
                         "m_aVertexWeights[iVertex].m_indexes[iInfluence] <= 32768", JSON_MESH_FILE, "Finalize",
                         0x79d);
            RECON_ASSERT(m_80[iVertex].m_08[iInfluence] < SubMeshNumJoints(m_10),
                         "m_aVertexWeights[iVertex].m_indexes[iInfluence] < m_pSubMesh->m_numJoints",
                         JSON_MESH_FILE, "Finalize", 0x79e);
            Unk_JmSkinning* s = SubMeshSkinning(m_10);
            s->m_18[baseOffset + iInfluence] = (int16_t)m_80[iVertex].m_08[iInfluence];
            s->m_20[baseOffset + iInfluence] = m_80[iVertex].m_10[iInfluence];
        }
        if (m_80[iVertex].m_08) {
            delete[] m_80[iVertex].m_08;
            m_80[iVertex].m_08 = NULL;
        }
        if (m_80[iVertex].m_10) {
            delete[] m_80[iVertex].m_10;
            m_80[iVertex].m_10 = NULL;
        }
        baseOffset += numWeights;
    }
    delete[] m_80;
    m_80 = NULL;
}

// ---------------------------------------------------------------------------------------------
// Sub-meshes
// ---------------------------------------------------------------------------------------------

// "SubMesh" [N 'SubMeshParser', vt_14f2ee8, 0x13f0 bytes].  Layout from the constructor 0xc2b090
// (render-49).  "Flags" and "Skinning" are plain StructParser members whose keys the constructor
// fills in; the other key parsers are allocated and never freed.
class Unk_JmSubMeshParser : public StructParser {
public:
    Unk_JmSubMeshParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc2b090
    const char* StructBegin();       // 0xc2d700
    const char* StructEnd();         // 0xc2d750

    Unk_JmGeoCounts*    m_330;
    Unk_GeometryDesc*   m_338;       // [N m_pGeo]
    Unk_GeoDescMesh     m_340;       // sub-mesh being parsed
    int32_t             m_3c8;       // "TotalWeightCount"
    int32_t             m_3cc;       // "NumWrinkleChannels" (not initialised by the constructor)
    Unk_JmIntArray<0>   m_3d0;       // "Indexes", NumIndexes entries in [0, 0xffff]
    Unk_Jm14f2f78       m_400;       // "Weights"
    StructParser        m_488;       // "Flags": six boolean keys
    StructParser        m_7b8;       // "Skinning": the four tables below
    Unk_JmIntArray<1>   m_ae8;       // "NumWeightTable", NumVertexes entries in [1, 0x7fff]
    Unk_JmIntArray<0>   m_b18;       // "InfluenceIndexes", NumVertexes entries in [0, 0xffff]
    Unk_JmIntArray<1>   m_b48;       // "JointIndexTable", TotalWeightCount entries in [0, 0x7fff]
    Unk_JmFloatArray<0> m_b78;       // "JointWeightTable", TotalWeightCount entries
    Unk_Jm14f3078       m_ba0;       // "WrinkleChannels"
    Unk_JmWrinkleParser m_bd0;       // its element parser
    Unk_Jm14f3110       m_fb0;       // "ModFlags"
};
static_assert(sizeof(Unk_JmSubMeshParser) == 0x13f0, "Unk_JmSubMeshParser");

// @func 0x00c2b090 sym=_ZN19Unk_JmSubMeshParserC2EP15Unk_JmGeoCountsP16Unk_GeometryDesc
// render-49.  Original behaviour kept: the "ModFlags" member's constructor (0xc2ea90) binds its
// ninth key past m_fb0.m_340, i.e. past the end of this object (m_fb0 is the last member).
// The "AdjacencyInfo" parser reads m_340's m_adjInfo while it is constructed (see 0xc30510).
Unk_JmSubMeshParser::Unk_JmSubMeshParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc)
    : m_330(counts), m_338(desc), m_3c8(0),
      m_3d0(SubMeshNumIndexes(&m_340), 0, 0xffff),
      m_400(&m_340),
      m_ae8(SubMeshNumVertexes(&m_340), 1, 0x7fff),
      m_b18(SubMeshNumVertexes(&m_340), 0, 0xffff),
      m_b48(m_3c8, 0, 0x7fff),
      m_b78(m_3c8),
      m_ba0(&m_bd0, &m_3cc)
{
    bool* flags = SubMeshFlagBytes(&m_340);
    const Unk_JmKeyDesc flagKeys[] = {
        { "kUsesNewSurfaceDesc", new Unk_JmBoolTarget(NULL, 1) },
        { "kSkipFromFlashLight", new Unk_JmBoolTarget(NULL, 1) },
        { "kHasMotionBlurData", new Unk_JmBoolTarget(&flags[0], 1) },
        { "kWillCrashMlaa", new Unk_JmBoolTarget(NULL, 1) },
        { "kFullscreenSunlight", new Unk_JmBoolTarget(NULL, 1) },
        { "kHasSpuWind", new Unk_JmBoolTarget(&flags[1], 1) },
    };
    m_488.SetKeys(flagKeys, true);

    const Unk_JmKeyDesc skinningKeys[] = {
        { "NumWeightTable", &m_ae8 },
        { "InfluenceIndexes", &m_b18 },
        { "JointIndexTable", &m_b48 },
        { "JointWeightTable", &m_b78 },
    };
    m_7b8.SetKeys(skinningKeys, true);

    Unk_GeoDescMesh* sub = &m_340;
    const Unk_JmKeyDesc keys[] = {
        { "Name", new Unk_JmStringTarget(&sub->m_08) },
        { "Flags", &m_488 },
        { "ModFlags", &m_fb0 },
        { "NumVertexes", new Unk_JmIntTarget(&SubMeshNumVertexes(sub)) },
        { "NumIndexes", new Unk_JmIntTarget(&SubMeshNumIndexes(sub)) },
        { "NumVertexStreams", new Unk_Jm14f31d8(sub) },
        { "NumInstanceVertexStreams", new Unk_Jm14f3200(counts, desc, sub) },
        { "VertexStreams", new Unk_Jm14f3228(sub, &SubMeshNumVertexes(sub)) },
        { "InstanceVertexStreams", new Unk_Jm14f3370(sub, &SubMeshNumVertexes(sub)) },
        { "Indexes", &m_3d0 },
        { "MaterialInstance", new Unk_JmStringTarget(&sub->m_48) },
        { "NumJoints", new Unk_JmIntTarget(&SubMeshNumJoints(sub)) },
        { "TotalWeightCount", new Unk_JmIntTarget(&m_3c8) },
        { "Weights", &m_400 },
        { "Skinning", &m_7b8 },
        { "NumAdjacencyVertices", new Unk_Jm14f33b0(sub) },
        { "NumAdjacencies", new Unk_Jm14f33d8(sub) },
        { "AdjacencyInfo", new Unk_Jm14f3400(sub) },
        { "NumWrinkleChannels", new Unk_JmIntTarget(&m_3cc) },
        { "WrinkleChannels", &m_ba0 },
    };
    SetKeys(keys, true);
    SetRequired("NumInstanceVertexStreams", false);
    SetRequired("InstanceVertexStreams", false);
    SetRequired("TotalWeightCount", false);
    SetRequired("NumJoints", false);
    SetRequired("Weights", false);
    SetRequired("Skinning", false);
    SetRequired("NumAdjacencyVertices", false);
    SetRequired("NumAdjacencies", false);
    SetRequired("AdjacencyInfo", false);
    SetRequired("NumWrinkleChannels", false);
    SetRequired("WrinkleChannels", false);
    m_20 = "SubMeshParser";
}

// @func 0x00c2d700 sym=_ZN19Unk_JmSubMeshParser11StructBeginEv
const char* Unk_JmSubMeshParser::StructBegin()
{
    memset(&m_340, 0, 0x90);         // m_340, m_3c8, m_3cc
    return m_330->m_00 < m_338->m_08 ? NULL : "Too many sub meshes";
}

// @func 0x00c2d750 sym=_ZN19Unk_JmSubMeshParser9StructEndEv
// render-49.  Builds the skinning record from "Weights" (preferred) or "Skinning", the wrinkle
// record, copies the index table and mod flags, and stores the sub-mesh in the next slot.
// Original behaviour: the slot index is not checked here (StructBegin did it).
const char* Unk_JmSubMeshParser::StructEnd()
{
    if (IsVisited("Weights")) {
        m_400.Finalize(m_3c8);
    } else if (IsVisited("Skinning")) {
        Unk_JmSkinning* skin = (Unk_JmSkinning*)sub_0c81090(sizeof(Unk_JmSkinning), 16);
        SubMeshSkinning(&m_340) = skin;
        skin->m_08 = m_ae8.m_pData;
        skin->m_10 = m_b18.m_pData;
        skin->m_18 = m_b48.m_pData;
        skin->m_20 = m_b78.m_pData;
        skin->m_04 = m_3c8;
    }
    int32_t numWrinkleChannels = m_3cc;
    if (numWrinkleChannels > 0) {
        Unk_JmWrinkleInfo* wrinkle = new Unk_JmWrinkleInfo;
        SubMeshWrinkle(&m_340) = wrinkle;
        wrinkle->m_00 = 1;
        wrinkle->m_04 = numWrinkleChannels;
        wrinkle->m_08 = m_ba0.m_28;
    }
    SubMeshIndexes(&m_340) = m_3d0.m_pData;
    SubMeshModFlagWind(&m_340) = m_fb0.m_338;
    SubMeshModFlags(&m_340) = m_fb0.m_330;
    m_338->m_10[m_330->m_00] = m_340;
    m_330->m_00++;
    return NULL;
}

// @func 0x00c31530 sym=_ZN14Unk_JmObjArrayI19Unk_JmSubMeshParserE6OnDataEiPK13Unk_JsonValue
// @func 0x00c315d0 sym=_ZN14Unk_JmObjArrayI19Unk_JmSubMeshParserE8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_JmSubMeshParser>;

// "SubMeshes" (vt_14f3458, 0x1410 bytes with the embedded element parser at +0x20).
class Unk_Jm14f3458 : public Unk_JmObjArray<Unk_JmSubMeshParser> {
public:
    Unk_Jm14f3458(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc)
        : Unk_JmObjArray<Unk_JmSubMeshParser>(&m_20), m_20(counts, desc) {}
    const char* vf_10();                                                       // 0xc31630
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc31640
    const char* ArrayElementEnd(int32_t index);                                // 0xc31650
    const char* vf_28(int32_t count);                                          // 0xc31660

    Unk_JmSubMeshParser m_20;
};

// @func 0x00c31630 sym=_ZN13Unk_Jm14f34585vf_10Ev
const char* Unk_Jm14f3458::vf_10()
{
    return NULL;
}

// @func 0x00c31640 sym=_ZN13Unk_Jm14f34585vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3458::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c31650 sym=_ZN13Unk_Jm14f345815ArrayElementEndEi
const char* Unk_Jm14f3458::ArrayElementEnd(int32_t)
{
    return NULL;
}

// @func 0x00c31660 sym=_ZN13Unk_Jm14f34585vf_28Ei
const char* Unk_Jm14f3458::vf_28(int32_t)
{
    return NULL;
}

// @func 0x00c31670 sym=_ZN13Unk_Jm14f34983IntEi
// "NumPrototypes": allocates the prototype descriptions and resets the prototype counter.
Unk_JmResult Unk_Jm14f3498::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_18 == 0, "m_pGeo->m_numPrototypes == 0", JSON_MESH_FILE, "Int", 0x976);
    RECON_ASSERT(m_18->m_20 == NULL, "m_pGeo->m_apPrototypeDesc == NULL", JSON_MESH_FILE, "Int", 0x977);
    if (value > 0) {
        Unk_GeometryDesc* geo = m_18;
        geo->m_18 = value;
        geo->m_20 = new Unk_GeoDescGeom*[value];
        for (int32_t i = 0; i < value; i++)
            m_18->m_20[i] = new Unk_GeoDescGeom;
    }
    m_10->m_04 = 0;
    return sub_0c28f90();
}

// ---------------------------------------------------------------------------------------------
// Prototypes (render-22): "Prototype": { "Name", "Flags", "NumSubMeshes", "SubMeshes",
// "NumWrinkleMapBindings", "WrinkleMapBindings", "NumWrinkleSets", "WrinkleSets",
// "NumWrinkleSetBindings", "WrinkleSetBindings" }
// ---------------------------------------------------------------------------------------------

// The prototype record as this TU writes it: a file-local view of Unk_GeoDescGeom (0x78 bytes;
// only the offsets this TU touches are named) [V 0xc32820, 0xc327c0].
struct Unk_JmWrinkleBinding {        // 0x10 bytes, element of "WrinkleMapBindings" / "WrinkleSetBindings"
    const char* m_00;                // "WrinkleGeometryChannel"
    const char* m_08;                // "WrinkleInfluenceDriver"
};
struct Unk_JmWrinkleSet {            // 0x38 bytes, element of "WrinkleSets" [V 0xc32cf0]
    int32_t     m_00;                // "Xmin"
    int32_t     m_04;                // "Ymin"
    int32_t     m_08;                // "Xmax"
    int32_t     m_0c;                // "Ymax"
    int32_t     m_10;                // "Xoffset"
    int32_t     m_14;                // "Yoffset"
    int32_t     m_18;                // "Page"
    int32_t     m_1c;                // "BitMax0"
    int32_t     m_20;                // "BitMax1"
    int32_t     m_24;                // "BitMax2"
    int32_t     m_28;                // "Negative"
    uint8_t     pad_2c[4];
    const char* m_30;                // "WrinkleSetName"
};
struct Unk_JmProtoRec {              // INFERRED: file-local view of Unk_GeoDescGeom
    uint32_t              m_00;
    int32_t               m_04;      // "NumSubMeshes"
    int32_t               m_08;      // "NumWrinkleMapBindings"
    uint8_t               pad_0c[4];
    const char*           m_10;      // "Name"
    Unk_GeoNameRef*       m_18;      // "SubMeshes"
    bool*                 m_20;      // "Flags": 15 bytes, allocated by StructEnd
    Unk_JmWrinkleBinding* m_28;      // "WrinkleMapBindings"
    uint8_t               pad_30[0x20];
    int32_t               m_50;      // "NumWrinkleSets"
    int32_t               m_54;      // "NumWrinkleSetBindings"
    uint8_t               pad_58[0x10];
    Unk_JmWrinkleSet*     m_68;      // "WrinkleSets"
    Unk_JmWrinkleBinding* m_70;      // "WrinkleSetBindings"
};
static_assert(sizeof(Unk_JmProtoRec) == 0x78, "Unk_JmProtoRec");

// One wrinkle binding (vt_14f3558, 0x370 bytes).  The constructor is inline [V 0xc31790].
class Unk_Jm14f3558 : public StructParser {
public:
    Unk_Jm14f3558() : m_340(&m_330.m_00), m_358(&m_330.m_08)
    {
        const Unk_JmKeyDesc keys[] = {
            { "WrinkleGeometryChannel", &m_340 },
            { "WrinkleInfluenceDriver", &m_358 },
        };
        SetKeys(keys, true);
    }
    const char* StructBegin();                                   // 0xc32b00
    const char* vf_30(const char* key, Unk_JmParser* parser);    // 0xc32b10
    const char* StructEnd();                                     // 0xc32b20

    Unk_JmWrinkleBinding m_330;
    Unk_JmStringTarget   m_340;
    Unk_JmStringTarget   m_358;
};

// @func 0x00c32b00 sym=_ZN13Unk_Jm14f355811StructBeginEv
const char* Unk_Jm14f3558::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c32b10 sym=_ZN13Unk_Jm14f35585vf_30EPKcP12Unk_JmParser
const char* Unk_Jm14f3558::vf_30(const char*, Unk_JmParser*)
{
    return NULL;
}

// @func 0x00c32b20 sym=_ZN13Unk_Jm14f35589StructEndEv
const char* Unk_Jm14f3558::StructEnd()
{
    return NULL;
}

// "WrinkleMapBindings" / "WrinkleSetBindings" (vt_14f3518, 0x3a0 bytes, element embedded).
class Unk_Jm14f3518 : public Unk_JmObjArray<Unk_Jm14f3558> {
public:
    explicit Unk_Jm14f3518(int32_t* count) : Unk_JmObjArray<Unk_Jm14f3558>(&m_20), m_390(count), m_398(NULL) {}
    const char* vf_10();                                                       // 0xc32a50
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc32a90
    const char* ArrayElementEnd(int32_t index);                                // 0xc32aa0
    const char* vf_28(int32_t count);                                          // 0xc32ae0

    Unk_Jm14f3558         m_20;
    int32_t*              m_390;     // binding count
    Unk_JmWrinkleBinding* m_398;     // bindings
};
static_assert(sizeof(Unk_Jm14f3518) == 0x3a0, "Unk_Jm14f3518");

// @func 0x00c32950 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3558E6OnDataEiPK13Unk_JsonValue
// @func 0x00c329f0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3558E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3558>;

// @func 0x00c32a50 sym=_ZN13Unk_Jm14f35185vf_10Ev
const char* Unk_Jm14f3518::vf_10()
{
    m_398 = new (16u) Unk_JmWrinkleBinding[*m_390];
    return NULL;
}

// @func 0x00c32a90 sym=_ZN13Unk_Jm14f35185vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3518::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c32aa0 sym=_ZN13Unk_Jm14f351815ArrayElementEndEi
const char* Unk_Jm14f3518::ArrayElementEnd(int32_t index)
{
    if (*m_390 <= index)
        return "Too many elements";
    m_398[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c32ae0 sym=_ZN13Unk_Jm14f35185vf_28Ei
const char* Unk_Jm14f3518::vf_28(int32_t count)
{
    return *m_390 == count ? NULL : "Num wrinkle map bindings not corresponding";
}

// One wrinkle set (vt_14f35f0, 0x4e0 bytes).
class Unk_Jm14f35f0 : public StructParser {
public:
    Unk_Jm14f35f0();                                             // 0xc32cf0
    const char* StructBegin();                                   // 0xc333c0
    const char* vf_30(const char* key, Unk_JmParser* parser);    // 0xc333e0
    const char* StructEnd();                                     // 0xc333f0

    Unk_JmWrinkleSet   m_330;
    Unk_JmStringTarget m_368;
    Unk_JmIntTarget    m_380[11];
};
static_assert(sizeof(Unk_Jm14f35f0) == 0x4e0, "Unk_Jm14f35f0");

// @func 0x00c32cf0 sym=_ZN13Unk_Jm14f35f0C2Ev
// Original bug kept: the eleven integer keys are added one by one, then SetKeys restarts the key
// list with "WrinkleSetName", so entry 0 is overwritten and the count becomes 1.  Only
// "WrinkleSetName" is reachable; the integer keys of a wrinkle set fail with an unknown key.
Unk_Jm14f35f0::Unk_Jm14f35f0()
    : m_368(&m_330.m_30),
      m_380{ Unk_JmIntTarget(&m_330.m_00), Unk_JmIntTarget(&m_330.m_04), Unk_JmIntTarget(&m_330.m_08),
             Unk_JmIntTarget(&m_330.m_0c), Unk_JmIntTarget(&m_330.m_10), Unk_JmIntTarget(&m_330.m_14),
             Unk_JmIntTarget(&m_330.m_18), Unk_JmIntTarget(&m_330.m_1c), Unk_JmIntTarget(&m_330.m_20),
             Unk_JmIntTarget(&m_330.m_24), Unk_JmIntTarget(&m_330.m_28) }
{
    AddKey("Xmin", &m_380[0], true);
    AddKey("Ymin", &m_380[1], true);
    AddKey("Xmax", &m_380[2], true);
    AddKey("Ymax", &m_380[3], true);
    AddKey("Xoffset", &m_380[4], true);
    AddKey("Yoffset", &m_380[5], true);
    AddKey("Page", &m_380[6], true);
    AddKey("BitMax0", &m_380[7], true);
    AddKey("BitMax1", &m_380[8], true);
    AddKey("BitMax2", &m_380[9], true);
    AddKey("Negative", &m_380[10], true);
    const Unk_JmKeyDesc keys[] = {
        { "WrinkleSetName", &m_368 },
    };
    SetKeys(keys, true);
}

// @func 0x00c333c0 sym=_ZN13Unk_Jm14f35f011StructBeginEv
const char* Unk_Jm14f35f0::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c333e0 sym=_ZN13Unk_Jm14f35f05vf_30EPKcP12Unk_JmParser
const char* Unk_Jm14f35f0::vf_30(const char*, Unk_JmParser*)
{
    return NULL;
}

// @func 0x00c333f0 sym=_ZN13Unk_Jm14f35f09StructEndEv
const char* Unk_Jm14f35f0::StructEnd()
{
    return NULL;
}

// "WrinkleSets" (vt_14f35b0, 0x510 bytes, element embedded).
class Unk_Jm14f35b0 : public Unk_JmObjArray<Unk_Jm14f35f0> {
public:
    explicit Unk_Jm14f35b0(int32_t* count) : Unk_JmObjArray<Unk_Jm14f35f0>(&m_20), m_500(count), m_508(NULL) {}
    const char* vf_10();                                                       // 0xc32c30
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc32c70
    const char* ArrayElementEnd(int32_t index);                                // 0xc32c80
    const char* vf_28(int32_t count);                                          // 0xc32cd0

    Unk_Jm14f35f0     m_20;
    int32_t*          m_500;         // set count
    Unk_JmWrinkleSet* m_508;         // sets
};
static_assert(sizeof(Unk_Jm14f35b0) == 0x510, "Unk_Jm14f35b0");

// @func 0x00c32b30 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f35f0E6OnDataEiPK13Unk_JsonValue
// @func 0x00c32bd0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f35f0E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f35f0>;

// @func 0x00c32c30 sym=_ZN13Unk_Jm14f35b05vf_10Ev
const char* Unk_Jm14f35b0::vf_10()
{
    m_508 = new (16u) Unk_JmWrinkleSet[*m_500];
    return NULL;
}

// @func 0x00c32c70 sym=_ZN13Unk_Jm14f35b05vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f35b0::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c32c80 sym=_ZN13Unk_Jm14f35b015ArrayElementEndEi
const char* Unk_Jm14f35b0::ArrayElementEnd(int32_t index)
{
    if (*m_500 <= index)
        return "Too many elements";
    m_508[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c32cd0 sym=_ZN13Unk_Jm14f35b05vf_28Ei
const char* Unk_Jm14f35b0::vf_28(int32_t count)
{
    return *m_500 == count ? NULL : "Num wrinkle sets not corresponding";
}

// Prototype "Flags" (vt_14f3648, 0x330 bytes): 14 booleans, all required.
class Unk_Jm14f3648 : public StructParser {
public:
    explicit Unk_Jm14f3648(bool* flags);   // 0xc33400
};

// @func 0x00c33400 sym=_ZN13Unk_Jm14f3648C2EPb
// The boolean parsers are allocated here and never freed.
Unk_Jm14f3648::Unk_Jm14f3648(bool* flags)
{
    const Unk_JmKeyDesc keys[] = {
        { "kModelHasSkinningData", new Unk_JmBoolTarget(&flags[0], 1) },
        { "kModelHasFadeDist", new Unk_JmBoolTarget(&flags[1], 1) },
        { "kCastsShadows", new Unk_JmBoolTarget(&flags[2], 1) },
        { "kHasWrinkleMaps", new Unk_JmBoolTarget(&flags[3], 1) },
        { "kHasBlendShapes", new Unk_JmBoolTarget(&flags[4], 1) },
        { "kIsInteractive", new Unk_JmBoolTarget(&flags[5], 1) },
        { "kCastsLocalShadows", new Unk_JmBoolTarget(&flags[6], 1) },
        { "kReflects", new Unk_JmBoolTarget(&flags[7], 1) },
        { "kModelIsForeground", new Unk_JmBoolTarget(&flags[8], 1) },
        { "kShadowBlocker", new Unk_JmBoolTarget(&flags[9], 1) },
        { "kOccludesRain", new Unk_JmBoolTarget(&flags[10], 1) },
        { "kSplitScreenExcluded", new Unk_JmBoolTarget(&flags[11], 1) },
        { "kSplitScreenOnly", new Unk_JmBoolTarget(&flags[12], 1) },
        { "kModelHasFadeInDist", new Unk_JmBoolTarget(&flags[13], 1) },
    };
    SetKeys(keys, true);
}

// Prototype "SubMeshes": the sub-mesh names (vt_14f36a0, 0x28 bytes).
class Unk_Jm14f36a0 : public Unk_JmArrayParser {
public:
    Unk_Jm14f36a0(Unk_JmProtoRec* proto, Unk_GeometryDesc* desc) : m_18(proto), m_20(desc) {}
    const char* ArrayBegin();                                                  // 0xc339b0
    const char* vf_18(int32_t count);                                          // 0xc339f0
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc33a10

    Unk_JmProtoRec*   m_18;
    Unk_GeometryDesc* m_20;          // UNRESOLVED: stored, not read by the three slots
};

// @func 0x00c339b0 sym=_ZN13Unk_Jm14f36a010ArrayBeginEv
const char* Unk_Jm14f36a0::ArrayBegin()
{
    Unk_JmProtoRec* proto = m_18;
    proto->m_18 = proto->m_04 > 0 ? new Unk_GeoNameRef[proto->m_04] : NULL;
    return NULL;
}

// @func 0x00c339f0 sym=_ZN13Unk_Jm14f36a05vf_18Ei
const char* Unk_Jm14f36a0::vf_18(int32_t count)
{
    return m_18->m_04 == count ? NULL : "Num sub meshes not corresponding";
}

// @func 0x00c33a10 sym=_ZN13Unk_Jm14f36a012ArrayElementEiiPK13Unk_JsonValue
// No bounds check on index (original).
const char* Unk_Jm14f36a0::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmString)
        return "Expected string value";
    const char* name = sub_0bfdd60(value->vu.str.value, "", 0, "");
    Unk_GeoNameRef* ref = &m_18->m_18[index];
    ref->m_00 = name;
    ref->m_08 = -1;
    return NULL;
}

// "Prototype" (vt_14f34c0, 0x1028 bytes).
class Unk_Jm_c31790 : public StructParser {
public:
    Unk_Jm_c31790(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc31790
    const char* StructBegin();       // 0xc327c0
    const char* StructEnd();         // 0xc32820 [N]

    Unk_JmGeoCounts*  m_330;         // [N m_pState]
    Unk_GeometryDesc* m_338;         // [N m_pGeo]
    Unk_Jm14f3518     m_340;         // "WrinkleMapBindings"
    Unk_Jm14f35b0     m_6e0;         // "WrinkleSets"
    Unk_Jm14f3518     m_bf0;         // "WrinkleSetBindings"
    Unk_JmProtoRec    m_f90;         // prototype being parsed
    bool              m_1008[15];    // "Flags"
    int32_t           m_1018;        // "NumWrinkleMapBindings"
    int32_t           m_101c;        // "NumWrinkleSets"
    int32_t           m_1020;        // "NumWrinkleSetBindings"
};
static_assert(sizeof(Unk_Jm_c31790) == 0x1028, "Unk_Jm_c31790");

// @func 0x00c31790 sym=_ZN13Unk_Jm_c31790C2EP15Unk_JmGeoCountsP16Unk_GeometryDesc
// The child parsers without a member are allocated here and never freed.
Unk_Jm_c31790::Unk_Jm_c31790(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc)
    : m_330(counts), m_338(desc), m_340(&m_1018), m_6e0(&m_101c), m_bf0(&m_1020)
{
    const Unk_JmKeyDesc keys[] = {
        { "Name", new Unk_JmStringTarget(&m_f90.m_10) },
        { "Flags", new Unk_Jm14f3648(m_1008) },
        { "NumSubMeshes", new Unk_JmIntTarget(&m_f90.m_04) },
        { "SubMeshes", new Unk_Jm14f36a0(&m_f90, desc) },
        { "NumWrinkleMapBindings", new Unk_JmIntTarget(&m_1018) },
        { "WrinkleMapBindings", &m_340 },
        { "NumWrinkleSets", new Unk_JmIntTarget(&m_101c) },
        { "WrinkleSets", &m_6e0 },
        { "NumWrinkleSetBindings", new Unk_JmIntTarget(&m_1020) },
        { "WrinkleSetBindings", &m_bf0 },
    };
    SetKeys(keys, false);
    SetRequired("Name", true);
    SetRequired("NumSubMeshes", true);
    m_20 = "PrototypeParser";
}

// @func 0x00c327c0 sym=_ZN13Unk_Jm_c3179011StructBeginEv
// Default flags: kCastsShadows and kCastsLocalShadows.
const char* Unk_Jm_c31790::StructBegin()
{
    // Q14: counters cleared before the memset, m_1020 first (the original store order).
    m_1020 = 0;
    m_1018 = 0;
    m_101c = 0;
    memset(&m_f90, 0, sizeof(m_f90) + sizeof(m_1008));
    m_1008[2] = true;
    m_1008[6] = true;
    return NULL;
}

// @func 0x00c32820 sym=_ZN13Unk_Jm_c317909StructEndEv
const char* Unk_Jm_c31790::StructEnd()
{
    RECON_ASSERT(m_330->m_04 < m_338->m_18, "m_pState->m_currPrototype < m_pGeo->m_numPrototypes",
                 JSON_MESH_FILE, "StructEnd", 0x9fb);
    m_f90.m_20 = (bool*)operator new(sizeof(m_1008));
    memcpy(m_f90.m_20, m_1008, sizeof(m_1008));
    m_f90.m_50 = m_101c;
    m_f90.m_68 = m_6e0.m_508;
    m_f90.m_54 = m_1020;
    m_f90.m_70 = m_bf0.m_398;
    m_f90.m_08 = m_1018;
    m_f90.m_28 = m_340.m_398;
    *(Unk_JmProtoRec*)m_338->m_20[m_330->m_04] = m_f90;
    m_330->m_04++;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Instances (render-22): "Instance": { "PrototypeName", "VisibilityIdx", "Flags", "Transform",
// "NumBones", "Bones", "NumSubMeshes", "SubMesh" }
// ---------------------------------------------------------------------------------------------

// File-local views of Unk_GeoDescInstSub (0x50) and Unk_GeoDescInst (0xc0) [V 0xc35cf0, 0xc344a0].
struct Unk_JmInstSubRec {            // INFERRED: file-local view of Unk_GeoDescInstSub
    Unk_GeoNameRef          m_00;    // "Name" -> sub-mesh
    int32_t                 m_10;    // "NumStreams" / "NumVertexStreams"
    uint8_t                 pad_14[4];
    Unk_JmVertexStreamDesc* m_18;    // instance streams
    uint64_t                m_20;    // "ModFlags" bits (Unk_Jm14f3110::m_330)
    bool                    m_28;    // "kModFlagWind" (Unk_Jm14f3110::m_338)
    uint8_t                 pad_29[0x27];
};
static_assert(sizeof(Unk_JmInstSubRec) == 0x50, "Unk_JmInstSubRec");
struct Unk_JmInstRec {               // INFERRED: file-local view of Unk_GeoDescInst
    uint32_t          m_00;
    int32_t           m_04;          // "VisibilityIdx"
    Unk_GeoNameRef    m_08;          // "PrototypeName"
    bool              m_18[7];       // "Flags"
    uint8_t           pad_1f;
    int32_t           m_20;          // "NumSubMeshes" [N m_numInstanceSubMeshes]
    uint16_t          m_24;          // [N m_numBones] copied from "NumBones" by StructEnd
    uint8_t           pad_26[0xa];
    Unk_JmInstSubRec* m_30;          // [N m_aInstanceSubMeshDesc]
    float*            m_38;          // [N m_pBones]
    uint8_t           pad_40[0x40];
    float             m_80[16];      // "Transform"
};
static_assert(sizeof(Unk_JmInstRec) == 0xc0, "Unk_JmInstRec");

// "NumInstances" (vt_14f36d8).
// @func 0x00c33a70 sym=_ZN13Unk_Jm14f36d83IntEi
Unk_JmResult Unk_Jm14f36d8::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_28 == 0, "m_pGeo->m_numInstances == 0", JSON_MESH_FILE, "Int", 0xa14);
    RECON_ASSERT(m_18->m_30 == NULL, "m_pGeo->m_apInstanceDesc == NULL", JSON_MESH_FILE, "Int", 0xa15);
    if (value > 0) {
        Unk_GeometryDesc* geo = m_18;
        geo->m_28 = value;
        geo->m_30 = new Unk_GeoDescInst*[value];
    }
    m_10->m_08 = 0;
    return sub_0c28f90();
}

// "PrototypeName" (vt_14f3758, 0x20 bytes).
class Unk_Jm14f3758 : public Unk_JmStringParser {
public:
    Unk_Jm14f3758(Unk_JmInstRec* inst, Unk_GeometryDesc* desc) : m_10(inst), m_18(desc) { m_08 = NULL; }
    Unk_JmResult vf_10(char* name);    // 0xc345d0

    Unk_JmInstRec*    m_10;
    Unk_GeometryDesc* m_18;          // UNRESOLVED: stored, not read
};

// @func 0x00c345d0 sym=_ZN13Unk_Jm14f37585vf_10EPc
Unk_JmResult Unk_Jm14f3758::vf_10(char* name)
{
    m_10->m_08.m_00 = name;
    m_10->m_08.m_08 = -1;
    return sub_0c28f90();
}

// Instance "Flags" (vt_14f3780, 0x330 bytes): 7 booleans, all required; the "kNo..." ones are
// stored inverted.
class Unk_Jm14f3780 : public StructParser {
public:
    explicit Unk_Jm14f3780(bool* flags);   // 0xc345f0
};

// @func 0x00c345f0 sym=_ZN13Unk_Jm14f3780C2EPb
Unk_Jm14f3780::Unk_Jm14f3780(bool* flags)
{
    const Unk_JmKeyDesc keys[] = {
        { "kNoDrawMainView", new Unk_JmBoolTarget(&flags[0], 0) },
        { "kNoCastShadow", new Unk_JmBoolTarget(&flags[1], 0) },
        { "kNoReflect", new Unk_JmBoolTarget(&flags[2], 0) },
        { "kNoOccludeRain", new Unk_JmBoolTarget(&flags[3], 0) },
        { "kNoSunShadowRender", new Unk_JmBoolTarget(&flags[4], 0) },
        { "kInstSplitScreenExcluded", new Unk_JmBoolTarget(&flags[5], 1) },
        { "kInstSplitScreenOnly", new Unk_JmBoolTarget(&flags[6], 1) },
    };
    SetKeys(keys, true);
}

// "Transform": 16 numbers, stored as a 4x4 matrix with the last column forced to (0, 0, 0, 1)
// (vt_14f37d8, 0x68 bytes).
class Unk_Jm14f37d8 : public Unk_JmArrayParser {
public:
    Unk_Jm14f37d8(float* out, bool* done) : m_58(out), m_60(done) {}
    const char* ArrayBegin();                                                  // 0xc34ab0
    const char* vf_18(int32_t count);                                          // 0xc34ac0
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc34b90

    float  m_18[16];
    float* m_58;                     // result
    bool*  m_60;                     // set when a matrix was stored (NULL here)
};

// @func 0x00c34ab0 sym=_ZN13Unk_Jm14f37d810ArrayBeginEv
const char* Unk_Jm14f37d8::ArrayBegin()
{
    return NULL;
}

// @func 0x00c34ac0 sym=_ZN13Unk_Jm14f37d85vf_18Ei
const char* Unk_Jm14f37d8::vf_18(int32_t count)
{
    if (count != 16)
        return "Matrix must have 16 elements";
    float* m = m_58;
    m[0] = m_18[0];   m[1] = m_18[1];   m[2] = m_18[2];   m[3] = 0.0f;
    m[4] = m_18[4];   m[5] = m_18[5];   m[6] = m_18[6];   m[7] = 0.0f;
    m[8] = m_18[8];   m[9] = m_18[9];   m[10] = m_18[10]; m[11] = 0.0f;
    m[12] = m_18[12]; m[13] = m_18[13]; m[14] = m_18[14]; m[15] = 1.0f;
    if (m_60)
        *m_60 = true;
    return NULL;
}

// @func 0x00c34b90 sym=_ZN13Unk_Jm14f37d812ArrayElementEiiPK13Unk_JsonValue
const char* Unk_Jm14f37d8::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (index > 15)
        return "Vector has too many elements";
    // Q14: tests written in the reverse of the order the original compares them.
    if (type == kJmInteger)
        m_18[index] = (float)value->vu.integer_value;
    else if (type == kJmFloat)
        m_18[index] = (float)value->vu.float_value;
    else
        return "Expected floating point or integer value";
    return NULL;
}

// "Bones": numBones * 12 floats (vt_14f3810, 0x20 bytes).
class Unk_Jm14f3810 : public Unk_JmArrayParser {
public:
    explicit Unk_Jm14f3810(Unk_JmInstRec* inst) : m_18(inst) {}
    const char* ArrayBegin();                                                  // 0xc34bd0
    const char* vf_18(int32_t count);                                          // 0xc34c50
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc34c70

    Unk_JmInstRec* m_18;             // [N m_pInstance]
};

// @func 0x00c34bd0 sym=_ZN13Unk_Jm14f381010ArrayBeginEv
// Original: m_numBones is copied from "NumBones" only by the instance StructEnd, so it is still
// zero here (StructBegin clears the record) and the assert fires for every "Bones" array.
// The table is numBones * 0x30 bytes, 16-byte aligned, for numBones * 12 floats.
const char* Unk_Jm14f3810::ArrayBegin()
{
    RECON_ASSERT(m_18->m_24 > 0, "m_pInstance->m_numBones > 0", JSON_MESH_FILE, "ArrayBegin", 0xb85);
    m_18->m_38 = (float*)operator new[]((size_t)m_18->m_24 * 0x30, 16u);
    return NULL;
}

// @func 0x00c34c50 sym=_ZN13Unk_Jm14f38105vf_18Ei
const char* Unk_Jm14f3810::vf_18(int32_t count)
{
    return m_18->m_24 * 12 == count ? NULL : "Bone size mismatch";
}

// @func 0x00c34c70 sym=_ZN13Unk_Jm14f381012ArrayElementEiiPK13Unk_JsonValue
const char* Unk_Jm14f3810::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmFloat)
        return "Expected floating point value";
    const double v = value->vu.float_value;
    RECON_ASSERT(m_18->m_38, "m_pInstance->m_pBones", JSON_MESH_FILE, "ArrayElement", 0xb91);
    if (m_18->m_24 * 12 <= index)
        return "Too many values in bone table";
    m_18->m_38[index] = (float)v;
    return NULL;
}

// Instance "NumSubMeshes" (vt_14f3848, 0x28 bytes).
class Unk_Jm14f3848 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f3848(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc, Unk_JmInstRec* inst)
        : Unk_JmGeoIntParser(counts, desc), m_20(inst) {}
    Unk_JmResult Int(int32_t value);   // 0xc34d20

    Unk_JmInstRec* m_20;             // [N m_pInstanceDesc]
};

// @func 0x00c34d20 sym=_ZN13Unk_Jm14f38483IntEi
Unk_JmResult Unk_Jm14f3848::Int(int32_t value)
{
    RECON_ASSERT(m_20->m_20 == 0, "m_pInstanceDesc->m_numInstanceSubMeshes == 0", JSON_MESH_FILE, "Int",
                 0xac7);
    RECON_ASSERT(m_20->m_30 == NULL, "m_pInstanceDesc->m_aInstanceSubMeshDesc == NULL", JSON_MESH_FILE,
                 "Int", 0xac8);
    if (value > 0) {
        Unk_JmInstRec* inst = m_20;
        inst->m_20 = value;
        inst->m_30 = new Unk_JmInstSubRec[value];
    }
    m_10->m_14 = 0;
    return sub_0c28f90();
}

// Instance sub-mesh "Name" (vt_14f3908, 0x28 bytes).
class Unk_Jm14f3908 : public Unk_JmStringParser {
public:
    Unk_Jm14f3908(Unk_JmInstSubRec* sub, Unk_JmInstRec* inst, Unk_GeometryDesc* desc)
        : m_10(sub), m_18(inst), m_20(desc) { m_08 = NULL; }
    Unk_JmResult vf_10(char* name);    // 0xc35f30

    Unk_JmInstSubRec* m_10;
    Unk_JmInstRec*    m_18;          // UNRESOLVED: stored, not read
    Unk_GeometryDesc* m_20;          // UNRESOLVED: stored, not read
};

// @func 0x00c35f30 sym=_ZN13Unk_Jm14f39085vf_10EPc
Unk_JmResult Unk_Jm14f3908::vf_10(char* name)
{
    m_10->m_00.m_00 = name;
    m_10->m_00.m_08 = -1;
    return sub_0c28f90();
}

// Instance sub-mesh "NumVertexStreams" / "NumStreams" (vt_14f3930, 0x28 bytes).
class Unk_Jm14f3930 : public Unk_JmGeoIntParser {
public:
    Unk_Jm14f3930(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc, Unk_JmInstSubRec* sub)
        : Unk_JmGeoIntParser(counts, desc), m_20(sub) {}
    Unk_JmResult Int(int32_t value);   // 0xc35f50

    Unk_JmInstSubRec* m_20;          // [N m_pInstanceSubMeshDesc]
};

// @func 0x00c35f50 sym=_ZN13Unk_Jm14f39303IntEi
Unk_JmResult Unk_Jm14f3930::Int(int32_t value)
{
    RECON_ASSERT(m_20->m_10 == 0, "m_pInstanceSubMeshDesc->m_numStreams == 0", JSON_MESH_FILE, "Int", 0xb09);
    RECON_ASSERT(m_20->m_18 == NULL, "m_pInstanceSubMeshDesc->m_vertexStreams == NULL", JSON_MESH_FILE, "Int",
                 0xb0a);
    if (value > 0) {
        Unk_JmInstSubRec* sub = m_20;
        sub->m_10 = value;
        sub->m_18 = new Unk_JmVertexStreamDesc[value]();
    }
    return sub_0c28f90();
}

// Instance sub-mesh "VertexStreams" (vt_14f38c8, 0x4b8 bytes, element embedded).
class Unk_Jm14f38c8 : public Unk_JmObjArray<Unk_JmStreamParser> {
public:
    explicit Unk_Jm14f38c8(Unk_JmInstSubRec* sub)
        : Unk_JmObjArray<Unk_JmStreamParser>(&m_28), m_20(sub), m_28(NULL) {}
    const char* vf_10();                                                       // 0xc35e90
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc35ea0
    const char* ArrayElementEnd(int32_t index);                                // 0xc35ec0
    const char* vf_28(int32_t count);                                          // 0xc35f10

    Unk_JmInstSubRec*  m_20;
    Unk_JmStreamParser m_28;
};
static_assert(sizeof(Unk_Jm14f38c8) == 0x4b8, "Unk_Jm14f38c8");

// @func 0x00c35e90 sym=_ZN13Unk_Jm14f38c85vf_10Ev
const char* Unk_Jm14f38c8::vf_10()
{
    return NULL;
}

// @func 0x00c35ea0 sym=_ZN13Unk_Jm14f38c85vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f38c8::vf_18(int32_t index, int, const Unk_JsonValue*)
{
    return index < m_20->m_10 ? NULL : "Too many streams";
}

// @func 0x00c35ec0 sym=_ZN13Unk_Jm14f38c815ArrayElementEndEi
const char* Unk_Jm14f38c8::ArrayElementEnd(int32_t index)
{
    if (m_20->m_10 <= index)
        return "Too many elements";
    Unk_JmVertexStreamDesc* d = &m_20->m_18[index];
    const Unk_JmVertexStreamDesc& s = m_pElementParser->m_330;
    d->m_00 = s.m_00;
    d->m_02 = s.m_02;
    d->m_04 = s.m_04;
    d->m_08 = s.m_08;
    d->m_10 = s.m_10;
    return NULL;
}

// @func 0x00c35f10 sym=_ZN13Unk_Jm14f38c85vf_28Ei
const char* Unk_Jm14f38c8::vf_28(int32_t count)
{
    return m_20->m_10 == count ? NULL : "Num streams mismatch";
}

// Instance sub-mesh (vt_14f3870, 0xdd0 bytes).
class Unk_Jm14f3870 : public StructParser {
public:
    Unk_Jm14f3870(Unk_JmInstRec* inst, Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc34e00
    const char* StructBegin();                                   // 0xc35bb0
    const char* vf_30(const char* key, Unk_JmParser* parser);    // 0xc35be0
    const char* vf_38(const char* key, Unk_JmParser* parser);    // 0xc35c90
    const char* StructEnd();                                     // 0xc35cf0

    Unk_JmGeoCounts*       m_330;    // [N m_pState]
    Unk_GeometryDesc*      m_338;
    Unk_JmInstSubRec       m_340;    // sub-mesh being parsed
    Unk_JmInstRec*         m_390;
    Unk_Jm14f32c0          m_398;    // "Format"
    Unk_Jm14f3300          m_440;
    Unk_JmVertexStreamDesc m_488;
    Unk_Jm14f3338          m_4a0;    // "Stream"
    int32_t                m_4c8;    // current stream
    Unk_Jm14f38c8          m_4d0;    // "VertexStreams"
    Unk_Jm14f3110          m_988;    // "ModFlags"
    uint64_t               m_dc8;    // UNRESOLVED: not touched by this TU (the "ModFlags" constructor writes past m_988 into it)
};
static_assert(sizeof(Unk_Jm14f3870) == 0xdd0, "Unk_Jm14f3870");

// @func 0x00c34e00 sym=_ZN13Unk_Jm14f3870C2EP13Unk_JmInstRecP15Unk_JmGeoCountsP16Unk_GeometryDesc
Unk_Jm14f3870::Unk_Jm14f3870(Unk_JmInstRec* inst, Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc)
    : m_330(counts), m_338(desc), m_390(inst), m_398(&m_440, &m_488), m_4d0(&m_340)
{
    const Unk_JmKeyDesc keys[] = {
        { "Name", new Unk_Jm14f3908(&m_340, inst, desc) },
        { "ModFlags", &m_988 },
        { "NumVertexStreams", new Unk_Jm14f3930(counts, desc, &m_340) },
        { "VertexStreams", &m_4d0 },
        { "NumStreams", new Unk_Jm14f3930(counts, desc, &m_340) },
        { "Format", &m_398 },
        { "Stream", &m_4a0 },
    };
    SetKeys(keys, true);
    SetRequired("NumVertexStreams", false);
    SetRequired("VertexStreams", false);
    SetRequired("Format", false);
    SetRequired("NumStreams", false);
    SetRequired("Stream", false);
    m_20 = "InstanceSubMeshParser";
}

// @func 0x00c35bb0 sym=_ZN13Unk_Jm14f387011StructBeginEv
const char* Unk_Jm14f3870::StructBegin()
{
    memset(&m_340, 0, sizeof(m_340));
    m_4c8 = 0;
    return NULL;
}

// @func 0x00c35be0 sym=_ZN13Unk_Jm14f38705vf_30EPKcP12Unk_JmParser
// Before each "Stream": the instance stream takes the layout of the named sub-mesh's instance
// stream, and the stream parser expects its byte size.
const char* Unk_Jm14f3870::vf_30(const char*, Unk_JmParser* parser)
{
    if (parser != &m_4a0)
        return NULL;
    int32_t idx = sub_0b5fdb0(m_338, m_340.m_00.m_00);
    if (idx < 0)
        return "Couldn't find submesh";
    Unk_GeoDescMesh* mesh = &m_338->m_10[idx];
    if (m_4c8 >= SubMeshNumInstanceStreams(mesh))
        return "instance stream count mismatch";
    const Unk_JmVertexStreamDesc* src = &SubMeshInstanceStreams(mesh)[m_4c8];
    m_340.m_18[m_4c8] = *src;
    m_4a0.m_20 = (size_t)(int64_t)(int32_t)src->m_04;
    return NULL;
}

// @func 0x00c35c90 sym=_ZN13Unk_Jm14f38705vf_38EPKcP12Unk_JmParser
const char* Unk_Jm14f3870::vf_38(const char*, Unk_JmParser* parser)
{
    if (parser == &m_398)
        return NULL;
    if (parser != &m_4a0)
        return NULL;
    if (m_4c8 >= m_340.m_10)
        return "Too many streams";
    m_340.m_18[m_4c8].m_10 = m_4a0.m_18;
    m_4c8++;
    return NULL;
}

// @func 0x00c35cf0 sym=_ZN13Unk_Jm14f38709StructEndEv
// No bounds check on the instance's sub-mesh table (original).
const char* Unk_Jm14f3870::StructEnd()
{
    for (size_t i = 0; i < m_28; i++) {
        if (Unk_NgenStrEq(m_30[i].m_name, "Stream")) {
            if (m_30[i].m_visited && m_4c8 != m_340.m_10)
                return "Instance submesh stream size mismatch";
            break;
        }
    }
    m_340.m_28 = m_988.m_338;
    m_340.m_20 = m_988.m_330;
    m_390->m_30[m_330->m_14] = m_340;
    m_330->m_14++;
    return NULL;
}

// "Instance" (vt_14f3700, 0x410 bytes).
class Unk_Jm_c33b50 : public StructParser {
public:
    Unk_Jm_c33b50(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc33b50
    const char* StructBegin();       // 0xc34440
    const char* StructEnd();         // 0xc344a0

    Unk_JmGeoCounts*  m_330;
    Unk_GeometryDesc* m_338;
    Unk_JmInstRec     m_340;         // instance being parsed
    uint16_t          m_400;         // UNRESOLVED: cleared by StructBegin only
    uint8_t           m_402;         // UNRESOLVED: cleared by StructBegin only
    int32_t           m_404;         // "NumBones"
    uint64_t          m_408;         // UNRESOLVED: not touched by this TU
};
static_assert(sizeof(Unk_Jm_c33b50) == 0x410, "Unk_Jm_c33b50");

// @func 0x00c33b50 sym=_ZN13Unk_Jm_c33b50C2EP15Unk_JmGeoCountsP16Unk_GeometryDesc
// The child parsers are allocated here and never freed.
Unk_Jm_c33b50::Unk_Jm_c33b50(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : m_330(counts), m_338(desc)
{
    const Unk_JmKeyDesc keys[] = {
        { "PrototypeName", new Unk_Jm14f3758(&m_340, desc) },
        { "VisibilityIdx", new Unk_JmIntTarget(&m_340.m_04) },
        { "Flags", new Unk_Jm14f3780(m_340.m_18) },
        { "Transform", new Unk_Jm14f37d8(m_340.m_80, NULL) },
        { "NumBones", new Unk_JmIntTarget(&m_404) },
        { "Bones", new Unk_Jm14f3810(&m_340) },
        { "NumSubMeshes", new Unk_Jm14f3848(counts, desc, &m_340) },
        { "SubMesh", new Unk_Jm14f3870(&m_340, counts, desc) },
    };
    SetKeys(keys, true);
    SetRequired("NumBones", false);
    SetRequired("Bones", false);
    SetRequired("SubMesh", false);
    m_20 = "InstanceParser";
}

// @func 0x00c34440 sym=_ZN13Unk_Jm_c33b5011StructBeginEv
// Default flags: kNoDrawMainView, kNoCastShadow and kNoSunShadowRender set (the flags store the
// inverted "kNo..." values).
const char* Unk_Jm_c33b50::StructBegin()
{
    memset(&m_340, 0, sizeof(m_340));
    m_340.m_18[0] = true;
    m_340.m_18[1] = true;
    m_340.m_18[4] = true;
    m_400 = 0;
    m_402 = 0;
    return NULL;
}

// @func 0x00c344a0 sym=_ZN13Unk_Jm_c33b509StructEndEv
const char* Unk_Jm_c33b50::StructEnd()
{
    if (m_330->m_14 != m_340.m_20)
        return "Instance submesh count mismatch";
    m_340.m_24 = (uint16_t)m_404;
    if (m_330->m_08 >= m_338->m_28)
        return "Too many instances";
    m_338->m_30[m_330->m_08] = (Unk_GeoDescInst*)new Unk_JmInstRec;
    *(Unk_JmInstRec*)m_338->m_30[m_330->m_08] = m_340;
    m_330->m_08++;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Textures (render-22): "Textures": [ { "UniqueName", "NameInPakFile", "MaxResolution", "WrapU",
// "WrapV", "NumMips", "NumInputTextures", "InputTextures", "OutputMode" }, ... ]
// ---------------------------------------------------------------------------------------------
struct Unk_JmInputTexture {          // 0x10 bytes
    const char* m_00;                // "Filename"
    bool        m_08;                // "Gamma2Linear"
};
struct Unk_JmTexRec {                // INFERRED: file-local view of Unk_GeoDescTexture (0x28 bytes)
    const char*         m_00;        // "UniqueName"
    int32_t             m_08;        // "NameInPakFile"
    int32_t             m_0c;        // "MaxResolution"
    bool                m_10;        // "WrapU"
    bool                m_11;        // "WrapV"
    uint8_t             pad_12[2];
    int32_t             m_14;        // "NumMips"
    int32_t             m_18;        // "NumInputTextures"
    int32_t             m_1c;        // "OutputMode"
    Unk_JmInputTexture* m_20;        // "InputTextures"
};
static_assert(sizeof(Unk_JmTexRec) == 0x28, "Unk_JmTexRec");

// "NumTextures" (vt_14f3958).
// @func 0x00c36050 sym=_ZN13Unk_Jm14f39583IntEi
Unk_JmResult Unk_Jm14f3958::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_38 == 0, "m_pGeo->m_numTextureMaps == 0", JSON_MESH_FILE, "Int", 0xbe8);
    RECON_ASSERT(m_18->m_40 == NULL, "m_pGeo->m_aTextureMapDesc == NULL", JSON_MESH_FILE, "Int", 0xbe9);
    if (value > 0) {
        Unk_GeometryDesc* geo = m_18;
        geo->m_38 = value;
        geo->m_40 = new Unk_GeoDescTexture[value];
    }
    return sub_0c28f90();
}

// One input texture (vt_14f3a58, 0x340 bytes).
class Unk_Jm14f3a58 : public StructParser {
public:
    Unk_Jm14f3a58()
    {
        const Unk_JmKeyDesc keys[] = {
            { "Filename", new Unk_JmStringTarget(&m_330.m_00) },
            { "Gamma2Linear", new Unk_JmBoolTarget(&m_330.m_08, 1) },
        };
        SetKeys(keys, false);
    }

    Unk_JmInputTexture m_330;
};

// "InputTextures" (vt_14f3a18, 0x30 bytes).
class Unk_Jm14f3a18 : public Unk_JmObjArray<Unk_Jm14f3a58> {
public:
    Unk_Jm14f3a18(Unk_Jm14f3a58* element, Unk_JmInputTexture** table, int32_t* count)
        : Unk_JmObjArray<Unk_Jm14f3a58>(element), m_20(table), m_28(count) {}
    const char* vf_10();                                                       // 0xc36d60 [N ArrayBegin]
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc36e10
    const char* ArrayElementEnd(int32_t index);                                // 0xc36e20
    const char* vf_28(int32_t count);                                          // 0xc36e90

    Unk_JmInputTexture** m_20;       // [N m_ppArray]
    int32_t*             m_28;       // [N m_pNumInputTextures]
};

// @func 0x00c36c60 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3a58E6OnDataEiPK13Unk_JsonValue
// @func 0x00c36d00 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3a58E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3a58>;

// @func 0x00c36d60 sym=_ZN13Unk_Jm14f3a185vf_10Ev
const char* Unk_Jm14f3a18::vf_10()
{
    RECON_ASSERT(m_28, "m_pNumInputTextures", JSON_MESH_FILE, "ArrayBegin", 0xc12);
    RECON_ASSERT(m_20, "m_ppArray", JSON_MESH_FILE, "ArrayBegin", 0xc13);
    *m_20 = new Unk_JmInputTexture[*m_28];
    return NULL;
}

// @func 0x00c36e10 sym=_ZN13Unk_Jm14f3a185vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3a18::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c36e20 sym=_ZN13Unk_Jm14f3a1815ArrayElementEndEi
const char* Unk_Jm14f3a18::ArrayElementEnd(int32_t index)
{
    RECON_ASSERT(index < *m_28, "index < *m_pNumInputTextures", JSON_MESH_FILE, "ArrayElementEnd", 0xc1a);
    (*m_20)[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c36e90 sym=_ZN13Unk_Jm14f3a185vf_28Ei
const char* Unk_Jm14f3a18::vf_28(int32_t count)
{
    return *m_28 == count ? NULL : "Num input textures is wrong";
}

// One texture (vt_14f39c0, 0x358 bytes).
class Unk_Jm_c36350 : public StructParser {
public:
    Unk_Jm_c36350();                 // 0xc36350

    Unk_JmTexRec m_330;
};
static_assert(sizeof(Unk_Jm_c36350) == 0x358, "Unk_Jm_c36350");

// @func 0x00c36350 sym=_ZN13Unk_Jm_c36350C2Ev
// The child parsers are allocated here and never freed.  No class name is set.
Unk_Jm_c36350::Unk_Jm_c36350()
{
    const Unk_JmKeyDesc keys[] = {
        { "UniqueName", new Unk_JmStringTarget(&m_330.m_00) },
        { "NameInPakFile", new Unk_JmIntTarget(&m_330.m_08) },
        { "MaxResolution", new Unk_JmIntTarget(&m_330.m_0c) },
        { "WrapU", new Unk_JmBoolTarget(&m_330.m_10, 1) },
        { "WrapV", new Unk_JmBoolTarget(&m_330.m_11, 1) },
        { "NumMips", new Unk_JmIntTarget(&m_330.m_14) },
        { "NumInputTextures", new Unk_JmIntTarget(&m_330.m_18) },
        { "InputTextures", new Unk_Jm14f3a18(new Unk_Jm14f3a58, &m_330.m_20, &m_330.m_18) },
        { "OutputMode", new Unk_JmIntTarget(&m_330.m_1c) },
    };
    SetKeys(keys, false);
}

// "Textures" (vt_14f3980, 0x30 bytes).
// Fields: m_20 is the table pointer and m_28 the count pointer [V 0xc2a9c9..0xc2aa06, 0xc36210,
// 0xc362f0]; the constructor keeps the (element, count, table) argument order of its caller.
class Unk_Jm14f3980 : public Unk_JmObjArray<Unk_Jm_c36350> {
public:
    Unk_Jm14f3980(Unk_Jm_c36350* element, int32_t* count, void** table)
        : Unk_JmObjArray<Unk_Jm_c36350>(element), m_20((Unk_JmTexRec**)table), m_28(count) {}
    const char* vf_10();                                                       // 0xc36210 [N ArrayBegin]
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc362e0
    const char* ArrayElementEnd(int32_t index);                                // 0xc362f0
    const char* vf_28(int32_t count);                                          // 0xc36330

    Unk_JmTexRec** m_20;             // &desc->m_40 [N m_ppArray]
    int32_t*       m_28;             // &desc->m_38 [N m_pNumTextureMaps]
};

// @func 0x00c36110 sym=_ZN14Unk_JmObjArrayI13Unk_Jm_c36350E6OnDataEiPK13Unk_JsonValue
// @func 0x00c361b0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm_c36350E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm_c36350>;

// @func 0x00c36210 sym=_ZN13Unk_Jm14f39805vf_10Ev
// Only checks: the table was allocated by "NumTextures".
const char* Unk_Jm14f3980::vf_10()
{
    RECON_ASSERT(m_28, "m_pNumTextureMaps", JSON_MESH_FILE, "ArrayBegin", 0xc4c);
    RECON_ASSERT(m_20, "m_ppArray", JSON_MESH_FILE, "ArrayBegin", 0xc4d);
    RECON_ASSERT(*m_20, "*m_ppArray", JSON_MESH_FILE, "ArrayBegin", 0xc4e);
    return NULL;
}

// @func 0x00c362e0 sym=_ZN13Unk_Jm14f39805vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3980::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c362f0 sym=_ZN13Unk_Jm14f398015ArrayElementEndEi
const char* Unk_Jm14f3980::ArrayElementEnd(int32_t index)
{
    if (*m_28 <= index)
        return "Too many texture maps";
    (*m_20)[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c36330 sym=_ZN13Unk_Jm14f39805vf_28Ei
const char* Unk_Jm14f3980::vf_28(int32_t count)
{
    return *m_28 == count ? NULL : "Num inputs mismatch";
}

// ---------------------------------------------------------------------------------------------
// Material instances (render-22): "MaterialInstance": { "MaterialName", "MaterialFileName",
// "NumFeatures", "Features", "NumParameters", "Parameters", "NumTextures", "Texture",
// "MaterialHash" }
// ---------------------------------------------------------------------------------------------
struct Unk_JmMatParam {              // 0x18 bytes, one "Parameters" entry
    const char* m_00;                // key
    float*      m_08;                // values (UNRESOLVED: never allocated by this TU)
    int32_t     m_10;                // value count (1..4)
};
struct Unk_JmTexSlot {               // 0x28 bytes: file-local view of Unk_GeoDescTexSlot
    const char* m_00;                // "Name"
    const char* m_08;                // "FileName"
    const char* m_10;                // "TextureUniqueName"
    uint8_t     pad_18[0x10];
};
struct Unk_JmMatRec {                // INFERRED: file-local view of Unk_GeoDescMatInst (0x48 bytes)
    const char*     m_00;            // "MaterialName"
    const char*     m_08;            // "MaterialFileName"
    const char**    m_10;            // "Features"
    const char*     m_18;            // "MaterialHash"
    Unk_JmMatParam* m_20;            // [N m_parameters]
    Unk_JmTexSlot*  m_28;            // [N m_textures]
    int32_t         m_30;            // "NumFeatures"
    int32_t         m_34;            // [N m_numParameters]
    int32_t         m_38;            // [N m_numTextures]
    uint8_t         pad_3c[0xc];
};
static_assert(sizeof(Unk_JmMatRec) == 0x48, "Unk_JmMatRec");

// "NumMaterialInstances" (vt_14f3ab0).
// @func 0x00c36eb0 sym=_ZN13Unk_Jm14f3ab03IntEi
Unk_JmResult Unk_Jm14f3ab0::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_48 == 0, "m_pGeo->m_numMaterialInstances == 0", JSON_MESH_FILE, "Int", 0xc6a);
    RECON_ASSERT(m_18->m_50 == NULL, "m_pGeo->m_aMaterialInstanceDesc == NULL", JSON_MESH_FILE, "Int", 0xc6b);
    if (value > 0) {
        Unk_GeometryDesc* geo = m_18;
        geo->m_48 = value;
        geo->m_50 = new Unk_GeoDescMatInst[value];
    }
    m_10->m_0c = 0;
    return sub_0c28f90();
}

// "Features" (vt_14f3b30, 0x20 bytes).
class Unk_Jm14f3b30 : public Unk_JmArrayParser {
public:
    explicit Unk_Jm14f3b30(Unk_JmMatRec* mat) : m_18(mat) {}
    const char* ArrayBegin();                                                  // 0xc37650
    const char* vf_18(int32_t count);                                          // 0xc37690
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc376b0

    Unk_JmMatRec* m_18;
};

// @func 0x00c37650 sym=_ZN13Unk_Jm14f3b3010ArrayBeginEv
const char* Unk_Jm14f3b30::ArrayBegin()
{
    Unk_JmMatRec* mat = m_18;
    mat->m_10 = mat->m_30 > 0 ? new const char*[mat->m_30] : NULL;
    return NULL;
}

// @func 0x00c37690 sym=_ZN13Unk_Jm14f3b305vf_18Ei
const char* Unk_Jm14f3b30::vf_18(int32_t count)
{
    return m_18->m_30 == count ? NULL : "Num features mismatch";
}

// @func 0x00c376b0 sym=_ZN13Unk_Jm14f3b3012ArrayElementEiiPK13Unk_JsonValue
// No bounds check on index (original).
const char* Unk_Jm14f3b30::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (type != kJmString)
        return "Expected string value";
    RECON_ASSERT(value->vu.str.value, "value->vu.str.value", JSON_MESH_FILE, "ArrayElement", 0xca1);
    if (strlen(value->vu.str.value) > 0x3ff)
        return "String too large";
    char* name = sub_0bfdd60(value->vu.str.value, "", 0, "");
    RECON_ASSERT(name, "name", JSON_MESH_FILE, "ArrayElement", 0xca5);
    m_18->m_10[index] = name;
    return NULL;
}

// "NumParameters" (vt_14f3b68, 0x18 bytes).
class Unk_Jm14f3b68 : public Unk_JmIntParser {
public:
    explicit Unk_Jm14f3b68(Unk_JmMatRec* mat) : m_10(mat) {}
    Unk_JmResult Int(int32_t value);   // 0xc377a0

    Unk_JmMatRec* m_10;              // [N m_pMaterialInstance]
};

// @func 0x00c377a0 sym=_ZN13Unk_Jm14f3b683IntEi
Unk_JmResult Unk_Jm14f3b68::Int(int32_t value)
{
    RECON_ASSERT(m_10->m_34 == 0, "m_pMaterialInstance->m_numParameters == 0", JSON_MESH_FILE, "Int", 0xc81);
    RECON_ASSERT(m_10->m_20 == NULL, "m_pMaterialInstance->m_parameters == NULL", JSON_MESH_FILE, "Int", 0xc82);
    if (value > 0) {
        Unk_JmMatRec* mat = m_10;
        mat->m_34 = value;
        mat->m_20 = new Unk_JmMatParam[value];
    }
    return sub_0c28f90();
}

// One parameter value: a number or an array of 1..4 numbers (vt_14f3bc8, 0x40 bytes).
class Unk_Jm14f3bc8 : public Unk_JmParser {
public:
    explicit Unk_Jm14f3bc8(Unk_JmMatRec* mat) : m_10(NULL), m_18(0), m_1c(false), m_20(0), m_38(mat) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc378f0

    const char*   m_10;              // parameter name
    int32_t       m_18;              // [N m_currParameter]
    bool          m_1c;              // inside the array
    int32_t       m_20;              // [N m_arrayIndex]
    float         m_24[4];
    Unk_JmMatRec* m_38;              // [N m_pMaterialInstance]
};

// @func 0x00c378f0 sym=_ZN13Unk_Jm14f3bc86OnDataEiPK13Unk_JsonValue
// Original: the values are written through m_parameters[i].m_08, which this TU never allocates,
// and m_1c is not cleared at the end of an array.
Unk_JmResult Unk_Jm14f3bc8::OnData(int type, const Unk_JsonValue* value)
{
    if (m_1c) {
        if (type == kJmArrayEnd) {
            Unk_JmMatParam* p = &m_38->m_20[m_18];
            p->m_00 = m_10;
            p->m_10 = m_20;
            RECON_ASSERT((uint32_t)(m_20 - 1) < 4, "m_arrayIndex > 0 && m_arrayIndex <= 4", JSON_MESH_FILE,
                         "OnData", 0xcfc);
            for (uint32_t i = 0; i < (uint32_t)m_20; i++)
                m_38->m_20[m_18].m_08[i] = m_24[i];
            return sub_0c28f90();
        }
        float f;
        if (type == kJmFloat)
            f = (float)value->vu.float_value;
        else if (type == kJmInteger)
            f = (float)value->vu.integer_value;
        else {
            RECON_ASSERT(false, "0", JSON_MESH_FILE, "OnData", 0xd05);
            return sub_0c28f90();
        }
        m_24[m_20++] = f;
        return sub_0c28fa0();
    }
    RECON_ASSERT(m_18 < m_38->m_34, "m_currParameter < m_pMaterialInstance->m_numParameters", JSON_MESH_FILE,
                 "OnData", 0xccf);
    if (type == kJmArrayBegin) {
        m_1c = true;
        return sub_0c28fa0();
    }
    float f;
    if (type == kJmFloat)
        f = (float)value->vu.float_value;
    else if (type == kJmInteger)
        f = (float)value->vu.integer_value;
    else
        return sub_0c28fd0("expected integer, float or array '['");
    Unk_JmMatParam* p = &m_38->m_20[m_18];
    p->m_00 = m_10;
    p->m_10 = 1;
    *p->m_08 = f;
    return sub_0c28f90();
}

// "Parameters": an object whose keys are parameter names (vt_14f3b90, 0x40 bytes).  Its slot 0
// is 0xc2a230: the compiled OnData is identical to StructParser::OnData and was folded into it.
class Unk_Jm14f3b90 : public Unk_JmParser {
public:
    explicit Unk_Jm14f3b90(Unk_JmMatRec* mat)
        : m_10(false), m_18(0), m_20(NULL), m_28(0), m_30(new Unk_Jm14f3bc8(mat)), m_38(mat) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // folded into 0xc2a230
    virtual const char*  vf_10();                                // 0xc37860 object opened
    virtual const char*  vf_18();                                // 0xc37870 object closed
    virtual Unk_JmResult vf_20(const char* key);                 // 0xc37890 key

    bool           m_10;             // inside the object
    uint64_t       m_18;             // UNRESOLVED: cleared by the constructor only
    const char*    m_20;             // UNRESOLVED: cleared by the constructor only
    int32_t        m_28;             // parameter index
    Unk_Jm14f3bc8* m_30;             // value parser
    Unk_JmMatRec*  m_38;
};

// INFERRED: written out like StructParser::OnData (identical code; one copy in the image).
Unk_JmResult Unk_Jm14f3b90::OnData(int type, const Unk_JsonValue* value)
{
    if (!m_10) {
        if (type != kJmObjectBegin)
            return sub_0c28fd0("Expected '{'");
        m_10 = true;
        return sub_0c29000(vf_10(), sub_0c28fa0());
    }
    if (type == kJmObjectEnd) {
        m_10 = false;
        return sub_0c29000(vf_18(), sub_0c28f90());
    }
    if (type == kJmKey)
        return vf_20(value->vu.str.value);
    return sub_0c28fd0("expected key or ']'");
}

// @func 0x00c37860 sym=_ZN13Unk_Jm14f3b905vf_10Ev
const char* Unk_Jm14f3b90::vf_10()
{
    m_28 = 0;
    return NULL;
}

// @func 0x00c37870 sym=_ZN13Unk_Jm14f3b905vf_18Ev
const char* Unk_Jm14f3b90::vf_18()
{
    return m_28 == m_38->m_34 ? NULL : "Parameters mismatch";
}

// @func 0x00c37890 sym=_ZN13Unk_Jm14f3b905vf_20EPKc
Unk_JmResult Unk_Jm14f3b90::vf_20(const char* key)
{
    int32_t idx = m_28++;
    Unk_Jm14f3bc8* p = m_30;
    p->m_10 = sub_0bfdd60(key, "", 0, "");
    p->m_18 = idx;
    p->m_1c = false;
    p->m_20 = 0;
    return sub_0c28fb0(p);
}

// Material "NumTextures" (vt_14f3be8, 0x20 bytes).
class Unk_Jm14f3be8 : public Unk_JmIntParser {
public:
    Unk_Jm14f3be8(Unk_JmGeoCounts* counts, Unk_JmMatRec* mat) : m_10(counts), m_18(mat) {}
    Unk_JmResult Int(int32_t value);   // 0xc37b80

    Unk_JmGeoCounts* m_10;
    Unk_JmMatRec*    m_18;
};

// @func 0x00c37b80 sym=_ZN13Unk_Jm14f3be83IntEi
Unk_JmResult Unk_Jm14f3be8::Int(int32_t value)
{
    RECON_ASSERT(m_18->m_38 == 0, "m_pMaterialInstance->m_numTextures == 0", JSON_MESH_FILE, "Int", 0xd38);
    RECON_ASSERT(m_18->m_28 == NULL, "m_pMaterialInstance->m_textures == NULL", JSON_MESH_FILE, "Int", 0xd39);
    if (value > 0) {
        Unk_JmMatRec* mat = m_18;
        mat->m_38 = value;
        mat->m_28 = new Unk_JmTexSlot[value];
    }
    m_10->m_10 = 0;
    return sub_0c28f90();
}

// Material "Texture" (vt_14f3c10, 0x370 bytes).
class Unk_Jm14f3c10 : public StructParser {
public:
    Unk_Jm14f3c10(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc, Unk_JmMatRec* mat);   // 0xc37c60
    const char* StructBegin();       // 0xc37fc0 [N]
    const char* StructEnd();         // 0xc38020

    Unk_JmGeoCounts*  m_330;         // [N m_pState]
    Unk_GeometryDesc* m_338;         // UNRESOLVED: stored, not read
    Unk_JmMatRec*     m_340;         // [N m_pMaterialInstance]
    Unk_JmTexSlot     m_348;
};
static_assert(sizeof(Unk_Jm14f3c10) == 0x370, "Unk_Jm14f3c10");

// @func 0x00c37c60 sym=_ZN13Unk_Jm14f3c10C2EP15Unk_JmGeoCountsP16Unk_GeometryDescP12Unk_JmMatRec
Unk_Jm14f3c10::Unk_Jm14f3c10(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc, Unk_JmMatRec* mat)
    : m_330(counts), m_338(desc), m_340(mat)
{
    const Unk_JmKeyDesc keys[] = {
        { "Name", new Unk_JmStringTarget(&m_348.m_00) },
        { "FileName", new Unk_JmStringTarget(&m_348.m_08) },
        { "TextureUniqueName", new Unk_JmStringTarget(&m_348.m_10) },
    };
    SetKeys(keys, false);
}

// @func 0x00c37fc0 sym=_ZN13Unk_Jm14f3c1011StructBeginEv
const char* Unk_Jm14f3c10::StructBegin()
{
    RECON_ASSERT(m_330->m_10 < m_340->m_38, "m_pState->m_currTexture < m_pMaterialInstance->m_numTextures",
                 JSON_MESH_FILE, "StructBegin", 0xd59);
    return NULL;
}

// @func 0x00c38020 sym=_ZN13Unk_Jm14f3c109StructEndEv
const char* Unk_Jm14f3c10::StructEnd()
{
    m_340->m_28[m_330->m_10] = m_348;
    m_330->m_10++;
    return NULL;
}

// "MaterialInstance" (vt_14f3ad8, 0x388 bytes).
class Unk_Jm_c36f90 : public StructParser {
public:
    Unk_Jm_c36f90(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc36f90
    const char* StructBegin();       // 0xc375a0
    const char* StructEnd();         // 0xc375d0

    Unk_JmGeoCounts*  m_330;
    Unk_GeometryDesc* m_338;
    Unk_JmMatRec      m_340;
};
static_assert(sizeof(Unk_Jm_c36f90) == 0x388, "Unk_Jm_c36f90");

// @func 0x00c36f90 sym=_ZN13Unk_Jm_c36f90C2EP15Unk_JmGeoCountsP16Unk_GeometryDesc
// The child parsers are allocated here and never freed.
Unk_Jm_c36f90::Unk_Jm_c36f90(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : m_330(counts), m_338(desc)
{
    const Unk_JmKeyDesc keys[] = {
        { "MaterialName", new Unk_JmStringTarget(&m_340.m_00) },
        { "MaterialFileName", new Unk_JmStringTarget(&m_340.m_08) },
        { "NumFeatures", new Unk_JmIntTarget(&m_340.m_30) },
        { "Features", new Unk_Jm14f3b30(&m_340) },
        { "NumParameters", new Unk_Jm14f3b68(&m_340) },
        { "Parameters", new Unk_Jm14f3b90(&m_340) },
        { "NumTextures", new Unk_Jm14f3be8(counts, &m_340) },
        { "Texture", new Unk_Jm14f3c10(counts, desc, &m_340) },
        { "MaterialHash", new Unk_JmStringTarget(&m_340.m_18) },
    };
    SetKeys(keys, false);
}

// @func 0x00c375a0 sym=_ZN13Unk_Jm_c36f9011StructBeginEv
const char* Unk_Jm_c36f90::StructBegin()
{
    memset(&m_340, 0, sizeof(m_340));
    return NULL;
}

// @func 0x00c375d0 sym=_ZN13Unk_Jm_c36f909StructEndEv
const char* Unk_Jm_c36f90::StructEnd()
{
    if (m_330->m_10 != m_340.m_38)
        return "texture count mismatch";
    m_330->m_10 = 0;
    if (m_330->m_0c >= m_338->m_48)
        return "too many material instances";
    *(Unk_JmMatRec*)&m_338->m_50[m_330->m_0c] = m_340;
    m_330->m_0c++;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Static geometry file: { "Level" | "Actor": { ... } }
// ---------------------------------------------------------------------------------------------

class StaticGeoParser : public StructParser {
public:
    StaticGeoParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc2a580
    const char* StructEnd();                                            // 0xc2aee0

    Unk_JmGeoCounts*  m_330;
    Unk_GeometryDesc* m_338;
};

// @func 0x00c2a580 sym=_ZN15StaticGeoParserC2EP15Unk_JmGeoCountsP16Unk_GeometryDesc
// The child parsers are allocated here and never freed.
StaticGeoParser::StaticGeoParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc) : m_330(counts), m_338(desc)
{
    Unk_Jm14f2ec0*       numSubMeshes = new Unk_Jm14f2ec0(counts, desc);
    Unk_JmSubMeshParser* subMesh = new Unk_JmSubMeshParser(counts, desc);
    Unk_Jm14f3458*       subMeshes = new Unk_Jm14f3458(counts, desc);
    Unk_Jm14f3498*       numPrototypes = new Unk_Jm14f3498(counts, desc);
    Unk_Jm_c31790*       prototype = new Unk_Jm_c31790(counts, desc);
    Unk_Jm14f36d8*       numInstances = new Unk_Jm14f36d8(counts, desc);
    Unk_Jm_c33b50*       instance = new Unk_Jm_c33b50(counts, desc);
    Unk_Jm14f3958*       numTextures = new Unk_Jm14f3958(counts, desc);
    Unk_Jm14f3980*       textures = new Unk_Jm14f3980(new Unk_Jm_c36350, &desc->m_38, (void**)&desc->m_40);
    Unk_Jm14f3ab0*       numMatInsts = new Unk_Jm14f3ab0(counts, desc);
    Unk_Jm_c36f90*       matInst = new Unk_Jm_c36f90(counts, desc);

    const Unk_JmKeyDesc keys[] = {
        { "NumSubMeshes", numSubMeshes },
        { "SubMesh", subMesh },
        { "SubMeshes", subMeshes },
        { "NumPrototypes", numPrototypes },
        { "Prototype", prototype },
        { "NumInstances", numInstances },
        { "Instance", instance },
        { "NumTextures", numTextures },
        { "Textures", textures },
        { "NumMaterialInstances", numMatInsts },
        { "MaterialInstance", matInst },
    };
    SetKeys(keys, false);
    SetRequired("NumTextures", false);
    m_20 = "StaticGeoParser";
}

// @func 0x00c2aee0 sym=_ZN15StaticGeoParser9StructEndEv
const char* StaticGeoParser::StructEnd()
{
    if (m_330->m_00 != m_338->m_08)
        return "submesh count mismatch";
    if (m_330->m_04 != m_338->m_18)
        return "prototype count mismatch";
    if (m_330->m_08 != m_338->m_28)
        return "instance count mismatch";
    return m_330->m_0c == m_338->m_48 ? NULL : "material instance count mismatch";
}

// Integer value of a DOM node, 0 when it is not an integer.  INFERRED: inline helper (the same
// test is repeated for each count in ParseGeometryAlt).
static inline int32_t DomInt(const Unk_JsonDomValue* v)
{
    return v->m_type == kJsonDomInt ? v->m_int : 0;
}

// @func 0x00c294a0
// render-22.  Reads the counts and visits the "SubMesh" entries of a geometry file through the
// JSON DOM (json-dom.cpp).  Original: pCtx is not used, the per-sub-mesh lookups are discarded,
// the DOM is never released, and the function always returns false.
bool ParseGeometryAlt(void* pCtx, const char* path, Unk_GeometryDesc* pGeometryDesc)
{
    (void)pCtx;
    RECON_ASSERT(pGeometryDesc, "pGeometryDesc", JSON_MESH_FILE, "ParseGeometryAlt", 0x10ac);
    memset(pGeometryDesc, 0, sizeof(*pGeometryDesc));
    Unk_JsonDomValue* root = sub_0b5a4a0(path);
    if (root == NULL)
        return false;
    Unk_JsonDomValue level = *sub_0b5a8a0(root, "Level");
    pGeometryDesc->m_08 = DomInt(sub_0b5a8a0(&level, "NumSubMeshes"));
    pGeometryDesc->m_18 = DomInt(sub_0b5a8a0(&level, "NumPrototypes"));
    pGeometryDesc->m_28 = DomInt(sub_0b5a8a0(&level, "NumInstances"));
    pGeometryDesc->m_38 = DomInt(sub_0b5a8a0(&level, "NumTextures"));
    pGeometryDesc->m_48 = DomInt(sub_0b5a8a0(&level, "NumMaterialInstances"));
    if (pGeometryDesc->m_08 == 0)
        return false;
    pGeometryDesc->m_10 = NewSubMeshDescs(pGeometryDesc->m_08);
    if (level.m_type != kJsonDomMap)
        return false;
    for (Unk_JsonDomMapElem* e = level.u_map->m_10; e; e = e->m_10) {
        if (Unk_NgenStrEq(e->m_00, "SubMesh")) {
            sub_0b5a8a0(e->m_08, "Name");
            sub_0b5a8a0(e->m_08, "NumVertexes");
            sub_0b5a8a0(e->m_08, "NumIndexes");
            sub_0b5a8a0(e->m_08, "NumVertexStreams");
            sub_0b5a8a0(e->m_08, "NumInstanceVertexStreams");
        }
    }
    return false;
}

// @func 0x00c29750
// Reads a static geometry JSON file into *pGeometryDesc.  pCtx is the parse state handed to
// Callback<0> (render.h keeps it void*).  On a parse error the text is cut after the line
// following the last complete line before the error (UNRESOLVED: its use is compiled out).
bool ParseGeometry(void* pCtx, const char* path, Unk_GeometryDesc* pGeometryDesc)
{
    RECON_ASSERT(pGeometryDesc, "pGeometryDesc", JSON_MESH_FILE, "ParseGeometry", 0x10d8);
    memset(pGeometryDesc, 0, sizeof(*pGeometryDesc));
    (void)__builtin_ia32_rdtsc();   // timing; values discarded

    Unk_AllocContext ctx = { 8 };
    Unk_FileData buf = { NULL, 0 };
    PushAllocator(&ctx, "", 0, "");
    bool read = sub_0c1ed20(&buf, path);
    PopAllocator();
    if (!read)
        return false;
    (void)__builtin_ia32_rdtsc();
    (void)__builtin_ia32_rdtsc();

    StructParser root;
    Unk_JmGeoCounts counts;
    Unk_GeometryDesc desc;           // INFERRED: cleared below; the original has no earlier stores
    StaticGeoParser geo(&counts, &desc);
    const Unk_JmKeyDesc keys[] = {
        { "Level", &geo },
        { "Actor", &geo },
    };
    root.SetKeys(keys, false);
    memset(&counts, 0, sizeof(counts));
    memset(&desc, 0, sizeof(desc));

    Unk_JmState* state = (Unk_JmState*)pCtx;
    state->m_curr = &root;
    state->m_error = NULL;
    Unk_JsonConfig config;
    init_JSON_config(&config);
    config.callback = (Unk_JsonCallback)Callback<0>;
    config.callback_ctx = state;
    Unk_JsonParser* jc = new_JSON_parser(&config);

    (void)__builtin_ia32_rdtsc();
    (void)__builtin_ia32_rdtsc();
    char*    data = (char*)buf.m_00;
    uint64_t size = buf.m_08;
    bool     ok = true;
    uint32_t prevLine = 0;
    uint32_t line = 0;
    for (uint64_t i = 0; i < size;) {
        int c = data[i++];
        if (c == '\n') {
            prevLine = line;
            line = (uint32_t)i;
        }
        int charOk = JSON_parser_char(jc, c);
        const char* error = state->m_error;
        if (charOk && !error)
            continue;
        int err = JSON_parser_get_last_error(jc);
        if (!error && !err)
            continue;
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
    (void)__builtin_ia32_rdtsc();
    JSON_parser_done(jc);
    delete_JSON_parser(jc);
    if (ok)
        memcpy(pGeometryDesc, &desc, sizeof(desc));
    sub_0c1ecf0(&buf);
    return ok;
}

// ---------------------------------------------------------------------------------------------
// Effect file (render-22): { "NumTechniques": n, "Techniques": [ { "BlendState", "DepthStencil",
// "CullFaceEnable", "CullFace", "VsStage", "PsStage", "NumVertexAttributes",
// "VertexAttributes" }, ... ] }
// All records are file-local (INFERRED layouts from the offsets the parsers write).
// ---------------------------------------------------------------------------------------------
struct Unk_JmFxConstant {            // 0x20 bytes, element of "Constants"
    uint64_t    m_00;                // UNRESOLVED: no key writes it (cleared by StructBegin)
    const char* m_08;                // "DefaultValue"
    int32_t     m_10;                // "BufferIndex"
    int32_t     m_14;                // "BufferOffset"
    int32_t     m_18;                // "Size"
    uint8_t     pad_1c[4];
};
struct Unk_JmFxCBuffer {             // 0x30 bytes, element of "ConstantBuffers"
    Unk_JmFxConstant* m_00;          // "Constants"
    int32_t           m_08;          // "NumConstants"
    int32_t           m_0c;          // "ByteSize"
    int32_t           m_10;          // "Hash"
    uint32_t          m_14;          // "Scope" (string id)
    uint32_t          m_18;          // "Semantic" (string id)
    uint8_t           m_1c[0x10];    // UNRESOLVED: copied, never written by a key
    int32_t           m_2c;          // UNRESOLVED: copied, never written by a key
};
struct Unk_JmFxSampler {             // 0x3c bytes, element of "Samplers"
    int32_t m_00;                    // UNRESOLVED: no key writes it
    int32_t m_04;                    // "BindPoint"
    int32_t m_08;                    // "Filter"
    int32_t m_0c;                    // "WrapU"
    int32_t m_10;                    // "WrapV"
    int32_t m_14;                    // "WrapW"
    int32_t m_18;                    // "ComparisonFunc"
    float   m_1c;                    // "MinLod"
    float   m_20;                    // "MaxLod"
    int32_t m_24;                    // "MaxAnisotropy"
    float   m_28;                    // "MipLodBias"
    float   m_2c[4];                 // "BorderColor"
};
static_assert(sizeof(Unk_JmFxSampler) == 0x3c, "Unk_JmFxSampler");
struct Unk_JmFxTexBinding {          // 8 bytes, element of a stage's "Textures"
    int32_t m_00;                    // UNRESOLVED: no key writes it
    int32_t m_04;                    // "BindPoint"
};
struct Unk_JmFxStage {               // 0x38 bytes, "VsStage" / "PsStage"
    int32_t             m_00;        // "NumSamplers"
    int32_t             m_04;        // "NumTextures"
    int32_t             m_08;        // "NumConstantBuffers"
    uint8_t             pad_0c[4];
    Unk_JmFxSampler*    m_10;        // "Samplers"
    Unk_JmFxTexBinding* m_18;        // "Textures"
    Unk_JmFxCBuffer*    m_20;        // "ConstantBuffers"
    uint8_t             pad_28[0x10];
};
static_assert(sizeof(Unk_JmFxStage) == 0x38, "Unk_JmFxStage");
struct Unk_JmFxAttrib {              // 0x10 bytes, element of "VertexAttributes"
    int32_t m_00;                    // UNRESOLVED: no key writes it
    int32_t m_04;                    // "Index" and "SemanticIndex" (both keys write here)
    int32_t m_08;                    // "ResourceIndex"
    int32_t m_0c;                    // "Type"
};
struct Unk_JmFxBlend {               // 0x30 bytes, "BlendState"
    bool    m_00;                    // "AlphaToCoverage"
    bool    m_01;                    // "BlendEnable"
    uint8_t pad_02[2];
    int32_t m_04;                    // "BlendEqClr"
    int32_t m_08;                    // "BlendSrcClr"
    int32_t m_0c;                    // "BlendDstClr"
    int32_t m_10;                    // "BlendEqAlpha"
    int32_t m_14;                    // "BlendSrcAlpha"
    int32_t m_18;                    // "BlendDstAlpha"
    float   m_1c[4];                 // "BlendFactors"
    int32_t m_2c;                    // "ColorMask"
};
static_assert(sizeof(Unk_JmFxBlend) == 0x30, "Unk_JmFxBlend");
struct Unk_JmFxDepth {               // 8 bytes, "DepthStencil"
    bool    m_00;                    // "EnableDepthTest"
    bool    m_01;                    // "DepthMask"
    uint8_t pad_02[2];
    int32_t m_04;                    // "DepthFunc"
};
struct Unk_JmFxTechnique {           // 0xd0 bytes, element of "Techniques"
    uint8_t         pad_00[0x10];
    Unk_JmFxAttrib* m_10;            // "VertexAttributes"
    int32_t         m_18;            // "NumVertexAttributes" [N m_numAttribs]
    bool            m_1c;            // "CullFaceEnable"
    uint8_t         pad_1d[3];
    int32_t         m_20;            // "CullFace"
    uint8_t         m_24[0x30];      // Unk_JmFxBlend (4-byte aligned here)
    uint8_t         m_54[8];         // Unk_JmFxDepth
    uint8_t         pad_5c[4];
    Unk_JmFxStage   m_60;            // "VsStage"
    Unk_JmFxStage   m_98;            // "PsStage"
};
static_assert(sizeof(Unk_JmFxTechnique) == 0xd0, "Unk_JmFxTechnique");
struct Unk_JmFxEffect {              // 0x10 bytes, ParseEffect's result
    Unk_JmFxTechnique* m_00;         // "Techniques"
    int32_t            m_08;         // "NumTechniques"
};

// String converted to a string id (vt_14f3fc8, 0x18 bytes).
class Unk_Jm14f3fc8 : public Unk_JmStringParser {
public:
    explicit Unk_Jm14f3fc8(uint32_t* target) : m_10(target) { m_08 = NULL; }
    Unk_JmResult vf_10(char* name);    // 0xc3a840

    uint32_t* m_10;
};

// @func 0x00c3a840 sym=_ZN13Unk_Jm14f3fc85vf_10EPc
// The copied name is not freed (original).
Unk_JmResult Unk_Jm14f3fc8::vf_10(char* name)
{
    uint32_t* pTarget = m_10;
    if (pTarget)
        *pTarget = StringToStringId(name, true);
    return sub_0c28f90();
}

// Float stored through a pointer (vt_14f4088, 0x18 bytes).  Integers are rejected.
class Unk_Jm14f4088 : public Unk_JmParser {
public:
    explicit Unk_Jm14f4088(float* target) : m_10(target) { m_08 = NULL; }
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc3b0d0
    virtual Unk_JmResult Float(float value);                     // 0xc3b100

    float* m_10;
};

// @func 0x00c3b0d0 sym=_ZN13Unk_Jm14f40886OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_Jm14f4088::OnData(int type, const Unk_JsonValue* value)
{
    if (type == kJmFloat)
        return Float((float)value->vu.float_value);
    return sub_0c28fd0("expected float");
}

// @func 0x00c3b100 sym=_ZN13Unk_Jm14f40885FloatEf
// No NULL check (original).
Unk_JmResult Unk_Jm14f4088::Float(float value)
{
    *m_10 = value;
    return sub_0c28f90();
}

// "Vector4" for "BlendFactors" and "BorderColor" (vt_14f3db0, 0x28 bytes).
class Unk_Jm14f3db0 : public Unk_JmArrayParser {
public:
    const char* ArrayBegin();                                                  // 0xc39070
    const char* vf_18(int32_t count);                                          // 0xc39080
    const char* ArrayElement(int32_t index, int type, const Unk_JsonValue* value);  // 0xc390a0

    float m_18[4];
};

// @func 0x00c39070 sym=_ZN13Unk_Jm14f3db010ArrayBeginEv
const char* Unk_Jm14f3db0::ArrayBegin()
{
    return NULL;
}

// @func 0x00c39080 sym=_ZN13Unk_Jm14f3db05vf_18Ei
const char* Unk_Jm14f3db0::vf_18(int32_t count)
{
    return count == 4 ? NULL : "Vector size not corresponding";
}

// @func 0x00c390a0 sym=_ZN13Unk_Jm14f3db012ArrayElementEiiPK13Unk_JsonValue
const char* Unk_Jm14f3db0::ArrayElement(int32_t index, int type, const Unk_JsonValue* value)
{
    if (index > 3)
        return "Vector has too many elements";
    // Q14: tests written in the reverse of the order the original compares them.
    if (type == kJmInteger)
        m_18[index] = (float)value->vu.integer_value;
    else if (type == kJmFloat)
        m_18[index] = (float)value->vu.float_value;
    else
        return "Expected floating point or integer value";
    return NULL;
}

// One constant (vt_14f3f70, 0x350 bytes).
class Unk_Jm14f3f70 : public StructParser {
public:
    Unk_Jm14f3f70();                 // 0xc3a490
    const char* StructBegin();       // 0xc3a830

    Unk_JmFxConstant m_330;
};
static_assert(sizeof(Unk_Jm14f3f70) == 0x350, "Unk_Jm14f3f70");

// @func 0x00c3a490 sym=_ZN13Unk_Jm14f3f70C2Ev
Unk_Jm14f3f70::Unk_Jm14f3f70()
{
    const Unk_JmKeyDesc keys[] = {
        { "BufferIndex", new Unk_JmIntTarget(&m_330.m_10) },
        { "BufferOffset", new Unk_JmIntTarget(&m_330.m_14) },
        { "Size", new Unk_JmIntTarget(&m_330.m_18) },
        { "DefaultValue", new Unk_JmStringTarget(&m_330.m_08) },
    };
    SetKeys(keys, false);
}

// @func 0x00c3a830 sym=_ZN13Unk_Jm14f3f7011StructBeginEv
const char* Unk_Jm14f3f70::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// "Constants" (vt_14f3f30, 0x28 bytes).
class Unk_Jm14f3f30 : public Unk_JmObjArray<Unk_Jm14f3f70> {
public:
    Unk_Jm14f3f30(Unk_Jm14f3f70* element, Unk_JmFxCBuffer* cb) : Unk_JmObjArray<Unk_Jm14f3f70>(element), m_20(cb) {}
    const char* vf_10();                                                       // 0xc3a3f0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc3a430
    const char* ArrayElementEnd(int32_t index);                                // 0xc3a440
    const char* vf_28(int32_t count);                                          // 0xc3a470

    Unk_JmFxCBuffer* m_20;
};

// @func 0x00c3a2f0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3f70E6OnDataEiPK13Unk_JsonValue
// @func 0x00c3a390 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3f70E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3f70>;

// @func 0x00c3a3f0 sym=_ZN13Unk_Jm14f3f305vf_10Ev
const char* Unk_Jm14f3f30::vf_10()
{
    Unk_JmFxCBuffer* cb = m_20;
    if (cb->m_08 > 0)
        cb->m_00 = new Unk_JmFxConstant[cb->m_08];
    else
        cb->m_00 = NULL;
    return NULL;
}

// @func 0x00c3a430 sym=_ZN13Unk_Jm14f3f305vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3f30::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c3a440 sym=_ZN13Unk_Jm14f3f3015ArrayElementEndEi
const char* Unk_Jm14f3f30::ArrayElementEnd(int32_t index)
{
    if (m_20->m_08 <= index)
        return "Too many constants";
    m_20->m_00[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c3a470 sym=_ZN13Unk_Jm14f3f305vf_28Ei
const char* Unk_Jm14f3f30::vf_28(int32_t count)
{
    return m_20->m_08 == count ? NULL : "Num constants mismatch";
}

// One constant buffer (vt_14f3ed8, 0x360 bytes).
class Unk_Jm14f3ed8 : public StructParser {
public:
    Unk_Jm14f3ed8();                 // 0xc39e30
    const char* StructBegin();       // 0xc3a2d0

    Unk_JmFxCBuffer m_330;
};
static_assert(sizeof(Unk_Jm14f3ed8) == 0x360, "Unk_Jm14f3ed8");

// @func 0x00c39e30 sym=_ZN13Unk_Jm14f3ed8C2Ev
Unk_Jm14f3ed8::Unk_Jm14f3ed8()
{
    const Unk_JmKeyDesc keys[] = {
        { "ByteSize", new Unk_JmIntTarget(&m_330.m_0c) },
        { "NumConstants", new Unk_JmIntTarget(&m_330.m_08) },
        { "Constants", new Unk_Jm14f3f30(new Unk_Jm14f3f70, &m_330) },
        { "Hash", new Unk_JmIntTarget(&m_330.m_10) },
        { "Scope", new Unk_Jm14f3fc8(&m_330.m_14) },
        { "Semantic", new Unk_Jm14f3fc8(&m_330.m_18) },
    };
    SetKeys(keys, false);
}

// @func 0x00c3a2d0 sym=_ZN13Unk_Jm14f3ed811StructBeginEv
const char* Unk_Jm14f3ed8::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// "ConstantBuffers" (vt_14f3e98, 0x28 bytes).
class Unk_Jm14f3e98 : public Unk_JmObjArray<Unk_Jm14f3ed8> {
public:
    Unk_Jm14f3e98(Unk_Jm14f3ed8* element, Unk_JmFxStage* stage) : Unk_JmObjArray<Unk_Jm14f3ed8>(element), m_20(stage) {}
    const char* vf_10();                                                       // 0xc39d40
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc39d90
    const char* ArrayElementEnd(int32_t index);                                // 0xc39da0
    const char* vf_28(int32_t count);                                          // 0xc39e10

    Unk_JmFxStage* m_20;
};

// @func 0x00c39c40 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3ed8E6OnDataEiPK13Unk_JsonValue
// @func 0x00c39ce0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3ed8E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3ed8>;

// @func 0x00c39d40 sym=_ZN13Unk_Jm14f3e985vf_10Ev
// A negative count is not rejected here (the test is != 0).
const char* Unk_Jm14f3e98::vf_10()
{
    Unk_JmFxStage* stage = m_20;
    if (stage->m_08 != 0)
        stage->m_20 = new Unk_JmFxCBuffer[stage->m_08];
    else
        stage->m_20 = NULL;
    return NULL;
}

// @func 0x00c39d90 sym=_ZN13Unk_Jm14f3e985vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3e98::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c39da0 sym=_ZN13Unk_Jm14f3e9815ArrayElementEndEi
const char* Unk_Jm14f3e98::ArrayElementEnd(int32_t index)
{
    if (m_20->m_08 <= index)
        return "too many constant buffers";
    Unk_JmFxCBuffer* d = &m_20->m_20[index];
    const Unk_JmFxCBuffer& s = m_pElementParser->m_330;
    d->m_10 = s.m_10;
    d->m_00 = s.m_00;
    d->m_08 = s.m_08;
    d->m_0c = s.m_0c;
    d->m_14 = s.m_14;
    d->m_18 = s.m_18;
    d->m_2c = s.m_2c;
    memcpy(d->m_1c, s.m_1c, sizeof(d->m_1c));
    return NULL;
}

// @func 0x00c39e10 sym=_ZN13Unk_Jm14f3e985vf_28Ei
const char* Unk_Jm14f3e98::vf_28(int32_t count)
{
    return m_20->m_08 == count ? NULL : "Num constant buffers mismatch";
}

// One sampler (vt_14f4030, 0x398 bytes).
class Unk_Jm14f4030 : public StructParser {
public:
    Unk_Jm14f4030();                 // 0xc3aa30
    const char* StructBegin();       // 0xc3b070
    const char* StructEnd();         // 0xc3b090

    Unk_JmFxSampler m_330;
    Unk_Jm14f3db0   m_370;           // "BorderColor"
};
static_assert(sizeof(Unk_Jm14f4030) == 0x398, "Unk_Jm14f4030");

// @func 0x00c3aa30 sym=_ZN13Unk_Jm14f4030C2Ev
Unk_Jm14f4030::Unk_Jm14f4030()
{
    const Unk_JmKeyDesc keys[] = {
        { "BindPoint", new Unk_JmIntTarget(&m_330.m_04) },
        { "ComparisonFunc", new Unk_JmIntTarget(&m_330.m_18) },
        { "Filter", new Unk_JmIntTarget(&m_330.m_08) },
        { "WrapU", new Unk_JmIntTarget(&m_330.m_0c) },
        { "WrapV", new Unk_JmIntTarget(&m_330.m_10) },
        { "WrapW", new Unk_JmIntTarget(&m_330.m_14) },
        { "MinLod", new Unk_Jm14f4088(&m_330.m_1c) },
        { "MaxLod", new Unk_Jm14f4088(&m_330.m_20) },
        { "MaxAnisotropy", new Unk_JmIntTarget(&m_330.m_24) },
        { "MipLodBias", new Unk_Jm14f4088(&m_330.m_28) },
        { "BorderColor", &m_370 },
    };
    SetKeys(keys, false);
}

// @func 0x00c3b070 sym=_ZN13Unk_Jm14f403011StructBeginEv
const char* Unk_Jm14f4030::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c3b090 sym=_ZN13Unk_Jm14f40309StructEndEv
const char* Unk_Jm14f4030::StructEnd()
{
    m_330.m_2c[0] = m_370.m_18[0];
    m_330.m_2c[1] = m_370.m_18[1];
    m_330.m_2c[2] = m_370.m_18[2];
    m_330.m_2c[3] = m_370.m_18[3];
    return NULL;
}

// "Samplers" (vt_14f3ff0, 0x28 bytes).
class Unk_Jm14f3ff0 : public Unk_JmObjArray<Unk_Jm14f4030> {
public:
    Unk_Jm14f3ff0(Unk_Jm14f4030* element, Unk_JmFxStage* stage) : Unk_JmObjArray<Unk_Jm14f4030>(element), m_20(stage) {}
    const char* vf_10();                                                       // 0xc3a970
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc3a9c0
    const char* ArrayElementEnd(int32_t index);                                // 0xc3a9d0
    const char* vf_28(int32_t count);                                          // 0xc3aa10

    Unk_JmFxStage* m_20;
};

// @func 0x00c3a870 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f4030E6OnDataEiPK13Unk_JsonValue
// @func 0x00c3a910 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f4030E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f4030>;

// @func 0x00c3a970 sym=_ZN13Unk_Jm14f3ff05vf_10Ev
const char* Unk_Jm14f3ff0::vf_10()
{
    Unk_JmFxStage* stage = m_20;
    if (stage->m_00 > 0)
        stage->m_10 = new Unk_JmFxSampler[stage->m_00];
    else
        stage->m_10 = NULL;
    return NULL;
}

// @func 0x00c3a9c0 sym=_ZN13Unk_Jm14f3ff05vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3ff0::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c3a9d0 sym=_ZN13Unk_Jm14f3ff015ArrayElementEndEi
const char* Unk_Jm14f3ff0::ArrayElementEnd(int32_t index)
{
    if (m_20->m_00 <= index)
        return "Too many samplers";
    m_20->m_10[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c3aa10 sym=_ZN13Unk_Jm14f3ff05vf_28Ei
// Fewer samplers than "NumSamplers" are accepted and the count is lowered (original).
const char* Unk_Jm14f3ff0::vf_28(int32_t count)
{
    if (m_20->m_00 < count)
        return "Num samplers mismatch";
    m_20->m_00 = count;
    return NULL;
}

// One texture binding (vt_14f40f0, 0x338 bytes).  The constructor is inline [V 0xc39460].
class Unk_Jm14f40f0 : public StructParser {
public:
    Unk_Jm14f40f0()
    {
        const Unk_JmKeyDesc keys[] = {
            { "BindPoint", new Unk_JmIntTarget(&m_330.m_04) },
        };
        SetKeys(keys, false);
    }
    const char* StructBegin();       // 0xc3b2c0

    Unk_JmFxTexBinding m_330;
};

// @func 0x00c3b2c0 sym=_ZN13Unk_Jm14f40f011StructBeginEv
const char* Unk_Jm14f40f0::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// A stage's "Textures" (vt_14f40b0, 0x28 bytes).
class Unk_Jm14f40b0 : public Unk_JmObjArray<Unk_Jm14f40f0> {
public:
    Unk_Jm14f40b0(Unk_Jm14f40f0* element, Unk_JmFxStage* stage) : Unk_JmObjArray<Unk_Jm14f40f0>(element), m_20(stage) {}
    const char* vf_10();                                                       // 0xc3b210
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc3b260
    const char* ArrayElementEnd(int32_t index);                                // 0xc3b270
    const char* vf_28(int32_t count);                                          // 0xc3b2a0

    Unk_JmFxStage* m_20;
};

// @func 0x00c3b110 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f40f0E6OnDataEiPK13Unk_JsonValue
// @func 0x00c3b1b0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f40f0E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f40f0>;

// @func 0x00c3b210 sym=_ZN13Unk_Jm14f40b05vf_10Ev
const char* Unk_Jm14f40b0::vf_10()
{
    Unk_JmFxStage* stage = m_20;
    if (stage->m_04 > 0)
        stage->m_18 = new Unk_JmFxTexBinding[stage->m_04];
    else
        stage->m_18 = NULL;
    return NULL;
}

// @func 0x00c3b260 sym=_ZN13Unk_Jm14f40b05vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f40b0::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c3b270 sym=_ZN13Unk_Jm14f40b015ArrayElementEndEi
const char* Unk_Jm14f40b0::ArrayElementEnd(int32_t index)
{
    if (m_20->m_04 <= index)
        return "too many textures";
    m_20->m_18[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c3b2a0 sym=_ZN13Unk_Jm14f40b05vf_28Ei
const char* Unk_Jm14f40b0::vf_28(int32_t count)
{
    return m_20->m_04 == count ? NULL : "Num textures mismatch";
}

// "VsStage" / "PsStage" (vt_14f3e40, 0x368 bytes).  The output pointer is kept in the
// StructParser field m_18.
class Unk_Jm14f3e40 : public StructParser {
public:
    explicit Unk_Jm14f3e40(Unk_JmFxStage* out);   // 0xc39460
    const char* StructBegin();       // 0xc39c00
    const char* StructEnd();         // 0xc39c20

    Unk_JmFxStage m_330;
};
static_assert(sizeof(Unk_Jm14f3e40) == 0x368, "Unk_Jm14f3e40");

// @func 0x00c39460 sym=_ZN13Unk_Jm14f3e40C2EP13Unk_JmFxStage
Unk_Jm14f3e40::Unk_Jm14f3e40(Unk_JmFxStage* out)
{
    m_18 = (uint64_t)out;
    const Unk_JmKeyDesc keys[] = {
        { "NumConstantBuffers", new Unk_JmIntTarget(&m_330.m_08) },
        { "NumSamplers", new Unk_JmIntTarget(&m_330.m_00) },
        { "NumTextures", new Unk_JmIntTarget(&m_330.m_04) },
        { "ConstantBuffers", new Unk_Jm14f3e98(new Unk_Jm14f3ed8, &m_330) },
        { "Samplers", new Unk_Jm14f3ff0(new Unk_Jm14f4030, &m_330) },
        { "Textures", new Unk_Jm14f40b0(new Unk_Jm14f40f0, &m_330) },
    };
    SetKeys(keys, false);
}

// @func 0x00c39c00 sym=_ZN13Unk_Jm14f3e4011StructBeginEv
const char* Unk_Jm14f3e40::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c39c20 sym=_ZN13Unk_Jm14f3e409StructEndEv
const char* Unk_Jm14f3e40::StructEnd()
{
    *(Unk_JmFxStage*)m_18 = m_330;
    return NULL;
}

// "BlendState" (vt_14f3d58, 0x388 bytes).
class Unk_Jm14f3d58 : public StructParser {
public:
    Unk_Jm14f3d58();                 // 0xc38a40
    const char* StructBegin();       // 0xc39030
    const char* StructEnd();         // 0xc39050

    Unk_Jm14f3db0 m_330;             // "BlendFactors"
    Unk_JmFxBlend m_358;
};
static_assert(sizeof(Unk_Jm14f3d58) == 0x388, "Unk_Jm14f3d58");

// @func 0x00c38a40 sym=_ZN13Unk_Jm14f3d58C2Ev
Unk_Jm14f3d58::Unk_Jm14f3d58()
{
    const Unk_JmKeyDesc keys[] = {
        { "AlphaToCoverage", new Unk_JmBoolTarget(&m_358.m_00, 1) },
        { "BlendEnable", new Unk_JmBoolTarget(&m_358.m_01, 1) },
        { "BlendEqClr", new Unk_JmIntTarget(&m_358.m_04) },
        { "BlendSrcClr", new Unk_JmIntTarget(&m_358.m_08) },
        { "BlendDstClr", new Unk_JmIntTarget(&m_358.m_0c) },
        { "BlendEqAlpha", new Unk_JmIntTarget(&m_358.m_10) },
        { "BlendSrcAlpha", new Unk_JmIntTarget(&m_358.m_14) },
        { "BlendDstAlpha", new Unk_JmIntTarget(&m_358.m_18) },
        { "BlendFactors", &m_330 },
        { "ColorMask", new Unk_JmIntTarget(&m_358.m_2c) },
    };
    SetKeys(keys, false);
}

// @func 0x00c39030 sym=_ZN13Unk_Jm14f3d5811StructBeginEv
const char* Unk_Jm14f3d58::StructBegin()
{
    memset(&m_358, 0, sizeof(m_358));
    return NULL;
}

// @func 0x00c39050 sym=_ZN13Unk_Jm14f3d589StructEndEv
const char* Unk_Jm14f3d58::StructEnd()
{
    memcpy(m_358.m_1c, m_330.m_18, sizeof(m_358.m_1c));
    return NULL;
}

// "DepthStencil" (vt_14f3de8, 0x338 bytes).
class Unk_Jm14f3de8 : public StructParser {
public:
    Unk_Jm14f3de8();                 // 0xc390e0
    const char* StructBegin();       // 0xc39440
    const char* StructEnd();         // 0xc39450

    Unk_JmFxDepth m_330;
};
static_assert(sizeof(Unk_Jm14f3de8) == 0x338, "Unk_Jm14f3de8");

// @func 0x00c390e0 sym=_ZN13Unk_Jm14f3de8C2Ev
Unk_Jm14f3de8::Unk_Jm14f3de8()
{
    const Unk_JmKeyDesc keys[] = {
        { "EnableDepthTest", new Unk_JmBoolTarget(&m_330.m_00, 1) },
        { "DepthMask", new Unk_JmBoolTarget(&m_330.m_01, 1) },
        { "DepthFunc", new Unk_JmIntTarget(&m_330.m_04) },
    };
    SetKeys(keys, false);
}

// @func 0x00c39440 sym=_ZN13Unk_Jm14f3de811StructBeginEv
const char* Unk_Jm14f3de8::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c39450 sym=_ZN13Unk_Jm14f3de89StructEndEv
const char* Unk_Jm14f3de8::StructEnd()
{
    return NULL;
}

// One vertex attribute (vt_14f4188, 0x340 bytes).
class Unk_Jm14f4188 : public StructParser {
public:
    Unk_Jm14f4188();                 // 0xc3b4b0
    const char* StructBegin();       // 0xc3b840

    Unk_JmFxAttrib m_330;
};
static_assert(sizeof(Unk_Jm14f4188) == 0x340, "Unk_Jm14f4188");

// @func 0x00c3b4b0 sym=_ZN13Unk_Jm14f4188C2Ev
// Original: "Index" and "SemanticIndex" store into the same field (+0x334).
Unk_Jm14f4188::Unk_Jm14f4188()
{
    const Unk_JmKeyDesc keys[] = {
        { "Index", new Unk_JmIntTarget(&m_330.m_04) },
        { "SemanticIndex", new Unk_JmIntTarget(&m_330.m_04) },
        { "ResourceIndex", new Unk_JmIntTarget(&m_330.m_08) },
        { "Type", new Unk_JmIntTarget(&m_330.m_0c) },
    };
    SetKeys(keys, false);
}

// @func 0x00c3b840 sym=_ZN13Unk_Jm14f418811StructBeginEv
const char* Unk_Jm14f4188::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// "VertexAttributes" (vt_14f4148, 0x28 bytes).
class Unk_Jm14f4148 : public Unk_JmObjArray<Unk_Jm14f4188> {
public:
    Unk_Jm14f4148(Unk_Jm14f4188* element, Unk_JmFxTechnique* tech)
        : Unk_JmObjArray<Unk_Jm14f4188>(element), m_20(tech) {}
    const char* vf_10();                                                       // 0xc3b3d0 [N ArrayBegin]
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc3b450
    const char* ArrayElementEnd(int32_t index);                                // 0xc3b460
    const char* vf_28(int32_t count);                                          // 0xc3b490

    Unk_JmFxTechnique* m_20;         // [N m_pTechnique]
};

// @func 0x00c3b2d0 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f4188E6OnDataEiPK13Unk_JsonValue
// @func 0x00c3b370 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f4188E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f4188>;

// @func 0x00c3b3d0 sym=_ZN13Unk_Jm14f41485vf_10Ev
const char* Unk_Jm14f4148::vf_10()
{
    RECON_ASSERT(m_20->m_18 > 0, "m_pTechnique->m_numAttribs > 0", JSON_MESH_FILE, "ArrayBegin", 0xd92);
    m_20->m_10 = new Unk_JmFxAttrib[m_20->m_18];
    return NULL;
}

// @func 0x00c3b450 sym=_ZN13Unk_Jm14f41485vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f4148::vf_18(int32_t, int, const Unk_JsonValue*)
{
    return NULL;
}

// @func 0x00c3b460 sym=_ZN13Unk_Jm14f414815ArrayElementEndEi
// The error text is the one of the techniques array (original).
const char* Unk_Jm14f4148::ArrayElementEnd(int32_t index)
{
    if (m_20->m_18 <= index)
        return "Too many techniques";
    m_20->m_10[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c3b490 sym=_ZN13Unk_Jm14f41485vf_28Ei
const char* Unk_Jm14f4148::vf_28(int32_t count)
{
    return m_20->m_18 == count ? NULL : "Num elements not matching";
}

// One technique (vt_14f3d00, 0x410 bytes).
class Unk_Jm14f3d00 : public StructParser {
public:
    Unk_Jm14f3d00();                 // 0xc382d0
    const char* StructBegin();       // 0xc38810
    const char* StructEnd();         // 0xc38850

    Unk_JmFxTechnique m_330;
    Unk_Jm14f3d58*    m_400;         // "BlendState"
    Unk_Jm14f3de8*    m_408;         // "DepthStencil"
};
static_assert(sizeof(Unk_Jm14f3d00) == 0x410, "Unk_Jm14f3d00");

// @func 0x00c382d0 sym=_ZN13Unk_Jm14f3d00C2Ev
// The child parsers are allocated here and never freed.
Unk_Jm14f3d00::Unk_Jm14f3d00()
{
    m_400 = new Unk_Jm14f3d58;
    m_408 = new Unk_Jm14f3de8;
    const Unk_JmKeyDesc keys[] = {
        { "BlendState", m_400 },
        { "DepthStencil", m_408 },
        { "CullFaceEnable", new Unk_JmBoolTarget(&m_330.m_1c, 1) },
        { "CullFace", new Unk_JmIntTarget(&m_330.m_20) },
        { "VsStage", new Unk_Jm14f3e40(&m_330.m_60) },
        { "PsStage", new Unk_Jm14f3e40(&m_330.m_98) },
        { "NumVertexAttributes", new Unk_JmIntTarget(&m_330.m_18) },
        { "VertexAttributes", new Unk_Jm14f4148(new Unk_Jm14f4188, &m_330) },
    };
    SetKeys(keys, false);
}

// @func 0x00c38810 sym=_ZN13Unk_Jm14f3d0011StructBeginEv
const char* Unk_Jm14f3d00::StructBegin()
{
    memset(&m_330, 0, sizeof(m_330));
    return NULL;
}

// @func 0x00c38850 sym=_ZN13Unk_Jm14f3d009StructEndEv
// Only "BlendState" is checked; the depth state is copied in the same branch.
const char* Unk_Jm14f3d00::StructEnd()
{
    for (size_t i = 0; i < m_28; i++) {
        if (Unk_NgenStrEq(m_30[i].m_name, "BlendState")) {
            if (!m_30[i].m_visited)
                break;
            memcpy(m_330.m_24, &m_400->m_358, sizeof(m_330.m_24));
            memcpy(m_330.m_54, &m_408->m_330, sizeof(m_330.m_54));
            return NULL;
        }
    }
    return "didn't visit \"BlendState\"";
}

// "Techniques" (vt_14f3cc0, 0x28 bytes).
class Unk_Jm14f3cc0 : public Unk_JmObjArray<Unk_Jm14f3d00> {
public:
    Unk_Jm14f3cc0(Unk_Jm14f3d00* element, Unk_JmFxEffect* effect)
        : Unk_JmObjArray<Unk_Jm14f3d00>(element), m_20(effect) {}
    const char* vf_10();                                                       // 0xc38160
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc38200
    const char* ArrayElementEnd(int32_t index);                                // 0xc38220
    const char* vf_28(int32_t count);                                          // 0xc382b0

    Unk_JmFxEffect* m_20;
};

// @func 0x00c38060 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3d00E6OnDataEiPK13Unk_JsonValue
// @func 0x00c38100 sym=_ZN14Unk_JmObjArrayI13Unk_Jm14f3d00E8OnReturnEP12Unk_JmParser
template class Unk_JmObjArray<Unk_Jm14f3d00>;

// @func 0x00c38160 sym=_ZN13Unk_Jm14f3cc05vf_10Ev
const char* Unk_Jm14f3cc0::vf_10()
{
    m_20->m_00 = new Unk_JmFxTechnique[m_20->m_08];
    for (int32_t i = 0; i < m_20->m_08; i++)
        memset(&m_20->m_00[i], 0, sizeof(Unk_JmFxTechnique));
    return NULL;
}

// @func 0x00c38200 sym=_ZN13Unk_Jm14f3cc05vf_18EiiPK13Unk_JsonValue
const char* Unk_Jm14f3cc0::vf_18(int32_t index, int, const Unk_JsonValue*)
{
    return index < m_20->m_08 ? NULL : "Too many techniques";
}

// @func 0x00c38220 sym=_ZN13Unk_Jm14f3cc015ArrayElementEndEi
// No bounds check (vf_18 checked the index).
const char* Unk_Jm14f3cc0::ArrayElementEnd(int32_t index)
{
    m_20->m_00[index] = m_pElementParser->m_330;
    return NULL;
}

// @func 0x00c382b0 sym=_ZN13Unk_Jm14f3cc05vf_28Ei
const char* Unk_Jm14f3cc0::vf_28(int32_t count)
{
    return m_20->m_08 == count ? NULL : "Num techniques mismatch";
}

// The root parser of ParseEffect (vt_14f3c68): a StructParser with no overrides.
class Unk_Jm14f3c68 : public StructParser {
};

// @func 0x00c29ce0
// Reads an effect JSON file into *pEffect (16 bytes: techniques, count).  pCtx is the parse
// state handed to Callback<0>.  Same loop as ParseGeometry without the timing reads.
bool ParseEffect(void* pCtx, const char* path, Unk_JmFxEffect* pEffect)
{
    RECON_ASSERT(pEffect, "pEffect", JSON_MESH_FILE, "ParseEffect", 0x1117);
    memset(pEffect, 0, sizeof(*pEffect));

    Unk_AllocContext ctx = { 8 };
    Unk_FileData buf = { NULL, 0 };
    PushAllocator(&ctx, "", 0, "");
    bool read = sub_0c1ed20(&buf, path);
    PopAllocator();
    if (!read)
        return false;

    Unk_Jm14f3c68  root;
    Unk_JmFxEffect effect;
    Unk_JmIntTarget* numTechniques = new Unk_JmIntTarget(&effect.m_08);
    Unk_Jm14f3cc0*   techniques = new Unk_Jm14f3cc0(new Unk_Jm14f3d00, &effect);
    const Unk_JmKeyDesc keys[] = {
        { "NumTechniques", numTechniques },
        { "Techniques", techniques },
    };
    root.SetKeys(keys, false);
    memset(&effect, 0, sizeof(effect));

    Unk_JmState* state = (Unk_JmState*)pCtx;
    state->m_curr = &root;
    state->m_error = NULL;
    Unk_JsonConfig config;
    init_JSON_config(&config);
    config.callback = (Unk_JsonCallback)Callback<0>;
    config.callback_ctx = state;
    Unk_JsonParser* jc = new_JSON_parser(&config);

    char*    data = (char*)buf.m_00;
    uint64_t size = buf.m_08;
    bool     ok = true;
    uint32_t prevLine = 0;
    uint32_t line = 0;
    for (uint64_t i = 0; i < size;) {
        int c = data[i++];
        if (c == '\n') {
            prevLine = line;
            line = (uint32_t)i;
        }
        int charOk = JSON_parser_char(jc, c);
        const char* error = state->m_error;
        if (charOk && !error)
            continue;
        int err = JSON_parser_get_last_error(jc);
        if (!error && !err)
            continue;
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
    JSON_parser_done(jc);
    delete_JSON_parser(jc);
    if (ok)
        *pEffect = effect;
    sub_0c1ecf0(&buf);
    return ok;
}
