// want-load.cpp
//
// TU 781, 6 functions, 0x7a6650 .. 0x7a6acb.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/want-load.cpp
//
// WantLoadInfo [N: assert function name] records name a level that should be
// loaded: the name (copied into the global name cache g_1524a70.field_50 unless
// given as is), its string id, a kind and flag bits.  Lists of 128 of them
// (Unk_WantLoadList) are filled by the load registry (load-registry.cpp) and the
// level-set expansion (TU 775); 0x7a6850 prints one.  The name length limit is
// Level::kMaxLevelNameLength (0x40) [N].
#include "unk/level.h"
#include "unk/msg.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/want-load.cpp";

// @func 0x007a6650
// Initialises the second record type of this file (meaning UNRESOLVED).
void sub_07a6650(Unk_WantLoadRec_7a6650* p, U64 a, U64 b)
{
    p->field_00 = a;
    p->field_08 = b;
    p->field_18 = 0;
    p->field_10 = 0;
}

// @func 0x007a6670 sym=_ZN12WantLoadInfoC2Ev
WantLoadInfo::WantLoadInfo()
{
    m_name = NULL;
    m_id = 0;
    m_kind = 0;
    m_flags = 0;
    pad_0f = 0;
    field_10 = 0;
    m_flags = 1;
}

// @func 0x007a6690 sym=_ZN12WantLoadInfoC2EPKcj
// The name is stored as given (not cached).  Assert line 0x28.
WantLoadInfo::WantLoadInfo(const char* name, StringId32 id)
{
    m_name = name;
    m_id = id;
    m_kind = 0;
    *(U16*)&m_flags = 0;
    field_10 = 0;
    if (strlen(name) < 0x40) {
        m_flags = 1;
    } else {
        RECON_ASSERT_FAIL("str.length() < Level::kMaxLevelNameLength", s_file, "WantLoadInfo", "", 0x28);
        m_flags |= 1;
    }
}

// @func 0x007a6710 sym=_ZN12WantLoadInfoC2EPKc
// Name cached in the global string cache; id = StringToStringId(name, false).
WantLoadInfo::WantLoadInfo(const char* name)
{
    m_name = Unk_GetNameCache()->Cache(name);
    m_id = StringToStringId(name, false);
    m_kind = 0;
    *(U16*)&m_flags = 0;
    field_10 = 0;
    if (strlen(name) < 0x40) {
        m_flags = 1;
    } else {
        RECON_ASSERT_FAIL("strlen(name) < Level::kMaxLevelNameLength", s_file, "WantLoadInfo", "", 0x33);
        m_flags |= 1;
    }
}

// @func 0x007a67b0 sym=_ZN12WantLoadInfoC2ERK15Unk_LevelNameId
// From a {string, id} pair: cached name, given id.
WantLoadInfo::WantLoadInfo(const Unk_LevelNameId& id)
{
    m_name = Unk_GetNameCache()->Cache(id.m_string);
    m_id = id.m_id;
    m_kind = 0;
    *(U16*)&m_flags = 0;
    field_10 = 0;
    if (strlen(id.m_string) < 0x40) {
        m_flags = 1;
    } else {
        RECON_ASSERT_FAIL("strlen(id.m_string) < Level::kMaxLevelNameLength", s_file, "WantLoadInfo", "",
                          0x3e);
        m_flags |= 1;
    }
}

// @func 0x007a6850
// Debug print of a want-load list on a message channel: for each wanted level,
// "loaded" (only when showLoaded), "n/m" while its items load, "done", or, when the
// level is not in the pool, "waiting" (a kind-1 entry whose definition exists and has
// no flag 0x2 at +0xc) or "missing".  Called from one place (0x7a0cb0, level-mgr.cpp).
void sub_07a6850(const Unk_WantLoadList* pList, U32 channel, bool showLoaded)
{
    sub_0c84c70(channel, "[Want Loads] want levels:\n");
    for (const WantLoadInfo* e = pList->m_entries; e != pList->m_entries + pList->m_count; ++e) {
        Level* pLevel = sub_07a3290(Unk_GetLevelMgr(), e->m_id);
        if (pLevel == NULL) {
            const U8* pDef = (const U8*)sub_079f820(Unk_GetLevelMgr(), e->m_id);
            if (pDef == NULL || e->m_kind != 1 || (pDef[0xc] & 2) != 0)
                sub_0c84c70(channel, "   %-32s missing\n", e->m_name);
            else
                sub_0c84c70(channel, "   %-32s waiting\n", e->m_name);
        } else if (sub_079bb70(pLevel)) {
            if (showLoaded)
                sub_0c84c70(channel, "   %-32s loaded\n", e->m_name);
        } else {
            I32 done = sub_079e560(pLevel);
            I32 total = sub_079e520(pLevel);
            if (done < total)
                sub_0c84c70(channel, "   %-32s %d/%d\n", e->m_name, done, total);
            else
                sub_0c84c70(channel, "   %-32s done\n", e->m_name);
        }
    }
}
