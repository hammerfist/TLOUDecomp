// np-connection-manager-otg.cpp
//
// TU 1408 (0xc05ec0..0xc087c0, 67 functions).  Reconstruction by o55-ndnet-4.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/np-connection-manager-otg.cpp
//
// Peer connection manager built on the exchange library of TU 1614 (object g_1a8b050,
// declared in unk/sce-net.h; not reconstructed).  The shape follows the signaling manager
// of np-connection-manager-orbis.cpp (TU 1039): one static manager (g_1a8b060, built by the
// static initialiser 0xc086b0) holding 32 connection slots, here of 0x2a0 bytes.
//   * Manager vtable 0x14f2aa8 (23 slots), connection vtable 0x14f2a10 (17 slots); both
//     classes are used by no other TU and are declared here (file-local overlay).
//   * The exchange calls back on its own thread: connection events (sub_0c06870) are
//     queued into the front one of two callback buffers (AddCallback [N],
//     m_pFrontCallbacksBuffer / m_numCallbacks / kMaxSignalingCallbacks [N] from the assert
//     text) under a spin lock and handled by the update (slot +0x08).
//   * A stream endpoint (TU 1041) at +0x6ff8 talks to the exchange server named by
//     GetOtgConnectionManager [N] ('pServerConfig->m_otgExchangeServer' [N]): packets of a
//     12-byte header (type, 64-bit id, both big endian) and, for types 3 and 4, a length and
//     payload.  Serialise [N] / Deserialise [N] are the assert function names; the packet
//     is a 0x828-byte stack object (0x800-byte buffer, then the decoded fields).
//     Types seen: 0 hello (sent on init), 1 bye (shutdown), 3 data (forwarded to and from
//     the exchange), 4 join request (carries the local online id).
//   * Every sub_0c84ff0(0x16, 1) / sub_0c84ff0(0x16, 0) pair is the remains of a stripped
//     message on channel 0x16 (same pattern as net-event-connection.cpp): Unk_OtgNetError.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/process.h"       // StringToStringId, sub_0a750c0, sub_0a75110
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/msg.h"           // sub_0c84ff0
#include "unk/sce-net.h"       // Unk_NetEventConnection, Unk_9a7fb0, Unk_1a8b050, ...

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/np-connection-manager-otg.cpp";

// ---------------------------------------------------------------------------
// File-local helpers and types
// ---------------------------------------------------------------------------

static inline void Unk_OtgNetError()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// 0x14-byte online id (the first 0x14 bytes of a Unk_NpId), copied whole [V] 0xc065b4.
struct Unk_OtgOnlineId {
    char data[0x14];
};

enum { kMaxConnections = 32, kMaxSignalingCallbacks = 32 };   // kMaxSignalingCallbacks [N]

// One queued callback (0x20 bytes).
struct Unk_OtgCallback {
    int32_t         connId;      // +0x00 [V] exchange connection id
    int32_t         event;       // +0x04 [V] 0 connection event, 1 join request
    int32_t         errorCode;   // +0x08 [V] 0 connected, 2 refused (INFERRED: remembered)
    Unk_OtgOnlineId onlineId;    // +0x0c [V] requester (event 1)
};
struct Unk_OtgCallbackBuffer {                     // 0x404 bytes
    Unk_OtgCallbackBuffer() : m_numCallbacks(0) {}
    int32_t         m_numCallbacks;                // +0x000 [N]
    Unk_OtgCallback m_callbacks[kMaxSignalingCallbacks];
};

// Members whose construction the static initialiser shows (the shared types have no
// constructors).
struct Unk_OtgNetAddress : Unk_NetAddress {
    Unk_OtgNetAddress() { sub_0c82fe0(this); }
};
struct Unk_OtgSpinLock : Unk_SpinLock {
    Unk_OtgSpinLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};

// Server configuration (file-local overlay; only the members read here).
struct Unk_OtgHostPort {
    const char* host;            // +0x00 [V] strcpy source
    uint16_t    port;            // +0x08 [V]
};
struct Unk_OtgServer {
    uint8_t          pad_00[8];
    Unk_OtgHostPort* field_08;   // +0x08 [V]
};
struct Unk_OtgServerConfig {
    uint8_t        pad_00[0xf8];
    Unk_OtgServer* m_otgExchangeServer;   // +0xf8  [N] assert text
    Unk_OtgServer* m_otgStunServer;       // +0x100 [N] assert text
    Unk_OtgServer* field_108;             // +0x108 [V] optional
};

// Packet (0x828-byte stack object in every user).
struct Unk_OtgPacket {
    Unk_OtgPacket() : m_size(0), m_type(0), m_id(0), m_length(0), m_pData(NULL) {}

    // Serialise [N] (assert function text; inlined into every sender).  Header, optional
    // length and payload, then the whole buffer is sent.  5: too large, 6: send failed.
    int32_t Serialise(Unk_9a7fb0* ep)
    {
        if ((size_t)m_length + 0x10 > sizeof(m_buffer)) {
            RECON_ASSERT(false, "false", s_file, "Serialise", 0x10c);
            puts("Data to send is too large for buffer");
            return 5;
        }
        uint8_t* p = m_buffer;
        *(uint32_t*)p = __builtin_bswap32(m_type);
        *(uint64_t*)(p + 4) = sceNetHtonll(m_id);
        p += 12;
        if (m_type == 3 || m_type == 4) {
            *(uint32_t*)p = __builtin_bswap32(m_length);
            p += 4;
            memcpy(p, m_pData, m_length);
            p += m_length;
        }
        m_size = p - m_buffer;

        uint8_t* q = m_buffer;
        int32_t left = (int32_t)m_size;
        while (left != 0) {
            int32_t n = ep->sub_09a8640(q, left, false);
            if (n < 0) {
                printf("OS_Send failed with error code 0x%08x\n", n);
                return 6;
            }
            q += n;
            left -= n;
        }
        return 0;
    }
    bool Deserialise(Unk_9a7fb0* ep);

    uint8_t     m_buffer[0x800];   // +0x000 [V]
    uint64_t    m_size;            // +0x800 [V]
    uint32_t    m_type;            // +0x808 [V]
    uint64_t    m_id;              // +0x810 [V]
    uint32_t    m_length;          // +0x818 [V]
    const void* m_pData;           // +0x820 [V]
};

