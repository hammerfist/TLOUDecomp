// Provisional declarations for libSceNet / libScePosix socket imports and the
// socket wrapper of socket-ps4.cpp (TU 1520).
//
// Import names are NID-hash verified (nid_names table). The prototypes are
// INFERRED from register usage at the call sites in TU 1520 plus the public
// BSD socket API; struct type names are placeholders (Unk_*), not SDK names.
#pragma once

#include <stddef.h>
#include <stdint.h>

// 16-byte socket address as built on the stack before every bind/connect/send
// call in TU 1520: sin_len, sin_family (2), port and address in network order,
// and a 16-bit "virtual port" at +8 that only the P2P paths fill in (0x0100).
struct Unk_SockaddrIn {
    uint8_t  len;       // +0x00  0, or 0x10 on the P2P paths
    uint8_t  family;    // +0x01  always 2 (AF_INET)
    uint16_t port;      // +0x02  big-endian (movbe)
    uint32_t addr;      // +0x04  big-endian (movbe)
    uint16_t vport;     // +0x08  0x0100 on P2P paths, else 0
    uint8_t  zero[6];   // +0x0a
};

// 0x18-byte event record passed to sceNetEpollControl / sceNetEpollWait.
struct Unk_EpollEvent {
    uint32_t events;    // +0x00  Select registers 0xb
    uint32_t pad_04;
    uint64_t field_08;
    uint64_t field_10;
};

extern "C" {
// libSceNet
int  sceNetTerm(void);
int *sceNetErrnoLoc(void);
int  sceNetSocket(const char *name, int family, int type, int protocol);
int  sceNetBind(int s, const Unk_SockaddrIn *addr, uint32_t addrLen);
int  sceNetListen(int s, int backlog);
int  sceNetConnect(int s, const Unk_SockaddrIn *addr, uint32_t addrLen);
int  sceNetSend(int s, const void *buf, size_t len, int flags);
int  sceNetRecv(int s, void *buf, size_t len, int flags);
int  sceNetSendto(int s, const void *buf, size_t len, int flags, const Unk_SockaddrIn *to,
                  uint32_t toLen);
int  sceNetRecvfrom(int s, void *buf, size_t len, int flags, Unk_SockaddrIn *from,
                    uint32_t *fromLen);
int  sceNetEpollCreate(const char *name, int flags);
int  sceNetEpollControl(int eid, int op, int id, Unk_EpollEvent *ev);
int  sceNetEpollWait(int eid, Unk_EpollEvent *events, int maxEvents, int timeout);
int  sceNetEpollDestroy(int eid);
int  sceNetPoolCreate(const char *name, int size, int flags);
int  sceNetPoolDestroy(int memid);
int  sceNetResolverCreate(const char *name, int memid, int flags);
int  sceNetResolverStartNtoa(int rid, const char *hostname, uint32_t *addr, int timeout,
                             int retry, int flags);
int  sceNetResolverDestroy(int rid);

// libScePosix (BSD names)
int setsockopt(int s, int level, int name, const void *val, uint32_t len);
int getsockopt(int s, int level, int name, void *val, uint32_t *len);
int accept(int s, Unk_SockaddrIn *addr, uint32_t *addrLen);
int connect(int s, const Unk_SockaddrIn *addr, uint32_t addrLen);
int shutdown(int s, int how);
int sendto(int s, const void *buf, size_t len, int flags, const Unk_SockaddrIn *to,
           uint32_t toLen);
int recvfrom(int s, void *buf, size_t len, int flags, Unk_SockaddrIn *from, uint32_t *fromLen);
int getpeername(int s, Unk_SockaddrIn *addr, uint32_t *addrLen);
int close(int fd);
}

// ---------------------------------------------------------------------------
// socket-ps4.cpp types
// ---------------------------------------------------------------------------

// IPv4 endpoint: address in host order (stored in a 64-bit slot), port.
// Name of the type UNRESOLVED.
struct Unk_NetAddress {
    uint64_t ip;    // +0x00  host order; some writers sign-extend, others zero-extend
    uint16_t port;  // +0x08  host order
};

// Socket object. 'pSocketData' (assert text in Select) names the pointer, not
// the type. 'nativeHandle' and 'kInvalidSocket' (-1) are from CreateSocket's
// assert text 'nativeHandle == kInvalidSocket'.
struct Unk_SocketData {
    int32_t nativeHandle;      // +0x00  -1 = invalid
    uint8_t isP2P       : 1;   // +0x04 bit0: sceNetSendto/Recvfrom path (INFERRED meaning)
    uint8_t nonBlocking : 1;   // +0x04 bit1: MSG_DONTWAIT (0x80) on send/recv (INFERRED)
    uint8_t useCrypto   : 1;   // +0x04 bit2: send flag 0x100000 (INFERRED meaning)
    uint8_t useSig      : 1;   // +0x04 bit3: send flag 0x200000 (INFERRED meaning)
    uint8_t pad_04      : 4;
    uint8_t pad_05[3];
    int32_t epoll;             // +0x08  epoll id created lazily by Select, -1 = none
};

const char *sub_0c83410(int err);                                      // 0x0c83410
int Select(Unk_SocketData *pSocketData, int timeoutMs, uint32_t events); // 0x0c839f0
int sub_0c83e40(Unk_SocketData *sock);                                 // 0x0c83e40 close
void sub_0c82fe0(Unk_NetAddress *addr);                                // 0x0c82fe0 clear endpoint
void sub_0c83080(Unk_SocketData *sock);                                // 0x0c83080 init (invalid handle)
bool sub_0c83090(const Unk_SocketData *sock);                          // 0x0c83090 holds a handle
int  sub_0c83690(Unk_SocketData *sock, const void *buf, size_t len);   // 0x0c83690 send
int  Receive(Unk_SocketData *sock, void *buf, size_t len);             // 0x0c836e0
int  CreateSocket(Unk_SocketData *sock, uint32_t type);                // 0x0c83d00
int  ResolveAddressByName(Unk_NetAddress *out, const char *host, uint16_t port);   // 0x0c83e80
void sub_0c83f70(Unk_SocketData *sock, const Unk_NetAddress *addr);    // 0x0c83f70 blocking connect

// ---------------------------------------------------------------------------
// ndlib/net/nd-net-np-message.cpp (TU 1025, o55-ndnet-1): NP message queue.
// ---------------------------------------------------------------------------

// 36-byte sender record stored in a queue entry (+0x00) and copied out by
// sub_0996650 (one 32-byte + one 4-byte move). Type UNRESOLVED.
struct Unk_NpMessagePeer {
    uint32_t words[9];   // +0x00 .. +0x24
};

int32_t sub_09963b0(void);                                              // clear queue
int32_t sub_09963c0(void);                                              // print queued ids
int32_t sub_0996470(uint32_t id, uint32_t *pIndex, bool remove);        // find (and remove)
int32_t sub_0996500(uint32_t index, int32_t *pTag, void *pBuf, uint32_t *pSize);
int32_t sub_0996650(uint32_t index, Unk_NpMessagePeer *pPeer, void *pBuf, uint32_t *pSize);
int32_t NpPostMessage(int32_t tag, uint32_t id, const void *pData, uint32_t size);
int32_t sub_0996940(const void *pTo, uint32_t id, const void *pData, uint32_t size);
int32_t sub_0996990(const Unk_NpMessagePeer *pPeer, uint32_t id, const void *pData, uint32_t size);

