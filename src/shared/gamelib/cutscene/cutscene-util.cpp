// shared/src/gamelib/cutscene/cutscene-util.cpp (TU 748, 0x754f00..0x755664, 18 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Cutscene utilities: the cutscene playback clock (frame / clip bookkeeping, Update) and
// finders that walk the process tree for cutscene processes.
//
// Remaining clock and bootstrap functions reconstructed by pending8.
//
// Names with image evidence: Update (assert function name), m_frame, lastFrame, m_clip,
// m_lastClip (assert text).  Other names are placeholders.
#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // Process, g_1769bb0, sub_0a7a750

#define CUTSCENE_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/cutscene-util.cpp"

void* LookupPointerOrDefault(uint32_t id, void* def);   // 0xbc4cb0
struct Unk_DcMap;
uint64_t sub_0bc4820(const Unk_DcMap* pTable, uint32_t id);   // 0xbc4820 (unk/gl-846.h)
uint32_t sub_095a2f0(Process* p);
Process* sub_0755730(Process* p);            // cutscene process cast [I]
Process* sub_0959d90(Process* p);
Process* sub_0755d30(Process* p) __asm__("_ZN20NdCutsceneController11sub_0755d30Ev");               // nd-cutscene-controller.cpp

// Cutscene playback clock.  Frames are floats; clips are groups of m_framesPerClip
// frames. [V]
struct Unk_CutsceneClock
{
    bool Update(bool loop);
    bool SetFrame(float frame, bool loop);
    bool Advance(float delta, bool loop);
    bool Seek(float frame);

    uint32_t m_numFrames;       // +0x00
    uint32_t m_framesPerClip;   // +0x04
    float    m_frameRate;       // +0x08 [I]
    float    m_mayaFrame;
    float    m_frame;           // +0x10
    float    m_prevFrame;       // +0x14 negative: none
    float    m_delta;           // +0x18 seconds [I]
    uint8_t  pad_1c[0x4c];
    float    m_overflow;        // +0x68 frames past either end when not looping [I]
    uint32_t m_frameIndex;      // +0x6c
    uint32_t m_nextFrameIndex;  // +0x70
    float    m_frameFrac;       // +0x74
    uint32_t m_clip;            // +0x78
    uint32_t m_prevClip;        // +0x7c
    float    m_clipFrac;        // +0x80
    uint32_t m_lastClip;        // +0x84
    bool     m_clipChanged;     // +0x88
    bool     m_wrapped;         // +0x89
    uint8_t  pad_8a[2];
    float    m_lastClipScale;   // +0x8c
};

// @func 0x00755030
// Name: Update [string-evidence: assert function name, expressions 'm_frame <= lastFrame'
// (0x8b) and 'm_clip <= m_lastClip' (0xac)].  Wraps (loop) or clamps the frame, derives
// clip and frame indices; false when the frame was clamped.
bool Unk_CutsceneClock::Update(bool loop)
{
    // The clock truncates through a signed 64-bit register, then uses its
    // low 32 bits. In particular a non-finite frame has index zero.
    const auto frameIndex = [](float value) {
        return static_cast<uint32_t>(_mm_cvttss_si64(_mm_set_ss(value)));
    };
    m_wrapped = false;
    float lastFrame = (float)m_numFrames + -1.0f;
    float frame = m_frame;
    bool inRange;
    if (frame >= lastFrame) {
        frame -= lastFrame;
        if (loop) {
            m_frame = frame;
            m_wrapped = true;
            inRange = true;
        } else {
            m_overflow = frame;
            m_frame = lastFrame;
            inRange = false;
            frame = lastFrame;
        }
    } else {
        inRange = true;
        if (frame < 0.0f) {
            if (loop) {
                frame += lastFrame;
                m_frame = frame;
                m_wrapped = true;
            } else {
                m_overflow = frame;
                m_frame = 0.0f;
                frame = 0.0f;
                inRange = false;
            }
        }
    }
    RECON_ASSERT(frame <= lastFrame, "m_frame <= lastFrame", CUTSCENE_UTIL_FILE, "Update", 0x8b);

    float prev = m_prevFrame;
    uint32_t prevClip;
    if (prev >= 0.0f) {
        prevClip = frameIndex(prev / (float)m_framesPerClip);
    } else {
        prevClip = 0;
        m_clipChanged = true;
    }
    m_prevClip = prevClip;

    float cur = m_frame;
    if (cur >= 0.0f) {
        float clipPos = cur / (float)m_framesPerClip;
        uint32_t clip = frameIndex(clipPos);
        m_clip = clip;
        m_clipFrac = clipPos - (float)clip;
        if (prev >= 0.0f)
            m_clipChanged = clip != prevClip;
        RECON_ASSERT(m_clip <= m_lastClip, "m_clip <= m_lastClip", CUTSCENE_UTIL_FILE, "Update", 0xac);
    } else {
        m_clip = 0;
        m_clipFrac = 0.0f;
        m_clipChanged = true;
    }
    if (m_clip == m_lastClip)
        m_clipFrac *= m_lastClipScale;
    float frac = m_clipFrac;
    frac = frac > 0.0f ? frac : 0.0f;
    frac = frac < 1.0f ? frac : 1.0f;
    m_clipFrac = frac;

    float f = m_frame;
    uint32_t index = frameIndex(f);
    m_frameIndex = index;
    float next = (float)(index + 1);
    m_nextFrameIndex = frameIndex((float)index < lastFrame ? next : lastFrame);
    const __m128 curFrame = _mm_set_ss(f);
    const __m128 whole = _mm_round_ss(curFrame, curFrame,
                                      _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC);
    m_frameFrac = f - _mm_cvtss_f32(whole);
    return inRange;
}

