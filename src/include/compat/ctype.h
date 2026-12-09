#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// Dinkumware ctype table accessor imported from libc (NID-verified import name
// _Getptolower).  The table is indexed by the unsigned char value; entries are
// 16-bit (the game reads [table + c*2]).
const short *_Getptolower(void);
#ifdef __cplusplus
}
#endif
