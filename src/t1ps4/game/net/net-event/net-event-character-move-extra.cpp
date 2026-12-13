// t1ps4/src/game/net/net-event/net-event-character-move.cpp (TU 451).
// Remaining eight functions. Event classes and stream layout in unk/game-net.h.
// Reconstruction by net8.
#include "unk/net-event-character-move-extra.h"

using namespace Unk_Event451;

// @func 0x00423400
U32 FillAnimCmdBitStream(Unk_NetEventCharMove* event,Unk_BitStream* stream,Process* obj,U8* const* groups,U32,I32 limit)
{
    RECON_ASSERT(obj,"pCharacter",MOVE_FILE,MOVE_FILL,0xd0);
    RECON_ASSERT(groups,"pArtGroups",MOVE_FILE,MOVE_FILL,0xd1);
    g_1524d10[0xc0] = 1;
    auto* control = sub_07dcc00(obj);
    if (!control) {
        g_1524d10[0xc0] = 0;
        return 0;
    }
    trace();
    alignas(16) U32 words[1300];
    CommandList list = {words,1300,0,0,nullptr};
    auto* skeleton = sub_07dcab0((NdGameObject*)obj);
    auto* target = at<void*>(skeleton,0x98);
    sub_09fb140(control,&list,target ? target : at<void*>(skeleton,0x18),0);
    bits(stream,fullIds(),1);
    BoundFrame frame(at<BoundFrame>(obj,0xd0));
    U32 member = 0;
    if (U8(message(obj,0x660778e0).m_value)) member = message(obj,0xfbd8cf95).m_value;
    bits(stream,member!=0,1);
    if (member) {
        bits(stream,member,13);
        auto* owner = resolve(sub_03f1850(g_15d5d40,member));
        auto parent = at<BoundFrame>(owner,0xd0).GetLocatorWs();
        auto loc = frame.GetLocatorWs();
        frame.SetLocatorWs(relativeLocator(parent,loc));
        frame.sub_0a7c150(Unk_Binding());
    }
    sub_037cdc0(stream,&frame);
    if (event->field_18&1) writeCamera(stream,obj);

    // First pass. Assign each animation a dictionary entry and count the layer boundaries.
    // The zero-entry stream still sends one group. Assume group 0 when no entries exist.
    U32 groupIds[64] = {},indices[64],mapping[128];
    U16 layerEnds[35] = {};
    I32 layer = -1,depth = 0;
    U32 unique = 0,count = 0;
    bool skip = false;
    auto* end = words+list.used;
    for (auto* cmd=words;cmd<end;cmd+=at<U16>(cmd,2)) {
        U16 type = at<U16>(cmd,0);
        if (type==4) break;
        if (type==0x19) {
            ++layer;
            skip = !included(cmd[1]);
            if (!skip) depth = 0;
            continue;
        }
        if (type==0x1a) {
            ++depth;
            ++layerEnds[layer];
            continue;
        }
        if (skip || depth>=limit) continue;
        U32 group = 0;
        I32 index = -1;
        if (type==8 || type==0x1b) {
            auto* anim = resolveAnim(at<void*>(cmd,4));
            if (!anim) anim = at<void*>(cmd,4);
            LookupArtGroupAndIndex(&group,&index,at<U32>(anim,0x18),anim,groups);
            if (group<=6) {
                void* item = sub_0a5c960(animTable(groups[group]),index);
                RECON_ASSERTF(frames(item)==frames(anim),
                              "pArtItemAnim->m_pClipData->m_numTotalFrames == pAnim->m_pClipData->m_numTotalFrames",
                              MOVE_FILE,MOVE_FILL,type==8 ? 0x15d : 0x188,
                              "NetEventCharacterMove - %s has %i frames in %s but %i frames in %s\n",
                              at<const char*>(anim,0),frames(anim),at<const char*>(anim,0x38),
                              frames(item),at<const char*>(item,0x38));
            }
            if (fullIds()) index = at<I32>(anim,0x18);
        } else if (type==12) {
            index = 0x1a1c52d3;
            if (!fullIds()) {
                index = sub_0a5c980(animTable(groups[0]),index);
                RECON_ASSERT(index!=-1,"animIndex != -1",MOVE_FILE,MOVE_FILL,0x1aa);
            }
        } else {
            continue;
        }
        U32 i = 0;
        while (i<unique && (indices[i]!=U32(index) || groupIds[i]!=group)) ++i;
        if (i==unique) {
            indices[i] = index;
            groupIds[i] = group;
            ++unique;
        }
        mapping[count++] = i;
    }
    if (count>=128) {
        sub_09df180(&list);
        RECON_ASSERTF(false,"false",MOVE_FILE,MOVE_FILL,0x1d5,"NetEventCharacterMove - too many anims\n");
    }
    if (unique>=64) {
        sub_09df180(&list);
        RECON_ASSERTF(false,"false",MOVE_FILE,MOVE_FILL,0x1da,"NetEventCharacterMove - too many dic anims\n");
    }
    U32 width = 1;
    while (width<6 && (1u<<width)<unique) ++width;
    bits(stream,unique,6);
    stream->sub_0bfe6b0(unique==count);
    for (U32 i=0;i<unique;++i) bits(stream,indices[i],fullIds() ? 32 : 12);
    bool sameGroup = true;
    for (U32 i=1;i<unique;++i)
        if (groupIds[i]!=groupIds[0]) sameGroup = false;
    stream->sub_0bfe6b0(sameGroup);
    for (U32 i=0;i<(sameGroup ? 1u : unique);++i) writeGroup(stream,groupIds[i]);
    if (g_151f734[0x23]) sub_09df180(&list);

    // Second pass. Emit the pose stack operations and quantized clip positions.
    U32 current = 0,instance = 0,stackSize = 0,channel = 0;
    depth = 0;
    layer = -1;
    skip = false;
    for (auto* cmd=words;cmd<end;cmd+=at<U16>(cmd,2)) {
        U16 type = at<U16>(cmd,0);
        bool active = depth<limit && !skip;
        if (type==4) {
            trace();
            break;
        }
        if (type==3) {
            trace();
        } else if (type==0x19) {
            trace();
            if (channel==0x7339d08c || cmd[1]==0x7339d08c) {
                special(stream,2);
                trace();
            }
            channel = cmd[1];
            ++layer;
            depth = 0;
            skip = !included(channel);
            if (skip) trace();
        } else if (type==0x1a) {
            trace();
            ++depth;
        } else if (type==9) {
            trace();
            if (stackSize<2 || skip || (depth>=limit && depth!=layerEnds[layer])) continue;
            bits(stream,at<float>(cmd,0x14)==1.0f,2);
            trace();
            if (cmd[1]!=cmd[2]) {
                stream->sub_0bfe6b0(cmd[1]>cmd[2]);
            } else {
                sub_09df180(&list);
                RECON_ASSERT(false,"false",MOVE_FILE,MOVE_FILL,0x362);
            }
            if (cmd[3]==cmd[1]) {
                stream->sub_0bfe6b0(true);
                if (cmd[1]<cmd[2]) --stackSize;
            } else if (cmd[3]==cmd[2]) {
                stream->sub_0bfe6b0(false);
                if (cmd[2]<cmd[1]) --stackSize;
            } else {
                sub_09df180(&list);
                RECON_ASSERT(false,"false",MOVE_FILE,MOVE_FILL,0x376);
            }
            instance = cmd[3];
            bits(stream,cmd[4]==2,1);
            if (at<float>(cmd,0x14)!=1.0f) bits(stream,U8(at<float>(cmd,0x14)*255),8);
            trace();
        } else if (active && (type==8 || type==12)) {
            trace();
            instance = type==8 ? cmd[3] : cmd[1];
            bits(stream,2,2);
            if (unique!=count) {
                bits(stream,mapping[current],width);
                RECON_ASSERT(mapping[current]<unique,"indexAnims[numAnims] < numDicAnims",
                             MOVE_FILE,MOVE_FILL,type==8 ? 0x263 : 0x2aa);
            }
            if (type==8) writePhase(stream,cmd);
            else bits(stream,0,fullIds() ? 16 : 4);
            ++stackSize;
            ++current;
            trace();
        } else if (active && type==0x1b) {
            RECON_ASSERT(false,"false",MOVE_FILE,MOVE_FILL,0x2c2);
        } else if (active && (type==11 || type==13)) {
            trace();
            instance = cmd[1];
            ++stackSize;
            special(stream,type==13 ? 3 : 6);
            trace();
        } else if (active && type==10) {
            trace();
            special(stream,0);
            U32 offset = instance-cmd[1];
            if (offset>=4) {
                sub_09df180(&list);
                RECON_ASSERTF(false,"false",MOVE_FILE,MOVE_FILL,0x3a0,
                              "NetEventCharacterMove - trying to flip something too many instances away\n");
            }
            bits(stream,offset,2);
            trace();
        } else if (active && type==15) {
            trace();
            bits(stream,3,2);
            if (cmd[1]>cmd[2] && cmd[1]-cmd[2]==1) {
                bits(stream,5,3);
                --stackSize;
            } else {
                bits(stream,4,3);
                stream->sub_0bfe810(instance-cmd[1]);
                stream->sub_0bfe810(instance-cmd[2]);
            }
        } else if (active && type==0x16 && cmd[1]!=0xd229dc93) {
            trace();
            special(stream,7);
            stream->sub_0c00d40(cmd[1]);
            if (cmd[1]==0x653ae09b) {
                stream->sub_0bfe810(instance-cmd[5]);
                stream->sub_0bfe810(instance-cmd[6]);
                stream->sub_0bfeb40(cmd[7]);
            } else {
                RECON_ASSERTF(false,"false",MOVE_FILE,MOVE_FILL,0x436,
                              "AnimCmd::kEvaluateCustomPlugin - unsuported custom plugin %s\n","");
            }
        }
    }
    special(stream,1);
    trace();
    g_1524d10[0xc0] = 0;
    return stream->sub_0bfe290();
}

