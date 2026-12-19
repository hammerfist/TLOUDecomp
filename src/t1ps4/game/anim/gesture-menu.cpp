// t1ps4/src/game/anim/gesture-menu.cpp (TU 320, 0x27cdb0..0x27d3c9, 6 functions).
// Reconstruction by opus55-speech-1.  Path, PopulateGestureMenu, the assert
// 'Memory::IsDebugMemoryAvailable()' and the menu labels come from the strings.
//
// The debug menu "Gestures": four debug switches, and one sub-menu entry per gesture
// script symbol (symbol type 0xaadf2adc) of two script modules; executing an entry
// sends event 0x89a73df with the gesture's name id to the selected processes, or to
// every process when none is selected.  Label formatting that the final build strips
// leaves empty names (see sub_027d040).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // Process, Unk_ProcessFromHandle, g_1769bb0, sub_0a7a750
#include "unk/startup.h"   // PushAllocator / PopAllocator, g_156a488

#define GESTURE_MENU_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/anim/gesture-menu.cpp"

// ---------------------------------------------------------------------------
// Debug menu API (TU 1158, provisional; as in ss-menu.cpp).
// ---------------------------------------------------------------------------
struct Unk_DMenu { U8 pad_00[0xb0]; };   // 0xb0 bytes
struct Unk_DMenuItem                    // 0xa0 bytes
{
    U8          pad_00[0x28];
    const char* m_name;       // +0x28 [V]
    U8          pad_30[0x68];
    Unk_DMenu*  m_pSubMenu;   // +0x98 [V]
};
typedef bool (*Unk_DMenuCallback)(Unk_DMenuItem* pItem, I32 msg);   // 4 = execute, 0 = open [I]
void           sub_0a2d900(Unk_DMenu* m, const char* name, U32 a, U32 b);
void           sub_0a2cdc0(Unk_DMenuItem* it, const char* name, Unk_DMenu* sub, Unk_DMenuCallback cb, U64 a);
void           sub_0a2c830(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a);
void           sub_0a29830(Unk_DMenuItem* it, const char* name, bool* pValue);
void           sub_0a29510(Unk_DMenuItem* it);                         // separator (0x90 bytes)
void           sub_0a2dcc0(Unk_DMenu* m, Unk_DMenuItem* it);           // append
void           sub_0a2dc80(Unk_DMenu* m, Unk_DMenuItem* it);           // append [I]
void           sub_0a2db80(Unk_DMenu* m, Unk_DMenuItem* it);           // insert [I]
void           sub_0a2da80(Unk_DMenu* m);                              // remove all items [I]
Unk_DMenuItem* sub_0a2de60(Unk_DMenu* m, const char* name, U64 a);     // find by name [I]
void           ReadShortcutFile(void* pMenuMgr, const char* path);    // dmenu-cfg.cpp

// script-manager.cpp: walk the symbols of a module.
typedef void (*Unk_ScriptSymbolFn)(void* ctx, U32 nameId, U32 typeId, U64 value);
void sub_0bbf910(Unk_ScriptSymbolFn fn, U32 moduleId, void* ctx);

// gesture-util.cpp
bool sub_027ebf0();
void sub_027ec00();

// process.cpp / tu_1213.cpp: selected processes.
struct StringIdSelection;
StringIdSelection* sub_0a73e90();
struct Unk_ProcessHandleOut
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;
    Unk_ProcessHandleOut() : m_pRec(NULL), m_id(0) {}
};
U32 sub_0a75ae0(StringIdSelection* pSel, Unk_ProcessHandleOut* pOut, U32 maxCount);

Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);

extern U8    g_15761d0[];   // anim debug switches (bytes +0x253, +0x258, +0x259, +0x25a) [V]
extern void* g_156abf0;     // the debug menu manager [I]

// Final build: debug memory is never available, so the assert always fires.
static inline bool Memory_IsDebugMemoryAvailable() { return false; }

// Sends event 0x89a73df (play gesture) with the gesture name id to a process.
static inline void Unk_SendGestureEvent(Unk_ProcessHandleRec* pRec, U32 pid, StringId32 gestureId)
{
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;   // string id: only the low 32 bits are written [V]
    *(U32*)&p0.m_value = gestureId;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, NULL, 0, 0x89a73df, pRec, pid, &p0, &p1, &p2, &p3);
}

static bool sub_027d000(Unk_DMenuItem* pItem, I32 msg);
void PopulateGestureMenu(Unk_DMenu* pMenu);

// @func 0x0027cdb0
// Adds "Gestures..." to pParent.  No direct callers found.
void sub_027cdb0(Unk_DMenu* pParent)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Gestures", 0, 0);
    PopulateGestureMenu(pMenu);
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Gestures...", pMenu, sub_027d000, 0);
    sub_0a2dcc0(pParent, it);
}

static void sub_027d040(void* ctx, U32 nameId, U32 typeId, U64 value);

