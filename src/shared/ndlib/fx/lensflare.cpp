// lensflare.cpp
//
// TU 1167, 34 functions, 0x00a3da40 .. 0x00a4273e.
// Original path (assert file string of the TU, used by GameFrameBegin / BuildFlares):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/lensflare.cpp
//
// What it is: the lens-flare manager, one object (0x270 bytes) created by sub_0a3e7d0 from
// GameInitInternal and kept in g_173f590 (the pointer other TUs see as Unk_PackageListener /
// Unk_173f590Obj / Unk_173f590Ssc, through the slots they call):
//   * a corelib hash table (32 nodes) of lens-flare definitions keyed by name id, filled by a
//     script observer (key 0xbdca3c82) when a definition module is loaded (vf_10) and emptied
//     when it is unloaded (vf_20); every element of a definition gets a constant-buffer pool;
//   * a level set, constant buffers ("Shadow Const Vs/Ps Buffer", "Bright Const Buffer"), a
//     sample-description buffer and two dynamic streams, eight shaders of the shader library;
//   * the per-frame update state (GameFrameBegin) and the render passes vf_20 / vf_28.
// Settings: g_173f598 (enabled, +0x01 returned by vf_48, +0x02 cleared by vf_28, two floats).
//
// Frame flow: vf_08 queues flares (at most 64) into the update state; BuildFlares projects them
// (sub_0a40d40), assigns sample slots and builds the elements of each visible flare
// (sub_0a40f60 -> sub_0a41440); sub_0a3fc70 / sub_0a40140 draw the shadow-sample quad,
// sub_0a405b0 runs the sample compute passes, vf_28 draws the element records (sub_0a40a50).
//
// Names with image evidence: GameFrameBegin, BuildFlares (assert function names);
// m_updateState, ls (assert texts).  Every type name is Unk_ (the class names are UNRESOLVED).
// Inlined header code: corelib hashtable.h (Find / Erase / Insert), corelib/util/bigsort.h
// QuickSort (sub_0a3ded0) and ndlib/render/post/dynamic-stream-mgr.h accessors (sub_0a3fc70).
//
// Reconstructed by render-42: 33 of 34; sub_0a41440 by render-75 (all 34 now present).
// sub_0a41440 (3487 B, called once per element by sub_0a40f60) writes eight 0x20-byte vertices into the first dynamic stream (aligned to 0x20) and an index
// list (0x24 bytes of constants from 0x115fbe0) into the second.  The orientation depends on
// the element's 16-bit +0x58 (3: the element's +0x24 pair; 1: the normalised xy of the position;
// 2: a basis from the 3-vector with three normalisations and an 8-lane clamp of
// (value - +0x5c) / (+0x60 - +0x5c); otherwise sin / cos of the rotation through _FSin).  Then
// per-vertex screen-space scale and offset (g_17a1290 +0x1a8, g_181a770 +0x7d0), a material
// lookup (sub_0bef190) and a draw record (sub_0b63ae0).  render-75 decoded it lane by lane
// (comment above the function); the mode-2 basis is (0, 1, 0) x n and n x that, the octagon
// corners use +-tan(22.5 deg).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"         // Unk_AllocContext, PushAllocator, PopAllocator, sub_0b3a610, g_1524a70
#include "unk/corelib-memory.h"  // operator new (size, context, align), operator new[]
#include "unk/hashtable.h"       // Unk_HashTable
#include "unk/hash.h"            // sub_0c685e0
#include "unk/level.h"           // Level, sub_079f680, sub_0798fb0 (render-42 section)
#include "unk/camera.h"          // g_181a770
#include "unk/msg.h"             // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndlib-util.h"      // Unk_LevelSet, sub_0bef070/090/0f0, sub_09b1f00
#include "unk/render.h"          // Unk_CBufferPool, Unk_Buffer, Unk_DynamicStream, sub_0b8f3f0, shaders
#include "unk/script.h"          // sub_0bba720 (RegisterObserver)
#include "unk/ndlib-fx.h"        // g_17a1290
#include "unk/ndlib-gui.h"       // sub_0b63030 (const-buffer-mgr.cpp)

#define LENSFLARE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/lensflare.cpp"

// @func 0x00a3da40 sym=_ZL11sub_0a3da40PcmPKcz
// @func 0x00a3db00 sym=_ZL11sub_0a3db00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a3da40, sub_0a3db00)

// ---------------------------------------------------------------------------
// Lens-flare definitions (script data handed to the observer).  Layouts [V 0xa3dca4..0xa3dda4];
// roles [I].
struct Unk_LensFlareCb;
struct Unk_LensFlareElement          // 0x70 bytes
{
    uint32_t         m_00;           // +0x00 material id looked up in the level set [V 0xa3df6f]
    float            m_04;           // +0x04 half extent along U (render-75, sub_0a41440)
    float            m_08;           // +0x08 half extent along V
    uint8_t          pad_0c[4];
    float            m_10[4];        // +0x10 colour factor
    float            m_20;           // +0x20 t factor [V 0xa41229]
    float            m_24[2];        // +0x24 fixed centre in pixels (mode 3, sub_0a41440)
    float            m_2c;           // +0x2c alpha quadratic: a, b, c [V 0xa4125b..0xa41269]
    float            m_30;
    float            m_34;
    float            m_38;           // +0x38 scale quadratic [V 0xa41233..0xa41247]
    float            m_3c;
    float            m_40;
    float            m_44;           // +0x44 rotation quadratic [V 0xa4126f..0xa4128b]
    float            m_48;
    float            m_4c;
    float            m_50;           // +0x50 [V 0xa40ad9]
    float            m_54;           // +0x54 [V 0xa40ade]
    uint16_t         m_58;           // +0x58 orientation mode (sub_0a41440)
    uint16_t         m_5a;           // +0x5a draw pass (Unk_LensFlareDraw::m_pass)
    float            m_5c;           // +0x5c mode 2 alpha ramp: z at 0
    float            m_60;           // +0x60 mode 2 alpha ramp: z at 1
    uint8_t          pad_64[4];
    Unk_LensFlareCb *m_pCb;          // +0x68 set by the observer (one constant-buffer pool each)
};
struct Unk_LensFlareGroup            // 0x20 bytes
{
    float                 m_00;            // +0x00 t_g = t m_00 + m_04 [V 0xa4118c]
    float                 m_04;
    uint32_t              m_numElements;   // +0x08
    uint32_t              pad_0c;
    Unk_LensFlareElement *m_pElements;     // +0x10
    uint8_t               pad_18[8];
};
struct Unk_LensFlareDef
{
    uint32_t            m_type;            // +0x00 sample type: 0 none, 1 shadow, 2 screen sample; also the mode of sub_0a40d40 [V 0xa3fbb8]
    uint32_t            m_numGroups;       // +0x04
    Unk_LensFlareGroup *m_pGroups;         // +0x08
};

// Constant-buffer pool of one element (0x50 bytes; array allocated by the observer).
struct Unk_LensFlareCb
{
    Unk_LensFlareCb() : m_40(NULL) {}

    Unk_CBufferPool m_pool;          // +0x00
    void           *m_40;            // +0x40 vertex layout of the draw [V 0xa40c13]
    uint64_t        pad_48;
};

// Dword +0x24 of a dynamic stream (inside Unk_DynamicStream::pad_24; stored by sub_0b8f3f0 from
// its last argument, and set to 7 by the constructor before that call) [V 0xa3e971, 0xb8f406].
static inline uint32_t &DynStream24(Unk_DynamicStream &s)
{
    return *(uint32_t *)((uint8_t *)&s + 0x24);
}

// Script observer base (script-manager.cpp, TU 1372); same copy as vox-remap.cpp.
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg &o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char *file, uint32_t line, const char *, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver *m_next;      // +0x08
    Unk_ScriptObserver *m_prev;      // +0x10
    uint32_t            m_key;       // +0x18
    const char         *m_file;      // +0x20
    uint32_t            m_line;      // +0x28
};

class Unk_LensFlareMgr;

// The definition observer: vtable vt_14ec360 (8 slots: 0xa425a0, 0xa425b0, 0xa3dc60, 0x17f00,
// 0xa3e6f0, 0x17f10, 0x56680, 0x17f20).  0x38 bytes, embedded in the manager at +0x108.
class Unk_LensFlareObserver : public Unk_ScriptObserver
{
public:
    Unk_LensFlareObserver(Unk_LensFlareMgr *pOwner);
    virtual ~Unk_LensFlareObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, Unk_ScriptObserverArg arg);

    Unk_LensFlareMgr *m_pOwner;      // +0x30
};

typedef Unk_HashTable<uint32_t, Unk_LensFlareDef *> Unk_LensFlareTable;

// 16 bytes queued with a flare (copied with vmovdqu [V 0xa3f307]); role UNRESOLVED.
struct Unk_LensFlareColor
{
    uint32_t m[4];
};
// One queued flare, 0x40 bytes [V 0xa3f2e1..0xa3f30b].
struct Unk_LensFlareQueued
{
    uint32_t           m_nameId;     // +0x00 definition name id
    float              m_04;         // +0x04
    uint32_t           m_08;         // +0x08 bool argument, zero-extended
    int32_t            m_sample;     // +0x0c sample index set by BuildFlares (-1 none)
    uint32_t           m_10;         // +0x10
    uint8_t            pad_14[0xc];
    Unk_Vec4f          m_pos;        // +0x20
    Unk_LensFlareColor m_color;      // +0x30
};
struct Unk_LensFlareCounts
{
    uint32_t m_count;                // +0x00 queued flares (at most 64)
    uint32_t m_numElements;          // +0x04 elements of the queued definitions
};
// Per-frame update state (operator new (0x1010, context 0x45) in GameFrameBegin).
struct Unk_LensFlareUpdateState
{
    Unk_LensFlareCounts m_counts;           // +0x0000 cleared (one qword store) by GameFrameBegin
    uint8_t             pad_08[8];
    Unk_LensFlareQueued m_flares[0x40];     // +0x0010
};
static_assert(sizeof(Unk_LensFlareUpdateState) == 0x1010, "Unk_LensFlareUpdateState size");

// Index range of a draw: first index and vertex base, two 16-bit draw arguments [V 0xa3ff81,
// 0xa3fff8; read as one dword by 0xa40500].
struct Unk_LensFlareRange
{
    uint16_t m_first;
    uint16_t m_base;
};

