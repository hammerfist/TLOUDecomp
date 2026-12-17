// t1ps4/src/game/save/serial-save-data.cpp (TU 688, 0x6d06a0..0x6d1e0d, 32 functions).
// Reconstruction by o55-gmisc-3 (all 32).  Path from the assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/save/serial-save-data.cpp'.
//
// A fixed-size store of small per-level records (struct Unk_SerialSaveData in unk/save.h,
// 0x4808 bytes; the game instance is g_16107e8, the checkpoint code keeps two more copies in
// an array at g_1600b88).  A record is keyed by (user id, type id, level): the level name id
// is interned in m_levelIds (at most 0x200), the record (12 bytes, at most kMaxRecords) keeps
// its index and the offset of its data in the 0x1000-byte m_data buffer, where every record's
// bytes are stored behind a U16 byte count.  Records are kept oldest first: rewriting one
// moves it to the end, and DeleteOldestRecordsToMakeRoom drops records from the front until a
// new one fits.  Type ids 0xc7730e56 / 0x5904944a / 0x7b10e2e3 are written by ProcessMine,
// ItemPickup and MeleeWeapon (sub_06d0760 asks the live processes to rewrite their record;
// sub_06d0980 hands each record of a level back to the class's restore function, then drops
// it); type 0 is per-EntitySpawner data (conversation pieces, pickups).
//
// Most entry points take the task manager's lock (Unk_GameTaskMgrLock, unk/game-tasks.h).
//
// Names with image evidence (assert function names): SetRawNoLock (0x6d11c0), GetRawInternal,
// DeleteInternal, WriteRecordData, GetRecordBytesAvail, DeleteRecordData,
// DeleteOldestRecordsToMakeRoom.  0x6d11c0 keeps its sub_ name because unk/save.h already
// declares it as a free function used by item-pickup.cpp; the other free functions keep the
// same form for the same reason (their prototypes predate this file).
//
// UNRESOLVED: the 4-byte global g_16107e4 that the static initialiser clears (it has no other
// reference); the role of the three methods 0x6d18a0, 0x6d1db0, 0x6d1de0 (empty) and 0x6d1dc0 /
// 0x6d1dd0 (compare their second argument with 4), which have no callers or one caller.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"            // Process, sub_0a7a3d0, g_1769bb0
#include "unk/level.h"              // Level, EntitySpawner, Unk_GetLevelMgr, sub_079bb70, g_164a780
#include "unk/gamelib-tasks.h"      // sub_0835960, sub_08366f0
#include "unk/game-interactable.h"  // ItemPickup, sub_02c0850, sub_02c1090, g_15198f8
#include "unk/game-weapon.h"        // ProcessMine / MeleeWeapon functions
#include "unk/game-tasks.h"         // Unk_GameTaskMgrLock, g_1600e10
#include "unk/save.h"               // Unk_SerialSaveData, g_16107e8

#define SERIAL_SAVE_DATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/save/serial-save-data.cpp"

// Type ids of the record writers [V 0x6d0760, 0x6d0980].
static const U32 kTypeMine        = 0xc7730e56;   // ProcessMine (process-mine.cpp)
static const U32 kTypeItemPickup  = 0x5904944a;   // ItemPickup (item-pickup.cpp)
static const U32 kTypeMeleeWeapon = 0x7b10e2e3;   // MeleeWeapon (melee-weapon.cpp)

// @func 0x006d06a0 sym=_ZN18Unk_SerialSaveDataC2Ev
Unk_SerialSaveData::Unk_SerialSaveData()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x006d06b0
void sub_06d06b0(Unk_SerialSaveData* pData)
{
    Unk_GameTaskMgrLock lock;
    pData->m_numRecords = 0;
    pData->m_numBytesData = 0;
    pData->m_numLevels = 0;
}

// @func 0x006d06f0
void sub_06d06f0(Unk_SerialSaveData* pData)
{
    pData->m_numRecords = 0;
    pData->m_numBytesData = 0;
    pData->m_numLevels = 0;
}

