// t1ps4/src/game/interactable/push-object-physics-driven.cpp (TU 365).
// Supplemental TU 365 reconstruction by p5 and gp2. Path and name from the assert at 0x2e8a3a.
// Reconstructed by p5. Root lookup and child selection use the original TU helpers.
#include "unk/push-object-physics-driven-player.h"

// @func 0x002e89d0
void UpdatePlayerCollisionShape(PushObject* object)
{
    static const char file[] =
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object-physics-driven.cpp";
    if (!(object->m_flags & 0x08000000))
        return;
    auto* def = object->sub_02da720();
    RECON_ASSERT(def && def->field_c8, "pDef && pDef->m_needChangeCollisionShape",
                 file, "UpdatePlayerCollisionShape", 0x8f1);

    U8* base = reinterpret_cast<U8*>(object);
    auto* source = Unk_ProcessFromHandle(*reinterpret_cast<Unk_ProcessHandleRec**>(base + 0x680),
                                        *reinterpret_cast<U32*>(base + 0x688));
    auto* player = static_cast<NdGameObject*>(sub_049c950(source));
    if (!player)
        return;

    // 0x2e8ac8..0x2e8afa inlines sub_02e1220(false), including the missing-joint fallback.
    auto* body = object->sub_02e1220(false);
    U8* entity = *reinterpret_cast<U8**>(reinterpret_cast<U8*>(body) + 0x40);
    auto* list = *reinterpret_cast<Unk_HkShape**>(entity + 0x20);
    RECON_ASSERT(list->m_type == 8, "pShape->getType() == HK_SHAPE_LIST",
                 file, "UpdatePlayerCollisionShape", 0x8fa);
    if (!list)
        return;

    // The four locked bounds queries at 0x2e8bb0..0x2e8d10 are also emitted
    // out of line at 0x2e8620. Snapshot the root locator before that loop.
    Locator loc = body->m_loc;
    I32 index = object->sub_02e8620(player, list, &loc);
    if (index == -1)
        return;
    U8* children = *reinterpret_cast<U8**>(reinterpret_cast<U8*>(list) + 0x28);
    auto* shape = *reinterpret_cast<Unk_HkShape**>(children + (object->field_ce0 + index) * 0x20);
    RECON_ASSERT(shape && shape->m_type == 4,
                 "additionalShape && additionalShape->getType() == HK_SHAPE_CAPSULE",
                 file, "UpdatePlayerCollisionShape", 0x907);
    auto* capsule = reinterpret_cast<float*>(shape);
    __m128 a = _mm_loadu_ps(capsule + 8);
    __m128 b = _mm_loadu_ps(capsule + 12);
    float radius = capsule[6];
    __m128 q = loc.m_rot.m;
    Unk_Vec4 vertex0Ws = loc.m_pos.m + UnkQ_Rotate(q, a);
    Unk_Vec4 vertex1Ws = loc.m_pos.m + UnkQ_Rotate(q, b);
    RECON_ASSERT(vertex0Ws.m[1] < vertex1Ws.m[1], "vertex0Ws.Y() < vertex1Ws.Y()",
                 file, "UpdatePlayerCollisionShape", 0x91c);

    Unk_ProbeResult hit = {};
    hit.m_t = -1.f;
    Unk_ProbeFilter28 filter = {0x179a1a, 0, object->m_pHandle, object->field_8c, 0, 0};
    sub_0923d00("", 0, "");
    Unk_Vec4 ray = vertex1Ws.m - vertex0Ws.m;
    if (_SimpleProbe(&vertex0Ws, &ray, &hit, &filter, radius + .05f, false, 0, 0.f) >= 0.f)
        return;

    // Project the lower endpoint horizontally. The original unpack instructions
    // put the same offset in the Y and W lanes of both endpoint adjustments.
    __m128 horizontal = _mm_blend_ps(a, _mm_setzero_ps(), 2);
    __m128 normal = UnkV_NormalizeOr(horizontal, UnkV_Dot3(horizontal, horizontal), _mm_setzero_ps());
    __m128 radial = normal * _mm_set1_ps(radius);
    __m128 low = (a + radial) - _mm_setr_ps(0.f, radius - .05f, 0.f, radius - .05f);
    __m128 high = _mm_setr_ps(0.f, radius, 0.f, radius) + (radial + b);
    Unk_Vec4 end = loc.m_pos.m + UnkQ_Rotate(q, low);
    Unk_Vec4 start = loc.m_pos.m + UnkQ_Rotate(q, high);
    Unk_ProbeResult second = {};
    second.m_t = -1.f;
    sub_0923d00("", 0, "");
    Unk_Vec4 down = end.m - start.m;
    if (_SimpleProbe(&start, &down, &second, &filter, .05f, false, 0, 0.f) >= 0.f)
        return;
    object->ChangeCollisionShapesOnGrab(index);
}

