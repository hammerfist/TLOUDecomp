// http.cpp - TU 1022 (0x98ec20..0x99246b, 145 functions), net2
// [N] Path and HttpInit_Step0 / Transfer from assert strings.
// [V] Virtual slots at 0x14e9930..0x14e9faf, request fields from ctor stores
// and transfer callbacks. [I] Class names, inheritance and signedness.
// Reconstruction only. Preserves the image's fixed-size buffers and error
// paths, including cases with no checks for missing or oversized input.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/sce-net.h"
#include "unk/sce-kernel-io.h"
#include "unk/nd-http.h"
#include "unk/ndlib-io.h"
#include "unk/game-net.h"
#include "../../corelib/memory/allocator-pool.h"
#include "../../corelib/system/platform/mutex-ps4.h"
#include "../../corelib/system/platform/semaphore-ps4.h"
#include <stdio.h>
#include <string.h>

// @func 0x0098ec20 sym=_ZL11sub_098ec20PcmPKcz
// @func 0x0098ece0 sym=_ZL11sub_098ece0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_098ec20, sub_098ece0)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/http.cpp";

// @func 0x009923f0 sym=_GLOBAL__sub_I_http.cpp
static Unk_AllocatorPool_14f47b0 g_16e6100(0);
static Unk_AllocatorPool_14f47b0 g_16e61d0(0);

// Internal: every reference in the image comes from this TU and is rip-relative [V 0x98ee69].
static void *g_16e62a0, *g_16e62a8;
Unk_Mutex g_16e62b0;
Unk_Semaphore g_16e62d0;
int g_16e62f0, g_16e62f4, g_16e62f8, g_16e62fc;

// @func 0x0098ee00
void sub_098ee00() {} // [V] single ret

// @func 0x0098ee10
void* sub_098ee10(size_t size)
{
    // Q14: source order of the two equality tests is the reverse of the image's compare order;
    // clang 3.8.1 swaps them [V 0x98ee13].
    if (size == 0x10fe9) return g_16e62a0;
    if (size == 0x10014) return g_16e62a8;
    if (size == 0x508) return g_16e61d0.Unk_AllocatorPool_14f47b0::vf_48(size, 8, 0, 0, 0);
    return g_16e6100.Unk_AllocatorPool_14f47b0::vf_48(size, 8, 0, 0, 0);
}

// @func 0x0098ee60
void sub_098ee60(void* p)
{
    if (p == g_16e62a0 || p == g_16e62a8) return;
    if (g_16e6100.Unk_AllocatorPool_14f47b0::vf_70(p))
        g_16e6100.Unk_AllocatorPool_14f47b0::vf_58(p, 0, 0, 0);
    else
        g_16e61d0.Unk_AllocatorPool_14f47b0::vf_58(p, 0, 0, 0);
}

// @func 0x0098eec0
int sub_098eec0() { return g_16e62f4; }

// @func 0x0098f1a0
int sub_098f1a0(int, unsigned errors, void*, int, void*)
{
    puts("Ssl callback:");
    return errors ? -1 : 0;
}

// @func 0x0098eed0
bool HttpInit_Step0()
{
    int bytes = sub_0c7d010(0x23);
    Unk_AllocContext ctx = {5};
    char* mem = (char*)sub_0c812c0(bytes < 0 ? -1 : bytes, &ctx, 8);
    g_16e6100.Unk_AllocatorPool_14f47b0::vf_e0(mem + 0xfb90, unsigned(bytes) - 0xfb90);
    MakeThreadSafe((Unk_c7e4c0_this*)&g_16e6100);
    g_16e61d0.Unk_AllocatorPool_14f47b0::vf_e0(mem, 0xfb90);
    MakeThreadSafe((Unk_c7e4c0_this*)&g_16e61d0);
    g_16e62a0 = g_16e6100.Unk_AllocatorPool_14f47b0::vf_48(0x10fe9, 8, 0, 0, 0);
    g_16e62a8 = g_16e6100.Unk_AllocatorPool_14f47b0::vf_48(0x10014, 8, 0, 0, 0);

    int id = sceNetPoolCreate("simple", 0x4000, 0);
    RECON_ASSERT(id >= 0, "false", s_file, "HttpInit_Step0", 264);
    g_16e62f8 = id;
    id = sceSslInit(0x4c000);
    if (id < 0) {
        printf("sceSslInit() error: 0x%08X\n", id);
        RECON_ASSERT_FAIL("false", s_file, "HttpInit_Step0", "", 271);
    }
    g_16e62f0 = id;
    id = sceHttpInit(g_16e62f8, id, 0x40000);
    if (id < 0) {
        printf("sceHttpInit() error: 0x%08X\n", id);
        RECON_ASSERT_FAIL("false", s_file, "HttpInit_Step0", "", 278);
    }
    g_16e62f4 = id;
    Unk_MutexDesc mutex;
    mutex.field_00 = 0;
    sub_0c81730(&mutex, "https");
    CreateMutex(&mutex, &g_16e62b0);
    // [V 0x98f0dd] only the counts and the 13 name bytes are stored (no zero fill).
    Unk_SemaphoreDesc sem;
    sem.field_00 = 2;
    sem.field_04 = 2;
    strcpy(sem.field_08, "NdiSemaphore");
    CreateSemaphore(&sem, &g_16e62d0);
    id = sceHttpCreateTemplate(g_16e62f4, "DNTG-HTTPC/1.00", 2, 1);
    if (id < 0) {
        printf("sceHttpCreateTemplate() error: 0x%08X\n", id);
        RECON_ASSERT_FAIL("false", s_file, "HttpInit_Step0", "", 291);
    }
    g_16e62fc = id;
    sceHttpsSetSslCallback(id, sub_098f1a0, 0);
    return true;
}

// @func 0x0098f1c0
bool sub_098f1c0() { return true; }

// @func 0x0098f1d0
bool sub_098f1d0()
{
    sceHttpDeleteTemplate(g_16e62fc);
    sceHttpTerm(g_16e62f4);
    sceSslTerm(g_16e62f0);
    sceNetPoolDestroy(g_16e62f8);
    return true;
}

// Unk_NetInfo overlay. [V] g_1524a70.field_10 is reloaded between slots.
template<class T>
static inline T Unk_HttpInfo(unsigned slot)
{
    typedef T (*Fn)(void*);
    uint8_t* info = g_1524a70.field_10;
    return (*(Fn**)info)[slot / 8](info);
}

// @func 0x0098f210
void sub_098f210(const char* text, char* out)
{
    const char* key = Unk_HttpInfo<const char*>(0x60);
    int len = strlen(Unk_HttpInfo<const char*>(0x60));
    char digest[20];
    sub_09ad850(key, len, text, strlen(text), digest);
    out[sub_04181f0(out, digest, 20)] = 0;
}

