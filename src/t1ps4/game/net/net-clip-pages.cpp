// t1ps4/src/game/net/net-clip-pages.cpp (TU 406, 0x39ccf0..0x3a59cb, 55 functions).
// Reconstructed by net8. Path and names from assertions including
// GetCustomLoadoutChoiceAsWeapon and GetCustomLoadoutSlotLevel.
#include "unk/net-clip-pages.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static I32 g_159b6c0;

using namespace Unk_Clip;

// @func 0x0039ccf0
void* sub_039ccf0()
{
    if (!g_15d1a01)
        return nullptr;
    auto* list = (List*)lookup(0x6c17db7b);
    if (!list || g_15d1a04<0 || g_15d1a04>=list->count)
        return nullptr;
    return list->data+16*g_15d1a04;
}

// @func 0x0039cd50
U32 sub_039cd50(void* row,I32 slot)
{
    auto* item = sub_038acf0(row,slot);
    return item ? item->id : 0;
}

// @func 0x0039cd70
I32 sub_039cd70(void* row,I32 slot)
{
    auto* item = sub_038acf0(row,slot);
    return item ? item->index : 0;
}

// @func 0x0039cd90
Unk_HudTexRef sub_039cd90(U32 key)
{
    if (key) {
        auto* data = at<void*>(LookupPointer(0x9353ed16),0x28);
        for (void* node=at<void*>(data,0xa8); node; node=at<void*>(node,0xd0))
            if (at<U32>(node,8)==key)
                return sub_0af6720(at<const char*>(node,0x30),0);
    } else {
        void* fallback = booster(0x32db4671);
        if (fallback)
            return sub_0af6800(at<U8*>(fallback,0x10)+0x18);
    }
    return {{0},U32(-1)};
}

// @func 0x0039ce20
float sub_039ce20(U32 key)
{
    if (!key || key==0x32db4671)
        return 0;
    void* info = booster(key);
    if (info) {
        key = 0;
        if (at<I32>(info,8)) {
            auto* entry = at<void*>(info,16);
            if (at<I32>(entry,8))
                key = at<U32>(at<void*>(entry,16),8);
        }
    }
    auto* def = sub_06be9d0(key);
    if (def && !def->m_slotKind)
        return 0;
    auto* scale = (float*)LookupPointerOrDefault(0x5be7054au,(void*)nullptr);
    return scale ? *scale : 0;
}

// @func 0x0039cea0
void* sub_039cea0(U32 id,U32 variant)
{
    if (!id)
        return nullptr;
    auto* table = (Unk_DcMap*)lookup(0x682a9d10);
    if (!table)
        return nullptr;
    auto* list = (List*)sub_0bc4820(table,id);
    if (!list || list->count<=0)
        return nullptr;
    return list->data+0x30LL*clampIndex(I32(variant),list->count);
}

// @func 0x0039cf20
void sub_039cf20(U32 message,Unk_MenuDrawItem* item,I32 slot)
{
    if (message!=0x1d)
        return;
    void* row = sub_039ccf0();
    U32 id = row ? sub_039cd50(row,slot) :
             GetNetWeaponLoadoutSelection(g_1590210,slot,g_15d1a08).m_weaponId;
    item->m_tex = sub_039cd90(id);
    item->m_bc = sub_039ce20(id);
    if (sub_0317300(g_158d680)==0x5f9192d5) {
        if (g_15d1a0c!=slot)
            for (I32 i=1; i<=3; ++i)
                item->m_color.m[i] *= 0.5f;
        if (g_159b680)
            fade(item,0.3f);
    }
}

// @func 0x0039d170
U32 sub_039d170(I32 screen,I32 loadout,I32 slot)
{
    return GetLoadoutData(player(screen),slot,loadout);
}

// @func 0x0039d190
U32 sub_039d190(I32 slot)
{
    if (g_15d1a01) {
        auto* row = sub_039ccf0();
        return row ? sub_039cd50(row,slot) : 0;
    }
    return sub_039d170(g_1590210,g_15d1a08,slot);
}

// @func 0x0039d230
void* sub_039d230(I32 screen,I32 loadout,U32 kind)
{
    if (kind<=3)
        if (void* data=booster(sub_0402c90(g_15dd368,screen,kind,loadout)))
            return data;
    return booster(0x32db4671);
}

// @func 0x0039d280
void* sub_039d280(U32 kind)
{
    if (kind>3)
        return nullptr;
    if (g_15d1a01) {
        auto* row = sub_039ccf0();
        return row ? booster(sub_039cd50(row,kind+2)) : nullptr;
    }
    return sub_039d230(g_1590210,g_15d1a08,kind);
}

// @func 0x0039d350
bool sub_039d350(U32 slot,I32* kind)
{
    if (slot-2<4) {
        *kind = slot-2;
        return true;
    }
    *kind = slot==6 ? 6 : 0;
    return slot==6;
}

// @func 0x0039d380
I32 sub_039d380(U32 slot)
{
    I32 kind;
    auto* list = sub_039d350(slot,&kind) ? sub_04036a0(g_15dd368,kind) : nullptr;
    auto* table = sub_038a840(slot);
    return (list ? list->count : 0)+(table ? table->count : 0);
}

// @func 0x0039d3e0
I32 sub_039d3e0()
{
    auto* list = sub_04036a0(g_15dd368,7);
    I32 count = 0;
    if (list)
        for (I32 i=0; i<list->count; ++i)
            if (!i || GetBoosterInventory(g_15dd368,i)>0)
                ++count;
    return count;
}

// @func 0x0039d460
void* sub_039d460(U32 slot,I32 index,I32* kind)
{
    if (!sub_039d350(slot,kind))
        return nullptr;
    auto* list = sub_04036a0(g_15dd368,*kind);
    return list ? booster(list->ids[index]) : nullptr;
}

// @func 0x0039d4c0
void* sub_039d4c0(I32 choice,I32* inventory)
{
    auto* list = sub_04036a0(g_15dd368,7);
    if (list)
        for (I32 i=0; i<list->count; ++i) {
            I32 count = GetBoosterInventory(g_15dd368,i);
            if ((!i || count>0) && choice--==0) {
                *inventory = count;
                return booster(list->ids[i]);
            }
        }
    return nullptr;
}

// @func 0x0039d570
const Unk_NetSelectionTable::Row* sub_039d570(U32 slot,I32 index)
{
    auto* table = sub_038a840(slot);
    if (!table)
        return nullptr;
    if (slot>1) {
        if (slot!=6)
            return nullptr;
        auto* list = sub_04036a0(g_15dd368,6);
        if (list) {
            if (index<list->count)
                return nullptr;
            index -= list->count;
        }
        RECON_ASSERT(index>=0,"weaponListIndex >= 0",CLIP_FILE,"GetCustomLoadoutChoiceAsWeapon",0x1a0);
    }
    return index<table->count ? &table->rows[index] : nullptr;
}

