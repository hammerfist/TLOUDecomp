// tu_1040.cpp
//
// TU 1040 (0x9a6800..0x9a7dc1, 30 functions).  Reconstruction by o55-ndnet-5.
// No source-path string: the TU sits between ndlib/net/np-connection-manager-orbis.cpp
// (TU 1039) and the socket endpoint TU 1041, and starts with the ndlib per-TU helper pair.
// Its texts are libSceNpManager / libSceNpAuth error messages, so it is the ndlib/net NP
// platform layer of unknown file name.
//
// Contents:
//   * hex text to bytes (0x9a69e0), the identity helper 0x9a6df0, the SDK result check
//     0x9a6e20 (returns the result; its text arguments are empty in this build);
//   * the request watchdog Unk_NpTimeout (0x9a6bb0..0x9a6c40): a "Timeout Thread" that calls
//     an abort function with the request id when the time runs out before it is stopped;
//   * the NP platform object g_1524850 (vtable 0x14ea4c0, 14 slots; .data, statically
//     initialised; g_1524870 points to it): init (content restriction, NP id, account id,
//     state callback), system service events (play together, session invitation, launch
//     argument), in-game messages, PlayStation Plus check and authorization code.
// The object behind g_1524a70 +0x10 (log text elsewhere: 'g_ndConfig.m_pNetInfo') is used
// through a file-local view; other TUs keep their own views of it.
// UNRESOLVED: the .data qword 0x1524848 holds the address of this TU's assert helper
// 0x9a68c0 (owner and use not identified; not reproduced).
// Original quirks kept: 0x9a7400 overwrites the failure result with the state compare,
// 0x9a77e0 does not delete the auth request when the code request fails.
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // g_1524a70, g_153d958, sub_0c7d010, g_17152a7/a8
#include "unk/level.h"          // Unk_GameIface
#include "unk/save.h"           // sub_09b0ec0
#include "unk/msg.h"            // ScopedTempAllocator
#include "unk/ndlib-io.h"       // g_1a926a8
#include "unk/sce-pad.h"        // sceUserServiceGetInitialUser
#include "unk/sce-net.h"        // Unk_1524850, Unk_NpTimeout, Unk_WebApi, sceNp*
#include "../shared/corelib/system/platform/thread-ps4.h"   // CreateThread, Join

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// File-local view of the object at g_1524a70 +0x10 (offsets [V] from this TU).
class Unk_1040NetInfo {
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70(); virtual void vf_78();
    virtual void vf_80(int32_t issuerId);                    // +0x80 [V] 0x9a793d
    virtual void vf_88(const Unk_NpCountryCode *pCountry);   // +0x88 [V] 0x9a7967

    uint8_t  pad_08[0x2a];
    bool     field_32;        // +0x32 [V] refresh / receive in-game messages
    uint8_t  pad_33[5];
    Unk_NpId m_npId;          // +0x38 [V] local NP id (its first 0x14 bytes: online id)
    uint8_t  pad_5c[4];
    uint64_t m_accountId;     // +0x60 [V]
};
static inline Unk_1040NetInfo *Unk_NetInfo()
{
    return *(Unk_1040NetInfo **)((uint8_t *)&g_1524a70 + 0x10);
}

// Game interface slot +0x120 (no arguments; role UNRESOLVED) and the object at
// g_1524a70 +0x98 (slot +0x10 returns a bool).  Raw slot calls as in task-subnode.cpp.
static inline void Unk_GameIface120()
{
    Unk_GameIface *gi = g_1524a70.field_00;
    typedef void (*Fn)(Unk_GameIface *);
    ((Fn)(*(void ***)gi)[0x120 / 8])(gi);
}
static inline bool Unk_1524a70_98Bool()
{
    void *p = *(void **)((uint8_t *)&g_1524a70 + 0x98);
    typedef bool (*Fn)(void *);
    return ((Fn)(*(void ***)p)[0x10 / 8])(p);
}

