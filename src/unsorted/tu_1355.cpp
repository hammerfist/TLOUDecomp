// Reconstruction of TU 1355 (0xba6bf0..0xba7d0d, 6 functions; 6 reconstructed here) by render-1
// and render-49.
// No source-path string; the TU sits between TU 1354 (no path either) and
// ndlib/render/util/glyph.cpp (TU 1356), and
// carries the ndlib per-TU helper pair.  Module ndlib/render/util (neighbour interpolation).
//
// Content: the PNG and "server" outputs of ScreenShotAct (unk/render.h); all 6 reconstructed
// (0xba6df0 by render-49).  The PNG entry
// points only print "Not implemented yet!" (messages name them ScreenShotAct::DumpFramePng,
// ::StitchHiResScreenShotPng, ::StitchStereo3dScreenShotPng).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"   // sub_0c84610, sub_0c84a70
#include <stdio.h>
#include <string.h>
#include <x86intrin.h>   // __rdtsc

#include "unk/render.h"
#include "unk/sce-net.h"   // Unk_9a7fb0, Unk_NetAddress, sub_0c82fe0, ResolveAddressByName
#include "../shared/corelib/system/platform/sce-kernel-pilot.h"   // sceKernelUsleep

// @func 0x00ba6bf0 sym=_ZL11sub_0ba6bf0PcmPKcz
// @func 0x00ba6cb0 sym=_ZL11sub_0ba6cb0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba6bf0, sub_0ba6cb0)

// @func 0x00ba6dd0
// 'ScreenShotAct::DumpFramePng()' [N message].
void ScreenShotAct::sub_0ba6dd0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                                uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize)
{
    (void)dir;
    (void)name;
    (void)pBuffer;
    (void)srcX;
    (void)srcY;
    (void)outputSize;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::DumpFramePng(): Not implemented yet!\n");
}

// Transfer number of the screenshot server protocol, bumped per frame (.bss 0x1a7bce8).
static uint16_t s_ssTransferId;

static inline uint16_t Ss_Swap16(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }
static inline uint32_t Ss_Swap32(uint32_t v) { return __builtin_bswap32(v); }

// Ticks to seconds as inlined at 0xba7b4d..0xba7c56: whole seconds plus the remainder over the
// frequency, each converted from unsigned 64 bits.
static inline float Ss_TicksToSeconds(uint64_t ticks)
{
    const uint64_t freq = g_153d958;
    const uint64_t q = ticks / freq;
    return (float)q + (float)(ticks - q * freq) / (float)freq;
}

// Adds `seq` to the resend list (64 entries) unless it is already there [V 0xba7215..0xba7248].
static inline void Ss_AddResend(uint16_t* list, int32_t& count, uint16_t seq)
{
    int32_t k = 0;
    while (k < count && list[k] != seq)
        ++k;
    if (count <= 0x3f && k == count)
        list[count++] = seq;
}

// Fills the payload of packet `seq` (0x20d0 bytes of output data each) [V 0xba75ee..0xba775a]:
// format 3 copies `len` bytes; format 2 packs 0xaf0 four-byte pixels to three bytes each (the
// whole 0x20d0 bytes, whatever `len`); other formats leave the payload as it is.
static void Ss_FillPayload(uint8_t* pPayload, const Unk_ScreenShotBuffer* pBuffer, const uint8_t* pPixels,
                           uint32_t seq, int32_t len)
{
    if (pBuffer->m_format == 3) {
        memcpy(pPayload, pPixels + (uint64_t)seq * 0x20d0, len);
    } else if (pBuffer->m_format == 2) {
        const uint8_t* pSrc = pPixels + (int32_t)(seq * 0x8340) / 3;
        for (uint32_t i = 0; i < 0xaf0; ++i) {
            pPayload[i * 3 + 0] = pSrc[i * 4 + 0];
            pPayload[i * 3 + 1] = pSrc[i * 4 + 1];
            pPayload[i * 3 + 2] = pSrc[i * 4 + 2];
        }
    }
}

