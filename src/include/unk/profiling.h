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

// ---- o55-glib-3: replay-mgr.cpp (TU 1225), used by nd-cutscene.cpp ----
// View of the replay manager g_1773ad0; replay-mgr.cpp defines the full class locally (a TU must
// not include both).  sub_0a84e70 is empty, but both callers pass a 32-bit argument in esi
// (0 at 0x956b98, 1 at 0x956ecf); replay-mgr.cpp declares it without one (proposal: add it).
class Unk_ReplayMgr
{
public:
    int64_t SwapInMainPath();         // 0xa84ea0, used by TU 975
    void sub_0a84e70(uint32_t a);   // 0xa84e70
};
extern Unk_ReplayMgr g_1773ad0;
// ---- end o55-glib-3 ----

// ---- o55-ndanim-16: profile-mgr.cpp (TU 1223) ----
// The profile manager: one static instance (.bss 0x1771810, size 0x2220: the next object starts at
// 0x1773a30), reached through the accessor sub_0a81b60, which every caller uses (they keep the result
// as void*, as profile-cpu.cpp and unk/render.h declare it).  Destructor 0xa81a50, registered with
// __cxa_atexit by the static initialiser 0xa84740 [V 0xa848b0].  Only the touched offsets.

// Category descriptor, 0x18 bytes [N 'category->m_category', 'category->m_pName' (AppendGpuCategory)].
struct Unk_ProfileCategory
{
    int32_t     m_category;   // +0x00 [N] index (signed: jl / movsxd [V 0xa81e13])
    uint32_t    pad_04;
    const char* m_pName;      // +0x08 [N]
    uint64_t    m_10;         // +0x10 [V] copied
};

// Marker ring of one thread (sub_0a82150) [V 0xa82180].
struct Unk_ProfileMarkerRing
{
    Unk_ProfileMarker* m_00;   // +0x00 [V] storage
    uint64_t           m_08;   // +0x08 [V] capacity
    uint64_t           m_10;   // +0x10 [V] count (saturates at m_08)
    uint64_t           m_18;   // +0x18 [V] next index
};

// 0x48-byte record handed out by sub_0a82200 [V 0xa8221b].
struct Unk_ProfileItem48
{
    uint8_t m_data[0x48];
};
struct Unk_ProfileItemRange
{
    uint8_t            pad_00[8];
    Unk_ProfileItem48* m_08;   // +0x08 [V] next free
    Unk_ProfileItem48* m_10;   // +0x10 [V] end
};

// 0x78-byte record of the TU 1227 ring (sub_0a85630, stride 0x78 [V 0xa85642]); fields cleared by
// sub_0a82230 [V 0xa822bd].
struct Unk_ProfileEvent78
{
    uint8_t  pad_00[0x10];
    uint64_t m_10[2];          // +0x10 [V] one 16-byte clear [I type]
    uint16_t m_20;             // +0x20 [V]
    uint8_t  pad_22[2];
    uint32_t m_24;             // +0x24 [V]
    uint32_t m_28;             // +0x28 [V]
    uint8_t  m_2c;             // +0x2c [V]
    uint8_t  pad_2d[0x50 - 0x2d];
    uint64_t m_50[2];          // +0x50 [V] one 16-byte clear [I type]
    uint64_t m_60;             // +0x60 [V]
    uint8_t  pad_68[0x78 - 0x68];
};
Unk_ProfileEvent78* sub_0a85630(void* pRing);   // 0xa85630 (TU 1227): next record of a ring [I]

// Lock-guarded member at +0xd0 and +0x110 (0x40 bytes): its destructor takes the lock and clears
// +0x20..+0x2b [V 0xa81aac]; the static initialiser also writes +0x10, +0x30, +0x38 [V 0xa84787].
struct Unk_ProfileLockedBlock
{
    ~Unk_ProfileLockedBlock();               // inline, profile-mgr.cpp
    volatile int64_t m_lock;                 // +0x00 [V] spin lock (unk/memory.h idiom)
    uint8_t          pad_08[0x18];
    uint32_t         m_20;                   // +0x20 [V]
    uint32_t         m_24;                   // +0x24 [V]
    uint32_t         m_28;                   // +0x28 [V]
    uint8_t          pad_2c[0x40 - 0x2c];
};

class Unk_ProfileMgr
{
public:
    ~Unk_ProfileMgr();                       // 0xa81a50

