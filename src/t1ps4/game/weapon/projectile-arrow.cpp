// projectile-arrow.cpp (TU 666, 0x68bcf0..0x693329, 41 functions).
// Reconstructed by gp6. Original path via OnCollision. ProjectileArrow [V 0x692de0].
// Layout [V] factory, ray callback, skinning loops. Field names and helper signatures [I].
#include "unk/weapon-projectile-effects.h"
#include "unk/foreground.h"
#include "unk/startup.h"
#include "unk/anim-layer.h"

using namespace Unk_Projectile;
#define ARROW_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-arrow.cpp"
extern U8 g_15dfea8[], g_1575760[];
Clock* sub_0a74fc0();
RigidBody* sub_091e200(void*, I32);
void sub_0929c00(Unk_HkRigidBody*, const void*, const Unk_Vec4*);
void* sub_07dea90(Process*);
Process* sub_0a80210(Process*, U32);
bool sub_0418770(void*);
void sub_041ea00(NdGameObject*);
bool sub_0a053b0(void*, void*, U32);

struct Unk_ArrowSkin {
    bool valid;
    float u, v;
    Unk_Vec4 xyz[3];
    U16 vertex[3];
    void* weights;
    Unk_FgInstance* instance;
    Locator offset;
};
struct Unk_ArrowMatrix { __m128 axis[4]; };
struct Unk_ArrowRecord { Unk_ProcessHandle process; I32 created; };
struct Unk_ArrowBinding : Unk_ArrowRecord {
    Unk_ArrowSkin skin;
    Unk_ProcessHandle owner;
    I32 index;
};
static_assert(sizeof(Unk_ArrowBinding) == 0xc0, "bound list stride");

class ProjectileArrow : public ProjectileProcess {
public:
    ~ProjectileArrow();
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_260() override;
    void UpdateMovement(float) override;
    void vf_688(Unk_Vec4) override;
    void sub_068d580();
    void sub_068e280();
    void sub_068e8e0();
    NdGameObject* OnCollision(bool, Unk_FgInstance*);
    void sub_0690530();
    NdGameObject* sub_06905f0(BoundFrame*);
    void UpdateMovementWithCollision();
    void SendAttackEvent(RigidBody*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*);
    bool sub_06921c0(U64);
    void sub_06921e0();
    void sub_0692460(void*);
    Unk_Vec4 sub_06925d0();
    void sub_0692680(float);
    Unk_CastJob* job() { return (Unk_CastJob*)jobMem; }
    U8 remote;
    U8 pad_cf1[15];
    Unk_Vec4 dir;
    BoundFrame frame;
    I32 created = 0;
    U8 pad_d74[12];
    Unk_Vec4 end;
    float field_d90;
    U8 field_d94;
    U8 pad_d95[11];
    Unk_Vec4 from, prev;
    U8 jobMem[0xd0];
    float delay;
    U8 field_e94, field_e95;
    I32 state;
    U8 field_e9c, missed;
    Unk_FgInstance* instance;
    Unk_ArrowSkin skin;
    Unk_Vec4 hitPos;
    ProjectileArrow() { sub_0935bc0(job()); skin.valid = false; }
};
static_assert(offsetof(ProjectileArrow, jobMem) == 0xdc0, "cast job");
static_assert(offsetof(ProjectileArrow, skin) == 0xeb0, "skin");
static_assert(sizeof(ProjectileArrow) == 0xf40, "factory");

class Unk_14ce140 : public Unk_14d3658 {
public:
    Unk_14ce140(bool a, bool b) : Unk_14d3658(a,b) {}
    ~Unk_14ce140();
    bool vf_20(const Unk_CastHit*) override;
};
Unk_TypeRecord g_160f460;
U32 g_160ea90;
Unk_ProcessHandle g_160eaa0[10];
Unk_ArrowRecord g_160eb40[15];
Unk_ArrowBinding g_160ecb0[10];
Unk_ProcessHandle g_160f430[3];

static __m128 normalized(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v,v), fallback);
}
static __m128 cross3(__m128 a, __m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9) - b*_mm_permute_ps(a,9),9);
}
static __m128 forward(const Locator& loc)
{
    return UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0,0,1,0));
}
Locator sub_068c100(Unk_ArrowSkin*, const __m128*, const Unk_ArrowMatrix*);
Unk_ArrowMatrix sub_068c6d0(Unk_ArrowSkin*, U32, const __m128*, const Unk_ArrowMatrix*);
void sub_068d2b0(Unk_ArrowBinding*);
void OnRayCastResultsReady(void*, void*);


// @func 0x0068bcf0
void sub_068bcf0(Unk_ArrowSkin* s, void* result, Unk_FgInstance* instance)
{
    auto hit = at<void*>(result, 0x40);
    s->u = at<float>(hit, 0x18);
    s->v = at<float>(hit, 0x1c);
    auto mesh = at<void*>(result, 0x18);
    if (!mesh) {
        s->valid = false;
        return;
    }
    auto index = at<void*>(mesh, 0x10);
    auto indices = (U16*)(at<U64>(index, 0) & 0xfffffffffffULL) + 3*at<U32>(hit, 0x10);
    auto streams = at<U8*>(mesh, 0x20);
    const float* positions = nullptr;
    U32 stride = 0;
    for (U32 i = 0; i < at<U32>(mesh, 8) && !positions; ++i) {
        auto stream = streams + i*0x30;
        U32 desc = at<U32>(stream, 0);
        for (U32 j = 0; j < (desc&7); ++j) {
            if (stream[16+4*j] == 0 && stream[19+4*j] == 6) {
                positions = at<const float*>(stream, 8);
                stride = (desc >> 6) & 1023;
                if (positions)
                    break;
            }
        }
    }
    if (!positions) {
        s->valid = false;
        return;
    }
    for (int i = 0; i < 3; ++i) {
        // All three skin weights use the first index (0x68be90..0x68be9c).
        s->vertex[i] = indices[0];
        auto p = positions + stride*indices[i];
        s->xyz[i].m = _mm_setr_ps(p[0],p[1],p[2],p[2]);
    }
    s->weights = at<void*>(at<void*>(mesh, 0x320), 0x60);
    auto obj = at<void*>(result, 0x10);
    auto anim = at<void*>(obj, 0xe8);
    if (!anim || !at<void*>(anim, 0x30)) {
        s->valid = false;
        return;
    }
    auto frame = sub_068c100(s, at<__m128*>(anim, 0x30), &at<Unk_ArrowMatrix>(obj, 0x10));
    auto f = forward(frame);
    auto target = at<Unk_Vec4>(result, 0x30).m;
    float dot = UnkV_Dot3(f,target)[0];
    auto q = _mm_setr_ps(0,0,0,1);
    if (dot < .999999f) {
        auto axis = cross3(f,target);
        float len = length(axis);
        if (len > 1e-5f) {
            q = axis * _mm_set1_ps((__builtin_sqrtf(__builtin_fmaxf(0,.5f-.5f*dot))/len));
            q[3] = __builtin_sqrtf(__builtin_fmaxf(0,.5f+.5f*dot));
        } else if (dot < 0) {
            q = _mm_setr_ps(0,1,0,0);
        }
    }
    s->offset.m_pos = at<Unk_Vec4>(result, 0x20);
    s->offset.m_rot.m = UnkQ_Mul(q,frame.m_rot.m);
    s->instance = instance;
    s->valid = true;
}

