// t1ps4/src/game/net/net-anim-command-generator.cpp (TU 403).
// Path from the debug assertion at 0x390ba3. Command vtables at 0x14b0298..0x14b0448.
#include "unk/net-anim-playback.h"
#include "unk/net-character.h"

using namespace Unk_AnimPlayback;

// @func 0x0038ed60
void sub_038ed60(void* self)
{
    at<U32>(self,0xd0) = 0;
    __builtin_memset((U8*)self+0xe0,0,0xaec4);
    for (int i=0; i<6; ++i) {
        Unk_NetSnapshot fresh;
        assignSnapshot(snapshot(self,i),fresh);
    }
    at<AnimList>(self,0xafa8).reset();
    at<float>(self,0xb1c8) = 0;
}

// @func 0x0038f040
void sub_038f040(AnimList* list)
{
    // Q14: Reset the sample array and count without touching structure padding.
    __builtin_memset(list->items, 0, sizeof(list->items));
    list->count = 0;
}

// @func 0x0038f060
void sub_038f060(void* self)
{
    auto** art = (void**)((U8*)self+0x88);
    __builtin_memset(art,0,0x40);
    for (U32 i=0; i<8; ++i)
        art[i] = GetAnimArtGroup(at<U32>(self,0x80),i);
    auto* data = sub_07dea90(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(self,0x68)));
    void* selected = at<void*>(data,0x98);
    sub_038f1e0(self,selected ? selected : at<void*>(data,0x18));
}

// @func 0x0038f1e0
void sub_038f1e0(void* self,void* selected)
{
    auto* info = at<void*>(selected,0x28);
    size_t vectors = 16*at<U16>(info,0x18);
    size_t scalars = 4*at<U16>(info,0x10);
    size_t transforms = 48*at<U16>(info,0xc);
    auto* slots = (CacheSlot*)((U8*)self+8);
    for (int i=0; i<2; ++i) {
        auto& slot = slots[i];
        slot.group[0] = (U64)new U8[vectors]();
        slot.group[1] = (U64)new U8[vectors]();
        slot.info[0] = (U64)new U8[transforms]();
        slot.info[1] = scalars ? (U64)new U8[scalars]() : 0;
        slot.dirty = true;
        slot.time = 0;
        at<U32>(&slot,0) = at<U32>(info,4);
    }
}

// @func 0x0038f370
void sub_038f370(void* self,I64 delta,uintptr_t low,uintptr_t high)
{
    auto relocate = [&](size_t offset) {
        auto& value = at<uintptr_t>(self,offset);
        if (value && value>=low && value<high)
            value += delta;
    };
    relocate(0x78);
    for (int i=0; i<8; ++i)
        relocate(0x88+8*i);
    for (int i=0; i<2; ++i) {
        relocate(0x28+48*i);
        relocate(0x20+48*i);
        relocate(0x10+48*i);
        relocate(0x18+48*i);
    }
    for (U32 i=0; i<at<U32>(self,0xb1b8); ++i)
        relocate(0xafb0+24*i);
}

// @func 0x003904e0
void sub_03904e0(void* self)
{
    I32 index = -1;
    float blend = 1;
    sub_03907d0(self,&index,&blend,at<float>(self,0xb1c8));
    if (index==-1)
        return;
    CommandPlayer player;
    player.table = vt_14b02f8+2;
    for (int i=0; i<2; ++i) {
        sub_0c85090(2,0xff44ff44);
        sub_0c84c70(2,"Snapshot [%d]: Time %f \n",index+i,stamp(self,index+i));
        ((Unk_NetAnimCmdPlayer*)&player)->sub_0408210(&snapshot(self,index+i),(U8*)self+0x88,i,i);
    }
}

// @func 0x00390650
void sub_0390650(void* self,I32* index,float* blend)
{
    sub_03907d0(self,index,blend,at<float>(self,0xb1c8));
}

// @func 0x00390660
void sub_0390660(void* self,const Unk_NetSnapshot* source)
{
    CommandPlayer player;
    player.table = vt_14b02f8+2;
    // The original also passes the owner group as an unused trailing argument.
    ownerGroup(self);
    ((Unk_NetAnimCmdPlayer*)&player)->sub_0408210(source,(U8*)self+0x88,0,1);
}

// @func 0x003907d0
void sub_03907d0(void* self,I32* index,float* blend,float time)
{
    auto* state = sub_03f4800(g_15d5d40,owner(self));
    if (at<U32>(self,0xd0)<=2) {
        *index = -1;
        return;
    }
    U8 group = state ? at<U8>(state,0x2fc)&15 : 0;
    *index = 0;
    if (snapshot(self,0).field_3d8!=group) {
        *index = -1;
        return;
    }
    *blend = 0;
    U32 count = at<U32>(self,0xd0);
    for (U32 i=0; i<count-1; ++i) {
        float older = stamp(self,i+1);
        if (older==0 || snapshot(self,i).field_3d8!=group || snapshot(self,i+1).field_3d8!=group)
            continue;
        float newer = stamp(self,i);
        if (time>newer) {
            *index = i;
            *blend = 0;
            return;
        }
        if (time>older && newer>=time) {
            *index = i;
            *blend = (newer-time)/(newer-older);
            return;
        }
    }
}

