// shared/src/ndlib/render/ngen/json-mesh.cpp (TU 1442, 0xc28210..0xc3b84f, 259 functions).
// Path from the assert strings (unique-cpp-path-string).  Reconstruction by render-5, partial:
// 106 of 259 functions (0xc28210..0xc31670 with gaps); see docs/subsystems/ndlib-render.md,
// "ngen/json-mesh.cpp", for what is done and what is not.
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
//  * ParseGeometryAlt (0xc294a0, not reconstructed) reads the counts and the "SubMesh" entries
//    from a DOM, never releases the DOM and always returns false.
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[]), operator new[](size_t, uint32_t)
#include "unk/ndlib-io.h"         // JSON_parser, Unk_JsonValue, Unk_FileBuffer
#include "unk/ndlib-util.h"       // sub_0bfdd60
#include "unk/render.h"           // Unk_GeometryDesc, json-dom, Unk_NgenStrEq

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
    Unk_JmGeoCounts() : m_00(0), m_04(0), m_08(0), m_0c(0), m_10(0) {}
    int32_t  m_00;                   // sub-meshes parsed
    int32_t  m_04;                   // prototypes
    int32_t  m_08;                   // instances
    int32_t  m_0c;                   // material instances
    uint64_t m_10;                   // UNRESOLVED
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
    explicit Unk_JmIntTarget(int32_t* target) : m_10(NULL), m_18(target) {}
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
    Unk_JmResult Int(int32_t value);   // 0xc2f2c0

    Unk_GeoDescMesh* m_10;           // +0x10 [N m_pSubMesh]
    uint64_t         m_18;           // +0x18 UNRESOLVED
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
    Unk_JmResult Int(int32_t value);   // 0xc2f3c0

    uint64_t         m_10;           // +0x10 UNRESOLVED
    uint64_t         m_18;           // +0x18 UNRESOLVED
    Unk_GeoDescMesh* m_20;           // +0x20 [N m_pSubMesh]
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
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2f130

    bool*   m_10;                    // +0x10 target
    int32_t m_18;                    // +0x18 zero: store the inverted value
};

// @func 0x00c2f130 sym=_ZN16Unk_JmBoolTarget6OnDataEiPK13Unk_JsonValue
Unk_JmResult Unk_JmBoolTarget::OnData(int type, const Unk_JsonValue*)
{
    if (type != kJmTrue && type != kJmFalse)
        return sub_0c28fd0("expected boolean");
    if (m_10)
        *m_10 = m_18 ? (type == kJmTrue) : (type != kJmTrue);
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
    Unk_JmU16List() : m_18(NULL), m_20(0), m_28(0) {}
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
    Unk_JmFloatList() : m_18(NULL), m_20(0), m_28(0) {}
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
    uint16_t* m_08;                  // +0x08 joint indices
    float*    m_10;                  // +0x10 weights
};

class Unk_Jm14f2f78 : public Unk_JmParser {
public:
    Unk_JmResult OnData(int type, const Unk_JsonValue* value);   // 0xc2dca0
    const char*  OnReturn(Unk_JmParser* parser);                   // 0xc2de70

    Unk_GeoDescMesh*     m_10;       // +0x10 [N m_pSubMesh]
    Unk_JmU16List        m_18;       // +0x18 joint list of one vertex
    Unk_JmFloatList      m_48;       // +0x48 weight list of one vertex
    int32_t              m_78;       // +0x78 lists read (two per vertex)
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
        m_80[vtxIdx].m_numWeights = n;
        if (n == 0) {
            m_80[vtxIdx].m_08 = NULL;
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
    // INFERRED: built by the sub-mesh parser constructor (0xc2b090).
    Unk_Jm14f3078(Unk_JmWrinkleParser* element, int32_t* count)
        : Unk_JmObjArray<Unk_JmWrinkleParser>(element), m_20(count), m_28(NULL) {}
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

// Object with one 8-byte and one bool field cleared on '{' (vt_14f3110).  UNRESOLVED: the
// constructor and the keys are in the sub-mesh parser constructor 0xc2b090 (not reconstructed).
class Unk_Jm14f3110 : public StructParser {
public:
    const char* StructBegin();       // 0xc2f110

    uint64_t m_330;
    bool     m_338;
};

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
    return index >= 16 ? "More than 16 formats" : NULL;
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

// "Stream": the stream data as floats into a table of m_20 bytes (vt_14f3338, 0x30 bytes).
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
    if (type != kJmInteger && type != kJmFloat)
        return "Strided stream elements must be integer or float";
    float f = type == kJmInteger ? (float)value->vu.integer_value : (float)value->vu.float_value;
    size_t at = (size_t)(int64_t)index * sizeof(float);
    if (at >= m_20)
        return "Too many elements in stream";
    *(float*)((char*)m_18 + at) = f;
    return NULL;
}

// One vertex stream (vt_14f3268, 0x498 bytes).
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
    if (m_348 > 0) {
        m_468.m_20 = (int64_t)m_348 * sizeof(float);
    } else {
        if (!m_350)
            return "Shouldn't happen";
        m_468.m_20 = (int64_t)*m_350 * m_330.m_02;
    }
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

// "VertexStreams" of a sub-mesh (vt_14f3228).
class Unk_Jm14f3228 : public Unk_JmObjArray<Unk_JmStreamParser> {
public:
    const char* vf_10();                                                       // 0xc2f5c0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc2f5d0
    const char* ArrayElementEnd(int32_t index);                                // 0xc2f5f0
    const char* vf_28(int32_t count);                                          // 0xc2f640