// ---------------------------------------------------------------------------
// Connection slot: 0x2a0 bytes, vtable 0x14f2a10 (17 slots).  Names UNRESOLVED.
// ---------------------------------------------------------------------------
class Unk_OtgConnection {
public:
    Unk_OtgConnection() : field_290(0) {}

    virtual int32_t vf_00();                         // 0xc06280 reset, 0
    virtual int32_t vf_08();                         // 0xc06290 reset
    virtual bool    vf_10(const char* name);         // 0xc06330 same peer
    virtual bool    vf_18();                         // 0xc08590 in use
    virtual int32_t vf_20();                         // 0xc085a0 id
    virtual bool    vf_28(int32_t id);               // 0xc085b0
    virtual bool    vf_30();                         // 0xc085c0 in use, connected, with address
    virtual bool    vf_38();                         // 0xc085e0
    virtual bool    vf_40();                         // 0xc085f0
    virtual Unk_NpId* vf_48();                       // 0xc08600 peer NP id
    virtual Unk_NetAddress* vf_50();                 // 0xc08610
    virtual Unk_NetEventConnection* vf_58();         // 0xc08620
    virtual Unk_9a3a00* vf_60();                     // 0xc08630
    virtual void    vf_68(bool b);                   // 0xc08640
    virtual void    vf_70(bool b);                   // 0xc08650
    virtual bool    vf_78();                         // 0xc08660 has an exchange connection
    virtual Unk_1a8b050_PeerInfo* vf_80();           // 0xc08670

    int32_t  field_08;          // +0x008 [V] cleared by reset
    uint32_t field_0c;          // +0x00c [V] quality metric (manager slot +0x70)
    int32_t  field_10;          // +0x010 [V] cleared by reset
    int32_t  field_14;          // +0x014 [V] -1 after reset
    int32_t  field_18;          // +0x018 [V]
    int32_t  field_1c;          // +0x01c [V]
    uint64_t field_20;          // +0x020 [V]
    int32_t  field_28;          // +0x028 [V] manager-assigned id
    bool     field_2c;          // +0x02c [V] in use
    bool     field_2d;          // +0x02d [V] refused (vf_68)
    bool     field_2e;          // +0x02e [V] closed (vf_70)
    Unk_NpId m_npId;            // +0x02f [V] peer (unaligned)
    uint8_t  pad_53[5];
    Unk_OtgNetAddress m_addr;   // +0x058 [V] peer address (host order)
    int32_t  field_68;          // +0x068 [V] exchange connection id (-1 = none)
    int32_t  field_6c;          // +0x06c [V] reference count
    Unk_NetEventConnection m_eventConn;   // +0x070 [V]
    Unk_9a3a00 field_200;       // +0x200 [V] TU 1038 object
    int32_t  field_258;         // +0x258 [V] state: 1 deferred, 2 connecting, 3 connected
    int32_t  field_25c;         // +0x25c [V] statistics (manager slot +0x60)
    int32_t  field_260;         // +0x260 [V] statistics x2000 (manager slot +0x68)
    bool     field_264;         // +0x264 [V] send a join request when activated later
    uint8_t  pad_265[3];
    Unk_1a8b050_PeerInfo field_268;   // +0x268 [V]
    int32_t  field_290;         // +0x290 [V] connect time-out stamp (sub_0a750c0)
    uint8_t  pad_294[0xc];
};

// ---------------------------------------------------------------------------
// Manager: vtable 0x14f2aa8 (23 slots).  Names UNRESOLVED except where noted.
// ---------------------------------------------------------------------------
class Unk_OtgConnectionManager {
public:
    virtual int32_t sub_0c07510(const Unk_NpId* npId, bool offline, uint16_t port,
                                Unk_9a9a50* a4);                                   // +0x00 init
    virtual int32_t sub_0c08250();                                                 // +0x08 update
    virtual int32_t sub_0c077c0();                                                 // +0x10 shut down
    virtual int32_t sub_0c08680();                                                 // +0x18 0 (arguments UNRESOLVED)
    virtual int32_t sub_0c07e80(const Unk_NpId* npId);                             // +0x20 add connection
    virtual int32_t sub_0c07bf0(int32_t id);                                       // +0x28 activate
    virtual int32_t sub_0c07de0(int32_t id);                                       // +0x30 status
    virtual int32_t sub_0c07940(int32_t id);                                       // +0x38 release
    virtual Unk_OtgConnection* sub_0c07ff0(int32_t index);                         // +0x40
    virtual Unk_OtgConnection* sub_0c08000(int32_t id);                            // +0x48
    virtual Unk_OtgConnection* sub_0c081e0(const Unk_NetAddress* addr);            // +0x50
    virtual int32_t sub_0c08050(int32_t id, Unk_NetAddress* pOut);                 // +0x58
    virtual int32_t sub_0c080b0(int32_t id, int32_t* pOut);                        // +0x60
    virtual int32_t sub_0c08110(int32_t id, int32_t* pOut);                        // +0x68
    virtual int32_t sub_0c08190(int32_t id);                                       // +0x70 quality 0..5
    virtual void    sub_0c08420(const Unk_NpId* npId);                             // +0x78 remember peer
    virtual bool    sub_0c08450(const Unk_NpId* npId);                             // +0x80 remembered
    virtual bool    sub_0c084c0(int32_t window);                                   // +0x88
    virtual int32_t sub_0c08570();                                                 // +0x90
    virtual Unk_NpId* sub_0c08580(int32_t index);                                  // +0x98
    virtual void    sub_0c08550();                                                 // +0xa0
    virtual Unk_9ac3a0* sub_0c08690();                                             // +0xa8
    virtual int32_t sub_0c086a0();                                                 // +0xb0 0

