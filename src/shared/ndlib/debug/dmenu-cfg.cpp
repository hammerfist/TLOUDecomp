// dmenu-cfg.cpp
//
// TU 1157 (0xa26f60..0xa285c9, 24 functions).  Reconstruction by o55-ndmisc-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/dmenu-cfg.cpp
//
// Debug-menu configuration files: menu values ("name = value") and keyboard shortcuts
// ("name = "Ctrl-Alt-x"") are read with the config parser (text/parser.cpp) and matched to menu
// items by path; entries that match no item are kept in the root (Unk_DMenuRoot) so that a save
// writes them back.  Two script natives, config-load-user and config-reset, clear every shortcut
// of the two dev menus.  Item values travel through vf_18 messages 6 (load) and 7 (save).
//
// Names with image evidence: ReadShortcutFile, ToString (assert function strings); the script
// natives' names (registration records); everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT, RECON_ASSERT_FAIL
#include "unk/dmenu.h"           // Unk_DMenuRoot, Unk_DMenuNode, Unk_DMenuIter, Unk_DMenuShortcut
#include "unk/text.h"            // Unk_Parser, Unk_ParserNode, Unk_ParserStream
#include "unk/ndlib-io.h"        // Unk_FileSystem (g_1524a70.field_28)
#include "unk/startup.h"         // g_1524a70, PushAllocator, PopAllocator, sub_0c84610
#include "unk/msg.h"             // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/gamelib-script.h"  // ScriptArgIterator, Unk_ScriptValue, RECON_REGISTER_NATIVE, g_1520710

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/dmenu-cfg.cpp";

// @func 0x00a26f60 sym=_ZL11sub_0a26f60PcmPKcz
// @func 0x00a27020 sym=_ZL11sub_0a27020PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a26f60, sub_0a27020)

// Game configuration object (g_1524a70.field_00, unk/level.h's Unk_GameIface).  Only the members
// this file reads; offsets [V].  INFERRED roles.
static inline uint8_t* Unk_GameCfg() { return (uint8_t*)g_1524a70.field_00; }
static inline bool Unk_CfgFilesEnabled(const uint8_t* g) { return g[0x2e3c] != 0; }   // +0x2e3c
static inline bool Unk_CfgReadOnly(const uint8_t* g) { return g[0x331d] != 0; }      // +0x331d
static inline char* Unk_CfgUserOverride(uint8_t* g) { return (char*)g + 0x32dd; }    // +0x32dd char[0x40]

// Parser stream over a memory buffer (vtable 0x14eb940, 5 slots, emitted here).
class Unk_MemoryParserStream : public Unk_ParserStream
{
public:
    Unk_MemoryParserStream(char* buf, int size, const char* name) : m_pCur(buf), m_size(size)
    {
        strncpy(m_name, name, sizeof(m_name));
        m_name[sizeof(m_name) - 1] = '\0';
    }
    virtual void vf_00();              // +0x00 0xa27da0: empty (destructor slot) [I]
    virtual void vf_08();              // +0x08 0xa282e0: operator delete (deleting destructor slot) [I]
    virtual char Get();                // +0x10 0xa282f0
    virtual bool Eof();                // +0x18 0xa28320
    virtual const char* GetName();     // +0x20 0xa28330 [I]

    char*   m_pCur;        // +0x08 [V]
    int32_t m_size;        // +0x10 [V] bytes left
    char    m_name[0x100]; // +0x14 [V]
};

static bool sub_0a27cd0(Unk_ParserNode* pNode, void* ctx);

// @func 0x00a27140
// Keeps a copy of a settings entry that matched no menu item (at most 32).
void sub_0a27140(Unk_DMenuRoot* pRoot, const Unk_ParserNode* pNode)
{
    if (pRoot->m_numOtherSettings < 32)
    {
        Unk_ParserNode* pCopy = new Unk_ParserNode(pNode->m_name, sub_0be7ba0(pNode));
        pRoot->m_otherSettings[pRoot->m_numOtherSettings++] = pCopy;
    }
}

// @func 0x00a271b0
// Same for a shortcut entry.
void sub_0a271b0(Unk_DMenuRoot* pRoot, const Unk_ParserNode* pNode)
{
    if (pRoot->m_numOtherShortcuts < 32)
    {
        Unk_ParserNode* pCopy = new Unk_ParserNode(pNode->m_name, sub_0be7ba0(pNode));
        pRoot->m_otherShortcuts[pRoot->m_numOtherShortcuts++] = pCopy;
    }
}

