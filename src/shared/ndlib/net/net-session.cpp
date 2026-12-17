// net-session.cpp
//
// TU 1035 (0x99ef80..0x9a257a, 88 functions).  Reconstruction by o55-ndnet-7.
// Original path (assert file string of AddMember / GetMemberByIndex / SetInternalData /
// SetMemberData):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session.cpp
//
// The network session base class (Unk_NetSession, base vtable vt_14ea2c0; layout and slot
// table in unk/sce-net.h).  It holds up to 12 member records (field_710, 0x180 bytes each),
// a self member used without a session (field_1910), the room's internal data and the NP
// (Web API) session record.  Events are sent to members through the signaling connections
// of g_1524840 (slot +0x48 by the member's connection index).  Room operations go through
// the session manager in field_08 (the LAN / ND managers of net-session-manager-*.cpp).
// The 'ND Session' threads ('Join ND Session', 'Create ND Session', ... thread names from
// the image) call the Web API object g_1a92110 under the session mutex (field_6b0).
//
// Six functions are free functions with the session as first argument: they were declared
// that way (unk/sce-net.h) for the managers before this TU was reconstructed.
// sub_09a20c0 is the QuickSort template of corelib/util/bigsort.h ('jstack <= (I32)
// bufferSize', line 0x4f), instantiated here for the member sort of sub_09a0cf0.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT
#include "unk/startup.h"         // g_1524a70, InitializeThreadAllocStack
#include "unk/corelib-memory.h"  // FreeThreadAllocStack
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/save.h"            // sub_09b0ec0
#include "unk/sce-net.h"         // Unk_NetSession, g_1524840, g_1a92110, Unk_NdNetInfo
#include "../../corelib/system/platform/mutex-ps4.h"    // Lock, Unlock
#include "../../corelib/system/platform/thread-ps4.h"   // CreateThread, sub_0c823c0

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session.cpp";

// Element of the member sort in sub_09a0cf0 (0x18 bytes) [V 0x9a0df3..0x9a0e35, 0x9a1090].
// File-local: no other TU touches it.
struct Unk_NetSessionSortEntry {
    Unk_NetSessionMember* m_pMember;   // +0x00 [V]
    bool                  m_isHost;    // +0x08 [V] member id == host id
    uint8_t               pad_09[3];
    int32_t               field_0c;    // +0x0c [V] value of the host member
    int32_t               field_10;    // +0x10 [V] value: data byte 9, or player slot +0x30
    uint8_t               pad_14[4];
};
int32_t sub_09a1090(const Unk_NetSessionSortEntry* a, const Unk_NetSessionSortEntry* b);

// Starts a detached thread (stack 0x8000, priority 0x2bb, all CPUs) [V 0x99f67b].  A macro so
// that the name is a literal (the original copies it with immediate stores; stock clang 3.8.1 calls strcpy).
// The original stores the characters first and the terminator as a separate byte [V 0x99fa71,
// 0x99fb6f]: the copy is strlen(name) bytes followed by the NUL.
#define Unk_StartSessionThread(name, entry, arg)    \
    do {                                            \
        Unk_ThreadAttr attr_;                       \
        attr_.field_00 = 0x8000;                    \
        attr_.field_08 = 0x2bb;                     \
        attr_.m_cpuAffinity = 0xffffffff;           \
        attr_.field_10 = 0;                         \
        const size_t len_ = strlen(name);           \
        memcpy(attr_.field_14, (name), len_);       \
        attr_.field_14[len_] = 0;                   \
        CreateThread(&attr_, (entry), (arg));       \
    } while (0)

static inline Unk_Mutex* Unk_SessionMutex(Unk_NetSession* pSession)
{
    return (Unk_Mutex*)pSession->field_6b0;
}

// @func 0x0099ef80 sym=_ZL11sub_099ef80PcmPKcz
// @func 0x0099f040 sym=_ZL11sub_099f040PKcibS0_z
ND_TU_STATIC_HELPERS(sub_099ef80, sub_099f040)

// @func 0x0099f160
// Init: no member in use, serial base 0x1234, states set to "done".
int32_t Unk_NetSession::sub_099f160()
{
    for (int i = 0; i < 12; ++i)
        field_710[i].field_e0 = false;
    field_1a90 = 0x1234;
    field_a8 = 0;
    field_c0 = 0;
    field_210 = 0;
    field_fc = 0;
    field_200 = 0;
    field_204 = 0;
    field_18 = 0;
    field_1a9c = false;
    field_1a9d = true;
    field_a1 = true;
    field_b0 = true;
    field_b8 = true;
    field_c8 = true;
    field_d0 = true;
    field_d8 = true;
    field_e0 = true;
    field_e8 = true;
    field_f0 = true;
    field_6d0 = true;
    field_6d1 = true;
    field_6d2 = true;
    field_1aa0 = 0;
    field_208 = 0;
    field_20c = 0;
    field_08 = NULL;
    __builtin_memset(field_1ae4, 0, sizeof(field_1ae4));
    field_678.data[0] = 0;
    field_6a8 = true;
    return 0;
}

