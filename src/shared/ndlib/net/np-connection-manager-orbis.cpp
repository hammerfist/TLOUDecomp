// np-connection-manager-orbis.cpp
//
// TU 1039 (0x9a3f80..0x9a67f1, 52 functions).  Reconstruction by o55-ndnet-3.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/np-connection-manager-orbis.cpp
//
// Peer connection manager over libSceNpSignaling: one static manager object (g_16f1330,
// built by the static initialiser 0x9a6730) holding 32 connection slots of 0x260 bytes.
//   * Manager vtable 0x14ea3f8 (23 slots), connection vtable 0x14ea360 (17 slots); the
//     classes are used by no other TU and are declared here (file-local overlay).  The
//     object behind g_1524840 (unk/sce-net.h) is very likely this manager through a base
//     class (its slot +0x80 is called with an NP id like the manager's), UNRESOLVED.
//   * The signaling callback (NpSignalingCallback [N]) runs on the SDK thread and only
//     queues {connection id, event, error code} into the front one of two buffers
//     (AddCallback [N], m_pFrontCallbacksBuffer / m_numCallbacks / kMaxSignalingCallbacks
//     [N] from its assert text), guarded by a spin lock.  Update (slot +0x08, 'Update'
//     [N]) swaps the buffers and handles the queued events (sub_09a43f0), activates one
//     pending connection, then reads HELLO (0x65) / RESPONSE (0x66) datagrams from the
//     endpoint at +0x6280 (TU 1041) when that is enabled (+0x5f4c).
//   * Log lines are prefixed with "[%3.4f] " and the clock time in seconds
//     (g_1524a70.field_18->field_240.m_frame / 300), written out in each function.
//   * Event numbers: 0 dead, 1 established (SDK), 2 NETINFO_ERROR, 3 NETINFO_RESULT,
//     10 EXT_PEER_ACTIVATED, 11 EXT_PEER_DEACTIVATED, 12 EXT_MUTUAL_ACTIVATED (log text).
//     Error codes 0x8055270e / 0x8055270f / 0x80552710 / 0x80552716 are compared but not
//     named here.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // g_1524a70
#include "unk/process.h"       // Unk_1524a70_18 (clock)
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/sce-net.h"       // Unk_NetEventConnection, Unk_NetAddress, sceNpSignaling*, ...

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/np-connection-manager-orbis.cpp";

// ---------------------------------------------------------------------------
// File-local helpers (inline; no code of their own in the image)
// ---------------------------------------------------------------------------

// "[%3.4f] " time prefix of every log line.
static inline void Unk_PrintTime()
{
    printf("[%3.4f] ", (double)(g_1524a70.field_18->field_240.m_frame / 300.0f));
}

static inline uint32_t Unk_Ntohl(uint32_t v) { return __builtin_bswap32(v); }
static inline uint16_t Unk_Ntohs(uint16_t v) { return (uint16_t)(__builtin_bswap32(v) >> 16); }

// 'g_ndConfig.m_pNetInfo' (pointer at g_1524a70 + 0x10); slot +0x98 gives the port
// used for the HELLO broadcast (16 bits, sign- or zero-extended by the users).
class Unk_NetInfoObj {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(); virtual void vf_88(); virtual void vf_90();
    virtual int16_t vf_98();              // +0x98 port
};
static inline Unk_NetInfoObj* Unk_NetInfo()
{
    return *(Unk_NetInfoObj**)((uint8_t*)&g_1524a70 + 0x10);
}

enum {
    kSignalingEventDead              = 0,    // SDK
    kSignalingEventEstablished       = 1,    // SDK
    kSignalingEventNetInfoError      = 2,    // [N] log text
    kSignalingEventNetInfoResult     = 3,
    kSignalingEventExtPeerActivated  = 10,   // [N]
    kSignalingEventExtPeerDeactivated = 11,  // [N]
    kSignalingEventExtMutualActivated = 12,  // [N]
};
enum { kMaxConnections = 32, kMaxSignalingCallbacks = 32 };   // kMaxSignalingCallbacks [N]

// Datagram exchanged on the endpoint at manager +0x6280 (0x28 bytes, both directions).
struct Unk_SignalingHello {
    int32_t  type;    // +0x00 [V] 0x65 HELLO, 0x66 RESPONSE ([N] log text)
    Unk_NpId npId;    // +0x04 [V] sender
};

// One queued signaling callback (12 bytes).
struct Unk_SignalingCallback {
    int32_t connId;      // +0x00 [V]
    int32_t event;       // +0x04 [V]
    int32_t errorCode;   // +0x08 [V]
};
struct Unk_SignalingCallbackBuffer {               // 0x184 bytes
    Unk_SignalingCallbackBuffer() : m_numCallbacks(0) {}
    int32_t               m_numCallbacks;          // +0x000 [N]
    Unk_SignalingCallback m_callbacks[kMaxSignalingCallbacks];
};

// Members whose construction the static initialiser shows before the next member's
// (file-local wrappers; the shared types have no constructors).
struct Unk_NetAddressInit : Unk_NetAddress {
    Unk_NetAddressInit() { sub_0c82fe0(this); }
};
struct Unk_SpinLockInit : Unk_SpinLock {
    Unk_SpinLockInit()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};

// Address cache entry (0x2c bytes, manager +0x5098).
struct Unk_SignalingAddrCache {
    Unk_NpId npId;   // +0x00 [V]
    uint32_t ip;     // +0x24 [V] network order
    uint16_t port;   // +0x28 [V] network order
};

// 0xd8-byte record passed to g_1a92210 (the friend record of web-api.cpp is 0xd8 bytes
// with the NP id first; INFERRED same type).  Only the NP id is filled in here.
struct Unk_SignalingFriend {
    Unk_NpId npId;
    uint8_t  pad_24[0xd8 - 0x24];
};

// ---------------------------------------------------------------------------
// Connection slot: 0x260 bytes, vtable 0x14ea360 (17 slots).  Names UNRESOLVED.
// ---------------------------------------------------------------------------
class Unk_SignalingConnection {
public:

