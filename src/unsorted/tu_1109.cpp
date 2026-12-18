// TU 1109 (0x9f3f70..0x9f485f, 16 functions; all 16 here).  Reconstruction by render-103.
//
// Path UNRESOLVED: no source-path string besides the per-TU helper pair.  The TU sits between
// ndlib/anim/retarget-util.cpp (TU 1108) and ndlib/anim/anim-node-library.cpp (TU 1110) and has the shape
// of ndlib/anim/mesh-table.cpp (TU 1082): a table filled at package login plus a list of listeners.
//
// The table of mesh ambient occluders: 512 records (g_1725830, count g_172a830), one per
// Unk_MeshAoInfo logged in by the level code (LoginResItem 0x79c1a0, item kind 0x37 at logout).  A
// record owns one volume texture and view per volume occluder, named 'ShadowOccluderVolume' [N].
// Users: draw-control.cpp (attach to a mesh) and level.cpp (references left at package logout).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // Unk_AllocContext, sub_0c84a70
#include "unk/corelib-memory.h"   // operator new[](size, align), operator delete
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/render.h"           // Unk_MeshAoInfo, Unk_MeshAoRecord, ndgi resource calls

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

// @func 0x009f3f70 sym=_ZL11sub_09f3f70PcmPKcz
// @func 0x009f4030 sym=_ZL11sub_09f4030PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f3f70, sub_09f4030)

// Texture and view of one volume occluder.
struct T1109_Volume
{
    void* m_pTexture;   // +0x00
    void* m_pView;      // +0x08
    T1109_Volume() : m_pTexture(NULL), m_pView(NULL) {}
};
// File-local view of Unk_MeshAoRecord with the members that its declaration in unk/render.h pads.
struct T1109_Record
{
    Unk_MeshAoInfo* m_pInfo;          // +0x00
    T1109_Volume*   m_pVolumes;       // +0x08 m_pInfo->m_numVolume entries, owned
    const char*     m_pPackageName;   // +0x10 [N: printed as the "actor" of the login message]
    uint32_t        m_packageId;      // +0x18 StringToStringId(m_pPackageName, true)
    uint32_t        m_meshId;         // +0x1c the info's +0x00, or m_packageId when that is 0
    int32_t         m_refCount;       // +0x20
    uint32_t        pad_24;
};
static_assert(sizeof(T1109_Record) == sizeof(Unk_MeshAoRecord) && sizeof(T1109_Record) == 0x28, "record");
// Volume occluder of an info (entry of Unk_MeshAoInfo::m_20).
struct T1109_VolumeDef
{
    uint8_t  pad_00[0x10];
    void*    m_pData;    // +0x10 texels
    uint16_t m_width;    // +0x18
    uint8_t  pad_1a[2];
    uint32_t m_height;   // +0x1c low 16 bits used
    uint32_t m_depth;    // +0x20 low 16 bits used
    uint8_t  pad_24[0xc];
};
static_assert(sizeof(T1109_VolumeDef) == 0x30, "volume");

Unk_MeshAoRecord g_1725830[512];
int32_t          g_172a830;
static Unk_MeshAoTableListener g_172a838;

static inline T1109_Record* Record(int64_t i) { return (T1109_Record*)&g_1725830[i]; }

// Last record with this mesh id.
static inline T1109_Record* FindByMeshId(uint32_t meshId)
{
    for (int32_t i = g_172a830 - 1; i >= 0; i--) {
        if (Record(i)->m_meshId == meshId)
            return Record(i);
    }
    return NULL;
}

// Last record of this info.
static inline T1109_Record* FindByInfo(const Unk_MeshAoInfo* pInfo)
{
    for (int32_t i = g_172a830 - 1; i >= 0; i--) {
        if (Record(i)->m_pInfo == pInfo)
            return Record(i);
    }
    return NULL;
}

