// TU 993, 0x96dcb0 to 0x96ec74, 5 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-993.h"
// Exception reports, task and worker lists, state script diagnostics and formatted mail.
// The existing declarations in startup.h use void* for several inferred arguments.
namespace {
struct ReportText {
    char* buf;
    U32 capacity;
    U32 used;

    U32 room() const { return used < capacity ? capacity - used : 0; }
    char* next() const { return buf + (used < capacity ? used : capacity); }
    void append(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        int n = vsnprintf(next(), room(), fmt, args);
        va_end(args);
        used += n;
    }
    void escape(const char* src)
    {
        for (; *src && room() > 1; ++src) {
            const char* entity = nullptr;
            switch (*src) {
            case '<': entity = "&lt;"; break;
            case '>': entity = "&gt;"; break;
            case '"': entity = "&quot;"; break;
            case '\'': entity = "&#39;"; break;
            case '&': entity = "&amp;"; break;
            }
            if (!entity) buf[used++] = *src;
            else if (strlen(entity) < room()) {
                strcpy(next(), entity);
                used += strlen(entity);
            }
        }
        if (room()) buf[used] = 0;
    }
};

template<class T> T& at(void* p, int off) { return *(T*)((U8*)p + off); }
void describeAssert(char* buf)
{
    sub_083a6f0(buf, 2047, g_164b740, g_164b748, g_164b750, g_164b758, g_164b760, "");
}
}

// @func 0x0096dcb0
void sub_096dcb0()
{
    char text[2048];
    if (g_164b740) describeAssert(text);
}

// @func 0x0096dd20
bool sub_096dd20()
{
    return true;
}

// @func 0x0096dd30
int sub_096dd30(char* buffer, U32 size, bool heading)
{
    ReportText out = {buffer, size, 0};
    for (auto* task = sub_0834370(&g_164a780_obj); task; task = sub_0835930(&g_164a780_obj, task)) {
        if (heading) {
            out.append("\nActive Tasks:\n");
            heading = false;
        }
        // This build supplies the empty string for every task.
        out.append("  %s\n", "");
    }
    out.append("\n");
    return out.used;
}
static void appendWorkers(ReportText& out)
{
    out.append("\nJob Worker Threads:\n");
    auto* jobs = sub_0c6b4a0();
    U64 current = sub_0c69540();
    Unk_JobDesc descriptors[32];
    for (U64 i = 0; i < jobs->field_0000.field_30; ++i) {
        const char* name = "Thread Idle";
        if (sub_0c6b310(i, &descriptors[i])) {
            auto* entry = sub_0c695a0(descriptors[i].field_00);
            name = entry ? entry->field_00 : "<<<BARRIER>>>";
        }
        out.append("  %d] %s%s\n", (int)i, name, i == current ? " <-- This job crashed!" : "");
    }
    out.append("\n");
}
static void appendStack(ReportText& out, Unk_ReportFrame* frames, U32 count, const char* reason)
{
    if (!frames || !count) return;
    if (reason) out.append("Exception: %s\n\n", reason);
    for (U32 i = 0; i < count; ++i) {
        out.append("0x%016llX", (unsigned long long)frames[i].address);
        if (frames[i].symbol[0]) out.append(": %s + 0x%X", frames[i].symbol, frames[i].offset);
        out.append("\n");
    }
    out.append("\n");
    if (g_1524a70.field_c8 == -1) return;
    auto* game = (char*)g_1524a70.field_00;
    const char* project = at<char*>(game, 0x110);
    out.append("orbis-bin z:/%s/build/%s/publish1/bin-%d/%s.elf -gnu -a2l ",
               project, game + 0x1558, g_1524a70.field_c8, project);
    for (U32 i = 0; i < count; ++i)
        out.append("%s0x%x", i ? "," : "", (U32)frames[i].address);
    out.append("\n\n");
    out.append("DISCLAIMER: Because of issues reading the map file, this call stack is frequently wrong.\n"
               "Running the orbis-bin -gnu -a2l command above will give the correct callstack.\n\n");
}

