// Cross-TU physics interfaces for callers with private object layout views.
// Keep types consistent with the game definitions, including the 64-bit layer masks.
#ifndef UNK_PHYSICS_CALLS_H
#define UNK_PHYSICS_CALLS_H
#include <stdint.h>
struct RigidBody;
struct Unk_Vec4;
struct Unk_HkRigidBody;
struct Unk_CastJob;
struct Unk_ProcessHandle;
struct Unk_CompositeBodyData;
struct Unk_RigidBodyData;
struct Unk_ImpulseRequest;
Unk_Vec4 sub_0909b20(const RigidBody*);
RigidBody* sub_0904fa0(Unk_HkRigidBody*);
void sub_0935fc0(Unk_CastJob*);
bool sub_0908d70(RigidBody*,uint32_t);
bool sub_090b2e0(const RigidBody*);
void sub_08e4290(const Unk_Vec4&);
void sub_0909670(RigidBody*,uint32_t);
void sub_091dd60(void*,uint32_t);
uint32_t sub_091e340(const Unk_CompositeBodyData*,uint32_t);
bool sub_09477b0(Unk_RigidBodyData*,const Unk_ImpulseRequest*);
int32_t sub_09227d0(Unk_CompositeBodyData*,int32_t);
int32_t sub_09228b0(Unk_CompositeBodyData*,const Unk_Vec4*);
void sub_0921b50(Unk_CompositeBodyData*,const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool);
bool sub_08d4830(void*,uint32_t);
void sub_0936160(Unk_CastJob*,uint64_t,uint64_t,const void*);
void sub_0936310(Unk_CastJob*,int32_t,uint64_t,uint64_t,const void*);
void sub_0936fc0(Unk_CastJob*,uint32_t,int32_t,uint32_t,int32_t,void*,uint32_t);
void sub_09373f0(Unk_CastJob*,int32_t,uint64_t,uint64_t,const Unk_ProcessHandle*);
void sub_0937240(Unk_CastJob*,uint32_t,const Unk_Vec4*,const Unk_Vec4*);
void sub_09370e0(Unk_CastJob*,const char*,int32_t,const char*,uint32_t);
Unk_Vec4 sub_0937a60(Unk_CastJob*,uint32_t,uint32_t);
void sub_091dc00(Unk_CompositeBodyData*,void*);
#endif
