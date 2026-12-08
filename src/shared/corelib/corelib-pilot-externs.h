// corelib-pilot-externs.h
//
// Provisional declarations shared by the corelib pilot translation units
// (fixedsizeheap.cpp, allocator-pool.cpp, mutex-ps4.cpp, semaphore-ps4.cpp).
//
// NOT an original header.  Everything in here is a placeholder for code that
// lives in translation units nobody has reconstructed yet.  When the owning TU
// is reconstructed, move the declaration to its real header and delete it here.
//
// Owner: recon-b (pilot).  See docs/subsystems/corelib-pilot.md.
#ifndef RECON_CORELIB_PILOT_EXTERNS_H
#define RECON_CORELIB_PILOT_EXTERNS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// ---------------------------------------------------------------------------
// Fixed-width integer aliases.
// `U8` is string-evidence: the assert text 'elemSize >= sizeof(U8*)' in
// fixedsizeheap.cpp (0x11966c0).  The other aliases are INFERRED by analogy.
// ---------------------------------------------------------------------------
typedef uint8_t  U8;
typedef uint16_t U16;   // INFERRED
typedef uint32_t U32;   // INFERRED
typedef uint64_t U64;   // INFERRED
typedef int32_t  I32;   // INFERRED
typedef int64_t  I64;   // INFERRED

// ---------------------------------------------------------------------------
// Assertion plumbing (TU 1528 / TU 1529, no source path known; claimed by recon-a).
//
// Machine-code shape of a failed assertion without message (every pilot TU):
//
//     call  sub_0c86ae0            ; rax = g_1b76790 (handler, may be NULL)
//     test  rax, rax
//     je    skip
//     lea   rdi, "<expression text>"
//     lea   rsi, "<__FILE__>"
//     lea   rdx, "<function name>"
//     lea   rcx, ""                ; always an empty string in the pilot TUs
//     mov   r8d, <line>
//     xor   r9d, r9d               ; no message
//     call  rax
//   skip:
//     int   0x41                   ; executed whether or not a handler exists
//     ...                          ; execution CONTINUES after the trap
//
// With a printf-style message, a second getter is called first:
//
//     call  sub_0c86ad0            ; rcx = g_1b76788 (formatter, may be NULL)
//     ...   r9 = formatter ? formatter(fmt, args...) : ""
//
// Note the asymmetry: "no message" passes NULL, "message but no formatter
// installed" passes "".
// ---------------------------------------------------------------------------

// Types, getters and RECON_ASSERT* macros now come from the shared header.
#include "unk/assert.h"

// Copies `path` (text after the first "src" + 1 separator when present) into the
// static buffer g_1b767a0 (0x104 bytes) and returns the buffer.  TU 1529.
const char* sub_0c86bc0(const char* path);


// ---------------------------------------------------------------------------
// Global allocation wrappers (TU 1515, memory-new-malloc-ps4.cpp).
//
// All of them are 17/22-byte thunks that tail-call sub_0c7d290(size, align,
// "UNKNOWN", 0, "UNKNOWN") or sub_0c7d370(ptr, "UNKNOWN", 0, "UNKNOWN").
// INFERRED identities (address order new / new[] / delete / delete[] repeated
// per overload; sub_0c81050 is the function called by deleting destructors):
//
//   sub_0c81050  operator delete(void*)
//   sub_0c81070  operator delete[](void*)
//   sub_0c810b0  operator new[](size_t, <alignment type A>)
//   sub_0c81130  operator new[](size_t, <alignment type B>)
//
// They stay plain functions here until TU 1515 is reconstructed.
// ---------------------------------------------------------------------------
void  sub_0c81050(void* p);
void  sub_0c81070(void* p);
void* sub_0c81090(size_t size, U32 align);   // INFERRED: operator new(size_t, alignment); used once by job-system.cpp (recon-c)
void* sub_0c810b0(size_t size, U32 align);
void* sub_0c81130(size_t size, U32 align);

#endif // RECON_CORELIB_PILOT_EXTERNS_H
