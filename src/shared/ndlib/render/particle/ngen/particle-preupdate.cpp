// shared/src/ndlib/render/particle/ngen/particle-preupdate.cpp (TU 1449, 0xc3ff00..0xc4594a, 30 functions).
// Reconstruction by o55-rpart-4; render-27 added 0xc41d50, 0xc42dc0, 0xc44940 and
// 0xc44a70; render-1 added 0xc42f60, 0xc441c0, 0xc44b90 and 0xc44e50; render-42 added the
// remaining ten (30 of 30).  Path from the assert strings.
//
// Particle preupdate job: for every listed block with particles (or flag bit 0) and a
// definition, sub_0c40210 advances the block's emitters into a 0x20000-byte block
// buffer and an 0x8000-byte record buffer.  The job reports its block count, flags and
// run time (microseconds) to the stats block of GlobalParams.
//
// Reconstructed here: the constructor, start / block loop / finish, the entry point,
// the block-header copy, the type-5 record, the two table forwarders and the static
// initialiser.
//
// render-27: sub_0c41d50 (numbers a block's particles from a shared counter),
// sub_0c42dc0 (a 0x30-byte record with the particle in the instance's space), and the
// two UpdateStatelessEmitter copies sub_0c44940 / sub_0c44a70 (spawn time and seed).
// PreupdateJob fields they need that the shared declaration pads (+0x20 instance, +0x40
// stride, +0x94 frame, +0x160 rows) are read through file-local accessors.
//
// render-42: PreupdateJob::sub_0c40210 (one block: stride, frame window, the parent locators
// and their rows +0x160..+0x250, particle copy, emitter tail, flush), sub_0c40f30 (copy / keep
// one particle), sub_0c41330 (emitter update and kind dispatch), sub_0c419c0 (block flush into
// the m_pArg buffers, record keys relocated), sub_0c41e70 (particle move, plane collision and
// bounce, trail records, end of life), sub_0c430d0 (spawn one particle through the field-mode
// table g_14f41e0), and the emitter kinds sub_0c438e0 (interpolated rate), sub_0c43cb0 (box
// volume rate factor), sub_0c44300 (distance) and sub_0c45080 (field mode 2, box spawn).  The
// SIMD helpers (quaternion product / rows, affine inverse, rsqrt / rcp with one Newton step) are
// written in the operation order of the image.  UnkP_QuatRotate (render-27) rotates by the
// conjugate; UnkP_QuatRotateFwd is the forward rotation.  Known original quirks kept: NULL
// stores in 0xc430d0 / 0xc41e70 without definition flag bit 20, the unchecked lifespan pointer of
// 0xc41e70, the unset seed slot of the 0xc430d0 context.
//
// Not reconstructed: none.
//
// Names with image evidence: PreupdateJob (constructor __FUNCTION__),
// PreupdateJobEntryPoint (job-name string), GlobalParams, kMagic, m_gparams (assert
// text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>              // _FSin (0xc45080)
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Release
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/ndlib-util.h"      // sub_0c810b0 (size, align)
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/simd-vec.h"       // UnkV_Splat*
#include "unk/particle-ngen.h"   // PreupdateJob, GlobalParams, particle blocks
#include "unk/bound-frame.h"     // BoundFrame::GetLocatorWs (0xc42f60)
#include "unk/render.h"          // sub_0cd1360 (0xc43cb0)

#define PARTICLE_PREUPDATE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-preupdate.cpp"

static_assert(offsetof(PreupdateJob, m_startTicks) == 0x48, "PreupdateJob layout");
static_assert(offsetof(PreupdateJob, field_88) == 0x88, "PreupdateJob layout");
static_assert(offsetof(PreupdateJob, field_a4) == 0xa4, "PreupdateJob layout");
static_assert(sizeof(PreupdateJob) == 0x2a0, "PreupdateJob size");
static_assert(sizeof(Unk_PartBlock) == 0x30, "Unk_PartBlock size");
static_assert(offsetof(Unk_PartBlock, field_1c) == 0x1c, "Unk_PartBlock layout");
static_assert(sizeof(Unk_PartVecRec) == 0x30, "Unk_PartVecRec size");

// @func 0x00c3ff00 sym=_ZL11sub_0c3ff00PcmPKcz
// @func 0x00c3ffc0 sym=_ZL11sub_0c3ffc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3ff00, sub_0c3ffc0)

// @func 0x00c400e0
PreupdateJob::PreupdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count)
    : m_gparams(pGParams), m_pArg(pArg), m_pBlocks(pBlocks), m_numBlocks(count)
{
    m_flags = 0;
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_PREUPDATE_FILE, "PreupdateJob", 0x2f);
}

// @func 0x00c40140
// Start: tick stamp, a seed from its low word (nibbles of each byte swapped), the
// block buffer (0x20000 bytes) and the record buffer (0x8000 bytes).
void PreupdateJob::sub_0c40140()
{
    uint64_t ticks = __rdtsc();
    m_startTicks = ticks;
    uint32_t lo = (uint32_t)ticks;
    field_a4 = (uint16_t)(((lo << 4) & 0xf0f0) | ((lo >> 4) & 0x0f0f));
    field_70 = (Unk_PartBlock*)sub_0c810b0(0x20000, 0x10);
    field_78 = (char*)sub_0c810b0(0x8000, 0x10);
    field_88 = 0x8000;
}

// @func 0x00c401b0
// Every listed block that has particle slots or flag bit 0, and a definition.
void PreupdateJob::sub_0c401b0()
{
    for (uint64_t i = 0; i < m_numBlocks; ++i) {
        Unk_PartBlock* pBlock = m_pBlocks[i].m_pBlock;
        if ((pBlock->field_0e != 0 || (pBlock->field_08 & 1)) && pBlock->field_00 != 0)
            sub_0c40210(pBlock);
    }
}

// ---- render-42: one block (0xc40210) ---------------------------------------------------------------
// Defined below (callees and inlined helpers of PreupdateJob::sub_0c40210).
bool     sub_0c40f30(PreupdateJob* pJob, const void* pSrc, Unk_Particle* pDst, uint32_t numQwords);
uint8_t* sub_0c41330(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut);
void     sub_0c419c0(PreupdateJob* pJob, Unk_PartBlock* pBlock, const void* pTail);
static inline char* UnkP_BlockTail(Unk_PartBlock* pBlock);
static inline float* UnkP_PreVec(PreupdateJob* pJob, uint32_t off);
static inline uint32_t UnkP_PreStride(const PreupdateJob* pJob);
static inline __m128 UnkP_QuatRotate(__m128 q, __m128 v);
static inline __m128 UnkP_QuatRotateFwd(__m128 q, __m128 v);
static inline __m128 UnkP_QuatMul(__m128 r, __m128 q);
static inline void UnkP_QuatRows(__m128 q, __m128* pR0, __m128* pR1, __m128* pR2);
static inline __m128 UnkP_Xform3(__m128 v, __m128 a, __m128 b, __m128 c);
static inline void UnkP_AffineInverse(__m128 r0, __m128 r1, __m128 r2, __m128 tr, __m128* pOut);

// Locator of an instance's space 'mode' (definition bytes +0x4c / +0x4d): 1 the parent space, 2 the
// world locator (the stored +0x110 / +0x130 ones with instance flag 0x800), otherwise identity.
// [V 0xc402f7..0xc403aa]  (particle-engine.cpp has the same inlined selection.)
static inline Locator UnkP_SpaceLocator(Unk_ParticleInst* pInst, uint8_t mode)
{
    const bool stored = (pInst->m_flags & 0x800) != 0;
    if (mode == 1)
        return stored ? *(const Locator*)((const char*)pInst + 0x110) : *pInst->m_frame.GetParentSpace();
    if (mode == 2)
        return stored ? *(const Locator*)((const char*)pInst + 0x130) : pInst->m_frame.GetLocatorWs();
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00c40210
// One block (caller sub_0c401b0): makes it current, takes its definition (and for kind 5 the
// definition's +0x1b0 into +0x38), the particle stride in 16-byte units (definition byte +0x48
// plus the optional records: flag 8 a (+0x131 * 16 + 0x3f) & 0x1ff0 area, flag bit 20 0x40,
// kind 5 0x40, kinds 3 / 4 0x10), the block start ticks (+0x50), the instance (+0x20), its key
// (+0x28), time (+0x2c, bits 36..47 of the instance word +0x18) and the frame window +0x90..+0x94.
// The previous parent locator (+0x100 / +0x110, space +0x4c) and the current one (+0x120 / +0x130,
// space +0x4d) give the rows +0x160..+0x190 and +0x1e0..+0x210, the inverse of the first one
// +0x1a0..+0x1d0, and the first one in the instance's parent space +0x220..+0x250.  The block's
// particles are then copied (sub_0c40f30 keeps or drops each) into the job's block buffer behind
// a copy of the header (sub_0c40ee0, inlined), leaving room for a tail when the block has one.
// A tail is the block's emitter: its locator under the current parent goes to +0x140 / +0x150 and
// sub_0c41330 updates it; an emitter still alive (flag bit 0) is kept as the tail, flushing first
// when the tail no longer fits.  Finally the block is flushed (sub_0c419c0).  Roles INFERRED.
void PreupdateJob::sub_0c40210(Unk_PartBlock* pBlock)
{
    field_60 = pBlock;
    const char* pDef = (const char*)pBlock->field_00;
    m_pDef = (Unk_PartDef*)pDef;
    *(uint64_t*)((char*)this + 0x38) = 0;
    const uint16_t kind = *(const uint16_t*)(pDef + 0x198);
    if (kind == 5 && *(const uint64_t*)(pDef + 0x1b0) != 0)
        *(uint64_t*)((char*)this + 0x38) = *(const uint64_t*)(pDef + 0x1b0);
    const uint64_t defFlags = m_pDef->m_flags;
    uint64_t extra = 0;
    if (defFlags & 8)
        extra = (uint32_t)((*(const uint8_t*)(pDef + 0x131) << 4) + 0x3f) & 0x1ff0;
    uint64_t opt = ((defFlags >> 14) & 0x40) + (kind == 5 ? 0x40 : 0);
    opt |= (uint16_t)(kind - 3) < 2 ? 0x10 : 0;
    *(uint32_t*)((char*)this + 0x40) = *(const uint8_t*)(pDef + 0x48) + (uint32_t)((opt + extra) >> 4);
    *(uint64_t*)((char*)this + 0x50) = __rdtsc();

    Unk_ParticleInst* pInst = (Unk_ParticleInst*)pBlock->m_pRootData;
    *(Unk_ParticleInst**)((char*)this + 0x20) = pInst;
    const uint64_t word = UnkP_InstFrameWord(pInst);
    field_28 = (uint32_t)word;
    const uint32_t time = (uint32_t)(word >> 36) & 0xfff;
    *(uint32_t*)((char*)this + 0x2c) = time;
    *(uint32_t*)((char*)this + 0x94) = (uint32_t)word;
    *(uint32_t*)((char*)this + 0x90) = (uint32_t)word - time;

    const Locator prev = UnkP_SpaceLocator(pInst, *(const uint8_t*)((const char*)m_pDef + 0x4c));
    _mm_storeu_ps(UnkP_PreVec(this, 0x100), prev.m_pos.m);
    _mm_storeu_ps(UnkP_PreVec(this, 0x110), prev.m_rot.m);
    const Locator cur = UnkP_SpaceLocator(pInst, *(const uint8_t*)((const char*)m_pDef + 0x4d));
    _mm_storeu_ps(UnkP_PreVec(this, 0x120), cur.m_pos.m);
    _mm_storeu_ps(UnkP_PreVec(this, 0x130), cur.m_rot.m);

    const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __m128 p0, p1, p2;
    UnkP_QuatRows(_mm_loadu_ps(UnkP_PreVec(this, 0x110)), &p0, &p1, &p2);
    const __m128 pT = _mm_blend_ps(one, _mm_loadu_ps(UnkP_PreVec(this, 0x100)), 7);
    _mm_storeu_ps(UnkP_PreVec(this, 0x160), p0);
    _mm_storeu_ps(UnkP_PreVec(this, 0x170), p1);
    _mm_storeu_ps(UnkP_PreVec(this, 0x180), p2);
    _mm_storeu_ps(UnkP_PreVec(this, 0x190), pT);
    __m128 c0, c1, c2;
    UnkP_QuatRows(cur.m_rot.m, &c0, &c1, &c2);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1e0), c0);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1f0), c1);
    _mm_storeu_ps(UnkP_PreVec(this, 0x200), c2);
    _mm_storeu_ps(UnkP_PreVec(this, 0x210), _mm_blend_ps(cur.m_pos.m, one, 8));
    __m128 inv[4];
    UnkP_AffineInverse(p0, p1, p2, pT, inv);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1a0), inv[0]);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1b0), inv[1]);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1c0), inv[2]);
    _mm_storeu_ps(UnkP_PreVec(this, 0x1d0), inv[3]);

    // The previous parent locator in the instance's parent space.
    const Locator* pSpace;
    if ((pInst->m_flags & 0x800) == 0)
        pSpace = pInst->m_frame.GetParentSpace();
    else
        pSpace = (const Locator*)((const char*)pInst + 0x110);
    const __m128 sRot = pSpace->m_rot.m;
    const __m128 negPos = _mm_sub_ps(_mm_setzero_ps(), pSpace->m_pos.m);
    const __m128 conj = _mm_xor_ps(sRot, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
    const __m128 sT = _mm_blend_ps(UnkP_QuatRotate(sRot, negPos), one, 8);
    __m128 s0, s1, s2;
    UnkP_QuatRows(conj, &s0, &s1, &s2);
    const __m128 q0 = _mm_loadu_ps(UnkP_PreVec(this, 0x160));
    const __m128 q1 = _mm_loadu_ps(UnkP_PreVec(this, 0x170));
    const __m128 q2 = _mm_loadu_ps(UnkP_PreVec(this, 0x180));
    const __m128 qT = _mm_loadu_ps(UnkP_PreVec(this, 0x190));
    _mm_storeu_ps(UnkP_PreVec(this, 0x220), UnkP_Xform3(q0, s0, s1, s2));
    _mm_storeu_ps(UnkP_PreVec(this, 0x230), UnkP_Xform3(q1, s0, s1, s2));
    _mm_storeu_ps(UnkP_PreVec(this, 0x240), UnkP_Xform3(q2, s0, s1, s2));
    _mm_storeu_ps(UnkP_PreVec(this, 0x250), _mm_add_ps(sT, UnkP_Xform3(qT, s0, s1, s2)));

    sub_0c40ee0(this, pBlock, false);
    Unk_PartBlock* pOut = field_70;
    if (pOut == NULL)
        return;
    const uint32_t count = pBlock->field_0e;
    char* pTail = UnkP_BlockTail(pBlock);
    const uint32_t stride = UnkP_PreStride(this);
    const uint64_t limit = pTail != NULL ? 0x1ff6 : 0x1ffd;   // room for the 0x70-byte tail
    char* const pFirst = (char*)pOut + 0x30;
    char* pCur = pFirst;
    if (count != 0) {
        const char* pSrc = (const char*)pBlock + 0x30;
        char* const pEnd = (char*)pOut + limit * 16 + 0x30;
        for (uint32_t i = 0; i < count; i += stride) {
            char* pNext = pCur + (uint64_t)stride * 16;
            if (pNext >= pEnd)
                break;
            if (sub_0c40f30(this, pSrc + (uint64_t)i * 16, (Unk_Particle*)pCur, stride))
                pCur = pNext;
        }
    }
    const uint64_t used = (uint64_t)(pCur - pFirst);
    pOut->field_0e = (uint16_t)(used >> 4);
    field_68 = (used >> 4) & 0xffff;

    const void* pKeep = NULL;
    if (pTail != NULL) {
        const __m128 rot = _mm_loadu_ps(UnkP_PreVec(this, 0x130));
        _mm_storeu_ps(UnkP_PreVec(this, 0x140), _mm_add_ps(UnkP_QuatRotateFwd(rot, _mm_loadu_ps((const float*)(pTail + 0x10))),
                                                          _mm_loadu_ps(UnkP_PreVec(this, 0x120))));
        _mm_storeu_ps(UnkP_PreVec(this, 0x150), UnkP_QuatMul(rot, _mm_loadu_ps((const float*)(pTail + 0x40))));
        pOut = (Unk_PartBlock*)sub_0c41330(this, pTail, (uint8_t*)pOut);
        if (*(const uint8_t*)(pTail + 4) & 1) {
            if ((uint64_t)pOut->field_0e + 7 > pOut->m_numQwords) {
                sub_0c419c0(this, pOut, NULL);
                sub_0c40ee0(this, pOut, true);
                pOut = field_70;
            }
            pKeep = pTail;
        }
    }
    sub_0c419c0(this, pOut, pKeep);
}