// @func 0x0068c100
Locator sub_068c100(Unk_ArrowSkin* s, const __m128* palette, const Unk_ArrowMatrix* world)
{
    __m128 p[3];
    for (int i = 0; i < 3; ++i) {
        auto mat = sub_068c6d0(s,i,palette,world);
        auto v = s->xyz[i].m;
        p[i] = mat.axis[0]*_mm_set1_ps(v[0]) + mat.axis[1]*_mm_set1_ps(v[1]) + mat.axis[2]*_mm_set1_ps(v[2]) + mat.axis[3];
    }
    auto pos = p[0]*_mm_set1_ps((1-s->u-s->v)) + p[1]*_mm_set1_ps(s->u) + p[2]*_mm_set1_ps(s->v);
    Unk_Vec4 edge(normalized(p[1]-p[0], _mm_setr_ps(1,0,0,0)));
    Unk_Vec4 norm(normalized(cross3(edge.m, p[2]-p[0]), _mm_setr_ps(0,1,0,0)));
    return Locator(pos, sub_0c6e230(norm, edge, true).m);
}

// @func 0x0068c4a0
void sub_068c4a0(Unk_ArrowSkin* s, const Locator* loc)
{
    auto q = s->offset.m_rot.m;
    s->offset.m_pos.m = UnkQ_InvRotate(q, loc->m_pos.m - s->offset.m_pos.m);
    s->offset.m_rot.m = UnkQ_Mul(UnkQ_Conj(q), loc->m_rot.m);
}

// @func 0x0068c580
bool sub_068c580(Unk_ArrowSkin* s)
{
    return s->valid && at<void*>(sub_0afb7f0(s->instance), 0x110);
}

// @func 0x0068c5b0
void sub_068c5b0(Unk_ArrowSkin* s, Locator* out)
{
    auto palette = at<__m128*>(sub_0afb7f0(s->instance), 0x110);
    auto world = &at<Unk_ArrowMatrix>(sub_0afb7f0(s->instance), 0x10);
    auto loc = sub_068c100(s, palette, world);
    out->m_pos.m = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, s->offset.m_pos.m);
    out->m_rot.m = UnkQ_Mul(loc.m_rot.m, s->offset.m_rot.m);
}

// @func 0x0068c6d0
Unk_ArrowMatrix sub_068c6d0(Unk_ArrowSkin* s, U32 i, const __m128* palette, const Unk_ArrowMatrix* world)
{
    auto w = s->weights;
    U16 v = s->vertex[i];
    I32 n = at<I16*>(w, 8)[v];
    U32 start = at<U16*>(w, 0x10)[v];
    __m128 row[3]{};
    for (I32 j = 0; j < n; ++j) {
        I32 bone = at<I16*>(w, 0x18)[start+j];
        float weight = at<float*>(w, 0x20)[start+j];
        for (int k = 0; k < 3; ++k)
            row[k] += palette[3*bone+k]*_mm_set1_ps(weight);
    }
    Unk_ArrowMatrix out;
    for (int k = 0; k < 4; ++k)
        out.axis[k] = world->axis[0]*_mm_set1_ps(row[0][k]) + world->axis[1]*_mm_set1_ps(row[1][k]) + world->axis[2]*_mm_set1_ps(row[2][k]);
    out.axis[3] += world->axis[3];
    return out;
}
static void kill(Unk_ProcessHandle h) { sub_0a7f5c0(h.m_pRec, h.m_id); }

// @func 0x0068c870
void sub_068c870(Process* p)
{
    I32 oldest = at<I32>(sub_0a74fc0(),0x10);
    int slot = 0;
    for (int i = 0; i < 10; ++i) {
        auto arrow = (ProjectileArrow*)resolve(g_160eaa0[i]);
        if (!arrow) {
            g_160eaa0[i] = handle(p);
            return;
        }
        if (arrow->created < oldest) {
            oldest = arrow->created;
            slot = i;
        }
    }
    kill(g_160eaa0[slot]);
    g_160eaa0[slot] = handle(p);
}

template<class T, int N>
static T* vacant(T (&list)[N])
{
    I32 oldest = at<I32>(sub_0a74fc0(),0x10);
    int slot = 0;
    bool foundArrow = false;
    for (int i = 0; i < N; ++i) {
        auto p = resolve(list[i].process);
        if (!p)
            return list+i;
        bool arrow = Unk_TypeRecordIsA(p->field_38, &g_160f460);
        if ((arrow && !foundArrow) || (list[i].created < oldest && (arrow || !foundArrow))) {
            slot = i;
            oldest = list[i].created;
            foundArrow = arrow;
        }
    }
    kill(list[slot].process);
    return list+slot;
}

// @func 0x0068c9b0
void sub_068c9b0(Process* p)
{
    auto r = vacant(g_160eb40);
    r->process = handle(p);
    r->created = at<I32>(p->field_b0,0x10);
}

// @func 0x0068cb80
Unk_ArrowBinding* sub_068cb80()
{
    return vacant(g_160ecb0);
}

// @func 0x0068ccf0
void sub_068ccf0(ProjectileArrow* p)
{
    I32 oldest = at<I32>(sub_0a74fc0(),0x10);
    int slot = 0;
    for (int i = 0; i < 3; ++i) {
        auto q = (ProjectileArrow*)resolve(g_160f430[i]);
        if (!q || q->m_4c0) {
            slot = i;
            break;
        }
        if (I32(q->field_300) < oldest) {
            oldest = q->field_300;
            slot = i;
        }
    }
    g_160f430[slot] = handle(p);
}

