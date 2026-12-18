// TU 420, 23 functions from 0x3e3480 through 0x3e6600.
// No source path recovered. Network appearance and emblem menu callbacks (inferred).
#include "unk/tu_0420.h"
using namespace Unk_CustomMenu;

// Q14: Reset the texture fields in order, then copy tint and alpha together for the final paired store.
static inline void plainIcon(Row* r, I32 kind)
{
    r->kind = kind;
    r->texture = nullptr;
    r->param = 0;
    r->tableLo = r->tableHi = 0;
    r->texIndex = ~0u;
    r->extra = 0;
    struct IconStyle { U32 tint; float alpha; };
    const IconStyle style{~0u, 1.0f};
    __builtin_memcpy(reinterpret_cast<U8*>(r) + __builtin_offsetof(Row, tint), &style, sizeof(style));
}

// @func 0x003e3480
const char* sub_03e3480(U32 id)
{
    auto data=unlock(id);
    if (!data) return "";
    auto requirement=at<void*>(at<void*>(data,0x18),8);
    I32 n=at<I32>(requirement,8),a=n,b=0;
    U32 key;
    switch (at<I32>(requirement,0)) {
    case 1: return sub_031e190("%s%d",label(0x204bac9d),n);
    case 4: return label(0x373cbb9b);
    case 5:
        key=0x944630f1;
        if (!(n%7)) { key=0xaff91d17; a=n/7; }
        break;
    case 6:
        a=(I32)sub_039cb70(g_159b218);
        if (a<0) a=0;
        b=n; key=0xb0d36052; break;
    case 7: a=n/7+1; b=n%7+1; key=0x64dcfb9e; break;
    case 8: key=0x297c2bb8; break;
    case 9: key=0x6fcd1cbd; break;
    default: return label(0xecf338f6);
    }
    char buf[128];
    sub_0be5380(&g_1a89460,buf,sizeof buf,key,a,b);
    return sub_031e190("%s",buf);
}

// @func 0x003e36c0
void sub_03e36c0(Row* r)
{
    auto p=g_15d38c0;
    I32 slot=screen();
    auto type=[&]() { return sub_03e8800(p,slot,r->index); };
    switch (r->op) {
    case 2:
        if (!r->label) r->text=label(type()->unlock);
        else if (r->label==4) {
            if (auto t=type()) r->text=sub_03e3480(t->unlock);
        } else if (r->label==8) r->text=sub_031e190("%s|@Cff00ff00|$%s",label(0xba6d58f7),"");
        break;
    case 4:
        if (!r->icon) {
            auto t=type();
            if (!t) return;
            I32 status=state(slot,t->unlock);
            if (status==1) material(r,0xb2861d7e);
            else if (!status && (sub_0406d00(g_15dd3b0,slot,t->unlock,0) || sub_0407150(g_15dd3b0,slot,t)))
                icon(r,50);
        }
        break;
    case 5: r->index=(I32)sub_03e9f30(p); break;
    case 6: r->index=(I32)(sub_03e87f0(p)-1); break;
    case 7: r->index=0; break;
    case 10: sub_03eab30(p,r->index!=0); sub_03e9ec0(p); break;
    case 11:
        if (r->option==0xa1443de7)
            if (auto t=type()) r->flag=!sub_0406250(g_15dd3b0,slot,t->unlock,0);
        break;
    case 23:
        if (r->context) {
            auto t=sub_03e8800(p,slot,r->selected);
            if (t && !state(slot,t->unlock)) {
                g_15d1a18=0;
                sub_03ea8d0(p);
                sub_030e8b0(g_158d680,0xbdd724,0,0);
            }
        }
        break;
    case 24:
        if (r->context) {
            sub_03eab30(p,toggle(r,0));
            sub_03e8410(p);
            sub_03e9ec0(p);
        }
    }
}

// @func 0x003e3a40
void sub_03e3a40(Row* r)
{
    auto list=(const Types*)LookupPointer(0xbd3bb3b9);
    auto p=g_15d38c0;
    I32 i=selectedType(screen(),at<I32>(p,0x2304),list);
    auto variants=[&]() { return list->m_items[i].groups[0]; };
    switch (r->op) {
    case 1: if (variants()->m_count<=1) r->text=""; break;
    case 2:
        if (!r->label) r->text=label(at<U32>(parts(variants()->m_items[r->index])->m_items,0));
        break;
    case 5: r->index=(I32)sub_03ea4d0(p,1); break;
    case 6: r->index=variants()->m_count-1LL; break;
    case 7: r->index=0; break;
    case 10: sub_03ea4c0(p,1,r->index); sub_03e9ec0(p); break;
    case 23: if (r->context) confirm(); break;
    case 24:
        if (r->context) {
            sub_03eace0(p,toggle(r,r->category));
            if (!r->flag) sub_03eac00(p);
        } else if (r->flag) g_15d1a28=1;
    }
}

