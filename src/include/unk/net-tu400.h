#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/msg.h"
#include <string.h>
struct Unk_NetReservation {
    char name[36];
    bool occupied;
    U8 pad[11];
    U32 group;
    float expiry;
};
struct Unk_NetReservations {
    Unk_NetReservation slots[12];
    U32 capacity,group;
};
static_assert(sizeof(Unk_NetReservation)==0x38, "reservation stride");
static_assert(offsetof(Unk_NetReservations,capacity)==0x2a0, "table size");
extern Unk_NetReservations g_15c2b44;
inline float Unk_ReservationTime()
{
    U64 ticks = __builtin_ia32_rdtsc()-g_1b76778;
    U64 freq = g_153d958;
    return float(ticks/freq)+float(ticks%freq)/float(freq);
}
inline void Unk_ReservationLog()
{
    sub_0c84ff0(0x16,1);
    sub_0c84ff0(0x16,0);
}
bool sub_038cad0(Unk_NetReservations*,const char*,U32);
bool sub_038ce80(Unk_NetReservations*,const char*);
