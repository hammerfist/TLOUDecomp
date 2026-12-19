// t1ps4/src/game/net/net-script-funcs.cpp (TU 417, 0x3d15c0..0x3d7004, 96 functions).
// Reconstructed by net8. Path and DcNet names from assertions including
// 0x3d1ff3. Native names and order from the initializer at 0x3d5fc0.
#include "unk/net-script.h"

#define NET_SCRIPT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-script-funcs.cpp"

using namespace Unk_NetScript;

U32 g_15cb9f0;
Unk_ScriptNativeRecord g_15cb9f8[90];

// @func 0x003d15c0
bool sub_03d15c0(ScriptArgIterator* args)
{
    if (Unk_NetIsNetGame())
        return true;
    args->sub_08118f0("%s: called outside of multiplayer\n",args->sub_0811900());
    return false;
}

// net-is-host?
// @func 0x003d1610
Unk_ScriptValue sub_03d1610(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(Unk_NetIsNetGame() && sub_03f3780(g_15d5d40));
}

// net-can-earn-money?
// @func 0x003d1640
Unk_ScriptValue sub_03d1640(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(Unk_NetIsNetGame() && sub_03f0420(g_15d5d40));
}

// net-coop-host-script-id
// @func 0x003d1670
Unk_ScriptValue sub_03d1670(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(sub_03fc840(g_15d5d40));
}

// net-coop-team-failed?
// @func 0x003d1690
Unk_ScriptValue sub_03d1690(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15d5d40[0x59d0]);
}

// net-current-net-task
// @func 0x003d16a0
Unk_ScriptValue sub_03d16a0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SVPtr(sub_03f8d00(g_15d5d40));
}

// net-current-net-subtask
// @func 0x003d16b0
Unk_ScriptValue sub_03d16b0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SVPtr(sub_03f2950(g_15d5d40));
}

// net-current-net-map-id
// @func 0x003d16c0
Unk_ScriptValue sub_03d16c0(int, Unk_ScriptValue*, const void*)
{
    const U32* map = sub_03fafe0(g_15d5d40);
    return Unk_SV(map ? *map : 0);
}

// net-current-round
// @func 0x003d16e0
Unk_ScriptValue sub_03d16e0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(field<I32>(g_15d5d40,0x578c));
}

// net-spawn-entity
// @func 0x003d16f0
Unk_ScriptValue sub_03d16f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    U32 result = 0;
    if (Unk_NetIsNetGame() && sub_03f3780(g_15d5d40)) {
        ScriptArgIterator args(argc, argv, self, 1);
        U32 id = args.NextStringId(g_1520710,g_1520714);
        result = id ? sub_03d9a70(id,nullptr) : 0;
    }
    return Unk_SV(result);
}

// net-spawn-entity-at
// @func 0x003d1790
Unk_ScriptValue sub_03d1790(int argc, Unk_ScriptValue* argv, const void* self)
{
    U32 result = 0;
    if (!Unk_NetIsNetGame() || sub_03f3780(g_15d5d40)) {
        ScriptArgIterator args(argc, argv, self, 2);
        U32 id = args.NextStringId(g_1520710,g_1520714);
        auto* frame = (BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
        result = id ? sub_03d9a70(id,frame) : 0;
    }
    return Unk_SV(result);
}

// net-kill-entity
// @func 0x003d1840
Unk_ScriptValue sub_03d1840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.sub_0811a90(0,g_1647b98);
    auto* entity = args.sub_0812670(g_1520710,g_1520714);
    if (entity)
        sub_03d9c90(field<U32>(entity,0xa8));
    else
        sub_03d9c90(id);
    return Unk_SV(0);
}

// net-all-players-dead?
// @func 0x003d18d0
Unk_ScriptValue sub_03d18d0(int, Unk_ScriptValue*, const void*)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x3d18e3].
    struct { I32 value; U32 unk; } count;
    count.value = 0;
    return Unk_SV(sub_03ed9b0(g_15d5d40,&count.value));
}

// get-team-color
// @func 0x003d1900
Unk_ScriptValue sub_03d1900(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    int team = args.sub_08119f0(0,g_1520714);
    auto* me = GetMeNetPlayerTracker(g_15d5d40,0);
    auto colors = GetTeamInfo(g_15d5d40,team,me->field_214,true);
    Unk_AllocContext ctx = {11};
    auto* rgba = (float*)sub_0c81270(16,&ctx,4);
    for (int i=0; i<4; ++i)
        rgba[i] = U8(colors.m_08[1] >> (8*i))*(1.0f/255.0f);
    args.sub_0811990(rgba);
    return Unk_SVPtr(rgba);
}

// set-interrogation-winning-team
// @func 0x003d1a20
Unk_ScriptValue sub_03d1a20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    field<I32>(g_15d5d40,0x20) = args.sub_08119f0(0,g_1520714);
    return Unk_SV(0);
}

// set-revive-settings
// @func 0x003d1a80
Unk_ScriptValue sub_03d1a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 settings = args.NextStringId(g_1520710,g_1520714);
    I32 team = args.sub_08119f0(0,g_1520714);
    field<U32>(g_15d5d40,0x18+4LL*team) = settings;
    return Unk_SV(0);
}

// net-draw-objective-icon
// @func 0x003d1b00
Unk_ScriptValue sub_03d1b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.NextStringId(g_1520710,g_1647b98);
    auto* entity = args.sub_0812490(g_1647b94,g_1520714);
    U32 icon = args.NextStringId(g_1520710,g_1520714);
    float time = args.NextFloat(-1,g_1520714);
    I32 screen = args.sub_08119f0(-1,g_1520714);
    void* color = args.sub_0811b90(g_1647b94,g_1520714);
    void* extra = args.sub_0811b90(g_1647b94,g_1520714);
    if (!entity) {
        args.sub_08118f0("net-draw-objective-icon: couldn't find entity %s\n","");
        return Unk_SV(0);
    }
    Unk_Vec4 pos = sub_0795d20(entity).m_pos;
    for (int i=0; i<(secondHud() ? 2 : 1); ++i) {
        if (screen==-1 || i==(screen!=0))
            sub_06127b0(hud(i),id,icon,&pos,color,extra,time);
    }
    return Unk_SV(1);
}