// @func 0x0068cfb0
void sub_068cfb0()
{
    // Q14: resolve by reference so the record check precedes the ID load.
    for (auto& r : g_160eb40) {
        auto p = (NdGameObject*)Unk_ProcessFromHandle(r.process);
        if (!p)
            continue;
        auto owner = (NdGameObject*)p->sub_07cdfc0();
        if (!owner) {
            sub_0a7f5b0(p);
        } else if (owner->vf_260() == 0xb049fcfc && Unk_TypeRecordIsA(owner->field_38, &g_1645f30)
                   && !Unk_ProcessFromHandle(at<Unk_ProcessHandle>(owner, 0x3e0))) {
            sub_0a7f5b0(p);
            sub_0a7f5b0(owner);
        }
    }
    for (auto& r : g_160ecb0) {
        if (auto p = Unk_ProcessFromHandle(r.process)) {
            if (Unk_ProcessFromHandle(r.owner) && sub_068c580(&r.skin))
                sub_068d2b0(&r);
            else
                sub_0a7f5b0(p);
        }
    }
}

// @func 0x0068d2b0
void sub_068d2b0(Unk_ArrowBinding* r)
{
    if (auto p = (NdGameObject*)resolve(r->process)) {
        Locator loc;
        sub_068c5b0(&r->skin, &loc);
        p->sub_07cdd90(loc);
    }
}

// @func 0x0068d460
void sub_068d460()
{
    // Q14: resolve by reference so the record check precedes the ID load.
    for (const auto& h : g_160f430)
        if (auto p = (ProjectileArrow*)Unk_ProcessFromHandle(h))
            if (!p->m_4c0)
                p->sub_068d580();
}

// @func 0x0068d580
void ProjectileArrow::sub_068d580()
{
    if (sub_0935fa0(job()) && (!sub_0935fa0(job()) || !(jobMem[0x46] & 32)))
        sub_0935e50(job(), "", 0, "", 0);
}

// @func 0x0068d5e0
void sub_068d5e0(Process* oldOwner, Process* owner)
{
    for (auto& r : g_160ecb0) {
        if (!sub_068c580(&r.skin))
            continue;
        auto p = resolve(r.process);
        if (!p || resolve(r.owner) != oldOwner)
            continue;
        auto key = at<U64>(r.skin.instance, 0x190);
        Unk_FgInstance* replacement = nullptr;
        for (U32 i = 0; !replacement && i < at<U32>(sub_07e0050(owner),0x20); ++i) {
            auto group = at<U8*>(sub_07e0050(owner),0x18) + i*0x210;
            for (U8 j = 0; j < group[0x205]; ++j) {
                auto obj = at<Unk_FgInstance*>(group,j*0x20);
                if (at<U64>(obj,0x190) == key) {
                    replacement = obj;
                    break;
                }
            }
        }
        if (replacement) {
            r.owner = handle(owner);
            r.skin.instance = replacement;
        } else {
            sub_0a7f5b0(p);
        }
    }
}

// @func 0x0068d8b0
void sub_068d8b0(NdGameObject* p)
{
    auto body = p->sub_07cdf20();
    if (!body) {
        for (auto& r : g_160ecb0) {
            if (resolve(r.process) != p)
                continue;
            auto owner = (NdGameObject*)resolve(r.owner);
            if (owner && owner->field_210 && r.index >= 0)
                body = sub_091e200(owner->field_210, r.index);
            break;
        }
    }
    if (!body)
        return;
    auto entity = at<Unk_HkRigidBody*>(body, 0x40);
    if (!entity)
        return;
    float amount = 10;
    if (sub_08da690(entity))
        amount = __builtin_fminf(100, __builtin_fmaxf(10, sub_0f6d530((U8*)entity+0x150)/3*10));
    struct {
        __m128 pos, dir, a, b;
        U8 rest[64];
    } data{};
    data.pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
    data.dir = _mm_setzero_ps()-forward(p->m_boundFrame.GetLocatorWs());
    data.a = data.b = _mm_set1_ps(amount);
    Unk_Vec4 scale(_mm_set1_ps(1));
    sub_0929c00(entity, &data, &scale);
}

// @func 0x0068dbd0
void sub_068dbd0(Process* p)
{
    // Q14: resolve by reference so the record check precedes the ID load.
    for (auto& r : g_160eb40)
        if (auto arrow = (NdGameObject*)Unk_ProcessFromHandle(r.process))
            if (arrow->sub_07cdfc0() == p)
                kill(r.process);
    for (auto& r : g_160ecb0)
        if (Unk_ProcessFromHandle(r.owner) == p)
            kill(r.process);
}

// @func 0x0068dd70
I32 ProjectileArrow::vf_60(Unk_ProcessSpawnInfo* info)
{
    field_d90 = 0;
    I32 result = ProjectileProcess::vf_60(info);
    if (auto draw = sub_07e0050(this))
        sub_0ad0930(draw, 0x8200);
    m_484 = .001f;
    alignas(16) U8 params[0x80]{};
    at<float>(params, 0x50) = 1;
    at<float>(params, 0x54) = -1;
    params[0x59] = params[0x5b] = params[0x70] = 1;
    if (I32(vf_380((U64)params)) > 0)
        return result;
    if (field_210)
        sub_091dd60(field_210, 9);
    auto data = (Unk_ProjectileSpawn*)info->field_28;
    field_d94 = data->m_97;
    field_e94 = field_e95 = 0;
    state = -10;
    delay = 0;
    m_640 = m_spawnFrame.GetLocatorWs().m_pos;
    sub_07cde70(Unk_Vec4(forward(m_boundFrame.GetLocatorWs())*_mm_set1_ps(.74f)));
    m_720 = 0x17da5a;
    sub_068ccf0(this);
    remote = data->m_00;
    m_700.m = _mm_setzero_ps();
    from = prev = m_spawnFrame.GetLocatorWs().m_pos;
    return result;
}

U32 sub_08d4c30(void*, void*);
I32 sub_08d5cb0(void*, U32);
void sub_08e2420(__m128*, __m128*);
void sub_08e4320();
void sub_08e43c0();
static RigidBody* findBody(void* composite, U32 id)
{
    U32 i = sub_091e340((Unk_CompositeBodyData*)composite, id);
    if (i == ~0u)
        return nullptr;
    return (RigidBody*)(at<U8*>(composite, 0x48) + i*0x120);
}

