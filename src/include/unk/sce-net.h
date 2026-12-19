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
int  CreateSocket(Unk_SocketData *sock, int type);     // 0x0c83d00
int  ResolveAddressByName(Unk_NetAddress *out, const char *host, int port);   // 0x0c83e80 (port: full dword loaded by sub_09af9b0)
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
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual void vf_18(const struct Unk_NpId *pNpId, uint32_t a, uint32_t b);   // +0x18 (net-session-manager-lan.cpp
                                                        //  0x99b822: NP id, u32, 0xcfb; result unused; o55-ndnet-6)
    virtual int32_t vf_20(const struct Unk_NpId *pNpId);   // +0x20 connection index for an NP id
                                                           //  (net-session.cpp 0x9a06cb; o55-ndnet-7)
    virtual void vf_28(); virtual uint32_t vf_30(int32_t index); // [V 0x40d7ff]
    virtual void vf_38(int32_t connIndex);                 // +0x38 release a connection index
                                                           //  (net-session.cpp 0x9a0b4b; o55-ndnet-7)
    virtual class Unk_NpConnIface *vf_40(int32_t index);   // +0x40 connection by index (TU 1038
                                                           //  0x9a37c0, index 0..31; o55-ndnet-5)
    virtual class Unk_NpConnIface *vf_48(int32_t connIndex);  // +0x48 connection of a member's index,
                                                           //  or NULL (net-session.cpp 0x9a147e; o55-ndnet-7)
    virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual int32_t vf_70(int32_t index); virtual void vf_78();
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
int32_t sub_09a6dd0(void);   // TU 1040: the dword at g_1524850 + 8 (user id passed to sceVoiceCreatePort; o55-ndnet-5)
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
    alignas(16) uint64_t m_thread[2];   // +0x10 [V] Unk_Thread (alignas(16)) returned by CreateThread;
                                        // object size 0x30 [V] stack layout of 0x9a7650 (o55-ndnet-5)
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
    int sub_0c0da50(); // [V 0x3611a0] count entries with nonzero status
    void sub_0c0cc20(const char *pOnlineId, int32_t a2);
    void sub_0c0d650(const struct Unk_1a92210Status *pStatus);   // 0xc0d650 post when changed (opus-night)
};
extern Unk_1a92210 g_1a92210;

// 0x60-byte status block handed to Unk_1a92210::sub_0c0d650 (compared with memcmp against the copy
// at +0x60, then posted by a thread).  Built by TU 414 (0x3c8da0); roles of the fields INFERRED
// from their sources.  Appended by opus-night.
struct Unk_1a92210Status {
    uint32_t m_version;      // +0x00 [V 0x3c8ddf] GetVersion(g_15dee08, 0, 0)
    uint8_t  m_mode;         // +0x04 [V 0x3c8ed7] 2 in a net game, else 1 / 0 (sub_0418450)
    uint8_t  m_members;      // +0x05 [V 0x3c8dfa] g_151c030 member count
    uint8_t  m_trackers;     // +0x06 [V 0x3c8ee1] number of player trackers (net game)
    uint8_t  m_07;           // +0x07 [V 0x3c8de8] g_151c030 byte +0x1a9c
    uint8_t  m_08;           // +0x08 [V 0x3c8e15] g_15dee08 byte +0x4a8
    uint8_t  pad_09[3];
    int32_t  m_0c;           // +0x0c [V] 0, net game: g_15c3b60 +0x23fc
    int32_t  m_10;           // +0x10 [V] 0, net game: g_15c3b60 +0x2648
    int32_t  m_14;           // +0x14 [V] -1, net game: g_15d5d40 int16 +0x5740
    int32_t  m_18;           // +0x18 [V] -1, net game: sub_03f8dc0(g_15d5d40)
    uint32_t pad_1c;
    uint64_t m_20;           // +0x20 [V 0x3c8e24] 0
    uint64_t m_sessionId;    // +0x28 [V 0x3c8df0] g_151c030 +0x18
    uint32_t m_30;           // +0x30 [V 0x3c8e39] sub_03e3430(g_15d1a00, 0)
    uint32_t m_34;           // +0x34 [V 0x3c8e3d] 0
    uint32_t m_38[5];        // +0x38 [V 0x3c8e56..] +0x314..+0x324 of sub_03a6f50(g_15c1f80)
    uint32_t m_4c;           // +0x4c zero
    uint32_t m_50;           // +0x50 zero
    uint32_t m_54;           // +0x54 [V 0x3c8ebb] +0x32c of sub_03a6f50(g_15c1f80)
    uint64_t m_58;           // +0x58 [V 0x3c8ecd] g_16e45e0.m_myId
};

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
    Unk_NpId field_10;                // +0x10 [V] host NP id, written by net-session.cpp 0x9a1f4a
                                      //       (o55-ndnet-7; was padding)
    uint8_t pad_34[4];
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
void sub_0c82ff0(Unk_NetAddress *addr, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port); // 0x0c82ff0 endpoint a.b.c.d:port (socket-ps4.cpp)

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

// TU 1038 (no source path; o55-ndnet-5): voice chat over libSceVoice ('NpVoice' in the
// texts of 0x9a3a00 / 0x9a3b30).  0x58-byte member of each signaling connection (+0x200).
// Name UNRESOLVED.  The constructor is inline (np-connection-manager-orbis.cpp
// static initialiser 0x9a6785: +0x18..+0x33 zero, the 8 bytes at +0x50 all ones).
// +0x20..+0x30 is a byte ring buffer (data, capacity, read and write counters; the
// position is counter % capacity) [V] 0x9a3830, 0x9a3ea1.
struct Unk_9a3a00 {
    Unk_9a3a00()   // INFERRED form: one 0x1c-byte clear and one 8-byte all-ones store [V]
    {
        __builtin_memset(&field_18, 0, 0x1c);
        __builtin_memset(&field_50, 0xff, 8);
    }
    int32_t sub_09a3a00(int32_t index);   // 0x9a3a00 init (called with the connection index)
    int32_t sub_09a3b30();                // 0x9a3b30 reset (unmute, empty the ring), 0
    void    sub_09a3b90(bool mute);       // 0x9a3b90 set field_4c (connection reset passes 1)
    void    sub_09a3bb0(bool mute);       // 0x9a3bb0 set field_4d
    bool    sub_09a3bd0();                // 0x9a3bd0 sceVoiceGetMuteFlag
    bool    sub_09a3bf0();                // 0x9a3bf0 field_4d
    void    sub_09a3c00(float volume);    // 0x9a3c00
    float   sub_09a3c10();                // 0x9a3c10 sceVoiceGetVolume
    int32_t sub_09a3c30();                // 0x9a3c30 shutdown (delete ports, free buffer), 0
    void    sub_09a3cd0(struct Unk_BitStream *bs);   // 0x9a3cd0 receive voice data
    bool    sub_09a3e20();                // 0x9a3e20 ring not empty
    void    sub_09a3e30(struct Unk_BitStream *bs);   // 0x9a3e30 send voice data

    float    field_00;    // +0x00 [V] volume (1.0 at init, sub_09a3c00); 0 sends no data
    int32_t  field_04;    // +0x04 [V] connection index
    uint8_t  pad_08[4];
    float    field_0c;    // +0x0c [V] time of the last receive (clock frame / 300)
    float    field_10;    // +0x10 [V] talk timer: 10 on receive, -1 per update while > 0
    uint8_t  pad_14[4];
    uint8_t *field_18;    // +0x18 [V] buffer (0x300 bytes, context 0x14, align 0x80)
    uint8_t *field_20;    // +0x20 [V] ring data (= field_18)
    uint32_t field_28;    // +0x28 [V] ring capacity (0x300)
    uint32_t field_2c;    // +0x2c [V] ring read counter
    uint32_t field_30;    // +0x30 [V] ring write counter
    uint8_t  pad_34[0x18];
    bool     field_4c;    // +0x4c [V] mute flag (sub_09a3b90)
    bool     field_4d;    // +0x4d [V] mute flag (sub_09a3bb0)
    uint8_t  pad_4e[2];
    int32_t  field_50;    // +0x50 [V] port, -1; only deleted (0x9a3c62)
    int32_t  field_54;    // +0x54 [V] voice in-port, -1 (0x9a3c39 compares it with -1)
};

// Connection object returned by slot +0x40 of the object behind g_1524840 (the signaling
// connection of np-connection-manager-orbis.cpp has this slot layout).  Only the slots TU
// 1038 calls are typed.
class Unk_NpConnIface {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual bool vf_18();                          // +0x18 in use
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30();
    virtual bool vf_38();                          // +0x38 bool (net-session.cpp 0x9a148c; o55-ndnet-7)
    virtual void vf_40();
    virtual struct Unk_NpId *vf_48();              // +0x48 peer NP id (printed with %s)
    virtual void vf_50();
    virtual Unk_NetEventConnection *vf_58();       // +0x58 event connection: net-session.cpp calls
                                                   //  sub_0998090 on it (0x9a152f; o55-ndnet-7)
    virtual Unk_9a3a00 *vf_60();                   // +0x60 voice member
};

// TU 1038 free functions (global voice state; 0x16f1320 is the initialised flag).
int32_t sub_09a3180(bool loopback);   // 0x9a3180 init (threadNetInit)
void    sub_09a3450(float volume);    // 0x9a3450 set the headset port volume
bool    sub_09a3470();                // 0x9a3470 initialised
float   sub_09a3480();                // 0x9a3480 headset port volume
int32_t sub_09a34c0();                // 0x9a34c0 microphone port (0 when not initialised)
bool    sub_09a34e0();                // 0x9a34e0 g_16f1310 when initialised
void    sub_09a3500();                // 0x9a3500 shut down
float   sub_09a3660();                // 0x9a3660 0
float   sub_09a3670();                // 0x9a3670 0
void    sub_09a3680();                // 0x9a3680 empty
bool    sub_09a3690();                // 0x9a3690 update: microphone -> connections, loopback
void    sub_09a39d0();                // 0x9a39d0 empty
void    sub_09a39e0(bool mute);       // 0x9a39e0 sceVoiceSetMuteFlagAll when initialised

extern int32_t  g_1524828;   // .data, -1: microphone port (lea access)
extern bool     g_16f1310;   // .bss: loopback out-port state == 3 (lea access)
extern uint8_t *g_16f1318;   // .bss: 0x40000-byte voice library memory (lea access)
extern bool     g_16f1321;   // .bss: verbose voice logging (lea access; never written here)

