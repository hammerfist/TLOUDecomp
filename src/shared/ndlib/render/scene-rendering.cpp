// shared/src/ndlib/render/scene-rendering.cpp (TU 1248, 0xab16e0..0xab8921, 36 functions).
// Reconstruction by render-23.  Path from the assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/scene-rendering.cpp'
// (unique-cpp-path-string).
//
// Per-frame scene work of the renderer:
//  * the five compute queues behind g_179faf8 (Initialize [N assert function] / release);
//  * the update jobs kicked by sub_0ab2170: SceneRenderingUpdateBgJob / ...ConstantsJob /
//    ...FgJob, DeformEntriesJob and CollectVertexStreamJob [N job-name records, 0xab8880];
//  * the foreground update steps ForegroundCalcInfluences / LodUpdate / BonesUpdate /
//    BoundingBoxUpdate / LightEnvUpdate [N assert function names], also inlined into the Fg job;
//  * the draw-list radix sort (sub_0ab3020), RenderDrawablesJob and the draw loop sub_0ab49a0;
//  * the cubemap pass of the backgrounds (sub_0ab4c80);
//  * two instantiations of the library std::sort over page-table iterators (deform entries by
//    key; cubemap references by distance).  INFERRED: the Dinkumware structure (_Sort with
//    _ISORT_MAX 32 and 1.5 log2 N divisions, _Unguarded_partition, _Median with the 40-element
//    ninther, _Adjust_heap, _Insertion_sort1); the control flow of every function was checked
//    against the image, the template names are placeholders.
//
// Names with image evidence: the job names above (job-name records), the Foreground* names
// (assert function names), Initialize (assert function name), m_numFgInstances (assert text).
// sub_0ab33a0 (the scene draw of one pass, 'Render' [N assert function name]) reconstructed by
// render-45; the name stays sub_0ab33a0 because the shared declaration and its callers use it.
// Not reconstructed: none.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, Unk_c6acc0_out, sub_0c6acc0, sub_0c6ad30
#include "unk/memory.h"
#include "unk/corelib-memory.h"   // operator new[] (size, context [, align]), operator new (size, context, align)
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/simd-vec.h"         // UnkV_RecipNR
#include "unk/foreground.h"       // Unk_FgInstance
#include "unk/ndlib-fx.h"         // g_17a1290, sub_0abd6e0, sub_0b309c0
#include "unk/ndlib-gui.h"        // sub_0b63030
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/render.h"
#include "../../corelib/job/job-system.h"   // sub_0c6a850, sub_0c6aa30, sub_0c6ab40, sub_0c6abd0, sub_0c6a740

#define SCENE_RENDERING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/scene-rendering.cpp"

// ---------------------------------------------------------------------------------------------
// File-local views.

// Foreground scene view: the instance count and the instance pointers that follow it.
// 'pFgSceneView->m_numFgInstances' [N assert text]; type name UNRESOLVED.
struct Unk_FgSceneView
{
    uint32_t        m_numFgInstances;   // +0x00 [N]
    uint8_t         pad_04[4];
    Unk_FgInstance* m_instances[1];     // +0x08 [V 0xab1b2a] (m_numFgInstances entries)
};

// Render frame data passed to sub_0ab2170 and DeformEntriesJob; only +0xf0 is read here.
struct Unk_SceneRenderSettings
{
    uint8_t pad_00[0x9f];
    bool    m_9f;          // +0x9f view 3 of sub_0ab33a0 becomes 1 [V 0xab345a]
    uint8_t pad_a0[6];
    bool    m_a6;          // +0xa6 skips the backgrounds [V 0xab228d]
    bool    m_a7;          // +0xa7 skips the foreground instances [V 0xab2364]
};
struct Unk_SceneRenderFrame
{
    uint8_t                  pad_00[0xf0];
    Unk_SceneRenderSettings* m_f0;   // +0xf0 [V 0xab2286]
};

// Object whose +0x610 / +0x618 floats are the UpdateTransform angle and height [V 0xab1d9b].
struct Unk_SceneJobOwner
{
    uint8_t pad_000[0x610];
    float   m_610;
    uint8_t pad_614[4];
    float   m_618;
};

// Parameters of the background / foreground update jobs, 0x40 bytes [V 0xab2612..0xab2810].
struct Unk_SceneJobParams
{
    Unk_SceneJobOwner* m_00;
    Unk_FgSceneView*   m_08;        // Fg job
    Unk_Background*    m_10;        // Bg / Constants jobs
    uint32_t           m_18;        // first index
    uint32_t           m_1c;        // end index
    Unk_Vec4f          m_20;        // position (copy of the caller's vector)
    Unk_JobHandle*     m_30;        // counter of the job (written by sub_0c6ad30)
    uint8_t            pad_38[8];
};

// Deform entry, 0x10 bytes: a sort key (low byte: kernel, bits 16..23: mode) and an object whose
// first virtual function runs the deformer [V 0xab5114, 0xab5179].  Type names UNRESOLVED.
class Unk_DeformObj
{
public:
    virtual void vf_00(void** ppCompute, Unk_SceneRenderFrame* pFrame);
};
struct Unk_DeformEntry
{
    uint32_t       m_key;
    uint8_t        pad_04[4];
    Unk_DeformObj* m_pObj;
};
// Page tables (corelib/containers/page-table.h, inlined): 16 pages of 0x800 elements.
struct Unk_DeformEntryTable
{
    uint32_t         m_allocCtx;
    uint8_t          pad_04[4];
    uint64_t         m_count;
    int32_t          m_pageCount[16];
    Unk_DeformEntry* m_pages[16];
};
struct Unk_SubMeshPtrTable
{
    uint32_t          m_allocCtx;
    uint8_t           pad_04[4];
    uint64_t          m_count;
    int32_t           m_pageCount[16];
    Unk_NgenSubMesh** m_pages[16];
};

// DeformEntriesJob parameters, 0x20 bytes [V 0xab2c21].
struct Unk_DeformJobParams
{
    Unk_DeformEntryTable* m_pTable;
    uint32_t              m_start;
    uint32_t              m_end;
    void**                m_ppCompute;
    Unk_SceneRenderFrame* m_pFrame;
};
// CollectVertexStreamJob parameters, 0x10 bytes [V 0xab2e47].
struct Unk_StreamJobParams
{
    Unk_SubMeshPtrTable* m_pTable;
    uint32_t             m_start;
    uint32_t             m_end;
};

// RenderDrawablesJob parameters [V 0xab327c..0xab32f7].
struct Unk_CbViewSrc { uint32_t m_00; uint8_t pad_04[4]; uint64_t m_08; uint32_t m_10; };
struct Unk_RenderDrawablesParams
{
    Unk_GfxContext*          m_pCtx;     // +0x00
    const Unk_DrawItem*      m_pItems;   // +0x08 sorted draw items
    void*                    m_10;       // +0x10 textures (drawable argument 6)
    const Unk_CbViewSrc*     m_18;       // +0x18 source of view 0
    const Unk_CbViewSrc*     m_20;       // +0x20 source of view 1
    const Unk_RenderViewCtx* m_28;       // +0x28
    uint32_t*                m_30;       // +0x30 counter
    uint32_t                 m_pass;     // +0x38
    uint32_t                 m_3c;
    uint32_t                 m_mode;     // +0x40
    uint32_t                 m_44;
    bool                     m_48;
    bool                     m_49;
    uint8_t                  pad_4a[2];
    int32_t                  m_start;    // +0x4c
    int32_t                  m_end;      // +0x50
};

// .data object passed as the first argument of sub_0ab49a0, which never reads it.
// UNRESOLVED: type and contents.
struct Unk_1525fb0 { uint8_t m_00; };
Unk_1525fb0 g_1525fb0;

// Read only by sub_0ab2170: when set, every update job is waited for right after its kick.
// UNRESOLVED: who sets it (no code writes it).
bool g_179fb90;

static void SceneRenderingUpdateFgJob(uint64_t arg);
static void SceneRenderingUpdateBgJob(uint64_t arg);
static void SceneRenderingUpdateConstantsJob(uint64_t arg);
static void DeformEntriesJob(uint64_t arg);
static void CollectVertexStreamJob(uint64_t arg);
static void RenderDrawablesJob(uint64_t arg);

// Functions of this TU used before their definition.
void ForegroundCalcInfluences(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd);
void ForegroundLodUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd);
void ForegroundBonesUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd);
void ForegroundBoundingBoxUpdate(void* pCtx, Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd);
void ForegroundLightEnvUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd);
static bool sub_0ab2ef0(const Unk_DeformEntry& a, const Unk_DeformEntry& b);
static bool sub_0ab5030(const Unk_CubemapRef& a, const Unk_CubemapRef& b);
void sub_0ab5090(Unk_DeformJobParams* p);
void sub_0ab49a0(Unk_1525fb0* self, Unk_GfxContext* pCtx, uint32_t pass, uint32_t a3, uint32_t mode,
                 uint32_t a5, bool b6, bool b7, const Unk_DrawItem* pItems, int32_t start, int32_t end,
                 void* pViews, void* pTextures, const Unk_RenderViewCtx* pView, volatile uint32_t* pCounter);

static Unk_JobNameRecord g_179fb00;
static Unk_JobNameRecord g_179fb18;
static Unk_JobNameRecord g_179fb30;
static Unk_JobNameRecord g_179fb48;
static Unk_JobNameRecord g_179fb60;
static Unk_JobNameRecord g_179fb78;