// @func 0x00a27220
// Deletes the kept entries.
void sub_0a27220(Unk_DMenuRoot* pRoot)
{
    for (int i = 0; i < pRoot->m_numOtherSettings; i++)
        delete pRoot->m_otherSettings[i];
    pRoot->m_numOtherSettings = 0;
    for (int i = 0; i < pRoot->m_numOtherShortcuts; i++)
        delete pRoot->m_otherShortcuts[i];
    pRoot->m_numOtherShortcuts = 0;
}

// @func 0x00a27890
// sub_0be7e30 callback for a settings file: hands the entry to the item of that path
// (message 6), or keeps it.  Its only user is the left-out loader 0xa276d0, so it is external here
// (INFERRED: a static would not be emitted).
bool sub_0a27890(Unk_ParserNode* pNode, void* ctx)
{
    Unk_DMenuRoot* pRoot = (Unk_DMenuRoot*)ctx;
    Unk_DMenuNode* pItem = sub_0a28e10(pRoot, pNode->m_name);
    if (pItem)
    {
        g_172e3b8 = pNode;
        pItem->m_cfgFlags |= 6;
        pItem->vf_18(6);
        g_172e3b8 = NULL;
    }
    else
    {
        sub_0a27140(pRoot, pNode);
    }
    return true;
}

// @func 0x00a27930
// Writes every saved item value (message 7) and the kept entries to `path`.  Returns 0, or
// 0xcf10001 when saving is disabled / a user override is set, 0xcf10000 when the file does not
// open.
int sub_0a27930(Unk_DMenuRoot* pRoot, const char* path)
{
    uint8_t* g = Unk_GameCfg();
    if (!Unk_CfgFilesEnabled(g))
        return 0;
    if (Unk_CfgReadOnly(g))
        return 0xcf10001;
    if (Unk_CfgUserOverride(g)[0])
        return 0xcf10001;

    FILE* f = fopen(path, "w");
    if (!f)
        return 0xcf10000;
    fprintf(f, "# This file was generated from the game menu option \"Dev Menu|Save Settings\"\n\n");

    Unk_DMenuIter it;
    sub_0a32a70(&it, pRoot);
    for (Unk_DMenuNode* pItem = sub_0a32bd0(&it); pItem; pItem = sub_0a32bd0(&it))
    {
        // Q14: Compare the masked configuration bits as one byte.
        if (static_cast<uint8_t>(pItem->m_cfgFlags & 0xc) == 4)
        {
            g_172e1b0.m_text[0] = '\0';
            g_172e1b0.m_pItem = pItem;
            pItem->vf_18(7);
            if (g_172e1b0.m_text[0])
            {
                fprintf(f, "%s", g_172e1b0.m_text);
                pItem->m_cfgFlags |= 2;
            }
        }
        else if (pItem->m_cfgFlags & 2)
        {
            pItem->m_cfgFlags &= ~2;
        }
    }

    for (int i = 0; i < pRoot->m_numOtherSettings; i++)
    {
        Unk_ParserNode* pNode = pRoot->m_otherSettings[i];
        fprintf(f, "\"%s\" = %s\n", pNode->m_name, sub_0be7ba0(pNode));
    }
    fclose(f);
    return 0;
}

// INFERRED: Memory::IsDebugMemoryAvailable() [N assert text] is a constant false in this build,
// so the assert below always fires (no test before the handler call at 0xa27b1e).
static inline bool Memory_IsDebugMemoryAvailable() { return false; }

