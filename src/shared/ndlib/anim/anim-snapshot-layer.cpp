// shared/src/ndlib/anim/anim-snapshot-layer.cpp (TU 1431, 0xc1e380..0xc1e751, 10 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// AnimSnapshotLayer (vt_14f2c78, address point +0x10): an animation layer of type 8 that
// plays a captured snapshot (+0x40).  Twin of anim-pose-layer.cpp; declarations in
// unk/anim-layer.h.  0xc1e380 / 0xc1e440 are the TU's copies of the static snprintf /
// assert-message helpers.
//
// Names with image evidence: AnimSnapshotLayer, AnimLayer::Setup (assert message and
// function name 'Setup').
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_SNAPSHOT_LAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-snapshot-layer.cpp"

// @func 0x00c1e380 sym=_ZL11sub_0c1e380PcmPKcz
// @func 0x00c1e440 sym=_ZL11sub_0c1e440PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1e380, sub_0c1e440)

void sub_09d1510(uint32_t id);   // INFERRED: refresh the snapshot of an id (anim TU 1096 area)

static inline void Unk_Relocate(void*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)   // pointer compares (reproduces the branch order)
        p = q + delta;
}

// @func 0x00c1e560
// Constructor (layer type 8).
AnimSnapshotLayer::AnimSnapshotLayer(void* a, void* b)
    : AnimLayer(8, a, b)
{
    m_pSnapshot = NULL;
}

// @func 0x00c1e5a0
// Slot 0: base relocation, then the snapshot pointer.
void AnimSnapshotLayer::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    AnimLayer::Relocate(delta, lo, hi);
    Unk_Relocate((void*&)m_pSnapshot, delta, lo, hi);
}

// @func 0x00c1e5f0
// Slot 4: has a snapshot.  INFERRED role.
bool AnimSnapshotLayer::vf_20() const
{
    return m_pSnapshot != NULL;
}

// @func 0x00c1e600
// Slot 3: always false for a snapshot layer.
bool AnimSnapshotLayer::vf_18() const
{
    return false;
}

// @func 0x00c1e610 sym=_ZN17AnimSnapshotLayer5SetupEjj
// Slot 5.  Name: 'Setup' [string-evidence: assert function name and message].
void AnimSnapshotLayer::Setup(uint32_t a, uint32_t b)
{
    RECON_ASSERTF(false, "false", ANIM_SNAPSHOT_LAYER_FILE, "Setup", 0x31,
                  "This variant of AnimLayer::Setup() is not intended to be used on AnimSnapshotLayer");
    Setup(a, b, NULL);
}

// @func 0x00c1e6a0 sym=_ZN17AnimSnapshotLayer5SetupEjjPv
// Slot 9: base setup, then remember the snapshot.  INFERRED: overload of Setup.
void AnimSnapshotLayer::Setup(uint32_t a, uint32_t b, void* pData)
{
    AnimLayer::Setup(a, b, pData);
    m_pSnapshot = (Unk_AnimSnapshot*)pData;
}

// @func 0x00c1e6c0
// Empty.  UNRESOLVED: parameters.
void sub_0c1e6c0()
{
}

// Context passed to the command emitter (partial). [V]
struct Unk_AnimCmdContext
{
    uint8_t   pad_00[0x28];
    uint32_t* m_pInfo;     // +0x28 word [1] is the current snapshot id
};

// @func 0x00c1e6d0
// INFERRED: emit opcode 0xe (instance 0, snapshot words) when the snapshot belongs to the
// context's current id, refreshing it once first if it does not.
void sub_0c1e6d0(AnimSnapshotLayer* self, Unk_AnimCmdList* pList, const Unk_AnimCmdContext* pCtx)
{
    const uint32_t* pInfo = pCtx->m_pInfo;
    if (pInfo[1] != self->m_pSnapshot->m_id) {
        sub_09d1510(self->m_pSnapshot->m_id);
        if (pInfo[1] != self->m_pSnapshot->m_id)
            return;
    }
    // Fetch all three payloads before writing the command header. The
    // snapshot may overlap the command list's current output range.
    const Unk_AnimSnapshot* pSnap = self->m_pSnapshot;
    const uint64_t first = pSnap->m_08, second = pSnap->m_10, third = pSnap->m_00;
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0xe, 8);
    w[n + 1] = 0;
    __builtin_memcpy(w + (n + 2), &first, sizeof(first));
    __builtin_memcpy(w + (n + 4), &second, sizeof(second));
    __builtin_memcpy(w + (n + 6), &third, sizeof(third));
    pList->m_numWords = n + 8;
}
