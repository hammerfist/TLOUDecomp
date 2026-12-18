// Custom player selection and preview.
#include "unk/custom-player-manager.h"
using namespace Unk_Custom;
#define CUSTOM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/custom-player-manager.cpp"
#define CHECK_TEAM(name,line) RECON_ASSERT((U32)team<2,"team >= 0 && team < NetInfo::kMaxNetTeams",CUSTOM_FILE,name,line)

// @func 0x003e72e0
I32 sub_03e72e0(I32 slot)
{
    switch (slot) {
    case 0: return 4;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    default: return 1;
    }
}

// @func 0x003e7300
I32 sub_03e7300(I32 category)
{
    switch (category) {
    case 2: return 2;
    case 3: return 3;
    case 4: return 0;
    default: return 4;
    }
}

// @func 0x003e7320
void sub_03e7320(void* p)
{
    at<void*>(p,0x22f0)=nullptr;
    at<I32>(p,0x22f8)=0;
    at<U8>(p,0x2300)=1;
    at<I32>(p,0x2304)=0;
    // Q14: Initialize each flag in the two three-byte arrays separately.
    at<U8>(p, 0x2338) = 0;
    at<U8>(p, 0x2338 + 1) = 0;
    at<U8>(p, 0x2338 + 2) = 0;
    at<U8>(p, 0x2410) = 0;
    at<U8>(p, 0x2410 + 1) = 0;
    at<U8>(p, 0x2410 + 2) = 0;
    at<U64>(p,0x2414)=0xff;
    memset(p,0,0x22f0);
}

// @func 0x003e7390
void sub_03e7390(void* p) { memset(p,0,0x22f0); }

// @func 0x003e7420
char* sub_03e7420(char* buf,const char* fmt,...)
{
    va_list ap;
    va_start(ap,fmt);
    vsnprintf(buf,256,fmt,ap);
    va_end(ap);
    return buf;
}

// @func 0x003e73b0
int sub_03e73b0(const char* name)
{
    char path[256];
    path[0]=0;
    const char* game=(const char*)g_1524a70.field_00;
    auto cache=g_1524a70.field_30;
    sub_03e7420(path,"%s/%sactor%i/%s.pak",game+0x1998,game+0x2e22,at<I32>(&g_1524a70,0xb0),name);
    return PrefetchFile(cache,path,2,0,true);
}

// @func 0x003e8220
const void* sub_03e8220(void*) { return types(); }

// @func 0x003e7cb0
I32 sub_03e7cb0(void*,I32 team)
{
    CHECK_TEAM("FirstEntryIndex",0x151);
    auto table=types();
    for (I32 i=0;i<table->m_count;i++)
        if (table->m_items[i].team==team) return i;
    return 0;
}

// @func 0x003e8170
I32 sub_03e8170(void* p,I32,I32 team)
{
    return sub_03e7cb0(p,team);
}

// @func 0x003e7d40
U32 sub_03e7d40(void*,I32 type) {
    // Q14: Resolve the type table before indexing the selected entry.
    const auto* table = types();
    return table->m_items[type].id;
}

// @func 0x003e7d70
U32 sub_03e7d70(void*,I32 type,I32 index)
{
    // Q14: Resolve the type table before indexing the selected entry.
    const auto* table = types();
    auto list = table->m_items[type].groups[0];
    return list ? list->m_items[index] : 0;
}

// @func 0x003e76f0
I32 GetRandomType(void*,I32 team)
{
    CHECK_TEAM("GetRandomType",0x15e);
    I32 candidates[128],count=0;
    auto table=types();
    for (U32 i=0;i<(U32)table->m_count;i++) {
        const auto& e=table->m_items[i];
        if (e.team!=team) continue;
        if (count==128) break;
        if (sub_0406250(g_15dd3b0,0,e.unlock,0)) candidates[count++]=i;
    }
    return count ? candidates[sub_0c6f800()%count] : 0;
}

// @func 0x003e77f0
const Unk_CustomPart* sub_03e77f0(void*,I32 type,I32* index)
{
    // Q14: The random choice reloads the group pointer after drawing a number.
    *index = 0;
    auto* table = types();
    const auto& list = table->m_items[type].groups[0];
    if (!list) return nullptr;
    *index=sub_0c6f800()%list->m_count;
    auto items=parts(list->m_items[*index]);
    return items && items->m_count ? items->m_items : nullptr;
}

