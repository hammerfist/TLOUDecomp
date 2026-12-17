// Reconstruction of TU 1433 (0x0c1ea30..0x0c1ee00, 6 functions) by render-105.
// No source-path string (only the two per-TU helper copies have strings).  Contents: reading a
// whole file synchronously through the engine file system g_1743038.  It is a general file helper,
// not renderer code by itself, but all ten call sites of the two functions that are called are in
// ndlib/render (ingame-shaders.cpp, texture-mgr-base.cpp, tga-reader.cpp, ngen/material.cpp,
// ngen/json-mesh.cpp, ngen/json-dom.cpp).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/corelib-memory.h"   // sub_0c7d340, sub_0c81070
#include "unk/startup.h"          // Unk_AllocContext, sub_0c7d170
#include "unk/ndlib-io.h"         // Unk_FileSystem, Unk_FileStat, g_1743038
#include "unk/render.h"           // Unk_FileData, sub_0c1ed20, sub_0c1ecf0

// @func 0x00c1ea30 sym=_ZL11sub_0c1ea30PcmPKcz
// @func 0x00c1eaf0 sym=_ZL11sub_0c1eaf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1ea30, sub_0c1eaf0)

// @func 0x00c1ec10
// Size of a file, 0 on an error.  Only the low 32 bits of the 64-bit size are returned [V 0xc1ec6a];
// the signedness is open (no caller).  Original bug kept: the file stays open when the size
// cannot be read.
uint32_t sub_0c1ec10(const char* path)
{
    int32_t fh;
    if (g_1743038.sub_0a489b0(path, &fh, 0, 0) > 0)
        return 0;
    int64_t size = 0;
    if (g_1743038.sub_0a49700(fh, &size) > 0)
        return 0;
    g_1743038.sub_0a48ab0(fh);
    return (uint32_t)size;
}

// @func 0x00c1ec80
// Reads pData->m_08 bytes from the start of a file into the buffer pData->m_00 (no caller).
// Original bug kept: the file stays open when the read fails.
bool sub_0c1ec80(const Unk_FileData* pData, const char* path)
{
    int32_t fh;
    if (g_1743038.sub_0a489b0(path, &fh, 0, 0) > 0)
        return false;
    if (g_1743038.sub_0a48c00(fh, pData->m_00, (int64_t)pData->m_08, NULL, 0, 0) > 0)
        return false;
    g_1743038.sub_0a48ab0(fh);
    return true;
}

// @func 0x00c1ecf0
// Frees the data and clears the structure.
void sub_0c1ecf0(Unk_FileData* pData)
{
    if (pData->m_00)
        sub_0c81070(pData->m_00);
    pData->m_00 = NULL;
    pData->m_08 = 0;
}

// @func 0x00c1ed20
// Reads a whole file into a new[] buffer.  An empty file clears *pOut and returns false; the other
// failures leave *pOut alone.  Original bug kept: every failure after the open leaves the file open.
// The results of the two allocator queries are not used [V 0xc1ed74..0xc1ed84] (INFERRED: what is
// left of an assert on the current allocator, like the one in ngen/json-dom.cpp).
bool sub_0c1ed20(Unk_FileData* pOut, const char* path)
{
    int32_t fh;
    if (g_1743038.sub_0a489b0(path, &fh, 0, 0) > 0)
        return false;
    Unk_FileStat stat;
    if (g_1743038.sub_0a48b00(fh, &stat) > 0)
        return false;
    if (stat.field_00 == 0) {
        pOut->m_00 = NULL;
        pOut->m_08 = 0;
        return false;
    }
    sub_0c7d340();
    Unk_AllocContext ctx = { 5 };
    sub_0c7d170(&ctx);
    const uint64_t size = (uint64_t)stat.field_00;   // unsigned: no negative-count clamp before new[] [V 0xc1ed89]
    uint8_t* pData = new uint8_t[size];
    if (g_1743038.sub_0a48c00(fh, pData, (int64_t)size, NULL, 0, 0) > 0) {
        sub_0c81070(pData);
        return false;
    }
    g_1743038.sub_0a48ab0(fh);
    pOut->m_00 = pData;
    pOut->m_08 = (uint64_t)stat.field_00;
    return true;
}
