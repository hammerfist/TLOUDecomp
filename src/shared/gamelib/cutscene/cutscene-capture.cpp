// shared/src/gamelib/cutscene/cutscene-capture.cpp (TU 752)
// Address range 0x75a180..0x75c643, 38 functions (completed by pending8).
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// cutscene/cutscene-capture.cpp' (unique-cpp-path-string).
// Reconstructed by o55-gcut-1.
//
// Cutscene frame capture: a capture object holding the render-pass map (a DC map, 'pPassMap' [N]),
// a per-pass enable table, the frame counters and the capture resolution; a screenshot save job and
// a "SAVING PNG" debug-text state.  All type names are placeholders; layouts are file-local overlays
// (no other reconstructed TU touches them yet).
//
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

#include "unk/gl-capture-state.h"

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
    const I32 count = m_pPassMap->m_count;
    Unk_AllocContext ctx2;
    ctx2.field_00 = 8;
    m_passes = new (&ctx2) Unk_CapturePass[count];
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

#include "unk/gl-752.h"
template<class T> static T& at(void* p, int n) { return *(T*)((U8*)p + n); }
static U32& pixel() { return at<U32>(g_181a770, 0x490); }
static U32& scale() { return at<U32>(g_181a770, 0x48c); }
static U32 sampleCount() { return sub_0aebcd0((Unk_RenderOptions*)g_181a770); }
static const char* passName(const U8* pass) { return *(const char* const*)(pass + 0x10); }
static U32 source(const U8* pass) { return *(const U32*)(pass + 0x1c); }


// @func 0x0075ab20
void sub_075ab20(Unk_CutsceneCapture* c, const U8* pass)
{
    static const I32 modes[] = {0x94, 0x17, 0, 0x98, 0x99, 0x9a};
    U32 type = source(pass);
    bool normal = type < 2 || type > 7;
    I32 mode = normal ? 0 : modes[type - 2];
    if (type == 4) {
        c->field_78 = g_181a770[0x6ea];
        g_181a770[0x6ea] = 0;
    } else if (!normal)
        g_181a770[0x217] = 0;
    I32& setting = at<I32>(g_1526120, 0x54);
    setting = mode;
    sub_0bcb9e0(&setting, &mode);
    g_16970f0[0xf7a] = normal;
}

// @func 0x0075a430
U32 Unk_CutsceneCapture::BeginPass()
{
    field_48 = (const U8*)sub_075a1d0(((U32*)field_28)[field_20]);
    RECON_ASSERT(field_48, "m_pPass", CUTSCENE_CAPTURE_FILE, "BeginPass", 250);
    sub_075ab20(this, field_48);
    return ((U32*)field_28)[field_20];
}

// @func 0x0075a970
char* sub_075a970(Unk_CutsceneCapture*, char* out, size_t size, const char* scene, const char* pass)
{
    U8* game = (U8*)g_1524a70.field_00;
    bool local = game[0x2e20];
    snprintf(out, size, local ? "%s/%s/%s%s/%s" : "/host/u:/%s/%s/%s%s/%s",
             local ? (char*)game + 0x918 : at<char*>(game, 0x110), at<char*>(g_1520560, 16),
             scene, g_1520560[5] ? "_60hz" : "", pass);
    return out;
}

// @func 0x0075aa30
char* sub_075aa30(Unk_CutsceneCapture* c, char* out, size_t size, const char* scene, const char* pass, I32 frame)
{
    char dir[1024];
    sub_075a970(c, dir, 1023, scene, pass);
    snprintf(out, size, "%s/%05d", dir, frame);
    return out;
}
static Process* cutscene(Unk_CutsceneCapture* c)
{
    return Unk_ProcessFromHandle((Unk_ProcessHandleRec*)c->field_38, c->field_40);
}

