// Reconstruction of TU 1380 (0xbe5ce0..0xbe83c8).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/parser.cpp
//
// A small parser for "key = value" configuration text: a character tokeniser
// over an abstract stream, a tree of nodes (string / list), and accessors that
// read node values as integers, floats or enumerations.
//
// Tokens (sub_0be66d0): 0 quoted string, 1 '{', 2 '}', 3 '(', 4 ')',
// 5 ':' or '=', 6 ',', 7 "[section]", 8 end of input, 9 word, 10 error.
// '#' starts a comment to the end of the line.
//
// Names: only SetName (and the member names m_name) are evidenced, by the
// assert "!m_name" in function "SetName" (line 0x8f).  Everything else is a
// placeholder; roles are INFERRED from behaviour.

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <strings.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/text.h"


// @func 0x00be5ce0 sym=_ZL11sub_0be5ce0PcmPKcz
// @func 0x00be5da0 sym=_ZL11sub_0be5da0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0be5ce0, sub_0be5da0)

static const char kThisFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/parser.cpp";

int32_t g_1a89604;

// Copy into a new[] array; the size expression is an int (new[] of a negative
// count requests (size_t)-1, as in the image).
static inline char *CopyString(const char *s)
{
    int n = (int)strlen(s) + 1;
    char *p = new char[n];
    strcpy(p, s);
    return p;
}

// ---------------------------------------------------------------------------
// Node list
// ---------------------------------------------------------------------------

// @func 0x00be5ec0
void sub_0be5ec0(Unk_ParserNodeList *list)
{
    list->m_count = 0;
    list->m_pHead = 0;
    list->m_pTail = 0;
}

// @func 0x00be5ed0
// Deletes every node (destructor inlined), then empties the list.
void sub_0be5ed0(Unk_ParserNodeList *list)
{
    while (Unk_ParserNode *node = list->m_pHead) {
        Unk_ParserNode *next = node->m_pNext;
        delete node;
        list->m_pHead = next;
    }
    list->m_pTail = 0;
    list->m_count = 0;
}

// @func 0x00be5f60
void sub_0be5f60(Unk_ParserNodeList *list, Unk_ParserNode *node)
{
    node->m_pNext = 0;
    node->m_pPrev = list->m_pTail;
    if (list->m_pTail)
        list->m_pTail->m_pNext = node;
    else
        list->m_pHead = node;
    list->m_pTail = node;
    list->m_count++;
}

// @func 0x00be5f90
// The index-th child of a list node, or NULL.
Unk_ParserNode *sub_0be5f90(Unk_ParserNode *node, int index)
{
    if (!node || index < 0 || node->m_type != 2 || node->m_children.m_count <= index)
        return 0;
    Unk_ParserNode *child = node->m_children.m_pHead;
    for (; index; --index)
        child = child->m_pNext;
    return child;
}

// @func 0x00be5fd0
bool sub_0be5fd0(const Unk_ParserNode *node)
{
    return node->m_type == 2;
}

// ---------------------------------------------------------------------------
// Node
// ---------------------------------------------------------------------------

// @func 0x00be5fe0 sym=_ZN14Unk_ParserNodeD2Ev
Unk_ParserNode::~Unk_ParserNode()
{
    delete[] m_name;
    // Q14: tests written in the reverse of the original's compare order (type 2 first), the
    // order 3.8.1 reverses back; the two cases are exclusive.
    if (m_type == 1)
        delete[] m_value;
    else if (m_type == 2)
        sub_0be5ed0(&m_children);
    g_1a89604--;
}

// @func 0x00be6030 sym=_ZN14Unk_ParserNodeC2Ev
Unk_ParserNode::Unk_ParserNode()
{
    m_name  = 0;
    m_pPrev = 0;
    m_pNext = 0;
    m_type  = 0;
    m_children.m_count = 0;
    m_children.m_pHead = 0;
    m_children.m_pTail = 0;
    g_1a89604++;
}

// @func 0x00be6060 sym=_ZN14Unk_ParserNodeC2EPKcS1_
Unk_ParserNode::Unk_ParserNode(const char *name, const char *value)
{
    m_name  = 0;
    m_pPrev = 0;
    m_pNext = 0;
    m_type  = 1;
    g_1a89604++;
    m_value = CopyString(value);
    if (name)
        SetName(name);
}

