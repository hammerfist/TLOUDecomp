// Reconstruction of gamelib/state-script/ss-menu.cpp (TU 758, 0x76a0d0..0x76d595,
// 28 functions).  Source path from the assert text
// 'c:/perforce/.../shared/src/gamelib/state-script/ss-menu.cpp'.
//
// What it is: the "State Scripts..." developer menu.  0x76a600 builds the menu
// (labels are the image's own strings), the other functions are its item
// callbacks and the two dynamic submenus:
//   * "Select State Script" / "Manually Spawn State Script": one submenu per script
//     group (StateScript options +0x00), items for the running instances
//     (select mode, process walk) or for the spawnable scripts (spawn mode,
//     manager script table);
//   * "Select Igc": one toggle per running IGC name, kept in g_163b248/g_163b250.
// Function names come from __FUNCTION__ strings of asserts (RepopulateScript-
// SelectionMenu, PopulateScriptSelectionSubMenu, WalkCount/WalkGather...,
// AddItem, Compare, UpdateSelectIgcByNameMenu, QuickSort); everything else is a
// placeholder with an INFERRED role.
//
// The debug menu API (TU 1158, 0xa29510..0xa2f3d0) and the manager g_1642b90
// fields are declared locally below as provisional views (unk/level.h has an
// older partial view of the same menu types; it is not included here).
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/process.h"      // Process, Unk_ProcessFromHandle, g_1769bb0, sub_0a7a750
#include "unk/simd-vec.h"     // Unk_Vec4
#include "unk/startup.h"      // PushAllocator / PopAllocator, sub_0c812c0, sub_0c84610, sub_0c84a70
#include "unk/state-script.h"

#define SS_MENU_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-menu.cpp"

// ---------------------------------------------------------------------------
// Debug menu API (TU 1158).  Provisional; layouts only where this TU reads them.
// ---------------------------------------------------------------------------
class Unk_DMenu;
struct Unk_DMenuItem                  // 0xa0 bytes (function / bool / submenu items) [V operator new]
{
    U8          pad_00[0x28];
    const char* m_name;                // +0x28 [V] label (spawn callback turns it into the script id)
    Unk_DMenu*  m_pParent;             // +0x30 [V] menu holding the item ("Toggle All" walks it)
    U8          pad_38[0x18];
    U64         m_data;                // +0x50 [V] user data
    U8          pad_58[0x40];
    Unk_DMenu*  m_pSubMenu;            // +0x98 [V] submenu of a submenu item
};
class Unk_DMenu                       // 0xb0 bytes [V operator new]; deleted through slot +8
{
public:
    virtual ~Unk_DMenu();
    U8  pad_08[0x7c];
    I32 m_numItems;                    // +0x84 [V]
    U8  pad_88[0x28];
};
typedef bool (*Unk_DMenuCallback)(Unk_DMenuItem* pItem, I32 msg);   // msg 4 = execute, 0 = open [I]

void           sub_0a2d900(Unk_DMenu* m, const char* name, U32 a, U32 b);                        // menu ctor
void           sub_0a2cdc0(Unk_DMenuItem* it, const char* name, Unk_DMenu* sub, Unk_DMenuCallback cb, U64 a); // submenu item
void           sub_0a2c830(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a); // function item
void           sub_0a29930(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a); // toggle item (callback state)
void           sub_0a29830(Unk_DMenuItem* it, const char* name, bool* pValue);                    // bool item
void           sub_0a29510(Unk_DMenuItem* it);                                                     // separator (0x90 bytes)
void           sub_0a2b960(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, I32 width,
                           const char* fmt, float* pValue);                                       // float item (200 bytes)
void           sub_0a2bc70(Unk_DMenuItem* it, float lo, float hi);                                // float range
void           sub_0a2bce0(Unk_DMenuItem* it, float step, float fineStep);                        // float steps [I]
void           sub_0a2ae00(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, I32 width,
                           const char* fmt, I32* pValue, U32 a);                                  // int item (200 bytes)
void           sub_0a2b040(Unk_DMenuItem* it, I32 lo, I32 hi);                                    // int range
float          sub_0a2bbd0(Unk_DMenuItem* it, I32 msg, float next);                                           // float item handler
I32            sub_0a29e90(Unk_DMenuItem* it, I32 msg, I32 next, I32);                                           // int item handler
void           sub_0a2dcc0(Unk_DMenu* m, Unk_DMenuItem* it);                                      // append item
void           sub_0a2da80(Unk_DMenu* m);                                                         // remove all items [I]
Unk_DMenuItem* sub_0a2d410(Unk_DMenu* m, I32 index);                                              // item by index
U32            sub_0a2f3d0(Unk_DMenu* m);                                                         // save selection [I]
void           sub_0a2f2a0(Unk_DMenu* m, U32 saved);                                              // restore selection [I]

// ---------------------------------------------------------------------------
// Other callees (owners in brackets; provisional).
// ---------------------------------------------------------------------------
uint32_t sub_0be8910(uint64_t v);                  // TU 1381 identity (menu data -> string id)
uint32_t sub_0be8930(uint32_t v);                  // TU 1381 identity (string id -> menu data)
uint32_t StringToStringId(const char* str, bool flag);   // 0xbe85e0
struct Unk_NamedId { const char* m_name; StringId32 m_id; };
Unk_NamedId sub_0bc2900(const char* const* pName);       // script-manager.cpp: {name, SID(name)}
struct StringIdSelection;
StringIdSelection* sub_0a73e90();                  // debug selection [process.cpp]
Process*  sub_0a75a60(StringIdSelection* pSel);    // tu_1213.cpp: selected process
void      sub_0a7a870(Unk_ProcessMgr* mgr, U32 typeId);   // process-mgr.cpp: kill all of a type [I]
Process*  sub_07dbfd0(Process* p);                 // checked downcast (game object class) [I]
U32       sub_07e3d70(Process* pObj);              // IGC name id of a game object [I]
Unk_Vec4  sub_07dcbe0(Process* pObj);              // bounding sphere (xyz centre, w radius) [I]
void      sub_0c74340(Unk_Vec4* s, const Unk_Vec4& o);    // tu_1499.cpp: grow sphere
Unk_Vec4  sub_0c6e230(const Unk_Vec4& a, const Unk_Vec4& b, bool keepA);   // tu_1485.cpp
SsInstance* sub_0764c10(Process* p);               // SsInstance of a process (ss-instance.cpp)
StringId32 sub_076f610(const StateScript* pScript); // TU 761, name ID

