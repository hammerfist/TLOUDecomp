// TU 1074, 0x9bb770..0x9bfda6, 33 functions. No source path string.
// ndlib/anim by neighbour interpolation. Three player animation natives
// reconstructed by p7. Clip fields and overlay remapping from anim-layer.h.
#include "unk/gamelib-script.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include <math.h>

namespace {
inline Unk_AnimCtrl* playerControl(I32 index)
{
    auto* player = (NdGameObject*)g_1524a70.field_00->vf_60(index);
    if (!player || !sub_07dcc00(player))
        return nullptr;
    return (Unk_AnimCtrl*)sub_07dcc00(player);
}

inline float updateRate(Unk_AnimCtrl* ctrl, Unk_AnimOverlays* overlays, U32 name)
{
    auto* entry = sub_09f99e0(ctrl, overlays->sub_09eea90(name));
    if (!entry || entry->field_28->field_22 < 2)
        return 0.0f;
    return entry->field_28->field_1c * entry->field_28->field_24;
}
}

// @func 0x009bdfe0
Unk_ScriptValue sub_09bdfe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    I32 index = it.sub_08119f0(0, g_1520714);
    it.sub_0811b90(g_1520710, g_1520714); // required argument, result discarded
    U32 first = it.sub_0811a90(0, g_1520714);
    U32 second = it.sub_0811a90(0, g_1520714);
    float t = it.NextFloat(0.0f, g_1520714);
    Unk_AnimCtrl* ctrl = playerControl(index);
    if (!ctrl)
        return Unk_SV(0);
    Unk_AnimOverlays* overlays = ctrl->m_pAnimOverlays;
    float a = updateRate(ctrl, overlays, first);
    float b = updateRate(ctrl, overlays, second);
    if (a == 0.0f)
        a = b;
    if (b == 0.0f)
        b = a;
    return Unk_SVFloat((1.0f - t) * a + t * b);
}

// @func 0x009be1c0
Unk_ScriptValue sub_09be1c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    I32 index = it.sub_08119f0(0, g_1520714);
    U32 name = it.sub_0811a90(0, g_1520714);
    // Q14: only the first lookup is tested. The second result supplies the overlays directly.
    auto* player = (NdGameObject*)g_1524a70.field_00->vf_60(index);
    if (!player || !sub_07dcc00(player))
        return Unk_SV(0);
    auto* ctrl = (Unk_AnimCtrl*)sub_07dcc00(player);
    return Unk_SVFloat(updateRate(ctrl, ctrl->m_pAnimOverlays, name));
}

// @func 0x009be2b0
Unk_ScriptValue sub_09be2b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    // Q14: box the phase after the script iterator releases its arguments.
    const auto nextPhase = [&]() -> float {
        ScriptArgIterator it(argc, argv, self, 2);
        I32 index = it.sub_08119f0(0, g_1520714);
        U32 name = it.sub_0811a90(0, g_1520714);
        float phase = it.NextFloat(0.0f, g_1520714);
        float delta = it.NextFloat(0.0f, g_1520714);
        auto* player = (NdGameObject*)g_1524a70.field_00->vf_60(index);
        if (!player || !sub_07dcc00(player))
            return 0.0f;
        auto* ctrl = (Unk_AnimCtrl*)sub_07dcc00(player);
        U32 id = ctrl->m_pAnimOverlays->sub_09eea90(name);
        auto* entry = sub_09f99e0(ctrl, id);
        // Only the stream readiness test wraps the phase.
        if (entry && (entry->field_24 & 4) &&
            sub_09ba3d0(entry, id, fmodf(phase + delta, 1.0f)) == 0.0f)
            return phase;
        return phase + delta;
    };
    return Unk_SVFloat(nextPhase());
}
#include "unk/nd-tu-statics.h"
#include "unk/state-script.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include "unk/startup.h"


// @func 0x009bb770 sym=_ZL11sub_09bb770PcmPKcz


// @func 0x009bb830 sym=_ZL11sub_09bb830PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09bb770,sub_09bb830)

using SV=Unk_ScriptValue;
using BV=Unk_BoxedValue;

// Q14: script numeric arguments store only the low 32 bits of the payload.
template<class T>
inline void setAnimArg(BV& arg, U32 type, T value)
{
    static_assert(sizeof(T) == sizeof(U32), "animation argument width");
    arg.m_type = type;
    __builtin_memcpy(&arg.m_value, &value, sizeof(value));
}

