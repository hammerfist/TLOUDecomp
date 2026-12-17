// web-api.cpp
//
// TU 1409 (0xc087c0..0xc0bba3, 47 functions).  Reconstruction by o55-ndnet-3.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/web-api.cpp
//
// Wrapper around libSceNpWebApi (Unk_WebApi, the object at g_1a92110): context and push
// event set-up, one synchronous request function (Request, 0xc09520) and the users of it
// (presence, friend list, sessions and invitations, activity feed, commerce container).
// Responses are streamed into one of five handler objects defined here (vtables
// 0x14f2b70..0x14f2bf0, two slots each); three of them feed a JSON parser (TU 1172).
//
// Every SDK call goes through the result check sub_09a6e20 (TU 1040) with its expression
// text; a negative result is followed by two sub_0c84ff0(0x16, 1 / 0) calls, the remains of
// a compiled-out message on channel 0x16 (INFERRED).  The handler classes are used by no
// other TU and are declared here (file-local overlay).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT, RECON_ASSERTF
#include "unk/startup.h"       // g_1524a70, sub_0c7d010, sub_0c84610, sub_0c84a70
#include "unk/msg.h"           // sub_0c84ff0, ScopedTempAllocator
#include "unk/ndlib-io.h"      // Unk_JsonConfig, JSON_parser*, g_1743038
#include "unk/text.h"          // sub_0be50f0, g_1a89460
#include "unk/save.h"          // sub_09b0ec0, sub_09b0ed0
#include "unk/sce-net.h"       // Unk_WebApi, sceNpWebApi*, Unk_NpTimeout, ...
#include "../../corelib/system/platform/mutex-ps4.h"       // Lock, Unlock, CreateMutex, DestroyMutex
#include "../../corelib/system/platform/semaphore-ps4.h"   // Wait, Post

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/web-api.cpp";

// ---------------------------------------------------------------------------
// File-local helpers (inline; no code of their own in the image)
// ---------------------------------------------------------------------------

// 'g_ndConfig.m_pNetInfo' (check text): the pointer at g_1524a70 + 0x10.
static inline uint8_t* Unk_NetInfo()
{
    return *(uint8_t**)((uint8_t*)&g_1524a70 + 0x10);
}

// '&g_ndConfig.m_pNetInfo->GetNpId()->handle' (check text): net info + 0x38; also printed
// with %s as the local user's online id.
static inline const char* Unk_LocalOnlineId()
{
    return (const char*)(Unk_NetInfo() + 0x38);
}

// The two calls left by a compiled-out message on channel 0x16 (INFERRED).
static inline void Unk_Channel16Msg()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// Result check without the failure message.
static inline int32_t Unk_NpCall(int32_t result, const char* expr)
{
    return sub_09a6e20("", 0, "", result, 0, 0, "%s", expr);
}

// Result check; a negative result leaves the channel 0x16 message.
static inline int32_t Unk_NpCheck(int32_t result, const char* expr)
{
    int32_t r = Unk_NpCall(result, expr);
    if (r < 0)
        Unk_Channel16Msg();
    return r;
}

// Unnamed mutex creation (descriptor kind 0, name NULL), repeated for each mutex.
static inline void Unk_CreateMutex(void* pMutex)
{
    Unk_MutexDesc desc;
    desc.field_00 = 0;
    sub_0c81730(&desc, NULL);
    CreateMutex(&desc, (Unk_Mutex*)pMutex);
}

