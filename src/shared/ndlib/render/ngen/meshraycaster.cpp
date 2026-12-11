// shared/src/ndlib/render/ngen/meshraycaster.cpp (TU 1325, 0xb5ab90..0xb5f9f3, 22 functions).
// Path from the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
// ngen/meshraycaster.cpp' (unique-cpp-path-string).  Reconstruction by render-4.
//
// Mesh ray caster: callers queue ray requests (sub_0b5c9f0) into one of five ring buffers of the
// implementation object g_1a53a10; ProcessRayCasts (0xb5c090) dispatches them, on the GPU against
// meshes and through jobs against primitive kd-trees (CastRayAgainstPrimitiveTree, hits written
// by the callback PrimTreeRayHit); finished casts are handed to HandleResults (0xb5b1e0) and
// returned to the free list (sub_0b5cd00).  The facade object g_1a53a60 is passed in rdi to the
// public functions but never read.
//
// Not reconstructed (released): 0xb5aee0 CastRayAgainstPrimitiveTree (inlined locator-to-matrix
// inverse, not decoded), 0xb5b1e0 (HandleResults, 1391 bytes), 0xb5b750 / 0xb5bbb0 (GPU buffer
// set-up), 0xb5c090 ProcessRayCasts (2387 bytes) and 0xb5ce60 (CastRequestedRays, 9926 bytes).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"      // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/job.h"         // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"       // g_181a770
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/meshraycaster.cpp";

// ---------------------------------------------------------------------------
// File-local views (types no other reconstructed TU touches).  Offsets [V]; names from assert
// text where noted, otherwise by offset.
// ---------------------------------------------------------------------------

// One hit of a primitive-tree cast (12 bytes) [V 0xb5aec3, comparator 0xb5f530].
struct Unk_MeshRayHit
{
    int32_t m_levelId;     // [N 'pData->m_levelId']
    int32_t m_objIndex;    // [N 'objIndex']
    int32_t m_primIndex;   // [N 'primIndex']
};

// Job data of CastRayAgainstPrimitiveTree / PrimTreeRayHit (built by 0xb5ce60) [V 0xb5ad8c,
// 0xb5aef7].
struct Unk_MeshTreeRayCast
{
    Unk_Vec4          m_start;       // +0x00
    Unk_Vec4          m_end;         // +0x10
    int32_t           m_levelId;     // +0x20 [N]
    int32_t           m_24;          // +0x24 result of the tree cast
    uint32_t          m_maxHits;     // +0x28 [N]
    uint8_t           pad_2c[4];
    void*             m_pTree;       // +0x30 kd-tree (virtual cast at slot 3)
    volatile int64_t* m_pNumHits;    // +0x38 shared hit counter
    Unk_MeshRayHit*   m_pHits;       // +0x40
    Unk_LevelFrame*   m_pFrame;      // +0x48 optional moving frame of the level
};

// A queued request (0xd0 bytes) [V 0xb5cc5f].
struct Unk_MeshRayRequest
{
    Unk_Vec4         m_start;       // +0x00
    Unk_Vec4         m_end;         // +0x10
    Unk_Vec4         m_dir;         // +0x20 (end - start) normalised
    uint32_t         m_30;
    uint32_t         m_34;          // flags (bit 3 tested by the push)
    Unk_CastCallback m_callback;    // +0x38
    uint8_t          m_user[0x90];  // +0x40 copy of the caller's block
};

// Ring buffer of requests (0x3420-byte stride, five queues from +0x7d40) [V 0xb5cbd6, 0xb5ce27].
struct Unk_MeshRayQueue
{
    int32_t             m_head;      // +0x00 oldest request
    int32_t             m_tail;      // +0x04 next write
    int32_t             m_count;     // +0x08
    uint8_t             pad_0c[4];
    Unk_MeshRayRequest* m_pEntries;  // +0x10
    int32_t             m_capacity;  // +0x18
    uint8_t             pad_1c[0x3420 - 0x1c];
};

struct Unk_MeshRayCast;   // a dispatched cast; +0xdc8 points to its GPU completion record

