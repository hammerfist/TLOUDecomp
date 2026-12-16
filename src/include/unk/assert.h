// Shared assertion plumbing (provisional; original macro names UNRESOLVED).
//
// Single source of truth for every reconstructed TU. Merged from the two pilot
// headers (startup.h, corelib-pilot-externs.h).
//
// Machine-code shape of a failed assertion (verified across the pilot TUs):
//
//     call  sub_0c86ae0            ; rax = g_1b76790 (handler, may be NULL)
//     test  rax, rax / je skip
//     [with message: call sub_0c86ad0 ; formatter g_1b76788, may be NULL]
//     rdi=expr text, rsi=__FILE__, rdx=function name, rcx="" (TU-local empty literal),
//     r8d=line, r9=message (NULL when none; "" when a message exists but no formatter)
//     call  rax
//   skip:
//     int   0x41                   ; executed whether or not a handler exists
//     ...                          ; execution CONTINUES after the trap
//
// Handler return type: the installed handler sub_083a780 returns 0 in eax; no call
// site reads the value. Declared `int` to match that function (INFERRED).
// The 4th parameter is printed as "Built: %s" by sub_083a780 (hence `built`); every
// observed call site passes "".
#pragma once

#include <stddef.h>

typedef int (*Unk_AssertHandler)(const char *expr, const char *file, const char *func,
                                 const char *built, int line, const char *msg);
typedef const char *(*Unk_AssertFormatter)(const char *fmt, ...);
typedef Unk_AssertFormatter Unk_FormatHook;   // name used by startup.h / tu_1528.cpp

void                sub_0c86aa0(Unk_AssertFormatter hook);   // 0x0c86aa0 set formatter
void                sub_0c86ab0(Unk_AssertHandler handler);  // 0x0c86ab0 set handler
Unk_AssertFormatter sub_0c86ad0(void);                       // 0x0c86ad0 get formatter
Unk_AssertHandler   sub_0c86ae0(void);                       // 0x0c86ae0 get handler

#if defined(__PS4__)
// The PS4 target lowers the debug trap to `int 0x41` itself (no inline asm, no scheduling barrier).
#define RECON_TRAP() __builtin_debugtrap()
#elif defined(__GNUC__) || defined(__clang__)
#define RECON_TRAP() __asm__ volatile("int $0x41")
#else
#define RECON_TRAP() ((void)0)
#endif
#define RECON_INT41() RECON_TRAP()

// Failure path only (caller has already tested the condition).
#define RECON_ASSERT_FAIL(exprText, fileText, funcText, emptyText, lineNo)        \
    do {                                                                          \
        Unk_AssertHandler reconH_ = sub_0c86ae0();                                \
        if (reconH_)                                                              \
            reconH_((exprText), (fileText), (funcText), (emptyText), (lineNo), NULL); \
        RECON_TRAP();                                                             \
    } while (0)

// Full assertion. Literal texts are passed explicitly because this tree's
// __FILE__/__LINE__ differ from the original build.
#define RECON_ASSERT(cond, exprText, file, func, line)                            \
    do {                                                                          \
        if (!(cond))                                                              \
            RECON_ASSERT_FAIL((exprText), (file), (func), "", (line));            \
    } while (0)

#define RECON_ASSERTF(cond, exprText, file, func, line, ...)                      \
    do {                                                                          \
        if (!(cond)) {                                                            \
            Unk_AssertHandler reconH_ = sub_0c86ae0();                            \
            if (reconH_) {                                                        \
                Unk_AssertFormatter reconF_ = sub_0c86ad0();                      \
                const char *reconMsg_ = reconF_ ? reconF_(__VA_ARGS__) : "";      \
                reconH_((exprText), (file), (func), "", (line), reconMsg_);       \
            }                                                                     \
            RECON_TRAP();                                                         \
        }                                                                         \
    } while (0)

// TU 1525 (src/unsorted/tu_1525.cpp, next to the assert hooks; appended by o55-ndanim-20 for
// anim-streaming.cpp): text of an engine result code [V curated signature].
const char *sub_0c86840(const int *pCode);   // 0x0c86840