// Draw record of m_pDraws (0x18 bytes) [V 0xa409b0, 0xa40a6b].
struct Unk_LensFlareDraw
{
    Unk_LensFlareElement *m_pElement;    // +0x00
    Unk_NgenMaterial     *m_pMaterial;   // +0x08
    uint16_t              m_pass;        // +0x10 compared with the pass of vf_28
    uint16_t              m_count;       // +0x12 converted to float for the constants
    uint32_t              m_indices;     // +0x14 two 16-bit draw arguments
};
// Screen rectangle of a flare source, written by sub_0a40d40 [V 0xa40f38]; 0x20 bytes per
// sample in the sample-description buffer (BuildFlares).
struct Unk_LensFlareRect
{
    Unk_Vec4f m_rect;                // +0x00 x0, y0, x1, y1 in pixels
    float     m_w;                   // +0x10 clip-space w of the source
};
// Two 32-bit sizes passed packed in one register (r9; r8 for
// sub_0a40f60, the stack for sub_0a41440) [V 0xa40dbd].
struct Unk_LensFlareDims
{
    uint32_t m_width;
    uint32_t m_height;
};
// Position handed to sub_0a41440: the screen offset scaled by the group's t, and the group's
// distance term [V rbp-0x38..-0x30].
struct Unk_LensFlareVec3
{
    float x;
    float y;
    float z;
};

// The manager: vtable vt_14ec3b0 (10 slots), 0x270 bytes.
class Unk_LensFlareMgr
{
public:
    Unk_LensFlareMgr();                                                   // 0xa3e840

    virtual void  OnLogin(void *pPackage);                                // +0x00 0xa3ef40
    virtual void  vf_08(const Unk_Vec4f *pPos, const Unk_LensFlareColor *pColor, uint32_t nameId,
                        uint32_t a, bool b, float f);                    // +0x08 0xa3f1b0
    virtual void  GameFrameBegin();                                       // +0x10 0xa3f5b0 [N]
    virtual void  vf_18();                                                // +0x18 0xa3f620
    virtual void  vf_20(Unk_GfxContext *pCtx, Unk_RenderViewCtx *pView, void *a, void *b);   // +0x20 0xa3f640
    virtual void  vf_28(Unk_GfxContext *pCtx, Unk_RenderViewCtx *pView, void *pState, uint32_t pass,
                        uint32_t b);                                      // +0x28 0xa40940
    virtual void  vf_30(Unk_GfxContext *pCtx);                            // +0x30 0xa40d00 (empty)
    virtual Unk_LensFlareUpdateState *vf_38();                            // +0x38 0xa40d10
    virtual void  vf_40(bool on);                                         // +0x40 0xa40d30
    virtual bool  vf_48();                                                // +0x48 0xa40d20

    void sub_0a3ded0(Unk_LensFlareElement *pElement, bool loaded);
    void sub_0a3f080();
    void BuildFlares(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx);     // 0xa3f740 [N]
    void sub_0a40f60(Unk_RenderViewCtx *pView, const Unk_LensFlareQueued *pFlare, const Unk_LensFlareDef *pDef,
                     Unk_LensFlareDims dims);
    void sub_0a41440(Unk_RenderViewCtx *pView, const Unk_LensFlareElement *pEl, const Unk_LensFlareVec3 *pPos,
                     Unk_Vec4 color, int32_t sample, float scale, float rot, Unk_LensFlareDims dims);
    void sub_0a3fc70(Unk_RenderViewCtx *pView);
    void sub_0a40140(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx, void *pPsConsts);
    void sub_0a405b0(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx);
    void sub_0a40a50(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx, Unk_NgenCbView *pViews,
                     Unk_LensFlareDraw *pDraw);
    bool sub_0a40d40(Unk_LensFlareRect *pOut, const Unk_RenderViewCtx *pView, const Unk_Vec4f *pPos,
                     uint32_t mode, Unk_LensFlareDims dims, float size);

    Unk_LensFlareUpdateState *m_updateState;   // +0x008 'm_updateState' [N]
    Unk_LensFlareUpdateState *m_10;            // +0x010 state of the previous frame (vf_18)
    Unk_LevelSet          m_levels;            // +0x018 (0x90 bytes)
    Unk_LensFlareDraw    *m_pDraws;            // +0x0a8
    uint32_t              m_numDraws;          // +0x0b0
    uint32_t              m_b4;                // +0x0b4 group count of the second compute pass (sub_0a405b0)
    bool                  m_b8;                // +0x0b8 gates sub_0a3fc70 / sub_0a40140
    uint8_t               pad_b9[7];
    Unk_LensFlareTable    m_defs;              // +0x0c0 definitions by name id
    Unk_LensFlareObserver m_observer;          // +0x108
    Unk_CBufferPool       m_cbPool;            // +0x140
    void                **m_vs180;             // +0x180 shaders of g_178c798
    void                **m_ps188;
    void                 *m_190;
    void                **m_vs198;
    void                **m_ps1a0;
    void                 *m_1a8;
    void                **m_cs1b0;
    void                **m_cs1b8;
    uint64_t              m_1c0;               // +0x1c0
    uint8_t               m_1c8[0x10];         // +0x1c8 cleared by sub_0a3fc70; role UNRESOLVED
    uint16_t              m_1d8;               // +0x1d8 cleared by sub_0a3fc70
    uint16_t              pad_1da;
    Unk_LensFlareRange    m_shadowRange;       // +0x1dc draw range of the shadow quad (sub_0a3fc70)
    void                 *m_1e0;               // +0x1e0 argument a of vf_20
    uint32_t              m_1e8;               // +0x1e8 bit 0: a definition file is missing [I]
    bool                  m_1ec;               // +0x1ec vf_40
    uint8_t               pad_1ed[3];
    void                 *m_shadowVsCb;        // +0x1f0 'Shadow Const Vs Buffer'
    void                 *m_shadowPsCb;        // +0x1f8 'Shadow Const Ps Buffer'
    void                 *m_brightCb;          // +0x200 'Bright Const Buffer'
    uint64_t              pad_208;
    Unk_Buffer            m_sampleDesc;        // +0x210 'Lens-Flare-Sample-Desc-Buf'
    Unk_DynamicStream     m_stream220;         // +0x220
    Unk_DynamicStream     m_stream248;         // +0x248
};
static_assert(sizeof(Unk_LensFlareMgr) == 0x270, "Unk_LensFlareMgr size");

// Settings block (.bss 0x173f598) [V 0xa3e810].
struct Unk_LensFlareSettings
{
    bool    m_enabled;               // +0x00 tested by vf_28
    bool    m_01;                    // +0x01 returned by vf_48
    bool    m_02;                    // +0x02 cleared by vf_28
    uint8_t pad_03;
    float   m_04;                    // +0x04 1.0
    float   m_08;                    // +0x08 4.0
};

// The manager pointer keeps the type unk/render.h declares for it (Unk_PackageListener, slot 0
// only); this TU stores and reads it as Unk_LensFlareMgr.
Unk_PackageListener  *g_173f590;
Unk_LensFlareSettings g_173f598;

// @func 0x00a3dc20
// Out-of-line copy of the observer constructor (the manager constructor inlines it); no
// references in the image.
Unk_LensFlareObserver::Unk_LensFlareObserver(Unk_LensFlareMgr *pOwner)
    : Unk_ScriptObserver("", 0, "", 0xbdca3c82), m_pOwner(pOwner)
{
}

// @func 0x00a3dc60
// A definition module was loaded: give every element a constant-buffer pool (one array,
// allocated in the observer's context), set the elements up, and (re)insert the definition
// under the name id b.
void Unk_LensFlareObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, uint64_t e,
                                  Unk_ScriptObserverArg arg)
{
    (void)a;
    (void)key;
    (void)e;
    Unk_AllocContext ctx;
    ctx.field_00 = arg.m_value;
    PushAllocator(&ctx, "", 0, "");
    Unk_LensFlareMgr *pMgr = m_pOwner;
    Unk_LensFlareDef *pDef = (Unk_LensFlareDef *)pSymbol;
    uint32_t total = 0;
    for (uint32_t g = 0; g < pDef->m_numGroups; g++)
        total += pDef->m_pGroups[g].m_numElements;
    Unk_AllocContext cbCtx;
    cbCtx.field_00 = arg.m_value;
    Unk_LensFlareCb *pCbs = new (&cbCtx, 0x10) Unk_LensFlareCb[total];
    uint32_t index = 0;
    for (uint32_t g = 0; g < pDef->m_numGroups; g++) {
        Unk_LensFlareGroup &group = pDef->m_pGroups[g];
        for (uint32_t i = 0; i < group.m_numElements; i++) {
            group.m_pElements[i].m_pCb = &pCbs[index + i];
            m_pOwner->sub_0a3ded0(&group.m_pElements[i], true);
        }
        index += group.m_numElements;
    }
    Unk_LensFlareTable::Iter it = pMgr->m_defs.Find(b);
    if (it.node != pMgr->m_defs.EndNode())
        pMgr->m_defs.Erase(it);
    pMgr->m_defs.Insert(b, pDef, 0);
    PopAllocator();
}

// QuickSort of corelib/util/bigsort.h (assert 'jstack <= (I32)bufferSize', line 0x4f), inlined
// into sub_0a3ded0 for the input elements, compared by m_semanticIndex as a signed value (jle /
// jg); the same algorithm as exr-image.cpp's channel sort.  Swaps copy whole elements.
static inline void LensFlareSortElements(Unk_InputElementDesc *arr, uint32_t n, int32_t *istack,
                                         uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    Unk_InputElementDesc a;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if ((int32_t)arr[i].m_semanticIndex <= (int32_t)a.m_semanticIndex)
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
            Unk_InputElementDesc t = arr[k];
            arr[k] = arr[l + 1];
            arr[l + 1] = t;
            if ((int32_t)arr[l].m_semanticIndex > (int32_t)arr[ir].m_semanticIndex) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if ((int32_t)arr[l + 1].m_semanticIndex > (int32_t)arr[ir].m_semanticIndex) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if ((int32_t)arr[l].m_semanticIndex > (int32_t)arr[l + 1].m_semanticIndex) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && (int32_t)arr[i].m_semanticIndex < (int32_t)a.m_semanticIndex);
                do
                    --j;
                while (j >= i && (int32_t)arr[j].m_semanticIndex > (int32_t)a.m_semanticIndex);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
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

