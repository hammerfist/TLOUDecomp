// Provisional declarations for the statically linked FIOS2 library code that the
// engine's file-system-fios2.cpp (TU 1171) calls.  NOT a Sony header.
//
// FIOS2 is SDK library code linked into the eboot (TUs ~1544-1565, no source path;
// see docs/platform/bundled-modules.md "How the eboot reaches FIOS2").  It is
// declared here, never reconstructed.  All functions keep their placeholder
// names; the DB names of these library functions are not set from this header.
//
// Prototypes are INFERRED from the register usage at the TU 1171 call sites (and
// `tlou.py abi`).  "Trace string" = the callee's own FIOS2 API trace string
// ('%s fios2/%-5s 0x%08llx %s%s ...' followed by the API name), which names the
// public FIOS2 function the callee implements (probable public name, strong).
// "No string" = role inferred from behaviour only (weak).
//
// Struct types are placeholders (Unk_*) with only the offsets the engine touches.
#pragma once

#include <stddef.h>
#include <stdint.h>

// Operation attribute block passed by pointer as the first argument of the
// FIOS2 calls (0x30 bytes: the engine zeroes 0x30 bytes before filling it).
typedef int (*Unk_FiosOpCallback)(void *ctx, int32_t op, int32_t event, int32_t err);
struct Unk_FiosOpAttr {
    int64_t            field_00;   // +0x00 always 0 in TU 1171
    Unk_FiosOpCallback field_08;   // +0x08 op callback (PrefetchAsync: sub_0a49890) [V]
    int64_t            field_10;   // +0x10 file/dir handle, sign-extended (only when non-zero) [V]
                                   //       INFERRED: callback context slot used as a debug tag
    uint32_t           field_18;   // +0x18 priority byte (bool argument) or 0x80000 (archive mount) [V]
    uint32_t           field_1c;   // +0x1c 0xdb13XXYY call-site tag written by every engine call [V]
    void              *field_20;   // +0x20 PrefetchAsync: completion function called by the callback [V]
    void              *field_28;   // +0x28 always 0
};

// 16-byte buffer descriptor passed BY VALUE (two integer registers) [V].
struct Unk_FiosBuffer {
    void   *ptr;     // +0x00
    int64_t length;  // +0x08
};

// Open parameters (0x18 bytes, zeroed, then the flags word written) [V].
struct Unk_FiosOpenParams {
    uint32_t field_00;   // +0x00 open flags: 1 read, 2 write, 3 read/write | 4 | 8 | 0x10 (see sub_0a489b0)
    uint32_t field_04;
    uint64_t field_08;
    uint64_t field_10;
};

// Stat record filled by the stat calls (0x50 bytes of stack in the callers).
struct Unk_FiosStat {
    int64_t  field_00;   // +0x00 copied as is (INFERRED: file size)
    uint64_t field_08;   // +0x08 } three 64-bit values divided by 1e9 by the engine
    uint64_t field_10;   // +0x10 }   (INFERRED: nanosecond time stamps)
    uint64_t field_18;   // +0x18 }
    uint64_t field_20;   // +0x20 not read
    uint64_t field_28;   // +0x28 copied
    uint64_t field_30;   // +0x30 copied
    uint64_t field_38;   // +0x38 not read
    uint64_t field_40;   // +0x40 not read
    uint64_t field_48;   // +0x48 copied
};

// Directory entry filled by sub_0cc8500 (0x418 bytes, memset by the caller).
struct Unk_FiosDirEntry {
    uint64_t field_00;   // +0x000 copied
    uint32_t field_08;   // +0x008 not read
    uint16_t field_0c;   // +0x00c copied
    uint16_t field_0e;   // +0x00e copied
    uint16_t field_10;   // +0x010 copied
    uint8_t  pad_12[6];
    char     name[0x400];// +0x018 copied with strlcpy(.., 0x100)
};

