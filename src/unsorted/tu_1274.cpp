// Reconstruction of TU 1274 (0xae0400..0xae186f, 16 functions, all here) by render-43.
// No source-path string: the TU's only own string is the warning 'Too many highlighted
// instances, we support only %d!'; it sits between ndlib/render/frustum-corners.cpp (TU 1273)
// and TU 1275 (path unknown), so it is an ndlib/render TU of unknown name.  The two per-TU
// helper copies (0xae0400, 0xae04c0) are present, so ND_TU_STATIC_HELPERS applies.
//
// The TU owns one object, g_180cbc0 (0xd8b8+ bytes, class name UNRESOLVED): a list of up to
// 0x180 highlighted foreground instances, each with a mode, kept under a spin lock (+0xd8a0).
// Instances register through sub_0ae06b0 (draw-control.cpp, fg-instance.cpp) and leave through
// sub_0ae07d0 (draw-control.cpp).  Each frame sub_0ae0d60 sorts the candidates of the view into
// three instance lists through a filter (vtable 0x14f0310, Filter = 0xae16c0) over the frame
// parameters' copy of the entries (+0x160 / +0x168), and sub_0ae0ef0 draws those lists with
// sub_0ab33a0 into render-target set 0x8f and blurs / composes the result through sets 0x8d..
// 0x93 (sub_0ae10d0).  Everything runs only with frame parameters +0x16d set.
// The roles of the modes (0, 2, 3, others) and of the three lists are UNRESOLVED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/startup.h"          // sub_0c84a70
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, ClearRenderSurface, sub_0b436b0
#include "unk/ndlib-gui.h"        // sub_0b63030

// Placement new (no <new> on the include path; same form as listen-mode.cpp).
inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x00ae0400 sym=_ZL11sub_0ae0400PcmPKcz
// @func 0x00ae04c0 sym=_ZL11sub_0ae04c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ae0400, sub_0ae04c0)

// One highlighted instance (0x10 bytes) [V stride 0xae0722].
struct Unk_180cbc0Entry   // file-local
{
    Unk_FgInstance* m_pInst;   // +0x00
    uint32_t        m_mode;    // +0x08 sub_0ae06b0's 'mode'
    uint8_t         pad_0c[4];
};

// The object g_180cbc0 (declared uint8_t[] in unk/render.h for its users; only this TU touches
// the layout).  Fields [V] at the offsets given; roles [I].
struct Unk_180cbc0   // file-local
{
    Unk_180cbc0();                        // 0xae05e0

    uint8_t            m_00;             // +0x0000 copied to m_01 by sub_0ae0920, then cleared
    uint8_t            m_01;             // +0x0001
    uint8_t            m_02;             // +0x0002 1 at construction
    uint8_t            m_03;             // +0x0003 set when an entry with mode != 3 is added
    uint32_t           m_count;          // +0x0004
    Unk_180cbc0Entry   m_entries[0x180]; // +0x0008
    Unk_FgInstanceList m_lists[3];       // +0x1808, +0x5810, +0x9818
    Unk_Vec4f          m_d820;           // +0xd820 (0.93, 0.8, 0.38, 1)
    Unk_Vec4f          m_d830;           // +0xd830 (0, 0, 0, 1e38); first float pair of the draw constants
    uint8_t            m_d840;           // +0xd840
    uint8_t            pad_d841[0xf];
    Unk_Vec4f          m_d850;           // +0xd850 camera position (w 1), set by sub_0ae0ef0
    Unk_Vec4f          m_d860;           // +0xd860 camera direction (w 0), set by sub_0ae0ef0
    Unk_Vec4f          m_d870;           // +0xd870 m_d850 saved by sub_0ae0920
    Unk_Vec4f          m_d880;           // +0xd880 m_d860 saved by sub_0ae0920
    uint8_t            m_d890;           // +0xd890 m_01 saved by sub_0ae0920
    uint8_t            pad_d891[0xf];
    volatile int64_t   m_lock;           // +0xd8a0 spin lock (Unk_SpinLockAcquire idiom)
    uint8_t            pad_d8a8[8];
    uint64_t           m_d8b0;           // +0xd8b0 0 at construction
};