    void AddCallback(int32_t connId, int32_t errorCode, int32_t event,
                     const Unk_OtgOnlineId* pId);                                  // [N]
    void sub_0c06460();                                                            // swap and handle
    void sub_0c06530(const Unk_OtgCallback* cb);                                   // handle one
    Unk_OtgConnection* sub_0c06980(int32_t connId);
    Unk_OtgConnection* sub_0c069e0(const char* name);
    int32_t sub_0c06a50(int32_t id);                                               // connect
    void    sub_0c06c50(const Unk_1a8b050_Stats* stats);
    Unk_OtgConnection* sub_0c06d00(uint64_t peerId);
    int32_t sub_0c06dc0(uint64_t id, const void* data, uint32_t len);              // send data
    int32_t sub_0c06f00(uint64_t id, const void* data, uint32_t len);
    void    sub_0c06f10();                                                         // connect + hello
    void    ExchangeUpdate();                                                      // [N]
    void    sub_0c07370();                                                         // bye + close
    void    sub_0c07440(uint64_t id);                                              // join request
    void    sub_0c07a00(int32_t id);                                               // deferred connect
    bool    sub_0c08030(int32_t id);

    int32_t  field_08;                                   // +0x0008 [V] next id (0x1234)
    uint32_t pad_0c;
    Unk_OtgConnection m_conns[kMaxConnections];          // +0x0010 [V]
    uint32_t field_5410;                                 // +0x5410 [V] count, ring of field_5414
    Unk_NpId field_5414[32];                             // +0x5414 [V]
    uint8_t  pad_5894[0x584];                            // not touched here (the orbis manager
                                                         // has an address cache of this size)
    int32_t  field_5e18;                                 // +0x5e18 [V] count of field_5e1c
    Unk_NpId field_5e1c[64];                             // +0x5e1c [V] (INFERRED 64: fills up to +0x671c)
    Unk_NpId m_localNpId;                                // +0x671c [V] local NP id
    Unk_9ac3a0 field_6740;                               // +0x6740 [V] TU 1047 object
    bool     field_6768;                                 // +0x6768 [V] offline (no exchange)
    uint8_t  pad_6769[0xb];
    bool     field_6774;                                 // +0x6774 [V] cleared by init
    uint8_t  pad_6775[3];
    Unk_OtgCallbackBuffer m_callbackBuffers[2];          // +0x6778 [V]
    Unk_OtgCallbackBuffer* m_pFrontCallbacksBuffer;      // +0x6f80 [N]
    uint64_t pad_6f88;
    Unk_OtgSpinLock m_lock;                              // +0x6f90 [V]
    Unk_9a7fb0 field_6fb0;                               // +0x6fb0 [V] TU 1041 endpoint (unused here)
    Unk_9a7fb0 field_6ff8;                               // +0x6ff8 [V] exchange server stream
    Unk_9a9a50* field_7040;                              // +0x7040 [V]
    bool     field_7048;                                 // +0x7048 [V] field_7040 opened
};

// Server endpoints copied from the configuration (.bss; buffer sizes INFERRED from the
// spacing of the globals).
char     g_1a920b0[0x10];   // stun host
uint16_t g_1a920c0;         // stun port
char     g_1a920d0[0x10];   // third host
uint16_t g_1a920e0;         // third port
char     g_1a920f0[0x10];   // exchange host
uint16_t g_1a92100;         // exchange port
bool     g_1a92102;         // third server present

static void* sub_0c060c0(size_t size);
static void  sub_0c06100(void* p);

// Static objects in construction order (static initialiser 0xc086b0).
Unk_1a8b050 g_1a8b050(sub_0c060c0, sub_0c06100);
Unk_OtgConnectionManager g_1a8b060;

// @func 0x00c05ec0 sym=_ZL11sub_0c05ec0PcmPKcz
// @func 0x00c05f80 sym=_ZL11sub_0c05f80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c05ec0, sub_0c05f80)

// @func 0x00c060a0
uint64_t sub_0c060a0(const char* str)
{
    return StringToStringId(str, true);
}

// @func 0x00c060c0 sym=_ZL11sub_0c060c0m
// Allocator handed to the exchange: operator new[] under allocation context 0x14.
static void* sub_0c060c0(size_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    PushAllocator(&ctx, "", 0, "");
    void* p = operator new[](size);
    PopAllocator();
    return p;
}

// @func 0x00c06100 sym=_ZL11sub_0c06100Pv
static void sub_0c06100(void* p)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    PushAllocator(&ctx, "", 0, "");
    if (p != NULL)
        operator delete[](p);
    PopAllocator();
}

// @func 0x00c06140 sym=_Z23GetOtgConnectionManagerPK19Unk_OtgServerConfig
// GetOtgConnectionManager [string-evidence: assert function text].
Unk_OtgConnectionManager* GetOtgConnectionManager(const Unk_OtgServerConfig* pServerConfig)
{
    RECON_ASSERT(pServerConfig->m_otgExchangeServer, "pServerConfig->m_otgExchangeServer", s_file,
                 "GetOtgConnectionManager", 0x188);
    RECON_ASSERT(pServerConfig->m_otgStunServer, "pServerConfig->m_otgStunServer", s_file,
                 "GetOtgConnectionManager", 0x189);
    strcpy(g_1a920f0, pServerConfig->m_otgExchangeServer->field_08->host);
    g_1a92100 = pServerConfig->m_otgExchangeServer->field_08->port;
    strcpy(g_1a920b0, pServerConfig->m_otgStunServer->field_08->host);
    g_1a920c0 = pServerConfig->m_otgStunServer->field_08->port;
    if (pServerConfig->field_108 != NULL) {
        g_1a92102 = true;
        strcpy(g_1a920d0, pServerConfig->field_108->field_08->host);
        g_1a920e0 = pServerConfig->field_108->field_08->port;
    }
    return &g_1a8b060;
}

// @func 0x00c06280 sym=_ZN17Unk_OtgConnection5vf_00Ev
int32_t Unk_OtgConnection::vf_00()
{
    vf_08();
    return 0;
}

// @func 0x00c06290 sym=_ZN17Unk_OtgConnection5vf_08Ev
int32_t Unk_OtgConnection::vf_08()
{
    field_6c = 0;
    field_2e = false;
    field_2c = false;
    field_2d = false;
    field_28 = 0;
    field_68 = -1;
    memset(&m_npId, 0, sizeof(m_npId));
    field_08 = 0;
    field_0c = 0;
    field_10 = 0;
    field_14 = -1;
    field_18 = 0;
    field_1c = 0;
    field_200.sub_09a3b30();
    field_20 = 0;
    field_200.sub_09a3b90(1);
    field_258 = 0;
    field_260 = 0;
    return 0;
}

