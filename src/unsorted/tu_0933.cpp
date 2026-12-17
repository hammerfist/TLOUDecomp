// TU 933 (0x8f9fb0..0x8fd819), 26 functions. Agent phys8.
// [I] Ragdoll control from setting messages and composite-body.cpp callers.
// No TU path. SetQualityType [N] is an inlined assertion in the controller init.
// Middleware calls remain external.
#include "unk/ndphys.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include <string.h>

void sub_0f6a610(Unk_HkRigidBody*,bool);
void sub_0f692f0(void*);
void sub_0922c50(Unk_CompositeBodyData*);
int16_t sub_09c78a0(void*,StringId32);
float g_15208f0 = 0.25f;
bool g_15208f4 = true;
uint32_t g_15208f8 = 4;
bool g_16bc969;

namespace {
template<class T> inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base)+offset);
}
template<class T> inline void Relocate(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t x = (uintptr_t)p;
    if (x && x >= lo && x < hi) p = (T*)(x+delta);
}
template<class T> inline T* Allocate(uint32_t n)
{
    return (T*)sub_0c810b0(sizeof(T)*n,16);
}
struct Entry {
    void* constraint;
    void* field_08;
    void* field_10;
    float field_18;
    uint32_t pad_1c;
};
struct Joint {
    uint32_t body;
    int32_t joint;
};
struct Special {
    Joint id;
    float radiusSq;
};
struct Settings {
    const uint32_t* joints;
    uint32_t count;
    uint32_t field_0c;
    void* field_10;
    void* field_18;
    const Unk_KeyframeControlSettings* key;
};
struct Controller {
    Unk_CompositeBodyData* body;
    Entry* entries;
    uint32_t id, pad_14;
    Settings* settings;
    void* control;
    float time;
    bool locked;
    uint8_t pad_2d[3];
    Special* special;
    uint32_t specialCount, pad_3c;
    Joint* roots;
    uint32_t rootCount, maxJoint;
    Unk_CompositeBodyPenetration* penetration;
    uint8_t field_58; // +0x58 stores the complete byte. Only 1 triggers the notification.
    bool field_59;
    uint8_t pad_5a[2];
    float field_5c, field_60;
    float field_64;

    void* Skeleton() { return sub_07dea90((Process*)body->m_pOwner); }
    Unk_AnimDataSub28* Joints() { return &Field<Unk_AnimDataSub28>(Skeleton(),0x28); }
    Unk_CompositeKeyframeController* Key() { return Field<Unk_CompositeKeyframeController*>(body,0x100); }
    uint32_t Motion() { return Field<uint32_t>(body,0x50); }
};
static_assert(sizeof(Controller) == 0x68, "ragdoll controller copy");
static_assert(sizeof(Entry) == 0x20, "constraint stride");

inline int Type(void* data)
{
    using Get = int (*)(void*);
    return Field<Get*>(data,0)[0x60/8](data);
}

inline bool Root(const Unk_JointHierEntry* hierarchy, int joint, void* constraint)
{
    if (!constraint || joint <= 0) return true;
    int parent = hierarchy[joint].m_parent;
    return parent <= 0 || hierarchy[parent].m_parent <= 0;
}

inline Unk_CompositeBodyPenetration* NewPenetration()
{
    auto p = new Unk_CompositeBodyPenetration;
    sub_0935bc0((Unk_CastJob*)p->m_castJob);
    return p;
}
}

