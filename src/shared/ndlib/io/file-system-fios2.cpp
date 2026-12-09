// file-system-fios2.cpp
//
// TU 1171, 50 functions, 0x00a47c80 .. 0x00a49c6b.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/file-system-fios2.cpp
//
// What it is: the FIOS2 back end of the engine file system.  One object
// (Unk_FileSystem g_1743038, see unk/ndlib-io.h Section B) exposes synchronous
// and asynchronous path / handle operations.  Every operation:
//   * maps the engine path with ResolvePath: absolute paths ('/...') are used as
//     is, relative paths go to the host file server as "/host/Z:/<path>"; using
//     the host while !m_hostFSAvailable or a result longer than maxPathLen asserts;
//   * fills a 0x30-byte FIOS op attribute (Unk_FiosOpAttr): the handle (if any)
//     at +0x10, a priority byte at +0x18 and a call-site tag 0xdb13XXYY at +0x1c
//     (XX = operation id, YY = 00 path / 01 async / 04 handle / 05 async+handle /
//     08 directory handle; INFERRED meaning, values verified);
//   * calls the statically linked FIOS2 library (unk/sce-fios2.h, never
//     reconstructed) and converts its status with ErrFromFios into an engine
//     error code (0 = ok).
// Async calls return the FIOS op handle through *pOp (asserting
// 'DebugCheckFiosOp(op)' / "FIOS ran out of op handles!" when FIOS has none);
// ops are polled with sub_0a495b0, waited with sub_0a49590, cancelled with
// sub_0a49580 and freed with ReleaseOp.  Many calls also notify TU 1184
// (file-system-ps4.cpp) through Unk_FileSystem::sub_0a5a480.
//
// Names from strings in this TU: ResolvePath, ErrFromFios, OpenDirectorySync,
// ExistsAsync, StatAsync, OpenAsync, CloseAsync, FstatAsync, ReadAsync,
// PreadAsync, WriteAsync, PwriteAsync, ReleaseOp, PrefetchAsync (assert function
// texts); s_dirBuffer, originalPath, resolvedPath, outputPathLen, maxPathLen,
// requiredSize, m_hostFSAvailable (assert expression / message texts).  The
// class name and the synchronous wrappers' names are UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/sce-fios2.h"

#include <string.h>
#include <stdio.h>

// @func 0x00a47c80 sym=_ZL11sub_0a47c80PcmPKcz
// @func 0x00a47d40 sym=_ZL11sub_0a47d40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a47c80, sub_0a47d40)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/file-system-fios2.cpp";

// .bss of this TU: the object at 0x1743038 and the directory buffer at 0x1743370
// (0x11000 bytes: OpenDirectorySync asserts requiredSize <= sizeof(s_dirBuffer)
// with an unsigned compare against 0x11001).  INFERRED: alignment / order.
Unk_FileSystem g_1743038;
static uint8_t s_dirBuffer[0x11000];

// Assert text 'DebugCheckFiosOp(op)' with the message "FIOS ran out of op handles!"
// is evaluated as op != 0 at every async call site.  INFERRED: an inline helper.
static inline bool DebugCheckFiosOp(int32_t op)
{
    return op != 0;
}

// m_hostFSAvailable: byte +0x2e3c of the object whose pointer is the first qword
// of g_1524a70 (name from the assert message).  INFERRED: typed access through
// the opaque Unk_GameIface pointer.
static inline bool HostFsAvailable()
{
    return ((const uint8_t *)g_1524a70.field_00)[0x2e3c] != 0;
}

// @func 0x00a47e60
void ResolvePath(const char *originalPath, char *resolvedPath, size_t maxPathLen)
{
    RECON_ASSERT(originalPath[0], "originalPath[0]", s_file, "ResolvePath", 0x66);
    int outputPathLen = snprintf(resolvedPath, maxPathLen,
                                 originalPath[0] == '/' ? "%s" : "/host/Z:/%s", originalPath);
    RECON_ASSERTF(HostFsAvailable() || strncmp(resolvedPath, "/host", 5),
                  "strncmp(resolvedPath, \"/host\", 5)", s_file, "ResolvePath", 0xae,
                  "Can't access fileserver when !m_hostFSAvailable, path = '%s'", originalPath);
    RECON_ASSERTF((size_t)(int64_t)outputPathLen < maxPathLen, "outputPathLen < maxPathLen",
                  s_file, "ResolvePath", 0xb1, "Path too long! path = '%s'", originalPath);
}