// Additional push-object physics and contact functions reconstructed by gp2.
// The magnet update fields are inferred from the states written at 0x2e6c10.
#include "unk/interaction-math.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/facts.h"
#include "unk/game-player.h"

using namespace Unk_Interaction;
extern "C" float powf(float,float);
extern "C" float acosf(float);
void sub_084b110(I32,StringId32,bool,float,float);
Character* GetPlayer(I32);
void sub_0becb40(void**,void*);
extern U8 g_1565d90[];
class ConversationHandle;
extern ConversationHandle g_16207d0;
void sub_0016fc0(void*,U32,const FactDictionary*,const ConversationHandle*,void*);
namespace {
I32 pushTick(PushObject* p) { return at<I32>(ptr(p,0xb0),0x10); }
float norm3(V v) { return x(UnkV_SafeSqrt(UnkV_Dot3(v,v))); }
Unk_BoxedValue pushKey(U32 key)
{
    Unk_BoxedValue v={};
    v.m_value=key;
    v.m_type=3;
    return v;
}
}

// @func 0x002e25a0
void sub_02e25a0(PushObject* o,U32 mode,const Unk_Vec4* front,const Unk_Vec4* step,
                 float phase,float turn,float dt)
{
    if (at<U32>(o,0x4a8)!=1 || (o->m_flags&0x800)) return;
    if (!(o->m_flags&0x80000000)) {
        if (auto* body=o->sub_02e1220(false)) {
            sub_090ab60(body);
            o->m_flags|=0x80000000;
        }
    }
    bool moving=norm3(flat(step->m))>.01f;
    if (moving) {
        Unk_Vec4 raw=unit(step->m,up()),dir=raw;
        if ((o->m_flags&0x100) && !o->sub_02de660(&raw,&dir)) return;
        world(o);
        float push=o->sub_02e2330(mode,dot(front->m,dir.m)>=0,phase);
        if (push>0) o->sub_02e2ad0(&dir,push,dt,at<I32>(o->sub_02da720(),0x20));
        if (o->m_flags&0x100) {
            float d=x(_mm_min_ss(_mm_max_ss(splat(dot(front->m,dir.m)),splat(-1)),splat(1)));
            float angular=acosf(fabsf(d))*at<float>(g_15f5110,0x274);
            if (angular>0) {
                float sign=d>0 ? 1.f : -1.f;
                o->sub_02e3270(y(cross(front->m,dir.m))>0 ? sign : -sign,angular,dt);
            }
        }
    }
    bool turning=fabsf(turn)>.01f;
    bool damp=false;
    if (turning && !(o->m_flags&0x100)) {
        float speed=o->sub_02e23e0(moving,mode,phase);
        if (speed>0) o->sub_02e3270(turn,speed,dt);
    } else if (moving && fabsf(dot(unit(step->m,up()),front->m))>=.707f) {
        bool flag=o->vf_550();
        damp=mode-1<=1 && !flag && !(o->m_flags&0x100);
    }
    o->sub_02e34a0(damp,true);
    if (mode==1 && (moving || turning) && (o->field_4c4-=GetProcessDeltaTime())<0)
        o->sub_02e3700();
}

