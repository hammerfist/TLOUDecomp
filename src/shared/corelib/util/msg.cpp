// Reconstruction of TU 1523 (0xc843d0..0xc85291, 38 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/util/msg.cpp
//
// The message system: 27 channels (0..0x1a).  g_1b76540[ch] holds the output
// object registered for a channel, g_1b76620[ch] the active one (the
// registered object, or the null output g_153d948 when the channel is
// disabled).  An optional hook g_1b766f8 remaps channel numbers.  The calling
// thread's current channel lives in a thread-local slot (sub_0c86c80 /
// sub_0c86ca0, tu_1530.cpp); a second thread-local value (sub_0c86d20 /
// sub_0c86d40) is set temporarily by the print variants taking a leading
// 64-bit argument (its meaning is UNRESOLVED).
// Output objects implement slot +0x30 (vprint with a prefix), +0x40 (colour)
// and +0x48 (message kind: 1 around "ERROR: " text, 3 around "WARNING: ").
//
// Names: only 'PrintToActiveMsgOutput' (assert function name, 0xc84640 and
// 0xc84740) is evidenced; everything else keeps sub_ names.

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/msg.h"

// TU-owned (.bss): no other TU accesses these, and every access here is rip-relative.
static Unk_MsgOutput *g_1b76540[27];        // registered output per channel
static Unk_MsgOutput *g_1b76620[27];        // active output per channel
static uint32_t (*g_1b766f8)(uint32_t);     // optional channel-remap hook

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/util/msg.cpp";

static inline Unk_MsgOutput *ChannelOutput(uint32_t channel)
{
    if (g_1b766f8)
        channel = g_1b766f8(channel);
    return g_1b76620[channel];                 // no range check
}

// @func 0x00c843d0
// Initialises a settings block (callers not analysed).
void sub_0c843d0(Unk_MsgSettings *p)
{
    p->field_00 = 1.0f;
    p->field_04 = 0;
    p->field_08 = 0;
    p->field_0c = 0;
    p->field_10 = 1;
    p->field_11 = 1;
    p->field_16 = 0;
    p->field_12[0] = 0;
    p->field_12[1] = 0;
    p->field_12[2] = 0;
    p->field_12[3] = 0;
}

// @func 0x00c84400
// Null output, slot +0x00 (destructor; nothing to do).
void sub_0c84400(Unk_MsgOutput *self)
{
    (void)self;
}

// @func 0x00c84410
// Reads up to size-1 characters from the message input (slot +0x70) and
// terminates the buffer.  Returns 0 when there is no input or size is 0.
int sub_0c84410(char *buf, uint32_t size)
{
    if (size == 0 || g_1b76530 == NULL)
        return 0;
    int r = g_1b76530->vtbl->slot_70(g_1b76530, buf, size, 1, NULL);
    buf[size - 1] = 0;
    return r;
}

// @func 0x00c84460
Unk_MsgInput *sub_0c84460(void)
{
    return g_1b76530;
}

// @func 0x00c84470
void sub_0c84470(void)
{
    if (g_1b76530)
        g_1b76530->vtbl->slot_80(g_1b76530);
}

// @func 0x00c84490
// Registers `obj` for `channel` (also making it active) and calls its slot +0x10.
void sub_0c84490(uint32_t channel, Unk_MsgChannelObj *obj)
{
    Unk_MsgOutput *out = (Unk_MsgOutput *)obj;
    g_1b76540[channel] = out;
    g_1b76620[channel] = out;
    out->vtbl->slot_10(out);
}

// @func 0x00c844c0
// Message-system init: sub_0c86c30 (tu_1530), forget all registered outputs,
// route every channel to the null output.
// UNRESOLVED: the shared prototype gives a parameter (from the caller in the
// startup code); this function does not read it.
void sub_0c844c0(Unk_671be0_bufs *a0)
{
    (void)a0;
    sub_0c86c30();
    for (int i = 0; i < 27; ++i)
        g_1b76540[i] = NULL;
    for (int i = 0; i < 27; ++i)
        g_1b76620[i] = (Unk_MsgOutput *)&g_153d948;
}

// @func 0x00c84570
// Empty function (single 'ret').  Last call made by SystemInit.
// Original name UNRESOLVED.
void sub_0c84570(void)
{
}

// @func 0x00c84580
// Enables (registered output) or disables (null output) a channel.
void sub_0c84580(uint32_t channel, bool enable)
{
    g_1b76620[channel] = enable ? g_1b76540[channel] : (Unk_MsgOutput *)&g_153d948;
}

