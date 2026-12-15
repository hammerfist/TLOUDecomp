// TU 1379 (0xbe41d0..0xbe5cd6).  No source path string; placed by link order just
// before ndlib/text/parser.cpp (tu_modules.csv: ndlib/text, low).
//
// Content: the text database ("TextDb", from the message 'Out of memory reading
// TextDb'): four databases (networking, subtitles-temp, subtitles, common), each a
// sorted {string id, bit offset} table over strings re-encoded at load time by the
// TU 1402 coder; a shared 32-slot cache of decoded strings; and the formatting
// helpers that substitute "[TEXT]", "[A]", "[TIME]", "[CLOCK]" ... tags.
// Every function name is a placeholder; roles are INFERRED from behaviour.

#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/corelib-memory.h"   // HeapArena (unk/memory.h), sub_0c7cfe0, sub_0c7e290
#include "unk/startup.h"          // g_1524a70, sub_0c84610/sub_0c84a70, sub_0c812c0
#include "unk/text.h"
#include "unk/ndlib-io.h"         // Unk_FileStat
#include "../shared/corelib/corelib-pilot-externs.h"   // sub_0c81050 / sub_0c81070 / sub_0c810b0

// @func 0x00be41d0 sym=_ZL11sub_0be41d0PcmPKcz
// @func 0x00be4290 sym=_ZL11sub_0be4290PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0be41d0, sub_0be4290)

// ---------------------------------------------------------------------------
// External declarations used only here.
// ---------------------------------------------------------------------------
void *sub_0c81270(uint64_t size, const Unk_AllocContext *context, uint32_t align); // memory-new-malloc-ps4.cpp

// ndlib/io/file-system-fios2.cpp (TU 1171).  The first argument is the file
// system object kept at TextDb +0x48 (INFERRED: member functions; sub_0a489b0 and
// sub_0a48010 never read it).  Roles INFERRED from use; signatures from `tlou.py abi`.
int  sub_0a489b0(void *fs, const char *path, int32_t *pHandle, int a3, bool a4);  // open, > 0 = error
void sub_0a48ab0(void *fs, int32_t handle);                                      // close
// fstat: fills a whole 0x50-byte Unk_FileStat (stores up to +0x48), the size at +0x00.
void sub_0a48b00(void *fs, int32_t handle, Unk_FileStat *pStat);                // stat
void sub_0a48c00(void *fs, int32_t handle, void *buf, int64_t size, int64_t a4, int64_t a5, int a6); // read
bool sub_0a48010(void *fs, const char *path);                                    // exists

// TU 1402: string coder (role INFERRED: statistics -> code table -> bit writer).
struct Unk_BitWriter_c01910
{
    uint8_t *field_00;   // output
    uint32_t field_08;   // byte position   [V: bit position = field_08 * 8 + field_0c]
    uint32_t field_0c;   // bit position in the byte
};
void     sub_0c01480(void *coder);                                          // init
void     sub_0c014e0(void *coder, const char *str, uint32_t len);           // count symbols
void     sub_0c015e0(void *coder);                                          // build codes
int32_t  sub_0c01780(void *coder, const char *strings, int32_t size);       // encoded byte size
void     sub_0c01910(Unk_BitWriter_c01910 *w, void *out);
void     sub_0c01920(void *coder, const char *str, uint32_t len, Unk_BitWriter_c01910 *w);
void     sub_0c01a00(void *coder, Unk_BitWriter_c01910 *w);                 // flush
void     sub_0c023a0(void *coder, void *decodeTable);                       // export 0x408-byte table
int32_t  sub_0c023f0(char *out, const uint8_t *bits, uint32_t bitPos, uint32_t bitLen,
                     const void *decodeTable);                              // decode, returns length


// View of the parts of g_1524a70 read here (startup.h only declares +0x18 on):
// +0x00 points at a block of debug/option bytes, +0x10 at another.
struct Unk_1524a70_TextView
{
    uint8_t *field_00;   // bytes +0x2e3d (alt dir), +0x2e7d (skip conditional dbs), +0x2f74 (blank text)
    void    *field_08;
    uint8_t *field_10;   // bytes +0x30 (no alt dir), +0x32 (allow loading flag-1 dbs)
};
#define TEXT_GLOBALS (reinterpret_cast<Unk_1524a70_TextView *>(&g_1524a70))


