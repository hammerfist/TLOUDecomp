// TU 427 (game/net), no source path. Reconstructed by netlead.
#include "unk/net-unit-427.h"

using namespace Unk_Menu427;

// @func 0x00400d00
bool sub_0400d00(Unk_DMenuItem*,I32 msg)
{
    if (msg==4 && sub_03f3780(g_15d5d40))
        at<I32>(g_151f734,0xbc)=3;
    return true;
}

// @func 0x00400d30
bool sub_0400d30(Unk_DMenuItem*,I32 msg)
{
    if (msg==4)
        sub_09b01b0();
    return sub_09b01c0();
}

// @func 0x00400d50
bool sub_0400d50(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) sub_0394d90(g_159b218,1);
    return true;
}

// @func 0x00400d70
bool sub_0400d70(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) sub_0395680(g_159b218);
    return true;
}

// @func 0x00400d90
bool sub_0400d90(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) {
        ++at<U32>(sub_03a6f50(g_15c1f80),0x1e34);
        if (sub_0395590(g_159b218))
            sub_039b740(g_159b218,at<U32>(sub_0395590(g_159b218),16),g_15dd2c0);
        ProcessClanDay(g_159b218,at<I32>(g_151f734,0xfc),at<I32>(g_151f734,0x100));
        if (sub_03c1860() && sub_0317300(g_158d680)==0xe35f0f1a) {
            sub_0310640(g_158d680);
            sub_0310ad0(g_158d680,0x37656388);
            sub_0310ad0(g_158d680,0x53cbb5f2);
            sub_0310ad0(g_158d680,0xeea24795);
            sub_030ffa0(g_158d680);
            sub_03c1950();
            sub_0418460(g_15dee08,1);
            if (at<void*>(&g_1568970,0x20))
                sub_0a30650(&g_1568970,1);
        }
    }
    return true;
}

// @func 0x00400ea0
bool sub_0400ea0(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) sub_030e8b0(g_158d680,0xeea24795,0,0);
    return true;
}

// The original hooks at 0x400ed0, 0x400f80 and 0x401000 each return true.
// @func 0x00400ed0
bool sub_0400ed0(Unk_DMenuItem*,I32) { return true; }

// @func 0x00400ee0
bool sub_0400ee0(Unk_DMenuItem* p,I32 msg)
{
    if (msg==4) {
        I32 value=at<U64>(p,0x50);
        if (sub_0395590(g_159b218))
            sub_039b740(g_159b218,at<U32>(sub_0395590(g_159b218),16),value);
    }
    return true;
}

// @func 0x00400f30
bool sub_0400f30(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) {
        at<I32>(g_159b218,0x11c)=0;
        at<I32>(sub_03a6f50(g_15c1f80),0x1bc4)=0;
        at<I32>(sub_03a6f50(g_15c1f80),0x1bc0)=0;
    }
    return true;
}

// @func 0x00400f80
bool sub_0400f80(Unk_DMenuItem*,I32) { return true; }

// @func 0x00400f90
bool sub_0400f90(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) {
        if (g_15dee08[0x32])
            for (int i=2;i<0x1402;++i)
                at<U32>(sub_03a6f50(g_15c1f80),i*4)=0;
        sub_03a6060((Unk_NetPlayerData*)g_15c1f80,false);
    }
    return true;
}

// @func 0x00401000
bool sub_0401000(Unk_DMenuItem*,I32) { return true; }

// @func 0x00401010
bool sub_0401010(Unk_DMenuItem*,I32 msg)
{
    if (msg==4 && at<I32>(g_15c1f80,0xf144)==3)
        sub_03a7360((Unk_NetPlayerData*)g_15c1f80);
    return true;
}

// @func 0x00401040
bool sub_0401040(Unk_DMenuItem* p,I32 msg)
{
    if (msg==4) GiveInGameStoreCurrency(g_15dd368,0,at<I32>(p,0x50));
    return true;
}

// @func 0x00401060
bool sub_0401060(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) SpendInGameStoreCurrency(g_15dd368,0,GetInGameStoreCurrencyAvailable(g_15dd368,0));
    return true;
}

