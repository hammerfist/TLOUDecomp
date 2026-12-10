// shared/src/gamelib/render/gui/movie-player.cpp (TU 855, 0x83cec0..0x840f4b, 37 functions).
// Reconstructed by o55-gmov-1 (partial: see "Not reconstructed" below).  Path from the assert
// file string (unique to this TU).
//
// Playback side of the movie player g_164b790 (class Unk_MoviePlayer, unk/movie.h): a decode
// thread (sub_083cf50) streams the movie file into a buffer (UpdateFileStreaming, 0x83cff0)
// and decodes frames into 30 decoded-frame slots handed out through a free list
// (AllocateDecodedFrame); the renderer collects the frame to display through ReadStart (vtable
// slot +0x30, called through g_1520720 by movie-rendering.cpp).  Mutex 'MovieBuff' and one
// condition variable guard the frame slots.  The image's many discarded rdtsc instructions
// (inlined profiling markers) are kept as __rdtsc() statements.
//
// Names with image evidence: MovieEmptyJob (job-name record), AllocateDecodedFrame, ReadStart,
// Start (assert function names); the [N] members of unk/movie.h (assert expressions).
//
// Not reconstructed (claims released, see the agent report): sub_083d1a0 (decode step, 1990 B),
// sub_083e3f0, sub_083ea40, sub_083ec90 (1762 B), DoStart (0x83f380, 1451 B), sub_083fa80,
// sub_083fc90 (vtable +0x28, 3433 B).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/movie.h"
#include "unk/startup.h"         // g_1524a70, Unk_JobDesc, sub_0c6ad30, InitializeThreadAllocStack
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/memory.h"          // sub_0c823f0
#include "unk/corelib-memory.h"  // Unk_MemoryLinearizer, sub_0c7d280, Deactivate, FreeThreadAllocStack, sub_0c81070
#include "unk/ndlib-io.h"        // Unk_FileSystem, g_1520720, Unk_StreamingState, sub_0bc8410, sub_0bc8880
#include "unk/ndlib-util.h"      // sub_09b1f00, sub_09b1e60
#include "unk/process.h"         // Unk_1524a70_18 (Clock)
#include "unk/sfx-process.h"     // g_1622210, sub_0718fb0, sub_0723b60
#include "unk/sce-videodec.h"
#include "../../../corelib/job/job-system.h"   // sub_0c6a530

#define MP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/gui/movie-player.cpp"

static_assert(sizeof(Unk_MovieEntry) == 0x300, "Unk_MovieEntry size");
static_assert(sizeof(Unk_MovieDecodedFrame) == 0x88, "Unk_MovieDecodedFrame size");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_numMovies) == 0xd210, "m_numMovies");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_fh) == 0x2a428, "m_fh");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_thread) == 0x2a6e0, "m_thread");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_state) == 0x2a7a0, "m_state");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_frames) == 0x2a7f0, "m_frames");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_decodedFrameFreeList) == 0x2b7e0, "free list");
static_assert(__builtin_offsetof(Unk_MoviePlayer, m_2b898) == 0x2b898, "m_2b898");

static inline Unk_FileSystem *MovieFs()
{
    return g_1524a70.field_28;
}

static inline Unk_NdMessageManager *MovieMessageMgr()   // g_1524a70 +0x78 [V 0x83e71c]
{
    return *(Unk_NdMessageManager **)((char *)&g_1524a70 + 0x78);
}

// @func 0x0083cec0
// Job that re-queues itself every millisecond while the movie player (g_1520720) is busy.
void MovieEmptyJob(uint64_t arg)
{
    if (g_1520720->vtbl->slot_38(g_1520720)) {
        sub_0c823f0(1);   // Thread::SleepMs
        Unk_JobDesc desc;
        desc.field_00 = MovieEmptyJob;
        desc.field_08 = arg;
        desc.field_10[0] = 0;
        desc.field_10[1] = 0;
        desc.field_10[2] = 0;
        desc.field_10[3] = 0;
        desc.field_10[4] = 0;
        desc.field_38 = 0;
        sub_0c6ad30(&desc, 1, NULL, "", 0, "", 7, *(const uint32_t *)arg);
    }
}

