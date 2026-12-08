// TU 1514 (0xc80b50..0xc80b5d, 1 function).  Reconstructed by recon-mem.
//
// No source-path string is attributed to this TU.  It sits between
// memory-linearizer.cpp (1513) and memory-new-malloc-ps4.cpp (1515) and holds
// the allocator-context name lookup used by ValidateContext (memory-map.cpp);
// the table g_14f48b0 (.data.rel.ro, one string pointer per context id) is
// probably this TU's own data.  File name UNRESOLVED.
#include "unk/memory.h"
#include "unk/startup.h"   // Unk_AllocContext

extern const char* const g_14f48b0[];   // context id -> name (kept extern, not reproduced)

// @func 0x00c80b50
// Name of an allocator context: g_14f48b0[context.GetValue()].  No range check.
const char* sub_0c80b50(const Unk_AllocContext* context)
{
    return g_14f48b0[context->field_00];
}