// @func 0x0068dfc0
void ProjectileArrow::UpdateMovement(float)
{
    if (!m_4c0) {
        UpdateMovementWithCollision();
        return;
    }
    if (field_e95) {
        if (!field_e94 && delay <= 0) {
            auto body = findBody(field_210, 0x19d64d2a);
            if (sub_090b2e0(body)) {
                auto loc = sub_090b000(body);
                loc.m_pos.m += forward(loc)*_mm_set1_ps(.34000003f);
                BoundFrame f(loc, Unk_Binding());
                sub_06905f0(&f);
                sub_0a7f5b0(this);
            }
        }
        return;
    }
    if (state == -1) {
        sub_068e280();
        state = -10;
    } else if (state == 0) {
        sub_068e8e0();
        OnCollision(false, nullptr);
        state = -10;
    } else if (state > 0) {
        --state;
    } else if (delay > 0 && (delay -= GetProcessDeltaTime()) <= 0) {
        if (field_210)
            if (auto body = findBody(field_210, 0x5fe6eb95))
                sub_0908d70(body, 3);
        field_e94 = 1;
        sub_0690530();
    }
}

// @func 0x0068e280
void ProjectileArrow::sub_068e280()
{
    if (missed) {
        if (field_e9c) {
            OnCollision(false, nullptr);
            return;
        }
        m_4a0 = {};
        sub_0a6dec0(&m_490, nullptr);
    } else if (!resolve(m_4a0) || !instance) {
        OnCollision(false, nullptr);
        return;
    }
    m_640 = hitPos;
    auto owner = resolve(m_4a0);
    bool bind = owner && sub_068c580(&skin);
    if (bind) {
        auto n = forward(skin.offset);
        float dot = -UnkV_Dot3(dir.m,n)[0];
        if (dot < .5f) {
            auto tangent = dir.m + n*_mm_set1_ps(dot);
            dir.m = tangent*_mm_set1_ps(.8660254f/length(tangent)) - n*_mm_set1_ps(.5f);
        }
    }
    auto p = OnCollision(bind, instance);
    if (!p || !bind || field_e95)
        return;
    I32 index = -1;
    if (auto body = m_490.ToBody()) {
        if (auto part = sub_0a6c270(body)) {
            U32 id = sub_0907650((const RigidBody*)part);
            if (!id) {
                index = sub_0907c10(part);
            } else if (sub_07e05f0(owner)) {
                Unk_AttachIndex i(255);
                if (sub_0a053b0(sub_07e05f0(owner), &i, id))
                    index = GetPointSpec((Unk_AttachSystem*)sub_07e05f0(owner), i)->m_jointIndex;
            }
        } else {
            auto entity = at<Unk_HkRigidBody*>(body, 0x40);
            if (auto controller = sub_08da690(entity))
                index = sub_08d5cb0(controller, sub_08d4c30(controller, entity));
        }
    }
    Unk_Binding identity;
    p->vf_1b0((U64)&identity);
    auto r = sub_068cb80();
    r->process = handle(p);
    r->created = at<I32>(p->field_b0,0x10);
    r->owner = handle(owner);
    r->skin = skin;
    auto loc = p->m_boundFrame.GetLocatorWs();
    sub_068c4a0(&r->skin, &loc);
    sub_068d2b0(r);
    r->index = index;
}

// @func 0x0068e8e0
void ProjectileArrow::sub_068e8e0()
{
    auto body = m_490.ToBody();
    auto owner = resolve(m_4a0);
    if (!owner || !body)
        return;
    auto zero = _mm_setzero_ps(), identity = _mm_setr_ps(0,0,0,1);
    Locator before(zero,identity), after(zero,identity);
    if (auto moving = sub_0a6c290(body)) {
        if (sub_0a7a0e0(&g_1769bb0,owner) < sub_0a7a0e0(&g_1769bb0,this)) {
            after = at<Locator>(moving,0);
            before = at<Locator>(moving,0x20);
        }
    } else {
        auto entity = at<void*>(body,0x40);
        if ((at<U8>(entity,0x15c)|1) != 5) {
            before = at<Locator>(body,0);
            sub_08e4320();
            after.m_pos.m = at<__m128>(entity,0x1a0);
            after.m_rot.m = at<__m128>(entity,0x1e0);
            sub_08e2420(&after.m_pos.m, &after.m_rot.m);
            sub_08e43c0();
        }
    }
    auto q = UnkQ_Mul(after.m_rot.m, UnkQ_Conj(before.m_rot.m));
    m_640.m = after.m_pos.m + UnkQ_Rotate(q, m_640.m - before.m_pos.m);
    m_550.m = UnkQ_Rotate(q, m_550.m);
    dir.m = UnkQ_Rotate(q, dir.m);
}

// @func 0x00690530
void ProjectileArrow::sub_0690530()
{
    Unk_Vec4 axis(_mm_setr_ps(1,0,0,0));
    auto rot = sub_0c6e230(axis, m_550, false);
    BoundFrame f(m_640, rot, Unk_Binding(m_490));
    sub_08cffe0(g_16970f0, &f, 0xe556ca89, nullptr, 0, ARROW_FILE, 801);
}

// @func 0x006905f0
NdGameObject* ProjectileArrow::sub_06905f0(BoundFrame* f)
{
    if (m_4c4)
        return nullptr;
    alignas(16) U8 data[0x30]{};
    at<U32>(data,0x10) = 0x5013b188;
    at<U32>(data,0x14) = g_15dee08[0x32] ? 0x62375c4c : 0x0db3f69d;
    at<U32>(data,0x20) = 1;
    Unk_SpawnInfo_14ed1f0 info(0x5904944au);
    auto loc = f->GetLocatorWs();
    info.field_20 = &loc;
    info.field_28 = data;
    info.field_60 = 0x2102b030;
    info.field_10 = g_1769bb0.field_c0;
    auto p = (NdGameObject*)sub_0a80bb0(&info,nullptr);
    if (!p)
        return nullptr;
    Unk_BoxedValue out{}, blank{};
    sub_0a71ca0(&out,nullptr,0,0xc77d26ae,p->m_pHandle,p->field_8c,&blank,&blank,&blank,&blank);
    auto level = m_pLevel;
    if (auto body = f->m_handle.ToBody()) {
        p->ChangeParentProcess(g_1769bb0.field_108);
        p->vf_1a8((U64)body);
        if (auto owner = sub_0a6c2d0(body))
            level = owner->m_pLevel;
    }
    sub_0a7f3f0(p,level);
    if (auto draw = sub_07e0050(p))
        sub_0ad0930(draw,0x8200);
    if (!g_15dee08[0x32] || sub_0418770(g_15dee08))
        g_160e7d0.AddWeapon(handle(p));
    if (g_15dee08[0x32])
        sub_041ea00(sub_07dbfd0(p));
    return p;
}

