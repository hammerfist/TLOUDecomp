// shared/src/common/audio/vox.cpp (TU 16, 0x1e990..0x2ec00, 220 functions).
// Path evidence: unique source-path string in the image. Reconstructing agent: codex-third.

#include "unk/corelib-memory.h"
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#include "unk/common-audio.h"

// @func 0x001f620
// Bare return; the sole observed caller supplies no explicit arguments.
void sub_001f620(void)
{
}

// @func 0x0020b90
// Bare return; no callers or table references identify a role.
void sub_0020b90(void)
{
}

// @func 0x0022040
// Returns the address of the opaque state block; callers read its byte +0x11.
uint8_t *sub_0022040(void)
{
    return g_001566d4c;
}

// @func 0x002d550
// Bare return referenced by vtable slot 0x1474a90; role unresolved.
void sub_002d550(void *self)
{
    (void)self;
}

// @func 0x002d560
// Tail thunk to the inferred scalar deallocator; vtable slot 0x1474a98.
void sub_002d560(void *self)
{
    sub_0c81050(self);
}

// @func 0x002de70
// Bare return shared by multiple vtables; exact slot role unresolved.
void sub_002de70(void *self)
{
    (void)self;
}

// @func 0x002de80
// Bare return shared by multiple vtables; exact slot role unresolved.
void sub_002de80(void *self)
{
    (void)self;
}

// @func 0x002de90
// Tail thunk to the inferred scalar deallocator.
void sub_002de90(void *self)
{
    sub_0c81050(self);
}

// @func 0x002e490
// Bare return shared by many vtables; exact slot role unresolved.
void sub_002e490(void *self)
{
    (void)self;
}
