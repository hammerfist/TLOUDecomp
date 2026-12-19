// TU 741, 0x0746d60..0x074f553, 101 functions.
// shared/src/gamelib/camera/camera-manager.cpp
#include "unk/camera-recon.h"
using namespace Unk_Cam;
#include "unk/msg.h"
#include "unk/render.h"

using Mgr=Unk_CameraManager;
using Request=Unk_CameraRequest;
using Start=Unk_CameraStartInfo;
using Loc=Unk_CameraLocation;
using Ref=Unk_CameraConfigRef;
using Blend=Unk_CameraBlend;
using Handle=Unk_ProcessHandle;
using View=Unk_CameraFinalView;
class Unk_CameraFinal { public: void Init(); void SetVelocity(const __m128*); void SetForceFlag(bool); };
void sub_0a25050(void*,const Loc*,float,float,float,float);
bool sub_0aaa8a0(const Unk_RenderCamera*,const Unk_Vec4f*);
void sub_07fde00(Unk_07fde00*,U32,bool);
void sub_0955f10(void*,I32);
void* operator new[](size_t);
extern Unk_149c610* g_1637a70;
extern Handle g_1637a80[2];
extern U8 g_1637a78,g_1637a79,g_1637a7a,g_162d0a8;
extern Unk_TypeRecord g_1637aa0,g_1637b50;
extern Unk_StateRecord g_1637b30;
extern Unk_CameraConfig g_162d080;
extern const char* g_14d9d30[4];

class CameraManager : public Process {
public:
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        void Enter() override;
        void Update() override;
        void Tick(Mgr*);
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    CameraManager();
    ~CameraManager() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    ProcessSnapshot* vf_170() override;
    void RefreshSnapshot(ProcessSnapshot*) override;
    virtual Loc vf_180(const Mgr*,const Loc&);
    virtual Loc vf_188(const Mgr*,const Loc&);
    U8 data[0x2e0-0xc8];
};
static_assert(sizeof(CameraManager)==0x2e0,"pool size");
class CameraManagerSnapshot : public ProcessSnapshot {
public:
    CameraManagerSnapshot(Process* p) : ProcessSnapshot(p,StringToStringId("CameraManagerSnapshot",true)) {}
    Locator loc;
};
namespace ManagerInternals {
struct Link { Link *next,*prev; };
struct Pool: Link { U8* storage; U32 count,pad; Link free; };
inline Pool*& cameras(Mgr* m) { return at<Pool*>(m,0xc8); }
inline Pool*& requests(Mgr* m) { return at<Pool*>(m,0x2c0); }
inline I32 screen(Mgr* m) { return at<I32>(m,0xec); }
inline Loc& location(Mgr* m) { return at<Loc>(m,0x120); }
inline Request* current(Mgr* m) { return &at<Request>(m,0x1e0); }
inline CameraControl* camera(Link* node) { return (CameraControl*)Unk_ProcessFromHandle(at<Handle>(node,0x10)); }
inline Start& start(Request* p) { return at<Start>(p,0x40); }
inline Blend& blend(Request* p) { return at<Blend>(p,0x1c); }
inline void detach(Link* p) {
    p->next->prev=p->prev;
    p->prev->next=p->next;
    p->next=p->prev=nullptr;
}
inline void before(Link* root,Link* p) {
    p->prev=root->prev; p->next=root;
    root->prev=p;
    p->prev->next=p;
}
inline void recycle(Pool* pool,Link* p) {
    detach(p);
    before(&pool->free,p);
}
inline void initRequest(Request* p) {
    at<Link>(p,0)={};
    p->m_pConfig=&g_16378d0;
    new(&blend(p)) Blend;
    at<Handle>(p,0x28)={};
    new(&start(p)) Start;
}
inline Pool* makePool(int count,int stride) {
    Pool* pool=new Pool;
    pool->prev=pool->next=pool;
    pool->count=count;
    pool->free.next=pool->free.prev=&pool->free;
    pool->storage=(U8*)operator new[](stride*count);
    for (int i=0;i<count;i++) {
        auto* p=(Link*)(pool->storage+i*stride);
        if (stride==0xe0) initRequest((Request*)p);
        else if (stride==0x20) at<Handle>(p,0x10)={};
        before(&pool->free,p);
    }
    return pool;
}
// Q14: Compare byte pointers so the upper bound is checked before the null test.
template<class T> void shift(T*& p,I64 delta,uintptr_t lo,uintptr_t hi) {
    U8* q=(U8*)p;
    if (q>=(U8*)lo && q && q<(U8*)hi) p=(T*)(q+delta);
}
inline void relocateList(Link* root,I64 delta,uintptr_t lo,uintptr_t hi) {
    // Q14: Skip null lists and walk the original next links up to the sentinel.
    Link* p=root->next;
    if (!p) return;
    while (p!=root) {
        Link* next=p->next;
        shift(p->next,delta,lo,hi);
        shift(p->prev,delta,lo,hi);
        p=next;
    }
    // Q14: Relocate both sentinel links after processing its members.
    shift(root->next,delta,lo,hi);
    shift(root->prev,delta,lo,hi);
}
inline CameraManagerSnapshot* checked(ProcessSnapshot* p) {
    if (!p) return nullptr;
    U32 bit=at<U32>(&g_1637b50,0x14);
    U64 word=at<U64>(at<void*>(p,8),0x20+(bit>>6)*8);
    return word&(1ull<<(bit&63))?(CameraManagerSnapshot*)p:nullptr;
}
const char file[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/camera/camera-manager.cpp";
}
using namespace ManagerInternals;
void sub_074f0d0(Pool*,I64,uintptr_t,uintptr_t);
void sub_074f1f0(Pool*,I64,uintptr_t,uintptr_t);
void sub_074f310(Pool*,I64,uintptr_t,uintptr_t);
void sub_074d750(Mgr*);

U32 sub_0aa9e70(const Unk_RenderCamera*,Unk_Vec4f*,const void*);
void sub_0aa9900(const Unk_RenderCamera*,Unk_Vec4f*,float);
Unk_Vec4 sub_0aaaf30(const Unk_RenderCamera*,const Unk_Vec4f*);
void* sub_0bec070(TypeFactory*,U32);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
struct Unk_c6acc0_out;
bool sub_0c6acc0(Unk_c6acc0_out*);
void sub_0956510(void*);
void sub_0749720(Mgr*,CameraControl*,I32,Blend*);
void sub_0a44aa0(Unk_Joypad*,bool,U32);
extern Unk_CameraConfig g_162cfd0;
extern void* const g_1512b40;
CameraControl* ReapPersistentCameraRequests(Mgr*,const Blend*);
inline __m128 camCross(__m128 a,__m128 b) {
    return _mm_permute_ps(_mm_permute_ps(a,9)*b-a*_mm_permute_ps(b,9),9);
}
inline __m128 camRotate(__m128 q,__m128 v) {
    __m128 u=camCross(q,v);
    __m128 t=u*UnkV_Splat3(q)+camCross(q,u);
    return v+t+t;
}
inline Link* take(Pool* pool) {
    Link* n=pool->free.next;
    if (n==&pool->free) return nullptr;
    detach(n);
    return n;
}
inline Process* valid(const Handle& h) {
    if (!h.m_pRec || !h.m_id) return nullptr;
    Process* p=at<Process*>(h.m_pRec,8);
    return p && p->field_8c==h.m_id?p:nullptr;
}

// @func 0x00746d60 sym=_ZL25CameraManager_TypeFactoryPvS_
__attribute__((used)) static void* CameraManager_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x2e0);
    return new(mem) CameraManager;
}

