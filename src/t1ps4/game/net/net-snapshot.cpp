// t1ps4/src/game/net/net-snapshot.cpp (TU 434, 0x4076c0..0x409e21, 23 functions; 15 reconstructed).
// Reconstruction by o55-gnet-2.  Path, GetAnimArtGroup, PreparseAddAnimCmd, m_numAnimCommands
// and kMaxAnimCommands from the assert strings.
//
// The net snapshot of a character (Unk_NetSnapshot, unk/game-net.h): constructor, the
// animation state block and its bit-stream read/write, the anim command list (adders and the
// player that hands each command to a visitor), and the art-group lookup.
//
// Not reconstructed (claims released, notes in the report):
//   0x4083a0  the anim command parser 'Preparse' (4.5 KB; dictionary / anim lookups).
//   0x407e30  925 bytes, 16 callees with unresolved roles.
//   0x4097d0, 0x409880, 0x409930, 0x409a90, 0x4099e0, 0x409c90: command adders (types 3, 4, 9,
//             5, 7, 6) that copy fields of a stack command the function never writes; the
//             source shape that produces those copies is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"    // Unk_BitStream, Unk_PosRot
#include "unk/ndlib-io.h"      // g_1754d68, sub_0a583f0
#include "unk/bound-frame.h"
#include "unk/game-net.h"

#define NET_SNAPSHOT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-snapshot.cpp"

static_assert(offsetof(Unk_NetSnapshot, m_numAnimCommands) == 0x1d18, "Unk_NetSnapshot layout");
static_assert(offsetof(Unk_NetSnapshot, field_3e0) == 0x3e0, "Unk_NetSnapshot layout");
static_assert(sizeof(Unk_NetAnimState) == 0x90, "Unk_NetAnimState size");

// High-water mark of m_numAnimCommands: g_15dd548 (unk/game-net.h).

// @func 0x004076c0
// GetAnimArtGroup [N assert]: package item of art group `artGroup` (< kNumAnimArtGroups = 8)
// of net anim group `netAnimGroup` (< DC::kNetAnimGroupNumGroups = 3).
// The original builds the table as a guarded function-local static (guard 0x15dd540, table
// 0x15dd4e0); this constant table has no guard.
void* GetAnimArtGroup(U32 netAnimGroup, U32 artGroup)
{
    static const StringId32 s_artGroups[3][8] = {
        {0x41b42e4d, 0x7b7878ff, 0x6c7a99e0, 0x0ccbb25e, 0xb4802036, 0x90d9cf27, 0xd80c197a, 0},
        {0x1c6cd3e7, 0x0ccbb25e, 0xb4802036, 0x90d9cf27, 0, 0, 0, 0},
        {0x49a84006, 0x09d0a61e, 0x64cd6588, 0, 0, 0, 0, 0},
    };
    if (!(netAnimGroup < 3))
        RECON_ASSERT_FAIL("netAnimGroup < DC::kNetAnimGroupNumGroups", NET_SNAPSHOT_FILE, "GetAnimArtGroup", "",
                          0x2c);
    if (!(artGroup < 8))
        RECON_ASSERT_FAIL("artGroup < kNumAnimArtGroups", NET_SNAPSHOT_FILE, "GetAnimArtGroup", "", 0x2d);
    return sub_0a583f0(&g_1754d68, s_artGroups[netAnimGroup][artGroup], NULL);
}

// @func 0x00407800
Unk_NetSnapshot::Unk_NetSnapshot()
    : field_00(0), field_02(0), field_04(0), field_08(0), field_10(0),
      field_290(_mm_setzero_ps()),
      field_31c(),
      m_dir(_mm_setzero_ps()), m_yaw(0.0f), field_3b4(0), m_mode(0), pad_3bc(0),
      field_3c0(0), field_3c4(-1), field_3d8(0),
      field_470(_mm_setzero_ps()), field_480(_mm_setzero_ps()), field_490(0)
{
}

// @func 0x00407940
Unk_NetAnimState::Unk_NetAnimState()
    : field_48(0), field_49(0), field_4c(1), field_50(0.0f), field_54(0), field_58(0),
      field_80(false), field_81(false)
{
    *(__m128*)field_60.pos = _mm_setzero_ps();
    *(__m128*)field_60.rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    memset(m_anim, 0, 0x40);        // m_anim, field_20, field_30 (one 32-byte clear pair [V])
    memset(field_40, 0xff, 8);
}