static const Unk_DcList<U32>* slotList(const Entry& e,I32 slot)
{
    static const I32 groups[]={4,3,1,2};
    return (U32)slot<4 ? e.groups[groups[slot]] : nullptr;
}

// @func 0x003e7870
const Unk_CustomPart* sub_03e7870(void*,I32 type,I32 slot,I32* index)
{
    *index=0;
    auto group=slotList(entry(type),slot);
    if (!group) return nullptr;
    auto list=parts(group->m_items[0]);
    I32 candidates[16],count=0;
    for (U32 i=0;i<(U32)list->m_count && count<16;i++)
        if (sub_0406250(g_15dd3b0,0,at<U32>(list->m_items+i,0),0)) candidates[count++]=i;
    if (!count) return nullptr;
    *index=candidates[sub_0c6f800()%count];
    return list->m_items+*index;
}

static U32 randomTint(const Unk_CustomPart* item,const char* fn,int line)
{
    if (!item || !item->m_tintId) return 0;
    auto palette=LookupPointerOrDefault(item->m_tintId,nullptr);
    RECON_ASSERT(palette,"pPalette",CUSTOM_FILE,fn,line);
    return sub_0c6f800()%at<U32>(palette,0);
}

// @func 0x003e74d0
Desc GetRandomDesc(void* p,I32 team)
{
    CHECK_TEAM("GetRandomDesc",0x5c);
    Desc d;
    memset(d.index,0,8);
    I32 type=GetRandomType(p,team),index;
    d.index[0]=type;
    auto part=sub_03e77f0(p,type,&index);
    d.index[1]=index;
    d.tint[0]=d.tint[1]=randomTint(part,"GetRandomDesc",0x6d);
    for (I32 i=0;i<4;i++) {
        I32 field=sub_03e72e0(i);
        part=sub_03e7870(p,type,i,&index);
        d.index[field]=index;
        d.tint[field]=randomTint(part,"GetRandomDesc",0x80);
    }
    return d;
}

// @func 0x003e88f0
const Unk_CustomPart* GetPart(void*,I32 type,I32 variant,I32 slot,I32 index,bool buildSkeleton)
{
    auto table=types();
    if (!table || (U32)slot>12) return nullptr;
    if (type>=table->m_count) type=0;
    const auto& e=table->m_items[type];
    if (slot<=3) {
        auto group=slotList(e,slot);
        if (!group) return nullptr;
        auto list=parts(group->m_items[0]);
        return index<list->m_count ? list->m_items+index : nullptr;
    }
    if (slot==12) {
        if (!buildSkeleton || !e.skeleton.m_meshId) return nullptr;
        Unk_AllocContext context={11};
        auto part=(Unk_CustomPart*)sub_0c81270(0x50,&context,4);
        RECON_ASSERT(part,"pSkeletonPart",CUSTOM_FILE,"GetPart",0x1fa);
        if (!part) return nullptr;
        memset(part,0,0x50);
        auto meshes=(Unk_DcList<Unk_CustomPartMesh>*)sub_0c81270(16,&context,4);
        RECON_ASSERT(meshes,"pModelnames",CUSTOM_FILE,"GetPart",0x200);
        if (meshes) {
            meshes->m_count=1;
            meshes->m_items=&e.skeleton;
        }
        part->m_pMeshes=meshes;
        return part;
    }
    U32 key=type;
    if (slot==10 || slot==11) {
        auto group=e.groups[slot-9];
        if (group) {
            auto list=parts(group->m_items[0]);
            RECON_ASSERT(list,"pItemArray",CUSTOM_FILE,"GetPart",0x22b);
            if (index>=list->m_count) index=0;
            key=at<U32>(list->m_items+index,0x30);
        }
    }
    auto group=e.groups[0];
    if (variant>=group->m_count) variant=0;
    auto list=parts(group->m_items[variant]);
    if (list) {
        for (I32 i=0;i<list->m_count;i++) {
            auto part=list->m_items+i;
            if (at<I32>(part,0x2c)==slot && part->m_pMeshes->m_count>0 && at<U32>(part,0x30)==key)
                return part;
        }
    }
    return nullptr;
}