// Inlined Mutex constructor (corelib/system/platform/mutex.h line 0x47): alignment assert,
// then the 32-byte object is cleared.
static inline void Unk_MutexCtor(uint64_t* pMutex)
{
    RECON_ASSERT(((uintptr_t)pMutex & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    for (int i = 0; i < 4; i++)
        pMutex[i] = 0;
}

// JSON_parser value types (library-match, TU 1172).
enum {
    kJsonArrayBegin  = 1,
    kJsonArrayEnd    = 2,
    kJsonObjectBegin = 3,
    kJsonObjectEnd   = 4,
    kJsonInteger     = 5,
    kJsonTrue        = 8,
    kJsonString      = 10,
    kJsonKey         = 11,
};

// ---------------------------------------------------------------------------
// Response handlers (file-local; class names UNRESOLVED)
// ---------------------------------------------------------------------------

// vtable 0x14f2b70: prints the response (g_153bec8, 8 bytes).
class Unk_WebApiPrintHandler : public Unk_WebApiHandler {
public:
    virtual void    vf_00();
    virtual int32_t Parse(const char* pData, int32_t size);
};

// vtable 0x14f2b90: decodes a base64 session record (g_153bed0, 0x40 bytes).
class Unk_WebApiInvitationHandler : public Unk_WebApiHandler {
public:
    virtual void    vf_00();
    virtual int32_t Parse(const char* pData, int32_t size);

    Unk_WebApiInvitation m_invitation;   // +0x08 [N] 'len == sizeof(m_invitation)'
};

// Record handed to g_1a92210.sub_0c0c740 for each friend (0xd8 bytes on the stack).
struct Unk_WebApiFriend {
    Unk_NpId npId;                // +0x00 [V]
    uint8_t  field_24[0x34];      // +0x24 zero here
    char     avatarUrl[0x80];     // +0x58 [V]
};

// vtable 0x14f2bb0: presence / friend list parser (g_153bf10, 0x550 bytes).
class Unk_WebApiPresenceHandler : public Unk_WebApiHandler {
public:
    virtual void    vf_00();
    virtual int32_t Parse(const char* pData, int32_t size);
    static int sub_0c0aed0(void* ctx, int type, const Unk_JsonValue* value);   // parser callback
    int JsonCallback(void* ctx, int type, const Unk_JsonValue* value);           // [N]

    int32_t         m_depthStack;          // +0x008 [N] 'm_depthStack >= 0 && m_depthStack < 16'
    int32_t         m_stack[16];           // +0x00c [V] key id per depth (1 array, 2 object)
    uint8_t         pad_4c[4];
    Unk_JsonConfig  m_jsonConfig;          // +0x050 [V]
    Unk_JsonParser* m_pParser;             // +0x070 [V]
    bool            field_78;              // +0x078 [V] "onlineStatus" == "online"
    char            field_79[0x100];       // +0x079 [V] "titleName"
    char            field_179[0x100];      // +0x179 [V] "gameData" (base64)
    char            field_279[0x100];      // +0x279 [V] title name to compare with
    char            field_379[0x80];       // +0x379 [V] "avatarUrl"
    char            field_3f9[0x100];      // +0x3f9 [V] "sessionId"
    bool            field_4f9;             // +0x4f9 [V] "platform" == "ps4"
    Unk_NpId        m_npId;                // +0x4fa [N] check text of ParseNpId
    uint8_t         pad_51e[2];
    int32_t         field_520;             // +0x520 [V] "totalResults"
    uint8_t         pad_524[0xc];
    alignas(16) uint64_t m_mutex[4];       // +0x530 [V] Unk_Mutex
};

// vtable 0x14f2bd0: invitation list parser (g_153c460, 0x2c0 bytes).
class Unk_WebApiInvitesHandler : public Unk_WebApiHandler {
public:
    virtual void    vf_00();
    virtual int32_t Parse(const char* pData, int32_t size);
    static int sub_0c0b4c0(void* ctx, int type, const Unk_JsonValue* value);
    int JsonCallback(void* ctx, int type, const Unk_JsonValue* value);           // [N]

    int32_t         field_08;              // +0x008 [V] current key (2 id, 3 expired, 4 usedFlag)
    bool            field_0c;              // +0x00c [V] this invitation already discounted
    uint8_t         pad_0d[3];
    Unk_JsonConfig  m_jsonConfig;          // +0x010 [V]
    Unk_JsonParser* m_pParser;             // +0x030 [V]
    char            field_38[10][0x3d];    // +0x038 [V] invitation ids
    uint8_t         pad_29a[2];
    int32_t         m_numInvites;          // +0x29c [N] 'm_numInvites > 0'
    alignas(16) uint64_t m_mutex[4];       // +0x2a0 [V] Unk_Mutex
};

// Commerce container records (layout from the copies in the commerce JsonCallback).
struct Unk_WebApiSku {                      // 0x108 bytes
    uint32_t annotation;                    // +0x00 [V] "annotation"; tested > 0x3fffffff
    bool     purchasable;                   // +0x04 [V] "is_purchaseable"
    char     label[0x80];                   // +0x05 [V] "label"
    char     displayPrice[0x80];            // +0x85 [V] "display_price"
};
struct Unk_WebApiImage {                    // 0x204 bytes
    int32_t  type;                          // +0x000 [V] "type"
    char     url[0x200];                    // +0x004 [V] "url"
};
struct Unk_WebApiProduct {                  // 0x50c bytes
    char            name[0x200];            // +0x000 [V] "name"
    Unk_WebApiImage image;                  // +0x200 [V]
    Unk_WebApiSku   sku;                    // +0x404 [V]
};

// vtable 0x14f2bf0: commerce container parser (g_153c720, 0x8b0 bytes).
class Unk_WebApiCommerceHandler : public Unk_WebApiHandler {
public:
    virtual void    vf_00();
    virtual int32_t Parse(const char* pData, int32_t size);
    static int sub_0c0b620(void* ctx, int type, const Unk_JsonValue* value);
    int JsonCallback(void* ctx, int type, const Unk_JsonValue* value);           // [N]

    Unk_WebApiSku     m_sku;               // +0x008 [V]
    Unk_WebApiImage   m_image;             // +0x110 [V]
    Unk_WebApiProduct m_product;           // +0x314 [V]
    int32_t           m_depthStack;        // +0x820 [N]
    int32_t           m_stack[16];         // +0x824 [V]
    uint8_t           pad_864[4];
    Unk_JsonConfig    m_jsonConfig;        // +0x868 [V]
    Unk_JsonParser*   m_pParser;           // +0x888 [V]
    alignas(16) uint64_t m_mutex[4];       // +0x890 [V] Unk_Mutex
};

// .data objects (vtable pointer only, the rest zero).  INFERRED: defined in this TU (only
// this TU references them; their vtables hold this TU's functions).
Unk_WebApiPrintHandler      g_153bec8;
Unk_WebApiInvitationHandler g_153bed0;
Unk_WebApiPresenceHandler   g_153bf10;
Unk_WebApiInvitesHandler    g_153c460;
Unk_WebApiCommerceHandler   g_153c720;

// @func 0x00c087c0 sym=_ZL11sub_0c087c0PcmPKcz
// @func 0x00c08880 sym=_ZL11sub_0c08880PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c087c0, sub_0c08880)

// @func 0x00c089a0 sym=_ZN10Unk_WebApiC2Ev
// No caller in the image.  The alignment assert is the inlined Mutex constructor of +0x90.
Unk_WebApi::Unk_WebApi()
{
    Unk_MutexCtor(m_mutex);
    m_initialized = false;
    field_1c.data[0] = 0;
    field_b0.data[0] = 0;
}

static void extdPushEventCallbackFunc(int32_t userCtxId, int32_t callbackId,
                                      const char* pNpServiceName, uint32_t npServiceLabel,
                                      const char* pTo, const char* pFrom,
                                      const Unk_NpPushEventDataType* pDataType);
static void servicePushEventCallbackFunc(int32_t userCtxId, int32_t callbackId,
                                         const char* pNpServiceName, uint32_t npServiceLabel,
                                         const char* pTo, const char* pFrom,
                                         const Unk_NpPushEventDataType* pDataType);

// @func 0x00c08a10 sym=_ZN10Unk_WebApi11sub_0c08a10Ev
// Init: library and user contexts, the extended push filter for presence / friend list
// changes, the three JSON handlers and the request mutex.
void Unk_WebApi::sub_0c08a10()
{
    if (m_initialized)
        return;

    // GetHttpLibCtx(), Memory::GetSize(ALLOCATION_NP_POOL_1) (check text; 0x24 is the id).
    m_webApiCtxId = Unk_NpCheck(sceNpWebApiInitialize(sub_098eec0(), sub_0c7d010(0x24)),
        "sceNpWebApiInitialize(GetHttpLibCtx(), Memory::GetSize(ALLOCATION_NP_POOL_1))");
    m_webApiUserCtxId = Unk_NpCheck(sceNpWebApiCreateContext(m_webApiCtxId, Unk_LocalOnlineId()),
        "sceNpWebApiCreateContext(m_webApiCtxId, &g_ndConfig.m_pNetInfo->GetNpId()->handle)");

    Unk_NpPushEventDataType dataType[2] = {};
    snprintf(dataType[0].val, sizeof(dataType[0].val) - 1, "np:service:presence:onlineStatus");
    snprintf(dataType[1].val, sizeof(dataType[1].val) - 1, "np:service:friendlist:friend");
    Unk_NpExtdPushEventFilterParam filterParam[2] = {
        { dataType[0], NULL, 0 },
        { dataType[1], NULL, 0 },
    };

    int32_t handleId = Unk_NpCheck(sceNpWebApiCreateHandle(m_webApiCtxId),
                                   "sceNpWebApiCreateHandle(m_webApiCtxId)");
    m_pushFilterId = Unk_NpCheck(sceNpWebApiCreateExtdPushEventFilter(m_webApiCtxId, handleId, NULL,
                                                                     0xffffffff, filterParam, 2),
        "sceNpWebApiCreateExtdPushEventFilter(m_webApiCtxId, handleId, SCE_NP_WEBAPI_NP_SERVICE_NAME_NONE, "
        "SCE_NP_INVALID_SERVICE_LABEL, filterParam, ARRAY_COUNT(filterParam))");
    m_pushCallbackId = Unk_NpCheck(sceNpWebApiRegisterExtdPushEventCallback(m_webApiUserCtxId,
                                       m_pushFilterId, extdPushEventCallbackFunc, NULL),
        "sceNpWebApiRegisterExtdPushEventCallback(m_webApiUserCtxId, m_pushFilterId, "
        "extdPushEventCallbackFunc, NULL)");

    field_f0 = false;

    init_JSON_config(&g_153bf10.m_jsonConfig);
    g_153bf10.m_jsonConfig.callback = Unk_WebApiPresenceHandler::sub_0c0aed0;
    g_153bf10.m_jsonConfig.callback_ctx = &g_153bf10;
    g_153bf10.field_279[0] = 0;
    Unk_CreateMutex(g_153bf10.m_mutex);

    init_JSON_config(&g_153c460.m_jsonConfig);
    g_153c460.m_jsonConfig.callback = Unk_WebApiInvitesHandler::sub_0c0b4c0;
    g_153c460.m_jsonConfig.callback_ctx = &g_153c460;
    Unk_CreateMutex(g_153c460.m_mutex);

    init_JSON_config(&g_153c720.m_jsonConfig);
    g_153c720.m_jsonConfig.callback = Unk_WebApiCommerceHandler::sub_0c0b620;
    g_153c720.m_jsonConfig.callback_ctx = &g_153c720;
    Unk_CreateMutex(g_153c720.m_mutex);

    field_80 = -1;
    field_4c.data[0] = 0;
    m_serviceFilterId = -1;
    Unk_CreateMutex(m_mutex);
    m_initialized = true;
}

// @func 0x00c08e80 sym=_ZL25extdPushEventCallbackFunciiPKcjS0_S0_PK23Unk_NpPushEventDataType
// extdPushEventCallbackFunc [string-evidence: the Register check text names it].
// Ignores events whose sender and receiver are the same user.
static void extdPushEventCallbackFunc(int32_t userCtxId, int32_t callbackId,
                                      const char* pNpServiceName, uint32_t npServiceLabel,
                                      const char* pTo, const char* pFrom,
                                      const Unk_NpPushEventDataType* pDataType)
{
    if (pTo && pFrom && strcmp(pTo, pFrom) == 0)
        return;
    if (!g_1a92110.field_f0)
        return;

    if (strcmp(pDataType->val, "np:service:friendlist:friend") == 0)
        g_1a92210.sub_0c0c510();
    if (pFrom && strcmp(pDataType->val, "np:service:presence:onlineStatus") == 0)
        g_1a92210.sub_0c0cc20(pFrom, 0);
}

// @func 0x00c08f20 sym=_ZN10Unk_WebApi11sub_0c08f20Ev
// Recreates the user context and re-registers the extended push callback.
void Unk_WebApi::sub_0c08f20()
{
    if (m_webApiUserCtxId > 0)
        Unk_NpCheck(sceNpWebApiDeleteContext(m_webApiUserCtxId),
                    "sceNpWebApiDeleteContext(m_webApiUserCtxId)");
    if (m_pushCallbackId >= 0)
        Unk_NpCall(sceNpWebApiUnregisterExtdPushEventCallback(m_webApiCtxId, m_pushCallbackId),
                   "sceNpWebApiUnregisterExtdPushEventCallback(m_webApiCtxId, m_pushCallbackId)");

    m_webApiUserCtxId = Unk_NpCheck(sceNpWebApiCreateContext(m_webApiCtxId, Unk_LocalOnlineId()),
        "sceNpWebApiCreateContext(m_webApiCtxId, &g_ndConfig.m_pNetInfo->GetNpId()->handle)");
    m_pushCallbackId = Unk_NpCheck(sceNpWebApiRegisterExtdPushEventCallback(m_webApiUserCtxId,
                                       m_pushFilterId, extdPushEventCallbackFunc, NULL),
        "sceNpWebApiRegisterExtdPushEventCallback(m_webApiUserCtxId, m_pushFilterId, "
        "extdPushEventCallbackFunc, NULL)");
}

// @func 0x00c090c0 sym=_ZN10Unk_WebApi11sub_0c090c0Ev
// Service push filter "inGamePresence" for game data and invitations (threadNetInit).
void Unk_WebApi::sub_0c090c0()
{
    if (!m_initialized) {
        sub_0c08a10();
        if (!m_initialized)
            return;
    }

    int32_t handleId = Unk_NpCheck(sceNpWebApiCreateHandle(m_webApiCtxId),
                                   "sceNpWebApiCreateHandle(m_webApiCtxId)");
    Unk_NpPushEventDataType dataType[3] = {};
    snprintf(dataType[0].val, sizeof(dataType[0].val) - 1, "np:service:presence:gameData");
    snprintf(dataType[1].val, sizeof(dataType[1].val) - 1, "np:service:invitation");
    m_serviceFilterId = Unk_NpCheck(sceNpWebApiCreateServicePushEventFilter(m_webApiCtxId, handleId,
                                        "inGamePresence", 0, dataType, 2),
        "sceNpWebApiCreateServicePushEventFilter( m_webApiCtxId, handleId, \"inGamePresence\", "
        "SCE_NP_DEFAULT_SERVICE_LABEL, dataType, 2)");
    Unk_NpCheck(sceNpWebApiRegisterServicePushEventCallback(m_webApiUserCtxId, m_serviceFilterId,
                                                            servicePushEventCallbackFunc, this),
        "sceNpWebApiRegisterServicePushEventCallback( m_webApiUserCtxId, m_serviceFilterId, "
        "servicePushEventCallbackFunc, this)");
}

// @func 0x00c092b0 sym=_ZL28servicePushEventCallbackFunciiPKcjS0_S0_PK23Unk_NpPushEventDataType
// servicePushEventCallbackFunc [string-evidence: the Register check text names it].
static void servicePushEventCallbackFunc(int32_t userCtxId, int32_t callbackId,
                                         const char* pNpServiceName, uint32_t npServiceLabel,
                                         const char* pTo, const char* pFrom,
                                         const Unk_NpPushEventDataType* pDataType)
{
    if (pTo && pFrom && strcmp(pTo, pFrom) == 0)
        return;

    if (g_1a92110.field_f0 && pFrom != NULL) {
        if (strcmp(pDataType->val, "np:service:presence:gameData") == 0)
            g_1a92210.sub_0c0cc20(pFrom, 0);
        if (pFrom && strcmp(pDataType->val, "np:service:presence:onlineStatus") == 0)
            g_1a92210.sub_0c0cc20(pFrom, 0);
    }
    if (strcmp(pDataType->val, "np:service:invitation") == 0)
        g_16f7960.field_04++;
}

// @func 0x00c09370 sym=_ZN10Unk_WebApi11sub_0c09370Ev
void Unk_WebApi::sub_0c09370()
{
    if (m_serviceFilterId != -1)
        Unk_NpCall(sceNpWebApiDeleteServicePushEventFilter(m_webApiCtxId, m_serviceFilterId),
                   "sceNpWebApiDeleteServicePushEventFilter(m_webApiCtxId, m_serviceFilterId)");
}

// @func 0x00c093c0 sym=_ZN10Unk_WebApi11sub_0c093c0Ev
// Terminate.  The handler mutexes are reached through the GOT here (lea in Init).
void Unk_WebApi::sub_0c093c0()
{
    if (!m_initialized)
        return;

    DestroyMutex((Unk_Mutex*)g_153bf10.m_mutex);
    DestroyMutex((Unk_Mutex*)g_153c720.m_mutex);
    DestroyMutex((Unk_Mutex*)g_153c460.m_mutex);

    if (m_pushFilterId != -1)
        Unk_NpCall(sceNpWebApiDeleteExtdPushEventFilter(m_webApiCtxId, m_pushFilterId),
                   "sceNpWebApiDeleteExtdPushEventFilter(m_webApiCtxId, m_pushFilterId)");
    if (m_webApiUserCtxId > 0)
        Unk_NpCheck(sceNpWebApiDeleteContext(m_webApiUserCtxId),
                    "sceNpWebApiDeleteContext(m_webApiUserCtxId)");
    if (m_webApiCtxId > 0)
        Unk_NpCheck(sceNpWebApiTerminate(m_webApiCtxId), "sceNpWebApiTerminate(m_webApiCtxId)");

    DestroyMutex((Unk_Mutex*)m_mutex);
    m_initialized = false;
}

static void sub_0c09800(int64_t reqId);

// @func 0x00c09520 sym=_ZN10Unk_WebApi11sub_0c09520EPKcS1_S1_iP17Unk_WebApiHandlerii
// Request: one synchronous Web API request, serialised by the semaphore g_16e62d0 and
// guarded by a 10 s watchdog that aborts it.  requestType is the SceNpWebApiHttpMethod
// (check text); contentType 0 json, 1 multipart, 2 octet-stream.  Returns 0 or the error.
int32_t Unk_WebApi::sub_0c09520(const char* apiGroup, const char* requestPath,
                                const char* requestBody, int32_t requestType,
                                Unk_WebApiHandler* pHandler, int32_t contentType,
                                int32_t bodySize)
{
    Unk_NpTimeout timeout;
    int64_t requestId = 0;
    Wait(&g_16e62d0, 0xffffffff);

    int32_t size = 0;
    Unk_NpWebApiContentParam contentParam;
    if (requestBody) {
        size = bodySize;
        if (size <= 0)
            size = strlen(requestBody);
        contentParam = Unk_NpWebApiContentParam();
        contentParam.contentLength = size;
        switch (contentType) {
        case 0: contentParam.pContentType = "application/json; charset=utf-8"; break;
        case 1: contentParam.pContentType = "multipart/mixed; boundary=\"ndiboundary\""; break;
        case 2: contentParam.pContentType = "application/octet-stream"; break;
        }
    }

    int32_t ret = Unk_NpCheck(sceNpWebApiCreateRequest(m_webApiUserCtxId, apiGroup, requestPath,
                                                       requestType,
                                                       requestBody ? &contentParam : NULL,
                                                       &requestId),
        "sceNpWebApiCreateRequest(m_webApiUserCtxId, apiGroup, requestPath, "
        "(SceNpWebApiHttpMethod)requestType, requestBody?&contentParam:NULL, &requestId)");
    if (ret >= 0) {
        timeout.sub_09a6bc0(sub_0c09800, requestId, 10.0f);
        Unk_Channel16Msg();
        ret = 0;
        int32_t r = sub_09a6e20("", 0, "", sceNpWebApiSendRequest2(requestId, requestBody, size, NULL),
                                0, 0, "sceNpWebApiSendRequest[apiGroup=%s,requestPath=%s]",
                                apiGroup, requestPath);
        timeout.sub_09a6b50();

        int32_t total;
        if (r >= 0)
            r = sub_0c09880(requestId, pHandler, &total);
        else if (r == (int32_t)0x80552909 || r == (int32_t)0x809517d5)
            Unk_Channel16Msg();
        if (r != 0) {
            Unk_Channel16Msg();
            ret = r;
        }
    }

    if (requestId > 0)
        Unk_NpCheck(sceNpWebApiDeleteRequest(requestId), "sceNpWebApiDeleteRequest(requestId)");
    Post(&g_16e62d0);
    return ret;
}

// @func 0x00c09800 sym=_ZL11sub_0c09800l
// Watchdog callback of Request: abort the request.
static void sub_0c09800(int64_t reqId)
{
    printf("reqId = 0x%x\n", reqId);
    int32_t ret = Unk_NpCall(sceNpWebApiAbortRequest(reqId), "sceNpWebApiAbortRequest(reqId)");
    printf("Abort Web Api request, ret = 0x%x\n", ret);
}

// @func 0x00c09880 sym=_ZN10Unk_WebApi11sub_0c09880ElP17Unk_WebApiHandlerPi
// Reads the response in 4 KiB chunks into the handler.  INFERRED inline member: `this` is not
// passed by its only caller (dead argument of an ODR function).
inline int32_t Unk_WebApi::sub_0c09880(int64_t requestId, Unk_WebApiHandler* pHandler,
                                       int32_t* pTotal)
{
    ScopedTempAllocator alloc("", 0, "");
    char* buffData = new char[0x1000];
    memset(buffData, 0, 0x1000);
    pHandler->vf_00();

    int64_t total = 0;
    int32_t r;
    for (;;) {
        r = Unk_NpCall(sceNpWebApiReadData(requestId, buffData, 0x1000),
                       "sceNpWebApiReadData(requestId, buffData, bufSize)");
        if (r < 0) {
            sub_0c84610(6);
            sub_0c84a70("sceNpWebApiReadData() failed. ret = 0x%x\n", r);
            break;
        }
        pHandler->Parse(buffData, r);
        total += r;
        if (r <= 0) {
            if (pTotal)
                *pTotal = (int32_t)total;
            break;
        }
    }

    operator delete[](buffData);   // INFERRED: no NULL test before the call
    return r;
}

// @func 0x00c09990 sym=_ZN10Unk_WebApi11sub_0c09990EPKc
void Unk_WebApi::sub_0c09990(const char* pGameStatus)
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/users/%s/presence/gameStatus", Unk_LocalOnlineId());
    char body[0x80];
    snprintf(body, sizeof(body), "{\"gameStatus\":\"%s\"}", pGameStatus);
    sub_0c09520("userProfile", path, body, 2, &g_153bf10, 0, 0);
}

// @func 0x00c09a40 sym=_ZN10Unk_WebApi11sub_0c09a40EPKvi
int32_t Unk_WebApi::sub_0c09a40(const void* pGameData, int32_t size)
{
    char path[0x80];
    char body[0x200];
    char encoded[0xb0];
    sub_04181f0(encoded, pGameData, size);
    snprintf(path, sizeof(path), "/v1/users/%s/presence/gameData", Unk_LocalOnlineId());
    snprintf(body, sizeof(body), "{\"gameData\":\"%s\"}", encoded);
    return sub_0c09520("userProfile", path, body, 2, &g_153bf10, 0, 0);
}

// @func 0x00c09b00 sym=_ZN10Unk_WebApi11sub_0c09b00Ev
void Unk_WebApi::sub_0c09b00()
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/users/%s/presence/gameData", Unk_LocalOnlineId());
    sub_0c09520("userProfile", path, NULL, 3, &g_153bf10, 0, 0);
    field_f0 = false;
}

