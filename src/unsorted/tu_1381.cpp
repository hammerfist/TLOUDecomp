// Reconstruction of TU 1381 (0xbe83d0..0xbe8955, 20 functions): the string-id runtime.
// No source-path string; the TU sits between ndlib/text/parser.cpp (TU 1380) and
// ndlib/text/languagemanager.cpp (TU 1382), so it is an ndlib TU of unknown name.
//
// Evidence that this is the string-id runtime (docs/structures/type-system.md section 3):
//   * 0xbe85e0 (lead name StringToStringId, inferred; 637 callers, almost all passing
//     literal names) hashes a C string through the hook g_153bb28;
//   * g_153bb28's static value is 0xbe8620, which forwards to the StringId32 CRC
//     (sub_0c687b0, corelib TU 1478);
//   * the hook is switched by GameSystemInitInternal (0xbe8640) and GameCloseInternal
//     (0xbe8650).
// The hashing core itself is corelib (TU 1478); there is no string-id-to-name table in
// this TU: the three identity functions and the three `return 0` functions look like
// the release-build remains of debug lookups (UNRESOLVED).
//
// All names keep sub_ placeholders except StringToStringId (lead, inferred).

#include <stdint.h>
#include <stddef.h>

#include "unk/hash.h"
#include "unk/nd-tu-statics.h"

// Hash hook: uint32 hash(seed, string, flag).  The flag is passed zero-extended by
// every caller but neither implementation reads it (sub_0c687b0 reads only edi/rsi).
// UNRESOLVED: the meaning of the flag; callers of StringToStringId pass 0 or 1.
typedef uint32_t (*Unk_StringIdHashFn)(uint32_t seed, const char *str, bool flag);

uint32_t sub_0be8620(uint32_t seed, const char *str, bool flag);

// 0x153bb28 (.data), statically initialised to sub_0be8620.  Internal: every reference
// in the image comes from this TU, and the accesses are direct rip-relative.
static Unk_StringIdHashFn g_153bb28 = sub_0be8620;

// 0x1a89610 / 0x1a89620 (.bss).  g_1a89610 is written with seq_cst exchanges (an
// atomic pointer); both are cleared by the static initialiser.  Role UNRESOLVED.
static void    *g_1a89610;
static uint64_t g_1a89620;

// @func 0x00be83d0 sym=_ZL11sub_0be83d0PcmPKcz

// @func 0x00be8490 sym=_ZL11sub_0be8490PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0be83d0, sub_0be8490)

// @func 0x00be85b0
// Clears the atomic pointer g_1a89610 (only caller 0x8399f0 ignores rax).
void sub_0be85b0(void)
{
    __atomic_store_n(&g_1a89610, (void *)NULL, __ATOMIC_SEQ_CST);
}

// @func 0x00be85c0
// UNRESOLVED: return type (32-bit zero; no caller).
int sub_0be85c0(void)
{
    return 0;
}

// @func 0x00be85d0
// UNRESOLVED: return type and parameters (only caller 0x4f8ca0 ignores the result).
int sub_0be85d0(void)
{
    return 0;
}

// @func 0x00be85e0
// Name: lead, inferred.  0 for a null or empty string, otherwise the hook with seed 0.
uint32_t StringToStringId(const char *str, bool flag)
{
    if (str == NULL || *str == 0)
        return 0;
    return g_153bb28(0, str, flag);
}

// @func 0x00be8610
// Continues a hash: hook(seed, str, flag).  97 callers.
uint32_t sub_0be8610(uint32_t seed, const char *str, bool flag)
{
    return g_153bb28(seed, str, flag);
}

// @func 0x00be8620
// Default hook (static value of g_153bb28; reinstalled by GameCloseInternal).
uint32_t sub_0be8620(uint32_t seed, const char *str, bool flag)
{
    (void)flag;
    return sub_0c687b0(seed, str);
}

// @func 0x00be8630
// UNRESOLVED: return type (32-bit zero; no caller).
int sub_0be8630(void)
{
    return 0;
}

