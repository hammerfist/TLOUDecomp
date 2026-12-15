// Treasure lists, pickups and profile persistence (TU 72, treasuremanager.cpp).
// Reconstructed declarations, owner p8. Layouts inferred from strides in
// 0x68110, 0x68190, 0x68510 and 0x68810. No original header available.
#pragma once
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-hud.h"
#include "unk/save.h"
#include "unk/gamelib-tasks.h"
#include "unk/script.h"
#include <string.h>

extern U8* g_156abe0;
extern U8 g_15eed78[], g_15ff120[], g_15ffd10[], g_164a780[];
extern struct Unk_156a488_target* g_156a488;
extern void* vt_0147ba08[];
bool sub_0626d10();
Character* GetPlayer(I32 index);
Process* sub_0077100(Process*);
bool sub_0841560(struct Unk_NdMessageManager*,U32);
void sub_0c84610(U32);
void sub_0c84a70(const char*, ...);
const void* LookupPointer(U32);

namespace Unk_Treasure {
struct Definition {
    U32 id, field04, field08, field0c, field10, field14;
    U64 field18;
    U32 field20, field24, field28;
    I32 kind;
    U8 field30[16];
    U32 field40, field44;
    U8 field48, pad49[7];
    U32 field50, field54, field58;
    U8 story, pad5d[3];
};

struct Pickup {
    U32 id, field04, field08, field0c;
    U64 field10;
    U32 field18, field1c;
    U8 field20[16];
    I32 chapterIndex;
    U32 field34;
    U8 field38;
    U32 field3c, field40;

    // 0x69600 copies 0x39 bytes followed by a pair of words, skipping padding.
    void assign(const Pickup& src) {
        memcpy(this,&src,0x39);
        field3c=src.field3c;
        field40=src.field40;
    }
};
static_assert(sizeof(Definition)==0x60 && sizeof(Pickup)==0x48,"treasure strides");

struct Manager {
    U32 ids[2][600];                // +0x0000, +0x0960
    Pickup items[2][5][120];        // +0x12c0, +0xbb80
    U32 count[2];                   // +0x16440
    U32 category[2][5];             // +0x16448
    U8 profile[180];                // +0x16470, task index plus one
    Unk_ProcessHandle handle;       // +0x16528
    U8 totals[2][5];                // +0x16538
    U8 pad[6];
    void** observer;                // +0x16548
    U8 field16550[16];
    U32 field16560;
    const char* field16568;
    U32 field16570;
    U8 pad16574[4];                 // not touched by the code
    U8 field16578;                  // byte store at +0x16578 (0x68000)
};
static_assert(__builtin_offsetof(Manager,handle)==0x16528 &&
              __builtin_offsetof(Manager,observer)==0x16548 &&
              __builtin_offsetof(Manager,field16578)==0x16578,"treasure manager layout");
template<typename T> struct List { I32 count; T* entries; };
inline Manager& state(void* p) { return *(Manager*)p; }
inline const List<Definition>* definitions() {
    return (const List<Definition>*)LookupPointer(0x8ad2cfce);
}
template<typename R,typename... A> inline R slot(void* p,int offset,A... args) {
    auto entry=*(R(**)(void*,A...))(*(U8**)p+offset);
    return entry(p,args...);
}
inline void* resolve(Manager& m) {
    return sub_0077100(Unk_ProcessFromHandle(m.handle.m_pRec,m.handle.m_id));
}
inline bool useJoel() {
    auto* player=GetPlayer(0);
    return !sub_0626d10() || (player && (slot<U32>(player,0x260)==0x8f101c32 ||
                                        slot<U32>(player,0x260)==0x049353c2));
}
inline void clear(Manager& m,int side) {
    memset(m.ids[side],0,sizeof(m.ids[side]));
    m.count[side]=0;
    memset(m.items[side],0,sizeof(m.items[side]));
    memset(m.category[side],0,sizeof(m.category[side]));
}
inline I32 indexOf(Manager& m,int side,U32 id) {
    for (U32 i=0;i<m.count[side];++i)
        if (m.ids[side][i]==id) return i;
    return -1;
}
static constexpr const char* file="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/treasuremanager.cpp";
inline U32 insertion(Manager& m,int side,I32 kind,I32 chapter,bool existing) {
    U32 n=m.category[side][kind];
    Pickup* items=m.items[side][kind];
    U32 i=0;
    if (existing) {
        while (i<n && items[i].chapterIndex!=chapter) ++i;
        return i;
    }
    for (;i<n;++i) {
        RECON_ASSERT(items[i].chapterIndex!=chapter,"aPickedUpTreasures[i].m_chapterIndex != chapterIndex",
                     file,side ? "GetInsertionIndexEllie" : "GetInsertionIndexJoel",side ? 0x1ac : 0x187);
        if (items[i].chapterIndex>chapter) break;
    }
    for (U32 j=n;j>i;--j) items[j].assign(items[j-1]);
    return i;
}

inline void removePickup(Manager& m,int side,U32 id) {
    U32 i=indexOf(m,side,id);
    if (i>=m.count[side]) return;
    auto* ids=m.ids[side];
    if (i+1<m.count[side]) memmove(ids+i,ids+i+1,4*(m.count[side]-i-1));
    ids[--m.count[side]]=0;
    auto* list=definitions();
    if (!list) return;
    for (U32 j=0;j<U32(list->count);++j) {
        const auto& def=list->entries[j];
        if (def.id!=id) continue;
        auto& n=m.category[side][def.kind];
        auto* items=m.items[side][def.kind];
        for (U32 k=0;k<n;++k) {
            if (items[k].id!=id) continue;
            if (k+1<n) memmove(items+k,items+k+1,(n-k-1)*sizeof(*items));
            memset(items+n-1,0,sizeof(*items));
            --n;
            break;
        }
        break;
    }
}
}
void sub_0068510(void*,U32,bool,bool,bool);
void sub_0068810(void*,U32,bool,bool,bool);
void sub_0069bf0(void*,U32,bool,U32);
void sub_0069e70(void*,U32,I32);
U32 GetInsertionIndexJoel(void*,I32,I32,bool);
U32 GetInsertionIndexEllie(void*,I32,I32,bool);
