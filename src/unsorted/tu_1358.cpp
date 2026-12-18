// Reconstruction of TU 1358 (0xba8e90..0xba9a2a, 18 functions): a text printer that keeps a
// character buffer and positions text by prefixing it with newlines and spaces.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1357
// (ndlib/render/util/screen-shot-tga.cpp) and TU 1359 (no path).  db/curated/tu_modules.csv
// gives ndlib/render/util (neighbour interpolation).  The file name stays tu_1358.cpp
// (src/unsorted/AGENTS.md); the class names below are file-local Unk_ names.
//
// What the code does [V]:
//   * Base class (vtable 0x14f2228): constructor 0xba9070, destructors 0xba90a0 / 0xba90e0, and a
//     pure virtual slot 2 (__cxa_pure_virtual) called as Draw(this, &m_color) whenever the buffer
//     holds text.
//   * Two derived classes (vtables 0x14f2250 and 0x14f2278) whose Draw is an empty function
//     (0xba96f0 / 0xba9890) and whose destructors call End() first.  0x8751d0 builds the first
//     one on the stack.
//   * gamelib/state-script/ss-manager.cpp calls 0xba91c0 / 0xba9400 / 0xba9640 on g_1642700 (its
//     Unk_SsTextPrinter view; +0x48 and +0x4d agree with the layout here).  Note: 0xba91c0 is
//     variadic (printf style, va_list built from rcx..r9); ss-manager.cpp declares it with three
//     fixed parameters, which is call-compatible for a text without format directives.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/corelib-memory.h"   // startup.h: Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/nd-tu-statics.h"

// @func 0x00ba8e90 sym=_ZL11sub_0ba8e90PcmPKcz
// @func 0x00ba8f50 sym=_ZL11sub_0ba8f50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba8e90, sub_0ba8f50)

class Unk_T1358TextPrinter
{
public:
    Unk_T1358TextPrinter();
    virtual ~Unk_T1358TextPrinter();
    virtual void Draw(const float* rgba) = 0;   // slot 2, args (this, &m_color) [V 0xba941c]

    void Begin(const float* pRect, uint32_t size);
    void Printf(const float* rgba, const char* fmt, ...);
    void VPrintf(const float* rgba, const char* fmt, va_list args);
    void Flush();
    void SetPos(uint32_t column, uint32_t line);
    void Move(int32_t dColumn, int32_t dLine);
    void End();

    uint8_t  pad_08[8];  // +0x08 untouched by the constructor
    float    m_10[4];     // +0x10 copied from Begin's second argument; role UNRESOLVED
    float    m_color[4];  // +0x20 colour of the buffered text (Draw argument)
    char*    m_pBuf;      // +0x30
    uint32_t m_cap;       // +0x38 buffer size - 1
    uint32_t m_column;    // +0x3c spaces written after a flush
    uint32_t m_line;      // +0x40 newlines written after a flush
    uint32_t m_maxLine;   // +0x44 largest m_line seen
    float    m_48;        // +0x48 1.0f; ss-manager.cpp sets it [V]
    bool     m_active;    // +0x4c set by Begin, cleared by End
    uint8_t  m_4d;        // +0x4d ss-manager.cpp sets it [V]
};
static_assert(__builtin_offsetof(Unk_T1358TextPrinter, m_48) == 0x48, "text scale");

// Inlined into every caller: draws what is buffered, then refills the buffer with m_line
// newlines and m_column spaces (bounded by the capacity) [V 0xba9400].
static inline void Tp_FlushBody(Unk_T1358TextPrinter* t)
{
    if (t->m_pBuf[0] != 0)
        t->Draw(t->m_color);
    char* p = t->m_pBuf;
    for (uint32_t i = 0; i < t->m_line && (int64_t)(p - t->m_pBuf) < (int64_t)t->m_cap; i++)
        *p++ = '\n';
    for (uint32_t i = 0; i < t->m_column && (int64_t)(p - t->m_pBuf) < (int64_t)t->m_cap; i++)
        *p++ = ' ';
    *p = 0;
}

// @func 0x00ba9070
Unk_T1358TextPrinter::Unk_T1358TextPrinter()
{
    memset(m_10, 0, sizeof(m_10));
    memset(m_color, 0, sizeof(m_color));
    m_pBuf = NULL;
    m_cap = 0;
    m_column = 0;
    m_line = 0;
    m_maxLine = 0;
    m_48 = 1.0f;
    m_active = false;
    m_4d = 0;
}

// @func 0x00ba90a0 sym=_ZN20Unk_T1358TextPrinterD2Ev
// @func 0x00ba90e0 sym=_ZN20Unk_T1358TextPrinterD0Ev
Unk_T1358TextPrinter::~Unk_T1358TextPrinter()
{
    if (m_pBuf != NULL) {
        delete[] m_pBuf;
        // The destructor clears the pointer after the delete [V 0xba90a0]; the deleting
        // destructor drops the store before operator delete [V 0xba90e0].
        m_pBuf = NULL;
    }
}

