// shared/src/ndlib/frame-params.cpp (TU 1059, 0x9b1720..0x9b2c2c, 24 functions).
// Reconstruction by o55-ndmisc-2.  Path from the TU's only .cpp file string (assert file
// argument of PrepareNewRenderFrame, GetRenderFrameParams, GetCurrentFrameNumber,
// DisableGameFrame and HaltAllocation).
//
// What it is: the ring of 32 per-frame parameter blocks (Unk_FrameParams, 0xa20 bytes, at
// 0x1700c30, indexed by frame & 0x1f), the "current frame parameters" of the running thread
// (render or game, chosen by bit 7 of the job-context byte +0x38 that sub_0c6acc0 fills), the
// last prepared frame number (s_lastPreparedFrameNumber [N] at 0x1524a30, initially -1), and a pool allocator
// (vtable 0x14ea6d8, 1 MB from context 8) that the "disable game frame" switches register in
// place of allocator contexts 0x31 / 0xb / 0xc and 0x34 / 0x32; any allocation from it halts
// ('You are using a %s allocator in the %s frame!').
//
// Names from strings: PrepareNewRenderFrame, GetRenderFrameParams (sub_09b1e60, inlined into
// sub_09b2060), GetCurrentFrameNumber, DisableGameFrame, HaltAllocation (inline helper),
// s_lastPreparedFrameNumber, pNewFrameParams->m_gfxEopTick, pRenderFrameParams.
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"        // Unk_AllocContext, sub_0c7d170, RegisterAllocator, sub_0c6acc0, sub_0c812c0, sub_0b3a610, sub_09b1f40
#include "unk/corelib-memory.h" // sub_0c811e0
#include "unk/level.h"          // sub_0c81270
#include "unk/process.h"        // Clock
#include "unk/ndlib-io.h"       // g_1520720
#include "unk/ndlib-util.h"     // frame-params.cpp declarations
#include "unk/render.h"         // Unk_FrameParams, Unk_SubmitEntry, Unk_GlyphBatch, sub_0b4ab00, ndgi callees
#include "unk/cutscene.h"       // sub_0755580
#include "unk/ndphys.h"         // sub_09283d0
#include "unk/job.h"            // sub_0c6b620
#include "../corelib/memory/allocator-pool.h"   // Unk_AllocatorPool_14f47b0

// @func 0x009b1720 sym=_ZL11sub_09b1720PcmPKcz
// @func 0x009b17e0 sym=_ZL11sub_09b17e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b1720, sub_09b17e0)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/frame-params.cpp";

// ---------------------------------------------------------------------------
// The frame allocator (vtable 0x14ea6d8): a pool allocator whose allocate / free slots halt.
// Class name UNRESOLVED.  sizeof 0xd0 (the next object, g_17151f0, follows it).
// ---------------------------------------------------------------------------
class Unk_FrameAllocator_14ea6d8 : public Unk_AllocatorPool_14f47b0
{
public:
    Unk_FrameAllocator_14ea6d8() : Unk_AllocatorPool_14f47b0(NULL) {}   // inline (0x9b2bf7: name NULL)
    virtual ~Unk_FrameAllocator_14ea6d8();                              // +0x00 0x9b2130, +0x08 0x9b2750
    virtual void  vf_38(bool a1, U64 a2);                               // +0x38 0x9b2770
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0x9b2780
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0x9b2870
    virtual bool  vf_60();                                              // +0x60 0x9b2950
    virtual bool  vf_68(void* p);                                       // +0x68 0x9b2960
};

// Ring of frame parameter blocks.  Constructed by the static initialiser (0x9b2970).
static Unk_FrameParams g_1700c30[32];

static int64_t s_lastPreparedFrameNumber = -1;   // 0x1524a30 (.data, -1) [N] assert text at 0x9b1a8d