// @func 0x00390960
I32 sub_0390960(void* self,float time)
{
    I32 count = at<I32>(self,0xd0);
    I32 i = 0;
    while (i+1<count && !(time>=stamp(self,i+1)))
        ++i;
    return i;
}

// @func 0x003909a0
void sub_03909a0(void* self,float dt)
{
    U32 count = at<U32>(self,0xd0);
    if (count<3)
        return;
    float& time = at<float>(self,0xb1c8);
    if (stamp(self,count-1)>time)
        time = stamp(self,count-1);
    if (stamp(self,2)>time)
        time += dt*0.1f;
    float remaining = (stamp(self,0)-time)*at<float>(g_156a480,0x90);
    time += remaining<dt ? remaining*0.5f : dt;
    float gap = at<I32>(g_156a480,0x250)/300.0f-time;
    float limit = 2*at<float>(g_156a480,0x1c);
    if (limit>gap)
        time -= limit-gap;
}

// @func 0x00390a70
CacheSlot* sub_0390a70(void* self,float time,float other)
{
    auto* slots = (CacheSlot*)((U8*)self+8);
    for (int i=0; i<2; ++i) {
        if (slots[i].time!=time && slots[i].time!=other) {
            slots[i].time = time;
            slots[i].dirty = true;
            return slots+i;
        }
    }
    RECON_ASSERT(false,"false",NET_GENERATOR_PATH,"GetOldestIceSnapshot",0x315);
    return nullptr;
}

// @func 0x00390b00
CacheSlot* sub_0390b00(void* self,float time)
{
    auto* slots = (CacheSlot*)((U8*)self+8);
    if (slots[0].time==time)
        return slots;
    return slots[1].time==time ? slots+1 : nullptr;
}

