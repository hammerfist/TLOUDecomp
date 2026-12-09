// nd-net-np-message.cpp
//
// TU 1025 (0x9961d0..0x996a68, 10 functions).  Reconstruction by o55-ndnet-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/nd-net-np-message.cpp
//
// A fixed queue of up to NP_MESSAGE_QUEUE_MAX (64) incoming NP messages.  Each 64-byte
// entry holds the sender record, a caller tag, the message id and a heap copy of the
// payload (allocator context 0x14, alignment 8; freed with operator delete[]).
// 'g_npMessageQueueNum' and 'NP_MESSAGE_QUEUE_MAX' are the names in NpPostMessage's
// assert text; the entry type and the queue array keep placeholder names.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/startup.h"    // PushAllocator, PopAllocator, sub_0c812c0, sub_0c84610
#include "unk/msg.h"        // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/sce-net.h"    // TU 1025 declarations

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int32_t  I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/nd-net-np-message.cpp";

enum { NP_MESSAGE_QUEUE_MAX = 0x40 };

// Queue entry, 0x40 bytes (stride of every loop; moved as two 32-byte halves).
struct Unk_NpMessage {
    Unk_NpMessagePeer m_peer;   // +0x00 [V] 0x996990 / 0x996650
    I32               m_tag;    // +0x24 [V] NpPostMessage arg 1, out of sub_0996500
    U32               m_id;     // +0x28 [V] search key of sub_0996470
    U32               pad_2c;
    U8*               m_pData;  // +0x30 [V] payload copy or NULL
    U32               m_size;   // +0x38 [V] payload size
    U32               pad_3c;
};

U32           g_npMessageQueueNum;            // 0x16eee90 (external linkage: reloaded after every call)
Unk_NpMessage g_16eeea0[NP_MESSAGE_QUEUE_MAX];  // 0x16eeea0

// INFERRED: channel-2 message print (the channel is selected before every print).
#define NP_MSG(...)                 \
    do {                            \
        sub_0c84610(2);             \
        sub_0c84640(__VA_ARGS__);   \
    } while (0)

// Remove entry `index`, moving the later entries down (inlined in three functions).
static inline void Unk_RemoveEntry(U32 index)
{
    const U32 last = g_npMessageQueueNum - 1;
    for (U32 i = index; i < last; i++)
        g_16eeea0[i] = g_16eeea0[i + 1];
    g_npMessageQueueNum = last;
}

// Copy the payload out (when the caller passes a buffer) and free it.
// Returns false when the buffer is too small (the payload is then kept).
static inline bool Unk_TakePayload(Unk_NpMessage& e, void* pBuf, U32* pSize)
{
    if (e.m_pData) {
        if (pBuf && pSize) {
            if (*pSize < e.m_size)
                return false;
            memcpy(pBuf, e.m_pData, e.m_size);
            *pSize = e.m_size;
        }
        delete[] e.m_pData;
    }
    return true;
}

// @func 0x009961d0 sym=_ZL11sub_09961d0PcmPKcz
// @func 0x00996290 sym=_ZL11sub_0996290PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09961d0, sub_0996290)

// @func 0x009963b0
// Clear the queue (payloads are not freed).
I32 sub_09963b0(void)
{
    g_npMessageQueueNum = 0;
    return 0;
}

// @func 0x009963c0
// Print the ids of the queued messages; 0 when the queue is empty, else -1.
I32 sub_09963c0(void)
{
    if (g_npMessageQueueNum == 0)
        return 0;
    NP_MSG("%i messages : ", g_npMessageQueueNum);
    for (U32 i = 0; i < g_npMessageQueueNum; i++)
        NP_MSG("0x%x ", g_16eeea0[i].m_id);
    NP_MSG("\n");
    return -1;
}

// @func 0x00996470
// Find the first message with `id`.  remove == false: store its index in *pIndex;
// remove == true: drop the entry (the payload is not freed).  0 found, -1 not found.
I32 sub_0996470(U32 id, U32* pIndex, bool remove)
{
    for (U32 i = 0; i < g_npMessageQueueNum; i++) {
        if (g_16eeea0[i].m_id == id) {
            if (!remove) {
                *pIndex = i;
                return 0;
            }
            Unk_RemoveEntry(i);
            return 0;
        }
    }
    return -1;
}

