// shared/src/ndlib/anim/anim-overlay-debugger.cpp (TU 1075, 0x9bfdb0..0x9c5338, 79 functions; 77 here).
// Reconstruction by o55-ndanim-21.  Path from the assert file string (CompareAnimStateNames,
// CreateSelectByStateMenu, DumpStandardNpcOverlays pass this file name).
//
// The "AnimOverlay Debugger" debug menu.  One debugger object (0x1860 bytes, g_1716220) shows, for
// the debug-selected game object, the overlay set of every anim-overlay layer (Unk_AnimOverlays,
// unk/anim-layer.h) and walks the overlay chain of a selected input animation (pass counter,
// cycle detection, the layer each pass remaps in).  An anim-tree builder (0x28-byte nodes) turns
// the DC anim states of the object (anim actor records, their node descriptions and the tree
// table overrides) into a tree used to fill the "Select Animation" submenus.
//
// Names with image evidence: CompareAnimStateNames, CreateSelectByStateMenu (assert function
// names); CreateAnimationMenu / CreateRetargetedAnimationMenu are callees with string evidence.
// Everything else is a placeholder; roles are INFERRED.
//
// This build strips the string-id -> name lookups (DEVKIT only): wherever the original printed or
// compared the name of a string id the code uses the literal "" (0x11559b3, the tail of
// "%s%s-%s-%s"), and a few copies of such names survive as strncpy(buf, "input-anims.cfg", 0)
// (the compiler kept the call with the constant length 0).  Both are reproduced as compiled.
//
// Overlay logic completed by pending5.
//   0x9c4f60  is reconstructed as the bigsort.h QuickSort template (copied from ss-menu.cpp).
//
// Menu subclasses: the two Unk_DMenu subclasses (vtables vt_014ea8f8 and vt_014ea968, 12 slots;
// base nd-dmenu.cpp TU 1158 not reconstructed) are written as free slot functions on the
// non-virtual Unk_DMenu view and the constructors store the vtable pointer.  The input-file stream
// (vt_014ea8c0, 5 slots) is a real class.
// 0x9bfdb0 / 0x9bfe70 are the TU's copies of the static helpers.
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"     // Unk_AnimOverlays, Unk_AnimOverlay, Unk_AnimCtrl, sub_09ef290, ...
#include "unk/gamelib-anim.h"   // sub_09fa7c0
#include "unk/script.h"         // g_scriptManagerData, EvalEx, Unk_ScriptEvalChecked, LookupPointer, sub_0bc4820, sub_0bc4d50
#include "unk/level.h"          // Unk_DMenu, Unk_DMenuItem, menu item constructors
#include "unk/dmenu.h"          // Unk_DMenuNode (virtual view of the menu)
#include "unk/render.h"         // sub_0a2d410, sub_0a2dd70
#include "unk/ndlib-io.h"       // g_1743038 (file system)
#include "unk/msg.h"            // sub_0c84c70, sub_0c84d30, ScopedTempAllocator
#include "unk/startup.h"        // g_1524a70, PushAllocator, PopAllocator
#include "unk/text.h"           // Unk_Parser, Unk_ParserStream
#include "unk/process.h"        // Process, sub_0a73e90, sub_0a75a60, Unk_TypeRecordIsA
#include "unk/game-object.h"    // NdGameObject, sub_07dcc00
#include "unk/game-ai.h"        // g_167af58
#include "unk/corelib-memory.h" // operator new(size, Unk_AllocContext*)
#include "unk/actor-viewer.h"   // CreateAnimationMenu, CreateRetargetedAnimationMenu

#define ANIM_OVERLAY_DEBUGGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-overlay-debugger.cpp"

// @func 0x009bfdb0 sym=_ZL11sub_09bfdb0PcmPKcz
// @func 0x009bfe70 sym=_ZL11sub_09bfe70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09bfdb0, sub_09bfe70)

// ---------------------------------------------------------------------------------------------
// File-local types (no other TU touches them).
// ---------------------------------------------------------------------------------------------

// Output of the dumps: a message channel or a file under "<root>/debug/".  0x40c bytes
// [V stack object 0x9c0490: mode +0, handle +4, channel +8, path +0xc].
struct Unk_OvlDbgWriter
{
    int32_t  m_mode;        // +0x000 0 channel, 1 file [V 0x9c0165]
    int32_t  m_fh;          // +0x004 file handle (0: none)
    uint32_t m_channel;     // +0x008 message channel (0xffffffff for a file)
    char     m_path[0x400]; // +0x00c

    explicit Unk_OvlDbgWriter(uint32_t channel);
    explicit Unk_OvlDbgWriter(const char* fileName);
    void Close();
    void Printf(const char* fmt, ...);
};

// One anim-overlay layer as shown in the menu, 0x20 bytes [V 0x9c365b..0x9c367f].
struct Unk_OvlDbgLayer
{
    const char* m_layerName;   // +0x00 "" or "<MISSING>"
    const char* m_setName;     // +0x08 "<MISSING>" or "<not set>"
    uint32_t    m_setId;       // +0x10 overlay set id of the layer (Unk_AnimOverlays::m_pSetIds)
    uint32_t    m_animName;    // +0x14 animation name after this layer's pass (0: not reached)
    bool        m_remapped;    // +0x18 this layer remapped the animation in the last pass
    uint8_t     pad_19[7];
};

// The debugger, 0x1860 bytes [V operator new 0x9c037e].
struct Unk_AnimOverlayDebugger
{
    uint32_t        m_numPasses;          // +0x0000 passes of the last walk [V 0x9c3b97]
    int32_t         m_pass;               // +0x0004 "Pass = " int item value (1..0x20)
    int32_t         m_lastPass;           // +0x0008 m_pass of the last walk
    uint32_t        m_animName;           // +0x000c selected input animation
    uint32_t        m_10;                 // +0x0010 animation name entering the selected pass
    bool            m_enabled;            // +0x0014 menu items built
    uint8_t         pad_15[3];
    uint32_t        m_menuIndex;          // +0x0018 index of the first layer item in g_1716228
    uint32_t        m_overlayIds[0x400];  // +0x001c script symbols named "anim-overlay-*"
    uint32_t        m_numOverlayIds;      // +0x101c
    Unk_OvlDbgLayer m_layers[0x40];       // +0x1020
    uint32_t        m_numLayers;          // +0x1820
    char            m_passLabel[0x20];    // +0x1824 format of the pass item ("%d / N")
    uint8_t         pad_1844[4];
    Unk_DMenuItem*  m_pAnimItem;          // +0x1848 "Input Animation" submenu item
    Unk_DMenuItem*  m_pPassItem;          // +0x1850 "Pass Input Animation" item
    bool            m_cycle;              // +0x1858 the overlay chain did not end within 64 steps
    uint8_t         pad_1859[7];

    Unk_AnimOverlayDebugger();
    void        SetEnabled(bool enabled);
    void        sub_09c0250(uint32_t animName);
    bool        sub_09c2a30(void* a1, const void* p, void* a3, void* a4, uint32_t* pCount);
    Unk_DMenu*  sub_09c2aa0(void* a1, const char* name);
    void        Enable();
    void        Disable();
    bool        CollectOverlayIds();
    void        UpdateLabels();
    void        Refresh();
    void        ClearLayerItems();
    bool        LayersChanged();
    void        BuildLayerItems();
    void        Update();
    void        FormatLayerItem(const Unk_OvlDbgLayer* pLayer, Unk_DMenuItem* pItem);
    void        UpdateLayerItems();
    uint32_t    sub_09c40b0(const Unk_AnimOverlays* pOverlays);
    struct Unk_OvlDbgIdList* GetOverlayIdList();
};

// Function-local static of 0x9c4170 (16 bytes; destructor 0x9c4200).
struct Unk_OvlDbgIdList
{
    uint32_t  m_count;
    uint32_t  m_capacity;
    uint32_t* m_pIds;
    Unk_OvlDbgIdList() : m_count(0), m_capacity(0), m_pIds(NULL) {}
    ~Unk_OvlDbgIdList();
};

// Anim tree node, 0x28 bytes [V 0x9c1078..0x9c1086].
struct Unk_OvlDbgTreeNode
{
    uint32_t            m_name;       // +0x00 anim / state name; 0x19d64d2a root, 0xd30e762e blend [V]
    uint32_t            pad_04;
    uint64_t            m_08;         // +0x08 not accessed
    Unk_OvlDbgTreeNode* m_pNext;      // +0x10 next sibling
    Unk_OvlDbgTreeNode* m_pChild;     // +0x18 first child
    uint8_t             m_isTree;     // +0x20 node of an anim tree id (0x9c17f2)
    uint8_t             m_isState;    // +0x21 node of a DC state (0x9c13f6)
    uint8_t             pad_22[6];
};
struct Unk_OvlDbgTreeBuf
{
    Unk_OvlDbgTreeNode* m_pNodes;     // +0x00
    uint32_t            m_capacity;   // +0x08
    uint32_t            m_count;      // +0x0c
};

// File-local view of an anim actor record (Unk_AnimTreeKeyRecord, 0x70 bytes, unk/anim-layer.h
// only declares m_key).  [V 0x9c12d4..0x9c12db, 0x9c13f0, CompareAnimStateNames]
// Proposal for the owner of Unk_AnimTreeKeyRecord: add these members there.
struct Unk_OvlDbgStateRec
{
    const char*                   m_name;    // +0x00 state name
    uint32_t                      m_key;     // +0x08 (Unk_AnimTreeKeyRecord::m_key)
    uint32_t                      pad_0c;
    uint64_t                      m_10;
    const Unk_AnimNodeDesc*       m_pTree;   // +0x18 anim node tree
    uint32_t                      m_anim;    // +0x20 animation name
    uint8_t                       pad_24[0x3c];
    const Unk_ScriptLambda*       m_pAnimLambda;   // +0x60 animation name lambda (script id 0x54fbf9ea)
    uint8_t                       pad_68[8];
};

// Iterator over the script symbols: the native map, then the global symbol table
// (g_scriptManagerData.m_table40).  0x20 bytes [V 0x9c2b9e..0x9c2c5e].
struct Unk_OvlDbgSymbolIter
{
    int32_t                          m_state;    // +0x00 0 end, 1 native map, 2 symbol table
    uint32_t                         pad_04;
    const Unk_ScriptNativeMapEntry*  m_pEntry;   // +0x08
    Unk_ScriptIdTable::Iter          m_it;       // +0x10 bucket, +0x18 node
};