// @func 0x003e3c80
void sub_03e3c80(Row* r)
{
    auto p=g_15d38c0;
    I32 slot=screen();
    auto list=(const Types*)LookupPointer(0xbd3bb3b9);
    I32 i=sub_03e8170(p,screen(),at<I32>(p,0x2304));
    if (i>list->m_count) i=0;
    I32 c=r->category;
    if (c<2 || c>4) return;
    auto group=list->m_items[i].groups[c==4 ? 4 : c-1];
    if (!group) return;
    U32 key=group->m_items[0];
    auto choices=parts(key);
    auto id=[&](I64 n) { return at<U32>(&choices->m_items[n],0); };
    if (r->context==0x6d426f4c) {
        if (r->op==11) r->flag=8;
        if (r->op==6) r->index=state(slot,id((I32)sub_03ea4d0(p,c)))==1 ? 0 : -1;
        return;
    }
    switch (r->op) {
    case 1: if (!choices->m_count) r->text=""; break;
    case 2:
        if (!r->label) r->text=label(id(r->index));
        else if (r->label==4) r->text=sub_03e3480(id(r->index));
        break;
    case 4:
        if (!r->icon) showLock(r,id(r->index),slot);
        else if (r->icon==0x3ba253e5 && sub_0407300(g_15dd3b0,screen(),key)) icon(r,50);
        break;
    case 5: r->index=(I32)sub_03ea4d0(p,c); break;
    case 6: r->index=choices->m_count-1LL; break;
    case 7: r->index=0; break;
    case 9:
        slot=screen();
        sub_0406a30(g_15dd3b0,slot,id((I32)sub_03ea4d0(p,c)),0);
        sub_03e8410(p);
        break;
    case 10: sub_03ea4c0(p,c,r->index); sub_03e9ec0(p); break;
    case 11:
        if (r->option==0xa1443de7) r->flag=!sub_0406250(g_15dd3b0,slot,id(r->index),0);
        break;
    case 23:
        if (r->context) {
            U32 selected=id(r->selected);
            switch (state(slot,selected)) {
            case 0: confirm(); break;
            case 1: store(selected); break;
            }
        }
        break;
    case 24:
        if (r->context) {
            if (c==4) {
                sub_03eada0(p,r->flag!=0);
                p[0x2411]=1;
            }
            sub_03eace0(p,r->flag!=0);
        } else if (r->flag) g_15d1a28=c;
    }
}

// @func 0x003e4270
void sub_03e4270(Row* r)
{
    auto list=(const Types*)LookupPointer(0xbd3bb3b9);
    auto p=g_15d38c0;
    I32 i=sub_03e8170(p,screen(),at<I32>(p,0x2304));
    auto e=list->m_items+(i>=list->m_count ? 0 : i);
    if (!e) return;
    auto voices=at<void*>(e,0x38);
    if (!voices || !at<U32>(voices,8)) {
        if (r->op==1) r->text="";
        return;
    }
    auto voice=[&]() { return at<U8*>(voices,0)+24*r->index; };
    switch (r->op) {
    case 2: if (!r->label) r->text=label(at<U32>(voice(),0)); break;
    case 5: r->index=(I32)sub_03ea4d0(p,7); break;
    case 6: r->index=at<U32>(voices,8)-1u; break;
    case 10: {
        sub_03ea4c0(p,7,r->index);
        auto actor=sub_0373cb0(g_15965c0);
        if (!actor) return;
        auto sender=GetContextProcess();
        Unk_BoxedValue result,args[4]={};
        sub_0a71ca0(&result,sender?sender->m_pHandle:nullptr,sender?sender->field_8c:0,
                    0x6f437411,actor->m_pHandle,actor->field_8c,args,args+1,args+2,args+3);
        auto audio=[&]() { return vslot<void*(*)(Process*)>(actor,0x370)(actor); };
        auto a=audio();
        vslot<void(*)(void*,U32)>(a,0x40)(a,at<U32>(voice(),0x10));
        a=audio();
        vslot<void(*)(void*,U32,I32,I64,I32)>(a,0xb0)(a,0x7c795795,0,-1,0);
        break;
    }
    case 23: if (r->context) confirm(); break;
    case 24:
        if (r->context) setFocus(r,2);
        else g_15d1a28=7;
    }
}