// In/out record of sub_0cc6850 (0x410 bytes) [V].
struct Unk_FiosRangeRequest {
    int64_t offset;      // +0x000
    int64_t length;      // +0x008
    char    path[0x400]; // +0x010
};

// --- path-based, synchronous (TU 1565) -------------------------------------
bool    sub_0cc6620(const Unk_FiosOpAttr *attr, const char *path);   // trace string: sceFiosExistsSync
int     sub_0cc6aa0(const Unk_FiosOpAttr *attr, const char *path);   // trace string: sceFiosDeleteSync
int     sub_0cc6520(const Unk_FiosOpAttr *attr, const char *path);   // no string; tail-calls sub_0cc6420
                                                                     //   (trace string sceFiosDirectoryCreateWithModeSync) with mode -1
                                                                     //   => probable sceFiosDirectoryCreateSync
int     sub_0cc6530(const Unk_FiosOpAttr *attr, const char *path);   // trace string: sceFiosDirectoryDeleteSync
bool    sub_0cc62e0(const Unk_FiosOpAttr *attr, const char *path);   // trace string: sceFiosDirectoryExistsSync
int     sub_0cc68e0(const Unk_FiosOpAttr *attr, const char *path, Unk_FiosStat *pStat); // trace string: sceFiosStatSync
int     sub_0cc7180(const Unk_FiosOpAttr *attr, int32_t *pFh, const char *path,
                    const Unk_FiosOpenParams *params);               // no string; tail-calls sub_0cc6fe0
                                                                     //   (trace string sceFiosFHOpenWithModeSync) with mode -1
                                                                     //   => probable sceFiosFHOpenSync
int     sub_0cc6850(const Unk_FiosOpAttr *attr, const Unk_FiosRangeRequest *in,
                    Unk_FiosRangeRequest *out);                      // no string; UNRESOLVED: resolves a
                                                                     //   (path, offset, length) through the FIOS2 media layers

// --- directory handles -------------------------------------------------------
int32_t sub_0ca1b60(const Unk_FiosOpAttr *attr, int32_t *pDh, const char *path,
                    Unk_FiosBuffer buf);                             // trace string: sceFiosDHOpen (returns op)
int     sub_0cc83a0(const Unk_FiosOpAttr *attr, int32_t *pDh, const char *path,
                    Unk_FiosBuffer buf);                             // trace string: sceFiosDHOpenSync
int     sub_0cc8650(const Unk_FiosOpAttr *attr, int32_t dh);         // trace string: sceFiosDHCloseSync
int     sub_0cc8500(const Unk_FiosOpAttr *attr, int32_t dh, Unk_FiosDirEntry *pEntry); // trace string: sceFiosDHReadSync

// --- archives ----------------------------------------------------------------
int64_t sub_0cc8ad0(const Unk_FiosOpAttr *attr, const char *path,
                    const Unk_FiosOpenParams *params);               // trace string: sceFiosArchiveGetMountBufferSizeSync
int     sub_0cc8bc0(const Unk_FiosOpAttr *attr, int32_t *pFh, const char *archivePath,
                    const char *mountPoint, Unk_FiosBuffer mountBuffer,
                    const Unk_FiosOpenParams *params);               // trace string: sceFiosArchiveMountSync
int     sub_0cc8cf0(const Unk_FiosOpAttr *attr, int32_t fh);         // trace string: sceFiosArchiveUnmountSync

// --- file handles, synchronous -----------------------------------------------
int     sub_0cc8260(const Unk_FiosOpAttr *attr, int32_t fh);         // trace string: sceFiosFHCloseSync
int     sub_0cc7190(const Unk_FiosOpAttr *attr, int32_t fh, Unk_FiosStat *pStat); // trace string: sceFiosFHStatSync
int64_t sub_0cc75a0(const Unk_FiosOpAttr *attr, int32_t fh, void *buf, int64_t length);        // trace string: sceFiosFHReadSync
int64_t sub_0cc7b40(const Unk_FiosOpAttr *attr, int32_t fh, void *buf, int64_t length,
                    int64_t offset);                                 // trace string: sceFiosFHPreadSync
