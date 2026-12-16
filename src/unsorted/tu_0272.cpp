// TU 272, 0x2469a0..0x246d2a, 10 functions, reconstructed by pending1.
// No source path string. Module game/ai/skill by neighbour interpolation.
// INFERRED archetype cache. Data fields are copied verbatim from the definition.
#include "unk/skill-fsm.h"

struct Unk_2469a0
{
    const char* name;
    U32 id;
    const U32* data;
    const void* skill;
    U32 field_20,field_24,field_28,field_2c,field_30,field_34;
    U8 flags;

    void refresh(bool updateKey) {
        field_24=data[0xc4/4];
        if (updateKey) field_20=data[0xc8/4];
        field_28=data[0xcc/4];
        field_30=data[0xd0/4];
        field_2c=data[0];
    }
    void load(const U32* def) {
        auto module=(const Unk_AiDcData*)LookupPointer(0x5bfca00e);
        data=def;
        skill=sub_0bc4d50(def[0x68/4],module->m_skillModule,nullptr);
        refresh(true);
        field_34=data[0x78/4];
    }
};
static_assert(offsetof(Unk_2469a0,flags)==0x38,"archetype cache");

// @func 0x002469a0
void sub_02469a0(Unk_2469a0* p,const char* name,const U32* def)
{
    p->name=name;
    p->load(def);
    if (name) p->id=StringToStringId(p->name,true);
    p->refresh(true);
    p->flags&=~1;
}

// @func 0x00246a60
void sub_0246a60(Unk_2469a0* p,const U32* def)
{
    p->load(def);
}

// @func 0x00246ad0
void sub_0246ad0(Unk_2469a0* p,U32 id,const U32* def)
{
    p->id=id;
    p->load(def);
    p->name="";
    p->refresh(false);
}

// @func 0x00246b70
void sub_0246b70(Unk_2469a0* p)
{
    p->load((const U32*)sub_01b0e10(&g_151a138,p->id));
    p->refresh(false);
}

// @func 0x00246c10
void sub_0246c10(Unk_2469a0* p,bool flag)
{
    p->flags=(p->flags&~1)|flag;
}

// @func 0x00246c20
void sub_0246c20(Unk_2469a0* p,U32 value) { p->field_2c=value; }

// @func 0x00246c30
bool sub_0246c30(Unk_2469a0* p)
{
    auto record=(const U8*)LookupPointer(p->field_20);
    return (record && record[4]) || (p->flags&1);
}

// @func 0x00246c60
// Returns the record by value (hidden result pointer in rdi, returned in rax): the
// reads of the static after sub_0bc4d50 are not reloaded through the record. [V]
Unk_2469a0 sub_0246c60()
{
    // BSS 0x15876e0, guard 0x15877c0. No payload stores between acquire and release.
    struct DefaultData { U32 words[0xe0/4]; DefaultData() {} };
    static DefaultData data;
    Unk_2469a0 out;
    sub_0246ad0(&out,0xf19e22dc,data.words);
    return out;
}

// @func 0x00246d10
void sub_0246d10(Unk_2469a0* p,U32 id) { p->field_34=id; }

// @func 0x00246d20
const U32* const* sub_0246d20(void* p)
{
    return (const U32* const*)LookupPointerOrDefault(((Unk_2469a0*)p)->field_34,nullptr);
}