// @func 0x0099f2c0
int32_t Unk_NetSession::sub_099f2c0()
{
    sub_099f380(this);
    sub_099f420();
    field_08 = NULL;
    return 0;
}

// @func 0x0099f380
// Removes every member (sub_09a0b10 by name, inlined) and returns -1.
int32_t sub_099f380(Unk_NetSession* pSession)
{
    for (int i = 0; i < 12; ++i) {
        if (pSession->field_710[i].field_e0) {
            sub_09a0b10(pSession, pSession->field_710[i].field_00.data);
            pSession->field_710[i].field_e0 = false;
        }
    }
    return -1;
}

// @func 0x0099f420
int32_t Unk_NetSession::sub_099f420()
{
    int32_t result = 0;
    if (field_08)
        result = field_08->vf_48(this);
    vf_40();
    return result;
}

// @func 0x0099f460
int32_t sub_099f460(Unk_NetSession* pSession, void* pManager)
{
    pSession->field_08 = (Unk_NetSessionMgr*)pManager;
    return 0;
}

// @func 0x0099f470
int32_t Unk_NetSession::sub_099f470(uint32_t value)
{
    field_14 = value;
    return 0;
}

// @func 0x0099f480
void Unk_NetSession::sub_099f480()
{
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(this), 0xffffffff);
    g_1a92110.CreateNpSession(&field_6d8);
    field_678 = g_1a92110.field_4c;
    field_6d0 = true;
    Unlock(Unk_SessionMutex(this));
    FreeThreadAllocStack();
}

// @func 0x0099f500
void Unk_NetSession::sub_099f500()
{
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(this), 0xffffffff);
    g_1a92110.sub_0c0a350(field_678.data, &field_6d8);
    field_6d1 = true;
    Unlock(Unk_SessionMutex(this));
    FreeThreadAllocStack();
}

// @func 0x0099f560
void Unk_NetSession::sub_099f560()
{
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(this), 0xffffffff);
    g_1a92110.sub_0c0a4a0(&field_678);
    field_6d2 = true;
    Unlock(Unk_SessionMutex(this));
    FreeThreadAllocStack();
}

// @func 0x0099f5b0
void Unk_NetSession::sub_099f5b0()
{
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(this), 0xffffffff);
    g_1a92110.sub_0c0a6b0(field_678.data);
    Unlock(Unk_SessionMutex(this));
    FreeThreadAllocStack();
}

// @func 0x0099f600
void Unk_NetSession::sub_099f600(const char* pTo, const char* pMessage)
{
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(this), 0xffffffff);
    g_1a92110.sub_0c0a560(field_678.data, pTo, pMessage);
    Unlock(Unk_SessionMutex(this));
    FreeThreadAllocStack();
}

// Thread entries: static, each referenced only by its starter in this TU [V xrefs].
static void* sub_099f6e0(void* arg);
static void* sub_099f7b0(void* arg);
static void* sub_099f8a0(void* arg);
static void* sub_099f9c0(void* arg);
static void* sub_099fa90(void* arg);
static void* sub_099fb80(void* arg);

// @func 0x0099f660
void Unk_NetSession::sub_099f660()
{
    field_6d2 = false;
    if (field_678.data[0])
        Unk_StartSessionThread("Join ND Session", sub_099f6e0, this);
}

// @func 0x0099f6e0
void* sub_099f6e0(void* arg)
{
    Unk_NetSession* pSession = (Unk_NetSession*)arg;
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(pSession), 0xffffffff);
    g_1a92110.sub_0c0a4a0(&pSession->field_678);
    pSession->field_6d2 = true;
    Unlock(Unk_SessionMutex(pSession));
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099f740
void Unk_NetSession::sub_099f740(Unk_NetSessionInvite* pReq)
{
    if (field_678.data[0])
        Unk_StartSessionThread("Send Nd Session Invite", sub_099f7b0, pReq);
}