// @func 0x00a3ded0
// Sets an element up: on a load (loaded) the element's pool gets scope 5 with one buffer; the
// element's material (m_00 looked up in the level set; nothing when it is not found) registers its
// constant buffers in the element's pool (scope 5) and the manager's (scope 3); the input layout
// of the material's first pass is built from the technique's shader attributes ("ATTR", the
// attribute's semantic; format 2 (16 bytes) for semantic 4 and 0x10 (8 bytes) for 0 and 1, any
// other semantic keeping the previous attribute's format (0 at first), as compiled), sorted by
// semantic and packed, and stored in the element's pool record (+0x40).
void Unk_LensFlareMgr::sub_0a3ded0(Unk_LensFlareElement *pElement, bool loaded)
{
    void *pDevice = sub_0b3a610();
    // INFERRED capacity: the four entries the function clears; the count is not checked.
    Unk_InputElementDesc elems[4] = {};
    Unk_LensFlareCb *pCb = pElement->m_pCb;
    if (loaded)
        sub_0b62040(&pCb->m_pool, 5, 1);
    Unk_MaterialTableEntry *pEntry;
    if (!sub_0bef190(&m_levels, pElement->m_00, NULL, &pEntry))
        return;
    Unk_NgenMaterial *pMat = pEntry != NULL ? *(Unk_NgenMaterial *const *)pEntry : NULL;
    sub_0b6bf30(pMat, pDevice, &pCb->m_pool, 5, 7);
    sub_0b6bf30(pMat, pDevice, &m_cbPool, 3, 7);
    const Unk_NgenTechnique *pTech = (const Unk_NgenTechnique *)pMat->m_08[0]->m_20;
    const uint32_t n = pTech->m_10;
    if (n != 0) {
        uint32_t format = 0;
        for (uint32_t i = 0; i < n; i++) {
            const Unk_ShaderInputAttrib &attrib = ((const Unk_ShaderInputAttrib *)pTech->m_18)[i];
            const uint32_t semantic = attrib.m_semantic;
            if (semantic == 4)
                format = 2;
            else if (semantic == 1 || semantic == 0)
                format = 0x10;
            elems[i].m_pSemanticName = "ATTR";
            elems[i].m_semanticIndex = semantic;
            elems[i].m_0c = attrib.m_08;
            elems[i].m_format = format;
            elems[i].m_inputSlot = 0;
            elems[i].m_byteOffset = 0;
            elems[i].m_1c = 0;
            elems[i].m_20 = 0;
        }
        if (n >= 2) {
            ScopedTempAllocator temp("", 0, "");
            const uint32_t bufferSize = n * (uint32_t)sizeof(Unk_InputElementDesc);
            int32_t *istack = (int32_t *)new uint8_t[(uint64_t)n * sizeof(Unk_InputElementDesc)];
            LensFlareSortElements(elems, n, istack, bufferSize);
        }
        uint32_t offset = 0;
        for (uint32_t i = 0; i < n; i++) {
            elems[i].m_byteOffset = offset;
            uint32_t size;
            switch (elems[i].m_format) {
            case 2:    size = 0x10; break;
            case 6:    size = 0xc;  break;
            case 0xa:
            case 0x10: size = 8;    break;
            case 0x22: size = 4;    break;
            default:   size = 0;    break;
            }
            offset += size;
        }
    }
    pCb->m_40 = RequestInputLayout(g_1a51360, elems, n, pTech->m_28, (void *)pTech->m_30);
}

// @func 0x00a3e6f0
// A definition module was unloaded: remove the entry b when it still holds this definition.
// The element pools are not released here (as compiled).
void Unk_LensFlareObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, void *pSymbol,
                                  Unk_ScriptObserverArg arg)
{
    (void)a;
    (void)key;
    (void)arg;
    Unk_LensFlareTable &defs = m_pOwner->m_defs;
    Unk_LensFlareTable::Iter it = defs.Find(b);
    if (it.node != defs.EndNode() && it.node->value == pSymbol)
        defs.Erase(it);
}

// @func 0x00a3e7d0
// Called by GameInitInternal: create the manager once (0x270 bytes, context 0x36, align
// 0x10), then reset the settings.
void sub_0a3e7d0()
{
    if (g_173f590 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x36;
        g_173f590 = (Unk_PackageListener *)new (&ctx, 0x10) Unk_LensFlareMgr;
    }
    g_173f598.m_enabled = true;
    g_173f598.m_01 = false;
    g_173f598.m_02 = false;
    g_173f598.m_04 = 1.0f;
    g_173f598.m_08 = 4.0f;
}

// @func 0x00a3e840
// Constructor: the table (32 nodes, context 0x36), the constant-buffer pool (scope 3, 4
// entries), the two dynamic streams (64 KB and 0x12c000 bytes), three constant buffers, the
// sample-description buffer, the observer registration and eight shaders.
Unk_LensFlareMgr::Unk_LensFlareMgr() : m_observer(this)
{
    m_updateState = NULL;
    m_10 = NULL;
    sub_0bef070(&m_levels);
    m_numDraws = 0;
    m_defs.m_numBuckets = 0;
    m_defs.m_initialized = false;
    m_defs.m_buckets = NULL;
    m_defs.m_pDeadList = NULL;
    m_1c0 = 0;
    m_vs180 = NULL;
    m_ps188 = NULL;
    m_190 = NULL;
    m_vs198 = NULL;
    m_ps1a0 = NULL;
    m_1a8 = NULL;
    m_1ec = true;
    m_shadowVsCb = NULL;
    m_shadowPsCb = NULL;
    m_brightCb = NULL;
    memset(&m_sampleDesc, 0, 0x34);   // +0x210..+0x243 (the buffer and the first stream)
    DynStream24(m_stream220) = 7;
    memset(&m_stream248, 0, 0x20);
    m_stream248.m_bufferSize = 0;
    DynStream24(m_stream248) = 7;

    Unk_AllocContext ctx;
    ctx.field_00 = 0x36;
    PushAllocator(&ctx, "", 0, "");
    m_defs.Init(32, "", 0, "");
    PopAllocator();
    sub_0b62040(&m_cbPool, 3, 4);

    void *pDevice = sub_0b3a610();
    sub_0b8f3f0(&m_stream220, pDevice, 0x10000, 0, 7);
    sub_0b8f3f0(&m_stream248, pDevice, 0x12c000, 1, 7);
    uint32_t memType = 0xf;
    m_shadowVsCb = sub_0b49490(pDevice, &memType, 0x40, 7, NULL);
    memType = 0xf;
    m_shadowPsCb = sub_0b49490(pDevice, &memType, 0x2c0, 7, NULL);
    memType = 0xf;
    m_brightCb = sub_0b49490(pDevice, &memType, 0x20, 7, NULL);
    m_sampleDesc.Create(pDevice, Unk_GpuFormat(0xf), 0x20, 0x40, 2, 0);
    sub_0b2db90(&m_shadowVsCb, "Shadow Const Vs Buffer");
    sub_0b2db90(&m_shadowPsCb, "Shadow Const Ps Buffer");
    sub_0b2db90(&m_brightCb, "Bright Const Buffer");
    sub_0b2db90(&m_sampleDesc, "Lens-Flare-Sample-Desc-Buf");
    sub_0b2ddd0(&m_sampleDesc.m_view, "Lens-Flare-Sample-Desc-Texture");
    sub_0bba720((Unk_ScriptObserver *)&m_observer);

    m_vs180 = sub_0a9a3c0(g_178c798, 0xaddda48e);
    m_ps188 = sub_0a9a520(g_178c798, 0x15d2847a);
    m_190 = NULL;
    m_vs198 = sub_0a9a3c0(g_178c798, 0xc305ae0d);
    m_ps1a0 = sub_0a9a520(g_178c798, 0x35578120);
    m_1a8 = NULL;
    m_cs1b0 = sub_0a9a680(g_178c798, 0x7243ab0f);
    m_cs1b8 = sub_0a9a680(g_178c798, 0x90beac41);
}

// @func 0x00a3ef40
// Vtable +0x00 (the 'misc-fx' package callback of common-drawscript-init.cpp): add the
// package to the level set, then set every element of every definition up again.
void Unk_LensFlareMgr::OnLogin(void *pPackage)
{
    sub_0bef090(&m_levels, pPackage, false);
    for (Unk_LensFlareTable::Iter it = m_defs.Begin(); it.node != m_defs.EndNode();) {
        Unk_LensFlareDef *pDef = it.node->value;
        for (uint32_t g = 0; g < pDef->m_numGroups; g++) {
            Unk_LensFlareGroup &group = pDef->m_pGroups[g];
            for (uint32_t i = 0; i < group.m_numElements; i++)
                sub_0a3ded0(&group.m_pElements[i], false);
        }
        Unk_LensFlareTable::Advance(it);
    }
}

// @func 0x00a3f080
// The loop of OnLogin without the level-set update; no references in the image.
void Unk_LensFlareMgr::sub_0a3f080()
{
    for (Unk_LensFlareTable::Iter it = m_defs.Begin(); it.node != m_defs.EndNode();) {
        Unk_LensFlareDef *pDef = it.node->value;
        for (uint32_t g = 0; g < pDef->m_numGroups; g++) {
            Unk_LensFlareGroup &group = pDef->m_pGroups[g];
            for (uint32_t i = 0; i < group.m_numElements; i++)
                sub_0a3ded0(&group.m_pElements[i], false);
        }
        Unk_LensFlareTable::Advance(it);
    }
}

