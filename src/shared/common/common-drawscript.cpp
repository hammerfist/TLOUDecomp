// shared/src/common/common-drawscript.cpp (TU 4, 0xdf10..0x10723, 15 functions).
// Reconstruction by render-104.  Path from the assert strings of RenderFrameJob, KickJob and
// WaitForJob.
//
// The seam between the game frame and the render frame.  GameLoopUpdate (0x67c0) calls KickJob
// once per game frame: it copies the state the renderer needs into the frame block
// (Unk_FrameParams; sub_000ef90), starts RenderFrameJob for that block and prepares the next one.
// RenderFrameJob runs the whole render frame of the block, then optionally submits its command
// buffers again (ReplayLastFrame).  WaitForJob limits how far the render jobs may fall behind.
// The job counter g_17150b0 goes down by one per frame: the job of frame n waits for 1 - n.
//
// Names with image evidence: KickJob, WaitForJob, ReplayLastFrame (inlined into RenderFrameJob),
// lastFrameNumber (assert text), BuildHudContext and RenderFrameJob (registered job names).
// Everything else is a placeholder.
//
// Original and rebuilt code were run natively on the same inputs with every callee stubbed and its
// arguments compared (6000 seeds per entry point, all instructions but padding reached): no difference.
#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"         // Unk_JobDesc, Unk_AllocContext, g_1524a70
#include "unk/corelib-memory.h"  // sub_0c81190, sub_0c811e0, operator new overloads
#include "unk/process.h"         // Clock, Unk_1524a70_18
#include "unk/job.h"             // Unk_JobNameRecord
#include "unk/level.h"           // Unk_GetGameIface, sub_0c81270
#include "unk/camera.h"          // CameraControl, sub_0748060
#include "unk/game-net.h"        // g_158d680, g_15ff120
#include "unk/game-player.h"     // g_160f960, g_15f3600, g_1520400
#include "unk/movie.h"           // Unk_MoviePlayer
#include "unk/ndlib-fx.h"
#include "unk/ndlib-gui.h"       // Unk_HudDrawList, g_1a74350
#include "unk/ndlib-io.h"        // g_1520720, g_179f820, g_1820740
#include "unk/ndlib-water.h"     // Unk_RainMgr, Unk_WaterMgr
#include "unk/ndlib-util.h"      // sub_09b1f00, sub_09b1e60
#include "unk/ndphys.h"          // g_1a999a0
#include "unk/render.h"
#include "unk/sce-gnm.h"         // sub_0dd0420, sub_0e08e30
#include "../corelib/job/job-system.h"          // sub_0c6a850, sub_0c6abd0, sub_0c6ab40
#include "../corelib/memory/allocator-pool.h"   // Unk_Allocator_14f44d8

#define COMMON_DRAWSCRIPT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-drawscript.cpp"

#define UNK_AT(type, p, off) (*(type*)((uint8_t*)(p) + (off)))

// ---- Objects whose classes are file-local to another source file.  Only the member called here
// is declared, with the prototype of its definition. ----
class Unk_ScreenShotCtrl          // t1ps4/game/render/screen-shot-ctrl.cpp
{
public:
    void sub_060f5b0();
};
struct Unk_CutsceneCapture        // gamelib/cutscene/cutscene-capture.cpp
{
    void* sub_075a370() const;
};
struct Unk_CaptureSaveJob         // gamelib/cutscene/cutscene-capture.cpp
{
    void sub_075b9f0();
};
extern Unk_ScreenShotCtrl  g_15fa270;
extern Unk_CutsceneCapture g_163a6e0;
extern Unk_CaptureSaveJob  g_163a760;

// Game object at g_1524a70 +0x08: only its slot 0 is called here [V 0xe0ab].  Role UNRESOLVED.
class Unk_1524a70Obj08
{
public:
    virtual bool vf_00();
};

// Slot +0x38 of *g_173f590, whose result is kept in the frame block +0x138 [V 0xfcb8].
class Unk_173f590Ds
{
public:
    virtual void  vf_00(void* pPackage);
    virtual void  vf_08();
    virtual void  vf_10();
    virtual void  vf_18();
    virtual void  vf_20();
    virtual void  vf_28();
    virtual void  vf_30();
    virtual void* vf_38();   // +0x38
};

// Tail of Unk_SubmitEntry (+0x38..+0x4f, padding in unk/render.h) as ReplayLastFrame uses it [V].
struct Unk_SubmitEntryTail
{
    int64_t m_38;   // +0x38 index of the first label reset in the frame's table at +0xa00
    int64_t m_40;   // +0x40 number of label resets
    int64_t m_48;   // +0x48 number of kind-5 markers in the draw command buffer
};
static inline Unk_SubmitEntryTail* EntryTail(Unk_SubmitEntry* e)
{
    return (Unk_SubmitEntryTail*)e->pad_38;
}
// Label reset: *m_p = m_value before a replay.  0x18 bytes [V 0xebf7, 0xec07].
struct Unk_SubmitLabelReset
{
    uint64_t* m_p;       // +0x00
    uint64_t  m_value;   // +0x08
    uint64_t  m_10;      // +0x10 not read here
};

void BuildHudContext(uint64_t arg);
void RenderFrameJob(uint64_t arg);

static inline uint8_t* Opt(uint32_t off) { return g_181a770 + off; }
static inline int32_t& OptI(uint32_t off) { return *(int32_t*)(g_181a770 + off); }

static inline Unk_FrameParams* CurrentFrame() { return (Unk_FrameParams*)sub_09b1f00(); }

// Allocator of a context id, seen through the class view (slots +0x18, +0x38, +0x40, +0xb0).
static inline Unk_Allocator_14f44d8* AllocatorOf(uint32_t id)
{
    Unk_AllocContext ctx;
    ctx.field_00 = id;
    return reinterpret_cast<Unk_Allocator_14f44d8*>(sub_0c7d170(&ctx));
}

// The frame's HUD draw list (+0x880, taken from the queue by sub_000ef90).
static inline const Unk_HudDrawList* FrameHudList(const Unk_FrameParams* f)
{
    return (const Unk_HudDrawList*)f->m_880;
}