// @func 0x008f9fb0
void SetQualityType(void* ptr, Unk_CompositeBodyData* body)
{
    auto c = (Controller*)ptr;
    c->body = body;
    c->field_58 = false;
    c->settings = nullptr;
    c->control = nullptr;
    c->time = 0;
    c->locked = false;
    c->field_59 = true;
    c->field_5c = c->field_60 = 0;
    c->field_64 = 0;
    auto hierarchy = sub_09bb090((const Unk_RsxSkel*)c->Joints()->m_00);
    uint32_t count = body->m_numBodies;
    c->entries = Allocate<Entry>(count);
    c->rootCount = 0;
    for (uint32_t i = 0; i < count; ++i) {
        auto& b = body->m_pBodies[i];
        auto game = b.AsBody();
        sub_0909670(game,9);
        sub_0f6a610(b.m_pHkBody,false);
        sub_0907ec0(game,true);
        int quality = g_15208f8;
        if (b.field_ac_18 < quality) {
            sub_08e9780(game);
            RECON_ASSERT(quality != -1,"quality != HK_COLLIDABLE_QUALITY_INVALID",
                         ".\\gamelib/ndphys/rigid-body.h","SetQualityType",996);
            b.field_ac_18 = quality;
            b.field_ac_b5 = 1;
            sub_0909190(game);
            sub_08e9790(game);
        }
        auto& e = c->entries[i];
        uint32_t n = Field<uint32_t>(body,0x3c), j = 0;
        auto constraints = Field<void**>(body,0x88);
        while (j < n && Field<Unk_HkRigidBody*>(constraints[j],0x28) != b.m_pHkBody) ++j;
        if (j < n) {
            e.constraint = constraints[j];
            e.field_08 = Field<void**>(body,0x90)[j];
            auto data = Field<void*>(e.constraint,0x18);
            int type = Type(data);
            e.field_18 = type == 7 ? Field<float>(data,0x13c) : type == 2 ? Field<float>(data,0xf0) : 0;
            if (g_15208f4) sub_0f5e390(e.constraint,3);
            data = Field<void*>(e.constraint,0x18);
            type = Type(data);
            if (type == 7 || type == 2) Field<uint8_t>(data,0x122) = 1;
        } else e.constraint = e.field_08 = nullptr;
        e.field_10 = nullptr;
        if (Root(hierarchy,sub_0907c10(game),e.constraint)) ++c->rootCount;
    }
    c->maxJoint = 0;
    if (c->rootCount) {
        c->roots = Allocate<Joint>(c->rootCount);
        c->rootCount = 0;
        for (uint32_t i = 0; i < count; ++i) {
            int joint = sub_0907c10(body->m_pBodies[i].AsBody());
            if (!Root(hierarchy,joint,c->entries[i].constraint)) continue;
            c->roots[c->rootCount++] = {i,joint};
            if (uint32_t(joint+1) > c->maxJoint) c->maxJoint = joint+1;
        }
    }
    c->special = Allocate<Special>(4);
    c->specialCount = 0;
    for (uint32_t i = 0; i < count; ++i) {
        auto b = body->m_pBodies[i].AsBody();
        switch (sub_0907c70(b)) {
        case 0xa26ac005: case 0xabe8fb6b: case 0xb5afab6e: case 0x5c11c590:
            c->special[c->specialCount++] = {{i,sub_0907c10(b)},g_15208f0*g_15208f0};
        }
    }
    sub_0922c50(c->body);
    c->Key()->sub_09252f0(0xf7a0ae45);
    c->penetration = NewPenetration();
    c->penetration->sub_09784f0(c->body);
}

// @func 0x008fa730
void sub_08fa730(void* ptr, Unk_CompositeBodyData* body, void* src)
{
    auto c = (Controller*)ptr;
    auto old = (Controller*)src;
    *c = *old;
    c->body = body;
    c->entries = Allocate<Entry>(body->m_numBodies);
    memcpy(c->entries,old->entries,body->m_numBodies*sizeof(Entry));
    c->special = Allocate<Special>(4);
    memcpy(c->special,old->special,4*sizeof(Special));
    if (c->rootCount) {
        c->roots = Allocate<Joint>(c->rootCount);
        memcpy(c->roots,old->roots,c->rootCount*sizeof(Joint));
    }
    c->penetration = NewPenetration();
    c->penetration->sub_0978840(c->body,old->penetration);
}

