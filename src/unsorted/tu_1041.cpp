// tu_1041.cpp
//
// TU 1041 (0x9a7dd0..0x9a8ff1, 22 functions).  Reconstruction by o55-ndnet-5.
// No source-path string: the TU sits between ndlib/net/np-connection-manager-orbis.cpp
// (TU 1039) and ndlib/net/tasker-listener.cpp (TU 1042), starts with the ndlib per-TU
// helper pair and its only strings are 'recv() failed (errno=%d)\n' and the helpers'
// text, so it is an ndlib/net TU of unknown name.
//
// A socket endpoint over the socket-ps4.cpp wrappers (TU 1520), class Unk_9a7fb0 in
// unk/sce-net.h: UDP open / send to / receive from (used by the orbis connection manager),
// TCP listen / accept / connect / send / receive (connect and the stream calls used by the
// OTG connection manager), and a framed, keyed record protocol on top of the stream:
//   * 0x9a8900 connects, sends a 0x58-byte hello {0x11, 0, 0, big-endian rand(), 16
//     unwritten bytes, name[64]} and expects an 8-byte reply {0x22, ..., big-endian seq};
//     the rand() value keys the receive direction (+0x20), the reply the send one (+0x24).
//   * A record is a 0x14-byte header {0x33, pad, big-endian length, 16-byte digest} and the
//     payload padded to a multiple of 4.  The digest and the payload transform come from
//     TUs 1048 / 1049 (not reconstructed), keyed by the 16-byte constant g_1151670 and the
//     direction's sequence number, which advances by one per record.
//   * Records are queued into / taken from two 0x800-byte buffers allocated by the
//     http.cpp allocator (sub_098ee10) and pumped by 0x9a8a80.
// Every sub_0c84ff0(0x16, 1) / sub_0c84ff0(0x16, 0) pair is the remains of a stripped
// message on channel 0x16 (same pattern as np-connection-manager-otg.cpp): Unk_NetMsg.
// Close (0x9a82f0) is also inlined into every error path; the error paths of the stream
// calls shut the socket down (how = 2) before it, and Close shuts it down again.
#include "unk/nd-tu-statics.h"
#include "unk/msg.h"        // sub_0c84ff0
#include "unk/memory.h"     // sub_0c823f0 (Thread::SleepMs)
#include "unk/sce-net.h"    // Unk_9a7fb0, socket-ps4.cpp wrappers

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline void Unk_NetMsg()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// 16-byte key of the record protocol (.rodata, read only by this TU) [V] 0x1151670.
static const uint32_t g_1151670[4] = {0x12345678, 0x98765432, 0xabcdef88, 0x89abcdef};

// Record header (0x14 bytes, built on the stack and copied as 16 + 4 bytes).
struct Unk_9a7fb0Record {
    uint8_t  type;        // +0x00 0x33
    uint8_t  pad;         // +0x01 bytes appended to reach a multiple of 4
    uint16_t length;      // +0x02 payload length, big endian
    uint8_t  digest[16];  // +0x04 sub_09ac890 of the payload
};

// Hello sent by 0x9a8900 (0x58 bytes).
struct Unk_9a7fb0Hello {
    uint8_t  type;        // +0x00 0x11
    uint8_t  field_01;    // +0x01 0
    uint16_t field_02;    // +0x02 0
    uint32_t seq;         // +0x04 big endian
    uint8_t  field_08[16];// +0x08 not written (UNRESOLVED)
    char     name[64];    // +0x18
};

// Reply read by 0x9a8900 (8 bytes).
struct Unk_9a7fb0Reply {
    uint8_t  type;        // +0x00 0x22 accepted
    uint8_t  pad_01[3];
    uint32_t seq;         // +0x04 big endian
};

// @func 0x009a7dd0 sym=_ZL11sub_09a7dd0PcmPKcz
// @func 0x009a7e90 sym=_ZL11sub_09a7e90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a7dd0, sub_09a7e90)