// libSceVoice imports (nid-hash names); parameter blocks are placeholders sized from the
// callers' stack use in TU 1038.
struct Unk_VoiceInitParam {      // 0x10 bytes
    int32_t  field_00;           // 0x20000000
    uint32_t pad_04;
    uint64_t field_08;           // 0
};
// 0x18 bytes used; 32-byte aligned on every stack that holds one (0x9a3189, 0x9a3a09: the only
// locals there; INFERRED attribute).
struct __attribute__((aligned(32))) Unk_VoicePortParam {
    int32_t  type;               // +0x00 0 microphone, 2 / 4 loopback, 5 headset
    uint16_t field_04;           // +0x04
    uint16_t field_06;           // +0x06
    float    volume;             // +0x08
    uint32_t field_0c;           // +0x0c user id (0, 5) or 0x122a
    uint32_t field_10;           // +0x10
    uint32_t field_14;           // +0x14
};
struct Unk_VoiceStartParam {     // 0x20 bytes, zeroed
    void    *field_00;           // +0x00 memory (g_16f1318)
    uint32_t field_08;           // +0x08 size 0x40000
    uint8_t  pad_0c[0x14];
};
struct Unk_VoicePortInfo {       // 0x20 bytes
    int32_t  field_00;
    int32_t  state;              // +0x04 3 tested
    uint8_t  pad_08[8];
    uint32_t byteCount;          // +0x10 bytes available
    uint8_t  pad_14[0xc];
};
extern "C" {
int32_t sceVoiceInit(Unk_VoiceInitParam *param, uint32_t version);
int32_t sceVoiceEnd(void);
int32_t sceVoiceStart(Unk_VoiceStartParam *param);
int32_t sceVoiceStop(void);
int32_t sceVoiceCreatePort(int32_t *portId, const Unk_VoicePortParam *param);
int32_t sceVoiceDeletePort(int32_t portId);
int32_t sceVoiceConnectIPortToOPort(int32_t ips, int32_t ops);
int32_t sceVoiceGetPortInfo(int32_t portId, Unk_VoicePortInfo *info);
int32_t sceVoiceReadFromOPort(int32_t ops, void *data, uint32_t *size);
int32_t sceVoiceWriteToIPort(int32_t ips, const void *data, uint32_t *size, int16_t frameGaps);
int32_t sceVoiceSetVolume(int32_t portId, float volume);
int32_t sceVoiceGetVolume(int32_t portId, float *volume);
int32_t sceVoiceSetMuteFlag(int32_t portId, bool muted);
int32_t sceVoiceGetMuteFlag(int32_t portId, bool *muted);
int32_t sceVoiceSetMuteFlagAll(bool muted);
}

// TU 1041 (no source path, o55-ndnet-5): socket endpoint used as a UDP datagram socket
// (manager +0x6280 in np-connection-manager-orbis.cpp: HELLO broadcasts) and as a TCP
// stream (np-connection-manager-otg.cpp +0x6ff8).  The TU also has a listener (0x9a8140),
// an accept (0x9a8360) and a framed, keyed stream protocol (0x9a8900..0x9a8fb0) whose
// record is a 0x14-byte header {0x33, pad, big-endian length, 16-byte digest} followed by
// the payload padded to 4 bytes, transformed by TU 1049 and keyed by TU 1048.
// Class name UNRESOLVED.

// 16-byte socket slot: TU 1041 copies it whole with one 16-byte move [V] 0x9a8007,
// 0x9a8415 (Unk_SocketData itself is declared with 12 bytes).
struct Unk_9a7fb0Socket {
    Unk_SocketData data;     // +0x00
    uint32_t       pad_0c;
};

// Buffer of 0x800 bytes from sub_098ee10, allocated on first use.  Both are cleared with
// one 32-byte store [V] 0x9a7fcb.
struct Unk_9a7fb0Buffer {
    uint32_t capacity;   // +0x00 [V] 0x800
    uint32_t size;       // +0x04 [V] bytes held
    uint8_t *data;       // +0x08 [V]
};

class Unk_9a7fb0 {
public:
    Unk_9a7fb0();                                                       // 0x9a7fb0
    Unk_9a7fb0(const Unk_9a7fb0Socket &sock, const Unk_NetAddress &addr);   // 0x9a7fe0
    bool    sub_09a80a0() const;                                        // 0x9a80a0 socket valid
    int32_t sub_09a80b0();                                              // 0x9a80b0 loopback/any -> own IP
    int32_t sub_09a8140(int32_t port);                                  // 0x9a8140 TCP listen
    int32_t sub_09a82f0();                                              // 0x9a82f0 close (returns 0)
    int32_t sub_09a8340();                                              // 0x9a8340 Select(0, 5) & 5: readable
    int32_t sub_09a8360(Unk_9a7fb0Socket *client, Unk_NetAddress *peer);   // 0x9a8360 accept
    int32_t sub_09a8460(const char *host, uint16_t port, bool a3, bool a4); // 0x9a8460 connect (host, port, 1, 1)
    int32_t sub_09a8640(const void *buf, uint32_t len, bool a3);        // 0x9a8640 send (a3 false)
    int32_t sub_09a8680(void *buf, uint32_t len, bool a3);              // 0x9a8680 receive (a3 0)
    int32_t sub_09a8740(int32_t port, bool a2, int32_t a3);             // 0x9a8740 UDP open (port, 1, 0)
    int32_t sub_09a88e0(const void *buf, uint32_t len, const Unk_NetAddress *to);   // 0x9a88e0 send
    int32_t sub_09a88f0(void *buf, uint32_t len, Unk_NetAddress *from);             // 0x9a88f0 receive
    int32_t sub_09a8900(const char *host, uint16_t port, const char *name);         // 0x9a8900 framed connect
    int32_t sub_09a8a80();                                              // 0x9a8a80 pump receive / send buffers
    int32_t sub_09a8c60(const void *data, int32_t len);                 // 0x9a8c60 queue a record
    int32_t sub_09a8d80(void *out);                                     // 0x9a8d80 take a record
    int32_t sub_09a8f60(const void *data, int32_t len);                 // 0x9a8f60 send a record (blocking)
    int32_t sub_09a8fb0(void *out);                                     // 0x9a8fb0 receive a record (blocking)

    // 0x48 bytes [V]: the OTG manager (TU 1408) holds two of these at +0x6fb0 and +0x6ff8,
    // followed by a pointer at +0x7040 (o55-ndnet-4).
    Unk_9a7fb0Socket m_sock;      // +0x00 [V] passed as the socket of every socket-ps4.cpp call
    Unk_NetAddress   m_addr;      // +0x10 [V] bound / connected address
    uint32_t         field_20;    // +0x20 [V] receive key sequence (rand() at 0x9a8957, ++ per record)
    uint32_t         field_24;    // +0x24 [V] send key sequence (from the 0x22 reply, ++ per record)
    Unk_9a7fb0Buffer field_28;    // +0x28 [V] receive buffer
    Unk_9a7fb0Buffer field_38;    // +0x38 [V] send buffer
};

// TUs 1048 / 1049 (no source path; ndlib, not reconstructed): 16-byte keyed state used by
// TU 1041.  Roles from use in TU 1041 only.
void sub_09ac940(const uint32_t *key, uint32_t seq, uint32_t *state);  // TU 1048: state = key, mix seq
void sub_09ac890(const uint32_t *state, void *digest);                  // TU 1048: 16-byte digest
void sub_09acbb0(uint32_t *state, void *buf, int32_t len);             // TU 1049: transform (send)
void sub_09acce0(uint32_t *state, void *buf, int32_t len);             // TU 1049: transform (receive)
void sub_09ace20(uint32_t *state, const void *buf, int32_t len);       // TU 1049: absorb

// http.cpp (TU 1022) buffer allocator / free used by TU 1041 (0x800-byte buffers).
void *sub_098ee10(size_t size);   // 0x98ee10
void  sub_098ee60(void *p);       // 0x98ee60

// socket-ps4.cpp (TU 1520) functions used by TU 1041 (definitions in
// src/shared/corelib/system/platform/socket-ps4.cpp; appended by o55-ndnet-5).
int SetSocketOption(Unk_SocketData *sock, uint32_t option, int value);                     // 0x0c830a0
int sub_0c833a0(void);                                                                     // 0x0c833a0 last error
int sub_0c83560(Unk_SocketData *sock, const Unk_NetAddress *addr);                         // 0x0c83560 connect
int sub_0c83620(Unk_SocketData *sock, int how);                                            // 0x0c83620 shutdown
int sub_0c83760(Unk_SocketData *sock, const void *buf, size_t len, const Unk_NetAddress *to); // 0x0c83760 send to
int ReceiveFrom(Unk_SocketData *sock, void *buf, size_t len, Unk_NetAddress *from);        // 0x0c83800

// libSceNetCtl / libScePosix imports used by TU 1041.  0x100 bytes on the stack of every
// caller (INFERRED size); only the IP address text (code 14) is read.
union Unk_NetCtlInfo {
    char    ip_address[16];
    uint8_t raw[0x100];
};
extern "C" {
int sceNetCtlGetInfo(int code, Unk_NetCtlInfo *info);
int inet_pton(int af, const char *src, void *dst);
}

extern bool g_151f82c;   // .data; when set, ActivateConnection is deferred (np-connection-manager-orbis.cpp)