// @func 0x00c09b80 sym=_ZN10Unk_WebApi11sub_0c09b80EPKcPiS1_PvjS2_
// Presence of one user: status 4 with its decoded game data, 3 (same title) or 2.
int32_t Unk_WebApi::sub_0c09b80(const char* pOnlineId, int32_t* pStatus, const char* pTitleName,
                                void* pGameData, uint32_t gameDataSize, int32_t* pGameDataLen)
{
    char path[0x80];
    *pStatus = 0;
    snprintf(path, sizeof(path), "/v1/users/%s/presence?type=incontext", pOnlineId);
    int32_t ret = sub_0c09520("userProfile", path, NULL, 0, &g_153bf10, 0, 0);
    if (ret < 0)
        return ret;

    if (g_153bf10.field_78) {
        if (g_153bf10.field_179[0]) {
            char decoded[0x100];
            *pGameDataLen = sub_0417200(decoded, g_153bf10.field_179, sizeof(decoded));
            memcpy(pGameData, decoded, gameDataSize);
            *pStatus = 4;
            return ret;
        }
        if (strcasecmp(pTitleName, g_153bf10.field_79) == 0)
            *pStatus = 3;
        else
            *pStatus = 2;
    }
    *pGameDataLen = 0;
    return ret;
}

// @func 0x00c09cb0 sym=_ZN10Unk_WebApi11sub_0c09cb0EPKcS1_
// Friend list, 100 entries per request.
int32_t Unk_WebApi::sub_0c09cb0(const char* pOnlineId, const char* pTitleName)
{
    strcpy(g_153bf10.field_279, pTitleName);
    char path[0x100];
    snprintf(path, sizeof(path),
             "/v1/users/%s/friendList?friendStatus=friend&fields=onlineId,npId,avatarUrl"
             "&avatarSize=m&presenceType=incontext&sort=onlineStatus",
             pOnlineId);
    int32_t ret = sub_0c09520("userProfile", path, NULL, 0, &g_153bf10, 0, 0);
    int32_t totalResults = g_153bf10.field_520;
    if (totalResults > 100) {
        for (int32_t offset = 100; offset < totalResults; offset += 100) {
            snprintf(path, sizeof(path),
                     "/v1/users/%s/friendList?friendStatus=friend&fields=onlineId,npId,avatarUrl"
                     "&avatarSize=m&presenceType=incontext&sort=onlineStatus&offset=%d",
                     pOnlineId, offset);
            sub_0c09520("userProfile", path, NULL, 0, &g_153bf10, 0, 0);
        }
    }
    field_f0 = true;
    return ret;
}

