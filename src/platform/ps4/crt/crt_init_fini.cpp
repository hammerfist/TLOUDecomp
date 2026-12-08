// PS4 SDK C runtime: _init / _fini.
//
// Neither function has an unwind FDE (kind 'nofde').  Identity: the ELF dynamic
// table has DT_INIT = 0x20 and DT_FINI = 0x1085b30 (checked by recon-a), _start
// calls 0x20 directly and registers 0x1085b30 with atexit, and both bodies are
// the classic constructor/destructor list walkers.  name_source: sdk-known.
//
// Data layout in this image (all verified by reading the file):
//   0x1554408            -1 sentinel that starts the constructor list
//   0x1554410..0x1555e18 834 constructor pointers
//   0x1555e20            0  (end of constructor list)
//   0x1555e28            -1 sentinel that starts the destructor list
//   0x1555e30            0  (first destructor slot; the list is empty)
//   0x1555e38            start of .bss; DT_PREINIT_ARRAY, DT_INIT_ARRAY and
//                        DT_FINI_ARRAY all point here with size 0
// INFERRED: these correspond to the conventional __CTOR_LIST__/__CTOR_END__/
// __DTOR_LIST__/__DTOR_END__ symbols; the image carries no names for them.

#include "unk/startup.h"

// @func 0x00000020
extern "C" void _init(void)
{
    // Loop 1: forward walk of an (empty) function-pointer array.  The start is
    // taken RIP-relative (0x1555e38), the end bound for the entry test is read
    // from relro slot 0x1512ef8 (also 0x1555e38) and the loop bound is again
    // the RIP-relative 0x1555e38, so in this image the body never runs.
    Unk_VoidFn *p = g_1555e38;
    if (p < g_1512ef8) {
        do {
            Unk_VoidFn fn = *p;
            if (fn)
                fn();
            ++p;
        } while (p < g_1555e38);
    }

    // Loop 2: constructor list, walked backwards from its last slot.  Null
    // entries are skipped; the walk stops at the -1 sentinel.
    Unk_VoidFn *q = g_1555e18;
    for (;;) {
        Unk_VoidFn fn = *q;
        if (fn != 0) {
            if (fn == (Unk_VoidFn)(intptr_t)-1)
                break;
            fn();
        }
        --q;
    }
}

// @func 0x01085b30
extern "C" void _fini(void)
{
    if (g_1520458 & 1)
        return;

    // Destructor list, walked forwards until the first null entry.
    Unk_VoidFn fn = g_1555e30[0];
    if (fn) {
        Unk_VoidFn *next = g_1555e38;   // slot after g_1555e30[0]
        do {
            fn();
            fn = *next;
            ++next;
        } while (fn);
    }
    g_1520458 = 1;
}