    virtual int32_t vf_00();                         // 0x9a4190 reset, 0
    virtual int32_t vf_08();                         // 0x9a41a0 reset
    virtual bool    vf_10(const Unk_NpId* npId);     // 0x9a4220 same peer
    virtual bool    vf_18();                         // 0x9a6630 in use
    virtual int32_t vf_20();                         // 0x9a6640 id
    virtual bool    vf_28(int32_t id);               // 0x9a6650
    virtual bool    vf_30();                         // 0x9a6660 in use with connection and address
    virtual bool    vf_38();                         // 0x9a6680
    virtual bool    vf_40();                         // 0x9a6690
    virtual Unk_NpId* vf_48();                       // 0x9a66a0 peer NP id
    virtual Unk_NetAddress* vf_50();                 // 0x9a66b0
    virtual Unk_NetEventConnection* vf_58();         // 0x9a66c0
    virtual Unk_9a3a00* vf_60();                     // 0x9a66d0
    virtual void    vf_68(bool b);                   // 0x9a66e0
    virtual void    vf_70(bool b);                   // 0x9a66f0
    virtual bool    vf_78();                         // 0x9a6700 has a signaling connection
    virtual int32_t vf_80();                         // 0x9a6710 0

    int32_t  field_08;          // +0x008 [V] cleared by reset
    uint32_t field_0c;          // +0x00c [V] quality metric (vf_70 of the manager)
    int32_t  field_10;          // +0x010 [V] cleared by reset
    int32_t  field_14;          // +0x014 [V] -1 after reset
    int32_t  field_18;          // +0x018 [V]
    int32_t  field_1c;          // +0x01c [V]
    uint64_t field_20;          // +0x020 [V]
    int32_t  field_28;          // +0x028 [V] manager-assigned id
    bool     field_2c;          // +0x02c [V] in use
    bool     field_2d;          // +0x02d [V] left with error 0x8055270f
    bool     field_2e;          // +0x02e [V] deactivated
    Unk_NpId m_npId;            // +0x02f [V] peer (unaligned)
    uint8_t  pad_53[5];
    Unk_NetAddressInit m_addr;  // +0x058 [V] peer address (host order)
    int32_t  field_68;          // +0x068 [V] signaling connection id (0 = none)
    int32_t  field_6c;          // +0x06c [V] reference count
    Unk_NetEventConnection m_eventConn;   // +0x070 [V]
    Unk_9a3a00 field_200;       // +0x200 [V] TU 1038 object
    int32_t  field_258;         // +0x258 [V] state: 1 activation deferred, 2 activating, 3 established
    uint32_t pad_25c;
};

// ---------------------------------------------------------------------------
// Manager: vtable 0x14ea3f8 (23 slots).  Names UNRESOLVED except where noted.
// ---------------------------------------------------------------------------
class Unk_SignalingManager {
public:
    virtual int32_t sub_09a5140(const Unk_NpId* npId, bool offline, uint16_t a3);  // +0x00 init
    virtual int32_t Update();                                                    // +0x08 [N]
    virtual int32_t sub_09a52e0();                                               // +0x10 shut down
    virtual int32_t sub_09a5050(const Unk_NpId* npId, uint32_t ip, uint16_t port); // +0x18 cache address
    virtual int32_t sub_09a58e0(const Unk_NpId* npId);                           // +0x20 add connection
    virtual int32_t sub_09a5680(int32_t id);                                     // +0x28 activate
    virtual int32_t sub_09a5810(int32_t id);                                     // +0x30 status
    virtual int32_t sub_09a5400(int32_t id);                                     // +0x38 release
    virtual Unk_SignalingConnection* sub_09a5dd0(int32_t index);                 // +0x40
    virtual Unk_SignalingConnection* sub_09a5de0(int32_t id);                    // +0x48
    virtual Unk_SignalingConnection* sub_09a6020(const Unk_NetAddress* addr);    // +0x50
    virtual int32_t sub_09a5e30(int32_t id, Unk_NetAddress* pOut);               // +0x58
    virtual int32_t sub_09a5e90(int32_t id, int32_t* pOut);                      // +0x60 bandwidth
    virtual int32_t sub_09a5f30(int32_t id, int32_t* pOut);                      // +0x68 round trip
    virtual int32_t sub_09a5fd0(int32_t id);                                     // +0x70 quality 0..5
    virtual void    sub_09a64c0(const Unk_NpId* npId);                           // +0x78 remember peer
    virtual bool    sub_09a64f0(const Unk_NpId* npId);                           // +0x80 remembered
    virtual bool    sub_09a6560(int32_t window);                                 // +0x88
    virtual int32_t sub_09a6610();                                               // +0x90
    virtual Unk_NpId* sub_09a6620(int32_t index);                                // +0x98
    virtual void    sub_09a65f0();                                               // +0xa0
    virtual int32_t sub_09a6720();                                               // +0xa8 0
    virtual int32_t sub_09a50a0(const Unk_NpId* npId);                           // +0xb0 peer seen

    void AddCallback(int32_t connId, int32_t event, int32_t errorCode);          // [N]
    void sub_09a4320();                                                          // swap and handle
    void sub_09a43f0(const Unk_SignalingCallback* cb);                           // handle one
    Unk_SignalingConnection* sub_09a4f80(int32_t connId);
    Unk_SignalingConnection* sub_09a4fe0(const Unk_NpId* npId);
    void sub_09a5520(int32_t id);                                                // activate pending
    bool sub_09a5e10(int32_t id);

    // [N] assert text 'manager->GetSignalingContextId() == ctx_id'
    uint32_t GetSignalingContextId() const { return m_ctxId; }

