// Shared provisional declarations for ndlib/text (TUs 1379-1383).  NOT an original header.
//
// Owner: recon-script.  Other agents may append in their own section; keep
// declarations identical everywhere and keep edits small.  Per-field tags:
//   [V] verified access, [I] inferred role/type, [N] name evidenced by image text.
// TU 1381 (StringToStringId and friends) belongs to recon-util; StringToStringId is
// declared in unk/script.h.
#ifndef UNK_TEXT_H
#define UNK_TEXT_H

#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Section: TU 1379 (no path) and TU 1380 parser.cpp
// ---------------------------------------------------------------------------
class HeapArena;   // unk/memory.h

// Text database ("TextDb" in the message 'Out of memory reading TextDb'; the C++
// class name is UNRESOLVED).  0x68 bytes: the four instances 0x1a892c0
// ("networking"), 0x1a89390 ("subtitles-temp"), 0x1a893f8 ("subtitles"),
// 0x1a89460 ("common") are 0x68 apart.  A file holds u32 count, count x
// {u32 sid, u32 offset}, then the strings; the loader re-encodes the strings with
// the TU 1402 coder (sub_0c01480..sub_0c023f0) into arena memory.
struct Unk_TextDbEntry
{
    uint32_t m_sid;       // +0x00 string id (sorted ascending)           [V]
    uint32_t m_bitPos;    // +0x04 bit offset of the encoded string       [V]
};
struct Unk_TextDb
{
    Unk_TextDb(const char *name, Unk_TextDb *fallback, uint32_t flags);   // 0x0be43b0

    HeapArena       *m_pArena;     // +0x00 storage for the decoded table   [V]
    int32_t          m_count;      // +0x08 entries                         [V]
    uint32_t         pad_0c;
    Unk_TextDbEntry *m_pEntries;   // +0x10 count+1 entries (last = end bit position) [V]
    uint8_t         *m_pBits;      // +0x18 encoded strings                 [V]
    const char      *m_name;       // +0x20 file stem ("common", ...)      [V]
    int32_t          field_28;     // +0x28 loaded language (-1 none)       [V][I]
    int32_t          field_2c;     // +0x2c requested language              [V][I]
    int32_t          field_30;     // +0x30 language to load                [V][I]
    uint32_t         pad_34;
    volatile uint64_t field_38;    // +0x38 polled until 0 by sub_0be4c90   [V][I: pending async work]
    uint8_t         *field_40;     // +0x40 config: dirs at +0x518 / +0xd18, string at +0x1558 [V]
    void            *field_48;     // +0x48 file system object (ndlib/io file-system-fios2.cpp) [V][I]
    Unk_TextDb      *m_pFallback;  // +0x50 searched first by the lookup    [V]
    uint32_t         m_flags;      // +0x58 1 alt dir, 2 never load, 4 load unless dev flag, 8 loaded [V][I]
    uint32_t         pad_5c;
    void            *field_60;     // +0x60 0x408-byte decode table          [V]
};

// String cache shared by all TextDbs (g_1a894c8): decoded strings are copied into
// a 0x1000-byte ring; 32 {sid, offset} slots, replaced round-robin.
struct Unk_TextCache
{
    int32_t         m_next;        // +0x000 next slot                       [V]
    int32_t         m_used;        // +0x004 bytes used in m_pBuffer         [V]
    Unk_TextDbEntry m_slots[32];   // +0x008 {sid, byte offset}              [V]
    uint32_t        m_flagMask;    // +0x108 per-slot "came from subtitles-temp" bit [V]
    uint32_t        pad_10c;
    char           *m_pBuffer;     // +0x110                                 [V]
    int32_t         m_size;        // +0x118 0x1000                          [V]
};