// Object behind g_1524840 (lea+load: extern); sub_0996940 calls its slot +0xa0.
// Class and slot roles UNRESOLVED; only the slot used here is declared by type.
class Unk_1524840 {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual bool vf_80(const struct Unk_NpId *pNpId);   // +0x80 (np-connection-manager-orbis.cpp 0x9a50f1;
                                                        //  rsi = NP id, al tested; o55-ndnet-3)
    virtual void vf_88(); virtual void vf_90(); virtual void vf_98();
    virtual void vf_a0(const void *pTo, uint32_t id, const void *pData, uint32_t size); // +0xa0
};
extern Unk_1524840 *g_1524840;

// ---------------------------------------------------------------------------
// ndlib/net/net-connection.cpp (TU 1028, o55-ndnet-1): sequenced connection with
// acknowledgement bits.  Class name UNRESOLVED (callers NetConnectionSend /
// NetConnectionReceive in t1ps4/src/game/net/flow.cpp).  'm_highestAckedSequence',
// 'notify' and 'packetSequenceNumber' are from ReadPacketHeader's assert text.
// ---------------------------------------------------------------------------
struct Unk_BitStream;   // unk/ndlib-util.h

// 0x10-byte record per sent packet, queued until acknowledged or lost.
struct Unk_NetPacketNotify {
    uint32_t             m_data;                // +0x00 [V] copied from Unk_NetConnection +0xa0
    uint32_t             packetSequenceNumber;  // +0x04 [V][N]
    Unk_NetPacketNotify *m_pNext;               // +0x08 [V]
};

// Abstract: vtable 0x14ea0e0 (6 slots, all __cxa_pure_virtual).
class Unk_NetConnection {
public:
    Unk_NetConnection();                                                     // 0x997270
    void sub_0997310();                                                      // reset
    bool sub_09973e0(float timeout) const;                                   // receive timed out
    bool sub_0997430(Unk_BitStream *bs);                                     // write packet header
    bool sub_0997580(int32_t window) const;                                  // more than `window` unacked
    void sub_09975a0(Unk_BitStream *bs, bool flag) const;                    // header bits
    bool sub_09975f0(Unk_BitStream *bs);                                     // read packet
    bool ReadPacketHeader(Unk_BitStream *bs);                                // 0x997650 [N]

    virtual Unk_NetPacketNotify *vf_00() = 0;                                // +0x00 new notify record
    virtual void vf_08(Unk_BitStream *bs) = 0;                               // +0x08 read payload
    virtual void vf_10(Unk_BitStream *bs, Unk_NetPacketNotify *notify) = 0;  // +0x10 write payload
    virtual void vf_18(Unk_NetPacketNotify *notify) = 0;                     // +0x18 acknowledged
    virtual void vf_20(Unk_NetPacketNotify *notify) = 0;                     // +0x20 lost / dropped
    virtual void vf_28() = 0;                                                // +0x28 (not called here)

    uint32_t             m_sequence;            // +0x08 [V] last sent sequence number
    uint32_t             m_remoteSequence;      // +0x0c [V] last received sequence number
    uint32_t             field_10;              // +0x10 [V] cleared by reset
    uint32_t             m_ackBits;             // +0x14 [V] received history, bit 0 = newest
    uint32_t             m_highestAckedSequence;// +0x18 [V][N]
    uint32_t             field_1c[32];          // +0x1c [V] m_remoteSequence at send, by sequence & 31
    uint32_t             field_9c;              // +0x9c [V] cleared by reset
    uint32_t             field_a0;              // +0xa0 [V] copied into each notify record
    float                m_lastSendTime;        // +0xa4 [V] seconds (clock frame / 300)
    float                m_lastRecvTime;        // +0xa8 [V] seconds
    uint32_t             m_lostCount;           // +0xac [V]
    uint32_t             m_ackedCount;          // +0xb0 [V]
    uint32_t             field_b4;              // +0xb4 [V] cleared by reset
    uint32_t             field_b8;              // +0xb8 [V] cleared by reset
    char                 m_name[0x40];          // +0xbc [V] printed with %s (size INFERRED)
    bool                 field_fc;              // +0xfc [V] set when a packet was read
    Unk_NetPacketNotify *m_pHead;               // +0x100 [V] oldest unacknowledged
    Unk_NetPacketNotify *m_pTail;               // +0x108 [V]
};

// socket-ps4.cpp functions used by ndlib/net (definitions in
// src/shared/corelib/system/platform/socket-ps4.cpp; appended by o55-ndnet-1).
void sub_0c83010(Unk_NetAddress *addr, uint64_t ip, uint16_t port);               // 0x0c83010 endpoint
int  sub_0c83470(Unk_SocketData *sock, const Unk_NetAddress *addr);               // 0x0c83470 bind
int  sub_0c834f0(Unk_SocketData *sock, int backlog);                              // 0x0c834f0 listen
int  sub_0c83500(Unk_SocketData *sock, Unk_SocketData *client, Unk_NetAddress *peer); // 0x0c83500 accept

// ---------------------------------------------------------------------------
// ndlib/net/tasker-listener.cpp (TU 1042, o55-ndnet-1): TCP listener on port 4041
// that accepts one request line ("screenshot ..." / "taskname ...") and answers it.
// Class name UNRESOLVED; 'm_listenerSock' is from StartListening's assert text.
// ---------------------------------------------------------------------------
class Unk_TaskerListener {
public:
    Unk_TaskerListener();                                        // 0x9a91e0
    void StartListening();                                       // 0x9a9210 [N]
    void sub_09a92e0();                                          // poll for a request
    void sub_09a95a0(const char *text);                          // answer "taskname"
    void sub_09a9610(const void *data, uint32_t size);           // answer "screenshot"

    Unk_SocketData m_listenerSock;   // +0x00 [V][N]
    uint32_t       pad_0c;
    Unk_SocketData field_10;         // +0x10 [V] accepted client
    uint32_t       pad_1c;
    int32_t        field_20;         // +0x20 [V] request: 1 screenshot, 2 taskname (not set by the constructor)
    uint8_t        field_24;         // +0x24 [V] saved g_181a770[0xe5]
    uint8_t        field_25;         // +0x25 [V] saved g_181a770[0xe6]
};
extern Unk_TaskerListener g_16f77b8;
extern const uint64_t g_119bf98;     // rodata, 0: address the listener binds to

// ---------------------------------------------------------------------------
// ndlib/net/entitlements.cpp (TU 1046, o55-ndnet-1): additional-content (DLC) list
// and mounting.  Class name UNRESOLVED; 'g_NumDLCArchives' and 'kMaxDLCArchives' are
// from MountDLCArchives' assert text.
// ---------------------------------------------------------------------------

// 20-byte entitlement label (strcmp'd as a string; copied as 16 + 4 bytes).
struct Unk_AddcontLabel {
    char data[17];
    char pad[3];
};
// 24-byte record filled by sceAppContentGetAddcontInfoList (stride 0x18).
struct Unk_AddcontInfo {
    Unk_AddcontLabel label;    // +0x00
    uint32_t         status;   // +0x14 [V] 0, 1 (download queued here), 4 (mounted here)
};
struct Unk_DlcMount {          // 0x24 bytes
    Unk_AddcontLabel label;    // +0x00
    char             mountPoint[0x10];   // +0x14 [V] filled by sceAppContentAddcontMount
};

