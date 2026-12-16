// t1ps4/src/game/net/net-event/net-event-character-move.cpp (TU 451, 0x4230b0..0x426ca5,
// 33 functions; 25 reconstructed).  Reconstruction by o55-gnet-2.  Path from the assert strings.
//
// Character-move net events (unk/game-net.h): a base event (vtable 0x14b3838) carrying the
// move header (time, flags, object id, mode, optional values) and two subclasses: type 0xd
// (anim command bits, animation state block, frame, two vectors) and type 0xe (bits, ids).
// Class names INFERRED from the 'NetEventCharacterMove - ...' messages of this file.
//
// Not reconstructed (claims released): 0x423400 FillAnimCmdBitStream (7.6 KB), the execute
// slots 0x425400 (type 0xd) and 0x426340 (type 0xe), and the senders 0x4257e0, 0x425b60,
// 0x425f30, 0x4266b0, 0x426af0 (large, with many unresolved callees).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"     // Unk_BitStream
#include "unk/startup.h"        // g_156a480
#include "unk/game-net.h"

void operator delete(void* p) noexcept;

static_assert(offsetof(Unk_NetEventCharMove_d, field_378) == 0x378, "type 0xd layout");
static_assert(offsetof(Unk_NetEventCharMove_e, field_132) == 0x132, "type 0xe layout");

// @func 0x004230b0
// Empty; no callers or table references (role UNRESOLVED).
void sub_04230b0()
{
}

// @func 0x004230c0
// Empty; no callers or table references (role UNRESOLVED).
void sub_04230c0()
{
}

// @func 0x004230d0
// Base constructor: event header (type, delivery 2, one reference, flags 1/1/0) and a
// cleared move header (0x39 bytes from +0x14, then +0x50..+0x5b).
Unk_NetEventCharMove::Unk_NetEventCharMove(U8 type)
{
    field_09 = 2;
    m_type = type;
    m_refCount = 1;
    field_0b = true;
    field_0c = true;
    m_sendToObjectOwner = false;
    field_50 = 0;
    *(U64*)&field_54 = 0;
    memset(&m_time, 0, 0x39);
}

// @func 0x00423120
// Slot +0x38: true once the clock (frames / 300) is more than one unit past m_time.
bool Unk_NetEventCharMove::vf_38()
{
    return (float)g_156a480->field_250 / 300.0f > m_time + 1.0f;
}

// @func 0x00423150
// Slot +0x10: read the move header.
void Unk_NetEventCharMove::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00ed0(&m_time);
    field_18 = bs->sub_0bfe560(14);
    // Q14: two calls (merged by the compiler) keep the branch of 0x42317f; a ?: width is a cmov.
    if (field_18 & 1)
        field_1c = bs->sub_0bfe560(13);
    else
        field_1c = bs->sub_0bfe560(32);
    field_20 = bs->sub_0bfe560(5);
    if (field_20 - 1 <= 2) {
        bs->sub_0bffa00(&field_28);
        bs->sub_0c00cb0(&field_30);
        if (field_18 & 1)
            field_2c = bs->sub_0bfe560(3);
    }
    bs->sub_0bff9c0(&field_24);
    bool has44;
    bs->sub_0bff920(&has44);
    m_flag0 = has44;
    if (has44) {
        field_44 = (float)bs->sub_0bfe560(8) / 255.0f;
        field_48 = (float)bs->sub_0bfe560(8) / 255.0f;
    }
    bs->sub_0bff920(&field_4c);
    if (field_4c) {
        bs->sub_0bff9c0(&field_50);
        bs->sub_0bffa00(&field_54);
        bs->sub_0bffa00(&field_58);
    }
}

// @func 0x00423290
// Slot +0x18: write the move header.
void Unk_NetEventCharMove::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d70(m_time);
    bs->sub_0bfe4b0(field_18, 14, true);
    // Q14: as in vf_10, two calls keep the branch of 0x4232cc.
    if (field_18 & 1)
        bs->sub_0bfe4b0(field_1c, 13, true);
    else
        bs->sub_0bfe4b0(field_1c, 32, true);
    bs->sub_0bfe4b0(field_20, 5, true);
    if (field_20 - 1 <= 2) {
        bs->sub_0bff020(field_28);
        bs->sub_0c00c40(field_30);
        if (field_18 & 1)
            bs->sub_0bfe4b0(field_2c, 3, true);
    }
    bs->sub_0bfeb40(field_24);
    bs->sub_0bfe6b0(m_flag0);
    if (m_flag0) {
        bs->sub_0bfe4b0((U32)(field_44 * 255.0f + 0.5f), 8, true);
        bs->sub_0bfe4b0((U32)(255.0f * field_48 + 0.5f), 8, true);
    }
    bs->sub_0bfe6b0(field_4c);
    if (field_4c) {
        bs->sub_0bfeb40(field_50);
        bs->sub_0bff020(field_54);
        bs->sub_0bff020(field_58);
    }
}

// @func 0x004251c0
// Empty; no callers or table references (role UNRESOLVED).
void sub_04251c0()
{
}

// @func 0x004251d0
Unk_NetEventCharMove_d::Unk_NetEventCharMove_d()
    : Unk_NetEventCharMove(0xd)
{
    memset(&field_350, 0, 0x25);
    field_378 = 0.0f;
}

