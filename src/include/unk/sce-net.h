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