// @func 0x00c40bb0
// Finish: adds the block count, the flags, one run and the run time (microseconds)
// to the job stats.  Only the low 32 bits of the tick difference are used (sub ecx).
void PreupdateJob::sub_0c40bb0()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_24 += (uint32_t)m_numBlocks;
    pStats->field_20 |= m_flags;
    pStats->field_40++;
    pStats->field_6c += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c40cd0
// Job entry point: start, block loop and finish (inlined) under a scoped temp allocator.
void PreupdateJobEntryPoint(uint64_t arg)
{
    PreupdateJob* pJob = (PreupdateJob*)arg;
    ScopedTempAllocator scope("", 0, "");
    pJob->sub_0c40140();
    pJob->sub_0c401b0();
    pJob->sub_0c40bb0();
}

// @func 0x00c40ee0
// Copies a block header to the start of the job's block buffer, with an empty
// payload (0x1ffd qwords), no particles and flag bit 0x20 of byte 9 cleared; field_1c
// is taken from the job when useJobKey.  Resets field_68 and the record count.
void sub_0c40ee0(PreupdateJob* pJob, const Unk_PartBlock* pSrc, bool useJobKey)
{
    Unk_PartBlock* pDst = pJob->field_70;
    *pDst = *pSrc;
    pDst->field_1c = useJobKey ? pJob->field_28 : pDst->field_1c;
    pDst->field_09 &= 0xdf;
    pDst->m_numQwords = 0x1ffd;
    pDst->field_0e = 0;
    pJob->field_68 = 0;
    pJob->field_80 = 0;
}

// PreupdateJob fields inside the padding of the shared declaration (proposal: declare
// them there).  [V] offsets from the functions named; roles INFERRED.
static inline Unk_ParticleInst* UnkP_PreInst(const PreupdateJob* pJob)        // +0x20 (0xc42dfb)
{
    return *(Unk_ParticleInst* const*)((const char*)pJob + 0x20);
}
static inline uint32_t UnkP_PreStride(const PreupdateJob* pJob)               // +0x40 (0xc41d69)
{
    return *(const uint32_t*)((const char*)pJob + 0x40);
}
static inline uint32_t UnkP_PreFrame(const PreupdateJob* pJob)                // +0x94 (0xc449cb)
{
    return *(const uint32_t*)((const char*)pJob + 0x94);
}
static inline const float* UnkP_PreXform(const PreupdateJob* pJob, int row)   // +0x160 rows (0xc42deb)
{
    return (const float*)((const char*)pJob + 0x160 + row * 0x10);
}

// ---- render-1: emitter evaluation (0xc441c0, 0xc44b90) --------------------------------------------
// Emitter record passed as rsi to both: +0x00 start frame, +0x04 flags (bit 2 'active'), +0x38 seed.
// [V 0xc44207, 0xc44259]; type UNRESOLVED (file-local accessors).
static inline uint32_t UnkP_EmStart(const void* p) { return *(const uint32_t*)p; }
static inline uint16_t* UnkP_EmFlags(void* p) { return (uint16_t*)((char*)p + 4); }
static inline uint16_t UnkP_EmSeed(const void* p) { return *(const uint16_t*)((const char*)p + 0x38); }
// More PreupdateJob fields in the padding of the shared declaration.  [V] roles INFERRED.
static inline uint32_t UnkP_PreFrame90(const PreupdateJob* pJob) { return *(const uint32_t*)((const char*)pJob + 0x90); }
static inline uint32_t UnkP_PreField2c(const PreupdateJob* pJob) { return *(const uint32_t*)((const char*)pJob + 0x2c); }
static inline float UnkP_PreRate98(const PreupdateJob* pJob) { return *(const float*)((const char*)pJob + 0x98); }
static inline __m128 UnkP_PreVecB0(const PreupdateJob* pJob) { return _mm_loadu_ps((const float*)((const char*)pJob + 0xb0)); }
static inline float* UnkP_PreVec(PreupdateJob* pJob, uint32_t off) { return (float*)((char*)pJob + off); }

// ---- render-42: block flush (0xc419c0) -----------------------------------------------------------
// More PreupdateJob / update-parameter fields outside the shared declarations.  [V] roles INFERRED.
static inline uint32_t UnkP_PreBlockTicks(const PreupdateJob* pJob)           // +0x50 (0xc419ea)
{
    return *(const uint32_t*)((const char*)pJob + 0x50);
}
// m_pArg +0x20 / +0x28: the block and record buffers; +0x30: pointer to the lock of the counter
// array m_arrays.m_pA (+0x38).  [V 0xc41c00, 0xc41cc7, 0xc41b4a]
static inline Unk_PartBlockBuffer* UnkP_ArgBuffer(const PreupdateJob* pJob, uint32_t off)
{
    return *(Unk_PartBlockBuffer* const*)((const char*)pJob->m_pArg + off);
}
static inline volatile int64_t* UnkP_ArgLock(const PreupdateJob* pJob)
{
    return *(volatile int64_t* const*)((const char*)pJob->m_pArg + 0x30);
}

// Lock-free 16-aligned bump allocation from a block buffer: NULL when full (the same inlined
// helper as particle-cull.cpp's UnkP_BufferAlloc; file-local copy).  [V 0xc41c08..0xc41c58]
static inline char* UnkP_PreBufAlloc(Unk_PartBlockBuffer* pBuf, uint64_t size)
{
    char* p = NULL;
    uint64_t limit = pBuf->m_capacity;
    uint64_t cur = pBuf->m_used;
    uint64_t start = (cur + 15) & ~15ull;
    while (start + size < limit) {
        if (__sync_val_compare_and_swap((uint64_t*)&pBuf->m_used, cur, start + size) == cur) {
            p = pBuf->m_pData + start;
            if (p != NULL)
                break;
        }
        cur = pBuf->m_used;
        start = (cur + 15) & ~15ull;
    }
    return p;
}

// Area after the particles of a block (header + 0x30 + field_0e * 16) when bit 0 of field_08 is
// set, else NULL; the 8-byte word at +0x08 is read whole.  [V 0xc41a99..0xc41acd]
static inline char* UnkP_BlockTail(Unk_PartBlock* pBlock)
{
    const uint64_t w = *(const uint64_t*)&pBlock->field_08;
    return (w & 1) ? (char*)pBlock + 0x30 + ((w >> 44) & 0xffff0) : NULL;
}

// Defined below (0xc41e70, 0xc42dc0).  sub_0c41e70: [V] rdi, rsi, rdx = definition +0xf0 (type
// UNRESOLVED); its result is not used here.
void sub_0c41e70(PreupdateJob* pJob, Unk_Particle* pPart, const void* pTable);
void sub_0c42dc0(PreupdateJob* pJob, uint32_t type, Unk_Particle* pPart);

// @func 0x00c40f30
// Copies one particle (numQwords 16-byte units) from pSrc to pDst (caller 0xc40210, which keeps
// it when this returns true) and clears flag bits 14 and 15.  With no instance time (job +0x2c
// zero) it is kept as is.  Flag 0x400 drops it.  Flags & 3 == 1: sub_0c41e70 with the
// definition's +0xf0, then flag 0x40 is cleared.  Flag 1: kept, with a type-2 record
// (sub_0c42dc0, inlined) when flag 0x20 is set.  Otherwise it is kept only with flag 0x10 or
// 0x1000: a type-1 record for 0x10, then both bits are cleared (mask 0xefef).  Roles INFERRED.
bool sub_0c40f30(PreupdateJob* pJob, const void* pSrc, Unk_Particle* pDst, uint32_t numQwords)
{
    memcpy(pDst, pSrc, (uint32_t)(numQwords << 4));
    uint16_t flags = pDst->m_flags & 0x3fff;
    pDst->m_flags = flags;
    if (UnkP_PreField2c(pJob) == 0)
        return true;
    if (flags & 0x400)
        return false;
    if ((flags & 3) == 1) {
        sub_0c41e70(pJob, pDst, *(const void* const*)((const char*)pJob->m_pDef + 0xf0));
        flags = pDst->m_flags & 0xffbf;
        pDst->m_flags = flags;
    }
    if (flags & 1) {
        if (flags & 0x20)
            sub_0c42dc0(pJob, 2, pDst);
        return true;
    }
    if ((flags & 0x1010) == 0)
        return false;
    if (flags & 0x10)
        sub_0c42dc0(pJob, 1, pDst);
    pDst->m_flags &= 0xefef;
    return true;
}

// Defined below: the emitter kinds of 0xc41330 and the vector helpers it shares with them.
uint8_t* sub_0c438e0(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut);
uint8_t* sub_0c441c0(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut);
uint8_t* sub_0c44300(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut);
uint8_t* sub_0c44b90(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut);
void*    sub_0c44940(PreupdateJob* pJob, Unk_Particle* pPart, void* pRet);
static inline __m128 UnkP_QuatRotate(__m128 q, __m128 v);
static inline __m128 UnkP_QuatRotateFwd(__m128 q, __m128 v);
static inline __m128 UnkP_QuatMul(__m128 r, __m128 q);
static inline __m128 UnkP_Xform3(__m128 v, __m128 a, __m128 b, __m128 c);

// Squared xyz length in lane 0 (the summation order of the image).  [V 0xc41774..0xc41788]
static inline __m128 UnkP_LengthSq3(__m128 v)
{
    const __m128 sq = _mm_mul_ps(v, v);
    const __m128 s = _mm_add_ps(sq, _mm_permute_ps(sq, 0x39));
    return _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(sq), 1)), s);
}