    Unk_GeoDescMesh* m_20;           // [N m_pSubMesh]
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

// "InstanceVertexStreams" of a sub-mesh (vt_14f3370).
class Unk_Jm14f3370 : public Unk_JmObjArray<Unk_JmStreamParser> {
public:
    const char* vf_10();                                                       // 0xc303d0
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);    // 0xc303e0
    const char* ArrayElementEnd(int32_t index);                                // 0xc30400
    const char* vf_28(int32_t count);                                          // 0xc30450

    Unk_GeoDescMesh* m_20;           // [N m_pSubMesh]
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
    void*   m_08;                    // UNRESOLVED: the four tables are filled by 0xc30e30 from the
    void*   m_10;                    // "Adjacencies", "Valences", "Offsets", "Mask" parsers of
    void*   m_18;                    // the AdjacencyInfoParser constructor 0xc30510 (not
    void*   m_20;                    // reconstructed); key-to-field order not established.
};
// INFERRED: unk/render.h types +0x80 as `const Unk_GeoMeshSkinRef*` (render-3); this TU stores a
// 0x28-byte record there, accessed by offset until the two views are reconciled.
static inline Unk_JmAdjInfo*& SubMeshAdjInfo(Unk_GeoDescMesh* m) { return *(Unk_JmAdjInfo**)((char*)m + 0x80); }

// vt_14f33b0: allocates the adjacency record.
class Unk_Jm14f33b0 : public Unk_JmIntParser {
public:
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

// ---------------------------------------------------------------------------------------------
// Sub-meshes
// ---------------------------------------------------------------------------------------------

// "SubMesh" (0x13f0 bytes).  UNRESOLVED: only the fields used by 0xc2d700 are declared; the
// constructor 0xc2b090 and StructEnd 0xc2d750 are not reconstructed.
class Unk_JmSubMeshParser : public StructParser {
public:
    Unk_JmSubMeshParser(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc2b090
    const char* StructBegin();       // 0xc2d700
    const char* StructEnd();         // 0xc2d750

    Unk_JmGeoCounts*  m_330;
    Unk_GeometryDesc* m_338;
    Unk_GeoDescMesh   m_340;         // sub-mesh being parsed
    int32_t           m_3c8;
    int32_t           m_3cc;
    uint8_t           m_3d0[0x13f0 - 0x3d0];   // UNRESOLVED: child parsers
};

// @func 0x00c2d700 sym=_ZN19Unk_JmSubMeshParser11StructBeginEv
const char* Unk_JmSubMeshParser::StructBegin()
{
    memset(&m_340, 0, 0x90);         // m_340, m_3c8, m_3cc
    return m_330->m_00 < m_338->m_08 ? NULL : "Too many sub meshes";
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
// Static geometry file: { "Level" | "Actor": { ... } }
// ---------------------------------------------------------------------------------------------

// Element parsers of the remaining top-level keys.  UNRESOLVED: constructors (and everything
// else) not reconstructed; only the constructor signatures [V 0xc2a8f8..0xc2aa57] and the object
// sizes (operator new) are known.
class Unk_Jm_c31790 : public StructParser {       // "Prototype"
public:
    Unk_Jm_c31790(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc31790
    uint8_t m_330[0x1028 - 0x330];
};
class Unk_Jm_c33b50 : public StructParser {       // "Instance"
public:
    Unk_Jm_c33b50(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc33b50
    uint8_t m_330[0x410 - 0x330];
};
class Unk_Jm_c36350 : public StructParser {       // element of "Textures"
public:
    Unk_Jm_c36350();                                                   // 0xc36350
    uint8_t m_330[0x358 - 0x330];
};
class Unk_Jm_c36f90 : public StructParser {       // "MaterialInstance"
public:
    Unk_Jm_c36f90(Unk_JmGeoCounts* counts, Unk_GeometryDesc* desc);   // 0xc36f90
    uint8_t m_330[0x388 - 0x330];
};

// "Textures" (vt_14f3980, 0x30 bytes).  UNRESOLVED: slots 0xc36110..0xc36330 not reconstructed.
class Unk_Jm14f3980 : public Unk_JmObjArray<Unk_Jm_c36350> {
public:
    Unk_Jm14f3980(Unk_Jm_c36350* element, int32_t* count, void** table)
        : Unk_JmObjArray<Unk_Jm_c36350>(element), m_20(count), m_28(table) {}
    const char* vf_10();
    const char* vf_18(int32_t index, int type, const Unk_JsonValue* value);
    const char* ArrayElementEnd(int32_t index);
    const char* vf_28(int32_t count);

    int32_t* m_20;                   // &desc->m_38
    void**   m_28;                   // &desc->m_40
};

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
    Unk_FileBuffer buf = { NULL, 0 };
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
    char*    data = buf.m_00;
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
