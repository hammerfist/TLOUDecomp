// t1ps4/src/game/net/net-info.cpp (TU 445, 0x4182f0..0x418b3d, 53 functions; 50 here).
// Reconstruction by o55-gply-20.  Path from the assert file string in GetVersion
// (unique-cpp-path-string); GetVersion from its assert function-name string.
//
// The net game state object g_15dee08 (layout Unk_NetInfo in unk/game-net.h): a class with
// vtable 0x14b2c30 (22 slots, no destructor) derived from a base whose constructor is
// sub_0996fe0 (TU 1027, base vtable 0x14ea020).  The functions are written as free functions
// on a void* object, the convention the callers in other TUs already use (unk/game-net.h,
// unk/game-ai.h); the class itself and its vtable are not emitted here.  Vtable slots
// (offset from vt_14b2c30 + 0x10):
//   +0x00 GetVersion   +0x08 sub_0418400  +0x10 sub_0418770  +0x18 sub_0418780
//   +0x20 sub_0418720  +0x28 sub_0418820  +0x30 sub_04187b0  +0x38 sub_0418970
//   +0x40 sub_0418980  +0x48 sub_04188e0  +0x50 sub_0418910  +0x58 sub_0418920
//   +0x60 sub_0418930  +0x68 sub_0418990  +0x70 sub_04189a0  +0x78 sub_04189b0
//   +0x80 sub_04189c0  +0x88 sub_04189d0  +0x90 sub_04189f0  +0x98 sub_0418a00
//   +0xa0 sub_0418940  +0xa8 sub_0418a10
//
// Frame stamps are clock frames in 1/300 s (divided by 300.0f, rodata 0x10d7e78/0x10d7e7c);
// 0xc0000000 means unset.  Two clocks are used: g_15c2aa0 +0x10 and g_156a480 +0x130.
//
// Left out (not written here):
//   0x418820  vf_28: operator new(0x70) + Unk_NetController_14aff40 constructor (0x37e400);
//             that class is declared file-locally in src/unsorted/tu_0395.cpp, not in a header.
//   0x418920, 0x418930  vf_58 / vf_60: return string literals that are access credentials
//             (an access key id and a secret key); not copied into the repository.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"       // U8..U64
#include "unk/startup.h"       // g_156a480, g_156a488
#include "unk/save.h"          // sub_09b0ec0, sub_09b0ed0
#include "unk/script.h"        // LookupPointer
#include "unk/bound-frame.h"   // Locator (needed by unk/game-ai.h)
#include "unk/game-ai.h"       // Unk_AiFrame, sub_0418770
#include "unk/game-net.h"

#define NET_INFO_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-info.cpp"

static_assert(offsetof(Unk_NetInfo, m_108) == 0x108, "Unk_NetInfo m_108");
static_assert(offsetof(Unk_NetInfo, m_138) == 0x138, "Unk_NetInfo m_138");
static_assert(offsetof(Unk_NetInfo, m_198) == 0x198, "Unk_NetInfo m_198");
static_assert(offsetof(Unk_NetInfo, m_4a0) == 0x4a0, "Unk_NetInfo m_4a0");
static_assert(offsetof(Unk_NetInfo, m_4cc) == 0x4cc, "Unk_NetInfo m_4cc");
static_assert(offsetof(Unk_NetInfo, m_4dc) == 0x4dc, "Unk_NetInfo m_4dc");
static_assert(offsetof(Unk_NetInfo, m_4e1) == 0x4e1, "Unk_NetInfo m_4e1");

// Script symbol 0x5798e676: a counted list of product-code strings [V 0x418885..0x4188a0].
// File-local: only sub_0418850 reads it.
struct Unk_NetInfoStringList
{
    I32                m_count;   // +0x00 [V] movsxd
    U8                 pad_04[4];
    const char* const* m_list;    // +0x08 [V]
};

// Frame counter of the clock g_15c2aa0 (+0x10). [V 0x418490]
static inline I32 Unk_NetInfoClock()
{
    return *(const I32*)(g_15c2aa0 + 0x10);
}

