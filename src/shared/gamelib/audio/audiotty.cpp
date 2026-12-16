// audiotty.cpp
//
// TU 728 (0x72d410..0x72d7b6, 8 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audiotty.cpp
//
// AudioTty [N: assert function of the constructor]: a singleton ("attempt to construct
// multiple AudioTty singletons!") that hands lines typed on an audio debug console to the
// game.  Init starts the "Audio TTY Input Thread" [string] and two semaphores
// ("audttyi", "audttyo"); the thread body is empty in this build.  GetLine [N] copies the
// pending input line (m_szLineInBuffer [N], AUDIO_TTY_LINE_BUFFER_SIZE [N] = 0x200) to
// the output buffer and posts the input semaphore.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"   // RECON_ASSERT, RECON_ASSERTF
#include "../../corelib/system/platform/semaphore-ps4.h"
#include "../../corelib/system/platform/thread-ps4.h"

extern "C" int __cxa_atexit(void (*fn)(void*), void* arg, void* dso);
extern uint8_t g_1520448[];   // __dso_handle

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audiotty.cpp";

enum { AUDIO_TTY_LINE_BUFFER_SIZE = 0x200 };   // [N]
enum { kAudioTtyErrState = 0xcf10000 };        // returned when already (un)initialised [I]

class AudioTty
{
public:
    AudioTty();
    ~AudioTty();

    U32         Init();
    U32         Shutdown();
    const char* GetLine();
    void        sub_072d6e0();

    char m_szLineInBuffer[AUDIO_TTY_LINE_BUFFER_SIZE];   // +0x000 [N]
    char m_szLineOut[AUDIO_TTY_LINE_BUFFER_SIZE];        // +0x200 [V]
    bool m_initialized;                                  // +0x400 [V]
};

// Zero-constructed statics (the static initialiser clears them after the instance).
struct Unk_AudioTtyThread : Unk_Thread
{
    Unk_AudioTtyThread() { memset(this, 0, sizeof(Unk_Thread)); }
};
struct Unk_AudioTtySemaphore : Unk_Semaphore
{
    Unk_AudioTtySemaphore() { memset(this, 0, sizeof(Unk_Semaphore)); }
};

// Accessed through their address (lea + load), so declared extern (definitions not emitted here).
extern bool g_162c042;   // singleton constructed
extern bool g_162c043;   // input thread and semaphores created

// @func 0x0072d410 sym=_ZN8AudioTtyC2Ev
AudioTty::AudioTty()
{
    m_initialized = false;
    if (g_162c042)
        RECON_ASSERTF(false, "0", s_file, "AudioTty", 0x42,
                      "Error; attempt to construct multiple AudioTty singletons!\n");
    else
        g_162c042 = true;
}

// @func 0x0072d490 sym=_ZN8AudioTtyD2Ev
AudioTty::~AudioTty()
{
    // The global singleton's storage survives teardown. Keep both flag clears.
    static_cast<volatile AudioTty*>(this)->m_initialized = false;
    g_162c042 = false;
}

// @func 0x0072d6f0 sym=_GLOBAL__sub_I_audiotty.cpp
// Static initialiser: constructs the singleton, then the thread and semaphore handles.
AudioTty g_162bc41;
static Unk_AudioTtyThread    s_thread;     // 0x162c050
static Unk_AudioTtySemaphore s_semIn;      // 0x162c060
static Unk_AudioTtySemaphore s_semOut;     // 0x162c080

// @func 0x0072d5d0
// Input thread entry: empty in this build; it sets no return value, so it is written as a
// void function and cast to the entry type.  INFERRED.
static void sub_072d5d0(void*)
{
}

// @func 0x0072d4b0
U32 AudioTty::Init()
{
    if (m_initialized)
        return kAudioTtyErrState;
    if (!g_162c043) {
        Unk_SemaphoreDesc in;
        in.field_00 = 0;
        in.field_04 = 1;
        strcpy(in.field_08, "audttyi");
        CreateSemaphore(&in, &s_semIn);

        Unk_SemaphoreDesc out;
        out.field_00 = 1;
        out.field_04 = 1;
        strcpy(out.field_08, "audttyo");
        CreateSemaphore(&out, &s_semOut);

        Unk_ThreadAttr attr;
        attr.field_00 = 0x8000;
        attr.field_08 = 0x2ff;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 0;
        strcpy(attr.field_14, "Audio TTY Input Thread");
        *(Unk_Thread*)&s_thread = CreateThread(&attr, (Unk_ThreadEntry)sub_072d5d0, this);
        g_162c043 = true;
    }
    m_initialized = true;
    return 0;
}

// @func 0x0072d5e0
// INFERRED: Shutdown (caller GameCloseInternal).
U32 AudioTty::Shutdown()
{
    if (!m_initialized)
        return kAudioTtyErrState;
    sub_0c82720(&s_thread);
    DestroySemaphore(&s_semIn);
    DestroySemaphore(&s_semOut);
    m_initialized = false;
    return 0;
}

// @func 0x0072d630
const char* AudioTty::GetLine()
{
    if (!m_initialized || !g_162c043)
        return NULL;
    if (!TryWait(&s_semIn))
        return NULL;
    RECON_ASSERT(strlen(m_szLineInBuffer) < AUDIO_TTY_LINE_BUFFER_SIZE,
                 "strlen(m_szLineInBuffer) < AUDIO_TTY_LINE_BUFFER_SIZE", s_file, "GetLine", 0xae);
    strcpy(m_szLineOut, m_szLineInBuffer);
    Post(&s_semIn);
    return m_szLineOut;
}

// @func 0x0072d6e0
// Empty; no callers or table references found.
void AudioTty::sub_072d6e0()
{
}
