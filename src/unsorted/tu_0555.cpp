// TU 555. Script bindings identified by registration at 0x56af60.
// [V] TU-local class Unk_04d4e60 is at player+0x18a0.
#include "unk/player-script-funcs.h"
extern uint8_t g_15dee08[];
void sub_04d4fc0(void*) __asm__("_ZN11Unk_04d4e606EnableEv");
void sub_04d58e0(void*) __asm__("_ZN11Unk_04d4e607DisableEv");
bool sub_04d50d0(void*) __asm__("_ZNK11Unk_04d4e609IsEnabledEv");
void sub_04d5900(void*,StringId32) __asm__("_ZN11Unk_04d4e6014ChangeSettingsEj");

static bool singlePlayer(ScriptArgIterator& args)
{
    if (!g_15dee08[0x32]) return true;
    args.sub_08118f0("%s: doesn't work in multiplayer\n",args.sub_0811900());
    return false;
}

// @func 0x0056ace0
Unk_ScriptValue sub_056ace0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    if (singlePlayer(args)) {
        if (auto player = sub_0042ee0(&args,0,g_1520714))
            sub_04d4fc0((U8*)player+0x18a0);
    }
    return Unk_SV(0);
}

// @func 0x0056ad70
Unk_ScriptValue sub_056ad70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    if (singlePlayer(args)) {
        if (auto player = sub_0042ee0(&args,0,g_1520714))
            sub_04d58e0((U8*)player+0x18a0);
    }
    return Unk_SV(0);
}

// @func 0x0056ae00
Unk_ScriptValue sub_056ae00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    if (singlePlayer(args)) {
        if (auto player = sub_0042ee0(&args,0,g_1520714))
            return Unk_SV(sub_04d50d0((U8*)player+0x18a0));
    }
    return Unk_SV(0);
}

// @func 0x0056aea0
Unk_ScriptValue sub_056aea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    if (singlePlayer(args)) {
        auto settings = args.NextStringId(g_1520710,g_1520714);
        if (auto player = sub_0042ee0(&args,0,g_1520714))
            sub_04d5900((U8*)player+0x18a0,settings);
    }
    return Unk_SV(0);
}

uint32_t g_15f76a0;
Unk_ScriptNativeRecord g_15f76a8[4];

// @func 0x0056af60
void sub_056af60()
{
    g_15f76a0 = 0;
    RECON_REGISTER_NATIVE(g_15f76a8[0], "grenade-director-enable", sub_056ace0);
    RECON_REGISTER_NATIVE(g_15f76a8[1], "grenade-director-disable", sub_056ad70);
    RECON_REGISTER_NATIVE(g_15f76a8[2], "grenade-director-is-enabled?", sub_056ae00);
    RECON_REGISTER_NATIVE(g_15f76a8[3], "grenade-director-change-settings", sub_056aea0);
}
