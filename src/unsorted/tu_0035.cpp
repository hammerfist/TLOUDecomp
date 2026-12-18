// TU 35. Armor damage resolution. The parent and pass-through fields
// are inferred from the ancestry walk at 0x3ae10 and propagation at 0x3b0af.
#include "unk/game-net.h"
#include "unk/game-interactable.h"
#include "unk/msg.h"
#include "unk/ndphys.h"
#include "unk/assert.h"
#include <stdlib.h>

U32 sub_069f740(U32,U32);
U32 sub_0907650(const RigidBody*);
void sub_0032b70(void*,const void*);
void sub_003c7e0(Unk_NetAttack*);
inline void* operator new(size_t,void* p) noexcept {return p;}
extern void* const g_1476240[];

namespace {
struct Piece {
    const Unk_NetArmorDef* def;
    U32 health;
    I32 parent;
    U32 unknown;
    bool pass;
};
struct Candidate { I32 index; float distance; };
template<class T> T& field(const void* p,int n) {return *(T*)((U8*)p+n);}
template<class R,class... A> R slot(void* p,int n,A... args) {
    return ((R(*)(void*,A...))(*(void***)p)[n/8])(p,args...);
}
U32 count(void* p) {return slot<U32>(p,0x8e8);}
Piece* pieces(void* p) {return slot<Piece*>(p,0x8f0);}
bool absorbs(const Unk_NetArmorDef* def) {return field<U8>(def,0x2c)!=0;}
bool childAlive(void* p,I32 index,U32* applied) {
    for(U32 i=0;i<count(p);i++) {
        Piece& ch=pieces(p)[i];
        if(ch.parent==index && ch.health!=(applied?applied[i]:0) && !ch.pass) return true;
    }
    return false;
}
I32 deepest(void* p,I32 hit) {
    if(hit==-1) return -1;
    I32 best=-1;
    U32 depth=0;
    for(U32 i=0;i<count(p);i++) {
        bool match=I32(i)==hit;
        U32 level=0;
        Piece* node=pieces(p)+i;
        while(node->health) {
            if(node->parent==-1) {
                if(match && level>=depth) { depth=level; best=i; }
                break;
            }
            if(node->parent==hit && !node->pass) match=true;
            level++;
            node=pieces(p)+node->parent;
        }
    }
    return best;
}
}

// @func 0x0003aac0 sym=_ZN19Unk_ArmorDamageListC2Ev
Unk_ArmorDamageList::Unk_ArmorDamageList()
{
    __builtin_memset(this,0,sizeof(*this));
    for(auto& hit:m_entries) hit.m_piece=-1;
}

// @func 0x0003b240
bool sub_003b240(const Unk_NetArmorDef* def,U32 id)
{
    if(def && id)
        for(U32 i=0;i<field<U32>(def,8);i++)
            if(field<const U32*>(def,0)[i]==id) return true;
    return false;
}

// @func 0x0003ab00
I32 sub_003ab00(NetCharacter* p,Unk_NetAttack* a,Unk_ArmorDamageList* out,U32 scale)
{
    if(!p) return 0;
    U32 n=field<U32>(a,0xb4);
    if(!n || !count(p)) return a->m_damage;
    ScopedTempAllocator temp("",0,"");
    auto applied=new U32[count(p)];
    __builtin_memset(applied,0,4*count(p));
    float share=float(a->m_damage)/float(n);
    bool difficulty=g_15198f8.sub_00727f0()!=0;
    bool percent=!a->m_kind && field<I32>(a,0x8e0)==3;
    bool bypass=!a->m_kind && (a->field_9b4&4);
    float extra=0;
    U32 left=field<U32>(a,0xb4);
    for(U32 i=0;i<field<U32>(a,0xb4);i++) {
        U8* hit=(U8*)a+0xc0+0x50*i;
        auto& handle=field<RigidBodyHandle>(hit,0x30);
        if(!handle.ToBody()) continue;
        auto body=handle.ToBody();
        if(!body || !(body=sub_0a6c290(body))) continue;
        U32 id=sub_0907650(body);
        if(!id) continue;
        I32 part=-1;
        for(U32 j=0;j<count(p);j++) {
            if(sub_003b240(pieces(p)[j].def,id)) {part=j;break;}
        }
        part=deepest(p,part);
        bool spent=false;
        if(part==-1) {
            if(scale && percent) {
                extra+=share*sub_069f740(a->m_sourceWeaponId,slot<U32>(p,0x478,0))/100.f;
                spent=true;
            }
        } else {
            U32 damage=U32(share);
            while(damage && part!=-1) {
                Piece& piece=pieces(p)[part];
                if(scale && absorbs(piece.def) && !childAlive(p,part,applied)) {
                    U32 factor=sub_069f740(a->m_sourceWeaponId,field<U32>(piece.def,0x20));
                    damage=factor*(percent?damage:1);
                    if(percent) {
                        damage=U32(float(damage)/100.f+0.5f);
                        if(!damage) damage=1;
                    }
                }
                U32 available=piece.health>applied[part]?piece.health-applied[part]:0;
                U32 amount=(difficulty && !bypass) || available<damage?available:damage;
                auto& entry=out->m_entries[out->m_count++];
                entry.m_amount=amount;
                entry.m_piece=part;
                __builtin_memcpy((U8*)&entry+0x10,hit,16);
                __builtin_memcpy((U8*)&entry+0x20,hit+0x20,16);
                applied[part]+=amount;
                if(absorbs(piece.def)) {
                    field<U8>(out,0xc)=1;
                    if(!bypass) {
                        spent=true;
                        damage-=amount<damage?amount:damage;
                    }
                }
                if(spent && piece.pass) extra+=damage;
                part=piece.parent;
                if(out->m_count>=256) goto done;
            }
        }
        if(spent && left) --left;
        if(out->m_count>=256) break;
    }
done:
    return U32(float(left)*share+(extra<a->m_damage?extra:float(a->m_damage)));
}

