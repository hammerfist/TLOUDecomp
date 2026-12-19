// Reconstruction of TU 1525 (0xc86820..0xc86997, 2 functions).
// No source-path string is attributed to this TU (it follows msg-mem.cpp).
// File name UNRESOLVED.
//
// Content: the engine's 32-bit error/result code and its message lookup.
// Layout read from the code: bits 0-15 = code within a subsystem, bits 16-26
// = subsystem ("facility", bextr 16/11), sign = success (<= 0) versus error
// (> 0). 0 is "Success"; facility 0 is a plain errno handed to strerror.
// Facility numbers and the subsystem names come from the message tables:
//   0x4f1 default   0x4f2 environment   0x4f3 database   0x4f4 socket messaging
//   0x4f5 cgfx compiler (external hook)  0x4f6 game/level   0x701 Linux errno
// The message tables are relro data of this TU; they are declared extern
// here and not reproduced (contents listed in docs/subsystems/corelib.md).

#include <string.h>

#include <stdint.h>

// Pointer tables in the image (address = name). Entry counts from the code.
extern const char *const g_14f5150[1];   // "Error from unknown subsystem"
extern const char *const g_14f5160[9];   // game errors: "Missing level/package", ...
extern const char *const g_14f51b0[127]; // Linux errno messages 0..126 (+ "Unknown Linux subsystem error")
extern const char *const g_14f55a8[1];   // "Success"
extern const char *const g_14f55b0[7];   // default errors: "General error", ...
extern const char *const g_14f55f0[4];   // default successes: "Success with warning", ...
extern const char *const g_14f5610[1];   // "Unknown environment subsystem error"
extern const char *const g_14f5618[1];   // "Success code, aux environment"
extern const char *const g_14f5620[4];   // database errors: "Generic SQL failure", ...
extern const char *const g_14f5640[1];   // "Success code, aux database"
extern const char *const g_14f5650[12];  // socket-messaging errors
extern const char *const g_14f56b0[1];   // "A response was received for the message specified"

// Optional message provider for facility 0x4f5 (cgfx compiler); never written
// by code in this image (only read here). Type INFERRED from the call.
const char *(*g_1b76700)(uint16_t code);

// errno (PS4 / FreeBSD numbering) -> Linux errno; unmapped values become
// 0x0f010000 | errno (facility 0x701 with bit 27). Table 0x119c870.
static const uint32_t kErrnoToLinux[0x7e] = {
    0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0x23, 0xc, 0xd, 0xe, 0xf,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d,
    0x1e, 0x1f, 0x20, 0x21, 0x22, 0xb, 0x3f, 0x4d, 0x4e, 0x42, 0x3e, 0xf010029, 0x53, 0x52,
    0xf01002c, 0xf01002d, 0xf01002e, 0xf01002f, 0xf010030, 0xf010031, 0xf010032, 0xf010033,
    0xf010034, 0xf010035, 0xf010036, 0xf010037, 0xf010038, 0xf010039, 0xf01003a, 0xf01003b,
    0x41b, 0x410, 0x432, 0x41a, 0xf010040, 0xf010041, 0x47, 0x5b, 0xf010044, 0xf010045,
    0xf010046, 0x5c, 0x5a, 0xf010049, 0x59, 0x54, 0xf01004c, 0xf01004d, 0xf01004e,
    0xf01004f, 0xf010050, 0xf010051, 0xf010052, 0xf010053, 0x56, 0xf010055, 0xf010056,
    0x44, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32,
    0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x40, 0x41, 0x25,
    0x24, 0x46, 0xf010075, 0xf010076, 0xf010077, 0xf010078, 0xf010079, 0x45, 0xf01007b,
    0xf01007c, 0x55,
};

// @func 0x00c86820
// Converts a 16-bit errno value to a result code (see kErrnoToLinux).
// No callers in the image. Original name UNRESOLVED.
// UNRESOLVED: several entries (e.g. 0x41b, 0x410) are not Linux errno values;
// their meaning is unknown.
// The argument is truncated to 16 bits in the body (movzx eax, di), so it is not
// passed as a zero-extended uint16_t.
uint32_t sub_0c86820(int32_t code)
{
    uint32_t err = (uint16_t)code;
    if (err <= 0x7d)
        return kErrnoToLinux[err];
    return err | 0xf010000u;
}

static inline const char *Lookup(const char *const *table, uint64_t count, uint16_t code)
{
    return table[code < count ? code : count - 1];
}

// @func 0x00c86840
// Message string for the result code stored at *pCode (member of a 4-byte
// result object, INFERRED). Out-of-range codes clamp to the table's last
// entry. Original name UNRESOLVED.
const char *sub_0c86840(const int32_t *pCode)
{
    int32_t code = *pCode;
    if (code == 0)
        return "Success";
    uint32_t facility = ((uint32_t)code >> 16) & 0x7ff;
    if (facility == 0x4f5) {
        if (g_1b76700)
            return g_1b76700((uint16_t)code);
        return code > 0 ? "Generic cgfx compiler error" : "Success code, cgfx compiler";
    }
    if (facility == 0)
        return strerror(code);
    const uint16_t low = (uint16_t)code;
    const char *const *table = g_14f5150;
    uint64_t count = 1;
    switch (facility) {
    case 0x4f1:
        table = code > 0 ? g_14f55b0 : g_14f55f0;
        count = code > 0 ? 7 : 4;
        break;
    case 0x4f2:
        table = code > 0 ? g_14f5610 : g_14f5618;
        count = 1;
        break;
    case 0x4f3:
        table = code > 0 ? g_14f5620 : g_14f5640;
        count = code > 0 ? 4 : 1;
        break;
    case 0x4f4:
        table = code > 0 ? g_14f5650 : g_14f56b0;
        count = code > 0 ? 12 : 1;
        break;
    case 0x4f6:
        table = code > 0 ? g_14f5160 : g_14f55a8;
        count = code > 0 ? 9 : 1;
        break;
    case 0x701:
        table = code > 0 ? g_14f51b0 : g_14f55a8;
        count = code > 0 ? 0x7f : 1;
        break;
    }
    return table[low < count ? low : count - 1];
}