// Constructor body; inlined into the static initialiser 0x418a20 as well.  The 13-byte
// clears of +0x108 and +0x128 are overlapping qword stores (memset of 13 bytes); +0x128 and
// +0x12c are then set to 0xc0000000.  Store order as in the image.
static inline void Unk_NetInfoConstruct(Unk_NetInfo* p)
{
    sub_0996fe0(p);
    p->m_vtable = &vt_14b2c30[2];
    p->m_118 = 0;
    p->m_120 = 0;
    p->m_fc = 0;
    p->m_100 = 0;
    p->m_13c = 0;
    __builtin_memset(&p->m_108, 0, 13);   // m_108, m_10c, m_110, m_114
    __builtin_memset(&p->m_128, 0, 13);   // m_128, m_12c, m_130, m_134
    p->m_4d4 = -1;
    p->m_158 = 0xc;
    p->m_4a8 = 0;
    p->m_4b8 = 0;
    p->m_4bc = 0;
    p->m_4c0 = 0;
    p->m_4c8 = 0;
    p->m_4d0 = false;
    p->m_4d1 = false;
    p->m_12c = (I32)0xc0000000;
    p->m_128 = (I32)0xc0000000;
    p->m_4ad = 0;
    p->m_4d2 = true;
    p->m_4e0 = false;
    p->m_198[0] = 0;
    p->m_4e1 = false;
}

// @func 0x004182f0
// Constructor (no direct callers; the static initialiser has an inlined copy).
void sub_04182f0(void* pInfo)
{
    Unk_NetInfoConstruct((Unk_NetInfo*)pInfo);
}

// @func 0x00418400
// vf_08: dword +0x58 of the net game manager's current record, 0 without one.
U32 sub_0418400(void* pInfo)
{
    return sub_03fafe0(g_15d5d40) ? sub_03fafe0(g_15d5d40)[0x58 / 4] : 0;
}

// @func 0x00418430
bool sub_0418430(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_114;
}

// @func 0x00418440
void sub_0418440(void* pInfo, bool b)
{
    ((Unk_NetInfo*)pInfo)->m_114 = b;
}

// @func 0x00418450
bool sub_0418450(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_138 != 0;
}

// @func 0x00418460
void sub_0418460(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_138 = v;
}

// @func 0x00418470
Unk_AiFrame sub_0418470(void* pInfo)
{
    Unk_AiFrame f;
    f.m_value = ((Unk_NetInfo*)pInfo)->m_12c;
    return f;
}

// @func 0x00418480
Unk_AiFrame sub_0418480(void* pInfo)
{
    Unk_AiFrame f;
    f.m_value = ((Unk_NetInfo*)pInfo)->m_128;
    return f;
}

// @func 0x00418490
// Seconds from the g_15c2aa0 clock to m_12c, not below 0.
float sub_0418490(void* pInfo)
{
    const I32 now = Unk_NetInfoClock();   // Q14: clock read into a temporary first (register order)
    const float t = (float)(((Unk_NetInfo*)pInfo)->m_12c - now) / 300.0f;
    return (0.0f > t) ? 0.0f : t;
}

// @func 0x004184c0
// Same body as sub_0418580.
void sub_04184c0(void* pInfo, const I32* p)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    self->m_128 = Unk_NetInfoClock();
    self->m_12c = *p;
}

// @func 0x004184e0
// Same body as sub_0418470.
Unk_AiFrame sub_04184e0(void* pInfo)
{
    Unk_AiFrame f;
    f.m_value = ((Unk_NetInfo*)pInfo)->m_12c;
    return f;
}

// @func 0x004184f0
// Same body as sub_0418480.
Unk_AiFrame sub_04184f0(void* pInfo)
{
    Unk_AiFrame f;
    f.m_value = ((Unk_NetInfo*)pInfo)->m_128;
    return f;
}

// @func 0x00418500
// Seconds from the g_156a480 +0x130 clock to m_12c, not below 0.
float sub_0418500(void* pInfo)
{
    const I32 now = (I32)g_156a480->field_130;   // Q14: clock read into a temporary first (register order)
    const float t = (float)(((Unk_NetInfo*)pInfo)->m_12c - now) / 300.0f;
    return (0.0f > t) ? 0.0f : t;
}