    int32_t  field_08;                                   // +0x0008 [V] next id (0x1234)
    uint32_t m_ctxId;                                    // +0x000c [V]
    Unk_SignalingConnection m_conns[kMaxConnections];    // +0x0010 [V]
    uint32_t field_4c10;                                 // +0x4c10 [V] count, ring of field_4c14
    Unk_NpId field_4c14[32];                             // +0x4c14 [V]
    uint32_t field_5094;                                 // +0x5094 [V] count, ring of field_5098
    Unk_SignalingAddrCache field_5098[32];               // +0x5098 [V]
    uint32_t field_5618;                                 // +0x5618 [V] count, ring of field_561c
    Unk_NpId field_561c[32];                             // +0x561c [V]
    Unk_NpId field_5a9c[32];                             // +0x5a9c [V] first byte cleared
    Unk_NpId field_5f1c;                                 // +0x5f1c [V] local NP id
    bool     field_5f40;                                 // +0x5f40 [V] no signaling (offline)
    uint8_t  pad_5f41[0xb];
    bool     field_5f4c;                                 // +0x5f4c [V] HELLO endpoint enabled
    uint8_t  pad_5f4d;
    uint16_t field_5f4e;                                 // +0x5f4e [V]
    Unk_SignalingCallbackBuffer m_callbackBuffers[2];    // +0x5f50 [V]
    Unk_SignalingCallbackBuffer* m_pFrontCallbacksBuffer;// +0x6258 [N]
    Unk_SpinLockInit m_lock;                             // +0x6260 [V]
    Unk_9a7fb0 field_6280;                               // +0x6280 [V] TU 1041 endpoint
};

int32_t g_16f7600;              // .bss: request id passed to sceNpSignalingGetPeerNetInfoResult
                                // (no writer in this TU, INFERRED owner)
static char g_16f7610[0x20];    // .bss: sceNetInetNtop output (size 0x1f passed, INFERRED 0x20);
                                // every image reference is in this TU [V xrefs]

// @func 0x009a3f80 sym=_ZL11sub_09a3f80PcmPKcz
// @func 0x009a4040 sym=_ZL11sub_09a4040PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a3f80, sub_09a4040)

// @func 0x009a4160
// Dotted text of an IPv4 address (network order) in the static buffer g_16f7610.
// The address goes through an in_addr-style struct local (the original keeps it at [rbp-8],
// where a plain uint32_t parameter would sit at [rbp-4]).
struct Unk_NetInAddr {
    uint32_t s_addr;    // +0x0 network order
};

const char* sub_09a4160(uint32_t addr)
{
    Unk_NetInAddr in;
    in.s_addr = addr;
    return sceNetInetNtop(2, &in, g_16f7610, 0x1f);
}

// @func 0x009a4190 sym=_ZN23Unk_SignalingConnection5vf_00Ev
int32_t Unk_SignalingConnection::vf_00()
{
    vf_08();
    return 0;
}

// @func 0x009a41a0 sym=_ZN23Unk_SignalingConnection5vf_08Ev
int32_t Unk_SignalingConnection::vf_08()
{
    field_6c = 0;
    field_68 = 0;
    field_08 = 0;
    field_0c = 0;
    field_10 = 0;
    __builtin_memset(&field_28, 0, 0x2b);   // field_28 .. m_npId
    field_14 = -1;
    field_18 = 0;
    field_1c = 0;
    field_200.sub_09a3b30();
    field_20 = 0;
    field_200.sub_09a3b90(1);
    field_258 = 0;
    return 0;
}

// @func 0x009a4220 sym=_ZN23Unk_SignalingConnection5vf_10EPK8Unk_NpId
bool Unk_SignalingConnection::vf_10(const Unk_NpId* npId)
{
    return strcmp(npId->data, m_npId.data) == 0;
}

// @func 0x009a4240 sym=_ZN20Unk_SignalingManager11AddCallbackEiii
// AddCallback [string-evidence: assert function text].
void Unk_SignalingManager::AddCallback(int32_t connId, int32_t event, int32_t errorCode)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT(m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks,
                 "m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks", s_file,
                 "AddCallback", 0xea);
    Unk_SignalingCallback& cb =
        m_pFrontCallbacksBuffer->m_callbacks[m_pFrontCallbacksBuffer->m_numCallbacks++];
    cb.connId = connId;
    cb.event = event;
    cb.errorCode = errorCode;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x009a4320 sym=_ZN20Unk_SignalingManager11sub_09a4320Ev
// Swap the callback buffers and handle what was queued.  The front pointer is read
// before the lock is taken.
void Unk_SignalingManager::sub_09a4320()
{
    Unk_SignalingCallbackBuffer* buffer = m_pFrontCallbacksBuffer;
    Unk_SpinLockAcquire(&m_lock.m_word);
    m_pFrontCallbacksBuffer = (m_pFrontCallbacksBuffer == &m_callbackBuffers[0])
                                  ? &m_callbackBuffers[1] : &m_callbackBuffers[0];
    Unk_SpinLockRelease(&m_lock.m_word);
    for (int64_t i = 0; i < buffer->m_numCallbacks; i++)
        sub_09a43f0(&buffer->m_callbacks[i]);
    buffer->m_numCallbacks = 0;
}

