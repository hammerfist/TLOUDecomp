// TU 450, 0x4226c0..0x4230a5, 16 functions. Reconstructed by net5.
// No source path string. Between net-event-carry-object.cpp and net-event-character-move.cpp.
// Event names from g_14b1150, payload layouts from the paired stream slots.
#include "unk/net-world-event.h"

// NetEventGiveItem, type 100, vtable 0x14b3778.
// @func 0x004226c0
void sub_04226c0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3778, 100, false, false);
}

// @func 0x004226f0
void sub_04226f0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&p->at<U32>(0x14));
    bs->sub_0bff9c0(&p->at<U32>(0x18));
    bs->sub_0c00d50(&p->at<U32>(0x1c));
    bs->sub_0bff980(&p->at<U16>(0x20));
}

// @func 0x00422740
void sub_0422740(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfeb40(p->at<U32>(0x14));
    bs->sub_0bfeb40(p->at<U32>(0x18));
    bs->sub_0c00d40(p->at<U32>(0x1c));
    bs->sub_0bfe8b0(p->at<U16>(0x20));
}

// @func 0x00422780
void sub_0422780(Unk_NetWorldEvent* p, U32 from, U32 to, U32 item, I32 count)
{
    p->at<U32>(0x14) = from;
    p->at<U32>(0x18) = to;
    p->at<U32>(0x1c) = item;
    p->at<U16>(0x20) = count<1 ? 1 : (count>65535 ? 65535 : count);
}

// @func 0x004227c0
void sub_04227c0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* target = sub_03f1850(g_15d5d40,p->at<U32>(0x18));
    if (!target || !target->vf_18())
        return;
    auto* actor = GetPlayer(Unk_ItemPlayerIndex(target));
    auto* from = sub_03f1850(g_15d5d40,p->at<U32>(0x14));
    if (!actor || !from)
        return;
    auto* item = (U32*)sub_045a0d0(p->at<U32>(0x1c));
    if (!item) {
        sub_0776d40(&g_1642b90,"NetEventGiveItem attempted to receive unknown item or recipe %s\n","");
        return;
    }
    auto*& inventory = *(void**)((U8*)actor+0x11c0);
    using Check = bool(*)(void*,U32);
    if (Unk_NetVSlot<Check>(inventory,0xe8)(inventory,p->at<U32>(0x1c))) {
        sub_04229d0((Process*)actor,from,true);
        return;
    }
    using Give = void(*)(void*,U32,U32,bool,bool,bool);
    Unk_NetVSlot<Give>(inventory,0x80)(inventory,p->at<U32>(0x1c),p->at<U16>(0x20),true,false,false);
    sub_0017270(g_1565d90,0x49f56abe,actor,nullptr,&g_16207d0,nullptr);
    const char* name = sub_038ae20(target,from);
    const char* label = sub_0be50f0(&g_1a89460,item[1]);
    char text[128] = {};
    U32 count = p->at<U16>(0x20);
    sub_0be58a0(&g_1a89460,text,128,0x1815edb7,count ? count : 1,0,name,label,nullptr);
    auto icon = sub_0af54e0(item[2],0);
    I32 duration = 1200;
    auto* hud = (Unk_GameHud*)(g_1512a10 + Unk_ItemPlayerIndex(target)*0x5f0ull);
    sub_0612d50(hud,2,text,&icon,-1,&duration);
    sub_04229d0((Process*)actor,from,false);
}

// @func 0x004229d0
void sub_04229d0(Process* actor, Unk_NetPlayerTracker* target, bool received)
{
    auto* t = sub_03f42e0(g_15d5d40,(Process*)actor);
    if (!target || !t)
        return;
    auto* p = Unk_AllocWorldEvent(0x20,8);
    sub_0422c20(p);
    U32 id = t->vf_00();
    sub_0422cd0(p,id,target->vf_00(),received);
    if (target->vf_18())
        Unk_NetVSlot<void(*)(void*,void*)>(p,0x20)(p,nullptr);
    else
        sub_03f72e0(g_15d5d40,p,target->vf_00());
    p->release();
}