// @func 0x006d0710
void sub_06d0710(Unk_SerialSaveData* pDst, const Unk_SerialSaveData* pSrc)
{
    memmove(pDst, pSrc, sizeof(Unk_SerialSaveData));
}

// @func 0x006d0720
// No callers: sub_06d0760 under the lock.
void sub_06d0720(Unk_SerialSaveData* pData)
{
    Unk_GameTaskMgrLock lock;
    sub_06d0760(pData);
}

// @func 0x006d0760
// Newest first: every record with a type id whose process is alive is rewritten by it.
void sub_06d0760(Unk_SerialSaveData* pData)
{
    for (I32 i = pData->m_numRecords - 1; i >= 0; --i) {
        const Unk_SerialSaveRecordInfo* pInfo = &pData->m_records[i];
        if (pInfo->m_typeId == 0)
            continue;
        Process* pProcess = sub_0a7a3d0(&g_1769bb0, pInfo->m_userId);
        if (!pProcess)
            continue;
        switch (pInfo->m_typeId) {
        case kTypeMine:
            sub_06a2550(sub_06a1fb0(pProcess), false);
            break;
        case kTypeItemPickup:
            // INFERRED: const_cast; the checked downcast returns a const pointer (unk/game-interactable.h).
            const_cast<ItemPickup*>(sub_02c0850(pProcess))->sub_02c0d10(false);
            break;
        case kTypeMeleeWeapon:
            sub_06ca1c0(sub_06c93e0(pProcess), false);
            break;
        }
    }
}

// @func 0x006d0820
// No callers: sub_06d0860 under the lock.
void sub_06d0820(Unk_SerialSaveData* pData)
{
    Unk_GameTaskMgrLock lock;
    sub_06d0860(pData);
}

// Level filter of sub_06d0860 [V 0x6d0896..0x6d08a4]: loaded (sub_079bb70) and bit 0 of the
// first byte set (role UNRESOLVED).
static inline bool Unk_SerialSaveLevelMatches(const Level* pLevel)
{
    return sub_079bb70(pLevel) && (pLevel->field_00 & 1);
}

// @func 0x006d0860
// Restores the records of every matching level of the level manager.
void sub_06d0860(Unk_SerialSaveData* pData)
{
    Unk_LevelMgr* pMgr = Unk_GetLevelMgr();
    Level** it = pMgr->m_ppLevels;
    while (it != pMgr->m_ppLevels + pMgr->m_numLevels && !Unk_SerialSaveLevelMatches(*it))
        ++it;
    while (it != Unk_GetLevelMgr()->m_ppLevels + Unk_GetLevelMgr()->m_numLevels) {
        pData->sub_06d0980(*it);
        pMgr = Unk_GetLevelMgr();
        if (it != pMgr->m_ppLevels + pMgr->m_numLevels) {
            ++it;
            while (it != pMgr->m_ppLevels + pMgr->m_numLevels && !Unk_SerialSaveLevelMatches(*it))
                ++it;
        }
    }
}

// @func 0x006d0980
// Hands every typed record of the level to its class's restore function (newest first), then
// deletes it.  The restore functions may delete records: the index is moved back by the
// number of records that disappeared.
void Unk_SerialSaveData::sub_06d0980(const Level* pLevel)
{
    U32 levelIndex = sub_06d0c70(pLevel->m_nameId);
    if (levelIndex == m_numLevels)
        return;

    for (I32 i = m_numRecords - 1; i >= 0; --i) {
        const Unk_SerialSaveRecordInfo* pInfo = &m_records[i];
        if (pInfo->m_typeId == 0 || pInfo->m_levelIndex != levelIndex)
            continue;

        U32 numRecords = m_numRecords;
        U32 size;
        const U8* pRecord = GetRawInternal(i, &size);
        switch (pInfo->m_typeId) {
        case kTypeMine:
            sub_06a29d0(pLevel->m_nameId, pRecord);
            break;
        case kTypeItemPickup:
            sub_02c1090(pLevel->m_nameId, pRecord);
            break;
        case kTypeMeleeWeapon:
            sub_06cb7a0(pLevel->m_nameId, pRecord);
            break;
        }
        if (m_numRecords < numRecords)
            i += m_numRecords - numRecords;
        DeleteInternal(i);
    }
}