// Colour constant of the HUD shaders back to zero (pool +0x1240 of g_1a74350, block 4) and the
// same value into Begin_Actual's cache.  The block on the stack is 0x40 bytes [V 0xdf4e, 0xdf64].
static inline void ResetHudColor(Unk_GfxContext* pCtx)
{
    Unk_Vec4f block[4] = {};
    const void* blocks[7] = { NULL, NULL, NULL, NULL, block, NULL, NULL };
    sub_0b63030(g_1a74350 + 0x1240, pCtx, blocks, NULL, false);
    UnkR_Store(g_181e620, _mm_setzero_ps());
}

// 'DrawHud' part after the target set-up.  No callers (inlined into BuildHudContext): letterbox,
// HUD draw list, debug text.
// @func 0x0000df10
void sub_000df10(Unk_WindowContext* pWin, const Unk_HudDrawList* pList)
{
    sub_0ba1800(&g_1a7b940, pWin);
    ResetHudColor(pWin->m_08);
    sub_0aae310(UNK_AT(void*, g_177f750.m_18, 0x08));
    sub_0af11a0(pWin, pList);
    sub_0bac140(pWin);
    sub_0030580(pWin);
}

// Second part of the HUD draw list (from the 0x3043 marker).  No callers (inlined into sub_000e150).
// @func 0x0000dfd0
void sub_000dfd0(Unk_WindowContext* pWin, const Unk_HudDrawList* pList)
{
    ResetHudColor(pWin->m_08);
    sub_0af11e0(pWin, pList);
}

// Foreground objects drawn over the HUD into target set 0x56 (caller sub_000e150, only with
// settings +0x6df): the frame's view snapshot (+0x128) unless the game object at g_1524a70 +0x08
// refuses it, then the menu host's own drawing.  The depth surface is cleared before each.
// @func 0x0000e060
void sub_000e060(Unk_WindowContext* pWin)
{
    Unk_RenderTargetMgr* rt = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0abd6e0(g_17a1290, pWin->m_08, 0x56, 0, 0, false);
    const Unk_FgViewSnapshot* pSnap = (const Unk_FgViewSnapshot*)CurrentFrame()->m_118[2];
    if (pSnap && pSnap->m_set && !(*(Unk_1524a70Obj08**)g_1524a70.pad_08)->vf_00()) {
        sub_0b30fa0(pWin->m_08, UNK_AT(Unk_RtDepthTarget*, rt, 0x6378)->m_surfaces, 1, 0, 1, 1.0f);
        sub_0ad3d60(pWin, pSnap);
    }
    void* pMh = g_158d680 + 0x10;
    if (sub_031c080(pMh)) {
        sub_0b30fa0(pWin->m_08, UNK_AT(Unk_RtDepthTarget*, rt, 0x6378)->m_surfaces, 1, 0, 1, 1.0f);
        sub_031c0c0(pMh);
    }
}

// Final 2D pass of the frame (caller RenderFrameJob): the second part of the HUD list before
// or after sub_000e060 (byte +0x898 of the frame: the menu 0x15ac7631 is open), then one of the
// four output passes of TU 1337 by settings +0x1b7 / +0x1b8 / +0x7d2, and sub_0a97520.
// @func 0x0000e150
void sub_000e150()
{
    Unk_WindowContext win(0, NULL);
    const Unk_FrameParams* pFrame = CurrentFrame();
    sub_0abd6e0(g_17a1290, win.m_08, 0x55, 0, 0, false);
    {
        Unk_WindowContext win2(2, NULL);
        sub_0ac4db0(&win2);
        sub_0b30060(win.m_08, 0.0f, 0.0f, (float)g_179f820.field_08, (float)g_179f820.field_0c, 0.0f, 1.0f);
        if (pFrame->m_880[0x18]) {
            sub_000dfd0(&win, FrameHudList(pFrame));
            sub_0bac140(&win);
        }
        if (*Opt(0x6df))
            sub_000e060(&win);
        if (!pFrame->m_880[0x18]) {
            sub_000dfd0(&win, FrameHudList(pFrame));
            sub_0bac140(&win);
        }
        if (*Opt(0x1b7)) {
            if (*Opt(0x1b8))
                sub_0b8b730(win.m_08);
            else
                sub_0b8b520(win.m_08);
        } else if (*Opt(0x7d2)) {
            sub_0b8ba60(win.m_08);
        } else {
            sub_0b8b920(win.m_08);
        }
    }
    sub_0a98230(g_178c78c, win.m_08);
    sub_0a97520(&g_177f750);
}

// Job 'BuildHudContext' (started by sub_000e540 while the main draw runs): records the HUD into
// target set 0x55 or 0x54 (settings +0x7d0) under the GPU marker 'DrawHud'.  The argument is
// not read.
// @func 0x0000e3c0
void BuildHudContext(uint64_t)
{
    Unk_WindowContext win(2, NULL);
    sub_0b32ad0(win.m_08, "DrawHud");
    sub_0abd6e0(g_17a1290, win.m_08, *Opt(0x7d0) ? 0x55 : 0x54, 0, 0, false);
    const Unk_HudDrawList* pList = FrameHudList(CurrentFrame());
    sub_0b30060(win.m_08, 0.0f, 0.0f, (float)g_179f820.field_08, (float)g_179f820.field_0c, 0.0f, 1.0f);
    sub_000df10(&win, pList);
    sub_0bac140(&win);
    sub_0b32ae0(win.m_08);
}

// Hook of sub_0a96dc0 around the main draw: begin starts BuildHudContext with a counter in
// *pCounter, end waits for it and clears it.
// @func 0x0000e540
void sub_000e540(bool begin, uint64_t* pCounter)
{
    Unk_JobHandle** ppCounter = (Unk_JobHandle**)pCounter;
    if (begin) {
        Unk_JobDesc desc = {};
        desc.field_00 = BuildHudContext;
        sub_0c6ad30(&desc, 1, ppCounter, "", 0, "", 5, 0x3f);
    } else if (*ppCounter) {
        sub_0c6b090(*ppCounter, 0, 0);
        *ppCounter = NULL;
    }
}

