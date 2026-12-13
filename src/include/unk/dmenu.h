// Provisional declarations for the ndlib debug-menu system (shared/src/ndlib/debug/: nd-dmenu.cpp
// TU 1158, the menu iterator TU 1160, dmenu-cfg.cpp TU 1157) and its users
// (ndlib/settings/render-settings-menu.cpp TU 1376).
// NOT an original header.  Owner: o55-ndmisc-1.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
//
// unk/level.h and gamelib/state-script/ss-menu.cpp keep their own non-virtual views of the same
// objects (Unk_DMenuItem / Unk_DMenu, built through constructors); the polymorphic view here uses
// different names so both can coexist until the menu TUs are reconstructed.
#ifndef UNK_DMENU_H
#define UNK_DMENU_H

#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"   // g_1524a70

// ---- Menu node (menu or item) ----------------------------------------------------------------
// Every menu and menu item is reached through this base: a menu's children are its items, a
// submenu item's child 0 is its menu.  [V] slots +0x28 / +0x40 / +0x58 (0xa32ab0, 0xbc9900).
class Unk_DMenuNode
{
public:
    virtual ~Unk_DMenuNode();                    // +0x00 / +0x08 [I] (menus are deleted through +0x08)
    virtual void           vf_10();
    virtual void           vf_18(int32_t msg);   // +0x18 [V] message: 6 = read the value from g_172e3b8 (0xa278ca),
                                                 //   7 = write the value text into g_172e1b0 (0xa27a16)
    virtual void           vf_20();
    virtual Unk_DMenuNode* vf_28(int32_t index); // +0x28 [V] child `index`, NULL past the end
    virtual void           vf_30();
    virtual void           vf_38();
    virtual bool           vf_40();              // +0x40 [V] true for nodes whose child 0 is a submenu (0xbc99ac)
    virtual void           vf_48();
    virtual void           vf_50();
    virtual int32_t        vf_58();              // +0x58 [V] value kind: 1 float, 2 int, 3 bool, 5 function; 0 = no entry (0xbc99d7)

    uint8_t        pad_08[0x28 - 0x08];
    const char*    m_name;      // +0x28 [V] display name (0xbc9a7f, 0xa28f10)
    Unk_DMenuNode* m_pParent;   // +0x30 [V] parent node (0xa32b1e)
    uint8_t        pad_38[0x50 - 0x38];
    void*          m_pValue;    // +0x50 [V] the variable a value item edits (float / int / bool, 0xbc9a72..)
    uint8_t        pad_58[0x64 - 0x58];
    uint8_t        m_cfgFlags;  // +0x64 [V] dmenu-cfg.cpp: bit 1 value written by the last save (0xa27a2a),
                                //   bits 2-3 == 1: value is saved (0xa279f5; |= 6 when loaded, 0xa278c3),
                                //   bit 5 shortcut Alt, bit 6 shortcut Ctrl (0xa27d39)
    uint8_t        pad_65[0x70 - 0x65];
    char           m_shortcutKey;   // +0x70 [V] shortcut key, 0 = none (0xa27d04, 0xa27e70)
};

// Float item: keeps a copy of the value at +0xa0 [V 0xbc9799].
class Unk_DMenuFloatItem : public Unk_DMenuNode
{
public:
    uint8_t pad_71[0xa0 - 0x71];
    float   m_value;            // +0xa0 [V]
};

// ---- Depth-first iterator (TU 1160) -----------------------------------------------------------
// 0x30 bytes on the stack of every user [V 0xbc9914, 0xa28e35]; at most 16 levels (0xa32ac6).
struct Unk_DMenuIter
{
    Unk_DMenuNode* m_pCur;      // +0x00 [V]
    int32_t        m_depth;     // +0x08 [V]
    int16_t        m_index[18]; // +0x0c [V] child index per level
};
void           sub_0a32a70(Unk_DMenuIter* it, Unk_DMenuNode* root);   // 0xa32a70 init at root
bool           sub_0a32a90(Unk_DMenuIter* it);                        // 0xa32a90 current node has a child 0
Unk_DMenuNode* sub_0a32ab0(Unk_DMenuIter* it);                        // 0xa32ab0 descend to child 0
Unk_DMenuNode* sub_0a32b00(Unk_DMenuIter* it);                        // 0xa32b00 next sibling
Unk_DMenuNode* sub_0a32bd0(Unk_DMenuIter* it);                        // 0xa32bd0 next node depth-first (child, sibling, or a parent's sibling)

// ---- nd-dmenu.cpp (TU 1158) -------------------------------------------------------------------
// Finds the node named by a '|'-separated path below `root` (submenus are entered by their menu
// name or item name).  [V 0xa28e10]
Unk_DMenuNode* sub_0a28e10(Unk_DMenuNode* root, const char* path);

const char*    GetFullPath(Unk_DMenuNode* pNode);   // 0xa28890 [curated name] '|'-separated path of a node [I]

// Menu reached at g_1524a70.field_20->+0x30: iterated as a node by dmenu-cfg.cpp (0xa281c9) and
// holding at +0x90 the menu that render-settings-menu.cpp asserts as "pRootMenu" (0xbc9713).
class Unk_DMenuMenu : public Unk_DMenuNode
{
public:
    uint8_t        pad_71[0x90 - 0x71];
    Unk_DMenuNode* field_90;    // +0x90 [V 0xbc9713]
};
// The object at g_1524a70.field_20 (unk/process.h's Unk_1524a70_20 keeps its own view); read
// through Unk_GetDMenuHost() so that the two layouts stay independent.
struct Unk_DMenuHost
{
    uint8_t        pad_00[0x28];
    Unk_DMenuNode* field_28;    // +0x28 [V 0xa2817e] menu whose shortcuts config-reset clears
    Unk_DMenuMenu* field_30;    // +0x30 [V 0xa281c9, 0xbc970f]
};
static inline Unk_DMenuHost* Unk_GetDMenuHost()
{
    return (Unk_DMenuHost*)g_1524a70.field_20;
}

