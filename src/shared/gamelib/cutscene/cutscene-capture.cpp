// shared/src/gamelib/cutscene/cutscene-capture.cpp (TU 752)
// Address range 0x75a180..0x75c643, 38 functions (19 reconstructed here).
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// cutscene/cutscene-capture.cpp' (unique-cpp-path-string).
// Reconstructed by o55-gcut-1.
//
// Cutscene frame capture: a capture object holding the render-pass map (a DC map, 'pPassMap' [N]),
// a per-pass enable table, the frame counters and the capture resolution; a screenshot save job and
// a "SAVING PNG" debug-text state.  All type names are placeholders; layouts are file-local overlays
// (no other reconstructed TU touches them yet).
//
// Not reconstructed (large render/IO code, left for later): 0x75a430 BeginPass, 0x75a5c0,
// 0x75a970, 0x75aa30, 0x75ab20, 0x75ad40 BeginCapturing, 0x75b0e0 CaptureComplete, 0x75b1e0,
// 0x75b300, 0x75b440, 0x75b5d0, 0x75b6b0 CutsceneCaptureRenderSaveScreenshotBufferToDisk, 0x75b910,
// 0x75ba20, 0x75bb60, 0x75c020, 0x75c290 HighResImageCaptureSaveHighResScreenshotBufferToDisk,
// 0x75c490, 0x75c570.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"          // U8..U64
#include "unk/startup.h"          // Unk_AllocContext, sub_0c6b090
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, sub_0c81070, operator new[](size, ctx)
#include "unk/script.h"           // Unk_DcMap, sub_0bc4820
#include "unk/level.h"            // g_181a770
#include "unk/render.h"           // g_1526120
#include "unk/game-object.h"      // g_16970f0
#include "unk/ndlib-io.h"         // sub_0bcb9e0
#include "unk/cutscene.h"         // g_1520560

#define CUTSCENE_CAPTURE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/cutscene-capture.cpp"

// One render pass of the capture: DC map key and enable flag.  8 bytes [V 0x75a2b0].
struct Unk_CapturePass
{
    U32  m_id;        // +0x00 [V]
    bool m_enabled;   // +0x04 [V]
};

// Pointer-sized value cleared with an atomic exchange [V xchg 0x75a1b2].  INFERRED wrapper.
struct Unk_CaptureAtomic
{
    Unk_CaptureAtomic() { __atomic_store_n(&m_value, (U64)0, __ATOMIC_SEQ_CST); }
    U64 m_value;
};

// File-local overlay.  Size at least 0x79 [V].
struct Unk_CutsceneCapture
{
    Unk_CutsceneCapture();
    U64  sub_075a1d0(U32 key) const;
    void InitializePasses(const Unk_DcMap* pPassMap);
    bool sub_075a2d0(U32 id) const;
    void sub_075a300(U32 id, bool enabled);
    U64  sub_075a330() const;
    void* sub_075a370() const;
    void sub_075a3a0(float width, float height);
    void BeginPass();             // 0x75a430, not reconstructed
    void sub_075a5c0();           // 0x75a5c0, not reconstructed
    void sub_075a900();
    bool sub_075a920();
    bool sub_075a950() const;
    bool sub_075ac40();
    void sub_075acd0(const void* pPass);

    const Unk_DcMap*  m_pPassMap;    // +0x00 [N 'pPassMap']
    U64               m_numPasses;   // +0x08 [V] m_pPassMap->m_count (sign-extended)
    Unk_CapturePass*  m_passes;      // +0x10 [V]
    U64               field_18;      // +0x18 [V] frames to capture [I]
    U64               field_20;      // +0x20 [V] frames captured [I]
    U64               field_28;      // +0x28 cleared
    U8                field_30;      // +0x30 cleared
    U8                pad_31[7];
    U64               field_38;      // +0x38 cleared
    U32               field_40;      // +0x40 cleared
    U32               pad_44;
    const U8*         field_48;      // +0x48 [V] current pass record; dword +0x1c == 4 [I]
    void*             field_50;      // +0x50 [V] returned by 0x75a370
    bool              field_58;      // +0x58 [V] capturing [I]
    U8                pad_59[3];
    I32               field_5c;      // +0x5c [V] -1; frames to skip [I]
    Unk_CaptureAtomic field_60;      // +0x60 [V] pending work while non-zero [I]
    U64               field_68;
    float             field_70;      // +0x70 [V] -1; capture width
    float             field_74;      // +0x74 [V] -1; capture height
    U8                field_78;      // +0x78 [V] copied to g_181a770 +0x6ea
};

