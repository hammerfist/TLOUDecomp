// TU 514. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0514-more.h"
#include "unk/game-net.h"
#include "unk/player-nav-packs.h"
#include "unk/player-nav-records.h"
#include "unk/player-nav-character.h"
#include "unk/behavior-params.h"
#include <string.h>
using namespace NavPackDetail;
extern float g_1520270,g_1520274,g_1520278;
extern bool g_15e19d4;

namespace {
struct PlayerPacks : Unk_14bbd98 {
    U32 packs[10], selected;
    Unk_ReachablePolysResults* results;
    bool pending;
};
static_assert(sizeof(PlayerPacks)==0x48,"player pack cache");
inline U16 packCoordinate(float value)
{
    union { float f; U32 u; } v = {value};
    U32 exp = (v.u>>23)&255;
    U32 magnitude = exp<=112 ? 0 : exp>142 ? 0x7c00 : ((v.u>>13)+0x4000)&0x7fff;
    return ((v.u>>16)&0x8000) | magnitude;
}
}

// @func 0x0004f0660
Unk_Vec4 sub_04f0660(const Unk_Vec4& sphere, Unk_ActionPack* pack)
{
    bool restore = (at<U8>(pack,0xb4)&0x12)==2;
    pack->vf_d8();
    auto point = sub_0878610(pack,Unk_Vec4(_mm_set1_ps(g_1520274)));
    if (restore) pack->vf_d0();
    // The distances stay splatted vectors and the nearer one is taken with vminps [V 0x4f07e0].
    // Q14: swapped-pair dot forms (vaddps operand order, 0x4f06f5/0x4f0794).
    auto d = _mm_sub_ps(point.m,sphere.m);
    __m128 distance = UnkV_SafeSqrt(UnkV_Dot3P(d,d));
    if (at<U32>(pack,0xc4)<=3) {
        __m128 scale = _mm_set1_ps(g_1520278);   // broadcast before the call [V 0x4f0755]
        auto dir = sub_0898e60(pack);
        auto e = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(scale,dir.m),point.m),sphere.m);
        distance = _mm_min_ps(distance,UnkV_SafeSqrt(UnkV_Dot3P(e,e)));
    }
    auto radius = _mm_max_ps(UnkV_Splat3(sphere.m),_mm_set1_ps(g_1520270));
    return Unk_Vec4(_mm_sub_ps(radius,distance));
}

// @func 0x0004f0820
Unk_14bbd98* sub_04f0820()
{
    auto* self = new PlayerPacks;
    for (auto& h : self->packs) h = ~0u;
    self->selected = ~0u;
    return self;
}

// @func 0x0004f0870
Process* sub_04f0870(Unk_ActionPack* pack)
{
    if ((at<U8>(pack,0xb4)&0x12)!=2) return nullptr;
    Process* players[16];
    int count = sub_037dc60(players,16);
    Process* best = nullptr;
    float score = 0.f;
    for (int i=0; i<count; ++i) {
        Process* p = players[i];
        if (!p) continue;
        auto sphere = at<Unk_Vec4>(sub_0acf4e0(sub_07e0050(p)),0);
        auto d = sub_04f0660(sphere,pack);
        if (d.m[0]>=score) {
            score = d.m[0];
            best = p;
        }
    }
    return best;
}

// @func 0x0004f0af0
void Unk_14bbd98::vf_00()
{
    auto* s = static_cast<PlayerPacks*>(this);

    s->results = new Unk_ReachablePolysResults;
    memset(s->results,0,sizeof(*s->results));
    s->pending = false;
}

// @func 0x0004f0b60
void Unk_14bbd98::vf_08(PlayerBase* player)
{
    auto* s = static_cast<PlayerPacks*>(this);

    vf_18();
    if (s->results) {
        sub_0899400(s->results);
        delete s->results;
        s->results = nullptr;
    }
}

// @func 0x0004f0ba0
void Unk_14bbd98::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto* s = static_cast<PlayerPacks*>(this);

    uintptr_t p = uintptr_t(s->results);
    if (p && p>=lo && p<hi) s->results = reinterpret_cast<Unk_ReachablePolysResults*>(p+delta);
}

// @func 0x0004f0bc0
void Unk_14bbd98::vf_18()
{
    auto* s = static_cast<PlayerPacks*>(this);

    for (int i = 0; i < 10; ++i) {
        if (auto* pack = static_cast<Unk_ActionPack*>(sub_0898540(&s->packs[i]))) pack->vf_d8();
        // Q14: copy the empty handle from the temporary after releasing each pack.
        s->packs[i] = Unk_ApHandle(nullptr).m_value;
    }
}