struct Unk_CamFocus { Unk_Vec4 m_pos; Unk_Vec4 m_dir; };   // [I]
void*     sub_0748060(I32 index);                  // manual camera of player `index` [I]
void      sub_074a570(void* pCam, const Unk_CamFocus* pFocus);

extern U8  g_167af58[];        // type record (SsProcess) used in the is-a test of 0x76a590 [I]
extern U8  g_172db10[];        // camera globals; +0x260 offset direction [I]
extern float g_1520558;        // [V] 1.1 distance scale
extern float g_15205d0;        // [V] 20.0 default audio prefetch radius
static U32 g_15205d4 = 0xffffffff;          // [V] -1 initially; manager change counter last seen by the spawn menu
extern U8  g_15207a0[];        // [V] +0x2a / +0x2b NPC script history options
extern bool g_17697f8;         // [V] "Disable Deferred Events"
extern U32  g_163b248;         // [V] number of selected IGC name ids
extern U32* g_163b250;         // [V] selected IGC name ids (0x200 entries, allocated on first use)
extern bool g_163b258;         // [V] "Show Script Annotations"

// View of the manager g_1642b90 (TU 765) as far as this menu uses it.  [V offsets]
struct Unk_SsManagerMenuView
{
    Unk_ProcessHandleRec* m_pEmailRec;      // +0x00 process whose log is emailed
    U32   m_emailPid;                       // +0x08
    U32   pad_0c;
    I32   m_ttyVerbosity;                   // +0x10
    I32   m_ttyVerbosityAnim;               // +0x14
    I32   m_ttyVerbosityUpdate;             // +0x18
    float m_showRadius;                     // +0x1c
    U8    pad_20[8];
    bool  m_restartAfter;                   // +0x28 'Restart Current State After (mr)'
    bool  m_hideMessages;                   // +0x29
    bool  m_ttyUnselected;                  // +0x2a
    bool  m_showAll;                        // +0x2b
    bool  m_showScripts;                    // +0x2c
    bool  m_showRegion;                     // +0x2d
    bool  m_showVox;                        // +0x2e
    U8    pad_2f;
    bool  m_profile;                        // +0x30
    bool  m_dumpCallStack;                  // +0x31
    bool  m_logIgc;                         // +0x32
    bool  m_logIgc2d;                       // +0x33
    bool  m_logIgcFile;                     // +0x34
    bool  m_showDetails;                    // +0x35
    bool  m_noSource;                       // +0x36
    bool  m_showSourceFiles;                // +0x37
    bool  m_deferredStats;                  // +0x38
    bool  m_resetDeferredStats;             // +0x39
    bool  m_showTags;                       // +0x3a
    bool  m_showVariables;                  // +0x3b
    bool  m_showFacts;                      // +0x3c
    bool  m_showContinuations;              // +0x3d
    bool  m_showKilledGroups;               // +0x3e
    bool  m_show2d;                         // +0x3f
    U8    pad_40[2];
    bool  m_noAudioPrefetch;                // +0x42
    bool  m_showAllPrefetch;                // +0x43
    bool  m_showActivePrefetch;             // +0x44
};
#define SS_MENU_MGR (*(Unk_SsManagerMenuView*)&g_1642b90)

// Manager script table (TU 765): bucket iteration returned in rax:rdx.  [V]
struct Unk_SsScriptNode { Unk_SsScriptNode* m_pNext; U8 pad_08[0xc]; StringId32 m_scriptId; };   // id at +0x14
struct Unk_SsScriptIter { Unk_SsScriptNode** m_pBucket; Unk_SsScriptNode* m_pNode; };
Unk_SsScriptIter sub_0775b80(Unk_SsManager* pMgr);   // begin
Unk_SsScriptIter sub_0775bc0(Unk_SsManager* pMgr);   // end

static inline void Unk_SsScriptIterNext(Unk_SsScriptIter& it)
{
    if (it.m_pNode)
        it.m_pNode = it.m_pNode->m_pNext;
    while (it.m_pNode == NULL)
        it.m_pNode = *++it.m_pBucket;
}

// IGC list filled by sub_0776a80 (0xc30 bytes on the stack).  [V offsets, I roles]
struct Unk_SsIgcEntry { Process* m_pObj; float m_time; U32 pad_0c; };
struct Unk_SsIgcList
{
    U32             m_count;          // +0x000
    U32             pad_04;
    Unk_SsIgcEntry  m_storage[128];   // +0x008
    Unk_SsIgcEntry* m_sorted[128];    // +0x808 [V] read by 0x76a0d0
    U8              pad_c08[0x28];
};