// @func 0x009a7fb0 sym=_ZN10Unk_9a7fb0C2Ev
Unk_9a7fb0::Unk_9a7fb0()
{
    sub_0c83080(&m_sock.data);
    sub_0c82fe0(&m_addr);
    __builtin_memset(&field_28, 0, 2 * sizeof(Unk_9a7fb0Buffer));
}

// @func 0x009a7fe0 sym=_ZN10Unk_9a7fb0C2ERK16Unk_9a7fb0SocketRK14Unk_NetAddress
// No callers in the image.  The address test reads the argument again after the
// buffer clear (0x9a8029); the port comes from the copy.
Unk_9a7fb0::Unk_9a7fb0(const Unk_9a7fb0Socket &sock, const Unk_NetAddress &addr)
{
    sub_0c83080(&m_sock.data);
    sub_0c82fe0(&m_addr);
    m_sock = sock;
    m_addr.ip = addr.ip;
    m_addr.port = addr.port;
    __builtin_memset(&field_28, 0, 2 * sizeof(Unk_9a7fb0Buffer));
    if (addr.ip == 0x7f000001 || addr.ip == 0) {
        Unk_NetCtlInfo info;
        uint32_t ip;
        sceNetCtlGetInfo(14, &info);
        inet_pton(2, info.ip_address, &ip);
        Unk_NetAddress own;
        sub_0c83010(&own, ip, m_addr.port);
        m_addr.ip = own.ip;
        m_addr.port = own.port;
    }
}

// @func 0x009a80a0
bool Unk_9a7fb0::sub_09a80a0() const
{
    return sub_0c83090(&m_sock.data);
}

// @func 0x009a80b0
// A loopback (127.0.0.1) or unset address is replaced by the console's own IP address
// (sceNetCtlGetInfo code 14), keeping the port.
int32_t Unk_9a7fb0::sub_09a80b0()
{
    if (m_addr.ip == 0x7f000001 || m_addr.ip == 0) {
        Unk_NetCtlInfo info;
        uint32_t ip;
        sceNetCtlGetInfo(14, &info);
        inet_pton(2, info.ip_address, &ip);
        Unk_NetAddress own;
        sub_0c83010(&own, ip, m_addr.port);
        m_addr.ip = own.ip;
        m_addr.port = own.port;
    }
    return 0;
}

// @func 0x009a8140
// TCP socket (type 0), option 1 set, bound to g_119bf98:port and listening (backlog 12).
int32_t Unk_9a7fb0::sub_09a8140(int32_t port)
{
    if (CreateSocket(&m_sock.data, 0) < 0) {
        Unk_NetMsg();
        return -1;
    }
    int32_t err = SetSocketOption(&m_sock.data, 1, 1);
    Unk_NetMsg();
    if (err < 0)
        return -1;
    Unk_NetAddress addr;
    sub_0c83010(&addr, g_119bf98, port);
    if (sub_0c83470(&m_sock.data, &addr) < 0) {
        Unk_NetMsg();
        return -1;
    }
    if (sub_0c834f0(&m_sock.data, 12) < 0) {
        Unk_NetMsg();
        sub_09a82f0();
        return -1;
    }
    m_addr.ip = addr.ip;
    m_addr.port = addr.port;
    sub_09a80b0();
    return 0;
}

// @func 0x009a82f0
// Frees both buffers, clears the buffer fields, shuts the socket down (2) and closes it.
int32_t Unk_9a7fb0::sub_09a82f0()
{
    if (field_28.data != NULL)
        sub_098ee60(field_28.data);
    if (field_38.data != NULL)
        sub_098ee60(field_38.data);
    field_28.capacity = 0;
    field_28.size = 0;
    field_28.data = NULL;
    field_38.capacity = 0;
    field_38.size = 0;
    field_38.data = NULL;
    sub_0c83620(&m_sock.data, 2);
    sub_0c83e40(&m_sock.data);
    return 0;
}

