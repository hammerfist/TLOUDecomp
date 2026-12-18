// tu_1210.cpp
//
// TU 1210, 3 functions (helpers + 0x00a74940), between process-snapshot.cpp-era
// debug-selection.cpp (TU 1209) and clock.cpp (TU 1211).  No path string in the TU.
//
// What it is: relocation of a two-pointer object after a memory block moved
// (same (delta, lo, hi) convention as Process::vf_10).  Pointers inside [lo, hi)
// are shifted by delta; NULL stays NULL.  The +8 pointer is handled first.
// Owner type UNRESOLVED (a {prev, next}-like pair or a list head [I]).
#include <stdint.h>
#include "unk/nd-tu-statics.h"

// @func 0x00a74760 sym=_ZL11sub_0a74760PcmPKcz
// @func 0x00a74820 sym=_ZL11sub_0a74820PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a74760, sub_0a74820)

struct Unk_PtrPair_1210
{
    char* field_00;       // +0x00 [V] pointer relocated second
    char* field_08;       // +0x08 [V] pointer relocated first
};

// The test order (hi, lo, NULL) and the branchy code suggest an inline helper.
template <typename T>
static inline void Unk_RelocatePointer(T& ptr, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    // Pointer compares: integer compares hoist the NULL test [V 0xa74944].
    char* q = (char*)ptr;
    if (q < (char*)hi && q >= (char*)lo && q)
        ptr = (T)(q + delta);
}

// @func 0x00a74940
// INFERRED role: Relocate(delta, lo, hi).
void sub_0a74940(Unk_PtrPair_1210* p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocatePointer(p->field_08, delta, lo, hi);
    Unk_RelocatePointer(p->field_00, delta, lo, hi);
}