void        sub_0be43f0(HeapArena *arena, size_t size);       // (re)allocate the arena block
void        sub_0be4430(HeapArena *arena);                    // free the arena block
void        sub_0be4470(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); // time-format sids
void        sub_0be44a0(Unk_TextDb *db, void *fs, uint8_t *config, HeapArena *arena);
void        sub_0be44b0(Unk_TextDb *db);                      // reset arena, init the string cache
void        sub_0be4630(Unk_TextDb *db, uint32_t lang, char *buf, int size); // file path
bool        sub_0be46c0(Unk_TextDb *db);                      // load (always returns true)
bool        sub_0be4c00(Unk_TextDb *db, int32_t lang);
bool        sub_0be4c40(Unk_TextDb *db);                      // reload current language
void        sub_0be4c90(Unk_TextDb *db);                      // wait, then unload
bool        sub_0be4cd0(Unk_TextDb *db, uint32_t lang);       // file exists
const char *sub_0be4d80(Unk_TextDb *db, uint32_t sid);        // lookup (NULL if missing)
const char *sub_0be4ed0(Unk_TextCache *cache, uint32_t sid, const char *str, bool flag);
const char *sub_0be50f0(Unk_TextDb *db, uint32_t sid);        // lookup or "UNKNOWN STRING!!!"
bool        sub_0be5110(Unk_TextDb *db, uint32_t sid);        // missing or flagged
void        sub_0be5140(char *buf, int size, const char *tag, const char *value); // replace first tag
void        sub_0be51e0(Unk_TextDb *db, char *buf, int size, uint32_t sid,
                        const char *text1, const char *text2, const char *text3);
void        sub_0be5380(Unk_TextDb *db, char *buf, int size, uint32_t sid, int32_t a, int32_t b);
void        sub_0be54e0(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t seconds, bool brief);
void        sub_0be5750(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t seconds);
void        sub_0be58a0(Unk_TextDb *db, char *buf, int size, uint32_t sid, uint32_t a, uint32_t b,
                        const char *text1, const char *text2, const char *text3);

extern Unk_TextDb    g_1a892c0, g_1a89390, g_1a893f8, g_1a89460;   // networking, subtitles-temp, subtitles, common
extern Unk_TextCache g_1a894c8;

// --- parser.cpp (TU 1380): a small config-file parser -----------------------
// Grammar (from the tokeniser and the three parse loops):
//   file   := { '[' section ']' | key (':'|'=') value }     key may be "section.key"
//   value  := word | "string" | '{' value {',' value} '}' | '(' key (':'|'=') value {',' ...} ')'
//   '#' starts a comment to the end of the line.
// Tokens (return of sub_0be66d0): 0 string, 1 '{', 2 '}', 3 '(', 4 ')', 5 ':'/'=',
// 6 ',', 7 [section], 8 end of input, 9 word, 10 error.
struct Unk_ParserNode;
struct Unk_ParserNodeList          // 0x18 bytes, embedded in list nodes at +0x20
{
    int32_t         m_count;   // +0x00                                      [V]
    uint32_t        pad_04;
    Unk_ParserNode *m_pHead;   // +0x08                                      [V]
    Unk_ParserNode *m_pTail;   // +0x10                                      [V]
};
struct Unk_ParserNode              // 0x38 bytes (operator new(0x38))
{
    Unk_ParserNode();                                        // 0x0be6030
    Unk_ParserNode(const char *name, const char *value);     // 0x0be6060 string node
    ~Unk_ParserNode();                                       // 0x0be5fe0
    void SetName(const char *name);                          // 0x0be6170 (assert "!m_name") [N]

    char           *m_name;    // +0x00 key (new[] copy) or NULL       [V][N 'm_name']
    Unk_ParserNode *m_pPrev;   // +0x08                                 [V]
    Unk_ParserNode *m_pNext;   // +0x10                                 [V]
    int32_t         m_type;    // +0x18 0 none, 1 string, 2 list         [V]
    uint32_t        pad_1c;
    union {
        char              *m_value;     // +0x20 type 1 (new[] copy)    [V]
        Unk_ParserNodeList m_children;  // +0x20 type 2                 [V]
    };
};
struct Unk_ParserStream            // abstract character source (vtable)
{
    virtual void vf_00() = 0;      // slots +0x00/+0x08 not used here
    virtual void vf_08() = 0;
    virtual char Get() = 0;        // +0x10                                [V]
    virtual bool Eof() = 0;        // +0x18                                [V]
};
struct Unk_Parser
{
    Unk_ParserNode   *m_pRoot;        // +0x00 top-level nodes (prepended, linked by m_pNext) [V]
    char              m_pushback;     // +0x08                              [V]
    bool              m_hasPushback;  // +0x09                              [V]
    uint8_t           pad_0a[6];
    Unk_ParserStream *m_pStream;      // +0x10                              [V]
    uint8_t           pad_18[0x20];   // +0x18 not accessed in TU 1380
    int32_t           m_state;        // +0x38 top-level parse state (0..4) [V]
    int32_t           m_line;         // +0x3c line number (from 1)          [V]
    bool              m_error;        // +0x40                              [V]
};
extern int32_t g_1a89604;   // live Unk_ParserNode count