// ---------------------------------------------------------------------------------------------
// Inline helpers.

// Reader side of the background manager's word (+0x190): increment unless the writer bit is set
// [V 0xab22b0..0xab22e6].
static inline void Sr_ReadLock(volatile int64_t* p)
{
    for (;;) {
        const int64_t old = *p & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(p, old, old + 1) == old)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Sr_ReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, (int64_t)1);
}
static inline uint32_t Sr_NumBackgrounds(Unk_BackgroundMgr* pMgr)
{
    Sr_ReadLock(&pMgr->m_190);
    const uint32_t n = pMgr->m_numBackgrounds;
    Sr_ReadUnlock(&pMgr->m_190);
    return n;
}
static inline Unk_Background* Sr_GetBackground(Unk_BackgroundMgr* pMgr, uint64_t i)
{
    Sr_ReadLock(&pMgr->m_190);
    Unk_Background* pBg = pMgr->m_bgs[i];
    Sr_ReadUnlock(&pMgr->m_190);
    return pBg;
}

// ndjob::IsRenderFrameJob() (as background.cpp).
static inline bool Sr_IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}
// Position and rotation of a background: the render copy in a render-frame job.
struct Unk_SrLocator { Unk_Vec4f m_pos; Unk_Vec4f m_rot; };
static inline Unk_SrLocator Sr_GetLocator(const Unk_Background* pBg)
{
    const Unk_Vec4f* p = Sr_IsRenderFrameJob() ? &pBg->m_0b0 : &pBg->m_090;
    Unk_SrLocator loc;
    loc.m_pos = p[0];
    loc.m_rot = p[1];
    return loc;
}
static inline uint8_t Sr_FlagByte(const Unk_Background* pBg)
{
    const Unk_BgFlags* p = Sr_IsRenderFrameJob() ? &pBg->m_120 : &pBg->m_11c;
    return *(const uint8_t*)p;
}

// The mesh object embedded in a foreground instance [V 0xab1b33].
static inline Unk_NgenMesh* Sr_Mesh(Unk_FgInstance* pInst)
{
    return (Unk_NgenMesh*)(pInst->m_bytes + 0x1a0);
}

// Job descriptor with the entry, the argument and the counter in field_10[0]; field_38 keeps its
// low 4 bits and gets 0x20 [V 0xab2859..0xab2864].
static inline void Sr_FillArrayDesc(Unk_JobDesc* pDesc, void (*fn)(uint64_t), void* arg, Unk_JobHandle* pCounter)
{
    Unk_JobDesc d;
    d.field_00 = fn;
    d.field_08 = (uint64_t)arg;
    d.field_10[0] = 0;
    d.field_10[1] = 0;
    d.field_10[2] = 0;
    d.field_10[3] = 0;
    d.field_10[4] = 0;
    d.field_38 = 0;
    *pDesc = d;
    pDesc->field_10[0] = (uint64_t)pCounter;
    pDesc->field_38 = (pDesc->field_38 & 0xf) | 0x20;
}
static inline void Sr_KickOne(void (*fn)(uint64_t), Unk_SceneJobParams* pParams)
{
    Unk_JobDesc desc;
    desc.field_00 = fn;
    desc.field_08 = (uint64_t)pParams;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, &pParams->m_30, "", 0, "", 5, 0x3f);
    if (g_179fb90 && pParams->m_30)
        sub_0c6b160(pParams->m_30, 0, 0);
}

// ---------------------------------------------------------------------------------------------
// std::sort over page-table iterators (library template, inlined header code).
// The iterator is (table, 64-bit index); its difference is an int; an element is
// pages[i / kPageSize][i % kPageSize] with i the index truncated to int [V 0xab5406].

template <class Table, class T, int kPageSize>
struct Sr_PageIter
{
    typedef T Elem;
    Table*   m_pTable;
    uint64_t m_index;

    T& operator*() const
    {
        const int i = (int)m_index;
        return m_pTable->m_pages[i / kPageSize][i % kPageSize];
    }
    Sr_PageIter operator+(int64_t n) const { Sr_PageIter r = { m_pTable, m_index + n }; return r; }
    Sr_PageIter operator-(int64_t n) const { Sr_PageIter r = { m_pTable, m_index - n }; return r; }
    int operator-(const Sr_PageIter& o) const { return (int)(m_index - o.m_index); }
    Sr_PageIter& operator++() { ++m_index; return *this; }
    Sr_PageIter& operator--() { --m_index; return *this; }
    bool operator==(const Sr_PageIter& o) const { return m_index == o.m_index; }
    bool operator!=(const Sr_PageIter& o) const { return m_index != o.m_index; }
    bool operator<(const Sr_PageIter& o) const { return m_index < o.m_index; }
};

template <class It>
struct Sr_ItPair { It first; It second; };

template <class It>
static inline void Sr_IterSwap(It a, It b)
{
    typename It::Elem tmp = *a;
    *a = *b;
    *b = tmp;
}

template <class It, class Pr>
static inline void Sr_Med3(It first, It mid, It last, Pr pred)
{
    if (pred(*mid, *first))
        Sr_IterSwap(mid, first);
    if (pred(*last, *mid)) {
        Sr_IterSwap(last, mid);
        if (pred(*mid, *first))
            Sr_IterSwap(mid, first);
    }
}

// Out of line in the image (sub_0ab5e30 / sub_0ab78c0); noinline keeps that boundary.
template <class It, class Pr>
__attribute__((noinline)) void Sr_Median(It first, It mid, It last, Pr pred)
{
    if (40 < last - first) {
        const int step = (last - first + 1) / 8;
        Sr_Med3(first, first + step, first + 2 * step, pred);
        Sr_Med3(mid - step, mid, mid + step, pred);
        Sr_Med3(last - 2 * step, last - step, last, pred);
        Sr_Med3(first + step, mid, last - step, pred);
    } else {
        Sr_Med3(first, mid, last, pred);
    }
}

template <class It, class Pr>
__attribute__((noinline)) Sr_ItPair<It> Sr_UnguardedPartition(It first, It last, Pr pred)
{
    It mid = first + (last - first) / 2;
    Sr_Median(first, mid, last - 1, pred);
    It pfirst = mid;
    It plast = pfirst + 1;

    while (first < pfirst && !pred(*(pfirst - 1), *pfirst) && !pred(*pfirst, *(pfirst - 1)))
        --pfirst;
    while (plast < last && !pred(*plast, *pfirst) && !pred(*pfirst, *plast))
        ++plast;

    It gfirst = plast;
    It glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (pred(*pfirst, *gfirst))
                ;
            else if (pred(*gfirst, *pfirst))
                break;
            else {
                if (plast != gfirst)
                    Sr_IterSwap(plast, gfirst);
                ++plast;
            }
        }
        for (; first < glast; --glast) {
            if (pred(*(glast - 1), *pfirst))
                ;
            else if (pred(*pfirst, *(glast - 1)))
                break;
            else {
                --pfirst;
                if (pfirst != glast - 1)
                    Sr_IterSwap(pfirst, glast - 1);
            }
        }
        if (glast == first && gfirst == last) {
            Sr_ItPair<It> r = { pfirst, plast };
            return r;
        }
        if (glast == first) {
            if (plast != gfirst)
                Sr_IterSwap(pfirst, plast);
            ++plast;
            Sr_IterSwap(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst)
                Sr_IterSwap(glast, pfirst);
            --plast;
            Sr_IterSwap(pfirst, plast);
        } else {
            --glast;
            Sr_IterSwap(gfirst, glast);
            ++gfirst;
        }
    }
}

template <class It, class Pr>
__attribute__((noinline)) void Sr_AdjustHeap(It first, int64_t hole, int64_t bottom,
                                             typename It::Elem* pVal, Pr pred)
{
    const int64_t top = hole;
    int64_t idx = 2 * hole + 2;
    for (; idx < bottom; idx = 2 * idx + 2) {
        if (pred(*(first + idx), *(first + (idx - 1))))
            --idx;
        *(first + hole) = *(first + idx);
        hole = idx;
    }
    if (idx == bottom) {
        *(first + hole) = *(first + (bottom - 1));
        hole = bottom - 1;
    }
    // _Push_heap (inlined).
    for (idx = (hole - 1) / 2; top < hole && pred(*(first + idx), *pVal); idx = (hole - 1) / 2) {
        *(first + hole) = *(first + idx);
        hole = idx;
    }
    *(first + hole) = *pVal;
}

// The fourth argument is the library's null value-type pointer; it is never read.
template <class It, class Pr>
__attribute__((noinline)) void Sr_InsertionSort(It first, It last, Pr pred, typename It::Elem*)
{
    if (first != last) {
        for (It next = first; ++next != last;) {
            It next1 = next;
            typename It::Elem val = *next;
            if (pred(val, *first)) {
                // _Move_backward(first, next, ++next1)
                ++next1;
                for (It src = next; src != first;) {
                    --src;
                    --next1;
                    *next1 = *src;
                }
                *first = val;
            } else {
                for (It first1 = next1; pred(val, *--first1); next1 = first1)
                    *next1 = *first1;
                *next1 = val;
            }
        }
    }
}