// @func 0x0039d630
const Unk_NetWeaponDef* sub_039d630(U32 slot,I32 index,I32 level,U32* id)
{
    auto* row = sub_039d570(slot,index);
    if (row && row->count>0) {
        *id = at<U32>(row->data,0x2c*clampIndex(level,row->count));
        return sub_06be9d0(*id);
    }
    *id = 0;
    return nullptr;
}

// @func 0x0039d740
I32 sub_039d740(U32 slot,U32 id)
{
    // Q14: Select a valid slot before the shared list lookup.
    auto* list = [slot]() -> const Unk_04036a0* {
        I32 kind;
        if (slot-2<4)
            kind=slot-2;
        else if (slot==6)
            kind=6;
        else
            return nullptr;
        return sub_04036a0(g_15dd368,kind);
    }();
    if (list)
        for (I32 i=0; i<list->count; ++i)
            if (list->ids[i]==id)
                return i;
    auto* table = sub_038a840(slot);
    if (table)
        for (I32 i=0; i<table->count; ++i) {
            auto& row = table->rows[i];
            for (I32 j=0; j<row.count; ++j)
                if (at<U32>(row.data,0x2c*j)==id)
                    return i+(list ? list->count : 0);
        }
    return 0;
}

// @func 0x0039d830
I32 sub_039d830(U32 slot,I32 index,I32 level)
{
    I32 kind;
    if (void* entry=sub_039d460(slot,index,&kind)) {
        I32 n = at<I32>(entry,8);
        return n ? at<I32>(at<void*>(entry,16),4+0x28*clampIndex(level,n)) : 0;
    }
    auto* row = sub_039d570(slot,index);
    return row && row->count>0 ? at<I32>(row->data,0x28+0x2c*clampIndex(level,row->count)) : 0;
}

// @func 0x0039d9a0
I32 sub_039d9a0(I32 screen,I32 loadout,U32 slot)
{
    RECON_ASSERT(U32(screen)<2,"screenId >= 0 && screenId < 2",CLIP_FILE,"GetCustomLoadoutSlotLevel",0x1f8);
    I32 key = sub_038a870(slot);
    return key>=0 ? I32(GetLoadoutData(player(screen),key,loadout)) : 0;
}

// @func 0x0039da30
I32 sub_039da30(U32 slot)
{
    if (g_15d1a01) {
        auto* row = sub_039ccf0();
        return row ? sub_039cd70(row,slot) : 0;
    }
    return sub_039d9a0(g_1590210,g_15d1a08,slot);
}

// @func 0x0039db30
I32 sub_039db30(I32 screen,I32 loadout,U32 slot)
{
    U32 id = sub_039d170(screen,loadout,slot);
    I32 level = sub_039d9a0(screen,loadout,slot);
    if (void* data=booster(id)) {
        I32 count = at<I32>(data,8);
        return count ? at<I32>(at<U8*>(data,16)+0x28LL*clampIndex(level,count),4) : 0;
    }
    auto* table = sub_038a840(slot);
    if (!table)
        return 0;
    const U8* entry = nullptr;
    for (I32 i=0; i<table->count; ++i) {
        auto& row = table->rows[i];
        if (level<row.count && at<U32>(row.data,level*0x2c)==id) {
            entry = row.data+level*0x2c;
            break;
        }
    }
    if (!entry && slot<=1 && table->count>0 && table->rows[0].count>0)
        entry = table->rows[0].data;
    return entry ? at<I32>(entry,0x28) : 0;
}

// @func 0x0039dca0
I32 sub_039dca0(U32 slot,I32 index)
{
    I32 kind;
    if (auto* data=sub_039d460(slot,index,&kind))
        return at<I32>(data,8);
    auto* row = sub_039d570(slot,index);
    return row ? row->count : 0;
}

// @func 0x0039dda0
bool sub_039dda0(I32 screen,U32 slot,I32 index,I32 level)
{
    auto* id = choice(slot,index,level);
    if (!id || sub_0406250(g_15dd3b0,screen,*id,level))
        return false;
    auto* entry = sub_0405e90(g_15dd3b0,*id,0);
    if (!entry)
        return false;
    auto* list = at<List*>(entry,0x18);
    return list->count>0 && at<I32>(list->data,0)==4;
}

// @func 0x0039df40
bool sub_039df40(I32 screen,U32 slot,I32 index,I32 level)
{
    auto* id = choice(slot,index,level);
    return !id || !sub_0406250(g_15dd3b0,screen,*id,level);
}

// @func 0x0039e0b0
bool sub_039e0b0(I32 screen,U32 slot,I32 index,I32 level)
{
    auto* id = choice(slot,index,level);
    return id && sub_0406d00(g_15dd3b0,screen,*id,level);
}

// @func 0x0039e210
bool sub_039e210(I32 screen,U32 slot,I32 index)
{
    I32 kind;
    void* data = sub_039d460(slot,index,&kind);
    if (data)
        return sub_0406e30(g_15dd3b0,screen,at<U32>(data,0));
    auto* row = sub_039d570(slot,index);
    return row && sub_0406e30(g_15dd3b0,screen,at<U32>(row->data,0));
}

// @func 0x0039e340
void sub_039e340()
{
    if (!g_15d1a01)
        for (I32 i=0; i<13; ++i)
            sub_03a7210((Unk_NetPlayerData*)player(g_1590210),i,0,g_15d1a08);
}

// @func 0x0039e4e0
I32 sub_039e4e0()
{
    auto* base = (I32*)LookupPointerOrDefault(0x2a995666u,(void*)nullptr);
    I32 n = base ? *base : 10;
    for (I32 i=0; i<10; ++i) {
        void* entry = sub_0405e90(g_15dd3b0,0x497e034d,i);
        if (!entry)
            break;
        n += sub_04061b0(g_15dd3b0,0,entry);
    }
    return n;
}

// @func 0x0039e710
I32 sub_039e710(I32 screen)
{
    I32 n = 0;
    for (I32 i=0; i<10; ++i)
        n += sub_0406d00(g_15dd3b0,screen,0x497e034d,i);
    return n;
}

// @func 0x0039e840
void sub_039e840(I32 screen)
{
    sub_0406b90(g_15dd3b0,screen,0x497e034d);
}

// @func 0x0039e860
I32 sub_039e860(I32 screen,I32 loadout)
{
    I32 budget = sub_039e4e0();
    for (I32 slot=0; slot<7; ++slot)
        budget -= sub_039db30(screen,loadout,slot);
    return budget;
}

// @func 0x0039e920
bool sub_039e920(I32 screen,I32 loadout,U32 slot,I32 cost)
{
    I32 left = sub_039e860(screen,loadout);
    return left+sub_039db30(screen,loadout,slot)>=cost;
}