// @func 0x00c09dd0 sym=_ZN10Unk_WebApi15CreateNpSessionEPK20Unk_WebApiInvitation
// CreateNpSession [string-evidence: assert function text].  Multipart body: session JSON,
// the thumbnail image and the base64 session record.  The buffers come from the scoped
// temporary allocator and are not freed.
void Unk_WebApi::CreateNpSession(const Unk_WebApiInvitation* pSession)
{
    ScopedTempAllocator alloc("", 0, "");
    if (field_80 == pSession->field_08)
        return;

    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions");
    char* requestBody = new char[0x50000];      // CONTENT_IMAGE_MAX_SIZE * 2 (assert text)
    char* pJson = new char[0x2000];
    char* pJsonPart = new char[0x2000];
    // INFERRED: net info slot +0xa8 is the maximum player count; the result is widened.
    uint8_t* pNetInfo = Unk_NetInfo();
    int64_t maxUsers = (*(int32_t (**)(uint8_t*))(*(uint8_t**)pNetInfo + 0xa8))(pNetInfo);
    char* pImage = new char[0x28000];           // CONTENT_IMAGE_MAX_SIZE
    memset(requestBody, 0, 0x50000);
    memset(pJsonPart, 0, 0x2000);

    char imagePart[0x100] = {};
    char dataPart[0x100] = {};
    char sessionType[0x20];
    strncpy(sessionType, "owner-migration", sizeof(sessionType));
    char sessionName[0x100];
    strcpy(sessionName, Unk_LocalOnlineId());
    // INFERRED: product configuration byte +0x1cc bit 3 selects the status text.
    const uint8_t* pProdCfg = (const uint8_t*)sub_09b0ec0(g_1524a70.field_00);
    char sessionStatus[0x100];
    strcpy(sessionStatus, sub_0be50f0(&g_1a89460, (pProdCfg[0x1cc] & 8) ? 0x9370719d : 0x99defcb5));
    sprintf(pJson,
            "{\"sessionType\":\"%s\",\n\"sessionPrivacy\":\"private\",\n\"sessionMaxUser\":%d,\n"
            "\"sessionName\":\"%s\",\n\"sessionStatus\":\"%s\",\n\"availablePlatforms\":[\"PS4\"]\n}",
            sessionType, maxUsers, sessionName, sessionStatus);
    snprintf(pJsonPart, 0x2000, "%s\r\n%s\r\n%s\r\n%s%ld\r\n\r\n%s\r\n\n", "--ndiboundary",
             "Content-Type:application/json; charset=utf-8", "Content-Description:session-request",
             "Content-Length:", strlen(pJson), pJson);

    // INFERRED: game interface byte +0x2e20 selects one of two root directories.
    const uint8_t* pGame = (const uint8_t*)g_1524a70.field_00;
    char imagePath[0x100];
    sprintf(imagePath, "%s/%s",
            (const char*)(pGame[0x2e20] ? pGame + 0x1598 : pGame + 0x1998),
            "vtex1/invites/thumbnail.jpg");
    int64_t imageSize = 0;
    int32_t fh;
    g_1743038.sub_0a489b0(imagePath, &fh, 0, 0);
    if (fh) {
        int64_t nRead;
        g_1743038.sub_0a48c00(fh, pImage, 0x28000, &nRead, 0, 0);
        imageSize = nRead;
        g_1743038.sub_0a48ab0(fh);
    }
    snprintf(imagePart, sizeof(imagePart), "%s\r\n%s\r\n%s\r\n%s\r\n%s%ld\r\n\r\n", "--ndiboundary",
             "Content-Type:image/jpeg", "Content-Disposition:attachment",
             "Content-Description:session-image", "Content-Length:", imageSize);

    char encoded[0x80];
    int32_t encodedLen = sub_04181f0(encoded, pSession, sizeof(*pSession));
    snprintf(dataPart, sizeof(dataPart), "\r\n%s\r\n%s\r\n%s\r\n%s\r\n%s%1d\r\n\r\n%s\r\n",
             "--ndiboundary", "Content-Type:application/octet-stream",
             "Content-Disposition:attachment", "Content-Description:changeable-session-data",
             "Content-Length:", encodedLen, encoded);

    int32_t length = 0;
    memcpy(requestBody + length, pJsonPart, strlen(pJsonPart));
    length += strlen(pJsonPart);
    memcpy(requestBody + length, imagePart, strlen(imagePart));
    length += strlen(imagePart);
    memcpy(requestBody + length, pImage, imageSize);
    length += imageSize;
    memcpy(requestBody + length, dataPart, strlen(dataPart));
    length += strlen(dataPart);
    memcpy(requestBody + length, "--ndiboundary--", 15);
    length += 15;
    RECON_ASSERTF(length < 0x50000, "length < CONTENT_IMAGE_MAX_SIZE * 2", s_file, "CreateNpSession",
                  0x514, "Session Create Request Body Length Exceeded, length: %d, size of requestBody %d",
                  length, 0x50000);

    int32_t ret = sub_0c09520("sessionInvitation", path, requestBody, 1, &g_153bf10, 1, length);
    if (ret < 0) {
        printf("Failed to create session. Error code: %x\n", ret);
    } else {
        field_80 = pSession->field_08;
        strcpy(field_4c.data, g_153bf10.field_3f9);
        printf("Create session: %s\n", field_4c.data);
    }
}

