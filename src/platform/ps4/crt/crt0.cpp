// PS4 SDK C runtime: process entry point.
//
// TU 689 (single function, no source-path string).  SDK runtime code, not game
// code.  Identity: this is the ELF e_entry (0x6d1e10) and its body is the
// standard crt0 sequence; all five imports it calls are NID-hash verified
// (_init_env, atexit, catchReturnFromMain, exit; see table nid_names).
// name_source: sdk-known.

#include <stdlib.h>

#include "unk/startup.h"

// @func 0x006d1e10
extern "C" void _start(void *args, void (*exitFn)(void))
{
    // rdi points at a block whose first dword is argc; argv starts 8 bytes in.
    int    argc = *(int *)args;                   // mov r14d, [rdi]
    char **argv = (char **)((char *)args + 8);    // lea r15, [rdi + 8]

    // UNRESOLVED: rdi/rsi still hold the incoming (args, exitFn) at this call;
    // the disassembly cannot show whether _init_env actually consumes them.
    // INFERRED: 'args' is passed, as in the public crt0 for this platform.
    _init_env(args);

    atexit(exitFn);          // registered unconditionally (no null check)
    atexit(&_fini);          // 0x1085b30
    _init();                 // 0x20

    int rc = main(argc, argv /*, third argument register edx = 0 */);
    // NOTE: the original call is main(argc, argv, 0); the reconstructed main()
    // at 0x10d40 never reads its third argument.

    catchReturnFromMain(rc);
    exit(rc);
    // ud2 - not reached
}