// @func 0x00c41330
// Updates one emitter (caller 0xc40210) and spawns its particles; returns the output pointer.
// Life = emitter +0x30 seconds * 300 frames (none when it is -1 or GlobalParams flag 2 is set).
// Nothing without an instance time (job +0x2c) or before the emitter's start frame; past its life,
// or with instance flags & 3, the emitter's flag bit 0 is cleared instead.  Otherwise the frame
// window job +0x90..+0x94 is clipped to [start, start + life], the start locator job +0xc0 / +0xd0
// is the emitter's local locator (+0x50 / +0x60) under the previous parent (job +0x100 / +0x110),
// the end locator +0xe0 / +0xf0 the emitter's +0x10 / +0x40 under the current parent (+0x120 /
// +0x130), and job +0xb0 the velocity between them (per 1/300 s).  Except for the distance kind
// (definition word +0x196 == 2), which keeps its own, the end locator is stored back as the
// emitter's local one.  The rate scale job +0x98 is 1, or with definition flag bit 15 a fade by
// the distance of the instance to the nearest of the m_pArg points (one, or two when GlobalParams
// m_numEntries != 1) between the ranges +0x1bc..+0x1c0 and +0x1c4..+0x1c8 of the definition.  The
// step frame job +0x9c / +0xa0 is the window start.  Kinds: 1 sub_0c441c0, 2 sub_0c44300, definition
// flag 0x1000000 the stateless update (sub_0c44940, inlined), 3 sub_0c44b90, else sub_0c438e0.
// Roles INFERRED.
uint8_t* sub_0c41330(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut)
{
    const GlobalParams* pGP = pJob->m_gparams;
    const Unk_ParticleInst* pInst = UnkP_PreInst(pJob);
    const uint32_t start = UnkP_EmStart(pEmitter);
    uint32_t frame0 = UnkP_PreFrame90(pJob);
    uint32_t frame1 = UnkP_PreFrame(pJob);
    uint32_t life = 0;
    if ((pGP->m_flags04 & 2) == 0) {
        const float seconds = *(const float*)((const char*)pEmitter + 0x30);
        if (seconds != -1.0f)
            life = (uint32_t)(int64_t)(seconds * 300.0f);
    }
    if (UnkP_PreField2c(pJob) == 0)
        return pOut;
    if ((int32_t)(start - frame1) > 0)
        return pOut;
    const char* pDef = (const char*)pJob->m_pDef;
    const uint64_t stateless = pJob->m_pDef->m_flags & 0x1000000;
    const uint16_t kind = *(const uint16_t*)(pDef + 0x196);
    if (((frame0 - start) >= life && life != 0) || (pInst->m_flags & 3)) {
        *UnkP_EmFlags(pEmitter) &= 0xfffe;
        return pOut;
    }
    frame0 = frame0 > start ? frame0 : start;
    *(uint32_t*)((char*)pJob + 0x90) = frame0;
    if (life != 0) {
        const uint32_t end = start + life;
        frame1 = frame1 <= end ? frame1 : end;
        *(uint32_t*)((char*)pJob + 0x94) = frame1;
    }

    char* pEm = (char*)pEmitter;
    const __m128 prevRot = _mm_loadu_ps(UnkP_PreVec(pJob, 0x110));
    const __m128 prevPos = _mm_loadu_ps(UnkP_PreVec(pJob, 0x100));
    const uint32_t span = frame1 - frame0;
    const __m128 p0 = _mm_add_ps(prevPos, UnkP_QuatRotateFwd(prevRot, _mm_loadu_ps((const float*)(pEm + 0x50))));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0xc0), p0);
    _mm_storeu_ps(UnkP_PreVec(pJob, 0xd0), UnkP_QuatMul(prevRot, _mm_loadu_ps((const float*)(pEm + 0x60))));
    const __m128 curRot = _mm_loadu_ps(UnkP_PreVec(pJob, 0x130));
    const __m128 p1 = _mm_add_ps(UnkP_QuatRotateFwd(curRot, _mm_loadu_ps((const float*)(pEm + 0x10))),
                                 _mm_loadu_ps(UnkP_PreVec(pJob, 0x120)));
    const __m128 r1 = UnkP_QuatMul(curRot, _mm_loadu_ps((const float*)(pEm + 0x40)));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0xe0), p1);
    _mm_storeu_ps(UnkP_PreVec(pJob, 0xf0), r1);
    // INFERRED: the image converts the span as a vector of unsigned ints (same value).
    const __m128 spanF = _mm_set1_ps((float)span);
    const __m128 e = _mm_rcp_ps(spanF);
    const __m128 inv = _mm_add_ps(e, _mm_mul_ps(e, _mm_sub_ps(_mm_setzero_ps(),
                                                              _mm_add_ps(_mm_mul_ps(e, spanF), _mm_set1_ps(-1.0f)))));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0xb0), _mm_mul_ps(_mm_mul_ps(_mm_sub_ps(p1, p0), _mm_set1_ps(300.0f)), inv));
    if (kind != 2) {
        const __m128 q = _mm_loadu_ps(UnkP_PreVec(pJob, 0x110));
        _mm_storeu_ps((float*)(pEm + 0x50), UnkP_QuatRotate(q, _mm_sub_ps(p1, prevPos)));
        const __m128 conj = _mm_xor_ps(q, _mm_castsi128_ps(_mm_setr_epi32((int)0x80000000, (int)0x80000000,
                                                                           (int)0x80000000, 0)));
        _mm_storeu_ps((float*)(pEm + 0x60), UnkP_QuatMul(conj, r1));
    }

    *UnkP_PreVec(pJob, 0x98) = 1.0f;
    if (*(const int16_t*)(pDef + 0x40) < 0) {
        Locator loc;
        if ((((const uint8_t*)pInst)[5] & 8) == 0)
            loc = ((BoundFrame*)((char*)pInst + 0x90))->GetLocatorWs();
        else
            loc = *(const Locator*)((const char*)pInst + 0x130);
        const float* pts = (const float*)pJob->m_pArg;
        __m128 d2 = UnkP_LengthSq3(_mm_sub_ps(loc.m_pos.m, _mm_loadu_ps(pts)));
        if (pGP->m_numEntries != 1)
            d2 = _mm_min_ss(d2, UnkP_LengthSq3(_mm_sub_ps(loc.m_pos.m, _mm_loadu_ps(pts + 4))));
        const float dist = _mm_cvtss_f32(_mm_sqrt_ss(d2));
        const float* r = (const float*)(pDef + 0x1bc);
        float u = (dist - r[0]) / (r[1] - r[0]);
        float v = (dist - r[2]) / (r[3] - r[2]);
        u = u > 0.0f ? u : 0.0f;
        v = v > 0.0f ? v : 0.0f;
        u = u < 1.0f ? u : 1.0f;
        v = v < 1.0f ? v : 1.0f;
        const float fu = (1.0f - u) + u * 0.0f;   // lerp(1, 0, u) as in the image
        const float fv = (1.0f - v) + v * 0.0f;
        *UnkP_PreVec(pJob, 0x98) = fv * fv - fu * fu;
    }
    const uint32_t f0 = UnkP_PreFrame90(pJob);
    *(uint32_t*)((char*)pJob + 0x9c) = f0;
    *(uint32_t*)((char*)pJob + 0xa0) = f0 << 16;
    if (kind == 1)
        return sub_0c441c0(pJob, pEmitter, pOut);
    if (kind == 2)
        return sub_0c44300(pJob, pEmitter, pOut);
    if (stateless != 0)
        return (uint8_t*)sub_0c44940(pJob, (Unk_Particle*)pEmitter, pOut);
    if (kind == 3)
        return sub_0c44b90(pJob, pEmitter, pOut);
    return sub_0c438e0(pJob, pEmitter, pOut);
}

// @func 0x00c419c0
// Flushes the job's working block (callers 0xc40210, 0xc430d0): the payload becomes the particles
// plus, when pTail is given, 0x70 bytes copied from it after them (flag bit 0 of field_08 says
// so); field_2c takes the block's run time in microseconds (low 32 bits of the tick difference to
// job +0x50) and the word +0x2a is cleared.  The new particles from field_68 on are numbered from
// the counter the definition's field_194 names, as in sub_0c41d50 (but nothing at all without a
// counter).  A block with particles or a tail is then copied into the block buffer of m_pArg +0x20
// (job flag 0x10 when full); the record keys are moved by the same distance and the records are
// copied into the buffer of m_pArg +0x28 (flag 0x20 when full).  Roles INFERRED.
void sub_0c419c0(PreupdateJob* pJob, Unk_PartBlock* pBlock, const void* pTail)
{
    const uint32_t ticks = (uint32_t)__rdtsc() - UnkP_PreBlockTicks(pJob);
    pBlock->m_numQwords = (uint16_t)(pBlock->field_0e + (pTail != NULL ? 7 : 0));
    pBlock->field_2c = Unk_TicksToSeconds(ticks) * 1000000.0f;
    *(uint16_t*)((char*)pBlock + 0x2a) = 0;   // high half of field_28
    uint16_t* pFlags = (uint16_t*)&pBlock->field_08;
    *pFlags = (uint16_t)((*pFlags & 0xfffe) | (pTail != NULL ? 1 : 0));
    if (pTail != NULL)
        memcpy(UnkP_BlockTail(pBlock), pTail, 0x70);

    const uint64_t index = pJob->m_pDef->field_194;
    if (index != 0xffff) {
        const uint64_t base = pJob->field_68;
        const uint64_t count = (uint64_t)(pBlock->field_0e - base) / UnkP_PreStride(pJob);
        if (count != 0) {
            uint16_t* pCounters = ((Unk_PartUpdateParams*)pJob->m_pArg)->m_arrays.m_pA;
            volatile int64_t* pLock = UnkP_ArgLock(pJob);
            Unk_SpinLockAcquire(pLock);
            const uint32_t first = pCounters[index];
            pCounters[index] = (uint16_t)(count + first);
            Unk_SpinLockRelease(pLock);
            Unk_Particle* pFirst = (Unk_Particle*)((char*)pBlock + 0x30 + base * 16);
            const uint32_t stride = UnkP_PreStride(pJob);
            for (uint32_t i = 0; i < count; ++i)
                UnkP_At(pFirst, i * stride)->field_08 = (uint16_t)(first + i);
        }
    }

    if (pBlock->field_0e == 0 && (pBlock->field_08 & 1) == 0)
        return;
    const uint64_t size = (uint64_t)pBlock->m_numQwords * 16 + 0x30;
    char* pDst = UnkP_PreBufAlloc(UnkP_ArgBuffer(pJob, 0x20), size);
    if (pDst == NULL) {
        pJob->m_flags |= 0x10;
        return;
    }
    memcpy(pDst, pBlock, size);
    const uint64_t used = pJob->field_80;
    if (used == 0)
        return;
    // Every record's key (+0x08, the particle) follows the block; types 3 and 4 are 0x70 bytes.
    const uint64_t delta = (uint64_t)(pDst - (char*)pBlock);
    uint64_t ofs = 0;
    do {
        Unk_PartVecRec* pRec = (Unk_PartVecRec*)(pJob->field_78 + ofs);
        pRec->field_08 += delta;
        ofs += (uint32_t)(pRec->m_type - 3) < 2 ? 0x70 : 0x30;
    } while (ofs < used);
    char* pRecs = UnkP_PreBufAlloc(UnkP_ArgBuffer(pJob, 0x28), used);
    if (pRecs == NULL) {
        pJob->m_flags |= 0x20;
        return;
    }
    memcpy(pRecs, pJob->field_78, pJob->field_80);
}

// @func 0x00c41d50
// Numbers the particles of a block from field_68 on (every stride-th slot): their
// field_08 takes consecutive values from the counter the definition's field_194 names
// (taken and advanced under the lock of the update parameters).  No counter: from 0.
void sub_0c41d50(PreupdateJob* pJob, Unk_PartBlock* pBlock)
{
    const uint64_t base = pJob->field_68;
    const uint64_t index = pJob->m_pDef->field_194;
    const uint64_t count = (uint64_t)(pBlock->field_0e - base) / UnkP_PreStride(pJob);
    uint32_t first = 0;
    if (index != 0xffff && count != 0) {
        Unk_PartUpdateParams* pParams = (Unk_PartUpdateParams*)pJob->m_pArg;
        // INFERRED: the lock at +0x30 (inside the declaration's padding).
        volatile int64_t* pLock = (volatile int64_t*)((char*)pParams + 0x30);
        uint16_t* pCounters = pParams->m_arrays.m_pA;
        Unk_SpinLockAcquire(pLock);
        first = pCounters[index];
        pCounters[index] = (uint16_t)(count + first);
        Unk_SpinLockRelease(pLock);
    }
    Unk_Particle* pFirst = (Unk_Particle*)((char*)pBlock + 0x30 + base * 16);
    const uint32_t stride = UnkP_PreStride(pJob);
    for (uint32_t i = 0; i < count; ++i)
        UnkP_At(pFirst, i * stride)->field_08 = (uint16_t)(first + i);
}

// Twelve bytes passed by value on the stack by 0xc44e50 (moved here by render-42 for 0xc41e70; INTEGER class: read as a qword and a
// dword [V 0xc44ff5..0xc45012]; the six integer registers are already used).  Contents UNRESOLVED.
struct Unk_PartTriple
{
    uint32_t m_v[3];
};

// ---- render-42: particle move and collision (0xc41e70) ---------------------------------------------
// Defined below (helpers of the 0xc45080 block, the stateless update and the type-4 record).
struct Unk_PartSpawnState;
static inline float UnkP_Rand(uint32_t seed);
static inline uint32_t UnkP_Step(uint32_t seed);
static inline __m128 UnkP_RsqrtNR(__m128 s);
static inline __m128 UnkP_NormOr(__m128 v, __m128 s, __m128 fallback);
static inline __m128 UnkP_Length3(__m128 v);
void sub_0c44a70(PreupdateJob* pJob, Unk_Particle* pPart, Unk_PartSpawnState* pState, const Unk_PartSystemDef* pDef);
void sub_0c44e50(PreupdateJob* pJob, uint64_t key, __m128* pA, __m128* pB, __m128* pC, uint64_t value,
                 Unk_PartTriple t0, Unk_PartTriple t1);

// Sum of the x, y and z lanes in lane 0 (the order of the image).
static inline __m128 UnkP_Sum3(__m128 v)
{
    const __m128 s = _mm_add_ps(v, _mm_permute_ps(v, 0x39));
    return _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)), s);
}
// x, y, z of v with w = 0 (vpblendw 0x3f with zero).
static inline __m128 UnkP_Xyz0(__m128 v)
{
    return _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(), _mm_castps_si128(v), 0x3f));
}

