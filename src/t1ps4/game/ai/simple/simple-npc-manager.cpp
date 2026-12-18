// TU 117, game/ai/simple, 0xfccc0..0xff310, 26 functions. pending4.

#include "unk/simple-manager.h"
using namespace SimpleMgr;

alignas(16) U8 g_1575e50[0x1a0];
U32 g_1575e40;
alignas(16) U8 g_1575680[0xe0];
static const char file117[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-npc-manager.cpp";

// @func 0x000fccc0
void sub_00fccc0(void* p) {destroyCast117(job(p));}

// @func 0x000fccd0
void sub_00fccd0(void* p)
{
    initCast117(job(p));
    at<I32>(p,0)=-1;
    auto b=(U8*)p;
    memset(b+4,0,11);
    memset(b+0x10,0,7);
    b[0x18]=b[0x1a]=b[0x1b]=0;
    memset(b+0x1d,0,0x22);
    b[0x33]=b[0x3f]=1;
    b[0x40]=0;
}
// Q14: `add` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0xfcea0 and 0xfd000 each hold the full body).
template<bool add>
static void spline117(Unk_CatmullRom* spline)
{
    auto info=spline?at<void*>(spline,0x10):nullptr;
    if(!info || !(at<U8>(info,0x17)&0x40) || !at<U32>(info,0))return;
    auto entry=sub_07a3700(0x752a25be,at<I32>(info,0x18),at<Unk_ParamEntry*>(info,0x20));
    StringId32 zero=0;
    U32 id=entry?*sub_07a3830(entry,&zero):0;
    if(!id)return;
    U32 mask=GetNavGroupMaskFromSid(id);
    if(!mask)return;
    U32 count=sub_0785870(spline);
    for(U32 i=1;i<count;++i){
        auto a=sub_07855e0(spline,i-1);
        auto b=sub_07855e0(spline,i);
        if(!add)g_1575a50.sub_00fbc90(a,b,mask);
        else if(!g_1575a50.sub_00fbbb0(a,b,mask)){
            RECON_ASSERT(false,"false",file117,"OnAddSpline",0x117);
            break;
        }
    }
}

// @func 0x000fcea0
void sub_00fcea0(Unk_CatmullRom* spline,void*) {spline117<true>(spline);}

// @func 0x000fd000
void sub_00fd000(Unk_CatmullRom* spline,void*) {spline117<false>(spline);}

// @func 0x000fcd60
void sub_00fcd60(void*)
{
    sub_07be240(.3f,1,(Unk_PlayerJoypad*)g_1575680,2,0);
    sub_00ff8e0();
    U64 size=sub_0c7d010(0x6f);
    if(!size)return;
    Unk_AllocContext ctx={5};
    void* memory=sub_0c811e0(size,&ctx);
    RECON_ASSERTF(memory,"pMemory",file117,"Init",0xe2,"SimpleNpcManager::Init(): Something is wrong with the memory map.");
    AllocatorHeap heap;
    heap.sub_0c7ec20(memory,size);
    PushAllocator((Unk_Allocator*)&heap,"",0,"");
    sub_06df3e0(g_16155a0);
    sub_0782150(&g_1643670,sub_00fcea0,sub_00fd000,nullptr);
    PopAllocator();
}

// @func 0x000fd100
void sub_00fd100(void* p)
{
    if(sub_0935fa0(job(p)))sub_0935fc0(job(p));
    for(U32 i=0;i<512;i++)if(auto n=npc(i))sub_0a7f5b0((Process*)n);
    sub_06df430(g_16155a0);
}

// @func 0x000fd170
const char* sub_00fd170(U32 behavior)
{
    // Q14: the original switches on a signed enum (cmp 5; ja; movsxd), so the
    // U32 parameter of the shared declaration is switched on as int.
    switch (I32(behavior)) {
    case 0: return "idle";
    case 1: return "spline-move";
    case 2: return "spline-flock";
    case 3: return "flock-to-goal";
    case 4: return "chase";
    case 5: return "animate";
    default: return "<unknown behavior>";
    }
}

// @func 0x000fd190
U32 sub_00fd190(void*,Character* n,float a,float b) {return sub_06df500(g_16155a0,n,a,b);}

// @func 0x000fd1a0
void sub_00fd1a0(void*,Character* n,U32 index) {sub_06df7b0(g_16155a0,n,index);}

// @func 0x000fd1b0
I32 sub_00fd1b0(void*)
{
    I32 count=0;
    // Q14: Check the fixed slot limit after counting the current NPC.
    U32 i = 0;
    do {
        if (npc(i))
            ++count;
    } while (++i < 512);
    return count;
}

// @func 0x000fd210
Character* sub_00fd210(void*,U32 id)
{
    if(id==0xffb75566)return sub_0762560(sub_0761c10(),-1)?sub_00ed3e0(sub_0774bd0()):nullptr;
    sub_06df4b0(g_16155a0);
    Character* result=nullptr;
    for(U32 i=0;i<512;i++){
        auto n=sub_00ed3e0(sub_06df720(g_16155a0,i));
        if(n && at<U32>(n,0xa8)==id){result=n;break;}
    }
    sub_06df4f0(g_16155a0);
    return result;
}

// @func 0x000fd2f0
bool sub_00fd2f0(void*,Character* n,U32 index,float a,float b) {return sub_06dfbe0(g_16155a0,n,index,a,b);}

// @func 0x000fd300
Character* sub_00fd300(void*,U32 index) {return npc(index);}

// @func 0x000fd320
Character* sub_00fd320(void*,U32 index) {return sub_00ed3e0(sub_06df9b0(g_16155a0,index));}

// @func 0x000fd3e0
Character* sub_00fd3e0(void*,Character* self,float radius)
{
    if(!grid())return nullptr;
    auto pos=at<BoundFrame>(self,0xd0).GetLocatorWs().m_pos;
    auto faction=at<U8>(self,0x178);
    Unk_GridMemberBits bits={};
    grid()->GetMembersWithinRadiusWs(Unk_GridVec(pos.m),&bits,radius);
    float best=radius*radius;
    Character* result=nullptr;
    for(int w=0;w<8;w++){
        for(auto mask=bits.m_words[w];mask;mask&=mask-1){
            auto n=(Character*)sub_06df8e0(g_16155a0,w*64+__builtin_ctzll(mask));
            if(n==self || at<U32>(n,0x30)!=0x14b9c02 || sub_00f1e30(n))continue;
            if(!g_1645f10.sub_07ce550(faction,at<U8>(n,0x178)))continue;
            auto d=pos.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
            float sq=UnkV_Dot3(d,d)[0];
            if(sq<best){best=sq;result=n;}
        }
    }
    return result;
}

// @func 0x000fd670
bool sub_00fd670(void* p,const V* sphere)
{
    auto pos=sphere->m;
    pos[3]=1;
    for(int i=0;i<5;i++){
        auto dist=UnkV_Dot4(pos,at<V>(p,0x120+i*16).m)+_mm_set1_ps(sphere->m[3]);
        if(_mm_movemask_ps(dist))return false;
    }
    return true;
}

// @func 0x000fd780
void sub_00fd780(void* p)
{
    U32 count=0;
    for(U32 i=0;i<512;++i)if(auto n=npc(i))count+=rayCount117(caster(n));
    auto j=job(p);
    if(!count || at<U8>(p,4)){
        if(sub_0935fa0(j))sub_0935fc0(j);
        return;
    }
    openCast117(j,count,1,8,0x15,nullptr,0);
    U32 start=0;
    if(sub_0935fa0(j))for(U32 i=0;i<512;++i)if(auto n=npc(i))start=setupRay117(caster(n),j,start);
    sub_0935e50(j,"",0,"",start);
}

// @func 0x000fd950
void sub_00fd950(void* p)
{
    auto j=job(p);
    if(!sub_0935fa0(j))return;
    waitCast117(j);
    for(U32 i=0;i<512;++i)if(auto n=npc(i))finishRay117(caster(n),j);
    sub_0935fc0(j);
}

// @func 0x000fe010
bool sub_00fe010(Process* proc,void* stats)
{
    auto info=slot<void*>(proc,0x138);
    if(info && at<U32>(info,0x40)==0x14b9c02){
        ++at<U32>(stats,0);
        at<U64>(stats,0x18)+=slot<RelocatableHeapRecord*>(proc,0x38)->sub_0989c10();
    }
    return true;
}

// @func 0x000fe060
void sub_00fe060(void* p)
{
    sub_00fd950(p);
    if(!at<U8>(p,0x3c)){
        auto camera=(Unk_RenderCamera*)sub_0aa82a0(0);
        sub_0aa9e70(camera,&at<Unk_Vec4f>(p,0x120),nullptr);
        sub_0aa9900(camera,&at<Unk_Vec4f>(p,0x160),0);
        at<V>(p,0x180)=at<V>(camera,0x230);
        at<V>(p,0x190)=at<V>(camera,0x220);
    }
    if(at<U8>(p,0xe)){
        at<U8>(p,0xe)=0;
        if(auto n=sub_00ed3e0(sub_0a759e0(sub_0a73e90())))sub_00e71d0(sub_00eda50((Process*)n),at<I32>(p,0x10));
    }
}

// @func 0x000ff310
void sub_00ff310()
{
    g_1575e40=0;
    sub_00fccd0(g_1575e50);
}
static struct Init117 {
    Init117(){sub_00ff310();}
    ~Init117(){sub_00fccc0(g_1575e50);}
} init117;


// @func 0x000feca0
void sub_00feca0(void*,void* registry,SimpleGridHash* hash,void* out,U8 faction,I32 exclude,const V* pos,float radius)
{
    Unk_GridMemberBits bits={};
    hash->GetMembersWithinRadiusWs(Unk_GridVec(pos->m),&bits,radius);
    int count=0;
    for(int pass=0;pass<2;pass++){
        for(int w=0;w<8 && count<48;w++){
            for(auto mask=bits.m_words[w];mask && count<48;mask&=mask-1){
                int index=w*64+__builtin_ctzll(mask);
                if(index==exclude)continue;
                auto member=sub_06dfaa0(registry,index);
                bool hostile=faction!=0xff && g_1645f10.sub_07ce550(faction,at<U8>(member,0x18));
                if(hostile!=(pass==0))continue;
                auto delta=pos->m-at<V>(member,0x20).m;
                if(UnkV_Dot3(delta,delta)[0]<radius*radius && at<float>(member,0x48)>0){
                    memcpy((U8*)out+count*0x30,(U8*)member+0x20,0x2c);
                    ++count;
                }
            }
        }
        if(pass==0)at<I32>(out,0x900)=count;
        else at<I32>(out,0x904)=count-at<I32>(out,0x900);
    }
}

// @func 0x000fd340
void sub_00fd340(void*,void* out,Character* self,const V* pos,float radius)
{
    U64 context;
    if(grid())sub_00feca0(&context,g_16155a0,grid(),out,at<U8>(self,0x178),at<I32>(self,0x3bc),pos,radius);
}

// @func 0x000fd390
void sub_00fd390(void*,void* out,U8 faction,const V* pos,float radius)
{
    U64 context;
    if(grid())sub_00feca0(&context,g_16155a0,grid(),out,faction,g_15204e0,pos,radius);
}

template<class... Args> static void print117(const char* fmt,Args... args)
{
    sub_0c84610(2);
    sub_0c84640(fmt,args...);
}

// @func 0x000fda30
void sub_00fda30(void* p)
{
    auto b=(U8*)p;
    auto hash=grid();
    if(b[0x1a] || b[0x1b] || b[0x1c] || b[0x39]){
        for(U32 i=0;i<512;i++)if(auto n=npc(i))sub_00f8860(n);
    }
    sub_00fd780(p);
    const char* rule="----------------------------------------\n";
    if(b[0x18]){
        struct Stats {U32 count,visible,lod[4];U64 bytes;} stats={};
        if(b[7])sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xc0),sub_00fe010,&stats);
        else for(U32 i=0;i<512;++i)if(auto n=npc(i)){
            stats.bytes+=slot<RelocatableHeapRecord*>(n,0x38)->sub_0989c10();
            ++stats.count;
            if(at<U8>(n,0x3b8)&1)++stats.visible;
            auto anim=sub_07dcc00((NdGameObject*)n);
            U8 lod=at<U8>(at<void*>(anim,0x18),2);
            if(lod<4)++stats.lod[lod];
        }
        U32 cells[5]={};
        if(hash)sub_06df180();
        print117("-- Simple NPC Perf Stats ---------------\n");
        print117("Number of SNPCs     : %4u\n",stats.count);
        print117("  # In Frustum      : %4u (%.1f pct)\n",stats.visible,stats.count?100.f*stats.visible/stats.count:0.f);
        print117("  # Anim Disabled   : %4u\n",stats.lod[0]+stats.lod[1]);
        print117("  # Simple Anim     : %4u\n",stats.lod[2]);
        print117("  # Complex Anim    : %4u\n",stats.lod[3]);
        print117("Process Heap Memory : %6.1f kB (%.1f MB)\n",stats.bytes/1024.f,stats.bytes/1048576.f);
        if(stats.count)print117("Avg Memory / SNPC   : %6.1f kB\n",stats.bytes/1024.f/stats.count);
        else print117("Avg Memory / SNPC   : n/a\n");
        print117(rule);
        print117("Used Hash Buckets   : %4u / %u (%.1f pct)\n",cells[1],cells[0],100.f*cells[1]/cells[0]);
        print117("Total Cells Alloc'd : %4u\n",cells[2]);
        print117("Hash Link Depth     : %4u min / %u max / %.1f avg\n",cells[3],cells[4],.5f*(cells[3]+cells[4]));
        print117(rule);
    }
    if(hash && b[0x17])sub_06df170();
    if(b[0x19]){
        for(int pass=0;pass<2;++pass){
            print117(pass?"-- Other Registered Objects ------------\n":"-- Registered SNPCs --------------------\n");
            for(U32 i=0;i<512;i++){
                auto obj=sub_06df8e0(g_16155a0,i);
                if(obj && bool(sub_00ed3e0(obj))==!pass)print117("%3d: %s\n",i,slot<const char*>(obj,0x30));
            }
        }
        print117(rule);
    }
    if(hash && b[0x3a])if(auto first=sub_06df8e0(g_16155a0,0)){
        at<BoundFrame>(first,0xd0).GetLocatorWs();
        sub_06df1c0();
    }
    if(b[0x23])g_1575a50.sub_00fc1a0();
}

