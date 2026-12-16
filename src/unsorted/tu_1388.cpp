// Reconstruction of TU 1388 (0xbed8f0..0xbedeae, 14 functions).
// No source-path string (ndlib/util by position).
//
// The "stdcon" console message channels: three in-memory message outputs from
// corelib/util/msg-mem.cpp, constructed by this TU's static initialiser with the names
// in the image and registered on channels 3..5 by sub_0bedad0:
//   channel 3  g_1a8aff0  "stdcon-persistent"    ring buffer output (vtable 0x14f5020)
//   channel 4  g_1a8af50  "stdcon-pauseable"     log output (vtable 0x14f50b8)
//   channel 5  g_1a8afa0  "stdcon-nonpauseable"  log output
// A channel remap hook sends channel 2 to 4 or 5 depending on the context process.
// Plus small accessors of the settings block g_153d930 and two printf-style helpers.

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/msg.h"
#include "unk/ndlib-util.h"

// corelib/util/msg-mem.cpp members (classes defined in that .cpp; called here as
// plain functions on the object storage).
void sub_0c852e0(void *ring, const char *name, uint8_t *buf, uint32_t len);   // ring ctor
void sub_0c85320(void *ring);                                                  // ring dtor
void sub_0c854b0(void *ring, uint8_t *buf, uint32_t len);                      // ring set buffer
void sub_0c85480(void *ring);                                                  // ring clear (+0x80)
void sub_0c85990(void *log, const char *name, uint8_t *buf, uint32_t len);    // log ctor
void sub_0c85b80(void *log);                                                   // log dtor
void sub_0c85aa0(void *log, uint8_t *buf, uint32_t len);                       // log SetBuffer (DB name)
void sub_0c85d90(void *log);                                                   // log clear

extern uint8_t g_1520448[];                                                    // __dso_handle
extern "C" int __cxa_atexit(void (*fn)(void *), void *arg, void *dso);

struct Process;
Process *GetContextProcess();                                                  // 0xa7d160

// gamelib/state-script/ss-manager.cpp (TU 765): vprintf-style report on the object
// g_1642b90.  Role INFERRED.
struct Unk_1642b90;
extern Unk_1642b90 g_1642b90;
void sub_0776dd0(Unk_1642b90 *self, const char *fmt, va_list args);

// Object storage (.bss).  Sizes from the address gaps [I].  Internal: every reference in the
// image comes from this TU, and the stores are rip-relative (no GOT) [V 0xbedcff, 0xbedd60].
alignas(16) static uint8_t g_1a8af50[0x50];   // "stdcon-pauseable" log output
alignas(16) static uint8_t g_1a8afa0[0x50];   // "stdcon-nonpauseable" log output
alignas(16) static uint8_t g_1a8aff0[0x30];   // "stdcon-persistent" ring output

// Buffer descriptors passed to sub_0bedad0 [V]: {buffer, length} x 3, stride 0x10.
struct Unk_StdconBuffers {
    uint8_t *persistent;      uint32_t persistentLen;     uint32_t pad_0c;
    uint8_t *pauseable;       uint32_t pauseableLen;      uint32_t pad_1c;
    uint8_t *nonpauseable;    uint32_t nonpauseableLen;   uint32_t pad_2c;
};

static inline uint8_t *Settings()
{
    return (uint8_t *)&g_153d930;
}

// @func 0x00bed8f0 sym=_ZL11sub_0bed8f0PcmPKcz

// @func 0x00bed9b0 sym=_ZL11sub_0bed9b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bed8f0, sub_0bed9b0)

uint32_t sub_0bedb90(uint32_t channel);