// Record cleared by sub_0a47fd0 (only the touched offsets are known).
struct Unk_0a47fd0 {
    uint8_t field_00;   // +0x00
    uint8_t field_01;   // +0x01
    uint8_t pad_02[0xe];
    int32_t field_10;   // +0x10
};

// @func 0x00a47fd0
// No callers.  Clears two bytes and a dword of an unknown record.
void sub_0a47fd0(Unk_0a47fd0 *p)
{
    p->field_00 = 0;
    p->field_01 = 0;
    p->field_10 = 0;
}

// @func 0x00a47fe0
// Called once (0x3b4d88) as g_1743038.sub_0a47fe0(0x1322e551).  Does nothing.
// INFERRED: parameter type; a no-op of the FIOS2 back end.
int Unk_FileSystem::sub_0a47fe0(uint32_t a1)
{
    (void)a1;
    return 0;
}

// @func 0x00a47ff0
// No callers, no references.  INFERRED: signature.
void sub_0a47ff0(void)
{
}

// @func 0x00a48000
// No callers, no references.  INFERRED: signature.
int sub_0a48000(void)
{
    return 0;
}

// @func 0x00a48010
// Synchronous existence test; returns the FIOS result directly (no ErrFromFios).
bool Unk_FileSystem::sub_0a48010(const char *path)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130200;
    return sub_0cc6620(&attr, resolvedPath);
}

// @func 0x00a48070
// Synchronous file delete.
int Unk_FileSystem::sub_0a48070(const char *path)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130100;
    return ErrFromFios(sub_0cc6aa0(&attr, resolvedPath));
}

// @func 0x00a480e0
// FIOS / kernel status -> engine error code.  Positive values and 0 are success.
// Unknown codes, "out of disk space" and a lost host file server assert.
int ErrFromFios(int err)
{
    if (err > 0)
        return 0;
    switch (err) {
    case 0:
        return 0;
    case (int)0x80820001:
    case (int)0x80820002:
    case (int)0x80820003:
    case (int)0x80820004:
        return 0xe;
    case (int)0x80820005:
        return 2;
    case (int)0x8082000a:
    case (int)0x8082000b:
    case (int)0x8082000c:
        return 9;
    case (int)0x80820010:
    case (int)0x80820023:
        return (int)0x8cf10000;
    case (int)0x80820011:
        return 0x3c;
    case (int)0x80820012:
        return 0x55;
    case (int)0x80820013:
    case (int)0x80820017:
        return 0xd;
    case (int)0x80820015:
        return 0x1e;
    case -0xd:
    case (int)0x8002000d:
        return 0xd;
    case -0x5f:
    case (int)0x8002005f:
        return 0x410;
    case -0x1c:
    case (int)0x8002001c:
        RECON_ASSERTF(false, NULL, s_file, "ErrFromFios", 0x1b1,
                      "Out of disk space! 0x%08X (%d)", err, err);
        return 0x1c;
    case -0x40:
        RECON_ASSERTF(false, NULL, s_file, "ErrFromFios", 0x1bd,
                      "NDI fileserver disconnected. Relaunch the game. %s", sub_0a499b0(-0x40));
        return 0x16;
    case -0x16:
    case (int)0x80020016:
    case (int)0x80820007:
    case (int)0x80820021:
        return 0x16;
    default:
        RECON_ASSERTF(false, NULL, s_file, "ErrFromFios", 0x1c2,
                      "Unhandled filesystem error: %s (0x%08X = %d)", sub_0a499b0(err), err, err);
        return 0x16;
    }
}

