// Provisional declarations of ndlib/profiling: profile-cpu.cpp (TU 1230, 0xa863b0..0xa8680e).
// NOT an original header.  Owner: render-44.  Other agents may append in their own section.
//
// The declarations below are copies of the ones profile-cpu.cpp makes locally (it includes no
// header for them); layouts and signatures are identical.  Proposal: profile-cpu.cpp should
// include this header and drop its local copies (not done here: the file belongs to its owner).
// Until then a TU must not include both.
//
// Evidence tags: [V] offset/role read or written by the code as described, [N] name from
// image text, [I] inferred.
#ifndef UNK_PROFILING_H
#define UNK_PROFILING_H

#include <stdint.h>

// ---- render-44: profile-cpu.cpp (TU 1230), users outside the TU ----
// Callers of sub_0a86590 / ProfileNugget::ProfileNugget outside TU 1230 found in the image:
// lightenv-mgr.cpp sub_0b23b50 [V 0xb241ae, 0xb241c6] and others (8 xrefs).

// Timed marker returned by the profiler [V profile-cpu.cpp 0xa86590].
struct Unk_ProfileMarker
{
    uint64_t    m_start;    // +0x00 [V]
    uint64_t    m_end;      // +0x08 [V]
    uint32_t    m_jobId;    // +0x10 [V]
    uint32_t    pad_14;
    uint64_t    field_18;   // +0x18 [V]
    const void* m_pName;    // +0x20 [V]
    uint64_t    field_28;   // +0x28 [V]
};

// INFERRED: open a timed marker for the current thread; pName is a ProfileNugget [V callers].
Unk_ProfileMarker* sub_0a86590(const void* pName);   // 0xa86590
// INFERRED: close a timed marker (NULL allowed).
void sub_0a86600(Unk_ProfileMarker* pMarker);        // 0xa86600

// [N] 'ProfileNugget' (assert function name, sym _ZN13ProfileNuggetC2EjPv).  Callers keep it in a
// function-local static (guarded construction) [V 0xb24181..0xb241ba].
class ProfileNugget
{
public:
    ProfileNugget(uint32_t id, void* p);   // 0xa86620
    void sub_0a86690();                    // 0xa86690

    uint32_t field_00;   // +0x00 [V]
    uint32_t pad_04;
    void*    field_08;   // +0x08 [V] profiler entry of `id`
    void*    field_10;   // +0x10 [V] second constructor argument (callers pass a name string [V])
};
// ---- end render-44 ----

#endif // UNK_PROFILING_H
