// TU 72, t1ps4/src/game/treasuremanager.cpp. Reconstructed by p8.
#include "unk/treasuremanager.h"

using namespace Unk_Treasure;

// @func 0x00067fa0
void sub_0067fa0(void* p)
{
    auto& m=state(p);
    m.handle.m_pRec=nullptr;
    m.handle.m_id=0;
    memset(m.field16550,0,16);
    m.field16560=0;
    m.field16568="";
    m.field16570=0;
    m.observer=vt_0147ba08+2;
    m.field16578=0;
    for (U32 i=0;i<0x16524;++i) ((U8*)p)[i]=0;   // INFERRED loop: the memset is not a tail call
}

// @func 0x00068010
void sub_0068010(void* p)
{
    memset(state(p).profile,0,180);
}

// @func 0x00068050
void sub_0068050(void* p) { clear(state(p),0); }

// @func 0x000680a0
void sub_00680a0(void* p) { clear(state(p),1); }

// @func 0x00068100
void sub_0068100(void* p)
{
    sub_0bba720((Unk_ScriptObserver*)&state(p).observer);
}

// @func 0x00068110
void sub_0068110(void* p)
{
    auto* list=definitions();
    if (!list) return;
    auto& m=state(p);
    memset(m.totals,0,sizeof(m.totals));
    for (U32 i=0;i<U32(list->count);++i) {
        const auto& d=list->entries[i];
        ++m.totals[d.story][d.kind];
    }
}

// @func 0x00068190
I32 GetTreasureDataForHud(void* p,U32 id,Pickup* out,bool silent)
{
    auto* list=definitions();
    if (list) {
        for (U32 i=0;i<U32(list->count);++i) {
            const auto& d=list->entries[i];
            if (d.id!=id) continue;
            out->id=id;
            out->field04=d.field04;
            out->field08=d.field0c;
            out->field0c=d.field10;
            out->field10=d.field18;
            out->field18=d.field20;
            out->field1c=d.field24;
            memcpy(out->field20,d.field30,16);
            out->field34=d.field44;
            out->field38=d.field48;
            out->field3c=d.field50;
            out->field40=d.field58;
            out->chapterIndex=i;
            int story=(d.story ? g_1647ac4 : g_1647ac0).m_value;
            for (U32 k=0;k<U32(d.kind);++k) {
                RECON_ASSERT(U32(story)<2,"storyIndex >= 0 && storyIndex < SaveWorker::kStoryCount",
                             ".\\game/treasuremanager.h","GetNumTotal",0x103);
                out->chapterIndex-=state(p).totals[story][k];
            }
            return d.kind;
        }
    }
    if (!silent)
        RECON_ASSERTF(false,"0",file,"GetTreasureDataForHud",0x5a,
                      "Treasure %s could not be found in treasures.dc\n","");
    return 5;
}

// @func 0x000683a0
void sub_00683a0(void* p) { clear(state(p),sub_0626d10()); }

// @func 0x00068450
// The memset is not a tail call: it was formed from a clearing loop (INFERRED: element type unknown;
// a direct memset call would be emitted as a tail jump).
void sub_0068450(void* p)
{
    for (U32 i=0;i<0x16470;++i) ((U8*)p)[i]=0;
}

// @func 0x00068470
void sub_0068470(void* p,U32 key)
{
    if (!key) key=0x28df01d7;
    auto* ids=(const List<U32>*)LookupPointer(key);
    if (!ids) return;
    for (int i=0;i<ids->count;++i) {
        if (key==0x3fc641c9) sub_0068510(p,ids->entries[i],false,true,false);
        else sub_0068810(p,ids->entries[i],false,true,false);
    }
}