template <class It, class Pr>
__attribute__((noinline)) void Sr_Sort(It first, It last, int ideal, Pr pred)
{
    int count;
    for (; 32 < (count = last - first) && 0 < ideal;) {
        Sr_ItPair<It> mid = Sr_UnguardedPartition(first, last, pred);
        ideal /= 2, ideal += ideal / 2;
        if (mid.first - first < last - mid.second) {
            Sr_Sort(first, mid.first, ideal, pred);
            first = mid.second;
        } else {
            Sr_Sort(mid.second, last, ideal, pred);
            last = mid.first;
        }
    }
    if (32 < count) {
        // make_heap (inlined)
        const int64_t bottom = last - first;
        for (int64_t hole = bottom / 2; 0 < hole;) {
            --hole;
            typename It::Elem val = *(first + hole);
            Sr_AdjustHeap(first, hole, bottom, &val, pred);
        }
        // sort_heap (inlined)
        for (; 1 < last - first; --last) {
            typename It::Elem val = *(last - 1);
            *(last - 1) = *first;
            Sr_AdjustHeap(first, (int64_t)0, (int64_t)((last - 1) - first), &val, pred);
        }
    } else if (1 < count) {
        Sr_InsertionSort(first, last, pred, (typename It::Elem*)NULL);
    }
}

// std::sort(first, last, pred) inlined at the call sites: ideal = last - first.
template <class It, class Pr>
static inline void Sr_StdSort(It first, It last, Pr pred)
{
    Sr_Sort(first, last, last - first, pred);
}

typedef Sr_PageIter<Unk_DeformEntryTable, Unk_DeformEntry, 0x800> Sr_DeformIter;
typedef Sr_PageIter<Unk_CubemapRefTable, Unk_CubemapRef, 0x100> Sr_CubemapIter;
static inline Sr_DeformIter Sr_Iter(Unk_DeformEntryTable* t, uint64_t i)
{
    Sr_DeformIter it;
    it.m_pTable = t;
    it.m_index = i;
    return it;
}
static inline Sr_CubemapIter Sr_Iter(Unk_CubemapRefTable* t, uint64_t i)
{
    Sr_CubemapIter it;
    it.m_pTable = t;
    it.m_index = i;
    return it;
}

typedef bool (*Sr_DeformPred)(const Unk_DeformEntry&, const Unk_DeformEntry&);
typedef bool (*Sr_CubemapPred)(const Unk_CubemapRef&, const Unk_CubemapRef&);

// ---------------------------------------------------------------------------------------------

// @func 0x00ab16e0 sym=_ZL11sub_0ab16e0PcmPKcz
// @func 0x00ab17a0 sym=_ZL11sub_0ab17a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab16e0, sub_0ab17a0)

// @func 0x00ab18c0
// Initialize [N assert function]: five compute queues (8 bytes each, context 0x2f, alignment
// 0x10), each created with a 0x2000-byte ring and mapped on pipe i, queue 1 [V 0xab1991].
void sub_0ab18c0(Unk_179faf8* p)
{
    Unk_AllocContext ctx = { 0x2f };
    void** ppQueues = (void**)operator new[](0x28, &ctx, 0x10);
    memset(ppQueues, 0, 0x28);
    p->m_00 = (uint64_t)ppQueues;
    RECON_ASSERT(ppQueues, "m_pComputeQueues", SCENE_RENDERING_FILE, "Initialize", 0x2e);
    for (uint64_t i = 0; i < 5; i++) {
        bool ok = sub_0b2d280((void**)p->m_00 + i, 0x2000);
        RECON_ASSERT(ok, "ok", SCENE_RENDERING_FILE, "Initialize", 0x34);
        ok = g_1a53a70.MapComputeQueue((Unk_ComputeQueue*)((void**)p->m_00 + i), (int32_t)i, 1, 0xffffffff);
        RECON_ASSERT(ok, "ok", SCENE_RENDERING_FILE, "Initialize", 0x36);
    }
}
// @func 0x00ab1a00
// Unmaps and releases the five compute queues, then deletes the array.
void sub_0ab1a00(Unk_179faf8* p)
{
    for (int i = 0; i < 5; i++) {
        g_1a53a70.UnmapComputeQueue((Unk_ComputeQueue*)((void**)p->m_00 + i));
        sub_0b2d450((void**)p->m_00 + i);
    }
    if ((void*)p->m_00)
        operator delete((void*)p->m_00);
    p->m_00 = 0;
}

// @func 0x00ab1ab0
// Job entry: the five foreground update steps for instances [m_18, m_1c) of the Fg scene view
// (the out-of-line steps below, inlined; the bounding-box step gets no context).  Nothing when
// g_1a75a11 is set; the LOD step only with g_1a7b050.
void SceneRenderingUpdateFgJob(uint64_t arg)
{
    const Unk_SceneJobParams* p = (const Unk_SceneJobParams*)arg;
    if (g_1a75a11)
        return;
    ForegroundCalcInfluences(p->m_08, p->m_18, p->m_1c);
    if (g_1a7b050)
        ForegroundLodUpdate(p->m_08, p->m_18, p->m_1c);
    ForegroundBonesUpdate(p->m_08, p->m_18, p->m_1c);
    ForegroundBoundingBoxUpdate(NULL, p->m_08, p->m_18, p->m_1c);
    ForegroundLightEnvUpdate(p->m_08, p->m_18, p->m_1c);
}

// @func 0x00ab1d90
// Job entry: UpdateTransform of one background with the owner's angle (+0x610) and height
// (+0x618).
void SceneRenderingUpdateBgJob(uint64_t arg)
{
    Unk_SceneJobParams* p = (Unk_SceneJobParams*)arg;
    UpdateTransform(p->m_10, &p->m_20, p->m_00->m_610, p->m_00->m_618);
}

// @func 0x00ab1dc0
// Job entry: sub_0a9c740 on the background for mesh instances [m_18, m_1c).
void SceneRenderingUpdateConstantsJob(uint64_t arg)
{
    const Unk_SceneJobParams* p = (const Unk_SceneJobParams*)arg;
    sub_0a9c740(p->m_10, p->m_18, p->m_1c);
}

// iStart is unsigned: the 'iStart >= 0' half of the assert compiles away [V 0xab1df4].
#define SR_ASSERT_RANGE(func, line)                                                              \
    RECON_ASSERT(iEnd <= pFgSceneView->m_numFgInstances,                                         \
                 "iStart >= 0 && iEnd <= pFgSceneView->m_numFgInstances", SCENE_RENDERING_FILE,  \
                 func, line)

// @func 0x00ab1de0
// ForegroundCalcInfluences [N assert function]: sub_0b77ae0 on each instance's mesh.
void ForegroundCalcInfluences(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd)
{
    SR_ASSERT_RANGE("ForegroundCalcInfluences", 0x74);
    for (uint32_t i = iStart; i < iEnd; i++)
        sub_0b77ae0(Sr_Mesh(pFgSceneView->m_instances[i]));
}

// @func 0x00ab1e70
// ForegroundLodUpdate [N assert function].
void ForegroundLodUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd)
{
    SR_ASSERT_RANGE("ForegroundLodUpdate", 0x80);
    for (uint32_t i = iStart; i < iEnd; i++)
        sub_0b77f40(Sr_Mesh(pFgSceneView->m_instances[i]));
}

// @func 0x00ab1f00
// ForegroundBonesUpdate [N assert function].
void ForegroundBonesUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd)
{
    SR_ASSERT_RANGE("ForegroundBonesUpdate", 0x8c);
    for (uint32_t i = iStart; i < iEnd; i++) {
        Unk_NgenMesh* pMesh = Sr_Mesh(pFgSceneView->m_instances[i]);
        sub_0b77d30(pMesh);
        sub_0b77d60(pMesh);
    }
}

// @func 0x00ab1f90
// ForegroundBoundingBoxUpdate [N assert function]; skipped when g_1a75a12 is set.
// UNRESOLVED: the image passes pCtx to sub_0b77ff0 as a second argument (rsi), which that
// function never reads; its declaration (mesh.cpp) has one parameter.
void ForegroundBoundingBoxUpdate(void* pCtx, Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd)
{
    (void)pCtx;
    SR_ASSERT_RANGE("ForegroundBoundingBoxUpdate", 0x99);
    if (g_1a75a12)
        return;
    for (uint32_t i = iStart; i < iEnd; i++)
        sub_0b77ff0(Sr_Mesh(pFgSceneView->m_instances[i]));
}

// Argument block of sub_0b63030 built by the light-env step: the instance's +0x2a0 word, the
// rest zero (0x38 bytes cleared) [V 0xab20b1..0xab20d4].  Roles UNRESOLVED.
struct Unk_SrLightEnvArgs
{
    uint64_t m_00;
    uint8_t  m_08[0x30];
};

// @func 0x00ab2030
// ForegroundLightEnvUpdate [N assert function]: sub_0b63030 on the instance's +0x390 block.
void ForegroundLightEnvUpdate(Unk_FgSceneView* pFgSceneView, uint32_t iStart, uint32_t iEnd)
{
    SR_ASSERT_RANGE("ForegroundLightEnvUpdate", 0xaa);
    for (uint32_t i = iStart; i < iEnd; i++) {
        Unk_FgInstance* pInst = pFgSceneView->m_instances[i];
        Unk_SrLightEnvArgs args;
        memset(&args, 0, sizeof(args));
        args.m_00 = *(const uint64_t*)(pInst->m_bytes + 0x2a0);
        sub_0b63030(pInst->m_bytes + 0x390, NULL, NULL, &args, false);
    }
}