// Opens a device context of the current frame (allocator context 0x32) and its command buffer 0.
static inline Unk_GfxContext* BeginContext(const char* name)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)name, 0xffffffff, (void*)CurrentFrame()->m_000, &ctx);
    sub_0b2b930(pCtx, 0);
    return pCtx;
}
static inline void EndContext(Unk_GfxContext* pCtx)
{
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, NULL);
    sub_0b3ac80(pCtx);
}

void sub_0010590(Unk_GfxContext* pCtx);
void sub_00105e0(Unk_GfxContext* pCtx);
static void sub_0010670(const uint32_t* pPacket, void* pUser);
static void sub_00106a0(const uint32_t* pPacket, void* pUser);

static inline bool EndOfPipeReached(const Unk_FrameParams* f)
{
    return *(const volatile uint64_t*)&f->m_gfxEopTick != 0;
}

// [N assert function 'ReplayLastFrame'; inlined into RenderFrameJob]  Once the frame's GPU work is
// done, submits all its command buffers `count` more times.  Each pass resets the labels, rewrites
// (sub_0b4fcd0) and counts the kind-5 markers of every draw command buffer, submits everything,
// then patches the opcode-0x59 packets one by one (sub_0b4fd90; INFERRED: each one lets the GPU go
// on) and waits for the entry's label to reach the frame number again.  Entries named 'Dummy Context' are submitted but not waited for.
static inline void ReplayLastFrame(int32_t count)
{
    if (count <= 0)
        return;
    Unk_FrameParams* pFrame = CurrentFrame();
    while (!EndOfPipeReached(pFrame))
        sub_0c823f0(1);

    for (int32_t pass = 0; pass != count; ++pass) {
        const uint64_t numEntries = pFrame->m_9f8;
        for (uint64_t i = 0; i < numEntries; ++i) {
            Unk_SubmitEntry* e = &pFrame->m_9f0[i];
            const Unk_SubmitEntryTail* t = EntryTail(e);
            const Unk_SubmitLabelReset* r = (const Unk_SubmitLabelReset*)pFrame->m_a00 + t->m_38;
            for (int64_t k = t->m_40; k > 0; --k, ++r)
                *r->m_p = r->m_value;
            *e->m_20 = pFrame->m_000 - 1;
        }
        for (uint64_t i = 0; i < numEntries; ++i) {
            Unk_SubmitEntry* e = &pFrame->m_9f0[i];
            int64_t numMarkers[2] = { 0, 0 };
            sub_0b4eea0((const uint32_t*)e->m_08, e->m_18, sub_0010670, numMarkers);
            EntryTail(e)->m_48 = numMarkers[0];
        }
        for (uint64_t i = 0; i < numEntries; ++i) {
            Unk_SubmitEntry* e = &pFrame->m_9f0[i];
            if (e->m_00) {
                uint32_t size = e->m_18;
                void* pDcb = e->m_08;
                sub_0dd0420(e->m_00, 1, &pDcb, &size);
            } else {
                sub_0e08e30(1, &e->m_08, &e->m_18, &e->m_10, &e->m_1c);
            }
            if (strcmp(e->m_30, "Dummy Context") == 0)   // character loop inlined in the image
                continue;
            for (int64_t k = 0; k < EntryTail(e)->m_48; ++k) {
                int64_t state[2] = { 0, k };
                sub_0b4eea0((const uint32_t*)e->m_08, e->m_18, sub_00106a0, state);
            }
            // The assert fires once, after 2000 polls; the wait then goes on.
            for (int64_t retries = 1999; *e->m_20 != pFrame->m_000; --retries) {
                sub_0c823f0(1);
                if (retries == 0) {
                    sub_0b4f020((const uint32_t*)e->m_08, e->m_18);
                    RECON_ASSERTF(false, NULL, COMMON_DRAWSCRIPT_FILE, "ReplayLastFrame", 0x2e4,
                                  "GPU never completed submission of GfxContext '%s'", e->m_30);
                }
            }
        }
    }
}