// @func 0x0098f2a0
int sub_098f2a0(char* date)
{
    uint64_t tick;
    sceRtcGetCurrentNetworkTick(&tick);
    return sceRtcFormatRFC2822(date, &tick, 0);
}

// Q14: out is taken by reference so a member pointer is read where it is used, after the
// calls, as in the image [V 0x991290].
static inline bool Unk_HttpModified(const char* name, const char* value, int64_t* const& out)
{
    uint64_t tick;
    if (strcmp("Last-Modified", name) || sceRtcParseDateTime(&tick, value)) return false;
    uint64_t date[2];
    sceRtcSetTick((Unk_04f45d0*)date, &tick);
    sceRtcGetTime_t((Unk_04f45d0*)date, out);
    return true;
}

static inline int Unk_HttpOpenTemp(const char* path, char* temp)
{
    char dir[1024];
    strcpy(dir, path);
    char* p = dir;
    while (p[1]) ++p;
    while (*--p != '/') {}
    *p = 0;
    sub_0a4ea40(dir);
    strcpy(temp, path);
    strcpy(temp + strlen(temp), ".dl");
    return sceKernelOpen(temp, 0x601, 0x1ff);
}


// The device GET consumer has a pointer-valued slot at +0x18. The separate
// POST interface in sce-net.h models the same index as an integer.
struct Unk_HttpDeviceSink {
    virtual void vf_00() = 0; // not called here
    virtual int vf_08(const char*, size_t) = 0;
    virtual int vf_10(void*) = 0;
    virtual const char* vf_18() = 0;
};


// Vtable 0x14e9930 [V]
struct Unk_HttpRequest {
    Unk_HttpRequest(int verb);
    int Transfer();
    virtual int vf_00();
    virtual const char* vf_08() = 0;
    virtual const char* vf_10() = 0;
    virtual const char* vf_18() = 0;
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual const char* vf_38();
    virtual const char* vf_40();
    virtual int vf_48();
    virtual const char* vf_50(int offset, uint64_t* count);
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    virtual int vf_68(void* poll);
    int method, responseLength;
    char buffer[0x1000];
};

// Vtable 0x14e99b0 [V]
struct Unk_HttpS3 : Unk_HttpRequest {
    Unk_HttpS3(int verb);
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual const char* vf_38();
    char date[128], host[128], path[512], auth[256], proxy[256];
};

// Vtable 0x14e9a30 [V]
struct Unk_HttpPut : Unk_HttpS3 {
    Unk_HttpPut(const char* src, uint64_t len);
    virtual int vf_48();
    virtual const char* vf_50(int offset, uint64_t* count);
    uint64_t size;
    const char* data;
};

// Vtable 0x14e9ab0 [V]
struct Unk_HttpFilePut : Unk_HttpS3 {
    Unk_HttpFilePut();
    virtual int vf_48();
    virtual const char* vf_50(int offset, uint64_t* count);
    int fd;
    uint64_t size;
    int used;
    char chunk[4096];
    const bool* cancel;
    int* progress;
};

// Vtable 0x14e9b30 [V]
struct Unk_HttpGet : Unk_HttpS3 {
    Unk_HttpGet();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    uint64_t capacity;
    char* data;
    int used;
};

// Vtable 0x14e9bb0 [V]
struct Unk_HttpFileGet : Unk_HttpS3 {
    Unk_HttpFileGet();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    int used, fd, field_1518;
    int* progress;
    const bool* cancel;
};

// Vtable 0x14e9c30 [V]
struct Unk_HttpDelete : Unk_HttpS3 {
    Unk_HttpDelete();
    uint8_t field_1510[0x18];   // INFERRED: tail not touched here; size from the frame of sub_09907f0 [V 0x9907f5]
};

// Vtable 0x14e9cb0 [V]
struct Unk_HttpStream : Unk_HttpRequest {
    Unk_HttpStream();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    virtual int vf_68(void* poll);
    char scheme[32], host[128], path[768];
    int port;
    Unk_HttpDataFn dataFn;
    int (*waitFn)(void*, void**);
    void* context;
};

// Vtable 0x14e9d30 [V]
struct Unk_HttpCache : Unk_HttpRequest {
    Unk_HttpCache();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    char scheme[32], host[128], path[512];
    int port;
    char local[256];
    int64_t modified;
    char* data;
    int used, capacity;
    bool cache;
    bool* hit;
};

// Vtable 0x14e9db0 [V]
struct Unk_HttpTime : Unk_HttpRequest {
    Unk_HttpTime();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    char scheme[32], host[128], path[512];
    int port;
    int64_t* modified;
};

// Vtable 0x14e9e30 [V]
struct Unk_HttpDownload : Unk_HttpRequest {
    Unk_HttpDownload();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    char scheme[32], host[128], path[512];
    int port;
    char local[256], temp[256];
    int64_t modified;
    unsigned written;
    int fd, received, pending;
    char chunk[0x4000];
    int field_54d0;
    bool haveHeader;
    unsigned payloadSize;
    char digest[20];
    char state[0xb8];
    bool* hit;
    int* progress;
};

// Vtable 0x14e9eb0 [V]
struct Unk_HttpPost : Unk_HttpRequest {
    Unk_HttpPost();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual int vf_48();
    virtual const char* vf_50(int offset, uint64_t* count);
    virtual int vf_60(const char* bytes, size_t count);
    char scheme[32], host[128], path[768];
    int port;
    Unk_HttpUploadSource* source;
    uint8_t field_13c0[8];   // INFERRED: tail not touched here; size from the frame of sub_0991d50 [V 0x991d55]
};

// Vtable 0x14e9f30 [V]
struct Unk_HttpDevice : Unk_HttpRequest {
    Unk_HttpDevice();
    virtual int vf_00();
    virtual const char* vf_08();
    virtual const char* vf_10();
    virtual const char* vf_18();
    virtual const char* vf_20();
    virtual const char* vf_28();
    virtual const char* vf_30();
    virtual const char* vf_40();
    virtual int vf_58(const char* name, const char* value);
    virtual int vf_60(const char* bytes, size_t count);
    virtual int vf_68(void* poll);
    char scheme[32], host[128], path[768];
    int port;
    Unk_HttpDeviceSink* source;
    uint8_t field_13c0[0x18];   // INFERRED: tail not touched here; size from the frame of sub_0991fc0 [V 0x991fc5]
};

// @func 0x0098f2d0 sym=_ZN15Unk_HttpRequestC2Ei
Unk_HttpRequest::Unk_HttpRequest(int verb)
    : method(verb) {}

// @func 0x0098fc40 sym=_ZN10Unk_HttpS3C2Ei
Unk_HttpS3::Unk_HttpS3(int verb)
    : Unk_HttpRequest(verb) {}