// @func 0x00ab2100
// Job entry: tail call of sub_0ab5090.
void DeformEntriesJob(uint64_t arg)
{
    sub_0ab5090((Unk_DeformJobParams*)arg);
}

// @func 0x00ab2110
// Job entry: sub_0b74520 on sub-meshes [m_start, m_end) of the page table.
void CollectVertexStreamJob(uint64_t arg)
{
    const Unk_StreamJobParams* p = (const Unk_StreamJobParams*)arg;
    for (int64_t i = (int32_t)p->m_start; (uint32_t)i < p->m_end; i++) {
        const int j = (int)i;
        sub_0b74520(p->m_pTable->m_pages[j / 0x800][j % 0x800]);
    }
}

// @func 0x00ab2170
// Per-frame scene update.  Collects the backgrounds' mesh instances, sub-meshes and deform
// entries (sub_0a9c7e0, unless the settings' +0xa6 is set) and the foreground instances' ones
// (sub_0b776c0, unless +0xa7), sorts the deform entries by key, then:
//  * per background with instances: one SceneRenderingUpdateBgJob, then a job array of
//    SceneRenderingUpdateConstantsJob over batches of 32 instances, counted by a per-background
//    counter;
//  * SceneRenderingUpdateFgJob over batches of 32 foreground instances (the job count uses the
//    global settings g_1526120 +0xa7, the kick loop pFrame's);
//  * waits for all of them, then DeformEntriesJob over batches of 32 deform entries (one
//    'Deform Entities' compute context each, enqueued on compute queue b % 5 afterwards) and
//    CollectVertexStreamJob over batches of 32 sub-meshes, waiting for each array.
// The page tables, counters and parameter blocks are frame memory (context 0x34) and are not
// freed here.
void sub_0ab2170(Unk_179faf8* p, Unk_FgSceneView* pFgSceneView, Unk_BackgroundMgr* pMgr,
                 const Unk_Vec4f* pPos, Unk_SceneRenderFrame* pFrame, void* pJobOwner)
{
    Unk_NgenMeshPageTable meshes;
    Unk_SubMeshPtrTable   subMeshes;
    Unk_DeformEntryTable  deforms;
    meshes.m_allocCtx = 0x34;
    subMeshes.m_allocCtx = 0x34;
    deforms.m_allocCtx = 0x34;
    memset(&meshes.m_count, 0, sizeof(meshes) - offsetof(Unk_NgenMeshPageTable, m_count));
    memset(&subMeshes.m_count, 0, sizeof(subMeshes) - offsetof(Unk_SubMeshPtrTable, m_count));
    memset(&deforms.m_count, 0, sizeof(deforms) - offsetof(Unk_DeformEntryTable, m_count));

    if (!pFrame->m_f0->m_a6) {
        const uint32_t n = Sr_NumBackgrounds(pMgr);
        for (uint64_t i = 0; (int32_t)n > 0 && (uint32_t)i != n; i++) {
            Unk_Background* pBg = Sr_GetBackground(pMgr, i);
            if (sub_0a9b980(pBg) > 0)
                sub_0a9c7e0(pBg, &meshes, &subMeshes, &deforms);
        }
    }
    if (!pFrame->m_f0->m_a7 && pFgSceneView->m_numFgInstances != 0) {
        for (uint32_t i = 0; i < pFgSceneView->m_numFgInstances; i++)
            sub_0b776c0(Sr_Mesh(pFgSceneView->m_instances[i]), &subMeshes, &deforms);
    }
    Sr_StdSort(Sr_Iter(&deforms, 0), Sr_Iter(&deforms, deforms.m_count), (Sr_DeformPred)sub_0ab2ef0);

    uint32_t numJobs = 0;
    if (pFgSceneView && !g_1526120[0xa7])
        numJobs = (pFgSceneView->m_numFgInstances + 0x1f) >> 5;

    const uint32_t numBgs = Sr_NumBackgrounds(pMgr);
    uint32_t numKicked = 0;
    Unk_JobHandle** ppBgCounters = NULL;
    if (!pFrame->m_f0->m_a6 && (int32_t)numBgs > 0) {
        Unk_AllocContext ctx = { 0x34 };
        ppBgCounters = new (&ctx) Unk_JobHandle*[(int32_t)numBgs];
        for (uint64_t i = 0; (uint32_t)i != numBgs; i++) {
            ppBgCounters[i] = NULL;
            const int32_t c = sub_0a9b980(Sr_GetBackground(pMgr, i));
            if (c > 0)
                numJobs += (((uint32_t)c + 0x1f) >> 5) + 1;
        }
    }
    Unk_AllocContext ctxParams = { 0x34 };
    Unk_SceneJobParams* pParams = new (&ctxParams) Unk_SceneJobParams[numJobs];

    if (!pFrame->m_f0->m_a6 && (int32_t)numBgs > 0) {
        numKicked = 0;
        for (uint64_t i = 0; (uint32_t)i != numBgs; i++) {
            Unk_Background* pBg = Sr_GetBackground(pMgr, i);
            if (sub_0a9b980(pBg) <= 0)
                continue;
            Unk_SceneJobParams* pBgParams = &pParams[numKicked];
            pBgParams->m_10 = pBg;
            pBgParams->m_08 = NULL;
            pBgParams->m_00 = (Unk_SceneJobOwner*)pJobOwner;
            pBgParams->m_18 = 0;
            pBgParams->m_1c = 0;
            pBgParams->m_20 = *pPos;
            Sr_KickOne(SceneRenderingUpdateBgJob, pBgParams);

            const uint32_t count = (uint32_t)sub_0a9b980(pBg);
            const uint32_t numBatches = (count + 0x1f) >> 5;
            ppBgCounters[i] = sub_0c6a5e0("", 0, "", numBatches);
            Unk_JobArray* pArray = sub_0c6a850(numBatches, (U64)pBgParams->m_30, 0, 0, 5, 0x3f);
            Unk_JobDesc descs[numBatches];
            uint32_t slot = numKicked + 1;
            uint64_t start = 0;
            for (uint32_t b = 0; b < numBatches; b++) {
                const uint64_t next = start + 0x20;
                const uint32_t end = next < (uint64_t)count ? (uint32_t)next : count;
                Unk_SceneJobParams* q = &pParams[slot++];
                q->m_10 = pBg;
                q->m_08 = NULL;
                q->m_00 = (Unk_SceneJobOwner*)pJobOwner;
                q->m_18 = (uint32_t)start;
                q->m_1c = end;
                q->m_20 = *pPos;
                q->m_30 = NULL;
                Sr_FillArrayDesc(&descs[b], SceneRenderingUpdateConstantsJob, q, ppBgCounters[i]);
                start = next;
            }
            numKicked += 1 + numBatches;
            sub_0c6abd0(pArray, descs, numBatches);
            sub_0c6ab40(pArray);
        }
    }

    if (pFgSceneView && !pFrame->m_f0->m_a7 && pFgSceneView->m_numFgInstances != 0) {
        uint32_t start = 0;
        do {
            Unk_SceneJobParams* q = &pParams[numKicked];
            q->m_10 = NULL;
            q->m_08 = pFgSceneView;
            q->m_00 = (Unk_SceneJobOwner*)pJobOwner;
            q->m_18 = start;
            start += 0x20;
            q->m_1c = start < pFgSceneView->m_numFgInstances ? start : pFgSceneView->m_numFgInstances;
            q->m_20 = *pPos;
            Sr_KickOne(SceneRenderingUpdateFgJob, q);
            numKicked++;
        } while (start < pFgSceneView->m_numFgInstances);
    }

    for (uint32_t k = 0; k < numKicked; k++) {
        if (!g_179fb90 && pParams[k].m_30)
            sub_0c6b160(pParams[k].m_30, 0, 0);
    }
    if (ppBgCounters) {
        for (uint32_t i = 0; i < numBgs; i++) {
            if (ppBgCounters[i])
                sub_0c6b090(ppBgCounters[i], 0, 0);
        }
    }
    for (uint32_t k = 0; k < numKicked; k++) {
        if (pParams[k].m_30)
            sub_0c6a740(pParams[k].m_30);
    }

    const int32_t numDeforms = (int32_t)deforms.m_count;
    if (numDeforms > 0) {
        const int64_t numBatches = (numDeforms + 0x1f) / 0x20;
        Unk_JobHandle* pCounter = sub_0c6a5e0("", 0, "", numBatches);
        Unk_JobDesc descs[numBatches];
        Unk_AllocContext ctx = { 0x34 };
        Unk_DeformJobParams* pDp = new (&ctx) Unk_DeformJobParams[numBatches];
        Unk_JobArray* pArray = sub_0c6aa30(numBatches, 5, 0x3f);
        int64_t start = 0;
        for (int64_t b = 0; b < numBatches; b++) {
            const int64_t next = start + 0x20;
            const uint32_t end = next < numDeforms ? (uint32_t)next : (uint32_t)numDeforms;
            Unk_AllocContext ctxCompute = { 0x32 };
            void** ppCompute = (void**)operator new(0x10, &ctxCompute, 0x10);
            sub_0b2bc30(ppCompute, "Deform Entities");
            sub_0b2bc50(ppCompute, 1, 0x4000);
            pDp[b].m_pTable = &deforms;
            pDp[b].m_start = (uint32_t)start;
            pDp[b].m_end = end;
            pDp[b].m_ppCompute = ppCompute;
            pDp[b].m_pFrame = pFrame;
            Sr_FillArrayDesc(&descs[b], DeformEntriesJob, &pDp[b], pCounter);
            start = next;
        }
        sub_0c6abd0(pArray, descs, numBatches);
        sub_0c6ab40(pArray);
        sub_0c6b090(pCounter, 0, 0);
        void** ppQueues = (void**)p->m_00;
        for (int64_t b = 0; b < numBatches; b++)
            sub_0b3d630(pDp[b].m_ppCompute, &ppQueues[(int32_t)b % 5]);
    }

    const int32_t numSubMeshes = (int32_t)subMeshes.m_count;
    if (numSubMeshes > 0) {
        const int64_t numBatches = (numSubMeshes + 0x1f) / 0x20;
        Unk_JobHandle* pCounter = sub_0c6a5e0("", 0, "", numBatches);
        Unk_JobDesc descs[numBatches];
        Unk_AllocContext ctx = { 0x34 };
        Unk_StreamJobParams* pSp = new (&ctx) Unk_StreamJobParams[numBatches];
        Unk_JobArray* pArray = sub_0c6aa30(numBatches, 5, 0x3f);
        int64_t start = 0;
        for (int64_t b = 0; b < numBatches; b++) {
            const int64_t next = start + 0x20;
            pSp[b].m_pTable = &subMeshes;
            pSp[b].m_start = (uint32_t)start;
            pSp[b].m_end = next < numSubMeshes ? (uint32_t)next : (uint32_t)numSubMeshes;
            Sr_FillArrayDesc(&descs[b], CollectVertexStreamJob, &pSp[b], pCounter);
            start = next;
        }
        sub_0c6abd0(pArray, descs, numBatches);
        sub_0c6ab40(pArray);
        sub_0c6b090(pCounter, 0, 0);
    }
}

