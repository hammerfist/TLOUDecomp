// process-char-cloth.cpp
//
// TU 819, 18 functions, 0x007eb550 .. 0x007ed331.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/process-char-cloth.cpp
//
// What it is: ProcessCharCloth (an NdMultiAttachable carrying a cloth simulation) and the
// script natives cloth-set-world-scale / cloth-set-wind-scale.
//
// Reconstructed here: constructor, destructors, factory, accessors, the cloth-event
// predicate, both natives and the static initialiser. Also reconstructed:
// Init 0x7eb6a0, vf_668 0x7eb9e0, vf_350 0x7ebd50, vf_348 0x7ec150, event handler 0x7ec440.
//
// Names with image evidence: ProcessCharCloth (type record), cloth-set-world-scale,
// cloth-set-wind-scale (native registrations).  Class declaration:
// src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// UNRESOLVED: unk/gamelib-script.h cannot be included next to unk/game-object.h (both
// declare sub_07cd6c0 with different return types), so the parts of ScriptArgIterator
// used here are repeated from it (same layout, same members).
class ScriptArgIterator
{
public:
    U32              m_argc;
    U32              pad_04;
    Unk_ScriptValue* m_argv;
    U32              m_index;
    U32              m_expected;
    const void*      m_self;
    const char*      m_name;
    U64              pad_28;

    ScriptArgIterator(int argc, Unk_ScriptValue* argv, const void* self, int expected);   // 0x8118a0
    ~ScriptArgIterator();                                                                  // 0x811930
    float    NextFloat(float def, int advance);            // 0x811a70
    U32      sub_0811a90(U32 def, int advance);
    Process* sub_0812890(int required, int advance);       // game object by id
};
extern int g_1520710;   // 1: "required"
extern int g_1520714;   // 1: "advance"
#ifndef RECON_REGISTER_NATIVE
#define RECON_REGISTER_NATIVE(rec, name, func)                         do {                                                                   Unk_ScriptNativeFn fn_ = (func);                                   sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true));     } while (0)
#endif

// ---- callees outside this TU (roles INFERRED) ----
void sub_0a360b0(void* pRegistry, I32 id);                 // release an id
extern U8 g_172e520[];                                      // id registry
void sub_0bca420(uint32_t nameId, uint8_t* addr, const uint8_t* value, uint32_t priority,
                 const int32_t* duration, float blend);     // settings.cpp: timed setting (1 byte)
void sub_0bca690(uint32_t nameId, float* addr, const float* value, uint32_t priority,
                 const int32_t* duration, float blend);     // settings.cpp: timed setting (float) [I]
void sub_0a71ca0(void* pOut, I32 a2, I32 a3, StringId32 msg, Unk_ProcessHandleRec* rec, U32 pid,
                 const Unk_BoxedValue* p0, const Unk_BoxedValue* p1, const Unk_BoxedValue* p2,
                 const Unk_BoxedValue* p3);                 // send an event
extern U8 g_15f7683[];                                        // setting byte (name 0x4e0696e9)
extern U8 g_16e18f0[];                                      // settings block; +0x6c wind scale (name 0x258ef637)

Unk_TypeRecord         g_16464a8;
Unk_ScriptNativeRecord g_1646538;   // "cloth-set-world-scale"
Unk_ScriptNativeRecord g_1646550;   // "cloth-set-wind-scale"

// @func 0x007eb550
// UNRESOLVED: +0x6a8..+0x6c0 belong to NdMultiAttachable (TU 823), whose constructor is
// inlined here; written through raw offsets until that class declares its fields.
ProcessCharCloth::ProcessCharCloth()
{
    *(U64*)((U8*)this + 0x6a8) = 0;
    *(U32*)((U8*)this + 0x6b0) = 0;
    *(U64*)((U8*)this + 0x6b8) = 0;
    field_6c0 = 0;
    field_6d0[0] = 0;
    field_6d0[1] = 0;
    field_6e0 = 0;
    __builtin_memset(&field_6e4, 0, 13);
    field_6f4 = 1.0f;
    for (int i = 0; i < 4; i++)
        field_6f8[i] = 0;
    field_718 = 0;
    field_720 = -1;
    field_724 = -1;
}