// Screenshot save job.  Only the bytes the code touches.  [V 0x75b410]
struct Unk_CaptureSaveJob
{
    Unk_CaptureSaveJob();
    bool sub_075b430() const;
    void sub_075b9f0();

    U64           field_00;      // +0x000 [V]
    U8            pad_08[0x400];
    U64           field_408;     // +0x408 [V]
    U8            pad_410[8];
    Unk_JobHandle* m_pJob;       // +0x418 [V] waited for with sub_0c6b090
    U8            field_420;     // +0x420 [V]
    U8            field_421;     // +0x421 [V] returned by 0x75b430
};

// "SAVING PNG" debug-text state.  [V 0x75bfd0]
struct Unk_CaptureSavePng
{
    Unk_CaptureSavePng();
    bool sub_075c000() const;
    bool sub_075c010() const;

    bool        field_00;   // +0x00 [V]
    bool        field_01;   // +0x01 [V]
    bool        field_02;   // +0x02 [V] returned by 0x75c000
    U8          pad_03[5];
    U64         field_08;   // +0x08 [V]
    const char* m_text;     // +0x10 [V] 'SAVING PNG'
    float       field_18;   // +0x18 [V] 0.30 [I: x]
    float       field_1c;   // +0x1c [V] 0.45 [I: y]
    float       field_20;   // +0x20 [V] 1.0
    float       field_24;   // +0x24 [V] 0
    float       field_28;   // +0x28 [V] 0
    float       field_2c;   // +0x2c [V] 0.33
    float       field_30;   // +0x30 [V] 0
    float       field_34;   // +0x34 [V] 0
};

// @func 0x0075a180
Unk_CutsceneCapture::Unk_CutsceneCapture()
    : m_pPassMap(NULL), m_numPasses(0), m_passes(NULL), field_18(0), field_20(0), field_28(0),
      field_30(0), field_38(0), field_40(0), field_48(NULL), field_50(NULL), field_58(false),
      field_5c(-1), field_60(), field_70(-1.0f), field_74(-1.0f)
{
}

// @func 0x0075a1d0
U64 Unk_CutsceneCapture::sub_075a1d0(U32 key) const
{
    return sub_0bc4820(m_pPassMap, key);
}

// @func 0x0075a1e0
void Unk_CutsceneCapture::InitializePasses(const Unk_DcMap* pPassMap)
{
    RECON_ASSERT(pPassMap, "pPassMap", CUTSCENE_CAPTURE_FILE, "InitializePasses", 0x4a);
    m_pPassMap = pPassMap;
    m_numPasses = pPassMap->m_count;
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    sub_0c7e290(&ctx);
    if (m_passes)
        sub_0c81070(m_passes);
    Unk_AllocContext ctx2;
    ctx2.field_00 = 8;
    m_passes = new (&ctx2) Unk_CapturePass[m_pPassMap->m_count];
    for (U64 i = 0; i < m_numPasses; i++) {
        m_passes[i].m_id = m_pPassMap->m_keys[i];
        m_passes[i].m_enabled = false;
    }
}

// @func 0x0075a2d0
bool Unk_CutsceneCapture::sub_075a2d0(U32 id) const
{
    for (U64 i = 0; i < m_numPasses; i++) {
        if (m_passes[i].m_id == id)
            return m_passes[i].m_enabled;
    }
    return false;
}