// @func 0x00ab2ef0
// std::sort predicate of the deform entries: by key (unsigned).
bool sub_0ab2ef0(const Unk_DeformEntry& a, const Unk_DeformEntry& b)
{
    return a.m_key < b.m_key;
}

// @func 0x00ab2f00
// LUT range of a LUT name id: scale 1 / (max - min) and bias -min * scale from the entry's
// parsed bounds (reciprocal with one Newton step), w 0, and the LUT view.  Name id 0 or a LUT
// that is not loaded: zero scale and bias and the manager's default view.
void sub_0ab2f00(Unk_LutScaleBias* pOut, uint32_t nameId)
{
    if (nameId) {
        Unk_LutData* pData = sub_0b20310(g_1961b70, nameId);
        if (pData) {
            const Unk_LutEntry* pEntry =
                (const Unk_LutEntry*)((const uint8_t*)pData - offsetof(Unk_LutEntry, m_data));
            const __m128 mn = _mm_loadu_ps(pEntry->m_boundsMin);
            const __m128 d = _mm_sub_ps(_mm_loadu_ps(pEntry->m_boundsMax), mn);
            const __m128 rx = UnkV_RecipNR(UnkV_Splat0(d));
            const __m128 ry = UnkV_RecipNR(UnkV_Splat1(d));
            const __m128 rz = UnkV_RecipNR(UnkV_Splat2(d));
            const __m128 zero = _mm_setzero_ps();
            UnkR_Store(pOut->m_scale, _mm_unpackhi_ps(_mm_unpackhi_ps(rx, rz), _mm_insert_ps(mn, ry, 0xeb)));
            const __m128 bx = _mm_mul_ps(_mm_sub_ps(zero, UnkV_Splat0(mn)), rx);
            const __m128 by = _mm_mul_ps(_mm_sub_ps(zero, UnkV_Splat1(mn)), ry);
            const __m128 bz = _mm_mul_ps(_mm_sub_ps(zero, UnkV_Splat2(mn)), rz);
            const __m128 bxz = _mm_unpackhi_ps(bx, bz);
            UnkR_Store(pOut->m_bias, _mm_unpackhi_ps(bxz, _mm_insert_ps(bxz, by, 0xeb)));
            pOut->m_view = pData->m_view;
            return;
        }
    }
    memset(&pOut->m_scale, 0, 0x20);
    pOut->m_view = g_1961b70->m_defaultView;
}

// @func 0x00ab3020
// Radix sort of the draw items by the low 48 bits of the key, 8 bits per pass, 6 passes:
// copies the page table into a temporary array, then ping-pongs between it and *ppOut
// (both new[], context 0x34, alignment 0x10; neither is freed here).  *pCount = item count.
void sub_0ab3020(Unk_DrawItem** ppOut, uint64_t* pCount, const Unk_DrawItemTable* pTable)
{
    *pCount = (int64_t)(int32_t)pTable->m_count;
    if ((int32_t)*pCount == 0)
        return;
    Unk_AllocContext ctx = { 0x34 };
    *ppOut = new (&ctx, 0x10) Unk_DrawItem[*pCount];
    Unk_AllocContext ctx2 = { 0x34 };
    Unk_DrawItem* pSrc = new (&ctx2, 0x10) Unk_DrawItem[*pCount];
    uint64_t n = 0;
    for (uint64_t i = 0; i < *pCount; i++) {
        const int j = (int)i;
        pSrc[i] = pTable->m_pages[j / 0x400][j % 0x400];
        n = *pCount;
    }
    for (uint64_t pass = 0;; pass++) {
        uint32_t hist[0x100];
        memset(hist, 0, sizeof(hist));
        const uint32_t shift = (uint32_t)pass * 8;
        for (uint64_t i = 0; i < n; i++)
            hist[(uint8_t)((pSrc[i].m_key & 0xffffffffffffULL) >> shift)]++;
        uint32_t sum = 0;
        for (int k = 0; k < 0x100; k++) {
            const uint32_t c = hist[k];
            hist[k] = sum;
            sum += c;
        }
        n = 0;
        for (uint64_t i = 0; i < *pCount; i++) {
            const uint32_t k = (uint8_t)((pSrc[i].m_key & 0xffffffffffffULL) >> shift);
            (*ppOut)[hist[k]++] = pSrc[i];
            n = *pCount;
        }
        if (pass == 5)
            break;
        Unk_DrawItem* pTmp = *ppOut;
        *ppOut = pSrc;
        pSrc = pTmp;
    }
}

// @func 0x00ab3260
// Job entry: draws items [m_start, m_end) of the sorted list between Begin / End of command
// buffer 0, with eight constant-buffer views of which 0 and 1 are copied from the parameters.
void RenderDrawablesJob(uint64_t arg)
{
    const Unk_RenderDrawablesParams* p = (const Unk_RenderDrawablesParams*)arg;
    Unk_GfxContext* pCtx = p->m_pCtx;
    sub_0b2b930(pCtx, 0);
    Unk_CbViewSrc views[8];
    sub_0b63b20((Unk_CBufferBindList*)views);
    uint32_t c = 0;
    if (p->m_18) {
        views[0].m_10 = p->m_18->m_10;
        views[0].m_08 = p->m_18->m_08;
        c = p->m_18->m_00;
    }
    views[0].m_00 = c;
    c = 0;
    if (p->m_20) {
        views[1].m_10 = p->m_20->m_10;
        views[1].m_08 = p->m_20->m_08;
        c = p->m_20->m_00;
    }
    views[1].m_00 = c;
    sub_0ab49a0(&g_1525fb0, p->m_pCtx, p->m_pass, p->m_3c, p->m_mode, p->m_44, p->m_48, p->m_49, p->m_pItems,
                p->m_start, p->m_end, views, p->m_10, p->m_28, p->m_30);
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, NULL);
}

// Drawable of a draw item: slot 0 draws it [V 0xab4bc3].  Class name UNRESOLVED (one
// implementation: Unk_InstancedSubMeshDrawable::Render).
class Unk_SrDrawable
{
public:
    virtual void vf_00(Unk_GfxContext* pCtx, uint32_t pass, uint32_t tech, void* pViews, void* pTextures);
};

// ---- render-45: sub_0ab33a0 ------------------------------------------------------------------

// Entry of the per-background array (caller's argument 15, stride 0x30): flag word and the
// eighth AddDrawables argument [V 0xab35c1..0xab35c6].  Type name UNRESOLVED.
struct Unk_SrBgDrawEntry
{
    uint8_t  pad_00[0xc];
    uint32_t m_0c;          // bit 1: draw this background
    uint8_t  pad_10[0x10];
    void*    m_20;
    uint8_t  pad_28[8];
};
// Deferred job collected by AddDrawables in the job table; slot 2 runs it with (context, the
// caller's argument 6, 1) [V 0xab40e6].  The one known implementation (0xb54320) ignores the
// third argument.  Class name UNRESOLVED.
class Unk_SrDeferredJob
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10(Unk_GfxContext* pCtx, void* a, uint32_t b);
};
// Draw items of one stage (key bits 36..47), 12 bytes [V 0xab4193..0xab421f].
struct Unk_SrStageRange
{
    int32_t  m_begin;
    int32_t  m_end;
    uint32_t m_flags;   // OR of the key bits 48..57 of the stage's items
};

