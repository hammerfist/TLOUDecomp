// Reconstruction of TU 852 (0x839660..0x83a5fe, 9 functions).
// Original path (string in the image, used as __FILE__ by the assert below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/util/exception-handling-ps4.cpp
// InitExceptionHandler, called directly by main; o55-glib-4 added the small helpers
// 0x839660, 0x839690, 0x839740 and the report-text formatters 0x83a390, 0x83a480, 0x83a530.
// GPU submission diagnostics and coredump assembly by pending9.
#include "unk/exception-report-ps4.h"
#include <string.h>

#include <stdarg.h>
#include <stdio.h>

#include "unk/startup.h"
#include "unk/corelib-memory.h"   // sub_0c814f0, AllocatorHeap helpers
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/util/exception-handling-ps4.cpp";

// Text buffer filled by the coredump handler 0x8399f0 (file-local: only this TU touches it).
// Offsets [V 0x83a480, 0x83a530]; names [I].
struct Unk_ReportText
{
    char*    m_pBuf;       // +0x00
    uint32_t m_capacity;   // +0x08
    uint32_t m_length;     // +0x0c
    bool     m_separate;   // +0x10 entries after the first are preceded by ",\n"
};

// @func 0x00839660
// Allocation callback of the crash-report code (TU 993): prints the size, then allocates it
// with alignment 0x20 (tail call).
void* sub_0839660(uint32_t size)
{
    printf("ExceptionAlloc: %d\n", size);
    return sub_0c810b0(size, 0x20);
}

// @func 0x00839690
// When the build number is set (g_1524a70.field_c8 != -1) or g_164ab38 is set: runs the
// crash-report function 0x96e770 (all arguments 0) with a heap allocator over a fresh block of
// memory-map id 0x9b pushed as the current allocator.
void sub_0839690(void)
{
    if (g_1524a70.field_c8 == -1 && !g_164ab38)
        return;
    uint32_t size = (uint32_t)sub_0c7d010(0x9b);
    void* pMem = sub_0c814f0(size, 0x9b);
    AllocatorHeap heap;
    heap.sub_0c7ec20(pMem, size);
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");
    sub_096e770(NULL, NULL, 0, NULL);
    PopAllocator();
}

// @func 0x00839740
// Hook installed by GameSystemInitInternal (global 0x1700570): forwards its two arguments to
// 0x96de80 with the remaining eight 0.  The tail caller 0x57390 also passes a third (bool)
// argument in edx, which is not read [V]; return type [I].
void sub_0839740(void* a0, uint32_t a1)
{
    sub_096de80(a0, a1, NULL, NULL, NULL, NULL, 0, NULL, 0, 0);
}

// @func 0x0083a390
// Formats into an 8-byte buffer.  Caller 0x8399f0.  Return type [I].
int sub_083a390(char* pBuf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    return vsnprintf(pBuf, 8, fmt, args);
}

// @func 0x0083a430
// Name evidence: the function-name argument of the assert is the string
// 'InitExceptionHandler'.  The local name 'retval' is from the assert text.
// Registers sub_08399f0 (2461 bytes) as the system coredump
// handler with a 0x200000-byte handler stack.
void InitExceptionHandler(void)
{
    int retval = sceCoredumpRegisterCoredumpHandler(&sub_08399f0, 0x200000, 0);
    if (!(retval == 0)) {   // SCE_OK == 0
        RECON_ASSERT_FAIL("retval == SCE_OK", kThisFile, "InitExceptionHandler", "", 0x217);
    }
}

// @func 0x0083a480
// Appends formatted text at m_length (bounded by m_capacity).  Caller 0x8399f0.
void sub_083a480(Unk_ReportText* pText, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    pText->m_length += vsnprintf(pText->m_pBuf + pText->m_length,
                                 pText->m_capacity - pText->m_length, fmt, args);
}

// @func 0x0083a530
// Appends ",\n" first when m_separate is set, then the formatted text.  Caller 0x8399f0.
void sub_083a530(Unk_ReportText* pText, const char* fmt, ...)
{
    if (pText->m_separate)
        pText->m_length += snprintf(pText->m_pBuf + pText->m_length,
                                    pText->m_capacity - pText->m_length, ",\n");
    va_list args;
    va_start(args, fmt);
    pText->m_length += vsnprintf(pText->m_pBuf + pText->m_length,
                                 pText->m_capacity - pText->m_length, fmt, args);
}

