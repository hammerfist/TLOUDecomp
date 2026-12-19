// facebook.cpp
//
// TU 1019 (0x98a780..0x98de13, 52 functions).  Reconstruction by o55-ndnet-8.
// Original path (assert file string of CompareFacebookFriends, 0x98c9d0):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/facebook.cpp
//
// Facebook support (Unk_Facebook, the global g_16e45e0; layout in unk/sce-net.h):
//  * sign-in through libSceNpSns (silent access token) or the Facebook dialog, on the
//    'Facebook SignIn' thread (sub_098b0f0), which then fetches the own id/name and the
//    friend list from the Graph API (http.cpp GET, JSON_parser callbacks);
//  * the NP ids of the friends from a 'facebook-server' TCP connection (TU 1041 framed
//    records: 'facebook-set <online id> <own id>', 'facebook-get-npid <id> ...', answers
//    one line per friend, '+<online id>' when known) and sceNpLookupNpId;
//  * friend sort (bigsort.h QuickSort instance with CompareFacebookFriends) and shuffle;
//  * multipart/form-data uploads (video, photo, feed post) through http.cpp POST with an
//    upload source object (vtables 0x14e98d0 and 0x14e9900, defined here).
// The upload body for files is the static s_uploadBody (0x16e47d8, accessed with direct
// rip-relative stores); the feed post builds the same kind of body on the stack.
//
// Nothing names the class or its members except the comparator's assert.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT
#include "unk/startup.h"         // g_1524a70, g_1b76778, g_153d958, PushAllocator, PopAllocator,
                                 // InitializeThreadAllocStack, sub_0c7d010
#include "unk/corelib-memory.h"  // FreeThreadAllocStack, sub_0c7cf50
#include "unk/ndlib-io.h"        // Unk_FileSystem (sub_0a489b0/0a48ab0/0a48b00/0a48c90), Unk_JsonConfig
#include "unk/script.h"          // StringToStringId
#include "unk/sce-net.h"         // Unk_Facebook, Unk_NdNetInfo, Unk_9a7fb0, sceNpSns*, sub_0990a90, ...
#include "../../corelib/system/platform/thread-ps4.h"   // CreateThread, sub_0c82090, sub_0c823c0/3e0/3f0

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/facebook.cpp";

// multipart boundary (image text)
#define FB_BOUNDARY "----------------------------$$NaUgHtYdOg$$UnChArTeD3$$"

// ---------------------------------------------------------------------------
// File-local helpers and types
// ---------------------------------------------------------------------------

// Seconds since start from the time-stamp counter (inline; same shape as
// submit-done-keep-alive.cpp).
static inline float Unk_SecondsSinceStart()
{
    const uint64_t start = g_1b76778;
    const uint64_t elapsed = __builtin_ia32_rdtsc() - start;
    const uint64_t freq = g_153d958;
    const uint64_t secs = elapsed / freq;
    return (float)secs + (float)(elapsed - secs * freq) / (float)freq;
}

static inline Unk_Thread *Unk_FbThread(Unk_Facebook *fb)
{
    return (Unk_Thread *)fb->m_thread;
}

// File upload body (s_uploadBody, 0x16e47d8; 0x1710 bytes).  File-local overlay: no
// other TU touches it.
struct Unk_FbUploadBody {
    const char *GetData(uint64_t offset, uint64_t *pSize);   // 0x98cfc0

    char         header[0x200];     // +0x000 [V] multipart header before the file data
    char         trailer[0x4b0];    // +0x200 [V] form fields after the file data
    int32_t      headerLen;         // +0x6b0 [V]
    int32_t      trailerLen;        // +0x6b4 [V]
    int32_t      fh;                // +0x6b8 [V] engine file handle
    uint32_t     pad_6bc;
    Unk_FileStat stat;              // +0x6c0 [V] field_00 = file size
    char         buffer[0x1000];    // +0x710 [V] read buffer
};
static Unk_FbUploadBody s_uploadBody;   // 0x16e47d8

// Feed post body (stack, 0x1208 bytes) [V 0x98d611].  GetData is inline only (0x98ddb0).
struct Unk_FbPostBody {
    const char *GetData(uint64_t offset, uint64_t *pSize)
    {
        if ((uint64_t)(int64_t)headerLen > offset) {
            *pSize = headerLen;
            return header;
        }
        if (offset - headerLen < (uint64_t)(int64_t)trailerLen) {
            *pSize = trailerLen;
            return trailer;
        }
        return NULL;
    }

    char    header[0x200];    // +0x0000 [V]
    char    trailer[0x1000];  // +0x0200 [V]
    int32_t headerLen;        // +0x1200 [V]
    int32_t trailerLen;       // +0x1204 [V]
};

// Upload source of the file uploads (vtable 0x14e98d0).
class Unk_FbFileUpload : public Unk_HttpUploadSource {
public:
    Unk_FbFileUpload(Unk_FbUploadBody *pBody, int32_t size) { m_size = size; m_pBody = pBody; }
    virtual const char *vf_00(uint64_t offset, uint64_t *pSize);   // 0x98dcc0
    virtual int32_t vf_08(const char *data, int32_t len);          // 0x98dd70
    virtual int32_t vf_10();                                       // 0x98dd90

    Unk_FbUploadBody *m_pBody;    // +0x10 [V 0x98dcce]
};

// Upload source of the feed post (vtable 0x14e9900).
class Unk_FbPostUpload : public Unk_HttpUploadSource {
public:
    Unk_FbPostUpload(Unk_FbPostBody *pBody, int32_t size) { m_size = size; m_pBody = pBody; }
    virtual const char *vf_00(uint64_t offset, uint64_t *pSize);   // 0x98ddb0
    virtual int32_t vf_08(const char *data, int32_t len);          // 0x98ddf0
    virtual int32_t vf_10();                                       // 0x98de10

    Unk_FbPostBody *m_pBody;      // +0x10 [V 0x98ddb0]
};

