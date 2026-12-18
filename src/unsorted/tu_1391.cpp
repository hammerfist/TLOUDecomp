// Reconstruction of TU 1391 (0xbef4c0..0xbef891, 12 functions).
// No source-path string; ndlib/util by neighbour interpolation.
//
// The "DoutJob" message output (vtable 0x14f2898): a msg output object whose name
// (slot +0x18) is "DoutJob" unless the calling thread has a record with a name, and
// whose write slot (+0x20) forwards to that thread's own target output.  The per-thread
// record (Unk_DoutJobData) lives in the TLS variable tls_m0b0.  Slots +0x28..+0x48
// come from the corelib msg-output base (TU 1522) and slots +0x50..+0x78 from TU 1388.
// The only constructor call is in sub_0671f80 (TU 655) on the bss object 0x1601b80.
// The class name is not evidenced ("DoutJob" is only its message-output name).

#include <stdint.h>
#include <stddef.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"

void operator delete(void *p) throw();     // 0xc81050
void operator delete[](void *p) throw();   // 0xc81070

extern const void *vt_14f2898[];           // vtable symbol 0x14f2898 (slots start at +0x10)

struct Unk_DoutJob {
    const void *const *vtbl;               // +0x00
};

typedef void (*Unk_MsgWriteFn)(Unk_MsgOutput *self, const char *text);
typedef void (*Unk_MsgDeleteFn)(Unk_MsgOutput *self);

static inline Unk_DoutJobData *CurrentData(void)
{
    return (Unk_DoutJobData *)sub_0c82380(tls_m0b0);
}

// @func 0x00bef4c0 sym=_ZL11sub_0bef4c0PcmPKcz

// @func 0x00bef580 sym=_ZL11sub_0bef580PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bef4c0, sub_0bef580)

// @func 0x00bef6a0
// Constructor: installs the vtable and resets the calling thread's record pointer
// (sub_0c82060 returns 0).
void sub_0bef6a0(Unk_DoutJob *self)
{
    self->vtbl = (const void *const *)(vt_14f2898 + 2);
    tls_m0b0 = sub_0c82060();
}

// @func 0x00bef6e0
// Slot +0x18: output name.  The thread record's name when non-empty, else "DoutJob".
const char *sub_0bef6e0(Unk_DoutJob *self)
{
    (void)self;
    Unk_DoutJobData *d = CurrentData();
    if (d != NULL && d->name[0] != 0)
        return d->name;
    return "DoutJob";
}

// @func 0x00bef720
// Slot +0x20: write.  Forwards to the thread's target output (its slot +0x20) when the
// thread has a record with a buffer; drops the text otherwise.
void sub_0bef720(Unk_DoutJob *self, const char *text)
{
    (void)self;
    Unk_DoutJobData *d = CurrentData();
    if (d != NULL && d->buffer != NULL) {
        Unk_MsgOutput *t = d->target;
        ((Unk_MsgWriteFn)((void *const *)t->vtbl)[4])(t, text);
    }
}

// @func 0x00bef770
// UNRESOLVED: no callers or table references; returns 32-bit zero.
int sub_0bef770(void)
{
    return 0;
}

// @func 0x00bef780
// Destroys a per-thread record: deletes the target output (virtual deleting
// destructor), the buffer (delete[]) and the record, each under free context 8 with
// empty source-location strings (the shape of an allocator-context delete macro).
void sub_0bef780(Unk_DoutJobData *d)
{
    if (d == NULL)
        return;
    // One context per delete, each in its own frame slot [V rbp-0x10, -0x18, -0x20].
    Unk_AllocContext ctxTarget;
    sub_0c7cfe0("", 0, "");
    ctxTarget.field_00 = 8;
    sub_0c7e290(&ctxTarget);
    if (d->target != NULL)
        ((Unk_MsgDeleteFn)((void *const *)d->target->vtbl)[1])(d->target);
    Unk_AllocContext ctxBuffer;
    sub_0c7cfe0("", 0, "");
    ctxBuffer.field_00 = 8;
    sub_0c7e290(&ctxBuffer);
    if (d->buffer != NULL)
        operator delete[](d->buffer);
    Unk_AllocContext ctxRecord;
    sub_0c7cfe0("", 0, "");
    ctxRecord.field_00 = 8;
    sub_0c7e290(&ctxRecord);
    operator delete(d);
}

// @func 0x00bef830
// Sets the calling thread's record (sub_0c82390 stores into the TLS slot).
void sub_0bef830(Unk_DoutJobData *d)
{
    sub_0c82390(&tls_m0b0, (uint64_t)d);
}

// @func 0x00bef860
// The record's buffer, or NULL for no record.
char *sub_0bef860(Unk_DoutJobData *d)
{
    return d != NULL ? d->buffer : NULL;
}

// @func 0x00bef870
// Slot +0x00: complete destructor (nothing to do).
void sub_0bef870(Unk_DoutJob *self)
{
    (void)self;
}

// @func 0x00bef880
// Slot +0x08: deleting destructor.
void sub_0bef880(Unk_DoutJob *self)
{
    operator delete(self);
}

// @func 0x00bef890
// Slot +0x10 (registration notification): no-op.  The same address also fills slot
// +0x10 of the corelib msg outputs (vtables 0x14f4f20, 0x14f4fb0, 0x14f5040, 0x14f50d8).
void sub_0bef890(Unk_DoutJob *self)
{
    (void)self;
}