// @func 0x003e4540
void sub_03e4540(Row* r)
{
    auto category=[&]() { return r->context==4 ? 1 : r->context+2; };
    switch (r->op) {
    case 23: sub_030e8b0(g_158d680,0xcbe59a09,0,0); return;
    case 24:
        if (r->flag) sub_031c0a0(g_158d680+0x10,category());
        g_15d1a28=category();
        return;
    case 4:
        if (r->icon!=0x7782c9f4) return;
        icon(r,30);
        break;
    case 1: break;
    default: return;
    }
    Desc d;
    auto p=g_15d38c0;
    I32 team=at<I32>(p,0x2304);
    I32 type=sub_03e8170(p,screen(),team);
    sub_03e8200(&d,p,type,team);
    auto part=GetPart(p,type,d.index[1],r->context,r->context==4 ? 0 : d.index[category()],false);
    if (r->op==1) {
        r->text=part && part->m_tintId ? label(0xb95141c3) : "";
    } else if (part && part->m_tintId) {
        I32 index=d.tint[category()];
        auto palette=colors(part->m_tintId);
        if (palette && index<palette->m_count) r->tint=palette->m_items[index].rgb();
    }
}

// @func 0x003e4820
void sub_03e4820(Row* r)
{
    auto p=g_15d38c0;
    Desc d=at<Desc>(p,0x2310);
    I32 c=g_15d1a28;
    auto part=GetPart(p,d.index[0],d.index[1],c-2,d.index[c],false);
    auto palette=part ? colors(part->m_tintId) : nullptr;
    if (!palette) {
        if (r->op==9) sub_03095f0(g_158d680);
        return;
    }
    I32 count=palette->m_count;
    switch (r->op) {
    case 2: if (!r->label) r->text=""; break;
    case 4: if (!r->icon) icon(r,30,nullptr,palette->m_items[r->index].rgb()); break;
    case 5: r->index=g_15d1a30; break;
    case 6: r->index=count-1LL; break;
    case 9: sub_03e8410(p); break;
    case 10:
        d.tint[c]=palette->m_items[r->index].rgb();
        g_15d1a30=r->index;
        sub_03ea4a0(p,&d);
        break;
    case 13: r->width=96; r->height=48; break;
    case 18: r->index=count<8?count:8; break;
    case 23:
        sub_03ea9a0(p);
        sub_030fcc0(g_158d680,false);
        break;
    case 24:
        if (r->flag) {
            g_15d1a30=0;
            auto channels=(U8*)&d.tint[c];
            for (I32 i=0;i<count;++i) {
                auto& col=palette->m_items[i];
                if (I32(col.x*255)==channels[1] && I32(col.y*255)==channels[2] &&
                    I32(col.z*255)==channels[3]) g_15d1a30=i;
            }
        }
        setFocus(r,c);
    }
}

// @func 0x003e4ad0
void sub_03e4ad0(Row* r)
{
    I32 slot=g_1590210;
    auto id=[&](I64 n){ return g_15d1a38->m_items[n].id; };
    if (r->op==9) {
        g_15d1a38=(const Unk_DcList<Animation>*)sub_0bc4d50(0xb2b6e512,0x4240ef2e,nullptr);
        if (g_15d1a38) sub_0406a30(g_15dd3b0,slot,id(g_15d1a40),0);
        return;
    }
    if (!g_15d1a38) return;
    auto current=[&]()->U32& { return at<U32>(save(slot),0x308); };
    switch (r->op) {
    case 1: if (!g_15d1a38->m_count) r->text=""; break;
    case 2:
        if (!r->label) r->text=label(g_15d1a38->m_items[r->index].label);
        else if (r->label==4) r->text=sub_03e3480(id(r->index));
        break;
    case 4:
        if (r->icon==0x3ba253e5 && sub_0406fa0(g_15dd3b0,screen(),4,-1,-1)) icon(r,50);
        if (!r->icon) {
            U32 selected=current();
            if (id(r->index)==selected) {
                auto ref=sub_0af54e0(0xb8faf0d8,1);
                icon(r,5);
                r->tableLo=ref.m_words[0]; r->tableHi=ref.m_words[1]; r->texIndex=ref.m_index;
            } else showLock(r,id(r->index),slot);
        }
        break;
    case 5: r->index=g_15d1a40; break;
    case 6: r->index=U32(g_15d1a38->m_count)-1; break;
    case 10:
        g_15d1a40=r->index;
        if (id(r->index) && id(r->index)!=0xe69839d) sub_0372f40(g_15965c0,id(r->index));
        break;
    case 11:
        if (r->option==0xa1443de7) r->flag=!sub_0406250(g_15dd3b0,slot,id(r->index),0);
        break;
    case 23:
        if (r->context) {
            if (sub_0406250(g_15dd3b0,slot,id(r->selected),0)) {
                U32 value=id(r->selected);
                current()=value;
                sub_030fcc0(g_1590218,false);
            } else if (I32(g_151c030.sub_09a0c60())<=1 && !sub_03c1860())
                store(id(r->selected),true);
        }
        break;
    case 24: {
        U32 value=current();
        g_15d1a40=0;
        for (U32 i=0;i<U32(g_15d1a38->m_count);++i)
            if (id(i)==value) { g_15d1a40=i; break; }
    }
    }
}