// @func 0x003e7dc0
U32 sub_03e7dc0(void* p,I32 type,I32 category,I32 index)
{
    auto part=GetPart(p,type,0,sub_03e7300(category),index,false);
    return part ? at<U32>(part,0) : 0;
}

// @func 0x003e79b0
void sub_03e79b0(void* p,I32 screen)
{
    I32 team=teamId();
    I32 type=sub_03e7cb0(p,team);
    at<U32>(save(screen),0x660+4*(team!=0))=entry(type).id;
    Desc& d=at<Desc>(p,0x2310);
    memset(d.index,0,8);
    d.index[0]=type;
    I32 index;
    auto part=sub_03e77f0(p,type,&index);
    d.index[1]=index;
    d.tint[0]=d.tint[1]=randomTint(part,"Initialize",0xa1);
    memset(d.index+1,0,4);
    memset(d.tint+1,0,16);
    for (I32 i=0;i<8;i++) {
        U32 value=d.index[i];
        if (i==0) value=entry(value).id;
        else if (i==1) value=sub_03e7d70(p,type,value);
        else if (i<=3) value=sub_03e7dc0(p,type,i,value);
        at<U32>(save(screen),0x668+4*i)=value;
    }
}

// @func 0x003e7e10
void sub_03e7e10(void*,I32 screen)
{
    for (I32 i=0;i<7;i++) {
        I32 offset=i<6 ? 0x670+i*4 : 0x308;
        U32 id=at<U32>(save(screen),offset);
        if (id && !sub_0406250(g_15dd3b0,0,id,0)) at<U32>(save(screen),offset)=0;
    }
}

// @func 0x003e8590
void sub_03e8590(void*)
{
    auto table=types();
    for (I32 i=0;i<table->m_count;i++) {
        for (auto group:table->m_items[i].groups) {
            if (!group) continue;
            for (I32 j=0;j<group->m_count;j++) {
                auto list=parts(group->m_items[j]);
                if (!list) continue;
                for (U32 k=0;k<(U32)list->m_count;k++) {
                    auto meshes=list->m_items[k].m_pMeshes;
                    if (!meshes) continue;
                    for (I32 m=0;m<meshes->m_count;m++) {
                        const auto& mesh=meshes->m_items[m];
                        if (mesh.m_meshId) sub_03e73b0((const char*)mesh.field_00);
                    }
                }
            }
        }
    }
}

// @func 0x003e87f0
U32 sub_03e87f0(void* p) { return at<U8>(p,0x23bb); }

// @func 0x003e8800
const Entry* sub_03e8800(void* p,I32,I32 index)
{
    auto table=types();
    if (!table || index>=at<U8>(p,0x23bb)) return nullptr;
    I32 type=((U8*)p+0x233b)[index];
    return type<table->m_count ? table->m_items+type : nullptr;
}

// @func 0x003e8860
I32 sub_03e8860(void*,const Entry* e)
{
    auto table=types();
    for (U32 i=0;i<(U32)table->m_count;i++)
        if (table->m_items+i==e) return i;
    return -1;
}

// @func 0x003e88b0
I32 sub_03e88b0(void* p,I32,I32 type)
{
    for (I32 i=0;i<at<U8>(p,0x23bb);i++)
        if (at<U8>(p,0x233b+i)==type) return i;
    return 0;
}

// @func 0x003ea330
I32 sub_03ea330(void*,I32 type,U32 key)
{
    // Q14: Resolve the type table before indexing the selected entry.
    const auto* table = types();
    auto list = table->m_items[type].groups[0];
    for (int i=0;i<list->m_count;i++)
        if (list->m_items[i]==key) return i;
    return 0;
}

// @func 0x003ea3a0
I32 sub_03ea3a0(void*,I32 type,I32 category,U32 id)
{
    const auto& e=entry(type);
    auto group=slotList(e,sub_03e7300(category));
    if (!group) return 0;
    auto list=parts(group->m_items[0]);
    if (list) {
        for (U32 i=0;i<(U32)list->m_count;i++)
            if (at<U32>(list->m_items+i,0)==id) return i;
    }
    return 0;
}

