// Additional post-analysis interfaces used across TUs 695, 697 and 708.
#ifndef UNK_AILIB_POST_ANALYSIS_H
#define UNK_AILIB_POST_ANALYSIS_H
#include "unk/ailib-post-ref.h"
#include "unk/ai-coordinator.h"
#include "unk/render.h"

Unk_Vec4 sub_06daa50(const Unk_AiPostRef*);
Unk_Vec4 sub_06da8b0(const Unk_AiPostRef*,Process*);
I32 sub_0007af0(char*,const char*,...);
void sub_01241a0(char*,const char*,...);
Unk_TypeRecord* sub_06d2710();
void sub_06da000(void*);
void sub_06da0e0(void*);
void sub_06da160(Unk_6da000*, const Unk_AiPostRef*);
void sub_06dac90(Unk_AiPostRef*, const Unk_AiPostSet*, I16, I32, float);
void CriterionEvaluate(const U8*,void*,void*,void*,int,void*,bool);
extern U8 g_1520470;
struct Unk_JobNameRecord;
extern Unk_JobNameRecord g_1615110;
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
#endif