class Unk_Entitlements {
public:
    void          sub_09ab730();                                // refresh list, mount installed content
    Unk_DlcMount *sub_09ab9d0(const Unk_AddcontLabel *label);   // find mounted entry
    Unk_DlcMount *sub_09aba30(const Unk_AddcontLabel *label);   // mount, NULL on failure
    void          MountDLCArchives(const char *mountPoint);     // 0x9abad0 [N]
    bool          sub_09abcd0(const char *name) const;          // label known (name minus 5 chars)

    int32_t          m_numLabels;        // +0x0000 [V]
    Unk_AddcontLabel m_labels[0x200];    // +0x0004 [V] stride 0x14 (count bound INFERRED from layout)
    int32_t          m_numMounted;       // +0x2804 [V]
    Unk_DlcMount     m_mounted[0x20];    // +0x2808 [V] stride 0x24 (count bound INFERRED from layout)
    bool             field_2c88;         // +0x2c88 [V] cleared by sub_09ab730
    uint8_t          pad_2c89[3];
    uint32_t         m_archiveMask;      // +0x2c8c [V] bit i: dlc-map<i+1>.psarc mounted
};

extern "C" {
// libSceAppContent (import names NID-verified; prototypes INFERRED from the calls)
int sceAppContentGetAddcontInfoList(uint32_t serviceLabel, Unk_AddcontInfo *list, uint32_t listNum,
                                    uint32_t *hitNum);
int sceAppContentAddcontMount(uint32_t serviceLabel, const Unk_AddcontLabel *label, char *mountPoint);
int sceAppContentAddcontEnqueueDownload(uint32_t serviceLabel, const Unk_AddcontLabel *label);
}

// ---------------------------------------------------------------------------
// ndlib/net/net-predictor.cpp (TU 1031, o55-ndnet-1): extrapolation of a remote
// position / rotation from the last received sample.  Class name UNRESOLVED;
// 'm_velocity' is from GetSpeed's assert text.  Time stamps are 1/300 s frame
// counts passed by pointer (type UNRESOLVED).  Only the members touched by the
// reconstructed functions are named; the smoothing state at +0x28..+0x50 is used by
// the functions left out (0x999990, 0x999c70, ...).
// ---------------------------------------------------------------------------
#include "unk/simd-vec.h"

class Unk_NetPredictor {
public:
    void     sub_0999950();                                    // reset (clears the stamp too)
    void     sub_0999970();                                    // reset (keeps the stamp)
    float    sub_099a0e0(const int32_t *pFrame) const;         // field_2c * elapsed seconds
    Unk_Vec4 sub_099a260(const int32_t *pFrame) const;         // extrapolated position
    float    GetSpeed() const;                                 // 0x99a510 [N]

    __m128   field_00;     // +0x00 [V] position of the last sample
    __m128   field_10;     // +0x10 [V] rotation of the last sample (quaternion, INFERRED)
    int32_t  field_20;     // +0x20 [V] frame stamp of the last sample
    bool     field_24;     // +0x24 [V] a sample was received
    uint8_t  pad_25[3];
    float    field_28;     // +0x28 [V] cleared by reset
    float    field_2c;     // +0x2c [V] rate (per second) used by sub_099a0e0
    float    field_30;     // +0x30 [V]
    float    field_34;     // +0x34 [V]
    uint8_t  pad_38[8];
    __m128   field_40;     // +0x40 [V]
    __m128   m_velocity;   // +0x50 [V][N] per second
};

// ---------------------------------------------------------------------------
// ndlib/net/net-event-connection.cpp (TU 1030, o55-ndnet-2): Unk_NetConnection that
// carries game events.  Class names UNRESOLVED.  'n->m_event' and
// 'm_event->m_sendToObjectOwner' are from WritePacket's assert text; ReadPacket and
// WritePacket are the __FUNCTION__ strings of the +0x08 / +0x10 overrides.
// Events are created by CreateNetEventByType (t1ps4/src/game/net/net-event.cpp).
// ---------------------------------------------------------------------------
#include "unk/memory.h"   // Unk_SpinLock

class Unk_NetEventConnection;

// Event object (game side).  Only the members the connection touches.
class Unk_NetEvent {
public:
    virtual ~Unk_NetEvent();                                           // +0x00/+0x08 [V] delete via +0x08
    virtual void vf_10(Unk_BitStream *bs);                             // +0x10 read payload
    virtual void vf_18(Unk_BitStream *bs);                             // +0x18 write payload
    virtual void vf_20(Unk_NetEventConnection *conn);                  // +0x20 execute
    virtual void vf_28(Unk_NetEventConnection *conn, uint32_t count,
                       const uint16_t *data);                          // +0x28 execute with data
    virtual void vf_30(Unk_NetEventConnection *conn, uint64_t arg);    // +0x30 owner not usable
    virtual bool vf_38();                                              // +0x38 drop unsent (unreliable)
    virtual bool vf_40();                                              // +0x40 ready to execute

    uint8_t  m_type;               // +0x08 [V] 8 bits on the wire, CreateNetEventByType argument
    uint8_t  field_09;             // +0x09 [V] delivery: 0 ordered/reliable, 1 resent when lost, 2 unreliable
    uint8_t  m_refCount;           // +0x0a [V] one per queued node; deleted at 0
    bool     field_0b;             // +0x0b [V]
    bool     field_0c;             // +0x0c [V]
    bool     m_sendToObjectOwner;  // +0x0d [V][N]
    uint8_t  pad_0e[2];
    uint32_t field_10;             // +0x10 [V] owner object id (sub_07eaa10), sent when m_sendToObjectOwner
};

// 0x28-byte queue node, one per queued / sent / received event.
struct Unk_NetEventNode {
    Unk_NetEventNode();                     // 0x997f30
    ~Unk_NetEventNode();                    // 0x997f40

    Unk_NetEvent     *m_event;   // +0x00 [V][N]
    int32_t           m_seq;     // +0x08 [V] sequence number, -1 for unordered events
    uint16_t         *m_pData;   // +0x10 [V] operator new[] (count * 2)
    uint16_t          m_count;   // +0x18 [V] 0..15 on the wire
    uint16_t          field_1a;  // +0x1a [V] bool flag sent with the data
    uint32_t          pad_1c;
    Unk_NetEventNode *m_pNext;   // +0x20 [V]
};

// 0x18-byte packet notify record: Unk_NetPacketNotify + the nodes sent in the packet.
struct Unk_NetEventNotify : Unk_NetPacketNotify {
    Unk_NetEventNode *m_pNodes;  // +0x10 [V]
};

struct Unk_997260;                       // net-connection.cpp (file-local type)
void sub_0997260(Unk_997260 *p);         // 0x997260 notify record init (net-connection.cpp)

// 0x190 bytes; vtable 0x14ea120 (6 slots).
class Unk_NetEventConnection : public Unk_NetConnection {
public:
    typedef void (*Callback)(Unk_NetEvent *ev, float t);

    Unk_NetEventConnection();                                              // 0x997f90
    virtual Unk_NetPacketNotify *vf_00();                                  // 0x997f50
    virtual void vf_08(Unk_BitStream *bs);                                 // 0x998210 ReadPacket [N]
    virtual void vf_10(Unk_BitStream *bs, Unk_NetPacketNotify *notify);    // 0x998980 WritePacket [N]
    virtual void vf_18(Unk_NetPacketNotify *notify);                       // 0x999010 acknowledged
    virtual void vf_20(Unk_NetPacketNotify *notify);                       // 0x9991f0 lost
    virtual void vf_28();                                                  // 0x9996e0 print wait queue
    bool sub_0998020() const;                                              // events pending
    void sub_0998090(Unk_NetEvent *ev, uint32_t count, const uint16_t *data, bool flag); // queue
    void sub_0999350();                                                    // reset
    void sub_09995b0(Callback cb, void *p);                                // set callbacks
    void sub_09995c0();                                                    // drop expired unordered