static inline void addPickup(void* p,int side,U32 id,bool notify,bool silent,bool open)
{
    auto& m=state(p);
    const char* func=side ? "AddPickedUpEllie" : "AddPickedUpJoel";
    if (m.count[side]>=600) {
        RECON_ASSERTF(false,"false",file,func,side ? 0x292 : 0x25b,
                      "Hey, better check out this treasure pickup overflow! And probably increase MAX_TREASURES");
        return;
    }
    Pickup item;
    I32 kind=GetTreasureDataForHud(p,id,&item,silent);
    if (!side && kind==2 && !silent && !m.category[0][2])
        sub_0841560((Unk_NdMessageManager*)g_15ffd10,0x31cc30a1);
    if (kind==5 && silent) {
        sub_0c84610(6);
        sub_0c84a70("TreasureManager::AddPickup : Treasure %s no longer exists, please delete your save. If the error persists, please check that treasures.dc is correct\n","");
        return;
    }
    if (m.category[side][kind]>=120) {
        RECON_ASSERTF(false,"false",file,func,side ? 0x2a2 : 0x26e,
                      "Hey, better check out this treasure pickup overflow! And probably increase MAX_TREASURES_PER_CATEGORY");
        return;
    }
    bool exists=indexOf(m,side,id)>=0;
    if (!exists) m.ids[side][m.count[side]++]=id;
    if (kind==4 && !m.category[side][kind] && notify)
        ShowTutorialMessage((Unk_GameHud*)g_15ff120,0x7d95ae99,false,0);
    U32 index=side ? GetInsertionIndexEllie(p,kind,item.chapterIndex,exists)
                   : GetInsertionIndexJoel(p,kind,item.chapterIndex,exists);
    if (!exists) {
        m.items[side][kind][index].assign(item);
        ++m.category[side][kind];
    }
    if (!silent) sub_0611be0((Unk_GameHud*)g_15ff120,id,1,0,0,6,nullptr,kind,index,open);
    if (open) sub_0459bc0(GetPlayer(0),true);
}

// @func 0x00068510
void sub_0068510(void* p,U32 id,bool notify,bool silent,bool open)
{
    addPickup(p,0,id,notify,silent,open);
}

// @func 0x00068810
void sub_0068810(void* p,U32 id,bool notify,bool silent,bool open)
{
    addPickup(p,1,id,notify,silent,open);
}

// @func 0x00068af0
void sub_0068af0(void* p)
{
    Unk_SpawnInfo_14ed1f0 info(0x69c1d199,g_1769bb0.field_c0);
    Locator loc;
    if (GetPlayer(0)) {
        loc=((BoundFrame*)((U8*)GetPlayer(0)+0xd0))->GetLocatorWs();
        info.field_20=&loc;
    }
    info.field_60=0xb049fcfc;
    auto* spawned=sub_0a80bb0(&info,nullptr);
    auto& m=state(p);
    m.handle.m_pRec=spawned ? spawned->m_pHandle : nullptr;
    m.handle.m_id=spawned ? spawned->field_8c : 0;
    if (void* obj=resolve(m)) slot<void>(slot<void*>(obj,0x370),0x78,true);
}

// @func 0x00068c60
void sub_0068c60(void* p,U32 id)
{
    if (void* obj=sub_0077100(Unk_ProcessFromHandle(state(p).handle)))
        slot<void>(slot<void*>(obj,0x370),0xb8,id,~U64(0),0);
}

// @func 0x00068d20
void sub_0068d20(void* p)
{
    if (void* obj=sub_0077100(Unk_ProcessFromHandle(state(p).handle))) slot<void>(slot<void*>(obj,0x370),0xc8);
}

// @func 0x00068dd0
bool sub_0068dd0(void* p)
{
    void* obj=resolve(state(p));
    return obj && slot<bool>(slot<void*>(obj,0x370),0xd8);
}

// @func 0x00068e90
void sub_0068e90(void* p)
{
    clear(state(p),sub_0626d10());
    auto* list=definitions();
    if (!list) return;
    for (U32 i=0;i<U32(list->count);++i) {
        U32 id=list->entries[i].id;
        sub_0069bf0(p,id,true,0);
        if (useJoel()) sub_0068510(p,id,true,false,false);
        else sub_0068810(p,id,true,false,false);
    }
}

