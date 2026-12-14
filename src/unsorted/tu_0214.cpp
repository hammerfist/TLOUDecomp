// TU 214, 0x01b0a20..0x01b0d41, 6 functions. No source path string.
// game/ai/component inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/spline.h"

float sub_0789670(Unk_CatmullRom*,float,float);

// Progress along a named spline. A handle's index is reused after its data changes.
struct Unk_NpcSplineProgress {
    float margin;
    float furthest;
    Unk_CatmullRomHandle handle;

    bool valid() const {
        return handle.m_index!=0xffffffff &&
               sub_0782cd0(&g_1643670)[handle.m_index].m_spline.m_pData==handle.m_pData;
    }
    Unk_CatmullRom* get() const {
        return valid() ? &sub_0782cd0(&g_1643670)[handle.m_index].m_spline : nullptr;
    }
    void advance(const Unk_Vec4* pos) {
        if (valid()) {
            float t=sub_0787b80(get(),pos,-1,nullptr);
            if (t>furthest) furthest=t;
        }
    }
};


// @func 0x001b0a20
void sub_01b0a20(Unk_NpcSplineProgress* self)
{
    self->margin=self->furthest=0;
    sub_078aff0(&self->handle);
}

// @func 0x001b0a30
bool sub_01b0a30(Unk_NpcSplineProgress* self,U32 id,const Unk_Vec4* pos,float margin)
{
    auto spline=sub_07824a0(&g_1643670,id,0);
    if (!spline || !spline->m_pData) return false;
    Unk_CatmullRomHandle handle;
    sub_078b000(&handle,spline);
    self->handle=handle;
    self->margin=margin;
    self->advance(pos);
    return true;
}

// @func 0x001b0b50
void sub_01b0b50(Unk_NpcSplineProgress* self,const Unk_Vec4* pos)
{
    self->advance(pos);
}

// @func 0x001b0c10
void sub_01b0c10(Unk_NpcSplineProgress* self)
{
    Unk_CatmullRomHandle empty;
    sub_078aff0(&empty);
    self->handle=empty;
    self->margin=self->furthest=0;
}

// @func 0x001b0c40
bool sub_01b0c40(Unk_NpcSplineProgress* self,const Unk_Vec4* pos)
{
    if (!self->valid()) return true;
    auto spline=self->get();
    float t=sub_0787b80(spline,pos,-1,nullptr);
    return t>=sub_0789670(spline,self->furthest,-self->margin);
}
// Single ret in the image.

// @func 0x001b0d40
void sub_01b0d40() {}
