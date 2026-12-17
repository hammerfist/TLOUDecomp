// tu_1038.cpp
//
// TU 1038 (0x9a2fa0..0x9a3f7f, 27 functions).  Reconstruction by o55-ndnet-5.
// No source-path string: the TU sits between ndlib/net/net-session.cpp (TU 1035) and
// ndlib/net/np-connection-manager-orbis.cpp (TU 1039), starts with the ndlib per-TU
// helper pair, and its texts are libSceVoice error messages and 'Resetting NpVoice while
// talking!', so it is the ndlib/net voice chat ('NpVoice') TU of unknown file name.
//
// Global voice state (free functions, 0x9a3180..0x9a39e0) over libSceVoice (SDK; declared
// only, unk/sce-net.h):
//   * four ports in .data (initially -1): microphone (g_1524828), headset (g_152482c),
//     loopback out (g_1524830) and the optional loopback in (g_1524834); 0x40000 bytes of
//     voice memory (g_16f1318, allocator context 0x14) and the initialised flag g_16f1320.
//   * The update (0x9a3690) reads up to 0x180 bytes from the loopback out-port, appends them
//     to the ring of every connection in use (32 slots of the object behind g_1524840),
//     plays them back through the loopback in-port and counts the talk timers down.
// Per-connection voice (Unk_9a3a00, member +0x200 of each signaling connection,
// 0x9a3a00..0x9a3e30): one voice in-port connected to the headset port, mute flags, and a
// 0x300-byte ring sent in bit streams of at most 0x180 bytes (16-bit length).
// The shutdown sets the ports to 0, not -1 (original behaviour, kept).
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // Unk_AllocContext, g_1524a70
#include "unk/corelib-memory.h" // operator new[] (context), sub_0c7cfe0, sub_0c7e290
#include "unk/process.h"        // Unk_1524a70_18 (clock)
#include "unk/ndlib-util.h"     // Unk_BitStream
#include "unk/sfx-process.h"    // g_1622210, sub_070d4d0
#include "unk/sce-net.h"        // Unk_9a3a00, sceVoice*, g_1524840, sub_09a6dd0

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Ports (.data, initialised to -1).  The microphone port is reached through lea (extern,
// unk/sce-net.h); the others with direct loads.
int32_t g_1524828 = -1;
static int32_t g_152482c = -1;
static int32_t g_1524830 = -1;
static int32_t g_1524834 = -1;

bool     g_16f1310;
uint8_t *g_16f1318;
static bool g_16f1320;
bool     g_16f1321;

enum {
    kVoiceMemorySize = 0x40000,
    kVoiceChunk      = 0x180,    // bytes per read / send
    kVoiceRingSize   = 0x300,
    kVoiceContext    = 0x14,     // allocator context id
};

// Ring buffer helpers (inline in every user).
static inline uint32_t Unk_VoiceRingWrite(Unk_9a3a00 *v, const uint8_t *src, uint32_t size)
{
    uint32_t space = v->field_28 - (v->field_30 - v->field_2c);
    uint32_t n = space >= size ? size : space;
    uint32_t pos = v->field_30 % v->field_28;
    uint32_t first = v->field_28 - pos;
    if (first > n)
        first = n;
    memcpy(v->field_20 + pos, src, first);
    if (n != first)
        memcpy(v->field_20, src + first, n - first);
    v->field_30 += n;
    return n;
}

static inline uint32_t Unk_VoiceRingRead(Unk_9a3a00 *v, uint8_t *dst, uint32_t size)
{
    uint8_t *data = v->field_20;
    uint32_t cap = v->field_28;
    uint32_t rd = v->field_2c;
    uint32_t n = v->field_30 - rd;
    if (n > size)
        n = size;
    uint32_t pos = rd % cap;
    uint32_t first = cap - pos;
    if (first > n)
        first = n;
    memcpy(dst, data + pos, first);
    if (n != first)
        memcpy(dst + first, data, n - first);
    v->field_2c = rd + n;
    return n;
}

// @func 0x009a2fa0 sym=_ZL11sub_09a2fa0PcmPKcz
// @func 0x009a3060 sym=_ZL11sub_09a3060PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a2fa0, sub_09a3060)

// @func 0x009a3180
// Initialises libSceVoice and its ports; loopback adds the loopback in-port.  Returns 0
// or the failing SDK result (after printing it).
int32_t sub_09a3180(bool loopback)
{
    Unk_VoiceInitParam init;
    init.field_00 = 0x20000000;
    init.field_08 = 0;
    int32_t err = sceVoiceInit(&init, 0x64);
    if (err < 0) {
        printf("sceVoiceInit failed %x\n", err);
        return err;
    }

    Unk_VoicePortParam param;
    param.type = 0;
    param.field_06 = 0;
    param.field_04 = 0;
    param.volume = 1.0f;
    param.field_0c = sub_09a6dd0();
    param.field_10 = 0;
    param.field_14 = 0;
    err = sceVoiceCreatePort(&g_1524828, &param);
    if (err < 0) {
        printf("sceVoiceCreatePort MicrophonePort failed %x\n", err);
        return err;
    }

    param.type = 5;
    param.field_06 = 0;
    param.field_04 = 0;
    param.volume = 1.0f;
    param.field_0c = sub_09a6dd0();
    param.field_10 = 2;
    param.field_14 = 0;
    err = sceVoiceCreatePort(&g_152482c, &param);
    if (err < 0) {
        printf("sceVoiceCreatePort HeadsetPort failed %x\n", err);
        return err;
    }

    param.type = 4;
    param.field_06 = 0;
    param.field_04 = 0;
    param.volume = 1.0f;
    param.field_0c = 0x122a;
    err = sceVoiceCreatePort(&g_1524830, &param);
    if (err < 0) {
        printf("sceVoiceCreatePort LoopbackVoiceOutPort failed %x\n", err);
        return err;
    }

    if (g_16f1318 == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = kVoiceContext;
        g_16f1318 = new (&ctx) uint8_t[kVoiceMemorySize];
    }
    Unk_VoiceStartParam start;
    __builtin_memset(&start, 0, sizeof(start));
    start.field_00 = g_16f1318;
    start.field_08 = kVoiceMemorySize;
    err = sceVoiceStart(&start);
    if (err < 0) {
        printf("sceVoiceStart failed %x\n", err);
        return err;
    }

    err = sceVoiceConnectIPortToOPort(g_1524828, g_1524830);
    if (err < 0) {
        printf("sceVoiceConnectIPortToOPort failed %x\n", err);
        return err;
    }

    if (loopback) {
        param.type = 2;
        param.field_06 = 0;
        param.field_04 = 0;
        param.volume = 1.0f;
        param.field_0c = 0x122a;
        err = sceVoiceCreatePort(&g_1524834, &param);
        if (err < 0) {
            printf("sceVoiceCreatePort LoopbackVoiceInPort failed %x\n", err);
            return err;
        }
        err = sceVoiceConnectIPortToOPort(g_1524834, g_152482c);
        if (err < 0) {
            printf("sceVoiceConnectIPortToOPort failed %x\n", err);
            return err;
        }
    }

    g_16f1320 = true;
    sub_09a3450(sub_070d4d0(&g_1622210, 13));
    return 0;
}

// @func 0x009a3450
void sub_09a3450(float volume)
{
    if (g_16f1320)
        sceVoiceSetVolume(g_152482c, volume);
}

// @func 0x009a3470
bool sub_09a3470()
{
    return g_16f1320;
}

// @func 0x009a3480
float sub_09a3480()
{
    if (!g_16f1320)
        return 0.0f;
    float volume;
    sceVoiceGetVolume(g_152482c, &volume);
    return volume;
}

// @func 0x009a34c0
int32_t sub_09a34c0()
{
    return g_16f1320 ? g_1524828 : 0;
}

// @func 0x009a34e0
bool sub_09a34e0()
{
    if (g_16f1320)
        return g_16f1310;
    return false;
}

// @func 0x009a3500
// Deletes the ports (setting them to 0), stops and ends the library and frees its memory.
void sub_09a3500()
{
    if (!g_16f1320)
        return;
    if (g_1524828 != -1) {
        int32_t err = sceVoiceDeletePort(g_1524828);
        if (err != 0)
            printf("sceVoiceDeletePort failed 0x%x\n", err);
        g_1524828 = 0;
    }
    if (g_152482c != -1) {
        int32_t err = sceVoiceDeletePort(g_152482c);
        if (err != 0)
            printf("sceVoiceDeletePort failed 0x%x\n", err);
        g_152482c = 0;
    }
    if (g_1524834 != -1) {
        int32_t err = sceVoiceDeletePort(g_1524834);
        if (err != 0)
            printf("sceVoiceDeletePort failed  0x%x\n", err);
        g_1524834 = 0;
    }
    if (g_1524830 != -1) {
        int32_t err = sceVoiceDeletePort(g_1524830);
        if (err != 0)
            printf("sceVoiceDeletePort failed 0x%x\n", err);
        g_1524830 = 0;
    }
    int32_t err = sceVoiceStop();
    if (err < 0)
        printf("sceVoiceStop failed %x\n", err);
    if (sceVoiceEnd() < 0)
        puts("sceVoiceEnd failed");
    if (g_16f1318 != NULL) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = kVoiceContext;
        sub_0c7e290(&ctx);
        delete[] g_16f1318;
        g_16f1318 = NULL;
    }
    g_16f1320 = false;
}

