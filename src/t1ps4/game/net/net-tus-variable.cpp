// t1ps4/src/game/net/net-tus-variable.cpp (TU 413, 0x3c8b90..0x3c8d9d, 13 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Request objects for NP title-user-storage (TUS) variables: three layouts, each with
// an init function and a status query.  The slot numbers they fill are 1-based, or
// 100-based for ranges.  No callers or vtable references were found in the image, so
// the functions are written as members of placeholder classes.
//
// Names with image evidence: Init, npId (assert in 0x3c8b90).  Others are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"

#define NET_TUS_VARIABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-tus-variable.cpp"

// NP user id (0x24 bytes). [V: copied as 32 + 4 bytes]
struct Unk_NpId
{
    uint8_t data[0x24];
};

// Variable request for one user (0x10b0 bytes).
class Unk_TusVariableRequest
{
public:
    bool Init(const Unk_NpId* npId);
    bool SetAll(int64_t value);
    bool sub_03c8c50();
    bool SetFirst(uint32_t unused, int64_t value);
    bool IsFailed(bool* pBusy) const;

    uint8_t  pad_0000[0xf00];
    uint32_t m_slots[0x20];      // +0xf00
    int64_t  m_values[0x20];     // +0xf80
    Unk_NpId m_npId;             // +0x1080
    int32_t  m_result;           // +0x10a4
    uint32_t m_numSlots;         // +0x10a8
};

// @func 0x003c8b90
// Name: Init [string-evidence: assert function name, expression 'npId' (0x15)].
bool Unk_TusVariableRequest::Init(const Unk_NpId* npId)
{
    RECON_ASSERT(npId, "npId", NET_TUS_VARIABLE_FILE, "Init", 0x15);
    m_npId = *npId;
    m_numSlots = 0x19;
    for (uint64_t i = 0; i < m_numSlots; i++)
        m_slots[i] = i + 1;
    return true;
}

// @func 0x003c8c20
bool Unk_TusVariableRequest::SetAll(int64_t value)
{
    for (uint64_t i = 0; i < m_numSlots; i++)
        m_values[i] = value;
    return true;
}

// @func 0x003c8c50
bool Unk_TusVariableRequest::sub_03c8c50()
{
    return true;
}

// @func 0x003c8c60
bool Unk_TusVariableRequest::SetFirst(uint32_t unused, int64_t value)
{
    m_values[0] = value;
    return true;
}

// @func 0x003c8c70
bool Unk_TusVariableRequest::IsFailed(bool* pBusy) const
{
    *pBusy = false;
    return m_result < 0;
}

// Variable request for up to 32 users (0x10a0 bytes): 0x78-byte result per user.
struct Unk_TusUserResult
{
    uint8_t pad_00[0x58];
    int64_t m_value;             // +0x58
    uint8_t pad_60[0x18];
};

class Unk_TusMultiUserRequest
{
public:
    bool Init(const char* onlineId);
    bool SetSlotRange(int32_t first, uint32_t last);
    bool IsFailed(bool* pBusy) const;
    int64_t GetValue(uint64_t user) const;
    int64_t GetTotal() const;

    Unk_TusUserResult m_results[0x20];   // +0x000
    char              m_onlineId[0x14];  // +0xf00
    uint32_t          m_slots[0x20];     // +0xf14
    uint8_t           pad_f94[0x104];
    int32_t           m_result;          // +0x1098
    uint32_t          m_numSlots;        // +0x109c
};

// @func 0x003c8c80
bool Unk_TusMultiUserRequest::Init(const char* onlineId)
{
    m_numSlots = 0x20;
    for (uint64_t i = 0; i < m_numSlots; i++)
        m_slots[i] = i + 1;
    strcpy(m_onlineId, onlineId);
    return true;
}

// @func 0x003c8cc0
bool Unk_TusMultiUserRequest::SetSlotRange(int32_t first, uint32_t last)
{
    m_numSlots = 1 - first + last;
    for (int32_t i = first; i <= last; i++)
        m_slots[i] = i + 100;
    return true;
}

// @func 0x003c8d00
bool Unk_TusMultiUserRequest::IsFailed(bool* pBusy) const
{
    *pBusy = false;
    return m_result < 0;
}

// @func 0x003c8d10
int64_t Unk_TusMultiUserRequest::GetValue(uint64_t user) const
{
    return m_results[user].m_value;
}

// @func 0x003c8d20
int64_t Unk_TusMultiUserRequest::GetTotal() const
{
    int64_t total = 0;
    for (uint64_t i = 0; i < m_numSlots; i++)
        total += m_results[i].m_value;
    return total;
}

// Single variable request (0xa0 bytes).
class Unk_TusSingleRequest
{
public:
    bool Init(const char* onlineId);
    bool SetSlot(int32_t slot, int64_t value);
    bool IsFailed(bool* pBusy) const;

    uint8_t  pad_00[0x78];
    char     m_onlineId[0x14];   // +0x78
    int32_t  m_slot;             // +0x8c
    int64_t  m_value;            // +0x90
    int32_t  m_result;           // +0x98
};

// @func 0x003c8d50
bool Unk_TusSingleRequest::Init(const char* onlineId)
{
    strcpy(m_onlineId, onlineId);
    return true;
}

// @func 0x003c8d70
bool Unk_TusSingleRequest::SetSlot(int32_t slot, int64_t value)
{
    m_value = value;
    m_slot = slot + 100;
    return true;
}

// @func 0x003c8d90
bool Unk_TusSingleRequest::IsFailed(bool* pBusy) const
{
    *pBusy = false;
    return m_result < 0;
}