// @func 0x00691c60
U32 ProjectileArrow::vf_260()
{
    return 0x4dc2bc5c;
}

// @func 0x006921c0
bool ProjectileArrow::sub_06921c0(U64 surface)
{
    U32 bit = U8(surface)-1u;
    return bit < 60 && ((0x84b80c1d3ff801fULL >> bit)&1);
}

// @func 0x006921e0
void ProjectileArrow::sub_06921e0()
{
    auto v = normalized(m_velocity.m,m_550.m);
    auto owner = sub_06778e0(this);
    int layers = owner && Unk_TypeRecordIsA(owner->field_38, (Unk_TypeRecord*)g_15dfea8) ? 1 : 3;
    auto delta = m_boundFrame.GetLocatorWs().m_pos.m - m_640.m;
    float d = __builtin_fminf(UnkV_Dot3(v,delta)[0], .5f*UnkV_Dot3(v,end.m-m_640.m)[0]);
    Unk_Vec4 a(m_640.m+v*_mm_set1_ps(d)), b(m_640.m+v*_mm_set1_ps(8.f));
    alignas(16) U32 user[36]{field_8c};
    sub_0b5c9f0(g_1a53a60, &a, &b, 2, 17, layers, OnRayCastResultsReady, user);
    state = 2;
}

// @func 0x006923c0
void OnRayCastResultsReady(void* result, void* data)
{
    auto arrow = (ProjectileArrow*)sub_0a80210(g_1769bb0.field_108, *(U32*)data);
    if (arrow) {
        RECON_ASSERT(Unk_TypeRecordIsA(arrow->field_38,&g_160f460),
                     "pArrow->IsKindOf(g_type_ProjectileArrow)", ARROW_FILE, "OnRayCastResultsReady", 605);
        arrow->sub_0692460(result);
    }
}

// @func 0x00692460
void ProjectileArrow::sub_0692460(void* result)
{
    state = -1;
    missed = at<U32>(result,0) != 0;
    if (!missed) {
        if (auto p = resolve(m_4a0)) {
            instance = nullptr;
            auto anim = (Unk_AnimData*)sub_07dea90(p);
            g_17a8d00.sub_0ac1060(at<void*>(result,0x10), anim, &instance);
            if (instance && (Unk_TypeRecordIsA(p->field_38, &g_1645530) ||
                             Unk_TypeRecordIsA(p->field_38, (Unk_TypeRecord*)g_1575760)))
                sub_068bcf0(&skin,result,instance);
        }
    }
    hitPos = at<Unk_Vec4>(result,0x20);
}

// @func 0x006925d0
Unk_Vec4 ProjectileArrow::sub_06925d0()
{
    float dt = GetProcessDeltaTime();
    float t = dt + (at<I32>(sub_0a74fc0(),0x10) - m_480)/300.f;
    auto accel = vf_6a0(dt).m * _mm_setr_ps(0,.5f,0,.5f);
    return Unk_Vec4(m_spawnFrame.GetLocatorWs().m_pos.m + m_4b0.m*_mm_set1_ps(t) + accel*_mm_set1_ps((t*t)));
}

// @func 0x00692680
void ProjectileArrow::sub_0692680(float fraction)
{
    if (!m_4c7 && sub_0936800(job(),1,0) && fraction > sub_0936870(job(),1,0).m[0]) {
        vf_678(sub_0936a50(job(),1,0));
        kill(m_690);
        m_4c7 = 1;
    }
}

// @func 0x00692730 sym=_ZN11Unk_14ce140D2Ev
// @func 0x00692c70 sym=_ZN11Unk_14ce140D0Ev
Unk_14ce140::~Unk_14ce140() {}

// @func 0x00692740
void ProjectileArrow::vf_688(Unk_Vec4)
{
    auto origin = m_spawnFrame.GetLocatorWs().m_pos;
    auto delta = sub_06925d0().m - origin.m;
    auto offset = normalized(delta, forward(m_spawnFrame.GetLocatorWs()))*_mm_set1_ps(.74f);
    Unk_Vec4 start(origin.m-offset);
    auto segment = delta + offset;
    if (m_540 > 0) {
        float remaining = length(segment) - m_540;
        if (remaining < 0)
            return;
        auto last = start.m + segment;
        start.m = last + normalized(start.m-last, _mm_setzero_ps())*_mm_set1_ps(remaining);
        segment = last - start.m;
    }
    sub_0935c70(job(), 2, 16, 0, 14, nullptr, 0);
    Unk_Vec4 to(start.m + segment);
    sub_0935fd0(job(),0,&start,&to);
    auto owner = handle(sub_06778e0(this));
    sub_0936310(job(),0,0x17cada,0,&owner);
    sub_0935fd0(job(),1,&start,&to);
    Unk_ProcessHandle empty{};
    sub_0936310(job(),1,4,0,&empty);
    prev = from = start;
}

// @func 0x00692b50
void* sub_0692b50(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(ProjectileArrow));
    return new(p) ProjectileArrow;
}

// @func 0x00692bc0 sym=_ZN15ProjectileArrowD2Ev
// @func 0x00692c10 sym=_ZN15ProjectileArrowD0Ev
ProjectileArrow::~ProjectileArrow()
{
    sub_0927c10(job());
}

// @func 0x00692c80
bool Unk_14ce140::vf_20(const Unk_CastHit* hit)
{
    if (Unk_14d3658::vf_20(hit) && (!hit->m_pBody || !(at<U8>(hit->m_pBody,0x105)&1)))
        return true;
    auto entity = (Unk_HkRigidBody*)hit->m_38;
    if (!entity || (at<U8>(entity,0x15c)|1) == 5)
        return false;
    sub_08e4320();
    bool result = false;
    if (!(0xe0ULL & (1ULL << (at<U8>(entity,0x4c)&63)))) {
        if (auto body = sub_0a6c400(entity)) {
            float mass = sub_0a6ca20(body);
            if (mass > 0 && (mass < 3 || at<float>(body,0xc) < .2f)) {
                struct { void** entries; U32 count; I32 capacity; } links{nullptr,0,I32(0x80000000)};
                sub_0f69ba0(entity,&links);
                result = true;
                for (U32 i = 0; i < links.count; ++i) {
                    if (slot<I32>(at<void*>(links.entries[i],0x18),0x60) != 11) {
                        result = false;
                        break;
                    }
                }
                if (links.capacity >= 0)
                    g_1c06680.m_vptr->vf_28(&g_1c06680, links.entries, links.capacity*8);
            }
        }
    }
    sub_08e43c0();
    return result;
}

