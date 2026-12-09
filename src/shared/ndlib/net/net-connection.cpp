// net-connection.cpp
//
// TU 1028 (0x997080..0x997832, 11 functions).  Reconstruction by o55-ndnet-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-connection.cpp
//
// Abstract sequenced connection (class name UNRESOLVED; Unk_NetConnection in
// unk/sce-net.h).  Each sent packet carries an 11-bit sequence number, the low 10 bits
// of the newest received sequence number and a 32-bit history of received packets.
// A notify record per sent packet is queued until the peer's acknowledgement reaches
// it; it is then handed to the acknowledged (+0x18) or lost (+0x20) virtual and freed.
// Times are seconds: the frame counter of g_1524a70.field_18->field_120 / 300.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"       // RECON_ASSERT
#include "unk/startup.h"      // g_1524a70, sub_0c84610
#include "unk/process.h"      // Unk_1524a70_18, Clock
#include "unk/msg.h"          // sub_0c84640, sub_0c84ff0
#include "unk/ndlib-util.h"   // Unk_BitStream
#include "unk/sce-net.h"      // Unk_NetConnection

#include <stdint.h>
#include <stddef.h>

typedef uint32_t U32;
typedef int32_t  I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-connection.cpp";

enum {
    kSequenceBits = 11,     // sequence number on the wire
    kAckBits      = 10,     // acknowledged sequence number on the wire
    kWindow       = 31,     // unacknowledged packets before the window is full
};

static inline float Unk_GetTime()
{
    return g_1524a70.field_18->field_120.m_frame / 300.0f;
}

// Only reset checks the clock block (it also runs from the constructor).
static inline float Unk_GetTimeChecked()
{
    return g_1524a70.field_18 ? g_1524a70.field_18->field_120.m_frame / 300.0f : 0.0f;
}

// Widen a truncated sequence number to the one nearest above `prev`.
static inline U32 Unk_WidenSequence(U32 prev, U32 low, U32 bits)
{
    const U32 seq = (prev & ~((1u << bits) - 1)) | low;
    return seq < prev ? seq + (1u << bits) : seq;
}

// @func 0x00997080 sym=_ZL11sub_0997080PcmPKcz
// @func 0x00997140 sym=_ZL11sub_0997140PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0997080, sub_0997140)

// INFERRED: zero-init of an 0x10-byte record {U32; pointer} (only caller 0x997f50, in
// net-event-connection.cpp).  Type UNRESOLVED.
struct Unk_997260 {
    U32   field_00;
    void* field_08;
};

// @func 0x00997260
void sub_0997260(Unk_997260* p)
{
    p->field_00 = 0;
    p->field_08 = NULL;
}

// @func 0x00997270 sym=_ZN17Unk_NetConnectionC2Ev
Unk_NetConnection::Unk_NetConnection()
    : m_pHead(NULL)
{
    sub_0997310();
}

// @func 0x00997310
// Reset: report every queued packet as lost, then clear the state.
void Unk_NetConnection::sub_0997310()
{
    while (m_pHead) {
        Unk_NetPacketNotify* notify = m_pHead;
        vf_20(notify);
        m_pHead = notify->m_pNext;
        delete notify;
    }
    m_sequence = 0;
    m_remoteSequence = 0;
    field_10 = 0;
    m_ackBits = 0;
    m_highestAckedSequence = 0;
    for (U32 i = 0; i < 32; i++)
        field_1c[i] = 0;
    field_9c = 0;
    m_lastSendTime = 0.0f;
    m_lastRecvTime = Unk_GetTimeChecked();
    m_lostCount = 0;
    m_ackedCount = 0;
    field_b4 = 0;
    field_b8 = 0;
    m_name[0] = '\0';
    m_pHead = NULL;
    m_pTail = NULL;
}

// @func 0x009973e0
// True when nothing was received for longer than `timeout` seconds (and something was).
bool Unk_NetConnection::sub_09973e0(float timeout) const
{
    const float last = m_lastRecvTime;
    return Unk_GetTime() - last > timeout && last != 0.0f;
}

