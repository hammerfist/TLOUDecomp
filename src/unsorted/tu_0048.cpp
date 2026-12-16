// TU 48. Actors and Process developer menus. Names from 0x108e28f
// onward. Registry enumeration and iterative bigsort at 0x41f70.
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/dmenu.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include "unk/process-handle.h"
#include "unk/corelib-memory.h"
#include <string.h>
extern U8 g_15dee08[],g_15d5d40[],g_1525ce8,g_1771579;
extern Unk_1568970 g_1568970;
void sub_0a307a0(Unk_1568970*,U8*);
void sub_03f9530(void*);
void sub_03f9580(void*);
bool sub_0418770(void*);
void sub_06490e0(I32);
void sub_0649590();
void sub_0a7a870(Unk_ProcessMgr*,U32);
void sub_0a7a8e0(Unk_ProcessMgr*,Process*,Unk_MsgOutput*,I32);
void sub_0a72cb0(void*,void*,int,int);
void sub_0a72c80();
bool sub_0bec120(TypeFactory*,U32);
I32 sub_0bec1b0(TypeFactory*,U32*,I32);
void* sub_0bec070(TypeFactory*,U32);
Unk_DMenuItem* sub_07a6c00(const char*,const char*);
Unk_DMenuItem* sub_07a7040(const char*);

// @func 0x000417e0
bool sub_00417e0(Unk_DMenuItem*,I32 msg)
{
    static Unk_ProcessHandle actor={};
    U32 id=0x26bfda30;
    if(msg==4) {
        auto p=actor.m_pRec?actor.m_pRec->m_pProcess:nullptr;
        if(p && actor.m_id && actor.m_id==p->field_8c) id=0x50f751fd;
        else if(*(I32*)((U8*)g_156a488+0x3224)) {
            Unk_SpawnInfo_14ed1f0 info(0xa980f3c7);
            *(void**)((U8*)&info+0x28)=*(void**)((U8*)g_156a488+0x3228);
            auto display=sub_0a80bb0(&info,nullptr);
            actor.m_pRec=display?display->m_pHandle:nullptr;
            actor.m_id=display?display->field_8c:0;
        }
    }
    Unk_BoxedValue ret,args[4]={};
    sub_0a71ca0(&ret,nullptr,0,id,actor.m_pRec,actor.m_id,args,args+1,args+2,args+3);
    return *(U8*)&ret!=0;
}
static bool actors48(I32 msg,bool reload)
{
    if(msg!=4) return false;
    if(g_15dee08[0x32]) {
        if(!sub_0418770(g_15dee08)) return false;
        sub_0a307a0(&g_1568970,0);
        sub_0a30870(&g_1568970,0);
        if(reload) sub_03f9580(g_15d5d40);
        else sub_03f9530(g_15d5d40);
    } else if(reload) sub_0649590();
    else sub_06490e0(2);
    return true;
}

// @func 0x00041a20
bool sub_0041a20(Unk_DMenuItem*,I32 msg) {return actors48(msg,false);}

// @func 0x00041a90
bool sub_0041a90(Unk_DMenuItem*,I32 msg) {return actors48(msg,true);}

// @func 0x00041b00
bool sub_0041b00(Unk_DMenuItem* item,I32 msg)
{
    if(msg==4) sub_0a7a870(&g_1769bb0,StringToStringId(*(const char**)((U8*)item+0x50),true));
    return true;
}

// @func 0x00042d10
bool sub_0042d10(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) sub_0a7a8e0(&g_1769bb0,g_1769bb0.field_a0,sub_0c845c0(1),0);
    return true;
}

// @func 0x00042d50
bool sub_0042d50(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) sub_0a72cb0(g_1769bb0.field_1c0,sub_0c845c0(1),0,0);
    return true;
}

// @func 0x00042d90
bool sub_0042d90(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) {sub_0c845c0(1);sub_0a72c80();}
    return true;
}