// @func 0x0098ff90 sym=_ZN10Unk_HttpS35vf_08Ev
const char* Unk_HttpS3::vf_08() { return "http"; }

// @func 0x0098ffa0 sym=_ZN10Unk_HttpS35vf_10Ev
const char* Unk_HttpS3::vf_10() { return host; }

// @func 0x0098ffb0 sym=_ZN10Unk_HttpS35vf_18Ev
const char* Unk_HttpS3::vf_18() { return path; }

// @func 0x0098ffc0 sym=_ZN10Unk_HttpS35vf_28Ev
const char* Unk_HttpS3::vf_28() { return date; }

// @func 0x0098ffd0 sym=_ZN10Unk_HttpS35vf_30Ev
const char* Unk_HttpS3::vf_30() { return Unk_HttpInfo<bool>(0x40) ? 0 : auth; }

// @func 0x00990010 sym=_ZN10Unk_HttpS35vf_38Ev
const char* Unk_HttpS3::vf_38() { return Unk_HttpInfo<bool>(0x40) ? proxy : 0; }

// @func 0x00990050 sym=_ZN10Unk_HttpS35vf_20Ev
const char* Unk_HttpS3::vf_20() { return method == 4 ? "text/plain" : 0; }

// @func 0x00990070 sym=_ZN11Unk_HttpPutC2EPKcm
Unk_HttpPut::Unk_HttpPut(const char* src, uint64_t len)
    : Unk_HttpS3(4), size(len), data(src) {}

// @func 0x009900b0 sym=_ZN11Unk_HttpPut5vf_48Ev
int Unk_HttpPut::vf_48() { return size; }

// @func 0x009900c0 sym=_ZN11Unk_HttpPut5vf_50EiPm
const char* Unk_HttpPut::vf_50(int offset, uint64_t* count)
{
    // [V 0x9900d7] the clamped count is stored back unconditionally.
    uint64_t total = size;
    uint64_t want = *count;   // Q14: read before the offset is widened [V 0x9900c7]
    uint64_t left = total - offset;
    *count = want < left ? want : left;
    return data + offset;
}

// @func 0x00990150 sym=_ZN15Unk_HttpFilePutC2Ev
Unk_HttpFilePut::Unk_HttpFilePut()
    : Unk_HttpS3(4), fd(0), size(0), used(0), cancel(0), progress(0) {}

// @func 0x00990250 sym=_ZN15Unk_HttpFilePut5vf_48Ev
int Unk_HttpFilePut::vf_48() { return size; }

// @func 0x00990260 sym=_ZN15Unk_HttpFilePut5vf_50EiPm
const char* Unk_HttpFilePut::vf_50(int offset, uint64_t* count)
{
    if (cancel && *cancel) return 0;
    uint64_t len = size - offset;
    if (*count < len) len = *count;
    if (len > sizeof(chunk)) len = sizeof(chunk);
    if (offset != used && (int)sceKernelLseek(fd, offset, 0) < 0) return 0;
    int64_t n = sceKernelRead(fd, chunk, len);
    if (n <= 0) return 0;
    used += n;
    if (progress) *progress = 100 - (size - used) * 100 / size;
    *count = n;
    return chunk;
}

// @func 0x00990450 sym=_ZN11Unk_HttpGetC2Ev
Unk_HttpGet::Unk_HttpGet()
    : Unk_HttpS3(0), capacity(0), data(0), used(0) {}

// @func 0x009904c0 sym=_ZN11Unk_HttpGet5vf_60EPKcm
int Unk_HttpGet::vf_60(const char* bytes, size_t count)
{
    if (used + count > capacity) return -1;
    memcpy(data + used, bytes, count);
    used += count;
    return count;
}

// @func 0x009905a0 sym=_ZN15Unk_HttpFileGetC2Ev
Unk_HttpFileGet::Unk_HttpFileGet()
    : Unk_HttpS3(0), fd(0)
{
    // Q14: fd is stored before used [V 0x9905b9]; the remaining fields follow in member order.
    used = 0;
    field_1518 = 0;
    progress = 0;
    cancel = 0;
}

// @func 0x00990670 sym=_ZN15Unk_HttpFileGet5vf_60EPKcm
int Unk_HttpFileGet::vf_60(const char* bytes, size_t count)
{
    if (cancel && *cancel) return -1;
    if (!count) return 0;
    int64_t n = sceKernelWrite(fd, bytes, count);
    if (n <= 0 || (size_t)n != count) return n;
    used += count;
    if (progress) *progress = 100 - (responseLength - used) * 100 / responseLength;
    return count;
}

// @func 0x009907c0 sym=_ZN14Unk_HttpDeleteC2Ev
Unk_HttpDelete::Unk_HttpDelete()
    : Unk_HttpS3(5) {}

// @func 0x00990850 sym=_ZN14Unk_HttpStreamC2Ev
Unk_HttpStream::Unk_HttpStream()
    : Unk_HttpRequest(0) {}

// @func 0x00990a10 sym=_ZN14Unk_HttpStream5vf_68EPv
int Unk_HttpStream::vf_68(void* poll)
{
    if (!waitFn) return 0;
    // Q14: the argument is spilled only on the call path, after the null test [V 0x990a26].
    void* arg = poll;
    return waitFn(context, &arg);
}

// @func 0x00990a40 sym=_ZN14Unk_HttpStream5vf_60EPKcm
int Unk_HttpStream::vf_60(const char* bytes, size_t count) { return dataFn(context, bytes, count); }

// @func 0x00990b30 sym=_ZN13Unk_HttpCacheC2Ev
Unk_HttpCache::Unk_HttpCache()
    : Unk_HttpRequest(0), data(0), used(0), capacity(0), cache(false), hit(0) {}

// @func 0x00990d40 sym=_ZN13Unk_HttpCache5vf_58EPKcS1_
int Unk_HttpCache::vf_58(const char* name, const char* value)
{
    if (!cache || !Unk_HttpModified(name, value, &modified)) return 0;
    Unk_KernelStat st;
    if (sceKernelStat(local, &st) || st.mtime.tv_sec != modified) return 0;
    if (st.size > capacity) return -1;
    int fd = sceKernelOpen(local, 0, 0x16d);
    sceKernelRead(fd, data, st.size);
    sceKernelClose(fd);
    if (hit) *hit = true;
    return st.size;
}

// @func 0x00990e50 sym=_ZN13Unk_HttpCache5vf_60EPKcm
int Unk_HttpCache::vf_60(const char* bytes, size_t count)
{
    if (used + count >= (size_t)capacity) return -1;
    memcpy(data + used, bytes, count);
    used += count;
    return count;
}