// @func 0x00c41e70
// Moves one particle (caller sub_0c40f30, for flags & 3 == 1); pColl is the definition's +0xf0
// collision parameters (+0x04 bounce, +0x08 friction, +0x0c scatter, +0x10 bounce limit, +0x14
// minimum approach, +0x18 action at the limit).  Flag 8 is cleared; with flag 0x2000 the position
// advances by velocity * dt (dt: job +0x2c, or the window start minus birth with flag 0x40).
// With flag 0x1000 and definition flag bit 20 the move is tested (in world space, rows +0x160..)
// against the plane record of the particle (normal +0x10, distance in w), grown by the radius field
// (layout +0x74): a hit approaching steeply enough sets flag 8, counts a bounce in the record's
// +6 and either reflects the velocity (bounce and friction, a random scatter from the particle
// seed ^ job +0xa4, never into the plane) or, past the limit (1 for record type 0x26 or record
// flag 0x4000), applies the action (0 kill, 1 stop: flags 0x1000 / 0x2000 cleared and zero
// velocity, 2 flag 0x1000 cleared).  The particle is put at the contact point (a type-4 record,
// sub_0c44e50, with definition flag 0x2000 or kind 2) and its velocity rebuilt (rows +0x1a0..).
// Then the kind-5 child emitter at job +0x38 is updated (sub_0c44a70, inlined), kind 3 writes a
// type-5 record every +0x1a0 units of travel and kind 4 every +0x1a0 seconds of age (the trail
// record behind the optional areas), and the position is stored.  A killed particle, one of a
// node mode 2 now farther than the node's +0x80 from m_pArg +0x00, one of a dying instance (flag
// bit 0) or one past its lifespan gets its fade field (layout +0x9c) started (flag 2 / 1.0) or is
// cleared (flag bit 0).  With instance flag 2 a lifespan of -1 becomes 1.  Roles INFERRED.
void sub_0c41e70(PreupdateJob* pJob, Unk_Particle* pPart, const void* pTable)
{
    const char* pColl = (const char*)pTable;
    const Unk_PartDef* pDefS = pJob->m_pDef;
    // BUG (original): pLife is used below without a NULL test.
    float* pLife = UnkP_Field(pPart, pDefS->m_pLayout->m_lifespan);
    const Unk_ParticleInst* pInst = UnkP_PreInst(pJob);
    const uint32_t key = pJob->field_28;
    const uint32_t birth = pPart->m_birth;
    float age = (float)(uint64_t)(uint32_t)(key - birth) / 300.0f;
    uint32_t flags = *(const uint32_t*)&pPart->m_flags;   // with the word at +6 above
    pPart->m_flags = (uint16_t)(flags & 0xfff7);
    const __m128 pos0 = _mm_loadu_ps(pPart->m_data);
    __m128 newPos;
    __m128 vel = _mm_setzero_ps();   // UNRESOLVED: left unset in the image without flag 0x2000
    bool kill = false;
    if ((flags & 0x2000) == 0) {
        newPos = pos0;
    } else {
        const uint32_t dt = (flags & 0x40) ? UnkP_PreFrame90(pJob) - birth : UnkP_PreField2c(pJob);
        vel = _mm_loadu_ps((const float*)((const char*)pPart + 0x20));
        newPos = _mm_add_ps(pos0, _mm_mul_ps(vel, _mm_set1_ps((float)(uint64_t)dt / 300.0f)));
        const uint64_t defFlags = pDefS->m_flags;
        char* pPlane = NULL;
        if ((flags & 0x1000) && (defFlags & 0x100000)) {
            const uint64_t unit = *(const uint8_t*)((const char*)pDefS + 0x48) +
                                  (*(const uint16_t*)((const char*)pDefS + 0x198) == 5 ? 4 : 0);
            pPlane = (char*)pPart + unit * 16;
        }
        if (pPlane != NULL) {
            const float* pRad = UnkP_Field(pPart, *(const uint32_t*)((const char*)pDefS->m_pLayout + 0x74));
            const __m128 rad = _mm_set1_ps(pRad != NULL ? *pRad : 0.0f);
            const __m128 r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x160));
            const __m128 r1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x170));
            const __m128 r2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x180));
            const __m128 n = _mm_loadu_ps((const float*)(pPlane + 0x10));
            const __m128 onPlane = _mm_mul_ps(n, UnkV_Splat3(n));
            const __m128 newW = _mm_add_ps(_mm_loadu_ps(UnkP_PreVec(pJob, 0x190)), UnkP_Xform3(newPos, r0, r1, r2));
            const __m128 sumNew = UnkP_Sum3(_mm_mul_ps(n, _mm_sub_ps(newW, onPlane)));
            if (_mm_movemask_ps(_mm_cmple_ps(UnkV_Splat0(sumNew), rad)) == 0xf) {
                const __m128 velW = UnkP_Xform3(UnkP_Xyz0(vel), r0, r1, r2);
                const __m128 dirW = UnkP_NormOr(velW, UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(velW, velW))),
                                                _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
                const float approach = 0.0f - _mm_cvtss_f32(UnkP_Sum3(_mm_mul_ps(n, dirW)));
                if (approach >= *(const float*)(pColl + 0x14)) {   // jb: NaN does not bounce
                    flags |= 8;
                    pPart->m_flags = (uint16_t)flags;
                    uint32_t seed = (uint16_t)((flags >> 16) ^ pJob->field_a4);   // particle word +6
                    const uint16_t count = (uint16_t)(*(const uint16_t*)(pPlane + 6) + 1);
                    *(uint16_t*)(pPlane + 6) = count;
                    const uint64_t recWord = *(const uint64_t*)(pPlane + 8);
                    const __m128 oldW = _mm_add_ps(_mm_loadu_ps(UnkP_PreVec(pJob, 0x190)), UnkP_Xform3(pos0, r0, r1, r2));
                    const __m128 sumOld = UnkP_Sum3(_mm_mul_ps(n, _mm_sub_ps(oldW, onPlane)));
                    const __m128 span = UnkV_Splat0(_mm_sub_ps(sumNew, sumOld));
                    const __m128 e = _mm_rcp_ps(span);
                    const __m128 inv = _mm_add_ps(e, _mm_mul_ps(e, _mm_sub_ps(_mm_setzero_ps(),
                                                  _mm_add_ps(_mm_mul_ps(span, e), _mm_set1_ps(-1.0f)))));
                    __m128 frac = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), _mm_sub_ps(UnkV_Splat0(sumOld), rad)), inv);
                    frac = _mm_max_ps(_mm_min_ps(frac, _mm_set1_ps(1.0f)), _mm_setzero_ps());
                    const __m128 disp = _mm_mul_ps(_mm_sub_ps(newW, oldW), frac);

                    uint32_t limit = 1;
                    uint32_t action = 0;
                    bool check = true;
                    if ((uint8_t)recWord != 0x26 && (recWord & 0x4000) == 0) {
                        limit = *(const uint32_t*)(pColl + 0x10);
                        if (limit == 0)
                            check = false;
                        else
                            action = *(const uint32_t*)(pColl + 0x18);
                    }
                    __m128 v = velW;
                    if (check && count >= limit) {
                        if (action == 2) {
                            flags &= 0xefff;
                            pPart->m_flags = (uint16_t)flags;
                        } else if (action == 1) {
                            flags &= 0xcfff;
                            pPart->m_flags = (uint16_t)flags;
                            v = _mm_setzero_ps();
                        } else if (action == 0) {
                            kill = true;
                        }
                    } else {
                        // Reflect: tangential part times friction minus normal part times bounce.
                        const __m128 nPart = _mm_mul_ps(n, UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(n, velW))));
                        const __m128 refl = _mm_sub_ps(_mm_mul_ps(_mm_sub_ps(velW, nPart), _mm_set1_ps(*(const float*)(pColl + 8))),
                                                       _mm_mul_ps(nPart, _mm_set1_ps(*(const float*)(pColl + 4))));
                        const float ru = UnkP_Rand(seed);
                        seed = UnkP_Step(seed);
                        const float rv = UnkP_Rand(seed);
                        seed = UnkP_Step(seed);
                        const float rw = UnkP_Rand(seed);
                        __m128 rnd = _mm_setr_ps(ru, rv, rw, rv);
                        rnd = _mm_add_ps(_mm_add_ps(rnd, rnd), _mm_set1_ps(-1.0f));
                        const __m128 yAxis = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                        __m128 scat = UnkP_NormOr(rnd, UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(rnd, rnd))), yAxis);
                        scat = _mm_mul_ps(scat, _mm_set1_ps(*(const float*)(pColl + 0xc)));
                        const __m128 len = UnkP_Length3(refl);
                        const __m128 sum = _mm_add_ps(refl, _mm_mul_ps(scat, len));
                        v = _mm_mul_ps(UnkP_NormOr(sum, UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(sum, sum))), yAxis), len);
                        const __m128 into = UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(n, v)));
                        if (_mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), into)) != 0xf)
                            v = _mm_sub_ps(v, _mm_mul_ps(n, into));
                    }
                    const __m128 contact = _mm_add_ps(oldW, disp);
                    pDefS = pJob->m_pDef;
                    if ((pDefS->m_flags & 0x2000) || *(const uint16_t*)((const char*)pDefS + 0x198) == 2) {
                        Unk_PartTriple t0, t1;
                        memcpy(&t0, pPlane + 0x20, sizeof(t0));
                        memcpy(&t1, pPlane + 0x30, sizeof(t1));
                        __m128 a = contact, b = n, c = v;
                        sub_0c44e50(pJob, (uint64_t)pPart, &a, &b, &c, recWord, t0, t1);
                    }
                    const __m128 m0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1a0));
                    const __m128 m1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1b0));
                    const __m128 m2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1c0));
                    vel = UnkP_Xform3(UnkP_Xyz0(v), m0, m1, m2);
                    _mm_storeu_ps((float*)((char*)pPart + 0x20), vel);
                    newPos = _mm_add_ps(UnkP_Xform3(contact, m0, m1, m2), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1d0)));
                }
            }
        }
    }

    // Child emitter of a kind-5 definition (UpdateStatelessEmitter, inlined).
    const Unk_PartSystemDef* pChild = *(const Unk_PartSystemDef* const*)((const char*)pJob + 0x38);
    if (pChild != NULL) {
        const char* pDef = (const char*)pJob->m_pDef;
        Unk_PartSpawnState* pState = NULL;   // BUG (original): used without a test for other kinds
        if (*(const uint16_t*)(pDef + 0x198) == 5)
            pState = (Unk_PartSpawnState*)((char*)pPart + (uint64_t)*(const uint8_t*)(pDef + 0x48) * 16);
        sub_0c44a70(pJob, pPart, pState, pChild);
    }

    const char* pDef = (const char*)pJob->m_pDef;
    const uint64_t defFlags = *(const uint64_t*)(pDef + 0x40);
    const float spacing = *(const float*)(pDef + 0x1a0);
    float* pTrail = NULL;   // BUG (original): kinds 3 / 4 use it without definition flag bit 20
    if (defFlags & 0x100000) {
        const uint64_t base = *(const uint16_t*)(pDef + 0x198) == 5 ? 0x80 : 0x40;
        uint64_t extra = 0;
        if (defFlags & 8)
            extra = (uint32_t)((*(const uint8_t*)(pDef + 0x131) << 4) + 0x3f) & 0x1ff0;
        pTrail = (float*)((char*)pPart + (((extra + base) >> 4) + *(const uint8_t*)(pDef + 0x48)) * 16);
    }
    uint16_t kind = *(const uint16_t*)(pDef + 0x198);
    if (kind == 3) {
        __m128 last = _mm_setr_ps(pTrail[0], pTrail[1], pTrail[2], pTrail[1]);
        if (spacing != 0.0f) {
            const __m128 d = _mm_sub_ps(newPos, last);
            const __m128 dn = _mm_mul_ps(d, UnkP_RsqrtNR(UnkV_Splat0(UnkP_Sum3(_mm_mul_ps(d, d)))));
            float dist = _mm_cvtss_f32(UnkP_Sum3(_mm_mul_ps(d, dn)));
            if (dist > spacing) {
                const __m128 step = _mm_mul_ps(_mm_set1_ps(spacing), dn);
                const __m128 v0 = UnkP_Xyz0(vel);
                do {
                    last = _mm_add_ps(step, last);
                    const __m128 r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x160));
                    const __m128 r1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x170));
                    const __m128 r2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x180));
                    float a[4], b[4];
                    _mm_storeu_ps(a, _mm_add_ps(UnkP_Xform3(last, r0, r1, r2), _mm_loadu_ps(UnkP_PreVec(pJob, 0x190))));
                    _mm_storeu_ps(b, UnkP_Xform3(v0, r0, r1, r2));
                    pJob->sub_0c44dd0((uint64_t)pPart, a, b);
                    dist -= spacing;
                } while (dist > spacing);
                kind = *(const uint16_t*)((const char*)pJob->m_pDef + 0x198);
            }
        }
        pTrail[0] = _mm_cvtss_f32(last);
        pTrail[1] = _mm_cvtss_f32(UnkV_Splat1(last));
        pTrail[2] = _mm_cvtss_f32(UnkV_Splat2(last));
    }
    if (kind == 4 && spacing != 0.0f && age - pTrail[0] > spacing) {
        const __m128 r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x160));
        const __m128 r1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x170));
        const __m128 r2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x180));
        float a[4], b[4];
        _mm_storeu_ps(a, _mm_add_ps(UnkP_Xform3(newPos, r0, r1, r2), _mm_loadu_ps(UnkP_PreVec(pJob, 0x190))));
        _mm_storeu_ps(b, UnkP_Xform3(UnkP_Xyz0(vel), r0, r1, r2));
        pJob->sub_0c44dd0((uint64_t)pPart, a, b);
        pTrail[0] = age;
    }

    pDef = (const char*)pJob->m_pDef;
    const Unk_PartFieldNode* pNode = ((const Unk_PartSystemDef*)pDef)->field_e8;
    if (pNode->m_mode == 2) {
        const __m128 w = _mm_add_ps(UnkP_Xform3(newPos, _mm_loadu_ps(UnkP_PreVec(pJob, 0x160)),
                                                _mm_loadu_ps(UnkP_PreVec(pJob, 0x170)),
                                                _mm_loadu_ps(UnkP_PreVec(pJob, 0x180))),
                                    _mm_loadu_ps(UnkP_PreVec(pJob, 0x190)));
        const float dist = _mm_cvtss_f32(UnkP_Length3(_mm_sub_ps(_mm_loadu_ps((const float*)pJob->m_pArg), w)));
        if (dist > *(const float*)((const char*)pNode + 0x80))
            kill = true;
    }
    _mm_storeu_ps(pPart->m_data, newPos);
    if (kill || (pInst->m_flags & 1) || (*pLife != -1.0f && age > *pLife)) {
        const Unk_PartDef* pD = (const Unk_PartDef*)pDef;
        float* pFade = UnkP_Field(pPart, pD->m_pLayout->m_scale);
        if (pFade == NULL) {
            pPart->m_flags04 &= 0xfe;
        } else if ((pD->m_flags & 8) && pD->field_140 != 0.0f) {
            pPart->m_flags04 |= 2;
            *pFade = 1.0f;
        } else {
            const float rate = pD->field_54;
            const uint32_t on = rate != 0.0f ? 1 : 0;
            pPart->m_flags = (uint16_t)((pPart->m_flags & (on + 0xfffe)) | (on * 2));
            if (rate != 0.0f)
                *pFade = 1.0f;
        }
    }
    if ((pInst->m_flags & 2) && *pLife == -1.0f)
        *pLife = 1.0f;
}

// v rotated by the quaternion q (x, y, z, w): v + 2 (w c + q x c), c = q x v, with
// the shuffled cross products of the image.
static inline __m128 UnkP_QuatRotate(__m128 q, __m128 v)
{
    const __m128 c = _mm_sub_ps(_mm_mul_ps(v, _mm_permute_ps(q, 9)), _mm_mul_ps(q, _mm_permute_ps(v, 9)));
    const __m128 cs = _mm_permute_ps(c, 9);
    const __m128 wc = _mm_mul_ps(UnkV_Splat3(q), cs);
    __m128 t = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(q, c), 9), _mm_mul_ps(q, _mm_permute_ps(cs, 9)));
    t = _mm_add_ps(wc, _mm_permute_ps(t, 9));
    return _mm_add_ps(v, _mm_add_ps(t, t));
}

// @func 0x00c42dc0
// Appends a 0x30-byte record of type 'type' (low 4 bits) for a particle: the current
// block's slot count and root slot, the definition's field_20, the particle, and its
// position and velocity taken to world space (job rows +0x160) and then into the
// space of the instance locator at +0x110 (translation) / +0x120 (rotation).  Nothing
// when the record buffer is full.
void sub_0c42dc0(PreupdateJob* pJob, uint32_t type, Unk_Particle* pPart)
{
    const uint64_t pos = pJob->field_80;
    if (pos + 0x30 > pJob->field_88)
        return;
    Unk_PartVecRec* pRec = (Unk_PartVecRec*)(pJob->field_78 + pos);
    pJob->field_80 = pos + 0x30;

    const __m128 r0 = _mm_loadu_ps(UnkP_PreXform(pJob, 0));
    const __m128 r1 = _mm_loadu_ps(UnkP_PreXform(pJob, 1));
    const __m128 r2 = _mm_loadu_ps(UnkP_PreXform(pJob, 2));
    const __m128 p = _mm_loadu_ps(pPart->m_data);
    __m128 world = _mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(p)), _mm_mul_ps(UnkV_Splat1(p), r1));
    world = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), r2), world), _mm_loadu_ps(UnkP_PreXform(pJob, 3)));
    // xyz of the second vector, w = 0.
    const __m128 v = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(),
                                                      _mm_loadu_si128((const __m128i*)&pPart->m_data[4]), 0x3f));
    __m128 vel = _mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(v)), _mm_mul_ps(r1, UnkV_Splat1(v)));
    vel = _mm_add_ps(_mm_mul_ps(r2, UnkV_Splat2(v)), vel);

    const char* pInst = (const char*)UnkP_PreInst(pJob);
    const __m128 q = _mm_loadu_ps((const float*)(pInst + 0x120));
    const __m128 d = _mm_sub_ps(world, _mm_loadu_ps((const float*)(pInst + 0x110)));
    pRec->m_type = type;
    pRec->field_02 = pJob->field_60->m_slot;
    pRec->m_slots = pJob->field_60->field_14;
    pRec->field_04 = pJob->m_pDef->field_20;
    pRec->field_08 = (uint64_t)pPart;
    _mm_storeu_ps(pRec->field_10, UnkP_QuatRotate(q, d));
    _mm_storeu_ps(pRec->field_20, UnkP_QuatRotate(q, vel));
}

