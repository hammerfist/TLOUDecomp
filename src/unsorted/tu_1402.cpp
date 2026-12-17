// Reconstruction of TU 1402 (0xc012a0..0xc024be, 18 functions).
// No source-path string (TU between pid-controller.cpp and finite-state-machine.cpp).
//
// A static byte-wise Huffman coder (role from the code; no name evidence): 256 byte
// symbols plus an end symbol 0x100.  Frequencies are counted per symbol, nodes are kept
// in a list sorted by ascending count (node 0x202 is the list-head sentinel), the two
// lightest are merged repeatedly, and codes are assigned by a left=0 / right=1 walk.
// Encoders pack codes MSB first; decoders walk either the full tree or a compact table
// of {left, right} u16 pairs exported by sub_0c023a0.  Callers: sub_096e770,
// sub_0be46c0, sub_0be4d80, sub_0adc630.  Layouts: unk/ndlib-util.h (TU 1402 section).

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

typedef Unk_0c01480_Node      Node;
typedef Unk_0c01480_Code      Code;
typedef Unk_0c023a0_Entry     Entry;

static const int kEndSymbol  = 0x100;
static const int kNumSymbols = 0x101;
static const int kListHead   = 0x202;

// @func 0x00c012a0 sym=_ZL11sub_0c012a0PcmPKcz

// @func 0x00c01360 sym=_ZL11sub_0c01360PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c012a0, sub_0c01360)

// @func 0x00c01480
// Clears every node (count 0, links -1) and every code.  numNodes is not touched.
void sub_0c01480(Unk_0c01480 *h)
{
    for (int i = 0; i < 0x203; ++i) {
        Node &n = h->list.nodes[i];
        n.count = 0;
        n.next = -1;
        n.left = -1;
        n.right = -1;
    }
    for (int i = 0; i < kNumSymbols; ++i) {
        h->codes[i].length = 0;
        h->codes[i].bits = 0;
    }
}

// @func 0x00c014e0
// Adds the byte frequencies of data[0..len) and one end symbol.
void sub_0c014e0(Unk_0c01480 *h, const uint8_t *data, int len)
{
    for (int i = 0; i < len; ++i)
        h->list.nodes[data[i]].count++;
    h->list.nodes[kEndSymbol].count++;
}

// @func 0x00c01510
// Inserts node idx into the list, before the first node whose count is >= its own.
// Nodes with count 0 are left out.
void sub_0c01510(Unk_0c01480_NodeList *list, int idx)
{
    Node *nodes = list->nodes;
    int32_t count = nodes[idx].count;
    if (count == 0)
        return;
    int prev = kListHead;
    int cur = nodes[kListHead].next;
    while (cur != -1 && count > nodes[cur].count) {
        prev = cur;
        cur = nodes[cur].next;
    }
    nodes[idx].next = cur;
    nodes[prev].next = idx;
}

// @func 0x00c01570
// Assigns codes below `node` (left = 0, right = 1).  Called with node -1 by
// sub_0c015e0 when no symbol has a count; that writes codes[-1] as in the image.
void sub_0c01570(Unk_0c01480 *h, int node, int length, uint32_t bits)
{
    // Both children recurse; the compiler turns the second call into the loop.
    if (node <= 0x100) {
        h->codes[node].length = length;
        h->codes[node].bits = bits;
        return;
    }
    sub_0c01570(h, h->list.nodes[node].left, length + 1, bits * 2);
    sub_0c01570(h, h->list.nodes[node].right, length + 1, bits * 2 + 1);
}

// @func 0x00c015e0
// Builds the tree from the counts and assigns the codes.
void sub_0c015e0(Unk_0c01480 *h)
{
    Node *nodes = h->list.nodes;
    for (int i = 0; i < kNumSymbols; ++i)
        sub_0c01510(&h->list, i);

    int n = kNumSymbols;
    int head = nodes[kListHead].next;
    while (head != -1 && nodes[head].next != -1) {
        int a = head;
        int b = nodes[a].next;
        nodes[kListHead].next = nodes[b].next;
        nodes[n].left = (int16_t)a;
        nodes[n].right = (int16_t)b;
        nodes[n].count = nodes[b].count + nodes[a].count;
        nodes[a].next = 0;
        nodes[b].next = 0;
        sub_0c01510(&h->list, n);
        ++n;
        head = nodes[kListHead].next;
    }
    h->numNodes = n;
    sub_0c01570(h, head, 0, 0);
}