inline void clearAnimArg(BV& arg)
{
    // PushParam ignores m_extra on invalid arguments.
    arg.m_type = 0;
    arg.m_value = 0;
}
U32 sub_07e1a90(NdGameObject*);
U32 sub_07e1ad0(NdGameObject*,bool);
bool sub_07e1bc0(NdGameObject*,U32,U32);
StringId32 sub_0763650(SsInstance*);
SV sub_1039510(float,SV*);
void sub_0bbd5a0(SV*);
bool sub_09e4bd0(U32,const Unk_9f99e0_Entry*,const Locator*,BoundFrame*,const Locator*,Locator*,BoundFrame*);
namespace {
BV sid(U32 x) { return {x,0,3}; }
BV number(float f) { BV v={0,0,6}; __builtin_memcpy(&v.m_value,&f,4); return v; }
BV integer(int x) { return {(U32)x,0,2}; }
BV ptr(void* p) {
    BV v={0,0,13};
    sub_0becb40((void**)&v.m_value,p);
    return v;
}
BV sendAnim(Process* to,U32 msg,BV a={},BV b={},BV c={},BV d={},Process* sender=nullptr)
{
    BV reply;
    sub_0a71ca0(&reply,sender ? sender->m_pHandle : nullptr,sender ? sender->field_8c : 0,msg,
                to ? to->m_pHandle : nullptr,to ? to->field_8c : 0,&a,&b,&c,&d);
    return reply;
}
template<bool write>
inline float blendChannel(U8* base, U32 offset, float value)
{
    float& channel = *reinterpret_cast<float*>(base + offset);
    if (write)
        channel = value;
    return channel;
}

// Q14: specialize each blend operation so its switch reads or writes the field in place.
template<bool write>
inline float accessBlend(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc,argv,self,write ? 3 : 2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float value = write ? it.NextFloat(0,g_1520714) : 0;
    if (p) {
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV reply, a, b, c, d;
        clearAnimArg(a);
        clearAnimArg(b);
        clearAnimArg(c);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0xd0553c74, receiver, receiverId, &a, &b, &c, &d);
        auto* base = reply.m_type ? (U8*)Unk_AsBoxed(&reply)->GetPointer() : nullptr;
        if (!base) {
            it.sub_08118f0(write
                ? "set-animate-blend: FAILED (object '%s' must be a Player or Npc)\n"
                : "get-animate-blend: FAILED (object '%s' must be a Player or Npc)\n", p->vf_30());
        } else {
            switch (id) {
            case 0x56fdbad5: value = blendChannel<write>(base, 0x1c, value); break;
            case 0x523ca762: value = blendChannel<write>(base, 0x20, value); break;
            case 0x5f7f81bb: value = blendChannel<write>(base, 0x24, value); break;
            case 0x5bbe9c0c: value = blendChannel<write>(base, 0x28, value); break;
            case 0x45f9cc09: value = blendChannel<write>(base, 0x2c, value); break;
            case 0x4138d1be: value = blendChannel<write>(base, 0x30, value); break;
            default:
                it.sub_08118f0(write
                    ? "set-animate-blend: FAILED (blend-param must be between 'animate-blend-0 and 'animate-blend-5)\n"
                    : "get-animate-blend: FAILED (blend-param must be between 'animate-blend-0 and 'animate-blend-5)\n");
            }
        }
    }
    return value;
}
// Q14: keep each layer query and its fixed diagnostics in the script callback.
// The float survives the iterator destructor before becoming a script value.
template<U32 message>
inline float readAnim(int argc, SV* argv, const void* self, const char* trace, const char* error)
{
    ScriptArgIterator it(argc, argv, self, 1);
    auto* p = it.sub_0812670(g_1520710, g_1520714);
    auto layer = it.sub_08119f0(2, g_1520714);
    float value = 0;
    if (p) {
        auto* receiver = p->m_pHandle;
        const U32 id = p->field_8c;
        // Q14: the integer occupies the low word. PushParam skips the invalid boxes.
        BV reply, arg, b, c, d;
        setAnimArg(arg, 2, layer);
        clearAnimArg(b);
        clearAnimArg(c);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, message, receiver, id, &arg, &b, &c, &d);
        if (reply.m_type) {
            __builtin_memcpy(&value, &reply.m_value, sizeof(value));
            sub_0776450(&g_1642b90, 1, trace, p->vf_30(), value);
        } else {
            it.sub_08118f0(error, p->vf_30());
        }
    }
    return value;
}
BoundFrame* entryFrame(const Locator& loc,const BoundFrame& ref)
{
    Unk_AllocContext ctx={11};
    return new (&ctx,16) BoundFrame(loc,ref);
}
}
// Empty return in the original (one-byte ret).

// @func 0x009bb950
void sub_09bb950() {}
SV sub_09bb970(int,SV*,const void*,bool,U32*);

// @func 0x009bb960
SV sub_09bb960(int argc,SV* argv,const void* self)
{
    return sub_09bb970(argc,argv,self,false,nullptr);
}

// @func 0x009bc640
SV sub_09bc640(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    auto* instance=it.sub_0813110(g_1520710);
    auto* group=sub_0762560(sub_0761c10(),-1);
    auto* track=sub_0762610(sub_0761c10(),-1);
    if (!instance || !group || !track) return Unk_SV(0);
    struct { U32 m_value; } token={0};   // 8-aligned slot: a one-member object
    auto result=sub_09bb970(argc,argv,self,true,&token.m_value);
    if (*(U32*)&result) {
        ((void (*)(const char*))sub_07748e0)("wait-animate");   // unread label argument [V 0x9bc6f1]
        sub_0bbd5a0(argv);
        return Unk_SV(1);
    }
    it.sub_08118f0("WARNING: Animation '%s' did not play -- waiting one frame to simulate time passing...\n",
                   argc>1 ? "" : "<unspecified>");
    return sub_1039510(1.0f/30,argv);
}