// @func 0x0075a5c0
void Unk_CutsceneCapture::sub_075a5c0()
{
    Process* p = cutscene(this);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    char* path = (char*)sub_0c811e0(1024, &ctx);
    field_50 = sub_0c81190(sizeof(CaptureFrame), &ctx);
    I64 frame = GetCurrentFrameNumber();
    CaptureFrame* f = (CaptureFrame*)field_50;
    f->frame = frame;
    f->cutscene = sub_0956d00(cutscene(this));
    f->width = (U64)field_70;
    f->height = (U64)field_74;
    f->pass = field_48;
    sub_075aa30(this, path, 1023, sub_0956d10(p), passName(field_48), (I32)(I64)field_74);
    ((CaptureFrame*)field_50)->path = path;
    __atomic_add_fetch(&field_60.m_value, 1, __ATOMIC_SEQ_CST);
    RECON_ASSERTF(pixel() == ~0u, "g_renderOptions.m_subPixelIdx == -1", CUTSCENE_CAPTURE_FILE,
                  "AllocFrameParams", 238, "Sub pixel index is %d?!", pixel());
    if (g_1520560[4]) pixel() = 0;
}

// @func 0x0075ad40
void BeginCapturing(Unk_CutsceneCapture* c, Unk_ProcessHandle h)
{
    RECON_ASSERT(!c->field_48, "!m_pPass", CUTSCENE_CAPTURE_FILE, "BeginCapturing", 275);
    RECON_ASSERT(!c->field_30, "!m_capturing", CUTSCENE_CAPTURE_FILE, "BeginCapturing", 276);
    at<U32>(g_181a770, 0x7bc) = 0;
    c->field_38 = (U64)h.m_pRec;
    c->field_40 = h.m_id;
    Process* p = cutscene(c);
    RECON_ASSERT(c->m_pPassMap, "m_pPassMap", CUTSCENE_CAPTURE_FILE, "BeginCapturing", 287);
    RECON_ASSERT(c->m_passes, "m_pPassEnabled", CUTSCENE_CAPTURE_FILE, "BeginCapturing", 288);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    c->field_28 = (U64)new (&ctx) U32[c->sub_075a330()];
    c->field_18 = 0;
    for (U64 i = 0; i < c->m_numPasses; ++i) {
        if (!c->m_passes[i].m_enabled) continue;
        U32 id = c->m_passes[i].m_id;
        ((U32*)c->field_28)[c->field_18++] = id;
        const U8* pass = (const U8*)c->sub_075a1d0(id);
        char dir[1024];
        sub_075a970(c, dir, 1023, sub_0956d10(p), passName(pass));
        sub_0a4ea40(dir);
    }
    RECON_ASSERT(c->field_18, "m_numEnabledPasses > 0", CUTSCENE_CAPTURE_FILE, "BeginCapturing", 314);
    c->field_20 = 0;
    c->field_30 = 1;
    c->field_58 = false;
    c->field_5c = 0;
    if (g_1520560[4]) scale() = 2;
}
static void selectCaptureHeap()
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    sub_0c7e290(&ctx);
}

// @func 0x0075b0e0
void CaptureComplete(Unk_CutsceneCapture* c, Unk_ProcessHandle h)
{
    RECON_ASSERT(c->field_30, "m_capturing", CUTSCENE_CAPTURE_FILE, "CaptureComplete", 341);
    RECON_ASSERT(c->field_38 == (U64)h.m_pRec && c->field_40 == h.m_id,
                 "hCutscene == m_hCutscene", CUTSCENE_CAPTURE_FILE, "CaptureComplete", 342);
    c->field_38 = 0;
    c->field_40 = 0;
    selectCaptureHeap();
    if (c->field_28) sub_0c81070((void*)c->field_28);
    c->field_48 = nullptr;
    c->field_18 = c->field_20 = c->field_28 = c->field_30 = 0;
    g_181a770[0x6df] = 1;
}

// @func 0x0075b1e0
void sub_075b1e0(Unk_CutsceneCapture* c)
{
    I64 n = __atomic_load_n(&c->field_60.m_value, __ATOMIC_SEQ_CST);
    RECON_ASSERTF(n > 0, "numInFlight > 0", CUTSCENE_CAPTURE_FILE, "RetireFrameCapture", 363,
                  "Invalid number of output captured frames in flight: %d!", n);
    __atomic_sub_fetch(&c->field_60.m_value, 1, __ATOMIC_SEQ_CST);
    if (!c->sub_075ac40()) {
        c->BeginPass();
        c->sub_075a5c0();
    }
}

