// render-settings-menu.cpp
//
// TU 1376 (0xbc9490..0xbc9d41, 8 functions).  Reconstruction by o55-ndmisc-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/render-settings-menu.cpp
//
// Remote access to the debug menu "Rendering|Render Settings|Target Render Settings": two
// console commands, "update-render-setting" (sets a float item addressed by a path below that
// menu) and "get-render-settings" (serialises the menu as JSON text and hands it to the tools
// connection, which is compiled out in this build), plus three enum tables built at start-up.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/dmenu.h"      // Unk_DMenuNode, Unk_DMenuIter, sub_0a28e10, Unk_GetDMenuHost
#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/ndlib-io.h"   // g_1754370, sub_09ada40, Unk_CmdHandler

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/settings/render-settings-menu.cpp";

int SerializeSubMenu(Unk_DMenuNode* pMenu, char* buf, int bufSize);


// @func 0x00bc9490 sym=_ZL11sub_0bc9490PcmPKcz
// @func 0x00bc9550 sym=_ZL11sub_0bc9550PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bc9490, sub_0bc9550)

// @func 0x00bc9670
// "update-render-setting <item path ...> <value>": the arguments between the command name and
// the value extend the menu path; the float value is stored in the item and its variable.
static void cmdUpdateRenderSettingCallback(int argc, const char** argv)
{
    if (argc < 3)
        return;

    char path[1024];
    strcpy(path, "Rendering|Render Settings|Target Render Settings");
    int valueArg = argc - 1;
    int len = strlen(path);
    for (int i = 1; i < valueArg; i++)
        len += sprintf(path + len, "|%s", argv[i]);

    Unk_DMenuNode* pRootMenu = Unk_GetDMenuHost()->field_30->field_90;
    RECON_ASSERT(pRootMenu, "pRootMenu", s_file, "cmdUpdateRenderSettingCallback", 0x2f);

    Unk_DMenuFloatItem* pItem = (Unk_DMenuFloatItem*)sub_0a28e10(pRootMenu, path);
    if (pItem)
    {
        float value = 0.0f;
        sscanf(argv[valueArg], "%f", &value);
        pItem->m_value = value;
        *(float*)pItem->m_pValue = value;
    }
}

// @func 0x00bc97c0
// "get-render-settings": serialises the render-settings menu into a temporary 512000-byte
// buffer and passes the text to the (empty) tools connection.
static void cmdGetRenderSettingsCallback(int argc, const char** argv)
{
    char path[1024];
    strcpy(path, "Rendering|Render Settings|Target Render Settings");

    Unk_DMenuNode* pRootMenu = Unk_GetDMenuHost()->field_30->field_90;
    RECON_ASSERT(pRootMenu, "pRootMenu", s_file, "cmdGetRenderSettingsCallback", 0xaf);

    Unk_DMenuNode* pMenu = sub_0a28e10(pRootMenu, path);

    ScopedTempAllocator tempAlloc("", 0, "");
    const int kBufSize = 512000;
    char* buf = new char[kBufSize];
    strcpy(buf, "{ \"msgType\" : \"render-settings\", \"data\" : \n[\n");
    int len = strlen(buf);
    len += SerializeSubMenu(pMenu, buf + len, kBufSize);
    strcpy(buf + len, "\n]\n}");

    g_1754370.sub_0a4b350(buf, NULL);
}

// @func 0x00bc98e0
// Empty in this build; dmenu-render.cpp calls it with a menu it is building.
void sub_0bc98e0(Unk_DMenuNode* pMenu)
{
}

// @func 0x00bc98f0
// Empty in this build, no callers.  UNRESOLVED: parameters unknown.
void sub_0bc98f0()
{
}