// @func 0x00391280
Locator sub_0391280(void* self,U32 channel)
{
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return Locator(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
    JointPlayer player;
    player.table = vt_14b03e0+2;
    player.channel = channel;
    ownerGroup(self);
    auto* reader = (Unk_NetAnimCmdPlayer*)&player;
    reader->sub_0408210(&snapshot(self,index),(U8*)self+0x88,0,0);
    auto rot = player.joints[0].m_rot;
    auto pos = player.joints[0].m_trans;
    reader->sub_0408210(&snapshot(self,index+1),(U8*)self+0x88,1,1);
    auto& next = player.joints[0];
    return Locator(interpolate(pos.m,next.m_trans.m,blend),
                   sub_0cd19b0(rot,next.m_rot,Unk_Vec4(_mm_set1_ps(blend))).m);
}

// @func 0x00391510
void sub_0391510(BoundFrame* frame,U32 member)
{
    if (!member)
        return;
    auto* tracker = sub_03f1850(g_15d5d40,member);
    if (!tracker)
        return;
    auto* p = Unk_ProcessFromHandle(tracker->field_08,tracker->field_10);
    if (!p)
        return;
    BoundFrame parent(at<BoundFrame>(p,0xd0));
    auto world = parent.GetLocatorWs();
    auto local = frame->GetLocatorWs();
    __m128 q = world.m_rot.m;
    frame->SetLocatorWs(Locator(_mm_add_ps(UnkQ_Rotate(q,local.m_pos.m),world.m_pos.m),
                                UnkQ_Mul(q,local.m_rot.m)));
    frame->sub_0a7c150(parent);
}

// @func 0x00391700
bool sub_0391700(void* self,BoundFrame* output,bool offset)
{
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    CommandPlayer player;
    auto& a = snapshot(self,index);
    auto& b = snapshot(self,index+1);
    BoundFrame first(a.field_230.Get());
    if (offset)
        first.sub_0a7c000(Unk_Vec4(_mm_add_ps(first.GetLocatorWs().m_pos.m,a.field_290.m)));
    U32 id = at<U32>(&a,0x314);
    BoundFrame second(b.field_230.Get());
    if (offset)
        second.sub_0a7c000(Unk_Vec4(_mm_add_ps(second.GetLocatorWs().m_pos.m,b.field_290.m)));
    U32 nextId = at<U32>(&b,0x314);
    if (id!=nextId) {
        sub_0391510(&first,id);
        sub_0391510(&second,nextId);
    }
    auto from = first.GetLocatorWs();
    auto to = second.GetLocatorWs();
    output->SetLocatorWs(interpolateFrame(from,to,blend));
    output->sub_0a7c150(blend<0.5f ? first : second);
    if (id==nextId)
        sub_0391510(output,id);
    return true;
}

// GetCamera (assert strings at 0x391aac and 0x391afd).
// @func 0x003919c0
bool sub_03919c0(void* self,BoundFrame* camera,float* fov)
{
    if (at<U32>(self,0xd0)<6)
        return false;
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    CommandPlayer player;
    auto& a = snapshot(self,index);
    auto& b = snapshot(self,index+1);
    auto from = a.field_2a0.GetLocatorWs();
    auto to = b.field_2a0.GetLocatorWs();
    float cfov = at<float>(&a,0x310);
    float cfov2 = at<float>(&b,0x310);
    RECON_ASSERT(cfov<180.0f,"cfov < 180.0f",NET_GENERATOR_PATH,"GetCamera",0x3f7);
    RECON_ASSERT(cfov2<180.0f,"cfov2 < 180.0f",NET_GENERATOR_PATH,"GetCamera",0x3f8);
    *camera = BoundFrame(interpolateFrame(from,to,blend),blend<0.5f ? a.field_2a0 : b.field_2a0);
    *fov = cfov2*blend + cfov*(1-blend);
    return true;
}

// @func 0x00391c90
bool sub_0391c90(void* self,Unk_Vec4* out)
{
    if (at<U32>(self,0xd0)<6)
        return false;
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    CommandPlayer player;
    out->m = interpolate(at<__m128>(&snapshot(self,index),0x300),
                         at<__m128>(&snapshot(self,index+1),0x300),blend);
    return true;
}

// @func 0x00391d60
bool sub_0391d60(void* self,U8* flag,U32* id,U32* x,U32* y,U32* z)
{
    if (at<U32>(self,0xd0)<6)
        return false;
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    auto& older = snapshot(self,index+1);
    *flag = at<U8>(&older,0x319);
    *id = at<U32>(&older,0x31c);
    auto write = [&](U32* dest,U32 offset) {
        float value = interpolateField(self,index,offset,blend);
        __builtin_memcpy(dest,&value,4);
    };
    write(x,0x320);
    write(y,0x324);
    write(z,0x328);
    return at<U8>(&older,0x318)!=0;
}

// @func 0x00391e70
bool sub_0391e70(void* self,void* out)
{
    if (at<U32>(self,0xd0)<6)
        return false;
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    CommandPlayer player;
    _mm_storeu_ps((float*)out,interpolate(snapshot(self,index).field_480.m,
                                          snapshot(self,index+1).field_480.m,blend));
    return true;
}

// @func 0x00391f40
Process* sub_0391f40(void* self,float* x,float* y)
{
    if (at<U32>(self,0xd0)<6)
        return nullptr;
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return nullptr;
    auto& nearest = snapshot(self,blend<0.5f ? index : index+1);
    U32 id = at<U8>(&nearest,0x3c8) ? at<U32>(&nearest,0x3cc) : 0;
    *x = interpolateField(self,index,0x3d0,blend);
    *y = interpolateField(self,index,0x3d4,blend);
    return sub_07eaa10(id);
}

// @func 0x00392ab0
bool sub_0392ab0(void* self,AnimList** older,AnimList** newer,float* elapsed)
{
    I32 index = -1;
    float blend = 1;
    sub_0390650(self,&index,&blend);
    if (index==-1)
        return false;
    *newer = (AnimList*)&snapshot(self,index).field_18;
    *older = (AnimList*)&snapshot(self,index+1).field_18;
    *elapsed = interpolateField(self,index,8,blend)-stamp(self,index+1);
    return true;
}

// @func 0x00392b70
bool sub_0392b70(const AnimList* a,const AnimList* b)
{
    return a->same(*b);
}

// @func 0x00392bb0
void sub_0392bb0(AnimList* list,U32 id,void* resource,bool reverse,float phase)
{
    RECON_ASSERTF(list->count < 22, "m_numAnims < kMaxAnims", NET_GENERATOR_PATH, "AddAnim",
                  0x617, "NetAnimList::AddAnim - too many animations");
    if (list->count >= 22)
        return;

    // Q14: fill the fields at the current count before advancing the list.
    list->items[list->count].id = id;
    list->items[list->count].resource = resource;
    list->items[list->count].position = phase;
    list->items[list->count].reverse = reverse;
    list->items[list->count].flag = false;
    ++list->count;
}

// Mark the most recently collected sample of this animation.
// @func 0x00393450
void sub_0393450(AnimList* list,U32 id)
{
    for (I32 i=I32(list->count)-1; i>=0; --i) {
        if (list->items[i].id==id) {
            list->items[i].flag = true;
            return;
        }
    }
}

// Destructor pair at 0x14b0228. Empty functions here and below are RET slots.
// @func 0x00393480
void sub_0393480(void*) {}

// @func 0x00393490
void sub_0393490(void* self)
{
    ::operator delete(self);
}

// @func 0x003934a0
float sub_03934a0(void* self)
{
    return at<float>(self,0xb1c8);
}

// Animation-list collector, vtable address point 0x14b0298.
// @func 0x003934b0
void sub_03934b0(CommandPlayer* p)
{
    ((Unk_NetAnimCmdPlayer*)p)->Unk_NetAnimCmdPlayer::Reset();
    p->field80 = 0;
}

// @func 0x003934d0
void sub_03934d0(CommandPlayer*,U32,U32,U32,U32,float) {}

// @func 0x003934e0
void sub_03934e0(CommandPlayer*,U32,U32,U32,U32,float) {}

static inline void* resolveSample(CommandPlayer* p, void* resource)
{
    p->field80 = 0;
    if (!resource)
        return nullptr;
    auto* entry = at<U32*>(resource, 0x48);
    if (!entry || !entry[1] || !at<void*>(resource, 0x28))
        return nullptr;

    p->field80 = entry[0];
    auto* resolved = sub_09b9e20((Unk_9f99e0_Entry*)resource);
    // Q14: keep the original resource as the fallback for a null resolution.
    return resolved == nullptr ? resource : resolved;
}

// @func 0x003934f0
void sub_03934f0(CommandPlayer* p,void* resource,U32,float phase)
{
    void* clip = resolveSample(p, resource);
    if (!clip)
        return;
    const U32 id = p->field80;
    auto* list = reinterpret_cast<AnimList*>(p->output);
    sub_0392bb0(list, id, clip, true, phase);
}

// @func 0x00393640
void sub_0393640(CommandPlayer* p,U32)
{
    if (p->field80)
        sub_0393450((AnimList*)p->output,p->field80);
}

// @func 0x00393680
void sub_0393680(CommandPlayer*,U32) {}

// @func 0x00393690
void sub_0393690(CommandPlayer*,U32) {}

// @func 0x003936a0
void sub_03936a0(CommandPlayer*,U32,U32) {}

// @func 0x003936b0
void sub_03936b0(CommandPlayer*) {}

// @func 0x003936c0
void sub_03936c0(CommandPlayer*) {}

// @func 0x003936d0
void sub_03936d0(CommandPlayer* p,void* resource,U32,float phase,U32)
{
    void* clip = resolveSample(p, resource);
    if (!clip)
        return;
    const U32 id = p->field80;
    auto* list = reinterpret_cast<AnimList*>(p->output);
    sub_0392bb0(list, id, clip, true, phase);
}

// @func 0x00393820
void sub_0393820(CommandPlayer*,U32,U32,U32) {}

// Diagnostic command player (0x14b0308). Strings preserved at 0x10cf892..0x10cfa67.
// @func 0x00393830
void sub_0393830(CommandPlayer* p,U32 a,U32 b,U32 out,U32 mode,float f)
{
    sub_0c85090(2,0xffffffff);
    // Q14: Use the base field directly when forming the three logged channel indices.
    const U32& base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdBlend: [%s], Blend %1.2f, Left %d, Right %d, Out %d \n",
                 mode==1 ? "blend" : "additive",f,a+base,b+base,out+base);
}