// @func 0x006d0c30
void sub_06d0c30(Unk_SerialSaveData* pData, const Level* pLevel)
{
    Unk_GameTaskMgrLock lock;
    pData->sub_06d0980(pLevel);
}

// @func 0x006d0c70
U32 Unk_SerialSaveData::sub_06d0c70(U32 levelId) const
{
    U32 numLevels = m_numLevels;
    for (U32 i = 0; i < numLevels; ++i) {
        if (m_levelIds[i] == levelId)
            return i;
    }
    return numLevels;
}

// @func 0x006d0cb0
// Data of record i (behind its U16 byte count); *pSize receives the byte count.
const U8* Unk_SerialSaveData::GetRawInternal(U32 i, U32* pSize) const
{
    U32 recordOffset = m_records[i].m_dataOffset;
    if (recordOffset == kInvalidOffset) {
        if (pSize)
            *pSize = 0;
        return &m_data[kInvalidOffset];
    }
    RECON_ASSERT(m_numBytesData <= kBufferSize, "m_numBytesData <= kBufferSize",
                 SERIAL_SAVE_DATA_FILE, "GetRawInternal", 0x18e);
    RECON_ASSERT(recordOffset + sizeof(U16) <= m_numBytesData, "recordOffset + sizeof(U16) <= m_numBytesData",
                 SERIAL_SAVE_DATA_FILE, "GetRawInternal", 0x18f);
    if (pSize)
        *pSize = GetRecordBytesAvail(i);
    return &m_data[recordOffset + sizeof(U16)];
}

// @func 0x006d0db0
void Unk_SerialSaveData::DeleteInternal(U32 i)
{
    RECON_ASSERT(i <= m_numRecords, "i <= m_numRecords", SERIAL_SAVE_DATA_FILE, "DeleteInternal", 0x19b);
    RECON_ASSERT(m_numRecords > 0, "m_numRecords > 0", SERIAL_SAVE_DATA_FILE, "DeleteInternal", 0x19c);
    Unk_SerialSaveRecordInfo* pInfo = &m_records[i];
    DeleteRecordData(pInfo);
    m_numRecords--;
    if (m_numRecords > i)
        memmove(pInfo, &m_records[i + 1], (m_numRecords - i) * sizeof(Unk_SerialSaveRecordInfo));
}

// @func 0x006d0ea0
bool Unk_SerialSaveData::sub_06d0ea0(EntitySpawner* pSpawner)
{
    return sub_06d0ec0(this, pSpawner, NULL) != NULL;
}

// @func 0x006d0ec0
// Data of a spawner (user id = spawner name id, type 0, level of the spawner).
const uint8_t* sub_06d0ec0(Unk_SerialSaveData* pData, EntitySpawner* pSpawner, uint32_t* pSize)
{
    return pData->sub_06d1080(pSpawner->m_nameId, 0, pSpawner->m_pLevel ? pSpawner->m_pLevel->m_nameId : 0,
                              pSize);
}

// @func 0x006d0fc0
void Unk_SerialSaveData::sub_06d0fc0(EntitySpawner* pSpawner)
{
    sub_06d1160(this, pSpawner->m_nameId, 0, pSpawner->m_pLevel ? pSpawner->m_pLevel->m_nameId : 0, NULL, 0);
}

// @func 0x006d1020
void sub_06d1020(Unk_SerialSaveData* pData, EntitySpawner* pSpawner, const uint8_t* p, uint32_t size)
{
    sub_06d1160(pData, pSpawner->m_nameId, 0, pSpawner->m_pLevel ? pSpawner->m_pLevel->m_nameId : 0, p, size);
}

// @func 0x006d1080
// Newest matching record; NULL (and *pSize = 0) when there is none.
const U8* Unk_SerialSaveData::sub_06d1080(U32 userId, U32 typeId, U32 levelId, U32* pSize)
{
    Unk_GameTaskMgrLock lock;
    U16 levelIndex = sub_06d0c70(levelId);
    if (levelIndex != m_numLevels) {
        for (I32 i = m_numRecords - 1; i >= 0; --i) {
            const Unk_SerialSaveRecordInfo* pInfo = &m_records[i];
            if (pInfo->m_userId == userId && pInfo->m_typeId == typeId && pInfo->m_levelIndex == levelIndex)
                return GetRawInternal(i, pSize);
        }
    }
    if (pSize)
        *pSize = 0;
    return NULL;
}

