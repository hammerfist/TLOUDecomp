// Reconstruction of TU 1520 (0xc82fe0..0xc84077, 34 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/socket-ps4.cpp
//
// Thin wrapper over libSceNet / libScePosix sockets: an endpoint type
// (Unk_NetAddress), a socket object (Unk_SocketData: handle, flag byte, lazily
// created epoll id), error strings for BSD errno values, blocking send/receive
// loops built on an epoll-based Select, name resolution, byte-order helpers.
//
// Names: only those with an assert / __FUNCTION__ string are used
// (InitializeNetwork, ShutdownNetwork, CreateSocket, SetSocketOption,
// GetSocketOption, Receive, ReceiveFrom, Select, ResolveAddressByName).
// Everything else keeps its sub_ name; roles are in the comments and DB notes.

#include <stdio.h>
#include <string.h>

#include "unk/startup.h"
#include "unk/sce-net.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/socket-ps4.cpp";

static const int kInvalidSocket = -1;   // name from assert text; value from the compare

char g_1b76420[0x20];   // dotted-quad buffer of sub_0c83020
char g_1b76440[0x70];   // "Error %d" buffer (size UNRESOLVED: next known object 0x1b764b0)

// BSD errno values tested in this file (FreeBSD numbering, verified by the
// message table at 0x14f4ad0 indexed by errno - 4).
enum {
    kEINTR = 4, kEAGAIN = 35, kEALREADY = 37, kEMSGSIZE = 40, kEISCONN = 56,
};

// @func 0x00c82fe0
// Clears an endpoint.
void sub_0c82fe0(Unk_NetAddress *addr)
{
    addr->ip = 0;
    addr->port = 0;
}

// @func 0x00c82ff0
// Endpoint from four address bytes (a.b.c.d) and a port. The 32-bit value is
// sign-extended into the 64-bit slot (movsxd), i.e. it was an int expression.
// The bytes are uint8_t parameters (zero-extended by the caller): with int
// parameters clang 3.8.1 reassociates the ORs differently.
void sub_0c82ff0(Unk_NetAddress *addr, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port)
{
    addr->ip = (int64_t)(int)((a << 24) | (b << 16) | (c << 8) | d);
    addr->port = port;
}

// @func 0x00c83010
// Endpoint from a host-order address and a port.
void sub_0c83010(Unk_NetAddress *addr, uint64_t ip, uint16_t port)
{
    addr->ip = ip;
    addr->port = port;
}

// @func 0x00c83020
// Formats the low 32 bits of the address as "a.b.c.d" into a static buffer.
const char *sub_0c83020(const Unk_NetAddress *addr)
{
    uint32_t ip = (uint32_t)addr->ip;
    snprintf(g_1b76420, sizeof(g_1b76420), "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 0xff,
             (ip >> 8) & 0xff, ip & 0xff);
    return g_1b76420;
}

// @func 0x00c83070
// Returns its argument unchanged. No callers. UNRESOLVED: identity and type
// (64-bit value or pointer).
uint64_t sub_0c83070(uint64_t value)
{
    return value;
}

// @func 0x00c83080
// Socket object init: handle = kInvalidSocket, flag byte = 0 (epoll untouched).
void sub_0c83080(Unk_SocketData *sock)
{
    sock->nativeHandle = kInvalidSocket;
    *(uint8_t *)((char *)sock + 4) = 0;
}

// @func 0x00c83090
// True when the socket holds a handle.
bool sub_0c83090(const Unk_SocketData *sock)
{
    return sock->nativeHandle != kInvalidSocket;
}