// @func 0x002e3700
void PushObject::sub_02e3700()
{
    at<float>(this,0x4c0)=pushTick(this)/300.f;
    auto* def=sub_02de460();
    sub_02e1e10(def[3],def[4]);
    sub_02e43f0();
    def=sub_02de460();
    field_4c4=sub_0104ae0(def[1],def[2]);
    // Q14: resolve the handle by reference to test the record before reading its ID.
    if (!vf_550())
        sub_049c950(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(this, 0x680)));
}

void operator delete(void*) noexcept;
// @func 0x002e94b0 sym=_ZN15Unk_PushContactD0Ev
// @func 0x002e94a0 sym=_ZN15Unk_PushContactD1Ev
Unk_PushContact::~Unk_PushContact() {}

// @func 0x002e4540
void Unk_PushContact::OnAddContact(RigidBody* body,void*,Unk_HkRigidBody* other,void* event)
{
    if (!resolve(body,0x88)) return;
    auto* obj=(PushObject*)resolve(body,0x88);
    V point=at<V>(ptr(ptr(event,0),0x20));
    if (!other || (at<U64>(other,0x18)&3)!=1) return;
    auto* target=sub_0904fa0(other);
    if (!target) return;
    if (pushTick(obj)-at<I32>(obj,0xd14)>=301) {
        if (auto* player=sub_049c950(resolve(obj,0x680))) {
            sub_084b110(at<I32>(player,0x27d4),0xaf717fc0,false,1,-1);
            at<I32>(obj,0xd14)=pushTick(obj);
        }
    }
    auto* who=resolve(target,0x88);
    if (!who || !sub_07dcc00(who)) return;
    auto* data=ptr(sub_07dcc00(who),0x18);
    U32 count=at<U16>(ptr(data,0x28),12);
    U32 closest=0;
    float best=3.402823466e38f;
    const char* file="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object-physics-driven.cpp";
    for (U32 i=0;i<count;++i) {
        U32 joint=at<U32>(ptr(ptr(data,0x18),0x38),16*i);
        U32 index=sub_07e00e0(who,joint);
        auto* loc=sub_09f6a80((const Unk_AnimDataSub28*)((U8*)data+0x28),index);
        RECON_ASSERT(joint,"jointId != INVALID_STRING_ID",file,"OnAddContact",1190);
        auto finite=[](V v) {
            V mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
            return !_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask));
        };
        RECON_ASSERT(finite(_mm_shuffle_ps(loc[0].m,loc[0].m,0xa4)) && finite(loc[1].m),
                     "IsFinite(jointLoc)",file,"OnAddContact",1191);
        V delta=loc[0].m-point;
        float d=dot(delta,delta);
        if (d<best) { best=d; closest=joint; }
    }
    if ((obj->m_flags&0x80) && pushTick(obj)-at<I32>(obj,0x6bc)<=299) {
        at<U32>(obj,0x6c0)=at<U32>(obj->sub_02da720(),0x70);
        obj->m_flags&=~0x80;
    }
    if (at<I32>(obj,0x4a8)==2) {
        obj->m_flags&=~0xc0;
        at<I32>(obj,0x4a8)=0;
        at<float>(obj,0x6b0)=at<float>(obj,0x6b4)=-1;
        at<float>(obj,0x6b8)=-2;
        at<V>(obj,0x6d0)=zero();
        auto* hk=at<U8*>(obj->sub_02e1220(false),0x40);
        auto* def=obj->sub_02da720();
        if (def && at<float>(def,0x3c)>0) {
            float value=at<float>(def,0x3c);
            sub_0e34c00(hk+0x21a,&value);
        }
    }
    if (closest) {
        auto a=pushKey(at<U32>(obj,0xa8)),b=pushKey(at<U32>(who,0xa8)),d=pushKey(closest);
        Unk_BoxedValue c={};
        c.m_type=10;
        sub_0becb40(&at<void*>(&c),&point);
        sub_0777390(&g_1642b90,0x10efea32,&a,&b,&c,&d);
    }
}

