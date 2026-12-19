// TU 929, 55 functions, 0x008eb880 .. 0x008f381a.
// [V] assert file at 0x114049e, AddSyncData and SetColliderEdgeEnabled.
#include <stdio.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/job.h"
#include "unk/process.h"
#include "unk/render.h"
#include "unk/corelib-memory.h"
#include "unk/ndphys.h"
#include "../../corelib/memory/allocator-pool.h"

#define CB_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/cloth-body.cpp"
template<class T> static inline T& CB(void* p,unsigned offset)
{
    return *(T*)((U8*)p+offset);
}

U32 g_16b9680;  // [V] Store at 0x8eb897. Keep visible outside this TU.
static Unk_AllocatorPool_14f47b0 g_16b9690("Cloth Compute Mem");
static void* g_16b9760;
int g_16b9770[4];  // [V] Accessed through its address (lea), so not static.
static Unk_SpinLock g_16b9780;
struct ClothSync {
    int64_t frame;
    U64 a,b,c,d;
    U32 flags;
};
static_assert(sizeof(ClothSync)==48,"sync stride");
// [V] Indexed through the unrelaxed GOT word at 0x1512fc0 (add reg,[rip+GOT]), so not static;
// the TU startup loop at 0x8f37c0 initialises the same 0x3000 bytes.
ClothSync g_16b97a0[4][64];

// @func 0x008eb890
void sub_08eb890() { g_16b9680=0; }

// @func 0x008eb8a0
void sub_08eb8a0()
{
    Unk_AllocContext reg={0x3e},pool={6};
    RegisterAllocator(&reg,(Unk_Allocator*)&g_16b9690);
    U32 size=sub_0c7d010(0x8e);
    void* buffer=operator new[](size,&pool,128);
    g_16b9690.Unk_AllocatorPool_14f47b0::vf_e0(buffer,size);
    MakeThreadSafe((Unk_c7e4c0_this*)&g_16b9690);
    memset(g_16b9770,0,sizeof g_16b9770);
    __atomic_exchange_n(&g_16b9780.m_word,0,__ATOMIC_SEQ_CST);
    sub_0b2d280(&g_16b9760,1024);
    g_1a53a70.MapComputeQueue((Unk_ComputeQueue*)&g_16b9760,6,0,~0u);
}

// @func 0x008eb960
void AddSyncData(int frame,U64 a,U64 b,U64 c,U64 d,U32 flags)
{
    Unk_SpinLockAcquire(&g_16b9780.m_word);
    int slot=frame&3;
    int n=g_16b9770[slot];
    RECON_ASSERT(n<64,"numLabels < kMaxSyncLabels",CB_FILE,"AddSyncData",0x5d);
    g_16b9770[slot]=n+1;
    ClothSync& record = g_16b97a0[slot][n];
    record.frame = frame;
    record.a = a;
    record.b = b;
    record.c = c;
    record.d = d;
    record.flags = flags;
    Unk_SpinLockRelease(&g_16b9780.m_word);
}

// @func 0x008eba80
int sub_08eba80(int frame) { return g_16b9770[frame&3]; }

// @func 0x008eba90
void* sub_08eba90(int frame,int index)
{
    const int64_t f=frame;
    // Q14: pointer-plus-index form keeps the original's base/index registers.
    ClothSync* entry=g_16b97a0[f&3]+index;
    return entry->frame==f ? entry : nullptr;
}

// @func 0x008ebac0
void sub_08ebac0(int frame) { g_16b9770[frame&3]=0; }

// @func 0x008edfd0
void sub_08edfd0(Unk_ClothBody* p) { ClothRelease(p); }

// @func 0x008edfe0
void sub_08edfe0(Unk_ClothBody* p) { ClothRelease(p); }

// @func 0x008ee1d0
void sub_08ee1d0(Unk_ClothBody* p,Process* obj,const Unk_ClothColliderProto* proto)
{
    auto* collider=CB<Unk_ClothCollider*>(p,0x158);
    if (collider) collider->InitExternalBindings(obj,proto);
}

// @func 0x008ee1f0
void sub_08ee1f0(Unk_ClothBody* p)
{
    auto* collider=CB<Unk_ClothCollider*>(p,0x158);
    if (collider) collider->sub_08e6000();
}

// @func 0x008ee210
void SetColliderEdgeEnabled(Unk_ClothBody* p,U32 name,bool enabled)
{
    auto* collider=CB<Unk_ClothCollider*>(p,0x158);
    if (!collider || !collider->m_pProto) return;
    auto* proto=collider->m_pProto;
    // Q14: 64-bit index, compared as 32 bits [V 0x8ee269, 0x8ee270].
    for (U64 i=0;(U32)i<proto->field_1c;++i) {
        auto& e=proto->field_10[i];
        if (e.field_00!=name && e.field_04!=name) continue;
        RECON_ASSERT(proto->field_1c<=64,"m_pCollider->m_edgeEnabledBits.GetMaxBitCount() >= numProtoEdges",
                     CB_FILE,"SetColliderEdgeEnabled",0x17f);
        U64 bit=1ull<<(i&63);
        U64* words=&CB<U64>(p,0x518);
        if (enabled) words[i>>6]|=bit;
        else words[i>>6]&=~bit;
        break;
    }
}

// @func 0x008f0db0
U32 sub_08f0db0()
{
    int n=(int)(GetProcessDeltaTime()/CB<float>(g_16e18f0,0x48))+1;
    return 0x800+0x1400u*(n>10?10:n);
}

// @func 0x008f0df0
float sub_08f0df0(Unk_ClothBody* p)
{
    float x=CB<float>(p,0x504);
    if (g_16e18f0[0x16]) x=CB<float>(g_16e18f0,0x84);
    else if (!(x>=0)) x=CB<float>(CB<void*>(p,0x150),0x24);
    if (CB<U16>(p,0x4f2)) x=0;
    return x*CB<float>(g_16e18f0,0x88);
}

// @func 0x008f0e60
void sub_08f0e60(Unk_ClothBody* p,float x) { CB<float>(p,0x504)=x; }

static inline U32 CBVertices(void* p)
{
    return CB<U16>(CB<void*>(CB<void*>(p,0x150),0x48),0x26);
}

// @func 0x008f0e70
U32 sub_08f0e70(Unk_ClothBody* p)
{
    return 80*CBVertices(p)+48*CB<U16>(CB<void*>(p,0x150),0xb8);
}

// @func 0x008f0ea0
void sub_08f0ea0(Unk_ClothBody* p)
{
    if (!CB<U8>(p,0x520)) return;
    auto** queue=&CB<void*>(p,0x530);
    sub_0b2bc50(queue,0,sub_08f0db0());
    void* owner=CB<void*>(p,0x4e0);
    using Name=const char*(*)(void*);
    char label[32];
    snprintf(label,sizeof label,"Cloth: %s",CB<Name*>(owner,0)[6](owner));
    // [V] label is in rdx, unused by the reconstructed callee.
    sub_0b2bdf0(queue,false);
    CB<U8>(p,0x522)=1;
}

// @func 0x008f1160
void sub_08f1160(Unk_ClothBody* p)
{
    if (!CB<U8>(p,0x522)) return;
    auto** queue=&CB<void*>(p,0x530);
    sub_0b2d130(queue);
    sub_0c84610(4);
    sub_0c84640("Simulate internal time: %.5f\n",1000.*sub_0b2d260(queue));
}

// @func 0x008f11c0
void sub_08f11c0(Unk_ClothBody* p)
{
    if (!CB<U8>(p,0x520)) return;
    void* a=sub_0b43d40(&CB<U64>(p,0x770));
    void* b=sub_0b43d40(&CB<U64>(p,0x790));
    memcpy(CB<void*>(p,0xf0),a,16ull*CB<U32>(p,0x174));
    memcpy(CB<void*>(p,0xf8),b,16ull*CB<U32>(p,0x174));
}

// @func 0x008f1240
void ClothBodyRunJob(uint64_t arg) { sub_08f12d0((Unk_ClothBody*)arg); }

// @func 0x008f1250
void sub_08f1250(Unk_ClothBody* p)
{
    Unk_JobDesc desc={ClothBodyRunJob,(uint64_t)p};
    auto& job=CB<Unk_JobHandle*>(p,0x4e8);
    job=nullptr;
    sub_0c6ad30(&desc,1,&job,"",0,"",2,63);
}

// @func 0x008f20d0
void sub_08f20d0(void* p)
{
    auto& job=CB<Unk_JobHandle*>(p,0x4e8);
    if (job) {
        sub_0c6b090(job,0,0);
        job=nullptr;
    }
    sub_08f1160((Unk_ClothBody*)p);
}

// @func 0x008f36e0
void sub_08f36e0(Unk_ClothBody* p,U32 i,const __m128* v) { __m128* a=CB<__m128*>(p,0xf0); a[i]=*v; }

// @func 0x008f3700
void sub_08f3700(Unk_ClothBody* p,__m128* lo,__m128* hi,const __m128* vel,const __m128* dt,const __m128* pad)
{
    // The copies are made while the arguments are evaluated: the original loads the counts first.
    __m128 a,b;
    sub_09027c0(lo,hi,CB<__m128*>(p,0xf0),vel,CBVertices(p),&(a=*dt),&(b=*pad));
}

