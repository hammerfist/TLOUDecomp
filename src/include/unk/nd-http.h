// nd-http.h - TU 1022 (net2). NOT an original header.
// [V] Layout offsets from URL construction, parsing and the event loop.
// [I] Prototypes inferred from register use. SDK names from import NIDs.
#ifndef RECON_UNK_ND_HTTP_H
#define RECON_UNK_ND_HTTP_H

#include <stdint.h>
#include <stddef.h>

struct Unk_HttpUri {
    uint64_t field_00;
    const char *scheme, *user, *password, *host, *path, *query, *fragment;
    uint16_t port; // +0x40
    char pad_42[14];
};

struct Unk_HttpEvent {
    uint32_t flags;
    char pad_04[20];
};

struct Unk_04f45d0;
typedef int (*Unk_HttpSslFn)(int, unsigned, void*, int, void*);
extern "C" {
int sceHttpAbortWaitRequest(void*);
int sceHttpAddRequestHeader(int, const char*, const char*, int);
int sceHttpCreateConnectionWithURL(int, const char*, int);
int sceHttpCreateEpoll(int, void**);
int sceHttpCreateRequestWithURL(int, int, const char*, uint64_t);
int sceHttpCreateTemplate(int, const char*, int, int);
int sceHttpDeleteConnection(int);
int sceHttpDeleteRequest(int);
int sceHttpDeleteTemplate(int);
int sceHttpDestroyEpoll(int, void*);
int sceHttpGetAllResponseHeaders(int, const char**, size_t*);
int sceHttpGetResponseContentLength(int, int*, uint64_t*);
int sceHttpGetStatusCode(int, int*);
int sceHttpInit(int, int, size_t);
int sceHttpParseResponseHeader(const char*, size_t, const char*, const char**, size_t*);
int sceHttpReadData(int, void*, size_t);
int sceHttpRemoveRequestHeader(int, const char*);
int sceHttpSendRequest(int, const void*, size_t);
int sceHttpSetEpoll(int, void*, void*);
int sceHttpSetNonblock(int, int);
int sceHttpTerm(int);
int sceHttpUnsetEpoll(int);
int sceHttpUriBuild(char*, size_t*, size_t, const Unk_HttpUri*, unsigned);
int sceHttpUriParse(Unk_HttpUri*, const char*, void*, size_t*, size_t);
int sceHttpWaitRequest(void*, Unk_HttpEvent*, int, int);
int sceHttpsSetSslCallback(int, Unk_HttpSslFn, void*);
int64_t sceKernelLseek(int, int64_t, int);
int sceKernelUnlink(const char*);
int sceKernelRename(const char*, const char*);
int sceRtcFormatRFC2822(char*, const uint64_t*, int);
int sceRtcGetCurrentNetworkTick(uint64_t*);
int sceRtcParseDateTime(uint64_t*, const char*);
int sceRtcSetTick(Unk_04f45d0*, const uint64_t*);
int sceRtcGetTime_t(const Unk_04f45d0*, int64_t*);
int sceSslInit(size_t);
int sceSslTerm(int);
}

// Cross-TU transforms on the download stream and 20-byte digest [I].
void sub_0997cc0(void*, size_t);
void sub_09ad820(void*, const char*, int);
void sub_09ad830(void*, const void*, int);
void sub_09ad840(void*, void*);
void sub_09ad850(const char*, int, const char*, int, void*);

#endif