// @func 0x007eb600 sym=_ZN16ProcessCharClothD2Ev
// @func 0x007eb650 sym=_ZN16ProcessCharClothD0Ev
ProcessCharCloth::~ProcessCharCloth()
{
    if (field_720 != -1) {
        sub_0a360b0(g_172e520, field_720);
        field_720 = -1;
    }
}

// @func 0x007ec430
U32 ProcessCharCloth::vf_4c8()
{
    return field_724;
}

// @func 0x007ece40 sym=_ZL24ProcessCharCloth_FactoryPvS_
// Name: DB 'ProcessCharCloth::$TypeFactory' [string-evidence: type record].
static void* ProcessCharCloth_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ProcessCharCloth));
    return new (b) ProcessCharCloth();
}

// @func 0x007ecf10
// INFERRED: is the event one of the cloth messages?  (NdDrawableObject forwards these
// to its props.)
bool sub_07ecf10(const Unk_Event* pEvent)
{
    switch (pEvent->m_message) {
    case 0x6262ca4e: case 0x6f7bf7a7: case 0x7b3a70c1: case 0xcc394467: case 0xe0f8ddab:
    case 0x06ab7515: case 0x1e8ed5be: case 0xf2fc6dce: case 0xf6e1067e: case 0x3a7f24da:
    case 0x42b90e92: case 0xeab205f0: case 0xf12948c3: case 0x267b0136: case 0x341f9da3:
    case 0x04a510f4: case 0x05c54076:
        return true;
    default:
        return false;
    }
}

// @func 0x007ed000
// INFERRED: empty function (no references found).
void sub_07ed000()
{
}