// @func 0x006d1160
// SetRawNoLock under the lock.
void sub_06d1160(Unk_SerialSaveData* pData, uint32_t userId, uint32_t typeId, uint32_t levelId, const void* pRecord,
                 uint32_t size)
{
    Unk_GameTaskMgrLock lock;
    sub_06d11c0(pData, userId, typeId, levelId, pRecord, size);
}

// @func 0x006d11c0
// SetRawNoLock [N assert function name].  Ignored while sub_00727f0 returns 5 and the current
// task node passes sub_08366f0.  An existing record whose space is large enough is rewritten
// in place and moved to the end; otherwise it is deleted and a new record is appended after
// making room.  numBytes == 0 stores a record without data.
void sub_06d11c0(Unk_SerialSaveData* pSave, uint32_t userId, uint32_t typeId, uint32_t levelId, const void* pData,
                 uint32_t numBytes)
{
    if (g_15198f8.sub_00727f0() == 5 && sub_0835960(g_164a780, false) &&
        sub_08366f0(sub_0835960(g_164a780, false)))
        return;

    U32 levelIndex = pSave->sub_06d0c70(levelId);
    if (pSave->m_numLevels >= Unk_SerialSaveData::kMaxLevels && levelIndex == pSave->m_numLevels) {
        RECON_ASSERT(false, "0", SERIAL_SAVE_DATA_FILE, "SetRawNoLock", 0xeb);
        return;
    }

    if (levelIndex != pSave->m_numLevels) {
        I32 i;
        for (i = pSave->m_numRecords - 1; i >= 0; --i) {
            const Unk_SerialSaveRecordInfo* pInfo = &pSave->m_records[i];
            if (pInfo->m_userId == userId && pInfo->m_typeId == typeId && pInfo->m_levelIndex == (U16)levelIndex)
                break;
        }
        if (i >= 0) {
            Unk_SerialSaveRecordInfo* pInfo = &pSave->m_records[i];
            if (pSave->GetRecordBytesAvail(i) >= numBytes) {
                pSave->WriteRecordData(pInfo, pData, numBytes);
                I32 last = pSave->m_numRecords - 1;
                if (i < last) {
                    Unk_SerialSaveRecordInfo info = *pInfo;
                    memmove(pInfo, &pSave->m_records[i + 1], (last - i) * sizeof(Unk_SerialSaveRecordInfo));
                    pSave->m_records[last] = info;
                }
                return;
            }
            pSave->DeleteRecordData(pInfo);
            if ((U32)i < pSave->m_numRecords - 1)
                memmove(pInfo, &pSave->m_records[i + 1],
                        (pSave->m_numRecords - 1 - i) * sizeof(Unk_SerialSaveRecordInfo));
            pSave->m_numRecords--;
        }
    }

    if (numBytes >= 0x10000) {
        RECON_ASSERT(false, "0", SERIAL_SAVE_DATA_FILE, "SetRawNoLock", 0x124);
        return;
    }
    U16 recordBytes = numBytes ? (U16)(numBytes + sizeof(U16)) : 0;
    if (!pSave->DeleteOldestRecordsToMakeRoom(recordBytes))
        return;

    if (levelIndex == pSave->m_numLevels) {
        pSave->m_numLevels++;
        pSave->m_levelIds[levelIndex] = levelId;
    }

    I32 index = pSave->m_numRecords;
    pSave->m_numRecords = index + 1;
    Unk_SerialSaveRecordInfo* pInfo = &pSave->m_records[index];
    pInfo->m_userId = userId;
    pInfo->m_typeId = typeId;
    pInfo->m_levelIndex = (U16)levelIndex;
    if (numBytes != 0) {
        RECON_ASSERT(pData, "pData", SERIAL_SAVE_DATA_FILE, "SetRawNoLock", 0x143);
        pInfo->m_dataOffset = pSave->m_numBytesData;
        pSave->m_numBytesData += recordBytes;
    }
    pSave->WriteRecordData(pInfo, pData, numBytes);
}