// @func 0x00418530
void sub_0418530(void* pInfo)
{
    ((Unk_NetInfo*)pInfo)->m_130 = (I32)0xc0000000;
}

// @func 0x00418540
// Frames since m_130 on the g_156a480 +0x130 clock; an unset m_130 is first set to now.
Unk_AiFrame sub_0418540(void* pInfo)
{
    // Q14: m_130 is accessed through a plain I32* so the store may alias the clock field;
    // the original reloads field_130 after the store (0x418563), the struct-member form does not.
    I32* pStamp = &((Unk_NetInfo*)pInfo)->m_130;
    if (*pStamp == (I32)0xc0000000)
        *pStamp = (I32)g_156a480->field_130;
    Unk_AiFrame f;
    f.m_value = (I32)g_156a480->field_130 - *pStamp;
    return f;
}

// @func 0x00418580
void sub_0418580(void* pInfo, const I32* p)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    self->m_128 = Unk_NetInfoClock();
    self->m_12c = *p;
}

// @func 0x004185a0
// vf_00.  Bit 31 set, mode in bits 28..30, playlist in bits 20..27, (m_10c | m_110) in bits
// 12..19 and m_108 in bits 0..11.
U32 GetVersion(void* pInfo, U32 mode, U32 playlist)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    RECON_ASSERT((playlist & 0xFFFFFF00) == 0, "(playlist & 0xFFFFFF00) == 0", NET_INFO_FILE,
                 "GetVersion", 0x8e);
    RECON_ASSERT((mode & 0xFFFFFFF8) == 0, "(mode & 0xFFFFFFF8) == 0", NET_INFO_FILE,
                 "GetVersion", 0x8f);
    return (self->m_108 & 0xfff) | (((self->m_10c | self->m_110) & 0xff) << 12) |
           ((playlist & 0xff) << 20) | (mode << 28) | 0x80000000;
}

// @func 0x00418670
U32 sub_0418670(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_108;
}

// @func 0x00418680
void sub_0418680(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_108 = v;
}

// @func 0x00418690
void sub_0418690(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_10c = v;
}

// @func 0x004186a0
// m_110 = 1 when byte +0x2e3d of *g_156a488 is set, else 0 when m_4d1 is set, else v.
void sub_04186a0(void* pInfo, U32 v)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    self->m_110 = ((const U8*)g_156a488)[0x2e3d] ? 1 : (self->m_4d1 ? 0 : v);
}

// @func 0x004186d0
void sub_04186d0(void* pInfo)
{
    ((Unk_NetInfo*)pInfo)->m_4d1 = true;
}

// @func 0x004186e0
U32 sub_04186e0(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_118;
}

// @func 0x004186f0
void sub_04186f0(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_118 = v;
}

// @func 0x00418700
U32 sub_0418700(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_11c;
}

// @func 0x00418710
void sub_0418710(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_11c = v;
}

// @func 0x00418720
// vf_20.
bool sub_0418720(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_124;
}

// @func 0x00418730
// When b is true, calls slot +0x20 of g_16f12d8 (if it exists); then m_124 = b.
void sub_0418730(void* pInfo, bool b)
{
    void* pObj = g_16f12d8;
    // Q14: operand order b && pObj (both side-effect free); the image still tests pObj first.
    if (b && pObj)
        Unk_NetVSlot<void (*)(void*)>(pObj, 0x20)(pObj);
    ((Unk_NetInfo*)pInfo)->m_124 = b;
}

// @func 0x00418770
// vf_10 (the object is not used).
bool sub_0418770(void* p)
{
    return sub_03f3780(g_15d5d40);
}

// @func 0x00418780
// vf_18 (the object is not used).
void sub_0418780(void* pInfo, U32 a, U32 b, Unk_AiFrame frame)
{
    sub_03d9df0(a, b, frame);
}

// @func 0x004187b0
// vf_30: g_156921c when slot +0x20 of *g_156a488 returns true, else g_1569190.
void* sub_04187b0(void* pInfo)
{
    void* pGame = g_156a488;
    return Unk_NetVSlot<bool (*)(void*)>(pGame, 0x20)(pGame) ? (void*)g_156921c : (void*)g_1569190;
}