// @func 0x00c0a350 sym=_ZN10Unk_WebApi11sub_0c0a350EPKcPK20Unk_WebApiInvitation
// Uploads the session record as changeable session data.
void Unk_WebApi::sub_0c0a350(const char* pSessionId, const Unk_WebApiInvitation* pData)
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s/changeableSessionData", pSessionId);
    char body[0x80];
    sub_04181f0(body, pData, sizeof(*pData));
    int32_t ret = sub_0c09520("sessionInvitation", path, body, 2, &g_153bec8, 2, 0);
    if (ret < 0)
        printf("Error updating session data, Error code: %d\n", ret);
}

// @func 0x00c0a400 sym=_ZN10Unk_WebApi11sub_0c0a400EPc
void Unk_WebApi::sub_0c0a400(char* pSessionId)
{
    if (pSessionId[0] == 0)
        return;
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s", pSessionId);
    sub_0c09520("sessionInvitation", path, NULL, 3, &g_153bec8, 0, 0);
    printf("Terminate session: %s\n", pSessionId);
    pSessionId[0] = 0;
    field_4c.data[0] = 0;
}

// @func 0x00c0a4a0 sym=_ZN10Unk_WebApi11sub_0c0a4a0EPK19Unk_WebApiSessionId
void Unk_WebApi::sub_0c0a4a0(const Unk_WebApiSessionId* pSessionId)
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s/members", pSessionId->data);
    int32_t ret = sub_0c09520("sessionInvitation", path, NULL, 1, &g_153bec8, 0, 0);
    printf("Joining session: %s\n", pSessionId->data);
    if (ret >= 0) {
        puts("Joining session succeeded");
        field_4c = *pSessionId;
    }
}