static void switch117(Unk_DMenu* menu,const char* label,bool* value)
{
    auto item=(Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(item,label,value);
    sub_0a2dcc0(menu,item);
}
static void number117(Unk_DMenu* menu,const char* label,I32* value,I32 low,I32 high)
{
    auto item=(Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuIntPair range={low,high},steps={1,5};
    sub_0a2aed0(item,label,value,&range,&steps);
    sub_0a2dcc0(menu,item);
}
static void separate117(Unk_DMenu* menu)
{
    auto item=(Unk_DMenuItem*)::operator new(0x90);
    sub_0a29510(item);
    sub_0a2dcc0(menu,item);
}
static void child117(Unk_DMenu* menu,const char* label,Unk_DMenu* child)
{
    auto item=(Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(item,label,child,nullptr,0);
    sub_0a2dcc0(menu,item);
}

// @func 0x000fe110
void sub_00fe110(Unk_DMenu* menu)
{
    bool* flags=(bool*)g_1575e50;
    number117(menu,"Number Simple NPC buckets",&g_1519ac8,1,10);
    switch117(menu,"Disallow Simple NPCs from Spawning",flags+0x5);
    switch117(menu,"Only Spawn Selected Simple Npc(s)",flags+0x6);
    number117(menu,"Max Simple NPCs to Spawn (-1 = all)",(I32*)flags,-1,100);
    switch117(menu,"Spawn Simple NPCs as NdSimpleObjects Instead",flags+0x7);
    switch117(menu,"Disable All Simple Npc Ray Casts",flags+0x4);
    switch117(menu,"Force Nav Poly Update",flags+0x9);
    switch117(menu,"Force Slow Nav Poly Update",flags+0xa);
    switch117(menu,"Force Grid Hash Update for Non-Flockers",flags+0xb);
    switch117(menu,"Disable All SNPC Gestures",flags+0xc);
    switch117(menu,"Disable All SNPC Collision",flags+0x15);
    switch117(menu,"HACK: Prevent Retargeting in Hometown",flags+0x16);
    switch117(menu,"Freeze Camera Frustum",flags+0x3c);
    switch117(menu,"Fake All Offscreen",flags+0x40);
    switch117(menu,"Enable Logging",flags+0x3d);
    switch117(menu,"Enable: Don't Animate When Offscreen",flags+0x3e);
    switch117(menu,"Enable: No Motion Blur When Offscreen",flags+0x3f);
    switch117(menu,"Enable Avoid Spawners for Flocking",flags+0x8);
    switch117(menu,"Disable Bumps",flags+0x37);
    switch117(menu,"Validate Grid Hash",flags+0x17);
    switch117(menu,"Debug Grid Hash Registration",&g_1615590);
    separate117(menu);
    auto show=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(show,"SNPC Show",0,0);
    switch117(show,"Show SNPCs' State",flags+0x1a);
    switch117(show,"Show Anim Overlays",flags+0x1b);
    switch117(show,"Show Registered SNPCs",flags+0x19);
    switch117(show,"Show Knowledge Rays",flags+0x1c);
    switch117(show,"Show Align Blending",flags+0x1d);
    switch117(show,"Show Obstacle Ellipse",flags+0x1e);
    switch117(show,"Show Spline Tracker",(bool*)g_1646234+0x14);
    switch117(show,"Show Current Nav Poly",flags+0x38);
    switch117(show,"Show Knowledge (Neighbors)",flags+0x20);
    switch117(show,"Show SNPCs' Grid Hash Cells",flags+0x39);
    switch117(show,"Show Entire Grid Hash",flags+0x3a);
    switch117(show,"Show Yaw",flags+0x1f);
    switch117(show,"Show Nav Mesh Probes",flags+0x21);
    switch117(show,"Show Nav Spline Edges",flags+0x23);
    switch117(show,"Show Current Avoid Edges",flags+0x22);
    switch117(show,"Show Adjust to Nav Mesh",flags+0x24);
    switch117(show,"Show Bump Detection",flags+0x25);
    switch117(show,"Show Camera Frustum",flags+0x3b);
    switch117(show,"Show Performance Stats",flags+0x18);
    child117(menu,"Show...",show);
    auto flock=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(flock,"SNPC Flocking",0,0);
    switch117(flock,"Show Steering for Spline Follow",flags+0x26);
    switch117(flock,"Show Steering for Spline Corridor",flags+0x27);
    switch117(flock,"Show Steering for Spline Mover",flags+0x28);
    switch117(flock,"Show Steering for Nav Mesh Edges",flags+0x2a);
    switch117(flock,"Show Steering for Nav Mesh Side Walls",flags+0x29);
    switch117(flock,"Show Steering for Dynamic Obstacles",flags+0x2c);
    switch117(flock,"Show Steering for Separation",flags+0x2b);
    switch117(flock,"Show Steering for Goal/Chase",flags+0x2d);
    switch117(flock,"Show TOTAL Steering",flags+0x2e);
    separate117(flock);
    switch117(flock,"Disable Steering for Spline Follow",flags+0x2f);
    switch117(flock,"Disable Steering for Spline Corridor",flags+0x30);
    switch117(flock,"Disable Steering for Spline Mover",flags+0x31);
    switch117(flock,"Disable Steering for Nav Mesh Edges",flags+0x32);
    switch117(flock,"Disable Steering for Nav Mesh Side Walls",flags+0x33);
    switch117(flock,"Disable Steering for Dynamic Obstacles",flags+0x35);
    switch117(flock,"Disable Steering for Separation",flags+0x34);
    switch117(flock,"Disable Steering for Goal/Chase",flags+0x36);
    child117(menu,"Flocking...",flock);
    separate117(menu);
    switch117(menu,"Force a Performance",flags+0xe);
    switch117(menu,"Allow Performances While Locked by Script",flags+0x14);
    switch117(menu,"Control Selected Simple Npc",flags+0xd);
}