    uint8_t                pad_000[0xd0];
    Unk_ProfileLockedBlock m_0d0;            // +0x0d0 [V]
    Unk_ProfileLockedBlock m_110;            // +0x110 [V]
    uint32_t               m_150;            // +0x150 [V 0xa82152] threads with a marker ring
    uint8_t                pad_154[4];
    Unk_ProfileMarkerRing* m_158[31];        // +0x158 [V 0xa82162 indexed by thread] [I count]
    uint8_t                pad_250[0x2f0 - 0x250];
    Unk_ProfileItemRange*  m_2f0;            // +0x2f0 [V 0xa82200]
    uint8_t                pad_2f8[0x3a8 - 0x2f8];
    void*                  m_3a8;            // +0x3a8 [V 0xa82240] sub_0a85630 ring
    uint8_t                pad_3b0[0x10];
    volatile int64_t       m_3c0;            // +0x3c0 [V 0xa8225e] spin lock of m_3a8
    uint8_t                pad_3c8[0x3ec - 0x3c8];
    bool                   m_3ec;            // +0x3ec [V] profiling enabled [I]
    uint8_t                pad_3ed[0x408 - 0x3ed];
    Unk_ProfileCategory    m_408[64];        // +0x408 [V] CPU categories by m_category
    uint32_t               m_a08;            // +0xa08 [V] CPU category count (highest index + 1)
    uint8_t                pad_a0c[4];
    Unk_ProfileCategory    m_a10[0x80];      // +0xa10 [V] GPU categories (kProfileGpuCategoryMaximum 0x80 [N])
    uint32_t               m_gpuCategories;  // +0x1610 [N 'm_gpuCategories < kProfileGpuCategoryMaximum']
    uint8_t                pad_1614[4];
    Unk_ProfileCategory    m_1618[0x80];     // +0x1618 [V 0xa8288a]
    uint32_t               m_2218;           // +0x2218 [V]
    uint8_t                pad_221c[4];
};

// Name -> id map at .bss 0x1773a30 (initialised by 0xa84740 [V 0xa84999]): hash table, lock, flag.
#include "unk/hashtable.h"
struct Unk_ProfileNameMap
{
    Unk_HashTable<uint64_t, uint32_t> m_table;   // +0x00 [V] buckets +0x00, numBuckets +0x3c
    uint8_t          pad_48[8];
    volatile int64_t m_lock;                     // +0x50 [V 0xa84661]
    uint8_t          pad_58[8];
    uint64_t         m_60;                       // +0x60 [V ctor]
    uint8_t          pad_68[8];
    bool             m_70;                       // +0x70 [V 0xa84656] map in use
};
extern Unk_ProfileNameMap g_1773a30;

// Built-in tables in .data.rel.ro (not reproduced: they hold game strings).
extern const Unk_ProfileCategory g_14ee090[41];  // CPU categories [V 0xa81b79: 0x3d8 bytes]
extern const char* const g_14ee470[3];           // error texts [V 0xa83bf8]
// Fallback entries returned for an index out of range [V 0xa82810, 0xa82840, 0xa82870].
extern Unk_ProfileCategory g_1525da8;
extern Unk_ProfileCategory g_1525dc0;
extern Unk_ProfileCategory g_1525dd8;

// TU 1228: built-in GPU categories (0x7f entries at relro 0x14ee490) [V 0xa85ae0, 0xa85af0].
uint32_t                   sub_0a85ae0(void);   // 0xa85ae0 returns 0x7f
const Unk_ProfileCategory* sub_0a85af0(void);   // 0xa85af0 returns the table

// TU 1223 functions (profile-mgr.cpp).  sub_0a82150 / sub_0a82810 / sub_0a82300 / sub_0a82930 are
// also declared locally in profile-cpu.cpp; see the notes there and in profile-mgr.cpp.
void*                      sub_0a81b60(void);
uint32_t                   sub_0a81c20(void* pProfiler);
void                       sub_0a81c30(void* pProfiler);
void                       sub_0a81d20(void* pProfiler, const Unk_ProfileCategory* category);
void                       sub_0a81d60(void* pProfiler, const Unk_ProfileCategory* categories, uint32_t count);
void                       AppendGpuCategory(void* pProfiler, const Unk_ProfileCategory* category);
void                       sub_0a81ec0(void* pProfiler, const Unk_ProfileCategory* categories, uint32_t count);
void                       sub_0a82130(void* pProfiler);
Unk_ProfileMarker*         sub_0a82150(void* pProfiler, uint8_t thread);
Unk_ProfileItem48*         sub_0a82200(void* pProfiler);
Unk_ProfileEvent78*        sub_0a82230(void* pProfiler);
int32_t                    sub_0a82300(void* pProfiler, const char* text);
uint32_t                   sub_0a827f0(void* pProfiler);
uint32_t                   sub_0a82800(void* pProfiler);
const Unk_ProfileCategory* sub_0a82810(void* pProfiler, int32_t id);
const Unk_ProfileCategory* sub_0a82840(void* pProfiler, int32_t id);
const Unk_ProfileCategory* sub_0a82870(void* pProfiler, int32_t id);
void                       sub_0a82930(void* p);
const char*                sub_0a83bf0(int32_t code);
uint32_t                   sub_0a84620(uint64_t key);
uint32_t                   sub_0a84640(Unk_ProfileNameMap* pMap, uint64_t key);
// ---- end o55-ndanim-16 ----

// TU 1224 (no path, after profile-mgr.cpp; not reconstructed): empty, tail-called by
// tu_1222.cpp's sub_0a81850 with its second argument (o55-weap-1).  Parameter type [I].
void sub_0a84c20(void* p);   // 0xa84c20

#endif // UNK_PROFILING_H