static Unk_JobNameRecord g_16bc7a0;
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x008f3760 sym=_GLOBAL__sub_I_cloth_body.cpp
struct InitClothSync {
    InitClothSync() {
        g_16b9760=nullptr;
        for (auto& slot : g_16b97a0) {
            for (auto& record : slot) {
                sub_0b2bc30(&record.a,"Cloth Sync Data");
                record.c = 0;
            }
        }
        __atomic_exchange_n(&g_16b9780.m_word,0,__ATOMIC_SEQ_CST);
        g_16b9780.field_10=0;
        sub_0002570(&g_16bc7a0,"ClothBodyRunJob",ClothBodyRunJob);
    }
} s_initClothSync;
}  // namespace



#include "unk/gnmx.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"

static inline void CBMakeBuffer(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,U32 kind,
                                U32 format,U32 stride,U32 count,U32 param,bool external,U64 address,int line)
{
    void* device=sub_0b3a610();
    U32 usage=external?9:(format==49?5:0);
    if (!kind) buf->CreateRawBuffer(device,Unk_GpuFormat(format),stride,usage,0x84,0,address);
    else buf->Create(device,Unk_GpuFormat(format),stride,count,usage,0,address);
    if (format!=49) {
        static const char* const names[][3]={
            {"cloth-compute-const-buffer","cloth-compute-const-texture","cloth-compute-const-rw-buffer"},
            {"cloth-compute-buffer","cloth-compute-texture","cloth-compute-rw-buffer"},
            {"cloth-compute-rw-buffer","cloth-compute-rw-texture","cloth-compute-rw-rw-buffer"},
            {"cloth-compute-alloc-invalid-buffer","cloth-compute-alloc-invalid-texture","cloth-compute-alloc-invalid-rw-buffer"},
            {"cloth-compute-rw-alloc-invalid-buffer","cloth-compute-rw-alloc-invalid-texture","cloth-compute-rw-alloc-invalid-rw-buffer"}
        };
        auto& n=names[(external && kind)?kind+2:kind];
        sub_0b2db90(buf,n[0]);
        sub_0b2ddd0(&buf->m_view,n[1]);
        sub_0b2ddd0(&buf->m_rwView,n[2]);
    }
    void* view=(void*)buf->m_rwView.m_00;
    sub_0dde5d0((CB<U32>(view,0)&3)==1 ? CB<void*>(view,8):nullptr,param);
    if (!external) {
        U32 bytes=stride*count;
        memset(sub_0b43d40(&buf->m_rwView.m_00),0,bytes);
        CB<U32>(p,0xab8)+=bytes;
    }
    if (slot<0) return;
    if (!kind) {
        RECON_ASSERT(slot<3,"apiSlot < ARRAY_COUNT(m_csConstBuf)",CB_FILE,"InitClothComputeConstantBuffer",line);
        CB<void*>(p,0x8e0+8*slot)=buf->m_pMemory;
    } else if (kind==1) {
        RECON_ASSERT(slot<20,"apiSlot < ARRAY_COUNT(m_csBuf)",CB_FILE,"InitClothComputeBuffer",line);
        CB<void*>(p,0x8f8+8*slot)=buf->m_pMemory;
    } else {
        RECON_ASSERT(slot<11,"apiSlot < ARRAY_COUNT(m_csRwBuf)",CB_FILE,"InitClothComputeRwBuffer",line);
        CB<void*>(p,0x998+8*slot)=buf->m_pMemory;
    }
}

// @func 0x008ee2f0
void sub_08ee2f0(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,Unk_GpuFormat f,U32 bytes,U32 param)
{ CBMakeBuffer(p,slot,buf,0,f.m_value,bytes,1,param,false,0,0x198); }

// @func 0x008ee430
void sub_08ee430(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,Unk_GpuFormat f,U32 stride,U32 n,U32 param)
{ CBMakeBuffer(p,slot,buf,1,f.m_value,stride,n,param,false,0,0x1ad); }

// @func 0x008ee570
void sub_08ee570(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,Unk_GpuFormat f,U32 stride,U32 n,U32 param)
{ CBMakeBuffer(p,slot,buf,2,f.m_value,stride,n,param,false,0,0x1c2); }

// @func 0x008ee6b0
void sub_08ee6b0(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,U64 addr,U32 bytes,U32 param)
{
    // Q14: Create the external buffer directly so the format temporary belongs to this call.
    void* device=sub_0b3a610();
    buf->CreateRawBuffer(device,Unk_GpuFormat(0),bytes,9,0x84,0,addr);
    sub_0b2db90(buf,"cloth-compute-const-buffer");
    sub_0b2ddd0(&buf->m_view,"cloth-compute-const-texture");
    sub_0b2ddd0(&buf->m_rwView,"cloth-compute-const-rw-buffer");
    void* view=(void*)buf->m_rwView.m_00;
    sub_0dde5d0((CB<U32>(view,0)&3)==1 ? CB<void*>(view,8):nullptr,param);
    if (slot<0) return;
    RECON_ASSERT((size_t)slot<3,"apiSlot < ARRAY_COUNT(m_csConstBuf)",CB_FILE,"InitClothComputeConstantBuffer",0x1d1);
    CB<void*[3]>(p,0x8e0)[slot]=buf->m_pMemory;
}

// @func 0x008ee7c0
void sub_08ee7c0(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,U64 addr,U32 stride,U32 n,U32 param)
{ CBMakeBuffer(p,slot,buf,1,0,stride,n,param,true,addr,0x1e0); }

// @func 0x008ee8d0
void sub_08ee8d0(Unk_ClothBody* p,int slot,Unk_RwBuffer* buf,U64 addr,U32 stride,U32 n,U32 param)
{ CBMakeBuffer(p,slot,buf,2,0,stride,n,param,true,addr,0x1ef); }

static inline __m128 CBWorld(void* p,__m128 v)
{
    return (CB<__m128>(p,0)*_mm_set1_ps(v[0])+CB<__m128>(p,16)*_mm_set1_ps(v[1]))+CB<__m128>(p,32)*_mm_set1_ps(v[2])+CB<__m128>(p,48);
}
static inline __m128 CBPerm(__m128 v) { return _mm_shuffle_ps(v,v,9); }
static inline __m128 CBCross(__m128 a,__m128 b) { return CBPerm(a*CBPerm(b)-CBPerm(a)*b); }
static inline float CBDot(__m128 a,__m128 b) { __m128 m=a*b; return (m[0]+m[1])+m[2]; }
static inline float CBInv(float v)
{
    float r=_mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(v)));
    return r+r*(0.f-(v*r-1.f));
}

// @func 0x008ee9e0
bool sub_08ee9e0(Unk_ClothBody* p,const __m128* origin,const __m128* dir,U16* face,float* u,float* v,float* t)
{
    void* lod=CB<void*>(CB<void*>(p,0x150),0x48);
    __m128* verts=CB<__m128*>(p,0xf0);
    U16* indices=CB<U16*>(lod,8);
    bool hit=false;
    float nearest=10000.f;
    for (U32 i=0;i<CB<U16>(lod,0x22);++i) {
        U16* f=indices+8*i;
        __m128 a=CBWorld(p,verts[f[0]]);
        __m128 ab=CBWorld(p,verts[f[1]])-a,ac=CBWorld(p,verts[f[2]])-a;
        __m128 h=CBCross(*dir,ac);
        float det=CBDot(ab,h);
        if (__builtin_fabsf(det)<.00001f) continue;
        float inv=CBInv(det);
        __m128 s=*origin-a;
        float x=inv*CBDot(h,s);
        if (x<0 || x>1) continue;
        __m128 q=CBCross(s,ab);
        float y=inv*CBDot(q,*dir);
        if (y<0 || x+y>1) continue;
        float dist=inv*CBDot(ac,q);
        if (__builtin_signbit(dist) || !(dist<nearest)) continue;
        *t=nearest=dist;
        *u=x;
        *v=y;
        *face=i;
        hit=true;
    }
    return hit;
}

// @func 0x008eecb0
__m128* PositionFromBarycentric(__m128* out,Unk_ClothBody* p,U32 face,float u,float v)
{
    RECON_ASSERT(face<CB<U16>(CB<void*>(CB<void*>(p,0x150),0x48),0x22),"face < m_pProto->m_pLods[0].m_numFaces",CB_FILE,"PositionFromBarycentric",0x339);
    const Unk_934Face* f=&CB<Unk_934Face*>(CB<void*>(CB<void*>(p,0x150),0x48),8)[(U16)face];
    __m128* positions=CB<__m128*>(p,0xf0);
    __m128 a=positions[f->a];
    *out=CBWorld(p,a+_mm_set1_ps(u)*(positions[f->b]-a)+_mm_set1_ps(v)*(positions[f->c]-a));
    return out;
}

static inline const Unk_AnimDataSub28* CBJoints(Unk_ClothBody* p)
{
    return (const Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(CB<NdGameObject*>(p,0x4e0)));
}

// @func 0x008ecbc0
Locator sub_08ecbc0(Unk_ClothBody* p)
{
    return *(const Locator*)sub_09f6a80(CBJoints(p),CB<U16>(p,0x4fc));
}