// @func 0x00c01780
// Encoded size in bytes of data[0..len) plus the end symbol, rounded up.
int sub_0c01780(const Unk_0c01480 *h, const uint8_t *data, int len)
{
    int bits = 0;
    for (int i = 0; i < len; ++i)
        bits += h->codes[data[i]].length;
    bits += 7;
    bits += h->codes[kEndSymbol].length;
    return bits / 8;
}

// INFERRED inline helper: emits `length` bits of `bits`, MSB first.
static inline void PutCode(uint8_t *buf, int &pos, int &bitCount, uint8_t &cur,
                           int length, uint32_t bits)
{
    for (int i = length; i > 0; --i) {
        cur |= (bits >> (i - 1)) & 1;
        if (bitCount == 7) {
            buf[pos++] = cur;
            cur = 0;
            bitCount = 0;
        } else {
            bitCount++;
            cur <<= 1;
        }
    }
}

// @func 0x00c017c0
// Encodes data[0..len) and the end symbol into out, padding the last byte with zeros.
// No callers.
void sub_0c017c0(const Unk_0c01480 *h, const uint8_t *data, int len, uint8_t *out)
{
    int pos = 0;
    int bitCount = 0;
    uint8_t cur = 0;
    for (int i = 0; i < len; ++i) {
        const Code &c = h->codes[data[i]];
        PutCode(out, pos, bitCount, cur, c.length, c.bits);
    }
    const Code &e = h->codes[kEndSymbol];
    PutCode(out, pos, bitCount, cur, e.length, e.bits);
    if (bitCount != 0) {
        while (bitCount < 7) {
            cur <<= 1;
            bitCount++;
        }
        out[pos] = cur;
    }
}

// @func 0x00c01910
void sub_0c01910(Unk_0c01910_BitWriter *w, uint8_t *buf)
{
    w->buf = buf;
    w->cur = 0;
    w->pos = 0;
    w->bitCount = 0;
}

// @func 0x00c01920
// Appends the codes of data[0..len) to the writer (no end symbol).
void sub_0c01920(const Unk_0c01480 *h, const uint8_t *data, int len, Unk_0c01910_BitWriter *w)
{
    int pos = w->pos;
    int bitCount = w->bitCount;
    uint8_t cur = w->cur;
    for (int i = 0; i < len; ++i) {
        const Code &c = h->codes[data[i]];
        PutCode(w->buf, pos, bitCount, cur, c.length, c.bits);
    }
    w->pos = pos;
    w->bitCount = bitCount;
    w->cur = cur;
}

// @func 0x00c01a00
// Appends the end symbol and flushes the partial byte.  After a flush bitCount is left
// at 7 and cur keeps the shifted byte, exactly as in the image.
void sub_0c01a00(const Unk_0c01480 *h, Unk_0c01910_BitWriter *w)
{
    int pos = w->pos;
    int bitCount = w->bitCount;
    uint8_t cur = w->cur;
    const Code &e = h->codes[kEndSymbol];
    PutCode(w->buf, pos, bitCount, cur, e.length, e.bits);
    if (bitCount != 0) {
        while (bitCount < 7) {
            cur <<= 1;
            bitCount++;
        }
        w->buf[pos++] = cur;
    }
    w->pos = pos;
    w->bitCount = bitCount;
    w->cur = cur;
}

// Table decoders.  `nodes` points at the entry of node 0x101 (table->entries), `root`
// at the root entry.  Each input byte is consumed MSB first; decoding stops at the end
// symbol.  The original unrolls the 8 bits of each byte.

