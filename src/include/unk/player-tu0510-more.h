#pragma once
#include "unk/player-edge.h"
bool sub_04e6af0(Process* obj);
bool sub_04e6b60(Process* obj);
U32 sub_04e6ba0(Process* obj);
U32 sub_04e6c70(U32 id);
bool sub_04e6dc0(Process* obj, U32 screen);
void sub_04e6e70(EdgeDetail::NearbySearch* search);
void sub_04e7280(EdgeDetail::NearbySearch* search, const Locator* loc, bool ignoreVisibility, Process* primary);
bool sub_04e7530(void* self, Unk_NearbySearchRequest* request, bool command);
