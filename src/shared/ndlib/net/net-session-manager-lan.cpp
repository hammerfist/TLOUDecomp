// net-session-manager-lan.cpp
//
// TU 1032 (0x99ab60..0x99c393, 26 functions).  Reconstruction by o55-ndnet-6.
// Original path (assert file string of Update / SetMemberData):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session-manager-lan.cpp
//
// LAN session manager (Unk_LanSessionManager, vt_14ea170; layout in unk/sce-net.h), created
// by threadNetInit.  Discovery runs over UDP port 0x2334: a search broadcasts message 0xc8
// to 255.255.255.255; every manager answers with 0xc9 and one record per hosted session,
// collected in field_58 (20 at most).  Each of the four session slots keeps one TCP
// connection to "localhost" on port 0x2332 | host flag (session slot +0x20), over which
// messages 0xc9..0xce arrive and 0xcd / 0xcf / 0xd1 are sent.  The sessions themselves are
// net-session.cpp objects (TU 1035, not reconstructed).
//
// The class probably shares an abstract base with the ND manager (TU 1033, vt_14ea220,
// same slot count); argument lists beyond the registers the bodies read are UNRESOLVED.
// Names: Update and SetMemberData are the assert function strings; the rest are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT
#include "unk/memory.h"          // sub_0c823f0 (Thread::SleepMs)
#include "unk/ndlib-util.h"      // Unk_BitStream
#include "unk/sce-net.h"         // Unk_LanSessionManager, Unk_NetSession, Unk_9a7fb0, g_1524840

#include <stdint.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session-manager-lan.cpp";

// ---------------------------------------------------------------------------
// File-local message layouts (TCP, little-endian structs sent as is).  Used by no other TU.
// ---------------------------------------------------------------------------

struct Unk_LanMember {              // 0x80 bytes, one session member [V 0x99b790]
    Unk_NpId field_00;              // +0x00
    uint8_t  pad_24[4];
    uint32_t field_28;              // +0x28 passed to g_1524840 slot +0x18
    uint8_t  pad_2c[0xc];
    uint16_t field_38;              // +0x38
    uint8_t  field_3a;              // +0x3a
    uint8_t  field_3b;              // +0x3b size of field_3e
    uint8_t  field_3c;              // +0x3c
    uint8_t  field_3d;              // +0x3d
    uint8_t  field_3e[0x42];        // +0x3e
};
struct Unk_LanMsgC9 {               // 0x518 bytes: session state with its members
    uint32_t      m_type;           // +0x00 0xc9
    uint8_t       pad_04[4];
    uint64_t      field_08;         // +0x08 session id
    uint16_t      field_10;         // +0x10
    uint16_t      field_12;         // +0x12 members in field_18
    uint8_t       pad_14[4];
    Unk_LanMember field_18[10];     // +0x18
};
struct Unk_LanMsgCA {               // 0x90 bytes: one member joined
    uint32_t      m_type;           // +0x00 0xca
    uint8_t       pad_04[0xc];
    Unk_LanMember field_10;         // +0x10
};
struct Unk_LanMsgCE {               // 0x58 bytes: member data of one member
    uint32_t m_type;                // +0x00 0xce
    uint16_t field_04;              // +0x04 member id
    uint8_t  pad_06[0xa];
    uint32_t field_10;              // +0x10 size
    uint8_t  field_14[0x40];        // +0x14
    uint8_t  pad_54[4];
};
struct Unk_LanMsgCF {               // 0x80 bytes: host (field_34 1) or join (0) request
    uint32_t m_type;                // +0x00 0xcf
    uint32_t field_04;              // +0x04 net info +0xf0
    uint8_t  pad_08[8];
    Unk_NpId field_10;              // +0x10 local NP id (net info +0x38)
    bool     field_34;              // +0x34
    uint8_t  pad_35[3];
    uint32_t field_38;              // +0x38 member data size
    uint8_t  field_3c[0x40];        // +0x3c member data
    uint8_t  pad_7c[4];
};
struct Unk_LanMsgCD {               // 0x50 bytes: member data
    uint32_t m_type;                // +0x00 0xcd
    uint32_t field_04;              // +0x04 size
    uint64_t field_08;              // +0x08 session id
    uint8_t  field_10[0x40];        // +0x10
};
struct Unk_LanMsgD1 {               // 0x10 bytes
    uint32_t m_type;                // +0x00 0xd1
    uint32_t field_04;
    uint64_t field_08;              // +0x08 session id
};