// @func 0x003938b0
void sub_03938b0(CommandPlayer* p,U32 a,U32 b,U32 out,U32 mode,float f)
{
    sub_0c85090(2,0xffffffff);
    // Q14: Use the base field directly when forming the three logged channel indices.
    const U32& base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdBlend100: [%s] %f, Left %d, Right %d, Out %d \n",
                 mode==1 ? "blend" : "additive",f,a+base,b+base,out+base);
}

// @func 0x00393930
void sub_0393930(CommandPlayer* p,void* clip,U32 out,float phase)
{
    sub_0c85090(2,0xff5555ff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdClip: [%s] [%s], Phase %1.2f / 1.00, Out %d \n",
                 at<const char*>(clip,0),at<const char*>(clip,0x38),phase,out+base);
}

// @func 0x00393990
void sub_0393990(CommandPlayer* p,U32 out)
{
    sub_0c85090(2,0xffffffff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdBreakFlip: Out %d \n",
                 out+base);
}

// @func 0x003939d0
void sub_03939d0(CommandPlayer* p,U32 out)
{
    sub_0c85090(2,0xffffffff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdBreakBindPose: Out %d \n",
                 out+base);
}

// @func 0x00393a10
void sub_0393a10(CommandPlayer* p,U32 out)
{
    sub_0c85090(2,0xffffffff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdBreakEmptyPose: Out %d \n",
                 out+base);
}

// @func 0x00393a50
void sub_0393a50(CommandPlayer* p,U32 src,U32 dest)
{
    sub_0c85090(2,0xffffffff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdEvaluateCopy: Src %d Dest %d \n",
                 src+base,dest+base);
}

