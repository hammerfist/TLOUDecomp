// TU 61. Game-info overrides (vtable 0x147a238), spawn and settings helpers.
// Private member types inferred from access widths. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/save.h"
#include "../shared/corelib/job/job-system.h"
#include <string.h>

extern U8 g_1575e50[],g_158d680[],g_15dee08[],g_151f734[],g_15198f8[];
extern U8 g_164a780[],g_1642b90[],g_15d5d40[],g_1565d90[],g_15eed78[];
extern Unk_TypeRecord g_1645530,g_156ab30;
inline void* operator new(size_t,void* p) noexcept {return p;}
extern void *vt_147a238[],*vt_147d3a0[];
struct Unk_NdGameInfo;
struct Unk_ProductConfig;
struct Unk_TaskNode;
struct Unk_TaskGraph;
struct Unk_SsManager;
struct Unk_SerialSaveData;
class Level;
class Character;
extern Unk_SerialSaveData g_16107e8;
void sub_09b0b20(void*) __asm__("_ZN14Unk_NdGameInfoC2Ev");
Unk_ProductConfig* sub_09b0ec0(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
void sub_09b1110(void*) __asm__("_ZN14Unk_NdGameInfo6vf_118Ev");
void sub_07a80a0(void*) __asm__("_ZN15Unk_PropControlC2Ev");
bool sub_0314600(const void*);
bool sub_03145e0(const void*);
bool sub_03b42f0();
I32 sub_00727f0(void*) __asm__("_ZN11Unk_15198f811sub_00727f0Ev");
Unk_TaskGraph* sub_0834ea0(void*,U32);
Unk_TaskNode* sub_0835960(void*,bool);
void sub_0777420(Unk_SsManager*,Unk_Event*);
NdGameObject* sub_04ab0c0(I32);
bool sub_04aad00(I32,BoundFrame*);
void* sub_04d6c80();
void sub_0058190(void*);
void sub_0033590(void*) __asm__("_ZN11Unk_1474d78C2Ev");
void sub_0033770(void*) __asm__("_ZN11Unk_1474dd0C2Ev");
void sub_0032dc0(void*) __asm__("_ZN11Unk_1474d20C2Ev");
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_06490e0(I32);
void sub_03fdd00(void*);
void sub_03fdd10(void*,void*);
Character* GetPlayer(I32);
void sub_06d0c30(Unk_SerialSaveData*,const Level*);
void sub_0839740(void*,U32,U8);
U8 sub_0062b50(I32);
void sub_0017b10(void*,U32);
void ResetStats(void*,I32,U32);
void sub_08cd610(void*,bool);
void sub_08cfda0(void*);
void sub_0020290();
template<class T> static T& at(void* p,int n) {return *(T*)((U8*)p+n);}
struct Unk_56fe0Guard { void* lock; U8 pad[24]; void* object; };
void sub_00d59b0(Unk_56fe0Guard*);
void* sub_00d5980();
void* sub_00d5990();
void* sub_00d59a0();
void* sub_00d5960();
void sub_00574a0(void*);


// @func 0x00056690
Unk_SpawnInfo_14ed1f0* sub_0056690(void*,void* def,void*,void*,void* arena,const Unk_SpawnInfo_14ed1f0* source)
{
    if (at<U32>(def,0x40)!=0x14b9c02 || !g_1575e50[7]) return nullptr;
    auto& cursor=at<uintptr_t>(arena,8);
    uintptr_t mem=(cursor+15)&~uintptr_t(15);
    cursor=mem+0x90;
    RECON_ASSERT(cursor<=at<uintptr_t>(arena,16),"m_current <= m_last","../../shared/src\\ndlib/memory/arena.h","AllocateLocal",42);
    auto info=new((void*)mem) Unk_SpawnInfo_14ed1f0(*source);
    if (info) info->Init(0xb95beddb);
    return info;
}

// @func 0x00056780
void sub_0056780(void* p)
{
    sub_09b0b20(p);
    at<void**>(p,0)=vt_147a238+2;
    memset((U8*)p+0x33d0,0,13);
    memset((U8*)p+0x3404,0,12);
    at<U64>(p,0x33e0)=1;
    at<U16>(p,0x3400)=0;
    at<U64>(p,0x33f8)=0;
    at<int>(p,0x34c0)=-1;
    memset((U8*)p+0x34c4,0,3);
    at<U32>(p,0x34c8)=1;
    at<U16>(p,0x34cc)=0x100;
    memset((U8*)p+0x34d0,0,0x17);
    at<U8>(p,0x34e7)=1;
    at<U8>(p,0x34e8)=0;
    memset((U8*)p+0x3500,0,12);
    memset((U8*)p+0x34ec,0,16);
    at<U32>(p,0x350c)=at<U32>(p,0x3510)=1;
    at<I32>(p,0x3514)=-1;
    at<U32>(p,0x3518)=0;
    sub_00574a0((U8*)p+0x351c);
    at<U8>(p,0x3410)=at<U8>(p,0x3490)=at<U8>(p,0x34b0)=0;
    at<U8>(p,0x3178)=at<U8>(p,0x3324)=at<U8>(p,0x33a8)=0;
    memset((U8*)p+0x33e8,0,16);
    at<U8>(p,0x2ecf)=1;
    at<U32>(p,0x3220)=0x53c7733b;
    at<U32>(p,0x2f9c)=0xb7e899d4;
    at<U32>(p,0x2fa0)=0xf6725c04;
    at<U8>(p,0x2e97)=1;
    at<U8>(p,0x2eab)=0;
    at<U32>(p,0x2f78)=1;
    at<U8>(p,0x2f7e)=1;
    at<U16>(p,0x2f7c)=0x101;
    at<U8>(p,0x2f98)=1;
}

// @func 0x00056980
bool sub_0056980()
{
    if (!at<U8>(g_156a488,0x33e6) || sub_0314600(g_158d680)) return false;
    if (g_15dee08[0x32]) {
        if (!(g_151f734[0x74]|at<U8>(&g_1568970,0x17))) return false;
    }
    U32 flags=at<U32>(g_156a488,0x2eec)==0x2fa9f156 ? 2 : 0;
    flags|=at<U32>(g_156a488,0x351c)&2;
    if (flags) return !sub_03145e0(g_158d680);
    return true;
}
// One bit per mode id; bit 11 is set when no other mode bit is, bit 31 always [V 0x56ae4..0x56afd].
union ModeMask {
    struct {
        U32 m_0 : 1, m_1 : 1, m_2 : 1, m_3 : 1, m_4 : 2, m_6 : 1, m_7 : 1, m_8 : 1, m_9 : 1, m_10 : 1;
        U32 m_11 : 1, m_12 : 1, m_13 : 1, m_14 : 1, m_15 : 1;
    };
    struct {
        U32 m_modes : 31;
        U32 m_31 : 1;
    };
    U32 m_all;
};
static inline U32 modeMask(void* p)
{
    const U32 mode=at<U32>(p,0x2eec);
    ModeMask mask;
    mask.m_all=0;
    mask.m_31=1;
    mask.m_1=mode==0x2fa9f156;
    mask.m_3=mode==0xac529b7f;
    mask.m_6=mode==0x83bd7614;
    mask.m_7=mode==0x8efe50cd;
    mask.m_8=mode==0x8a3f4d7a;
    mask.m_9=mode==0xe13adc9f;
    mask.m_10=mode==0xde0050be;
    mask.m_12=mode==0xa174861b;
    mask.m_13=mode==0x65e62c1b;
    mask.m_14=mode==0xa85741e0;
    mask.m_15=mode==0x7b12ceb3;
    mask.m_11=mask.m_modes==0;
    return mask.m_all;
}

// @func 0x00056a20
bool sub_0056a20(void* p,U32 mask)
{
    return ((modeMask(p)|at<U32>(p,0x351c)) & mask)!=0;
}

// @func 0x00056b10
bool sub_0056b10() { return sub_03b42f0(); }

// @func 0x00056b20
U32 sub_0056b20() { return 0; }

// @func 0x00056b30
bool sub_0056b30() { return sub_00727f0(g_15198f8)==5; }

// @func 0x00056b50
bool sub_0056b50(void* p)
{
    auto graph=sub_0834ea0(g_164a780,0xd45f3154);
    if (g_15dee08[0x32]) return false;
    if (sub_0835960(g_164a780,false)) {
        auto task=at<void*>(sub_0835960(g_164a780,false),0xe8);
        if (task) at<U8>(p,0x34c4)=graph && at<void*>(task,0x30)==graph;
    }
    return at<U8>(p,0x34c4)!=0;
}

// @func 0x00056be0
bool sub_0056be0() { return sub_0810ac0().m_value==g_1647ac4.m_value; }

// @func 0x00056c10
bool sub_0056c10(void* p)
{
    if (!((modeMask(p)|at<U32>(p,0x351c))&0x1e00)) return true;
    auto node=sub_0835960(g_164a780,false);
    if (!node) return true;
    auto graph=at<void*>(at<void*>(node,0xe8),0x30);
    return !graph || graph!=sub_0834ea0(g_164a780,0x6e51b48f);
}

// @func 0x00056d40
bool sub_0056d40(void* p) { return at<U32>(p,0x2eec)==0xc0e2aff8; }

// @func 0x00056d50
bool sub_0056d50(void* p) { return at<U32>(sub_09b0ec0(p),0x1b4)==0 || at<U8>(p,0x33db); }

// @func 0x00056d80
bool sub_0056d80(void* p) { return at<U32>(sub_09b0ec0(p),0x1b4)==2 || at<U8>(p,0x33dc); }

// @func 0x00056db0
void sub_0056db0(void*,Unk_Event* event) { sub_0777420((Unk_SsManager*)g_1642b90,event); }

// @func 0x00056dc0
Process* sub_0056dc0(void* p,I32 index)
{
    using Lookup=Unk_ProcessHandle(*)(void*,I32);
    auto handle=(*(Lookup**)p)[13](p,index);
    return Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
}

// @func 0x00056e40
Unk_ProcessHandle sub_0056e40(void*,I32 index)
{
    auto obj=sub_04ab0c0(index);
    return obj ? Unk_ProcessHandle{obj->m_pHandle,obj->field_8c} : Unk_ProcessHandle{};
}

// @func 0x00056e70
bool sub_0056e70(void*,I32 index,BoundFrame* out) { return sub_04aad00(index,out); }
static bool typeBit(void* type,U32 bit)
{
    U64 index=bit;
    return (*(const U64*)((const U8*)type+0x20+8*(index>>6))>>(index&63))&1;
}

// @func 0x00056e80
I32 sub_0056e80(void*,Unk_ProcessHandle h)
{
    auto p=Unk_ProcessFromHandleUnchecked(h);
    if (!p || !((ProcessSnapshot*)p->field_80) || !sub_0a73a90(((ProcessSnapshot*)p->field_80))) return -1;
    auto bit=at<U32>(sub_04d6c80(),0x14);
    auto snap=((ProcessSnapshot*)p->field_80);
    return snap && typeBit(at<void*>(snap,8),bit) ? at<I32>(snap,0x1a0) : -1;
}

// @func 0x00056f00
void* sub_0056f00() { auto p=operator new(0x250); sub_0058190(p); return p; }

// @func 0x00056f30
void* sub_0056f30(void*,void* obj)
{
    if (sub_0bebb00(at<Unk_TypeRecord*>(obj,0x38),0x2db62a42)) {
        auto p=operator new(24);
        sub_0033590(p);
        return p;
    }
    auto type=at<void*>(obj,0x38);
    if (typeBit(type,at<U32>(&g_1645530,0x14)) || typeBit(type,at<U32>(&g_156ab30,0x14))) {
        auto p=operator new(16);
        sub_0033770(p);
        return p;
    }
    auto p=operator new(16);
    sub_0032dc0(p);
    return p;
}

// @func 0x00056fe0
U64 sub_0056fe0(void*,U32 id)
{
    void* (*read)();
    switch (id) {
    case 0xfeab02c1: read=sub_00d5980; break;
    case 0x26d8ac33: read=sub_00d5960; break;
    case 0x931371e5: read=sub_00d5990; break;
    case 0x1a6dc789: read=sub_00d59a0; break;
    default: return 0;
    }
    Unk_56fe0Guard guard;
    sub_00d59b0(&guard);
    auto value=U64(read());
    auto lock=guard.lock;
    __builtin_ia32_sfence();
    I64 owner=GetActiveJobId();
    if (owner<0) {
        auto thread=GetCurrent();
        owner=I64(uintptr_t(sub_0c823a0(&thread)))|0x4000000000000000LL;
    }
    if (at<I64>(lock,0)==owner && --at<U32>(lock,0x10)==0)
        __atomic_exchange_n(&at<I64>(lock,0),0,__ATOMIC_SEQ_CST);
    return value;
}

// @func 0x00057100
U32 sub_0057100() { return 0; }

// @func 0x00057110
void* sub_0057110()
{
    auto p=operator new(0x58);
    sub_07a80a0(p);
    at<void**>(p,0)=vt_147d3a0+2;
    return p;
}

// @func 0x00057150
void sub_0057150() { sub_06490e0(2); }

// @func 0x00057160
bool sub_0057160(void* p) { return at<I32>(p,0x33e0)==0; }

// @func 0x00057170
char* sub_0057170(void* p,const char* name) { return strcpy((char*)p+0x518,name); }

// @func 0x00057180
char* sub_0057180(void* p) { return (char*)p+0x518; }

// @func 0x00057190
void sub_0057190() {}

// @func 0x000571a0
U32* sub_00571a0(void* p,const I32* group)
{
    // Q14: separate returns per group, as the original's two add/ret paths
    if (*group==1) return &at<U32>(p,0x34d8);
    return &at<U32>(p,0x34d4);
}

// @func 0x000571c0
bool sub_00571c0(void* p,U32 index,U8 groups)
{
    // Q14: per-group bit extracted and ORed, as the original
    U32 r=0;
    if (groups&1) r=(at<U32>(p,0x34d4)>>(index&31))&1;
    if (groups&2) r|=(at<U32>(p,0x34d8)>>(index&31))&1;
    return r;
}

// @func 0x000571f0
void sub_00571f0(void* p,U32 index,bool set,const I32* group)
{
    U32 bit=1u<<(index&31);
    // Q14: one set/clear path per group, as the original
    if (*group==1) {
        if (set) at<U32>(p,0x34d8)|=bit;
        else at<U32>(p,0x34d8)&=~bit;
    } else {
        if (set) at<U32>(p,0x34d4)|=bit;
        else at<U32>(p,0x34d4)&=~bit;
    }
}

// @func 0x00057230
I32 sub_0057230(void* p)
{
    int n=at<I32>(p,0x34e0);
    switch (at<U32>(p,0x315c)) {
    case 0: case 5: return n>8?18:n>7?17:n>6?15:n>4?12:0;
    case 1: return n>8?17:n>4?13:n>3?10:n>2?6:n>1?3:0;
    case 2: return n>8?18:n>6?16:n>4?12:n>2?7:n>1?3:0;
    case 4: return n>8?18:n>6?15:n>4?12:0;
    default: return 0;
    }
}

// @func 0x00057310
// rdi = g_15d5d40 is passed to the empty sub_03fdd00.
void sub_0057310() { if (g_15dee08[0x32]) sub_03fdd00(g_15d5d40); }

// @func 0x00057330
void sub_0057330(void*,void* obj) { if (g_15dee08[0x32]) sub_03fdd10(g_15d5d40,obj); }

// @func 0x00057350
void sub_0057350(void*,const Level* level)
{
    if (!g_15dee08[0x32] && GetPlayer(0)) sub_06d0c30(&g_16107e8,level);
}

// @func 0x00057390
// The fourth argument is forwarded zero-extended from its low byte (movzx eax, cl): a wider
// value passed to a byte parameter of sub_0839740.  INFERRED: U32 here, U8 there.
void sub_0057390(void*,void* a,U32 b,U32 c) { sub_0839740(a,b,c); }

// @func 0x000573a0
U8 sub_00573a0(void*,I32 index) { return sub_0062b50(index); }

// @func 0x000573b0
void* sub_00573b0() { return g_15dee08[0x32]?at<void*>(g_15d5d40,0x38):nullptr; }

// @func 0x000573d0
bool sub_00573d0(void*,void* record)
{
    if (sub_0314600(g_158d680)) return false;
    auto id=at<U32>(record,8);
    if (id==0xa5a63e9b || id==0xf2c86c22) return true;
    return false;
}

// @func 0x00057410
void sub_0057410(void*,U32 id) { sub_0017b10(g_1565d90,id); }

// @func 0x00057420
void sub_0057420() { ResetStats(g_15eed78,2,0); }

// @func 0x00057440
bool sub_0057440(void* p) { return at<I32>(p,0x2ec0) && sub_00727f0(g_15198f8)<4; }

// @func 0x00057470
void sub_0057470(void* p)
{
    sub_09b1110(p);
    sub_08cd610(g_16970f0,false);
    sub_08cfda0(g_16970f0);
    sub_0020290();
}

// @func 0x000574a0
void sub_00574a0(void* p)
{
    at<U32>(p,0)=0;
    at<float>(p,4)=1.f;
    // Q14: one byte store per flag, as the original
    at<U8>(p,0x8)=1;
    at<U8>(p,0x9)=1;
    at<U8>(p,0xa)=0;
    at<U8>(p,0xb)=0;
    at<U8>(p,0xc)=0;
    at<U8>(p,0xd)=1;
    at<U8>(p,0xe)=0;
    at<U8>(p,0xf)=0;
    at<U8>(p,0x10)=0;
    at<U8>(p,0x11)=1;
    at<U8>(p,0x12)=1;
    at<U8>(p,0x13)=0;
    at<U8>(p,0x14)=0;
    at<U8>(p,0x15)=1;
    at<U8>(p,0x16)=1;
    at<float>(p,0x18)=5.f;
}

// @func 0x00057500
void sub_0057500(void* p) { at<U8>(p,0x34c6)=1; }

// @func 0x00057510
void sub_0057510(void*) {}

// @func 0x00057520
void sub_0057520(void* p) { operator delete(p); }

// @func 0x00057530
U32 sub_0057530() { return 0; }

// @func 0x00057540
bool sub_0057540(void* p) { return at<bool>(p,0x2e96); }

// @func 0x00057550
const char* Unk_ProcessSpawnInfo::vf_00(const char* def) { return def; }

// @func 0x00057560
bool Unk_ProcessSpawnInfo::vf_08(StringId32,const bool* def) { return *def; }

// @func 0x00057570
I32 sub_0057570(void*,U32,const I32* def) { return *def; }

// @func 0x00057580
float sub_0057580(void*,U32,const float* def) { return *def; }

// @func 0x00057590
U32 sub_0057590(void*,U32,const U32* def) { return *def; }

// @func 0x000575a0
U64 sub_00575a0(void*,U32,const U64* def) { return *def; }

// @func 0x000575b0
Unk_Vec4* sub_00575b0(Unk_Vec4* out,void*,U32,const Unk_Vec4* def) { *out=*def; return out; }

// @func 0x000575c0
U32 sub_00575c0() { return 0; }

// @func 0x000575d0
U64 Unk_ProcessSpawnInfo::vf_40() { return 0; }