// @func 0x0075b300
void sub_075b300(Unk_CutsceneCapture* c)
{
    if (!c->m_passes) return;
    char*& list = at<char*>(g_1520560, 24);
    if (list) {
        char buf[256];
        strncpy(buf, list, sizeof(buf));
        buf[255] = 0;
        for (char* name = buf; name;) {
            char* next = strchr(name, ',');
            if (next) *next++ = 0;
            c->sub_075a300(StringToStringId(name, true), true);
            name = next;
        }
        list = nullptr;
    }
    U64& pair = at<U64>(g_1520560, 32);
    if ((U32)pair) {
        sub_0754e60((U32)pair, pair >> 32);
        pair = 0xffffffff00000000ULL;
    }
}


// @func 0x0075b5d0
void sub_075b5d0(Unk_CaptureSaveJob* j, Unk_ExrImage* image, const U8* pass)
{
    U32 s = j->field_420 ? scale() : 1;
    if (source(pass) < 8) {
        Unk_ExrChannelDesc channels[] = {
            {"R", 1, {1}}, {"G", 1, {1}}, {"B", 1, {1}}
        };
        InitializeExrImage(image, channels, 3, at<U32>(&g_179f820, 8) * s, at<U32>(&g_179f820, 12) * s);
    } else {
        RECON_ASSERTF(false, nullptr, CUTSCENE_CAPTURE_FILE, "InitializeExrImage", 717,
                      "Unknown cutscene pass source!");
    }
}

// @func 0x0075b440
void sub_075b440(Unk_CaptureSaveJob* j, CaptureFrame* f)
{
    j->field_00 = (U64)f;
    if (f) {
        at<const U8*>(j, 0x410) = f->pass;
        Unk_AllocContext ctx;
        ctx.field_00 = 8;
        auto* image = (Unk_ExrImage*)sub_0c81190(0x38, &ctx);
        sub_0baf650(image, &ctx);
        j->field_408 = (U64)image;
        j->field_420 = g_1520560[4];
        strcpy((char*)j->pad_08, ((CaptureFrame*)j->field_00)->path);
        sub_075b5d0(j, image, at<const U8*>(j, 0x410));
    }
    j->field_421 = j->field_00 || (j->field_420 && pixel() <= sampleCount());
}

// @func 0x0075b910
void sub_075b910(Unk_CaptureSaveJob*, Unk_ExrImage* image, const U8* pass, void*, U8* pixels)
{
    if (source(pass) <= 7) {
        sub_0bb0f30(image, "R", pixels, 6, 8, 0);
        sub_0bb0f30(image, "G", pixels + 2, 6, 8, 0);
        sub_0bb0f30(image, "B", pixels + 4, 6, 8, 0);
    } else {
        RECON_ASSERTF(false, nullptr, CUTSCENE_CAPTURE_FILE, "SupplyExrSurfaces", 842,
                      "Unknown cutscene pass source!");
    }
}
static void* surface(void* target) { return *at<void**>(target, 0x20); }
static U8* data(void* rt) { return (U8*)((U64)sub_0df7a60(rt) << 8); }

// @func 0x0075b6b0
void CutsceneCaptureRenderSaveScreenshotBufferToDisk(uint64_t arg)
{
    auto* w = (CaptureWork*)arg;
    auto* image = (Unk_ExrImage*)w->job->field_408;
    const U8* pass = at<const U8*>(w->job, 0x410);
    sub_0c6a740(w->ready);
    void* rt = surface(w->target);
    U32 width = at<U16>(rt, 0x3c), height = at<U16>(rt, 0x3e);
    RECON_ASSERTF(at<U64>(image, 0x28) == width && at<U64>(image, 0x30) == height,
                  "pExrImage->GetWidth() == rt.getWidth() && pExrImage->GetHeight() == rt.getHeight()",
                  CUTSCENE_CAPTURE_FILE, "SaveScreenshotBufferToDisk", 476,
                  "Source render surface's dimensions do not match target EXR image's! Source: %dx%d, EXR: %dx%d!",
                  width, height, image->field_28, image->field_30);
    U8* pixels = data(rt);
    bool writeExr = true;
    if (g_181a770[0xe2]) {
        Unk_ScreenShotBuffer buffer;
        sub_0ba2680(&buffer, pixels, 3, width, height, 0);
        writeExr = sub_0ba6df0(w->path, nullptr, &buffer, 0, 0, {buffer.m_width, buffer.m_height}, 5) != 0;
        if (writeExr) g_181a770[0xe2] = 0;
    }
    if (writeExr) {
        sub_075b910(w->job, image, pass, rt, pixels);
        char file[1024];
        snprintf(file, 1023, "%s.exr", w->path);
        sub_0bb0f80(image, file);
    }
    selectCaptureHeap();
    if (auto* p = (Unk_ExrImage*)w->job->field_408) {
        sub_0baf670(p);
        sub_0c81050(p);
    }
    w->job->field_408 = 0;
    selectCaptureHeap();
    sub_0c81050(w);
    sub_075b1e0(&g_163a6e0);
}
static void queueCapture(void (*fn)(uint64_t), void* arg, Unk_JobHandle* done, Unk_JobHandle* ready, U64 value)
{
    Unk_JobDesc desc = {};
    desc.field_00 = fn;
    desc.field_08 = (U64)arg;
    desc.field_10[0] = (U64)done;
    desc.field_10[1] = (U64)ready;
    desc.field_10[3] = value;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, nullptr, "", 0, "", 3, 0x3f);
}

