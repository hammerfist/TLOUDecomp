// TU 81. PointOfInterest and parent from type record at 0x75000. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156c520;

#include "unk/game-ai.h"
extern Unk_TypeRecord g_158b648;
U32 g_156c518;
struct Unk_EntityDbTable;
struct Unk_EntityDbValue;
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable*,StringId32);
StringId32 sub_079eba0(const Unk_EntityDbValue*,const StringId32*);
I32 sub_079eb40(const Unk_EntityDbValue*,const I32*);
float sub_079ebe0(const Unk_EntityDbValue*,const float*);
struct Unk_Points {
    U32 count;
    NdLocatableObject* objects[32];
};
static Unk_EntityDbValue* pointValue(U64 spawner,U32 key)
{
    return sub_079ea80(*(Unk_EntityDbTable**)(spawner+0x68),key);
}
static bool pointFlag(Process* p,U32 key)
{
    auto spawner=p->vf_138();
    if (!spawner) return false;
    I32 fallback=0;
    auto v=pointValue(spawner,key);
    return v && sub_079eb40(v,&fallback)!=0;
}

// @func 0x00074a30
bool sub_0074a30(Process* p) { return pointFlag(p,0x26f35d34); }

// @func 0x00074a80
bool sub_0074a80(Process* p) { return pointFlag(p,0xaa15c476); }

// @func 0x00074ad0
bool sub_0074ad0(Process* p)
{
    return Unk_TypeRecordIsA(p->field_38,&g_158b648) || pointFlag(p,0x74068ba2);
}

// @func 0x00074b50
float sub_0074b50(Process* p)
{
    if (Unk_TypeRecordIsA(p->field_38,&g_158b648)) return 2;
    auto spawner=p->vf_138();
    if (!spawner) return 0;
    float fallback=2;   // stored only on this path [V 0x74b98]
    auto v=pointValue(spawner,0x7a26d6dc);
    return v?sub_079ebe0(v,&fallback):fallback;
}

// Z axis of a quaternion, 2*(xz+wy, yz-wx, -(x*x+y*y)) + (0,0,1,0): the shape inlined at
// 0x74cf6..0x74d4e (the same expression appears in several other TUs).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x=UnkV_Splat0(q), y=UnkV_Splat1(q), z=UnkV_Splat2(q), w=UnkV_Splat3(q);
    __m128 a=_mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 b=_mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 c=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(_mm_mul_ps(x,x),_mm_mul_ps(y,y)));
    __m128 v=_mm_unpackhi_ps(_mm_unpackhi_ps(a,c),b);
    return _mm_add_ps(_mm_add_ps(v,v),_mm_setr_ps(0,0,1,0));
}

// Translation and rotation read through separate GetLocatorWs calls whose results share one stack
// slot (rbp-0x40 at 0x74cbc and 0x74ccd): each locator is a local of a small inline accessor.
// Q14: the accessors exist only to give each locator a scoped lifetime (shared slot).
static inline Unk_Vec4 TranslationWs(BoundFrame& frame) { Locator loc=frame.GetLocatorWs(); return loc.m_pos; }
static inline Unk_Vec4 RotationWs(BoundFrame& frame) { Locator loc=frame.GetLocatorWs(); return loc.m_rot; }

// @func 0x00074bd0
void sub_0074bd0(NdLocatableObject* p,Unk_LookAimStorage* out)
{
    auto spawner=p->vf_138();
    U32 fallback=0;
    auto v=pointValue(spawner,0x75a30287);
    auto id=v?sub_079eba0(v,&fallback):0;
    if (id) {
        auto target=sub_07cd6c0(sub_0a7a3d0(&g_1769bb0,id));
        if (target) { *out=Unk_LookAimMode_1494d00(target); return; }
    }
    if (sub_0074ad0(p)) {
        auto position=TranslationWs(p->m_boundFrame);
        auto rot=RotationWs(p->m_boundFrame);
        Unk_Vec4 point=QuatAxisZ(rot.m)+position.m;
        *out=Unk_LookAimAtPoint(point,false);
    } else *out=Unk_LookAimMode_1494d00(p);
}

// @func 0x00074e00
void sub_0074e00(Unk_Points* list,Process* p)
{
    if (list->count==32) return;
    auto obj=sub_07cd6c0(p);
    if (obj && sub_0074a30(obj) && !sub_0074a80(obj)) {
        list->objects[list->count]=obj;   // the element is stored before the count [V 0x74ea3]
        list->count++;
    }
}

// @func 0x00074de0
bool sub_0074de0(Process* p,void* data)
{
    sub_0074e00((Unk_Points*)data,p);
    return true;
}

// @func 0x00074db0
void sub_0074db0(Unk_Points* list)
{
    list->count=0;
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,sub_0074de0,list);
}
class PointOfInterest : public NdLocatableObject {
public:
    ~PointOfInterest() override;

    I32 vf_60(Unk_ProcessSpawnInfo*) override;

};
static_assert(sizeof(PointOfInterest)==0x140,"factory allocation");

// @func 0x00074ec0
void* sub_0074ec0(void*,void* mem)
{
    if (!mem) mem=operator new(0x140);
    return new(mem) PointOfInterest;
}

// @func 0x00074fd0 sym=_ZN15PointOfInterestD2Ev


// @func 0x00074fe0 sym=_ZN15PointOfInterestD0Ev
PointOfInterest::~PointOfInterest() {}



// @func 0x00074f00
PointOfInterest* sub_0074f00(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_156c520)?(PointOfInterest*)p:nullptr;
}

// @func 0x00074f40
PointOfInterest* sub_0074f40(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_156c520)?(PointOfInterest*)p:nullptr;
}

// @func 0x00074f80
I32 PointOfInterest::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=NdLocatableObject::vf_60(info);
    if (result>0) return result;
    if (((Unk_SpawnInfo_14ed1f0*)info)->field_58) {
        ((U8*)this)[0x42]&=0x4f;
        return result;
    }
    sub_0c84610(6);
    sub_0c84a70("Failed to find spawner to create PointOfInterest object\n");
    return 0xcf10002;
}

// @func 0x00075000
void sub_0075000()
{
    g_156c518=0;
    const char* name="PointOfInterest";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdLocatableObject",true);
    sub_0beb8e0(&g_156c520,(void*)name,id,sub_0074ec0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156c520,g_1520448);

}