// @func 0x00a27ab0
// Reads "/host/Z:/<user dir>/<dir>/<fileName>" and applies its shortcuts (sub_0a27cd0).  Returns
// 0, or 0xcf10000 when the file does not open.  A parse error prints a message once.
int ReadShortcutFile(Unk_DMenuRoot* pRoot, const char* fileName)
{
    uint8_t* g = Unk_GameCfg();
    if (!Unk_CfgFilesEnabled(g))
        return 0;

    char path[0x400];
    const char* user = Unk_CfgUserOverride(g)[0] ? Unk_CfgUserOverride(g) : *(char**)(g + 0x2f58);
    sprintf(path, "%s/%s/%s/%s", "/host/Z:", user, *(char**)(g + 0x110), fileName);

    RECON_ASSERT(Memory_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()", s_file,
                 "ReadShortcutFile", 0x1fc);
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    PushAllocator(&ctx, "", 0, "");

    int result;
    int32_t fh;
    g_1524a70.field_28->sub_0a489b0(path, &fh, 0, 0);
    if (fh == 0)
    {
        result = 0xcf10000;
    }
    else
    {
        Unk_FileStat stat;
        g_1524a70.field_28->sub_0a48b00(fh, &stat);
        int64_t size = stat.field_00;
        char* buf = new char[size];
        g_1524a70.field_28->sub_0a48c00(fh, buf, size, NULL, 0, 0);
        g_1524a70.field_28->sub_0a48ab0(fh);

        Unk_MemoryParserStream stream(buf, (int)stat.field_00, "Memory Source");
        Unk_Parser parser;
        sub_0be6210(&parser);
        if (sub_0be70a0(&parser, &stream, true) > 0)
        {
            if (!g_172e0d4)
            {
                sub_0c84610(3);
                sub_0c84640("*** Failed to read your shortcut key file -- ask a programmer to check it out ***\n");
            }
            g_172e0d4 = true;
        }
        else
        {
            sub_0be7e30(&parser, sub_0a27cd0, pRoot);
        }
        delete[] buf;
        sub_0be6230(&parser);
        result = 0;
    }
    PopAllocator();
    return result;
}

// @func 0x00a27cd0
// sub_0be7e30 callback for the shortcut file: sets the shortcut of the item of that path, or
// keeps the entry.
static bool sub_0a27cd0(Unk_ParserNode* pNode, void* ctx)
{
    Unk_DMenuRoot* pRoot = (Unk_DMenuRoot*)ctx;
    Unk_DMenuNode* pItem = sub_0a28e10(pRoot, pNode->m_name);
    if (pItem)
    {
        Unk_DMenuShortcut shortcut = sub_0a28340(sub_0be7ba0(pNode));
        pItem->m_shortcutKey = (char)shortcut.key;
        pItem->m_cfgFlags = (pItem->m_cfgFlags & 0x9f) | (shortcut.alt << 5) | (shortcut.ctrl << 6);
    }
    else
    {
        sub_0a271b0(pRoot, pNode);
    }
    return true;
}

// @func 0x00a27da0
void Unk_MemoryParserStream::vf_00()
{
}

// @func 0x00a27db0
// Writes the shortcut of every item that has one, then the kept shortcut entries, to `path`.
// Nothing is written after the shortcut file failed to parse.  Returns as sub_0a27930.
int sub_0a27db0(Unk_DMenuRoot* pRoot, const char* path)
{
    uint8_t* g = Unk_GameCfg();
    if (!Unk_CfgFilesEnabled(g))
        return 0;
    if (g_172e0d4)
        return 0;
    if (Unk_CfgReadOnly(g))
        return 0xcf10001;
    if (Unk_CfgUserOverride(g)[0])
        return 0xcf10001;

    FILE* f = fopen(path, "w");
    if (!f)
        return 0xcf10000;
    fprintf(f, "# This file was generated from the game menu option \"Dev Menu|Save Settings\"\n\n");

    Unk_DMenuIter it;
    sub_0a32a70(&it, pRoot);
    for (Unk_DMenuNode* pItem = sub_0a32bd0(&it); pItem; pItem = sub_0a32bd0(&it))
    {
        if (pItem->m_shortcutKey)
        {
            Unk_DMenuShortcut shortcut;
            shortcut.key = pItem->m_shortcutKey;
            shortcut.alt = (pItem->m_cfgFlags >> 5) & 1;
            shortcut.ctrl = (pItem->m_cfgFlags >> 6) & 1;
            shortcut.field_08 = 0;
            fprintf(f, "\"%s\" = %s\n", GetFullPath(pItem), ToString(shortcut));
        }
    }

    for (int i = 0; i < pRoot->m_numOtherShortcuts; i++)
    {
        Unk_ParserNode* pNode = pRoot->m_otherShortcuts[i];
        fprintf(f, "\"%s\" = \"%s\"\n", pNode->m_name, sub_0be7ba0(pNode));
    }
    fclose(f);
    return 0;
}

