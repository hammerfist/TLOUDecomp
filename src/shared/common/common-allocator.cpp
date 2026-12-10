// Partial reconstruction of TU 2 (0x7e90..0xb6f4, 41 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-allocator.cpp
// Reconstructed functions include a vtable destructor thunk, an unreferenced
// bare return, and the small function called directly by SystemInit. The large
// initialiser at 0x8420 (3712 bytes) is not reconstructed.
//
// Build: 0x80f0 and 0x98e0 compile as MATCH*; no behavioral verification.

#include "unk/startup.h"
#include "unk/corelib-memory.h"

// @func 0x000080f0
// Vtable destructor thunk: forwards the receiver to the allocator base
// destructor. The vtable slot at 0x14f43f8 and tail target 0xc7e2e0 identify it.
void sub_00080f0(void *self)
{
    sub_0c7e2e0(self);
}

// @func 0x000099f0
// Bare return; no callers or table references identify a role.
void sub_00099f0(void)
{
}

// @func 0x00009a10
// Bare return; no callers or table references identify a role.
void sub_0009a10(void)
{
}

// @func 0x00009ae0
// Bare return; no callers or table references identify a role.
void sub_0009ae0(void)
{
}

// @func 0x0000a5c0
// Shared vtable entry: returns the integer value zero. The receiver is unused.
uint32_t sub_000a5c0(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a730
// Shared allocator vtable slot +0xa0: integer zero, receiver unused.
uint32_t sub_000a730(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a740
// Shared allocator vtable slot +0xa8: false, with all arguments unused.
bool sub_000a740(void *self, void *p, uint32_t subTag)
{
    (void)self;
    (void)p;
    (void)subTag;
    return false;
}

// @func 0x0000a750
// Shared allocator vtable slot +0xb0: 64-bit zero, receiver unused.
uint64_t sub_000a750(void *self)
{
    (void)self;
    return 0;
}

// @func 0x0000a760
// Shared allocator vtable slot +0xc0: no-op.
void sub_000a760(void *self)
{
    (void)self;
}

// @func 0x0000a770
// Shared allocator vtable slot +0xc8: no-op.
void sub_000a770(void *self)
{
    (void)self;
}

// @func 0x0000a780
// Bare return referenced by three allocator vtable slots; role unresolved.
void sub_000a780(void *self)
{
    (void)self;
}

// @func 0x00009a00
// Bare return. The sole observed caller passes a 32-bit value from sub_0c7d010;
// its role and signedness are unresolved.
void sub_0009a00(uint32_t a1)
{
    (void)a1;
}

// @func 0x000098e0
// Two instructions: 'lea rdi, [g_15650f0]; jmp sub_0c7e4c0'.  The callee's
// assert text names it 'MakeThreadSafe'.
void sub_00098e0(void)
{
    MakeThreadSafe(&g_15650f0);   // tail call
}
