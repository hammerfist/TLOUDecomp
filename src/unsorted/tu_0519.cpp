// TU 519, 0x4fc2a0..0x4fcee3, 1 function. No path string.
// Between flashlight.cpp and t1-player-strafe-state.cpp. Player relocation
// inferred from the controller offsets and tail call to PlayerBase::vf_10.
#include "unk/player-relocate.h"

// @func 0x004fc2a0
void sub_04fc2a0(PlayerBase* player, I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto* p = reinterpret_cast<U8*>(player);
    auto adjust = [=](uintptr_t& addr) {
        if (addr && lo <= addr && addr < hi) addr += delta;
    };
    auto pointer = [=](U32 offset) -> uintptr_t& {return *(uintptr_t*)(p + offset);};
    auto relocate = [=](U32 offset, U32 slot) {
        auto& addr = pointer(offset);
        if (!addr) return;
        using Function = void(*)(void*, I64, uintptr_t, uintptr_t);
        auto* obj = reinterpret_cast<void*>(addr);
        (*reinterpret_cast<Function**>(obj))[slot/8](obj, delta, lo, hi);
        // Callback may have replaced its own pointer.
        adjust(addr);
    };
    for (U32 i=0x10d8; i<=0x1100; i+=8) relocate(i, 0x18);
    relocate(0x1110, 0x90);
    for (U32 i=0x1118; i<=0x1130; i+=8) adjust(pointer(i));
    for (U32 i=0x1138; i<=0x1168; i+=8) relocate(i, 0x18);
    relocate(0x1180, 0x18);
    relocate(0x1e28, 0);
    adjust(pointer(0x2770));
    const U32 controllers[] = {0x1078,0x1080,0x1088,0x1090,0x1108,0x1098,
                               0x10a0,0x10a8,0x10b0,0x10c8,0x1170,0x1178};
    for (auto off : controllers) relocate(off, 0x18);
    relocate(0x10d0, 0x88);
    relocate(0x10b8, 0x38);
    relocate(0x10c0, 0x40);
    relocate(0x1188, 0x18);
    for (U32 i=0x1198; i<=0x11b0; i+=8) relocate(i, 0x18);
    relocate(0x1190, 0x18);
    for (U32 i=0x11b8; i<=0x11e0; i+=8) relocate(i, 0x18);
    sub_04728b0(p+0x2528, delta, lo, hi);
    adjust(pointer(0x2778));
    relocate(0x1868, 8);
    if (pointer(0x1e08)) adjust(*reinterpret_cast<uintptr_t*>(pointer(0x1e08)));
    adjust(pointer(0x1e08));
    relocate(0x2788, 0x18);
    relocate(0x27c0, 8);
    reinterpret_cast<Unk_ScriptedMoveSlot*>(p+0x28d0)->sub_0520430(delta, lo, hi);
    if (auto* heap = reinterpret_cast<Unk_SnapshotNodeHeap*>(pointer(0x2e30))) {
        heap->Relocate(delta, lo, hi);
        adjust(pointer(0x2e30));
    }
    player->PlayerBase::vf_10(delta, lo, hi);
}
