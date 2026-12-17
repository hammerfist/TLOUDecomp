// TU 69. Developer callbacks and menus. Camera-relative preview placement
// and horse movement controls. Keys and names from 0x1091674 onward.
#include "unk/game-object.h"
#include "unk/game-explosion.h"
#include "unk/level.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
extern U8 g_15ff120[],g_1575558[],g_1647990[],g_1512a80[],g_1519870[],g_156c460;
extern Locator g_172db10[];
extern U32 g_15198e0;
extern float g_1600ea8;
void sub_00d8950(void*) asm("_ZN15Unk_BodyManager5ClearEv");
void* sub_0aa82a0(U32);
Character* GetPlayer(I32);
Locator sub_074a020(I32);
const void* LookupPointer(U32);
struct Unk_DcHashTable;
const Unk_DcHashTable* sub_06bee00();
void sub_06573b0(Unk_DMenu*);
void sub_0a2b040(Unk_DMenuItem*,I32,I32);
void sub_0a2b0a0(Unk_DMenuItem*,I32,I32);
bool sub_0a31b00(Unk_DMenuItem*,I32);
bool sub_07a0260(const Unk_LevelMgr*,U32);
namespace {
template<class T> T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class R> R slot(void* p,int n) {return ((R(*)(void*))(*(void***)p)[n/8])(p);}
Unk_Vec4 forward69(const Locator& loc)
{
    auto q=(const float*)&loc.m_rot;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x));
}
Locator ahead69()
{
    auto loc=*g_172db10;
    auto f=forward69(loc);
    loc.m_pos=_mm_add_ps(loc.m_pos.m,_mm_add_ps(f.m,f.m));
    return loc;
}
void preview69(U32 id,const char* name)
{
    if(!sub_07a0260(Unk_GetLevelMgr(),id)) sub_07a05b0(Unk_GetLevelMgr(),name,true);
    auto loc=ahead69();
    const float* q=(const float*)&loc.m_rot;
    float s=__builtin_sinf(1.57079637f),c=__builtin_cosf(1.57079637f);
    float k=1/__builtin_sqrtf(s*s+c*c);
    loc.m_rot=_mm_setr_ps((c*q[0]-s*q[2])*k,(c*q[1]+s*q[3])*k,
                          (c*q[2]+s*q[0])*k,(c*q[3]-s*q[1])*k);
    Unk_SpawnInfo_14ed1f0 info(0x310f465e,nullptr,&loc);
    info.field_60=id;
    sub_0a80bb0(&info,nullptr);
}
Unk_DMenuItem* item(int size=0xa0) {return (Unk_DMenuItem*)operator new(size);}
Unk_DMenu* menu(const char* label)
{
    auto m=(Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(m,label,0,0);
    return m;
}
Unk_DMenuItem* link69(const char* name,Unk_DMenu* menu)
{
    auto it=item();
    sub_0a2cdc0(it,name,menu,nullptr,0);
    return it;
}
void sep(Unk_DMenu* m)
{
    auto it=item(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(m,it);
}
void slider(Unk_DMenu* m,const char* title,float* p,float limit)
{
    auto it=item(0xc8);
    sub_0a2b960(it,title,sub_0a2bbd0,8,"%.2f",p);
    at<float>(it,0xb0)=limit==100?0.1f:0.01f;
    at<float>(it,0xb4)=limit==100?1.f:0.1f;
    sub_0a2bc70(it,0,limit);
    sub_0a2dcc0(m,it);
}
}

// @func 0x00063b10
bool sub_0063b10(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) preview69(0x561269d7,"test-block-quartermeter");
    return true;
}

// @func 0x00063d30
bool sub_0063d30(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) preview69(0x7ea78fdc,"propane-tank");
    return true;
}

// @func 0x00063f50
bool sub_0063f50(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) {
        Unk_AllocContext ctx={8};
        PushAllocator(&ctx,"",0,"");
        slot<void>(g_15ff120,0x18);
        if(!at<U8>(g_156a488,0x2ea1)) slot<void>(g_15ff120+0x5f0,0x18);
        PopAllocator();
    }
    return true;
}

// @func 0x00063fc0
bool sub_0063fc0(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) {
        sub_07a05b0(Unk_GetLevelMgr(),"barrel-metal-river",true);
        auto loc=ahead69();
        Unk_SpawnInfo_14ed1f0 info(0x2b84816a,g_1769bb0.field_c0,&loc);
        sub_0a80bb0(&info,nullptr);
    }
    return false;
}

// @func 0x000640d0
bool sub_00640d0(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) sub_00d8950(g_1575558);
    return false;
}

// @func 0x000640f0
bool sub_00640f0(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) {
        auto view=sub_0aa82a0(0);
        auto f=at<__m128>(view,0x220);
        Unk_Vec4 pos(_mm_add_ps(_mm_add_ps(f,f),at<__m128>(view,0x230)));
        for(volatile U32 i=0;i<g_15198e0;i++) {
            Unk_ExplosionParams params;
            params.field_00=0xe74d0f3c;
            params.field_10=BoundFrame(pos,Unk_Binding());
            BoundFrame frame(pos,Unk_Binding());
            sub_00508d0(&params,&frame,false);
            pos=_mm_add_ps(pos.m,_mm_mul_ps(at<__m128>(view,0x220),_mm_set1_ps(1.5f)));
        }
    }
    return true;
}