// JSON parse contexts of the Graph API requests (stack).
struct Unk_FbMeParse {        // [V 0x98b65a]
    int32_t  state;           // +0x00 1 'id', 2 'name'
    uint64_t id;              // +0x08
    char     name[0x80];      // +0x10
};
struct Unk_FbFriendParse {    // [V 0x98b8e8]
    int32_t       state;      // +0x00 1 'id', 2 'name'
    uint64_t      id;         // +0x08
    char          name[0x80]; // +0x10
    Unk_Facebook *pFacebook;  // +0x90
};
struct Unk_FbPhotoParse {     // [V 0x98cd05]
    int32_t state;            // +0x00 1 'height', 2 'width', 3 'source'
    int32_t width;            // +0x04
    int32_t height;           // +0x08
    char    source[0x100];    // +0x0c INFERRED size (to the end of the frame)
};

// Callbacks defined below (file order follows the image).
int     sub_098bf20(void *pCtx, int type, const Unk_JsonValue *value);
int32_t sub_098cae0(void *ctx, const char *data, int32_t len);
int     sub_098cb30(void *pCtx, int type, const Unk_JsonValue *value);
int     sub_098cbe0(void *pCtx, int type, const Unk_JsonValue *value);
int32_t sub_098d470(void *ctx, const char *data, int32_t len);

// @func 0x0098a780 sym=_ZL11sub_098a780PcmPKcz
// @func 0x0098a840 sym=_ZL11sub_098a840PKcibS0_z
ND_TU_STATIC_HELPERS(sub_098a780, sub_098a840)

// @func 0x0098a960
Unk_NpId *Unk_FacebookFriend::GetNpId() const
{
    return m_pNpId;
}