// Placement new for the arena globals (no <new> in this freestanding build).
inline void *operator new(size_t, void *p) noexcept { return p; }

static const char kUnknownString[] = "UNKNOWN STRING!!!";

// INFERRED: an NDI-style delete macro (record location, set the free context,
// then the global operator delete / delete[]).
static inline void DeleteArrayInContext(void *p, uint32_t contextId)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = contextId;
    sub_0c7e290(&ctx);
    if (p)
        sub_0c81070(p);
}
static inline void DeleteInContext(void *p, uint32_t contextId)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = contextId;
    sub_0c7e290(&ctx);
    if (p)
        sub_0c81050(p);
}

// The alternative text directory is used for flag-1 databases when the option
// byte is set and the other one is clear.
static inline const char *TextDir(const Unk_TextDb *db)
{
    if ((db->m_flags & 1) && !TEXT_GLOBALS->field_10[0x30] && TEXT_GLOBALS->field_00[0x2e3d])
        return (const char *)db->field_40 + 0x518;
    return (const char *)db->field_40 + 0xd18;
}

// ---------------------------------------------------------------------------

// @func 0x00be43b0 sym=_ZN10Unk_TextDbC2EPKcPS_j
// Constructor; also inlined into the static initialiser.  +0x10, +0x30 and +0x60
// are not written.
Unk_TextDb::Unk_TextDb(const char *name, Unk_TextDb *fallback, uint32_t flags)
{
    m_count     = 0;
    m_pBits     = 0;
    m_name      = name;
    field_28    = -1;
    field_2c    = -1;
    field_38    = 0;
    field_40    = 0;
    field_48    = 0;
    m_pFallback = fallback;
    m_flags     = flags & ~8u;
}

// @func 0x00be43f0
// Gives the arena a new heap block of `size` bytes (operator new[] with
// alignment 1), or clears it when size is 0.
void sub_0be43f0(HeapArena *arena, size_t size)
{
    if (size) {
        void *mem = sub_0c810b0(size, 1);
        arena->sub_0c7c200(mem, (uint32_t)size);
    } else {
        arena->sub_0c7c0f0();
    }
}

// @func 0x00be4430
// Frees the arena's block.  The test reads the 62-bit size field (bits 2..33 as
// a u32: `shr rax, 2; test eax, eax`).
void sub_0be4430(HeapArena *arena)
{
    if ((uint32_t)arena->field_18_size) {
        if (arena->field_10)
            sub_0c81070(arena->field_10);
        arena->sub_0c7c0f0();
    }
}

extern uint32_t g_1a895ec, g_1a895f0, g_1a895f4, g_1a895f8, g_1a895fc;

// @func 0x00be4470
// Sets the five string ids used by the time formatter sub_0be54e0
// (hour, hours, minute, minutes, "now"-style zero text: roles INFERRED from use).
void sub_0be4470(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    g_1a895ec = a;
    g_1a895f0 = b;
    g_1a895f4 = c;
    g_1a895f8 = d;
    g_1a895fc = e;
}

// @func 0x00be44a0
void sub_0be44a0(Unk_TextDb *db, void *fs, uint8_t *config, HeapArena *arena)
{
    db->field_48 = fs;
    db->field_40 = config;
    db->m_pArena = arena;
}

Unk_TextCache g_1a894c8;

// @func 0x00be44b0
// Resets the database's arena and takes the 0x1000-byte string cache from it.
// HeapArena::Allocate receives (size, align, "", 0, "") in the image (the
// declaration's defaults).
void sub_0be44b0(Unk_TextDb *db)
{
    db->m_pArena->sub_0c7c170();
    char *buf = (char *)db->m_pArena->Allocate(0x1000, 1);
    g_1a894c8.m_used     = 0;
    g_1a894c8.m_next     = 0;
    g_1a894c8.m_pBuffer  = buf;
    g_1a894c8.m_size     = 0x1000;
    g_1a894c8.m_flagMask = 0;
    for (int i = 0; i < 32; ++i)
        g_1a894c8.m_slots[i].m_sid = 0;
}