// @func 0x009a43f0 sym=_ZN20Unk_SignalingManager11sub_09a43f0EPK21Unk_SignalingCallback
// Handle one queued signaling event.
void Unk_SignalingManager::sub_09a43f0(const Unk_SignalingCallback* cb)
{
    Unk_SignalingConnection* conn = sub_09a4f80(cb->connId);

    if (cb->errorCode == (int32_t)0x80552710) {
        if (conn != NULL) {
            conn->vf_70(true);
            conn->vf_08();
            conn->vf_58()->sub_0999350();
            conn->vf_58()->sub_0997310();
        }
        return;
    }

    switch (cb->event) {
    case kSignalingEventDead:
        if (conn != NULL && cb->errorCode == (int32_t)0x8055270f)
            sub_09a64c0(conn->vf_48());
        if (conn != NULL) {
            conn->vf_68(cb->errorCode == (int32_t)0x8055270f);
            conn->vf_70(true);
            conn->vf_08();
            conn->vf_58()->sub_0999350();
            conn->vf_58()->sub_0997310();
        }
        break;

    case kSignalingEventEstablished: {
        if (conn == NULL) {
            Unk_PrintTime();
            puts("************** CONNECTION NOT FOUND **************");
            int32_t r = sceNpSignalingTerminateConnection(m_ctxId, cb->connId);
            if (r < 0) {
                Unk_PrintTime();
                printf("sceNpSignalingTerminateConnection() failed . ret = 0x%x\n", r);
            }
            break;
        }
        conn->field_258 = 3;
        int32_t status;
        uint32_t addr;
        uint16_t port;
        status = 0;
        port = 0;
        addr = 0;
        int32_t r = sceNpSignalingGetConnectionStatus(m_ctxId, cb->connId, &status, &addr, &port);
        if (r < 0) {
            Unk_PrintTime();
            printf("sceNpMatching2SignalingGetConnectionStatus() failed . ret = 0x%x\n", r);
            break;
        }
        Unk_NetAddress peer;
        sub_0c83010(&peer, Unk_Ntohl(addr), Unk_Ntohs(port));
        conn->m_addr.ip = peer.ip;
        conn->m_addr.port = peer.port;
        Unk_PrintTime();
        printf("%24s    %1d     %s:%d\n", conn->m_npId.data, status, sub_09a4160(addr),
               Unk_Ntohs(port));
        break;
    }

    case kSignalingEventNetInfoError:
        Unk_PrintTime();
        printf("SCE_NP_SIGNALING_EVENT_NETINFO_ERROR 0x%x\n", cb->errorCode);
        break;

    case kSignalingEventNetInfoResult: {
        Unk_NpSignalingNetInfo info;
        info.size = sizeof(info);
        int32_t r = sceNpSignalingGetPeerNetInfoResult(m_ctxId, g_16f7600, &info);
        Unk_PrintTime();
        if (r < 0) {
            printf("sceNpSignalingGetPeerNetInfoResult() failed = 0x%x\n", r);
            break;
        }
        // Both addresses are formatted into the same static buffer (original behaviour).
        const char* local = sub_09a4160(info.localAddr);
        const char* mapped = sub_09a4160(info.mappedAddr);
        printf("%s %s %i %i\n", local, mapped, info.natStatus, info.natStatus);
        break;
    }

    case kSignalingEventExtPeerActivated: {
        Unk_NpSignalingConnectionInfo info;
        __builtin_memset(&info, 0, sizeof(info));
        int32_t r = sceNpSignalingGetConnectionInfo(m_ctxId, cb->connId, 3, &info);
        Unk_PrintTime();
        if (r < 0) {
            printf("sceNpSignalingGetConnectionInfo failed. ret = 0x%x\n", r);
            break;
        }
        // The NP id result is also read through the address member of the union
        // (original behaviour).
        printf("SCE_NP_SIGNALING_EVENT_EXT_PEER_ACTIVATED %s %s %d\n", info.npId.data,
               sub_09a4160(info.address.addr), Unk_Ntohs(info.address.port));

        Unk_SignalingConnection* found = sub_09a4fe0(&info.npId);
        if (found == NULL) {
            int32_t id = sub_09a58e0(&info.npId);
            if (id != -1) {
                found = sub_09a5de0(id);
                found->field_6c--;
            }
        }
        if (found == NULL) {
            Unk_PrintTime();
            puts("************** CONNECTION NOT FOUND **************");
            r = sceNpSignalingTerminateConnection(m_ctxId, cb->connId);
            if (r < 0) {
                Unk_PrintTime();
                printf("sceNpSignalingTerminateConnection() failed . ret = 0x%x\n", r);
            }
            break;
        }
        sub_09a5680(found->field_28);
        Unk_PrintTime();
        printf("Connection %s connId %i\n", found->m_npId.data, found->field_68);
        break;
    }

    case kSignalingEventExtPeerDeactivated: {
        Unk_SignalingConnection* found = sub_09a4f80(cb->connId);
        Unk_NpSignalingConnectionInfo info;
        int32_t r = sceNpSignalingGetConnectionInfo(m_ctxId, cb->connId, 3, &info);
        if (r < 0) {
            Unk_PrintTime();
            printf("sceNpSignalingGetConnectionInfo failed. ret = 0x%x\n", r);
            break;
        }
        if (found != NULL) {
            found->field_2d = cb->errorCode == (int32_t)0x8055270f;
            found->field_2e = true;
            found->vf_08();
            found->m_eventConn.sub_0999350();
            found->m_eventConn.sub_0997310();
            Unk_PrintTime();
            printf("*************** %s has left : SCE_NP_SIGNALING_EVENT_EXT_PEER_DEACTIVATED\n",
                   found->m_npId.data);
        }
        Unk_PrintTime();
        printf("about to call sceNpSignalingTerminateConnection() %d\n", cb->connId);
        r = sceNpSignalingTerminateConnection(m_ctxId, cb->connId);
        if (r < 0) {
            Unk_PrintTime();
            printf("sceNpSignalingTerminateConnection() failed . ret = 0x%x\n", r);
        }
        break;
    }

    case kSignalingEventExtMutualActivated: {
        Unk_NpSignalingConnectionInfo info;
        int32_t r = sceNpSignalingGetConnectionInfo(m_ctxId, cb->connId, 3, &info);
        Unk_PrintTime();
        if (r < 0) {
            printf("sceNpSignalingGetConnectionInfo failed. ret = 0x%x\n", r);
            break;
        }
        printf("SCE_NP_SIGNALING_EVENT_EXT_MUTUAL_ACTIVATED %s\n", info.npId.data);

        Unk_SignalingConnection* found = sub_09a4f80(cb->connId);
        if (found == NULL) {
            int32_t id = sub_09a58e0(&info.npId);
            if (id != -1) {
                found = sub_09a5de0(id);
                found->field_6c--;
            }
        }
        if (found == NULL) {
            Unk_PrintTime();
            puts("************** CONNECTION NOT FOUND **************");
            r = sceNpSignalingTerminateConnection(m_ctxId, cb->connId);
            if (r < 0) {
                Unk_PrintTime();
                printf("sceNpSignalingTerminateConnection() failed . ret = 0x%x\n", r);
            }
            break;
        }
        int32_t status;
        uint32_t addr;
        uint16_t port;
        status = 0;
        port = 0;
        addr = 0;
        r = sceNpSignalingGetConnectionStatus(m_ctxId, cb->connId, &status, &addr, &port);
        if (r < 0) {
            Unk_PrintTime();
            printf("sceNpMatching2SignalingGetConnectionStatus() failed . ret = 0x%x\n", r);
            break;
        }
        found->field_258 = 3;
        Unk_NetAddress peer;
        sub_0c83010(&peer, Unk_Ntohl(addr), Unk_Ntohs(port));
        found->m_addr.ip = peer.ip;
        found->m_addr.port = peer.port;
        Unk_PrintTime();
        printf("%24s    %1d     %s:%d\n", found->m_npId.data, status, sub_09a4160(addr),
               Unk_Ntohs(port));
        break;
    }

    default:
        Unk_PrintTime();
        printf("Unknown signaling event %i\n", cb->event);
        break;
    }
}