// @func 0x0099f7b0
void* sub_099f7b0(void* arg)
{
    Unk_NetSessionInvite* pReq = (Unk_NetSessionInvite*)arg;
    Unk_NetSession* pSession = pReq->m_pSession;
    const char* pTo = pReq->m_pTo;
    const char* pMessage = pReq->m_pMessage;
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(pSession), 0xffffffff);
    g_1a92110.sub_0c0a560(pSession->field_678.data, pTo, pMessage);
    Unlock(Unk_SessionMutex(pSession));
    FreeThreadAllocStack();
    pReq->m_done = true;
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099f830
void Unk_NetSession::sub_099f830(Unk_NetSessionMultiInvite* pReq)
{
    if (field_678.data[0])
        Unk_StartSessionThread("Send Nd Session Multiple Invite", sub_099f8a0, pReq);
}

// @func 0x0099f8a0
void* sub_099f8a0(void* arg)
{
    Unk_NetSessionMultiInvite* pReq = (Unk_NetSessionMultiInvite*)arg;
    for (uint32_t i = 0; i < pReq->m_count; ++i) {
        Unk_NetSessionInvite* pInvite = &pReq->m_invites[i];
        Unk_NetSession* pSession = pInvite->m_pSession;
        const char* pTo = pInvite->m_pTo;
        const char* pMessage = pInvite->m_pMessage;
        InitializeThreadAllocStack();
        Lock(Unk_SessionMutex(pSession), 0xffffffff);
        g_1a92110.sub_0c0a560(pSession->field_678.data, pTo, pMessage);
        Unlock(Unk_SessionMutex(pSession));
        FreeThreadAllocStack();
        pInvite->m_done = true;
    }
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099f960
void Unk_NetSession::sub_099f960()
{
    if (field_678.data[0])
        Unk_StartSessionThread("Leave ND Session", sub_099f9c0, this);
}

// @func 0x0099f9c0
void* sub_099f9c0(void* arg)
{
    Unk_NetSession* pSession = (Unk_NetSession*)arg;
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(pSession), 0xffffffff);
    g_1a92110.sub_0c0a6b0(pSession->field_678.data);
    Unlock(Unk_SessionMutex(pSession));
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099fa20
void Unk_NetSession::sub_099fa20()
{
    field_6d0 = false;
    if (field_18)
        Unk_StartSessionThread("Create ND Session", sub_099fa90, this);
}

// @func 0x0099fa90
void* sub_099fa90(void* arg)
{
    Unk_NetSession* pSession = (Unk_NetSession*)arg;
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(pSession), 0xffffffff);
    g_1a92110.CreateNpSession(&pSession->field_6d8);
    pSession->field_678 = g_1a92110.field_4c;
    pSession->field_6d0 = true;
    Unlock(Unk_SessionMutex(pSession));
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099fb10
void Unk_NetSession::sub_099fb10()
{
    field_6d1 = false;
    if (field_18)
        Unk_StartSessionThread("Update ND Session Data", sub_099fb80, this);
}

// @func 0x0099fb80
void* sub_099fb80(void* arg)
{
    Unk_NetSession* pSession = (Unk_NetSession*)arg;
    InitializeThreadAllocStack();
    Lock(Unk_SessionMutex(pSession), 0xffffffff);
    g_1a92110.sub_0c0a350(pSession->field_678.data, &pSession->field_6d8);
    pSession->field_6d1 = true;
    Unlock(Unk_SessionMutex(pSession));
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0099fbe0
// Member in use whose online id text equals pName.
Unk_NetSessionMember* Unk_NetSession::sub_099fbe0(const char* pName)
{
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && strcmp(field_710[i].field_00.data, pName) == 0)
            return &field_710[i];
    }
    return NULL;
}

// @func 0x0099fdb0
Unk_NetSessionMember* sub_099fdb0(Unk_NetSession* pSession, uint32_t id)
{
    for (int i = 0; i < 12; ++i) {
        if (pSession->field_710[i].field_e0 && pSession->field_710[i].field_e8 == id)
            return &pSession->field_710[i];
    }
    return NULL;
}

// @func 0x0099ff10
Unk_NetSessionMember* Unk_NetSession::GetMemberByIndex(int32_t index)
{
    RECON_ASSERT(index >= 0, "index >= 0", s_file, "GetMemberByIndex", 0x136);
    if (field_710[index].field_e0)
        return &field_710[index];
    return NULL;
}

// @func 0x0099ff80
Unk_NetSessionMember* Unk_NetSession::sub_099ff80()
{
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && field_710[i].field_e8 == field_1a98)
            return &field_710[i];
    }
    return NULL;
}

