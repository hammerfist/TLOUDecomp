// net-event-connection.cpp
//
// TU 1030 (0x997d50..0x999767, 16 functions).  Reconstruction by o55-ndnet-2.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-event-connection.cpp
//
// Sequenced connection (Unk_NetConnection, net-connection.cpp) that carries game
// events (class names UNRESOLVED; Unk_NetEventConnection in unk/sce-net.h).  Events
// are queued as 0x28-byte nodes:
//   * ordered events (Unk_NetEvent::field_09 == 0) get a send sequence number and wait
//     in the send list; a sent node moves to the packet's notify record and either
//     returns to the send list (lost) or is freed once every earlier one is
//     acknowledged;
//   * unordered events (field_09 1 / 2) are written once; type 1 is queued again when
//     its packet is lost.
// The receiver runs unordered events at once and ordered events in sequence order.
// Every node and event is allocated in allocator context 0x14 (INFERRED: the network
// context; the name is not in the image).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT, RECON_ASSERT_FAIL
#include "unk/startup.h"         // g_1524a70, sub_0c84610, Unk_AllocContext
#include "unk/process.h"         // sub_0a750c0, Unk_TypeRecordIsA
#include "unk/msg.h"             // sub_0c84640, sub_0c84ff0
#include "unk/memory.h"          // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/corelib-memory.h"  // sub_0c7cfe0, sub_0c7e290, sub_0c811e0
#include "unk/level.h"           // sub_0c81270
#include "unk/ndlib-util.h"      // Unk_BitStream
#include "unk/game-object.h"     // NdGameObject, g_1646278, sub_07e6460
#include "unk/gamelib-script.h"  // sub_07eaa10
#include "unk/sce-net.h"         // Unk_NetEventConnection, Unk_NetEvent, CreateNetEventByType

#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef uint32_t U32;
typedef int32_t  I32;
typedef uint16_t U16;
typedef uint8_t  U8;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-event-connection.cpp";

enum {
    kAllocNet      = 0x14,   // allocator context of every node and event [V]
    kMaxPacketBits = 0x2260, // stop adding events above this many bits [V]
    kSeqBits       = 7,      // ordered-event sequence number on the wire [V]
    kSeqWindow     = 0x40,   // ordered events sent ahead of the last acknowledged one [V]
    kDataCountBits = 4,      // number of 16-bit data words on the wire [V]
};

// INFERRED: the allocation of NDI_NEW-style new-expressions in context 0x14, align 8
// (sub_0c81270), written as a placement form so the constructor runs on the result.
struct Unk_NetNew {};
inline void* operator new(size_t size, Unk_NetNew)
{
    Unk_AllocContext ctx;
    ctx.field_00 = kAllocNet;
    return sub_0c81270(size, &ctx, 8);
}

// INFERRED: a delete-expression preceded by the allocator bookkeeping seen before every
// free in this TU: sub_0c7cfe0("", 0, "") and context 0x14 (UNRESOLVED: their exact
// meaning).  A macro because the operand is evaluated after the two calls.  The context
// is a temporary: every use has its own stack slot in the image.
static inline const Unk_AllocContext* Unk_CtxAddr(const Unk_AllocContext& ctx)
{
    return &ctx;
}
#define NET_DELETE(p)                                                \
    do {                                                             \
        sub_0c7cfe0("", 0, "");                                      \
        sub_0c7e290(Unk_CtxAddr(Unk_AllocContext{kAllocNet}));       \
        delete (p);                                                  \
    } while (0)

// Drop one queue reference of an event (CreateNetEventByType returns it with one).
static inline void Unk_ReleaseEvent(Unk_NetEvent* ev)
{
    if (--ev->m_refCount == 0)
        NET_DELETE(ev);
}

// UNRESOLVED: what this channel-0x16 pair reports (no text in the final build; the
// same pair follows protocol errors in net-connection.cpp).
static inline void Unk_NetError()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// Widen a 7-bit sequence number to the one nearest at or above `prev`.
static inline U32 Unk_WidenSeq(U32 prev, U32 low)
{
    const U32 seq = (prev & ~((1u << kSeqBits) - 1)) | low;
    return seq < prev ? seq + (1u << kSeqBits) : seq;
}

// Data words of a node: flag, then (if any) the data flag, count and words.
static inline void Unk_WriteNodeData(Unk_BitStream* bs, const Unk_NetEventNode* n)
{
    const bool hasData = n->m_count != 0;
    bs->sub_0bfe6b0(hasData);
    if (hasData) {
        bs->sub_0bfe6b0(n->field_1a != 0);
        const U32 count = n->m_count;
        bs->sub_0bfe4b0(count, kDataCountBits, true);
        for (U32 i = 0; i < count; i++)
            bs->sub_0bfe8b0(n->m_pData[i]);
    }
}