// On the profile path only index bytes are written. Tint clamping reads
// the destination's prior contents (hidden return buffer) in the image.
static void getDesc(Desc& d,void* p,I32 type,I32 team)
{
    CHECK_TEAM("GetDesc",0x3f9);
    if (at<U8>(p,0x2339) && teamId()==team) {
        d=at<Desc>(p,0x2310);
    } else {
        d.index[0]=type;
        d.index[1]=sub_03ea330(p,type,at<U32>(save(g_1590210),0x66c));
        for (int i=2;i<8;i++) {
            U32 id=at<U32>(save(g_1590210),0x668+4*i);
            d.index[i]=sub_03ea3a0(p,type,i,id);
        }
        d.index[7]=at<U8>(save(g_1590210),0x684);
        d.index[0]=type;
    }
    for (int slot=0;slot<4;slot++) {
        I32 field=sub_03e72e0(slot);
        auto part=GetPart(p,type,d.index[1],slot,d.index[field],false);
        if (!part || !part->m_tintId) continue;
        auto palette=LookupPointerOrDefault(part->m_tintId,nullptr);
        RECON_ASSERTF(palette,"pPalette",CUSTOM_FILE,"GetDesc",0x41d,"Missing palette for %s","");
        if (!palette) continue;
        float value=(float)d.tint[field];
        float last=(float)(at<I32>(palette,0)-1);
        if (value>last) value=last;
        d.tint[field]=value<0 ? 0 : (U32)value;
    }
}

// @func 0x003e9fd0
Desc sub_03e9fd0(void* p,I32,I32 type,I32 team)
{
    Desc d;
    getDesc(d,p,type,team);
    return d;
}

// @func 0x003e8200
void* sub_03e8200(void* out,void* p,U32 type,U32 team)
{
    getDesc(*(Desc*)out,p,type,team);
    return out;
}

// @func 0x003ea450
Unk_NetPlRecord28 sub_03ea450(void* p,I32 type,I32 team)
{
    I32 last=types()->m_count-1;
    Unk_NetPlRecord28 result;
    getDesc(*(Desc*)&result,p,type<last?type:last,team);
    return result;
}

// @func 0x003e9f30
U32 sub_03e9f30(void* p) { return sub_03e7cb0(p,teamId()); }

static Desc currentDesc(void* p)
{
    I32 type=sub_03e9f30(p);
    return sub_03e9fd0(p,0,type,teamId());
}

// @func 0x003e92a0
U32 sub_03e92a0(void* p)
{
    auto d=currentDesc(p);
    return at<U32>(&entry(d.index[0]),0x48);
}

// @func 0x003ea4a0
void sub_03ea4a0(void* p,const void* source)
{
    memcpy((U8*)p+0x2310,source,40);
}

// @func 0x003ea4c0
void sub_03ea4c0(void* p,I32 index,U32 value) { ((U8*)p+0x2310)[index]=value; }

// @func 0x003ea4d0
U32 sub_03ea4d0(void* p,I32 index) { return currentDesc(p).index[index]; }

// @func 0x003ea630
I32 sub_03ea630(void* p,I32 team,U32 id)
{
    CHECK_TEAM("GetTypeIndexFromId",0x53a);
    auto table=types();
    for (I32 i=0;i<table->m_count;i++) {
        auto& e=table->m_items[i];
        if (e.id==id && e.team==team) return i;
    }
    return sub_03e7cb0(p,team);
}

// @func 0x003ea5b0
I32 sub_03ea5b0(void* p)
{
    I32 screen=at<U32>(g_158d680,0x2890);
    I32 offset=teamId()?0x664:0x660;
    U32 id=at<U32>(save(screen),offset);
    return sub_03ea630(p,teamId(),id);
}

// @func 0x003ea740
U32 sub_03ea740(void* p,I32 category)
{
    I32 type=sub_03e9f30(p);
    U32 id=at<U32>(save(at<U32>(g_158d680,0x2890)),0x668+4*category);
    return category==7 ? id : sub_03ea3a0(p,type,category,id);
}

// The retail function consists solely of ret.
// @func 0x003ea8c0
void sub_03ea8c0() {}

// @func 0x003ea8d0
void sub_03ea8d0(void* p)
{
    U32 id=entry(at<I32>(p,0x2308)).id;
    I32 screen=g_1590210;
    I32 offset=teamId()?0x664:0x660;
    at<U32>(save(screen),offset)=id;
    at<Desc>(p,0x2310)=sub_03e9fd0(p,0,at<I32>(p,0x2308),teamId());
}

