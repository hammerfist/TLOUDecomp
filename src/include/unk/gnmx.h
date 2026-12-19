// unk/gnmx.h: interface of the prebuilt Gnmx library as called from ndlib/render/ndgi.
//
// NOT an original header.  Owner: render-1.  Scope: TUs 1824, 1829 and 1848 (prebuilt SDK code,
// 0xdd0810..0xe06c7e; TU 1829's path string is .../target/src/gnmx/gfxcontext.cpp, the other two
// have none).  Not reconstructed (root AGENTS.md: SDK code gets interfaces only).  Every function
// keeps its placeholder name; parameter types come from the register use of the ndgi callers
// (ndgi-orbis-device-context.cpp, TU 1312) and are [I] unless tagged.
#ifndef UNK_GNMX_H
#define UNK_GNMX_H

#include <stdint.h>

struct Unk_GnmxGfxContext;   // receiver of the TU 1848 calls: the ndgi device context itself (+0x000)
struct Unk_Gnmx1824;         // receiver of the TU 1824 calls: the member at device context +0x2e8

// TU 1848.
void* sub_0dfbcb0(Unk_GnmxGfxContext* p, uint32_t size, uint32_t a);   // returns writable memory [V 0xb2ec67]
void  sub_0dfcaf0(Unk_GnmxGfxContext* p, void* q, uint32_t a, uint32_t b, uint32_t c);
void  sub_0dfcf40(Unk_GnmxGfxContext* p, uint32_t a, void* q, uint32_t b);
void  sub_0dfa630(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9fa0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9ef0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9fd0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0df9f70(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void  sub_0dfc440(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfc320(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfbb30(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfbc40(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfc2a0(Unk_GnmxGfxContext* p, uint32_t a);
void  sub_0dfccf0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c);
void  sub_0dfcff0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void  sub_0dfc9a0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, void* q, uint32_t c, uint64_t d,
                  uint32_t e, uint32_t f);

// TU 1848: blend.
void  sub_0df9e90(Unk_GnmxGfxContext* p, uint32_t target, uint32_t control);   // per render target 0..7
void  sub_0df9ec0(Unk_GnmxGfxContext* p, float r, float g, float b, float a);
void  sub_0df9e50(Unk_GnmxGfxContext* p, uint32_t mask);

// TU 1843 (no path string).
void  sub_0df50a0(uint32_t* p, bool enable);   // bit 30 of *p = enable, other bits kept [V 0xdf50a0]

// TU 1824.
void  sub_0dd2ea0(Unk_Gnmx1824* p, uint32_t stage, uint32_t a, uint32_t b, void* q);
void  sub_0dd3670(Unk_Gnmx1824* p, uint32_t stage, void* q, uint32_t dwords);
void  sub_0dd21d0(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);   // one constant buffer
void  sub_0dd19b0(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);   // one sampler

// TU 1843 (no path string): Gnm control-word setters on a uint32_t word, called from
// ndgi-orbis.cpp (TU 1311).  Argument roles [I]; values come from ndgi's translation tables.
void     sub_0df5090(uint32_t* p);                                   // blend: init
void     sub_0df50c0(uint32_t* p, uint32_t src, uint32_t func, uint32_t dst);   // blend: colour
void     sub_0df50e0(uint32_t* p, uint32_t src, uint32_t func, uint32_t dst);   // blend: alpha
void     sub_0df5110(uint32_t* p, bool enable);                      // blend: separate alpha
uint32_t sub_0df5130(const uint32_t* p);
uint32_t sub_0df5140(const uint32_t* p);
uint32_t sub_0df5150(const uint32_t* p);
uint32_t sub_0df5160(const uint32_t* p);
void     sub_0df51b0(uint32_t* p);                                   // primitive setup: init
void     sub_0df51c0(uint32_t* p, uint32_t a);
void     sub_0df51d0(uint32_t* p, uint32_t a);
void     sub_0df51e0(uint32_t* p, uint32_t a, uint32_t b);
void     sub_0df54b0(uint32_t* p);
void     sub_0df5550(uint32_t* p, uint32_t a);
void     sub_0df55d0(uint32_t* p, uint32_t a, uint32_t b);
void     sub_0df58a0(uint32_t* p);                                   // depth-stencil: init
void     sub_0df58b0(uint32_t* p, bool a, uint32_t b);
void     sub_0df58d0(uint32_t* p, uint32_t a);
void     sub_0df58f0(uint32_t* p, uint32_t a);
void     sub_0df5910(uint32_t* p, bool a);
void     sub_0df5920(uint32_t* p, bool a);
void     sub_0df5930(uint32_t* p, bool a);
void     sub_0df5a80(uint32_t* p);                                   // stencil: init
void     sub_0df5a90(uint32_t* p, uint32_t a, uint32_t b, uint32_t c);
void     sub_0df5ab0(uint32_t* p, uint32_t a, uint32_t b, uint32_t c);
// TU 1838: packs a Gnm DataFormat word [V 0xddf180: a | b << 8 | c << 12 | d << 15 | e << 18 | f << 21].
uint32_t sub_0ddf180(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f);
// TU 1850.
uint32_t sub_0e091d0(void);
// Prebuilt Gnm / Gnmx code (0xdcf000..0xe0d000) called from ndgi-orbis.cpp batch 2 (TU 1311).
// Receivers: Unk_GnmxComputeContext is the ndgi compute object itself, Unk_GnmxDcb its member at
// +0x10, Unk_GnmxComputeQueue the ndgi compute queue at +0x00.  Argument types [I] from the calls.
struct Unk_GnmxComputeContext;
struct Unk_GnmxDcb;
struct Unk_GnmxComputeQueue;
void     sub_0dd9ab0(Unk_GnmxGfxContext* p, void* a, uint32_t b, void* dcb, uint32_t dcbSize, void* ccb,
                     uint32_t ccbSize);
void     sub_0dd9b90(Unk_GnmxGfxContext* p);
void     sub_0dfcfa0(Unk_GnmxGfxContext* p, uint32_t a);
void     sub_0dcffa0(Unk_GnmxComputeContext* p);
void     sub_0dcffb0(Unk_GnmxComputeContext* p);
void     sub_0dcffc0(Unk_GnmxComputeContext* p, void* buf, uint32_t size);
void     sub_0dd0270(Unk_GnmxComputeContext* p);
void     sub_0ddc6e0(void* p);
void*    sub_0e0c320(Unk_GnmxDcb* p, uint32_t size, uint32_t align);   // returns command-buffer memory
void     sub_0e0c290(Unk_GnmxDcb* p, const void* pRegs, uint32_t a);
void     sub_0e0c3a0(Unk_GnmxDcb* p, uint32_t reg, const void* pDesc);
void     sub_0e0c460(Unk_GnmxDcb* p, uint32_t reg, void* pData);
void     sub_0e0c490(Unk_GnmxDcb* p, uint32_t reg, const void* pData, uint32_t dwords);
void     sub_0e0c760(Unk_GnmxDcb* p, uint32_t a, uint32_t b, void* pDst, uint32_t sel, uint64_t data,
                     uint32_t c, uint32_t d);
void     sub_0e0cb10(Unk_GnmxDcb* p, void* pLabel, uint32_t mask, uint32_t func, uint32_t value);
void     sub_0e0cbd0(Unk_GnmxDcb* p, uint32_t a, uint32_t b);
void     sub_0e0ceb0(Unk_GnmxDcb* p, uint32_t a, uint32_t b);
void     sub_0e0cee0(Unk_GnmxDcb* p, uint32_t a);
void     sub_0e0cc10(Unk_GnmxDcb* p, const char* name);   // calls sceGnmInsertPushMarker
void     sub_0e0ccc0(Unk_GnmxDcb* p);                     // calls sceGnmInsertPopMarker
void     sub_0e0c590(Unk_GnmxDcb* p, const char* name);   // calls sceGnmInsertSetMarker
void     sub_0e0c6e0(Unk_GnmxDcb* p, uint32_t a, uint32_t b, volatile uint64_t* pLabel, uint32_t sel,
                     uint64_t data, uint32_t c, uint32_t d);   // end-of-pipe label write [I]
void     sub_0dfd020(Unk_GnmxGfxContext* p);
bool     sub_0e09000(void);   // returns sceGnmAreSubmitsAllowed()
uint32_t sub_0dd7d00(const void* pVsShader);                       // fetch-shader size [I]
// build the fetch shader [I]; modifier in rsi, VS shader in rdx [V 0xdd7da3/0xdd7dab: rdx read at +0x08/+0x24;
// caller 0xb2a97a passes vs+0x10 in rsi, vs->m_shader in rdx]
void     sub_0dd7d80(void* pFetch, void* pModifier, const void* pVsShader);
void     sub_0e0beb0(Unk_GnmxDcb* p, uint32_t x, uint32_t y, uint32_t z, uint8_t a);
void     sub_0dd0380(Unk_GnmxComputeQueue* p);
bool     sub_0dd03a0(Unk_GnmxComputeQueue* p, void* ring, uint32_t dwords, uint32_t* pReadPtr);
void     sub_0dd0400(Unk_GnmxComputeQueue* p);
int32_t  sub_0dd0610(Unk_GnmxComputeQueue* p, Unk_GnmxComputeContext* pCompute);   // 0 = kSubmitOK [N]
void     sub_0e08f40(uint32_t id);
int32_t  sub_0e08ef0(uint32_t* pId, uint32_t pipe, uint32_t queue, void* ring, uint32_t dwords,
                     uint32_t** ppReadPtr, uint32_t mode);
void     sub_0ddce60(void* pInfo, const void* pData);
void     sub_0ddce90(void* pInfoB, void* pInfoA, const void* pData);
uint32_t sub_0de1460(const void* p);
uint32_t sub_0de11a0(const void* p);
uint32_t sub_0de1730(const void* p);
uint32_t sub_0de1a30(const void* p);
uint32_t sub_0de1c30(const void* p);
uint32_t sub_0de1ca0(const void* p);
uint32_t sub_0ddf410(uint32_t a);
uint32_t sub_0ddf5d0(const uint32_t* p);
void     sub_0dde680(void* pBuffer, uint64_t addr, uint32_t a, uint32_t count);   // count in ecx [V 0xb2ed4e]
void     sub_0dde5d0(void* pBuffer, uint32_t a);
// Called from ndgi-orbis-device-context.cpp batch 2 (TU 1312).  Types [I] from the calls.
void     sub_0dd7460(Unk_Gnmx1824* p);
void     sub_0dd7780(Unk_Gnmx1824* p);
void     sub_0dd7790(Unk_Gnmx1824* p);
void     sub_0dd7870(Unk_Gnmx1824* p);
void     sub_0dfa680(Unk_GnmxGfxContext* p, uint32_t a);
void     sub_0dfaa70(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c);
void     sub_0dfa820(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0dfa8d0(Unk_GnmxGfxContext* p, uint32_t a, uint64_t addr);
void     sub_0dfb0f0(Unk_GnmxGfxContext* p, uint32_t x, uint32_t y, uint32_t z, uint8_t a);
void     sub_0dfb1e0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0dfb3c0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0dfb400(Unk_GnmxGfxContext* p, uint64_t addr);
void     sub_0dfb430(Unk_GnmxGfxContext* p, uint32_t count);
void     sub_0dfb450(Unk_GnmxGfxContext* p, uint32_t a);
void     sub_0dfcb50(Unk_GnmxGfxContext* p);
uint32_t sub_0e08a60(const void* p);
void     sub_0ddbc20(void* p, uint64_t addr, void* q, uint32_t a, uint32_t b);
void     sub_0dd2c70(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);
void     sub_0dd2720(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, void* q);
void     sub_0dd34c0(Unk_Gnmx1824* p, uint32_t stage, uint32_t a, uint32_t b);
void     sub_0ddc1b0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c, uint32_t d);
void     sub_0dfb170(Unk_GnmxGfxContext* p, uint32_t offset, uint8_t a);
void     sub_0dfca30(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, void* q, uint32_t c, uint64_t d,
                     uint32_t e, uint32_t f);
uint32_t sub_0df7a60(const void* p);
uint32_t sub_0df77d0(const void* p);
void     sub_0dfa0b0(Unk_GnmxGfxContext* p, uint8_t stencil);
void     sub_0dfa090(Unk_GnmxGfxContext* p, float depth);
void     sub_0df5330(uint32_t* p);
void     sub_0df5390(uint32_t* p, uint32_t a);
void     sub_0df5380(uint32_t* p, uint32_t a);
void     sub_0dfc270(Unk_GnmxGfxContext* p, uint32_t reg);
void     sub_0e08d30(void* pBuffer, uint32_t a);
void     sub_0dfc780(Unk_GnmxGfxContext* p, uint32_t a, void* q);
void     sub_0dfc2f0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0dfd270(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0df66a0(uint32_t* p);
void     sub_0df66b0(uint32_t* p, bool a);
void     sub_0dfd210(Unk_GnmxGfxContext* p, uint32_t reg);
void     sub_0dfc5a0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0dfb320(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint8_t c, uint32_t d, uint32_t e,
                     uint32_t f);
void     sub_0dfc2d0(Unk_GnmxGfxContext* p, uint32_t a);
void     sub_0dd9a50(Unk_GnmxGfxContext* p);   // render-1: was (p, void* q); only rdi is read [V abi 0xdd9a50; its callees
                                              // 0xdcef10 (ret) and 0xdd5af0 read no argument], and 0xb385a0 / 0xb3ca90 pass one
void     sub_0dfc0c0(Unk_GnmxGfxContext* p, uint16_t a, uint32_t b, uint16_t c, uint32_t d);
void     sub_0dfcd70(Unk_GnmxGfxContext* p, const char* name);
void     sub_0dfce20(Unk_GnmxGfxContext* p);
void     sub_0dfc660(Unk_GnmxGfxContext* p, void* q);
void     sub_0dfd230(Unk_GnmxGfxContext* p, uint32_t a);
void     sub_0dda0a0(Unk_GnmxGfxContext* p);
void     sub_0dcfc40(Unk_GnmxGfxContext* p, uint32_t slot, void* pTarget);
void     sub_0dfa210(Unk_GnmxGfxContext* p, void* pDepth);
void     sub_0dfbff0(Unk_GnmxGfxContext* p, uint32_t a, float zMin, float zMax, const float* pScale,
                     const float* pOffset);
void     sub_0dfc0f0(Unk_GnmxGfxContext* p, uint32_t l, uint32_t t, uint32_t r, uint32_t b, uint32_t a);
void     sub_0dfc150(Unk_GnmxGfxContext* p, uint32_t l, uint32_t t, uint32_t r, uint32_t b, uint32_t a);
void     sub_0dd0ba0(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, const void* q);
void     sub_0dd1160(Unk_Gnmx1824* p, uint32_t stage, uint32_t slot, const void* q);
void     sub_0dfa530(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c, uint64_t addr, uint32_t size,
                     uint32_t d);
void     sub_0dd4540(Unk_Gnmx1824* p, const void* vs, uint32_t modifier, const void* fetch, void* pTable);
void     sub_0dd4700(Unk_Gnmx1824* p, const void* ps, void* pTable);
void     sub_0dd5fb0(Unk_Gnmx1824* p, void* q);
void     sub_0dd5fc0(Unk_Gnmx1824* p, uint32_t a, void* q);
void     sub_0df9df0(Unk_GnmxGfxContext* p, uint32_t reg, uint32_t value);
void     sub_0df9e20(Unk_GnmxGfxContext* p, uint32_t reg, uint32_t value);
void     sub_0df5f20(void* pLocations);
void     sub_0df5fb0(void* pLocations, uint32_t pixel, uint32_t sample, int32_t offset, uint32_t a);
void     sub_0dfc600(Unk_GnmxGfxContext* p, const void* pLocations);
void     sub_0dfc5d0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b);
void     sub_0df5b40(uint32_t* p);
void     sub_0df5b60(uint32_t* p, uint32_t a);
void     sub_0dfa000(Unk_GnmxGfxContext* p, uint32_t reg);
uint32_t sub_0ddf540(const uint32_t* pFormat);   // bits per element [I from 0xb30c51]
void     sub_0dd61e0(void* pTable, const void* p, uint8_t a);
void     sub_0dd4910(Unk_Gnmx1824* p, const void* shader, void* pTable);
void     sub_0dde540(void* pVSharp, uint64_t addr, uint32_t format, uint32_t stride, uint32_t count);
void     sub_0ddc250(Unk_GnmxGfxContext* p, void* q, uint32_t a, uint32_t b, uint32_t c);
void     sub_0dfacd0(Unk_GnmxGfxContext* p, uint32_t a, uint32_t stage, uint32_t b, uint32_t c, uint32_t d);
void     sub_0dfbb60(Unk_GnmxGfxContext* p, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e,
                     uint32_t f);
// TU 1849 (no path string), called from ndgi-orbis-device.cpp (render-2): reads dwords 0, 1 and 3
// of a Gnm texture descriptor; the caller shifts the result left by 8 to get the GPU address [V 0xb3603f].
uint32_t sub_0e08a60(const void* pTexture);
// Gnm (no path string), called from ndgi-orbis-device.cpp (render-2) with 0x80 [V 0xb3a829]; the u32
// result is the byte size of two arrays allocated with alignment 0x400.
uint32_t sub_0dd5a20(uint32_t a);
// TU 1849 (no path string), tail-called by ndgi-orbis-device.cpp 0xb43c50 with a texture
// descriptor and the forwarded mip range [V abi: rdi deref, esi, edx].
void     sub_0e071d0(void* pTexture, uint32_t a, uint32_t b);
// ---- render-21: Gnm calls from ndgi-orbis-device.cpp (TU 1313); interface only, roles [I] ----
uint32_t sub_0e073b0(const void* pTexture);   // data format of a T#; the u32 is passed on to sub_0ddf5d0 [V 0xb43db4]
uint32_t sub_0e08db0(const void* pTexture);   // resource memory type of a T# (0x10 = kResourceMemoryTypeRO [N 0xb41851])
void     sub_0e081a0(void* pTexture, uint32_t addr256);   // T# base address >> 8 (tail call from 0xb3fa70)
// ---- render-33: Gnm calls from ndgi-orbis-device.cpp (TU 1313); interface only ----
// TU 1848, called by 0xb3aa70 with the device context; tail of sceGnmDrawInitDefaultHardwareState350.
// The eax result is not read by the caller.
void     sub_0df9910(Unk_GnmxGfxContext* p);
// TU 1836, called by 0xb3ae90 as (g_1a38dd0 / g_1a38de0, memory, byte size) [V 0xb3b2a1].
void     sub_0dde960(void* p, void* pMemory, uint32_t size);
// TU 1853, called by 0xb3aa70 with device context +0x40 when its first qword is set; wraps
// sceGnmDispatchInitDefaultHardwareState.  The eax result is not read by the caller.
void     sub_0e0b970(void* p);
// ---- render-1: prebuilt Gnm / GpuAddress interfaces used by ndgi-orbis-device.cpp (TU 1313) ----
// Moved from that file (cross-TU declarations belong in headers).  Interface only.
struct Unk_GpuTilingParams;   // defined below with the GpuAddress declarations
// Prebuilt Gnm code used by ComputeAlignemt (TU 1849 / 1585).  Roles INFERRED from the call
// pattern (texture description, texture init, size / alignment query, tile mode).
struct Unk_GnmTexSpec       // 0x2c bytes, field order from the stores at 0xb3e1db..0xb3e230 [V]
{
    uint32_t field_00;      // texture type: 0xb cube, 0xd array, 0xf multisampled array
    uint32_t field_04;      // width
    uint32_t field_08;      // height
    uint32_t field_0c;      // 1
    uint32_t field_10;      // 0
    uint32_t field_14;      // mip count
    uint32_t field_18;      // slice count (cubes: / 6)
    uint32_t field_1c;      // Gnm data format (GetFormat)
    uint32_t field_20;      // tile mode
    uint32_t field_24;      // sub_0e091d0()
    uint32_t field_28;      // log2 of the sample count
};
void     sub_0e06c80(Unk_GnmTexSpec* pSpec);                       // initialises the description
int32_t  sub_0e06ca0(void* pTexture, const Unk_GnmTexSpec* pSpec); // 0 on success
uint64_t sub_0e07220(const void* pTexture);                        // low dword size, high dword alignment
int32_t  sub_0cd2410(uint32_t mode, uint32_t* pTileMode, uint32_t kind, uint32_t format, uint32_t samples);

// Prebuilt Gnm (TU 1838): stencil data format for a stencil format and number type [V 0xddf440].
uint32_t sub_0ddf440(uint32_t stencilFormat, uint32_t numberType);

// Command-buffer cursor of the prebuilt Gnm code (TU 1840) [V 0xde8310]: +0x00 begin, +0x08
// end, +0x10 write pointer, +0x18 out-of-space callback (dwords, +0x20 user data).
struct Unk_GnmCmdCursor
{
    uint32_t* m_pBegin;
    uint32_t* m_pEnd;
    uint32_t* m_pCmd;
    bool    (*m_pfnReserve)(Unk_GnmCmdCursor* p, uint32_t dwords, void* pUser);
    void*     m_pUser;
    uint64_t  m_28[3];   // not used here; the object is 0x40 bytes [V stack frames 0xb4fdc0, 0xb4fe40]
};
// Writes a NOP packet of 'dwords' dwords at m_pCmd (one dword: 0x80000000) and advances it;
// asks m_pfnReserve first when there is not enough room.  [V 0xde8310]
void sub_0de8310(Unk_GnmCmdCursor* p, uint32_t dwords);

// GpuAddress library (TU 1585, prebuilt): tile one untiled surface into pDst.  INFERRED from the
// use below (the counterpart of the untiling call in FinalizeReadBack).
int32_t sub_0cdd1b0(void* pDst, const void* pSrc, const Unk_GpuTilingParams* pTp);

// Gnm DataFormat helpers (TU 1838).  INFERRED: 0xddb920 tests whether the format needs its own
// T# (taken as 'reinterpret'); 0xddf8b0 returns channel i's destination select.
bool     sub_0ddb920(const uint32_t* pDataFormat);
uint32_t sub_0ddf8b0(const uint32_t* pDataFormat, uint32_t channel);

// GPU-address helper (TU 1585, prebuilt): byte offset and size of one mip / slice of a T#.
// INFERRED from the use below (the offset is added to the base address).
int32_t sub_0cdc9f0(uint64_t* pOffset, uint64_t* pSize, const void* pTexture, uint32_t mip, uint32_t slice);

// Prebuilt Gnm render-target code (TU 1839) used by 0xb425f0.  Roles INFERRED from the calls.
struct Unk_GnmRtSpec        // render-target description, field order from 0xb42839..0xb4288f [V]
{
    uint32_t field_00;      // width
    uint32_t field_04;      // height
    uint32_t field_08;      // 0
    uint32_t field_0c;      // slice count
    uint32_t field_10;      // Gnm data format
    uint32_t field_14;      // tile mode
    uint32_t field_18;      // sub_0e091d0()
    uint32_t field_1c;      // log2 of the sample count
    uint32_t field_20;      // log2 of the fragment count (at most 3)
    uint32_t field_24;      // bit 0: desc +0x28 bit 63, bit 1: desc +0x28 bit 56; other bits kept
    uint8_t  pad_28[4];
};
void     sub_0df6750(Unk_GnmRtSpec* pSpec);                     // initialises the description
int32_t  sub_0df67a0(void* pTarget, const Unk_GnmRtSpec* pSpec); // 0 on success
// Both callers pass 0 for a4 and a5 [V 0xb426bd, 0xb426c0, 0xe07384, 0xe07387]; their types are INFERRED.
int32_t  sub_0df72d0(void* pTarget, const void* pTexture, uint32_t mip, uint32_t fragments, uint64_t a4,
                      uint64_t a5);
uint32_t sub_0df6b90(void* pTarget, uint32_t format);
uint64_t sub_0df7000(const void* pTarget);                       // low dword size, high dword alignment
uint64_t sub_0df70a0(const void* pTarget);                       // same for the second surface
uint32_t sub_0df7930(void* pTarget, uint32_t addr256);
void     sub_0df7ca0(void* pTarget, uint32_t addr256);

// Prebuilt Gnm depth-target code (TU 1838) used by 0xb42c70.  Roles INFERRED from the calls.
struct Unk_GnmDepthSpec     // depth-target description, field order from 0xb42ec6..0xb42efa [V]
{
    uint32_t field_00;      // width
    uint32_t field_04;      // height
    uint32_t field_08;      // 0
    uint32_t field_0c;      // slice count
    uint32_t field_10;      // sub_0ddf630(data format)
    uint32_t field_14;      // 1 with a stencil plane
    uint32_t field_18;      // tile mode
    uint32_t field_1c;      // sub_0e091d0()
    uint32_t field_20;      // log2 of the sample count
    uint32_t field_24;      // bit 0 set by the caller
};
void     sub_0ddf9f0(Unk_GnmDepthSpec* pSpec);
uint32_t sub_0ddf630(const uint32_t* pDataFormat);
int32_t  sub_0ddfa40(void* pTarget, const Unk_GnmDepthSpec* pSpec);   // 0 on success
uint64_t sub_0de02c0(const void* pTarget);                            // result unused here
uint64_t sub_0de0380(const void* pTarget);                            // low dword size, high dword alignment
void     sub_0de10b0(void* pTarget, uint32_t addr256);
void     sub_0de1370(void* pTarget, uint32_t addr256);
void     sub_0de1630(void* pTarget, uint32_t addr256);
void     sub_0de1930(void* pTarget, uint32_t addr256);

// Gnm V# initialisers (TU 1838) used by 0xb43120.  Roles INFERRED from the arguments.
void sub_0dde840(void* pVSharp, const void* pBase, uint32_t size);                    // bytes
void sub_0dde770(void* pVSharp, const void* pBase, uint32_t stride, uint32_t count);  // structured
void sub_0dde870(void* pVSharp, const void* pBase, uint32_t size);                    // no format
// ---- end render-1 ----

// ---- render-56: Gnmx calls from TU 1317 (src/unsorted/tu_1317.cpp); interface only ----
// TU 1829 (gnmx/gfxcontext.cpp): counterpart of sub_0dd9a50 on a stack context, called last
// [V 0xb4fba0, 0xb4fcae, 0xb4fd19]; role (destructor) [I].
void     sub_0dd9a80(Unk_GnmxGfxContext* p);
// TU 1848: one command with argument 1 into the context's command buffer [V 0xb4fd11]; role [I].
void     sub_0dfd0a0(Unk_GnmxGfxContext* p, uint32_t a);
// ---- end render-56 ----
#endif // UNK_GNMX_H

// GpuAddress (SDK) used by FinalizeReadBack (0xb40620, TU 1313); interface only.
struct Unk_GpuTilingParams { uint8_t m_data[0x30]; };   // [V 0xb40635: at most 0x30 bytes (rbp-0x50 .. the saved registers)]
void     sub_0cdbb10(Unk_GpuTilingParams* pOut, const void* pTexture, uint32_t mip, uint32_t slice);
void     sub_0cdc3e0(uint64_t* pSize, uint32_t* pAlign, const Unk_GpuTilingParams* pParams);
void     sub_0cdd540(void* pDst, uint64_t srcAddr, const Unk_GpuTilingParams* pParams);

// Gnm texture query used by 0xb43d90 (TU 1313, o55-ndgi-1); its result is passed by address to
// sub_0ddf5d0 [V 0xb43db4..0xb43dc0].  Interface only.
uint32_t sub_0e073b0(const void* pTexture);
// Gnm Texture::getResourceMemoryType [N assert text at 0xb41851]; 0x10 = kResourceMemoryTypeRO
// (TU 1313, o55-ndgi-1).  Interface only.
uint32_t sub_0e08db0(const void* pTexture);
