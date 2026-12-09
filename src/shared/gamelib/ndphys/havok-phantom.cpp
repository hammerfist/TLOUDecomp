// shared/src/gamelib/ndphys/havok-phantom.cpp (TU 945, 0x926f20..0x927051, 12 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// In this build the Havok phantom support is compiled out: the two allocators only assert
// (expression 'false') and return NULL, and the remaining functions are empty or return 0.
// Their parameters are not read, so the signatures below are UNRESOLVED; the callers named
// in the notes are the only context (HavokInit, HavokFreeBackgroundRigidBody).
//
// Names with image evidence: HavokAllocSpherePhantom, HavokAllocCapsulePhantom (assert
// function names).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t  U8;
typedef uint32_t U32;
typedef uint64_t U64;

#define HAVOK_PHANTOM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-phantom.cpp"

// Settings record filled by sub_0926f20 (0x50 bytes; fields not written are left alone). [V]
struct Unk_PhantomParams
{
    U64 m_a;          // +0x00 0x190
    U64 m_b;          // +0x08 0x30
    U8  pad_10[0x10];
    U32 m_c;          // +0x20 1
    U32 m_d;          // +0x24 1
    U8  pad_28[0x10];
    U64 m_e;          // +0x38 0
    U64 m_f;          // +0x40 0
    U64 m_g;          // +0x48 0
};

// @func 0x00926f20
// INFERRED: default settings for the phantom system (no callers: reached indirectly or dead).
void sub_0926f20(Unk_PhantomParams* p)
{
    p->m_a = 0x190;
    p->m_b = 0x30;
    p->m_c = 1;
    p->m_d = 1;
    p->m_e = 0;
    p->m_f = 0;
    p->m_g = 0;
}

// @func 0x00926f50
// Empty (called from HavokInit).  UNRESOLVED: parameters.
void sub_0926f50()
{
}

// @func 0x00926f60
// Empty.  UNRESOLVED: parameters.
void sub_0926f60()
{
}

// @func 0x00926f70
// Name: DB 'HavokAllocSpherePhantom' [string-evidence: assert function name, expr 'false'].
// UNRESOLVED: parameters (none are read).
void* HavokAllocSpherePhantom()
{
    RECON_ASSERT(false, "false", HAVOK_PHANTOM_FILE, "HavokAllocSpherePhantom", 0x32b);
    return NULL;
}

// @func 0x00926fb0
// Name: DB 'HavokAllocCapsulePhantom' [string-evidence: assert function name, expr 'false'].
// UNRESOLVED: parameters (none are read).
void* HavokAllocCapsulePhantom()
{
    RECON_ASSERT(false, "false", HAVOK_PHANTOM_FILE, "HavokAllocCapsulePhantom", 0x331);
    return NULL;
}

// @func 0x00926ff0
// Empty.  UNRESOLVED: parameters.
void sub_0926ff0()
{
}

// @func 0x00927000
// Empty.  UNRESOLVED: parameters.
void sub_0927000()
{
}

// @func 0x00927010
// Returns 0.  UNRESOLVED: parameters and return type.
int sub_0927010()
{
    return 0;
}

// @func 0x00927020
// Returns 0.  UNRESOLVED: parameters and return type.
int sub_0927020()
{
    return 0;
}

// @func 0x00927030
// Empty.  UNRESOLVED: parameters.
void sub_0927030()
{
}

// @func 0x00927040
// Empty.  UNRESOLVED: parameters.
void sub_0927040()
{
}

// @func 0x00927050
// Empty (called from HavokFreeBackgroundRigidBody).  UNRESOLVED: parameters.
void sub_0927050()
{
}