// @func 0x00746ed0
const char* sub_0746ed0(const I32* p)
{
    const I64 i=*p;
    if ((U64)i<4) return g_14d9d30[i];
    return nullptr;
}

// @func 0x00746ef0
void sub_0746ef0(Request* p)
{
    p->m_pConfig=&g_16378d0;
    at<U32>(p,0x18)=0;
    new(&blend(p)) Blend;
    at<Handle>(p,0x28).m_pRec=nullptr;
    at<Handle>(p,0x28).m_id=0;
    at<U16>(p,0x38)=0;
}

// @func 0x00746f30
void sub_0746f30(Request* p,Ref config,U32 priority,const Blend* b,const Start* info,Process* target)
{
    sub_0746ef0(p);
    at<U8>(p,0x38)=1;
    p->m_pConfig=config.m_p;
    at<U32>(p,0x18)=priority;
    RECON_ASSERTF(config.m_p!=&g_16378d0,"cameraId != kCameraNone",file,"Init",0x70,"Attempt to request kCameraNone");
    blend(p)=*b;
    if (!info) info=config.m_p->m_pDefault;
    memset(&start(p),0,0xa0);
    memcpy(&start(p),info,config.m_p->m_size);
    if (!resolve(start(p).m_hTarget)) assign(start(p).m_hTarget,target);
}

// @func 0x007470f0
void sub_07470f0(Request* p,Ref config,const Start* info)
{
    Blend b=blend(p);
    sub_0746f30(p,config,at<U32>(p,0x18),&b,info,resolve(start(p).m_hTarget));
}

// @func 0x007471c0
U32 sub_07471c0(const Request* p)
{
    return p->field_40?p->field_40:p->m_pConfig->m_kind.m_value;
}

// @func 0x007471d0
I32 sub_07471d0(const Request* p)
{
    return p->m_pConfig->m_priority.m_value;
}

// @func 0x007471e0
void sub_07471e0()
{
    RECON_ASSERTF(sub_0a26d60()<=0xa0,"CameraConfig::GetMaxStartInfoSize() <= sizeof(CameraStartInfoStorage)",file,"Init",0xab,"A derived class of CameraStartInfo is too big (%u bytes) -- please increase sizeof(CameraStartInfoStorage).\n",sub_0a26d60());
    for (int i=0;i<2;i++) {
        Unk_SpawnInfo_14ed1f0 spawn(0xe2fb13e6,at<Process*>(&g_1769bb0,0x100),nullptr);
        spawn.field_80=i;
        at<U8>(&spawn,0x48)|=1;
        Process* p=sub_0a80bb0(&spawn,nullptr);
        if (p) {
            const Handle h={p->m_pHandle,p->field_8c};
            g_1637a80[i]=h;
            if (g_1637a70) g_1637a70->vf_00((Mgr*)p);
        } else g_1637a80[i]={};
    }
}

// @func 0x007473a0
void sub_07473a0()
{
    for (int i=0;i<2;i++) if (Mgr* m=GetPtr(i)) {
        if (g_1637a70) g_1637a70->vf_08(m);
        ((Process*)m)->vf_50();
    }
}

// @func 0x00747420
Mgr* GetPtr(I32 index)
{
    RECON_ASSERT((U32)index<2,"index >= 0 && index < kNumScreens",file,"GetPtr",0x153);
    return (Mgr*)Unk_ProcessFromHandle(g_1637a80[index]);
}

// @func 0x007474f0
CameraManager::CameraManager()
{
    auto* m=(Mgr*)this;
    new(&location(m)) Loc;
    at<Handle>(m,0x1d0)={};
    initRequest(current(m));
    at<U32>(m,0xe8)=0;
    g_1637a79=g_1637a7a=0;
    vec(m,0x1b0)=_mm_setzero_ps();
    vec(m,0x1c0)=W();
    at<U8>(m,0x115)=0;
    at<void*>(m,0xf8)=nullptr;
    memset((U8*)m+0xc8,0,0x20);
    memset((U8*)m+0x2c8,0,0x10);
}

// @func 0x00747640 sym=_ZN13CameraManagerD2Ev
// @func 0x00747650 sym=_ZN13CameraManagerD0Ev
CameraManager::~CameraManager() {}

// @func 0x00747670
I32 CameraManager::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto* m=(Mgr*)this;
    I32 s=at<I32>(m,0xec)=at<I32>(info,0x80);
    View* v=at<View*>(m,0xd8)=&g_172db10[s];
    ((Unk_CameraFinal*)v)->Init();
    View* second=at<View*>(m,0xe0)=s?nullptr:g_172db10+1;
    if (second) ((Unk_CameraFinal*)second)->Init();
    auto* clock=(U8*)g_1524a70.field_18+0x1b0;
    clock[8]|=1;
    at<void*>(m,0xb0)=clock;
    at<U32>(m,0x40)=(at<U32>(m,0x40)&0xfff9ffff)|0x40000;
    at<U32>(m,0xf0)=0;
    auto* b=(Unk_07fde00*)operator new(0x40);
    sub_07fde00(b,0x7f9f90df,true);
    at<Unk_07fde00*>(m,0xf8)=b;
    U8 on=1,off=0;
    sub_0bcb980(&g_1637a78,&on);
    sub_0bcb980(&g_162d0a8,&off);
    cameras(m)=makePool(32,0x20);
    at<Pool*>(m,0xd0)=makePool(8,0x18);
    requests(m)=makePool(20,0xe0);
    memset((U8*)m+0x100,0,16);
    at<U32>(m,0x110)=0x1000000;
    at<U8>(m,0x114)=0;
    location(m)=Loc(v->m_loc,v->m_fov);
    at<Locator>(m,0x170)=location(m).m_loc;
    sub_0746ef0(current(m));
    void* p=operator new(0x120);
    sub_0955f10(p,s);
    at<void*>(m,0x2d8)=p;
    return Process::vf_60(info);
}

// @func 0x00747d80
void CameraManager::vf_10(I64 delta,uintptr_t lo,uintptr_t hi)
{
    // Q14: Shift each pool pointer after the call using the same byte range checks as the links.
    auto& a=at<Pool*>(this,0xc8);
    auto& b=at<Pool*>(this,0xd0);
    auto& c=at<Pool*>(this,0x2c0);
    if (a) { sub_074f0d0(a,delta,lo,hi); shift(a,delta,lo,hi); }
    if (b) { sub_074f1f0(b,delta,lo,hi); shift(b,delta,lo,hi); }
    if (c) { sub_074f310(c,delta,lo,hi); shift(c,delta,lo,hi); }
    auto& p=at<void*>(this,0xf8);
    if (p) {
        at<void(*)(void*,I64,uintptr_t,uintptr_t)>(*(void**)p,0)(p,delta,lo,hi);
        shift(p,delta,lo,hi);
    }
    shift(at<void*>(this,0x2d8),delta,lo,hi);
    Process::vf_10(delta,lo,hi);
}

// @func 0x00747ec0
ProcessSnapshot* CameraManager::vf_170()
{
    return (ProcessSnapshot*)sub_0bebbc0(&g_1637b50,this,nullptr);
}

// @func 0x00747ee0
CameraManagerSnapshot* sub_0747ee0(Process* owner)
{
    return (CameraManagerSnapshot*)sub_0bebbc0(&g_1637b50,owner,nullptr);
}