// @func 0x00c830a0
// Name: assert function string 'SetSocketOption' (line 0x11b, expression
// 'false', message 'Unsupported socket option').
// Option ids 0..9 (jump table 0x119bf6c); constants are libSceNet SOL_SOCKET
// (0xffff) option numbers. Returns the setsockopt result, 0 after the assert.
// INFERRED: 0x1200 = non-blocking I/O, 0x1105/0x1106 = send/receive timeout in
// microseconds, 0x20000 / 0x40000 = crypto / signature options (PS4 values,
// not confirmable from the image).
// UNRESOLVED: options 6 and 7 map to 0x1002 / 0x1001 here, but
// GetSocketOption maps 6 / 7 to 0x1001 / 0x1002 (swapped); recorded as is.
int SetSocketOption(Unk_SocketData *sock, uint32_t option, int value)
{
    int fd = sock->nativeHandle;
    int v;
    int ret;
    switch (option) {
    case 0:
        v = value != 0;
        ret = setsockopt(fd, 0xffff, 0x1200, &v, 4);
        sock->nonBlocking = v != 0;
        return ret;
    case 1:
        v = value;
        return setsockopt(fd, 0xffff, 4, &v, 4);        // SO_REUSEADDR
    case 2:
        v = value;
        return setsockopt(fd, 0xffff, 0x20, &v, 4);     // SO_BROADCAST
    case 3:
        v = value != 0;
        return setsockopt(fd, 6, 1, &v, 4);             // TCP_NODELAY
    case 4:
    case 5:
        v = value * 1000000;
        return setsockopt(fd, 0xffff, 0x1105 + (option != 4), &v, 4);
    case 6:
        v = value;
        return setsockopt(fd, 0xffff, 0x1002, &v, 4);
    case 7:
        v = value;
        return setsockopt(fd, 0xffff, 0x1001, &v, 4);
    case 8:
        v = value;
        ret = setsockopt(fd, 0xffff, 0x20000, &v, 4);
        sock->useCrypto = value != 0;
        return ret;
    case 9:
        v = value;
        ret = setsockopt(fd, 0xffff, 0x40000, &v, 4);
        sock->useSig = value != 0;
        return ret;
    default:
        RECON_ASSERTF(false, "false", kThisFile, "SetSocketOption", 0x11b,
                      "Unsupported socket option");
        return 0;
    }
}

// @func 0x00c83270
// Name: assert function string 'GetSocketOption'. Options 6 / 7 read
// 0x1001 / 0x1002 into *outValue; options below 6 assert at line 0x130, above
// 7 at line 0x149; both return 0 without writing *outValue.
int GetSocketOption(Unk_SocketData *sock, uint32_t option, int *outValue)
{
    int fd = sock->nativeHandle;
    switch (option) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        RECON_ASSERTF(false, "false", kThisFile, "GetSocketOption", 0x130,
                      "Unsupported socket option");
        return 0;
    case 6: {
        int v = 0;
        uint32_t len = 4;
        int ret = getsockopt(fd, 0xffff, 0x1001, &v, &len);
        *outValue = v;
        return ret;
    }
    case 7: {
        int v = 0;
        uint32_t len = 4;
        int ret = getsockopt(fd, 0xffff, 0x1002, &v, &len);
        *outValue = v;
        return ret;
    }
    default:
        RECON_ASSERTF(false, "false", kThisFile, "GetSocketOption", 0x149,
                      "Unsupported socket option");
        return 0;
    }
}

// @func 0x00c833a0
// Current network errno.
int sub_0c833a0(void)
{
    return *sceNetErrnoLoc();
}

// @func 0x00c83410
// Message for a BSD errno value; unknown values are formatted as "Error %d"
// into a static buffer. The original compiled the switch into the pointer
// table 0x14f4ad0 (index errno - 4) guarded by the bit mask 0x337fc03f80140601.
const char *sub_0c83410(int err)
{
    switch (err) {
    case 4:  return "Interrupted function call";
    case 13: return "Permission denied";
    case 14: return "Bad address";
    case 22: return "Invalid argument";
    case 24: return "Too many open files";
    case 35: return "Resource temporarily unavailable (EWOULDBLOCK, EAGAIN)";
    case 36: return "Operation now in progress";
    case 37: return "Operation already in progress";
    case 38: return "Socket operation on nonsocket";
    case 39: return "Destination address required";
    case 40: return "Message too long";
    case 41: return "Protocol wrong type for socket";
    case 50: return "Network is down";
    case 51: return "Network is unreachable";
    case 52: return "Network dropped connection on reset";
    case 53: return "Software caused connection abort";
    case 54: return "Connection reset by peer";
    case 55: return "No buffer space available";
    case 56: return "Socket is already connected";
    case 57: return "Socket is not connected";
    case 58: return "Cannot send after socket shutdown";
    case 60: return "Connection timed out";
    case 61: return "Connection refused";
    case 64: return "Host is down";
    case 65: return "No route to host";
    default:
        sprintf(g_1b76440, "Error %d", err);
        return g_1b76440;
    }
}

// @func 0x00c833b0
// Message for the current network errno (sub_0c83410 inlined).
const char *sub_0c833b0(void)
{
    return sub_0c83410(*sceNetErrnoLoc());
}