// @func 0x00064320
bool sub_0064320(Unk_DMenuItem*,I32 msg)
{
    auto& flag=at<U8>(at<void*>(&g_1524a70,0x78),0xb4);
    if(msg==4) flag^=1;
    return flag!=0;
}

// @func 0x00064420
static bool sub_0064420(Unk_DMenuItem*,I32) {return false;}

// @func 0x00064430
bool sub_0064430(Unk_DMenuItem*,I32) {return true;}

// @func 0x00064350
Unk_DMenuItem* sub_0064350()
{
    auto m=menu("Spawn Weapon Sound");
    auto link=link69("Spawn Weapon Sound...",m);
    struct Table {I32 count; const U32* keys;};
    if(auto t=(const Table*)sub_06bee00()) {
        for(int i=0;i<t->count;i++) if(t->keys[i]) {
            auto it=item();
            sub_0a29930(it,"",sub_0064420,0,t->keys[i]);
            sub_0a2db80(m,it);
        }
    }
    return link;
}

// @func 0x00064440
void sub_0064440(Unk_DMenu* m,void* settings)
{
    const char* labels[]={"Min Speed","No Input Speed","Max Stick Speed","Max Gallop Speed",
                          "Spur Accel Time","No Input Accel","Stick Accel","Spur Accel","No Input Decel","Stop Decel"};
    for(int i=0;i<10;i++) slider(m,labels[i],(float*)settings+i+(i>=4),i==4?10:100);
    for(int i=0;i<2;i++) {
        auto it=item(0xc8);
        sub_0a2ae00(it,i?"Can Shoot":"Can Spur",sub_0a29e90,1,"%1d",(I32*)((U8*)settings+0x30+i),0);
        sub_0a2b040(it,0,1);
        sub_0a2b0a0(it,1,1);
        sub_0a2dcc0(m,it);
    }
}

// @func 0x00064a60
static bool sub_0064a60(Unk_DMenuItem*,I32 msg)
{
    if(msg!=4) return false;
    auto p=GetPlayer(0);
    if(!p || !slot<bool>(at<void*>(p,0x1180),0x30)) return false;
    slot<void>(p,0xab0);
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    loc.m_rot=sub_074a020(0).m_rot;
    p->sub_07cdd90(loc);
    slot<NdLocatableObject*>(at<void*>(p,0x1180),0x88)->sub_07cdd90(loc);
    auto horse=slot<void*>(at<void*>(p,0x1180),0x88);
    auto data=at<void*>(horse,0x698);
    at<Unk_Vec4>(data,0x120)=forward69(at<BoundFrame>(at<void*>(data,0xb8),0xd0).GetLocatorWs());
    return true;
}

// @func 0x000648c0
void sub_00648c0(Unk_DMenu* m)
{
    auto settings=LookupPointer(0x9cfdd9c9);
    sep(m);
    auto it=item();
    sub_0a29930(it,"Spawn Horse",sub_0064a60,0,0);
    sub_0a2dcc0(m,it);
    sep(m);
    auto child=menu("Standard Settings");
    sub_0064440(child,(void*)settings);
    sub_0a2dcc0(m,link69("Standard Move...",child));
    sep(m);
    slider(m,"Horse Spline Camera Assist",&g_1600ea8,1);
    sep(m);
    sub_06573b0(m);
}

// @func 0x00064bc0
void sub_0064bc0(Unk_DMenu* m)
{
    auto toggle=[&](const char* title,U8* ptr) {
        auto it=item();
        sub_0a29830(it,title,(bool*)ptr);
        sub_0a2dcc0(m,it);
    };
    toggle("Use Kernel Sync for Autosave Data",g_1647990+5);
    toggle("Validate Autosave Data",g_1647990+6);
    toggle("Sync Autosaves During Movies",g_1647990+7);
    sep(m);
    toggle("Enable OIT Assert",g_1512a80+0x6ec);
    toggle("Debug Difficulty",&g_156c460);
    auto choice=item(0xc0);
    sub_0a29d30(choice,"Difficulty Mode",g_1519870,sub_0a29e90,(U64)g_156a488+0x2f30,0,0);
    sub_0a2dcc0(m,choice);
    const char* titles[]={"VeryEasy","Easy","Normal","Hard","Survivor","Brutal"};
    for(int dlc=0;dlc<2;dlc++) {
        auto child=menu(dlc?"Completed Difficulties (SP DLC 1)":"Completed Difficulties");
        for(int i=0;i<6;i++) {
            auto it=item();
            // The final DLC item also targets the base-game mask [V final 0x20 mask in 0x64bc0].
            int offset=dlc && i!=5?0x34d8:0x34d4;
            sub_0a29930(it,titles[i],sub_0a31b00,(U64)g_156a488+offset,1u<<i);
            sub_0a2dcc0(child,it);
        }
        sub_0a2dcc0(m,link69(dlc?"Completed Difficulties (SP DLC 1)...":"Completed Difficulties...",child));
    }
}