// @func 0x009bc770
SV sub_09bc770(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto name=it.sub_0811a90(0x14c94738,g_1520714);
    float t=it.NextFloat(0,g_1520714);
    if (p && name!=0x14c94738) {
        // Q14: keep each boxed argument in its own slot. Scalar payloads use the low word.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV a, b, c, d, reply;
        setAnimArg(a, 3, name);
        setAnimArg(b, 6, t);
        clearAnimArg(c);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0xb5ff3f9, receiver, receiverId, &a, &b, &c, &d);
    }
    return Unk_SV(0);
}

// @func 0x009bc8a0
SV sub_09bc8a0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto* ref=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float phase=it.NextFloat(0,g_1520714);
    auto ap=ref->GetLocatorWs();
    Locator loc;
    if (!sub_09dcbd0(sub_07dcc00(p),id,&ap,&loc,false,phase)) {
        it.sub_08118f0("get-rotated-ap-ref: Unable to find rotated entry location from animation '%s' for object '%s'\n","",p->vf_30());
        return Unk_SV((U64)ref);
    }
    // Q14: the allocation context has its own slot after the two locators.
    Unk_AllocContext ctx = {11};
    auto* result = new (&ctx, 16) BoundFrame(loc, *ref);
    auto skel=p->vf_2c0(nullptr);
    auto* anim=sub_09f99e0(sub_07dcc00(p),id);
    Locator out;
    Locator start = p->m_boundFrame.GetLocatorWs();
    sub_09e4bd0(skel,anim,&start,ref,&loc,&out,result);
    return Unk_SV((U64)result);
}

// @func 0x009bca60
SV sub_09bca60(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto* ref=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float frame=it.NextFloat(0,g_1520714);
    auto* ctrl=p ? sub_07dcc00(p) : nullptr;
    if (!ctrl) return Unk_SV(0);
    float duration=sub_09dc500(sub_09f99e0(sub_07dcc00(p),id));
    auto* anim=sub_09f99e0(ctrl,id);
    if (!anim) {
        it.sub_08118f0("get-best-entry-phase: missing animation %s!","");
        return Unk_SV(0);
    }
    auto pos=((BoundFrame*)((U8*)p+0xd0))->GetLocatorWs().m_pos;
    auto ap=ref->GetLocatorWs();
    auto skel=p->vf_2c0(nullptr);
    BoundFrame origin(ap,Unk_Binding());
    return Unk_SVFloat(GetPhaseForAlignPosition(skel,anim,&pos,&origin,frame/30/duration,1));
}

// @func 0x009bcc30
SV sub_09bcc30(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,5);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto* ref=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    float phase=it.NextFloat(0,g_1520714);
    if (!p || !id || !ref) {
        it.sub_08118f0("get-animation-entry: Returning (0,0,0) to avoid a crash! (animation '%s' object '%s')\n","",p ? p->vf_30() : "");
        static BoundFrame fallback;
        return Unk_SV((U64)&fallback);
    }
    auto ap=ref->GetLocatorWs();
    Locator loc;
    if (sub_09dcbd0(sub_07dcc00(p),id,&ap,&loc,flag,phase)) {
        auto* result=entryFrame(loc,*ref);
        if (it.sub_0811990(result)) return Unk_SV((U64)result);
    }
    it.sub_08118f0("get-animation-entry: Unable to find entry location from animation '%s' for object '%s'\n","",p->vf_30());
    return Unk_SV((U64)ref);
}

// @func 0x009bce30
SV sub_09bce30(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    auto* ap=it.sub_0811b90(g_1520710,g_1520714);
    if (p && ap) {
        // Q14: pass the pointer in the first box and clear the other three separately.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV a, b, c, d, reply;
        a.m_type = 13;
        sub_0becb40((void**)&a.m_value, ap);
        clearAnimArg(b);
        clearAnimArg(c);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0x6d7dd92d, receiver, receiverId, &a, &b, &c, &d);
    }
    return Unk_SV(0);
}

// @func 0x009bcf60
SV sub_09bcf60(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    if (p && sub_07dcc00(p) && sub_09f99e0(sub_07dcc00(p),id))
        return Unk_SV(1);
    return Unk_SV(0);
}

// @func 0x009bd010
SV sub_09bd010(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    int layer=it.sub_08119f0(2,g_1520714);
    float t=it.NextFloat(0,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    if (p) {
        sub_0776450(&g_1642b90,1,"stop-animating %s",p->vf_30());
        // Q14: keep each boxed argument in its own slot. Scalar payloads use the low word.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV reply, a, b, c, d;
        setAnimArg(a, 2, layer);
        setAnimArg(b, 6, t);
        setAnimArg(c, 3, id);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0xd9cb0c6d, receiver, receiverId, &a, &b, &c, &d);
        const U8 ok = reply.m_type ? U8(reply.m_value) : 1;
        if (!ok)
            it.sub_08118f0("%s: FAILED (object '%s')\n",it.sub_0811900(),p->vf_30());
    }
    return Unk_SV(0);
}

