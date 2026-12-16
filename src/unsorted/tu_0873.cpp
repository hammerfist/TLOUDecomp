// Reconstruction of TU 873 (0x866e80..0x866f1c, 6 functions) by o55-weap-1.
// No source-path string; the TU sits between gamelib/gameplay/ai/point-curve.cpp (TU 872) and the
// NavCharacter TU (874).  Module: gamelib/gameplay/ai/agent (tu_modules.csv, neighbour
// interpolation + call graph, low).
//
// Small enum helpers: index-to-name lookups in three string tables and one value table, and two
// identical range clamps.  Callers include the script natives npc-get-motion-type and
// npc-using-motion-type? (0x14dcf0, 0x143070), so at least one enum is a motion type [I].
// The tables are the compiler's switch lookup tables (see below).  All names are placeholders.
#include <stddef.h>
#include <stdint.h>

// The four functions are switches: clang 3.8 turns each into a range check and a local lookup
// table (relro 0x14e4550 / 0x14e4570 / 0x14e4590, rodata 0x1130100); the table at 0x14e4550 holds
// the default string for value 1, so that value has no case [V].

// @func 0x00866e80
// Name of a value in -1..2 (table entry value + 1), "<invalid>" otherwise.
const char* sub_0866e80(int32_t value)
{
    switch (value) {
    case -1: return "Unspecified";
    case 0:  return "Never";
    case 2:  return "Always";
    default: return "<invalid>";
    }
}

// @func 0x00866ea0
// Name of a value in 0..2, "<invalid>" otherwise.
const char* sub_0866ea0(int32_t value)
{
    switch (value) {
    case 0:  return "Normal";
    case 1:  return "High";
    case 2:  return "Script";
    default: return "<invalid>";
    }
}

// @func 0x00866ec0
// value when below 3, else 1.
uint32_t sub_0866ec0(uint32_t value)
{
    return value < 3 ? value : 1;
}

// @func 0x00866ed0
// Same body as sub_0866ec0 (a separate function in the image).
uint32_t sub_0866ed0(uint32_t value)
{
    return value < 3 ? value : 1;
}

// @func 0x00866ee0
// Table value for 0..3, 0 otherwise.
uint32_t sub_0866ee0(int32_t value)
{
    switch (value) {
    case 0:  return 0;
    case 1:  return 0;
    case 2:  return 1;
    case 3:  return 1;
    default: return 0;
    }
}

// @func 0x00866f00
// Name of a value in 0..2, "unknown" otherwise.
const char* sub_0866f00(int32_t value)
{
    switch (value) {
    case 0:  return "walk";
    case 1:  return "run";
    case 2:  return "sprint";
    default: return "unknown";
    }
}