// @func 0x0039ea00
bool sub_039ea00(U32 id,I32 screen,I32 loadout,I32 except)
{
    if (!id || id==0x32db4671)
        return false;
    for (I32 slot=0; slot<7; ++slot)
        if (slot!=except && GetLoadoutData(player(screen),slot,loadout)==id)
            return true;
    return false;
}

// @func 0x0039eb80
U32 sub_039eb80(U32 slot,I32 index,I32 level)
{
    I32 kind;
    if (void* data=sub_039d460(slot,index,&kind))
        return at<U32>(data,0);
    U32 id = 0;
    return sub_039d630(slot,index,level,&id) ? id : 0;
}

// @func 0x0039ec10
void sub_039ec10()
{
    if (!g_15d1a01) {
        U32 id = GetLoadoutData(player(g_1590210),g_15d1a0c,g_15d1a08);
        g_15d1a10 = sub_039d740(g_15d1a0c,id);
        g_15d1a14 = sub_039d9a0(g_1590210,g_15d1a08,g_15d1a0c);
    }
}

// @func 0x0039ed00
void* sub_039ed00()
{
    U32 id = 0;
    if (!sub_039d630(g_15d1a0c,g_15d1a10,g_15d1a14,&id)) {
        I32 kind;
        void* data = sub_039d460(g_15d1a0c,g_15d1a10,&kind);
        if (!data)
            return nullptr;
        auto* level = sub_0403800(g_15dd368,data,g_15d1a14);
        if (!level || level->m_pEffects->m_type!=0x47a25f2c)
            return nullptr;
        id = level->m_pEffects->m_id;
    }
    return sub_039cea0(id,g_15d1a14);
}

// @func 0x0039ee40
I32 sub_039ee40()
{
    void* data = sub_039ed00();
    return data ? at<I32>(data,8) : 0;
}

// @func 0x0039ee60
const char* sub_039ee60(I32 index)
{
    auto* data = sub_039ed00();
    if (index<0 || !data || index>=at<I32>(data,8))
        return nullptr;
    U32 id = at<U32>(at<void*>(data,16),8*index);
    return sub_031e190("%s:",sub_0be50f0(&g_1a89460,id));
}

// @func 0x0039eec0
I32 sub_039eec0(I32 index)
{
    auto* data = sub_039ed00();
    if (index<0 || !data || index>=at<I32>(data,8))
        return 0;
    return at<I32>(&at<U64*>(data,16)[index],4);   // 8-byte records, second word
}

// @func 0x0039ef00
Unk_MenuColorXform sub_039ef00(const Unk_MenuColorXform* src,float offset,float scale)
{
    // The 0x39eff0 block writes through rsi before invoking the copy constructor.
    // Existing callers pass the address of a mutable local.
    auto* color = const_cast<Unk_MenuColorXform*>(src);
    auto* params = (Unk_Vec4f*)LookupPointerOrDefault(0xd9a13c8eu,(void*)nullptr);
    float base[4] = {0.5f,0.5f,0.5f,0};
    if (params)
        _mm_storeu_ps(base,sub_0337670(*params).m);
    float time = (float(at<I32>(g_156a480,0x130))/300.0f+offset*-0.1f)*3.0f*0.5f;
    I32 phase = I32(time);
    float weight = _FSin((time-float(phase))*3.14159265358979323846f,0);
    if (phase%5)
        weight = 0;
    for (I32 i=0; i<3; ++i)
        color->m[i+1] = (1-weight)*base[i]+weight;
    if (scale>1.0f)
        color->m[0] *= weight*scale+(1-weight);
    return *color;
}