// @func 0x00425400
void Unk_NetEventCharMove_d::vf_20(Unk_NetEventConnection*)
{
    auto* t = sub_03f1850(g_15d5d40,field_1c);
    if (!t) {
        log();
        return;
    }
    if (field_374!=at<U8>(t,0x2fc)) return;
    if (auto* obj = resolve(t)) {
        playerMove(this,obj,true);
        updateFlags(obj,this,3);
        updateTracker(sub_03f1850(g_15d5d40,field_1c),this);
    }
}

// @func 0x004257e0
void sub_04257e0(Unk_NetEventCharMove_d* event,Unk_NetPlayerTracker* t)
{
    if (auto* obj = resolve(t)) {
        playerMove(event,obj,false);
        updateTracker(t,event);
        updateFlags(obj,event,3);
    }
}

// @func 0x00425b60
U32 sub_0425b60(Unk_NetEventCharMove_d* e,Character* player)
{
    Process* obj = (Process*)player;
    auto& flags = e->field_18;
    flags |= 1;
    if (IsRagdollPhysicalized(player)) {
        flags |= 4;
        if (!invoke<bool>(at<void*>(obj,0x10e8),0xa8)) flags |= 8;
    }
    if (!sub_0a7f180(obj,0x5ec9a3e7) && !sub_0a7f180(obj,0xe9be68ac)) {
        if (invoke<I32>(at<void*>(obj,0x10b0),0xa0)==1) flags |= 2;
        else if (invoke<I32>(at<void*>(obj,0x10b0),0xa0)==2) flags |= 0x20;
    }
    if (sub_0a7f180(obj,0x8934fe7e) && invoke<bool>(at<void*>(obj,0x1148),0x68)) flags |= 0x1000;
    if (invoke<bool>(obj,0x950)) flags |= 0x40;
    if (invoke<bool>(obj,0x948)) flags |= 0x80;
    if (invoke<bool>(obj,0x668)) flags |= 0x100;
    if (at<U8>(obj,0x5f0)&4) flags |= 0x200;
    if (invoke<bool>(obj,0x958)) flags |= 0x400;
    if (invoke<bool>(obj,0x960)) flags |= 0x800;
    if (invoke<bool>(obj,0x970)) flags |= 0x2000;
    auto* t = sub_03f42e0(g_15d5d40,obj);
    e->field_1c = sub_03d7420(obj);
    e->m_time = now();
    e->field_20 = at<U32>(obj,0x5a0);
    e->field_24 = ((PlayerBase*)player)->sub_046eef0();
    e->field_2f0.Get() = *sub_044cfb0(obj);
    e->field_374 = t ? at<U8>(t,0x2fc) : 0;
    Unk_BitStream stream;
    stream.sub_0bfe1b0(e->m_data,500);
    e->m_numBits = FillAnimCmdBitStream(e,&stream,obj,at<U8**>(obj,0x2770),0,100);
    at<U32>(e,0x40) = at<U32>(obj,0x480);
    e->field_370 = at<I32>(t,0x268);
    e->field_44 = t ? at<float>(t,0x4c0) : 0;
    e->field_48 = t ? at<float>(t,0x4c4) : 0;
    sub_0407e30(&e->field_260,player);
    e->field_360 = invoke<Locator>(obj,0x258,0x3664cf97u).m_pos;
    e->field_350 = invoke<Locator>(obj,0x258,0xb7483642u).m_pos;
    e->field_378 = invoke<float>(obj,0x938);
    if (e->m_numBits>g_15df2f0) g_15df2f0 = e->m_numBits;
    return e->m_numBits;
}