// @func 0x009a8340
int32_t Unk_9a7fb0::sub_09a8340()
{
    int32_t events = Select(&m_sock.data, 0, 5);
    if (events < 0)
        return events;
    return events & 5;
}

// @func 0x009a8360
// Accepts a pending connection: true with the new socket in *client and its address in
// *peer.
int32_t Unk_9a7fb0::sub_09a8360(Unk_9a7fb0Socket *client, Unk_NetAddress *peer)
{
    int32_t events = Select(&m_sock.data, 0, 7);
    if (events > 0) {
        Unk_NetMsg();
        if (events & 1) {
            Unk_9a7fb0Socket sock;
            sub_0c83080(&sock.data);
            Unk_NetAddress addr;
            sub_0c82fe0(&addr);
            if (sub_0c83500(&m_sock.data, &sock.data, &addr) < 0) {
                Unk_NetMsg();
                return false;
            }
            peer->ip = addr.ip;
            peer->port = addr.port;
            Unk_NetMsg();
            *client = sock;
            return true;
        }
    }
    return false;
}

// Error path inlined into the stream calls: shut down (2), then Close (which shuts down
// again).
static inline int32_t Unk_9a7fb0Abort(Unk_9a7fb0 *ep)
{
    sub_0c83620(&ep->m_sock.data, 2);
    ep->sub_09a82f0();
    return -1;
}

// @func 0x009a8460
// TCP connect to host:port.  a3 sets option 3, a4 option 0 (= 1); options 5 and 4 are set
// to 10.  The connect is retried while the error is 36 or 37; 56 counts as connected.
int32_t Unk_9a7fb0::sub_09a8460(const char *host, uint16_t port, bool a3, bool a4)
{
    Unk_NetAddress addr;
    sub_0c82fe0(&addr);
    if (ResolveAddressByName(&addr, host, port) < 0)
        return -1;
    Unk_NetMsg();
    if (CreateSocket(&m_sock.data, 0) < 0) {
        Unk_NetMsg();
        return -1;
    }
    if (a3 && SetSocketOption(&m_sock.data, 3, 1) < 0)
        Unk_NetMsg();
    if (SetSocketOption(&m_sock.data, 5, 10) < 0 || SetSocketOption(&m_sock.data, 4, 10) < 0 ||
        (a4 && SetSocketOption(&m_sock.data, 0, 1) < 0)) {
        Unk_NetMsg();
        return Unk_9a7fb0Abort(this);
    }
    while (sub_0c83560(&m_sock.data, &addr) < 0) {
        int err = sub_0c833a0();
        if (err == 36 || err == 37)
            continue;
        if (err == 56)
            break;
        Unk_NetMsg();
        return Unk_9a7fb0Abort(this);
    }
    m_addr.ip = addr.ip;
    m_addr.port = addr.port;
    Unk_NetMsg();
    return 0;
}

// @func 0x009a8640
int32_t Unk_9a7fb0::sub_09a8640(const void *buf, uint32_t len, bool a3)
{
    SetSocketOption(&m_sock.data, 0, !a3);
    return sub_0c83690(&m_sock.data, buf, len);
}

// @func 0x009a8680
// Receive; without a3 an error 35 returns the (negative) result, any other error closes.
int32_t Unk_9a7fb0::sub_09a8680(void *buf, uint32_t len, bool a3)
{
    SetSocketOption(&m_sock.data, 0, !a3);
    int32_t n = Receive(&m_sock.data, buf, len);
    if (n < 0) {
        if (!a3 && sub_0c833a0() == 35)
            return n;
        printf("recv() failed (errno=%d)\n", sub_0c833a0());
        return Unk_9a7fb0Abort(this);
    }
    return n;
}