// Draw state for the added items (operator new, frame context 0x34, 0x38 bytes); m_01 / m_02
// take 0xff or 0x10, so they are written as bytes [V 0xab3685..0xab36ea].
static inline Unk_NgenDrawState* Sr_NewDrawState(uint8_t m00, uint8_t m01, uint8_t m03, uint32_t sides,
                                                 uint32_t m10, uint8_t m24, uint8_t m25, uint8_t m26)
{
    Unk_AllocContext ctx = { 0x34 };
    Unk_NgenDrawState* p = (Unk_NgenDrawState*)sub_0c81190(0x38, &ctx);
    p->m_00 = m00;
    ((uint8_t*)p)[1] = m01;
    ((uint8_t*)p)[2] = m01;
    p->m_03 = m03;
    p->m_04[0] = 1;
    p->m_04[1] = 1;
    p->m_04[2] = sides;
    p->m_04[3] = m10;
    p->m_04[4] = 1;
    p->m_04[5] = 1;
    p->m_04[6] = sides;
    p->m_04[7] = m10;
    p->m_24 = m24;
    p->m_25 = m25;
    p->m_26 = m26;
    p->m_27 = 0;
    p->m_2c = false;
    p->m_34 = 0;
    p->m_36 = 0;
    return p;
}

// @func 0x00ab33a0
// The scene draw of one pass ('Render' [N assert function name]; this is never read):
//  1. backgrounds (unless settings +0xa6): AddDrawables for each background of the manager s3
//     (with s9, only entries whose +0x0c has bit 1), with a new draw state each;
//  2. foreground instances (pass 0x16 and settings +0xa7 excepted): sub_0b79a20 for every mesh of
//     the list s2 drawn in the view (sub_0b799c0), skipping instance flag 0x40 for views 3, 0xa,
//     0xc, 0xe and, for pass 7 / view 0 and pass 0x10 / view 5 when s14 bit 0, flag 0x800;
//  3. the rain manager (sub_0c145c0) and the particles (sub_08cd4e0) add theirs;
//  4. the deferred jobs gathered in the job table run on pCtx2 between sub_0b308e0 / sub_0b308f0;
//  5. the items are radix sorted (sub_0ab3020) and split into 10 stages by key bits 36..47;
//  6. with s11, s12, s13 and settings g_181a770 +0x31: one RenderDrawablesJob per 32 items of a
//     stage, each with its own command context (sub_0b4ab00, index s10 + job), recorded in s11
//     (count), s12 (contexts) and s13 (counters); otherwise sub_0ab49a0 per stage on pCtx.
// pass 0 with sub_0b28670() allocates a zeroed counter for the draw calls.  The view 3 becomes 1
// when the frame's settings +0x9f is set.  For pass 0x17, g_181a770 +0x14a is 0 while the
// backgrounds are added and 1 afterwards.  Nothing allocated here is freed (frame memory).
// Parameter roles [I]; s0..s14 keep the shared declaration's names.
void sub_0ab33a0(Unk_179faf8* p, Unk_GfxContext* pCtx, void* a, uint32_t b, uint32_t c,
                 const Unk_RenderCamera* pCam, void* s0, void* s1, void* s2, void* s3, void* s4,
                 void* s5, void* s6, void* s7, void* s8, void* s9, uint32_t s10, void* s11,
                 void* s12, void* s13, uint32_t s14)
{
    (void)p;
    Unk_GfxContext* const pCtx2 = (Unk_GfxContext*)a;
    const uint32_t pass = b;
    uint32_t view = c;
    Unk_FgSceneView* const pFg = (Unk_FgSceneView*)s2;
    Unk_BackgroundMgr* const pMgr = (Unk_BackgroundMgr*)s3;
    Unk_SceneRenderFrame* const pFrame = (Unk_SceneRenderFrame*)s4;
    const Unk_CbViewSrc* const pView0 = (const Unk_CbViewSrc*)s5;
    const Unk_CbViewSrc* const pView1 = (const Unk_CbViewSrc*)s6;
    const Unk_SrBgDrawEntry* const pBgEntries = (const Unk_SrBgDrawEntry*)s9;

    Unk_DrawItemTable items;
    Unk_MeshInstJobTable jobs;
    jobs.m_allocCtx = 0x34;
    items.m_allocCtx = 0x34;
    memset(&jobs.m_count, 0, sizeof(jobs) - offsetof(Unk_MeshInstJobTable, m_count));
    memset(&items.m_count, 0, sizeof(items) - offsetof(Unk_DrawItemTable, m_count));
    if (view == 3 && pFrame->m_f0->m_9f)
        view = 1;
    if (pass == 0x17)
        g_181a770[0x14a] = 0;

    if (!pFrame->m_f0->m_a6) {
        const int32_t numBgs = (int32_t)Sr_NumBackgrounds(pMgr);
        if (numBgs > 0) {
            const bool isA = pass == 0x17 || (pass | 0x10) == 0x16;
            const bool notE = pass != 0xe;
            const bool isB = (pass | 2) == 2 || pass == 0x18;
            const uint32_t m10 = isB ? 7 : 0;
            const uint32_t sides = (uint32_t)isB + 1;
            for (int32_t i = 0; i < numBgs; i++) {
                Unk_Background* pBg = Sr_GetBackground(pMgr, i);
                const bool renderJob = Sr_IsRenderFrameJob();
                if (pBgEntries && !(pBgEntries[i].m_0c & 2))
                    continue;
                const Unk_BgFlags* pFlags = renderJob ? &pBg->m_120 : &pBg->m_11c;
                const bool b6 = pFlags->m_b6;
                void* const pTex = b6 ? NULL : s1;
                const uint8_t g6e = g_1526120[0x6e];
                Unk_NgenDrawState* pState =
                    Sr_NewDrawState(isB, 0xff, 0, sides, m10, g6e ^ 1, !(isA || b6), notE);
                AddDrawables(pBg, &items, &jobs, s7, s0, pTex, (int32_t)view, (int32_t)pass,
                             pBgEntries ? pBgEntries[i].m_20 : NULL, pState);
            }
        }
    }
    if (pass == 0x17)
        g_181a770[0x14a] = 1;

    if (pass != 0x16 && !pFrame->m_f0->m_a7) {
        const bool skipHidden = ((pass == 7 && view == 0) || (pass == 0x10 && view == 5)) ? (s14 & 1) : false;
        if (pFg->m_numFgInstances != 0) {
            const bool viewX = view == 3 || view == 0xc || (view | 4) == 0xe;
            const bool notA = !(pass == 0x17 || (pass | 0x10) == 0x16);
            const bool notE = pass != 0xe;
            const bool isB = (pass | 2) == 2 || pass == 0x18;
            const bool notB = (pass | 2) != 2 && pass != 0x18;
            for (uint32_t i = 0; i < pFg->m_numFgInstances; i++) {
                Unk_FgInstance* pInst = pFg->m_instances[i];
                const uint32_t flags = *(const uint32_t*)(pInst->m_bytes + 0x198);
                if (skipHidden && (flags & 0x800))
                    continue;
                if (viewX && (flags & 0x40))
                    continue;
                Unk_NgenMesh* pMesh = Sr_Mesh(pInst);
                if (!sub_0b799c0(pMesh, view))
                    continue;
                const uint8_t g6e = g_1526120[0x6e];
                uint8_t m00, m01, m03;
                uint32_t sides, m10;
                if (isB) {
                    m00 = 1;
                    m10 = 7;
                    m01 = 0xff;
                    sides = 2;
                    if (notB) {
                        // UNRESOLVED: unreachable (notB is the negation of isB); kept as in the image.
                        m03 = 0;
                    } else {
                        const uint32_t f = *(const uint32_t*)(pInst->m_bytes + 0x198);
                        m03 = (f & 0x20) ? 0x40 : (uint8_t)(((f >> 8) & 0x40) ^ 0xc0);
                    }
                } else if (pass == 0x12 && pInst != NULL) {
                    // (pInst was already dereferenced above; the test is in the image.)
                    const uint32_t f = *(const uint32_t*)(pInst->m_bytes + 0x198);
                    m01 = (f & 0x10000) ? 0x10 : 0xff;
                    sides = 1;
                    m10 = (f & 0x10000) ? 5 : 0;
                    m00 = (f >> 16) & 1;
                    m03 = 0;
                } else {
                    m01 = 0xff;
                    sides = 1;
                    m10 = 0;
                    m00 = 0;
                    m03 = 0;
                }
                Unk_NgenDrawState* pState = Sr_NewDrawState(m00, m01, m03, sides, m10, g6e ^ 1, notA, notE);
                sub_0b79a20(pMesh, &items, &jobs, pInst->m_bytes + 0x390, s0, s1, (int32_t)view, (int32_t)pass,
                            NULL, pState);
            }
        }
    }

    {
        const bool isA = pass == 0x17 || (pass | 0x10) == 0x16;
        const bool isB = (pass | 2) == 2 || pass == 0x18;
        const uint8_t g6e = g_1526120[0x6e];
        Unk_NgenDrawState* pState =
            Sr_NewDrawState(isB, 0xff, 0, (uint32_t)isB + 1, isB ? 7 : 0, g6e ^ 1, !isA, pass != 0xe);
        sub_0c145c0(g_1a94480, pCtx, pCtx2, &items, &jobs, s7, s0, s1, s8, view, pass, NULL, pState);
    }
    sub_08cd4e0(g_16970f0, &items, view, pass, s7);

    const uint64_t numDeferred = jobs.m_count;
    if (numDeferred) {
        sub_0b308e0(pCtx2);
        for (uint32_t i = 0; i < numDeferred; i++) {
            const int32_t j = (int32_t)i;
            Unk_SrDeferredJob* pJob = (Unk_SrDeferredJob*)jobs.m_pages[j / 0x800][j % 0x800];
            pJob->vf_10(pCtx2, s0, 1);
        }
        sub_0b308f0(pCtx2);
    }

    Unk_DrawItem* pItems = NULL;
    uint64_t numItems = 0;
    sub_0ab3020(&pItems, &numItems, &items);
    Unk_SrStageRange stages[10];
    memset(stages, 0, sizeof(stages));
    for (uint64_t i = 0; i < numItems; i++) {
        const uint64_t key = pItems[i].m_key;
        Unk_SrStageRange* pStage = &stages[(key >> 36) & 0xfff];   // (no bound check in the image)
        pStage->m_flags |= (uint32_t)(key >> 48) & 0x3ff;
        if (pStage->m_begin == pStage->m_end)
            pStage->m_begin = (int32_t)i;
        else
            RECON_ASSERT(i == (uint32_t)pStage->m_end, "aStageRange[stage].m_end == iDrawable",
                         SCENE_RENDERING_FILE, "Render", 0x53a);
        pStage->m_end = (int32_t)(i + 1);
    }

    volatile uint32_t* pCounter = NULL;
    if (pass == 0 && sub_0b28670()) {
        Unk_AllocContext ctx = { 0x34 };
        pCounter = (volatile uint32_t*)sub_0c81190(0x10, &ctx);
        __atomic_store_n(pCounter, 0, __ATOMIC_SEQ_CST);
    }

    if (s13 && s12 && s11 && g_181a770[0x31]) {
        uint32_t totalNumJobs = 0;
        for (int k = 0; k < 10; k++)
            totalNumJobs += (uint32_t)(stages[k].m_end + 0x1f - stages[k].m_begin) >> 5;
        Unk_AllocContext ctxP = { 0x34 };
        Unk_RenderDrawablesParams* pParams =
            (Unk_RenderDrawablesParams*)sub_0c811e0((uint64_t)totalNumJobs * 0x58, &ctxP);
        Unk_AllocContext ctxC = { 0x34 };
        Unk_GfxContext** ppCtxs = (Unk_GfxContext**)sub_0c811e0((uint64_t)totalNumJobs * 8, &ctxC);
        Unk_AllocContext ctxH = { 0x34 };
        Unk_JobHandle** ppHandles = (Unk_JobHandle**)sub_0c811e0((uint64_t)totalNumJobs * 8, &ctxH);
        *(uint32_t*)s11 = totalNumJobs;
        *(Unk_GfxContext***)s12 = ppCtxs;
        *(Unk_JobHandle***)s13 = ppHandles;
        uint32_t numJobs = 0;
        uint32_t ctxIndex = s10;
        for (uint32_t stage = 0; stage < 10; stage++) {
            for (int32_t begin = stages[stage].m_begin; begin < stages[stage].m_end; begin += 0x20) {
                Unk_AllocContext ctxG = { 0x32 };
                Unk_GfxContext* pJobCtx =
                    sub_0b4ab00(0, (void*)"RenderDrawablesJob", ctxIndex, (void*)GetCurrentFrameNumber(), &ctxG);
                ctxIndex++;
                ppCtxs[numJobs] = pJobCtx;
                Unk_RenderDrawablesParams* pp = &pParams[numJobs];
                pp->m_pCtx = pJobCtx;
                pp->m_pItems = pItems;
                pp->m_10 = s8;
                pp->m_18 = pView0;
                pp->m_20 = pView1;
                pp->m_28 = (const Unk_RenderViewCtx*)pCam;
                pp->m_30 = (uint32_t*)pCounter;
                pp->m_pass = pass;
                pp->m_3c = view;
                pp->m_mode = stage;
                pp->m_44 = stages[stage].m_flags;
                pp->m_48 = begin == stages[stage].m_begin;
                const uint32_t next = (uint32_t)begin + 0x20;
                pp->m_49 = next >= (uint32_t)stages[stage].m_end;
                pp->m_start = begin;
                pp->m_end = next < (uint32_t)stages[stage].m_end ? (int32_t)next : stages[stage].m_end;
                Unk_JobDesc desc;
                desc.field_00 = RenderDrawablesJob;
                desc.field_08 = (uint64_t)pp;
                desc.field_10[0] = 0;
                desc.field_10[1] = 0;
                desc.field_10[2] = 0;
                desc.field_10[3] = 0;
                desc.field_10[4] = 0;
                desc.field_38 = 0;
                sub_0c6ad30(&desc, 1, &ppHandles[numJobs], "", 0, "", 5, 0x3f);
                numJobs++;
            }
        }
        RECON_ASSERT(numJobs == totalNumJobs, "numJobs == totalNumJobs", SCENE_RENDERING_FILE, "Render", 0x589);
    } else {
        for (uint32_t stage = 0; stage < 10; stage++) {
            if (stages[stage].m_begin == stages[stage].m_end)
                continue;
            Unk_CbViewSrc views[8];
            sub_0b63b20((Unk_CBufferBindList*)views);
            uint32_t v = 0;
            if (pView0) {
                views[0].m_10 = pView0->m_10;
                views[0].m_08 = pView0->m_08;
                v = pView0->m_00;
            }
            views[0].m_00 = v;
            v = 0;
            if (pView1) {
                views[1].m_10 = pView1->m_10;
                views[1].m_08 = pView1->m_08;
                v = pView1->m_00;
            }
            views[1].m_00 = v;
            sub_0ab49a0(&g_1525fb0, pCtx, pass, view, stage, stages[stage].m_flags, true, true, pItems,
                        stages[stage].m_begin, stages[stage].m_end, views, s8, (const Unk_RenderViewCtx*)pCam,
                        pCounter);
        }
    }
}