// @func 0x00997430
// Write the header of the next packet.  With a full window the header is written with
// the flag clear and no sequence number is consumed.  Always true.
bool Unk_NetConnection::sub_0997430(Unk_BitStream* bs)
{
    if (m_sequence - m_highestAckedSequence >= kWindow) {
        sub_0c84610(2);
        sub_0c84640("%s window full\n", m_name);
        sub_09975a0(bs, false);
        return true;
    }
    m_sequence++;
    sub_09975a0(bs, true);
    field_1c[m_sequence & 31] = m_remoteSequence;
    m_lastSendTime = Unk_GetTime();
    Unk_NetPacketNotify* notify = vf_00();
    notify->packetSequenceNumber = m_sequence;
    if (m_pHead)
        m_pTail->m_pNext = notify;
    else
        m_pHead = notify;
    m_pTail = notify;
    notify->m_pNext = NULL;
    notify->m_data = field_a0;
    vf_10(bs, notify);
    return true;
}

// @func 0x00997580
// True when more than `window` (clamped to 0..30) packets are unacknowledged.
bool Unk_NetConnection::sub_0997580(I32 window) const
{
    I32 n = window < 0 ? 0 : window;
    if (n > kWindow - 1)
        n = kWindow - 1;
    return (U32)n < m_sequence - m_highestAckedSequence;
}

// @func 0x009975a0
// Header bits: flag, sequence (11 bits), acknowledged sequence (10 bits), history.
void Unk_NetConnection::sub_09975a0(Unk_BitStream* bs, bool flag) const
{
    bs->sub_0bfe6b0(flag);
    bs->sub_0bfe4b0(m_sequence, kSequenceBits, false);
    bs->sub_0bfe4b0(m_remoteSequence, kAckBits, false);
    bs->sub_0bfeb40(m_ackBits);
}

// @func 0x009975f0
// Read a packet: header, then the payload through the +0x08 virtual.
bool Unk_NetConnection::sub_09975f0(Unk_BitStream* bs)
{
    m_lastRecvTime = Unk_GetTime();
    if (!ReadPacketHeader(bs))
        return false;
    vf_08(bs);
    field_fc = true;
    return true;
}

// @func 0x00997650
// Read and apply a packet header.  Returns false for a stale or out-of-window packet,
// else whether it is a new packet with the flag set.
bool Unk_NetConnection::ReadPacketHeader(Unk_BitStream* bs)
{
    bool flag;
    bs->sub_0bff920(&flag);
    const U32 seqLow = bs->sub_0bfe560(kSequenceBits);
    const U32 ackLow = bs->sub_0bfe560(kAckBits);
    U32 ackBits;
    bs->sub_0bff9c0(&ackBits);

    const U32 prevRemote = m_remoteSequence;
    const U32 remote = Unk_WidenSequence(prevRemote, seqLow, kSequenceBits);
    const U32 shift = remote - prevRemote;
    if (shift > 31)
        return false;

    const U32 prevAcked = m_highestAckedSequence;
    const U32 acked = Unk_WidenSequence(prevAcked, ackLow, kAckBits);
    if (acked > m_sequence)
        return false;

    m_ackBits = (m_ackBits << shift) | (U32)(remote != prevRemote && flag);

    const U32 numAcked = acked - prevAcked;
    if (numAcked >= 32) {
        // UNRESOLVED: what this channel-0x16 pair reports (no text in the final build).
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
    }
    for (U32 i = 0; i < numAcked; i++) {
        Unk_NetPacketNotify* notify = m_pHead;
        m_pHead = notify->m_pNext;
        RECON_ASSERT(notify->packetSequenceNumber == m_highestAckedSequence + i + 1,
                     "notify->packetSequenceNumber == m_highestAckedSequence + i + 1",
                     s_file, "ReadPacketHeader", 0x97);
        if (ackBits & (1u << (numAcked - 1 - i))) {
            vf_18(notify);
            m_ackedCount++;
        } else {
            vf_20(notify);
            m_lostCount++;
        }
        delete notify;
    }
    m_highestAckedSequence = acked;
    m_remoteSequence = remote;
    return remote != prevRemote && flag;
}