// @func 0x0075ba20
void sub_075ba20(Unk_CaptureSaveJob* j, Unk_GfxContext* gfx)
{
    auto* ready = sub_0c6a5e0("", 0, "", 1);
    sub_0b30900(gfx, ready, 0, 1);
    j->m_pJob = sub_0c6a5e0("", 0, "", 1);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    CaptureWork* work = (CaptureWork*)sub_0c81190(sizeof(CaptureWork), &ctx);
    work->job = j;
    work->ready = ready;
    work->target = g_17a1290 + (j->field_420 ? 3 : 164) * 0x58;
    work->path = (char*)j->pad_08;
    queueCapture(CutsceneCaptureRenderSaveScreenshotBufferToDisk, work, j->m_pJob, ready, 0);
    j->field_421 = 0;
}

// @func 0x0075bb60
void sub_075bb60(Unk_CaptureSaveJob* j, Unk_GfxContext* gfx, const Unk_RenderCamera* cam, U32 stage)
{
    const U8*& pass = at<const U8*>(j, 0x410);
    if (!pass) return;
    U32 requested = *(const U32*)(pass + 0x18);
    if ((requested <= 3 ? requested : 3) != stage) return;
    sub_0b2fd60(gfx);
    U8* targets = g_17a1290;
    sub_0abd6e0(targets, gfx, 122, 0, 0, false);
    void* textures[2] = {};
    switch (source(pass)) {
    case 0:
        textures[0] = at<void*>(targets, 0x168);
        break;
    case 1:
        sub_0b309c0(gfx, at<void**>(targets, 0x7a00) + sub_0b3a620(), 0, 0);
        textures[0] = sub_0b3dab0(sub_0b3aa60());
        break;
    case 2: case 3: case 4: case 5: case 6: case 7:
        textures[0] = at<void*>(targets, 0x168);
        textures[1] = at<void*>(targets, 0x3f70);
        break;
    default:
        textures[0] = g_1a39230;
    }
    SetPsTextures(gfx, 0, source(pass) == 2 ? 2 : 1, textures);
    sub_0b4b920(gfx, at<void*>(&g_179fb98, 0x1a0), 0);
    sub_0b4b980(gfx, at<void*>(&g_179fb98, 0x108));
    sub_0b4b840(gfx, at<void*>(&g_179fb98, 0x168), nullptr, nullptr, 255);
    sub_0b90ea0(g_1a79368, gfx, source(pass) == 2 ? 184 : 0, 0, 0, 1, 1, 0, 0);
    for (U32 i = 0; i < at<U32>(targets, 0x6e70); ++i) {
        if (void* target = at<void*>(targets, 0x6e78 + 8*i))
            sub_0b309c0(gfx, at<void*>(target, 0x20), i, 0);
    }
    if (!j->field_420) {
        sub_075ba20(j, gfx);
    } else if (pixel() < sampleCount()) {
        MergeToHiresBuffer(gfx, cam, at<void*>(targets, 0x3868), true);
        ++pixel();
    } else {
        sub_075ba20(j, gfx);
        pixel() = ~0u;
    }
}