// @func 0x003e5010
void sub_03e5010(Row* r)
{
    auto p=g_1598730;
    switch (r->op) {
    case 2: {
        static const U32 keys[]={0x6eb2540b,0x70f5040e,0x79773f60,0x743419b9};
        if (!r->label && U64(r->index)<4) r->text=label(keys[r->index]);
        break;
    }
    case 4:
        if (!r->icon) {
            image(r,sub_037f450(p,r->index));
            r->tint=sub_037f4f0(p,r->index)|0xff000000;
        }
        break;
    case 5: r->index=layerIndex(); break;
    case 6: r->index=3; break;
    case 7: r->index=0; break;
    case 9: {
        sub_037fcb0(p);
        if (sub_03170c0(g_158d680)) return;
        if (sub_0314900(g_158d680,true,0,nullptr)==8) {
            sub_030e8b0(g_158d680,0x6f6a9010,0,0);
            return;
        }
        Unk_JoypadVec2 stick;
        auto input=pad();
        sub_0a457c0(input,&stick,1,0.2f,1);
        if (at<float>(input,0xb0)) sub_0380080(p,at<float>(input,0xb0),0);
        else if (at<float>(input,0xb4)) sub_0380080(p,-at<float>(input,0xb4),0);
        sub_0380080(p,0,-stick.y);
        if (at<float>(input,0xb8)) sub_0380130(p,-at<float>(input,0xb8));
        else if (at<float>(input,0xbc)) sub_0380130(p,at<float>(input,0xbc));
        break;
    }
    case 10: layerIndex()=r->index; break;
    case 23:
        layerIndex()=r->selected;
        sub_030e8b0(g_158d680,0xe2a309b2,0,0);
    }
}

// @func 0x003e52c0
void sub_03e52c0(Row* r)
{
    auto p=g_1598730;
    U32 i=layerIndex();
    I32 slot=screen();
    auto& layer=Unk_Emblem::design(p).layers[i];
    auto shape=[&](I32 n) { return sub_037ff30(p,layerIndex(),n); };
    switch (r->op) {
    case 2:
        if (!r->label) r->text=label(shape(r->index));
        if (r->label==4) {
            U32 key=shape(r->index);
            if (!sub_0406250(g_15dd3b0,slot,key,0)) r->text=sub_03e3480(key);
        }
        break;
    case 4:
        if (!r->icon) {
            image(r,sub_037f5d0(p,i,r->index));
            r->tint=sub_037ff70(p)|0xff000000;
        }
        if (U32(r->icon)==0xbb36238e) showLock(r,shape(r->index),slot);
        break;
    case 5: r->index=g_15d1a1c; break;
    case 6: r->index=U32(sub_037fef0(p,i))-1; break;
    case 9:
        sub_037fcb0(p);
        sub_0406a30(g_15dd3b0,slot,shape(g_15d1a1c),0);
        break;
    case 10: g_15d1a1c=r->index; layer.image=r->index; break;
    case 13: r->width=r->height=96; break;
    case 18: r->index=5; break;
    case 23:
        if (!state(slot,shape(r->selected))) {
            if (!layer.image && r->selected) {
                layer.angle=0; layer.scale=255;
                layer.color=7; layer.opacity=255; layer.field06=128;
            }
            layer.image=r->selected;
            sub_030fcc0(g_158d680,false);
        }
        break;
    case 24:
        if (sub_0406250(g_15dd3b0,0,shape(layer.image),0)) g_15d1a44=layer.image;
        g_15d1a1c=layer.image;
        break;
    case 25: layer.image=g_15d1a44;
    }
}