static Unk_FrameParams* g_1715030;    // current frame parameters of render jobs [I]
static Unk_FrameParams* g_1715038;    // current frame parameters otherwise [I]
static bool             g_1715040;    // frame allocator initialised
static bool             g_1715060;    // cleared by the static initialiser; no other access
static Unk_FrameParams* g_1715068;    // saved by DisableGameFrame
static Unk_Allocator*   g_1715070;    // saved allocator of context 0x31
static Unk_Allocator*   g_1715078;    // saved allocator of context 0xb
static Unk_Allocator*   g_1715080;    // saved allocator of context 0xc
static bool             g_1715088;    // DisableGameFrame state saved
static Unk_Allocator*   g_1715090;    // saved allocator of context 0x34
static Unk_Allocator*   g_1715098;    // saved allocator of context 0x32
static Unk_FrameParams* g_17150a0;    // saved by sub_09b2500
static bool             g_17150a8;    // sub_09b2500 state saved
static Unk_SubmitEntry* g_17150c0[4]; // quarters of the 0x2000-entry submit pool
static uint8_t*         g_17150e0[4]; // quarters of the 3 MB block
static int64_t*         g_1715100[4]; // quarters of the 0x2000 submit labels
static Unk_FrameAllocator_14ea6d8 g_1715120;

// Allocator view of the base class in allocator-pool.h (slots +0x38 / +0xb0 / +0xc0 / +0xc8).
static inline Unk_Allocator_14f44d8* AsAllocator(Unk_Allocator* p)
{
    return reinterpret_cast<Unk_Allocator_14f44d8*>(p);
}

static inline Unk_Allocator* FrameAllocator()
{
    return reinterpret_cast<Unk_Allocator*>(static_cast<Unk_Allocator_14f44d8*>(&g_1715120));
}

// Per-frame reset (inlined in the constructor and in PrepareNewRenderFrame).
inline void Unk_FrameParams::Reset()
{
    reinterpret_cast<Clock*>(&m_008)->sub_0a74b60();
    reinterpret_cast<Clock*>(&m_050)->sub_0a74b60();
    m_178 = 0;
    m_188 = 0;
    m_0a0 = NULL;
    m_0a8 = NULL;
    m_0b0 = NULL;
    m_0b8 = 0;
    m_0c0 = 0;
    m_0c8 = 0;
    m_0d8[0] = 0;
    m_0d8[1] = 0;
    m_0d8[2] = 0;
    m_0d8[3] = 0;
    m_118[0] = 0;
    m_118[1] = 0;
    m_118[2] = 0;
    m_190 = -1;
    m_198 = 0;
    m_140[0] = 0;
    m_140[1] = 0;
    m_140[2] = 0;
    m_158 = -1.0f;
    m_1b0 = 0;
    m_160 = 0;
    m_168 = 0;
    m_16c = 1;
    m_16d = 0;
    m_180 = 0;
    m_8e0 = 0;
    memset(m_880, 0, sizeof(m_880));
    m_130[0] = 0;
    m_130[1] = 0;
    m_1a0[0] = 0;
    m_1a0[1] = 0;
    m_848 = 0;
    m_850 = 0;
    m_858 = 0;
    m_8a0[0].Init(0, 0);
    m_874 = 960.0f;
    m_878 = 540.0f;
    m_8e8[0] = 0;
    m_8e8[1] = 0;
    m_9d0 = 0;
    m_gfxEopTick = 0;
    m_9e0 = 0;
    m_9e8 = 0;
    m_9f0 = NULL;
    m_9f8 = 0;
    m_a00 = NULL;
    m_a08 = 0;
    m_a10 = 0;
}