// @func 0x009f4150
void sub_09f4150()
{
    g_172a838.m_pNext = &g_172a838;
    g_172a838.m_pPrev = &g_172a838;
}

// @func 0x009f4170
// Inserts the listener after the head.
void sub_09f4170(Unk_MeshAoTableListener* pListener)
{
    pListener->m_pNext = pListener;   // overwritten at once; as compiled
    pListener->m_pNext = g_172a838.m_pNext;
    pListener->m_pPrev = &g_172a838;
    pListener->m_pNext->m_pPrev = pListener;
    pListener->m_pPrev->m_pNext = pListener;
}

// @func 0x009f41a0
void sub_09f41a0(Unk_MeshAoTableListener* pListener)
{
    Unk_MeshAoTableListener* pNext = pListener->m_pNext;
    pNext->m_pPrev = pListener->m_pPrev;
    pListener->m_pPrev->m_pNext = pNext;
    pListener->m_pNext = NULL;
    pListener->m_pPrev = NULL;
}

// @func 0x009f41c0
Unk_MeshAoRecord* sub_09f41c0(uint32_t meshId)
{
    return (Unk_MeshAoRecord*)FindByMeshId(meshId);
}

// @func 0x009f4220
Unk_MeshAoRecord* sub_09f4220(const Unk_MeshAoInfo* pInfo)
{
    return (Unk_MeshAoRecord*)FindByInfo(pInfo);
}

// @func 0x009f4270
Unk_MeshAoInfo* sub_09f4270(uint32_t meshId)
{
    T1109_Record* pRecord = FindByMeshId(meshId);
    return pRecord ? pRecord->m_pInfo : NULL;
}

// @func 0x009f42d0
void sub_09f42d0(const Unk_MeshAoInfo* pInfo)
{
    T1109_Record* pRecord = FindByInfo(pInfo);
    if (pRecord)
        pRecord->m_refCount++;
}

// @func 0x009f4330
void sub_09f4330(Unk_MeshAoInfo* pInfo)
{
    T1109_Record* pRecord = FindByInfo(pInfo);
    if (pRecord)
        pRecord->m_refCount--;
}

// @func 0x009f4390
// Sum of the reference counts of the package's records.
int32_t sub_09f4390(uint32_t packageId)
{
    int32_t total = 0;
    for (int32_t i = g_172a830 - 1; i >= 0; i--) {
        if (Record(i)->m_packageId == packageId)
            total += Record(i)->m_refCount;
    }
    return total;
}

// @func 0x009f43f0
// Login: adds a record for pInfo, creates a volume texture and view for each volume occluder and tells
// the listeners.  Refused with a message when a record with the same mesh id exists.  The record count is
// not checked against the table size (as compiled).
void sub_09f43f0(Unk_GfxDevice* pDevice, Unk_MeshAoInfo* pInfo, const char* pPackageName)
{
    const uint32_t packageId = StringToStringId(pPackageName, true);
    const uint32_t infoId = *(const uint32_t*)pInfo->pad_00;
    const uint32_t meshId = infoId != 0 ? infoId : packageId;

    const T1109_Record* pOther = FindByMeshId(meshId);
    if (pOther) {
        MsgSetThreadChannel(6);
        sub_0c84a70("Ambient occluders logged in from multiple actors (%s and %s)\n", pOther->m_pPackageName,
                    pPackageName);
        return;
    }

    T1109_Record* pRecord = Record(g_172a830);
    T1109_Volume* pVolumes = new ((uint32_t)0x10) T1109_Volume[pInfo->m_numVolume];
    pRecord->m_pInfo = pInfo;
    pRecord->m_pVolumes = pVolumes;
    pRecord->m_pPackageName = pPackageName;
    pRecord->m_packageId = packageId;
    pRecord->m_meshId = meshId;
    pRecord->m_refCount = 0;

    for (uint32_t i = 0; i < pInfo->m_numVolume; i++) {
        const T1109_VolumeDef& def = ((const T1109_VolumeDef*)pInfo->m_20)[i];
        // Width, height, depth (16 bits each), one mip; ndgi format 0x1c, usage 0x10, bit 35 (as in
        // tu_1304.cpp).
        const uint64_t desc[2] = { (uint64_t)def.m_width | (uint64_t)(def.m_height & 0xffff) << 16 |
                                       (uint64_t)(def.m_depth & 0xffff) << 32 | (uint64_t)1 << 48,
                                   0x000000080001001cull };
        struct { const void* m_pData; uint32_t m_pitch; uint32_t m_slicePitch; } init = { def.m_pData, 0, 0 };
        const Unk_AllocContext ctx = { 0xe };
        sub_0b402d0(&pVolumes[i].m_pTexture, pDevice, &ctx, desc, &init);
        sub_0b410f0(&pVolumes[i].m_pView, pDevice, pVolumes[i].m_pTexture, 0x1c, 0);
        sub_0b2ddd0(&pVolumes[i].m_pView, "ShadowOccluderVolume");
    }

    g_172a830++;
    for (Unk_MeshAoTableListener* p = g_172a838.m_pNext; p != &g_172a838; p = p->m_pNext)
        p->OnLogin((Unk_MeshAoRecord*)pRecord);
}