// Implementation object [V offsets; the rest is not accessed by the reconstructed functions].
struct Unk_MeshRayCasterImpl
{
    uint8_t           pad_00000[0x7d40];
    Unk_MeshRayQueue  m_queues[5];        // +0x07d40
    uint8_t           pad_18200[0x181e4 - 0x7d40 - 5 * 0x3420];
    int32_t           m_freeTail;         // +0x181e4 free-list write index
    int32_t           m_freeCount;        // +0x181e8
    uint8_t           pad_181ec[4];
    Unk_MeshRayCast** m_pFree;            // +0x181f0
    int32_t           m_freeCapacity;     // +0x181f8
    uint8_t           pad_181fc[0x18238 - 0x181fc];
    int32_t           m_pendingHead;      // +0x18238 oldest cast waiting for the GPU
    uint8_t           pad_1823c[4];
    int32_t           m_pendingCount;     // +0x18240
    uint8_t           pad_18244[4];
    Unk_MeshRayCast** m_pPending;         // +0x18248
    int32_t           m_pendingCapacity;  // +0x18250
    uint8_t           pad_18254[0x18290 - 0x18254];
    Unk_SpinLock      m_lock;             // +0x18290
};
static_assert(offsetof(Unk_MeshRayCasterImpl, m_queues) == 0x7d40, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_freeTail) == 0x181e4, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_pendingHead) == 0x18238, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_lock) == 0x18290, "Unk_MeshRayCasterImpl");
static_assert(sizeof(Unk_MeshRayRequest) == 0xd0, "Unk_MeshRayRequest");

// GPU completion record of a cast: +0x20 is non-zero while the GPU is busy [V 0xb5cdae].
struct Unk_MeshRayGpuDone
{
    uint8_t  pad_00[0x20];
    uint64_t m_20;
};
struct Unk_MeshRayCast
{
    uint8_t             pad_000[0xdc8];
    Unk_MeshRayGpuDone* m_pGpuDone;   // +0xdc8 ['raycast.m_pGpuDoneCounter' in HandleResults]
};

// The implementation (bss 0x1a53a10, read with mov [rip+g]; allocated by 0xb5b750).
Unk_MeshRayCasterImpl* g_1a53a10;

// Job entry points registered by the static initialiser (job-name records).
void CastRayAgainstPrimitiveTree(uint64_t data);       // 0xb5aee0 (not reconstructed)
void MeshRayCasterImplGpuResultsReady(uint64_t data);
void RebuildForegroundKdTree(uint64_t data);
void sub_0b5b1e0(Unk_MeshRayCasterImpl* pImpl, Unk_MeshRayCast* pCast);   // 0xb5b1e0 HandleResults (not reconstructed)
void ProcessRayCasts(Unk_MeshRayCasterImpl* pImpl, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2,
                     const void* pFrame, void* a);     // 0xb5c090 (not reconstructed)
void sub_0b5cd00(Unk_MeshRayCasterImpl* pImpl);

// @func 0x00b5ab90 sym=_ZL11sub_0b5ab90PcmPKcz
// @func 0x00b5ac50 sym=_ZL11sub_0b5ac50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b5ab90, sub_0b5ac50)

// @func 0x00b5ad70
// kd-tree hit callback: appends (level, object, primitive) to the shared hit array.  Arguments
// 1, 4 and 5 are not read [abi].
void PrimTreeRayHit(void* a0, int32_t objIndex, int32_t primIndex, void* a3, void* a4,
                    Unk_MeshTreeRayCast* pData)
{
    (void)a0;
    (void)a3;
    (void)a4;
    const int64_t index = __sync_fetch_and_add(pData->m_pNumHits, (int64_t)1);
    RECON_ASSERTF(index < pData->m_maxHits, "index < pData->m_maxHits", s_file, "PrimTreeRayHit", 0x65,
                  "Out of room in PrimTreeRayHit: Please increase the buffer size and m_maxHits.");
    if (index < pData->m_maxHits) {
        RECON_ASSERT(pData->m_levelId >= 0 && pData->m_levelId < 0x30,
                     "pData->m_levelId >= 0 && pData->m_levelId < BackgroundTable::kMaxBackgrounds", s_file,
                     "PrimTreeRayHit", 0x68);
        RECON_ASSERT(objIndex >= 0 && objIndex < 500000, "objIndex >= 0 && objIndex < 500000", s_file,
                     "PrimTreeRayHit", 0x69);
        RECON_ASSERT(primIndex >= 0 && primIndex < 500000, "primIndex >= 0 && primIndex < 500000", s_file,
                     "PrimTreeRayHit", 0x6a);
        Unk_MeshRayHit& hit = pData->m_pHits[index];
        hit.m_levelId = pData->m_levelId;
        hit.m_objIndex = objIndex;
        hit.m_primIndex = primIndex;
    }
}