// @func 0x0039f070
bool sub_039f070(void* event,Unk_MenuDrawItem* item,I32 index,I32 action)
{
    U32 message = at<U32>(event,0);
    I64& result = at<I64>(event,8);
    U32 id = at<U32>(event,0x40);
    I32& selection = at<I32>(event,0x64);
    I32& screen = g_1590210;
    I32& loadout = g_15d1a08;
    I32& slot = g_15d1a0c;
    I32& row = g_15d1a10;
    I32& level = g_15d1a14;
    I32& mode = g_159b680;
    I32 kind;
    switch (id) {
    case 0x20b67071: {
        if (message==0x1a)
            result = mode==1 && sub_039dca0(slot,row)>=2;
        else if (message==0x1d)
            item->m_text = text(0x10bf7e4b);
        break;
    }
    case 0x227110a1: {
        switch (message) {
        case 0x1d: {
            item->m_text = nullptr;
            I32 variant = row==index ? level : 0;
            U32 key = 0;
            if (void* data=sub_039d460(slot,index,&kind)) {
                if (row==index)
                    item->m_textColor.m[6] = 1;
                key = at<U32>(data,0);
                if (slot==6 && key==0x32db4671) {
                    item->m_text = text(0x85f7788a);
                    break;
                }
                item->m_text = text(at<U32>(data,4));
            } else if (auto* def=sub_039d630(slot,index,variant,&key)) {
                item->m_text = text(at<U32>(def,4));
            } else {
                item->m_text = text(slot==6 ? 0x85f7788a : slot==1 ? 0xd2ff2e8a :
                                    slot==0 ? 0xcfc274d1 : 0xc63da515);
                break;
            }
            if (sub_039ea00(key,screen,loadout,slot)) {
                Unk_MenuColorXform x;
                x.m[4] = 0.5f;
                sub_031ac90(&item->m_textColor,&x);
            } else {
                I32 cost = sub_039d830(slot,index,variant);
                if (!sub_039e920(screen,loadout,slot,cost))
                    red(item);
            }
            break;
        }
        case 0x1e:
            result = mode==1;
            break;
        case 0x1f:
            result = 0;
            if (mode==1) {
                result = 1;
                selection = 0;
                if (!g_15d1a01) {
                    U32 key = GetLoadoutData(player(screen),slot,loadout);
                    if (key) {
                        I32 current = sub_039d740(slot,key);
                        if (current>=0)
                            selection = current;
                    }
                }
            }
            break;
        case 0x21:
            if (mode!=1)
                break;
            if (action==6 || (action==3 && !level)) {
                mode = 0;
                result = 0;
                sub_030f3a0(2);
            } else if (action==3 || action==4) {
                I32 previous = level;
                I32 direction = action==4 ? 1 : -1;
                U32 key = 0;
                if (void* entry=sub_039d460(slot,index,&kind)) {
                    I32 n = at<I32>(entry,8);
                    level = clampIndex(level+direction,n>0 ? n : 1);
                    key = at<U32>(entry,0);
                } else if (auto* entry=sub_039d570(slot,index)) {
                    level = clampIndex(level+direction,entry->count>0 ? entry->count : 1);
                    key = at<U32>(entry->data,level*0x2c);
                }
                if (level!=previous) {
                    if (key)
                        sub_0406a30(g_15dd3b0,screen,key,level);
                    sub_030f3a0(4);
                }
            } else if (action==5) {
                I32 variant = level;
                U32 key = sub_039eb80(slot,index,variant);
                if (sub_039ea00(key,screen,loadout,slot)) {
                    sub_030f3a0(9);
                    break;
                }
                row = index;
                if (!key || key==0x32db4671) {
                    sub_03a7210((Unk_NetPlayerData*)player(screen),slot,0,loadout);
                    sub_030f3a0(0);
                    mode = 0;
                    break;
                }
                I32 cost = sub_039d830(slot,index,variant);
                if (sub_039df40(screen,slot,index,variant)) {
                    lockedChoice(key);
                    break;
                }
                if (!sub_039e920(screen,loadout,slot,cost)) {
                    sub_030f3a0(9);
                    break;
                }
                if (void* entry=sub_039d460(slot,index,&kind)) {
                    if (U32(variant)<at<U32>(entry,8))
                        sub_0403530(g_15dd368,screen,kind,at<U32>(entry,0),variant,loadout);
                } else if (sub_039d630(slot,index,variant,&key)) {
                    sub_03a7210((Unk_NetPlayerData*)player(screen),slot,key,loadout);
                    I32 field = sub_038a870(slot);
                    if (field>=0)
                        sub_03a7210((Unk_NetPlayerData*)player(screen),field,variant,loadout);
                }
                mode = 0;
                sub_030f3a0(15);
            }
            break;
        case 0x22: {
            row = index;
            I32 n = sub_039dca0(slot,index);
            level = clampIndex(level,n>0 ? n : 1);
            U32 key = sub_039eb80(slot,row,level);
            if (key)
                sub_0406a30(g_15dd3b0,screen,key,level);
            break;
        }
        case 0x23:
            sub_030f3a0(4);
            result = 1;
            break;
        }
        break;
    }
    case 0x9cf0ac36: {
        if (message==0x1d) {
            item->m_tex = {{0},U32(-1)};
            I32 target = index+6;
            U32 key = sub_039d190(target);
            if (auto* data=booster(key)) {
                if (at<U32>(data,0)!=0x32db4671) {
                    item->m_tex = icon(data,sub_039da30(target));
                    item->m_bc = sub_039ce20(key);
                }
            } else if (sub_06be9d0(key)) {
                item->m_tex = sub_039cd90(key);
                item->m_bc = sub_039ce20(key);
            }
            if (sub_0317300(g_158d680)==0x5f9192d5) {
                if (slot!=target)
                    dim(item);
                if (mode)
                    fade(item,0.3f);
            }
        }
        break;
    }
    case 0x9e80f674: {
        if (message==0x1d) {
            item->m_text = nullptr;
            auto* entry = sub_039d460(slot,row,&kind);
            if (entry && at<U32>(entry,0)!=0x32db4671)
                item->m_text = sub_04052b0(g_15dd368,entry,level);
            if (auto* detail=sub_039ed00())
                item->m_text = text(at<U32>(detail,4));
        }
        break;
    }
    case 0xfbaad245: {
        if (message==0x1d) {
            char label[128] = {};
            snprintf(label,sizeof label,"%s %i",text(0x70bc09e8),loadout+1);
            item->m_text = sub_040c0f0(label);
        }
        break;
    }
    case 0xfd9b2f27:
    case 0x32275a04: {
        if (message==0x1d) {
            I32 count;
            item->m_text = nullptr;
            if (void* data=sub_039d4c0(row,&count)) {
                if (id==0x32275a04)
                    item->m_text = text(at<U32>(data,4));
                else if (at<U32>(data,0)!=0x32db4671)
                    item->m_text = sub_04052b0(g_15dd368,data,0);
            }
        }
        break;
    }
    case 0xc07d5c81:
    case 0xa15ffbfa:
    case 0x9ce02816: {
        I32 base = id==0xa15ffbfa ? 2 : id==0x9ce02816 ? 6 : 0;
        U32 count = base==2 ? 4 : base==6 ? 1 : 2;
        I32 target = index+base;
        switch (message) {
        case 0x1d: {
            item->m_text = nullptr;
            U32 key = 0;
            void* data = nullptr;
            if (base==2)
                data = sub_039d280(index);
            else if (base==6) {
                key = sub_039d190(target);
                data = booster(key);
            } else {
                auto* preset = sub_039ccf0();
                key = preset ? sub_039cd50(preset,index) :
                      GetNetWeaponLoadoutSelection(screen,index,loadout).m_weaponId;
            }
            if (data) {
                I32 n = at<I32>(data,8);
                if (U32(n)>=2) {
                    I32 variant = clampIndex(sub_039da30(target),n);
                    item->m_text = sub_031e190("%s %i",text(at<U32>(data,4)),variant+1);
                } else {
                    item->m_text = text(base==6 && at<U32>(data,0)==0x32db4671 ?
                                        0x85f7788a : at<U32>(data,4));
                }
            } else if (base!=2) {
                if (auto* def=sub_06be9d0(key)) {
                    auto* detail = sub_039cea0(key,sub_039da30(target));
                    item->m_text = text(detail && at<U32>(detail,0) ? at<U32>(detail,0) : at<U32>(def,4));
                } else if (base==6) {
                    item->m_text = text(0x85f7788a);
                } else if (key) {
                    RECON_ASSERTF(false,"0",CLIP_FILE,"HandleLoadoutMenuClipData",0x484,
                                  "Invalid weapon loadout choice %s, weapon art def not found","");
                } else {
                    item->m_text = text(index==0 ? 0xcfc274d1 : index==1 ? 0xd2ff2e8a : 0xc63da515);
                }
            }
            if (base==6 && slot==target)
                item->m_textColor.m[6] = 1;
            if (mode)
                fade(item,0.6f);
            break;
        }
        case 0x1e:
            result = !mode;
            break;
        case 0x1f:
            result = 0;
            if (!mode && U32(slot-base)<count) {
                selection = slot-base;
                result = 1;
            }
            break;
        case 0x20:
            if (mode && target==slot)
                result = 1;
            break;
        case 0x21:
            if ((action|1)==5) {
                mode = 1;
                sub_030f3a0(0);
            }
            break;
        case 0x22:
            if (U32(index)<count) {
                slot = target;
                sub_039ec10();
            }
            break;
        }
        break;
    }
    case 0xc5249b48:
    case 0xf89b48a4:
    case 0xa4063c33: {
        if (message==0x1d) {
            I32 base = id==0xc5249b48 ? 2 : id==0xf89b48a4 ? 6 : 0;
            I32 target = index+base;
            item->m_text = nullptr;
            if (U32(index)<(base==2 ? 4u : base==6 ? 1u : 2u)) {
                I32 cost = sub_039db30(screen,loadout,target);
                item->m_text = sub_031e190("%i",cost);
                if (!sub_039e920(screen,loadout,target,cost))
                    red(item);
            }
            if (mode && slot!=target)
                fade(item,0.6f);
        }
        break;
    }
    case 0x460a7013: {
        if (message==0x1d) {
            I32 variant = row==index ? level : 0;
            U32 key = sub_039eb80(slot,index,variant);
            if (sub_039ea00(key,screen,loadout,slot)) {
                item->m_text = text(0xeef4cf63);
                float alpha = item->m_textColor.m[4];
                sub_031aa60(&item->m_textColor,0xff7f7f7f);
                item->m_textColor.m[4] = alpha;
            } else if (sub_039df40(screen,slot,index,variant)) {
                item->m_text = nullptr;
                lockedIcon(item);
            } else if (row!=index && sub_039e210(screen,slot,index)) {
                item->m_text = text(0x09e55b5a);
                auto copy = item->m_textColor;
                item->m_textColor = sub_039ef00(&copy,float(index),1.0f);
            } else {
                I32 cost = sub_039d830(slot,index,variant);
                item->m_text = cost ? sub_031e190("%i",cost) : text(0xc8e5fed6);
                if (!sub_039e920(screen,loadout,slot,cost))
                    red(item);
            }
        }
        break;
    }
    case 0x4c1f0b55:
    case 0x8101ea3f:
    case 0xce56822e:
    case 0x1faf3a1d: {
        sub_039cf20(message,item,id==0x4c1f0b55 ? index : id==0x8101ea3f ? 0 : id==0xce56822e ? 1 : 2);
        return false;
    }
    case 0x870e177a: {
        if (message==0x1d) {
            item->m_text = nullptr;
            bool active, pending;
            if (g_15d1a01) {
                auto* preset = (I32*)sub_039ccf0();
                if (!preset || !*preset)
                    break;
                active = *preset==g_15c1f8c[screen];
                pending = *preset==g_15c1f98[screen];
            } else {
                active = loadout==g_15c1f88[screen] && !g_15c1f8c[screen];
                pending = loadout==g_15c1f94[screen] && !g_15c1f98[screen];
            }
            if (active || pending)
                item->m_text = text(active ? 0xd3059083 : 0x7c60adbd);
        }
        break;
    }
    case 0x8b124337:
    case 0xf77b799d:
    case 0xff3302aa: {
        if (message==0x22) {
            if (id==0x8b124337 && U32(index)<2)
                slot = index;
            else if (id==0xf77b799d && U32(index)<4)
                slot = index+2;
            else if (id==0xff3302aa && !index)
                slot = 6;
        } else if (message==0x21 && action==6) {
            pageAction(0xaabd52f3);
            result = 0;
            sub_030f3a0(2);
        }
        break;
    }
    case 0xf6beb640:
    case 0x0126a42b:
    case 0xf88a23c5:
    case 0x0f1231ae: {
        if (message==0x1d) {
            I32 field = id==0x0126a42b ? 0 : id==0xf88a23c5 ? 1 : id==0xf6beb640 ? 2 : 3;
            if (sub_039eec0(field)<=index)
                tint(item,0.2f,0.2f,0.2f);
        }
        break;
    }
    case 0xaf046860: {
        if (message==0x1d) {
            item->m_text = nullptr;
            U32 page = sub_02f6c20(sub_0309370(g_158d680));
            if (page!=0x839c6fdb && page!=0x81c0f4a8) {
                item->m_text = text(0x52d3e7fb);
                break;
            }
            U32 key;
            if (U32(slot)<=1) {
                auto* preset = sub_039ccf0();
                key = preset ? sub_039cd50(preset,slot) :
                      GetNetWeaponLoadoutSelection(screen,slot,loadout).m_weaponId;
            } else {
                key = sub_039d190(slot);
            }
            I32 variant = sub_039da30(slot);
            if (U32(slot)>1) {
                if (auto* entry=booster(key)) {
                    if (at<U32>(entry,0)!=0x32db4671)
                        item->m_text = sub_04052b0(g_15dd368,entry,variant);
                    break;
                }
            }
            if (auto* data=sub_039cea0(key,variant))
                item->m_text = text(at<U32>(data,4));
        }
        break;
    }
    case 0xb5520401:
    case 0x0211bd95:
    case 0x59b0615f:
    case 0xeef3d8cb: {
        if (message==0x1a) {
            I32 field = id==0xeef3d8cb ? 0 : id==0xb5520401 ? 1 : id==0x59b0615f ? 2 : 3;
            result = !sub_039df40(screen,slot,row,level) && sub_039ee40()>field;
        }
        break;
    }
    case 0x2e3a42b4: {
        if (message==0x1d) {
            sub_039eb80(slot,row,index);
            if (sub_039e0b0(screen,slot,row,index))
                pulse(item,index);
            else {
                I32 cost = sub_039d830(slot,row,index);
                item->m_text = sub_031e190("%i",cost);
                if (!sub_039e920(screen,loadout,slot,cost))
                    red(item);
            }
        }
        break;
    }
    case 0xa07e413c: {
        if (message==0x1a) {
            result = 0;
            if (level==index && mode==1 && sub_039dca0(slot,row)>=2)
                result = 1;
        }
        break;
    }
    case 0x03d36d30: {
        if (message==0x1d) {
            I32 count;
            void* entry = sub_039d4c0(index,&count);
            item->m_text = index>0 && entry ? sub_031e190("x%i",count) : sub_031e190("");
        }
        break;
    }
    case 0xd99c2fba:
    case 0xadbd6e27:
    case 0xa5f51510: {
        if (message==0x1d)
            item->m_c1 = -1;
        else if (message==0x1a)
            result = mode==1 && slot==selection+(id==0xd99c2fba ? 0 : id==0xadbd6e27 ? 6 : 2);
        break;
    }
    case 0xda4007bd: {
        switch (message) {
        case 0x1d: {
            item->m_text = nullptr;
            I32 count;
            if (auto* data=sub_039d4c0(index,&count))
                item->m_text = text(at<U32>(data,4));
            break;
        }
        case 0x1e:
        case 0x1f:
            result = 1;
            break;
        case 0x21:
            if (action==5) {
                I32 count;
                auto* entry = sub_039d4c0(index,&count);
                g_15c3823 = 1;
                if (entry && at<U32>(entry,0) && at<U32>(entry,0)!=0x32db4671)
                    sub_0405470(g_15dd368,at<U32>(entry,0));
                sub_030f3a0(0);
            }
            break;
        case 0x22:
            row = index;
            break;
        }
        break;
    }
    case 0x538519e8: {
        if (message==0x1d || message==0x1a) {
            if (message==0x1d)
                item->m_text = nullptr;
            else
                result = 0;
            if (!sub_039df40(screen,slot,row,level))
                break;
            U32 key = sub_039eb80(slot,row,level);
            auto* entry = sub_0407390(g_15dd3b0,screen,key,level);
            if (entry && at<I32>(entry,0)==6) {
                if (message==0x1a)
                    result = 1;
                else {
                    I32 goal = at<I32>(entry,8);
                    I32 value = sub_039cb70(g_159b218);
                    item->m_text = number(0xb0d36052,value<0 ? 0 : value,goal<0 ? 0 : goal);
                    item->m_textColor.m[6] = 1;
                }
            }
        }
        break;
    }
    case 0x860bc4cf: {
        if (message==0x1d) {
            item->m_text = nullptr;
            static I32 previous = I32(0xc0000000), start = I32(0xc0000000);
            I32 now = frame();
            if (float(now-previous)/300.0f>1)
                start = now;
            previous = now;
            I32 bonus = sub_039e710(screen);
            if (bonus<=0)
                break;
            float elapsed = float(now-start)/300.0f;
            if (elapsed>=3.0f) {
                sub_039e840(screen);
                break;
            }
            float base[4] = {0.5f,0.5f,0.5f,0};
            if (auto* params=(Unk_Vec4f*)setting(0xd9a13c8e))
                _mm_storeu_ps(base,sub_0337670(*params).m);
            char label[128];
            snprintf(label,sizeof label,"+%i %s",bonus,text(0xf82d5730));
            item->m_text = sub_031e190("%s",label);
            float intro = saturate((elapsed-0.5f)*2);
            intro *= intro;
            float outro = saturate((3.0f-elapsed)/0.3f);
            float weight = _FSin(saturate((elapsed-2.0f)*2)*3.14159265358979323846f,0);
            auto& x = item->m_textColor;
            x.m[4] *= intro*outro;
            for (I32 i=0; i<3; ++i)
                x.m[i+1] = (1-weight)*base[i]+weight;
            x.m[0] *= weight*1.1f+(1-weight);
            x.m[8] += (1-intro)*-100.0f;
            at<I32>(item,0x94) = 1;
        }
        break;
    }
    case 0x8684d360: {
        if (message==0x1d) {
            item->m_text = nullptr;
            if (auto* entry=sub_039d280(index))
                item->m_text = sub_04052b0(g_15dd368,entry,0);
        }
        break;
    }
    case 0xef14eb69:
    case 0xa0438378:
    case 0x3eed535a:
    case 0x71ba3b4b: {
        if (message==0x1d) {
            I32 field = id==0x71ba3b4b ? 0 : id==0x3eed535a ? 1 : id==0xef14eb69 ? 2 : 3;
            item->m_text = sub_039ee60(field);
        }
        break;
    }
    case 0xf517e269: {
        if (message==0x1d)
            item->m_text = text(0xdcea0532);
        break;
    }
    case 0xa6ada80f:
    case 0x4ecaf5b6: {
        if (message==0x1d) {
            I32 count;
            if (auto* entry=sub_039d4c0(id==0xa6ada80f ? row : index,&count))
                item->m_tex = icon(entry,0);
        }
        break;
    }
    case 0xab9fb7ee: {
        if (message==0x1b)
            result = sub_039d3e0();
        break;
    }
    case 0x249f163b: {
        if (message==0x1b)
            result = 4;
        else if (message==0x1c) {
            if (sub_0304270() && at<U32>(sub_0304270(),16)==0xf3ad802c)
                result = 1;
            else {
                auto* entry = sub_039d280(index);
                result = entry && at<U32>(entry,0)!=0x32db4671;
            }
        }
        break;
    }
    case 0x2dd12ce5:
    case 0xb6fbe2aa:
    case 0xdecbd00d: {
        if (message==0x1d) {
            item->m_tex = {{0},U32(-1)};
            I32 target = id==0xb6fbe2aa ? index : row;
            I32 variant = id==0xdecbd00d ? index : target==row ? level : 0;
            U32 key = 0;
            if (id==0xdecbd00d && sub_039df40(screen,slot,target,variant)) {
                lockedIcon(item);
            } else if (auto* data=sub_039d460(slot,target,&kind)) {
                item->m_tex = icon(data,variant);
                if (slot==6)
                    item->m_bc = sub_039ce20(at<U32>(data,0));
            } else if (sub_039d630(slot,target,variant,&key)) {
                auto* detail = id==0xdecbd00d ? (U8*)sub_039cea0(key,variant) : nullptr;
                if (detail && at<U32>(detail,0x20) && sub_0af6920(sub_0af6800(detail+0x20)))
                    item->m_tex = sub_0af6800(detail+0x20);
                else
                    item->m_tex = sub_039cd90(key);
                item->m_bc = sub_039ce20(key);
            } else {
                item->m_tex = sub_039cd90(0);
            }
            if (id==0xb6fbe2aa && (mode!=1 || row!=index))
                dim(item);
            if (id==0xdecbd00d && level==index)
                tint(item,1,1,1);
        }
        break;
    }
    case 0x9fa3d5e2: {
        if (message==0x1d) {
            item->m_text = nullptr;
            if (U32(slot)-2<4) {
                char label[128];
                sub_0be5380(&g_1a89460,label,sizeof label,0x4b7f3b57,slot-1,0);
                item->m_text = sub_031e190("%s",label);
            } else if (slot==0 || slot==1 || slot==6) {
                item->m_text = text(slot==0 ? 0xa543f673 : slot==1 ? 0xb87eac28 : 0x65861517);
            }
        }
        break;
    }
    case 0xc6dcab75: {
        if (message==0x1d) {
            item->m_tex = {{0},U32(-1)};
            if (auto* data=sub_039d280(index))
                item->m_tex = icon(data,sub_039da30(index+2));
            if (sub_0317300(g_158d680)==0x5f9192d5) {
                if (slot!=index+2)
                    for (I32 i=1; i<=3; ++i)
                        item->m_color.m[i] *= 0.5f;
                if (mode)
                    fade(item,0.3f);
            }
        }
        break;
    }
    case 0x4fd63562: {
        if (message==0x1b) {
            I32 n;
            if (auto* data=sub_039d460(slot,row,&kind))
                n = at<I32>(data,8);
            else if (auto* entry=sub_039d570(slot,row))
                n = entry->count;
            else
                break;
            result = n>0 ? n : 1;
        }
        break;
    }
    case 0x9bfc38c9: {
        if (message==0x1d) {
            item->m_text = nullptr;
            if (at<I32>(g_15d5d40,0x57a8)==3) {
                U32 key = sub_039d190(index+6);
                if (index<-4 || index>0)
                    break;
                U32 active = sub_0402c90(g_15dd368,screen,index ? index+4 : 6,-1);
                if (active && active!=0x32db4671 && active!=key)
                    item->m_text = text(0xf3ce71bd);
            }
        }
        break;
    }
    case 0xb95bdeee: {
        if (message==0x1d) {
            item->m_text = nullptr;
            U32 key = 0;
            if (void* data=sub_039d460(slot,row,&kind)) {
                I32 n = at<I32>(data,8);
                if (slot==6 && at<U32>(data,0)==0x32db4671)
                    item->m_text = text(0x85f7788a);
                else if (n>1)
                    item->m_text = sub_031e190("%s %i",text(at<U32>(data,4)),clampIndex(level,n)+1);
                else
                    item->m_text = text(at<U32>(data,4));
            } else if (auto* def=sub_039d630(slot,row,level,&key)) {
                auto* data = sub_039cea0(key,level);
                item->m_text = text(data && at<U32>(data,0) ? at<U32>(data,0) : at<U32>(def,4));
            } else {
                item->m_text = text(slot==6 ? 0x85f7788a : slot==1 ? 0xd2ff2e8a :
                                    slot==0 ? 0xcfc274d1 : 0xc63da515);
            }
        }
        break;
    }
    case 0x3538bb5f: {
        if (message==0x1b)
            result = sub_039d380(slot);
        break;
    }
    case 0xdd20be5c: {
        if (message==0x1d) {
            if (sub_039df40(screen,slot,row,level)) {
                item->m_text = text(sub_039dda0(screen,slot,row,level) ? 0xe840d8b0 : 0x1aea47c4);
                sub_031aa60(&item->m_textColor,0xff7f7f7f);
            } else {
                I32 cost = sub_039d830(slot,row,level);
                item->m_text = cost==0 ? text(0xc8e5fed6) : cost==1 ? text(0x7e3ff3b9) :
                               number(0xaf6dc114,cost,0);
                if (!sub_039e920(screen,loadout,slot,cost))
                    red(item);
            }
        }
        break;
    }
    case 0x706595a8: {
        if (message==0x1d) {
            I32 left = sub_039e860(screen,loadout);
            I32 total = sub_039e4e0();
            I32 bonus = sub_039e710(screen);
            char label[128];
            sub_0be5380(&g_1a89460,label,sizeof label,0xcdbefdd6,left-bonus,total-bonus);
            item->m_text = sub_031e190("%s",label);
            if (left==bonus)
                red(item);
        }
        break;
    }
    default:
        return false;
    }
    return true;
}