// @func 0x006d16b0
// Byte count of record i's data (0 without data).
U16 Unk_SerialSaveData::GetRecordBytesAvail(U32 i) const
{
    RECON_ASSERT(i <= m_numRecords, "i <= m_numRecords", SERIAL_SAVE_DATA_FILE, "GetRecordBytesAvail", 0x1a8);
    RECON_ASSERT(m_numRecords <= kMaxRecords, "m_numRecords <= kMaxRecords",
                 SERIAL_SAVE_DATA_FILE, "GetRecordBytesAvail", 0x1a9);
    U32 offset = m_records[i].m_dataOffset;
    if (offset == kInvalidOffset)
        return 0;
    if (offset + sizeof(U16) > m_numBytesData) {
        RECON_ASSERT(false, "0", SERIAL_SAVE_DATA_FILE, "GetRecordBytesAvail", 0x1b3);
        return 0;
    }
    return *(const U16*)&m_data[offset];
}

// @func 0x006d17b0
void Unk_SerialSaveData::WriteRecordData(Unk_SerialSaveRecordInfo* pInfo, const void* pData, U32 numBytes)
{
    if (numBytes == 0) {
        pInfo->m_dataOffset = kInvalidOffset;
        return;
    }
    RECON_ASSERT((pInfo->m_dataOffset + sizeof(U16) + numBytes) <= m_numBytesData,
                 "(pInfo->m_dataOffset + sizeof(U16) + numBytes) <= m_numBytesData",
                 SERIAL_SAVE_DATA_FILE, "WriteRecordData", 0x1c0);
    RECON_ASSERT(pData, "pData", SERIAL_SAVE_DATA_FILE, "WriteRecordData", 0x1c1);
    U8* pRecord = &m_data[pInfo->m_dataOffset];
    *(U16*)pRecord = (U16)numBytes;
    memmove(pRecord + sizeof(U16), pData, numBytes);
}

// @func 0x006d18a0
// Empty, no callers.  UNRESOLVED: class and arguments.
void sub_06d18a0()
{
}

// @func 0x006d18b0
// Removes the record's bytes from m_data, closing the gap and moving the offsets behind it.
void Unk_SerialSaveData::DeleteRecordData(Unk_SerialSaveRecordInfo* pInfo)
{
    U32 offset = pInfo->m_dataOffset;
    if (offset == kInvalidOffset)
        return;
    RECON_ASSERT(offset <= m_numBytesData, "offset <= m_numBytesData", SERIAL_SAVE_DATA_FILE, "DeleteRecordData", 0x1d7);
    U16 recordBytes = *(const U16*)&m_data[offset];
    RECON_ASSERT(recordBytes > 0, "recordBytes > 0", SERIAL_SAVE_DATA_FILE, "DeleteRecordData", 0x1db);
    U16 nextOffset = offset + recordBytes + sizeof(U16);
    RECON_ASSERT(nextOffset <= m_numBytesData, "nextOffset <= m_numBytesData",
                 SERIAL_SAVE_DATA_FILE, "DeleteRecordData", 0x1de);

    U16 bytesToMove = 0;
    if (m_numBytesData > nextOffset) {
        bytesToMove = m_numBytesData - nextOffset;
        memmove(&m_data[offset], &m_data[nextOffset], bytesToMove);
    }
    pInfo->m_dataOffset = kInvalidOffset;
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t j = 0; j < m_numRecords; ++j) {
        Unk_SerialSaveRecordInfo* pRecord = &m_records[j];
        if (pRecord->m_dataOffset >= nextOffset && pRecord->m_dataOffset != kInvalidOffset)
            pRecord->m_dataOffset += offset - nextOffset;
    }
    m_numBytesData = offset + bytesToMove;
}

