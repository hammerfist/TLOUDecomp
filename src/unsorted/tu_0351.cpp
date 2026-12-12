// Reconstruction of TU 351 (0x2bb8e0..0x2bb8f9, 1 function) by play-6.
// No source-path string.  Module: game (tu_modules.csv, neighbour interpolation, low).  The
// function calls four argument-less functions of the physics library and is itself called by the
// library's initialisation 0xe2bb00 (from HavokInitMainThread 0x915250): the product-specific
// registration unit a game has to supply to the library [I].
#include "unk/ndphys.h"

// @func 0x002bb8e0
void sub_02bb8e0()
{
    sub_0f7caa0();
    sub_0f7f430();
    sub_0f86710();
    sub_0f336e0();
}