static inline __m128 CBQuatMul(__m128 a,__m128 b)
{
    __m128 neg=_mm_setzero_ps()-a;
    __m128 x=_mm_shuffle_ps(a,neg,0x1b);
    __m128 y=_mm_blend_ps(neg,a,9);
    __m128 z=_mm_blend_ps(neg,a,10);
    return ((a*_mm_set1_ps(b[3])+x*_mm_set1_ps(b[0]))+_mm_shuffle_ps(y,y,0x4e)*_mm_set1_ps(b[1]))+_mm_shuffle_ps(z,z,0xb1)*_mm_set1_ps(b[2]);
}

// @func 0x008eedd0
Locator sub_08eedd0(Unk_ClothBody* p)
{
    auto* cache=CBJoints(p);
    Locator base=CB<BoundFrame>(CB<void*>(p,0x4e0),0xd0).GetLocatorWs();
    auto& joint=*(const Locator*)sub_09f6a80(cache,CB<U16>(p,0x4fc));
    __m128 v=joint.m_pos.m-base.m_pos.m,q=base.m_rot.m;
    __m128 cross=CBCross(v,q);
    __m128 delta=cross*_mm_set1_ps(q[3])+CBCross(cross,q);
    return Locator(v+(delta+delta),CBQuatMul(_mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0)),joint.m_rot.m));
}


#include "unk/ndlib-util.h"

// @func 0x008ebae0
void sub_08ebae0(Unk_ClothBody* p)
{
    CB<U64>(p,0x518)=0;
    CB<U64>(p,0x528)=0;
    sub_0b2bc30(&CB<U64>(p,0x530),"Cloth Compute Context");
    for (U32 i=0x540;i<0x8e0;i+=32) memset((U8*)p+i,0,24);
    memset((U8*)p+0x8e0,0,0x110);
    for (U32 i=0xa00;i<0xac0;i+=48) {
        sub_0b2bc30((U8*)p+i,"Cloth Sync Data");
        CB<U64>(p,i+16)=0;
    }
}

// @func 0x008edff0
void sub_08edff0(Unk_ClothBody* p,intptr_t delta,uintptr_t lo,uintptr_t hi)
{
    auto* col=CB<Unk_ClothCollider*>(p,0x158);
    // Q14: Reload the collider after its relocation and check the reloaded byte address.
    char* q=(char*)col;
    if (col) {
        col->sub_08e64e0(delta,(char*)lo,(char*)hi);
        q = (char*)CB<Unk_ClothCollider*>(p,0x158);
    }
    if (q >= (char*)lo && q && q < (char*)hi)
        CB<Unk_ClothCollider*>(p,0x158) = (Unk_ClothCollider*)(q + delta);
    const U32 offsets[]={0x4e0,0xf0,0xf8,0x100,0x108,0x130,0x138,0x140,0x110,0x118,0x120,0x128};
    for (U32 off:offsets) {
        auto& addr=CB<uintptr_t>(p,off);
        if (addr && addr>=lo && addr<hi) addr+=delta;
    }
}

// @func 0x008eca80
Locator sub_08eca80(Unk_ClothBody* p)
{
    auto& joint=*(const Locator*)sub_09f6a80(CBJoints(p),CB<U16>(p,0x4fc));
    Locator base=CB<BoundFrame>(CB<void*>(p,0x4e0),0xd0).GetLocatorWs();
    __m128 v=base.m_pos.m-joint.m_pos.m,q=joint.m_rot.m;
    __m128 cross=CBCross(v,q);
    __m128 delta=cross*_mm_set1_ps(q[3])+CBCross(cross,q);
    return Locator(v+(delta+delta),CBQuatMul(_mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0)),base.m_rot.m));
}

// @func 0x008f0f50
void sub_08f0f50(Unk_ClothBody* p)
{
    auto* info=sub_09b1f00();
    if (!CB<U8>(p,0x522)) return;
    int frame=CB<int>(info,0);
    void* anim=sub_07dea90(CB<Process*>(p,0x4e0));
    auto& labels=CB<U64*>(anim,0x130);
    RECON_ASSERT(labels,"pAnimData->m_pClothSkinningBoneMatsLabels != NULL",CB_FILE,"ComputeClose",0x5ee);
    void** queue=&CB<void*>(p,0x530);
    sub_0b2c500(queue,labels+CB<U32>(p,0x524),0);
    sub_0b2cfa0(queue,0);
    U64 q=g_16e18f0[4]?(U64)&g_16b9760:CB<U64>(p,0x528);
    AddSyncData(frame,CB<U64>(p,0x530),CB<U64>(p,0x538),q,(U64)(labels+CB<U32>(p,0x524)),0);
    CB<U8>(p,0x522)=0;
}

static inline __m128 CBToLocal(void* p,__m128 dir,const __m128* origin=nullptr)
{
    __m128 x=CB<__m128>(p,0),y=CB<__m128>(p,16),z=CB<__m128>(p,32);
    __m128 a=CBCross(y,z),b=CBCross(z,x),c=CBCross(x,y);
    // The affine inverse clears the reciprocal's W lane before scaling the
    // transposed cofactors. This also applies when the determinant is zero.
    __m128 inv=_mm_blend_ps(_mm_set1_ps(CBInv(CBDot(z,c))),_mm_setzero_ps(),8);
    __m128 lo=_mm_unpacklo_ps(a,b),hi=_mm_unpackhi_ps(a,b);
    __m128 r0=_mm_shuffle_ps(lo,c,0x04);
    __m128 r1=_mm_shuffle_ps(lo,c,0x1e);
    __m128 r2=_mm_shuffle_ps(hi,c,0x24);
    __m128 result=(r2*inv)*_mm_set1_ps(dir[2])
                 +((r0*inv)*_mm_set1_ps(dir[0])+(r1*inv)*_mm_set1_ps(dir[1]));
    if (origin) {
        // For points, the translation is formed from the unscaled cofactors
        // before multiplying by the reciprocal determinant (0x8ef03c).
        __m128 t=_mm_setzero_ps()-*origin;
        __m128 tr=r2*_mm_set1_ps(t[2])+(r0*_mm_set1_ps(t[0])+r1*_mm_set1_ps(t[1]));
        result=(tr*inv+_mm_setr_ps(0,0,0,1))+result;
    }
    return result;
}

// @func 0x008f3370
void sub_08f3370(Unk_ClothBody* p,U64 face,const __m128* impulse,float u,float v)
{
    void* lod=CB<void*>(CB<void*>(p,0x150),0x48);
    U16* f=CB<U16*>(lod,8)+8*face;
    float w=(1.f-u)-v;
    w=w>0?(w>1?1:w):0;
    float inv=CBInv((u*u+w*w)+v*v);
    __m128 delta=CBToLocal(p,*impulse);
    __m128* vel=CB<__m128*>(p,0xf8);
    vel[f[0]]+=_mm_set1_ps(inv)*(_mm_set1_ps(w)*delta);
    vel[f[1]]+=_mm_set1_ps(inv)*(_mm_set1_ps(u)*delta);
    vel[f[2]]+=_mm_set1_ps(inv)*(_mm_set1_ps(v)*delta);
}

// @func 0x008f3540
void sub_08f3540(void* p,void* out)
{
    __m128* normals=(__m128*)out;
    memset(out,0,16*CBVertices(p));
    void* lod=CB<void*>(CB<void*>(p,0x150),0x48);
    __m128* pos=CB<__m128*>(p,0xf0);
    for (U32 i=0;i<CB<U16>(lod,0x22);++i) {
        U16* f=CB<U16*>(lod,8)+8*i;
        __m128 a=pos[f[0]];
        __m128 n=CBCross(pos[f[1]]-a,pos[f[2]]-a);
        normals[f[0]]+=n;
        normals[f[1]]+=n;
        normals[f[2]]+=n;
    }
    for (U32 i=0;i<CB<U16>(lod,0x26);++i) {
        __m128 n=normals[i];
        float d=CBDot(n,n),r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(d)));
        n*=_mm_set1_ps(r+(r*.5f)*(0.f-((r*r)*d-1.f)));
        normals[i]=(CB<__m128>(p,0)*_mm_set1_ps(n[0])+CB<__m128>(p,16)*_mm_set1_ps(n[1]))+CB<__m128>(p,32)*_mm_set1_ps(n[2]);
    }
}


#include "unk/msg.h"

struct CBAnchor { int source; float distance; };

// @func 0x008ecc10
void sub_08ecc10(Unk_ClothBody* p)
{
    void* proto=CB<void*>(p,0x150);
    void* lod=CB<void*>(proto,0x48);
    auto* anchors=CB<CBAnchor*>(p,0x108);
    for (U32 i=0;i<CB<U16>(lod,0x26);i++)
        anchors[i]=CB<float*>(proto,0x58)[i]>=.05f ? CBAnchor{(int)i,0} : CBAnchor{-1,__FLT_MAX__};
    bool changed;
    do {
        changed=false;
        for (U32 i=0;i<CB<U16>(lod,0x20);++i) {
            U16* edge=CB<U16*>(lod,0)+8*i;
            auto& a=anchors[edge[0]];
            auto& b=anchors[edge[1]];
            float length=CB<float>(edge,4);
            if (b.distance>a.distance+length) {
                b={a.source,a.distance+length};
                changed=true;
            } else if (a.distance>b.distance+length) {
                a={b.source,b.distance+length};
                changed=true;
            }
        }
    } while (changed);
}