// @func 0x009bd1b0
SV sub_09bd1b0(int argc,SV* argv,const void* self)
{
    accessBlend<true>(argc, argv, self);
    return Unk_SV(0);
}

// @func 0x009bd3b0
SV sub_09bd3b0(int argc,SV* argv,const void* self)
{
    return Unk_SVFloat(accessBlend<false>(argc, argv, self));
}

// @func 0x009bd5b0
SV sub_09bd5b0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    float value=it.NextFloat(1,g_1520714);
    int layer=it.sub_08119f0(2,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    if (p) {
        sub_0776450(&g_1642b90,1,"set-animation-speed: '%s' set to %g",p->vf_30(),value);
        // Q14: read the recipient first, then write the low word of each numeric argument.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV a, b, c, d, reply;
        setAnimArg(a, 6, value);
        setAnimArg(b, 2, layer);
        setAnimArg(c, 3, id);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0xaf4a581f, receiver, receiverId, &a, &b, &c, &d);
    }
    return Unk_SV(0);
}

// @func 0x009bd730
SV sub_09bd730(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    float value=it.NextFloat(0,g_1520714);
    int layer=it.sub_08119f0(2,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    if (p) {
        sub_0776450(&g_1642b90,1,"set-animation-phase: '%s' set to %g",p->vf_30(),value);
        // Q14: read the recipient first, then write the low word of each numeric argument.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV a, b, c, d, reply;
        setAnimArg(a, 6, value);
        setAnimArg(b, 2, layer);
        setAnimArg(c, 3, id);
        clearAnimArg(d);
        sub_0a71ca0(&reply, nullptr, 0, 0x8c87ce3f, receiver, receiverId, &a, &b, &c, &d);
    }
    return Unk_SV(0);
}

// @func 0x009bd8a0
SV sub_09bd8a0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    float value=it.NextFloat(1,g_1520714);
    float t=it.NextFloat(0,g_1520714);
    int layer=it.sub_08119f0(2,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (p) {
        sub_0776450(&g_1642b90,1,"set-animation-layer-fade: '%s' set to %g",p->vf_30(),value);
        // Q14: keep each boxed argument in its own slot. Scalar payloads use the low word.
        auto* receiver = p->m_pHandle;
        const U32 receiverId = p->field_8c;
        BV a, b, c, d, reply;
        setAnimArg(a, 6, value);
        setAnimArg(b, 6, t);
        setAnimArg(c, 2, layer);
        setAnimArg(d, 3, id);
        sub_0a71ca0(&reply, nullptr, 0, 0x48582245, receiver, receiverId, &a, &b, &c, &d);
    }
    return Unk_SV(0);
}

// @func 0x009bda40
SV sub_09bda40(int argc,SV* argv,const void* self)
{
    return Unk_SVFloat(readAnim<0x269cfceb>(argc, argv, self,
        "get-animation-speed: '%s' = %g",
        "get-animation-speed: '%s': Unable to determine speed of animation, assuming 0.0\n"));
}

// @func 0x009bdbe0
SV sub_09bdbe0(int argc,SV* argv,const void* self)
{
    return Unk_SVFloat(readAnim<0x5516acb>(argc, argv, self,
        "get-animation-phase: '%s' = %g",
        "get-animation-phase: '%s': Unable to determine phase of animation, assuming 0.0\n"));
}

// @func 0x009bdd80
SV sub_09bdd80(int argc,SV* argv,const void* self)
{
    return Unk_SVFloat(readAnim<0xf946d2c9>(argc, argv, self,
        "get-animation-frame: '%s' = %g",
        "get-animation-frame: '%s': Unable to determine frame of animation, assuming 0.\n"));
}

// @func 0x009bdf20
SV sub_09bdf20(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    if (!p || !sub_07dcc00(p)) return Unk_SVFloat(-1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto* anim=sub_09f99e0(sub_07dcc00(p),id);
    return Unk_SVFloat(anim ? sub_09dc500(anim) : -1);
}

// @func 0x009be400
SV sub_09be400(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(p ? sub_07e1a90(p) : 0);
}

// @func 0x009be470
SV sub_09be470(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    bool flag=it.sub_08119d0(true,g_1520714);
    return Unk_SV(p ? sub_07e1ad0(p,flag) : 0);
}

// @func 0x009be500
SV sub_09be500(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto name=it.sub_0811a90(0,g_1520714);
    bool any=it.sub_08119d0(false,g_1520714);
    return Unk_SV(p && name && sub_07e1bc0(p,name,any ? 0 : 0x7339d08c));
}

// @func 0x009be5c0
SV sub_09be5c0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    // Q14: keep each boxed argument in its own slot. Scalar payloads use the low word.
    auto* sender = GetContextProcess();
    auto* senderRec = sender ? sender->m_pHandle : nullptr;
    const U32 senderId = sender ? sender->field_8c : 0;
    auto* receiver = p ? p->m_pHandle : nullptr;
    const U32 receiverId = p ? p->field_8c : 0;
    BV a, b, c, d, reply;
    setAnimArg(a, 3, id);
    clearAnimArg(b);
    clearAnimArg(c);
    clearAnimArg(d);
    sub_0a71ca0(&reply, senderRec, senderId, 0xc1f3f991, receiver, receiverId, &a, &b, &c, &d);
    return Unk_SV(0);
}

// @func 0x009be6f0
SV sub_09be6f0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    // Q14: keep each null exit separate from the overlay query.
    if (!p) return Unk_SV(0);
    auto* ctrl = (Unk_AnimCtrl*)sub_07dcc00(p);
    if (!ctrl || !ctrl->m_pAnimOverlays) return Unk_SV(0);
    return Unk_SV(ctrl->m_pAnimOverlays->sub_09ee180(id, true));
}

