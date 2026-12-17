// debug-selection.cpp
//
// TU 1209, 14 functions, 0x00a73c20 .. 0x00a7475b.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/debug-selection.cpp
//
// What it is: the debug process selection.  A StringIdSelection of process user
// ids (g_1769920, unk/text.h) edited from a debug menu: "select process by name"
// lists the processes found under "RootTree" (characters only, or a wider set,
// depending on a mode word), each item toggling the process in the selection.
// SelectAllCharactersForIGC adds or removes every character.  At most
// kMaxSelectedProcesses (0x200) processes are listed.
// Names from strings: ProcessSelection::Init (message), s_debugSelectionInited,
// UpdateSelectProcessByNameMenu, WalkUpdateSelectProcessByNameMenu,
// SelectAllCharactersForIGC, pSubMenu, pInfo, info.m_procCount,
// kMaxSelectedProcesses.  Menu functions (TU 1190 region) are INFERRED roles.
#include <stddef.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"   // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/text.h"      // StringIdSelection

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/debug-selection.cpp";

// Debug menu (TU 1190 region).  Menu 0xb0 bytes, item 0xa0 / 0x98 bytes.
struct Unk_DebugMenu;
struct Unk_DebugMenuItem;
typedef bool (*Unk_DebugMenuFn)(Unk_DebugMenuItem* pItem, int msg);   // msg 4: activate [I]
void sub_0a2d900(Unk_DebugMenu* pMenu, const char* name, void* a, void* b);   // 0xa2d900 menu ctor
void sub_0a2da80(Unk_DebugMenu* pMenu);                                        // 0xa2da80 delete all items
void sub_0a2db80(Unk_DebugMenu* pMenu, Unk_DebugMenuItem* pItem);              // 0xa2db80 append
void sub_0a2dc80(Unk_DebugMenu* pMenu, Unk_DebugMenuItem* pItem);              // 0xa2dc80 insert first [I]
void sub_0a2cdc0(Unk_DebugMenuItem* pItem, const char* name, Unk_DebugMenu* pSubMenu, Unk_DebugMenuFn fn,
                 void* data);                                                  // 0xa2cdc0 submenu item
void sub_0a2c830(Unk_DebugMenuItem* pItem, const char* name, Unk_DebugMenuFn fn, void* a, void* b); // 0xa2c830 function item
void sub_0a29930(Unk_DebugMenuItem* pItem, const char* name, Unk_DebugMenuFn fn, U64 data, void* a); // 0xa29930 bool item
void sub_0a29670(Unk_DebugMenuItem* pItem, const char* text, U32 color, void* a);   // 0xa29670 text item
U64  sub_0be8930(U32 id);    // 0xbe8930 pack a string id as item data
U32  sub_0be8910(U64 data);  // 0xbe8910 unpack it
Process* sub_07dbfd0(Process* p);   // 0x7dbfd0 checked downcast (game object class [I])

extern U8 g_1645530[];   // type record tested in mode 1 (characters [I])
extern U8 g_1646278[];   // type record tested in the other modes

// The selection: StringIdSelection constructed by sub_0a74750 (no static initialiser).
alignas(16) U8 g_1769920[0x30];
static inline StringIdSelection* Unk_Selection()
{
    return (StringIdSelection*)g_1769920;
}
static bool g_1769950;     // s_debugSelectionInited [N]
static U32  g_1769954[2];  // menu mode words (+0x50 of the menu points at one)

static const U32 kMaxSelectedProcesses = 0x200;

// Walk data (0x2010 bytes on the stack).
struct Unk_SelectProcessInfo
{
    U32 m_procCount;   // +0x00 [N 'info.m_procCount']
    bool m_overflow;   // +0x04 [V]
    U32 m_mode;        // +0x08 [V] 1: characters
    U32 pad_0c;
    struct {
        Unk_ProcessHandleRec* m_pRec;
        U32 m_id;
        U32 pad;
    } m_procs[kMaxSelectedProcesses];   // +0x10
};

// 'Memory::IsDebugMemoryAvailable()' is asserted unconditionally in this build:
// the check is compiled to false [I].
static inline bool Unk_IsDebugMemoryAvailable()
{
    return false;
}

// @func 0x00a73c20 sym=_ZL11sub_0a73c20PcmPKcz
// @func 0x00a73ce0 sym=_ZL11sub_0a73ce0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a73c20, sub_0a73ce0)

// @func 0x00a73e00
// Name: assert function name 'Init' (line 0x27), message 'ProcessSelection::Init()
// called more than once'.
void sub_0a73e00()
{
    RECON_ASSERTF(!g_1769950, "!s_debugSelectionInited", s_file, "Init", 0x27,
                  "ProcessSelection::Init() called more than once");
    g_1769950 = true;
}