// net-draw-popup
// @func 0x003d1cf0
Unk_ScriptValue sub_03d1cf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 texture = args.NextStringId(g_1520710,g_1520714);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    float time = args.NextFloat(-1,g_1520714);
    U8 red = args.sub_08119f0(255,g_1520714);
    U8 green = args.sub_08119f0(255,g_1520714);
    U8 blue = args.sub_08119f0(255,g_1520714);
    U8 alpha = args.sub_08119f0(200,g_1520714);
    I32 mode = args.sub_08119f0(0,g_1520714);
    I32 priority = args.sub_08119f0(0,g_1520714);
    I32 screen = args.sub_08119f0(-1,g_1520714);
    U32 color = ((U32)alpha<<24) | (red<<16) | (green<<8) | blue;
    for (int i=0; i<(secondHud() ? 2 : 1); ++i) {
        if (screen!=-1 && i!=(screen!=0))
            continue;
        auto tex = sub_0af54e0(texture,1);
        Unk_HudPrioRec rec;
        rec.m_key = key;
        __builtin_memcpy(rec.m_08,&tex.m_table,8);
        rec.m_10 = tex.m_index;
        rec.m_18 = color;
        rec.m_1c = time;
        rec.m_prio = priority;
        rec.pad_22[0] = mode>=0;
        rec.pad_22[1] = 0;
        sub_06106a0(hud(i),&rec);
    }
    return Unk_SV(0);
}

// net-player-coop-id
// @func 0x003d1f00
Unk_ScriptValue sub_03d1f00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 0);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    if (auto* t = GetMeNetPlayerTracker(g_15d5d40,0)) {
        I32 index = field<I32>(t,0x2f8);
        if (index>=0 && index<3) {
            static const U32 ids[] = {0x4dd89204,0x49198fb3,0x445aa96a};
            return Unk_SV(ids[index]);
        }
        args.sub_08118f0("net-player-coop-id - invalid spawner index\n");
    } else {
        args.sub_08118f0("net-player-coop-id - no player tracker\n");
    }
    return Unk_SV(0);
}

// net-npc-confirm-coop-players-contact
// @func 0x003d1fc0
Unk_ScriptValue DcNetNpcConfirmCoopPlayersContact(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"false",NET_SCRIPT_FILE,"DcNetNpcConfirmCoopPlayersContact",0x14b);
    return Unk_SV(0);
}

// net-get-player-by-net-id
// @func 0x003d2000
Unk_ScriptValue sub_03d2000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (!sub_03d15c0(&args))
        return Unk_SV(0x27a25c5a);
    U32 id = args.sub_0811a10(0,g_1520714);
    return Unk_SV(userId(sub_03f1850(g_15d5d40,id)));
}

// net-is-player-local?
// @func 0x003d2130
Unk_ScriptValue sub_03d2130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    U32 id = args.sub_0811a10(0,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    if (!t)
        args.sub_08118f0("net-get-player-by-net-id - no player tracker\n");
    else if (!hasPlayer(t))
        args.sub_08118f0("net-get-player-by-net-id - tracker has no character character\n");
    else
        return Unk_SV(t->vf_18());
    return Unk_SV(0);
}

// net-get-joypad-from-player
// @func 0x003d2220
Unk_ScriptValue sub_03d2220(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 pad = 2;
    if (sub_03d15c0(&args)) {
        Process* p = args.sub_0812670(g_1520710,g_1520714);
        if (p && p->field_30 == 0xa5a63e9b)
            pad = sub_08147f0(field<I32>(p,0x27d4));
        else
            args.sub_08118f0("net-get-joypad-from-player - couldn't find player\n");
    }
    return Unk_SV(pad);
}

// net-get-net-id-from-joypad
// @func 0x003d22e0
Unk_ScriptValue sub_03d22e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 pad = args.sub_0811b10(g_1520710,g_1520714);
    if (sub_03d15c0(&args))
        if (auto* t = GetMeNetPlayerTracker(g_15d5d40,sub_08147e0(pad)))
            return Unk_SV((I32)t->vf_00());
    return Unk_SV(-1);
}

// net-get-net-player-from-joypad
// @func 0x003d23a0
Unk_ScriptValue sub_03d23a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 pad = args.sub_0811b10(g_1520710,g_1520714);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    return Unk_SV(userId(GetMeNetPlayerTracker(g_15d5d40,sub_08147e0(pad))));
}

// net-get-net-id-from-player
// @func 0x003d24e0
Unk_ScriptValue sub_03d24e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (sub_03d15c0(&args)) {
        Process* p = args.sub_0812670(g_1520710,g_1520714);
        if (p) {
            for (U32 i=0; i<8; ++i) {
                auto* t = sub_03ec900(g_15d5d40,i);
                if (t && player(t)==p)
                    return Unk_SV((I32)t->vf_00());
            }
            args.sub_08118f0("net-get-net-id-from-player: no player tracker with for process %s\n",p->vf_30());
        }
    }
    return Unk_SV(~0u);
}

