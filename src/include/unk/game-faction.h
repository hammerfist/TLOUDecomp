// Shared provisional declarations for t1ps4/src/game/faction.cpp (TU 68).
// NOT an original header. Owner: codex-third; interface recovered from call-site dataflow.
#ifndef UNK_GAME_FACTION_H
#define UNK_GAME_FACTION_H

#include <stdint.h>

void sub_0063360(int32_t mode); // 0x63360; caller in dialog-manager.cpp passes 0.


// Appended by o55-gagt-3 (faction.cpp reconstructed).  The constant getters 0x62a30..0x62b40 and
// sub_0062b50 are declared in unk/game-object.h / unk/game-ai.h where their callers put them.
#include "unk/process.h"   // U8, I32, U32
uint8_t sub_0062a40();               // 1  (FactionIdThreat)
uint8_t sub_0062a60();               // 3  (FactionIdHunter)
uint8_t sub_0062a80();               // 10 (FactionIdEllie)
uint8_t sub_0062a90();               // 11 (FactionIdBuddy)
uint8_t sub_0062aa0();               // 5  (FactionIdCivilian)
uint8_t sub_0062ab0();               // 6  (FactionIdCannibal)
uint8_t sub_0062ac0();               // 7  (FactionIdFirefly)
uint8_t sub_0062ad0();               // 8  (FactionIdMarauder)
uint8_t sub_0062ae0();               // 9  (FactionIdMilitary)
uint8_t sub_0062af0();               // 12 (FactionIdNetAlly)
uint8_t sub_0062b00(uint32_t i);     // 13 + i
uint8_t sub_0062b10();               // 13 (FactionIdNetTeam0)
uint8_t sub_0062b20();               // 14 (FactionIdNetTeam1)
uint8_t sub_0062b30();               // 15
uint8_t sub_0062b70(uint32_t i);     // i when it is a faction index, else 0xff
int32_t sub_0062b90(uint8_t i);      // i when it is a faction index, else -1
bool    sub_0062bb0(uint8_t i);      // valid faction index, else a message
int32_t sub_0062c10(uint8_t a, uint8_t b);              // relation 0 neutral, 1 friendly, 2 enemy
void    sub_0062c30(uint8_t a, uint8_t b, int32_t rel); // set the relation both ways
void    ResetFactionStatusMatrix();  // 0x62c50 [N]
void    InitFactionMgr();            // 0x62e30 [N]
void    UpdateFactionFacts();        // 0x63850 [N]
// Process handle read by sub_0063360 (its process's fact dictionary gets one fact); owner TU
// UNRESOLVED. [V 0x63774]
extern Unk_ProcessHandle g_1579d40;
#endif // UNK_GAME_FACTION_H