// @func 0x009a8740
// UDP socket (type 1) bound to g_119bf98:port.  Option 0 is set to 1, option 2 to 1 when
// a2, option 6 to a3 when non-zero (a failure there only reaches the message).
// The bind result is not tested: the test after it reads the last option result
// (original behaviour, kept).
int32_t Unk_9a7fb0::sub_09a8740(int32_t port, bool a2, int32_t a3)
{
    if (CreateSocket(&m_sock.data, 1) < 0)
        goto fail;
    int32_t err;
    err = SetSocketOption(&m_sock.data, 0, 1);
    if (err < 0)
        goto fail;
    if (a2) {
        err = SetSocketOption(&m_sock.data, 2, 1);
        if (err < 0)
            goto fail;
    }
    if (a3 != 0) {
        err = SetSocketOption(&m_sock.data, 6, a3);
        if (err < 0)
            Unk_NetMsg();
    }
    Unk_NetMsg();
    {
        Unk_NetAddress addr;
        sub_0c83010(&addr, g_119bf98, port);
        sub_0c83470(&m_sock.data, &addr);
        if (err < 0)
            goto fail;
        m_addr.ip = addr.ip;
        m_addr.port = addr.port;
    }
    sub_09a80b0();
    return 0;

fail:
    Unk_NetMsg();
    return -1;
}

// @func 0x009a88e0
int32_t Unk_9a7fb0::sub_09a88e0(const void *buf, uint32_t len, const Unk_NetAddress *to)
{
    return sub_0c83760(&m_sock.data, buf, len, to);
}

// @func 0x009a88f0
int32_t Unk_9a7fb0::sub_09a88f0(void *buf, uint32_t len, Unk_NetAddress *from)
{
    return ReceiveFrom(&m_sock.data, buf, len, from);
}

// @func 0x009a8900
// Connects (sub_09a8460(host, port, 1, 0)) and exchanges the hello: the name must be
// shorter than 64 characters.  Returns 0 when the reply type is 0x22.
int32_t Unk_9a7fb0::sub_09a8900(const char *host, uint16_t port, const char *name)
{
    if (strlen(name) > 0x3f)
        return -1;
    int32_t n = sub_09a8460(host, port, true, false);
    if (n < 0)
        return n;

    Unk_9a7fb0Hello hello;
    field_20 = rand();
    hello.type = 0x11;
    hello.field_01 = 0;
    hello.field_02 = 0;
    hello.seq = __builtin_bswap32(field_20);
    strcpy(hello.name, name);
    n = sub_09a8640(&hello, sizeof(hello), true);
    if (n <= 0) {
        sub_09a82f0();
        return n;
    }
    Unk_9a7fb0Reply reply;
    n = sub_09a8680(&reply, sizeof(reply), true);
    if (n <= 0) {
        sub_09a82f0();
        return n;
    }
    if (reply.type == 0x22) {
        field_24 = __builtin_bswap32(reply.seq);
        return 0;
    }
    sub_09a82f0();
    return -1;
}

// @func 0x009a8a80
// When readable, appends to the receive buffer (allocated on first use); then sends what
// the send buffer holds and moves the rest to its front (memcpy on overlapping memory,
// original).  Errors shut down and close the socket and return -1.
int32_t Unk_9a7fb0::sub_09a8a80()
{
    if (sub_09a8340() > 0) {
        if (field_28.data == NULL) {
            field_28.capacity = 0x800;
            field_28.size = 0;
            field_28.data = (uint8_t *)sub_098ee10(0x800);
        }
        uint8_t *dst = field_28.data + field_28.size;
        int32_t room = field_28.capacity - field_28.size;
        SetSocketOption(&m_sock.data, 0, 1);
        int32_t n = Receive(&m_sock.data, dst, room);
        if (n < 0) {
            Unk_NetMsg();
            return Unk_9a7fb0Abort(this);
        }
        field_28.size += n;
    }
    if (field_38.data != NULL && field_38.capacity != 0 && field_38.size != 0) {
        SetSocketOption(&m_sock.data, 0, 1);
        int32_t n = sub_0c83690(&m_sock.data, field_38.data, field_38.size);
        if (n < 0) {
            Unk_NetMsg();
            return Unk_9a7fb0Abort(this);
        }
        memcpy(field_38.data, field_38.data + n, field_38.size - n);
        field_38.size -= n;
    }
    return 0;
}