// bigsort.h QuickSort (Numerical Recipes, see msg-mem.cpp sub_0c86420).  INFERRED
// template; inlined with strcmp in 0x76b0f0 / 0x76cd00, out of line in 0x76c8e0.
template <class T, class Cmp>
static inline void Unk_QuickSort(T* arr, U32 n, Cmp cmp, I32* istack, U32 bufferSize)
{
    I32 ir = (I32)n - 1;
    I32 l = 0;
    I32 jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (I32 j = l + 1; j <= ir; ++j) {
                T a = arr[j];
                I32 i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(arr[i], a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const I32 k = (l + ir) >> 1;
            T t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) { t = arr[l]; arr[l] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l + 1], arr[ir]) > 0) { t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l], arr[l + 1]) > 0) { t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t; }
            I32 i = l + 1;
            I32 j = ir;
            T a = arr[l + 1];
            for (;;) {
                do ++i; while (i <= j && cmp(arr[i], a) < 0);
                do --j; while (j >= i && cmp(arr[j], a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (I32)bufferSize, "jstack <= (I32)bufferSize",
                         ".\\corelib/util/bigsort.h", "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

static inline int Unk_StrCmp(const char* a, const char* b) { return strcmp(a, b); }

// Item list of PopulateScriptSelectionSubMenu (names from the AddItem / Compare
// asserts 'm_count < m_capacity', 'pItemA', 'pItemB'; class name UNRESOLVED).
struct Unk_SsMenuScriptItem            // 0x20 bytes
{
    Unk_ProcessHandleRec* m_pRec;      // +0x00 process handle (select mode)
    U32         m_pid;                 // +0x08
    U32         pad_0c;
    const char* m_name;                // +0x10 label
    bool        m_owned;               // +0x18 m_name was copied
    U8          pad_19[7];
};
struct Unk_SsMenuScriptList
{
    const char*            m_group;    // +0x00 group filter (NULL = ungrouped)
    Unk_SsMenuScriptItem*  m_items;    // +0x08
    Unk_SsMenuScriptItem** m_ptrs;     // +0x10 sorted view
    U32                    m_capacity; // +0x18
    U32                    m_count;    // +0x1c

    void AddItem(const char* name, Process* pProcess, bool copy);
    static int Compare(const Unk_SsMenuScriptItem* pItemA, const Unk_SsMenuScriptItem* pItemB);
};
struct Unk_SsMenuCountData { const char* m_group; U32 m_count; };

typedef int (*Unk_SsMenuItemCompare)(const Unk_SsMenuScriptItem*, const Unk_SsMenuScriptItem*);

bool sub_076a340(U32 igcId);
bool sub_076bbd0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076bc20(Unk_DMenuItem* pItem, I32 msg);
bool sub_076bc40(Unk_DMenuItem* pItem, I32 msg);
bool sub_076bc90(Unk_DMenuItem* pItem, I32 msg);
bool sub_076bcb0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076bcd0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a0d0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a380(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a3c0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a4e0(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a570(Unk_DMenuItem* pItem, I32 msg);
bool sub_076a590(Unk_DMenuItem* pItem, I32 msg);
bool sub_076d370(Unk_DMenuItem* pItem, I32 msg);
bool sub_076d420(Unk_DMenuItem* pItem, I32 msg);
bool sub_076d580(Unk_DMenuItem* pItem, I32 msg);
void RepopulateScriptSelectionMenu(Unk_DMenu* pMenu, bool selectMode);
bool PopulateScriptSelectionSubMenu(Unk_DMenu* pMenu, const char* group, bool selectMode, bool addToggleAll);
bool WalkCountSelectableScriptInstances(Process* pProcess, void* pData);
bool WalkGatherSelectableScriptInstances(Process* pProcess, void* pData);
void sub_076c8e0(Unk_SsMenuScriptItem** arr, U32 n, Unk_SsMenuItemCompare cmp, I32* istack, U32 bufferSize);
void sub_076ccc0(SsInstance* pInst, void* pData);
void UpdateSelectIgcByNameMenu(Unk_DMenu* pSubMenu);
bool sub_076d390(Process* pProcess, void* pData);

// @func 0x0076a0d0
// "Focus Manual Cam on Current IGC" (toggle item; acts on msg 4 only).  Bounds the
// running IGC objects (only the selected IGC names when "Log IGC Animations" is on
// and a selection exists; otherwise those within 5 s of the first) and points
// the manual camera at the sphere.  INFERRED role.
bool sub_076a0d0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg != 4)
        return false;

    Unk_SsIgcList list;
    sub_0776a80(&list);
    if (list.m_count == 0)
        return true;

    bool have = false;
    Unk_Vec4 sphere(_mm_setzero_ps());
    if (SS_MENU_MGR.m_logIgc && g_163b248 != 0) {
        for (U32 i = 0; i < list.m_count; ++i) {
            Unk_SsIgcEntry* e = list.m_sorted[i];
            if (e == NULL || e->m_pObj == NULL)
                continue;
            Process* pObj = e->m_pObj;
            if (!sub_076a340(sub_07e3d70(pObj)))
                continue;
            Unk_Vec4 s = sub_07dcbe0(pObj);
            if (!have)
                sphere = s;
            else
                sub_0c74340(&sphere, s);
            have = true;
        }
    } else {
        for (U32 i = 0; i < list.m_count; ++i) {
            Unk_SsIgcEntry* e = list.m_sorted[i];
            if (e == NULL || e->m_pObj == NULL)
                continue;
            if (e->m_time - list.m_sorted[0]->m_time > 5.0f)
                break;
            Unk_Vec4 s = sub_07dcbe0(e->m_pObj);
            if (!have)
                sphere = s;
            else
                sub_0c74340(&sphere, s);
            have = true;
        }
    }
    if (have) {
        __m128 dir = *(const __m128*)(g_172db10 + 0x260);
        Unk_Vec4 offset(_mm_mul_ps(_mm_mul_ps(UnkV_Splat3(sphere.m), dir), _mm_set1_ps(g_1520558)));
        __m128 pos = _mm_add_ps(sphere.m, offset.m);
        Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        Unk_Vec4 look = sub_0c6e230(offset, up, true);
        Unk_CamFocus focus;
        focus.m_pos = Unk_Vec4(pos);
        focus.m_dir = look;
        sub_074a570(sub_0748060(0), &focus);
    }
    return true;
}

// @func 0x0076a340
// Is an IGC name id selected?  [I]
bool sub_076a340(U32 igcId)
{
    for (U32 i = 0; i < g_163b248; ++i)
        if (g_163b250[i] == igcId)
            return true;
    return false;
}

// @func 0x0076a380
// Toggle item of one process in "Select State Script" (data = process user id).
bool sub_076a380(Unk_DMenuItem* pItem, I32 msg)
{
    U32 id = sub_0be8910((U64)pItem->m_data);
    if (msg == 4)
        sub_0777b20(&g_1642b90, id);
    return sub_0777ab0(&g_1642b90, id);
}

// @func 0x0076a3c0
// "Toggle All" (first item of a select submenu, then a separator: items from 2).
bool sub_076a3c0(Unk_DMenuItem* pItem, I32 msg)
{
    Unk_DMenu* pMenu = pItem->m_pParent;
    bool all;
    if (pMenu == NULL) {
        all = false;
    } else {
        all = true;
        for (I32 i = 2; i < pMenu->m_numItems; ++i) {
            Unk_DMenuItem* it = sub_0a2d410(pMenu, i);
            if (it == NULL || it->m_data == 0)
                continue;
            if (!sub_0777ab0(&g_1642b90, sub_0be8910((U64)it->m_data)))
                all = false;
        }
    }
    if (msg == 4) {
        const bool wasAll = all;
        all = !all;
        sub_0777d50(&g_1642b90);
        if (pMenu != NULL && !wasAll) {
            for (I32 i = 2; i < pMenu->m_numItems; ++i) {
                Unk_DMenuItem* it = sub_0a2d410(pMenu, i);
                if (it == NULL || it->m_data == 0)
                    continue;
                sub_0777ac0(&g_1642b90, sub_0be8910((U64)it->m_data), true);
            }
        }
    }
    return all;
}

// @func 0x0076a4e0
// Function item of "Manually Spawn State Script": spawns the script named by the
// item label, gives the process that id and selects its instance.  [I]
bool sub_076a4e0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4) {
        const char* name = pItem->m_name;
        const U64 id = sub_0bc2900(&name).m_id;
        SsProcess* p = sub_07762f0(&g_1642b90, id, NULL, NULL, false, 0, NULL);
        if (p != NULL) {
            sub_0a802f0(p, id);
            sub_0777b90(&g_1642b90, &p->m_inst, true);
        }
    }
    return true;
}

// @func 0x0076a560
// Empty (called from PostRenderCameraFinalized and tail-called by 0x775cb0); a
// debug-only body compiled out [I].
void sub_076a560()
{
}

// @func 0x0076a570
// "Dump All Running Scripts to TTY".
bool sub_076a570(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg != 4) return false;
    sub_0776930(&g_1642b90);
    return true;
}