// @func 0x009a4e00 sym=_ZL19NpSignalingCallbackjjiiPv
// NpSignalingCallback [string-evidence: assert function text].  SDK thread: queue only.
static void NpSignalingCallback(uint32_t ctx_id, uint32_t subjectId, int32_t event,
                                int32_t errorCode, void* arg)
{
    Unk_SignalingManager* manager = (Unk_SignalingManager*)arg;
    RECON_ASSERT(manager->GetSignalingContextId() == ctx_id,
                 "manager->GetSignalingContextId() == ctx_id", s_file, "NpSignalingCallback", 0x10b);
    Unk_PrintTime();
    printf("NpSignalingCallback %x  errorCode = %x   %i\n", event, errorCode, subjectId);
    // Q14: AddCallback's body written out here: the original has it in place (spills and
    // assert text 'AddCallback' inside this function), and clang 3.8.1 does not inline the call.
    Unk_SpinLockAcquire(&manager->m_lock.m_word);
    RECON_ASSERT(manager->m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks,
                 "m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks", s_file,
                 "AddCallback", 0xea);
    Unk_SignalingCallback& cb =
        manager->m_pFrontCallbacksBuffer->m_callbacks[manager->m_pFrontCallbacksBuffer->m_numCallbacks++];
    cb.connId = subjectId;
    cb.event = event;
    cb.errorCode = errorCode;
    Unk_SpinLockRelease(&manager->m_lock.m_word);
}

// @func 0x009a4f80 sym=_ZN20Unk_SignalingManager11sub_09a4f80Ei
// Slot in use with this signaling connection id.
Unk_SignalingConnection* Unk_SignalingManager::sub_09a4f80(int32_t connId)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].field_68 == connId)
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x009a4fe0 sym=_ZN20Unk_SignalingManager11sub_09a4fe0EPK8Unk_NpId
// Slot in use with this peer.
Unk_SignalingConnection* Unk_SignalingManager::sub_09a4fe0(const Unk_NpId* npId)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].vf_10(npId))
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x009a5050 sym=_ZN20Unk_SignalingManager11sub_09a5050EPK8Unk_NpIdjt
// Remember a peer's address (ring of 32).
int32_t Unk_SignalingManager::sub_09a5050(const Unk_NpId* npId, uint32_t ip, uint16_t port)
{
    Unk_SignalingAddrCache& e = field_5098[field_5094++ & 31];
    e.npId = *npId;
    e.ip = ip;
    e.port = port;
    return 0;
}

// @func 0x009a50a0 sym=_ZN20Unk_SignalingManager11sub_09a50a0EPK8Unk_NpId
// A peer was seen (HELLO / RESPONSE): record it, and pass it to g_1a92210 unless the
// object behind g_1524840 already knows it.
int32_t Unk_SignalingManager::sub_09a50a0(const Unk_NpId* npId)
{
    uint32_t i = field_5618++ & 31;
    field_561c[i] = *npId;
    field_5a9c[i].data[0] = 0;
    if (!g_1524840->vf_80(npId)) {
        Unk_SignalingFriend f;
        f.npId = *npId;
        g_1a92210.sub_0c0c410();
        g_1a92210.sub_0c0c5d0(&f, 0);
    }
    return 0;
}

// @func 0x009a5140 sym=_ZN20Unk_SignalingManager11sub_09a5140EPK8Unk_NpIdbt
// Initialise: signaling library and context (unless offline), all slots, and the HELLO
// broadcast when +0x5f4c is set (it was just cleared; the reload is in the original).
int32_t Unk_SignalingManager::sub_09a5140(const Unk_NpId* npId, bool offline, uint16_t a3)
{
    field_5f40 = offline;
    field_5f4c = false;
    field_5f4e = a3;
    if (!offline) {
        if (sceNpSignalingInitialize(0x20000, 700, 0x3f, 0x6000) < 0)
            return -1;
        if (sceNpSignalingCreateContext(npId, NpSignalingCallback, this, &m_ctxId) < 0)
            return -1;
    }
    field_5f1c = *npId;
    for (int64_t i = 0; i < kMaxConnections; i++) {
        m_conns[i].vf_00();
        m_conns[i].vf_60()->sub_09a3a00((int32_t)i);
    }
    field_08 = 0x1234;
    field_4c10 = 0;
    if (field_5f4c) {
        field_6280.sub_09a8740(Unk_NetInfo()->vf_98(), 1, 0);
        Unk_NetAddress to;
        sub_0c82ff0(&to, 0xff, 0xff, 0xff, 0xff, (uint16_t)Unk_NetInfo()->vf_98());
        Unk_SignalingHello hello;
        hello.type = 0x65;
        hello.npId = field_5f1c;
        field_6280.sub_09a88e0(&hello, sizeof(hello), &to);
    }
    m_pFrontCallbacksBuffer = &m_callbackBuffers[0];
    return 0;
}

// @func 0x009a52e0 sym=_ZN20Unk_SignalingManager11sub_09a52e0Ev
// Shut down: every slot, then the signaling context and library (unless offline).
int32_t Unk_SignalingManager::sub_09a52e0()
{
    if (field_5f4c)
        field_6280.sub_09a82f0();
    for (int i = 0; i < kMaxConnections; i++) {
        m_conns[i].m_eventConn.sub_0999350();
        m_conns[i].m_eventConn.sub_0997310();
        m_conns[i].vf_60()->sub_09a3c30();
        if (m_conns[i].vf_18() && !field_5f40) {
            int32_t r = sceNpSignalingTerminateConnection(m_ctxId, m_conns[i].field_68);
            if (r < 0) {
                Unk_PrintTime();
                printf("sceNpSignalingTerminateConnection() failed. 0x%x\n", r);
            }
        }
    }
    if (!field_5f40) {
        sceNpSignalingDeleteContext(m_ctxId);
        sceNpSignalingTerminate();
    }
    return 0;
}