// @func 0x002e4d00
void PushObject::sub_02e4d00()
{
    if (!(m_flags&0x10000)) return;
    if (field_210) sub_091e340((Unk_CompositeBodyData*)field_210,0x19d64d2a);
    float dt=GetProcessDeltaTime();
    auto* def=sub_02de490();
    if (!def) return;
    auto* a=&at<Unk_Vec4>(this,0x700);
    auto* b=&at<Unk_Vec4>(this,0x710);
    I32& state=at<I32>(this,0x6fc);
    if (at<U32>(this,0x748)==1) {
        if (state==1) UpdateMagnetRotate(def,a,b,dt);
        else if (state==2) sub_02e5740(def,a,b,dt);
    } else {
        Locator target(zero(),identity());
        sub_02e5c10(a,b,&target);
        if (state==3) sub_02e63c0();
        else if (state==4) sub_02e6490(def);
    }
}

// @func 0x002e5740
void PushObject::sub_02e5740(const void* def,const Unk_Vec4* point,const Unk_Vec4* normal,float dt)
{
    V pos=world(this).m_pos.m;
    bool push=true;
    if (IsPlatformAligned(&at<Unk_Vec4>(this,0x710),at<float>(def,0x24)) && at<U8>(this,0x7a0)) {
        for (int i=0;i<4;++i) {
            if (!at<U8>(this,0x950+i) || dot(normal->m,at<V>(this,0x9a0+16*i))>=-.9f) continue;
            if (norm3(at<V>(this,0x960+16*i)-at<V>(this,0x890+16*i))<.1f) { push=false; break; }
        }
    }
    if (push) sub_02e2ad0(normal,at<float>(def,12),dt,3);
    V dir=(point->m+normal->m)-point->m;
    V delta=pos-point->m;
    V sq=UnkV_Dot3(dir,dir);
    V closest=delta;
    if (x(sq)>=1.1920929e-7f) {
        delta-=dir*(UnkV_Dot3(delta,dir)*UnkV_RecipNR(sq));
        closest=pos-delta;
    }
    float distance=norm3(delta);
    if (distance>.1f) {
        Unk_Vec4 correction=unit(flat(closest-pos));
        sub_02e2ad0(&correction,at<float>(def,16),dt,3);
    }
    float elapsed=(at<float>(this,0x720)+=dt);
    if ((m_flags&0x20000) && (elapsed>at<float>(def,0x2c) || (!push && distance<at<float>(def,0x28)))) {
        auto key=pushKey(at<U32>(this,0xa8));
        Unk_BoxedValue nil={};
        sub_0777390(&g_1642b90,0x15d0128a,&key,&nil,&nil,&nil);
        if (m_flags&0x10000) {
            m_flags&=~0x30000;
            for (int i=0;i<9;++i) at<U32>(this,0x6fc+4*i)=0;
            at<U32>(this,0x724)=0;
        }
        sub_02dd900();
        sub_02dca30();
    }
}

// @func 0x002e6490
void PushObject::sub_02e6490(const void* def)
{
    float duration=at<float>(def,0x34);
    I32 ticks=pushTick(this)-at<I32>(this,0x790);
    auto& end=at<Locator>(this,0x770);
    if (ticks<I32(300*duration)) {
        auto& start=at<Locator>(this,0x750);
        float t=powf((ticks/300.f)/duration,at<float>(def,0x38));
        V factor=splat(x(_mm_min_ss(_mm_max_ss(splat(t),zero()),splat(1))));
        V pos=start.m_pos.m+(end.m_pos.m-start.m_pos.m)*factor;
        auto rot=sub_0cd19b0(start.m_rot,end.m_rot,factor);
        sub_07cdd90(Locator(pos,rot.m));
        return;
    }
    sub_07cdd90(end);
    at<U32>(this,0x6fc)=5;
    auto* root=sub_02e1220(false);
    if (auto* fx=ptr(root,0x48)) {
        sub_08e4320();
        float speed=norm3(at<V>(this,0x230));
        float impulse=sub_0a6ca20(root)*speed;
        Unk_Vec4 a=at<V>(this,0x700),b=a;
        sub_0933300(fx,&a,&b,0,nullptr,false,impulse);
        if (GetPlayer(0)) sub_084b110(at<I32>(GetPlayer(0),0x27d4),0xaf717fc0,false,1,-1);
        sub_08e43c0();
    }
}