// @func 0x0075c020
void sub_075c020(Unk_CaptureSavePng* png)
{
    if (g_163a760.field_421) return;
    auto* frame = (Unk_NdFrameState*)g_1524a70.field_18;
    if (png->field_01) {
        auto* job = (Unk_JobHandle*)png->field_08;
        if (__atomic_load_n(&job->field_20, __ATOMIC_SEQ_CST)) {
            I32& elapsed = at<I32>(png, 0x30);
            I32& count = at<I32>(png, 0x34);
            elapsed += (I32)(at<float>(frame, 0x138) * 300);
            if (elapsed >= 91) {
                count = (count + 1) % 4;
                elapsed = 0;
            }
            char dots[4], line[32];
            if (count > 0) memset(dots, '.', count);
            dots[count] = 0;
            snprintf(line, sizeof(line), "%s%s", png->m_text, dots);
        } else {
            sub_0c6a740(job);
            png->field_08 = 0;
            g_181a770[0x6df] = 1;
            png->field_01 = false;
        }
        return;
    }
    if (!g_181a770[0xde] && !g_181a770[0xdf]) return;
    scale() = 2 + 2 * g_181a770[0xdf];
    if (pixel() == ~0u) {
        pixel() = 0;
        memset(g_181a770 + 0x498, 0, 512);
        at<I32>(&g_1a7b960, 0x14) = at<I32>(g_181a770, 0x100);
        frame->sub_09b3f50(true);
        png->field_00 = true;
    } else if (pixel() < sampleCount()) {
        if (!pixel()) pixel() = 1;
    } else {
        png->field_00 = false;
        png->field_02 = true;
        g_181a770[0xdf] = g_181a770[0xde] = 0;
        pixel() = ~0u;
        frame->sub_09b3f50(false);
    }
}

// @func 0x0075c290
void HighResImageCaptureSaveHighResScreenshotBufferToDisk(uint64_t)
{
    void* rt = surface(g_17a1290 + (scale() == 4 ? 0 : 2) * 0x58);
    U8* pixels = data(rt);
    Unk_ScreenShotSize size = {at<U16>(rt, 0x3c), at<U16>(rt, 0x3e)};
    char dir[1024], name[1024];
    snprintf(dir, 1023, "%s/screenshot", (char*)g_1524a70.field_00 + 0x918);
    time_t now;
    time(&now);
    tm* t = gmtime(&now);
    // The original passes the game path before the six date/time arguments
    // even though the recovered format string contains only six conversions.
    const char* format = "highres_%04d%02d%02d_%02d%02d%02d";
    snprintf(name, 1023, format, (I32)((U64)g_1524a70.field_00 + 0x918),
             1900 + t->tm_year, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
    Unk_ScreenShotBuffer buffer;
    sub_0ba2680(&buffer, pixels, 2, size.m_w, size.m_h, 0);
    I32& type = at<I32>(&g_1a7b960, 0x14);
    if (sub_0ba6df0(dir, name, &buffer, 0, 0, size, type) < 0) {
        switch (type) {
        case 0: g_1a7b960.DumpFrameBmp(dir, name, &buffer, 0, 0, size); break;
        case 2: g_1a7b960.sub_0ba6dd0(dir, name, &buffer, 0, 0, size); break;
        case 3: g_1a7b960.DumpFrameJpeg(dir, name, &buffer, 0, 0, size); break;
        }
    }
}

// @func 0x0075c490
void sub_075c490(Unk_CaptureSavePng* png, Unk_GfxContext* gfx)
{
    png->field_01 = true;
    png->field_02 = false;
    g_181a770[0x6df] = 0;
    png->field_08 = (U64)sub_0c6a5e0("", 0, "", 2);
    sub_0b30900(gfx, (void*)png->field_08, 2, 1);
    auto* job = (Unk_JobHandle*)png->field_08;
    queueCapture(HighResImageCaptureSaveHighResScreenshotBufferToDisk, png, job, job, 1);
}

// @func 0x0075c570
void sub_075c570()
{
    new (&g_163a6e0) Unk_CutsceneCapture();
    new (&g_163a760) Unk_CaptureSaveJob();
    new (&g_163ab88) Unk_CaptureSavePng();
    sub_0002570(&g_163abc0, "CutsceneCaptureRenderSaveScreenshotBufferToDisk",
                CutsceneCaptureRenderSaveScreenshotBufferToDisk);
    sub_0002570(&g_163abd8, "HighResImageCaptureSaveHighResScreenshotBufferToDisk",
                HighResImageCaptureSaveHighResScreenshotBufferToDisk);
}