// Job 'RenderFrameJob': the render frame of one frame block (arg).  Makes the block current,
// resets the render frame allocators (contexts 0x32, 0x33, 0x2f, 0x34), begins the frame, runs the
// effect and water updates, the main draw (sub_0a96dc0), the 2D pass (sub_000e150), the emblem,
// the screen shot back ends and the closing context, then the optional replay, and last waits for
// the GPU to finish the frame settings +0x7bc behind.
// @func 0x0000e5d0
void RenderFrameJob(uint64_t arg)
{
    Unk_FrameParams* pFrame = (Unk_FrameParams*)arg;
    sub_09b1f40(pFrame);
    g_17aaa22 = 1;
    pFrame->m_8e8[0] = __builtin_ia32_rdtsc();

    AllocatorOf(0x32)->vf_38(false, 0);
    AllocatorOf(0x33)->vf_38(false, 0);
    pFrame->m_850 = AllocatorOf(0x32)->vf_b0();
    pFrame->m_858 = AllocatorOf(0x33)->vf_b0();
    AllocatorOf(0x2f)->vf_38(false, 0);
    sub_0bb9e30();
    sub_0aed220(&g_181af80);   // INFERRED argument: rdi is not loaded here and never read there

    void* const p118 = (void*)pFrame->m_118[0];
    const Unk_RenderCamera* const pCam = (const Unk_RenderCamera*)pFrame->m_0d8[0];
    Unk_1a88070* const pSettings = (Unk_1a88070*)pFrame->m_0d8[1];
    void* const pInstances = (void*)pFrame->m_118[1];
    AllocatorOf(0x34)->vf_18();
    sub_0b3aa70();
    sub_0b28d20(0);

    EndContext(BeginContext("RenderFrameBegin"));

    sub_0aa4870(pCam);
    BeginFrame(&g_177f750, pCam, (uint8_t*)pFrame, pSettings, p118, pInstances);
    UpdateSamplers(g_1a51360, *(const uint32_t*)Opt(0x37c), *(const float*)Opt(0x378));
    if (UNK_AT(uint8_t, g_1520720, 0x2a650)) {
        Unk_WindowContext win(0, NULL);
        ((Unk_MoviePlayer*)g_1520720)->sub_083cb30(&win);
    }
    sub_0c104f0(g_1a926b0);
    ((Unk_WaterMgr*)g_1a999a0)->sub_0c192b0();
    ((Unk_RainMgr*)g_1a94480)->sub_0c13e20();
    ((Unk_RainMgr*)g_1a94480)->sub_0c14440();
    sub_0a350c0(g_172e520);
    sub_0c12200((Unk_RippleMgr*)g_1a93220);
    sub_0c122c0((Unk_RippleMgr*)g_1a93220);

    {
        const Unk_FrameParams* f = CurrentFrame();
        if (f->m_180) {
            Unk_GfxContext* pCtx = UNK_AT(Unk_GfxContext*, f->m_180, 0x810);
            if (pCtx)
                sub_0b3ac80(pCtx);
        }
        if (f->m_178) {
            Unk_GfxContext* pCtx = *(Unk_GfxContext**)f->m_178;
            if (pCtx)
                sub_0b3ac80(pCtx);
        }
    }
    sub_0088a30(g_156efa0);

    uint8_t* const pFlags = g_15eed78;
    if (pFlags[0x15] | pFlags[0x16] | pFlags[0x18] | pFlags[0x19] | pFlags[0x1a]) {
        Unk_WindowContext win(1, NULL);
        // The four callees are empty in this build.
        if (pFlags[0x15] | pFlags[0x16])
            sub_04f6bc0(g_15eed78, &win);
        if (pFlags[0x18])
            sub_04f6bd0(g_15eed78, &win);
        if (pFlags[0x19])
            sub_04f6be0(g_15eed78, &win);
        if (pFlags[0x1a])
            sub_04f6bf0(g_15eed78, &win);
    }
    sub_0aa4840();
    g_15fa270.sub_060f5b0();   // the caller also passes view 0 in rsi, never read [V 0xe953]
    sub_0939580((int32_t)CurrentFrame()->m_000);
    sub_0a96dc0(&g_177f750, AddGameRuntimeLights, (void*)sub_0010590, (void*)sub_00105e0, sub_000e540);
    sub_000e150();
    {
        Unk_WindowContext win(1, NULL);
        // The result goes to sub_0a34fb0 in esi, which never reads it [V 0xe9b4].
        g_1520720->vtbl->slot_38(g_1520720);
        sub_0a34fb0(g_172e520);
        if (!g_1520720->vtbl->slot_38(g_1520720) && *Opt(0x6df)) {
            sub_0c10ac0(g_1a999a0);
            const Unk_FrameParams* f = CurrentFrame();
            if (f->m_0b8) {
                Unk_AllocContext ctx;
                ctx.field_00 = 0x32;
                Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"EmblemDraw", 0xffffffff, (void*)f->m_000, &ctx);
                sub_0b2b930(pCtx, 0);
                RenderEmblem(pCtx, (void*)f->m_0b8);
                EndContext(pCtx);
            }
        }
        sub_0a87560(&g_177f750);
        g_1a7b960.sub_0ba3070();
        g_1a7b960.sub_0ba3bf0();
        g_1a7b960.sub_0ba3c80();
    }
    sub_0b8fc70(g_1a78788, CurrentFrame()->m_000);

    {
        Unk_GfxContext* pCtx = BeginContext("RenderFrameEnd");
        sub_0b0a120(g_1820740);
        sub_0b2bc10(pCtx);
        EndContext(pCtx);
    }
    sub_0a97640();
    sub_0a81830(sub_0a81860());
    *Opt(0x36) = 0;
    OptI(0x3c) = 0;
    if (*Opt(0xcf))
        ReplayLastFrame(OptI(0xd0));

    g_163a760.sub_075b9f0();
    const int64_t waitFrame = pFrame->m_000 - (int64_t)*(const uint32_t*)Opt(0x7bc);
    if (waitFrame >= 0)
        WaitOnContextDone(waitFrame, &g_178b808);
    pFrame->m_8e8[1] = __builtin_ia32_rdtsc();
    sub_09b1f40(NULL);
    g_17aaa22 = 0;
}

// Reader side of the background manager's +0x190 word (same idiom as dmenu-render.cpp).
static inline void Ds_ReadLock(volatile int64_t* p)
{
    for (;;) {
        const int64_t v = *p & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(p, v, v + 1) == v)
            break;
    }
    _mm_lfence();
}
static inline void Ds_ReadUnlock(volatile int64_t* p)
{
    _mm_sfence();
    __sync_fetch_and_sub(p, 1);
}
static inline Unk_BackgroundMgr* BgMgr() { return (Unk_BackgroundMgr*)g_179fe00; }
static inline uint32_t NumBackgrounds()
{
    Ds_ReadLock(&BgMgr()->m_190);
    const uint32_t n = *(volatile uint32_t*)&BgMgr()->m_numBackgrounds;
    Ds_ReadUnlock(&BgMgr()->m_190);
    return n;
}
static inline const Unk_Background* GetBackground(int32_t i)
{
    Ds_ReadLock(&BgMgr()->m_190);
    const Unk_Background* pBg = *(Unk_Background* volatile*)&BgMgr()->m_bgs[i];
    Ds_ReadUnlock(&BgMgr()->m_190);
    return pBg;
}
// Flag word of the running frame: the render copy inside a render-frame job, else the game copy.
static inline const Unk_BgFlags& BackgroundFlags(const Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    return (sub_0c6acc0(&info) && info.field_38 < 0) ? pBg->m_120 : pBg->m_11c;
}

// Clock copy without the time scale (+0x00 and +0x04 are not copied) [V 0x10172..0x1025f].
static inline void CopyClock(Unk_FrameParamsClock* pDst, const Clock* pSrc)
{
    Clock* d = reinterpret_cast<Clock*>(pDst);
    d->field_08 = pSrc->field_08;
    d->field_0c = pSrc->field_0c;
    d->m_frame = pSrc->m_frame;
    d->field_14 = pSrc->field_14;
    d->m_deltaTime = pSrc->m_deltaTime;
    d->field_1c = pSrc->field_1c;
    d->field_20 = pSrc->field_20;
    d->pad_22 = pSrc->pad_22;
    d->field_24 = pSrc->field_24;
    d->field_28 = pSrc->field_28;
    d->field_2c = pSrc->field_2c;
    d->field_30 = pSrc->field_30;
    d->field_38 = pSrc->field_38;
    d->field_40 = pSrc->field_40;
}

