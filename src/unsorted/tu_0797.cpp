// tu_0797.cpp
//
// TU 797, 1 function (0x007bcac0).  No source path in the image.  Referenced only from
// the pointer table at 0x1520680 (no direct callers).
#include <stddef.h>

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
// INFERRED: null-safe forwarder to slot +0x10 of the object.
void* sub_07bcac0(Unk_Tu797Obj* p)
{
    if (p == NULL)
        return NULL;
    return p->vf_10();
}