    Unk_NetEventNode *m_pSendHead;     // +0x110 [V] ordered events not yet sent, by sequence
    Unk_NetEventNode *m_pSendTail;     // +0x118 [V]
    Unk_NetEventNode *m_pUnordHead;    // +0x120 [V] unordered events not yet sent
    Unk_NetEventNode *m_pUnordTail;    // +0x128 [V]
    Unk_NetEventNode *m_pRecvHead;     // +0x130 [V] received ordered events waiting, by sequence
    Unk_NetEventNode *m_pAckedHead;    // +0x138 [V] acknowledged ordered events past a gap
    int32_t           m_nextSendSeq;   // +0x140 [V]
    int32_t           m_lastAckedSeq;  // +0x144 [V] -1 initially
    uint32_t          m_nextRecvSeq;   // +0x148 [V] printed as "Wait Seq"
    uint32_t          pad_14c;
    Callback          field_150;       // +0x150 [V] called with (event, 0.0f) on receipt
    void             *field_158;       // +0x158 [V] set with field_150, not read here
    uint32_t          pad_160;
    int32_t           field_164;       // +0x164 [V] time stamp (sub_0a750c0, 0.5 s ahead)
    uint64_t          pad_168;
    Unk_SpinLock      m_lock;          // +0x170 [V]
};

Unk_NetEvent *CreateNetEventByType(uint8_t type);   // 0x3dba60 net-event.cpp (game) [N]; refcount 1

// Object at *(g_1524a70 + 0x10) + 0x10 whose state ReadPacket queries before running
// events.  g_1524a70 + 0x10 is 'g_ndConfig.m_pNetInfo' (assert text in nd-net-controller
// Init; its byte +0x32 is IsNetActive()).  Class and slot roles UNRESOLVED.
#include "unk/process-handle.h"   // Unk_ProcessHandle
// INFERRED: the objects returned by session slots +0x18 and +0x20 share this class.
class Unk_NetEventPeer {
public:
    virtual uint32_t vf_00();                // +0x00 id (nd-net-controller.cpp stores it)
    virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20();
    virtual bool vf_28();                    // +0x28

    Unk_ProcessHandle m_hObject;             // +0x08 [V] {record, id} (nd-net-controller.cpp 0xc04680)
};
// Record returned by session slot +0x08: a process handle at +0x08.
struct Unk_NetObjectRef {
    uint64_t          field_00;
    Unk_ProcessHandle m_hObject;             // +0x08 [V] {record, id}
};
class Unk_NetEventSession {
public:
    virtual bool vf_00();                    // +0x00
    virtual Unk_NetObjectRef *vf_08(uint32_t id); // +0x08 (net-phase-snapshot.cpp)
    virtual void vf_10();
    virtual Unk_NetEventPeer *vf_18(int32_t i);   // +0x18 (called with 0)
    virtual Unk_NetEventPeer *vf_20();       // +0x20 (nd-net-controller.cpp Init)
    virtual bool vf_28();                    // +0x28
    virtual bool vf_30();                    // +0x30
    virtual bool vf_38();                    // +0x38 (nd-net-controller.cpp 0xc049f0)
    virtual bool vf_40();                    // +0x40 (nd-net-controller.cpp)
};

#include "unk/startup.h"   // g_1524a70
// 'g_ndConfig.m_pNetInfo' is the pointer at g_1524a70 + 0x10 (inside its padding).
static inline Unk_NetEventSession *Unk_GetNetSession()
{
    uint8_t *pNetInfo = *(uint8_t **)((uint8_t *)&g_1524a70 + 0x10);
    return *(Unk_NetEventSession **)(pNetInfo + 0x10);
}

// ---------------------------------------------------------------------------
// ndlib/net/net-phase-snapshot.cpp (TU 1428, o55-ndnet-2): the last four received
// (animation id, time, phase, frame) samples of a remote object, newest first, and
// the phase interpolated between them.  Class names UNRESOLVED; 'm_snapshotCount' is
// from GetSnapshotPhase's assert text.  Times are seconds.
// ---------------------------------------------------------------------------
#include "unk/bound-frame.h"   // BoundFrame
class NdGameObject;            // unk/game-object.h

// 0x80 bytes; copied with the implicit assignment (+0x0c is padding, never copied).
struct Unk_NetPhaseSample {
    uint32_t   field_00;      // +0x00 [V] animation id (sub_09f99e0 key)
    float      field_04;      // +0x04 [V] time stamp
    float      field_08;      // +0x08 [V] phase 0..1
    BoundFrame m_frame;       // +0x10 [V]
    bool       field_70 : 1;  // +0x70 bit 0 [V]
    bool       field_70_1 : 1;// +0x70 bit 1 [V] phase wraps from 1 to 0 (looping, INFERRED)
};

// 0x230 bytes (operator new in nd-net-controller.cpp Init).
class Unk_NetPhaseSnapshot {
public:
    enum { kMaxSnapshots = 4 };

    Unk_NetPhaseSnapshot();                                         // 0xc1d310
    void sub_0c1d370();                                             // reset
    void sub_0c1d390(Unk_NetPhaseSample s);                         // add a sample (by value: nd-net-controller.cpp copies the argument [V 0xc042c5])
    bool GetSnapshotPhase(Unk_NetPhaseSample *pOut);                // 0xc1d4d0 [N]
    float sub_0c1d770(bool flag, float t, NdGameObject *pObj, const Unk_NetPhaseSample &s,
                      float *pRate);                                // phase at field_08
    void sub_0c1d850();                                             // advance field_08

    uint32_t           field_00;          // +0x000 [V] object id (session slot +0x08)
    uint32_t           pad_04;
    float              field_08;          // +0x008 [V] playback time
    float              field_0c;          // +0x00c [V] phase at field_08 (sub_0c1d770)
    float              field_10;          // +0x010 [V] phase rate between the two samples used
    Unk_NetPhaseSample m_samples[kMaxSnapshots];   // +0x020 [V] newest first
    uint32_t           m_snapshotCount;   // +0x220 [V][N]
};

// ---------------------------------------------------------------------------
// ndlib/net/net-simple-snapshot.cpp (TU 1407, o55-ndnet-2): the last eight received
// (time, frame) pairs of a remote object, newest first.  Vtable 0x14f29c0, no
// destructor slot.  Class name UNRESOLVED; 'GetSnapshotLocator' and 'm_snapshotCount'
// are from the assert in slot +0x18.
// ---------------------------------------------------------------------------
#include "unk/process-handle.h"   // Unk_ProcessHandle

struct Unk_NetSimpleSample {          // 0x70 bytes
    float      field_00;              // +0x00 [V] time stamp
    BoundFrame m_frame;               // +0x10 [V]
};

struct Unk_NetSimpleEvent {           // 0x40 bytes, copied whole (slot +0x08)
    float             field_00;       // +0x00 [V] time stamp
    uint32_t          field_04;
    Unk_ProcessHandle m_hObject;      // +0x08 [V] zeroed by the snapshot constructor (INFERRED handle)
    uint8_t           pad_18[8];
    float             field_20[4];    // +0x20 [V] (copied with unaligned moves: not an __m128)
    uint32_t          field_30;       // +0x30 [V]
    uint8_t           pad_34[0xc];