// @func 0x00747f00
void CameraManager::RefreshSnapshot(ProcessSnapshot* p)
{
    Process::RefreshSnapshot(p);
    checked(p)->loc=location((Mgr*)this).m_loc;
}

// @func 0x00747fb0
// Q14: Spell out the type check to match the return sequence.
CameraManagerSnapshot* sub_0747fb0(ProcessSnapshot* p)
{
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, &g_1637b50)) return nullptr;
    return (CameraManagerSnapshot*)p;
}

// @func 0x00747ff0
void sub_0747ff0(Unk_149c610* cb) { g_1637a70=cb; }

// @func 0x00748000
Handle sub_0748000(I32 index)
{
    RECON_ASSERT((U32)index<2,"index >= 0 && index < kNumScreens",file,"GetHandle",0x14b);
    return g_1637a80[index];
}

// @func 0x00748060
Mgr* sub_0748060(I32 index)
{
    Mgr* m=GetPtr(index);
    RECON_ASSERT(m,"pMgr != NULL",file,"Get",0x15d);
    return m;
}

static Unk_RenderCamera* projection(Mgr* m,U8* temp)
{
    auto* a=sub_0748420(m,false);
    auto* b=sub_0748420(m,true);
    auto* v=(Unk_RenderCamera*)sub_0aa82a0(screen(m));
    if (!a || a==b) return v;
    at<U32>(temp,0x290)=0x7f7fffff;
    at<U32>(temp,0x294)=0;
    vec(temp,0x2a0)=_mm_setr_ps(1,1,0,0);
    temp[0x2b0]=temp[0x2b1]=temp[0x2b3]=temp[0x2b4]=temp[0x2b6]=0;
    temp[0x2b5]=1;
    _mm_storeu_ps((float*)(temp+0x2b8),_mm_setr_ps(-1,-1,1,1));
    sub_0a25050(temp,&location(m),fl(v,0x240),fl(v,0x24c),fl(g_181a770,0x20),fl(g_181a770,0x488));
    return (Unk_RenderCamera*)(temp+0x40);
}

// @func 0x00748160
bool sub_0748160(I32 index,const Unk_Vec4* pos,float radius)
{
    alignas(16) U8 temp[0x2e0];
    __m128 sphere=_mm_blend_ps(_mm_set1_ps(radius),vec(pos,0),7);
    return sub_0aaa8a0(projection(sub_0748060(index),temp),(const Unk_Vec4f*)&sphere);
}

// @func 0x00748420
CameraControl* sub_0748420(Mgr* m,bool flag)
{
    auto* root=cameras(m);
    for (auto* p=root->prev;p!=root;p=p->prev) if (auto* c=camera(p)) {
        int k=c->field_120;
        if (k!=1 && (flag || (k!=3 && k!=4))) return c;
    }
    return nullptr;
}

// @func 0x007485b0
Unk_RenderCamera sub_07485b0(Mgr* m)
{
    alignas(16) U8 temp[0x2e0];
    return *projection(m,temp);
}

// @func 0x00748de0
Unk_Vec4 sub_0748de0(I32 index,const Unk_Vec4* pos,float radius)
{
    Unk_RenderCamera view=sub_07485b0(sub_0748060(index));
    __m128 center=vec(pos,0);
    __m128 sphere=_mm_blend_ps(_mm_set1_ps(radius),center,7);
    if (!sub_0aaa8a0(&view,(const Unk_Vec4f*)&sphere)) {
        alignas(16) Unk_Vec4f planes[6];
        sub_0aa9e70(&view,planes,nullptr);
        sub_0aa9900(&view,planes+4,0);
        for (int i=0;i<5;i++) {
            __m128 n=_mm_permute_ps(vec(planes+i,0),0x64);
            __m128 delta=center-(vec(&view,0x230)+n*_mm_set1_ps(radius));
            __m128 d=UnkV_Dot3(delta,n);
            if (!UnkV_AllTrue(_mm_cmple_ps(_mm_setzero_ps(),d))) center-=d*n;
        }
    }
    return *(Unk_Vec4*)&center;
}

// @func 0x00749040
Unk_Vec4 sub_0749040(I32 index,const Unk_Vec4f* pos)
{
    alignas(16) U8 temp[0x2e0];
    return sub_0aaaf30(projection(sub_0748060(index),temp),pos);
}

// @func 0x00749300
CameraControl* sub_0749300(I32 index,U32 type)
{
    auto* m=sub_0748060(index);
    struct Spawn : Unk_SpawnInfo_14ed1f0 {
        U32 screen;
        Spawn(U32 t):Unk_SpawnInfo_14ed1f0(t,nullptr,nullptr,nullptr) {}
    } spawn(type);
    at<Mgr*>(&spawn,0x10)=m;
    spawn.screen=index;
    auto* c=(CameraControl*)sub_0a80bb0(&spawn,nullptr);
    auto* name=(const char*)sub_0bec070(&g_1a89ce8,type);
    if (!c) {
        sub_0c84610(6);
        sub_0c84a70("Failed to spawn camera -- out of process heap memory (cam type %s)\n",name);
    }
    return c;
}

// @func 0x007493d0
void sub_07493d0(Mgr* m,void* table,void* scene)
{
    auto* pool=at<Pool*>(m,0xd0);
    Link* n=take(pool);
    if (!n) {
        sub_0c84c70(6,"Ran out of scene camera tables in camera manager!!!\n");
        return;
    }
    at<void*>(n,0x10)=table;
    before(pool,n);
    for (int i=0;i<at<I32>(table,0);i++) {
        U8* p=at<U8*>(table,8)+i*0x48;
        auto* name=at<const char*>(p,0);
        if (!name || !strstr(name,"_cam_start_")) continue;
        __m128 offset=_mm_setr_ps(fl(p,8),fl(p,12),fl(p,16),fl(p,12));
        __m128 direction=_mm_setr_ps(fl(p,20),fl(p,24),fl(p,28),fl(p,24));
        U8* loc=(U8*)scene+0x20;
        __m128 q=W();
        if (auto* object=at<U8*>(scene,0x1b0)) {
            alignas(64) U8 job[0x80];
            bool worker=sub_0c6acc0((Unk_c6acc0_out*)job);
            loc=object+(worker && (job[0x38]&0x80)?0xb0:0x90);
            q=vec(loc,16);
        }
        vec(m,0x1b0)=vec(loc,0)+camRotate(q,offset);
        vec(m,0x1c0)=vec(m,0x1b0)+direction*UnkV_RsqrtNR(UnkV_Dot3(direction,direction))*_mm_set1_ps(10);
    }
}

// @func 0x00749650
void sub_0749650(Mgr* m,void* table)
{
    auto* pool=at<Pool*>(m,0xd0);
    for (auto* n=pool->next;n!=pool;n=n->next)
        if (at<void*>(n,0x10)==table) { recycle(pool,n); return; }
}

// @func 0x007496b0
Process* sub_07496b0(Mgr* m)
{
    return at<Process*(*)(void*,I32)>(*(void**)game(),0x60)(game(),screen(m));
}

// @func 0x007496d0
void sub_07496d0(CameraControl* c,I32 priority,const Unk_ProcessFrames* time,I32 curve)
{
    Blend b;
    b.m_time=*time;
    b.m_curve=curve;
    sub_0749720(sub_0748060(c->m_screenIndex),c,priority,&b);
}