// @func 0x009a0120
// Same code as sub_099ff80.  INFERRED: the const overload.
const Unk_NetSessionMember* Unk_NetSession::sub_09a0120() const
{
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && field_710[i].field_e8 == field_1a98)
            return &field_710[i];
    }
    return NULL;
}

// @func 0x009a02c0
// Local member; the self member field_1910 without a session.
Unk_NetSessionMember* Unk_NetSession::sub_09a02c0()
{
    if (field_18 == 0)
        return &field_1910;
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && field_710[i].field_e8 == field_1a94)
            return &field_710[i];
    }
    return NULL;
}

// @func 0x009a0470
void Unk_NetSession::sub_09a0470(uint32_t id)
{
    field_1a94 = id;
}

// @func 0x009a0480
void Unk_NetSession::sub_09a0480(uint32_t id)
{
    field_1a98 = id;
}

// @func 0x009a0490
bool Unk_NetSession::sub_09a0490(uint32_t id) const
{
    return field_1a94 == id;
}

// @func 0x009a04a0
bool Unk_NetSession::sub_09a04a0(uint32_t id) const
{
    return field_1a98 == id;
}

// @func 0x009a04b0
// AddMember [N]: a = the member is the local one (no connection), b = it is the host.
// Returns the member serial, or -1 when all 12 records are in use.
int32_t sub_09a04b0(Unk_NetSession* pSession, const Unk_NetSessionMemberDesc* pDesc, uint8_t a,
                    uint8_t b)
{
    Unk_NetSessionMember* pExisting = pSession->sub_099fbe0(pDesc->field_10.data);
    if (pExisting)
        return pExisting->field_e4;

    int i;
    for (i = 0; i < 12; ++i) {
        if (!pSession->field_710[i].field_e0)
            break;
    }
    if (i == 12)
        return -1;

    Unk_NetSessionMember* pMember = &pSession->field_710[i];
    int32_t conn = 0;
    if (!a)
        conn = g_1524840->vf_20(&pDesc->field_10);
    pMember->field_f0 = conn;
    pMember->field_d8 = pDesc->field_08;
    pMember->field_e8 = pDesc->field_38;
    pMember->field_ec = pDesc->field_3b;
    pMember->field_00 = pDesc->field_10;
    pMember->field_e0 = true;
    pMember->field_e4 = pSession->field_1a90++;
    pMember->field_f8 = 0;
    pMember->field_17c = false;
    if (pDesc->field_50 == 1) {
        pMember->field_f8 = (uint32_t)pDesc->field_48->field_18;
        RECON_ASSERT(pMember->field_f8 <= 0x40,
                     "member->m_binDataSize <= SCE_NP_MATCHING2_ROOMMEMBER_BIN_ATTR_INTERNAL_MAX_SIZE",
                     s_file, "AddMember", 0x19c);
        memcpy(pMember->field_fc, pDesc->field_48->field_10, pMember->field_f8);
    }
    if (a)
        pSession->field_1a94 = pMember->field_e8;
    if (b)
        pSession->field_1a98 = pMember->field_e8;

    uint32_t count = pSession->sub_09a0910();
    RECON_ASSERT(pSession->field_208 > 0, "m_roomSize > 0", s_file, "AddMember", 0x1a5);
    if (count > pSession->field_208)
        pSession->sub_09a09b0(pMember->field_e8, false);
    else
        pSession->vf_48(pMember);
    pSession->field_1ae4[i] = false;
    return pMember->field_e4;
}

// @func 0x009a0910
// Members in use; without a session 1 + the net info flag (slot +0x00 of its +0x28 object).
uint32_t Unk_NetSession::sub_09a0910()
{
    if (field_18) {
        uint32_t count = 0;
        for (int i = 0; i < 12; ++i)
            count += field_710[i].field_e0;
        return count;
    }
    return Unk_GetNdNetInfo()->field_28->vf_00() + 1;
}

// @func 0x009a09b0
// Kicks member `id` through the manager (slot +0x60), once per member record.
int32_t Unk_NetSession::sub_09a09b0(uint32_t id, bool flag)
{
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && field_710[i].field_e8 == id) {
            if (field_1ae4[i])
                return 0;
            field_1ae4[i] = true;
            break;
        }
    }
    return field_08->vf_60(this, id, flag);
}

// @func 0x009a0b10
// Removes the member named pMsg (online id text); -1 when there is none.
int32_t sub_09a0b10(Unk_NetSession* pSession, const void* pMsg)
{
    Unk_NetSessionMember* pMember = pSession->sub_099fbe0((const char*)pMsg);
    if (!pMember)
        return -1;
    pSession->vf_50(pMember);
    g_1524840->vf_38(pMember->field_f0);
    pMember->field_f0 = -1;
    pMember->field_e0 = false;
    return 0;
}

