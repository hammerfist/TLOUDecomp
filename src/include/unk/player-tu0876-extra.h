#pragma once
#include "unk/game-object.h"
#include "unk/nav.h"
bool sub_0873d30(Unk_Vec4* out, NavMap* map, void* bits, const Unk_Vec4* from, const Unk_Vec4* to, const Unk_Vec4* limit);
Unk_Vec4 sub_0874130(Character* character, Unk_NavMesh* mesh, Unk_NavPoly* poly, const Unk_Vec4* point, float limit);