// @func 0x004079a0
// Read the block from a bit stream (counterpart of sub_0407c80).
void Unk_NetAnimState::sub_04079a0(Unk_BitStream* bs)
{
    for (int i = 0; i < 8; i++) {
        m_anim[i] = bs->sub_0bfe560(7);
        bs->sub_0bff980(&field_20[i]);
        bs->sub_0bff980(&field_30[i]);
        bs->sub_0bff940(&field_40[i]);
    }
    bs->sub_0bff940(&field_48);
    bs->sub_0bff960(&field_49);
    field_4c = bs->sub_0bfe560(1);
    bool has54 = false;
    bs->sub_0bff920(&has54);
    if (has54)
        bs->sub_0c00d50(&field_54);
    bool has58 = false;
    bs->sub_0bff920(&has58);
    if (has58) {
        bs->sub_0c00d50(&field_58);
        bs->sub_0c008c0(&field_60);
    }
    field_50 = (float)bs->sub_0bfe560(3) / 7.0f;
    bs->sub_0bff920(&field_80);
    bs->sub_0bff920(&field_81);
    bs->sub_0bff920(&field_82);
    bs->sub_0bff920(&field_83);
    const U32 bits = bs->sub_0bfe560(2);
    field_84 = bits;
    field_88 = 0.0f;
    if ((bits & 3) == 0)
        bs->sub_0bffa00(&field_88);
}

// @func 0x00407c80
// Write the block to a bit stream.
void Unk_NetAnimState::sub_0407c80(Unk_BitStream* bs)
{
    for (int i = 0; i < 8; i++) {
        bs->sub_0bfe4b0(m_anim[i], 7, true);
        bs->sub_0bfe8b0(field_20[i]);
        bs->sub_0bfe8b0(field_30[i]);
        bs->sub_0bfe770(field_40[i]);
    }
    bs->sub_0bfe770(field_48);
    bs->sub_0bfe810(field_49);
    bs->sub_0bfe4b0(field_4c, 1, true);
    const U32 v54 = field_54;
    bs->sub_0bfe6b0(v54 != 0);
    if (v54 != 0)
        bs->sub_0c00d40(field_54);
    const U32 v58 = field_58;
    bs->sub_0bfe6b0(v58 != 0);
    if (v58 != 0) {
        bs->sub_0c00d40(field_58);
        bs->sub_0bffb90(&field_60);
    }
    bs->sub_0bfe4b0((U32)(field_50 * 7.0f), 3, true);
    bs->sub_0bfe6b0(field_80);
    bs->sub_0bfe6b0(field_81);
    bs->sub_0bfe6b0(field_82);
    bs->sub_0bfe6b0(field_83);
    bs->sub_0bfe4b0(field_84, 2, true);
    if (field_84 == 0)
        bs->sub_0bff020(field_88);
}

// @func 0x004081d0
// Slot 0 of the command player: reset the frame and the stop flag.
// UNRESOLVED: the original passes 0 in esi to sub_0a7b8e0, which unk/bound-frame.h declares
// with one parameter.
void Unk_NetAnimCmdPlayer::Reset()
{
    Unk_NetBoundFrame2 frame;
    field_10 = frame.Get();
    m_stop = false;
}

// @func 0x00408210
// Play the snapshot's anim commands through the player's slots, by command type.
void Unk_NetAnimCmdPlayer::sub_0408210(const Unk_NetSnapshot* pSnapshot, const void* pUnused, U32 a, U32 b)
{
    (void)pUnused;
    Reset();
    field_08 = a;
    field_0c = b;
    for (I64 i = 0; i < pSnapshot->m_numAnimCommands; i++) {
        if (m_stop)
            return;
        const Unk_NetAnimCmd& c = pSnapshot->m_animCommands[i];
        switch (c.m_type) {
        case 0:  vf_08(c.m_id, c.m_0c, c.m_08, c.m_14, c.m_10); break;
        case 1:  vf_10(c.m_id, c.m_0c, c.m_08, c.m_14, c.m_10); break;
        case 2:  vf_18(c.m_ptr, c.m_08, c.m_10); break;
        case 3:  vf_20(c.m_08); break;
        case 4:  vf_28(c.m_08); break;
        case 5:  vf_38(c.m_id, c.m_08); break;
        case 6:  vf_40(); break;
        case 7:  vf_48(); break;
        case 8:  vf_50(c.m_ptr, c.m_08, c.m_10, c.m_14); break;
        case 9:  vf_30(c.m_08); break;
        case 10: vf_58(c.m_08, c.m_id, c.m_14); break;
        }
    }
}