// @func 0x009a3660
float sub_09a3660()
{
    return 0.0f;
}

// @func 0x009a3670
float sub_09a3670()
{
    return 0.0f;
}

// @func 0x009a3680
void sub_09a3680()
{
}

// @func 0x009a3690
// Returns true when microphone data was read this update.
bool sub_09a3690()
{
    if (!g_16f1320)
        return false;

    Unk_VoicePortInfo info;
    __builtin_memset(&info, 0, sizeof(info));
    int32_t err = sceVoiceGetPortInfo(g_1524830, &info);
    if (err == (int32_t)0x804e080a || err == 0) {
        g_16f1310 = info.state == 3;
    } else {
        g_16f1310 = false;
        printf("sceVoiceGetPortInfo LoopbackVoiceOutPort failed %x\n", err);
    }

    uint32_t avail = info.byteCount < kVoiceChunk ? info.byteCount : kVoiceChunk;
    bool read = false;
    uint8_t buf[kVoiceChunk];
    uint32_t size;
    if (avail != 0) {
        size = avail;
        err = sceVoiceReadFromOPort(g_1524830, buf, &size);
        if (err != 0) {
            printf("sceVoiceReadFromOPort failed %x\n", err);
            return false;
        }
        if (g_16f1321) {
            if (avail == info.byteCount)
                printf("reading %i bytes from mic to buffer (buffer size is %i)\n", size,
                       kVoiceChunk);
            else
                printf("too many bytes from mic to read, %i bytes available, can only read %i "
                       "(%i read successfully)\n",
                       info.byteCount, kVoiceChunk, size);
        }
        for (int32_t i = 0; i < 32; i++) {
            Unk_NpConnIface *conn = g_1524840->vf_40(i);
            if (!conn->vf_18())
                continue;
            if (g_16f1321)
                printf("Writing %i bytes to connection %s\n", size, (const char *)conn->vf_48());
            Unk_9a3a00 *voice = conn->vf_60();
            if ((int32_t)size > 0)
                Unk_VoiceRingWrite(voice, buf, size);
        }
        read = true;
    }

    if (g_1524834 != -1 && sceVoiceGetPortInfo(g_1524834, &info) == 0) {
        uint32_t n = info.byteCount > avail ? avail : info.byteCount;
        if (n > kVoiceChunk)
            n = kVoiceChunk;
        if (n != 0) {
            printf("Has %i bytes to write to speakers\n", n);
            size = n;
            if (sceVoiceWriteToIPort(g_1524834, buf, &size, 0) != 0)
                puts("sceVoiceWriteToIPort failed");
            else if (g_16f1321 && size != n)
                printf("Failed to write all %i bytes to speakers, wrote %i bytes instead\n", n,
                       size);
        }
    }

    for (int32_t i = 0; i < 32; i++) {
        Unk_NpConnIface *conn = g_1524840->vf_40(i);
        if (!conn->vf_18())
            continue;
        conn->vf_60();   // result unused (original)
        if (conn->vf_60()->field_10 > 0.0f)
            conn->vf_60()->field_10 += -1.0f;
    }
    return read;
}

