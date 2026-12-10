// Provisional declarations for the libScePngDec / libSceJpegDec imports used by
// shared/src/ndlib/net/icon-manager.cpp (TU 1023, the only caller in the image).
// Project-written, NOT a Sony header.  Owner: o55-ndnet-6.  Others may append.
//
// Import names are NID-hash verified (nid_names table).  The prototypes are INFERRED
// from register usage at the call sites in TU 1023; struct type names are placeholders
// (Unk_*) and fields are named by offset, with the values the call sites store.
// Evidence tags: [V] written/read as described (address given), [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// libScePngDec
// ---------------------------------------------------------------------------

struct Unk_PngDecCreateParam {     // 0x0c bytes [V 0x9932b5]
    uint32_t field_00;             // +0x00 0x0c (size of this record) [I]
    uint32_t field_04;             // +0x04 0
    uint32_t field_08;             // +0x08 0x200 (maximum image width) [I]
};

struct Unk_PngDecParseParam {      // 0x10 bytes, zeroed first [V 0x99336b]
    const void* field_00;          // +0x00 file data
    uint32_t    field_08;          // +0x08 file size
    uint32_t    field_0c;          // +0x0c 0
};

struct Unk_PngDecImageInfo {       // filled by scePngDecParseHeader / scePngDecDecode
    uint32_t field_00;             // +0x00 width  [V 0x99338c]
    uint32_t field_04;             // +0x04 height [V 0x9933a5]
    uint8_t  pad_08[8];            // INFERRED size (0x10: the next stack object follows)
};

struct Unk_PngDecDecodeParam {     // 0x20 bytes [V 0x9933ba..0x9933f8]
    const void* field_00;          // +0x00 file data
    void*       field_08;          // +0x08 output pixels
    uint32_t    field_10;          // +0x10 file size
    uint32_t    field_14;          // +0x14 output size (width * height * 4)
    uint16_t    field_18;          // +0x18 0
    uint16_t    field_1a;          // +0x1a 0xff
    uint32_t    field_1c;          // +0x1c 0
};

extern "C" {
int32_t scePngDecQueryMemorySize(const Unk_PngDecCreateParam* pParam);
int32_t scePngDecCreate(const Unk_PngDecCreateParam* pParam, void* pMem, uint32_t memSize,
                        void** pHandle);
int32_t scePngDecParseHeader(const Unk_PngDecParseParam* pParam, Unk_PngDecImageInfo* pInfo);
int32_t scePngDecDecode(void* handle, const Unk_PngDecDecodeParam* pParam,
                        Unk_PngDecImageInfo* pInfo);
int32_t scePngDecDelete(void* handle);
}

// ---------------------------------------------------------------------------
// libSceJpegDec
// ---------------------------------------------------------------------------

struct Unk_JpegDecCreateParam {    // 0x0c bytes [V 0x993741]
    uint32_t field_00;             // +0x00 0x0c (size of this record) [I]
    uint32_t field_04;             // +0x04 2
    uint32_t field_08;             // +0x08 0x80 or 0x200 (maximum image width) [I]
};

struct Unk_JpegDecParseParam {     // 0x10 bytes, zeroed first [V 0x9937f8]
    const void* field_00;          // +0x00 file data
    uint32_t    field_08;          // +0x08 file size
    uint32_t    field_0c;          // +0x0c 0x10000
};

struct Unk_JpegDecImageInfo {      // filled by sceJpegDecParseHeader / sceJpegDecDecode
    uint32_t field_00;             // +0x00 width  [V 0x993824]
    uint32_t field_04;             // +0x04 height [V 0x993847]
    uint8_t  pad_08[0x0c];
    uint32_t field_14;             // +0x14 size of a second work buffer, 0 when none [V 0x993856]
    uint8_t  pad_18[0x10];         // INFERRED size (0x28: the next stack object follows)
};

struct Unk_JpegDecDecodeParam {    // 0x30 bytes [V 0x993880..0x9938f4]
    const void* field_00;          // +0x00 file data
    void*       field_08;          // +0x08 output pixels
    void*       field_10;          // +0x10 second work buffer (or NULL)
    uint32_t    field_18;          // +0x18 file size
    uint32_t    field_1c;          // +0x1c output size (width * height * 4)
    uint32_t    field_20;          // +0x20 size of field_10
    uint32_t    field_24;          // +0x24 0x10000
    uint16_t    field_28;          // +0x28 0
    uint16_t    field_2a;          // +0x2a 0xff
    uint32_t    field_2c;          // +0x2c 0
};

extern "C" {
int32_t sceJpegDecQueryMemorySize(const Unk_JpegDecCreateParam* pParam);
int32_t sceJpegDecCreate(const Unk_JpegDecCreateParam* pParam, void* pMem, uint32_t memSize,
                         void** pHandle);
int32_t sceJpegDecParseHeader(const Unk_JpegDecParseParam* pParam, Unk_JpegDecImageInfo* pInfo);
int32_t sceJpegDecDecode(void* handle, const Unk_JpegDecDecodeParam* pParam,
                         Unk_JpegDecImageInfo* pInfo);
int32_t sceJpegDecDelete(void* handle);
}