// Seconds from the time stamp counter (whole seconds plus the fraction, as floats).
static inline float Unk_NowSeconds()
{
    uint64_t ticks = __builtin_ia32_rdtsc();
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

enum {
    kNpStateSignedIn      = 2,            // [I] compared by 0x9a7400 / 0x9a7bf0
    kNpPlatformPs4        = 3,            // [V] stored with both peer addresses (0x9a7a42)
    kEventLaunchSession   = 0x10000002,   // [V] data handed to sub_09a7c80
    kEventSession         = 0x10000003,
    kEventLaunchArgument  = 0x10000007,
    kEventPlayTogether    = 0x1000000d,
    kEventPlayTogetherHost = 0x10000011,
};

Unk_1524850  g_1524850;
Unk_1524870 *g_1524870 = (Unk_1524870 *)&g_1524850;   // same object, other TUs' view

// @func 0x009a6800 sym=_ZL11sub_09a6800PcmPKcz
// @func 0x009a68c0 sym=_ZL11sub_09a68c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a6800, sub_09a68c0)

// @func 0x009a69e0
// Parses hex digits into bytes (two per byte, high nibble first); without pOut it only
// counts.  An odd trailing digit is stored as a high nibble when it is not zero.
void sub_09a69e0(const char *hex, uint8_t *pOut, size_t outSize)
{
    int len = (int)strlen(hex);
    int n = 0;
    uint8_t v = 0;
    for (int i = 0; i < len; i++) {
        int c = hex[i];
        uint8_t d;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (_Getpctype()[c] & 2)
            d = c - 'A' + 10;
        else
            d = c - 'a' + 10;
        d |= v;
        if (i & 1) {
            if (pOut && (size_t)n < outSize) {
                pOut[n] = d;
                d = 0;
            }
            n++;
        } else {
            d <<= 4;
        }
        v = d;
    }
    if (pOut && v && (size_t)n < outSize)
        pOut[n] = v;
}

// @func 0x009a6b50
void Unk_NpTimeout::sub_09a6b50()
{
    m_done = true;
    Join((Unk_Thread *)m_thread);
}

// @func 0x009a6b60
static void sub_09a6b60(int64_t handle)
{
    int r = sceNpInGameMessageAbortHandle(g_1524850.m_igmCtx, (int)handle);
    printf("Abort IGM init, ret = 0x%x\n", r);
}

// @func 0x009a6b90
static void sub_09a6b90(int64_t requestId)
{
    int r = sceNpAbortRequest((int)requestId);
    printf("Abort Check Plus, ret = 0x%x\n", r);
}

// @func 0x009a6bb0
static void sub_09a6bb0(int64_t requestId)
{
    sceNpAuthAbortRequest((int)requestId);
}

static void *sub_09a6c40(void *arg);
static void sub_09a7bf0(int32_t userId, int32_t state, const Unk_NpId *pNpId, void *arg);
static void sub_09a7d70(int32_t libCtxId, const Unk_NpPeerAddress *pTo, const Unk_NpPeerAddress *pFrom,
                        const Unk_NpIgmData *pData, void *arg);

// @func 0x009a6bc0
void Unk_NpTimeout::sub_09a6bc0(Unk_NpTimeoutFn fn, int64_t requestId, float seconds)
{
    m_done = false;
    m_seconds = seconds;
    m_fn = fn;
    m_requestId = requestId;
    Unk_ThreadAttr attr;
    attr.field_00 = 0x8000;
    attr.field_08 = 0x100;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 1;
    __builtin_memcpy(attr.field_14, "Timeout Thread", 14);   // name copy and terminator (inlined)
    attr.field_14[14] = 0;
    *(Unk_Thread *)m_thread = CreateThread(&attr, sub_09a6c40, this);
}

// @func 0x009a6c40
// Thread body: calls m_fn(m_requestId) once m_seconds have passed, unless stopped first.
static void *sub_09a6c40(void *arg)
{
    Unk_NpTimeout *self = (Unk_NpTimeout *)arg;
    float start = Unk_NowSeconds();
    if (!self->m_done) {
        float end = start + self->m_seconds;
        do {
            if (Unk_NowSeconds() > end) {
                self->m_fn(self->m_requestId);
                break;
            }
            sub_0c823f0(1);
        } while (!self->m_done);
    }
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x009a6dd0
int32_t sub_09a6dd0(void)
{
    return g_1524850.m_userId;
}

// @func 0x009a6de0
int32_t Unk_1524850::vf_18()
{
    return m_userId;
}

// @func 0x009a6df0
int32_t sub_09a6df0(int32_t value)
{
    return value;
}

// @func 0x009a6e00
Unk_NpId sub_09a6e00()
{
    return Unk_NetInfo()->m_npId;
}

// @func 0x009a6e20
int sub_09a6e20(const char *file, int line, const char *func, int result, int a5, int a6,
                const char *fmt, ...)
{
    return result;
}

// @func 0x009a6e30
bool Unk_1524850::vf_00()
{
    ScopedTempAllocator alloc("", 0, "");
    sceNetCtlInit();
    sceUserServiceGetInitialUser(&m_userId);

    Unk_NpContentRestriction restriction;
    __builtin_memset(&restriction, 0, sizeof(restriction));
    restriction.size = sizeof(restriction);
    restriction.count = 0;
    const uint8_t *pProdCfg = (const uint8_t *)sub_09b0ec0(g_1524a70.field_00);
    restriction.defaultAge = *(const int32_t *)(pProdCfg + 0x1b4) == 1 ? 0x11 : 0x12;
    sceNpSetContentRestriction(&restriction);

    Unk_NpId npId;
    sceNpGetNpId(m_userId, &npId);
    Unk_NetInfo()->m_npId = npId;
    uint64_t accountId;
    sceNpGetAccountIdA(m_userId, &accountId);
    Unk_1040NetInfo *pInfo = Unk_NetInfo();   // pointer read before the account id [V 0x9a6ed5]
    pInfo->m_accountId = accountId;

    vf_30(true);
    sub_0c0e1f0(g_1a926a8);
    if (vf_38())
        g_1a92110.sub_0c08a10();
    sceNpRegisterStateCallback(sub_09a7bf0, this);
    sub_09ac310();
    return true;
}

// @func 0x009a6f40
// Polls NP callbacks and the system service: the two pause flags, then every pending event.
void Unk_1524850::vf_08()
{
    sceNpCheckCallback();
    Unk_SysServiceStatus status;
    if (sceSystemServiceGetStatus(&status) != 0)
        return;
    if (!status.field_05 && (!status.field_04 || Unk_1524a70_98Bool())) {
        g_17152a7 = 0;
        g_17152a8 = 0;
    } else {
        g_17152a7 = 1;
        g_17152a8 = 1;
    }

    for (int32_t i = 0; i < status.eventNum; i++) {
        Unk_SysServiceEvent event;
        if (sceSystemServiceReceiveEvent(&event) != 0)
            continue;
        switch (event.eventType) {
        case kEventPlayTogetherHost:
            Unk_GameIface120();
            __builtin_memcpy(&g_16f76d0, event.data, sizeof(g_16f76d0));
            g_16f76c8 = true;
            puts("PlayTogether request received for:");
            for (uint32_t j = 0; j < g_16f76d0.m_count; j++)
                printf(" %s / %lld\n", g_16f76d0.m_entries[j].onlineId, g_16f76d0.m_entries[j].accountId);
            break;
        case kEventPlayTogether:
            Unk_GameIface120();
            __builtin_memcpy(&g_16f7634, event.data, sizeof(g_16f7634));
            g_16f7630 = true;
            puts("PlayTogether request received for:");
            for (uint32_t j = 0; j < g_16f7634.m_count; j++)
                printf(" %s\n", g_16f7634.m_onlineIds[j]);
            break;
        case kEventLaunchSession:
            sub_09a7c80(event.data, 0xb0);
            // fall through
        case kEventSession:
            g_16f7c68.field_2c88 = true;
            // fall through
        case kEventLaunchArgument: {
            char *arg = (char *)event.data + 4;
            printf("Launch argument: %s\n", arg);
            for (char *tok = strtok(arg, ","); tok; tok = strtok(NULL, ",")) {
                if (strcmp(tok, "mp") == 0)
                    Unk_GameIface120();
            }
            break;
        }
        }
    }
}

// @func 0x009a7290
bool Unk_1524850::vf_10()
{
    sub_09ac650();
    sceNpUnregisterStateCallback();
    sub_0c0e200(g_1a926a8);
    g_1a92110.sub_0c093c0();
    return true;
}

// @func 0x009a72c0
void Unk_1524850::vf_20()
{
    Unk_NpTimeout timeout;
    m_igmCtx = sceNpInGameMessageInitialize(sub_0c7d010(0x25), NULL);
    if (m_igmCtx < 0)
        printf("Couldn't Init IGM, ret = 0x%x\n", m_igmCtx);
    int handle = sceNpInGameMessageCreateHandle(m_igmCtx);
    if (handle < 0)
        printf("Couldn't create handle, ret = 0x%x\n", handle);
    timeout.sub_09a6bc0(sub_09a6b60, handle, 10.0f);
    int r = sceNpInGameMessagePrepare(m_igmCtx, handle, NULL, sub_09a7d70, NULL);
    timeout.sub_09a6b50();
    if (r < 0)
        printf("Couldn't create callback, ret = 0x%x\n", r);
}

// @func 0x009a73f0
void Unk_1524850::vf_28()
{
    sceNpInGameMessageTerminate(m_igmCtx);
}

// @func 0x009a7400
void Unk_1524850::vf_30(bool force)
{
    if (force || Unk_NetInfo()->field_32) {
        int32_t state;
        if (sceNpGetState(vf_18(), &state) < 0)
            m_online = false;   // overwritten below (original behaviour)
        m_online = state == kNpStateSignedIn;
    }
}

// @func 0x009a7450
bool Unk_1524850::vf_38()
{
    return m_online;
}

// @func 0x009a7460
bool Unk_1524850::vf_40(int32_t *pError)
{
    int req = sceNpCreateRequest();
    if (pError)
        *pError = 0;
    if (req < 0) {
        printf("Create Request Failed %x\n", req);
        return false;
    }
    Unk_NpPlusParam param;
    __builtin_memset(&param, 0, 0x38);
    param.userId = vf_18();
    param.features = 1;
    param.size = 0x38;
    Unk_NpTimeout timeout;
    timeout.sub_09a6bc0(sub_09a6b90, req, 10.0f);
    Unk_NpPlusResult result;
    int r = sceNpCheckPlus(req, &param, &result);
    timeout.sub_09a6b50();
    if (r < 0) {
        if (pError)
            *pError = r;
        printf("sceNpCheckPlus Failed %x\n", r);
        sceNpDeleteRequest(req);
        return false;
    }
    sceNpDeleteRequest(req);
    return result.authorized;
}

// @func 0x009a7600
void Unk_1524850::vf_48()
{
    Unk_NpPlusParam param;
    __builtin_memset(&param, 0, 0x38);
    param.userId = vf_18();
    param.features = 1;
    param.size = 0x38;
    sceNpNotifyPlusFeature(&param);
}

// @func 0x009a7650
int32_t Unk_1524850::vf_50()
{
    int req = sceNpCreateRequest();
    if (req < 0) {
        printf("Create Request Failed %x\n", req);
        return -1;
    }
    Unk_NpTimeout timeout;
    timeout.sub_09a6bc0(sub_09a6b90, req, 10.0f);
    int r = sceNpCheckNpAvailability(req, &Unk_NetInfo()->m_npId, NULL);
    timeout.sub_09a6b50();
    sceNpDeleteRequest(req);
    return r;
}

// @func 0x009a7750
void Unk_1524850::vf_58(bool *pOut1, bool *pOut2)
{
    int req = sceNpCreateRequest();
    if (req < 0) {
        printf("Create Request Failed %x\n", req);
        return;
    }
    Unk_NpParentalControlInfo info;
    int8_t age;
    int r = sceNpGetParentalControlInfo(req, &Unk_NetInfo()->m_npId, &age, &info);
    if (r < 0) {
        printf("sceNpGetParentalControlInfo Failed %x\n", r);
    } else {
        *pOut1 = info.field_01;
        *pOut2 = info.field_02;
    }
    sceNpDeleteRequest(req);
}

// @func 0x009a77e0
int32_t Unk_1524850::vf_60(Unk_NpAuthCode *pCode)
{
    int req = sceNpAuthCreateRequest();
    if (req < 0) {
        printf("sceNpAuthCreateRequest() failed. ret = 0x%x\n", req);
        return req;
    }
    char clientId[0x90];   // INFERRED size (frame gap)
    __builtin_memcpy(clientId, "3d6f9947-1100-440c-8cb6-097740108b50",
                     sizeof("3d6f9947-1100-440c-8cb6-097740108b50"));   // strcpy, inlined
    Unk_NpAuthParam param;
    __builtin_memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.pOnlineId = &Unk_NetInfo()->m_npId;
    param.pClientId = clientId;
    param.pScope = "psn:s2s";
    Unk_NpTimeout timeout;
    timeout.sub_09a6bc0(sub_09a6bb0, req, 10.0f);
    int32_t issuerId;
    int r = sceNpAuthGetAuthorizationCode(req, &param, pCode, &issuerId);
    timeout.sub_09a6b50();
    if (r < 0) {
        // The request is not deleted on this path (original behaviour).
        printf("sceNpAuthGetAuthorizationCode() failed. ret = 0x%x\n", r);
        return r;
    }
    sceNpAuthDeleteRequest(req);
    Unk_NetInfo()->vf_80(issuerId);
    Unk_NpCountryCode country;
    r = sceNpGetAccountCountry(&Unk_NetInfo()->m_npId, &country);
    if (r < 0) {
        printf("sceNpGetAccountCountry() failed. ret = 0x%x\n", r);
        return r;
    }
    Unk_NetInfo()->vf_88(&country);
    return 0;
}

// @func 0x009a79c0
// Sends id + data (at most 0x1fb bytes) as an in-game message from the local online id.
void Unk_1524850::vf_68(const void *pTo, uint32_t id, const void *pData, int32_t size)
{
    if (size + 4 > 0x1ff)
        return;
    Unk_NpPeerAddress self;
    __builtin_memcpy(self.onlineId, &Unk_NetInfo()->m_npId, sizeof(self.onlineId));
    Unk_NpPeerAddress to;
    __builtin_memcpy(to.onlineId, pTo, sizeof(to.onlineId));
    to.field_14 = kNpPlatformPs4;
    Unk_NpPeerAddress from;
    __builtin_memcpy(from.onlineId, self.onlineId, sizeof(from.onlineId));
    from.field_14 = kNpPlatformPs4;
    uint8_t payload[0x1fc] = {};
    int64_t total = 4;
    if (size) {
        memcpy(payload, pData, size);
        total = (int64_t)size + 4;
    }
    Unk_NpIgmData msg = {};
    msg.id = id;
    memcpy(msg.data, payload, sizeof(payload));
    msg.size = total;
    sceNpInGameMessageSendData(m_igmCtx, &to, &from, &msg);
}

// @func 0x009a7bf0
// NP state callback (arg: the platform object): refreshes the NP / account id and starts or
// stops the Web API.
static void sub_09a7bf0(int32_t userId, int32_t state, const Unk_NpId *pNpId, void *arg)
{
    Unk_1524850 *self = (Unk_1524850 *)arg;
    if (self->m_userId != userId)
        return;
    if (state == kNpStateSignedIn) {
        Unk_NpId npId;
        sceNpGetNpId(userId, &npId);
        Unk_NetInfo()->m_npId = npId;
        uint64_t accountId;
        sceNpGetAccountIdA(self->m_userId, &accountId);
        auto *info = Unk_NetInfo();
        info->m_accountId = accountId;
        g_1a92110.sub_0c08a10();
    } else {
        g_1a92110.sub_0c093c0();
    }
    self->m_online = state == kNpStateSignedIn;
}

// File-local view of the 0xb0-byte session invitation event data.
struct Unk_1040Invitation {
    Unk_WebApiSessionId     session;      // +0x00 [V]
    Unk_WebApiInvitationRef invitation;   // +0x30 [V] printed with %s
    uint8_t                 flags;        // +0x70 [V] bit 0: invitation id present
    uint8_t                 pad_71[0x3f];
};

// @func 0x009a7c80
void Unk_1524850::sub_09a7c80(const void *pData, int32_t size)
{
    Unk_1040Invitation inv;
    memset((uint8_t *)&inv + size, 0, (uint32_t)size > sizeof(inv) - 1 ? 0 : sizeof(inv) - size);
    memcpy(&inv, pData, size);
    if (!(inv.flags & 1)) {
        puts("No invitation ID, faking");
        Unk_WebApiInvitationRef fake;
        fake.data[0] = 1;
        g_1a92110.sub_0c0a750(&fake, &inv.session);
    } else {
        printf("invitation ID: %s\n", inv.invitation.data);
        g_1a92110.sub_0c0a750(&inv.invitation, &inv.session);
    }
    if (strncmp(inv.session.data, g_1a92110.field_4c.data, 0x2d) == 0)
        g_1a92110.sub_0c0a7c0(NULL);
}

// @func 0x009a7d70
// In-game message callback: forwards id and data to the NP message queue when enabled.
static void sub_09a7d70(int32_t libCtxId, const Unk_NpPeerAddress *pTo, const Unk_NpPeerAddress *pFrom,
                        const Unk_NpIgmData *pData, void *arg)
{
    if (Unk_NetInfo()->field_32) {
        Unk_NpMessagePeer peer;
        __builtin_memset(&peer.words[5], 0, 0x10);
        __builtin_memcpy(&peer, pFrom, 0x14);
        sub_0996990(&peer, pData->id, pData->data, (uint32_t)pData->size - 4);
    }
}
