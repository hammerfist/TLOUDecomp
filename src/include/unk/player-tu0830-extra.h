#pragma once
#include "unk/gamelib-player.h"
#include "unk/ndphys.h"

struct Unk_PlayerGroundMove {
    Unk_Vec4 delta;
    bool touched;
};
void MoveAtCurrentVelocity(Unk_NdPlayerCollision* self);
void SwimMoveAtCurrentVelocity(Unk_NdPlayerCollision* self);
Unk_Vec4 sub_07f6360(Unk_NdPlayerCollision* c, const Unk_Vec4& start, const Unk_Vec4& delta, Unk_ProbeFilter28& filter, bool preserveLength, bool keepFilter);
void sub_07f7130(Unk_NdPlayerCollision* c);
void sub_07f75e0(Unk_NdPlayerCollision* self, const Unk_Vec4& delta, const Unk_Vec4& rot);
bool sub_07f7850(Unk_NdPlayerCollision* c, const Unk_Vec4& pos);
void sub_07f79d0(Unk_NdPlayerCollision* c, const Unk_Vec4& pos, bool standing);
void sub_07f7d70(Unk_NdPlayerCollision* c);
Unk_Vec4 sub_07f9220(Unk_NdPlayerCollision* c, const Unk_Vec4& delta, bool finish, bool special);
void sub_07f9a70(Unk_NdPlayerCollision* c, const Unk_Vec4& pos);
void sub_07f9d80(Unk_NdPlayerCollision* c, const Unk_Vec4& pos);
bool StandingGroundCheckGather(Unk_NdPlayerCollision* c);
bool FallingGroundCheckGather(Unk_NdPlayerCollision* c);
Locator sub_07faa10(Unk_NdPlayerCollision* c, const Locator& loc, float blend);
Locator sub_07fae60(Unk_NdPlayerCollision* c, const Locator& movement);
void SetHangingOnObject(Unk_NdPlayerCollision* c, RigidBody* body);
void FullyDettachFromHangingObject(Unk_NdPlayerCollision* c);
Unk_PlayerGroundMove sub_07fc360(Unk_NdPlayerCollision* c, const Unk_Vec4& pos, const Unk_Vec4& move, const Unk_ProbeFilter28& filter, bool special);
Unk_Vec4 sub_07fce40(Unk_NdPlayerCollision* c, const Unk_Vec4* from, const Unk_Vec4* to, bool preserveLength, bool keepFilter, Process* ignore, bool callbacks);
Unk_Vec4 sub_07fd1a0(Unk_NdPlayerCollision* c, const Unk_Vec4* from, const Unk_Vec4* to, bool keepFilter, Process* ignore);
void sub_07fd5f0(Unk_NdPlayerCollision* c);
int sub_07fdcf0(const Unk_NdPlayerCollision* c, char* out, int size);
