// TU 63. Effect name lookup, mesh audio settings and event dispatch.
// Private layout inferred from the constructor and vtable 0x147aa60.
#include "unk/game-effect.h"
#include "unk/game-object.h"
#include "unk/recent-keys.h"
#include "unk/state-script.h"
#include "unk/ndlib-util.h"
#include "unk/assert.h"
#include "unk/script.h"
#include "unk/region.h"
#include <stdio.h>
#include <stddef.h>

void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void* sub_07e0050(Process*);
U32 sub_0a0c2a0(const void*);
I32 sub_08eb3d0(U32);
const struct Unk_WeaponDef* sub_06bfbf0(void*);
extern const char* g_1519620[73];
extern float g_1520674;
static const char file63[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/effect-control.cpp";
template<class T> static T& at63(const void* p,size_t offset) { return *(T*)((U8*)p+offset); }

struct NameTables63 {
    Unk_ScriptPointer tables[6];
    bool dirty;

    NameTables63()
    {
        for (I32 i=0;i<6;i++) {
            tables[i].m_ptr=nullptr;
            tables[i].m_loadCount=-1;
            tables[i].m_id=0;
            tables[i].m_pInfo=nullptr;
        }
        dirty=true;
    }
};
struct NameTable63 {
    struct Entry { const char* name; U32 id; };
    I32 count;
    Entry* entries;
};
// @func 0x0005db10 sym=_GLOBAL__sub_I_effect_control.cpp
// Static initialiser: g_156a520 = 0 and the constructor of g_156a580.
struct Unk_156a520 { U32 value; Unk_156a520(U32 v) : value(v) {} };
static Unk_156a520 g_156a520(0);
NameTables63 g_156a580;

// @func 0x000578e0
const char* sub_00578e0(NameTables63* data,U32 type,U32 key)
{
    RECON_ASSERT(type<6,"(I32)type >= 0 && (I32)type < kTypeCount",file63,"Lookup",118);
    if (!key) return nullptr;
    auto* slot=&data->tables[type];
    if (data->dirty||!Unk_ScriptPointerGet(slot)) {
        const U32 ids[]={0xa311bb9f,0xd014d8be,0x253b0ddd,0xffed655a,0x0332856a,0xcb36470e};
        for (int i=0;i<6;i++) {
            Unk_ScriptPointer temp={nullptr,-1,ids[i],nullptr};
            sub_002e8f0(&temp);
            data->tables[i]=temp;
        }
        data->dirty=false;
    }
    auto* table=(NameTable63*)Unk_ScriptPointerGet(slot);
    if (table) for (I32 i=0;i<table->count;i++)
        if (table->entries[i].id==key) return table->entries[i].name;
    return "?suffix?";
}

// @func 0x00057890
const char* sub_0057890(U32 id)
{
    if (auto* name=sub_00578e0(&g_156a580,0,id)) return name;
    sub_0c84610(6);
    sub_0c84a70("Unknown effect name id: '%s' (%u)\n","",id);
    return "<unknown>";
}

// @func 0x00057bf0
bool sub_0057bf0(U32 id)
{
    switch (id) {
    case 0x8667e9b8: case 0x9028f24d: case 0xfb8f18bc: case 0x05edcbe2:
    case 0xe2ad742d: case 0xe792dc79: case 0x524a4adb: case 0x556932fa:
    case 0xb2c57f96: case 0xb59109e2: case 0x09c360fa: case 0x1012e99d:
    case 0xf22d10c3: case 0xf3aabab3: case 0x5645883a: case 0x6ea107c4:
        return true;
    default: return false;
    }
}

// @func 0x00057cd0
bool sub_0057cd0(U32 id)
{
    return id==0x8667e9b8||id==0x9028f24d||id==0xb59109e2||
           id==0xf3aabab3||id==0x1012e99d||id==0x6ea107c4;
}

// @func 0x00057d10
bool sub_0057d10(U32 id) { return id==0x9f893922; }

// @func 0x00057d20
bool sub_0057d20(U32 id)
{
    // Built on first use behind a guard, so the elements are objects with a constructor [V 0x57d26].
    struct EffectId {
        U32 value;
        EffectId(U32 v):value(v) {}
    };
    static EffectId g_156a540[]={0x25b744c0,0xd452be32,0xd91198eb,0xd4b53b6f,0xe0435bbe,
        0x1de658e5,0x9fded775,0x9b0cda35,0xaed9671b,0x1c22aa21,0x11618cf8};
    bool found=false;
    for (int i=0;i<11;i++) found|=g_156a540[i].value==id;
    return found;
}

// INFERRED inline: name of a surface type; the table has 73 entries [V 0x5812f].
static inline const char* surfaceName63(U32 index)
{
    return index<=72?g_1519620[index]:"invalid-data";
}

// @func 0x000580e0
StringId32 GetSoundForImpact(const char* prefix,U64 surface)
{
    RECON_ASSERT(prefix,"prefix",file63,"GetSoundForImpact",442);
    char sound[64];
    snprintf(sound,sizeof(sound),"sfx-%s-%s",prefix,surfaceName63(surface&0xff));
    sound[63]=0;
    return StringToStringId(sound,true);
}

struct Mesh63 {
    U8 pad[8];
    U32 id;
    U8 pad2[14];
    I16 priority;
    U8 pad3[52];
    const void* group;
    const void* custom;
};
struct Effect63 {
    virtual void vf_00();
    virtual void vf_08(I64,uintptr_t,uintptr_t);
    virtual void vf_10();
    virtual void vf_18(Mesh63*);
    virtual void vf_20();
    virtual void OnPropAdded(Process*,void*);
    virtual void OnPropRemoved(Process*,void*);
    virtual void vf_38(Unk_EffInfo*,void*,NdGameObject*,void*,void*,void*,void*,bool,bool,bool,bool);
    virtual Unk_ProcessHandle FireEffect(Unk_EffInfo*);
    virtual void vf_48(NdGameObject*,void*);
    virtual void vf_50(float);
    virtual void vf_58();
    virtual Unk_ParticleRef vf_60();
    virtual bool vf_68(void*);
    Unk_RecentKeys recent;
    Mesh63* meshes[20];
    U32 count;
    Unk_ParticleRef last;
    Effect63():count(0),last{} {}
};
static_assert(sizeof(Effect63)==0x250,"effect allocation");
static_assert(offsetof(Mesh63,group)==0x50,"mesh config");
inline void* operator new(size_t,void* p) noexcept {return p;}

// @func 0x00058190
void sub_0058190(void* memory)
{
    // Each recent-key slot is cleared before the call to Unk_RecentKeys().
    // Preserve the alignment word between the frame and the key.
    auto* slot = (U8*)memory + sizeof(void*) + offsetof(Unk_RecentKeys,m_slots);
    for (int i=0; i<16; ++i, slot+=sizeof(Unk_RecentSlot)) {
        __builtin_memset(slot,0,sizeof(I32));
        __builtin_memset(slot+offsetof(Unk_RecentSlot,m_key),0,16);
    }
    new(memory) Effect63;
}

// @func 0x000582d0
void Effect63::vf_00() {}

// @func 0x000582e0
void Effect63::vf_08(I64 delta,uintptr_t lo,uintptr_t hi)
{
    for (U32 i=0;i<count;i++) {
        auto p=(uintptr_t)meshes[i];
        if (p&&p>=lo&&p<hi) meshes[i]=(Mesh63*)(p+delta);
    }
}
// The highest-priority mesh with a non-empty name at `offset` of the mesh, of its +0x58 block or of
// its +0x50 block.  Three separate loops in the original, not one shared helper.
// @func 0x00058330
Mesh63* sub_0058330(Effect63* self,U64 offset)
{
    I32 best=-1;
    I32 bestPriority=I32(0x80000000);
    for (U64 i=0;i<self->count;i++) {
        auto* m=self->meshes[i];
        auto* name=at63<const char*>(m,offset);
        if (name&&*name&&bestPriority<m->priority) {
            best=i;
            bestPriority=m->priority;
        }
    }
    return best==-1?nullptr:self->meshes[best];
}

// @func 0x000583a0
Mesh63* sub_00583a0(Effect63* self,U64 offset)
{
    I32 best=-1;
    I32 bestPriority=I32(0x80000000);
    for (U64 i=0;i<self->count;i++) {
        auto* m=self->meshes[i];
        if (!m->custom) continue;
        auto* name=at63<const char*>(m->custom,offset);
        if (name&&*name&&bestPriority<m->priority) {
            best=i;
            bestPriority=m->priority;
        }
    }
    return best==-1?nullptr:self->meshes[best];
}

// @func 0x00058410
Mesh63* sub_0058410(Effect63* self,U64 offset)
{
    I32 best=-1;
    I32 bestPriority=I32(0x80000000);
    for (U64 i=0;i<self->count;i++) {
        auto* m=self->meshes[i];
        if (!m->group) continue;
        auto* name=at63<const char*>(m->group,offset);
        if (name&&*name&&bestPriority<m->priority) {
            best=i;
            bestPriority=m->priority;
        }
    }
    return best==-1?nullptr:self->meshes[best];
}

// @func 0x00058480
void Effect63::vf_10() {}

// @func 0x00058490
void Effect63::vf_18(Mesh63* m) { if (count<20) meshes[count++]=m; }

// @func 0x000584b0
void Effect63::vf_20() { count=0; }

static bool prop63(Process* p,void* info)
{
    return p&&info&&(at63<U32>(info,0x28)==9||at63<U32>(info,0x28)==5);
}
static U32 meshId63(void* draw,U32 i)
{
    auto* entry=at63<U8*>(draw,0x18)+0x210*U64(i);
    return StringToStringId(*at63<const char**>(entry,16),true);
}

// INFERRED inline: index of the mesh with this id, or the mesh count when there is none.
static I32 findMesh63(Effect63* self,U32 id)
{
    I32 i=0;
    for (;U64(i)<U64(self->count);i++)
        if (self->meshes[i]&&self->meshes[i]->id==id) break;
    return i;
}

// @func 0x000584c0
void Effect63::OnPropAdded(Process* p,void* info)
{
    if (!prop63(p,info)) return;
    auto* map=(Unk_DcMap*)LookupPointerOrDefault(0x1b405df2,nullptr);
    if (!map) return;
    auto* draw=sub_07e0050(p);
    U32 n=at63<U32>(draw,0x20);
    for (U32 i=0;i<n;i++) {
        U32 id=meshId63(draw,i);
        if (!id) continue;
        U32 k=findMesh63(this,id);
        if (k!=count||k>=20) continue;
        auto* mesh=(Mesh63*)sub_0bc4820(map,id);
        if (!mesh) continue;
        meshes[I32(k)]=mesh;
        ++count;
        RECON_ASSERT(count<=20,"m_numMeshAudioConfigs <= kMaxMeshAudioConfigs",file63,"OnPropAdded",651);
    }
}

// @func 0x00058620
void Effect63::OnPropRemoved(Process* p,void* info)
{
    if (!prop63(p,info)) return;
    auto* draw=sub_07e0050(p);
    U32 n=at63<U32>(draw,0x20);
    for (U32 i=0;i<n;i++) {
        U32 id=meshId63(draw,i);
        if (!id) continue;
        U32 k=findMesh63(this,id);
        if (k==count) continue;
        RECON_ASSERT(count>0,"m_numMeshAudioConfigs > 0",file63,"OnPropRemoved",694);
        --count;
        meshes[I32(k)]=meshes[count];
    }
}


// @func 0x00059740
BoundFrame sub_0059740(const Unk_Vec4& pos,const Unk_Vec4& rot)
{
    BoundFrame out(0);
    out.sub_0a7c000(pos);
    out.sub_0a7c0a0(rot);
    return out;
}

// @func 0x0005c800
// The id argument is compared as-is when list is NULL (its only caller passes 0 with a record).
bool sub_005c800(U32 id,const void* list)
{
    if (list) id=sub_0a0c2a0((void*)list);
    if (id==0x297d2f10||id==0x68a84033) return true;
    return false;
}

// @func 0x0005d410
Unk_ParticleRef Effect63::vf_60() { return last; }

// @func 0x0005da00
void Effect63::vf_50(float window) { recent.m_window=window<0?g_1520674:window; recent.m_enabled=true; }

// @func 0x0005da30
void Effect63::vf_58() { recent.m_enabled=false; }


// INFERRED: a 4-byte id object; the original keeps the two locals in separate 8-aligned slots.
struct RegionId63 {
    U32 value;
    RegionId63():value(0) {}
};

// INFERRED inline: the call result is tested before the id [V 0x5da7b].
static bool readRegionId63(Unk_Region* region,U32 key,RegionId63& id)
{
    if (!sub_0805ff0(region,key,&id.value)) return false;
    return id.value!=0;
}

// @func 0x0005da40
bool sub_005da40(Unk_Region* region,Unk_07fde00*,void* user)
{
    auto* ids=(I32*)user;
    if (!region||!ids) return true;
    RegionId63 overrideId;
    if (readRegionId63(region,0xd47b3261,overrideId)) {
        if (ids[0]!=-1) {
            sub_0c84610(6);
            sub_0c84a70("ERROR: overlapping pat-override regions! (rgn %s)\n",*(const char**)region);
        }
        ids[0]=sub_08eb3d0(overrideId.value);
    }
    RegionId63 additiveId;
    if (readRegionId63(region,0xd766d29f,additiveId)) {
        if (ids[1]!=-1) {
            sub_0c84610(6);
            sub_0c84a70("ERROR: overlapping pat-additive regions! (rgn %s)\n",*(const char**)region);
        }
        ids[1]=sub_08eb3d0(additiveId.value);
    }
    return true;
}

#include "unk/gamelib-script.h"
#include "unk/anim-layer.h"
float sub_0c6f700();


// @func 0x0005c830
Locator FindTriggerLocation(U32 joint,Unk_AnimData* anim,U32 attach,void* system)
{
    Locator result;
    // With neither an attach point nor a joint the result is returned unset, as in the original [V 0x5c904].
    if (attach&&system) {
        Unk_AttachIndex index=g_115ae20;
        if (sub_0a053b0(system,&index,attach)) {
            result=GetLocator(system,index);
        } else {
            sub_0c84610(6);
            sub_0c84a70("IEffectControl: Failed finding attach point '%s'\n","");
            result.m_pos=_mm_setzero_ps();
            result.m_rot=_mm_setr_ps(0,0,0,1);
        }
    } else if (joint&&anim) {
        I16 index=anim->FindJointIndex(joint);
        if (index>=0) {
            result=*sub_09f6a80((U8*)anim+0x28,index);
        } else {
            result=*sub_09f6a80((U8*)anim+0x28,0);
            char message[128];
            sprintf(message,"Failed finding joint '%s'\n","");
            sub_0c84610(6);
            sub_0c84a70("EffectControl::FindTriggerLocation(): %s\n",message);
            sub_0c6f700();
        }
    }
    return result;
}

static const Unk_WeaponDef* heldDef63(Process* p)
{
    void* ch=sub_07be670(p);
    if (!ch) return nullptr;
    auto* held=((void*(*)(void*))(*(void***)ch)[0x728/8])(ch);
    return held?sub_06bfbf0(held):nullptr;
}

// @func 0x0005d3c0
const char* sub_005d3c0(Effect63*,Process* p)
{
    const char* name="fist";
    auto* def=heldDef63(p);
    if (def && *at63<const char*>(def,0x90))
        name=at63<const char*>(def,0x90);
    return name;
}

// @func 0x0005d150
const char* GetHitSound(Effect63* s,U32 id,Process* p)
{
    const char* name=nullptr;
    U32 offset=0;
    switch (id) {
    case 0xd862a057: {
        auto* def=heldDef63(p);
        return def?at63<const char*>(def,0x98):"fist";
    }
    case 0xbead26da: return "elbow";
    case 0xa8f7d529: return "knee";
    case 0xeec26089: return "boot";
    case 0x8f01f145: return "headbutt";
    case 0x9c64e3ca: return "air";
    case 0x1f9d079a: name="face"; break;
    case 0x85c9cae8: name="head"; offset=8; break;
    case 0xbcabfa65: name="torso"; offset=16; break;
    case 0x5d0cbc82: name="gut"; offset=24; break;
    case 0x25f5ae3e: name="arms"; offset=32; break;
    case 0x4ebcb23e: name="legs"; offset=40; break;
    }
    if (auto* mesh=sub_00583a0(s,offset)) {
        RECON_ASSERT(mesh->custom,"pConfig->m_custom",file63,"GetHitSound",2207);
        name=at63<const char*>(mesh->custom,offset);
        RECON_ASSERT(name&&*name,"pHitEffectString->c_str() && pHitEffectString->c_str()[0]",file63,"GetHitSound",2210);
    }
    return name;
}

// @func 0x0005c980
U32 sub_005c980(Effect63* s,U32 id,Process* p,U32 suffixId)
{
    auto* name=GetHitSound(s,id,p);
    if (!name) return 0;
    auto* suffix=sub_00578e0(&g_156a580,1,suffixId);
    char sound[128];
    if (suffix&&*suffix) snprintf(sound,sizeof(sound),"sfx-hit-%s-hard-%s",name,suffix);
    else snprintf(sound,sizeof(sound),"sfx-hit-%s-hard",name);
    return StringToStringId(sound,true);
}

// @func 0x0005cd80
U32 GetSoundForGrab(Effect63* s,const void* info,U32 suffixId)
{
    auto* suffix=sub_00578e0(&g_156a580,3,suffixId);
    U32 first=at63<U32>(info,8),second=at63<U32>(info,0x20);
    if (!!first==!!second) return 0;
    const char* name;
    int offset;
    switch (first?first:second) {
    case 0x1f9d079a: name="face"; offset=0x48; break;
    case 0x85c9cae8: name="head"; offset=0x40; break;
    case 0xbcabfa65: name="torso"; offset=0x30; break;
    case 0x25f5ae3e: name="arms"; offset=0x38; break;
    default: return 0;
    }
    if (auto* mesh=sub_0058330(s,offset)) {
        name=at63<const char*>(mesh,offset);
        RECON_ASSERT(name&&*name,"meshGrabEffect && *meshGrabEffect != '\\0'",file63,"GetSoundForGrab",2480);
    }
    char sound[64];
    if (suffix&&*suffix) snprintf(sound,sizeof(sound),"sfx-grab-%s-%s",name,suffix);
    else snprintf(sound,sizeof(sound),"sfx-grab-%s",name);
    return StringToStringId(sound,true);
}

// @func 0x0005cf80
U32 GetSoundForMeshEffect(Effect63* s,void*,U32 type,U32 suffixId)
{
    if (type!=0x1c72758a&&type!=0x8fd970aa) return 0;
    bool second=type==0x1c72758a;
    auto* suffix=sub_00578e0(&g_156a580,second?5:4,suffixId);
    auto* mesh=sub_0058410(s,second?8:0);
    if (!mesh) return 0;
    auto* name=at63<const char*>(mesh->group,second?8:0);
    RECON_ASSERT(name&&*name,"customMeshEffect && *customMeshEffect != '\\0'",file63,"GetSoundForMeshEffect",2544);
    if (!name||!*name) return 0;
    char sound[64];
    if (suffix&&*suffix) snprintf(sound,sizeof(sound),"sfx-%s-%s",name,suffix);
    else snprintf(sound,sizeof(sound),"sfx-%s",name);
    return StringToStringId(sound,true);
}

#include "unk/corelib-memory.h"
#include <math.h>
extern Unk_TypeRecord g_16456c0;

// @func 0x00058000
bool sub_0058000(Process* p,void* copy)
{
    if (copy&&Unk_TypeRecordIsA(p->field_38,&g_16456c0)) {
        Unk_ProcessHandleRec* rec=p->m_pHandle;
        U32 pid=p->field_8c;
        Unk_BoxedValue value,empty1,empty2,empty3;
        value.m_type=9;
        sub_0becb40((void**)&value.m_value,copy);
        empty1.m_type=0;
        empty1.m_value=0;
        empty2.m_type=0;
        empty2.m_value=0;
        empty3.m_type=0;
        empty3.m_value=0;
        sub_0a72150(nullptr,0,&g_176fe00,0x9a4b9490,rec,pid,&value,&empty1,&empty2,&empty3);
    }
    return true;
}

// @func 0x00057e00
void sub_0057e00(Unk_EffInfo* info)
{
    U32& key=info->field_04;
    switch (key) {
    case 0x05edcbe2:key=0x1012e99d;break;
    case 0x524a4adb:key=0x5645883a;break;
    case 0xb4cbefb1:key=0x73079c42;break;
    case 0x297d2f10:key=0x68a84033;break;
    case 0xe2ad742d:key=0x8667e9b8;break;
    case 0xff90b30f:key=0xffc0b15c;break;
    case 0x41b84dad:key=0x1baa000f;break;
    case 0x4f667301:key=0xe183566a;break;
    case 0xb2c57f96:key=0xf3aabab3;break;
    case 0x09c360fa:key=0x6ea107c4;break;
    }
    auto* root=at63<Process*>(info,0x100);
    if (!root) root=g_1769bb0.field_110;
    Unk_AllocContext ctx={11};
    auto* copy=new(&ctx) Unk_EffInfo(*info);
    sub_0a7a750(&g_1769bb0,root,sub_0058000,copy);
}
// @func 0x000592c0
U32 sub_00592c0(Effect63* s,U32 id,bool surface)
{
    // The surface name is chosen last, after the effect name lookup [V 0x593aa].
    Mesh63* mesh=sub_0058330(s,16);
    const char* before=mesh?at63<const char*>(mesh,16):"";
    const char* after=mesh?at63<const char*>(mesh,32):"";
    const char* name=sub_0057890(id);
    char sound[64];
    snprintf(sound,sizeof(sound),"sfx-%s%s-%s%s",before,name,surface?"water-surface":"water",after);
    sound[63]=0;
    return StringToStringId(sound,true);
}

// @func 0x000594f0
U32 sub_00594f0(Effect63* s,U32 id,U64 surface)
{
    // The argument arrives as a full 64-bit register; only its low byte is used [V 0x59507].
    // The surface name is chosen last, after the effect name lookup [V 0x595c8].
    Mesh63* mesh=sub_0058330(s,16);
    const char* before=mesh?at63<const char*>(mesh,16):"";
    const char* after=mesh?at63<const char*>(mesh,32):"";
    const char* name=sub_0057890(id);
    char sound[64];
    snprintf(sound,sizeof(sound),"sfx-%s%s-%s%s",before,name,surfaceName63(surface&0xff),after);
    sound[63]=0;
    return StringToStringId(sound,true);
}
I32 sub_0848170(const struct Unk_Splashers*,U32);
U32 sub_08481f0(const Unk_Splashers*,I32);

// @func 0x00059400
U32 sub_0059400(Effect63* s,U32 id,const Unk_Splashers* splashes,U32 joint)
{
    if (!splashes) return 0;
    U32 group;
    switch (joint) {
    case 0xce1363b3: case 0xd4d0e3f2: case 0xf273a70c: case 0xdc94d54f: group=1;break;
    case 0xc00a46f7: case 0xfbe2ed54: case 0xe9655ba8: case 0xe1216d15: group=2;break;
    case 0x834c9e87: group=3;break;
    case 0xb5efe720: group=4;break;
    default:return 0;
    }
    I32 index=sub_0848170(splashes,group);
    if (index<0) return 0;
    U32 surface=sub_08481f0(splashes,index);
    return surface?sub_00594f0(s,id,surface):0;
}

// @func 0x00059630
BoundFrame sub_0059630(const Unk_Vec4& pos,float angle)
{
    float half=angle*0.0174532924f*.5f;
    float z=sinf(half),w=cosf(half);
    float inv=1/sqrtf(z*z+w*w);
    return sub_0059740(pos,_mm_setr_ps(0,0,z*inv,w*inv));
}

// @func 0x0005cca0
U32 sub_005cca0(Effect63* s,Process** owner,U32 suffixId)
{
    auto* suffix=sub_00578e0(&g_156a580,2,suffixId);
    auto* name=sub_005d3c0(s,*owner);
    if (!name) return 0;
    char sound[128];
    if (suffix&&*suffix) snprintf(sound,sizeof(sound),"sfx-weapon-%s-%s",name,suffix);
    else snprintf(sound,sizeof(sound),"sfx-weapon-%s",name);
    return StringToStringId(sound,true);
}

struct Contact63 { Process* p; U32 id; U8 other[12]; };
U32 sub_06c11b0(void*);
bool sub_05ca850(Process*);
bool sub_05ceb50(Character*,Character*);
bool sub_05cea80(Character*,Character*);

// @func 0x0005ca20
U32 sub_005ca20(Effect63* s,Contact63* pair,U32 suffixId,U32 overrideId,bool special)
{
    auto* suffix=sub_00578e0(&g_156a580,1,suffixId);
    bool reverse=false;
    switch (pair->id) {
    case 0xbead26da:case 0xd862a057:case 0x49d93e76:case 0xa8f7d529:
    case 0xeec26089:case 0x8f01f145:reverse=true;break;
    }
    auto& other=pair[reverse];
    auto& source=pair[!reverse];
    if (overrideId) {
        auto* ch=sub_07be670(source.p);
        if (ch) {
            void* held=((void*(*)(void*))(*(void***)ch)[0x728/8])(ch);
            if (held) {
                U32 kind=sub_06c11b0(held);
                if (kind==6||kind==7) overrideId=0;
            }
        }
    }
    auto* target=GetHitSound(s,overrideId?overrideId:other.id,other.p);
    auto* name=GetHitSound(s,source.id,source.p);
    if (!target||!name) return 0;
    const char* modifier=nullptr;
    if (special) {
        auto* a=(Character*)sub_07be670(source.p);
        auto* b=(Character*)sub_07be670(other.p);
        bool breaker=sub_05ceb50(a,b),finish=sub_05cea80(a,b),mod=sub_05ca850(a);
        if (finish) modifier=mod?"mod-finisher":"finisher";
        else if (breaker) modifier=mod?"mod-breaker":"breaker";
        else if (mod) modifier="mod";
    }
    char sound[128];
    if (modifier&&suffix&&*suffix) snprintf(sound,sizeof(sound),"sfx-hit-%s-%s-%s-%s",name,target,modifier,suffix);
    else if (modifier||(suffix&&*suffix)) snprintf(sound,sizeof(sound),"sfx-hit-%s-%s-%s",name,target,modifier?modifier:suffix);
    else snprintf(sound,sizeof(sound),"sfx-hit-%s-%s",name,target);
    return StringToStringId(sound,true);
}

#include "unk/level.h"
#include "unk/render.h"
#include "unk/sfx-process.h"
#include <float.h>
extern U8 g_156feb0[],g_15c2338[],g_1519618;
U32 sub_0a0c410(void*);
void* sub_0a0c420(void*,U32);
U32 sub_09d4600(void*);

static void soundParam63(Process* p,U32 id,float value)
{
    Unk_BoxedValue out,args[4]={};
    args[0].m_type=6;
    __builtin_memcpy(&args[0].m_value,&value,4);
    sub_0a71ca0(&out,nullptr,0,id,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
}

// @func 0x00058750
Process* sub_0058750(Effect63*,U32 sound,Unk_EffInfo* info,Process* target,
                            const Unk_Vec4& pos,U32 flags,bool boost,bool low)
{
    switch (info->field_04) {
    case 0x1012e99d: case 0x18e183ec: case 0x8667e9b8: case 0xe792dc79:
    case 0xf3aabab3: case 0x6ea107c4: case 0x1baa000f: flags|=64;break;
    }
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto* spawn=(Unk_SfxSpawnInfo*)storage;
    if (target) {
        U32 joint=info->field_68,point=at63<U32>(info,0x6c);
        Unk_ProcessHandle handle={target->m_pHandle,target->field_8c};
        sub_0702e10(spawn,sound,handle,flags,joint?joint:point,joint?3:point?2:1);
    } else sub_0703250(spawn,sound,pos,flags);
    auto* p=sub_0a80bb0(spawn,nullptr);
    info->m_hOwner.m_pRec=p?p->m_pHandle:nullptr;
    info->m_hOwner.m_id=p?p->field_8c:0;
    if (p) {
        float gain=boost?1.5f*info->field_40:1;
        float mix=at63<float>(info,0x48);
        float scale=g_1519618?info->field_4c:1;
        float pitch=info->field_44;
        if (gain!=FLT_MAX) soundParam63(p,0x019fe6d8,(mix*scale+(1-mix))*gain);
        if (pitch==FLT_MAX) pitch=0;
        if (low) pitch-=600;
        if (pitch!=0) soundParam63(p,0x98d1427e,pitch);
    }
    return p;
}
static Process* resolve63(Unk_EffHandle h) { return Unk_ProcessFromHandle(h.m_pRec,h.m_id); }

// @func 0x00058a60
bool sub_0058a60(Effect63*,Unk_EffInfo* info)
{
    if (!info||!at63<void*>(info,0x180)) return false;
    auto* p=resolve63(info->m_hTarget);
    if (!p) return false;
    auto* entity=(void*)p->vf_138();
    if (!entity) return false;
    auto* db=at63<Unk_EntityDbTable*>(entity,0x68);
    if (!db) return false;
    auto& list=at63<void*>(info,0x180);
    for (U32 i=0;i<sub_0a0c410(list);i++) {
        auto* item=sub_0a0c420(list,i);
        if (sub_09d4600(item)!=0xf3ccd1c1) continue;
        U32 key=sub_09d4640(item);
        if (!key) continue;
        auto* rec=sub_079eae0(db,0xf5a303e2);
        while (rec->m_key==0xf5a303e2) {
            U32 zero=0;
            if (sub_079eba0(rec->m_pValue,&zero)==key) break;
            ++rec;
        }
        if (rec->m_key!=0xf5a303e2) return true;
    }
    return false;
}

// @func 0x00058c20
bool Effect63::vf_68(void* params)
{
    if (!params) return false;
    auto* info=(Unk_EffInfo*)params;
    U32 a=at63<U32>(info,0x88),b=at63<U32>(info,0x8c);
    auto* allow=a?(Unk_ScriptLambda*)LookupPointerOrDefault(a,nullptr):nullptr;
    auto* deny=b?(Unk_ScriptLambda*)LookupPointerOrDefault(b,nullptr):nullptr;
    if (!(allow&&((U32*)allow)[-1]==0x9ed499e1)&&!(deny&&((U32*)deny)[-1]==0x9ed499e1)) return false;
    auto* first=resolve63(info->m_hTarget);
    auto* second=resolve63(info->field_30);
    Unk_ScriptValue args[4]={};
    args[0].m_u32=info->field_04;
    args[1].m_u32=info->field_08;
    args[2].m_u32=first?at63<U32>(first,0xa8):0;
    args[3].m_u32=second?at63<U32>(second,0xa8):0;
    bool ok=!allow||EvalEx(allow,4,args).m_i32;
    bool blocked=deny&&EvalEx(deny,4,args).m_i32;
    return !ok||blocked;
}


// @func 0x00058e20
Unk_ProcessHandle sub_0058e20(Effect63* s,Unk_EffInfo* info,const Unk_Vec4& pos,
                                     bool boost,bool skip,bool fallback)
{
    auto* p=(NdGameObject*)resolve63(info->m_hTarget);
    U32 kind=p->vf_460();
    U32 key=info->field_08;
    if (kind==0xf2e3e280||kind==0x8b378975) {
        if (key==0xe6e2e88a) key=0xe6e506f9;
        else if (key==0xb9af2afd) key=0x30d401f2;
    }
    U32 sound=0;
    bool low=boost;
    auto* surface=at63<U8*>(info,0xd8);
    if (key&&surface) {
        if (at63<U8>(info,0x5c)) {
            sound=sub_00592c0(s,key,at63<U8>(info,0x5d)!=0);
            low=false;
        } else {
            if (!fallback) sound=sub_0059400(s,key,at63<Unk_Splashers*>(p,0x188),info->field_68);
            if (sound) low=false;
            else {
                if (auto* overrideSurface=at63<U8*>(info,0xf0)) surface=overrideSurface;
                sound=sub_00594f0(s,key,*surface);
            }
        }
    }
    auto* cfg=(const U32*)LookupPointer(0xd1c44138);
    if (!skip&&(Unk_TypeRecordIsA(p->field_38,g_156feb0)||Unk_TypeRecordIsA(p->field_38,g_15c2338))&&
        (U8)p->vf_420()) {
        auto& last=at63<I32>(p,0x460);
        auto now=[&](){return at63<I32>(at63<void*>(p,0xb0),16);};
        if (now()-last>I32(at63<float>(cfg,24)*300)) {
            auto rot=sub_0c6e230(((Character*)p)->vf_890(),_mm_setr_ps(0,0,1,0),true);
            auto particle=((Unk_ListenMode*)g_178c858)->sub_0a9d6a0(pos,rot,cfg);
            for (int i=1;i<=3;i+=2)
                if (cfg[i]) sub_08ce1a0(g_16970f0,&particle,cfg[i],at63<float>(cfg,4*i+4));
            last=now();
            if (p->vf_460()!=0x7a26270d) p->vf_2b0(0);
        }
    }
    auto* voice=sub_0058750(s,sound,info,p,pos,4,boost,low);
    return {voice?voice->m_pHandle:nullptr,voice?voice->field_8c:0};
}


// @func 0x00059790
void Effect63::vf_48(NdGameObject* owner,void* data)
{
    auto* info=(Unk_EffInfo*)data;
    auto* group=sub_0043820(owner,info->field_08);
    if (!group || !group->m_count) return;
    bool enabled=at63<U8>(g_1524a70.field_10,0x32);
    for (U32 i=0;i<group->m_count;i++) {
        auto& item=group->m_pItems[i];
        if (item.m_gated&&!enabled) continue;
        Unk_EffInfo copy=*info;
        copy.field_08=item.m_effect;
        at63<Unk_Vec4>(&copy,0xc0)=*item.m_pPos;
        float half=item.m_angle*0.0174532924f*.5f;
        if (half!=0) {
            (void)sinf(half);
            (void)cosf(half);
        }
        at63<float>(&copy,0xd0)=item.m_angle;
        if (item.m_mask) FireEffect(&copy);
    }
}
const void* sub_0a0c330(const void*,U32);
float sub_09d4630(const void*);

extern U32 g_15e19d8;

// @func 0x0005d420
void Effect63::vf_38(Unk_EffInfo* info,void* event,NdGameObject* target,void* surface,
                            void* aux,void* other,void* owner,bool water,bool flag1,bool flag2,bool top)
{
    auto* list=at63<void*>(event,8);
    auto integer=[&](U32 key) {
        auto* v=sub_0a0c330(list,key);
        return v?sub_09d4610(v):0;
    };
    auto scalar=[&](U32 key,float def) {
        auto* v=sub_0a0c330(list,key);
        return v?sub_09d4630(v):def;
    };
    auto symbol=[&](U32 key,U32 def=0) {
        auto* v=sub_0a0c330(list,key);
        return v?sub_09d4640(v):def;
    };
    bool active=integer(0x0e7b4948)!=0;
    float duration=scalar(0x61df39ab,-1);
    bool dynamicSurface=integer(0x391aa31f)!=0;
    bool timed=active||duration>=0||sub_0a0c2a0(list)==0x5645883a||sub_0a0c2a0(list)==0x6ea107c4;
    info->field_00=*(U32*)event;
    info->field_04=sub_0a0c2a0(list);
    info->m_hOwner=Unk_EffHandle();
    auto bind=[&](Process* p) {
        info->m_hTarget.m_pRec=p?p->m_pHandle:nullptr;
        info->m_hTarget.m_id=p?p->field_8c:0;
    };
    bind(target);
    info->field_50=duration==-1?100000:duration;
    info->field_58=active;
    info->field_59=timed;
    at63<void*>(info,0x170)=owner;
    info->field_4c=1;
    at63<void*>(info,0xd8)=surface;
    at63<void*>(info,0xe8)=aux;
    at63<void*>(info,0xe0)=other;
    at63<U64>(info,0xf0)=dynamicSurface&&target?target->vf_578():0;
    at63<U8>(info,0x5c)=water;
    at63<U8>(info,0x5d)=top;
    at63<U8>(info,0x5e)=flag1;
    at63<U32>(info,0x178)=g_15e19d8;
    at63<U8>(info,0x5f)=at63<U8>(event,24);
    at63<void*>(info,0x180)=list;
    at63<void*>(info,0x188)=at63<void*>(event,16);
    at63<U8>(info,0x60)=flag2;
    at63<U32>(info,0x64)=target&&target->vf_138()?at63<U32>((void*)target->vf_138(),0x28):0;
    at63<U32>(info,0x6c)=symbol(0x60389c5e);
    info->field_68=symbol(0xb726ce12);
    if (auto* v=sub_0a0c330(list,0x75ad8b31)) bind(sub_07eaa10(sub_09d4640(v)));
    info->field_08=symbol(0x89e96364);
    info->field_40=scalar(0x11aca8f3,FLT_MAX);
    info->field_44=scalar(0x56753d3e,FLT_MAX);
    at63<float>(info,0x48)=scalar(0x2f9e5beb,0);
    at63<U8>(info,0x5a)=integer(0x5548e660)!=0;
    info->field_54=scalar(0xc8eea777,-1);
    at63<U8>(info,0x5b)=integer(0x1ae9853d)!=0;
    at63<U32>(info,0x74)=symbol(0x0acf0e7f,symbol(0x368110e9,symbol(0x25666a68)));
    at63<U32>(info,0x78)=symbol(0xe08a772a,symbol(0x99dbb546));
    at63<U32>(info,0x7c)=symbol(0xb201f003,symbol(0x566b4150,symbol(0x818a6fd6)));
    at63<U32>(info,0x84)=symbol(0xe7ec1d44);
    at63<U8>(info,0x80)=integer(0xdc369127)!=0;
    at63<U32>(info,0x88)=symbol(0x8f9753c1);
    at63<U32>(info,0x8c)=symbol(0x168f8881);
    at63<U8>(info,0x61)=1;
    float db=info->field_40;
    if (db!=FLT_MAX) info->field_40=db<=-120?0:powf(10,(db<0?db:0)/20);
}

#include "unk/t1-blood-collider.h"
#include "unk/ndlib-fx.h"
float sub_0a0c2b0(const void*);
bool sub_004e560(U32);
Unk_ParticleRef sub_004e6e0(const BoundFrame*,U32,Unk_ProcessHandleRec*,U32,Unk_ProcessHandleRec*,U32);
bool sub_08ced70(void*,const Unk_ParticleRef*,U8);
bool sub_08cf620(void*,const Unk_ParticleRef*,const void*);
Process* sub_049c950(Process*);
Character* sub_0095ba0(Process*);
BoundFrame* sub_044cfb0(Process*);
U64 sub_07e3dd0(NdGameObject*);
template<class T> struct Unk_943Table;
U32 sub_0926860(I32,const Unk_943Table<U32>*,bool);
static Unk_ProcessHandle effHandle(Process* p)
{
    return {p?p->m_pHandle:nullptr,p?p->field_8c:0};
}
static U32 mirror63(U32 id)
{
    static const U32 pairs[][2]={
        {0x9ac23022,0xaf33bec5},{0xb42df599,0x81dc7b7e},{0xe7dc1982,0x97095c11},
        {0x57f325c7,0x658ac43c},{0xd4d0e3f2,0xe1216d15}
    };
    for (auto& pair:pairs) {
        if (pair[0]==id) return pair[1];
        if (pair[1]==id) return pair[0];
    }
    return id;
}
static U32 mirrorEffect63(U32 id)
{
    switch (id) {
    case 0x8667e9b8:return 0x1012e99d;
    case 0x1012e99d:return 0x8667e9b8;
    case 0xe2ad742d:return 0x05edcbe2;
    case 0x05edcbe2:return 0xe2ad742d;
    default:return id;
    }
}

static void particleTags63(Unk_EffInfo* info,void* list)
{
    U32& flags=at63<U32>(info,0xd4);
    if (!list&&(flags&1)) return;
    auto tag=[&](U32 id)->const void* {return list?sub_0a0c330(list,id):nullptr;};
    auto number=[&](U32 id) {
        auto* v=tag(id);
        return v?sub_09d4630(v):0.f;
    };
    auto* joint=tag(0xda4820e3);
    at63<U32>(info,0x70)=joint?sub_09d4640(joint):0x19d64d2a;
    at63<Unk_Vec4>(info,0xa0)=_mm_setr_ps(number(0xf15855bf),number(0xf5994808),number(0xf8da6ed1),0);
    const float rad=0.0174532924f;
    at63<Unk_Vec4>(info,0xb0)=sub_0cd1360(number(0x6649dd30)*rad,number(0x6288c087)*rad,
                                           number(0x6fcbe65e)*rad,0);
    flags=tag(0x45939cb2)?2:(tag(0xdcf6ffc4)||tag(0x8165ef26))?4:tag(0x5232e130)?32:
          tag(0xae00db4d)?64:0;
    info->field_90=tag(0x3471e741)?0:tag(0x17a3ef00)?3:tag(0x04498d3e)?4:tag(0x3448100c)?1:2;
    info->field_94=tag(0x93c5334c)?0:tag(0xb0173b0d)?3:tag(0xa3fd5933)?4:tag(0x93fcc401)?1:2;
}
static Unk_ProcessHandle particles63(Effect63* s,Unk_EffInfo* info,NdGameObject* p,
                                     Locator loc,Unk_AnimData* anim)
{
    s->last={};
    U32 id=info->field_08;
    if (g_172e520[3]&&sub_0057d20(id)) return {};
    auto* list=at63<void*>(info,0x180);
    particleTags63(info,list);
    U32 flags=at63<U32>(info,0xd4);
    Unk_ParticleRef ref;
    Unk_ProcessHandle result={};
    if (!(flags&6)&&info->field_59) {
        auto* parent=at63<Process*>(info,0x100);
        Unk_SpawnInfo_14ed1f0 spawn(at63<U32>(g_1524a70.field_00,0x2fa0));
        spawn.field_28=info;
        at63<Process*>(&spawn,16)=parent?parent:g_1769bb0.field_110;
        if (auto* child=sub_0a80bb0(&spawn,nullptr)) {
            s->last=ref=at63<Unk_ParticleRef>(child,0xf8);
            result=effHandle(child);
        }
    } else {
        Unk_Vec4 identity=_mm_setr_ps(0,0,0,1);
        if (flags&6) { loc.m_pos=_mm_setzero_ps(); loc.m_rot=identity; }
        BoundFrame frame(loc,Unk_Binding());
        Locator owner=(p?at63<BoundFrame>(p,0xd0):info->m_frame).GetLocatorWs();
        Locator joint=FindTriggerLocation(at63<U32>(info,0x70),anim,0,nullptr),alternate;
        if (!p||!p->vf_2e8((U64)&alternate)) alternate=owner;
        auto rotation=[&](U32 mode) {
            switch (mode) {
            case 0:return identity;
            case 1:return joint.m_rot;
            case 3:return owner.m_rot;
            case 4:return alternate.m_rot;
            default:return loc.m_rot;
            }
        };
        auto offset=at63<Unk_Vec4>(info,0xa0);
        auto local=at63<Unk_Vec4>(info,0xb0);
        frame.sub_0a7c000(loc.m_pos.m+UnkQ_Rotate(rotation(info->field_90).m,offset.m));
        frame.sub_0a7c0a0(UnkQ_Mul(rotation(info->field_94).m,local.m));
        T1BloodCollider* collider=nullptr;
        if (sub_004e560(id)) {
            Unk_SpawnInfo_14ed1f0 spawn(0x6eacdfc7);
            collider=(T1BloodCollider*)sub_0a80bb0(&spawn,nullptr);
        }
        I32 token=-1;
        if ((flags&4)&&p) {
            frame=sub_0059630(at63<Unk_Vec4>(info,0xc0),at63<float>(info,0xd0));
            token=p->vf_4d0();
            if (token==-1) {
                token=sub_0a35f40(g_172e520,-1);
                p->vf_4d8(token);
            }
            if (token!=-1) token=sub_0a361a0(g_172e520,token);
        }
        if (!(flags&4)||token!=-1) {
            if (flags&4) p->vf_4e0();
            auto a=effHandle(collider),b=effHandle(at63<Process*>(info,0x108));
            s->last=ref=sub_004e6e0(&frame,id,a.m_pRec,a.m_id,b.m_pRec,b.m_id);
            if ((flags&4)&&ref.m_p&&ref.m_gen) {
                auto* data=*(U32**)ref.m_p;
                if (data&&*data==ref.m_gen) sub_08ced70(g_16970f0,&s->last,U8(token-101));
            }
        }
        if (collider) collider->SetParticle(s->last);
    }
    if (ref.m_p&&ref.m_gen) {
        sub_08cee40(g_16970f0,&ref,flags&32,flags&64);
        if (list) sub_08cf620(g_16970f0,&ref,list);
        return {info->m_hTarget.m_pRec,info->m_hTarget.m_id};
    }
    return result;
}

static bool contactKind63(U32 id)
{
    switch (id) {
    case 0x8f01f145:case 0xa8f7d529:case 0xbead26da:
    case 0xd862a057:case 0x49d93e76:case 0xeec26089:return true;
    default:return false;
    }
}
static void surfaceParticle63(U32 id,U8 index,NdGameObject* p,Locator& loc,int line)
{
    U32 key;
    switch (id) {
    case 0x62a66ede:key=0xe1ddc4cc;break;
    case 0x38bdcc7b:key=0xa7a94c3e;break;
    case 0x10f889dd:key=0xc76e4413;break;
    default:return;
    }
    auto* table=(const Unk_943Table<U32>*)LookupPointer(key);
    if (!table) return;
    U32 effect=sub_0926860(index,table,false);
    if (!effect) return;
    BoundFrame frame(loc,Unk_Binding());
    if (p&&at63<U32>(p,0x30)==0xa5a63e9b) {
        frame.sub_0a7c0a0(sub_044cfb0(p)->GetLocatorWs().m_rot);
        auto turn=sub_0cd1360(0,3.14159274f,0,0);
        frame.sub_0a7c0a0(UnkQ_Mul(frame.GetLocatorWs().m_rot.m,turn.m));
    }
    sub_08cffe0(g_16970f0,&frame,effect,nullptr,0,file63,line);
}
static Unk_ProcessHandle surfaceEvents63(Effect63* s,Unk_EffInfo* info,NdGameObject* p,const Unk_Vec4& pos)
{
    auto* ctrl=(void*)sub_07e3dd0(p);
    bool boost=((bool(*)(void*))(*(void***)ctrl)[0x118/8])(ctrl);
    I32 ids[2]={-1,-1};
    auto& surface=at63<U32*>(info,0xd8);
    auto* original=surface;
    if (p&&Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
        if (auto* regions=(Unk_07fde00*)sub_07e29c0(p))
            sub_07fef30(regions,sub_005da40,ids);
    }
    U32 base=original?*original&0xffffff00:0;
    U32 replacement=base|U8(ids[0]),extra=base|U8(ids[1]);
    if (ids[0]!=-1) surface=&replacement;
    auto result=sub_0058e20(s,info,pos,boost,false,ids[0]!=-1);
    if (ids[1]!=-1) {
        surface=&extra;
        sub_0058e20(s,info,pos,boost,true,true);
    }
    // Keep the transient overrides local to dispatch.
    surface=original;
    return result;
}


// @func 0x00059b40 sym=_ZN8Effect6310FireEffectEP11Unk_EffInfo
Unk_ProcessHandle Effect63::FireEffect(Unk_EffInfo* info)
{
    auto* list=at63<void*>(info,0x180);
    if (list) sub_0a0c2b0(list);
    auto track=[&]() {
        if (!at63<U8>(info,0x61)) return false;
        U32 type=list?sub_0a0c2a0(list):info->field_04;
        return type!=0x297d2f10&&type!=0x68a84033;
    };
    if (track()&&!recent.sub_07b7300(list,at63<void*>(info,0x188),at63<U8>(info,0x5e),at63<U8>(info,0x60)))
        return {};
    if (sub_0058a60(this,info)||vf_68(info)) return {};
    auto* target=(NdGameObject*)resolve63(info->m_hTarget);
    auto* system=target?sub_07e05f0(target):nullptr;
    auto* anim=target?(Unk_AnimData*)sub_07dea90(target):nullptr;
    if (at63<U8>(info,0x5f)) {
        info->field_68=mirror63(info->field_68);
        info->field_04=mirrorEffect63(info->field_04);
    }
    Locator loc;
    if (info->field_68||at63<U32>(info,0x6c)) {
        if (!target) return {};
        loc=FindTriggerLocation(info->field_68,anim,at63<U32>(info,0x6c),system);
    } else loc=(target?at63<BoundFrame>(target,0xd0):info->m_frame).GetLocatorWs();
    auto q=loc.m_rot.m;
    auto sq=q*q;
    loc.m_rot=q*_mm_set1_ps(1/sqrtf(sq[0]+sq[1]+sq[2]+sq[3]));
    U32 type=info->field_04,id=info->field_08;
    U32 a=at63<U32>(info,0x74),b=at63<U32>(info,0x78),suffix=at63<U32>(info,0x7c);
    Unk_ProcessHandle result={};
    auto play=[&](U32 sound) {
        result=effHandle(sub_0058750(this,sound,info,target,loc.m_pos,0,false,false));
    };
    auto message=[](Process* p,U32 key) {
        auto h=effHandle(p);
        Unk_BoxedValue out,args[4]={};
        sub_0a71ca0(&out,nullptr,0,key,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
        return out;
    };
    auto notify=[&](bool contact) {
        if (target&&target->vf_460()!=0x7a26270d) {
            if (contact) target->vf_2b8(0);
            else target->vf_2b0(0);
        }
    };
    switch (type) {
    case 0x0609c02f: case 0xc93810f0:break;
    case 0x68a84033:
        result=particles63(this,info,target,loc,anim);
        break;
    case 0x297d2f10:
        if (!info->field_59) break;
        // fall through
    case 0x524a4adb:case 0x09c360fa:
        sub_0057e00(info);
        break;
    case 0x6ea107c4:
        if (sub_07077d0(&g_1622210)) result=surfaceEvents63(this,info,target,loc.m_pos);
        break;
    case 0x8667e9b8:case 0x1012e99d:
        if (sub_07077d0(&g_1622210)) {
            bool left=type==0x8667e9b8;
            auto* surface=at63<U8*>(info,left?0xe0:0xe8);
            U32 sound=0;
            if (id&&surface) {
                auto* overrideId=at63<U8*>(info,0xf0);
                sound=sub_00594f0(this,id,overrideId?*overrideId:*surface);
                surfaceParticle63(id,*surface,target,loc,left?1936:1982);
            }
            play(sound);
        }
        break;
    case 0x9f893922:
        if (sub_07077d0(&g_1622210)) {
            auto from=effHandle(GetContextProcess()),to=effHandle(GetContextProcess());
            Unk_BoxedValue out,args[4]={{id,0,3},{at63<U32>(info,0x40),0,6},{at63<U32>(info,0x44),0,6},{}};
            sub_0a71ca0(&out,from.m_pRec,from.m_id,0x13011b9c,to.m_pRec,to.m_id,args,args+1,args+2,args+3);
        }
        break;
    case 0x9028f24d:
        if (sub_07077d0(&g_1622210)) {
            char name[256]={};
            if (id) {
                const char* prefixes[]={"","vine-","rope-","chain-","pipe-"};
                U32 which=at63<U32>(info,0x178);
                int n=snprintf(name,sizeof(name),"sfx-%s%s",prefixes[which<=4?which:0],sub_0057890(id));
                RECON_ASSERT(n<256,"strlen(soundName) < kMaxNameLength",file63,"FireEffect",1646);
            }
            play(StringToStringId(name,true));
        }
        break;
    case 0xf3aabab3:
        if (sub_07077d0(&g_1622210)) {
            if (auto* mesh=sub_0058330(this,0x28)) {
                char name[64];
                snprintf(name,sizeof(name),"sfx-%s%s",at63<const char*>(mesh,0x28),sub_0057890(id));
                play(StringToStringId(name,true));
            }
        }
        break;
    case 0xee6fd824:case 0x5645883a:
        if (sub_07077d0(&g_1622210)&&(a!=0xd2313c20||at63<U8>(info,0x5c))) play(id);
        notify(false);
        break;
    case 0x18e183ec:case 0xf22d10c3:case 0xfb8f18bc:
        if (target&&sub_07077d0(&g_1622210)) {
            auto test=message(target,type==0x18e183ec?0x993613bc:type==0xf22d10c3?0x93b11698:0xf4cb463c);
            if (sub_0becf20((BoxedValue*)&test,false)) {
                play(id);
                if (type==0x18e183ec) notify(false);
            }
        }
        break;
    case 0x73079c42:
        if (sub_07077d0(&g_1622210)) {
            Process* owner=resolve63(info->m_hTarget);
            if (U32 sound=sub_005cca0(this,&owner,suffix)) play(sound);
        }
        if (target) target->vf_2b8(0);
        notify(true);
        break;
    case 0x1baa000f:case 0xffc0b15c:
        if (sub_07077d0(&g_1622210)&&(type==0x1baa000f?(a&&b):(a||b))) {
            Contact63 pair[]={{resolve63(info->m_hTarget),a,{}},{resolve63(info->field_30),b,{}}};
            if (type==0xffc0b15c) {
                if (U32 sound=GetSoundForGrab(this,pair,suffix)) play(sound);
            } else if (contactKind63(a)&&contactKind63(b)) {
                for (auto& side:pair)
                    if (U32 sound=sub_005c980(this,side.id,side.p,suffix)) play(sound);
            } else if (U32 sound=sub_005ca20(this,pair,suffix,at63<U32>(info,0x84),at63<U8>(info,0x80)))
                play(sound);
        }
        notify(true);
        break;
    case 0xe183566a:
        if (sub_07077d0(&g_1622210)&&a) {
            if (Process* p=resolve63(info->m_hTarget)) {
                auto* player=sub_049c950(p);
                sub_0095ba0(p);
                if (player&&(a==0x8fd970aa||a==0x1c72758a)&&sub_0a7f180(player,0xb1b36a3c)) {
                    if (void* ctrl=at63<void*>(player,0x11d0))
                        ((void(*)(void*))(*(void***)ctrl)[11])(ctrl);
                }
                if (U32 sound=GetSoundForMeshEffect(this,p,a,suffix)) play(sound);
            }
        }
        break;
    default:message(GetContextProcess(),type);break;
    }
    if ((result.m_pRec||result.m_id)&&track()) recent.sub_07b7880(at63<void*>(info,0x188));
    return result;
}