    Unk_NetSimpleEvent() { m_hObject.m_pRec = 0; m_hObject.m_id = 0; }
};

class Unk_NetSimpleSnapshot {         // 0x5c0 bytes (operator new in nd-net-controller.cpp Init)
public:
    enum { kMaxSnapshots = 8 };

    Unk_NetSimpleSnapshot();                                                // 0xc05250
    virtual void vf_00(const BoundFrame &frame, uint32_t id, float t);      // 0xc05380 add a frame
    virtual void vf_08(uint32_t id, const Unk_NetSimpleEvent &e);           // 0xc05470 add an event
    virtual void vf_10();                                                   // 0xc05550 reset
    virtual bool GetSnapshotLocator(BoundFrame *pOut);                      // 0xc05680 [N]
    virtual void vf_20();                                                   // 0xc058c0 (not reconstructed)
    virtual uint32_t vf_28();                                               // 0xc05eb0 field_08

    uint32_t              field_08;           // +0x008 [V] object id
    uint32_t              pad_0c;
    float                 field_10;           // +0x010 [V] playback time (0: clock - 0.2 s)
    uint8_t               pad_14[0xc];
    Unk_NetSimpleSample   m_samples[kMaxSnapshots];  // +0x020 [V] newest first
    uint32_t              m_snapshotCount;    // +0x3a0 [V][N]
    uint8_t               pad_3a4[0xc];
    Unk_NetSimpleEvent    m_events[kMaxSnapshots];   // +0x3b0 [V] newest first
    uint32_t              m_eventCount;       // +0x5b0 [V]
};

// ---------------------------------------------------------------------------
// ndlib/net/nd-net-controller.cpp (TU 1406, o55-ndnet-2): per-object network
// controller base (vtable 0x14f2970: destructor, deleting destructor, five pure
// virtual slots, one empty slot).  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
class NdGameObject;
struct Unk_Event;

// Result of the controller's slot +0x10 (INFERRED view: only slots +0x18/+0x20 are called).
class Unk_NetCtrlTarget {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual bool vf_18();
    virtual bool vf_20(int32_t a1);          // +0x20 [V] called with 0 (0xc04680)

    Unk_ProcessHandle m_hObject;             // +0x08 [V] {record, id} (0xc04390, 0xc04680)
};

// Spawn info as Init reads it (INFERRED view of Unk_ProcessSpawnInfo slot +0x08 with a
// bool result and default).
class Unk_NetCtrlInfo {
public:
    virtual void vf_00();
    virtual bool vf_08(uint32_t key, const bool *pDef);
};

class Unk_NetController {
public:
    Unk_NetController();                                                    // 0xc03f10
    virtual ~Unk_NetController();                                           // 0xc03f50
    virtual Unk_NetCtrlTarget *vf_10(uint64_t a1) = 0;
    virtual void vf_18() = 0;
    virtual void vf_20(NdGameObject *pObj) = 0;                             // called by 0xc04680
    virtual void vf_28(NdGameObject *pObj) = 0;                             // called by 0xc049f0
    virtual void vf_30() = 0;
    virtual void vf_38();                                                   // 0xc05060 empty

    int32_t Init(NdGameObject *pObj, Unk_NetCtrlInfo *pInfo);               // 0xc03f70 [N]
    void    sub_0c04110(intptr_t delta, uintptr_t lo, uintptr_t hi);       // relocate
    void    sub_0c04150(void *a1, const Unk_Event *pEvent);                 // event handler
    void    sub_0c04300(uint64_t a1, Unk_NetEventPeer *pPeer);
    bool    sub_0c04330(uint64_t a1);
    bool    sub_0c04390(NdGameObject *pObj, const Unk_NetCtrlTarget *pOther);
    void    sub_0c04680(NdGameObject *pObj);
    void    sub_0c04b80(const BoundFrame &frame, uint32_t id, float t);
    void    sub_0c04b90();
    bool    sub_0c04ba0(BoundFrame *pOut);
    void    sub_0c049f0(NdGameObject *pObj);                                // send / apply locator
    bool    sub_0c04fb0(uint64_t a1);

    uint8_t                pad_08[8];
    Locator                field_10;      // +0x10 [V] last sent locator (pos +0x10, rot +0x20)
    Unk_NetSimpleSnapshot *m_pSimple;     // +0x30 [V]
    int32_t                field_38;      // +0x38 [V] frame + 30 at Init
    uint32_t               pad_3c;
    Unk_NetPhaseSnapshot  *m_pPhase;      // +0x40 [V]
    uint32_t               field_48;      // +0x48 [V]
    uint8_t                pad_4c[8];
    int32_t                field_54;      // +0x54 [V] compared > 2
    uint32_t               field_58;      // +0x58 [V] peer id
    int32_t                field_5c;      // +0x5c [V] clock stamp (sub_0a75080 / sub_0a750e0, 0xc04680)
    bool                   field_60 : 1;  // +0x60 bit 0 [V] info key 0xbdb7d9d9
    bool                   field_60_1 : 1;// +0x60 bit 1 [V] phase snapshot present
    bool                   field_60_2 : 1;// +0x60 bit 2 [V] info key 0x9b255f95 (default true)
};

// ---------------------------------------------------------------------------
// ndlib/net/web-api.cpp (TU 1409, o55-ndnet-3): PSN Web API wrapper (contexts, push
// event filters, requests, JSON response handlers).  Class names UNRESOLVED; member
// names m_webApiCtxId, m_webApiUserCtxId, m_pushFilterId, m_pushCallbackId and
// m_serviceFilterId are from the assert/check texts of the sceNpWebApi* calls.
// libSceNpWebApi import names are NID-verified; prototypes INFERRED from the calls in
// TU 1409; struct names are placeholders, not SDK names.
// ---------------------------------------------------------------------------
struct Unk_NpWebApiContentParam {        // 0x20 bytes, zeroed before use [V] 0xc09599
    int64_t     contentLength;           // +0x00 [V]
    const char *pContentType;            // +0x08 [V]
    uint8_t     reserved[0x10];
};
struct Unk_NpPushEventDataType {         // 0x41 bytes: NUL-terminated data type text [V] 0xc08b05
    char val[0x41];
};
struct Unk_NpExtdPushEventFilterParam {  // 0x58 bytes [V] 0xc08b71
    Unk_NpPushEventDataType dataType;    // +0x00
    void                   *pExtdDataKey;// +0x48 (always NULL here)
    size_t                  extdDataKeyNum; // +0x50 (always 0 here)
};
// Push event callbacks: only the first seven arguments are read (pTo / pFrom are compared
// with strcmp, so they begin with the online id text).  Later arguments UNRESOLVED.
typedef void (*Unk_NpWebApiPushEventCallback)(int32_t userCtxId, int32_t callbackId,
                                              const char *pNpServiceName, uint32_t npServiceLabel,
                                              const char *pTo, const char *pFrom,
                                              const Unk_NpPushEventDataType *pDataType);
struct Unk_NpId {   // 0x24 bytes, copied whole [V] 0xc0b0c4; the online id text is at +0x00
    char data[0x24];
};