// @func 0x00a27f40
// Quoted shortcut text, e.g. "Ctrl-Alt-x"; keys outside '!'..'~' and the characters '"' and
// '\\' are written as ASCII-<code>.  Returns a static buffer.
const char* ToString(const Unk_DMenuShortcut& shortcut)
{
    static char buf[128];
    char* s = buf;
    s += snprintf(s, sizeof(buf), "\"");
    if (shortcut.ctrl)
        s += snprintf(s, buf + sizeof(buf) - s, "Ctrl-");
    if (shortcut.alt)
        s += snprintf(s, buf + sizeof(buf) - s, "Alt-");
    int key = shortcut.key;
    if ((unsigned)(key - 0x21) > 0x5d || key == '"' || key == '\\')
        s += snprintf(s, buf + sizeof(buf) - s, "ASCII-%u", key);
    else
        s += snprintf(s, buf + sizeof(buf) - s, "%c", (char)key);
    s += snprintf(s, buf + sizeof(buf) - s, "\"");
    RECON_ASSERT(buf + sizeof(buf) - s >= 0, "buf + sizeof(buf) - s >= 0", s_file, "ToString", 0x48);
    return buf;
}

// @func 0x00a28090
// Clears the shortcut of every node below pMenu.
void sub_0a28090(Unk_DMenuNode* pMenu)
{
    Unk_DMenuIter it;
    sub_0a32a70(&it, pMenu);
    for (Unk_DMenuNode* pItem = sub_0a32bd0(&it); pItem; pItem = sub_0a32bd0(&it))
    {
        pItem->m_shortcutKey = 0;
        pItem->m_cfgFlags &= 0x9f;
    }
}

// @func 0x00a280e0
// Empty in this build, no callers.  UNRESOLVED: parameters unknown.
void sub_0a280e0()
{
}

// @func 0x00a280f0
// $script::config-load-user (user-name): selects the user whose config directory is used (the
// real user clears the override), then clears all shortcuts of the two dev menus.
static Unk_ScriptValue sub_0a280f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    const char* user = (const char*)args.sub_0811b90(g_1520710, g_1520714);
    if (user)
    {
        if (strcmp(g_1b76710, user) == 0)
            Unk_CfgUserOverride(Unk_GameCfg())[0] = '\0';
        else
            strncpy(Unk_CfgUserOverride(Unk_GameCfg()), user, 0x3f);
    }
    if (Unk_GetDMenuHost()->field_28)
        sub_0a28090(Unk_GetDMenuHost()->field_28);
    if (Unk_GetDMenuHost()->field_30)
        sub_0a28090(Unk_GetDMenuHost()->field_30);
    sub_006ec30();
    return Unk_SV(0);
}

// @func 0x00a28220
// $script::config-reset: back to the real user's config directory, all shortcuts cleared.
static Unk_ScriptValue sub_0a28220(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_CfgUserOverride(Unk_GameCfg())[0] = '\0';
    if (Unk_GetDMenuHost()->field_28)
        sub_0a28090(Unk_GetDMenuHost()->field_28);
    if (Unk_GetDMenuHost()->field_30)
        sub_0a28090(Unk_GetDMenuHost()->field_30);
    sub_006ec30();
    return Unk_SV(0);
}

// @func 0x00a282e0
void Unk_MemoryParserStream::vf_08()
{
    operator delete(this);
}

// @func 0x00a282f0
char Unk_MemoryParserStream::Get()
{
    if (m_size > 0)
    {
        m_size--;
        return *m_pCur++;
    }
    return 0;
}

// @func 0x00a28320
bool Unk_MemoryParserStream::Eof()
{
    return m_size <= 0;
}

// @func 0x00a28330
const char* Unk_MemoryParserStream::GetName()
{
    return m_name;
}

// @func 0x00a28340
// Parses a shortcut: two or three decimal digits encode key | ctrl << 8 | alt << 9; otherwise
// "Ctrl-" / "Alt-" prefixes (any case, blanks skipped) and a printable character, or
// "ASCII-<number>".
Unk_DMenuShortcut sub_0a28340(const char* text)
{
    Unk_DMenuShortcut shortcut = Unk_DMenuShortcut();
    if (text == NULL || text[0] == '\0')
        return shortcut;

    int len = 0;
    while (sub_0be6a50(text[len]))
    {
        len++;
        if (text[len] == '\0')
        {
            if (len == 2 || len == 3)
            {
                int64_t value = 0;
                sub_0be78e0(text, &value);
                shortcut.key = (uint8_t)value;
                shortcut.alt = (value >> 9) & 1;
                shortcut.ctrl = (value >> 8) & 1;
                return shortcut;
            }
            break;
        }
    }

    const char* s = text;
    while (*s)
    {
        if (sub_0be6a30(*s))
        {
            s++;
        }
        else if (strncasecmp(s, "Ctrl-", 5) == 0)
        {
            shortcut.ctrl = true;
            s += 5;
        }
        else if (strncasecmp(s, "Alt-", 4) == 0)
        {
            shortcut.alt = true;
            s += 4;
        }
        else if (strncasecmp(s, "ASCII-", 6) == 0)
        {
            s += 6;
            int64_t value = 0;
            sub_0be78e0(s, &value);
            shortcut.key = (uint8_t)value;
            return shortcut;
        }
        else
        {
            if (*s >= 0x21 && *s != 0x7f)
                shortcut.key = *s;
            s++;
        }
    }
    return shortcut;
}