// Inline constructor (only in the static initialiser 0x9b2970).
inline Unk_FrameParams::Unk_FrameParams()
{
    m_008.m_10 = 0;
    m_008.m_14 = 0;
    m_008.m_1c = 0;
    m_008.m_2c = 0;
    m_008.m_30 = 0;
    m_050.m_10 = 0;
    m_050.m_14 = 0;
    m_050.m_1c = 0;
    m_050.m_2c = 0;
    m_050.m_30 = 0;
    m_140[1] = 0;
    m_140[2] = 0;
    m_340 = 0;
    __atomic_store_n(&m_350, 0, __ATOMIC_SEQ_CST);
    m_7e0 = 0;
    __atomic_store_n(&m_7f0, 0, __ATOMIC_SEQ_CST);
    m_800 = 0;
    memset(m_880, 0, sizeof(m_880));
    m_8f8 = NULL;
    m_000 = 0;
    Reset();
}

// "Current frame parameters" of the running thread: the render slot when sub_0c6acc0
// succeeds and the context byte +0x38 is negative, else the game slot.
static inline Unk_FrameParams*& CurrentFrameParamsSlot()
{
    Unk_c6acc0_out info;
    bool isRender = sub_0c6acc0(&info) ? info.field_38 < 0 : false;
    return *(isRender ? &g_1715030 : &g_1715038);
}

// @func 0x009b1900
// Allocate the submit-entry pool (0x2000 entries of 0x50 bytes, context 5), a 3 MB block
// (context 5) and 0x2000 submit labels (context 0x2e, all -1), split each in four, and create
// the ndgi object of every frame block.  Caller GameSystemInitInternal.
void sub_09b1900(void)
{
    Unk_AllocContext ctxEntries = { 5 };
    Unk_SubmitEntry* pEntries = (Unk_SubmitEntry*)sub_0c812c0(0xa0000, &ctxEntries, 0x80);
    Unk_AllocContext ctxBlock = { 5 };
    uint8_t* pBlock = (uint8_t*)sub_0c812c0(0x300000, &ctxBlock, 0x80);
    Unk_AllocContext ctxLabels = { 0x2e };
    int64_t* pLabels = (int64_t*)sub_0c812c0(0x10000, &ctxLabels, 0x80);

    for (uint32_t i = 0; i < 0x2000; i++) {
        pLabels[i] = -1;
        pEntries[i].m_20 = &pLabels[i];
    }

    for (uint32_t i = 0; i < 4; i++) {
        g_17150c0[i] = pEntries + i * 0x800;
        g_17150e0[i] = pBlock + i * 0xc0000;
        g_1715100[i] = pLabels + i * 0x800;
    }

    for (uint32_t i = 0; i < 32; i++) {
        g_1700c30[i].m_8f8 = sub_0b43f50(sub_0b3a610());
        sub_0b2d910(&g_1700c30[i].m_8f8);
    }
}