// @func 0x00c0a560 sym=_ZN10Unk_WebApi11sub_0c0a560EPKcS1_S1_
// Sends a session invitation (multipart, buffers from the scoped temporary allocator).
void Unk_WebApi::sub_0c0a560(const char* pSessionId, const char* pTo, const char* pMessage)
{
    ScopedTempAllocator alloc("", 0, "");
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s/invitations", pSessionId);
    char* pJson = new char[0x400];
    snprintf(pJson, 0x400, "{ \"to\":[\"%s\"],\"message\":\"%s\" }", pTo, pMessage);
    char* pBody = new char[0x2000];
    snprintf(pBody, 0x2000, "%s\r\n%s\r\n%s\r\n%s%ld\r\n\r\n%s\r\n\n%s\r\n\n", "--ndiboundary",
             "Content-Type:application/json; charset=utf-8", "Content-Description:invitation-request",
             "Content-Length:", strlen(pJson), pJson, "--ndiboundary--");
    int32_t ret = sub_0c09520("sessionInvitation", path, pBody, 1, &g_153bec8, 1, 0);
    if (ret < 0)
        printf("Error sending session invitation, Error code: %d\n", ret);
}

// @func 0x00c0a6b0 sym=_ZN10Unk_WebApi11sub_0c0a6b0EPKc
void Unk_WebApi::sub_0c0a6b0(const char* pSessionId)
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s/members/%s", pSessionId, Unk_LocalOnlineId());
    sub_0c09520("sessionInvitation", path, NULL, 3, &g_153bec8, 0, 0);
    printf("Leaving session: %s\n", pSessionId);
    field_4c.data[0] = 0;
}

// @func 0x00c0a750 sym=_ZN10Unk_WebApi11sub_0c0a750EPK23Unk_WebApiInvitationRefPK19Unk_WebApiSessionId
// Stores an accepted invitation (initialises the object first if needed).
void Unk_WebApi::sub_0c0a750(const Unk_WebApiInvitationRef* pInvitation,
                             const Unk_WebApiSessionId* pSessionId)
{
    if (!m_initialized)
        sub_0c08a10();
    field_b0 = *pInvitation;
    field_1c = *pSessionId;
}

// @func 0x00c0a7b0 sym=_ZNK10Unk_WebApi11sub_0c0a7b0Ev
bool Unk_WebApi::sub_0c0a7b0() const
{
    return field_b0.data[0] != 0;
}

// @func 0x00c0a7c0 sym=_ZN10Unk_WebApi11sub_0c0a7c0EP20Unk_WebApiInvitation
// Consumes the pending invitation: optionally fetches the session record, then marks the
// invitation used.
bool Unk_WebApi::sub_0c0a7c0(Unk_WebApiInvitation* pOut)
{
    Unk_WebApiInvitationRef invitation = field_b0;
    field_b0.data[0] = 0;
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/sessions/%s/changeableSessionData", field_1c.data);
    if (pOut) {
        int32_t ret = sub_0c09520("sessionInvitation", path, NULL, 0, &g_153bed0, 0, 0);
        field_1c.data[0] = 0;
        if (ret < 0)
            return false;
    } else {
        field_1c.data[0] = 0;
    }

    snprintf(path, sizeof(path), "/v1/users/%s/invitations/%s", Unk_LocalOnlineId(), invitation.data);
    sub_0c09520("sessionInvitation", path, "{\"usedFlag\":true}", 2, &g_153bec8, 0, 0);
    if (pOut)
        *pOut = g_153bed0.m_invitation;
    return true;
}

// @func 0x00c0a900 sym=_ZN10Unk_WebApi11sub_0c0a900Ev
void Unk_WebApi::sub_0c0a900()
{
    field_b0.data[0] = 0;
    field_1c.data[0] = 0;
}

// @func 0x00c0a910 sym=_ZN10Unk_WebApi11sub_0c0a910Ev
// Counts the unused invitations into g_16f7960.
void Unk_WebApi::sub_0c0a910()
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/users/%s/invitations?fields=@default,expired",
             Unk_LocalOnlineId());
    if (sub_0c09520("sessionInvitation", path, NULL, 0, &g_153c460, 0, 0) >= 0)
        g_16f7960.field_00 = g_153c460.m_numInvites;
}

// @func 0x00c0a9b0 sym=_ZN10Unk_WebApi11sub_0c0a9b0EiPK8Unk_NpIdPKc
// Activity feed story "PLAYED_WITH".
void Unk_WebApi::sub_0c0a9b0(int32_t count, const Unk_NpId* pIds, const char* pDescription)
{
    char path[0x80];
    snprintf(path, sizeof(path), "/v1/users/%s/feed", Unk_LocalOnlineId());
    char body[0x400];
    sprintf(body,
            "{\"source\": {\"meta\": \"%s\", \"type\": \"ONLINE_ID\" }, \"storyType\": \"PLAYED_WITH\","
            "\"targets\": [ {\"meta\": \"%s_00\", \"type\": \"TITLE_ID\" }, ",
            Unk_LocalOnlineId(), (const char*)sub_09b0ed0(g_1524a70.field_00));
    char target[0x80];
    for (int32_t i = 0; i < count; i++) {
        sprintf(target, "{\"meta\": \"%s\", \"type\": \"ONLINE_ID\" },", pIds[i].data);
        strcat_s(body, sizeof(body), target);
    }
    sprintf(target, "{\"meta\": \"%s\", \"type\": \"PLAYED_DESCRIPTION\" }]}", pDescription);
    strcat_s(body, sizeof(body), target);
    sub_0c09520("activityFeed", path, body, 1, &g_153bec8, 0, 0);
}

// @func 0x00c0ab00 sym=_ZN10Unk_WebApi11sub_0c0ab00EPKciPKS1_
// Commerce container query for a list of ids.  The path buffer is aligned to 16 by hand
// (lea +15 / and -16 on a stack array; INFERRED form).
void Unk_WebApi::sub_0c0ab00(const char* pServiceLabel, int32_t count, const char* const* ppIds)
{
    char pathBuffer[0x200 + 15];
    char* pPath = (char*)(((uintptr_t)pathBuffer + 15) & ~(uintptr_t)15);
    strcpy(pPath, "/v1/users/me/container/");
    for (int32_t i = 0; i < count; i++) {
        if (i != 0)
            strcat_s(pPath, 0x200, ":");
        strcat_s(pPath, 0x200, ppIds[i]);
    }
    strcat_s(pPath, 0x200, "?useFree=true&useCurrencySymbol=true&serviceLabel=");
    strcat_s(pPath, 0x200, pServiceLabel);
    sub_0c09520("commerce", pPath, NULL, 0, &g_153c720, 0, 0);
}

// @func 0x00c0ac00 sym=_ZN22Unk_WebApiPrintHandler5vf_00Ev
void Unk_WebApiPrintHandler::vf_00()
{
}

