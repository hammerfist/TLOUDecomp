// Fact manager declarations (shared/src/gamelib/facts/fact-manager.cpp, TU 767), as seen from
// callers outside that TU.  NOT an original header.  TU 767 is not reconstructed.
// Owner: o55-caudio-1 (first author, for common/audio/vox-remap.cpp).  Others may append; do
// not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_FACTS_H
#define UNK_FACTS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Unk_BoxedValue, U32, I32

// Two boxed values handed to sub_077d730 as the query (0x20 bytes) [V vox-remap.cpp 0x2f1fb].
// sub_077ee90 clears both and gives the second the type 3; vox-remap.cpp stores a U32 in the
// second and sub_0017b70 fills the first (type 2).  Roles INFERRED.
struct Unk_FactQuery
{
    Unk_BoxedValue m_args[2];
};
void sub_077ee90(Unk_FactQuery* pQuery);   // 0x77ee90 [V] initialise (+0, +0xc, +0x10 = 0; +0x1c = 3)

// The object at 0x1643645 passed as sub_077d730's first argument (nd-game-object.cpp keeps a
// private byte-array view of the same address).
extern uint8_t g_1643645[];

// 0x77d730: returns the index of the matching entry of pList (count entries), or -1.  Seven
// arguments [V abi: six registers + one stack slot]; roles of pContext / p6 / a7 UNRESOLVED.
I32 sub_077d730(void* pFactMgr, U32 count, void** pList, void* pContext, Unk_FactQuery* pQuery,
                void* p6, I32 a7);

#endif // UNK_FACTS_H
