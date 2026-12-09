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
