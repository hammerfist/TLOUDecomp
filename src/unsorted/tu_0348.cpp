// TU 348. WindTest from registration at 0x2b8ba0. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include <math.h>
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_158b2b8;
Unk_StateRecord g_158b348;
class WindTest : public NdDrawableObject {
public:
    class Active : public NdDrawableObject::Active {
    public:
        ~Active() override;
        void Update() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
    };
    ~WindTest() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    Unk_SphereWind wind;
    Unk_Vec4 origin;
    float phase;
    U8 pad[0x1c];
};
static_assert(offsetof(WindTest,origin)==0x410 && sizeof(WindTest)==0x440,"WindTest layout");

// @func 0x002b8900
void* sub_02b8900(void*,void* mem)
{
    if (!mem) mem=operator new(0x440);
    return new(mem) WindTest;
}

// @func 0x002b8950
Unk_ProcessStateObj* WindTest::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x002b8980
void WindTest::vf_58() { sub_0a802a0(this,&g_158b348); }

// @func 0x002b8990 sym=_ZN8WindTestD2Ev


// @func 0x002b89d0 sym=_ZN8WindTestD0Ev
WindTest::~WindTest() {}

// @func 0x002b8a10
I32 WindTest::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=NdDrawableObject::vf_60(info);
    origin=m_boundFrame.GetLocatorWs().m_pos;
    phase=0;
    wind.Init(__m128(origin.m),60,25);   // the image passes a copy of the origin
    wind.sub_0a6ac00(20,15);
    return result;
}

// @func 0x002b8aa0 sym=_ZN8WindTest6ActiveD2Ev


// @func 0x002b8ab0 sym=_ZN8WindTest6ActiveD0Ev
WindTest::Active::~Active() {}

// @func 0x002b8ad0
void WindTest::Active::Update()
{
    auto obj=[this](){ return (WindTest*)m_pOwner; };
    obj()->phase+=GetProcessDeltaTime()/10.f;
    float t=sinf(obj()->phase);
    Unk_Vec4 pos=obj()->origin.m+_mm_setr_ps(t,0,0,0)*_mm_set1_ps(30);
    obj()->wind.GetRadius();
    obj()->sub_07cde20(pos);
    obj()->wind.SetPosition(pos.m);
    obj()->wind.UpdateOscillation(GetProcessDeltaTime());
    NdDrawableObject::Active::Update();
}

// @func 0x002b8ba0
void sub_002b8ba0()
{
    const char* name="WindTest";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdDrawableObject",true);
    sub_0beb8e0(&g_158b2b8,(void*)name,id,sub_02b8900,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158b2b8,g_1520448);
    sub_001b9a0(&g_158b348,name,"Active",WindTest::Active::StateFactory,StringToStringId("Active",true),6);
}
