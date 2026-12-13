// Reconstruction of TU 861 (0x84b980..0x84bba1, 16 functions) by opus-night.
// No source-path string; TUs 859, 860 and 862 have none either, TU 863 is
// gamelib/gameplay/ai/search-map-influence.cpp.  The only users are the menu code (menuhost.cpp,
// menucontrol.cpp), which play a clip through it (sub_084bae0) and draw its texture
// (sub_084bac0), so it is an INFERRED video-player module whose implementation was compiled out
// in this build: every API function returns 0.
//
// The TU owns the global g_16786d0 (Unk_16786d0, unk/menu-control.h): its constructor
// zeroes two Thread and one Mutex handle (the inlined constructors of
// '.\corelib/system/platform/thread.h' line 0x88 and 'mutex.h' line 0x47, with their alignment
// asserts), +0x348 and +0x358, and constructs the unnamed allocator pool at +0x3b0; its
// destructor destroys the pool.  0x84bb70 is the static initialiser.
//
// UNRESOLVED: the arguments of the seven functions that have no recorded caller.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"         // RECON_ASSERT
#include "unk/menu-control.h"   // Unk_16786d0, g_16786d0

// @func 0x0084b980 sym=_ZN11Unk_16786d0C2Ev
// The original runs the pool constructor last (0x84ba84): the handles are members with their own
// inline constructors there, constructed in declaration order before +0x3b0.  Here they are plain
// storage, so the pool is constructed first; the stores do not depend on each other.
Unk_16786d0::Unk_16786d0() : m_pool(NULL)
{
    RECON_ASSERT(((uintptr_t)m_thread2d0 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/thread.h", "Thread", 0x88);
    m_thread2d0[0] = 0;
    m_thread2d0[1] = 0;
    RECON_ASSERT(((uintptr_t)m_mutex2e0 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/mutex.h", "Mutex", 0x47);
    memset(m_mutex2e0, 0, sizeof(m_mutex2e0));
    RECON_ASSERT(((uintptr_t)m_thread300 & 0xf) == 0, "IsPointerAligned(this, kAlign16)",
                 ".\\corelib/system/platform/thread.h", "Thread", 0x88);
    m_thread300[0] = 0;
    m_thread300[1] = 0;
    m_348[0] = 0;
    m_348[1] = 0;
    m_358 = 0;
}

// @func 0x0084ba90 sym=_ZN11Unk_16786d0D2Ev
Unk_16786d0::~Unk_16786d0()
{
}

// @func 0x0084baa0
int sub_084baa0()
{
    return 0;
}

// @func 0x0084bab0
int sub_084bab0()
{
    return 0;
}

// @func 0x0084bac0
void* sub_084bac0(Unk_16786d0*)
{
    return NULL;
}

// @func 0x0084bad0
int sub_084bad0()
{
    return 0;
}

// @func 0x0084bae0
int sub_084bae0(Unk_16786d0*, void*, uint32_t, int)
{
    return 0;
}

// @func 0x0084baf0
int sub_084baf0(Unk_16786d0*, float)
{
    return 0;
}

// @func 0x0084bb00
int sub_084bb00(Unk_16786d0*)
{
    return 0;
}

// @func 0x0084bb10
int sub_084bb10()
{
    return 0;
}

// @func 0x0084bb20
int sub_084bb20()
{
    return 0;
}

// @func 0x0084bb30
int sub_084bb30()
{
    return 0;
}

// @func 0x0084bb40
int sub_084bb40(Unk_16786d0*)
{
    return 0;
}

// @func 0x0084bb50
int sub_084bb50(Unk_16786d0*)
{
    return 0;
}

// @func 0x0084bb60
int sub_084bb60()
{
    return 0;
}

// @func 0x0084bb70 sym=_GLOBAL__sub_I_tu_0861.cpp
// Static initialiser: constructs g_16786d0 and registers its destructor.
Unk_16786d0 g_16786d0;