// 'g_ndConfig.m_pNetInfo' (see web-api.cpp): the pointer at g_1524a70 + 0x10.
static inline const uint8_t* Unk_NetInfo()
{
    return *(const uint8_t* const*)((const uint8_t*)&g_1524a70 + 0x10);
}

// Inline slot lookup (out-of-line copy: sub_099ae50).
static inline Unk_LanSessionSlot* Unk_FindSlot(Unk_LanSessionManager* pMgr, Unk_NetSession* pSession)
{
    for (int32_t i = 0; i < 4; ++i) {
        if (pMgr->field_4b8[i].m_pSession == pSession)
            return &pMgr->field_4b8[i];
    }
    return NULL;
}

// Fills the host / join request from the local net info and the session's member data.
static inline void Unk_BuildJoinMsg(Unk_LanMsgCF* pMsg, Unk_NetSession* pSession, bool host)
{
    const uint8_t* pNetInfo = Unk_NetInfo();
    pMsg->m_type = 0xcf;
    pMsg->field_10 = *(const Unk_NpId*)(pNetInfo + 0x38);
    pMsg->field_04 = *(const uint32_t*)(pNetInfo + 0xf0);
    pMsg->field_38 = pSession->field_1aa0;
    memcpy(pMsg->field_3c, pSession->m_meBinData, pSession->field_1aa0);
    pMsg->field_34 = host;
}

// The connection of the session ended.
static inline void Unk_DropSession(Unk_LanSessionSlot* pSlot, Unk_NetSession* pSession)
{
    pSlot->field_8db0.sub_09a82f0();
    pSession->vf_58();
    pSession->field_18 = 0;
    sub_099f380(pSession);
}

// Adds the member record pMember to the session.
static inline void Unk_AddMember(Unk_NetSession* pSession, const Unk_LanMember* pMember)
{
    Unk_NetSessionBlob blob;
    Unk_NetSessionMemberDesc desc;
    memset(&desc, 0, sizeof(desc));
    desc.field_38 = pMember->field_38;
    desc.field_3b = pMember->field_3a;
    desc.field_10 = pMember->field_00;
    desc.field_50 = 1;
    desc.field_48 = &blob;
    blob.field_18 = pMember->field_3b;
    blob.field_10 = pMember->field_3e;
    g_1524840->vf_18(&pMember->field_00, pMember->field_28, 0xcfb);
    sub_09a04b0(pSession, &desc, pMember->field_3c, pMember->field_3d);
}

// @func 0x0099ab60 sym=_ZL11sub_099ab60PcmPKcz
// @func 0x0099ac20 sym=_ZL11sub_099ac20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_099ab60, sub_099ac20)

// @func 0x0099ad40 sym=_ZN21Unk_LanSessionManagerC2Ev
Unk_LanSessionManager::Unk_LanSessionManager()
{
}

// Calls the close slot (0x99bc10) directly.  Deleting destructor: 0x99ae20.
// @func 0x0099ae00 sym=_ZN21Unk_LanSessionManagerD2Ev
// @func 0x0099ae20 sym=_ZN21Unk_LanSessionManagerD0Ev
Unk_LanSessionManager::~Unk_LanSessionManager()
{
    Unk_LanSessionManager::vf_20();
}

// @func 0x0099ae50
Unk_LanSessionSlot* Unk_LanSessionManager::sub_099ae50(Unk_NetSession* pSession)
{
    return Unk_FindSlot(this, pSession);
}

// @func 0x0099aeb0
// Returns the slot index of pSession, adding it to the first free slot (the session then
// refers to this manager); -1 when all four are taken.
int32_t Unk_LanSessionManager::vf_28(Unk_NetSession* pSession)
{
    for (int32_t i = 0; i < 4; ++i) {
        if (field_4b8[i].m_pSession == pSession)
            return i;
    }
    for (int32_t i = 0; i < 4; ++i) {
        if (!field_4b8[i].m_pSession) {
            field_4b8[i].m_pSession = pSession;
            sub_099f460(pSession, this);
            return i;
        }
    }
    return -1;
}

// @func 0x0099af70
Unk_NetSession* Unk_LanSessionManager::sub_099af70(uint64_t id)
{
    for (int32_t i = 0; i < 4; ++i) {
        Unk_NetSession* pSession = field_4b8[i].m_pSession;
        if (pSession && pSession->field_18 == id)
            return pSession;
    }
    return NULL;
}

// @func 0x0099afc0
int32_t Unk_LanSessionManager::vf_10()
{
    field_25cb8 = 0x2334;
    return field_25cc0.sub_09a8740(0x2334, true, 0);
}