// @func 0x004187e0
// Dword +0xc of the product configuration of *g_156a488.
U32 sub_04187e0(void* pInfo)
{
    return *(const U32*)((const U8*)sub_09b0ec0((Unk_GameIface*)g_156a488) + 0xc);
}

// @func 0x00418800
// Address +0x10 of the product configuration of *g_156a488.
const U8* sub_0418800(void* pInfo)
{
    return (const U8*)sub_09b0ec0((Unk_GameIface*)g_156a488) + 0x10;
}

// @func 0x00418850
// m_4d2 = false when the product code (sub_09b0ed0) is in the script list 0x5798e676, else
// true.
void sub_0418850(void* pInfo)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    self->m_4d2 = true;
    const char* pCode = (const char*)sub_09b0ed0((Unk_GameIface*)g_156a488);
    const Unk_NetInfoStringList* pList = (const Unk_NetInfoStringList*)LookupPointer(0x5798e676);
    const I32 count = pList->m_count;
    const char* const* ppNames = pList->m_list;
    for (I32 i = 0; i < count; ++i) {
        if (strcmp(pCode, ppNames[i]) == 0) {
            self->m_4d2 = false;
            break;
        }
    }
}

// @func 0x004188e0
// vf_48.
void sub_04188e0(void* pInfo, const char* s)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    strncpy(self->m_198, s, 0x80);
    self->m_4e0 = self->m_198[0] != 0;
}

// @func 0x00418910
// vf_50.
const char* sub_0418910(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_198;
}

// @func 0x00418940
// vf_a0: a fixed numeric id string.
const char* sub_0418940(void* pInfo)
{
    return "482305538490386";
}

// @func 0x00418950
U32 sub_0418950(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_120;
}

// @func 0x00418960
void sub_0418960(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_120 = v;
}

// @func 0x00418970
// vf_38.
bool sub_0418970(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_4a8 == 2;
}

// @func 0x00418980
// vf_40.
bool sub_0418980(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_4e0;
}

// @func 0x00418990
// vf_68.
char* sub_0418990(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_218;
}

// @func 0x004189a0
// vf_70.
void sub_04189a0(void* pInfo, const char* s)
{
    strcpy(((Unk_NetInfo*)pInfo)->m_218, s);
}

// @func 0x004189b0
// vf_78.
U32 sub_04189b0(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_4a0;
}

// @func 0x004189c0
// vf_80.
void sub_04189c0(void* pInfo, U32 v)
{
    ((Unk_NetInfo*)pInfo)->m_4a0 = v;
}

// @func 0x004189d0
// vf_88: copies two bytes into m_4dc.
void sub_04189d0(void* pInfo, const U8* p)
{
    Unk_NetInfo* self = (Unk_NetInfo*)pInfo;
    self->m_4dc[0] = p[0];
    self->m_4dc[1] = p[1];
}

// @func 0x004189f0
// vf_90.
U8* sub_04189f0(void* pInfo)
{
    return ((Unk_NetInfo*)pInfo)->m_4dc;
}

// @func 0x00418a00
// vf_98.
U32 sub_0418a00(void* pInfo)
{
    return 0x239b;
}

// @func 0x00418a10
// vf_a8.
U32 sub_0418a10(void* pInfo)
{
    return 8;
}

// Dword 0x15dee00 just before g_15dee08: only written (0) by the static initialiser.  Direct
// rip store (internal in the image), but a never-read static store would be dropped, so it is
// defined non-static here (accessed through the GOT in this build).  Type and role UNRESOLVED.
I32 g_15dee00;

// @func 0x00418a20 sym=_GLOBAL__sub_I_net_info.cpp
// Static initialiser: g_15dee00 = 0, then the inlined constructor on g_15dee08.
static struct Unk_Init445
{
    Unk_Init445()
    {
        g_15dee00 = 0;
        Unk_NetInfoConstruct((Unk_NetInfo*)g_15dee08);
    }
} s_init445;