// @func 0x00425260
// Slot +0x10 (type 0xd).
void Unk_NetEventCharMove_d::vf_10(Unk_BitStream* bs)
{
    Unk_NetEventCharMove::vf_10(bs);
    m_numBits = bs->sub_0bfe560(12);
    bs->sub_0bffad0(m_data, m_numBits);
    if (field_20 - 11 <= 1)
        sub_037cf60(bs, &field_2f0.Get());
    bs->sub_0bffb70((U32*)&field_370);
    field_260.sub_04079a0(bs);
    m_flag1 = bs->sub_0bfe560(1) != 0;
    bs->sub_0bff940(&field_374);
    bs->sub_0c00b40(&field_350);
    bs->sub_0c00b40(&field_360);
    bs->sub_0bffa00(&field_378);
}

// @func 0x00425330
// Slot +0x18 (type 0xd).
void Unk_NetEventCharMove_d::vf_18(Unk_BitStream* bs)
{
    Unk_NetEventCharMove::vf_18(bs);
    bs->sub_0bfe4b0(m_numBits, 12, true);
    bs->sub_0bff2f0(m_data, m_numBits);
    if (field_20 - 11 <= 1)
        sub_037cdc0(bs, &field_2f0.Get());
    bs->sub_0bff910(&field_370);
    field_260.sub_0407c80(bs);
    bs->sub_0bfe4b0(m_flag1, 1, true);
    bs->sub_0bfe770(field_374);
    bs->sub_0c00250(field_350);
    bs->sub_0c00250(field_360);
    bs->sub_0bff020(field_378);
}

// @func 0x00425e50
// Slot +0x50 (type 0xd): when this machine has a player tracker, the process of the first
// of the 8 trackers whose slot +0x18 is false and whose handle resolves; NULL otherwise.
Process* Unk_NetEventCharMove_d::vf_50()
{
    Process* p = NULL;
    if (GetMeNetPlayerTracker(g_15d5d40, 0)) {
        for (U32 i = 0; i < 8; i++) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (t && !Unk_NetVSlot<bool (*)(Unk_NetPlayerTracker*)>(t, 0x18)(t)) {
                p = Unk_ProcessFromHandle(t->field_08, t->field_10);
                if (p)
                    break;
            }
        }
    }
    return p;
}

// @func 0x00426190
Unk_NetEventCharMove_e::Unk_NetEventCharMove_e()
    : Unk_NetEventCharMove(0xe)
{
    field_128 = 0;
    field_12c = -1;
    field_130 = false;
    field_132 = 0;
}

// @func 0x00426200
// Slot +0x10 (type 0xe).
void Unk_NetEventCharMove_e::vf_10(Unk_BitStream* bs)
{
    Unk_NetEventCharMove::vf_10(bs);
    m_numBits = bs->sub_0bfe560(12);
    bs->sub_0bffad0(m_data, m_numBits);
    bs->sub_0bff9a0(&field_132);
    bs->sub_0bff920(&field_130);
    bool flag3;
    bs->sub_0bff920(&flag3);
    m_flag3 = flag3;
    bs->sub_0c00d50(&field_128);
    field_12c = bs->sub_0bfe560(2) - 1;
}

// @func 0x004262a0
// Slot +0x18 (type 0xe).
void Unk_NetEventCharMove_e::vf_18(Unk_BitStream* bs)
{
    Unk_NetEventCharMove::vf_18(bs);
    bs->sub_0bfe4b0(m_numBits, 12, true);
    bs->sub_0bff2f0(m_data, m_numBits);
    bs->sub_0bfe9f0(field_132);
    bs->sub_0bfe6b0(field_130);
    bs->sub_0bfe6b0(m_flag3);
    bs->sub_0c00d40(field_128);
    bs->sub_0bfe4b0(field_12c + 1, 2, true);
}

// @func 0x00426a50
// Slot +0x50 (type 0xe): the process of the object with id field_1c (net game manager).
Process* Unk_NetEventCharMove_e::vf_50()
{
    const Unk_ProcessHandle* h = sub_03f5870(g_15d5d40, field_1c);
    if (!h)
        return NULL;
    // Q14: the id is read only after the record test (0x426a79), as from the handle in memory.
    Unk_ProcessHandleRec* pRec = h->m_pRec;
    if (!pRec)
        return NULL;
    return Unk_ProcessFromHandle(pRec, h->m_id);
}

// @func 0x00426c10 sym=_ZN20Unk_NetEventCharMoveD2Ev
// @func 0x00426c20 sym=_ZN20Unk_NetEventCharMoveD0Ev
Unk_NetEventCharMove::~Unk_NetEventCharMove()
{
}

// @func 0x00426c30
void* Unk_NetEventCharMove::vf_48()
{
    return NULL;
}

// @func 0x00426c40
Process* Unk_NetEventCharMove::vf_50()
{
    return NULL;
}

// @func 0x00426c50 sym=_ZN22Unk_NetEventCharMove_dD2Ev
// @func 0x00426c60 sym=_ZN22Unk_NetEventCharMove_dD0Ev
Unk_NetEventCharMove_d::~Unk_NetEventCharMove_d()
{
}

// @func 0x00426c70
void* Unk_NetEventCharMove_d::vf_48()
{
    return m_data;
}

// @func 0x00426c80 sym=_ZN22Unk_NetEventCharMove_eD2Ev
// @func 0x00426c90 sym=_ZN22Unk_NetEventCharMove_eD0Ev
Unk_NetEventCharMove_e::~Unk_NetEventCharMove_e()
{
}

// @func 0x00426ca0
void* Unk_NetEventCharMove_e::vf_48()
{
    return m_data;
}