extern int g_1647b98;
U32 sub_0be8610(U32,const char*,bool);

// @func 0x009bb970
SV sub_09bb970(int argc,SV* argv,const void* self,bool wait,U32* nameOut)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* obj=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    const char* name=obj ? obj->vf_30() : "<null>";
    if (nameOut) *nameOut=id;
    auto* ctrl=obj ? sub_07dcc00(obj) : nullptr;
    Unk_SsAnimateParams a;
    a.m_flags|=0x80;
    a.m_animId=id;
    auto* anim=ctrl ? sub_09f99e0(ctrl,id) : nullptr;
    auto* track=(U8*)sub_0762610(sub_0761c10(),-1);
    if (track && wait) {
        a.m_flags|=0x18;
        a.field_30=*(int16_t*)(*(U8**)(track+0x18)+4);
    }
    if (obj) a.field_34=1;
    auto flag=[&](unsigned bit,bool set) {
        a.m_flags=(a.m_flags & ~(1u<<bit)) | (unsigned(set)<<bit);
    };
    while (it.m_index<(U32)(argc-1)) {
        auto index=it.m_index;
        int type=it.sub_08119f0(-1,g_1520714);
        switch (type) {
        case 0: flag(19,it.sub_08119d0(false,g_1520714)); break;
        case 1: flag(13,it.sub_08119d0(false,g_1520714)); break;
        case 2: flag(18,it.sub_08119d0(false,g_1520714)); break;
        case 4: flag(14,it.sub_08119d0(false,g_1520714)); break;
        case 5: a.field_50=it.sub_08119f0(0,g_1520714); break;
        case 6: a.field_3c=it.sub_08119f0(0,g_1520714); break;
        case 7: a.m_apRefChannel=it.sub_0811a90(0,g_1520714); break;
        case 8: a.m_cutsceneId=it.sub_0811a90(0,g_1520714); break;
        case 9: flag(16,it.sub_08119d0(false,g_1520714)); break;
        case 10: flag(8,it.sub_08119d0(false,g_1520714)); break;
        case 11: flag(3,!it.sub_08119d0(false,g_1520714)); break;
        case 12: flag(4,!it.sub_08119d0(false,g_1520714)); break;
        case 13: flag(15,it.sub_08119d0(false,g_1520714)); break;
        case 15: a.m_endPhase=it.NextFloat(1,g_1520714); break;
        case 16: a.field_34=it.sub_08119f0(a.field_34,g_1520714); break;
        case 17: a.m_fadeIn=it.NextFloat(0,g_1520714); break;
        case 18: a.field_20=it.sub_0811a10(2,g_1520714); break;
        case 19: a.m_fadeOut=it.NextFloat(0,g_1520714); break;
        case 20: flag(1,it.sub_08119d0(false,g_1520714)); break;
        case 21: flag(2,it.sub_08119d0(false,g_1520714)); break;
        case 22: flag(12,it.sub_08119d0(false,g_1520714)); break;
        case 23: flag(22,it.sub_08119d0(false,g_1520714)); break;
        case 24: a.m_layer=it.sub_08119f0(0,g_1520714); break;
        case 25: a.field_60=it.NextFloat(1,g_1520714); break;
        case 26: a.field_58=it.sub_0811a90(0,g_1520714); break;
        case 27: flag(0,it.sub_08119d0(false,g_1520714)); break;
        case 28: a.m_fadeInOverride=it.NextFloat(0,g_1520714); break;
        case 29: a.m_fadeOutOverride=it.NextFloat(0,g_1520714); break;
        case 30: flag(11,it.sub_08119d0(false,g_1520714)); break;
        case 31: flag(6,it.sub_08119d0(false,g_1520714)); break;
        case 32: flag(10,it.sub_08119d0(false,g_1520714)); break;
        case 33: a.field_38=it.sub_08119f0(0,g_1520714); break;
        case 34: a.field_64=it.NextFloat(-1,g_1520714); break;
        case 35: a.field_1c=it.NextFloat(-1,g_1520714); break;
        case 36: a.field_74=it.sub_0811a90(0,g_1520714); break;
        case 39: a.m_startPhase=it.NextFloat(0,g_1520714); break;
        case 40: a.m_startMode=it.sub_08119f0(0,g_1520714); break;
        case 41: a.field_44=it.NextFloat(0,g_1520714); break;
        case 42: a.field_40=it.sub_08119f0(0,g_1520714); break;
        case 43: a.field_5c=it.NextFloat(11,g_1520714); break;
        case 44: flag(17,it.sub_08119d0(false,g_1520714)); break;
        case 45: flag(5,it.sub_08119d0(false,g_1520714)); break;
        case 46: ((U32*)&a.field_48)[0]=it.sub_08119f0(0,g_1520714); break;
        case 47: ((U32*)&a.field_48)[1]=it.sub_08119f0(0,g_1520714); break;
        case 3: {
            it.sub_0811a90(0,g_1647b98);
            auto* ref=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
            if (ref && ref->sub_0a7b770()) OverrideApOrigin(&a,*ref);
            else if (ref) it.sub_08118f0("%s: arg %u: (animate-arg ap-ref) -- invalid bound-frame!\n",it.sub_0811900(),index);
            break;
        }
        case 14:
        case 38: {
            float frame=it.NextFloat(0,g_1520714);
            if (anim && frame>=0 && anim->field_28) {
                float phase=sub_09dc0e0(anim->field_28,frame);
                if (type==14) a.m_endPhase=phase;
                else a.m_startPhase=phase;
            }
            break;
        }
        case 37:
            a.m_speed=it.NextFloat(1,g_1520714);
            if (!__builtin_isfinite(a.m_speed)) {
                it.sub_08118f0("%s - FAILED (%s '%s') : Invalid data for (animate-arg speed-pct) parameter\n",it.sub_0811900(),name,"");
                return Unk_SV(0);
            }
            break;
        default: it.sub_08118f0("%s: Arg %u: invalid argument type\n",it.sub_0811900(),index);
        }
    }
    if (it.m_index!=(U32)argc) it.sub_08118f0("%s - invalid anim argument pair\n",it.sub_0811900());
    auto* instance=sub_07624b0(sub_0761c10(),-1);
    if (instance) a.field_54=sub_0763650(instance);
    if (a.m_speed==0 && ctrl && anim && (a.m_startPhase==0 || a.m_startPhase==1) && (((U8*)anim)[0x24]&4)) {
        if (a.m_startPhase==1) {
            if (!sub_09f99e0(ctrl,sub_0be8610(id,"-chunk-last",true))) {
                it.sub_08118f0("%s: Anim '%s' needs 'Embed Last Chunk' checked\n",it.sub_0811900(),"");
                return Unk_SV(0);
            }
        } else a.m_animId=sub_0be8610(id,"-chunk-0",true);
    }
    if (a.field_1c>-1) {
        if (!(a.m_flags&(1u<<20))) {
            it.sub_08118f0("%s: Anim '%s' has search for start max phase, but no ApReference!\n",it.sub_0811900(),"");
            return Unk_SV(0);
        }
        auto* entry=sub_09f99e0(ctrl,id);
        if (entry) {
            auto pos=((BoundFrame*)((U8*)obj+0xd0))->GetLocatorWs().m_pos;
            a.m_startPhase=GetPhaseForAlignPosition(obj->vf_2c0(nullptr),entry,&pos,&a.m_apReference,a.field_1c,1);
        } else it.sub_08118f0("%s: Anim '%s' not found!\n",it.sub_0811900(),"");
    }
    auto* sender=GetContextProcess();
    BV args=ptr(&a), empty={};
    args.m_type=15;
    sub_0a72150(sender ? sender->m_pHandle : nullptr,sender ? sender->field_8c : 0,&g_176fe00,
                0x9a3f435,obj ? obj->m_pHandle : nullptr,obj ? obj->field_8c : 0,&args,&empty,&empty,&empty);
    return Unk_SV(1);
}