// @func 0x00c0ac10 sym=_ZN22Unk_WebApiPrintHandler5ParseEPKci
int32_t Unk_WebApiPrintHandler::Parse(const char* pData, int32_t size)
{
    puts(pData);
    return 0;
}

// @func 0x00c0ac20 sym=_ZN27Unk_WebApiInvitationHandler5vf_00Ev
void Unk_WebApiInvitationHandler::vf_00()
{
}

// @func 0x00c0ac30 sym=_ZN27Unk_WebApiInvitationHandler5ParseEPKci
// Parse [string-evidence: assert function text].
int32_t Unk_WebApiInvitationHandler::Parse(const char* pData, int32_t size)
{
    if (size != 0) {
        uint8_t decoded[0x100];
        int32_t len = sub_0417200(decoded, pData, size);
        RECON_ASSERT(len == sizeof(m_invitation), "len == sizeof(m_invitation)", s_file, "Parse", 0x36);
        m_invitation = *(const Unk_WebApiInvitation*)decoded;
    }
    return 0;
}

// @func 0x00c0acb0 sym=_ZN25Unk_WebApiPresenceHandler5vf_00Ev
// Start of a response: lock, reset, new parser (Parse(.., 0) releases both).
void Unk_WebApiPresenceHandler::vf_00()
{
    Lock((Unk_Mutex*)m_mutex, 0xffffffff);
    m_depthStack = 0;
    field_179[0] = 0;
    field_4f9 = false;
    field_78 = false;
    field_79[0] = 0;
    m_pParser = new_JSON_parser(&m_jsonConfig);
}

// @func 0x00c0ad00 sym=_ZN25Unk_WebApiPresenceHandler5ParseEPKci
int32_t Unk_WebApiPresenceHandler::Parse(const char* pData, int32_t size)
{
    if (size == 0) {
        JSON_parser_done(m_pParser);
        delete_JSON_parser(m_pParser);
        Unlock((Unk_Mutex*)m_mutex);
    } else {
        for (int32_t i = 0; i < size; i++)
            JSON_parser_char(m_pParser, pData[i]);
    }
    return size;
}

// @func 0x00c0ad70 sym=_ZN24Unk_WebApiInvitesHandler5vf_00Ev
void Unk_WebApiInvitesHandler::vf_00()
{
    Lock((Unk_Mutex*)m_mutex, 0xffffffff);
    field_08 = 0;
    m_numInvites = 0;
    m_pParser = new_JSON_parser(&m_jsonConfig);
}

// @func 0x00c0adb0 sym=_ZN24Unk_WebApiInvitesHandler5ParseEPKci
int32_t Unk_WebApiInvitesHandler::Parse(const char* pData, int32_t size)
{
    if (size == 0) {
        JSON_parser_done(m_pParser);
        delete_JSON_parser(m_pParser);
        Unlock((Unk_Mutex*)m_mutex);
    } else {
        for (int32_t i = 0; i < size; i++)
            JSON_parser_char(m_pParser, pData[i]);
    }
    return size;
}

// @func 0x00c0ae20 sym=_ZN25Unk_WebApiCommerceHandler5vf_00Ev
void Unk_WebApiCommerceHandler::vf_00()
{
    Lock((Unk_Mutex*)m_mutex, 0xffffffff);
    m_depthStack = 0;
    m_pParser = new_JSON_parser(&m_jsonConfig);
}

// @func 0x00c0ae60 sym=_ZN25Unk_WebApiCommerceHandler5ParseEPKci
// Unlike the other two parsers, the bytes are passed zero-extended (movzx).
int32_t Unk_WebApiCommerceHandler::Parse(const char* pData, int32_t size)
{
    if (size == 0) {
        JSON_parser_done(m_pParser);
        delete_JSON_parser(m_pParser);
        Unlock((Unk_Mutex*)m_mutex);
    } else {
        for (int32_t i = 0; i < size; i++)
            JSON_parser_char(m_pParser, (uint8_t)pData[i]);
    }
    return size;
}

// @func 0x00c0aed0 sym=_ZN25Unk_WebApiPresenceHandler11sub_0c0aed0EPviPK13Unk_JsonValue
int Unk_WebApiPresenceHandler::sub_0c0aed0(void* ctx, int type, const Unk_JsonValue* value)
{
    static_cast<Unk_WebApiPresenceHandler*>(ctx)->JsonCallback(ctx, type, value);
    return 1;
}

// @func 0x00c0aef0 sym=_ZN25Unk_WebApiPresenceHandler12JsonCallbackEPviPK13Unk_JsonValue
// JsonCallback [string-evidence: assert function text].  Key ids: 3 onlineStatus,
// 4 titleName, 5 gameData, 6 friendList, 7 npId, 8 avatarUrl, 9 sessionId, 10 platform,
// 11 totalResults, -1 other.  Each friend object ends with a call into g_1a92210.
int Unk_WebApiPresenceHandler::JsonCallback(void* ctx, int type, const Unk_JsonValue* value)
{
    switch (type) {
    case kJsonArrayBegin:
        m_depthStack++;
        m_stack[m_depthStack] = 1;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x69);
        break;

    case kJsonArrayEnd:
        m_depthStack--;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x6e);
        break;

    case kJsonObjectBegin:
        m_depthStack++;
        if (m_depthStack > 1 && m_stack[m_depthStack - 2] == 6) {
            field_179[0] = 0;
            field_79[0] = 0;
            m_npId.data[0] = 0;
            field_4f9 = false;
        }
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x79);
        m_stack[m_depthStack] = 2;
        break;

    case kJsonObjectEnd:
        m_depthStack--;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x7e);
        if (m_depthStack > 0 && m_stack[m_depthStack - 1] == 6) {
            Unk_WebApiFriend info = { m_npId };
            strcpy(info.avatarUrl, field_379);
            if (!field_78) {
                g_1a92210.sub_0c0c740(&info, NULL, 0);
            } else if (field_179[0]) {
                uint8_t decoded[0x100];
                sub_0417200(decoded, field_179, sizeof(decoded));
                uint8_t gameData[0x60];
                memcpy(gameData, decoded, sizeof(gameData));
                g_1a92210.sub_0c0c740(&info, gameData, 4);
            } else if (strcasecmp(field_79, field_279) == 0) {
                g_1a92210.sub_0c0c740(&info, NULL, 3);
            } else {
                g_1a92210.sub_0c0c740(&info, NULL, 2);
            }
        }
        break;

    case kJsonInteger:
        if (m_stack[m_depthStack] == 11)
            field_520 = (int32_t)value->vu.integer_value;
        break;

    case kJsonString:
        switch (m_stack[m_depthStack]) {
        case 3:
            if (strcasecmp(value->vu.str.value, "online") == 0)
                field_78 = true;
            else
                field_78 = false;
            break;
        case 4:
            strcpy(field_79, value->vu.str.value);
            break;
        case 5:
            memcpy(field_179, value->vu.str.value, sizeof(field_179));
            break;
        case 7:
            Unk_NpCall(sceNpWebApiUtilityParseNpId(value->vu.str.value, &m_npId),
                       "sceNpWebApiUtilityParseNpId(value->vu.str.value, &m_npId)");
            break;
        case 8:
            strcpy(field_379, value->vu.str.value);
            break;
        case 9:
            strcpy(field_3f9, value->vu.str.value);
            break;
        case 10:
            if (strcasecmp(value->vu.str.value, "ps4") == 0)
                field_4f9 = true;
            break;
        }
        break;

    case kJsonKey: {
        const char* key = value->vu.str.value;
        if (strcmp("onlineStatus", key) == 0)
            m_stack[m_depthStack] = 3;
        else if (strcmp("titleName", key) == 0)
            m_stack[m_depthStack] = 4;
        else if (strcmp("gameData", key) == 0)
            m_stack[m_depthStack] = 5;
        else if (strcmp("friendList", key) == 0)
            m_stack[m_depthStack] = 6;
        else if (strcmp("npId", key) == 0)
            m_stack[m_depthStack] = 7;
        else if (strcmp("avatarUrl", key) == 0)
            m_stack[m_depthStack] = 8;
        else if (strcmp("sessionId", key) == 0)
            m_stack[m_depthStack] = 9;
        else if (strcmp("platform", key) == 0)
            m_stack[m_depthStack] = 10;
        else if (strcmp("totalResults", key) == 0)
            m_stack[m_depthStack] = 11;
        else
            m_stack[m_depthStack] = -1;
        break;
    }
    }
    return 1;
}