// @func 0x0099aff0
// Discovery datagrams first (0xc8 search: answered with 0xc9 unless sent by this machine;
// 0xc9 reply: entries appended to field_58), then the TCP stream of every session slot.
int32_t Unk_LanSessionManager::Update()
{
    Unk_NetAddress from;
    sub_0c82fe0(&from);
    uint8_t recvBuf[0x1000];
    memset(recvBuf, 0, sizeof(recvBuf));
    int32_t size = field_25cc0.sub_09a88f0(recvBuf, 0xfff, &from);
    while (size > 0) {
        uint8_t type = 0;
        Unk_BitStream bs;
        bs.sub_0bfe1b0(recvBuf, size);
        bs.sub_0bff940(&type);
        if (type == 0xc9) {
            uint32_t count;
            bs.sub_0bff9c0(&count);
            for (uint32_t i = 0; i < count; ++i) {
                uint16_t a, b, c;
                uint64_t id;
                uint8_t npId[0x24];   // 16 bytes read, 0x24 stored
                bs.sub_0bff980(&a);
                bs.sub_0bffa80(&id);
                bs.sub_0bff980(&b);
                bs.sub_0bff980(&c);
                bs.sub_0bffad0(npId, 0x80);
                if (field_50 < 20) {
                    Unk_LanSessionInfo& info = field_58[field_50];
                    info.field_08 = (uint32_t)from.ip;
                    info.field_0c = a;
                    info.field_00 = id;
                    info.field_0e = b;
                    info.field_10 = c;
                    memcpy(info.field_12, npId, sizeof(info.field_12));
                    field_50++;
                }
            }
        } else if (type == 0xc8) {
            if (from.ip != field_25cc0.m_addr.ip) {
                uint8_t sendBuf[0x800];
                bs.sub_0bfe1b0(sendBuf, 0x800);
                bs.sub_0bfe770(0xc9);
                uint32_t count = 0;
                for (int32_t i = 0; i < 4; ++i) {
                    Unk_NetSession* pSession = field_4b8[i].m_pSession;
                    if (pSession && pSession->vf_20())
                        count += field_4b8[i].field_0008.sub_0c1c130();
                }
                bs.sub_0bfeb40(count);
                for (int32_t i = 0; i < 4; ++i) {
                    Unk_LanSessionSlot& slot = field_4b8[i];
                    if (slot.m_pSession && slot.m_pSession->vf_20() && slot.field_0008.sub_0c1c130()) {
                        Unk_NpId npId = field_08;
                        bs.sub_0bfe8b0(slot.field_0008.field_30);
                        bs.sub_0bff440(slot.field_0008.field_10);
                        bs.sub_0bfe8b0(slot.field_0008.sub_0c1cfd0());
                        bs.sub_0bfe8b0(slot.field_0008.field_04);
                        bs.sub_0bff2f0((const uint8_t*)&npId, 0x80);
                    }
                }
                field_25cc0.sub_09a88e0(sendBuf, bs.sub_0bfe260(), &from);
            }
        } else {
            RECON_ASSERT(false, "false", s_file, "Update", 0xad);
        }
        sub_0c82fe0(&from);
        memset(recvBuf, 0, sizeof(recvBuf));
        size = field_25cc0.sub_09a88f0(recvBuf, 0xfff, &from);
    }

    for (int32_t i = 0; i < 4; ++i) {
        Unk_LanSessionSlot& slot = field_4b8[i];
        Unk_NetSession* pSession = slot.m_pSession;
        if (!pSession)
            continue;
        slot.field_0008.sub_0c1cfb0();
        if (!slot.field_8db0.sub_09a80a0())
            continue;
        int32_t ready = slot.field_8db0.sub_09a8340();
        if (ready < 0) {
            Unk_DropSession(&slot, pSession);
            continue;
        }
        if (ready <= 0)
            continue;
        int32_t got = slot.field_8db0.sub_09a8680(slot.field_8dfc + slot.field_8df8,
                                                  0x800 - slot.field_8df8, true);
        slot.field_8df8 += got;
        if (got == 0)
            Unk_DropSession(&slot, pSession);

        int32_t len = slot.field_8df8;
        while (len != 0) {
            int32_t newLen = len;
            switch (*(const uint32_t*)slot.field_8dfc) {
            case 0xc9:
                if (len >= (int32_t)sizeof(Unk_LanMsgC9)) {
                    const Unk_LanMsgC9* pMsg = (const Unk_LanMsgC9*)slot.field_8dfc;
                    pSession->vf_30();
                    pSession->field_18 = pMsg->field_08;
                    pSession->field_208 = pMsg->field_10;
                    for (int32_t m = 0; m < pMsg->field_12; ++m)
                        Unk_AddMember(pSession, &pMsg->field_18[m]);
                    if (!pSession->field_b8) {
                        pSession->field_c0 = 1;
                        pSession->vf_38();
                        pSession->field_b8 = true;
                    }
                    if (!pSession->field_a1) {
                        pSession->vf_28();
                        pSession->field_a1 = true;
                    }
                    newLen = slot.field_8df8 - (int32_t)sizeof(Unk_LanMsgC9);
                    memcpy(slot.field_8dfc, slot.field_8dfc + sizeof(Unk_LanMsgC9), newLen);
                    slot.field_8df8 = newLen;
                }
                break;
            case 0xca:
                if (len >= (int32_t)sizeof(Unk_LanMsgCA)) {
                    const Unk_LanMsgCA* pMsg = (const Unk_LanMsgCA*)slot.field_8dfc;
                    Unk_AddMember(pSession, &pMsg->field_10);
                    newLen = slot.field_8df8 - (int32_t)sizeof(Unk_LanMsgCA);
                    memcpy(slot.field_8dfc, slot.field_8dfc + sizeof(Unk_LanMsgCA), newLen);
                    slot.field_8df8 = newLen;
                }
                break;
            case 0xcb:
                if (len >= 0x38) {
                    sub_09a0b10(pSession, slot.field_8dfc + 0x10);
                    newLen = slot.field_8df8 - 0x38;
                    memcpy(slot.field_8dfc, slot.field_8dfc + 0x38, newLen);
                    slot.field_8df8 = newLen;
                }
                break;
            case 0xcc:
                if (len >= 0x10) {
                    slot.field_8db0.sub_09a82f0();
                    pSession->vf_58();
                    pSession->vf_60();
                    pSession->field_18 = 0;
                    sub_099f380(pSession);
                    newLen = slot.field_8df8 - 0x10;
                    memcpy(slot.field_8dfc, slot.field_8dfc + 0x10, newLen);
                    slot.field_8df8 = newLen;
                }
                break;
            case 0xce:
                if (len >= (int32_t)sizeof(Unk_LanMsgCE)) {
                    const Unk_LanMsgCE* pMsg = (const Unk_LanMsgCE*)slot.field_8dfc;
                    Unk_NetSessionMember* pMember = sub_099fdb0(pSession, pMsg->field_04);
                    if (pMember) {
                        pMember->field_f8 = pMsg->field_10;
                        memcpy(pMember->field_fc, pMsg->field_14, sizeof(pMember->field_fc));
                    }
                    newLen = slot.field_8df8 - (int32_t)sizeof(Unk_LanMsgCE);
                    memcpy(slot.field_8dfc, slot.field_8dfc + sizeof(Unk_LanMsgCE), newLen);
                    slot.field_8df8 = newLen;
                }
                break;
            }
            if (len == newLen)
                break;
            len = newLen;
        }
    }
    return 0;
}