// @func 0x008faac0
void sub_08faac0(void* ptr, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    auto c = (Controller*)ptr;
    Relocate(c->entries,delta,lo,hi);
    Relocate(c->special,delta,lo,hi);
    Relocate(c->roots,delta,lo,hi);
    Relocate(c->body,delta,lo,hi);
    if (c->penetration) {
        c->penetration->sub_09789b0(delta,lo,hi);
        Relocate(c->penetration,delta,lo,hi);
    }
}

// @func 0x008fab80
void sub_08fab80(void* ptr, uint32_t)
{
    ((Controller*)ptr)->penetration->sub_0979560();
}

// @func 0x008fab90
void sub_08fab90(void* ptr)
{
    sub_08e3df0();
    sub_0f692f0(((Controller*)ptr)->body->m_pBodies->m_pHkBody);
    sub_08e40f0();
}

// @func 0x008fabc0
uint32_t sub_08fabc0(void* ptr)
{
    auto c = (Controller*)ptr;
    auto joints = c->Joints();
    uint32_t count = 0;
    for (uint32_t i = 0; i < c->rootCount; ++i) {
        int joint = sub_09f6e20(joints,c->roots[i].joint);
        do {
            ++count;
            joint = sub_09f6e20(joints,joint);
        } while (joint >= 0);
    }
    return count;
}


void sub_08fbd00(void*);
void sub_08fc5c0(void*);
void sub_08fb6d0(void*);
int32_t sub_08dbb60(StringId32);

namespace {
struct LayerGroup {
    uint32_t* joints;
    uint32_t count, layer;
};
struct Layers {
    uint32_t layer, pad;
    LayerGroup* groups;
    uint32_t count;
};
struct LayerEntry {
    uint32_t joint;
    uint32_t layer;
    LayerEntry() : layer(0) {}
};
inline uint32_t GetLayer(uint32_t id)
{
    uint32_t n = sub_08dbb60(id);
    if (n != 0x18) return n;
    sub_0bedd70("Invalid collision layer %s in ragdoll settings %s\n","","");
    return 0x10;
}
template<class T> inline uint32_t Lower(const T* map, uint32_t count, uint32_t key)
{
    uint32_t first = 0;
    while (count) {
        uint32_t half = count/2;
        if (map[first+half].joint < key) {
            first += half+1;
            count -= half+1;
        } else count = half;
    }
    return first;
}
}

// @func 0x008fae90
void sub_08fae90(void* ptr)
{
    auto c = (Controller*)ptr;
    auto layers = c->settings ? (Layers*)c->settings->field_10 : nullptr;
    if (layers) {
        uint32_t fallback = GetLayer(layers->layer);
        uint32_t capacity = 0;
        for (uint32_t i = 0; i < layers->count; ++i) capacity += layers->groups[i].count;
        ScopedTempAllocator temp("",0,"");
        auto map = new LayerEntry[capacity];
        uint32_t n = 0;
        for (uint32_t i = 0; i < layers->count; ++i) {
            const auto& group = layers->groups[i];
            uint32_t layer = GetLayer(group.layer);
            for (uint32_t j = 0; j < group.count; ++j) {
                uint32_t id = group.joints[j], index = Lower(map,n,id);
                if (n >= capacity || (index < n && map[index].joint == id)) continue;
                for (uint32_t k = n; k > index; --k) map[k] = map[k-1];
                map[index].joint = id;
                map[index].layer = layer;
                ++n;
            }
        }
        for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
            auto b = c->body->m_pBodies[i].AsBody();
            uint32_t id = sub_0907c70(b), index = Lower(map,n,id);
            sub_0909670(b,index < n && map[index].joint == id ? map[index].layer : fallback);
        }
    } else {
        for (uint32_t i = 0; i < c->body->m_numBodies; ++i)
            sub_0909670(c->body->m_pBodies[i].AsBody(),0x10);
    }
    if (c->penetration) c->penetration->sub_0979560();
}