// @func 0x00c83470
// Bind: sets SO_REUSEADDR (value -1) and binds to the endpoint with
// sceNetBind; the virtual-port field is always 0x0100 here.
int sub_0c83470(Unk_SocketData *sock, const Unk_NetAddress *addr)
{
    int fd = sock->nativeHandle;
    int on = -1;
    setsockopt(fd, 0xffff, 4, &on, 4);
    Unk_SockaddrIn sa;
    memset(&sa, 0, sizeof(sa));
    sa.family = 2;
    sa.port = __builtin_bswap16(addr->port);
    sa.addr = __builtin_bswap32((uint32_t)addr->ip);
    sa.vport = 0x100;
    return sceNetBind(fd, &sa, sizeof(sa));
}

// @func 0x00c834f0
// Listen.
int sub_0c834f0(Unk_SocketData *sock, int backlog)
{
    return sceNetListen(sock->nativeHandle, backlog);
}

// @func 0x00c83500
// Accept: on success fills *client (handle, flags 0) and, if given, the peer
// endpoint (address zero-extended), returns 0; otherwise returns the errno.
int sub_0c83500(Unk_SocketData *sock, Unk_SocketData *client, Unk_NetAddress *peer)
{
    // Q14: fetch the listening descriptor before setting the address length.
    const auto listener = sock->nativeHandle;
    Unk_SockaddrIn sa;
    uint32_t len = sizeof(sa);
    int fd = accept(listener, &sa, &len);
    if (fd > 0) {
        if (peer) {
            // Q14: convert both address components before writing either output field.
            const auto ip = __builtin_bswap32(sa.addr);
            const auto port = __builtin_bswap16(sa.port);
            peer->ip = ip;
            peer->port = port;
        }
        client->nativeHandle = fd;
        *(uint8_t *)((char *)client + 4) = 0;
        return 0;
    }
    return *sceNetErrnoLoc();
}

// @func 0x00c83560
// Connect with sceNetConnect; failures other than EAGAIN, EALREADY and
// EISCONN print the errno message with puts. Returns the connect result.
int sub_0c83560(Unk_SocketData *sock, const Unk_NetAddress *addr)
{
    Unk_SockaddrIn sa;
    memset(&sa, 0, sizeof(sa));
    sa.family = 2;
    sa.port = __builtin_bswap16(addr->port);
    sa.addr = __builtin_bswap32((uint32_t)addr->ip);
    sa.vport = 0;
    int ret = sceNetConnect(sock->nativeHandle, &sa, sizeof(sa));
    if (ret < 0) {
        int err = *sceNetErrnoLoc();
        if (!(err == kEAGAIN || err == kEALREADY || err == kEISCONN))
            puts(sub_0c83410(err));
    }
    return ret;
}

// @func 0x00c83620
// shutdown(handle, how); prints the errno message on failure.
int sub_0c83620(Unk_SocketData *sock, int how)
{
    int ret = shutdown(sock->nativeHandle, how);
    if (ret != 0)
        puts(sub_0c83410(*sceNetErrnoLoc()));
    return ret;
}

// Send flags from the socket's flag byte (bit1 -> 0x80, bit2 -> 0x100000,
// bit3 -> 0x200000).
static inline int SendFlags(const Unk_SocketData *sock)
{
    return (sock->nonBlocking ? 0x80 : 0) | (sock->useCrypto ? 0x100000 : 0) | (sock->useSig ? 0x200000 : 0);
}

// @func 0x00c83690
// Send with sceNetSend; a negative result is printed as "Error: %d\n" (negated).
int sub_0c83690(Unk_SocketData *sock, const void *buf, size_t len)
{
    int flags = SendFlags(sock);   // Q14: flags read before the handle, as the original loads them
    int ret = sceNetSend(sock->nativeHandle, buf, len, flags);
    if (ret < 0)
        printf("Error: %d\n", -ret);
    return ret;
}

// @func 0x00c836e0
// Name: assert function string 'Receive' (expression '0', line 0x22b).
// Returns the byte count, -2 when the peer closed (0 bytes), 0 on EINTR /
// EAGAIN, -1 on other errors (EMSGSIZE additionally asserts).
int Receive(Unk_SocketData *sock, void *buf, size_t len)
{
    const int flags = sock->nonBlocking ? 0x80 : 0;   // Q14: flags read before the handle
    int ret = sceNetRecv(sock->nativeHandle, buf, len, flags);
    if (ret < 0) {
        int err = *sceNetErrnoLoc();
        if (err == kEINTR || err == kEAGAIN)
            return 0;
        if (err == kEMSGSIZE)
            RECON_ASSERT_FAIL("0", kThisFile, "Receive", "", 0x22b);
        return -1;
    }
    return ret == 0 ? -2 : ret;
}