// @func 0x00bedad0
// Registers and enables the three stdcon outputs, gives them their buffers and installs
// the channel remap hook.
void sub_0bedad0(const Unk_StdconBuffers *b)
{
    sub_0c84490(3, (Unk_MsgChannelObj *)g_1a8aff0);
    sub_0c84490(4, (Unk_MsgChannelObj *)g_1a8af50);
    sub_0c84490(5, (Unk_MsgChannelObj *)g_1a8afa0);
    sub_0c84580(3, true);
    sub_0c84580(4, true);
    sub_0c84580(5, true);
    sub_0c854b0(g_1a8aff0, b->persistent, b->persistentLen);
    sub_0c85aa0(g_1a8af50, b->pauseable, b->pauseableLen);
    sub_0c85aa0(g_1a8afa0, b->nonpauseable, b->nonpauseableLen);
    sub_0c845b0(sub_0bedb90);
}

// @func 0x00bedb90
// Channel remap hook: channel 2 goes to 5 (non-pauseable) when there is a context
// process without flag bit 1 of its byte +0x42, otherwise to 4.
uint32_t sub_0bedb90(uint32_t channel)
{
    if (channel != 2)
        return channel;
    const uint8_t *p = (const uint8_t *)GetContextProcess();
    if (p != NULL && !(p[0x42] & 2))
        return 5;
    return 4;
}

// @func 0x00bedbc0
void sub_0bedbc0(uint32_t v)
{
    *(uint32_t *)(Settings() + 4) = v;
}

// @func 0x00bedbd0
uint32_t sub_0bedbd0(void)
{
    return *(uint32_t *)(Settings() + 4);
}

// @func 0x00bedbe0
void sub_0bedbe0(bool v)
{
    Settings()[0x11] = v;
}

// @func 0x00bedbf0
void sub_0bedbf0(uint32_t v)
{
    *(uint32_t *)(Settings() + 8) = v;
}

// @func 0x00bedc00
// Formats into a 0x200-byte buffer, sets message kind 1 on channel 3 and prints the
// buffer there (as a format string, as in the image).  40 callers.
void sub_0bedc00(const char *fmt, ...)
{
    char buf[0x200];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    sub_0c84ff0(3, 1);
    sub_0c84c70(3, buf);
}

// @func 0x00bedcf0
// Sets byte +0x26 of the ring output (channel 3) or +0x25 of a log output (4, 5).
// Q14: case order 4, 5, 3 reproduces the compare order 3, 5, 4 of the image [V 0xbedcf0].
void sub_0bedcf0(uint32_t channel, bool v)
{
    switch (channel) {
    case 4: g_1a8af50[0x25] = v; break;
    case 5: g_1a8afa0[0x25] = v; break;
    case 3: g_1a8aff0[0x26] = v; break;
    }
}

// @func 0x00bedd20
// Clears the output of channel 3, 4 or 5.
// Q14: case order as in sub_0bedcf0 (compares 3, 5, 4) [V 0xbedd20].
void sub_0bedd20(uint32_t channel)
{
    switch (channel) {
    case 4: sub_0c85d90(g_1a8af50); break;
    case 5: sub_0c85d90(g_1a8afa0); break;
    case 3: sub_0c85480(g_1a8aff0); break;
    }
}

// @func 0x00bedd60
// Sets byte +0x24 of the pauseable log output.
void sub_0bedd60(bool v)
{
    g_1a8af50[0x24] = v;
}

// @func 0x00bedd70
// printf-style forwarder to sub_0776dd0(&g_1642b90, fmt, args).  84 callers.
void sub_0bedd70(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    sub_0776dd0(&g_1642b90, fmt, ap);
    va_end(ap);
}

// @func 0x00bede10
// Static initialiser of the TU (last function, .ctors slot 0x15555c0).
void sub_0bede10(void)
{
    sub_0c85990(g_1a8af50, "stdcon-pauseable", NULL, 0);
    __cxa_atexit(sub_0c85b80, g_1a8af50, g_1520448);
    sub_0c85990(g_1a8afa0, "stdcon-nonpauseable", NULL, 0);
    __cxa_atexit(sub_0c85b80, g_1a8afa0, g_1520448);
    sub_0c852e0(g_1a8aff0, "stdcon-persistent", NULL, 0);
    __cxa_atexit(sub_0c85320, g_1a8aff0, g_1520448);
}