// @func 0x00a73e80
// Empty (role UNRESOLVED).
void sub_0a73e80()
{
}

// @func 0x00a73e90
// INFERRED: the selection (76 callers).
StringIdSelection* sub_0a73e90()
{
    return Unk_Selection();
}

void UpdateSelectProcessByNameMenu(Unk_DebugMenu* pSubMenu);
static bool sub_0a74260(Unk_DebugMenuItem* pItem, int msg);
static bool sub_0a74630(Unk_DebugMenuItem* pItem, int msg);
static bool WalkUpdateSelectProcessByNameMenu(Process* p, void* pData);

// @func 0x00a73ea0
// INFERRED: build the "select process by name" submenu item; `mode` picks the
// mode word g_1769954[mode].
Unk_DebugMenuItem* sub_0a73ea0(const char* itemName, const char* menuName, U32 mode)
{
    Unk_DebugMenu* pMenu = (Unk_DebugMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, menuName, NULL, NULL);
    g_1769954[0] = 0;
    g_1769954[1] = 1;
    *(U32**)((U8*)pMenu + 0x50) = &g_1769954[mode];
    UpdateSelectProcessByNameMenu(pMenu);
    Unk_DebugMenuItem* pItem = (Unk_DebugMenuItem*)operator new(0xa0);
    sub_0a2cdc0(pItem, itemName, pMenu, sub_0a74260, NULL);
    return pItem;
}

// @func 0x00a73f30
// Name: assert function name (lines 0x9a, 0x9b, 0xaa).
void UpdateSelectProcessByNameMenu(Unk_DebugMenu* pSubMenu)
{
    RECON_ASSERT(pSubMenu, "pSubMenu", s_file, "UpdateSelectProcessByNameMenu", 0x9a);
    RECON_ASSERT(Unk_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()", s_file,
                 "UpdateSelectProcessByNameMenu", 0x9b);
    Unk_SelectProcessInfo info;
    Unk_AllocContext ctx;
    *(U32*)&ctx = 0xa;   // debug memory context
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(pSubMenu);
    for (U32 i = 0; i < kMaxSelectedProcesses; ++i) {
        info.m_procs[i].m_pRec = NULL;
        info.m_procs[i].m_id = 0;
    }
    info.m_procCount = 0;
    info.m_overflow = false;
    info.m_mode = **(U32**)((U8*)pSubMenu + 0x50);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkUpdateSelectProcessByNameMenu, &info);
    if (info.m_procCount != 0) {
        RECON_ASSERT(info.m_procCount <= kMaxSelectedProcesses,
                     "info.m_procCount <= DebugSelection::kMaxSelectedProcesses", s_file,
                     "UpdateSelectProcessByNameMenu", 0xaa);
        for (U32 i = 0; i < info.m_procCount; ++i) {
            Process* p = Unk_ProcessFromHandle(info.m_procs[i].m_pRec, info.m_procs[i].m_id);
            if (!p)
                continue;
            const StringId32 userId = p->field_a8;
            Process* pObj = sub_07dbfd0(p);
            const char* schema = "state script";
            if (pObj) {
                schema = pObj->vf_138() ? "" : pObj->field_28;
                if (!schema)
                    schema = "unknown schema";
            }
            char label[0x200];
            snprintf(label, sizeof(label), "%s (%s)", "unknown", schema);
            Unk_DebugMenuItem* pItem = (Unk_DebugMenuItem*)operator new(0xa0);
            sub_0a29930(pItem, label, sub_0a74630, sub_0be8930(userId), NULL);
            sub_0a2db80(pSubMenu, pItem);
        }
        if (info.m_overflow) {
            Unk_DebugMenuItem* pItem = (Unk_DebugMenuItem*)operator new(0x98);
            sub_0a29670(pItem, "@ WARNING: too many processes - some not selectable @", 0xffffc0c0, NULL);
            sub_0a2dc80(pSubMenu, pItem);
        }
    }
    PopAllocator();
}

// @func 0x00a74260 sym=_ZL11sub_0a74260P17Unk_DebugMenuItemi
// INFERRED: submenu item callback: rebuild the list when activated.
static bool sub_0a74260(Unk_DebugMenuItem* pItem, int msg)
{
    if (msg == 4) {
        Unk_DebugMenu* pMenu = *(Unk_DebugMenu**)((U8*)pItem + 0x98);
        if (pMenu)
            UpdateSelectProcessByNameMenu(pMenu);
    }
    return true;
}

static bool sub_0a742c0(Unk_DebugMenuItem* pItem, int msg);

// @func 0x00a74280
// INFERRED: "clear selection" menu item.
Unk_DebugMenuItem* sub_0a74280(const char* name)
{
    Unk_DebugMenuItem* pItem = (Unk_DebugMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, name, sub_0a742c0, NULL, NULL);
    return pItem;
}

