// t1ps4/src/game/ai/coordinator/coordinator.cpp (TU 237, 0x1e1cb0..0x1e321f, 30 functions).
// Reconstruction by o55-gaico-1.  Path from the assert strings (unique-cpp-path-string).
//
// Coordinator: base class of the search and combat coordinators (unk/ai-coordinator.h).  It
// owns an AiNpcGroup (+0x08), a faction (+0x90), the frame its group became empty (+0x94) and
// a table of roles (+0xa0, count +0x98, names +0xa8).  Each role keeps up to five member
// indices, a stamp of when it was first wanted, and a rating list (8 entries, best first)
// computed elsewhere.  The functions here assign and unassign members, answer whether an NPC
// holds or may take a role, refresh one role per frame (vf_28 -> vf_68), and dump the roles of
// an NPC through a debug text printer.
//
// Names with image evidence: IsIdealMemberForRole and 'pRoleRatingInfo' (assert texts),
// CanBeMember (assert expression in coordinator-manager.cpp).  The class name Coordinator
// follows the file name [I].  Everything else is a placeholder.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"        // g_156a480
#include "unk/game-object.h"    // Character, NdGameObject::field_178, g_1645f10, sub_0062a50/b40
#include "unk/game-ai.h"        // Unk_AiFrame
#include "unk/ai-coordinator.h"

#define COORDINATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/coordinator.cpp"

// Members of the object behind g_156a480 that this TU reads (unk/startup.h declares the type
// with other members only). [V]
static inline I64 Unk_GameCounter30()   // +0x30 64-bit counter (role refresh index, 0x1e1f86)
{
    return *(const I64*)((const U8*)g_156a480 + 0x30);
}
static inline I32 Unk_GameFrame58()     // +0x58 frame counter (role ages, 0x1e2fb4; as in entity.cpp)
{
    return *(const I32*)((const U8*)g_156a480 + 0x58);
}

static const float kRatingEnd  = 3.40282347e+38f;    // FLT_MAX: end of the rating list [V 0x10b14f8]
static const float kRatingBest = -3.40282347e+38f;   // -FLT_MAX: printed '(BEST)' [V 0x10b14fc]

// @func 0x001e1cb0
Coordinator::Coordinator(I32 numRoles, Unk_CoordinatorRole* pRoles, const char* const* pRoleNames)
    : m_faction(sub_0062b40()), field_94(0), m_numRoles(numRoles), m_pRoles(pRoles),
      m_pRoleNames(pRoleNames)
{
}

// @func 0x001e1d40 sym=_ZN11CoordinatorD0Ev

// @func 0x001e1d20 sym=_ZN11CoordinatorD2Ev
Coordinator::~Coordinator()
{
}

// @func 0x001e1d70
void Coordinator::vf_10()
{
    m_faction = sub_0062b40();
    field_94  = (I32)0xc0000000;
}

// @func 0x001e1da0
void Coordinator::vf_18()
{
    m_faction = sub_0062b40();
    field_94  = (I32)0xc0000000;
}

// @func 0x001e1dd0
void Coordinator::vf_20()
{
}

// @func 0x001e1de0
// The faction an object of `faction` counts as: faction 2 when the two are friendly
// (g_1645f10 bit), else unchanged.
U8 sub_01e1de0(U8 faction)
{
    if (g_1645f10.sub_07ce520(faction, sub_0062a50()))
        return sub_0062a50();
    return faction;
}

// @func 0x001e1e20
// True for an NPC of the coordinator's faction (after sub_01e1de0), or for any NPC while the
// coordinator has no faction.  The group's first member is fetched and not used (image).
bool Coordinator::CanBeMember(Character* pNpc)
{
    if (pNpc == NULL)
        return false;
    (void)m_group.sub_01d6370();
    U8 faction = sub_01e1de0(pNpc->field_178);
    if (faction == m_faction)
        return true;
    return m_faction == sub_0062b40();
}

// @func 0x001e1ea0
// Adds pNpc to the group; a coordinator without a faction takes pNpc's.
void Coordinator::vf_50(Character* pNpc)
{
    m_group.AddMember(pNpc);
    if (m_group.sub_01d4ff0() > 0)
        field_94 = (I32)0xc0000000;
    U8 faction = sub_01e1de0(pNpc->field_178);
    if (m_faction == sub_0062b40())
        m_faction = faction;
}

