// fixedsizeheap.h
//
// Declarations needed by src/shared/corelib/containers/fixedsizeheap.cpp (TU 1474).
// The existence and name of an original header are NOT evidenced; this file is
// named after the .cpp per docs/WORKFLOW.md.
//
// Layout is reconstructed from the member accesses in TU 1474 only.
#ifndef RECON_CORELIB_CONTAINERS_FIXEDSIZEHEAP_H
#define RECON_CORELIB_CONTAINERS_FIXEDSIZEHEAP_H

#include "../corelib-pilot-externs.h"

// Bit set embedded in the heap at +0x08.
// Type name UNRESOLVED.  The member name `m_usage` and the method name
// `IsBitSet` are string-evidence: 'm_usage.IsBitSet(entryIndex)' (0x119666a).
struct Unk_FixedSizeHeapUsageBits
{
    U64* field_00;   // +0x00  INFERRED: array of 64-bit blocks
    U32  field_08;   // +0x08  INFERRED: number of 64-bit blocks
    U32  pad_0c;     // +0x0c  never accessed in TU 1474
    U64  field_10;   // +0x10  INFERRED: number of valid bits (written only)
    U64  field_18;   // +0x18  INFERRED: bit count rounded up to 64 (written only)

    // INFERRED body: this is the `bt` + `jb` sequence at 0xc64a21 in Free().
    bool IsBitSet(U64 index) const
    {
        return ((field_00[index >> 6] >> (index & 0x3f)) & 1) != 0;
    }
};

// Callback of sub_0c64d70.  INFERRED from the call at 0xc64dba:
// rdi = element address, rsi = caller cookie, edx = 1 when the usage bit is clear.
typedef void (*Unk_FixedSizeHeapVisitFn)(void* pElement, void* pUserData, U32 isFree);

// Class name INFERRED from the file name fixedsizeheap.cpp (no string spells it).
// sizeof >= 0x50 (constructor writes up to +0x4f).
class FixedSizeHeap
{
public:
    FixedSizeHeap();                                            // 0xc648c0

    void* sub_0c648e0();                                        // 0xc648e0  INFERRED: allocate one element
    void  sub_0c64960();                                        // 0xc64960  empty
    void  Free(void* dataIn);                                   // 0xc64970
    void* GetHeapBlockPointer(void* p);                         // 0xc64a80
    void  sub_0c64ac0();                                        // 0xc64ac0  empty
    void  Init(I64 numElements, U64 elemSize, U32 alignment);   // 0xc64ad0
    void  sub_0c64c90();                                        // 0xc64c90  INFERRED: mark every element free
    bool  sub_0c64cd0(void* p);                                 // 0xc64cd0  INFERRED: address inside the data block
    void  sub_0c64cf0();                                        // 0xc64cf0  INFERRED: release the data block
    void* sub_0c64d30(void* p);                                 // 0xc64d30
    I64   sub_0c64d60(void* p);                                 // 0xc64d60  INFERRED: element index of an address
    void  sub_0c64d70(Unk_FixedSizeHeapVisitFn fn, void* pUserData); // 0xc64d70

    U8*                        m_pData;        // +0x00  string-evidence 'm_pData != 0'
    Unk_FixedSizeHeapUsageBits m_usage;        // +0x08  string-evidence 'm_usage.IsBitSet(entryIndex)'
    I64                        m_numElements;  // +0x28  string-evidence 'm_numElements == 0'
    I64                        field_30;       // +0x30  INFERRED: element stride (elemSize rounded up to alignment)
    I64                        field_38;       // +0x38  INFERRED: number of elements currently allocated
    U32                        field_40;       // +0x40  INFERRED: element alignment (0x1000 after construction)
    U32                        pad_44;         // +0x44  never accessed in TU 1474
    I64                        field_48;       // +0x48  INFERRED: index of the most recently allocated element
};

#endif // RECON_CORELIB_CONTAINERS_FIXEDSIZEHEAP_H
