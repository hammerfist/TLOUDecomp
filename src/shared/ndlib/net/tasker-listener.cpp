// tasker-listener.cpp
//
// TU 1042 (0x9a9000..0x9a96bb, 8 functions).  Reconstruction by o55-ndnet-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/tasker-listener.cpp
//
// A TCP listener (port 4041) for an external tool.  The tool connects and sends one
// line of space-separated words: "screenshot" (optionally "debug=true") or "taskname".
// The answer is sent later by sub_09a9610 (screenshot data, caller
// DumpFrameJpegToTasker) or sub_09a95a0 (a string); then both sockets are closed and
// the listener is reopened.  The screenshot request sets bytes of the g_181a770 block
// (+0xdd, +0xe4..+0xe6; roles UNRESOLVED) and restores +0xe5/+0xe6 afterwards.
// Class name UNRESOLVED (Unk_TaskerListener in unk/sce-net.h).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/level.h"      // g_181a770
#include "unk/sce-net.h"    // sockets, Unk_TaskerListener

#include <stdint.h>
#include <string.h>

typedef uint32_t U32;
typedef int32_t  I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/tasker-listener.cpp";

enum {
    kTaskerPort      = 0xfc9,   // 4041
    kRequestNone     = 0,
    kRequestScreenshot = 1,
    kRequestTaskName = 2,
};

// @func 0x009a9000 sym=_ZL11sub_09a9000PcmPKcz
// @func 0x009a90c0 sym=_ZL11sub_09a90c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a9000, sub_09a90c0)

// @func 0x009a91e0 sym=_ZN18Unk_TaskerListenerC2Ev
Unk_TaskerListener::Unk_TaskerListener()
{
    sub_0c83080(&m_listenerSock);
    sub_0c83080(&field_10);
    field_24 = 0;
    field_25 = 0;
}

// @func 0x009a9210
void Unk_TaskerListener::StartListening()
{
    RECON_ASSERT(!sub_0c83090(&m_listenerSock), "!m_listenerSock.IsValid()", s_file,
                 "StartListening", 0x24);
    U32 attempt = 1;
    int err;
    do {
        err = CreateSocket(&m_listenerSock, 0);
    } while (err != 0 && attempt++ < 10000);
    if (err == 0) {
        Unk_NetAddress addr;
        sub_0c83010(&addr, g_119bf98, kTaskerPort);
        if (sub_0c83470(&m_listenerSock, &addr) != 0 || sub_0c834f0(&m_listenerSock, 5) != 0)
            sub_0c83e40(&m_listenerSock);
    }
}

// @func 0x009a92e0
// Accept a client if one is waiting and read its request line.  An unreadable or
// unknown request closes both sockets and reopens the listener.
void Unk_TaskerListener::sub_09a92e0()
{
    if (!sub_0c83090(&m_listenerSock))
        return;
    if (sub_0c83090(&field_10))
        return;
    if (!(Select(&m_listenerSock, 0, 1) & 1))
        return;
    if (sub_0c83500(&m_listenerSock, &field_10, NULL) != 0)
        return;

    char buf[0x100] = {};
    char* pEnd = strchr(buf, '\n');
    char* pWrite = buf;
    U32 tries = 0;
    while (!pEnd) {
        if (++tries > 10000)
            goto restart;
        const int n = Receive(&field_10, pWrite, &buf[sizeof(buf) - 1] - pWrite);
        if (n >= 0)
            pWrite += n;
        pEnd = strchr(buf, '\n');
    }
    *pEnd = '\0';
    if (char* pCr = strchr(buf, '\r')) {
        pEnd = pCr;
        *pCr = '\0';
    }

    {
        bool debug = false;
        I32 request = kRequestNone;
        char* pWord = buf;
        for (;;) {
            char* pSep = strchr(pWord, ' ');
            if (!pSep)
                pSep = pWord + strlen(pWord);
            if (!pSep)
                break;
            *pSep = '\0';
            if (strcmp(pWord, "screenshot") == 0) {
                request = kRequestScreenshot;
            } else if (strcmp(pWord, "taskname") == 0) {
                request = kRequestTaskName;
            } else if (char* pEq = strchr(pWord, '=')) {
                *pEq = '\0';
                if (strcmp(pWord, "debug") == 0)
                    debug = strcmp(pEq + 1, "true") == 0;
            }
            pWord = pSep + 1;
            if (!(pSep < pEnd))
                break;
        }

        if (request == kRequestTaskName) {
            field_20 = kRequestTaskName;
            return;
        }
        if (request == kRequestScreenshot) {
            field_20 = kRequestScreenshot;
            g_181a770[0xdd] = 1;
            g_181a770[0xe4] = 1;
            field_24 = g_181a770[0xe5];
            field_25 = g_181a770[0xe6];
            g_181a770[0xe5] = debug;
            g_181a770[0xe6] = debug;
            return;
        }
    }

restart:
    sub_0c83e40(&field_10);
    sub_0c83e40(&m_listenerSock);
    StartListening();
}

// @func 0x009a95a0
// Answer a "taskname" request with `text` (including its terminator).
void Unk_TaskerListener::sub_09a95a0(const char* text)
{
    if (sub_0c83090(&field_10) && field_20 == kRequestTaskName) {
        sub_0c83690(&field_10, text, strlen(text) + 1);
        sub_0c83e40(&field_10);
        sub_0c83e40(&m_listenerSock);
        StartListening();
    }
}

// @func 0x009a9610
// Answer a "screenshot" request with `size` bytes of `data`.
void Unk_TaskerListener::sub_09a9610(const void* data, U32 size)
{
    if (sub_0c83090(&field_10) && field_20 == kRequestScreenshot) {
        sub_0c83690(&field_10, data, size);
        sub_0c83e40(&field_10);
        g_181a770[0xe5] = field_24;
        g_181a770[0xe6] = field_25;
        sub_0c83e40(&m_listenerSock);
        StartListening();
    }
    g_181a770[0xe4] = 0;
}

// The listener instance (0x16f77b8); its static initializer inlines the constructor.
// @func 0x009a9690 sym=_GLOBAL__sub_I_tasker_listener.cpp
Unk_TaskerListener g_16f77b8;