// @func 0x008fb450
void sub_08fb450(void* ptr)
{
    auto c = (Controller*)ptr;
    if (c->settings && c->Motion() == 3) {
        auto joints = (int16_t*)__builtin_alloca(c->settings->count*sizeof(int16_t));
        void* skel = c->Skeleton();
        for (uint32_t i = 0; i < c->settings->count; ++i) {
            joints[i] = sub_09c78a0(skel,c->settings->joints[i]);
            if (joints[i] < 0)
                sub_0bedd70("Joint %s from ragdoll control settings %s not found in the skeleton","","");
        }
        for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
            auto b = c->body->m_pBodies[i].AsBody();
            int16_t joint = sub_0907c10(b);
            uint32_t type = c->Motion();
            for (uint32_t j = 0; j < c->settings->count; ++j)
                if (joint == joints[j]) { type = 2; break; }
            sub_0908d70(b,type);
        }
    } else {
        for (uint32_t i = 0; i < c->body->m_numBodies; ++i)
            sub_0908d70(c->body->m_pBodies[i].AsBody(),c->Motion());
    }
}

// @func 0x008fb5d0
void sub_08fb5d0(void* ptr, uint32_t)
{
    auto c = (Controller*)ptr;
    sub_08fb450(c);
    if (c->Motion() != 3) return;
    if (c->time > 0) {
        c->time = 0;
        sub_08fb6d0(c);
    }
    for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
        c->body->m_pBodies[i].field_ac_6 |= 1<<6;
        auto constraint = c->entries[i].constraint;
        if (!constraint) continue;
        auto data = Field<void*>(constraint,0x18);
        float value = g_1520a18[3];
        switch (Type(data)) {
        case 7:
            Field<float>(data,0x13c) = Field<float>(data,0x150) = Field<float>(data,0x164) = value;
            break;
        case 2:
            Field<float>(data,0xf0) = value;
            break;
        }
    }
    c->penetration->sub_0978a50();
}

// @func 0x008fae40
void sub_08fae40(void* ptr, void* control, float time)
{
    auto c = (Controller*)ptr;
    if (c->control == control || c->locked) return;
    c->control = control;
    c->time = time;
    sub_08e3df0();
    if (c->control) sub_08fbd00(c);
    else sub_08fc5c0(c);
    sub_08e40f0();
}

// @func 0x008faca0
void sub_08faca0(void* ptr, float time)
{
    auto c = (Controller*)ptr;
    if (c->settings) {
        sub_08fae40(c,c->settings->field_18,time);
        if (c->settings->key) c->body->field_00_lo |= 0x4000;
        else c->body->field_00_lo &= ~0x4000;
        if (c->settings->key) c->Key()->sub_09253c0(c->settings->key);
    } else {
        sub_08fae40(c,nullptr,time);
        c->Key()->sub_09252f0(0xf7a0ae45);
        c->body->field_00_lo |= 0x4000;
    }
    sub_08fae90(c);
    if (c->Motion()) sub_08fb450(c);
}

// @func 0x008fac40
void sub_08fac40(float time, void* ptr, uint32_t id)
{
    auto c = (Controller*)ptr;
    if (c->id == id) return;
    // Q14: Use explicit branches to match the conditional stores.
    if (id) c->settings = (Settings*)LookupPointerOrDefault(id,nullptr);
    else c->settings = nullptr;
    c->id = id;
    sub_08faca0(c,time);
}

// @func 0x008fade0
void sub_08fade0(void* ptr)
{
    auto c = (Controller*)ptr;
    if (!c->id) return;
    c->settings = (Settings*)LookupPointerOrDefault(c->id,nullptr);
    if (!c->settings) return;
    if (c->settings->field_18) c->locked = false;
    if (c->Motion()) sub_08faca0(c,0.2f);
}