// @func 0x00a48350
// Opens a directory: an async DHOpen without buffer reports the size it needs
// (0x80820008), then the synchronous open uses s_dirBuffer.  Quirk kept: on any
// other result the op handle is not deleted.
int Unk_FileSystem::OpenDirectorySync(const char *path, int32_t *pDh)
{
    Unk_FiosOpAttr attr = {};
    if (!path)
        return 0;
    char resolvedPath[0x400];
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130500;
    Unk_FiosBuffer noBuffer = { NULL, 0 };
    int32_t op = sub_0ca1b60(&attr, pDh, resolvedPath, noBuffer);
    int err = sub_0ca4d80(op);
    if (err == (int)0x80820008) {
        int64_t requiredSize = sub_0ca52e0(op);
        sub_0ca4ea0(op);
        RECON_ASSERT((uint64_t)requiredSize <= sizeof(s_dirBuffer),
                     "requiredSize <= sizeof(s_dirBuffer)", s_file, "OpenDirectorySync", 0x29b);
        Unk_FiosBuffer buffer = { s_dirBuffer, requiredSize };
        err = sub_0cc83a0(&attr, pDh, resolvedPath, buffer);
        sub_0a5a480(NULL);
    }
    return ErrFromFios(err);
}

// @func 0x00a48470
// Closes a directory handle.
int Unk_FileSystem::sub_0a48470(int32_t dh)
{
    Unk_FiosOpAttr attr = {};
    uint32_t tag = 0xdb130600;
    if (dh) {
        attr.field_10 = dh;
        tag = 0xdb130608;
    }
    attr.field_1c = tag;
    int err = sub_0cc8650(&attr, dh);
    sub_0a5a480(NULL);
    return ErrFromFios(err);
}

// @func 0x00a484d0
// Reads the next directory entry.  Any FIOS failure (including end of
// directory, INFERRED) returns 0x0cf10000 without ErrFromFios.
int Unk_FileSystem::sub_0a484d0(int32_t dh, Unk_DirEntry *pEntry)
{
    Unk_FiosDirEntry entry;
    memset(&entry, 0, sizeof(entry));
    Unk_FiosOpAttr attr = {};
    uint32_t tag = 0xdb130700;
    if (dh) {
        attr.field_10 = dh;
        tag = 0xdb130708;
    }
    attr.field_1c = tag;
    if (sub_0cc8500(&attr, dh, &entry) != 0) {
        sub_0a5a480(NULL);
        return 0x0cf10000;
    }
    pEntry->field_00 = entry.field_00;
    strlcpy(pEntry->name, entry.name, 0x100);
    pEntry->field_0a = entry.field_0e;
    pEntry->field_08 = entry.field_0c;
    pEntry->field_0c = entry.field_10;
    sub_0a5a480(NULL);
    return 0;
}

// @func 0x00a485b0
// Creates a directory.
int Unk_FileSystem::sub_0a485b0(const char *path)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130800;
    return ErrFromFios(sub_0cc6520(&attr, resolvedPath));
}

// @func 0x00a48620
// Deletes a directory.  No callers.
int Unk_FileSystem::sub_0a48620(const char *path)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130900;
    return ErrFromFios(sub_0cc6530(&attr, resolvedPath));
}

// @func 0x00a48690
// Directory existence test; returns the FIOS result directly.
bool Unk_FileSystem::sub_0a48690(const char *path)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130a00;
    return sub_0cc62e0(&attr, resolvedPath);
}