// @func 0x003a40a0
void sub_03a40a0(U32 event,Unk_MenuDrawItem* item,I32 index,I32 action,I64* result)
{
    auto* vote = g_15c34c8;
    I32& winner = at<I32>(vote,0x24);
    switch (event) {
    case 0x1a:
        *result = !vote[0] ? 0 : winner==-1 ? 1 : -1;
        return;
    case 0x1e:
        *result = winner==-1 && vote[0];
        return;
    case 0x21:
        if (action==5 && vote[0] && U32(at<I32>(vote,4))>1) {
            sub_03c8360((Unk_Matchmaking::Vote*)vote,index);
            sub_030f3a0(0);
        }
        return;
    case 0x1d:
        break;
    default:
        return;
    }
    item->m_text = nullptr;
    item->m_tex = {{0},U32(-1)};
    if (!vote[0])
        return;
    auto* row = sub_03fb220(g_15d5d40,at<I16>(vote,index ? 12 : 8));
    if (!row)
        return;
    auto* map = sub_03ee650(g_15d5d40,at<U32>(row,4));
    if (!map)
        return;
    item->m_30 = U64(g_16e6300.sub_0994640(at<const char*>(map,16)));
    if (!item->m_30)
        return;
    item->m_text = sub_0be50f0(&g_1a89460,map[1]);
    item->m_tex = sub_0af54e0(0xf518a1aa,0);
    static bool showing;
    static I32 start = I32(0xc0000000);
    if (winner==-1) {
        showing = false;
        return;
    }
    I32 now = frame();
    if (!showing) {
        start = now;
        showing = true;
    }
    auto* win = (float*)setting(index ? 0xb444b265 : 0xf3b37ca4);
    auto* lose = (float*)setting(index ? 0xd863832e : 0xf7d43c14);
    if (!win || !lose)
        return;
    float t = float(now-start)/300.0f;
    float* dst = index==winner ? win : lose;
    if (index!=winner)
        item->m_text = nullptr;
    item->m_rect = sub_0304310(item->m_rect,Unk_MenuRect(dst[0],dst[1],dst[2],dst[3]),saturate(t+t));
    if (index==winner)
        sub_031aa60(&item->m_color,0xffffffff);
    if (item->m_rect.w<=1 || item->m_rect.h<=1) {
        item->m_text = nullptr;
        item->m_tex = {{0},U32(-1)};
        item->m_30 = 0;
    }
}

