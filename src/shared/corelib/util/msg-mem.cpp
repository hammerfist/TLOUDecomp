// Partial reconstruction of TU 1524 (0xc852a0..0xc86814, 38 functions).
// Original path (string in the image, __FILE__ of the asserts):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/util/msg-mem.cpp
//
// Two message-output classes that keep the text in memory (class names
// UNRESOLVED; both use the message-output interface of msg.cpp, 17 slots):
//  * Unk_MsgMemRing_14f5020 (vtable 0x14f5020): a ring buffer of characters.
//    +0x1c start of the oldest text, +0x20 write position, +0x24 "wrapped".
//    It is the kind of object msg.cpp reads through g_1b76530 (slot +0x70 =
//    read, +0x80 = clear).
//  * Unk_MsgMemLog_14f50b8 (vtable 0x14f50b8): a spin-locked linear log
//    buffer (asserts name 'SetBuffer', 'ReplaceBuffer', 'Dump', and a
//    QuickSort from '.\corelib/util/bigsort.h').
//
// Slots +0x10, +0x28, +0x30, +0x40, +0x48 of both vtables are shared
// implementations outside this TU (0xbef890, 0xc84160, 0xc84240, 0xc842e0,
// 0xc84380).
//
// NOT reconstructed here (left unanalyzed / named, see the DB notes):
//   0xc854e0 (ring: copy contents to another output in 0x100-byte chunks,
//            ScopedTempAllocator + new[]), 0xc85700 (ring: read into a buffer),
//   0xc85bc0 (log: write), 0xc85e10 ReplaceBuffer, 0xc85f10 Dump,
//   0xc86120 (log: slot +0x70), 0xc86420 (QuickSort, bigsort.h).
// They are declared below so that the functions here can call them.

#include <stdarg.h>
#include <string.h>

#include "unk/msg.h"
#include "unk/memory.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/util/msg-mem.cpp";

// Interface view (slot roles INFERRED from the overrides in this TU and the
// calls in msg.cpp).
class Unk_MsgOutputBase
{
public:
    Unk_MsgOutputBase() {}
    virtual ~Unk_MsgOutputBase() {}                                                // +0x00 / +0x08
    virtual void        vf_10();                                                   // +0x10 0xbef890
    virtual const char *vf_18() = 0;                                               // +0x18 name
    virtual void        vf_20(const char *str) = 0;                                // +0x20 write raw text
    virtual void        vf_28();                                                   // +0x28 0xc84160
    virtual void        vf_30(const char *fmt, va_list args, const char *prefix);  // +0x30 0xc84240
    virtual void        vf_38(int depth) = 0;                                      // +0x38 indent
    virtual void        vf_40(const float *rgba);                                  // +0x40 0xc842e0
    virtual void        vf_48(int kind);                                           // +0x48 0xc84380
    virtual bool        vf_50() = 0;                                               // +0x50 enabled
    virtual bool        vf_58() = 0;                                               // +0x58
    virtual bool        vf_60() = 0;                                               // +0x60
    virtual void        vf_68(Unk_MsgOutputBase *dst) = 0;                         // +0x68
    virtual uint32_t    vf_70(char *dst, uint32_t size, bool flag, uint32_t offset) = 0;  // +0x70 read
    virtual void        vf_78(const void *src, int len) = 0;                       // +0x78 replace contents
    virtual void        vf_80() = 0;                                               // +0x80 clear

    const char *m_name;   // +0x08
};

// ---------------------------------------------------------------------------
// Ring buffer output, vtable 0x14f5020
// ---------------------------------------------------------------------------
class Unk_MsgMemRing_14f5020 : public Unk_MsgOutputBase
{
public:
    Unk_MsgMemRing_14f5020();                                             // 0xc852a0
    Unk_MsgMemRing_14f5020(const char *name, uint8_t *buf, uint32_t len); // 0xc852e0
    virtual ~Unk_MsgMemRing_14f5020();                                    // 0xc85320 / 0xc85340
    virtual const char *vf_18();                                          // 0xc85350
    virtual void        vf_20(const char *str);                           // 0xc85360
    virtual void        vf_38(int depth);                                 // 0xc85430
    virtual bool        vf_50();                                          // 0xc86380
    virtual bool        vf_58();                                          // 0xc86390
    virtual bool        vf_60();                                          // 0xc854d0
    virtual void        vf_68(Unk_MsgOutputBase *dst);                    // 0xc85840
    virtual uint32_t    vf_70(char *dst, uint32_t size, bool flag, uint32_t offset);  // 0xc858d0
    virtual void        vf_78(const void *src, int len);                  // 0xc85850
    virtual void        vf_80();                                          // 0xc85480