// @func 0x00c06330 sym=_ZN17Unk_OtgConnection5vf_10EPKc
bool Unk_OtgConnection::vf_10(const char* name)
{
    return strcmp(name, m_npId.data) == 0;
}

// @func 0x00c06350 sym=_ZN24Unk_OtgConnectionManager11AddCallbackEiiiPK15Unk_OtgOnlineId
// AddCallback [string-evidence: assert function text].
void Unk_OtgConnectionManager::AddCallback(int32_t connId, int32_t errorCode, int32_t event,
                                           const Unk_OtgOnlineId* pId)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT(m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks,
                 "m_pFrontCallbacksBuffer->m_numCallbacks < kMaxSignalingCallbacks", s_file,
                 "AddCallback", 0x1c1);
    Unk_OtgCallback& cb =
        m_pFrontCallbacksBuffer->m_callbacks[m_pFrontCallbacksBuffer->m_numCallbacks++];
    cb.connId = connId;
    cb.errorCode = errorCode;
    cb.event = event;
    if (pId != NULL)
        cb.onlineId = *pId;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00c06460 sym=_ZN24Unk_OtgConnectionManager11sub_0c06460Ev
// Swap the callback buffers and handle what was queued.  The front pointer is read
// before the lock is taken.
void Unk_OtgConnectionManager::sub_0c06460()
{
    Unk_OtgCallbackBuffer* buffer = m_pFrontCallbacksBuffer;
    Unk_SpinLockAcquire(&m_lock.m_word);
    m_pFrontCallbacksBuffer = (m_pFrontCallbacksBuffer == &m_callbackBuffers[0])
                                  ? &m_callbackBuffers[1] : &m_callbackBuffers[0];
    Unk_SpinLockRelease(&m_lock.m_word);
    for (int64_t i = 0; i < buffer->m_numCallbacks; i++)
        sub_0c06530(&buffer->m_callbacks[i]);
    buffer->m_numCallbacks = 0;
}

// @func 0x00c06530 sym=_ZN24Unk_OtgConnectionManager11sub_0c06530EPK15Unk_OtgCallback
// Handle one queued callback.
void Unk_OtgConnectionManager::sub_0c06530(const Unk_OtgCallback* cb)
{
    Unk_OtgConnection* conn = sub_0c06980(cb->connId);

    if (cb->event == 0) {
        if (cb->errorCode != 0) {
            if (conn != NULL && cb->errorCode == 2)
                sub_0c08420(conn->vf_48());
            if (conn != NULL) {
                conn->vf_68(cb->errorCode == 2);
                conn->vf_70(true);
                conn->vf_08();
                conn->vf_58()->sub_0999350();
                conn->vf_58()->sub_0997310();
            }
            if (g_1a8b050.sub_0cfbff0(cb->connId) != 0)
                Unk_OtgNetError();
            return;
        }

        if (conn == NULL) {
            if (g_1a8b050.sub_0cfbff0(cb->connId) != 0)
                Unk_OtgNetError();
            Unk_OtgNetError();
            return;
        }

        conn->field_258 = 3;
        uint16_t port = 0;
        uint32_t ip = 0;
        if (g_1a8b050.sub_0cfc010(cb->connId, &ip, &port) == 0) {
            Unk_NetAddress addr;
            sub_0c83010(&addr, ip, port);
            conn->m_addr.ip = addr.ip;
            conn->m_addr.port = addr.port;
            if (g_1a8b050.sub_0cfc040(cb->connId, &ip, &port) == 0) {
                Unk_NetAddress addr2;
                sub_0c83010(&addr2, ip, port);
                if (!field_7048) {
                    field_7040->sub_09a9a50(&addr2);
                    field_7048 = true;
                }
                Unk_1a8b050_PeerInfo* info;
                g_1a8b050.sub_0cfc070(cb->connId, &info);
                conn->field_268 = *info;
                Unk_OtgNetError();
            }
        }
        Unk_OtgNetError();
    } else if (cb->event == 1) {
        Unk_OtgOnlineId id = cb->onlineId;
        Unk_OtgConnection* found = sub_0c069e0(id.data);
        if (found == NULL) {
            // The 0x14-byte online id is passed where a 0x24-byte NP id is copied
            // (original behaviour).
            int32_t newId = sub_0c07e80((const Unk_NpId*)&id);
            if (newId != -1) {
                found = sub_0c08000(newId);
                found->field_6c--;
            }
        }
        if (found != NULL && found->field_258 == 0)
            sub_0c06a50(found->field_28);
        Unk_OtgNetError();
    }
}

// @func 0x00c06870 sym=_ZL11sub_0c06870iiPv
// Exchange callback (params +0x68): connection event.
static void sub_0c06870(int32_t connId, int32_t errorCode, void* user)
{
    Unk_OtgNetError();
    ((Unk_OtgConnectionManager*)user)->AddCallback(connId, errorCode, 0, NULL);
}

// @func 0x00c06980 sym=_ZN24Unk_OtgConnectionManager11sub_0c06980Ei
// Slot in use with this exchange connection id.
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c06980(int32_t connId)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].field_68 == connId)
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x00c069e0 sym=_ZN24Unk_OtgConnectionManager11sub_0c069e0EPKc
// Slot in use with this peer.
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c069e0(const char* name)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].vf_10(name))
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x00c06a50 sym=_ZN24Unk_OtgConnectionManager11sub_0c06a50Ei
// Open the exchange connection of slot `id` (deferred while g_151f82c is set).
int32_t Unk_OtgConnectionManager::sub_0c06a50(int32_t id)
{
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->field_2c)
        return -1;
    if (field_6768 || conn->field_68 != -1)
        return 0;
    if (g_151f82c) {
        conn->field_264 = false;
        conn->field_258 = 1;
        return 0;
    }
    if (g_1a8b050.sub_0cfbfc0(StringToStringId(conn->m_npId.data, true), &conn->field_68) != 0) {
        conn->vf_68(true);
        Unk_OtgNetError();
        return -1;
    }
    sub_0a750c0(&conn->field_290, 15.0f);
    conn->field_258 = 2;
    Unk_OtgNetError();
    Unk_OtgNetError();
    return 0;
}

