// TU 238, game/ai/coordinator, 0x1e88f0..0x1fb460, 7 functions. pending4.
#include "unk/ai-search-util-238.h"
using namespace Search235;


// @func 0x001e3220
void sub_01e3220(void*,bool enabled,void* context){
    if(auto p=at<Group*>(context,0x30))at<I32>(p,0x6cdc)=enabled?1:2;
}


// @func 0x001e3240
const void* sub_01e3240(){
    auto settings=sub_0bc4d50(0x6171946a,0x103810db,nullptr);
    RECON_ASSERT(settings,"pSettings",SEARCH_UTIL_FILE,"GetSearchSettings",0x4a);
    return settings;
}


// @func 0x001e32a0
const char* sub_01e32a0(I32 state){
    static const char* const names[]={"None","CheckGraph","Regroup","CheckDead"};
    return state>=0&&state<4?names[state]:"???";
}


// @func 0x001e32c0
void sub_01e32c0(Pair238* p){
    auto leader=read238(p->leader),member=read238(p->member);
    RECON_ASSERT(!leader||leader!=member,"pLeader != pMember",SEARCH_UTIL_FILE,"Valid",0x6c);
}


// @func 0x001e33f0
void sub_01e33f0(Pair238* p,Pair238* other){
    auto a=read238(p->leader),b=read238(p->member);
    auto c=read238(other->leader),d=read238(other->member);
    RECON_ASSERT(!a||a!=c,"pLeader != pOtherLeader",SEARCH_UTIL_FILE,"ValidOther",0x79);
    RECON_ASSERT(!b||b!=d,"pMember != pOtherMember",SEARCH_UTIL_FILE,"ValidOther",0x7b);
    RECON_ASSERT(!a||a!=d,"pLeader != pOtherMember",SEARCH_UTIL_FILE,"ValidOther",0x7d);
    RECON_ASSERT(!b||b!=c,"pMember != pOtherLeader",SEARCH_UTIL_FILE,"ValidOther",0x7f);
}


// @func 0x001e36d0
void sub_01e36d0(Pair238* p,Character* n){
    // Both handle words are read before either is stored: built as a value, then copied.
    Unk_ProcessHandle h;
    h.m_pRec=n?n->m_pHandle:nullptr;
    h.m_id=n?n->field_8c:0;
    p->leader=h;
    p->leaderId=n?at<U32>(n,0xa8):0;
}


// @func 0x001e3710
void sub_01e3710(Pair238* p,Character* n){
    Unk_ProcessHandle h;
    h.m_pRec=n?n->m_pHandle:nullptr;
    h.m_id=n?n->field_8c:0;
    p->member=h;
    p->memberId=n?at<U32>(n,0xa8):0;
}


// @func 0x001e3750
bool sub_01e3750(Pair238* p,U32 id){
    return id&&(p->leaderId==id||p->memberId==id);
}


// @func 0x001e3770
bool sub_01e3770(Pair238* p,Character* n){
    if(!n)return false;
    Unk_ProcessHandleRec* rec=n->m_pHandle;
    U32 id=n->field_8c;
    return (rec==p->leader.m_pRec&&id==p->leader.m_id)
         ||(rec==p->member.m_pRec&&id==p->member.m_id);
}


// @func 0x001e37a0
I32 sub_01e37a0(Pair238* p){
    I32 count=read238(p->leader)!=nullptr;
    return count+(read238(p->member)!=nullptr);
}


// @func 0x001e38b0
Character* sub_01e38b0(Pair238* p){return read238(p->leader);}

// @func 0x001e3930
Character* sub_01e3930(Pair238* p){return read238(p->member);}

// @func 0x001e39b0
I32 sub_01e39b0(Pair238* p){
    I32 count=alive238(p->leader);
    return count+alive238(p->member);
}


// @func 0x001e3b60
I32 sub_01e3b60(Pair238* p){
    I32 count=active238(p->leader);
    return count+active238(p->member);
}


// @func 0x001e3d40
Character* sub_01e3d40(Pair238* p,Character* n){
    if(read238(p->leader)==n)return read238(p->member);
    return read238(p->member)==n?read238(p->leader):nullptr;
}


// @func 0x001e3eb0
Character* sub_01e3eb0(Pair238* p,Character* n){
    auto a=read238(p->leader),b=read238(p->member);
    if(a==n&&b&&!slot<bool>(b,0x6c0))return b;
    // Q14: Match the branch order at the return.
    if (b==n&&a&&!slot<bool>(a,0x6c0)) return a;
    return nullptr;
}


// @func 0x001e3fe0
Character* sub_01e3fe0(Pair238* p,Character* n){
    auto a=read238(p->leader),b=read238(p->member);
    if(a==n&&b&&sub_00a4b70(b))return b;
    // Q14: Match the branch order at the return.
    if (b==n&&a&&sub_00a4b70(a)) return a;
    return nullptr;
}


// @func 0x001e4110
U32 sub_01e4110(Pair238* p,Character* n){
    if(read238(p->leader)==n)return p->memberId;
    return read238(p->member)==n?p->leaderId:0;
}


// @func 0x001e4220
U32 sub_01e4220(Pair238* p){return p->memberId;}

// @func 0x001e4230
U32 sub_01e4230(Pair238* p){return p->leaderId;}


// @func 0x001e4240
bool sub_01e4240(Pair238* p,Character* n,Character* m){
    auto a=read238(p->leader),b=read238(p->member);
    // Q14: test leader then member in both orders, short-circuiting the direct match.
    return (a == n && b == m) || (a == m && b == n);
}


// @func 0x001e4360
bool sub_01e4360(Pair238* p,U32 a,U32 b){
    if (!a || !b) return false;
    // Q14: Read both 32-bit IDs separately and accept either order.
    U32 leaderId;
    __builtin_memcpy(&leaderId, &p->leaderId, sizeof(leaderId));
    const U32 memberId = p->memberId;
    return (leaderId == a && memberId == b) || (memberId == a && leaderId == b);
}


// @func 0x001e4390
Character* sub_01e4390(Pair238* p)
{
    // Q14: resolve the handles in leader-first order, validating each
    // before the state check and resolving the chosen participant again.
    if (read238(p->leader) && !slot<bool>(read238(p->leader), 0x6c0))
        return read238(p->leader);
    if (read238(p->member) && !slot<bool>(read238(p->member), 0x6c0))
        return read238(p->member);
    return nullptr;
}


// @func 0x001e45f0
Character* sub_01e45f0(Pair238* p)
{
    // Q14: resolve the handles in leader-first order, validating each
    // before the state check and resolving the chosen participant again.
    if (read238(p->leader) && sub_00a4b70(read238(p->leader)))
        return read238(p->leader);
    if (read238(p->member) && sub_00a4b70(read238(p->member)))
        return read238(p->member);
    return nullptr;
}


// @func 0x001e4850
bool sub_01e4850(Pair238* p,Character* n,bool* leader,bool* member){
    if(!n)return false;
    if(read238(p->leader)==n){if(leader)*leader=true;return true;}
    if(read238(p->member)==n){if(member)*member=true;return true;}
    return false;
}


// @func 0x001e4980
void sub_01e4980(Pair238* p){sub_01e36d0(p,nullptr);}

// @func 0x001e49a0
void sub_01e49a0(Pair238* p){sub_01e3710(p,nullptr);}


// @func 0x001e49c0
void sub_01e49c0(Pair238* p,I32 a,I32 b,Unk_AiFrame frame){
    p->state=1;
    p->field34=a;
    p->field38=b;
    p->frame3c=frame.m_value;
    p->flags&=~16;
}


// Q14: shifted flag written first, as in the original `or al, sil` [V 0x1e49e9].
// @func 0x001e49e0
void sub_01e49e0(Pair238* p,bool flag){p->flags=(flag<<4)|(p->flags&~16);}

// @func 0x001e49f0
void sub_01e49f0(Pair238* p){
    p->state=0;
    p->field38=-1;
    p->frame44=none;
    p->frame48=none;
    p->flags&=~0x60;
}


// @func 0x001e4a20
void sub_01e4a20(Pair238* p,Unk_AiFrame frame){
    // Q14: Copy the frame value independently for both destinations.
    memcpy(&p->frame44, &frame.m_value, sizeof(p->frame44));
    p->frame48=frame.m_value;
}

// @func 0x001e4a30
bool sub_01e4a30(Pair238* p){return p->state==1;}

// @func 0x001e4a40
I32 sub_01e4a40(Pair238* p){return p->field34;}

// @func 0x001e4a50
I32 sub_01e4a50(Pair238* p){return p->field38;}

// @func 0x001e4a60
Unk_AiFrame sub_01e4a60(Pair238* p){return frame238(p->frame3c);}

// @func 0x001e4a70
I32 sub_01e4a70(Pair238* p){return p->field40;}

// @func 0x001e4a80
void sub_01e4a80(Pair238* p,I32 value){p->field40=value;}

// @func 0x001e4a90
bool sub_01e4a90(Pair238* p){return p->flags&16;}

// @func 0x001e4aa0
Unk_AiFrame sub_01e4aa0(Pair238* p){return frame238(p->frame44);}

// @func 0x001e4ab0
Unk_AiFrame sub_01e4ab0(Pair238* p){return frame238(p->frame48);}

// @func 0x001e4ac0
bool sub_01e4ac0(Pair238* p){return p->state==2;}

// @func 0x001e4ad0
void sub_01e4ad0(Pair238* p,bool regroup){p->state=regroup?2:0;}

// @func 0x001e4ae0
bool sub_01e4ae0(Pair238* p){return p->flags&1;}

// @func 0x001e4af0
bool sub_01e4af0(Pair238* p){return p->flags&2;}


// @func 0x001e4b00
void sub_01e4b00(Pair238* p,Character* n){
    sub_01e32c0(p);
    if(read238(p->leader)==n)p->flags|=1;
    if(read238(p->member)==n)p->flags|=2;
}


// @func 0x001e4c10
bool sub_01e4c10(Pair238* p,Character* n){
    sub_01e32c0(p);
    if(read238(p->leader)==n)return p->flags&1;
    return read238(p->member)==n&&(p->flags&2);
}


// @func 0x001e4d20
bool sub_01e4d20(Pair238* p,Character*){
    auto a=read238(p->leader),b=read238(p->member);
    // Q14: Check the leader and member in order, exiting on the first missing flag.
    if (a && sub_00a4b70(a) && !(p->flags & 1)) return false;
    if (b && sub_00a4b70(b) && !(p->flags & 2)) return false;
    return true;
}


// @func 0x001e4e50
bool sub_01e4e50(Pair238* p,Character*){
    auto a=read238(p->leader),b=read238(p->member);
    return (!a&&!b)||(a&&sub_00a4b70(a)&&(p->flags&1))||(b&&sub_00a4b70(b)&&(p->flags&2));
}


// @func 0x001e4f80
void sub_01e4f80(Pair238* p){p->state=0;p->flags&=~3;}


// @func 0x001e4f90
void sub_01e4f90(Pair238* p,Process* n,U32 id,Unk_AiFrame frame){
    Unk_ProcessHandle h;
    h.m_pRec=n?n->m_pHandle:nullptr;
    h.m_id=n?n->field_8c:0;
    p->target=h;
    p->targetId=id;
    p->frame64=frame.m_value;
}


// @func 0x001e4fc0
Process* sub_01e4fc0(Pair238* p){return Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,0x50));}

// @func 0x001e5040
U32 sub_01e5040(Pair238* p){return p->targetId;}

// @func 0x001e5050
Unk_AiFrame sub_01e5050(Pair238* p){return frame238(p->frame64);}

// @func 0x001e5060
void sub_01e5060(Pair238* p){clear(p,0x50);p->targetId=0;p->frame64=none;}

// @func 0x001e5080
bool sub_01e5080(Pair238* p){return p->state==3;}

// @func 0x001e5090
void sub_01e5090(Pair238* p,bool checkDead){p->state=checkDead?3:0;}

// @func 0x001e50a0
bool sub_01e50a0(Pair238* p){return p->flags&4;}

// @func 0x001e50b0
bool sub_01e50b0(Pair238* p){return p->flags&8;}


// Q14: in the second update the shifted flag is written first, as in the original
// `or al, r14b` [V 0x1e51d0].  UNRESOLVED: the first update still gives `or cl, al` [V 0x1e5153].
// @func 0x001e50c0
void sub_01e50c0(Pair238* p,Character* n,bool flag){
    sub_01e32c0(p);
    if(read238(p->leader)==n)p->flags=(p->flags&~4)|(flag<<2);
    if(read238(p->member)==n)p->flags=(flag<<3)|(p->flags&~8);
}


// @func 0x001e51e0
bool sub_01e51e0(Pair238* p){
    auto a=read238(p->leader),b=read238(p->member);
    // Q14: Check the leader and member in order, exiting on the first missing flag.
    if (a && sub_00a4b70(a) && !(p->flags & 4)) return false;
    if (b && sub_00a4b70(b) && !(p->flags & 8)) return false;
    return true;
}


// @func 0x001e5310
float sub_01e5310(void* data){return at<float>(data,4)+at<float>(data,12)*0.5f;}

// @func 0x001e5330
bool sub_01e5330(void* data){return at<float>(data,16)<250;}

// @func 0x001e5350
bool sub_01e5350(void* data){return at<float>(data,16)>400;}


// @func 0x001e5370
Pair238* sub_01e5370(Group* g,I32 index){
    RECON_ASSERT(index>=0&&index<pairCount(g),"index >= 0 && index < m_numSearchGroups",
                 SEARCH_UTIL_FILE,"GetSearchGroupByIndex",0x2a1);
    return pairs(g)+index;
}


// @func 0x001e53d0
Pair238* sub_01e53d0(Group* g,I32 index){
    RECON_ASSERT(index>=0&&index<pairCount(g),"index >= 0 && index < m_numSearchGroups",
                 SEARCH_UTIL_FILE,"GetSearchGroupByIndex",0x2a8);
    return pairs(g)+index;
}


// @func 0x001e5430
Pair238* sub_01e5430(Group* g,U32 name){
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e5370(g,i);
        if(p->name==name)return p;
    }
    return g_157e0d0;
}


// @func 0x001e54e0
Pair238* sub_01e54e0(Group* g,U32 name){
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e5370(g,i);
        if(p->name==name)return p;
    }
    return nullptr;
}


// @func 0x001e55a0
Pair238* sub_01e55a0(Group* g,U32 name){
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e53d0(g,i);
        if(p->name==name)return p;
    }
    return g_157e0d0;
}


// @func 0x001e5650
U32 sub_01e5650(Group* g,Character* n){
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e5370(g,i);
        if(sub_01e3770(p,n))return p->name;
    }
    return 0;
}


// @func 0x001e5790
bool sub_01e5790(Group* g,void* regroup){
    if(at<U8>(regroup,0x4e))return true;
    for(U32 i=0;i<at<U32>(regroup,0x24);++i){
        U32 name=at<U32>(regroup,4+i*4);
        RECON_ASSERT(name,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,"IsRegroupDone",0x303);
        auto p=sub_01e5430(g,name);
        if(!(at<I32>(regroup,0x24)>=2?sub_01e4e50(p,nullptr):sub_01e4d20(p,nullptr)))return false;
    }
    return true;
}