namespace {
struct Submit852 {
    U64 pad00;
    const uint32_t* dcb;
    const uint32_t* ccb;
    U32 dcbBytes, ccbBytes;
    const volatile I64* completion;
    U64 started;
    const char* name;
    U8 pad38[0x18];
};
static_assert(sizeof(Submit852) == 0x50, "GPU submit stride");

struct Frame852 {
    I64 number;
    U8 pad08[0xc0 - 8];
    U64 gameStart;
    U8 padC8[0x8e8 - 0xc8];
    U64 threshold;
    U8 pad8f0[0x9d8 - 0x8f0];
    U64 completed;
    U8 pad9e0[0x10];
    Submit852* submissions;
    I64 count;
};
static_assert(offsetof(Frame852, submissions) == 0x9f0, "frame parameter offset");
}

// @func 0x00839780
// Look back at most four frames, then locate the first incomplete submission.
const char* sub_0839780(U32 channel)
{
    I64 last = sub_09b2000();
    if (last < 0) return nullptr;
    I64 number = last > 4 ? last - 4 : 0;
    while (((Frame852*)sub_09b1e60(number))->completed) {
        if (number == last) return nullptr;
        ++number;
    }
    auto frame = (Frame852*)sub_09b1e60(number);
    I64 count = frame->count;
    sub_0c84c70(channel, "Frame '%lld' did never complete. GameStart: %llu\n",
                (long long)frame->number, (unsigned long long)frame->gameStart);
    sub_0c84c70(channel, "Submit Details: Frame '%lld', GameFrameStartTick: %llu\n",
                (long long)frame->number, (unsigned long long)frame->gameStart);
    for (I64 i = 0; i < count; ++i) {
        auto& submit = frame->submissions[i];
        sub_0c84c70(channel, "dcb %012llX:%06X, ccb %012llX:%06X, %s\n",
                    (unsigned long long)submit.dcb, submit.dcbBytes / 4,
                    (unsigned long long)submit.ccb, submit.ccbBytes / 4, submit.name);
    }
    sub_0c84c70(channel, "\n");
    if (count <= 0) return nullptr;
    I64 expected = frame->number;
    for (I64 i = 0; i < count; ++i) {
        auto& submit = frame->submissions[i];
        I64 marker = *submit.completion;
        if (submit.started >= frame->threshold && marker != expected) {
            const char* name = submit.name;
            sub_0c84c70(channel, "Context '%s' did never complete. Below is the PM4 packets.\n", name);
            sub_0b4f020(submit.dcb, submit.dcbBytes);
            return name;
        }
        sub_0c84c70(channel, "Context '%s' Completed - Started: %llu, CompleteMarker: %lld.\n",
                    submit.name, (unsigned long long)submit.started, (long long)marker);
    }
    sub_0c84c70(channel, "We couldn't easily identify the crashing context. Let's dig deeper.\n");
    for (I64 i = 0; i < count; ++i) {
        auto& submit = frame->submissions[i];
        sub_0c84c70(channel, "Submit '%s' [dcb %12llX:%06X][ccb %012llX:%06X].\n",
                    submit.name, (unsigned long long)submit.dcb, submit.dcbBytes / 4,
                    (unsigned long long)submit.ccb, submit.ccbBytes / 4);
    }
    return nullptr;
}

namespace {
struct ReportRing852 {
    alignas(8) U8 storage[0x28];
    ReportRing852(const char* label, U8* buffer, U32 size)
    {
        openRing852(storage, label, buffer, size);
        sub_0c84490(6, (Unk_MsgChannelObj*)storage);
        sub_0c84490(1, (Unk_MsgChannelObj*)storage);
    }
    ~ReportRing852() { closeRing852(storage); }
};

// The report drops line breaks and tabs, escapes quotes and maps '\' to '/'.
void escape852(char* dst, const char* text)
{
    size_t n = 0;
    if (text) while (*text && n < 0x800) {
        char c = *text++;
        if (c == '\t' || c == '\r' || c == '\n') continue;
        if (c == '"') {
            if (n + 2 > 0x7ff) break;
            dst[n++] = '\\';
        }
        if (c == '\\') {
            if (n + 1 > 0x7ff) break;
            c = '/';
        }
        dst[n++] = c;
    }
    dst[n] = 0;
}
}