// Group constraints such that a vertex is touched once per pass.
// The scratch boundary list also needs the sentinel at index numGroups.
template<bool bend> static inline void CBGroupConstraints(Unk_ClothBody* p)
{
    auto* allocator=(Unk_Allocator_14f44d8*)sub_0c7d340();
    ScopedTempAllocator temp("",0,"");
    U32 n=CB<U32>(p,bend?0x1c8:0x180);
    U8* used=new U8[n];
    U32* order=new U32[n];
    U32* ends=new U32[n+1];
    U8* marked=new U8[CB<U32>(p,0x174)];
    memset(used,0,n);
    U32 done=0,groups=0,index=0;
    ends[0]=0;
    while (done<n) {
        void* proto=CB<void*>(p,0x150);
        void* lod=CB<void*>(proto,0x48);
        memset(marked,0,CB<U16>(lod,0x26));
        for (U32 i=0;i<n;++i) {
            if (used[i]) continue;
            U16* v=bend?CB<U16*>(proto,0x60)+16*i:CB<U16*>(lod,0)+8*i;
            if (!bend && v[0]==v[1]) { ++done; used[i]=1; }
            if (marked[v[0]] || marked[v[1]] || (bend && (marked[v[2]] || marked[v[3]]))) continue;
            marked[v[0]]=marked[v[1]]=1;
            if (bend) marked[v[2]]=marked[v[3]]=1;
            ++done;
            used[i]=1;
            order[index++]=i;
        }
        ends[++groups]=index;
    }
    CB<U32>(p,bend?0x1d0:0x1cc)=groups;
    auto& dst=CB<U32*>(p,bend?0x120:0x110);
    auto& ranges=CB<U32*>(p,bend?0x128:0x118);
    dst=(U32*)allocator->vf_48(n*4,4,"",0,"");
    ranges=(U32*)allocator->vf_48(groups*8,4,"",0,"");
    memcpy(dst,order,4ull*n);
    for (U32 i=0;i<groups;i++) {
        ranges[i*2]=ends[i];
        ranges[i*2+1]=ends[i+1]-ends[i];
    }
}

// @func 0x008ecd30
void sub_08ecd30(Unk_ClothBody* p) { CBGroupConstraints<false>(p); }

// @func 0x008ecf70
void sub_08ecf70(Unk_ClothBody* p) { CBGroupConstraints<true>(p); }



#include "unk/camera.h"

static inline void CBMatrix(__m128* m,const Locator& loc)
{
    __m128 q=loc.m_rot.m,t=q+q,y=CBPerm(q),z=_mm_shuffle_ps(q,q,0x12);
    __m128 w=_mm_set1_ps(t[3]),sq=q*t;
    __m128 diagonal=_mm_set1_ps(1)-CBPerm(sq)-_mm_shuffle_ps(sq,sq,0x12);
    __m128 a=y*t-z*w,b=z*t+y*w;
    m[0]=_mm_setr_ps(diagonal[0],b[1],a[2],0);
    m[1]=_mm_setr_ps(a[0],diagonal[1],b[2],0);
    m[2]=_mm_setr_ps(b[0],a[1],diagonal[2],0);
    m[3]=_mm_blend_ps(loc.m_pos.m,_mm_set1_ps(1),8);
}

// @func 0x008f0590
void sub_08f0590(Unk_ClothBody* p,void* mats,const __m128* bind)
{
    auto* proto=CB<void*>(p,0x150);
    U32 count=CB<U16>(proto,0xbc),mapCount=CB<U16>(proto,0xba);
    U32 faces=CB<U16>(CB<void*>(proto,0x48),0x22);
    ScopedTempAllocator temp("",0,"");
    U32 bytes=count*52;
    U8* scratch=new U8[bytes];
    if (g_16e18f0[1]) {
        OutputJoints(p,mats,bind,scratch,bytes);
        return;
    }
    __m128 frame[4];
    CBMatrix(frame,sub_08eedd0(p));
    proto=CB<void*>(p,0x150);
    sub_0901c00((__m128*)mats,frame,bind,CB<__m128*>(p,0xf0),count,
                CB<Unk_934Face*>(CB<void*>(proto,0x48),8),CB<Unk_934Basis*>(proto,0x98),
                faces,CB<Unk_934Binding*>(proto,0xa0),mapCount,scratch,bytes);
}

static inline void CBAddress(U32* descriptor,void* data)
{
    descriptor[0]=(U32)(uintptr_t)data;
    descriptor[1]=(descriptor[1]&0xfffff000u)|(((uintptr_t)data>>32)&4095);
}

static inline bool CBCameraChanged()
{
    auto* camera=sub_0748060(0);
    return CB<U8>(camera,0x113) || CB<U8>(camera,0x114) || CB<U8>(camera,0x112);
}

void sub_08f15f0(Unk_ClothBody*,const __m128*,void*,void*);

// @func 0x008f12d0
void sub_08f12d0(Unk_ClothBody* p)
{
    void* anim=sub_07dea90(CB<Process*>(p,0x4e0));
    void* mats=CB<void*>(anim,0x108);
    void* previous=CB<void*>(anim,0x110);
    CBAddress(CB<U32*>(p,0x8a0),mats);
    float dt=GetProcessDeltaTime();
    auto& frame=CB<U64>(p,0x9f0);
    if (dt!=0 || CBCameraChanged()) ++frame;
    auto** ring=&CB<void*>(p,0x4b8);
    if (p->field_1d8) {
        memcpy(ring[frame%5],mats,48ull*CB<U32>(p,0x1b0));
        CB<void*>(anim,0x128)=ring[(frame-1)%5];
    }
    CBAddress(CB<U32*>(p,0x8c0),ring[frame%5]);
    auto& active=CB<U8>(p,0x520);
    auto& wasActive=CB<U8>(p,0x521);
    auto& upload=CB<U8>(p,0x523);
    wasActive=active;
    active=g_16e18f0[1] && g_16e18f0[2];
    if (active && !wasActive) upload=1;
    if (upload) {
        memcpy(sub_0b43d40(&CB<U64>(p,0x770)),CB<void*>(p,0xf0),16ull*CB<U32>(p,0x174));
        memcpy(sub_0b43d40(&CB<U64>(p,0x790)),CB<void*>(p,0xf8),16ull*CB<U32>(p,0x174));
        upload=0;
    }
    CB<U64>(p,0x160)=0;
    if (active) sub_08f0ea0(p);
    __m128 step=_mm_set1_ps(dt);
    sub_08f15f0(p,&step,mats,previous);
    if (dt!=0 && CB<U8>(p,0x522) && g_16e18f0[4]) return;
    if (CB<void*>(CB<void*>(p,0x150),0xa0))
        sub_08f0590(p,mats,sub_09f6910((Unk_AnimDataSub28*)((U8*)anim+0x28)));
    sub_08f0f50(p);
}

static inline float CBLength(__m128 v)
{
    float s=CBDot(v,v);
    if (!(s>=__FLT_MIN__)) return 0;
    float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(s)));
    return s*(r+(r*.5f)*(0.f-((r*r)*s-1.f)));
}

static inline __m128 CBRecip(__m128 v)
{
    __m128 r=_mm_rcp_ps(v);
    return r+r*(_mm_setzero_ps()-(v*r-_mm_set1_ps(1)));
}

// @func 0x008f2c80
void sub_08f2c80(Unk_ClothBody* p,const __m128* step,const __m128* pos,__m128* vel,void* settings)
{
    void* proto=CB<void*>(p,0x150);
    U32 count=CB<U16>(proto,0xb2);
    if (!count) return;
    __m128 strength=_mm_set1_ps(CB<float>(settings,0x8c)),dt=*step,invDt=CBRecip(dt);
    for (U32 i=0;i<count;++i) {
        U16* ix=CB<U16*>(proto,0x60)+i*16;
        U32 a=ix[0],b=ix[1],c=ix[2],d=ix[3];
        __m128 edge=pos[b]-pos[a],s=pos[c]-pos[a],t=pos[d]-pos[a];
        __m128 n=CBCross(edge,s),m=CBCross(edge,t);
        float lenN=CBLength(n),lenM=CBLength(m);
        __m128 invN=_mm_set1_ps(lenN==0?0:CBInv(lenN)),invM=_mm_set1_ps(lenM==0?0:CBInv(lenM));
        n*=invN;
        m*=invM;
        __m128 zero=_mm_setzero_ps();
        float angle=-CBDot(n,m);
        __m128 k=_mm_set1_ps(angle);
        __m128 gc=(CBCross(edge,m)+CBCross(n,edge)*k)*invN;
        __m128 gd=(CBCross(edge,n)+CBCross(m,edge)*k)*invM;
        __m128 gb=zero-(CBCross(s,m)+CBCross(n,s)*k)*invN-(CBCross(t,n)+CBCross(m,t)*k)*invM;
        __m128 ga=zero-gb-gc-gd;
        float rate=((CBDot(vel[a],ga)+CBDot(vel[b],gb))+CBDot(vel[c],gc))+CBDot(vel[d],gd);
        __m128 correction=_mm_min_ps(zero,(k+_mm_set1_ps(rate)*dt)+_mm_set1_ps(.9f))*strength*invDt;
        float norm=((CBDot(ga,ga)+CBDot(gb,gb))+CBDot(gc,gc))+CBDot(gd,gd);
        __m128 inv=_mm_set1_ps(norm==0?0:CBInv(norm));
        vel[a]+=(ga*correction)*inv;
        vel[b]+=(gb*correction)*inv;
        vel[c]+=(gc*correction)*inv;
        vel[d]+=(gd*correction)*inv;
    }
}