// @func 0x00749720
void sub_0749720(Mgr* m,CameraControl* c,I32 priority,Blend* b)
{
    void* aux=at<void*>(m,0x2d8);
    if (!c->vf_1e8() && at<U8>(aux,0x114)) sub_0956510(aux);
    if (!b->m_curve) {
        b->m_time.m_value=150;
        b->m_curve=2;
    } else if (!b->m_time.m_value) {
        at<U8>(m,0x112)=1;
        if (b->m_curve==1) b->m_curve=2;
    }
    c->sub_0743580();
    auto* root=cameras(m);
    auto* n=take(root);
    if (!n) return;
    assign(at<Handle>(n,0x10),c);
    c->field_120=priority;
    c->field_128=*b;
    CameraControl* prev=nullptr;
    auto* p=root->next;
    while (p!=root) {
        auto* other=camera(p);
        if (other && sub_07432d0(c,other)<0) break;
        prev=other;
        p=p->next;
    }
    c->field_140=c->vf_198(prev?prev->field_140:Loc());
    before(p,n);
}

// @func 0x00749a90
void sub_0749a90(Mgr* m) { at<U8>(m,0x112)=1; }

static Unk_Joypad* padAt(I32 index)
{
    return (Unk_Joypad*)((U8*)g_1524a70.field_18+0x830+index*0x310);
}

// @func 0x00749aa0
void sub_0749aa0(Mgr* m,I32 mode)
{
    at<I32>(m,0xf0)=mode;
    I32 s=screen(m);
    sub_0a44aa0(padAt(s+(mode?4:2)),false,0);
    sub_0a44aa0(padAt(s+(mode?2:4)),true,0);
}

// @func 0x00749b10
I32 sub_0749b10(Mgr* m) { return screen(m)+(!at<I32>(m,0xf0)?2:4); }

// @func 0x00749b30
void sub_0749b30(Mgr* m)
{
    sub_0749aa0(m,1);
    auto& h=at<Handle>(m,0x1d0);
    if (!valid(h)) {
        const Unk_CameraConfig* config=&g_162cfd0;
        Blend b;
        b.m_curve=2;
        assign(h,sub_0749c20(m,&config,&b,nullptr));
    }
}

static void pruneRequests(Mgr* m,bool abandoned=false)
{
    auto* pool=requests(m);
    Link* next;
    for (auto* n=pool->next;n!=pool;n=next) {
        next=n->next;
        if (!at<U8>(n,0x38) || (abandoned && at<U8>(n,0x39))) {
            sub_0746ef0((Request*)n);
            recycle(pool,n);
        }
    }
}

// @func 0x00749c20
CameraControl* sub_0749c20(Mgr* m,const Unk_CameraConfig* const* config,
                                    const Blend* b,const Start* info)
{
    pruneRequests(m);
    if (at<U8>(&g_1525030,0x70) && *config==g_1512b40)
        *const_cast<const Unk_CameraConfig**>(config)=(const Unk_CameraConfig*)g_158ad80;
    Blend copy=*b;
    sub_0746f30(current(m),*config,0,&copy,info,sub_07496b0(m));
    if (g_1637a70) g_1637a70->vf_28(m,current(m),false);
    Blend out;
    return ReapPersistentCameraRequests(m,&out);
}

// @func 0x00749df0
void sub_0749df0(Mgr* m)
{
    sub_0749aa0(m,0);
    if (auto* c=(CameraControl*)resolve(at<Handle>(m,0x1d0))) {
        Unk_ProcessFrames t;
        t.m_value=0;
        c->vf_1c8(t,2);
        at<U8>(m,0x113)=1;
    }
}

// @func 0x00749f00
void sub_0749f00(Mgr* m) { at<U8>(m,0x113)=1; }

// @func 0x00749f10
bool sub_0749f10(Mgr* m)
{
    auto& h=at<Handle>(m,0x1d0);
    if (valid(h)) sub_0749df0(m);
    else sub_0749b30(m);
    return valid(h)!=nullptr;
}

// @func 0x00749f90
Process* sub_0749f90(Mgr* m) { return Unk_ProcessFromHandle(at<Handle>(m,0x1d0)); }

// @func 0x0074a020
Locator sub_074a020(I32 index)
{
    if (auto* p=valid(sub_0748000(index))) {
        auto* snap=at<ProcessSnapshot*>(p,0x80);
        if (snap && sub_0a73a90(snap)) if (auto* s=checked(snap)) return s->loc;
    }
    Locator loc;
    vec(&loc,0)=_mm_setzero_ps();
    vec(&loc,16)=W();
    return loc;
}

static void setFixed(CameraControl* c,const Locator& loc)
{
    if (!sub_07432c0(c)) return;
    at<Locator>(c,0x240)=loc;
    at<Handle>(c,0x280)={};
    c->field_140=Loc(loc);
}

// @func 0x0074a110
void sub_074a110(Mgr* m,const Locator* loc,bool all)
{
    auto* root=cameras(m);
    if (root->next==root) return;
    int count=0;
    for (Link* n=root->prev;n!=root;n=n->prev) {
        auto* c=camera(n);
        if (all) setFixed(c,*loc);
        ++count;
    }
    if (count<2) {
        location(m).m_loc=*loc;
        sub_0a7db10((Process*)m);
    }
    if (!all) setFixed(camera(root->next),*loc);
}

// @func 0x0074a4e0
bool sub_074a4e0(Mgr* m) { return cameras(m)->next==cameras(m); }

bool sub_0bebb00(const Unk_TypeRecord*,U32);
// @func 0x0074a4f0
bool sub_074a4f0(Mgr* m)
{
    auto* c=camera(cameras(m)->prev);
    return sub_0bebb00(at<Unk_TypeRecord*>(c,0x38),0x19d7b399);
}

// @func 0x0074a570
void sub_074a570(Mgr* m,const Locator* loc)
{
    if (!sub_074a4e0(m)) setFixed(camera(cameras(m)->prev),*loc);
}

// @func 0x0074a6b0
void sub_074a6b0(Mgr* m) { at<U8>(m,0x111)=1; }
// @func 0x0074a6c0
void sub_074a6c0(Mgr* m) { at<U8>(m,0x110)=1; }
// @func 0x0074a6d0
void sub_074a6d0(float x) { fl(&g_1525030,0x40)=x; }

// @func 0x0074a6e0
float sub_074a6e0(Mgr*,Link** nodes,I32 n)
{
    for (int i=0;i<n;i++) {
        auto* c=camera(nodes[i]);
        if (c->field_128.m_curve==1) return c->field_130;
    }
    return 0;
}

// @func 0x0074a7d0
bool sub_074a7d0(Mgr*,Link** nodes,I32 n)
{
    for (int i=0;i<n;i++) if (camera(nodes[i])->field_128.m_curve==1) return true;
    return false;
}

static bool alternate()
{
    void* sys=at<void*>(&g_1524a70,8);
    return at<bool(*)(void*)>(*(void**)sys,0)(sys);
}

// @func 0x0074a880
Unk_Joypad* sub_074a880(Mgr* m)
{
    return padAt(screen(m)+(alternate()?4:2));
}