// DC lists read by 0x9c14a0 (anim tree ids of an object).  [V 0x9c1512..0x9c158e]
struct Unk_OvlDbgTreeIdPair  { uint32_t m_00; uint32_t m_id; };
struct Unk_OvlDbgTreeIdGroup { const Unk_OvlDbgTreeIdPair* m_pPairs; uint32_t m_count; uint8_t pad_0c[0x44]; };   // 0x50 bytes
struct Unk_OvlDbgTreeIdSet   { const Unk_OvlDbgTreeIdGroup* m_pGroups; uint32_t m_count; };
struct Unk_OvlDbgTreeIdTable { uint32_t m_count; uint32_t pad_04; uint64_t m_08; const Unk_OvlDbgTreeIdSet* const* m_pSets; };

// Context of the instance visitor 0x9c18f0.  [V 0x9c1a00..0x9c1a04, 0x9c19e8, 0x9c19f9]
struct Unk_OvlDbgVisitCtx
{
    Unk_OvlDbgTreeNode*          m_pRoot;    // +0x00
    Unk_OvlDbgTreeBuf*           m_pBuf;     // +0x08
    Process*                     m_pObj;     // +0x10
    const Unk_AnimTreeKeySource* m_pActor;   // +0x18
};

// Input-file stream given to the parser (vt_014ea8c0: D1, D0, Get, Eof, GetName).  0x120 bytes
// [V 0x9c22e2..0x9c2386].  Laid out like Unk_ParserStream (unk/text.h), whose slots 0/1 are the
// destructors here.
class Unk_OvlDbgFileStream
{
public:
    explicit Unk_OvlDbgFileStream(const char* path);
    virtual ~Unk_OvlDbgFileStream();
    virtual char        Get();
    virtual bool        Eof();
    virtual const char* GetName();
    void Close();

    int32_t  m_fh;           // +0x008
    char     m_path[0x100];  // +0x00c
    uint32_t m_pos;          // +0x10c
    uint32_t m_size;         // +0x110
    uint32_t pad_114;
    char*    m_pBuffer;      // +0x118 0x1400 bytes
};

// ---------------------------------------------------------------------------------------------
// Globals of the TU (.bss).
// ---------------------------------------------------------------------------------------------
Unk_AnimOverlayDebugger* g_1716220;     // the debugger
Unk_DMenu*               g_1716228;     // the "AnimOverlay Debugger" menu
uint32_t                 g_1716230;     // number of items appended to g_1716228 so far
bool                     g_1716234;     // "Show Anim Tree"
char                     g_1716240[0x100];   // blank item name (0xff spaces)

// Menu vtables of this TU (relro, base slots in nd-dmenu.cpp).
extern void* vt_014ea8f8[];   // debugger menu: slot 3 = sub_09c4360
extern void* vt_014ea968[];   // "Select Animation" menu: slot 3 = sub_09c43e0

bool DumpStandardNpcOverlays(Unk_AnimOverlayDebugger* pDebugger, Unk_OvlDbgWriter* pWriter);   // 0x9c04f0

// ---------------------------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------------------------
// Name of a string id: compiled to "" in this build (see the file header).  INFERRED helper.
static inline const char* OvlDbg_IdName(uint32_t) { return ""; }

// Fields of nd-dmenu items not declared in unk/level.h.  [V]
static inline char* OvlDbg_ItemText(Unk_DMenuItem* pItem)           // +0x28 name buffer [V 0x9c2f22]
{
    return (char*)((Unk_DMenuNode*)pItem)->m_name;
}
static inline void OvlDbg_SetItemFormat(Unk_DMenuItem* pItem, const char* fmt)   // +0x90 int item format [V 0x9c2e5c]
{
    *(const char**)((uint8_t*)pItem + 0x90) = fmt;
}

// The debug-selected process.
static inline Process* OvlDbg_Selected()
{
    return sub_0a75a60(sub_0a73e90());
}
static inline void* OvlDbg_AnimControl(Process* pProc)
{
    return sub_07dcc00((NdGameObject*)pProc);
}
static inline Unk_AnimOverlays* OvlDbg_Overlays(void* pAnimControl)
{
    return ((Unk_AnimCtrl*)pAnimControl)->m_pAnimOverlays;
}

// Copy a name into a 15-column field: names longer than 15 characters keep 11 and get "..."
// (column 14 stays a space).  [V 0x9c3e05..0x9c3e54]
static inline void OvlDbg_Column(char (&buf)[16], const char* s)
{
    memset(buf, ' ', 15);
    buf[15] = 0;
    size_t len = strlen(s);
    if (len > 15) {
        memcpy(buf, s, 11);
        buf[11] = '.';
        buf[12] = '.';
        buf[13] = '.';
    } else {
        memcpy(buf, s, len);
    }
}

static inline Unk_OvlDbgTreeNode* OvlDbg_NewNode(Unk_OvlDbgTreeBuf* pBuf)
{
    Unk_OvlDbgTreeNode* pNode = &pBuf->m_pNodes[pBuf->m_count++];
    memset(pNode, 0, sizeof(*pNode));
    return pNode;
}
static inline void OvlDbg_AddChild(Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeNode* pNode)
{
    if (pParent) {
        Unk_OvlDbgTreeNode* p = pParent->m_pChild;
        if (!p) {
            pParent->m_pChild = pNode;
        } else {
            while (p->m_pNext)
                p = p->m_pNext;
            p->m_pNext = pNode;
        }
    }
}
// A tree node that names a selectable animation (not a tree/state node, not blend/root/0).
static inline bool OvlDbg_IsAnimNode(const Unk_OvlDbgTreeNode* pNode)
{
    return !pNode->m_isState && !pNode->m_isTree && pNode->m_name != 0xd30e762e &&
           pNode->m_name != 0x19d64d2a && pNode->m_name != 0;
}

// Remove the items from the first layer item on.  [V 0x9c031b]
static inline void OvlDbg_RemoveItemsFromIndex()
{
    while (Unk_DMenuItem* pItem = sub_0a2d410(g_1716228, (int32_t)g_1716230))
        sub_0a2dd70(g_1716228, pItem);
}

// Symbol iterator start.  [V 0x9c2b93..0x9c2c5e]
static inline void OvlDbg_IterBegin(Unk_OvlDbgSymbolIter* pIter)
{
    memset(pIter, 0, sizeof(*pIter));
    const Unk_ScriptNativeMap* pMap = g_scriptManagerData.m_pNativeMap;
    if (pMap) {
        pIter->m_pEntry = pMap->m_entries;
        if (pMap->m_count != 0)
            pIter->m_state = 1;
    } else {
        pIter->m_pEntry = NULL;
    }
    if (g_scriptManagerData.m_table40.m_initialized) {
        pIter->m_it = g_scriptManagerData.m_table40.Begin();
        if (pIter->m_state == 0 && pIter->m_it.node != g_scriptManagerData.m_table40.EndNode())
            pIter->m_state = 2;
    } else {
        pIter->m_it.bucket = NULL;
        pIter->m_it.node = NULL;
    }
}

// Labels of the "Input Animation" and "Pass Input Animation" items: the label padded with spaces
// to 33 columns (constant-folded in the image [V 0x9c3228..0x9c32d5]).
static const char kInputAnimLabel[] = "Input Animation =               ";
static const char kPassAnimLabel[]  = "Pass Input Animation =          ";

// bigsort.h QuickSort (Numerical Recipes), same template as ss-menu.cpp's file-local copy.
// INFERRED template.
template <class T, class Cmp>
static inline void Unk_QuickSort(T* arr, uint32_t n, Cmp cmp, int32_t* istack, uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                T a = arr[j];
                int32_t i;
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
            const int32_t k = (l + ir) >> 1;
            T t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) { t = arr[l]; arr[l] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l + 1], arr[ir]) > 0) { t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t; }
            if (cmp(arr[l], arr[l + 1]) > 0) { t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t; }
            int32_t i = l + 1;
            int32_t j = ir;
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
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize",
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

typedef int (*Unk_OvlDbgStateCompare)(const Unk_OvlDbgStateRec* a, const Unk_OvlDbgStateRec* b);

// Forward declarations (address order below).
bool     sub_09c0d90(const char* prefix, Unk_OvlDbgSymbolIter* pIter, uint32_t* pIds, uint32_t maxIds, uint32_t* pCount);
void     sub_09c0fa0(const Unk_AnimNodeDesc* pDesc, const Unk_AnimCtrlInfo* pInfo, Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeBuf* pBuf);
void     sub_09c12a0(const Unk_OvlDbgStateRec* pState, const Unk_AnimCtrlInfo* pInfo, Unk_OvlDbgTreeNode* pParent,
                     Unk_OvlDbgTreeBuf* pBuf, const Unk_AnimStateOverride* pOverride);
void     sub_09c16f0(const Unk_OvlDbgStateRec* pState, Process* pObj, Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeBuf* pBuf);
void     sub_09c1960(Process* pObj, Unk_OvlDbgTreeBuf* pBuf, bool fromInstances);
void     sub_09c1b10(Process* pObj, const Unk_OvlDbgStateRec** ppStates, uint32_t maxStates, uint32_t* pCount);
int      CompareAnimStateNames(const Unk_OvlDbgStateRec* a, const Unk_OvlDbgStateRec* b);
uint32_t sub_09c1e30(const Unk_OvlDbgStateRec* const* ppStates, uint32_t numStates, uint32_t index, size_t offset, size_t* pEnd);
uint32_t sub_09c1f60(Process* pObj);
void     sub_09c4420(Unk_DMenu* pMenu);
Unk_DMenu* CreateSelectByStateMenu(Unk_DMenu* pOwner, Process* pGameObj);
void     sub_09c4910(Unk_DMenu* pOwner, Unk_DMenu* pMenu, const Unk_OvlDbgTreeNode* pNode, uint32_t depth);
void     sub_09c4a70(Unk_DMenu* pOwner, Process* pObj, Unk_DMenu* pMenu, const Unk_OvlDbgStateRec** ppStates,
                     uint32_t numStates, size_t offset);
Unk_DMenuItem* sub_09c4e70(Unk_DMenu* pOwner, Process* pObj, const Unk_OvlDbgStateRec* pState);
bool     sub_09c31f0(Unk_DMenuItem* pItem, int32_t msg);
void     sub_09c3d40(const Unk_AnimOverlays* pOverlays, uint32_t index, char* buf, const char** ppName);
void     sub_09c4f60(const Unk_OvlDbgStateRec** arr, uint32_t n, Unk_OvlDbgStateCompare cmp, int32_t* istack, uint32_t bufferSize);