// @func 0x0003b7a0
I32 sub_003b7a0(const void* a,const void* b)
{
    float delta=field<float>(a,4)-field<float>(b,4);
    return delta==0?0:delta>0?1:-1;
}

// @func 0x0003bad0
RigidBody* sub_003bad0(void* owner,U32 id)
{
    if(owner && id)
        for(U32 i=0;i<field<U32>(owner,0x10);i++) {
            // Q14: Scale the index at pointer width for the array lookup.
            auto body=(RigidBody*)(field<U8*>(owner,0x48)+i*0x120ll);
            if(sub_0907650(body)==id) return body;
        }
    return nullptr;
}

// @func 0x0003b280
I32 sub_003b280(NetCharacter* p,Unk_NetAttack* a,Unk_ArmorDamageList* out)
{
    if(!p) return 0;
    U32 damage=a->m_damage;
    if(!count(p)) return damage;
    auto eligible=[p](I32 i)->const Unk_NetArmorDef* {
        if(childAlive(p,i,nullptr)) return nullptr;
        Piece& node=pieces(p)[i];
        if(!node.health || sub_003b240(node.def,0x9c4fb3b0)) return nullptr;
        return node.def;
    };
    U32 total=0;
    for(U32 i=0;i<count(p);i++) if(eligible(i)) total++;
    if(!total) return damage;
    if(field<I32>(a,0x8fc)>=0) damage=field<U32>(a,0x8fc);
    auto origin=field<BoundFrame>(a,0x890).GetLocatorWs();
    ScopedTempAllocator temp("",0,"");
    auto candidates=new Candidate[total];
    U32 n=0;
    for(U32 i=0;i<count(p);i++) {
        auto def=eligible(i);
        if(!def) continue;
        float nearest=__FLT_MAX__;
        for(U32 j=0;j<field<U32>(def,8);j++) {
            auto body=sub_003bad0(field<void*>(p,0x210),field<const U32*>(def,0)[j]);
            float square=0;
            for(int k=0;k<3;k++) {
                float dx=field<float>(&origin,k*4)-(body?field<float>(body,k*4):0.f);
                square+=dx*dx;
            }
            float distance=square>=__FLT_MIN__?__builtin_sqrtf(square):0;
            if(distance<nearest) nearest=distance;
        }
        candidates[n]={I32(i),nearest};
        if(nearest<=field<float>(a,0x8f8)) n++;
    }
    qsort(candidates,n,sizeof(Candidate),sub_003b7a0);
    for(U32 i=0;i<n;i++) {
        for(I32 index=candidates[i].index;index!=-1 && damage;) {
            auto& node=pieces(p)[index];
            if(node.def) {
                U32 amount=node.health<damage?node.health:damage;
                auto& entry=out->m_entries[out->m_count++];
                entry.m_amount=amount;
                entry.m_piece=index;
                if(absorbs(node.def)) {
                    field<U8>(out,0xc)=1;
                    damage-=amount;
                }
            }
            index=node.parent;
        }
        if(out->m_count>=256) break;
    }
    return damage;
}