static inline __m128 CBSplat(void* p,U32 off) { return _mm_set1_ps(CB<float>(p,off)); }

// @func 0x008ef510
void sub_08ef510(Unk_ClothBody* p,const __m128* dt,U32 step,U32 steps,void*,U8* cfg)
{
    void* proto=CB<void*>(p,0x150);
    void* lod=CB<void*>(proto,0x48);
    U32 n=CB<U16>(lod,0x26),links=CB<U16>(lod,0x20),faces=CB<U16>(lod,0x22);
    ScopedTempAllocator temp("",0,"");
    auto* tmp=(__m128*)operator new[]((n*64+448)&0x7ffe00);
    auto* col=cfg[0x10]?CB<Unk_ClothCollider*>(p,0x158):nullptr;
    void* contacts=cfg[0x15]?CB<void*>(proto,0x88):nullptr;
    bool extended=g_16e18f0[0x1d] || CB<U8>(g_1524a70.field_00,0x2e7d);
    __m128 scale=_mm_set1_ps(cfg[0x16]?CB<float>(cfg,0x5c)/CB<float>(proto,0x18):1.f);
    bool skip=CB<U8>(p,0x4f7) || (extended && CB<float>(p,0x500)>.999f);
    __m128* pos=CB<__m128*>(p,0xf0);
    __m128* vel=CB<__m128*>(p,0xf8);
    auto* mass=CB<float*>(proto,0x50);
    if (CB<U8>(p,0x4f8) && CB<float>(cfg,0x140)>0) {
        __m128 start=CBSplat(cfg,0x140),spacing=CBSplat(cfg,0x144);
        sub_0902840(pos,vel,mass,&start,&spacing,n,15);
    }
    auto* edges=CB<Unk_934Spring*>(lod,0);
    auto* rest=CB<float*>(p,0x100);
    auto* elapsed=&CB<float>(p,0x160);
    __m128 h=*dt,base=CB<__m128>(p,0x3f0),spring=CB<__m128>(p,0x390);
    __m128 drag=CB<__m128>(p,0x3a0),bend=CB<__m128>(p,0x3c0);
    __m128 damping=CB<__m128>(p,0x3b0),tol=CB<__m128>(p,0x3d0);
    sub_08fd820(&h,pos,vel,tmp,mass,edges,rest,links,CB<Unk_934Bend*>(proto,0x60),CB<U16>(proto,0xb2),
                n,CB<U32>(cfg,extended?0xd8:0xd4),&base,&spring,&drag,&bend,&damping,&tol,elapsed);
    if (!skip) {
        h=*dt;
        __m128 strength=CBSplat(cfg,0x8c),one=_mm_set1_ps(1),a=CBSplat(cfg,0xc4);
        __m128 b=CBSplat(cfg,0xc8),cap=_mm_set1_ps(10000),friction=cfg[0x16]?CBSplat(cfg,0x80):CBSplat(proto,0x20);
        sub_08feb10(p,&h,col,pos,vel,mass,tmp,n,CB<Unk_934Tether*>(p,0x108),edges,rest,links,
                    CB<Unk_934Face*>(lod,8),faces,contacts,cfg[0x15]?CB<U16>(proto,0xb4):0,
                    step,&scale,&strength,CB<U32>(cfg,0x110),&one,steps,&a,&b,&cap,
                    CB<U32>(cfg,extended?0xf8:0xf4),CB<U32>(cfg,0xf0),CB<U32>(cfg,0xd0),
                    cfg[0x13],&friction,elapsed);
    }
    for (U32 i=0;i<n;++i) pos[i]+=*dt*vel[i];
}

#include "unk/ndlib-fx.h"
void sub_08efb00(Unk_ClothBody*,const __m128*,void*,void*,void*,U32,U32,U8*,float);

static inline void CBColliderBuffer(Unk_ClothBody* p,U32 index,U32 capacity,void* src,U32 count)
{
    Unk_RwBuffer buf={};
    sub_08ee430(p,index,&buf,Unk_GpuFormat(49),16,capacity,16);
    memcpy(sub_0b43d40(&buf.m_rwView.m_00),src,16ull*count);
}

// @func 0x008f0870
void sub_08f0870(Unk_ClothBody* p,const __m128* dt,U32 steps,void* mats,void* prev,void* frame,void*,const __m128* matrix)
{
    GetProcessDeltaTime();
    if (!CB<U8>(p,0x520) && CB<U8>(p,0x521))
        sub_092af60(p,mats,(__m128*)p,0);
    if (CB<U8>(p,0x522)) {
        auto* col=CB<void*>(p,0x158);
        U32 count=CB<U32>(col,0x58);
        CBColliderBuffer(p,5,count,CB<void*>(col,0x88),count);
        CBColliderBuffer(p,6,count,CB<void*>(col,0x78),count);
        CBColliderBuffer(p,7,CB<U32>(col,0x5c),CB<void*>(col,0x48),CB<U32>(p,0x474));
    }
    auto* cfg=g_16e18f0;
    if (CB<U8>(p,0x522) && cfg[4]) {
        U32 n=CB<U32>(p,0x174);
        const U32 offsets[]={0x198,0x1a4,0x1bc};
        for (auto off:offsets) if (CB<U32>(p,off)>n) n=CB<U32>(p,off);
        RECON_ASSERT((int)n<=512,"false",CB_FILE,"SimulateInternal",0x4a8);
        U32 slot=(int)n<=64?0:n<=128?1:n<=256?2:3;
        void** queue=&CB<void*>(p,0x530);
        SetCsShader(queue,CB<void**>(g_1a75f30,0x398+8*slot));
        sub_0b2c120(queue,0,3,(const void* const*)((U8*)p+0x8e0));
        sub_0b2c1f0(queue,0,20,(const void* const*)((U8*)p+0x8f8));
        sub_0b2c2c0(queue,0,11,(const void* const*)((U8*)p+0x998));
        sub_0b2c400(queue,1,1,1,nullptr);
        return;
    }
    bool moving=CB<U32>(p,0x47c)!=0;
    if (cfg[1]) {
        if (moving) sub_092a8e0(p);
        else sub_092a7a0(p);
    } else {
        __m128 h=*dt;
        if (moving) sub_09025a0(CB<__m128*>(p,0xf0),CB<__m128*>(p,0xf8),CBVertices(p),matrix,&h);
        else sub_0902540(CB<__m128*>(p,0xf0),CBVertices(p),matrix);
    }
    for (U32 i=0;i<steps;++i) {
        CB<U32>(p,0x4a0)=i;
        CB<__m128>(p,0x490)=_mm_set1_ps(float(steps-i))*CB<__m128>(p,0x2f0);
        if (CB<U8>(p,0x522)) {
            Unk_RwBuffer buf={};
            sub_08ee2f0(p,2,&buf,Unk_GpuFormat(49),32,16);
            memcpy(sub_0b43d40(&buf.m_rwView.m_00),(U8*)p+0x490,32);
        }
        if (cfg[1]) {
            sub_092b460(p,mats,prev);
            sub_092c450(p);
            sub_092f820(p);
        } else {
            __m128 h=CB<__m128>(p,0x2f0);
            sub_08efb00(p,&h,mats,prev,frame,i,steps,cfg,1.f);
            h=CB<__m128>(p,0x2f0);
            sub_08ef510(p,&h,i,steps,nullptr,cfg);
        }
    }
}


// @func 0x008efb00
void sub_08efb00(Unk_ClothBody* p,const __m128* dt,void* mats,void* prev,void* transform,
                        U32 index,U32 steps,U8* cfg,float scale)
{
    void* proto=CB<void*>(p,0x150);
    void* lod=CB<void*>(proto,0x48);
    U32 matrices=CB<U16>(proto,0xb8),n=CBVertices(p),faces=CB<U16>(lod,0x22),links=CB<U16>(lod,0x20);
    ScopedTempAllocator temp("",0,"");
    U32 bytes=48*(((n+3)&~3u)+matrices);
    U8* scratch=new U8[bytes];
    if (!CB<U8>(p,0x4f2)) prev=nullptr;
    __m128 wind={},world=CB<__m128>(p,0x80);
    if (CBLength(world)>.00001f && CB<U16>(proto,0xba)) wind=CBToLocal(transform,world);
    __m128 h=*dt;
    if (cfg[0x18]) h*=_mm_set1_ps((float)steps);
    float cutoff=CB<float>(cfg,0xb8);
    if (!(cutoff>CB<float>(p,0x500))) cutoff=CB<float>(p,0x500);
    auto* pos=CB<__m128*>(p,0xf0);
    auto* vel=CB<__m128*>(p,0xf8);
    auto* source=CB<__m128*>(proto,0x40);
    auto* influences=CB<U16*>(proto,0xa8);
    __m128 frame[4],old[4];
    if (prev) {
        CBMatrix(frame,sub_08eca80(p));
        CBMatrix(old,CB<Locator>(p,0xd0));
        sub_0901460(pos,vel,(__m128*)mats,(__m128*)prev,influences,frame,old,source,n,CB<U32>(p,0x1d4));
    }
    if (CBLength(wind)>.00001f) {
        __m128 zero={},boost=CBSplat(proto,0x1c);
        sub_0901a50(vel,CB<Unk_934Face*>(lod,8),faces,pos,CB<float*>(proto,0x50),&wind,&zero,&zero,&boost,&h);
    }
    float floor=CB<U8>(p,0x4f7)?1.f:0.f;
    if (floor>cutoff) cutoff=floor;
    if (scale!=1.f) for (U32 i=0;i<n;++i) vel[i]*=_mm_set1_ps(scale);
    CBMatrix(frame,sub_08eca80(p));
    sub_0900f20(&h,vel,CB<float*>(p,0x100),pos,source,CB<float*>(proto,0x58),n,
                (Unk_946Matrix*)mats,matrices,CB<Unk_934Spring*>(lod,0),links,(Unk_946Influence*)influences,
                frame,cfg[0x18]?0:index,cfg[0x18]?1:steps,scratch,bytes,CB<U32>(p,0x1d4),cutoff,CB<float>(cfg,0xbc));
}

