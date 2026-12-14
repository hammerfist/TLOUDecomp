// shared/src/ailib/agent/ai-character-snapshot.cpp (TU 692, 0x6d21e0..0x6d27d0, 6 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// AiCharacterSnapshot: the process snapshot of an AI character (type record g_1615080,
// 0x6e0 bytes, parent "CharacterSnapshot").  RefreshSnapshot (0x6d2290) copies the
// character's state into it including navigation and smoke data.
//
// Names with image evidence: AiCharacterSnapshot, CharacterSnapshot (type names passed to
// the type registration), RefreshSnapshot (assert function name).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // ProcessSnapshot, sub_0beb8e0, StringToStringId, __cxa_atexit
#include "unk/ndlib-util.h"   // Unk_TypeRecord

extern Unk_TypeRecord g_1615080;   // AiCharacterSnapshot type record

class AiCharacterSnapshot : public ProcessSnapshot
{
public:
    virtual void vf_08(I64 delta, uintptr_t lo, uintptr_t hi);

    U8    pad_58[0x280];
    void* m_2d8;    // +0x2d8 relocatable pointers [V]
    void* m_2e0;    // +0x2e0
    void* m_2e8;    // +0x2e8
    void* m_2f0;    // +0x2f0
};

// In-range pointer relocation (see the relocate idiom in docs/toolchain.md).
#define UNK_RELOCATE(field)                                         \
    {                                                               \
        char* q = (char*)(field);                                   \
        if (q < (char*)hi && q >= (char*)lo && q)                   \
            (field) = (void*)(q + delta);                           \
    }

// @func 0x006d21e0
// Slot 1 (relocate): the base snapshot, then four pointers.  Shared by two vtables.
void AiCharacterSnapshot::vf_08(I64 delta, uintptr_t lo, uintptr_t hi)
{
    ProcessSnapshot::vf_08(delta, lo, hi);
    UNK_RELOCATE(m_2d8);
    UNK_RELOCATE(m_2e0);
    UNK_RELOCATE(m_2e8);
    UNK_RELOCATE(m_2f0);
}

// Is-a test written with the byte offset the image computes ((index >> 3) & ~7).
static inline bool Unk_IsA(const void* pRecord, const Unk_TypeRecord* pClass)
{
    U64 index = pClass->m_index;
    U64 word = *(const U64*)((const U8*)pRecord + 0x20 + ((index >> 3) & 0x1ffffff8));
    return (word >> (index & 63)) & 1;
}

// @func 0x006d26d0
// Checked downcast; caller sub_0011170.
AiCharacterSnapshot* sub_06d26d0(ProcessSnapshot* pSnapshot)
{
    if (!pSnapshot)
        return NULL;
    return Unk_IsA(pSnapshot->m_pTypeRecord, &g_1615080) ? (AiCharacterSnapshot*)pSnapshot : NULL;
}

// @func 0x006d2710
// Caller sub_06d2c80.
Unk_TypeRecord* sub_06d2710()
{
    return &g_1615080;
}

// @func 0x006d2720
// Const variant of the checked downcast (no callers found).
const AiCharacterSnapshot* sub_06d2720(const ProcessSnapshot* pSnapshot)
{
    if (!pSnapshot)
        return NULL;
    return Unk_IsA(pSnapshot->m_pTypeRecord, &g_1615080) ? (const AiCharacterSnapshot*)pSnapshot : NULL;
}

// @func 0x006d2760 sym=_GLOBAL__sub_I_ai_character_snapshot.cpp
// Static initialiser: type "AiCharacterSnapshot" (parent "CharacterSnapshot", no factory,
// 0x6e0 bytes).
static void RegisterTypes()
{
    static const char kName[] = "AiCharacterSnapshot";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1615080, (void*)kName, id, NULL, 0x6e0, StringToStringId("CharacterSnapshot", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1615080, g_1520448);
}
static struct Unk_Init692 { Unk_Init692() { RegisterTypes(); } } s_init692;

#include "unk/game-object.h"
#include "unk/assert.h"
struct Unk_BlackListTime
{
    I32 m_value;
};

class Unk_BlackList
{
public:
    enum { kMaxPoints = 4 };

    void Clear();
    void Remove(int i);
    void Add(const Unk_Vec4& point, const Unk_BlackListTime& time, float radius);
    bool Contains(const Unk_Vec4& point) const;
    void Expire(const Unk_BlackListTime& now);