// @func 0x0096de80
int sub_096de80(void* buffer, U32 size, void* frames, void* frameCount, void* reason, void* imageId,
                U32 result, void* dump, U32 html, U32)
{
    ReportText output = {(char*)buffer, size, 0};
    if (size) output.buf[0] = 0;
    ReportText text = output;
    if ((U8)html) {
        if (imageId)
            output.append("<CENTER><IMG src=\"cid:%s\" height=\"360\" width=\"640\" /></CENTER><BR>\n", (char*)imageId);
        output.append("<PRE><CODE>\n");
        text = {(char*)sub_0839660(0x20000), 0x20000, 0};
        text.buf[0] = 0;
        if (!imageId || result)
            text.append("Unable to capture screenshot.\n%s.\n\n",
                        result < 10 ? g_14e94a0[result] : "Unknown Capture Screenshot Error");
    }
    if (g_164b740) {
        char message[2048];
        describeAssert(message);
        printf("%s", message);
        text.append("%s\n", message);
    }
    text.append("Changelist %d\n", g_1524a70.field_c8);
    bool published = g_1524a70.field_c8 > 0;
    text.append("Built: %s @ %s\n\n", published ? g_108e124 : "---", published ? g_1512fd8 : "---");
    auto* game = (char*)g_1524a70.field_00;
    text.append("%s", at<char*>(game, 0x2e60));
    for (U32 i = 1; i < at<U32>(game, 0x2e68); ++i)
        text.append(" %s", at<char**>(game, 0x2e70)[i]);
    text.append("\n\n");
    text.append("%s\n\n", game + 0x918);
    if (dump) text.append("MINIDUMP CAPTURED: %s\n\n", (char*)dump);
    appendStack(text, (Unk_ReportFrame*)frames, (U32)(uintptr_t)frameCount, (char*)reason);
    appendWorkers(text);
    text.used += sub_096dd30(text.next(), text.room(), true);
    auto* group = sub_0762560(sub_0761c10(), -1);
    auto* instance = sub_07624b0(sub_0761c10(), -1);
    if (group || instance) {
        text.append("\nRunning State Script:\n");
        text.used += sub_0762be0(sub_0761c10(), text.next(), text.room());
    }
    if (!(U8)html) return text.used;
    output.escape(text.buf);
    output.append("</CODE></PRE>\n\n");
    return output.used;
}
static int attachment(const char* bytes, U32 size, const char* name)
{
    if (!size) return 0;
    const U8* data = (const U8*)bytes;
    sub_09ae9b0(data, size, name, 0, nullptr);
    Unk_0c01480 encoder;
    sub_0c01480(&encoder);
    sub_0c014e0(&encoder, data, size);
    sub_0c015e0(&encoder);
    return sub_0c01780(&encoder, data, size);
}
static U32 stripColors(char* text, U32 size)
{
    U32 i = 0;
    while (i < size) {
        if (text[i] != 27) {
            ++i;
            continue;
        }
        U32 end = i + 1;
        while (end < size && text[end] != 'm') ++end;
        if (end == size) return i;
        ++end;
        memmove(text + i, text + end, size - end);
        size -= end - i;
    }
    return size;
}

// @func 0x0096e770
void sub_096e770(void* exception, void* stack, U32 count, void* dump)
{
    if (g_1524a70.field_c8 == -1 && !g_164ab38) return;
    sub_0c84610(6);
    sub_0c84a70("CaptureScreenshot() failed.\n");
    const U32 capacity = 0x80000;
    char* buf = (char*)sub_0839660(capacity);
    char recipient[128], subject[1024];
    snprintf(recipient, sizeof(recipient), "%s", g_114c413);
    auto* frames = (Unk_ReportFrame*)stack;
    const char* summary = (const char*)exception;
    if (g_164b748 && *g_164b748) summary = g_164b748;
    else if (g_164b740 && *g_164b740) summary = g_164b740;
    else if (count && frames[0].symbol[0]) summary = frames[0].symbol;
    snprintf(subject, sizeof(subject), "[%s-ps4 - final_build] [CRASH]%s%s",
             at<char*>(g_1524a70.field_00, 0x110), summary ? " " : "", summary ? summary : "");
    if (char* newline = strchr(subject, '\n')) *newline = 0;
    sub_09ade50(recipient, subject, 0, 0);
    U32 size = sub_0c84410(buf, capacity);
    if (size) sub_09ae9b0((U8*)buf, stripColors(buf, size), "tty.txt", 0, nullptr);
    sub_0c84470();
    sub_0a4ed60(1);
    int encoded = attachment(buf, sub_0c84410(buf, capacity), "level-heap.txt");
    sub_0c84470();
    if (g_1769bb0.field_1c0) {
        sub_0a72cb0(g_1769bb0.field_1c0, sub_0c845c0(1), 0, 0);
        encoded += attachment(buf, sub_0c84410(buf, capacity), "processes.txt");
        sub_0c84470();
    }
    sub_0c6c750(512, 1);
    encoded += attachment(buf, sub_0c84410(buf, capacity), "job-trace.txt");
    sub_0c84470();
    if (Process* p = sub_0866f30(GetContextProcess())) {
        if (void* log = at<void*>(p, 0x658)) {
            using Read = U32(*)(void*, char*, U32, bool, bool);
            size = ((Read)(*(void***)log)[0x70/8])(log, buf, capacity, true, false);
            if (size) {
                char name[256];
                sub_006dc00(name, "%s-log.txt", ((const char*(*)(Process*))(*(void***)p)[6])(p));
                encoded += attachment(buf, size, name);
            }
        }
    }
    if (sub_0917800()) encoded += attachment(buf, sub_0918580(buf, capacity), "havok-alloc.txt");
    sub_0c84470();
    size = sub_096de80(buf, capacity, stack, (void*)(uintptr_t)count, exception, nullptr, 9, dump, 1, 0);
    if (size < capacity)
        size += snprintf(buf + size, capacity - size,
                         "<code><pre>HUFFMAN ENCODED SIZE (attachments, excluding tty): %d</pre></code>\n", encoded);
    sub_09ae6e0(buf, size < capacity ? size : capacity - 1, 1);
    sub_09af050();
}