// @func 0x00991090 sym=_ZN12Unk_HttpTimeC2Ev
Unk_HttpTime::Unk_HttpTime()
    : Unk_HttpRequest(0) {}

// @func 0x00991240 sym=_ZN12Unk_HttpTime5vf_58EPKcS1_
int Unk_HttpTime::vf_58(const char* name, const char* value) { return modified && Unk_HttpModified(name, value, modified); }

// @func 0x009912c0 sym=_ZN12Unk_HttpTime5vf_60EPKcm
int Unk_HttpTime::vf_60(const char* bytes, size_t count) { return count; }

// @func 0x00991360 sym=_ZN16Unk_HttpDownloadC2Ev
Unk_HttpDownload::Unk_HttpDownload()
    : Unk_HttpRequest(0), written(0), fd(0), received(0), pending(0),
      haveHeader(false), hit(0), progress(0) {}

// @func 0x00991570 sym=_ZN16Unk_HttpDownload5vf_58EPKcS1_
int Unk_HttpDownload::vf_58(const char* name, const char* value)
{
    if (!Unk_HttpModified(name, value, &modified)) return 0;
    Unk_KernelStat st;
    if (sceKernelStat(local, &st) || st.mtime.tv_sec != modified) return 0;
    if (hit) *hit = true;
    return st.size;
}

// @func 0x00991620 sym=_ZN16Unk_HttpDownload5vf_60EPKcm
int Unk_HttpDownload::vf_60(const char* bytes, size_t count)
{
    int result = 0;
    if (!received) {
        result = sceKernelUnlink(local);
        if (result < 0 && result != (int)0x80020002) return result;
        fd = Unk_HttpOpenTemp(local, temp);
        if (fd < 0) return fd;
    }

    memcpy(chunk + pending, bytes, count);
    pending += count;
    received += count;
    if (!haveHeader) {
        if (pending < 25) return count;
        // [V 0x9916b8] size and digest are taken with one 24-byte copy (payloadSize at
        // +0x54d8 and digest at +0x54dc are contiguous).
        memcpy(&payloadSize, chunk, sizeof(payloadSize) + sizeof(digest));
        for (int i = 0; i < pending - 24; ++i) chunk[i] = chunk[i + 24];
        pending -= 24;
        payloadSize = __builtin_bswap32(payloadSize);
        haveHeader = true;
        __builtin_ia32_rdtsc();   // [V] an rdtsc whose result is unused
    }
    if (progress) *progress = (uint64_t)received * 100 / responseLength;

    // [V] Only the final block can exceed 0x2000. Digest covers padding too.
    if (received != responseLength && pending < 0x2000) return count;
    unsigned len = received == responseLength || pending <= 0x2000 ? pending : 0x2000;
    sub_0997cc0(chunk, len);
    sub_09ad830(state, chunk, len);
    unsigned n = payloadSize - written;
    if (n > len) n = len;
    int64_t saved = sceKernelWrite(fd, chunk, n);
    if (saved < 0 || saved != n) {
        sceKernelClose(fd);
        sceKernelUnlink(temp);
        fd = 0;
        return result;
    }
    written += n;
    for (unsigned i = 0; i < pending - len; ++i) chunk[i] = chunk[len + i];
    pending -= len;
    return count;
}

// @func 0x00991b50 sym=_ZN12Unk_HttpPostC2Ev
Unk_HttpPost::Unk_HttpPost()
    : Unk_HttpRequest(1) {}

// @func 0x00991d00 sym=_ZN12Unk_HttpPost5vf_50EiPm
const char* Unk_HttpPost::vf_50(int offset, uint64_t* count) { return source->vf_00(offset, count); }

// @func 0x00991d20 sym=_ZN12Unk_HttpPost5vf_60EPKcm
int Unk_HttpPost::vf_60(const char* bytes, size_t count) { return source->vf_08(bytes, count); }

// @func 0x00991dc0 sym=_ZN14Unk_HttpDeviceC2Ev
Unk_HttpDevice::Unk_HttpDevice()
    : Unk_HttpRequest(0) {}

// @func 0x00991f60 sym=_ZN14Unk_HttpDevice5vf_68EPv
int Unk_HttpDevice::vf_68(void* poll) { return source->vf_10(poll); }

// @func 0x00991f70 sym=_ZN14Unk_HttpDevice5vf_60EPKcm
int Unk_HttpDevice::vf_60(const char* bytes, size_t count) { return source->vf_08(bytes, count); }

// @func 0x00992040 sym=_ZN15Unk_HttpRequest5vf_00Ev
int Unk_HttpRequest::vf_00() { return 80; }

// @func 0x00992050 sym=_ZN15Unk_HttpRequest5vf_40Ev
const char* Unk_HttpRequest::vf_40() { return 0; }

// @func 0x00992060 sym=_ZN15Unk_HttpRequest5vf_48Ev
int Unk_HttpRequest::vf_48() { return 0; }

// @func 0x00992070 sym=_ZN15Unk_HttpRequest5vf_50EiPm
const char* Unk_HttpRequest::vf_50(int offset, uint64_t* count) { return 0; }

// @func 0x00992080 sym=_ZN15Unk_HttpRequest5vf_58EPKcS1_
int Unk_HttpRequest::vf_58(const char* name, const char* value) { return 0; }

// @func 0x00992090 sym=_ZN15Unk_HttpRequest5vf_60EPKcm
int Unk_HttpRequest::vf_60(const char* bytes, size_t count) { return 0; }

// @func 0x009920a0 sym=_ZN15Unk_HttpRequest5vf_68EPv
int Unk_HttpRequest::vf_68(void* poll) { return 0; }

// @func 0x009920b0 sym=_ZN11Unk_HttpGet5vf_58EPKcS1_
int Unk_HttpGet::vf_58(const char* name, const char* value) { return 0; }

// @func 0x009920c0 sym=_ZN15Unk_HttpFileGet5vf_58EPKcS1_
int Unk_HttpFileGet::vf_58(const char* name, const char* value) { return 0; }

// @func 0x009920d0 sym=_ZN14Unk_HttpStream5vf_00Ev
int Unk_HttpStream::vf_00() { return port; }

// @func 0x009920e0 sym=_ZN14Unk_HttpStream5vf_08Ev
const char* Unk_HttpStream::vf_08() { return scheme; }

// @func 0x009920f0 sym=_ZN14Unk_HttpStream5vf_10Ev
const char* Unk_HttpStream::vf_10() { return host; }

// @func 0x00992100 sym=_ZN14Unk_HttpStream5vf_18Ev
const char* Unk_HttpStream::vf_18() { return path; }

// @func 0x00992110 sym=_ZN14Unk_HttpStream5vf_20Ev
const char* Unk_HttpStream::vf_20() { return 0; }