// @func 0x003ea9a0
void sub_03ea9a0(void* p)
{
    I32 type=sub_03e9f30(p);
    for (I32 i=0;i<8;i++) {
        U32 value=at<Desc>(p,0x2310).index[i];
        if (i==0) value=entry(value).id;
        else if (i==1) value=sub_03e7d70(p,type,value);
        else if (i<=4) value=sub_03e7dc0(p,type,i,value);
        at<U32>(save(g_1590210),0x668+4*i)=value;
    }
}

// @func 0x003eac00
void sub_03eac00(void* p)
{
    I32 team=teamId(),type=sub_03e7cb0(p,team);
    at<I32>(p,0x2308)=type;
    at<Desc>(p,0x2310)=sub_03e9fd0(p,0,type,team);
}

// Q14: Keep the team lookup and first-entry scan together for these flag setters.
static inline I32 FirstCurrentTeamIndex()
{
    I32 team=teamId();
    CHECK_TEAM("FirstEntryIndex",0x151);
    auto table=types();
    I32 index=0;
    for (I32 i=0;i<table->m_count;i++) {
        if (table->m_items[i].team==team) {
            index=i;
            break;
        }
    }
    return index;
}

// @func 0x003eab30
void sub_03eab30(void* p,U32 flag)
{
    // Q14: Scan the current team only for an enabled flag.
    if ((U8)flag) {
        at<I32>(p,0x2308)=FirstCurrentTeamIndex();
        sub_03eac00(p);
    }
    at<U8>(p,0x2338)=flag;
}

// @func 0x003eace0
void sub_03eace0(void* p,U32 flag)
{
    // Q14: Scan the current team only for an enabled flag.
    if ((U8)flag) at<I32>(p,0x2308)=FirstCurrentTeamIndex();
    at<U8>(p,0x2339)=flag;
}

// @func 0x003eada0
void sub_03eada0(void* p,int flag)
{
    // Q14: Scan the current team only for an enabled flag.
    if ((U8)flag) {
        at<I32>(p,0x2308)=FirstCurrentTeamIndex();
        sub_03eac00(p);
    }
    at<U8>(p,0x233a)=flag;
}

// @func 0x003eae70
void sub_03eae70(void* p)
{
    auto& count=at<U8>(p,0x23bb);
    count=0;
    auto list=types();
    for (U32 i=0;i<(U32)list->m_count;i++)
        if (list->m_items[i].team==teamId()) ((U8*)p+0x233b)[count++]=i;
}

// @func 0x003eaf10
void sub_03eaf10(void* p)
{
    for (I32 team=0;team<2;team++) {
        I32 type=GetRandomType(p,team);
        at<Desc>(p,0x23c0+40*team)=sub_03e9fd0(g_15d38c0,0,type,team);
    }
}

// @func 0x003eb0f0
void sub_03eb0f0()
{
    g_15d38bc=0;
    sub_03e7320(g_15d38c0);
}

// @func 0x003e7fe0
void sub_03e7fe0(void* p)
{
    PlayerBase* player=actor(p);
    if (!player) return;
    auto d=currentDesc(p);
    auto table=types();
    U32 skeleton=vslot<U32(*)(void*,int)>(player,0x2c0)(player,0);
    if (sub_09d1470(skeleton)!=table->m_items[d.index[0]].skeleton.m_meshId)
        sub_0a7f5b0(player);
}

// @func 0x003e8230
void sub_03e8230(void* p)
{
    at<U8>(p,0x2411)=0;
    PlayerBase* player=actor(p);
    if (!player) return;
    at<Desc>(player,0x700)=currentDesc(p);
    I32 offset=at<U8>(p,0x233a)?0x9b8:0x9c0;
    vslot<void(*)(void*,int)>(player,offset)(player,1);
    vslot<void(*)(void*,int)>(player,offset)(player,0);
    player->sub_046c460();
    auto target=vslot<void*(*)(void*)>(player,0x370)(player);
    vslot<void(*)(void*,U32)>(target,0x40)(target,0x80e056d1);
    at<U8>(p,0x2301)=1;
}

// @func 0x003e8410
void sub_03e8410(void* p)
{
    PlayerBase* player=actor(p);
    if (player && !player->sub_046c580()) at<Desc>(player,0x700)=currentDesc(p);
}