// @func 0x00a486f0
// Mounts an archive at mountPoint.  The mount buffer is allocated in allocator
// context 0x42 with 0x80 alignment and freed with delete[] on failure.
// Quirk kept: the buffer-size query receives the UNRESOLVED archive path, the
// mount itself the resolved one.  flag sets 0x80000 in attribute word +0x18.
int Unk_FileSystem::sub_0a486f0(const char *archivePath, const char *mountPoint,
                                Unk_ArchiveMount *pMount, bool flag)
{
    Unk_FiosOpAttr attr = {};
    if (flag)
        attr.field_18 = 0x80000;
    char resolvedMountPoint[0x400];
    char resolvedArchive[0x400];
    ResolvePath(archivePath, resolvedArchive, 0x3ff);
    ResolvePath(mountPoint, resolvedMountPoint, 0x3ff);
    Unk_FiosOpenParams params = {};
    params.field_00 = 1;   // INFERRED: read-only
    attr.field_1c = 0xdb131100;
    int64_t size = sub_0cc8ad0(&attr, archivePath, &params);
    if (size < 0)
        return ErrFromFios((int)size);
    Unk_AllocContext context = { 0x42 };
    void *buffer = sub_0c812c0(size, &context, 0x80);
    pMount->field_08 = buffer;
    pMount->field_10 = size;
    attr.field_1c = 0xdb131200;
    Unk_FiosBuffer mountBuffer = { buffer, size };
    int err = sub_0cc8bc0(&attr, &pMount->field_00, resolvedArchive, resolvedMountPoint,
                          mountBuffer, &params);
    if (err) {
        if (pMount->field_08)
            delete[] (uint8_t *)pMount->field_08;
        pMount->field_00 = 0;
        pMount->field_08 = NULL;
    }
    return ErrFromFios(err);
}

// @func 0x00a48830
// Unmounts an archive and frees its mount buffer with allocator context 0x42
// pushed (PushAllocator(&ctx, "", 0, "")).
int Unk_FileSystem::sub_0a48830(Unk_ArchiveMount *pMount)
{
    Unk_FiosOpAttr attr = {};
    attr.field_1c = 0xdb131300;
    int err = sub_0cc8cf0(&attr, pMount->field_00);
    Unk_AllocContext context = { 0x42 };
    PushAllocator(&context, "", 0, "");
    if (pMount->field_08)
        delete[] (uint8_t *)pMount->field_08;
    pMount->field_00 = 0;
    pMount->field_08 = NULL;
    int result = ErrFromFios(err);
    PopAllocator();
    return result;
}

// FIOS stat -> engine stat (inlined twice).  The three 64-bit values at +8..+0x18
// are divided by 1000000000 (unsigned).
static inline void ConvertStat(Unk_FileStat *pOut, const Unk_FiosStat &in)
{
    pOut->field_00 = in.field_00;
    pOut->field_08 = in.field_08 / 1000000000u;
    pOut->field_10 = in.field_10 / 1000000000u;
    pOut->field_18 = in.field_18 / 1000000000u;
    pOut->field_48 = in.field_48;
    pOut->field_28 = in.field_28;
    pOut->field_30 = in.field_30;
}

// @func 0x00a488c0
// Synchronous stat by path.
int Unk_FileSystem::sub_0a488c0(const char *path, Unk_FileStat *pStat)
{
    char resolvedPath[0x400];
    Unk_FiosStat stat;
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130300;
    int err = sub_0cc68e0(&attr, resolvedPath, &stat);
    if (err == 0)
        ConvertStat(pStat, stat);
    return ErrFromFios(err);
}

// Engine open flags (O_* style: access mode in bits 0-1, 0x40, 0x200, 0x400) ->
// FIOS open flags (1 read / 2 write / 3 read-write, | 8, | 0x10, | 4).
// INFERRED: the O_CREAT / O_TRUNC / O_APPEND reading of the three bits.
static inline uint32_t FiosOpenFlags(uint32_t flags)
{
    uint32_t access = flags & 3;
    uint32_t mode = (access == 1) ? 2 : (access == 2 ? 3 : 1);
    return ((flags >> 3) & 8) | ((flags >> 5) & 0x10) | ((flags >> 8) & 4) | mode;
}