// @func 0x0076a590
// "Email Selected Script Log": remembers the selected process when it is an
// SsProcess (is-a test against the type record g_167af58) [I].
bool sub_076a590(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg != 4)
        return false;
    Process* p = sub_0a75a60(sub_0a73e90());
    if (p == NULL)
        return false;
    if (!Unk_TypeRecordIsA(p->field_38, g_167af58))
        return false;
    // Both handle words are read before either is stored.  [V]
    Unk_ProcessHandleRec* pRec = p->m_pHandle;
    U32 pid = p->field_8c;
    SS_MENU_MGR.m_pEmailRec = pRec;
    SS_MENU_MGR.m_emailPid = pid;
    return true;
}

// @func 0x0076a600
// Builds the "State Scripts..." menu and links it into pParent.  [V labels]
Unk_DMenu* sub_076a600(Unk_DMenu* pParent)
{
    Unk_AllocContext ctx = { 10 };
    PushAllocator(&ctx, "", 0, "");
    Unk_SsManagerMenuView& mgr = SS_MENU_MGR;
    Unk_DMenuItem* it;

    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "State Scripts", 0, 0);

    Unk_DMenu* pSelect = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pSelect, "Select State Script", 0, 0);
    RepopulateScriptSelectionMenu(pSelect, true);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Select State Script...", pSelect, sub_076bbd0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Deselect All State Scripts", sub_076bc20, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Kill All Instances of Selected Script", sub_076bc40, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Restart Current State After (mr)", &mgr.m_restartAfter);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Scripts", &mgr.m_showScripts);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Region Scripts", &mgr.m_showRegion);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Vox Action Scripts", &mgr.m_showVox);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show All Scripts (Ignore Selection)", &mgr.m_showAll);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Details", &mgr.m_showDetails);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "    Don't Show Source Code", &mgr.m_noSource);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "    Show Loaded Source Files", &mgr.m_showSourceFiles);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Tags", &mgr.m_showTags);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Variables", &mgr.m_showVariables);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Facts", &mgr.m_showFacts);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Display Script Continuation Count", &mgr.m_showContinuations);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Killed Track Groups", &mgr.m_showKilledGroups);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show Deferred Event Stats", &mgr.m_deferredStats);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Show In 2D", &mgr.m_show2d);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(200);
    sub_0a2b960(it, "  Show Radius (m) [0 = show all]", (Unk_DMenuCallback)sub_0a2bbd0, 7, "%7.1f", &mgr.m_showRadius);
    sub_0a2bc70(it, 0.0f, 10000.0f);
    sub_0a2bce0(it, 5.0f, 1.0f);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Dump Call Stack to TTY on Error", &mgr.m_dumpCallStack);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Dump All Running Scripts to TTY", sub_076a570, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show NPC Script History", (bool*)(g_15207a0 + 0x2a));
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show NPC Recent Scripting", (bool*)(g_15207a0 + 0x2b));
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Email Selected Script Log", sub_076a590, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Profile Scripts", &mgr.m_profile);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Disable Audio Prefetching", &mgr.m_noAudioPrefetch);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show All Audio Prefetch Spheres", &mgr.m_showAllPrefetch);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Activated Audio Prefetch Spheres", &mgr.m_showActivePrefetch);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(200);
    sub_0a2b960(it, "  Default Radius for Audio Prefetch (m)", (Unk_DMenuCallback)sub_0a2bbd0, 7, "%7.1f", &g_15205d0);
    sub_0a2bc70(it, 0.0f, 10000.0f);
    sub_0a2bce0(it, 5.0f, 0.5f);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    // Int items keep the current value at item+0xa0 [V].
    it = (Unk_DMenuItem*)operator new(200);
    sub_0a2ae00(it, "TTY Verbosity", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", &mgr.m_ttyVerbosity, 0);
    *(I32*)((U8*)it + 0xa0) = mgr.m_ttyVerbosity;
    sub_0a2b040(it, 0, 4);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(200);
    sub_0a2ae00(it, "TTY Verbosity for Animations", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", &mgr.m_ttyVerbosityAnim, 0);
    *(I32*)((U8*)it + 0xa0) = mgr.m_ttyVerbosityAnim;
    sub_0a2b040(it, -1, 4);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(200);
    sub_0a2ae00(it, "TTY Verbosity for (on (update))", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", &mgr.m_ttyVerbosityUpdate, 0);
    *(I32*)((U8*)it + 0xa0) = mgr.m_ttyVerbosityUpdate;
    sub_0a2b040(it, 0, 4);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Enable TTY for Unselected", &mgr.m_ttyUnselected);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Disable Deferred Events", &g_17697f8);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Reset Deferred Event Stats", &mgr.m_resetDeferredStats);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Log IGC Animations", &mgr.m_logIgc);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Log IGC Animations in 2D", &mgr.m_logIgc2d);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  Log IGC Animations to File", &mgr.m_logIgcFile);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Focus Manual Cam on Current IGC", sub_076a0d0, 0, 0);
    sub_0a2dcc0(pMenu, it);
    Unk_DMenu* pIgc = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pIgc, "Select Igc", 0, 0);
    UpdateSelectIgcByNameMenu(pIgc);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Select Igc...", pIgc, sub_076d370, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Clear State Script Messages", sub_076bc90, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Hide State Script Messages (not recommended!)", &mgr.m_hideMessages);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Kill All Manually-Spawned State Scripts", sub_076bcb0, 0, 0);
    sub_0a2dcc0(pMenu, it);
    Unk_DMenu* pSpawn = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pSpawn, "Manually Spawn State Script", 0, 0);
    RepopulateScriptSelectionMenu(pSpawn, false);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "Manually Spawn State Script...", pSpawn, sub_076bcd0, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Show Script Annotations", &g_163b258);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(it, "State Scripts...", pMenu, NULL, 0);
    sub_0a2dcc0(pParent, it);
    PopAllocator();
    return pMenu;
}