// Storage of the object (constructed by the static initialiser below).  INFERRED: storage form.
__attribute__((aligned(16))) uint8_t g_180cbc0[sizeof(Unk_180cbc0)];
// Second argument of the registrations in draw-control.cpp; (-1, -1, -1, -1) [V 0xae17f5].
__attribute__((aligned(16))) uint8_t g_180cbb0[0x10];

static inline Unk_180cbc0* Tu1274_Obj(void* p)
{
    return (Unk_180cbc0*)p;
}

// Instance flag word +0x198 of Unk_FgInstance (bit 0x10000: mode 2) [V 0xae076a].
static inline uint32_t* Tu1274_InstFlags(Unk_FgInstance* pInst)
{
    return (uint32_t*)((uint8_t*)pInst + 0x198);
}

// @func 0x00ae05e0
// Constructor (no direct callers; inlined in the static initialiser).
Unk_180cbc0::Unk_180cbc0()
{
    m_00 = 0;
    m_01 = 0;
    m_02 = 1;
    m_03 = 0;
    m_count = 0;
    Unk_Vec4f c = { { 0.93f, 0.8f, 0.38f, 1.0f } };
    Unk_Vec4f far = { { 0.0f, 0.0f, 0.0f, 9.99999968e+37f } };
    Unk_Vec4f w1 = { { 0.0f, 0.0f, 0.0f, 1.0f } };
    Unk_Vec4f zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };
    m_d820 = c;
    m_d830 = far;
    m_d840 = 0;
    m_d850 = w1;
    m_d860 = zero;
    m_d870 = w1;
    m_d880 = zero;
    m_d890 = 0;
    __sync_lock_test_and_set(&m_lock, (int64_t)0);   // xchg [+0xd8a0], 0
    m_d8b0 = 0;
}

// @func 0x00ae0670
// Index of pInst among the entries, or 0xffffffff.  No direct callers (inlined in
// sub_0ae06b0 and sub_0ae07d0).
uint32_t sub_0ae0670(const uint8_t* p, const Unk_FgInstance* pInst)
{
    const Unk_180cbc0* o = (const Unk_180cbc0*)p;
    uint32_t n = o->m_count;
    for (uint32_t i = 0; i < n; i++)
    {
        if (o->m_entries[i].m_pInst == pInst)
            return i;
    }
    return 0xffffffff;
}

// @func 0x00ae06b0
// Registers pInst with 'mode' (or updates its mode): instance flag 0x10000 set for mode 2 and
// cleared otherwise; m_03 |= mode != 3.  At most 0x180 entries (warning on channel 6).
// pB is never read [V].
void sub_0ae06b0(void* p, Unk_FgInstance* pInst, void* pB, uint32_t mode)
{
    Unk_180cbc0* o = Tu1274_Obj(p);
    Unk_SpinLockAcquire(&o->m_lock);
    uint32_t n = o->m_count;
    uint32_t i = 0;
    for (; i < n; i++)
    {
        if (o->m_entries[i].m_pInst == pInst)
            break;
    }
    if (i == n || i == 0xffffffff)   // the -1 test of the inlined sub_0ae0670 is kept [V 0xae0735]
    {
        if (n >= 0x180)
        {
            MsgSetThreadChannel(6);
            sub_0c84a70("Too many highlighted instances, we support only %d!\n", 0x180);
            Unk_SpinLockRelease(&o->m_lock);
            return;
        }
        o->m_count = n + 1;
        i = n;
    }
    uint32_t flags = *Tu1274_InstFlags(pInst);
    *Tu1274_InstFlags(pInst) = mode == 2 ? flags | 0x10000 : flags & 0xfffeffff;
    o->m_entries[i].m_pInst = pInst;
    o->m_entries[i].m_mode = mode;
    o->m_03 |= mode != 3;
    Unk_SpinLockRelease(&o->m_lock);
}

// @func 0x00ae07d0
// Removes pInst (the last entry moves into its place).
void sub_0ae07d0(void* p, Unk_FgInstance* pInst)
{
    Unk_180cbc0* o = Tu1274_Obj(p);
    Unk_SpinLockAcquire(&o->m_lock);
    uint32_t n = o->m_count;
    for (uint32_t i = 0; i < n; i++)
    {
        if (o->m_entries[i].m_pInst == pInst)
        {
            if (i != 0xffffffff)   // kept from the inlined sub_0ae0670 [V 0xae0858]
            {
                n--;
                if (i != n)
                    o->m_entries[i] = o->m_entries[n];
                o->m_count = n;
            }
            break;
        }
    }
    Unk_SpinLockRelease(&o->m_lock);
}