// @func 0x009a39d0
void sub_09a39d0()
{
}

// @func 0x009a39e0
void sub_09a39e0(bool mute)
{
    if (g_16f1320)
        sceVoiceSetMuteFlagAll(mute);
}

// @func 0x009a3a00
// Allocates the ring (0x300 bytes, context 0x14, alignment 0x80), creates the voice
// in-port of the connection, connects it to the headset port and resets.
int32_t Unk_9a3a00::sub_09a3a00(int32_t index)
{
    Unk_AllocContext ctx;
    ctx.field_00 = kVoiceContext;
    uint8_t *p = new (&ctx, 0x80) uint8_t[kVoiceRingSize];
    field_18 = p;
    field_20 = p;
    field_28 = kVoiceRingSize;
    field_30 = 0;
    field_2c = 0;
    field_00 = 1.0f;
    field_04 = index;
    field_4c = false;
    field_4d = false;

    Unk_VoicePortParam param;
    param.type = 2;
    param.field_06 = 1;
    param.field_04 = 0x64;
    param.volume = 1.0f;
    param.field_0c = 0x122a;
    int32_t err = sceVoiceCreatePort(&field_54, &param);
    if (err < 0) {
        printf("sceVoiceCreatePort LoopbackVoiceInPort failed %x\n", err);
        return err;
    }
    err = sceVoiceConnectIPortToOPort(field_54, g_152482c);
    if (err < 0) {
        printf("sceVoiceConnectIPortToOPort failed %x\n", err);
        return err;
    }
    sub_09a3b30();
    return 0;
}

// @func 0x009a3b30
int32_t Unk_9a3a00::sub_09a3b30()
{
    if (field_54 != -1) {
        if (field_10 >= 1.0f)
            puts("Resetting NpVoice while talking!");
        sub_09a3bb0(false);
        sub_09a3b90(false);
        field_2c = 0;
        field_30 = 0;
    }
    return 0;
}

