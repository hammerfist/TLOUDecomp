// Provisional declarations for corelib/util/msg.cpp (TU 1523) and
// corelib/util/msg-mem.cpp (TU 1524).  Created by recon-e.  Names are sub_/g_
// unless the comment cites evidence.  The message-output object itself is the
// C-style view Unk_MsgOutput in unk/startup.h.
#ifndef RECON_UNK_MSG_H
#define RECON_UNK_MSG_H

#include <stdarg.h>
#include "unk/startup.h"

// Object at g_1b76530 (message *input*: slot +0x70 reads a line, +0x80 is a
// parameterless action).  Type UNRESOLVED; nothing in these TUs sets it.
struct Unk_MsgInput;
struct Unk_MsgInput_vtbl {
    void *slot_00[14];                                                             // +0x00 .. +0x68
    int (*slot_70)(Unk_MsgInput *self, char *buf, uint32_t size, int a3, void *a4);  // +0x70 (a3 = 1, a4 = NULL here)
    void *slot_78;                                                                 // +0x78
    void (*slot_80)(Unk_MsgInput *self);                                           // +0x80
};
struct Unk_MsgInput {
    const Unk_MsgInput_vtbl *vtbl;
};

// 0x17-byte settings block initialised by sub_0c843d0.  Field roles UNRESOLVED.
struct Unk_MsgSettings {
    float    field_00;   // +0x00 1.0f
    uint32_t field_04;   // +0x04
    uint32_t field_08;   // +0x08
    uint32_t field_0c;   // +0x0c
    uint8_t  field_10;   // +0x10 1
    uint8_t  field_11;   // +0x11 1
    uint8_t  field_12[4];// +0x12 (cleared as one unaligned dword)
    uint8_t  field_16;   // +0x16
};

extern Unk_MsgInput  *g_1b76530;            // message input object
// g_1b76540[27] (registered output per channel), g_1b76620[27] (active output per channel) and
// g_1b766f8 (channel remap hook) are TU-owned statics of msg.cpp (only TU 1523 accesses them, always
// rip-relative); g_153d948 in unk/startup.h is the null output (vtable 0x14f4f90).

// msg.cpp
void           sub_0c843d0(Unk_MsgSettings *p);
int            sub_0c84410(char *buf, uint32_t size);
Unk_MsgInput  *sub_0c84460(void);
void           sub_0c84470(void);
void           sub_0c84580(uint32_t channel, bool enable);
void           sub_0c845b0(uint32_t (*hook)(uint32_t));
Unk_MsgOutput *sub_0c845c0(uint32_t channel);
void           sub_0c84620(uint64_t value);
uint64_t       sub_0c84630(void);
void           sub_0c84640(const char *fmt, ...);                     // 'PrintToActiveMsgOutput'
void           sub_0c84740(uint64_t value, const char *fmt, ...);     // 'PrintToActiveMsgOutput'
void           sub_0c84870(const char *fmt, ...);                     // "WARNING: "
void           sub_0c84960(uint64_t value, const char *fmt, ...);
void           sub_0c84b60(uint64_t value, const char *fmt, ...);
void           sub_0c84c70(uint32_t channel, const char *fmt, ...);
void           sub_0c84d30(uint32_t channel, const char *fmt, va_list args);
void           sub_0c84d80(uint32_t channel, const char *fmt, ...);
void           sub_0c84e70(uint32_t channel, const char *fmt, ...);
void           sub_0c84f60(uint32_t channel, int32_t depth);
void           sub_0c84ff0(uint32_t channel, int kind);
void           sub_0c85040(uint32_t channel, const float *rgba);
void           sub_0c85090(uint32_t channel, uint32_t rgba8);
void           sub_0c85130(uint32_t channel, const float *rgba);
void           sub_0c85180(const char *fmt, ...);
int            sub_0c85220(const char *fmt, va_list args);

// ScopedTempAllocator (scoped-temp-allocator.cpp, TU 1504, recon-mem).  A stack
// object (0x18 bytes): the constructor finds or creates the AllocatorHeap block
// owned by the current job / thread, pushes it on the allocator stack and
// remembers its current top; the destructor pops it, rewinds it to that top and,
// if this scope created the block, gives the block back.
// Arguments (file, line, func) are passed through to PushAllocator.
class AllocatorHeap;   // src/shared/corelib/memory/allocator-heap.h
struct ScopedTempAllocator
{
    ScopedTempAllocator(const char *file, int line, const char *func);   // 0xc79110
    ~ScopedTempAllocator();                                              // 0xc795d0
    AllocatorHeap *m_pAllocator;   // +0x00 [V]
    void          *m_pMark;        // +0x08 top at construction (allocator slot +0x30) [V]
    bool           m_created;      // +0x10 this scope took a new block [V]
};
uint32_t sub_0c79830(const ScopedTempAllocator *self);   // 0xc79830: free bytes of the block (slot +0x98), 0 without one
AllocatorHeap *sub_0c79540(int64_t jobId);               // 0xc79540: block owned by a job / thread key, or NULL

// tu_1530.cpp (recon-f): thread-local value saved/restored around some prints.
uint64_t sub_0c86d20(void);
void     sub_0c86d40(uint64_t value);
void     sub_0c86c30(void);

// tu_1522.cpp (recon-f): ANSI colour escape for (foreground, background); same prototype as the
// definition.  Declared by o55-gcut-1 for fact-manager.cpp.
const char *sub_0c84120(uint32_t fg, uint32_t bg);

#endif // RECON_UNK_MSG_H
