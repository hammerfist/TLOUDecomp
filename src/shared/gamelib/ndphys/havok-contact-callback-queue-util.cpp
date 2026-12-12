// shared/src/gamelib/ndphys/havok-contact-callback-queue-util.cpp (TU 921, 0x8e8150..0x8e8da7,
// 11 functions).  Reconstruction by o55-gphys-1.  Path from the assert file string.
//
// Physics callbacks raised during the simulation step are recorded in a byte queue under a spin
// lock and replayed afterwards.  Each record starts with a type byte. The header occupies 8 bytes for type 2 and
// 16 bytes for the other types. It is followed by
// the payload with its pointed-to data copied behind it and the pointers redirected to the copies:
//   1 / 4  contact point (AddAdd; 4 when the flag argument is set)   0xf0 bytes
//   2      collision added (AddProcess)                             variable
//   3      pair removed (AddRemove)                                 0x50 bytes
// The receivers are the game rigid body of each entity (rigid-body.cpp) or, failing that, the
// entity's listener (jointed-body.cpp).
//
// Names with image evidence: AddAdd, AddProcess, AddRemove (assert function names).
// AddProcess and the replay loop were reconstructed by physlead.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/memory.h"    // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/ndphys.h"

typedef uint8_t  U8;
typedef uint32_t U32;

#define QUEUE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-contact-callback-queue-util.cpp"

#define QUEUE_OUT_OF_MEMORY "We've ran out of contact callback queue memory. We need to increase it."

// @func 0x008e8150
// Constructor: empty buffer, lock released (twice: the lock's own constructor, then the
// queue's), lock field +0x10 cleared.  UNRESOLVED: why the cursor and used size are not cleared.
void sub_08e8150(Unk_ContactCallbackQueue* pQueue)
{
    pQueue->m_pBuffer = NULL;
    pQueue->m_size = 0;
    __sync_lock_test_and_set(&pQueue->m_lock, (int64_t)0);
    pQueue->field_30 = 0;
    __sync_lock_test_and_set(&pQueue->m_lock, (int64_t)0);
}

// @func 0x008e8180
// Sets the buffer (called by HavokInit) and empties the queue.
void sub_08e8180(Unk_ContactCallbackQueue* pQueue, U8* pBuffer, U32 size)
{
    pQueue->m_pBuffer = pBuffer;
    pQueue->m_size = size;
    pQueue->m_pCursor = pBuffer;
    pQueue->m_usedSize = 0;
}