// @func 0x00ae08a0
// Without m_d840: m_01.  With it: m_d890 and frame parameters +0x16c set and the saved camera
// (m_d870 / m_d880) equal to the current one (m_d850 / m_d860), all four lanes.
bool sub_0ae08a0(const uint8_t* pObj)
{
    const Unk_180cbc0* o = (const Unk_180cbc0*)pObj;
    if (!o->m_d840)
        return o->m_01;
    if (!o->m_d890)
        return false;
    if (!sub_09b1f00()[0x16c])
        return false;
    for (int k = 0; k < 4; k++)
        if (!(o->m_d850.m[k] == o->m_d870.m[k]))
            return false;
    for (int k = 0; k < 4; k++)
        if (!(o->m_d860.m[k] == o->m_d880.m[k]))
            return false;
    return true;
}

// @func 0x00ae0920
// When 'flag' turns m_d840 on: saves the camera and m_01.  Then m_d840 = flag, m_01 = m_00,
// m_00 = 0.  Caller sub_0a97640.
void sub_0ae0920(uint8_t* p, bool flag)
{
    Unk_180cbc0* o = (Unk_180cbc0*)p;
    if (flag && !o->m_d840)
    {
        o->m_d870 = o->m_d850;
        o->m_d880 = o->m_d860;
        o->m_d890 = o->m_01;
    }
    o->m_d840 = flag;
    o->m_01 = o->m_00;
    o->m_00 = 0;
}

// @func 0x00ae0970
// Clears the entries (count and m_03).  Caller GameLoopUpdate.
void sub_0ae0970(uint8_t* p)
{
    Unk_180cbc0* o = (Unk_180cbc0*)p;
    o->m_count = 0;
    o->m_03 = 0;
}

// The filter of sub_0ae0db0 (vtable 0x14f0310, one slot) [V 0xae0df8..0xae0e1c].  It walks the
// frame parameters' copy of the entries.
class Tu1274_Filter : public Unk_FgInstanceFilter   // file-local
{
public:
    Tu1274_Filter(bool b14, bool b15, const Unk_FgInstanceList* pCandidates)
    {
        m_pEntries = *(const Unk_180cbc0Entry* const*)(sub_09b1f00() + 0x160);
        m_count = *(const uint32_t*)(sub_09b1f00() + 0x168);
        m_14 = b14;
        m_15 = b15;
        m_pCandidates = pCandidates;
    }
    virtual void Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos);

    const Unk_180cbc0Entry*   m_pEntries;     // +0x08 frame parameters +0x160
    uint32_t                  m_count;        // +0x10 frame parameters +0x168
    bool                      m_14;           // +0x14
    bool                      m_15;           // +0x15
    const Unk_FgInstanceList* m_pCandidates;  // +0x18
};

// Appends pInst to pOut when it is among the candidates (first match).
static inline void Tu1274_AddIfCandidate(Unk_FgInstanceList* pOut, const Unk_FgInstanceList* pCand,
                                         Unk_FgInstance* pInst)
{
    for (uint32_t k = 0; k < pCand->m_count; k++)
    {
        if (pCand->m_items[k] == pInst)
        {
            pOut->m_items[pOut->m_count] = pInst;
            pOut->m_count++;
            return;
        }
    }
}

// @func 0x00ae16c0
// With m_14: the mode-2 entries, unless m_15.  Without it: the entries whose mode is not 3 and
// for which (mode == 0) differs from (m_15 == 0).  Only entries among the candidates are added.
// a, b and pPos are never read [V].
void Tu1274_Filter::Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos)
{
    uint32_t n = m_count;
    if (!n)
        return;
    if (m_14)
    {
        for (uint64_t i = 0; i < n; i++)
        {
            if (m_pEntries[i].m_mode != 2 || m_15)
                continue;
            Tu1274_AddIfCandidate(pOut, m_pCandidates, m_pEntries[i].m_pInst);
        }
    }
    else
    {
        for (uint64_t i = 0; i < n; i++)
        {
            uint32_t mode = m_pEntries[i].m_mode;
            if (mode == 3)
                continue;
            bool zeroMode = mode == 0;
            bool no15 = !m_15;
            if (zeroMode && no15)
                continue;
            if (!(zeroMode || no15))
                continue;
            Tu1274_AddIfCandidate(pOut, m_pCandidates, m_pEntries[i].m_pInst);
        }
    }
}