// @func 0x003a4450
void sub_03a4450()
{
    g_159b6c0 = 0;
}

// @func 0x003a4460
void sub_03a4460(const char* text,Unk_NotificationCallback callback,I32 index)
{
    I32 slot;
    if (g_159b6c0>=8) {
        slot = g_159b6c4;
        g_159b6c4 = (g_159b6c4+1)%8;
    } else {
        slot = (g_159b6c4+g_159b6c0++)%8;
    }
    auto& message = g_159b6d0[slot];
    if (text)
        strncpy(message.text,text,sizeof message.text);
    else
        message.text[0] = 0;
    message.getIcon = callback;
    message.index = index;
    if (g_159b6c0==1)
        g_151dc10 = frame();
}

// @func 0x003a4520
float sub_03a4520()
{
    if (g_159b6c0<=0)
        return 0;
    float t = float(frame()-g_151dc10)/300.0f;
    float fade;
    if (t<0.2f)
        fade = saturate(t/0.2f);
    else if (t<4.2f)
        return 1;
    else if (t>4.4f)
        return 0;
    else
        fade = 1.0f-saturate((t-0.2f-4.0f)/0.2f);
    return _FSin(fade*1.57079632679489661923f,0);
}

// @func 0x003a4600
Unk_HudVec2 sub_03a4600()
{
    auto* offset = (float*)setting(0x1108820c);
    if (!offset)
        return {};
    float amount = 1.0f-sub_03a4520();
    return {amount*offset[0],amount*offset[1]};
}