// z axis of the rotation quaternion q; the w lane holds 2 * (y * z - w * x) as computed in the
// image [V 0xf2d4..0xf32c].
static inline __m128 QuatZAxis(__m128 q)
{
    const __m128 x = _mm_permute_ps(q, 0x00);
    const __m128 y = _mm_permute_ps(q, 0x55);
    const __m128 z = _mm_permute_ps(q, 0xaa);
    const __m128 w = _mm_permute_ps(q, 0xff);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(),
                                _mm_add_ps(_mm_permute_ps(sq, 0x00), _mm_permute_ps(sq, 0x55)));
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Virtual slot +0x220 of a camera, called with the address of a position to fill; true when it did
// [V 0xf351..0xf366].  unk/camera.h types the slot as `I32 vf_220()` from the base's `return 0`.
static inline bool CameraSlot220(CameraControl* pCam, Unk_Vec4f* pOut)
{
    typedef bool (*Fn)(CameraControl*, Unk_Vec4f*);
    return (*(Fn**)pCam)[0x220 / 8](pCam, pOut);
}

// Memory of the game-to-render copies (allocator context 0x31).
static inline void* FrameAlloc(uint64_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    return sub_0c81190(size, &ctx);
}
static inline void* FrameAllocArray(uint64_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    return sub_0c811e0(size, &ctx);
}
static inline void* FrameAllocAligned(uint64_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    return sub_0c81270(size, &ctx, 0x10);
}

// Copy of a pointer list of the ambient-shadow object (pointer at listOff, u32 count after it).
static inline void CopyOccluderList(uint64_t* pCount, void*** pppCopy, uint32_t listOff)
{
    *pCount = UNK_AT(uint32_t, g_1961cd8, listOff + 8);
    *pppCopy = (void**)FrameAllocArray(*pCount * sizeof(void*));
    const uint64_t n = *pCount;
    for (uint64_t i = 0; i < n; ++i)
        (*pppCopy)[i] = UNK_AT(void**, g_1961cd8, listOff)[i];
}

// Previous non-zero delta time, 1/16 at start (.data 0x15181a4) [V 0x1026f, 0x10279].
static float g_15181a4 = 0.0625f;

