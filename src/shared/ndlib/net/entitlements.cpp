// entitlements.cpp
//
// TU 1046 (0x9ab550..0x9abd62, 7 functions).  Reconstruction by o55-ndnet-1.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/entitlements.cpp
//
// Additional content: sub_09ab730 asks libSceAppContent for the entitlement list,
// remembers every label with status 0 or 4, queues downloads for status 1, and mounts
// status-4 content, then mounts the archives "<mountPoint>/dlc-map<N>.psarc" (N = 1..8)
// of each mounted content into the engine file system (MountDLCArchives).
// Class name UNRESOLVED (Unk_Entitlements in unk/sce-net.h).
//
// The service label passed to every sceAppContent call is the 32-bit field +0x0c of the
// product configuration returned by Unk_NdGameInfo::sub_09b0ec0 (nd-game-info.cpp,
// TU 1057) for the object at g_1524a70.field_00; bit 3 of byte +0x1cc disables the
// archive mounting.  Neither field is declared in Unk_ProductConfig yet, so they are
// read through byte offsets here.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/startup.h"    // g_1524a70, Unk_ProductConfig, PushAllocator, PopAllocator
#include "unk/ndlib-io.h"   // g_1743038 (Unk_FileSystem), Unk_ArchiveMount
#include "unk/sce-net.h"    // Unk_Entitlements, sceAppContent*

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int32_t  I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/entitlements.cpp";

// UNRESOLVED: Unk_NdGameInfo is defined file-locally in nd-game-info.cpp (TU 1057);
// only the accessor called here is redeclared (same class and member name, so the
// call binds to 0x9b0ec0).  INFERRED: g_1524a70.field_00 points at that object.
class Unk_NdGameInfo {
public:
    Unk_ProductConfig* sub_09b0ec0();
};

enum {
    kMaxDLCArchives = 8,
    kAddcontNotInstalled = 0,   // INFERRED meaning
    kAddcontDownloadable = 1,   // INFERRED meaning: sceAppContentAddcontEnqueueDownload
    kAddcontInstalled = 4,      // INFERRED meaning: sceAppContentAddcontMount
};

Unk_ArchiveMount g_16f7ba0[kMaxDLCArchives];   // 0x16f7ba0: one mount record per archive
I32              g_NumDLCArchives;             // 0x16f7c60 [N] assert text
bool             g_16f7c64;                    // 0x16f7c64: skip installed content (never written by code)

static inline Unk_NdGameInfo* Unk_GetGameInfo()
{
    return (Unk_NdGameInfo*)g_1524a70.field_00;
}

static inline U32 Unk_GetServiceLabel()
{
    return *(const U32*)((const U8*)Unk_GetGameInfo()->sub_09b0ec0() + 0x0c);
}

// @func 0x009ab550 sym=_ZL11sub_09ab550PcmPKcz
// @func 0x009ab610 sym=_ZL11sub_09ab610PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ab550, sub_09ab610)

// @func 0x009ab730
void Unk_Entitlements::sub_09ab730()
{
    m_numLabels = 0;
    field_2c88 = false;
    Unk_AllocContext ctx = {0x14};
    PushAllocator(&ctx, "", 0, "");
    const U32 serviceLabel = Unk_GetServiceLabel();
    U32 num;
    if (sceAppContentGetAddcontInfoList(serviceLabel, NULL, 0, &num) != 0) {
        num = 0;
    } else if (num != 0) {
        Unk_AddcontInfo* infos = new Unk_AddcontInfo[num];
        if (sceAppContentGetAddcontInfoList(serviceLabel, infos, num, &num) != 0) {
            num = 0;
        } else {
            for (U32 i = 0; i < num; i++) {
                Unk_AddcontInfo& info = infos[i];
                switch (info.status) {
                case kAddcontNotInstalled:
                    m_labels[m_numLabels++] = info.label;
                    break;
                case kAddcontDownloadable:
                    sceAppContentAddcontEnqueueDownload(serviceLabel, &info.label);
                    break;
                case kAddcontInstalled:
                    if (!g_16f7c64) {
                        m_labels[m_numLabels++] = info.label;
                        Unk_DlcMount* pMount = sub_09ab9d0(&info.label);
                        if (!pMount)
                            pMount = sub_09aba30(&info.label);
                        if (pMount)
                            MountDLCArchives(pMount->mountPoint);
                    }
                    break;
                }
            }
        }
        delete[] infos;
    }
    PopAllocator();
}

// @func 0x009ab9d0
Unk_DlcMount* Unk_Entitlements::sub_09ab9d0(const Unk_AddcontLabel* label)
{
    for (I32 i = 0; i < m_numMounted; i++) {
        if (strcmp(label->data, m_mounted[i].label.data) == 0)
            return &m_mounted[i];
    }
    return NULL;
}

// @func 0x009aba30
// Mount the content of `label` into the next entry; NULL when the mount fails.
Unk_DlcMount* Unk_Entitlements::sub_09aba30(const Unk_AddcontLabel* label)
{
    const U32 serviceLabel = Unk_GetServiceLabel();
    m_mounted[m_numMounted].label = *label;
    if (sceAppContentAddcontMount(serviceLabel, label, m_mounted[m_numMounted].mountPoint) != 0)
        return NULL;
    // UNRESOLVED: the original zero-extends the count for this index (sign-extends it
    // for the copy above); this source sign-extends both.
    Unk_DlcMount* pMount = &m_mounted[m_numMounted++];
    MountDLCArchives(pMount->mountPoint);
    return pMount;
}

// @func 0x009abad0
// Mount every "<mountPoint>/dlc-map<N>.psarc" (N = 1..8) not mounted yet.
void Unk_Entitlements::MountDLCArchives(const char* mountPoint)
{
    if (*((const U8*)Unk_GetGameInfo()->sub_09b0ec0() + 0x1cc) & 8)
        return;
    for (U32 i = 0; i < kMaxDLCArchives; ) {
        const U32 bit = 1u << i;
        if (m_archiveMask & bit) {
            i++;
            continue;
        }
        i++;
        char archivePath[0x100] = {};
        snprintf(archivePath, sizeof(archivePath), "%s/dlc-map%d.psarc", mountPoint, i);
        archivePath[sizeof(archivePath) - 1] = '\0';
        char mountPath[0x100] = {};
        snprintf(mountPath, sizeof(mountPath) - 1, "%s", (const char*)g_1524a70.field_00 + 0x1998);
        if (g_1743038.sub_0a486f0(archivePath, mountPath, &g_16f7ba0[g_NumDLCArchives], false) > 0)
            continue;
        g_NumDLCArchives++;
        RECON_ASSERT(g_NumDLCArchives < kMaxDLCArchives, "g_NumDLCArchives < kMaxDLCArchives",
                     s_file, "MountDLCArchives", 0xb6);
        m_archiveMask |= bit;
    }
}

// @func 0x009abcd0
// True when `name` without its last 5 characters is a known label.
bool Unk_Entitlements::sub_09abcd0(const char* name) const
{
    char label[0x20];   // INFERRED size (frame layout)
    const I32 len = (I32)strlen(name) - 5;
    strncpy(label, name, len);
    label[len] = '\0';
    for (I32 i = 0; i < m_numLabels; i++) {
        if (strcmp(label, m_labels[i].data) == 0)
            return true;
    }
    return false;
}