// @func 0x00c83760
// SendTo: posix sendto for normal sockets, sceNetSendto (sin_len 0x10,
// vport 0x0100) for P2P sockets. Returns the send result.
int sub_0c83760(Unk_SocketData *sock, const void *buf, size_t len, const Unk_NetAddress *to)
{
    int flags = SendFlags(sock);
    int handle = sock->nativeHandle;
    uint64_t ip = to->ip;
    uint16_t port = to->port;
    if (!sock->isP2P) {
        Unk_SockaddrIn sa;
        memset(&sa, 0, sizeof(sa));
        sa.family = 2;
        sa.addr = __builtin_bswap32((uint32_t)ip);
        sa.port = __builtin_bswap16(port);
        return sendto(handle, buf, len, flags, &sa, sizeof(sa));
    }
    Unk_SockaddrIn sa;
    memset(&sa, 0, sizeof(sa));
    sa.len = 0x10;
    sa.family = 2;
    sa.addr = __builtin_bswap32((uint32_t)ip);
    sa.port = __builtin_bswap16(port);
    sa.vport = 0x100;
    return sceNetSendto(handle, buf, len, flags, &sa, sizeof(sa));
}

// @func 0x00c83800
// Name: assert function string 'ReceiveFrom' (expression '0', line 0x2ad).
// Like Receive, but fills *from (address zero-extended) when bytes arrived;
// only a result of exactly -1 is treated as an error, other negative values
// are returned unchanged.
int ReceiveFrom(Unk_SocketData *sock, void *buf, size_t len, Unk_NetAddress *from)
{
    int flags = sock->nonBlocking ? 0x80 : 0;
    Unk_SockaddrIn sa;
    uint32_t saLen;
    int ret;
    if (!sock->isP2P) {
        memset(&sa, 0, sizeof(sa));
        sa.family = 2;
        sa.addr = 0;
        sa.port = 0;
        saLen = sizeof(sa);
        ret = recvfrom(sock->nativeHandle, buf, len, flags, &sa, &saLen);
    } else {
        memset(&sa, 0, sizeof(sa));
        sa.family = 2;
        sa.addr = 0;
        sa.port = 0;
        sa.vport = 0;
        sa.len = 0x10;
        saLen = sizeof(sa);
        ret = sceNetRecvfrom(sock->nativeHandle, buf, len, flags, &sa, &saLen);
    }
    if (ret > 0) {
        from->ip = __builtin_bswap32(sa.addr);
        from->port = __builtin_bswap16(sa.port);
    }
    if (ret == 0)
        return -2;
    if (ret != -1)
        return ret;
    int err = *sceNetErrnoLoc();
    if (err == kEINTR || err == kEAGAIN)
        return 0;
    if (err == kEMSGSIZE)
        RECON_ASSERT_FAIL("0", kThisFile, "ReceiveFrom", "", 0x2ad);
    return -1;
}

// @func 0x00c83910
// Sends the whole buffer: repeats sub_0c83690 (inlined) and waits with
// Select(sock, -1, 6) between partial sends. EAGAIN counts as 0 bytes; any
// other error returns the send result; Select bit 2 returns -1. Returns the
// total sent (truncated to int).
int sub_0c83910(Unk_SocketData *sock, const void *buf, size_t len)
{
    size_t total = 0;
    for (;;) {
        int n = sub_0c83690(sock, (const char *)buf + total, len - total);
        if (n < 0) {
            if (*sceNetErrnoLoc() != kEAGAIN)
                return n;
            n = 0;
        }
        total += n;
        if (total >= len)
            return (int)total;
        if (Select(sock, -1, 6) & 4)
            return -1;
    }
}