// @func 0x00be6170
void Unk_ParserNode::SetName(const char *name)
{
    RECON_ASSERT(!m_name, "!m_name", kThisFile, "SetName", 0x8f);
    m_name = CopyString(name);
}

// List node, as built inline by the block / tuple parsers (no out-of-line copy).
static inline Unk_ParserNode *NewListNode()
{
    Unk_ParserNode *node = (Unk_ParserNode *)operator new(sizeof(Unk_ParserNode));
    node->m_name  = 0;
    node->m_pPrev = 0;
    node->m_pNext = 0;
    g_1a89604++;
    node->m_type  = 2;
    node->m_children.m_count = 0;
    node->m_children.m_pHead = 0;
    node->m_children.m_pTail = 0;
    return node;
}

// ---------------------------------------------------------------------------
// Parser: character input
// ---------------------------------------------------------------------------

// @func 0x00be6210
void sub_0be6210(Unk_Parser *p)
{
    p->m_pRoot       = 0;
    p->m_hasPushback = false;
    p->m_pStream     = 0;
}

// @func 0x00be6230
// Deletes every top-level node.
void sub_0be6230(Unk_Parser *p)
{
    while (Unk_ParserNode *node = p->m_pRoot) {
        Unk_ParserNode *next = node->m_pNext;
        delete node;
        p->m_pRoot = next;
    }
}

static inline char GetRaw(Unk_Parser *p)
{
    if (p->m_hasPushback) {
        p->m_hasPushback = false;
        return p->m_pushback;
    }
    return p->m_pStream->Get();
}

// @func 0x00be62b0
// Next character, counting lines.
int sub_0be62b0(Unk_Parser *p)
{
    // The newline test is on the unsigned byte (movzx), the result is sign-extended.
    uint8_t c = GetRaw(p);
    if (c == '\n')
        p->m_line++;
    return (char)c;
}

// @func 0x00be62f0
bool sub_0be62f0(Unk_Parser *p)
{
    if (p->m_hasPushback)
        return false;
    return p->m_pStream->Eof();
}

// @func 0x00be6310
// Reads a quoted string after the opening quote: \n \r \t \" \\ escapes (any
// other escaped character is dropped).  False at end of input or when `max`
// characters were stored without the closing quote.
bool sub_0be6310(Unk_Parser *p, char *buf, int max)
{
    int n = 0;
    bool escape = false;
    for (;;) {
        bool eof = sub_0be62f0(p);
        if (n >= max || eof)
            return false;
        char c = (char)sub_0be62b0(p);
        if (escape) {
            escape = false;
            switch (c) {
            case 'n':  buf[n++] = '\n'; break;
            case 'r':  buf[n++] = '\r'; break;
            case 't':  buf[n++] = '\t'; break;
            case '"':  buf[n++] = '"';  break;
            case '\\': buf[n++] = '\\'; break;
            default:   break;
            }
        } else if (c == '\\') {
            escape = true;
        } else if (c == '"') {
            buf[n] = 0;
            return true;
        } else {
            buf[n++] = c;
        }
    }
}

// @func 0x00be6640
bool sub_0be6640(char c)
{
    return (uint8_t)((c & 0xdf) - 'A') < 26 || (uint8_t)(c - '0') < 10;
}

// @func 0x00be65d0
// Identifier: a letter, '_' or '-', then letters, digits, '_' or '-'.
bool sub_0be65d0(const char *s)
{
    char c = s[0];
    if (!((uint8_t)((c & 0xdf) - 'A') < 26 || c == '_' || c == '-'))
        return false;
    for (++s; (c = *s) != 0; ++s) {
        if (!(sub_0be6640(c) || c == '_' || c == '-'))
            return false;
    }
    return true;
}