void sub_0956650(void*,void*);
void sub_09560b0(void*,float);
struct CameraInput {
    Loc loc;
    U32 top;
    U8 pad[32];
    float weight,scaled;
};
static CameraInput inputFor(Mgr* m,CameraControl* c,bool top,const U8* pad)
{
    CameraInput input;
    input.loc=c->field_140;
    input.top=top;
    memcpy(input.pad,pad,32);
    sub_0956650(at<void*>(m,0x2d8),input.pad);
    input.weight=c->field_130;
    input.scaled=c->field_134;
    return input;
}
static bool finitePose(const Loc& loc)
{
    __m128 exp=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    auto bad=[exp](__m128 v){ return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,exp),exp)); };
    return !(bad(vec(&loc,0))&7) && !bad(vec(&loc,16));
}
static void saveMotion(CameraControl* c,const Loc& loc)
{
    c->field_140=loc;
    U8 flags=at<U8>(&loc,0x4c)&2;
    U8 old=at<U8>(c,0x110);
    __m128 p=vec(&loc,flags?0x30:0);
    vec(c,0x190)=p;
    at<U8>(c,0x110)=(old&~2)|flags;
    __m128 prev=vec(c,0x1a0);
    int unset=_mm_movemask_ps(_mm_cmpeq_ps(prev,_mm_set1_ps(3.402823466e38f)));
    if ((unset&7)!=7 && (old&4)==(flags<<1))
        vec(c,0x1b0)=(p-prev)*UnkV_RecipNR(_mm_set1_ps(fl(g_1524a70.field_18,12)));
}

// @func 0x0074a8e0
Loc BlendLocation(Mgr* m,Link* node,Link** rest,int n,bool top,bool flag,
                           bool update,bool crossFade,bool skip)
{
    CameraControl* c=camera(node);
    if (n>0) {
        (void)camera(*rest);
        if (!crossFade && skip)
            return BlendLocation(m,*rest,rest+1,n-1,top,flag,update,c->field_128.m_curve==1,true);
    }
    Loc a=c->field_140;
    if (fl(g_1524a70.field_18,0x60)!=0 || (m->field_e8&8) || c->sub_0742800()) {
        U8 pad[32];
        sub_07534c0(pad,sub_074a880(m));
        CameraInput input=inputFor(m,c,top,pad);
        if (update) a=c->vf_1b8(input.loc);
        RECON_ASSERT(finitePose(a),"IsFinite(loc0.GetLocator())",file,"BlendLocation",0x3ec);
        saveMotion(c,a);
    }
    if (!n) return a;
    if (c->field_128.m_curve==1) {
        if (crossFade) {
            sub_0bedd70("Two cross fades pushed at once! This doesn't work!\n");
            return a;
        }
        if (!skip) return a;
    }
    Loc b=BlendLocation(m,*rest,rest+1,n-1,top && c->field_120>2,flag,update,crossFade,skip);
    RECON_ASSERT(finitePose(b),"IsFinite(loc1.GetLocator())",file,"BlendLocation",0x41d);
    float t=1-c->field_130;
    // Slot 1d8 also consumes the next camera and writes the direction [0x74afd0].
    using Circular=bool(*)(CameraControl*,CameraControl*,bool*);
    bool direction;
    if (*rest && at<Circular>(*(void**)c,0x1d8)(c,camera(*rest),&direction))
        return CameraLocationBlendCircular(a,b,t,direction);
    if ((at<U8>(&a,0x4c)&1) && t>0 && t<1 && (at<U8>(&b,0x4c)&1))
        return CameraLocationBlendPivot(a,b,3,t);
    return CameraLocationBlend(a,b,t);
}

// @func 0x0074b0c0
Loc CameraManager::vf_180(const Mgr* m,const Loc& loc)
{
    return g_1637a70?g_1637a70->vf_18(m,loc):loc;
}

// @func 0x0074b130
Loc CameraManager::vf_188(const Mgr* m,const Loc& loc)
{
    return g_1637a70?g_1637a70->vf_20(m,loc):loc;
}

// @func 0x0074b1a0
void sub_074b1a0(Mgr* m)
{
    if (g_1637a70) g_1637a70->vf_10(m);
    if (!(m->field_e8&1)) return;
    const char* bar="--------------------------------------------------\n";
    sub_0c84610(2);
    sub_0c84640("Persistent Camera Requests For Screen #%d\n",screen(m));
    sub_0c84610(2);
    sub_0c84640("%-20s %-20s %s\n","Name","Type","Priority");
    sub_0c84610(2);
    sub_0c84640(bar);
    auto* root=requests(m);
    sub_0c84610(2);
    for (Link* p=root->prev;p!=root;p=p->prev) {
        U32 kind=sub_07471c0((Request*)p);
        sub_0c84640("%-20s %-20s %s %s\n","","",sub_0a26c80((Unk_CameraKind*)&kind),
                    at<U8>(p,0x39)?"(abandoned)":"");
        sub_0c84610(2);
    }
    sub_0c84640(bar);
}

// @func 0x0074b2f0
// Q14: Match the evaluation order of the return expression.
U32 sub_074b2f0(Mgr* m) { return at<U32>(m,0xe8) & 1; }

static void runPhase(Mgr* m,int slot)
{
    auto* root=cameras(m);
    for (Link* p=root->prev;p!=root;p=p->prev) (void)camera(p);
    U8 pad[32];
    sub_07534c0(pad,sub_074a880(m));
    bool top=true;
    bool running=fl(g_1524a70.field_18,0x60)!=0;
    for (Link* p=root->prev;p!=root;p=p->prev) {
        auto* c=camera(p);
        if (!c) continue;
        if (running || (m->field_e8&8) || c->sub_0742800()) {
            CameraInput input=inputFor(m,c,top,pad);
            at<void(*)(CameraControl*,const CameraInput&)>(*(void**)c,slot)(c,input);
        }
        if (c->field_120<3) top=false;
    }
}

// @func 0x0074b300
void sub_074b300(Mgr* m)
{
    sub_09560b0(at<void*>(m,0x2d8),GetProcessDeltaTime());
    runPhase(m,0x1a8);
}

// @func 0x0074b750
void sub_074b750(Mgr* m) { runPhase(m,0x1b0); }

// @func 0x0074bb90
void sub_074bb90(Mgr* m) { runPhase(m,0x1a0); }

// @func 0x0074bfd0
void sub_074bfd0(Mgr* m)
{
    auto* root=cameras(m);
    Link* next;
    for (Link* n=root->next;n!=root;n=next) {
        next=n->next;
        if (sub_0955a80((Unk_CameraListNode*)n)) {
            const Handle& h=at<Handle>(n,0x10);
            sub_0a7f5c0(h.m_pRec,h.m_id);
            recycle(root,n);
        }
    }
}

// @func 0x0074c070
void sub_074c070(Mgr* m,bool abandoned) { pruneRequests(m,abandoned); }

// @func 0x0074c270
bool sub_074c270(Mgr* m)
{
    for (auto* p=cameras(m)->next;p!=cameras(m);p=p->next) {
        auto* c=camera(p);
        if (c && c->field_130>0 && c->vf_200()) return true;
    }
    return false;
}

void sub_07fe1f0(Unk_07fde00*,const float*,void*,U32,float);
extern U8 g_1622210[],g_1a999a0[],g_1a94480[];
void sub_0c19220(void*);
void sub_0c145a0(void*);
const char* sub_0984190(const Locator*,int);