// @func 0x00425f30
void sub_0425f30(Character* obj,U32 mask)
{
    if (!obj) return;
    auto* event = create<Unk_NetEventCharMove_d>();
    if (sub_0425b60(event,obj)) sub_03f6e80(g_15d5d40,event,mask);
    if (g_151f734[0xb5]) {
        for (U32 i=0;i<8;++i) {
            auto* t = sub_03ec900(g_15d5d40,i);
            if (auto* other = resolve(t)) {
                U32 id = invoke<U32>(other,0x2c0,0);
                if (id!=invoke<U32>(obj,0x2c0,0)) continue;
            }
            if (at<U8>(t,0x1e8) && sub_0c6f800()%3==0)
                sub_04257e0(event,t);
        }
    }
    release(event);
}

// @func 0x00426340
void Unk_NetEventCharMove_e::vf_20(Unk_NetEventConnection*)
{
    auto* h = sub_03f5870(g_15d5d40,field_1c);
    if (!h) return;
    auto* obj = Unk_ProcessFromHandle(h->m_pRec,h->m_id);
    if (!obj) return;
    Unk_NetSnapshot s;
    snapshot(s,this);
    s.pad_3bc = field_128;
    s.field_3c0 = field_24;
    s.field_3c4 = field_12c;
    deliver(s,obj,m_time);
    updateFlags(obj,this,9);
    if (!(at<U32>(obj,0xcd0)&0x4000) && (!invoke<bool>(obj,0x6c0) || invoke<bool>(obj,0x6c8)))
        invoke<void>(at<void*>(obj,0x3e8),0x50,I32(field_132));
    h = sub_03f5870(g_15d5d40,field_1c);
    if (h && m_flag0) {
        at<float>((void*)h,0x88) = field_44;
        at<float>((void*)h,0x8c) = field_48;
    }
    auto& bits = config(obj,0x303);
    bits = (bits&~2) | (field_130<<1);
}