// @func 0x00be4630
// Builds "<dir>/build/<config+0x1558>/text1/<language field_08>.<name>"
// (language table g_1a89630, languagemanager.cpp).
void sub_0be4630(Unk_TextDb *db, uint32_t lang, char *buf, int size)
{
    const char *dir = TextDir(db);
    snprintf(buf, size, "%s/build/%s/text1/%i.%s", dir, (const char *)db->field_40 + 0x1558,
             g_1a89630.m_languages[lang].field_08, db->m_name);
    buf[size - 1] = 0;
}

// @func 0x00be46c0
// Loads the database for language field_30.  Reads the whole file into context
// 0x1d memory, re-encodes all strings with the TU 1402 coder into the arena and
// records the bit position of every string.  Returns true on every path.
bool sub_0be46c0(Unk_TextDb *db)
{
    if ((db->m_flags & 2) || ((db->m_flags & 4) && TEXT_GLOBALS->field_00[0x2e7d])) {
        db->field_28 = db->field_30;
        return true;
    }

    HeapArena *arena = db->m_pArena;
    if (!arena)
        return true;
    // Inlined HeapArena::GetFreeSize (heaparena.h).
    RECON_ASSERT(arena->field_08 >= arena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                 ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
    if ((uint32_t)(arena->field_08 - arena->m_pTop) == 0)
        return true;

    char path[0x100];
    sub_0be4630(db, db->field_30, path, sizeof(path));   // INFERRED: inlined here

    int32_t handle;
    if (sub_0a489b0(db->field_48, path, &handle, 0, false) > 0)
        return true;

    // The whole stat record is on the stack (rbp-0x188 .. -0x138 in the original); the size is
    // its first qword.
    Unk_FileStat stat;
    sub_0a48b00(db->field_48, handle, &stat);
    const int64_t fileSize = stat.field_00;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x1d;
    uint8_t *data = (uint8_t *)sub_0c812c0(fileSize, &ctx, 0x10);
    sub_0a48c00(db->field_48, handle, data, (int32_t)fileSize, 0, 0, 0);
    sub_0a48ab0(db->field_48, handle);

    db->field_28 = db->field_30;
    db->m_flags |= 8;

    uint32_t count = *(uint32_t *)data;
    const Unk_TextDbEntry *src = (const Unk_TextDbEntry *)(data + 4);
    int32_t stringsSize = (int32_t)fileSize - 4 - (int32_t)(count * 8);
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x1d;
    void *coder = sub_0c81270(0x2030, &ctx2, 4);
    sub_0c01480(coder);
    const char *strings = (const char *)(data + count * 8 + 4);
    for (uint32_t i = 0; i < count; ++i) {
        const char *s = strings + src[i].m_bitPos;
        sub_0c014e0(coder, s, (uint32_t)strlen(s));
    }
    sub_0c015e0(coder);
    int32_t encodedSize = sub_0c01780(coder, strings, stringsSize);

    Unk_TextDbEntry *entries = (Unk_TextDbEntry *)arena->Allocate(count * 8 + 8, 4);
    void *decodeTable        = arena->Allocate(0x408, 4);
    uint8_t *bits            = (uint8_t *)arena->Allocate(encodedSize, 1);
    if (!decodeTable || !entries || !bits) {
        sub_0c84610(6);
        sub_0c84a70("Out of memory reading TextDb\n");
        DeleteArrayInContext(data, 0x1d);
        DeleteInContext(coder, 0x1d);
        return true;
    }

    Unk_BitWriter_c01910 w;
    sub_0c01910(&w, bits);
    uint32_t pos = w.field_08 * 8 + w.field_0c;
    for (uint32_t i = 0; i < count; ++i) {
        const char *s = strings + src[i].m_bitPos;
        sub_0c01920(coder, s, (uint32_t)strlen(s), &w);
        entries[i].m_sid    = src[i].m_sid;
        entries[i].m_bitPos = pos;
        pos = w.field_08 * 8 + w.field_0c;
        entries[i + 1].m_bitPos = pos;
    }
    sub_0c01a00(coder, &w);
    sub_0c023a0(coder, decodeTable);

    db->m_count    = (int32_t)count;
    db->m_pEntries = entries;
    db->m_pBits    = bits;
    db->field_60   = decodeTable;
    DeleteArrayInContext(data, 0x1d);
    DeleteInContext(coder, 0x1d);
    return true;
}

// @func 0x00be4c00
// Loads language `lang`.  False when the database has no config, or for flag-1
// databases unless the option byte +0x32 is set.
bool sub_0be4c00(Unk_TextDb *db, int32_t lang)
{
    if ((db->m_flags & 1) && !TEXT_GLOBALS->field_10[0x32])
        return false;
    if (!db->field_40)
        return false;
    db->field_2c = lang;
    db->field_28 = -1;
    db->field_30 = lang;
    sub_0be46c0(db);
    return true;
}

// @func 0x00be4c40
// Same as sub_0be4c00 for the language that is currently loaded.
bool sub_0be4c40(Unk_TextDb *db)
{
    int32_t lang = db->field_28;
    if ((db->m_flags & 1) && !TEXT_GLOBALS->field_10[0x32])
        return false;
    if (!db->field_40)
        return false;
    db->field_2c = lang;
    db->field_28 = -1;
    db->field_30 = lang;
    sub_0be46c0(db);
    return true;
}

// @func 0x00be4c90
// Waits until field_38 is clear, then marks the database unloaded.
void sub_0be4c90(Unk_TextDb *db)
{
    while (db->field_38)
        sub_0c823f0(1);
    db->field_28 = -1;
    db->m_flags &= ~8u;
}

// @func 0x00be4cd0
// Whether the file for `lang` exists.  No callers.
bool sub_0be4cd0(Unk_TextDb *db, uint32_t lang)
{
    char path[0x100];
    sub_0be4630(db, lang, path, sizeof(path));
    return sub_0a48010(db->field_48, path);
}

bool g_1a895e8;   // set by the lookup: string came from subtitles-temp

// @func 0x00be4ed0
// Copies `str` into the ring buffer (resetting the whole cache when it does not
// fit) and records it in the next of the 32 slots.
const char *sub_0be4ed0(Unk_TextCache *cache, uint32_t sid, const char *str, bool flag)
{
    if (!str) {
        sub_0c84610(6);
        sub_0c84a70("Attempted to add NULL string  for %s to text cache!\n", "");
        return 0;
    }
    int len  = (int)strlen(str);
    int used = cache->m_used;
    if (used + len >= cache->m_size) {
        used = 0;
        cache->m_flagMask = 0;
        for (int i = 0; i < 32; ++i)
            cache->m_slots[i].m_sid = 0;
        cache->m_next = 0;
    }
    strcpy(cache->m_pBuffer + used, str);
    cache->m_slots[cache->m_next].m_sid    = sid;
    int idx = cache->m_next;
    cache->m_slots[idx].m_bitPos = (uint32_t)used;
    cache->m_flagMask = (cache->m_flagMask & ~(1u << idx)) | (flag ? (1u << idx) : 0u);
    cache->m_next = (idx + 1) % 32;
    cache->m_used = len + used + 1;
    return cache->m_pBuffer + used;
}

// @func 0x00be4d80
// Looks a string id up: the cache first, then the fallback database, then a
// binary search of this database (decoding into a 4 KB buffer and caching it).
// Returns "" when the blank-text option byte is set, NULL when not found.
const char *sub_0be4d80(Unk_TextDb *db, uint32_t sid)
{
    if (TEXT_GLOBALS->field_00[0x2f74])
        return "";

    if (sid) {
        for (int i = 0; i < 32; ++i) {
            if (g_1a894c8.m_slots[i].m_sid == sid) {
                const char *p = g_1a894c8.m_pBuffer + g_1a894c8.m_slots[i].m_bitPos;
                if (p) {
                    g_1a895e8 = (g_1a894c8.m_flagMask & (1u << i)) != 0;
                    return p;
                }
                break;
            }
        }
    }

    if (db->m_pFallback) {
        const char *p = sub_0be4d80(db->m_pFallback, sid);
        if (p)
            return p;
    }

    if (!(db->m_flags & 8))
        return 0;

    int lo = 0, hi = db->m_count - 1;
    const Unk_TextDbEntry *e = db->m_pEntries;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (e[mid].m_sid < sid) {
            lo = mid + 1;
        } else if (e[mid].m_sid > sid) {
            hi = mid - 1;
        } else {
            g_1a895e8 = (db == &g_1a89390);
            char buf[0x1000];
            int n = sub_0c023f0(buf, db->m_pBits, e[mid].m_bitPos,
                                e[mid + 1].m_bitPos - e[mid].m_bitPos, db->field_60);
            buf[n] = 0;
            return sub_0be4ed0(&g_1a894c8, sid, buf, g_1a895e8);
        }
    }
    return 0;
}