static bool s_populatedBefore;   // 0x1588648 [V]

// @func 0x0027ce30
// PopulateGestureMenu (string-evidence, assert line 0x77).
void PopulateGestureMenu(Unk_DMenu* pMenu)
{
    RECON_ASSERT(Memory_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()",
                 GESTURE_MENU_FILE, "PopulateGestureMenu", 0x77);
    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(pMenu);
    sub_0bbf910(sub_027d040, 0xec7867e6, pMenu);
    sub_0bbf910(sub_027d040, 0x39dfbeaf, pMenu);

    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dc80(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Base-Layer Gesture Range", (bool*)&g_15761d0[0x25a]);
    sub_0a2dc80(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Disable Look/Aim Gestures", (bool*)&g_15761d0[0x258]);
    sub_0a2dc80(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Base-Layer Gesture Names (con)", (bool*)&g_15761d0[0x259]);
    sub_0a2dc80(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Enable Gesture Debug Draw", (bool*)&g_15761d0[0x253]);
    sub_0a2dc80(pMenu, it);

    if (!((U8*)g_156a488)[0x2e3d] && s_populatedBefore)
        ReadShortcutFile(g_156abf0, "cfg/devmenu_shortcut.cfg");
    s_populatedBefore = true;
    PopAllocator();
}

// @func 0x0027d000
// Opening "Gestures...": rebuild the sub-menu when the gesture data changed.
static bool sub_027d000(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 0 && sub_027ebf0()) {
        if (Unk_DMenu* pSub = pItem->m_pSubMenu) {
            sub_027ec00();
            PopulateGestureMenu(pSub);
        }
    }
    return false;
}

static bool sub_027d150(Unk_DMenuItem* pItem, I32 msg);

// @func 0x0027d040
// Symbol callback: for each gesture symbol (type 0xaadf2adc, except two ids) find or
// add a sub-menu and give it an entry that plays the gesture.  The labels are built
// into a local buffer by code the final build strips, so they are empty.
static void sub_027d040(void* ctx, U32 nameId, U32 typeId, U64 value)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)ctx;
    if (typeId != 0xaadf2adc)
        return;
    U32 kind = *(const U32*)(value + 0x80);
    if (kind == 0xa399fa92 || kind == 0xe83a8507)
        return;
    char label[0x80];
    label[0] = '\0';   // INFERRED: formatting stripped in the final build
    Unk_DMenuItem* pItem = sub_0a2de60(pMenu, label, 0);
    if (pItem == NULL) {
        pItem = (Unk_DMenuItem*)operator new(0xa0);
        Unk_DMenu* pSub = (Unk_DMenu*)operator new(0xb0);
        sub_0a2d900(pSub, label, 0, 0);
        sub_0a2cdc0(pItem, label, pSub, NULL, 0);
        sub_0a2db80(pMenu, pItem);
    }
    typedef bool (*FnIsMenu)(Unk_DMenuItem*);
    if (!(*(FnIsMenu* const*)pItem)[0x40 / 8](pItem))
        return;
    if (Unk_DMenu* pSub = pItem->m_pSubMenu) {
        Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2c830(it, "", sub_027d150, 0, 0);
        sub_0a2db80(pSub, it);
    }
}

static bool sub_027d330(Process* pProcess, void* pData);

// @func 0x0027d150
// Execute: play the gesture named by the item on the selected processes (up to 0x200),
// or on every process when none received it.
static bool sub_027d150(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg != 4)
        return true;
    // UNRESOLVED: the type of the second word; the gesture id sits in an 8-byte slot [V 0x27d17b].
    struct { StringId32 value; U32 unk; } gestureId;
    gestureId.value = StringToStringId(pItem->m_name, true);
    Unk_ProcessHandleOut handles[0x200];
    U32 n = sub_0a75ae0(sub_0a73e90(), handles, 0x200);
    I32 sent = 0;
    for (U32 i = 0; i < n; i++) {
        if (Process* p = Unk_ProcessFromHandle(handles[i].m_pRec, handles[i].m_id)) {
            Unk_SendGestureEvent(*(Unk_ProcessHandleRec**)((U8*)p + 0x78), p->field_8c, gestureId.value);
            sent++;
        }
    }
    if (sent == 0)
        sub_0a7a750(&g_1769bb0, *(Process**)((U8*)&g_1769bb0 + 0xc8), sub_027d330, &gestureId.value);
    return true;
}

// @func 0x0027d330
// Process-walk callback: send the gesture event to every process.
static bool sub_027d330(Process* pProcess, void* pData)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 pid = 0;
    if (pProcess) {
        pRec = *(Unk_ProcessHandleRec**)((U8*)pProcess + 0x78);
        pid = pProcess->field_8c;
    }
    Unk_SendGestureEvent(pRec, pid, *(const StringId32*)pData);
    return true;
}