// @func 0x009a0b70
// True without a session or when the local member is the host.
bool sub_09a0b70(Unk_NetSession* pSession)
{
    return pSession->field_18 == 0 || pSession->field_1a94 == pSession->field_1a98;
}

// @func 0x009a0b90
bool Unk_NetSession::sub_09a0b90() const
{
    return field_a0;
}

// @func 0x009a0ba0
void Unk_NetSession::sub_09a0ba0(uint32_t bits)
{
    field_f8 = bits;
}

// @func 0x009a0bb0
int32_t Unk_NetSession::sub_09a0bb0() const
{
    if (!field_a1)
        return 1;
    return field_a4 < 0 ? 2 : 3;
}

// @func 0x009a0bd0
int32_t Unk_NetSession::sub_09a0bd0() const
{
    if (!field_b0)
        return 1;
    return field_b4 < 0 ? 2 : 3;
}

// @func 0x009a0bf0
uint32_t* Unk_NetSession::sub_09a0bf0()
{
    return sub_09a0bd0() == 3 ? &field_210 : NULL;
}

// @func 0x009a0c20
int32_t Unk_NetSession::sub_09a0c20() const
{
    if (!field_b8)
        return 1;
    if (field_bc < 0)
        return 2;
    return field_c0 != 0 ? 3 : -1;
}

// @func 0x009a0c60
uint32_t Unk_NetSession::sub_09a0c60() const
{
    if (field_18 == 0)
        return 1;
    uint32_t count = 0;
    for (int i = 0; i < 12; ++i)
        count += field_710[i].field_e0;
    return count;
}

// @func 0x009a0ce0
// Returns 0; arguments UNRESOLVED (none read).
int32_t Unk_NetSession::sub_09a0ce0()
{
    return 0;
}

// @func 0x009a0cf0
// Member list; without a session only the self member (NP id of the manager).  Unsorted,
// the host comes first; sorted: host first, then by sub_09a1090.
int32_t Unk_NetSession::sub_09a0cf0(Unk_NetSessionMemberList* pOut, bool sorted)
{
    pOut->m_count = 0;
    if (field_18 == 0) {
        field_1910.field_00 = field_08->field_08;
        field_1910.field_58 = false;
        pOut->m_members[pOut->m_count++] = &field_1910;
        return 0;
    }
    if (!sorted) {
        for (int i = 0; i < 12; ++i) {
            Unk_NetSessionMember* pMember = &field_710[i];
            if (!pMember->field_e0)
                continue;
            if (pOut->m_count != 0 && field_1a98 == pMember->field_e8) {
                pOut->m_members[pOut->m_count++] = pOut->m_members[0];
                pOut->m_members[0] = pMember;
            } else {
                pOut->m_members[pOut->m_count++] = pMember;
            }
        }
        return 0;
    }

    Unk_NetSessionSortEntry entries[12];
    int32_t hostValue = 0;
    for (int i = 0; i < 12; ++i) {
        Unk_NetSessionMember* pMember = &field_710[i];
        if (!pMember->field_e0)
            continue;
        uint32_t n = pOut->m_count;
        const uint8_t* pData = sub_09a1020(pMember->field_00.data);
        entries[n].m_pMember = pMember;
        const bool isHost = field_1a98 == pMember->field_e8;
        entries[n].m_isHost = isHost;
        int32_t value = pData ? pData[9] : 0;
        entries[n].field_10 = value;
        Unk_NdNetPlayer* pPlayer = Unk_GetNdNetInfo()->field_10->vf_10(&pMember->field_00, 0);
        if (pPlayer && pPlayer->vf_30() != -1) {
            value = pPlayer->vf_30();
            entries[n].field_10 = value;
        }
        if (isHost)
            hostValue = value;
        pOut->m_count++;
    }
    for (uint32_t i = 0; i < pOut->m_count; ++i)
        entries[i].field_0c = hostValue;
    if (pOut->m_count >= 2) {
        ScopedTempAllocator temp("", 0, "");
        uint64_t size = pOut->m_count * sizeof(Unk_NetSessionSortEntry);
        int32_t* pStack = (int32_t*)new uint8_t[size];
        sub_09a20c0(entries, pOut->m_count, sub_09a1090, pStack, (uint32_t)size);
    }
    for (uint32_t i = 0; i < pOut->m_count; ++i)
        pOut->m_members[i] = entries[i].m_pMember;
    return 0;
}