    Unk_Vec4 m_points[kMaxPoints];      // +0x00
    float    m_radiusSq[kMaxPoints];    // +0x40
    I32      m_numPoints;               // +0x50
    I32      m_times[kMaxPoints];       // +0x54
};


struct Unk_NavCharacter;
struct Unk_NavControl;
struct Unk_ActionPack;
bool sub_0867170(Unk_NavCharacter*);
Unk_Vec4 sub_086a310(const Unk_NavCharacter*);
const Unk_ActionPack* sub_0868840(const Unk_NavCharacter*);
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
Unk_ProcessFrames sub_086b8b0(const Character*);
bool sub_086b7d0(const Unk_NavCharacter*);
bool sub_086b880(const Unk_NavCharacter*);
float sub_0870f40(Process*,bool);
Unk_BlackList* sub_06d1fd0(Character*);
template<class R,class... A> static R call692(Character* p,int slot,A... args) {
    return ((R(*)(Character*,A...))(*(void***)p)[slot/8])(p,args...);
}

// @func 0x006d2290
void sub_06d2290(Character* p,ProcessSnapshot* snapshot) {
    const char* file="c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/agent/ai-character-snapshot.cpp";
    RECON_ASSERT(snapshot,"pSnapshot",file,"RefreshSnapshot",0x1d);
    auto s=(U8*)sub_06d26d0(snapshot);
    auto nav=(Unk_NavCharacter*)p;
    *(U16*)(s+0x654)=0;
    *(U32*)(s+0x250)=0;
    *(float*)(s+0x2d0)=sub_0870f40((Process*)p,false);
    *(U32*)(s+0x658)=0;
    *(Unk_ProcessHandle*)(s+0x170)=call692<Unk_ProcessHandle>(p,0xb98);
    if(((U8*)p)[0x144]&2) s[0x655]|=4;
    if(call692<bool>(p,0x6c0)) s[0x655]|=8;
    auto frame=(BoundFrame*)((U8*)p+0xd0);
    if(sub_0867170(nav)) {
        s[0x654]|=32;
        auto parent=frame->GetParentSpace();
        auto v=sub_086a310(nav);
        ((Unk_Vec4*)(s+0x320))->m=_mm_add_ps(parent->m_pos.m,UnkQ_Rotate(parent->m_rot.m,v.m));
    }
    auto list=sub_06d1fd0(p);
    for(int i=0;i<list->m_numPoints;i++) {
        ((Unk_Vec4*)(s+0x470))[i]=list->m_points[i];
        ((float*)(s+0x600))[i]=list->m_radiusSq[i];
    }
    *(U16*)(s+0x65c)=list->m_numPoints;
    auto smoke=sub_07c4000();
    auto& count=*(U16*)(s+0x65e);
    count=smoke->sub_07c4400();
    RECON_ASSERT(count<20,"aiCharacterSnapshot.m_numSmokeBombs < 20",file,"RefreshSnapshot",0x46);
    for(int i=0;i<count;i++) {
        ((Unk_Vec4*)(s+0x330))[i]=smoke->sub_07c4450(i);
        ((float*)(s+0x5b0))[i]=smoke->sub_07c44b0(i);
    }
    if(auto a=call692<U32*>(p,0x850)) *(U32*)(s+0x674)=a[3];
    if(auto a=sub_0868840(nav)) *(U32*)(s+0x670)=((const U32*)a)[3];
    *(Locator*)(s+0x230)=*frame->GetParentSpace();
    if(auto control=sub_08693c0(nav)) {
        auto data=*(U8**)((U8*)control+0x80);
        *(U8**)(s+0x160)=data+0xe20;
        *(U8**)(s+0x168)=data;
        *(float*)(s+0x190)=1.f / *(float*)(data+0x3890);
        *(Unk_Vec4*)(s+0x180)=*(Unk_Vec4*)(data+0x3880);
        *(void**)(s+0x158)=call692<void*>(p,0x9d0,0);
        *(float*)(s+0x194)=call692<float>(p,0x9e0,0);
        *(Unk_Vec4*)(s+0x1a0)=call692<Unk_Vec4>(p,0x9d8,0);
    }
    *(U32*)(s+0x6d0)=*(U32*)((U8*)p+0x5a0);
    *(I32*)(s+0x6d4)=sub_086b8b0(p).m_value;
    s[0x6d8]=(s[0x6d8]&~1)|sub_086b7d0(nav);
    s[0x6d8]=(s[0x6d8]&~2)|(sub_086b880(nav)?2:0);
    s[0x1b2]=((U8*)p)[0x178];
    p->Character::RefreshSnapshot(snapshot);
}
