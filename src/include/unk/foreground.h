// Provisional declarations of the foreground instance system of ndlib/render:
// foreground.cpp (TU 1258, the instance table) and fg-draw-mgr.cpp (TU 1254, the draw
// manager built on it, global g_17a8d00).
// NOT an original header.  Owner: render-1.  Unk_FgInstance and Unk_Foreground were moved
// here unchanged from foreground.cpp (opus55-nav-1), because fg-draw-mgr.cpp derives from
// Unk_Foreground; other agents may append; keep edits small.
//
// Evidence tags: [V] offset/role read or written by the code as described, [N] name from
// image text, [I] inferred.
#ifndef UNK_FOREGROUND_H
#define UNK_FOREGROUND_H

#include <stddef.h>
#include <stdint.h>

#include "../../shared/corelib/memory/allocator-pool.h"   // Unk_AllocatorPool_14f47b0

struct Unk_AnimData;   // unk/anim-layer.h

// ---- foreground.cpp (TU 1258) ----

// Render instance (fg-instance.cpp), 0x3f0 bytes, 16-byte aligned.
struct __attribute__((aligned(16))) Unk_FgInstance
{
    U8 m_bytes[0x3f0];
    Unk_FgInstance();       // 0xafb070
    ~Unk_FgInstance();      // not called here; makes the array cookie appear [I]
};
void sub_0afb870(Unk_AllocatorPool_14f47b0* pPool);   // fg-instance.cpp: registers the instance pool [I]
void sub_0afb120(Unk_FgInstance* pInst);              // 0xafb120 fg-instance.cpp: called for every instance
                                                      // freed three frames earlier (FrameBegin) [V 0xac131c]

class Unk_Foreground
{
public:
    Unk_Foreground();
    void Init(U32 maxInstances);

    struct Head
    {
        void*           m_table[0x80];  // +0x000
        Unk_FgInstance* m_pInstances;   // +0x400
    };
    Head                      m_head;           // +0x000
    U32                       m_maxInstances;   // +0x408
    Unk_AllocatorPool_14f47b0 m_pool;           // +0x410 'FgInstanceData'
    void*                     m_4e0 = NULL;     // +0x4e0
};

// ---- fg-draw-mgr.cpp (TU 1254) ----
// Instance bitmaps (8192 bits = 0x80 words, bit i = instance i):
//   m_head.m_table (+0x000)  in use since an earlier FrameBegin [V 0xac1140]
//   m_allocated   (+0x580)  allocated since the last FrameBegin, merged into m_table then
//   m_freed[4]    (+0x980)  freed in frame N (index N & 3); released three frames later
// AllocateInstance takes the lowest index clear in all six.

struct Unk_FgPrepareCtx                 // argument block of PrepareInstanceForRendering's callers
{
    Unk_FgInstance* m_pInstances;       // +0x00 [V]
    uint32_t        m_arg;              // +0x08 [V] third argument (0 / 1 by the caller)
    bool            m_paused;           // +0x0c [V] frame timing +0x60 <= 0
    bool            m_force;            // +0x0d [V] Unk_FgDrawMgr::m_1980 (or a camera flag)
    uint8_t         pad_0e[2];
};

struct Unk_FgPrepareJobParams           // PrepareFgJob argument (one of six per batch)
{
    Unk_AnimData**   m_ppAnims;         // +0x00 [V]
    Unk_FgPrepareCtx m_ctx;             // +0x08 [V]
    uint32_t         m_start;           // +0x18 [V]
    uint32_t         m_end;             // +0x1c [V]
};

typedef void (*Unk_FgInstanceFn)(Unk_FgInstance* pInst, void* pData);

class Unk_FgDrawMgr : public Unk_Foreground
{
public:
    Unk_FgDrawMgr();                                                       // 0xac08e0
    ~Unk_FgDrawMgr();                                                      // 0xac08d0
    void            Init(U32 maxInstances);                                // 0xac0920
    Unk_FgInstance* AllocateInstance(Unk_AnimData* pAnimData);             // 0xac0940 [N]
    void            FreeInstance(Unk_FgInstance* pInst, Unk_AnimData* pAnimData,
                                 bool keepAttached);                       // 0xac0cb0 [N]
    void            DetachInstanceFromAnimData(Unk_FgInstance* pInst,
                                               Unk_AnimData* pAnimData);   // 0xac0e80 [N]
    void            AttachInstanceToAnimData(Unk_FgInstance* pInst,
                                             Unk_AnimData* pAnimData);     // 0xac0f30 [N]
    bool            sub_0ac1010(const Unk_FgInstance* pInst, Unk_AnimData* pAnimData);
    bool            sub_0ac1060(const void* p, Unk_AnimData* pAnimData, Unk_FgInstance** ppOut);
    void            FrameBegin();                                          // 0xac10e0 [N]
    void            sub_0ac1360();                                         // merge m_allocated
    void            ForAllInstances(const uint64_t* pBits, Unk_FgInstanceFn funcPtr,
                                    void* pData);                          // 0xac13b0 [N]
    void            sub_0ac1570(int32_t bucket);
    void            sub_0ac1580(int32_t bucket, uint32_t arg);
    void            sub_0ac1f10(int32_t bucket);
    void            sub_0ac2450(Unk_AnimData* pAnim);
    void            ForAllUsedInstances(Unk_FgInstanceFn funcPtr, void* pData);   // 0xac34b0 [N]
    void            sub_0ac3710(uint32_t arg);

    uint64_t       pad_4e8;
    Unk_SpinLock   m_lock;               // +0x4f0 [V] (constructor clears +0x500)
    uint8_t        pad_510[0x70];
    uint64_t       m_allocated[0x80];    // +0x580 [V]
    uint64_t       m_freed[4][0x80];     // +0x980 [V]
    bool           m_1980;               // +0x1980 [V] forces the prepare pass; cleared by sub_0ac3710
};

extern Unk_FgDrawMgr g_17a8d00;
extern bool          g_1525ff0;          // .data byte: run sub_0ac1580's pass as jobs [V 0xac15c7]

void PrepareFgJob(uint64_t arg);                                           // 0xac1f20 [N]
void PrepareInstanceForRendering(Unk_AnimData* pAnim, Unk_FgInstance* pInstances, uint32_t arg,
                                 bool paused, bool force);                 // 0xac2490 [N] (not reconstructed)
void sub_0ac1fa0(void* pAnimMgr, int32_t bucket, Unk_AnimData** ppOut);   // list a bucket's anim data
void sub_0ac2410(Unk_AnimData* pAnim, void* pCtx);                          // sub_09ffcc0 callback
void sub_0ac30e0(void);
void sub_0ac3490(Unk_AnimData* pAnim, void* pData);                        // sub_09ffcc0 callback
void sub_0ac3b80(Unk_AnimData* pAnim, void* pCtx);                          // sub_09ffcc0 callback (not reconstructed)

#endif // UNK_FOREGROUND_H