// @func 0x00c06b80 sym=_ZL11sub_0c06b80PK17Unk_1a8b050_StatsPv
// Exchange callback (params +0x78): peer statistics.
static void sub_0c06b80(const Unk_1a8b050_Stats* stats, void* user)
{
    Unk_OtgNetError();
    ((Unk_OtgConnectionManager*)user)->sub_0c06c50(stats);
}

// @func 0x00c06c50 sym=_ZN24Unk_OtgConnectionManager11sub_0c06c50EPK17Unk_1a8b050_Stats
void Unk_OtgConnectionManager::sub_0c06c50(const Unk_1a8b050_Stats* stats)
{
    uint64_t peerId = stats->field_08;
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && StringToStringId(m_conns[i].m_npId.data, true) == peerId) {
            Unk_OtgNetError();
            m_conns[i].field_260 = stats->field_54 * 2000;
            m_conns[i].field_25c = stats->field_58;
            return;
        }
    }
}

// @func 0x00c06d00 sym=_ZN24Unk_OtgConnectionManager11sub_0c06d00Em
// Slot in use whose peer string id is `peerId`.
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c06d00(uint64_t peerId)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && StringToStringId(m_conns[i].m_npId.data, true) == peerId)
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x00c06d70 sym=_ZL11sub_0c06d70mPKvjPv
// Exchange callback (params +0x70): send data through the server stream.
static int32_t sub_0c06d70(uint64_t id, const void* data, uint32_t len, void* user)
{
    Unk_OtgNetError();
    return ((Unk_OtgConnectionManager*)user)->sub_0c06dc0(id, data, len);
}

// @func 0x00c06dc0 sym=_ZN24Unk_OtgConnectionManager11sub_0c06dc0EmPKvj
// Send a type 3 (data) packet.  The 'Serialise' assert text belongs to the inlined
// Unk_OtgPacket::Serialise.
int32_t Unk_OtgConnectionManager::sub_0c06dc0(uint64_t id, const void* data, uint32_t len)
{
    Unk_OtgPacket packet;
    packet.m_type = 3;
    packet.m_id = id;
    packet.m_length = len;
    packet.m_pData = data;
    return packet.Serialise(&field_6ff8);
}

// @func 0x00c06f00 sym=_ZN24Unk_OtgConnectionManager11sub_0c06f00EmPKvj
int32_t Unk_OtgConnectionManager::sub_0c06f00(uint64_t id, const void* data, uint32_t len)
{
    return g_1a8b050.sub_0cfc0c0(id, data, len);
}

// @func 0x00c06f10 sym=_ZN24Unk_OtgConnectionManager11sub_0c06f10Ev
// Connect the server stream and send the type 0 (hello) packet.
void Unk_OtgConnectionManager::sub_0c06f10()
{
    field_6ff8.sub_09a8460(g_1a920f0, g_1a92100, 1, 1);
    Unk_OtgPacket packet;
    packet.m_type = 0;
    packet.m_id = StringToStringId(m_localNpId.data, true);
    packet.Serialise(&field_6ff8);
}

// @func 0x00c06ff0 sym=_ZN24Unk_OtgConnectionManager14ExchangeUpdateEv
// ExchangeUpdate [string-evidence: assert function text].  Read one packet from the
// server stream when it is readable: type 4 queues a join request, type 3 is handed to
// the exchange.
void Unk_OtgConnectionManager::ExchangeUpdate()
{
    if (field_6ff8.sub_09a8340() == 0)
        return;
    Unk_OtgPacket packet;
    if (!packet.Deserialise(&field_6ff8))
        return;
    switch (packet.m_type) {
    case 4:
        AddCallback(0, 0, 1, (const Unk_OtgOnlineId*)packet.m_pData);
        break;
    case 3:
        g_1a8b050.sub_0cfc0c0(packet.m_id, packet.m_pData, packet.m_length);
        break;
    default:
        RECON_ASSERT(false, "false", s_file, "ExchangeUpdate", 0x2b8);
        break;
    }
}

// @func 0x00c071a0 sym=_ZN13Unk_OtgPacket11DeserialiseEP10Unk_9a7fb0
// Deserialise [string-evidence: assert function text].  Reads the header, then the length
// and payload of types 3 / 4; true once a packet is complete.  m_size only adds the last
// read of each part, and after a short read `p` is left at the start of that read
// (original behaviour).
bool Unk_OtgPacket::Deserialise(Unk_9a7fb0* ep)
{
    int32_t state = 0;
    uint32_t want = 12;
    uint8_t* p = m_buffer;
    int32_t n = ep->sub_09a8680(p, want, 0);
    while (n > 0) {
        if ((uint32_t)n != want) {
            want -= n;
            p += n;
            n = ep->sub_09a8680(p, want, 0);
            continue;
        }
        m_size += want;
        switch (state) {
        case 0:
            m_type = __builtin_bswap32(*(uint32_t*)p);
            m_id = sceNetNtohll(*(uint64_t*)(p + 4));
            p += 12;
            if (m_type == 3 || m_type == 4)
                want = 4;
            else if (m_type < 3)
                return true;
            else
                RECON_ASSERT(false, "false", s_file, "Deserialise", 0x13f);
            break;
        case 1:
            want = __builtin_bswap32(*(uint32_t*)p);
            p += 4;
            m_length = want;
            break;
        case 2:
            m_pData = p;
            return true;
        default:
            RECON_ASSERT(false, "false", s_file, "Deserialise", 0x14a);
            break;
        }
        state++;
        n = ep->sub_09a8680(p, want, 0);
    }
    return false;
}

// @func 0x00c07370 sym=_ZN24Unk_OtgConnectionManager11sub_0c07370Ev
// Send the type 1 (bye) packet and close the stream when it was sent.
void Unk_OtgConnectionManager::sub_0c07370()
{
    Unk_OtgPacket packet;
    packet.m_type = 1;
    packet.m_id = StringToStringId(m_localNpId.data, true);
    if (packet.Serialise(&field_6ff8) == 0)
        field_6ff8.sub_09a82f0();
}