// @func 0x0004f0c20
void Unk_14bbd98::vf_20(PlayerBase* player)
{
    auto* s = static_cast<PlayerPacks*>(this);

    auto pos = player->m_boundFrame.GetLocatorWs().m_pos;
    vf_18();
    void* state = at<void*>(player,0x260);
    if (!state) return;
    Unk_Vec4 velocity(_mm_setzero_ps());
    if (!sub_0bebb00(at<const void*>(player,0x38),0xa5a63e9b) || !sub_04ad670(player))
        velocity = at<Unk_Vec4 (*)(PlayerBase*)>(at<void*>(player,0),0x660)(player);
    at<float>(state,0x28) = .3f;
    at<float>(state,0x2c) = velocity.m[0];
    at<float>(state,0x30) = velocity.m[2];
    auto& mesh = at<Unk_NavMeshHandle>(state,0x10);
    if (g_15e19d4 && (at<U8>(player,0x144)&2)) {
        sub_08990b0(&mesh,nullptr);
        return;
    }
    Unk_FindNavMeshParams q = {};
    q.m_pos = pos;
    q.m_radius = .3f;
    q.m_yThreshold = 1.f;
    q.m_bindSpawnerId = g_1133080;
    sub_089a6e0(g_1520860,&q);
    sub_08990b0(&mesh,(at<U8>(player,0x2f0)&0x20) ? q.m_pMesh : nullptr);
    if (q.m_pMesh) {
        auto local = UnkQ_InvRotate(at<__m128>(q.m_pMesh,0x90),_mm_sub_ps(pos.m,at<__m128>(q.m_pMesh,0x80)));
        for (int i=0; i<3; ++i) at<U16>(state,i*2) = packCoordinate(local[i]);
    }
    if (q.m_pPoly) {
        U8& flags = at<U8>(state,0x24);
        flags = (flags&~0x40) | (at<U8>(q.m_pPoly,0x61)&0x40);
    }
    at<NavPolyHandle>(player,0x6b8) = NavPolyHandle(q.m_pPoly);
    if (q.m_pPoly) {
        at<NavPolyHandle>(player,0x6c0) = NavPolyHandle(q.m_pPoly);
        at<I32>(player,0x6c8) = frame(player);
    }
    if (s->pending) sub_0899400(s->results);
    auto sphere = at<Unk_Vec4>(sub_0acf4e0(sub_07e0050(player)),0);
    U32 count = 0;
    if (at<U8>(s->results,0x6014)) {
        for (U32 i=0; i<s->results->m_count; ++i) {
            auto* poly = sub_08991d0(reinterpret_cast<NavPolyHandle*>(&s->results->m_polys[i]));
            if (!poly) continue;
            for (auto* pack = at<Unk_ActionPack*>(poly,0x50); pack; pack = at<Unk_ActionPack*>(pack,0x98)) {
                U32 type = at<U32>(pack,8);
                bool accept = type==0xac710203;
                if (type==Unk_ActionPack::kTraversalActionPack)
                    accept = !(at<U16>(pack,0x1a4)&2) && sub_0892740(pack,pos);
                if (type==Unk_ActionPack::kCoverActionPack)
                    accept = sub_04f0660(sphere,pack).m[0]>=0.f;
                if (accept) {
                    pack->vf_d0();
                    // The limit is checked after this store, per polygon (0x4f12a0).
                    sub_0898520(&at<U32>(s,8+4*count++),pack);
                }
                if (count>=10) break;
            }
        }
    }
    Unk_ReachablePolysParams params = {};
    params.field_00 = pos;
    params.m_radius = sphere.m[3];
    params.m_yThreshold = 10.f;
    params.field_18 = 1000.f;
    Unk_NavMeshHandle current;
    sub_08990b0(&current,sub_08990d0(&mesh));
    params.field_20[0] = current.m_id;
    params.field_38 = ~0u;
    params.field_3c = 1;
    params.field_44 = 0xffbbbbbb;
    BeginFindReachableNavPolys(params,"",0,"",s->results);
    s->pending = true;
    if (auto* quad = at<Unk_NavQuad906*>(player,0x6d8)) {
        auto* m = sub_08990d0(&mesh);
        // Both input vectors are zeroed at 0x4f13a5. The generated quad collapses.
        Unk_Vec4 points[4];
        for (auto& p : points) p.m = _mm_setzero_ps();
        sub_08990b0(&quad->mesh,m);
        for (int i=0; i<3; ++i) {
            U16 h = at<U16>(state,i*2);
            at<U16>(quad,i*2) = (h&0x7fff)>0x7bff ? (h&0x8000)|0x7c00 : h;
        }
        sub_08a8d20(quad,points);
    }
}

// @func 0x0004f1650
void sub_04f1650(Unk_14bbd98* self, PlayerBase* player, Unk_ActionPack* pack)
{
    // Q14: a null pack skips both the virtual call and the handle update (je to the epilogue).
    if (!pack)
        return;
    pack->vf_d8();
    static_cast<PlayerPacks*>(self)->selected = Unk_ApHandle(pack).m_value;
}

// @func 0x0004f1690
void sub_04f1690(Unk_14bbd98* self)
{
    // Q14: construct a temporary handle before copying its word into the selected slot.
    static_cast<PlayerPacks*>(self)->selected = Unk_ApHandle(nullptr).m_value;
}