// @func 0x007ed010
// Native cloth-set-world-scale (object, scale [, a3]): sends event 0x4a510f4 (scale,
// a3) to the object; for user name 0xa5a63e9b also sets setting 0x4e0696e9 for 30 frames.
static Unk_ScriptValue ClothSetWorldScale(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* p = it.sub_0812890(g_1520710, g_1520714);
    const float scale = it.NextFloat(-1.0f, g_1520714);
    const U32 a3 = it.sub_0811a90(0, g_1520714);
    if (p && scale >= 0.0f) {
        if (p->field_30 == 0xa5a63e9b) {
            U8 one = 1;
            I32 frames = 30;
            g_15f7683[0] = 1;
            sub_0bca420(0x4e0696e9, g_15f7683, &one, 100, &frames, 1.0f);
        }
        Unk_BoxedValue v0, v1, v2, v3;
        *(float*)&v0.m_value = scale;
        v0.m_type = 6;
        v1.m_value = a3;
        v1.m_type = 3;
        v2.m_value = 0;
        v2.m_type = 0;
        v3.m_value = 0;
        v3.m_type = 0;
        U8 result[0x10];
        sub_0a71ca0(result, 0, 0, 0x4a510f4, p->m_pHandle, p->field_8c, &v0, &v1, &v2, &v3);
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x007ed190
// Native cloth-set-wind-scale (scale): global wind scale (setting 0x258ef637, 30 frames).
static Unk_ScriptValue ClothSetWindScale(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float scale = it.NextFloat(-1.0f, g_1520714);
    if (scale >= 0.0f) {
        I32 frames = 30;
        float* p = (float*)(g_16e18f0 + 0x6c);
        *p = scale;
        sub_0bca690(0x258ef637, p, &scale, 100, &frames, 1.0f);
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x007ed230
U32 ProcessCharCloth::vf_4d0()
{
    return field_720;
}

// @func 0x007ed240
void ProcessCharCloth::vf_4d8(U64 a1)
{
    field_720 = (I32)a1;
}

// @func 0x007ed250
U32 ProcessCharCloth::vf_508()
{
    return 1;
}

// @func 0x007ed260 sym=_GLOBAL__sub_I_process_char_cloth.cpp
// Static initialiser: type "ProcessCharCloth" (parent NdMultiAttachable, 0x40000) and the
// two natives.
static void RegisterTypes()
{
    static const char kName[] = "ProcessCharCloth";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16464a8, (void*)kName, id, ProcessCharCloth_Factory, 0x40000,
                StringToStringId("NdMultiAttachable", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16464a8, g_1520448);
    RECON_REGISTER_NATIVE(g_1646538, "cloth-set-world-scale", ClothSetWorldScale);
    RECON_REGISTER_NATIVE(g_1646550, "cloth-set-wind-scale", ClothSetWindScale);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init819 { Unk_Init819() { RegisterTypes(); } } s_init819;
}  // namespace


#include <stdio.h>
#include "unk/char-cloth.h"
#include "unk/assert.h"

#define PCC_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/process-char-cloth.cpp"
template<class T> static inline T& PCC(void* p,unsigned offset) { return *(T*)((U8*)p+offset); }
static inline Process* PCCParent(void* obj,unsigned off)
{
    return Unk_ProcessFromHandle(PCC<Unk_ProcessHandleRec*>(obj,off),PCC<U32>(obj,off+8));
}
static inline Unk_AnimDataSub28* PCCJoints(Process* p)
{
    return (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00((NdGameObject*)p));
}
template<class F> static inline void PCCEach(void* obj,F fn)
{
    auto* body=PCC<Unk_CompositeBody*>(obj,0x210);
    if (body) for (U32 i=0;i<body->field_38;i++) fn((Unk_ClothBody*)sub_091a360(body,i));
}

// @func 0x007eb6a0
I32 ProcessCharCloth::vf_60(Unk_ProcessSpawnInfo* info)
{
    field_6e8=0;
    __builtin_memset(field_6ec,0,5);
    field_6f4=1;
    __builtin_memset(field_6f8,0,32);
    field_718=0;
    field_720=-1;
    void* data=PCC<void*>(info,0x28);
    if (data) field_6f4=PCC<float>(data,0x7c);
    int status=NdMultiAttachable::vf_60(info);
    if (status>0) return status;
    if (PCC<int>(this,0x548)==-1) {
        vf_260();
        sub_0bedc00("Cloth object '%s' could not find its attach-joint!\n","");
        return 0xcf10002;
    }
    sub_09f8750(sub_07dcc00(this),16);
    if (vf_658()) {
        vf_260();
        sub_0bedc00("Cloth object '%s' has rigid body collision (not supported)!\n","");
        return 0xcf10002;
    }
    Unk_CompositeBodyDesc desc;
    __builtin_memset(&desc,0,sizeof desc);
    desc.field_50=1;
    desc.field_54=-1;
    desc.field_59=desc.field_5b=desc.field_70=1;
    desc.field_10=8;
    desc.m_pOwner=this;
    FindClothPrototypes(this,&desc);
    if (desc.m_numCloths) {
        void* proto=LookupPointerOrDefault(PCC<U32>(PCC<void*>(info,0x28),0x78),nullptr);
        for (U32 i=0;i<desc.m_numCloths;++i) desc.m_pClothInst[i]=proto;
    }
    PCC<Process*>(&desc,0x30)=PCCParent(this,0x3e0);
    vf_380((U64)&desc);
    if (field_210) PCC<U8>(field_210,0)&=0x7f;
    PCC<U8>(this,0x6a0)=1;
    auto* parent=(NdGameObject*)PCCParent(this,0x3e0);
    if (parent) {
        if (!(PCC<U8>(this,0x54c)&128)) {
            char name[512];
            snprintf(name,sizeof name,"ProcessCharCloth (%s)",parent->vf_30());
            sub_0a6ef30(this,name);
        }
        field_724=parent->vf_4c8();
    } else field_724=NdGameObject::vf_4c8();
    PCC<U8>(this,0x43)|=2;
    return status;
}

// @func 0x007eb9e0
void ProcessCharCloth::vf_668()
{
    auto& frame=PCC<BoundFrame>(this,0xd0);
    frame.GetLocatorWs();
    bool sound=false;
    if (auto* parent=PCCParent(this,0x3e0)) {
        sound=sub_0bebb00(PCC<Unk_TypeRecord*>(parent,0x38),0xa5a63e9b);
        Locator loc=PCC<BoundFrame>(parent,0xd0).GetLocatorWs();
        bool finite=true;
        for (int i=0;i<4;i++) {
            if (i<3 && !__builtin_isfinite(loc.m_pos.m[i])) finite=false;
            if (!__builtin_isfinite(loc.m_rot.m[i])) finite=false;
        }
        RECON_ASSERT(finite,"IsFinite(loc)",PCC_FILE,"UpdateRoot",0xb7);
        RECON_ASSERT(sub_0c6e5d0(loc.m_rot),"IsNormal(loc.GetRotation())",PCC_FILE,"UpdateRoot",0xb8);
        sub_07cdd90(loc);
    }
    frame.GetLocatorWs();
    auto& duration=PCC<float>(this,0x6fc);
    if (!(duration>0)) return;
    auto& elapsed=PCC<float>(this,0x6f8);
    elapsed+=GetProcessDeltaTime();
    auto& from=PCC<__m128>(this,0x700);
    auto& to=PCC<__m128>(this,0x710);
    float t=1;
    if (elapsed>=duration) {
        duration=elapsed=0;
        from=to;
    } else t=elapsed/duration;
    __m128 wind=from+(to-from)*_mm_set1_ps(t);
    PCCEach(this,[&](Unk_ClothBody* cloth){ PCC<__m128>(cloth,0xa0)=wind*_mm_set1_ps(field_6f4); });
    if (sound) {
        float speed=UnkV_SafeSqrt(UnkV_Dot3(wind,wind))[0]*.2f;
        float volume=speed>0?(speed<1?speed:1):0;
        sub_0718dc0(&g_1622210,"player-wind",volume);
        sub_070d390(&g_1622210,63,(int)(volume*127));
    }
}

static inline __m128 PCCCross(__m128 a,__m128 b)
{
    __m128 v=a*_mm_permute_ps(b,9)-_mm_permute_ps(a,9)*b;
    return _mm_permute_ps(v,9);
}

// @func 0x007ec150
void ProcessCharCloth::vf_348()
{
    NdMultiAttachable::vf_348();
    Process* target=PCCParent(this,0x6a8);
    if (!target) return;
    I32 a=sub_07e00e0(target,PCC<U32>(this,0x6b8));
    I32 b=sub_07e00e0(this,PCC<U32>(this,0x6bc));
    auto* other=PCCJoints(target);
    auto* own=PCCJoints(this);
    int parent=sub_09f6e20(own,b);
    __m128 pos=sub_09f6a80(other,a)->m;
    pos[1]+=PCC<float>(this,0x6e4);
    auto* joint=(const Locator*)sub_09f6a80(own,parent);
    __m128 diff=pos-joint->m_pos.m,q=joint->m_rot.m;
    auto xform=sub_09f6900(own)[b];
    auto& t=PCC<float>(this,0x6c0);
    auto& start=PCC<__m128>(this,0x6d0);
    if (t==-1) { start=xform.m_trans.m; t=0; }
    float dt=GetProcessDeltaTime();
    t+=field_6e0?-dt:dt;
    if (t<=0 && field_6e0) {
        PCC<U64>(this,0x6a8)=0;
        PCC<U32>(this,0x6b0)=0;
        t=0;
    }
    t=t>0?(t<1?t:1):0;
    if (field_6e0) start=xform.m_trans.m+_mm_set1_ps(t)*(start-xform.m_trans.m);
    else {
        __m128 u=PCCCross(diff,q);
        __m128 delta=u*_mm_set1_ps(q[3])+PCCCross(u,q);
        start+=_mm_set1_ps(t)*((diff+(delta+delta))-start);
    }
    xform.m_trans.m=start;
    sub_09f7160(own,b,&xform);
    sub_09f71b0(own,b);
}


// @func 0x007ebd50
void ProcessCharCloth::vf_350()
{
    auto* body=(Unk_CompositeBody*)field_210;
    U32 count=body?body->field_38:0;
    float dt=GetProcessDeltaTime();
    if (count && dt>.00001f) {
        U32 protoId=PCC<U32>(this,0x6ec);
        auto& bound=field_6ec[4];
        if (bound && (!field_6e8 || !protoId)) {
            bound=0;
            for (U32 i=0;i<count;++i)
                if (void* cloth=sub_091a360(body,i)) sub_08ee1f0((Unk_ClothBody*)cloth);
        } else if (!bound && field_6e8 && protoId) {
            Process* source=sub_07eaa10(field_6e8);
            auto* proto=(Unk_ClothColliderProto*)LookupPointerOrDefault(protoId,nullptr);
            if (source && proto) {
                bound=1;
                for (U32 i=0;i<count;++i)
                    if (void* cloth=sub_091a360(body,i)) sub_08ee1d0((Unk_ClothBody*)cloth,source,proto);
            }
        }
        if (auto* parent=PCCParent(this,0x3e0)) {
            auto* pose=(Locator*)PCCJoints(parent)->m_10;
            Locator* other=nullptr;
            if (bound) {
                auto* source=sub_07eaa10(field_6e8);
                if (source && sub_07dcc00(source) && PCCJoints(source))
                    other=(Locator*)PCCJoints(source)->m_10;
            }
            for (U32 i=0;i<body->field_38;++i) {
                auto* cloth=(Unk_ClothBody*)sub_091a360(body,i);
                auto& col=PCC<Unk_ClothCollider*>(cloth,0x158);
                if (!col) continue;
                Locator root=sub_08ecbc0(cloth);
                Unk_Vec4 step(_mm_set1_ps(GetProcessDeltaTime()));
                sub_08e5240(col,&root,pose,&step);
                if (other) col->sub_08e6020(sub_08ecbc0(cloth),other);
                if (g_16e18f0[0x198]) sub_08e61b0(col,sub_09f6910(PCCJoints(parent)));
            }
        }
    }
    NdAttachableObject::vf_350();
}

// @func 0x007ec440
void ProcessCharCloth::vf_78(Unk_Event* event)
{
    auto* args=event->m_params;
    int count=event->m_numParams;
    auto word=[args](int i) { return PCC<U32>(args+i,0); };
    auto scalar=[args](int i) { return PCC<float>(args+i,0); };
    auto wind=[&]() { return _mm_setr_ps(scalar(0),scalar(1),scalar(2),scalar(1)); };
    auto applyWind=[this](Unk_ClothBody* c) {
        PCC<__m128>(c,0xa0)=PCC<__m128>(this,0x700)*_mm_set1_ps(field_6f4);
        PCC<U8>(c,0x4f4)=1;
    };
    switch (event->m_message) {
    case 0x7b3a70c1:
        RECON_ASSERT(count==2,"event.GetNumParams() == 2",PCC_FILE,"EventHandler",0x256);
        if (field_6e8!=word(0)) {
            field_6ec[4]=0;
            field_6e8=word(0);
            PCC<U32>(this,0x6ec)=word(1);
        }
        break;
    case 0x42b90e92:
        field_6e8=PCC<U32>(this,0x6ec)=0;
        break;
    case 0xeab205f0:
        break;
    case 0xe0f8ddab:
        PCCEach(this,[](Unk_ClothBody* c){ PCC<U8>(c,0x4f6)=0; });
        break;
    case 0x1e8ed5be: {
        if (count<3) break;
        auto* rec=PCC<Unk_ProcessHandleRec*>(args,0);
        U32 id=PCC<U32>(args,8);
        if (!Unk_ProcessFromHandle(rec,id)) { field_6e0=1; break; }
        auto& t=PCC<float>(this,0x6c0);
        t=t>=0 && PCCParent(this,0x6a8)?0.f:-1.f;
        PCC<Unk_ProcessHandleRec*>(this,0x6a8)=rec;
        PCC<U32>(this,0x6b0)=id;
        field_6e0=0;
        if (Unk_ProcessFromHandle(rec,id)) {
            PCC<U32>(this,0x6b8)=word(1);
            PCC<U32>(this,0x6bc)=word(2);
            field_6e4=count>=4?word(3):0;
        }
        break;
    }
    case 0xf6e1067e:
        if (count>=3) {
            PCC<__m128>(this,0x700)=PCC<__m128>(this,0x710)=wind();
            field_6f8[0]=0;
            PCCEach(this,applyWind);
        }
        break;
    case 0xf12948c3:
        if (count>=4) {
            auto& start=PCC<__m128>(this,0x700);
            auto& end=PCC<__m128>(this,0x710);
            auto& elapsed=PCC<float>(this,0x6f8);
            auto& duration=PCC<float>(this,0x6fc);
            if (duration>0) start+=_mm_set1_ps(elapsed/duration)*(end-start);
            elapsed=0;
            duration=scalar(3);
            end=wind();
            PCCEach(this,applyWind);
        }
        break;
    case 0x341f9da3:
        if (count>0) {
            void* data=((BoxedValue*)args)->GetPointer();
            if (PCC<U32>(data,16)==PCC<U32>(PCC<void*>(sub_07e0050(this),24),24))
                PCCEach(this,[data](Unk_ClothBody* c) {
                    PCC<__m128>(c,0x90)=_mm_loadu_ps((float*)data);
                    PCC<U8>(c,0x4f5)=1;
                    PCC<float>(c,0x500)=PCC<float>(data,20);
                });
        }
        break;
    case 0x05c54076:
    case 0x3a7f24da: {
        bool flag=event->m_message==0x3a7f24da;
        PCCEach(this,[flag](Unk_ClothBody* c){ PCC<U8>(c,0x4f7)=flag; });
        break;
    }
    case 0x6262ca4e:
        if (count>=2) {
            U32 owner=vf_260(),edge=word(0);
            bool enabled=PCC<U8>(args+1,0)!=0;
            if (count>=3 && word(2)) { field_6e8=word(2); field_6ec[4]=0; }
            if (count>=4 && word(3) && owner!=word(3)) break;
            PCCEach(this,[&](Unk_ClothBody* c){ SetColliderEdgeEnabled(c,edge,enabled); });
        }
        break;
    case 0x6f7bf7a7:
        if (count>0) PCCEach(this,[&](Unk_ClothBody* c){ PCC<U16>(c,0x4fe)=word(0); });
        break;
    case 0xcc394467:
        if (count>0) PCCEach(this,[&](Unk_ClothBody* c){ PCC<float>(c,0x50c)=scalar(0); });
        break;
    case 0x06ab7515:
        PCCEach(this,[](Unk_ClothBody* c){ PCC<float>(c,0x504)=-1; });
        break;
    case 0xf2fc6dce:
        PCCEach(this,[](Unk_ClothBody* c){ PCC<U8>(c,0x4f2)=1; });
        break;
    case 0x267b0136:
        PCCEach(this,[](Unk_ClothBody* c){ PCC<U8>(c,0x4f0)=1; });
        break;
    case 0x04a510f4:
        if (count>0) {
            U32 owner=vf_260();
            if (count>=2 && word(1) && owner!=word(1)) break;
            PCCEach(this,[&](Unk_ClothBody* c){ PCC<float>(c,0x504)=scalar(0); });
        }
        break;
    default:
        NdMultiAttachable::vf_78(event);
        break;
    }
}