    void     sub_0c854b0(uint8_t *buf, uint32_t len);
    void     sub_0c854e0(Unk_MsgOutputBase *dst, uint32_t skip);          // NOT reconstructed
    uint32_t sub_0c85700(char *dst, uint32_t size, bool flag, uint32_t offset);  // NOT reconstructed
    uint32_t sub_0c85880();
    void     sub_0c85940(intptr_t delta);

    uint8_t *m_buf;       // +0x10
    uint32_t m_bufLen;    // +0x18
    uint32_t m_start;     // +0x1c oldest text (follows m_write once wrapped)
    uint32_t m_write;     // +0x20
    bool     m_wrapped;   // +0x24
    bool     m_enabled;   // +0x25 INFERRED (slot +0x50 gates every write)
    bool     field_26;    // +0x26 slot +0x58
};

// @func 0x00c852a0
Unk_MsgMemRing_14f5020::Unk_MsgMemRing_14f5020()
{
    m_name = "";
    m_buf = NULL;
    m_bufLen = 0;
    m_start = 0;
    m_write = 0;
    m_wrapped = false;
    m_enabled = true;
    field_26 = true;
}

// @func 0x00c852e0 sym=_ZN22Unk_MsgMemRing_14f5020C2EPKcPhj
Unk_MsgMemRing_14f5020::Unk_MsgMemRing_14f5020(const char *name, uint8_t *buf, uint32_t len)
{
    m_name = name;
    m_buf = buf;
    m_bufLen = len;
    m_start = 0;
    m_write = 0;
    m_wrapped = false;
    m_enabled = true;
    field_26 = true;
}

// @func 0x00c85320
// Destructor (the deleting variant 0xc85340 is operator delete only).
Unk_MsgMemRing_14f5020::~Unk_MsgMemRing_14f5020()
{
    m_buf = NULL;
    m_bufLen = 0;
}

// @func 0x00c85350
const char *Unk_MsgMemRing_14f5020::vf_18()
{
    return m_name;
}

// @func 0x00c85360
// Appends a string (truncated to the buffer length), wrapping around.  Once
// the buffer has wrapped, the start of the oldest text follows the write
// position.
void Unk_MsgMemRing_14f5020::vf_20(const char *str)
{
    if (!vf_50())
        return;
    uint64_t len = strlen(str);
    const uint64_t bufLen = m_bufLen;
    const uint32_t write = m_write;
    if (len > bufLen)
        len = bufLen;
    uint64_t end = len + write;
    if (end > bufLen) {
        const uint64_t first = bufLen - write;
        memcpy(m_buf + write, str, first);
        const uint64_t rest = len - first;
        memcpy(m_buf, str + first, rest);
        m_wrapped = true;
        m_write = (uint32_t)rest;
        m_start = (uint32_t)rest;
        return;
    }
    memcpy(m_buf + write, str, len);
    if (end == m_bufLen) {
        m_wrapped = true;
        m_write = 0;
        m_start = 0;
        return;
    }
    m_write = (uint32_t)end;
    if (m_wrapped)
        m_start = (uint32_t)end;
}

// @func 0x00c85430
// Indentation: writes "  " depth times.
void Unk_MsgMemRing_14f5020::vf_38(int depth)
{
    if (vf_50() && depth > 0) {
        do {
            vf_20("  ");
        } while (--depth);
    }
}

// @func 0x00c85480
// Clear.
void Unk_MsgMemRing_14f5020::vf_80()
{
    if (vf_50()) {
        m_start = 0;
        m_write = 0;
        m_wrapped = false;
    }
}

// @func 0x00c854b0
// Sets a new buffer and empties it (non-virtual).
void Unk_MsgMemRing_14f5020::sub_0c854b0(uint8_t *buf, uint32_t len)
{
    m_buf = buf;
    m_bufLen = len;
    m_start = 0;
    m_write = 0;
    m_wrapped = false;
}

// @func 0x00c854d0
bool Unk_MsgMemRing_14f5020::vf_60()
{
    return m_wrapped;
}