// Copies the game state of this frame into the frame block for the render frame (caller KickJob;
// the job counter is created on the first call).  Most copies are allocated in context 0x31.
// Offsets without a field in Unk_FrameParams are written through UNK_AT.
// @func 0x0000ef90
void sub_000ef90(Unk_FrameParams* pFrame)
{
    if (!g_17150b0)
        g_17150b0 = sub_0c6a5e0("", 0, "", 1);
    pFrame->m_000 = UNK_AT(int64_t, g_156a480, 0x28);

    // Camera 0 (the padding at +0x258, +0x277 and +0x288 is not copied in the image).
    Unk_RenderCamera* pCam = (Unk_RenderCamera*)FrameAlloc(sizeof(Unk_RenderCamera));
    *pCam = *(const Unk_RenderCamera*)sub_0aa82a0(0);
    pFrame->m_0d8[0] = (uint64_t)pCam;

    // Camera manager 0: position +0x120, rotation +0x130 (kept as its z axis); +0x900 is the position
    // given by the active camera, or the same position.
    UNK_AT(Unk_Vec4f, pFrame, 0x910) = UNK_AT(const Unk_Vec4f, sub_0748060(0), 0x120);
    UnkR_Store(UNK_AT(Unk_Vec4f, pFrame, 0x920),
               QuatZAxis(UnkR_Load(UNK_AT(const Unk_Vec4f, sub_0748060(0), 0x130))));
    CameraControl* pControl = sub_0748420(sub_0748060(0), false);
    if (!pControl || !CameraSlot220(pControl, &UNK_AT(Unk_Vec4f, pFrame, 0x900)))
        UNK_AT(Unk_Vec4f, pFrame, 0x900) = UNK_AT(Unk_Vec4f, pFrame, 0x910);

    // Throw arc.  The four stores are its inline constructor; the copy overwrites them.
    Unk_160f960* pArc = (Unk_160f960*)FrameAlloc(0xa0);
    memset((void*)&pArc->m_60, 0, sizeof(pArc->m_60));
    pArc->m_80 = 0;
    pArc->m_88 = g_1520400;
    memcpy((void*)pArc, &g_160f960, 0xa0);
    pFrame->m_140[0] = (uint64_t)pArc;

    const uint8_t* pLut = UNK_AT(const uint8_t*, sub_0aae490(), 0x2f8);
    pFrame->m_158 = *(const float*)(pLut + 0x10);
    memcpy(&pFrame->m_140[1], pLut, 0x10);
    pFrame->m_874 = sub_0610650((Unk_GameHud*)g_15ff120);
    pFrame->m_878 = sub_0610660((Unk_GameHud*)g_15ff120);

    // TU 1274 object: count +0x04, 16-byte records from +0x08, two bytes at +0x02.
    const uint32_t numRecords = *(const uint32_t*)(g_180cbc0 + 4);
    if (numRecords) {
        const uint64_t size = (uint64_t)numRecords * 0x10;
        void* p = FrameAllocArray(size);
        memcpy(p, g_180cbc0 + 8, size);
        pFrame->m_160 = (uint64_t)p;
    } else {
        pFrame->m_160 = 0;
    }
    pFrame->m_168 = numRecords;
    pFrame->m_16c = g_180cbc0[2];
    pFrame->m_16d = g_180cbc0[3];
    UNK_AT(bool, pFrame, 0x174) = ((const Unk_ListenMode*)g_178c858)->sub_0a9d5e0(0);
    UNK_AT(bool, pFrame, 0x175) = ((const Unk_ListenMode*)g_178c858)->sub_0a9d5e0(1);

    // Render settings block 0.
    void* pSettings = FrameAlloc(0x1110);
    memcpy(pSettings, g_1a85e50, 0x1110);
    pFrame->m_0d8[1] = (uint64_t)pSettings;

    // Reflection plane record 0 (the padding at +0x08, +0x68 and +0x124 is not copied).
    uint8_t* pRefl = (uint8_t*)FrameAlloc(0x130);
    const uint8_t* pReflSrc = (const uint8_t*)sub_0aa64f0(g_179ca70);
    memcpy(pRefl, pReflSrc, 8);
    memcpy(pRefl + 0x10, pReflSrc + 0x10, 0x58);
    memcpy(pRefl + 0x70, pReflSrc + 0x70, 0xb4);
    pFrame->m_118[0] = (uint64_t)pRefl;

    // HDR output: +0x7da TV support, +0x7db set when it appears, +0x7ec the mode in use.
    const bool hadHdr = *Opt(0x7da) != 0;
    const bool hasHdr = DoesTvSupportHdr();
    *Opt(0x7da) = hasHdr;
    if (hadHdr != hasHdr && hasHdr)
        *Opt(0x7db) = 1;
    if (OptI(0x7e8) >= 0)
        OptI(0x7ec) = OptI(0x7e8);
    else if (OptI(0x7e4) == 0 || !hasHdr)
        OptI(0x7ec) = 0;
    else if (sub_02f0ba0(g_158bf10) && g_158bf10[0xd8] && *(const int32_t*)(g_158bf10 + 0x1d0))
        OptI(0x7ec) = 1;
    else
        OptI(0x7ec) = 3;

    // Display mode (+0xf0, +0x7d0, +0x21d) from +0x7fc and the game interface word +0x2f64, applied
    // when either changed and sub_0b28670 allows it.
    static bool    s_prevIface2f64 = UNK_AT(int32_t, g_1524a70.field_00, 0x2f64) != 0;   // g_1565b60
    static int32_t s_prevOpt7fc;                                                        // g_1565b70
    const int32_t opt7fc = OptI(0x7fc);
    if ((UNK_AT(int32_t, g_1524a70.field_00, 0x2f64) != (int32_t)s_prevIface2f64 || opt7fc != s_prevOpt7fc) &&
        sub_0b28670()) {
        if (opt7fc == 1) {
            OptI(0xf0) = 8;
            *Opt(0x7d0) = 0;
            *Opt(0x21d) = 1;
        } else if (opt7fc == 0 && UNK_AT(int32_t, g_1524a70.field_00, 0x2f64) == 0) {
            OptI(0xf0) = 4;
            *Opt(0x7d0) = 1;
            *Opt(0x21d) = 0;
        } else {
            // With +0x7fc 0 this is reached only when the interface word is not 0.
            OptI(0xf0) = UNK_AT(int32_t, g_1524a70.field_00, 0x2f64) == 0 ? 5 : 0;
            *Opt(0x7d0) = 1;
            *Opt(0x21d) = 1;
        }
    }
    s_prevOpt7fc = OptI(0x7fc);
    s_prevIface2f64 = UNK_AT(int32_t, g_1524a70.field_00, 0x2f64) != 0;

    // Render options and debug options.
    Unk_RenderOptions* pOptions = (Unk_RenderOptions*)FrameAllocAligned(0x810);
    sub_0aeaf10(pOptions);
    memcpy((void*)pOptions, g_181a770, 0x801);
    pFrame->m_0d8[2] = (uint64_t)pOptions;
    Unk_AllocContext debugCtx;
    debugCtx.field_00 = 0x31;
    Unk_1526120* pDebug = new (&debugCtx, 0x10u) Unk_1526120;
    memcpy((void*)pDebug, g_1526120, 0xb4);
    pFrame->m_0d8[3] = (uint64_t)pDebug;
    pFrame->m_8e0 = g_1520720->vtbl->slot_38(g_1520720);

    {
        Unk_FgInstanceList list;
        sub_0accd20(&list);
        pFrame->m_118[1] = (uint64_t)sub_0acd210(&list);
    }

    // Cloud shadow: the pass and material whose name is 'CloudShadow' in the material table of the
    // last background with flag bits 6 and 1.
    const uint8_t* pFrameSettings = (const uint8_t*)pFrame->m_0d8[1];
    UNK_AT(uint8_t, pFrame, 0x820) = *Opt(0x14b) ? pFrameSettings[0x217] : 0;
    UNK_AT(const Unk_NgenMatParam*, pFrame, 0x810) = NULL;
    UNK_AT(const Unk_NgenMaterial*, pFrame, 0x818) = NULL;
    if (pFrameSettings[0x70c]) {
        const Unk_Background* pCloudBg = NULL;
        for (int32_t i = 0; (uint32_t)i < NumBackgrounds(); ++i) {
            if (BackgroundFlags(GetBackground(i)).m_b6 && BackgroundFlags(GetBackground(i)).m_b1)
                pCloudBg = GetBackground(i);
        }
        if (pCloudBg) {
            // Material table: u16 count +0x02, 0x28-byte entries +0x08, string table +0x28.
            const uint8_t* pTable = (const uint8_t*)pCloudBg->m_0d0;
            const uint64_t numMaterials = *(const uint16_t*)(pTable + 2);
            if (numMaterials) {
                const uint8_t* pEntries = *(const uint8_t* const*)(pTable + 8);
                for (uint64_t i = 0; i < numMaterials; ++i) {
                    const Unk_NgenMaterial* pMat = *(const Unk_NgenMaterial* const*)(pEntries + i * 0x28);
                    const int32_t numPasses = (int32_t)pMat->m_00;
                    if (numPasses == 0)
                        continue;
                    Unk_NgenMatParam** ppPasses = pMat->m_08;
                    for (int32_t k = 0; k != numPasses; ++k) {
                        // Original behaviour: a NULL pass array gives a NULL pass, read anyway.
                        const Unk_NgenMatParam* pPass = ppPasses ? ppPasses[k] : NULL;
                        const uint16_t nameIndex = pPass->m_20->m_98->m_00;
                        const Unk_NgenStringTable* pStrings =
                            *(const Unk_NgenStringTable* const*)(pTable + 0x28);
                        const char* name = pStrings->m_00 > nameIndex ? pStrings->m_08[nameIndex]
                                                                      : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
                        // Character loop inlined in the image; only the first match is kept.
                        if (strcmp(name, "CloudShadow") == 0 &&
                            UNK_AT(const Unk_NgenMatParam*, pFrame, 0x810) == NULL) {
                            UNK_AT(const Unk_NgenMatParam*, pFrame, 0x810) = pPass;
                            UNK_AT(const Unk_NgenMaterial*, pFrame, 0x818) = pMat;
                        }
                    }
                }
            }
        }
    }

    // Foreground view snapshot of the menu host (TU 382), drawn by sub_000e060.
    Unk_FgViewSnapshot* pSnap = (Unk_FgViewSnapshot*)FrameAlloc(sizeof(Unk_FgViewSnapshot));
    *pSnap = *(const Unk_FgViewSnapshot*)sub_031c010(g_158d680 + 0x10);
    pFrame->m_118[2] = (uint64_t)pSnap;

    // HUD draw list; its last byte then says whether the menu 0x15ac7631 is open.
    const Unk_HudDrawList hudList = g_181db90.sub_0af1200();
    memcpy(pFrame->m_880, &hudList, sizeof(pFrame->m_880));
    pFrame->m_880[0x18] = sub_0317300(g_158d680) == 0x15ac7631;

    pFrame->m_130[0] = sub_08cd070((Unk_ParticleMgr*)g_16970f0);
    pFrame->m_130[1] = (uint64_t)((Unk_173f590Ds*)g_173f590)->vf_38();
    pFrame->m_1a0[1] = (uint64_t)sub_0a69ed0(UNK_AT(uint64_t, g_156a480, 0x28), false);
    pFrame->m_1a0[0] = (uint64_t)g_163a6e0.sub_075a370();
    UNK_AT(bool, pFrame, 0x16e) = sub_04ab1a0() != NULL;

    // +0x170 and +0x868 (a divisor the shadow passes compare with; role UNRESOLVED) come from the
    // settings block while option +0x177 is set, from options +0x178 / +0x179 otherwise; option +0x21d
    // overrides both.
    const uint8_t* pFs = (const uint8_t*)pFrame->m_0d8[1];
    const bool useSettings = *Opt(0x177) != 0;
    const uint32_t v179 = useSettings ? *(const uint32_t*)(pFs + 0x47c) : *Opt(0x179);
    const bool opt21d = *Opt(0x21d) != 0;
    uint32_t mode = 2;
    if (!opt21d)
        mode = (useSettings ? *(const uint32_t*)(pFs + 0x478) : *Opt(0x178)) != 0;
    UNK_AT(uint32_t, pFrame, 0x170) = mode;
    UNK_AT(uint64_t, pFrame, 0x868) = opt21d ? 1 : (v179 ? 4 : 0x10);
    const uint32_t flags = sub_0a86f60(&g_177f750);
    UNK_AT(uint32_t, pFrame, 0x870) = flags;
    UNK_AT(bool, pFrame, 0x821) = sub_0a86fd0(&g_177f750, flags);

    // God rays: u32 count, 0x80-byte records from +0x10.
    void* pGodRays = FrameAllocArray((uint64_t)*(const uint32_t*)g_17585f0 << 7);
    const uint64_t numGodRays = *(const uint32_t*)g_17585f0;
    UNK_AT(uint64_t, pFrame, 0x828) = numGodRays;
    UNK_AT(void*, pFrame, 0x0f8) = pGodRays;
    memcpy(pGodRays, g_17585f0 + 0x10, numGodRays << 7);
    sub_0a6a220((U32*)g_17585f0);

    sub_0acaf60(&g_180ca80, (uint8_t*)pFrame);

    // Occluder lists of the ambient-shadow object.
    CopyOccluderList(&UNK_AT(uint64_t, pFrame, 0x830), &UNK_AT(void**, pFrame, 0x100), 0x160);
    CopyOccluderList(&UNK_AT(uint64_t, pFrame, 0x838), &UNK_AT(void**, pFrame, 0x108), 0x170);
    CopyOccluderList(&UNK_AT(uint64_t, pFrame, 0x840), &UNK_AT(void**, pFrame, 0x110), 0x180);

    // Flashlight slots (constructed, then overwritten).
    Unk_AllocContext slotCtx;
    slotCtx.field_00 = 0x31;
    Unk_FlashlightSlot* pSlots = new (&slotCtx) Unk_FlashlightSlot[13];
    memcpy((void*)pSlots, g_15f3600, sizeof(g_15f3600));
    pFrame->m_1b0 = (uint64_t)pSlots;

    const Unk_1524a70_18* pTiming = g_1524a70.field_18;
    CopyClock(&pFrame->m_008, &pTiming->field_90);
    CopyClock(&pFrame->m_050, &g_1524a70.field_18->field_120);

    // +0x87c = options +0x478 * (1/60) / max(last non-zero delta time, 1/60).
    float dt = pTiming->field_90.m_deltaTime;
    if (dt == 0.0f)
        dt = g_15181a4;
    else
        g_15181a4 = dt;
    const float kFrame = 1.0f / 60.0f;
    UNK_AT(float, pFrame, 0x87c) = kFrame * *(const float*)Opt(0x478) / (dt > kFrame ? dt : kFrame);

    if (*Opt(0x35))
        AllocatorOf(0x31)->vf_40();
}

