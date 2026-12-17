// TU 42. Giraffe and parent from type record at 0x403d0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1569100;

struct Unk_Vec4f;
void sub_0aa4930(const Unk_Vec4f*);
I32 sub_07e00e0(Process*,StringId32);
class Giraffe : public NdSimpleObject {
public:
    ~Giraffe() override;

    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    bool vf_338() override;
    void vf_340() override;
    I32 joints[2];
};
static_assert(sizeof(Giraffe)==0x420,"factory allocation");

// @func 0x000401e0
void* sub_00401e0(void*,void* mem)
{
    if (!mem) mem=operator new(0x420);
    return new(mem) Giraffe;
}

// @func 0x00040390 sym=_ZN7GiraffeD2Ev


// @func 0x000403a0 sym=_ZN7GiraffeD0Ev
Giraffe::~Giraffe() {}



// @func 0x00040240
I32 Giraffe::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=NdSimpleObject::vf_60(info);
    field_400&=0xff00;
    if (result<=0 && field_158) {
        field_40c=0;
        auto add=[this](U32 id) {
            I32 index=sub_07e00e0(this,id);
            joints[field_40c]=index;
            if (index>=0) ++field_40c;
        };
        add(0x57f325c7);
        add(0x658ac43c);
    }
    ((U8*)this)[0x146]|=1;
    return result;
}

// @func 0x000402f0
void Giraffe::vf_340()
{
    NdDrawableObject::vf_340();
    if (!sub_07dcc00(this)) return;
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(this));
    if (!cache) return;
    for (I32 i=0;i<I32(field_40c);++i) {
        auto joint=sub_09f6a80(cache,(U32)joints[i]);
        auto point=_mm_blend_ps(_mm_set1_ps(.5f),joint->m,7);
        sub_0aa4930((const Unk_Vec4f*)&point);
    }
}

// @func 0x000403c0
bool Giraffe::vf_338() { return 0; }

// @func 0x000403d0
void sub_00403d0()
{
    const char* name="Giraffe";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_1569100,(void*)name,id,sub_00401e0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1569100,g_1520448);

}