// @func 0x00042dd0
const char* sub_0042dd0(const Unk_DMenuItem*) {return "Debug: Validate Pointers On Relocate";}
static void sort48(const char** names,int n)
{
    if(n<2) return;
    ScopedTempAllocator temp("",0,"");
    auto stack=new I32[2*n];
    I32 top=0,lo=0,hi=n-1;
    auto swap=[](const char*& a,const char*& b) {auto t=a;a=b;b=t;};
    for(;;) {
        if(hi-lo<7) {
            for(int i=lo+1;i<=hi;i++) {
                auto name=names[i];
                int j=i;
                while(j>0 && strcmp(names[j-1],name)>0) {names[j]=names[j-1];j--;}
                names[j]=name;
            }
            if(!top) break;
            hi=stack[--top];lo=stack[--top];
        } else {
            swap(names[(lo+hi)/2],names[lo+1]);
            if(strcmp(names[lo],names[hi])>0) swap(names[lo],names[hi]);
            if(strcmp(names[lo+1],names[hi])>0) swap(names[lo+1],names[hi]);
            if(strcmp(names[lo],names[lo+1])>0) swap(names[lo],names[lo+1]);
            I32 i=lo+1,j=hi;
            auto pivot=names[i];
            for(;;) {
                do ++i; while(i<=j && strcmp(names[i],pivot)<0);
                do --j; while(j>=i && strcmp(names[j],pivot)>0);
                if(j<i) break;
                swap(names[i],names[j]);
            }
            names[lo+1]=names[j];names[j]=pivot;
            // The bound is the stack size in bytes (n*8), compared against an entry index, as in the original.
            RECON_ASSERT(top+2<=n*8,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",79);
            if(hi-i+1>=j-lo) {stack[top++]=i;stack[top++]=hi;hi=j-1;}
            else {stack[top++]=lo;stack[top++]=j-1;lo=i;}
        }
    }
}

// @func 0x00041b30
void sub_0041b30(Unk_DMenu* root)
{
    auto menu=[](const char* title) {
        auto m=(Unk_DMenu*)operator new(0xb0);
        sub_0a2d900(m,title,0,0);
        return m;
    };
    auto item=[](int size) {return (Unk_DMenuItem*)operator new(size);};
    auto m=menu("Actors");
    auto add=[&](Unk_DMenuItem* it) {sub_0a2dcc0(m,it);};
    auto sep=[&]() {auto it=item(0x90);sub_0a29510(it);add(it);};
    auto action=[&](const char* name,Unk_DMenuCallback fn,U64 data=0) {
        auto it=item(0xa0);sub_0a2c830(it,name,fn,data,0);add(it);
    };
    auto toggle=[&](const char* name,void* data) {
        auto it=item(0xa0);sub_0a29830(it,name,(bool*)data);add(it);
    };
    auto check=[&](const char* name,Unk_DMenuCallback fn,U64 data) {
        auto it=item(0xa0);sub_0a29930(it,name,fn,data,0);add(it);
    };
    auto link=[&](Unk_DMenu* parent,const char* name) {
        auto it=item(0xa0);sub_0a2cdc0(it,name,m,nullptr,0);sub_0a2dcc0(parent,it);
    };
    auto mgr=(U8*)&g_1769bb0;
    auto level=[](int n) {return (U8*)Unk_GetLevelMgr()+n;};
    auto heap=[]() {return (U8*)g_1769bb0.field_1c0;};
    action("Reset Actors",sub_0041a20);
    action("Reload Actors",sub_0041a90);
    check("Auto-spawn Actors",sub_0a31880,(U64)level(0x85261));
    check("Spawn Actors",sub_0a31880,(U64)level(0x85260));
    toggle("Show Editor Prototypes",level(0x85263));
    sep();
    toggle("Show Spawners",level(0x85264));
    toggle("Show Treasures",level(0x85265));
    toggle("Show Spawners Parented",level(0x85266));
    toggle("Show Spawner Errors",level(0x85267));
    toggle("Show Processes",mgr+1);
    sep();
    add(sub_07a6c00("Select Spawner By Name...","Select Spawner"));
    add(sub_07a7040("Deselect All Spawners"));
    sep();
    check("Control display actor",sub_00417e0,0);
    link(root,"Actors...");
    auto process=menu("Process");
    m=menu("Kill Processes By Type");
    const char* common[]={"Npc","CutScene","ParticleSpawner","NdParticleTracker","NdSimpleObject","ProcessWeapon","WeaponPickup"};
    for(auto name:common)
        if(sub_0bec120(&g_1a89ce8,StringToStringId(name,true))) action(name,sub_0041b00,(U64)name);
    sep();
    U32 ids[1000];
    const char* names[1000];
    int n=sub_0bec1b0(&g_1a89ce8,ids,1000);
    for(int i=0;i<n;i++) names[i]=(const char*)sub_0bec070(&g_1a89ce8,ids[i]);
    sort48(names,n);
    for(int i=0;i<n;i++) action(names[i],sub_0041b00,(U64)names[i]);
    link(process,"Kill Processes By Type...");
    m=process;
    toggle("Show Processes (3D)",mgr+0x1);
    toggle("Show Process Heap",heap()+0xe8);
    toggle("Select Process In Heap",heap()+0xf6);
    toggle("Select Process by Debug Sel.",heap()+0xf7);
    toggle("Zoom Process Heap",heap()+0xea);
    auto zoom=item(0xc8);
    sub_0a2ae00(zoom,"Zoomed Pages/Pixel",sub_0a29e90,16,"%d",(I32*)(heap()+0xe0),0);
    add(zoom);
    sep();
    action("Print Process Tree (out)",sub_0042d10);
    toggle("Print Process Tree (con)",mgr+0x0);
    action("Print Process List (out)",sub_0042d50);
    toggle("Print Process List (con)",heap()+0xf4);
    toggle("Print Process Art Groups",&g_1525ce8);
    sep();
    toggle("Spawn Process Errors",mgr+0x6);
    action("Print Selected Proc Memory Map (out)",sub_0042d90);
    toggle("Print Selected Proc Memory Map (con)",heap()+0xf5);
    toggle("Dump Process Allocations (User11)",mgr+0x5);
    sep();
    toggle("Process Heap Relocation Enabled",heap()+0xf3);
    toggle("Enable Process Heap Relocation Debug",heap()+0xed);
    toggle("Debug: Relocate Every Frame",heap()+0xf1);
    toggle("Debug: Scan for Process Droppings (SLOW)",mgr+0x2);
    toggle("Debug: Relocate Up/Down Once",heap()+0xee);
    toggle("Debug: Profile Relocating Up/Down",heap()+0xef);
    toggle("Debug: Relocate Selected Block",heap()+0xf0);
    toggle("Debug: Use Old Collapse Algo",heap()+0xf8);
    toggle("Enable Critical Section Lock Assert",mgr+0x10);
    toggle("Enable Process Access Trap",&g_1771579);
    sep();
    toggle("Disable Snapshot Init Check",mgr+0xd);
    toggle("Force Refresh All Snapshots",mgr+0xe);
    toggle("Show Snapshot Refresh Counts",mgr+0xf);
    sep();
    toggle("Print Parallel Update Access Trap",&g_177157c);
    toggle("Assert Parallel Update Access Trap",&g_177157b);
    toggle("Stall Process Dereferences",&g_177157d);
    sep();
    auto text=item(0x98);
    sub_0a29600(text,sub_0042dd0,0xffffc0c0,nullptr);
    add(text);
    toggle("Debug: Use Process Tree Traversal",mgr+0x7);
    toggle("Debug: Use Process Tree Prefetch",mgr+0x8);
    toggle("Debug: Use Process Tree Prefetch2",mgr+0x9);
    sep();
    toggle("Show Queued Event Stats",mgr+0x4);
    link(root,"Process...");
}