// @func 0x00a3f1b0
// Vtable +0x08: queue a flare of definition nameId for this frame (only with the render option
// g_181a770 +0x6df).  The state is the current one on a thread whose job-system info has bit 6 of
// byte +0x38 set, else the previous frame's.  At most 64 flares ("Too many flares on screen").
// The entry is claimed and filled only when the definition exists; the frame's element total
// then grows by the element counts of its groups (the compiler vectorised that sum,
// 0xa3f327..0xa3f58c; a definition without groups leaves the total unchanged).
void Unk_LensFlareMgr::vf_08(const Unk_Vec4f *pPos, const Unk_LensFlareColor *pColor, uint32_t nameId,
                             uint32_t a, bool b, float f)
{
    if (!g_181a770[0x6df])
        return;
    Unk_c6acc0_out info;
    Unk_LensFlareUpdateState *pState;
    if (sub_0c6acc0(&info))
        pState = (info.field_38 & 0x40) ? m_updateState : m_10;
    else
        pState = m_10;
    if (pState->m_counts.m_count == 0x40) {
        sub_0c84610(2);   // MsgSetThreadChannel
        sub_0c84640("ERROR: Too many flares on screen\n");
        return;
    }
    Unk_LensFlareTable::Iter it = m_defs.Find(nameId);
    if (it.node == m_defs.EndNode())
        return;
    const Unk_LensFlareDef *pDef = it.node->value;
    if (pDef == NULL)
        return;
    const uint32_t index = pState->m_counts.m_count;
    uint32_t total = pState->m_counts.m_numElements;
    pState->m_counts.m_count = index + 1;
    Unk_LensFlareQueued &q = pState->m_flares[index];
    q.m_nameId = nameId;
    q.m_04 = f;
    q.m_pos = *pPos;
    q.m_10 = a;
    q.m_08 = b;
    q.m_color = *pColor;
    if (pDef->m_numGroups == 0)
        return;
    for (uint32_t g = 0; g < pDef->m_numGroups; g++)
        total += pDef->m_pGroups[g].m_numElements;
    pState->m_counts.m_numElements = total;
}

// @func 0x00a3f5b0
// GameFrameBegin (assert function name): a new update state (0x1010 bytes, context 0x45).
void Unk_LensFlareMgr::GameFrameBegin()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x45;
    m_updateState = (Unk_LensFlareUpdateState *)sub_0c81190(0x1010, &ctx);
    RECON_ASSERT(m_updateState, "m_updateState", LENSFLARE_FILE, "GameFrameBegin", 0x1ae);
    const Unk_LensFlareCounts zero = { 0, 0 };
    m_updateState->m_counts = zero;
}

// @func 0x00a3f620
// Vtable +0x18: the frame's state becomes the previous one.
void Unk_LensFlareMgr::vf_18()
{
    m_10 = m_updateState;
    m_updateState = NULL;
}

// @func 0x00a3f640
// Vtable +0x20 (render-mgr.cpp 0xa879ee): when the frame has a view (+0x138), open the two
// dynamic streams, refresh the level set, build the flares, run the optional passes and close
// the streams; ends with sub_0a405b0 (tail call).
void Unk_LensFlareMgr::vf_20(Unk_GfxContext *pCtx, Unk_RenderViewCtx *pView, void *a, void *b)
{
    if (*(const uint64_t *)(sub_09b1f00() + 0x138) == 0)
        return;
    sub_0b8f480(&m_stream220, pCtx);
    sub_0b8f480(&m_stream248, pCtx);
    sub_0bef0f0(&m_levels);
    BuildFlares(pView, pCtx);
    if (m_b8)
        sub_0a3fc70(pView);
    sub_0b8f4b0(&m_stream220, pCtx);
    sub_0b8f4b0(&m_stream248, pCtx);
    m_1e0 = a;
    if (m_b8)
        sub_0a40140(pView, pCtx, b);
    sub_0a405b0(pView, pCtx);
}

// Row r of b times the 4x4 rows a: x a0 + y a1, + z a2, + w a3 (the order of the adds in the
// image, 0xa401a8..0xa40283).
static inline __m128 LensFlareRowMul(__m128 r, const __m128 *a)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(a[0], UnkV_Splat0(r)), _mm_mul_ps(UnkV_Splat1(r), a[1]));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(r), a[2]), t);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(r), a[3]), t);
}

// @func 0x00a3f740
// BuildFlares (assert function name): for the frame's queued flares ('ls', +0x138 of the frame
// state) allocate the draw records (element total, context 0x34), reset the pass state, and
// clear the 0x800-byte sample-description buffer.  Each flare whose definition is known gets its
// screen rectangle (sub_0a40d40, inlined here) written to sample slot m_b4; a visible flare takes
// a sample index by the definition's type (0: none, -1; 1: the shadow sample 0, enabling the
// shadow pass; 2: the next of 64 screen samples, skipped when they are used up) and its
// elements are built by sub_0a40f60.  Unknown definitions set bit 0 of m_1e8.
void Unk_LensFlareMgr::BuildFlares(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx)
{
    Unk_LensFlareUpdateState *ls = *(Unk_LensFlareUpdateState *const *)(sub_09b1f00() + 0x138);
    RECON_ASSERT(ls, "ls", LENSFLARE_FILE, "BuildFlares", 0x281);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    m_pDraws = (Unk_LensFlareDraw *)sub_0c812c0((uint64_t)ls->m_counts.m_numElements * 0x18, &ctx, 0x10);
    m_numDraws = 0;
    m_b4 = 1;
    m_b8 = false;
    void *pAlloc = m_sampleDesc.m_pMemory;
    uint8_t *pSamples = (uint8_t *)sub_0b436b0(&pAlloc, 0x800, NULL);
    memset(pSamples, 0, 0x800);
    // The definition pointer lives across iterations: a flare whose name id is not in the table
    // reuses the previous flare's definition (as compiled; NULL only before the first match).
    const Unk_LensFlareDef *pDef = NULL;
    for (uint32_t i = 0; i < ls->m_counts.m_count; i++) {
        Unk_LensFlareQueued &flare = ls->m_flares[i];
        Unk_LensFlareTable::Iter it = m_defs.Find(flare.m_nameId);
        if (it.node != m_defs.EndNode())
            pDef = it.node->value;
        m_1e8 |= (pDef == NULL);
        if (pDef == NULL)
            continue;
        const uint16_t w = *(const uint16_t *)(g_17a1290 + 0x1a6);
        const uint16_t h = *(const uint16_t *)(g_17a1290 + 0x1a8);
        Unk_LensFlareDims dims;
        dims.m_width = w != 0 ? w : 1;
        dims.m_height = h != 0 ? h : 1;
        const bool visible = sub_0a40d40((Unk_LensFlareRect *)(pSamples + (size_t)m_b4 * 0x20), pView,
                                         &flare.m_pos, pDef->m_type, dims, flare.m_04);
        if (g_173f598.m_01) {
            sub_0c84610(2);   // MsgSetThreadChannel
            // The count argument is 0 [V 0xa3fb79].
            sub_0c84640("position: %s\n", sub_0985790((const float *)(pSamples + (size_t)m_b4 * 0x20), 0));
        }
        if (!visible)
            continue;
        switch (pDef->m_type) {
        case 0:
            flare.m_sample = -1;
            break;
        case 1:
            m_b8 = true;
            flare.m_sample = 0;
            break;
        case 2: {
            const uint32_t slot = m_b4;
            if (slot == 0x40)
                continue;
            m_b4 = slot + 1;
            flare.m_sample = (int32_t)slot;
            break;
        }
        }
        sub_0a40f60(pView, &flare, pDef, dims);
    }
    pAlloc = m_sampleDesc.m_pMemory;
    sub_0b437d0(&pAlloc, pCtx, pSamples, 0x800);
}

static const char s_streamFile[] = ".\\ndlib/render/post/dynamic-stream-mgr.h";

// Inline accessors of ndlib/render/post/dynamic-stream-mgr.h [N assert texts and functions]; the
// same file-local copies as tu_1363.cpp (GetPointer added: line 0x87, returns m_pCurrent).
static inline uint8_t *Lf_GetPointerAligned(Unk_DynamicStream *s, uint64_t align)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "GetPointerAligned", 0x71);
    const uint64_t used = (uint64_t)(s->m_pCurrent - s->m_pBufferStart) + (align - 1);
    return s->m_pBufferStart + (used - used % align);
}
static inline uint8_t *Lf_GetPointer(Unk_DynamicStream *s)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "GetPointer", 0x87);
    return s->m_pCurrent;
}
static inline void Lf_SetPointer(Unk_DynamicStream *s, uint8_t *p)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "SetPointer", 0x92);
    s->m_pCurrent = p;
    RECON_ASSERT(s->m_pCurrent - s->m_pBufferStart <= (int64_t)s->m_bufferSize,
                 "m_pCurrent - m_pBufferStart <= m_bufferSize", s_streamFile, "SetPointer", 0x94);
}
static inline int64_t Lf_GetIndexByPointerAndAlignedSize(Unk_DynamicStream *s, const void *p, int64_t size)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile,
                 "GetIndexByPointerAndAlignedSize", 0x99);
    return ((const uint8_t *)p - s->m_pBufferStart) / size;
}

// Vertex of the shadow-pass quad, 0x14 bytes [V 0xa3fe68..0xa3fefc].
struct Unk_LensFlareUv
{
    float u;
    float v;
};
struct Unk_LensFlareVertex
{
    float           m_pos[3];
    Unk_LensFlareUv m_uv;
};

// Stores the xyz lanes of p and the uv pair.
static inline void LensFlareSetVertex(Unk_LensFlareVertex &v, __m128 p, const Unk_LensFlareUv &uv)
{
    float f[4];
    _mm_storeu_ps(f, p);
    v.m_pos[0] = f[0];
    v.m_pos[1] = f[1];
    v.m_pos[2] = f[2];
    v.m_uv = uv;
}

