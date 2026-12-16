// Reconstruction of TU 691 (0x6d1e80..0x6d21d5, 25 functions).
// Reconstruction by o55-gunk-5.
// No source-path string (no asserts); the TU sits among the ailib TUs (agent/ai-character-
// snapshot.cpp is TU 692) and registers the type "AiCharacter" (parent "NavCharacter"), so it is
// most likely ailib's AiCharacter source, but the file name is not evidenced.
//
// Contents of the TU: the AiCharacter type factory (abstract: returns NULL), two identical
// checked casts, the constructor (0x6d1f10: NavCharacter constructor 0x8672c0, vptr 0x14d67e8,
// black list at +0xa60), the destructors and several slots of the AiCharacter vtable
// (0x14d67e8, about 0x16a slots), inline NavCharacter header functions shared with another
// vtable (0x14e4f50), two black-list helpers and the static initialiser.
//
// Names with image evidence: AiCharacter, NavCharacter (type names passed to the registration).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"      // Process, Unk_TypeRecordIsA, sub_0beb8e0, StringToStringId, __cxa_atexit
#include "unk/ndlib-util.h"   // Unk_TypeRecord
#include "unk/ailib.h"        // g_1614ff0, sub_06d1e90, sub_06d1ed0

// @func 0x006d1e80 sym=_ZL23AiCharacter_TypeFactoryPvS_
// Name: DB 'AiCharacter::$TypeFactory' [string-evidence].  AiCharacter is abstract: no object
// is created.
__attribute__((used)) static void* AiCharacter_TypeFactory(void* a, void* pMem)
{
    (void)a;
    (void)pMem;
    return NULL;
}

// @func 0x006d1e90
// Checked downcast to AiCharacter (caller 0x469eb0).  UNRESOLVED: one of 0x6d1e90 / 0x6d1ed0 is
// presumably the const overload (identical code); both keep Process* here.
Process* sub_06d1e90(Process* p)
{
    return p != NULL && Unk_TypeRecordIsA(p->field_38, &g_1614ff0) ? p : NULL;
}

// @func 0x006d1ed0
// Same code (caller 0x6e0de0, potential-targets.cpp).
Process* sub_06d1ed0(Process* p)
{
    return p != NULL && Unk_TypeRecordIsA(p->field_38, &g_1614ff0) ? p : NULL;
}

// @func 0x006d2160 sym=_GLOBAL__sub_I_tu_0691.cpp
// Static initialiser: type "AiCharacter" (parent "NavCharacter", factory above; 0x10000 passed
// as the record's +0x60 value).
static void RegisterTypes()
{
    const char* kName = "AiCharacter";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1614ff0, (void*)kName, id, AiCharacter_TypeFactory, 0x10000,
                StringToStringId("NavCharacter", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1614ff0, g_1520448);
}
static struct Unk_Init691 { Unk_Init691() { RegisterTypes(); } } s_init691;

#include "unk/game-object.h"
#include <string.h>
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
struct Unk_Npc;
void sub_08672c0(Unk_NavCharacter*);
void sub_0867600(void*);
I32 sub_08677a0(Character*,Unk_ProcessSpawnInfo*);
void sub_08685d0(Character*,I64,uintptr_t,uintptr_t);
void sub_086cb90(Character*);
extern void* vt_14d67e8[];

// @func 0x006d1fd0
Unk_BlackList* sub_06d1fd0(Character* p) {return (Unk_BlackList*)((U8*)p+0xa60);}

// @func 0x006d1f10
void sub_06d1f10(Character* p) {
    sub_08672c0((Unk_NavCharacter*)p);
    *(void***)p=vt_14d67e8+2;
    sub_06d1fd0(p)->Clear();
}

// @func 0x006d1f50
void sub_06d1f50(Character* p) { sub_0867600(p); }

// @func 0x006d1f60
void sub_06d1f60(Character* p) { sub_0867600(p); ::operator delete(p); }

// @func 0x006d1f80
I32 sub_06d1f80(Character* p,Unk_ProcessSpawnInfo* spawn) {return sub_08677a0(p,spawn);}

// @func 0x006d1f90
void sub_06d1f90(Unk_Npc* n,const Unk_Vec4* pos,float radius) {
    // Q14: copy declared before until; the image's frame puts copy above until.
    Unk_Vec4 copy=*pos;
    Unk_BlackListTime until={(*(Clock**)((U8*)n+0xb0))->m_frame+3000};
    sub_06d1fd0((Character*)n)->Add(copy,until,radius);
}

// @func 0x006d1fe0
void sub_06d1fe0(Character* p,I64 delta,uintptr_t lo,uintptr_t hi) {sub_08685d0(p,delta,lo,hi);}

// @func 0x006d1ff0
void sub_06d1ff0(Character* p,void* event) {p->Character::vf_78((Unk_Event*)event);}

// @func 0x006d2000
void sub_06d2000(Character* p) {
    Unk_BlackListTime now={(*(Clock**)((U8*)p+0xb0))->m_frame};
    sub_06d1fd0(p)->Expire(now);
    sub_086cb90(p);
}

// @func 0x006d2040
float* sub_06d2040(float* p) {
    memset(p,0,0xa0);
    p[0]=11;
    p[0x54/4]=.25f;
    p[0x98/4]=10;
    p[0x9c/4]=90;
    p[0xa0/4]=0;
    p[0xa4/4]=3;
    p[0xa8/4]=8;
    p[0xac/4]=360;
    return p;
}
// Short virtual defaults below are literal xor eax,eax / ret or bare ret.

// @func 0x006d20b0
U32 sub_06d20b0(Character*) {return 0;}

// @func 0x006d20c0
U32 sub_06d20c0(Character*) {return 0;}

// @func 0x006d20d0
U32 sub_06d20d0(Character*) {return 0;}

// @func 0x006d20e0
U32 sub_06d20e0(Character*) {return 0;}

// @func 0x006d20f0
U32 sub_06d20f0(Character*) {return 0;}

// @func 0x006d2100
U32 sub_06d2100(Character*) {return 0;}

// @func 0x006d2110
U32 sub_06d2110(Character*) {return 0;}

// @func 0x006d2120
U32 sub_06d2120(Character*) {return 0;}

// @func 0x006d2130
void sub_06d2130(Character*) {}

// @func 0x006d2140
U32 sub_06d2140(Character*) {return 0;}

// @func 0x006d2150
void sub_06d2150(Character*) {}
