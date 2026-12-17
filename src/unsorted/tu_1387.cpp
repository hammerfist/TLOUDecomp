// Reconstruction of TU 1387 (0xbed200..0xbed8e5, 19 functions).
// No source-path string (ndlib/util by position).
//
// A message-output class for the TTY (vtable 0x14f2800, 17 slots; class name
// UNRESOLVED): text goes to printf (stderr through fprintf for channel kind 7) and,
// when enabled in the settings block g_153d930, is also appended to a log file
// "/host/Z:/<dir>/<dir>/cfg/tty-YYYYmmdd-HHMMSS.txt" through the file system object
// g_1743038, prefixed by the output's name ("%-10s ") and optionally by a timestamp in
// seconds since startup ("%.4f - ").  Slots +0x28..+0x48 (except +0x38) are the shared
// corelib implementations (tu_1522.cpp).

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/msg.h"
#include "unk/ndlib-util.h"

// libc (no compat/time.h yet).
extern "C" {
struct tm;
typedef long time_t;
time_t     time(time_t *t);
struct tm *localtime(const time_t *t);
size_t     strftime(char *s, size_t max, const char *fmt, const struct tm *tm);
}

// Relro slot 0x15130a0: libc data import (NID H8AprKeZtNg), used as the FILE* of the
// channel-7 output.  INFERRED: stderr.
extern "C" FILE *const g_15130a0;

// ndlib/io/file-system-fios2.cpp (TU 1171), not reconstructed.  Roles INFERRED from
// this TU: open (path, out fd, flags 0x241 = write|create|truncate) returning <= 0 on
// success, and write (fd, data, length).
struct Unk_FileSystem_1743038;
extern Unk_FileSystem_1743038 g_1743038;
int sub_0a489b0(Unk_FileSystem_1743038 *fs, const char *path, int32_t *fd, int flags, bool b);
int sub_0a48d30(Unk_FileSystem_1743038 *fs, int32_t fd, const void *data, size_t len, bool b);

int32_t g_1a8af44;   // 0x1a8af44 (.bss): log file descriptor, 0 = not open

// 0x1a8af20 / 0x1a8af30 (.bss): same shape as g_1a89610/g_1a89620 in tu_1381.cpp (an
// atomic pointer and a qword 0x10 bytes later, both cleared by the static initialiser);
// compared by address in sub_0bed3e0.  Role UNRESOLVED.  One object: the static initialiser
// reaches the qword through the pointer's address (+0x10) [V 0xbed8dc].
// File-local layout: no other TU touches it.
struct Unk_T1387Object
{
    void*    m_00;   // +0x00 written with seq_cst exchanges
    uint64_t m_08;   // +0x08 INFERRED: not accessed
    uint64_t m_10;   // +0x10 (0x1a8af30)
};
Unk_T1387Object g_1a8af20;

// Byte flags in the settings block g_153d930 (startup.h declares only +0x15).
static inline uint8_t Settings(int off)
{
    return ((const uint8_t *)&g_153d930)[off];
}

// g_1524a70 is read here as a pointer to a large configuration object (+0x110 and
// +0x2f58 / +0x32dd strings, +0x2e3c "file logging allowed" flag [I]).  startup.h
// declares the symbol as a struct; the first qword is read through a cast.
static inline const uint8_t *Config()
{
    return *(const uint8_t *const *)&g_1524a70;
}

class Unk_MsgTty_14f2800
{
public:
    Unk_MsgTty_14f2800(int32_t kind, const char *name);
    virtual ~Unk_MsgTty_14f2800();
    virtual void        vf_10();
    virtual const char *vf_18();
    virtual void        vf_20(const char *str);
    virtual void        vf_28();                                                  // 0xc84160
    virtual void        vf_30(const char *fmt, va_list args, const char *prefix); // 0xc84240
    virtual void        vf_38(int depth);
    virtual void        vf_40(const float *rgba);                                 // 0xc842e0
    virtual void        vf_48(int kind);                                          // 0xc84380
    virtual bool        vf_50();
    virtual bool        vf_58();
    virtual bool        vf_60();
    virtual void        vf_68();
    virtual uint32_t    vf_70();
    virtual void        vf_78();
    virtual void        vf_80();

    void Write(const char *str);

    int32_t     m_kind;    // +0x08 [V] 7 selects stderr
    const char *m_name;    // +0x10 [V] returned by slot +0x18, log prefix
    uint8_t     field_18;  // +0x18 [V] cleared by the constructor
};

// @func 0x00bed200 sym=_ZL11sub_0bed200PcmPKcz

// @func 0x00bed2c0 sym=_ZL11sub_0bed2c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bed200, sub_0bed2c0)

// @func 0x00bed3e0
// True when `p` is the object at 0x1a8af20.
bool sub_0bed3e0(const void *p)
{
    return p == &g_1a8af20;
}

// @func 0x00bed3f0
// Constructor; announces itself with "TTY init: <name> ###...".
Unk_MsgTty_14f2800::Unk_MsgTty_14f2800(int32_t kind, const char *name)
{
    m_kind = kind;
    m_name = name;
    field_18 = 0;
    char buf[0x50];
    snprintf(buf, sizeof(buf),
             "\nTTY init: %s ##################################################################",
             name);
    buf[0x4e] = '\n';
    buf[0x4f] = 0;
    vf_20(buf);
}