// @func 0x00c85840
// Slot +0x68: copy everything to another output.
void Unk_MsgMemRing_14f5020::vf_68(Unk_MsgOutputBase *dst)
{
    sub_0c854e0(dst, 0);
}

// @func 0x00c85850
// Slot +0x78: replaces the contents with `len` bytes from src.
void Unk_MsgMemRing_14f5020::vf_78(const void *src, int len)
{
    memcpy(m_buf, src, (size_t)(int64_t)len);
    m_start = 0;
    m_write = (uint32_t)len;
    m_wrapped = false;
}

// Length of the oldest (possibly partial) line once the buffer has wrapped:
// the characters up to and including the first '\n' after m_start, or 0 if
// the scan reaches the write position first.
static inline uint32_t FirstLineLength(const Unk_MsgMemRing_14f5020 *self)
{
    uint32_t count = 0;
    if (!self->m_wrapped)
        return 0;
    uint32_t idx = self->m_start;
    bool more;
    uint8_t c;
    do {
        c = self->m_buf[idx];
        ++idx;
        ++count;
        if (idx >= self->m_bufLen)
            idx = 0;
        more = idx != self->m_write;
        if (!more) {
            count = 0;
            idx = self->m_start;
        }
    } while (c != '\n' && more);
    return count;
}

// @func 0x00c85880
uint32_t Unk_MsgMemRing_14f5020::sub_0c85880()
{
    return FirstLineLength(this);
}

// @func 0x00c858d0
// Slot +0x70 (read).  With offset 0 the partial first line of a wrapped buffer
// is skipped; then sub_0c85700 does the copy.
uint32_t Unk_MsgMemRing_14f5020::vf_70(char *dst, uint32_t size, bool flag, uint32_t offset)
{
    if (offset == 0)
        offset = FirstLineLength(this);
    return sub_0c85700(dst, size, flag, offset);
}

// @func 0x00c85940
// Relocation: the buffer moved by delta.
void Unk_MsgMemRing_14f5020::sub_0c85940(intptr_t delta)
{
    m_buf += delta;
}

// @func 0x00c86380
bool Unk_MsgMemRing_14f5020::vf_50()
{
    return m_enabled;
}

// @func 0x00c86390
bool Unk_MsgMemRing_14f5020::vf_58()
{
    return field_26;
}

// ---------------------------------------------------------------------------
// Log buffer output, vtable 0x14f50b8
// ---------------------------------------------------------------------------
class Unk_MsgMemLog_14f50b8 : public Unk_MsgOutputBase
{
public:
    Unk_MsgMemLog_14f50b8();                                                 // 0xc85950
    Unk_MsgMemLog_14f50b8(const char *name, uint8_t *buf, uint32_t memSize); // 0xc85990
    virtual ~Unk_MsgMemLog_14f50b8();                                        // 0xc85b80 / 0xc85ba0
    virtual const char *vf_18();                                             // 0xc85bb0
    virtual void        vf_20(const char *str);                              // 0xc85bc0 NOT reconstructed
    virtual void        vf_38(int depth);                                    // 0xc85cf0
    virtual bool        vf_50();                                             // 0xc863a0
    virtual bool        vf_58();                                             // 0xc863b0
    virtual bool        vf_60();                                             // 0xc85ef0
    virtual void        vf_68(Unk_MsgOutputBase *dst);                       // 0xc85f10 'Dump' NOT reconstructed
    virtual uint32_t    vf_70(char *dst, uint32_t size, bool flag, uint32_t offset);  // 0xc86120 NOT reconstructed
    virtual void        vf_78(const void *src, int len);                     // 0xc85e10 'ReplaceBuffer' NOT reconstructed
    virtual void        vf_80();                                             // 0xc85d90

    void SetBuffer(uint8_t *buf, uint32_t memSize);                          // 0xc85aa0
    void sub_0c86300(intptr_t delta);

    uint8_t     *m_buf;       // +0x10
    uint32_t     m_bufLen;    // +0x18 ('m_bufLen' in an assert of ReplaceBuffer)
    uint32_t     m_used;      // +0x1c
    uint32_t     field_20;    // +0x20
    bool         m_enabled;   // +0x24 INFERRED
    bool         field_25;    // +0x25
    uint8_t      pad_26[10];
    Unk_SpinLock m_lock;      // +0x30
};