// @func 0x008e81a0
// Name: AddAdd [string-evidence: assert function name].  Records a contact-point event: the
// event (0x60), room for the two bodies (2 x 0x20), the contact point (0x20) and the properties
// (0x18, 0x20 reserved).  Each body copy is a node under the live root collidable with the leaf's
// shape and key; its first 16 bytes come from a temporary whose shape fields are never set
// (overwritten right after).
void Unk_ContactCallbackQueue::AddAdd(const Unk_HkContactPointEvent* pEvent, bool alt)
{
    Unk_SpinLockAcquire(&m_lock);
    const U32 size = 0xe0;
    RECON_ASSERTF(m_usedSize + size + 16 < m_size, "m_usedSize + size + 16 < m_size", QUEUE_FILE,
                  "AddAdd", 0x36, QUEUE_OUT_OF_MEMORY);

    *m_pCursor = alt ? 4 : 1;
    m_pCursor += 16;

    *(Unk_HkContactPointEvent*)m_pCursor = *pEvent;
    Unk_HkContactPointEvent* pCopy = (Unk_HkContactPointEvent*)m_pCursor;
    m_pCursor += 0xa0;
    Unk_HkCdBody* pBodyA = (Unk_HkCdBody*)((U8*)pCopy + 0x60);
    Unk_HkCdBody* pBodyB = (Unk_HkCdBody*)((U8*)pCopy + 0x80);

    struct Unk_Bytes20 { U8 b[0x20]; };
    struct Unk_Bytes18 { U8 b[0x18]; };
    *(Unk_Bytes20*)m_pCursor = *(const Unk_Bytes20*)pEvent->m_pContactPoint;
    void* pContactPoint = m_pCursor;
    m_pCursor += 0x20;
    *(Unk_Bytes18*)m_pCursor = *(const Unk_Bytes18*)pEvent->m_pProperties;
    void* pProperties = m_pCursor;
    m_pCursor += 0x20;

    const Unk_HkCdBody* pRootA = pEvent->m_bodies[0]->GetRoot();
    *pBodyA = Unk_HkCdBody(pRootA, pRootA->m_motion);
    pBodyA->m_shape = pEvent->m_bodies[0]->m_shape;
    pBodyA->m_shapeKey = pEvent->m_bodies[0]->m_shapeKey;

    const Unk_HkCdBody* pRootB = pEvent->m_bodies[1]->GetRoot();
    *pBodyB = Unk_HkCdBody(pRootB, pRootB->m_motion);
    pBodyB->m_shape = pEvent->m_bodies[1]->m_shape;
    pBodyB->m_shapeKey = pEvent->m_bodies[1]->m_shapeKey;

    pCopy->m_bodies[0] = pBodyA;
    pCopy->m_bodies[1] = pBodyB;
    pCopy->m_pContactPoint = pContactPoint;
    pCopy->m_pProperties = pProperties;

    m_usedSize += size + 16;
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x008e8610
// Name: AddRemove [string-evidence: assert function name].  Records a pair-removed event
// (0x38 bytes in a 0x40 slot).
void Unk_ContactCallbackQueue::AddRemove(const Unk_HkPairRemovedEvent* pEvent)
{
    Unk_SpinLockAcquire(&m_lock);
    const U32 size = 0x40;
    RECON_ASSERTF(m_usedSize + size + 16 < m_size, "m_usedSize + size + 16 < m_size", QUEUE_FILE,
                  "AddRemove", 0x8e, QUEUE_OUT_OF_MEMORY);

    *m_pCursor = 3;
    m_pCursor += 16;
    *(Unk_HkPairRemovedEvent*)m_pCursor = *pEvent;
    m_pCursor += size;

    m_usedSize += size + 16;
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x008e8730
// AddAdd with the flag set (record type 4).
void sub_08e8730(Unk_ContactCallbackQueue* pQueue, const Unk_HkContactPointEvent* pEvent)
{
    pQueue->AddAdd(pEvent, true);
}

// @func 0x008e8a60
// Replays a type-1 record: each entity is told about the contact, through its game rigid body
// or its listener (slot +0x58).  The first argument is not read.
void sub_08e8a60(void* pUnused, const Unk_HkContactPointEvent* pEvent)
{
    Unk_HkRigidBody* pA = Unk_RootOwner(pEvent->m_bodies[0]);
    Unk_HkRigidBody* pB = Unk_RootOwner(pEvent->m_bodies[1]);

    if (RigidBody* pBody = sub_0904fa0(pA))
        sub_090a120(pBody, pA, pB, Unk_ContactCallbackInfo(pEvent, false));
    else if (Unk_ContactListener* pListener = sub_08da690(pA))
        pListener->vf_58(pA, pB, Unk_ContactCallbackInfo(pEvent, false));

    if (RigidBody* pBody = sub_0904fa0(pB))
        sub_090a120(pBody, pB, pA, Unk_ContactCallbackInfo(pEvent, true));
    else if (Unk_ContactListener* pListener = sub_08da690(pB))
        pListener->vf_58(pB, pA, Unk_ContactCallbackInfo(pEvent, true));
}

// @func 0x008e8b70
// Replays a type-4 record (no callers; the replay loop has the same code inline): one call to
// sub_08e8f40 with the entity on layer 5..7 first.  The first argument is not read.
void sub_08e8b70(void* pUnused, const Unk_HkContactPointEvent* pEvent)
{
    Unk_HkRigidBody* pA = Unk_RootOwner(pEvent->m_bodies[0]);
    Unk_HkRigidBody* pB = Unk_RootOwner(pEvent->m_bodies[1]);
    if ((pA->m_collidable.m_filterInfo & 0x3f) - 5 <= 2)
        sub_08e8f40(pA, pB, Unk_ContactCallbackInfo(pEvent, false));
    else
        sub_08e8f40(pB, pA, Unk_ContactCallbackInfo(pEvent, true));
}

// @func 0x008e8c00
// Replays a type-2 record (collision added); listener slot +0x60.  The first argument is not
// read.
void sub_08e8c00(void* pUnused, const Unk_HkCollisionAddedEvent* pEvent)
{
    Unk_HkRigidBody* pA = pEvent->m_pCollidableA->GetOwner();
    Unk_HkRigidBody* pB = pEvent->m_pCollidableB->GetOwner();

    if (RigidBody* pBody = sub_0904fa0(pA))
        sub_090a1d0(pBody, pA, pB, Unk_ContactCallbackInfo(pEvent, false));
    else if (Unk_ContactListener* pListener = sub_08da690(pA))
        pListener->vf_60(pA, pB, Unk_ContactCallbackInfo(pEvent, false));

    if (RigidBody* pBody = sub_0904fa0(pB))
        sub_090a1d0(pBody, pB, pA, Unk_ContactCallbackInfo(pEvent, true));
    else if (Unk_ContactListener* pListener = sub_08da690(pB))
        pListener->vf_60(pB, pA, Unk_ContactCallbackInfo(pEvent, true));
}

// @func 0x008e8ce0
// Replays a type-3 record (pair removed); listener slot +0x68.  The first argument is not read.
void sub_08e8ce0(void* pUnused, const Unk_HkPairRemovedEvent* pEvent)
{
    if (RigidBody* pBody = sub_0904fa0(pEvent->m_pEntityA))
        sub_090a640(pBody, pEvent->m_pEntityA, pEvent->m_pEntityB, Unk_PairRemovedInfo(pEvent));
    else if (Unk_ContactListener* pListener = sub_08da690(pEvent->m_pEntityA))
        pListener->vf_68(pEvent->m_pEntityA, pEvent->m_pEntityB, Unk_PairRemovedInfo(pEvent));

    if (RigidBody* pBody = sub_0904fa0(pEvent->m_pEntityB))
        sub_090a640(pBody, pEvent->m_pEntityB, pEvent->m_pEntityA, Unk_PairRemovedInfo(pEvent));
    else if (Unk_ContactListener* pListener = sub_08da690(pEvent->m_pEntityB))
        pListener->vf_68(pEvent->m_pEntityB, pEvent->m_pEntityA, Unk_PairRemovedInfo(pEvent));
}

// Type 2 uses an eight-byte header and a rounded-up payload. The payload's
// fixed prefix is 0xa8 bytes. The two arrays grow by 8 and 48 bytes per contact.
static inline U32 ProcessPayloadSize(U32 n)
{
    return (0xa8u + n * 0x38u + 15u) & ~15u;
}

static inline U8* AlignCursor(U8* p)
{
    return (U8*)((uintptr_t(p) + 15) & ~uintptr_t(15));
}

// @func 0x008e83b0
void Unk_ContactCallbackQueue::AddProcess(const Unk_HkCollisionAddedEvent* event)
{
    Unk_SpinLockAcquire(&m_lock);
    const auto* contacts = event->contacts;
    const U32 count = U32((contacts->end - contacts->records) / 0x30);
    const U32 size = ProcessPayloadSize(count);
    RECON_ASSERTF(m_usedSize + size + 8 < m_size, "m_usedSize + size + 8 < m_size",
                  QUEUE_FILE, "AddProcess", 106, QUEUE_OUT_OF_MEMORY);

    m_pCursor[0] = 2;
    memcpy(m_pCursor + 4, &count, 4);
    m_pCursor += 8;
    memcpy(m_pCursor, event, 0x18);
    m_pCursor += 0x18;
    memcpy(m_pCursor, &event->field_820, 8);
    m_pCursor += 8;
    memcpy(m_pCursor, &contacts->field_08, 8);
    m_pCursor += 8;
    memcpy(m_pCursor, contacts->tail, 0x80);
    m_pCursor += 0x80;
    memcpy(m_pCursor, event->entries, 8u * count);
    m_pCursor += 8u * count;
    memcpy(m_pCursor, contacts->records, 0x30u * count);
    m_pCursor = AlignCursor(m_pCursor + 0x30u * count);
    m_usedSize += size + 8;
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x008e8740
void sub_08e8740(Unk_ContactCallbackQueue* queue)
{
    U8* cursor = queue->m_pBuffer;
    U32 used = 0;
    while (used < queue->m_usedSize) {
        const U8 type = cursor[0];
        switch (type) {
        case 1:
        case 4: {
            const auto* event = (const Unk_HkContactPointEvent*)(cursor + 16);
            cursor += 0xf0;
            used += 0xf0;
            if (type == 1) {
                sub_08e8a60(queue, event);
            } else {
                auto* a = Unk_RootOwner(event->m_bodies[0]);
                auto* b = Unk_RootOwner(event->m_bodies[1]);
                const U32 layer = a->m_collidable.m_filterInfo & 63;
                if (layer - 5 <= 2)
                    sub_08e8f40(a, b, Unk_ContactCallbackInfo(event, false));
                else
                    sub_08e8f40(b, a, Unk_ContactCallbackInfo(event, true));
            }
            break;
        }
        case 2: {
            U32 count;
            memcpy(&count, cursor + 4, 4);
            Unk_HkCollisionAddedEvent event;
            Unk_921Contacts contacts;
            memcpy(&event, cursor + 8, 0x18);
            event.contacts = &contacts;
            memcpy(&event.field_820, cursor + 0x20, 8);
            memcpy(&contacts.field_08, cursor + 0x28, 8);
            memcpy(contacts.tail, cursor + 0x30, 0x80);
            cursor += 0xb0;
            memcpy(event.entries, cursor, 8u * count);
            cursor += 8u * count;
            memcpy(contacts.records, cursor, 0x30u * count);
            contacts.end = contacts.records + size_t(count) * 0x30;
            cursor = AlignCursor(cursor + 0x30u * count);
            used += ProcessPayloadSize(count) + 8;
            sub_08e8c00(queue, &event);
            break;
        }
        case 3:
            sub_08e8ce0(queue, (const Unk_HkPairRemovedEvent*)(cursor + 16));
            cursor += 0x50;
            used += 0x50;
            break;
        default:
            // The original loops on the already-loaded type for malformed records.
            for (;;) __asm__ volatile("");
        }
    }
    queue->m_pCursor = queue->m_pBuffer;
    queue->m_usedSize = 0;
}