// @func 0x0099bc10
// Closes the UDP socket and every open session connection; returns the last close result.
int32_t Unk_LanSessionManager::vf_20()
{
    int32_t result = 0;
    field_25cc0.sub_09a82f0();
    for (int32_t i = 0; i < 4; ++i) {
        if (field_4b8[i].m_pSession && field_4b8[i].field_8db0.sub_09a80a0())
            result = field_4b8[i].field_8db0.sub_09a82f0();
    }
    return result;
}

// @func 0x0099bcf0
uint32_t Unk_LanSessionManager::sub_099bcf0(Unk_NetSession* pSession)
{
    return pSession->vf_20() | 0x2332;
}

// @func 0x0099bd10
// Hosts pSession: connects its slot to localhost on the session's port, sends the host
// request and updates every 100 ms until the reply has been handled.
int32_t Unk_LanSessionManager::vf_30(Unk_NetSession* pSession, int32_t a)
{
    Unk_LanSessionSlot* pSlot = Unk_FindSlot(this, pSession);
    if (!pSlot)
        return -1;
    uint32_t port = sub_099bcf0(pSession);
    pSlot->field_0008.sub_0c1c120(1, port, a);
    sub_099f380(pSession);
    pSession->field_208 = a;
    pSlot->field_8df8 = 0;
    pSlot->field_8db0.sub_09a8460("localhost", port, false, false);
    Update();
    Unk_LanMsgCF msg;
    Unk_BuildJoinMsg(&msg, pSession, true);
    pSlot->field_8db0.sub_09a8640(&msg, sizeof(msg), true);
    pSession->field_a1 = false;
    do {
        sub_0c823f0(100);
        Update();
    } while (!pSession->field_a1);
    pSession->field_a1 = true;
    if (!pSession->field_18)
        pSession->field_a4 = -1;
    return 0;
}