// @func 0x00b5b1c0
// Job entry: tail call into foreground.cpp's empty 0xac5d70.
void RebuildForegroundKdTree(uint64_t data)
{
    (void)data;
    sub_0ac5d70();
}

// @func 0x00b5b1d0
// Job entry: the job data is the cast; its first word is the implementation.
void MeshRayCasterImplGpuResultsReady(uint64_t data)
{
    Unk_MeshRayCast* pCast = (Unk_MeshRayCast*)data;
    sub_0b5b1e0(*(Unk_MeshRayCasterImpl**)pCast, pCast);
}

// @func 0x00b5c030
void sub_0b5c030(uint8_t* p)
{
    (void)p;
}

// @func 0x00b5c040
// Empty; no callers, arguments unknown (UNRESOLVED).
void sub_0b5c040(void)
{
}

// @func 0x00b5c050
// UpdateMeshRayCaster's call: skipped (false) while the setting g_181a770+0x3a8 is on and the flag
// g_181a770+0xa6c (bss 0x181b1dc, INFERRED to be in the same block) is clear.
void sub_0b5c050(uint8_t* p, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, const void* pFrame, void* a)
{
    (void)p;
    if (g_181a770[0x3a8] && !g_181a770[0xa6c])
        return;   // UNRESOLVED: the original returns false (xor eax) here and true below, but the
                  // shared declaration (render-mgr.cpp's caller) is void.
    ProcessRayCasts(g_1a53a10, pCtx, pCtx2, pFrame, a);
}

// Lock of the request queues: a function-local static (guard 0x1a53a40, lock word 0x1a53a20,
// +0x10 cleared at 0x1a53a30) [V 0xb5ca4d].
struct Unk_MeshRayPushLock
{
    volatile int64_t m_word;
    uint64_t         pad_08;
    uint64_t         m_10;
    uint64_t         pad_18;
    Unk_MeshRayPushLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        m_10 = 0;
    }
};

// @func 0x00b5c9f0
// Queues a ray request in queue 'layers'; a full queue drops its oldest request.  Requests are
// ignored while g_181a770+0x3a8 is set, unless bit 3 of 'b' is set and g_181a770+0xa6c is set.
void sub_0b5c9f0(void* pQueue, const Unk_Vec4* pStart, const Unk_Vec4* pEnd, uint32_t a, uint32_t b,
                 uint32_t layers, Unk_CastCallback cb, void* pUser)
{
    (void)pQueue;
    if (g_181a770[0x3a8] && (!(b & 8) || !g_181a770[0xa6c]))
        return;

    static Unk_MeshRayPushLock s_lock;
    Unk_SpinLockAcquire(&s_lock.m_word);
    Unk_MeshRayCasterImpl* impl = g_1a53a10;
    Unk_SpinLockAcquire(&impl->m_lock.m_word);

    const __m128 start = pStart->m;
    const __m128 end = pEnd->m;
    const __m128 d = _mm_sub_ps(end, start);
    const __m128 rs = UnkV_RsqrtNR(UnkV_Dot3(d, d));
    uint8_t user[0x90];   // copied uninitialised when pUser is NULL (original behaviour)
    if (pUser)
        memcpy(user, pUser, sizeof(user));

    Unk_MeshRayQueue& q = impl->m_queues[(int32_t)layers];
    if (q.m_count == q.m_capacity) {
        --q.m_count;
        if (++q.m_head - q.m_capacity >= 0)
            q.m_head -= q.m_capacity;
    }
    ++q.m_count;
    const int32_t w = q.m_tail;
    q.m_tail = (w + 1 == q.m_capacity) ? 0 : w + 1;
    Unk_MeshRayRequest& r = q.m_pEntries[w];
    r.m_start = start;
    r.m_end = end;
    r.m_dir = _mm_mul_ps(d, rs);
    r.m_30 = a;
    r.m_34 = b;
    r.m_callback = cb;
    memcpy(r.m_user, user, sizeof(user));

    Unk_SpinLockRelease(&impl->m_lock.m_word);
    Unk_SpinLockRelease(&s_lock.m_word);
}

// @func 0x00b5ccf0
void sub_0b5ccf0(uint8_t* p)
{
    (void)p;
    sub_0b5cd00(g_1a53a10);
}