// ---------------------------------------------------------------------------------------------
// Writer.
// ---------------------------------------------------------------------------------------------

// @func 0x009bff90 sym=_ZN16Unk_OvlDbgWriterC1Ej
Unk_OvlDbgWriter::Unk_OvlDbgWriter(uint32_t channel)
{
    m_mode = 0;
    m_channel = channel;
    m_fh = 0;
    m_path[0] = 0;
}

// @func 0x009bffb0 sym=_ZN16Unk_OvlDbgWriterC1EPKc
// Open "<root>/debug/<fileName>" for writing (O_WRONLY|O_CREAT|O_TRUNC), creating the directory.
Unk_OvlDbgWriter::Unk_OvlDbgWriter(const char* fileName)
{
    m_mode = 1;
    m_channel = 0xffffffff;
    m_fh = 0;
    m_path[0] = 0;
    if (fileName) {
        snprintf(m_path, 0x3ff, "%s/debug", (const char*)g_1524a70.field_00 + 0x918);
        bool ok = g_1743038.sub_0a48690(m_path);
        if (!ok)
            ok = g_1743038.sub_0a485b0(m_path) == 0;
        snprintf(m_path, 0x3ff, "%s/debug/%s", (const char*)g_1524a70.field_00 + 0x918, fileName);
        if (ok)
            g_1743038.sub_0a489b0(m_path, &m_fh, 0x241, 0);
    } else {
        m_path[0] = 0;
    }
}

// @func 0x009c00b0
void Unk_OvlDbgWriter::Close()
{
    if (m_fh)
        g_1743038.sub_0a48ab0(m_fh);
}

// @func 0x009c00d0
void Unk_OvlDbgWriter::Printf(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    if (m_mode == 1) {
        if (m_fh) {
            char buf[0x400];
            vsnprintf(buf, 0x3ff, fmt, args);
            g_1743038.sub_0a48d30(m_fh, buf, strlen(buf), 0);
        }
    } else if (m_mode == 0) {
        sub_0c84d30(m_channel, fmt, args);
    }
    va_end(args);
}

// ---------------------------------------------------------------------------------------------
// Menu callbacks and the debugger object.
// ---------------------------------------------------------------------------------------------

// @func 0x009c01d0
// Callback of the label items: does nothing.
bool sub_09c01d0(Unk_DMenuItem* pItem, int32_t msg)
{
    return false;
}

// @func 0x009c01e0
bool sub_09c01e0(Unk_DMenuItem* pItem, int32_t msg)
{
    return msg == 4 && g_1716220 != NULL;
}

// @func 0x009c0200
// Animation item of a "Select Animation" tree: the item data is the animation name.
bool sub_09c0200(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger)
        return false;
    if (!pItem->m_data)
        return false;
    pDebugger->m_animName = sub_0be8910((uint32_t)pItem->m_data);
    pDebugger->Update();
    return true;
}

// @func 0x009c0250
void Unk_AnimOverlayDebugger::sub_09c0250(uint32_t animName)
{
    m_animName = animName;
    Update();
}

// @func 0x009c0260
// Asset animation item: the item text is the animation name.
bool sub_09c0260(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger)
        return false;
    pDebugger->m_animName = StringToStringId(OvlDbg_ItemText(pItem), false);
    pDebugger->Update();
    return true;
}

// @func 0x009c02b0
// "Toggle Enable".
bool sub_09c02b0(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger)
        return false;
    if (pDebugger->m_enabled) {
        pDebugger->Disable();
        return false;
    }
    pDebugger->Enable();
    return pDebugger->m_enabled;
}

// @func 0x009c0360
// The debugger, created on first use (allocator context 8).
Unk_AnimOverlayDebugger* sub_09c0360()
{
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger) {
        Unk_AllocContext ctx;
        ctx.field_00 = 8;
        pDebugger = new (&ctx) Unk_AnimOverlayDebugger;
        g_1716220 = pDebugger;
    }
    return pDebugger;
}

// @func 0x009c03e0
void Unk_AnimOverlayDebugger::SetEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    if (enabled)
        Enable();
    else
        Disable();
}

// @func 0x009c0490
// Menu callback: dump the standard NPC overlays to message channel 1.
bool sub_09c0490(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger)
        return false;
    Unk_OvlDbgWriter writer(1);
    return DumpStandardNpcOverlays(pDebugger, &writer);
}

// @func 0x009c0c70
// "Dump Standard NPC Overlays": dump to "<root>/debug/std-npc-overlays-<object>.csv".
bool sub_09c0c70(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    Unk_AnimOverlayDebugger* pDebugger = g_1716220;
    if (!pDebugger)
        return false;
    Process* pProc = OvlDbg_Selected();
    if (!pProc) {
        sub_0c84c70(1, " ***** Cannot dump standard NPC Overlays, nothing selected.\n");
        return false;
    }
    char fileName[0x400];
    snprintf(fileName, 0x3ff, "std-npc-overlays-%s.csv", pProc->field_28);
    Unk_OvlDbgWriter writer(fileName);
    bool ok;
    if (!writer.m_fh) {
        sub_0c84c70(1, " ***** Cannot create file %s.\n", writer.m_path);
        sub_0c84c70(1, " ***** Failed to dump standard NPC Overlays for %s\n", pProc->field_28);
        ok = false;
    } else if (DumpStandardNpcOverlays(pDebugger, &writer)) {
        sub_0c84c70(1, " ***** Standard NPC Overlays dumped to %s\n", writer.m_path);
        ok = true;
    } else {
        sub_0c84c70(1, " ***** Failed to dump standard NPC Overlays for %s\n", pProc->field_28);
        ok = false;
    }
    writer.Close();
    return ok;
}

// @func 0x009c0d90
// Collect the ids of the script symbols whose name starts with `prefix` (names are "" in this
// build, so only an empty prefix matches).  False when pIds is full.
bool sub_09c0d90(const char* prefix, Unk_OvlDbgSymbolIter* pIter, uint32_t* pIds, uint32_t maxIds, uint32_t* pCount)
{
    *pCount = 0;
    size_t len = strlen(prefix);
    int32_t state = pIter->m_state;
    for (;;) {
        uint32_t id;
        if (state == 1) {
            id = pIter->m_pEntry->m_sid;
        } else if (state == 2) {
            id = pIter->m_it.node->key;
        } else {
            if (state == 0)
                return true;
            pIter->m_state = 0;
            state = 0;
            continue;
        }
        if (id != 0 && strncmp(OvlDbg_IdName(id), prefix, len) == 0) {
            uint32_t n = *pCount;
            if (n >= maxIds)
                return false;
            uint32_t i;
            for (i = 0; i < n; i++)
                if (pIds[i] == id)
                    break;
            if (i == n) {
                *pCount = n + 1;
                pIds[n] = id;
            }
        }
        // Advance.
        if (state != 2) {
            if (state != 1) {
                pIter->m_state = 0;
                state = 0;
                continue;
            }
            const Unk_ScriptNativeMap* pMap = g_scriptManagerData.m_pNativeMap;
            if (pMap) {
                state = 1;
                if (++pIter->m_pEntry != pMap->m_entries + pMap->m_count)
                    continue;
            }
            pIter->m_state = 2;
        }
        if (!g_scriptManagerData.m_table40.m_initialized) {
            pIter->m_state = 0;
            state = 0;
            continue;
        }
        Unk_ScriptIdTable::Advance(pIter->m_it);
        state = 2;
        if (pIter->m_it.node == g_scriptManagerData.m_table40.EndNode()) {
            pIter->m_state = 0;
            state = 0;
        }
    }
}

// @func 0x009c0f30
// Third component of an overlay set name "anim-overlay-<a>-<b>-<c>" (0x9c2000), or "<MISSING>".
const char* sub_09c0f30(const char* setName, const char* a, const char* b)
{
    if (a && setName && b) {
        size_t lenA = strlen(a);
        size_t lenAB = lenA + strlen(b);
        if (lenAB + 0xf < strlen(setName))
            return setName + lenAB + 0xf;
    }
    return "<MISSING>";
}

// @func 0x009c0fa0
// Add the nodes of a DC anim node description: a blend (0xb249ac72) adds a "blend" node and both
// children, an indirect node (0x1c3f471c) evaluates its lambda to the node to use, an anim
// (0xef949d7d) adds its animation (or the result of its name lambda).
void sub_09c0fa0(const Unk_AnimNodeDesc* pDesc, const Unk_AnimCtrlInfo* pInfo, Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeBuf* pBuf)
{
    if (!pDesc)
        return;
    if (pBuf->m_count >= pBuf->m_capacity)
        return;
    switch (pDesc->m_typeId) {
    case 0xb249ac72: {
        Unk_OvlDbgTreeNode* pNode = OvlDbg_NewNode(pBuf);
        pNode->m_name = 0xd30e762e;
        OvlDbg_AddChild(pParent, pNode);
        sub_09c0fa0((const Unk_AnimNodeDesc*)pDesc->m_08, pInfo, pNode, pBuf);
        sub_09c0fa0((const Unk_AnimNodeDesc*)pDesc->m_10, pInfo, pNode, pBuf);
        return;
    }
    case 0x1c3f471c: {
        if (!pInfo)
            return;
        Unk_AnimCtrlInfo info = *pInfo;
        Unk_ScriptValue argv[2];
        argv[0].m_ptr = (void*)pDesc;
        argv[1].m_ptr = &info;
        Unk_ScriptValue r = Unk_ScriptEvalChecked(pDesc->m_18, 0xf5b7af36, 2, argv);
        sub_09c0fa0((const Unk_AnimNodeDesc*)r.m_ptr, pInfo, pParent, pBuf);
        return;
    }
    case 0xef949d7d: {
        uint32_t name = pDesc->m_04;
        const Unk_ScriptLambda* pLambda = (const Unk_ScriptLambda*)pDesc->m_10;
        if (pInfo && pLambda) {
            Unk_AnimCtrlInfo info = *pInfo;
            Unk_ScriptValue argv[2];
            argv[0].m_ptr = (void*)pDesc;
            argv[1].m_ptr = &info;
            name = Unk_ScriptEvalChecked(pLambda, 0xdf832922, 2, argv).m_u32;
        }
        Unk_OvlDbgTreeNode* pNode = OvlDbg_NewNode(pBuf);
        pNode->m_name = name;
        OvlDbg_AddChild(pParent, pNode);
        return;
    }
    default:
        return;
    }
}