// ---- static initialiser (0xa28530): the two script natives ----
Unk_ScriptNativeRecord g_172e0d8;
Unk_ScriptNativeRecord g_172e0f0;

// Data of this object used by other files (unk/dmenu.h).
Unk_172e1b0     g_172e1b0;
Unk_ParserNode* g_172e3b8;
bool            g_172e0d4;

// @func 0x00a28530 sym=_GLOBAL__sub_I_dmenu_cfg.cpp
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_172e0d8, "config-load-user", sub_0a280f0);
    RECON_REGISTER_NATIVE(g_172e0f0, "config-reset", sub_0a28220);
}
static struct Unk_Init1157 { Unk_Init1157() { RegisterNatives(); } } s_init1157;

#include "unk/dmenu-cfg-stream.h"

// @func 0x00a272f0
int sub_0a272f0(Unk_DMenuRoot* root,const char* fileName) {
    auto game=Unk_GameCfg();
    if (!Unk_CfgFilesEnabled(game)) return 0;
    char path[1024];
    sprintf(path,"%s/%s",(char*)game+0xd18,fileName);
    Unk_AllocContext ctx;
    ctx.field_00=8;
    PushAllocator(&ctx,"",0,"");
    char* memory=new char[0x7800];
    {
        AllocatorHeap heap(nullptr);
        heap.sub_0c7ec20(memory,0x7800);
        PushAllocator((Unk_Allocator*)&heap,"",0,"");
        {
            Unk_OvlDbgFileStream stream(path);
            Unk_Parser parser;
            sub_0be6210(&parser);
            if (sub_0be70a0(&parser,(Unk_ParserStream*)&stream,true)>0) {
                sub_000ddb0();
            } else if (auto users=sub_0be7db0(&parser,"MenuUsers",nullptr)) {
                const char* group=nullptr;
                for (int i=0;!group && i<sub_0be7e20(users);++i) {
                    auto entry=sub_0be5f90(users,i);
                    auto name=sub_0be5f90(entry,0);
                    auto list=sub_0be5f90(entry,1);
                    for (int j=0;j<sub_0be7e20(list);++j) {
                        if (!strcasecmp(sub_0be7ba0(sub_0be5f90(list,j)),g_1b76710)) {
                            group=sub_0be7ba0(name);
                            break;
                        }
                    }
                }
                if (group) {
                    if (auto settings=sub_0be7db0(&parser,group,nullptr)) {
                        for (int i=0;i<sub_0be7e20(settings);++i) {
                            auto node=sub_0be5f90(settings,i);
                            if (auto item=sub_0a28e10(root,node->m_name)) {
                                g_172e3b8=node;
                                item->vf_18(6);
                                g_172e3b8=nullptr;
                            }
                        }
                    }
                }
            }
            sub_0be6230(&parser);
        }
        PopAllocator();
    }
    delete[] memory;
    PopAllocator();
    return 0;
}

// @func 0x00a276d0
int sub_0a276d0(Unk_DMenuRoot* root,const char* fileName) {
    auto game=Unk_GameCfg();
    if (!Unk_CfgFilesEnabled(game)) return 0;
    char path[1024];
    const char* user=Unk_CfgUserOverride(game);
    if (!*user) user=*(char**)(game+0x2f58);
    sprintf(path,"%s/%s/%s/%s","/host/Z:",user,*(char**)(game+0x110),fileName);
    Unk_OvlDbgFileStream stream(path);
    Unk_Parser parser;
    sub_0be6210(&parser);
    if (sub_0be70a0(&parser,(Unk_ParserStream*)&stream,true)<=0)
        sub_0be7e30(&parser,sub_0a27890,root);
    sub_0be6230(&parser);
    return 0;
}
