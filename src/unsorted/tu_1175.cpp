// TU 1175 (0xa4cb40..0xa4cefb, 8 functions).  Reconstructed by recon-io.
// No source-path string; placed by link order right after prefetch.cpp (TU 1174),
// inside the ndlib/io group.  File name UNRESOLVED.
//
// What it is: a small text-file writer on top of the file system object
// (Unk_FileWriter_a4cd20, unk/ndlib-io.h Section B): { Unk_FileSystem* m_pFs;
// int m_fh; }.  It opens with flags 0x241 (INFERRED: O_WRONLY|O_CREAT|O_TRUNC),
// formats with vsnprintf into a 0x1000-byte stack buffer and writes with the
// synchronous write of TU 1171.  Callers are debug dump / log code
// (0x6cbf20.., 0x808f90, 0xaee7c0).  Class and method names UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// @func 0x00a4cb40 sym=_ZL11sub_0a4cb40PcmPKcz
// @func 0x00a4cc00 sym=_ZL11sub_0a4cc00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4cb40, sub_0a4cc00)

// @func 0x00a4cd20 sym=_ZN21Unk_FileWriter_a4cd20C2EP14Unk_FileSystem
// @func 0x00a4cd30 sym=_ZN21Unk_FileWriter_a4cd20C1EP14Unk_FileSystem
// Two byte-identical copies: INFERRED base (C2) and complete (C1) constructor
// variants, in that order.
Unk_FileWriter_a4cd20::Unk_FileWriter_a4cd20(Unk_FileSystem *pFs)
    : m_pFs(pFs), m_fh(0)
{
}

// @func 0x00a4cd40
// Binds the writer to a file system and opens `path`.  An error result (> 0)
// clears the handle again.  Only one copy exists, so INFERRED: not a constructor.
void Unk_FileWriter_a4cd20::sub_0a4cd40(Unk_FileSystem *pFs, const char *path)
{
    m_pFs = pFs;
    m_fh = 0;
    if (pFs->sub_0a489b0(path, &m_fh, 0x241, false) > 0)
        m_fh = 0;
}

// @func 0x00a4cd80
// Closes the current file (if any) and opens `path` on the bound file system.
void Unk_FileWriter_a4cd20::sub_0a4cd80(const char *path)
{
    if (m_fh) {
        m_pFs->sub_0a48ab0(m_fh);
        m_fh = 0;
    }
    if (m_pFs->sub_0a489b0(path, &m_fh, 0x241, false) > 0)
        m_fh = 0;
}

// @func 0x00a4cde0
// Closes the current file (if any).
void Unk_FileWriter_a4cd20::sub_0a4cde0()
{
    if (m_fh) {
        m_pFs->sub_0a48ab0(m_fh);
        m_fh = 0;
    }
}

// @func 0x00a4ce10
// printf-style write; does nothing while no file is open.  The text is cut at
// 0xfff characters (buf[0xfff] = 0 unconditionally).
void Unk_FileWriter_a4cd20::sub_0a4ce10(const char *fmt, ...)
{
    if (!m_fh)
        return;
    // Q14: Declare the argument list first to match the stack layout.
    va_list args;
    char buf[0x1000];
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    buf[sizeof(buf) - 1] = 0;
    m_pFs->sub_0a48d30(m_fh, buf, strlen(buf), false);
}