// @func 0x009c12a0
// Add a state node (its key), the state's animation (when non-zero) under it, then its tree.
// The tree table override replaces the tree (when set), the animation (mask 1) and the
// animation lambda (mask 2).
void sub_09c12a0(const Unk_OvlDbgStateRec* pState, const Unk_AnimCtrlInfo* pInfo, Unk_OvlDbgTreeNode* pParent,
                 Unk_OvlDbgTreeBuf* pBuf, const Unk_AnimStateOverride* pOverride)
{
    if (!pState)
        return;
    if (pBuf->m_count >= pBuf->m_capacity)
        return;
    const Unk_AnimNodeDesc* pTree = pState->m_pTree;
    uint32_t anim = pState->m_anim;
    const Unk_ScriptLambda* pLambda = pState->m_pAnimLambda;
    if (pOverride) {
        if (pOverride->m_pNodeDesc)
            pTree = pOverride->m_pNodeDesc;
        if (pOverride->m_mask & 1)
            anim = pOverride->m_animName;
        if (pOverride->m_mask & 2)
            pLambda = pOverride->m_pAnimLambda;
    }
    if (pInfo && pLambda) {
        Unk_AnimCtrlInfo info = *pInfo;
        Unk_ScriptValue argv[2];
        argv[0].m_ptr = (void*)pState;
        argv[1].m_ptr = &info;
        anim = Unk_ScriptEvalChecked(pLambda, 0x54fbf9ea, 2, argv).m_u32;
    }
    Unk_OvlDbgTreeNode* pNode = OvlDbg_NewNode(pBuf);
    pNode->m_name = pState->m_key;
    pNode->m_isState = 1;
    OvlDbg_AddChild(pParent, pNode);
    if (anim) {
        // Neither cleared nor checked against the capacity (as compiled).
        Unk_OvlDbgTreeNode* pAnim = &pBuf->m_pNodes[pBuf->m_count++];
        pAnim->m_name = anim;
        OvlDbg_AddChild(pNode, pAnim);
    }
    sub_09c0fa0(pTree, pInfo, pNode, pBuf);
}

// @func 0x009c14a0
// Anim tree ids of an object: for an object of the class g_167af58 with a DC list id at +0x9e8,
// one id per entry whose symbol resolves in module 0xa18a9ff.  The id added is the constant 0
// (as compiled: the name of the entry is gone in this build).  At least one id (0) is returned.
void sub_09c14a0(const Unk_OvlDbgStateRec* pState, Process* pObj, uint32_t maxIds, uint32_t* pIds, int32_t* pCount)
{
    *pCount = 0;
    if (Unk_TypeRecordIsA(pObj->field_38, g_167af58)) {
        uint32_t listId = *(const uint32_t*)((const uint8_t*)pObj + 0x9e8);   // [V 0x9c14eb] subclass field
        if (listId) {
            const Unk_OvlDbgTreeIdTable* pTable = (const Unk_OvlDbgTreeIdTable*)sub_0bc4d50(listId, 0x13c513ac, NULL);
            if (pTable && pTable->m_count) {
                for (uint32_t i = 0; i < pTable->m_count; i++) {
                    const Unk_OvlDbgTreeIdSet* pSet = pTable->m_pSets[i];
                    if (!pSet || !pSet->m_count)
                        continue;
                    for (uint32_t j = 0; j < pSet->m_count; j++) {
                        const Unk_OvlDbgTreeIdGroup* pGroup = &pSet->m_pGroups[j];
                        if (!pGroup || !pGroup->m_count)
                            continue;
                        for (uint32_t k = 0; k < pGroup->m_count; k++) {
                            if (!sub_0bc4d50(pGroup->m_pPairs[k].m_id, 0xa18a9ff, NULL))
                                continue;
                            int32_t n = *pCount;
                            int32_t m;
                            for (m = n - 1; m >= 0; --m)
                                if (pIds[m] == 0)
                                    break;
                            if (m >= 0)
                                continue;
                            if ((uint32_t)n >= maxIds)
                                return;
                            *pCount = n + 1;
                            pIds[n] = 0;
                        }
                    }
                }
            }
        }
    }
    if (*pCount == 0 && 0u < maxIds) {
        *pCount = 1;
        pIds[0] = 0;
    }
}

// @func 0x009c1650
// Add a state of an object's anim control (tree table override and info block of the control).
void sub_09c1650(const Unk_OvlDbgStateRec* pState, Process* pObj, Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeBuf* pBuf)
{
    if (!pObj)
        return;
    void* pAnimControl = OvlDbg_AnimControl(pObj);
    if (!pState || !pAnimControl)
        return;
    if (pBuf->m_count >= pBuf->m_capacity)
        return;
    const Unk_AnimTreeTable* pTreeTable = (const Unk_AnimTreeTable*)sub_09f9660(OvlDbg_AnimControl(pObj));
    const Unk_AnimStateOverride* pOverride = (const Unk_AnimStateOverride*)pTreeTable->Lookup(pState->m_key);
    const Unk_AnimCtrlInfo* pInfo = (const Unk_AnimCtrlInfo*)sub_09fa790(OvlDbg_AnimControl(pObj));
    sub_09c12a0(pState, pInfo, pParent, pBuf, pOverride);
}

// @func 0x009c16f0
// Add a state once per anim tree id of the object (0x9c14a0): a non-zero id adds a tree node and
// uses the override found in the id's DC map; id 0 adds the state directly.
void sub_09c16f0(const Unk_OvlDbgStateRec* pState, Process* pObj, Unk_OvlDbgTreeNode* pParent, Unk_OvlDbgTreeBuf* pBuf)
{
    if (!pState || !pObj)
        return;
    if (pBuf->m_count >= pBuf->m_capacity)
        return;
    uint32_t ids[0x40];
    int32_t numIds = 0;
    sub_09c14a0(pState, pObj, 0x40, ids, &numIds);
    uint64_t n = (uint32_t)numIds;
    for (uint64_t i = 0; i < n; i++) {
        uint32_t id = ids[i];
        const Unk_AnimStateOverride* pOverride = NULL;
        if (id) {
            const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(id);
            if (!pMap)
                continue;
            pOverride = (const Unk_AnimStateOverride*)sub_0bc4820(pMap, pState->m_key);
            if (!pOverride)
                continue;
        }
        if (pBuf->m_count >= pBuf->m_capacity)
            return;
        Unk_OvlDbgTreeNode* pNode = pParent;
        if (id) {
            pNode = OvlDbg_NewNode(pBuf);
            pNode->m_name = id;
            pNode->m_isTree = 1;
            OvlDbg_AddChild(pParent, pNode);
        }
        sub_09c12a0(pState, NULL, pNode, pBuf, pOverride);
    }
}

// @func 0x009c18f0
// Instance visitor (sub_09fe630) of 0x9c1960: add the state of the instance.  [V snapshot +0x08]
bool sub_09c18f0(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtxArg)
{
    Unk_OvlDbgVisitCtx* pCtx = (Unk_OvlDbgVisitCtx*)pCtxArg;
    if (!pCtx)
        return false;
    Unk_OvlDbgTreeBuf* pBuf = pCtx->m_pBuf;
    if (!pBuf)
        return false;
    if (!pCtx->m_pActor)
        return false;
    if (pBuf->m_count >= pBuf->m_capacity)
        return false;
    uint32_t key = *(const uint32_t*)(pInst->m_snapshot + 8);
    const Unk_AnimTreeKeyRecord* pRec = sub_09b4c20(pCtx->m_pActor, key);
    if (pRec)
        sub_09c1650((const Unk_OvlDbgStateRec*)pRec, pCtx->m_pObj, pCtx->m_pRoot, pCtx->m_pBuf);
    return true;
}

// @func 0x009c1960
// Build the anim tree of an object: a root node, then either the states of the running
// instances (base state layer first, then the other state layers) or every state of the actor.
void sub_09c1960(Process* pObj, Unk_OvlDbgTreeBuf* pBuf, bool fromInstances)
{
    pBuf->m_count = 0;
    memset(pBuf->m_pNodes, 0, (size_t)pBuf->m_capacity * sizeof(Unk_OvlDbgTreeNode));
    if (pBuf->m_capacity == 0)
        return;
    Unk_OvlDbgTreeNode* pRoot = &pBuf->m_pNodes[pBuf->m_count++];
    pRoot->m_name = 0x19d64d2a;
    if (!pObj)
        return;
    void* pAnimControl = OvlDbg_AnimControl(pObj);
    if (!pAnimControl)
        return;
    Unk_OvlDbgVisitCtx ctx;
    ctx.m_pObj = pObj;
    ctx.m_pActor = (const Unk_AnimTreeKeySource*)sub_09fa7c0(OvlDbg_AnimControl(pObj));
    ctx.m_pRoot = pRoot;
    ctx.m_pBuf = pBuf;
    if (fromInstances) {
        Unk_AnimStateLayer* pBase = (Unk_AnimStateLayer*)sub_09fade0(pAnimControl);
        if (!pBase)
            return;
        sub_09fe630(pBase, sub_09c18f0, &ctx);
        for (uint32_t i = 0; i < ((Unk_AnimCtrl*)pAnimControl)->m_numLayers; i++) {
            const AnimLayer* pLayer = sub_09faab0(pAnimControl, (int32_t)i);
            if (pLayer && pLayer != (const AnimLayer*)pBase && pLayer->m_type == 2)
                sub_09fe630((Unk_AnimStateLayer*)pLayer, sub_09c18f0, &ctx);
        }
    } else {
        const Unk_AnimTreeKeySource* pActor = (const Unk_AnimTreeKeySource*)sub_09fa7c0(pAnimControl);
        if (!pActor || !pActor->m_pRecords || !pActor->m_numRecords)
            return;
        sub_09c16f0((const Unk_OvlDbgStateRec*)&pActor->m_pRecords[0], pObj, pRoot, pBuf);
        for (uint32_t i = 1; i < pActor->m_numRecords; i++)
            sub_09c16f0((const Unk_OvlDbgStateRec*)&pActor->m_pRecords[i], pObj, pRoot, pBuf);
    }
}