int64_t sub_0cc76f0(const Unk_FiosOpAttr *attr, int32_t fh, const void *buf, int64_t length);  // trace string: sceFiosFHWriteSync
int64_t sub_0cc7ca0(const Unk_FiosOpAttr *attr, int32_t fh, const void *buf, int64_t length,
                    int64_t offset);                                 // trace string: sceFiosFHPwriteSync
int64_t sub_0cc8120(int32_t fh, int64_t offset, int whence);         // trace string: sceFiosFHSeek
int64_t sub_0cc8e30(int32_t fh);                                     // no string; returns the handle's
                                                                     //   current offset => probable sceFiosFHTell
int64_t sub_0ca3b40(int32_t fh);                                     // trace string: sceFiosFHGetSize
const char *sub_0ca3af0(int32_t fh);                                 // no string; returns a string pointer
                                                                     //   from the handle record => probable sceFiosFHGetPath

// --- asynchronous (return an op handle; 0 = no op available) -----------------
int32_t sub_0ca3fe0(const Unk_FiosOpAttr *attr, const char *path, bool *pExists);     // trace string: sceFiosExists
int32_t sub_0ca40c0(const Unk_FiosOpAttr *attr, const char *path, Unk_FiosStat *pStat); // trace string: sceFiosStat
int32_t sub_0ca2530(const Unk_FiosOpAttr *attr, int32_t *pFh, const char *path,
                    const Unk_FiosOpenParams *params);               // trace string: sceFiosFHOpen
int32_t sub_0ca3980(const Unk_FiosOpAttr *attr, int32_t fh);         // trace string: sceFiosFHClose
int32_t sub_0ca25e0(const Unk_FiosOpAttr *attr, int32_t fh, Unk_FiosStat *pStat);     // trace string: sceFiosFHStat
int32_t sub_0ca2c90(const Unk_FiosOpAttr *attr, int32_t fh, void *buf, int64_t length);          // trace string: sceFiosFHRead
int32_t sub_0ca3340(const Unk_FiosOpAttr *attr, int32_t fh, void *buf, int64_t length,
                    int64_t offset);                                 // trace string: sceFiosFHPread
int32_t sub_0ca2e80(const Unk_FiosOpAttr *attr, int32_t fh, const void *buf, int64_t length);    // trace string: sceFiosFHWrite
int32_t sub_0ca3500(const Unk_FiosOpAttr *attr, int32_t fh, const void *buf, int64_t length,
                    int64_t offset);                                 // trace string: sceFiosFHPwrite
int32_t sub_0ca4420(const Unk_FiosOpAttr *attr, const char *path, void *buf, int64_t length,
                    int64_t offset);                                 // trace string: sceFiosFileRead

// --- op handles (TU 1544) ----------------------------------------------------
bool    sub_0ca4d40(int32_t op);   // asserted as 'sceFiosOpIsDone(op)' in ReleaseOp (0xa49620) right
                                   //   before the call => probable sceFiosOpIsDone
int     sub_0ca4d80(int32_t op);   // no string; waits unless done, returns the op's error word (+0xb0)
                                   //   => probable sceFiosOpWait
void    sub_0ca4ea0(int32_t op);   // own message 'sceFiosOpDelete: called with an invalid op' => sceFiosOpDelete
int64_t sub_0ca52e0(int32_t op);   // no string; returns the op's +0xa0 count => probable sceFiosOpGetActualCount
void    sub_0ca13c0(int32_t op);   // no string; stores 0x80820012 into the op and wakes it
                                   //   => probable sceFiosOpCancel
const Unk_FiosOpAttr *sub_0ca5100(int32_t op);   // no string; returns &op->+0xc0 => probable sceFiosOpGetAttr

