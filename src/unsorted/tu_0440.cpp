// TU 440 (0x412640..0x412731, 11 functions), source path unknown.
// Reconstruction by claude-opus.
//
// A static initialiser that looks up the script symbol 0x4360c988 into the global script
// pointer g_15200c8, and ten empty stubs (no callers or table references found, so their
// signatures are placeholders: 'xor eax, eax' ones return an int-sized 0).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"        // U8..U64, StringId32
#include "unk/state-script.h"   // Unk_ScriptPointer, sub_002e8f0

extern Unk_ScriptPointer g_15200c8;

static inline Unk_ScriptPointer Unk_MakeScriptPointer(StringId32 id)
{
    Unk_ScriptPointer p;
    p.m_ptr = NULL;
    p.m_loadCount = -1;
    p.m_id = id;
    p.m_pInfo = NULL;
    sub_002e8f0(&p);
    return p;
}

// @func 0x00412640
void sub_0412640() {}

// @func 0x00412650 sym=_GLOBAL__sub_I_tu_0440.cpp
// Static initialiser of g_15200c8 (symbol 0x4360c988).
static struct Unk_Init440
{
    Unk_Init440()
    {
        Unk_ScriptPointer p = Unk_MakeScriptPointer(0x4360c988);
        // Q14: member-wise copy (four scalar loads/stores, not one block copy) in the
        // order of the original stores.
        g_15200c8.m_ptr = p.m_ptr;
        g_15200c8.m_id = p.m_id;
        g_15200c8.m_pInfo = p.m_pInfo;
        g_15200c8.m_loadCount = p.m_loadCount;
    }
} s_init440;

// @func 0x004126b0
U32 sub_04126b0() { return 0; }

// @func 0x004126c0
void sub_04126c0() {}

// @func 0x004126d0
U32 sub_04126d0() { return 0; }

// @func 0x004126e0
U32 sub_04126e0() { return 0; }

// @func 0x004126f0
U32 sub_04126f0() { return 0; }

// @func 0x00412700
void sub_0412700() {}

// @func 0x00412710
U32 sub_0412710() { return 0; }

// @func 0x00412720
void sub_0412720() {}

// @func 0x00412730
void sub_0412730() {}