// @func 0x00992120 sym=_ZN14Unk_HttpStream5vf_28Ev
const char* Unk_HttpStream::vf_28() { return 0; }

// @func 0x00992130 sym=_ZN14Unk_HttpStream5vf_30Ev
const char* Unk_HttpStream::vf_30() { return 0; }

// @func 0x00992140 sym=_ZN15Unk_HttpRequest5vf_38Ev
const char* Unk_HttpRequest::vf_38() { return 0; }

// @func 0x00992150 sym=_ZN14Unk_HttpStream5vf_58EPKcS1_
int Unk_HttpStream::vf_58(const char* name, const char* value) { return 0; }

// @func 0x00992160 sym=_ZN13Unk_HttpCache5vf_00Ev
int Unk_HttpCache::vf_00() { return port; }

// @func 0x00992170 sym=_ZN13Unk_HttpCache5vf_08Ev
const char* Unk_HttpCache::vf_08() { return scheme; }

// @func 0x00992180 sym=_ZN13Unk_HttpCache5vf_10Ev
const char* Unk_HttpCache::vf_10() { return host; }

// @func 0x00992190 sym=_ZN13Unk_HttpCache5vf_18Ev
const char* Unk_HttpCache::vf_18() { return path; }

// @func 0x009921a0 sym=_ZN13Unk_HttpCache5vf_20Ev
const char* Unk_HttpCache::vf_20() { return 0; }

// @func 0x009921b0 sym=_ZN13Unk_HttpCache5vf_28Ev
const char* Unk_HttpCache::vf_28() { return 0; }

// @func 0x009921c0 sym=_ZN13Unk_HttpCache5vf_30Ev
const char* Unk_HttpCache::vf_30() { return 0; }

// @func 0x009921d0 sym=_ZN12Unk_HttpTime5vf_00Ev
int Unk_HttpTime::vf_00() { return port; }

// @func 0x009921e0 sym=_ZN12Unk_HttpTime5vf_08Ev
const char* Unk_HttpTime::vf_08() { return scheme; }

// @func 0x009921f0 sym=_ZN12Unk_HttpTime5vf_10Ev
const char* Unk_HttpTime::vf_10() { return host; }

// @func 0x00992200 sym=_ZN12Unk_HttpTime5vf_18Ev
const char* Unk_HttpTime::vf_18() { return path; }

// @func 0x00992210 sym=_ZN12Unk_HttpTime5vf_20Ev
const char* Unk_HttpTime::vf_20() { return 0; }

// @func 0x00992220 sym=_ZN12Unk_HttpTime5vf_28Ev
const char* Unk_HttpTime::vf_28() { return 0; }

// @func 0x00992230 sym=_ZN12Unk_HttpTime5vf_30Ev
const char* Unk_HttpTime::vf_30() { return 0; }

// @func 0x00992240 sym=_ZN16Unk_HttpDownload5vf_00Ev
int Unk_HttpDownload::vf_00() { return port; }

// @func 0x00992250 sym=_ZN16Unk_HttpDownload5vf_08Ev
const char* Unk_HttpDownload::vf_08() { return scheme; }

// @func 0x00992260 sym=_ZN16Unk_HttpDownload5vf_10Ev
const char* Unk_HttpDownload::vf_10() { return host; }

// @func 0x00992270 sym=_ZN16Unk_HttpDownload5vf_18Ev
const char* Unk_HttpDownload::vf_18() { return path; }

// @func 0x00992280 sym=_ZN16Unk_HttpDownload5vf_20Ev
const char* Unk_HttpDownload::vf_20() { return 0; }

// @func 0x00992290 sym=_ZN16Unk_HttpDownload5vf_28Ev
const char* Unk_HttpDownload::vf_28() { return 0; }

// @func 0x009922a0 sym=_ZN16Unk_HttpDownload5vf_30Ev
const char* Unk_HttpDownload::vf_30() { return 0; }

// @func 0x009922b0 sym=_ZN12Unk_HttpPost5vf_00Ev
int Unk_HttpPost::vf_00() { return port; }

// @func 0x009922c0 sym=_ZN12Unk_HttpPost5vf_08Ev
const char* Unk_HttpPost::vf_08() { return scheme; }

// @func 0x009922d0 sym=_ZN12Unk_HttpPost5vf_10Ev
const char* Unk_HttpPost::vf_10() { return host; }

// @func 0x009922e0 sym=_ZN12Unk_HttpPost5vf_18Ev
const char* Unk_HttpPost::vf_18() { return path; }

// @func 0x009922f0 sym=_ZN12Unk_HttpPost5vf_20Ev
const char* Unk_HttpPost::vf_20() { return "multipart/form-data; boundary=----------------------------$$NaUgHtYdOg$$UnChArTeD3$$"; }

// @func 0x00992300 sym=_ZN12Unk_HttpPost5vf_28Ev
const char* Unk_HttpPost::vf_28() { return 0; }

// @func 0x00992310 sym=_ZN12Unk_HttpPost5vf_30Ev
const char* Unk_HttpPost::vf_30() { return 0; }

// @func 0x00992320 sym=_ZN12Unk_HttpPost5vf_48Ev
int Unk_HttpPost::vf_48() { return source->m_size; }

// @func 0x00992330 sym=_ZN14Unk_HttpDevice5vf_00Ev
int Unk_HttpDevice::vf_00() { return port; }

// @func 0x00992340 sym=_ZN14Unk_HttpDevice5vf_08Ev
const char* Unk_HttpDevice::vf_08() { return scheme; }

// @func 0x00992350 sym=_ZN14Unk_HttpDevice5vf_10Ev
const char* Unk_HttpDevice::vf_10() { return host; }

// @func 0x00992360 sym=_ZN14Unk_HttpDevice5vf_18Ev
const char* Unk_HttpDevice::vf_18() { return path; }

// @func 0x00992370 sym=_ZN14Unk_HttpDevice5vf_20Ev
const char* Unk_HttpDevice::vf_20() { return 0; }

// @func 0x00992380 sym=_ZN14Unk_HttpDevice5vf_28Ev
const char* Unk_HttpDevice::vf_28() { return 0; }

// @func 0x00992390 sym=_ZN14Unk_HttpDevice5vf_30Ev
const char* Unk_HttpDevice::vf_30() { return 0; }

// @func 0x009923a0 sym=_ZN14Unk_HttpDevice5vf_40Ev
const char* Unk_HttpDevice::vf_40() { return source->vf_18(); }

// @func 0x009923b0 sym=_ZN14Unk_HttpDevice5vf_58EPKcS1_
int Unk_HttpDevice::vf_58(const char* name, const char* value) { return 0; }

// @func 0x009923c0 sym=_ZN15Unk_HttpRequest5vf_20Ev
const char* Unk_HttpRequest::vf_20() { return 0; }