// Object behind g_1524870 (lea+load: extern).  Manager slot +0xa0 forwards to its slot +0x68.
// Class and slot roles UNRESOLVED.
class Unk_1524870 {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual bool vf_38(); // [V] AL tested at 0x40efac path
    virtual void vf_40(); virtual void vf_48(); virtual int vf_50(); virtual void vf_58();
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

// ---------------------------------------------------------------------------
// TU 1040 (no source path, o55-ndnet-5): NP platform object g_1524850 (vtable 0x14ea4c0,
// 14 slots, no RTTI; statically initialised in .data, g_1524870 points to it) over
// libSceNpManager / libSceNpAuth / libSceSystemService (SDK; declared only).
// np-connection-manager-orbis/otg.cpp see the same object through Unk_1524870 above.
// ---------------------------------------------------------------------------
struct Unk_NpCountryCode {            // 4 bytes, filled by sceNpGetAccountCountry [I]
    char data[4];
};
struct Unk_NpAuthCode;                // output of sceNpAuthGetAuthorizationCode (contents not used)
struct __attribute__((aligned(32))) Unk_NpPlusParam {   // 0x38 bytes used; aligned(32) INFERRED
                                      // (users realign rsp to 32; cleared with two ymm stores)
    uint64_t size;                    // +0x00 [V] 0x38
    int32_t  userId;                  // +0x08 [V] slot +0x18
    uint8_t  pad_0c[4];
    uint64_t features;                // +0x10 [V] 1
    uint8_t  pad_18[0x20];
};
struct Unk_NpPlusResult {             // [V] byte +0x00 tested (0x9a759f)
    bool    authorized;               // +0x00
    uint8_t pad_01[0x27];             // INFERRED size (gap to the next local)
};
struct Unk_NpContentRestriction {     // 0x18 bytes [V] 0x9a6e68
    uint64_t    size;                 // +0x00 0x18
    int8_t      defaultAge;           // +0x08 0x11 or 0x12
    uint8_t     pad_09[3];
    int32_t     count;                // +0x0c 0
    const void *pList;                // +0x10 (cleared only)
};
struct Unk_NpParentalControlInfo {    // [V] bytes +1 and +2 read (0x9a7792)
    bool    field_00;
    bool    field_01;
    bool    field_02;
};
struct Unk_NpAuthParam {              // 0x20 bytes [V] 0x9a785d
    uint64_t    size;                 // +0x00 0x20
    const void *pOnlineId;            // +0x08 the local NP id
    const char *pClientId;            // +0x10
    const char *pScope;               // +0x18 'psn:s2s'
};
struct Unk_NpPeerAddress {            // 0x18 bytes [V] 0x9a7a14: 0x14-byte online id + 3
    uint8_t onlineId[0x14];
    int32_t field_14;
};
struct Unk_NpIgmData {                // 0x208 bytes [V] 0x9a7baa / 0x9a7da9
    uint32_t id;                      // +0x000
    uint8_t  data[0x1fc];             // +0x004
    uint64_t size;                    // +0x200 bytes of id + data
};
struct Unk_SysServiceStatus {         // [V] 0x9a6f6c
    int32_t eventNum;                 // +0x00
    uint8_t field_04;                 // +0x04
    uint8_t field_05;                 // +0x05
    uint8_t pad_06[0x82];             // INFERRED size (frame gap)
};
struct Unk_SysServiceEvent {          // 0x2008 bytes [V] frame of 0x9a6f40
    int32_t eventType;                // +0x00
    uint8_t data[0x2004];             // +0x04
};
typedef void (*Unk_NpStateCallback)(int32_t userId, int32_t state, const Unk_NpId *pNpId, void *arg);
typedef void (*Unk_NpIgmCallback)(int32_t libCtxId, const Unk_NpPeerAddress *pTo,
                                  const Unk_NpPeerAddress *pFrom, const Unk_NpIgmData *pData,
                                  void *arg);
extern "C" {
int sceNetCtlInit(void);
int sceNpCheckCallback(void);
int sceNpSetContentRestriction(const Unk_NpContentRestriction *pRestriction);
int sceNpGetNpId(int32_t userId, Unk_NpId *pNpId);
int sceNpGetAccountIdA(int32_t userId, uint64_t *pAccountId);
int sceNpGetState(int32_t userId, int32_t *pState);
int sceNpRegisterStateCallback(Unk_NpStateCallback callback, void *arg);
int sceNpUnregisterStateCallback(void);
int sceNpCreateRequest(void);
int sceNpDeleteRequest(int reqId);
int sceNpAbortRequest(int reqId);
int sceNpCheckPlus(int reqId, const Unk_NpPlusParam *pParam, Unk_NpPlusResult *pResult);
int sceNpNotifyPlusFeature(const Unk_NpPlusParam *pParam);
int sceNpCheckNpAvailability(int reqId, const void *pOnlineId, void *pOption);
int sceNpGetParentalControlInfo(int reqId, const void *pOnlineId, int8_t *pAge,
                                Unk_NpParentalControlInfo *pInfo);
int sceNpGetAccountCountry(const void *pOnlineId, Unk_NpCountryCode *pCountry);
int sceNpAuthCreateRequest(void);
int sceNpAuthDeleteRequest(int reqId);
int sceNpAuthAbortRequest(int reqId);
int sceNpAuthGetAuthorizationCode(int reqId, const Unk_NpAuthParam *pParam, Unk_NpAuthCode *pCode,
                                  int32_t *pIssuerId);
int sceNpInGameMessageInitialize(size_t poolSize, void *pOption);
int sceNpInGameMessageTerminate(int libCtxId);
int sceNpInGameMessageCreateHandle(int libCtxId);
int sceNpInGameMessageAbortHandle(int libCtxId, int handleId);
int sceNpInGameMessagePrepare(int libCtxId, int handleId, void *pReserved, Unk_NpIgmCallback callback,
                              void *arg);
int sceNpInGameMessageSendData(int libCtxId, const Unk_NpPeerAddress *pTo,
                               const Unk_NpPeerAddress *pFrom, const Unk_NpIgmData *pData);
int sceSystemServiceGetStatus(Unk_SysServiceStatus *pStatus);
int sceSystemServiceReceiveEvent(Unk_SysServiceEvent *pEvent);
}

class Unk_1524850 {
public:
    constexpr Unk_1524850() : m_userId(0), m_online(false), m_igmCtx(0), pad_14() {}  // static init [V .data]
    virtual bool    vf_00();                                   // 0x9a6e30 init
    virtual void    vf_08();                                   // 0x9a6f40 update (system events)
    virtual bool    vf_10();                                   // 0x9a7290 shut down
    virtual int32_t vf_18();                                   // 0x9a6de0 user id
    virtual void    vf_20();                                   // 0x9a72c0 in-game message init
    virtual void    vf_28();                                   // 0x9a73f0 in-game message terminate
    virtual void    vf_30(bool force);                         // 0x9a7400 refresh online state
    virtual bool    vf_38();                                   // 0x9a7450 online
    virtual bool    vf_40(int32_t *pError);                    // 0x9a7460 PlayStation Plus check
    virtual void    vf_48();                                   // 0x9a7600 notify Plus feature
    virtual int32_t vf_50();                                   // 0x9a7650 NP availability
    virtual void    vf_58(bool *pOut1, bool *pOut2);           // 0x9a7750 parental control bytes 1, 2
    virtual int32_t vf_60(Unk_NpAuthCode *pCode);              // 0x9a77e0 authorization code
    virtual void    vf_68(const void *pTo, uint32_t id, const void *pData, int32_t size);  // 0x9a79c0 send
    void sub_09a7c80(const void *pData, int32_t size);         // 0x9a7c80 invitation event (`this` unused)

    int32_t m_userId;      // +0x08 [V] sceUserServiceGetInitialUser
    bool    m_online;      // +0x0c [V] NP state == 2
    int32_t m_igmCtx;      // +0x10 [V] sceNpInGameMessageInitialize result
    uint8_t pad_14[0xc];   // INFERRED: g_1524870 follows at +0x20
};
extern Unk_1524850 g_1524850;

// Other TU 1040 functions used elsewhere.
int32_t  sub_09a6df0(int32_t value);   // 0x9a6df0 returns its argument (9 callers in game code)
Unk_NpId sub_09a6e00();                // 0x9a6e00 copy of the local NP id (g_1524a70 +0x10 object +0x38)

// Play-together / launch event data copied by 0x9a6f40 (.bss; also read by 0x37ae60..0x37b960).
struct Unk_16f7634 {                   // 0x94 bytes
    int32_t  field_00;
    uint32_t m_count;                  // +0x04 [V] entries printed
    char     m_onlineIds[7][0x14];     // +0x08 [V]
};
struct Unk_16f76d0 {                   // 0xe8 bytes
    int32_t  field_00;
    uint32_t m_count;                  // +0x04 [V]
    struct {
        int64_t accountId;             // +0x00 [V] '%lld'
        char    onlineId[0x18];        // +0x08 [V] '%s'
    } m_entries[7];                    // +0x08
};
extern bool        g_16f7630;          // set when g_16f7634 is filled
extern Unk_16f7634 g_16f7634;
extern bool        g_16f76c8;          // set when g_16f76d0 is filled
extern Unk_16f76d0 g_16f76d0;

// TU 1411 (invitation / common dialog; called with the dialog object g_1a926a8, `this` unused).
void sub_0c0e1f0(void *dialog);        // 0xc0e1f0 tail sceCommonDialogInitialize
void sub_0c0e200(void *dialog);        // 0xc0e200 sceInvitationDialogTerminate
// TU 1047 (no source path; no arguments).
void sub_09ac310();                    // 0x9ac310 called at the end of the platform init
void sub_09ac650();                    // 0x9ac650 called first by the platform shutdown
extern Unk_Entitlements g_16f7c68;     // .bss entitlements object (lea+load; definition not reconstructed)

// ---------------------------------------------------------------------------
// icon-manager.cpp (TU 1023, o55-ndnet-6): icon texture cache (g_16e6300).
// Icons are loaded on worker threads: PSN/http pictures (PNG / JPEG through libScePngDec /
// libSceJpegDec, unk/sce-image-dec.h), JPEG icons and DDS files ('%s/vtex1/%s.dds').
// ---------------------------------------------------------------------------
#include "unk/render.h"   // Unk_TextureMap

struct Unk_Icon {                       // 0x1c8 bytes (array stride) [V 0x992c3d]
    Unk_Icon() : m_time(0) {}           // [V 0x994e70]
    void Init(uint32_t width, uint32_t height, uint32_t depth, uint32_t format);   // 0x992b50 'Init' [N]
    void sub_0992da0(const uint8_t* pSrc, uint32_t srcWidth, uint32_t n);
    void sub_0993000(const uint8_t* pSrc, uint32_t srcWidth, uint32_t n);