// @func 0x006d1a50
// Deletes the oldest records until one more record of numBytes fits; false when numBytes is
// larger than the buffer.
bool Unk_SerialSaveData::DeleteOldestRecordsToMakeRoom(U32 numBytes)
{
    if (numBytes > kBufferSize)
        return false;

    bool foundFree = false;
    if (m_numRecords == 0) {
        RECON_ASSERT(m_numBytesData == 0, "m_numBytesData == 0",
                     SERIAL_SAVE_DATA_FILE, "DeleteOldestRecordsToMakeRoom", 0x1fe);
        foundFree = true;
        m_numBytesData = 0;
    } else {
        U32 recordsDeleted = 0;
        do {
            if (m_numRecords - recordsDeleted + 1 <= kMaxRecords && m_numBytesData + numBytes <= kBufferSize) {
                foundFree = true;
                break;
            }
            DeleteRecordData(&m_records[recordsDeleted]);
            recordsDeleted++;
        } while (m_numRecords > recordsDeleted);
        RECON_ASSERT(foundFree, "foundFree", SERIAL_SAVE_DATA_FILE, "DeleteOldestRecordsToMakeRoom", 0x211);

        if (recordsDeleted > 0) {
            RECON_ASSERT(recordsDeleted <= m_numRecords, "recordsDeleted <= m_numRecords",
                         SERIAL_SAVE_DATA_FILE, "DeleteOldestRecordsToMakeRoom", 0x215);
            m_numRecords -= recordsDeleted;
            if (m_numRecords != 0)
                memmove(&m_records[0], &m_records[recordsDeleted], m_numRecords * sizeof(Unk_SerialSaveRecordInfo));
        }
    }
    return foundFree;
}

// @func 0x006d1bf0
// Delete a record; the lock is taken only while g_1600e10 is NULL.
bool sub_06d1bf0(Unk_SerialSaveData* pData, uint32_t userId, uint32_t typeId, uint32_t levelId)
{
    if (g_1600e10 != NULL)
        return pData->sub_06d1c70(userId, typeId, levelId);
    Unk_GameTaskMgrLock lock;
    return pData->sub_06d1c70(userId, typeId, levelId);
}

// @func 0x006d1c70
// Delete the oldest matching record; false when there is none.
bool Unk_SerialSaveData::sub_06d1c70(U32 userId, U32 typeId, U32 levelId)
{
    if (m_numRecords == 0)
        return false;
    U32 levelIndex = sub_06d0c70(levelId);
    for (U32 i = 0; i < m_numRecords; ++i) {
        const Unk_SerialSaveRecordInfo* pInfo = &m_records[i];
        if (pInfo->m_userId == userId && pInfo->m_typeId == typeId && pInfo->m_levelIndex == levelIndex) {
            DeleteInternal(i);
            return true;
        }
    }
    return false;
}

// @func 0x006d1db0
// Empty; called once by the checkpoint code (0x653f4c) with 1 and "Checkpoint".
void sub_06d1db0(Unk_SerialSaveData* pData, int32_t a, const char* text)
{
    (void)pData;
    (void)a;
    (void)text;
}

// @func 0x006d1dc0
// No callers: the second argument equals 4.  UNRESOLVED: class (first argument unused) and role.
bool sub_06d1dc0(const void* p, I32 kind)
{
    (void)p;
    return kind == 4;
}

// @func 0x006d1dd0
// Same code as 0x6d1dc0 (a second method of another class).  UNRESOLVED.
bool sub_06d1dd0(const void* p, I32 kind)
{
    (void)p;
    return kind == 4;
}

// @func 0x006d1de0
// Empty, no callers.  UNRESOLVED.
void sub_06d1de0()
{
}

// @func 0x006d1df0 sym=_GLOBAL__sub_I_serial_save_data.cpp
// Static initialiser: clears the 4-byte g_16107e4 (UNRESOLVED: its type; it has no other
// reference, accessed rip-relative: internal) and constructs g_16107e8.
// Preserve the startup write even though the game never reads this word.
static volatile U32 s_16107e4;
static struct Unk_Init688
{
    Unk_Init688() { s_16107e4 = 0; }
} s_init688;
Unk_SerialSaveData g_16107e8;