// @func 0x00ae0db0 sym=_ZL11sub_0ae0db0P11Unk_180cbc0P18Unk_FgInstanceListP17Unk_RenderViewCtx
// Fills the three lists from the candidates: (m_14, m_15) = (0, 0), (0, 1), (1, 0); argument
// b 7, the view camera's position.  Only with frame parameters +0x16d.  Tail of sub_0ae0d60.
__attribute__((noinline)) static void sub_0ae0db0(Unk_180cbc0* o, Unk_FgInstanceList* pList, Unk_RenderViewCtx* pView)
{
    if (!sub_09b1f00()[0x16d])
        return;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    Tu1274_Filter f0(false, false, pList);
    Tu1274_Filter f1(false, true, pList);
    Tu1274_Filter f2(true, false, pList);
    sub_0acd190(&o->m_lists[0], &f0, 0, 7, &pCam->m_230);
    sub_0acd190(&o->m_lists[1], &f1, 0, 7, &pCam->m_230);
    sub_0acd190(&o->m_lists[2], &f2, 0, 7, &pCam->m_230);
}

// @func 0x00ae0d60
// Caller sub_0a8ecb0 (render-mgr.cpp).
void sub_0ae0d60(uint8_t* p, Unk_FgInstanceList* pList, Unk_RenderViewCtx* pView)
{
    if (sub_09b1f00()[0x16d])
        sub_0ae0db0((Unk_180cbc0*)p, pList, pView);
}

// One quad of sub_0ae10d0: bind set 'set', texture 'tex' in slot 0, quad 'shape' (scale 1).
static inline void Tu1274_Quad(Unk_GfxContext* pCtx, uint32_t set, void* tex, uint32_t shape, void** texBuf)
{
    sub_0abd6e0(g_17a1290, pCtx, set, 0, 0, 0);
    texBuf[0] = tex;
    SetPsTextures(pCtx, 0, 1, texBuf);
    sub_0b90ea0(g_1a79368, pCtx, shape, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// Writes (1 / width, 1 / height) of colour target t (1 for a zero size) into 16 bytes of the
// vertex constant allocator (g_1a75f30 +0x540, committed through +0x538) and binds it as vertex
// constant buffer 1.  Floats +0x08 / +0x0c are not written [V 0xae12de..0xae1303].
static inline void Tu1274_TexelSize(Unk_GfxContext* pCtx, const Unk_RtColorTarget* t, void** ppGpu)
{
    void* pAlloc = *(void**)(g_1a75f30 + 0x540);
    float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, ppGpu);
    pCb[0] = t->m_width ? 1.0f / (float)t->m_width : 1.0f;
    pCb[1] = t->m_height ? 1.0f / (float)t->m_height : 1.0f;
    void* pCommit = *(void**)(g_1a75f30 + 0x538);
    sub_0b437d0(&pCommit, pCtx, pCb, 0x10);
    void* cb[1] = { *ppGpu };
    SetVsConstantBuffers(pCtx, 1, 1, cb);
}

static inline void Tu1274_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set)
{
    Unk_RtSet& s = ((Unk_RenderTargetMgr*)g_17a1290)->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++)
    {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, 0);
    }
}

