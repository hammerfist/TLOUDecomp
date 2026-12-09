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
    virtual void vf_80(); virtual void vf_88(); virtual void vf_90(); virtual void vf_98();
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