// @func 0x0076b0f0
// RepopulateScriptSelectionMenu [N assert __FUNCTION__].  Rebuilds a select
// (selectMode) or spawn menu: one "<group>..." submenu per distinct options group
// name, sorted, then a separator and the ungrouped entries.  Spawn mode lists
// only scripts whose options allow it (opts+8).  The group name array is never
// freed (as compiled).
void RepopulateScriptSelectionMenu(Unk_DMenu* pMenu, bool selectMode)
{
    RECON_ASSERT(pMenu, "pMenu", SS_MENU_FILE, "RepopulateScriptSelectionMenu", 0x267);
    Unk_AllocContext ctx = { 10 };
    PushAllocator(&ctx, "", 0, "");
    U32 saved = sub_0a2f3d0(pMenu);
    sub_0a2da80(pMenu);

    U32 numGroups = 0;     // entries with a group (duplicates included)
    U32 numUngrouped = 0;
    {
        Unk_SsScriptIter it = sub_0775b80(&g_1642b90);
        Unk_SsScriptIter end = sub_0775bc0(&g_1642b90);
        for (; it.m_pNode != end.m_pNode; Unk_SsScriptIterNext(it)) {
            StateScript* pScript = sub_0775be0(&g_1642b90, it.m_pNode->m_scriptId);
            if (pScript == NULL || pScript->m_pOptions == NULL)
                continue;
            if (!selectMode && !pScript->m_pOptions->m_spawnable)
                continue;
            if (pScript->m_pOptions->m_menuGroup != NULL)
                ++numGroups;
            else
                ++numUngrouped;
        }
    }
    if (selectMode) {
        Unk_SsMenuCountData count = { NULL, 0 };
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkCountSelectableScriptInstances, &count);
        numUngrouped = count.m_count;
    }

    if (numGroups != 0) {
        Unk_AllocContext ctxB = { 0xb };
        U32 n = 0;
        PushAllocator(&ctxB, "", 0, "");
        const char** names = new const char*[numGroups];
        memset(names, 0, (size_t)numGroups * 8);
        PopAllocator();

        Unk_SsScriptIter it = sub_0775b80(&g_1642b90);
        Unk_SsScriptIter end = sub_0775bc0(&g_1642b90);
        for (; it.m_pNode != end.m_pNode; Unk_SsScriptIterNext(it)) {
            StateScript* pScript = sub_0775be0(&g_1642b90, it.m_pNode->m_scriptId);
            if (pScript == NULL || pScript->m_pOptions == NULL)
                continue;
            if (!selectMode && !pScript->m_pOptions->m_spawnable)
                continue;
            const char* group = pScript->m_pOptions->m_menuGroup;
            if (group == NULL)
                continue;
            U32 k;
            for (k = 0; k < n; ++k)
                if (strcmp(names[k], group) == 0)
                    break;
            if (k < n)
                continue;
            names[n++] = group;
        }

        if (n > 1) {
            ScopedTempAllocator temp("", 0, "");
            I32* istack = new I32[n * 2];
            Unk_QuickSort(names, n, Unk_StrCmp, istack, n * 8);
        }

        const char** p = names;
        for (U32 left = n; left != 0; --left, ++p) {
            const char* group = *p;
            char label[0x100];
            snprintf(label, 0xff, "%s...", group);
            label[0xff] = 0;
            Unk_DMenu* pSub = (Unk_DMenu*)operator new(0xb0);
            sub_0a2d900(pSub, group, 0, 0);
            if (PopulateScriptSelectionSubMenu(pSub, group, selectMode, true)) {
                Unk_DMenuItem* item = (Unk_DMenuItem*)operator new(0xa0);
                sub_0a2cdc0(item, label, pSub, NULL, 0);
                sub_0a2dcc0(pMenu, item);
            } else {
                delete pSub;
            }
        }
    }

    if (numUngrouped != 0) {
        Unk_DMenuItem* sep = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(sep);
        sub_0a2dcc0(pMenu, sep);
        PopulateScriptSelectionSubMenu(pMenu, NULL, selectMode, false);
    }
    sub_0a2f2a0(pMenu, saved);
    PopAllocator();
}