extern "C" {
int sceNpWebApiInitialize(int libHttpCtxId, size_t poolSize);
int sceNpWebApiTerminate(int libCtxId);
int sceNpWebApiCreateContext(int libCtxId, const void *pOnlineIdHandle);
int sceNpWebApiDeleteContext(int userCtxId);
int sceNpWebApiCreateHandle(int libCtxId);
int sceNpWebApiCreateExtdPushEventFilter(int libCtxId, int handleId, const char *pNpServiceName,
                                         uint32_t npServiceLabel,
                                         const Unk_NpExtdPushEventFilterParam *pFilterParam,
                                         size_t filterParamNum);
int sceNpWebApiDeleteExtdPushEventFilter(int libCtxId, int filterId);
int sceNpWebApiRegisterExtdPushEventCallback(int userCtxId, int filterId,
                                             Unk_NpWebApiPushEventCallback cbFunc, void *pUserArg);
int sceNpWebApiUnregisterExtdPushEventCallback(int userCtxId, int callbackId);
int sceNpWebApiCreateServicePushEventFilter(int libCtxId, int handleId, const char *pNpServiceName,
                                            uint32_t npServiceLabel,
                                            const Unk_NpPushEventDataType *pFilterParam,
                                            size_t filterParamNum);
int sceNpWebApiDeleteServicePushEventFilter(int libCtxId, int filterId);
int sceNpWebApiRegisterServicePushEventCallback(int userCtxId, int filterId,
                                                Unk_NpWebApiPushEventCallback cbFunc,
                                                void *pUserArg);
int sceNpWebApiCreateRequest(int userCtxId, const char *pApiGroup, const char *pPath, int method,
                             const Unk_NpWebApiContentParam *pContentParameter,
                             int64_t *pRequestId);
int sceNpWebApiSendRequest2(int64_t requestId, const void *pData, size_t dataSize,
                            void *pResponseInformation);
int sceNpWebApiReadData(int64_t requestId, void *pData, size_t size);
int sceNpWebApiAbortRequest(int64_t requestId);
int sceNpWebApiDeleteRequest(int64_t requestId);
int sceNpWebApiUtilityParseNpId(const char *pJsonNpId, Unk_NpId *pNpId);
}

// Result check used around every SDK call in ndlib/net (TU 1040, no source path): returns
// its 4th argument; in this build the file / function texts are "" and the line is 0.
// The callers pass ("", 0, "", result, 0, 0, "%s", expression text) [V] 0x09a6e20.
int sub_09a6e20(const char *file, int line, const char *func, int result, int a5, int a6,
                const char *fmt, ...);
int sub_098eec0(void);   // http.cpp (TU 1022): returns the dword at 0x16e62f4; the check text
                         // calls it GetHttpLibCtx() (string-evidence, not recorded as a name)

// Request watchdog of TU 1040 (0x28 bytes, on the stack of web-api.cpp Request): a thread
// that calls m_fn(m_requestId) when m_seconds pass before Stop.
typedef void (*Unk_NpTimeoutFn)(int64_t requestId);
class Unk_NpTimeout {
public:
    Unk_NpTimeout() : m_thread() {}                                             // inline [V] 0xc0956a
    void sub_09a6bc0(Unk_NpTimeoutFn fn, int64_t requestId, float seconds);     // start [V]
    void sub_09a6b50();                                                         // stop + Join [V]

    int64_t         m_requestId;   // +0x00 [V]
    bool            m_done;        // +0x08 [V] set by sub_09a6b50
    float           m_seconds;     // +0x0c [V]
    uint64_t        m_thread[2];   // +0x10 [V] Unk_Thread returned by CreateThread
    Unk_NpTimeoutFn m_fn;          // +0x20 [V]
};

// Response sink passed to Request (vtables 0x14f2b70..0x14f2bf0 in web-api.cpp, two
// slots each, no destructor, no RTTI).  Request calls slot +0x00 before the first read and
// Parse(buf, n) for every chunk, then Parse(buf, 0) at the end.  'Parse' is the function
// text of the assert in the override at 0xc0ac30 [N].
class Unk_WebApiHandler {
public:
    virtual void    vf_00() = 0;                                  // +0x00
    virtual int32_t Parse(const char *pData, int32_t size) = 0;   // +0x08
};

// The friend list / presence cache at g_1a92210 (TU 1410, no source path).
class Unk_1a92210 {
public:
    void sub_0c0c410();                                                       // (np-connection-manager-orbis.cpp)
    void sub_0c0c510();                                                       // refresh (thread)
    void sub_0c0c5d0(const void *pFriend, int32_t a2);                        // (np-connection-manager-orbis.cpp)
    void sub_0c0c740(const void *pFriend, const void *pGameData, int32_t status);
    void sub_0c0cc20(const char *pOnlineId, int32_t a2);
};
extern Unk_1a92210 g_1a92210;

// Two counters at g_16f7960 (TUs 388 / 409 read them).
struct Unk_16f7960 {
    int32_t field_00;   // +0x00 [V] number of unused invitations (0xc0a910)
    int32_t field_04;   // +0x04 [V] incremented on an "np:service:invitation" push
};
extern Unk_16f7960 g_16f7960;

struct Unk_WebApiSessionId {          // 0x30 bytes, copied whole [V] 0xc0a52b
    char data[0x30];
};
// 0x38-byte session record: sent base64-encoded as changeable session data and decoded back
// by the 'Parse' override ('len == sizeof(m_invitation)').  Only +0x08 is read as a field.
struct Unk_WebApiInvitation {
    uint8_t pad_00[8];
    int64_t field_08;                 // +0x08 [V] compared with Unk_WebApi::field_80
    uint8_t pad_10[0x28];
};
struct Unk_WebApiInvitationRef {      // 0x40 bytes, copied whole [V] 0xc0a770
    char data[0x40];                  // invitation id text; data[0] != 0: one is pending
};

// The Web API object, g_1a92110 (.bss; used by about 15 TUs).  Size >= 0xf1.
class Unk_WebApi {
public:
    Unk_WebApi();                                                             // 0xc089a0
    void    sub_0c08a10();                                                    // init
    void    sub_0c08f20();                                                    // recreate user context
    void    sub_0c090c0();                                                    // service push filter
    void    sub_0c09370();                                                    // delete service filter
    void    sub_0c093c0();                                                    // terminate
    int32_t sub_0c09520(const char *pApiGroup, const char *pPath, const char *pBody,
                        int32_t method, Unk_WebApiHandler *pHandler, int32_t contentType,
                        int32_t bodySize);                                    // request
    int32_t sub_0c09880(int64_t requestId, Unk_WebApiHandler *pHandler, int32_t *pTotal);  // inline
                                                                              // (`this` unused)
    void    sub_0c09990(const char *pGameStatus);
    int32_t sub_0c09a40(const void *pGameData, int32_t size);
    void    sub_0c09b00();
    int32_t sub_0c09b80(const char *pOnlineId, int32_t *pStatus, const char *pTitleName,
                        void *pGameData, uint32_t gameDataSize, int32_t *pGameDataLen);
    int32_t sub_0c09cb0(const char *pOnlineId, const char *pTitleName);
    void    CreateNpSession(const Unk_WebApiInvitation *pSession);                        // [N] 0xc09dd0
    void    sub_0c0a350(const char *pSessionId, const Unk_WebApiInvitation *pData);
    void    sub_0c0a400(char *pSessionId);
    void    sub_0c0a4a0(const Unk_WebApiSessionId *pSessionId);
    void    sub_0c0a560(const char *pSessionId, const char *pTo, const char *pMessage);
    void    sub_0c0a6b0(const char *pSessionId);
    void    sub_0c0a750(const Unk_WebApiInvitationRef *pInvitation,
                        const Unk_WebApiSessionId *pSessionId);
    bool    sub_0c0a7b0() const;
    bool    sub_0c0a7c0(Unk_WebApiInvitation *pOut);
    void    sub_0c0a900();
    void    sub_0c0a910();
    void    sub_0c0a9b0(int32_t count, const Unk_NpId *pIds, const char *pDescription);
    void    sub_0c0ab00(const char *pServiceLabel, int32_t count, const char *const *ppIds);