// @func 0x004010a0
bool sub_04010a0(Unk_DMenuItem*,I32 msg)
{
    if (msg!=4)
        return true;
    auto* source=sub_03ecb60(g_15d5d40,0);
    auto* t=AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,g_151dc30.sub_09a02c0(),0,true);
    at<I32>(t,0x214)=-1;
    at<U8>(t,0x50e)=1;
    AssignTeamToNewMember(g_15d5d40,id(t));
    sub_03cbd90(g_15c3b60+0x68,t);
    at<U8>(t,0x511)=1;
    sub_0388330(t,0);
    at<I32>(t,0x1fc)=0;
    at<U8>(t,0x239)=1;
    at<U32>(t,0x300)=at<U32>(source,0x300);
    at<U8>(t,0x238)=at<U8>(source,0x238);
    at<U32>(t,0x234)=at<U32>(source,0x234);
    at<U64>(t,0x1f0)=at<U32>(source,0x1ec);
    at<U32>(t,0x1f8)=at<U32>(source,0x1f8);
    memcpy((U8*)t+0x520,(U8*)source+0x520,80);
    sub_03d80b0();
    sub_03d8360();
    at<U32>(t,0x270)=0;
    at<U8>(t,0x510)=at<U8>(t,0x512)=1;
    sub_07a0610(g_1524a70.field_48,false);
    sub_04343a0(t,nullptr);
    return true;
}

// @func 0x00401220
bool sub_0401220(Unk_DMenuItem* p,I32 msg)
{
    if (msg==4) sub_0438520(at<U32>(p,0x50),100000);
    return true;
}

// @func 0x00401240
bool sub_0401240(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) {
        U32 values[16];
        memcpy(values,g_10d5f80,64);
        sub_0416760(g_15debb0,1406,1000,values);
    }
    return true;
}

// External labels retain the original test account data outside the source.
// @func 0x00401290
bool sub_0401290(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) {
        extern const char g_10d5fc0[];
        Unk_NpId account;
        memcpy(&account,g_10d5fc0,13);
        g_1a92110.sub_0c0a9b0(1,&account,g_10d5fcd);
    }
    return true;
}

// @func 0x004012e0
bool sub_04012e0(Unk_DMenuItem* p,I32 msg)
{
    if (msg!=4)
        return false;
    auto* player=sub_03ecb60(g_15d5d40,0);
    if (!player)
        return false;
    int data=at<I32>(p,0x50);
    auto* config=g_15d38c0;
    U8 old=config[0x2338];
    // Q14: the index is computed before the first call [V 0x40134b].
    int index=data%128;
    sub_03eab30(config,1);
    at<I32>(config,0x2308)=index;
    sub_03ea8d0(config);
    sub_03ea4c0(config,(data/128)%8,data/1024);
    sub_03ea9a0(config);
    Unk_NetPlRecord28 record;
    sub_03e8200(&record,config,index,at<U32>(config,0x2304));
    sub_04393f0(id(player),&record);
    sub_03eab30(config,old);
    return true;
}