// @func 0x00ae10d0 sym=_ZL11sub_0ae10d0P11Unk_180cbc0P14Unk_GfxContext
// The composition passes over colour targets 150..154 and depth target 1: quads 0xb2 (sets
// 0x91, 0x92), 0xb0 (0x93), 0xb1 (0x8d), 0xb3 (0x90, two textures), 0xb4 (0x91), 0xb5 (0x8e),
// with the texel sizes of targets 153 and 151.  rdi is never read and not set by the caller
// [V 0xae106f]; INFERRED: a member of the object (the caller is one).
__attribute__((noinline)) static void sub_0ae10d0(Unk_180cbc0* pUnused, Unk_GfxContext* pCtx)
{
    Unk_RenderTargetMgr* rt = (Unk_RenderTargetMgr*)g_17a1290;
    sub_0a869f0(pCtx);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    void* pGpu = NULL;
    void* tex[2] = { NULL, NULL };

    Tu1274_Quad(pCtx, 0x91, rt->m_colors[150].m_view, 0xb2, tex);
    Tu1274_BindSetSurfaces(pCtx, 0x91);
    Tu1274_Quad(pCtx, 0x92, rt->m_colors[152].m_view, 0xb2, tex);
    Tu1274_BindSetSurfaces(pCtx, 0x92);
    Tu1274_TexelSize(pCtx, &rt->m_colors[153], &pGpu);
    Tu1274_Quad(pCtx, 0x93, rt->m_colors[153].m_view, 0xb0, tex);
    Tu1274_BindSetSurfaces(pCtx, 0x93);
    Tu1274_Quad(pCtx, 0x8d, rt->m_colors[154].m_view, 0xb1, tex);
    Tu1274_TexelSize(pCtx, &rt->m_colors[151], &pGpu);

    sub_0abd6e0(g_17a1290, pCtx, 0x90, 0, 0, 0);
    tex[0] = rt->m_depths[1].m_views[1];
    tex[1] = rt->m_colors[152].m_view;
    SetPsTextures(pCtx, 0, 2, tex);
    sub_0b90ea0(g_1a79368, pCtx, 0xb3, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Tu1274_BindSetSurfaces(pCtx, 0x90);

    Tu1274_Quad(pCtx, 0x91, rt->m_colors[151].m_view, 0xb4, tex);
    Tu1274_BindSetSurfaces(pCtx, 0x91);
    Tu1274_Quad(pCtx, 0x8e, rt->m_colors[152].m_view, 0xb5, tex);
}

// Particle-draw arguments of sub_0b63030 (0x38 bytes cleared first) [V 0xae09e8].
struct Tu1274_DrawArgs   // file-local
{
    void*    m_00;
    void*    m_08[4];
    uint64_t m_28;
    uint8_t  pad_30[8];
};

// @func 0x00ae0980 sym=_ZL11sub_0ae0980P11Unk_180cbc0P14Unk_GfxContextS2_P13Unk_SceneViewPhP15Unk_CBufferPoolS5_S7_PvS8_S8_S8_
// Draws the three lists with sub_0ab33a0 (passes 0x12, 0x14, 0x13, kind 3) on a local draw list
// (sub_0abbea0), with constants (m_d830, (1, 1, 0, 0)) for the first two and (m_d830,
// (1, 0, 0, 0)) for the third, each bound through the pool r9 (sub_0b63aa0 key 0x2d7af143).
// Only with frame parameters +0x16d.  Caller sub_0ae0ef0.
__attribute__((noinline)) static void sub_0ae0980(Unk_180cbc0* o, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_SceneView* pSceneView,
                        uint8_t* pFrame, Unk_CBufferPool* pPool0, uint8_t* pPools, Unk_CBufferPool* pPool6,
                        void* s2, void* s3, void* s4, void* s5)
{
    if (!sub_09b1f00()[0x16d])
        return;
    const uint8_t* sv = (const uint8_t*)pSceneView;
    void* sv08 = *(void* const*)(sv + 0x08);
    const Unk_RenderCamera* sv28 = *(const Unk_RenderCamera* const*)(sv + 0x28);
    void* sv30 = *(void* const*)(sv + 0x30);
    void* sv48 = *(void* const*)(sv + 0x48);

    uint8_t drawList[0x1490];
    Tu1274_DrawArgs args;
    memset(&args, 0, 0x38);
    args.m_00 = sv30;
    args.m_08[0] = s2;
    args.m_08[1] = s3;
    args.m_08[2] = s4;
    args.m_08[3] = drawList;
    args.m_28 = 0;
    sub_0b63030(pPools, pCtx, &args, NULL, true);
    sub_0abbea0(drawList);

    Unk_Vec4f consts[2];
    sub_0b63aa0(pPool0, 0x2d7af143);
    consts[0] = o->m_d830;
    Unk_Vec4f c11 = { { 1.0f, 1.0f, 0.0f, 0.0f } };
    consts[1] = c11;
    memset(&args, 0, 0x38);
    args.m_08[3] = consts;
    args.m_28 = 0;
    sub_0b63030((uint8_t*)pPool0, pCtx, &args, NULL, true);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x12, 3, sv28, sv30, sv48, &o->m_lists[0], drawList, pFrame, pPool0,
                pPools, pPool6, s5, sv08, 0, NULL, NULL, NULL, 0);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x14, 3, sv28, sv30, sv48, &o->m_lists[1], drawList, pFrame, pPool0,
                pPools, pPool6, s5, sv08, 0, NULL, NULL, NULL, 0);

    sub_0b63aa0(pPool0, 0x2d7af143);
    consts[0] = o->m_d830;
    Unk_Vec4f c10 = { { 1.0f, 0.0f, 0.0f, 0.0f } };
    consts[1] = c10;
    memset(&args, 0, 0x38);
    args.m_08[3] = consts;
    args.m_28 = 0;
    sub_0b63030((uint8_t*)pPool0, pCtx, &args, NULL, true);
    sub_0ab33a0(g_179faf8, pCtx, pCtx2, 0x13, 3, sv28, sv30, sv48, &o->m_lists[2], drawList, pFrame, pPool0,
                pPools, pPool6, s5, sv08, 0, NULL, NULL, NULL, 0);
}