// @func 0x00bc9900
// Appends one JSON object per entry of pMenu (submenus recursively, then float, integer,
// boolean and function items) separated by ",\n"; returns the number of characters written.
// Entries of kind 0 and 4 are skipped.  At most 1000 submenus are written.
int SerializeSubMenu(Unk_DMenuNode* pMenu, char* buf, int bufSize)
{
    Unk_DMenuIter it;
    sub_0a32a70(&it, pMenu);
    Unk_DMenuNode* pItem = sub_0a32ab0(&it);

    int bufOffset = 0;
    int numMenus = 0;
    bool needComma = false;
    while (pItem && numMenus < 1000)
    {
        if (needComma && (pItem->vf_40() || pItem->vf_58() != 0))
        {
            strcpy(buf + bufOffset, ",\n");
            bufOffset += 2;
            needComma = false;
        }

        RECON_ASSERT(bufSize - bufOffset > 256, "bufSize - bufOffset > 256", s_file,
                     "SerializeSubMenu", 0x61);

        if (pItem->vf_40())
        {
            Unk_DMenuNode* pSubMenu = pItem->vf_28(0);
            if (pSubMenu)
            {
                bufOffset += sprintf(buf + bufOffset,
                                     "{\n \"name\" : \"%s\", \"type\" : \"submenu\", \"items\" : \n[\n",
                                     pSubMenu->m_name);
                bufOffset += SerializeSubMenu(pSubMenu, buf + bufOffset, bufSize - bufOffset);
                strcpy(buf + bufOffset, "\n]\n}");
                bufOffset += 4;
                numMenus++;
                needComma = true;
            }
        }
        else
        {
            switch (pItem->vf_58())
            {
            case 1:
                bufOffset += sprintf(buf + bufOffset,
                                     "{ \"name\" : \"%s\", \"type\" : \"float\", \"value\" : \"%.3f\" }",
                                     pItem->m_name, *(float*)pItem->m_pValue);
                needComma = true;
                break;
            case 2:
                bufOffset += sprintf(buf + bufOffset,
                                     "{ \"name\" : \"%s\", \"type\" : \"integer\", \"value\" : \"%d\" }",
                                     pItem->m_name, *(int*)pItem->m_pValue);
                needComma = true;
                break;
            case 3:
                bufOffset += sprintf(buf + bufOffset,
                                     "{ \"name\" : \"%s\", \"type\" : \"boolean\", \"value\" : \"%d\" }",
                                     pItem->m_name, *(bool*)pItem->m_pValue);
                needComma = true;
                break;
            case 5:
                bufOffset += sprintf(buf + bufOffset, "{ \"name\" : \"%s\", \"type\" : \"function\" }",
                                     pItem->m_name);
                needComma = true;
                break;
            }
        }
        pItem = sub_0a32b00(&it);
    }
    return bufOffset;
}

// ---- static initialiser (0xbc9bb0): console commands, then three enum tables ----

// One-byte registrar objects at 0x1a7f7b0 / 0x1a7f7b1.
struct Unk_CmdRegistrar_bc9bb0 {
    Unk_CmdRegistrar_bc9bb0(const char* name, void (*handler)(int, const char**))
    {
        sub_09ada40(this, name, (Unk_CmdHandler)handler, NULL, true);
    }
};

// (name, value) pair; the tables are built by code at start-up, so the type has a constructor.
// Each table ends with a (NULL, 0) entry.  INFERRED: enum names for debug-menu items; no reader
// of the tables is known.
struct Unk_DMenuEnumPair {
    const char* m_name;    // +0x00 [V]
    int32_t     m_value;   // +0x08 [V]
    Unk_DMenuEnumPair(const char* name, int32_t value) : m_name(name), m_value(value) {}
};

// @func 0x00bc9bb0 sym=_GLOBAL__sub_I_render_settings_menu.cpp
static Unk_CmdRegistrar_bc9bb0 g_1a7f7b0("update-render-setting", cmdUpdateRenderSettingCallback);
static Unk_CmdRegistrar_bc9bb0 g_1a7f7b1("get-render-settings", cmdGetRenderSettingsCallback);

static Unk_DMenuEnumPair g_1a7f7c0[] = {
    Unk_DMenuEnumPair("None", 0),
    Unk_DMenuEnumPair("DOF & Blooms", 5),
    Unk_DMenuEnumPair("DOF & Blooms & Tonemap", 6),
    Unk_DMenuEnumPair("DOF", 4),
    Unk_DMenuEnumPair("Blooms", 2),
    Unk_DMenuEnumPair(NULL, 0),
};
static Unk_DMenuEnumPair g_1a7f820[] = {
    Unk_DMenuEnumPair("Manual", 0),
    Unk_DMenuEnumPair("Exponential", 1),
    Unk_DMenuEnumPair("Automatic", 2),
    Unk_DMenuEnumPair("Original", 3),
    Unk_DMenuEnumPair(NULL, 0),
};
static Unk_DMenuEnumPair g_1a7f870[] = {
    Unk_DMenuEnumPair("Linear", 0),
    Unk_DMenuEnumPair("Filmic", 1),
    Unk_DMenuEnumPair(NULL, 0),
};