// @func 0x009b1a60
void* PrepareNewRenderFrame(int64_t frameNumber)
{
    RECON_ASSERT((s_lastPreparedFrameNumber + 1LL) == frameNumber,
                 "(s_lastPreparedFrameNumber + 1LL) == frameNumber", s_file,
                 "PrepareNewRenderFrame", 0x5f);

    Unk_FrameParams* pNewFrameParams = &g_1700c30[frameNumber & 0x1f];
    // Unsigned compare (jb) [V 0x9b1aca].  INFERRED: the bound is an array count.
    if ((uint64_t)frameNumber >= 32) {
        RECON_ASSERT(pNewFrameParams->m_gfxEopTick, "pNewFrameParams->m_gfxEopTick", s_file,
                     "PrepareNewRenderFrame", 0x66);
    }

    pNewFrameParams->m_000 = frameNumber;
    pNewFrameParams->Reset();

    Unk_AllocContext ctx0 = { 0x31 };
    AsAllocator(sub_0c7d170(&ctx0))->vf_38(false, 0);
    Unk_AllocContext ctx1 = { 0x31 };
    pNewFrameParams->m_848 = AsAllocator(sub_0c7d170(&ctx1))->vf_b0();

    Unk_AllocContext ctx2 = { 0x31 };
    pNewFrameParams->m_0a0 = sub_0b4ab00(0, (void*)"MainDraw", 0, (void*)frameNumber, &ctx2);
    pNewFrameParams->m_0a8 = sub_0b8fac0(g_1a78788, frameNumber);
    sub_0b3a820();

    Unk_AllocContext ctx3 = { 0x31 };
    Unk_GfxContext** ppContexts = (Unk_GfxContext**)sub_0c81270(0x18, &ctx3, 8);
    Unk_AllocContext ctx4 = { 0x31 };
    ppContexts[0] = sub_0b4ab00(0x100000, (void*)"MenuDrawCallThread0", 0, (void*)frameNumber, &ctx4);
    Unk_AllocContext ctx5 = { 0x31 };
    ppContexts[1] = sub_0b4ab00(0x100000, (void*)"MenuDrawCallThread0", 0, (void*)frameNumber, &ctx5);
    Unk_AllocContext ctx6 = { 0x31 };
    ppContexts[2] = sub_0b4ab00(0x200000, (void*)"2dDrawCallThread0", 1, (void*)frameNumber, &ctx6);
    pNewFrameParams->m_0b0 = ppContexts;

    pNewFrameParams->m_8a0[0].Init(0x20000, 0);
    pNewFrameParams->m_8a0[1].Init(0x2000, 1);
    pNewFrameParams->m_8a0[2].Init(0x400, 2);
    pNewFrameParams->m_8a0[3].Init(0x1800, 3);

    s_lastPreparedFrameNumber = frameNumber;
    pNewFrameParams->m_9f0 = g_17150c0[frameNumber & 3];
    pNewFrameParams->m_a00 = g_17150e0[frameNumber & 3];
    return pNewFrameParams;
}

// @func 0x009b1e60
// GetRenderFrameParams [N]: the block of a frame no older than 30 frames, else NULL.
void* sub_09b1e60(int64_t frameNumber)
{
    if (frameNumber < 0 || frameNumber > s_lastPreparedFrameNumber) {
        RECON_ASSERTF(false, NULL, s_file, "GetRenderFrameParams", 0x9f,
                      "GetRenderFrameParams called with a frame number out of range. last: %lld, asked: %lld\n",
                      s_lastPreparedFrameNumber, frameNumber);
        return NULL;
    }
    if ((uint64_t)(s_lastPreparedFrameNumber - frameNumber) > 0x1e)   // unsigned (ja)
        return NULL;
    return &g_1700c30[frameNumber & 0x1f];
}

// @func 0x009b1f00
// Current frame parameters of the running thread.
uint8_t* sub_09b1f00(void)
{
    return (uint8_t*)CurrentFrameParamsSlot();
}

// @func 0x009b1f40
void sub_09b1f40(void* a0)
{
    CurrentFrameParamsSlot() = (Unk_FrameParams*)a0;
}

// @func 0x009b1f80
int64_t GetCurrentFrameNumber(void)
{
    Unk_FrameParams* pRenderFrameParams = CurrentFrameParamsSlot();
    RECON_ASSERT(pRenderFrameParams, "pRenderFrameParams", s_file, "GetCurrentFrameNumber", 0xc1);
    return pRenderFrameParams->m_000;
}

// @func 0x009b2000
int64_t sub_09b2000(void)
{
    return s_lastPreparedFrameNumber;
}

// @func 0x009b2010
// Frame finished: false when out of range, true when older than 30 frames, else whether
// +0x9d0 and m_gfxEopTick are both set.
bool sub_09b2010(int64_t frame)
{
    if (frame < 0 || frame > s_lastPreparedFrameNumber)
        return false;
    if ((uint64_t)(s_lastPreparedFrameNumber - frame) > 0x1e)   // unsigned (ja)
        return true;
    Unk_FrameParams* p = &g_1700c30[frame & 0x1f];
    return p->m_9d0 != 0 && p->m_gfxEopTick != 0;
}