#include <float.h>
class Unk_DebugLabelBase {
public:
    Unk_DebugLabelBase(const Unk_Vec4& pos,const U32& color,float scale)
        : m_pos(pos),m_color(color),m_scale(scale),m_flag(false) {}
    virtual const char* GetText()=0;
    Unk_Vec4 m_pos;
    U32 m_color;
    float m_scale;
    bool m_flag;
};
class Unk_DebugLabel : public Unk_DebugLabelBase {
public:
    Unk_DebugLabel(const Unk_Vec4& pos,const U32& color,float scale,const char* fmt,...);
    virtual const char* GetText();
    char m_text[0x100];
};

using Anim=Unk_9f99e0_Entry;
void AnimateJoints(const Unk_Mat44*,Unk_AnimSkelInfo*,Anim*,const int*,int,Unk_Mat44*,float,void*,void*,void*);
namespace {
struct Names { int count; const U32* data; };
struct Weights { int count; const float* data; };
Locator sampleLoc(const Unk_Mat44& source)
{
    Unk_Mat44 m=source;
    for (int i=0; i<3; ++i) m.row[i].m=_mm_blend_ps(m.row[i].m,_mm_setzero_ps(),8);
    m.row[3].m=_mm_blend_ps(m.row[3].m,_mm_set1_ps(1),8);
    Locator loc;
    loc.m_pos=m.row[3];
    sub_0cd1060(&loc.m_rot,m);
    return loc;
}
Unk_Mat44* sampleAnim(Unk_AnimSkelInfo* skel,Anim* entry,const int* joints,int n,float t)
{
    auto* out=new Unk_Mat44[n+1];
    Unk_Mat44 base;
    for (int i=0; i<4; ++i) {
        base.row[i].m=_mm_setzero_ps();
        base.row[i].m[i]=1;
    }
    AnimateJoints(&base,skel,entry,joints,n+1,out,t*entry->field_28->field_22,nullptr,nullptr,nullptr);
    return out;
}
__m128 relativePos(const Locator& root,const Locator& pt)
{
    return UnkQ_InvRotate(root.m_rot.m,pt.m_pos.m-root.m_pos.m);
}
__m128 worldPos(const Locator& root,__m128 pt)
{
    return root.m_pos.m+UnkQ_Rotate(root.m_rot.m,pt);
}
float distance1074(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
bool validateArgs(ScriptArgIterator& it,NdGameObject* p,bool ok,const Names* names,const Weights* weights,bool pose)
{
    auto* op=pose ? "calculate-pose-error" : "calculate-anim-error";
    if (!ok) it.sub_08118f0("%s: No animation%s specified!\n",op,pose ? "" : "s");
    else if (!names || names->count<=0) it.sub_08118f0("%s: Joints symbol-array #f or has no elements!\n",op);
    else if (weights && weights->count!=names->count)
        it.sub_08118f0("%s: Weights float-array has different number of elements than joints symbol-array.\n",op);
    else return p!=nullptr;
    return false;
}
}

// @func 0x009be7a0
SV sub_09be7a0(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,5);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float phase=it.NextFloat(0,g_1520714);
    bool mirror=it.sub_08119d0(false,g_1520714);
    auto* names=(Names*)it.sub_0811b90(g_1520710,g_1520714);
    auto* weights=(const Weights*)it.sub_0811b70(nullptr,g_1520714);
    bool debug=it.sub_08119d0(false,g_1520714);
    if (!validateArgs(it,p,id!=0,names,weights,true)) return Unk_SVFloat(FLT_MAX);
    auto* ctrl=sub_07dcc00(p);
    auto* cache=(const Unk_AnimDataSub28*)sub_09f8930(ctrl);
    auto* anim=sub_09f99e0(ctrl,id);
    if (!anim) {
        it.sub_08118f0("calculate-pose-error: Could not find animation '%s'!\n","");
        return Unk_SVFloat(FLT_MAX);
    }
    Unk_AllocContext ctx={11};
    PushAllocator(&ctx,"",0,"");
    auto* skel=sub_09d13b0(*(U32*)((U8*)anim+0x40));
    int* ids=new int[names->count+1];
    int* indices=new int[names->count+1];
    int n=0;
    for (int i=0; i<names->count; ++i) {
        int j=sub_07e00e0(p,names->data[i]);
        if (j<0) it.sub_08118f0("calculate-pose-error: Could not find joint '%s' in joint cache!\n","");
        else { ids[n]=j; indices[n++]=i; }
    }
    float sum=0;
    if (!n) it.sub_08118f0("calculate-pose-error: No valid joints!\n");
    else {
        ids[n]=indices[n]=0;
        auto* pose=sampleAnim(skel,anim,ids,n,phase);
        auto root=sampleLoc(pose[n]);
        auto& current=*(const Locator*)sub_09f6a80(cache,0);
        for (int i=0; i<n; ++i) {
            float weight=weights ? weights->data[indices[i]] : 1;
            auto a=relativePos(current,*(const Locator*)sub_09f6a80(cache,ids[i]));
            if (mirror) a[0]=-a[0];
            auto b=relativePos(root,sampleLoc(pose[i]));
            float error=weight*distance1074(a-b);
            if (debug) {
                auto pos=worldPos(current,a);
                auto world=((BoundFrame*)((U8*)p+0xd0))->GetLocatorWs();
                auto other=worldPos(world,worldPos(root,b));
                Unk_DebugLabel label(pos+(other-pos)*_mm_set1_ps(0.5f),0xff00ffff,0.5f,"%s %s: %f","","",error);
            }
            sum+=error;
        }
    }
    PopAllocator();
    return Unk_SVFloat(sum);
}