// @func 0x001e1f30
// Removes pNpc from the group; when the group becomes empty, field_94 takes the context
// process's clock frame.
void Coordinator::vf_48(Character* pNpc)
{
    m_group.RemoveMember(pNpc);
    if (m_group.sub_01d4ff0() == 0)
        field_94 = GetContextProcess()->field_b0->m_frame;
}

// @func 0x001e1f70
// Refreshes one role per call: index = counter (g_156a480 +0x30) modulo the role count.
void Coordinator::vf_28()
{
    if (m_numRoles > 0)
        vf_68((I32)(Unk_GameCounter30() % (I64)m_numRoles));
}

// @func 0x001e1fa0
void Coordinator::sub_01e1fa0()
{
    if (m_numRoles > 0)
        vf_68((I32)(Unk_GameCounter30() % (I64)m_numRoles));
}

// @func 0x001e1fd0
void Coordinator::vf_b0()
{
}

// @func 0x001e1fe0
const char* Coordinator::sub_01e1fe0(I32 role) const
{
    if (m_pRoleNames)
        return m_pRoleNames[role];
    return "UNKNOWN";
}

// @func 0x001e2000
// Prints the roles relevant to pNpc, one line each (the header line 'Roles:' is printed last):
// for every rating entry of pNpc in a role it holds (green) or does not hold (yellow), the
// rating or '(BEST)', plus ' (IDEAL)' when pNpc is the role's ideal member; an end-of-list
// rating prints the name only, in red; a held role without ratings prints its name in green.
void Coordinator::sub_01e2000(Character* pNpc, Unk_TextLinePrinter* pPrinter)
{
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    for (I64 role = 0; role < m_numRoles; role++) {
        Unk_CoordinatorRole* pRoles = m_pRoles;
        bool assigned = sub_01e2480(pNpc, (I32)role);
        if (pRoles[role].m_pRatingInfo != NULL) {
            const char* ideal = IsIdealMemberForRole(iMember, (I32)role) ? " (IDEAL)" : "";
            if (assigned) {
                for (I64 k = 0; k < 8; k++) {
                    const Unk_RoleRating& entry = pRoles[role].m_pRatingInfo[k];
                    if (entry.m_member != iMember)
                        continue;
                    float rating = entry.m_rating;
                    if (rating == kRatingEnd) {
                        Unk_DebugColor red = { 1.0f, 0.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, red, "%s\n", sub_01e1fe0((I32)role));
                    } else if (rating == kRatingBest) {
                        Unk_DebugColor green = { 0.0f, 1.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, green, "%s: (BEST)%s\n", sub_01e1fe0((I32)role), ideal);
                    } else {
                        Unk_DebugColor green = { 0.0f, 1.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, green, "%s: %.2f%s\n", sub_01e1fe0((I32)role),
                                    (double)rating, ideal);
                    }
                }
            } else {
                for (I64 k = 0; k < 8; k++) {
                    const Unk_RoleRating& entry = pRoles[role].m_pRatingInfo[k];
                    if (entry.m_member != iMember)
                        continue;
                    float rating = entry.m_rating;
                    if (rating == kRatingEnd) {
                        Unk_DebugColor red = { 1.0f, 0.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, red, "%s\n", sub_01e1fe0((I32)role));
                    } else if (rating == kRatingBest) {
                        Unk_DebugColor yellow = { 1.0f, 1.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, yellow, "%s: (BEST)%s\n", sub_01e1fe0((I32)role), ideal);
                    } else {
                        Unk_DebugColor yellow = { 1.0f, 1.0f, 0.0f, 1.0f };
                        sub_01e2580(pPrinter, yellow, "%s: %.2f%s\n", sub_01e1fe0((I32)role),
                                    (double)rating, ideal);
                    }
                }
            }
        } else if (assigned) {
            Unk_DebugColor green = { 0.0f, 1.0f, 0.0f, 1.0f };
            sub_01e2580(pPrinter, green, "%s\n", sub_01e1fe0((I32)role));
        }
    }
    Unk_DebugColor green = { 0.0f, 1.0f, 0.0f, 1.0f };
    sub_01e2580(pPrinter, green, "Roles:\n");
}

// @func 0x001e2480
// pNpc's member index is among the role's members.
bool Coordinator::sub_01e2480(Character* pNpc, I32 role)
{
    Unk_CoordinatorRole* pRoles = m_pRoles;
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    for (I64 i = 0; i < pRoles[role].m_numMembers; i++) {
        if (pRoles[role].m_members[i] == iMember)
            return true;
    }
    return false;
}