// @func 0x00a3fc70
// Shadow-pass geometry (vf_20 when m_b8): a camera-facing quad of half size view +0x63c around
// the camera position moved along the view direction by the sample z offset (g_173f598 +0x04):
// four vertices into the first stream (aligned to 0x14 bytes), six 16-bit indices
// (0, 1, 2, 0, 2, 3) into the second; m_1c8 cleared and the draw range stored in m_1dc.
void Unk_LensFlareMgr::sub_0a3fc70(Unk_RenderViewCtx *pView)
{
    const Unk_RenderCamera *pCam = sub_0abb180(pView);
    const __m128 up = UnkR_Load(pCam->m_210);
    const uint8_t *pSettings = (const uint8_t *)pView->m_10;
    const __m128 right = UnkR_Load(pCam->m_200);
    const __m128 dir = UnkR_Load(pCam->m_220);
    const __m128 pos = UnkR_Load(pCam->m_230);
    Unk_LensFlareVertex *pVerts = (Unk_LensFlareVertex *)Lf_GetPointerAligned(&m_stream220, 0x14);
    uint16_t *pIndices = (uint16_t *)Lf_GetPointer(&m_stream248);
    pIndices[0] = 0;
    pIndices[1] = 1;
    pIndices[2] = 2;
    pIndices[3] = 0;
    pIndices[4] = 2;
    pIndices[5] = 3;
    const __m128 s = _mm_set1_ps(*(const float *)(pSettings + 0x63c));
    const __m128 center = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(g_173f598.m_04), dir), pos);
    const __m128 negRight = _mm_sub_ps(_mm_setzero_ps(), right);
    const __m128 v0 = _mm_add_ps(center, _mm_mul_ps(_mm_sub_ps(right, up), s));
    const __m128 v1 = _mm_add_ps(center, _mm_mul_ps(_mm_sub_ps(negRight, up), s));
    const __m128 v2 = _mm_add_ps(center, _mm_mul_ps(_mm_add_ps(negRight, up), s));
    const __m128 v3 = _mm_add_ps(center, _mm_mul_ps(_mm_add_ps(right, up), s));
    const Unk_LensFlareUv uvs[4] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
    LensFlareSetVertex(pVerts[0], v0, uvs[0]);
    LensFlareSetVertex(pVerts[1], v1, uvs[1]);
    LensFlareSetVertex(pVerts[2], v2, uvs[2]);
    LensFlareSetVertex(pVerts[3], v3, uvs[3]);
    memset(m_1c8, 0, sizeof(m_1c8));
    m_1d8 = 0;
    m_shadowRange.m_base = (uint16_t)Lf_GetIndexByPointerAndAlignedSize(&m_stream220, pVerts, 0x14);
    m_shadowRange.m_first = (uint16_t)Lf_GetIndexByPointerAndAlignedSize(&m_stream248, pIndices, 2);
    Lf_SetPointer(&m_stream220, (uint8_t *)(pVerts + 4));
    Lf_SetPointer(&m_stream248, (uint8_t *)(pIndices + 6));
}

// @func 0x00a40140
// Shadow pass (vf_20 when m_b8): the transposed product of the camera matrices +0x40 and +0x80
// into the 'Shadow Const Vs Buffer', 0x2c0 bytes of pPsConsts into the 'Shadow Const Ps Buffer',
// the shadow texture of g_17a1290 chosen by the frame's mode (+0x170 of sub_09b1f00(): 1 -> 4,
// 2 -> 6, else 5; 0x60 bytes each from +0x3eb0), sampler 5, and an indexed draw of the streams
// (range m_1dc) into target set 0x13; with g_181db24 +0x32 a debug copy (set 0x33) after
// unbinding the render-target slots.
void Unk_LensFlareMgr::sub_0a40140(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx, void *pPsConsts)
{
    const Unk_RenderCamera *pProjCam = sub_0abb180(pView);
    const Unk_RenderCamera *pViewCam = sub_0abb180(pView);
    const float *v = (const float *)&pViewCam->m_040;
    const float *pr = (const float *)&pProjCam->m_080;
    const __m128 a[4] = { _mm_loadu_ps(pr), _mm_loadu_ps(pr + 4), _mm_loadu_ps(pr + 8), _mm_loadu_ps(pr + 12) };
    const __m128 r0 = LensFlareRowMul(_mm_loadu_ps(v), a);
    const __m128 r1 = LensFlareRowMul(_mm_loadu_ps(v + 4), a);
    const __m128 r2 = LensFlareRowMul(_mm_loadu_ps(v + 8), a);
    const __m128 r3 = LensFlareRowMul(_mm_loadu_ps(v + 12), a);
    // Transpose [V 0xa40269..0xa40330].
    const __m128 lo01 = _mm_unpacklo_ps(r0, r1);
    const __m128 hi01 = _mm_unpackhi_ps(r0, r1);
    const __m128 lo23 = _mm_unpacklo_ps(r2, r3);
    const __m128 hi23 = _mm_unpackhi_ps(r2, r3);
    const __m128 c0 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const __m128 c2 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(hi01), _mm_castps_pd(hi23)));

    const uint32_t mode = *(const uint32_t *)(sub_09b1f00() + 0x170);
    void *pGpuVs = NULL;
    void *pGpuPs = NULL;
    const __m128 c1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const uint64_t index = mode == 2 ? 6 : ((uint64_t)(mode != 1) | 4);
    const __m128 c3 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(hi01), _mm_castps_pd(hi23)));
    void *pTexture = *(void *const *)(g_17a1290 + 0x3eb0 + index * 0x60);
    void *pSampler = g_179fb98.m_000[5];
    float *pVs = (float *)sub_0b436b0(&m_shadowVsCb, 0x40, &pGpuVs);
    _mm_storeu_ps(pVs, c0);
    _mm_storeu_ps(pVs + 4, c1);
    _mm_storeu_ps(pVs + 8, c2);
    _mm_storeu_ps(pVs + 12, c3);
    sub_0b437d0(&m_shadowVsCb, pCtx, pVs, 0x40);
    void *pPs = sub_0b436b0(&m_shadowPsCb, 0x2c0, &pGpuPs);
    memcpy(pPs, pPsConsts, 0x2c0);
    sub_0b437d0(&m_shadowPsCb, pCtx, pPs, 0x2c0);

    sub_0abd6e0(g_17a1290, pCtx, 0x13, 0, 0, false);
    SetVsConstantBuffers(pCtx, 0, 1, &pGpuVs);
    SetPsConstantBuffers(pCtx, 1, 1, &pGpuPs);
    SetPsTextures(pCtx, 1, 1, &pTexture);
    SetPsSamplers(pCtx, 2, 1, &pSampler);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b2f490(pCtx, g_179fb98.m_1d0[0], 0, m_stream220.m_08, 0x14, 0, 0, 0xffffffff);
    sub_0b2f670(pCtx, m_stream248.m_08, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b32920(pCtx, 0);
    sub_0b4c540(pCtx, m_vs180);
    sub_0b4c580(pCtx, m_ps188);
    sub_0b301c0(pCtx, 6, m_shadowRange.m_first, m_shadowRange.m_base);
    if (g_181db24[0x32]) {
        for (uint32_t i = 0; i < *(const uint32_t *)(g_17a1290 + 0x4e40); i++) {
            const uint8_t *pSurface = *(uint8_t *const *)(g_17a1290 + 0x4e48 + (size_t)i * 8);
            if (pSurface != NULL)
                sub_0b309c0(pCtx, *(void *const *)(pSurface + 0x20), i, 0);
        }
        sub_0abdd50(g_17a1290, pCtx, 0x33, 0, 0);
    }
    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
}

// @func 0x00a405b0
// End of the render pass (tail call of vf_20): unbind the render-target slots of g_17a1290
// (+0x4e40 count, +0x4e48 surfaces), then up to two compute passes on the target +0x1210 (the
// optional one with the first compute shader when m_b8; the second, m_b4 - 1 groups, with the
// view's projection terms and g_181db24 +0x38 in the bright constant buffer), with an optional
// debug full-screen draw of target set 0x7d (g_181db24 +0x33); release the dispatch labels, an
// optional debug copy (g_181db24 +0x34), and print the sun occlusion (first float of the target
// +0x1210's memory) when g_173f598 +0x01 is set.
void Unk_LensFlareMgr::sub_0a405b0(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx)
{
    for (uint32_t i = 0; i < *(const uint32_t *)(g_17a1290 + 0x4e40); i++) {
        const uint8_t *pSurface = *(uint8_t *const *)(g_17a1290 + 0x4e48 + (size_t)i * 8);
        if (pSurface != NULL)
            sub_0b309c0(pCtx, *(void *const *)(pSurface + 0x20), i, 0);
    }
    void *pTarget = *(void *const *)(g_17a1290 + 0x1210);
    sub_0b30860(pCtx);
    void *pLabel0 = NULL;
    void *pLabel1 = NULL;
    void *views[2];
    if (m_b8) {
        views[0] = *(void *const *)(g_17a1290 + 0x1190);
        sub_0b327b0(pCtx, m_cs1b0);
        sub_0b32210(pCtx, 0, 1, views);
        sub_0b32230(pCtx, 0, 1, &pTarget);
        sub_0b30340(pCtx, 1, 1, 1, &pLabel0);
    }
    if (m_b4 >= 2) {
        views[0] = *(void *const *)(g_17a1290 + 0x3f10);
        views[1] = (void *)m_sampleDesc.m_view.m_00;
        const Unk_RenderCamera *pCam = sub_0abb180(pView);
        const uint32_t value = *(const uint32_t *)(g_181db24 + 0x38);
        void *pGpu = NULL;
        // UNRESOLVED: 0x2c0 bytes are requested from the 0x20-byte bright buffer and 0x20 are
        // committed below (as compiled).
        uint8_t *p = (uint8_t *)sub_0b436b0(&m_brightCb, 0x2c0, &pGpu);
        // Lanes: z of projection rows 2 and 3, then 0, 0 [V 0xa406f4..0xa40718].
        const __m128 *proj = (const __m128 *)&pCam->m_080;
        const __m128 r2 = _mm_blend_ps(_mm_setzero_ps(), proj[2], 7);
        const __m128 r3 = _mm_blend_ps(_mm_setzero_ps(), proj[3], 7);
        _mm_storeu_ps((float *)p, _mm_unpackhi_ps(r2, r3));
        *(uint32_t *)(p + 0x10) = value;
        sub_0b437d0(&m_brightCb, pCtx, p, 0x20);
        sub_0b327b0(pCtx, m_cs1b8);
        sub_0b31df0(pCtx, 0, 1, &pGpu);
        sub_0b32210(pCtx, 0, 2, views);
        sub_0b32230(pCtx, 0, 1, &pTarget);
        sub_0b30340(pCtx, m_b4 - 1, 1, 1, &pLabel1);
        if (g_181db24[0x33]) {
            sub_0abd6e0(g_17a1290, pCtx, 0x7d, 0, 0, false);
            SetPsConstantBuffers(pCtx, 0, 1, &pGpu);
            SetPsTextures(pCtx, 0, 2, views);
            sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
            sub_0b4b980(pCtx, g_179fb98.m_108[0]);
            sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
            sub_0b2f710(pCtx, 5);
            sub_0b32920(pCtx, 0);
            sub_0b4c540(pCtx, m_vs198);
            sub_0b4c580(pCtx, m_ps1a0);
            sub_0b302f0(pCtx, 3, 0);
            sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
        }
    }
    sub_0b30870(pCtx);
    if (pLabel0 != NULL)
        sub_0b30710(pCtx, pLabel0);
    if (pLabel1 != NULL)
        sub_0b30710(pCtx, pLabel1);
    if (g_181db24[0x34]) {
        sub_0abdd50(g_17a1290, pCtx, 0x34, 0, 0);
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, false);
    }
    uint64_t target = *(const uint64_t *)(g_17a1290 + 0x1210);
    const float *pOcclusion = (const float *)sub_0b43d40(&target);
    if (g_173f598.m_01) {
        sub_0c84610(2);   // MsgSetThreadChannel
        sub_0c84640("Sun occlusion: %f\n", (double)*pOcclusion);
    }
}