// @func 0x00c85950
Unk_MsgMemLog_14f50b8::Unk_MsgMemLog_14f50b8()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    m_name = "";
    m_buf = NULL;
    m_bufLen = 0;
    m_used = 0;
    field_20 = 0;
    m_enabled = true;
    field_25 = true;
}

// @func 0x00c85990 sym=_ZN21Unk_MsgMemLog_14f50b8C2EPKcPhj
// Name evidence for the inlined part: 'SetBuffer' (assert line 0x1ad).
Unk_MsgMemLog_14f50b8::Unk_MsgMemLog_14f50b8(const char *name, uint8_t *buf, uint32_t memSize)
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    m_name = name;
    m_used = 0;
    m_enabled = true;
    field_25 = true;
    SetBuffer(buf, memSize);
}

// @func 0x00c85aa0
// Name evidence: 'SetBuffer'.  The size must fit in 16 bits.
void Unk_MsgMemLog_14f50b8::SetBuffer(uint8_t *buf, uint32_t memSize)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT((memSize & 0xffff0000) == 0, "(memSize & 0xffff0000) == 0", kThisFile,
                 "SetBuffer", 0x1ad);
    m_buf = buf;
    m_bufLen = memSize;
    m_used = 0;
    field_20 = 0;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00c85b80
Unk_MsgMemLog_14f50b8::~Unk_MsgMemLog_14f50b8()
{
    m_buf = NULL;
    m_bufLen = 0;
}

// @func 0x00c85bb0
const char *Unk_MsgMemLog_14f50b8::vf_18()
{
    return m_name;
}

// @func 0x00c85cf0
// Indentation: a temp string of 2*depth spaces (operator new[] inside a
// ScopedTempAllocator scope, not freed explicitly) written with slot +0x20.
void Unk_MsgMemLog_14f50b8::vf_38(int depth)
{
    if (!vf_50())
        return;
    ScopedTempAllocator scope("", 0, "");
    char *buf = new char[depth * 2 + 1];
    memset(buf, ' ', (size_t)((int64_t)depth * 2));
    buf[(int64_t)depth * 2] = 0;
    vf_20(buf);
}

// @func 0x00c85d90
// Clear (under the lock).
void Unk_MsgMemLog_14f50b8::vf_80()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    if (vf_50())
        m_used = 0;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00c85ef0
// Slot +0x60: fewer than 11 bytes left.
bool Unk_MsgMemLog_14f50b8::vf_60()
{
    return (uint32_t)(m_bufLen - m_used) < 0xb;
}

// @func 0x00c86300
// Relocation (under the lock): the buffer moved by delta.
void Unk_MsgMemLog_14f50b8::sub_0c86300(intptr_t delta)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    m_buf += delta;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00c863a0
bool Unk_MsgMemLog_14f50b8::vf_50()
{
    return m_enabled;
}

// @func 0x00c863b0
bool Unk_MsgMemLog_14f50b8::vf_58()
{
    return field_25;
}

// ---------------------------------------------------------------------------
// Sorting helpers (bigsort.h)
// ---------------------------------------------------------------------------

// 16-byte element sorted by Dump (INFERRED from the 16-byte stride of the
// scratch stack and the comparator reading the first 8 bytes).
struct Unk_MsgSortEntry
{
    uint64_t key;
    uint64_t value;
};
typedef int (*Unk_MsgSortCompare)(const Unk_MsgSortEntry *a, const Unk_MsgSortEntry *b);

// 0xc86420: QuickSort (assert 'jstack <= (I32)bufferSize', bigsort.h).  NOT reconstructed.
void sub_0c86420(Unk_MsgSortEntry *entries, uint32_t count, Unk_MsgSortCompare cmp,
                 void *stack);

// @func 0x00c863c0
// Sorts `count` entries (nothing to do below 2) using a scratch stack of
// (count + 1) * 16 bytes allocated on the machine stack (alloca, 16-aligned).
void sub_0c863c0(Unk_MsgSortEntry *entries, uint32_t count, Unk_MsgSortCompare cmp)
{
    if (count < 2)
        return;
    void *stack = __builtin_alloca(((uint64_t)count << 4) + 0x10);
    sub_0c86420(entries, count, cmp, stack);
}

// @func 0x00c86400
// Comparator: descending by key (-1 when a's key is greater, else 1).
int sub_0c86400(const Unk_MsgSortEntry *a, const Unk_MsgSortEntry *b)
{
    return a->key > b->key ? -1 : 1;
}