// @func 0x004266b0
U32 sub_04266b0(Unk_NetEventCharMove_e* e,Character* character)
{
    auto* obj = (Process*)character;
    at<U32>(e,0x40) = at<U32>(obj,0x480);
    if (IsRagdollPhysicalized(character)) e->field_18 |= 4;
    if (auto* p = at<void*>(obj,0x610))
        if (!invoke<I32>(invoke<void*>(p,0x48),0xa0)) e->field_18 |= 0x10;
    e->field_1c = obj->field_a8;
    e->m_time = now();
    e->field_20 = at<U32>(obj,0x5a0);
    e->field_28 = at<float>(obj,0x57c);
    e->field_30 = at<Unk_Vec4>(obj,0x590);
    Unk_BitStream stream;
    stream.sub_0bfe1b0(e->m_data,200);
    auto* groups = (U8**)(invoke<U8*>(obj,0xbb0)+0x88);
    e->m_numBits = FillAnimCmdBitStream(e,&stream,obj,groups,0,100);
    I32 value = invoke<I32>(at<void*>(obj,0x3e8),0xb0);
    e->field_132 = value<=30000 ? value : 30000;
    e->field_130 = (config(obj,0x304)>>1)&1;
    auto* pack = invoke<Unk_ActionPack*>(obj,0x850);
    if (pack && at<U32>(pack,8)==0xac710203)
        if (auto* p = sub_008f3f0(pack)) {
            e->field_4c = true;
            e->field_50 = p->field_a8;
            memcpy(&e->field_54,(U8*)p+0xa28,8);
        }
    e->field_128 = 0;
    auto result = message(obj,0x6d4cc5bb);
    if (result.m_type) e->field_128 = result.m_value;
    e->field_24 = sub_0237800(obj);
    for (U32 i=0;i<8;++i)
        if (auto* t = sub_03ec900(g_15d5d40,i))
            if (auto* actor = sub_03aded0(resolve(t))) {
                e->field_12c = invoke<I32>(obj,0xd70,actor);
                break;
            }
    if (auto* h = sub_03f5870(g_15d5d40,e->field_1c))
        memcpy(&e->field_44,(const U8*)h+0x88,8);
    if (e->m_numBits>g_15df2f4) g_15df2f4 = e->m_numBits;
    return e->m_numBits;
}

// @func 0x00426af0
void sub_0426af0(Character* obj,U32 mask)
{
    if (!obj) return;
    auto* event = create<Unk_NetEventCharMove_e>();
    if (sub_04266b0(event,obj)) sub_03f6e80(g_15d5d40,event,mask);
    release(event);
}
