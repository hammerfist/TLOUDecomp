// shared/src/ailib/agent/ai-character-snapshot.cpp (TU 692, 0x6d21e0..0x6d27d0, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// AiCharacterSnapshot: the process snapshot of an AI character (type record g_1615080,
// 0x6e0 bytes, parent "CharacterSnapshot").  RefreshSnapshot (0x6d2290) copies the
// character's state into it and is not reconstructed yet.
//
// Names with image evidence: AiCharacterSnapshot, CharacterSnapshot (type names passed to
// the type registration), RefreshSnapshot (assert function name).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // ProcessSnapshot, sub_0beb8e0, StringToStringId, __cxa_atexit
#include "unk/ndlib-util.h"   // Unk_TypeRecord

extern Unk_TypeRecord g_1615080;   // AiCharacterSnapshot type record

class AiCharacterSnapshot : public ProcessSnapshot
{
public:
    virtual void vf_08(I64 delta, uintptr_t lo, uintptr_t hi);

    U8    pad_58[0x280];
    void* m_2d8;    // +0x2d8 relocatable pointers [V]
    void* m_2e0;    // +0x2e0
    void* m_2e8;    // +0x2e8
    void* m_2f0;    // +0x2f0
};

// In-range pointer relocation (see the relocate idiom in docs/toolchain.md).
#define UNK_RELOCATE(field)                                         \
    {                                                               \
        char* q = (char*)(field);                                   \
        if (q < (char*)hi && q >= (char*)lo && q)                   \
            (field) = (void*)(q + delta);                           \
    }

// @func 0x006d21e0
// Slot 1 (relocate): the base snapshot, then four pointers.  Shared by two vtables.
void AiCharacterSnapshot::vf_08(I64 delta, uintptr_t lo, uintptr_t hi)
{
    ProcessSnapshot::vf_08(delta, lo, hi);
    UNK_RELOCATE(m_2d8);
    UNK_RELOCATE(m_2e0);
    UNK_RELOCATE(m_2e8);
    UNK_RELOCATE(m_2f0);
}

// Is-a test written with the byte offset the image computes ((index >> 3) & ~7).
static inline bool Unk_IsA(const void* pRecord, const Unk_TypeRecord* pClass)
{
    U64 index = pClass->m_index;
    U64 word = *(const U64*)((const U8*)pRecord + 0x20 + ((index >> 3) & 0x1ffffff8));
    return (word >> (index & 63)) & 1;
}

// @func 0x006d26d0
// Checked downcast; caller sub_0011170.
AiCharacterSnapshot* sub_06d26d0(ProcessSnapshot* pSnapshot)
{
    if (!pSnapshot)
        return NULL;
    return Unk_IsA(pSnapshot->m_pTypeRecord, &g_1615080) ? (AiCharacterSnapshot*)pSnapshot : NULL;
}

// @func 0x006d2710
// Caller sub_06d2c80.
Unk_TypeRecord* sub_06d2710()
{
    return &g_1615080;
}

// @func 0x006d2720
// Const variant of the checked downcast (no callers found).
const AiCharacterSnapshot* sub_06d2720(const ProcessSnapshot* pSnapshot)
{
    if (!pSnapshot)
        return NULL;
    return Unk_IsA(pSnapshot->m_pTypeRecord, &g_1615080) ? (const AiCharacterSnapshot*)pSnapshot : NULL;
}

// @func 0x006d2760 sym=_GLOBAL__sub_I_ai_character_snapshot.cpp
// Static initialiser: type "AiCharacterSnapshot" (parent "CharacterSnapshot", no factory,
// 0x6e0 bytes).
static void RegisterTypes()
{
    static const char kName[] = "AiCharacterSnapshot";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1615080, (void*)kName, id, NULL, 0x6e0, StringToStringId("CharacterSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1615080, g_1520448);
}
static struct Unk_Init692 { Unk_Init692() { RegisterTypes(); } } s_init692;