// @func 0x009a1020
// The member's 0x28-byte data (the local member's is m_meBinData), or NULL.
const uint8_t* Unk_NetSession::sub_09a1020(const char* pName)
{
    if (field_18) {
        Unk_NetSessionMember* pMember = sub_099fbe0(pName);
        if (!pMember)
            return NULL;
        if (pMember != sub_09a02c0())
            return pMember->field_f8 == 0x28 ? pMember->field_fc : NULL;
    }
    return field_1aa0 == 0x28 ? m_meBinData : NULL;
}

// @func 0x009a1090
// Sort order: the host first, then members whose value equals the host's, then by address.
int32_t sub_09a1090(const Unk_NetSessionSortEntry* a, const Unk_NetSessionSortEntry* b)
{
    if (a->m_isHost)
        return -1;
    if (a->field_10 == b->field_10)
        return a < b ? -1 : 1;
    return a->field_10 == a->field_0c ? -1 : 1;
}

// @func 0x009a10d0
int32_t Unk_NetSession::sub_09a10d0() const
{
    if (!field_c8)
        return 1;
    return field_cc < 0 ? 2 : 3;
}

// @func 0x009a10f0
int32_t Unk_NetSession::sub_09a10f0(bool flag)
{
    if (field_08)
        return field_08->vf_50(this, flag);
    return 2;
}

// @func 0x009a1120
int32_t Unk_NetSession::sub_09a1120() const
{
    if (!field_d0)
        return 1;
    return field_d4 < 0 ? 2 : 3;
}

// @func 0x009a1140
int32_t Unk_NetSession::sub_09a1140(bool flag)
{
    if (field_08)
        return field_08->vf_58(this, flag);
    return 2;
}

// @func 0x009a1170
int32_t Unk_NetSession::sub_09a1170()
{
    return field_08->vf_90(this);
}

// @func 0x009a1190
int32_t Unk_NetSession::sub_09a1190()
{
    return field_08->vf_98(this);
}

// @func 0x009a11b0
int32_t Unk_NetSession::sub_09a11b0(uint32_t flags)
{
    return field_08->vf_70(this, flags);
}

// @func 0x009a11d0
int32_t Unk_NetSession::sub_09a11d0(uint32_t id)
{
    return field_08->vf_68(this, id);
}

// @func 0x009a11f0
// Type 0 and 0x57: internal data (field_100, at most 0x100 bytes); 0x58: room name.
int32_t Unk_NetSession::SetInternalData(int32_t type, const void* pData, uint32_t size)
{
    int32_t result = 0;
    if (size <= 0x100) {
        switch (type) {
        case 0:
        case 0x57:
            memcpy(field_100, pData, size);
            field_fc = size;
            break;
        case 0x58:
            strcpy(field_20, (const char*)pData);
            break;
        }
    } else {
        RECON_ASSERT_FAIL("size <= SCE_NP_MATCHING2_ROOM_BIN_ATTR_INTERNAL_MAX_SIZE", s_file,
                          "SetInternalData", "", 0x2f0);
        result = -1;
    }
    return result;
}

// @func 0x009a1290
int32_t Unk_NetSession::sub_09a1290(void* pOut, uint32_t size) const
{
    if (field_fc < size)
        return -1;
    memcpy(pOut, field_100, field_fc);
    return 0;
}

// @func 0x009a12d0
int32_t Unk_NetSession::sub_09a12d0(bool flag)
{
    return field_08->vf_80(this, flag);
}

// @func 0x009a12f0
int32_t Unk_NetSession::sub_09a12f0() const
{
    if (!field_d8)
        return 1;
    return field_dc < 0 ? 2 : 3;
}

// @func 0x009a1310
int32_t Unk_NetSession::sub_09a1310(const uint16_t* p, int32_t count)
{
    return field_08->vf_88(this, p, count);
}

// @func 0x009a1340
int32_t Unk_NetSession::sub_09a1340() const
{
    if (!field_e0)
        return 1;
    return field_e4 < 0 ? 2 : 3;
}

// @func 0x009a1360
// Sends pEvent to member `id`: delivered locally (sub_03b02a0, -0.05) when it is the local
// member, otherwise through vf_08 with that member's bit.
void Unk_NetSession::vf_00(Unk_NetEvent* pEvent, uint32_t id)
{
    for (int i = 0; i < 12; ++i) {
        if (field_710[i].field_e0 && field_710[i].field_e8 == id) {
            if (field_1a94 == id)
                sub_03b02a0(pEvent, -0.05f);
            else
                vf_08(pEvent, 1u << i);
        }
    }
}

