// TU 100, game/ai/action-pack, 0x8f680..0x8f8f0, 9 functions. pending4.

#include "unk/nav.h"
#include "unk/process.h"

extern void* vt_147e500[];
extern Unk_TypeRecord g_156f850;
inline void* operator new(size_t,void* p) noexcept {return p;}

static CinematicActionPack*& pack100(Process* p)
{
    return *(CinematicActionPack**)((U8*)p+0xc8);
}


// @func 0x0008f680
void sub_008f680(Process* p)
{
    new(p) Process();
    *(void***)p=vt_147e500+2;
    pack100(p)=nullptr;
}

// @func 0x0008f6b0
void sub_008f6b0(Process* p)
{
    *(void***)p=vt_147e500+2;
    if (pack100(p) && sub_0877980(pack100(p))) pack100(p)->vf_50();
    p->Process::~Process();
}

// @func 0x0008f700
void sub_008f700(Process* p)
{
    sub_008f6b0(p);
    ::operator delete(p);
}

// @func 0x0008f750
I32 sub_008f750(Process* p,Unk_ProcessSpawnInfo* info)
{
    I32 result=p->Process::vf_60(info);
    if (result>0) return result;
    auto spawn=*(Unk_CapSpawnInfo**)((U8*)info+0x28);
    if (!spawn) {
        sub_0a7f5b0(p);
        return 0xcf10002;
    }
    ((U8*)p)[0x42]|=8;
    auto pack=new CinematicActionPack(*spawn);
    pack100(p)=pack;
    ((U8*)pack)[0xb4]|=4;
    Unk_ApRegisterParams params;
    // The pack is re-read from the process after the params constructor [V 0x8f7b0].
    params.pLevel=pack100(p)->m_pLevel;
    params.m_offset=pack100(p)->m_offset;
    if (pack100(p)->TryRegisterSelf(params)) return 0;
    sub_0a7f5b0(p);
    return 0xcf10000;
}

// @func 0x0008f810
CinematicActionPack* sub_008f810(Process* p) {return pack100(p);}

// @func 0x0008f820
CinematicActionPack* sub_008f820(Process* p) {return pack100(p);}

// @func 0x0008f830
void* sub_008f830(void*,void* mem)
{
    if (!mem) mem=::operator new(0xe0);
    sub_008f680((Process*)mem);
    return mem;
}

// @func 0x0008f880
Process* sub_008f880(Unk_CapSpawnInfo* spawn)
{
    // 2-argument constructor (0xa77a40), then +0x28 stored after sub_0a6ec60 [V 0x8f8d4].
    Unk_SpawnInfo_14ed1f0 info(0xe5c94213,g_1769bb0.field_c0);
    info.field_28=spawn;
    return sub_0a80bb0(&info,nullptr);
}

// @func 0x0008f8f0
void sub_008f8f0()
{
    const char* name="ProcessCinematicActionPack";
    U32 id=StringToStringId(name,true);
    U32 base=StringToStringId("ParentClass",true);
    sub_0beb8e0(&g_156f850,(void*)name,id,sub_008f830,0x240,base);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156f850,g_1520448);
}