// @func 0x0003b7d0
void sub_003b7d0(NetCharacter* p,Unk_NetAttack* a,Unk_ArmorDamageList* out)
{
    if(!p || !out->m_count || slot<I32>(field<void*>(p,0x3e8),0x128,a->m_kind==2)==2) return;
    for(U32 i=0;i<out->m_count;i++) {
        auto& hit=out->m_entries[i];
        if(U32(hit.m_piece)>=count(p)) continue;
        auto& node=pieces(p)[hit.m_piece];
        if(!node.health || !hit.m_amount) continue;
        node.health-=node.health<U32(hit.m_amount)?node.health:U32(hit.m_amount);
        if(!node.health) {
            field<U32>(out,8)++;
            if(absorbs(node.def)) field<U8>(out,0xd)=1;
            slot<void>(p,0x8d8,a,hit.m_piece,1);
        } else slot<void>(p,0x8e0,a,hit.m_piece,1);
    }
}

// @func 0x0003b910
void sub_003b910(Process* p,I32 index)
{
    if(!p || index==-1 || index>=I32(count(p)) || !pieces(p)) return;
    alignas(16) U8 storage[0x9c0];
    auto a=(Unk_NetAttack*)storage;
    sub_003c350(a,0);
    field<void* const*>(a,0)=g_1476240+2;
    sub_0a7b8e0((BoundFrame*)(storage+0x880));
    __builtin_memset(storage+0x8f0,0,0xc4);
    a->field_9b4&=~0x3ff;
    a->m_kind=0;
    field<U32>(a,0x8e0)=1;
    auto loc=field<BoundFrame>(p,0xd0).GetLocatorWs();
    __builtin_memcpy(storage+0xc0,&loc,16);
    slot<void>(field<void*>(p,0x3e8),0x120,storage+0xd0);
    pieces(p)[index].health=0;
    slot<void>(p,0x8d8,a,index,1);
    sub_003c7e0(a);
}

// @func 0x0003ba70
void sub_003ba70(Unk_NetAttack* a) {sub_003c7e0(a);}

// @func 0x0003ba80
void sub_003ba80() {} // ret

// @func 0x0003ba90
bool sub_003ba90(const Unk_NetArmorDef* def,U32 id)
{
    if(def && id)
        for(U32 i=0;i<def->m_numMeshes;i++) if(def->m_meshIds[i]==id) return true;
    return false;
}

// @func 0x0003bb40
I32 sub_003bb40(Character* p,U32 id)
{
    if(p && id)
        for(U32 i=0;i<count(p);i++) if(sub_003b240(pieces(p)[i].def,id)) return i;
    return -1;
}

// @func 0x0003bc50
I32 sub_003bc50(const Unk_NetArmorDef* def)
{
    float scale=def->m_meshScale;
    scale=!(scale<=1)?1:scale>=0?scale:0;
    return I32(__builtin_ceilf(def->m_maxHits*scale));
}

// @func 0x0003bbe0
I32 sub_003bbe0(const Unk_NetArmorDef* def)
{
    I32 n=def->m_numMeshes;
    return n>0?I32(__builtin_ceilf(float(sub_003bc50(def))/n)):0;
}

// @func 0x0003bc90
void sub_003bc90(Unk_NetAttack* a)
{
    sub_003c7e0(a);
    ::operator delete(a);
}

// @func 0x0003bcb0
Unk_NetAttack* sub_003bcb0(const Unk_NetAttack* a)
{
    U8* dst=(U8*)::operator new(0x9c0);
    sub_0032b70(dst,a);
    field<void* const*>(dst,0)=g_1476240+2;
    new(dst+0x880) BoundFrame(field<BoundFrame>(a,0x880));
    field<U32>(dst,0x8e0)=field<U32>(a,0x8e0);
    for(int i=0x8f0;i<0x9b0;i+=0x30) {
        field<U32>(dst,i)=field<U32>(a,i);
        __builtin_memcpy(dst+i+16,(const U8*)a+i+16,23);
    }
    __builtin_memcpy(dst+0x9b0,(const U8*)a+0x9b0,6);
    return (Unk_NetAttack*)dst;
}

// @func 0x0003be40
I32 sub_003be40(const Unk_NetAttack* a) {return field<I32>(a,0x9b0);}

// @func 0x0003be50
void* sub_003be50(Unk_NetAttack* a,I32 index)
{
    RECON_ASSERT(index>=0 && index<sub_003be40(a),"index >= 0 && index < m_numBloodEffects",
                 ".\\game/event-attack.h","GetBloodEffectByIndex",195);
    return (U8*)a+0x8f0+(I64)index*0x30;
}
