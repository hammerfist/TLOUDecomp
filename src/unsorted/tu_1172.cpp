// TU 1172 (0xa49c70..0xa4b114, 9 functions).  Reconstructed by recon-io.
// No source-path string; placed by link order right after file-system-fios2.cpp
// (TU 1171).  File name UNRESOLVED.
//
// What it is: a JSON push parser.  Its states, character classes, action codes,
// error numbers, the 128-entry static stack and the 0xdac-byte static parse
// buffer are those of the BSD-licensed "JSON_parser.c" (JSON_checker derivative
// by Jean Gressmann), so the public function names are library-match.  This
// build differs from the published code in how buffers grow: the stack and the
// parse buffer are grown with malloc + memcpy + free (no realloc) and an
// allocation failure sets error 10 (out of memory).  Callers: ParseGeometry,
// ParseEffect and ~8 other loaders (0x98b630.., 0xb5a4a0, 0xc0ad00..).
//
// Only the 7 public functions exist in the binary; every static helper below is
// inlined into them (written as helpers for readability).
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// @func 0x00a49c70 sym=_ZL11sub_0a49c70PcmPKcz
// @func 0x00a49d30 sym=_ZL11sub_0a49d30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a49c70, sub_0a49d30)

// ---------------------------------------------------------------------------
// Value types passed to the callback (jc->type).
enum {
    JSON_T_NONE = 0,
    JSON_T_ARRAY_BEGIN,    // 1
    JSON_T_ARRAY_END,      // 2
    JSON_T_OBJECT_BEGIN,   // 3
    JSON_T_OBJECT_END,     // 4
    JSON_T_INTEGER,        // 5
    JSON_T_FLOAT,          // 6
    JSON_T_NULL,           // 7
    JSON_T_TRUE,           // 8
    JSON_T_FALSE,          // 9
    JSON_T_STRING,         // 10
    JSON_T_KEY,            // 11
};

// Error codes (jc->error, JSON_parser_get_last_error).
enum {
    JSON_E_NONE = 0,
    JSON_E_INVALID_CHAR,               // 1
    JSON_E_INVALID_KEYWORD,            // 2
    JSON_E_INVALID_ESCAPE_SEQUENCE,    // 3
    JSON_E_INVALID_UNICODE_SEQUENCE,   // 4
    JSON_E_INVALID_NUMBER,             // 5
    JSON_E_NESTING_DEPTH_REACHED,      // 6
    JSON_E_UNBALANCED_COLLECTION,      // 7
    JSON_E_EXPECTED_KEY,               // 8
    JSON_E_EXPECTED_COLON,             // 9
    JSON_E_OUT_OF_MEMORY,              // 10
};

// Stack modes.
enum {
    MODE_ARRAY = 1,
    MODE_DONE = 2,
    MODE_KEY = 3,
    MODE_OBJECT = 4,
};

// Character classes (s_asciiClass, 0x1161bd0).
enum {
    C_SPACE, C_WHITE, C_LCURB, C_RCURB, C_LSQRB, C_RSQRB, C_COLON, C_COMMA,
    C_QUOTE, C_BACKS, C_SLASH, C_PLUS, C_MINUS, C_POINT, C_ZERO, C_DIGIT,
    C_LOW_A, C_LOW_B, C_LOW_C, C_LOW_D, C_LOW_E, C_LOW_F, C_LOW_L, C_LOW_N,
    C_LOW_R, C_LOW_S, C_LOW_T, C_LOW_U, C_ABCDF, C_E, C_ETC, C_STAR,
    NR_CLASSES
};

// States (jc->state).
enum {
    GO, OK, OB, KE, CO, VA, AR, ST, ES, U1, U2, U3, U4, MI, ZE, IT,
    FR, E1, E2, E3, T1, T2, T3, F1, F2, F3, F4, N1, N2, N3, C1, C2,
    C3, FX, D1, D2,
    NR_STATES
};

// Actions (negative entries of s_stateTransition).
enum {
    __ = -1,   // error
    UC = -22,  // \uXXXX complete
    EX = -21,  // backslash in a string
    IX = -20,  // first digit 1-9
    ZX = -19,  // first digit 0
    MX = -18,  // minus sign
    SB = -17,  // string begin
    DF = -16,  // decimal point
    DE = -15,  // exponent
    NU = -14,  // 'n'
    TR = -13,  // 't'
    FA = -12,  // 'f'
    CE = -11,  // comment end
    CB = -10,  // comment begin
    // -9 empty '}', -8 '}', -7 ']', -6 '{', -5 '[', -4 '"' (string end),
    // -3 ',', -2 ':'
};