// net-get-team
// @func 0x003d2690
Unk_ScriptValue sub_03d2690(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    I32 id = args.sub_08119f0(0,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SV(t ? t->field_214 : -1);
}

// net-get-npc-fight-bound-frame
// @func 0x003d2740
Unk_ScriptValue sub_03d2740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    Unk_AllocContext ctx = {11};
    auto* frame = (BoundFrame*)sub_0c81270(0x60,&ctx,16);
    sub_0a7b8e0(frame);
    if (!args.sub_0811990(frame))
        return Unk_SV(0);
    U32 id = args.sub_0811a10(0,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    U32 index = args.sub_0811a10(0,g_1520714);
    if (t) {
        auto* p = player(t);
        if (p && p->field_30 == 0xf2c86c22)
            frame->SetLocatorWs(sub_03acf80(p,index));
        else
            args.sub_08118f0("net-get-npc-fight-bound-frame: tracker has no NetCharacter\n");
    } else {
        args.sub_08118f0("net-get-npc-fight-bound-frame: no player tracker\n");
    }
    return Unk_SVPtr(frame);
}

// net-apply-npc-fight-damage
// @func 0x003d2900
Unk_ScriptValue sub_03d2900(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    U32 id = args.sub_0811a10(0,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    U32 npcId = args.NextStringId(g_1520710,g_1520714);
    auto* h = sub_03f5870(g_15d5d40,npcId);
    U32 damage = args.sub_0811a10(0,g_1520714);
    U32 source = args.NextStringId(g_1520710,g_1520714);
    if (!t) {
        args.sub_08118f0("net-apply-npc-fight-damage: can't find player %i\n",id);
        return Unk_SV(0);
    }
    Process* p = player(t);
    if (!p) {
        args.sub_08118f0("net-apply-npc-fight-damage: can't find player process %i\n",id);
        return Unk_SV(0);
    }
    if (!h) {
        args.sub_08118f0("net-apply-npc-fight-damage: can't find npc tracker %s\n","");
        return Unk_SV(0);
    }
    Process* npc = npcProcess(h);
    if (!npc) {
        args.sub_08118f0("net-apply-npc-fight-damage: no npc %s\n","");
        return Unk_SV(0);
    }
    if (sub_03f3780(g_15d5d40))
        sub_03eb5a0((void*)h,t->vf_00(),damage);
    U32 health = invoke<U32>(field<void*>(npc,0x3e8),0xb8);
    if (!sub_03f3780(g_15d5d40) && damage < health)
        return Unk_SV(0);
    bool previous = invoke<bool>(npc,0x6c0);
    auto apply = field<void(*)(Process*,U32,I32)>(field<void*>(npc,0),0xa98);
    apply(npc,damage,0);
    if (invoke<bool>(npc,0x6c0)!=previous && sub_03f3780(g_15d5d40)) {
        alignas(16) Unk_NetAttack attack;
        sub_003bec0(&attack);
        attack.m_sourceWeaponId = source;
        attack.m_attackerRec = p->m_pHandle;
        attack.m_attackerId = p->field_8c;
        field<U32>(&attack,0x854) = field<U32>(g_156a480,0x250);
        sub_042e350(&attack,(Character*)npc);
        field<U8>(npc,0xcd1) |= 0x80;
        sub_003c7e0(&attack);
    }
    return Unk_SV(0);
}

// net-character-killed?
// @func 0x003d2c90
Unk_ScriptValue sub_03d2c90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    U32 id = args.sub_0811a10(0,g_1520714);
    if (auto* t = sub_03f1850(g_15d5d40,id))
        return Unk_SV(sub_0384e30(t) || sub_0388d70(t) || !hasPlayer(t));
    args.sub_08118f0("net-character-killed? - can't find player %i\n",id);
    return Unk_SV(0);
}

// net-get-carry-object
// @func 0x003d2d90
Unk_ScriptValue sub_03d2d90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (sub_03d15c0(&args)) {
        U32 id = args.sub_0811a10(0,g_1520714);
        auto* t = sub_03f1850(g_15d5d40,id);
        Process* p = t ? player(t) : nullptr;
        if (p && p->field_30 == 0xf2c86c22)
            if (Process* carry = invoke<Process*>(p,0x9a8))
                return Unk_SV(carry->field_a8);
    }
    return Unk_SV(0);
}

// net-get-held-object-spawner
// @func 0x003d2ee0
Unk_ScriptValue sub_03d2ee0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    if (sub_03d15c0(&args)) {
        Process* p = (Process*)args.sub_0812940(g_1520710,g_1520714);
        if (Character* actor = sub_046ef40(p)) {
            Process* held = invoke<Process*>(actor,0x9a8);
            if (!held)
                held = invoke<Process*>(actor,0x9b0);
            if (held)
                return Unk_SV(invoke<U32>(held,0x190));
        }
    }
    return Unk_SV(0);
}

// net-set-booster
// @func 0x003d2fc0
Unk_ScriptValue DcNetSetBooster(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    Process* p = args.sub_0812670(g_1520710,g_1520714);
    U32 id = args.NextStringId(g_1520710,g_1520714);
    I32 slot = args.sub_08119f0(-1,g_1520714);
    I32 level = args.sub_08119f0(0,g_1520714);
    if (!p)
        return Unk_SV(0);
    auto* t = sub_03f4800(g_15d5d40,p);
    if (!t) {
        args.sub_08118f0("net-set-booster invalid process %s, not a player",p->vf_30());
        return Unk_SV(0);
    }
    auto* booster = sub_04034a0(g_15dd368,id);
    if (!booster) {
        args.sub_08118f0("net-set-booster booster not found: %s","");
        return Unk_SV(0);
    }
    if (slot<1 || slot>10) {
        args.sub_08118f0("net-set-booster slot index out of bounds: %i",slot);
        return Unk_SV(0);
    }
    I32 maxLevel = field<I32>(booster,8);
    I32 value = level < 0 ? 0 : level;
    if (value > maxLevel)
        value = maxLevel;
    if (value != level)
        args.sub_08118f0("net-set-booster level %i out of bounds, clamped to %i",level,value);
    I32 index = sub_0403760(g_15dd368,id);
    RECON_ASSERT(index != -1,"iBooster != -1",NET_SCRIPT_FILE,"DcNetSetBooster",0x2f6);
    sub_04379a0(t->vf_00(),(int8_t)index,(int8_t)value,slot);
    return Unk_SV(1);
}

// net-get-booster-level
// @func 0x003d31b0
Unk_ScriptValue sub_03d31b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    I32 id = args.sub_08119f0(0,g_1520714);
    U32 booster = args.NextStringId(g_1520710,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SV(t ? sub_0382520(t,booster) : -1);
}

// net-get-buff-amount-float
// @func 0x003d3250
Unk_ScriptValue sub_03d3250(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    I32 id = args.sub_08119f0(0,g_1520714);
    U32 buff = args.NextStringId(g_1520710,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SVFloat(t ? sub_0389290(t,buff,0,nullptr) : -1.0f);
}

// net-get-buff-amount-int32
// @func 0x003d32f0
Unk_ScriptValue sub_03d32f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    I32 id = args.sub_08119f0(0,g_1520714);
    U32 buff = args.NextStringId(g_1520710,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SV(t ? (I32)__builtin_floorf(sub_0389290(t,buff,0,nullptr)) : -1);
}

// net-get-grapple-time
// @func 0x003d33a0
Unk_ScriptValue sub_03d33a0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(*(const U64*)LookupPointer(0x9d87d2db));
}