// @func 0x008fbad0
void sub_08fbad0(void* ptr, void* map)
{
    auto c = (Controller*)ptr;
    if (c->Motion() != 3) return;
    auto joints = c->Joints();
    for (uint32_t i = 0; i < c->rootCount; ++i) {
        Joint root = c->roots[i];
        int joint = root.joint;
        int parent = sub_09f6e20(joints,joint);
        Locator loc(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        do {
            auto& x = sub_09f6900(joints)[joint];
            __m128 q = UnkQ_Conj(x.m_rot.m);
            __m128 p = UnkQ_Rotate(q,_mm_setzero_ps()-x.m_trans.m);
            loc.m_pos = UnkQ_Rotate(loc.m_rot.m,p)+loc.m_pos.m;
            loc.m_rot = UnkQ_Mul(loc.m_rot.m,q);
            sub_0919ef0((JointMap939*)map,parent,root.body,&loc,0);
            parent = sub_09f6e20(joints,parent);
        } while (parent >= 0);
    }
}

// @func 0x008fce70
void sub_08fce70(float time, void* ptr)
{
    auto c = (Controller*)ptr;
    if (!c->field_59) return;
    c->body->field_00_lo &= ~0x4000;
    if (time < 0) time = g_1520a18[0];
    c->field_5c = time > 0 ? time : 0.0001f;
    c->field_58 = false;
}

// @func 0x008fd430
void sub_08fd430(void* ptr, uint32_t value)
{
    ((Controller*)ptr)->field_58 = uint8_t(value);
    if (g_16bc969 && uint8_t(value) == 1) sub_0a30870((Unk_1568970*)g_1524a70.field_20,1);
}

// @func 0x008fd7e0
void sub_08fd7e0(void* ptr, const RigidBody* b)
{
    ((Controller*)ptr)->penetration->DisregardCollisionWith(b);
}

// @func 0x008fd7f0
void sub_08fd7f0(void* ptr, const Unk_CompositeBodyData* b)
{
    ((Controller*)ptr)->penetration->sub_0978b80(b);
}

// @func 0x008fd800
bool sub_08fd800(void* ptr, int32_t i)
{
    return ((Controller*)ptr)->penetration->sub_0978ce0(i);
}

// @func 0x008fd810
void sub_08fd810(void* ptr)
{
    ((Controller*)ptr)->penetration->sub_0978d50();
}


namespace {
static inline void ChangeMass(Unk_HkRigidBody* entity, float mass, bool inverse)
{
    typedef void (*GetTensor)(void*, __m128*);
    typedef void (*SetTensor)(void*, const __m128*);
    typedef void (*SetMass)(void*, float);
    typedef void (*SetInvMass)(void*, __m128);
    bool dynamic = ((Field<uint8_t>(entity,0x15c)|1)!=5);
    if (!dynamic && !sub_0f6b370(entity))
        return;
    void* motion = dynamic ? &Field<uint8_t>(entity, 0x150) : sub_0f6b370(entity);
    __m128 tensor[3];
    Field<GetTensor>(Field<void*>(motion, 0), 0x50)(motion, tensor);
    float invMass = inverse ? mass : 1.0f / mass;
    void* current = dynamic ? motion : sub_0f6b370(entity);
    __m128 scale = _mm_set1_ps(invMass / Field<float>(current, 0xdc));
    sub_0e1ebc0(tensor, &scale);
    if (dynamic) {
        sub_0f6b620(entity, tensor);
        if (inverse)
            sub_0f6b5b0(entity, _mm_set1_ps(mass));
        else
            sub_0f6b590(entity, mass);
    } else {
        motion = sub_0f6b370(entity);
        Field<SetTensor>(Field<void*>(motion, 0), 0x48)(motion, tensor);
        motion = sub_0f6b370(entity);
        if (inverse)
            Field<SetInvMass>(Field<void*>(motion, 0), 0x28)(motion, _mm_set1_ps(mass));
        else
            Field<SetMass>(Field<void*>(motion, 0), 0x20)(motion, mass);
    }
}

inline void BlendConstraints(Controller* c, bool custom)
{
    float t = c->time > 0 ? g_16982c0.field_5a0 / c->time : 1;
    if (t > 1) t = 1;
    __m128 weight = _mm_set1_ps(t);
    for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
        auto& e = c->entries[i];
        if (!e.constraint || (custom && !e.field_10)) continue;
        void* data = Field<void*>(e.constraint,0x18);
        void* source = custom ? e.field_10 : Field<void*>(e.field_08,0x18);
        int type = Type(data);
        if (type != 7 && type != 2) continue;
        for (size_t off = 0x30; off <= 0x70; off += 0x40) {
            __m128 q, goal;
            sub_0e22970(&q,&Field<Unk_HkTransform>(data,off));
            if (custom) goal = *Field<__m128*>(source,off == 0x30 ? 0x30 : 0x38);
            else sub_0e22970(&goal,&Field<Unk_HkTransform>(source,off));
            sub_0e22a40(&q,&q,&goal,&weight);
            sub_0e20300(&Field<__m128>(data,off),&q);
        }
        auto angle = [&](size_t off, size_t degrees) {
            float& dst = Field<float>(data,off);
            float goal = custom ? Field<float>(source,degrees)/180.f*3.14159274f : Field<float>(source,off);
            dst = (1-t)*dst + t*goal;
        };
        if (type == 2) {
            angle(0xe8,0x54);
            angle(0xec,0x58);
        } else {
            angle(0x14c,0x40);
            angle(0x15c,0x44);
            angle(0x160,0x48);
            angle(0x134,0x4c);
            angle(0x138,0x50);
        }
    }
}

inline void SetForce(void* motor, float force)
{
    Field<float>(motor,0x10) = -force;
    Field<float>(motor,0x14) = force;
}

inline void ApplyMotors(Entry& e, float scale, bool custom)
{
    if (!e.constraint) return;
    auto data = Field<void*>(e.constraint,0x18);
    int type = Type(data);
    if (type != 2 && type != 7) return;
    void* src = custom ? e.field_10 : Field<void*>(e.field_08,0x18);
    for (size_t off = type == 2 ? 0xd0 : 0x100; off <= (type == 2 ? 0xd0 : 0x110); off += 8) {
        auto motor = Field<void*>(data,off);
        auto old = custom ? src : Field<void*>(src,off);
        if (!custom && (!old || !motor)) continue;
        SetForce(motor,scale*Field<float>(old,custom ? 0x20 : 0x14));
        if (Field<uint8_t>(motor,0xc) != 1) continue;
        if (custom) {
            Field<float>(motor,0x18) = Field<float>(src,0x24);
            Field<float>(motor,0x1c) = Field<float>(src,0x28);
            Field<float>(motor,0x24) = Field<float>(src,0x1c);
            Field<float>(motor,0x20) = Field<float>(src,0x18);
        } else memcpy(&Field<float>(motor,0x18),&Field<float>(old,0x18),16);
    }
    if (type == 2) Field<float>(data,0xe0) = Field<float>(src,custom ? 0x14 : 0xe0);
    else sub_0f618f0(data,Field<float>(src,custom ? 0x14 : 0x128));
}

inline void SetLimit(Entry& e, float limit)
{
    auto data = Field<void*>(e.constraint,0x18);
    switch (Type(data)) {
    case 2: Field<float>(data,0xf0) = limit; break;
    case 7: Field<float>(data,0x13c) = Field<float>(data,0x150) = Field<float>(data,0x164) = limit;
    }
}
}