// @func 0x00be6470
// Reads "[name]" after the '['.  The name must be empty or an identifier shorter
// than 32 characters.
bool sub_0be6470(Unk_Parser *p, char *buf, int max)
{
    for (int64_t n = 0;; ++n) {
        bool eof = sub_0be62f0(p);
        if (n >= max || eof)
            return false;
        char c = (char)sub_0be62b0(p);
        if (c == ']') {
            buf[(int)n] = 0;
            return buf[0] == 0 || (sub_0be65d0(buf) && strlen(buf) < 32);
        }
        if (!(sub_0be6640(c) || c == '_' || c == '-'))
            return false;
        buf[n] = c;
    }
}

// @func 0x00be6670
void sub_0be6670(Unk_Parser *p, char c)
{
    p->m_pushback    = c;
    p->m_hasPushback = true;
    if (c == '\n')
        p->m_line--;
}

// @func 0x00be6690
int sub_0be6690(Unk_Parser *p)
{
    char c = GetRaw(p);
    p->m_pushback    = c;
    p->m_hasPushback = true;
    return c;
}

// @func 0x00be6a30
bool sub_0be6a30(char c)   // '\0', '\t', '\n', '\r', ' '
{
    return (uint8_t)c <= 0x20 && ((0x100002601ull >> (uint8_t)c) & 1);
}

// @func 0x00be6a50
bool sub_0be6a50(char c) { return (uint8_t)(c - '0') < 10; }

// @func 0x00be6a60
bool sub_0be6a60(char c) { return (uint8_t)(c - 'a') < 26 || (uint8_t)(c - 'A') < 26; }

// @func 0x00be6a80
bool sub_0be6a80(char c) { return (uint8_t)(c - 'A') < 26; }

// @func 0x00be6a90
bool sub_0be6a90(char c) { return (uint8_t)(c - 'a') < 26; }

// @func 0x00be6aa0
int sub_0be6aa0(char c)    // to upper
{
    if ((uint8_t)(c - 'a') < 26)
        c -= 0x20;
    return c;
}

// @func 0x00be6ac0
int sub_0be6ac0(char c)    // to lower
{
    if ((uint8_t)(c - 'A') < 26)
        c += 0x20;
    return c;
}

// Characters that end a word token besides whitespace.
static inline bool IsDelimiter(char c)
{
    switch (c) {
    case '#': case '(': case ')': case ',': case ':': case '=':
    case '[': case ']': case '{': case '}':
        return true;
    default:
        return false;
    }
}

// @func 0x00be6900
// Skips whitespace and '#' comments; false at end of input.
bool sub_0be6900(Unk_Parser *p)
{
    while (!sub_0be62f0(p)) {
        char c = GetRaw(p);
        if (c == '#') {
            for (;;) {
                if (sub_0be62f0(p))
                    return false;
                c = GetRaw(p);
                if (c == '\r' || c == '\n')
                    break;
            }
        }
        if (c == '\n')
            p->m_line++;
        if (!sub_0be6a30(c)) {
            sub_0be6670(p, c);
            return true;
        }
    }
    return false;
}

// @func 0x00be66d0
// Next token (codes at the top of the file); string, word and section text go into buf.
int sub_0be66d0(Unk_Parser *p, char *buf, int max)
{
    sub_0be6900(p);
    if (sub_0be62f0(p))
        return 8;
    char c = GetRaw(p);
    switch (c) {
    case '{': return 1;
    case '}': return 2;
    case '(': return 3;
    case ')': return 4;
    case ':':
    case '=': return 5;
    case ',': return 6;
    case '[': return sub_0be6470(p, buf, max) ? 7 : 10;
    case '"': return sub_0be6310(p, buf, max) ? 0 : 10;
    default:
        break;
    }
    // Word: put the character back (no line adjustment) and read up to a delimiter.
    p->m_pushback    = c;
    p->m_hasPushback = true;
    for (int i = 0; i < max; ++i) {
        c = (char)sub_0be62b0(p);
        if (sub_0be6a30(c) || IsDelimiter(c)) {
            sub_0be6670(p, c);
            buf[i] = 0;
            return 9;
        }
        buf[i] = c;
    }
    return 10;
}

// @func 0x00be6d50
void sub_0be6d50(Unk_Parser *p)   // flag an error, restart the top-level state
{
    p->m_state = 0;
    p->m_error = true;
}

Unk_ParserNode *sub_0be6d60(Unk_Parser *p);