static inline __m128 CBSlerp(__m128 a,__m128 b,float t)
{
    return sub_0cd19b0(Unk_Vec4(a),Unk_Vec4(b),Unk_Vec4(_mm_set1_ps(t))).m;
}

// @func 0x008eef10
void sub_08eef10(Unk_ClothBody* p,__m128* current,const __m128* previous,__m128* out,
                 __m128* velocity,const __m128* blend,const __m128* rate,float dt)
{
    auto* cfg=g_16e18f0;
    __m128 identity=_mm_setr_ps(0,0,0,1),zero={};
    Unk_Mat44 relative;
    for (U32 i=0;i<3;i++) relative.row[i].m=_mm_blend_ps(CBToLocal(current,previous[i]),zero,8);
    __m128 translation=CBToLocal(current,previous[3],current+3);
    relative.row[3].m=_mm_blend_ps(translation,identity,8);
    __m128 delta=previous[3]-current[3];
    float low=dt*CB<float>(cfg,0x64),high=dt*CB<float>(cfg,0x68);
    float x=(CBLength(delta)-low)/(high-low);
    float fraction=(x>0?(x<1?x:1.f):0.f)*.75f;
    __m128 motion=delta*CBSplat(cfg,0x6c)*_mm_set1_ps(fraction);
    float cap=CB<float>(cfg,0x74),maxSpeed=CB<float>(p,0x50c),len=CBLength(motion);
    *velocity=_mm_set1_ps((maxSpeed<cap?maxSpeed:cap)*CBInv(cap>len?cap:len))*motion;
    Unk_Vec4 q;
    sub_0cd1060(&q,relative);
    __m128 pos=relative.row[3].m;
    pos=(pos+(zero-pos)*_mm_set1_ps(fraction))*_mm_set1_ps((*blend)[0]);
    __m128 rot=CBSlerp(identity,CBSlerp(q.m,identity,fraction),(*blend)[0]);
    if (!CB<U32>(p,0x47c)) {
        auto& last=CB<Locator>(p,0xb0);
        __m128 diff=pos-last.m_pos.m;
        float limit=dt*(*rate)[0],distance=CBLength(diff);
        float t=limit*CBInv(distance>limit?distance:limit);
        pos=last.m_pos.m+_mm_set1_ps(t)*diff;
        rot=CBSlerp(last.m_rot.m,rot,t);
    }
    auto& result=CB<Locator>(p,0xb0);
    result.m_pos.m=pos;
    result.m_rot.m=rot;
    CBMatrix(out,result);
}


#include <math.h>

static inline void CBWind(Unk_ClothBody* p,__m128 wind,__m128 dt)
{
    U8* cfg=g_16e18f0;
    if (!cfg[0xf]) { CB<__m128>(p,0x80)=_mm_setzero_ps(); return; }
    if (CB<U8>(p,0x4f4)) wind=CBSplat(cfg,0x124)*CB<__m128>(p,0xa0);
    else if (CB<U8>(p,0x4f5)) wind+=CB<__m128>(p,0x90)*dt;
    if (CB<float>(cfg,0x150)>0) {
        float angle=fmodf(CB<float>(cfg,0x14c),360.f);
        if (angle< -180) angle+=360;
        else if (angle>180) angle-=360;
        float half=angle*.01745329238474369f*.5f;
        float s=sinf(half),c=cosf(half);
        wind+=CBSplat(cfg,0x150)*_mm_setr_ps(2*(s*c),0,1-2*(s*s),0);
    }
    CB<__m128>(p,0x80)=wind*CBSplat(p,0x508);
    __m128 scale=CBSplat(cfg,0x154)*(CBSplat(cfg,0x70)*_mm_set1_ps(CBLength(wind)));
    float x=sub_0c6f700()-.5f,y=sub_0c6f700()-.5f,z=sub_0c6f700()-.5f;
    CB<__m128>(p,0x80)+=_mm_setr_ps(x,y,z,y)*scale;
}

// @func 0x008f15f0
void sub_08f15f0(Unk_ClothBody* p,const __m128* dt,void* mats,void* prev)
{
    U8* cfg=g_16e18f0;
    auto& reset=CB<U8>(p,0x4f0);
    if (!cfg[0] || g_1524d10[0x2e]) { reset=1; return; }
    auto& col=CB<Unk_ClothCollider*>(p,0x158);
    auto& bits=CB<U64>(p,0x518);
    if (col && CB<U64>(col,0xb0)!=bits) col->sub_08e6400(&bits);
    __m128* current=(__m128*)p;
    CBMatrix(current,sub_08ecbc0(p));
    auto& jump=CB<U8>(p,0x4f2);
    if (CBCameraChanged()) jump=1;
    float distance=CBLength(current[3]-current[7]),inv=CBInv((*dt)[0]);
    float speed=distance*inv;
    float accel=__builtin_fabsf(speed-CB<float>(p,0x510))*inv;
    CB<float>(p,0x510)=speed;
    if (accel>600 || distance>4) jump=1;
    auto& countdown=CB<U16>(p,0x4fe);
    if ((!cfg[12] && (CB<float>(p,0x168)>10 || CB<float>(p,0x16c)>10)) || cfg[0x199] || reset || countdown) {
        sub_092af60(p,mats,current,0);
        jump=0;
    } else if (jump) {
        memset(CB<void*>(p,0xf8),0,16*CBVertices(p));
        memcpy(current+4,current,64);
        jump=1;
        CB<__m128>(p,0xb0)=CB<__m128>(p,0x160)=_mm_setzero_ps();
        CB<U32>(p,0x170)=0;
        CB<__m128>(p,0xc0)=_mm_setr_ps(0,0,0,1);
        CB<U32>(p,0x478)=1;
        CB<U32>(p,0x47c)=0;
        CB<float>(p,0x510)=0;
        if (!CB<U8>(p,0x4f4)) CB<__m128>(p,0x80)=_mm_setzero_ps();
        if (col) {
            memcpy(col,(U8*)col+0x20,32);
            memcpy(CB<void*>(col,0x88),col->field_78,16ull*col->field_60);
            memcpy(CB<void*>(col,0x80),col->field_78,16ull*col->field_60);
        }
    }
    if ((*dt)[0]>.00001f) {
        if (CB<U8>(p,0x4f3)) sub_092af60(p,mats,current,1);
        if (countdown) --countdown;
        Unk_Mat44 transform;
        __m128* matrix=(__m128*)&transform;
        __m128 motion,blend=_mm_set1_ps(sub_08f0df0(p)),rate=CBSplat(cfg,0x60);
        sub_08eef10(p,current,current+4,matrix,&motion,&blend,&rate,(*dt)[0]);
        CBWind(p,motion,*dt);
        if (col) col->sub_08e6130(transform);
        int n=(int)((*dt)[0]*CBInv(CB<float>(cfg,0x48)))+1;
        if (n>10) n=10;
        sub_08f2150(p,n,p,matrix,(*dt)[0]);
        __m128 h=*dt;
        sub_08f0870(p,&h,n,mats,prev,p,nullptr,matrix);
        memcpy(current+4,current,64);
        CB<U32>(p,0x47c)=CB<U32>(p,0x478);
        CB<U32>(p,0x478)=0;
        jump=CB<U8>(p,0x4f3)=reset=0;
    } else {
        __m128 identity[4]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}};
        sub_08f2150(p,0,p,identity,0.f);
    }
    CB<Locator>(p,0xd0)=sub_08eca80(p);
}