void            sub_0be5ec0(Unk_ParserNodeList *list);                      // init
void            sub_0be5ed0(Unk_ParserNodeList *list);                      // delete all
void            sub_0be5f60(Unk_ParserNodeList *list, Unk_ParserNode *node); // append
Unk_ParserNode *sub_0be5f90(Unk_ParserNode *node, int index);               // i-th child
bool            sub_0be5fd0(const Unk_ParserNode *node);                    // is list
void            sub_0be6210(Unk_Parser *p);                                  // init
void            sub_0be6230(Unk_Parser *p);                                  // delete all nodes
int             sub_0be70a0(Unk_Parser *p, Unk_ParserStream *stream, bool stringKeys); // parse: 0 ok
void            sub_0be7430(Unk_Parser *p, Unk_ParserNode *node);           // prepend
bool            sub_0be7460(const Unk_ParserNode *node);                    // is string
bool            sub_0be7470(const Unk_ParserNode *node);                    // is integer
bool            sub_0be78e0(const char *str, int64_t *out);                  // parse integer
bool            sub_0be79e0(const Unk_ParserNode *node, const char **names); // value in list
bool            sub_0be7a40(const Unk_ParserNode *node);                    // is float
bool            sub_0be7b00(const char *str, double *out);                   // parse float
const char     *sub_0be7ba0(const Unk_ParserNode *node);                    // string value
int64_t         sub_0be7bb0(const Unk_ParserNode *node);                    // integer value (0 if invalid)
int             sub_0be7ca0(const Unk_ParserNode *node, const char **names); // index in list or -1
double          sub_0be7d00(const Unk_ParserNode *node);                    // float value
Unk_ParserNode *sub_0be7db0(Unk_Parser *p, const char *name, Unk_ParserNode *after); // find (case-insensitive)
Unk_ParserNode *sub_0be7e10(Unk_Parser *p, Unk_ParserNode *node);           // next top-level node
int32_t         sub_0be7e20(const Unk_ParserNode *node);                    // child count
void            sub_0be7e30(Unk_Parser *p, bool (*fn)(Unk_ParserNode *, void *), void *ctx);
bool            sub_0be7e80(Unk_Parser *p, const char *name, bool defaultValue); // integer as bool

// ---------------------------------------------------------------------------
// Section: TU 1382 languagemanager.cpp and TU 1383 stringid-selection.cpp
// ---------------------------------------------------------------------------
#include "unk/memory.h"   // Unk_SpinLock

// StringIdSelection (0x30 bytes).  Class name from the message "Attempt to
// re-initialize a StringIdSelection object"; m_capacity / m_pIds from the assert
// expression in InitSelection (0xbeaac0).  Method names other than InitSelection
// are placeholders.
class StringIdSelection
{
public:
    StringIdSelection();                                            // 0x0beaa90
    void     sub_0beaab0();                                         // 0x0beaab0 clear fields (no lock)
    void     InitSelection(uint32_t capacity, uint32_t *pStorage);  // 0x0beaac0
    void     sub_0beab90(uint32_t id);                              // 0x0beab90 add (unique, non-zero)
    void     sub_0beac50(uint32_t id);                              // 0x0beac50 remove (swap with last)
    bool     sub_0bead10(uint32_t id);                              // 0x0bead10 contains
    void     sub_0beadc0();                                         // 0x0beadc0 clear (locked)
    uint32_t sub_0beae30(uint32_t *out, uint32_t maxCount);         // 0x0beae30 copy out, returns count

    uint32_t     m_capacity;  // +0x00                                     [V][N]
    uint32_t     m_count;     // +0x04 used entries                        [V]
    uint32_t    *m_pIds;      // +0x08 caller storage, m_capacity entries  [V][N]
    Unk_SpinLock m_lock;      // +0x10 word at +0x10, +0x20 cleared by ctor [V]
};

