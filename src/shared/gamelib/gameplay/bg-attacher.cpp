// bg-attacher.cpp
//
// TU 982 (0x95f360..0x95f499, 3 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/bg-attacher.cpp
//
// Keeps up to kMaxAttachedLevels (30) level name ids [N: 'm_numAttachedLevels <
// kMaxAttachedLevels'] whose background follows a game object: every update moves each
// loaded level to the object (SetLocator, level.cpp).  The first update with levels also
// runs sub_0909880 over the bodies of the object's composite body, unless the havok
// world body (sub_08e1c40) exists.  Embedded in a game object (callers sub_07dcc60 and
// sub_07e2b10, nd-game-object.cpp).  Class name not in the image (placeholder).
#include <stddef.h>
#include <stdint.h>

#include "unk/level.h"    // Level, Unk_LevelMgr, sub_079f680, Unk_GetLevelMgr
#include "unk/assert.h"   // RECON_ASSERTF

bool  SetLocator(Level* pLevel, void* pObj);   // 0x79dac0 [N] (level.cpp)
void* sub_08e1c40();                           // havok-world-space.cpp: a world body (RigidBodyHandle::ToBody)

// rigid-body.cpp (TU 935); entries of 0x120 bytes.
struct Unk_BgRigidBody { U8 m_data[0x120]; };
void sub_0909880(Unk_BgRigidBody* pBody);

// Composite body of a game object (NdGameObject +0x210).
struct Unk_BgCompositeBody
{
    U8               pad_00[0x10];
    U32              m_numBodies;   // +0x10 [V]
    U8               pad_14[0x48 - 0x14];
    Unk_BgRigidBody* m_pBodies;     // +0x48 [V]
};

struct Unk_BgAttachedObject
{
    U8                   pad_000[0x210];
    Unk_BgCompositeBody* m_pCompositeBody;   // +0x210 [V]
};

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/bg-attacher.cpp";

class Unk_BgAttacher
{
public:
    enum { kMaxAttachedLevels = 30 };   // [N]

    void Init(StringId32 levelId);
    void AddLevel(StringId32 levelId);
    void Update(Unk_BgAttachedObject* pObj);

    StringId32 m_levels[kMaxAttachedLevels];   // +0x00 [V]
    I32        m_numAttachedLevels;            // +0x78 [V][N]
    bool       m_bodiesPrepared;               // +0x7c [V]
};

// @func 0x0095f360
// INFERRED: reset, with an optional first level.
void Unk_BgAttacher::Init(StringId32 levelId)
{
    m_bodiesPrepared = false;
    m_numAttachedLevels = 0;
    if (levelId) {
        m_levels[0] = levelId;
        m_numAttachedLevels = 1;
    }
}

// @func 0x0095f380
void Unk_BgAttacher::AddLevel(StringId32 levelId)
{
    RECON_ASSERT(m_numAttachedLevels < kMaxAttachedLevels,
                 "m_numAttachedLevels < kMaxAttachedLevels", s_file, "AddLevel", 0x1b);
    m_levels[m_numAttachedLevels] = levelId;
    m_numAttachedLevels++;
}

// @func 0x0095f3e0
void Unk_BgAttacher::Update(Unk_BgAttachedObject* pObj)
{
    if (m_numAttachedLevels <= 0)
        return;
    if (!m_bodiesPrepared) {
        if (!sub_08e1c40()) {
            Unk_BgCompositeBody* pComposite = pObj->m_pCompositeBody;
            if (pComposite) {
                for (U32 i = 0; i < pComposite->m_numBodies; i++)
                    sub_0909880(&pComposite->m_pBodies[i]);
            }
        }
        m_bodiesPrepared = true;
    }
    for (I64 i = 0; i < m_numAttachedLevels; i++) {
        if (Level* pLevel = sub_079f680(Unk_GetLevelMgr(), m_levels[i]))
            SetLocator(pLevel, pObj);
    }
}