// @func 0x00393aa0
void sub_0393aa0(CommandPlayer*)
{
    sub_0c85090(2,0xffffffff);
    sub_0c84c70(2,"\t AnimCmdBreakLayer: \n");
}

// @func 0x00393ad0
void sub_0393ad0(CommandPlayer* p,void* clip,U32 out,float phase,U32)
{
    sub_0c85090(2,0xffff55ff);
    // Q14: read the output base after the clip name lookup.
    sub_0c84c70(2,"\t AnimCmdRetarget: [%s] [%s] [%s], Phase %1.2f / 1.00, Out %d \n",
                 at<const char*>(clip,0),sub_09d1400(at<U32>(clip,0x40)),
                 at<const char*>(clip,0x38),phase,out + p->fields[0]);
}

// @func 0x00393b40
void sub_0393b40(CommandPlayer* p,U32 a,U32 b,U32 skel)
{
    sub_0c85090(2,0xffffffff);
    U32 base = p->fields[0];
    sub_0c84c70(2,"\t AnimCmdCustomPluginLegIkFix: Blend %d Base %d Skel %d\n",
                 a+base,b+base,skel);
}

// @func 0x00393b90
void sub_0393b90(CommandPlayer*)
{
    sub_0c85090(2,0xffffffff);
    sub_0c84c70(2,"\t AnimCmdEvaluateCopyDown1: \n");
}

// ICE command writer (0x14b0380). Command lengths are in 32-bit words.
// Q14: The first word is serialized as two adjacent 16-bit fields.
static void writeCommandHeader(U32* dst, U16 opcode, U16 words)
{
    auto* header = reinterpret_cast<U8*>(dst);
    __builtin_memcpy(header, &opcode, sizeof(opcode));
    __builtin_memcpy(header + sizeof(opcode), &words, sizeof(words));
}

// Q14: Emit two 16-bit header fields, then the channel word, before advancing the count.
static void appendBreakCommand(CommandBuffer& buffer, U16 opcode, U32 channel)
{
    const U32 index = buffer.count;
    U32* data = buffer.data;
    writeCommandHeader(&data[index], opcode, 2);
    data[index + 1] = channel;
    buffer.count = index + 2;
    buffer.high = buffer.high > channel ? buffer.high : channel;
}

static void appendMixCommand(CommandBuffer& buffer, U32 a, U32 b, U32 out, U32 mode, float f)
{
    // Q14: Keep offsets in word indices and update the high channel after the full command.
    const U32 index = buffer.count;
    U32* data = buffer.data;
    writeCommandHeader(&data[index], 9, 6);
    data[index + 1] = a;
    data[index + 2] = b;
    data[index + 3] = out;
    data[index + 4] = mode;
    __builtin_memcpy(&data[index + 5], &f, sizeof(f));
    buffer.count = index + 6;
    U32 high = buffer.high > a ? buffer.high : a;
    high = high > b ? high : b;
    buffer.high = high > out ? high : out;
}

// @func 0x00393bc0
void sub_0393bc0(CommandPlayer* p,U32 a,U32 b,U32 out,U32 mode,float f)
{
    appendMixCommand(*p->output, p->fields[0] + a, p->fields[0] + b, p->fields[0] + out, mode, f);
}

// @func 0x00393c30
void sub_0393c30(CommandPlayer* p,U32 a,U32 b,U32 out,U32 mode,float f)
{
    sub_0393bc0(p,a,b,out,mode,f);
}

static void appendClipCommand(CommandBuffer& buffer, void* clip, float frame, U32 channel)
{
    // Q14: Write the complete payload by word index before advancing the command buffer.
    const U32 index = buffer.count;
    U32* data = buffer.data;
    writeCommandHeader(&data[index], 8, 5);
    __builtin_memcpy(&data[index + 1], &clip, sizeof(clip));
    data[index + 3] = channel;
    __builtin_memcpy(&data[index + 4], &frame, sizeof(frame));
    buffer.count = index + 5;
    buffer.high = buffer.high > channel ? buffer.high : channel;
}

// @func 0x00393ca0
void sub_0393ca0(CommandPlayer* p,void* clip,U32 out,float phase)
{
    checkChannel(p,out,"AnimCmdClip",0x4a);
    if (!clip) {
        appendBreakCommand(*p->output, 13, p->fields[0] + out);
        return;
    }
    appendClipCommand(*p->output, clip, frameCountMinusOne(clip) * phase, p->fields[0] + out);
}

// @func 0x00393dc0
void sub_0393dc0(CommandPlayer* p,U32 out)
{
    appendBreakCommand(*p->output, 10, p->fields[0] + out);
}

// @func 0x00393e00
void sub_0393e00(CommandPlayer* p,U32 out)
{
    checkChannel(p,out,"AnimCmdBreakBindPose",0x7e);
    appendBreakCommand(*p->output, 13, p->fields[0] + out);
}

