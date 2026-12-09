// melee-behavior-eval-job.cpp
//
// TU 585 (0x5d1e30..0x5d2089, 2 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-behavior-eval-job.cpp
//
// The job that evaluated melee behaviours off the main thread is disabled in this build:
// KickMeleeBehaviorEvalJob [N] copies the parameters into the job and then asserts, and
// Gather [N assert func] only asserts.  Structure names are placeholders.
#include <stdint.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/bound-frame.h"   // BoundFrame

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-behavior-eval-job.cpp";

// One participant (0x90 bytes); field roles UNRESOLVED.
struct Unk_MeleeEvalSide
{
    U32        field_00;
    U32        field_04;
    U32        field_08;
    U32        field_0c;
    U16        field_10;
    U16        pad_12;
    U32        field_14;
    U32        field_18;
    U32        field_1c;
    U32        field_20;
    U32        field_24;
    U64        field_28;
    BoundFrame m_frame;    // +0x30
};

struct Unk_MeleeEvalParams
{
    Unk_MeleeEvalSide m_a;   // +0x000
    Unk_MeleeEvalSide m_b;   // +0x090
    U32   field_120;
    U32   field_124;
    U64   field_128;
    bool  field_130;
    U8    pad_131[7];
    U64   field_138;
    U8*   m_pBuffer;         // +0x140 [V] set to the job's own buffer
    U8    field_148[0x40];
};

struct Unk_MeleeEvalJob
{
    Unk_MeleeEvalParams m_params;   // +0x000
    U8                  m_buffer[1];   // +0x190
};

// Function-local statics of the original (initialised, never read here).
struct Unk_MeleeEvalStatic
{
    Unk_MeleeEvalStatic() {}
};
struct Unk_Id128
{
    U64 m_lo;
    U64 m_hi;
};
extern const Unk_Id128 g_10f8840;   // [V] 16 bytes of read-only data (not reproduced)

// @func 0x005d1e30
void KickMeleeBehaviorEvalJob(Unk_MeleeEvalJob* pJob, const Unk_MeleeEvalParams* pParams)
{
    static Unk_MeleeEvalStatic s_unused;
    static Unk_Id128 s_id = g_10f8840;
    (void)s_unused;
    (void)s_id;
    pJob->m_params = *pParams;
    pJob->m_params.m_pBuffer = pJob->m_buffer;
    RECON_ASSERT(false, "false", s_file, "KickMeleeBehaviorEvalJob", 0x27);
}

// @func 0x005d2050
// Gather [N assert func, line 0x84]: disabled.
void sub_05d2050()
{
    RECON_ASSERT(false, "false", s_file, "Gather", 0x84);
}
