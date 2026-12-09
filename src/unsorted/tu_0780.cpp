// Reconstruction of TU 780 (0x7a6610..0x7a6648, 2 functions).  recon-level.
// No source-path string; between data-loading.cpp (779) and want-load.cpp (781).
//
// What it is: a weak level handle {Level*, id}.  The id is the level's unique id
// (Level+0x11c); the handle resolves to NULL once the level object carries another
// id.  Callers: 0x61d60, 0x8cb3e0.  Names UNRESOLVED.
#include "unk/level.h"

// @func 0x007a6610
void sub_07a6610(Unk_LevelHandle* h, Level* pLevel)
{
    h->m_pLevel = pLevel;
    h->m_id = pLevel ? pLevel->m_uniqueId : 0;
}

// @func 0x007a6630
Level* sub_07a6630(const Unk_LevelHandle* h)
{
    Level* pLevel = h->m_pLevel;
    if (pLevel == NULL)
        return NULL;
    if (pLevel->m_uniqueId != h->m_id)
        return NULL;
    return pLevel;
}