// @func 0x00be50f0
const char *sub_0be50f0(Unk_TextDb *db, uint32_t sid)
{
    const char *p = sub_0be4d80(db, sid);
    return p ? p : kUnknownString;
}

// @func 0x00be5110
// True when the string is missing or came from the subtitles-temp database.
bool sub_0be5110(Unk_TextDb *db, uint32_t sid)
{
    g_1a895e8 = false;
    const char *p = sub_0be4d80(db, sid);
    bool flagged = g_1a895e8;
    g_1a895e8 = false;
    return !p || flagged;
}

// @func 0x00be5140
// Replaces the first occurrence of `tag` in `buf` by `value` (through a 2 KB
// temporary, truncated to `size`).  Inlined into every formatter below.
void sub_0be5140(char *buf, int size, const char *tag, const char *value)
{
    char tmp[0x800];
    tmp[0] = 0;
    char *hit = strstr(buf, tag);
    if (hit) {
        *hit = 0;
        const char *rest = hit + strlen(tag);
        snprintf(tmp, sizeof(tmp), "%s%s%s", buf, value, rest);
        tmp[sizeof(tmp) - 1] = 0;
        strncpy(buf, tmp, size);
        buf[size - 1] = 0;
    }
}

// Common start of every formatter: the text, truncated into buf.
static inline void CopyText(char *buf, int size, const char *text)
{
    strncpy(buf, text, size);
    buf[size - 1] = 0;
}