// @func 0x009c1b10
// The DC states of an object's anim actor (at most maxStates).
void sub_09c1b10(Process* pObj, const Unk_OvlDbgStateRec** ppStates, uint32_t maxStates, uint32_t* pCount)
{
    *pCount = 0;
    void* pAnimControl = OvlDbg_AnimControl(pObj);
    if (!pAnimControl)
        return;
    const Unk_AnimTreeKeySource* pActor = (const Unk_AnimTreeKeySource*)sub_09fa7c0(pAnimControl);
    if (!pActor || !pActor->m_pRecords)
        return;
    uint32_t n = pActor->m_numRecords > maxStates ? maxStates : pActor->m_numRecords;
    *pCount = n;
    for (uint32_t i = 0; i < n; i++)
        ppStates[i] = (const Unk_OvlDbgStateRec*)&pActor->m_pRecords[i];
}

// @func 0x009c1d20
// Sort states by name.
void sub_09c1d20(const Unk_OvlDbgStateRec** ppStates, uint32_t numStates)
{
    if (numStates < 2)
        return;
    ScopedTempAllocator temp("", 0, "");
    uint32_t bytes = numStates * 8;
    int32_t* pStack = (int32_t*)operator new[](bytes);
    sub_09c4f60(ppStates, numStates, CompareAnimStateNames, pStack, bytes);
}

// @func 0x009c1d90
int CompareAnimStateNames(const Unk_OvlDbgStateRec* a, const Unk_OvlDbgStateRec* b)
{
    RECON_ASSERT(a && b, "a && b", ANIM_OVERLAY_DEBUGGER_FILE, "CompareAnimStateNames", 0x4d2);
    const char* nameA = a->m_name;
    const char* nameB = b->m_name;
    RECON_ASSERT(nameA && nameB, "nameA && nameB", ANIM_OVERLAY_DEBUGGER_FILE, "CompareAnimStateNames", 0x4d5);
    return strcmp(nameA, nameB);
}

// @func 0x009c1e30
// Group of states sharing the next '-'-separated name segment after `offset`: returns the group
// size and the end of the segment (past the '-'), or 1 and 0 for groups smaller than 3.
// An index past the end returns 0.
uint32_t sub_09c1e30(const Unk_OvlDbgStateRec* const* ppStates, uint32_t numStates, uint32_t index, size_t offset, size_t* pEnd)
{
    *pEnd = 0;
    if (index >= numStates)
        return 0;
    const char* name = ppStates[index]->m_name;
    if (strlen(name) < offset)
        return 1;
    size_t end = offset;
    for (;;) {
        char c = name[end];
        if (!c)
            break;
        end++;
        if (c == '-')
            break;
    }
    size_t len = end - offset;
    uint32_t count = 1;
    if (len != 0) {
        uint64_t k = 0;
        for (;;) {
            if (index + 1 + (uint32_t)k >= numStates)
                break;
            const char* other = ppStates[index + 1 + k]->m_name;
            if (strlen(other) < offset)
                break;
            if (strncmp(name + offset, other + offset, len) != 0)
                break;
            k++;
        }
        count = (uint32_t)k + 1;
    }
    if (count < 3) {
        *pEnd = 0;
        return 1;
    }
    *pEnd = end;
    return count;
}

// @func 0x009c1f60
// First selectable animation of the running anim tree of an object (16 nodes), or 0.
uint32_t sub_09c1f60(Process* pObj)
{
    Unk_OvlDbgTreeNode nodes[0x10];
    Unk_OvlDbgTreeBuf buf;
    buf.m_pNodes = nodes;
    buf.m_capacity = 0x10;
    buf.m_count = 0;
    sub_09c1960(pObj, &buf, true);
    for (uint64_t i = 0; i < buf.m_count; i++)
        if (OvlDbg_IsAnimNode(&nodes[i]))
            return nodes[i].m_name;
    return 0;
}

// @func 0x009c2000
// Overlay set name "anim-overlay-<a>-<b>-<c>" (255 characters at most).
void sub_09c2000(const char* a, const char* b, const char* c, char* pOut)
{
    snprintf(pOut, 0xff, "%s%s-%s-%s", "anim-overlay-", a, b, c);
    pOut[0xff] = 0;
}

// @func 0x009c2040
// Collect the animation names of an overlay set: each entry's input name into pInputs (unique)
// and each entry's output name into pOutputs (unique, and not already an input).  True when a
// list overflows (the count is compared with `>`: one entry more than the maximum fits).
bool sub_09c2040(const Unk_DcAnimOverlaySet* pSet, uint32_t maxOutputs, uint32_t* pOutputs, int32_t* pNumOutputs,
                 uint32_t maxInputs, uint32_t* pInputs, int32_t* pNumInputs)
{
    for (uint32_t i = 0; i < pSet->m_count; i++) {
        uint32_t output = pSet->m_pNames[i];
        uint32_t input = pSet->m_pEntries[i].m_animName;
        int32_t n = *pNumInputs;
        int32_t j;
        for (j = n - 1; j >= 0; --j)
            if (pInputs[j] == input)
                break;
        if (j < 0) {
            if ((uint32_t)n > maxInputs)
                return true;
            *pNumInputs = n + 1;
            pInputs[n] = input;
        }
        int32_t m = *pNumOutputs;
        for (j = m - 1; j >= 0; --j)
            if (pOutputs[j] == output)
                break;
        if (j >= 0)
            continue;
        for (j = *pNumInputs - 1; j >= 0; --j)
            if (pInputs[j] == output)
                break;
        if (j >= 0)
            continue;
        if ((uint32_t)m > maxOutputs)
            return true;
        *pNumOutputs = m + 1;
        pOutputs[m] = output;
    }
    return false;
}

// @func 0x009c2170
// Copy the part of an overlay set name between "anim-overlay-" and the last occurrence of
// `suffix` (one character before it), at most maxLen characters.
void sub_09c2170(const char* name, const char* suffix, int32_t maxLen, char* pOut)
{
    size_t nameLen = strlen(name);
    size_t suffixLen = strlen(suffix);
    int32_t pos = 0;
    size_t len;
    if (nameLen >= suffixLen) {
        size_t last = nameLen - suffixLen;
        if (last >= 0xd) {
            for (size_t i = 0xd; i <= last; i++)
                if (strncmp(name + i, suffix, suffixLen) == 0)
                    pos = (int32_t)i - 0xe;
            if (pos < 0) {
                len = 0;
                goto copy;
            }
        }
    }
    if (pos > maxLen)
        pos = maxLen;
    len = (size_t)(int64_t)pos;
copy:
    strncpy(pOut, name + 0xd, len);
    pOut[len] = 0;
}

// @func 0x009c2240
// Read "<root>/debug/<object>-input-anims.cfg": the string ids of the "Anims" list.  True when
// pIds overflowed (count compared with `>`, as compiled).
bool sub_09c2240(Process* pProc, uint32_t maxIds, uint32_t* pIds, uint32_t* pCount)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");
    *pCount = 0;
    char path[0x400];
    snprintf(path, 0x3ff, "%s/debug/%s-input-anims.cfg", (const char*)g_1524a70.field_00 + 0xd18, pProc->field_28);
    Unk_Parser parser;
    sub_0be6210(&parser);
    {
        Unk_OvlDbgFileStream stream(path);
        sub_0be70a0(&parser, (Unk_ParserStream*)(void*)&stream, false);
        stream.Close();
    }
    bool overflow = false;
    Unk_ParserNode* pList = sub_0be7db0(&parser, "Anims", NULL);
    if (pList) {
        Unk_ParserNode* pNode = sub_0be5f90(pList, 0);
        int32_t i = 1;
        while (pNode) {
            if (*pCount > maxIds) {
                overflow = true;
                break;
            }
            uint32_t id = StringToStringId(sub_0be7ba0(pNode), false);
            pIds[(*pCount)++] = id;
            pNode = sub_0be5f90(pList, i++);
        }
    }
    sub_0be6230(&parser);
    PopAllocator();
    return overflow;
}

// @func 0x009c2490 sym=_ZN20Unk_OvlDbgFileStreamD1Ev
// @func 0x009c4220 sym=_ZN20Unk_OvlDbgFileStreamD0Ev
Unk_OvlDbgFileStream::~Unk_OvlDbgFileStream()
{
    delete[] m_pBuffer;
    if (m_fh)
        g_1743038.sub_0a48ab0(m_fh);
    m_fh = 0;
}

// Constructor (inlined in 0x9c2240): open and read the first block.
Unk_OvlDbgFileStream::Unk_OvlDbgFileStream(const char* path)
{
    m_pos = 0;
    m_size = 0;
    strcpy(m_path, path);
    if (g_1743038.sub_0a489b0(path, &m_fh, 0, 0) > 0)
        m_fh = 0;
    m_pBuffer = new char[0x1400];
    int64_t nRead = 0;
    if (m_fh)
        g_1743038.sub_0a48c00(m_fh, m_pBuffer, 0x1400, &nRead, 1, 0);
    m_size = (uint32_t)nRead;
    m_pos = 0;
}

void Unk_OvlDbgFileStream::Close()
{
    if (m_fh)
        g_1743038.sub_0a48ab0(m_fh);
    m_fh = 0;
}

// @func 0x009c24e0
// Selectable animations of every DC state of an object (one 256-node tree per state), with the
// name of the state each was found in.  True on error (no object / anim control, or pNames full).
bool sub_09c24e0(Process* pObj, uint32_t maxNames, uint32_t* pNames, int32_t* pCount, const char** pStateNames)
{
    if (!pObj)
        return true;
    if (!OvlDbg_AnimControl(pObj))
        return true;
    const Unk_OvlDbgStateRec* states[0x400];
    uint32_t numStates;
    sub_09c1b10(pObj, states, 0x400, &numStates);
    Unk_OvlDbgTreeNode nodes[0x100];
    Unk_OvlDbgTreeBuf buf;
    buf.m_pNodes = nodes;
    buf.m_capacity = 0x100;
    for (uint64_t s = 0; s < numStates; s++) {
        const Unk_OvlDbgStateRec* pState = states[s];
        buf.m_count = 0;
        memset(buf.m_pNodes, 0, (size_t)buf.m_capacity * sizeof(Unk_OvlDbgTreeNode));
        Unk_OvlDbgTreeNode* pRoot = &buf.m_pNodes[buf.m_count++];
        pRoot->m_name = 0x19d64d2a;
        sub_09c16f0(pState, pObj, pRoot, &buf);
        for (uint64_t i = 1; i < buf.m_count; i++) {
            const Unk_OvlDbgTreeNode* pNode = &nodes[i];
            if (pNode->m_isState || pNode->m_isTree)
                continue;
            uint32_t name = pNode->m_name;
            if (name == 0xd30e762e || name == 0 || name == 0x19d64d2a)
                continue;
            int32_t n = *pCount;
            int32_t j;
            for (j = n - 1; j >= 0; --j)
                if (pNames[j] == name)
                    break;
            if (j >= 0)
                continue;
            if ((uint32_t)n >= maxNames)
                return true;
            pNames[n] = name;
            pStateNames[*pCount] = pState->m_name;
            *pCount = *pCount + 1;
        }
    }
    return false;
}

