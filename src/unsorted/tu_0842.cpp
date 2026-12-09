// TU 842 (0x8131d0..0x813233).  No source-path string.  Placed by link order
// between gamelib/script/nd-script-arg-iterator.cpp (841) and
// script-manager-menu.cpp (843).
//
// Seven functions, each `xor eax, eax; ret`: compiled-out stubs returning
// 0 / NULL.  Only sub_08131f0 has a caller (0x5f3c3a, edi = string id
// 0x367f5ef9, result tested as a pointer).  Signatures UNRESOLVED: parameter
// lists cannot be recovered from an empty body; declared with no parameters
// except sub_08131f0 (one string id, from its call site).
#include <stddef.h>
#include <stdint.h>

// @func 0x008131d0
void* sub_08131d0()
{
    return NULL;
}

// @func 0x008131e0
void* sub_08131e0()
{
    return NULL;
}

// @func 0x008131f0
void* sub_08131f0(uint32_t id)
{
    (void)id;
    return NULL;
}

// @func 0x00813200
void* sub_0813200()
{
    return NULL;
}

// @func 0x00813210
void* sub_0813210()
{
    return NULL;
}

// @func 0x00813220
void* sub_0813220()
{
    return NULL;
}

// @func 0x00813230
void* sub_0813230()
{
    return NULL;
}