// @func 0x00ba9120
void Unk_T1358TextPrinter::Begin(const float* pRect, uint32_t size)
{
    m_active = true;
    const uint32_t cap = size - 1;
    memcpy(m_10, pRect, sizeof(m_10));
    memset(m_color, 0, sizeof(m_color));
    if (m_pBuf == NULL || cap > m_cap) {
        Unk_AllocContext ctx = { 8 };
        PushAllocator(&ctx, "", 0, "");
        if (m_pBuf != NULL)
            delete[] m_pBuf;
        m_pBuf = new char[size];
        m_cap = cap;
        PopAllocator();
    }
    if (m_pBuf != NULL)
        m_pBuf[0] = 0;
    m_maxLine = 0;
    m_column = 0;
    m_line = 0;
}

// @func 0x00ba91c0
void Unk_T1358TextPrinter::Printf(const float* rgba, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    VPrintf(rgba, fmt, args);
    va_end(args);
}

// @func 0x00ba9250
// A colour change flushes the buffered text first.  The new text is appended; then m_line is
// recounted over the whole buffer (prefix newlines included) and m_column becomes the length of
// the last line.
void Unk_T1358TextPrinter::VPrintf(const float* rgba, const char* fmt, va_list args)
{
    if (rgba[0] != m_color[0] || rgba[1] != m_color[1] || rgba[2] != m_color[2] || rgba[3] != m_color[3]) {
        Tp_FlushBody(this);
        memcpy(m_color, rgba, sizeof(m_color));
    }
    if (fmt == NULL)
        return;
    const size_t len = strlen(m_pBuf);
    vsnprintf(m_pBuf + len, m_cap - (uint32_t)len, fmt, args);
    m_pBuf[m_cap] = 0;
    m_line = 0;
    const char* pLastNl = NULL;
    const char* p = m_pBuf;
    for (; *p != 0; p++) {
        if (*p == '\n') {
            m_line++;
            pLastNl = p;
        }
    }
    if (m_line > m_maxLine)
        m_maxLine = m_line;
    m_column = pLastNl != NULL ? (uint32_t)(p - 1 - pLastNl) : (uint32_t)(p - m_pBuf);
}

// @func 0x00ba9400
void Unk_T1358TextPrinter::Flush()
{
    Tp_FlushBody(this);
}

// @func 0x00ba94a0
void Unk_T1358TextPrinter::SetPos(uint32_t column, uint32_t line)
{
    if (m_column == column && m_line == line)
        return;
    m_column = column;
    m_line = line;
    if (m_maxLine < line)
        m_maxLine = line;
    Tp_FlushBody(this);
}

// @func 0x00ba9570
// Moves relative to the current position, clamping each coordinate at 0.
void Unk_T1358TextPrinter::Move(int32_t dColumn, int32_t dLine)
{
    if (dColumn == 0 && dLine == 0)
        return;
    int32_t c = (int32_t)m_column + dColumn;
    m_column = c < 0 ? 0 : (uint32_t)c;
    int32_t l = (int32_t)m_line + dLine;
    m_line = l < 0 ? 0 : (uint32_t)l;
    if (m_line > m_maxLine)
        m_maxLine = m_line;
    Tp_FlushBody(this);
}

// @func 0x00ba9640
void Unk_T1358TextPrinter::End()
{
    if (!m_active)
        return;
    Tp_FlushBody(this);
    m_active = false;
}

// First derived printer (vtable 0x14f2250); Draw does nothing in this build.
class Unk_T1358TextPrinterA : public Unk_T1358TextPrinter
{
public:
    virtual ~Unk_T1358TextPrinterA();
    virtual void Draw(const float* rgba);
};

// @func 0x00ba96f0
void Unk_T1358TextPrinterA::Draw(const float*)
{
}

// @func 0x00ba9700 sym=_ZN21Unk_T1358TextPrinterAD2Ev
// @func 0x00ba97d0 sym=_ZN21Unk_T1358TextPrinterAD0Ev
Unk_T1358TextPrinterA::~Unk_T1358TextPrinterA()
{
    End();
}

// Second derived printer (vtable 0x14f2278); same code as the first.
class Unk_T1358TextPrinterB : public Unk_T1358TextPrinter
{
public:
    virtual ~Unk_T1358TextPrinterB();
    virtual void Draw(const float* rgba);
};

// @func 0x00ba9890
void Unk_T1358TextPrinterB::Draw(const float*)
{
}

// @func 0x00ba98a0 sym=_ZN21Unk_T1358TextPrinterBD2Ev
// @func 0x00ba9970 sym=_ZN21Unk_T1358TextPrinterBD0Ev
Unk_T1358TextPrinterB::~Unk_T1358TextPrinterB()
{
    End();
}
