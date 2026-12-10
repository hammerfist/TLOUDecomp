// libSceVideodec imports (PS4 system library).  NOT an original header; SDK code is not
// reconstructed, only the entry points called by game code are declared.  Owner: o55-gmov-1.
// The handle/argument types are placeholders: callers pass the address of a decoder
// control block inside their own object (movie-player.cpp, 0x83e7c1).
#ifndef UNK_SCE_VIDEODEC_H
#define UNK_SCE_VIDEODEC_H

#include <stdint.h>

extern "C" int32_t sceVideodecDeleteDecoder(void *pHandle);   // import

#endif // UNK_SCE_VIDEODEC_H