// @func 0x009f46a0
// Logout: releases the volume textures of every record of the info, moves the last record into its place
// and tells the listeners with a copy of the removed record (whose m_pVolumes is already freed).  The
// second argument is loaded by both callers and never read [V abi].
void sub_09f46a0(void* pInfoArg, void* pPackageName)
{
    Unk_MeshAoInfo* pInfo = (Unk_MeshAoInfo*)pInfoArg;
    for (int32_t i = 0; i < g_172a830; i++) {
        T1109_Record* pRecord = Record(i);
        if (pRecord->m_pInfo != pInfo)
            continue;
        const T1109_Record removed = *pRecord;
        for (uint32_t j = 0; j < pInfo->m_numVolume; j++) {
            sub_0b40420(&pRecord->m_pVolumes[j].m_pTexture);
            sub_0b41620(&pRecord->m_pVolumes[j].m_pView);
        }
        if (pRecord->m_pVolumes)
            sub_0c81050(pRecord->m_pVolumes);
        pRecord->m_pInfo = NULL;

        g_172a830--;
        const T1109_Record* pLast = Record(g_172a830);
        pRecord->m_pPackageName = pLast->m_pPackageName;
        pRecord->m_pInfo = pLast->m_pInfo;
        pRecord->m_pVolumes = pLast->m_pVolumes;
        pRecord->m_packageId = pLast->m_packageId;
        pRecord->m_meshId = pLast->m_meshId;
        pRecord->m_refCount = pLast->m_refCount;

        for (Unk_MeshAoTableListener* p = g_172a838.m_pNext; p != &g_172a838; p = p->m_pNext)
            p->OnLogout((const Unk_MeshAoRecord*)&removed);
        i--;
    }
}

// @func 0x009f4820
// Empty.  INFERRED: slot 0 of the listener class.  The image's vtable holds 0x27cae0 (TU 317) there, also
// an empty function: probably the same inline function, emitted twice and resolved to the first copy.
void Unk_MeshAoTableListener::OnLogin(Unk_MeshAoRecord* pRecord)
{
}

// @func 0x009f4830
// Empty; slot 1 of vtable 0x14eb3a8.
void Unk_MeshAoTableListener::OnLogout(const Unk_MeshAoRecord* pRecord)
{
}

// @func 0x009f4840
// Static initialiser (.ctors slot 0x1555298): constructs g_172a838.  Written out because the modern
// compiler folds the constructor of the global above into constant initialisation; nothing calls it here.
void sub_09f4840()
{
    new ((void*)&g_172a838) Unk_MeshAoTableListener;
}