uint32_t sub_0be8660(uint32_t seed, const char *str, bool flag);

// @func 0x00be8640
// Installs sub_0be8660 as the hook (called by GameSystemInitInternal).
void sub_0be8640(void)
{
    g_153bb28 = sub_0be8660;
}

// @func 0x00be8650
// Reinstalls the default hook (called by GameCloseInternal).
void sub_0be8650(void)
{
    g_153bb28 = sub_0be8620;
}

// @func 0x00be8660
// Hook variant that returns the seed for a null string before hashing.
// INFERRED: behaviourally identical to sub_0be8620 (sub_0c687b0 also returns the seed
// for NULL); why both exist is UNRESOLVED.
uint32_t sub_0be8660(uint32_t seed, const char *str, bool flag)
{
    (void)flag;
    if (str == NULL)
        return seed;
    return sub_0c687b0(seed, str);
}

// Zero-terminated arrays of 32-bit string ids (callers 0xc4370, 0x9faf50, 0x7e80d0).

// @func 0x00be8670
// True when `id` occurs in the zero-terminated list (false for a null list).
bool sub_0be8670(uint32_t id, const uint32_t *list)
{
    if (list == NULL)
        return false;
    for (; *list != 0; ++list) {
        if (*list == id)
            return true;
    }
    return false;
}

// @func 0x00be86a0
// Appends `id` unless it is 0 or already present.  Fails when the list (with the new
// entry, not counting the terminator) would reach `capacity` entries.
bool sub_0be86a0(uint32_t id, uint32_t *list, uint32_t capacity)
{
    if (id == 0)
        return false;
    uint32_t *p = list;
    for (; *p != 0; ++p) {
        if (*p == id)
            return true;
    }
    if ((uint32_t)(p - list) + 1 >= capacity)
        return false;
    p[0] = id;
    p[1] = 0;
    return true;
}

// @func 0x00be8700
// Removes `id` by moving the last entry into its place (order not kept).
bool sub_0be8700(uint32_t id, uint32_t *list)
{
    if (id == 0)
        return false;
    uint32_t *p = list;
    for (; *p != 0; ++p) {
        if (*p == id) {
            uint32_t *last = p;
            while (last[1] != 0)
                ++last;
            *p = *last;
            *last = 0;
            return true;
        }
    }
    return false;
}

// @func 0x00be8750
// Hashes the decimal text of `value` (leading '-' for negatives) onto `seed`.
// 52 callers.  INT_MIN produces non-digit characters exactly as in the image (negation
// overflows and the signed remainder is negative).
uint32_t sub_0be8750(uint32_t seed, int value, bool flag)
{
    char digits[32];      // INFERRED size (frame slot rbp-0x40)
    char text[16];        // INFERRED size (frame slot rbp-0x50)
    char *out = text;
    if (value < 0) {
        value = -value;
        *out++ = '-';
    }
    uint32_t n = 0;
    do {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);
    do {
        *out++ = digits[--n];
    } while (n != 0);
    *out = 0;
    return g_153bb28(seed, text, flag);
}

// @func 0x00be8910
// Narrows the 64-bit menu data to a 32-bit value (12 callers): callers pass the whole
// 64-bit field [V 0x76a387] and use the 32-bit result.
uint32_t sub_0be8910(uint64_t v)
{
    return (uint32_t)v;
}

// @func 0x00be8920
// Identity (no callers).  UNRESOLVED: types.
uint32_t sub_0be8920(uint32_t v)
{
    return v;
}

// @func 0x00be8930
// Identity (6 callers; one uses the zero-extended result as a 64-bit value).
// UNRESOLVED: types.
uint32_t sub_0be8930(uint32_t v)
{
    return v;
}

// @func 0x00be8940
// Static initialiser of the TU (last function, .ctors slot 0x15555b0).
// INFERRED: compiler-generated from the definitions of g_1a89610 / g_1a89620.
void sub_0be8940(void)
{
    __atomic_store_n(&g_1a89610, (void *)NULL, __ATOMIC_SEQ_CST);
    g_1a89620 = 0;
}