static bool ready(U32 id)
{
    return !id || sub_07a0260(g_1524a70.field_48,id);
}

static const Unk_DcMap* dcMap(U32 id)
{
    return (const Unk_DcMap*)LookupPointerOrDefault(id,nullptr);
}

// @func 0x003e8c40
bool sub_03e8c40(U32 id,const Unk_DcMap* sets,const Unk_DcMap* props)
{
    auto list=(const Unk_DcList<U32>*)sub_0bc4820(sets,id);
    if (list) {
        for (I32 i=0;i<list->m_count;i++) {
            auto ptr=(void**)sub_0bc4820(props,list->m_items[i]);
            if (!ptr || !*ptr) continue;
            U32 name=StringToStringId(at<const char*>(*ptr,0x30),true);
            if (!sub_07a0260(g_1524a70.field_48,name) || !ready(at<U32>(*ptr,0x40))) return false;
            void* extra=at<void*>(*ptr,0x88);
            if (extra && (!ready(at<U32>(extra,8)) || !ready(at<U32>(extra,0x18)))) return false;
        }
    }
    return true;
}

// @func 0x003e8d90
bool sub_03e8d90(void* p,const void* source)
{
    if (!ready(0x7b7878ff)) return false;
    auto sets=dcMap(0xd6888d82);
    auto props=dcMap(0x6d97f76f);
    if (!sets || !props) return false;
    auto d=(const Desc*)source;
    for (I32 slot=0;slot<13;slot++) {
        auto part=GetPart(p,d->index[0],d->index[1],slot,d->index[sub_03e72e0(slot)],true);
        if (!part) continue;
        auto meshes=part->m_pMeshes;
        if (meshes) {
            for (I32 i=0;i<meshes->m_count;i++)
                if (!ready(meshes->m_items[i].m_meshId)) return false;
        }
        if (part->m_propSetId && !sub_03e8c40(part->m_propSetId,sets,props)) return false;
    }
    return ready(at<U32>(&entry(d->index[0]),0x48));
}

// Two sets, current at 0 and pending at +0x1144, each store 13 x 5 IDs
// followed by the corresponding 64-byte model names.
// @func 0x003e8f30
bool sub_03e8f30(void* p)
{
    if (!at<U8>(p,0x2300)) return true;
    auto sets=dcMap(0xd6888d82);
    auto props=dcMap(0x6d97f76f);
    for (int slot=0;slot<13;slot++) {
        for (int i=slot*5;i<slot*5+5;i++) {
            if (!ready(at<U32>(p,4*i)) || !ready(at<U32>(p,0x1144+4*i))) return false;
        }
        if (sets && props) {
            for (int base=0x2288;base<=0x22bc;base+=0x34) {
                U32 id=at<U32>(p,base+4*slot);
                if (id && !sub_03e8c40(id,sets,props)) return false;
            }
        }
    }
    auto extra=(const Unk_DcList<Unk_CustomPartMesh>*)LookupPointer(0x2395b0f7);
    if (extra) {
        for (I32 i=0;i<extra->m_count;i++)
            if (!sub_07a0260(g_1524a70.field_48,extra->m_items[i].m_meshId)) return false;
    }
    return true;
}

// @func 0x003e9550
void sub_03e9550(void* p)
{
    if (!at<U8>(p,0x2300)) return;
    I32 type=sub_03e9f30(p);
    Desc d=sub_03e9fd0(p,0,type,teamId());
    memset((U8*)p+0x22bc,0,0x34);
    for (int slot=0;slot<13;slot++) {
        I32 index=slot==0 || slot==2 || slot==3 ? d.index[sub_03e72e0(slot)] : 0;
        U32* ids=(U32*)((U8*)p+0x1144)+slot*5;
        U8* names=(U8*)p+0x1248+slot*0x140;
        memset(ids,0,20);
        memset(names,0,0x140);
        auto part=GetPart(p,type,d.index[1],slot,index,true);
        if (!part) continue;
        if (part->m_pMeshes) {
            RECON_ASSERTF(part->m_pMeshes->m_count<=5,
                "pPart->m_modelNames->m_count <= DC::kSwappableSlotModelsPerSlot",
                CUSTOM_FILE,"Refresh",0x3ab,"More than %i models in custom slot\n",5);
            I32 count=part->m_pMeshes->m_count;
            for (I32 i=0;i<count && i<5;i++) {
                auto& mesh=part->m_pMeshes->m_items[i];
                ids[i]=mesh.m_meshId;
                memcpy(names+i*64,(const void*)mesh.field_00,64);
            }
        }
        at<U32>(p,0x22bc+4*slot)=part->m_propSetId;
    }
}