// @func 0x00a742c0 sym=_ZL11sub_0a742c0P17Unk_DebugMenuItemi
// INFERRED: clears the selection when activated.
static bool sub_0a742c0(Unk_DebugMenuItem* pItem, int msg)
{
    if (msg == 4)
        Unk_Selection()->sub_0beadc0();
    return true;
}

// @func 0x00a742e0
// Name: assert function name 'SelectAllCharactersForIGC' (line 0x120).
void SelectAllCharactersForIGC(bool select)
{
    Unk_SelectProcessInfo info;
    for (U32 i = 0; i < kMaxSelectedProcesses; ++i) {
        info.m_procs[i].m_pRec = NULL;
        info.m_procs[i].m_id = 0;
    }
    info.m_procCount = 0;
    info.m_overflow = false;
    info.m_mode = 1;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkUpdateSelectProcessByNameMenu, &info);
    if (info.m_procCount == 0)
        return;
    RECON_ASSERT(info.m_procCount <= kMaxSelectedProcesses, "info.m_procCount <= kMaxSelectedProcesses",
                 s_file, "SelectAllCharactersForIGC", 0x120);
    if (select) {
        for (U32 i = 0; i < info.m_procCount; ++i) {
            Process* p = Unk_ProcessFromHandle(info.m_procs[i].m_pRec, info.m_procs[i].m_id);
            if (p && sub_07dbfd0(p))
                Unk_Selection()->sub_0beab90(p->field_a8);
        }
    } else {
        for (U32 i = 0; i < info.m_procCount; ++i) {
            Process* p = Unk_ProcessFromHandle(info.m_procs[i].m_pRec, info.m_procs[i].m_id);
            if (p && sub_07dbfd0(p))
                Unk_Selection()->sub_0beac50(p->field_a8);
        }
    }
}

// @func 0x00a74550 sym=_ZL33WalkUpdateSelectProcessByNameMenuP7ProcessPv
// Name: assert function name (expr 'pInfo', line 0x5f).  Collects matching processes;
// stops (false) once the list is full.  Other modes also accept user id SID
// 0xc013a7cd (string UNRESOLVED).
static bool WalkUpdateSelectProcessByNameMenu(Process* p, void* pData)
{
    Unk_SelectProcessInfo* pInfo = (Unk_SelectProcessInfo*)pData;
    RECON_ASSERT(pInfo, "pInfo", s_file, "WalkUpdateSelectProcessByNameMenu", 0x5f);
    const U64 n = pInfo->m_procCount;
    if (n > kMaxSelectedProcesses - 1) {
        pInfo->m_overflow = true;
        return false;
    }
    bool add;
    if (pInfo->m_mode == 1)
        add = Unk_TypeRecordIsA(p->field_38, g_1645530);
    else
        add = Unk_TypeRecordIsA(p->field_38, g_1646278) || p->field_30 == 0xc013a7cd;
    if (add) {
        pInfo->m_procCount = (U32)n + 1;
        pInfo->m_procs[n].m_pRec = p->m_pHandle;
        pInfo->m_procs[n].m_id = p->field_8c;
    }
    return true;
}

// @func 0x00a74630 sym=_ZL11sub_0a74630P17Unk_DebugMenuItemi
// INFERRED: per-process item callback.  Returns whether the process is selected
// (through its snapshot's user id); activation toggles it.
static bool sub_0a74630(Unk_DebugMenuItem* pItem, int msg)
{
    const StringId32 id = sub_0be8910(*(U64*)((U8*)pItem + 0x50));
    Process* p = sub_0a7a3d0(&g_1769bb0, id);
    bool selected = false;
    if (p) {
        Unk_ProcessHandleRec* pRec = p->m_pHandle;
        if (pRec && p->field_8c) {
            Process* q = pRec->m_pProcess;
            if (q && q->field_8c == p->field_8c) {
                ProcessSnapshot* pSnap = (ProcessSnapshot*)q->field_80;
                if (pSnap && sub_0a73a90(pSnap) && q->field_80 &&
                    Unk_TypeRecordIsA(((ProcessSnapshot*)q->field_80)->m_pTypeRecord, sub_0a73930()))
                    selected = Unk_Selection()->sub_0bead10(((ProcessSnapshot*)q->field_80)->field_20);
            }
        }
    }
    if (msg == 4) {
        if (p) {
            if (selected)
                Unk_Selection()->sub_0beac50(id);
            else
                Unk_Selection()->sub_0beab90(id);
            selected = !selected;
        } else {
            Unk_Selection()->sub_0beac50(id);
            selected = false;
        }
    }
    return selected;
}

// @func 0x00a74750
// INFERRED: construct the selection object (StringIdSelection::StringIdSelection).
void sub_0a74750()
{
    new (g_1769920) StringIdSelection();
}