// @func 0x009a13f0
// Sends pEvent to the members in `mask` (bit = record index).  Remote members whose
// connection is ready (slot +0x38, or no connection) are listed by id and the list goes to
// the host's connection; the host and members that are not ready get the event directly.
void Unk_NetSession::vf_08(Unk_NetEvent* pEvent, uint32_t mask)
{
    sub_03b02a0(pEvent, -0.05f);
    uint32_t count = 0;
    uint32_t direct = 0;
    uint16_t ids[12];
    for (int i = 0; i < 12; ++i) {
        Unk_NetSessionMember* pMember = &field_710[i];
        if (!pMember->field_e0 || pMember->field_e8 == field_1a94)
            continue;
        uint32_t bit = 1u << i;
        if (!(mask & (1u << i)))
            continue;
        if (pMember->field_e8 != field_1a98) {
            Unk_NpConnIface* pConn = g_1524840->vf_48(pMember->field_f0);
            if (!pConn || pConn->vf_38()) {
                ids[count++] = (uint16_t)pMember->field_e8;
                continue;
            }
        }
        direct |= bit;
    }
    for (int i = 0; i < 12; ++i) {
        Unk_NetSessionMember* pMember = &field_710[i];
        if (!pMember->field_e0 || pMember->field_e8 == field_1a94)
            continue;
        Unk_NpConnIface* pConn = g_1524840->vf_48(pMember->field_f0);
        if (!pConn)
            continue;
        uint32_t bit = (1u << i) & direct;
        if (count != 0 && pMember->field_e8 == field_1a98)
            pConn->vf_58()->sub_0998090(pEvent, count, ids, bit == 0);
        else if (bit)
            pConn->vf_58()->sub_0998090(pEvent, 0, NULL, true);
    }
}

// @func 0x009a1630
void Unk_NetSession::vf_10(Unk_NetEvent* pEvent)
{
    vf_08(pEvent, 0xffffffff);
}

// @func 0x009a1640
void Unk_NetSession::vf_18(Unk_NetEvent* pEvent)
{
    Unk_NetSessionMember* pHost = sub_099ff80();
    if (pHost)
        vf_00(pEvent, pHost->field_e8);
}

// @func 0x009a1680
// True when every remote member (not in pOther, when given) has the voice flag
// (Unk_9a3a00::sub_09a3bf0) set.
bool Unk_NetSession::sub_09a1680(Unk_NetSession* pOther)
{
    Unk_NetSessionMemberList list;
    sub_09a0cf0(&list, false);
    for (uint32_t i = 0; i < list.m_count; ++i) {
        Unk_NetSessionMember* pMember = list.m_members[i];
        if (pMember == sub_09a02c0())
            continue;
        Unk_NpConnIface* pConn = g_1524840->vf_48(pMember->field_f0);
        if (!pConn)
            continue;
        if (pOther && pOther->sub_099fbe0(pMember->field_00.data))
            continue;
        if (!pConn->vf_60()->sub_09a3bf0())
            return false;
    }
    return true;
}

// @func 0x009a1880
// True when no remote member (not in pOther, when given) has the voice flag set.
bool Unk_NetSession::sub_09a1880(Unk_NetSession* pOther)
{
    Unk_NetSessionMemberList list;
    sub_09a0cf0(&list, false);
    for (uint32_t i = 0; i < list.m_count; ++i) {
        Unk_NetSessionMember* pMember = list.m_members[i];
        if (pMember == sub_09a02c0())
            continue;
        Unk_NpConnIface* pConn = g_1524840->vf_48(pMember->field_f0);
        if (!pConn)
            continue;
        if (pOther && pOther->sub_099fbe0(pMember->field_00.data))
            continue;
        if (pConn->vf_60()->sub_09a3bf0())
            return false;
    }
    return true;
}

// @func 0x009a1a80
// Sets the voice flag of every remote member not in pOther (when given).
void Unk_NetSession::sub_09a1a80(bool mute, Unk_NetSession* pOther)
{
    Unk_NetSessionMemberList list;
    sub_09a0cf0(&list, false);
    for (uint32_t i = 0; i < list.m_count; ++i) {
        Unk_NetSessionMember* pMember = list.m_members[i];
        if (pMember == sub_09a02c0())
            continue;
        Unk_NpConnIface* pConn = g_1524840->vf_48(pMember->field_f0);
        if (!pConn)
            continue;
        if (pOther && pOther->sub_099fbe0(pMember->field_00.data))
            continue;
        pConn->vf_60()->sub_09a3bb0(mute);
    }
}