// @func 0x009a5400 sym=_ZN20Unk_SignalingManager11sub_09a5400Ei
// Drop one reference; the last one frees the slot and terminates the connection.
int32_t Unk_SignalingManager::sub_09a5400(int32_t id)
{
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->field_2c)
        return -1;
    Unk_PrintTime();
    printf("Terminate Connection %s %i %i\n", conn->m_npId.data, conn->field_28, conn->field_6c);
    if (conn->field_6c-- > 1)
        return 0;
    conn->m_eventConn.sub_0999350();
    conn->m_eventConn.sub_0997310();
    conn->field_2c = false;
    if (!field_5f40) {
        int32_t r = sceNpSignalingTerminateConnection(m_ctxId, conn->field_68);
        if (r < 0) {
            Unk_PrintTime();
            printf("sceNpSignalingTerminateConnection() failed. 0x%x\n", r);
        }
    }
    conn->field_258 = 0;
    return 0;
}

// @func 0x009a5520 sym=_ZN20Unk_SignalingManager11sub_09a5520Ei
// Activate a slot whose activation was deferred (Update).
void Unk_SignalingManager::sub_09a5520(int32_t id)
{
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->field_2c || field_5f40 || conn->field_68 != 0)
        return;
    int32_t r = sceNpSignalingActivateConnection(m_ctxId, &conn->m_npId, &conn->field_68);
    if (r < 0) {
        if (r == (int32_t)0x80552716)
            return;
        Unk_PrintTime();
        printf("sceNpSignalingActivateConnection() failed. 0x%x\n", r);
        return;
    }
    conn->field_258 = 2;
    Unk_PrintTime();
    printf("NpId %s connId %i\n", conn->m_npId.data, conn->field_68);
    Unk_PrintTime();
    printf("Activate Connection %s %i %i\n", conn->m_npId.data, conn->field_28, conn->field_6c);
}

// @func 0x009a5680 sym=_ZN20Unk_SignalingManager11sub_09a5680Ei
// Activate a slot now, or mark it for Update while g_151f82c is set.
int32_t Unk_SignalingManager::sub_09a5680(int32_t id)
{
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL)
        return -1;
    if (!conn->field_2c)
        return -1;
    if (field_5f40 || conn->field_68 != 0)
        return 0;
    if (g_151f82c) {
        conn->field_258 = 1;
        return 0;
    }
    int32_t r = sceNpSignalingActivateConnection(m_ctxId, &conn->m_npId, &conn->field_68);
    if (r < 0) {
        if (r == (int32_t)0x80552716)
            return -1;
        Unk_PrintTime();
        printf("sceNpSignalingActivateConnection() failed. 0x%x\n", r);
        return -1;
    }
    Unk_PrintTime();
    printf("NpId %s connId %i\n", conn->m_npId.data, conn->field_68);
    Unk_PrintTime();
    printf("Activate Connection %s %i %i\n", conn->m_npId.data, conn->field_28, conn->field_6c);
    return 0;
}

// @func 0x009a5810 sym=_ZN20Unk_SignalingManager11sub_09a5810Ei
// Signaling connection status of a slot (2 when offline, -1 on error).
int32_t Unk_SignalingManager::sub_09a5810(int32_t id)
{
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->field_2c || conn->field_68 == 0)
        return -1;
    if (field_5f40)
        return 2;
    int32_t status;
    uint32_t addr;
    uint16_t port;
    status = 0;
    port = 0;
    addr = 0;
    int32_t r = sceNpSignalingGetConnectionStatus(m_ctxId, conn->field_68, &status, &addr, &port);
    if (r >= 0)
        return status;
    Unk_PrintTime();
    printf("sceNpMatching2SignalingGetConnectionStatus() failed . ret = 0x%x\n", r);
    return -1;
}

// @func 0x009a58e0 sym=_ZN20Unk_SignalingManager11sub_09a58e0EPK8Unk_NpId
// Add a reference to the slot of a peer, or take a free slot for it and start the
// signaling connection (offline: address from the cache).  Returns the slot id or -1.
int32_t Unk_SignalingManager::sub_09a58e0(const Unk_NpId* npId)
{
    if (sub_09a64f0(npId))
        return -1;

    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].vf_10(npId)) {
            m_conns[i].field_6c++;
            return m_conns[i].field_28;
        }
    }

    uint64_t slot;
    for (slot = 0; slot <= 31; slot++) {
        if (!m_conns[slot].vf_18())
            break;
    }
    if (slot > 31)
        return -1;

    Unk_SignalingConnection* conn = &m_conns[slot];
    conn->vf_08();
    conn->field_28 = field_08++;
    conn->field_6c = 1;
    conn->field_2c = true;
    conn->m_npId = *npId;
    conn->field_68 = 0;
    Unk_NetAddress none;
    sub_0c82fe0(&none);
    conn->m_addr.ip = none.ip;
    conn->m_addr.port = none.port;
    conn->m_eventConn.sub_0999350();
    conn->m_eventConn.sub_0997310();
    // Unk_NetEventConnection +0x160 (declared as padding in unk/sce-net.h) takes the id.
    *(int32_t*)((uint8_t*)&conn->m_eventConn + 0x160) = conn->field_28;
    strcpy(conn->m_eventConn.m_name, npId->data);

    if (field_5f40) {
        if (strcmp(npId->data, field_5f1c.data) == 0)
            return conn->field_28;
        uint32_t ip = 0;
        uint16_t port = 0;
        for (int64_t i = 0; i <= 31; i++) {
            if (strcmp(field_5098[i].npId.data, npId->data) == 0) {
                ip = field_5098[i].ip;
                port = field_5098[i].port;
                break;
            }
        }
        Unk_NetAddress peer;
        sub_0c83010(&peer, Unk_Ntohl(ip), Unk_Ntohs(port));
        conn->m_addr.ip = peer.ip;
        conn->m_addr.port = peer.port;
        Unk_PrintTime();
        printf("%16s   %s:%d   ---- cached\n", conn->m_npId.data, sub_09a4160(ip), Unk_Ntohs(port));
        conn->field_68 = 1;
        return conn->field_28;
    }

    int32_t r = sceNpSignalingGetConnectionFromNpId(m_ctxId, &conn->m_npId, &conn->field_68);
    if (r < 0 && r != (int32_t)0x8055270e) {
        Unk_PrintTime();
        printf("sceNpSignalingGetConnectionFromNpId() failed . ret = 0x%x\n", r);
        return conn->field_28;
    }
    if (conn->field_68 == 0)
        return conn->field_28;
    r = sceNpSignalingActivateConnection(m_ctxId, &conn->m_npId, &conn->field_68);
    if (r < 0) {
        Unk_PrintTime();
        printf("sceNpSignalingActivateConnection() failed. 0x%x\n", r);
        return conn->field_28;
    }
    int32_t status;
    uint32_t addr;
    uint16_t port;
    status = 0;
    port = 0;
    addr = 0;
    r = sceNpSignalingGetConnectionStatus(m_ctxId, conn->field_68, &status, &addr, &port);
    if (r < 0) {
        Unk_PrintTime();
        printf("sceNpMatching2SignalingGetConnectionStatus() failed . ret = 0x%x\n", r);
        return conn->field_28;
    }
    if (status == 2) {
        Unk_NetAddress peer;
        sub_0c83010(&peer, Unk_Ntohl(addr), Unk_Ntohs(port));
        conn->m_addr.ip = peer.ip;
        conn->m_addr.port = peer.port;
        Unk_PrintTime();
        printf("%24s   %1d     %s:%d   ---- cached\n", conn->m_npId.data, status, sub_09a4160(addr),
               Unk_Ntohs(port));
    }
    return conn->field_28;
}