// @func 0x004013f0
void sub_04013f0(Unk_DMenu* menu)
{
    if (menu) {
        g_15dd2c8=menu;
        return;
    }
    menu=g_15dd2c8;
    if (!menu || sub_0a2d410(menu,1))
        return;
    toggle(menu,"Show Debug Traffic",0x9e);
    toggle(menu,"Disable Min Player Limit",0x90);
    number(menu,"Force Matchmaking Min Players",g_151f734+0x68,12);
    toggle(menu,"Unlock All Items",0xea);
    toggle(menu,"Force Random Connect Timeout",0xf5);

    auto* profile=makeMenu("Profile");
    attach(menu,"Profile...",profile);
    toggle(profile,"Show Net Stats",0xce);
    toggle(profile,"Show Net Missions",0xae);
    toggle(profile,"Earn Cash In Custom Games",0xc9);
    toggle(profile,"Unlock All Items",0xea);
    toggle(profile,"Reset Money After Three Games",0xca);
    command(profile,"Profile: Reset All",sub_0400f90);
    command(profile,"Give 1000 Upgrade Points",sub_0401040,1000);
    command(profile,"Clear Upgrade Points",sub_0401060);
    number(profile,"Force Rank",g_151f734+0x7c,60);

    auto* match=makeMenu("Matchmaking");
    attach(menu,"Matchmaking...",match);
    toggle(match,"Disable Min Player Limit",0x90);
    toggle(match,"Disable Max Player Limit",0x91);
    toggle(match,"Disable Matchmaking Timeout",0xb0);
    toggle(match,"Matchmaking Allow Back After Vote",0x78);
    separator(match);
    struct Choice { const char* text; I32 value; };
    static Choice teams[]={{"off",-1},{"heroes",0},{"villains",1},{nullptr,0}};
    auto* choice=item(0xc0);
    sub_0a29d30(choice,"Force Host Team",teams,sub_0a29e90,(U64)(g_151f734+0x60),0,0);
    sub_0a2dcc0(match,choice);
    toggle(match,"Allow Unbalanced Teams",0x5d);
    toggle(match,"Force Even Team Counts",0x93);
    number(match,"Force Matchmaking Min Players",g_151f734+0x68,12);
    toggle(match,"Force Show Matchmaking Vote",0x77);
    toggle(match,"Force Show EULA",0x76);
    number(match,"Force Max Coop Difficulty",g_151f734+0x88,4);

    auto* clan=makeMenu("Clan System");
    attach(menu,"Clan System...",clan);
    command(clan,"Execute Clan Day",sub_0400d90);
    number(clan,"Supplies Collected (1 day)",g_151f734+0xfc,1000,1,5);
    number(clan,"Parts Collected (1 day)",g_151f734+0x100,10000,100,1000);
    number(clan,"Mission Progress (1 day)",&g_15dd2c0,100,1,10);
    command(clan,"Progress Mission (1 unit)",sub_0400ee0,1);
    command(clan,"Progress Mission (5 unit)",sub_0400ee0,5);
    separator(clan);
    command(clan,"Initialize Clan",sub_0400d50);
    command(clan,"Print Clan Debug (out)",sub_0400d70);
    command(clan,"View End Game Clan Status Page**",sub_0400ea0);
    command(clan,"View Clan Roster",sub_0400ed0);
    toggle(clan,"Disable All Events",0xda);
    toggle(clan,"Force Clan Intro at startup",0xd7);
    number(clan,"Force Clan Event",g_151f734+0xdc,500,1,1);
    number(clan,"Force Story Event",g_151f734+0xe0,500,1,1);
    number(clan,"Force Mission Length",g_151f734+0xe4,10,1,1);
    command(clan,"Cancel current event/mission",sub_0400f30);
    toggle(clan,"Give all clan boosters",0xe9);
}

// @func 0x00401f70
void sub_0401f70(Unk_DMenu* parent)
{
    if (!parent)
        return;
    auto* root=makeMenu("Skins");
    attach(parent,"Skins...",root);
    number(root,"Team 0 Override",g_151f734+0xec,200,1,10,-1);
    number(root,"Team 1 Override",g_151f734+0xf0,200,1,10,-1);
    char text[128]={};
    auto* types=(const List*)LookupPointer(0xbd3bb3b9);
    if (!types)
        return;
    for (int i=0;i<types->count && i<128;++i) {
        auto* row=types->rows+i*0x70;
        snprintf(text,128,"%s...","");
        auto* type=makeMenu("");
        attach(root,text,type);
        const char* labels[]={"Hats","Masks","Helmets"};
        int offsets[]={0x18,0x20,0x30};
        for (int j=0;j<3;++j) {
            auto* ids=*(const List* const*)(row+offsets[j]);
            strncpy(text,labels[j],128);
            if (!ids || ids->count<=0)
                continue;
            auto* parts=(const List*)LookupPointerOrDefault(*(const U32*)ids->rows,nullptr);
            if (!parts || parts->count<=0)
                continue;
            auto* group=makeMenu(text);
            strcpy(text+strlen(text),"...");
            attach(type,text,group);
            for (int k=0;k<parts->count;++k)
                command(group,"",sub_04012e0,i+(j+2)*128+k*1024);
        }
    }
}

// @func 0x00402440
bool sub_0402440(Unk_DMenuItem* p,I32 msg)
{
    U32 index=at<U32>(p,0x50);
    bool value=sub_03bbf70(index);
    if (msg==7)
        sub_0a28a30(&g_172e1b0,value);
    else if (msg==4 || (msg==6 && sub_0be7470(g_172e3b8))) {
        value=msg==4 ? !value : sub_0be7bb0(g_172e3b8)!=0;
        sub_03bbf60(index,value);   // the target is a single ret in this build
    }
    return value;
}

// @func 0x004023a0
void sub_04023a0(Unk_DMenu* menu)
{
    if (!menu)
        return;
    auto* first=item();
    sub_0a29830(first,"Force no communication from session server",&g_16f12d0);
    sub_0a2dcc0(menu,first);
    for (U32 i=0;i<47;++i) {
        auto* p=item();
        sub_0a29930(p,sub_03bbf80(i),sub_0402440,i,0);
        sub_0a2dcc0(menu,p);
    }
}