// net-update-fight-ref
// @func 0x003d33c0
Unk_ScriptValue sub_03d33c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 4);
    U32 npcId = args.NextStringId(g_1520710,g_1520714);
    I32 member = args.sub_08119f0(0,g_1520714);
    U32 npcAnim = args.NextStringId(g_1520710,g_1520714);
    U32 playerAnim = args.NextStringId(g_1520710,g_1520714);
    bool adjust = args.sub_08119d0(true,g_1520714);
    if (!sub_03d15c0(&args))
        return Unk_SV(0);
    if (!member) {
        args.sub_08118f0("net-update-fight-ref: No net player specified\n");
        return Unk_SV(0);
    }
    auto* h = sub_03f5870(g_15d5d40,npcId);
    if (!h) {
        args.sub_08118f0("net-update-fight-ref: Can't find npc tracker %s\n","");
        return Unk_SV(0);
    }
    Process* npc = npcProcess(h);
    if (!npc) {
        args.sub_08118f0("net-update-fight-ref: Can't find npc: \"%s\"\n","");
        return Unk_SV(0);
    }
    auto* t = sub_03f1850(g_15d5d40,member);
    if (!t) {
        args.sub_08118f0("net-update-fight-ref: Can't find net player tracker\n");
        return Unk_SV(0);
    }
    Process* p = player(t);
    if (!p || p->field_30!=0xf2c86c22) {
        args.sub_08118f0("net-update-fight-ref: Can't find net character\n");
        return Unk_SV(0);
    }
    Locator first = sub_03acf80(p,2);
    Locator second = sub_03acf80(p,3);
    Locator npcLoc = field<BoundFrame>(npc,0xd0).GetLocatorWs();
    Locator playerLoc = field<BoundFrame>(p,0xd0).GetLocatorWs();
    Unk_Vec4 result, from = first.m_pos, to = npcLoc.m_pos;
    sub_0871150(npc,&result,&from,&to,true);
    __m128 delta = result.m - npcLoc.m_pos.m;
    npcLoc.m_pos = result;
    playerLoc.m_pos.m += delta;
    if (!adjust)
        return Unk_SV(0);
    BoundFrame ref;
    if (sub_09ce530(layer(p),&ref)) {
        ref.sub_0a7c000(ref.GetLocatorWs().m_pos.m + delta);
        U32 state = sub_09cd890(layer(p));
        if ((state==0xd0bbe3b9 || state==0xdce2afae || state==0x0c928feb || state==0xe1e93ae1) &&
            field<U32>(sub_09fa7b0(sub_07dcc00((NdGameObject*)p)),0x6c)==playerAnim) {
            sub_0c84610(2);
            sub_0c84640("Adjusted Net Char\n");
            UpdateCurrentApReference(layer(p),ref);
        }
        state = sub_09cd890(layer(npc));
        if ((state==0xc16536ee || state==0xefbd0734 || state==0x75354064 || state==0x4fc83b90) &&
            field<U32>(sub_09f9630(sub_07dcc00((NdGameObject*)npc)),0x130)==npcAnim) {
            sub_0c84610(2);
            sub_0c84640("Adjusted NPC\n");
            UpdateCurrentApReference(layer(npc),ref);
        }
    }
    sub_03acfd0(p,&npcLoc,2);
    sub_03acfd0(p,&second,3);
    return Unk_SV(0);
}

// net-active-player-count
// @func 0x003d38c0
Unk_ScriptValue sub_03d38c0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV((I32)sub_03ee2b0(g_15d5d40));
}

// net-go
// @func 0x003d38e0
Unk_ScriptValue sub_03d38e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 state = args.NextStringId(g_1520710,g_1520714);
    if (!sub_03d15c0(&args)) {
        if (state) {
            if (auto* inst = args.sub_0813110(g_1520710)) {
                sub_0764980(inst,state,false);
                sub_0bbd5b0(argv);
                return Unk_SV(1);
            }
        }
        return Unk_SV(0);
    }
    if (!state) {
        args.sub_08118f0("go: Expected one argument (state-name string)\n");
        return Unk_SV(0);
    }
    auto* inst = sub_07624b0(sub_0761c10(),-1);
    bool send = sub_0418430(g_15dee08);
    if (!inst) {
        args.sub_08118f0("go: This command cannot be executed outside a state script\n");
        return Unk_SV(0);
    }
    if (send)
        sub_03dab00(owner(inst),state);
    else
        LogState(g_15dcaf0,owner(inst),state);
    return Unk_SV(1);
}

// client-net-go
// @func 0x003d3b40
Unk_ScriptValue sub_03d3b40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 state = args.NextStringId(g_1520710,g_1520714);
    U32 key = args.sub_0811a90(0,g_1520714);
    I32 value = args.sub_08119f0(0,g_1520714);
    if (!sub_03d15c0(&args)) {
        if (state) {
            if (auto* inst = args.sub_0813110(g_1520710)) {
                if (key)
                    sub_0766220(inst,key,value);
                sub_0764980(inst,state,false);
                sub_0bbd5b0(argv);
                return Unk_SV(1);
            }
        }
        return Unk_SV(0);
    }
    if (!state) {
        args.sub_08118f0("client-net-go: Expected at least one argument (state-name string)\n");
        return Unk_SV(0);
    }
    auto* inst = args.sub_0813110(g_1520710);
    Process* p = owner(inst);
    NetEventClientNetGo(p,inst->m_stateId,state,key,value);
    return Unk_SV(0);
}

// net-set-fail-reason
// @func 0x003d3d10
Unk_ScriptValue sub_03d3d10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 first = args.NextStringId(g_1520710,g_1520714);
    U32 second = args.NextStringId(g_1520710,g_1520714);
    field<U32>(g_15d5d40,0x5a28) = first;
    field<U32>(g_15d5d40,0x5a2c) = second;
    return Unk_SV(0);
}

// net-all-players-spawned?
// @func 0x003d3da0
Unk_ScriptValue sub_03d3da0(int, Unk_ScriptValue*, const void*)
{
    for (int i=0; i<8; ++i)
        if (awaitingSpawn(sub_03ec900(g_15d5d40,i)))
            return Unk_SV(0);
    return Unk_SV(1);
}

// net-all-players-out-of-idle?
// @func 0x003d3e40
Unk_ScriptValue sub_03d3e40(int, Unk_ScriptValue*, const void*)
{
    for (int i=0; i<8; ++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (awaitingSpawn(t))
            return Unk_SV(0);
        Process* actor = sub_03aded0(player(t));
        if (actor && sub_0a7f180(actor,0xab2104b9))
            return Unk_SV(0);
    }
    return Unk_SV(1);
}

// @func 0x003d3fa0
void sub_03d3fa0(U32 key, U32 user, float value)
{
    if (auto* inst = sub_0764c10(sub_0a7a3d0(&g_1769bb0,user)))
        sub_0766040(value,inst,key);
}

// @func 0x003d3ff0
void sub_03d3ff0(U32 key, U32 user, I32 value)
{
    if (auto* inst = sub_0764c10(sub_0a7a3d0(&g_1769bb0,user)))
        sub_0766220(inst,key,value);
}

// @func 0x003d4030
void sub_03d4030(U32 key, U32 user, bool value)
{
    if (auto* inst = sub_0764c10(sub_0a7a3d0(&g_1769bb0,user)))
        sub_0766840(inst,key,value);
}

