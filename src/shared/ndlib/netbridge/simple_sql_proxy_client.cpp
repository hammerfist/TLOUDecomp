// shared/src/ndlib/netbridge/simple_sql_proxy_client.cpp (TU 1054, 0x9af780..0x9afecc, 8 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Client for a simple SQL proxy (used for string hashing): one global socket, opened
// on first use; a query is sent as text and the reply ("len <n>" header, then lines
// res / id / col / row / go followed by col*row values, or end) is parsed into a result.
//
// Names with image evidence: CheckSocket (assert function name, inlined),
// g_ndConfig.m_simpleSqlProxyPort (assert text; field +0xc4 of g_1524a70).  Others are
// placeholders.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/sce-net.h"
#include "unk/startup.h"

#define SIMPLE_SQL_PROXY_CLIENT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/netbridge/simple_sql_proxy_client.cpp"

extern "C" unsigned long _Stoul(const char* s, char** end, int base);   // libc (strtoul)

// @func 0x009af780 sym=_ZL11sub_09af780PcmPKcz
// @func 0x009af840 sym=_ZL11sub_09af840PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09af780, sub_09af840)

struct Unk_SqlProxySocket : Unk_SocketData
{
    Unk_SqlProxySocket() { sub_0c83080(this); }
};

// Query result (0x818 bytes). [V]
struct Unk_SqlProxyResult
{
    void Clear()
    {
        m_res = -1;
        __builtin_memset(&m_numCols, 0, offsetof(Unk_SqlProxyResult, m_haveValues) + 1 - offsetof(Unk_SqlProxyResult, m_numCols));
    }
    int ParseLine(char* pLine);

    int32_t  m_res;            // +0x000 'res'
    int32_t  m_id;             // +0x004 'id'
    uint32_t m_numCols;        // +0x008 'col'
    uint32_t m_numRows;        // +0x00c 'row'
    char*    m_values[0xff];   // +0x010
    int32_t  pad_808;
    int32_t  pad_80c;
    int32_t  m_numValues;      // +0x810
    bool     m_haveValues;     // +0x814 after 'go'
};

static char               s_host[0x100] = "mysql-dog.naughtydog.com";   // 0x1524900
static int32_t            s_portOverride = -1;                          // 0x1524a00
static int32_t            s_port = -1;                                  // 0x1524a04
static Unk_SqlProxySocket s_socket;                                     // 0x1700700
static char               s_buffer[0x400];                              // 0x1700710
static bool               s_failed;                                     // 0x1700b10

static inline void CloseSocket()
{
    if (sub_0c83090(&s_socket))
        sub_0c83e40(&s_socket);
}

// @func 0x009af960
// Sets the proxy host and port; closes an open connection.
void sub_09af960(const char* host, int32_t port)
{
    strcpy(s_host, host);
    s_portOverride = port;
    CloseSocket();
}

// Name: CheckSocket [string-evidence: assert function name, expression
// 'g_ndConfig.m_simpleSqlProxyPort >= 0' (0xcc)].  Inlined into sub_09af9b0.
static inline bool CheckSocket()
{
    if (s_failed)
        return false;
    if (!sub_0c83090(&s_socket)) {
        RECON_ASSERTF(g_1524a70.field_c4 >= 0, "g_ndConfig.m_simpleSqlProxyPort >= 0", SIMPLE_SQL_PROXY_CLIENT_FILE,
                      "CheckSocket", 0xcc, "Please initialize g_ndConfig.m_simpleSqlProxyPort!");
        int32_t port = g_1524a70.field_c4;
        if (s_portOverride >= 0)
            port = s_portOverride;
        s_port = port;
        if (s_port < 0) {
            printf("Failed to open simple sql proxy socket for string hashing. (%s:%u)\n", s_host, s_port);
            CloseSocket();
            s_failed = true;
            return false;
        }
        Unk_NetAddress addr;
        sub_0c82fe0(&addr);
        ResolveAddressByName(&addr, s_host, s_port);
        CreateSocket(&s_socket, 0);
        sub_0c83f70(&s_socket, &addr);
        if (!sub_0c83090(&s_socket)) {
            printf("Failed to open simple sql proxy socket for string hashing. (%s:%u)\n", s_host, s_port);
            CloseSocket();
            s_failed = true;
        }
    }
    return sub_0c83090(&s_socket);
}

// @func 0x009af9b0
// Sends a query and parses the reply.  Returns the last ParseLine result, -1 without
// a connection or on a receive error, -2 for a reply without the "len " header, -3 for
// a reply longer than the buffer.  Caller sub_08b4390.
int sub_09af9b0(const char* query, Unk_SqlProxyResult* pResult)
{
    CheckSocket();
    if (!sub_0c83090(&s_socket))
        return -1;
    sub_0c83690(&s_socket, query, strlen(query));
    pResult->Clear();
    int32_t received = 0;
    int32_t len = -1;
    for (;;) {
        int n = Receive(&s_socket, s_buffer + received, 0x400 - received);
        if (n <= 0)
            return -1;
        received += n;
        if (len < 0 && received >= 0xd) {
            if (strncmp("len ", s_buffer, 4))
                return -2;
            len = (int32_t)_Stoul(s_buffer + 4, NULL, 10);
            if ((uint32_t)len > 0x3ff)
                return -3;
        }
        if (len > 0 && received >= len)
            break;
    }
    s_buffer[len] = 0;
    int result = 0;
    for (char* pLine = strtok(s_buffer, "\n"); pLine; pLine = strtok(NULL, "\n")) {
        result = pResult->ParseLine(pLine);
        if (result <= 0)
            break;
    }
    sub_0c83e40(&s_socket);
    return result;
}

// @func 0x009afcb0
// Inlined into sub_09af9b0.
void sub_09afcb0(Unk_SqlProxyResult* pResult)
{
    pResult->Clear();
}

// @func 0x009afcd0
// One reply line: 1 to continue, 0 when complete, -1 when there are too many values.
int Unk_SqlProxyResult::ParseLine(char* pLine)
{
    if (m_haveValues) {
        if (m_numValues > 0xfe)
            return -1;
        m_values[m_numValues] = pLine;
        m_numValues++;
        if (m_numValues == (int32_t)(m_numCols * m_numRows))
            return 0;
        return 1;
    }
    if (!strncmp(pLine, "len", 3))
        return 1;
    if (!strcmp(pLine, "end"))
        return 0;
    if (!strncmp(pLine, "res", 3))
        m_res = _Stoul(pLine + 4, NULL, 10);
    else if (!strncmp(pLine, "id", 2))
        m_id = _Stoul(pLine + 3, NULL, 10);
    else if (!strncmp(pLine, "col", 3))
        m_numCols = _Stoul(pLine + 4, NULL, 10);
    else if (!strncmp(pLine, "row", 3))
        m_numRows = _Stoul(pLine + 4, NULL, 10);
    else if (!strcmp(pLine, "go")) {
        m_haveValues = true;
        if (m_numCols * m_numRows == 0)
            return 0;
    } else
        printf("unrecognized response %s\n", pLine);
    return 1;
}

// @func 0x009afe80
// Copies src with a backslash before every quote and backslash (SQL string escape).
void sub_09afe80(char* dst, const char* src)
{
    for (;;) {
        char c = *src;
        if (c == '\'' || c == '\\')
            *dst++ = '\\';
        else if (!c)
            break;
        *dst = c;
        src++;
        dst++;
    }
    *dst = 0;
}

// @func 0x009afec0 sym=_GLOBAL__sub_I_simple_sql_proxy_client.cpp
// Static initialisation: the socket constructor (init_array entry 0x1555208).