// Inlined PreparseAddAnimCmd: the next free command (asserting there is one), and the
// count update with the high-water mark.
static inline Unk_NetAnimCmd* Unk_BeginAnimCmd(Unk_NetSnapshot* s)
{
    if (!((U32)s->m_numAnimCommands < 0xc4))
        RECON_ASSERT_FAIL("m_numAnimCommands < kMaxAnimCommands", NET_SNAPSHOT_FILE, "PreparseAddAnimCmd", "",
                          0x31f);
    return &s->m_animCommands[s->m_numAnimCommands];
}
static inline void Unk_EndAnimCmd(Unk_NetSnapshot* s)
{
    const I32 n = s->m_numAnimCommands + 1;
    s->m_numAnimCommands = n;
    g_15dd548 = g_15dd548 >= n ? g_15dd548 : n;
}

// @func 0x00409550
// Add a type-2 command.  No callers (out-of-line copy).
void Unk_NetSnapshot::sub_0409550(const void* p, U32 b, float f)
{
    Unk_NetAnimCmd* c = Unk_BeginAnimCmd(this);
    c->m_ptr = p;
    c->m_08 = b;
    c->m_10 = f;
    c->m_type = 2;
    Unk_EndAnimCmd(this);
}

// @func 0x00409610
// Add a type-0 command.  No callers (out-of-line copy).
void Unk_NetSnapshot::sub_0409610(U32 a, U32 b, U32 c, U32 d, float f)
{
    Unk_NetAnimCmd* cmd = Unk_BeginAnimCmd(this);
    cmd->m_id = a;
    cmd->m_08 = c;
    cmd->m_0c = b;
    cmd->m_10 = f;
    cmd->m_14 = d;
    cmd->m_type = 0;
    Unk_EndAnimCmd(this);
}

// @func 0x004096f0
// Add a type-1 command.  No callers (out-of-line copy).
void Unk_NetSnapshot::sub_04096f0(U32 a, U32 b, U32 c, U32 d, float f)
{
    Unk_NetAnimCmd* cmd = Unk_BeginAnimCmd(this);
    cmd->m_id = a;
    cmd->m_08 = c;
    cmd->m_0c = b;
    cmd->m_10 = f;
    cmd->m_14 = d;
    cmd->m_type = 1;
    Unk_EndAnimCmd(this);
}

// @func 0x00409b50
// Add a type-10 command.  No callers (out-of-line copy).
void Unk_NetSnapshot::sub_0409b50(U32 a, U32 b, U32 c)
{
    Unk_NetAnimCmd* cmd = Unk_BeginAnimCmd(this);
    cmd->m_id = b;
    cmd->m_08 = a;
    cmd->m_14 = c;
    cmd->m_type = 10;
    Unk_EndAnimCmd(this);
}

// @func 0x00409c00
// PreparseAddAnimCmd [N assert]: append a copy of a command.  No callers (out-of-line copy).
void Unk_NetSnapshot::PreparseAddAnimCmd(const Unk_NetAnimCmd& cmd)
{
    Unk_NetAnimCmd* c = Unk_BeginAnimCmd(this);
    *c = cmd;
    Unk_EndAnimCmd(this);
}

// @func 0x00409d40
// Add a type-8 command.  No callers (out-of-line copy).
void Unk_NetSnapshot::sub_0409d40(const void* p, U32 b, U32 c, float f)
{
    Unk_NetAnimCmd* cmd = Unk_BeginAnimCmd(this);
    cmd->m_ptr = p;
    cmd->m_08 = b;
    cmd->m_10 = f;
    cmd->m_14 = c;
    cmd->m_type = 8;
    Unk_EndAnimCmd(this);
}

// @func 0x00409e10
// Player slot +0x18 (type 2): empty default.
void Unk_NetAnimCmdPlayer::vf_18(const void* p, U32 b, float f)
{
    (void)p; (void)b; (void)f;
}

// @func 0x00409e20
// Player slot +0x50 (type 8): empty default.
void Unk_NetAnimCmdPlayer::vf_50(const void* p, U32 b, float f, U32 d)
{
    (void)p; (void)b; (void)f; (void)d;
}