// @func 0x00c07440 sym=_ZN24Unk_OtgConnectionManager11sub_0c07440Em
// Send a type 4 packet (join request) for peer `id` carrying the local online id.
void Unk_OtgConnectionManager::sub_0c07440(uint64_t id)
{
    Unk_OtgPacket packet;
    packet.m_type = 4;
    packet.m_id = id;
    packet.m_pData = &m_localNpId;
    packet.m_length = 0x14;
    packet.Serialise(&field_6ff8);
}

// @func 0x00c07510 sym=_ZN24Unk_OtgConnectionManager11sub_0c07510EPK8Unk_NpIdbtP10Unk_9a9a50
// Init: connect the server stream, start the exchange unless offline, reset the slots.
int32_t Unk_OtgConnectionManager::sub_0c07510(const Unk_NpId* npId, bool offline, uint16_t port,
                                              Unk_9a9a50* a4)
{
    field_6768 = offline;
    field_6774 = false;
    m_localNpId = *npId;
    field_7048 = false;
    field_7040 = a4;
    sub_0c06f10();

    if (!field_6768) {
        Unk_1a8b050_Params params;
        memset(&params.field_00, 0, 0x1c);
        params.field_20 = NULL;
        params.field_28 = 0;
        params.field_30 = 0;
        params.field_38 = 0;
        params.field_40 = NULL;
        params.field_48 = 0xd96;
        params.field_4a = 0;
        params.field_4b = 1;
        params.field_4c = 1;
        params.field_50 = 0;
        params.field_58 = 0;
        params.field_5a = 0x7fff;
        params.field_5c = 0x10;
        memset(&params.field_60, 0, 0x20);
        params.field_80 = NULL;
        params.field_88 = 15000;
        params.field_8c = 30000;
        params.field_90 = 0;
        params.field_98 = NULL;
        params.field_a0 = 500;
        params.field_a4 = 12;
        params.field_a8 = 24;

        params.field_20 = g_1a920b0;
        params.field_28 = g_1a920c0;
        if (g_1a92102)
            params.field_40 = g_1a920d0;
        params.field_48 = g_1a920e0;
        params.field_60 = NULL;
        params.field_00 = StringToStringId(npId->data, true);
        params.field_68 = sub_0c06870;
        params.field_70 = sub_0c06d70;
        params.field_78 = sub_0c06b80;
        params.field_80 = this;
        params.field_4c = 1;
        params.field_58 = port;
        params.field_88 = 10000;
        params.field_8c = 60000;
        field_6740.sub_09ac3a0();
        params.field_90 = 0x28;
        params.field_98 = &field_6740;
        Unk_OtgNetError();
        params.field_5c = 0x40;
        if (g_1a8b050.sub_0cfbf10(&params) != 0) {
            Unk_OtgNetError();
            return 0;
        }
    }

    for (int64_t i = 0; i < kMaxConnections; i++) {
        m_conns[i].vf_00();
        m_conns[i].vf_60()->sub_09a3a00((int32_t)i);
    }
    field_08 = 0x1234;
    field_5410 = 0;
    m_pFrontCallbacksBuffer = &m_callbackBuffers[0];
    return 0;
}

// @func 0x00c077c0 sym=_ZN24Unk_OtgConnectionManager11sub_0c077c0Ev
// Shut down: reset every slot, close its exchange connection, say bye, stop the exchange.
int32_t Unk_OtgConnectionManager::sub_0c077c0()
{
    for (int64_t i = 0; i < kMaxConnections; i++) {
        m_conns[i].m_eventConn.sub_0999350();
        m_conns[i].m_eventConn.sub_0997310();
        m_conns[i].vf_60()->sub_09a3c30();
        if (m_conns[i].vf_18() && !field_6768) {
            if (g_1a8b050.sub_0cfbff0(m_conns[i].field_68) != 0)
                Unk_OtgNetError();
        }
    }
    sub_0c07370();
    g_1a8b050.sub_0cfbed0();
    sub_0ce1130();
    return 0;
}

// @func 0x00c07940 sym=_ZN24Unk_OtgConnectionManager11sub_0c07940Ei
// Release one reference; the last one resets the slot and closes the connection.
int32_t Unk_OtgConnectionManager::sub_0c07940(int32_t id)
{
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->field_2c)
        return -1;
    Unk_OtgNetError();
    if (--conn->field_6c <= 0) {
        conn->m_eventConn.sub_0999350();
        conn->m_eventConn.sub_0997310();
        conn->field_2c = false;
        if (g_1a8b050.sub_0cfbff0(conn->field_68) != 0)
            Unk_OtgNetError();
        conn->field_258 = 0;
    }
    return 0;
}

// @func 0x00c07a00 sym=_ZN24Unk_OtgConnectionManager11sub_0c07a00Ei
// Deferred connect (from the update): join request first when field_264 is set.
void Unk_OtgConnectionManager::sub_0c07a00(int32_t id)
{
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->field_2c || field_6768 || conn->field_68 != -1)
        return;
    if (conn->field_264)
        sub_0c07440(StringToStringId(conn->m_npId.data, true));
    if (g_1a8b050.sub_0cfbfc0(StringToStringId(conn->m_npId.data, true), &conn->field_68) != 0) {
        conn->vf_68(true);
        conn->field_258 = 0;
    } else {
        sub_0a750c0(&conn->field_290, 15.0f);
        conn->field_258 = 2;
        Unk_OtgNetError();
    }
    Unk_OtgNetError();
}

// @func 0x00c07bf0 sym=_ZN24Unk_OtgConnectionManager11sub_0c07bf0Ei
// Activate: send a join request and open the exchange connection (deferred while
// g_151f82c is set).
int32_t Unk_OtgConnectionManager::sub_0c07bf0(int32_t id)
{
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->field_2c)
        return -1;
    if (field_6768 || conn->field_68 != -1)
        return 0;
    if (g_151f82c) {
        conn->field_264 = true;
        conn->field_258 = 1;
        return 0;
    }
    sub_0c07440(StringToStringId(conn->m_npId.data, true));
    if (g_1a8b050.sub_0cfbfc0(StringToStringId(conn->m_npId.data, true), &conn->field_68) != 0) {
        conn->vf_68(true);
        Unk_OtgNetError();
        return -1;
    }
    Unk_OtgNetError();
    Unk_OtgNetError();
    return 0;
}