// @func 0x00be51e0
// Text with "[TEXT]" (always), "[TEXT2]" and "[TEXT3]" (when given) substituted.
void sub_0be51e0(Unk_TextDb *db, char *buf, int size, uint32_t sid,
                 const char *text1, const char *text2, const char *text3)
{
    CopyText(buf, size, sub_0be50f0(db, sid));
    sub_0be5140(buf, size, "[TEXT]", text1);
    if (text2)
        sub_0be5140(buf, size, "[TEXT2]", text2);
    if (text3)
        sub_0be5140(buf, size, "[TEXT3]", text3);
}

// @func 0x00be5380
// Text with "[A]" and "[B]" replaced by two numbers formatted by sub_0bea390.
void sub_0be5380(Unk_TextDb *db, char *buf, int size, uint32_t sid, int32_t a, int32_t b)
{
    const char *text = sub_0be50f0(db, sid);
    char numA[0x10], numB[0x10];
    sub_0bea390(numA, sizeof(numA), a);
    sub_0bea390(numB, sizeof(numB), b);
    CopyText(buf, size, text);
    sub_0be5140(buf, size, "[A]", numA);
    sub_0be5140(buf, size, "[B]", numB);
}

// @func 0x00be54e0
// Text (or the bare tag when sid is 0) with "[TIME]" replaced by a duration in
// hours and minutes of `seconds`, using fixed ids of the common database.
// `brief` selects a second set of ids; the ids for the non-brief singular /
// plural / zero cases are the globals set by sub_0be4470.
void sub_0be54e0(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t seconds, bool brief)
{
    const char *text = sid ? sub_0be50f0(db, sid) : "[TIME]";
    uint32_t hours   = (seconds / 3600) % 24;
    uint32_t minutes = (seconds / 60) % 60;

    char tmp[0x80];
    if (brief) {
        if (minutes && hours)
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), 0xeda49d86, hours, minutes);
        else if (hours)
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), 0xdcae1507, hours, 0);
        else if (minutes)
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), 0x6cc29ef9, minutes, 0);
        else
            CopyText(tmp, sizeof(tmp), sub_0be50f0(&g_1a89460, 0x5ad3e95a));
    } else {
        if (minutes && hours) {
            uint32_t id;
            if (hours == 1)
                id = minutes == 1 ? 0x7ce24100 : 0x422d0b5d;
            else
                id = minutes == 1 ? 0xe8f6e6ab : 0x6093ed1f;
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), id, hours, minutes);
        } else if (hours) {
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), hours == 1 ? g_1a895ec : g_1a895f0, hours, 0);
        } else if (minutes) {
            sub_0be5380(&g_1a89460, tmp, sizeof(tmp), minutes == 1 ? g_1a895f4 : g_1a895f8, minutes, 0);
        } else {
            CopyText(tmp, sizeof(tmp), sub_0be50f0(&g_1a89460, g_1a895fc));
        }
    }

    CopyText(buf, size, text);
    sub_0be5140(buf, size, "[TIME]", tmp);
}