// @func 0x00c845b0
// Installs the channel remap hook.
void sub_0c845b0(uint32_t (*hook)(uint32_t))
{
    g_1b766f8 = hook;
}

// @func 0x00c845c0
// Active output of a channel, NULL when the remapped channel is out of range.
// The hook is called twice (once for the check, once for the lookup), as in
// the image.
Unk_MsgOutput *sub_0c845c0(uint32_t channel)
{
    uint32_t mapped = g_1b766f8 ? g_1b766f8(channel) : channel;
    if ((int32_t)mapped < 0 || mapped > 0x1a)
        return NULL;
    return ChannelOutput(channel);
}

// @func 0x00c84610
// Selects the calling thread's current message channel (482 callers; the
// startup path always passes 6 immediately before sub_0c84a70).
// 'mov edi, edi; jmp sub_0c86ca0': the 32-bit argument is zero-extended.
// Original name UNRESOLVED.
void sub_0c84610(uint32_t channel)
{
    sub_0c86ca0((uint64_t)channel);          // tail call
}

// @func 0x00c84620
void sub_0c84620(uint64_t value)
{
    sub_0c86d40(value);
}

// @func 0x00c84630
uint64_t sub_0c84630(void)
{
    return sub_0c86d20();
}

// @func 0x00c84640
// Name evidence: 'PrintToActiveMsgOutput' (assert 'pStr != NULL', line 0x8b).
// Prints on the thread's current channel without prefix.
void sub_0c84640(const char *pStr, ...)
{
    RECON_ASSERT(pStr != NULL, "pStr != NULL", kThisFile, "PrintToActiveMsgOutput", 0x8b);
    Unk_MsgOutput *out = ChannelOutput((uint32_t)sub_0c86c80());
    if (out) {
        va_list args;
        va_start(args, pStr);
        out->vtbl->slot_30(out, pStr, args, NULL);
        va_end(args);
    }
}

// @func 0x00c84740
// Name evidence: 'PrintToActiveMsgOutput' (assert line 0x9a).  As 0xc84640,
// with the thread-local value set to `value` for the duration of the print.
void sub_0c84740(uint64_t value, const char *pStr, ...)
{
    RECON_ASSERT(pStr != NULL, "pStr != NULL", kThisFile, "PrintToActiveMsgOutput", 0x9a);
    Unk_MsgOutput *out = ChannelOutput((uint32_t)sub_0c86c80());
    if (out) {
        uint64_t saved = sub_0c86d20();
        sub_0c86d40(value);
        va_list args;
        va_start(args, pStr);
        out->vtbl->slot_30(out, pStr, args, NULL);
        va_end(args);
        sub_0c86d40(saved);
    }
}

// @func 0x00c84870
// "WARNING: " print on the thread's current channel (kind 3).
void sub_0c84870(const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput((uint32_t)sub_0c86c80());
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 3);
        out->vtbl->slot_30(out, fmt, args, "WARNING: ");
        out->vtbl->slot_48(out, 0);
        va_end(args);
    }
}

// @func 0x00c84960
// As 0xc84870 with the thread-local value set temporarily.
void sub_0c84960(uint64_t value, const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput((uint32_t)sub_0c86c80());
    if (out) {
        uint64_t saved = sub_0c86d20();
        sub_0c86d40(value);
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 3);
        out->vtbl->slot_30(out, fmt, args, "WARNING: ");
        out->vtbl->slot_48(out, 0);
        va_end(args);
        sub_0c86d40(saved);
    }
}

// @func 0x00c84a70
// printf-style message output with the fixed prefix "ERROR: " (264 callers).
// Writes to the output object bound to the calling thread's current channel.
// Original name UNRESOLVED.
void sub_0c84a70(const char *fmt, ...)
{
    uint32_t channel = (uint32_t)sub_0c86c80();
    if (g_1b766f8)
        channel = g_1b766f8(channel);

    Unk_MsgOutput *out = g_1b76620[channel];  // no range check
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 1);
        out->vtbl->slot_30(out, fmt, args, "ERROR: ");   // rdx = address of the va_list
        out->vtbl->slot_48(out, 0);
        // (no va_end code is emitted)
    }
}

// @func 0x00c84b60
// As 0xc84a70 with the thread-local value set temporarily.
void sub_0c84b60(uint64_t value, const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput((uint32_t)sub_0c86c80());
    if (out) {
        uint64_t saved = sub_0c86d20();
        sub_0c86d40(value);
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 1);
        out->vtbl->slot_30(out, fmt, args, "ERROR: ");
        out->vtbl->slot_48(out, 0);
        va_end(args);
        sub_0c86d40(saved);
    }
}