// @func 0x00a40940
// Vtable +0x28 (render-mgr.cpp 0xa87a06): when enabled and the frame has a view, draw every
// record of the pass (sub_0a40a50); then report missing definition files once (not in
// builds whose build number is -1).
void Unk_LensFlareMgr::vf_28(Unk_GfxContext *pCtx, Unk_RenderViewCtx *pView, void *pState, uint32_t pass,
                             uint32_t b)
{
    (void)b;
    if (!g_173f598.m_enabled)
        return;
    if (*(const uint64_t *)(sub_09b1f00() + 0x138) == 0)
        return;
    uint8_t *pDst = (uint8_t *)m_1e0;   // Q14: loaded first, matching the load order
    *(uint64_t *)(pDst + 0x1d0) = *(const uint64_t *)&g_17a1290[0x11e8];
    for (uint32_t i = 0; i < m_numDraws; i++) {
        if (m_pDraws[i].m_pass == (uint16_t)pass)
            sub_0a40a50(pView, pCtx, (Unk_NgenCbView *)pState, &m_pDraws[i]);
    }
    g_173f598.m_02 = false;
    if (g_1524a70.field_c8 != -1 && (m_1e8 & 1)) {
        sub_0c84610(2);   // MsgSetThreadChannel
        sub_0c84640("ERROR: Missing lens flare def files. Dump lensflare error log for list.\n");
    }
    m_1e8 = 0;
}

// Constant-buffer view of a pool: count, entries and scope copied into one 0x18-byte entry of
// the list given to sub_0b6af60 (the same three fields hud-quad.cpp copies) [V 0xa40b7c..0xa40bd7].
static inline void LensFlareSetView(Unk_NgenCbView &view, const Unk_CBufferPool &pool)
{
    view.m_count = pool.m_count;
    view.m_pEntries = pool.m_pEntries;
    *(uint32_t *)view.pad_10 = pool.m_scope;
}

// Constant-data block 5 handed to sub_0b63030 (0x90 bytes from rsp+0xf0, INFERRED size: the
// frame ends at rsp+0x1e0).  Only +0x70 and +0x80 are written.
struct Unk_LensFlareDrawConsts
{
    uint8_t pad_00[0x70];            // UNRESOLVED: never written by sub_0a40a50 (stack contents)
    __m128  m_70;                    // +0x70 (draw count as float, 0, 0, 0)
    __m128  m_80;                    // +0x80 (element m_50 + view +0x668, (m_54 - m_50) * view +0x664, 0, 0)
    uint8_t pad_90[0x10];
};

// @func 0x00a40a50
// Draws one flare record: rebuild the material's constant buffers, fill the manager's pool and
// the element's pool from a local data block, bind the material pass with the lists (2: the
// material, 3: the manager, 5: the element), the vertex buffer of the first dynamic stream
// (stride 0x20) and the index buffer of the second, then draw the record's index range.
void Unk_LensFlareMgr::sub_0a40a50(Unk_RenderViewCtx *pView, Unk_GfxContext *pCtx, Unk_NgenCbView *pViews,
                                   Unk_LensFlareDraw *pDraw)
{
    Unk_LensFlareElement *pElem = pDraw->m_pElement;
    Unk_NgenMaterial *pMat = pDraw->m_pMaterial;
    const uint8_t *pSettings = (const uint8_t *)pView->m_10;
    Unk_NgenMatParam *pTech = pMat->m_08 != NULL ? *pMat->m_08 : NULL;
    Unk_LensFlareCb *pCb = pElem->m_pCb;
    Unk_CBufferPool *pPool = &m_cbPool;

    Unk_LensFlareDrawConsts consts;
    // vcvtsi2ss of the 16-bit count into lane 0, other lanes cleared [V 0xa40ab2..0xa40ad0].
    consts.m_70 = _mm_setr_ps((float)pDraw->m_count, 0.0f, 0.0f, 0.0f);
    const float f50 = pElem->m_50;
    const float f54 = pElem->m_54;
    consts.m_80 = _mm_setr_ps(f50 + *(const float *)(pSettings + 0x668),
                              (f54 - f50) * *(const float *)(pSettings + 0x664), 0.0f, 0.0f);
    const void *blocks[7] = { NULL, NULL, NULL, NULL, NULL, &consts, NULL };

    sub_0b6bea0(pMat, pCtx, true);
    sub_0b63030((uint8_t *)pPool, pCtx, NULL, (void *)blocks, false);
    sub_0b63030((uint8_t *)pCb, pCtx, NULL, (void *)blocks, true);
    LensFlareSetView(pViews[2], pMat->m_20);
    LensFlareSetView(pViews[3], m_cbPool);
    if (pCb != NULL)
        LensFlareSetView(pViews[5], pCb->m_pool);
    else
        pViews[5].m_count = 0;

    // Vertex-stream block (the layout of hud-quad.cpp's 'streams') [V rsp+0x58..+0x88].
    struct
    {
        void           *m_layout;
        uint32_t        m_count;
        void *const    *m_ppBuffers;
        const uint32_t *m_pStrides;
        uint32_t        m_20;
        void           *m_28;
        uint32_t        m_30;
    } streams;
    void *buffer = m_stream220.m_08;
    uint32_t stride = 0x20;
    streams.m_layout = pCb->m_40;   // read without the NULL test above (as compiled)
    streams.m_count = 1;
    streams.m_ppBuffers = &buffer;
    streams.m_pStrides = &stride;
    streams.m_20 = 0;
    streams.m_28 = NULL;
    streams.m_30 = 0xffffffff;
    // Argument 9 is stored as a 32-bit 0 [V 0xa40c7d] (declared void* in render.h).
    sub_0b6af60(pTech, pCtx, pViews, (void *const *)m_1e0, NULL, NULL, NULL, &streams, NULL, NULL,
                NULL, NULL);
    sub_0b2f670(pCtx, m_stream248.m_08, 0x39, 0);
    sub_0b2f710(pCtx, 5);
    sub_0b301c0(pCtx, 0x12, pDraw->m_indices & 0xffff, pDraw->m_indices >> 16);
    pViews[2].m_count = 0;
    pViews[3].m_count = 0;
    pViews[5].m_count = 0;
}

// @func 0x00a40d00
void Unk_LensFlareMgr::vf_30(Unk_GfxContext *pCtx)
{
    (void)pCtx;
}

// @func 0x00a40d10
Unk_LensFlareUpdateState *Unk_LensFlareMgr::vf_38()
{
    return m_10;
}

// @func 0x00a40d20
bool Unk_LensFlareMgr::vf_48()
{
    return g_173f598.m_01;
}

// @func 0x00a40d30
// Vtable +0x40 (screen-shot-ctrl.cpp calls it with false / true).
void Unk_LensFlareMgr::vf_40(bool on)
{
    m_1ec = on;
}

// Two floats passed packed in xmm0.
struct Unk_LensFlareVec2
{
    float x;
    float y;
};

// @func 0x00a40d40
// Projects pPos with the camera matrix +0xc0.  Behind the camera (clip z < 0, or NaN): false.
// mode 0 / 1: true without output; mode > 2: false.  mode 2: the pixel position
// (0.5 w (x + 1), -0.5 h (y - 1)) after a Newton-refined 1 / w, a square of half size
// h / 32 * size (size above 1080 counts as 32; x half again with g_181a770 +0x7d0), clamped to
// [0, w] x [0, h]; false when its area is exactly 0, otherwise the rectangle and clip w are
// stored.  this is not read; no references in the image.
bool Unk_LensFlareMgr::sub_0a40d40(Unk_LensFlareRect *pOut, const Unk_RenderViewCtx *pView, const Unk_Vec4f *pPos,
                                   uint32_t mode, Unk_LensFlareDims dims, float size)
{
    const Unk_RenderCamera *pCam = sub_0abb180(pView);
    const __m128 p = UnkR_Load(*pPos);
    const __m128 *m = (const __m128 *)&pCam->m_0c0;
    __m128 xy = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m[0]), _mm_mul_ps(UnkV_Splat1(p), m[1]));
    __m128 clip = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m[2]), xy), m[3]);
    float c[4];
    _mm_storeu_ps(c, clip);
    if (!(c[2] >= 0.0f))
        return false;
    if (mode < 2)
        return true;
    if (mode != 2)
        return false;

    __m128 ndc = _mm_mul_ps(clip, UnkV_RecipNR(UnkV_Splat3(clip)));
    float n[4];
    _mm_storeu_ps(n, ndc);
    const float halfW = (float)dims.m_width * 0.5f;
    const float negHalfH = (float)dims.m_height * -0.5f;
    const float unit = (float)dims.m_height / 32.0f;
    const float sx = halfW * (n[0] + 1.0f);
    const float sy = negHalfH * (n[1] + -1.0f);
    const __m128 limit = _mm_setr_ps((float)dims.m_width, (float)dims.m_height, (float)dims.m_width,
                                     (float)dims.m_height);
    const float s = size > 1080.0f ? 32.0f : size;
    const float ey = unit * s;
    const float ex = g_181a770[0x7d0] ? ey * 0.5f : ey;
    __m128 rect = _mm_setr_ps(sx - ex, sy - ey, sx + ex, sy + ey);
    rect = _mm_max_ps(_mm_min_ps(rect, limit), _mm_setzero_ps());
    float r[4];
    _mm_storeu_ps(r, rect);
    if ((r[2] - r[0]) * (r[3] - r[1]) == 0.0f)
        return false;
    UnkR_Store(pOut->m_rect, rect);
    pOut->m_w = c[3];
    return true;
}