// @func 0x00996500
// Take message `index`: tag to *pTag, payload into pBuf (capacity / result size in
// *pSize), then remove it.  -1 when index is out of range or the buffer too small.
I32 sub_0996500(U32 index, I32* pTag, void* pBuf, U32* pSize)
{
    Unk_AllocContext ctx = {0x14};
    PushAllocator(&ctx, "", 0, "");
    I32 result = -1;
    if (index < g_npMessageQueueNum) {
        Unk_NpMessage& e = g_16eeea0[index];
        printf("Get Message %x, size %i\n", e.m_id, e.m_size);
        *pTag = e.m_tag;
        if (Unk_TakePayload(e, pBuf, pSize)) {
            Unk_RemoveEntry(index);
            result = 0;
        }
    }
    PopAllocator();
    return result;
}

// @func 0x00996650
// As sub_0996500, but copies the sender record to *pPeer instead of the tag.
I32 sub_0996650(U32 index, Unk_NpMessagePeer* pPeer, void* pBuf, U32* pSize)
{
    Unk_AllocContext ctx = {0x14};
    PushAllocator(&ctx, "", 0, "");
    I32 result = -1;
    if (index < g_npMessageQueueNum) {
        Unk_NpMessage& e = g_16eeea0[index];
        printf("Get Message %x, size %i\n", e.m_id, e.m_size);
        *pPeer = e.m_peer;
        if (Unk_TakePayload(e, pBuf, pSize)) {
            Unk_RemoveEntry(index);
            result = 0;
        }
    }
    PopAllocator();
    return result;
}

// @func 0x009967a0
// Queue a message with a tag.  -1 when an identical message (tag, id, size, bytes) is
// already queued, the payload is too large, the queue is full or the copy fails.
I32 NpPostMessage(I32 tag, U32 id, const void* pData, U32 size)
{
    printf("Post Message %x, size %i\n", id, size);
    for (U32 i = 0; i < g_npMessageQueueNum; i++) {
        const Unk_NpMessage& e = g_16eeea0[i];
        if (e.m_id == id && e.m_tag == tag && e.m_size == size
            && memcmp(pData, e.m_pData, size) == 0) {
            puts("Message already exists");
            return -1;
        }
    }
    if (size + 4 > 0x3ff)
        return -1;
    RECON_ASSERT(g_npMessageQueueNum < NP_MESSAGE_QUEUE_MAX,
                 "g_npMessageQueueNum < NP_MESSAGE_QUEUE_MAX", s_file, "NpPostMessage", 0x96);
    if (g_npMessageQueueNum == NP_MESSAGE_QUEUE_MAX)
        return -1;
    Unk_NpMessage& e = g_16eeea0[g_npMessageQueueNum];
    e.m_tag = tag;
    e.m_id = id;
    e.m_size = size;
    e.m_pData = NULL;
    if (size) {
        Unk_AllocContext ctx = {0x14};
        e.m_pData = (U8*)sub_0c812c0(size, &ctx, 8);
        if (!e.m_pData)
            return -1;
        memcpy(e.m_pData, pData, size);
    }
    g_npMessageQueueNum++;
    return 0;
}

// @func 0x00996940
// Send a message through the object at g_1524840 (slot +0xa0).  Always 0.
I32 sub_0996940(const void* pTo, U32 id, const void* pData, U32 size)
{
    printf("Send Message %x, size %i\n", id, size);
    g_1524840->vf_a0(pTo, id, pData, size);
    return 0;
}

// @func 0x00996990
// Queue a message with a sender record (the tag is left as it was).  -1 when the
// payload is too large, the queue is full or the copy fails.
I32 sub_0996990(const Unk_NpMessagePeer* pPeer, U32 id, const void* pData, U32 size)
{
    printf("Post Message %x, size %i\n", id, size);
    if (size + 4 > 0x1ff)
        return -1;
    if (g_npMessageQueueNum == NP_MESSAGE_QUEUE_MAX)
        return -1;
    Unk_NpMessage& e = g_16eeea0[g_npMessageQueueNum];
    e.m_peer = *pPeer;
    e.m_id = id;
    e.m_size = size;
    e.m_pData = NULL;
    if (size) {
        Unk_AllocContext ctx = {0x14};
        e.m_pData = (U8*)sub_0c812c0(size, &ctx, 8);
        if (!e.m_pData)
            return -1;
        memcpy(e.m_pData, pData, size);
    }
    g_npMessageQueueNum++;
    return 0;
}