// 0x1161bd0
static const signed char s_asciiClass[128] = {
    __, __, __, __, __, __, __, __,
    __, C_WHITE, C_WHITE, __, __, C_WHITE, __, __,
    __, __, __, __, __, __, __, __,
    __, __, __, __, __, __, __, __,
    C_SPACE, C_ETC, C_QUOTE, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC,
    C_ETC, C_ETC, C_STAR, C_PLUS, C_COMMA, C_MINUS, C_POINT, C_SLASH,
    C_ZERO, C_DIGIT, C_DIGIT, C_DIGIT, C_DIGIT, C_DIGIT, C_DIGIT, C_DIGIT,
    C_DIGIT, C_DIGIT, C_COLON, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC,
    C_ETC, C_ABCDF, C_ABCDF, C_ABCDF, C_ABCDF, C_E, C_ABCDF, C_ETC,
    C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC,
    C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC, C_ETC,
    C_ETC, C_ETC, C_ETC, C_LSQRB, C_BACKS, C_RSQRB, C_ETC, C_ETC,
    C_ETC, C_LOW_A, C_LOW_B, C_LOW_C, C_LOW_D, C_LOW_E, C_LOW_F, C_ETC,
    C_ETC, C_ETC, C_ETC, C_ETC, C_LOW_L, C_ETC, C_LOW_N, C_ETC,
    C_ETC, C_ETC, C_LOW_R, C_LOW_S, C_LOW_T, C_LOW_U, C_ETC, C_ETC,
    C_ETC, C_ETC, C_ETC, C_LCURB, C_ETC, C_RCURB, C_ETC, C_ETC,
};