// @func 0x009923d0 sym=_ZN15Unk_HttpRequest5vf_28Ev
const char* Unk_HttpRequest::vf_28() { return 0; }

// @func 0x009923e0 sym=_ZN15Unk_HttpRequest5vf_30Ev
const char* Unk_HttpRequest::vf_30() { return 0; }

static inline void Unk_HttpHeader(const char* name, const char* value)
{
    if (value) sceHttpAddRequestHeader(g_16e62fc, name, value, 0);
    else sceHttpRemoveRequestHeader(g_16e62fc, name);
}

// [V] Indices of the relative jump table at 0x114f120. Cases fall through
// until the next operation reports 0x80431082 or a callback ends the transfer.
// @func 0x0098f2f0
int Unk_HttpRequest::Transfer()
{
    const int again = (int)0x80431082;
    Wait(&g_16e62d0, ~0u);
    void* poll = 0;
    uint64_t count = vf_48();
    sceHttpSetNonblock(g_16e62fc, 1);
    Unk_HttpHeader("Content-Type", vf_20());
    Unk_HttpHeader("Date", vf_28());
    Unk_HttpHeader("Authorization", vf_30());
    Unk_HttpHeader("NdProxy", vf_38());
    Unk_HttpHeader("device-id", vf_40());

    int conn = 0, request = 0, verb = 0;
    int64_t sent = 0, received = 0;
    int rc = sceHttpCreateEpoll(g_16e62f4, &poll);
    if (rc < 0) {
        printf("sceHttpCreateEpoll() error: 0x%08X\n", rc);
        sent = received = rc;
        goto cleanup;
    }
    {
        verb = method;
        Unk_HttpUri uri = {};
        uri.host = vf_10();
        uri.path = vf_18();
        uri.scheme = vf_08();
        uri.port = vf_00();
        char url[1024];
        sceHttpUriBuild(url, 0, sizeof(url), &uri, 0xffff);
        printf("Creating Connection URL: %s\n", url);
        conn = sceHttpCreateConnectionWithURL(g_16e62fc, url, 0);
        if (conn < 0) {
            printf("sceHttpCreateConnection() error: 0x%08X\n", conn);
            sent = received = conn;
            goto cleanup;
        }

        uint64_t total = vf_48();
        request = sceHttpCreateRequestWithURL(conn, verb, url, total);
        if (request < 0) {
            printf("sceHttpCreateRequestWithURL() error: 0x%08X\n", request);
            sent = received = request;
            goto cleanup;
        }
        rc = sceHttpSetEpoll(request, poll, 0);
        if (rc < 0) {
            printf("sceHttpSetEpoll() error: 0x%08X\n", rc);
            RECON_ASSERT_FAIL("false", s_file, "Transfer", "", 537);
        }

        const char* bytes = vf_50(0, &count);
        rc = sceHttpSendRequest(request, bytes, count);
        if (rc < 0 && rc != again) {
            printf("sceHttpSendRequest() error: 0x%08X\n", rc);
            sent = received = rc;
            goto cleanup;
        }
        enum { Send, Status, Headers, Length, Read };
        int stage = rc == again ? Send : Status;
        int timeouts = 0;
        bool done = false;
        do {
            Unk_HttpEvent events[8];
            int n = sceHttpWaitRequest(poll, events, 8, 1000000);
            timeouts = n == 0 ? timeouts + 1 : 0;
            if (timeouts == 10 || vf_68(poll) < 0) {
                sent = received = -1;
                break;
            }
            for (int i = 0; i < n; ++i) {
                if (events[i].flags & 8) goto cleanup;
                switch (stage) {
                case Send:
                    count = total;
                    bytes = vf_50(sent, &count);
                    rc = sceHttpSendRequest(request, bytes, count);
                    if (rc == again) break;
                    if (rc < 0) {
                        sent = received = rc;
                        goto cleanup;
                    }
                    sent += count;
                    if ((verb == 1 || verb == 4) && (uint64_t)sent < total) break;
                    stage = Status;
                case Status: {
                    int status;
                    if (sceHttpGetStatusCode(request, &status) == again) break;
                    if (verb != 1 && verb != 4 && status != (method == 5 ? 204 : 200)) {
                        sent = received = -int64_t(status);
                        goto cleanup;
                    }
                    stage = Headers;
                }
                case Headers: {
                    const char *headers, *value;
                    size_t length, size;
                    rc = sceHttpGetAllResponseHeaders(request, &headers, &length);
                    if (rc == again) break;
                    if (!rc && sceHttpParseResponseHeader(headers, length, "Last-Modified", &value, &size) >= 0) {
                        char date[128];
                        strncpy(date, value, size < 127 ? size : 127);
                        date[size] = 0; // [V] index before clamping, 0x98f8e2
                        rc = vf_58("Last-Modified", date);
                        if (rc) {
                            sent = received = rc;
                            goto cleanup;
                        }
                    }
                    stage = Length;
                }
                case Length: {
                    int type;
                    uint64_t length;
                    rc = sceHttpGetResponseContentLength(request, &type, &length);
                    if (rc == again) break;
                    responseLength = rc >= 0 && type == 0 ? (int)length : 0;
                    stage = Read;
                }
                case Read:
                    while (!done) {
                        rc = sceHttpReadData(request, buffer, sizeof(buffer));
                        if (rc == again) continue;
                        if (rc < 0) {
                            sent = received = -1;
                            goto cleanup;
                        }
                        int used = vf_60(buffer, rc);
                        received += used;
                        done = !rc || used < 0 ||
                               ((verb == 0 || verb == 1) && received == responseLength);
                    }
                }
            }
        } while (!done);
    }
cleanup:
    if (request > 0) {
        rc = sceHttpUnsetEpoll(request);
        if (rc < 0) printf("sceHttpUnsetEpoll() error: 0x%08X\n", rc);
        rc = sceHttpDeleteRequest(request);
        if (rc < 0) printf("sceHttpDeleteRequest() error: 0x%08X\n", rc);
    }
    if (poll) {
        rc = sceHttpDestroyEpoll(g_16e62f4, poll);
        if (rc < 0) printf("sceHttpDeleteRequest() error: 0x%08X\n", rc);
    }
    if (conn > 0) {
        rc = sceHttpDeleteConnection(conn);
        if (rc < 0) printf("sceHttpDeleteConnection() error: 0x%08X\n", rc);
    }
    Post(&g_16e62d0);
    return verb ? sent : received;
}

