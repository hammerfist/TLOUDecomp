#pragma once
#include "unk/player-tu0866-extra.h"
void ExposureMapScanJob(uint64_t arg);
void sub_096ef90(Unk_ExposureMapMgr* m, void** maps, uint32_t* sizes);
void sub_096f4a0(int targetX, int targetZ, const ExposureDetail::Metadata* meta, const uint8_t** maps, Unk_Bitmap2d128* out);
void sub_0970260();