// @func 0x00393ec0
void sub_0393ec0(CommandPlayer* p,U32 out)
{
    checkChannel(p,out,"AnimCmdBreakEmptyPose",0x87);
    appendBreakCommand(*p->output, 11, p->fields[0] + out);
}

static void appendCopyCommand(CommandBuffer& buffer, U32 src, U32 dest)
{
    // Q14: Keep offsets in word indices and update the high channel after the full command.
    const U32 index = buffer.count;
    U32* data = buffer.data;
    writeCommandHeader(&data[index], 15, 3);
    data[index + 1] = src;
    data[index + 2] = dest;
    buffer.count = index + 3;
    U32 high = buffer.high > src ? buffer.high : src;
    buffer.high = high > dest ? high : dest;
}

// @func 0x00393f80
void sub_0393f80(CommandPlayer* p,U32 src,U32 dest)
{
    appendCopyCommand(*p->output, p->fields[0] + src, p->fields[0] + dest);
}

// @func 0x00393fd0
void sub_0393fd0(CommandPlayer* p)
{
    sub_0393f80(p,1,0);
}

static void appendRetargetCommand(CommandBuffer& buffer, U32 channel, void* first, void* second)
{
    // Q14: Write the complete payload by word index before advancing the command buffer.
    const U32 index = buffer.count;
    U32* data = buffer.data;
    writeCommandHeader(&data[index], 12, 8);
    data[index + 1] = channel;
    __builtin_memcpy(&data[index + 2], &first, sizeof(first));
    __builtin_memset(&data[index + 4], 0, sizeof(U64));
    __builtin_memcpy(&data[index + 6], &second, sizeof(second));
    buffer.count = index + 8;
    buffer.high = buffer.high > channel ? buffer.high : channel;
}

// @func 0x00394020
void sub_0394020(CommandPlayer* p,void* clip,U32 out,float phase,U32 skeleton)
{
    checkChannel(p,out,"AnimCmdRetarget",0x64);
    void *first,*second;
    float last = frameCountMinusOne(clip);
    bool ok = sub_09f3d50(clip,sub_09d13b0(skeleton),&first,&second,last*phase);
    out += p->fields[0];
    if (ok)
        appendRetargetCommand(*p->output, out, first, second);
    else
        appendBreakCommand(*p->output, 13, out);
}

// @func 0x00394170
void sub_0394170(CommandPlayer* p,U32 blend,U32 base,U32 skeleton)
{
    auto& buffer = *p->output;
    auto* cmd = buffer.data + buffer.count;
    cmd[0] = 0x80016;
    cmd[1] = 0x653ae09b;
    cmd[2] = cmd[3] = 0;
    cmd[5] = blend+p->fields[0];
    cmd[6] = base+p->fields[0];
    cmd[7] = skeleton;
    buffer.count += 8;
}

// Single-joint command player (0x14b03f0), four SQT registers at +0x80.
// @func 0x003941d0
void sub_03941d0(Unk_NetAnimCmdPlayer* p)
{
    p->Unk_NetAnimCmdPlayer::Reset();
    for (U32 i=0; i<4; ++i)
        identity(joint(p,i));
    at<bool>(p,0x144) = false;
}

// @func 0x00394260
void sub_0394260(void* p,U32 a,U32 b,U32 out,U32,float f)
{
    if (at<bool>(p,0x144))
        sub_09f53d0((Unk_AnimXform*)&joint(p,out),(Unk_AnimXform*)&joint(p,a),
                    (Unk_AnimXform*)&joint(p,b),f);
}

// @func 0x003942b0
void sub_03942b0(void* p,U32 a,U32 b,U32 out,U32 mode,float f)
{
    sub_0394260(p,a,b,out,mode,f);
}

// @func 0x00394300
void sub_0394300(void* p,void* clip,U32 out,float phase)
{
    sampleJoint(p,clip,out,phase);
}

// @func 0x003943a0
void sub_03943a0(void*,U32) {}

// @func 0x003943b0
void sub_03943b0(CommandPlayer* p,U32 src,U32 dest)
{
    if (at<U8>(p,0x144))
        joint(p,p->fields[0]+dest) = joint(p,p->fields[0]+src);
}

// @func 0x00394410
void sub_0394410(CommandPlayer* p)
{
    sub_03943b0(p,1,0);
}

// @func 0x00394470
void sub_0394470(Unk_NetAnimCmdPlayer* p)
{
    if (at<U8>(p,0x144))
        p->m_stop = true;
    else
        at<U8>(p,0x144) = 1;
}

// @func 0x00394490
void sub_0394490(void* p,void* clip,U32 out,float phase,U32)
{
    sampleJoint(p,clip,out,phase);
}

