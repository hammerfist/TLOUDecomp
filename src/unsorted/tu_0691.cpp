// Reconstruction of TU 691 (0x6d1e80..0x6d21d5, 25 functions; 5 reconstructed here).
// Reconstruction by o55-gunk-5.
// No source-path string (no asserts); the TU sits among the ailib TUs (agent/ai-character-
// snapshot.cpp is TU 692) and registers the type "AiCharacter" (parent "NavCharacter"), so it is
// most likely ailib's AiCharacter source, but the file name is not evidenced.
//
// Contents of the TU: the AiCharacter type factory (abstract: returns NULL), two identical
// checked casts, the constructor (0x6d1f10: NavCharacter constructor 0x8672c0, vptr 0x14d67e8,
// black list at +0xa60), the destructors and several slots of the AiCharacter vtable
// (0x14d67e8, about 0x16a slots), inline NavCharacter header functions shared with another
// vtable (0x14e4f50), two black-list helpers and the static initialiser.
//
// Reconstructed: the factory, the casts and the static initialiser.  Left out (UNRESOLVED): every
// function that needs the AiCharacter / NavCharacter class hierarchy, which no header declares
// yet (NavCharacter is only the opaque Unk_NavCharacter): 0x6d1f10, 0x6d1f50, 0x6d1f60,
// 0x6d1f80, 0x6d1f90, 0x6d1fd0, 0x6d1fe0, 0x6d1ff0, 0x6d2000, 0x6d2040, 0x6d20b0..0x6d2150.
//
// Names with image evidence: AiCharacter, NavCharacter (type names passed to the registration).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"      // Process, Unk_TypeRecordIsA, sub_0beb8e0, StringToStringId, __cxa_atexit
#include "unk/ndlib-util.h"   // Unk_TypeRecord
#include "unk/ailib.h"        // g_1614ff0, sub_06d1e90, sub_06d1ed0

// @func 0x006d1e80 sym=_ZL23AiCharacter_TypeFactoryPvS_
// Name: DB 'AiCharacter::$TypeFactory' [string-evidence].  AiCharacter is abstract: no object
// is created.
__attribute__((used)) static void* AiCharacter_TypeFactory(void* a, void* pMem)
{
    (void)a;
    (void)pMem;
    return NULL;
}

// @func 0x006d1e90
// Checked downcast to AiCharacter (caller 0x469eb0).  UNRESOLVED: one of 0x6d1e90 / 0x6d1ed0 is
// presumably the const overload (identical code); both keep Process* here.
Process* sub_06d1e90(Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1614ff0) ? p : NULL;
}

// @func 0x006d1ed0
// Same code (caller 0x6e0de0, potential-targets.cpp).
Process* sub_06d1ed0(Process* p)
{
    if (p == NULL)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_1614ff0) ? p : NULL;
}

// @func 0x006d2160 sym=_GLOBAL__sub_I_tu_0691.cpp
// Static initialiser: type "AiCharacter" (parent "NavCharacter", factory above; 0x10000 passed
// as the record's +0x60 value).
static void RegisterTypes()
{
    const char* kName = "AiCharacter";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1614ff0, (void*)kName, id, AiCharacter_TypeFactory, 0x10000,
                StringToStringId("NavCharacter", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1614ff0, g_1520448);
}
static struct Unk_Init691 { Unk_Init691() { RegisterTypes(); } } s_init691;