// @func 0x0098fc60
int sub_098fc60(Unk_HttpS3* p, const char* bucket, const char* key)
{
    sub_098f2a0(p->date);
    int verb = p->method;
    char text[256];
    if (Unk_HttpInfo<bool>(0x40)) {
        p->auth[0] = 0;
        snprintf(p->host, 128, "%s", Unk_HttpInfo<const char*>(0x50));
        snprintf(p->path, 512, "/s3/%s/%s", bucket, key);
        const char* user = (char*)g_1524a70.field_10 + 0x68;
        int n = snprintf(text, 256, "%s:%d", user, Unk_HttpInfo<int>(0x78));
        p->proxy[sub_04181f0(p->proxy, text, n)] = 0;
    } else {
        p->proxy[0] = 0;
        if (verb == 0 || verb == 5) {
            snprintf(p->host, 128, "%s.s3.amazonaws.com", bucket);
            snprintf(p->path, 512, "/%s", key);
            if (verb == 0)
                sprintf(text, "GET\n\n\n%s\n/%s/%s", p->date, bucket, *key == '?' ? "" : key);
            else
                sprintf(text, "DELETE\n\n\n%s\n/%s/%s", p->date, bucket, key);
        } else if (verb == 4) {
            snprintf(p->host, 128, "s3.amazonaws.com");
            snprintf(p->path, 512, "/%s/%s", bucket, key);
            sprintf(text, "PUT\n\n%s\n%s\n/%s/%s", p->vf_20(), p->date, bucket, key);
        }
        char encoded[256];
        sub_098f210(text, encoded);
        sprintf(p->auth, "AWS %s:%s", Unk_HttpInfo<const char*>(0x58), encoded);
    }
    return 0;
}

// @func 0x009900a0
int sub_09900a0(Unk_HttpPut* p, const char* bucket, const char* key)
{
    sub_098fc60(p, bucket, key);
    return 0;
}

// @func 0x009900f0
int sub_09900f0(const char* bucket, const char* key, const char* data, int size)
{
    Unk_HttpPut put(data, size);
    sub_09900a0(&put, bucket, key);
    return put.Transfer();
}

// @func 0x009901a0
int sub_09901a0(Unk_HttpFilePut* p, const char* bucket, const char* key,
                const char* path, int* progress, const bool* cancel)
{
    sub_098fc60(p, bucket, key);
    Unk_KernelStat st;
    int rc = sceKernelStat(path, &st);
    if (rc < 0) return rc;
    p->size = st.size;
    p->fd = sceKernelOpen(path, 0, 0x16d);
    p->cancel = cancel;
    p->progress = progress;
    return 0;
}

// @func 0x00990220
int sub_0990220(Unk_HttpFilePut* p)
{
    if (p->fd) {
        sceKernelClose(p->fd);
        p->fd = 0;
    }
    return 0;
}

// @func 0x00990350
int sub_0990350(const char* bucket, const char* key, const char* path,
                int* progress, const bool* cancel)
{
    Unk_HttpFilePut put;
    int rc = sub_09901a0(&put, bucket, key, path, progress, cancel);
    if (rc >= 0) rc = put.Transfer();
    sub_0990220(&put);
    return rc;
}

// @func 0x00990480
int sub_0990480(Unk_HttpGet* p, const char* bucket, const char* key, char* data, uint64_t size)
{
    sub_098fc60(p, bucket, key);
    p->used = 0;
    p->capacity = size;
    p->data = data;
    return 0;
}

// @func 0x00990510
int sub_0990510(const char* bucket, const char* key, char* data, int size)
{
    Unk_HttpGet get;
    sub_0990480(&get, bucket, key, data, size);
    return get.Transfer();
}

// @func 0x009905e0
int sub_09905e0(Unk_HttpFileGet* p, const char* bucket, const char* key,
                const char* path, int* progress, const bool* cancel)
{
    sub_098fc60(p, bucket, key);
    p->fd = sceKernelOpen(path, 0x601, 0x1ff);
    if (p->fd >= 0) {
        p->progress = progress;
        p->cancel = cancel;
    }
    return 0;
}

// @func 0x00990640
int sub_0990640(Unk_HttpFileGet* p, const char* path, bool keep)
{
    sceKernelClose(p->fd);
    if (!keep) sceKernelUnlink(path);
    return 0;
}

// @func 0x009906f0
int sub_09906f0(const char* bucket, const char* key, const char* path,
                int* progress, const bool* cancel)
{
    Unk_HttpFileGet get;
    sub_09905e0(&get, bucket, key, path, progress, cancel);
    int rc = get.Transfer();
    sub_0990640(&get, path, rc > 0);
    return rc;
}

// @func 0x009907e0
int sub_09907e0(Unk_HttpDelete* p, const char* bucket, const char* key)
{
    sub_098fc60(p, bucket, key);
    return 0;
}

// @func 0x009907f0
int sub_09907f0(const char* bucket, const char* key)
{
    Unk_HttpDelete del;
    sub_09907e0(&del, bucket, key);
    return del.Transfer();
}

// [V] Six inlined copies, each parsing twice to size and populate the arena.
// Path copies are limited to 512 even when port is at +0x13b0.
template<class Request>
static inline void Unk_HttpParse(Request* p, const char* url)
{
    Unk_HttpUri uri;
    size_t size = 0;   // Q14: declared after uri, the image's frame order [V 0x9908aa]
    sceHttpUriParse(&uri, url, 0, &size, 0);
    void* mem = sub_098ee10(size);
    sceHttpUriParse(&uri, url, mem, &size, size);
    p->port = uri.port;
    strncpy(p->host, uri.host, 128);
    strncpy(p->path, uri.path, 512);
    if (*uri.query) strcat(p->path, uri.query);
    strncpy(p->scheme, uri.scheme, 32);
    sub_098ee60(mem);
}