// @func 0x00bed450
// Slot +0x10: empty.
void Unk_MsgTty_14f2800::vf_10()
{
}

// @func 0x00bed460
// Slot +0x18: name.
const char *Unk_MsgTty_14f2800::vf_18()
{
    return m_name;
}

// @func 0x00bed470
// Writes text to the console (str is used as the printf format, as in the image) and,
// if enabled, to the log file, which is opened on first use.
void Unk_MsgTty_14f2800::Write(const char *str)
{
    if (Settings(0x16))
        return;
    if (m_kind == 7)
        fprintf(g_15130a0, str);
    else
        printf(str);
    if (!Settings(0x13))
        return;

    const char *name = m_name;
    int32_t fd = g_1a8af44;
    if (fd == 0) {
        const uint8_t *cfg = Config();
        if (cfg == NULL)
            return;
        if (!cfg[0x2e3c])
            return;
        char file[0x400];
        char path[0x400];
        snprintf(file, 0x3ff, "tty-");
        size_t len = strlen(file);
        time_t now = 0;
        time(&now);
        strftime(file + len, 0x3ff - len, "%Y%m%d-%H%M%S", localtime(&now));
        len = strlen(file);
        snprintf(file + len, 0x3ff - len, ".txt");
        const char *dir = cfg[0x32dd] ? (const char *)(cfg + 0x32dd)
                                      : *(const char *const *)(cfg + 0x2f58);
        sprintf(path, "%s/%s/%s/cfg/%s", "/host/Z:", dir, *(const char *const *)(cfg + 0x110),
                file);
        fd = 0;
        if (sub_0a489b0(&g_1743038, path, &g_1a8af44, 0x241, false) > 0)
            g_1a8af44 = 0;
        else
            fd = g_1a8af44;
    }
    if (fd == 0)
        return;
    if (name != NULL) {
        char prefix[0x400];
        snprintf(prefix, 0xc, "%-10s ", name);
        sub_0a48d30(&g_1743038, g_1a8af44, prefix, strlen(prefix), false);
    }
    sub_0a48d30(&g_1743038, g_1a8af44, str, strlen(str), false);
}

// @func 0x00bed6b0
// Slot +0x20: echoes to the message input object (its slot +0x20), then writes the
// text with an optional "%.4f - " timestamp (seconds since g_1b76778, TSC based).
void Unk_MsgTty_14f2800::vf_20(const char *str)
{
    if (g_1b76530 != NULL) {
        typedef void (*Fn)(Unk_MsgInput *, const char *);
        ((Fn)g_1b76530->vtbl->slot_00[4])(g_1b76530, str);
    }
    if (*str == 0)
        return;
    if (Settings(0x12)) {
        uint64_t start = g_1b76778;
        uint64_t ticks = __builtin_ia32_rdtsc() - start;
        uint64_t freq = g_153d958;
        uint64_t secs = ticks / freq;
        uint64_t rem = ticks - secs * freq;
        char buf[0x20];
        sprintf(buf, "%.4f - ", (double)((float)secs + (float)rem / (float)freq));
        Write(buf);
    }
    Write(str);
}

// @func 0x00bed7e0
// Slot +0x80: empty.
void Unk_MsgTty_14f2800::vf_80()
{
}

// @func 0x00bed7f0
// Slot +0x38: indentation, written in runs of at most 50 spaces.
void Unk_MsgTty_14f2800::vf_38(int depth)
{
    static const char kSpaces[] = "                                                  ";
    while (depth > 0) {
        int n = depth < 51 ? depth : 50;
        vf_20(kSpaces + (50 - n));
        depth -= n;
    }
}

// @func 0x00bed860 sym=_ZN18Unk_MsgTty_14f2800D0Ev
// @func 0x00bed850 sym=_ZN18Unk_MsgTty_14f2800D2Ev
// Destructor (D1 0xbed850 empty; D0 0xbed860 tail-calls operator delete 0xc81050).
Unk_MsgTty_14f2800::~Unk_MsgTty_14f2800()
{
}

// @func 0x00bed870
bool Unk_MsgTty_14f2800::vf_50()
{
    return true;
}

// @func 0x00bed880
bool Unk_MsgTty_14f2800::vf_58()
{
    return true;
}

// @func 0x00bed890
bool Unk_MsgTty_14f2800::vf_60()
{
    return false;
}

// @func 0x00bed8a0
void Unk_MsgTty_14f2800::vf_68()
{
}

// @func 0x00bed8b0
// Slot +0x70 (read): nothing to read.  UNRESOLVED: parameters (base declares
// (char*, uint32_t, bool, uint32_t)).
uint32_t Unk_MsgTty_14f2800::vf_70()
{
    return 0;
}

// @func 0x00bed8c0
void Unk_MsgTty_14f2800::vf_78()
{
}

// @func 0x00bed8d0
// Static initialiser of the TU (last function).  INFERRED: compiler-generated from the
// definition of g_1a8af20.
void sub_0bed8d0(void)
{
    __atomic_store_n(&g_1a8af20.m_00, (void *)NULL, __ATOMIC_SEQ_CST);
    g_1a8af20.m_10 = 0;
}