// @func 0x00be5750
// Text with "[CLOCK]" replaced by "h:mm:ss" (hours mod 24) or "m:ss" when the
// hour is 0.
void sub_0be5750(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t seconds)
{
    const char *text = sub_0be50f0(db, sid);
    uint32_t hours   = (seconds / 3600) % 24;
    uint32_t minutes = (seconds / 60) % 60;
    uint32_t secs    = seconds % 60;

    char clock[0x80];
    if (hours)
        snprintf(clock, sizeof(clock), "%i:%02i:%02i", hours, minutes, secs);
    else
        snprintf(clock, sizeof(clock), "%i:%02i", minutes, secs);

    CopyText(buf, size, text);
    sub_0be5140(buf, size, "[CLOCK]", clock);
}

// @func 0x00be58a0
// "[A]" / "[B]" as plain unsigned numbers, then the three "[TEXT*]" tags as in
// sub_0be51e0.
void sub_0be58a0(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t a, uint32_t b,
                 const char *text1, const char *text2, const char *text3)
{
    const char *text = sub_0be50f0(db, sid);
    char numA[0x10], numB[0x10];
    snprintf(numA, sizeof(numA), "%u", a);
    snprintf(numB, sizeof(numB), "%u", b);
    numA[sizeof(numA) - 1] = 0;
    numB[sizeof(numB) - 1] = 0;

    CopyText(buf, size, text);
    sub_0be5140(buf, size, "[A]", numA);
    sub_0be5140(buf, size, "[B]", numB);
    sub_0be5140(buf, size, "[TEXT]", text1);
    if (text2)
        sub_0be5140(buf, size, "[TEXT2]", text2);
    if (text3)
        sub_0be5140(buf, size, "[TEXT3]", text3);
}

// ---------------------------------------------------------------------------
// Static objects.  The initialiser sub_0be5b60 (.ctors slot 0x15555a8) runs, in
// order: arena 0x1a89260, networking, arena 0x1a89330, subtitles-temp, subtitles
// (fallback subtitles-temp), common (fallback networking), then stores 0 to the
// five string-id globals (INFERRED: a string-id type with a non-constexpr
// default constructor).
// ---------------------------------------------------------------------------
HeapArena g_1a89260;
Unk_TextDb g_1a892c0("networking", 0, 1);
HeapArena g_1a89330;
Unk_TextDb g_1a89390("subtitles-temp", 0, 4);
Unk_TextDb g_1a893f8("subtitles", &g_1a89390, 4);
Unk_TextDb g_1a89460("common", &g_1a892c0, 0);

// INFERRED stand-in for the string-id class: forces the dynamic zero stores.
static uint32_t ZeroStringId() { return 0; }
uint32_t g_1a895ec = ZeroStringId();
uint32_t g_1a895f0 = ZeroStringId();
uint32_t g_1a895f4 = ZeroStringId();
uint32_t g_1a895f8 = ZeroStringId();
uint32_t g_1a895fc = ZeroStringId();

// @func 0x00be5b60 sym=_GLOBAL__sub_I_tu_1379.cpp
// (compiler-generated from the definitions above)