// @func 0x0099beb0
// Clears the session list and broadcasts a search (0xc8) on the discovery port.
int32_t Unk_LanSessionManager::vf_38()
{
    field_50 = 0;
    Unk_NetAddress to;
    sub_0c82ff0(&to, 0xff, 0xff, 0xff, 0xff, field_25cb8);
    uint8_t buf[0x10];
    Unk_BitStream bs;
    bs.sub_0bfe1b0(buf, sizeof(buf));
    bs.sub_0bfe770(0xc8);
    field_25cc0.sub_09a88e0(buf, bs.sub_0bfe260(), &to);
    return 0;
}

// @func 0x0099bf50
// Joins session `id` through pSession's slot and updates every 100 ms until the session
// state arrived or the session was dropped.  Returns the send result.
int32_t Unk_LanSessionManager::vf_40(Unk_NetSession* pSession, uint64_t id)
{
    Unk_LanSessionSlot* pSlot = Unk_FindSlot(this, pSession);
    if (!pSlot)
        return -1;
    pSlot->field_8db0.sub_09a82f0();
    pSlot->field_0008.sub_0c1c140();
    sub_099f380(pSession);
    pSlot->field_8df8 = 0;
    Update();
    Unk_LanMsgCF msg;
    Unk_BuildJoinMsg(&msg, pSession, false);
    int32_t result = pSlot->field_8db0.sub_09a8640(&msg, sizeof(msg), true);
    pSession->field_18 = id;
    pSession->field_bc = 0;
    pSession->field_b8 = false;
    // Q14: Check for the state update before testing the session ID.
    while (!pSession->field_b8 && pSession->field_18) {
        sub_0c823f0(100);
        Update();
    }
    if (!pSession->field_18)
        pSession->field_bc = -1;
    pSession->field_b8 = true;
    return result;
}

// @func 0x0099c0e0
int32_t Unk_LanSessionManager::vf_48(Unk_NetSession* pSession)
{
    Unk_LanSessionSlot* pSlot = Unk_FindSlot(this, pSession);
    if (!pSlot)
        return -1;
    pSlot->field_8db0.sub_09a82f0();
    pSlot->field_0008.sub_0c1c140();
    pSession->field_18 = 0;
    sub_099f380(pSession);
    return 0;
}

// @func 0x0099c170
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_50()
{
    return 0;
}

// @func 0x0099c180
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_58()
{
    return 0;
}

// @func 0x0099c190
int32_t Unk_LanSessionManager::vf_60(Unk_NetSession* pSession, uint32_t a)
{
    Unk_LanSessionSlot* pSlot = Unk_FindSlot(this, pSession);
    if (!pSlot)
        return -1;
    if (pSession->field_18) {
        Unk_LanMsgD1 msg;
        msg.m_type = 0xd1;
        msg.field_08 = pSession->field_18;
        msg.field_04 = a;
        pSlot->field_8db0.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099c220
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_68()
{
    return 0;
}

// @func 0x0099c230
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_70()
{
    return 0;
}

// @func 0x0099c240
int32_t Unk_LanSessionManager::SetMemberData(Unk_NetSession* pSession, const void* pData, uint32_t size)
{
    RECON_ASSERT(size <= sizeof(pSession->m_meBinData), "size <= sizeof(pSession->m_meBinData)", s_file,
                 "SetMemberData", 0x236);
    pSession->field_1aa0 = size;
    memcpy(pSession->m_meBinData, pData, size);
    Unk_LanSessionSlot* pSlot = Unk_FindSlot(this, pSession);
    if (!pSlot)
        return -1;
    if (pSession->field_18) {
        Unk_LanMsgCD msg;
        msg.m_type = 0xcd;
        msg.field_08 = pSession->field_18;
        msg.field_04 = size;
        memcpy(msg.field_10, pData, size);
        pSlot->field_8db0.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099c360
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_80()
{
    return 0;
}

// @func 0x0099c370
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_88()
{
    return 0;
}

// @func 0x0099c380
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_90()
{
    return 0;
}

// @func 0x0099c390
// UNRESOLVED: arguments (none read).
int32_t Unk_LanSessionManager::vf_98()
{
    return 0;
}