// Game settings/config object as seen by the language manager (the same object
// is Unk_TextDb::field_40).  Only the fields used in TU 1382 are listed.
struct Unk_LanguageSettings
{
    uint8_t  pad_0000[0xd18];
    char     m_rootPath[0x2ed0 - 0xd18];  // +0xd18 data root ("%s/build/main/...")      [V][I]
    uint32_t m_systemLanguage;            // +0x2ed0 SCE system language code          [V][I]
    uint32_t field_2ed4;                  // +0x2ed4 written by sub_0be8b40 (flag bits) [V]
};

// One language descriptor (0x40 bytes); ctor 0x0be9a60 (out-of-line, inlined in
// sub_0be8b40).  Values for entry 0: id 0, nameId 0x93da30bb, field_08 2 or 7,
// sceLanguage 1, field_10 0, speechName "english", field_20 "eng", field_28
// "ENGLISH", name "english"/"ukenglish".
struct Unk_LanguageInfo
{
    Unk_LanguageInfo(uint32_t id, uint32_t nameId, const char *ptr28, uint32_t field10,
                     const char *speechName, const char *name, const char *ptr20,
                     uint32_t field08, uint32_t sceLanguage, bool available);   // 0x0be9a60

    uint32_t    m_id;           // +0x00 index into the table                     [V]
    uint32_t    m_nameId;       // +0x04 string id                                [V][I]
    uint32_t    field_08;       // +0x08                                          [V]
    uint32_t    m_sceLanguage;  // +0x0c compared with the system language        [V][I]
    uint32_t    field_10;       // +0x10 language index used for voice / category 2 [V][I]
    uint32_t    pad_14;
    const char *m_speechName;   // +0x18 "%s-sp"/"%s-mp" PlayGo chunks, speech psarc [V]
    const char *field_20;       // +0x20 short code ("eng")                       [V]
    const char *field_28;       // +0x28 upper-case name                          [V]
    const char *m_name;         // +0x30 lower-case name                          [V]
    bool        m_available;    // +0x38                                          [V]
    uint8_t     pad_39[7];
};

struct Unk_LanguageList          // 0x58 bytes
{
    int32_t  m_count;            // +0x00                                     [V]
    uint32_t m_indices[21];      // +0x04 indices into m_languages            [V]
};

// Single instance g_1a89630 (file languagemanager.cpp; class name UNRESOLVED).
struct Unk_LanguageManager
{
    enum { kNumLanguages = 21 };

    void     sub_0be8b40();                                     // 0x0be8b40 build the table (3.8 KB)
    bool     sub_0be9ab0(uint32_t lang);                        // 0x0be9ab0 PlayGo chunk available
    uint32_t FindPlayGoAvailableLanguage(uint32_t lang);        // 0x0be9b20
    void     sub_0be9cc0(Unk_LanguageSettings *settings);       // 0x0be9cc0 init
    bool     sub_0be9f40(uint32_t category, uint32_t lang);     // 0x0be9f40 set language
    void     sub_0bea0c0();                                     // 0x0bea0c0 reload text dbs
    int      sub_0bea100(uint32_t category, uint32_t lang);     // 0x0bea100 index in category
    int      sub_0bea150();                                     // 0x0bea150 id for system language
    bool     sub_0bea2a0();                                     // 0x0bea2a0 language 18 or 19 available
    bool     sub_0bea2c0(uint32_t lang);                        // 0x0bea2c0 speech archives exist

    Unk_LanguageSettings *m_pSettings;               // +0x000                [V]
    Unk_LanguageInfo      m_languages[21];           // +0x008                [V]
    Unk_LanguageList      m_lists[4];                // +0x548 per category   [V]
    uint32_t              m_current[4];              // +0x6a8 per category   [V]
};
extern Unk_LanguageManager g_1a89630;

void sub_0bea390(char *buf, int size, int value);                     // grouped integer
void sub_0bea530(char *out, int size, int value);                     // grouped integer into text 0x4fc6dc93
void sub_0bea700(char *buf, int size, float value, int decimals);     // fixed-point float
void sub_0bea7c0(char *out, int size, float value, int decimals);     // float into text 0xa2397aab

// parser.cpp character classes (also called by dmenu-cfg.cpp, TU 1157)
bool sub_0be6a30(char c);   // 0x0be6a30 blank: NUL, tab, LF, CR, space
bool sub_0be6a50(char c);   // 0x0be6a50 decimal digit

#endif // UNK_TEXT_H
