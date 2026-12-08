// Reconstruction of TU 1392 (0xbef8a0..0xbeff4a, 4 functions).
// No source-path string; ndlib/util by neighbour interpolation.
//
// The message-console ("msgcon") scroll update.  sub_0004070 passes the msg outputs
// of channels 3, 4 and 5 (sub_0c845c0); the marker texts the function appends name
// the first two "msgcon-persistent" and "msgcon-pauseable".  The text of all three is
// read into a 0xf000-byte temp buffer, its lines are counted against the number of
// lines that fit on screen, and the scroll state in g_153d930 is updated.  Nothing is
// drawn here: the buffer is only counted (the drawing is presumably compiled out of
// this build; UNRESOLVED).

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"
#include "unk/msg.h"
#include "unk/ndlib-util.h"

// View of g_153d930 (declared in unk/startup.h as Unk_153d930 with only +0x15 named).
struct Unk_MsgConState {
    float   scale;        // +0x00 [V] 0xbefdde multiplies the line height
    int32_t field_04;     // +0x04 [V] 0xbefdda subtracted from the usable height
    int32_t scrollDelta;  // +0x08 [V] 0xbefed7 consumed and cleared
    int32_t scrollPos;    // +0x0c [V] 0xbefee9
    bool    pinned;       // +0x10 [V] 0xbefeed toggled by the scroll logic; [I] role
    bool    enabled;      // +0x11 [V] 0xbefab1 nothing happens when false
};
#define MSGCON (*(Unk_MsgConState *)&g_153d930)

extern uint8_t g_1525e08[];    // +0xa8 bit 1 disables the console [V 0xbefac4]
extern uint8_t g_179f820[];    // +0x40 / +0x48 int32 screen extents [V 0xbefde2]; [I]
extern void   *g_1a7bc10;      // lazily created 0x30-byte object (font [I]), u32 at +0x1c
void sub_0ba5500(void *self);  // constructor of g_1a7bc10's object

enum { kMsgConBufSize = 0xf000 };

typedef bool     (*Unk_OutBoolFn)(Unk_MsgOutput *self);
typedef uint32_t (*Unk_OutReadFn)(Unk_MsgOutput *self, char *buf, uint32_t size, int a3, void *a4);

static inline void *Slot(Unk_MsgOutput *o, int i)
{
    return ((void *const *)o->vtbl)[i];
}
static inline bool HasText(Unk_MsgOutput *o)   { return ((Unk_OutBoolFn)Slot(o, 0x58 / 8))(o); }
static inline bool Overflowed(Unk_MsgOutput *o) { return ((Unk_OutBoolFn)Slot(o, 0x60 / 8))(o); }
static inline uint32_t ReadText(Unk_MsgOutput *o, char *buf, uint32_t size)
{
    return ((Unk_OutReadFn)Slot(o, 0x70 / 8))(o, buf, size, 0, NULL);
}

// @func 0x00bef8a0 sym=_ZL11sub_0bef8a0PcmPKcz

// @func 0x00bef960 sym=_ZL11sub_0bef960PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bef8a0, sub_0bef960)

// @func 0x00befa80
// UNRESOLVED: empty function, no references.
void sub_0befa80(void)
{
}

// @func 0x00befa90
// role: msgcon scroll update.  `self` is not read.  The overflow/end note is chosen by
// the third output's slot +0x60 without a null check of that output (as compiled), and
// is copied without advancing the length.
void sub_0befa90(void *self, Unk_MsgOutput *persistent, Unk_MsgOutput *pauseable, Unk_MsgOutput *normal)
{
    (void)self;
    if (!MSGCON.enabled || (g_1525e08[0xa8] & 2) != 0)
        return;

    ScopedTempAllocator temp("", 0, "");
    char *buf = new char[kMsgConBufSize];
    memset(buf, 0, kMsgConBufSize);

    uint32_t len = 0;
    if (persistent != NULL && HasText(persistent)) {
        len = ReadText(persistent, buf, kMsgConBufSize);
        if (Overflowed(persistent) && len + 0x1c <= kMsgConBufSize) {
            memcpy(buf + len, "  < msgcon-persistent end >\n", 0x1c);
            len += 0x1c;
        }
    }
    if (pauseable != NULL) {
        bool has = HasText(pauseable);
        if (len < kMsgConBufSize && has) {
            if (len + 3 <= kMsgConBufSize) {
                memcpy(buf + len, "\x1b[m", 3);     // reset colours
                len += 3;
            }
            len += ReadText(pauseable, buf + len, kMsgConBufSize - len);
            if (Overflowed(pauseable) && len + 0x20 <= kMsgConBufSize) {
                memcpy(buf + len, "  < msgcon-pauseable overflow >\n", 0x20);
                len += 0x20;
            }
        }
    }
    if (normal != NULL) {
        bool has = HasText(normal);
        if (len < kMsgConBufSize && has) {
            if (len + 3 <= kMsgConBufSize) {
                memcpy(buf + len, "\x1b[m", 3);
                len += 3;
            }
            len += ReadText(normal, buf + len, kMsgConBufSize - len);
        }
    }

    int lines = 0;
    for (uint32_t i = 0; i < len; ++i)
        lines += buf[i] == '\n';

    float scale = MSGCON.scale;
    int32_t top = *(int32_t *)(g_179f820 + 0x40);
    int32_t field04 = MSGCON.field_04;
    int32_t bottom = *(int32_t *)(g_179f820 + 0x48);
    if (g_1a7bc10 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x13;
        PushAllocator(&ctx, "", 0, "");
        void *font = operator new(0x30);
        sub_0ba5500(font);
        g_1a7bc10 = font;
        PopAllocator();
    }
    uint32_t metrics = *(uint32_t *)((char *)g_1a7bc10 + 0x1c);
    float lineHeight = scale * (float)(int)((metrics & 0xffff) + (metrics >> 16));
    int maxLines = (int)((float)(-10 - top - field04 + bottom) / lineHeight);

    if (lines >= maxLines) {
        bool overflow = Overflowed(normal);
        uint32_t n = overflow * 5 + 0x11;
        if (len + n <= kMsgConBufSize)
            memcpy(buf + len, overflow ? "  < msgcon overflow >\n" : "  < msgcon end >\n", n);
        ++lines;
    }
    int excess = lines - maxLines;
    if (excess < 0)
        excess = 0;

    int32_t delta = MSGCON.scrollDelta;
    int32_t pos = MSGCON.scrollPos + delta;
    MSGCON.scrollPos = pos;
    if (MSGCON.pinned) {
        pos = pos <= 0 ? pos : 0;
        MSGCON.scrollPos = pos;
        if (pos + excess <= 0 && delta < 0) {
            MSGCON.pinned = false;
            MSGCON.scrollPos = 0;
        }
    } else {
        pos = pos >= 0 ? pos : 0;
        MSGCON.scrollPos = pos;
        if (pos >= excess && delta > 0) {
            MSGCON.pinned = true;
            MSGCON.scrollPos = 0;
        }
    }
    MSGCON.scrollDelta = 0;
}