    bool                    m_initialized;       // +0x00 [V]
    int32_t                 m_webApiCtxId;       // +0x04 [N]
    int32_t                 m_webApiUserCtxId;   // +0x08 [N]
    uint8_t                 pad_0c[4];
    int32_t                 m_pushFilterId;      // +0x10 [N]
    int32_t                 m_serviceFilterId;   // +0x14 [N]
    int32_t                 m_pushCallbackId;    // +0x18 [N]
    Unk_WebApiSessionId     field_1c;            // +0x1c [V] session of the pending invitation
    Unk_WebApiSessionId     field_4c;            // +0x4c [V] joined / created session id
    uint8_t                 pad_7c[4];
    int64_t                 field_80;            // +0x80 [V] -1 after init; compared with the
                                                 //       session record's +0x08 (CreateNpSession)
    uint8_t                 pad_88[8];
    alignas(16) uint64_t    m_mutex[4];          // +0x90 [V] Unk_Mutex (corelib mutex-ps4.h)
    Unk_WebApiInvitationRef field_b0;            // +0xb0 [V] pending invitation
    bool                    field_f0;            // +0xf0 [V] friend list fetched
};
extern Unk_WebApi g_1a92110;

// Used by web-api.cpp, defined elsewhere.
class Unk_1520b80 {   // .data object of TU 1024 (no source path)
public:
    void sub_0995f60(const char *pName, bool flag, const char *pLabel, const char *pPrice,
                     const char *pImageUrl);
};
extern Unk_1520b80 g_1520b80;
// TU 444 (no source path): base64 encode / decode (decode stops at '=', skips CR/LF, a size of
// 0 means unbounded).  INFERRED roles from the code; both return the output length.
int sub_04181f0(char *pDst, const void *pSrc, size_t size);    // encode
int sub_0417200(void *pDst, const char *pSrc, size_t size);    // decode
extern "C" {
// libc imports (C11 Annex K); proposal: move to compat/string.h.
int strcpy_s(char *dst, size_t size, const char *src);
int strcat_s(char *dst, size_t size, const char *src);
}
struct Unk_Semaphore;            // corelib/system/platform/semaphore-ps4.h
extern Unk_Semaphore g_16e62d0;  // .bss of http.cpp (TU 1022): web-api.cpp Request holds it
                                 // (Wait / Post) around every request [V] 0xc09570

// ---------------------------------------------------------------------------
// ndlib/net/np-connection-manager-orbis.cpp (TU 1039, o55-ndnet-3): NP signaling
// connection manager.  The manager and connection classes are file-local; below are
// the SDK imports and the interfaces of unreconstructed TUs it uses.
// ---------------------------------------------------------------------------
void sub_0c82ff0(Unk_NetAddress *addr, int a, int b, int c, int d, uint16_t port); // 0x0c82ff0 endpoint a.b.c.d:port (socket-ps4.cpp)

// libSceNpSignaling / libSceNet (import NIDs).  Layouts: only what TU 1039 touches.
union Unk_NpSignalingConnectionInfo {     // 0x24 bytes (zeroed as 0x20 + 4 [V] 0x9a477e)
    int32_t  rtt;                         // code 1
    int32_t  bandwidth;                   // code 2
    Unk_NpId npId;                        // code 3
    struct {
        uint32_t addr;                    // +0x00 network order
        uint16_t port;                    // +0x04 network order
    } address;
    int32_t  packetLoss;
};
struct Unk_NpSignalingNetInfo {           // 0x18 bytes; size written first [V] 0x9a4662
    size_t   size;
    uint32_t localAddr;                   // +0x08
    uint32_t mappedAddr;                  // +0x0c
    int32_t  natStatus;                   // +0x10
};
typedef void (*Unk_NpSignalingHandler)(uint32_t ctxId, uint32_t subjectId, int32_t event,
                                       int32_t errorCode, void *arg);
extern "C" {
int32_t sceNpSignalingInitialize(size_t poolSize, int32_t threadPriority, int32_t cpuAffinityMask,
                                 size_t threadStackSize);
int32_t sceNpSignalingTerminate(void);
int32_t sceNpSignalingCreateContext(const Unk_NpId *npId, Unk_NpSignalingHandler handler, void *arg,
                                    uint32_t *ctxId);
int32_t sceNpSignalingDeleteContext(uint32_t ctxId);
int32_t sceNpSignalingActivateConnection(uint32_t ctxId, const Unk_NpId *npId, int32_t *connId);
int32_t sceNpSignalingTerminateConnection(uint32_t ctxId, int32_t connId);
int32_t sceNpSignalingGetConnectionStatus(uint32_t ctxId, int32_t connId, int32_t *connStatus,
                                          uint32_t *peerAddr, uint16_t *peerPort);
int32_t sceNpSignalingGetConnectionInfo(uint32_t ctxId, int32_t connId, int32_t code,
                                        Unk_NpSignalingConnectionInfo *info);
int32_t sceNpSignalingGetConnectionFromNpId(uint32_t ctxId, const Unk_NpId *npId, int32_t *connId);
int32_t sceNpSignalingGetPeerNetInfoResult(uint32_t ctxId, uint32_t reqId, Unk_NpSignalingNetInfo *info);
const char *sceNetInetNtop(int32_t af, const void *src, char *dst, uint32_t size);
}

// TU 1038 (no source path): 0x58-byte member of each signaling connection (+0x200).
// Name and role UNRESOLVED.  The constructor is inline (np-connection-manager-orbis.cpp
// static initialiser 0x9a6785: +0x18..+0x33 zero, the 8 bytes at +0x50 all ones).
struct Unk_9a3a00 {
    Unk_9a3a00()   // INFERRED form: one 0x1c-byte clear and one 8-byte all-ones store [V]
    {
        __builtin_memset(field_18, 0, sizeof(field_18));
        __builtin_memset(&field_50, 0xff, 8);
    }
    int32_t sub_09a3a00(int32_t index);   // 0x9a3a00 (called with the connection index)
    void    sub_09a3b30();                // 0x9a3b30 (connection reset)
    void    sub_09a3b90(int32_t a1);      // 0x9a3b90 (connection reset, a1 = 1)
    void    sub_09a3c30();                // 0x9a3c30 (manager shutdown)

    uint8_t pad_00[0x18];
    int32_t field_18[7];                  // +0x18 [V] zeroed (INFERRED split)
    uint8_t pad_34[0x1c];
    int32_t field_50;                     // +0x50 [V] -1
    int32_t field_54;                     // +0x54 [V] -1 (0x9a3c39 compares it with -1)
};

