// TU 41. Spawner gates [V 0x3fcb0, 0x3fea0, 0x3ff30].
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-interactable.h"
#include "unk/level.h"

I32 sub_0072e20(U32);
const void* LookupPointer(U32);
U32 StringToStringId(const char*,bool);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void sub_0bedc00(const char*,...);
const Unk_InvRecipe* sub_045b580(U32);
Character* GetPlayer(I32);
namespace {
template<class R,class... Args> R call41(void* p,U32 off,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[off/8])(p,args...);
}
constexpr U32 item=0x21056c8b;
}

// @func 0x0003fc00
U32 sub_003fc00(void* inventory)
{
    if (!call41<bool>(inventory,0x180,item)) return 0;
    auto recipe=sub_045b580(item);
    if (!recipe) return 0;
    auto list=recipe->m_pIngredients;
    I32 limit=-1;
    for (U32 i=0;i<list->m_count;++i) {
        U32 count=call41<U32>(inventory,0xa8,list->m_pItems[i].m_id);
        I32 available=count/U32(list->m_pItems[i].m_count);
        if (limit==-1 || available<limit) limit=available;
    }
    return limit<0?0:limit;
}

// @func 0x0003fca0
void sub_003fca0() {}

// @func 0x0003fcb0
bool sub_003fcb0(EntitySpawner* spawner)
{
    I32 fallback=-1;
    auto value=sub_079ea80(spawner->m_pProps,0x679896bc);
    if (!value) return true;
    I32 threshold=sub_079eb40(value,&fallback);
    if (threshold<0) return true;
    auto player=(U8*)GetPlayer(0);
    if (!player) return false;
    void* status=*(void**)(player+0x3e8);
    void* inventory=*(void**)(player+0x11c0);
    void* scale=*(void**)(player+0x1198);
    if (!status || !inventory || !scale) return false;
    I32 current=call41<I32>(status,0xb0);
    I32 owned=call41<I32>(inventory,0xa8,item);
    float multiplier=call41<float>(scale,0x70);
    float direct=*(const float*)LookupPointer(0x82c09f75);
    float indirect=*(const float*)LookupPointer(0x28c5a6b6);
    float total=current+owned*multiplier*direct+multiplier*sub_003fc00(inventory)*indirect;
    return total>=0 && total<=threshold+0.1f;
}

// @func 0x0003fea0
bool sub_003fea0(EntitySpawner* spawner)
{
    I32 difficulty=g_15198f8.sub_00727f0();
    if (U32(difficulty)>5) return true;
    const char* fallback=nullptr;
    auto value=sub_079ea80(spawner->m_pProps,0xfffcd80c);
    U32 id=StringToStringId(value?sub_079ebd0(value,&fallback):nullptr,true);
    if (!id) return true;
    I32 limit=sub_0072e20(id);
    return limit>3 || difficulty<=limit;
}

// @func 0x0003ff30
bool sub_003ff30(EntitySpawner* spawner)
{
    auto props=spawner->m_pProps;
    constexpr U32 levels=0x1488a0c6, counts=0x9b887a9e;
    auto count=[&](U32 key) {
        I32 n=0;
        for (auto r=sub_079eae0(props,key);r!=sub_079eb30(props) && r->m_key==key;++r) ++n;
        return n;
    };
    I32 n=count(levels), m=count(counts);
    if (!n && !m) return true;
    if (n!=m && !(n==0 && m==1)) {
        const char* msg="Spawner %s has an attempt count difficulty array that doesnt match the size of the attempt count array\n";
        sub_0c84610(6);
        sub_0c84a70(msg,spawner->m_name);
        sub_0bedc00(msg,spawner->m_name);
        return true;
    }
    I32 difficulty=g_15198f8.sub_00727f0();
    I32 required=0, zero=0;
    if (U32(difficulty)<=5) {
        if (!n) {
            auto value=sub_079ea80(props,counts);
            if (value) required=sub_079eb40(value,&zero);
        } else {
            // The producer assumes one nonzero entry per level, up to six.
            U32 ids[6],none=0;
            I32 attempts[6],used=0;
            for (auto r=sub_079eae0(props,levels);r!=sub_079eb30(props) && r->m_key==levels;++r) {
                if (!r->m_pValue) continue;
                U32 id=sub_079eba0(r->m_pValue,&none);
                if (used<6 && id) ids[used++]=id;
            }
            I32 i=0;
            for (;i<n;++i) {
                I32 limit=sub_0072e20(ids[i]);
                if (limit==6) return false;
                if (difficulty<=limit) break;
            }
            if (i==n) return false;
            used=0;
            for (auto r=sub_079eae0(props,counts);r!=sub_079eb30(props) && r->m_key==counts;++r) {
                if (!r->m_pValue) continue;
                I32 amount=sub_079eb40(r->m_pValue,&zero);
                if (used<6 && amount) attempts[used++]=amount;
            }
            required=attempts[i];
        }
    }
    return required<=g_15198f8.count;
}