// @func 0x00692de0 sym=_GLOBAL__sub_I_projectile_arrow.cpp
static void RegisterTypes()
{
    static const char name[] = "ProjectileArrow";
    g_160ea90 = 0;
    for (auto& h : g_160eaa0)
        h = {};
    for (auto& r : g_160eb40)
        r.process = {};
    for (auto& r : g_160ecb0) {
        r.process = r.owner = {};
        r.skin.valid = false;
    }
    for (auto& h : g_160f430)
        h = {};
    sub_0beb8e0(&g_160f460, (void*)name, StringToStringId(name, true),
                sub_0692b50, 0x10000, StringToStringId("ProjectileProcess", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160f460, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init666 { Unk_Init666() { RegisterTypes(); } } s_init666;
}  // namespace

extern U8 g_156feb0[], g_164a780[];
void* sub_06bf260(U32);
void sub_003d290(Unk_NetAttack*, NdGameObject*);
Character* sub_00ed3e0(Process*);
void* sub_07be670(Process*);
void* sub_07e3df0(NdGameObject*);
Unk_Vec4 sub_0cd1360(float,float,float,int);
float sub_0104ae0(float,float);
float sub_0104b10();
bool sub_0835a10(void*, U32, U32);
void sub_01d0bb0(U32, const Unk_Vec4*, Process*, I32, float);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*, U32, const Unk_BoxedValue*, const Unk_BoxedValue*,
                 const Unk_BoxedValue*, const Unk_BoxedValue*);


// @func 0x00691c70
void ProjectileArrow::SendAttackEvent(RigidBody* body, const Unk_Vec4* pos,
                                       const Unk_Vec4* direction, const Unk_Vec4* normal)
{
    if (remote)
        return;
    auto part = sub_0a6c270(body);
    auto target = (NdGameObject*)sub_0a6c2d0(body);
    U32 amount = sub_06b9f80(m_650, &m_654, (Character*)target, (Character*)sub_06778e0(this), part);
    if (field_d94)
        amount = U32(amount * at<float>(sub_06bf260(m_650),0x30));
    bool special = Unk_TypeRecordIsA(target->field_38, &g_1645530) &&
                   slot<bool>(target, 0x8a0) && slot<bool>(target, 0x898, part);
    auto shooter = (NdGameObject*)sub_06778e0(this);
    if (shooter && Unk_TypeRecordIsA(shooter->field_38, (Unk_TypeRecord*)g_15dfea8) &&
        special && g_1645f10.sub_07ce550(target->field_178, shooter->field_178)) {
        I32 bonus = g_151dbf8.sub_038d710(0x3af066ee, handle(shooter), 0, nullptr);
        if (bonus > 0) {
            if (auto meter = at<void*>(shooter, 0x3e8)) {
                I32 maximum = slot<I32>(meter, 0xb8);
                I32 total = slot<I32>(meter, 0xb0) + bonus;
                slot<void>(meter, 0x50, total < maximum ? total : maximum);
                sub_0436630(shooter, nullptr);
            }
        }
    }
    auto bullet = sub_0677350();
    RECON_ASSERT(bullet, "pBulletSet", ARROW_FILE, "SendAttackEvent", 843);
    alignas(16) U8 storage[sizeof(Unk_BulletAttack)];
    auto a = (Unk_BulletAttack*)storage;
    sub_003c350(a->Get(),0);
    a->m_vptr = (void*)(g_1476240 + 2);
    sub_0a7b8e0(&a->m_frame);
    a->m_damageType = 1;
    __builtin_memset(a->m_bloodEffects,0,sizeof(a->m_bloodEffects));
    a->m_numBloodEffects = 0;
    a->m_flags = (a->m_flags & 0xfc00) | 0x20 | special;
    a->m_weaponId = m_650;
    a->m_tag = m_654;
    a->m_hAttacker = handle(sub_06778e0(this));
    a->m_frame = m_spawnFrame;
    a->m_points.m_numPoints = 1;
    a->m_points.m_damage = amount;
    auto& point = a->m_points.m_points[0];
    sub_0a6dec0(&point.m_hBody,body);
    point.m_40 = at<U64>(body,0x40);
    point.m_pos = *pos;
    point.m_dir = *direction;
    point.m_normal = *normal;
    point.m_damage = amount;
    a->m_878 = (a->m_878 & ~1) | m_4c5;
    a->m_86c = length(m_velocity.m)*at<float>(bullet,0xc4);
    a->m_874 = at<U32>(bullet,0xc8);
    if (part && target) {
        bool all = at<U8>(at<void*>(&g_1524a70,0x10),0x32);
        if (auto c = (NdGameObject*)sub_07be670(target)) {
            a->m_numBloodEffects = sub_0043940(c, sub_0907650((const RigidBody*)part), 0,
                                               all, a->m_bloodEffects, 4);
            RECON_ASSERT(a->m_numBloodEffects <= 4,
                         "attackInfo.m_numBloodEffects <= AttackInfo::kMaxNumBloodEffects",
                         ARROW_FILE, "SendAttackEvent", 873);
        }
    }
    sub_003d290(a->Get(),target);
    sub_003c7e0(a->Get());
}

static U32 jointId(RigidBody* body)
{
    if (auto part = sub_0a6c290(body))
        return sub_0907650((const RigidBody*)part);
    auto entity = at<Unk_HkRigidBody*>(body,0x40);
    auto ctrl = sub_08da690(entity);
    if (!ctrl)
        return 0;
    auto obj = (NdGameObject*)resolve(at<Unk_ProcessHandle>(ctrl,0x30));
    if (!obj)
        return 0;
    int joint = sub_08d5cb0(ctrl, sub_08d4c30(ctrl,entity));
    Unk_AttachIndex i(255);
    if (sub_0a05370((Unk_AttachSystem*)sub_07e3df0(obj), &i.m_value, joint))
        return GetPointSpec((Unk_AttachSystem*)sub_07e3df0(obj), i)->m_id;
    auto anim = sub_07dcab0(obj);
    auto data = at<void*>(anim,0x98) ? at<void*>(anim,0x98) : at<void*>(anim,0x18);
    if (joint < 0 || U32(joint) >= at<U32>(data,0x24))
        return 0;
    auto key = at<U32>(at<void*>(data,0x38),joint*16);
    U32 id = key == 0xdd9b8d86 || key == 0x20ba5985 || key == 0x16192022 ? 0x4f62cd9d : 0;
    if (sub_0a053b0(sub_07e3df0(obj), &i, id) &&
        sub_0a054f0((Unk_AttachSystem*)sub_07e3df0(obj),i))
        return id;
    return 0;
}

static void movePart(ProjectileArrow* p, RigidBody* body, __m128 reflected, bool fast)
{
    sub_0908d70(body,3);
    auto base = reflected + (p->m_550.m-reflected)*_mm_set1_ps(sub_0104b10());
    float speed = fast ? sub_0104ae0(2,5) : sub_0104ae0(.5f,2);
    float r = fast ? 4 : 2;
    float x = sub_0104ae0(-r,r), y = sub_0104ae0(-r,r), z = sub_0104ae0(-r,r);
    Unk_Vec4 linear(base*_mm_set1_ps(speed)), angular(_mm_setr_ps(x,y,z,y));
    sub_0909b90(body,&linear,&angular);
    auto source = p->m_boundFrame.GetLocatorWs();
    auto loc = sub_090b000(body);
    auto local = UnkQ_InvRotate(source.m_rot.m,loc.m_pos.m-source.m_pos.m);
    auto rot = UnkQ_Mul(UnkQ_Conj(source.m_rot.m),loc.m_rot.m);
    auto to = p->frame.GetLocatorWs();
    loc.m_pos.m = to.m_pos.m + UnkQ_Rotate(to.m_rot.m, local);
    loc.m_rot.m = UnkQ_Mul(to.m_rot.m, rot);
    sub_090b4b0(body,&loc);
}


// @func 0x0068ecb0
NdGameObject* ProjectileArrow::OnCollision(bool bound, Unk_FgInstance* mesh)
{
    m_4c0 = 1;
    auto soundPos = Unk_Vec4(m_640.m - dir.m*_mm_set1_ps(.74f));
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    auto rotation = sub_0c6e230(dir,up,true);
    auto spin = sub_0cd1360(0,0,field_d90,0);
    Locator loc(soundPos.m, UnkQ_Mul(rotation.m,spin.m));
    frame = BoundFrame(loc,Unk_Binding(m_490.ToBody()));
    created = at<I32>(sub_0a74fc0(),0x10);
    auto bullet = sub_0677350();
    RECON_ASSERT(bullet, "pBulletSet", ARROW_FILE, "OnCollision", 899);
    auto body = m_490.ToBody();
    auto owner = body ? sub_0a6c2d0(body) : nullptr;
    auto c = body ? sub_07be670(owner) : nullptr;
    auto npc = body ? sub_00ed3e0(owner) : nullptr;
    bool character = false, retain = false, pickup = false, remove = false;
    if (owner && !m_4c4) {
        auto h = handle(owner);
        U32 joint = jointId(body);
        SendAttackEvent(body, &m_640, &dir, &m_550);
        if (!live(h) || h.m_pRec->m_pProcess->m_flags & 4 || !m_490.ToBody()) {
            remove = true;
        } else if (c || npc) {
            character = true;
            if (c && (sub_0a6c270(body) || Unk_TypeRecordIsA(owner->field_38,(Unk_TypeRecord*)g_156feb0))) {
                bool split = joint == 0xc7ccd918 || joint == 0xf23d57ff;
                if ((mesh && !(at<U8>(sub_0afb7f0(mesh),0xc0)&1)) || !bound) {
                    field_e95 = 1;
                    field_e94 = at<float>(bullet,0xd4) > sub_0104b10();
                    retain = true;
                } else if (slot<bool>(c,0x6c0)) {
                    if (split)
                        field_e95 = 1;
                    field_e94 = at<float>(bullet,0xd4) > sub_0104b10();
                    retain = field_e95 || field_e94;
                    pickup = remove = !retain;
                } else {
                    if (split)
                        field_e95 = field_e94 = 1;
                    delay = .05f;
                    retain = true;
                }
            } else if (npc && (at<U8>(npc,0x3b8)&8)) {
                delay = 10;
                retain = true;
            } else {
                pickup = remove = true;
            }
        }
    }
    if (!retain && !pickup && !remove) {
        field_e95 = sub_06921c0(m_548);
        field_e94 = field_e95 || at<float>(bullet,0xd4) > sub_0104b10();
        if (!field_e95 && (!resolve(m_4a0) || !m_490.ToBody() ||
                           sub_08e97a0((Unk_RigidBodyData*)m_490.ToBody()) == 1))
            frame.sub_0a7c150(Unk_Binding());
        retain = field_e94;
        pickup = remove = !retain;
    }
    frame.sub_0a7c000(m_640);
    float offset = pickup ? (character ? .26f : .32f) : (character ? .6f : .66f);
    frame.sub_0a7c000(Unk_Vec4(m_640.m - forward(frame.GetLocatorWs())*_mm_set1_ps(offset)));
    if (field_e95 || field_e94) {
        auto whole = field_210 ? findBody(field_210,0x19d64d2a) : nullptr;
        auto first = field_210 ? findBody(field_210,0x7c8ec29e) : nullptr;
        auto last = field_210 ? findBody(field_210,0x5fe6eb95) : nullptr;
        remove |= !whole || !first || !last;
        auto reflect = dir.m - m_550.m*_mm_set1_ps((2*UnkV_Dot3(m_550.m,dir.m)[0]));
        if (field_e95) {
            auto part = field_e94 ? first : whole;
            if (part)
                movePart(this,part,reflect,false);
            frame.sub_0a7c150(Unk_Binding());
        }
        if (field_e94 && last)
            movePart(this,last,reflect,true);
        sub_0690530();
    }
    NdGameObject* result = nullptr;
    if (pickup) {
        BoundFrame f = frame;
        result = sub_06905f0(&f);
    } else if (retain) {
        if (frame.IsValid())
            ChangeParentProcess(g_1769bb0.field_108);
        sub_07cddc0(frame);
        result = this;
    }
    if (result && !bound) {
        if (frame.IsValid() && delay <= 0)
            sub_068c9b0(result);
        else if (field_e94)
            sub_068c870(this);
    }
    if (!npc && !c) {
        if (sub_0835a10(g_164a780,0x1d13c000,0xdf6f8008) ||
            sub_0835a10(g_164a780,0x1d13c000,0xd6b7e355)) {
            auto shooter = (NdGameObject*)sub_06778e0(this);
            auto origin = m_spawnFrame.GetLocatorWs().m_pos;
            sub_06b97f0(shooter,nullptr,&origin,&prev,&m_640,false);
        } else {
            auto pos = m_boundFrame.GetLocatorWs().m_pos;
            sub_01d0bb0(0xc6fe7863,&pos,result,0,1);
            Unk_BoxedValue id{field_a8,0,3}, blank{};
            sub_0777390(&g_1642b90,0x8fa5df3b,&id,&blank,&blank,&blank);
        }
    }
    if (valid(m_680))
        sub_08ce0a0(g_16970f0,&m_680,false);
    if (remove)
        sub_0a7f5b0(this);
    bool quick = field_e94 || (delay > 0 && delay <= .2f);
    U32 soundId = (npc || c) ? (quick ? 0x1790d51c : 0x8955a7cd)
                             : (quick ? 0xcfb8f48a : 0x08df2b23);
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    sub_0703250(storage,soundId,soundPos,0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)storage,nullptr);
    return result;
}