// @func 0x002e6740
bool PushObject::sub_02e6740(Unk_Vec4* a,Unk_Vec4* b,bool test,U32 key)
{
    auto* who=resolve(this,0x680);
    U32 old=at<U32>(this,0x724);
    if (!who || (old && old!=key) || (m_flags&0x800)) return false;
    auto* player=sub_049c950(who);
    if (!player) return false;
    V center=world(this).m_pos.m;
    V toPlayer=unit(world(player).m_pos.m-center);
    if (dot(toPlayer,b->m)>.707f) return false;
    if (!test) return true;
    if (!at<U8>(this,0x7a0)) return false;
    if (!at<U32>(sub_02de490(),4)) {
        for (int i=0;i<4;++i) {
            V axis=at<V>(this,0x910+16*i);
            if (dot(toPlayer,axis)<.8f) continue;
            Locator loc(zero(),identity());
            if (!sub_02e5c10(a,b,&loc)) continue;
            Unk_Vec4 start=_mm_setr_ps(0,.25f,0,.25f)+loc.m_pos.m;
            V end=start.m+axis*splat(4);
            alignas(16) U8 result[0x60]={},filter[0x30]={};
            at<float>(result,0x28)=-1;
            at<U64>(filter)=0x10001a;
            at<void*>(filter,16)=m_pHandle;
            at<U32>(filter,24)=field_8c;
            sub_0923d00("",0,"");
            Unk_Vec4 direction=end-start.m;
            if (_SimpleProbe(&start,&direction,result,filter,.1f,false,0,0)>=0) return false;
        }
    }
    for (int i=0;i<4;++i)
        if (at<U8>(this,0x950+i) && dot(b->m,at<V>(this,0x9a0+16*i))<-.9f) return true;
    return false;
}

// @func 0x002e6c10
void PushObject::vf_528(U64 arg1,U64 arg2,U64 flag,U64 id)
{
    auto* a=(Unk_Vec4*)arg1;
    auto* b=(Unk_Vec4*)arg2;
    if (!sub_02e6740(a,b,!U8(flag),U32(id))) return;
    auto* def=sub_02de490();
    auto* pos=&at<Unk_Vec4>(this,0x700);
    auto* norm=&at<Unk_Vec4>(this,0x710);
    *pos=*a;
    *norm=*b;
    at<float>(this,0x720)=0;
    m_flags=(m_flags&~0x20000)|(U32(U8(flag))<<17);
    at<U32>(this,0x724)=U32(id);
    U32 kind=at<U32>(this,0x748)=at<U32>(def,4);
    if (!kind) {
        at<U32>(this,0x6fc)=3;
        Locator target(zero(),identity());
        sub_02e5c10(pos,norm,&target);
        at<Locator>(this,0x750)=world(this);
        at<Locator>(this,0x770)=target;
        m_flags|=0x2000000;
    } else if (kind==1) at<U32>(this,0x6fc)=1;
    m_flags|=0x10000;
    if (auto* who=resolve(this,0x680)) {
        FactEntry entries[16];
        FactDictionary facts={entries,16,0};
        FactEntry actor(0xb01c028e,pushKey(at<U32>(who,0xa8)));
        sub_0007480(&facts,&actor);
        FactEntry object(0xe78389b9,pushKey(at<U32>(this,0xa8)));
        sub_0007480(&facts,&object);
        sub_0016fc0(g_1565d90,0x9eb066fc,&facts,&g_16207d0,nullptr);
    }
}

// @func 0x002e7010
void PushObject::sub_02e7010(Unk_Vec4* a,Unk_Vec4* b)
{
    if (at<U32>(this,0x6fc)-3<2) return;
    if (!sub_02e6740(a,b,true,at<U32>(this,0x724)) || !(m_flags&0x10000)) return;
    // Q14: keep b across the first store and use the permuted pair first in the dot sum.
    const V direction = b->m;
    if (x(UnkV_Dot3P(direction, at<V>(this,0x710))) < .9f) return;
    at<V>(this,0x700)=a->m;
    at<V>(this,0x710)=direction;
}

// @func 0x002e9220
void PushObject::sub_02e9220() {} // bare ret