    int32_t        m_time;              // +0x000 [V] frame (1/300 s) of the last request
    float          m_loadTime;          // +0x004 [V] seconds since start when loaded; 1e20 before
    uint8_t        pad_008[2];
    uint16_t       m_state;             // +0x00a [V] 0 none, 1 failed, 2 loading, 3 loaded [I names]
    uint8_t        pad_00c[4];
    Unk_TextureMap m_tex;               // +0x010 [V] pointer returned to the callers
    char           m_name[0x178];       // +0x030 [V] url / name (0x178 bytes copied)
    uint32_t       m_nameId;            // +0x1a8 [V] StringToStringId(m_name, false)
    uint8_t        pad_1ac[0xc];
    uint32_t       m_width;             // +0x1b8 [V]
    uint32_t       m_height;            // +0x1bc [V]
    uint32_t       m_depth;             // +0x1c0 [V] bytes per pixel ('depth == 2 || depth == 4' [N])
    uint32_t       m_format;            // +0x1c4 [V] texture format (0x1c, 0x1e)
};

struct Unk_IconLoadRequest {            // argument of the loader threads [V 0x993270]
    Unk_Icon* m_pIcon;                  // +0x00 [V]
    bool      m_done;                   // +0x08 [V] set by the thread when it ends; 1 = idle
};

class Unk_IconManager {                 // g_16e6300
public:
    Unk_IconManager();                                       // 0x994e70
    void            sub_0992650();                           // init (GameInitInternal)
    void            sub_0992c00();
    void            sub_0992c60();
    Unk_TextureMap* sub_0993bf0(const char* url);
    Unk_TextureMap* sub_0993c00(const char* url, int32_t* pResult);
    void            sub_0993f00();
    Unk_TextureMap* sub_0993ff0(const char* name);
    Unk_TextureMap* sub_0994260(const char* name);
    Unk_TextureMap* sub_0994640(const char* name);
    void            sub_0994d30();
    void            sub_0994da0(Unk_TextureMap* pTex);

    Unk_Icon            field_0000[12];  // +0x0000 [V] 50x50, format 0x1e (no user in this TU)
    Unk_Icon            field_1560[12];  // +0x1560 [V] 50x50, format 0x1c (JPEG, sub_0993ff0)
    Unk_Icon            field_2ac0[2];   // +0x2ac0 [V] 116x116, format 0x1c (JPEG, sub_0994260)
    Unk_Icon            field_2e50[36];  // +0x2e50 [V] DDS files (sub_0994640)
    Unk_Icon            field_6e70[16];  // +0x6e70 [V] http PNG / JPEG (sub_0993c00)
    bool                field_8af0;      // +0x8af0 [V] set: no new loads
    uint8_t             pad_8af1[0xf];
    Unk_SpinLock        field_8b00;      // +0x8b00 [V] lock of field_2e50
    Unk_SpinLock        field_8b20;      // +0x8b20 [V] lock of field_6e70
    Unk_SpinLock        field_8b40;      // +0x8b40 [V] lock of field_2ac0
    Unk_SpinLock        field_8b60;      // +0x8b60 [V] lock of field_1560
    Unk_IconLoadRequest m_request;       // +0x8b80 [V] the one load in flight
};
extern Unk_IconManager g_16e6300;        // defined in icon-manager.cpp

// TU 1021 (no source path, not reconstructed): file cache in front of an http download.
// Returns the number of bytes stored in pBuf (<= 0 on failure); *pStatus is set to 0xffff
// first [V 0x98e7dd].  Argument roles from the TU 1023 call sites [I].
struct Unk_16e5ee8;
extern Unk_16e5ee8 g_16e5ee8;
int32_t sub_098e7b0(Unk_16e5ee8* pCache, const char* url, void* pBuf, uint64_t bufSize,
                    uint16_t* pStatus);

// ---------------------------------------------------------------------------
// ndlib/net/net-session.cpp (TU 1035; first declared by o55-ndnet-6 from the uses in
// net-session-manager-lan.cpp / -nd.cpp, completed from the machine code by o55-ndnet-7).
// Class name UNRESOLVED.  Base vtable vt_14ea2c0 (address point 0x14ea2d0, 16 slots, no
// destructor slot); the constructor is inline (game TU 393, 0x37aca7).  Game classes derive
// from it (vt_14afe28, vt_14b10b8).  Members are 12 records of 0x180 bytes at +0x710;
// field_1a94 is the local member id, field_1a98 the host member id [V 0x9a1360, 0x9a0b70].
// The six free functions at the end were declared before reconstruction and are kept as
// free functions for their callers; the other functions are members.
// ---------------------------------------------------------------------------
class Unk_NetSession;
class Unk_NetEvent;
class Unk_NetEventConnection;

// Session manager seen through Unk_NetSession::field_08 (the LAN and ND managers have this
// slot layout; they are not declared as deriving from it).  Slots typed from the calls in
// net-session.cpp [V]; INFERRED common interface.
class Unk_NetSessionMgr {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40();
    virtual int32_t vf_48(Unk_NetSession* pSession);                         // +0x48 leave [V 0x99f43c]
    virtual int32_t vf_50(Unk_NetSession* pSession, bool flag);              // +0x50 [V 0x9a110a]
    virtual int32_t vf_58(Unk_NetSession* pSession, bool flag);              // +0x58 [V 0x9a115a]
    virtual int32_t vf_60(Unk_NetSession* pSession, uint32_t id, bool flag); // +0x60 kick [V 0x9a0b05]
    virtual int32_t vf_68(Unk_NetSession* pSession, uint32_t id);            // +0x68 [V 0x9a11e7]
    virtual int32_t vf_70(Unk_NetSession* pSession, uint32_t flags);         // +0x70 [V 0x9a11c7]
    virtual int32_t SetMemberData(Unk_NetSession* pSession, const void* pData, uint32_t size);  // +0x78 [N]
    virtual int32_t vf_80(Unk_NetSession* pSession, bool flag);              // +0x80 [V 0x9a12e8]
    virtual int32_t vf_88(Unk_NetSession* pSession, const uint16_t* p, int32_t count);  // +0x88 [V 0x9a1330]
    virtual int32_t vf_90(Unk_NetSession* pSession);                         // +0x90 [V 0x9a1184]
    virtual int32_t vf_98(Unk_NetSession* pSession);                         // +0x98 [V 0x9a11a4]

    Unk_NpId field_08;           // +0x08 [V 0x9a0f69] local NP id (copied into the self member)
};

// Objects reached through Unk_NdNetInfo +0x10 / +0x28 [V 0x9a0e43, 0x9a0866]; roles UNRESOLVED.
class Unk_NdNetPlayer {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28();
    virtual int32_t vf_30();                 // +0x30 [V 0x9a0e5b] -1 = none
};
class Unk_NdNetPlayers {
public:
    virtual void vf_00(); virtual void vf_08();
    virtual Unk_NdNetPlayer* vf_10(const Unk_NpId* pNpId, int32_t a);   // +0x10 [V 0x9a0e4a] (a = 0)
};
class Unk_NdNetFlag {
public:
    virtual bool vf_00();                    // +0x00 [V 0x9a086d]
};

// Member record (0x180 bytes) [V stride 0x99f2e0].
struct Unk_NetSessionMember {
    char* sub_09a1fd0(int32_t a, const char* p);   // 0x9a1fd0 display name ('[%s] %s')

    Unk_NpId field_00;           // +0x000 [V 0x9a0709] NP id; online id text compared by name
    uint8_t  pad_024[0x34];
    bool     field_58;           // +0x058 [V 0x9a0f8c] cleared when the self member is filled
    uint8_t  pad_059[0x7f];
    uint64_t field_d8;           // +0x0d8 [V 0x9a06df] copied from the description +0x08
    bool     field_e0;           // +0x0e0 [V] in use
    uint8_t  pad_0e1[3];
    uint32_t field_e4;           // +0x0e4 [V 0x9a0725] serial (session field_1a90++)
    uint32_t field_e8;           // +0x0e8 [V] member id (low 16 bits of description +0x38)
    uint32_t field_ec;           // +0x0ec [V 0x9a06fa] byte 3 of description +0x38
    int32_t  field_f0;           // +0x0f0 [V] connection index (g_1524840 slots +0x20/+0x38/+0x48), -1
    uint8_t  pad_0f4[4];
    uint32_t field_f8;           // +0x0f8 [V][N 'm_binDataSize'] member data size
    uint8_t  field_fc[0x40];     // +0x0fc [V] member data (SCE_NP_MATCHING2_ROOMMEMBER_BIN_ATTR_INTERNAL_MAX_SIZE)
    char     field_13c[0x40];    // +0x13c [V 0x9a2026] display name buffer
    bool     field_17c;          // +0x17c [V 0x9a0739]
    uint8_t  pad_17d[3];
};
// Blob descriptor referenced by Unk_NetSessionMemberDesc::field_48 [V 0x99b800].
struct Unk_NetSessionBlob {
    uint8_t        pad_00[0x10];
    const uint8_t* field_10;     // +0x10 [V] data
    uint64_t       field_18;     // +0x18 [V] size (read as 32 bits, 0x9a075a)
};
// Member description passed to sub_09a04b0; zeroed (0x48 bytes) before use [V 0x99b7a4].
struct Unk_NetSessionMemberDesc {
    uint8_t             pad_00[8];
    uint64_t            field_08;     // +0x08 [V 0x9a06da]
    struct Unk_NpId     field_10;     // +0x10 [V]
    uint8_t             pad_34[4];
    uint16_t            field_38;     // +0x38 [V] member id
    uint8_t             pad_3a;
    uint8_t             field_3b;     // +0x3b [V]
    uint8_t             pad_3c[4];
    uint64_t            field_40;     // +0x40 [V] 0
    Unk_NetSessionBlob* field_48;     // +0x48 [V]
    uint64_t            field_50;     // +0x50 [V] 1 = field_48 is valid
};
// List filled by Unk_NetSession::sub_09a0cf0 [V 0x9a0f9b: count +0x00, pointers +0x08].
struct Unk_NetSessionMemberList {
    uint32_t              m_count;        // +0x00 [V]
    Unk_NetSessionMember* m_members[12];  // +0x08 [V]
};
// Thread request of sub_099f740 [V 0x99f7c1].
struct Unk_NetSessionInvite {
    Unk_NetSession* m_pSession;    // +0x00 [V]
    const char*     m_pTo;         // +0x08 [V]
    const char*     m_pMessage;    // +0x10 [V]
    bool            m_done;        // +0x18 [V] set by the thread
    uint8_t         pad_19[7];
};
// Thread request of sub_099f830 [V 0x99f8b1]; +0x04..+0x147 not touched here.
struct Unk_NetSessionMultiInvite {
    uint32_t             m_count;     // +0x000 [V]
    uint8_t              pad_004[0x144];
    Unk_NetSessionInvite m_invites[1];// +0x148 [V] m_count entries
};

class Unk_NetSession {
public:
    virtual void vf_00(Unk_NetEvent* pEvent, uint32_t id);     // +0x00 0x9a1360 send to member id
    virtual void vf_08(Unk_NetEvent* pEvent, uint32_t mask);   // +0x08 0x9a13f0 send to member mask
    virtual void vf_10(Unk_NetEvent* pEvent);                  // +0x10 0x9a1630 send to all
    virtual void vf_18(Unk_NetEvent* pEvent);                  // +0x18 0x9a1640 send to the host
    virtual bool vf_20();                                      // +0x20 0x9a2070 false
    virtual void vf_28();                                      // +0x28 0x9a1f00 field_10 = false
    virtual void vf_30() {}                                    // +0x30 0x3bba70 (inline, emitted in TU 409)
    virtual void vf_38();                                      // +0x38 0x9a1f10 field_10 = false
    virtual void vf_40() {}                                    // +0x40 0x3bba80 (inline, emitted in TU 409)
    virtual void vf_48(Unk_NetSessionMember* pMember);         // +0x48 0x9a2080 empty (member added)
    virtual void vf_50(Unk_NetSessionMember* pMember);         // +0x50 0x9a2090 empty (member removed)
    virtual void vf_58();                                      // +0x58 0x9a20a0 empty
    virtual void vf_60();                                      // +0x60 0x9a1f20 field_10 = true
    virtual void vf_68();                                      // +0x68 0x9a1f30 host changed
    virtual void vf_70();                                      // +0x70 0x9a20b0 empty
    virtual void vf_78() {}                                    // +0x78 0x37c8d0 (inline, emitted in TU 393)

