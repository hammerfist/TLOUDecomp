#pragma once
#include "unk/ai-post-common.h"
float sub_0866be0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_PointCurve*);
bool sub_06d27e0(const Unk_Vec4*,const void*,float,const Unk_Vec4*,bool*);
bool sub_06d2940(const Unk_Vec4*,const void*,float,const Unk_Vec4*);
#include "unk/ndlib-util.h"
void sub_0bf2e90(const Unk_Bitmap2d*,Unk_Bitmap2dRay*,bool);
// Registry ABI shared with TU700. The last callback argument is ignored here.
typedef void (*Unk_CriterionEvaluateFn)(void*,void*,void*,void*,int,void*,bool);
struct Unk_CriterionReg {
    Unk_CriterionEvaluateFn m_fn;
    uint32_t m_id;
    Unk_CriterionReg* m_pNext;
};
void sub_06dae40(Unk_CriterionReg*,Unk_CriterionEvaluateFn,uint32_t);
uint32_t StringToStringId(const char*,bool);