// @func 0x00a489b0
// Synchronous open.  On failure the handle is closed (sync, no attribute) and
// cleared.
int Unk_FileSystem::sub_0a489b0(const char *path, int32_t *pFh, uint32_t flags, uint8_t priority)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    Unk_FiosOpenParams params = {};
    params.field_00 = FiosOpenFlags(flags);
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130b00;
    int err = sub_0cc7180(&attr, pFh, resolvedPath, &params);
    if (err) {
        sub_0cc8260(NULL, *pFh);
        *pFh = 0;
    }
    return ErrFromFios(err);
}

// @func 0x00a48ab0
// Synchronous close.
int Unk_FileSystem::sub_0a48ab0(int32_t fh)
{
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    attr.field_10 = fh;
    attr.field_1c = 0xdb130c04;
    return ErrFromFios(sub_0cc8260(&attr, fh));
}

// @func 0x00a48b00
// Synchronous fstat.  Quirk kept: sub_0ca3af0 (probable path getter) is called
// and its result ignored.
int Unk_FileSystem::sub_0a48b00(int32_t fh, Unk_FileStat *pStat)
{
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    Unk_FiosStat stat;
    sub_0ca3af0(fh);
    attr.field_10 = fh;
    attr.field_1c = 0xdb130404;
    int err = sub_0cc7190(&attr, fh, &stat);
    if (err == 0)
        ConvertStat(pStat, stat);
    sub_0a5a480(&fh);
    return ErrFromFios(err);
}

// @func 0x00a48c00
// Synchronous read.  *pRead gets the byte count (0 on error); the count's low
// 32 bits go through ErrFromFios (positive = success).  `unused` (r9) is not read.
int Unk_FileSystem::sub_0a48c00(int32_t fh, void *buf, int64_t size, int64_t *pRead,
                                uint64_t unused, uint8_t priority)
{
    (void)unused;
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    attr.field_10 = fh;
    attr.field_1c = 0xdb130d04;
    int64_t result = sub_0cc75a0(&attr, fh, buf, size);
    if (pRead)
        *pRead = result < 0 ? 0 : result;
    sub_0a5a480(&fh);
    return ErrFromFios((int)result);
}

// @func 0x00a48c90
// Synchronous positioned read (note the engine order offset, size).
int Unk_FileSystem::sub_0a48c90(int32_t fh, void *buf, int64_t offset, int64_t size,
                                int64_t *pRead, uint64_t unused, uint8_t priority)
{
    (void)unused;
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    attr.field_10 = fh;
    attr.field_1c = 0xdb130e04;
    int64_t result = sub_0cc7b40(&attr, fh, buf, size, offset);
    if (pRead)
        *pRead = result < 0 ? 0 : result;
    sub_0a5a480(&fh);
    return ErrFromFios((int)result);
}

// @func 0x00a48d30
// Synchronous write (no byte count output).
int Unk_FileSystem::sub_0a48d30(int32_t fh, const void *buf, int64_t size, uint8_t priority)
{
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    attr.field_10 = fh;
    attr.field_1c = 0xdb130f04;
    return ErrFromFios((int)sub_0cc76f0(&attr, fh, buf, size));
}

// @func 0x00a48d90
// Synchronous positioned write.  No callers.
int Unk_FileSystem::sub_0a48d90(int32_t fh, const void *buf, int64_t offset, int64_t size,
                                uint8_t priority)
{
    if (!fh)
        return 9;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    attr.field_10 = fh;
    attr.field_1c = 0xdb131004;
    return ErrFromFios((int)sub_0cc7ca0(&attr, fh, buf, size, offset));
}

// @func 0x00a48df0
int Unk_FileSystem::ExistsAsync(const char *path, bool *pExists, int32_t *pOp)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130200;
    int32_t op = sub_0ca3fe0(&attr, resolvedPath, pExists);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "ExistsAsync", 0x3e8,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a48ec0
// No callers.
int Unk_FileSystem::StatAsync(const char *path, Unk_FiosStat *pStat, int32_t *pOp)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130300;
    int32_t op = sub_0ca40c0(&attr, resolvedPath, pStat);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "StatAsync", 0x3f8,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a48f90