    int32_t sub_099f160();                                     // 0x99f160 init
    int32_t sub_099f2c0();                                     // 0x99f2c0 remove all, leave
    int32_t sub_099f420();                                     // 0x99f420 leave
    int32_t sub_099f470(uint32_t value);                       // 0x99f470 set field_14
    void    sub_099f480();                                     // 0x99f480 create NP session
    void    sub_099f500();                                     // 0x99f500 update NP session data
    void    sub_099f560();                                     // 0x99f560 join NP session
    void    sub_099f5b0();                                     // 0x99f5b0 leave NP session
    void    sub_099f600(const char* pTo, const char* pMessage);// 0x99f600 send invitation
    void    sub_099f660();                                     // 0x99f660 thread 'Join ND Session'
    void    sub_099f740(Unk_NetSessionInvite* pReq);           // 0x99f740 thread 'Send Nd Session Invite'
    void    sub_099f830(Unk_NetSessionMultiInvite* pReq);      // 0x99f830 thread 'Send Nd Session Multiple Invite'
    void    sub_099f960();                                     // 0x99f960 thread 'Leave ND Session'
    void    sub_099fa20();                                     // 0x99fa20 thread 'Create ND Session'
    void    sub_099fb10();                                     // 0x99fb10 thread 'Update ND Session Data'
    Unk_NetSessionMember*       sub_099fbe0(const char* pName);  // 0x99fbe0 member by name
    Unk_NetSessionMember*       GetMemberByIndex(int32_t index); // 0x99ff10 [N]
    Unk_NetSessionMember*       sub_099ff80();                   // 0x99ff80 host member
    const Unk_NetSessionMember* sub_09a0120() const;             // 0x9a0120 host member (2nd copy)
    Unk_NetSessionMember*       sub_09a02c0();                   // 0x9a02c0 local member
    void     sub_09a0470(uint32_t id);                         // 0x9a0470 set local id
    void     sub_09a0480(uint32_t id);                         // 0x9a0480 set host id
    bool     sub_09a0490(uint32_t id) const;                   // 0x9a0490 id is local
    bool     sub_09a04a0(uint32_t id) const;                   // 0x9a04a0 id is host
    uint32_t sub_09a0910();                                    // 0x9a0910 member count
    int32_t  sub_09a09b0(uint32_t id, bool flag);              // 0x9a09b0 kick (once)
    bool     sub_09a0b90() const;                              // 0x9a0b90 field_a0
    void     sub_09a0ba0(uint32_t bits);                       // 0x9a0ba0 set field_f8
    int32_t  sub_09a0bb0() const;                              // 0x9a0bb0 state 1/2/3
    int32_t  sub_09a0bd0() const;                              // 0x9a0bd0 state 1/2/3
    uint32_t* sub_09a0bf0();                                   // 0x9a0bf0 &field_210 when ready
    int32_t  sub_09a0c20() const;                              // 0x9a0c20 state 1/2/3/-1
    uint32_t sub_09a0c60() const;                              // 0x9a0c60 member count, 1 alone
    int32_t  sub_09a0ce0();                                    // 0x9a0ce0 0
    int32_t  sub_09a0cf0(Unk_NetSessionMemberList* pOut, bool sorted);  // 0x9a0cf0 member list
    const uint8_t* sub_09a1020(const char* pName);             // 0x9a1020 0x28-byte member data
    int32_t  sub_09a10d0() const;                              // 0x9a10d0 state 1/2/3
    int32_t  sub_09a10f0(bool flag);                           // 0x9a10f0 manager +0x50
    int32_t  sub_09a1120() const;                              // 0x9a1120 state 1/2/3
    int32_t  sub_09a1140(bool flag);                           // 0x9a1140 manager +0x58
    int32_t  sub_09a1170();                                    // 0x9a1170 manager +0x90
    int32_t  sub_09a1190();                                    // 0x9a1190 manager +0x98
    int32_t  sub_09a11b0(uint32_t flags);                      // 0x9a11b0 manager +0x70
    int32_t  sub_09a11d0(uint32_t id);                         // 0x9a11d0 manager +0x68
    int32_t  SetInternalData(int32_t type, const void* pData, uint32_t size);  // 0x9a11f0 [N]
    int32_t  sub_09a1290(void* pOut, uint32_t size) const;     // 0x9a1290 internal data out
    int32_t  sub_09a12d0(bool flag);                           // 0x9a12d0 manager +0x80
    int32_t  sub_09a12f0() const;                              // 0x9a12f0 state 1/2/3
    int32_t  sub_09a1310(const uint16_t* p, int32_t count);    // 0x9a1310 manager +0x88
    int32_t  sub_09a1340() const;                              // 0x9a1340 state 1/2/3
    bool     sub_09a1680(Unk_NetSession* pOther);              // 0x9a1680 all remote members muted
    bool     sub_09a1880(Unk_NetSession* pOther);              // 0x9a1880 no remote member muted
    void     sub_09a1a80(bool mute, Unk_NetSession* pOther);   // 0x9a1a80 mute remote members
    int32_t  SetMemberData(const void* pData, uint32_t size);  // 0x9a1c70 [N]
    int32_t  sub_09a1d10();                                    // 0x9a1d10 0
    uint32_t sub_09a1d20();                                    // 0x9a1d20 AND of member data byte 8
    int32_t  sub_09a2060();                                    // 0x9a2060 0