// @func 0x009a1c70
// SetMemberData [N]: through the manager (slot +0x78), then copied into the local member.
int32_t Unk_NetSession::SetMemberData(const void* pData, uint32_t size)
{
    if (!field_08)
        return -1;
    int32_t result = field_08->SetMemberData(this, pData, size);
    if (result != 0)
        return result;
    Unk_NetSessionMember* pMe = sub_09a02c0();
    if (pMe) {
        memcpy(pMe->field_fc, m_meBinData, field_1aa0);
        pMe->field_f8 = field_1aa0;
    } else {
        RECON_ASSERT_FAIL("0", s_file, "SetMemberData", "", 0x3e0);
    }
    return 0;
}

// @func 0x009a1d10
// Returns 0; arguments UNRESOLVED (none read).
int32_t Unk_NetSession::sub_09a1d10()
{
    return 0;
}

// @func 0x009a1d20
// AND of byte 8 of every member's data, OR bit 3 of product configuration +0x1cc.
uint32_t Unk_NetSession::sub_09a1d20()
{
    Unk_NetSessionMemberList list;
    sub_09a0cf0(&list, false);
    uint32_t flags = 0xffffffff;
    for (uint32_t i = 0; i < list.m_count; ++i) {
        const uint8_t* pData = sub_09a1020(list.m_members[i]->field_00.data);
        if (pData)
            flags &= pData[8];
    }
    // INFERRED: read as a 32-bit word (mov eax, [rax+0x1cc]) [V 0x9a1ee5].
    const uint8_t* pCfg = (const uint8_t*)sub_09b0ec0(g_1524a70.field_00);
    return (*(const uint32_t*)(pCfg + 0x1cc) & 8) | flags;
}

// @func 0x009a1f00
void Unk_NetSession::vf_28()
{
    field_10 = false;
}

// @func 0x009a1f10
void Unk_NetSession::vf_38()
{
    field_10 = false;
}

// @func 0x009a1f20
void Unk_NetSession::vf_60()
{
    field_10 = true;
}

// @func 0x009a1f30
// The host changed: its NP id goes into the session record, which the host re-sends.
void Unk_NetSession::vf_68()
{
    const Unk_NetSessionMember* pHost = sub_09a0120();
    field_6d8.field_10 = pHost->field_00;
    if (field_1a98 == field_1a94)
        sub_099fb10();
}

// @func 0x009a1fd0
// Display name: the online id, or '[tag] id' (4-character tag at p +0x19) in field_13c;
// NULL when a != 0.
char* Unk_NetSessionMember::sub_09a1fd0(int32_t a, const char* p)
{
    if (a != 0)
        return NULL;
    if (p == NULL || p[0x19] == 0)
        return field_00.data;
    char tag[5];
    strncpy(tag, p + 0x19, 4);
    tag[4] = 0;
    sprintf(field_13c, "[%s] %s", tag, field_00.data);
    return field_13c;
}

// @func 0x009a2040
Unk_NpId* sub_09a2040(Unk_NpId* pDst, const Unk_NpId* pSrc)
{
    *pDst = *pSrc;
    return pDst;
}

// @func 0x009a2060
// Returns 0; arguments UNRESOLVED (none read).
int32_t Unk_NetSession::sub_09a2060()
{
    return 0;
}

// @func 0x009a2070
bool Unk_NetSession::vf_20()
{
    return false;
}

// @func 0x009a2080
void Unk_NetSession::vf_48(Unk_NetSessionMember* pMember)
{
}

// @func 0x009a2090
void Unk_NetSession::vf_50(Unk_NetSessionMember* pMember)
{
}

// @func 0x009a20a0
void Unk_NetSession::vf_58()
{
}

// @func 0x009a20b0
void Unk_NetSession::vf_70()
{
}

// @func 0x009a20c0
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line 0x4f),
// the instance for Unk_NetSessionSortEntry; the comparator gets element pointers.  Same
// algorithm as the instance 0xa596d0 in package-mgr.cpp.
void sub_09a20c0(Unk_NetSessionSortEntry* arr, uint32_t n, Unk_NetSessionSortFn cmp, int32_t* istack,
                 uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    Unk_NetSessionSortEntry t;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                Unk_NetSessionSortEntry a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(&arr[l], &arr[ir]) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (cmp(&arr[l + 1], &arr[ir]) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (cmp(&arr[l], &arr[l + 1]) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            Unk_NetSessionSortEntry a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}