// @func 0x00069020
void sub_0069020(void* p,U32 id,bool notify,bool silent,bool open)
{
    sub_0069bf0(p,id,notify,0);
    if (useJoel()) sub_0068510(p,id,notify,silent,open);
    else sub_0068810(p,id,notify,silent,open);
}

// @func 0x000690e0
const void* sub_00690e0(void*) { return definitions(); }

// @func 0x000690f0
void sub_00690f0(void*,U32 id)
{
    if (id==0x872f45f9) sub_0068110(g_156abe0);
}

// @func 0x00069180
void* sub_0069180(void*,U32 id)
{
    auto* list=definitions();
    if (!list) {
        sub_0c84610(6);
        sub_0c84a70("TreasureManager::FindTreasure: failed to find treasure list '*treasures*'");
        return nullptr;
    }
    // Q14: Snapshot the number of entries before the search.
    const auto countLimit = list->count;
    for (int i = 0; i < countLimit; ++i) {
        auto* entry=list->entries+i;
        if (entry && entry->id==id) return entry;
    }
    return nullptr;
}

// @func 0x000691f0
U32 sub_00691f0(void*)
{
    auto* list=definitions();
    return list ? list->count : 0;
}

// @func 0x00069210
void* sub_0069210(void*,int index)
{
    auto* list=definitions();
    return index>=0 && list && index<list->count ? list->entries+index : nullptr;
}

// @func 0x00069250
bool sub_0069250(void* p,U32 id) { return indexOf(state(p),sub_0626d10(),id)>=0; }

// @func 0x000692d0
bool sub_00692d0(void* p,U32 id) {
    // Q14: Return on a matching ID without materializing its array index.
    auto& m = state(p);
    const auto side = 0;
    for (U32 i = 0; i < m.count[side]; ++i) {
        if (m.ids[side][i] == id) return true;
    }
    return false;
}

// @func 0x00069310
bool sub_0069310(void* p,U32 id) {
    // Q14: Return on a matching ID without materializing its array index.
    auto& m = state(p);
    const auto side = 1;
    for (U32 i = 0; i < m.count[side]; ++i) {
        if (m.ids[side][i] == id) return true;
    }
    return false;
}

// @func 0x00069340
U32 sub_0069340(void* p,I32 kind)
{
    U32 found=0;
    if (auto* list=definitions()) {
        for (U32 i=0;i<U32(list->count);++i)
            if (state(p).profile[i] && list->entries[i].kind==kind) ++found;
    }
    return found;
}

// @func 0x000693c0
U32 sub_00693c0(void* p,I32 index)
{
    auto& m=state(p);
    return index>=0 && U32(index)<m.count[0] ? m.ids[0][index] : 0;
}

// @func 0x000693e0
U32 sub_00693e0(void* p,I32 index)
{
    auto& m=state(p);
    return index>=0 && U32(index)<m.count[1] ? m.ids[1][index] : 0;
}

// @func 0x00069400
U32 sub_0069400(void* p,I32 index)
{
    return sub_0626d10() ? sub_00693e0(p,index) : sub_00693c0(p,index);
}

// @func 0x00069450
I32 sub_0069450(void* p,U32 id) { return indexOf(state(p),sub_0626d10(),id); }

// @func 0x000694d0
U32 GetInsertionIndexJoel(void* p,I32 kind,I32 chapter,bool existing)
{
    return insertion(state(p),0,kind,chapter,existing);
}

// @func 0x00069690
U32 GetInsertionIndexEllie(void* p,I32 kind,I32 chapter,bool existing)
{
    return insertion(state(p),1,kind,chapter,existing);
}

// @func 0x00069850
void sub_0069850(void* p,U32 id) { removePickup(state(p),0,id); }

// @func 0x00069a00
void sub_0069a00(void* p,U32 id) { removePickup(state(p),1,id); }

// @func 0x00069bc0
void sub_0069bc0(void* p,U32 id)
{
    if (sub_0626d10()) sub_0069a00(p,id);
    else sub_0069850(p,id);
}

