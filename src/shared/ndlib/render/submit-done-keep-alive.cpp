// submit-done-keep-alive.cpp
//
// TU 1251 (0xabb690..0xabbcbc, 7 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/submit-done-keep-alive.cpp
//
// The GPU driver wants sceGnmSubmitDone at regular intervals.  The render submission
// thread calls it after each submit and records the time; the "SubmitDone Keep-Alive"
// [string] thread (s_submitDoneThread [N]) wakes every 100 ms and calls it itself when
// more than a second has passed without one.
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"    // RECON_ASSERT
#include "unk/startup.h"   // g_1b76778 (TSC at start), g_153d958 (TSC frequency)
#include "../../corelib/system/platform/thread-ps4.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/submit-done-keep-alive.cpp";

int sub_0e08ff0();   // thunk to libSceGnmDriver::sceGnmSubmitDone

static Unk_Thread    s_submitDoneThread;        // 0x179fde0 [N]
static volatile bool s_exit;                    // 0x179fdf0
static float         s_lastSubmitTime = -1.0f;  // 0x1525fd0 seconds since start

// Seconds since start from the time-stamp counter.
static inline float Unk_SecondsSinceStart()
{
    const uint64_t start = g_1b76778;
    const uint64_t elapsed = __builtin_ia32_rdtsc() - start;
    const uint64_t freq = g_153d958;
    const uint64_t secs = elapsed / freq;
    return (float)secs + (float)(elapsed - secs * freq) / (float)freq;
}

// @func 0x00abb690 sym=_ZL11sub_0abb690PcmPKcz
// @func 0x00abb750 sym=_ZL11sub_0abb750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0abb690, sub_0abb750)

// @func 0x00abb870
// INFERRED: submit done and record the time (caller PerformSubmissionThread).
void sub_0abb870()
{
    sub_0e08ff0();
    s_lastSubmitTime = Unk_SecondsSinceStart();
}

// @func 0x00abba30
// Keep-alive thread entry.
static void* sub_0abba30(void* /*arg*/)
{
    while (!s_exit) {
        sub_0c823f0(100);
        if (Unk_SecondsSinceStart() > s_lastSubmitTime + 1.0f) {
            sub_0e08ff0();
            s_lastSubmitTime = Unk_SecondsSinceStart();
        }
    }
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x00abb930
void SpawnSubmitDoneKeepAliveThread()
{
    RECON_ASSERT(!sub_0c82090(&s_submitDoneThread), "!s_submitDoneThread.IsValid()", s_file,
                 "SpawnSubmitDoneKeepAliveThread", 0x33);
    Unk_ThreadAttr attr;
    attr.field_00 = 0x8000;
    attr.field_08 = 699;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 1;
    strcpy(attr.field_14, "SubmitDone Keep-Alive");
    s_exit = false;
    s_submitDoneThread = CreateThread(&attr, sub_0abba30, NULL);
    RECON_ASSERT(sub_0c82090(&s_submitDoneThread), "s_submitDoneThread.IsValid()", s_file,
                 "SpawnSubmitDoneKeepAliveThread", 0x3b);
}

// @func 0x00abbc00
void TerminateSubmitDoneKeepAliveThread()
{
    RECON_ASSERT(sub_0c82090(&s_submitDoneThread), "s_submitDoneThread.IsValid()", s_file,
                 "TerminateSubmitDoneKeepAliveThread", 0x42);
    s_exit = true;
    Join(&s_submitDoneThread);
    sub_0c82720(&s_submitDoneThread);
    RECON_ASSERT(!sub_0c82090(&s_submitDoneThread), "!s_submitDoneThread.IsValid()", s_file,
                 "TerminateSubmitDoneKeepAliveThread", 0x4d);
}

// @func 0x00abbcb0
// INFERRED: is the keep-alive thread running.
bool sub_0abbcb0()
{
    return sub_0c82090(&s_submitDoneThread);
}