// @func 0x00ab49a0
// Draw loop.  With b6: binds render-target set 0x26 for modes 1..3 of pass 0 (when there is
// something to draw), for pass 3 with mode 5 or 7 sets up the targets of g_17a1290 +0x7698
// (after an optional label write when the frame's +0xe8 block has +0x7d1 set) and rebinds set 0,
// and binds set 9 for pass 3 with mode >= 6.  Draws items [start, end) with primitive setting 1
// or 5 (g_1526120 +0x6f) - each through its drawable's slot 0 with the key's top 6 bits, after a
// sub_0b32b50 with the next value of *pCounter when there is a counter - then restores 5.  With
// b7, passes 3 and 4 with mode <= 3 end with sub_0a87d90 and set 0.  self, a3 and a5 are never
// read.
void sub_0ab49a0(Unk_1525fb0* self, Unk_GfxContext* pCtx, uint32_t pass, uint32_t a3, uint32_t mode,
                 uint32_t a5, bool b6, bool b7, const Unk_DrawItem* pItems, int32_t start, int32_t end,
                 void* pViews, void* pTextures, const Unk_RenderViewCtx* pView, volatile uint32_t* pCounter)
{
    (void)self;
    (void)a3;
    (void)a5;
    if (b6) {
        // Q14: Order the pass and mode tests to retain the observed early exits.
        if (pass == 0 && end > start && mode - 1 <= 2)
            sub_0abd6e0(g_17a1290, pCtx, 0x26, 0, 0, false);
        if (pass == 3 && (mode | 2) == 7) {
            const uint8_t* pFrame = *(uint8_t* const*)(sub_09b1f00() + 0xe8);
            if (pFrame[0x7d1])
                sub_0b2ecb0(pCtx, (uint8_t*)g_180cb98 + 0x48, 1);
            sub_0a87f40(pCtx);
            uint32_t n = *(const uint32_t*)(g_17a1290 + 0x7690);
            for (uint32_t i = 0; i < n; i++) {
                const uint8_t* pTarget = *(uint8_t* const*)(g_17a1290 + 0x7698 + (uint64_t)i * 8);
                if (pTarget) {
                    sub_0b309c0(pCtx, *(void* const*)(pTarget + 0x20), i, 0);
                    n = *(const uint32_t*)(g_17a1290 + 0x7690);
                }
            }
            sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
        }
        if (pass == 3 && (int32_t)mode >= 6)
            sub_0abd6e0(g_17a1290, pCtx, 9, 0, 0, false);
    }
    // Q14: Select primitive 5 on the zero flag branch.
    sub_0b2f710(pCtx, !g_1526120[0x6f] ? 5 : 1);
    if (start < end) {
        if (pCounter) {
            for (int32_t i = start; i < end; i++) {
                const uint32_t slot = __sync_fetch_and_add(pCounter, 1);
                sub_0b32b50(pCtx, (uint16_t)slot);
                ((Unk_SrDrawable*)pItems[i].m_pDrawable)
                    ->vf_00(pCtx, pass, (uint32_t)(pItems[i].m_key >> 58), pViews, pTextures);
            }
        } else {
            for (int32_t i = start; i < end; i++)
                ((Unk_SrDrawable*)pItems[i].m_pDrawable)
                    ->vf_00(pCtx, pass, (uint32_t)(pItems[i].m_key >> 58), pViews, pTextures);
        }
    }
    sub_0b2f710(pCtx, 5);
    if (b7 && pass - 3 <= 1 && (int32_t)mode <= 3) {
        sub_0a87d90(pCtx, pView);
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
    }
}

