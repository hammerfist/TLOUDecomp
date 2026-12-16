// tu_0797.cpp
//
// TU 797, 1 function (0x007bcac0).  No source path in the image.  Referenced only from
// the pointer table at 0x1520680 (no direct callers).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"

// Object with a virtual slot +0x10 returning a pointer-sized value [V]; class unknown.
class Unk_Tu797Obj
{
public:
    virtual void  vf_00();
    virtual void  vf_08();
    virtual void* vf_10();
};

// @func 0x007bcac0
// INFERRED: null-safe forwarder to slot +0x10 of the object.  The slot result is returned
// through an integer conversion: the original calls the slot (no tail call) with rax preset
// to 0, the shape of a pointer-to-integer return [V]; a plain pointer return tail-calls.
// INFERRED: the integer return type (uint64_t).
uint64_t sub_07bcac0(Unk_Tu797Obj* p)
{
    if (p == NULL)
        return 0;
    return (uint64_t)p->vf_10();
}
