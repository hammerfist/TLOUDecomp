// TU 347 (0x2b87a0..0x2b88fa, 8 functions), source path unknown (next to
// gamephys/character-ragdoll.cpp, TU 349).
// Reconstruction by claude-opus.
//
// Game physics setup: the collision-cast client table (29 entries: the 24 engine entries
// from sub_0935790 plus the game's LosQuery, CoverQuery, PathAnalyzer, BuddyThreatQuery
// and a deprecated slot) is installed with SetClientInfoArray, and a factory object
// (vtable 0x149de18, global g_158aff8) whose first slot creates a 0x2a0-byte ragdoll
// object (character-ragdoll.cpp).  Names are placeholders except SetClientInfoArray (DB).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/process.h"   // U8..U64

void* operator new(size_t size);

// havok-collision-cast.cpp (TU 958): collision-cast client descriptions.
struct Unk_CastClientInfo
{
    U64         m_index;   // +0x00
    const char* m_name;    // +0x08
    I64         m_mask;    // +0x10 -1 (0 for the deprecated slot)
};
const Unk_CastClientInfo* sub_0935790();                                // engine table (24 entries)
void SetClientInfoArray(U32 count, const Unk_CastClientInfo* pInfos);   // 0x9357a0 [DB name]

void sub_08f6840();
extern void (*g_15208e8)();

// Base class (TU 953, constructor 0x930570).
class Unk_PhysFactoryBase
{
public:
    Unk_PhysFactoryBase();
    virtual void* Create() = 0;
    virtual void  vf_08() = 0;
};

class Unk_RagdollObj { public: Unk_RagdollObj(); U8 m_data[0x2a0]; };   // character-ragdoll.cpp (ctor 0x2b8c50)

class Unk_PhysFactory_149de18 : public Unk_PhysFactoryBase
{
public:
    Unk_PhysFactory_149de18();
    virtual void* Create();
    virtual void  vf_08();
};

enum { kNumEngineClients = 24, kNumClients = 29 };
static Unk_CastClientInfo g_158b000[kNumClients];
static const Unk_CastClientInfo s_gameClients[kNumClients - kNumEngineClients] = {
    { 0x18, "LosQuery", -1 },
    { 0x19, "CoverQuery", -1 },
    { 0x1a, "PathAnalyzer", -1 },
    { 0x1b, "BuddyThreatQuery", -1 },
    { 0x1c, "DEPRECATED", 0 },
};

// @func 0x002b87a0
static void sub_02b87a0()
{
    sub_08f6840();
}

// @func 0x002b87b0
// INFERRED: install the collision-cast clients (caller GameInitInternal).
void sub_02b87b0()
{
    memcpy(g_158b000, sub_0935790(), kNumEngineClients * sizeof(Unk_CastClientInfo));
    memcpy(&g_158b000[kNumEngineClients], s_gameClients, sizeof(s_gameClients));
    SetClientInfoArray(kNumClients, g_158b000);
    g_15208e8 = sub_02b87a0;
}

// @func 0x002b8840 sym=_ZN23Unk_PhysFactory_149de18C2Ev
Unk_PhysFactory_149de18::Unk_PhysFactory_149de18()
{
}

// @func 0x002b8870
void* Unk_PhysFactory_149de18::Create()
{
    return new Unk_RagdollObj;
}

// @func 0x002b88a0
// INFERRED: per-frame hook with nothing to do (caller GameLoopUpdate).
void sub_02b88a0()
{
}

// @func 0x002b88b0
void sub_02b88b0()
{
}

// @func 0x002b88c0
void Unk_PhysFactory_149de18::vf_08()
{
}

// @func 0x002b88d0 sym=_GLOBAL__sub_I_tu_0347.cpp
// Static initialiser: constructs g_158aff8.
Unk_PhysFactory_149de18 g_158aff8;