// @func 0x00ba6df0
// Sends a frame to the screenshot server (UDP port 0x1771 on 'compile20-dog.naughtydog.com') with
// a socket kept in a function static.  Type 2 'png' (3 bytes a pixel), 3 'jpg' (3), 5 'exr' (8);
// other types: message and -1.  Protocol (big-endian words) [V]:
//   * header 0x114 bytes: 0x8000, transfer id, total bytes, path "%s/%s" (or `dir` alone) [0x100],
//     the 4-byte extension, width, height, 0x20d0 (payload per packet); resent every 250 us until
//     a reply of type 0x8000 (21 waits): otherwise 'Failed to connect' and -1;
//   * data packets {seq, id, up to 0x20d0 bytes}; every 8th loop the socket is polled: 0x8002 ACK
//     {seq, nak count @+8, seqs @+10} drops acked entries from the resend list, adds the NAKs, and
//     is answered with {0x8006, id, seq}; 0x8003 NAK {count @+4, seqs @+6} adds to the list;
//   * the resend list (64 entries) goes before new data; once all data is out, every 32nd loop
//     re-queues every packet from the last ack (not after it) up to the current one;
//   * done when the last ack equals the last packet sent; then the timings and counters print.
// A failed open returns 0 (ebx is cleared before the call) [V 0xba6f23].  `srcX`, `srcY` and
// `outputSize` are not read.
int32_t sub_0ba6df0(const char* dir, const char* name, const Unk_ScreenShotBuffer* pBuffer,
                    uint32_t srcX, uint32_t srcY, Unk_ScreenShotSize outputSize, int32_t type)
{
    (void)srcX;
    (void)srcY;
    (void)outputSize;
    static Unk_9a7fb0 s_sock;   // .bss 0x1a7bc98, guard 0x1a7bce0

    ++s_ssTransferId;
    const uint32_t width = pBuffer->m_width;
    const uint32_t height = pBuffer->m_height;
    const uint64_t tStart = __rdtsc();
    uint64_t tSent = __rdtsc();

    uint32_t rowBytes;
    const char* ext;
    if (type == 2) {
        rowBytes = width * 3;
        ext = "png";
    } else if (type == 5) {
        rowBytes = width * 8;
        ext = "exr";
    } else if (type == 3) {
        rowBytes = width * 3;
        ext = "jpg";
    } else {
        sub_0c84610(6);
        sub_0c84a70("ScreenShot (%s Format not supported by Server\n", sub_0ba44e0(type));
        return -1;
    }

    Unk_NetAddress server;
    sub_0c82fe0(&server);
    ResolveAddressByName(&server, "compile20-dog.naughtydog.com", 0x1771);
    if (s_sock.sub_09a8740(0x1771, false, 0x64000) != 0)
        return 0;

    const int32_t total = (int32_t)(rowBytes * height);
    struct {
        uint16_t m_type;        // +0x000
        uint16_t m_id;          // +0x002
        uint32_t m_total;       // +0x004
        char     m_path[0x100]; // +0x008
        uint32_t m_ext;         // +0x108
        uint16_t m_width;       // +0x10c
        uint16_t m_height;      // +0x10e
        uint16_t m_packetSize;  // +0x110
        uint16_t pad_112;       // +0x112 not written
    } hdr;
    hdr.m_id = Ss_Swap16(s_ssTransferId);
    hdr.m_type = Ss_Swap16(0x8000);
    hdr.m_total = Ss_Swap32((uint32_t)total);
    hdr.m_width = Ss_Swap16((uint16_t)width);
    hdr.m_height = Ss_Swap16((uint16_t)height);
    hdr.m_packetSize = Ss_Swap16(0x20d0);
    if (name)
        sprintf(hdr.m_path, "%s/%s", dir, name);
    else
        memcpy(hdr.m_path, dir, strlen(dir) + 1);
    memcpy(&hdr.m_ext, ext, 4);

    uint8_t buf[0x2714];   // receive buffer and data packet {seq, id, payload}
    s_sock.sub_09a88e0(&hdr, 0x114, &server);
    for (int32_t tries = -1;;) {
        usleep(0xfa);
        if (s_sock.sub_09a8340()) {
            Unk_NetAddress from;
            sub_0c82fe0(&from);
            if (s_sock.sub_09a88f0(buf, 0x2714, &from) > 0) {
                *(uint16_t*)(buf + 2) = Ss_Swap16(*(uint16_t*)(buf + 2));
                *(uint16_t*)buf = Ss_Swap16(*(uint16_t*)buf);
                if (*(uint16_t*)buf == 0x8000)
                    break;
            }
        }
        if (++tries >= 0x14) {
            puts("Failed to connect to screenshot server. Find Christophe");
            s_sock.sub_09a82f0();
            return -1;
        }
        s_sock.sub_09a88e0(&hdr, 0x114, &server);
    }

    uint32_t nAck = 0, nNak = 0, nSent = 0, nResent = 0;
    if (total > 0) {
        const uint8_t* pPixels = pBuffer->m_pBuffer;
        uint16_t resend[64];
        int32_t nResend = 0;
        int32_t lastAck = -1;
        int32_t lastSent = -1;
        int32_t remaining = total;
        bool more = true;
        uint32_t poll = 0;
        uint32_t seq = 0;
        float pace = 0.0f;
        Unk_NetAddress from;
        for (;;) {
            // Poll for replies on every 8th pass [V 0xba7590..0xba758d].
            ++poll;
            while ((poll & 7) == 0) {
                if (!s_sock.sub_09a8340())
                    break;
                sub_0c82fe0(&from);
                if (s_sock.sub_09a88f0(buf, 0x2714, &from) <= 0)
                    break;
                *(uint16_t*)(buf + 2) = Ss_Swap16(*(uint16_t*)(buf + 2));
                const uint16_t id = *(uint16_t*)(buf + 2);
                const uint16_t kind = Ss_Swap16(*(uint16_t*)buf);
                *(uint16_t*)buf = kind;
                if (id != s_ssTransferId) {
                    ++poll;
                    continue;
                }
                if (kind == 0x8003) {
                    ++nNak;
                    const uint16_t n = Ss_Swap16(*(uint16_t*)(buf + 4));
                    for (uint32_t k = 0; k < n; ++k)
                        Ss_AddResend(resend, nResend, Ss_Swap16(*(uint16_t*)(buf + 6 + k * 2)));
                } else if (kind == 0x8002) {
                    const uint16_t rawAck = *(uint16_t*)(buf + 4);
                    lastAck = Ss_Swap16(rawAck);
                    for (int32_t k = 0; k < nResend; ++k) {
                        if (resend[k] <= (uint32_t)lastAck) {
                            memmove(&resend[k], &resend[k + 1], (nResend - 1 - k) * sizeof(uint16_t));
                            --nResend;
                            --k;
                        }
                    }
                    const uint16_t n = Ss_Swap16(*(uint16_t*)(buf + 8));
                    for (uint32_t k = 0; k < n; ++k)
                        Ss_AddResend(resend, nResend, Ss_Swap16(*(uint16_t*)(buf + 10 + k * 2)));
                    uint16_t reply[3];
                    reply[0] = Ss_Swap16(0x8006);
                    reply[1] = Ss_Swap16(id);
                    reply[2] = rawAck;
                    ++nAck;
                    s_sock.sub_09a88e0(reply, 6, &server);
                }
                break;
            }

            if (nResend != 0) {
                // Resend the oldest listed packet [V 0xba7838..0xba7b17].
                const uint16_t s = resend[0];
                *(uint16_t*)(buf + 2) = s_ssTransferId;
                *(uint16_t*)buf = s;
                int32_t len = total - (int32_t)(s * 0x20d0);
                if (len >= 0x20d1)
                    len = 0x20d0;
                Ss_FillPayload(buf + 4, pBuffer, pPixels, s, len);
                *(uint16_t*)(buf + 2) = Ss_Swap16(s_ssTransferId);
                *(uint16_t*)buf = Ss_Swap16(s);
                s_sock.sub_09a88e0(buf, len + 4, &server);
                pace += 80.108642578125f;
                if (pace > 1000.0f) {
                    sceKernelUsleep(1);
                    pace = 0.0f;
                }
                if (nResend >= 2)
                    memmove(&resend[0], &resend[1], (nResend - 1) * sizeof(uint16_t));
                ++nResent;
                --nResend;
                more = remaining > 0;
                lastSent = (int32_t)seq - 1;
                if (remaining <= 0 && lastAck == lastSent)
                    break;
                continue;
            }

            if (!more) {
                // All data is out: every 32nd pass queue everything from the last ack again.
                nResend = 0;
                if ((poll & 0x1f) == 0) {
                    for (int32_t k = lastAck < 0 ? 0 : lastAck; k < (int32_t)seq; ++k)
                        Ss_AddResend(resend, nResend, (uint16_t)k);
                }
                if (lastAck == lastSent)
                    break;
                continue;
            }

            // Next data packet [V 0xba75ba..0xba7833].
            const int32_t len = remaining < 0x20d1 ? remaining : 0x20d0;
            *(uint16_t*)(buf + 2) = s_ssTransferId;
            *(uint16_t*)buf = (uint16_t)seq;
            Ss_FillPayload(buf + 4, pBuffer, pPixels, seq, len);
            *(uint16_t*)(buf + 2) = Ss_Swap16(s_ssTransferId);
            *(uint16_t*)buf = Ss_Swap16((uint16_t)seq);
            s_sock.sub_09a88e0(buf, len + 4, &server);
            remaining -= len;
            if (remaining == 0) {
                poll = 0;
                tSent = __rdtsc();
            }
            pace += 80.108642578125f;
            if (pace > 1000.0f) {
                sceKernelUsleep(1);
                pace = 0.0f;
            }
            ++nSent;
            nResend = 0;
            more = remaining > 0;
            lastSent = (int32_t)seq;
            ++seq;
            if (remaining <= 0 && lastAck == lastSent)
                break;
        }
    }

    s_sock.sub_09a82f0();
    const uint64_t tEnd = __rdtsc();
    const float sendSecs = Ss_TicksToSeconds(tSent - tStart);
    const float allSecs = Ss_TicksToSeconds(tEnd - tStart);
    printf("PNG sent to server in %f ms %f ms (%f MB/s) ACK %i NAK %i sent %i resent %i\n",
           (double)(allSecs * 1000.0f), (double)(sendSecs * 1000.0f),
           (double)((float)total / allSecs * 9.5367431640625e-07f), nAck, nNak, nSent, nResent);
    return 0;
}

// @func 0x00ba7cd0
// 'ScreenShotAct::StitchHiResScreenShotPng()' [N message].
void ScreenShotAct::sub_0ba7cd0(int32_t arg, bool flag)
{
    (void)arg;
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchHiResScreenShotPng(): Not implemented yet!\n");
}

// @func 0x00ba7cf0
// 'ScreenShotAct::StitchStereo3dScreenShotPng()' [N message].
void ScreenShotAct::sub_0ba7cf0(bool flag)
{
    (void)flag;
    sub_0c84610(6);
    sub_0c84a70("ScreenShotAct::StitchStereo3dScreenShotPng(): Not implemented yet!\n");
}