// @func 0x009bf020
SV sub_09bf020(int argc,SV* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,6);
    auto* p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float time=it.NextFloat(0,g_1520714);
    auto id2=it.NextStringId(g_1520710,g_1520714);
    float time2=it.NextFloat(0,g_1520714);
    auto* names=(Names*)it.sub_0811b90(g_1520710,g_1520714);
    auto* weights=(const Weights*)it.sub_0811b70(nullptr,g_1520714);
    if (!validateArgs(it,p,id && id2,names,weights,false)) return Unk_SVFloat(FLT_MAX);
    auto* ctrl=sub_07dcc00(p);
    sub_09f8930(ctrl);
    auto* a=sub_09f99e0(ctrl,id);
    auto* b=sub_09f99e0(ctrl,id2);
    if (!a || !b) {
        it.sub_08118f0("calculate-anim-error: Could not find animation '%s'!\n","");
        return Unk_SVFloat(FLT_MAX);
    }
    Unk_AllocContext ctx={11};
    PushAllocator(&ctx,"",0,"");
    auto* sa=sub_09d13b0(*(U32*)((U8*)a+0x40));
    auto* sb=sub_09d13b0(*(U32*)((U8*)b+0x40));
    int n=names->count;
    auto* ids=new int[n+1];
    auto* valid=new bool[n];
    for (int i=0; i<n; ++i) {
        int j=sub_07e00e0(p,names->data[i]);
        if (j<0) it.sub_08118f0("calculate-anim-error: Could not find joint '%s' in joint cache!\n","");
        // The invalid-joint path rejoins before these two stores.
        ids[i]=j;
        valid[i]=true;
    }
    ids[n]=0;
    auto* poseA=sampleAnim(sa,a,ids,n,time);
    auto* poseB=sampleAnim(sb,b,ids,n,time2);
    auto rootA=sampleLoc(poseA[n]),rootB=sampleLoc(poseB[n]);
    float sum=0;
    for (int i=0; i<n; ++i) {
        if (!valid[i]) continue;
        float weight=weights ? weights->data[i] : 1;
        auto first=relativePos(rootA,sampleLoc(poseA[i]));
        auto second=relativePos(rootB,sampleLoc(poseB[i]));
        sum+=weight*distance1074(first-second);
    }
    PopAllocator();
    return Unk_SVFloat(sum);
}


