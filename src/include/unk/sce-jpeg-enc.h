// Provisional declarations for the libSceJpegEnc imports used by TU 1457 (src/unsorted/tu_1457.cpp,
// the only caller in the image).
// Project-written, NOT a Sony header.  Owner: render-44.  Others may append.
//
// Import names are NID-hash verified (they resolve as libSceJpegEnc::<name> in the database).
// The prototypes are INFERRED from register usage at the call sites in 0xc508c0; struct type
// names are placeholders (Unk_*) and fields are named by offset, with the values stored there.
// Evidence tags: [V] written/read as described (address given), [I] inferred.
#pragma once

#include <stdint.h>

// ---- render-44: TU 1457 ----
struct Unk_JpegEncCreateParam {    // 8 bytes, stored as one qword 8 [V 0xc508ea]
    uint32_t field_00;             // +0x00 8 (size of this record) [I]
    uint32_t field_04;             // +0x04 0
};

struct Unk_JpegEncEncodeParam {    // 0x30 bytes [V 0xc5095a..0xc50997]
    const void* field_00;          // +0x00 image data
    void*       field_08;          // +0x08 output buffer
    uint32_t    field_10;          // +0x10 image size (pitch * height)
    uint32_t    field_14;          // +0x14 output capacity
    uint32_t    field_18;          // +0x18 width
    uint32_t    field_1c;          // +0x1c height
    uint32_t    field_20;          // +0x20 pitch
    uint16_t    field_24;          // +0x24 0
    uint16_t    field_26;          // +0x26 0
    uint16_t    field_28;          // +0x28 1
    uint8_t     field_2a;          // +0x2a 2
    uint8_t     field_2b;          // +0x2b 0x32 (50: quality [I])
    uint32_t    field_2c;          // +0x2c 0
};

typedef void* Unk_JpegEncHandle;

extern "C" {
int32_t sceJpegEncQueryMemorySize(const Unk_JpegEncCreateParam* pParam);   // >= 0: bytes
int32_t sceJpegEncCreate(const Unk_JpegEncCreateParam* pParam, void* pMemory, uint32_t size,
                         Unk_JpegEncHandle* pHandle);
int32_t sceJpegEncEncode(Unk_JpegEncHandle handle, const Unk_JpegEncEncodeParam* pParam,
                         void* pOutInfo);                                   // >= 0: bytes written
int32_t sceJpegEncDelete(Unk_JpegEncHandle handle);
} // extern "C"
// ---- end render-44 ----