// @func 0x00755000
// Caller sub_09577a0.
bool Unk_CutsceneClock::SetFrame(float frame, bool loop)
{
    m_prevFrame = m_frame;
    m_frame = frame;
    m_delta = (frame - m_prevFrame) / m_frameRate;
    return Update(loop);
}

// @func 0x00755280
bool Unk_CutsceneClock::Advance(float delta, bool loop)
{
    m_prevFrame = m_frame;
    m_frame += delta;
    m_delta = delta / m_frameRate;
    return Update(loop);
}

// @func 0x007552b0
// Jumps to a frame without a previous frame.  Callers sub_075ca00 (CutsceneTimeline::
// SetFrame), sub_0956d60, sub_0957df0.
bool Unk_CutsceneClock::Seek(float frame)
{
    m_frame = frame;
    m_prevFrame = -1.0f;
    m_delta = 0.0f;
    return Update(false);
}

// @func 0x00755370
// Entry `id` of the script table 0x4c65996e, NULL without the table.  Callers
// sub_0754e60, sub_0755860, LoadActor.
void* sub_0755370(uint32_t id)
{
    void* pResult = NULL;
    void* pTable = LookupPointerOrDefault(0x4c65996e, NULL);
    if (pTable)
        pResult = (void*)sub_0bc4820((const Unk_DcMap*)pTable, id);
    return pResult;
}

// Search state for the process-tree walks below.
struct Unk_FindById
{
    uint32_t m_id;
    uint32_t pad_04;
    Process* m_pResult;
};

// @func 0x007553f0
// Walk callback: type 0x95bcdcbe with id +0x3bc.  Returns false to stop.
static bool sub_07553f0(Process* p, void* pData)
{
    Unk_FindById* pFind = (Unk_FindById*)pData;
    if (p->field_30 == 0x95bcdcbe && *(const uint32_t*)((const U8*)p + 0x3bc) == pFind->m_id) {
        pFind->m_pResult = p;
        return false;
    }
    return true;
}

// @func 0x007553b0
// Callers sub_0756060, HandleEventAnimate, sub_07717b0, sub_095b0f0.
Process* sub_07553b0(uint32_t id)
{
    Unk_FindById find;
    find.m_id = id;
    find.m_pResult = NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_07553f0, &find);
    return find.m_pResult;
}

// @func 0x00755450
// Walk callback: type 0xfd8964a1 whose sub_095a2f0 id matches.
static bool sub_0755450(Process* p, void* pData)
{
    Unk_FindById* pFind = (Unk_FindById*)pData;
    bool keepGoing = true;
    if (p->field_30 == 0xfd8964a1 && sub_095a2f0(p) == pFind->m_id) {
        keepGoing = false;
        pFind->m_pResult = p;
    }
    return keepGoing;
}

// @func 0x00755410
Process* sub_0755410(uint32_t id)
{
    Unk_FindById find;
    find.m_id = id;
    find.m_pResult = NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_0755450, &find);
    return find.m_pResult;
}