int Unk_FileSystem::OpenAsync(const char *path, int32_t *pFh, int32_t *pOp, uint32_t flags,
                              uint8_t priority)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    Unk_FiosOpenParams params = {};
    params.field_00 = FiosOpenFlags(flags);
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb130b01;
    int32_t op = sub_0ca2530(&attr, pFh, resolvedPath, &params);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "OpenAsync", 0x40f,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a490e0
int Unk_FileSystem::CloseAsync(int32_t fh, int32_t *pOp)
{
    Unk_FiosOpAttr attr = {};
    uint32_t tag = 0xdb130c01;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb130c05;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca3980(&attr, fh);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "CloseAsync", 0x41d,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a491a0
int Unk_FileSystem::FstatAsync(int32_t fh, Unk_FiosStat *pStat, int32_t *pOp)
{
    Unk_FiosOpAttr attr = {};
    uint32_t tag = 0xdb130401;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb130405;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca25e0(&attr, fh, pStat);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "FstatAsync", 0x42b,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a49260
// `unused` (r9) is not read; priority is the 7th (stack) argument.
int Unk_FileSystem::ReadAsync(int32_t fh, void *buf, int64_t size, int32_t *pOp,
                              uint64_t unused, uint8_t priority)
{
    (void)unused;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    uint32_t tag = 0xdb130d01;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb130d05;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca2c90(&attr, fh, buf, size);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "ReadAsync", 0x43b,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a49320
int Unk_FileSystem::PreadAsync(int32_t fh, void *buf, int64_t offset, int64_t size,
                               int32_t *pOp, uint64_t unused, uint8_t priority)
{
    (void)unused;
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    uint32_t tag = 0xdb130e01;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb130e05;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca3340(&attr, fh, buf, size, offset);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "PreadAsync", 0x44b,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a493f0
int Unk_FileSystem::WriteAsync(int32_t fh, const void *buf, int64_t size, int32_t *pOp,
                               uint8_t priority)
{
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    uint32_t tag = 0xdb130f01;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb130f05;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca2e80(&attr, fh, buf, size);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "WriteAsync", 0x45b,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a494b0
// No callers.
int Unk_FileSystem::PwriteAsync(int32_t fh, const void *buf, int64_t offset, int64_t size,
                                int32_t *pOp, uint8_t priority)
{
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    uint32_t tag = 0xdb131001;
    if (fh) {
        attr.field_10 = fh;
        tag = 0xdb131005;
    }
    attr.field_1c = tag;
    int32_t op = sub_0ca3500(&attr, fh, buf, size, offset);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "PwriteAsync", 0x46c,
                  "FIOS ran out of op handles!");
    *pOp = op;
    return 0;
}

// @func 0x00a49580
// Cancels an op (tail call into FIOS).
void Unk_FileSystem::sub_0a49580(int32_t op)
{
    sub_0ca13c0(op);
}

// @func 0x00a49590
// Waits for an op and returns its engine error code.
int Unk_FileSystem::sub_0a49590(int32_t op)
{
    return ErrFromFios(sub_0ca4d80(op));
}

// @func 0x00a495b0
// Polls an op.  When done: optional byte count, then the (immediate) wait result
// converted into *pErr (the wait is performed even when pErr is NULL).  When not
// done, notifies TU 1184.
bool Unk_FileSystem::sub_0a495b0(int32_t op, int *pErr, int64_t *pCount)
{
    bool done = sub_0ca4d40(op);
    if (done) {
        if (pCount)
            *pCount = sub_0ca52e0(op);
        int err = sub_0ca4d80(op);
        if (pErr)
            *pErr = ErrFromFios(err);
    } else {
        sub_0a5a480(NULL);
    }
    return done;
}

// @func 0x00a49620
void Unk_FileSystem::ReleaseOp(int32_t op)
{
    if (!op)
        return;
    RECON_ASSERT(sub_0ca4d40(op), "sceFiosOpIsDone(op)", s_file, "ReleaseOp", 0x4c4);
    sub_0ca4ea0(op);
    sub_0a5a480(NULL);
}

// @func 0x00a49690
// Seek.  Quirk kept: the new position is truncated to 32 bits and sign-extended
// before it is stored; FIOS errors are not reported (returns 0).
int Unk_FileSystem::sub_0a49690(int32_t fh, int64_t offset, int whence, int64_t *pPos)
{
    if (!fh)
        return 0x16;
    int pos = (int)sub_0cc8120(fh, offset, whence);
    if (pPos)
        *pPos = pos;
    return 0;
}

// @func 0x00a496d0
// Tell.  No callers.
int Unk_FileSystem::sub_0a496d0(int32_t fh, int64_t *pPos)
{
    if (!fh || !pPos)
        return 0x16;
    *pPos = sub_0cc8e30(fh);
    return 0;
}

// @func 0x00a49700
// File size by handle.
int Unk_FileSystem::sub_0a49700(int32_t fh, int64_t *pSize)
{
    if (!fh || !pSize)
        return 0x16;
    int64_t size = sub_0ca3b40(fh);
    if (size < 0)
        return ErrFromFios((int)size);
    *pSize = size;
    return 0;
}

// @func 0x00a49740
// Path of an open handle; 9 when FIOS has none.
int Unk_FileSystem::sub_0a49740(int32_t fh, const char **pPath)
{
    if (!fh || !pPath)
        return 0x16;
    *pPath = sub_0ca3af0(fh);
    return *pPath == NULL ? 9 : 0;
}

// @func 0x00a49890 sym=_ZL11sub_0a49890Pviii
// FIOS op callback installed by PrefetchAsync: on event 1 (INFERRED: completion)
// calls the completion function stored at attribute +0x20 with the op, then
// deletes the op.
static int sub_0a49890(void *ctx, int32_t op, int32_t event, int32_t err)
{
    (void)ctx;
    (void)err;
    if (event == 1) {
        Unk_PrefetchDoneFn fn = (Unk_PrefetchDoneFn)sub_0ca5100(op)->field_20;
        if (fn)
            fn(op);
        sub_0ca4ea0(op);
    }
    return 0;
}

// @func 0x00a49780
// Fire-and-forget read of [offset, offset + min(size, field_318)) into the
// scratch buffer field_320 (warms the FIOS caches, INFERRED); the op deletes
// itself in sub_0a49890.  Quirk kept: the path is resolved into a local buffer
// but the ORIGINAL path is passed to FIOS.
int Unk_FileSystem::PrefetchAsync(const char *path, int64_t offset, int64_t size,
                                  uint8_t priority, Unk_PrefetchDoneFn fn)
{
    char resolvedPath[0x400];
    Unk_FiosOpAttr attr = {};
    attr.field_18 = priority;
    attr.field_08 = sub_0a49890;
    attr.field_20 = (void *)fn;
    ResolvePath(path, resolvedPath, 0x3ff);
    attr.field_1c = 0xdb131401;
    int64_t length = field_318 <= size ? field_318 : size;
    int32_t op = sub_0ca4420(&attr, path, field_320, length, offset);
    RECON_ASSERTF(DebugCheckFiosOp(op), "DebugCheckFiosOp(op)", s_file, "PrefetchAsync", 0x523,
                  "FIOS ran out of op handles!");
    return 0;
}

// @func 0x00a498d0
// True when the first `size` bytes of `path` (as mapped by FIOS) are on the HDD
// according to libSceDiscMap, or when the question cannot be answered (gate
// sub_0791870() false, or the FIOS mapping fails).  The path is not resolved.
bool Unk_FileSystem::sub_0a498d0(const char *path, int64_t size)
{
    if (!sub_0791870())
        return true;
    Unk_FiosRangeRequest request;
    request.offset = 0;
    request.length = size;
    strlcpy(request.path, path, sizeof(request.path));
    Unk_FiosRangeRequest mapped;
    if (sub_0cc6850(NULL, &request, &mapped) != 0)
        return true;
    int onHdd = 0;
    return (sceDiscMapIsRequestOnHDD(mapped.path, mapped.offset, mapped.length, &onHdd) | onHdd) != 0;
}

// @func 0x00a49980
// No callers, no references.  INFERRED: signature.
bool sub_0a49980(void)
{
    return true;
}

// @func 0x00a49990
// No callers, no references.  INFERRED: signature.
bool sub_0a49990(void)
{
    return true;
}

// @func 0x00a499a0
// No callers, no references.  INFERRED: signature.
bool sub_0a499a0(void)
{
    return true;
}

// @func 0x00a499b0
// Text for an error code: the FIOS2 name when it has one, otherwise (the FIOS
// lookup returned "0x...") the kernel errno name, else the FIOS text.
const char *sub_0a499b0(int err)
{
    const char *name = sub_0cb9ba0(err, NULL, 0);
    if (!name || name[0] != '0' || name[1] != 'x')
        return name;
    switch (err) {
    case -1:  return "-EPERM";
    case -2:  return "-ENOENT";
    case -4:  return "-EINTR";
    case -5:  return "-EIO";
    case -6:  return "-ENXIO";
    case -9:  return "-EBADF";
    case -0xc: return "-ENOMEM";
    case -0xd: return "-EACCES";
    case -0xe: return "-EFAULT";
    case -0x11: return "-EEXIST";
    case -0x13: return "-ENODEV";
    case -0x14: return "-ENOTDIR";
    case -0x15: return "-EISDIR";
    case -0x16: return "-EINVAL";
    case -0x17: return "-ENFILE";
    case -0x18: return "-EMFILE";
    case -0x1c: return "-ENOSPC";
    case -0x1e: return "-EROFS";
    case -0x3c: return "-ETIMEDOUT";
    case -0x40: return "-EHOSTDOWN";
    case -0x5f: return "-ENOBLK (PlayGo chunk not downloaded)";
    case -0x60: return "-EICV (corrupt .pkg)";
    case -0x61: return "-ENOPLAYGOENT";
    case (int)0x80020001: return "SCE_KERNEL_ERROR_EPERM";
    case (int)0x80020002: return "SCE_KERNEL_ERROR_ENOENT";
    case (int)0x80020004: return "SCE_KERNEL_ERROR_EINTR";
    case (int)0x80020005: return "SCE_KERNEL_ERROR_EIO";
    case (int)0x80020006: return "SCE_KERNEL_ERROR_ENXIO";
    case (int)0x80020009: return "SCE_KERNEL_ERROR_EBADF";
    case (int)0x8002000c: return "SCE_KERNEL_ERROR_ENOMEM";
    case (int)0x8002000d: return "SCE_KERNEL_ERROR_EACCES";
    case (int)0x8002000e: return "SCE_KERNEL_ERROR_EFAULT";
    case (int)0x80020011: return "SCE_KERNEL_ERROR_EEXIST";
    case (int)0x80020013: return "SCE_KERNEL_ERROR_ENODEV";
    case (int)0x80020014: return "SCE_KERNEL_ERROR_ENOTDIR";
    case (int)0x80020015: return "SCE_KERNEL_ERROR_EISDIR";
    case (int)0x80020016: return "SCE_KERNEL_ERROR_EINVAL";
    case (int)0x80020017: return "SCE_KERNEL_ERROR_ENFILE";
    case (int)0x80020018: return "SCE_KERNEL_ERROR_EMFILE";
    case (int)0x8002001c: return "SCE_KERNEL_ERROR_ENOSPC";
    case (int)0x8002001e: return "SCE_KERNEL_ERROR_EROFS";
    case (int)0x8002003c: return "SCE_KERNEL_ERROR_ETIMEDOUT";
    case (int)0x8002005f: return "SCE_KERNEL_ERROR_ENOBLK (PlayGo chunk not downloaded)";
    case (int)0x80020060: return "SCE_KERNEL_ERROR_EICV (corrupt .pkg)";
    case (int)0x80020061: return "SCE_KERNEL_ERROR_ENOPLAYGOENT";
    default:
        return name;
    }
}