// @func 0x00422ae0
void sub_0422ae0(Character* actor, Unk_NetPlayerTracker* target, U32 item, I32 count)
{
    auto* t = sub_03f42e0(g_15d5d40,(Process*)actor);
    if (!target || !t)
        return;
    auto* p = Unk_AllocWorldEvent(0x28,8);
    sub_04226c0(p);
    U32 id = t->vf_00();
    sub_0422780(p,id,target->vf_00(),item,count);
    if (target->vf_18())
        Unk_NetVSlot<void(*)(void*,void*)>(p,0x20)(p,nullptr);
    else
        sub_03f72e0(g_15d5d40,p,target->vf_00());
    p->release();
}

// NetEventItemReceived, type 101, vtable 0x14b37d0.
// @func 0x00422c20
void sub_0422c20(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b37d0, 101, false, false);
}

// @func 0x00422c50
void sub_0422c50(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&p->at<U32>(0x14));
    bs->sub_0bff9c0(&p->at<U32>(0x18));
    bs->sub_0bff920(&p->at<bool>(0x1c));
}

// @func 0x00422c90
void sub_0422c90(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfeb40(p->at<U32>(0x14));
    bs->sub_0bfeb40(p->at<U32>(0x18));
    bs->sub_0bfe6b0(p->at<bool>(0x1c));
}

// @func 0x00422cd0
void sub_0422cd0(Unk_NetWorldEvent* p, U32 from, U32 to, bool received)
{
    p->at<U32>(0x14) = from;
    p->at<U32>(0x18) = to;
    p->at<bool>(0x1c) = received;
}

// @func 0x00422ce0
void sub_0422ce0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* target = sub_03f1850(g_15d5d40,p->at<U32>(0x18));
    if (!target || !target->vf_18())
        return;
    auto* other = sub_03f1850(g_15d5d40,p->at<U32>(0x14));
    if (!other)
        return;
    sub_038a7e0(target,false);
    bool rejected = p->at<bool>(0x1c);
    U64 pair;
    if (rejected) {
        pair = sub_038a010(target);
    } else {
        pair = sub_038a050(target);
        sub_0438130(target,nullptr,0x1b9ca468,1);
        if (sub_0384e30(target)) {
            if (sub_0381160(Unk_ItemPlayerIndex(target))) {
                U32 index = sub_045a070((U32)pair);
                if (index<=55) {
                    U8* data = sub_0381140(Unk_ItemPlayerIndex(target));
                    U16& count = ((U16*)(data+0x380))[index];
                    if (count)
                        --count;
                }
            }
        } else if (auto* actor = Unk_ProcessFromHandle(target->field_08,target->field_10)) {
            void* inventory = *(void**)((U8*)actor+0x11c0);
            if (inventory)
                Unk_NetVSlot<void(*)(void*,U32,I32)>(inventory,0x98)(inventory,0x9d6d748c,1);
        }
    }
    if (!(U32)pair)
        return;
    auto* item = (U32*)sub_045a0d0((U32)pair);
    if (!item)
        return;
    const char* name = sub_038ae20(target,other);
    const char* label = sub_0be50f0(&g_1a89460,item[1]);
    I32 count = (I32)(pair>>32);
    char text[128] = {};
    sub_0be58a0(&g_1a89460,text,128,rejected ? 0x7590d488 : 0xb7b387fa,
                count>0 ? count : 1,0,name,label,nullptr);
    U32 id = sub_008aa00(item,0);
    auto* hud = (Unk_GameHud*)(g_1512a10 + Unk_ItemPlayerIndex(target)*0x5f0ull);
    auto icon = sub_0af54e0(id,0);
    I32 duration = 900;
    sub_0612d50(hud,2,text,&icon,-1,&duration);
}

// @func 0x00423070
void sub_0423070(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventGiveItem
}

// @func 0x00423080
void sub_0423080(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00423090
void sub_0423090(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventItemReceived
}

// @func 0x004230a0
void sub_04230a0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}
