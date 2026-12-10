// Reconstruction of shared/src/ndlib/render/util/exr-image.cpp (TU 1362, 0xbaf470..0xbb13d6,
// 12 functions; 9 reconstructed here) by render-1.  Path from the TU's unique __FILE__ string.
//
// An OpenEXR image writer (Unk_ExrImage, unk/render.h) used by the cutscene-capture screenshot
// path: attributes (name, EXR type name, data; capacity 64) and channels, all buffers allocated
// in the image's allocator context.
//
// Not reconstructed (claims released): InitializeExrImage 0xbaf7c0 (3846 bytes: builds the
// standard header attributes "channels", "compression", "dataWindow", ..., "NdiGameInfo",
// "NdiUser"), the channel adder 0xbb0800 (1830 bytes, converts the source to float rows) and
// the writer 0xbb0f80 (1110 bytes).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"           // Unk_AllocContext
#include "unk/corelib-memory.h"    // sub_0c7cfe0, sub_0c7e290, sub_0c811e0, sub_0c81070
#include "unk/render.h"

// @func 0x00baf470 sym=_ZL11sub_0baf470PcmPKcz
// @func 0x00baf530 sym=_ZL11sub_0baf530PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0baf470, sub_0baf530)

// @func 0x00baf650
void sub_0baf650(Unk_ExrImage* p, const Unk_AllocContext* context)
{
    p->m_context = context->field_00;
    p->field_08 = NULL;
    p->field_10 = 0;
    p->field_18 = NULL;
    p->field_20 = 0;
    p->field_28 = 0;
    p->field_30 = 0;
}

// Each free is preceded by a context push for the image's allocator context (the
// sub_0c7cfe0 / sub_0c7e290 pair emitted by the delete-in-context macro), whether or not the
// pointer is NULL.
static inline void FreeInContext(const Unk_ExrImage* p, void* ptr)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext context;
    context.field_00 = p->m_context;
    sub_0c7e290(&context);
    if (ptr)
        sub_0c81070(ptr);
}

// @func 0x00baf670
void sub_0baf670(Unk_ExrImage* p)
{
    for (uint64_t i = 0; i < p->field_20; i++) {
        Unk_ExrAttribute* attr = &p->field_18[i];
        if (attr->m_flags & 1)
            continue;
        FreeInContext(p, (void*)attr->m_data);
    }
    FreeInContext(p, p->field_18);
    for (uint64_t i = 0; i < p->field_10; i++)
        FreeInContext(p, p->field_08[i].field_18);
    FreeInContext(p, p->field_08);
}

// @func 0x00baf7b0
// qsort comparator over Unk_ExrAttribute (by name).
int sub_0baf7b0(const void* a, const void* b)
{
    return strcmp(((const Unk_ExrAttribute*)a)->m_name, ((const Unk_ExrAttribute*)b)->m_name);
}

// @func 0x00bb06d0
// Appends an attribute; copies the data into the image's context unless flags bit 0 is set.
// False when the attribute array is missing or full (64).
bool sub_0bb06d0(Unk_ExrImage* p, const char* name, const char* type, const void* data,
                 uint64_t size, uint32_t flags)
{
    Unk_ExrAttribute* attrs = p->field_18;
    if (!attrs)
        return false;
    uint64_t n = p->field_20;
    if (n >= 0x40)
        return false;
    p->field_20 = n + 1;
    Unk_ExrAttribute* attr = &attrs[n];
    attr->m_name = name;
    attr->m_type = type;
    attr->m_size = size;
    attr->m_flags = flags;
    if (flags & 1) {
        attr->m_data = data;
    } else {
        Unk_AllocContext context;
        context.field_00 = p->m_context;
        void* copy = sub_0c811e0(size, &context);
        attr->m_data = copy;
        memcpy(copy, data, size);
    }
    return true;
}

// @func 0x00bb0760
// A "string" attribute (no terminator).  The copy is made before the capacity test, so it
// leaks when the attribute cannot be added (original behaviour).
bool sub_0bb0760(Unk_ExrImage* p, const char* name, const char* value)
{
    size_t len = strlen(value);
    Unk_AllocContext context;
    context.field_00 = p->m_context;
    void* copy = sub_0c811e0(len, &context);
    memcpy(copy, value, len);
    Unk_ExrAttribute* attrs = p->field_18;
    if (!attrs)
        return false;
    uint64_t n = p->field_20;
    if (n >= 0x40)
        return false;
    p->field_20 = n + 1;
    Unk_ExrAttribute* attr = &attrs[n];
    attr->m_name = name;
    attr->m_type = "string";
    attr->m_size = len;
    attr->m_flags = 1;
    attr->m_data = copy;
    return true;
}

// @func 0x00bb0f30
// A channel covering the whole image: (0, 0)..(field_28, field_30).
bool sub_0bb0f30(Unk_ExrImage* p, const char* name, const void* data, int32_t type,
                 uint64_t xStride, uint64_t yStride)
{
    return sub_0bb0800(p, name, 0, 0, p->field_28, p->field_30, data, type, xStride, yStride);
}

// @func 0x00bb0f70
// Returns 0; no callers (signature UNRESOLVED).
int sub_0bb0f70(void)
{
    return 0;
}