// --- misc --------------------------------------------------------------------
const char *sub_0cb9ba0(int err, char *buf, size_t bufSize);   // TU 1558: error-code name lookup over the
                                                               //   SCE_FIOS_ERROR_* string table; returns a
                                                               //   "0x..." text for unknown codes (INFERRED)

// libSceDiscMap import (name verified by NID hash, tlou.py nids).  Prototype INFERRED
// from the single call site (0xa49958): path, offset, length, int out-flag.
extern "C" int sceDiscMapIsRequestOnHDD(const char *path, uint64_t offset, uint64_t length,
                                        int *pResult);

// =============================================================================
// Section C block (recon-io helper: file-system-ps4.cpp, TU 1184).  Same rules
// as above: placeholder names, prototypes INFERRED from the TU 1184 call sites.
// =============================================================================
// Initialisation parameter block passed to sub_0ca0430 (0x98 bytes on the caller's
// stack, copied from a .rodata template at 0x1164100 and then patched).  Only the
// offsets the engine writes are named.
struct Unk_FiosParams {
    uint32_t       field_00;     // +0x00 [V] 0x01000130 (INFERRED: initialized:1, paramsSize 0x98, pathMax 0x100 bit-fields)
    uint32_t       field_04;     // +0x04 [V] 0
    uint8_t        pad_08[0x11];
    uint8_t        field_19;     // +0x19 [V] 2
    uint8_t        pad_1a[0x16];
    Unk_FiosBuffer field_30;     // +0x30 [V] 0x80000 bytes, align 0x10
    Unk_FiosBuffer field_40;     // +0x40 [V] 0x8000 bytes
    Unk_FiosBuffer field_50;     // +0x50 [V] 0x8000 bytes
    Unk_FiosBuffer field_60;     // +0x60 [V] 0x80000 bytes, align 0x80
    uint8_t        pad_70[0x18];
    uint8_t        field_88[0x10];  // +0x88 [V] copied from .rodata 0x1163fe0
};
// Context records handed to sub_0ca5930 (they live in .data of TU 1184).
struct Unk_FiosRamCacheContext {     // 0x48 bytes
    uint64_t field_00;        // +0x00 [V] 0x48 (INFERRED: structure size)
    uint64_t field_08;        // +0x08 [V] set before each add: 0x1f80800, 0x200080000, 0x300080000
    uint64_t field_10;        // +0x10 [V] cache size (0x10000 in .data; 0x80000/0x100000 set)
    void    *field_18;        // +0x18 [V] cache memory
    const char *field_20;     // +0x20 [V] path (a stack buffer of the caller)
    uint64_t field_28;        // +0x28 [V] 0
    uint8_t  pad_30[0x18];
};
struct Unk_FiosPsarcContext {        // 0x38 bytes
    uint64_t field_00;        // +0x00 [V] 0x38 (INFERRED: structure size)
    uint64_t field_08;        // +0x08 [V] set to 0x4000000 before the add
    void    *field_10;        // +0x10 [V] work buffer (0x40000 bytes, align 0x80)
    uint64_t field_18;        // +0x18 [V] 1
    uint8_t  pad_20[0x18];
};
typedef int (*Unk_FiosIOFilterFn)(void *a1, int a2, void *a3);
int  sub_0ca0430(const Unk_FiosParams *params);                       // trace string: sceFiosInitialize
void sub_0ca0a00(void);                                               // trace string: sceFiosTerminate
int  sub_0ca5930(int index, Unk_FiosIOFilterFn fn, void *context);   // trace string: sceFiosIOFilterAdd
int  sub_0cb8dc0(void *a1, int a2, void *a3);   // own messages name SceFiosRamCacheContext => probable RAM-cache filter
int  sub_0cae560(void *a1, int a2, void *a3);   // own messages name SceFiosPsarcDearchiverContext => probable PSARC dearchiver filter