// @func 0x008f2150
void sub_08f2150(Unk_ClothBody* p,int steps,void* frame,const __m128* matrix,float seconds)
{
    auto* cfg=g_16e18f0;
    auto* proto=CB<void*>(p,0x150);
    bool overrideData=cfg[0x16]!=0;
    __m128 full=_mm_set1_ps(seconds),dt=full*CBRecip(_mm_set1_ps((float)steps));
    CB<U32>(p,0x460)=steps;
    CB<__m128>(p,0x2e0)=full;
    CB<__m128>(p,0x2f0)=dt;
    CB<__m128>(p,0x300)=cfg[0x18]?full:dt;
    CB<U32>(p,0x464)=CB<U32>(cfg,0xf4);
    CB<U32>(p,0x468)=CB<U32>(cfg,0xf0);
    CB<U32>(p,0x46c)=CB<U32>(cfg,0xd0);
    CB<U32>(p,0x470)=CB<U32>(cfg,0xd4);
    CB<__m128>(p,0x310)=overrideData?CBSplat(cfg,0x80):CBSplat(proto,0x20);
    CB<__m128>(p,0x320)=CBSplat(cfg,0xc4);
    CB<__m128>(p,0x330)=CBSplat(cfg,0xc8);
    CB<__m128>(p,0x340)=_mm_set1_ps(10000);
    float ratio=overrideData?CB<float>(cfg,0x5c)/CB<float>(proto,0x18):1.f;
    CB<__m128>(p,0x350)=_mm_set1_ps(ratio);
    CB<__m128>(p,0x360)=CBSplat(cfg,0x8c);
    __m128 one=_mm_set1_ps(1);
    CB<__m128>(p,0x370)=one;
    auto* col=CB<Unk_ClothCollider*>(p,0x158);
    __m128 limit=_mm_set1_ps(10000);
    if (col) {
        for (U32 i=0;i<col->field_64;i++) {
            auto& e=col->field_48[i];
            limit=_mm_min_ps(limit,_mm_set1_ps(e.field_00));
            limit=_mm_min_ps(limit,_mm_set1_ps(e.field_04));
        }
        limit=limit*_mm_set1_ps(.95f)*CBRecip(dt*_mm_set1_ps((float)CB<U32>(p,0x46c)));
    }
    CB<__m128>(p,0x380)=limit;
    // [V 0x8f2394, 0x8f23a3] original reads both counts even on the null path.
    // Valid simulation input must supply a collider.
    CB<U32>(p,0x474)=col->field_64+col->field_70;
    __m128 gravity=CBToLocal(frame,_mm_setr_ps(0,1,0,0));
    CB<__m128>(p,0x3f0)=(one-CBSplat(proto,0x2c))*(_mm_set1_ps(-CB<float>(cfg,0x58))*gravity);
    CB<__m128>(p,0x390)=_mm_set1_ps(1.f/ratio);
    CB<__m128>(p,0x3a0)=overrideData?CBSplat(cfg,0x78):CBSplat(proto,0x1c);
    CB<__m128>(p,0x3b0)=overrideData?CBSplat(cfg,0xb4):CBSplat(proto,0x14);
    CB<__m128>(p,0x3c0)=overrideData?CBSplat(cfg,0xb0):CBSplat(proto,0x10);
    CB<__m128>(p,0x3d0)=CBSplat(cfg,0xdc);
    CB<__m128>(p,0x3e0)=one;
    __m128 wind=CB<__m128>(p,0x80);
    CB<__m128>(p,0x400)=CBLength(wind)>.00001f && CB<U16>(proto,0xba)?CBToLocal(p,wind):_mm_setzero_ps();
    memset((U8*)p+0x410,0,32);
    __m128 floor=CB<U8>(p,0x4f7)?one:_mm_setzero_ps();
    CB<__m128>(p,0x430)=_mm_max_ps(floor,_mm_max_ps(CBSplat(cfg,0xb8),CBSplat(p,0x500)));
    CB<__m128>(p,0x440)=CBSplat(cfg,0xc0);
    CB<__m128>(p,0x450)=CBSplat(cfg,0xbc);
    memcpy((U8*)p+0x1e0,matrix,64);
    CBMatrix(&CB<__m128>(p,0x220),sub_08eca80(p));
    CBMatrix(&CB<__m128>(p,0x260),CB<Locator>(p,0xd0));
    CBMatrix(&CB<__m128>(p,0x2a0),sub_08eedd0(p));
    CB<U32>(p,0x480)=cfg[0x199] || CB<U8>(p,0x4f0);
    if (CB<U8>(p,0x522)) {
        Unk_RwBuffer buf={};
        sub_08ee2f0(p,1,&buf,Unk_GpuFormat(49),0x2b0,16);
        memcpy(sub_0b43d40(&buf.m_rwView.m_00),(U8*)p+0x1e0,0x2b0);
    }
}


static inline void CBAdjacency(U32* range,U32* list,U32 n,U32 count,const U16* data,U32 stride,U32 width)
{
    U32 used=0;
    for (U32 i=0;i<n;++i) {
        U32 first=used;
        for (U32 j=0;j<count;++j) {
            const U16* item=data+j*stride;
            if (item[0]==i || item[1]==i || (width==3 && item[2]==i)) list[used++]=j;
        }
        range[i*2]=first;
        range[i*2+1]=used-first;
    }
    if (width==2) {
        RECON_ASSERT(used<=2*count,"linkOffset <= 2*numLinks",CB_FILE,"InitComputeBuffers",0x28e);
    } else {
        RECON_ASSERT(used<=3*count,"faceOffset <= 3*numFaces",CB_FILE,"InitComputeBuffers",0x2ae);
    }
}

// @func 0x008ed1d0
void InitComputeBuffers(Unk_ClothBody* p)
{
    auto** queue=&CB<void*>(p,0x528);
    sub_0b2d280(queue,1024);
    g_1a53a70.MapComputeQueue((Unk_ComputeQueue*)queue,-1,-1,~0u);
    void* proto=CB<void*>(p,0x150);
    void* lod=CB<void*>(proto,0x48);
    U32 mappings=CB<U16>(proto,0xba),n=CBVertices(p),links=CB<U16>(lod,0x20),faces=CB<U16>(lod,0x22);
    sub_0b3a610();
    void* anim=sub_07dea90(CB<Process*>(p,0x4e0));
    auto* cache=(Unk_AnimDataSub28*)((U8*)anim+0x28);
    U32 total=CB<U16>(CB<void*>(anim,0x28),0xc);
    auto* current=CB<void*>(anim,0x108);
    void* previous=p->field_4b0;
    CB<U32>(p,0xab8)=0;
    auto buffer=[p](U32 off) { return (Unk_RwBuffer*)((U8*)p+off); };
    auto read=[p,buffer](U32 off,U32 slot,U32 stride,U32 count) {
        sub_08ee430(p,slot,buffer(off),Unk_GpuFormat(62),stride,count,16);
    };
    auto write=[p,buffer](U32 off,U32 slot,U32 stride,U32 count,U32 param) {
        sub_08ee570(p,slot,buffer(off),Unk_GpuFormat(62),stride,count,param);
    };
    auto map=[p](U32 off) { return (U32*)sub_0b43d40(&CB<U64>(p,off+16)); };
    U32 padded=CB<U32>(p,0x17c);
    sub_08ee2f0(p,0,buffer(0x540),Unk_GpuFormat(62),0x6c,16);
    read(0x560,0,4,padded);
    read(0x580,1,4,padded);
    read(0x5a0,2,16,padded);
    read(0x5c0,3,4,4*n);
    read(0x5e0,4,4,4*n);
    read(0x740,8,8,CB<U32>(p,0x1cc));
    read(0x600,9,4,links);
    read(0x620,10,8,padded);
    read(0x640,11,4,2*links);
    read(0x660,12,20,links);
    read(0x680,13,8,padded);
    read(0x6a0,14,8,CB<U32>(p,0x1a0));
    read(0x6c0,15,4,3*faces);
    read(0x6e0,16,72,faces);
    read(0x700,17,52,(mappings+63)&~63u);
    read(0x720,18,48,total);
    write(0x760,0,16,padded,0x6d);
    write(0x780,1,16,padded,0x6d);
    sub_08ee8d0(p,2,buffer(0x8a0),(U64)current,4,12*CB<U32>(p,0x1b0),0x6d);
    write(0x7a0,3,4,1,0x6d);
    sub_08ee8d0(p,4,buffer(0x8c0),(U64)previous,4,12*CB<U32>(p,0x1b0),0x6d);
    write(0x7e0,5,16,padded,0x6d);
    write(0x800,6,48,padded,0x6d);
    write(0x820,7,64,n,0x60);
    write(0x840,8,16,padded,0x6d);
    write(0x860,9,4,links,0x6d);
    memcpy(map(0x760),CB<void*>(proto,0x40),16*n);
    memcpy(map(0x540),(U8*)p+0x174,0x6c);
    U32* groups=map(0x740);
    for (U32 i=0;i<CB<U32>(p,0x1cc);++i)
        memcpy(groups+2*i,CB<U32*>(p,0x118)+2*i,8);
    memcpy(map(0x560),CB<void*>(proto,0x50),4*n);
    memcpy(map(0x580),CB<void*>(proto,0x58),4*n);
    memcpy(map(0x7e0),CB<void*>(proto,0x40),16*n);
    memcpy(map(0x5a0),CB<void*>(proto,0x40),16*n);
    auto* bind=map(0x720);
    memcpy(bind,sub_09f6910(cache),48*total);
    auto* weights=(float*)map(0x5c0);
    auto* joints=map(0x5e0);
    for (U32 i=0;i<n;++i) {
        U16* src=CB<U16*>(proto,0xa8)+i*2*CB<U32>(p,0x1d4);
        float sum=0;
        for (U32 j=0;j<4;++j) {
            weights[4*i+j]=src[2*j]/65535.f;
            joints[4*i+j]=src[2*j+1];
            sum+=weights[4*i+j];
        }
        if (sum>0) for (U32 j=0;j<4;++j) weights[4*i+j]/=sum;
    }
    memcpy(map(0x600),CB<void*>(p,0x110),4*links);
    auto* ranges=map(0x620);
    auto* edges=CB<U16*>(lod,0);
    CBAdjacency(ranges,map(0x640),n,links,edges,8,2);
    auto* edgeDst=map(0x660);
    for (U32 i=0;i<links;++i) {
        edgeDst[5*i]=edges[i*8];
        edgeDst[5*i+1]=edges[i*8+1];
        memcpy(edgeDst+5*i+2,edges+i*8+2,12);
    }
    U16* basis=CB<U16*>(proto,0x98);
    ranges=map(0x6a0);
    CBAdjacency(ranges,map(0x6c0),CB<U32>(p,0x198),faces,faces?basis+24:nullptr,32,3);
    auto* faceDst=map(0x6e0);
    for (U32 i=0;i<faces;++i) {
        for (U32 j=0;j<3;++j) {
            faceDst[18*i+j]=CB<U16*>(lod,8)[8*i+j];
            faceDst[18*i+3+j]=basis[i*32+24+j];
        }
        memcpy(faceDst+18*i+6,basis+32*i,48);
    }
    auto* mapDst=map(0x700);
    for (U32 i=0;i<mappings;++i) {
        auto* src=CB<U16*>(proto,0xa0)+24*i;
        mapDst[13*i]=src[0];
        mapDst[13*i+1]=src[1];
        memcpy(mapDst+13*i+2,src+2,44);
    }
    memcpy(map(0x680),CB<void*>(p,0x108),8*n);
}