// @func 0x008fd460
void sub_08fd460(void* ptr)
{
    BlendConstraints((Controller*)ptr,false);
}

// @func 0x008fb6d0
void sub_08fb6d0(void* ptr)
{
    auto c = (Controller*)ptr;
    if (!c->control) return sub_08fd460(ptr);
    BlendConstraints(c,true);
}

// @func 0x008fbd00
void sub_08fbd00(void* ptr)
{
    struct Controls { Unk_KeyframeJointGroup* groups; uint32_t count; };
    struct Pair {
        uint32_t joint;
        void* settings;
        Pair() : settings(nullptr) {}
    };
    auto c = (Controller*)ptr;
    auto controls = (Controls*)c->control;
    uint32_t capacity = 0;
    for (uint32_t i = 0; i < controls->count; ++i) capacity += controls->groups[i].m_numJoints;
    ScopedTempAllocator temp("",0,"");
    auto map = new Pair[capacity];
    uint32_t n = 0;
    for (uint32_t i = 0; i < controls->count; ++i) {
        const auto& group = controls->groups[i];
        for (uint32_t j = 0; j < group.m_numJoints; ++j) {
            uint32_t id = group.m_pJoints[j], index = Lower(map,n,id);
            if (n >= capacity || (index < n && map[index].joint == id)) continue;
            for (uint32_t k = n; k > index; --k) map[k] = map[k-1];
            map[index].joint = id;
            map[index].settings = const_cast<void*>(group.m_pSettings);
            ++n;
        }
    }
    float scale = c->field_5c > 0 ? c->field_5c/(c->field_5c+c->field_64) : 1;
    for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
        auto& b = c->body->m_pBodies[i];
        auto& e = c->entries[i];
        uint32_t id = sub_0907c70(b.AsBody()), index = Lower(map,n,id);
        void* s = e.field_10 = index < n && map[index].joint == id ? map[index].settings : nullptr;
        if (!s) continue;
        auto hk = b.m_pHkBody;
        ChangeMass(hk,Field<float>(s,0),false);
        Field<uint16_t>(hk,0x214) = Field<uint16_t>(s,6);
        Field<uint16_t>(hk,0x216) = Field<uint16_t>(s,0xa);
        sub_0f6b5d0(hk,Field<float>(s,0xc));
        sub_0f6b5f0(hk,Field<float>(s,0x10));
        ApplyMotors(e,scale,true);
    }
    if (c->time <= 0) sub_08fb6d0(c);
}