// @func 0x001e24e0
// The asserts continue: a NULL rating list is still read.
bool Coordinator::IsIdealMemberForRole(I32 iMember, I32 role)
{
    const Unk_RoleRating* pRoleRatingInfo = m_pRoles[role].m_pRatingInfo;
    RECON_ASSERT(iMember >= 0, "iMember >= 0", COORDINATOR_FILE, "IsIdealMemberForRole", 0x1c0);
    RECON_ASSERT(pRoleRatingInfo, "pRoleRatingInfo", COORDINATOR_FILE, "IsIdealMemberForRole", 0x1c1);
    return pRoleRatingInfo->m_member == iMember;
}

// @func 0x001e26e0
// UNRESOLVED: empty function with no references; owner and parameters unknown.
void sub_01e26e0()
{
}

// @func 0x001e26f0
void Coordinator::vf_a0()
{
}

// @func 0x001e2cb0
I32 Coordinator::vf_58(Character* pNpc, I32 role)
{
    return 1;
}

// @func 0x001e2cc0
// May pNpc take the role: true when it already holds it; false when the role is full
// (vf_58) or its rating list starts with the end marker; true without a rating list.
// Otherwise the role's stamp is set (pNpc's clock frame) if unset, and a member that is not
// the ideal one must wait until the role is *pMinAge old (role field_04 when *pMinAge is
// 0xc0000000); then pNpc must appear in the rating list before its end marker.
bool Coordinator::vf_70(Character* pNpc, I32 role, I32* pMinAge)
{
    Unk_CoordinatorRole* pRoles = m_pRoles;
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    I32 numMembers = pRoles[role].m_numMembers;
    for (I64 i = 0; i < numMembers; i++) {
        if (pRoles[role].m_members[i] == iMember)
            return true;
    }
    if (numMembers >= vf_58(pNpc, role))
        return false;

    Unk_RoleRating* pInfo = pRoles[role].m_pRatingInfo;
    if (pInfo == NULL)
        return true;
    if (pInfo[0].m_rating == kRatingEnd)
        return false;
    if (pRoles[role].m_stamp == (I32)0xc0000000)
        pRoles[role].m_stamp = pNpc->field_b0->m_frame;
    I32 minAge = *pMinAge;
    if (minAge == (I32)0xc0000000)
        minAge = pRoles[role].field_04;
    if (!IsIdealMemberForRole(iMember, role)) {
        if (sub_01e2f90(role).m_value < minAge)
            return false;
    }
    for (I32 k = 0; k < 8; k++) {
        if (pInfo[k].m_rating == kRatingEnd)
            return false;
        if (pInfo[k].m_member == iMember)
            return true;
    }
    return false;
}

// @func 0x001e2f90
// Frames since the role's stamp, 0 when unset.
Unk_AiFrame Coordinator::sub_01e2f90(I32 role) const
{
    I32 stamp = m_pRoles[role].m_stamp;
    Unk_AiFrame age;
    age.m_value = (stamp == (I32)0xc0000000) ? 0 : Unk_GameFrame58() - stamp;
    return age;
}

// @func 0x001e2fc0
bool Coordinator::sub_01e2fc0(Character* pNpc, I32 role)
{
    return IsIdealMemberForRole(m_group.sub_01d5c20(pNpc, NULL), role);
}

// @func 0x001e3080
// Appends pNpc's member index while the role has room (vf_58).  Not checked for duplicates.
void Coordinator::sub_01e3080(Character* pNpc, I32 role)
{
    Unk_CoordinatorRole* pRoles = m_pRoles;
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    if (pRoles[role].m_numMembers < vf_58(pNpc, role)) {
        pRoles[role].m_members[pRoles[role].m_numMembers] = iMember;
        pRoles[role].m_numMembers++;
    }
}

// @func 0x001e3100
// Removes pNpc's member index (the last member takes its place; the moved entry is not
// re-examined).
void Coordinator::sub_01e3100(Character* pNpc, I32 role)
{
    Unk_CoordinatorRole* pRoles = m_pRoles;
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    Unk_CoordinatorRole& r = pRoles[role];
    for (I64 i = 0; i < r.m_numMembers; i++) {
        if (r.m_members[i] == iMember) {
            r.m_members[i] = r.m_members[r.m_numMembers - 1];
            r.m_numMembers--;
        }
    }
}