// @func 0x009a5dd0 sym=_ZN20Unk_SignalingManager11sub_09a5dd0Ei
Unk_SignalingConnection* Unk_SignalingManager::sub_09a5dd0(int32_t index)
{
    return &m_conns[index];
}

// @func 0x009a5de0 sym=_ZN20Unk_SignalingManager11sub_09a5de0Ei
// Slot by manager id (in use or not).
Unk_SignalingConnection* Unk_SignalingManager::sub_09a5de0(int32_t id)
{
    for (uint32_t i = 0; i < kMaxConnections; i++) {
        Unk_SignalingConnection* conn = &m_conns[i];
        if (conn->field_28 == id)
            return conn;
    }
    return NULL;
}

// @func 0x009a5e10 sym=_ZN20Unk_SignalingManager11sub_09a5e10Ei
bool Unk_SignalingManager::sub_09a5e10(int32_t id)
{
    return sub_09a5de0(id) != NULL;
}

// @func 0x009a5e30 sym=_ZN20Unk_SignalingManager11sub_09a5e30EiP14Unk_NetAddress
int32_t Unk_SignalingManager::sub_09a5e30(int32_t id, Unk_NetAddress* pOut)
{
    if (id < 0)
        return -1;
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    pOut->ip = conn->m_addr.ip;
    pOut->port = conn->m_addr.port;
    return 0;
}

// @func 0x009a5e90 sym=_ZN20Unk_SignalingManager11sub_09a5e90EiPi
// Connection information code 2 (bandwidth); 10000 when offline.
int32_t Unk_SignalingManager::sub_09a5e90(int32_t id, int32_t* pOut)
{
    if (id < 0)
        return -1;
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    if (field_5f40) {
        *pOut = 10000;
        return 0;
    }
    Unk_NpSignalingConnectionInfo info;
    info.bandwidth = -1;
    int32_t r = sceNpSignalingGetConnectionInfo(m_ctxId, conn->field_68, 2, &info);
    *pOut = info.bandwidth;
    return r;
}

// @func 0x009a5f30 sym=_ZN20Unk_SignalingManager11sub_09a5f30EiPi
// Connection information code 1 (round trip time); 0 when offline.
int32_t Unk_SignalingManager::sub_09a5f30(int32_t id, int32_t* pOut)
{
    if (id < 0)
        return -1;
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    if (field_5f40) {
        *pOut = 0;
        return 0;
    }
    Unk_NpSignalingConnectionInfo info;
    info.rtt = -1;
    int32_t r = sceNpSignalingGetConnectionInfo(m_ctxId, conn->field_68, 1, &info);
    *pOut = info.rtt;
    return r;
}

// @func 0x009a5fd0 sym=_ZN20Unk_SignalingManager11sub_09a5fd0Ei
// Quality 5 (best) .. 1 from the slot's field_0c (thresholds 50, 80, 120, 200); 0 if none.
int32_t Unk_SignalingManager::sub_09a5fd0(int32_t id)
{
    if (id < 0)
        return 0;
    Unk_SignalingConnection* conn = sub_09a5de0(id);
    if (conn == NULL)
        return 0;
    uint32_t v = conn->field_0c;
    if (v < 50)
        return 5;
    if (v < 80)
        return 4;
    if (v < 120)
        return 3;
    if (v < 200)
        return 2;
    return 1;
}

// @func 0x009a6020 sym=_ZN20Unk_SignalingManager11sub_09a6020EPK14Unk_NetAddress
// Slot in use with this peer address.
Unk_SignalingConnection* Unk_SignalingManager::sub_09a6020(const Unk_NetAddress* addr)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].m_addr.ip == addr->ip &&
            m_conns[i].m_addr.port == addr->port)
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x009a6090 sym=_ZN20Unk_SignalingManager6UpdateEv
// Update [string-evidence: assert function text].
int32_t Unk_SignalingManager::Update()
{
    sub_09a4320();

    int32_t activating = 0;
    for (int i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18())
            activating += m_conns[i].field_258 == 2;
    }
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && activating < 64 && m_conns[i].field_258 == 1) {
            sub_09a5520(m_conns[i].field_28);
            break;
        }
    }

    if (field_5f4c) {
        Unk_NetAddress from;
        char buffer[0x1000];
        sub_0c82fe0(&from);
        memset(buffer, 0, sizeof(buffer));
        while (field_6280.sub_09a88f0(buffer, 0xfff, &from) > 0) {
            Unk_SignalingHello* msg = (Unk_SignalingHello*)buffer;
            if (msg->type == 0x66) {
                if (strcasecmp(field_5f1c.data, msg->npId.data) != 0) {
                    Unk_PrintTime();
                    printf("RESPONSE : recv from %s\n", msg->npId.data);
                    sub_09a50a0(&msg->npId);
                }
            } else if (msg->type == 0x65) {
                if (strcasecmp(field_5f1c.data, msg->npId.data) != 0) {
                    Unk_PrintTime();
                    printf("HELLO : recv from %s\n", msg->npId.data);
                    sub_09a50a0(&msg->npId);
                    Unk_SignalingHello reply;
                    reply.type = 0x66;
                    reply.npId = field_5f1c;
                    Unk_NetAddress to;
                    sub_0c82ff0(&to, 0xff, 0xff, 0xff, 0xff, (uint16_t)Unk_NetInfo()->vf_98());
                    field_6280.sub_09a88e0(&reply, sizeof(reply), &to);
                }
            } else {
                RECON_ASSERT(false, "false", s_file, "Update", 0x45e);
            }
            sub_0c82fe0(&from);
            memset(buffer, 0, sizeof(buffer));
        }
    }
    return 0;
}

