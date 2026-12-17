// TU 400, 0x38c8e0..0x38d2e8, 10 functions. Reconstructed by netlead.
// No path string. Precedes net-buff-manager.cpp. Messages 0x100/0x101,
// session member lookups and ten-second deadlines imply slot reservations.
#include "unk/net-tu400.h"

static inline bool releaseReservation(Unk_NetReservations* list,const char* name)
{
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (slot.occupied && !strcmp(slot.name,name)) {
            Unk_ReservationLog();
            slot.occupied = false;
            return true;
        }
    }
    Unk_ReservationLog();
    return false;
}

// @func 0x0038c8e0
bool sub_038c8e0(Unk_NetReservations* list,U32 capacity)
{
    list->capacity = capacity;
    for (auto& slot : list->slots)
        slot.occupied = false;
    return true;
}

// @func 0x0038c940
void sub_038c940(Unk_NetReservations* list)
{
    for (auto& slot : list->slots)
        slot.occupied = false;
}

// @func 0x0038c990
bool sub_038c990(Unk_NetReservations* list,U32 count,const char* names)
{
    for (U32 i=0; i<count; ++i) {
        if (!sub_038cad0(list,names+36*size_t(i),list->group)) {
            for (U32 j=0; j<i; ++j)
                releaseReservation(list,names+36*size_t(j));
            return false;
        }
    }
    ++list->group;
    return true;
}

// @func 0x0038cad0
bool sub_038cad0(Unk_NetReservations* list,const char* name,U32 group)
{
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (slot.occupied && !strcmp(name,slot.name)) {
            Unk_ReservationLog();
            slot.expiry = Unk_ReservationTime()+10;
            slot.group = group;
            return true;
        }
    }
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (slot.occupied && Unk_ReservationTime()>slot.expiry && !g_151dc30.sub_099fbe0(slot.name)) {
            Unk_ReservationLog();
            slot.occupied = false;
        }
    }
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (!slot.occupied) {
            Unk_ReservationLog();
            __builtin_memcpy(slot.name,name,36);
            slot.occupied = true;
            slot.expiry = Unk_ReservationTime()+10;
            slot.group = group;
            return true;
        }
    }
    Unk_ReservationLog();
    return false;
}

// @func 0x0038ce80
bool sub_038ce80(Unk_NetReservations* list,const char* name)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto entry = list->slots;
    for (U32 i = 0; i < list->capacity; ++i, ++entry) {
        auto& slot = *entry;
        if (slot.occupied && !strcmp(slot.name,name)) {
            Unk_ReservationLog();
            slot.occupied = false;
            return true;
        }
    }
    Unk_ReservationLog();
    return false;
}

// @func 0x0038cf20
bool sub_038cf20(Unk_NetReservations* list,U32 count,const char* names)
{
    for (U32 i=0; i<count; ++i)
        releaseReservation(list,names+36*size_t(i));
    return true;
}

// @func 0x0038d010
void sub_038d010(Unk_NetReservations* list)
{
    for (auto& slot : list->slots)
        slot.occupied = false;
}

// @func 0x0038d060
bool sub_038d060(Unk_NetReservations* list)
{
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (slot.occupied && slot.expiry>Unk_ReservationTime())
            return true;
    }
    return false;
}

// @func 0x0038d170
U32 sub_038d170(Unk_NetReservations* list,const char* name)
{
    for (U32 i=0; i<list->capacity; ++i) {
        auto& slot = list->slots[i];
        if (slot.occupied && !strcmp(name,slot.name))
            return slot.group;
    }
    return 0;
}

// @func 0x0038d1e0
void sub_038d1e0(void* session)
{
    U32 index;
    while (!sub_0996470(0x100,&index,false)) {
        I32 tag;
        alignas(8) U8 request[0x1c0];
        U32 size = sizeof(request);
        if (!sub_0996500(index,&tag,request,&size)) {
            // Only these fields of the 56-byte response are written.
            alignas(8) U8 reply[0x38];
            reply[0] = 0;
            *(void**)(reply+0x28) = session;
            reply[0x30] = *(I32*)(g_15d5d40+0x57a8)==3;
            if (*(void**)request==session) {
                U32 count = *(U32*)(request+8);
                if (!count || sub_038c990(&g_15c2b44,count,(const char*)request+12))
                    reply[0] = 1;
            }
            sub_03d8760(tag,0x101,reply,sizeof(reply));
        }
    }
}