// @func 0x0076bbd0
// Open handler of "Select State Script...": rebuilds the submenu when the manager
// flags it dirty (sub_07783f0).  [I]
bool sub_076bbd0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 0) {
        Unk_DMenu* pSub = pItem->m_pSubMenu;
        if (pSub != NULL && sub_07783f0(&g_1642b90)) {
            sub_0778400(&g_1642b90, false);
            RepopulateScriptSelectionMenu(pSub, true);
        }
    }
    return true;
}

// @func 0x0076bc20
// "Deselect All State Scripts".
bool sub_076bc20(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        sub_0777d50(&g_1642b90);
    return true;
}

// @func 0x0076bc40
// "Kill All Instances of Selected Script": the script id of the first selected
// instance (sub_076ccc0), then kill all instances of that script.  [I]
bool sub_076bc40(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4) {
        union { StringId32 m_id; U64 m_raw; } id;   // Q14: the id lives in an 8-byte slot [V 0x76bc5b]
        id.m_id = 0;
        sub_0777980(&g_1642b90, sub_076ccc0, &id.m_id);
        if (id.m_id != 0)
            sub_0777840(&g_1642b90, id.m_id);
    }
    return true;
}

// @func 0x0076bc90
// "Clear State Script Messages".
bool sub_076bc90(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        sub_0777060(&g_1642b90);
    return true;
}

// @func 0x0076bcb0
// "Kill All Manually-Spawned State Scripts": kills every process of type
// 0xc013a7cd (the default type of sub_07762f0).  [I]
bool sub_076bcb0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        sub_0a7a870(&g_1769bb0, 0xc013a7cd);
    return true;
}

// @func 0x0076bcd0
// Open handler of "Manually Spawn State Script...": rebuilds the submenu when the
// manager's counter (sub_0775da0) changed.  [I]
bool sub_076bcd0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 0) {
        Unk_DMenu* pSub = pItem->m_pSubMenu;
        if (pSub != NULL && sub_0775da0(&g_1642b90) != g_15205d4) {
            g_15205d4 = sub_0775da0(&g_1642b90);
            RepopulateScriptSelectionMenu(pSub, false);
        }
    }
    return true;
}

// Group filter shared by the two walks (inlined in both).  [V]
static inline bool Unk_SsMenuGroupMatches(const Unk_SsOptions* pOpts, const char* group)
{
    if (group != NULL)
        return pOpts != NULL && pOpts->m_menuGroup != NULL && strcmp(pOpts->m_menuGroup, group) == 0;
    return pOpts == NULL || pOpts->m_menuGroup == NULL;
}

// @func 0x0076bd20
// WalkCountSelectableScriptInstances [N assert]: process-walk callback counting
// state-script instances of a group.
bool WalkCountSelectableScriptInstances(Process* pProcess, void* pData)
{
    Unk_SsMenuCountData* pCount = (Unk_SsMenuCountData*)pData;
    RECON_ASSERT(pCount, "pCount", SS_MENU_FILE, "WalkCountSelectableScriptInstances", 0x186);
    SsInstance* pInst = sub_0764c10(pProcess);
    if (pInst != NULL) {
        StateScript* pScript = sub_0763bc0(pInst);
        if (pScript != NULL && Unk_SsMenuGroupMatches(pScript->m_pOptions, pCount->m_group))
            ++pCount->m_count;
    }
    return true;
}

// @func 0x0076bdc0
// PopulateScriptSelectionSubMenu [N assert]: fills pMenu with the scripts of one
// group (NULL = ungrouped).  Select mode: a toggle per running instance (process
// walk), optionally preceded by "Toggle All".  Spawn mode: a function item per
// spawnable script; its label is "" because the release build drops the script
// name lookup [I].  Labels of 0x6b+ chars are shortened to 0x60 chars + "..." +
// the last 7.  Returns false when nothing was added.  The item arrays are never
// freed (as compiled).
bool PopulateScriptSelectionSubMenu(Unk_DMenu* pMenu, const char* group, bool selectMode, bool addToggleAll)
{
    Unk_SsMenuCountData count = { group, 0 };
    U32 capacity;
    if (selectMode) {
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkCountSelectableScriptInstances, &count);
        capacity = count.m_count;
    } else {
        capacity = 0;
        Unk_SsScriptIter it = sub_0775b80(&g_1642b90);
        Unk_SsScriptIter end = sub_0775bc0(&g_1642b90);
        for (; it.m_pNode != end.m_pNode; Unk_SsScriptIterNext(it)) {
            StateScript* pScript = sub_0775be0(&g_1642b90, it.m_pNode->m_scriptId);
            if (pScript == NULL || pScript->m_pOptions == NULL || !pScript->m_pOptions->m_spawnable)
                continue;
            if (group != NULL ? (pScript->m_pOptions->m_menuGroup != NULL &&
                                 strcmp(pScript->m_pOptions->m_menuGroup, group) == 0)
                              : pScript->m_pOptions->m_menuGroup == NULL)
                count.m_count = ++capacity;
        }
    }
    if (capacity == 0)
        return false;

    Unk_SsMenuScriptList list;
    list.m_group = group;
    list.m_items = NULL;
    list.m_capacity = capacity;
    list.m_count = 0;
    Unk_AllocContext ctx = { 0xb };
    PushAllocator(&ctx, "", 0, "");
    list.m_items = new Unk_SsMenuScriptItem[capacity];
    for (U32 i = 0; i < capacity; ++i) {
        list.m_items[i].m_pRec = NULL;
        list.m_items[i].m_pid = 0;
        list.m_items[i].m_name = NULL;
        list.m_items[i].m_owned = false;
    }
    list.m_ptrs = new Unk_SsMenuScriptItem*[capacity];
    memset(list.m_ptrs, 0, (size_t)capacity * 8);
    PopAllocator();

    if (selectMode) {
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkGatherSelectableScriptInstances, &list);
    } else {
        Unk_SsScriptIter it = sub_0775b80(&g_1642b90);
        Unk_SsScriptIter end = sub_0775bc0(&g_1642b90);
        for (; it.m_pNode != end.m_pNode; Unk_SsScriptIterNext(it)) {
            StateScript* pScript = sub_0775be0(&g_1642b90, it.m_pNode->m_scriptId);
            if (pScript == NULL || pScript->m_pOptions == NULL || !pScript->m_pOptions->m_spawnable)
                continue;
            if (group != NULL ? (pScript->m_pOptions->m_menuGroup != NULL &&
                                 strcmp(pScript->m_pOptions->m_menuGroup, group) == 0)
                              : pScript->m_pOptions->m_menuGroup == NULL)
                list.AddItem("", NULL, false);
        }
    }

    const U32 n = list.m_count;
    if (n == 0)
        return false;
    if (n > 1) {
        ScopedTempAllocator temp("", 0, "");
        I32* istack = new I32[n * 2];
        sub_076c8e0(list.m_ptrs, n, Unk_SsMenuScriptList::Compare, istack, n * 8);
    }
    if (selectMode && addToggleAll) {
        Unk_DMenuItem* item = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a29930(item, "Toggle All", sub_076a3c0, 0, 0);
        sub_0a2dcc0(pMenu, item);
        Unk_DMenuItem* sep = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(sep);
        sub_0a2dcc0(pMenu, sep);
    }
    for (U32 i = 0; i < list.m_count; ++i) {
        const char* name = list.m_ptrs[i]->m_name;
        U32 len = (U32)strlen(name);
        const char* label = name;
        if (len >= 0x6b) {
            Unk_AllocContext ctxS = { 8 };
            char* s = (char*)sub_0c812c0(0x6b, &ctxS, 1);
            label = NULL;
            if (s != NULL) {
                strncpy(s, name, 0x6a);
                s[0x60] = '.';
                s[0x61] = '.';
                s[0x62] = '.';
                strncpy(s + 0x63, name + (len - 7), 7);
                s[0x6a] = 0;
                label = s;
            }
        }
        Unk_DMenuItem* item;
        if (!selectMode) {
            item = (Unk_DMenuItem*)operator new(0xa0);
            sub_0a2c830(item, label, sub_076a4e0, 0, 0);
        } else {
            Unk_SsMenuScriptItem* e = list.m_ptrs[i];
            Process* pProcess = Unk_ProcessFromHandle(e->m_pRec, e->m_pid);
            if (pProcess == NULL)
                RECON_ASSERT_FAIL("pProcess", SS_MENU_FILE, "PopulateScriptSelectionSubMenu", "", 599);
            item = (Unk_DMenuItem*)operator new(0xa0);
            sub_0a29930(item, label, sub_076a380, pProcess->field_a8, 0);
        }
        sub_0a2dcc0(pMenu, item);
    }
    return true;
}