// @func 0x00be6ae0
// '{' value {',' value} '}' -> unnamed list node.  NULL on an unexpected token
// (the partly built node is not freed).  A missing or doubled ',' only flags an
// error.
Unk_ParserNode *sub_0be6ae0(Unk_Parser *p)
{
    char buf[0x200];
    Unk_ParserNode *list = NewListNode();
    bool needComma = false;
    for (;;) {
        int tok = sub_0be66d0(p, buf, sizeof(buf));
        if (needComma && tok != 2 && tok != 6) {
            needComma = false;
            sub_0be6d50(p);
        }
        Unk_ParserNode *child;
        switch (tok) {
        case 0:
        case 9:
            child = new Unk_ParserNode(0, buf);
            break;
        case 1:
            child = sub_0be6ae0(p);
            break;
        case 3:
            child = sub_0be6d60(p);
            break;
        case 2:
            return list;
        case 6:
            if (!needComma)
                sub_0be6d50(p);
            needComma = false;
            continue;
        default:
            return 0;
        }
        sub_0be5f60(&list->m_children, child);
        needComma = true;
    }
}

// @func 0x00be6d60
// '(' key (':'|'=') value {',' key (':'|'=') value} ')' -> list of named nodes.
// UNRESOLVED: at end of input in the key state the image reads one more token and
// returns NULL (state 4 is not handled); reproduced.
Unk_ParserNode *sub_0be6d60(Unk_Parser *p)
{
    char buf[0x200];
    char key[0x400];
    const char *name = 0;
    Unk_ParserNode *list = NewListNode();
    int state = 0;
    for (;;) {
        int tok = sub_0be66d0(p, buf, sizeof(buf));
        switch (state) {
        case 0:   // key or ')'
            if (tok == 4)
                return list;
            if (tok == 8) {
                state = 4;
                continue;
            }
            if (tok == 9 && !sub_0be65d0(buf)) {
                sub_0be6d50(p);
                state = 0;
                continue;
            }
            if (tok == 0 || tok == 9) {
                strcpy(key, buf);
                name = key;
                state = 1;
                continue;
            }
            sub_0be6d50(p);
            state = 0;
            continue;
        case 1:   // ':' or '='
            if (tok == 5) {
                state = 2;
            } else {
                sub_0be6d50(p);
                state = 1;
            }
            continue;
        case 2: { // value
            Unk_ParserNode *child = 0;
            if (tok == 0 || tok == 9) {
                child = new Unk_ParserNode(name, buf);
            } else {
                if (tok == 1)
                    child = sub_0be6ae0(p);
                else if (tok == 3)
                    child = sub_0be6d60(p);
                if (child)
                    child->SetName(name);
            }
            if (child)
                sub_0be5f60(&list->m_children, child);
            else
                sub_0be6d50(p);
            state = 3;
            continue;
        }
        case 3:   // ',' or ')'
            if (tok == 6) {
                state = 0;
                continue;
            }
            if (tok == 4)
                return list;
            return 0;
        default:
            return 0;
        }
    }
}