// @func 0x003e5670
void sub_03e5670(Row* r)
{
    if (r->op==4 && r->icon==0x7782c9f4) {
        image(r,sub_037f450(g_1598730,layerIndex()));
        r->tint=sub_037ff70(g_1598730)|0xff000000;
    }
}

// @func 0x003e56f0
void sub_03e56f0(Row* r)
{
    auto p=g_1598730;
    auto& color=Unk_Emblem::selected(p).color;
    switch (r->op) {
    case 2: if (!r->label) r->text=""; break;
    case 4:
        if (!r->icon) {
            icon(r,30);
            U32 rgb=sub_037fff0(p,U8(r->index));
            r->tint=0xff000000|(rgb<<16)|(rgb&0xff00)|U8(rgb>>16);
        }
        break;
    case 5: r->index=g_151dc2c; break;
    case 6: r->index=U32(sub_037ff10(p))-1; break;
    case 9: sub_037fcb0(p); break;
    case 10: g_151dc2c=r->index; color=r->index; break;
    case 13: r->width=48; r->height=24; break;
    case 18: r->index=8; break;
    case 23: color=r->selected; sub_03095f0(g_158d680); break;
    case 24: g_151dc2c=g_15d1a48=color; break;
    case 25: color=g_15d1a48;
    }
}

// @func 0x003e5850
void sub_03e5850(Row* r)
{
    auto p=g_1598730;
    auto& l=Unk_Emblem::selected(p);
    U8* value=nullptr;
    switch (r->category) {
    case 2: value=&l.angle; break;
    case 3: value=&l.scale; break;
    case 4: value=&l.field06; break;
    case 5: value=&l.opacity; break;
    }
    switch (r->op) {
    case 5: r->index=*value; break;
    case 6: r->index=255; break;
    case 9:
        if (r->category==2) {
            Unk_JoypadVec2 stick;
            sub_0a457c0(pad(),&stick,1,0.2f,1);
            switch (g_15d1a4c) {
            case 2: sub_0380080(p,stick.x,0); break;
            case 3: sub_0380080(p,0,stick.x); break;
            case 4: sub_03800e0(p,stick.x); break;
            case 5: sub_0380130(p,stick.x); break;
            }
        }
        break;
    case 10: *value=r->index; break;
    case 24: g_15d1a4c=r->flag?r->category:0; // fall through
    case 2:
        if (!r->label) {
            if (r->category==2) r->text=sub_031e190("%3.0f",sub_03801a0(p)-135.f);
            else if (r->category==3) r->text=sub_031e190("%3.0f%%",sub_0380180(p)*100.f);
        }
    }
}

// @func 0x003e5a40
void sub_03e5a40(Row* r)
{
    if (r->op==1 && !g_15d1a4c) r->text=" ";
}

// @func 0x003e5a60
void sub_03e5a60(Row* r)
{
    if (r->op!=1) return;
    auto p=g_15d38c0;
    I32 team=at<I32>(p,0x2304);
    I32 type=sub_03e8170(p,screen(),team);
    Desc d;
    sub_03e8200(&d,p,type,team);
    I32 c=g_15d1a28;
    auto part=GetPart(p,type,d.index[1],c-2,d.index[c],false);
    if (!part || !part->m_tintId || !sub_0406250(g_15dd3b0,screen(),at<U32>(part,0),0)) r->text=" ";
}

// @func 0x003e5b20
void sub_03e5b20(Row* r)
{
    auto& layer=Unk_Emblem::selected(g_1598730);
    if (r->op==9 && !layer.image && !layer.color) layer.color=7;
    if (r->op==4) {
        plainIcon(r, 30);
        r->tint=sub_037ff70(g_1598730)|0xff000000;
    }
}

// @func 0x003e5bb0
void sub_03e5bb0(Row* r)
{
    if (r->op==4) icon(r,3,g_1598730+0x58);
}