static inline void CBCount(Unk_ClothBody* p,U32 off,U32 n)
{
    CB<U32>(p,off)=n;
    CB<U32>(p,off+4)=(n+63)>>6;
    CB<U32>(p,off+8)=(n+63)&~63u;
}

// @func 0x008ebe00
bool sub_08ebe00(Unk_ClothBody* p,void* proto,const Locator* loc,Process* owner,void* colliderProto,
                 Process* source,Locator* pose,int index)
{
    CB<void*>(p,0x150)=proto;
    CB<Process*>(p,0x4e0)=owner;
    void* anim=sub_07dea90(owner);
    CB<void*>(p,0x4e8)=nullptr;
    CB<int>(p,0x524)=index;
    U32 version=CB<U32>(proto,0);
    if (version-3>=2) {
        using Name=const char*(*)(Process*);
        CB<Name*>(owner,0)[0x260/8](owner);
        sub_0bedc00("Cloth in actor '%s' is incorrect version (expected version %d, found %d) - please force build the actor\n","",4,version);
        return false;
    }
    void* lod=CB<void*>(proto,0x48);
    U32 links=CB<U16>(lod,0x20),n=CB<U16>(lod,0x26);
    RECON_ASSERT(!(links&3),"(pProto->m_pLods[0].m_numLinks & 3) == 0",CB_FILE,"Init",0x9a);
    CBCount(p,0x174,n);
    CBCount(p,0x180,links);
    CBCount(p,0x18c,CB<U16>(lod,0x22));
    CBCount(p,0x198,CB<U16>(proto,0xbc));
    U32 matrices=CB<U16>(proto,0xb8),total=CB<U16>(CB<void*>(anim,0x28),0xc);
    CBCount(p,0x1a4,matrices);
    CBCount(p,0x1b0,total);
    RECON_ASSERT(matrices<=total,"m_constParams.m_numProtoSkinningMats <= m_constParams.m_numTotalSkinningMats",CB_FILE,"Init",0xb5);
    CBCount(p,0x1bc,CB<U16>(proto,0xba));
    CB<U32>(p,0x1c8)=CB<U16>(proto,0xb2);
    CB<U32>(p,0x1cc)=CB<U32>(p,0x1d0)=0;
    U32 stride=version>3?12:4;
    CB<U32>(p,0x1d4)=stride;
    p->field_1d8=index==0;
    CB<U32>(p,0x1dc)=g_16e18f0[0x1c];
    U32 bytes=16*CB<U32>(p,0x17c);
    auto& pos=CB<__m128*>(p,0xf0);
    auto& vel=CB<__m128*>(p,0xf8);
    pos=(__m128*)operator new[](bytes);
    memset(pos,0,bytes);
    vel=(__m128*)operator new[](bytes);
    memset(vel,0,bytes);
    CB<void*>(p,0x108)=operator new[](8*n);
    auto& last=CB<void*>(anim,0x128);
    if (index) {
        RECON_ASSERT(last,"pAnimData->m_pClothLastFrameSkinningBoneMats != NULL",CB_FILE,"Init",0xdc);
        p->field_4b0=last;
    } else {
        RECON_ASSERT(!last,"pAnimData->m_pClothLastFrameSkinningBoneMats == NULL",CB_FILE,"Init",0xd0);
        Unk_AllocContext ctx={0x3e};
        p->field_4b0=last=operator new[](240*total,&ctx,16);
        auto* rows=(__m128*)last;
        for (U32 i=0;i<total;++i) {
            rows[3*i]=_mm_setr_ps(1,0,0,0);
            rows[3*i+1]=_mm_setr_ps(0,1,0,0);
            rows[3*i+2]=_mm_setr_ps(0,0,1,0);
        }
    }
    for (U32 i=0;i<5;++i) CB<void*>(p,0x4b8+i*8)=(U8*)p->field_4b0+48*i*total;
    RECON_ASSERTF(links,"m_constParams.m_numLinks",CB_FILE,"Init",0xe5,"Cloth object %s has no sim links","");
    auto* rest=CB<float*>(p,0x100)=new float[links];
    for (U32 i=0;i<links;++i) rest[i]=CB<float>(CB<void*>(lod,0),16*i+4);
    auto* src=CB<__m128*>(proto,0x40);
    if (g_16e18f0[0x17]) memcpy(pos,src,16*n);
    else for (U32 i=0;i<n;++i) {
        __m128 q=loc->m_rot.m,cross=CBCross(q,src[i]);
        __m128 d=_mm_set1_ps(q[3])*cross+CBCross(q,cross);
        pos[i]=(src[i]+(d+d))+loc->m_pos.m;
    }
    memset(vel,0,16*n);
    CBMatrix((__m128*)p,*loc);
    memcpy((U8*)p+0x40,p,64);
    CB<U8>(p,0x4f2)=1;
    CB<__m128>(p,0xb0)=CB<__m128>(p,0x160)=_mm_setzero_ps();
    CB<U32>(p,0x170)=0;
    CB<__m128>(p,0xc0)=_mm_setr_ps(0,0,0,1);
    CB<U32>(p,0x478)=1;
    CB<U32>(p,0x47c)=0;
    CB<float>(p,0x510)=0;
    CB<U16>(p,0x4fa)=0xffff;
    auto& col=CB<Unk_ClothCollider*>(p,0x158);
    col=nullptr;
    CB<U64>(p,0x518)=0;
    CB<U8>(p,0x4f0)=g_16e18f0[13];
    U16 joint=0xffff;
    U16* influences=CB<U16*>(proto,0xa8);
    for (U32 i=0;i<n*stride;++i)
        if (influences[i*2] && influences[i*2+1]<joint) joint=influences[i*2+1];
    CB<U16>(p,0x4fc)=joint;
    CB<U8>(p,0x4f4)=CB<U8>(p,0x4f5)=CB<U8>(p,0x4f1)=CB<U8>(p,0x4f3)=0;
    CB<float>(p,0x500)=0;
    memset((U8*)p+0x80,0,48);
    CB<Locator>(p,0xd0)=sub_08eca80(p);
    CB<float>(p,0x508)=1;
    CB<float>(p,0x50c)=10000;
    CB<float>(p,0x504)=-1;
    CB<U8>(p,0x4f6)=1;
    CB<U16>(p,0x4fe)=2;
    CB<U16>(p,0x4f7)=0;
    if (colliderProto) {
        col=(Unk_ClothCollider*)operator new(0xc0);
        CB<U64>(col,0xb0)=0;
        col->Init((const Unk_ClothColliderProto*)colliderProto,source);
        Locator parent=sub_08ecbc0(p);
        CB<Locator>(col,0)=CB<Locator>(col,32)=parent;
        Unk_Vec4 zero(_mm_setzero_ps());
        sub_08e5240(col,&parent,pose,&zero);
        memcpy(CB<void*>(col,0x88),col->field_78,16ull*col->field_60);
        memcpy(CB<void*>(col,0x80),CB<void*>(col,0x88),16ull*col->field_60);
        CB<U64>(p,0x518)=CB<U64>(col,0xb0);
    }
    CB<void*>(p,0x130)=operator new[](16*n);
    CB<void*>(p,0x138)=operator new[](16*n);
    CB<void*>(p,0x140)=operator new[](48*matrices);
    memcpy(CB<void*>(p,0x138),src,16*n);
    CB<U32>(p,0x520)=0;
    CB<U64>(p,0x9f0)=1;
    sub_08ecc10(p);
    sub_08ecd30(p);
    sub_08ecf70(p);
    InitComputeBuffers(p);
    return true;
}

// The only instruction is ret. No call site or relocation establishes a parameter list.

// @func 0x008eb880
void sub_08eb880() {}