// @func 0x00997d50 sym=_ZL11sub_0997d50PcmPKcz
// @func 0x00997e10 sym=_ZL11sub_0997e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0997d50, sub_0997e10)

// @func 0x00997f30 sym=_ZN16Unk_NetEventNodeC2Ev
Unk_NetEventNode::Unk_NetEventNode()
    : m_pData(NULL), m_count(0)
{
}

// @func 0x00997f40 sym=_ZN16Unk_NetEventNodeD2Ev
Unk_NetEventNode::~Unk_NetEventNode()
{
    delete[] m_pData;
}

// @func 0x00997f50 sym=_ZN22Unk_NetEventConnection5vf_00Ev
// New notify record for a packet being sent.
Unk_NetPacketNotify* Unk_NetEventConnection::vf_00()
{
    Unk_AllocContext ctx;
    ctx.field_00 = kAllocNet;
    Unk_NetEventNotify* notify = (Unk_NetEventNotify*)sub_0c81270(sizeof(Unk_NetEventNotify), &ctx, 8);
    sub_0997260((Unk_997260*)notify);
    notify->m_pNodes = NULL;
    return notify;
}

// @func 0x00997f90 sym=_ZN22Unk_NetEventConnectionC2Ev
Unk_NetEventConnection::Unk_NetEventConnection()
    : field_164(0)
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    m_nextSendSeq = 0;
    m_pSendHead = NULL;
    m_pSendTail = NULL;
    m_pUnordHead = NULL;
    m_pUnordTail = NULL;
    m_pRecvHead = NULL;
    m_lastAckedSeq = -1;
    m_nextRecvSeq = 0;
    m_pAckedHead = NULL;
    field_150 = NULL;
}

// @func 0x00998020
// True when an event waits to be sent, or a sent packet still holds a node that is not
// of the fire-and-forget kind (field_09 == 2).
bool Unk_NetEventConnection::sub_0998020() const
{
    bool pending = false;
    for (const Unk_NetPacketNotify* p = m_pHead; p && !pending; p = p->m_pNext) {
        for (const Unk_NetEventNode* n = ((const Unk_NetEventNotify*)p)->m_pNodes; n && !pending;
             n = n->m_pNext) {
            if (n->m_event->field_09 != 2)
                pending = true;
        }
    }
    return m_pSendHead || m_pUnordHead || pending;
}