// @func 0x00c07de0 sym=_ZN24Unk_OtgConnectionManager11sub_0c07de0Ei
// Status: -1 none, 2 connected (or offline), 1 pending (exchange result 7).
int32_t Unk_OtgConnectionManager::sub_0c07de0(int32_t id)
{
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->field_2c || conn->field_68 == -1)
        return -1;
    if (field_6768)
        return 2;
    uint16_t port = 0;
    uint32_t ip = 0;
    int32_t r = g_1a8b050.sub_0cfc010(conn->field_68, &ip, &port);
    if (r == 0)
        return 2;
    if (r == 7)
        return 1;
    Unk_OtgNetError();
    return -1;
}

// @func 0x00c07e80 sym=_ZN24Unk_OtgConnectionManager11sub_0c07e80EPK8Unk_NpId
// Add (or reference) the slot of a peer; returns its id, -1 if remembered or full.
int32_t Unk_OtgConnectionManager::sub_0c07e80(const Unk_NpId* npId)
{
    if (sub_0c08450(npId))
        return -1;
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].vf_10(npId->data)) {
            m_conns[i].field_6c++;
            return m_conns[i].field_28;
        }
    }
    uint64_t slot = 0;
    while (m_conns[slot].vf_18()) {
        if (++slot >= kMaxConnections)
            return -1;
    }

    Unk_OtgConnection* conn = &m_conns[slot];
    conn->vf_08();
    conn->field_28 = field_08++;
    conn->field_6c = 1;
    conn->field_2c = true;
    conn->m_npId = *npId;
    conn->field_68 = -1;
    Unk_NetAddress none;
    sub_0c82fe0(&none);
    conn->m_addr.ip = none.ip;
    conn->m_addr.port = none.port;
    conn->m_eventConn.sub_0999350();
    conn->m_eventConn.sub_0997310();
    // Unk_NetEventConnection +0x160 (declared as padding in unk/sce-net.h) takes the id.
    *(int32_t*)((uint8_t*)&conn->m_eventConn + 0x160) = conn->field_28;
    strcpy(conn->m_eventConn.m_name, npId->data);
    return conn->field_28;
}

// @func 0x00c07ff0 sym=_ZN24Unk_OtgConnectionManager11sub_0c07ff0Ei
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c07ff0(int32_t index)
{
    return &m_conns[index];
}

// @func 0x00c08000 sym=_ZN24Unk_OtgConnectionManager11sub_0c08000Ei
// Slot by manager id (in use or not).
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c08000(int32_t id)
{
    for (uint32_t i = 0; i <= 31; ++i) {
        // Q14: Use a signed slot index for both the ID comparison and the returned address.
        const int32_t index = static_cast<int32_t>(i);
        if (m_conns[index].field_28 == id)
            return &m_conns[index];
    }
    return NULL;
}

// @func 0x00c08030 sym=_ZN24Unk_OtgConnectionManager11sub_0c08030Ei
bool Unk_OtgConnectionManager::sub_0c08030(int32_t id)
{
    return sub_0c08000(id) != NULL;
}

// @func 0x00c08050 sym=_ZN24Unk_OtgConnectionManager11sub_0c08050EiP14Unk_NetAddress
int32_t Unk_OtgConnectionManager::sub_0c08050(int32_t id, Unk_NetAddress* pOut)
{
    if (id < 0)
        return -1;
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    pOut->ip = conn->m_addr.ip;
    pOut->port = conn->m_addr.port;
    return 0;
}

// @func 0x00c080b0 sym=_ZN24Unk_OtgConnectionManager11sub_0c080b0EiPi
int32_t Unk_OtgConnectionManager::sub_0c080b0(int32_t id, int32_t* pOut)
{
    if (id < 0)
        return -1;
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    *pOut = conn->field_25c;
    return 0;
}

// @func 0x00c08110 sym=_ZN24Unk_OtgConnectionManager11sub_0c08110EiPi
// 0 when offline; otherwise field_260, which is also the return value (original behaviour).
int32_t Unk_OtgConnectionManager::sub_0c08110(int32_t id, int32_t* pOut)
{
    if (id < 0)
        return -1;
    Unk_OtgConnection* conn = sub_0c08000(id);
    if (conn == NULL || !conn->vf_18() || conn->field_68 == -1 || conn->m_addr.port == 0)
        return -1;
    if (field_6768) {
        *pOut = 0;
        return 0;
    }
    int32_t v = conn->field_260;
    *pOut = v;
    return v;
}

// @func 0x00c08190 sym=_ZN24Unk_OtgConnectionManager11sub_0c08190Ei
// Quality 5 (best) .. 1 from the slot's field_0c (thresholds 50, 80, 120, 200); 0 if none.
int32_t Unk_OtgConnectionManager::sub_0c08190(int32_t id)
{
    if (id < 0)
        return 0;
    Unk_OtgConnection* conn = sub_0c08000(id);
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

// @func 0x00c081e0 sym=_ZN24Unk_OtgConnectionManager11sub_0c081e0EPK14Unk_NetAddress
// Slot in use with this peer address.
Unk_OtgConnection* Unk_OtgConnectionManager::sub_0c081e0(const Unk_NetAddress* addr)
{
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].m_addr.ip == addr->ip &&
            m_conns[i].m_addr.port == addr->port)
            return &m_conns[i];
    }
    return NULL;
}

// @func 0x00c08250 sym=_ZN24Unk_OtgConnectionManager11sub_0c08250Ev
// Update: server stream, exchange, queued callbacks, connect time-outs, then one
// deferred connect while fewer than four are connecting.
int32_t Unk_OtgConnectionManager::sub_0c08250()
{
    ExchangeUpdate();
    g_1a8b050.sub_0cfc0a0();
    sub_0c06460();

    int32_t connecting = 0;
    for (int64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && m_conns[i].field_258 == 2) {
            connecting++;
            if (sub_0a75110(&m_conns[i].field_290))
                sub_0c07940(m_conns[i].field_28);
        }
    }
    for (uint64_t i = 0; i < kMaxConnections; i++) {
        if (m_conns[i].vf_18() && connecting < 4 && m_conns[i].field_258 == 1) {
            sub_0c07a00(m_conns[i].field_28);
            break;
        }
    }
    return 0;
}