// @func 0x009c28d0
void sub_09c28d0()
{
    delete g_1716220;
    g_1716220 = NULL;
}

// @func 0x009c2900
// Create the "AnimOverlay Debugger" menu.
Unk_DMenu* sub_09c2900()
{
    g_1716230 = 0;
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "AnimOverlay Debugger", 0, 0);
    g_1716228 = pMenu;
    *(void**)pMenu = vt_014ea8f8 + 2;
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(pItem, "Toggle Enable", sub_09c02b0, 0, 0);
    sub_0a2dcc0(pMenu, pItem);
    g_1716230++;
    Unk_DMenu* pMenu2 = g_1716228;
    pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(pItem, "Show Anim Tree", &g_1716234);
    sub_0a2dcc0(pMenu2, pItem);
    g_1716230++;
    return g_1716228;
}

// @func 0x009c29d0
Unk_AnimOverlayDebugger::Unk_AnimOverlayDebugger()
{
    m_numPasses = 1;
    m_pass = 1;
    m_lastPass = 1;
    m_animName = 0;
    m_10 = 0;
    m_enabled = false;
    // One 0x180d-byte clear in the image: +0x18 .. m_passLabel[0].
    m_menuIndex = 0;
    memset(m_overlayIds, 0, sizeof(m_overlayIds));
    m_numOverlayIds = 0;
    memset(m_layers, 0, sizeof(m_layers));
    m_numLayers = 0;
    m_passLabel[0] = 0;
    m_pAnimItem = NULL;
    m_pPassItem = NULL;
    m_cycle = false;
}

// @func 0x009c2a20
void sub_09c2a20()
{
}

// @func 0x009c2a30
// Leftover of a name check over the overlay symbols (only the stripped name copies remain).
bool Unk_AnimOverlayDebugger::sub_09c2a30(void* a1, const void* p, void* a3, void* a4, uint32_t* pCount)
{
    *pCount = 0;
    if (p) {
        for (uint32_t i = 0; i < m_numOverlayIds; i++) {
            char name[0x100];
            strncpy(name, "input-anims.cfg", 0);
        }
    }
    return true;
}

// @func 0x009c2aa0
// A menu named `name` (the per-symbol loop only keeps the stripped name copies).
Unk_DMenu* Unk_AnimOverlayDebugger::sub_09c2aa0(void* a1, const char* name)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, name, 0, 0);
    if (name) {
        for (uint32_t i = 0; i < m_numOverlayIds; i++) {
            char buf[0x100];
            strncpy(buf, "input-anims.cfg", 0);
        }
    }
    return pMenu;
}

// @func 0x009c2b30
// The "Select Animation" menu (filled when opened, sub_09c43e0).
Unk_DMenu* sub_09c2b30()
{
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Select Animation", 0, 0);
    *(void**)pMenu = vt_014ea968 + 2;
    return pMenu;
}

// @func 0x009c2b70
// Build the debugger items of the menu: dump, check, pass, input animation, pass animation,
// separator; then the layer items (Refresh).
void Unk_AnimOverlayDebugger::Enable()
{
    if (m_enabled)
        return;
    Unk_OvlDbgSymbolIter iter;
    OvlDbg_IterBegin(&iter);
    sub_09c0d90("anim-overlay-", &iter, m_overlayIds, 0x400, &m_numOverlayIds);
    m_animName = sub_09c1f60(OvlDbg_Selected());
    memset(g_1716240, ' ', 0xff);
    g_1716240[0xff] = 0;
    m_menuIndex = g_1716230;
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    PushAllocator(&ctx, "", 0, "");

    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, "Dump Standard NPC Overlays", sub_09c0c70, 0, 0);
    sub_0a2dcc0(g_1716228, pItem);
    g_1716230++;
    pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, "Check for unused overlay entries", sub_09c31f0, 0, 0);
    sub_0a2dcc0(g_1716228, pItem);
    g_1716230++;

    pItem = (Unk_DMenuItem*)operator new(0xc8);
    Unk_DMenuIntPair range = { 1, 0x20 };
    Unk_DMenuIntPair steps = { 1, 1 };
    sub_0a2aed0(pItem, "Pass = ", &m_pass, &range, &steps);
    m_lastPass = m_pass;
    OvlDbg_SetItemFormat(pItem, m_passLabel);
    strncpy(m_passLabel, "%d / 0", 0x20);
    sub_0a2dcc0(g_1716228, pItem);
    g_1716230++;

    Unk_DMenu* pSelect = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pSelect, "Select Animation", 0, 0);
    *(void**)pSelect = vt_014ea968 + 2;
    pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(pItem, g_1716240, pSelect, NULL, 0);
    m_pAnimItem = pItem;
    sub_0a2dcc0(g_1716228, pItem);
    UpdateLabels();
    g_1716230++;

    pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, g_1716240, sub_09c01d0, 0, 0);
    m_pPassItem = pItem;
    sub_0a2dcc0(g_1716228, pItem);
    g_1716230++;

    Unk_DMenu* pMenu = g_1716228;
    pItem = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(pItem);
    sub_0a2dcc0(pMenu, pItem);
    g_1716230++;
    PopAllocator();
    m_enabled = true;
    Refresh();
}

// @func 0x009c3070
// Remove the debugger items (from m_menuIndex on).  m_pPassItem is not cleared (as compiled).
void Unk_AnimOverlayDebugger::Disable()
{
    if (!m_enabled)
        return;
    m_pAnimItem = NULL;
    g_1716230 = m_menuIndex;
    m_numLayers = 0;
    ClearLayerItems();
    m_enabled = false;
}

// @func 0x009c3100
bool Unk_AnimOverlayDebugger::CollectOverlayIds()
{
    Unk_OvlDbgSymbolIter iter;
    OvlDbg_IterBegin(&iter);
    return sub_09c0d90("anim-overlay-", &iter, m_overlayIds, 0x400, &m_numOverlayIds);
}

// @func 0x009c31f0
// "Check for unused overlay entries": only the selection lookup is left in this build.
bool sub_09c31f0(Unk_DMenuItem* pItem, int32_t msg)
{
    if (msg != 4)
        return false;
    OvlDbg_Selected();
    return true;
}

// @func 0x009c3210
void Unk_AnimOverlayDebugger::UpdateLabels()
{
    if (m_pAnimItem) {
        char label[34];
        memcpy(label, kInputAnimLabel, sizeof(label));
        snprintf(OvlDbg_ItemText(m_pAnimItem), 0xff, "%s : %s%s", label, OvlDbg_IdName(m_animName),
                 m_cycle ? "(CYCLE!)" : "");
    }
    if (m_pPassItem) {
        char label[34];
        memcpy(label, kPassAnimLabel, sizeof(label));
        snprintf(OvlDbg_ItemText(m_pPassItem), 0xff, "%s : %s", label, OvlDbg_IdName(m_10));
    }
}

// @func 0x009c3300
// Rebuild the layer items when the object's layers or sets changed, else re-walk when the pass
// changed.
void Unk_AnimOverlayDebugger::Refresh()
{
    if (!m_enabled || !g_1716228)
        return;
    if (LayersChanged()) {
        while (Unk_DMenuItem* pItem = sub_0a2d410(g_1716228, (int32_t)g_1716230))
            sub_0a2dd70(g_1716228, pItem);
        m_numLayers = 0;
        BuildLayerItems();
        return;
    }
    if (m_pass != m_lastPass)
        Update();
}

// @func 0x009c3420
void Unk_AnimOverlayDebugger::ClearLayerItems()
{
    OvlDbg_RemoveItemsFromIndex();
    m_numLayers = 0;
}

// @func 0x009c3480
bool Unk_AnimOverlayDebugger::LayersChanged()
{
    Process* pProc = OvlDbg_Selected();
    if (pProc) {
        void* pAnimControl = OvlDbg_AnimControl(pProc);
        if (pAnimControl) {
            const Unk_AnimOverlays* pOverlays = OvlDbg_Overlays(pAnimControl);
            if (pOverlays) {
                uint32_t n = pOverlays->sub_09ee0a0();
                if (n != m_numLayers)
                    return true;
                for (uint32_t i = 0; i < n; i++)
                    if (m_layers[i].m_setId != pOverlays->m_pSetIds[i])
                        return true;
                return false;
            }
        }
    }
    return m_numLayers != 0;
}

// @func 0x009c3510
// One item per overlay layer of the selected object (at most 64), then the walk.
void Unk_AnimOverlayDebugger::BuildLayerItems()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    PushAllocator(&ctx, "", 0, "");
    Process* pProc = OvlDbg_Selected();
    const char* pMessage;
    if (!pProc) {
        pMessage = "<NOTHING SELECTED>";
    } else {
        void* pAnimControl = OvlDbg_AnimControl(pProc);
        const Unk_AnimOverlays* pOverlays = pAnimControl ? OvlDbg_Overlays(pAnimControl) : NULL;
        if (pOverlays && pOverlays->sub_09ee0a0()) {
            uint32_t n = pOverlays->sub_09ee0a0();
            m_numLayers = n < 0x40 ? n : 0x40;
            for (uint32_t i = 0; i < m_numLayers; i++) {
                char name[0x100];
                const char* pLayerName;
                sub_09c3d40(pOverlays, i, name, &pLayerName);
                Unk_OvlDbgLayer* pLayer = &m_layers[i];
                uint32_t setId = pOverlays->m_pSetIds[i];
                pLayer->m_setId = setId;
                pLayer->m_layerName = pLayerName;
                pLayer->m_setName = setId ? "<MISSING>" : "<not set>";
                pLayer->m_animName = 0;
                pLayer->m_remapped = false;
                Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
                sub_0a2c830(pItem, g_1716240, sub_09c01d0, 0, 0);
                FormatLayerItem(pLayer, pItem);
                sub_0a2dcc0(g_1716228, pItem);
            }
            Update();
            PopAllocator();
            return;
        }
        pMessage = "<NO ANIM OVERLAYS FOR SELECTED GAME OBJECT>";
    }
    Unk_DMenu* pMenu = g_1716228;
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, pMessage, sub_09c01d0, 0, 0);
    sub_0a2dcc0(pMenu, pItem);
    PopAllocator();
}