// @func 0x00392ca0
void sub_0392ca0(void* self, Character* actor)
{
    using namespace Unk_AnimPlayback;
    I32 index = -1;
    float blend = 1.0f;
    sub_03907d0(self,&index,&blend,at<float>(self,0xb1c8));
    if (index==-1)
        return;

    auto& a = snapshot(self,index);
    auto& b = blend==0 ? a : snapshot(self,index+1);
    auto* target = (Process*)actor;
    U32 bit = at<U32>(g_156feb0,0x14);
    U8* type = at<U8*>(actor,0x38);
    if ((((U64*)(type+0x20))[bit >> 6] >> (bit&63)) & 1) {
        send(target,0x416b9958,boolean((a.field_31c.m_flags|b.field_31c.m_flags)&0x10));
    } else if (a.field_3d8==b.field_3d8) {
        if (b.field_31c.m_flags&4)
            send(target,0x66003995);
        if (b.field_31c.m_flags&8)
            send(target,0xf91520f6);
        U32 first = mode(a.field_31c.m_flags), second = mode(b.field_31c.m_flags);
        U32 state = first<second ? first : second;
        send(target,state==2 ? 0xa3fa7145 : state==1 ? 0xebaa8075 : 0x4831534e);

        Unk_Event event;
        sub_00134e0(&event,0xca049840,nullptr,0);
        auto stateCopy = a.field_3e0.field_49==-1 ? a.field_3e0 : b.field_3e0;
        auto boxed = pointer(&stateCopy);
        RECON_ASSERT(event.m_numParams<64,"m_numParams < kMaxFixedParams",
                      "../../shared/src\\ndlib/process/event.h","PushParam",0xb8);
        event.m_params[event.m_numParams++] = boxed;
        sub_0a72050(&event,target,false);
        sub_0a72680(&event);
        send(target,0x4002db42,boolean(a.field_31c.m_flags & b.field_31c.m_flags & 0x1000));
    }
    send(target,0x883551b9,pointer(&a));
}

// @func 0x00390b40
void CreateAnimCmds(void* self,void* output,void* context,U32 group,U32 channel)
{
    using namespace Unk_AnimPlayback;
    I32 index=-1;
    float blend=1;
    sub_03907d0(self,&index,&blend,at<float>(self,0xb1c8));
    RECON_ASSERT(group<2,"iProcGroup < 2",NET_GENERATOR_PATH,"CreateAnimCmds",0x32e);
    Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(self,0x68),at<U32>(self,0x70));
    auto* out = (CommandBuffer*)output;
    if (index==-1) {
        MsgSetThreadChannel(6);
        sub_0c84a70("NetAnimCmdGenerator::CreateAnimCmds - doesn't have enough snapshots!\n");
        auto* art = GetAnimArtGroup(at<U32>(self,0x80),at<U32>(self,0xb1c0));
        void* resource = art ? sub_0a5c8c0(at<void*>(at<void*>(art,0x30),0x10),at<U32>(self,0xb1c4)) : nullptr;
        if (resource) {
            U32* cmd = out->append(8,5,channel);
            __builtin_memcpy(cmd+1,&resource,8);
            cmd[3] = channel;
            cmd[4] = 0;
        } else {
            out->append(13,2,channel);
        }
        return;
    }
    U32 param = at<U32>(at<void*>(context,0x28),4);
    CommandPlayer player;
    player.table = vt_14b0370+2;
    player.output = out;
    player.field80 = param;

    // A cached result emits opcode 12. A new or dirty slot first replays
    // the snapshot, then records opcode 14 with the same three handles.
    auto* slots = (CacheSlot*)((U8*)self+8);
    for (U32 side=0; side<2; ++side) {
        auto& current = snapshot(self,index+side);
        float time = at<float>(&current,8);
        CacheSlot* slot = slots[0].time==time ? slots :
                          slots[1].time==time ? slots+1 : nullptr;
        bool replay = !slot || slot->dirty;
        if (replay) {
            // The final two arguments at the original call sites are unused by 0x408210.
            ((Unk_NetAnimCmdPlayer*)&player)->sub_0408210(&current,(U8*)self+0x88,channel+side,side);
            if (slot) {
                if (group==1)
                    slot->dirty = false;
            } else {
                float stamp = at<float>(&current,8);
                float other = at<float>(&snapshot(self,index+1-side),8);
                slot = slots;
                if (slot->time==stamp || slot->time==other)
                    ++slot;
                RECON_ASSERT(slot->time!=stamp && slot->time!=other,"false",NET_GENERATOR_PATH,"GetOldestIceSnapshot",0x315);
                slot->time = stamp;
                slot->dirty = true;
            }
        }
        U32* cmd = out->append(replay ? 14 : 12,8,channel+side);
        __builtin_memcpy(cmd+2,slot->info,16);
        __builtin_memcpy(cmd+6,&slot->group[group],8);
    }
    U32* mix = out->append(9,6,channel);
    mix[2] = channel+1;
    mix[3] = channel;
    mix[4] = 1;
    __builtin_memcpy(mix+5,&blend,4);
}