// @func 0x00c08420 sym=_ZN24Unk_OtgConnectionManager11sub_0c08420EPK8Unk_NpId
// Remember a refused peer (ring of 32).
void Unk_OtgConnectionManager::sub_0c08420(const Unk_NpId* npId)
{
    field_5414[field_5410 & 31] = *npId;
    field_5410++;
}

// @func 0x00c08450 sym=_ZN24Unk_OtgConnectionManager11sub_0c08450EPK8Unk_NpId
bool Unk_OtgConnectionManager::sub_0c08450(const Unk_NpId* npId)
{
    uint32_t n = field_5410 < 32 ? field_5410 : 32;
    for (uint32_t i = 0; i < n; i++) {
        if (strcmp(field_5414[i].data, npId->data) == 0)
            return true;
    }
    return false;
}

// @func 0x00c084c0 sym=_ZN24Unk_OtgConnectionManager11sub_0c084c0Ei
// True when at least one slot is connected and none of them has more than `window`
// packets unacknowledged (Unk_NetConnection::sub_0997580).
bool Unk_OtgConnectionManager::sub_0c084c0(int32_t window)
{
    bool any = false;
    for (uint32_t i = 0; i < kMaxConnections; i++) {
        Unk_OtgConnection* conn = sub_0c07ff0(i);
        if (conn->vf_18() && conn->vf_30()) {
            any = true;
            if (!conn->m_eventConn.sub_0997580(window))
                return false;
        }
    }
    return any;
}

// @func 0x00c08550 sym=_ZN24Unk_OtgConnectionManager11sub_0c08550Ev
void Unk_OtgConnectionManager::sub_0c08550()
{
    g_1524870->vf_68();
}

// @func 0x00c08570 sym=_ZN24Unk_OtgConnectionManager11sub_0c08570Ev
int32_t Unk_OtgConnectionManager::sub_0c08570()
{
    return field_5e18;
}

// @func 0x00c08580 sym=_ZN24Unk_OtgConnectionManager11sub_0c08580Ei
Unk_NpId* Unk_OtgConnectionManager::sub_0c08580(int32_t index)
{
    return &field_5e1c[index];
}

// @func 0x00c08590 sym=_ZN17Unk_OtgConnection5vf_18Ev
bool Unk_OtgConnection::vf_18()
{
    return field_2c;
}

// @func 0x00c085a0 sym=_ZN17Unk_OtgConnection5vf_20Ev
int32_t Unk_OtgConnection::vf_20()
{
    return field_28;
}

// @func 0x00c085b0 sym=_ZN17Unk_OtgConnection5vf_28Ei
bool Unk_OtgConnection::vf_28(int32_t id)
{
    return field_28 == id;
}

// @func 0x00c085c0 sym=_ZN17Unk_OtgConnection5vf_30Ev
bool Unk_OtgConnection::vf_30()
{
    if (!field_2c)
        return false;
    if (field_68 == -1)
        return false;
    return m_addr.port != 0;
}

// @func 0x00c085e0 sym=_ZN17Unk_OtgConnection5vf_38Ev
bool Unk_OtgConnection::vf_38()
{
    return field_2e;
}

// @func 0x00c085f0 sym=_ZN17Unk_OtgConnection5vf_40Ev
bool Unk_OtgConnection::vf_40()
{
    return field_2d;
}

// @func 0x00c08600 sym=_ZN17Unk_OtgConnection5vf_48Ev
Unk_NpId* Unk_OtgConnection::vf_48()
{
    return &m_npId;
}

// @func 0x00c08610 sym=_ZN17Unk_OtgConnection5vf_50Ev
Unk_NetAddress* Unk_OtgConnection::vf_50()
{
    return &m_addr;
}

// @func 0x00c08620 sym=_ZN17Unk_OtgConnection5vf_58Ev
Unk_NetEventConnection* Unk_OtgConnection::vf_58()
{
    return &m_eventConn;
}

// @func 0x00c08630 sym=_ZN17Unk_OtgConnection5vf_60Ev
Unk_9a3a00* Unk_OtgConnection::vf_60()
{
    return &field_200;
}

// @func 0x00c08640 sym=_ZN17Unk_OtgConnection5vf_68Eb
void Unk_OtgConnection::vf_68(bool b)
{
    field_2d = b;
}

// @func 0x00c08650 sym=_ZN17Unk_OtgConnection5vf_70Eb
void Unk_OtgConnection::vf_70(bool b)
{
    field_2e = b;
}

// @func 0x00c08660 sym=_ZN17Unk_OtgConnection5vf_78Ev
bool Unk_OtgConnection::vf_78()
{
    return field_68 != -1;
}

// @func 0x00c08670 sym=_ZN17Unk_OtgConnection5vf_80Ev
Unk_1a8b050_PeerInfo* Unk_OtgConnection::vf_80()
{
    return &field_268;
}

// @func 0x00c08680 sym=_ZN24Unk_OtgConnectionManager11sub_0c08680Ev
int32_t Unk_OtgConnectionManager::sub_0c08680()
{
    return 0;
}

// @func 0x00c08690 sym=_ZN24Unk_OtgConnectionManager11sub_0c08690Ev
Unk_9ac3a0* Unk_OtgConnectionManager::sub_0c08690()
{
    return &field_6740;
}

// @func 0x00c086a0 sym=_ZN24Unk_OtgConnectionManager11sub_0c086a0Ev
int32_t Unk_OtgConnectionManager::sub_0c086a0()
{
    return 0;
}

// @func 0x00c086b0 sym=_GLOBAL__sub_I_np_connection_manager_otg.cpp
// (static initialiser: g_1a8b050 with its atexit destructor, then the manager and
// connection vtables, the 32 slot constructors, callback counts, lock and the two TU 1041
// endpoint constructors, the last as a tail call.  The objects are defined above.)