// @func 0x001e3170
// As sub_01e3100, and on removal the first rating becomes the end marker and the role's
// stamp is cleared.
void Coordinator::sub_01e3170(Character* pNpc, I32 role)
{
    Unk_CoordinatorRole* pRoles = m_pRoles;
    I32 iMember = m_group.sub_01d5c20(pNpc, NULL);
    Unk_CoordinatorRole& r = pRoles[role];
    for (I64 i = 0; i < r.m_numMembers; i++) {
        if (r.m_members[i] == iMember) {
            if (r.m_pRatingInfo)
                r.m_pRatingInfo[0].m_rating = kRatingEnd;
            r.m_members[i] = r.m_members[r.m_numMembers - 1];
            r.m_stamp = (I32)0xc0000000;
            r.m_numMembers--;
        }
    }
}

// @func 0x001e31f0
bool Coordinator::sub_01e31f0(I32 role) const
{
    return m_pRoles[role].m_numMembers > 0;
}

// @func 0x001e3210
void* sub_01e3210()
{
    return (U8*)g_156a480 + 0x48;
}

#include "unk/msg.h"
#include <stdio.h>
#include <stdarg.h>

extern void* g_1a7bc10[];
void sub_0ba5500(void*);


// @func 0x001e2580
void sub_01e2580(Unk_TextLinePrinter* printer, const Unk_DebugColor&, const char* fmt, ...)
{
    if (!printer->m_enabled)
        return;

    char line[512];
    va_list args;
    va_start(args, fmt);
    vsprintf(line, fmt, args);
    va_end(args);
    printer->field_14 = 0;
    bool upward = printer->field_04 != 0;
    if (!g_1a7bc10[0]) {
        Unk_AllocContext ctx{19};
        PushAllocator(&ctx, "", 0, "");
        void* metrics = ::operator new(0x30);
        sub_0ba5500(metrics);
        g_1a7bc10[0] = metrics;
        PopAllocator();
    }
    const U16* size = (const U16*)((U8*)g_1a7bc10[0] + 0x1c);
    float advance = (size[0] + size[1]) * printer->field_18;
    printer->field_10 += upward ? -advance : advance;
}


// @func 0x001e2700
void Coordinator::vf_68(I32 role)
{
    auto& record = m_pRoles[role];
    for (I32 i = 0; i < record.m_numMembers;) {
        if (!m_group.GetMember(record.m_members[i]))
            record.m_members[i] = record.m_members[--record.m_numMembers];
        else
            ++i;
    }
    if (!record.m_pRatingInfo)
        return;

    // The base header leaves the pure virtual rating slot untyped.
    using Rate = float (*)(Coordinator*, Process*, I32);
    for (I32 i = 0; i < 8; ++i) {
        auto& rating = record.m_pRatingInfo[i];
        auto member = m_group.GetMember(rating.m_member);
        rating.m_rating = member ? ((Rate)(*(void***)this)[0xa8/8])(this, member, role) : __FLT_MAX__;
    }

    // One median-of-three partition suffices for eight entries. Each partition
    // then falls below the inlined quicksort's insertion-sort threshold.
    auto a = record.m_pRatingInfo;
    ScopedTempAllocator temp("", 0, "");
    auto stack = new I32[16];
    auto swap = [&](I32 i, I32 j) {
        auto tmp = a[i];
        a[i] = a[j];
        a[j] = tmp;
    };
    swap(1, 3);
    if (a[0].m_rating > a[7].m_rating) swap(0, 7);
    if (a[1].m_rating > a[7].m_rating) swap(1, 7);
    if (a[0].m_rating > a[1].m_rating) swap(0, 1);
    auto pivot = a[1];
    I32 left = 1, right = 7;
    for (;;) {
        do { ++left; } while (left <= right && a[left].m_rating < pivot.m_rating);
        do { --right; } while (right >= left && a[right].m_rating > pivot.m_rating);
        if (right < left)
            break;
        swap(left, right);
    }
    a[1] = a[right];
    a[right] = pivot;

    auto insertion = [&](I32 lo, I32 hi) {
        for (I32 i = lo + 1; i <= hi; ++i) {
            auto value = a[i];
            I32 j = i;
            while (j > 0 && a[j - 1].m_rating > value.m_rating) {
                a[j] = a[j - 1];
                --j;
            }
            a[j] = value;
        }
    };
    bool deferLeft = 7 - left < right - 1;
    stack[1] = deferLeft ? 0 : left;
    stack[2] = deferLeft ? right - 1 : 7;
    insertion(deferLeft ? left : 0, deferLeft ? 7 : right - 1);
    insertion(stack[1], stack[2]);
}