float sub_0c6f700();


// @func 0x00690870 sym=_ZN15ProjectileArrow27UpdateMovementWithCollisionEv
void ProjectileArrow::UpdateMovementWithCollision()
{
    if (!sub_0935fa0(job()) || !(jobMem[0x46] & 32))
        return;
    sub_0927f80(job());
    m_4c0 = 0;
    m_488 = 0;
    sub_0a6dec0(&m_490, nullptr);

    auto remember = [&](void* entity, Unk_ProcessHandle h) {
        auto body = entity ? sub_0a6c400(entity) : nullptr;
        sub_0a6dec0(&m_490,body);
        m_4a0 = handle(resolve(h));
        dir.m = normalized(m_velocity.m,m_550.m);
        return body;
    };
    auto stopAtHit = [&](bool hasBody) {
        sub_0935fc0(job());
        m_4c0 = 1;
        kill(m_690);
        auto p = resolve(m_4a0);
        field_e9c = p && sub_04b93b0(p) && hasBody;
        if (field_e9c)
            sub_068e8e0();
        sub_07cde20(Unk_Vec4(m_640.m - dir.m*_mm_set1_ps(.74f)));
        if (m_4c7) {
            OnCollision(false,nullptr);
            return;
        }
        sub_06921e0();
        if (!field_e9c)
            sub_068e8e0();
    };

    if (sub_0935fa0(job())) {
        // Probe 2 runs back along the last segment and takes priority.
        if (at<U32>(job(),0x50) >= 3 && sub_09367e0(job(),2)) {
            end = m_640;
            m_640 = sub_0936a50(job(),2,0);
            m_548 = sub_0936970(job(),2,0);
            m_550 = sub_0936ab0(job(),2,0);
            auto obj = sub_0936bc0(job(),2,0);
            remember(at<void*>(&obj,0x18), {(Unk_ProcessHandleRec*)obj.m_rec,obj.m_pid});
            stopAtHit(at<void*>(&obj,0x10) != nullptr);
            return;
        }
        Unk_14ce140 filter(false,false);
        Unk_CastHitIterator it;
        sub_08e8db0(&it,job(),0,&filter);
        Unk_CastHit hit;
        while (sub_08e8df0(&it,&hit)) {
            end = m_640;
            m_640 = hit.m_point;
            m_548 = hit.m_surface;
            m_550 = hit.m_normal;
            Unk_ProcessHandle h{hit.m_rec,hit.m_pid};
            auto body = remember((void*)hit.m_38,h);
            if (!(hit.m_50 & 1)) {
                sub_0692680(hit.m_fraction);
                stopAtHit(hit.m_pBody != nullptr);
                return;
            }
            if (!resolve(h) || !body)
                continue;
            sub_068e8e0();
            auto direction = dir;
            if (hit.m_pBody && (hit.m_surface & 0x200)) {
                at<U8>(hit.m_pBody,0x104) &= 0x8f;
            } else if ((at<U8>((void*)hit.m_38,0x15c)|1) != 5) {
                auto n = _mm_setzero_ps()-m_550.m;
                direction.m = normalized(dir.m + (n-dir.m)*_mm_set1_ps(.5f),n);
            }
            auto point = m_640;
            auto normal = m_550;
            SendAttackEvent(body,&point,&direction,&normal);
        }
        sub_0692680(1.1f);
    }

    float dt = GetProcessDeltaTime();
    auto start = from;
    auto next = sub_06925d0();
    m_velocity.m = (next.m-start.m)/_mm_set1_ps(dt);
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    auto rotation = sub_0c6e230(m_velocity,up,true);
    field_d90 += (9.f+11.f*sub_0c6f700())*dt;
    auto spin = sub_0cd1360(0,0,field_d90,0);
    sub_07cded0(Unk_Vec4(UnkQ_Mul(rotation.m,spin.m)));
    auto loc = m_boundFrame.GetLocatorWs();
    auto finite = [](__m128 v, int mask) {
        auto inf = _mm_set1_ps(__builtin_inff());
        return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,inf),inf)) & mask);
    };
    RECON_ASSERT(finite(loc.m_pos.m,7) && finite(loc.m_rot.m,15),
                 "IsFinite(GetBoundFrame().GetLocator())",ARROW_FILE,"UpdateMovementWithCollision",1645);
    auto axis = UnkQ_Rotate(rotation.m,_mm_setr_ps(0,0,1,0));
    sub_07cde20(Unk_Vec4(start.m-axis*_mm_set1_ps(.74f)));
    if (sub_0679800())
        return;

    sub_0935c70(job(),3,16,0,14,nullptr,0);
    sub_0935fd0(job(),0,&start,&next);
    auto mask = m_720;
    auto owner = handle(sub_06778e0(this));
    sub_0936310(job(),0,mask,0,&owner);
    Unk_ProcessHandle empty{};
    sub_0935fd0(job(),1,&start,&next);
    sub_0936310(job(),1,4,0,&empty);
    Unk_Vec4 back(from.m-normalized(from.m-prev.m,_mm_setzero_ps()));
    sub_0935fd0(job(),2,&back,&from);
    sub_0936310(job(),2,0xc0,0,&empty);
    prev = start;
    from = next;
    if (valid(m_680)) {
        auto frameLocal = m_6a0.GetParentSpace();
        auto pos = m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 local(UnkQ_InvRotate(frameLocal->m_rot.m,pos.m-frameLocal->m_pos.m));
        sub_08cf040(g_16970f0,&m_680,local,m_boundFrame.GetLocatorWs().m_rot);
    }
}