    Unk_NetSessionMgr* field_08; // +0x008 [V] manager (sub_099f460)
    bool     field_10;           // +0x010 [V 0x9a1f00]
    uint8_t  pad_011[3];
    uint32_t field_14;           // +0x014 [V 0x99dfa5] sent with room create / search
    uint64_t field_18;           // +0x018 [V] session id; 0 = none
    char     field_20[0x80];     // +0x020 [V 0x99dfce] room name ('%s.%lld'); size INFERRED
    bool     field_a0;           // +0x0a0 [V 0x9a0b90]
    bool     field_a1;           // +0x0a1 [V] set when the join reply was handled
    uint8_t  pad_0a2[2];
    int32_t  field_a4;           // +0x0a4 [V] -1 when hosting failed
    uint64_t field_a8;           // +0x0a8 [V 0x99f1c0] 0 at init
    bool     field_b0;           // +0x0b0 [V 0x99e31a]
    uint8_t  pad_0b1[3];
    int32_t  field_b4;           // +0x0b4 [V 0x99e30f]
    bool     field_b8;           // +0x0b8 [V]
    uint8_t  pad_0b9[3];
    int32_t  field_bc;           // +0x0bc [V] -1 when joining failed
    uint64_t field_c0;           // +0x0c0 [V]
    bool     field_c8;           // +0x0c8 [V 0x99e520]
    uint8_t  pad_0c9[3];
    int32_t  field_cc;           // +0x0cc [V 0x99e527]
    bool     field_d0;           // +0x0d0 [V 0x9a1120]
    uint8_t  pad_0d1[3];
    int32_t  field_d4;           // +0x0d4 [V 0x9a1120]
    bool     field_d8;           // +0x0d8 [V 0x9a12f0]
    uint8_t  pad_0d9[3];
    int32_t  field_dc;           // +0x0dc [V 0x9a12f0]
    bool     field_e0;           // +0x0e0 [V 0x99ec49]
    uint8_t  pad_0e1[3];
    int32_t  field_e4;           // +0x0e4 [V 0x9a1340]
    bool     field_e8;           // +0x0e8 [V 0x99ec7b]
    uint8_t  pad_0e9[7];
    bool     field_f0;           // +0x0f0 [V 0x99e95b]
    uint8_t  pad_0f1[7];
    uint32_t field_f8;           // +0x0f8 [V 0x99de39] attribute bits (0x40000000 added on request)
    int32_t  field_fc;           // +0x0fc [V 0x9a122c] internal data size
    uint8_t  field_100[0x100];   // +0x100 [V] internal data (SCE_NP_MATCHING2_ROOM_BIN_ATTR_INTERNAL_MAX_SIZE)
    uint32_t field_200;          // +0x200 [V 0x99e954]
    uint32_t field_204;          // +0x204 [V 0x99f1f4]
    uint32_t field_208;          // +0x208 [V][N 'm_roomSize'] unsigned (0x9a087c test/jne)
    uint32_t field_20c;          // +0x20c [V 0x99f27c]
    uint32_t field_210;          // +0x210 [V 0x99e124]
    uint8_t  pad_214[0x464];
    Unk_WebApiSessionId field_678;   // +0x678 [V 0x99f4d3] NP session id (Unk_WebApi::field_4c)
    bool     field_6a8;          // +0x6a8 [V 0x99f2aa]
    uint8_t  pad_6a9[7];
    alignas(16) uint64_t field_6b0[4];   // +0x6b0 [V] Unk_Mutex (corelib mutex-ps4.h)
    bool     field_6d0;          // +0x6d0 [V] NP session created
    bool     field_6d1;          // +0x6d1 [V] NP session data updated
    bool     field_6d2;          // +0x6d2 [V] NP session joined
    uint8_t  pad_6d3[5];
    Unk_WebApiInvitation field_6d8;  // +0x6d8 [V 0x99f4ad] session record
    Unk_NetSessionMember field_710[12];  // +0x710 [V]
    Unk_NetSessionMember field_1910; // +0x1910 [V 0x9a0f7c] self member without a session
    uint32_t field_1a90;         // +0x1a90 [V] next member serial (0x1234 at init)
    uint32_t field_1a94;         // +0x1a94 [V] local member id
    uint32_t field_1a98;         // +0x1a98 [V] host member id
    bool     field_1a9c;         // +0x1a9c [V 0x99e5d7]
    bool     field_1a9d;         // +0x1a9d [V 0x99e6e7]
    uint8_t  pad_1a9e[2];
    uint32_t field_1aa0;         // +0x1aa0 [V] size of m_meBinData
    uint8_t  m_meBinData[0x40];  // +0x1aa4 [N 'sizeof(pSession->m_meBinData)'; 0x40 from the assert]
    bool     field_1ae4[12];     // +0x1ae4 [V 0x9a0adf] per member: kick sent
};
int32_t               sub_099f380(Unk_NetSession* pSession);                  // 0x99f380 remove all members, -1
int32_t               sub_099f460(Unk_NetSession* pSession, void* pManager);  // 0x99f460 stores +0x08, returns 0
Unk_NetSessionMember* sub_099fdb0(Unk_NetSession* pSession, uint32_t id);     // 0x99fdb0 member by id
int32_t               sub_09a04b0(Unk_NetSession* pSession, const Unk_NetSessionMemberDesc* pDesc,
                                  uint8_t a, uint8_t b);                       // 0x9a04b0 AddMember [N]
int32_t               sub_09a0b10(Unk_NetSession* pSession, const void* pMsg); // 0x9a0b10 remove member by name
Unk_NpId*             sub_09a2040(Unk_NpId* pDst, const Unk_NpId* pSrc);      // 0x9a2040 NP id copy
// QuickSort instance (corelib/util/bigsort.h) for 0x18-byte elements [V 0x9a20c0].
struct Unk_NetSessionSortEntry;
typedef int32_t (*Unk_NetSessionSortFn)(const Unk_NetSessionSortEntry* a, const Unk_NetSessionSortEntry* b);
void sub_09a20c0(Unk_NetSessionSortEntry* arr, uint32_t n, Unk_NetSessionSortFn cmp, int32_t* istack,
                 uint32_t bufferSize);
// Game flow.cpp (TU 409, not reconstructed): delivers an event locally [V 0x9a13af].
void sub_03b02a0(Unk_NetEvent* pEvent, float t);

// TU 1427 (no source path, not reconstructed): per-session object of the session managers
// (17 Unk_9a7fb0 sockets inside, 0x8da8 bytes in the LAN slot).  Roles UNRESOLVED.
class Unk_0c1bc50 {
public:
    Unk_0c1bc50();                                               // 0xc1bc50
    int32_t  sub_0c1c120(int32_t a, uint32_t port, int32_t b);   // 0xc1c120 returns 0, ignores its arguments
    bool     sub_0c1c130() const;                                // 0xc1c130 field_60 == 1
    void     sub_0c1c140();                                      // 0xc1c140
    int32_t  sub_0c1cfb0();                                      // 0xc1cfb0 update when field_60 == 1
    uint16_t sub_0c1cfd0() const;                                // 0xc1cfd0 sum of 16 flag bytes

    uint8_t  pad_00[4];
    uint16_t field_04;           // +0x04 [V 0x99b29a]
    uint8_t  pad_06[0xa];
    uint64_t field_10;           // +0x10 [V 0x99b277]
    uint8_t  pad_18[0x18];
    uint16_t field_30;           // +0x30 [V 0x99b269]
    uint8_t  pad_32[0x2e];
    int32_t  field_60;           // +0x60 [V 0xc1c130]
    uint8_t  pad_64[0x8da8 - 0x64];
};

// ---------------------------------------------------------------------------
// ndlib/net/net-session-manager-lan.cpp (TU 1032, o55-ndnet-6): LAN session manager,
// vt_14ea170 (20 slots).  UDP discovery on port 0x2334, one TCP connection per session to
// port 0x2332 | host flag.  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
struct Unk_LanSessionInfo {      // 0x38 bytes, discovery reply entry [V 0x99b3a6]
    uint64_t field_00;           // +0x00 [V] session id
    uint32_t field_08;           // +0x08 [V] sender address (low 32 bits)
    uint16_t field_0c;           // +0x0c [V]
    uint16_t field_0e;           // +0x0e [V]
    uint16_t field_10;           // +0x10 [V]
    uint8_t  field_12[0x24];     // +0x12 [V] host NP id
    uint8_t  pad_36[2];
};
struct Unk_LanSessionSlot {      // 0x9600 bytes [V stride 0x99b2c0]
    Unk_LanSessionSlot() { m_pSession = NULL; }   // [V 0x99ad76]
    Unk_NetSession* m_pSession;  // +0x0000 [V]
    Unk_0c1bc50     field_0008;  // +0x0008 [V]
    Unk_9a7fb0      field_8db0;  // +0x8db0 [V] TCP connection
    int32_t         field_8df8;  // +0x8df8 [V] bytes in field_8dfc
    uint8_t         field_8dfc[0x800];   // +0x8dfc [V] receive buffer
};
class Unk_LanSessionManager {
public:
    Unk_LanSessionManager();                                              // 0x99ad40
    virtual ~Unk_LanSessionManager();                                     // +0x00 0x99ae00 / +0x08 0x99ae20
    virtual int32_t vf_10();                                              // +0x10 open the UDP socket
    virtual int32_t Update();                                             // +0x18 [N assert function]
    virtual int32_t vf_20();                                              // +0x20 close everything
    virtual int32_t vf_28(Unk_NetSession* pSession);                      // +0x28 add session
    virtual int32_t vf_30(Unk_NetSession* pSession, int32_t a);           // +0x30 host
    virtual int32_t vf_38();                                              // +0x38 search (broadcast)
    virtual int32_t vf_40(Unk_NetSession* pSession, uint64_t id);         // +0x40 join
    virtual int32_t vf_48(Unk_NetSession* pSession);                      // +0x48 leave
    virtual int32_t vf_50();                                              // +0x50 returns 0
    virtual int32_t vf_58();                                              // +0x58 returns 0
    virtual int32_t vf_60(Unk_NetSession* pSession, uint32_t a);          // +0x60 send 0xd1
    virtual int32_t vf_68();                                              // +0x68 returns 0
    virtual int32_t vf_70();                                              // +0x70 returns 0
    virtual int32_t SetMemberData(Unk_NetSession* pSession, const void* pData, uint32_t size);  // +0x78 [N]
    virtual int32_t vf_80();                                              // +0x80 returns 0
    virtual int32_t vf_88();                                              // +0x88 returns 0
    virtual int32_t vf_90();                                              // +0x90 returns 0
    virtual int32_t vf_98();                                              // +0x98 returns 0

    Unk_LanSessionSlot* sub_099ae50(Unk_NetSession* pSession);            // slot of a session
    Unk_NetSession*     sub_099af70(uint64_t id);                         // session by id
    uint32_t            sub_099bcf0(Unk_NetSession* pSession);            // TCP port of a session

    struct Unk_NpId    field_08;          // +0x08 [V 0x99b252] copied whole into discovery replies
    uint8_t            pad_2c[0x24];
    int32_t            field_50;          // +0x50 [V] entries in field_58
    uint8_t            pad_54[4];
    Unk_LanSessionInfo field_58[20];      // +0x58 [V]
    Unk_LanSessionSlot field_4b8[4];      // +0x4b8 [V]
    uint32_t           field_25cb8;       // +0x25cb8 [V] UDP port 0x2334
    uint8_t            pad_25cbc[4];
    Unk_9a7fb0         field_25cc0;       // +0x25cc0 [V] UDP socket
};

// ---------------------------------------------------------------------------
// ndlib/net/net-session-manager-nd.cpp (TU 1033, o55-ndnet-6): matchmaking-server session
// manager, vt_14ea220 (20 slots), one TCP connection (field_24840) with big-endian
// NetMatchmaking* messages.  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
// Object behind 'g_ndConfig.m_pNetInfo' (the pointer at g_1524a70 + 0x10).  Class name
// UNRESOLVED; only what TUs 1032 / 1033 touch is declared.
class Unk_NdNetInfo {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30();
    virtual bool vf_38();                    // +0x38 [V 0x99e645] bool
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(); virtual void vf_88();
    virtual const uint32_t* vf_90();         // +0x90 [V 0x99decd] pointer to flag bits
    virtual void vf_98();
    virtual const char* vf_a0();             // +0xa0 [V 0x98b22e] Facebook app id text (_Stoull base 10; facebook.cpp, o55-ndnet-8)

