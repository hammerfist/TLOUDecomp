// net-snapshot.cpp, TU434. Additional state capture, parsing and command emission.
#include "unk/net-snapshot-extra.h"

using namespace Unk_SnapshotRead;

// @func 0x00407e30
void sub_0407e30(Unk_NetAnimState* s,Character* p)
{
    s->field_84=3;
    s->field_48=0;
    for (U32 i=0;i<8;++i) {
        auto controller=at<void*>(p,0x1088);
        auto lookup=at<Process*(*)(void*,U32)>(at<void*>(controller,0),0x108);
        auto item=lookup(controller,i);
        if (!item) continue;
        s->m_anim[i]=sub_03eb250(g_15d5d40,sub_06c0f30(item));
        s->field_20[i]=0;
        U32 packed=at<U32>(item,0x710);
        s->field_30[i]=packed;
        s->field_40[i]=packed>>16;
        if (sub_0bebb00(at<void*>(item,0x38),0x9df97f47) && at<I32>(item,0x9b0)>0)
            s->field_48|=1u<<i;
        if (i==7) {
            Unk_BoxedValue result,args[4]={};
            sub_0a71ca0(&result,nullptr,0,0xb1e5fa22,item->m_pHandle,item->field_8c,
                        args,args+1,args+2,args+3);
            if (at<U32>(&result,12)) s->field_80=at<U8>(&result,0);
        }
        if (at<U32>(item,0x30)==0x9a3a9808) {
            s->field_84=invoke<U32>(item,0x770);
            s->field_88=invoke<float>(item,0x778);
        }
    }
    auto state=invoke<Process*>(at<void*>(p,0x11a0),0x40);
    if (state && (sub_0a7f180(state,0x8957b53b) || sub_0a7f180(state,0xe27caa84)))
        s->field_54=invoke<U32>(state,0x190);
    auto anchor=invoke<Process*>(at<void*>(p,0x11a8),0x80);
    if (anchor) {
        if (auto info=invoke<void*>(anchor,0x138)) {
            s->field_58=at<U32>(info,0x28);
            Locator loc=at<BoundFrame>(anchor,0xd0).GetLocatorWs();
            memcpy(&s->field_60,&loc,32);
        }
    }
    s->field_49=invoke<U32>(at<void*>(p,0x1088),0x90);
    s->field_4c=invoke<U32>(at<void*>(p,0x1088),0x2a0);
    s->field_50=sub_04df470(p);
    auto active=sub_067b880(invoke<Process*>(p,0x720));
    if (active && invoke<bool>(active,0x6e8)) s->field_81=true;
    s->field_83=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0xff8),at<U32>(p,0x1000))!=nullptr;
    s->field_82=false;
    if (auto props=at<void*>(p,0xfe0)) {
        auto prop=sub_07a9990_prop(props,sub_07a96d0_index(props,2));
        if (prop && sub_07e0050(prop) && sub_0ad0560((IDrawControl*)sub_07e0050(prop),0))
            s->field_82=true;
    }
}

// @func 0x004097d0
void sub_04097d0(Snapshot* s,U32 output) { append(s,3,output); }

// @func 0x00409880
void sub_0409880(Snapshot* s,U32 output) { append(s,4,output); }

// @func 0x00409930
void sub_0409930(Snapshot* s,U32 output) { append(s,9,output); }

// @func 0x004099e0
void sub_04099e0(Snapshot* s) { append(s,7); }

// @func 0x00409a90
void sub_0409a90(Snapshot* s,U32 src,U32 dest) { append(s,5,dest,src); }

// @func 0x00409c90
void sub_0409c90(Snapshot* s) { append(s,6); }