// @func 0x009bf890
void sub_09bf890()
{
    static Unk_ScriptNativeRecord records[28];
    RECON_REGISTER_NATIVE(records[0],"animate",sub_09bb960);
    RECON_REGISTER_NATIVE(records[1],"wait-animate",sub_09bc640);
    RECON_REGISTER_NATIVE(records[2],"facial-animate",sub_09bc770);
    RECON_REGISTER_NATIVE(records[3],"get-rotated-ap-ref",sub_09bc8a0);
    RECON_REGISTER_NATIVE(records[4],"get-best-entry-phase",sub_09bca60);
    RECON_REGISTER_NATIVE(records[5],"get-animation-entry",sub_09bcc30);
    RECON_REGISTER_NATIVE(records[6],"update-ap-ref",sub_09bce30);
    RECON_REGISTER_NATIVE(records[7],"has-anim?",sub_09bcf60);
    RECON_REGISTER_NATIVE(records[8],"stop-animating",sub_09bd010);
    RECON_REGISTER_NATIVE(records[9],"set-animate-blend",sub_09bd1b0);
    RECON_REGISTER_NATIVE(records[10],"get-animate-blend",sub_09bd3b0);
    RECON_REGISTER_NATIVE(records[11],"set-animation-speed",sub_09bd5b0);
    RECON_REGISTER_NATIVE(records[12],"set-animation-phase",sub_09bd730);
    RECON_REGISTER_NATIVE(records[13],"set-animation-layer-fade",sub_09bd8a0);
    RECON_REGISTER_NATIVE(records[14],"get-animation-speed",sub_09bda40);
    RECON_REGISTER_NATIVE(records[15],"get-animation-phase",sub_09bdbe0);
    RECON_REGISTER_NATIVE(records[16],"get-animation-frame",sub_09bdd80);
    RECON_REGISTER_NATIVE(records[17],"get-animation-duration",sub_09bdf20);
    RECON_REGISTER_NATIVE(records[18],"player-lerp-anim-update-rate",sub_09bdfe0);
    RECON_REGISTER_NATIVE(records[19],"player-get-anim-update-rate",sub_09be1c0);
    RECON_REGISTER_NATIVE(records[20],"player-anim-streaming-phase",sub_09be2b0);
    RECON_REGISTER_NATIVE(records[21],"get-object-anim-state",sub_09be400);
    RECON_REGISTER_NATIVE(records[22],"get-object-anim",sub_09be470);
    RECON_REGISTER_NATIVE(records[23],"object-anim-playing?",sub_09be500);
    RECON_REGISTER_NATIVE(records[24],"simple-gesture",sub_09be5c0);
    RECON_REGISTER_NATIVE(records[25],"set-overlay-set",sub_09be6f0);
    RECON_REGISTER_NATIVE(records[26],"calculate-pose-error",sub_09be7a0);
    RECON_REGISTER_NATIVE(records[27],"calculate-anim-error",sub_09bf020);
}