// @func 0x0098a970
// Constructor (inlined Thread constructor from thread.h first).  Only these members are
// cleared.
Unk_Facebook::Unk_Facebook()
{
    RECON_ASSERT(((uintptr_t)m_thread & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/thread.h", "Thread", 0x88);
    m_thread[0] = 0;
    m_thread[1] = 0;
    m_token[0] = 0;
    m_numFriends = 0;
    m_maxFriends = 0;
    m_myId = 0;
    m_myName[0] = 0;
    field_1e8 = false;
    m_friends = NULL;
    m_namesUsed = 0;
    m_namesSize = 0;
    m_names = NULL;
    field_140 = false;
}

// @func 0x0098aa10
// Abort: flags the abort and signs out, then aborts the pending libSceNpSns request.
int32_t Unk_Facebook::sub_098aa10()
{
    field_1e8 = true;
    field_140 = true;
    Unk_NdNetInfo *pInfo = Unk_GetNdNetInfo();
    if (pInfo)
        pInfo->field_f8 = 0;
    return sceNpSnsFacebookAbortRequest(g_16e47d0);
}

// @func 0x0098aa50
const char *sub_098aa50()
{
    return Unk_GetNdNetInfo()->vf_a0();
}

// @func 0x0098aa70
const char *sub_098aa70()
{
    return "74ad0956c5d5a59bf44242d6ff4fc9d4";
}

// @func 0x0098aa80
const char *sub_098aa80()
{
    return "d008d33af6b306d42fade958651b58ec";
}

// @func 0x0098aa90
// Allocates the friend table, the name pool (32 bytes per friend) and 16 server slots.
// 0 friends disables Facebook.  Always returns 0.
int32_t Unk_Facebook::sub_098aa90(int32_t maxFriends)
{
    m_numFriends = 0;
    if (maxFriends == 0) {
        field_140 = true;
        Unk_GetNdNetInfo()->field_f8 = 0;
        return 0;
    }
    m_maxFriends = maxFriends;
    m_friends = new Unk_FacebookFriend[maxFriends];
    m_namesUsed = 0;
    m_namesSize = maxFriends * 32;
    m_names = new char[maxFriends * 32];
    m_numServers = 0;
    m_servers = new Unk_FacebookServer[16];
    field_140 = false;
    field_1e8 = false;
    // Q14: Fetch the network status field before inspecting the token.
    auto& hasToken = Unk_GetNdNetInfo()->field_f8;
    hasToken = m_token[0] != 0;
    return 0;
}

// @func 0x0098abb0
// Frees what sub_098aa90 allocated.
int32_t Unk_Facebook::sub_098abb0()
{
    m_numFriends = 0;
    m_maxFriends = 0;
    if (m_friends) {
        delete[] m_friends;
        m_friends = NULL;
    }
    m_namesUsed = 0;
    m_namesSize = 0;
    if (m_names) {
        delete[] m_names;
        m_names = NULL;
    }
    m_numServers = 0;
    if (m_servers) {
        delete[] m_servers;
        m_servers = NULL;
    }
    return 0;
}

// @func 0x0098ac30
// Adds a server (at most 16); -1 when full.
int32_t Unk_Facebook::sub_098ac30(const char *host, int32_t port)
{
    if (m_numServers > 15)
        return -1;
    m_servers[m_numServers].host = host;
    m_servers[m_numServers].port = port;
    m_numServers++;
    return 0;
}

// @func 0x0098ac60
// Looks up the NP ids of the friends: connects to the first server, sends
// 'facebook-set <own online id> <own id>', then for each batch of up to 64 friends sends
// 'facebook-get-npid <id> <id> ...' and resolves each '+<online id>' answer line with
// sceNpLookupNpId.  The friends are taken from g_16e45e0 (not this) [V 0x98ad32].
// Returns the connect error, else 0.
int32_t Unk_Facebook::sub_098ac60()
{
    int32_t result = 0;
    if (m_numServers > 0) {
        Unk_9a7fb0 conn;
        result = conn.sub_09a8900(m_servers[0].host, m_servers[0].port, "facebook-server");
        if (result >= 0) {
            Unk_NpId selfNpId = Unk_GetNdNetInfo()->field_38;
            char buf[0xc00];
            int32_t len = snprintf(buf, sizeof(buf), "facebook-set %s %llu\n", selfNpId.data,
                                   (unsigned long long)m_myId);
            conn.sub_09a8f60(buf, len);
            // UNRESOLVED: the original also passes 0xc00 (buffer size) in edx to
            // sub_09a8fb0, which TU 1041 declares with one parameter and never reads.
            conn.sub_09a8fb0(buf);
            int32_t titleCtx = sceNpLookupCreateTitleCtx(&selfNpId);
            const int64_t total = g_16e45e0.m_numFriends;
            if (total > 0) {
                int32_t i = 0;
                do {
                    strcpy(buf, "facebook-get-npid ");
                    int32_t next = i;
                    for (int32_t k = 0; k < 64 && next < total; ++k) {
                        Unk_FacebookFriend *pFriend = g_16e45e0.sub_098b030(next);
                        char idText[0x20];
                        snprintf(idText, sizeof(idText), "%llu ", (unsigned long long)pFriend->m_id);
                        strcat(buf, idText);
                        next++;
                    }
                    strcat(buf, "\n");
                    conn.sub_09a8f60(buf, strlen(buf));
                    int32_t n = conn.sub_09a8fb0(buf);   // UNRESOLVED: 0xc00 in edx, as above
                    if (n > 0) {
                        if (field_1e8)
                            break;
                        buf[n] = 0;
                        char *save;
                        int32_t j = i;
                        for (char *tok = strtok_r(buf, "\n", &save); tok != NULL;
                             tok = strtok_r(NULL, "\n", &save), ++j) {
                            Unk_FacebookFriend *pFriend = g_16e45e0.sub_098b030(j);
                            if (tok[0] != '+')
                                continue;
                            Unk_NpId npId;
                            npId.data[0] = 0;
                            int32_t req = sceNpLookupCreateRequest(titleCtx);
                            if (req <= 0)
                                continue;
                            char onlineId[0x18];
                            strncpy(onlineId, tok + 1, 0x11);
                            printf("Lookup %s\n", onlineId);
                            if (sceNpLookupNpId(req, onlineId, &npId, NULL) == 0)
                                sub_098b060(pFriend, &npId);
                            sceNpLookupDeleteRequest(req);
                            if (field_1e8)
                                break;
                        }
                    }
                    i = next;
                } while (i < total);
            }
            conn.sub_09a82f0();
            sceNpLookupDeleteTitleCtx(titleCtx);
            return 0;
        }
        conn.sub_09a82f0();
    }
    return result;
}

// @func 0x0098b030
// Friend i; NULL when the table is full (the test compares count and capacity, not i).
Unk_FacebookFriend *Unk_Facebook::sub_098b030(int32_t i)
{
    if (m_numFriends < m_maxFriends)
        return &m_friends[i];
    return NULL;
}

// @func 0x0098b060
// Stores an NP id in the friend (allocated on first use).  `this` is not read.
int32_t Unk_Facebook::sub_098b060(Unk_FacebookFriend *pFriend, const Unk_NpId *pNpId)
{
    if (pFriend->m_pNpId == NULL)
        pFriend->m_pNpId = (Unk_NpId *)operator new(sizeof(Unk_NpId));
    *pFriend->m_pNpId = *pNpId;
    return 0;
}

// @func 0x0098b0a0
// Called by GameInitInternal with g_16e45e0.  The results of the two memory-map calls
// (context 0x34) are not used.
int32_t Unk_Facebook::sub_098b0a0(void *p)
{
    sub_0c7d010(0x34);
    sub_0c7cf50(0x34, "", 0, "");
    field_00 = p;
    return 1;
}

// @func 0x0098b0e0
// Thunk to sceNpSnsFacebookDialogTerminate.
int32_t sub_098b0e0()
{
    return sceNpSnsFacebookDialogTerminate();
}

// @func 0x0098b0f0
// 'Facebook SignIn' thread: signs in (silently when field_1e0), then fetches the own id
// and name and, in mode 0 (under allocator context 0x14), the friend list.
void *sub_098b0f0(void *arg)
{
    Unk_Facebook *fb = (Unk_Facebook *)arg;
    InitializeThreadAllocStack();
    if (fb->field_1e4 != 0) {
        fb->field_140 = false;
        if (fb->sub_098b1d0(fb->field_1e0) == 0) {
            fb->sub_098b630();
            fb->m_numFriends = 0;
        }
        sub_0c823f0(2);
        fb->m_thread[0] = 0;
        fb->m_thread[1] = 0;
    } else {
        Unk_AllocContext context;
        context.field_00 = 0x14;
        PushAllocator(&context, "", 0, "");
        fb->field_140 = false;
        if (fb->sub_098b1d0(fb->field_1e0) == 0) {
            fb->sub_098b630();
            fb->sub_098b8b0();
        }
        sub_0c823f0(2);
        fb->m_thread[0] = 0;
        fb->m_thread[1] = 0;
        PopAllocator();
    }
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x0098b1d0
// Sign-in.  silent: asks libSceNpSns for the access token (0x80552605 disables
// Facebook); otherwise, or when that fails, runs the Facebook dialog (mode 1 asks for the
// publish permissions).  Stores the token and its expiry time and the net info flag.
// Returns the last SDK result.
int32_t Unk_Facebook::sub_098b1d0(bool silent)
{
    int32_t result = 0;
    bool needDialog = !silent;
    if (silent) {
        g_16e47d0 = sceNpSnsFacebookCreateRequest();
        Unk_NpSnsFacebookAccessTokenParam param;
        memset(&param, 0, sizeof(param));
        param.fbAppId = _Stoull(Unk_GetNdNetInfo()->vf_a0(), NULL, 10);
        param.userId = sub_09a6dd0();
        param.size = sizeof(param);
        param.permissions[0] = 0;
        Unk_NpSnsFacebookAccessTokenResult token;
        memset(&token, 0, sizeof(token));
        field_140 = false;
        result = sceNpSnsFacebookGetAccessToken(g_16e47d0, &param, &token);
        if (result >= 0) {
            strncpy(m_token, token.accessToken, 0x100);
            m_tokenExpiry = (float)token.expiration + Unk_SecondsSinceStart();
            needDialog = false;
            Unk_GetNdNetInfo()->field_f8 = 1;
        } else if (result == (int32_t)0x80552605) {
            field_140 = true;
            Unk_GetNdNetInfo()->field_f8 = 0;
        }
        sceNpSnsFacebookDeleteRequest(g_16e47d0);
    }
    if (needDialog) {
        result = sceNpSnsFacebookDialogInitialize();
        if (result >= 0) {
            Unk_NpSnsFacebookDialogParam param;
            memset(&param, 0, sizeof(param));
            param.baseSize = 0x30;
            param.magic = (uint32_t)(uintptr_t)&param + 0xc0d1a109u;
            param.field_38 = 0;
            param.size = sizeof(param);
            param.fbParam.size = sizeof(param.fbParam);
            param.fbParam.fbAppId = _Stoull(Unk_GetNdNetInfo()->vf_a0(), NULL, 10);
            param.fbParam.userId = sub_09a6dd0();
            param.fbParam.permissions[0] = 0;
            if (field_1e4 == 1)
                strcpy(param.fbParam.permissions, "publish_actions,publish_stream,user_photos");
            if (sceNpSnsFacebookDialogOpen(&param) >= 0) {
                while (sceNpSnsFacebookDialogUpdateStatus() != 3)
                    sub_0c823f0(30);
                Unk_NpSnsFacebookDialogResult res;
                memset(&res, 0, sizeof(res));
                sceNpSnsFacebookDialogGetResult(&res);
                if (res.result != 0) {
                    m_token[0] = 0;
                    Unk_GetNdNetInfo()->field_f8 = 0;
                } else {
                    strncpy(m_token, res.token.accessToken, 0x100);
                    m_tokenExpiry = (float)res.token.expiration + Unk_SecondsSinceStart();
                    Unk_GetNdNetInfo()->field_f8 = 1;
                }
            }
            result = sceNpSnsFacebookDialogTerminate();
        }
    }
    return result;
}

// @func 0x0098b630
// Fetches the own id and name ('me'), up to 10 attempts one second apart.
int32_t Unk_Facebook::sub_098b630()
{
    if (sub_098bcf0() != NULL) {
        Unk_FbMeParse ctx;
        ctx.state = 0;
        ctx.id = 0;
        ctx.name[0] = 0;
        Unk_JsonConfig config;
        init_JSON_config(&config);
        config.callback = sub_098cb30;
        config.callback_ctx = &ctx;
        Unk_JsonParser *parser = new_JSON_parser(&config);
        char url[0x200];
        snprintf(url, sizeof(url), "https://graph.facebook.com/me?fields=name,id&access_token=%s",
                 sub_098bcf0());
        for (int32_t i = 0; i < 10; ++i) {
            if (sub_0990a90(url, NULL, sub_098cae0, parser) == 0)
                break;
            sub_0c823e0(1);
        }
        m_myId = ctx.id;
        strncpy(m_myName, ctx.name, 0x80);
        delete_JSON_parser(parser);
    }
    return 0;
}

// @func 0x0098b8b0
// Fetches the friend list (once: only while it is empty), up to 10 attempts one second
// apart, then the NP ids (sub_098ac60) and the sorted order (sub_098c2d0, inlined).
int32_t Unk_Facebook::sub_098b8b0()
{
    if (sub_098bcf0() != NULL && m_numFriends == 0) {
        Unk_FbFriendParse ctx;
        ctx.state = 0;
        ctx.id = 0;
        ctx.name[0] = 0;
        ctx.pFacebook = this;
        Unk_JsonConfig config;
        init_JSON_config(&config);
        config.callback = sub_098bf20;
        config.callback_ctx = &ctx;
        Unk_JsonParser *parser = new_JSON_parser(&config);
        char url[0x200];
        snprintf(url, sizeof(url),
                 "https://graph.facebook.com/me/friends?fields=name,id&access_token=%s", sub_098bcf0());
        for (int32_t i = 0; i < 10; ++i) {
            m_numFriends = 0;
            if (sub_0990a90(url, NULL, sub_098cae0, parser) == 0)
                break;
            sub_0c823e0(1);
        }
        delete_JSON_parser(parser);
        sub_098ac60();
        sub_098c2d0();
    }
    return 0;
}

// @func 0x0098bc20
// Starts the sign-in thread (dialog allowed) unless it runs.
int32_t Unk_Facebook::sub_098bc20(int32_t mode)
{
    field_1e4 = mode;
    if (!sub_0c82090(Unk_FbThread(this))) {
        field_1e0 = false;
        Unk_ThreadAttr attr;
        attr.field_00 = 0x10000;
        attr.field_08 = 0x2bb;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 0;
        strncpy(attr.field_14, "Facebook SignIn", 15);
        attr.field_14[15] = 0;
        *Unk_FbThread(this) = CreateThread(&attr, sub_098b0f0, this);
    }
    return 0;
}

// @func 0x0098bcb0
// Silent sign-in on the calling thread unless disabled or the thread runs.
int32_t Unk_Facebook::sub_098bcb0()
{
    if (field_140 || sub_0c82090(Unk_FbThread(this)))
        return 0;
    return sub_098b1d0(true);
}

// @func 0x0098bcf0
// The access token, or NULL.  When it has expired, starts a silent sign-in thread
// (priority 0x2bc) and retries after 600 s.
const char *Unk_Facebook::sub_098bcf0()
{
    if (field_140)
        return NULL;
    if (!sub_03b9ee0())
        return NULL;
    if (Unk_SecondsSinceStart() > m_tokenExpiry) {
        if (sub_0c82090(Unk_FbThread(this)))
            return NULL;
        field_1e0 = true;
        Unk_ThreadAttr attr;
        attr.field_00 = 0x10000;
        attr.field_08 = 0x2bc;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 0;
        strcpy(attr.field_14, "Facebook SignIn");
        *Unk_FbThread(this) = CreateThread(&attr, sub_098b0f0, this);
        m_tokenExpiry = Unk_SecondsSinceStart() + 600.0f;
        return NULL;
    }
    if (m_token[0])
        return m_token;
    return NULL;
}

// @func 0x0098bf20
// JSON callback of the friend list: 'id' / 'name' pairs, each complete pair added.
int sub_098bf20(void *pCtx, int type, const Unk_JsonValue *value)
{
    Unk_FbFriendParse *ctx = (Unk_FbFriendParse *)pCtx;
    if (type == 11) {
        const char *key = value->vu.str.value;
        if (strcmp(key, "id") == 0)
            ctx->state = 1;
        else if (strcmp(key, "name") == 0)
            ctx->state = 2;
        else
            ctx->state = 0;
    } else if (type == 10) {
        if (ctx->state == 2)
            strncpy(ctx->name, value->vu.str.value, 0x80);
        else if (ctx->state == 1)
            ctx->id = _Stoull(value->vu.str.value, NULL, 10);
        if (ctx->id != 0 && ctx->name[0] != 0) {
            ctx->pFacebook->sub_098c090(ctx->id, ctx->name);
            ctx->id = 0;
            ctx->name[0] = 0;
        }
        ctx->state = 0;
    }
    return 1;
}

// @func 0x0098c090
// Adds a friend (name copied into the pool) when there is room.  Returns 0.
int32_t Unk_Facebook::sub_098c090(uint64_t id, const char *name)
{
    int32_t len = (int32_t)strlen(name);
    if (m_numFriends < m_maxFriends && m_namesUsed + len < m_namesSize) {
        Unk_FacebookFriend &f = m_friends[m_numFriends];
        f.field_10 = 0;
        f.m_id = id;
        f.m_name = m_names + m_namesUsed;
        strcpy(f.m_name, name);
        m_numFriends++;
        m_namesUsed = m_namesUsed + len + 1;
    }
    return 0;
}

// @func 0x0098c130
bool Unk_Facebook::sub_098c130(uint64_t id)
{
    for (int32_t i = 0; i < m_numFriends; ++i) {
        if (m_friends[i].m_id == id)
            return true;
    }
    return false;
}

// @func 0x0098c170
Unk_FacebookFriend *Unk_Facebook::sub_098c170(uint64_t id)
{
    Unk_FacebookFriend *pFriend = m_friends;
    for (int32_t i = 0; i < m_numFriends; ++i, ++pFriend) {
        if (pFriend->m_id == id)
            return pFriend;
    }
    return NULL;
}

// @func 0x0098c1b0
// Friend whose NP online id has the string id sid.
Unk_FacebookFriend *Unk_Facebook::sub_098c1b0(uint32_t sid)
{
    if (!sub_03b9ee0())
        return NULL;
    Unk_FacebookFriend *pFriend = m_friends;
    for (int32_t i = 0; i < m_numFriends; ++i, ++pFriend) {
        if (pFriend->m_pNpId && StringToStringId(pFriend->m_pNpId->data, true) == sid)
            return pFriend;
    }
    return NULL;
}

// @func 0x0098c240
// Number of leading friends with an NP id (the sorted order puts them first).
int32_t Unk_Facebook::sub_098c240()
{
    int32_t i = 0;
    Unk_FacebookFriend *pFriend = m_friends;
    for (; i < m_numFriends; ++i, ++pFriend) {
        if (pFriend->m_pNpId == NULL)
            break;
    }
    return i;
}

// @func 0x0098c280
// Number of leading friends with an NP id and field_20 clear.
int32_t Unk_Facebook::sub_098c280()
{
    int32_t i = 0;
    if (sub_03b9ee0()) {
        Unk_FacebookFriend *pFriend = m_friends;
        for (; i < m_numFriends; ++i, ++pFriend) {
            if (pFriend->m_pNpId == NULL || pFriend->field_20)
                break;
        }
    }
    return i;
}

// @func 0x0098c2d0
// Refreshes field_20 of every friend and sorts them (32 KB index stack).  1 when aborted.
int32_t Unk_Facebook::sub_098c2d0()
{
    if (field_1e8)
        return 1;
    int32_t n = m_numFriends;
    for (int32_t i = 0; i < n; ++i) {
        m_friends[i].field_20 = false;
        if (m_friends[i].m_pNpId && sub_0c0d9b0(m_friends[i].m_pNpId) >= 0)
            m_friends[i].field_20 = true;
        n = m_numFriends;
    }
    int32_t *istack = new int32_t[0x2000];
    sub_098c3a0(m_friends, n, CompareFacebookFriends, istack, 0x8000);
    delete[] istack;
    return 0;
}

static inline void Unk_FbSwap(Unk_FacebookFriend &a, Unk_FacebookFriend &b)
{
    Unk_FacebookFriend t = a;
    a = b;
    b = t;
}

// @func 0x0098c3a0
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line
// 0x4f), the instance for friends; same algorithm as msg-mem.cpp's sub_0c86420.  The
// pivot copy is default-constructed first (cleared once in the prologue).
void sub_098c3a0(Unk_FacebookFriend *arr, int32_t n, Unk_FacebookFriendCmp cmp, int32_t *istack,
                 uint32_t bufferSize)
{
    Unk_FacebookFriend a;
    int32_t ir = n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            Unk_FbSwap(arr[k], arr[l + 1]);
            if (cmp(&arr[l], &arr[ir]) > 0)
                Unk_FbSwap(arr[l], arr[ir]);
            if (cmp(&arr[l + 1], &arr[ir]) > 0)
                Unk_FbSwap(arr[l + 1], arr[ir]);
            if (cmp(&arr[l], &arr[l + 1]) > 0)
                Unk_FbSwap(arr[l], arr[l + 1]);
            int32_t i = l + 1;
            int32_t j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                Unk_FbSwap(arr[i], arr[j]);
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize",
                         ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// @func 0x0098c950
// Order: field_10 descending, friends with an NP id first, then field_20 clear first,
// then by name.
int32_t CompareFacebookFriends(const Unk_FacebookFriend *a, const Unk_FacebookFriend *b)
{
    if (a->field_10 != b->field_10)
        return a->field_10 < b->field_10 ? 1 : -1;
    if (a->m_pNpId) {
        if (b->m_pNpId == NULL)
            return -1;
    } else {
        if (b->m_pNpId)
            return 1;
    }
    if (a->field_20) {
        if (!b->field_20)
            return 1;
    } else {
        if (b->field_20)
            return -1;
    }
    const char *nameA = a->m_name;
    const char *nameB = b->m_name;
    RECON_ASSERT(nameA && nameB, "nameA && nameB", s_file, "CompareFacebookFriends", 0x29c);
    return strcmp(nameA, nameB);
}

// @func 0x0098ca10
// Shuffles the friends (rand() % i, i from count-1 down to 1).  Returns 0.
int32_t Unk_Facebook::sub_098ca10()
{
    int32_t n = m_numFriends;
    for (int32_t i = n - 1; i > 0; --i) {
        int32_t j = rand() % i;
        Unk_FacebookFriend t = m_friends[j];
        m_friends[j] = m_friends[i];
        m_friends[i] = t;
    }
    return 0;
}

// @func 0x0098cae0
// http data callback feeding a JSON parser; the end of the data (len 0) finishes it.
int32_t sub_098cae0(void *ctx, const char *data, int32_t len)
{
    Unk_JsonParser *parser = (Unk_JsonParser *)ctx;
    if (len == 0) {
        JSON_parser_done(parser);
        return 0;
    }
    for (int32_t i = 0; i < len; ++i)
        JSON_parser_char(parser, data[i]);
    return len;
}

// @func 0x0098cb30
// JSON callback of 'me': the 'id' and 'name' values.
int sub_098cb30(void *pCtx, int type, const Unk_JsonValue *value)
{
    Unk_FbMeParse *ctx = (Unk_FbMeParse *)pCtx;
    switch (type) {
    case 11: {
        const char *key = value->vu.str.value;
        if (strcmp(key, "id") == 0)
            ctx->state = 1;
        else if (strcmp(key, "name") == 0)
            ctx->state = 2;
        break;
    }
    case 10:
        switch (ctx->state) {
        case 1:
            ctx->id = _Stoull(value->vu.str.value, NULL, 10);
            ctx->state = 0;
            break;
        case 2:
            strncpy(ctx->name, value->vu.str.value, 0x80);
            ctx->state = 0;
            break;
        default:
            ctx->state = 0;
            break;
        }
        break;
    }
    return 1;
}

// @func 0x0098cbd0
void Unk_Facebook::sub_098cbd0()
{
    m_myId = 0;
}

// @func 0x0098cbe0
// JSON callback of the photo query: the first 'source' of a picture at most 200x200.
int sub_098cbe0(void *pCtx, int type, const Unk_JsonValue *value)
{
    Unk_FbPhotoParse *ctx = (Unk_FbPhotoParse *)pCtx;
    if (type == 11) {
        const char *key = value->vu.str.value;
        if (strcmp(key, "height") == 0)
            ctx->state = 1;
        else if (strcmp(key, "width") == 0)
            ctx->state = 2;
        else if (strcmp(key, "source") == 0)
            ctx->state = 3;
    } else if (type == 10) {
        if (ctx->state == 3 && ctx->width != 0 && ctx->height <= 200 && ctx->width <= 200 &&
            ctx->height != 0 && ctx->source[0] == 0)
            strcpy(ctx->source, value->vu.str.value);
        ctx->state = 0;
    } else if (type == 5) {
        if (ctx->state == 2)
            ctx->width = (int32_t)value->vu.integer_value;
        else if (ctx->state == 1)
            ctx->height = (int32_t)value->vu.integer_value;
        ctx->state = 0;
    }
    return 1;
}

// @func 0x0098ccd0
// Source url of the user's photo at `offset` (at most 200x200) into pOutUrl, up to 10
// attempts one second apart.  Returns 0.
int32_t Unk_Facebook::sub_098ccd0(int64_t userId, int32_t offset, char *pOutUrl)
{
    if (sub_098bcf0() != NULL) {
        Unk_FbPhotoParse ctx;
        ctx.state = 0;
        ctx.width = 0;
        ctx.height = 0;
        ctx.source[0] = 0;
        Unk_JsonConfig config;
        init_JSON_config(&config);
        config.callback = sub_098cbe0;
        config.callback_ctx = &ctx;
        Unk_JsonParser *parser = new_JSON_parser(&config);
        char url[0x200];
        snprintf(url, sizeof(url),
                 "https://graph.facebook.com/%lld/photos?limit=1&offset=%i&access_token=%s",
                 (long long)userId, offset, sub_098bcf0());
        for (int32_t i = 0; i < 10; ++i) {
            if (sub_0990a90(url, NULL, sub_098cae0, parser) == 0)
                break;
            sub_0c823e0(1);
        }
        strcpy(pOutUrl, ctx.source);
        delete_JSON_parser(parser);
    }
    return 0;
}

// Buffer object of sub_098cf50, known only by these offsets (file-local overlay).
struct Unk_FbDataBuf {
    uint8_t pad_00[0x14];
    int32_t capacity;    // +0x14 [V 0x98cf6d]
    char   *data;        // +0x18 [V 0x98cf64]
};

// @func 0x0098cf50
// Copies len bytes of data into the buffer at +0x18 of `pBuf` (capacity at +0x14),
// reallocating it (operator delete, then new[]) when too small.  The first argument is
// not read (INFERRED: `this` of a method; its class is UNRESOLVED).  Returns 0.
int32_t sub_098cf50(void *self, Unk_FbDataBuf *pBuf, const void *data, int32_t len)
{
    (void)self;
    if (pBuf->data) {
        if (pBuf->capacity >= len) {
            memcpy(pBuf->data, data, len);
            return 0;
        }
        operator delete(pBuf->data);
    }
    pBuf->data = new char[len];
    memcpy(pBuf->data, data, len);
    pBuf->capacity = len;
    return 0;
}

// @func 0x0098cfc0
// Body chunk at `offset`: the whole header, then the file read in chunks of at most
// 0x1000 bytes, then the whole trailer; NULL past the end.
const char *Unk_FbUploadBody::GetData(uint64_t offset, uint64_t *pSize)
{
    uint64_t size = *pSize > 0x1000 ? 0x1000 : *pSize;
    if ((uint64_t)(int64_t)headerLen > offset) {
        *pSize = headerLen;
        return header;
    }
    uint64_t fileOffset = offset - headerLen;
    if (fileOffset < (uint64_t)stat.field_00) {
        int64_t read;
        g_1524a70.field_28->sub_0a48c90(fh, buffer, fileOffset, size, &read, 0, 0);
        *pSize = read;
        return buffer;
    }
    if (fileOffset - stat.field_00 < (uint64_t)(int64_t)trailerLen) {
        *pSize = trailerLen;
        return trailer;
    }
    return NULL;
}

// @func 0x0098d070
// Uploads a video file (multipart, file name '1.mp4') with 'title' and 'description'.
// The upload-limits request's answer is only printed.  Returns 0.
int32_t Unk_Facebook::sub_098d070(const char *path, const char *title, const char *description)
{
    if (sub_098bcf0() == NULL)
        return 0;
    char url[0x200];
    snprintf(url, sizeof(url),
             "https://api.facebook.com/method/video.getUploadLimits?access_token=%s&format=JSON",
             sub_098bcf0());
    sub_0990a90(url, NULL, sub_098d470, NULL);
    g_1524a70.field_28->sub_0a489b0(path, &s_uploadBody.fh, 0, 0);
    if (s_uploadBody.fh == 0)
        return 0;
    g_1524a70.field_28->sub_0a48b00(s_uploadBody.fh, &s_uploadBody.stat);
    char token[0x100];   // copied and not used
    strcpy(token, sub_098bcf0());
    Unk_HttpForm form;
    sub_098e000(&form);
    sub_098e010(&form, "title", title);
    sub_098e010(&form, "description", description);
    s_uploadBody.header[0] = 0;
    s_uploadBody.trailer[0] = 0;
    strcat(s_uploadBody.header, "--");
    strcat(s_uploadBody.header, FB_BOUNDARY);
    strcat(s_uploadBody.header, "\r\n");
    strcat(s_uploadBody.header, "Content-Disposition: form-data; filename=\"1.mp4\"\r\n");
    strcat(s_uploadBody.header, "Content-Type: application/octet-stream; charset=ISO-8859-1\r\n");
    strcat(s_uploadBody.header, "Content-Transfer-Encoding: binary\r\n\r\n");
    strcat(s_uploadBody.trailer, "\r\n--");
    strcat(s_uploadBody.trailer, FB_BOUNDARY);
    for (int32_t i = 0; i < form.count; ++i) {
        strcat(s_uploadBody.trailer, "\r\n");
        strcat(s_uploadBody.trailer, "Content-Disposition: form-data; name=\"");
        strcat(s_uploadBody.trailer, form.fields[i].name);
        strcat(s_uploadBody.trailer, "\"\r\n\r\n");
        strcat(s_uploadBody.trailer, form.fields[i].value);
        strcat(s_uploadBody.trailer, "\r\n--");
        strcat(s_uploadBody.trailer, FB_BOUNDARY);
    }
    strcat(s_uploadBody.trailer, "--\r\n");
    s_uploadBody.headerLen = strlen(s_uploadBody.header);
    s_uploadBody.trailerLen = strlen(s_uploadBody.trailer);
    snprintf(url, sizeof(url), "https://graph-video.facebook.com/me/videos?access_token=%s",
             sub_098bcf0());
    Unk_FbFileUpload source(&s_uploadBody, s_uploadBody.trailerLen +
                            ((int32_t)s_uploadBody.stat.field_00 + s_uploadBody.headerLen));
    sub_0991d50(&source, url);
    g_1524a70.field_28->sub_0a48ab0(s_uploadBody.fh);
    return 0;
}

// @func 0x0098d470
// http data callback of the upload-limits request: prints the answer (as the format).
int32_t sub_098d470(void *ctx, const char *data, int32_t len)
{
    (void)ctx;
    if (data && len)
        printf(data);
    return 0;
}

// @func 0x0098d490
// Posts to the feed ('message', 'name', 'link', 'caption', 'picture', 'actions') or,
// with a source, to the photos ('source', 'icon' = 'user_photos', 'name', 'picture'),
// after a silent sign-in, when g_1520b50 is set.  The body has no file part.  Returns 0.
int32_t Unk_Facebook::sub_098d490(const Unk_FacebookPost *pPost)
{
    if (sub_098bcf0() == NULL)
        return 0;
    sub_098b1d0(true);
    if (sub_098bcf0() == NULL)
        return 0;
    Unk_HttpForm form;
    sub_098e000(&form);
    if (pPost->source) {
        sub_098e010(&form, "source", pPost->source);
        sub_098e010(&form, "icon", "user_photos");
        if (pPost->name)
            sub_098e010(&form, "name", pPost->name);
        if (pPost->picture)
            sub_098e010(&form, "picture", pPost->picture);
    } else {
        if (pPost->message)
            sub_098e010(&form, "message", pPost->message);
        if (pPost->name)
            sub_098e010(&form, "name", pPost->name);
        if (pPost->link)
            sub_098e010(&form, "link", pPost->link);
        if (pPost->caption)
            sub_098e010(&form, "caption", pPost->caption);
        if (pPost->picture)
            sub_098e010(&form, "picture", pPost->picture);
        if (pPost->actions)
            sub_098e010(&form, "actions", pPost->actions);
    }
    sub_098e010(&form, "access_token", sub_098bcf0());
    Unk_FbPostBody body;
    body.header[0] = 0;
    body.trailer[0] = 0;
    strcat(body.header, "--");
    strcat(body.header, FB_BOUNDARY);
    strcat(body.header, "\r\n");
    strcat(body.header, "Content-Type: application/octet-stream; charset=ISO-8859-1\r\n");
    strcat(body.header, "Content-Transfer-Encoding: binary\r\n\r\n");
    strcat(body.trailer, "\r\n--");
    strcat(body.trailer, FB_BOUNDARY);
    for (int32_t i = 0; i < form.count; ++i) {
        strcat(body.trailer, "\r\n");
        strcat(body.trailer, "Content-Disposition: form-data; name=\"");
        strcat(body.trailer, form.fields[i].name);
        strcat(body.trailer, "\"\r\n\r\n");
        strcat(body.trailer, form.fields[i].value);
        strcat(body.trailer, "\r\n--");
        strcat(body.trailer, FB_BOUNDARY);
    }
    strcat(body.trailer, "--\r\n");
    body.headerLen = strlen(body.header);
    body.trailerLen = strlen(body.trailer);
    if (g_1520b50) {
        char url[0x200];
        snprintf(url, sizeof(url), pPost->source ? "https://graph.facebook.com/me/photos"
                                                 : "https://graph.facebook.com/me/feed");
        Unk_FbPostUpload source(&body, body.trailerLen + body.headerLen);
        sub_0991d50(&source, url);
    }
    return 0;
}

// @func 0x0098d8f0
// Uploads the photo file pPost->source (multipart, file name 'test-photo.jpg') with
// 'name' = pPost->caption, signing in silently first when there is no token.  Returns 0.
int32_t Unk_Facebook::sub_098d8f0(const Unk_FacebookPost *pPost)
{
    if (sub_098bcf0() == NULL)
        sub_098b1d0(true);
    if (sub_098bcf0() == NULL)
        return 0;
    g_1524a70.field_28->sub_0a489b0(pPost->source, &s_uploadBody.fh, 0, 0);
    if (s_uploadBody.fh == 0)
        return 0;
    g_1524a70.field_28->sub_0a48b00(s_uploadBody.fh, &s_uploadBody.stat);
    char token[0x100];   // copied and not used
    strcpy(token, sub_098bcf0());
    Unk_HttpForm form;
    sub_098e000(&form);
    sub_098e010(&form, "name", pPost->caption);
    s_uploadBody.header[0] = 0;
    s_uploadBody.trailer[0] = 0;
    strcat(s_uploadBody.header, "--");
    strcat(s_uploadBody.header, FB_BOUNDARY);
    strcat(s_uploadBody.header, "\r\n");
    strcat(s_uploadBody.header, "Content-Disposition: form-data; filename=\"test-photo.jpg\"\r\n");
    strcat(s_uploadBody.header, "Content-Type: application/octet-stream; charset=ISO-8859-1\r\n");
    strcat(s_uploadBody.header, "Content-Transfer-Encoding: binary\r\n\r\n");
    strcat(s_uploadBody.trailer, "\r\n--");
    strcat(s_uploadBody.trailer, FB_BOUNDARY);
    for (int32_t i = 0; i < form.count; ++i) {
        strcat(s_uploadBody.trailer, "\r\n");
        strcat(s_uploadBody.trailer, "Content-Disposition: form-data; name=\"");
        strcat(s_uploadBody.trailer, form.fields[i].name);
        strcat(s_uploadBody.trailer, "\"\r\n\r\n");
        strcat(s_uploadBody.trailer, form.fields[i].value);
        strcat(s_uploadBody.trailer, "\r\n--");
        strcat(s_uploadBody.trailer, FB_BOUNDARY);
    }
    strcat(s_uploadBody.trailer, "--\r\n");
    s_uploadBody.headerLen = strlen(s_uploadBody.header);
    s_uploadBody.trailerLen = strlen(s_uploadBody.trailer);
    char url[0x200];
    snprintf(url, sizeof(url), "https://graph-video.facebook.com/me/photos?access_token=%s",
             sub_098bcf0());
    Unk_FbFileUpload source(&s_uploadBody, s_uploadBody.trailerLen +
                            ((int32_t)s_uploadBody.stat.field_00 + s_uploadBody.headerLen));
    sub_0991d50(&source, url);
    g_1524a70.field_28->sub_0a48ab0(s_uploadBody.fh);
    return 0;
}

// @func 0x0098dcc0
const char *Unk_FbFileUpload::vf_00(uint64_t offset, uint64_t *pSize)
{
    return m_pBody->GetData(offset, pSize);
}

// @func 0x0098dd70
// Response text: printed.
int32_t Unk_FbFileUpload::vf_08(const char *data, int32_t len)
{
    if (data && len)
        printf("%s", data);
    return 0;
}

// @func 0x0098dd90
int32_t Unk_FbFileUpload::vf_10()
{
    return 0;
}

// @func 0x0098dda0
// Slot +0x18 of both upload vtables (base class implementation).
int32_t Unk_HttpUploadSource::vf_18()
{
    return 0;
}

// @func 0x0098ddb0
const char *Unk_FbPostUpload::vf_00(uint64_t offset, uint64_t *pSize)
{
    return m_pBody->GetData(offset, pSize);
}

// @func 0x0098ddf0
int32_t Unk_FbPostUpload::vf_08(const char *data, int32_t len)
{
    if (data && len)
        printf("%s", data);
    return 0;
}

// @func 0x0098de10
int32_t Unk_FbPostUpload::vf_10()
{
    return 0;
}