// @func 0x008fc5c0
void sub_08fc5c0(void* ptr)
{
    auto c = (Controller*)ptr;
    float scale = c->field_5c > 0 ? c->field_5c/(c->field_5c+c->field_64) : 1;
    for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
        auto& b = c->body->m_pBodies[i];
        auto p = Field<void*>(&b,0xf8);
        if (!p) continue;
        auto src = (Field<uint32_t>(&b,0xac)&0xe000) == 0x6000 ?
            Field<Unk_HkRigidBody*>(Field<void*>(p,8),0x30) : Field<Unk_HkRigidBody*>(p,8);
        if (!src) continue;
        auto hk = b.m_pHkBody;
        ChangeMass(hk,Field<float>(src,0x22c),true);
        Field<uint16_t>(hk,0x214) = Field<uint16_t>(src,0x214);
        Field<uint16_t>(hk,0x216) = Field<uint16_t>(src,0x216);
        sub_0f6b5d0(hk,Field<float>(src,0xcc));
        sub_0f6b5f0(hk,Field<float>(src,0xd0));
        ApplyMotors(c->entries[i],scale,false);
    }
    if (c->time <= 0) sub_08fd460(c);
}

// @func 0x008fc9e0
void sub_08fc9e0(void* ptr)
{
    auto c = (Controller*)ptr;
    float dt = g_16982c0.field_5a0;
    if (dt == 0) return;
    c->field_60 += dt;
    if (c->field_59) {
        if (c->field_58) {
            auto skel = (Unk_ObjSkelData*)c->Skeleton();
            for (uint32_t i = 0; i < c->specialCount; ++i) {
                auto& s = c->special[i];
                auto& b = c->body->m_pBodies[s.id.body];
                __m128 d = skel->field_38[s.id.joint].m_pos.m - Field<__m128>(&b,0);
                __m128 sq = d*d;
                if (sq[0]+sq[1]+sq[2] > s.radiusSq) {
                    sub_08fce70(-1,c);
                    break;
                }
            }
        }
        if (c->field_5c > 0) {
            c->field_64 += dt;
            c->field_5c -= dt;
            if (c->field_5c > 0) {
                float factor = c->field_5c/(c->field_5c+dt);
                for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
                    auto& e = c->entries[i];
                    if (!e.constraint) continue;
                    auto data = Field<void*>(e.constraint,0x18);
                    int type = Type(data);
                    if (type != 7 && type != 2) continue;
                    auto motor = Field<void*>(data,type == 7 ? 0x100 : 0xd0);
                    float force = factor*Field<float>(motor,0x14);
                    SetForce(motor,force);
                    if (type == 7) {
                        SetForce(Field<void*>(data,0x108),force);
                        SetForce(Field<void*>(data,0x110),force);
                    }
                }
            } else {
                c->field_5c = 0;
                c->field_59 = false;
                c->body->field_00_lo &= ~0x4400;
                sub_08e3df0();
                for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
                    auto& e = c->entries[i];
                    if (e.constraint) {
                        auto data = Field<void*>(e.constraint,0x18);
                        int type = Type(data);
                        if (type == 7 || type == 2) Field<uint8_t>(data,0xc2) = 0;
                        SetLimit(e,e.field_18);
                    }
                    sub_0f6a610(c->body->m_pBodies[i].m_pHkBody,true);
                }
                sub_08e40f0();
            }
        }
        if (c->field_59) {
            float t = (c->settings && Field<bool>(c->settings,0x28) ? c->field_60 : c->field_64)/g_1520a18[2];
            if (t > 1) t = 1;
            if (t > 0) {
                for (uint32_t i = 0; i < c->body->m_numBodies; ++i) {
                    auto& e = c->entries[i];
                    if (e.constraint) SetLimit(e,(1-t)*g_1520a18[3]+t*e.field_18);
                }
            }
        }
    }
    c->penetration->sub_09795f0();
    if (c->time > 0) {
        sub_08fb6d0(c);
        c->time -= g_16982c0.field_5a0;
    }
}