// @func 0x003d4070
void sub_03d4070(U32 key, U32 user, U32 value)
{
    if (auto* inst = sub_0764c10(sub_0a7a3d0(&g_1769bb0,user)))
        sub_0765e70(inst,key,value);
}

// net-set-float
// @func 0x003d40b0
Unk_ScriptValue DcNetSetFloat(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    float value = args.NextFloat(0,g_1520714);
    auto* inst = args.sub_0813070(g_1520710,g_1520714);
    if (!inst)
        return Unk_SV(0);
    Process* proc = owner(inst);
    RECON_ASSERT(proc,"pProc",NET_SCRIPT_FILE,"DcNetSetFloat",0x476);
    sub_03da560(0,proc->field_a8,key,value,~0u);
    if (!sub_0766040(value,inst,key)) {
        sub_0776450(&g_1642b90,1,"net-set-float: Couldn't find variable '%s'","");
        return Unk_SV(0);
    }
    return Unk_SV(1);
}

// net-set-int32
// @func 0x003d4250
Unk_ScriptValue DcNetSetInt32(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    I32 value = args.sub_08119f0(0,g_1520714);
    auto* inst = args.sub_0813070(g_1520710,g_1520714);
    if (!inst)
        return Unk_SV(0);
    Process* proc = owner(inst);
    RECON_ASSERT(proc,"pProc",NET_SCRIPT_FILE,"DcNetSetInt32",0x48f);
    sub_03da400(2,proc->field_a8,key,value,~0u);
    if (!sub_0766220(inst,key,value)) {
        sub_0776450(&g_1642b90,1,"net-set-int32: Couldn't find variable '%s'","");
        return Unk_SV(0);
    }
    return Unk_SV(1);
}

// net-set-boolean
// @func 0x003d4400
Unk_ScriptValue DcNetSetBoolean(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    bool value = args.sub_08119d0(false,g_1520714);
    auto* inst = args.sub_0813070(g_1520710,g_1520714);
    if (!inst)
        return Unk_SV(0);
    if (!sub_0766840(inst,key,value)) {
        sub_0776450(&g_1642b90,1,"net-set-boolean: Couldn't find variable '%s'","");
        return Unk_SV(0);
    }
    Process* proc = owner(inst);
    RECON_ASSERT(proc,"pProc",NET_SCRIPT_FILE,"DcNetSetBoolean",0x4aa);
    sub_03da4b0(3,proc->field_a8,key,value,~0u);
    return Unk_SV(1);
}

// net-set-symbol
// @func 0x003d45b0
Unk_ScriptValue DcNetSetSymbol(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    U32 value = args.NextStringId(g_1647b94,g_1520714);
    auto* inst = args.sub_0813070(g_1520710,g_1520714);
    if (!inst)
        return Unk_SV(0);
    if (!sub_0765e70(inst,key,value)) {
        sub_0776450(&g_1642b90,1,"net-set-symbol: Couldn't find variable '%s'","");
        return Unk_SV(0);
    }
    Process* proc = owner(inst);
    RECON_ASSERT(proc,"pProc",NET_SCRIPT_FILE,"DcNetSetSymbol",0x4c3);
    sub_03da620(1,proc->field_a8,key,value,~0u);
    return Unk_SV(1);
}

// net-get-npc
// @func 0x003d4760
Unk_ScriptValue sub_03d4760(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* npc = sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc ? field<U32>(npc,0xa8) : 0);
}

// net-set-counter
// @func 0x003d47d0
Unk_ScriptValue sub_03d47d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    sub_0612660(hud(),key,args.sub_08119f0(-1,g_1520714));
    return Unk_SV(0);
}

// net-set-timer
// @func 0x003d4860
Unk_ScriptValue sub_03d4860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    sub_0612750(hud(),key,args.NextFloat(-1,g_1520714));
    return Unk_SV(0);
}

// net-set-waves
// @func 0x003d48f0
Unk_ScriptValue sub_03d48f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    I32 a = args.sub_08119f0(-1,g_1520714);
    I32 b = args.sub_08119f0(-1,g_1520714);
    sub_06126f0(hud(),key,a,b);
    if (secondHud())
        sub_06126f0(hud(1),key,a,b);
    return Unk_SV(0);
}

// net-set-interrogations
// @func 0x003d49c0
Unk_ScriptValue sub_03d49c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 i = args.sub_08119f0(-1,g_1520714);
    I32 a = args.sub_08119f0(-1,g_1520714);
    I32 b = args.sub_08119f0(-1,g_1520714);
    sub_06126d0(hud(),i,a,b);
    if (secondHud())
        sub_06126d0(hud(1),i,a,b);
    return Unk_SV(0);
}

// net-set-lockbox-percent
// @func 0x003d4a90
Unk_ScriptValue sub_03d4a90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    I32 i = args.sub_08119f0(-1,g_1520714);
    float percent = args.NextFloat(0,g_1520714);
    field<float>(hud(),0x5dc+4LL*i) = percent;
    if (secondHud())
        field<float>(hud(1),0x5dc+4LL*i) = percent;
    return Unk_SV(0);
}

// net-set-message
// @func 0x003d4b30
Unk_ScriptValue sub_03d4b30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    sub_0612720(hud(),key);
    if (secondHud())
        sub_0612720(hud(1),key);
    return Unk_SV(0);
}

// net-signal-start
// @func 0x003d4bc0
Unk_ScriptValue sub_03d4bc0(int, Unk_ScriptValue*, const void*)
{
    g_15d5d40[8] = 1;
    return Unk_SV(0);
}

// net-igcs-enabled?
// @func 0x003d4bd0
Unk_ScriptValue sub_03d4bd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    args.sub_08119d0(false,g_1520714);
    U32 result = 0;
    if (!IsMeLateJoining()) {
        if (GetMeNetPlayerTracker(g_15d5d40,0) && field<U8>(GetMeNetPlayerTracker(g_15d5d40,0),0x510))
            result = 0;
        else
            result = 1;
    }
    return Unk_SV(result);
}

// net-is-matchmaking?
// @func 0x003d4c70
Unk_ScriptValue sub_03d4c70(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(Unk_NetInfo4a8()==1);
}

// net-joined-late?
// @func 0x003d4c90
Unk_ScriptValue sub_03d4c90(int, Unk_ScriptValue*, const void*)
{
    if (GetMeNetPlayerTracker(g_15d5d40,0) && field<U8>(GetMeNetPlayerTracker(g_15d5d40,0),0x512))
        return Unk_SV(1);
    return Unk_SV(0);
}