// ---- dmenu-cfg.cpp (TU 1157) ------------------------------------------------------------------
struct Unk_ParserNode;   // unk/text.h

// Menu given to the dmenu-cfg.cpp loaders and savers (devmenu.cpp passes the pointer at
// 0x156abf0): a menu that also keeps the config entries no menu item claimed, so that saving
// writes them back.  [V] 0xa27140 / 0xa271b0 / 0xa27220.
class Unk_DMenuRoot : public Unk_DMenuNode
{
public:
    uint8_t         pad_71[0xd0 - 0x71];
    Unk_ParserNode* m_otherSettings[32];    // +0x0d0 [V] copies of unmatched "name = value" entries
    Unk_ParserNode* m_otherShortcuts[32];   // +0x1d0 [V] copies of unmatched shortcut entries
    int32_t         m_numOtherSettings;     // +0x2d0 [V] at most 32
    int32_t         m_numOtherShortcuts;    // +0x2d4 [V] at most 32
};

// Shortcut key: returned in rax:rdx by sub_0a28340, 16 bytes on the stack at 0xa27e7b.
struct Unk_DMenuShortcut
{
    int32_t key;        // +0x00 [V] character code
    bool    alt;        // +0x04 [V] "Alt-"
    bool    ctrl;       // +0x05 [V] "Ctrl-"
    uint8_t pad_06[2];
    int64_t field_08;   // +0x08 [V] always 0
};

void              sub_0a27140(Unk_DMenuRoot* pRoot, const Unk_ParserNode* pNode);
void              sub_0a271b0(Unk_DMenuRoot* pRoot, const Unk_ParserNode* pNode);
void              sub_0a27220(Unk_DMenuRoot* pRoot);
int               sub_0a27930(Unk_DMenuRoot* pRoot, const char* path);
int               ReadShortcutFile(Unk_DMenuRoot* pRoot, const char* fileName);   // 0xa27ab0 [N]
int               sub_0a27db0(Unk_DMenuRoot* pRoot, const char* path);
void              sub_0a28090(Unk_DMenuNode* pMenu);
void              sub_0a280e0();
Unk_DMenuShortcut sub_0a28340(const char* text);
bool              sub_0a27890(Unk_ParserNode* pNode, void* ctx);     // settings-file entry callback
const char*       ToString(const Unk_DMenuShortcut& shortcut);       // 0xa27f40 [N assert function name]

// Value exchange with the items' vf_18 (also read by t1ps4/game/devmenu.cpp, TU 74).
struct Unk_172e1b0
{
    char           m_text[0x200];   // +0x000 [V] value text written by vf_18(7)
    Unk_DMenuNode* m_pItem;         // +0x200 [V] item being saved
};
extern Unk_172e1b0     g_172e1b0;
extern Unk_ParserNode* g_172e3b8;   // [V] config entry being loaded (vf_18(6))
extern bool            g_172e0d4;   // [V] the shortcut file failed to parse (message printed once)

// t1ps4/game/devmenu.cpp (TU 74): empty in this build; called after the shortcuts change.
void sub_006ec30();

// ---- render-settings-menu.cpp (TU 1376) -------------------------------------------------------
void sub_0bc98e0(Unk_DMenuNode* pMenu);   // 0xbc98e0 empty; called with a menu by dmenu-render.cpp

// ---- devmenu root pointer (appended by o55-ghud-1) --------------------------------------------
// The pointer at 0x156abf0 (see Unk_DMenuRoot above).  Same type as the earlier ad-hoc
// declaration in gesture-menu.cpp.  screen-shot-ctrl.cpp writes byte +0xa9 [V 0x60ed4b].
extern void* g_156abf0;

// ---- appended by o55-glib-2 (nd-actor-viewer.cpp) ---------------------------------------------
// 0xa28da0 (nd-dmenu.cpp): first node below `root` (depth-first, sub_0a32a70 / sub_0a32bd0) whose
// m_name equals `name` (strcmp), else NULL [V].
Unk_DMenuNode* sub_0a28da0(Unk_DMenuNode* root, const char* name);
// Menu root searched by name (bss 0x172e1a0; lea + load) [V 0x6f7a82, 0x6f8445].  Owner UNRESOLVED.
extern Unk_DMenuNode* g_172e1a0;

// ---- devmenu manager g_1568970 (appended by opus-night for tu_0029.cpp) ------------------------
// t1ps4/game/devmenu.cpp (TU 74): empty in this build; the two game hooks of g_1568970.
void sub_006ec40();
// nd-dmenu.cpp (TU 1158, not reconstructed): base class of g_1568970, vtable 0x14ec2d8.  The
// constructor sets +0x08 to 0x01010101, +0x10 to 10 and clears +0x0c..+0x37 [V 0xa305e0].
class Unk_14ec2d8
{
public:
    Unk_14ec2d8();                        // 0xa305e0
    virtual ~Unk_14ec2d8() {}             // slots 0, 1 (empty in the derived class)
    virtual void* vf_10(int32_t index);   // +0x10 0xa31750 [I] one of +0x28 / +0x30 by index
    virtual void  vf_18();                // +0x18
    virtual void  vf_20();                // +0x20
    uint8_t m_08[0x30];                   // +0x08 [V ctor]
};

#endif // UNK_DMENU_H