// [N]  Once per game frame (GameLoopUpdate 0x67c0): fills the current frame block, starts its
// RenderFrameJob and prepares the block of the next frame.  Settings +0x7b8 is the number of frames
// the render job may lag: 0 waits for the job here, a change of the value waits until the GPU has
// finished the frame (the previous one when it became -1); negative values skip the commit here.
// @func 0x000102e0
void KickJob()
{
    static int64_t lastFrameNumber = -1;   // g_15181a8 [N assert text]
    static int32_t s_prevOpt7b8 = -1;      // g_15181b0

    Unk_FrameParams* pFrame = CurrentFrame();
    RECON_ASSERT(lastFrameNumber + 1 == UNK_AT(int64_t, g_156a480, 0x28),
                 "(lastFrameNumber + 1) == g_pFrameState->m_frameCount", COMMON_DRAWSCRIPT_FILE, "KickJob", 0x4c4);
    lastFrameNumber = UNK_AT(int64_t, g_156a480, 0x28);
    sub_000ef90(pFrame);

    Unk_JobDesc desc = {};
    desc.field_00 = RenderFrameJob;
    desc.field_08 = (uint64_t)pFrame;
    desc.field_38 = 0x90;
    desc.field_10[0] = (uint64_t)g_17150b0;
    desc.field_10[1] = (uint64_t)g_17150b0;
    desc.field_10[3] = (uint64_t)(1 - UNK_AT(int64_t, g_156a480, 0x28));
    Unk_JobArray* pArray = sub_0c6a850(1, 0, 0, 0, 1, 0x3f);
    UNK_AT(Unk_JobArray*, pFrame, 0x98) = pArray;
    sub_0c6abd0(pArray, &desc, 1);

    if (OptI(0x7b8) >= 0) {
        sub_09b2640();
        sub_0c6ab40(UNK_AT(Unk_JobArray*, pFrame, 0x98));
        if (OptI(0x7b8) == 0)
            sub_0c6b160(g_17150b0, -UNK_AT(int64_t, g_156a480, 0x28), 1);
    }
    const int32_t opt7b8 = OptI(0x7b8);
    if (s_prevOpt7b8 != opt7b8) {
        int64_t frame = UNK_AT(int64_t, g_156a480, 0x28);
        frame -= (opt7b8 == -1 && frame > 0);
        sub_0c6b160(g_17150b0, -frame, 1);
        const Unk_FrameParams* pPrev = (const Unk_FrameParams*)sub_09b1e60(frame);
        while (!EndOfPipeReached(pPrev))
            sub_0c823f0(1);
    }
    s_prevOpt7b8 = OptI(0x7b8);

    sub_09b1f40(PrepareNewRenderFrame(pFrame->m_000 + 1));
    g_17aaa21 = 1;
}

