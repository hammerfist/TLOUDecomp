// Reconstruction of TU 1526 (0xc869a0..0xc86a6d, 5 functions).
// No source-path string is attributed to this TU. File name UNRESOLVED.
//
// Content: an override of the user / online name. GameConfig's command-line
// handler for "npid <name>" calls sub_0c869b0(name, -1); sub_0c86a30 returns
// that name, or falls back to the 'realuser' name (g_1b76710, filled by
// SystemConfig). The roles are INFERRED from these call sites only.

#include <string.h>

#include "unk/startup.h"

static char     g_1b76730[0x40];          // override name (size INFERRED: next object 0x1b76770)
static int32_t  g_153d950 = -1;           // override slot; -1 = no override (initial value in .data)
static const char *g_1b76770;             // cached fallback pointer (to g_1b76710)

// @func 0x00c869a0
// Returns 0. No callers. Original name and signature UNRESOLVED.
int sub_0c869a0(void)
{
    return 0;
}

// @func 0x00c869b0
// Stores the override name (copies strlen + 1 bytes, the length computed as
// int) and marks slot max(index, 0) as overridden. No length check.
void sub_0c869b0(const char *name, int index)
{
    int len = (int)strlen(name);
    memcpy(g_1b76730, name, (size_t)(int64_t)(len + 1));
    g_153d950 = index < 0 ? 0 : index;
}

// @func 0x00c86a00
// Override slot for index 0 (max(g_153d950, 0)); 0 for any other index.
// No callers. Original name UNRESOLVED.
int sub_0c86a00(int index)
{
    int slot = g_153d950 < 0 ? 0 : g_153d950;
    return index != 0 ? 0 : slot;
}

// @func 0x00c86a20
// Returns the empty string. No callers. Original name UNRESOLVED.
const char *sub_0c86a20(void)
{
    return "";
}

// @func 0x00c86a30
// Name for user index 'index': the override when index == 0 and one is set,
// otherwise the 'realuser' name. The fallback pointer is cached only once the
// realuser name is non-empty; until then &g_1b76710 (empty) is returned.
const char *sub_0c86a30(int index)
{
    if (index == 0 && g_153d950 >= 0)
        return g_1b76730;
    if (!g_1b76770) {
        if (g_1b76710[0])
            g_1b76770 = g_1b76710;
        return g_1b76710;
    }
    return g_1b76770;
}