// @func 0x0076c530
// WalkGatherSelectableScriptInstances [N assert]: adds "<name> (<type>) " for
// each state-script instance of the group.  Plain instances use the region name
// (SsInstance+0x50 first field) and "state-script"; game objects use "unknown"
// and their schema ("unknown schema" when slot +0x138 has none; the 128-byte
// schema buffer is left empty because the lookup is compiled out [I]).
bool WalkGatherSelectableScriptInstances(Process* pProcess, void* pData)
{
    Unk_SsMenuScriptList* pList = (Unk_SsMenuScriptList*)pData;
    RECON_ASSERT(pList, "pData", SS_MENU_FILE, "WalkGatherSelectableScriptInstances", 0x19a);
    SsInstance* pInst = sub_0764c10(pProcess);
    if (pInst == NULL)
        return true;
    StateScript* pScript = sub_0763bc0(pInst);
    if (pScript == NULL || !Unk_SsMenuGroupMatches(pScript->m_pOptions, pList->m_group))
        return true;

    char label[0x100];
    Process* pObj = sub_07dbfd0(pProcess);
    if (pObj != NULL) {
        char schemaBuf[0x80];
        const char* schema = NULL;
        if (pObj->vf_138() != 0) {
            memset(schemaBuf, 0, sizeof(schemaBuf));
            schema = schemaBuf;
        }
        if (schema == NULL)
            schema = "unknown schema";
        sub_076f610(pScript);
        snprintf(label, 0xff, "%s (%s) %s", "unknown", schema, "");
    } else {
        const char* name = "unknown";
        const char* const* pRegion = (const char* const*)pInst->m_pRegion;
        if (pRegion != NULL && *pRegion != NULL)
            name = (**pRegion == 0) ? "unknown" : *pRegion;
        sub_076f610(pScript);
        snprintf(label, 0xff, "%s (%s) %s", name, "state-script", "");
    }
    label[0xff] = 0;
    pList->AddItem(label, pProcess, true);
    return true;
}

// @func 0x0076c700
// AddItem [N assert 'm_count < m_capacity', line 0x6c].  Copies the name (new[],
// allocator context 0xb) when asked.
void Unk_SsMenuScriptList::AddItem(const char* name, Process* pProcess, bool copy)
{
    RECON_ASSERT(m_count < m_capacity, "m_count < m_capacity", SS_MENU_FILE, "AddItem", 0x6c);
    if (m_count >= m_capacity)
        return;
    if (name != NULL && copy) {
        Unk_AllocContext ctx = { 0xb };
        PushAllocator(&ctx, "", 0, "");
        U32 len = (U32)strlen(name);
        char* s = new char[len + 1];
        strcpy(s, name);
        s[len] = 0;
        PopAllocator();
        name = s;
    }
    Unk_SsMenuScriptItem& item = m_items[m_count];
    item.m_name = name;
    item.m_pRec = pProcess ? pProcess->m_pHandle : NULL;
    item.m_pid = pProcess ? pProcess->field_8c : 0;
    m_items[m_count].m_owned = copy;
    m_ptrs[m_count] = &m_items[m_count];
    ++m_count;
}

// @func 0x0076c850
// Compare [N assert 'pItemA' / 'pItemB']: label order.
int Unk_SsMenuScriptList::Compare(const Unk_SsMenuScriptItem* pItemA, const Unk_SsMenuScriptItem* pItemB)
{
    RECON_ASSERT(pItemA, "pItemA", SS_MENU_FILE, "Compare", 0x65);
    RECON_ASSERT(pItemB, "pItemB", SS_MENU_FILE, "Compare", 0x66);
    return strcmp(pItemA->m_name, pItemB->m_name);
}

