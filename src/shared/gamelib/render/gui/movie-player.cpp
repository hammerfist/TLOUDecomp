// shared/src/gamelib/render/gui/movie-player.cpp (TU 855, 0x83cec0..0x840f4b, 37 functions).
// Reconstructed by o55-gmov-1 (30 functions) and render-42 (the remaining 7: Decode 0x83d1a0,
// sub_083e3f0, sub_083ea40, RequestMemory 0x83ec90, DoStart 0x83f380, sub_083fa80, Update
// vf_28 0x83fc90); 37 of 37.  Path from the assert file string (unique to this TU).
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
// Not reconstructed: none.
// render-42 notes: the non-virtual additions (sub_083e3f0, sub_083ea40, sub_083ec90, DoStart,
// sub_083fa80) are written as free functions taking 'self' so that the owner's class in
// unk/movie.h is not edited (INFERRED: members in the original).  Members that unk/movie.h does
// not declare are read through the file-local accessors beside them (m_frameRate /
// m_subtitleFrameRate [N] at +0x2a438 / +0x2a43c, m_pNextDecodedFrame [N] at m_2b808 +0x00,
// the decoder blocks at m_2b808 +0x08 / +0x40).  From the image: m_2a44c is read as a float
// (declared uint32_t), m_2a688 holds an Unk_MovieEntry * (declared uint64_t), and the frame's
// picture info starts at +0x18 (its size 0x70 is stored there by RequestMemory).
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
#include "unk/render.h"         // sub_0b00810, Unk_LoadedTexture, g_16970f0, g_17aa720, g_181a770, g_1525f88 (render-42)
#include "unk/level.h"          // Unk_GameIface::vf_38 (render-42)
#include "unk/camera.h"         // g_172db10 (render-42)
#include "unk/script.h"         // sub_0bc4d50 (render-42)
#include "unk/text.h"           // g_1a89630, g_1a893f8, sub_0be50f0 (render-42)
#include "unk/gamelib-script.h" // sub_079f6c0 (render-42)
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
static void MovieEmptyJob(uint64_t arg)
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
        if (self->m_state != 3 && self->m_state != 5) {
            sub_0c823f0(1);
        } else {
            self->sub_083cff0();
            self->sub_083d1a0();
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

// Decoder input / output records of sub_083d1a0 (render-42; on its stack).  Layouts [V
// 0x83d410..0x83d489]; roles [I] from the libSceVideodec calls.  Type names are placeholders.
struct Unk_VideodecInput             // 0x30 bytes
{
    uint64_t       m_size;           // +0x00 0x30
    const uint8_t *m_pAu;            // +0x08 access unit (copy in the AU buffer)
    uint64_t       m_auSize;         // +0x10
    int64_t        field_18;         // +0x18 -1
    int64_t        field_20;         // +0x20 -1
    int64_t        m_attachedData;   // +0x28 m_nextFrameNumberToDecode
};
struct Unk_VideodecPicture           // 0x70 bytes; copied to Unk_MovieDecodedFrame +0x18
{
    uint64_t m_size;                 // +0x00 0x70
    uint32_t m_isValid;              // +0x08 (frame +0x20 'm_pictureInfo.isValid' [N])
    uint8_t  pad_0c[0x70 - 0x0c];    // attachedData at +0x28 (frame +0x40)
};
static inline Unk_MovieDecodedFrame *&MovieNextDecodedFrame(Unk_MoviePlayer *self)   // m_2b808 +0x00
{
    return *(Unk_MovieDecodedFrame **)&self->m_2b808[0];   // 'm_pNextDecodedFrame' [N]
}

uint32_t sub_083fa80(Unk_MoviePlayer *self, const uint8_t *pData, uint32_t size, const uint8_t **ppUnit,
                     uint32_t *pLength);

// @func 0x0083d1a0
// Decode (assert function name), one step of the decode thread.  Waits until 512 KB + 1
// bytes (or the whole file) are streamed; takes the next access unit from the stream buffer
// (m_streamRead = 'm_frameStreamPos', m_streamWrite = 'm_currStreamPos'), copies it into the
// 2 MB AU ring m_2a6a0 (+m_2a6a8, 128-byte steps) and decodes it into the next free frame.  A
// valid picture is stored in the frame, numbered m_numDecoded, and published (sub_083fbf0)
// under 'MovieBuff'.  At the end of the file the decoder is flushed until it has no more
// pictures, then m_quit is set.  Result 0x80c10011 [I] (needs more data) only advances the
// stream; 0x80c10015 [I] sets m_quit; any other error asserts 'false' and skips the frame.
// As compiled: with the debug byte g_164b764 set, every decode is followed by a flush whose
// checks read the frame's isValid, which was cleared before the decode; the end-of-file path
// decrements m_2b800 without incrementing it.
void Unk_MoviePlayer::sub_083d1a0()
{
    const uint64_t minStreamed = m_fileSize < 0x80001 ? m_fileSize : 0x80001;
    if ((uint64_t)m_fileOffset < minStreamed) {
        __rdtsc();
        return;
    }
    const uint8_t *au_start = NULL;
    uint32_t au_length = 0;
    const uint32_t next = sub_083fa80(this, m_pStreamBuf + m_streamRead, m_streamWrite - m_streamRead, &au_start,
                                      &au_length);
    Unk_VideodecPicture picture;
    if (next == 0) {
        if ((uint64_t)m_fileOffset < m_fileSize) {
            sub_0c823f0(1);   // Thread::SleepMs
            return;
        }
        if (MovieNextDecodedFrame(this) == NULL && AllocateDecodedFrame(&MovieNextDecodedFrame(this)) != 0)
            return;
        memset(&picture, 0, sizeof(picture));
        picture.m_size = 0x70;
        if (sceVideodecFlush(&m_2b808[0x40], MovieNextDecodedFrame(this), &picture) != 0 || !picture.m_isValid) {
            m_quit = 1;
            return;
        }
        Lock(&m_bufMutex, 0xffffffff);
        memcpy((uint8_t *)MovieNextDecodedFrame(this) + 0x18, &picture, sizeof(picture));
        MovieNextDecodedFrame(this)->m_attachedData = (uint64_t)(int64_t)m_numDecoded;
        __rdtsc();
        m_2b800--;
        MovieNextDecodedFrame(this) = NULL;
        sub_083fbf0();
        Unlock(&m_bufMutex);
        return;
    }

    __rdtsc();
    if (au_length == 0)
        return;
    if (MovieNextDecodedFrame(this) == NULL) {
        if (AllocateDecodedFrame(&MovieNextDecodedFrame(this)) != 0)
            return;
        RECON_ASSERT(MovieNextDecodedFrame(this) != NULL, "m_pNextDecodedFrame != NULL", MP_FILE, "Decode", 0x62c);
    }
    Unk_MovieDecodedFrame *pFrame = MovieNextDecodedFrame(this);
    pFrame->m_isValid = 0;
    RECON_ASSERT(MovieNextDecodedFrame(this)->m_pLuma != NULL,
                 "m_pNextDecodedFrame->m_frameBuffer.pFrameBuffer != NULL", MP_FILE, "Decode", 0x62f);
    RECON_ASSERT(*(const uint64_t *)((const uint8_t *)MovieNextDecodedFrame(this) + 0x10) == 0x400000,
                 "m_pNextDecodedFrame->m_frameBuffer.frameBufferSize == kSizeFrameBuffer", MP_FILE, "Decode", 0x630);
    RECON_ASSERT(au_length <= m_streamWrite - m_streamRead, "au_length <= m_currStreamPos - m_frameStreamPos",
                 MP_FILE, "Decode", 0x633);
    RECON_ASSERT(au_start >= m_pStreamBuf + m_streamRead && au_start < m_pStreamBuf + m_streamWrite,
                 "au_start >= m_streamBuffer + m_frameStreamPos && au_start < m_streamBuffer + m_currStreamPos",
                 MP_FILE, "Decode", 0x634);
    if (au_length + (uint32_t)m_2a6a8 >= 0x200000)
        m_2a6a8 = 0;
    memcpy((uint8_t *)m_2a6a0 + (uint32_t)m_2a6a8, au_start, au_length);

    Unk_VideodecInput input;
    input.m_size = 0x30;
    input.m_pAu = (const uint8_t *)m_2a6a0 + (uint32_t)m_2a6a8;
    input.m_auSize = au_length;
    input.field_20 = -1;
    input.field_18 = -1;
    input.m_attachedData = (int32_t)m_2a77c;
    __rdtsc();
    memset(&picture, 0, sizeof(picture));
    picture.m_size = 0x70;
    int32_t retVal = sceVideodecDecode(&m_2b808[0x40], &input, MovieNextDecodedFrame(this), &picture);
    RECON_ASSERT(retVal == 0, "retVal == SCE_OK", MP_FILE, "Decode", 0x652);
    if (g_164b764 && MovieNextDecodedFrame(this)->m_isValid == 0) {
        retVal = sceVideodecFlush(&m_2b808[0x40], MovieNextDecodedFrame(this), &picture);
        RECON_ASSERT(retVal == 0, "retVal == SCE_OK", MP_FILE, "Decode", 0x65d);
        RECON_ASSERT(MovieNextDecodedFrame(this)->m_isValid, "m_pNextDecodedFrame->m_pictureInfo.isValid", MP_FILE,
                     "Decode", 0x65e);
        RECON_ASSERT(MovieNextDecodedFrame(this)->m_attachedData == (uint64_t)(int64_t)(int32_t)m_2a77c,
                     "m_pNextDecodedFrame->m_pictureInfo.attachedData == m_nextFrameNumberToDecode", MP_FILE,
                     "Decode", 0x65f);
    }
    if (m_2a77c == 0) {
        Unk_Thread current = GetCurrent();
        sub_0c823b0(&current, 0x2be);   // priority of the decode thread after the first frame
    }

    if (retVal == (int32_t)0x80c10011) {
        m_streamRead += next;
        m_2a778 += next;
        m_2a6a8 += (au_length + 0x7f) & ~0x7fu;
        return;
    }
    if (retVal == 0) {
        m_2b800++;
        if (picture.m_isValid) {
            Lock(&m_bufMutex, 0xffffffff);
            memcpy((uint8_t *)MovieNextDecodedFrame(this) + 0x18, &picture, sizeof(picture));
            MovieNextDecodedFrame(this)->m_attachedData = (uint64_t)(int64_t)m_numDecoded;
            __rdtsc();
            m_2b800--;
            MovieNextDecodedFrame(this) = NULL;
            sub_083fbf0();
            Unlock(&m_bufMutex);
        }
        m_streamRead += next;
        m_2a778 += next;
        m_2a6a8 += (au_length + 0x7f) & ~0x7fu;
    } else if (retVal == (int32_t)0x80c10015) {
        m_quit = 1;
        return;
    } else {
        RECON_ASSERT(false, "false", MP_FILE, "Decode", 0x68a);
    }
    m_2a77c++;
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
    // The movie player lives in static storage. Keep the three teardown
    // stores that leave its free list empty after mutex destruction.
    volatile Unk_MovieFrameFreeList& list = m_decodedFrameFreeList;
    list.m_count = 0;
    list.m_tail = 0;
    list.m_head = 0;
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

// @func 0x0083e3f0
// Begin the stop (render-42; only caller vf_28): clear the subtitle, reset the particle /
// rain / renderer overrides, apply the duck audio setting.  Movie dcId 0xfb34f4 [I] (the
// credits movie: it loads 'nd-credits-additional-ps4') without 'skipEnd' goes to state 6 and
// shows that texture; otherwise state 7 (kState_StoppingPlayback).  INFERRED: a member
// function of Unk_MoviePlayer (this in rdi); declared here with an explicit self.
void sub_083e3f0(Unk_MoviePlayer *self, bool skipEnd, bool stopSound)
{
    sub_0c6a530(false);
    sub_0af1c30(&g_181dc20, false);
    // Q14: two independent stores, written in the order that gives the original's registers.
    g_1a94480[0x548c] = 0;
    g_16970f0[0xf79] = 1;
    _mm_storeu_ps((float *)g_17aa720, _mm_setzero_ps());
    *(uint32_t *)&g_181a770[0x2c] = *(const uint32_t *)&g_181a770[0x28];
    __rdtsc();
    self->sub_083e560();
    if (self->m_movieDcId == 0xfb34f4 && !skipEnd) {
        Unk_AllocContext ctx;
        char path[0x100];
        const char *pIface = (const char *)g_1524a70.field_00;
        sprintf(path, "%s/build/%s/boot1/%s.%s", pIface + 0xd18, pIface + 0x1558, "nd-credits-additional-ps4",
                "tga");
        ctx.field_00 = 0x2e;
        PushAllocator(&ctx, "", 0, "");
        Unk_LoadedTexture *pTex = sub_0b00810(g_1820740, (Unk_GfxDevice *)sub_0b3a610(), path, false, 0);
        self->m_2a668 = pTex;
        self->m_2a670 = g_1524a70.field_18->field_120.m_frame;
        g_1525f88[0x10] = 1;
        *(Unk_LoadedTexture **)g_1525f88 = pTex;
        self->m_state = 6;
        PopAllocator();
    } else {
        self->m_state = Unk_MoviePlayer::kState_StoppingPlayback;
    }
    self->m_stopSound = stopSound;
    self->m_startFrameNumber = *(const int64_t *)sub_09b1f00();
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
            const int32_t end = m_pEntry->m_duckD[i] + m_pEntry->m_duckC[i];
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
    sub_0af1550(&g_181dc20, 0, 0.0f, 0, 0);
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

// @func 0x0083ea40
// Queue six MovieEmptyJob jobs (job counter values m_2b878[] = 1, 2, 4, 8, 0x10, 0x20 as
// argument), once (m_2a79c).  The 0x180-byte descriptor array (context 0x44, align 0x40) is
// not freed here (as compiled).  No direct caller in the image.  INFERRED: a member function.
void sub_083ea40(Unk_MoviePlayer *self)
{
    if (self->m_2a79c)
        return;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x44;
    Unk_JobDesc *pDescs = (Unk_JobDesc *)sub_0c812c0(0x180, &ctx, 0x40);
    for (int i = 0; i < 6; i++) {
        pDescs[i].field_00 = MovieEmptyJob;
        pDescs[i].field_08 = (uint64_t)&self->m_2b878[i];
        pDescs[i].field_10[0] = 0;
        pDescs[i].field_10[1] = 0;
        pDescs[i].field_10[2] = 0;
        pDescs[i].field_10[3] = 0;
        pDescs[i].field_10[4] = 0;
        pDescs[i].field_38 = 0;
    }
    for (int i = 0; i < 6; i++)
        sub_0c6ad30(&pDescs[i], 1, NULL, "", 0, "", 7, (uint32_t)self->m_2b878[i]);
    self->m_2a79c = 1;
}

// Members of Unk_MovieDcEntry / Unk_MoviePlayer read by the render-42 functions that the
// owner's unk/movie.h does not declare (offset accessors, file-local).
static inline uint32_t MovieDcAltId(const Unk_MovieDcEntry *p)      // +0x30 dcId of a second movie [V 0x83f4a9]
{
    return *(const uint32_t *)((const char *)p + 0x30);
}
static inline uint32_t MovieDcAltValue(const Unk_MovieDcEntry *p)   // +0x34 [V 0x83f4c3]
{
    return *(const uint32_t *)((const char *)p + 0x34);
}
static inline float MovieDcFrameRate(const Unk_MovieDcEntry *p)          // +0x48 [V 0x83f40c]
{
    return *(const float *)((const char *)p + 0x48);
}
static inline float MovieDcSubtitleFrameRate(const Unk_MovieDcEntry *p)  // +0x4c (same qword move)
{
    return *(const float *)((const char *)p + 0x4c);
}
static inline float &MovieFrameRate(Unk_MoviePlayer *self)               // +0x2a438 'm_frameRate' [N] (Update asserts)
{
    return *(float *)((char *)self + 0x2a438);
}
static inline float &MovieSubtitleFrameRate(Unk_MoviePlayer *self)       // +0x2a43c 'm_subtitleFrameRate' [N]
{
    return *(float *)((char *)self + 0x2a43c);
}

// File extension of Unk_MovieEntry::m_ext 1..4 (.data.rel.ro 0x14e4370).
static const char *const s_movieExt[4] = { "m2v", "divx", "mp4", "bsf" };

// Video decoder blocks at Unk_MoviePlayer::m_2b808 (render-42).  Layouts [V 0x83ed04..0x83ee80];
// roles [I] from the libSceVideodec calls they are passed to.  The type names are placeholders.
struct Unk_VideodecConfig            // on the stack, passed to QueryResourceInfo / CreateDecoder
{
    uint64_t m_size;                 // +0x00 0x28
    uint32_t field_08;               // +0x08 0 [I] codec type
    uint32_t field_0c;               // +0x0c 0x64 [I] profile
    uint32_t field_10;               // +0x10 0x2a [I] level
    uint32_t field_14;               // +0x14 0x780 [I] maximum width
    uint32_t field_18;               // +0x18 0x440 [I] maximum height
    uint32_t field_1c;               // +0x1c 4
    uint64_t field_20;               // +0x20 0
};
struct Unk_VideodecResource          // m_2b808 +0x08 (+0x2b810), filled by QueryResourceInfo
{
    uint64_t m_size;                 // +0x00 0x38
    uint64_t m_cpuSize;              // +0x08 [V 0x83edf8]
    uint8_t *m_pCpu;                 // +0x10 set from the movie memory
    uint64_t m_cpuGpuSize;           // +0x18 [V 0x83ed87]
    uint8_t *m_pCpuGpu;              // +0x20 set from the movie memory
    uint64_t maxFrameBufferSize;     // +0x28 'pRsrcInfo->maxFrameBufferSize' [N]
    uint32_t m_frameBufferAlign;     // +0x30 alignment of each frame buffer [V 0x83f0df]
    uint32_t pad_34;
};
struct Unk_VideodecCtrl              // m_2b808 +0x40 (+0x2b848), the decoder (sceVideodecDeleteDecoder)
{
    uint64_t m_size;                 // +0x00 0x18
    uint64_t field_08;
    uint64_t field_10;
};
static inline Unk_VideodecResource *MovieDecRsrc(Unk_MoviePlayer *self)
{
    return (Unk_VideodecResource *)&self->m_2b808[0x08];
}
static inline Unk_VideodecCtrl *MovieDecCtrl(Unk_MoviePlayer *self)
{
    return (Unk_VideodecCtrl *)&self->m_2b808[0x40];
}
static inline uint64_t &MovieDecSlot(Unk_MoviePlayer *self, int off)   // m_2b808 +0x58 / +0x60 / +0x68
{
    return *(uint64_t *)&self->m_2b808[off];
}

// AllocateFromBuffer (assert function name; inlined): carve size bytes aligned to align from
// the linear movie memory; *pUsedSize is a 32-bit running offset.
static inline uint8_t *AllocateFromBuffer(uint8_t *bufferStart, uint32_t *pUsedSize, uint64_t size, uint64_t align)
{
    RECON_ASSERT(bufferStart != NULL, "bufferStart != NULL", MP_FILE, "AllocateFromBuffer", 0x3c3);
    uint8_t *p = (uint8_t *)(((uintptr_t)bufferStart + *pUsedSize + align - 1) & (0 - align));
    *pUsedSize = (uint32_t)(p + size - bufferStart);
    return p;
}

// @func 0x0083ec90
// RequestMemory (assert function name): activate the memory linearizer and lay out the movie
// memory: the decoder's CPU-GPU memory (rounded up to 2 MB) and CPU memory, the decoder itself
// (create + reset; returns false when any of the three calls fails, with the linearizer left
// active), the 2 MB AU buffer m_2a6a0, the 512 KB read buffer, the free-list array and the 30
// 4 MB frame buffers, each pushed on m_decodedFrameFreeList.  The stream buffer is the RAM
// cache g_1757b18.  The frame's first 0x18 bytes are a frame-buffer record {0x18, buffer,
// 0x400000}; +0x18 holds 0x70, the size of the picture info that ends the 0x88-byte frame
// [I].  INFERRED: a member function (this in rdi).
bool sub_083ec90(Unk_MoviePlayer *self)
{
    Unk_MemoryLinearizer *pLinearizer = sub_0c7d280();
    RECON_ASSERT(!pLinearizer->field_30, "!memoryLinearizer.IsActivated()", MP_FILE, "RequestMemory", 0x3cf);
    Activate(pLinearizer);
    uint8_t *bufferStart = sub_0c80b30(pLinearizer);
    const int64_t movieMemorySize = sub_0c80b40(pLinearizer);

    Unk_VideodecConfig config;
    memset(&config, 0, sizeof(config));
    Unk_VideodecResource *pRsrcInfo = MovieDecRsrc(self);
    memset(pRsrcInfo, 0, sizeof(*pRsrcInfo));
    config.m_size = 0x28;
    pRsrcInfo->m_size = 0x38;
    config.field_1c = 4;
    config.field_08 = 0;
    config.field_0c = 0x64;
    config.field_10 = 0x2a;
    config.field_14 = 0x780;
    config.field_18 = 0x440;
    config.field_20 = 0;
    if (sceVideodecQueryResourceInfo(&config, pRsrcInfo) != 0)
        return false;

    uint32_t usedSize = 0;
    const uint64_t cpuGpuSize = (uint32_t)(pRsrcInfo->m_cpuGpuSize + 0x1fffff) & 0xffe00000u;
    MovieDecSlot(self, 0x58) = cpuGpuSize;
    if (cpuGpuSize != 0) {
        uint8_t *p = AllocateFromBuffer(bufferStart, &usedSize, cpuGpuSize, 0x400);
        MovieDecSlot(self, 0x68) = (uint64_t)(uintptr_t)p;
        pRsrcInfo->m_pCpuGpu = p;
    }
    if (pRsrcInfo->m_cpuSize != 0) {
        uint8_t *p = AllocateFromBuffer(bufferStart, &usedSize, pRsrcInfo->m_cpuSize, 0x400);
        MovieDecSlot(self, 0x60) = (uint64_t)(uintptr_t)p;
        pRsrcInfo->m_pCpu = p;
    }
    Unk_VideodecCtrl *pCtrl = MovieDecCtrl(self);
    pCtrl->m_size = 0x18;
    if (sceVideodecCreateDecoder(&config, pRsrcInfo, pCtrl) != 0)
        return false;
    if (sceVideodecReset(pCtrl) != 0)
        return false;

    self->m_pStreamBuf = g_1757b18;
    self->m_2a6a0 = AllocateFromBuffer(bufferStart, &usedSize, 0x200000, 0x100);
    self->m_pReadBuf = AllocateFromBuffer(bufferStart, &usedSize, 0x80000, 0x100);
    RECON_ASSERT(self->m_pStreamBuf != NULL, "m_streamBuffer != NULL", MP_FILE, "RequestMemory", 0x434);
    RECON_ASSERT(self->m_2a6a0 != NULL, "m_auBuffer != NULL", MP_FILE, "RequestMemory", 0x435);
    RECON_ASSERT(pRsrcInfo->maxFrameBufferSize <= 0x400000, "pRsrcInfo->maxFrameBufferSize <= kSizeFrameBuffer",
                 MP_FILE, "RequestMemory", 0x437);

    Unk_MovieFrameFreeList &list = self->m_decodedFrameFreeList;
    list.m_pData = (Unk_MovieDecodedFrame **)AllocateFromBuffer(bufferStart, &usedSize,
                                                                 Unk_MoviePlayer::kNumDecodedFrames * 8, 8);
    list.m_capacity = Unk_MoviePlayer::kNumDecodedFrames;
    list.m_count = 0;
    list.m_tail = 0;
    list.m_head = 0;
    for (int i = 0; i < Unk_MoviePlayer::kNumDecodedFrames; i++) {
        Unk_MovieDecodedFrame *pFrame = &self->m_frames[i];
        uint8_t *pRaw = (uint8_t *)pFrame;
        *(uint64_t *)(pRaw + 0x00) = 0x18;
        pFrame->m_pLuma = AllocateFromBuffer(bufferStart, &usedSize, 0x400000, pRsrcInfo->m_frameBufferAlign);
        *(uint64_t *)(pRaw + 0x10) = 0x400000;
        *(uint64_t *)(pRaw + 0x18) = 0x70;
        pFrame->m_attachedData = (uint64_t)-1;
        pFrame->m_isValid = 0;
        bool success = false;
        if (list.m_count < list.m_capacity) {
            const int32_t tail = list.m_tail;
            list.m_count++;
            list.m_tail = (tail + 1 == list.m_capacity) ? 0 : tail + 1;
            list.m_pData[tail] = pFrame;
            success = true;
        }
        RECON_ASSERT(success, "success", MP_FILE, "RequestMemory", 0x447);
    }
    RECON_ASSERT(usedSize <= (uint32_t)movieMemorySize, "usedSize <= movieMemorySize", MP_FILE, "RequestMemory",
                 0x451);
    return true;
}

// @func 0x0083f380
// DoStart (assert function name): look the movie up in movies.dc and in the catalogue,
// choose the 2d or '-3d' file, stop the previous sound and subtitles, build the file paths,
// reset the streaming / decoding state, open the decoder (sub_083ec90) and start the decode
// thread 'MovieDecodeThread'.  The two error messages print "" for the movie id (as
// compiled).  INFERRED: a member function (this in rdi); caller vf_28 passes m_requestDcId,
// m_requestA and m_requestB.
bool DoStart(Unk_MoviePlayer *self, uint32_t dcId, bool com, bool clearFlag7)
{
    const bool alt = g_1524a70.field_00->vf_38();
    if (dcId == 0xcd7a21d8 && alt)
        dcId = 0xb59c7492;
    else if (dcId == 0)
        goto notInDc;
    {
        const Unk_MovieDcEntry *pDc = (const Unk_MovieDcEntry *)sub_0bc4d50(dcId, Unk_MovieDcModule(), NULL);
        if (pDc == NULL)
            goto notInDc;

        self->m_movieDcId = dcId;
        self->m_com = com;
        MovieFrameRate(self) = MovieDcFrameRate(pDc);   // the image moves +0x48..+0x4f as one qword
        MovieSubtitleFrameRate(self) = MovieDcSubtitleFrameRate(pDc);
        self->m_flags = clearFlag7 ? (pDc->m_flags & ~0x80u) : pDc->m_flags;
        uint8_t *pSubDisplay = (uint8_t *)&g_181dc20;
        pSubDisplay[0x128] = 0;
        memset(pSubDisplay + 0xe0, 0, 0x40);
        *(uint32_t *)(pSubDisplay + 0x120) = 0;
        __rdtsc();
        self->m_2a678 = 0;
        self->m_pEntry = NULL;
        self->m_fileSize = 0;
        self->m_2a688 = 0;
        self->m_2a690 = 0;
        self->m_pEntry = self->sub_083a9e0(dcId);
        if (self->m_pEntry == NULL) {
            sub_0c84610(6);   // MsgSetThreadChannel
            sub_0c84a70("movie ERROR: Movie id '%s not found in movie array; movie will not start.\n", "");
            return false;
        }
        self->m_2a688 = (uint64_t)(uintptr_t)self->sub_083a9e0(MovieDcAltId(pDc));   // an Unk_MovieEntry *
        self->m_2a690 = (int32_t)MovieDcAltValue(pDc);
        char name[0x50];
        strcpy(name, pDc->m_name);

        const uint64_t *pSize;
        if (sub_0aebba0((const Unk_RenderOptions *)g_181a770) && *(const float *)&g_181a770[0x6b8] >= 0.4f &&
            self->m_pEntry->m_has3d) {
            *(uint32_t *)&name[strlen(name)] = 0x64332d;   // append "-3d"
            self->m_2a678 = 1;
            pSize = &self->m_pEntry->m_size3d;
        } else {
            self->m_2a678 = 0;
            if (!self->m_pEntry->m_has2d)
                return false;
            pSize = &self->m_pEntry->m_size2d;
        }
        self->m_fileSize = *pSize;
        RECON_ASSERT(self->m_fileSize - 1 < 0x7fffffff,
                     "m_currentMovieInfo.m_movieSize > 0 && m_currentMovieInfo.m_movieSize <= 0x7fffffff", MP_FILE,
                     "DoStart", 0x49c);

        if (self->m_hSound != 0) {
            sub_0718fb0(&g_1622210, self->m_hSound, 1, 0, 0);
            self->m_hSound = 0;
        }
        self->sub_083caf0();
        self->sub_083cc80(dcId, 0, 4);

        char base[0x100];
        snprintf(base, sizeof(base), self->m_pEntry->m_pathFormat, Unk_MovieRootDir(), name);
        const uint32_t extIndex = (uint32_t)(self->m_pEntry->m_ext - 1);
        snprintf(self->m_path, 0x100, "%s.%s", base, extIndex <= 3 ? s_movieExt[extIndex] : "???");
        sprintf(self->m_path + 0x100, "%s-japan.%s", base,
                (uint32_t)(self->m_pEntry->m_ext - 1) <= 3 ? s_movieExt[self->m_pEntry->m_ext - 1] : "???");

        self->m_streamWrite = 0;
        self->m_streamRead = 0;
        self->m_debugStreamCount = 0;
        self->m_streamDiscarded = 0;
        self->m_fileOffset = 0;
        self->m_2a778 = 0;
        self->m_2a77c = 0;
        self->m_numDecoded = 0;
        self->m_display = 0;
        self->m_target = 0;
        self->m_2a78c = -1.0f;
        self->m_2a790 = -1.0f;
        self->m_cueFrame = 0;
        self->m_prevCueFrame = 0;
        self->m_2a7c1 = 0;
        self->m_2a6a8 = 0;
        self->m_readOp = 0;
        self->m_quit = 0;
        self->m_2b890 = 0;
        memset(self->m_2b808, 0, 8);
        self->m_2a79c = 0;
        self->m_2a7b1 = false;
        if (*(const float *)((const char *)&g_179f820 + 0x54) == 50.0f)   // [I] 50 Hz output
            self->m_flags &= ~0x10u;
        *(uint32_t *)&g_17aa720[0x18] = 0;
        _mm_storeu_ps((float *)g_17aa720, (self->m_flags & 0x40) ? _mm_set1_ps(1.0f) : _mm_setzero_ps());
        self->m_locator.m_pos = _mm_loadu_ps((const float *)&g_172db10[0]);
        self->m_locator.m_rot = _mm_loadu_ps((const float *)&g_172db10[0] + 4);

        const bool success = sub_083ec90(self);
        RECON_ASSERT(success, "success", MP_FILE, "DoStart", 0x4d6);
        RECON_ASSERT(sub_0c823a0(&self->m_thread) == 0, "m_decoderThreadId.GetID() == 0", MP_FILE, "DoStart",
                     0x4d8);
        Unk_ThreadAttr attr;
        attr.field_00 = 0x40000;
        attr.field_08 = 0x2bf;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 1;
        memcpy(attr.field_14, "MovieDecodeThread", 18);
        self->m_thread = CreateThread(&attr, Unk_MoviePlayer::sub_083cf50, self);
        g_16970f0[0xf79] = 0;
        sub_0c6a530(true);
        return true;
    }

notInDc:
    sub_0c84610(6);   // MsgSetThreadChannel
    sub_0c84a70("movie ERROR: Movie id '%s not found in movies.dc; movie will not start.\n", "");
    return false;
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

// @func 0x0083fa80
// Find the next access unit in an H.264 Annex B stream [I]: scan for 00 00 01 start codes;
// the unit begins at the first parameter-set / SEI NAL (types 6..9) or at the first slice
// (types 1..5) whose first header bit is set (first_mb_in_slice == 0); slices that follow a
// parameter set belong to it.  It ends at the next such boundary: *ppUnit is the start,
// *pLength its size, and the return value the offset of the next unit.  Returns 0 when no end
// is found (*ppUnit may already be set).  The scan steps 4 bytes past every start code of a
// NAL type 1..9 and 1 byte otherwise.  this (rdi) is not read.  INFERRED: a member function.
uint32_t sub_083fa80(Unk_MoviePlayer *self, const uint8_t *pData, uint32_t size, const uint8_t **ppUnit,
                     uint32_t *pLength)
{
    (void)self;
    *ppUnit = NULL;
    if (size < 4)
        return 0;
    bool inParamSets = false;      // a parameter set opened the unit; wait for its first slice
    const uint8_t *pStart = NULL;
    uint32_t startPos = 0;
    uint32_t pos = 0;
    while (pos + 4 <= size) {
        const uint8_t *p = pData + pos;
        if (p[0] != 0 || p[1] != 0 || p[2] != 1) {
            pos++;
            continue;
        }
        const uint32_t type = p[3] & 0x1f;
        if (type - 1 <= 8) {
            if (inParamSets) {
                if (type < 6)
                    inParamSets = false;
            } else if (type > 5) {
                if (pStart) {
                    *pLength = pos - startPos;
                    return pos;
                }
                inParamSets = true;
                *ppUnit = p;
                pStart = p;
                startPos = pos;
            } else if ((int8_t)p[4] < 0) {
                if (pStart) {
                    *pLength = pos - startPos;
                    return pos;
                }
                *ppUnit = p;
                pStart = p;
                startPos = pos;
            }
        }
        pos += 4;
    }
    return 0;
}

// @func 0x0083fbf0
// Count the consecutive decoded frames from m_numDecoded on; wake waiters if it advanced.
void Unk_MoviePlayer::sub_083fbf0()
{
    const int32_t start = m_numDecoded;
    int32_t next = start;
    for (int64_t i = 0; i < kNumDecodedFrames; i++) {
        if (m_frames[i].m_isValid != 0 && m_frames[i].m_attachedData == (uint64_t)(int64_t)next) {
            m_numDecoded = next + 1;
            __rdtsc();
            next = m_numDecoded;
            i = -1;
        }
    }
    if (next > start)
        sub_083d970();
}

// Byte views used by Update (render-42).  The members are not declared by the owners' headers.
static inline const uint8_t *MovieClockBytes()   // g_1524a70.field_18 (+0x900 debug / pad flags [I])
{
    return (const uint8_t *)g_1524a70.field_18;
}
static inline NdMusicManager *MovieMusicMgr()    // g_1524a70 +0x90 [V 0x83ff77] (Unk_1524a70_90 in unk/movie.h)
{
    return *(NdMusicManager **)((char *)&g_1524a70 + 0x90);
}
static inline const uint8_t *Movie1524a70_98()   // g_1524a70 +0x98: object whose +0x08 U32 is tested [V 0x840857]
{
    return *(const uint8_t *const *)((const char *)&g_1524a70 + 0x98);
}
static inline float &Movie2a44c(Unk_MoviePlayer *self)   // m_2a44c is read as a float (seconds [I]) [V 0x840529]
{
    return *(float *)&self->m_2a44c;
}

// @func 0x0083fc90
// Vtable +0x28: Update (assert function name), the per-frame state machine.
//   0 idle: on a Start request run DoStart, then (when the game interface's vf_38 says so)
//     test asynchronously whether the '-japan' file exists.  1: wait for that test, use the
//     '-japan' path if it exists, open the file (sub_083c950).  2: wait for the open.  3: wait
//     for 8 decoded frames.  4: wait until the level manager, the script loads and the sound
//     are ready and the cached sfx / speech streams are on the HDD, then go to 5.
//   5 playing: start the sound on the first update, then follow the sound's time (or the
//     decoded count once the sound is gone) to set the frame to show, the cue frame,
//     subtitles, header texts, level / actor loads, and the stop requests.
//   6: show the credits texture for 0x4b1 clock ticks [I], then 7.  7: release the texture,
//     finish the shutdown (sub_083e640, tail call).
// As compiled: sub_0bc0080 is called twice in state 4; in state 5 the subtitle display is
// called every update, with line 0 when no line starts.
void Unk_MoviePlayer::vf_28()
{
    uint8_t *pSubDisplay = (uint8_t *)&g_181dc20;
    switch (m_state) {
    case 0: {
        RECON_ASSERT(!sub_0c6a5d0(), "!ndjob::IsInPowerSaveMode()", MP_FILE, "Update", 0x6e4);
        if (!m_requestPlayMovie)
            return;
        if ((uint32_t)sub_0791770() != 0 && (uint32_t)sub_0791770() != 5)
            return;
        sub_0711380(&g_1622210);
        const bool success = DoStart(this, m_requestDcId, m_requestA != 0, m_requestB != 0);
        RECON_ASSERT(success, "success", MP_FILE, "Update", 0x6ee);
        m_requestPlayMovie = 0;
        m_requestDcId = 0;
        m_requestA = 0;
        m_requestB = 0;
        sub_0840a00();
        sub_0840b40();
        if (!success) {
            m_state = 0;
            return;
        }
        if (g_1524a70.field_00 != NULL && g_1524a70.field_00->vf_38())
            MovieFs()->ExistsAsync(m_path + 0x100, (bool *)&m_2a770, &m_2a440);
        else
            m_2a440 = 0;
        m_state = 1;
        return;
    }
    case 1:
        sub_0711380(&g_1622210);
        if (m_2a440 == 0) {
            sub_083c950();
            m_state = 2;
        } else if (MovieFs()->sub_0a495b0(m_2a440, NULL, NULL)) {
            if (m_2a770)
                strncpy(m_path, m_path + 0x100, 0x100);
            sub_083c950();
            MovieFs()->ReleaseOp(m_2a440);
            m_2a440 = 0;
            m_state = 2;
        }
        break;
    case 2:
        sub_0711380(&g_1622210);
        if (MovieFs()->sub_0a495b0(m_openMovieOp, NULL, NULL)) {
            MovieFs()->ReleaseOp(m_openMovieOp);
            m_openMovieOp = 0;
            m_state = 3;
        } else {
            __rdtsc();
        }
        break;
    case 3:
        sub_0711380(&g_1622210);
        if (m_numDecoded > 7)
            m_state = 4;
        else
            *(uint32_t *)&g_17aa720[0x18] = 0;
        break;
    case 4: {
        sub_0711380(&g_1622210);
        bool notReady = false;
        if (*(const uint64_t *)((const char *)g_1524a70.field_48 + 0x85150) != 0) {
            notReady = true;
            __rdtsc();
        }
        if (sub_0bc0080()) {
            notReady = true;
            __rdtsc();
        }
        if (sub_0722db0(&g_1622210, m_hSound) == 0) {
            notReady = true;
            __rdtsc();
        }
        if (sub_0bc0080()) {
            notReady = true;
            __rdtsc();
        }
        const Unk_MovieEntry *currentMovie = m_pEntry;
        RECON_ASSERT(currentMovie, "currentMovie", MP_FILE, "Update", 0x771);
        const Unk_MovieDcEntry *movieInfo =
            m_movieDcId != 0 ? (const Unk_MovieDcEntry *)sub_0bc4d50(m_movieDcId, Unk_MovieDcModule(), NULL) : NULL;
        RECON_ASSERT(movieInfo, "movieInfo", MP_FILE, "Update", 0x773);

        char path[0x400];
        bool onDisk = true;
        for (uint32_t i = 0; i < currentMovie->m_numCache; i++) {
            snprintf(path, sizeof(path), "%s/sound1/streams/sfx/%s.xvag", Unk_MovieRootDir(), currentMovie->m_cache[i]);
            path[sizeof(path) - 1] = 0;
            onDisk &= MovieFs()->sub_0a498d0(path, 0x7fffffffffffffffLL);
        }
        if (movieInfo->m_flags & 0x100) {
            snprintf(path, sizeof(path), "%s/sound1/streams/sfx/%s.xvag", Unk_MovieRootDir(), movieInfo->m_name);
        } else {
            const Unk_MovieDcEntry *pSound = movieInfo->m_soundRef != 0
                ? (const Unk_MovieDcEntry *)sub_0bc4d50(movieInfo->m_soundRef, Unk_MovieDcModule(), NULL)
                : NULL;
            if (pSound == NULL)
                pSound = movieInfo;
            const uint32_t key = (m_com && pSound->m_comKey != 0) ? pSound->m_comKey : pSound->m_key;
            snprintf(path, sizeof(path), "%s/sound1/streams/speech/%s/%X", Unk_MovieRootDir(),
                     g_1a89630.m_languages[g_1a89630.m_current[2]].m_speechName, key);
        }
        path[sizeof(path) - 1] = 0;
        const bool speechOnDisk = MovieFs()->sub_0a498d0(path, 0x7fffffffffffffffLL);
        if (!notReady && (onDisk & speechOnDisk)) {
            __rdtsc();
            m_state = 5;
        }
        break;
    }
    case 5: {
        sub_0711380(&g_1622210);
        sub_0840a00();
        sub_0840b40();
        if (m_stopRequested)
            sub_083e3f0(this, m_stopA != 0, m_stopB != 0);
        Unk_MovieEntry *pEntry = m_pEntry;
        if (pEntry == NULL)
            return;
        if (!(m_flags & 0x80))
            MovieMusicMgr()->sub_0727c90(2);
        sub_0af1e30(&g_181dc20);
        if (!m_2a7c1) {
            sub_0718fb0(&g_1622210, m_hSound, 3, 0, 0);
            m_2a790 = sub_0722aa0(&g_1622210, m_hSound);
            m_2a7c1 = 1;
            return;
        }

        const float deltaTime = g_1524a70.field_18->field_90.m_deltaTime;
        RECON_ASSERT(MovieFrameRate(this) > 0.0f, "m_frameRate > 0", MP_FILE, "Update", 0x7d1);
        RECON_ASSERT(MovieSubtitleFrameRate(this) > 0.0f, "m_subtitleFrameRate > 0", MP_FILE, "Update", 0x7d2);
        if (sub_0718ff0(&g_1622210, m_hSound)) {
            const float time = sub_07229d0(&g_1622210, m_hSound);
            m_2a78c = time;
            m_target = (int32_t)(time * MovieFrameRate(this));
        } else {
            m_target = m_numDecoded;
            m_2a78c = -2.0f;
            if (m_hSound != 0) {
                __rdtsc();
                m_hSound = 0;
            }
        }
        if (m_cueFrame > m_prevCueFrame)
            m_prevCueFrame = m_cueFrame;
        const float frameRate = MovieFrameRate(this);
        int32_t target = m_target - (int32_t)(frameRate * Movie2a44c(this));
        if (target < 0)
            target = 0;
        m_target = target + 1;
        m_cueFrame = (int32_t)((float)m_target / frameRate * MovieSubtitleFrameRate(this));
        sub_0718fb0(&g_1622210, m_hSound, deltaTime == 0.0f ? 2 : 3, 0, 0);

        // Debug toggle of the subtitle display (+0x140) with a sound and a message [I].
        if (!(m_flags & 8) && (MovieClockBytes()[0x900] & 0x40)) {
            uint32_t &subtitlesOn = *(uint32_t *)(pSubDisplay + 0x140);
            subtitlesOn = (subtitlesOn == 0);
            alignas(16) uint8_t info[0x220];
            sub_07033f0(info, 0x58c5e13, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo *)info, NULL);
            sub_0842020(MovieMessageMgr(), true);
            sub_0841560(MovieMessageMgr(), subtitlesOn != 0 ? 0x3619a6ec : 0xeb790455);
        }

        // Subtitle line starting in (m_prevCueFrame, m_cueFrame], m_2a690 frames late.
        Unk_MovieEntry *pSubEntry = (Unk_MovieEntry *)(uintptr_t)m_2a688;
        if (pSubEntry == NULL) {
            pSubEntry = pEntry;
            m_2a688 = (uint64_t)(uintptr_t)pEntry;
        }
        const Unk_MovieSubtitle *pSubs;
        uint32_t numSubs;
        if (m_com) {
            pSubs = pSubEntry->m_pComSubs != NULL ? pSubEntry->m_pComSubs : pSubEntry->m_pSubs;
            numSubs = pSubEntry->m_numComSubs;
            if (numSubs == 0)
                numSubs = pSubEntry->m_numSubs;   // with m_pComSubs when it is set (as compiled)
        } else {
            pSubs = pSubEntry->m_pSubs;
            numSubs = pSubEntry->m_numSubs;
        }
        uint32_t lineSid = 0;
        float duration = 0.0f;
        for (uint32_t i = 0; i < numSubs; i++) {
            const int32_t start = (int32_t)pSubs[i].m_start;
            if (m_cueFrame + m_2a690 >= start && m_prevCueFrame + m_2a690 < start) {
                const uint32_t sid = pSubs[i].m_sid;
                const int32_t length = (int32_t)pSubs[i].m_end - start;
                if (length > 0)
                    duration = (float)length / MovieSubtitleFrameRate(this);
                if (sid == 0 || sid == 0x3b001698 || sid == 0xe27d595 || sid == 0xae6c822 || sid == 0xfa36f9f1 ||
                    *(const uint32_t *)(pSubDisplay + 0x140) != 0)
                    lineSid = sid;
                else
                    lineSid = (m_flags & 4) ? sid : 0;
                break;
            }
        }
        sub_0af1550(&g_181dc20, lineSid, duration, 0, 0);

        for (uint32_t i = 0; i < pEntry->m_numHeaders; i++) {
            const int32_t frame = (int16_t)pEntry->m_headers[i].m_frame;
            if (m_prevCueFrame < frame && m_cueFrame >= frame)
                sub_0af32a0(pSubDisplay + 0x144, sub_0be50f0(&g_1a893f8, pEntry->m_headers[i].m_sid), 2);
        }
        for (uint32_t i = 0; i < pEntry->m_numLevels; i++) {
            Level *pLevel = sub_079f680(g_1524a70.field_48, pEntry->m_levels[i]);
            if (pLevel)
                sub_079e6f0(pLevel);
        }
        for (uint32_t i = 0; i < pEntry->m_numActors; i++) {
            void *pActor = sub_079f6c0(g_1524a70.field_48, pEntry->m_actors[i]);
            if (pActor)
                sub_079e6f0(pActor);
        }

        if (!((const uint8_t *)g_1524a70.field_00)[0x2e3d] && (MovieClockBytes()[0x900] & 0x10) && !(m_flags & 1)) {
            sub_083e390(true, true);
            m_2a7b1 = true;
        }
        if (g_1524a70.field_00->vf_30() && *(const uint32_t *)(Movie1524a70_98() + 8) == 0 && !(m_flags & 1) &&
            (MovieClockBytes()[0x900] & 0x20)) {
            sub_083e390(true, true);
            m_2a7b1 = true;
        }
        if (m_quit && m_display >= m_numDecoded) {
            sub_083e390(false, false);
            m_2a7b1 = false;
        }
        return;
    }
    case 6:
        if (g_1524a70.field_18->field_120.m_frame - m_2a670 >= 0x4b1) {
            m_startFrameNumber = *(const int64_t *)sub_09b1f00();
            m_state = kState_StoppingPlayback;
        }
        return;
    case 7:
        if (m_2a668 != NULL) {
            sub_0b04350((Unk_LoadedTexture *)m_2a668);
            m_2a668 = NULL;
        }
        g_1525f88[0x10] = 0;
        sub_0711380(&g_1622210);
        RECON_ASSERT(!sub_0c6a5d0(), "!ndjob::IsInPowerSaveMode()", MP_FILE, "Update", 0x882);
        sub_083e640();
        return;
    default:
        return;
    }
    sub_0840a00();
    sub_0840b40();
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