// is-multi?
// @func 0x003d4cd0
Unk_ScriptValue sub_03d4cd0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(g_15dee08[0x32]);
}

// net-get-game-type
// @func 0x003d4ce0
Unk_ScriptValue sub_03d4ce0(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(Unk_NetIsNetGame() ? (I32)sub_03ed940(g_15d5d40) : 5);
}

// net-reparent-players
// @func 0x003d4d10
Unk_ScriptValue sub_03d4d10(int, Unk_ScriptValue*, const void*)
{
    sub_03fe820(g_15d5d40);
    return Unk_SV(0);
}

// net-start-countdown
// @func 0x003d4d30
Unk_ScriptValue sub_03d4d30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    float time = args.NextFloat(0,g_1520714);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    U32 msg = args.sub_0811a90(0,g_1520714);
    for (int i=0; i<2; ++i) {
        Unk_HudPrioRec rec;
        rec.m_key = key;
        rec.m_04 = msg;
        rec.m_1c = time;
        field<U32>(&rec,0x20) = 0x0100ff00;
        sub_06106a0(hud(i),&rec);
        if (!i && !(sub_0411e40(&g_1520050) && secondHud()))
            break;
    }
    return Unk_SV(0);
}

// net-split-screen?
// @func 0x003d4e90
Unk_ScriptValue sub_03d4e90(int, Unk_ScriptValue*, const void*)
{
    return Unk_SV(sub_0411e40(&g_1520050));
}

// net-joypad-valid?
// @func 0x003d4eb0
Unk_ScriptValue sub_03d4eb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    int index = sub_08147e0(args.sub_0811b10(g_1520710,g_1520714));
    return Unk_SV(field<U8>(field<void*>(hud(index),0x568),0x117c)^1);
}

// net-get-screen-index
// @func 0x003d4f40
Unk_ScriptValue sub_03d4f40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* player = sub_0042de0(&args,g_1520710,g_1520714);
    return Unk_SV(player ? field<U32>(player,0x27d4) : 0);
}

// net-player-blocking?
// @func 0x003d4fb0
Unk_ScriptValue sub_03d4fb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* actor = args.sub_0812940(g_1520710,g_1520714);
    U32 result = 0;
    if (actor)
        result = field<U32>(actor,0x5a0)==0x13;
    return Unk_SV(result);
}

// net-get-secured-team
// @func 0x003d5020
Unk_ScriptValue sub_03d5020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* entity = args.sub_0812af0(0x310f465e,g_1520710,g_1520714);
    return Unk_SV(entity ? field<I32>(entity,0x634) : -1);
}

// net-fade-to-black
// @func 0x003d5090
Unk_ScriptValue sub_03d5090(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_0bc78a0(1,args.NextFloat(0,g_1520714));
    return Unk_SV(0);
}

// net-fade-from-black
// @func 0x003d5100
Unk_ScriptValue sub_03d5100(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    sub_0bc78a0(0,args.NextFloat(0,g_1520714));
    return Unk_SV(0);
}

// get-net-owner
// @func 0x003d5160
Unk_ScriptValue sub_03d5160(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 user = args.NextStringId(g_1520710,g_1520714);
    Process* p = sub_0a7a3d0(&g_1769bb0,user);
    if (!p)
        return Unk_SV(0);
    U32 member;
    if (auto* carry = sub_02c1ad0(p))
        member = field<U32>(carry,0x668);
    else if (auto* push = sub_02da010(p))
        member = field<U32>(push,0x6e0);
    else
        return Unk_SV(0);
    auto* t = member ? sub_03f1850(g_15d5d40,member) : nullptr;
    if (!t || !player(t))
        return Unk_SV(0);
    return Unk_SV(player(t)->field_a8);
}

// net-increment-stat
// @func 0x003d5320
Unk_ScriptValue sub_03d5320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.sub_0811a10(0,g_1520714);
    U32 stat = args.sub_0811a90(0,g_1520714);
    I32 amount = args.sub_08119f0(0,g_1520714);
    if (auto* t = sub_03f1850(g_15d5d40,id))
        sub_0438130(t,nullptr,stat,amount);
    return Unk_SV(0);
}

// net-increment-stat-local
// @func 0x003d53c0
Unk_ScriptValue sub_03d53c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.sub_0811a10(0,g_1520714);
    U32 stat = args.sub_0811a90(0,g_1520714);
    I32 amount = args.sub_08119f0(0,g_1520714);
    if (auto* t = sub_03f1850(g_15d5d40,id)) {
        Unk_ProcessFrames frame;
        frame.m_value = field<I32>(g_15c2aa0,0x10);
        IncrementDcNetStat(g_15c3b60+0x68,t,nullptr,stat,amount,&frame,field<U8>(t,0xabe));
    }
    return Unk_SV(0);
}

// net-increment-player-score
// @func 0x003d5490
Unk_ScriptValue sub_03d5490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    if (sub_0418770(g_15dee08)) {
        U32 id = args.sub_0811a10(0,g_1520714);
        I32 amount = args.sub_08119f0(0,g_1520714);
        if (auto* t = sub_03f1850(g_15d5d40,id))
            sub_04383d0(t,amount);
    }
    return Unk_SV(0);
}

// net-increment-team-score
// @func 0x003d5530
Unk_ScriptValue sub_03d5530(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    if (sub_0418770(g_15dee08)) {
        U32 team = args.sub_0811a10(0,g_1520714);
        I32 amount = args.sub_08119f0(0,g_1520714);
        sub_0438520(team,amount);
    }
    return Unk_SV(0);
}

// net-get-score
// @func 0x003d55c0
Unk_ScriptValue sub_03d55c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 id = args.sub_0811a10(0,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SV(t ? field<I32>(sub_03cdaf0(g_15c3b60+0x68,t),4) : 0);
}

// net-get-stat
// @func 0x003d5650
Unk_ScriptValue sub_03d5650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.sub_0811a10(0,g_1520714);
    U32 stat = args.NextStringId(g_1520710,g_1520714);
    auto* t = sub_03f1850(g_15d5d40,id);
    return Unk_SV(t ? sub_03d06c0(sub_03cdaf0(g_15c3b60+0x68,t),stat) : 0);
}

// net-get-rounds-won
// @func 0x003d5700
Unk_ScriptValue sub_03d5700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 team = args.sub_0811a10(0,g_1520714);
    return Unk_SV(field<I32>(g_15c3b60+0x24cULL*team,0x2404));
}