// @func 0x0076c8e0
// QuickSort (bigsort.h, assert 'jstack <= (I32)bufferSize') instantiated for the
// item pointers with a function-pointer comparator.  Name of the instantiation
// UNRESOLVED (only the template name is evidenced).
void sub_076c8e0(Unk_SsMenuScriptItem** arr, U32 n, Unk_SsMenuItemCompare cmp, I32* istack, U32 bufferSize)
{
    Unk_QuickSort(arr, n, cmp, istack, bufferSize);
}

// @func 0x0076ccc0
// sub_0777980 callback of "Kill All Instances of Selected Script": records the
// script id of the first instance the manager reports as selected.  [I]
void sub_076ccc0(SsInstance* pInst, void* pData)
{
    StringId32* pId = (StringId32*)pData;
    if (pId != NULL && *pId == 0 && sub_0776800(&g_1642b90, pInst))
        *pId = pInst->field_20;
}

// Name list of UpdateSelectIgcByNameMenu (0x2008 bytes on the stack).  [V]
struct Unk_SsIgcNameList
{
    U32         m_count;
    U32         pad_04;
    const char* m_names[0x400];
};

// @func 0x0076cd00
// UpdateSelectIgcByNameMenu [N assert]: one toggle per distinct running IGC name,
// sorted, then "<deselect all>".  The 'Memory::IsDebugMemoryAvailable()' assert
// fails unconditionally in this build (condition compiled to false; kept).
void UpdateSelectIgcByNameMenu(Unk_DMenu* pSubMenu)
{
    RECON_ASSERT(pSubMenu, "pSubMenu", SS_MENU_FILE, "UpdateSelectIgcByNameMenu", 0x367);
    RECON_ASSERT_FAIL("Memory::IsDebugMemoryAvailable()", SS_MENU_FILE, "UpdateSelectIgcByNameMenu", "", 0x368);
    Unk_SsIgcNameList list;
    Unk_AllocContext ctx = { 10 };
    PushAllocator(&ctx, "", 0, "");
    list.m_count = 0;
    sub_0a2da80(pSubMenu);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_076d390, &list);
    const U32 n = list.m_count;
    if (n != 0) {
        if (n > 1) {
            ScopedTempAllocator temp("", 0, "");
            I32* istack = new I32[n * 2];
            Unk_QuickSort(list.m_names, n, Unk_StrCmp, istack, n * 8);
        }
        for (U32 i = 0; i < list.m_count; ++i) {
            Unk_DMenuItem* item = (Unk_DMenuItem*)operator new(0xa0);
            const char* name = list.m_names[i];
            sub_0a29930(item, name, sub_076d420, sub_0be8930(StringToStringId(name, true)), 0);
            sub_0a2dcc0(pSubMenu, item);
        }
        Unk_DMenuItem* sep = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(sep);
        sub_0a2dcc0(pSubMenu, sep);
    }
    Unk_DMenuItem* item = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(item, "<deselect all>", sub_076d580, 0, 0);
    sub_0a2dcc0(pSubMenu, item);
    PopAllocator();
}

// @func 0x0076d370
// Open handler of "Select Igc...": rebuilds the list.
bool sub_076d370(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 0 && pItem->m_pSubMenu != NULL)
        UpdateSelectIgcByNameMenu(pItem->m_pSubMenu);
    return true;
}

// @func 0x0076d390
// Process-walk callback of UpdateSelectIgcByNameMenu: collects the names of game
// objects playing an IGC (sub_07e3d70 != 0, flag 4 of byte +0x40 clear).  The name
// is "" because the release build drops the string-id -> name lookup (the id is
// still computed) [I]; duplicates are skipped, at most 0x400 names.
bool sub_076d390(Process* pProcess, void* pData)
{
    Unk_SsIgcNameList* pList = (Unk_SsIgcNameList*)pData;
    Process* pObj = sub_07dbfd0(pProcess);
    if (pObj == NULL || sub_07e3d70(pObj) == 0 || (((U8*)pObj)[0x40] & 4) != 0)
        return true;
    sub_07e3d70(pObj);
    const char* name = "";
    U32 count = pList->m_count;   // Q14: count read once and the append written last, as the image lays it out
    for (U32 i = 0; i < count; ++i)
        if (strcmp(pList->m_names[i], name) == 0)
            return true;
    if (count < 0x400) {
        pList->m_names[count] = name;
        pList->m_count = count + 1;
        return true;
    }
    return false;
}

// INFERRED inlines of the IGC selection (bodies inlined in 0x76d420).
static inline void Unk_SelectIgc(U32 id)
{
    for (U32 i = 0; i < g_163b248; ++i)
        if (g_163b250[i] == id)
            return;
    if (g_163b250 == NULL) {
        Unk_AllocContext ctx = { 8 };
        PushAllocator(&ctx, "", 0, "");
        g_163b250 = new U32[0x200];
        PopAllocator();
    }
    if (g_163b248 == 0x200) {
        sub_0c84610(6);
        sub_0c84a70("Too many selected IGCs\n");
    } else {
        g_163b250[g_163b248++] = id;
    }
}
static inline void Unk_DeselectIgc(U32 id)
{
    U32* a = g_163b250;
    for (U32 i = 0; i < g_163b248; ++i) {
        if (a[i] == id) {
            for (U32 j = 0; j < g_163b248; ++j) {
                if (a[j] == id) {
                    a[j] = a[g_163b248 - 1];
                    --g_163b248;
                }
            }
            return;
        }
    }
}

// @func 0x0076d420
// Toggle item of one IGC name (data = name id).
bool sub_076d420(Unk_DMenuItem* pItem, I32 msg)
{
    bool selected = sub_076a340(sub_0be8910((U64)pItem->m_data));
    if (msg == 4) {
        selected = !selected;
        U32 id = sub_0be8910((U64)pItem->m_data);
        if (selected)
            Unk_SelectIgc(id);
        else
            Unk_DeselectIgc(id);
    }
    return selected;
}

// @func 0x0076d580
// "<deselect all>" of the IGC list.
bool sub_076d580(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        g_163b248 = 0;
    return true;
}