// @func 0x003e5bf0
I32 sub_03e5bf0(I32* output)
{
    I32 count=0;
    for (I32 loadout=0;loadout<6;++loadout) {
        if (sub_039e860(0,loadout)<0) continue;
        for (I32 slot=0;slot<7;++slot)
            if (sub_03a7100(profile(),slot,loadout)) {
                output[count++]=loadout;
                break;
            }
    }
    return count;
}

// @func 0x003e5d50
void sub_03e5d50(Row* r)
{
    struct Preset { U32 id,pad[3]; };
    auto list=(const Unk_DcList<Preset>*)sub_0bc4d50(0x6c17db7b,0x4240ef2e,nullptr);
    I32 presets=list ? list->m_count : 0;
    bool edit=r->category!=0;
    I32 slots[6]={0,1,2,3,4,5};
    I32 n=edit?6:sub_03e5bf0(slots);
    auto clamp=[&](I32 i) {
        if (i<0) i=0;
        return i>=presets ? presets-1 : i;
    };
    I32 end=n+presets+2;
    I64 i=r->index;
    switch (r->op) {
    case 2:
        if (r->label || i<0) return;
        if (i<n) r->text=sub_031e190("%s %i",label(0x70bc09e8),slots[i]+1);
        else if (edit && i>=end) r->text=label(0xe5082807);
        else if (edit && i==end-1) r->text="";
        else if (presets>0 && i>n) r->text=label(list->m_items[clamp(i-n-1)].id);
        break;
    case 5:
        if (g_15d1a02) r->index=end;
        else if (presets>0 && g_15d1a01) r->index=n+clamp(g_15d1a04)+1;
        else {
            r->index=0;
            for (I32 j=0;j<n;++j)
                if (slots[j]==g_15d1a08) { r->index=j; return; }
            if (n>0) g_15d1a08=slots[0];
            else { g_15d1a01=1; g_15d1a04=0; }
        }
        break;
    case 6: r->index=presets>0 ? n+presets+2*edit : n>0?n-1:0; break;
    case 10:
        g_15d1a02=i>=end;
        g_15d1a01=i>=n && i<end;
        if (g_15d1a01) g_15d1a04=clamp(i-n-1);
        else if (i>=0 && i<n) g_15d1a08=slots[i];
        break;
    case 22: r->index=r->selected!=n && r->selected!=end-1; break;
    case 23: {
        I32 selected=r->selected;
        if (selected>=0 && selected<n) {
            sub_030f3a0(0);
            I32 slot=slots[r->selected];
            if (at<I32>(g_15d5d40,0x57a8)==3) {
                applyLoadout(true,0,slot);
                return;
            }
            g_15d1a0c=g_15d1a10=g_15d1a14=0;
            g_15d1a08=slot;
            g_15d1a01=0;
            if (edit) sub_030e8b0(g_158d680,0x5f9192d5,0,0);
            else applyLoadout(false,0,slot);
        } else if (selected>=end) {
            sub_030f3a0(0);
            sub_030e8b0(g_158d680,0xc390bb23,0,0);
        } else if (presets>0 && selected>n) {
            bool active=at<I32>(g_15d5d40,0x57a8)==3;
            if (active || !edit) {
                sub_030f3a0(0);
                applyLoadout(active,list->m_items[clamp(selected-n-1)].id,0);
            }
        }
    }
    }
}

// @func 0x003e6440
void sub_03e6440(Row* r)
{
    if (r->op==4 && r->icon==0x3ba253e5 && sub_0406fa0(g_15dd3b0,screen(),5,-1,-1))
        plainIcon(r, 50);
}

// @func 0x003e64c0
void sub_03e64c0(Row* r)
{
    switch (r->op) {
    case 1:
        if (IsMeLateJoining() || at<I32>(g_15dee08,0x138)>=2) r->text="";
        break;
    case 4:
        if (r->icon==0x3ba253e5 && sub_0406fa0(g_15dd3b0,screen(),1,5,4)) icon(r,50);
        break;
    }
}

// @func 0x003e6570
void sub_03e6570(Row* r)
{
    if (r->op==4 && r->icon==0x3ba253e5 && Unk_NetIsNetGame()) {
        U32 value=at<U32>(LookupPointer(0x9158bb1e),0);
        if (value!=at<U32>(save(),0x1e64)) icon(r,50);
    }
}

// @func 0x003e6600
void sub_03e6600(Row* r)
{
    if (r->op==4 && r->icon==0x3ba253e5 && sub_0406fa0(g_15dd3b0,screen(),3,2,-1))
        plainIcon(r, 50);
}