// @func 0x00a40f60
// Builds the elements of one visible flare (called by BuildFlares).  t = the source's distance
// from the screen centre (pixels, x doubled with g_181a770 +0x7d0) over the half diagonal times
// the reference length scale; nothing when t > 1 (or NaN).  Per group: position = offset * t_g
// (t_g = t a + b) and offset / ndc length ratio * t_g; per element (te = t m_20) three
// quadratics: scale (times view +0x660 and the camera's 1/tan(fov/2)), alpha (times view +0x64c,
// clamped to [0, 1] into the colour's w with view +0x640..+0x648 as rgb, times the flare colour)
// and rotation, handed to sub_0a41440.  Debug output with g_173f598 +0x01.
void Unk_LensFlareMgr::sub_0a40f60(Unk_RenderViewCtx *pView, const Unk_LensFlareQueued *pFlare,
                                   const Unk_LensFlareDef *pDef, Unk_LensFlareDims dims)
{
    const Unk_RenderCamera *pCam = sub_0abb180(pView);
    const uint8_t *pSettings = (const uint8_t *)pView->m_10;
    const __m128 size = _mm_setr_ps((float)dims.m_width, (float)dims.m_height, 0.0f, 0.0f);
    const bool wide = g_181a770[0x7d0] != 0;
    const __m128 center = _mm_mul_ps(size, _mm_setr_ps(0.5f, -0.5f, 0.0f, 0.0f));
    float sz[4], ctr[4];
    _mm_storeu_ps(sz, size);
    _mm_storeu_ps(ctr, center);
    const float halfH = sz[1] * 0.5f;
    const float hx = wide ? ctr[0] + ctr[0] : ctr[0];
    const float diag = sqrtf(halfH * halfH + hx * hx);
    const __m128 half = _mm_insert_ps(center, _mm_set_ss(halfH), 0x10);
    const float invRef = 1.0f / (diag * g_173f598.m_08);

    const __m128 p = UnkR_Load(pFlare->m_pos);
    const __m128 *m = (const __m128 *)&pCam->m_0c0;
    __m128 xy = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m[0]), _mm_mul_ps(UnkV_Splat1(p), m[1]));
    __m128 clip = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m[2]), xy), m[3]);
    const __m128 ndc = _mm_mul_ps(clip, UnkV_RecipNR(UnkV_Splat3(clip)));
    const __m128 offset = _mm_sub_ps(_mm_mul_ps(center, _mm_add_ps(ndc, _mm_setr_ps(1.0f, -1.0f, 0.0f, 0.0f))),
                                     half);
    float d[4], n[4];
    _mm_storeu_ps(d, offset);
    _mm_storeu_ps(n, ndc);
    const float dx = wide ? d[0] + d[0] : d[0];
    const float dist = sqrtf(d[1] * d[1] + dx * dx);
    const float t = invRef * dist;
    if (!(1.0f >= t))
        return;
    const float nx = wide ? n[0] + n[0] : n[0];
    if (pDef->m_numGroups == 0)
        return;
    const float ratio = dist / sqrtf(n[1] * n[1] + nx * nx);
    const float alphaScale = *(const float *)(pSettings + 0x64c);
    const float sizeScale = *(const float *)(pSettings + 0x660) * pCam->m_244;

    for (uint32_t g = 0; g < pDef->m_numGroups; g++) {
        const Unk_LensFlareGroup &group = pDef->m_pGroups[g];
        const float gt = t * group.m_00 + group.m_04;
        Unk_LensFlareVec3 pos;
        pos.x = d[0] * gt;
        pos.y = d[1] * gt;
        pos.z = gt * ratio;
        if (g_173f598.m_01) {
            sub_0c84610(2);   // MsgSetThreadChannel
            sub_0c84640("Group %d\n", g);
        }
        for (uint32_t e = 0; e < group.m_numElements; e++) {
            const Unk_LensFlareElement *pEl = &group.m_pElements[e];
            const float et = t * pEl->m_20;
            const float scale = ((et * (et * pEl->m_38) + et * pEl->m_3c) + pEl->m_40) * sizeScale;
            const float alpha = ((et * (et * pEl->m_2c) + et * pEl->m_30) + pEl->m_34) * alphaScale;
            const float rot = (et * (et * pEl->m_44) + et * pEl->m_48) + pEl->m_4c;
            const float a = _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(alpha), _mm_set_ss(0.0f)),
                                                     _mm_set_ss(1.0f)));
            const __m128 tint = _mm_setr_ps(*(const float *)(pSettings + 0x640), *(const float *)(pSettings + 0x644),
                                            *(const float *)(pSettings + 0x648), a);
            Unk_Vec4f color;
            UnkR_Store(color, _mm_mul_ps(tint, _mm_loadu_ps((const float *)&pFlare->m_color)));
            if (g_173f598.m_01) {
                sub_0c84610(2);   // MsgSetThreadChannel
                sub_0c84640("   Element %d: t=%f scale=%f alpha=%f rot=%f color=%s mat=%s\n", e, (double)et,
                            (double)scale, (double)alpha, (double)rot, sub_0985790(color.m, 4), "");
            }
            sub_0a41440(pView, pEl, &pos, Unk_Vec4(UnkR_Load(color)), pFlare->m_sample, scale, rot, dims);
        }
    }
}

// Vertex of an element polygon, 0x20 bytes [V 0xa41a83..0xa41f54] (render-75).
struct Unk_LensFlareElemVertex
{
    float m_pos[2];                  // +0x00 clip-space xy
    float m_uv[2];                   // +0x08
    float m_color[4];                // +0x10
};

// 18 16-bit indices: a fan of six triangles over the eight vertices [V rodata 0x115fbe0 and the
// dword 0x70006 at +0x20].
static const uint16_t s_lensFlareFan[18] = { 0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5, 0, 5, 6, 0, 6, 7 };

// @func 0x00a41440
// Builds one element (called per element by sub_0a40f60): an octagon of eight vertices around the
// centre (pixel space: half the target size plus pos.xy * m_20, or the element's m_24 in mode 3)
// spanned by the axes U (half extent m_04) and V (half extent m_08), both scaled by `scale`, with
// corner offsets of +-tan(22.5 deg) (0.41421354) and uvs on the matching unit octagon.  The axes
// come from the 16-bit mode m_58: 1 the normalised pos.xy (V) and its perpendicular (U); 2 a basis
// from the normalised pos (U = normalise((0, 1, 0) x n), V = normalise(n x U)), whose vertex z
// values also set eight alpha factors clamp((z - m_5c) / (m_60 - m_5c), 0, 1); otherwise
// (cos rot, sin rot) and (-sin rot, cos rot).  The vertices are mapped to clip space
// (2 / w, -2 / h, offset (-1, 1)) and scaled about the mapped centre by k (x also by 0.5 with
// g_181a770 +0x7d0), k = u16 g_17a1290 +0x1a8 / 1080, or 1 / 1080 when that is 0 (kept as in
// the code).  Colour = color * m_10, w times the vertex alpha.  With the element's material
// (sub_0bef190) a draw record is appended and both stream pointers advance; without it nothing
// is committed.  pView is not read.
// UNRESOLVED: the two _FSin calls also zero esi (a third argument the wrapper does not pass).
void Unk_LensFlareMgr::sub_0a41440(Unk_RenderViewCtx *pView, const Unk_LensFlareElement *pEl,
                                   const Unk_LensFlareVec3 *pPos, Unk_Vec4 color, int32_t sample, float scale,
                                   float rot, Unk_LensFlareDims dims)
{
    (void)pView;
    const float w = (float)dims.m_width;
    const float h = (float)dims.m_height;
    Unk_LensFlareElemVertex *v = (Unk_LensFlareElemVertex *)Lf_GetPointerAligned(&m_stream220, 0x20);
    uint16_t *pIndices = (uint16_t *)Lf_GetPointer(&m_stream248);
    memcpy(pIndices, s_lensFlareFan, sizeof(s_lensFlareFan));

    const uint16_t mode = pEl->m_58;
    float cx, cy;
    if (mode == 3) {
        cx = pEl->m_24[0];
        cy = pEl->m_24[1];
    } else {
        cx = w * 0.5f + pEl->m_20 * pPos->x;
        cy = h * 0.5f + pEl->m_20 * pPos->y;
    }
    float alpha[8] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };   // rodata 0x115fc00
    float ux, uy, vx, vy;
    const float kEps = 1.0842022e-19f;   // rodata 0x115fb84
    if (mode == 2) {
        const float px = pPos->x, py = pPos->y, pz = pPos->z;
        const float len = sqrtf(px * px + py * py + pz * pz);
        const float inv = kEps >= len ? 1.0f : 1.0f / len;
        const float nx = px * inv, ny = py * inv, nz = pz * inv;
        // c = (0, 1, 0) x n, the zero products kept as the code computes them.
        const float c0 = nz - ny * 0.0f;
        const float c1 = nx * 0.0f - nz * 0.0f;
        const float c2 = ny * 0.0f - nx;
        const float cLen = sqrtf(c2 * c2 + (c0 * c0 + c1 * c1));
        const float cInv = kEps >= cLen ? 1.0f : 1.0f / cLen;
        const float rx = cInv * c0, ry = cInv * c1, rz = cInv * c2;
        // q = n x r
        const float q0 = ny * rz - nz * ry;
        const float q1 = nz * rx - nx * rz;
        const float q2 = nx * ry - ny * rx;
        const float qLen = sqrtf(q2 * q2 + (q0 * q0 + q1 * q1));
        const float qInv = kEps >= qLen ? 1.0f : 1.0f / qLen;
        const float qx = qInv * q0, qy = qInv * q1, qz = qInv * q2;
        const float kb = 0.41421354f, kc = -0.41421354f;   // rodata 0x115fb88 / 0x115fb8c
        const float z[8] = { qz * kb - rz, qz * kc - rz, rz * kc - qz, rz * kb - qz,
                             rz + qz * kc, rz + qz * kb, rz * kb + qz, rz * kc + qz };
        const float lo = pEl->m_5c;
        const float range = pEl->m_60 - lo;
        for (int i = 0; i < 8; i++) {
            const float a = (z[i] - lo) / range;
            alpha[i] = _mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(a), _mm_setzero_ps()),
                                                _mm_set_ss(1.0f)));   // 8-lane vmaxps / vminps
        }
        ux = rx;
        uy = ry;
        vx = qx;
        vy = qy;
    } else if (mode == 1) {
        const float px = pPos->x, py = pPos->y;
        const float len = sqrtf(px * px + py * py);
        const float inv = len > kEps ? 1.0f / len : 1.0f;
        const float nx = px * inv, ny = py * inv;
        ux = ny;
        uy = -nx;
        vx = nx;
        vy = ny;
    } else {
        const float s = sinf(rot);
        const float c = cosf(rot);
        ux = c;
        uy = s;
        vx = -s;
        vy = c;
    }

    const float a = pEl->m_04;
    const float b = pEl->m_08;
    const float kb = 0.41421354f, kc = -0.41421354f;
    const float sux = ux * scale, suy = uy * scale, svx = vx * scale, svy = vy * scale;
    const float uxA = sux * a, uyA = suy * a;
    const float lx = cx - uxA, ly = cy - uyA;          // a = -1
    const float rxA = cx + uxA, ryA = cy + uyA;        // a = +1
    const float ckx = cx + sux * (a * kc), cky = cy + suy * (a * kc);
    const float cbx = cx + sux * (a * kb), cby = cy + suy * (a * kb);
    float pos[8][2];
    pos[0][0] = lx + svx * (b * kb);   pos[0][1] = ly + svy * (b * kb);
    pos[1][0] = lx + svx * (b * kc);   pos[1][1] = ly + svy * (b * kc);
    pos[2][0] = svx * -b + ckx;        pos[2][1] = svy * -b + cky;
    pos[3][0] = svx * -b + cbx;        pos[3][1] = svy * -b + cby;
    pos[4][0] = rxA + svx * (b * kc);  pos[4][1] = ryA + svy * (b * kc);
    pos[5][0] = rxA + svx * (b * kb);  pos[5][1] = ryA + svy * (b * kb);
    pos[6][0] = svx * b + cbx;         pos[6][1] = svy * b + cby;
    pos[7][0] = svx * b + ckx;         pos[7][1] = svy * b + cky;

    static const float kUv[8][2] = {
        { 0.0f, 0.70710677f }, { 0.0f, 0.29289323f }, { 0.29289323f, 0.0f }, { 0.70710677f, 0.0f },
        { 1.0f, 0.29289323f }, { 1.0f, 0.70710677f }, { 0.70710677f, 1.0f }, { 0.29289323f, 1.0f },
    };
    for (int i = 0; i < 8; i++) {
        v[i].m_uv[0] = kUv[i][0];
        v[i].m_uv[1] = kUv[i][1];
    }

    const float sx = 2.0f / w;
    const float sy = -2.0f / h;
    const uint16_t res = *(const uint16_t *)(g_17a1290 + 0x1a8);
    const float k = res != 0 ? (float)res / 1080.0f : 0.00092592591f;   // rodata 0x115fb9c
    const float mcx = sx * cx + -1.0f;
    const float mcy = sy * cy + 1.0f;
    const float kx = (g_181a770[0x7d0] ? 0.5f : 1.0f) * k;
    for (int i = 0; i < 8; i++) {
        v[i].m_pos[0] = sx * pos[i][0] + -1.0f;
        v[i].m_pos[1] = sy * pos[i][1] + 1.0f;
        v[i].m_pos[0] = mcx + kx * (v[i].m_pos[0] - mcx);
        v[i].m_pos[1] = mcy + k * (v[i].m_pos[1] - mcy);
    }

    color.m = _mm_mul_ps(color.m, _mm_loadu_ps(pEl->m_10));
    for (int i = 0; i < 8; i++) {
        float c[4];
        _mm_storeu_ps(c, color.m);
        v[i].m_color[0] = c[0];
        v[i].m_color[1] = c[1];
        v[i].m_color[2] = c[2];
        v[i].m_color[3] = c[3] * alpha[i];
    }

    Unk_MaterialTableEntry *pEntry;
    if (!sub_0bef190(&m_levels, pEl->m_00, NULL, &pEntry))
        return;
    Unk_LensFlareDraw *pDraw = &m_pDraws[m_numDraws++];
    pDraw->m_pElement = (Unk_LensFlareElement *)pEl;
    pDraw->m_pMaterial = *(Unk_NgenMaterial **)pEntry;
    pDraw->m_pass = pEl->m_5a;
    pDraw->m_count = (uint16_t)sample;
    uint16_t *pRange = (uint16_t *)&pDraw->m_indices;
    pRange[1] = (uint16_t)Lf_GetIndexByPointerAndAlignedSize(&m_stream220, v, 0x20);
    pRange[0] = (uint16_t)Lf_GetIndexByPointerAndAlignedSize(&m_stream248, pIndices, 2);
    Lf_SetPointer(&m_stream220, (uint8_t *)(v + 8));
    Lf_SetPointer(&m_stream248, (uint8_t *)(pIndices + 18));
    sub_0b63ae0(&pEl->m_pCb->m_pool);
}