// @func 0x00998090
// Queue an event with `count` 16-bit data words (thread safe).
void Unk_NetEventConnection::sub_0998090(Unk_NetEvent* ev, U32 count, const U16* data, bool flag)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    Unk_NetEventNode* n = new ((Unk_NetNew())) Unk_NetEventNode;
    n->m_event = ev;
    ev->m_refCount++;
    n->m_pNext = NULL;
    n->m_count = count;
    if (count) {
        Unk_AllocContext ctx;
        ctx.field_00 = kAllocNet;
        n->m_pData = (U16*)sub_0c811e0((size_t)count * sizeof(U16), &ctx);
        memcpy(n->m_pData, data, (size_t)count * sizeof(U16));
        n->field_1a = flag;
    }
    if (ev->field_09 != 0) {
        n->m_seq = -1;
        if (m_pUnordHead)
            m_pUnordTail->m_pNext = n;
        else
            m_pUnordHead = n;
        m_pUnordTail = n;
    } else {
        n->m_seq = m_nextSendSeq++;
        // Q14: Test for an empty send queue before linking the previous tail.
        if (!m_pSendHead)
            m_pSendHead = n;
        else
            m_pSendTail->m_pNext = n;
        m_pSendTail = n;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00998210 sym=_ZN22Unk_NetEventConnection5vf_08EP13Unk_BitStream
// ReadPacket [string-evidence]: run the unordered events of a packet, queue its ordered
// events by sequence number, then run the queued ones that are next in sequence.
void Unk_NetEventConnection::vf_08(Unk_BitStream* bs)
{
    U8 type = 0;
    bool dataFlag = false;
    // UNRESOLVED: what the session queries mean.  `allowed` waives field_0b,
    // `blocked` refuses events with field_0c set.
    const bool allowed = Unk_GetNetSession()->vf_28() || Unk_GetNetSession()->vf_30();
    bool blocked;
    if (Unk_GetNetSession()->vf_00()) {
        blocked = false;
    } else {
        Unk_NetEventPeer* peer = Unk_GetNetSession()->vf_18(0);
        blocked = !(peer && peer->vf_28());
    }

    U16 data[16];
    bool more;
    bs->sub_0bff920(&more);
    U32 numData = 0;
    while (more) {
        bs->sub_0bff940(&type);
        Unk_NetEvent* ev = CreateNetEventByType(type);
        if (!ev) {
            Unk_NetError();
            RECON_ASSERT_FAIL("false", s_file, "ReadPacket", "", 0xa8);
            return;
        }
        ev->m_sendToObjectOwner = false;
        ev->vf_10(bs);
        bs->sub_0bfe2a0();
        bool hasData;
        bs->sub_0bff920(&hasData);
        if (hasData) {
            bs->sub_0bff920(&dataFlag);
            const U32 count = bs->sub_0bfe560(kDataCountBits);
            for (numData = 0; numData < count; numData++)
                bs->sub_0bff980(&data[numData]);
        }
        if (field_150)
            field_150(ev, 0.0f);
        if (hasData) {
            ev->vf_28(this, numData, data);
            if (!dataFlag && (!ev->field_0b || allowed))
                ev->vf_20(this);
            else
                Unk_NetError();
        } else if ((!ev->field_0b || allowed) && !(blocked && ev->field_0c)) {
            ev->vf_20(this);
        } else {
            Unk_NetError();
        }
        Unk_ReleaseEvent(ev);
        bs->sub_0bff920(&more);
    }

    // Ordered events: insert by sequence number.  Each packet carries them in
    // ascending order, so the search resumes after the previous insertion.
    Unk_NetEventNode** pp = &m_pRecvHead;
    bs->sub_0bff920(&more);
    U32 seq = (U32)-2;
    while (more) {
        bool explicitSeq;
        bs->sub_0bff920(&explicitSeq);
        if (explicitSeq)
            seq = bs->sub_0bfe560(kSeqBits);
        else
            seq = (seq + 1) & ((1u << kSeqBits) - 1);
        bs->sub_0bff940(&type);
        Unk_NetEvent* ev = CreateNetEventByType(type);
        if (!ev)
            return;
        bs->sub_0bff920(&ev->m_sendToObjectOwner);
        if (ev->m_sendToObjectOwner)
            bs->sub_0c00d50(&ev->field_10);
        ev->vf_10(bs);
        bs->sub_0bfe2a0();
        bool hasData;
        bs->sub_0bff920(&hasData);
        U32 count = 0;
        if (hasData) {
            bs->sub_0bff920(&dataFlag);
            const U32 num = bs->sub_0bfe560(kDataCountBits);
            for (count = 0; count < num; count++)
                bs->sub_0bff980(&data[count]);
        }
        const U32 fullSeq = Unk_WidenSeq(m_nextRecvSeq, seq);
        Unk_NetEventNode* n = new ((Unk_NetNew())) Unk_NetEventNode;
        n->m_event = ev;
        n->m_seq = fullSeq;
        n->m_count = count;
        if (count) {
            Unk_AllocContext ctx;
            ctx.field_00 = kAllocNet;
            n->m_pData = (U16*)sub_0c811e0((size_t)count * sizeof(U16), &ctx);
            memcpy(n->m_pData, data, (size_t)count * sizeof(U16));
            n->field_1a = dataFlag;
        }
        Unk_NetEventNode* p;
        while ((p = *pp) != NULL && (U32)p->m_seq < fullSeq)
            pp = &p->m_pNext;
        n->m_pNext = p;
        *pp = n;
        pp = &n->m_pNext;
        bs->sub_0bff920(&more);
    }

    // Run the queued ordered events that are ready and next in sequence.
    while (m_pRecvHead) {
        if (!m_pRecvHead->m_event->vf_40())
            break;
        Unk_NetEventNode* n = m_pRecvHead;
        if ((U32)n->m_seq != m_nextRecvSeq)
            break;
        m_nextRecvSeq = n->m_seq + 1;
        m_pRecvHead = n->m_pNext;
        if (field_150)
            field_150(n->m_event, 0.0f);
        if (n->m_event->m_sendToObjectOwner) {
            Process* p = sub_07eaa10(n->m_event->field_10);
            if (!p) {
                Unk_NetError();
            } else {
                // INFERRED: sub_07eaa10 already returns NdGameObjects only; the inlined
                // is-a test is repeated here.
                NdGameObject* pObj = (NdGameObject*)p;
                if (Unk_TypeRecordIsA(pObj->field_38, g_1646278) && sub_07e6460(pObj)) {
                    n->m_event->vf_20(this);
                } else {
                    Unk_NetError();
                    n->m_event->vf_30(this, pObj->vf_4b0());
                }
            }
        } else if (n->m_count) {
            n->m_event->vf_28(this, n->m_count, n->m_pData);
            if (!n->field_1a && (!n->m_event->field_0b || allowed))
                n->m_event->vf_20(this);
            else
                Unk_NetError();
        } else if ((!n->m_event->field_0b || allowed) && !(blocked && n->m_event->field_0c)) {
            n->m_event->vf_20(this);
        } else {
            Unk_NetError();
        }
        Unk_ReleaseEvent(n->m_event);
        NET_DELETE(n);
    }
}

// @func 0x00998980 sym=_ZN22Unk_NetEventConnection5vf_10EP13Unk_BitStreamP19Unk_NetPacketNotify
// WritePacket [string-evidence]: write the queued unordered events, then the ordered
// events within kSeqWindow of the last acknowledged one, while the packet has room.
// Every written node moves to the packet's notify record.
void Unk_NetEventConnection::vf_10(Unk_BitStream* bs, Unk_NetPacketNotify* notify)
{
    sub_0a750c0(&field_164, 0.5f);
    Unk_NetEventNode* head = NULL;
    Unk_NetEventNode* tail = NULL;

    while (Unk_NetEventNode* n = m_pUnordHead) {
        const I32 used = bs->sub_0bfe290();
        if (used > kMaxPacketBits) {
            Unk_NetError();
            break;
        }
        if (!n->m_event->vf_38()) {
            bs->sub_0bfe6b0(true);
            bs->sub_0bfe770(n->m_event->m_type);
            RECON_ASSERT(!n->m_event->m_sendToObjectOwner, "!n->m_event->m_sendToObjectOwner",
                         s_file, "WritePacket", 0x1be);
            n->m_event->vf_18(bs);
            bs->sub_0bfe2b0();
            Unk_WriteNodeData(bs, n);
        }
        m_pUnordHead = n->m_pNext;
        n->m_pNext = NULL;
        if (head)
            tail->m_pNext = n;
        else
            head = n;
        tail = n;
    }
    bs->sub_0bfe6b0(false);

    I32 lastSeq = -2;
    while (Unk_NetEventNode* n = m_pSendHead) {
        const I32 used = bs->sub_0bfe290();
        if (used > kMaxPacketBits) {
            Unk_NetError();
            break;
        }
        if (n->m_seq > m_lastAckedSeq + kSeqWindow)
            break;
        bs->sub_0bfe6b0(true);
        const bool explicitSeq = n->m_seq != lastSeq + 1;
        bs->sub_0bfe6b0(explicitSeq);
        if (explicitSeq)
            bs->sub_0bfe4b0(n->m_seq, kSeqBits, false);
        lastSeq = n->m_seq;
        bs->sub_0bfe770(n->m_event->m_type);
        bs->sub_0bfe6b0(n->m_event->m_sendToObjectOwner);
        if (n->m_event->m_sendToObjectOwner)
            bs->sub_0c00d40(n->m_event->field_10);
        n->m_event->vf_18(bs);
        bs->sub_0bfe2b0();
        Unk_WriteNodeData(bs, n);
        m_pSendHead = n->m_pNext;
        n->m_pNext = NULL;
        if (head)
            tail->m_pNext = n;
        else
            head = n;
        tail = n;
    }
    bs->sub_0bfe6b0(false);
    ((Unk_NetEventNotify*)notify)->m_pNodes = head;
}

// @func 0x00999010 sym=_ZN22Unk_NetEventConnection5vf_18EP19Unk_NetPacketNotify
// Packet acknowledged: unordered nodes are freed; ordered nodes join the acknowledged
// list, and the run that continues m_lastAckedSeq is freed.
void Unk_NetEventConnection::vf_18(Unk_NetPacketNotify* notify)
{
    Unk_NetEventNode** pp = &m_pAckedHead;
    Unk_NetEventNode* n = ((Unk_NetEventNotify*)notify)->m_pNodes;
    while (n) {
        Unk_NetEvent* ev = n->m_event;
        Unk_NetEventNode* next = n->m_pNext;
        if (ev->field_09 != 0) {
            Unk_ReleaseEvent(ev);
            NET_DELETE(n);
        } else {
            Unk_NetEventNode* p;
            while ((p = *pp) != NULL && p->m_seq < n->m_seq)
                pp = &p->m_pNext;
            n->m_pNext = p;
            *pp = n;
            pp = &n->m_pNext;
        }
        n = next;
    }

    while (m_pAckedHead && m_pAckedHead->m_seq == m_lastAckedSeq + 1) {
        m_lastAckedSeq = m_pAckedHead->m_seq;
        Unk_NetEventNode* next = m_pAckedHead->m_pNext;
        Unk_ReleaseEvent(m_pAckedHead->m_event);
        NET_DELETE(m_pAckedHead);
        m_pAckedHead = next;
    }
}

// @func 0x009991f0 sym=_ZN22Unk_NetEventConnection5vf_20EP19Unk_NetPacketNotify
// Packet lost: ordered nodes go back to the send list (by sequence number), type-1
// nodes to the front of the unordered list; type-2 nodes are freed.
void Unk_NetEventConnection::vf_20(Unk_NetPacketNotify* notify)
{
    Unk_NetEventNode* n = ((Unk_NetEventNotify*)notify)->m_pNodes;
    while (n) {
        Unk_NetEvent* ev = n->m_event;
        Unk_NetEventNode* next = n->m_pNext;
        if (ev->field_09 == 0) {
            Unk_NetEventNode** pp = &m_pSendHead;
            Unk_NetEventNode* p;
            while ((p = *pp) != NULL && p->m_seq < n->m_seq)
                pp = &p->m_pNext;
            n->m_pNext = p;
            if (*pp == NULL)
                m_pSendTail = n;
            *pp = n;
        } else if (ev->field_09 == 1) {
            Unk_NetEventNode* first = m_pUnordHead;
            n->m_pNext = first;
            if (!first)
                m_pUnordTail = n;
            m_pUnordHead = n;
        } else if (ev->field_09 == 2) {
            Unk_ReleaseEvent(ev);
            NET_DELETE(n);
        }
        n = next;
    }
}

// @func 0x00999350
// Reset: the base state, every queued node, the sequence numbers and the time stamp.
void Unk_NetEventConnection::sub_0999350()
{
    Unk_NetConnection::sub_0997310();
    while (m_pAckedHead) {
        Unk_NetEventNode* next = m_pAckedHead->m_pNext;
        Unk_ReleaseEvent(m_pAckedHead->m_event);
        NET_DELETE(m_pAckedHead);
        m_pAckedHead = next;
    }
    while (m_pUnordHead) {
        Unk_NetEventNode* next = m_pUnordHead->m_pNext;
        Unk_ReleaseEvent(m_pUnordHead->m_event);
        NET_DELETE(m_pUnordHead);
        m_pUnordHead = next;
    }
    while (m_pSendHead) {
        Unk_NetEventNode* next = m_pSendHead->m_pNext;
        Unk_ReleaseEvent(m_pSendHead->m_event);
        NET_DELETE(m_pSendHead);
        m_pSendHead = next;
    }
    m_nextSendSeq = 0;
    m_pSendHead = NULL;
    m_pSendTail = NULL;
    m_pUnordHead = NULL;
    m_pUnordTail = NULL;
    m_pRecvHead = NULL;
    m_lastAckedSeq = -1;
    m_nextRecvSeq = 0;
    m_pAckedHead = NULL;
    sub_0a750c0(&field_164, 0.5f);
}

// @func 0x009995b0
void Unk_NetEventConnection::sub_09995b0(Callback cb, void* p)
{
    field_150 = cb;
    field_158 = p;
}

// @func 0x009995c0
// Free the unordered events whose +0x38 virtual says they need not be sent any more.
void Unk_NetEventConnection::sub_09995c0()
{
    Unk_NetEventNode* prev = NULL;
    Unk_NetEventNode* n = m_pUnordHead;
    while (n) {
        Unk_NetEventNode* next = n->m_pNext;
        if (n->m_event->vf_38()) {
            if (m_pUnordHead == n)
                m_pUnordHead = next;
            else
                prev->m_pNext = next;
            Unk_ReleaseEvent(n->m_event);
            NET_DELETE(n);
        } else {
            prev = n;
        }
        n = next;
    }
    m_pUnordTail = prev;
}

// @func 0x009996e0 sym=_ZN22Unk_NetEventConnection5vf_28Ev
// Print the received ordered events waiting for an earlier one.
void Unk_NetEventConnection::vf_28()
{
    const Unk_NetEventNode* n = m_pRecvHead;
    if (!n)
        return;
    sub_0c84610(2);
    sub_0c84640("%s Wait Seq (%i): ", m_name, m_nextRecvSeq);
    for (; n; n = n->m_pNext) {
        sub_0c84610(2);
        sub_0c84640("%i ", n->m_seq);
    }
    sub_0c84610(2);
    sub_0c84640("\n");
}