// @func 0x009a8c60
// Appends one record (header, then the payload padded to 4 bytes) to the send buffer
// (allocated on first use; no capacity check) and transforms the payload in place.
int32_t Unk_9a7fb0::sub_09a8c60(const void *data, int32_t len)
{
    if (field_38.data == NULL) {
        field_38.capacity = 0x800;
        field_38.size = 0;
        field_38.data = (uint8_t *)sub_098ee10(0x800);
    }
    Unk_9a7fb0Record rec;
    uint32_t state[4];
    rec.type = 0x33;
    rec.length = (uint16_t)((len << 8) | ((len >> 8) & 0xff));
    rec.pad = -len & 3;
    sub_09ac940(g_1151670, field_24, state);
    sub_09ace20(state, data, len + (-len & 3));
    sub_09ac890(state, rec.digest);
    *(Unk_9a7fb0Record *)(field_38.data + field_38.size) = rec;
    field_38.size += sizeof(rec);
    int32_t off = field_38.size;
    memcpy(field_38.data + field_38.size, data, rec.pad + len);
    field_38.size += rec.pad + len;
    sub_09ac940(g_1151670, field_24, state);
    sub_09acbb0(state, field_38.data + off, rec.pad + len);
    field_24++;
    return len;
}

// @func 0x009a8d80
// Takes one complete record from the receive buffer into out: 0 while incomplete, the
// payload length on success, -1 (socket shut down and closed) on a wrong type or digest.
int32_t Unk_9a7fb0::sub_09a8d80(void *out)
{
    if (field_28.size == 0 || field_28.data == NULL || field_28.capacity == 0 || field_28.size < 4)
        return 0;
    const Unk_9a7fb0Record *rec = (const Unk_9a7fb0Record *)field_28.data;
    uint8_t type = rec->type;
    uint32_t pad = rec->pad;
    if (type != 0x33) {
        return Unk_9a7fb0Abort(this);
    }
    uint32_t len = (uint16_t)(__builtin_bswap32(rec->length) >> 16);
    if (field_28.size < sizeof(Unk_9a7fb0Record) + pad + len)
        return 0;
    uint32_t size = pad + len;
    uint32_t state[4];
    uint8_t digest[16];
    sub_09ac940(g_1151670, field_20, state);
    sub_09acce0(state, field_28.data + sizeof(Unk_9a7fb0Record), size);
    sub_09ac940(g_1151670, field_20, state);
    sub_09ace20(state, field_28.data + sizeof(Unk_9a7fb0Record), size);
    sub_09ac890(state, digest);
    field_20++;
    if (memcmp(digest, rec->digest, 16) != 0) {
        return Unk_9a7fb0Abort(this);
    }
    memcpy(out, field_28.data + sizeof(Unk_9a7fb0Record), len);
    size += sizeof(Unk_9a7fb0Record);
    memcpy(field_28.data, field_28.data + size, field_28.size - size);
    field_28.size -= size;
    return len;
}

// @func 0x009a8f60
// Queues one record, then pumps (sleeping 5 ms between pumps) until the send buffer is
// empty.
int32_t Unk_9a7fb0::sub_09a8f60(const void *data, int32_t len)
{
    int32_t n = sub_09a8c60(data, len);
    if (n < 0)
        return n;
    while (field_38.size != 0) {
        if (sub_09a8a80() < 0)
            return -1;
        sub_0c823f0(5);
    }
    return n;
}

// @func 0x009a8fb0
// Pumps (sleeping 5 ms between pumps) until a record arrives.
int32_t Unk_9a7fb0::sub_09a8fb0(void *out)
{
    for (;;) {
        if (sub_09a8a80() < 0)
            return -1;
        int32_t n = sub_09a8d80(out);
        if (n > 0)
            return n;
        sub_0c823f0(5);
    }
}
