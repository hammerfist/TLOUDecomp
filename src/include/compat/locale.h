#pragma once
/* Minimal project-written <locale.h>: only what reconstructed code uses.
 * struct lconv is left opaque: the PS4 libc member order is not verified.
 * TU 1172 reads a `char *` at offset 0x48 of the returned structure and uses its
 * first character as the decimal point (INFERRED: decimal_point). */
#ifdef __cplusplus
extern "C" {
#endif
struct lconv;
struct lconv *localeconv(void);
#ifdef __cplusplus
}
#endif