// @func 0x00ae0ef0
// With frame parameters +0x16d: clears set 0x8f (options of pFrame +0xe8, byte +0x74c), draws the
// lists (sub_0ae0980), resolves set 0x8f, binds its surfaces, composes (sub_0ae10d0) and sets
// m_00.  Always: m_d850 = view camera position (w 1), m_d860 = its direction (w 0).
// Caller sub_0a8ecb0 (render-mgr.cpp).
void sub_0ae0ef0(uint8_t* p, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, Unk_SceneView* pSceneView,
                 uint8_t* pFrame, Unk_CBufferPool* pPool0, uint8_t* pPools, Unk_CBufferPool* pPool6, void* s2,
                 void* s3, void* s4, void* s5, Unk_RenderViewCtx* s6)
{
    Unk_180cbc0* o = (Unk_180cbc0*)p;
    if (sub_09b1f00()[0x16d])
    {
        Unk_RenderTargetMgr* rt = (Unk_RenderTargetMgr*)g_17a1290;
        sub_0abd6e0(g_17a1290, pCtx, 0x8f, 0, 0, 0);
        Unk_Vec4f zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };
        if (rt->m_sets[0x8f].m_count)
        {
            uint8_t a = (*(const uint8_t* const*)(pFrame + 0xe8))[0x74c];
            for (uint32_t i = 0; i < rt->m_sets[0x8f].m_count; i++)
                ClearRenderSurface(pCtx, rt->m_sets[0x8f].m_targets[i]->m_surfaces, &zero, a, i);
        }
        sub_0ae0980(o, pCtx, pCtx2, pSceneView, pFrame, pPool0, pPools, pPool6, s2, s3, s4, s5);
        sub_0abeb80(g_17a1290, pCtx, 0x8f, 0, 0, 1);
        Tu1274_BindSetSurfaces(pCtx, 0x8f);
        sub_0ae10d0(o, pCtx);
        o->m_00 = 1;
    }
    Unk_Vec4f pos = sub_0abb180(s6)->m_230;
    pos.m[3] = 1.0f;
    o->m_d850 = pos;
    Unk_Vec4f dir = sub_0abb180(s6)->m_220;
    dir.m[3] = 0.0f;
    o->m_d860 = dir;
}

// @func 0x00ae17d0 sym=_GLOBAL__sub_I_tu_1274.cpp
// Static initialiser (init_array slot 0x1555420): g_180cbb0 = (-1, -1, -1, -1), then the
// inlined constructor on g_180cbc0.
static void InitTu1274()
{
    Unk_Vec4f m1 = { { -1.0f, -1.0f, -1.0f, -1.0f } };
    *(Unk_Vec4f*)g_180cbb0 = m1;
    new (g_180cbc0) Unk_180cbc0;
}
static struct Tu1274_Init { Tu1274_Init() { InitTu1274(); } } s_initTu1274;