// @func 0x00be70a0
// Parses a whole stream into top-level nodes (prepended to m_pRoot).  Keys are
// identifiers, or any string when `stringKeys`; "[section]" prefixes later keys
// as "section.key".  Returns 0, 0xcf10000 when an error was flagged, or
// 0xcf10002 when the tokeniser failed (UNRESOLVED: the meaning of the codes).
int sub_0be70a0(Unk_Parser *p, Unk_ParserStream *stream, bool stringKeys)
{
    char section[0x200];
    char key[0x400];
    char buf[0x200];
    const char *name = 0;

    p->m_pStream = stream;
    section[0]   = 0;
    p->m_state   = 0;
    p->m_line    = 1;
    p->m_error   = false;

    int tok = sub_0be66d0(p, buf, sizeof(buf));
    while (tok != 10) {
        switch (p->m_state) {
        case 0:
            if (tok == 9 || (tok == 0 && stringKeys)) {
                if (tok != 0 && !sub_0be65d0(buf)) {
                    sub_0be6d50(p);
                    break;
                }
                if (section[0])
                    sprintf(key, "%s.%s", section, buf);
                else
                    strcpy(key, buf);
                name = key;
                p->m_state = 1;
            } else if (tok == 7) {
                strcpy(section, buf);
            } else if (tok == 8) {
                p->m_state = 4;
            } else {
                sub_0be6d50(p);
            }
            break;
        case 1:
            if (tok == 5)
                p->m_state = 2;
            else
                sub_0be6d50(p);
            break;
        case 2: {
            Unk_ParserNode *child = 0;
            if (tok == 0 || tok == 9) {
                child = new Unk_ParserNode(name, buf);
            } else if (tok == 1 || tok == 3) {
                child = tok == 1 ? sub_0be6ae0(p) : sub_0be6d60(p);
                if (!child) {
                    sub_0be6d50(p);
                    p->m_state = 0;
                    break;
                }
                child->SetName(name);
            } else {
                sub_0be6d50(p);
                p->m_state = 0;
                break;
            }
            child->m_pNext = p->m_pRoot;
            p->m_pRoot     = child;
            p->m_state     = 0;
            break;
        }
        default:
            break;
        }
        if (p->m_state == 4)
            return p->m_error ? 0xcf10000 : 0;
        tok = sub_0be66d0(p, buf, sizeof(buf));
    }
    sub_0be6d50(p);
    return 0xcf10002;
}

// ---------------------------------------------------------------------------
// Accessors
// ---------------------------------------------------------------------------

// @func 0x00be7430
void sub_0be7430(Unk_Parser *p, Unk_ParserNode *node)
{
    node->m_pNext = p->m_pRoot;
    p->m_pRoot    = node;
}

// @func 0x00be7440
// Walks the children of a list node and does nothing with them (INFERRED: a
// debug dump compiled out).  No callers.
void sub_0be7440(Unk_ParserNode *node)
{
    if (node->m_type == 2) {
        for (Unk_ParserNode *volatile *pp = &node->m_children.m_pHead; *pp; pp = &(*pp)->m_pNext) {
        }
    }
}

// @func 0x00be7460
bool sub_0be7460(const Unk_ParserNode *node)
{
    return node && node->m_type == 1;
}

static inline bool IsHexLetter(char c)
{
    return (uint8_t)(c - 'A') < 6 || (uint8_t)(c - 'a') < 6;
}

// @func 0x00be7470
// Decimal (optional '-', no 64-bit overflow) or "0x" with at most 16 hex digits.
// An empty value counts as an integer.
bool sub_0be7470(const Unk_ParserNode *node)
{
    if (!sub_0be7460(node))
        return false;
    const char *s = node->m_value;
    if (*s == '-')
        ++s;
    if (!*s)
        return true;
    if (s[0] == '0' && s[1] == 'x') {
        for (int i = 2; s[i]; ++i) {
            if (i == 18)
                return false;
            if (!sub_0be6a50(s[i]) && !IsHexLetter(s[i]))
                return false;
        }
        return true;
    }
    int64_t v = 0;
    for (; *s; ++s) {
        if (!sub_0be6a50(*s))
            return false;
        v = v * 10 + (char)(*s - '0');
        if (v < 0)
            return false;
    }
    return true;
}

// @func 0x00be78e0
bool sub_0be78e0(const char *str, int64_t *out)
{
    const char *s = str[0] == '-' ? str + 1 : str;
    int64_t v = 0;
    if (s[0]) {
        if (s[0] == '0' && s[1] == 'x') {
            for (int i = 2;; ++i) {
                if (i == 19)
                    return false;
                char c = s[i];
                if (!c)
                    break;
                char d;
                if ((uint8_t)(c - '0') < 10)
                    d = c - '0';
                else if ((uint8_t)(c - 'a') < 6)
                    d = c - 'a' + 10;
                else if ((uint8_t)(c - 'A') < 6)
                    d = c - 'A' + 10;
                else
                    return false;
                v = (v << 4) | d;
            }
        } else {
            for (; *s; ++s) {
                if ((uint8_t)(*s - '0') > 9)
                    return false;
                v = v * 10 + (char)(*s - '0');
                if (v < 0)
                    return false;
            }
        }
    }
    *out = str[0] == '-' ? -v : v;
    return true;
}