// AddPickedUpProfile. The script native uses the sub_0069bf0 declaration.
// @func 0x00069bf0
void sub_0069bf0(void* p,U32 id,bool notify,U32 task)
{
    auto* list=definitions();
    if (!list) return;
    auto& m=state(p);
    for (U32 i=0;i<U32(list->count);++i) {
        const auto& d=list->entries[i];
        if (d.id!=id) continue;
        RECON_ASSERTF(list->count<180,"pTreasures->m_numTreasures < MAX_TREASURES_GLOBAL",
                      file,"AddPickedUpProfile",0x236,"Global treasure array too small, increase MAX_TREASURES_GLOBAL");
        auto* node=task ? sub_0835010(g_164a780,task) : sub_0835960(g_164a780,false);
        U8 mark=node ? U8(sub_0836140(node)+1) : 0xff;
        U8 old=m.profile[i];
        m.profile[i]=mark;
        if (old!=mark && notify) sub_0069e70(p,id,d.kind);
    }
    g_saveMgr.Request(1,g_1647ac0,10,0,4,-1,false);
}

// @func 0x00069e70
void sub_0069e70(void* p,U32 id,I32 kind)
{
    auto* list=definitions();
    int total=0, matching=0;
    bool alternate=false;
    if (list) {
        for (U32 i=0;i<U32(list->count);++i) {
            const auto& d=list->entries[i];
            if (slot<bool>(g_156a488,0x50) || d.story) {
                if (!slot<bool>(g_156a488,0x50) || !d.story) continue;
            }
            if (state(p).profile[i]) {
                ++total;
                if (d.kind==kind) ++matching;
            }
            if (d.id==id && d.story) alternate=true;
        }
    }
    if (alternate) {
        sub_04f4bd0(g_15eed78,1,0xdbc4d0a4,0);
        sub_04f49d0(g_15eed78,total,0x861b9227,false);
        return;
    }
    sub_04f4bd0(g_15eed78,1,0x33a3449f,0);
    sub_04f49d0(g_15eed78,total,0x1bad8779,false);
    U32 stat;
    switch (kind) {
    case 0: stat=0xa277a7d9; break;
    case 1: stat=0xf09877d7; break;
    case 2: stat=0x40ffea71; break;
    case 3: stat=0xdb07d512; break;
    case 4: stat=0xdaa84d34; break;
    default: return;
    }
    sub_04f49d0(g_15eed78,matching,stat,false);
}

// @func 0x0006a060
void sub_006a060(void* p)
{
    auto& m=state(p);
    U32 n=m.category[0][3];
    U32* ids=(U32*)__builtin_alloca(n*sizeof(U32));
    for (U32 i=0;i<n;++i) ids[i]=m.items[0][3][i].id;
    for (U32 i=0;i<n;++i) {
        sub_0069850(p,ids[i]);
        sub_0068810(p,ids[i],false,true,false);
    }
}

// @func 0x0006a120
void sub_006a120(void* p)
{
    auto& m=state(p);
    U32 n=m.count[1];
    U32* ids=(U32*)__builtin_alloca(n*sizeof(U32));
    for (U32 i=0;i<n;++i) ids[i]=m.ids[1][i];
    auto* keep=(const List<U32>*)LookupPointer(0x28df01d7);
    for (U32 i=0;i<n;++i) {
        bool found=false;
        if (keep) {
            for (int j=0;j<keep->count;++j)
                if (ids[i]==keep->entries[j]) { found=true; break; }
        }
        if (found) continue;
        sub_0069a00(p,ids[i]);
        sub_0068510(p,ids[i],false,true,false);
    }
}

// Both callbacks are single ret instructions. The last slot jumps to operator delete.
// @func 0x0006a310
void sub_006a310(void*) {}

// @func 0x0006a320
void sub_006a320(void*) {}

// @func 0x0006a330
void sub_006a330(void* p) { ::operator delete(p); }