// @func 0x0083cf50
// Decode thread: streams and decodes while the state is 3 or 5, until playback stops.
void *Unk_MoviePlayer::sub_083cf50(void *arg)
{
    Unk_MoviePlayer *self = (Unk_MoviePlayer *)arg;
    InitializeThreadAllocStack();
    while (self->m_state != kState_StoppingPlayback && !self->m_quit) {
        if (self->m_state == 3 || self->m_state == 5) {
            self->sub_083cff0();
            self->sub_083d1a0();
        } else {
            sub_0c823f0(1);
        }
    }
    self->sub_083d970();
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0083cff0
// UpdateFileStreaming (assert function name): collect the finished read, then issue the next
// 512 KB read while the buffer has room, sliding the buffer down by 512 KB when consumed.
void Unk_MoviePlayer::sub_083cff0()
{
    if (m_readOp != 0) {
        int64_t count;
        if (MovieFs()->sub_0a495b0(m_readOp, NULL, &count)) {
            if (count != 0) {
                memcpy(m_pStreamBuf + m_streamWrite, m_pReadBuf, count);
                m_fileOffset += (uint32_t)count;
                m_streamWrite += (uint32_t)count;
                m_debugStreamCount--;
            } else {
                RECON_ASSERT(m_debugStreamCount <= 10, "m_debugStreamCount <= 10", MP_FILE, "UpdateFileStreaming",
                             0x533);
            }
            MovieFs()->ReleaseOp(m_readOp);
            m_readOp = 0;
            __rdtsc();
        }
    }
    if ((uint64_t)m_fileOffset < m_fileSize && m_readOp == 0) {
        if (m_streamRead > 0x80000) {
            memmove(m_pStreamBuf, m_pStreamBuf + 0x80000, m_streamWrite - 0x80000);
            m_streamWrite -= 0x80000;
            m_streamRead -= 0x80000;
            m_streamDiscarded += 0x80000;
            __rdtsc();
        }
        if (m_streamWrite <= 0x1f7ffff) {
            MovieFs()->PreadAsync(m_fh, m_pReadBuf, m_fileOffset, 0x80000, &m_readOp, 0, 2);
            m_debugStreamCount++;
            __rdtsc();
        }
    }
}

// @func 0x0083d970
void Unk_MoviePlayer::sub_083d970()
{
    Lock(&m_bufMutex, 0xffffffff);
    Broadcast(&m_bufCv, &m_bufMutex);
    Unlock(&m_bufMutex);
}

// @func 0x0083d9b0
Unk_MoviePlayer::Unk_MoviePlayer()
{
    m_2a670 = 0;
    m_2a678 = false;
    m_pEntry = NULL;
    m_fileSize = 0;
    m_2a688 = 0;
    m_2a690 = 0;
    m_2a6a0 = NULL;
    m_2a6a8 = 0;
    m_pReadBuf = NULL;
    m_streamDiscarded = 0;
    m_pStreamBuf = NULL;
    m_streamWrite = 0;
    m_streamRead = 0;
    m_debugStreamCount = 0;

    // Inlined Thread / Mutex / ConditionVariable constructors (corelib headers).
    RECON_ASSERT(((uintptr_t)&m_thread & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/thread.h", "Thread", 0x88);
    memset(&m_thread, 0, sizeof(m_thread));
    RECON_ASSERT(((uintptr_t)&m_mutex6f0 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(&m_mutex6f0, 0, sizeof(m_mutex6f0));
    RECON_ASSERT(((uintptr_t)&m_mutex710 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(&m_mutex710, 0, sizeof(m_mutex710));
    RECON_ASSERT(((uintptr_t)&m_bufMutex & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(&m_bufMutex, 0, sizeof(m_bufMutex));
    RECON_ASSERT(((uintptr_t)&m_bufCv & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/condition-variable.h", "ConditionVariable", 0x31);
    memset(&m_bufCv, 0, sizeof(m_bufCv));
    m_2a770 = false;

    m_fileOffset = 0;
    m_2a778 = 0;
    m_2a77c = 0;
    m_numDecoded = 0;
    m_display = 0;
    m_target = 0;
    m_2a78c = -1.0f;
    m_2a790 = -1.0f;
    m_cueFrame = 0;
    m_prevCueFrame = 0;
    m_2a79c = false;
    m_state = 0;
    m_2a7b1 = false;
    m_quit = false;
    m_locator.m_pos = _mm_setzero_ps();
    m_locator.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_decodedFrameFreeList.m_pData = NULL;
    m_decodedFrameFreeList.m_capacity = 0;
    m_2b800 = 0;
    m_2b890 = 0;
    m_2b898 = NULL;
    m_2a440 = 0;
    m_readOp = 0;
    m_openMovieOp = 0;
    // The 30 frame slots and the free list's head/tail/count are cleared by one memset
    // of 0xffc bytes in the image. [V 0x83dc81]
    memset(m_frames, 0, 0xffc);
    memset(m_2b808, 0, sizeof(m_2b808));

    Unk_MutexDesc desc;
    desc.field_00 = 0;
    sub_0c81730(&desc, NULL);
    CreateMutex(&desc, &m_mutex6f0);
    desc.field_00 = 0;
    sub_0c81730(&desc, NULL);
    CreateMutex(&desc, &m_mutex710);
    desc.field_00 = 1;
    sub_0c81730(&desc, "MovieBuff");
    CreateMutex(&desc, &m_bufMutex);
    Unk_CondVarDesc cvDesc;
    sub_0c81bc0(&cvDesc, NULL);
    CreateConditionVariable(&cvDesc, &m_bufCv);
}

// @func 0x0083dd40
Unk_MoviePlayer::~Unk_MoviePlayer()
{
    sub_083c910();
    DestroyMutex(&m_mutex6f0);
    DestroyMutex(&m_mutex710);
    DestroyMutex(&m_bufMutex);
    DestroyConditionVariable(&m_bufCv);
    m_decodedFrameFreeList.m_count = 0;
    m_decodedFrameFreeList.m_tail = 0;
    m_decodedFrameFreeList.m_head = 0;
}

// @func 0x0083ddc0
// Take a free decoded-frame slot, waiting while fewer than 2 (4 when the game interface's
// +0x2f64 is set) remain.  Returns 0, or -1 when playback stops while waiting.
int Unk_MoviePlayer::AllocateDecodedFrame(Unk_MovieDecodedFrame **ppOutDecodedFrame)
{
    RECON_ASSERT(ppOutDecodedFrame != NULL, "ppOutDecodedFrame != NULL", MP_FILE, "AllocateDecodedFrame", 0x21a);
    Lock(&m_bufMutex, 0xffffffff);
    const int32_t minFree = (*(const int32_t *)((const char *)g_1524a70.field_00 + 0x2f64) != 0) ? 4 : 2;
    if (m_decodedFrameFreeList.m_count <= minFree) {
        __rdtsc();
        while (m_decodedFrameFreeList.m_count <= minFree) {
            Wait(&m_bufCv, &m_bufMutex, 0xffffffff);
            if (m_state == kState_StoppingPlayback || m_quit) {
                Unlock(&m_bufMutex);
                return -1;
            }
        }
    }

    Unk_MovieFrameFreeList &list = m_decodedFrameFreeList;
    bool success = false;
    if (list.m_count > 0) {
        const int32_t idx = list.m_head;
        list.m_count--;
        list.m_head = idx + 1;
        if (list.m_head - list.m_capacity >= 0)
            list.m_head = list.m_head - list.m_capacity;
        *ppOutDecodedFrame = list.m_pData[idx];
        success = true;
    }
    RECON_ASSERT(success, "success", MP_FILE, "AllocateDecodedFrame", 0x232);
    RECON_ASSERT((*ppOutDecodedFrame)->m_attachedData == (uint64_t)-1,
                 "(*ppOutDecodedFrame)->m_pictureInfo.attachedData == -1", MP_FILE, "AllocateDecodedFrame", 0x233);
    RECON_ASSERT((*ppOutDecodedFrame)->m_isValid == 0, "(*ppOutDecodedFrame)->m_pictureInfo.isValid == false",
                 MP_FILE, "AllocateDecodedFrame", 0x234);
    (*ppOutDecodedFrame)->m_attachedData = (uint64_t)-1;
    (*ppOutDecodedFrame)->m_isValid = 0;
    __rdtsc();
    Unlock(&m_bufMutex);
    return 0;
}

// @func 0x0083dfd0
// Renderer side: hand out the decoded frame to display (catching up by up to three frames
// when the requested frame m_target is ahead) and recycle all older frames.
int Unk_MoviePlayer::ReadStart(Unk_MovieFrameOut *pOut, int32_t *pFrame)
{
    if (!(m_state == 5 && !m_requestPlayMovie) || m_display >= m_numDecoded) {
        memset(pOut, 0, sizeof(*pOut));
        *pFrame = -1;
        return 0;
    }
    if (g_1524a70.field_18->field_90.m_deltaTime != 0.0f && m_2a7c1 && m_display <= m_target)
        m_display++;
    if (m_target >= 2 && m_target > m_display) {
        __rdtsc();
        m_display++;
        if (m_target > m_display + 2) {
            __rdtsc();
            m_display++;
            if (m_target > m_display + 4) {
                __rdtsc();
                m_display++;
            }
        }
    }

    Lock(&m_bufMutex, 0xffffffff);
    Unk_MovieDecodedFrame *pDecodedFrame;
    int64_t frameToDisplay;
    for (;;) {
        frameToDisplay = m_display;
        pDecodedFrame = NULL;
        for (int i = 0; i < kNumDecodedFrames; i++) {
            if (m_frames[i].m_isValid != 0 && m_frames[i].m_attachedData == (uint64_t)frameToDisplay)
                pDecodedFrame = &m_frames[i];
        }
        if (pDecodedFrame)
            break;
        __rdtsc();
        Wait(&m_bufCv, &m_bufMutex, 10);
        if (m_state == kState_StoppingPlayback || m_stopRequested || (m_quit && m_display >= m_numDecoded)) {
            memset(pOut, 0, sizeof(*pOut));
            *pFrame = -1;
            Unlock(&m_bufMutex);
            return 0;
        }
    }

    RECON_ASSERT(sub_0c7d280()->field_30, "memoryLinearizer.IsActivated()", MP_FILE, "ReadStart", 0x290);
    RECON_ASSERT(pDecodedFrame->m_attachedData == (uint64_t)frameToDisplay,
                 "pDecodedFrame->m_pictureInfo.attachedData == frameToDisplay", MP_FILE, "ReadStart", 0x292);
    RECON_ASSERT(pDecodedFrame->m_isValid, "pDecodedFrame->m_pictureInfo.isValid", MP_FILE, "ReadStart", 0x293);
    pOut->m_pLuma = pDecodedFrame->m_pLuma;
    pOut->m_08 = pDecodedFrame->m_28;
    pOut->m_0c = pDecodedFrame->m_2c;
    pOut->m_10 = pDecodedFrame->m_30;
    *pFrame = (int32_t)pDecodedFrame->m_attachedData;

    for (int i = 0; i < kNumDecodedFrames; i++) {
        Unk_MovieDecodedFrame *pFrameSlot = &m_frames[i];
        if (pFrameSlot->m_isValid != 0 && pFrameSlot->m_attachedData < (uint64_t)frameToDisplay) {
            __rdtsc();
            pFrameSlot->m_isValid = 0;
            pFrameSlot->m_attachedData = (uint64_t)-1;
            Unk_MovieFrameFreeList &list = m_decodedFrameFreeList;
            RECON_ASSERT(list.m_count != list.m_capacity, "!m_decodedFrameFreeList.IsFull()", MP_FILE, "ReadStart",
                         0x2a7);
            if (list.m_count < list.m_capacity) {
                const int32_t tail = list.m_tail;
                list.m_count++;
                list.m_tail = (tail + 1 == list.m_capacity) ? 0 : tail + 1;
                list.m_pData[tail] = pFrameSlot;
            }
        }
    }
    __rdtsc();
    sub_09b1f00();
    Broadcast(&m_bufCv, &m_bufMutex);
    Unlock(&m_bufMutex);
    return 0;
}

// @func 0x0083e390
void Unk_MoviePlayer::sub_083e390(bool a, bool b)
{
    if (m_state != 0) {
        m_stopRequested = true;
        m_stopA = a;
        m_stopB = b;
    }
    sub_0c6a530(false);
    sub_083d970();
}

// @func 0x0083e560
// Audio setting from the movie's duck cues: muted when the cue with the largest
// start + length has a zero end volume.
void Unk_MoviePlayer::sub_083e560()
{
    bool muted = false;
    if (m_pEntry) {
        float value = 1.0f;
        int32_t best = -1;
        for (uint32_t i = 0; i < m_pEntry->m_numDucks; i++) {
            const int32_t end = m_pEntry->m_duckC[i] + m_pEntry->m_duckD[i];
            if (end > best) {
                value = m_pEntry->m_duckB[i];
                best = end;
            }
        }
        muted = (value == 0.0f);
    }
    if (m_flags & 0x40) {
        int32_t frames = 30;
        sub_0bc8880(0, 0x96, &frames, muted, 1.0f);
    } else {
        int32_t frames = 30;
        sub_0bc8410(0, 0x96, &frames, muted, 1.0f);
    }
    sub_0bccc20(true);
}

// @func 0x0083e640
// WaitForShutdownToComplete (assert function name).
void Unk_MoviePlayer::sub_083e640()
{
    if (*(const uint64_t *)((const char *)sub_09b1e60(m_startFrameNumber) + 0x9e0) == 0)
        return;

    if (m_stopSound) {
        __rdtsc();
        sub_0718fb0(&g_1622210, m_hSound, 1, 0, 0);
        m_hSound = 0;
    }
    sub_083e560();
    if (*(const uint32_t *)((const char *)&g_1622210 + 0x14a0) != 0x8a503fd5)
        sub_0723b60(&g_1622210, 0);
    sub_0735e00(2, 1.0f);
    if (m_stopA)
        (*(Unk_1524a70_90 **)((char *)&g_1524a70 + 0x90))->vf_18(2);
    sub_0af1550(&g_181dc20, 0, 0, 0, 0.0f);
    sub_0842020(MovieMessageMgr(), true);

    RECON_ASSERT(m_state == kState_StoppingPlayback, "m_state == kState_StoppingPlayback", MP_FILE,
                 "WaitForShutdownToComplete", 0x352);
    sub_083d970();
    if (sub_0c82090(&m_thread)) {
        Join(&m_thread);
        sub_0c82720(&m_thread);
        memset(&m_thread, 0, sizeof(m_thread));
    }
    sceVideodecDeleteDecoder(&m_2b808[0x40]);
    if (m_readOp != 0) {
        MovieFs()->sub_0a49590(m_readOp);
        MovieFs()->ReleaseOp(m_readOp);
        m_readOp = 0;
    }
    RECON_ASSERT(!m_openMovieOp, "!m_openMovieOp", MP_FILE, "WaitForShutdownToComplete", 0x371);
    MovieFs()->sub_0a48ab0(m_fh);
    m_fh = 0;
    sub_083e8f0();
    __rdtsc();
    m_stopRequested = false;
    m_stopA = false;
    m_stopB = false;
    m_state = 0;
}

// @func 0x0083e8f0
// DeactivateMemoryLinearizer (assert function name).
void Unk_MoviePlayer::sub_083e8f0()
{
    Unk_MemoryLinearizer *pLinearizer = sub_0c7d280();
    RECON_ASSERT(pLinearizer->field_30, "memoryLinearizer.IsActivated()", MP_FILE, "DeactivateMemoryLinearizer",
                 0x459);
    Deactivate(pLinearizer);
    m_decodedFrameFreeList.m_count = 0;
    m_decodedFrameFreeList.m_tail = 0;
    m_decodedFrameFreeList.m_head = 0;
}

// @func 0x0083e970
// Vtable +0x00: reset the catalogue, set up the memory linearizer, scan the movies.
void Unk_MoviePlayer::vf_00()
{
    m_subActive = false;
    m_numMovies = 0;
    m_numCamLocs = 0;
    m_numSubtitles = 0;
    m_numCacheChars = 0;
    m_numRainOverrides = 0;
    sub_0c80560(sub_0c7d280(), (Unk_TaggedHeap *)sub_0c7d210(), 0x10c00000, 0x100000, 0x100000, 0x53234cfb);
    m_requestPlayMovie = false;
    m_stopB = false;
    m_requestDcId = 0;
    m_requestA = false;
    m_requestB = false;
    m_stopRequested = false;
    m_stopA = false;
    memset(&m_thread, 0, sizeof(m_thread));
    m_2b878[0] = 1;
    m_2b878[1] = 2;
    m_2b878[2] = 4;
    m_2b878[3] = 8;
    m_2b878[4] = 0x10;
    m_2b878[5] = 0x20;
    ScanForMovies();
}

// @func 0x0083f930
void Unk_MoviePlayer::vf_08()
{
}

// @func 0x0083f940
// Vtable +0x20: cancel the open, finish the read, close the file, release the buffers.
void Unk_MoviePlayer::vf_20()
{
    if (m_openMovieOp != 0) {
        MovieFs()->sub_0a49580(m_openMovieOp);
        MovieFs()->sub_0a49590(m_openMovieOp);
        MovieFs()->ReleaseOp(m_openMovieOp);
        m_openMovieOp = 0;
    }
    if (m_readOp != 0) {
        MovieFs()->sub_0a49590(m_readOp);
        MovieFs()->ReleaseOp(m_readOp);
        m_readOp = 0;
    }
    if (m_fh != 0) {
        MovieFs()->sub_0a48ab0(m_fh);
        m_fh = 0;
    }
    sub_083e8f0();
    if (m_2b898) {
        sub_0c81070(m_2b898);
        m_2b898 = NULL;
        m_2b890 = 0;
    }
}

// @func 0x0083fbf0
// Count the consecutive decoded frames from m_numDecoded on; wake waiters if it advanced.
void Unk_MoviePlayer::sub_083fbf0()
{
    const int32_t start = m_numDecoded;
    for (int64_t i = 0; i < kNumDecodedFrames; i++) {
        if (m_frames[i].m_isValid != 0 && m_frames[i].m_attachedData == (uint64_t)(int64_t)m_numDecoded) {
            m_numDecoded++;
            __rdtsc();
            i = -1;
        }
    }
    if (m_numDecoded > start)
        sub_083d970();
}

// @func 0x00840a00
// Rain intensity of the current cue frame, interpolated between the bracketing overrides,
// written to g_1a94480.  The formatted debug line is never printed (as compiled).
void Unk_MoviePlayer::sub_0840a00()
{
    const Unk_MovieEntry *pEntry = m_pEntry;
    if (pEntry == NULL || pEntry->m_numRain == 0)
        return;

    const uint32_t n = pEntry->m_numRain;
    const Unk_MovieRainOverride *pCur = pEntry->m_pRain;
    const Unk_MovieRainOverride *pNext = NULL;
    if (n >= 2) {
        uint32_t i;
        for (i = 1; i < n; i++) {
            if (m_cueFrame < pEntry->m_pRain[i].m_frame)
                break;
        }
        if (i < n) {
            pCur = &pEntry->m_pRain[i - 1];
            pNext = &pEntry->m_pRain[i];
        } else {
            pCur = &pEntry->m_pRain[n - 1];
        }
    }

    char text[128];
    text[0] = 0;
    float value = pCur->m_value;
    if (pNext) {
        const float span = (float)pNext->m_frame - (float)pCur->m_frame;
        if (span > 0.0f) {
            const float t = ((float)m_cueFrame - (float)pCur->m_frame) / span;
            value = t * pNext->m_value + pCur->m_value * (1.0f - t);
            snprintf(text, sizeof(text), "rain intensity %.3f @ LERP between frames [ %d, %d ]\n", value,
                     pCur->m_frame, pNext->m_frame);
        }
    } else {
        snprintf(text, sizeof(text), "rain intensity %.3f @ frame %d\n", value, pCur->m_frame);
    }
    g_1a94480[0x548c] = 1;
    *(float *)&g_1a94480[0x5484] = value;
}

// @func 0x00840b40
// Cues of the current frame: the newest camera location, mixer snapshot and duck volume
// between the previous and the current cue frame.
void Unk_MoviePlayer::sub_0840b40()
{
    Unk_MovieEntry *pEntry = m_pEntry;
    if (pEntry == NULL)
        return;

    if (pEntry->m_numCamLocs != 0) {
        const Unk_MovieCamLoc *pLocs = pEntry->m_pCamLocs;
        for (uint32_t i = 0; i < pEntry->m_numCamLocs; i++) {
            const int32_t frame = pLocs[i].m_frame;
            if ((m_prevCueFrame == 0 || m_prevCueFrame < frame) && frame <= m_cueFrame) {
                m_locator.m_pos = _mm_loadu_ps(pLocs[i].m_pos);
                m_locator.m_rot = _mm_loadu_ps(pLocs[i].m_rot);
                break;
            }
        }
    }

    if (pEntry->m_numMixers != 0) {
        for (uint32_t i = 0; i < pEntry->m_numMixers; i++) {
            const int32_t frame = pEntry->m_mixerValue[i];
            if ((m_prevCueFrame == 0 || m_prevCueFrame < frame) && frame <= m_cueFrame) {
                sub_0723b60(&g_1622210, pEntry->m_mixerSid[i]);
                break;
            }
        }
    }

    for (uint32_t i = 0; i < pEntry->m_numDucks; i++) {
        const int32_t start = pEntry->m_duckD[i];
        const int32_t length = pEntry->m_duckC[i];
        if (m_cueFrame >= start && m_cueFrame <= start + length + 10) {
            float t = (float)(m_cueFrame - start) / (float)(length > 0 ? length : 1);
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            sub_0735e00(2, (1.0f - t) * pEntry->m_duckA[i] + t * pEntry->m_duckB[i]);
            return;
        }
    }
}

// @func 0x00840d10
bool Unk_MoviePlayer::Start(uint32_t dcId, bool a, bool b)
{
    RECON_ASSERTF(!m_requestPlayMovie, "!m_requestPlayMovie", MP_FILE, "Start", 0x8e9, "can't start movie twice!\n");
    m_requestPlayMovie = true;
    m_requestDcId = dcId;
    m_requestA = a;
    m_requestB = b;
    return true;
}

// @func 0x00840dc0
// Vtable +0x18: request a stop (same as sub_083e390 with both flags = a).
bool Unk_MoviePlayer::vf_18(bool a)
{
    if (m_state != 0) {
        m_stopRequested = true;
        m_stopA = a;
        m_stopB = a;
    }
    sub_0c6a530(false);
    sub_083d970();
    return true;
}

// @func 0x00840e30
void Unk_MoviePlayer::vf_78()
{
}

// @func 0x00840e40
bool Unk_MoviePlayer::vf_38()
{
    return m_state != 0 || m_requestPlayMovie;
}

// @func 0x00840e60
Unk_MovieLocator Unk_MoviePlayer::vf_40()
{
    return m_locator;
}

// @func 0x00840e80
int32_t Unk_MoviePlayer::vf_48()
{
    return m_numDecoded;
}

// @func 0x00840e90
int32_t Unk_MoviePlayer::vf_50()
{
    return m_display;
}

// @func 0x00840ea0
int32_t Unk_MoviePlayer::vf_58()
{
    return kNumDecodedFrames;
}

// @func 0x00840eb0
void Unk_MoviePlayer::vf_60(Unk_StreamingState *p)
{
    if (vf_38())
        p->RegisterStreamingSystem(0);
}

// @func 0x00840ee0
uint32_t Unk_MoviePlayer::vf_68()
{
    return m_movieDcId;
}

// @func 0x00840ef0
bool Unk_MoviePlayer::vf_70()
{
    return m_2a7b1;
}

// @func 0x00840f00 sym=_GLOBAL__sub_I_movie_player.cpp
// Static initialiser: register MovieEmptyJob by name, construct the movie player
// (destroyed at exit through __cxa_atexit).
static Unk_JobNameRecord g_164b770;   // .bss 0x164b770
struct Unk_MovieEmptyJobRegistrar      // INFERRED: registration object of the job-name macro
{
    Unk_MovieEmptyJobRegistrar() { sub_0002570(&g_164b770, "MovieEmptyJob", MovieEmptyJob); }
};
static Unk_MovieEmptyJobRegistrar s_movieEmptyJobRegistrar;
Unk_MoviePlayer g_164b790;