// 0x1161c50, [state][class]: >= 0 next state, < 0 action.
static const signed char s_stateTransition[NR_STATES][NR_CLASSES] = {
    /* GO */ { GO, GO, -6, __, -5, __, __, __, __, __, CB, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* OK */ { OK, OK, __, -8, __, -7, __, -3, __, __, CB, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* OB */ { OB, OB, __, -9, __, __, __, __, SB, __, CB, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* KE */ { KE, KE, __, __, __, __, __, __, SB, __, CB, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* CO */ { CO, CO, __, __, __, __, -2, __, __, __, CB, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* VA */ { VA, VA, -6, __, -5, __, __, __, SB, __, CB, __, MX, __, ZX, IX, __, __, __, __, __, FA, __, NU, __, __, TR, __, __, __, __, __},
    /* AR */ { AR, AR, -6, __, -5, -7, __, __, SB, __, CB, __, MX, __, ZX, IX, __, __, __, __, __, FA, __, NU, __, __, TR, __, __, __, __, __},
    /* ST */ { ST, __, ST, ST, ST, ST, ST, ST, -4, EX, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST, ST},
    /* ES */ { __, __, __, __, __, __, __, __, ST, ST, ST, __, __, __, __, __, __, ST, __, __, __, ST, __, ST, ST, __, ST, U1, __, __, __, __},
    /* U1 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, U2, U2, U2, U2, U2, U2, U2, U2, __, __, __, __, __, __, U2, U2, __, __},
    /* U2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, U3, U3, U3, U3, U3, U3, U3, U3, __, __, __, __, __, __, U3, U3, __, __},
    /* U3 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, U4, U4, U4, U4, U4, U4, U4, U4, __, __, __, __, __, __, U4, U4, __, __},
    /* U4 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, UC, UC, UC, UC, UC, UC, UC, UC, __, __, __, __, __, __, UC, UC, __, __},
    /* MI */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, ZE, IT, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* ZE */ { OK, OK, __, -8, __, -7, __, -3, __, __, CB, __, __, DF, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* IT */ { OK, OK, __, -8, __, -7, __, -3, __, __, CB, __, __, DF, IT, IT, __, __, __, __, DE, __, __, __, __, __, __, __, __, DE, __, __},
    /* FR */ { OK, OK, __, -8, __, -7, __, -3, __, __, CB, __, __, __, FR, FR, __, __, __, __, E1, __, __, __, __, __, __, __, __, E1, __, __},
    /* E1 */ { __, __, __, __, __, __, __, __, __, __, __, E2, E2, __, E3, E3, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* E2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, E3, E3, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* E3 */ { OK, OK, __, -8, __, -7, __, -3, __, __, __, __, __, __, E3, E3, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* T1 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, T2, __, __, __, __, __, __, __},
    /* T2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, T3, __, __, __, __},
    /* T3 */ { __, __, __, __, __, __, __, __, __, __, CB, __, __, __, __, __, __, __, __, __, OK, __, __, __, __, __, __, __, __, __, __, __},
    /* F1 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, F2, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* F2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, F3, __, __, __, __, __, __, __, __, __},
    /* F3 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, F4, __, __, __, __, __, __},
    /* F4 */ { __, __, __, __, __, __, __, __, __, __, CB, __, __, __, __, __, __, __, __, __, OK, __, __, __, __, __, __, __, __, __, __, __},
    /* N1 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, N2, __, __, __, __},
    /* N2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, N3, __, __, __, __, __, __, __, __, __},
    /* N3 */ { __, __, __, __, __, __, __, __, __, __, CB, __, __, __, __, __, __, __, __, __, __, __, OK, __, __, __, __, __, __, __, __, __},
    /* C1 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, C2},
    /* C2 */ { C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C3},
    /* C3 */ { C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, CE, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C2, C3},
    /* FX */ { OK, OK, __, -8, __, -7, __, -3, __, __, __, __, __, __, FR, FR, __, __, __, __, E1, __, __, __, __, __, __, __, __, E1, __, __},
    /* D1 */ { __, __, __, __, __, __, __, __, __, D2, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __},
    /* D2 */ { __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, __, U1, __, __, __, __},
};

// 0x11620fe: UTF-8 lead bits by number of trail bytes.
static const unsigned char s_utf8LeadBits[4] = { 0x00, 0xc0, 0xe0, 0xf0 };

// ---------------------------------------------------------------------------
// Parser object: 0xe80 bytes, malloc'd by new_JSON_parser.
struct Unk_JsonParser {
    Unk_JsonCallback callback;              // +0x00
    void            *ctx;                   // +0x08
    signed char      state;                 // +0x10
    signed char      before_comment_state;  // +0x11
    signed char      type;                  // +0x12
    signed char      escaped;               // +0x13
    signed char      comment;               // +0x14
    signed char      allow_comments;        // +0x15
    signed char      handle_floats_manually;// +0x16
    signed char      error;                 // +0x17
    char             decimal_point;         // +0x18
    unsigned short   utf16_high_surrogate;  // +0x1a
    int              current_char;          // +0x1c
    int              depth;                 // +0x20 -1: unlimited
    int              top;                   // +0x24
    int              stack_capacity;        // +0x28
    signed char     *stack;                 // +0x30
    char            *parse_buffer;          // +0x38
    size_t           parse_buffer_capacity; // +0x40
    size_t           parse_buffer_count;    // +0x48
    signed char      static_stack[128];     // +0x50
    char             static_parse_buffer[0xdb0]; // +0xd0 (capacity 0xdac used)
};
static_assert(sizeof(Unk_JsonParser) == 0xe80, "JSON parser size");

static const size_t kStaticParseBufferCapacity = 0xdac;

// --- inlined helpers ------------------------------------------------------

static inline void parse_buffer_clear(Unk_JsonParser *jc)
{
    jc->parse_buffer_count = 0;
    jc->parse_buffer[0] = 0;
}

static inline void parse_buffer_pop_back_char(Unk_JsonParser *jc)
{
    jc->parse_buffer_count--;
    jc->parse_buffer[jc->parse_buffer_count] = 0;
}

static inline void parse_buffer_push_back_char(Unk_JsonParser *jc, char c)
{
    jc->parse_buffer[jc->parse_buffer_count++] = c;
    jc->parse_buffer[jc->parse_buffer_count] = 0;
}

// Push a mode.  Sets error 6 when the fixed depth is exhausted and error 10
// when growing an unlimited-depth stack fails.
// INFERRED: inlined at every call site in the original, hence always_inline.
__attribute__((always_inline)) static inline bool push(Unk_JsonParser *jc, int mode)
{
    if (jc->depth < 0) {
        if (jc->top == jc->stack_capacity) {
            signed char *stack = (signed char *)malloc((size_t)(jc->top * 2));
            if (stack == NULL) {
                jc->error = JSON_E_OUT_OF_MEMORY;
                return false;
            }
            jc->stack_capacity = jc->top * 2;
            memcpy(stack, jc->stack, jc->top);
            if (jc->stack != jc->static_stack)
                free(jc->stack);
            jc->stack = stack;
        }
    } else if (jc->top == jc->depth) {
        jc->error = JSON_E_NESTING_DEPTH_REACHED;
        return false;
    }
    jc->top += 1;
    jc->stack[jc->top] = (signed char)mode;
    return true;
}

static inline bool pop(Unk_JsonParser *jc, int mode)
{
    if (jc->top < 0 || jc->stack[jc->top] != mode)
        return false;
    jc->top -= 1;
    return true;
}

static inline void set_error(Unk_JsonParser *jc)
{
    switch (jc->state) {
    case GO:
        switch (jc->current_char) {
        case '{': case '}': case '[': case ']':
            jc->error = JSON_E_UNBALANCED_COLLECTION;
            break;
        default:
            jc->error = JSON_E_INVALID_CHAR;
            break;
        }
        break;
    case OB: jc->error = JSON_E_EXPECTED_KEY; break;
    case AR: jc->error = JSON_E_UNBALANCED_COLLECTION; break;
    case CO: jc->error = JSON_E_EXPECTED_COLON; break;
    case KE: jc->error = JSON_E_EXPECTED_KEY; break;
    case U1: case U2: case U3: case U4: case D1: case D2:
        jc->error = JSON_E_INVALID_UNICODE_SEQUENCE;
        break;
    case T1: case T2: case T3: case F1: case F2: case F3: case F4:
    case N1: case N2: case N3:
        jc->error = JSON_E_INVALID_KEYWORD;
        break;
    case MI: case ZE: case IT: case FR: case E1: case E2: case E3:
        jc->error = JSON_E_INVALID_NUMBER;
        break;
    default:
        jc->error = JSON_E_INVALID_CHAR;
        break;
    }
}

// Room for one more character plus terminator.  Grows by doubling; the old
// buffer is copied and freed (unless static).
static inline bool parse_buffer_reserve(Unk_JsonParser *jc)
{
    while (jc->parse_buffer_count + 2 > jc->parse_buffer_capacity) {
        size_t capacity = jc->parse_buffer_capacity * 2;
        char *buffer = (char *)malloc(capacity);
        if (buffer == NULL) {
            jc->error = JSON_E_OUT_OF_MEMORY;
            return false;
        }
        memcpy(buffer, jc->parse_buffer, jc->parse_buffer_count);
        if (jc->parse_buffer != jc->static_parse_buffer)
            free(jc->parse_buffer);
        jc->parse_buffer = buffer;
        jc->parse_buffer_capacity = capacity;
    }
    return true;
}

static inline bool add_char_to_parse_buffer(Unk_JsonParser *jc, int next_char, int next_class)
{
    if (!parse_buffer_reserve(jc))
        return false;

    if (jc->escaped) {
        jc->escaped = 0;
        parse_buffer_pop_back_char(jc);   // remove the backslash
        switch (next_char) {
        case 'b': parse_buffer_push_back_char(jc, '\b'); break;
        case 'f': parse_buffer_push_back_char(jc, '\f'); break;
        case 'n': parse_buffer_push_back_char(jc, '\n'); break;
        case 'r': parse_buffer_push_back_char(jc, '\r'); break;
        case 't': parse_buffer_push_back_char(jc, '\t'); break;
        case '"': parse_buffer_push_back_char(jc, '"'); break;
        case '\\': parse_buffer_push_back_char(jc, '\\'); break;
        case '/': parse_buffer_push_back_char(jc, '/'); break;
        case 'u':
            parse_buffer_push_back_char(jc, '\\');
            parse_buffer_push_back_char(jc, 'u');
            break;
        default:
            jc->error = JSON_E_INVALID_ESCAPE_SEQUENCE;
            return false;
        }
    } else if (!jc->comment) {
        if (jc->type != JSON_T_NONE || !(next_class == C_SPACE || next_class == C_WHITE))
            parse_buffer_push_back_char(jc, (char)next_char);
    }
    return true;
}

static inline unsigned hex_digit(int c)
{
    unsigned x = (unsigned)c;
    if (x >= 'a')
        x -= 'a' - 10;
    else if ((unsigned char)c >= 'A')
        x -= 'A' - 10;
    else
        x &= ~0x30u;
    return x;
}

// Replaces the trailing "\uXXXX" of the parse buffer with its UTF-8 encoding,
// or remembers a high surrogate until its low half arrives.
static inline bool decode_unicode_char(Unk_JsonParser *jc)
{
    char *p = &jc->parse_buffer[jc->parse_buffer_count - 4];
    unsigned uc = (hex_digit(p[0]) << 12) | (hex_digit(p[1]) << 8) |
                  (hex_digit(p[2]) << 4) | hex_digit(p[3]);
    int trail_bytes;

    jc->parse_buffer_count -= 6;
    jc->parse_buffer[jc->parse_buffer_count] = 0;

    if (jc->utf16_high_surrogate) {
        if ((uc & 0xfc00) != 0xdc00)
            return false;   // high surrogate not followed by a low one
        uc = ((jc->utf16_high_surrogate << 10) & 0xffc00) + (uc & 0x3ff) + 0x10000;
        trail_bytes = 3;
        jc->utf16_high_surrogate = 0;
    } else if (uc < 0x80) {
        trail_bytes = 0;
    } else if (uc < 0x800) {
        trail_bytes = 1;
    } else if ((uc & 0xfc00) == 0xdc00) {
        return false;       // low surrogate without a high one
    } else if ((uc & 0xfc00) == 0xd800) {
        jc->utf16_high_surrogate = (unsigned short)uc;
        return true;
    } else {
        trail_bytes = 2;
    }

    jc->parse_buffer[jc->parse_buffer_count++] =
        (char)((uc >> (trail_bytes * 6)) | s_utf8LeadBits[trail_bytes]);
    for (int i = trail_bytes * 6 - 6; i >= 0; i -= 6)
        jc->parse_buffer[jc->parse_buffer_count++] = (char)(((uc >> i) & 0x3f) | 0x80);
    jc->parse_buffer[jc->parse_buffer_count] = 0;
    return true;
}

// Reports the buffered scalar (if any) to the callback and clears the buffer.
static inline bool parse_parse_buffer(Unk_JsonParser *jc)
{
    if (jc->callback && jc->type != JSON_T_NONE) {
        Unk_JsonValue value;
        Unk_JsonValue *arg = NULL;
        switch (jc->type) {
        case JSON_T_FLOAT:
            arg = &value;
            if (jc->handle_floats_manually) {
                value.vu.str.value = jc->parse_buffer;
                value.vu.str.length = jc->parse_buffer_count;
            } else {
                value.vu.float_value = strtod(jc->parse_buffer, NULL);
            }
            break;
        case JSON_T_INTEGER:
            arg = &value;
            sscanf(jc->parse_buffer, "%lld", &value.vu.integer_value);
            break;
        case JSON_T_STRING:
            arg = &value;
            value.vu.str.value = jc->parse_buffer;
            value.vu.str.length = jc->parse_buffer_count;
            break;
        }
        if (!jc->callback(jc->ctx, jc->type, arg))
            return false;
    }
    parse_buffer_clear(jc);
    return true;
}

// ---------------------------------------------------------------------------

// @func 0x00a49e50
void delete_JSON_parser(Unk_JsonParser *jc)
{
    if (jc) {
        if (jc->stack != jc->static_stack)
            free(jc->stack);
        if (jc->parse_buffer != jc->static_parse_buffer)
            free(jc->parse_buffer);
        free(jc);
    }
}

// @func 0x00a49ea0
Unk_JsonParser *new_JSON_parser(const Unk_JsonConfig *config)
{
    Unk_JsonParser *jc = (Unk_JsonParser *)malloc(sizeof(Unk_JsonParser));
    if (jc == NULL)
        return NULL;
    memset(jc, 0, sizeof(Unk_JsonParser));

    Unk_JsonConfig default_config;
    if (config == NULL) {
        init_JSON_config(&default_config);
        config = &default_config;
    }

    jc->state = GO;
    jc->top = -1;

    // INFERRED: a configured depth of 0 is treated as 1 (compiled behaviour).
    int depth = config->depth;
    if (depth == 0)
        depth = 1;
    if (depth > 0) {
        jc->stack_capacity = depth;
        jc->depth = depth;
        if (depth <= (int)sizeof(jc->static_stack)) {
            jc->stack = jc->static_stack;
        } else {
            jc->stack = (signed char *)malloc((size_t)depth);
            if (jc->stack == NULL) {
                free(jc);
                return NULL;
            }
        }
    } else {
        jc->stack_capacity = (int)sizeof(jc->static_stack);
        jc->depth = -1;
        jc->stack = jc->static_stack;
    }

    // Result ignored: a failure only sets jc->error (6 or 10).
    push(jc, MODE_DONE);

    jc->parse_buffer = jc->static_parse_buffer;
    jc->parse_buffer_capacity = kStaticParseBufferCapacity;
    jc->parse_buffer_count = 0;
    jc->parse_buffer[0] = 0;

    jc->callback = config->callback;
    jc->ctx = config->callback_ctx;
    jc->allow_comments = config->allow_comments != 0;
    jc->handle_floats_manually = config->handle_floats_manually != 0;

    // INFERRED: the PS4 libc struct lconv keeps decimal_point at +0x48
    // (struct left opaque in compat/locale.h).
    jc->decimal_point = **(char *const *)((const char *)localeconv() + 0x48);
    return jc;
}

// @func 0x00a4a0a0
void init_JSON_config(Unk_JsonConfig *config)
{
    if (config) {
        *config = Unk_JsonConfig();   // zero all 0x20 bytes
        config->depth = 0x7f;   // JSON_PARSER_STACK_SIZE - 1
    }
}

// @func 0x00a4a0c0
// Feeds one character.  Returns 1 to continue, 0 on error (jc->error is set
// for most errors; a callback returning 0, a disallowed comment and some
// structural mismatches return 0 with the error left unchanged, as in the
// original).
int JSON_parser_char(Unk_JsonParser *jc, int next_char)
{
    int next_class, next_state;

    jc->current_char = next_char;

    if (next_char < 0) {
        jc->error = JSON_E_INVALID_CHAR;
        return false;
    }
    if (next_char >= 128) {
        next_class = C_ETC;
    } else {
        next_class = s_asciiClass[next_char];
        if (next_class <= __) {
            set_error(jc);
            return false;
        }
    }

    if (!add_char_to_parse_buffer(jc, next_char, next_class))
        return false;

    next_state = s_stateTransition[jc->state][next_class];
    if (next_state >= 0) {
        jc->state = (signed char)next_state;
        return true;
    }

    switch (next_state) {
    case UC:   // \uXXXX
        if (!decode_unicode_char(jc)) {
            jc->error = JSON_E_INVALID_UNICODE_SEQUENCE;
            return false;
        }
        jc->state = jc->utf16_high_surrogate ? D1 : ST;
        break;
    case EX:   // escaped char
        jc->escaped = 1;
        jc->state = ES;
        break;
    case MX:   // integer detected by minus
        jc->type = JSON_T_INTEGER;
        jc->state = MI;
        break;
    case ZX:   // integer detected by zero
        jc->type = JSON_T_INTEGER;
        jc->state = ZE;
        break;
    case IX:   // integer detected by 1-9
        jc->type = JSON_T_INTEGER;
        jc->state = IT;
        break;
    case DE:   // floating point number detected by exponent
        jc->type = JSON_T_FLOAT;
        jc->state = E1;
        break;
    case DF:   // floating point number detected by fraction
        jc->type = JSON_T_FLOAT;
        if (!jc->handle_floats_manually)
            jc->parse_buffer[jc->parse_buffer_count - 1] = jc->decimal_point;
        jc->state = FX;
        break;
    case SB:   // string begin
        parse_buffer_clear(jc);
        jc->type = JSON_T_STRING;
        jc->state = ST;
        break;
    case NU:
        jc->type = JSON_T_NULL;
        jc->state = N1;
        break;
    case FA:
        jc->type = JSON_T_FALSE;
        jc->state = F1;
        break;
    case TR:
        jc->type = JSON_T_TRUE;
        jc->state = T1;
        break;
    case CE:   // comment end
        jc->comment = 0;
        jc->state = jc->before_comment_state;
        break;
    case CB:   // comment begin
        if (!jc->allow_comments)
            return false;
        parse_buffer_pop_back_char(jc);
        if (!parse_parse_buffer(jc))
            return false;
        switch (jc->stack[jc->top]) {
        case MODE_ARRAY:
        case MODE_OBJECT:
            switch (jc->state) {
            case VA:
            case AR:
                jc->before_comment_state = jc->state;
                break;
            default:
                jc->before_comment_state = OK;
                break;
            }
            break;
        default:
            jc->before_comment_state = jc->state;
            break;
        }
        jc->type = JSON_T_NONE;
        jc->state = C1;
        jc->comment = 1;
        break;
    case -9:   // empty }
        parse_buffer_clear(jc);
        if (jc->callback && !jc->callback(jc->ctx, JSON_T_OBJECT_END, NULL))
            return false;
        if (!pop(jc, MODE_KEY))
            return false;
        jc->state = OK;
        break;
    case -8:   // }
        parse_buffer_pop_back_char(jc);
        if (!parse_parse_buffer(jc))
            return false;
        if (jc->callback && !jc->callback(jc->ctx, JSON_T_OBJECT_END, NULL))
            return false;
        if (!pop(jc, MODE_OBJECT)) {
            jc->error = JSON_E_UNBALANCED_COLLECTION;
            return false;
        }
        jc->type = JSON_T_NONE;
        jc->state = OK;
        break;
    case -7:   // ]
        parse_buffer_pop_back_char(jc);
        if (!parse_parse_buffer(jc))
            return false;
        if (jc->callback && !jc->callback(jc->ctx, JSON_T_ARRAY_END, NULL))
            return false;
        if (!pop(jc, MODE_ARRAY)) {
            jc->error = JSON_E_UNBALANCED_COLLECTION;
            return false;
        }
        jc->type = JSON_T_NONE;
        jc->state = OK;
        break;
    case -6:   // {
        parse_buffer_pop_back_char(jc);
        if (jc->callback && !jc->callback(jc->ctx, JSON_T_OBJECT_BEGIN, NULL))
            return false;
        if (!push(jc, MODE_KEY))
            return false;
        jc->state = OB;
        break;
    case -5:   // [
        parse_buffer_pop_back_char(jc);
        if (jc->callback && !jc->callback(jc->ctx, JSON_T_ARRAY_BEGIN, NULL))
            return false;
        if (!push(jc, MODE_ARRAY))
            return false;
        jc->state = AR;
        break;
    case -4:   // string end "
        parse_buffer_pop_back_char(jc);
        switch (jc->stack[jc->top]) {
        case MODE_KEY:
            jc->type = JSON_T_NONE;
            jc->state = CO;
            if (jc->callback) {
                Unk_JsonValue value;
                value.vu.str.value = jc->parse_buffer;
                value.vu.str.length = jc->parse_buffer_count;
                if (!jc->callback(jc->ctx, JSON_T_KEY, &value))
                    return false;
            }
            parse_buffer_clear(jc);
            break;
        case MODE_ARRAY:
        case MODE_OBJECT:
            if (!parse_parse_buffer(jc))
                return false;
            jc->type = JSON_T_NONE;
            jc->state = OK;
            break;
        default:
            return false;
        }
        break;
    case -3:   // ,
        parse_buffer_pop_back_char(jc);
        if (!parse_parse_buffer(jc))
            return false;
        switch (jc->stack[jc->top]) {
        case MODE_OBJECT:
            if (!pop(jc, MODE_OBJECT) || !push(jc, MODE_KEY))
                return false;
            jc->type = JSON_T_NONE;
            jc->state = KE;
            break;
        case MODE_ARRAY:
            jc->type = JSON_T_NONE;
            jc->state = VA;
            break;
        default:
            return false;
        }
        break;
    case -2:   // :
        parse_buffer_pop_back_char(jc);
        if (!pop(jc, MODE_KEY) || !push(jc, MODE_OBJECT))
            return false;
        jc->state = VA;
        break;
    default:   // bad action
        set_error(jc);
        return false;
    }
    return true;
}

// @func 0x00a4b080
int JSON_parser_done(Unk_JsonParser *jc)
{
    if ((jc->state == OK || jc->state == GO) && pop(jc, MODE_DONE))
        return true;
    jc->error = JSON_E_UNBALANCED_COLLECTION;
    return false;
}

// @func 0x00a4b0c0
// True when s (non-NULL) consists only of spaces / JSON white space (tab, LF, CR).
int JSON_parser_is_legal_white_space_string(const char *s)
{
    int c, char_class;

    if (s == NULL)
        return false;
    for (; *s; ++s) {
        c = *s;
        if (c < 0)
            return false;
        char_class = s_asciiClass[c];
        if (char_class != C_SPACE && char_class != C_WHITE)
            return false;
    }
    return true;
}

// @func 0x00a4b110
int JSON_parser_get_last_error(Unk_JsonParser *jc)
{
    return jc->error;
}
