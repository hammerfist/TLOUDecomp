// ss-file.cpp
//
// TU 977, 9 functions, 0x0095b370 .. 0x0095b7bb.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-file.cpp
//
// What it is: SsSourceFile, the source text of a state script loaded for the debug
// display ("%s/../../../%s" first, then "%s/script-src/%s"), split into lines in
// place; plus three small helpers that the image keeps in this TU (frame-counter
// reads and a "/script/" path trimmer).
//
// Names with image evidence: SsSourceFile, m_pPath and Load (assert text and
// __FUNCTION__ in 0x95b410).  Everything else is sub_ / INFERRED.
// Shared declarations: src/include/unk/state-script.h (section TU 977).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"       // g_1524a70, sub_0c812c0, Unk_AllocContext
#include "unk/state-script.h"
#include "unk/ndlib-io.h"     // Unk_FileStat

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-file.cpp";

// file-system-fios2.cpp (same declarations as script-module.cpp where they exist)
int  sub_0a489b0(void* fs, const char* path, uint32_t* handle, int mode, int a4);   // open
int  sub_0a48ab0(void* fs, uint32_t handle);                                        // close
int  sub_0a48b00(void* fs, uint32_t handle, Unk_FileStat* pStat);                   // fstat: 0x50-byte record, size at +0
int  sub_0a48c00(void* fs, uint32_t handle, void* buf, uint64_t size, uint64_t* read,
                 void* a5, int a6);                                                 // read
void sub_0c81070(void* p);                                                          // operator delete[]

// File system object (qword at g_1524a70 + 0x28 = 0x1524a98).  INFERRED helper.
static inline void* Unk_SsFileSystem() { return *(void* const*)((const U8*)&g_1524a70 + 0x28); }
// Directory strings inside the object at g_1524a70.field_00.
static inline const char* Unk_SsConfigString(U32 offset) { return (const char*)g_1524a70.field_00 + offset; }
// Frame counter (dword +0x58 of g_1524a70.field_18), as in ss-manager.cpp.
static inline I32 Unk_SsFrame() { return *(const I32*)((const U8*)g_1524a70.field_18 + 0x58); }

// @func 0x0095b370
void sub_095b370(SsSourceFile* p)
{
    p->field_00 = 0;
    p->m_pPath = NULL;
    p->m_pText = NULL;
    p->m_pLines = NULL;
    p->m_numLines = 0;
}

// @func 0x0095b390
void sub_095b390(SsSourceFile* p)
{
    if (p->m_pLines)
        sub_0c81070(p->m_pLines);
    if (p->m_pPath)
        sub_0c81070(p->m_pPath);
    p->m_pPath = NULL;
    p->m_pText = NULL;
    p->m_pLines = NULL;
}

// @func 0x0095b3d0
void sub_095b3d0(SsSourceFile* p)
{
    if (p->m_pLines)
        sub_0c81070(p->m_pLines);
    if (p->m_pPath)
        sub_0c81070(p->m_pPath);
    p->m_pPath = NULL;
    p->m_pText = NULL;
    p->m_pLines = NULL;
}

// @func 0x0095b410
// Load the file `name` (relative to two roots), keep "name\0text\0" in one block and
// build the line table.  The last line is stored only when it ends with a line
// break (as compiled).
bool SsSourceFile::Load(const char* name)
{
    RECON_ASSERT(m_pPath == NULL && "Attempt to Load() an SsSourceFile more than once",
                 "m_pPath == NULL && \"Attempt to Load() an SsSourceFile more than once\"", s_file, "Load", 0x35);
    if (name != NULL && *name != 0) {
        char path[0x100];
        sprintf(path, "%s/../../../%s", Unk_SsConfigString(0x2a18), name);
        uint32_t fd = 0;
        sub_0a489b0(Unk_SsFileSystem(), path, &fd, 0, 0);
        if (fd == 0) {
            sprintf(path, "%s/script-src/%s", Unk_SsConfigString(0x1598), name);
            sub_0a489b0(Unk_SsFileSystem(), path, &fd, 0, 0);
        }
        if (fd != 0) {
            Unk_FileStat stat;
            sub_0a48b00(Unk_SsFileSystem(), fd, &stat);
            const uint64_t size = (uint64_t)stat.field_00;
            const U32 len = (U32)strlen(name);
            Unk_AllocContext ctx = { 8 };
            m_pPath = (char*)sub_0c812c0(size + 1 + len + 1, &ctx, 1);
            if (m_pPath != NULL) {
                strncpy(m_pPath, name, len);
                m_pPath[len] = 0;
                m_pText = m_pPath + (len + 1);
                uint64_t read;
                sub_0a48c00(Unk_SsFileSystem(), fd, m_pText, size, &read, NULL, 0);
                m_pText[read] = 0;
                sub_0a48ab0(Unk_SsFileSystem(), fd);

                U32 numLines = 0;
                for (const char* c = m_pText; *c != 0; ++c) {
                    if (*c == '\n') {
                        ++numLines;
                    } else if (*c == '\r') {
                        if (c[1] == '\n')
                            ++c;
                        ++numLines;
                    }
                }
                Unk_AllocContext ctx2 = { 8 };
                m_pLines = (char**)sub_0c812c0((U64)numLines * 8, &ctx2, 4);
                if (m_pLines != NULL) {
                    m_numLines = 0;
                    char* line = m_pText;
                    char* c = line;
                    for (;;) {
                        if (*c == 0) {
                            m_numLines = numLines;
                            return true;
                        }
                        if (*c == '\n') {
                            *c = 0;
                            ++c;
                        } else if (*c == '\r') {
                            *c = 0;
                            c += (c[1] == '\n') ? 2 : 1;
                        } else {
                            ++c;
                            continue;
                        }
                        m_pLines[m_numLines++] = line;
                        line = c;
                    }
                }
            }
        }
    }
    if (m_pLines)
        sub_0c81070(m_pLines);
    if (m_pPath)
        sub_0c81070(m_pPath);
    m_pPath = NULL;
    m_pText = NULL;
    m_pLines = NULL;
    return false;
}

// @func 0x0095b700
const char* sub_095b700(const SsSourceFile* p, int line)
{
    if (line > 0 && line <= (int)p->m_numLines)
        return p->m_pLines[line - 1];
    return NULL;
}

// @func 0x0095b720
// INFERRED: current frame counter, returned through a hidden pointer.
Unk_ProcessFrames sub_095b720()
{
    Unk_ProcessFrames f;
    f.m_value = Unk_SsFrame();
    return f;
}

// @func 0x0095b740
// INFERRED: frames elapsed since *pSince.
Unk_ProcessFrames sub_095b740(const Unk_ProcessFrames* pSince)
{
    Unk_ProcessFrames f;
    f.m_value = Unk_SsFrame() - pSince->m_value;
    return f;
}

// @func 0x0095b760
const char* sub_095b760(const char* path)
{
    const char* s = strstr(path, "/script/");
    return s ? s + 8 : path;
}

// @func 0x0095b790
const char* sub_095b790(const SsSourceFile* p)
{
    const char* s = strstr(p->m_pPath, "/script/");
    return s ? s + 8 : p->m_pPath;
}
