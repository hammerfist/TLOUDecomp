#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// Dinkumware ctype table accessor imported from libc (NID-verified import name
// _Getptolower).  The table is indexed by the unsigned char value; entries are
// 16-bit (the game reads [table + c*2]).
const short *_Getptolower(void);
// Classification table (import _Getpctype); bit 0x02 marks upper case (tu_1040.cpp
// 0x9a6a58: that bit selects c - 0x37).
const short *_Getpctype(void);
#ifdef __cplusplus
}
#endif