// @func 0x008fcee0
void sub_08fcee0(void* ptr)
{
    auto c = (Controller*)ptr;
    if (!c->rootCount) return;
    auto marked = (uint8_t*)__builtin_alloca(c->maxJoint);
    memset(marked,0,c->maxJoint);
    Locator frame = Field<BoundFrame>((void*)c->body->m_pOwner,0xd0).GetLocatorWs();
    auto skel = (Unk_ObjSkelData*)c->Skeleton();
    auto joints = &Field<Unk_AnimDataSub28>(skel,0x28);
    for (uint32_t i = 0; i < c->rootCount; ++i) {
        int joint = c->roots[i].joint;
        int parent = sub_09f6e20(joints,joint);
        Locator loc = skel->field_38[joint];
        marked[joint] = 1;
        while (parent >= 0) {
            auto bind = sub_09f6900(joints);
            __m128 q = parent ? UnkQ_Mul(loc.m_rot.m,UnkQ_Conj(bind[joint].m_rot.m))
                              : UnkQ_Mul(frame.m_rot.m,bind[0].m_rot.m);
            loc.m_pos = loc.m_pos.m - UnkQ_Rotate(q,bind[joint].m_trans.m);
            loc.m_rot = q;
            sub_09f6c30(joints,parent,&loc);
            marked[parent] = 1;
            joint = parent;
            parent = sub_09f6e20(joints,joint);
        }
    }
    for (uint32_t i = 0; i < c->maxJoint; ++i) {
        if (i && !marked[i]) continue;
        const Locator& parent = i ? *(const Locator*)sub_09f6a80(joints,sub_09f6e20(joints,i)) : frame;
        const Locator& world = *(const Locator*)sub_09f6a80(joints,i);
        Unk_AnimJointXform x;
        x.m_trans = UnkQ_InvRotate(parent.m_rot.m,world.m_pos.m-parent.m_pos.m);
        x.m_rot = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m),world.m_rot.m);
        x.m_scale = i ? _mm_set1_ps(1) : sub_09f6c50(joints,0)->m_scale.m;
        sub_09f7160(joints,i,&x);
    }
}