// @func 0x00a41410
// Length of v, with x doubled while the render option g_181a770 +0x7d0 is set [I: a
// side-by-side / half-width mode].  No references in the image.
float sub_0a41410(Unk_LensFlareVec2 v)
{
    const float x = g_181a770[0x7d0] ? v.x + v.x : v.x;
    return sqrtf(v.y * v.y + x * x);
}

// Entry of an enum item's table: {name, value}, a NULL name ends it (unk/level.h, sub_0a29d30).
// The tables are function-local statics initialised under a guard [V 0xa4220d..0xa42273], which
// the user constructor reproduces (INFERRED: the original's reason for the guard).
struct Unk_LensFlareEnumEntry
{
    Unk_LensFlareEnumEntry(const char *name, int32_t value) : m_name(name), m_value(value) {}
    const char *m_name;
    int32_t     m_value;
};

bool        sub_0a42560(Unk_DMenuItem *pItem, I32 msg);
const char *sub_0a42590(const Unk_DMenuItem *pItem);

// @func 0x00a421e0
// The 'Lens Flare' debug menu (allocator context 0xa): sample z offset and reference length
// scale (0..10, steps 0.1 / 1) of g_173f598, the sun-flare sample type and location (enum items
// on g_1520728 +0x10 / +0x14), the three flags, and 'Reload MiscFX Level' (level name id
// 0x54f36661) when the game interface's byte +0x2e20 is set, else a grey text line.
Unk_DMenu *sub_0a421e0()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    PushAllocator(&ctx, "", 0, "");
    static Unk_LensFlareEnumEntry s_sampleTypes[] = {
        Unk_LensFlareEnumEntry("Screen Sample", 3),
        Unk_LensFlareEnumEntry("Sun Shadow", 0),
        Unk_LensFlareEnumEntry(NULL, 0),
    };
    static Unk_LensFlareEnumEntry s_locations[] = {
        Unk_LensFlareEnumEntry("Light direction", 0),
        Unk_LensFlareEnumEntry("Render setting", 1),
        Unk_LensFlareEnumEntry(NULL, 0),
    };
    Unk_DMenu *pMenu = (Unk_DMenu *)operator new(0xb0);
    sub_0a2d900(pMenu, "Lens Flare", 0, 0);

    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xc8);
    Unk_DMenuFloatPair range = { 0.0f, 10.0f };
    Unk_DMenuFloatPair steps = { 0.1f, 1.0f };
    sub_0a2ba30(it, "Sample Z offset", &g_173f598.m_04, &range, &steps);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem *)operator new(0xc8);
    Unk_DMenuFloatPair range2 = { 0.0f, 10.0f };
    Unk_DMenuFloatPair steps2 = { 0.1f, 1.0f };
    sub_0a2ba30(it, "Reference length scale", &g_173f598.m_08, &range2, &steps2);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem *)operator new(0xc0);
    sub_0a29d30(it, "Sunflare Sample Type", s_sampleTypes, sub_0a29e90, (U64)(g_1520728 + 0x10), 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem *)operator new(0xc0);
    sub_0a29d30(it, "Sunflare Location", s_locations, sub_0a29e90, (U64)(g_1520728 + 0x14), 0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a29830(it, "Dump error log to TTY", &g_173f598.m_02);
    sub_0a2dcc0(pMenu, it);
    void *pMem = operator new(0x90);   // separator (0x90 bytes, smaller than Unk_DMenuItem)
    it = (Unk_DMenuItem *)pMem;
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a29830(it, "Debug", &g_173f598.m_01);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a29830(it, "Draw Lens Flare", &g_173f598.m_enabled);
    sub_0a2dcc0(pMenu, it);

    if (((const uint8_t *)g_1524a70.field_00)[0x2e20]) {
        it = (Unk_DMenuItem *)operator new(0xa0);
        sub_0a2c830(it, "Reload MiscFX Level", sub_0a42560, 0x54f36661, 0);
    } else {
        pMem = operator new(0x98);         // text item (0x98 bytes)
        it = (Unk_DMenuItem *)pMem;
        sub_0a29600(it, sub_0a42590, 0xff404040, "Can't Reload Override Level - Re-run With Local Flag");
    }
    sub_0a2dcc0(pMenu, it);
    PopAllocator();
    return pMenu;
}

// @func 0x00a42560
// Debug-menu callback (referenced by sub_0a421e0): on message 4 [I: activate] request the
// unload of the level whose name id is the item's value.  Returns true.
bool sub_0a42560(Unk_DMenuItem *pItem, I32 msg)
{
    if (msg == 4) {
        StringId32 levelId = (StringId32)pItem->m_data;   // read before the manager [V 0xa42570]
        Level *pLevel = sub_079f680(g_1524a70.field_48, levelId);
        if (pLevel)
            sub_0798fb0(pLevel);
    }
    return true;
}

// @func 0x00a42590
// Text callback of the text item made by sub_0a421e0: the item's data (the text pointer).
const char *sub_0a42590(const Unk_DMenuItem *pItem)
{
    return (const char *)pItem->m_data;
}

// @func 0x00a425a0 sym=_ZN21Unk_LensFlareObserverD2Ev
// @func 0x00a425b0 sym=_ZN21Unk_LensFlareObserverD0Ev
// Observer destructor (slot 0, empty); slot 1 is the deleting destructor (operator delete).
Unk_LensFlareObserver::~Unk_LensFlareObserver()
{
}

// @func 0x00a425c0 sym=_ZN13Unk_HashTableIjP16Unk_LensFlareDefE6InsertEjRKS1_i
// corelib hashtable Insert, instantiated for the definition table (unk/hashtable.h).
template Unk_LensFlareTable::Iter Unk_LensFlareTable::Insert(uint32_t key, Unk_LensFlareDef *const &value,
                                                             int mode);
