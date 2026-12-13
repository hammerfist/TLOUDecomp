// Reconstruction of TU 672 (0x69f660..0x69f83b, 2 functions) by opus-night.
// No source-path string; it sits between t1ps4/src/game/weapon/multi-projectile-bullet-instant.cpp
// (TU 671) and projectile-rendering.cpp (TU 673), so it is a game/weapon TU of unknown name.
//
// sub_069f740 looks up the base damage of a weapon for a hit part in the DC damage settings
// ("Dmg settings ..." messages): the net or single-player table, then the weapon's map, then the
// part's value or the default part 0xf19e22dc.  sub_069f660 formats one of those messages and
// prints it on message channel 6.
//
// Original behaviour kept: the formatted text is passed to sub_0c84a70 as its format string; the
// 1000 chosen for the two special weapons is overwritten before the table lookup, so it is only
// returned for part 0xff2e7d2f.  The "%s" arguments are an empty string (0x110609e: the id's name
// was compiled out).
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/game-ai.h"       // g_15dee08, sub_0649970
#include "unk/game-weapon.h"   // sub_069f740
#include "unk/render.h"        // MsgSetThreadChannel
#include "unk/script.h"        // LookupPointerOrDefault, sub_0bc4820, Unk_DcMap
#include "unk/startup.h"       // sub_0c84a70

// @func 0x0069f660
static void sub_069f660(const char* fmt, ...)
{
    char buf[0x400];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    MsgSetThreadChannel(6);
    sub_0c84a70(buf);
}

// @func 0x0069f740
U32 sub_069f740(U32 weaponId, U32 part)
{
    U32 damage = 0;
    if (weaponId == 0)
        return damage;
    if (sub_0649970() != 3 && (weaponId == 0x6c1ec28e || weaponId == 0x8229e42a))
    {
        damage = 1000;
        if (part == 0xff2e7d2f)
            return damage;
    }
    const Unk_DcMap* pTable =
        (const Unk_DcMap*)LookupPointerOrDefault(g_15dee08[0x32] ? 0xa979d60 : 0x6fa65550, NULL);
    damage = 0;
    if (pTable == NULL)
    {
        sub_069f660("Dmg settings not found!\n");
        return damage;
    }
    const Unk_DcMap* pWeapon = (const Unk_DcMap*)sub_0bc4820(pTable, weaponId);
    if (pWeapon == NULL)
    {
        sub_069f660("Dmg settings for %s not found\n", "");
        return 0;
    }
    const U32* pValue;
    if (part == 0 || (pValue = (const U32*)sub_0bc4820(pWeapon, part)) == NULL)
    {
        pValue = (const U32*)sub_0bc4820(pWeapon, 0xf19e22dc);
        if (pValue == NULL)
        {
            sub_069f660("Dmg settings %s missing for %s - no default\n", "", "");
            return 0;
        }
    }
    return *pValue;
}