// @func 0x00b5cd00
// Hands every cast whose GPU work has finished to HandleResults, in order, and puts it back on
// the free list.  Stops at the first empty slot or busy cast.
void sub_0b5cd00(Unk_MeshRayCasterImpl* pImpl)
{
    Unk_SpinLockAcquire(&pImpl->m_lock.m_word);
    while (pImpl->m_pendingCount != 0) {
        const int32_t head = pImpl->m_pendingHead;
        if (!pImpl->m_pPending[head % pImpl->m_pendingCapacity])
            break;
        if (pImpl->m_pPending[head % pImpl->m_pendingCapacity]->m_pGpuDone->m_20 != 0)
            break;
        --pImpl->m_pendingCount;
        const int32_t next = head + 1;
        pImpl->m_pendingHead = next - (next < pImpl->m_pendingCapacity ? 0 : pImpl->m_pendingCapacity);
        // Original indexes the array with the unreduced head here (head < capacity by
        // construction, so it equals the slot tested above).
        Unk_MeshRayCast* pCast = pImpl->m_pPending[head];
        sub_0b5b1e0(pImpl, pCast);
        const int32_t t = pImpl->m_freeTail;
        ++pImpl->m_freeCount;
        pImpl->m_freeTail = (t + 1 == pImpl->m_freeCapacity) ? 0 : t + 1;
        pImpl->m_pFree[t] = pCast;
    }
    Unk_SpinLockRelease(&pImpl->m_lock.m_word);
}

// @func 0x00b5ce20
uint32_t sub_0b5ce20(uint8_t* p)
{
    (void)p;
    uint32_t n = 0;
    for (int32_t i = 0; i < 5; ++i)
        n += g_1a53a10->m_queues[i].m_count;
    return n;
}

// @func 0x00b5ce50
// Empty; no callers, arguments unknown (UNRESOLVED).
void sub_0b5ce50(void)
{
}

// @func 0x00b5f530
// Hit order for the sort in 0xb5ce60: level, then object, then primitive.
int32_t sub_0b5f530(const Unk_MeshRayHit* a, const Unk_MeshRayHit* b)
{
    if (a->m_levelId != b->m_levelId)
        return a->m_levelId - b->m_levelId;
    if (a->m_objIndex != b->m_objIndex)
        return a->m_objIndex - b->m_objIndex;
    if (a->m_primIndex != b->m_primIndex)
        return a->m_primIndex - b->m_primIndex;
    return 0;
}

typedef int32_t (*Unk_MeshRayHitCompareFn)(const Unk_MeshRayHit* a, const Unk_MeshRayHit* b);

static inline void Unk_SwapHits(Unk_MeshRayHit& a, Unk_MeshRayHit& b)
{
    Unk_MeshRayHit t(a);
    a = b;
    b = t;
}

// @func 0x00b5f550
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line 0x4f), the
// instance for Unk_MeshRayHit; same algorithm as fact-manager.cpp's 0x77eec0.
void sub_0b5f550(Unk_MeshRayHit* arr, uint32_t n, Unk_MeshRayHitCompareFn cmp, int32_t* istack,
                 uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    Unk_MeshRayHit a;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            Unk_SwapHits(arr[k], arr[l + 1]);
            if (cmp(&arr[l], &arr[ir]) > 0)
                Unk_SwapHits(arr[l], arr[ir]);
            if (cmp(&arr[l + 1], &arr[ir]) > 0)
                Unk_SwapHits(arr[l + 1], arr[ir]);
            if (cmp(&arr[l], &arr[l + 1]) > 0)
                Unk_SwapHits(arr[l], arr[l + 1]);
            int32_t i = l + 1;
            int32_t j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                Unk_SwapHits(arr[i], arr[j]);
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// Job-name records (bss 0x1a539e0, 0x1a539f8, 0x1a53a48).
static Unk_JobNameRecord s_castRayAgainstPrimitiveTreeRec;
static Unk_JobNameRecord s_rebuildForegroundKdTreeRec;
static Unk_JobNameRecord s_gpuResultsReadyRec;

// @func 0x00b5f9a0 sym=_GLOBAL__sub_I_meshraycaster.cpp
// Static initialiser: registers the three job entry points by name.
static void Unk_MeshRayCasterStaticInit()
{
    sub_0002570(&s_castRayAgainstPrimitiveTreeRec, "CastRayAgainstPrimitiveTree", CastRayAgainstPrimitiveTree);
    sub_0002570(&s_rebuildForegroundKdTreeRec, "RebuildForegroundKdTree", RebuildForegroundKdTree);
    sub_0002570(&s_gpuResultsReadyRec, "MeshRayCasterImplGpuResultsReady", MeshRayCasterImplGpuResultsReady);
}
static struct Unk_Init1325 { Unk_Init1325() { Unk_MeshRayCasterStaticInit(); } } s_init1325;