// @func 0x00c84c70
// Print on an explicit channel, no prefix.
void sub_0c84c70(uint32_t channel, const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_30(out, fmt, args, NULL);
        va_end(args);
    }
}

// @func 0x00c84d30
// va_list variant of 0xc84c70.
void sub_0c84d30(uint32_t channel, const char *fmt, va_list args)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out)
        out->vtbl->slot_30(out, fmt, args, NULL);
}

// @func 0x00c84d80
// "WARNING: " print on an explicit channel.
void sub_0c84d80(uint32_t channel, const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 3);
        out->vtbl->slot_30(out, fmt, args, "WARNING: ");
        out->vtbl->slot_48(out, 0);
        va_end(args);
    }
}

// @func 0x00c84e70
// "ERROR: " print on an explicit channel.
void sub_0c84e70(uint32_t channel, const char *fmt, ...)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 1);
        out->vtbl->slot_30(out, fmt, args, "ERROR: ");
        out->vtbl->slot_48(out, 0);
        va_end(args);
    }
}

// @func 0x00c84f60
// Prints 2*depth spaces (at most 0x1ff) on a channel (INFERRED: indentation).
// The buffer is passed as the format string.
void sub_0c84f60(uint32_t channel, int32_t depth)
{
    char buf[0x200];
    int32_t n = depth * 2;
    int32_t len = n < 0x200 ? n : 0x1ff;
    int32_t i;
    for (i = 0; i < len; i++)   // the image's memset call is this loop, recognised by the compiler
        buf[i] = ' ';
    buf[i] = 0;
    sub_0c84c70(channel, buf);
}

// @func 0x00c84ff0
// Sets the message kind (slot +0x48) of a channel's output.
void sub_0c84ff0(uint32_t channel, int kind)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out)
        out->vtbl->slot_48(out, kind);
}

// @func 0x00c85040
// Sets a channel's colour from four floats (slot +0x40).
void sub_0c85040(uint32_t channel, const float *rgba)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out)
        out->vtbl->slot_40(out, rgba);
}

// @func 0x00c85090
// Sets a channel's colour from a packed 8:8:8:8 value; byte 0 becomes the
// first component, each divided by 255 (constant 0x3b808081).
void sub_0c85090(uint32_t channel, uint32_t rgba8)
{
    float rgba[4];
    rgba[0] = (float)(rgba8 & 0xff) * (1.0f / 255.0f);
    rgba[1] = (float)((rgba8 >> 8) & 0xff) * (1.0f / 255.0f);
    rgba[2] = (float)((rgba8 >> 16) & 0xff) * (1.0f / 255.0f);
    rgba[3] = (float)(rgba8 >> 24) * (1.0f / 255.0f);
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out)
        out->vtbl->slot_40(out, rgba);
}

// @func 0x00c85130
// Identical body to 0xc85040 (INFERRED: overload on a different colour type).
void sub_0c85130(uint32_t channel, const float *rgba)
{
    Unk_MsgOutput *out = ChannelOutput(channel);
    if (out)
        out->vtbl->slot_40(out, rgba);
}

// @func 0x00c85180
// printf to the libc stdout (vprintf).  Return type INFERRED (eax is left
// holding vprintf's result).
void sub_0c85180(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

// @func 0x00c85220
int sub_0c85220(const char *fmt, va_list args)
{
    return vprintf(fmt, args);
}

// @func 0x00c85230
// Null output, slot +0x08 (deleting destructor).
void sub_0c85230(Unk_MsgOutput *self)
{
    ::operator delete(self);
}

// @func 0x00c85240
// Null output, slot +0x18: its name.
const char *sub_0c85240(Unk_MsgOutput *self)
{
    (void)self;
    return "NULL";
}

// @func 0x00c85250
// Null output, slot +0x20: empty.
void sub_0c85250(Unk_MsgOutput *self)
{
    (void)self;
}

// @func 0x00c85260
// Null output, slot +0x28: empty.
void sub_0c85260(Unk_MsgOutput *self)
{
    (void)self;
}

// @func 0x00c85270
// Null output, slot +0x30 (print): discards the text.
void sub_0c85270(Unk_MsgOutput *self, const char *fmt, va_list args, const char *prefix)
{
    (void)self; (void)fmt; (void)args; (void)prefix;
}

// @func 0x00c85280
// Null output, slot +0x40 (colour): ignored.
void sub_0c85280(Unk_MsgOutput *self, const float *rgba)
{
    (void)self; (void)rgba;
}

// @func 0x00c85290
// Null output, slot +0x48 (kind): ignored.
void sub_0c85290(Unk_MsgOutput *self, int kind)
{
    (void)self; (void)kind;
}
