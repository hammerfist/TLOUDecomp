

#pragma once
// CameraControlFollow (TU 342). Inferred additional call signatures.
#include "unk/camera.h"
extern U32 g_158ac8c;
extern U8 g_158ad20[];
void sub_0a26d50(void*) __asm__("_ZN16Unk_CameraConfigD1Ev");
void sub_0753990(void*,EntitySpawner*);
Unk_Vec4 sub_02aa000(CameraControlFollow*,Unk_Vec4,void*,Unk_Vec4);
void sub_02b0e80(CameraControlFollow*,Unk_Vec4,Unk_Vec4);

float sub_1085fb0(float,I32,I32);
int sub_02aef90(CameraControlFollow*,U8*,int,Unk_Vec4,Unk_Vec4);
int sub_02aff80(CameraControlFollow*,U8*,int);
Unk_Vec4 sub_02af550(CameraControlFollow*,Unk_Vec4,Unk_Vec4,U8*,int);

Unk_Vec4 sub_0754c20(void*,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,float);
Unk_Vec4 sub_0754af0(void*,float);

extern U8 g_1a85e50[];
void sub_0bca190(float*,const float*,U32,void*,float);
float sub_0753620(const void*,U32);
float sub_0753650(const void*,U32);
float sub_0754610(void*,float,float);

class Clock;
Clock* sub_0a74fc0();
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_029bf20();

void sub_0753e70(void*,void*,void*);
