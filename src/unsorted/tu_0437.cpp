// Reconstruction of TU 437 (0x411cd0..0x411d95, 7 functions) by opus-night.
// No source-path string; it follows t1ps4/src/game/net/net-interactable-manager.cpp (TU 436)
// and its factory is called by the same net-character setup (sub_03a87e0) as the
// net-character-animate.cpp / -reaction.cpp factories.
//
// The 'Net Character' vox controller: a bare vox.cpp base object (sub_0026640 / sub_0026b40)
// with its own vtable vt_014b27e0.  Written in the raw-vtable style of tu_0485.cpp (the player
// vox controller), whose slots +0x160..+0x170 have the same shape.  Vtable slots [V]:
// +0x00 sub_0411d10, +0x08 sub_0411d20, +0x160 sub_0411d40, +0x168 sub_0411d50,
// +0x170 sub_0411d60, +0x178 sub_0411d70.
#include <stddef.h>
#include <stdint.h>

#include "unk/corelib-memory.h"   // sub_0c81050
#include "unk/game-net.h"         // Unk_14b27e0, vt_014b27e0
#include "unk/player-speech.h"    // sub_0026640, sub_0026b40
#include "unk/process.h"          // Process, Unk_ProcessHandleRec

// @func 0x00411cd0
Unk_14b27e0* sub_0411cd0()
{
    Unk_14b27e0* p = new Unk_14b27e0;
    sub_0026640(p);
    p->vtable = vt_014b27e0 + 2;
    return p;
}

// @func 0x00411d10
// Complete destructor: the base destructor only.
void sub_0411d10(Unk_14b27e0* p)
{
    sub_0026b40(p);
}

// @func 0x00411d20
// Deleting destructor.
void sub_0411d20(Unk_14b27e0* p)
{
    sub_0026b40(p);
    sub_0c81050(p);
}

// @func 0x00411d40
// Slot +0x160: the player controller plays a voice animation here (tu_0485.cpp); this one does
// nothing and returns false.  Arguments not read.
bool sub_0411d40(Unk_14b27e0* p, uint32_t anim)
{
    (void)p;
    (void)anim;
    return false;
}

// @func 0x00411d50
void sub_0411d50(Unk_14b27e0* p)
{
    (void)p;
}

// @func 0x00411d60
const char* sub_0411d60(Unk_14b27e0* p)
{
    (void)p;
    return "Net Character";
}

// @func 0x00411d70
// Slot +0x178: forwards the handle of pObj (record and process id, both 0 for NULL) and 0 to
// slot +0x28.  UNRESOLVED: roles of slot +0x28 and of the last argument.
void sub_0411d70(Unk_14b27e0* p, Process* pObj)
{
    // Q14: the slot is fetched before the handle is built, as in the original (the load of
    // slot +0x28 precedes the NULL test of pObj).
    void (*pfn)(Unk_14b27e0*, Unk_ProcessHandleRec*, U32, U32) =
        (void (*)(Unk_14b27e0*, Unk_ProcessHandleRec*, U32, U32))p->vtable[0x28 / 8];
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pObj)
    {
        pRec = pObj->m_pHandle;
        id = pObj->field_8c;
    }
    pfn(p, pRec, id, 0);
}