// Spawn state of a stateless emitter: last spawn time (frames << 16) and a random
// seed.  [V] 0xc44a70 (+0x04, +0x0a); in 0xc44940 it sits at +0x30 of the particle.
// File-local (no other TU touches it).
struct Unk_PartSpawnState
{
    uint32_t pad_00;
    uint32_t m_last;   // +0x04
    uint16_t pad_08;
    uint16_t m_seed;   // +0x0a
};

// @func 0x00c44940
// UpdateStatelessEmitter (assert __FUNCTION__) for the particle's own spawn state at
// +0x30 and the job's definition: marks the particle (flag 4), then advances the last
// spawn time by the spawn period (300 << 16 / spawn rate, at least 1) while it is
// behind the job frame and the remaining delay exceeds the definition's spawn delay,
// stepping the seed once per period.  Returns pRet unchanged.  INFERRED: the type of
// pRet (passed through in rdx).
void* sub_0c44940(PreupdateJob* pJob, Unk_Particle* pPart, void* pRet)
{
    Unk_PartSpawnState* pState = (Unk_PartSpawnState*)((char*)pPart + 0x30);
    pPart->m_flags |= 4;
    const Unk_PartSystemDef* pDef = (const Unk_PartSystemDef*)pJob->m_pDef;
    const float spawnRate = pDef->field_60;
    const float delay = pDef->field_e8->field_04;
    const float rampIdx = 9223372036854775808.0f;   // 2^63: values from here on name curves
    RECON_ASSERT(spawnRate < rampIdx, "spawnRate < rampIdx", PARTICLE_PREUPDATE_FILE, "UpdateStatelessEmitter",
                 0x45b);
    const uint32_t period = (uint32_t)(19660800.0f / spawnRate);
    const uint32_t step = period != 0 ? period : 1;
    const uint32_t now = UnkP_PreFrame(pJob) << 16;
    uint32_t last = pState->m_last;
    uint32_t delta = now - last;
    if ((int32_t)delta > 0) {
        const uint32_t minDelta = (uint32_t)(delay * 300.0f) << 16;
        if ((int32_t)(delta - minDelta) > 0) {
            uint16_t seed = pState->m_seed;
            do {
                last += step;
                delta = delta > step ? delta - step : 0;
                seed = (uint16_t)(seed * 0x6255 + 0x3619);
            } while ((int32_t)(now - last) > 0 && (int32_t)(delta - minDelta) > 0);
            pState->m_seed = seed;
        }
    }
    pState->m_last = last;
    return pRet;
}

// @func 0x00c44a70
// UpdateStatelessEmitter (assert __FUNCTION__) for a separate spawn state and
// definition: the same advance as sub_0c44940, with the two loop conditions in the
// other order; the particle flag is set with a byte store.
void sub_0c44a70(PreupdateJob* pJob, Unk_Particle* pPart, Unk_PartSpawnState* pState, const Unk_PartSystemDef* pDef)
{
    pPart->m_flags04 |= 4;
    const float spawnRate = pDef->field_60;
    const uint32_t minDelta = (uint32_t)(pDef->field_e8->field_04 * 300.0f) << 16;
    const float rampIdx = 9223372036854775808.0f;
    RECON_ASSERT(spawnRate < rampIdx, "spawnRate < rampIdx", PARTICLE_PREUPDATE_FILE, "UpdateStatelessEmitter",
                 0x45b);
    const uint32_t period = (uint32_t)(19660800.0f / spawnRate);
    const uint32_t step = period != 0 ? period : 1;
    const uint32_t now = UnkP_PreFrame(pJob) << 16;
    uint32_t last = pState->m_last;
    uint32_t delta = now - last;
    if ((int32_t)(delta - minDelta) > 0 && (int32_t)delta > 0) {
        uint16_t seed = pState->m_seed;
        do {
            last += step;
            delta = delta > step ? delta - step : 0;
            seed = (uint16_t)(seed * 0x6255 + 0x3619);
        } while ((int32_t)(delta - minDelta) > 0 && (int32_t)(now - last) > 0);
        pState->m_seed = seed;
    }
    pState->m_last = last;
}

// Defined below (0xc430d0, render-42): spawns one particle; register use from the two callers below
// [V 0xc442d3, 0xc44c95]; the bool result is tested by 0xc44b90.  Roles INFERRED.
bool sub_0c430d0(PreupdateJob* pJob, void* pEmitter, Unk_PartFieldState* pState, uint8_t** ppOut,
                 const __m128* pVec);

// Evaluation context of an emitter (the same three times as in particle-node-state.cpp).
static inline void UnkP_EmContext(Unk_PartEvalCtxView* pCtx, const PreupdateJob* pJob, const void* pEm)
{
    const float t = (float)(uint64_t)(uint32_t)(UnkP_PreFrame90(pJob) - UnkP_EmStart(pEm)) / 300.0f;
    pCtx->m_t2 = t;
    pCtx->m_t0 = t;
    pCtx->m_t1 = (float)(uint64_t)UnkP_PreField2c(pJob) / 300.0f;
    pCtx->m_pDef = (Unk_PartSystemDef*)pJob->m_pDef;
    pCtx->m_pInst = UnkP_PreInst(pJob);
    pCtx->m_seed = UnkP_EmSeed(pEm);
}

// @func 0x00c42f60
// Spawns one particle from an emitter (callers 0xc438e0, 0xc44300): the node is evaluated at
// (job +0x9c - start) / 300 (third time 0), 0xc430d0 spawns, and the emitter word +0x34 is put
// back afterwards.  On success bit 10 of the particle's word +0x34 is set when 'keep' is false,
// and bits 11 and 13 are cleared (mask 0xd7ff); with 'keep' the word is unchanged.  Then the
// instance's world locator is read (BoundFrame::GetLocatorWs on +0x90, or the cached +0x130 /
// +0x140 when the instance byte +5 bit 3 is set) and not used [V 0xc4306f..0xc430af].
// Returns the output pointer.  Roles INFERRED.
uint8_t* sub_0c42f60(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut, bool keep)
{
    uint8_t* out = pOut;
    const __m128 vec = UnkP_PreVecB0(pJob);
    const uint32_t saved = *(const uint32_t*)((const char*)pEmitter + 0x34);
    Unk_PartEvalCtxView ctx;
    ctx.m_t0 = (float)(uint64_t)(uint32_t)(*(const uint32_t*)((const char*)pJob + 0x9c) - UnkP_EmStart(pEmitter)) / 300.0f;
    ctx.m_t1 = (float)(uint64_t)UnkP_PreField2c(pJob) / 300.0f;
    ctx.m_t2 = 0.0f;
    ctx.m_pDef = (Unk_PartSystemDef*)pJob->m_pDef;
    ctx.m_pInst = UnkP_PreInst(pJob);
    ctx.m_seed = UnkP_EmSeed(pEmitter);
    Unk_PartFieldState state;
    sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);
    __m128 v = vec;
    const bool ok = sub_0c430d0(pJob, pEmitter, &state, &out, &v);
    *(uint32_t*)((char*)pEmitter + 0x34) = saved;
    if (!ok)
        return out;
    const uint32_t idx = *(const uint16_t*)(out + 0xe) - UnkP_PreStride(pJob);
    uint16_t* pWord = (uint16_t*)(out + (uint64_t)idx * 16 + 0x34);
    *pWord = (uint16_t)((*pWord & (keep ? 0xffff : 0xd7ff)) | ((keep ? 0u : 1u) << 10));
    uint8_t* pInst = (uint8_t*)UnkP_PreInst(pJob);
    Locator loc;
    if ((pInst[5] & 8) == 0)
        loc = ((BoundFrame*)(pInst + 0x90))->GetLocatorWs();
    else
        loc = *(const Locator*)(pInst + 0x130);   // +0x130 position, +0x140 rotation
    (void)loc;
    return out;
}

// Defined below (0xc43cb0): rate factor of a mode-2 emitter node.  [V] rdi, rsi, rdx; xmm0 result.
float sub_0c43cb0(PreupdateJob* pJob, const Unk_PartFieldNode* pNode, Unk_PartFieldState* pState);

// Field-mode table of 0xc430d0 (0x14f41e0, three 16-byte entries {function, this adjustment}: the
// layout of a pointer to member function).  INFERRED: members of PreupdateJob in the original; the
// three entries are written as the free functions they are reconstructed as.
bool sub_0c45080(void* pObj, void* a, void* b, void* c, void* d);   // defined below
struct Unk_PartModeFn
{
    bool (*m_fn)(void* pObj, void* a, void* b, void* c, void* d);
    int64_t m_adj;
};
static const Unk_PartModeFn g_14f41e0[3] = {
    { sub_0c45020, 0 },
    { sub_0c45050, 0 },
    { sub_0c45080, 0 },
};