// @func 0x00ab4c80
// Cubemap pass of the backgrounds: for each background with a cubemap set whose flags have
// bit 1 and not bit 2, sub_0ac7d40 with its locator and registration of its cubemaps; the
// references are sorted (sub_0ab5030) and each is drawn with sub_0ac70f0, then, when the
// settings' +0x20a is set, passed to the empty sub_0ac7840.  p is never read.
void sub_0ab4c80(Unk_179faf8* p, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, void* a)
{
    (void)p;
    Unk_BackgroundMgr* pMgr = (Unk_BackgroundMgr*)a;
    const uint32_t n = Sr_NumBackgrounds(pMgr);
    Unk_CubemapRefTable table;
    table.m_allocCtx = 0x34;
    memset(&table.m_count, 0, sizeof(table) - offsetof(Unk_CubemapRefTable, m_count));
    for (uint64_t i = 0; (int32_t)n > 0 && (uint32_t)i != n; i++) {
        Unk_Background* pBg = Sr_GetBackground(pMgr, i);
        Unk_SrLocator loc = Sr_GetLocator(pBg);
        Unk_CubemapSet* pSet = pBg->m_0e0;
        if (pSet && !(Sr_FlagByte(pBg) & 4) && (Sr_FlagByte(pBg) & 2)) {
            sub_0ac7d40(pSet, pCtx, pView, &loc);
            sub_0ac7de0(pSet, pBg, &table);
        }
    }
    Sr_StdSort(Sr_Iter(&table, 0), Sr_Iter(&table, table.m_count), (Sr_CubemapPred)sub_0ab5030);
    for (uint64_t i = 0; i < table.m_count; i++) {
        const int j = (int)i;
        Unk_CubemapRef* pRef = &table.m_pages[j / 0x100][j % 0x100];
        Unk_SrLocator loc = Sr_GetLocator((const Unk_Background*)pRef->m_10);
        sub_0ac70f0(pRef->m_set, pCtx, pView, &loc, &pRef->m_set->m_entries[pRef->m_index]);
    }
    if (g_181a770[0x20a] && table.m_count) {
        for (uint64_t i = 0; i < table.m_count; i++) {
            const int j = (int)i;
            Unk_CubemapRef* pRef = &table.m_pages[j / 0x100][j % 0x100];
            Unk_SrLocator loc = Sr_GetLocator((const Unk_Background*)pRef->m_10);
            (void)loc;
            // UNRESOLVED: the image passes (set, pCtx, pView, &loc, &entry) in rdi..r8 to this
            // empty function, which cubemap-set.cpp declares without parameters.
            sub_0ac7840();
        }
    }
}

// @func 0x00ab5030
// std::sort predicate of the cubemap references: ascending float at +0xb8 of the entry's m_pos
// object; ties by set pointer, then by index (unsigned).
bool sub_0ab5030(const Unk_CubemapRef& a, const Unk_CubemapRef& b)
{
    const float fa = *(const float*)((const uint8_t*)a.m_set->m_entries[(int32_t)a.m_index].m_pos + 0xb8);
    const float fb = *(const float*)((const uint8_t*)b.m_set->m_entries[(int32_t)b.m_index].m_pos + 0xb8);
    if (fa == fb) {
        if (a.m_set == b.m_set)
            return a.m_index < b.m_index;
        return a.m_set < b.m_set;
    }
    return fb > fa;
}

// @func 0x00ab5080
// Empty.  No callers.  UNRESOLVED: role and parameters.
void sub_0ab5080()
{
}

// @func 0x00ab5090
// Deform entries [m_start, m_end) in key order: when (kernel byte, mode bits 16..23) change,
// mode 1 sets up kernel (byte >> 4, key & 0xf) with sub_0b6f400 and mode 0 calls sub_0b6eb30;
// every entry then runs its object's slot 0.  Opens (sub_0b2bdf0) and closes (sub_0b2cfa0) the
// compute context around the loop.
void sub_0ab5090(Unk_DeformJobParams* p)
{
    void** ppCompute = p->m_ppCompute;
    sub_0b2bdf0(p->m_ppCompute, false);
    if (p->m_start < p->m_end) {
        uint32_t lastKernel = 0xffffffff;
        uint32_t lastMode = 0xffffffff;
        for (int64_t i = (int32_t)p->m_start; (uint32_t)i < p->m_end; i++) {
            const int j = (int)i;
            const Unk_DeformEntry* pEntry = &p->m_pTable->m_pages[j / 0x800][j % 0x800];
            const uint32_t key = pEntry->m_key;
            const uint32_t kernel = key & 0xff;
            const uint32_t mode = (key >> 16) & 0xff;
            if (kernel != lastKernel || mode != lastMode) {
                if (mode == 1) {
                    sub_0b6f400(p->m_ppCompute, (int32_t)(kernel >> 4), (int32_t)(key & 0xf));
                    lastMode = 1;
                } else if (mode == 0) {
                    sub_0b6eb30(p->m_ppCompute);
                    lastMode = 0;
                } else {
                    lastMode = mode;
                }
                lastKernel = kernel;
            }
            pEntry->m_pObj->vf_00(p->m_ppCompute, p->m_pFrame);
        }
    }
    sub_0b2cfa0(ppCompute, 0);
}

// The std::sort instantiations (library template code; markers by mangled name).
// @func 0x00ab51b0 sym=_Z7Sr_SortI11Sr_PageIterI20Unk_DeformEntryTable15Unk_DeformEntryLi2048EEPFbRKS2_S5_EEvT_S8_iT0_
// @func 0x00ab55a0 sym=_Z21Sr_UnguardedPartitionI11Sr_PageIterI20Unk_DeformEntryTable15Unk_DeformEntryLi2048EEPFbRKS2_S5_EE9Sr_ItPairIT_ES9_S9_T0_
// @func 0x00ab5e30 sym=_Z9Sr_MedianI11Sr_PageIterI20Unk_DeformEntryTable15Unk_DeformEntryLi2048EEPFbRKS2_S5_EEvT_S8_S8_T0_
// @func 0x00ab65d0 sym=_Z13Sr_AdjustHeapI11Sr_PageIterI20Unk_DeformEntryTable15Unk_DeformEntryLi2048EEPFbRKS2_S5_EEvT_llPNS8_4ElemET0_
// @func 0x00ab6880 sym=_Z16Sr_InsertionSortI11Sr_PageIterI20Unk_DeformEntryTable15Unk_DeformEntryLi2048EEPFbRKS2_S5_EEvT_S8_T0_PNS8_4ElemE
template void Sr_Sort<Sr_DeformIter, Sr_DeformPred>(Sr_DeformIter, Sr_DeformIter, int, Sr_DeformPred);
// @func 0x00ab6b20 sym=_Z7Sr_SortI11Sr_PageIterI19Unk_CubemapRefTable14Unk_CubemapRefLi256EEPFbRKS2_S5_EEvT_S8_iT0_
// @func 0x00ab6f40 sym=_Z21Sr_UnguardedPartitionI11Sr_PageIterI19Unk_CubemapRefTable14Unk_CubemapRefLi256EEPFbRKS2_S5_EE9Sr_ItPairIT_ES9_S9_T0_
// @func 0x00ab78c0 sym=_Z9Sr_MedianI11Sr_PageIterI19Unk_CubemapRefTable14Unk_CubemapRefLi256EEPFbRKS2_S5_EEvT_S8_S8_T0_
// @func 0x00ab82e0 sym=_Z13Sr_AdjustHeapI11Sr_PageIterI19Unk_CubemapRefTable14Unk_CubemapRefLi256EEPFbRKS2_S5_EEvT_llPNS8_4ElemET0_
// @func 0x00ab85b0 sym=_Z16Sr_InsertionSortI11Sr_PageIterI19Unk_CubemapRefTable14Unk_CubemapRefLi256EEPFbRKS2_S5_EEvT_S8_T0_PNS8_4ElemE
template void Sr_Sort<Sr_CubemapIter, Sr_CubemapPred>(Sr_CubemapIter, Sr_CubemapIter, int, Sr_CubemapPred);

// @func 0x00ab8880 sym=_GLOBAL__sub_I_scene_rendering.cpp
// Static initialiser: registers the six job entry points under their names.
namespace {
struct Sr_JobRegistration
{
    Sr_JobRegistration()
    {
        sub_0002570(&g_179fb00, "SceneRenderingUpdateFgJob", SceneRenderingUpdateFgJob);
        sub_0002570(&g_179fb18, "SceneRenderingUpdateBgJob", SceneRenderingUpdateBgJob);
        sub_0002570(&g_179fb30, "SceneRenderingUpdateConstantsJob", SceneRenderingUpdateConstantsJob);
        sub_0002570(&g_179fb48, "DeformEntriesJob", DeformEntriesJob);
        sub_0002570(&g_179fb60, "CollectVertexStreamJob", CollectVertexStreamJob);
        sub_0002570(&g_179fb78, "RenderDrawablesJob", RenderDrawablesJob);
    }
};
Sr_JobRegistration s_jobRegistration;
}