// @func 0x00c839f0
// Name: assert function string 'Select' (expression 'pSocketData', line 0x30c).
// Creates the socket's epoll ("socket_epoll") on first use and registers the
// handle for events 0xb, then waits up to timeoutMs (x1000 for the API).
// Returns a mask: bits 0-1 = returned events & requested & 3, plus bit 2 when
// requested and the error event (0x8) fired; 0 on timeout; the negative wait
// result after printing "Error code: %d\n".
// UNRESOLVED: the creation path reloads handle and flag word before the call
// and stores them back afterwards (a whole-struct write in the source?).
int Select(Unk_SocketData *pSocketData, int timeoutMs, uint32_t events)
{
    RECON_ASSERT(pSocketData, "pSocketData", kThisFile, "Select", 0x30c);
    int ep = pSocketData->epoll;
    Unk_EpollEvent ev;
    if (ep == -1) {
        Unk_SocketData copy = *pSocketData;
        ep = sceNetEpollCreate("socket_epoll", 0);
        copy.epoll = ep;
        *pSocketData = copy;
        memset(&ev, 0, sizeof(ev));
        ev.events = 0xb;
        sceNetEpollControl(ep, 1, copy.nativeHandle, &ev);
    }
    int n = sceNetEpollWait(ep, &ev, 1, timeoutMs * 1000);
    if (n > 0) {
        uint32_t r = ev.events & events & 3;
        if (events & 4)
            r |= (ev.events >> 1) & 4;
        return (int)r;
    }
    if (n == 0)
        return 0;
    printf("Error code: %d\n", -n);
    return n;
}

// @func 0x00c83b10
// Receives exactly len bytes: repeats Receive (inlined) and waits with
// Select(sock, timeoutMs, 5) between partial reads. Negative Receive results
// are returned; Select bit 2 gives -1, no readable event gives -100.
int sub_0c83b10(Unk_SocketData *sock, void *buf, size_t len, int timeoutMs)
{
    size_t total = 0;
    for (;;) {
        int n = Receive(sock, (char *)buf + total, len - total);
        if (n < 0)
            return n;
        total += n;
        if (total >= len)
            return (int)total;
        int ev = Select(sock, timeoutMs, 5);
        if (ev & 4)
            return -1;
        if (!(ev & 1))
            return -100;
    }
}

// @func 0x00c83c10
// getpeername; returns true on success WITHOUT writing 'out' (the address is
// never formatted), otherwise copies "?.?.?.?" into out and returns false.
// UNRESOLVED: whether formatting code was compiled out in this build.
bool sub_0c83c10(Unk_SocketData *sock, char *out, size_t outSize)
{
    const int32_t handle = sock->nativeHandle;   // read before len is set [V]
    Unk_SockaddrIn sa;
    uint32_t len = sizeof(sa);
    if (getpeername(handle, &sa, &len) == 0)
        return true;
    strncpy(out, "?.?.?.?", outSize);
    return false;
}

// @func 0x00c83c60
// Name evidence: the function-name argument of the assert is the string
// 'InitializeNetwork'.  The local name 'ret' is from the assert text.
void InitializeNetwork(void)
{
    int ret = sceNetInit();
    if (!(ret == 0)) {   // SCE_OK == 0
        RECON_ASSERT_FAIL("ret == SCE_OK", kThisFile, "InitializeNetwork", "", 0x357);
    }
}

// @func 0x00c83cb0
// Name: assert function string 'ShutdownNetwork' (line 0x35f).
void ShutdownNetwork(void)
{
    int ret = sceNetTerm();
    if (!(ret == 0))
        RECON_ASSERT_FAIL("ret == SCE_OK", kThisFile, "ShutdownNetwork", "", 0x35f);
}

// @func 0x00c83d00
// Name: assert function string 'CreateSocket'.
// Socket types 0..3 map to sceNetSocket types {1, 2, 10, 6}; types 2 and 3 set
// the P2P flag (bit0). A switch on a signed int (movsxd index): clang turns it
// into the lookup table 0x119c3c8 and the bitmap 0x1010000 >> (type*8).
// An unsupported type asserts and falls back to type 1 without P2P. Type 0
// enables TCP_NODELAY. Returns 0, or -1 when sceNetSocket returns 0.
// UNRESOLVED: the failure test is 'handle == 0', not 'handle < 0'.
int CreateSocket(Unk_SocketData *sock, int type)
{
    RECON_ASSERT(sock->nativeHandle == kInvalidSocket, "nativeHandle == kInvalidSocket",
                 kThisFile, "CreateSocket", 0x367);
    int sceType;
    uint8_t p2p;
    switch (type) {
    case 0:
        sceType = 1;
        p2p = 0;
        break;
    case 1:
        sceType = 2;
        p2p = 0;
        break;
    case 2:
        sceType = 10;
        p2p = 1;
        break;
    case 3:
        sceType = 6;
        p2p = 1;
        break;
    default:
        RECON_ASSERTF(false, "false", kThisFile, "CreateSocket", 0x387,
                      "Unsupported socket type detected");
        sceType = 1;
        p2p = 0;
        break;
    }
    int fd = sceNetSocket("Socket", 2, sceType, 0);
    if (fd == 0)
        return -1;
    sock->nativeHandle = fd;
    *(uint8_t *)((char *)sock + 4) = p2p;
    sock->epoll = -1;
    if (type == 0) {
        int on = 1;
        setsockopt(fd, 6, 1, &on, 4);   // TCP_NODELAY
    }
    return 0;
}