// @func 0x009b2060
// Whether the frame after `frame` has +0x9d0, m_gfxEopTick and +0x9e0 set.  Original
// behaviour kept: when GetRenderFrameParams returns NULL the fields are read through NULL.
bool sub_09b2060(int64_t frame)
{
    if (s_lastPreparedFrameNumber <= frame)
        return false;
    Unk_FrameParams* p = (Unk_FrameParams*)sub_09b1e60(frame + 1);
    return p->m_9d0 != 0 && p->m_gfxEopTick != 0 && p->m_9e0 != 0;
}

// @func 0x009b2130
// Destructor (complete object): tail call of the pool destructor.
// @func 0x009b2750 sym=_ZN26Unk_FrameAllocator_14ea6d8D0Ev
// (deleting destructor: pool destructor, then operator delete.)
Unk_FrameAllocator_14ea6d8::~Unk_FrameAllocator_14ea6d8()
{
}

// @func 0x009b2140
// Initialise the frame allocator once with 1 MB from allocator context 8.  The slot +0xe0
// call goes through the vtable.
void sub_09b2140(void)
{
    if (!g_1715040) {
        g_1715040 = true;
        Unk_AllocatorPool_14f47b0* pAlloc = &g_1715120;
        Unk_AllocContext ctx = { 8 };
        pAlloc->vf_e0(sub_0c811e0(0x100000, &ctx), 0x100000);
    }
}

// @func 0x009b21a0
void DisableGameFrame(void)
{
    if (!g_17151f0)
        return;

    // UNRESOLVED: role of byte +0x13d of the cutscene object.
    void* pCutscene = sub_0755580();
    if (pCutscene != NULL && ((uint8_t*)pCutscene)[0x13d] != 0)
        return;

    while (!sub_0c6b620() && !g_1520720->vtbl->slot_38(g_1520720))
        sub_0c823f0(1);

    RECON_ASSERT(sub_09283d0(), "ICollCastJob::IsAllComplete()", s_file, "DisableGameFrame", 0x199);

    sub_09b2140();

    g_1715068 = CurrentFrameParamsSlot();
    Unk_AllocContext ctx0 = { 0x31 };
    g_1715070 = sub_0c7d170(&ctx0);
    Unk_AllocContext ctx1 = { 0xb };
    g_1715078 = sub_0c7d170(&ctx1);
    Unk_AllocContext ctx2 = { 0xc };
    g_1715080 = sub_0c7d170(&ctx2);
    AsAllocator(g_1715080)->vf_c0();
    AsAllocator(g_1715078)->vf_c0();

    CurrentFrameParamsSlot() = NULL;

    Unk_AllocContext ctx3 = { 0x31 };
    RegisterAllocator(&ctx3, FrameAllocator());
    Unk_AllocContext ctx4 = { 0xb };
    RegisterAllocator(&ctx4, FrameAllocator());
    Unk_AllocContext ctx5 = { 0xc };
    RegisterAllocator(&ctx5, FrameAllocator());
    g_1715088 = true;
}

// @func 0x009b23b0
// Undo DisableGameFrame: restore the frame parameters and the three allocators.
void sub_09b23b0(void)
{
    if (!g_17151f0)
        return;

    sub_09b2140();

    if (g_1715088 == true) {
        CurrentFrameParamsSlot() = g_1715068;
        AsAllocator(g_1715080)->vf_c8();
        AsAllocator(g_1715078)->vf_c8();
        Unk_AllocContext ctx0 = { 0x31 };
        RegisterAllocator(&ctx0, g_1715070);
        Unk_AllocContext ctx1 = { 0xb };
        RegisterAllocator(&ctx1, g_1715078);
        Unk_AllocContext ctx2 = { 0xc };
        RegisterAllocator(&ctx2, g_1715080);
        g_1715068 = NULL;
        g_1715070 = NULL;
        g_1715078 = NULL;
        g_1715080 = NULL;
        g_1715088 = false;
    }
}