// @func 0x003a4730
const char* sub_03a4730()
{
    return g_159b6c0>0 ? g_159b6d0[g_159b6c4].text : nullptr;
}

// @func 0x003a4760
U64 sub_03a4760()
{
    if (g_159b6c0>0) {
        auto& message = g_159b6d0[g_159b6c4];
        if (message.getIcon)
            return message.getIcon(message.index);
    }
    return 0;
}

// @func 0x003a47a0
void sub_03a47a0()
{
    if (g_159b6c0>0) {
        I32 now = frame();
        if (float(now-g_151dc10)/300.0f>4.4f) {
            --g_159b6c0;
            g_151dc10 = now;
            g_159b6c4 = (g_159b6c4+1)%8;
        }
    }
}

// @func 0x003a4810
bool sub_03a4810(void* event,Unk_MenuDrawItem* item)
{
    U32 id = at<U32>(event,0x40);
    if (id!=0x8aa31d9b && id!=0x64137d5d && id!=0x6db9bb72)
        return false;
    switch (at<U32>(event,0)) {
    case 0x1a:
        at<U64>(event,8) = g_159b6c0>0;
        break;
    case 0x1d: {
        if (id==0x8aa31d9b) {
            item->m_30 = sub_03a4760();
            item->m_tex = item->m_30 ? sub_0af54e0(0xf518a1aa,0) : Unk_HudTexRef{{0},U32(-1)};
        } else if (id==0x64137d5d) {
            item->m_text = sub_03a4730();
        }
        auto shift = sub_03a4600();
        item->m_rect.x += shift.x;
        item->m_rect.y += shift.y;
        if (id==0x64137d5d) {
            if (!sub_03a4760()) {
                item->m_rect.x -= 60;
                item->m_rect.w += 60;
            }
            sub_03a47a0();
        }
        break;
    }
    }
    return true;
}