// @func 0x00c83e40
// Close: destroys the epoll (even when it is -1), closes the handle, resets
// handle and flags. Returns close()'s result, 0 for an invalid socket.
int sub_0c83e40(Unk_SocketData *sock)
{
    int fd = sock->nativeHandle;
    if (fd == kInvalidSocket)
        return 0;
    sceNetEpollDestroy(sock->epoll);
    int ret = close(fd);
    sock->nativeHandle = kInvalidSocket;
    *(uint8_t *)((char *)sock + 4) = 0;
    return ret;
}

// @func 0x00c83e80
// Name: the string 'ResolveAddressByName' is passed as the name of the
// sceNet memory pool and resolver (most likely __FUNCTION__). Resolves host
// with a temporary 0x1000-byte pool; on success stores the address
// (sign-extended) and port, returns 0; otherwise -1 (failure of the lookup
// prints "unknown host %s (%d)\n" with the errno).
int ResolveAddressByName(Unk_NetAddress *out, const char *host, int port)
{
    int ret = -1;
    if (!out || !host)
        return ret;
    int pool = sceNetPoolCreate("ResolveAddressByName", 0x1000, 0);
    if (pool < 0)
        return ret;
    int rid = sceNetResolverCreate("ResolveAddressByName", pool, 0);
    ret = -1;
    if (rid >= 0) {
        // Q14: Match the stack alignment of this argument.
        alignas(8) uint32_t inAddr;
        ret = 0;
        if (sceNetResolverStartNtoa(rid, host, &inAddr, 0, 0, 0) >= 0) {
            out->ip = (int64_t)(int32_t)__builtin_bswap32(inAddr);
            out->port = port;
        } else {
            printf("unknown host %s (%d)\n", host, *sceNetErrnoLoc());
            ret = -1;
        }
        sceNetResolverDestroy(rid);
    }
    sceNetPoolDestroy(pool);
    return ret;
}

// @func 0x00c83f70
// Blocking connect with a 5 s send timeout (option 0x1105 = 5000000): posix
// connect; on EAGAIN waits with Select(sock, 0, 7) until writable (bit 1);
// on any other error or Select bit 2 the socket is closed (sub_0c83e40
// inlined). No return value.
void sub_0c83f70(Unk_SocketData *sock, const Unk_NetAddress *addr)
{
    if (!sock || sock->nativeHandle == kInvalidSocket)
        return;
    int fd = sock->nativeHandle;
    int timeoutUs = 5000000;
    setsockopt(fd, 0xffff, 0x1105, &timeoutUs, 4);
    Unk_SockaddrIn sa;
    memset(&sa, 0, sizeof(sa));
    sa.family = 2;
    sa.port = __builtin_bswap16(addr->port);
    sa.addr = __builtin_bswap32((uint32_t)addr->ip);
    if (connect(fd, &sa, sizeof(sa)) >= 0)
        return;
    if (*sceNetErrnoLoc() == kEAGAIN) {
        for (;;) {
            int ev = Select(sock, 0, 7);
            if (ev & 4)
                break;
            if (ev & 2)
                return;
        }
    }
    sub_0c83e40(sock);
}

// @func 0x00c84050
// 16-bit byte swap (host <-> network order).
uint16_t sub_0c84050(uint16_t v)
{
    return __builtin_bswap16(v);
}

// @func 0x00c84060
// 32-bit byte swap.
uint32_t sub_0c84060(uint32_t v)
{
    return __builtin_bswap32(v);
}

// @func 0x00c84070
// 64-bit byte swap.
uint64_t sub_0c84070(uint64_t v)
{
    return __builtin_bswap64(v);
}