// @func 0x00c01ad0
// Stores the decoded bytes.  No callers.
void sub_0c01ad0(uint8_t *out, const uint8_t *in, const Entry *nodes, const Entry *root)
{
    const Entry *node = root;
    for (;;) {
        uint8_t b = *in++;
        for (int mask = 0x80; mask != 0; mask >>= 1) {
            uint16_t v = (b & mask) ? node->right : node->left;
            if (v < 0x100) {
                *out++ = (uint8_t)v;
                node = root;
            } else if (v == kEndSymbol) {
                return;
            } else {
                node = &nodes[v - 0x101];
            }
        }
    }
}

// @func 0x00c01d00
// ORs the decoded bytes into out (caller sub_0adc630).
void sub_0c01d00(uint8_t *out, const uint8_t *in, const Entry *nodes, const Entry *root)
{
    const Entry *node = root;
    for (;;) {
        uint8_t b = *in++;
        for (int mask = 0x80; mask != 0; mask >>= 1) {
            uint16_t v = (b & mask) ? node->right : node->left;
            if (v < 0x100) {
                *out++ |= (uint8_t)v;
                node = root;
            } else if (v == kEndSymbol) {
                return;
            } else {
                node = &nodes[v - 0x101];
            }
        }
    }
}

// @func 0x00c01f30
// ANDs the decoded bytes into out, then zeroes out[decoded..size).  No callers.
void sub_0c01f30(uint8_t *out, const uint8_t *in, const Entry *nodes, const Entry *root, uint32_t size)
{
    uint8_t *start = out;
    const Entry *node = root;
    for (;;) {
        uint8_t b = *in++;
        for (int mask = 0x80; mask != 0; mask >>= 1) {
            uint16_t v = (b & mask) ? node->right : node->left;
            if (v < 0x100) {
                *out++ &= (uint8_t)v;
                node = root;
            } else if (v == kEndSymbol) {
                goto done;
            } else {
                node = &nodes[v - 0x101];
            }
        }
    }
done:
    if (out != start + size)
        memset(out, 0, start + size - out);
}

// @func 0x00c02170
// Decodes with the full tree; returns the number of input bytes read.  No callers.
int sub_0c02170(uint8_t *out, const uint8_t *in, const Unk_0c01480 *h)
{
    const Node *nodes = h->list.nodes;
    const Node *root = &nodes[h->numNodes - 1];
    const Node *node = root;
    int i = 0;
    for (;; ++i) {
        uint8_t b = in[i];
        for (int mask = 0x80; mask != 0; mask >>= 1) {
            uint16_t v = (uint16_t)((b & mask) ? node->right : node->left);
            if (v < 0x100) {
                *out++ = (uint8_t)v;
                node = root;
            } else if (v == kEndSymbol) {
                return i + 1;
            } else {
                node = &nodes[v];
            }
        }
    }
}

// @func 0x00c023a0
// Exports the internal nodes as a compact decode table.
void sub_0c023a0(const Unk_0c01480 *h, Unk_0c023a0_Table *table)
{
    table->count = h->numNodes - 0x101;
    for (int i = 0x101; i < h->numNodes; ++i) {
        table->entries[i - 0x101].right = (uint16_t)h->list.nodes[i].right;
        table->entries[i - 0x101].left = (uint16_t)h->list.nodes[i].left;
    }
}

// @func 0x00c023f0
// Decodes at most numBits bits starting at bit `bitOffset` of `in`, stopping early at
// the end symbol; returns the number of bytes written (caller sub_0be4d80).
int sub_0c023f0(uint8_t *out, const uint8_t *in, int bitOffset, int numBits,
                const Unk_0c023a0_Table *table)
{
    int n = 0;
    if (numBits == 0)
        return 0;
    const Entry *root = &table->entries[table->count - 1];
    const Entry *node = root;
    uint32_t mask = 0x80u >> (bitOffset & 7);
    in += bitOffset >> 3;
    int i = 0;
    for (;;) {
        uint8_t b = *in++;
        do {
            uint16_t v = (b & mask) ? node->right : node->left;
            if (v < 0x100) {
                *out++ = (uint8_t)v;
                n++;
                node = root;
            } else if (v == kEndSymbol) {
                return n;
            } else {
                node = &table->entries[v - 0x101];
            }
            if (i++ == numBits - 1)
                return n;
            mask >>= 1;
        } while (mask != 0);
        mask = 0x80;
    }
}
