// streaming-state.cpp
//
// TU 1185, 5 functions, 0x00a5a4c0 .. 0x00a5a763.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/streaming-state.cpp
//
// What it is: a small record of the streaming systems registered for a frame
// (Unk_StreamingState, unk/ndlib-io.h Section D.7): up to
// kMaxStreamingSystems (8) {id, value} entries and m_numStreamingSystems.
// Users: savemanager.cpp, movie-player.cpp and package-mgr.cpp reset it;
// texture-mgr.cpp registers itself and queries sub_0a5a750 (non-zero when no
// system is registered).
//
// Names from strings: RegisterStreamingSystem (assert function text),
// m_numStreamingSystems, kMaxStreamingSystems (assert expression).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-io.h"

// @func 0x00a5a4c0 sym=_ZL11sub_0a5a4c0PcmPKcz
// @func 0x00a5a580 sym=_ZL11sub_0a5a580PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5a4c0, sub_0a5a580)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/streaming-state.cpp";

static_assert(sizeof(Unk_StreamingState) == 0x44, "streaming state is 0x44 bytes");

// @func 0x00a5a6a0
// Reset: clear every entry's value (the ids stay) and the count.
void Unk_StreamingState::sub_0a5a6a0()
{
    for (int32_t i = 0; i < kMaxStreamingSystems; i++)
        field_00[i].field_04 = 0;
    m_numStreamingSystems = 0;
}

// @func 0x00a5a6e0
void Unk_StreamingState::RegisterStreamingSystem(int32_t id)
{
    RECON_ASSERT(m_numStreamingSystems < kMaxStreamingSystems, "m_numStreamingSystems < kMaxStreamingSystems",
                 s_file, "RegisterStreamingSystem", 0x16);
    int32_t i = m_numStreamingSystems++;
    field_00[i].field_00 = id;
    field_00[i].field_04 = 0;
}

// @func 0x00a5a750
// 0x70000000 when no streaming system is registered, else 0 (meaning of the
// value UNRESOLVED; texture-mgr.cpp only tests it against 0).
Unk_StreamingStateFlags Unk_StreamingState::sub_0a5a750() const
{
    Unk_StreamingStateFlags result;
    result.m_value = m_numStreamingSystems == 0 ? 0x70000000 : 0;
    return result;
}