// @func 0x003a4d10
I32 sub_03a4d10()
{
    auto* host = &g_15d1a58;
    if (!host->Num())
        host->Refresh();
    return host->m_gameTypeInfos[host->GetGameTypeIndex()].m_numMapInfos;
}

// @func 0x003a4d50
const U32* sub_03a4d50(I32 index)
{
    auto* host = &g_15d1a58;
    if (!host->Num())
        host->Refresh();
    I32 type = host->GetGameTypeIndex();
    if (index<0 || index>=host->m_gameTypeInfos[type].m_numMapInfos)
        return nullptr;
    return host->m_gameTypeInfos[type].m_mapInfos[index].m_pMap;
}

// @func 0x003a4dc0
void sub_03a4dc0(void* event)
{
    U32 message = at<U32>(event,0);
    I64& result = at<I64>(event,8);
    auto* item = message==0x1d ? (Unk_MenuDrawItem*)result : nullptr;
    I32 index = item ? item->m_index : at<I32>(event,0x64);
    I32 action = message==0x21 ? I32(result) : -1;
    if (sub_039f070(event,item,index,action) || sub_03a4810(event,item))
        return;
    U32 id = at<U32>(event,0x40);
    switch (id) {
    case 0xc194fdaf:
    case 0xc555e018:
        sub_03a40a0(message,item,id==0xc194fdaf,action,&result);
        return;
    case 0x4f51b708:
    case 0x0006df19:
        result = g_15c34c8[0] ? at<I32>(g_15c34c8,id==0x4f51b708 ? 0x14 : 0x10) : 0;
        return;
    case 0xd1832f04:
        if (message==0x1a)
            result = at<I32>(g_15d5d40,0x57a8)!=3;
        return;
    case 0x63091cd0:
        if (message==0x1a)
            result = !sub_09a0b70(&g_151c030) && I32(g_151c030.sub_09a0910())>1;
        return;
    case 0x3edac681:
        if (message==0x1b) {
            result = sub_03a4d10();
        } else if (message==0x22) {
            if (index>=0 && index<sub_03a4d10())
                g_159bb50 = index;
        } else if (message==0x1f) {
            result = 0;
            if (auto* current=sub_03fafe0(g_15d5d40))
                for (I32 i=sub_03a4d10()-1; i>=0; --i)
                    if (sub_03a4d50(i)==current) {
                        result = 1;
                        at<I32>(event,0x64) = i;
                        break;
                    }
        } else if (index>=0 && action==5 && message==0x21 && index<sub_03a4d10()) {
            if (auto* map=sub_03a4d50(index))
                selectMap(map,index);
        }
        return;
    }
    if (message!=0x1d)
        return;
    switch (id) {
    case 0x9ca0c718:
        item->m_tex = {{0},U32(-1)};
        if (auto* tip=sub_040e750(nullptr))
            image(item,at<const char*>(tip,0));
        break;
    case 0x92f1e436: {
        Unk_NetTip* info;
        item->m_text = nullptr;
        auto* tip = sub_040e750(&info);
        if (tip && g_16e6300.sub_0994640(at<const char*>(tip,0)))
            item->m_text = text(at<U32>(info,0));
        break;
    }
    case 0xdc2c367a:
        item->m_text = nullptr;
        if (auto* tip=sub_040e750(nullptr))
            item->m_text = text(at<U32>(tip,8));
        item->m_textColor.m[4] *= saturate(sub_040e720()/0.3f);
        break;
    case 0xfbc90452: {
        float begin = g_15c37ac;
        float end = g_15c37a8+sub_03c6410();
        U64 ticks = __builtin_ia32_rdtsc()-g_1b76778;
        float elapsed = float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
        float t = end>begin ? saturate((elapsed-begin)/(end-begin)) : 1;
        item->m_rect.w *= 1-t;
        break;
    }
    case 0x92cd0ea9:
    case 0x6dfe133f:
    case 0x71b745a1: {
        item->m_text = nullptr;
        auto* map = id==0x71b745a1 ? currentMap() : sub_03a4d50(id==0x92cd0ea9 ? index : g_159bb50);
        if (map)
            item->m_text = text(map[1]);
        break;
    }
    case 0x0647fca2:
    case 0x0fb26588:
    case 0x3ff9bb9c: {
        item->m_tex = {{0},U32(-1)};
        auto* map = id==0x3ff9bb9c ? currentMap() : sub_03a4d50(id==0x0647fca2 ? index : g_159bb50);
        if (map)
            image(item,at<const char*>(map,16));
        break;
    }
    case 0x8ca86c0a:
        item->m_text = nullptr;
        if (at<U32>(g_15dee08,0x4a8)-1<=1) {
            auto* rules = sub_03fc230(g_15d5d40,sub_03ed940(g_15d5d40));
            item->m_text = text(at<U32>(rules,0));
        }
        break;
    case 0x85d5f189:
        item->m_text = text(id);
        break;
    case 0x30735d1a:
        item->m_text = nullptr;
        if (at<I32>(g_15dee08,0x138)==1) {
            if (sub_0418430(g_15dee08))
                item->m_text = text(0xb3911b0d);
            else if (sub_03afd20()==0x12)
                item->m_text = text(0x41e38e16);
            else {
                auto* list = (const List*)LookupPointer(0xb25ab071);
                item->m_text = text(at<U32>(list->data,0x14*clampIndex(g_15c3814,list->count)+12));
            }
        }
        break;
    }
}