// @func 0x009a3b90
void Unk_9a3a00::sub_09a3b90(bool mute)
{
    field_4c = mute;
    sceVoiceSetMuteFlag(field_54, mute || field_4d);
}

// @func 0x009a3bb0
void Unk_9a3a00::sub_09a3bb0(bool mute)
{
    field_4d = mute;
    sceVoiceSetMuteFlag(field_54, field_4c || mute);
}

// @func 0x009a3bd0
bool Unk_9a3a00::sub_09a3bd0()
{
    bool muted;
    sceVoiceGetMuteFlag(field_54, &muted);
    return muted;
}

// @func 0x009a3bf0
bool Unk_9a3a00::sub_09a3bf0()
{
    return field_4d;
}

// @func 0x009a3c00
void Unk_9a3a00::sub_09a3c00(float volume)
{
    field_00 = volume;
    sceVoiceSetVolume(field_54, volume);
}

// @func 0x009a3c10
float Unk_9a3a00::sub_09a3c10()
{
    float volume;
    sceVoiceGetVolume(field_54, &volume);
    return volume;
}

// @func 0x009a3c30
// Deletes the voice port and then field_50 (that test reads field_54 again, original), frees
// the ring and clears the ring fields; field_18 keeps its value (original).
int32_t Unk_9a3a00::sub_09a3c30()
{
    if (field_54 != -1) {
        int32_t err = sceVoiceDeletePort(field_54);
        if (err != 0)
            printf("sceVoiceDeletePort failed 0x%x\n", err);
        if (field_54 != -1) {
            err = sceVoiceDeletePort(field_50);
            if (err != 0)
                printf("sceVoiceDeletePort failed  0x%x\n", err);
        }
    }
    if (field_18 != NULL) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx;
        ctx.field_00 = kVoiceContext;
        sub_0c7e290(&ctx);
        delete[] field_18;
    }
    __builtin_memset(&field_20, 0, 0x14);   // ring fields (one 16-byte and one 4-byte store)
    return 0;
}

// @func 0x009a3cd0
// Reads a flag and, when set, a 16-bit length and up to 0x300 bytes, and writes them to the
// voice port; restarts the talk timer (10) and stamps the receive time.
void Unk_9a3a00::sub_09a3cd0(Unk_BitStream *bs)
{
    uint8_t buf[kVoiceRingSize] __attribute__((aligned(0x80)));   // above `has` in the frame [V 0x9a3cec]
    bool has;
    bs->sub_0bff920(&has);
    if (!has)
        return;
    __builtin_memset(buf, 0, sizeof(buf));
    uint32_t n = bs->sub_0bfe560(16);
    if (n > kVoiceRingSize) {
        n = kVoiceRingSize;
        if (g_16f1321)   // prints the clamped length (original)
            printf("too much data to NpVoice bit stream. %i bytes but can only read %i\n", n,
                   kVoiceRingSize);
    }
    bs->sub_0bffad0(buf, n * 8);
    field_10 = 10.0f;
    uint32_t written = n;
    if (sceVoiceWriteToIPort(field_54, buf, &written, 0) != 0)
        puts("sceVoiceWriteToIPort failed");
    if (g_16f1321) {
        if (written == n)
            printf("received %i bytes from voice chat, wrote to speaker\n", n);
        else
            printf("too much data to sceVoiceWriteToIPort. %i bytes but only wrote %i\n", n,
                   written);
    }
    field_0c = g_1524a70.field_18->field_120.m_frame / 300.0f;
}

// @func 0x009a3e20
bool Unk_9a3a00::sub_09a3e20()
{
    return field_30 != field_2c;
}

// @func 0x009a3e30
// Writes a flag and, when the ring holds data and the volume is not 0, a 16-bit length and
// up to 0x180 bytes taken from the ring (taken even when the volume is 0).
void Unk_9a3a00::sub_09a3e30(Unk_BitStream *bs)
{
    uint32_t n = field_30 - field_2c;
    if (n > kVoiceChunk) {
        if (g_16f1321)
            printf("too much voice data to send. Sending %i of %i\n", n, kVoiceChunk);
        n = kVoiceChunk;
    } else if (field_30 == field_2c) {
        bs->sub_0bfe6b0(false);
        return;
    }
    uint8_t buf[kVoiceChunk] __attribute__((aligned(0x80)));
    Unk_VoiceRingRead(this, buf, n);
    if (field_00 != 0.0f) {
        bs->sub_0bfe6b0(true);
        bs->sub_0bfe4b0(n, 16, true);
        bs->sub_0bff2f0(buf, n * 8);
    } else {
        bs->sub_0bfe6b0(false);
    }
}
