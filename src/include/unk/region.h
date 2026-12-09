// Region declarations for callers of shared/src/gamelib/region/region.cpp (TU 834, not
// reconstructed).  NOT an original header.
//
// Owner: o55-gai-1 (first author, for gameplay/ai/zone.cpp TU 870).  Others may append; do not
// reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_REGION_H
#define UNK_REGION_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"

struct Unk_Region;   // region object; +0x11c id compared by the handle [V]

// Region handle (0x20 bytes) [V size: embedded at +0 of the AI zone, whose next member is at
// +0x20].  'm_regionHandle' [N assert text in zone.cpp].  Offsets [V] from 0x808290 / 0x8082d0 /
// 0x808340; roles [I].
struct Unk_RegionHandle
{
    int32_t     m_nameId;    // +0x00 [V] region name id; 0 = none [I]
    uint8_t     pad_04[4];
    void*       m_pLookup;   // +0x08 [V] lookup result of the name [I]
    Unk_Region* m_pRegion;   // +0x10 [V] cached region
    int32_t     m_regionId;  // +0x18 [V] the region's +0x11c when cached
    uint8_t     pad_1c[4];

    Unk_Region* sub_0808340() const;   // region or NULL; the zone.cpp assert text calls it
                                       // 'm_regionHandle.GetTarget()' [N]
};

float    sub_0805620(Unk_Region* pRegion);   // region.cpp: a height of the region [I from the zone caller]
Unk_Vec4 sub_0807480(Unk_Region* pRegion);   // region.cpp: bounding sphere (w = radius) [I]

#endif // UNK_REGION_H