// @func 0x001e58d0
U32 sub_01e58d0(Group* g,Character** out,I32 cap){
    auto it=members(g).sub_01d57d0(),end=members(g).sub_01d5920();
    I32 count=0;
    for(;it!=end;++it){
        if(U32(it.m_index)>7)continue;
        auto n=(Character*)resolve(it.m_pGroup,8+16*it.m_index);
        if(!n||slot<bool>(n,0x6c0)||resolve(n,0x1070)||sub_00c2d00(n)||!sub_00c0c80(n))continue;
        out[count++]=n;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001e5a90
U32 sub_01e5a90(Group* g,Character** out,U32 cap){
    auto it=members(g).sub_01d57d0(),end=members(g).sub_01d5920();
    U32 count=0;
    for(;it!=end;++it){
        if(U32(it.m_index)>7)continue;
        auto n=(Character*)resolve(it.m_pGroup,8+16*it.m_index);
        if(n&&!slot<bool>(n,0x6c0)){
            out[count++]=n;
            if(count>=cap)break;
        }
    }
    return count;
}


// @func 0x001e5bc0
I32 sub_01e5bc0(Group*,Character** npcs,void** data,I32* indices,I32 cap,
                         Character** src,void** items,U32 size){
    I32 count=0;
    for(U32 i=0;i<size;++i){
        if(!src[i]||slot<bool>(src[i],0x6c0)||!items[i])continue;
        npcs[count]=src[i];
        data[count]=items[i];
        indices[count++]=i;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001e5c70
I32 sub_01e5c70(Group* g,Character** out,I32 cap){
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    I32 count=0;
    for(U32 i=0;i<size;++i){
        if(sub_01e5d00(g,available[i]))continue;
        out[count++]=available[i];
        if(count>=cap)break;
    }
    return count;
}

static void validatePairs238(Group* g){
    for(I32 i=0;i<pairCount(g);++i)sub_01e32c0(pairs(g)+i);
    for(I32 i=0;i<pairCount(g);++i)
        for(I32 j=0;j<pairCount(g);++j)
            if(i!=j)sub_01e33f0(pairs(g)+i,pairs(g)+j);
}


// @func 0x001e5d00
bool sub_01e5d00(Group* g,Character* n){
    validatePairs238(g);
    for(I32 i=0;i<pairCount(g);++i)
        if(sub_01e4850(pairs(g)+i,n,nullptr,nullptr))return true;
    return false;
}


// @func 0x001e5e50
void sub_01e5e50(Group* g){
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    for(U32 i=0;i<size;++i){
        auto sk=knowledge238(available[i]);
        auto cmd=command238(1);
        sub_0229fa0(sk,&cmd);
    }
}


// @func 0x001e5f40
void sub_01e5f40(Group* g){
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    for(U32 i=0;i<size;++i){
        auto sk=knowledge238(available[i]);
        auto cmd=command238(1);
        sub_0229fa0(sk,&cmd);
    }
}


// @func 0x001e6030
void sub_01e6030(Group* g,Pair238* p,void*,U32 arg){
    Character* speaker;
    if(read238(p->leader))speaker=read238(p->leader);
    else if(read238(p->member))speaker=read238(p->member);
    else return;
    Unk_Region* region=nullptr;
    if(U32(p->field38)!=g_151a1c8&&U32(p->field38)==graph238(g)->m_graphId){
        RECON_ASSERT(p->field34,"searchRegionNameId != INVALID_STRING_ID",
                     SEARCH_UTIL_FILE,"SingleGroupSayFoundNothing",0x3aa);
        region=regionObject238(sub_01e65c0(g,p->field34));
    }
    if(!speaker)return;
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    addFact238(facts,0xb01c028e,at<U32>(speaker,0xa8));
    if(auto partner=sub_01e3d40(p,speaker))addFact238(facts,0x794b37d3,at<U32>(partner,0xa8));
    if(region)addFact238(facts,0x7d92fcdc,at<U32>(region,8));
    remember238(g,0x68b28429,at<U32>(speaker,0xa8),arg);
    sub_0016fc0(g_1565d90,0x68b28429,&facts,&g_16207d0,nullptr);
}


// @func 0x001e65c0
Unk_SearchRegion* sub_01e65c0(Group* g,U32 id){
    auto r=sub_01f5320(g,id);
    return r?r:(Unk_SearchRegion*)g_157e0d8;
}


// @func 0x001e6610
bool sub_01e6610(Group* g,U32 id){
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i)if(live[i]&&sub_00c38c0(live[i],id))return true;
    return false;
}


// @func 0x001e7d30
I32 sub_01e7d30(Group* g){
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    I32 count=0;
    for(U32 i=0;i<size;++i)count+=sub_00c0c80(live[i])&&sub_00a4b70(live[i]);
    return count;
}


// @func 0x001eb410
bool sub_01eb410(Group*,const V* point,Character** npcs,bool* used,I32 count,
                         I32* index,I32* selected){
    float best=__FLT_MAX__;
    I32 found=-1;
    for(I32 i=0;i<count;++i){
        if(used[i])continue;
        float d=square238(point->m-pos238(npcs[i]).m);
        if(d<best){best=d;found=i;}
    }
    *index=found;
    *selected=found>=0;
    return found>=0;
}


// @func 0x001ed3c0
bool sub_01ed3c0(Group* g,Pair238* p){
    if(sub_01e39b0(p)<=0||!p->field34)return false;
    auto r=sub_01e65c0(g,p->field34);
    return at<U8>(r,0x117)||at<U8>(r,0x118);
}


// @func 0x001ed950
void sub_01ed950(Group* g){validatePairs238(g);}


// @func 0x001eda30
U8* sub_01eda30(Group* g,U32 id){
    RECON_ASSERT(id,"regionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"GetSearchSubGraph",0xe9e);
    return (U8*)sub_01e65c0(g,id)+0x14;
}


// @func 0x001edad0
void sub_01edad0(Group* g){
    at<U64>(g,0x5160)=0;  // Reset the pair count and the adjacent word together.
    for(I32 i=0;i<16;++i)resetPair238(pairs(g)+i);
}


// @func 0x001ee500
I32 sub_01ee500(Group* g,Target* out,I32 cap){
    I32 count=0;
    for(U32 i=0;i<targetCount238(g);++i){
        auto& t=target238(g,i);
        // The cap test runs for skipped entries too (jne 0x1ee591 lands on it).
        if(!t.flags)out[count++]=t;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001ee5b0
void sub_01ee5b0(Group* g,I32 index){
    auto p=pairs(g);
    RECON_ASSERT(p[index].name,"groupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"UnregisterSearchGroup",0xade);
    resetPair238(p+index);
    for(I32 i=index;i<pairCount(g)-1;++i)p[i]=p[i+1];
    --pairCount(g);
}


// @func 0x001ee7c0
Character* sub_01ee7c0(Group* g,Character* n){
    validatePairs238(g);
    for(I32 i=0;i<pairCount(g);++i){
        auto p=pairs(g)+i;
        if(sub_01e3770(p,n))return sub_01e3d40(p,n);
    }
    return nullptr;
}


// @func 0x001ee950
bool sub_01ee950(Group* g,Character* a,Character* b){
    for(I32 i=0;i<pairCount(g);++i)if(sub_01e4240(pairs(g)+i,a,b))return true;
    return false;
}


// @func 0x001ee9c0
bool sub_01ee9c0(Group* g,U32 a,U32 b){
    for(I32 i=0;i<pairCount(g);++i)if(sub_01e4360(pairs(g)+i,a,b))return true;
    return false;
}


// @func 0x001ef0f0
void sub_01ef0f0(Group* g,U32 name){
    for(U32 i=0;i<U32(pairCount(g));++i)
        if(sub_01e53d0(g,i)->name==name)return sub_01ee5b0(g,i);
}


// @func 0x001f1270
bool sub_01f1270(Group* g,U32 id,V* point){
    if(at<I32>(g,0x6bb0)>0){
        if(auto t=(Target*)sub_01f6860(g,id)){*point=t->pos;return true;}
    }
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i){
        if(live[i]&&at<U32>(live[i],0xa8)==id){*point=pos238(live[i]);return true;}
    }
    return false;
}


// @func 0x001f3690
void sub_01f3690(Group* g){
    deadCount238(g)=0;
    for(U32 i=0;i<4;++i){
        auto& record=dead238(g,i);
        record.frame=none;
        assign238(record.actor,nullptr);
        record.assigned=record.animDone=false;
        record.count=record.id=0;
    }
}


// @func 0x001f4a10
void sub_01f4a10(Group* g){
    at<U8>(g,0x6ce8)&=~0x30;
    at<I32>(g,0x6cc8)=at<I32>(g,0x6cd4)=none;
    graph238(g)->m_numSearchNodes=0;
    graph238(g)->m_graphId=g_151a1c8;
    at<I32>(g,0x5230)=0;
    at<U32>(g,0x5234)=g_151a1c8;
    for(I32 i=0;i<20;++i){
        auto r=region238(g,i);
        at<I32>(r,0x74)=0;
        at<U32>(r,0x78)=g_151a1c8;
        at<U8>(r,0x115)=0;
    }
}


// @func 0x001f59b0
Character* sub_01f59b0(Group* g,const V* point){
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    Character* found=nullptr;
    float best=__FLT_MAX__;
    for(U32 i=0;i<size;++i){
        // Q14: Keep the position local and add the permuted pair first in the distance sum.
        const auto position = pos238(available[i]);
        const Vec delta = point->m - position.m;
        float d = UnkV_Dot3P(delta, delta)[0];
        if(d<best){best=d;found=available[i];}
    }
    return found;
}


// @func 0x001f5a60
void sub_01f5a60(Group* g){
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i){
        auto sk=knowledge238(live[i]);
        sub_022a3c0(sk);
        sub_022a680(sk);
    }
}


// @func 0x001f5ad0
bool sub_01f5ad0(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    return name&&sub_01e4c10(sub_01e5430(g,name),n);
}


// @func 0x001f5ba0
bool sub_01f5ba0(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    if(!name)return false;
    for(U32 i=0;i<at<U32>(g,0x6a28);++i){
        auto record=regroup238(g,i);
        if(!hasPair238(record,name))continue;
        for(U32 j=0;j<at<U32>(record,0x24);++j){
            auto p=sub_01e54e0(g,at<U32>(record,4+4*j));
            if(p&&(p->flags&3)==3)return false;
        }
        break;
    }
    return true;
}


// @func 0x001f60c0
void sub_01f60c0(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    if(!name)return;
    auto p=sub_01e55a0(g,name);
    if(sub_01e3770(p,n))sub_01e4b00(p,n);
}


// @func 0x001f61c0
bool sub_01f61c0(Group* g,Pair238* p){
    sub_01e32c0(p);
    if(!sub_01e37a0(p))return false;
    for(U32 i=0;i<at<U32>(g,0x6a28);++i){
        RECON_ASSERT(p->name,"searchGroupNameId != INVALID_STRING_ID",
                     SEARCH_COORD_HEADER,"HasSearchGroup",0x2d2);
        if(hasPair238(regroup238(g,i),p->name))break;
    }
    return p->state==2;
}


// @func 0x001f64a0
void sub_01f64a0(Target* t,Character* n,Unk_AiFrame frame){
    *t=Target{};
    t->id=at<U32>(n,0xa8);
    t->pos=pos238(n);
    t->first=frame.m_value;
    t->flags=0;
}


// @func 0x001f6720
void sub_01f6720(Group* g,Character* n,Unk_AiFrame frame){
    auto& count=targetCount238(g);
    if(I32(count)>7)return;
    sub_01f64a0(&target238(g,count),n,frame);
    ++count;
}


// @func 0x001f68a0
void sub_01f68a0(Group* g){
    U32& count=targetCount238(g);
    for(U32 i=0;i<count;++i){
        auto& t=target238(g,i);
        if(t.flags!=3)continue;
        U32 j=0;
        while(j<deadCount238(g)&&dead238(g,j).id!=t.id)++j;
        if(j<deadCount238(g))continue;
        for(U32 k=i;k<count-1;++k)target238(g,k)=target238(g,k+1);
        --count;
        return;
    }
}


// @func 0x001f69b0
bool sub_01f69b0(void* data,Unk_Npc* npc){
    auto g=(Group*)data;
    auto n=(Character*)npc;
    U32 name=sub_01e5650(g,n);
    if(!name)return true;
    auto p=sub_01e5430(g,name);
    if(read238(p->leader)==n)return p->flags&4;
    if(read238(p->member)==n)return p->flags&8;
    return true;
}


// @func 0x001f6b70
I32 sub_01f6b70(void* data,Unk_Npc* npc){
    auto g=(Group*)data;
    U32 name=sub_01e5650(g,(Character*)npc);
    if(!name)return 1;
    for(U32 i=0;i<deadCount238(g);++i){
        auto& record=dead238(g,i);
        bool found=false;
        I32 count=0;
        for(U32 j=0;j<record.count;++j){
            U32 id=record.groups[j];
            RECON_ASSERT(id,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,"GetNumCheckDeadBodyDoneNpcs",0x1308);
            found|=name==id;
            if(auto p=sub_01e54e0(g,id)){
                if(read238(p->leader))count+=bool(p->flags&4);
                if(read238(p->member))count+=bool(p->flags&8);
            }
        }
        if(found)return count;
    }
    return 0;
}


// @func 0x001f6e10
void sub_01f6e10(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    if(name)sub_01e50c0(sub_01e55a0(g,name),n,true);
}


// @func 0x001f6ef0
void sub_01f6ef0(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    if(!name)return;
    for(U32 i=0;i<deadCount238(g);++i){
        auto& record=dead238(g,i);
        for(U32 j=0;j<record.count;++j){
            U32 id=record.groups[j];
            RECON_ASSERT(id,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,"SetNpcCheckDeadBodyAnimDone",0x133c);
            if(id==name&&sub_01e54e0(g,name)){record.animDone=true;break;}
        }
    }
}


// @func 0x001f7070
bool sub_01f7070(void* data,Unk_Npc* npc){
    auto g=(Group*)data;
    auto n=(Character*)npc;
    U32 name=sub_01e5650(g,n);
    if(!name)return false;
    for(U32 i=0;i<deadCount238(g);++i){
        auto& record=dead238(g,i);
        for(U32 j=0;j<record.count;++j){
            U32 id=record.groups[j];
            RECON_ASSERT(id,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,"RequestDoCheckDead",0x135a);
            if(id==name&&sub_01e54e0(g,name)&&!record.assigned){
                assign238(record.actor,n);
                record.assigned=true;
                return true;
            }
        }
    }
    return false;
}


// @func 0x001f7230
Unk_Npc* sub_01f7230(void* data,I32 id){
    auto g=(Group*)data;
    for(U32 i=0;i<deadCount238(g);++i){
        auto& record=dead238(g,i);
        if(record.id==U32(id)&&record.assigned)return (Unk_Npc*)resolve(&record.actor,0);
    }
    return nullptr;
}


// @func 0x001f7380
void sub_01f7380(Group* g,U32 id){
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i){
        auto n=live[i];
        if(auto entity=sub_021cc50(at<void*>(n,0xf40),id))
            sub_021b5b0(at<void*>(n,0xf40),entity);
    }
}


// @func 0x001fcad0
bool sub_01fcad0(void* data,Unk_Npc* npc,bool* own){
    auto g=(Group*)data;
    auto n=(Character*)npc;
    *own=false;
    if(sub_01fcb60(g,n)){*own=true;return true;}
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i){
        if(!live[i]||live[i]==n)continue;
        if(auto entity=sub_009c740(live[i]))if(sub_020d100(entity))return true;
    }
    return false;
}


// @func 0x001fcb60
bool sub_01fcb60(Group*,Character* n){
    if(!sub_00a4b70(n))return false;
    auto threats=sub_021de90(at<void*>(n,0xf40));
    for(I32 i=0;i<threats->sub_01ffbd0();++i){
        auto entity=threats->GetThreat(i);
        if(entity&&sub_020c9f0(entity,frame238(at<I32>(entity,0x54))).m_value<300)return true;
    }
    auto target=sub_009c740(n);
    if(!target)return false;
    U32 index=at<U32>(target,0x48)-1;
    if(index<9&&(0x143u&(1u<<index)))return false;
    return sub_020d100(target)||!(at<U8>(target,0x1fd)&0x40);
}


// @func 0x001e7b30
bool sub_01e7b30(Group* g,Character* n,U32* id,V* point,U32* groupName){
    *id=0;
    *point=V(_mm_setzero_ps());
    *groupName=0;
    if(slot<bool>(n,0x6c0))return false;
    U32 found=0;
    V pos(_mm_setzero_ps());
    U32 name=sub_01e5650(g,n);
    if(!name)return false;
    auto p=sub_01e5430(g,name);
    if(sub_01e4fc0(p)||p->state==3)return false;
    if(!sub_01e8210(g,name,n,&found,&pos)&&!sub_01e86c0(g,name,n,&found,&pos))return false;
    *id=found;
    *point=pos;
    *groupName=name;
    return true;
}


// @func 0x001e7da0
U32 sub_01e7da0(Group* g,Character* n){
    validatePairs238(g);
    for(I32 i=0;i<pairCount(g);++i){
        auto p=pairs(g)+i;
        if(sub_01e3770(p,n))return sub_01e4110(p,n);
    }
    return 0;
}


// @func 0x001ed440
bool sub_01ed440(Group*,Character** npcs,bool* used,I32 count,I32* indices,I32* size){
    float best=__FLT_MAX__;
    I32 a=-1,b=-1,last=-1,available=0;
    for(I32 i=0;i<count;++i){
        if(used[i])continue;
        V pos=pos238(npcs[i]);
        for(I32 j=i+1;j<count;++j){
            if(used[j])continue;
            float d=square238(pos238(npcs[j]).m-pos.m);
            if(d<best){best=d;a=i;b=j;}
        }
        ++available;
        last=i;
    }
    if(available==1){indices[0]=last;*size=1;return true;}
    if(a<0||b<0)return false;
    indices[0]=a;
    indices[1]=b;
    *size=2;
    return true;
}


// @func 0x001ed5e0
void sub_01ed5e0(Group* g,void* record){
    for(U32 i=0;i<at<U32>(record,0x24);++i){
        U32 name=at<U32>(record,4+4*i);
        RECON_ASSERT(name,"groupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"ValidSearchUtilInfo",0x79c);
        auto p=sub_01e55a0(g,name);
        if(p->field30>0)p->field30=none;
    }
}


// @func 0x001ed780
U32 sub_01ed780(Group* g,Character* leader,Character* member){
    if(pairCount(g)>=16)return 0;
    auto p=pairs(g)+pairCount(g);
    resetPair238(p);
    char name[64];
    sub_0007af0(name,"SG_%d",at<I32>(g,0x5164));
    p->name=StringToStringId(name,true);
    sub_01e36d0(p,leader);
    sub_01e3710(p,member);
    ++pairCount(g);
    ++at<I32>(g,0x5164);
    return p->name;
}


// @func 0x001f2da0
I32 sub_01f2da0(Group* g,U32* names,I32 cap){
    I32 count=0;
    for(I32 i=0;i<at<I32>(g,0x68c0);++i){
        auto r=checkedRegion238(g,i);
        if(!at<U8>(r,0x116))continue;
        RECON_ASSERT(at<U32>(r,0x110),"searchRegionInfo.GetRegionNameId() != INVALID_STRING_ID",
            SEARCH_UTIL_FILE,"GetNumGoodRegroupSearchRegionNames",0xd79);
        names[count++]=at<U32>(r,0x110);
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001f2eb0
void sub_01f2eb0(Group* g){
    auto& flags=at<U16>(g,0x6ce8);
    if(!(flags&1))return;
    auto player=GetPlayer(0);
    if(!player)return;
    if(flags&0x100){
        if(sub_01f3080(g,flags&0x200)&&(flags&0x400))sub_01f30e0(g,false);
        flags&=~0x700;
        return;
    }
    if(at<I32>(g,0x6cbc)!=2)return;
    if(g_15761d0[0x178])g_15761d0[0x178]=0;
    else{
        auto graph=graph238(g);
        if(tick()-at<I32>(g,0x6cc8)<=9000&&graph->GetNumSearchNodes()>=64)return;
        auto poly=sub_08991d0(&at<NavPolyHandle>(player,0x6c0));
        if(sub_023d8f0(graph,NavPolyHandle(poly))!=-1||sub_023da20(graph,NavPolyHandle(poly))!=-1)return;
    }
    sub_01f3470(g,false,true);
}


// @func 0x001f34c0
void sub_01f34c0(Group* g){
    at<I32>(g,0x6a28)=0;
    for(I32 i=0;i<4;++i){
        auto r=regroup238(g,i);
        at<I32>(r,0)=none;
        at<I32>(r,0x24)=0;
        clear(r,0x38);
        clear(r,0x28);
        for(I32 j=0x4c;j<=0x50;++j)r[j]=0;
        at<I32>(r,0x48)=none;
    }
}


// @func 0x001f3770
bool sub_01f3770(Group* g,bool force){
    auto& flags=at<U16>(g,0x6ce8);
    flags&=~0x30;
    if(auto player=GetPlayer(0)){
        Unk_AllocContext context{11};
        PushAllocator(&context,"",0,"");
        Unk_SearchGraph scratch{};
        scratch.m_graphId=g_151a1c8;
        sub_023e4a0(&scratch,at<I32>(g,0x51d4),at<I32>(g,0x51e4));
        auto poly=sub_08991d0(&at<NavPolyHandle>(player,0x6c0));
        if(sub_023b380(NavPolyHandle(poly),nullptr,&scratch,false)&&(scratch.GetNumSearchNodes()>16||force)){
            auto graph=graph238(g);
            sub_023e7e0(graph,&scratch);
            bool linked=sub_023ec30(graph,(U8*)g+0x51f0);
            flags=(flags&~0x30)|0x10|(linked<<5);
        }
        PopAllocator();
    }
    return flags&0x10;
}


// @func 0x001f4860
bool sub_01f4860(Group* g){
    auto& count=at<U32>(g,0x68c0);
    auto graph=graph238(g);
    sub_01f4a90(graph,region238(g,0),count,frame238(graph->m_graphId),0);
    for(U32 i=0;i<count;){
        if(at<I32>(region238(g,i),0x74)>0){++i;continue;}
        for(U32 j=i;j<count-1;++j)copyRegion238(region238(g,j),region238(g,j+1));
        --count;
        i=0;
    }
    return I32(count)>0;
}


// @func 0x001f8600
void sub_01f8600(Group* g,Character* n){
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e53d0(g,i);
        if(sub_01e4fc0(p)==n)sub_01e5060(p);
    }
}


// @func 0x001faf40
I32 sub_01faf40(Group* g,void* record,U32* names,I32 cap){
    I32 count=0;
    for(U32 i=0;i<at<U32>(record,0x24);++i){
        U32 name=at<U32>(record,4+4*i);
        if(sub_01e3b60(sub_01e5430(g,name))<=0)continue;
        names[count++]=name;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001e7360
void sub_01e7360(Group* g,Character* speaker,Character* partner){
    if(!sub_00a4b70(speaker))return;
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    addFact238(facts,0xb01c028e,at<U32>(speaker,0xa8));
    if(partner)addFact238(facts,0x794b37d3,at<U32>(partner,0xa8));
    sub_0016fc0(g_1565d90,0xabee10bf,&facts,&g_16207d0,nullptr);
    at<I32>(g,0x51bc)=tick();
}


// @func 0x001e8210
bool sub_01e8210(Group* g,U32 name,Character* n,U32* id,V* pos){
    validatePairs238(g);
    *id=0;
    *pos=V(_mm_setzero_ps());
    auto p=sub_01e5430(g,name);
    if(!sub_01e3770(p,n))return false;
    U32 partner=sub_01e4110(p,n);
    Target list[8];
    I32 count=sub_01ee500(g,list,8);
    for(I32 i=0;i<count;++i){
        if(list[i].id!=partner)continue;
        *id=partner;
        *pos=list[i].pos;
        return true;
    }
    return false;
}


// @func 0x001e86c0
bool sub_01e86c0(Group* g,U32 name,Character* n,U32* id,V* pos){
    validatePairs238(g);
    *id=0;
    *pos=V(_mm_setzero_ps());
    auto p=sub_01e5430(g,name);
    if(!sub_01e3770(p,n))return false;
    auto partner=sub_01e3d40(p,n);
    if(!partner||slot<bool>(partner,0x6c0)||slot<bool>(partner,0x6d0))return false;
    *id=at<U32>(partner,0xa8);
    *pos=pos238(partner);
    return true;
}


// @func 0x001eb500
bool sub_01eb500(Group*,Character** npcs,bool* used,I32 count,Unk_SearchRegion* r,
                         I32* indices,I32* size){
    V center=sphere238(r);
    float best=__FLT_MAX__,second=__FLT_MAX__;
    I32 a=-1,b=-1,last=-1,available=0;
    for(I32 i=0;i<count;++i){
        if(used[i])continue;
        float d=square238(pos238(npcs[i]).m-center.m);
        if(d<best){second=best;best=d;b=a;a=i;}
        else if(d<second){second=d;b=i;}
        last=i;
        ++available;
    }
    if(available==1){indices[0]=last;*size=1;return true;}
    if(a<0||b<0)return false;
    indices[0]=a;
    indices[1]=b;
    *size=2;
    return true;
}


// @func 0x001eb740
U32 sub_01eb740(Group* g,Character** npcs,I32 count,I32* indices,I32 size){
    Character* leader=nullptr;
    Character* member=nullptr;
    if(size==1){
        I32 i=indices[0];
        RECON_ASSERT(i>=0&&i<count,"index >= 0 && index < numNpcs",
                     SEARCH_UTIL_FILE,"RegisterSearchGroupFromNpcArray",0x8cb);
        leader=npcs[i];
    }else if(size==2){
        I32 i=indices[0],j=indices[1];
        RECON_ASSERT(i>=0&&i<count,"index0 >= 0 && index0 < numNpcs",
                     SEARCH_UTIL_FILE,"RegisterSearchGroupFromNpcArray",0x8d2);
        RECON_ASSERT(j>=0&&j<count,"index1 >= 0 && index1 < numNpcs",
                     SEARCH_UTIL_FILE,"RegisterSearchGroupFromNpcArray",0x8d3);
        auto a=npcs[i],b=npcs[j];
        bool first=at<I32>(knowledge238(a),0xaf0)<at<I32>(knowledge238(b),0xaf0);
        leader=first?a:b;
        member=first?b:a;
    }else{
        RECON_ASSERT(false,"0 && \"not supported yet!\"",SEARCH_UTIL_FILE,"RegisterSearchGroupFromNpcArray",0x8dd);
    }
    U32 name=sub_01ed780(g,leader,member);
    validatePairs238(g);
    return name;
}


// @func 0x001efa80
float sub_01efa80(Group* g,U32 name,float seconds){
    RECON_ASSERT(name,"regionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"CalculateSubGraphClearProgress",0xebb);
    RECON_ASSERT(name,"regionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"GetSearchSubGraph",0xe9e);
    auto r=sub_01e65c0(g,name);
    I32 now=tick(),size=at<I32>(r,0x74);
    if(!size)return 0;
    I32 count=0,limit=I32(seconds*300);
    for(I32 i=0;i<size;++i){
        RECON_ASSERT(i>=0&&i<at<I32>(r,0x74),"index >= 0 && index < m_numSubGraphNodes",
                     SEARCH_GRAPH_H_FILE,"GetNodeIndex",0x18e);
        auto& node=graph238(g)->GetSearchNode(at<U8>(r,0x14+i));
        if(node.m_lastVisitTime>0&&now-node.m_lastVisitTime<limit)++count;
    }
    return float(count)/size;
}


// @func 0x001f5360
bool sub_01f5360(void* data,Character* n,V* point){
    auto g=(Group*)data;
    U32 name=sub_01e5650(g,n);
    if(!name)return false;
    auto p=sub_01e54e0(g,name);
    if(!p)return false;
    if(p->state==1)*point=sphere238(sub_01e65c0(g,p->field34));
    else if(sub_009c740(n)){
        auto entity=sub_009c740(n);
        *point=sub_020b6c0(entity,sub_020cc60(entity));
    }else{
        if(!GetPlayer(0))return false;
        *point=pos238(GetPlayer(0));
    }
    return true;
}


// @func 0x001f5780
Character* sub_01f5780(Group* g){
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    float best=__FLT_MAX__;
    Character* result=nullptr;
    for(U32 i=0;i<size;++i){
        auto n=available[i];
        auto entity=sub_009c740(n);
        if(!entity||!resolve(entity,0x38))continue;
        auto target=(Character*)resolve(entity,0x38);
        V point=pos238(n);
        float d=square238(pos238(target).m-point.m);
        if(d<best){best=d;result=n;}
    }
    return result;
}


// @func 0x001f5cf0
U32 sub_01f5cf0(Group* g,Character* n,Character** out,bool* done,U32 cap){
    U32 name=sub_01e5650(g,n);
    if(!name)return 0;
    U32 count=0;
    for(U32 i=0;i<at<U32>(g,0x6a28);++i){
        auto r=regroup238(g,i);
        if(!hasPair238(r,name))continue;
        for(U32 j=0;j<at<U32>(r,0x24);++j){
            auto p=sub_01e5430(g,at<U32>(r,4+j*4));
            if(read238(p->leader)){
                out[count]=read238(p->leader);
                done[count++]=p->flags&1;
                if(count>=cap)return count;
            }
            if(read238(p->member)){
                out[count]=read238(p->member);
                done[count++]=p->flags&2;
                if(count>=cap)return count;
            }
        }
        break;
    }
    return count;
}


// @func 0x001f6290
void sub_01f6290(Group* g,Character* n){
    U32 name=sub_01e5650(g,n);
    if(!name)return;
    for(U32 i=0;i<at<U32>(g,0x6a28);++i){
        auto r=regroup238(g,i);
        if(!hasPair238(r,name))continue;
        if(!r[0x4f]&&resolve(r,0x28)==n)r[0x4f]=1;
        if(!r[0x50]&&resolve(r,0x38)==n)r[0x50]=1;
    }
}


// @func 0x001f6520
void sub_01f6520(Group* g){
    targetCount238(g)=0;
    for(U32 i=0;i<8;++i)target238(g,i)=Target{};
}


// @func 0x001fad10
void sub_01fad10(Group* g,Pair238* p){
    if(!p->field34)return;
    if(auto region=regionObject238(sub_01e65c0(g,p->field34))){
        if(read238(p->leader))notify238(p->leaderId,region);
        if(read238(p->member))notify238(p->memberId,region);
    }
    p->flags|=0x20;
}


// @func 0x001e7f50
void sub_01e7f50(void*,Unk_Npc* npc,void* target){
    auto n=(Character*)npc;
    RECON_ASSERT(sub_00a4b70(n),"pSpeaker->IsAbleToRespondInSearch()",
                 SEARCH_UTIL_FILE,"RequestSaySearchSeeDeadAlly",0x4c8);
    at<U8>(target,0x2d)=1;
    NpcAndNearestAlly selector(n,8,0,0);
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    addFact238(facts,0xb01c028e,at<U32>(n,0xa8));
    if(selector.m_numSpeakers>=2)addFact238(facts,0x794b37d3,selector.m_speakers[1]);
    addFact238(facts,0xb4747531,at<U32>(target,0));
    sub_0016fc0(g_1565d90,0x490dcc7c,&facts,&g_16207d0,nullptr);
}


// @func 0x001eb990
void sub_01eb990(Group* g,U32 name,U32 region){
    RECON_ASSERT(name,"groupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"AssignSingleGroupToSearchRegion",0x8e9);
    RECON_ASSERT(region,"regionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"AssignSingleGroupToSearchRegion",0x8ea);
    auto graph=graph238(g);
    sub_023dd90(graph,sub_01eda30(g,region));
    auto p=sub_01e55a0(g,name);
    sub_01e49c0(p,region,graph->m_graphId,frame238(tick()));
    p->field40=3;
    p->flags&=~0x60;
    for(I32 i=0;i<2;++i){
        auto n=read238(i?p->member:p->leader);
        if(!n)continue;
        auto sk=knowledge238(n);
        auto cmd=command238(2);
        cmd.field_30=region;
        cmd.field_34=graph->m_graphId;
        sub_0229fa0(sk,&cmd);
    }
}


// @func 0x001ec2b0
U32 sub_01ec2b0(Group* g,Unk_Zone* zone){
    auto& count=at<I32>(g,0x68c0);
    for(U32 i=0;i<U32(count);++i){
        auto r=checkedRegion238(g,i);
        if(equalZone238(zone238(r),*zone,1.f))return at<U32>(r,0x110);
    }
    if(count>=20)return 0;
    alignas(16) U8 info[0x120]{};
    at<I32>(info,0x78)=-1;
    zoneCtor235(zone238(info));
    at<U32>(info,0x78)=g_151a1c8;
    zoneReset235(zone238(info));
    at<U32>(info,0x80)=at<U32>(zone,0);
    at<U64>(info,0x88)=at<U64>(zone,8);
    at<U32>(info,0x98)=at<U32>(zone,0x18);
    at<U64>(info,0x90)=at<U64>(zone,0x10);
    at<BoundFrame>(info,0xa0)=at<BoundFrame>(zone,0x20);
    at<U64>(info,0x100)=at<U64>(zone,0x80);
    info[0x114]=info[0x117]=1;
    I32 index=count;
    auto r=region238(g,index);
    copyRegion238(r,info);
    ++count;
    auto graph=graph238(g);
    sub_01f4a90(graph,r,1,frame238(graph->m_graphId),index+20);
    RECON_ASSERT(at<U32>(r,0x110),"newRegionInfo.GetRegionNameId() != INVALID_STRING_ID",
                 SEARCH_UTIL_FILE,"TryFindOrCreateForceSearchRegion",0x10d6);
    return at<U32>(r,0x110);
}


// @func 0x001eeac0
bool sub_01eeac0(Group* g,Pair238* p,V* pos){
    if(sub_01e39b0(p))return false;
    Target targets[8];
    I32 count=sub_01ee500(g,targets,8);
    for(I32 i=0;i<count;++i){
        if(!sub_01e3750(p,targets[i].id))continue;
        *pos=targets[i].pos;
        return true;
    }
    return false;
}


// @func 0x001eee00
Character* sub_01eee00(Group* g,Character* n,float radius){
    if(sub_01e5d00(g,n))return nullptr;
    Character* available[8];
    U32 size=sub_01e58d0(g,available,8);
    Character* found=nullptr;
    float best=__FLT_MAX__;
    for(U32 i=0;i<size;++i){
        auto candidate=available[i];
        if(candidate==n||sub_01e5d00(g,candidate))continue;
        auto sk=knowledge238(candidate);
        if(tick()-at<I32>(sk,12)<4500)continue;
        V pos=pos238(n);
        float d=square238(pos238(candidate).m-pos.m);
        if(d<best&&(radius<0||d<radius*radius)){best=d;found=candidate;}
    }
    return found;
}


// @func 0x001efc80
I32 sub_01efc80(Group* g,U32 name,bool includeMissing,U32* names,I32 cap){
    I32 count=0;
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e5370(g,i);
        if((p->state&~1)==2||p->name==name)continue;
        V pos(_mm_setzero_ps());
        if(sub_01e39b0(p)>0){
            if(!(p->flags&16)||sub_01ed3c0(g,p))continue;
        }else if(!includeMissing||!sub_01eeac0(g,p,&pos))continue;
        names[count++]=p->name;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001f0fb0
I32 sub_01f0fb0(Group* g,U32 id,Pair238* first,U32* names,I32 cap){
    names[0]=first->name;
    I32 count=1;
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e5370(g,i);
        if(p->state==3||p->name==names[0]||sub_01e39b0(p)<=0)continue;
        if(sub_01ed3c0(g,p)){
            auto region=sub_01e65c0(g,p->field34);
            V pos(_mm_setzero_ps());
            if(!sub_01f1270(g,id,&pos)||!sub_0239750(zone238(region),&pos,1.f))continue;
        }
        names[count++]=p->name;
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001f30e0
bool sub_01f30e0(Group* g,bool flag){
    sub_01edad0(g);
    sub_01f34c0(g);
    sub_01f3690(g);
    if(!sub_01e9970(g,flag))return false;
    if(at<I32>(g,0x6cbc)!=2)sub_01dcb70(g,2);
    return true;
}


// @func 0x001f82b0
void sub_01f82b0(Group* g,Character* speaker,Pair238* p,U32 id){
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    addFact238(facts,0xb01c028e,at<U32>(speaker,0xa8));
    addFact238(facts,0xb4747531,id);
    sub_0016fc0(g_1565d90,0x966433d8,&facts,&g_16207d0,nullptr);
    if(auto t=(Target*)sub_01f6860(g,id))t->flags=1;
    sub_01e4f90(p,speaker,id,frame238(tick()));
    auto sk=knowledge238(speaker);
    auto cmd=command238(5);
    sub_0229fa0(sk,&cmd);
}


// @func 0x001e7d20
void sub_01e7d20(Group* g,Pair238* p,U32 id,Character* speaker){
    sub_01f82b0(g,speaker,p,id);
}


// @func 0x001fcd80
void sub_01fcd80(){
    if(!g_15761d0[0x179])return;
    auto graph=(Unk_SearchGraph*)g_157e0c8;
    if(!graph){g_157e0c8=nullptr;return;}
    if(graph->GetNumSearchNodes()>0){
        V a(_mm_setr_ps(1,.5f,0,.33f)),b(_mm_setr_ps(0,1,0,.33f)),c(_mm_setr_ps(1,1,0,.33f));
        sub_023efc0(graph,&a,&b,&c,g_15761d0[0x176],g_15761d0[0x177]);
    }
    if(!g_15761d0[0x18a])return;
    I32 index=at<I32>(g_15761d0,0x18c);
    if(index<0||index>=graph->GetNumSearchNodes())return;
    alignas(16) U8 paths[64][24]{};
    for(auto& path:paths)at<U32>(path,16)=g_151a1c8;
    I32 size=0;
    sub_0226cb0(graph,4,(Unk_SearchRegion*)((U8*)graph+0x30),at<I32>(graph,0x16b0),
                at<I32>(g_15761d0,0x190),at<I32>(g_15761d0,0x18c),64,paths,&size);
    // The per-path debug drawing routine is an empty callback in this build.
    I32 selected=at<I32>(g_15761d0,0x194);
    if(selected<0){for(I32 i=0;i<size;++i)sub_02277e0();}
    else if(selected<size)sub_02277e0();
}


// @func 0x001fcff0
void sub_01fcff0(Score12* data,I32 size,Compare compare,I32* stack,I32 capacity){
    quick238(data,size,compare,stack,capacity);
}


// @func 0x001fd510
void sub_01fd510(ZoneScore* data,I32 size,Compare compare,I32* stack,I32 capacity){
    quick238(data,size,compare,stack,capacity);
}


// @func 0x001fdbe0
void sub_01fdbe0(RegionScore* data,I32 size,Compare compare,I32* stack,I32 capacity){
    quick238(data,size,compare,stack,capacity);
}


// @func 0x001ff350
void sub_01ff350(PointScore* data,I32 size,Compare compare,I32* stack,I32 capacity){
    quick238(data,size,compare,stack,capacity);
}


// @func 0x001e67e0
I32 sub_01e67e0(Group*,Character** out,I32 cap,Character** npcs,U32 count){
    NpcScore scores[8];
    I32 size=0;
    for(U32 i=0;i<count;++i){
        auto n=npcs[i];
        auto entity=sub_009c740(n);
        V origin,point;
        if(entity){
            origin=pos238(n);
            point=sub_020b6c0(entity,sub_020cc60(entity));
        }else if(GetPlayer(0)){
            origin=pos238(n);
            point=pos238(GetPlayer(0));
        }else continue;
        scores[size].n=n;
        scores[size++].score=square238(point.m-origin.m);
    }
    RECON_ASSERT(U32(size)<=8,"numNpcDists >= 0 && numNpcDists <= AiNpcGroup::kNpcCapacity",
                 SEARCH_UTIL_FILE,"FindClosestNpcToTargetEntityLikelyPosition",0x114a);
    if(size>=2){
        I32 stack[32];
        quick238(scores,size,sub_01e9940,stack,sizeof(NpcScore)*size);
    }
    I32 selected=0;
    for(I32 i=0;i<size;++i){
        out[selected++]=scores[i].n;
        if(selected>=cap)break;
    }
    return selected;
}


// @func 0x001e6f30
void sub_01e6f30(Group* g,Character** speakers,I32 count,void* context){
    RECON_ASSERT(speakers,"arrSpeakers != NULL",SEARCH_UTIL_FILE,"RequestSaySearchStart",0x425);
    if(count<=0){
        if(context)fireVox238(context,0xfc9adae6,false);
        return;
    }
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    for(I32 i=0;i<count;++i){
        RECON_ASSERT(speakers[i],"arrSpeakers[iSpeaker] != NULL",SEARCH_UTIL_FILE,"RequestSaySearchStart",0x436);
        addFact238(facts,g_1565d50[i],at<U32>(speakers[i],0xa8));
        V pos=pos238(speakers[i]);
        U32 keys[]={g_1565d60[i],g_1565d70[i],g_1565d80[i]};
        for(I32 j=0;j<3;++j){
            Unk_BoxedValue value{};
            value.m_type=6;
            at<float>(&value,0)=pos.m[j];
            FactEntry entry(keys[j],value);
            sub_0007480(&facts,&entry);
        }
    }
    at<I32>(g,0x51b8)=tick();
    sub_0016fc0(g_1565d90,0xfc9adae6,&facts,&g_16207d0,context);
}


// @func 0x001e6670
bool sub_01e6670(Group* g){
    Character* available[8];
    I32 size=sub_01e58d0(g,available,8);
    if(size<=0)return false;
    Character* speakers[4]{};
    I32 count=sub_01e67e0(g,speakers,4,available,size);
    for(I32 i=0;i<count;++i){
        auto n=speakers[i];
        if(slot<bool>((void*)sub_07e3dd0(n),0xd8)){
            if(tick()-at<I32>(g,0x6ccc)<600)return false;
            break;
        }
        if((at<U16>(knowledge238(n),4)&0x6000)!=0x6000)return false;
    }
    if(at<U16>(g,0x6ce8)&0x800){
        if(count>=2){auto temp=speakers[0];speakers[0]=speakers[1];speakers[1]=temp;}
        at<I32>(g,0x6cdc)=0;
        auto context=allocVox238();
        at<decltype(&sub_01e3220)>(context,8)=sub_01e3220;
        at<Group*>(context,0x30)=g;
        sub_01e6f30(g,speakers,count,context);
    }
    return true;
}


// @func 0x001ebd50
U32 sub_01ebd50(Group*,Unk_SearchRegion* regions,I32 count,Unk_SearchRegion* previous,bool prioritize){
    RECON_ASSERT(count<=20,"numRegions <= kMaxNumSearchRegions",SEARCH_UTIL_FILE,"FindNextSearchRegion",0x7f5);
    if(count<=0)return 0;
    ZoneScore scores[20]{};
    for(I32 i=0;i<count;++i){
        auto r=(U8*)regions+0x120*i;
        auto& item=scores[i];
        item.zone=zone238(r);
        item.name=at<U32>(r,0x110);
        item.sphere=sphere238(r);
        float weight=at<float>(r,0);
        item.score+=weight*10000;
        if(item.name==at<U32>(previous,0x110))item.score+=(weight+1)*20000;
        if(sub_01e5330(r))item.score+=100;
        if(auto player=GetPlayer(0)){
            V pos=pos238(player);
            Vec d=pos.m-item.sphere.m;
            item.score+=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
            if(!sub_0239750(item.zone,&pos,1.f))
                item.score+=prioritize?(1+at<float>(r,0))*100000:1000;
        }
    }
    if(count>=2){
        I32 stack[240];
        sub_01fd510(scores,count,sub_01ed750,stack,count*sizeof(ZoneScore));
    }
    return scores[0].name;
}


// @func 0x001ea840
void sub_01ea840(Group* g,Character** npcs,Unk_Zone** zones,U32 count,
                         bool* used,U32* names,I32* numNames){
    const char* fn="AssignForceInSearchZoneGroups";
    RECON_ASSERT(npcs,"pGroupingNpcs != NULL",SEARCH_UTIL_FILE,fn,0x685);
    RECON_ASSERT(zones,"pNpcZones != NULL",SEARCH_UTIL_FILE,fn,0x686);
    Character* filtered[8];
    Unk_Zone* filteredZones[8];
    I32 indices[8];
    I32 size=sub_01e5bc0(g,filtered,(void**)filteredZones,indices,8,npcs,(void**)zones,count);
    while(size>0){
        I32 available=0;
        for(I32 i=0;i<size;++i){
            I32 index=indices[i];
            RECON_ASSERT(U32(index)<8,"index >= 0 && index < AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x699);
            available+=!used[index];
        }
        if(!available)return;
        I32 selected[2]={-1,-1};
        I32 n=1;
        for(I32 i=0;i<size&&n==1;++i){
            RECON_ASSERT(U32(indices[i])<8,"indexII >= 0 && indexII < AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x6aa);
            if(used[indices[i]])continue;
            if(selected[0]==-1)selected[0]=i;
            for(I32 j=i+1;j<size;++j){
                RECON_ASSERT(U32(indices[j])<8,"indexJJ >= 0 && indexJJ < AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x6b5);
                if(!used[indices[j]]&&equalZone238(filteredZones[i],*filteredZones[j],1.f)){
                    selected[0]=i;selected[1]=j;n=2;
                    break;
                }
            }
        }
        I32 first=selected[0];
        if(first==-1)return;
        RECON_ASSERT(U32(first)<8,"firstNpcIndex >= 0 && firstNpcIndex < AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x6d5);
        RECON_ASSERT(filtered[first],"firstNpc != NULL",SEARCH_UTIL_FILE,fn,0x6d7);
        RECON_ASSERT(filteredZones[first],"firstZone != NULL",SEARCH_UTIL_FILE,fn,0x6d9);
        U32 region=sub_01ec2b0(g,filteredZones[first]);
        if(!region)return;
        auto r=sub_01f5320(g,region);
        if(!r)return;
        U32 name=sub_01eb740(g,filtered,size,selected,n);
        RECON_ASSERT(name,"newGroupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x6e9);
        names[(*numNames)++]=name;
        for(I32 j=0;j<n;++j){
            I32 index=indices[selected[j]];
            RECON_ASSERT(U32(index)<8,"index >= 0 && index < AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x6f0);
            used[index]=true;
        }
        sub_01eb990(g,name,region);
        at<float>(r,0)+=1.f;
    }
}


// @func 0x001fb060
void sub_01fb060(Group* g){
    auto& count=at<I32>(g,0x6a28);
    if(count<=0)return;
    const char* fn="UpdateRegroupProgress";
    RECON_ASSERT(count<=4,"m_numRegroupingInfos <= kMaxNumRegroupingInfos",SEARCH_UTIL_FILE,fn,0x1653);
    for(I32 i=0;i<count;++i){
        auto r=regroup238(g,i);
        bool active=false;
        for(U32 j=0;j<at<U32>(r,0x24);++j){
            U32 name=at<U32>(r,4+j*4);
            RECON_ASSERT(name,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x165c);
            auto p=sub_01e54e0(g,name);
            if(p&&sub_01e39b0(p)>0&&p->state!=3){active=true;break;}
        }
        if(!active){removeRegroup238(g,i);break;}
    }
    if(count<=0)return;
    I32 now=tick();
    if(g_15761d0[0x1af]){
        for(I32 i=0;i<count;++i){
            auto r=regroup238(g,i);
            if(!sub_01e5790(g,r)&&now-at<I32>(r,0)>9000)r[0x4e]=1;
        }
    }
    for(I32 i=0;i<count;++i){
        bool clean=false;
        sub_01f9270(g,regroup238(g,i),&clean);
        if(clean){
            RECON_ASSERT(i<count,"cleanIndex < m_numRegroupingInfos",SEARCH_UTIL_FILE,fn,0x1699);
            removeRegroup238(g,i);
            break;
        }
    }
}


// @func 0x001fc170
void sub_01fc170(Group* g){
    validatePairs238(g);
    for(I32 i=0;i<pairCount(g);++i){
        auto p=pairs(g)+i;
        if(sub_01e39b0(p)<=0||p->state!=1||!p->field34)continue;
        auto r=sub_01e65c0(g,p->field34);
        if(at<U8>(r,0x118))continue;
        for(I32 k=0;k<2;++k){
            auto n=read238(k?p->member:p->leader);
            if(!n)continue;
            bool drop=at<float>(sub_00b8630(n),0x80)>=__FLT_MAX__&&(at<U8>(r,0x117)||at<U8>(r,0x118));
            if(!drop){
                auto region=at<Unk_RegionHandle>(sub_00b8630(n),0).sub_0808340();
                drop=region&&at<U32>(region,8)!=at<U32>(r,0x110);
            }
            if(drop){
                if(k)sub_01e49a0(p);
                else sub_01e4980(p);
            }
        }
    }
}

struct DefaultRegion238 {
    alignas(16) U8 info[0x120];
    explicit DefaultRegion238(U32 name):info{}{
        at<I32>(info,0x78)=-1;
        zoneCtor235(zone238(info));
        at<I32>(info,0x74)=0;
        at<U32>(info,0x78)=g_151a1c8;
        zoneReset235(zone238(info));
        at<U32>(info,0x110)=name;
    }
};


// @func 0x001fc570
void sub_01fc570(Group* g){
    Character* npcs[8];
    I32 count=sub_01e5c70(g,npcs,8);
    if(count<=0)return;
    Unk_Zone* zones[8]{};
    for(I32 i=0;i<count;++i)
        if(!(at<float>(sub_00b8630(npcs[i]),0x80)>=__FLT_MAX__))zones[i]=sub_00b8630(npcs[i]);
    const char* fn="InternalUpdateCheckNewSpawnedNpcs";
    RECON_ASSERT(count<=8,"numGroupingNpcs <= AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x17fd);
    U32 names[8];
    I32 registered=0;
    bool used[8]{};
    sub_01ea840(g,npcs,zones,count,used,names,&registered);
    for(;;){
        I32 remaining=0;
        for(I32 i=0;i<count;++i)remaining+=!used[i];
        if(!remaining)break;
        I32 selected[2],size;
        if(!sub_01ed440(g,npcs,used,count,selected,&size))break;
        static DefaultRegion238 previous(0x2e120085);
        U32 region=sub_01ebd50(g,region238(g,0),at<I32>(g,0x68c0),(Unk_SearchRegion*)previous.info,false);
        if(!region)break;
        auto r=sub_01e65c0(g,region);
        if(size>=2&&sub_01e5330(r))size=1;
        U32 name=sub_01eb740(g,npcs,count,selected,size);
        if(!name)break;
        names[registered++]=name;
        for(I32 j=0;j<size;++j){
            RECON_ASSERT(U32(selected[j])<8,"nextPairIndex[ii] >= 0 && nextPairIndex[ii] < AiNpcGroup::kNpcCapacity",
                         SEARCH_UTIL_FILE,fn,0x1833);
            used[selected[j]]=true;
        }
        sub_01eb990(g,name,region);
        at<float>(r,0)+=size>1?1.5f:1.f;
    }
    if(count>=2&&registered>0)sub_01e88f0(g,names,registered);
}


// @func 0x001e75b0
void sub_01e75b0(Group* g,Character* n){
    RECON_ASSERT(sub_00a4b70(n),"pNpc->IsAbleToRespondInSearch()",SEARCH_UTIL_FILE,"RequestSaySearchUpdate",0x469);
    U32 id,name;
    V pos;
    if(sub_01e7b30(g,n,&id,&pos,&name)){
        sub_01f82b0(g,n,sub_01e55a0(g,name),id);
        return;
    }
    auto sk=knowledge238(n);
    if(sk&&!(at<U8>(sk,6)&2))return;
    auto settings=sub_01e3240();
    if(!settings)return;
    float elapsed=float(tick()-at<I32>(g,0x51a4))/300;
    if(elapsed<at<float>(settings,0))return;
    auto previous=resolve(g,0x51a8);
    if(elapsed<60&&previous==n&&sub_01e7d30(g)>1)return;
    FactEntry entries[16];
    FactDictionary facts{entries,16,0};
    addFact238(facts,0xb01c028e,at<U32>(n,0xa8));
    if(U32 partner=sub_01e7da0(g,n))addFact238(facts,0x794b37d3,partner);
    sub_0016fc0(g_1565d90,0x58716a49,&facts,&g_16207d0,nullptr);
    at<I32>(g,0x51a4)=tick();
    assign238(at<Unk_ProcessHandle>(g,0x51a8),n);
}


// @func 0x001eae10
U32 sub_01eae10(Group* g){
    if(at<I32>(g,0x68c0)<=0)return 0;
    V point=sub_01ed710(g)?at<V>(g,0x5190):pos238(GetPlayer(0));
    if(square238(-point.m)<.01f)return 0;
    ZoneScore scores[20]{};
    float scale=UnkV_RecipNR(_mm_set1_ps(100.f))[0];
    U32 count=at<U32>(g,0x68c0);
    for(U32 i=0;i<count;++i){
        auto r=checkedRegion238(g,i);
        auto& item=scores[i];
        item.zone=zone238(r);
        item.name=at<U32>(r,0x110);
        item.sphere=sphere238(r);
        if(!sub_0239750(item.zone,&point,0))item.score+=10000;
        item.score+=square238(point.m-item.sphere.m)*scale;
        count=at<U32>(g,0x68c0);
    }
    if(count>=2){
        I32 stack[240];
        sub_01fd510(scores,count,sub_01ed750,stack,count*sizeof(ZoneScore));
    }
    return scores[0].name;
}


// @func 0x001e9970
bool sub_01e9970(Group* g,bool announce){
    if(at<I32>(g,0x68c0)<=0)return false;
    Character* available[8];
    I32 total=sub_01e58d0(g,available,8);
    if(total<=0)return false;
    Character* npcs[8];
    Unk_Zone* zones[8]{};
    I32 count=0;
    for(I32 i=0;i<total;++i){
        auto n=available[i];
        if(sub_01e5d00(g,n))continue;
        npcs[count]=n;
        if(!(at<float>(sub_00b8630(n),0x80)>=__FLT_MAX__))zones[count]=sub_00b8630(n);
        ++count;
    }
    const char* fn="AssignSearchGroupsForSearchRegions";
    RECON_ASSERT(count<=8,"numGroupingNpcs <= AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,fn,0x606);
    bool used[8]{};
    U32 names[16];
    I32 numNames=0;
    sub_01ea840(g,npcs,zones,count,used,names,&numNames);
    U32 region=sub_01eae10(g);
    if(!region)return false;
    auto r=sub_01e65c0(g,region);
    V center=sphere238(r);
    bool single=(count<=2&&at<I32>(g,0x6a2c)>0)||sub_01e5330(r);
    I32 selected[2],size=0;
    bool assigned=single?sub_01eb410(g,&center,npcs,used,count,selected,&size)
                        :sub_01eb500(g,npcs,used,count,r,selected,&size);
    if(assigned){
        U32 name=sub_01eb740(g,npcs,count,selected,size);
        RECON_ASSERT(name,"newGroupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x631);
        names[numNames++]=name;
        for(I32 j=0;j<size;++j){
            RECON_ASSERT(U32(selected[j])<8,"newPairIndex[ii] >= 0 && newPairIndex[ii] < AiNpcGroup::kNpcCapacity",
                         SEARCH_UTIL_FILE,fn,0x636);
            used[selected[j]]=true;
        }
        sub_01eb990(g,name,region);
        at<float>(r,0)+=1;
    }else size=0;
    bool preferSingle=size!=1;
    for(;;){
        I32 remaining=0;
        for(I32 i=0;i<count;++i)remaining+=!used[i];
        if(!remaining)break;
        static DefaultRegion238 previous(0x2e120085);
        region=sub_01ebd50(g,region238(g,0),at<I32>(g,0x68c0),(Unk_SearchRegion*)previous.info,false);
        if(!region)break;
        r=sub_01e65c0(g,region);
        center=sphere238(r);
        if(preferSingle||sub_01e5330(r)){
            if(!sub_01eb410(g,&center,npcs,used,count,selected,&size))break;
        }else if(!sub_01eb500(g,npcs,used,count,r,selected,&size))break;
        U32 name=sub_01eb740(g,npcs,count,selected,size);
        RECON_ASSERT(name,"nextGroupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x667);
        names[numNames++]=name;
        for(I32 j=0;j<size;++j){
            RECON_ASSERT(U32(selected[j])<8,"nextPairIndex[ii] >= 0 && nextPairIndex[ii] < AiNpcGroup::kNpcCapacity",
                         SEARCH_UTIL_FILE,fn,0x66c);
            used[selected[j]]=true;
        }
        sub_01eb990(g,name,region);
        at<float>(r,0)+=size>1?1.5f:1.f;
        preferSingle=false;
    }
    RECON_ASSERT(numNames<=16,"numNewGroupsAssigned <= kMaxNumSearchGroups",SEARCH_UTIL_FILE,fn,0x677);
    if(numNames>0&&announce)sub_01e88f0(g,names,numNames);
    return true;
}


// @func 0x001f06b0
bool sub_01f06b0(Group* g,Unk_SearchGraph* graph,Unk_SearchRegion* r1,
                         Unk_SearchRegion* r2,Character** npcs,U32 count,V* out){
    if(!(at<U8>(g,0x6ce8)&0x20))return false;
    U32 id=at<U32>(g,0x5234);
    if(id==g_151a1c8||id!=graph->m_graphId)return false;
    U32 keys=at<U32>(g,0x5230);
    auto a=(U8*)r1+0x14,b=(U8*)r2+0x14;
    const char* fn="FindBestRegroupPositionFromSharedKeyNodesForRegions";
    float best=__FLT_MAX__;
    I32 selected=-1;
    for(I32 pass=0;pass<2&&selected<0;++pass){
        for(U32 i=0;i<keys;++i){
            I32 index=key238(g,i);
            auto& node=graph->GetSearchNode(index);
            if(!pass){
                if(sub_023ea70(a,index)==-1||sub_023ea70(b,index)==-1)continue;
            }else{
                I32 linked[64];
                U32 size=sub_023de80(graph,index,linked,64,5.f);
                bool inA=false,inB=false;
                for(U32 j=0;j<size;++j){
                    I32 k=linked[j];
                    RECON_ASSERT(k>=0&&k<graph->GetNumSearchNodes(),
                        "linkedIndex >= 0 && linkedIndex < searchGraph.GetNumSearchNodes()",SEARCH_UTIL_FILE,fn,0xcdb);
                    inA=inA||sub_023ea70(a,k)!=-1;
                    inB=inB||sub_023ea70(b,k)!=-1;
                    if(inA&&inB)break;
                }
                if(!(inA&&inB))continue;
            }
            V point=sub_02399e0(&node);
            float cost=0;
            for(U32 j=0;j<count;++j)cost+=distance238(point.m-pos238(npcs[j]).m);
            if(cost<best){best=cost;selected=i;}
        }
    }
    if(selected<0)return false;
    RECON_ASSERT(selected<I32(keys),"bestIndex < numKeyNodes",SEARCH_UTIL_FILE,fn,0xd01);
    *out=sub_02399e0(&graph238(g)->GetSearchNode(key238(g,selected)));
    return true;
}


// @func 0x001effa0
bool sub_01effa0(Group* g,U32 name,bool requireDone,U32* other,V* point){
    auto first=sub_01e5430(g,name);
    if(!sub_01ed3c0(g,first))return false;
    auto a=sub_01e65c0(g,first->field34);
    auto graph=graph238(g);
    if(graph->m_graphId==g_151a1c8||graph->m_graphId!=at<U32>(a,0x78))return false;
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto second=sub_01e5370(g,i);
        if(!sub_01ed3c0(g,second)||(second->state&~1)==2||second->name==name||sub_01e3b60(second)<=0)continue;
        if(requireDone&&(!(second->flags&16)||second->frame48<0))continue;
        auto b=sub_01e65c0(g,second->field34);
        if(graph->m_graphId==g_151a1c8||graph->m_graphId!=at<U32>(b,0x78))continue;
        Character* npcs[4];
        I32 count=0;
        for(I32 j=0;j<2;++j){
            auto p=j?second:first;
            Character* candidates[]={read238(p->leader),read238(p->member)};
            for(auto n:candidates)
                if(n&&sub_00a4b70(n)&&slot<bool>(n,0x218))npcs[count++]=n;
        }
        V pos(_mm_setzero_ps());
        if(count>1&&sub_01f06b0(g,graph,a,b,npcs,count,&pos)){
            *other=second->name;
            *point=pos;
            return true;
        }
    }
    return false;
}


// @func 0x001ef1a0
I32 sub_01ef1a0(Group* g,Pair238* p){
    if(p->state!=1)return 2;
    if(U32(p->field38)==g_151a1c8||graph238(g)->m_graphId!=U32(p->field38))return 1;
    U32 name=p->field34;
    RECON_ASSERT(name,"searchRegionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"CheckSearchGroupMissionProgress",0xb1d);
    bool forced=sub_01ed3c0(g,p);
    auto r=sub_01e65c0(g,name);
    Unk_AiEntity* target=nullptr;
    if(read238(p->leader))target=sub_009c740(read238(p->leader));
    if(!target&&read238(p->member))target=sub_009c740(read238(p->member));
    bool inside=false;
    if(target&&resolve(target,0x38)){
        auto n=(Character*)resolve(target,0x38);
        V point=pos238(n);
        inside=sub_0239750(zone238(r),&point,0);
    }
    float elapsed=float(tick()-p->frame3c)/300;
    Target targets[8];
    I32 count=sub_01ee500(g,targets,8);
    bool missing=false;
    for(I32 i=0;i<count;++i)if(sub_01e3750(p,targets[i].id)){missing=true;break;}
    if(!(elapsed>20))return 6;
    auto settings=sub_01e3240();
    RECON_ASSERT(settings,"pDef",SEARCH_UTIL_FILE,"CheckSearchGroupMissionProgress",0xb52);
    I32 offset=missing?4:inside?12:forced?20:4;
    float threshold=at<float>(settings,offset);
    float duration=at<float>(settings,offset+4);
    float progress=sub_01efa80(g,name,180);
    if(progress>threshold)return 4;
    if(elapsed>duration&&progress>at<float>(settings,0x1c))return 5;
    return 6;
}


// @func 0x001f7ba0
bool sub_01f7ba0(Group* g,U32 id,U32* names,I32 size){
    if(size<=0||deadCount238(g)>=4)return false;
    for(U32 i=0;i<deadCount238(g);++i)if(dead238(g,i).id==id)return false;
    V pos;
    if(auto t=(Target*)sub_01f6860(g,id)){
        t->flags=2;
        pos=t->pos;
    }else if(!sub_01f1270(g,id,&pos))return false;
    for(I32 i=0;i<size;++i){
        auto p=sub_01e55a0(g,names[i]);
        sub_01e49f0(p);
        sub_01e5060(p);
        p->state=3;
        for(I32 j=0;j<2;++j){
            auto& handle=j?p->member:p->leader;
            if(!read238(handle))continue;
            auto sk=knowledge238(read238(handle,false));
            auto cmd=command238(4);
            cmd.field_50=id;
            cmd.field_60=pos;
            sub_0229fa0(sk,&cmd);
        }
    }
    auto& record=dead238(g,deadCount238(g)++);
    record.frame=none;
    assign238(record.actor,nullptr);
    record.assigned=record.animDone=false;
    record.count=record.id=0;
    record.frame=tick();
    record.id=id;
    RECON_ASSERT(U32(size)<8,"numGroups >= 0 && numGroups < kMaxNumGroups",SEARCH_COORD_HEADER,"SetGroups",0x2e4);
    for(I32 i=0;i<size;++i){
        RECON_ASSERT(names[i],"arrGroupNames[iGroup] != INVALID_STRING_ID",SEARCH_COORD_HEADER,"SetGroups",0x2e7);
        record.groups[i]=names[i];
    }
    record.count=size;
    sub_01ed5e0(g,&record);
    RECON_ASSERT(at<I32>(g,0x6a28)<=4,"m_numRegroupingInfos <= kMaxNumRegroupingInfos",
                 SEARCH_UTIL_FILE,"AssignSearchGroupsToCheckDeadBody",0x1483);
    return true;
}


// @func 0x001f73f0
void sub_01f73f0(Group* g){
    if(!(at<U8>(g,0x6ce8)&1))return;
    Target list[8];
    U32 size=sub_01f67f0(g,list,8);
    if(!size)return;
    Character* available[8];
    U32 count=sub_01e58d0(g,available,8);
    for(U32 i=0;i<count;++i){
        auto n=available[i];
        auto sk=knowledge238(n);
        if(!slot<bool>(n,0x6d0))continue;
        for(U32 j=0;j<size;++j){
            auto& t=list[j];
            if((t.extra&0xff)||t.flags==3)continue;
            float d=square238(pos238(n).m-t.pos.m);
            float radius=(at<U16>(sk,4)&0x100)?15.f:10.f;
            if(d>radius*radius)continue;
            bool visible=sub_022ad00(&at<Unk_SkVisibility>(sk,0x1a0),t.id);
            if(!(d<2.25f||visible))continue;
            auto target=(Target*)sub_01f6860(g,t.id);
            if(!target)return;
            U32 name=sub_01e5650(g,n);
            if(!name)return;
            auto p=sub_01e55a0(g,name);
            if(p->state==3)return;
            if(sub_01ed3c0(g,p)&&!sub_01ee9c0(g,at<U32>(n,0xa8),t.id))return;
            at<U8>(target,0x2c)=1;
            target->flags=2;
            if(auto facts=GetDictionary(g_1643645,0x80d1477e)){
                sub_077c530(g_1643645,0x491b8c2c,facts,1);
                Unk_BoxedValue flag{},time{};
                flag.m_type=1;
                flag.m_value=1;
                FactEntry seen(0xecfbdd02,flag);
                sub_0007480(facts,&seen);
                time.m_type=6;
                at<float>(&time,0)=float(tick())/300;
                FactEntry stamp(0xc392bb89,time);
                sub_0007480(facts,&stamp);
            }
            U32 names[16];
            I32 selected=sub_01f0fb0(g,t.id,p,names,16);
            sub_01f7ba0(g,t.id,names,selected);
            return;
        }
    }
}


// @func 0x001ec5d0
void sub_01ec5d0(Group* g,void* record,bool preferPlayer){
    const char* fn="AssignUtilInfoToSearchRegions";
    Character* npcs[8];
    Unk_Zone* zones[8]{};
    U32 oldRegions[8]{};
    I32 count=0;
    for(U32 i=0;i<at<U32>(record,0x24);++i){
        U32 name=at<U32>(record,4+4*i);
        RECON_ASSERT(name,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x70d);
        auto p=sub_01e55a0(g,name);
        if(sub_01e39b0(p)<=0)continue;
        for(I32 j=0;j<2;++j){
            auto& handle=j?p->member:p->leader;
            if(!alive238(handle))continue;
            auto n=read238(handle);
            npcs[count]=n;
            if(p->state==1&&U32(p->field38)!=g_151a1c8&&U32(p->field38)==graph238(g)->m_graphId)
                oldRegions[count]=p->field34;
            if(!(at<float>(sub_00b8630(n),0x80)>=__FLT_MAX__))zones[count]=sub_00b8630(n);
            else if(sub_01ed3c0(g,p))zones[count]=zone238(sub_01e65c0(g,p->field34));
            ++count;
        }
    }
    for(U32 i=0;i<at<U32>(record,0x24);++i){
        U32 name=at<U32>(record,4+i*4);
        RECON_ASSERT(name,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x743);
        auto p=sub_01e55a0(g,name);
        sub_01e4980(p);
        sub_01e49a0(p);
    }
    bool used[8]{};
    U32 names[16];
    I32 registered=0;
    sub_01ea840(g,npcs,zones,count,used,names,&registered);
    bool first=true;
    for(;;){
        I32 selected[2],size;
        if(!sub_01ed440(g,npcs,used,count,selected,&size))break;
        U32 old=oldRegions[selected[0]];
        Unk_SearchRegion* previous;
        if(old)previous=sub_01e65c0(g,old);
        else{
            static DefaultRegion238 fallback(0x2e120085);
            previous=(Unk_SearchRegion*)fallback.info;
        }
        U32 region=sub_01ebd50(g,region238(g,0),at<I32>(g,0x68c0),previous,first&&preferPlayer);
        if(!region)break;
        auto r=sub_01e65c0(g,region);
        if(first||(size>=2&&sub_01e5330(r)))size=1;
        U32 name=sub_01eb740(g,npcs,count,selected,size);
        if(!name)break;
        names[registered++]=name;
        for(I32 j=0;j<size;++j){
            RECON_ASSERT(U32(selected[j])<8,"nextPairIndex[ii] >= 0 && nextPairIndex[ii] < AiNpcGroup::kNpcCapacity",
                         SEARCH_UTIL_FILE,fn,0x785);
            used[selected[j]]=true;
        }
        sub_01eb990(g,name,region);
        at<float>(r,0)+=size>1?1.5f:1.f;
        first=false;
    }
    if(registered>0)sub_01e88f0(g,names,registered);
}

static bool inRecords238(Group* g,Pair238* p,bool dead){
    for(U32 i=0;i<(dead?deadCount238(g):at<U32>(g,0x6a28));++i){
        RECON_ASSERT(p->name,"searchGroupNameId != INVALID_STRING_ID",SEARCH_COORD_HEADER,"HasSearchGroup",0x2d2);
        if(hasPair238(dead?(void*)&dead238(g,i):(void*)regroup238(g,i),p->name))return true;
    }
    return false;
}


// @func 0x001edb80
void sub_01edb80(Group* g){
    validatePairs238(g);
    for(I32 i=0;i<pairCount(g);){
        auto p=sub_01e53d0(g,i);
        if(inRecords238(g,p,false)||inRecords238(g,p,true))p->field30=none;
        else if(p->field30>0&&tick()-p->field30>3000){
            sub_01ee5b0(g,i);
            i=0;
            continue;
        }
        ++i;
    }
    for(I32 i=0;i<pairCount(g);++i){
        auto p=pairs(g)+i;
        if(p->field30>0)continue;
        if(read238(p->leader)||read238(p->member)){
            if(read238(p->leader)&&sub_00c2d00(read238(p->leader)))sub_01e4980(p);
            if(read238(p->member)&&sub_00c2d00(read238(p->member)))sub_01e49a0(p);
            continue;
        }
        if(inRecords238(g,p,false)||sub_01e4fc0(p))continue;
        bool referenced=false;
        for(I32 j=0;j<pairCount(g);++j){
            auto other=pairs(g)+j;
            if(i!=j&&sub_01e3b60(other)>0&&sub_01e3750(p,other->targetId)){
                referenced=true;
                break;
            }
        }
        if(!referenced&&!inRecords238(g,p,true))p->field30=tick();
    }
    validatePairs238(g);
}

static void removeDead238(Group* g,U32 index){
    for(U32 j=index;j+1<deadCount238(g);++j)dead238(g,j)=dead238(g,j+1);
    --deadCount238(g);
}


// @func 0x001f8760
void sub_01f8760(Group* g){
    if(I32(deadCount238(g))<=0)return;
    const char* fn="UpdateCheckDeadBodyProgress";
    RECON_ASSERT(deadCount238(g)<=4,"m_numCheckDeadBodyInfos <= kMaxNumCheckDeadBodyInfos",SEARCH_UTIL_FILE,fn,0x14e0);
    for(U32 i=0;i<deadCount238(g);){
        auto& r=dead238(g,i);
        bool active=false;
        for(U32 j=0;j<r.count;++j){
            U32 name=r.groups[j];
            RECON_ASSERT(name,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x14f2);
            auto p=sub_01e54e0(g,name);
            if(p&&sub_01e3b60(p)>0){active=true;break;}
        }
        if(active)++i;
        else{removeDead238(g,i);i=0;}
    }
    if(!deadCount238(g))return;
    I32 now=tick();
    for(U32 i=0;i<deadCount238(g);++i){
        auto& r=dead238(g,i);
        auto t=(Target*)sub_01f6860(g,r.id);
        if(sub_01e6610(g,0x490dcc7c)||sub_01e6610(g,0x966433d8))continue;
        bool pending=t&&t->flags!=3;
        bool finished=r.assigned&&(!resolve(&r.actor,0)||r.animDone);
        Character* speaker=nullptr;
        U32 complete=0;
        I32 active=0,done=0,far=0;
        for(U32 j=0;j<r.count;++j){
            auto p=sub_01e5430(g,r.groups[j]);
            if(sub_01e51e0(p)){
                if(!speaker)speaker=sub_01e45f0(p);
                ++complete;
            }
            active+=sub_01e3b60(p);
            for(I32 k=0;k<2;++k){
                auto n=read238(k?p->member:p->leader);
                if(!n||!sub_00a4b70(n))continue;
                done+=bool(p->flags&(4<<k));
                if(t&&(pending||finished)&&square238(t->pos.m-pos238(n).m)>225)++far;
            }
        }
        if(t&&pending&&speaker){
            sub_01f7380(g,t->id);
            t->flags=3;
            t->last=tick();
        }
        if(sub_01e6610(g,0x490dcc7c)||sub_01e6610(g,0x966433d8))continue;
        bool timeout=g_15761d0[0x1af]&&now-r.frame>18000;
        if(finished&&(done+far==active||done>1||complete==r.count||timeout)){
            sub_01ec5d0(g,&r,true);
            RECON_ASSERT(i<deadCount238(g),"cleanIndex < m_numCheckDeadBodyInfos",SEARCH_UTIL_FILE,fn,0x1573);
            removeDead238(g,i);
            break;
        }
    }
}


// @func 0x001f2490
bool sub_01f2490(Group* g,Character** npcs,U32 count,V* point,Unk_Zone* zone){
    if(!(at<U8>(g,0x6ce8)&0x20))return false;
    auto graph=graph238(g);
    U32 id=at<U32>(g,0x5234);
    if(id==g_151a1c8||graph->m_graphId!=id)return false;
    I32 keys=at<I32>(g,0x5230);
    U32 names[20];
    I32 regions=zone?0:sub_01f2da0(g,names,20);
    I32 selected=-1;
    float best=__FLT_MAX__;
    for(I32 pass=0;pass<(zone?1:2)&&selected<0;++pass){
        for(I32 i=0;i<keys;++i){
            I32 index=key238(g,i);
            auto& node=graph->GetSearchNode(index);
            if(!zone&&!pass){
                bool found=false;
                for(I32 j=0;j<regions;++j){
                    if(sub_023ea70(sub_01eda30(g,names[j]),index)!=-1){found=true;break;}
                }
                if(!found)continue;
            }
            V pos=sub_02399e0(&node);
            if(zone&&!sub_0239750(zone,&pos,.5f))continue;
            float cost=0;
            for(U32 j=0;j<count;++j)cost+=distance238(pos.m-pos238(npcs[j]).m);
            if(cost<best){best=cost;selected=i;}
        }
    }
    if(selected==-1)return false;
    RECON_ASSERT(selected<keys,"bestIndex < numKeyNodes",SEARCH_UTIL_FILE,
                 "FindBestRegroupPositionFromSearchGraphKeyNodes",0xd65);
    *point=sub_02399e0(&graph->GetSearchNode(key238(g,selected)));
    return true;
}


// @func 0x001f1330
bool sub_01f1330(Group* g,U32* names,I32 size,Unk_Zone* zone,const V* explicitPoint){
    if(!(at<U8>(g,0x6ce8)&0x20)||at<I32>(g,0x6a28)>3)return false;
    U32 id=at<U32>(g,0x5234);
    if(id==g_151a1c8||graph238(g)->m_graphId!=id)return false;
    Target targets[8];
    I32 numTargets=sub_01ee500(g,targets,8);
    Character* npcs[8];
    I32 count=0,missing=0;
    for(I32 i=0;i<size;++i){
        auto p=sub_01e5430(g,names[i]);
        if(read238(p->leader))npcs[count++]=read238(p->leader);
        if(read238(p->member))npcs[count++]=read238(p->member);
        for(I32 j=0;j<numTargets;++j){
            if(p->leaderId&&p->leaderId==targets[j].id)++missing;
            if(p->memberId&&p->memberId==targets[j].id)++missing;
        }
    }
    RECON_ASSERT(count<=8,"numSearchNpcs <= AiNpcGroup::kNpcCapacity",SEARCH_UTIL_FILE,"AssignSearchGroupsToRegroup",0xc53);
    if(count+missing<=1)return false;
    V pos;
    if(explicitPoint)pos=*explicitPoint;
    else if(!sub_01f2490(g,npcs,count,&pos,zone))return false;
    for(I32 i=0;i<size;++i){
        auto p=sub_01e55a0(g,names[i]);
        sub_01e39b0(p);
        sub_01e49f0(p);
        p->flags&=~3;
        p->state=2;
        for(I32 k=0;k<2;++k){
            auto& h=k?p->member:p->leader;
            if(!read238(h))continue;
            auto sk=knowledge238(read238(h,false));
            auto cmd=command238(3);
            cmd.field_40=pos;
            cmd.field_34=graph238(g)->m_graphId;
            sub_0229fa0(sk,&cmd);
        }
    }
    auto r=regroup238(g,at<U32>(g,0x6a28)++);
    at<I32>(r,0)=none;
    at<U32>(r,0x24)=0;
    clear(r,0x38);
    clear(r,0x28);
    for(I32 i=0x4c;i<=0x50;++i)r[i]=0;
    at<I32>(r,0x48)=none;
    at<I32>(r,0)=tick();
    r[0x4e]=0;
    RECON_ASSERT(U32(size)<8,"numGroups >= 0 && numGroups < kMaxNumGroups",SEARCH_COORD_HEADER,"SetGroups",0x2e4);
    for(I32 i=0;i<size;++i){
        RECON_ASSERT(names[i],"arrGroupNames[iGroup] != INVALID_STRING_ID",SEARCH_COORD_HEADER,"SetGroups",0x2e7);
        at<U32>(r,4+4*i)=names[i];
    }
    at<I32>(r,0x24)=size;
    sub_01ed5e0(g,r);
    RECON_ASSERT(at<I32>(g,0x6a28)<=4,"m_numRegroupingInfos <= kMaxNumRegroupingInfos",
                 SEARCH_UTIL_FILE,"AssignSearchGroupsToRegroup",0xc93);
    return true;
}


// @func 0x001fa320
bool sub_01fa320(Group* g,void* record,U32* id,Character** speaker,V* point,U32* groupName){
    Target targets[8];
    I32 count=sub_01ee500(g,targets,8);
    const char* fn="GatherGoodDeadBodyToCheckFromUtilInfo";
    for(I32 i=0;i<count;++i){
        auto& t=targets[i];
        float best=__FLT_MAX__;
        U32 name=0;
        Character* selected=nullptr;
        bool partner=false;
        for(U32 j=0;j<at<U32>(record,0x24)&&!partner;++j){
            U32 group=at<U32>(record,4+4*j);
            RECON_ASSERT(group,"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x18b9);
            auto p=sub_01e5430(g,group);
            bool outside=false;
            if(sub_01ed3c0(g,p)){
                if(auto region=sub_01f5320(g,p->field34))
                    outside=!sub_0239750(zone238(region),&t.pos,2.f);
            }
            for(I32 k=0;k<2;++k){
                auto n=read238(k?p->member:p->leader);
                if(!n||!sub_00a4b70(n))continue;
                float d=square238(pos238(n).m-t.pos.m);
                if(!outside&&d<best){best=d;name=group;selected=n;}
                if(sub_01ee9c0(g,at<U32>(n,0xa8),t.id)){
                    selected=n;
                    name=group;
                    partner=true;
                    break;
                }
            }
        }
        if(!selected)continue;
        RECON_ASSERT(t.id,"deadBodyUserId != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x1913);
        RECON_ASSERT(selected,"pTalkToDeadBodyNpc != NULL",SEARCH_UTIL_FILE,fn,0x1914);
        RECON_ASSERT(name,"groupNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,fn,0x1915);
        *id=t.id;
        *speaker=selected;
        *point=t.pos;
        *groupName=name;
        return true;
    }
    return false;
}


// @func 0x001fb460
void sub_01fb460(Group* g){
    Target targets[8];
    I32 count=sub_01ee500(g,targets,8);
    for(U32 i=0;i<U32(pairCount(g));++i){
        auto p=sub_01e53d0(g,i);
        if(p->state!=1)continue;
        if(auto actor=(Character*)sub_01e4fc0(p)){
            U32 id=p->targetId;
            if(id){
                if(p->frame64>0&&tick()-p->frame64>300&&!sub_00c38c0(actor,0x966433d8)){
                    U32 names[16];
                    I32 size=sub_01f0fb0(g,id,p,names,16);
                    sub_01f7ba0(g,id,names,size);
                }
                continue;
            }
        }
        U32 name=p->name;
        if(!(p->flags&16)){
            p->field40=sub_01ef1a0(g,p);
            if(p->field40!=4&&p->field40!=5)continue;
            for(I32 j=0;j<count;++j){
                auto& t=targets[j];
                if(!sub_01e3750(p,t.id)&&!(pairCount(g)==1&&!sub_01ed3c0(g,p))){
                    if(!sub_01ed3c0(g,p))continue;
                    auto r=sub_01e65c0(g,p->field34);
                    if(!sub_0239750(zone238(r),&t.pos,2))continue;
                }
                auto speaker=sub_01e45f0(p);
                if(speaker&&sub_00a4b70(speaker)&&t.id){
                    sub_01f82b0(g,speaker,p,t.id);
                    return;
                }
                break;
            }
            p->flags|=16;
            sub_01e4a20(p,frame238(tick()));
            if(sub_01e39b0(p)!=1)continue;
            U32 other;
            V pos(_mm_setzero_ps());
            if(sub_01ed3c0(g,p)&&sub_01effa0(g,name,false,&other,&pos))p->flags|=0x40;
            else sub_01fad10(g,p);
            continue;
        }
        if(sub_01e6610(g,0x68b28429))continue;
        I32 start=p->frame44;
        if(tick()-start<150)continue;
        U32 names[16];
        if(!sub_01ed3c0(g,p)){
            I32 size=sub_01efc80(g,name,true,names,16);
            if(size>0){
                if(size<16){
                    for(I32 k=size;k>0;--k)names[k]=names[k-1];
                    names[0]=name;
                    sub_01f1330(g,names,size+1,nullptr,nullptr);
                }
                continue;
            }
            if(sub_01e39b0(p)>1){
                names[0]=name;
                sub_01f1330(g,names,1,nullptr,nullptr);
                continue;
            }
            bool others=false;
            for(U32 k=0;k<U32(pairCount(g));++k)
                if(k!=i&&sub_01e39b0(sub_01e53d0(g,k))>0){others=true;break;}
            if(others)continue;
            if(sub_01e3b60(p)>=2)sub_01f1330(g,names,0,nullptr,nullptr);
            else sub_01f30e0(g,false);
            return;
        }
        auto region=sub_01e65c0(g,p->field34);
        names[0]=name;
        if(sub_01e39b0(p)>=2){
            sub_01f1330(g,names,1,zone238(region),nullptr);
            continue;
        }
        V pos(_mm_setzero_ps());
        if(sub_01effa0(g,name,true,&names[1],&pos)){
            sub_01f1330(g,names,2,nullptr,&pos);
            continue;
        }
        if(tick()-start>300&&!(p->flags&0x20))sub_01fad10(g,p);
        if((p->flags&0x40)?tick()-start<=6000:tick()-start<=450)continue;
        auto next=sub_01e65c0(g,p->field34);
        sub_01eb990(g,name,p->field34);
        at<float>(next,0)+=1;
    }
}


// @func 0x001e88f0
void sub_01e88f0(Group* g,U32* names,I32 count){
    if(count<=0)return;
    FactEntry entries[20];
    FactDictionary facts{entries,20,0};
    U32 tags[3]{};
    auto number=[&](U32 key,I32 type,I32 value){
        Unk_BoxedValue box{};
        box.m_type=type;
        box.m_value=value;
        FactEntry entry(key,box);
        sub_0007480(&facts,&entry);
    };
    if(auto player=GetPlayer(0)){
        V center=pos238(player);
        Score12 scores[16];
        I32 size=0;
        for(I32 i=0;i<count&&size<16;++i){
            auto p=sub_01e5430(g,names[i]);
            if(!sub_01e45f0(p))continue;
            auto r=sub_01e65c0(g,p->field34);
            auto z=zone238(r);
            auto& item=scores[size++];
            item.a=p->name;
            item.b=at<U32>(r,0x110);
            item.score=sub_0860500(z,&center,nullptr,.5f)?0.f:100000.f;
            item.score+=square238(center.m-zoneFrame238(z).GetLocatorWs().m_pos.m);
        }
        if(!size)return;
        if(size>=2){
            I32 stack[48];
            sub_01fcff0(scores,size,sub_01e9940,stack,size*sizeof(Score12));
        }
        const U32 speakerIds[]={0xb01c028e,0x794b37d3,0x990a9019};
        const U32 insideKeys[]={0x8b334ec3,0xe8e270e2,0x35ed9190};
        const U32 tagKeys[]={0x29302c8f,0x24730a56,0x20b217e1};
        const U32 flagKeys[]={0xee77c43a,0x9eaf0574,0xb118ba4e};
        const U32 countKeys[]={0x48360289,0x802e51ca,0xc7d99f0b};
        Character *first=nullptr,*second=nullptr;
        for(I32 j=0;j<size&&j<3;++j){
            auto p=sub_01e5430(g,scores[j].a);
            auto n=sub_01e45f0(p);
            if(!n||!sub_00a4b70(n)){
                if(!j)return;
                continue;
            }
            addFact238(facts,speakerIds[j],at<U32>(n,0xa8));
            if(!j){
                first=n;
                second=sub_01e3fe0(p,n);
                if(second)addFact238(facts,0x794b37d3,at<U32>(second,0xa8));
            }else if(j==1||!second)second=n;
            if(p->state==1){
                auto r=sub_01e65c0(g,p->field34);
                if(auto region=regionObject238(r)){
                    if(auto tag=sub_0806410(region,0xbd6f16bf))tags[j]=at<U32>(tag,8);
                    V pt=pos238(n);
                    if(sub_0239750(zone238(r),&pt,0))number(insideKeys[j],1,1);
                    if(j==1){
                        pt=pos238(first);
                        if(sub_0239750(zone238(r),&pt,0))number(0x95e9325a,1,1);
                    }
                }
                addFact238(facts,tagKeys[j],tags[j]);
                number(flagKeys[j],1,j==0);
            }
            number(countKeys[j],2,sub_01e39b0(p));
        }
        if(!second){
            sub_0016fc0(g_1565d90,0x58716a49,&facts,&g_16207d0,nullptr);
            return;
        }
    }
    number(0xfc8e892c,1,tags[0]&&tags[0]==tags[1]);
    sub_0016fc0(g_1565d90,0xf5cb1175,&facts,&g_16207d0,nullptr);
    at<I32>(g,0x51c0)=tick();
}


// @func 0x001f38e0
void sub_01f38e0(Group* g){
    const char* fn="GenerateSearchRegionsAroundPlayer";
    sub_01f5270(g);
    auto& flags=at<U8>(g,0x6ce8);
    flags&=~8;
    auto player=GetPlayer(0);
    if(!player)return;
    V center=pos238(player);
    auto& count=at<I32>(g,0x68c0);
    RegionScore scores[64];
    I32 size=0;
    U32 levels=at<U32>(at<void*>(&g_1524a70,0x48),0x68);
    for(U32 i=0;i<levels&&size<64;++i){
        auto level=at<void**>(at<void*>(&g_1524a70,0x48),0x70)[i];
        for(I32 k=1;size<64;++k){
            auto obj=at<Unk_Region**>(level,0x1a0)[k];
            if(!obj)break;
            if(!sub_0806410(obj,0xbd6f16bf))continue;
            bool duplicate=false;
            for(I32 j=0;j<size;++j){
                auto other=regionObject238(scores[j].info);
                if(other&&at<U32>(other,8)==at<U32>(obj,8)){duplicate=true;break;}
            }
            if(duplicate)continue;
            V sphere=sub_0807480(obj);
            auto& score=scores[size++];
            auto info=score.info;
            zoneReset235(zone238(info));
            setRegion238(zone238(info),obj);
            info[0x114]=1;
            info[0x117]=0;
            info[0x116]=sub_0806410(obj,0xf2bd99d7)!=nullptr;
            V pos=pos238(player);
            score.flag=sub_0807b90(obj,&pos,nullptr,false,false,nullptr,1.f);
            if(!score.flag&&at<I32>(g,0x51a0)>0&&tick()-at<I32>(g,0x51a0)<9000)
                score.flag=sub_0807b90(obj,&at<V>(g,0x5190),nullptr,false,false,nullptr,0.f);
            score.score=square238(center.m-sphere.m)+(score.flag?0.f:10000.f);
        }
    }
    if(size>=2){
        I32 stack[64*sizeof(RegionScore)/4];
        sub_01fdbe0(scores,size,sub_01f55a0,stack,size*sizeof(RegionScore));
    }
    bool covered=false;
    for(I32 i=0;i<size&&count<8;++i){
        copyRegion238(region238(g,count++),scores[i].info);
        covered|=scores[i].flag;
    }
    if(count>6)count=6;
    auto graph=graph238(g);
    if(!(flags&16)||graph->GetNumSearchNodes()<=0)return;
    float f=(graph->GetNumSearchNodes()-24)/104.f;
    f=f<0?0:f>1?1:f;
    float radius=(1.f-f)*6.f+f*15.f;
    RECON_ASSERT(count<8,"m_numSearchRegions < kHalfNumSearchRegions",SEARCH_UTIL_FILE,fn,0x1042);
    auto append=[&](const V& point){
        auto r=region238(g,count++);
        at<I32>(r,0x74)=0;
        at<U32>(r,0x78)=g_151a1c8;
        auto zone=zone238(r);
        zoneReset235(zone);
        at<U32>(r,0x110)=0;
        at<Vec>(r,0)=_mm_setzero_ps();
        at<float>(r,16)=0;
        at<U8>(r,0x115)=0;
        translation238(zone,point);
        radius238(zone,radius);
        at<U8>(r,0x114)=1;
        at<U16>(r,0x116)=0;
        return zone;
    };
    if(!covered)append(center);
    if(flags&32){
        PointScore points[64];
        I32 num=at<I32>(g,0x5230);
        RECON_ASSERT(num<=64,"numKeyNodes <= AiSearchGraphKeyNodes::kMaxNumNodes",SEARCH_UTIL_FILE,fn,0x105a);
        for(I32 i=0;i<num;++i){
            auto& p=points[i];
            p.index=key238(g,i);
            p.pos=sub_02399e0(&graph->GetSearchNode(p.index));
            p.flag=false;
            for(I32 j=0;j<count;++j){
                if(sub_0860500(zone238(region238(g,j)),&p.pos,nullptr,1.f)){p.flag=true;break;}
            }
            p.score=square238(center.m-p.pos.m);
        }
        if(num>=2){
            I32 stack[64*sizeof(PointScore)/4];
            sub_01ff350(points,num,sub_01f55d0,stack,num*sizeof(PointScore));
        }
        while(count<8){
            I32 i=0;
            for(;i<num;++i){
                RECON_ASSERT(points[i].index>=0&&points[i].index<graph->GetNumSearchNodes(),
                    "helperII.m_keyIndex >= 0 && helperII.m_keyIndex < m_searchGraph.GetNumSearchNodes()",
                    SEARCH_UTIL_FILE,fn,0x107f);
                if(!points[i].flag)break;
            }
            if(i==num)break;
            auto zone=append(points[i].pos);
            points[i].flag=true;
            for(I32 j=i+1;j<num;++j)
                if(!points[j].flag&&sub_0860500(zone,&points[j].pos,nullptr,1.f))points[j].flag=true;
        }
    }else if(count<=0)return;
    RECON_ASSERT(count>0&&count<=8,"m_numSearchRegions > 0 && m_numSearchRegions <= kHalfNumSearchRegions",
        SEARCH_UTIL_FILE,fn,(flags&32)?0x10a2:0x10a7);
    flags|=8;
}


// @func 0x001f9270 sym=_Z11sub_01f9270P20Unk_SearchCoordGroupPvPb
void sub_01f9270(Group* g,void* record,bool* clean){
    *clean=false;
    auto& count=at<U32>(record,0x24);
    auto names=&at<U32>(record,4);
    bool hasTarget=false;
    for(U32 i=0;i<count;++i){
        auto p=sub_01e5430(g,names[i]);
        auto target=read238(p->target);
        if(!target)continue;
        hasTarget=true;
        if(p->frame64<=0||!p->targetId||tick()-p->frame64<301||sub_00c38c0(target,0x966433d8))continue;
        U32 related[16];
        I32 size=sub_01f0fb0(g,p->targetId,p,related,16);
        if(sub_01f7ba0(g,p->targetId,related,size)){*clean=true;return;}
    }
    if(hasTarget)return;
    U32 id=0,name=0;
    Character* speaker=nullptr;
    V point{};
    bool found=sub_01fa320(g,record,&id,&speaker,&point,&name);
    bool ready=sub_01e5790(g,record);
    if(found&&ready){
        sub_01f82b0(g,speaker,sub_01e5430(g,name),id);
        return;
    }
    auto& initiated=at<bool>(record,0x4c);
    auto& done=at<bool>(record,0x4d);
    auto& first=at<Unk_ProcessHandle>(record,0x28);
    auto& second=at<Unk_ProcessHandle>(record,0x38);
    if(ready&&done){
        Character* npcs[8];
        U32 size=sub_01e5a90(g,npcs,8);
        bool busy=false;
        for(U32 i=0;i<size;++i){
            if(npcs[i]&&sub_00c38c0(npcs[i],0xabee10bf)){busy=true;break;}
        }
        if(!busy){
            auto& frame=at<I32>(record,0x48);
            if(frame<0){
                frame=tick();
                for(U32 i=0;i<count;++i)sub_01fad10(g,sub_01e5430(g,names[i]));
                return;
            }
            if(frame>0&&tick()-frame>=151){
                sub_01ec5d0(g,record,false);
                ++at<I32>(g,0x6a2c);
                *clean=true;
                return;
            }
        }
    }
    if(initiated&&!done){
        bool a=at<bool>(record,0x4f)||!read238(first);
        bool b=at<bool>(record,0x50)||!read238(second);
        if(a&&b){
            auto x=read238(first);
            auto y=read238(second);
            if(x&&y)sub_01e7360(g,x,y);
            done=true;
        }
    }
    if(found||initiated||done)return;
    U32 active[16];
    I32 size=sub_01faf40(g,record,active,16);
    if(!size)return;
    Character *a=nullptr,*b=nullptr;
    if(size==1){
        auto p=sub_01e5430(g,active[0]);
        if(!sub_01e4d20(p,nullptr)&&!ready)return;
        a=read238(p->leader);
        b=read238(p->member);
        if(!a||!sub_00a4b70(a)||!b||!sub_00a4b70(b))return;
    }else{
        for(U32 i=0;i<count&&!b;++i){
            RECON_ASSERT(names[i],"groupName != INVALID_STRING_ID",SEARCH_UTIL_FILE,"UpdateSingleRegroupProgress",0x1612);
            auto p=sub_01e5430(g,names[i]);
            for(I32 j=0;j<2;++j){
                auto n=read238(j?p->member:p->leader);
                if(!n||!sub_00a4b70(n)||!(p->flags&(1<<j))||slot<bool>(n,0x6c0))continue;
                if(!a){a=n;break;}
                if(!sub_01ee950(g,a,n)){b=n;break;}
            }
        }
        if(!a||!b)return;
    }
    auto send=[](Character* to,Character* from){
        Unk_BoxedValue out{},args[4]{};
        sub_0becb20((BoxedValue*)args,{from->m_pHandle,from->field_8c});
        sub_0a71ca0(&out,nullptr,0,0x3a42de3f,to->m_pHandle,to->field_8c,args,args+1,args+2,args+3);
    };
    send(a,b);
    send(b,a);
    assign238(first,a);
    assign238(second,b);
    initiated=true;
    at<bool>(record,0x50)=at<bool>(record,0x4f)=false;
}


// @func 0x001e7f30
U32 sub_01e7f30(Group* g){
    Character* live[8];
    return sub_01e5a90(g,live,8);
}


// @func 0x001e9930
Character* sub_01e9930(){return GetPlayer(0);}


// @func 0x001e9940
I32 sub_01e9940(const void* a,const void* b){
    float x=at<float>(a,8),y=at<float>(b,8);
    return x<y ? -1 : x>y;
}


// @func 0x001eb3c0
Unk_SearchRegion* sub_01eb3c0(Group* g,U32 id){return sub_01e65c0(g,id);}

// @func 0x001ec590
Unk_SearchRegion* sub_01ec590(Group* g,U32 id){return sub_01f5320(g,id);}

// @func 0x001ed710
bool sub_01ed710(Group* g){
    // Q14: Match the branch order at the return.
    if (at<I32>(g,0x51a0)>0&&tick()-at<I32>(g,0x51a0)<9000) return true;
    return false;
}


// @func 0x001ed750
I32 sub_01ed750(const void* a,const void* b){
    float x=at<float>(a,0x20),y=at<float>(b,0x20);
    return x<y ? -1 : x>y;
}


// @func 0x001eea50
I32 sub_01eea50(Group* g){
    I32 count=0;
    for(I32 i=0;i<pairCount(g);++i)count+=sub_01e39b0(pairs(g)+i)>0;
    return count;
}


// @func 0x001f3080
bool sub_01f3080(Group* g,bool flag){
    if(!sub_01f3770(g,flag))return false;
    sub_01f38e0(g);
    if((at<U16>(g,0x6ce8)&0x18)==0x18)sub_01f4860(g);
    at<I32>(g,0x6cc8)=tick();
    return true;
}


// @func 0x001f3470
void sub_01f3470(Group* g,bool a,bool b){
    auto& flags=at<U16>(g,0x6ce8);
    flags=(flags&0xf8ff)|0x100|(a<<9)|(b<<10);
    at<I32>(g,0x6cd4)=tick();
}


// @func 0x001f4a90
void sub_01f4a90(Unk_SearchGraph* graph,void* regions,I32 count,Unk_AiFrame frame,I32 first){
    if(count<=0)return;
    for(I32 i=0;i<count;++i){
        auto r=(U8*)regions+0x120*i;
        at<I32>(r,0x74)=0;
        at<U32>(r,0x78)=g_151a1c8;
        r[0x115]=0;
        if(auto obj=regionObject238(r))at<U32>(r,0x110)=at<U32>(obj,8);
        else{
            char name[64];
            sub_0007af0(name,"SZone:%d",first+i);
            at<U32>(r,0x110)=StringToStringId(name,true);
        }
    }
    for(U32 i=0;i<U32(graph->GetNumSearchNodes());++i){
        auto& node=graph->GetSearchNode(i);
        V point=sub_02399e0(&node);
        for(I32 j=0;j<count;++j){
            auto r=(U8*)regions+0x120*j;
            if(!sub_0239750(zone238(r),&point,1.f))continue;
            RECON_ASSERT(U8(i)<=128,"nodeIndex <= 0x80",SEARCH_GRAPH_H_FILE,"AddNode",0x17d);
            I32& size=at<I32>(r,0x74);
            if(size<96)r[0x14+size++]=i;
            at<float>(r,4)+=at<float>(&node,0x28);
            I32 links=node.GetNumLinkNodes();
            at<I32>(r,8)+=links;
            float distance=0;
            for(I32 k=0;k<links;++k)distance+=node.GetLinkDist(k)*0.0625f;
            at<float>(r,12)+=distance;
        }
    }
    for(I32 i=0;i<count;++i){
        auto r=(U8*)regions+0x120*i;
        at<float>(r,16)=sub_01e5310(r);
        if(at<I32>(r,0x74)>=0||r[0x117]||r[0x118]){
            at<I32>(r,0x78)=frame.m_value;
            r[0x115]=1;
        }
    }
}


// @func 0x001f4fd0
I32 sub_01f4fd0(Group* g){
    RECON_ASSERT(at<U32>(g,0x68c0)<=20,
                 "m_numSearchRegions >= 0 && m_numSearchRegions <= kMaxNumSearchRegions",
                 SEARCH_UTIL_FILE,"GetNumSearchSubGraph",0xe5d);
    return at<I32>(g,0x68c0);
}


// @func 0x001f5030
void* sub_01f5030(){
    if(!g_157e0c8)g_157e0c8=nullptr;
    return g_157e0c8;
}


// @func 0x001f5050
void sub_01f5050(Group* g,const Unk_NavPoly* poly,Unk_AiFrame frame){
    if(!poly)return;
    auto graph=graph238(g);
    if(graph->m_graphId!=g_151a1c8){
        I32 node=sub_023d8f0(graph,NavPolyHandle(poly));
        if(node!=-1)sub_023db50(graph,node,frame);
    }
    Character* live[8];
    U32 size=sub_01e5a90(g,live,8);
    for(U32 i=0;i<size;++i)
        sub_0226ab0(at<Unk_SearchPathPlanner*>(at<void*>(live[i],0xf40),0x120),poly,frame);
}


// @func 0x001f5110
void sub_01f5110(Group* g,const Unk_SearchSubGraphKey* key,Unk_AiFrame){
    auto graph=graph238(g);
    if(key->m_graphId==g_151a1c8||key->m_graphId!=graph->m_graphId)return;
    U32 name=key->m_regionNameId;
    RECON_ASSERT(name,"regionNameId != INVALID_STRING_ID",SEARCH_UTIL_FILE,"GetSearchSubGraph",0xe9e);
    auto region=sub_01e65c0(g,name);
    if(key->m_graphId==g_151a1c8||key->m_graphId!=at<U32>(region,0x78))return;
    I32 index=int8_t(key->field_04);
    RECON_ASSERT(index>=0&&index<at<I32>(region,0x74),"index >= 0 && index < m_numSubGraphNodes",
                 SEARCH_GRAPH_H_FILE,"GetNodeIndex",0x18e);
    sub_023db50(graph,at<U8>(region,0x14+index),frame238(tick()));
}


// @func 0x001f5270
void sub_01f5270(Group* g){
    at<U8>(g,0x6ce8)&=~8;
    at<I32>(g,0x68c0)=0;
    for(I32 i=0;i<20;++i){
        auto r=region238(g,i);
        at<I32>(r,0x74)=0;
        at<U32>(r,0x78)=g_151a1c8;
        zoneReset235(zone238(r));
        at<U32>(r,0x110)=0;
        at<U8>(r,0x114)=0;
        at<Vec>(r,0)=_mm_setzero_ps();
        at<float>(r,16)=0;
        __builtin_memset((U8*)r+0x115,0,4);
    }
}


// @func 0x001f5320
Unk_SearchRegion* sub_01f5320(Group* g,U32 id){
    for(U32 i=0;i<at<U32>(g,0x68c0);++i){
        // The original scales the zero-extended index (64-bit), not a 32-bit offset.
        auto r=(Unk_SearchRegion*)((U8*)g+0x5240+0x120*(U64)i);
        if(at<U32>(r,0x110)==id)return r;
    }
    return nullptr;
}


// @func 0x001f55a0
I32 sub_01f55a0(const void* a,const void* b){
    float x=at<float>(a,0x120),y=at<float>(b,0x120);
    return x<y ? -1 : x>y;
}


// @func 0x001f55d0
I32 sub_01f55d0(const void* a,const void* b){
    float x=at<float>(a,0x20),y=at<float>(b,0x20);
    return x<y ? -1 : x>y;
}


// @func 0x001f5600
I32 sub_01f5600(void* regions){
    I32 count=0;
    U32 levels=at<U32>(at<void*>(&g_1524a70,0x48),0x68);
    for(U32 i=0;i<levels&&count<20;++i){
        auto level=at<void**>(at<void*>(&g_1524a70,0x48),0x70)[i];
        for(I32 k=1;count<20;++k){
            auto obj=at<Unk_Region**>(level,0x1a0)[k];
            if(!obj)break;
            if(!sub_0806410(obj,0xbd6f16bf))continue;
            auto r=(U8*)regions+0x120*count++;
            setRegion238(zone238(r),obj);
            r[0x114]=1;
            r[0x117]=0;
            at<U32>(r,0)=0;
            r[0x116]=sub_0806410(obj,0xf2bd99d7)!=nullptr;
        }
    }
    return count;
}


// @func 0x001f5730
void sub_01f5730(Group* g,Character* player){
    if(player){
        at<V>(g,0x5190)=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
        at<I32>(g,0x51a0)=tick();
    }
}


// @func 0x001f67f0
U32 sub_01f67f0(Group* g,Target* out,I32 cap){
    I32 count=0;
    for(U32 i=0;i<at<U32>(g,0x6bb0);++i){
        out[count++]=at<Target>(g,0x6a30+0x30*i);
        if(count>=cap)break;
    }
    return count;
}


// @func 0x001f6860
void* sub_01f6860(void* g,U32 id){
    Target* targets=&at<Target>(g,0x6a30);
    for(U32 i=0;i<at<U32>(g,0x6bb0);++i){
        if(targets[i].id==id)return &targets[i];
    }
    return nullptr;
}


// @func 0x001f72f0
bool sub_01f72f0(Group* g,U32 id){
    return (at<U8>(g,0x6ce8)&1)&&sub_01f6860(g,id);
}


// @func 0x001f7340
void sub_01f7340(Group* g,U32 id,const V* pos){
    for(U32 i=0;i<at<U32>(g,0x6bb0);++i){
        auto& target=*(Target*)((U8*)g+(U64)i*sizeof(Target)+0x6a30);
        if(target.id==id)target.pos=*pos;
    }
}


// @func 0x001fc120
void sub_01fc120(Group* g){
    auto& elapsed=at<float>(g,0x6cd0);
    elapsed+=GetProcessDeltaTime();
    if(elapsed>0.3f){
        sub_01fc170(g);
        sub_01fc570(g);
        elapsed=0;
    }
}

// Empty callbacks. Each entry is a single ret in this build.

// @func 0x001fcc40
void sub_01fcc40(Group*){}

// @func 0x001fcc50
void sub_01fcc50(Group*){}

// @func 0x001fcc60
void sub_01fcc60(Group*){}

// @func 0x001fcc70
void sub_01fcc70(Group*){}

// @func 0x001fcc80
void sub_01fcc80(Group*){}

// @func 0x001fcc90
void sub_01fcc90(Group*){}

// @func 0x001fcca0
void sub_01fcca0(Group*){}

// @func 0x001fccb0
void sub_01fccb0(Group*){}

// @func 0x001fccc0
void sub_01fccc0(Group*){}

// @func 0x001fccd0
void sub_01fccd0(Group*){}

// @func 0x001fcce0
void sub_01fcce0(Group*){}

// @func 0x001fccf0
I32 sub_01fccf0(Group*,char* out,U32 size){return snprintf(out,size,"search coordinator");}

// @func 0x001fcd10
void sub_01fcd10(Group*){}


// @func 0x001fcd20
void sub_01fcd20(Unk_SearchGraph* graph){
    void* regions=(U8*)graph+0x30;
    I32 count=sub_01f5600(regions);
    at<I32>(graph,0x16b0)=count;
    if(count>0)sub_01f4a90(graph,regions,count,frame238(tick()),0);
}