// @func 0x008399f0 sym=_Z11sub_08399f0Pv
// Handler stack is 2 MiB. The same scratch buffer backs each successive ring.
int sub_08399f0(void*)
{
    crashFlags852[0x15] = crashFlags852[0x16] = 1;
    sub_0be85b0();
    sub_0c6c6d0();
    U8 scratch[0x80000];
    char trace[0x80000], report[0x80000];
    const char* context;
    {
        ReportRing852 ring("DummyGPUTrace", scratch, 0x20000);
        context = sub_0839780(6);
    }

    Unk_ReportText text = {(char*)scratch, 0x2000, 0, false};
    sub_083a480(&text, "{\n");
    auto field = [&](const char* key, const char* value) {
        sub_083a530(&text, "\t\"%s\" : \"%s\"", key, value ? value : "");
        text.m_separate = true;
    };
    auto number = [&](const char* key, I32 value) {
        sub_083a530(&text, "\t\"%s\" : \"%d\"", key, value);
        text.m_separate = true;
    };
    if (g_1524a70.field_c8 > 0) {
        char stamp[64];
        sub_0007af0(stamp, "%s at %s", "Sep 30 2020", "12:26:54");
        field("built", stamp);
    } else {
        field("built", "by a programmer");
    }
    number("changelist", g_1524a70.field_c8);
    field("username", g_1b76710[0] ? g_1b76710 : "");
    const char* game;
    memcpy(&game, (const U8*)&g_1524a70 + 0xd0, sizeof(game));
    field("gamename", game);
    field("build-config", "final");
    char escaped[0x801];
    escape852(escaped, g_164b748);
    field("assert-msg", escaped);
    escape852(escaped, g_164b740);
    field("assert-expr", escaped);
    escape852(escaped, g_164b758);
    field("assert-file", escaped);
    number("assert-line", g_164b758 ? g_164b760 : 0);
    field("assert-func", g_164b750);
    field("gfx-context", context);

    sub_083a530(&text, "\t\"%s\" : {\n", "active-jobs");
    text.m_separate = false;
    if (auto jobs = sub_0c6b4a0()) {
        Unk_JobDesc descriptors[6];
        for (U64 i = 0; i < jobs->field_0000.field_30; ++i) {
            const char* name = "Thread Idle";
            if (sub_0c6b310(i, descriptors + i)) {
                auto record = sub_0c695a0(descriptors[i].field_00);
                name = record ? record->field_00 : "<<<BARRIER>>>";
            }
            char index[8];
            sub_083a390(index, "%d", (int)i);
            field(index, name);
        }
    }
    sub_083a480(&text, "\n\t}");
    text.m_separate = true;
    sub_083a530(&text, "\t\"%s\" : [\n", "active-tasks");
    text.m_separate = false;
    auto manager = &g_164a780_obj;
    for (auto node = sub_0834370(manager); node; node = sub_0835930(manager, node)) {
        const char* task;
        memcpy(&task, node, sizeof(task));
        sub_083a530(&text, "\"%s\"", task);
        text.m_separate = true;
    }
    sub_083a480(&text, "\n\t]");
    text.m_separate = true;
    sub_083a480(&text, "\n}\n");

    U32 used = 0;
    auto append = [&](const char* label, const void* src, U32 length) {
        used += snprintf(report + used, sizeof(report) - used, "=== %s === %d ===\n", label, (int)length);
        memcpy(report + used, src, length);
        used += length;
    };
    append("json", scratch, text.m_length);
    auto capture = [&](const char* name, const char* label, U32 capacity, void (*emit)(U32)) {
        ReportRing852 ring(name, scratch, capacity);
        emit(6);
        U32 bytes = readRing852(ring.storage, trace, capacity, false, 0);
        if (bytes) append(label, trace, bytes);
    };
    capture("CoredumpJobTrace", "job-trace", 0x25800, [](U32 channel) { sub_0c6c750(1000, channel); });
    capture("LevelHeap", "level-heap", 0x20000, sub_0a4ed60);
    capture("GPUTrace", "gpu-trace", 0x20000, [](U32 channel) { sub_0839780(channel); });
    sceCoredumpWriteUserData(report, used);
    return 0;
}
