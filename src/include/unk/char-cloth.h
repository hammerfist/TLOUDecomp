// Additional interfaces used by ProcessCharCloth (TU 819). Signatures inferred from callers.
#ifndef UNK_CHAR_CLOTH_H
#define UNK_CHAR_CLOTH_H
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/sfx-process.h"
void FindClothPrototypes(NdGameObject*,Unk_CompositeBodyDesc*);
void sub_09f8750(void*,uint32_t);
void sub_09f71b0(Unk_AnimDataSub28*,int32_t);
bool sub_0bebb00(const Unk_TypeRecord*,uint32_t);
float sub_0718dc0(Unk_1622210*,const char*,float);
void sub_070d390(Unk_1622210*,int32_t,int8_t);
int32_t sub_07e00e0(Process*,StringId32);
NdGameObject* sub_07eaa10(StringId32);
#endif