// @func 0x00c0b4c0 sym=_ZN24Unk_WebApiInvitesHandler11sub_0c0b4c0EPviPK13Unk_JsonValue
int Unk_WebApiInvitesHandler::sub_0c0b4c0(void* ctx, int type, const Unk_JsonValue* value)
{
    static_cast<Unk_WebApiInvitesHandler*>(ctx)->JsonCallback(ctx, type, value);
    return 1;
}

// @func 0x00c0b4e0 sym=_ZN24Unk_WebApiInvitesHandler12JsonCallbackEPviPK13Unk_JsonValue
// JsonCallback [string-evidence: assert function text].  Collects up to ten invitation ids
// and discounts the ones flagged "expired" or "usedFlag".
int Unk_WebApiInvitesHandler::JsonCallback(void* ctx, int type, const Unk_JsonValue* value)
{
    switch (type) {
    case kJsonString:
        if (field_08 == 2 && m_numInvites < 10) {
            strcpy(field_38[m_numInvites], value->vu.str.value);
            m_numInvites++;
            field_0c = false;
        }
        break;

    case kJsonTrue:
        if ((field_08 == 3 || field_08 == 4) && !field_0c) {
            field_0c = true;
            RECON_ASSERT(m_numInvites > 0, "m_numInvites > 0", s_file, "JsonCallback", 0x15a);
            m_numInvites--;
        }
        break;

    case kJsonKey: {
        const char* key = value->vu.str.value;
        if (strcmp("expired", key) == 0)
            field_08 = 3;
        else if (strcmp("usedFlag", key) == 0)
            field_08 = 4;
        else if (strcmp("invitationId", key) == 0)
            field_08 = 2;
        else
            field_08 = 0;
        break;
    }
    }
    return 1;
}

// @func 0x00c0b620 sym=_ZN25Unk_WebApiCommerceHandler11sub_0c0b620EPviPK13Unk_JsonValue
int Unk_WebApiCommerceHandler::sub_0c0b620(void* ctx, int type, const Unk_JsonValue* value)
{
    static_cast<Unk_WebApiCommerceHandler*>(ctx)->JsonCallback(ctx, type, value);
    return 1;
}

// @func 0x00c0b640 sym=_ZN25Unk_WebApiCommerceHandler12JsonCallbackEPviPK13Unk_JsonValue
// JsonCallback [string-evidence: assert function text].  Key ids: 3 images, 4 type, 5 url,
// 6 long_desc, 7 name, 8 skus, 9 display_price, 10 annotation, 11 label, 12 is_purchaseable,
// -1 other.  Each top-level product with a purchasable sku goes to g_1520b80.
int Unk_WebApiCommerceHandler::JsonCallback(void* ctx, int type, const Unk_JsonValue* value)
{
    switch (type) {
    case kJsonArrayBegin:
        m_depthStack++;
        m_stack[m_depthStack] = 1;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x1e2);
        break;

    case kJsonArrayEnd:
        m_depthStack--;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x1e7);
        break;

    case kJsonObjectBegin:
        m_depthStack++;
        if (m_depthStack > 0) {
            if (m_stack[m_depthStack - 1] == 3)
                m_image.type = 0;
            if (m_stack[m_depthStack - 1] == 8)
                m_sku.purchasable = false;
        }
        if (m_depthStack == 2)
            memset(&m_product, 0, sizeof(m_product));
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x1f9);
        m_stack[m_depthStack] = 2;
        break;

    case kJsonObjectEnd:
        m_depthStack--;
        RECON_ASSERT(m_depthStack >= 0 && m_depthStack < 16, "m_depthStack >= 0 && m_depthStack < 16",
                     s_file, "JsonCallback", 0x1fe);
        if (m_depthStack > 0) {
            if (m_stack[m_depthStack - 1] == 3 && m_image.type == 2)
                m_product.image = m_image;
            if (m_stack[m_depthStack - 1] == 8 && m_sku.purchasable)
                m_product.sku = m_sku;
            if (m_depthStack == 1 && m_product.sku.purchasable)
                g_1520b80.sub_0995f60(m_product.name, m_product.sku.annotation > 0x3fffffff,
                                      m_product.sku.label, m_product.sku.displayPrice,
                                      m_product.image.url);
        }
        break;

    case kJsonInteger: {
        int32_t key = m_stack[m_depthStack];
        if (key == 4)
            m_image.type = (int32_t)value->vu.integer_value;
        else if (key == 10)
            m_sku.annotation = (uint32_t)value->vu.integer_value;
        break;
    }

    case kJsonTrue:
        if (m_stack[m_depthStack] == 12)
            m_sku.purchasable = true;
        break;

    case kJsonString: {
        int32_t key = m_stack[m_depthStack];
        if (key == 6)
            break;   // "long_desc": not stored
        int32_t parent = m_stack[m_depthStack - 2];   // key two levels up ("skus": [ { ... } ])
        if (key == 7 && parent != 8)
            strcpy_s(m_product.name, sizeof(m_product.name), value->vu.str.value);
        else if (key == 11 && parent != 8)
            strcpy_s(m_sku.label, sizeof(m_sku.label), value->vu.str.value);
        else if (key == 5)
            strcpy_s(m_image.url, sizeof(m_image.url), value->vu.str.value);
        else if (key == 9)
            strcpy_s(m_sku.displayPrice, sizeof(m_sku.displayPrice), value->vu.str.value);
        break;
    }

    case kJsonKey: {
        const char* key = value->vu.str.value;
        if (strcmp("is_purchaseable", key) == 0)
            m_stack[m_depthStack] = 12;
        else if (strcmp("annotation", key) == 0)
            m_stack[m_depthStack] = 10;
        else if (strcmp("label", key) == 0)
            m_stack[m_depthStack] = 11;
        else if (strcmp("display_price", key) == 0)
            m_stack[m_depthStack] = 9;
        else if (strcmp("type", key) == 0)
            m_stack[m_depthStack] = 4;
        else if (strcmp("url", key) == 0)
            m_stack[m_depthStack] = 5;
        else if (strcmp("images", key) == 0)
            m_stack[m_depthStack] = 3;
        else if (strcmp("skus", key) == 0)
            m_stack[m_depthStack] = 8;
        else if (strcmp("name", key) == 0)
            m_stack[m_depthStack] = 7;
        else if (strcmp("long_desc", key) == 0)
            m_stack[m_depthStack] = 6;
        else
            m_stack[m_depthStack] = -1;
        break;
    }
    }
    return 1;
}
