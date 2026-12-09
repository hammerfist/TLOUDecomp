// script-manager-menu.cpp
//
// TU 843, 5 functions, 0x00813240 .. 0x00813553.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/script-manager-menu.cpp
//
// Debug menu of the loaded script modules (ScriptModule ring of
// g_scriptManagerData, unk/script.h): one submenu per module with its load time,
// memory use, symbol count and a "Dump symbols to TTY" item.  In this build the
// dump callback is an empty stub and nothing references the menu builder
// (sub_0813240) or the callback sub_0813510: only UpdateScriptMenu has a
// caller.  Name evidence: UpdateScriptMenu [N] (assert function string),
// pRootMenu [N] (assert expression).  Menu functions: unk/level.h /
// ss-menu.cpp declarations (TU 1158 region, roles [I]).
#include <stdio.h>

#include "unk/gamelib-script.h"

void* operator new(size_t size);

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/script/script-manager-menu.cpp";

// Not declared in unk/level.h (same declarations as ss-menu.cpp / roles [I]).
void sub_0a29040(Unk_DMenuItem* it, const char* text, U64 a);   // text item (0x90 bytes)
void sub_0a2dcc0(Unk_DMenu* m, Unk_DMenuItem* it);              // append item

// Loaded-module ring: sentinel at g_scriptManagerData.m_moduleRing (+0xe0); the
// walk follows the link at +0x08 (ScriptModule::m_prev).  [V]
static inline ScriptModule* Unk_ModuleRingEnd()
{
    return (ScriptModule*)g_scriptManagerData.m_moduleRing;
}

// @func 0x00813480
// "Dump symbols to TTY": compiled-out body.
static bool sub_0813480(Unk_DMenuItem*, I32)
{
    return false;
}

// @func 0x00813240
// Rebuild pMenu: one "<name>..." submenu per loaded module.
void sub_0813240(Unk_DMenu* pMenu)
{
    char buf[0x80];
    Unk_AllocContext ctx;
    ctx.field_00 = 0xa;   // INFERRED: debug allocator context
    PushAllocator(&ctx, "", 0, "");
    sub_0a2da80(pMenu);
    for (ScriptModule* m = Unk_ModuleRingEnd()->m_prev; m != Unk_ModuleRingEnd(); m = m->m_prev) {
        Unk_DMenu* pSub = (Unk_DMenu*)operator new(0xb0);
        sub_0a2d900(pSub, m->m_name, 0, 0);

        snprintf(buf, sizeof(buf), "// Last read @ %4.1fs", (double)((float)(I32)m->m_loadFrame / 300.0f));
        Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29040(it, buf, 0);
        sub_0a2dcc0(pSub, it);

        U32 kb = ((U32)m->m_allocSize + 0x3ff) >> 10;
        Unk_AllocContext modCtx;
        modCtx.field_00 = m->m_allocCtx;
        snprintf(buf, sizeof(buf), "// Uses %ukb from context '%s'", kb, sub_0c80b50(&modCtx));
        it = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29040(it, buf, 0);
        sub_0a2dcc0(pSub, it);

        snprintf(buf, sizeof(buf), "// %u symbol(s) imported", m->m_numEntries);
        it = (Unk_DMenuItem*)operator new(0x90);
        sub_0a29040(it, buf, 0);
        sub_0a2dcc0(pSub, it);

        it = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2c830(it, "Dump symbols to TTY", sub_0813480, (U64)m, 0);
        sub_0a2dcc0(pSub, it);

        snprintf(buf, sizeof(buf), "%s...", m->m_name);
        it = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a2cdc0(it, buf, pSub, NULL, 0);
        sub_0a2db80(pMenu, it);
    }
    PopAllocator();
}

// @func 0x00813490
// The root debug menu is g_1524a70.field_20->+0x30 ->+0x90; its virtual slot
// +0x30 is called with "Bin Files" (role UNRESOLVED: find/refresh submenu [I]).
void UpdateScriptMenu()
{
    U8* p = *(U8**)((U8*)g_1524a70.field_20 + 0x30);
    if (!p)
        return;
    void* pRootMenu = *(void**)(p + 0x90);
    RECON_ASSERT(pRootMenu, "pRootMenu", s_file, "UpdateScriptMenu", 0x62);
    typedef void (*Unk_MenuVf30)(void* self, const char* name);
    Unk_MenuVf30 fn = (*(Unk_MenuVf30**)pRootMenu)[6];
    fn(pRootMenu, "Bin Files");
}

// @func 0x00813510
// Menu callback: on message 4 (execute [I]) walks the module ring without doing
// anything (body compiled out) and returns true.
bool sub_0813510(Unk_DMenuItem*, I32 msg)
{
    if (msg != 4)
        return false;
    for (volatile ScriptModule* m = Unk_ModuleRingEnd()->m_prev; m != Unk_ModuleRingEnd(); m = m->m_prev) {
    }
    return true;
}

// @func 0x00813550
// Empty stub (no reference).  UNRESOLVED: signature.
bool sub_0813550()
{
    return false;
}