static void requestModel(const char* name)
{
    auto registry=g_1524a70.field_40;
    WantLoadInfo info(name);
    AddActorWantLoad(registry,&info);
}

// @func 0x003e9d00
void sub_03e9d00(U32 id,const Unk_DcMap* sets,const Unk_DcMap* props)
{
    auto list=(const Unk_DcList<U32>*)sub_0bc4820(sets,id);
    if (!list) return;
    for (I32 i=0;i<list->m_count;i++) {
        auto ptr=(void**)sub_0bc4820(props,list->m_items[i]);
        if (!ptr || !*ptr) continue;
        requestModel(at<const char*>(*ptr,0x30));
        if (at<U32>(*ptr,0x40)) requestModel(at<const char*>(*ptr,0x38));
        void* extra=at<void*>(*ptr,0x88);
        if (!extra) continue;
        if (at<U32>(extra,8)) requestModel(at<const char*>(extra,0));
        if (at<U32>(extra,0x18)) requestModel(at<const char*>(extra,0x10));
    }
}

// @func 0x003e98c0
void sub_03e98c0(void* p)
{
    sub_0794cd0(g_1524a70.field_40);
    auto& e=entry(currentDesc(p).index[0]);
    if (at<U32>(&e,0x48)) requestModel(at<const char*>(&e,0x40));
    for (int i=0;i<65;i++) {
        if (at<U32>(p,4*i)) requestModel((char*)p+0x104+64*i);
        if (at<U32>(p,0x1144+4*i)) requestModel((char*)p+0x1248+64*i);
    }
    auto sets=dcMap(0xd6888d82);
    auto props=dcMap(0x6d97f76f);
    if (sets && props) {
        for (int slot=0;slot<13;slot++) {
            for (int base=0x2288;base<=0x22bc;base+=0x34) {
                U32 id=at<U32>(p,base+4*slot);
                if (id) sub_03e9d00(id,sets,props);
            }
        }
    }
    auto extra=(const Unk_DcList<Unk_CustomPartMesh>*)LookupPointer(0x2395b0f7);
    if (extra) {
        for (I32 i=0;i<extra->m_count;i++)
            requestModel((const char*)extra->m_items[i].field_00);
    }
}

// @func 0x003e9390
void sub_03e9390(void* p)
{
    if (at<U8>(p,0x2301)) {
        at<U8>(p,0x2301)=0;
        return;
    }
    if (!at<U8>(p,0x2300)) return;
    PlayerBase* player=actor(p);
    if (player && player->sub_046c580()) return;
    sub_03e9550(p);
    sub_03e98c0(p);
    if (!sub_03e8f30(p)) return;
    U8* base=(U8*)p;
    if (!base[0x2411] && !memcmp(base,base+0x1144,0x104) &&
        !memcmp(base+0x2288,base+0x22bc,0x34)) return;
    base[0x2411]=1;
    memcpy(base,base+0x1144,0x104);
    memcpy(base+0x104,base+0x1248,0x1040);
    memcpy(base+0x2288,base+0x22bc,0x34);
    sub_03e8230(p);
}

// @func 0x003e9e90
void sub_03e9e90(void* p,Process* player)
{
    void* record = player ? at<void*>(player,0x78) : nullptr;
    U32 id = player ? at<U32>(player,0x8c) : 0;
    at<void*>(p,0x22f0) = record;
    at<U32>(p,0x22f8) = id;
}

// @func 0x003e9ec0
void sub_03e9ec0(void* p)
{
    if (at<U8>(p,0x2300)) {
        sub_03e7fe0(p);
        sub_03e9550(p);
    }
}

// @func 0x003e9ef0
void sub_03e9ef0(void* p)
{
    sub_03e9550(p);
    at<U8>(p,0x2300)=1;
}

// @func 0x003e9f10
void sub_03e9f10(void* p)
{
    at<U8>(p,0x2300)=0;
    sub_03e7390(p);
}