    uint8_t  pad_008[0x8];
    class Unk_NdNetPlayers* field_10;   // +0x10 [V 0x9a0e43] (net-session.cpp; o55-ndnet-7)
    uint8_t  pad_018[0x10];
    class Unk_NdNetFlag*    field_28;   // +0x28 [V 0x9a0866] (net-session.cpp; o55-ndnet-7)
    uint8_t  pad_030[0x8];
    Unk_NpId field_38;           // +0x38 [V] local NP id; online id text first ('%s.%lld')
    uint8_t  pad_05c[0x94];
    uint32_t field_f0;           // +0xf0 [V 0x99be18]
    uint8_t  pad_0f4[4];
    int32_t  field_f8;           // +0xf8 [V 0x98ab79] 1 while signed in to Facebook (facebook.cpp, o55-ndnet-8)
    float    field_fc;           // +0xfc [V 0x997050]
    float    field_100;          // +0x100 [V 0x997058]
    int32_t  field_104;          // +0x104 [V 0x99e25c]
};
static inline Unk_NdNetInfo *Unk_GetNdNetInfo()
{
    return *(Unk_NdNetInfo **)((uint8_t *)&g_1524a70 + 0x10);
}
// TU 1027 (no source path): copies net info +0xfc / +0x100 out [V 0x997050].
void    sub_0997050(const Unk_NdNetInfo *pInfo, float *pA, float *pB);
// TU 1027 (tu_1027.cpp, o55-weap-1): stores net info +0xfc / +0x100 [V 0x997030].
void    sub_0997030(Unk_NdNetInfo *pInfo, float a, float b);
// TU 1036 (no source path): 64-bit time stamp from libSceRtc (printed with %lld) [I].
int64_t sub_09a27e0(int32_t a);
// TU 1035: true when the session has no id or field_1a94 == field_1a98 [V 0x9a0b70].
bool    sub_09a0b70(Unk_NetSession *pSession);

struct Unk_NdSessionSlot {       // 0x8df8 bytes [V stride 0x99c770]
    Unk_NdSessionSlot() { m_pSession = NULL; }   // [V 0x99c683]
    Unk_NetSession* m_pSession;  // +0x0000 [V]
    Unk_0c1bc50     field_0008;  // +0x0008 [V]
    Unk_9a7fb0      field_8db0;  // +0x8db0 [V]
};
class Unk_NdSessionManager {
public:
    Unk_NdSessionManager();                                               // 0x99c650
    virtual ~Unk_NdSessionManager();                                      // +0x00 0x99c710 / +0x08 0x99c730
    virtual int32_t vf_10();                                              // +0x10 connect and hello
    virtual int32_t vf_18();                                              // +0x18 update (0x99cd00, not reconstructed)
    virtual int32_t vf_20();                                              // +0x20 close
    virtual int32_t vf_28(Unk_NetSession* pSession);                      // +0x28 add session
    virtual int32_t vf_30(Unk_NetSession* pSession, uint32_t a, bool b, uint16_t c, bool d,
                          int32_t e, int32_t f);                          // +0x30 room create (e unread)
    virtual int32_t vf_38(Unk_NetSession* pSession, uint16_t a, bool b, int32_t c, int32_t d,
                          int32_t e, bool f, int32_t g, uint8_t h);       // +0x38 room search (g unread)
    virtual int32_t vf_40(Unk_NetSession* pSession, uint64_t id);         // +0x40 room join
    virtual int32_t vf_48(Unk_NetSession* pSession);                      // +0x48 room leave
    virtual int32_t vf_50(Unk_NetSession* pSession, bool flag);           // +0x50 attribute flags 3
    virtual int32_t vf_58(Unk_NetSession* pSession, bool flag);           // +0x58 attribute flag 8
    virtual int32_t vf_60(Unk_NetSession* pSession, uint16_t member, uint8_t a);   // +0x60 kick out
    virtual int32_t vf_68(Unk_NetSession* pSession, uint16_t member);     // +0x68 promote
    virtual int32_t vf_70(Unk_NetSession* pSession, uint32_t flags);      // +0x70 room flags
    virtual int32_t SetMemberData(Unk_NetSession* pSession, const void* pData, uint32_t size);  // +0x78 [N]
    virtual int32_t vf_80(Unk_NetSession* pSession, bool flag);           // +0x80 attribute flag 4
    virtual int32_t vf_88(Unk_NetSession* pSession, const uint16_t* pRanks, int32_t count);  // +0x88 host rank
    virtual int32_t vf_90(Unk_NetSession* pSession);                      // +0x90 new room name
    virtual int32_t vf_98(Unk_NetSession* pSession);                      // +0x98 send room name

    Unk_NdSessionSlot* sub_099c770(Unk_NetSession* pSession);             // slot of a session
    Unk_NetSession*    sub_099c870(uint64_t id);                          // session by id
    uint32_t           sub_099dd80(Unk_NetSession* pSession);             // port 0x2328 | session +0x20