// TU 1041 (no source path): 0x50-byte datagram endpoint at manager +0x6280 (INFERRED size:
// the next .bss object is at manager + 0x62d0).  Role from use: broadcast HELLO messages.
class Unk_9a7fb0 {
public:
    Unk_9a7fb0();                                                       // 0x9a7fb0
    int32_t sub_09a8740(int32_t port, int32_t a2, int32_t a3);          // 0x9a8740 open (port, 1, 0)
    void    sub_09a82f0();                                              // 0x9a82f0 close
    int32_t sub_09a88e0(const void *buf, uint32_t len, const Unk_NetAddress *to);   // 0x9a88e0 send
    int32_t sub_09a88f0(void *buf, uint32_t len, Unk_NetAddress *from);             // 0x9a88f0 receive
    // Stream use by np-connection-manager-otg.cpp (TU 1408, o55-ndnet-4):
    int32_t sub_09a8340();                                              // 0x9a8340 Select(0, 5) & 5: readable
    int32_t sub_09a8460(const char *host, uint16_t port, int32_t a3, int32_t a4);   // 0x9a8460 connect (host, port, 1, 1)
    int32_t sub_09a8640(const void *buf, int32_t len, bool a3);         // 0x9a8640 send (a3 false)
    int32_t sub_09a8680(void *buf, int32_t len, int32_t a3);            // 0x9a8680 receive (a3 0)

    // 0x48 bytes [V]: the OTG manager (TU 1408) holds two of these at +0x6fb0 and +0x6ff8,
    // followed by a pointer at +0x7040 (o55-ndnet-4; was 0x50, INFERRED, before).
    uint8_t data[0x48];
};

extern bool g_151f82c;   // .data; when set, ActivateConnection is deferred (np-connection-manager-orbis.cpp)

// Object behind g_1524870 (lea+load: extern).  Manager slot +0xa0 forwards to its slot +0x68.
// Class and slot roles UNRESOLVED.
class Unk_1524870 {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60();
    virtual void vf_68();                 // +0x68 (return type UNRESOLVED: tail call)
};
extern Unk_1524870 *g_1524870;

// ---------------------------------------------------------------------------
// ndlib/net/np-connection-manager-otg.cpp (TU 1408, o55-ndnet-4): connection manager over
// the exchange library of TU 1614 (no source path; beyond the game TUs, declared only).
// The manager and connection classes are file-local.
// ---------------------------------------------------------------------------
class Unk_OtgConnectionManager;
struct Unk_OtgServerConfig;                     // 'pServerConfig' [N]; layout file-local in TU 1408
Unk_OtgConnectionManager *GetOtgConnectionManager(const Unk_OtgServerConfig *pServerConfig); // 0xc06140 [N]

// Peer statistics handed to the exchange's statistics callback (params +0x78).
struct Unk_1a8b050_Stats {
    uint8_t  pad_00[8];
    uint64_t field_08;                 // +0x08 [V] peer id (StringToStringId of the online id)
    uint8_t  pad_10[0x44];
    int32_t  field_54;                 // +0x54 [V] (x2000 into the connection)
    int32_t  field_58;                 // +0x58 [V]
};
// 0x28-byte peer record returned by sub_0cfc070 (copied whole [V] 0xc067c1).
struct Unk_1a8b050_PeerInfo {
    uint64_t data[5];
};
typedef void    (*Unk_1a8b050_EventCb)(int32_t connId, int32_t errorCode, void *user);
typedef int32_t (*Unk_1a8b050_SendCb)(uint64_t id, const void *data, uint32_t len, void *user);
typedef void    (*Unk_1a8b050_StatsCb)(const Unk_1a8b050_Stats *stats, void *user);

// TU 1047 (no source path): 0x28-byte object at OTG manager +0x6740 (INFERRED size).
struct Unk_9ac3a0 {
    void sub_09ac3a0();                // 0x9ac3a0 init
    uint8_t data[0x28];
};

// Start-up parameters of the exchange (built on the stack by 0xc07510).  Offsets [V]; all
// roles INFERRED except where the value says it (server host / port globals of TU 1408).
struct Unk_1a8b050_Params {
    uint64_t    field_00;              // +0x00 local id (StringToStringId of the online id)
    uint8_t     pad_08[0x18];
    const char *field_20;              // +0x20 stun host (g_1a920b0)
    uint16_t    field_28;              // +0x28 stun port
    uint8_t     pad_2a[6];
    uint64_t    field_30;              // +0x30
    uint32_t    field_38;              // +0x38
    uint32_t    pad_3c;
    const char *field_40;              // +0x40 third host or NULL
    uint16_t    field_48;              // +0x48 port (default 0xd96)
    uint8_t     field_4a;              // +0x4a
    uint8_t     field_4b;              // +0x4b
    uint8_t     field_4c;              // +0x4c
    uint8_t     pad_4d[3];
    uint64_t    field_50;              // +0x50
    uint16_t    field_58;              // +0x58 local port
    uint16_t    field_5a;              // +0x5a (0x7fff)
    uint32_t    field_5c;              // +0x5c (0x10, then 0x40)
    void       *field_60;              // +0x60 (NULL)
    Unk_1a8b050_EventCb field_68;      // +0x68 connection event
    Unk_1a8b050_SendCb  field_70;      // +0x70 send data
    Unk_1a8b050_StatsCb field_78;      // +0x78 statistics
    void       *field_80;              // +0x80 user pointer of the callbacks
    uint32_t    field_88;              // +0x88 (15000, then 10000)
    uint32_t    field_8c;              // +0x8c (30000, then 60000)
    uint8_t     field_90;              // +0x90
    uint8_t     pad_91[7];
    Unk_9ac3a0 *field_98;              // +0x98
    uint32_t    field_a0;              // +0xa0 (500)
    uint32_t    field_a4;              // +0xa4 (12)
    uint32_t    field_a8;              // +0xa8 (24)
};

// Object g_1a8b050 (16 bytes, defined and constructed in TU 1408; methods in TU 1614: each
// forwards to an implementation object through the first word).  Roles from TU 1408's use.
class Unk_1a8b050 {
public:
    Unk_1a8b050(void *(*pAlloc)(size_t), void (*pFree)(void *));   // 0xcfbe70
    ~Unk_1a8b050();                                                // 0xcfbe90 (registered with atexit)
    void    sub_0cfbed0();                                         // 0xcfbed0 shut down
    int32_t sub_0cfbf10(const Unk_1a8b050_Params *params);         // 0xcfbf10 start
    int32_t sub_0cfbfc0(uint32_t peerId, int32_t *pConnId);        // 0xcfbfc0 open connection
    int32_t sub_0cfbff0(int32_t connId);                           // 0xcfbff0 close connection
    int32_t sub_0cfc010(int32_t connId, uint32_t *pIp, uint16_t *pPort);   // 0xcfc010 address; 7 = pending
    int32_t sub_0cfc040(int32_t connId, uint32_t *pIp, uint16_t *pPort);   // 0xcfc040 second address
    int32_t sub_0cfc070(int32_t connId, Unk_1a8b050_PeerInfo **ppInfo);    // 0xcfc070
    int32_t sub_0cfc0a0();                                         // 0xcfc0a0 update
    int32_t sub_0cfc0c0(uint64_t id, const void *data, uint32_t len);       // 0xcfc0c0 received data

    void    *m_pImpl;                                              // +0x00 [V]
    uint64_t pad_08;
};

// TU 1043 (no source path): object whose pointer the OTG manager keeps at +0x7040.
class Unk_9a9a50 {
public:
    int32_t sub_09a9a50(const Unk_NetAddress *addr);               // 0x9a9a50 (creates a socket)
};

int32_t sub_0ce1130();                 // 0xce1130 (TU 1593, beyond the game TUs; no arguments)
extern "C" {
uint64_t sceNetHtonll(uint64_t host64);   // libSceNet import (np-connection-manager-otg.cpp)
uint64_t sceNetNtohll(uint64_t net64);    // libSceNet import (np-connection-manager-otg.cpp)
}