// @func 0x00c430d0
// Spawns one particle for an emitter (callers 0xc42f60, 0xc438e0, 0xc441c0, 0xc44300, 0xc44b90).
// When the working block has no room for another particle plus the 0x70-byte tail, it is flushed
// (sub_0c419c0 without tail) and restarted from its header (sub_0c40ee0, inlined), and *ppOut
// follows.  The new slot (stride units, cleared) gets the step frame (job +0x9c) as birth, flags
// 0x2841 (0x2851 for definition kind +0x198 == 1) plus definition flags bit 12 -> 0x20 and bit 20
// -> 0x1000, the emitter's counter (+0x08) and seed (+0x3a); then the definition's node mode
// selects g_14f41e0 to initialise it (context: age at the step frame, instance time; the seed slot
// of the context is not written).  Failure: the slot is given back, the emitter seed steps, false.
// Success: the optional per-particle records of the definition (flag 8: a world position record
// at byte +0x48 plus offsets; kind 5: lifespan / seeds; flag 0x100000: a plane record; flag 0x40000:
// *pVec scaled by +0x5c added to the velocity; flag 0x800: a type-0 record, sub_0c42dc0; +0x1a0 != 0
// with kind 3 / 4: a type-5 record, PreupdateJob::sub_0c44dd0), block flag 0x20, the emitter's
// spawn time (+0x34 = job +0xa0), counter and seed advance.  Returns true.  Roles INFERRED.
bool sub_0c430d0(PreupdateJob* pJob, void* pEmitter, Unk_PartFieldState* pState, uint8_t** ppOut,
                 const __m128* pVec)
{
    const char* pDef = (const char*)pJob->m_pDef;
    const Unk_PartFieldNode* pNode = ((const Unk_PartSystemDef*)pJob->m_pDef)->field_e8;
    const uint32_t defFlags = (uint32_t)pJob->m_pDef->m_flags;
    const uint16_t kind = *(const uint16_t*)(pDef + 0x198);
    char* pEm = (char*)pEmitter;
    Unk_PartBlock* pBlock = (Unk_PartBlock*)*ppOut;
    uint32_t slots = pBlock->field_0e;
    if (slots + UnkP_PreStride(pJob) > (uint32_t)pBlock->m_numQwords - 7) {
        sub_0c419c0(pJob, pBlock, NULL);
        sub_0c40ee0(pJob, pBlock, true);
        pBlock = pJob->field_70;
        *ppOut = (uint8_t*)pBlock;
        slots = 0;
    }
    const uint32_t stride = UnkP_PreStride(pJob);
    pBlock->field_0e = (uint16_t)(slots + stride);
    Unk_Particle* pPart = (Unk_Particle*)((char*)pBlock + 0x30 + (uint64_t)slots * 16);
    memset(pPart, 0, stride << 4);
    const uint32_t birth = *(const uint32_t*)((const char*)pJob + 0x9c);
    pPart->m_birth = birth;
    pPart->m_flags = (uint16_t)((kind == 1 ? 0x2851 : 0x2841) | ((defFlags >> 7) & 0x20) | ((defFlags >> 8) & 0x1000));
    pPart->field_08 = *(const uint16_t*)(pEm + 8);
    *(uint16_t*)((char*)pPart + 6) = *(const uint16_t*)(pEm + 0x3a);
    Unk_PartEvalCtxView ctx;
    ctx.m_t0 = (float)(uint64_t)(uint32_t)(birth - UnkP_EmStart(pEmitter)) / 300.0f;
    ctx.m_t2 = 0.0f;
    ctx.m_t1 = (float)(uint64_t)UnkP_PreField2c(pJob) / 300.0f;
    ctx.m_pDef = (Unk_PartSystemDef*)pJob->m_pDef;
    ctx.m_pInst = UnkP_PreInst(pJob);
    // UNRESOLVED: ctx.m_seed (+0x20) is left unwritten by the image.
    const Unk_PartModeFn& fn = g_14f41e0[pNode->m_mode];
    if (!fn.m_fn((char*)pJob + fn.m_adj, pPart, (void*)pNode, pState, &ctx)) {
        pBlock->field_0e = (uint16_t)(pBlock->field_0e - UnkP_PreStride(pJob));
        uint16_t* pSeed = (uint16_t*)(pEm + 0x3a);
        *pSeed = (uint16_t)(*pSeed * 0x6255 + 0x3619);
        return false;
    }

    pDef = (const char*)pJob->m_pDef;
    uint64_t flags = pJob->m_pDef->m_flags;
    const uint8_t base = *(const uint8_t*)(pDef + 0x48);   // Unk_PartDef::field_48, 16-byte units
    if (flags & 8) {
        const uint64_t unit = ((((flags >> 14) & 0x40) + (*(const uint16_t*)(pDef + 0x198) == 5 ? 0x40 : 0)) >> 4) + base;
        char* pRec = (char*)pPart + unit * 16;
        const __m128 p = _mm_loadu_ps(pPart->m_data);
        const __m128 w = _mm_add_ps(UnkP_Xform3(p, _mm_loadu_ps(UnkP_PreVec(pJob, 0x220)),
                                                _mm_loadu_ps(UnkP_PreVec(pJob, 0x230)),
                                                _mm_loadu_ps(UnkP_PreVec(pJob, 0x240))),
                                    _mm_loadu_ps(UnkP_PreVec(pJob, 0x250)));
        *(uint32_t*)(pRec + 0x00) = *(const uint8_t*)(pDef + 0x131);
        *(uint32_t*)(pRec + 0x04) = *(const uint32_t*)(pDef + 0x134);
        *(uint32_t*)(pRec + 0x08) = *(const uint32_t*)(pDef + 0x144);
        *(uint32_t*)(pRec + 0x0c) = *(const uint32_t*)(pDef + 0x148);
        *(uint32_t*)(pRec + 0x14) = 1;
        *(uint32_t*)(pRec + 0x10) = 0;
        _mm_storeu_ps((float*)(pRec + 0x18), _mm_setzero_ps());
        *(uint64_t*)(pRec + 0x28) = 0;
        _mm_storeu_ps((float*)(pRec + 0x30), w);
        _mm_storeu_ps((float*)(pRec + 0x40), w);
        pDef = (const char*)pJob->m_pDef;
    }
    const uint16_t kind2 = *(const uint16_t*)(pDef + 0x198);
    if (kind2 == 5) {
        const uint32_t life = pJob->m_pDef->m_pLayout->m_lifespan;
        const uint8_t unit = *(const uint8_t*)(pDef + 0x48);
        const uint16_t seed = *(const uint16_t*)((const char*)pPart + 6);
        char* pRec = (char*)pPart + (uint64_t)unit * 16;
        *(uint32_t*)(pRec + 0) = *(const uint32_t*)&pPart->m_data[life];
        *(uint32_t*)(pRec + 4) = pPart->m_birth << 16;
        *(uint16_t*)(pRec + 8) = (uint16_t)(seed * 0x6255 - 0x6792);
        *(uint16_t*)(pRec + 0xa) = (uint16_t)(seed * 0x3039 + 0x50f4);
    }
    pBlock->field_09 |= 0x20;
    *(uint32_t*)(pEm + 0x34) = *(const uint32_t*)((const char*)pJob + 0xa0);
    ++*(uint16_t*)(pEm + 8);
    uint16_t* pSeed = (uint16_t*)(pEm + 0x3a);
    *pSeed = (uint16_t)(*pSeed * 0x6255 + 0x3619);
    flags = pJob->m_pDef->m_flags;
    if (flags & 0x100000) {
        __m128 plane;
        if (flags & 0x80000) {
            plane = _mm_setr_ps(0.0f, 1.0f, 0.0f, -175.0f);
        } else {
            const __m128 src = _mm_loadu_ps((const float*)(*(const char* const*)(pDef + 0xf0) + 0x20));
            const __m128 d = UnkV_Splat3(src);
            const __m128 n = UnkP_Xform3(_mm_blend_ps(src, _mm_setzero_ps(), 8), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1e0)),
                                         _mm_loadu_ps(UnkP_PreVec(pJob, 0x1f0)), _mm_loadu_ps(UnkP_PreVec(pJob, 0x200)));
            const __m128 m = _mm_mul_ps(n, _mm_loadu_ps(UnkP_PreVec(pJob, 0x210)));
            __m128 dot = _mm_add_ps(m, _mm_permute_ps(m, 0x39));
            dot = UnkV_Splat0(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(m), 1)), dot));
            plane = _mm_blend_ps(n, _mm_add_ps(d, dot), 8);
        }
        const uint64_t unit = *(const uint8_t*)(pDef + 0x48) + (kind2 == 5 ? 4 : 0);
        char* pRec = (char*)pPart + unit * 16;
        *(uint32_t*)(pRec + 0) = 0xffffffff;
        *(uint16_t*)(pRec + 4) = 0;
        *(uint16_t*)(pRec + 6) = 0;
        _mm_storeu_ps((float*)(pRec + 0x10), plane);
        *(uint64_t*)(pRec + 0x20) = 0;
        *(uint32_t*)(pRec + 0x28) = 0;
        pDef = (const char*)pJob->m_pDef;
        flags = pJob->m_pDef->m_flags;
    }
    if (flags & 0x40000) {
        const __m128 v = _mm_blend_ps(_mm_mul_ps(_mm_set1_ps(*(const float*)(pDef + 0x5c)), *pVec), _mm_setzero_ps(), 8);
        const __m128 w = UnkP_Xform3(v, _mm_loadu_ps(UnkP_PreVec(pJob, 0x1a0)), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1b0)),
                                     _mm_loadu_ps(UnkP_PreVec(pJob, 0x1c0)));
        float* pVel = (float*)((char*)pPart + 0x20);
        _mm_storeu_ps(pVel, _mm_add_ps(w, _mm_loadu_ps(pVel)));
    }
    if (flags & 0x800) {
        sub_0c42dc0(pJob, 0, pPart);
        pDef = (const char*)pJob->m_pDef;
    }
    if (*(const float*)(pDef + 0x1a0) == 0.0f)
        return true;
    const uint64_t flags2 = *(const uint64_t*)(pDef + 0x40);
    const uint16_t kind3 = *(const uint16_t*)(pDef + 0x198);
    float* pDst = NULL;
    if (flags2 & 0x100000) {
        const uint64_t base2 = kind3 == 5 ? 0x80 : 0x40;
        uint64_t extra = 0;
        if (flags2 & 8)
            extra = (uint32_t)((*(const uint8_t*)(pDef + 0x131) << 4) + 0x3f) & 0x1ff0;
        pDst = (float*)((char*)pPart + (((extra + base2) >> 4) + *(const uint8_t*)(pDef + 0x48)) * 16);
    }
    // BUG (original): without definition flag 0x100000 pDst stays NULL and kinds 3 / 4 store through it.
    if (kind3 == 4) {
        *(uint32_t*)pDst = 0;
    } else if (kind3 == 3) {
        pDst[0] = pPart->m_data[0];
        pDst[1] = pPart->m_data[1];
        pDst[2] = pPart->m_data[2];
    } else {
        return true;
    }
    const __m128 r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x160));
    const __m128 r1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x170));
    const __m128 r2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x180));
    const __m128 vel = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(),
                                                        _mm_loadu_si128((const __m128i*)((char*)pPart + 0x20)), 0x3f));
    float a[4], b[4];
    _mm_storeu_ps(a, _mm_add_ps(UnkP_Xform3(_mm_loadu_ps(pPart->m_data), r0, r1, r2), _mm_loadu_ps(UnkP_PreVec(pJob, 0x190))));
    _mm_storeu_ps(b, UnkP_Xform3(vel, r0, r1, r2));
    pJob->sub_0c44dd0((uint64_t)pPart, a, b);
    return true;
}

// @func 0x00c438e0
// Interpolated rate emitter (caller 0xc41330): marks the emitter active and walks the frames from
// job +0x90 to +0x94 in 16.16 fixed point.  Each step evaluates the definition's node at the mid
// point between the step and the end (the instance time in m_t1), takes the rate
// max(state +0x40, 0) * job +0x98 (times 0.001 * sub_0c43cb0 for a node of mode 2) and the spawn
// period 300 << 16 / rate; the step position (after the carry of emitter +0x34 is used up) places
// the spawn between the locators job +0xc0 / +0xd0 and +0xe0 / +0xf0 (lerp and sub_0cd19b0) into
// job +0x140 / +0x150, the step frame into +0x9c / +0xa0, and 0xc430d0 spawns (bit 9 of the
// particle word +0x34 on the first spawn of a newly active emitter).  A zero rate stops the walk,
// puts the end frame into the emitter's +0x34 and clears its active flag.  At the end, an emitter
// with flag bit 0 whose definition has bit 4 of +0x40 spawns once more through 0xc42f60 (with
// 'keep' when the rate is 0), unless the last step was a first spawn at rate 0 or nothing was
// walked.  Returns the output pointer.  Roles INFERRED.
uint8_t* sub_0c438e0(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut)
{
    uint8_t* out = pOut;
    const uint16_t flags = *UnkP_EmFlags(pEmitter);
    const uint32_t frame0 = UnkP_PreFrame90(pJob);
    const uint32_t frame1 = UnkP_PreFrame(pJob);
    const uint32_t emLast = *(const uint32_t*)((const char*)pEmitter + 0x34);
    *UnkP_EmFlags(pEmitter) = flags | 4;
    const uint32_t age = frame0 - UnkP_EmStart(pEmitter);
    const uint32_t span = (frame1 - frame0) << 16;
    Unk_PartEvalCtxView ctx;
    ctx.m_pDef = (Unk_PartSystemDef*)pJob->m_pDef;
    ctx.m_t2 = 0.0f;
    ctx.m_t0 = 0.0f;
    ctx.m_t1 = (float)(uint64_t)UnkP_PreField2c(pJob) / 300.0f;
    ctx.m_pInst = UnkP_PreInst(pJob);
    ctx.m_seed = UnkP_EmSeed(pEmitter);
    bool spawnEnd = false;
    bool keep = false;
    if (span != 0) {
        const float tEnd = (float)(uint64_t)((span >> 16) + age) / 300.0f;
        const float spanF = (float)(uint64_t)span;
        uint32_t carry = (frame0 << 16) - emLast;
        uint32_t pos = 0;
        bool fresh = (flags & 4) == 0;
        bool first;
        float rate;
        Unk_PartFieldState state;
        do {
            first = fresh;
            const float t = ((float)(uint64_t)((pos >> 16) + age) / 300.0f + tEnd) * 0.5f;
            ctx.m_t2 = t;
            ctx.m_t0 = t;
            sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);
            rate = (state.field_40 > 0.0f ? state.field_40 : 0.0f) * UnkP_PreRate98(pJob);
            float n = rate;
            const Unk_PartFieldNode* pNode = ((const Unk_PartSystemDef*)pJob->m_pDef)->field_e8;
            if (pNode->m_mode == 2)
                n = sub_0c43cb0(pJob, pNode, &state) * 0.001f * rate;
            if (n == 0.0f) {
                *(uint32_t*)((char*)pEmitter + 0x34) = UnkP_PreFrame(pJob) << 16;
                *(uint8_t*)UnkP_EmFlags(pEmitter) &= 0xfb;
                break;
            }
            const float period = 19660800.0f / n;
            if (!first && (float)(uint64_t)(carry + span - pos) < period)
                break;
            if (!first) {
                const uint32_t step = (uint32_t)(int64_t)period;
                pos += step > carry ? step - carry : 0;
                carry = 0;
            }
            const __m128 frac = _mm_set1_ps((float)(uint64_t)pos / spanF);
            const __m128 p0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xc0));
            const __m128 p1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xe0));
            const __m128 p = _mm_add_ps(p0, _mm_mul_ps(frac, _mm_sub_ps(p1, p0)));
            const Unk_Vec4 r0(_mm_loadu_ps(UnkP_PreVec(pJob, 0xd0)));
            const Unk_Vec4 r1(_mm_loadu_ps(UnkP_PreVec(pJob, 0xf0)));
            const Unk_Vec4 rot = sub_0cd19b0(r0, r1, Unk_Vec4(frac));
            _mm_storeu_ps(UnkP_PreVec(pJob, 0x140), p);
            _mm_storeu_ps(UnkP_PreVec(pJob, 0x150), rot.m);
            const uint32_t f0 = UnkP_PreFrame90(pJob);
            *(uint32_t*)((char*)pJob + 0x9c) = (pos >> 16) + f0;
            *(uint32_t*)((char*)pJob + 0xa0) = (f0 << 16) + pos;
            __m128 v = UnkP_PreVecB0(pJob);
            if (sub_0c430d0(pJob, pEmitter, &state, &out, &v)) {
                const uint32_t idx = *(const uint16_t*)(out + 0xe) - UnkP_PreStride(pJob);
                *(uint16_t*)(out + (uint64_t)idx * 16 + 0x34) |= (uint16_t)((first ? 1u : 0u) << 9);
            }
            fresh = false;
        } while (span > pos);
        spawnEnd = rate != 0.0f || !first;
        keep = rate == 0.0f && !first;
    }
    if ((*(const uint8_t*)UnkP_EmFlags(pEmitter) & 1) && (pJob->m_pDef->m_flags & 0x10) && spawnEnd)
        out = sub_0c42f60(pJob, pEmitter, out, keep);
    return out;
}

// ---- render-42: emitter volume (0xc43cb0) ---------------------------------------------------------
// Inlined vector helpers, written in the operation order of the image [V 0xc43d10..0xc43f30].
// Cross product a x b with the yzx shuffles.
static inline __m128 UnkP_Cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(b, _mm_permute_ps(a, 9))), 9);
}
// v rotated by the quaternion q: v + 2 (w (q x v) + q x (q x v)).  The w term has the opposite sign
// of UnkP_QuatRotate (which rotates by the conjugate).
static inline __m128 UnkP_QuatRotateFwd(__m128 q, __m128 v)
{
    const __m128 a = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 9), q), _mm_mul_ps(v, _mm_permute_ps(q, 9)));
    const __m128 as = _mm_permute_ps(a, 9);
    const __m128 wa = _mm_mul_ps(UnkV_Splat3(q), as);
    __m128 t = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(as, 9)), _mm_permute_ps(_mm_mul_ps(q, a), 9));
    t = _mm_add_ps(wa, _mm_permute_ps(t, 9));
    return _mm_add_ps(v, _mm_add_ps(t, t));
}
// Quaternion product r * q (the image starts the sum from a zero vector).
static inline __m128 UnkP_QuatMul(__m128 r, __m128 q)
{
    const __m128 nr = _mm_sub_ps(_mm_setzero_ps(), r);
    const __m128 a = _mm_shuffle_ps(r, nr, 0x1b);
    const __m128 b = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(nr, r, 9)), 1));
    const __m128 c = _mm_permute_ps(_mm_blend_ps(nr, r, 0xa), 0xb1);
    __m128 p = _mm_add_ps(_mm_mul_ps(r, UnkV_Splat3(q)), _mm_setzero_ps());
    p = _mm_add_ps(p, _mm_mul_ps(UnkV_Splat0(q), a));
    p = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(q), b), p);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(q), c), p);
}
// Rotation rows of a quaternion (w = 0).
static inline void UnkP_QuatRows(__m128 q, __m128* pR0, __m128* pR1, __m128* pR2)
{
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9);
    const __m128 zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    const __m128 zero = _mm_setzero_ps();
    const __m128 a = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2)), zero, 8);
    const __m128 b = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2)), zero, 8);
    const __m128 c = _mm_blend_ps(_mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)),
                                             _mm_permute_ps(sq, 0x12)), zero, 8);
    *pR0 = _mm_blend_ps(_mm_blend_ps(a, c, 1), b, 4);
    *pR1 = _mm_blend_ps(_mm_blend_ps(c, b, 1), a, 4);
    *pR2 = _mm_blend_ps(_mm_blend_ps(b, a, 1), c, 4);
}
// (x a + y b) + z c.
static inline __m128 UnkP_Xform3(__m128 v, __m128 a, __m128 b, __m128 c)
{
    return _mm_add_ps(_mm_mul_ps(_mm_permute_ps(v, 0xaa), c),
                      _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), a), _mm_mul_ps(UnkV_Splat1(v), b)));
}