// [N]  Once per game frame (GameLoopUpdate 0x67c0): with settings +0x7b8 > 0, waits for the render
// job of the frame that many (at most 4) frames back.
// @func 0x000104d0
void WaitForJob()
{
    static int64_t lastFrameNumber = -1;   // g_15181b8 [N assert text]

    RECON_ASSERT(lastFrameNumber + 1 == UNK_AT(int64_t, g_156a480, 0x28),
                 "(lastFrameNumber + 1) == g_pFrameState->m_frameCount", COMMON_DRAWSCRIPT_FILE, "WaitForJob", 0x50d);
    const int64_t frameCount = UNK_AT(int64_t, g_156a480, 0x28);
    lastFrameNumber = frameCount;
    const int32_t lag = OptI(0x7b8);
    if (lag <= 0)
        return;
    const int32_t frame = (int32_t)(frameCount - (uint32_t)(lag < 5 ? lag : 4));   // 32-bit test [V 0x10552]
    if (frame >= 0 && g_17150b0)
        sub_0c6b160(g_17150b0, (int64_t)-frame, 1);
}

// Callback of the main draw (argument a of sub_0a96dc0): the throw arc in every view.
// @func 0x00010590
void sub_0010590(Unk_GfxContext* pCtx)
{
    for (uint32_t i = 0; i < g_177f750.m_88; ++i)
        // Q14: Scale the view index at pointer width before adding the context base.
        RenderGrenadeArc(pCtx, (const Unk_RenderViewCtx*)(g_177f750.m_18 + static_cast<ptrdiff_t>(i) * 0x38));
}

// Callback of the main draw (argument b of sub_0a96dc0): the two passes of g_179f5d0 at the HUD
// position +0x874 / +0x878 of the frame (960, 540 by default), the first one shifted up by the
// word at g_179f5d0 +0x0c (padding in unk/render.h).
// @func 0x000105e0
void sub_00105e0(Unk_GfxContext* pCtx)
{
    uint32_t x = (uint32_t)(int64_t)CurrentFrame()->m_874;
    uint32_t y = (uint32_t)(int64_t)CurrentFrame()->m_878;
    sub_0aae8c0(g_179f5d0, pCtx, x, y - *(const uint32_t*)(g_179f5d0 + 0x0c));
    x = (uint32_t)(int64_t)CurrentFrame()->m_874;
    y = (uint32_t)(int64_t)CurrentFrame()->m_878;
    sub_0aaeb00(g_179f5d0, pCtx, x, y, 0xc, 0xc, g_177f750.m_18);
}

// Packet callback of ReplayLastFrame: rewrites every kind-5 marker with sub_0b4fcd0 and counts it.
// @func 0x00010670 sym=_ZL11sub_0010670PKjPv
static void sub_0010670(const uint32_t* pPacket, void* pUser)
{
    if (sub_0b4fda0(pPacket) && pPacket[2] == 5) {
        sub_0b4fcd0((uint32_t*)pPacket);
        ++*(int64_t*)pUser;
    }
}

// Packet callback of ReplayLastFrame: pUser is {index so far, wanted index}; on the wanted packet
// with opcode 0x59 calls sub_0b4fd90 (dword 1 = 0x80000000).
// @func 0x000106a0 sym=_ZL11sub_00106a0PKjPv
static void sub_00106a0(const uint32_t* pPacket, void* pUser)
{
    if ((*pPacket & 0xff00) != 0x5900)
        return;
    int64_t* pState = (int64_t*)pUser;
    if (pState[0] == pState[1])
        sub_0b4fd90((uint32_t*)pPacket);
    ++pState[0];
}

// Cleared by the static initialiser; no other access in the image.  Role UNRESOLVED.
__attribute__((used)) static uint32_t g_1565b28;
static Unk_JobNameRecord g_1565b30;
static Unk_JobNameRecord g_1565b48;

// Static initialiser of the TU (init_array slot 0x1554428): registers the two jobs by name.
// @func 0x000106e0
void sub_00106e0()
{
    g_1565b28 = 0;
    sub_0002570(&g_1565b30, "BuildHudContext", BuildHudContext);
    sub_0002570(&g_1565b48, "RenderFrameJob", RenderFrameJob);
}