static float aspect(void* params)
{
    void* display=at<void*>(params,8);
    if (display && (display=at<void*>(display,0x18))) {
        void* desc=at<void*>(display,0x48);
        int off=desc?0x4e:0x46;
        if (!desc) desc=at<void*>(display,8);
        int w=at<U16>(desc,off),h=at<U16>(desc,off+2);
        return (float)(h?h:1)/(w?w:1);
    }
    return (float)at<U32>(&g_179f820,12)/at<U32>(&g_179f820,8);
}
static bool unsetVelocity(__m128 v)
{
    return (_mm_movemask_ps(_mm_cmpeq_ps(v,_mm_set1_ps(3.402823466e38f)))&7)==7;
}
static void relativePose(Mgr* m,const Loc& next)
{
    __m128 inverse=_mm_xor_ps(vec(&next,16),_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
    vec(m,0x190)=camRotate(inverse,vec(m,0x120)-vec(&next,0));
    __m128 q=vec(m,0x130);
    __m128 xyz=UnkV_Splat3(q)*inverse+UnkV_Splat3(inverse)*q+camCross(inverse,q);
    vec(m,0x1a0)=_mm_blend_ps(xyz,UnkV_Splat3(inverse)*UnkV_Splat3(q)-UnkV_Dot3(inverse,q),8);
}
static void finishViews(Mgr* m,bool fade,const Loc& a,const Loc& b,float aspectRatio,float scale,
                        float weight,__m128 velocity)
{
    auto* v=at<Unk_CameraFinal*>(m,0xd8);
    auto* secondary=at<Unk_CameraFinal*>(m,0xe0);
    if (!g_181a770[0x6a1]) {
        fl(g_181a770,0x6b0)=a.Get48();
        fl(g_181a770,0x6ac)=a.Get44()*fl(g_181a770,0x6b8);
    }
    sub_0a25050(v,&a,aspectRatio,scale,fl(g_181a770,0x20),fl(g_181a770,0x488));
    if (secondary && fade)
        sub_0a25050(secondary,&b,aspectRatio,scale,fl(g_181a770,0x20),fl(g_181a770,0x488));
    fl(g_181a770,0x6d0)=weight;
    float dt=fl(g_1524a70.field_18,0x60);
    if (dt!=0 && !at<U8>(m,0x114) && !at<U8>(m,0x113) &&
        !unsetVelocity(velocity) && fl(g_1524a70.field_18,12)>0) {
        if (_mm_cvtss_f32(UnkV_Dot3(velocity,velocity))<25000) {
            vec(m,0x100)=velocity;
            v->SetVelocity(&vec(m,0x100));
            if (secondary) secondary->SetVelocity(&vec(m,0x100));
        } else at<U8>(m,0x113)=1;
    }
    if (at<U8>(m,0x114) || at<U8>(m,0x113)) {
        at<U16>(g_1622210,0x126c)=0x101;
        sub_0c19220(g_1a999a0);
        sub_0c145a0(g_1a94480);
    }
    if (dt!=0) {
        for (int i=0x114;i>0x110;--i) at<U8>(m,i)=at<U8>(m,i-1);
        at<U8>(m,0x110)=0;
    }
    if (m->field_e8&4) {
        sub_0c84610(2);
        sub_0c84640("Camera Locator: %s\n",sub_0984190((Locator*)v,0));
    }
    sub_074f570(screen(m));
}

// @func 0x0074c380
void RunCameras(Mgr* m,void* params)
{
    __m128 origin=vec(&g_172db10[screen(m)],0);
    sub_07fe1f0(at<Unk_07fde00*>(m,0xf8),(float*)&origin,nullptr,0,0);
    float remaining=1;
    bool force=false,special=false,leading=true;
    Pool* root=cameras(m);
    for (Link* n=root->prev;n!=root;n=n->prev) if (auto* c=camera(n)) {
        c->field_1a0=c->field_190;
        U8& flags=at<U8>(c,0x110);
        flags=(flags&~4)|((flags<<1)&4);
        if (n->prev && n->prev!=root) (void)camera(n->prev);
        c->sub_07435a0(remaining);
        if (sub_07432c0(c) && remaining>0.001f) force=true;
        if (c->field_134>0.0001f && (at<U8>(c,0xe8)&0x20)) special=true;
        if (!leading || !c->vf_250()) {
            remaining-=c->field_134;
            leading=false;
        }
    }
    at<Unk_CameraFinal*>(m,0xd8)->SetForceFlag(force);
    if (auto* v=at<Unk_CameraFinal*>(m,0xe0)) v->SetForceFlag(force);

    Link* nodes[32];
    int count=0;
    for (Link* n=root->prev;n!=root;n=n->prev) {
        RECON_ASSERT(n,"nodeTbl[nodeCount] != NULL",file,"RunCameras",0x549);
        nodes[count++]=n;
    }
    float ratio=aspect(params);
    U8* settings=at<U8*>(params,0x10);
    if (!settings) settings=g_1512ac8;
    if (count) {
        float scale=fl(settings,0x1038);
        bool fade=sub_074a7d0(m,nodes,count);
        Loc a=BlendLocation(m,nodes[0],nodes+1,count-1,true,special,true,false,false);
        Loc b;
        if (fade) b=BlendLocation(m,nodes[0],nodes+1,count-1,true,special,true,false,true);
        RECON_ASSERT(finitePose(a),"IsFinite(locationAfterCrossFade.GetLocator())",file,"RunCameras",0x568);
        CameraControl* top=camera(nodes[0]);
        CameraManager* self=(CameraManager*)m;
        if (!sub_07432c0(top)) {
            a=self->vf_180(m,a);
            RECON_ASSERT(finitePose(a),"IsFinite(locationAfterCrossFade.GetLocator())",file,"RunCameras",0x56f);
            a=self->vf_188(m,a);
            RECON_ASSERT(finitePose(a),"IsFinite(locationAfterCrossFade.GetLocator())",file,"RunCameras",0x571);
            if (fade) b=self->vf_188(m,self->vf_180(m,b));
            if (game()[0x31d1]) a.m_loc=b.m_loc=at<Locator>(game(),0x31e0);
        }
        RECON_ASSERTF(fabsf(fl(&a,0))<10000 && fabsf(fl(&a,4))<10000 && fabsf(fl(&a,8))<10000,
            "Abs(pos.X()) < 10000.0f && Abs(pos.Y()) < 10000.0f && Abs(pos.Z()) < 10000.0f",file,"RunCameras",0x582,"locationAfterCrossFade: %s",sub_0983ad0((const Unk_Vec4*)&a,0));
        __m128 velocity=vec(top,0x1b0);
        if (count>=2) {
            auto* next=camera(nodes[1]);
            if (!unsetVelocity(velocity) && !unsetVelocity(vec(next,0x1b0)))
                velocity+=(vec(next,0x1b0)-velocity)*_mm_set1_ps(1-top->field_130);
        }
        relativePose(m,a);
        location(m)=a;
        if (count>=3 && !top->vf_218()) {
            Loc under=BlendLocation(m,nodes[1],nodes+2,count-2,true,special,false,false,false);
            self->vf_188(m,a);
            location(m)=self->vf_180(m,under);
        }
        finishViews(m,fade,a,b,ratio,scale,fade?sub_074a6e0(m,nodes,count):0,velocity);
    }
    float fov=g_172db10[screen(m)].m_fov;
    g_1526068=_FSin(0.65449847f,0)/_FSin(fov*0.017453293f*0.5f,0);
    sub_073d500(screen(m));
    sub_0a7db10((Process*)m);
}

// @func 0x0074d750
void sub_074d750(Mgr* m)
{
    bool debug=m->field_e8&1;
    const char* bar="-----------------------------------------------------------------------------------------------------------------------------\n";
    if (debug) {
        char spinner="/|\\-"[at<U32>(g_1524a70.field_18,0x30)&3];
        sub_0c84610(2);
        sub_0c84640("Active Camera Stack For Screen #%d %c\n",screen(m),spinner);
        sub_0c84610(2);
        sub_0c84640("---------------------------------\n");
        sub_0c84610(2);
        sub_0c84640("                Camera Name    PID#  Blending Information            Position                  Rotation          FoV Dst Zero\n");
        sub_0c84610(2);
        sub_0c84640(bar);
    }
    auto* root=cameras(m);
    for (Link* n=root->next;n!=root;n=n->next) if (auto* c=camera(n)) {
        if (debug) c->vf_228();
        if (m->field_e8&0x12) c->vf_230();
    }
    if (debug) { sub_0c84610(2); sub_0c84640(bar); }
}

void sub_08045e0(U8*,const Unk_Vec4*,float,U32);
extern U8 g_1647396[];
// @func 0x0074d9b0
void sub_074d9b0(Mgr* m)
{
    Unk_Vec4 p=at<Unk_Vec4>(at<View*>(m,0xd8),0);
    if (g_1637a79) sub_08045e0(g_1647396,&p,0,0x89335b6e);
    if (g_1637a7a) sub_08045e0(g_1647396,&p,0,0x7f9f90df);
}

// @func 0x0074da20
void sub_074da20(Mgr*) {}

void sub_074db10(Mgr*);
void sub_07fdf10(Unk_07fde00*,Process*);
// @func 0x0074da30
void sub_074da30(Mgr* m)
{
    sub_074dab0(m);
    sub_074db10(m);
    sub_07fdf10(at<Unk_07fde00*>(m,0xf8),nullptr);
}

// @func 0x0074dab0
void sub_074dab0(Mgr* m)
{
    // Q14: Save the next request before recycling the current one and recheck the pool.
    Link* p = requests(m)->next;
    while (p != requests(m)) {
        Link* next = p->next;
        recycle(requests(m), p);
        p = next;
    }
}

// @func 0x0074db10
void sub_074db10(Mgr* m)
{
    auto* pool=cameras(m);
    Link* next;
    for (Link* p=pool->next;p!=pool;p=next) {
        next=p->next;
        auto* c=camera(p);
        if (!c || c->field_120==1 || c->field_120==4) continue;
        auto& h=at<Handle>(p,0x10);
        sub_0a7f5c0(h.m_pRec,h.m_id);
        recycle(pool,p);
    }
}

// @func 0x0074dc40
void sub_074dc40(Mgr* m,bool keep)
{
    if (!keep) {
        sub_074dab0(m);
        sub_074db10(m);
    }
    // Q14: Reset the blend time and assign the target curve directly.
    auto& blend = at<Blend>(m,0x2c8);
    blend.m_time.m_value = 0;
    blend.m_curve = 2;
    at<U8>(m,0x115)=1;
}

// @func 0x0074dce0
Ref sub_074dce0(Mgr* m,bool flag)
{
    auto* c=sub_0748420(m,flag);
    return c?c->field_118:&g_16378d0;
}

// @func 0x0074dd20
CameraControl* sub_074dd20(Mgr* m,Ref config)
{
    auto* c=sub_0748420(m,false);
    return c && c->field_118==config.m_p?c:nullptr;
}

// @func 0x0074de20
CameraControl* sub_074de20(Mgr* m,StringId32 id)
{
    auto* c=sub_0748420(m,false);
    return c && c->field_30==id?c:nullptr;
}

// @func 0x0074df10
void* sub_074df10(Mgr* m,U32 type)
{
    // Q14: Scan the camera list with the inactive states excluded before the type check.
    auto* root=cameras(m);
    for (auto* p=root->prev;p!=root;p=p->prev) if (auto* c=camera(p)) {
        int k=c->field_120;
        if (k!=1 && k!=3 && k!=4) return sub_0bebb00(at<Unk_TypeRecord*>(c,0x38),type)?c:nullptr;
    }
    return nullptr;
}

// @func 0x0074e010
CameraControl* sub_074e010(Mgr* m,Ref config)
{
    auto* root=cameras(m);
    for (Link* p=root->prev;p!=root;p=p->prev) {
        auto* c=camera(p);
        if (c && config.m_p==c->field_118) return c;
    }
    return nullptr;
}

Request* sub_074eaf0(Mgr*,bool);
bool sub_074ecd0(Mgr*,Request*);
extern U8 g_1637a69;
static CameraControl* evaluate(Mgr* m,const Blend& fallback)
{
    auto* old=sub_0748420(m,false);
    auto* best=sub_074eaf0(m,false);
    if (old && best && (old->field_124&0xf0000000)==0x40000000 &&
        sub_07471c0(best)<=(U32)old->field_124 && !at<U8>(&g_1525030,0x20)) best=nullptr;
    auto* request=current(m);
    if (at<U8>(request,0x38)) {
        if (best && sub_07471c0(request)==0x60000000) {
            blend(best)=blend(request);
            if (start(request).field_50) {
                start(best).field_50=true;
                start(best).m_loc=start(request).m_loc;
            }
        } else if (!best || (U32)(sub_07471d0(request)-3)<2 ||
                   sub_07471c0(best)<=sub_07471c0(request)) best=request;
    }
    if (!best || (old && old->vf_180() && alternate() &&
                  (sub_07471c0(best)&0xf0000000)!=0x50000000)) {
        if (fallback.m_curve) at<Blend>(m,0x2d0)=fallback;
        return nullptr;
    }
    Start& info=start(best);
    if (old && best->m_pConfig==old->field_118 && old->vf_190(info)) return nullptr;
    if (!at<U8>(best,0x39)) pruneRequests(m,true);
    auto* config=best->m_pConfig;
    RECON_ASSERTF(config!=&g_16378d0,"pBestRequest->m_cameraId != kCameraNone",file,"EvaluateCameraRequests",0x81c,"Attempt to instantiate kCameraNone");
    RECON_ASSERTF(config->m_classId!=0xa3d9cadc,"config.GetProcessType() != StringId(0xa3d9cadcU)",file,"EvaluateCameraRequests",0x81d,"Attempt to instantiate abstract CameraControl");
    auto* c=sub_0749300(screen(m),config->m_classId);
    if (!c) return nullptr;
    c->field_118=config;
    c->field_124=sub_07471c0(best);
    bool hasLocator=info.field_50;
    if (!hasLocator && (!old || at<U8>(m,0x115))) {
        info.field_50=true;
        info.m_loc=at<Locator>(m,0x170);
    }
    Blend b=c->vf_188(info);
    if (!old && !hasLocator) info.field_50=false;
    if (old) {
        if (at<Blend>(m,0x2c8).m_curve) b=at<Blend>(m,0x2c8);
        else if (fallback.m_curve) b=fallback;
        else if (blend(best).m_curve) b=blend(best);
        else if (c->field_118->m_kind.m_value<0x40000000 && at<Blend>(m,0x2d0).m_curve)
            b=at<Blend>(m,0x2d0);
    }
    if (!old || g_1637a69) { b.m_time.m_value=0; b.m_curve=2; }
    at<U8>(m,0x115)=0;
    memset((U8*)m+0x2c8,0,16);
    sub_0749720(m,c,c->vf_180()?4:config->m_priority.m_value,&b);
    if (old) old->vf_1c0();
    return c;
}

// @func 0x0074e100
CameraControl* ReapPersistentCameraRequests(Mgr* m,const Blend* fallback)
{
    CameraControl* c=evaluate(m,*fallback);
    sub_0746ef0(current(m));
    return c;
}

// @func 0x0074e7d0
bool sub_074e7d0(Mgr* m,Ref config,U32 id,const Blend* b,const Start* info)
{
    Pool* root=requests(m);
    Link* node=take(root);
    if (!node) return false;
    auto* request=(Request*)node;
    Blend copy=*b;
    sub_0746f30(request,config,id,&copy,info,info && info->field_19?nullptr:sub_07496b0(m));
    bool accepted=!g_1637a70 || g_1637a70->vf_28(m,request,true);
    U32 kind=sub_07471c0(request);
    Link* insert=root;
    Blend fallback;
    for (Link* p=root->prev;p!=root;p=p->prev) {
        auto k=sub_07471c0((Request*)p);
        if (k==kind && at<U32>(p,0x18)==id) {
            before(&root->free,node);
            ReapPersistentCameraRequests(m,&fallback);
            return true;
        }
        if (k<=kind) insert=p;
    }
    if (!accepted) {
        before(&root->free,node);
        return true;
    }
    before(insert,node);
    sub_074c070(m,sub_074eaf0(m,true)==request);
    ReapPersistentCameraRequests(m,&fallback);
    return true;
}

// @func 0x0074eaf0
Request* sub_074eaf0(Mgr* m,bool skipAbandoned)
{
    Pool* root=requests(m);
    for (Link* n=root->next;n!=root;n=n->next) {
        if (skipAbandoned && at<U8>(n,0x39)) continue;
        if (sub_074ecd0(m,(Request*)n)) return (Request*)n;
    }
    return nullptr;
}

// @func 0x0074ebf0
bool sub_074ebf0(Mgr* m,StringId32 id)
{
    Pool* root=requests(m);
    for (Link* n=root->prev;n!=root;n=n->prev) {
        if (!at<U8>(n,0x39) && at<U32>(n,0x18)==id) {
            at<U8>(n,0x39)=1;
            return true;
        }
    }
    return false;
}

// @func 0x0074ec20
void sub_074ec20(Mgr* m)
{
    Pool* root=requests(m);
    for (Link* n=root->next;n!=root;n=n->next) at<U8>(n,0x39)=1;
}

// @func 0x0074ec40
bool sub_074ec40(Mgr* m,StringId32 id,Blend b)
{
    Pool* root=requests(m);
    for (Link* n=root->prev;n!=root;n=n->prev) {
        if (at<U8>(n,0x38) && at<U32>(n,0x18)==id) {
            at<U8>(n,0x38)=0;
            ReapPersistentCameraRequests(m,&b);
            return true;
        }
    }
    return false;
}

// @func 0x0074ec90
void sub_074ec90(Mgr* m,Blend b)
{
    Pool* root=requests(m);
    for (Link* n=root->next;n!=root;n=n->next) at<U8>(n,0x38)=0;
    // Q14: Copy the blend before reaping the cleared requests.
    Blend copy=b;
    ReapPersistentCameraRequests(m,&copy);
}

// @func 0x0074ecd0
bool sub_074ecd0(Mgr* m,Request* p)
{
    if (!at<U8>(p,0x38)) return false;
    return !g_1637a70 || g_1637a70->vf_30(m,p,at<U8>(m,0x218)?current(m):nullptr);
}

// @func 0x0074ed10
bool sub_074ed10(Mgr* m) { return sub_074eaf0(m,false)!=nullptr; }

// @func 0x0074eda0
Unk_ProcessStateObj* CameraManager::Active::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto* s=new Active;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0074edd0
void CameraManager::vf_58() { sub_0a802a0(this,&g_1637b30); }

// @func 0x0074ede0
void sub_074ede0(Mgr*) {}

// @func 0x0074edf0 sym=_ZL33CameraManagerSnapshot_TypeFactoryPvS_
__attribute__((used)) static void* CameraManagerSnapshot_TypeFactory(void* owner,void* mem)
{
    if (!mem) mem=operator new(0x80);
    return new(mem) CameraManagerSnapshot((Process*)owner);
}

// @func 0x0074ee50
Unk_TypeRecord* sub_074ee50() { return &g_1637b50; }

// @func 0x0074ee60
const CameraManagerSnapshot* sub_074ee60(const ProcessSnapshot* p)
{
    // Q14: Spell out the type check to match the return sequence.
    if (!p || !Unk_TypeRecordIsA(p->m_pTypeRecord, &g_1637b50)) return nullptr;
    return (const CameraManagerSnapshot*)p;
}

// @func 0x0074eea0 sym=_ZN13CameraManager6ActiveD2Ev
// @func 0x0074eeb0 sym=_ZN13CameraManager6ActiveD0Ev
CameraManager::Active::~Active() {}

// @func 0x0074eed0
void CameraManager::Active::Enter()
{
    auto* m=(Mgr*)m_pOwner;
    struct Initial : Start { Unk_Vec4 target; bool useTarget,flag; } info;
    vec(&info,0x20)=vec(m,0x1b0);
    vec(&info,0x30)=W();
    info.field_50=true;
    vec(&info,0x60)=vec(m,0x1c0);
    info.useTarget=true;
    info.flag=false;
    Blend b;
    b.m_curve=2;
    const Unk_CameraConfig* config=&g_162d080;
    sub_0749c20(m,&config,&b,&info);
}

// @func 0x0074efa0
void CameraManager::Active::Update() { Tick((Mgr*)m_pOwner); }

// @func 0x0074efb0
void CameraManager::Active::Tick(Mgr* m)
{
    if (!screen(m)) {
        float dt=fl(g_1524a70.field_18,alternate()?0x1c8:0x60);
        if (dt!=0) {
            float& value=fl(&g_1525030,0x38);
            float limit=dt>0?dt*5:0;
            value+=clamp(fl(&g_1525030,0x3c)-value,-limit,limit);
        }
    }
    sub_074bfd0(m);
    sub_074d750(m);
}

// @func 0x0074f0d0
void sub_074f0d0(Pool* p,I64 d,uintptr_t lo,uintptr_t hi) {
    // Q14: Walk the active and free lists individually before relocating storage.
    relocateList(p,d,lo,hi);
    relocateList(&p->free,d,lo,hi);
    shift(p->storage,d,lo,hi);
}
// @func 0x0074f1f0
void sub_074f1f0(Pool* p,I64 d,uintptr_t lo,uintptr_t hi) {
    // Q14: Walk the active and free lists individually before relocating storage.
    relocateList(p,d,lo,hi);
    relocateList(&p->free,d,lo,hi);
    shift(p->storage,d,lo,hi);
}
// @func 0x0074f310
void sub_074f310(Pool* p,I64 d,uintptr_t lo,uintptr_t hi) {
    // Q14: Walk the active and free lists individually before relocating storage.
    relocateList(p,d,lo,hi);
    relocateList(&p->free,d,lo,hi);
    shift(p->storage,d,lo,hi);
}

// @func 0x0074f430 sym=_GLOBAL__sub_I_camera_manager.cpp
static void registerManager()
{
    g_1637a80[0]={};
    g_1637a80[1]={};
    static const char name[]="CameraManager",snap[]="CameraManagerSnapshot";
    auto id=StringToStringId(name,true);
    sub_0beb8e0(&g_1637aa0,(void*)name,id,CameraManager_TypeFactory,0x10000,0);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1637aa0,g_1520448);
    sub_001b9a0(&g_1637b30,name,"Active",CameraManager::Active::StateFactory,StringToStringId("Active",true),6);
    auto sid=StringToStringId(snap,true);
    sub_0beb8e0(&g_1637b50,(void*)snap,sid,CameraManagerSnapshot_TypeFactory,0x80,StringToStringId("ProcessSnapshot",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1637b50,g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct InitManager { InitManager() { registerManager(); } } s_initManager;
}  // namespace