// @func 0x009b2500
// Like DisableGameFrame for allocator contexts 0x34 / 0x32 (no wait, no slot calls).
void sub_09b2500(void)
{
    if (!g_17151f0)
        return;

    sub_09b2140();

    Unk_AllocContext ctx0 = { 0x34 };
    g_1715090 = sub_0c7d170(&ctx0);
    Unk_AllocContext ctx1 = { 0x32 };
    g_1715098 = sub_0c7d170(&ctx1);
    Unk_AllocContext ctx2 = { 0x34 };
    RegisterAllocator(&ctx2, FrameAllocator());
    Unk_AllocContext ctx3 = { 0x32 };
    RegisterAllocator(&ctx3, FrameAllocator());

    g_17150a0 = CurrentFrameParamsSlot();
    CurrentFrameParamsSlot() = NULL;
    g_17150a8 = true;
}

// @func 0x009b2640
// Undo sub_09b2500.
void sub_09b2640(void)
{
    if (!g_17151f0)
        return;

    sub_09b2140();

    if (g_17150a8 == true) {
        CurrentFrameParamsSlot() = g_17150a0;
        Unk_AllocContext ctx0 = { 0x34 };
        RegisterAllocator(&ctx0, g_1715090);
        Unk_AllocContext ctx1 = { 0x32 };
        RegisterAllocator(&ctx1, g_1715098);
        g_17150a0 = NULL;
        g_1715090 = NULL;
        g_1715098 = NULL;
        g_17150a8 = false;
    }
}

// @func 0x009b2770
// Slot +0x38: empty.  The pool allocator's vtable (0x14f47f8) points to this same function:
// INFERRED an inline empty slot of the pool class emitted in this TU; declared on the derived
// class here because allocator-pool.h does not declare a pool override.
void Unk_FrameAllocator_14ea6d8::vf_38(bool a1, U64 a2)
{
    (void)a1;
    (void)a2;
}

// HaltAllocation [N] (inlined into slots +0x48 and +0x58): always fails.  Bit 6 of the
// job-context byte +0x38 picks the order of the two words.
static inline void HaltAllocation()
{
    Unk_c6acc0_out info;
    bool bit6 = sub_0c6acc0(&info) ? ((uint8_t)info.field_38 & 0x40) >> 6 : false;
    RECON_ASSERTF(false, NULL, s_file, "HaltAllocation", 0x123,
                  "You are using a %s allocator in the %s frame!",
                  bit6 ? "Render" : "Game", bit6 ? "Game" : "Render");
}

// @func 0x009b2780
void* Unk_FrameAllocator_14ea6d8::vf_48(U32 size, U32 align, const char* file, int line, const char* func)
{
    HaltAllocation();
    return Unk_AllocatorPool_14f47b0::vf_48(size, align, file, line, func);
}

// @func 0x009b2870
void Unk_FrameAllocator_14ea6d8::vf_58(void* p, const char* file, int line, const char* func)
{
    HaltAllocation();
    Unk_AllocatorPool_14f47b0::vf_58(p, file, line, func);
}

// @func 0x009b2950
bool Unk_FrameAllocator_14ea6d8::vf_60()
{
    return true;
}

// @func 0x009b2960
bool Unk_FrameAllocator_14ea6d8::vf_68(void* p)
{
    (void)p;
    return false;
}

// @func 0x009b2970 sym=_GLOBAL__sub_I_frame_params.cpp
// (static initialiser: the 32 frame blocks (inline constructor), the frame allocator
// (pool constructor with a NULL name, vtable 0x14ea6d8, __cxa_atexit of its destructor) and
// g_1715060 = false.)
// UNRESOLVED: g_1715060 is stored by the initialiser although it is zero-initialised; the
// owning object (an inline constructor) is unknown, so the store is reproduced directly.
namespace {
struct Unk_InitS1715060 {
    Unk_InitS1715060() { g_1715060 = false; }
};
}
static Unk_InitS1715060 s_initS1715060;