// @func 0x009a64c0 sym=_ZN20Unk_SignalingManager11sub_09a64c0EPK8Unk_NpId
// Remember a peer that dropped with error 0x8055270f (ring of 32).
void Unk_SignalingManager::sub_09a64c0(const Unk_NpId* npId)
{
    field_4c14[field_4c10 & 31] = *npId;
    field_4c10++;
}

// @func 0x009a64f0 sym=_ZN20Unk_SignalingManager11sub_09a64f0EPK8Unk_NpId
bool Unk_SignalingManager::sub_09a64f0(const Unk_NpId* npId)
{
    uint32_t n = field_4c10 < 32 ? field_4c10 : 32;
    for (uint64_t i = 0; i < n; i++) {
        if (strcmp(field_4c14[i].data, npId->data) == 0)
            return true;
    }
    return false;
}

// @func 0x009a6560 sym=_ZN20Unk_SignalingManager11sub_09a6560Ei
// True when at least one slot is connected and none of them has more than `window`
// packets unacknowledged (Unk_NetConnection::sub_0997580).
bool Unk_SignalingManager::sub_09a6560(int32_t window)
{
    bool any = false;
    for (uint32_t i = 0; i < kMaxConnections; i++) {
        Unk_SignalingConnection* conn = sub_09a5dd0(i);
        if (conn->vf_18() && conn->vf_30()) {
            any = true;
            if (!conn->m_eventConn.sub_0997580(window))
                return false;
        }
    }
    return any;
}

// @func 0x009a65f0 sym=_ZN20Unk_SignalingManager11sub_09a65f0Ev
void Unk_SignalingManager::sub_09a65f0()
{
    g_1524870->vf_68();
}

// @func 0x009a6610 sym=_ZN20Unk_SignalingManager11sub_09a6610Ev
int32_t Unk_SignalingManager::sub_09a6610()
{
    return field_5618;
}

// @func 0x009a6620 sym=_ZN20Unk_SignalingManager11sub_09a6620Ei
Unk_NpId* Unk_SignalingManager::sub_09a6620(int32_t index)
{
    return &field_561c[index];
}

// @func 0x009a6630 sym=_ZN23Unk_SignalingConnection5vf_18Ev
bool Unk_SignalingConnection::vf_18()
{
    return field_2c;
}

// @func 0x009a6640 sym=_ZN23Unk_SignalingConnection5vf_20Ev
int32_t Unk_SignalingConnection::vf_20()
{
    return field_28;
}

// @func 0x009a6650 sym=_ZN23Unk_SignalingConnection5vf_28Ei
bool Unk_SignalingConnection::vf_28(int32_t id)
{
    return field_28 == id;
}

// @func 0x009a6660 sym=_ZN23Unk_SignalingConnection5vf_30Ev
bool Unk_SignalingConnection::vf_30()
{
    if (!field_2c)
        return false;
    if (field_68 == 0)
        return false;
    return m_addr.port != 0;
}

// @func 0x009a6680 sym=_ZN23Unk_SignalingConnection5vf_38Ev
bool Unk_SignalingConnection::vf_38()
{
    return field_2e;
}

// @func 0x009a6690 sym=_ZN23Unk_SignalingConnection5vf_40Ev
bool Unk_SignalingConnection::vf_40()
{
    return field_2d;
}

// @func 0x009a66a0 sym=_ZN23Unk_SignalingConnection5vf_48Ev
Unk_NpId* Unk_SignalingConnection::vf_48()
{
    return &m_npId;
}

// @func 0x009a66b0 sym=_ZN23Unk_SignalingConnection5vf_50Ev
Unk_NetAddress* Unk_SignalingConnection::vf_50()
{
    return &m_addr;
}

// @func 0x009a66c0 sym=_ZN23Unk_SignalingConnection5vf_58Ev
Unk_NetEventConnection* Unk_SignalingConnection::vf_58()
{
    return &m_eventConn;
}

// @func 0x009a66d0 sym=_ZN23Unk_SignalingConnection5vf_60Ev
Unk_9a3a00* Unk_SignalingConnection::vf_60()
{
    return &field_200;
}

// @func 0x009a66e0 sym=_ZN23Unk_SignalingConnection5vf_68Eb
void Unk_SignalingConnection::vf_68(bool b)
{
    field_2d = b;
}

// @func 0x009a66f0 sym=_ZN23Unk_SignalingConnection5vf_70Eb
void Unk_SignalingConnection::vf_70(bool b)
{
    field_2e = b;
}

// @func 0x009a6700 sym=_ZN23Unk_SignalingConnection5vf_78Ev
bool Unk_SignalingConnection::vf_78()
{
    return field_68 != 0;
}

// @func 0x009a6710 sym=_ZN23Unk_SignalingConnection5vf_80Ev
int32_t Unk_SignalingConnection::vf_80()
{
    return 0;
}

// @func 0x009a6720 sym=_ZN20Unk_SignalingManager11sub_09a6720Ev
int32_t Unk_SignalingManager::sub_09a6720()
{
    return 0;
}

// @func 0x009a6730 sym=_GLOBAL__sub_I_np_connection_manager_orbis.cpp
// (static initialiser: manager and connection vtables, the 32 slot constructors,
// callback counts, lock, then the TU 1041 endpoint constructor as a tail call.)
Unk_SignalingManager g_16f1330;