// net-player-exposed?
// @func 0x003d5770
Unk_ScriptValue sub_03d5770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto* obj = args.sub_0812670(g_1520710,g_1520714);
    U32 result = 0;
    if (obj) {
        auto* t = sub_03f4800(g_15d5d40,obj);
        result = t && field<U8>(t,0xabe);
    }
    return Unk_SV(result);
}

// net-set-player-spawner
// @func 0x003d5800
Unk_ScriptValue sub_03d5800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    U32 id = args.sub_0811a10(0,g_1520714);
    U32 spawn = args.sub_0811a90(0,g_1520714);
    if (auto* t = sub_03f1850(g_15d5d40,id))
        field<U32>(t,0x2f4) = spawn;
    return Unk_SV(0);
}

// net-get-last-living-team
// @func 0x003d5890
Unk_ScriptValue sub_03d5890(int, Unk_ScriptValue*, const void*)
{
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x3d589f].
    struct { I32 value; U32 unk; } time;
    sub_03edb40(&time.value,g_15d5d40);
    return Unk_SV(time.value < 901 ? -1 : sub_03edf70(g_15d5d40,0));
}

// net-get-team-count
// @func 0x003d58d0
Unk_ScriptValue sub_03d58d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x3d58ff].
    struct { I32 value; U32 unk; } time;
    sub_03edb40(&time.value,g_15d5d40);
    if (time.value < 901)
        return Unk_SV(-1);
    U32 team = args.sub_0811a10(~0u,g_1520714);
    return Unk_SV(team > 1 ? -1 : sub_03ee150(g_15d5d40,team));
}

// net-get-team-respawn-pool
// @func 0x003d5960
Unk_ScriptValue sub_03d5960(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 team = args.sub_0811a10(~0u,g_1520714);
    return Unk_SV(team > 1 ? 0 : (I32)GetRespawnPool(g_15d5d40,team));
}

// net-kill-all-mines
// @func 0x003d59d0
Unk_ScriptValue sub_03d59d0(int, Unk_ScriptValue*, const void*)
{
    if (Unk_NetIsNetGame() && sub_0418770(g_15dee08))
        sub_0430930();
    return Unk_SV(0);
}

// net-add-radar-icon
// @func 0x003d5a00
Unk_ScriptValue sub_03d5a00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    auto* frame = (BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    I32 screen = args.sub_08119f0(0,g_1520714);
    float scale = args.NextFloat(1,g_1520714);
    void* extra = args.sub_0811b90(g_1647b94,g_1520714);
    if (frame && (U32)screen<2 && Unk_NetIsNetGame()) {
        Unk_Vec4 pos = frame->GetLocatorWs().m_pos;
        sub_06127e0(hud(screen),&pos,extra,scale);
    }
    return Unk_SV(0);
}

// net-radar-and-objective
// @func 0x003d5b00
Unk_ScriptValue sub_03d5b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 3);
    auto* entity = args.sub_0812490(g_1647b94,g_1520714);
    float radius = args.NextFloat(10,g_1520714);
    U32 icon = args.NextStringId(g_1520710,g_1520714);
    if (!entity)
        return Unk_SV(0);
    Unk_Vec4 pos = sub_0795d20(entity).m_pos;
    if (!Unk_NetIsNetGame())
        return Unk_SV(0);
    sub_06127e0(hud(),&pos,nullptr,1);
    if (GetPlayer(0)) {
        auto loc = field<BoundFrame>(GetPlayer(0),0xd0).GetLocatorWs();
        __m128 d = pos.m - loc.m_pos.m;
        if (radius > UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]) {
            Unk_Vec4 marker(pos.m + _mm_setr_ps(0,1,0,1));
            Unk_Vec4 color(_mm_setr_ps(1,1,1,0.705f));
            sub_06127b0(hud(),field<U32>(entity,0x28),icon,&marker,&color,nullptr,-1);
        }
    }
    return Unk_SV(0);
}

// net-add-respawn-weight-point
// @func 0x003d5cd0
Unk_ScriptValue sub_03d5cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 5);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    // Q14: pos is declared before the default point: its slot is the higher one [V 0x3d5d40].
    Unk_Vec4 pos;
    Unk_Vec4 zero;
    zero.m = (__m128){0,0,0,0};
    pos = *(const Unk_Vec4*)args.sub_0812400(&zero,g_1520714);
    float radius = args.NextFloat(0,g_1520714);
    float weight = args.NextFloat(0,g_1520714);
    I32 a = args.sub_08119f0(0,g_1520714);
    I32 b = args.sub_08119f0(0,g_1520714);
    I32 c = args.sub_08119f0(-1,g_1520714);
    if (sub_0418770(g_15dee08))
        sub_03db610(key,pos,radius,weight,a,b,c);
    return Unk_SV(0);
}

// net-clear-respawn-weight-point
// @func 0x003d5df0
Unk_ScriptValue sub_03d5df0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    U32 key = args.NextStringId(g_1520710,g_1520714);
    if (sub_0418770(g_15dee08))
        sub_03db750(key);
    return Unk_SV(0);
}

// net-clear-respawn-weight-points
// @func 0x003d5e60
Unk_ScriptValue sub_03d5e60(int, Unk_ScriptValue*, const void*)
{
    if (sub_0418770(g_15dee08))
        sub_03db750(0);
    return Unk_SV(0);
}

// net-set-min-respawn-wait-time
// @func 0x003d5e80
Unk_ScriptValue sub_03d5e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    I32 time = args.sub_08119f0(0,g_1520714);
    I32 team = args.sub_08119f0(0,g_1520714);
    if (sub_0418770(g_15dee08)) {
        sub_03f6d10(g_15d5d40,time,team);
        sub_03db940(~0u);
    }
    return Unk_SV(0);
}

// net-set-wipe-respawn
// @func 0x003d5f20
Unk_ScriptValue sub_03d5f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    bool enable = args.sub_08119d0(true,g_1520714);
    I32 team = args.sub_08119f0(0,g_1520714);
    if (sub_0418770(g_15dee08)) {
        sub_03f6de0(g_15d5d40,!enable,team);
        sub_03db940(~0u);
    }
    return Unk_SV(0);
}

