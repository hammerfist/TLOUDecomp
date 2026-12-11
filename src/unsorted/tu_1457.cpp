// Reconstruction of TU 1457 (0xc506d0..0xc50a5a, 4 functions) by render-44.
// No source-path string: the TU's strings are the sceJpegEnc error messages only.  It sits after
// ndlib/render/particle/ngen/particle-update.cpp (TU 1456); tu_modules.csv labels it
// ndlib/render/particle by neighbour interpolation, but the code is a wrapper of the SDK JPEG
// encoder whose only callers are DumpFrameJpeg / DumpFrameJpegToTasker (TU 1368).
// Prototypes were already declared in unk/render.h (screen-shot section); the SDK imports are
// declared in unk/sce-jpeg-enc.h (new, render-44).
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // sub_0c84a70
#include "unk/render.h"         // sub_0c508b0, sub_0c508c0, MsgSetThreadChannel
#include "unk/sce-jpeg-enc.h"

// @func 0x00c506d0 sym=_ZL11sub_0c506d0PcmPKcz
// @func 0x00c50790 sym=_ZL11sub_0c50790PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c506d0, sub_0c50790)

// @func 0x00c508b0
// Buffer size for an RGBA image.
uint32_t sub_0c508b0(uint32_t width, uint32_t height)
{
    return width * height * 4;
}

// @func 0x00c508c0
// Encodes an image to JPEG (only mode 2 is handled; any other mode returns false).  The encoder
// memory is a 16-byte aligned stack allocation; *pSize is the output capacity on entry and the
// encoded size on success.  outW / outH are not read [V abi].  Errors print on channel 6.
bool sub_0c508c0(uint32_t width, uint32_t height, uint32_t stride, const uint8_t* pData,
                 int32_t mode, uint32_t outW, uint32_t outH, uint8_t* pOut, uint32_t* pSize)
{
    (void)outW;
    (void)outH;
    if (mode != 2)
        return false;

    Unk_JpegEncCreateParam createParam;
    createParam.field_00 = 8;
    createParam.field_04 = 0;
    int32_t memSize = sceJpegEncQueryMemorySize(&createParam);
    if (memSize < 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("sceJpegEncQueryMemorySize failed with error code %d\n", memSize);
        return false;
    }
    uint8_t* pMem = (uint8_t*)__builtin_alloca((int64_t)memSize + 0x10);
    pMem = (uint8_t*)(((uintptr_t)pMem + 0xf) & ~(uintptr_t)0xf);
    if (!pMem) {
        MsgSetThreadChannel(6);
        sub_0c84a70("Could not allocate %d bytes for jpeg encoder\n", memSize);
        return false;
    }
    Unk_JpegEncHandle handle;
    int32_t ret = sceJpegEncCreate(&createParam, pMem, memSize, &handle);
    if (ret < 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("sceJpegEncCreate failed with error code %d\n", ret);
        return false;
    }

    Unk_JpegEncEncodeParam param;
    param.field_00 = pData;
    param.field_08 = pOut;
    param.field_14 = *pSize;
    param.field_10 = stride * height;
    param.field_18 = width;
    param.field_1c = height;
    param.field_20 = stride;
    param.field_24 = 0;
    param.field_26 = 0;
    param.field_28 = 1;
    param.field_2a = 2;
    param.field_2b = 0x32;
    param.field_2c = 0;
    const int32_t encoded = sceJpegEncEncode(handle, &param, NULL);
    if (encoded < 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("sceJpegEncEncode failed with error code %d\n", encoded);
        return false;
    }
    const int32_t del = sceJpegEncDelete(handle);
    if (del < 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("sceJpegEncDelete failed with error code %d\n", del);
        return false;
    }
    *pSize = encoded;
    return true;
}
