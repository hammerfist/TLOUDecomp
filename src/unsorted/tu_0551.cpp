// TU 551. Cover query construction [I]. No source path recovered.
// [V] Capacity 128, control fields at +0x1800..0x18ca. Reconstruction by player10.
#include "unk/process.h"
#include "unk/game-cover.h"
#include "unk/ndphys.h"
#include "unk/msg.h"

struct Unk_CoverQuery551 {
    Unk_CoverRef refs[128];
    U32 count;
    U8 pad1804[12];
    Unk_Vec4 center, vectorB, vectorA, vectorC;
    float field1850, radius;
    U32 options, pad185c;
    Unk_CoverEdge edge;
    U64 field18c0;
    bool enabled, field18c9, field18ca;
};
static_assert(offsetof(Unk_CoverQuery551, edge) == 0x1860, "cover layout");

inline void* operator new(size_t, void* p) { return p; }

// @func 0x005632d0
void sub_05632d0(Unk_CoverQuery551* out, void* context, const Unk_Vec4& a, const Unk_Vec4& center,
                 const Unk_Vec4& c, const Unk_Vec4& b, float radius, float value, U32 options,
                 bool enabled, const Unk_Vec4* overrideCenter, bool flagged)
{
    new (out) Unk_CoverQuery551;
    out->center = center;
    out->vectorB = b;
    out->vectorA = a;
    out->vectorC = c;
    out->field1850 = value;
    out->radius = radius;
    out->options = options;
    out->field18c0 = 0;
    out->enabled = enabled;
    out->field18c9 = out->field18ca = false;
    ScopedTempAllocator allocator("", 0, "");
    Unk_Vec4 pos = overrideCenter ? *overrideCenter : center;
    Unk_CoverList<Unk_CoverRef> found;
    found.Alloc(128);
    I32 count = sub_0924e50(&pos, &found.m_size, context, radius + .5f);
    out->count = 0;
    for (I32 i = 0; i < count; ++i) {
        const auto& ref = found.m_pData[i];
        auto& bits = *(U16*)((U8*)ref.m_pCover + 0x24);
        if (bits & 0x40) bits = (bits & ~0x43) | 2;
        // [V] Both loops test the modified flags (0x563448, 0x5634b8).
        // The flagged path consequently skips the converted records.
        if (bool(bits & 0x40) == flagged)
            out->refs[out->count++] = ref;
    }
}