// @func 0x00990870
int sub_0990870(Unk_HttpStream* p, const char* url, const void* wait,
                Unk_HttpDataFn fn, void* context)
{
    p->waitFn = (int (*)(void*, void**))wait;
    p->dataFn = fn;
    p->context = context;
    Unk_HttpParse(p, url);
    printf(" -------------------------------- %s\n", url);
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x00990a50
int sub_0990a50(Unk_HttpStream* p)
{
    if (p->port == 443) Unlock(&g_16e62b0);
    p->dataFn(p->context, 0, 0);
    return 0;
}

// @func 0x00990a90
int32_t sub_0990a90(const char* url, const void* wait, Unk_HttpDataFn fn, void* context)
{
    Unk_HttpStream stream;
    sub_0990870(&stream, url, wait, fn, context);
    int rc = stream.Transfer();
    sub_0990a50(&stream);
    return rc > 0 ? 0 : rc;
}

// @func 0x00990b20
int sub_0990b20(void* poll) { return sceHttpAbortWaitRequest(poll); }

// @func 0x00990b70
int sub_0990b70(Unk_HttpCache* p, const char* url, char* data, uint64_t capacity, bool cache, bool* hit)
{
    p->data = data;
    p->capacity = capacity;
    p->cache = cache;
    p->hit = hit;
    Unk_HttpParse(p, url);
    if (p->cache) sprintf(p->local, "%s%s", sub_0809680(&g_1647420), p->path);
    printf(" -------------------------------- %s\n", url);
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x00990ea0
int sub_0990ea0(Unk_HttpCache* p)
{
    p->data[p->used] = 0;
    if (p->port == 443) Unlock(&g_16e62b0);
    if (!p->cache) return 0;
    int rc = sceKernelUnlink(p->local);
    if (rc < 0) return rc;
    char temp[256];
    int fd = Unk_HttpOpenTemp(p->local, temp);
    if (fd < 0) return fd;
    int64_t n = sceKernelWrite(fd, p->data, p->used);
    sceKernelClose(fd);
    if (n < 0) {
        sceKernelUnlink(temp);
        return n;
    }
    rc = sceKernelRename(temp, p->local);
    if (rc < 0) {
        sceKernelUnlink(temp);
        return rc;
    }
    if (p->hit) *p->hit = false;
    return 0;
}

// @func 0x00991000
// [V 0x99103d] capacity is forwarded as a full 64-bit register.
int sub_0991000(const char* url, char* data, uint64_t capacity, bool cache, bool* hit)
{
    Unk_HttpCache get;
    sub_0990b70(&get, url, data, capacity, cache, hit);
    int rc = get.Transfer();
    sub_0990ea0(&get);
    return rc;
}

// @func 0x009910b0
int sub_09910b0(Unk_HttpTime* p, const char* url, int64_t* modified)
{
    p->modified = modified;
    Unk_HttpParse(p, url);
    printf(" -------------------------------- %s\n", url);
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x009912d0
int sub_09912d0(Unk_HttpTime* p)
{
    if (p->port == 443) Unlock(&g_16e62b0);
    return 0;
}

// @func 0x009912f0
int sub_09912f0(const char* url, int64_t* modified)
{
    Unk_HttpTime get;
    sub_09910b0(&get, url, modified);
    int rc = get.Transfer();
    sub_09912d0(&get);
    return rc;
}

// @func 0x009913a0
int sub_09913a0(Unk_HttpDownload* p, const char* path, const char* url,
                const char* key, bool* hit, int* progress)
{
    p->hit = hit;
    p->progress = progress;
    Unk_HttpParse(p, url);
    strcpy(p->local, path);
    printf(" -------------------------------- %s\n", url);
    sub_09ad820(p->state, key, strlen(key));
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x00991960
int sub_0991960(Unk_HttpDownload* p)
{
    if (p->port == 443) Unlock(&g_16e62b0);
    if (!p->fd) return 0;
    int rc = sceKernelClose(p->fd);
    if (rc < 0) {
        sceKernelUnlink(p->temp);
        return rc;
    }

    char digest[20];
    sub_09ad840(p->state, digest);
    if (memcmp(digest, p->digest, 20)) {
        sceKernelUnlink(p->temp);
        return -1;
    }
    rc = sceKernelRename(p->temp, p->local);
    if (rc < 0) {
        sceKernelUnlink(p->temp);
        return rc;
    }
    // Q14: element-wise stores in the image's order (times[1] first) [V 0x991a29].
    Unk_KernelTimeval times[2];
    times[1].tv_sec = p->modified;
    times[0].tv_sec = p->modified;
    times[1].tv_usec = 0;
    times[0].tv_usec = 0;
    rc = sceKernelUtimes(p->local, times);
    if (rc < 0) {
        sceKernelUnlink(p->local);
        return rc;
    }
    if (p->hit) *p->hit = false;
    if (p->progress) *p->progress = 100;
    return 0;
}

// [I] Keep the opaque return type in game-net.h. The image returns EAX
// from Transfer, ignoring cleanup status.
// @func 0x00991aa0
void* sub_0991aa0(const char* path, const char* url, const char* key, char* hit, void* progress)
{
    Unk_HttpDownload get;
    sub_09913a0(&get, path, url, key, (bool*)hit, (int*)progress);
    int rc = get.Transfer();
    sub_0991960(&get);
    return (void*)(uintptr_t)(uint32_t)rc;
}

// @func 0x00991b30
const char* sub_0991b30() { return ""; }

// @func 0x00991b40
bool sub_0991b40() { return true; }

// @func 0x00991b70
int sub_0991b70(Unk_HttpPost* p, const char* url, Unk_HttpUploadSource* source)
{
    p->source = source;
    Unk_HttpParse(p, url);
    printf(" -------------------------------- %s\n", url);
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x00991d30
int sub_0991d30(Unk_HttpPost* p)
{
    if (p->port == 443) Unlock(&g_16e62b0);
    return 0;
}

// @func 0x00991d50
int32_t sub_0991d50(Unk_HttpUploadSource* source, const char* url)
{
    Unk_HttpPost post;
    sub_0991b70(&post, url, source);
    int rc = post.Transfer();
    sub_0991d30(&post);
    return rc;
}

// @func 0x00991de0
int sub_0991de0(Unk_HttpDevice* p, const char* url, Unk_HttpDeviceSink* source)
{
    p->source = source;
    Unk_HttpParse(p, url);
    if (p->port == 443) Lock(&g_16e62b0, ~0u);
    return 0;
}

// @func 0x00991f80
int sub_0991f80(Unk_HttpDevice* p)
{
    if (p->port == 443) Unlock(&g_16e62b0);
    p->vf_60(0, 0);
    return 0;
}

// @func 0x00991fc0
int sub_0991fc0(Unk_HttpDeviceSink* source, const char* url)
{
    Unk_HttpDevice get;
    sub_0991de0(&get, url, source);
    int rc = get.Transfer();
    sub_0991f80(&get);
    return rc;
}

// [V] Stack reservations and last field accesses in the entry points.
static_assert(sizeof(Unk_HttpRequest) == 0x1010, "HTTP base");
static_assert(sizeof(Unk_HttpS3) == 0x1510, "S3 request");
static_assert(sizeof(Unk_HttpFilePut) == 0x2538, "file PUT");
static_assert(sizeof(Unk_HttpFileGet) == 0x1530, "file GET");
static_assert(sizeof(Unk_HttpStream) == 0x13d0, "stream");
static_assert(sizeof(Unk_HttpCache) == 0x13e0, "cache");
static_assert(sizeof(Unk_HttpDownload) == 0x55b8, "download");
static_assert(sizeof(Unk_HttpDelete) == 0x1528, "DELETE");
static_assert(sizeof(Unk_HttpPost) == 0x13c8, "POST");
static_assert(sizeof(Unk_HttpDevice) == 0x13d8, "device GET");