// Inverse of the affine matrix (rows r0, r1, r2, translation t): cross products, the determinant
// through a reciprocal with one Newton step.  [V 0xc43e56..0xc43f30, 0xc405c4..0xc406ce]
static inline void UnkP_AffineInverse(__m128 r0, __m128 r1, __m128 r2, __m128 tr, __m128* pOut)
{
    const __m128 c01 = UnkP_Cross(r0, r1);
    const __m128 c12 = UnkP_Cross(r1, r2);
    const __m128 c20 = UnkP_Cross(r2, r0);
    const __m128 negT = _mm_sub_ps(_mm_setzero_ps(), tr);
    const __m128 d3 = _mm_mul_ps(r2, c01);
    __m128 det = _mm_add_ps(d3, _mm_permute_ps(d3, 0x39));
    det = UnkV_Splat0(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d3), 1)), det));
    const __m128 e = _mm_rcp_ps(det);
    __m128 inv = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(e, det), _mm_set1_ps(-1.0f)));
    inv = _mm_add_ps(e, _mm_mul_ps(e, inv));
    const __m128 lo = _mm_unpacklo_ps(c12, c20);
    const __m128 hi = _mm_unpackhi_ps(c12, c20);
    const __m128 cx = _mm_shuffle_ps(lo, c01, 0x04);
    const __m128 cy = _mm_shuffle_ps(lo, c01, 0x1e);
    const __m128 cz = _mm_shuffle_ps(hi, c01, 0x24);
    inv = _mm_blend_ps(inv, _mm_setzero_ps(), 8);
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), cx), _mm_mul_ps(UnkV_Splat1(negT), cy));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), cz), t);
    pOut[0] = _mm_mul_ps(cx, inv);
    pOut[1] = _mm_mul_ps(cy, inv);
    pOut[2] = _mm_mul_ps(cz, inv);
    pOut[3] = _mm_add_ps(_mm_mul_ps(t, inv), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00c43cb0
// Rate factor of a mode-2 emitter node (caller 0xc438e0): the node's box (state +0x00 offset,
// +0x10 Euler angles through sub_0cd1360 order 0, +0x20 half extents, times the instance scale
// +0x70 / +0x74 / +0x78 when the instance flag 8 is set) is placed by the spawn locator job +0x140 /
// +0x150.  The point at m_pArg +0x00, taken into the box space (affine inverse: cross products and
// a reciprocal with one Newton step), grown by the node's +0x80 in each axis, is clipped to the box.
// When the overlap is non-empty in x, y and z, the overlap box (scale rows, then the centre) taken
// back to world space is written to job +0x260..+0x290 and its volume (8 ex ey ez) is returned;
// otherwise 0 and job +0x260.. are not written.  Roles INFERRED (point: a camera or player position).
float sub_0c43cb0(PreupdateJob* pJob, const Unk_PartFieldNode* pNode, Unk_PartFieldState* pState)
{
    const __m128 ofs = _mm_loadu_ps(pState->field_00);
    const Unk_ParticleInst* pInst = UnkP_PreInst(pJob);
    const __m128 ext = _mm_loadu_ps(pState->field_20);
    const Unk_Vec4 euler = sub_0cd1360(pState->field_10[0], pState->field_10[1], pState->field_10[2], 0);
    const __m128 rot = _mm_loadu_ps(UnkP_PreVec(pJob, 0x150));
    const __m128 wpos = _mm_add_ps(UnkP_QuatRotateFwd(rot, ofs), _mm_loadu_ps(UnkP_PreVec(pJob, 0x140)));
    const __m128 centre = _mm_blend_ps(wpos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    __m128 r0, r1, r2;
    UnkP_QuatRows(UnkP_QuatMul(rot, euler.m), &r0, &r1, &r2);

    __m128 inv[4];
    UnkP_AffineInverse(r0, r1, r2, centre, inv);
    const __m128 i0 = inv[0], i1 = inv[1], i2 = inv[2], iT = inv[3];

    __m128 box = ext;
    if (pInst->m_flags & 8) {
        const float* s = UnkP_InstScale(pInst);
        box = _mm_mul_ps(ext, _mm_setr_ps(s[0], s[1], s[2], s[1]));   // w takes +0x74 again [V 0xc43f5a]
    }
    const __m128 pt = _mm_loadu_ps((const float*)pJob->m_pArg);
    const __m128 local = _mm_add_ps(iT, UnkP_Xform3(pt, i0, i1, i2));
    const __m128 rad = _mm_set1_ps(*(const float*)((const char*)pNode + 0x80));
    const __m128 bmin = _mm_max_ps(_mm_sub_ps(local, rad), _mm_sub_ps(_mm_setzero_ps(), box));
    const __m128 bmax = _mm_min_ps(_mm_add_ps(local, rad), box);
    if ((_mm_movemask_ps(_mm_cmplt_ps(bmin, bmax)) & 7) != 7)
        return 0.0f;

    const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 mid = _mm_blend_ps(_mm_mul_ps(_mm_add_ps(bmin, bmax), _mm_set1_ps(0.5f)), one, 8);
    const __m128 half = _mm_mul_ps(_mm_sub_ps(bmax, bmin), _mm_set1_ps(0.5f));
    const __m128 h1 = _mm_blend_ps(half, one, 8);
    const __m128 zero = _mm_setzero_ps();
    const __m128 ax = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    const __m128 ay = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    const __m128 az = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    // Scale rows times the identity rows, the centre added to the last one.
    const __m128 s0 = UnkP_Xform3(_mm_blend_ps(zero, h1, 1), ax, ay, az);
    const __m128 s1 = UnkP_Xform3(_mm_blend_ps(zero, h1, 2), ax, ay, az);
    const __m128 s2 = UnkP_Xform3(_mm_blend_ps(zero, h1, 4), ax, ay, az);
    const __m128 s3 = _mm_add_ps(mid, UnkP_Xform3(_mm_blend_ps(zero, h1, 8), ax, ay, az));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0x260), UnkP_Xform3(s0, r0, r1, r2));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0x270), UnkP_Xform3(s1, r0, r1, r2));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0x280), UnkP_Xform3(s2, r0, r1, r2));
    _mm_storeu_ps(UnkP_PreVec(pJob, 0x290), _mm_add_ps(centre, UnkP_Xform3(s3, r0, r1, r2)));
    float h[4];
    _mm_storeu_ps(h, half);
    return h[2] * (h[1] * (h[0] * 8.0f));
}

// @func 0x00c441c0
// Rate emitter (caller 0xc41330): evaluates the definition's node, then spawns
// max(state +0x40, 0) * job rate (+0x98) particles through 0xc430d0 (truncated), but only when the
// emitter was not already active; marks it active, or clears the flag when the count is 0.
// Returns the output pointer as 0xc430d0 left it.  Roles INFERRED.  The field state sits in 0x88
// bytes of stack in the image [V frame 0xe0]; Unk_PartFieldState is declared 0x100 bytes.
uint8_t* sub_0c441c0(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut)
{
    uint8_t* out = pOut;
    const __m128 vec = UnkP_PreVecB0(pJob);
    const uint16_t flags = *UnkP_EmFlags(pEmitter);
    *UnkP_EmFlags(pEmitter) = flags | 4;
    Unk_PartEvalCtxView ctx;
    UnkP_EmContext(&ctx, pJob, pEmitter);
    Unk_PartFieldState state;
    sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);
    const float n = (state.field_40 > 0.0f ? state.field_40 : 0.0f) * UnkP_PreRate98(pJob);
    if (n == 0.0f) {
        *(uint8_t*)UnkP_EmFlags(pEmitter) &= 0xfb;
        return out;
    }
    if ((flags & 4) == 0) {
        int32_t count = (int32_t)(int64_t)n;
        if (count != 0) {
            do {
                __m128 v = vec;
                sub_0c430d0(pJob, pEmitter, &state, &out, &v);
            } while (--count != 0);
        }
    }
    return out;
}

// Length of the xyz part of v: rsqrt with one Newton step, 0 below FLT_MIN squared.
// [V 0xc44452..0xc444a9]
static inline __m128 UnkP_Length3(__m128 v)
{
    const __m128 sq = _mm_mul_ps(v, v);
    __m128 s = _mm_add_ps(sq, _mm_permute_ps(sq, 0x39));
    s = UnkV_Splat0(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(sq), 1)), s));
    const __m128 r = _mm_rsqrt_ps(s);
    __m128 e = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), s), _mm_set1_ps(-1.0f)));
    e = _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), e);
    const __m128 len = _mm_mul_ps(s, _mm_add_ps(r, e));
    return _mm_and_ps(len, _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), s));
}

// @func 0x00c44300
// Distance emitter (caller 0xc41330): marks the emitter active and evaluates the definition's node.
// The spacing is max(state +0x40, 0) / job +0x98 (0 when the rate +0x98 is not above 0.01).  Zero
// spacing: the active flag is cleared and the last spawn is the end locator (job +0xe0 / +0xf0).
// Otherwise particles are spawned along the path from job +0xc0 / +0xd0 to +0xe0 / +0xf0 every
// 'spacing' units, the first at 'spacing' for an emitter that was already active and at 0 (with bit
// 9 of the particle word +0x34) for a new one, while the distance stays within the path length and
// still advances; the locator is a lerp / sub_0cd19b0 of the two at distance / length (0 for a
// zero-length path) and goes to job +0x140 / +0x150 before 0xc430d0 spawns.  Then the last spawn
// position and rotation, taken into the space of the locator job +0x100 / +0x110, are kept in the
// emitter's +0x50 / +0x60.  An emitter with flag bit 0 whose definition has bit 4 of +0x40 spawns
// once more through 0xc42f60 when the spacing is 0 and it was not active before.  Returns the
// output pointer.  Roles INFERRED.
uint8_t* sub_0c44300(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut)
{
    uint8_t* out = pOut;
    const uint16_t flags = *UnkP_EmFlags(pEmitter);
    const bool wasActive = ((flags >> 2) & 1) != 0;
    const __m128 vec = UnkP_PreVecB0(pJob);
    *UnkP_EmFlags(pEmitter) = flags | 4;
    Unk_PartEvalCtxView ctx;
    UnkP_EmContext(&ctx, pJob, pEmitter);
    Unk_PartFieldState state;
    sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);
    const float rate = UnkP_PreRate98(pJob);
    const float perUnit = rate > 0.01f ? 1.0f / rate : 0.0f;
    const float step = perUnit * (state.field_40 > 0.0f ? state.field_40 : 0.0f);
    const bool zero = step == 0.0f;

    __m128 lastPos, lastRot;
    if (zero) {
        lastPos = _mm_loadu_ps(UnkP_PreVec(pJob, 0xe0));
        lastRot = _mm_loadu_ps(UnkP_PreVec(pJob, 0xf0));
        *UnkP_EmFlags(pEmitter) &= 0xfffb;
    } else {
        __m128 p0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xc0));
        __m128 r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xd0));
        __m128 p1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xe0));
        float dist = wasActive ? step : 0.0f;
        float len4[4];
        _mm_storeu_ps(len4, UnkP_Length3(_mm_sub_ps(p0, p1)));
        const float len = len4[0];
        lastPos = p0;
        lastRot = r0;
        if (len >= dist && dist != -1.0f) {   // UNRESOLVED: the -1 test cannot hold here (dist >= 0)
            const uint32_t mark = (uint32_t)(wasActive ? 0 : 1) << 9;
            for (;;) {
                const float frac = len != 0.0f ? dist / len : 0.0f;
                const __m128 f = _mm_set1_ps(frac);
                const Unk_Vec4 rot = sub_0cd19b0(Unk_Vec4(r0), Unk_Vec4(_mm_loadu_ps(UnkP_PreVec(pJob, 0xf0))),
                                                 Unk_Vec4(f));
                lastPos = _mm_add_ps(p0, _mm_mul_ps(f, _mm_sub_ps(p1, p0)));
                _mm_storeu_ps(UnkP_PreVec(pJob, 0x140), lastPos);
                _mm_storeu_ps(UnkP_PreVec(pJob, 0x150), rot.m);
                lastRot = rot.m;
                __m128 v = vec;
                if (sub_0c430d0(pJob, pEmitter, &state, &out, &v)) {
                    const uint32_t idx = *(const uint16_t*)(out + 0xe) - UnkP_PreStride(pJob);
                    uint16_t* pWord = (uint16_t*)(out + (uint64_t)idx * 16 + 0x34);
                    *pWord = (uint16_t)(*pWord | mark);
                }
                const float next = dist + step;
                if (!(len >= next) || next == dist)
                    break;
                dist = next;
                p0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xc0));
                r0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xd0));
                p1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0xe0));
            }
        }
    }

    // Last spawn in the space of the locator job +0x100 / +0x110 (conjugate rotations).
    const __m128 q = _mm_loadu_ps(UnkP_PreVec(pJob, 0x110));
    const __m128 d = _mm_sub_ps(lastPos, _mm_loadu_ps(UnkP_PreVec(pJob, 0x100)));
    _mm_storeu_ps((float*)((char*)pEmitter + 0x50), UnkP_QuatRotate(q, d));
    const __m128 conj = _mm_xor_ps(q, _mm_castsi128_ps(_mm_setr_epi32((int)0x80000000, (int)0x80000000,
                                                                       (int)0x80000000, 0)));
    _mm_storeu_ps((float*)((char*)pEmitter + 0x60), UnkP_QuatMul(conj, lastRot));

    // 'keep' is false whenever the call is made (the image computes it anyway).
    if ((*(const uint8_t*)UnkP_EmFlags(pEmitter) & 1) && (pJob->m_pDef->m_flags & 0x10) && zero && !wasActive)
        out = sub_0c42f60(pJob, pEmitter, out, zero && wasActive);
    return out;
}