// @func 0x009c38b0
// Walk the overlay chain of m_animName through the selected object's overlay snapshot: each time
// the remapping goes back to the same or an earlier layer a new pass starts.  Layers record the
// name they produce in pass m_pass; m_10 is the name entering that pass.  More than 64 remaps is
// a cycle.  Then the labels and the layer items are refreshed.
void Unk_AnimOverlayDebugger::Update()
{
    for (uint32_t i = 0; i < m_numLayers; i++) {
        m_layers[i].m_animName = m_animName;
        m_layers[i].m_remapped = false;
    }
    m_cycle = false;
    Process* pProc = OvlDbg_Selected();
    if (!pProc)
        return;
    void* pAnimControl = OvlDbg_AnimControl(pProc);
    if (!pAnimControl)
        return;
    Unk_AnimOverlays* pOverlays = OvlDbg_Overlays(pAnimControl);
    if (!pOverlays)
        return;
    const Unk_AnimOverlay* pSnapshot = pOverlays->m_pOverlaySnapshot;
    if (!pSnapshot)
        return;
    m_10 = 0;
    Unk_AnimOverlayIter it;
    it.m_name = m_animName;
    it.m_group = -1;
    it.m_index = -1;
    it.m_pEntry = NULL;
    it.m_18 = 0;
    it.m_19 = 0;
    it = sub_09ef290(pSnapshot, it);
    uint32_t pass = 1;
    if (it.m_pEntry) {
        uint32_t name = m_animName;
        int32_t lastLayer = -1;
        uint32_t steps = 0;
        do {
            uint8_t type = it.m_pEntry->m_type;
            if (type > 3 || type == 1) {
                it = sub_09ef290(pSnapshot, it);
                continue;
            }
            int32_t layer = it.m_group;
            uint32_t newPass = pass;
            if (layer <= lastLayer) {
                newPass = pass + 1;
                if (pass == (uint32_t)m_pass) {
                    // The selected pass ended: later layers were not reached.
                    for (uint32_t j = (uint32_t)(lastLayer + 1); j < m_numLayers; j++)
                        m_layers[j].m_animName = 0;
                    goto step;
                }
            }
            if (newPass == (uint32_t)m_pass) {
                if (m_10 == 0)
                    m_10 = name;
                if ((uint32_t)layer < m_numLayers) {
                    for (uint32_t j = (uint32_t)layer; j < m_numLayers; j++)
                        m_layers[j].m_animName = it.m_pEntry->m_animName;
                    m_layers[layer].m_remapped = true;
                }
            }
        step:
            if (++steps > 0x40) {
                m_cycle = true;
                pass = newPass;
                break;
            }
            pass = newPass;
            name = it.m_pEntry->m_animName;
            lastLayer = layer;
            it.m_name = name;
            if (!(pSnapshot->m_1a & 1) && !it.m_19) {
                it.m_group = -1;
                it.m_index = -1;
                it.m_pEntry = NULL;
                it.m_18 = 0;
                it.m_19 = 0;
            }
            it = sub_09ef290(pSnapshot, it);
        } while (it.m_pEntry);
    }
    m_numPasses = pass;
    if ((uint32_t)m_pass > pass) {
        for (uint32_t i = 0; i < m_numLayers; i++)
            m_layers[i].m_animName = 0;
    } else if (m_10 == 0) {
        m_10 = m_animName;
    }
    m_lastPass = m_pass;
    char count[0x20];
    snprintf(count, 0x1f, "%d", pass);
    strncpy(m_passLabel, "%d / ", 0x20);
    strncat(m_passLabel, count, 0x20);
    ((Unk_DMenuNode*)g_1716228)->vf_20();
    UpdateLayerItems();
    UpdateLabels();
}

// @func 0x009c3d40
// Name of layer `index` of an overlay owner (its key in the priorities map).  Prints nothing in
// this build: *ppName is "" for a named layer, "<MISSING>" otherwise; buf is emptied.
void sub_09c3d40(const Unk_AnimOverlays* pOverlays, uint32_t index, char* buf, const char** ppName)
{
    const Unk_DcMap* pMap = pOverlays->m_pPriorities->m_pMap;
    for (uint64_t i = 0; i < (uint32_t)pMap->m_count; i++) {
        const int32_t* pIndex = (const int32_t*)pMap->m_values[i];
        if (pIndex && (uint32_t)*pIndex == index) {
            if (pMap->m_keys[i] != 0) {
                *ppName = "";
                strncpy(buf, "input-anims.cfg", 0);
                buf[0] = 0;
                return;
            }
            break;
        }
    }
    *ppName = "<MISSING>";
    buf[0] = 0;
}

// @func 0x009c3dc0
// "<layer> : <set> : - " (16-column fields; " - " when the walk reached the layer without a
// remap).
void Unk_AnimOverlayDebugger::FormatLayerItem(const Unk_OvlDbgLayer* pLayer, Unk_DMenuItem* pItem)
{
    const char* pLayerName = pLayer->m_layerName ? pLayer->m_layerName : "<MISSING>";
    const char* pSetName = pLayer->m_setName;
    const char* pMark = (pLayer->m_animName != 0 && !pLayer->m_remapped) ? " - " : "";
    char layerCol[16];
    OvlDbg_Column(layerCol, pLayerName);
    char setCol[16];
    OvlDbg_Column(setCol, pSetName);
    snprintf(OvlDbg_ItemText(pItem), 0xff, "%s : %s : %s", layerCol, setCol, pMark);
}

// @func 0x009c3ee0
void Unk_AnimOverlayDebugger::UpdateLayerItems()
{
    Unk_DMenuItem* pItem = sub_0a2d410(g_1716228, (int32_t)g_1716230);
    for (uint64_t i = 0; pItem; ) {
        FormatLayerItem(&m_layers[i], pItem);
        ++i;
        pItem = sub_0a2d410(g_1716228, (int32_t)(g_1716230 + (uint32_t)i));
        if (i > 0x3f)
            break;
    }
}

// @func 0x009c40a0
void sub_09c40a0()
{
}

// @func 0x009c40b0
// Layer-name leftover: only the stripped name copies remain.
uint32_t Unk_AnimOverlayDebugger::sub_09c40b0(const Unk_AnimOverlays* pOverlays)
{
    if (pOverlays && pOverlays->sub_09ee0a0()) {
        for (uint32_t i = 0; i < pOverlays->sub_09ee0a0(); i++) {
            const Unk_DcMap* pMap = pOverlays->m_pPriorities->m_pMap;
            for (uint64_t j = 0; j < (uint32_t)pMap->m_count; j++) {
                const int32_t* pIndex = (const int32_t*)pMap->m_values[j];
                if (pIndex && (uint32_t)*pIndex == i) {
                    if (pMap->m_keys[j] != 0) {
                        char name[0x100];
                        strncpy(name, "input-anims.cfg", 0);
                    }
                    break;
                }
            }
        }
    }
    return 0;
}

// @func 0x009c4170
// The overlay symbol ids as a list view (function-local static).
Unk_OvlDbgIdList* Unk_AnimOverlayDebugger::GetOverlayIdList()
{
    static Unk_OvlDbgIdList s_list;
    s_list.m_count = m_numOverlayIds;
    s_list.m_capacity = 0x400;
    s_list.m_pIds = m_overlayIds;
    return &s_list;
}

// @func 0x009c4200
Unk_OvlDbgIdList::~Unk_OvlDbgIdList()
{
    m_count = 0;
}

// @func 0x009c4210
void sub_09c4210()
{
}

// @func 0x009c4270
char Unk_OvlDbgFileStream::Get()
{
    uint32_t pos = m_pos;
    if (pos >= m_size) {
        int64_t nRead = 0;
        if (!m_fh) {
            m_pos = 0;
            m_size = 0;
            return 0;
        }
        g_1743038.sub_0a48c00(m_fh, m_pBuffer, 0x1400, &nRead, 1, 0);
        m_size = (uint32_t)nRead;
        m_pos = 0;
        if (!m_size)
            return 0;
        pos = 0;
    }
    m_pos = pos + 1;
    return m_pBuffer[pos];
}

// @func 0x009c4310
bool Unk_OvlDbgFileStream::Eof()
{
    return m_size == 0;
}

// @func 0x009c4320
const char* Unk_OvlDbgFileStream::GetName()
{
    return m_path;
}

// @func 0x009c4330
// Debugger menu, slot 0 (D1): the base menu destructor.
void sub_09c4330(Unk_DMenu* pMenu)
{
    sub_0a2d980(pMenu);
}

// @func 0x009c4340
// Debugger menu, slot 1 (D0).
void sub_09c4340(Unk_DMenu* pMenu)
{
    sub_0a2d980(pMenu);
    operator delete(pMenu);
}

// @func 0x009c4360
// Debugger menu, slot 3 (message): message 3 refreshes the debugger first.
void sub_09c4360(Unk_DMenu* pMenu, int32_t msg)
{
    if (msg == 3 && g_1716220)
        g_1716220->Refresh();
    sub_0a2e050(pMenu, msg);
}

// @func 0x009c43a0
// Slot 11 of both menu classes.
int32_t sub_09c43a0(Unk_DMenu* pMenu)
{
    return 0;
}

// @func 0x009c43b0
// "Select Animation" menu, slot 0 (D1).
void sub_09c43b0(Unk_DMenu* pMenu)
{
    sub_0a2d980(pMenu);
}

// @func 0x009c43c0
// "Select Animation" menu, slot 1 (D0).
void sub_09c43c0(Unk_DMenu* pMenu)
{
    sub_0a2d980(pMenu);
    operator delete(pMenu);
}

// @func 0x009c43e0
// "Select Animation" menu, slot 3 (message): message 0 (open) refills the menu.
void sub_09c43e0(Unk_DMenu* pMenu, int32_t msg)
{
    if (msg == 0 && g_1716220) {
        sub_0a2da80(pMenu);
        sub_09c4420(pMenu);
    }
    sub_0a2e050(pMenu, msg);
}