// @func 0x0075a300
void Unk_CutsceneCapture::sub_075a300(U32 id, bool enabled)
{
    for (U64 i = 0; i < m_numPasses; i++) {
        if (m_passes[i].m_id == id)
            m_passes[i].m_enabled = enabled;
    }
}

// @func 0x0075a330
U64 Unk_CutsceneCapture::sub_075a330() const
{
    U64 n = 0;
    for (U64 i = 0; i < m_numPasses; i++)
        n += m_passes[i].m_enabled;
    return n;
}

// @func 0x0075a370
void* Unk_CutsceneCapture::sub_075a370() const
{
    if (g_1520560[4] && *(const I32*)(g_181a770 + 0x490) != 0)
        return NULL;
    return field_50;
}

// @func 0x0075a3a0
void Unk_CutsceneCapture::sub_075a3a0(float width, float height)
{
    field_58 = true;
    float scale = g_1520560[5] ? 2.0f : 1.0f;
    field_70 = floorf(scale * width + 0.5f);
    field_74 = floorf(scale * height + 0.5f);
    field_20 = 0;
    g_181a770[0x6df] = 1;
    BeginPass();
    sub_075a5c0();
}

// @func 0x0075a900
void Unk_CutsceneCapture::sub_075a900()
{
    field_58 = true;
    field_20 = field_18;
    g_181a770[0x6df] = 0;
}

// @func 0x0075a920
bool Unk_CutsceneCapture::sub_075a920()
{
    if (field_5c != 0) {
        field_5c--;
        return false;
    }
    if (!field_58)
        return false;
    if (field_20 < field_18)
        return false;
    return field_60.m_value == 0;
}

// @func 0x0075a950
bool Unk_CutsceneCapture::sub_075a950() const
{
    if (field_5c != 0)
        return false;
    return field_58;
}

// @func 0x0075ac40
// Ends a frame: restores the pass state (0x75acd0 inlined) and advances the frame counter;
// true when all frames are captured.
bool Unk_CutsceneCapture::sub_075ac40()
{
    field_50 = NULL;
    sub_075acd0(field_48);
    return ++field_20 >= field_18;
}

// @func 0x0075acd0
void Unk_CutsceneCapture::sub_075acd0(const void* pPass)
{
    if (pPass == NULL)
        return;
    if (*(const I32*)((const U8*)pPass + 0x1c) == 4)
        g_181a770[0x6ea] = field_78;
    I32* pSetting = (I32*)(g_1526120 + 0x54);
    I32 zero = 0;
    *pSetting = 0;
    g_181a770[0x217] = 1;
    sub_0bcb9e0(pSetting, &zero);
    g_16970f0[0xf7a] = 1;
}

// @func 0x0075b410
Unk_CaptureSaveJob::Unk_CaptureSaveJob()
    : field_00(0), field_408(0), m_pJob(NULL), field_420(0), field_421(0)
{
    for (int i = 0; i < 8; i++)
        pad_410[i] = 0;   // +0x410..+0x417 are cleared with the neighbours [V 16-byte stores]
}

// @func 0x0075b430
bool Unk_CaptureSaveJob::sub_075b430() const
{
    return field_421;
}

// @func 0x0075b9f0
void Unk_CaptureSaveJob::sub_075b9f0()
{
    if (m_pJob) {
        sub_0c6b090(m_pJob, 0, 0);
        m_pJob = NULL;
    }
}

// @func 0x0075bfd0
Unk_CaptureSavePng::Unk_CaptureSavePng()
    : field_00(false), field_01(false), field_02(false), field_08(0), m_text("SAVING PNG"),
      field_18(0.3f), field_1c(0.45f), field_20(1.0f), field_24(0.0f), field_28(0.0f),
      field_2c(0.33f), field_30(0.0f), field_34(0.0f)
{
}

// @func 0x0075c000
bool Unk_CaptureSavePng::sub_075c000() const
{
    return field_02;
}

// @func 0x0075c010
bool Unk_CaptureSavePng::sub_075c010() const
{
    return field_00;
}