// Preparse [N]. The caller supplies the source buffer in rsi, the local
// group array in rcx, and the bind pose index in r8d. r9 is unused.
// @func 0x004083a0
void sub_04083a0(Snapshot* s,U64 data,U32 size,void* groups,U32 bindPose,U32)
{
    s->m_numAnimCommands=0;
    Unk_BitStream bs;
    bs.sub_0bfe1b0((void*)data,size);
    auto bits=[&](I32 n) { return bs.sub_0bfe560(n); };
    bool named=bits(1)!=0;
    at<U32>(s,0x314)=bits(1)?bits(13):0;
    // The local BoundFrame storage is reused for the animation dictionary.
    BoundFrame initial;
    sub_037cf60(&bs,&s->field_230.Get());
    if (s->field_31c.m_flags&1) {
        sub_037cf60(&bs,&s->field_2a0);
        U8 value;
        bs.sub_0bff940(&value);
        at<float>(s,0x310)=value;
        bs.sub_0c00b40(&at<Unk_Vec4>(s,0x300));
        bs.sub_0c00cb0(&s->field_290);
        bs.sub_0bff920(&at<bool>(s,0x318));
        if (at<bool>(s,0x318)) {
            bs.sub_0bff920(&at<bool>(s,0x319));
            at<U32>(s,0x31c)=bits(64);
            at<float>(s,0x320)=bits(7)/100.f;
            at<float>(s,0x324)=bits(7)/100.f;
            I16 scale;
            bs.sub_0bff9a0(&scale);
            at<float>(s,0x328)=scale/255.f;
        }
    } else at<float>(s,0x310)=75;

    U32 count=bits(6);
    U32 ids[64],art[64];
    memcpy(ids,&initial,sizeof initial);
    bool sequential,sameGroup=true;
    bs.sub_0bff920(&sequential);
    for (U32 i=0;i<count;++i) ids[i]=bits(named?32:12);
    auto readGroup=[&]() {
        U32 value=bits(3);
        if (value==7) bs.sub_0bff9c0(&value);
        return value;
    };
    bs.sub_0bff920(&sameGroup);
    if (sameGroup) {
        U32 value=readGroup();
        for (U32 i=0;i<count;++i) art[i]=value;
    } else {
        for (U32 i=0;i<count;++i) art[i]=readGroup();
    }
    I32 width=1;
    while ((1u<<width)<count) ++width;
    U32 index=0;
    I32 output=0;
    for (;;) {
        U32 cmd=bits(2);
        if (cmd<2) {
            RECON_ASSERT(output>1,"output > 1",SNAP_FILE,"Preparse",0x22c);
            bool reverse,useFirst;
            bs.sub_0bff920(&reverse);
            U32 a=output-(reverse?1:2),b=output-(reverse?2:1);
            bs.sub_0bff920(&useFirst);
            U32 dest=useFirst?a:b;
            if (dest<(useFirst?b:a)) --output;
            U32 mode=bits(1)+1;
            if (cmd) s->sub_04096f0(a,b,dest,mode,1.f);
            else s->sub_0409610(a,b,dest,mode,bits(8)/255.f);
        } else if (cmd==2) {
            if (!sequential) {
                index=bits(width);
                RECON_ASSERT(index<=count,"dicIndex <= numDicAnims",SNAP_FILE,"Preparse",0x1d3);
            }
            auto entry=animation((void**)groups,art[index],ids[index],bindPose,named);
            ++index;
            float phase;
            if (!named && entry->field_28->field_22<=8) phase=bits(4)/15.f;
            else if (!named && entry->field_28->field_22<=64) phase=bits(8)/255.f;
            else phase=bits(16)/65535.f;
            if (entry->field_24&4) {
                phase=sub_09ba330(entry,entry->field_18,phase);
                entry=sub_09ba000(entry,entry->field_18,phase);
            }
            s->sub_0409550(entry,output++,phase);
        } else {
            switch (bits(3)) {
            case 0: {
                U32 offset=bits(2);
                RECON_ASSERT(U32(output-1)>=offset,"output - 1 >= outputOffset",SNAP_FILE,"Preparse",0x2c0);
                sub_04097d0(s,output-1-offset);
                break;
            }
            case 1: return;
            case 2: sub_04099e0(s); break;
            case 3: sub_0409880(s,output++); break;
            case 4: {
                int8_t a,b;
                bs.sub_0bff960(&a);
                bs.sub_0bff960(&b);
                I32 src=output-1-a,dest=output-1-b;
                RECON_ASSERT(src>=0,"srcInstance >= 0",SNAP_FILE,"Preparse",0x2e2);
                RECON_ASSERT(dest>=0,"destInstance >= 0",SNAP_FILE,"Preparse",0x2e3);
                sub_0409a90(s,src,dest);
                break;
            }
            case 5: sub_0409a90(s,output-1,output-2); --output; break;
            case 6: sub_0409930(s,output++); break;
            case 7: {
                U32 plugin,param;
                bs.sub_0c00d50(&plugin);
                RECON_ASSERTF(plugin==0x653ae09b,"false",SNAP_FILE,"Preparse",0x308,
                              "NetSnapshot::kAnimCmdCustomPlugin - unsuported custom plugin\n");
                int8_t a,b;
                bs.sub_0bff960(&a);
                bs.sub_0bff960(&b);
                bs.sub_0bff9c0(&param);
                I32 blended=output-1-a,base=output-1-b;
                RECON_ASSERT(blended>=0 && base>=0,"blendedInstance >= 0 && baseInstance >= 0",
                             SNAP_FILE,"Preparse",0x302);
                s->sub_0409b50(blended,base,param);
                break;
            }
            }
        }
    }
}