// @func 0x00392040
// AddAnim is the assertion name at 0x392879. It appears to be inlined.
void AddAnim(void* self,void* output)
{
    using namespace Unk_AnimPlayback;
    I32 index=-1;
    float blend=1;
    sub_03907d0(self,&index,&blend,at<float>(self,0xb1c8));
    auto& cache = at<AnimList>(self,0xafa8);
    if (index!=-1) {
        if (!output)
            return;
        auto& current = snapshot(self,index);
        auto& previous = snapshot(self,index+1);
        auto& newer = at<AnimList>(&current,0x18);
        auto& older = at<AnimList>(&previous,0x18);
        bool paired = older.same(newer);
        if (cache.same(older)) {
            float t = (1-blend)*at<float>(&current,8)+blend*at<float>(&previous,8);
            advance(cache,older,newer,paired,(t-at<float>(&previous,8))*30,output);
        } else if (paired) {
            cache.reset();
            for (U32 i=0; i<older.count; ++i) {
                auto& sample = older.items[i];
                float a = newer.items[i].position;
                float b = sample.position;
                bool loop = at<U32>(sample.resource,0x24)&1;
                if ((loop && b-a>0.1f) || a>b)
                    cache.add(sample.id,b<0.15f ? 0.0f : b,true);
                else if (b>a || (loop && a-b>0.1f))
                    cache.add(sample.id,b>0.85f ? 1.0f : b,false);
            }
        }
    }
    for (U32 i=0; i<cache.count; ++i) {
        auto& item = cache.items[i];
        if (item.reverse ? item.position<1 : item.position>0)
            return;
    }
    cache.reset();
}

// @func 0x0038f5a0
void sub_038f5a0(void* self,void* data)
{
    using namespace Unk_AnimPlayback;
    auto& input = *(Unk_NetSnapshot*)data;
    U32 length = input.field_00;
    if (length>at<U32>(self,0xc8))
        return;
    float stamp = at<float>(data,8);
    U64 stream = input.field_10;
    float now = at<I32>(g_156a480,0x250)/300.0f;
    U32& count = at<U32>(self,0xd0);
    U32 index = 0;
    if (count<6) {
        index = count++;
        snapshot(self,index).field_02 = index;
    } else {
        for (U32 i=1; i<count; ++i)
            if (at<float>(&snapshot(self,i),8)<at<float>(&snapshot(self,index),8))
                index = i;
    }
    auto& dst = snapshot(self,index);
    dst.field_00 = length;
    at<float>(&dst,8) = stamp;
    dst.field_04 = (I32)(((now-stamp)<0 ? 0 : (now-stamp))*1000);
    dst.field_31c.m_flags = input.field_31c.m_flags;
    dst.m_frame.Get() = input.m_frame.Get();
    dst.m_dir = input.m_dir;
    __builtin_memcpy((U8*)&dst+0x3b0,(U8*)data+0x3b0,0x18);
    dst.pad_3c8[0] = input.pad_3c8[0];
    __builtin_memcpy(dst.pad_3c8+4,input.pad_3c8+4,12);
    dst.field_3d8 = input.field_3d8 & 15;
    __builtin_memcpy(&dst.field_3e0,&input.field_3e0,0x5c);
    __builtin_memcpy(&dst.field_3e0.field_60,&input.field_3e0.field_60,0x2c);
    dst.field_470 = input.field_470;
    dst.field_480 = input.field_480;
    dst.field_490 = input.field_490;
    auto* t = sub_03f4800(g_15d5d40,owner(self));
    U32 group = at<U32>(self,0x84);
    sub_04083a0(&dst,stream,length,(U8*)self+0x88,group,ownerGroup(self));
    if (t && at<U8>(t,0x1e8))
        dst.field_230.Get() = at<BoundFrame>(owner(self),0xd0);

    CommandPlayer player;
    player.table = vt_14b0288+2;
    auto& list = at<AnimList>(&dst,0x18);
    list.reset();
    player.output = (CommandBuffer*)&list;
    // The owner lookup has observable process access hooks even though
    // the command player only reads its first four arguments.
    ownerGroup(self);
    ((Unk_NetAnimCmdPlayer*)&player)->sub_0408210(&dst,(U8*)self+0x88,0,0);

    bool changed;
    do {
        changed = false;
        for (U32 i=1; i<count; ++i) {
            auto& prev = snapshot(self,i-1);
            auto& next = snapshot(self,i);
            if (at<float>(&next,8)>at<float>(&prev,8)) {
                swapSnapshots(prev,next);
                changed = true;
            }
        }
    } while (changed);
}