// @func 0x00be79e0
bool sub_0be79e0(const Unk_ParserNode *node, const char **names)
{
    if (!node || node->m_type != 1)
        return false;
    for (; *names; ++names) {
        if (strcasecmp(*names, node->m_value) == 0)
            return true;
    }
    return false;
}

// Float syntax check shared by the three float functions: optional sign,
// digits with at most one '.', and one 'e' that must not precede a '.'.
static inline bool LooksLikeFloat(const char *s)
{
    s += (s[0] == '-') ? 1 : (s[0] == '+');
    bool dot = false, exp = false;
    for (;; ++s) {
        char c = *s;
        if (c == '.') {
            if (dot || exp)
                return false;
            dot = true;
        } else if (c == 'e') {
            if (exp)
                return false;
            exp = true;
        } else if (!c) {
            return true;
        } else if ((uint8_t)(c - '0') > 9) {
            return false;
        }
    }
}

// @func 0x00be7a40
bool sub_0be7a40(const Unk_ParserNode *node)
{
    if (!node || node->m_type != 1)
        return false;
    if (!LooksLikeFloat(node->m_value))
        return false;
    double d;
    return sscanf(node->m_value, "%lf", &d) == 1;
}

// @func 0x00be7b00
bool sub_0be7b00(const char *str, double *out)
{
    if (!LooksLikeFloat(str))
        return false;
    return sscanf(str, "%lf", out) == 1;
}

// @func 0x00be7ba0
const char *sub_0be7ba0(const Unk_ParserNode *node)
{
    return node->m_value;
}

// @func 0x00be7bb0
int64_t sub_0be7bb0(const Unk_ParserNode *node)
{
    int64_t v;
    if (!sub_0be78e0(node->m_value, &v))
        return 0;
    return v;
}

// @func 0x00be7ca0
int sub_0be7ca0(const Unk_ParserNode *node, const char **names)
{
    for (int i = 0; names[i]; ++i) {
        if (strcasecmp(names[i], node->m_value) == 0)
            return i;
    }
    return -1;
}

// @func 0x00be7d00
// UNRESOLVED: an invalid value returns an uninitialised double (xmm0 is not
// written on that path in the image).
double sub_0be7d00(const Unk_ParserNode *node)
{
    double d;
    sub_0be7b00(node->m_value, &d);
    return d;
}

// @func 0x00be7da0
// Walks a node chain from *pp and does nothing (INFERRED: compiled-out loop).
void sub_0be7da0(Unk_ParserNode *volatile *pp)
{
    for (; *pp; pp = &(*pp)->m_pNext) {
    }
}

// @func 0x00be7db0
Unk_ParserNode *sub_0be7db0(Unk_Parser *p, const char *name, Unk_ParserNode *after)
{
    for (Unk_ParserNode *n = after ? after->m_pNext : p->m_pRoot; n; n = n->m_pNext) {
        if (strcasecmp(n->m_name, name) == 0)
            return n;
    }
    return 0;
}

// @func 0x00be7e10
Unk_ParserNode *sub_0be7e10(Unk_Parser *p, Unk_ParserNode *node)
{
    return node ? node->m_pNext : p->m_pRoot;
}

// @func 0x00be7e20
int32_t sub_0be7e20(const Unk_ParserNode *node)
{
    return node->m_children.m_count;
}

// @func 0x00be7e30
// Calls fn on top-level nodes until it returns false.
void sub_0be7e30(Unk_Parser *p, bool (*fn)(Unk_ParserNode *, void *), void *ctx)
{
    for (Unk_ParserNode *n = p->m_pRoot; n; n = n->m_pNext) {
        if (!fn(n, ctx))
            break;
    }
}

// @func 0x00be7e80
// Top-level integer `name` as a bool (non-zero), or defaultValue.  No callers.
bool sub_0be7e80(Unk_Parser *p, const char *name, bool defaultValue)
{
    Unk_ParserNode *node = sub_0be7db0(p, name, 0);
    if (!sub_0be7470(node))
        return defaultValue;
    return sub_0be7bb0(node) != 0;
}
