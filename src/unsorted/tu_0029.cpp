// Reconstruction of TU 29 (0x36720..0x3678a, 5 functions) by opus-night: the devmenu manager
// object g_1568970.
// No source-path string; the TU sits between t1ps4/game/particle-spawner-water.cpp (TU 28) and
// t1ps4/game/character-util.cpp (TU 30), so it is a game TU of unknown name.
//
// g_1568970 (type Unk_1568970, forward-declared in startup.h) derives from the nd-dmenu base
// Unk_14ec2d8 (TU 1158) and overrides the two hooks with the empty devmenu.cpp functions
// sub_006ec30 / sub_006ec40 (GameInitInternal calls slot +0x18 directly, 0xd54a).  Vtable
// 0x1475008: D1 0x36740, D0 0x36750, 0xa31750 (base), 0x36720, 0x36730.
#include <stddef.h>
#include <stdint.h>

#include "unk/dmenu.h"
#include "unk/startup.h"

class Unk_1568970 : public Unk_14ec2d8
{
public:
    virtual ~Unk_1568970() {}
    virtual void vf_18();
    virtual void vf_20();
};

// @func 0x00036720 sym=_ZN11Unk_15689705vf_18Ev
void Unk_1568970::vf_18()
{
    sub_006ec30();
}

// @func 0x00036730 sym=_ZN11Unk_15689705vf_20Ev
void Unk_1568970::vf_20()
{
    sub_006ec40();
}

// @func 0x00036740 sym=_ZN11Unk_14ec2d8D2Ev
// @func 0x00036750 sym=_ZN11Unk_1568970D0Ev
// The destructors of the inline ~Unk_1568970 above: the complete one is empty (clang aliases it to
// the base's inline destructor), the deleting one tail-calls operator delete.

// @func 0x00036760 sym=_GLOBAL__sub_I_tu_0029.cpp
// Static initialiser: the base constructor, then the derived vtable.  No destructor is
// registered (UNRESOLVED: why; a global with this virtual destructor would normally get one).
Unk_1568970 g_1568970;