struct Unk_FindActive
{
    bool     m_requireFlag;   // +0x00 only cutscenes with +0x40c set
    uint8_t  pad_01[7];
    Process* m_pResult;       // +0x08
};

// @func 0x007554d0
// Walk callback: a cutscene process in state 2 (+0x3b8) [I: playing].
static bool sub_07554d0(Process* p, void* pData)
{
    Unk_FindActive* pFind = (Unk_FindActive*)pData;
    Process* pCutscene = sub_0755730(p);
    if (pCutscene && *(const uint32_t*)((const U8*)pCutscene + 0x3b8) == 2 &&
        (*((const U8*)pCutscene + 0x40c) || !pFind->m_requireFlag)) {
        pFind->m_pResult = pCutscene;
        return false;
    }
    return true;
}

// @func 0x00755490
// The playing cutscene.  Callers $script::cutscene-get-active and related (9).
Process* sub_0755490(bool requireFlag)
{
    Unk_FindActive find;
    find.m_requireFlag = requireFlag;
    find.m_pResult = NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_07554d0, &find);
    return find.m_pResult;
}

// @func 0x00755550
static bool sub_0755550(Process* p, void* pData)
{
    Process* q = sub_0959d90(p);
    if (q) {
        *(Process**)pData = q;
        return false;
    }
    return true;
}

// @func 0x00755510
Process* sub_0755510()
{
    Process* pResult = NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_0755550, &pResult);
    return pResult;
}

// @func 0x00755580
// Controller of the playing cutscene with +0x40c set, else NULL.  Callers
// DisableGameFrame, sub_0c11ac0.
void* sub_0755580()
{
    Unk_FindActive find;
    find.m_requireFlag = true;
    find.m_pResult = NULL;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_07554d0, &find);
    if (!find.m_pResult)
        return NULL;
    void* pController = sub_0755d30(find.m_pResult);
    if (pController && *((const U8*)find.m_pResult + 0x40c))
        return pController;
    return NULL;
}

#include "unk/gl-748.h"


// @func 0x00754f00
void sub_0754f00(U8* settings)
{
    settings[0] = settings[1] = 1;
    __builtin_memset(settings + 2, 0, 4);
    *(U32*)(settings + 8) = 0;
    *(const char**)(settings + 0x10) = "cutscene-captures";
    *(U64*)(settings + 0x18) = 0;
    *(U32*)(settings + 0x20) = 0;
    __builtin_memset(settings + 0x24, 0xff, 12);
}

// @func 0x00754f40
void sub_0754f40(Unk_CutsceneClock* c, const uint8_t* data)
{
    c->m_numFrames = *(const U32*)(data + 0x20);
    c->m_framesPerClip = *(const U32*)(data + 0x28);
    c->m_frameRate = *(const float*)(data + 0x2c);
    c->m_mayaFrame = float(*(const U32*)(data + 0x30));
    c->m_frame = c->m_prevFrame = 0.f;
    c->m_lastClip = c->m_numFrames / c->m_framesPerClip;
    c->m_clipChanged = c->m_wrapped = false;
    __builtin_memset(&c->m_overflow, 0, 0x1c);
    U32 span = c->m_numFrames - 1 - c->m_lastClip * c->m_framesPerClip;
    c->m_lastClipScale = span ? float(c->m_framesPerClip) / float(span) : 0.f;

    InitClock((U8*)c + 0x20, true);
    *(const char**)((U8*)c + 0x58) = "Cutscene Clock";
}

// @func 0x007552d0
void sub_07552d0(Unk_CutsceneClock* c, bool paused)
{
    U8* clock = (U8*)c + 0x20;
    float delta = paused ? 0.f : c->m_delta;
    *(I32*)(clock + 0x2c) = *(I32*)(clock + 0x10);
    *(I32*)(clock + 0x10) = I32(c->m_frame / c->m_frameRate * 300.f);
    *(float*)(clock + 0x18) = delta;
    *(I32*)(clock + 0x1c) = I32(delta * 300.f);
}

// @func 0x007555e0
void sub_07555e0()
{
    alignas(32) U8 controller[0x440], loader[0x100], scene[0x160], actor[0x400];
    InitController(controller);
    InitLoader(loader);
    InitCutscene(scene);
    InitActor(actor);
    sub_07598e0();
    DestroyDrawable(actor);
    DestroyProcess(scene);
    DestroyProcess(loader);
    DestroyGameObject(controller);
}