// @func 0x00c44b90
// Point-list emitter (caller 0xc41330): for each of the 0x20-byte entries (+0x10 position,
// +0x20 rotation) of the instance's list +0x88, the entry is copied into job +0x140 / +0x150 and
// 0xc430d0 spawns a particle; when that succeeds and the definition's byte +0x5a bit 0 is set, the
// rotation's Y axis, taken to world space (job rows +0x1a0..+0x1c0), is written to the three
// float slots the definition's table *(+0xd8) names at +0x70 / +0x78 / +0x80 of the new particle.
// No list: clears the emitter's active flag.  Returns the output pointer.  Roles INFERRED.
uint8_t* sub_0c44b90(PreupdateJob* pJob, void* pEmitter, uint8_t* pOut)
{
    uint8_t* out = pOut;
    const Unk_ParticleInst* pInst = UnkP_PreInst(pJob);
    const uint64_t* list = *(const uint64_t* const*)((const char*)pInst + 0x88);
    if (list == NULL) {
        *(uint8_t*)UnkP_EmFlags(pEmitter) &= 0xfb;
        return out;
    }
    const __m128 vec = UnkP_PreVecB0(pJob);
    *UnkP_EmFlags(pEmitter) |= 4;
    Unk_PartEvalCtxView ctx;
    UnkP_EmContext(&ctx, pJob, pEmitter);
    Unk_PartFieldState state;
    sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);
    if (list[0] == 0)
        return out;
    const float* entry = (const float*)((const char*)list + 0x10);
    for (uint64_t i = 0; i < list[0]; i++, entry += 8) {
        _mm_storeu_ps(UnkP_PreVec(pJob, 0x140), _mm_loadu_ps(entry));
        _mm_storeu_ps(UnkP_PreVec(pJob, 0x150), _mm_loadu_ps(entry + 4));
        __m128 v = vec;
        if (!sub_0c430d0(pJob, pEmitter, &state, &out, &v))
            continue;
        const char* pDef = (const char*)pJob->m_pDef;
        if ((pDef[0x5a] & 1) == 0)
            continue;
        const __m128 q = _mm_loadu_ps(entry + 4);
        const __m128 x = UnkV_Splat0(q);
        const __m128 y = UnkV_Splat1(q);
        const __m128 z = _mm_shuffle_ps(q, q, 0xaa);
        const __m128 w = _mm_shuffle_ps(q, q, 0xff);
        const __m128 sq = _mm_mul_ps(q, q);
        const __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
        const __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
        const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_shuffle_ps(sq, sq, 0), _mm_shuffle_ps(sq, sq, 0xaa)));
        __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
        axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        axis = _mm_blend_ps(axis, _mm_setzero_ps(), 8);
        __m128 wv = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(axis), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1a0))),
                               _mm_mul_ps(UnkV_Splat1(axis), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1b0))));
        wv = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(axis, axis, 0xaa), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1c0))), wv);
        const float* slots = *(const float* const*)(pDef + 0xd8);
        const uint32_t idx = *(const uint16_t*)(out + 0xe) - UnkP_PreStride(pJob);
        float* pPart = (float*)(out + (uint64_t)idx * 16 + 0x40);
        float r[4];
        _mm_storeu_ps(r, wv);
        pPart[(uint32_t)(int64_t)slots[0x70 / 4]] = r[0];
        pPart[(uint32_t)(int64_t)slots[0x78 / 4]] = r[1];
        pPart[(uint32_t)(int64_t)slots[0x80 / 4]] = r[2];
    }
    return out;
}

// @func 0x00c44e50
// Appends a 0x70-byte record of type 4 (no references): the three vectors pA (a position, made
// relative to the instance locator +0x110 first), pB and pC are rotated into the instance space by
// the quaternion +0x120 and written back to the caller as well; record: header as in 0xc42dc0,
// +0x08 'key', +0x10 *pA, +0x20 *pC, +0x30 *pB, +0x40 'value', +0x48 / +0x58 the two triples.
// Nothing when the record buffer is full.  Roles INFERRED.
void sub_0c44e50(PreupdateJob* pJob, uint64_t key, __m128* pA, __m128* pB, __m128* pC, uint64_t value,
                 Unk_PartTriple t0, Unk_PartTriple t1)
{
    const uint64_t pos = pJob->field_80;
    if (pos + 0x70 > pJob->field_88)
        return;
    char* pRec = pJob->field_78 + pos;
    pJob->field_80 = pos + 0x70;
    const char* pInst = (const char*)UnkP_PreInst(pJob);
    const __m128 q = _mm_loadu_ps((const float*)(pInst + 0x120));
    *pA = UnkP_QuatRotate(q, _mm_sub_ps(*pA, _mm_loadu_ps((const float*)(pInst + 0x110))));
    *pB = UnkP_QuatRotate(q, *pB);
    *pC = UnkP_QuatRotate(q, *pC);
    Unk_PartVecRec* pHead = (Unk_PartVecRec*)pRec;
    pHead->m_type = 4;
    pHead->field_02 = pJob->field_60->m_slot;
    pHead->m_slots = pJob->field_60->field_14;
    pHead->field_04 = pJob->m_pDef->field_20;
    pHead->field_08 = key;
    _mm_storeu_ps((float*)(pRec + 0x10), *pA);
    _mm_storeu_ps((float*)(pRec + 0x30), *pB);
    _mm_storeu_ps((float*)(pRec + 0x20), *pC);
    *(uint64_t*)(pRec + 0x40) = value;
    memcpy(pRec + 0x48, &t0, sizeof(t0));
    memcpy(pRec + 0x58, &t1, sizeof(t1));
}

// @func 0x00c44dd0
// Appends a type-5 record (current block's slot count and root slot, the definition's
// field_20, key, two vectors); nothing when the record buffer is full.
void PreupdateJob::sub_0c44dd0(uint64_t key, const float* pA, const float* pB)
{
    uint64_t pos = field_80;
    if (pos + 0x30 > field_88)
        return;
    Unk_PartVecRec* pRec = (Unk_PartVecRec*)(field_78 + pos);
    field_80 = pos + 0x30;
    pRec->m_type = 5;
    pRec->field_02 = field_60->m_slot;
    pRec->m_slots = field_60->field_14;
    pRec->field_04 = m_pDef->field_20;
    pRec->field_08 = key;
    _mm_storeu_ps(pRec->field_10, _mm_loadu_ps(pA));
    _mm_storeu_ps(pRec->field_20, _mm_loadu_ps(pB));
}

// @func 0x00c45020
// Table entry: forwards to sub_0b7be10 with the object's +0x140 and +0x1a0 areas.
// INFERRED: the object type (the areas are not otherwise established).
bool sub_0c45020(void* pObj, void* a, void* b, void* c, void* d)
{
    return sub_0b7be10(a, b, c, d, (char*)pObj + 0x140, (char*)pObj + 0x1a0);
}

// @func 0x00c45050
// Table entry: forwards to sub_0b7c580 with the object's +0x140 and +0x1a0 areas.
bool sub_0c45050(void* pObj, void* a, void* b, void* c, void* d)
{
    return sub_0b7c580(a, b, c, d, (char*)pObj + 0x140, (char*)pObj + 0x1a0);
}

// ---- render-42: box volume spawn (0xc45080) --------------------------------------------------------
// Uniform [0, 1) value of a 16-bit seed, and the seed step (the LCG of UpdateStatelessEmitter).
static inline float UnkP_Rand(uint32_t seed) { return (float)(int32_t)(uint16_t)seed * (1.0f / 65536.0f); }
static inline uint32_t UnkP_Step(uint32_t seed) { return seed * 0x6255 + 0x3619; }
// 1 / sqrt(s) from rsqrt with one Newton step.  [V 0xc4517c..0xc451ac]
static inline __m128 UnkP_RsqrtNR(__m128 s)
{
    const __m128 r = _mm_rsqrt_ps(s);
    const __m128 e = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), s), _mm_set1_ps(-1.0f)));
    return _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), e));
}
// v / |v| for a squared length s (splatted) above 1e-30, else 'fallback'.
static inline __m128 UnkP_NormOr(__m128 v, __m128 s, __m128 fallback)
{
    const __m128 n = _mm_mul_ps(v, UnkP_RsqrtNR(s));
    return _mm_blendv_ps(fallback, n, _mm_cmplt_ps(_mm_set1_ps(1e-30f), s));
}

// @func 0x00c45080
// Field mode 2 of 0xc430d0 (g_14f41e0[2]): places a new particle at a random point of the box job
// +0x260..+0x290 (written by sub_0c43cb0; three seeds from the particle's +6) and fails when that
// point is farther than the node's +0x80 from the point at m_pArg +0x00.  The velocity sums, for
// each non-zero state value, a random spread of it by state +0x4c (one seed step each): +0x64 a
// random direction (_FSin angles 2 pi u, pi u - pi / 2), +0x68 along state +0x30, +0x6c along the
// box offset u, +0x70 along it without y, +0x74 along y, +0x78 along u x the x axis (z axis when
// that is null).  Its direction is taken through the box rows (length kept); position and
// velocity go through the job rows +0x1a0..+0x1d0 into the particle (+0x10, +0x20).  The lifespan
// field (if the layout has one) is -1 (node byte +0x11 == 0), state +0x44 (1) or +0x44 + u * +0x48.
// The last seed goes back to +6.  Roles INFERRED.
bool sub_0c45080(void* pObj, void* a, void* b, void* c, void* d)
{
    PreupdateJob* pJob = (PreupdateJob*)pObj;
    Unk_Particle* pPart = (Unk_Particle*)a;
    const char* pNode = (const char*)b;
    const Unk_PartFieldState* pState = (const Unk_PartFieldState*)c;
    const Unk_PartEvalCtxView* pCtx = (const Unk_PartEvalCtxView*)d;

    uint32_t seed = *(const uint16_t*)((const char*)pPart + 6);
    const __m128 b0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x260));
    const __m128 b1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x270));
    const __m128 b2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x280));
    const float u0 = UnkP_Rand(seed) * 2.0f + -1.0f;
    seed = UnkP_Step(seed);
    const float u1 = UnkP_Rand(seed) * 2.0f + -1.0f;
    seed = UnkP_Step(seed);
    const float u2 = UnkP_Rand(seed) * 2.0f + -1.0f;
    const __m128 pos = _mm_add_ps(UnkP_Xform3(_mm_setr_ps(u0, u1, u2, 0.0f), b0, b1, b2),
                                  _mm_loadu_ps(UnkP_PreVec(pJob, 0x290)));
    float dist[4];
    _mm_storeu_ps(dist, UnkP_Length3(_mm_sub_ps(_mm_loadu_ps((const float*)pJob->m_pArg), pos)));
    if (dist[0] > *(const float*)(pNode + 0x80))
        return false;
    seed = UnkP_Step(seed);

    const float spread = pState->field_4c;
    // INFERRED: w repeats u1 (insertps 0x30 from the u1 register [V 0xc45460]).
    const __m128 u = _mm_setr_ps(u0, u1, u2, u1);
    __m128 vel = _mm_setzero_ps();
    if (pState->field_64 != 0.0f) {
        const float speed = pState->field_64 + (spread * UnkP_Rand(seed) + spread * -0.5f);
        seed = UnkP_Step(seed);
        const float yaw = UnkP_Rand(seed) * 6.28318548f;
        seed = UnkP_Step(seed);
        const float pitch = UnkP_Rand(seed) * 3.14159274f + -1.57079637f;
        seed = UnkP_Step(seed);
        const float sy = _FSin(yaw, 0);
        const float cy = _FSin(yaw, 1);
        const float sp = _FSin(pitch, 0);
        const float cp = _FSin(pitch, 1);
        vel = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(speed), _mm_setr_ps(cp * cy, sp, cp * sy, sp)), _mm_setzero_ps());
    }
    if (pState->field_68 != 0.0f) {
        const float amt = pState->field_68 + (spread * UnkP_Rand(seed) + spread * -0.5f);
        seed = UnkP_Step(seed);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(amt), _mm_loadu_ps(pState->field_30)));
    }
    if (pState->field_6c != 0.0f) {
        const float amt = pState->field_6c + (spread * UnkP_Rand(seed) - spread * 0.5f);
        seed = UnkP_Step(seed);
        const __m128 n = UnkP_NormOr(u, UnkV_Splat0(UnkP_LengthSq3(u)), _mm_setzero_ps());
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(amt), n));
    }
    if (pState->field_70 != 0.0f) {
        const float amt = pState->field_70 + (spread * UnkP_Rand(seed) - spread * 0.5f);
        seed = UnkP_Step(seed);
        const __m128 flat = _mm_blend_ps(u, _mm_setzero_ps(), 2);
        const __m128 n = UnkP_NormOr(flat, UnkV_Splat0(UnkP_LengthSq3(flat)), _mm_setzero_ps());
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(amt), n));
    }
    if (pState->field_74 != 0.0f) {
        const float amt = pState->field_74 + (spread * UnkP_Rand(seed) + spread * -0.5f);
        seed = UnkP_Step(seed);
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(amt), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
    }
    if (pState->field_78 != 0.0f) {
        const float amt = pState->field_78 + (spread * UnkP_Rand(seed) - spread * 0.5f);
        seed = UnkP_Step(seed);
        const __m128 t = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(u, 9), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                    _mm_mul_ps(u, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)));
        const __m128 cr = _mm_permute_ps(t, 9);
        const __m128 s = UnkV_Splat0(UnkP_LengthSq3(_mm_permute_ps(t, 9)));   // the squares are shuffled
        const __m128 n = UnkP_NormOr(cr, s, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        vel = _mm_add_ps(vel, _mm_mul_ps(_mm_set1_ps(amt), n));
    }

    // Direction through the box rows, length kept.
    const __m128 s = UnkV_Splat0(UnkP_LengthSq3(vel));
    const __m128 len = UnkV_Splat0(_mm_and_ps(_mm_mul_ps(s, UnkP_RsqrtNR(s)),
                                              _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), s)));
    const __m128 v3 = _mm_blend_ps(vel, _mm_setzero_ps(), 8);
    const __m128 boxed = UnkP_Xform3(v3, b0, b1, b2);
    const __m128 dir = UnkP_NormOr(boxed, UnkV_Splat0(UnkP_LengthSq3(boxed)), _mm_setzero_ps());
    const __m128 v = _mm_blend_ps(_mm_mul_ps(dir, len), _mm_setzero_ps(), 8);
    const __m128 m0 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1a0));
    const __m128 m1 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1b0));
    const __m128 m2 = _mm_loadu_ps(UnkP_PreVec(pJob, 0x1c0));
    _mm_storeu_ps(pPart->m_data, _mm_add_ps(UnkP_Xform3(pos, m0, m1, m2), _mm_loadu_ps(UnkP_PreVec(pJob, 0x1d0))));
    _mm_storeu_ps((float*)((char*)pPart + 0x20), UnkP_Xform3(v, m0, m1, m2));

    float* pLife = UnkP_Field(pPart, ((const Unk_PartDef*)pCtx->m_pDef)->m_pLayout->m_lifespan);
    if (pLife != NULL) {
        const uint8_t mode = *(const uint8_t*)(pNode + 0x11);
        float life;
        if (mode == 0) {
            life = -1.0f;
        } else {
            life = pState->field_44;
            if (mode != 1) {
                life = pState->field_44 + UnkP_Rand(seed) * pState->field_48;
                seed = UnkP_Step(seed);
            }
        }
        *pLife = life;
    }
    *(uint16_t*)((char*)pPart + 6) = (uint16_t)seed;
    return true;
}

// Job-name registry node for PreupdateJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa06f8;

// @func 0x00c45930
// Static initialiser of the TU: registers PreupdateJobEntryPoint under its name.
void sub_0c45930(void)
{
    sub_0002570(&g_1aa06f8, "PreupdateJobEntryPoint", PreupdateJobEntryPoint);
}