// @func 0x009c4420
// Fill a "Select Animation" menu: select by state, the asset and retargeted animation menus, a
// separator, then the animations of the running anim tree (64 nodes).
void sub_09c4420(Unk_DMenu* pMenu)
{
    Unk_OvlDbgTreeNode nodes[0x40];
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;
    PushAllocator(&ctx, "", 0, "");
    Process* pProc = OvlDbg_Selected();
    if (pProc && OvlDbg_AnimControl(pProc)) {
        Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2cdc0(pItem, "Select By State...", CreateSelectByStateMenu(pMenu, pProc), NULL, 0);
        sub_0a2dcc0(pMenu, pItem);
        sub_0a2dcc0(pMenu, CreateAnimationMenu("Asset Animation Names...", 1, OvlDbg_AnimControl(pProc),
                                               sub_09c0260, 0));
        sub_0a2dcc0(pMenu, CreateRetargetedAnimationMenu("Retargetted Asset Animation Names...",
                                                         OvlDbg_AnimControl(pProc), sub_09c0260, 0));
        pItem = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(pItem);
        sub_0a2dcc0(pMenu, pItem);
        Unk_OvlDbgTreeBuf buf;
        buf.m_pNodes = nodes;
        buf.m_capacity = 0x40;
        sub_09c1960(pProc, &buf, true);
        if (buf.m_count)
            sub_09c4910(pMenu, pMenu, buf.m_pNodes->m_pChild, 0);
    }
    PopAllocator();
}

// @func 0x009c45a0
// "Select State" menu of an object: its states sorted by name and grouped by name segment.
Unk_DMenu* CreateSelectByStateMenu(Unk_DMenu* pOwner, Process* pGameObj)
{
    RECON_ASSERT(pGameObj, "pGameObj", ANIM_OVERLAY_DEBUGGER_FILE, "CreateSelectByStateMenu", 0x17b);
    RECON_ASSERT(OvlDbg_AnimControl(pGameObj), "pGameObj->GetAnimControl()", ANIM_OVERLAY_DEBUGGER_FILE,
                 "CreateSelectByStateMenu", 0x17c);
    if (!pGameObj)
        return NULL;
    if (!OvlDbg_AnimControl(pGameObj))
        return NULL;
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Select State", 0, 0);
    const Unk_OvlDbgStateRec* states[0x400];
    uint32_t numStates;
    sub_09c1b10(pGameObj, states, 0x400, &numStates);
    sub_09c1d20(states, numStates);
    sub_09c4a70(pOwner, pGameObj, pMenu, states, numStates, 0);
    return pMenu;
}

// @func 0x009c4910
// Menu items of an anim tree, indented three spaces per level: animations select (item data =
// name), the others ("root", "blend", "<MISSING>", states, tree ids) are labels.
void sub_09c4910(Unk_DMenu* pOwner, Unk_DMenu* pMenu, const Unk_OvlDbgTreeNode* pNode, uint32_t depth)
{
    if (!pNode)
        return;
    uint32_t name = pNode->m_name;
    const char* pText;
    if (name == 0xd30e762e)
        pText = "blend";
    else if (name == 0)
        pText = "<MISSING>";
    else if (name == 0x19d64d2a)
        pText = "root";
    else
        pText = OvlDbg_IdName(name);
    uint64_t data = OvlDbg_IsAnimNode(pNode) ? name : 0;
    char text[0x100];
    size_t indent = (size_t)depth * 3;
    if (indent > 0xff)
        indent = 0xff;
    memset(text, ' ', indent);
    text[indent] = 0;
    strncat(text, pText, 0xff);
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(pItem, text, sub_09c0200, data, 0);
    sub_0a2dcc0(pMenu, pItem);
    sub_09c4910(pOwner, pMenu, pNode->m_pChild, depth + 1);
    sub_09c4910(pOwner, pMenu, pNode->m_pNext, depth);
}

// @func 0x009c4a70
// Items for a sorted run of states: three or more states sharing the next name segment go into a
// "<prefix>..." submenu (the prefix extended while the whole group shares it), the others get
// their own "Select Animation" submenu (0x9c4e70).
void sub_09c4a70(Unk_DMenu* pOwner, Process* pObj, Unk_DMenu* pMenu, const Unk_OvlDbgStateRec** ppStates,
                 uint32_t numStates, size_t offset)
{
    uint32_t i = 0;
    while (i < numStates) {
        size_t end;
        uint32_t count = sub_09c1e30(ppStates, numStates, i, offset, &end);
        if (count < 3) {
            sub_0a2dcc0(pMenu, sub_09c4e70(pOwner, pObj, ppStates[i]));
            i += 1;
            continue;
        }
        size_t prefix;
        for (;;) {
            prefix = end;
            if (sub_09c1e30(&ppStates[i], count, 0, prefix, &end) != count)
                break;
        }
        Unk_DMenu* pSub = (Unk_DMenu*)operator new(0xb0);
        sub_0a2d900(pSub, "Select State", 0, 0);
        char name[0x100];
        size_t len = prefix > 0xff ? 0xff : prefix;
        strncpy(name, ppStates[i]->m_name, len);
        name[len] = 0;
        char text[0x100];
        snprintf(text, 0xff, "%s...", name);
        Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2cdc0(pItem, text, pSub, NULL, 0);
        sub_09c4a70(pOwner, pObj, pSub, &ppStates[i], count, prefix);
        sub_0a2dcc0(pMenu, pItem);
        i += count;
    }
}

// @func 0x009c4e70
// "<state>" submenu item listing the animations of one state's tree (64 nodes).
Unk_DMenuItem* sub_09c4e70(Unk_DMenu* pOwner, Process* pObj, const Unk_OvlDbgStateRec* pState)
{
    Unk_OvlDbgTreeNode nodes[0x40];
    Unk_OvlDbgTreeBuf buf;
    buf.m_pNodes = nodes;
    buf.m_capacity = 0x40;
    memset(nodes, 0, sizeof(nodes));
    buf.m_count = 1;
    nodes[0].m_name = 0x19d64d2a;
    sub_09c16f0(pState, pObj, nodes, &buf);
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(pMenu, "Select Animation", 0, 0);
    if (buf.m_count)
        sub_09c4910(pOwner, pMenu, buf.m_pNodes->m_pChild, 0);
    const char* pName = pState->m_name ? pState->m_name : "<MISSING>";
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(pItem, pName, pMenu, NULL, 0);
    return pItem;
}

// @func 0x009c4f60
// QuickSort (bigsort.h) of state pointers with a comparator.
void sub_09c4f60(const Unk_OvlDbgStateRec** arr, uint32_t n, Unk_OvlDbgStateCompare cmp, int32_t* istack, uint32_t bufferSize)
{
    Unk_QuickSort(arr, n, cmp, istack, bufferSize);
}
static bool g_1716218;


// @func 0x009c04f0
bool DumpStandardNpcOverlays(Unk_AnimOverlayDebugger* debugger,Unk_OvlDbgWriter* writer)
{
    Process* proc=sub_0a75a60(sub_0a73e90());
    if(!proc)return false;
    auto control=sub_07dcc00((NdGameObject*)proc);
    if(!control)return false;
    auto overlays=*(Unk_AnimOverlays**)((char*)control+0x48);
    if(!overlays)return false;
    int base=overlays->GetLayerIndex(0x7339d08c);
    int layerA=overlays->GetLayerIndex(0x4e035ac6);
    int layerB=overlays->GetLayerIndex(0xd862a057);
    if((base|layerA|layerB)<0)return false;

    const char* names[1024]={};
    const char* states[1024]={};
    uint32_t ids[1024],inputs[1024];
    int32_t count=0;
    uint32_t used=0;
    bool complete=sub_09c24e0(proc,1024,ids,&count,names);
    if(g_1716218) {
        sub_09c2240(proc,1024,inputs,&used);
        for(unsigned i=0;i<used;i++) {
            for(int j=0;j<count;j++)if(ids[j]==inputs[i]) {
                ids[j]=0;
                states[i]=names[j];
                break;
            }
        }
    }
    unsigned cfg=used;
    if(!complete) {
        for(int i=0;i<count&&used<1024;i++) {
            if(!ids[i])continue;
            unsigned j=used;
            while(j&&inputs[j-1]!=ids[i])--j;
            if(!j) {
                inputs[used]=ids[i];
                states[used++]=names[i];
            }
        }
        char buf[256];
        for(unsigned i=0;i<overlays->sub_09ee0a0();i++)
            if(overlays->GetLayerName(i))strncpy(buf,"input-anims.cfg",0);
    }
    // The string ID names are empty in this build. The surviving copies have zero length.
    int layers[]={layerA,layerB};
    for(auto layer:layers) {
        char buf[256];
        if(overlays->GetLayerName(layer))strncpy(buf,"input-anims.cfg",0);
        buf[0]=0;
        for(int pass=0;pass<2;pass++)
            for(unsigned i=0;i<debugger->m_numOverlayIds;i++)strncpy(buf,"input-anims.cfg",0);
    }
    Unk_AnimOverlays local;
    local.sub_09edd10();
    Unk_AnimOverlay snapshot;
    RECON_ASSERT(overlays->sub_09ee0a0()<=128,"pOverlays->GetNumLayers() <= kMaxTempLayers",
                 ANIM_OVERLAY_DEBUGGER_FILE,"DumpStandardNpcOverlays",0x948);
    const Unk_DcAnimOverlaySet* sets[128]={};
    uint32_t setIds[128]={};
    Unk_AnimOverlayVariant variants[4]={};
    local.m_prioritiesId=overlays->m_prioritiesId;
    local.m_pSetIds=setIds;
    local.m_pPriorities=overlays->m_pPriorities;
    local.m_pOverlaySnapshot=&snapshot;
    snapshot.m_numOverlayLayers=overlays->sub_09ee0a0();
    snapshot.m_ppLayers=sets;
    snapshot.m_pVariants=variants;
    local.sub_09ee180(overlays->sub_09ee550(0x7339d08c),false);
    writer->Printf("input animation name, ");
    if(g_1716218)writer->Printf("is in CFG?, ");
    writer->Printf("state, ");
    writer->Printf("\n");
    for(unsigned i=0;i<used;i++) {
        writer->Printf("%s, ","");
        if(g_1716218)writer->Printf(i<cfg?"Y, ":"N, ");
        writer->Printf("%s, ",states[i]?states[i]:"<MISSING>");
        writer->Printf("\n");
    }
    sub_0c84c70(1,"Anims = { \n");
    for(unsigned i=0;i<used;i++)sub_0c84c70(1,"%s, \n","");
    sub_0c84c70(1," } \n ");
    return true;
}