    uint8_t           field_08[0x24];    // +0x08 [V 0x99cbe4] sent in the hello, then mixed into the key
    uint8_t           pad_2c[0x24];
    Unk_NdSessionSlot field_50[4];       // +0x50 [V]
    uint32_t          field_23830;       // +0x23830 [V] 0x232a
    uint32_t          field_23834;       // +0x23834 [V] 0 after the hello
    uint8_t           pad_23838[0x1000];
    float             field_24838;       // +0x24838 [V] seconds since start + 30
    uint32_t          field_2483c;       // +0x2483c [V] value of the server hello
    Unk_9a7fb0        field_24840;       // +0x24840 [V] server connection
};
// Session ids 0x7d0..0x7d3 index this table (kMaxSessions [N] = 4) [V 0x99c580].
extern Unk_NetSession* g_16f12b0[4];
Unk_NetSession* GetSessionForSessionId(int32_t sessionId);   // 0x99c5f0 [N]
int32_t         sub_099c580(Unk_NetSession* pSession);       // 0x99c580 session id (adds the session)
// Script symbol pointer read by vf_10 (0x99c97b; .data, lea+load).  The symbol's data
// +0xb0 -> +0x08 -> {const char* host; uint32_t port} [V 0x99c99c].
struct Unk_ScriptPointer;                 // unk/state-script.h
extern Unk_ScriptPointer g_15247e8;
// socket-ps4.cpp (TU 1520) byte swaps used by TU 1033 (definitions there).
uint16_t sub_0c84050(uint16_t v);   // 0xc84050 16-bit byte swap
uint32_t sub_0c84060(uint32_t v);   // 0xc84060 32-bit byte swap

// ---------------------------------------------------------------------------
// ndlib/net/facebook.cpp (TU 1019, o55-ndnet-8): Facebook sign-in (libSceNpSns /
// libSceNpSnsFacebookDialog), Graph API requests through http.cpp, NP id lookup of the
// friends through a 'facebook-server' TCP connection, and multipart uploads.  Class
// names UNRESOLVED; 'nameA && nameB' / 'CompareFacebookFriends' are the only assert texts.
// ---------------------------------------------------------------------------
// libSceNpSns / libSceNpSnsFacebookDialog / libSceNpUtility (lookup) imports: SDK, declared
// only.  Names NID-verified; prototypes from the call sites in TU 1019; struct names are
// placeholders, sizes from the memset / size fields written before each call.
struct Unk_NpSnsFacebookAccessTokenParam {     // 0x438 bytes [V 0x98b20f]
    uint64_t size;            // +0x00 [V] 0x438
    int32_t  userId;          // +0x08 [V] sub_09a6dd0()
    uint32_t pad_0c;
    uint64_t fbAppId;         // +0x10 [V] _Stoull(net info vf_a0(), 10)
    char     permissions[0x420];   // +0x18 [V] "" or the publish permissions
};
struct Unk_NpSnsFacebookAccessTokenResult {    // 0x1030 bytes [V 0x98b258]
    uint64_t expiration;      // +0x00 [V] seconds, added to the current time
    char     accessToken[0x1028];  // +0x08 [V] copied with strncpy(.., 0x100)
};
struct Unk_NpSnsFacebookDialogParam {          // 0x498 bytes [V 0x98b3f8]
    uint64_t baseSize;        // +0x00 [V] 0x30 (common dialog base parameter)
    uint8_t  pad_08[0x24];
    uint32_t magic;           // +0x2c [V] (uint32)&param + 0xc0d1a109
    uint64_t size;            // +0x30 [V] 0x498
    int32_t  field_38;        // +0x38 [V] 0
    uint32_t pad_3c;
    Unk_NpSnsFacebookAccessTokenParam fbParam;   // +0x40 [V] size 0x438 at +0x40
    uint8_t  pad_478[0x20];
};
struct Unk_NpSnsFacebookDialogResult {         // 0x1058 bytes [V 0x98b4dd]
    Unk_NpSnsFacebookAccessTokenResult token;  // +0x0000 [V]
    int32_t  result;          // +0x1030 [V] 0 = signed in
    uint8_t  pad_1034[0x24];
};
extern "C" {
int32_t sceNpSnsFacebookCreateRequest(void);
int32_t sceNpSnsFacebookDeleteRequest(int32_t reqId);
int32_t sceNpSnsFacebookAbortRequest(int32_t reqId);
int32_t sceNpSnsFacebookGetAccessToken(int32_t reqId, const Unk_NpSnsFacebookAccessTokenParam *param,
                                       Unk_NpSnsFacebookAccessTokenResult *result);
int32_t sceNpSnsFacebookDialogInitialize(void);
int32_t sceNpSnsFacebookDialogTerminate(void);
int32_t sceNpSnsFacebookDialogOpen(const Unk_NpSnsFacebookDialogParam *param);
int32_t sceNpSnsFacebookDialogUpdateStatus(void);      // 3 = finished [V 0x98b4cf]
int32_t sceNpSnsFacebookDialogGetResult(Unk_NpSnsFacebookDialogResult *result);
int32_t sceNpLookupCreateTitleCtx(const Unk_NpId *selfNpId);   // only rdi set [V 0x98ad2d]
int32_t sceNpLookupDeleteTitleCtx(int32_t titleCtxId);
int32_t sceNpLookupCreateRequest(int32_t titleCtxId);
int32_t sceNpLookupDeleteRequest(int32_t reqId);
int32_t sceNpLookupNpId(int32_t reqId, const char *onlineId, Unk_NpId *npId, void *option);
// libc imports used by TU 1019 that unk/../compat does not declare (strtoull's
// implementation and the reentrant strtok).  PROPOSAL: move to compat/ (out of scope here).
unsigned long long _Stoull(const char *s, char **end, int base);
char *strtok_r(char *s, const char *delim, char **save);
}

// http.cpp (TU 1022, not reconstructed).  Data callback: (ctx, data, len) for each
// received chunk, then (ctx, NULL, 0) once [V 0x990b02]; facebook.cpp's return the length.
typedef int32_t (*Unk_HttpDataFn)(void *ctx, const char *data, int32_t len);
// INFERRED: a2 is stored as a qword by sub_0990870 (+0x13c0); every caller passes NULL.
int32_t sub_0990a90(const char *url, const void *a2, Unk_HttpDataFn fn, void *ctx);   // 0x990a90 GET
// Upload body source handed to sub_0991d50 (vtables 0x14e98d0 / 0x14e9900 in TU 1019,
// four slots each; slot +0x18 is shared, 0x98dda0).  Member names UNRESOLVED.
class Unk_HttpUploadSource {
public:
    virtual const char *vf_00(uint64_t offset, uint64_t *pSize) = 0;   // next body chunk
    virtual int32_t vf_08(const char *data, int32_t len) = 0;          // response text
    virtual int32_t vf_10() = 0;
    virtual int32_t vf_18();                                           // 0x98dda0 returns 0 (TU 1019)
    int32_t m_size;     // +0x08 [V 0x98d431] total body size
};
int32_t sub_0991d50(Unk_HttpUploadSource *pSource, const char *url);   // 0x991d50 POST
// TU 1020 (no source path, not reconstructed): up to 16 (name, value) form fields.
struct Unk_HttpFormField {
    const char *name;     // +0x00 [V 0x98e01d]
    const char *value;    // +0x08 [V 0x98e022]
};
struct Unk_HttpForm {
    int32_t           count;      // +0x00 [V] at most 16
    uint32_t          pad_04;
    Unk_HttpFormField fields[16]; // +0x08 [V]
};
void sub_098e000(Unk_HttpForm *pForm);                                         // 0x98e000 clear
void sub_098e010(Unk_HttpForm *pForm, const char *name, const char *value);    // 0x98e010 add
// TU 1476 (tu_1476.cpp): 16-byte digest of (data, size); callers read it as two qwords.
bool sub_0c68570(const void *data, uint32_t size, uint8_t *digest);   // 0xc68570
// Game flow.cpp (TU 409, not reconstructed): the flow object's +0x1df8 is non-zero [V 0x3b9ef3].
bool sub_03b9ee0();
// TU 1410 (no source path, not reconstructed): >= 0 when the NP id's online id is in
// the table at 0x1a92210 (0x250-byte records) [V 0xc0d9b0].
int32_t sub_0c0d9b0(const Unk_NpId *pNpId);

// One friend (0x30 bytes, new[] with a constructor that clears all but +0x20) [V 0x98aaf0].
struct Unk_FacebookFriend {
    Unk_FacebookFriend() : m_id(0), m_name(NULL), field_10(0), field_14(0), field_18(0), m_pNpId(NULL) {}
    Unk_NpId *GetNpId() const;                             // 0x98a960
    uint64_t  m_id;        // +0x00 [V] Facebook user id ('id', _Stoull)
    char     *m_name;      // +0x08 [V] 'nameA' / 'nameB' of the comparator; in the name pool
    int32_t   field_10;    // +0x10 [V] first sort key (descending); 0 when added
    uint32_t  field_14;    // +0x14 cleared by the constructor
    uint64_t  field_18;    // +0x18 cleared by the constructor
    bool      field_20;    // +0x20 [V] sub_0c0d9b0(npid) >= 0
    Unk_NpId *m_pNpId;     // +0x28 [V] new(0x24) on a successful lookup
};
struct Unk_FacebookServer {    // 16 bytes [V 0x98ac46]
    const char *host;      // +0x00 [V] sub_09a8900 host
    int32_t     port;      // +0x08 [V]
    uint32_t    pad_0c;
};
typedef int32_t (*Unk_FacebookFriendCmp)(const Unk_FacebookFriend *a, const Unk_FacebookFriend *b);
// QuickSort instance (corelib/util/bigsort.h) for friends [V 0x98c3a0].
void sub_098c3a0(Unk_FacebookFriend *arr, int32_t n, Unk_FacebookFriendCmp cmp, int32_t *istack,
                 uint32_t bufferSize);
int32_t CompareFacebookFriends(const Unk_FacebookFriend *a, const Unk_FacebookFriend *b);  // 0x98c950 [N]

// The Facebook object, g_16e45e0 (0x1f0 bytes; ends at g_16e47d0).
class alignas(16) Unk_Facebook {
public:
    Unk_Facebook();                                                     // 0x98a970
    int32_t sub_098aa10();                                              // 0x98aa10 abort
    int32_t sub_098aa90(int32_t maxFriends);                            // 0x98aa90 init
    int32_t sub_098abb0();                                              // 0x98abb0 shut down
    int32_t sub_098ac30(const char *host, int32_t port);                // 0x98ac30 add server
    int32_t sub_098ac60();                                              // 0x98ac60 look up NP ids
    Unk_FacebookFriend *sub_098b030(int32_t i);                         // 0x98b030 friend i
    int32_t sub_098b060(Unk_FacebookFriend *pFriend, const Unk_NpId *pNpId);   // 0x98b060 set NP id
    int32_t sub_098b0a0(void *p);                                       // 0x98b0a0 (GameInitInternal)
    int32_t sub_098b1d0(bool silent);                                   // 0x98b1d0 sign in
    int32_t sub_098b630();                                              // 0x98b630 fetch 'me'
    int32_t sub_098b8b0();                                              // 0x98b8b0 fetch friends
    int32_t sub_098bc20(int32_t mode);                                  // 0x98bc20 start sign-in thread
    int32_t sub_098bcb0();                                              // 0x98bcb0 silent sign-in
    const char *sub_098bcf0();                                          // 0x98bcf0 access token or NULL
    int32_t sub_098c090(uint64_t id, const char *name);                 // 0x98c090 add friend
    bool    sub_098c130(uint64_t id);                                   // 0x98c130 has friend
    Unk_FacebookFriend *sub_098c170(uint64_t id);                       // 0x98c170 friend by id
    Unk_FacebookFriend *sub_098c1b0(uint32_t sid);                      // 0x98c1b0 friend by online-id sid
    int32_t sub_098c240();                                              // 0x98c240 leading friends with NP id
    int32_t sub_098c280();                                              // 0x98c280 ... and not field_20
    int32_t sub_098c2d0();                                              // 0x98c2d0 refresh and sort
    int32_t sub_098ca10();                                              // 0x98ca10 shuffle
    void    sub_098cbd0();                                              // 0x98cbd0 clear own id
    int32_t sub_098ccd0(int64_t userId, int32_t offset, char *pOutUrl); // 0x98ccd0 photo url
    int32_t sub_098d070(const char *path, const char *title, const char *description);  // 0x98d070 video upload
    int32_t sub_098d490(const struct Unk_FacebookPost *pPost);         // 0x98d490 feed / photo post
    int32_t sub_098d8f0(const struct Unk_FacebookPost *pPost);         // 0x98d8f0 photo upload

    void               *field_00;      // +0x000 [V 0x98b0cd] set by sub_098b0a0
    int32_t             m_numServers;  // +0x008 [V] at most 16
    uint32_t            pad_00c;
    Unk_FacebookServer *m_servers;     // +0x010 [V] new[0x100]
    char                m_token[0x100];   // +0x018 [V] access token
    float               m_tokenExpiry; // +0x118 [V] seconds since start
    int32_t             m_numFriends;  // +0x11c [V]
    int32_t             m_maxFriends;  // +0x120 [V]
    uint32_t            pad_124;
    Unk_FacebookFriend *m_friends;     // +0x128 [V]
    int32_t             m_namesUsed;   // +0x130 [V]
    int32_t             m_namesSize;   // +0x134 [V] maxFriends * 32
    char               *m_names;       // +0x138 [V]
    bool                field_140;     // +0x140 [V] set when sign-in is unavailable / aborted
    uint8_t             pad_141[7];
    uint64_t            m_myId;        // +0x148 [V] 'me' id
    char                m_myName[0x80];   // +0x150 [V] 'me' name
    alignas(16) uint64_t m_thread[2];  // +0x1d0 [V] Unk_Thread (thread-ps4.h) 'Facebook SignIn'
    bool                field_1e0;     // +0x1e0 [V] silent flag of the thread's sign-in
    uint8_t             pad_1e1[3];
    int32_t             field_1e4;     // +0x1e4 [V] mode (1: ask for publish permissions)
    bool                field_1e8;     // +0x1e8 [V] abort requested
};
// Graph API post (pointers; NULL = not sent) [V 0x98d4e2..0x98d5d7].
struct Unk_FacebookPost {
    const char *message;   // +0x00 'message'
    const char *link;      // +0x08 'link'
    const char *name;      // +0x10 'name'
    const char *caption;   // +0x18 'caption' (sent as 'name' by sub_098d8f0)
    const char *picture;   // +0x20 'picture'
    const char *actions;   // +0x28 'actions'
    const char *source;    // +0x30 'source' (a file path for sub_098d8f0)
};
extern Unk_Facebook g_16e45e0;     // lea + load [V 0x98ad32]
extern int32_t      g_16e47d0;     // sceNpSnsFacebook request id [V 0x98b1ff]
extern bool         g_1520b50;     // .data; posting enabled [V 0x98d867]
const char *sub_098aa50();         // 0x98aa50 net info vf_a0 (app id text)
const char *sub_098aa70();         // 0x98aa70 32-hex-digit literal
const char *sub_098aa80();         // 0x98aa80 32-hex-digit literal
void       *sub_098b0f0(void *arg);   // 0x98b0f0 sign-in thread entry

// ---- play-4 ----
// 0xc058c0 is the function in slot +0x20 above; its direct caller 0x679f9f passes the object to
// update in rsi [V] (the slot's declaration has no second argument: proposal, retype vf_20).
void sub_0c058c0(Unk_NetSimpleSnapshot *pSnapshot, NdGameObject *pObject);
// ---- end play-4 ----

extern "C" int sceNetCtlGetState(int* state); // libSceNetCtl, [V] 0x31ecf1

int sub_09958b0(Unk_1520b80* self, void* item, int value); // [I] 0x322b57

// [V 0x361390] slot 0x38 is invoked with all zeroes except argument four.
// Argument meanings unresolved. See also TU 1045 for the invitation counter.
struct Unk_16f12a0
{
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_38(uintptr_t, uintptr_t, uintptr_t, int, uintptr_t,
                       uintptr_t, uintptr_t, uintptr_t, uintptr_t);
};
extern Unk_16f12a0 *g_16f12a0, *g_16f12a8;
int sub_09ab530(uint32_t* p);

bool sub_0995ef0(Unk_1520b80*); // [I] 0x30db02

int sub_09958e0(Unk_1520b80* self);  // returns 0 (xor eax,eax) // 0x40ee00
