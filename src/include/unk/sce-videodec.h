// libSceVideodec imports (PS4 system library).  NOT an original header; SDK code is not
// reconstructed, only the entry points called by game code are declared.  Owner: o55-gmov-1.
// The handle/argument types are placeholders: callers pass the address of a decoder
// control block inside their own object (movie-player.cpp, 0x83e7c1).
#ifndef UNK_SCE_VIDEODEC_H
#define UNK_SCE_VIDEODEC_H

#include <stdint.h>

extern "C" int32_t sceVideodecDeleteDecoder(void *pHandle);   // import

// ---- render-42: imports called by movie-player.cpp 0x83ec90 (same placeholder style) ----
extern "C" int32_t sceVideodecQueryResourceInfo(const void *pConfig, void *pRsrcInfo);                 // import
extern "C" int32_t sceVideodecCreateDecoder(const void *pConfig, const void *pRsrcInfo, void *pCtrl);   // import
extern "C" int32_t sceVideodecReset(void *pCtrl);                                                       // import
extern "C" int32_t sceVideodecDecode(void *pCtrl, const void *pInput, void *pFrameBuffer, void *pPicture);   // import (0x83d499)
extern "C" int32_t sceVideodecFlush(void *pCtrl, void *pFrameBuffer, void *pPicture);                   // import (0x83d4fe)
// ---- end render-42 ----

#endif // UNK_SCE_VIDEODEC_H
