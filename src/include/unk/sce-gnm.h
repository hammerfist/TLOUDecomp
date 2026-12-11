// Gnm / Gnmx entry points called by the ndgi device layer (shared/src/ndlib/render/ndgi/).
// NOT an original header.  Owner: o55-rnd-5.  Others may append; do not reorder.
//
// Gnm, Gnmx and the GPU driver are SDK code and are not reconstructed (AGENTS.md); only the
// entry points that game code calls are declared, under their address placeholders.
// Evidence tags: [V] register dataflow at the given address, [I] inferred.
#ifndef UNK_SCE_GNM_H
#define UNK_SCE_GNM_H

#include <stdint.h>

// ---- libSceGnmDriver import thunks (TU 1850: 5-byte `jmp` to the import) ----
// The import each one jumps to is named by its NID; the thunk itself keeps its placeholder.
// Parameter lists from the callers' register dataflow (frame-submission.cpp 0xb4a1cc,
// 0xb4a2b7, 0xb4a907).
// -> sceGnmSubmitCommandBuffers
int32_t sub_0e08e30(uint32_t count, void* const* ppDcbAddrs, const uint32_t* pDcbSizes,
                    void* const* ppCcbAddrs, const uint32_t* pCcbSizes);
// -> sceGnmSubmitAndFlipCommandBuffers
int32_t sub_0e08e50(uint32_t count, void* const* ppDcbAddrs, const uint32_t* pDcbSizes,
                    void* const* ppCcbAddrs, const uint32_t* pCcbSizes, uint32_t videoOutHandle,
                    uint32_t displayBufferIndex, uint32_t flipMode, int64_t flipArg);
// -> sceGnmDingDong
void    sub_0e08f50(uint32_t vqueueId, uint32_t nextOffsetDw);
// -> sceGnmSubmitDone (callers submit-done-keep-alive.cpp 0xabb870, 0xabba30; result unused)
int32_t sub_0e08ff0();

// ---- Gnm command buffer and compute queue (TUs 1823, 1853: SDK library code) ----

// A command ring as frame-submission.cpp 0xb4a780 walks it [V]: write pointer +0x10, limit
// +0x08, start +0x00, size in dwords +0x38.  The packet writers below advance +0x10.
struct Unk_GnmRing
{
    uint32_t* m_00;          // +0x00 [V] start
    uint32_t* m_08;          // +0x08 [V] limit (reset to m_00 + m_38)
    uint32_t* m_10;          // +0x10 [V] write pointer
    uint8_t   pad_18[0x20];
    uint32_t  m_38;          // +0x38 [V] size in dwords
};

// The queue object passed to sub_0dd0420 [V 0xdd0420]: +0x08 vqueue id handed to the doorbell,
// +0x10 pointer to the GPU read offset (dwords), ring at +0x18.
struct Unk_GnmQueue
{
    uint8_t     pad_00[8];
    uint32_t    m_08;        // +0x08 [V] vqueue id
    uint32_t    pad_0c;
    uint32_t*   m_10;        // +0x10 [V] GPU read offset (dwords) [I]
    Unk_GnmRing m_18;        // +0x18 [V]
};

// 0xdd0420: queue the command buffers on the ring (0xdd0470) and ring the doorbell; 0 on
// success, 0x80000001 otherwise [V].
int32_t sub_0dd0420(Unk_GnmQueue* pQueue, uint32_t count, void* const* ppAddrs, const uint32_t* pSizes);
// 0xe0cab0: write an indirect-buffer packet (0xc0023f02) for (addr, size in dwords) [V].
void    sub_0e0cab0(Unk_GnmRing* pRing, void* pAddr, uint32_t sizeDw);
// 0xe0ce20: write `count` dwords of padding (NOP packet) [V].
void    sub_0e0ce20(Unk_GnmRing* pRing, uint32_t count);

// ---- render-33: TU 1850 functions called by ndgi-orbis-device.cpp 0xb3d750 ----
// -> sceGnmDebugHardwareStatus (thunk; caller passes 0 in edi)
void     sub_0e08f80(uint32_t flag);
// GPU clock in Hz: 0x364cc1c0 (911 MHz) when sceKernelIsNeoMode, otherwise 0x2faf0800 (800 MHz) [V 0xe09265]
uint64_t sub_0e09220(void);

#endif // UNK_SCE_GNM_H