// @func 0x003d5fc0
void sub_03d5fc0()
{
    g_15cb9f0 = 0;
    RegisterNative(0, "net-is-host?", sub_03d1610);
    RegisterNative(1, "net-can-earn-money?", sub_03d1640);
    RegisterNative(2, "net-coop-host-script-id", sub_03d1670);
    RegisterNative(3, "net-coop-team-failed?", sub_03d1690);
    RegisterNative(4, "net-current-net-task", sub_03d16a0);
    RegisterNative(5, "net-current-net-subtask", sub_03d16b0);
    RegisterNative(6, "net-current-net-map-id", sub_03d16c0);
    RegisterNative(7, "net-current-round", sub_03d16e0);
    RegisterNative(8, "net-spawn-entity", sub_03d16f0);
    RegisterNative(9, "net-spawn-entity-at", sub_03d1790);
    RegisterNative(10, "net-kill-entity", sub_03d1840);
    RegisterNative(11, "net-all-players-dead?", sub_03d18d0);
    RegisterNative(12, "get-team-color", sub_03d1900);
    RegisterNative(13, "set-interrogation-winning-team", sub_03d1a20);
    RegisterNative(14, "set-revive-settings", sub_03d1a80);
    RegisterNative(15, "net-draw-objective-icon", sub_03d1b00);
    RegisterNative(16, "net-draw-popup", sub_03d1cf0);
    RegisterNative(17, "net-player-coop-id", sub_03d1f00);
    RegisterNative(18, "net-npc-confirm-coop-players-contact", DcNetNpcConfirmCoopPlayersContact);
    RegisterNative(19, "net-get-player-by-net-id", sub_03d2000);
    RegisterNative(20, "net-is-player-local?", sub_03d2130);
    RegisterNative(21, "net-get-joypad-from-player", sub_03d2220);
    RegisterNative(22, "net-get-net-id-from-joypad", sub_03d22e0);
    RegisterNative(23, "net-get-net-player-from-joypad", sub_03d23a0);
    RegisterNative(24, "net-get-net-id-from-player", sub_03d24e0);
    RegisterNative(25, "net-get-team", sub_03d2690);
    RegisterNative(26, "net-get-npc-fight-bound-frame", sub_03d2740);
    RegisterNative(27, "net-apply-npc-fight-damage", sub_03d2900);
    RegisterNative(28, "net-character-killed?", sub_03d2c90);
    RegisterNative(29, "net-get-carry-object", sub_03d2d90);
    RegisterNative(30, "net-get-held-object-spawner", sub_03d2ee0);
    RegisterNative(31, "net-set-booster", DcNetSetBooster);
    RegisterNative(32, "net-get-booster-level", sub_03d31b0);
    RegisterNative(33, "net-get-buff-amount-float", sub_03d3250);
    RegisterNative(34, "net-get-buff-amount-int32", sub_03d32f0);
    RegisterNative(35, "net-get-grapple-time", sub_03d33a0);
    RegisterNative(36, "net-update-fight-ref", sub_03d33c0);
    RegisterNative(37, "net-active-player-count", sub_03d38c0);
    RegisterNative(38, "net-go", sub_03d38e0);
    RegisterNative(39, "client-net-go", sub_03d3b40);
    RegisterNative(40, "net-set-fail-reason", sub_03d3d10);
    RegisterNative(41, "net-all-players-spawned?", sub_03d3da0);
    RegisterNative(42, "net-all-players-out-of-idle?", sub_03d3e40);
    RegisterNative(43, "net-set-float", DcNetSetFloat);
    RegisterNative(44, "net-set-int32", DcNetSetInt32);
    RegisterNative(45, "net-set-boolean", DcNetSetBoolean);
    RegisterNative(46, "net-set-symbol", DcNetSetSymbol);
    RegisterNative(47, "net-get-npc", sub_03d4760);
    RegisterNative(48, "net-set-counter", sub_03d47d0);
    RegisterNative(49, "net-set-timer", sub_03d4860);
    RegisterNative(50, "net-set-waves", sub_03d48f0);
    RegisterNative(51, "net-set-interrogations", sub_03d49c0);
    RegisterNative(52, "net-set-lockbox-percent", sub_03d4a90);
    RegisterNative(53, "net-set-message", sub_03d4b30);
    RegisterNative(54, "net-signal-start", sub_03d4bc0);
    RegisterNative(55, "net-igcs-enabled?", sub_03d4bd0);
    RegisterNative(56, "net-is-matchmaking?", sub_03d4c70);
    RegisterNative(57, "net-joined-late?", sub_03d4c90);
    RegisterNative(58, "is-multi?", sub_03d4cd0);
    RegisterNative(59, "net-get-game-type", sub_03d4ce0);
    RegisterNative(60, "net-reparent-players", sub_03d4d10);
    RegisterNative(61, "net-start-countdown", sub_03d4d30);
    RegisterNative(62, "net-split-screen?", sub_03d4e90);
    RegisterNative(63, "net-joypad-valid?", sub_03d4eb0);
    RegisterNative(64, "net-get-screen-index", sub_03d4f40);
    RegisterNative(65, "net-player-blocking?", sub_03d4fb0);
    RegisterNative(66, "net-get-secured-team", sub_03d5020);
    RegisterNative(67, "net-fade-to-black", sub_03d5090);
    RegisterNative(68, "net-fade-from-black", sub_03d5100);
    RegisterNative(69, "get-net-owner", sub_03d5160);
    RegisterNative(70, "net-increment-stat", sub_03d5320);
    RegisterNative(71, "net-increment-stat-local", sub_03d53c0);
    RegisterNative(72, "net-increment-player-score", sub_03d5490);
    RegisterNative(73, "net-increment-team-score", sub_03d5530);
    RegisterNative(74, "net-get-score", sub_03d55c0);
    RegisterNative(75, "net-get-stat", sub_03d5650);
    RegisterNative(76, "net-get-rounds-won", sub_03d5700);
    RegisterNative(77, "net-player-exposed?", sub_03d5770);
    RegisterNative(78, "net-set-player-spawner", sub_03d5800);
    RegisterNative(79, "net-get-last-living-team", sub_03d5890);
    RegisterNative(80, "net-get-team-count", sub_03d58d0);
    RegisterNative(81, "net-get-team-respawn-pool", sub_03d5960);
    RegisterNative(82, "net-kill-all-mines", sub_03d59d0);
    RegisterNative(83, "net-add-radar-icon", sub_03d5a00);
    RegisterNative(84, "net-radar-and-objective", sub_03d5b00);
    RegisterNative(85, "net-add-respawn-weight-point", sub_03d5cd0);
    RegisterNative(86, "net-clear-respawn-weight-point", sub_03d5df0);
    RegisterNative(87, "net-clear-respawn-weight-points", sub_03d5e60);
    RegisterNative(88, "net-set-min-respawn-wait-time", sub_03d5e80);
    RegisterNative(89, "net-set-wipe-respawn", sub_03d5f20);
}
